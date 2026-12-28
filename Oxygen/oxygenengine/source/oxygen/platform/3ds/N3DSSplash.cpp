/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: loading screen, shown from the moment the game opens until its first frame.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSplash.h"
#include "oxygen/platform/3ds/N3DSPixelFont.h"
#if defined(N3DS_GPU_PRESENT)
	#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#endif

#include <3ds.h>
#include <cmath>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "s3air_splash_bin.h"		// The picture: 400 x 240 RGBA, zlib-compressed (see build/_3ds/splash/make_splash.py)


namespace n3ds
{
	namespace splash
	{
		namespace
		{
			const constexpr int WIDTH = 400;
			const constexpr int HEIGHT = 240;

			uint64_t gStartupTicks[_NUM_STAGES];	// Zero-initialized (no constructor), so usable before static initialization

			// Runs at the very start of the C++ static initialization (lowest allowed priority number = first)
			__attribute__((constructor(101))) void markStaticInitStart()
			{
				gStartupTicks[STAGE_STATIC_INIT] = svcGetSystemTick();
			}

			uint8* gPixels = nullptr;		// RGBA, i.e. the software drawer's ABGR8888 format
			bool gOwnGraphics = false;

			// ----- Bottom screen -----

			const constexpr int BOTTOM_WIDTH = 320;

			constexpr u32 rgb(u32 hex)  { return 0xff000000 | ((hex & 0xff) << 16) | (hex & 0xff00) | (hex >> 16 & 0xff); }

			u32 mix(u32 a, u32 b, int share)		// Of 256, for b
			{
				const u32 rb = (((a & 0xff00ff) * (u32)(256 - share) + (b & 0xff00ff) * (u32)share) >> 8) & 0xff00ff;
				const u32 g = (((a & 0x00ff00) * (u32)(256 - share) + (b & 0x00ff00) * (u32)share) >> 8) & 0x00ff00;
				return 0xff000000 | rb | g;
			}

			void drawHexagon(u32* pixels, int centerX, int centerY, float size, u32 color, int lit)		// "lit" from 0 to 256, or -1 for just an outline
			{
				for (int y = std::max(centerY - (int)size, 0); y <= std::min(centerY + (int)size, HEIGHT - 1); ++y)
				{
					for (int x = std::max(centerX - (int)size, 0); x <= std::min(centerX + (int)size, BOTTOM_WIDTH - 1); ++x)
					{
						const float dx = std::fabs((float)(x - centerX));
						const float dy = std::fabs((float)(y - centerY));
						const float depth = size * 0.866f - std::max(dy, dx * 0.866f + dy * 0.5f);
						if (depth < 0.0f)
							continue;
						u32& pixel = pixels[x + y * BOTTOM_WIDTH];
						if (lit < 0)
							pixel = (depth < 2.5f) ? mix(pixel, color, (depth < 1.0f || depth >= 2.0f) ? 30 : 70) : pixel;
						else if (depth < 1.0f)
							pixel = mix(pixel, mix(rgb(0), color, 90), 200);
						else if (depth < 2.8f)
							pixel = mix(mix(rgb(0), color, 110), mix(color, rgb(0xffffff), 80), lit);
						else if (depth < 4.2f)
							pixel = mix(rgb(0), color, 50);
						else
							pixel = mix(mix(mix(rgb(0), color, 30), color, lit * 7 / 8), rgb(0xffffff), std::max((centerY - y) * lit / 200, 0));
					}
				}
			}

			void printCentered(u32* pixels, int y, const char* text, u32 color, u32 outline)
			{
				pixelfont::draw((uint32_t*)pixels, BOTTOM_WIDTH, HEIGHT, (BOTTOM_WIDTH - pixelfont::getWidth(text)) / 2, y, text, color, outline);
			}

