/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/drawing/software/SoftwareRasterizer.h"


namespace
{
	// We actually need to regard the pixel center at fractions .5f as center of pixels, not the full integer coordinates
	//  -> At least that's how OpenGL handles things, so we mimic that behavior
	constexpr float PIXEL_OFFSET_CORRECTION = 0.5f;

	// Same result as std::floor, but without a library call for the values this rasterizer deals with:
	// on CPUs without a rounding instruction (like the 3DS's ARM11 with VFPv2), std::floor compiles to a call of floorf,
	// which is costly when done several times per pixel.
	FORCE_INLINE float floorFast(float x)
	{
		if (!(x > -1.0e9f && x < 1.0e9f))	// Outside the int range (or NaN): use the regular implementation
			return std::floor(x);
		const float truncated = (float)(int)x;
		return (truncated > x) ? (truncated - 1.0f) : truncated;
	}

	// Same as floorFast, without the range check - only for values known to be within the int range
	FORCE_INLINE float floorTruncated(float x)
	{
		const float truncated = (float)(int)x;
		return (truncated > x) ? (truncated - 1.0f) : truncated;
	}

	template<typename VERTEX>
	void sortThreeVerticesByY(const VERTEX* inVertices, int* outSortedIndices)
	{
		if (inVertices[0].mPosition.y > inVertices[1].mPosition.y)
		{
			outSortedIndices[2] = 0;
			outSortedIndices[0] = 1;
		}
		else
		{
			outSortedIndices[0] = 0;
			outSortedIndices[2] = 1;
		}

		if (inVertices[2].mPosition.y < inVertices[outSortedIndices[0]].mPosition.y)
		{
			outSortedIndices[1] = outSortedIndices[0];
			outSortedIndices[0] = 2;
		}
		else if (inVertices[2].mPosition.y < inVertices[outSortedIndices[2]].mPosition.y)
		{
			outSortedIndices[1] = 2;
		}
		else
		{
			outSortedIndices[1] = outSortedIndices[2];
			outSortedIndices[2] = 2;
		}
	}

