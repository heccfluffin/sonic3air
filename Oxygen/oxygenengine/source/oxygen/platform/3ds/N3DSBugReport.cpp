/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: bug reports (see the header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBugReport.h"
#include "oxygen/platform/3ds/N3DSCrashNote.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSHttp.h"
#include "oxygen/platform/3ds/N3DSLog.h"
#include "oxygen/platform/3ds/N3DSMemory.h"
#include "oxygen/platform/3ds/N3DSModServer.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <3ds.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <dirent.h>
#include <memory>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>


namespace n3ds
{
	namespace bugreport
	{
		namespace
		{
			const uint8_t HEADER[5] = { 'S', '3', 'A', 'R', 1 };

			const int MAX_FRAMES = 100;						// 10 seconds
			const int PARTS = 6;							// Each picture is put together over this many frames of the game, so none of them has much to do
			const size_t FRAME_PIXELS = (size_t)CLIP_WIDTH * CLIP_HEIGHT;
			const size_t CLIP_MEMORY = FRAME_PIXELS * 2 * MAX_FRAMES;		// 4.8 MB
			const size_t MAX_MOMENTS = 3;					// More clips than that don't stay on the SD card
			const size_t MAX_WAITING = 10;
			const size_t LOG_SIZE = 40 * 1024;
			const char* const MOMENT = ".moment";
			const char* const REPORT = ".s3r";

			void appendU16(Data& out, size_t value)
			{
				out.push_back((uint8_t)value);
				out.push_back((uint8_t)(value >> 8));
			}

			bool endsWith(const std::string& text, const char* ending)
			{
				const size_t length = strlen(ending);
				return text.size() >= length && text.compare(text.size() - length, length, ending) == 0;
			}

			bool readFile(const std::string& path, Data& outData, size_t maxSize = MAX_SIZE)
			{
				outData.clear();
				FILE* const file = fopen(path.c_str(), "rb");
				if (nullptr == file)
					return false;
				std::vector<uint8_t> part(32 * 1024);
				size_t bytes = 0;
				while (outData.size() < maxSize && (bytes = fread(part.data(), 1, part.size(), file)) > 0)
					outData.insert(outData.end(), part.data(), part.data() + bytes);
				fclose(file);
				return !outData.empty();
			}

			std::string readEnd(const std::string& path, size_t size)
			{
				std::string text;
				FILE* const file = fopen(path.c_str(), "rb");
				if (nullptr == file)
					return text;
				fseek(file, 0, SEEK_END);
				const long length = ftell(file);
				fseek(file, (length > (long)size) ? (length - (long)size) : 0, SEEK_SET);
				text.resize(size);
				text.resize(fread(&text[0], 1, size, file));
				fclose(file);
				return text;
			}

			bool saveFile(const std::string& path, const Data& data)
			{
				FILE* const file = fopen(path.c_str(), "wb");
				if (nullptr == file)
					return false;
				const bool written = (fwrite(data.data(), 1, data.size(), file) == data.size());
				if (fclose(file) == 0 && written)
					return true;
				unlink(path.c_str());
				return false;
			}

			void makeFolder()
			{
				mkdir("sdmc:/3ds", 0777);
				mkdir("sdmc:/3ds/sonic3air", 0777);
				mkdir(FOLDER, 0777);
			}

			std::vector<std::string> listFolder(const char* folder, const char* ending)
			{
				std::vector<std::string> names;
				if (DIR* directory = opendir(folder))
				{
					while (const dirent* entry = readdir(directory))
					{
						if (endsWith(entry->d_name, ending))
							names.push_back(entry->d_name);
					}
					closedir(directory);
				}
				std::sort(names.begin(), names.end());		// They all begin with the date
				return names;
			}

			// The photo's name without "_both.png" or ".png"
			std::string getBaseName(const std::string& photo)
			{
				if (endsWith(photo, screenshot::BOTH_SCREENS))
					return photo.substr(0, photo.size() - strlen(screenshot::BOTH_SCREENS));
				return endsWith(photo, ".png") ? photo.substr(0, photo.size() - 4) : photo;
			}

			std::string getMomentPath(const std::string& photo)
			{
				return FOLDER + getBaseName(photo) + MOMENT;
			}


			// ----- Recording -----

			std::string (*gDescriber)() = nullptr;
			struct Recorder
			{
				uint16_t* mPixels = nullptr;		// "MAX_FRAMES" of them, in a ring
				uint16_t mMilliseconds[MAX_FRAMES] = { 0 };
				int mCount = 0;						// How many are there
				int mNext = 0;						// The one being put together
				int mPart = 0;
				uint64_t mStart = 0;				// When it was begun
				bool mIsSaving = false;
				int mPause = 0;						// Frames until it tries to get its memory (again)
			};
			Recorder gRecorder;

			void freeRecorder()
			{
				free(gRecorder.mPixels);
				gRecorder.mPixels = nullptr;
				gRecorder.mCount = gRecorder.mNext = gRecorder.mPart = 0;
			}


			// ----- Page and sending -----

			bool gIsPageOpen = false;
			Page gPage;
			int gLoading = 0;					// Goes up with each choice, so only the last one counts

			std::atomic<State> gState(State::IDLE);
			std::atomic<bool> gThreadRunning(false);
			std::atomic<bool> gThreadDone(false);
			std::atomic<bool> gExit(false);
			std::atomic<size_t> gSize(1);
			std::string gServer;
			std::string gSentPhoto;				// The one of the last report, until it's decided whether it stays
			bool gIsKept = false;
			std::string gDetail;				// For the log
			std::string gMessage;				// Only while the thread isn't running, like the next two
			std::vector<std::string> gPaths;	// What it sends, one after the other
			bool gSucceeded = false;
			http::Progress gProgress;

			// The size of a photo, in quarters, from one of our own PNGs: 8 bits RGB, no filters
			bool readSmall(const Data& png, screenshot::Small& outSmall)
			{
				const auto readU32 = [&](size_t position) { return (size_t)png[position] << 24 | (size_t)png[position + 1] << 16 | (size_t)png[position + 2] << 8 | png[position + 3]; };
				if (png.size() < 45 || memcmp(&png[12], "IHDR", 4) != 0 || png[24] != 8 || png[25] != 2)
					return false;
				const size_t width = readU32(16);
				const size_t height = readU32(20);
				if (width < 4 || height < 4 || width > 400 || height > 480)
					return false;

				z_stream stream;
				memset(&stream, 0, sizeof(stream));
				if (inflateInit(&stream) != Z_OK)
					return false;
				outSmall.mWidth = (int)(width / 4);
				outSmall.mHeight = (int)(height / 4);
				outSmall.mPixels.assign((size_t)outSmall.mWidth * outSmall.mHeight, 0);
				std::vector<uint8_t> row(width * 3 + 1);
				std::vector<uint16_t> sums(width / 4 * 3, 0);
				size_t y = 0;
				bool success = true;
				stream.next_out = row.data();
				stream.avail_out = (uInt)row.size();
				for (size_t position = 8; success && y < height && position + 12 <= png.size(); )
				{
					const size_t size = readU32(position);
					if (size > png.size() - position - 12)
						break;
					if (memcmp(&png[position + 4], "IDAT", 4) == 0)
					{
						stream.next_in = const_cast<Bytef*>(&png[position + 8]);
						stream.avail_in = (uInt)size;
						while (y < height)
						{
							const int result = inflate(&stream, Z_NO_FLUSH);
							if (stream.avail_out == 0)
							{
								if (row[0] != 0)
								{
									success = false;
									break;
								}
								for (size_t x = 0; x < width / 4 * 4; ++x)
								{
									for (size_t c = 0; c < 3; ++c)
										sums[x / 4 * 3 + c] += row[1 + x * 3 + c];
								}
								if (++y % 4 == 0)
								{
									for (size_t x = 0; x < width / 4; ++x)
										outSmall.mPixels[(y / 4 - 1) * (width / 4) + x] = (uint32_t)(sums[x * 3] / 16) << 16 | (uint32_t)(sums[x * 3 + 1] / 16) << 8 | (uint32_t)(sums[x * 3 + 2] / 16);
									std::fill(sums.begin(), sums.end(), (uint16_t)0);
								}
								stream.next_out = row.data();
								stream.avail_out = (uInt)row.size();
							}
							else if (result != Z_OK || stream.avail_in == 0)
							{
								success = (result == Z_OK || result == Z_BUF_ERROR || result == Z_STREAM_END);
								break;
							}
						}
					}
					position += size + 12;
				}
				inflateEnd(&stream);
				return success && y == height;
			}

			void loadChosen()
			{
				struct Result
				{
					screenshot::Small mSmall;
					int mClipMilliseconds = 0;
				};
				const std::shared_ptr<Result> result = std::make_shared<Result>();
				const int loading = ++gLoading;
				const std::string photo = (gPage.mIndex < (int)gPage.mPhotos.size()) ? gPage.mPhotos[(size_t)gPage.mIndex] : std::string();
				n3ds::filewriter::runInBackground("reading a photo",
					[photo, result]()
					{
						Data data;
						if (photo.empty())
							return;
						if (!readFile(screenshot::FOLDER + photo, data) || !readSmall(data, result->mSmall))
							result->mSmall = screenshot::Small();
						Data clip;
						if (readFile(getMomentPath(photo), data) && getChunk(data, "CLIP", clip))
							result->mClipMilliseconds = getClipMilliseconds(clip);
					},
					[result, loading]()
					{
						if (loading != gLoading || !gIsPageOpen)
							return;
						const int number = gPage.mSmall.mNumber + 1;
						gPage.mSmall = result->mSmall;
						gPage.mSmall.mNumber = number;
						gPage.mClipMilliseconds = result->mClipMilliseconds;
					});
			}

			std::string getProblem(const http::Result& result)
			{
				switch (result.mStatusCode)
				{
					case 404:
					case 503:	return "The server doesn't take reports yet.";
					case 413:	return "That's too much for the server. Try it without the clip!";
					case 429:	return "The server is full right now.";
					case 0:		return "No connection to the server.";
					default:	return "The server has a problem right now.";
				}
			}

			void threadFunc(void*)
			{
				gSucceeded = true;
				gIsKept = true;
				gDetail.clear();
				gMessage.clear();
				int number = 0;
				for (const std::string& path : gPaths)
				{
					Data data;
					if (!readFile(path, data))
						continue;
					gSize = data.size();
					gProgress.mBytes = 0;
					std::string answer;
					http::Result result;
					for (int attempt = 0; attempt < 2; ++attempt)
					{
						if (gProgress.mCancel || gExit)
						{
							result.mError = "Cancelled.";
							break;
						}
						result = http::post(gServer + "/v1/reports", data, answer, &gProgress, 256, 180);
						if (result.mSuccess || result.mStatusCode != 0)		// Only if there was no answer at all
							break;
					}
					if (!result.mSuccess)
					{
						gSucceeded = false;
						gMessage = getProblem(result);
						gDetail = "status " + std::to_string(result.mStatusCode) + ", " + result.mError;
						if (result.mStatusCode == 413)
						{
							unlink(path.c_str());		// It would never get through
							gIsKept = false;
						}
						break;
					}
					number = atoi(answer.c_str());
					unlink(path.c_str());
				}
				if (gSucceeded)
					gMessage = "Report #" + std::to_string(number) + " has arrived. Thank you!";
				http::closeConnections();
				gThreadDone = true;
				gThreadRunning = false;
			}

			void startThread()
			{
				gProgress.mCancel = false;
				gProgress.mBytes = 0;
				gThreadDone = false;
				gThreadRunning = true;
				s32 mainPriority = 0x30;
				svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
				const s32 priority = std::min<s32>(mainPriority + 2, 0x3f);
				Thread thread = nullptr;
				for (const int core : { 2, 1, -2 })		// As for the online mode
				{
					if (nullptr == thread)
						thread = threadCreate(threadFunc, nullptr, 0x10000, priority, core, true);
				}
				if (nullptr == thread)
				{
					gThreadRunning = false;
					gMessage = "The 3DS has no memory left for that right now.";
					gIsKept = true;
					gState = State::FAILED;
					return;
				}
				gState = State::SENDING;
			}

			void readPage()
			{
				struct Result
				{
					std::vector<std::string> mPhotos;
					int mNumWaiting = 0;
				};
				const std::shared_ptr<Result> result = std::make_shared<Result>();
				n3ds::filewriter::runInBackground("reading the list of photos",
					[result]()
					{
						for (const modserver::Photo& photo : modserver::sortPhotos(listFolder(screenshot::FOLDER, ".png")))
							result->mPhotos.push_back(photo.mBoth.empty() ? photo.mName : photo.mBoth);
						result->mNumWaiting = (int)listFolder(FOLDER, REPORT).size();
					},
					[result]()
					{
						if (!gIsPageOpen)
							return;
						const bool isFirst = !gPage.mIsReady;
						gPage.mIsReady = true;
						gPage.mPhotos.swap(result->mPhotos);
						gPage.mNumWaiting = result->mNumWaiting;
						if (isFirst || gPage.mIndex > (int)gPage.mPhotos.size())
							gPage.mIndex = 0;
						loadChosen();
					});
			}
		}


		// ----- The files -----

		Data makeFile()
		{
			return Data(HEADER, HEADER + sizeof(HEADER));
		}

		void addChunk(Data& file, const char* id, const void* data, size_t size)
		{
			for (int k = 0; k < 4; ++k)
				file.push_back((k < (int)strlen(id)) ? (uint8_t)id[k] : (uint8_t)' ');
			appendU16(file, size & 0xffff);
			appendU16(file, size >> 16);
			if (size > 0)
				file.insert(file.end(), (const uint8_t*)data, (const uint8_t*)data + size);
		}

		bool getChunk(const Data& file, const char* id, Data& outData)
		{
			outData.clear();
			if (file.size() < sizeof(HEADER) || memcmp(file.data(), HEADER, sizeof(HEADER)) != 0)
				return false;
			char name[5] = "    ";
			memcpy(name, id, std::min<size_t>(strlen(id), 4));
			for (size_t position = sizeof(HEADER); position + 8 <= file.size(); )
			{
				const size_t size = (size_t)file[position + 4] | (size_t)file[position + 5] << 8 | (size_t)file[position + 6] << 16 | (size_t)file[position + 7] << 24;
				if (size > file.size() - position - 8)
					return false;
				if (memcmp(&file[position], name, 4) == 0)
				{
					outData.assign(file.begin() + position + 8, file.begin() + position + 8 + size);
					return true;
				}
				position += 8 + size;
			}
			return false;
		}

		bool encodeClip(const std::vector<Frame>& frames, Data& outClip)
		{
			outClip.clear();
			if (frames.empty())
				return false;
			appendU16(outClip, CLIP_WIDTH);
			appendU16(outClip, CLIP_HEIGHT);
			appendU16(outClip, frames.size());
			for (const Frame& frame : frames)
				appendU16(outClip, frame.mMilliseconds);

			z_stream stream;
			memset(&stream, 0, sizeof(stream));
			if (deflateInit(&stream, 3) != Z_OK)
				return false;
			std::vector<uint16_t> difference(FRAME_PIXELS);
			std::vector<uint8_t> part(16 * 1024);
			bool success = true;
			for (size_t k = 0; k < frames.size() && success; ++k)
			{
				const uint16_t* const pixels = frames[k].mPixels;
				if (k == 0)
				{
					memcpy(difference.data(), pixels, FRAME_PIXELS * 2);
				}
				else
				{
					const uint16_t* const before = frames[k - 1].mPixels;
					for (size_t i = 0; i < FRAME_PIXELS; ++i)
						difference[i] = pixels[i] ^ before[i];
				}
				stream.next_in = (Bytef*)difference.data();
				stream.avail_in = (uInt)(FRAME_PIXELS * 2);
				do
				{
					stream.next_out = part.data();
					stream.avail_out = (uInt)part.size();
					const int result = deflate(&stream, (k + 1 == frames.size()) ? Z_FINISH : Z_NO_FLUSH);
					outClip.insert(outClip.end(), part.data(), part.data() + (part.size() - stream.avail_out));
					success = (result == Z_OK || result == Z_STREAM_END || result == Z_BUF_ERROR);
				}
				while (success && stream.avail_out == 0);
			}
			deflateEnd(&stream);
			return success;
		}

		int getClipMilliseconds(const Data& clip)
		{
			if (clip.size() < 6)
				return 0;
			const size_t count = (size_t)clip[4] | (size_t)clip[5] << 8;
			int sum = 0;
			for (size_t k = 0; k < count && 8 + k * 2 <= clip.size(); ++k)
				sum += clip[6 + k * 2] | clip[7 + k * 2] << 8;
			return sum;
		}

		std::string cleanLog(const std::string& log, const std::vector<std::string>& names)
		{
			std::string result;
			result.reserve(log.size());
			const auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
			for (size_t start = 0; start < log.size(); )
			{
				size_t end = log.find('\n', start);
				end = (end == std::string::npos) ? log.size() : (end + 1);
				std::string line = log.substr(start, end - start);
				start = end;

				for (const std::string& name : names)
				{
					if (name.size() < 2)
						continue;
					for (size_t position = 0; (position = line.find(name, position)) != std::string::npos; position += 8)
						line.replace(position, name.size(), "(friend)");
				}

				// Anything like 192.168.1.23. The version number looks the same, but only that line has it
				if (line.find("version") == std::string::npos)
				{
					for (size_t position = 0; position < line.size(); ++position)
					{
						if (!isDigit(line[position]) || (position > 0 && (isDigit(line[position - 1]) || line[position - 1] == '.')))
							continue;
						size_t k = position;
						int numbers = 0;
						while (numbers < 4)
						{
							const size_t first = k;
							while (k < line.size() && isDigit(line[k]))
								++k;
							if (k == first || k > first + 3)
								break;
							++numbers;
							if (numbers < 4)
							{
								if (k >= line.size() || line[k] != '.')
									break;
								++k;
							}
						}
						if (numbers == 4)
							line.replace(position, k - position, "(address)");
					}
				}

				// A friend code: ABCD-EFGH-JKMN
				for (size_t position = 0; position + 14 <= line.size(); ++position)
				{
					bool isCode = (line[position + 4] == '-' && line[position + 9] == '-') && (position == 0 || !isalnum((unsigned char)line[position - 1])) && (position + 14 == line.size() || !isalnum((unsigned char)line[position + 14]));
					for (size_t k = 0; k < 14 && isCode; ++k)
						isCode = (k == 4 || k == 9 || (line[position + k] >= 'A' && line[position + k] <= 'Z') || isDigit(line[position + k]));
					if (isCode)
						line.replace(position, 14, "(code)");
				}
				result += line;
			}
			return result;
		}


		// ----- Recording -----

		void setDescriber(std::string (*describer)())
		{
			gDescriber = describer;
		}

		void onPresent(const void* pixels, int width, int height, int pitchBytes)
		{
			Recorder& recorder = gRecorder;
			if (recorder.mIsSaving || nullptr == pixels || width < CLIP_WIDTH || height < CLIP_HEIGHT)
				return;
			if (!features::isOn(features::Feature::SCREENSHOTS) || !features::isOn(features::Feature::CLIPS))
			{
				if (nullptr != recorder.mPixels)
					freeRecorder();
				return;
			}
			if (nullptr == recorder.mPixels)
			{
				if (recorder.mPause > 0)
				{
					--recorder.mPause;
					return;
				}
				recorder.mPause = 1800;
				if (memory::getFree() < memory::KEPT_FOR_GAME + CLIP_MEMORY)
					return;
				recorder.mPixels = (uint16_t*)malloc(CLIP_MEMORY);
				if (nullptr == recorder.mPixels)
					return;
			}

			const uint64_t now = osGetTime();
			if (recorder.mPart == 0)
				recorder.mStart = now;
			const int firstRow = recorder.mPart * CLIP_HEIGHT / PARTS;
			const int endRow = (recorder.mPart + 1) * CLIP_HEIGHT / PARTS;
			uint16_t* dst = recorder.mPixels + (size_t)recorder.mNext * FRAME_PIXELS + (size_t)firstRow * CLIP_WIDTH;
			const uint32_t step = (uint32_t)((width << 16) / CLIP_WIDTH);
			for (int y = firstRow; y < endRow; ++y)
			{
				const uint32_t* const src = (const uint32_t*)((const uint8_t*)pixels + (size_t)(y * height / CLIP_HEIGHT) * pitchBytes);
				uint32_t position = 0;
				for (int x = 0; x < CLIP_WIDTH; ++x, position += step)
				{
					const uint32_t color = src[position >> 16];		// 0xAABBGGRR
					*dst++ = (uint16_t)((color & 0xf8) << 8 | (color & 0xfc00) >> 5 | (color & 0xf80000) >> 19);
				}
			}
			if (++recorder.mPart < PARTS)
				return;
			recorder.mPart = 0;

			// Until when the next one begins, which is the next frame
			recorder.mMilliseconds[recorder.mNext] = (uint16_t)std::min<uint64_t>((now - recorder.mStart) * PARTS / (PARTS - 1), 5000);
			recorder.mNext = (recorder.mNext + 1) % MAX_FRAMES;
			recorder.mCount = std::min(recorder.mCount + 1, MAX_FRAMES);
		}

		void onPhotoSaved(const std::string& path)
		{
			Recorder& recorder = gRecorder;
			if (recorder.mIsSaving)
				return;
			recorder.mIsSaving = true;		// The background thread reads its pictures
			const std::string info = (nullptr != gDescriber) ? gDescriber() : std::string();
			const size_t slash = path.find_last_of('/');
			const std::string photo = (slash == std::string::npos) ? path : path.substr(slash + 1);
			std::vector<Frame> frames;
			if (nullptr != recorder.mPixels)
			{
				// The one that isn't finished is where the oldest was
				const int count = std::min(recorder.mCount, MAX_FRAMES - 1);
				for (int k = count; k > 0; --k)
				{
					const int index = (recorder.mNext - k + MAX_FRAMES) % MAX_FRAMES;
					Frame frame;
					frame.mPixels = recorder.mPixels + (size_t)index * FRAME_PIXELS;
					frame.mMilliseconds = recorder.mMilliseconds[index];
					frames.push_back(frame);
				}
			}
			const std::shared_ptr<size_t> size = std::make_shared<size_t>(0);
			n3ds::filewriter::runInBackground("saving a clip",
				[photo, info, frames, size]()
				{
					makeFolder();
					std::vector<std::string> moments = listFolder(FOLDER, MOMENT);
					while (moments.size() >= MAX_MOMENTS)
					{
						unlink((FOLDER + moments.front()).c_str());
						moments.erase(moments.begin());
					}
					Data file = makeFile();
					addChunk(file, "INFO", info.data(), info.size());
					Data clip;
					if (encodeClip(frames, clip))
						addChunk(file, "CLIP", clip.data(), clip.size());
					if (saveFile(getMomentPath(photo), file))
						*size = file.size();
				},
				[size]()
				{
					RMX_LOG_INFO("Clip: " << (*size / 1024) << " KB for the photo");
					gRecorder.mIsSaving = false;
					gRecorder.mCount = gRecorder.mNext = gRecorder.mPart = 0;
				});
		}

		void freeMemory()
		{
			if (!gRecorder.mIsSaving && nullptr != gRecorder.mPixels)
			{
				freeRecorder();
				gRecorder.mPause = 60 * 120;
			}
		}


		// ----- The page -----

		void openPage()
		{
			gIsPageOpen = true;
			gPage = Page();
			readPage();
		}

		void closePage()
		{
			gIsPageOpen = false;
			gPage = Page();
			++gLoading;
			gSentPhoto.clear();
			if (gState == State::SENT || gState == State::FAILED)
				gState = State::IDLE;
		}

		const Page& getPage()	{ return gPage; }

		void choose(int index)
		{
			index = std::min(std::max(index, 0), (int)gPage.mPhotos.size());
			if (!gPage.mIsReady || index == gPage.mIndex)
				return;
			gPage.mIndex = index;
			gPage.mClipMilliseconds = 0;
			loadChosen();
		}

		State getState()		{ return gState; }

		float getProgress()
		{
			return (gState == State::SENDING) ? std::min((float)((double)gProgress.mBytes / (double)std::max<size_t>(gSize, 1)), 1.0f) : 0.0f;
		}

		std::string getMessage()
		{
			return (gState == State::SENT || gState == State::FAILED) ? gMessage : std::string();
		}

		void setServer(const std::string& address)
		{
			if (!gThreadRunning)
				gServer = address;
		}

		bool send(const Wishes& wishes)
		{
			if (gState == State::PACKING || gState == State::SENDING || gThreadRunning || gExit)
				return false;
			gState = State::PACKING;
			const std::string photo = (gPage.mIndex < (int)gPage.mPhotos.size()) ? gPage.mPhotos[(size_t)gPage.mIndex] : std::string();
			gSentPhoto = photo;
			const std::string infoNow = (nullptr != gDescriber) ? gDescriber() : std::string();
			const n3ds::profile::LocalTime now = n3ds::profile::getLocalTime();
			char name[64];
			snprintf(name, sizeof(name), "report_%04d-%02d-%02d_%02d-%02d", now.mYear, now.mMonth, now.mDay, now.mHour, now.mMinute);
			const std::string baseName = name;

			const std::shared_ptr<std::string> path = std::make_shared<std::string>();
			n3ds::filewriter::runInBackground("packing a bug report",
				[wishes, photo, infoNow, baseName, path]()
				{
					makeFolder();
					Data file = makeFile();
					addChunk(file, "TEXT", wishes.mText.data(), wishes.mText.size());
					Data data;
					Data moment;
					std::string info = infoNow;
					Data clip;
					if (!photo.empty())
					{
						if (readFile(getMomentPath(photo), moment) && getChunk(moment, "INFO", data))
							info = std::string(data.begin(), data.end());
						else
							info += "note=from now, the photo is older\n";
						info += "photo=" + photo + "\n";
					}
					addChunk(file, "INFO", info.data(), info.size());
					if (wishes.mWithLog)
					{
						const std::string log = cleanLog(readEnd(n3ds::log::getFilePath(), LOG_SIZE), wishes.mNames) + crashnote::getLatest();
						addChunk(file, "LOG", log.data(), log.size());
						const std::string before = cleanLog(readEnd(n3ds::log::getCrashedPath(), LOG_SIZE), wishes.mNames);
						if (!before.empty())
							addChunk(file, "LOGB", before.data(), before.size());
					}
					if (!photo.empty() && readFile(screenshot::FOLDER + photo, data) && file.size() + data.size() + 8 <= MAX_SIZE)
						addChunk(file, "SHOT", data.data(), data.size());
					if (wishes.mWithClip && !photo.empty() && getChunk(moment, "CLIP", clip) && file.size() + clip.size() + 8 <= MAX_SIZE)
						addChunk(file, "CLIP", clip.data(), clip.size());

					std::vector<std::string> waiting = listFolder(FOLDER, REPORT);
					while (waiting.size() >= MAX_WAITING)
					{
						unlink((FOLDER + waiting.front()).c_str());
						waiting.erase(waiting.begin());
					}
					for (int number = 1; number < 100; ++number)
					{
						const std::string other = FOLDER + baseName + ((number == 1) ? std::string() : ("_" + std::to_string(number))) + REPORT;
						struct stat status;
						if (stat(other.c_str(), &status) != 0)
						{
							if (saveFile(other, file))
							{
								// From here on, it's in the report
								*path = other;
								if (!photo.empty())
									unlink(getMomentPath(photo).c_str());
							}
							break;
						}
					}
				},
				[path]()
				{
					if (path->empty())
					{
						gMessage = "The SD card didn't take it. Is it full?";
						gIsKept = false;
						gState = State::FAILED;
						gSentPhoto.clear();
						return;
					}
					gPaths.assign(1, *path);
					startThread();
				});
			return true;
		}

		bool isKept()
		{
			return (gState == State::FAILED && gIsKept);
		}

		bool sendWaiting()
		{
			if (gState == State::PACKING || gState == State::SENDING || gThreadRunning || gExit)
				return false;
			gState = State::PACKING;
			const std::shared_ptr<std::vector<std::string>> names = std::make_shared<std::vector<std::string>>();
			n3ds::filewriter::runInBackground("looking for bug reports",
				[names]()
				{
					*names = listFolder(FOLDER, REPORT);
				},
				[names]()
				{
					gPaths.clear();
					for (const std::string& name : *names)
						gPaths.push_back(FOLDER + name);
					if (gPaths.empty())
						gState = State::IDLE;
					else
						startThread();
				});
			return true;
		}

		bool isAskingAboutPhoto()
		{
			return (gState == State::SENT && gIsPageOpen && !gSentPhoto.empty());
		}

		void answerAboutPhoto(bool deleteIt)
		{
			if (!isAskingAboutPhoto())
				return;
			const std::string photo = gSentPhoto;
			gSentPhoto.clear();
			gState = State::IDLE;
			if (!deleteIt)
				return;
			n3ds::filewriter::runInBackground("deleting a photo",
				[photo]()
				{
					// Both of its pictures: the one with the two screens, and the one of the top screen
					for (const modserver::Photo& other : modserver::sortPhotos(listFolder(screenshot::FOLDER, ".png")))
					{
						if (other.mName != photo && other.mBoth != photo)
							continue;
						for (const std::string& name : { other.mName, other.mBoth })
						{
							if (!name.empty())
								unlink((screenshot::FOLDER + name).c_str());
						}
						unlink(getMomentPath(photo).c_str());
					}
				},
				[]()
				{
					if (gIsPageOpen)
						readPage();
				});
		}

		void forgetResult()
		{
			if (gState == State::SENT || gState == State::FAILED)
				gState = State::IDLE;
		}

		void update(bool canUseInternet)
		{
			if (!canUseInternet && gThreadRunning)
				gProgress.mCancel = true;
			if (gState == State::SENDING && gThreadDone)
			{
				gThreadDone = false;
				gState = gSucceeded ? State::SENT : State::FAILED;
				RMX_LOG_INFO("Bug report: " << gMessage << (gDetail.empty() ? "" : " - ") << gDetail);
				if (gIsPageOpen)
					readPage();		// The clip is gone now, and maybe there's one more that waits
			}
		}

		bool isUsingNetwork()	{ return gThreadRunning; }

		void requestStop()
		{
			gExit = true;
			gProgress.mCancel = true;
		}

		void stop()
		{
			requestStop();
			for (int k = 0; k < 1000 && gThreadRunning; ++k)		// Up to 5 seconds
				svcSleepThread(5 * 1000 * 1000);
		}
	}
}

#endif
