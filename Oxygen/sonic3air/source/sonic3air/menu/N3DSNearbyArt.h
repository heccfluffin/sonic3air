/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pictures for the "looking for a friend nearby" box: an open 3DS and wireless waves.
*	Drawn by code, with smooth edges (each pixel is made of 4 x 4 samples); pixels are 0xAABBGGRR.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>


namespace n3dsart
{
	struct Rgb
	{
		float r, g, b;
	};
	inline Rgb rgb(uint32_t hex)						{ return { (float)((hex >> 16) & 0xff), (float)((hex >> 8) & 0xff), (float)(hex & 0xff) }; }
	inline Rgb mix(const Rgb& a, const Rgb& b, float t)	{ return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

	struct Picture
	{
		int mWidth = 0;
		int mHeight = 0;
		std::vector<uint32_t> mPixels;
	};

	// "shader(x, y, color)" gives the color at a point, or false for nothing there
	template<typename SHADER>
	Picture draw(int width, int height, SHADER shader)
	{
		Picture picture;
		picture.mWidth = width;
		picture.mHeight = height;
		picture.mPixels.resize((size_t)(width * height));
		for (int y = 0; y < height; ++y)
		{
			for (int x = 0; x < width; ++x)
			{
				Rgb sum = { 0.0f, 0.0f, 0.0f };
				int count = 0;
				for (int k = 0; k < 16; ++k)
				{
					Rgb color = { 0.0f, 0.0f, 0.0f };
					if (shader((float)x + ((float)(k % 4) + 0.5f) / 4.0f, (float)y + ((float)(k / 4) + 0.5f) / 4.0f, color))
					{
						sum = { sum.r + color.r, sum.g + color.g, sum.b + color.b };
						++count;
					}
				}
				if (count > 0)
				{
					const auto channel = [count](float value) { return (uint32_t)std::max(std::min(value / (float)count + 0.5f, 255.0f), 0.0f); };
					picture.mPixels[(size_t)(y * width + x)] = ((uint32_t)(count * 255 / 16) << 24) | (channel(sum.b) << 16) | (channel(sum.g) << 8) | channel(sum.r);
				}
			}
		}
		return picture;
	}

	inline bool inBox(float x, float y, float left, float top, float width, float height, float radius)
	{
		const float dx = std::max(std::max(left + radius - x, x - (left + width - radius)), 0.0f);
		const float dy = std::max(std::max(top + radius - y, y - (top + height - radius)), 0.0f);
		return dx * dx + dy * dy <= radius * radius && x >= left && x <= left + width && y >= top && y <= top + height;
	}

	inline bool inCircle(float x, float y, float centerX, float centerY, float radius)
	{
		return (x - centerX) * (x - centerX) + (y - centerY) * (y - centerY) <= radius * radius;
	}

	static const int CONSOLE_WIDTH = 50;
	static const int CONSOLE_HEIGHT = 48;

	// The picture on the top screen goes here (within the console's picture)
	static const int SCREEN_X = 8;
	static const int SCREEN_Y = 4;
	static const int SCREEN_WIDTH = 34;
	static const int SCREEN_HEIGHT = 15;

	// An open 3DS from the front, in the given color. Its top screen is empty, for a picture of the game, or shows a question
	// mark for the friend not found yet
	inline Picture drawConsole(uint32_t bodyColor, bool found)
	{
		const Rgb body = rgb(bodyColor);
		const Rgb outline = mix(body, rgb(0x000010), 0.72f);
		const Rgb black = rgb(0x10121c);
		return draw(CONSOLE_WIDTH, CONSOLE_HEIGHT, [=](float x, float y, Rgb& c)
		{
			// Lid, hinge, lower half; each with a dark outline
			const bool lid = inBox(x, y, 0.0f, 0.0f, 50.0f, 24.0f, 3.5f);
			const bool base = inBox(x, y, 0.0f, 23.0f, 50.0f, 25.0f, 3.5f);
			if (!lid && !base)
				return false;
			c = outline;

			if (inBox(x, y, 1.0f, 1.0f, 48.0f, 21.5f, 2.6f))
			{
				// Shiny at the top
				c = mix(mix(body, rgb(0xffffff), 0.35f), body, std::min(y / 7.0f, 1.0f));
				if (inBox(x, y, 3.0f, 2.6f, 44.0f, 18.4f, 1.6f))
					c = black;
				for (int side = 0; side < 2; ++side)		// Speakers
				{
					const float px = side ? 45.0f : 5.0f;
					for (int k = 0; k < 3; ++k)
					{
						if (inCircle(x, y, px, 8.5f + (float)k * 3.0f, 0.65f))
							c = rgb(0x6a7088);
					}
				}
				if (inBox(x, y, 8.0f, 4.0f, 34.0f, 15.0f, 0.0f))
				{
					const float sx = x - 8.0f, sy = y - 4.0f;
					if (found)
					{
						c = mix(rgb(0x2b3cd0), rgb(0x60c8f0), sy / 15.0f);		// Sky, should the pictures be missing
					}
					else
					{
						// Question mark: a hook, a stem and a dot
						c = mix(rgb(0x1c2c60), rgb(0x0e1638), sy / 15.0f);
						const float qx = sx - 17.0f, qy = sy - 5.2f;
						const float distance = std::sqrt(qx * qx + qy * qy);
						const bool hook = (distance > 1.7f && distance < 3.3f && !(qx < 0.0f && qy > 0.0f));
						const bool stem = (std::abs(qx) < 0.85f && qy > 1.7f && qy < 4.8f);
						if (hook || stem || inCircle(qx, qy, 0.0f, 6.9f, 1.05f))
							c = rgb(0xffe060);
					}
				}
			}
			else if (inBox(x, y, 1.0f, 24.0f, 48.0f, 23.0f, 2.6f))
			{
				c = mix(mix(body, rgb(0xffffff), 0.18f), mix(body, rgb(0x000000), 0.18f), (y - 24.0f) / 23.0f);
				if (y < 26.0f)
					c = (x > 9.0f && x < 41.0f) ? mix(body, rgb(0x000000), 0.45f) : mix(body, rgb(0xffffff), 0.25f);		// Hinge

				// Bottom screen, with a zig-zag like the port's own
				if (inBox(x, y, 13.0f, 27.6f, 24.0f, 17.0f, 1.2f))
					c = black;
				if (inBox(x, y, 14.6f, 29.0f, 20.8f, 14.2f, 0.4f))
				{
					const float zigzag = y + std::abs(std::fmod(x - 14.6f, 5.2f) - 2.6f) * 0.9f;
					c = (std::fmod(zigzag, 4.4f) < 2.2f) ? rgb(0x2268d6) : rgb(0x123c96);
					if (inBox(x, y, 16.0f, 30.6f, 9.5f, 11.0f, 0.8f))
						c = mix(c, rgb(0xb8d8ff), 0.55f);
					if (inBox(x, y, 27.0f, 30.6f, 7.2f, 5.0f, 0.8f))
						c = rgb(0x46c860);
					if (inBox(x, y, 27.0f, 36.6f, 7.2f, 5.0f, 0.8f))
						c = rgb(0x30a8f0);
				}

				// Circle Pad, D-Pad, and the four buttons
				if (inCircle(x, y, 7.0f, 31.6f, 3.7f))
					c = outline;
				if (inCircle(x, y, 7.0f, 31.6f, 2.8f))
					c = mix(rgb(0xe4e8f2), rgb(0x9aa2b8), std::sqrt((x - 7.0f) * (x - 7.0f) + (y - 31.6f) * (y - 31.6f)) / 2.8f);
				if ((std::abs(x - 7.0f) < 1.1f && std::abs(y - 40.6f) < 3.2f) || (std::abs(x - 7.0f) < 3.2f && std::abs(y - 40.6f) < 1.1f))
					c = black;
				if (inCircle(x, y, 43.0f, 30.0f, 1.65f))	c = rgb(0x4a8cff);		// X
				if (inCircle(x, y, 46.0f, 33.2f, 1.65f))	c = rgb(0xff4a4a);		// A
				if (inCircle(x, y, 43.0f, 36.4f, 1.65f))	c = rgb(0xffd23c);		// B
				if (inCircle(x, y, 40.0f, 33.2f, 1.65f))	c = rgb(0x4cd06a);		// Y
				if (inBox(x, y, 40.6f, 41.0f, 4.8f, 1.6f, 0.8f))
					c = black;
			}
			return true;
		});
	}

	// One of the waves going out to the right: a piece of a circle with rounded ends, white (gets its color when drawn).
	// "outOriginX" is where the circle's center is, from the picture's left side
	inline Picture drawWave(float radius, float thickness, int& outOriginX)
	{
		const float halfAngle = 0.72f;
		const int height = (int)std::ceil(2.0f * (radius * std::sin(halfAngle) + thickness)) | 1;
		const float left = radius * std::cos(halfAngle) - thickness;
		outOriginX = -(int)std::floor(left);
		const int width = (int)std::ceil(radius + thickness) + outOriginX;
		const float originX = (float)outOriginX;
		return draw(width, height, [=](float x, float y, Rgb& c)
		{
			const float dx = x - originX;
			const float dy = y - (float)height * 0.5f;
			const float angle = std::max(std::min(std::atan2(dy, dx), halfAngle), -halfAngle);
			c = rgb(0xffffff);
			return inCircle(dx, dy, std::cos(angle) * radius, std::sin(angle) * radius, thickness * 0.5f);
		});
	}

	// A reflection over the top screen
	inline Picture drawReflection()
	{
		Picture picture = draw(SCREEN_WIDTH, SCREEN_HEIGHT, [](float x, float y, Rgb& c)
		{
			c = rgb(0xffffff);
			const float position = x + y * 0.9f;
			return (position > 25.0f && position < 30.0f);
		});
		return picture;
	}
}