	template<int USE_COLORS, bool BILINEAR_SAMPLING, bool ALPHA_BLENDING, bool SWAP_RED_BLUE>
	FORCE_INLINE void processTexturedLineInternal(uint8* output, int numPixels, Color currentColor, Color diffColor, Vec2f currentUV, Vec2f diffUV, Vec2f scaleUV, const BitmapView<uint32>& texture)
	{
		constexpr int SAMPLE_INDEX_R = SWAP_RED_BLUE ? 2 : 0;
		constexpr int SAMPLE_INDEX_G = 1;
		constexpr int SAMPLE_INDEX_B = SWAP_RED_BLUE ? 0 : 2;

		if constexpr (BILINEAR_SAMPLING)
		{
			currentUV.x -= 0.5f / scaleUV.x;
			currentUV.y -= 0.5f / scaleUV.y;
		}

		// If all texture coordinates of this line are safely within the int range, rounding down needs no range check per pixel
		const float endU = currentUV.x + diffUV.x * (float)numPixels;
		const float endV = currentUV.y + diffUV.y * (float)numPixels;
		const float maxAbsU = std::max(std::fabs(currentUV.x), std::fabs(endU)) + std::fabs(diffUV.x);
		const float maxAbsV = std::max(std::fabs(currentUV.y), std::fabs(endV)) + std::fabs(diffUV.y);
		const bool uvInSafeRange = (maxAbsU < 1.0e8f && maxAbsV < 1.0e8f);		// Also false for NaN

		for (int i = 0; i < numPixels; ++i)
		{
			const float u = currentUV.x - (uvInSafeRange ? floorTruncated(currentUV.x) : floorFast(currentUV.x));
			const float v = currentUV.y - (uvInSafeRange ? floorTruncated(currentUV.y) : floorFast(currentUV.y));

			if constexpr (BILINEAR_SAMPLING)
			{
				// Bilinear sampling
				// TODO: There's certainly room for optimizations here
				const float sampleFloatX = u * scaleUV.x;
				const float sampleFloatY = v * scaleUV.y;
				const float factorX = sampleFloatX - floorFast(sampleFloatX);
				const float factorY = sampleFloatY - floorFast(sampleFloatY);
				const int sampleX0 = (int)(sampleFloatX);
				const int sampleY0 = (int)(sampleFloatY);
				const int sampleX1 = ((sampleX0 + 1) < texture.getSize().x) ? (sampleX0 + 1) : 0;
				const int sampleY1 = ((sampleY0 + 1) < texture.getSize().y) ? (sampleY0 + 1) : 0;
				const uint8* sample00 = (const uint8*)texture.getPixelPointer(sampleX0, sampleY0);
				const uint8* sample01 = (const uint8*)texture.getPixelPointer(sampleX0, sampleY1);
				const uint8* sample10 = (const uint8*)texture.getPixelPointer(sampleX1, sampleY0);
				const uint8* sample11 = (const uint8*)texture.getPixelPointer(sampleX1, sampleY1);
				float r = ((float)sample00[SAMPLE_INDEX_R] * (1.0f - factorX) + (float)sample10[SAMPLE_INDEX_R] * factorX) * (1.0f - factorY) + ((float)sample01[SAMPLE_INDEX_R] * (1.0f - factorX) + (float)sample11[SAMPLE_INDEX_R] * factorX) * factorY;
				float g = ((float)sample00[SAMPLE_INDEX_G] * (1.0f - factorX) + (float)sample10[SAMPLE_INDEX_G] * factorX) * (1.0f - factorY) + ((float)sample01[SAMPLE_INDEX_G] * (1.0f - factorX) + (float)sample11[SAMPLE_INDEX_G] * factorX) * factorY;
				float b = ((float)sample00[SAMPLE_INDEX_B] * (1.0f - factorX) + (float)sample10[SAMPLE_INDEX_B] * factorX) * (1.0f - factorY) + ((float)sample01[SAMPLE_INDEX_B] * (1.0f - factorX) + (float)sample11[SAMPLE_INDEX_B] * factorX) * factorY;

				if constexpr (USE_COLORS)
				{
					r *= currentColor.r;
					g *= currentColor.g;
					b *= currentColor.b;
				}

				if constexpr (ALPHA_BLENDING)
				{
					float a = ((float)sample00[3] * (1.0f - factorX) + (float)sample10[3] * factorX) * (1.0f - factorY) + ((float)sample01[3] * (1.0f - factorX) + (float)sample11[3] * factorX) * factorY;

					if constexpr (USE_COLORS)
					{
						a *= currentColor.a;
					}

					// Alpha blending
					output[0] = (uint8)((r * a + (float)output[0] * (255.0f - a)) / 255.0f);
					output[1] = (uint8)((g * a + (float)output[1] * (255.0f - a)) / 255.0f);
					output[2] = (uint8)((b * a + (float)output[2] * (255.0f - a)) / 255.0f);
					output[3] = 0xff;
				}
				else
				{
					// No blending
					output[0] = (uint8)(r / 255.0f);
					output[1] = (uint8)(g / 255.0f);
					output[2] = (uint8)(b / 255.0f);
					output[3] = 0xff;
				}
			}
			else
			{
				// Point sampling
				// Note that u and v are never negative (a value minus its rounded-down value), so truncation gives the same result as rounding down
				const int sampleX = (int)(u * scaleUV.x);
				const int sampleY = (int)(v * scaleUV.y);

				if constexpr (ALPHA_BLENDING)
				{
					// Alpha blending
					const uint8* sample = (const uint8*)texture.getPixelPointer(sampleX, sampleY);

					if constexpr (USE_COLORS)
					{
						const float multiplierA = (float)sample[3] / 255.0f * currentColor.a;
						const float multiplierB = 1.0f - multiplierA;

						output[0] = (uint8)((float)sample[SAMPLE_INDEX_R] * currentColor.r * multiplierA + (float)output[0] * multiplierB);
						output[1] = (uint8)((float)sample[SAMPLE_INDEX_G] * currentColor.g * multiplierA + (float)output[1] * multiplierB);
						output[2] = (uint8)((float)sample[SAMPLE_INDEX_B] * currentColor.b * multiplierA + (float)output[2] * multiplierB);
						output[3] = 0xff;
					}
					else
					{
						const uint8 alpha = sample[3];
						if (alpha == 0xff)
						{
							// Fully opaque: the blending below would yield exactly the texture color
							output[0] = sample[SAMPLE_INDEX_R];
							output[1] = sample[SAMPLE_INDEX_G];
							output[2] = sample[SAMPLE_INDEX_B];
						}
						else if (alpha != 0)
						{
							const uint16 multiplierA = ((uint32)alpha << 8) / 255;
							const uint16 multiplierB = (256 - multiplierA);

							output[0] = (sample[SAMPLE_INDEX_R] * multiplierA + output[0] * multiplierB) >> 8;
							output[1] = (sample[SAMPLE_INDEX_G] * multiplierA + output[1] * multiplierB) >> 8;
							output[2] = (sample[SAMPLE_INDEX_B] * multiplierA + output[2] * multiplierB) >> 8;
						}
						// Otherwise fully transparent: the blending would yield exactly the previous output color
						output[3] = 0xff;
					}
				}
				else
				{
					// No blending
					const uint32 texColor = texture.getPixel(sampleX, sampleY);

					if constexpr (USE_COLORS)
					{
						const uint8* sample = (const uint8*)texture.getPixelPointer(sampleX, sampleY);

						output[0] = (uint8)((float)sample[SAMPLE_INDEX_R] * currentColor.r);
						output[1] = (uint8)((float)sample[SAMPLE_INDEX_G] * currentColor.g);
						output[2] = (uint8)((float)sample[SAMPLE_INDEX_B] * currentColor.b);
						output[3] = 0xff;
					}
					else
					{
						if constexpr (SWAP_RED_BLUE)
						{
							*reinterpret_cast<uint32*>(output) = (texColor & 0x00ff00) | ((texColor & 0xff0000) >> 16) | ((texColor & 0x0000ff) << 16) | 0xff000000;
						}
						else
						{
							*reinterpret_cast<uint32*>(output) = texColor | 0xff000000;
						}
					}
				}
			}

			output += 4;
			currentUV += diffUV;

			if constexpr (USE_COLORS == 2)
			{
				for (int k = 0; k < 4; ++k)
				{
					currentColor[k] += diffColor[k];
				}
			}
		}
	}