			void drawBottom(u32* pixels, int step)
			{
				const u32 line = rgb(0x3aa0ff);
				for (int y = 0; y < HEIGHT; ++y)
				{
					u32 color = mix(rgb(0x030a1e), line, std::max(34 - y / 5, 6));
					if (y % 2 == 1)
						color = mix(color, rgb(0), 60);
					for (int x = 0; x < BOTTOM_WIDTH; ++x)
						pixels[x + y * BOTTOM_WIDTH] = color;
				}
				// The six around the middle, clockwise from the top; two for each part of the Gear. And empty ones everywhere else
				static const int STEPS[6][2] = { { 0, -2 }, { 1, -1 }, { 1, 1 }, { 0, 2 }, { -1, 1 }, { -1, -1 } };		// In columns and half rows
				static const u32 COLORS[6] = { rgb(0x2878ff), rgb(0x2878ff), rgb(0xffc818), rgb(0xffc818), rgb(0xf83850), rgb(0xf83850) };
				const int centerX = 160;
				const int centerY = 112;
				for (int column = -5; column <= 5; ++column)
				{
					for (int row = -6; row <= 6; ++row)
					{
						const int y = centerY + row * 21;
						if (((column + row) & 1) == 0 && std::abs(column) + std::abs(row) > 2 && y > 40 && y < 185)
							drawHexagon(pixels, centerX + column * 36, y, 23.0f, line, -1);
					}
				}
				for (int k = 0; k < 6; ++k)
					drawHexagon(pixels, centerX + STEPS[k][0] * 36, centerY + STEPS[k][1] * 21, 23.0f, COLORS[k], (k < step) ? 230 : 20);

				// A ring in the middle
				drawHexagon(pixels, centerX, centerY, 23.0f, line, 40);
				for (int y = -12; y <= 12; ++y)
				{
					for (int x = -12; x <= 12; ++x)
					{
						const float off = std::fabs(std::sqrt((float)(x * x + y * y)) - 8.0f);
						if (off < 3.6f)
							pixels[centerX + x + (centerY + y) * BOTTOM_WIDTH] = (off > 2.4f) ? rgb(0x402800) : (x + y < -6) ? rgb(0xfff8b0) : (x + y > 5) ? rgb(0xf0a018) : rgb(0xffdc30);
					}
				}

				for (int x = 0; x < BOTTOM_WIDTH; ++x)
				{
					pixels[x + 26 * BOTTOM_WIDTH] = mix(rgb(0), line, 150);
					pixels[x + 189 * BOTTOM_WIDTH] = mix(rgb(0), line, 150);
				}
				const u32 white = rgb(0xffffff);
				const u32 light = mix(line, white, 130);
				printCentered(pixels, 10, "SONIC 3 A.I.R. FOR NEW 3DS", white, rgb(0x0a2a60));
				printCentered(pixels, 199, "UNOFFICIAL PORT BY HECCFLUFFIN", light, 0);
				printCentered(pixels, 212, "ORIGINAL GAME: EUKARYOT & CONTRIBUTORS", light, 0);
				printCentered(pixels, 226, "BUILD " S3AIR_3DS_BUILD_ID, mix(rgb(0), light, 150), 0);
			}

			void drawModProgress(u32* pixels, const char* name, const char* text, const char* note, float progress, int seconds)
			{
				const u32 line = rgb(0x3aa0ff);
				const u32 white = rgb(0xffffff);
				const u32 gold = rgb(0xffdc30);
				for (int y = 0; y < HEIGHT; ++y)
				{
					u32 color = mix(rgb(0x030a1e), line, std::max(34 - y / 5, 6));
					if (y % 2 == 1)
						color = mix(color, rgb(0), 60);
					for (int x = 0; x < BOTTOM_WIDTH; ++x)
						pixels[x + y * BOTTOM_WIDTH] = color;
				}
				for (int column = -5; column <= 5; ++column)
				{
					for (int row = -6; row <= 6; ++row)
					{
						if (((column + row) & 1) == 0)
							drawHexagon(pixels, 160 + column * 36, 112 + row * 21, 23.0f, line, -1);
					}
				}

				// A panel for the texts, with corners cut off like the Gear's
				for (int y = 34; y < 206; ++y)
				{
					const int cut = std::max(std::max(42 - y, y - 197), 0);
					for (int x = 16 + cut; x < 304 - cut; ++x)
					{
						const bool isEdge = (y == 34 || y == 205 || x == 16 + cut || x == 303 - cut);
						pixels[x + y * BOTTOM_WIDTH] = isEdge ? mix(rgb(0), line, 200) : mix(pixels[x + y * BOTTOM_WIDTH], rgb(0x020614), 205);
					}
				}
				printCentered(pixels, 14, "GETTING YOUR MODS READY", white, rgb(0x0a2a60));

				// A ring that turns
				const float width = std::fabs(std::cos((float)(svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000) % 1600) * 0.0039270f)) * 0.9f + 0.1f;
				for (int y = -13; y <= 13; ++y)
				{
					for (int x = -13; x <= 13; ++x)
					{
						const float across = (float)x / width;
						const float off = std::fabs(std::sqrt(across * across + (float)(y * y)) - 9.0f);
						if (off < 3.6f)
							pixels[160 + x + (58 + y) * BOTTOM_WIDTH] = (off > 2.4f) ? rgb(0x402800) : (x + y < -6) ? rgb(0xfff8b0) : (x + y > 5) ? rgb(0xf0a018) : gold;
					}
				}

