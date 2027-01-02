/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: screenshots (L + R).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSScreenshot.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSBugReport.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <3ds.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <stdio.h>
#include <sys/stat.h>
#include <zlib.h>


namespace n3ds
{
	namespace screenshot
	{
		namespace
		{
			bool gRequested = false;
			bool gSaving = false;		// One at a time
			Small gSmall;

			void appendU32(std::vector<uint8_t>& out, uint32_t value)
			{
				out.push_back((uint8_t)(value >> 24));
				out.push_back((uint8_t)(value >> 16));
				out.push_back((uint8_t)(value >> 8));
				out.push_back((uint8_t)value);
			}

			void appendChunk(std::vector<uint8_t>& out, const char* type, const uint8_t* data, size_t size)
			{
				appendU32(out, (uint32_t)size);
				const size_t start = out.size();
				out.insert(out.end(), type, type + 4);
				if (size > 0)
					out.insert(out.end(), data, data + size);
				appendU32(out, (uint32_t)crc32(0, &out[start], (uInt)(out.size() - start)));
			}

			// The picture, as RGB. One below the other makes both screens, with the smaller one in the middle
			struct Picture
			{
				std::vector<uint8_t> mPixels;
				int mWidth = 0;
				int mHeight = 0;
			};

			// A plain RGB PNG, with zlib (thread-safe, unlike sharing the engine's codecs), row by row to go easy on the memory
			bool encodePNG(const Picture* const* pictures, int count, std::vector<uint8_t>& outPNG)
			{
				int width = 0;
				int height = 0;
				for (int k = 0; k < count; ++k)
				{
					width = std::max(width, pictures[k]->mWidth);
					height += pictures[k]->mHeight;
				}
				static const uint8_t SIGNATURE[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
				outPNG.assign(SIGNATURE, SIGNATURE + 8);
				std::vector<uint8_t> header;
				appendU32(header, (uint32_t)width);
				appendU32(header, (uint32_t)height);
				header.insert(header.end(), { 8, 2, 0, 0, 0 });		// 8 bits per channel, RGB, deflate, standard filters, no interlace
				appendChunk(outPNG, "IHDR", header.data(), header.size());

				z_stream stream;
				memset(&stream, 0, sizeof(stream));
				if (deflateInit(&stream, 6) != Z_OK)
					return false;
				std::vector<uint8_t> row((size_t)width * 3 + 1);		// Filter type 0 ("none"), then the pixels
				std::vector<uint8_t> part(16 * 1024);
				bool success = true;
				for (int k = 0; k < count && success; ++k)
				{
					const Picture& picture = *pictures[k];
					const size_t left = (size_t)((width - picture.mWidth) / 2) * 3;
					memset(row.data(), 0, row.size());
					for (int y = 0; y < picture.mHeight && success; ++y)
					{
						memcpy(&row[1 + left], &picture.mPixels[(size_t)y * picture.mWidth * 3], (size_t)picture.mWidth * 3);
						const bool isLast = (k == count - 1 && y == picture.mHeight - 1);
						stream.next_in = row.data();
						stream.avail_in = (uInt)row.size();
						int result = Z_OK;
						do
						{
							stream.next_out = part.data();
							stream.avail_out = (uInt)part.size();
							result = deflate(&stream, isLast ? Z_FINISH : Z_NO_FLUSH);
							const size_t size = part.size() - stream.avail_out;
							if (size > 0)
								appendChunk(outPNG, "IDAT", part.data(), size);
							success = (result == Z_OK || result == Z_STREAM_END || result == Z_BUF_ERROR);
						}
						while (success && stream.avail_out == 0);
					}
				}
				deflateEnd(&stream);
				appendChunk(outPNG, "IEND", nullptr, 0);
				return success;
			}

			bool save(const std::string& path, const std::vector<uint8_t>& png)
			{
				FILE* file = fopen(path.c_str(), "wb");
				if (nullptr == file)
					return false;
				const bool written = (fwrite(png.data(), 1, png.size(), file) == png.size());
				return (fclose(file) == 0) && written;
			}

			bool readBottomScreen(Picture& outPicture)
			{
				if (gfxGetScreenFormat(GFX_BOTTOM) != GSP_RGB565_OES)
					return false;
				u16 width = 0;
				u16 height = 0;
				const u16* const framebuffer = (const u16*)gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &width, &height);
				if (nullptr == framebuffer || width != 240 || height != 320)		// The screen lies on its side
					return false;
				outPicture.mWidth = 320;
				outPicture.mHeight = 240;
				outPicture.mPixels.resize(320 * 240 * 3);
				uint8_t* dst = outPicture.mPixels.data();
				for (int y = 0; y < 240; ++y)
				{
					const u16* src = framebuffer + 239 - y;
					for (int x = 0; x < 320; ++x, src += 240, dst += 3)
					{
						const int r = (*src >> 11) & 31;
						const int g = (*src >> 5) & 63;
						const int b = *src & 31;
						dst[0] = (uint8_t)((r << 3) | (r >> 2));
						dst[1] = (uint8_t)((g << 2) | (g >> 4));
						dst[2] = (uint8_t)((b << 3) | (b >> 2));
					}
				}
				return true;
			}