	FORCE_INLINE uint32 blendTexel(uint32 color, uint32 dst)
	{
		// The same calculation as in "processTexturedLineInternal", with red and blue at once
		const uint32 alpha = color >> 24;
		if (alpha == 0xff)
			return color;
		const uint32 multiplierA = (alpha << 8) / 255;
		const uint32 multiplierB = 256 - multiplierA;
		const uint32 redBlue = (((color & 0xff00ff) * multiplierA + (dst & 0xff00ff) * multiplierB) >> 8) & 0xff00ff;
		const uint32 green = (((color & 0x00ff00) * multiplierA + (dst & 0x00ff00) * multiplierB) >> 8) & 0x00ff00;
		return redBlue | green | 0xff000000;
	}

	FORCE_INLINE void copyTexels(uint32* RESTRICT output, const uint32* RESTRICT src, int count, bool alphaBlending)
	{
		int x = 0;
		while (true)
		{
			// Eight at once as long as they're all opaque, which is all of them in the menus' backgrounds
			for (; x + 8 <= count; x += 8)
			{
				const uint32 c0 = src[x], c1 = src[x+1], c2 = src[x+2], c3 = src[x+3], c4 = src[x+4], c5 = src[x+5], c6 = src[x+6], c7 = src[x+7];
				if ((c0 & c1 & c2 & c3 & c4 & c5 & c6 & c7) < 0xff000000)
					break;
				output[x]   = c0;
				output[x+1] = c1;
				output[x+2] = c2;
				output[x+3] = c3;
				output[x+4] = c4;
				output[x+5] = c5;
				output[x+6] = c6;
				output[x+7] = c7;
			}
			if (x >= count)
				break;
			const int end = std::min(x + 8, count);
			for (; x < end; ++x)
				output[x] = alphaBlending ? blendTexel(src[x], output[x]) : (src[x] | 0xff000000);
		}
	}