				// Long names lose their end
				std::string shown = name;
				while (!shown.empty() && pixelfont::getWidth(shown.c_str()) > 268)
					shown.pop_back();
				printCentered(pixels, 82, shown.c_str(), gold, rgb(0x402800));
				printCentered(pixels, 97, text, white, 0);

				const int filled = (int)(264.0f * std::min(std::max(progress, 0.0f), 1.0f));
				for (int y = 0; y < 16; ++y)
				{
					for (int x = 0; x < 268; ++x)
					{
						const bool isEdge = (y == 0 || y == 15 || x == 0 || x == 267);
						u32 color = isEdge ? line : rgb(0x0a1a3a);
						if (!isEdge && y > 1 && y < 14 && x > 1 && x - 2 < filled)
							color = mix((((x + y) / 8) & 1) ? rgb(0x2878ff) : rgb(0x4a96ff), white, std::max(70 - y * 9, 0));
						pixels[26 + x + (116 + y) * BOTTOM_WIDTH] = color;
					}
				}
				char counter[32];
				snprintf(counter, sizeof(counter), "%d:%02d", seconds / 60, seconds % 60);
				printCentered(pixels, 137, counter, white, 0);

				const u32 light = mix(line, white, 130);
				if (note[0] != 0)
				{
					// In lines that fit
					std::string rest = note;
					for (int y = 158; y < 196 && !rest.empty(); y += 12)
					{
						size_t length = rest.length();
						while (length > 0 && pixelfont::getWidth(rest.substr(0, length).c_str()) > 272)
						{
							const size_t space = rest.rfind(' ', length - 1);
							length = (space == std::string::npos || space == 0) ? length - 1 : space;
						}
						printCentered(pixels, y, rest.substr(0, length).c_str(), rgb(0xffb060), 0);
						rest.erase(0, (length < rest.length()) ? length + 1 : length);
					}
				}
				else
				{
					printCentered(pixels, 162, "Large mods can take a minute or two.", light, 0);
					printCentered(pixels, 176, "Nothing's frozen as long as the ring turns!", light, 0);
				}
				printCentered(pixels, 220, "BUILD " S3AIR_3DS_BUILD_ID, mix(rgb(0), light, 150), 0);
			}

			void putOnBottomScreen(const u32* pixels)
			{
				// Later, it's the format the controls and the console use, so nothing needs to change for them
				const GSPGPU_FramebufferFormat format = gOwnGraphics ? GSP_BGR8_OES : GSP_RGB565_OES;
				if (gfxGetScreenFormat(GFX_BOTTOM) != format)
					gfxSetScreenFormat(GFX_BOTTOM, format);
				gfxSetDoubleBuffering(GFX_BOTTOM, false);
				u16 width = 0;
				u16 height = 0;
				u8* framebuffer = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &width, &height);
				if (nullptr != framebuffer && width == HEIGHT && height == BOTTOM_WIDTH)
				{
					for (int x = 0; x < BOTTOM_WIDTH; ++x)
					{
						for (int y = 0; y < HEIGHT; ++y)
						{
							const u32 color = pixels[x + y * BOTTOM_WIDTH];
							const int index = x * HEIGHT + (HEIGHT - 1 - y);
							if (format == GSP_BGR8_OES)
							{
								framebuffer[index * 3] = (u8)(color >> 16);
								framebuffer[index * 3 + 1] = (u8)(color >> 8);
								framebuffer[index * 3 + 2] = (u8)color;
							}
							else
							{
								((u16*)framebuffer)[index] = (u16)(((color & 0xf8) << 8) | ((color >> 5) & 0x7e0) | ((color >> 19) & 0x1f));
							}
						}
					}
					GSPGPU_FlushDataCache(framebuffer, (u32)width * height * ((format == GSP_BGR8_OES) ? 3 : 2));
					gfxScreenSwapBuffers(GFX_BOTTOM, false);
				}
			}

