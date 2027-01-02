/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: presenting frames with the PICA200 GPU (citro3d).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "PlatformDefinitions.h"

#if defined(PLATFORM_3DS) && defined(N3DS_GPU_PRESENT)

#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/platform/3ds/N3DSProfiler.h"

#include <3ds.h>
#include <citro3d.h>
#include <algorithm>
#include <cmath>
#include <string.h>
#include <numeric>
#include <vector>

// Compiled vertex shader (build/_3ds/gpu/quad.v.pica), embedded at build time
#include "s3air_3ds_shaders_shbin.h"
#include "oxygen/platform/3ds/N3DSBugReport.h"
#include "oxygen/platform/3ds/N3DSScreenshot.h"


namespace n3ds
{
	namespace gpu
	{
		namespace
		{
			// Texture dimensions must be powers of two; the 400x240 frame fits into 512x256
			constexpr int TEXTURE_WIDTH = 512;
			constexpr int TEXTURE_HEIGHT = 256;
			constexpr int SCREEN_WIDTH = 400;
			constexpr int SCREEN_HEIGHT = 240;

			// Linear RGBA8 -> tiled texture, flipped vertically, as usual for loading images into textures
			constexpr u32 TEXTURE_TRANSFER_FLAGS = GX_TRANSFER_FLIP_VERT(1) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) |
												   GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGBA8) |
												   GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);

			// Render target -> top screen framebuffer, which SDL set up as RGBA8
			constexpr u32 DISPLAY_TRANSFER_FLAGS = GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |
												   GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGBA8) |
												   GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);

			enum class State
			{
				UNINITIALIZED,
				READY,
				FAILED
			};

			State gState = State::UNINITIALIZED;
			C3D_RenderTarget* gTarget = nullptr;
			DVLB_s* gShaderDvlb = nullptr;
			u32 gTint = 0xFFFFFFFF;		// See "setTint", white for none
			u32 gEffectTint = 0xFFFFFFFF;	// See "setEffects"
			bool gFlipX = false;
			bool gFlipY = false;

			struct Streak
			{
				float mX = 0.0f;
				float mY = 0.0f;
				float mLength = 0.0f;
			};
			constexpr int MAX_STREAKS = 16;
			Streak gStreaks[MAX_STREAKS];
			int gNumStreaks = 0;
			bool gLightEnabled = false;		// See "setLight"
			float gLightX = 0.0f;
			float gLightY = 0.0f;
			float gLightRadius = 0.0f;

			float gShakeX = 0.0f;			// See "setShake"
			float gShakeY = 0.0f;
			bool gSwaying = false;			// See "setSway"
			float gSwaySin = 0.0f;
			float gSwayCos = 1.0f;
			float gSwayWave = 0.0f;
			float gSwayPhase = 0.0f;
			float gZoom = 1.0f;				// See "setZoom"
			float gZoomX = 0.0f;
			float gZoomY = 0.0f;

			constexpr int MAX_IMAGE_PARTS = 240;
			ImagePart gImageParts[MAX_IMAGE_PARTS];		// See "setImage"
			int gNumImageParts = 0;
			std::vector<uint32_t> gNewImage;			// Waiting for the GPU to be done with the old one
			C3D_Tex gImageTexture;
			bool gHasImageTexture = false;

			// Both colors, one on top of the other
			u32 getTint()
			{
				u32 tint = 0xFF000000;
				for (int shift = 0; shift < 24; shift += 8)
					tint |= ((((gTint >> shift) & 0xff) * ((gEffectTint >> shift) & 0xff) + 127) / 255) << shift;
				return tint;
			}
			shaderProgram_s gProgram;
			int gProjectionLocation = -1;
			C3D_Mtx gProjection;
			C3D_Tex gTextures[2];		// Alternating, so a texture still in use by the GPU for the previous frame never gets overwritten
			int gCurrentTexture = 0;
			u32* gStagingBuffer = nullptr;	// In linear memory, which the GPU's DMA can read from

			bool initialize()
			{
				if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
					return false;

				gTarget = C3D_RenderTargetCreate(SCREEN_HEIGHT, SCREEN_WIDTH, GPU_RB_RGBA8, GPU_RB_DEPTH16);	// The screen is rotated, hence height x width
				if (nullptr == gTarget)
					return false;
				C3D_RenderTargetSetOutput(gTarget, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

				gShaderDvlb = DVLB_ParseFile((u32*)s3air_3ds_shaders_shbin, (u32)s3air_3ds_shaders_shbin_size);
				if (nullptr == gShaderDvlb)
					return false;
				shaderProgramInit(&gProgram);
				shaderProgramSetVsh(&gProgram, &gShaderDvlb->DVLE[0]);
				gProjectionLocation = shaderInstanceGetUniformLocation(gProgram.vertexShader, "projection");

				for (C3D_Tex& texture : gTextures)
				{
					if (!C3D_TexInit(&texture, TEXTURE_WIDTH, TEXTURE_HEIGHT, GPU_RGBA8))
						return false;
					C3D_TexSetFilter(&texture, GPU_NEAREST, GPU_NEAREST);
					C3D_TexSetWrap(&texture, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
				}

				gStagingBuffer = (u32*)linearAlloc(TEXTURE_WIDTH * TEXTURE_HEIGHT * 4);
				if (nullptr == gStagingBuffer)
					return false;
				memset(gStagingBuffer, 0, TEXTURE_WIDTH * TEXTURE_HEIGHT * 4);

				// Pixel coordinates: x from left to right, y from bottom to top; "tilt" accounts for the rotated screen
				Mtx_OrthoTilt(&gProjection, 0.0f, (float)SCREEN_WIDTH, 0.0f, (float)SCREEN_HEIGHT, 0.0f, 1.0f, true);
				return true;
			}

			void setupRenderState(C3D_Tex& texture)
			{
				C3D_BindProgram(&gProgram);

				C3D_AttrInfo* attrInfo = C3D_GetAttrInfo();
				AttrInfo_Init(attrInfo);
				AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3);	// v0: position
				AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 2);	// v1: texture coordinates

				C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
				C3D_CullFace(GPU_CULL_NONE);
				C3D_AlphaTest(false, GPU_ALWAYS, 0);
				C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);	// No blending

				C3D_TexBind(0, &texture);
				C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, gProjectionLocation, &gProjection);

				// Texture combiner: the frame is in ABGR8888, i.e. its bytes are R, G, B, A in memory.
				// The GPU's RGBA8 format expects them in reverse order, so it reads the texture's channels as:
				//   texture.r = frame alpha, texture.g = frame blue, texture.b = frame green, texture.a = frame red
				// The three combiner stages put the original color back together: (texture.a, texture.b, texture.g)
				{
					// Stage 0: (texture.a, 0, 0)
					C3D_TexEnv* env = C3D_GetTexEnv(0);
					C3D_TexEnvInit(env);
					C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_CONSTANT, GPU_PRIMARY_COLOR);
					C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_ALPHA, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR);
					C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
					C3D_TexEnvSrc(env, C3D_Alpha, GPU_CONSTANT, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
					C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
					C3D_TexEnvColor(env, 0xFF0000FF);	// Format 0xAABBGGRR: red = 1, alpha = 1
				}
				{
					// Stage 1: previous + (0, texture.b, 0)
					C3D_TexEnv* env = C3D_GetTexEnv(1);
					C3D_TexEnvInit(env);
					C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_CONSTANT, GPU_PREVIOUS);
					C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_B, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR);
					C3D_TexEnvFunc(env, C3D_RGB, GPU_MULTIPLY_ADD);
					C3D_TexEnvSrc(env, C3D_Alpha, GPU_PREVIOUS, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
					C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
					C3D_TexEnvColor(env, 0xFF00FF00);	// Green = 1
				}
				{
					// Stage 2: previous + (0, 0, texture.g)
					C3D_TexEnv* env = C3D_GetTexEnv(2);
					C3D_TexEnvInit(env);
					C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_CONSTANT, GPU_PREVIOUS);
					C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_G, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR);
					C3D_TexEnvFunc(env, C3D_RGB, GPU_MULTIPLY_ADD);
					C3D_TexEnvSrc(env, C3D_Alpha, GPU_PREVIOUS, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
					C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
					C3D_TexEnvColor(env, 0xFFFF0000);	// Blue = 1
				}
				{
					// Stage 3: the tint (night mode), previous * constant color
					C3D_TexEnv* env = C3D_GetTexEnv(3);
					C3D_TexEnvInit(env);
					if (getTint() != 0xFFFFFFFF)
					{
						C3D_TexEnvSrc(env, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT, GPU_PRIMARY_COLOR);
						C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
						C3D_TexEnvSrc(env, C3D_Alpha, GPU_PREVIOUS, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
						C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
						C3D_TexEnvColor(env, getTint());
					}
				}
				for (int stage = 4; stage < 6; ++stage)
				{
					// Pass-through for the remaining stages
					C3D_TexEnvInit(C3D_GetTexEnv(stage));
				}
			}

			void addVertex(float x, float y, float u, float v)
			{
				C3D_ImmSendAttrib(x, y, 0.5f, 0.0f);
				C3D_ImmSendAttrib(u, v, 0.0f, 0.0f);
			}

			// For everything that belongs to the game's picture; here y already goes upwards
			void addSwayingVertex(float x, float y, float u, float v)
			{
				if (gZoom > 1.0f)
				{
					x = (float)(SCREEN_WIDTH / 2) + (x - gZoomX) * gZoom;
					y = (float)(SCREEN_HEIGHT / 2) + (y - gZoomY) * gZoom;
				}
				if (gSwaying)
				{
					const float dx = x - (float)(SCREEN_WIDTH / 2) + gSwayWave * std::sin(y * 0.05f + gSwayPhase);
					const float dy = y - (float)(SCREEN_HEIGHT / 2);
					x = (float)(SCREEN_WIDTH / 2) + dx * gSwayCos - dy * gSwaySin;
					y = (float)(SCREEN_HEIGHT / 2) + dx * gSwaySin + dy * gSwayCos;
				}
				addVertex(x, y, u, v);
			}

			// In pixels from the top left, mirrored just like the frame
			void addOverlayVertex(float x, float y)
			{
				addSwayingVertex(gFlipX ? ((float)SCREEN_WIDTH - x) : x, gFlipY ? y : ((float)SCREEN_HEIGHT - y), 0.0f, 0.0f);
			}

			void setOverlayColor(u32 color)
			{
				C3D_TexEnv* env = C3D_GetTexEnv(0);
				C3D_TexEnvInit(env);
				C3D_TexEnvSrc(env, C3D_Both, GPU_CONSTANT, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
				C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
				C3D_TexEnvColor(env, color);	// Format 0xAABBGGRR
			}

			void drawRing(float innerRadius, float outerRadius)
			{
				const int SEGMENTS = 48;
				C3D_ImmDrawBegin(GPU_TRIANGLE_STRIP);
				for (int k = 0; k <= SEGMENTS; ++k)
				{
					const float angle = (float)(k % SEGMENTS) * (6.2831853f / (float)SEGMENTS);
					const float dx = std::cos(angle);
					const float dy = std::sin(angle);
					addOverlayVertex(gLightX + dx * innerRadius, gLightY + dy * innerRadius);
					addOverlayVertex(gLightX + dx * outerRadius, gLightY + dy * outerRadius);
				}
				C3D_ImmDrawEnd();
			}

			// Only while the GPU isn't drawing
			void updateImageTexture()
			{
				if (gNewImage.empty())
					return;
				if (!gHasImageTexture)
				{
					gHasImageTexture = C3D_TexInit(&gImageTexture, IMAGE_WIDTH, IMAGE_HEIGHT, GPU_RGBA8);
					if (!gHasImageTexture)
					{
						gNewImage.clear();
						return;
					}
					C3D_TexSetFilter(&gImageTexture, GPU_NEAREST, GPU_NEAREST);
					C3D_TexSetWrap(&gImageTexture, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
				}

				// Textures are made of 8 x 8 pixel tiles, with the pixels in there in Z-order, and their bytes the other way round
				u32* output = (u32*)gImageTexture.data;
				for (int y = 0; y < IMAGE_HEIGHT; ++y)
				{
					for (int x = 0; x < IMAGE_WIDTH; ++x)
					{
						const int inTile = (x & 1) | ((y & 1) << 1) | ((x & 2) << 1) | ((y & 2) << 2) | ((x & 4) << 2) | ((y & 4) << 3);
						output[((y >> 3) * (IMAGE_WIDTH >> 3) + (x >> 3)) * 64 + inTile] = __builtin_bswap32(gNewImage[(size_t)(x + y * IMAGE_WIDTH)]);
					}
				}
				C3D_TexFlush(&gImageTexture);
				gNewImage.clear();
				gNewImage.shrink_to_fit();
			}

			void drawImageParts()
			{
				if (gNumImageParts == 0 || !gHasImageTexture)
					return;

				C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ZERO);
				C3D_TexBind(0, &gImageTexture);
				C3D_TexEnv* env = C3D_GetTexEnv(0);
				C3D_TexEnvInit(env);
				C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_CONSTANT, GPU_PRIMARY_COLOR);
				C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);
				for (int stage = 1; stage < 6; ++stage)
					C3D_TexEnvInit(C3D_GetTexEnv(stage));

				u32 lastColor = 0;
				for (int k = 0; k < gNumImageParts; ++k)
				{
					// The night mode's tint and the alpha, for parts in a row with the same one at once (all of it gets multiplied, as the
					// picture's colors are multiplied with their alpha already)
					const ImagePart& part = gImageParts[k];
					const u32 alpha = (u32)(std::min(std::max(part.mAlpha, 0.0f), 1.0f) * 255.0f + 0.5f);
					u32 color = alpha << 24;
					for (int shift = 0; shift < 24; shift += 8)
						color |= ((((gTint >> shift) & 0xff) * alpha + 127) / 255) << shift;
					if (k == 0 || color != lastColor)
					{
						if (k != 0)
							C3D_ImmDrawEnd();
						lastColor = color;
						C3D_TexEnvColor(C3D_GetTexEnv(0), color);
						C3D_DirtyTexEnv(C3D_GetTexEnv(0));
						C3D_ImmDrawBegin(GPU_TRIANGLES);
					}

					const float u0 = part.mSourceX / (float)IMAGE_WIDTH;
					const float u1 = (part.mSourceX + part.mSourceWidth) / (float)IMAGE_WIDTH;
					const float v0 = 1.0f - part.mSourceY / (float)IMAGE_HEIGHT;		// The first line in memory is at the top end of the coordinates
					const float v1 = 1.0f - (part.mSourceY + part.mSourceHeight) / (float)IMAGE_HEIGHT;
					float x0 = part.mX;
					float x1 = part.mX + part.mWidth;
					float y0 = (float)SCREEN_HEIGHT - part.mY;
					float y1 = (float)SCREEN_HEIGHT - (part.mY + part.mHeight);
					if (part.mInWorld)
					{
						if (gFlipX)
						{
							x0 = (float)SCREEN_WIDTH - x0;
							x1 = (float)SCREEN_WIDTH - x1;
						}
						if (gFlipY)
						{
							y0 = (float)SCREEN_HEIGHT - y0;
							y1 = (float)SCREEN_HEIGHT - y1;
						}
						x0 += gShakeX;
						x1 += gShakeX;
						y0 -= gShakeY;
						y1 -= gShakeY;
					}
					void (*add)(float, float, float, float) = part.mInWorld ? &addSwayingVertex : &addVertex;
					add(x0, y0, u0, v0);
					add(x1, y0, u1, v0);
					add(x0, y1, u0, v1);
					add(x0, y1, u0, v1);
					add(x1, y0, u1, v0);
					add(x1, y1, u1, v1);
				}
				C3D_ImmDrawEnd();
			}

			void drawOverlays()
			{
				if (!gLightEnabled && gNumStreaks == 0)
					return;

				C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ZERO);
				for (int stage = 1; stage < 6; ++stage)
					C3D_TexEnvInit(C3D_GetTexEnv(stage));

				if (gNumStreaks > 0)
				{
					setOverlayColor(0x73FFFFFF);
					C3D_ImmDrawBegin(GPU_TRIANGLES);
					for (int k = 0; k < gNumStreaks; ++k)
					{
						const Streak& streak = gStreaks[k];
						const float x2 = streak.mX + streak.mLength;
						const float y2 = streak.mY + 1.0f;
						addOverlayVertex(streak.mX, streak.mY);
						addOverlayVertex(x2, streak.mY);
						addOverlayVertex(streak.mX, y2);
						addOverlayVertex(streak.mX, y2);
						addOverlayVertex(x2, streak.mY);
						addOverlayVertex(x2, y2);
					}
					C3D_ImmDrawEnd();
				}
				if (gLightEnabled)
				{
					// The edge of the light is half dark
					const float EDGE = 10.0f;
					setOverlayColor(0x80000000);
					drawRing(std::max(gLightRadius - EDGE, 0.0f), gLightRadius);
					setOverlayColor(0xFF000000);
					drawRing(gLightRadius, gLightRadius + 2000.0f);
				}
			}
		}

		void setTint(uint8_t red, uint8_t green, uint8_t blue)
		{
			gTint = 0xFF000000 | ((u32)blue << 16) | ((u32)green << 8) | (u32)red;		// Format 0xAABBGGRR
		}

		void setEffects(uint32_t tint, bool flipX, bool flipY)
		{
			gEffectTint = tint | 0xFF000000;
			gFlipX = flipX;
			gFlipY = flipY;
		}

		void setLight(bool enabled, float centerX, float centerY, float radius)
		{
			gLightEnabled = enabled;
			gLightX = centerX;
			gLightY = centerY;
			gLightRadius = radius;
		}

		void setShake(float x, float y)
		{
			gShakeX = x;
			gShakeY = y;
		}

		void setSway(float angle, float wave, float phase)
		{
			gSwaying = (angle != 0.0f || wave != 0.0f);
			gSwaySin = std::sin(angle);
			gSwayCos = std::cos(angle);
			gSwayWave = wave;
			gSwayPhase = phase;
		}

		void setZoom(float zoom, float centerX, float centerY, float border)
		{
			// Not beyond the picture's edges; vertical positions go upwards here (see "addOverlayVertex")
			gZoom = std::max(zoom, 1.0f);
			const float halfWidth = (float)(SCREEN_WIDTH / 2) / gZoom;
			const float halfHeight = (float)(SCREEN_HEIGHT / 2) / gZoom;
			gZoomX = std::max(halfWidth, std::min(gFlipX ? ((float)SCREEN_WIDTH - centerX) : centerX, (float)SCREEN_WIDTH - halfWidth));
			const float lowest = std::min(halfHeight + border, (float)(SCREEN_HEIGHT / 2));
			gZoomY = std::max(lowest, std::min(gFlipY ? centerY : ((float)SCREEN_HEIGHT - centerY), (float)SCREEN_HEIGHT - lowest));
		}

		void clearStreaks()
		{
			gNumStreaks = 0;
		}

		void addStreak(float x, float y, float length)
		{
			if (gNumStreaks < MAX_STREAKS)
			{
				gStreaks[gNumStreaks] = Streak { x, y, length };
				++gNumStreaks;
			}
		}

		void setImage(const uint32_t* pixels, int width, int height)
		{
			gNewImage.assign((size_t)(IMAGE_WIDTH * IMAGE_HEIGHT), 0);
			for (int y = 0; y < std::min(height, IMAGE_HEIGHT); ++y)
				memcpy(&gNewImage[(size_t)(y * IMAGE_WIDTH)], pixels + y * width, (size_t)std::min(width, IMAGE_WIDTH) * 4);
		}

		void clearImageParts()
		{
			gNumImageParts = 0;
		}

		void addImagePart(int sourceX, int sourceY, int width, int height, float x, float y)
		{
			ImagePart part;
			part.mSourceX = (float)sourceX;
			part.mSourceY = (float)sourceY;
			part.mSourceWidth = part.mWidth = (float)width;
			part.mSourceHeight = part.mHeight = (float)height;
			part.mX = x;
			part.mY = y;
			addImagePart(part);
		}

		void addImagePart(const ImagePart& part)
		{
			if (gNumImageParts < MAX_IMAGE_PARTS && part.mAlpha > 0.0f)
			{
				gImageParts[gNumImageParts] = part;
				++gNumImageParts;
			}
		}

		void shutdown()
		{
			// When the app gets closed from the HOME Menu, it doesn't own the GPU anymore: waiting for it could take forever.
			// The system frees everything when the process ends anyway.
			if (gState == State::READY && aptIsActive() && !aptShouldClose())
			{
				// Wait until the GPU is done with the last frame before freeing anything it may still use
				C3D_FrameSync();
				for (C3D_Tex& texture : gTextures)
					C3D_TexDelete(&texture);
				if (gHasImageTexture)
				{
					C3D_TexDelete(&gImageTexture);
					gHasImageTexture = false;
				}
				if (nullptr != gStagingBuffer)
				{
					linearFree(gStagingBuffer);
					gStagingBuffer = nullptr;
				}
				shaderProgramFree(&gProgram);
				if (nullptr != gShaderDvlb)
				{
					DVLB_Free(gShaderDvlb);
					gShaderDvlb = nullptr;
				}
				if (nullptr != gTarget)
				{
					C3D_RenderTargetDelete(gTarget);
					gTarget = nullptr;
				}
				C3D_Fini();
			}
			gState = State::FAILED;		// Don't initialize again
		}

		bool present(const void* pixels, int width, int height, int pitchBytes, int targetX, int targetY, int targetWidth, int targetHeight)
		{
			if (gState == State::UNINITIALIZED)
			{
				gState = initialize() ? State::READY : State::FAILED;
			}
			if (gState != State::READY)
				return false;

			// While the app is suspended (HOME Menu) or being closed, the screens and the GPU belong to the system:
			// don't touch them, just drop the frame (and don't let the caller fall back to presenting via SDL either)
			if (!aptIsActive() || aptShouldClose())
				return true;
			n3ds::screenshot::onPresent(pixels, width, height, pitchBytes);		// If L + R was pressed: the frame as the game drew it
			n3ds::bugreport::onPresent(pixels, width, height, pitchBytes);		// The last 10 seconds, for a bug report
			if (width <= 0 || height <= 0 || width > TEXTURE_WIDTH || height > TEXTURE_HEIGHT || targetWidth <= 0 || targetHeight <= 0 || targetX < 0 || targetY < 0 || targetX + targetWidth > SCREEN_WIDTH || targetY + targetHeight > SCREEN_HEIGHT)
				return false;

			// Copy the frame into linear memory and let the GPU's DMA convert it into the texture layout.
			// The texture used two frames ago is not in use by the GPU anymore at this point, as starting the previous frame waited for it.
			//  -> The frame gets placed vertically centered in the texture: the texture coordinates below then address the same rows
			//     no matter in which vertical direction the texture rows are counted (see there)
			const int firstRow = (TEXTURE_HEIGHT - height) / 2;
			N3DS_PROFILE_BEGIN(PRESENT_COPY);
			const int lineBytes = width * 4;
			const bool dmaCopy = (osConvertVirtToPhys(pixels) != 0) && (((size_t)pixels & 0x0f) == 0) && ((lineBytes & 0x0f) == 0) && ((pitchBytes & 0x0f) == 0) && (pitchBytes >= lineBytes);
			if (dmaCopy)
			{
				// The frame is in linear memory (big bitmaps are, see rmx's Bitmap): the GPU's DMA copies its lines into the staging
				// buffer, with the gaps for the wider texture, instead of the CPU - which only needs to write its cache back first
				//  -> Line sizes and gaps are in units of 16 bytes
				GSPGPU_FlushDataCache(pixels, pitchBytes * height);
				C3D_SyncTextureCopy((u32*)pixels, GX_BUFFER_DIM(lineBytes >> 4, (pitchBytes - lineBytes) >> 4),
									&gStagingBuffer[firstRow * TEXTURE_WIDTH], GX_BUFFER_DIM(lineBytes >> 4, (TEXTURE_WIDTH * 4 - lineBytes) >> 4),
									lineBytes * height, GX_TRANSFER_RAW_COPY(1));
			}
			else
			{
				const u8* source = (const u8*)pixels;
				for (int y = 0; y < height; ++y)
				{
					memcpy(&gStagingBuffer[(firstRow + y) * TEXTURE_WIDTH], source + y * pitchBytes, lineBytes);
				}
				GSPGPU_FlushDataCache(gStagingBuffer, TEXTURE_WIDTH * TEXTURE_HEIGHT * 4);
			}
			N3DS_PROFILE_END(PRESENT_COPY);

			gCurrentTexture = 1 - gCurrentTexture;
			C3D_Tex& texture = gTextures[gCurrentTexture];
			N3DS_PROFILE_BEGIN(PRESENT_UPLOAD);
			C3D_SyncDisplayTransfer(gStagingBuffer, GX_BUFFER_DIM(TEXTURE_WIDTH, TEXTURE_HEIGHT), (u32*)texture.data, GX_BUFFER_DIM(TEXTURE_WIDTH, TEXTURE_HEIGHT), TEXTURE_TRANSFER_FLAGS);
			N3DS_PROFILE_END(PRESENT_UPLOAD);

			// Draw the frame as one quad, 1:1 with nearest sampling, so each screen pixel gets exactly one frame pixel
			//  -> No C3D_FRAME_SYNCDRAW: that waits for the next screen refresh (i.e. V-Sync), which locks the frame rate to 30 FPS
			//     as soon as a frame takes slightly longer than 16.7 ms. Instead, only wait for the GPU to be finished with the previous frame.
			N3DS_PROFILE_BEGIN(PRESENT_GPU_WAIT);
			C3D_FrameBegin(0);
			N3DS_PROFILE_END(PRESENT_GPU_WAIT);
			updateImageTexture();
			C3D_RenderTargetClear(gTarget, C3D_CLEAR_ALL, 0x000000FF, 0);
			C3D_FrameDrawOn(gTarget);
			const GPU_TEXTURE_FILTER_PARAM filter = (gZoom > 1.0f) ? GPU_LINEAR : GPU_NEAREST;		// Enlarged a bit, the pixels would all be of different sizes
			C3D_TexSetFilter(&texture, filter, filter);
			setupRenderState(texture);

			// Texture coordinates, in texels:
			//  - The frame's lines are in texel rows firstRow ... firstRow + height - 1, counted from the top. As the frame is centered,
			//    this range is the same when counting from the bottom (for even height differences, which is the case for 224 and 240 lines).
			//    Earlier versions assumed the rows were counted from the bottom (due to the vertical flip of the transfer), which turned out
			//    wrong on actual hardware / Citra: the picture was shifted up by (TEXTURE_HEIGHT - height) lines.
			//  - The software blitter's nearest-neighbor scaling picks source pixel floor(i * source / target) for target pixel i.
			//    The GPU samples at pixel centers, i.e. at (i + 0.5) * source / target + offset. With the offset below, that becomes
			//    floor(i * source / target + epsilon), where epsilon is half the smallest possible distance of i * source / target to the
			//    next integer, so the result is exactly the same - with a safety margin against GPU rounding.
			const auto getOffset = [](int source, int target)  { return -0.5f * (float)source / (float)target + (float)std::gcd(source, target) / (float)(2 * target); };
			const float offsetU = getOffset(width, targetWidth);
			const float offsetV = getOffset(height, targetHeight);

			float u0 = offsetU / (float)TEXTURE_WIDTH;
			float u1 = ((float)width + offsetU) / (float)TEXTURE_WIDTH;
			float vTop    = ((float)firstRow + offsetV) / (float)TEXTURE_HEIGHT;
			float vBottom = ((float)(firstRow + height) + offsetV) / (float)TEXTURE_HEIGHT;
			if (gFlipX)
				std::swap(u0, u1);
			if (gFlipY)
				std::swap(vTop, vBottom);
			//  - Screen positions: y goes upwards in the projection, so the screen's top line is at y = SCREEN_HEIGHT
			const float xLeft   = (float)targetX + gShakeX;
			const float xRight  = (float)(targetX + targetWidth) + gShakeX;
			const float yTop    = (float)(SCREEN_HEIGHT - targetY) - gShakeY;
			const float yBottom = (float)(SCREEN_HEIGHT - targetY - targetHeight) - gShakeY;

			C3D_ImmDrawBegin(GPU_TRIANGLE_STRIP);
			const int rows = gSwaying ? 30 : 1;		// The waves need some more lines
			for (int k = 0; k <= rows; ++k)
			{
				const float t = (float)k / (float)rows;
				const float y = (k == rows) ? yBottom : (yTop + (yBottom - yTop) * t);
				const float v = (k == rows) ? vBottom : (vTop + (vBottom - vTop) * t);
				addSwayingVertex(xLeft, y, u0, v);
				addSwayingVertex(xRight, y, u1, v);
			}
			C3D_ImmDrawEnd();
			drawOverlays();
			drawImageParts();

			// The buffer swap for the previous frame was requested when the GPU finished it (at the latest when "C3D_FrameBegin" returned),
			// and only takes effect at the next screen refresh. Before this frame gets transferred into the framebuffer, make sure it was
			// applied, so that the buffer still on screen never gets overwritten. GSP tells whether a requested swap is still pending,
			// so this only waits when really needed - unlike V-Sync, it doesn't lock the frame rate to 60 / 30 FPS.
			//  -> Limited to a few screen refreshes: if the swap doesn't happen (e.g. the app just lost the screens to the system),
			//     never wait forever
			N3DS_PROFILE_BEGIN(PRESENT_SWAP_WAIT);
			for (int waited = 0; waited < 4 && gspIsPresentPending(GSP_SCREEN_TOP) && aptIsActive(); ++waited)
			{
				gspWaitForVBlank();
			}
			N3DS_PROFILE_END(PRESENT_SWAP_WAIT);

			// GX_CMDLIST_FLUSH: only flush the command list, instead of the CPU cache for the entire linear memory (citro3d's default).
			// The only CPU-written linear memory used for drawing is the staging buffer, which got flushed above already.
			C3D_FrameEnd(GX_CMDLIST_FLUSH);
			return true;
		}
	}
}

#endif