	// For lines that stay in a single line of the texture (like the menus' backgrounds, which are only drawn as triangles because of
	// their slanted edges): the texture coordinates don't need any floating point calculations for each pixel.
	// Returns false if it's not such a line.
	bool drawStraightTexturedLine(uint32* output, int numPixels, Vec2f currentUV, Vec2f diffUV, Vec2f scaleUV, const BitmapView<uint32>& texture, bool alphaBlending)
	{
		const float texelsPerPixel = diffUV.x * scaleUV.x;
		if (!(texelsPerPixel > 0.01f && texelsPerPixel < 16.0f) || !(std::fabs(diffUV.y * scaleUV.y) * (float)numPixels < 0.2f))		// Also false for NaN
			return false;
		if (!(std::fabs(currentUV.x) < 1.0e4f && std::fabs(currentUV.y) < 1.0e4f))
			return false;

		// Only if it's well inside of the line, so rounding makes no difference
		const float startX = (currentUV.x - floorTruncated(currentUV.x)) * scaleUV.x;
		const float startY = (currentUV.y - floorTruncated(currentUV.y)) * scaleUV.y;
		const int sampleY = (int)startY;
		const float fractionY = startY - (float)sampleY;
		const int width = texture.getSize().x;
		if (fractionY < 0.25f || fractionY > 0.75f || startX >= (float)width || sampleY >= texture.getSize().y || width >= 0x4000)
			return false;
		const uint32* line = texture.getPixelPointer(0, sampleY);

		// Does one texture pixel fill exactly one output pixel?
		const float fractionX = startX - (float)(int)startX;
		if (std::fabs(texelsPerPixel - 1.0f) * (float)numPixels < 0.2f && fractionX >= 0.25f && fractionX <= 0.75f)
		{
			int sampleX = (int)startX;
			while (numPixels > 0)
			{
				// Up to the right end of the texture, where it starts over
				const int count = std::min(numPixels, width - sampleX);
				const uint32* src = &line[sampleX];
				copyTexels(output, src, count, alphaBlending);
				output += count;
				numPixels -= count;
				sampleX = 0;
			}
			return true;
		}

		// Otherwise go through it in 16.16 fixed point steps
		const uint32 end = (uint32)width << 16;
		const uint32 step = (uint32)(texelsPerPixel * 65536.0f + 0.5f);
		uint32 position = std::min((uint32)(startX * 65536.0f), end - 1);
		while (numPixels > 0)
		{
			const int count = std::min(numPixels, (int)((end - position + step - 1) / step));
			if (step < 0x10000 && step > 0xe000)
			{
				// Stretched only a little: several texture pixels in a row can be copied, until one of them is there twice
				const uint32 loss = 0x10000 - step;
				for (int x = 0; x < count; )
				{
					const int run = std::min((int)((position & 0xffff) / loss) + 1, count - x);
					copyTexels(&output[x], &line[position >> 16], run, alphaBlending);
					position += step * (uint32)run;
					x += run;
				}
			}
			else
			{
				for (int x = 0; x < count; ++x)
				{
					const uint32 color = line[position >> 16];
					output[x] = alphaBlending ? blendTexel(color, output[x]) : (color | 0xff000000);
					position += step;
				}
			}
			output += count;
			numPixels -= count;
			while (position >= end)
				position -= end;
		}
		return true;
	}

	template<int USE_COLORS>
	FORCE_INLINE void processTexturedLine(uint8* output, int numPixels, Color currentColor, Color diffColor, Vec2f currentUV, Vec2f diffUV, Vec2f scaleUV, const BitmapView<uint32>& texture, const Blitter::Options& options)
	{
		if (options.mSamplingMode == SamplingMode::POINT)
		{
			if (options.mBlendMode == BlendMode::ALPHA)
			{
				if (options.mSwapRedBlueChannels)
					processTexturedLineInternal<USE_COLORS, false, true, true>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
				else
					processTexturedLineInternal<USE_COLORS, false, true, false>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
			}
			else
			{
				if (options.mSwapRedBlueChannels)
					processTexturedLineInternal<USE_COLORS, false, false, true>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
				else
					processTexturedLineInternal<USE_COLORS, false, false, false>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
			}
		}
		else
		{
			if (options.mBlendMode == BlendMode::ALPHA)
			{
				if (options.mSwapRedBlueChannels)
					processTexturedLineInternal<USE_COLORS, true, true, true>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
				else
					processTexturedLineInternal<USE_COLORS, true, true, false>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
			}
			else
			{
				if (options.mSwapRedBlueChannels)
					processTexturedLineInternal<USE_COLORS, true, false, true>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
				else
					processTexturedLineInternal<USE_COLORS, true, false, false>(output, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture);
			}
		}
	}