			// A quarter of the size, for the Sonic Gear
			void makeSmall(const Picture& top, const Picture& bottom)
			{
				gSmall.mWidth = 100;
				gSmall.mHeight = 0;
				gSmall.mPixels.clear();
				for (const Picture* picture : { &top, &bottom })
				{
					const int width = std::min(picture->mWidth / 4, 100);
					const int left = (100 - width) / 2;
					for (int y = 0; y + 4 <= picture->mHeight; y += 4)
					{
						const size_t start = gSmall.mPixels.size();
						gSmall.mPixels.resize(start + 100, 0);
						for (int x = 0; x < width; ++x)
						{
							int sums[3] = { 0, 0, 0 };
							for (int k = 0; k < 16; ++k)
							{
								const uint8_t* src = &picture->mPixels[((size_t)(y + k / 4) * picture->mWidth + x * 4 + k % 4) * 3];
								for (int c = 0; c < 3; ++c)
									sums[c] += src[c];
							}
							gSmall.mPixels[start + left + x] = (uint32_t)(sums[0] / 16) << 16 | (uint32_t)(sums[1] / 16) << 8 | (uint32_t)(sums[2] / 16);
						}
						++gSmall.mHeight;
					}
				}
				++gSmall.mNumber;
			}
		}

		void update()
		{
			// L and R together; the second of them just pressed, so holding both doesn't take more
			const u32 held = hidKeysHeld();
			const u32 down = hidKeysDown();
			if ((held & KEY_L) && (held & KEY_R) && (down & (KEY_L | KEY_R)) && !gSaving && features::isOn(features::Feature::SCREENSHOTS))
				gRequested = true;
		}

		const Small& getLatest()
		{
			return gSmall;
		}

		void onPresent(const void* pixels, int width, int height, int pitchBytes)
		{
			if (!gRequested || nullptr == pixels || width <= 0 || height <= 0)
				return;
			gRequested = false;
			gSaving = true;

			// Copy the frame as RGB right away (the game draws the next one into the same memory)
			struct Shot
			{
				Picture mTop;
				Picture mBottom;
			};
			const std::shared_ptr<Shot> shot = std::make_shared<Shot>();
			shot->mTop.mWidth = width;
			shot->mTop.mHeight = height;
			shot->mTop.mPixels.resize((size_t)width * height * 3);
			uint8_t* dst = shot->mTop.mPixels.data();
			for (int y = 0; y < height; ++y)
			{
				const uint8_t* src = (const uint8_t*)pixels + (size_t)y * pitchBytes;
				for (int x = 0; x < width; ++x, src += 4, dst += 3)
				{
					dst[0] = src[0];
					dst[1] = src[1];
					dst[2] = src[2];
				}
			}
			readBottomScreen(shot->mBottom);
			makeSmall(shot->mTop, shot->mBottom);

			// Like a camera flash
			n3ds::notificationlight::flash();

			// File name from the 3DS clock
			const n3ds::profile::LocalTime now = n3ds::profile::getLocalTime();
			char name[64];
			snprintf(name, sizeof(name), "s3air_%04d-%02d-%02d_%02d-%02d", now.mYear, now.mMonth, now.mDay, now.mHour, now.mMinute);

			// Encoding and writing in the background
			struct Result { bool mSuccess = false; std::string mPath; };
			const std::shared_ptr<Result> result = std::make_shared<Result>();
			const std::string baseName = name;
			n3ds::filewriter::runInBackground("saving a screenshot",
				[shot, baseName, result]()
				{
					mkdir("sdmc:/3ds", 0777);
					mkdir("sdmc:/3ds/sonic3air", 0777);
					mkdir(FOLDER, 0777);

					// A free file name: seconds aren't in the clock, so count up
					std::string path;
					for (int number = 1; number < 1000; ++number)
					{
						path = std::string(FOLDER) + baseName + ((number == 1) ? std::string() : ("_" + std::to_string(number))) + ".png";
						struct stat info;
						if (stat(path.c_str(), &info) != 0)
							break;
					}

					std::vector<uint8_t> png;
					const Picture* const pictures[2] = { &shot->mTop, &shot->mBottom };
					result->mSuccess = encodePNG(pictures, 1, png) && save(path, png);
					if (result->mSuccess && shot->mBottom.mWidth > 0 && encodePNG(pictures, 2, png))
						save(path.substr(0, path.size() - 4) + BOTH_SCREENS, png);
					result->mPath = path;
				},
				[result]()
				{
					gSaving = false;
					if (result->mSuccess)
					{
						RMX_LOG_INFO("Screenshot saved: " << result->mPath);
						n3ds::bugreport::onPhotoSaved(result->mPath);
						n3ds::journal::addScreenshot();
						n3ds::bottomscreen::showResult(n3ds::bottomscreen::Result::SCREENSHOT_SAVED);
					}
					else
					{
						RMX_LOG_INFO("Screenshot could not be saved" << (result->mPath.empty() ? std::string() : (": " + result->mPath)));
						n3ds::bottomscreen::showResult(n3ds::bottomscreen::Result::FAILED);
					}
				});
		}
	}
}

#endif