			bool decompress()
			{
				if (nullptr != gPixels)
					return true;
				const uLongf expectedSize = WIDTH * HEIGHT * 4;
				gPixels = (uint8*)malloc(expectedSize);
				if (nullptr == gPixels)
					return false;
				uLongf size = expectedSize;
				if (uncompress(gPixels, &size, s3air_splash_bin, s3air_splash_bin_size) != Z_OK || size != expectedSize)
				{
					free(gPixels);
					gPixels = nullptr;
					return false;
				}
				return true;
			}
		}

		void showEarly()
		{
			if (!decompress())
				return;

			gfxInitDefault();		// Top and bottom framebuffers in BGR8
			gOwnGraphics = true;
			gfxSetDoubleBuffering(GFX_TOP, false);

			// The top screen's framebuffer is rotated: 240 x 400, stored column by column, starting at the bottom left
			u16 width = 0;
			u16 height = 0;
			u8* framebuffer = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, &width, &height);
			if (nullptr != framebuffer && width == HEIGHT && height == WIDTH)
			{
				for (int x = 0; x < WIDTH; ++x)
				{
					u8* column = &framebuffer[x * HEIGHT * 3];
					for (int y = 0; y < HEIGHT; ++y)
					{
						const uint8* src = &gPixels[(y * WIDTH + x) * 4];
						u8* dst = &column[(HEIGHT - 1 - y) * 3];
						dst[0] = src[2];	// B
						dst[1] = src[1];	// G
						dst[2] = src[0];	// R
					}
				}
			}

			gfxFlushBuffers();
			gfxScreenSwapBuffers(GFX_TOP, false);
			showProgress(1);
			gspWaitForVBlank();
			markStartup(STAGE_LOADING_SCREEN);
		}

		void showProgress(int step)
		{
			if (!gOwnGraphics && !aptIsActive())		// The screen belongs to the system then
				return;
			u32* pixels = (u32*)malloc(BOTTOM_WIDTH * HEIGHT * 4);
			if (nullptr == pixels)
				return;
			drawBottom(pixels, step);
			putOnBottomScreen(pixels);
			free(pixels);
		}

		void showModProgress(const char* name, const char* text, const char* note, float progress, int seconds)
		{
			if (!gOwnGraphics && !aptIsActive())
				return;
			u32* pixels = (u32*)malloc(BOTTOM_WIDTH * HEIGHT * 4);
			if (nullptr == pixels)
				return;
			drawModProgress(pixels, name, text, note, progress, seconds);
			putOnBottomScreen(pixels);
			free(pixels);
		}

		void markStartup(StartupStage stage)
		{
			gStartupTicks[stage] = svcGetSystemTick();
		}

		void logStartupTimes()
		{
			markStartup(STAGE_LOGGING);
			const auto ms = [](StartupStage from, StartupStage to) -> double
			{
				if (gStartupTicks[from] == 0 || gStartupTicks[to] == 0)
					return -1.0;
				return (double)(gStartupTicks[to] - gStartupTicks[from]) * 1000.0 / (double)SYSCLOCK_ARM11;
			};
			char text[256];
			snprintf(text, sizeof(text), "Startup timing (ms): memory setup -> static init %.0f, static init -> main %.0f, main -> loading screen visible %.0f, loading screen -> logging %.0f",
					 ms(STAGE_MEMORY_SETUP, STAGE_STATIC_INIT), ms(STAGE_STATIC_INIT, STAGE_MAIN), ms(STAGE_MAIN, STAGE_LOADING_SCREEN), ms(STAGE_LOADING_SCREEN, STAGE_LOGGING));
			RMX_LOG_INFO(text);
		}

		void endEarly()
		{
			if (gOwnGraphics)
			{
				// Clear the framebuffers before releasing them: SDL's graphics setup reuses this memory without clearing it, and would
				// otherwise show the loading screen's BGR8 pixels interpreted as RGBA8 - a glitched mess - until the first frame
				for (gfxScreen_t screen : { GFX_TOP, GFX_BOTTOM })
				{
					u16 width = 0;
					u16 height = 0;
					u8* framebuffer = gfxGetFramebuffer(screen, GFX_LEFT, &width, &height);
					if (nullptr != framebuffer)
					{
						memset(framebuffer, 0, (size_t)width * height * 3);
						GSPGPU_FlushDataCache(framebuffer, (u32)width * height * 3);
					}
				}
				gfxScreenSwapBuffers(GFX_TOP, false);
				gfxScreenSwapBuffers(GFX_BOTTOM, false);
				gspWaitForVBlank();

				gfxExit();
				gOwnGraphics = false;
			}
		}

		void showAfterVideoInit()
		{
			if (nullptr == gPixels)
				return;
		#if defined(N3DS_GPU_PRESENT)
			// Twice: the top screen alternates between two framebuffers, both should show the loading screen until the first game frame
			for (int k = 0; k < 2; ++k)
			{
				n3ds::gpu::present(gPixels, WIDTH, HEIGHT, WIDTH * 4, 0, 0, WIDTH, HEIGHT);
				gspWaitForVBlank();
			}
		#endif
			free(gPixels);
			gPixels = nullptr;
		}
	}
}

#endif