	template<bool ALPHA_BLENDING>
	FORCE_INLINE void processUntexturedLine(uint8* output, int numPixels, Color currentColor, Color diffColor)
	{
		for (int x = 0; x < numPixels; ++x)
		{
			if constexpr (ALPHA_BLENDING)
			{
				const uint32 texColor = currentColor.getABGR32();

				// Alpha blending
				const uint16 multiplierA = ((texColor >> 16) & 0xff00) / 255;
				const uint16 multiplierB = 256 - multiplierA;

				output[0] = (((texColor)       & 0xff) * multiplierA + output[0] * multiplierB) >> 8;
				output[1] = (((texColor >> 8)  & 0xff) * multiplierA + output[1] * multiplierB) >> 8;
				output[2] = (((texColor >> 16) & 0xff) * multiplierA + output[2] * multiplierB) >> 8;
				output[3] = 0xff;
			}
			else
			{
				*reinterpret_cast<uint32*>(output) = currentColor.getABGR32();
			}

			output += 4;
			for (int k = 0; k < 4; ++k)
			{
				currentColor[k] += diffColor[k];
			}
		}
	}
}


void SoftwareRasterizer::setOutput(const BitmapViewMutable<uint32>& output)
{
	mOutput = output;
}

void SoftwareRasterizer::drawTriangle(const Vertex* vertices, const BitmapView<uint32>& texture, bool useVertexColors)
{
	// TODO: All of this does not handle vertices outside the valid rectangle at all!

	// Sort vertices by y-coordinate
	int sortedIndices[3];
	sortThreeVerticesByY(vertices, sortedIndices);

	const Vertex& vertex0 = vertices[sortedIndices[0]];
	const Vertex& vertex1 = vertices[sortedIndices[1]];
	const Vertex& vertex2 = vertices[sortedIndices[2]];

	// Check for a really flat triangle that does not cross any mid-pixel line at all
	if (std::floor(vertex0.mPosition.y - PIXEL_OFFSET_CORRECTION) == std::floor(vertex2.mPosition.y - PIXEL_OFFSET_CORRECTION))
		return;

	// Is the middle vertex on the left or right side?
	Vertex middleLeft = vertex1;
	Vertex middleRight = vertex1;
	{
		// "Split" refers to the point between first and last vertex (in y-direction) with the same y-coordinate as the middle vertex
		const float splitFraction = (vertex1.mPosition.y - vertex0.mPosition.y) / (vertex2.mPosition.y - vertex0.mPosition.y);
		const float splitX = vertex0.mPosition.x + (vertex2.mPosition.x - vertex0.mPosition.x) * splitFraction;
		const float splitU = vertex0.mUV.x + (vertex2.mUV.x - vertex0.mUV.x) * splitFraction;
		const float splitV = vertex0.mUV.y + (vertex2.mUV.y - vertex0.mUV.y) * splitFraction;
		if (vertex1.mPosition.x < splitX)
		{
			middleRight.mPosition.set(splitX, vertex1.mPosition.y);
			middleRight.mUV.set(splitU, splitV);
		}
		else
		{
			middleLeft.mPosition.set(splitX, vertex1.mPosition.y);
			middleLeft.mUV.set(splitU, splitV);
		}
	}

	// Draw the triangle as two trapezoids with top and bottom parallel to the x-axis
	drawTrapezoid(vertex0, vertex0, middleLeft, middleRight, texture, useVertexColors);
	drawTrapezoid(middleLeft, middleRight, vertex2, vertex2, texture, useVertexColors);
}

void SoftwareRasterizer::drawTriangle(const Vertex* vertices)
{
	// TODO: All of this does not handle vertices outside the valid rectangle at all!

	// Sort vertices by y-coordinate
	int sortedIndices[3];
	sortThreeVerticesByY(vertices, sortedIndices);

	const Vertex& vertex0 = vertices[sortedIndices[0]];
	const Vertex& vertex1 = vertices[sortedIndices[1]];
	const Vertex& vertex2 = vertices[sortedIndices[2]];

	// Check for a really flat triangle that does not cross any mid-pixel line at all
	if (std::floor(vertex0.mPosition.y - PIXEL_OFFSET_CORRECTION) == std::floor(vertex2.mPosition.y - PIXEL_OFFSET_CORRECTION))
		return;

	// Is the middle vertex on the left or right side?
	Vertex middleLeft = vertex1;
	Vertex middleRight = vertex1;
	{
		// "Split" refers to the point between first and last vertex (in y-direction) with the same y-coordinate as the middle vertex
		const float splitFraction = (vertex1.mPosition.y - vertex0.mPosition.y) / (vertex2.mPosition.y - vertex0.mPosition.y);
		const float splitX = vertex0.mPosition.x + (vertex2.mPosition.x - vertex0.mPosition.x) * splitFraction;
		Color splitColor;
		for (int k = 0; k < 4; ++k)
		{
			splitColor[k] = vertex0.mColor[k] + (vertex2.mColor[k] - vertex0.mColor[k]) * splitFraction;
		}
		if (vertex1.mPosition.x < splitX)
		{
			middleRight.mPosition.set(splitX, vertex1.mPosition.y);
			middleRight.mColor = splitColor;
		}
		else
		{
			middleLeft.mPosition.set(splitX, vertex1.mPosition.y);
			middleLeft.mColor = splitColor;
		}
	}

	// Draw the triangle as two trapezoids with top and bottom parallel to the x-axis
	drawTrapezoid(vertex0, vertex0, middleLeft, middleRight);
	drawTrapezoid(middleLeft, middleRight, vertex2, vertex2);
}

void SoftwareRasterizer::drawTrapezoid(const Vertex& vertex00, const Vertex& vertex10, const Vertex& vertex01, const Vertex& vertex11, const BitmapView<uint32>& texture, bool useVertexColors)
{
	const float startY = vertex00.mPosition.y - PIXEL_OFFSET_CORRECTION;	// Can be assumed to be the same as vertex10.mPosition.y
	const float endY = vertex01.mPosition.y - PIXEL_OFFSET_CORRECTION;	// Can be assumed to be the same as vertex11.mPosition.y

	// Any integer line in between at all?
	if (std::floor(endY) == std::floor(startY))
		return;

	const float rangeY = endY - startY;
	Vertex vertexLeft  = vertex00;
	Vertex vertexRight = vertex10;
	const bool anyColorFade = useVertexColors && (vertex00.mColor != vertex01.mColor || vertex00.mColor != vertex10.mColor || vertex00.mColor != vertex11.mColor);

	Vec2f scaleUV;
	scaleUV.x = (float)texture.getSize().x;
	scaleUV.y = (float)texture.getSize().y;

	// Changes of left and right vertex when advancing by one in y-direction
	Vertex advanceLeft;
	Vertex advanceRight;
	advanceLeft.mPosition  = (vertex01.mPosition - vertex00.mPosition) / rangeY;
	advanceRight.mPosition = (vertex11.mPosition - vertex10.mPosition) / rangeY;
	advanceLeft.mUV  = (vertex01.mUV - vertex00.mUV) / rangeY;
	advanceRight.mUV = (vertex11.mUV - vertex10.mUV) / rangeY;
	if (anyColorFade)
	{
		for (int k = 0; k < 4; ++k)
		{
			advanceLeft.mColor[k]  = (vertex01.mColor[k] - vertex00.mColor[k]) / rangeY;
			advanceRight.mColor[k] = (vertex11.mColor[k] - vertex10.mColor[k]) / rangeY;
		}
	}

	// Move to the first integer line
	const float firstIntegerY = std::ceil(startY);
	const float firstStepY = firstIntegerY - startY;
	vertexLeft.mPosition  += advanceLeft.mPosition * firstStepY - Vec2f(PIXEL_OFFSET_CORRECTION, 0.0f);
	vertexRight.mPosition += advanceRight.mPosition * firstStepY - Vec2f(PIXEL_OFFSET_CORRECTION, 0.0f);
	vertexLeft.mUV  += advanceLeft.mUV * firstStepY;
	vertexRight.mUV += advanceRight.mUV * firstStepY;
	if (anyColorFade)
	{
		for (int k = 0; k < 4; ++k)
		{
			vertexLeft.mColor[k]  += advanceLeft.mColor[k] * firstStepY;
			vertexRight.mColor[k] += advanceRight.mColor[k] * firstStepY;
		}
	}

	if (mOptions.mSwapRedBlueChannels)
	{
		vertexLeft.mColor.swapRedBlue();
		vertexRight.mColor.swapRedBlue();
		advanceLeft.mColor.swapRedBlue();
		advanceRight.mColor.swapRedBlue();
	}

	int minY = (int)(firstIntegerY);
	int maxY = (int)(std::floor(endY));
	minY = clamp(minY, 0, mOutput.getSize().y);
	maxY = clamp(maxY, -1, mOutput.getSize().y - 1);

	for (int y = minY; y <= maxY; ++y)
	{
		int minX = (int)(std::ceil(vertexLeft.mPosition.x));
		int maxX = (int)(std::floor(vertexRight.mPosition.x));
		minX = clamp(minX, 0, mOutput.getSize().x);
		maxX = clamp(maxX, -1, mOutput.getSize().x - 1);

		if (minX <= maxX)
		{
			uint32* outputData = mOutput.getPixelPointer(minX, y);
			uint8* outputBytes = reinterpret_cast<uint8*>(outputData);
			const int numPixels = maxX - minX + 1;

			const float factor1 = 1.0f / std::max(vertexRight.mPosition.x - vertexLeft.mPosition.x, 1.0f);
			const float factor2 = (float)minX - vertexLeft.mPosition.x;

			const Vec2f diffUV = (vertexRight.mUV - vertexLeft.mUV) * factor1;
			Vec2f currentUV = vertexLeft.mUV + diffUV * factor2;

			if (anyColorFade)
			{
				Color diffColor;
				Color currentColor;
				for (int k = 0; k < 4; ++k)
				{
					diffColor[k] = (vertexRight.mColor[k] - vertexLeft.mColor[k]) * factor1;
					currentColor[k] = vertexLeft.mColor[k] + diffColor[k] * factor2;
				}

				processTexturedLine<2>(outputBytes, numPixels, currentColor, diffColor, currentUV, diffUV, scaleUV, texture, mOptions);
			}
			else if (useVertexColors)
			{
				processTexturedLine<1>(outputBytes, numPixels, vertexLeft.mColor, Color::TRANSPARENT, currentUV, diffUV, scaleUV, texture, mOptions);
			}
			else if (mOptions.mSamplingMode != SamplingMode::POINT || mOptions.mSwapRedBlueChannels ||
					 !drawStraightTexturedLine(outputData, numPixels, currentUV, diffUV, scaleUV, texture, mOptions.mBlendMode == BlendMode::ALPHA))
			{
				processTexturedLine<0>(outputBytes, numPixels, vertexLeft.mColor, Color::TRANSPARENT, currentUV, diffUV, scaleUV, texture, mOptions);
			}
		}

		vertexLeft.mPosition  += advanceLeft.mPosition;
		vertexRight.mPosition += advanceRight.mPosition;
		vertexLeft.mUV  += advanceLeft.mUV;
		vertexRight.mUV += advanceRight.mUV;
	}
}

void SoftwareRasterizer::drawTrapezoid(const Vertex& vertex00, const Vertex& vertex10, const Vertex& vertex01, const Vertex& vertex11)
{
	const float startY = vertex00.mPosition.y - PIXEL_OFFSET_CORRECTION;	// Can be assumed to be the same as vertex10.mPosition.y
	const float endY = vertex01.mPosition.y - PIXEL_OFFSET_CORRECTION;		// Can be assumed to be the same as vertex11.mPosition.y

	// Any integer line in between at all?
	if (std::floor(endY) == std::floor(startY))
		return;

	const float rangeY = endY - startY;
	Vertex vertexLeft  = vertex00;
	Vertex vertexRight = vertex10;
	const bool anyColorFade = (vertex00.mColor != vertex01.mColor || vertex00.mColor != vertex10.mColor || vertex00.mColor != vertex11.mColor);

	// Changes of left and right vertex when advancing by one in y-direction
	Vertex advanceLeft;
	Vertex advanceRight;
	advanceLeft.mPosition  = (vertex01.mPosition - vertex00.mPosition) / rangeY;
	advanceRight.mPosition = (vertex11.mPosition - vertex10.mPosition) / rangeY;
	if (anyColorFade)
	{
		for (int k = 0; k < 4; ++k)
		{
			advanceLeft.mColor[k]  = (vertex01.mColor[k] - vertex00.mColor[k]) / rangeY;
			advanceRight.mColor[k]  = (vertex11.mColor[k] - vertex10.mColor[k]) / rangeY;
		}
	}

	// Move to the first integer line
	const float firstIntegerY = std::ceil(startY);
	const float firstStepY = firstIntegerY - startY;
	vertexLeft.mPosition  += advanceLeft.mPosition * firstStepY - Vec2f(PIXEL_OFFSET_CORRECTION, 0.0f);
	vertexRight.mPosition += advanceRight.mPosition * firstStepY - Vec2f(PIXEL_OFFSET_CORRECTION, 0.0f);
	if (anyColorFade)
	{
		for (int k = 0; k < 4; ++k)
		{
			vertexLeft.mColor[k] += advanceLeft.mColor[k] * firstStepY;
			vertexRight.mColor[k] += advanceRight.mColor[k] * firstStepY;
		}
	}

	if (mOptions.mSwapRedBlueChannels)
	{
		vertexLeft.mColor.swapRedBlue();
		vertexRight.mColor.swapRedBlue();
		advanceLeft.mColor.swapRedBlue();
		advanceRight.mColor.swapRedBlue();
	}

	int minY = (int)(firstIntegerY);
	int maxY = (int)(std::floor(endY));
	minY = clamp(minY, 0, mOutput.getSize().y);
	maxY = clamp(maxY, -1, mOutput.getSize().y - 1);

	for (int y = minY; y <= maxY; ++y)
	{
		int minX = (int)(std::ceil(vertexLeft.mPosition.x));
		int maxX = (int)(std::floor(vertexRight.mPosition.x));
		minX = clamp(minX, 0, mOutput.getSize().x);
		maxX = clamp(maxX, -1, mOutput.getSize().x - 1);

		if (minX <= maxX)
		{
			uint32* outputData = mOutput.getPixelPointer(minX, y);
			uint8* outputBytes = reinterpret_cast<uint8*>(outputData);
			const int numPixels = maxX - minX + 1;

			if (anyColorFade)
			{
				const float factor1 = 1.0f / std::max(vertexRight.mPosition.x - vertexLeft.mPosition.x, 1.0f);
				const float factor2 = (float)minX - vertexLeft.mPosition.x;

				Color diffColor;
				Color currentColor;
				for (int k = 0; k < 4; ++k)
				{
					diffColor[k] = (vertexRight.mColor[k] - vertexLeft.mColor[k]) * factor1;
					currentColor[k] = vertexLeft.mColor[k] + diffColor[k] * factor2;
				}

				if (mOptions.mBlendMode == BlendMode::ALPHA)
				{
					processUntexturedLine<true>(outputBytes, numPixels, currentColor, diffColor);
				}
				else
				{
					processUntexturedLine<false>(outputBytes, numPixels, currentColor, diffColor);
				}
			}
			else
			{
				// No blending, fixed color
				const uint32 fixedColorABGR = vertexLeft.mColor.getABGR32();
				for (int x = minX; x <= maxX; ++x)
				{
					*outputData = fixedColorABGR;
					++outputData;
				}
			}
		}

		vertexLeft.mPosition  += advanceLeft.mPosition;
		vertexRight.mPosition += advanceRight.mPosition;
		for (int k = 0; k < 4; ++k)
		{
			vertexLeft.mColor[k]  += advanceLeft.mColor[k];
			vertexRight.mColor[k] += advanceRight.mColor[k];
		}
	}
}
