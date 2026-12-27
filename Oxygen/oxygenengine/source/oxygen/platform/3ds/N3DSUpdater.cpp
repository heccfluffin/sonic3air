/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: updates of the port itself (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSUpdater.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/platform/3ds/N3DSFileWriter.h"
	#include "oxygen/platform/3ds/N3DSFriends.h"
	#include "oxygen/platform/3ds/N3DSHttp.h"
	#include "oxygen/platform/3ds/N3DSInternet.h"
	#include "oxygen/network/EngineServerClient.h"
	#include "oxygen_netcore/network/Sockets.h"

	#include <3ds.h>
	#include <atomic>
	#include <sys/stat.h>
	#include <sys/statvfs.h>
	#include <unistd.h>

	// libctru's, the start arguments: the Homebrew Launcher passes the path of the .3dsx
	extern "C" int __system_argc;
	extern "C" char** __system_argv;
#endif

#ifndef S3AIR_3DS_BUILD_ID
	#define S3AIR_3DS_BUILD_ID "local"
#endif


namespace n3ds
{
	namespace updater
	{
		namespace
		{
			const char* const FIRST_LINE = "sonic3air-3ds update 1";

			bool readFile(const char* text, File& outFile)
			{
				char hash[65] = "";
				unsigned long long size = 0;
				if (sscanf(text, "%llu %64[0-9a-f]", &size, hash) != 2 || strlen(hash) != 64 || size == 0 || size > 100 * 1024 * 1024)
					return false;
				outFile.mSize = size;
				outFile.mHash = hash;
				return true;
			}
		}

		int getBuildNumber(const std::string& label)
		{
			// A "b" at the start or after a "-", then only digits up to the end or the next "-"
			for (size_t start = 0; start < label.length(); )
			{
				const size_t end = std::min(label.find('-', start), label.length());
				if (label[start] == 'b' && end > start + 1 && end - start <= 7 && label.find_first_not_of("0123456789", start + 1) >= end)
					return atoi(label.substr(start + 1, end - start - 1).c_str());
				start = end + 1;
			}
			return 0;
		}

		bool parseInfo(const std::string& text, Info& outInfo)
		{
			outInfo = Info();
			size_t position = 0;
			bool isFirst = true;
			while (position < text.length())
			{
				if (text.compare(position, 3, "## ") == 0)
					break;
				const size_t end = std::min(text.find('\n', position), text.length());
				std::string line = text.substr(position, end - position);
				position = end + 1;
				if (!line.empty() && line.back() == '\r')
					line.pop_back();
				if (isFirst)
				{
					if (line != FIRST_LINE)
						return false;
					isFirst = false;
				}
				else if (line.compare(0, 6, "label=") == 0)
				{
					outInfo.mLabel = line.substr(6, 40);
				}
				else if (line.compare(0, 6, "build=") == 0)
				{
					outInfo.mBuild = atoi(line.c_str() + 6);
				}
				else if (line.compare(0, 4, "cia=") == 0)
				{
					if (!readFile(line.c_str() + 4, outInfo.mCia))
						return false;
				}
				else if (line.compare(0, 5, "3dsx=") == 0)
				{
					if (!readFile(line.c_str() + 5, outInfo.m3dsx))
						return false;
				}
			}
			if (outInfo.mBuild <= 0 || outInfo.mBuild > 65535 || outInfo.mCia.mSize == 0 || outInfo.m3dsx.mSize == 0)
				return false;
			if (position < text.length())
				whatsnew::parse(text.c_str() + position, text.length() - position, "b" + std::to_string(outInfo.mBuild), outInfo.mNews);
			return true;
		}

		std::vector<whatsnew::Entry> getNewsSince(const Info& info, int build)
		{
			std::vector<whatsnew::Entry> result;
			for (const whatsnew::Entry& entry : info.mNews)
			{
				if (getBuildNumber(entry.mBuild) <= build)
					break;
				result.push_back(entry);
			}
			return result;
		}


		Sha256::Sha256()
		{
			static const uint32_t START[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
			memcpy(mState, START, sizeof(mState));
		}

		void Sha256::addBlock(const uint8_t* block)
		{
			static const uint32_t K[64] =
			{
				0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
				0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
				0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
				0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
			};
			const auto turn = [](uint32_t value, int bits) { return (value >> bits) | (value << (32 - bits)); };
			uint32_t w[64];
			for (int k = 0; k < 16; ++k)
				w[k] = ((uint32_t)block[k * 4] << 24) | ((uint32_t)block[k * 4 + 1] << 16) | ((uint32_t)block[k * 4 + 2] << 8) | block[k * 4 + 3];
			for (int k = 16; k < 64; ++k)
				w[k] = w[k - 16] + (turn(w[k - 15], 7) ^ turn(w[k - 15], 18) ^ (w[k - 15] >> 3)) + w[k - 7] + (turn(w[k - 2], 17) ^ turn(w[k - 2], 19) ^ (w[k - 2] >> 10));
			uint32_t s[8];
			memcpy(s, mState, sizeof(s));
			for (int k = 0; k < 64; ++k)
			{
				const uint32_t a = s[7] + (turn(s[4], 6) ^ turn(s[4], 11) ^ turn(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[k] + w[k];
				const uint32_t b = (turn(s[0], 2) ^ turn(s[0], 13) ^ turn(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
				for (int i = 7; i > 0; --i)
					s[i] = s[i - 1];
				s[4] += a;
				s[0] = a + b;
			}
			for (int k = 0; k < 8; ++k)
				mState[k] += s[k];
		}

		void Sha256::add(const void* data, size_t size)
		{
			const uint8_t* bytes = (const uint8_t*)data;
			mSize += size;
			while (size > 0)
			{
				if (mFilled == 0 && size >= 64)
				{
					addBlock(bytes);
					bytes += 64;
					size -= 64;
					continue;
				}
				const size_t part = std::min(size, 64 - mFilled);
				memcpy(mBlock + mFilled, bytes, part);
				mFilled += part;
				bytes += part;
				size -= part;
				if (mFilled == 64)
				{
					addBlock(mBlock);
					mFilled = 0;
				}
			}
		}

		std::string Sha256::finish()
		{
			const uint64_t bits = mSize * 8;
			const uint8_t one = 0x80;
			const uint8_t zero = 0;
			add(&one, 1);
			while (mFilled != 56)
				add(&zero, 1);
			uint8_t length[8];
			for (int k = 0; k < 8; ++k)
				length[k] = (uint8_t)(bits >> (56 - k * 8));
			add(length, 8);
			std::string result;
			char part[9];
			for (const uint32_t value : mState)
			{
				snprintf(part, sizeof(part), "%08x", (unsigned)value);
				result += part;
			}
			return result;
		}


	#if !defined(N3DS_HOST_TEST)

		namespace
		{
		#if defined(N3DS_UPDATE_TEST_URL)
			const char* const BASE_URL = N3DS_UPDATE_TEST_URL;
			const bool NO_WIFI_NEEDED = true;		// The emulator has none
		#else
			const char* const BASE_URL = "https://github.com/heccfluffin/sonic3air/releases/";
			const bool NO_WIFI_NEEDED = false;
		#endif
			const char* const MEMO_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_update.txt";		// When it looked last, and what it found
			const char* const DIRECTORY = "sdmc:/3ds/sonic3air/update";
			const char* const CIA_PATH = "sdmc:/3ds/sonic3air/update/sonic3air.cia";
			const char* const DSX_PATH = "sdmc:/3ds/sonic3air/update/sonic3air.3dsx";
			const uint64_t MINUTE = 60 * 1000;
			const uint64_t PAUSE = 60 * MINUTE;					// Between two automatic looks
			const uint64_t PAUSE_AFTER_FAILURE = 30 * MINUTE;	// While the game's running
			const uint64_t MARGIN = 4 * 1024 * 1024;
			const size_t CHUNK_SIZE = 128 * 1024;

			enum class Job { NONE, CHECK, INSTALL };

			LightLock gLock;
			bool gIsReady = false;
			Info gInfo;							// These two need the lock
			std::string gError;
			std::atomic<Phase> gPhase(Phase::IDLE);
			std::atomic<bool> gIsAvailable(false);
			std::atomic<bool> gThreadRunning(false);
			std::atomic<bool> gExit(false);
			http::Progress gProgress;
			Job gJob = Job::NONE;				// Waiting for the Internet, or with the thread
			bool gByPlayer = false;
			bool gKeepsAwake = false;
			bool gKeepsHome = false;
			uint64_t gStarted = 0;
			uint64_t gLastTry = 0;
			uint64_t gNextLook = 0;				// By the 3DS's clock
			std::string gMemo;					// To be saved by the main thread
			std::atomic<bool> gHasMemo(false);

			struct Locked
			{
				Locked()	{ LightLock_Lock(&gLock); }
				~Locked()	{ LightLock_Unlock(&gLock); }
			};

			bool isInstalledTitle()
			{
				return !envIsHomebrew();		// Else it's the .3dsx
			}

			void setInfo(const Info& info)
			{
				Locked lock;
				gInfo = info;
				gIsAvailable = (info.mBuild > getOwnBuild());
			}

			void prepare()
			{
				if (gIsReady)
					return;
				gIsReady = true;
				LightLock_Init(&gLock);

				// What was found the last time
				FILE* file = fopen(MEMO_PATH, "rb");
				if (nullptr == file)
					return;
				std::string text(64 * 1024, 0);
				text.resize(fread(&text[0], 1, text.size(), file));
				fclose(file);
				unsigned long long time = 0;
				const size_t firstLine = text.find('\n');
				Info info;
				if (firstLine == std::string::npos || sscanf(text.c_str(), "looked=%llu", &time) != 1 || !parseInfo(text.substr(firstLine + 1), info))
					return;
				const uint64_t now = osGetTime();
				if (time <= now)				// Else the clock was changed
					gNextLook = time + PAUSE;
				setInfo(info);
			}

			std::string getUrl(const char* fileName)
			{
				// Releases have their own place. Everything else follows the test builds
				static const bool isRelease = (strncmp(S3AIR_3DS_BUILD_ID, "v", 1) == 0);
				return std::string(BASE_URL) + (isRelease ? "latest/download/" : "download/test-build/") + fileName;
			}

			void fail(const std::string& error)
			{
				RMX_LOG_INFO("Updater: " << error);
				{
					Locked lock;
					gError = error;
				}
				gPhase = Phase::FAILED;
			}

			std::string addCode(const char* text, ::Result result)
			{
				return std::string(text) + " (" + rmx::hexString((uint32)result, 8) + ")";
			}

			bool loadInfo(Info& outInfo)
			{
				std::string text;
				const http::Result result = http::get(getUrl("update.txt"), text, &gProgress, 60 * 1024);
				if (!result.mSuccess)
				{
					// While CI replaces the test build, there's none for a minute
					fail((result.mStatusCode == 404) ? std::string("There's no build to get right now, a new one may be on its way. Try again in a few minutes.") : result.mError);
					return false;
				}
				if (!parseInfo(text, outInfo))
				{
					fail("The server's answer doesn't make sense. Try again later.");
					return false;
				}
				setInfo(outInfo);
				{
					Locked lock;
					gMemo = "looked=" + std::to_string(osGetTime()) + "\n" + text;
				}
				gHasMemo = true;
				RMX_LOG_INFO("Updater: the newest build is " << outInfo.mLabel << ", this is " << S3AIR_3DS_BUILD_ID);
				return true;
			}

			void setProgress(uint64_t bytes, uint64_t total)
			{
				gProgress.mBytes = bytes;
				gProgress.mTotalBytes = total;
			}

			bool hasRoomFor(uint64_t bytes)
			{
				struct statvfs stats;
				if (statvfs("sdmc:/", &stats) != 0)
					return true;		// It will turn out
				return (uint64_t)stats.f_bavail * (uint64_t)stats.f_frsize >= bytes;
			}

			// Goes through the file and hands over each part. False if something went wrong
			bool readThrough(const char* path, uint64_t size, const std::function<bool(uint64_t, const uint8_t*, size_t)>& receive)
			{
				FILE* file = fopen(path, "rb");
				if (nullptr == file)
					return false;
				setvbuf(file, nullptr, _IONBF, 0);
				std::vector<uint8_t> chunk(CHUNK_SIZE);
				uint64_t position = 0;
				bool success = true;
				while (success && position < size)
				{
					const size_t bytes = fread(chunk.data(), 1, (size_t)std::min<uint64_t>(CHUNK_SIZE, size - position), file);
					success = (bytes > 0 && receive(position, chunk.data(), bytes));
					position += bytes;
					setProgress(position, size);
				}
				success = success && (fgetc(file) == EOF);
				fclose(file);
				return success;
			}

			bool installCia(const File& info)
			{
				::Result result = amInit();
				if (R_FAILED(result))
				{
					fail(addCode("The 3DS doesn't let the game install anything.", result));
					return false;
				}
				AM_QueryAvailableExternalTitleDatabase(nullptr);
				Handle handle = 0;
				result = AM_StartCiaInstall(MEDIATYPE_SD, &handle);
				if (R_SUCCEEDED(result))
				{
					const bool success = readThrough(CIA_PATH, info.mSize, [&](uint64_t position, const uint8_t* data, size_t size)
					{
						u32 written = 0;
						result = FSFILE_Write(handle, &written, position, data, (u32)size, FS_WRITE_FLUSH);
						return (R_SUCCEEDED(result) && written == size);
					});
					if (success)
						result = AM_FinishCiaInstall(handle);
					else
						AM_CancelCIAInstall(handle);
					if (success && R_SUCCEEDED(result))
					{
						amExit();
						return true;
					}
				}
				amExit();
				fail(addCode("Installing didn't work. The game stays as it was.", result));
				return false;
			}

			bool replace3dsx()
			{
				std::string path = "sdmc:/3ds/sonic3air/sonic3air.3dsx";
				if (__system_argc > 0 && nullptr != __system_argv[0] && strncmp(__system_argv[0], "sdmc:/", 6) == 0)
					path = __system_argv[0];
				const std::string old = path + ".old";
				unlink(old.c_str());
				const bool hadOne = (rename(path.c_str(), old.c_str()) == 0);
				if (rename(DSX_PATH, path.c_str()) != 0)
				{
					if (hadOne)
						rename(old.c_str(), path.c_str());
					fail("The new file couldn't be put into its place. The game stays as it was.");
					return false;
				}
				unlink(old.c_str());
				RMX_LOG_INFO("Updater: replaced " << path);
				return true;
			}

			void downloadAndInstall()
			{
				// There may be an even newer one by now
				Info info;
				if (!loadInfo(info))
					return;
				if (!gIsAvailable)
				{
					gPhase = Phase::CHECKED;
					return;
				}
				const bool isCia = isInstalledTitle();
				const File& file = isCia ? info.mCia : info.m3dsx;
				const char* const path = isCia ? CIA_PATH : DSX_PATH;
				if (!hasRoomFor(file.mSize * (isCia ? 2 : 1) + MARGIN))
				{
					fail("The SD card is too full. It needs " + std::to_string((file.mSize * (isCia ? 2 : 1) + MARGIN) / (1024 * 1024) + 1) + " MB of free space.");
					return;
				}

				mkdir(DIRECTORY, 0777);
				setProgress(0, file.mSize);
				gPhase = Phase::DOWNLOADING;
				const uint64_t start = osGetTime();
				http::Result result;
				for (int attempt = 0; attempt < 3; ++attempt)
				{
					result = http::download(getUrl(isCia ? "sonic3air.cia" : "sonic3air.3dsx"), path, &gProgress);
					if (result.mSuccess || gProgress.mCancel || result.mStatusCode >= 400)
						break;
					RMX_LOG_INFO("Updater: the download stopped (" << result.mError << ")");
					svcSleepThread(1000 * 1000 * 1000);
				}
				http::closeConnections();
				if (gProgress.mCancel)
				{
					unlink(path);
					gPhase = Phase::CHECKED;
					return;
				}
				if (!result.mSuccess)
				{
					fail(result.mError);
					return;
				}
				RMX_LOG_INFO("Updater: downloaded " << file.mSize << " bytes in " << (osGetTime() - start) << " ms");

				setProgress(0, file.mSize);
				gPhase = Phase::VERIFYING;
				Sha256 hash;
				const bool isComplete = readThrough(path, file.mSize, [&](uint64_t, const uint8_t* data, size_t size) { hash.add(data, size); return !gProgress.mCancel; });
				if (gProgress.mCancel)
				{
					unlink(path);
					gPhase = Phase::CHECKED;
					return;
				}
				if (!isComplete || hash.finish() != file.mHash)
				{
					unlink(path);
					fail("The download is damaged. Try again.");
					return;
				}

				setProgress(0, file.mSize);
				gPhase = Phase::INSTALLING;
				const bool success = isCia ? installCia(file) : replace3dsx();
				unlink(path);
				rmdir(DIRECTORY);
				if (success)
				{
					RMX_LOG_INFO("Updater: installed " << info.mLabel);
					gPhase = Phase::INSTALLED;
				}
			}

			void threadFunc(void* job)
			{
				if ((Job)(size_t)job == Job::CHECK)
				{
					Info info;
					if (loadInfo(info))
						gPhase = Phase::CHECKED;
				}
				else
				{
					downloadAndInstall();
				}
				http::closeConnections();
				gThreadRunning = false;
			}

			void startJob(Job job, bool byPlayer)
			{
				prepare();
				if (gJob != Job::NONE || gThreadRunning || gExit)
				{
					gByPlayer = gByPlayer || byPlayer;		// It's looking already
					return;
				}
				gJob = job;
				gByPlayer = byPlayer;
				gStarted = osGetTime();
				gLastTry = 0;
				gProgress.mCancel = false;
				setProgress(0, 0);
				gPhase = Phase::CONNECTING;
			}

			void updateConnection(uint64_t now)
			{
				if (now < gLastTry + 500)
					return;
				gLastTry = now;
				Sockets::startupSockets();
				if (Sockets::isInitialized() && !friends::isRadioOn())
				{
					if (internet::needsNewSockets())
						EngineServerClient::instance().renewNetwork();
					if (NO_WIFI_NEEDED || internet::isConnected())
					{
						s32 mainPriority = 0x30;
						svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
						const s32 priority = std::min<s32>(mainPriority + 2, 0x3f);
						gThreadRunning = true;
						gPhase = Phase::CHECKING;
						Thread thread = nullptr;
						for (const int core : { 2, 1, -2 })			// The New 3DS's extra core for the encryption, if possible
						{
							if (nullptr == thread)
								thread = threadCreate(threadFunc, (void*)(size_t)gJob, 0x10000, priority, core, true);
						}
						if (nullptr == thread)
						{
							gThreadRunning = false;
							fail("There's not enough memory right now. Restart the game and try again.");
						}
						gJob = Job::NONE;
						return;
					}
					if (gByPlayer)
						internet::request();
				}
				if (now > gStarted + (gByPlayer ? 25 * 1000 : 6 * 1000))
				{
					gJob = Job::NONE;
					fail("The 3DS isn't connected to the Internet. Is wireless communication turned on?");
				}
			}
		}

		int getOwnBuild()
		{
			static const int build = getBuildNumber(S3AIR_3DS_BUILD_ID);
			return build;
		}

		bool isAvailable()
		{
			prepare();
			return gIsAvailable && gPhase != Phase::INSTALLED;
		}

		Info getInfo()
		{
			prepare();
			Locked lock;
			return gInfo;
		}

		uint64_t getDownloadSize()
		{
			prepare();
			Locked lock;
			return isInstalledTitle() ? gInfo.mCia.mSize : gInfo.m3dsx.mSize;
		}

		Status getStatus()
		{
			prepare();
			Status status;
			status.mPhase = gPhase;
			status.mBytes = gProgress.mBytes;
			status.mTotalBytes = gProgress.mTotalBytes;
			Locked lock;
			status.mError = gError;
			return status;
		}

		bool needsInternet()
		{
			return (gJob != Job::NONE || gThreadRunning);
		}

		void update(bool mayCheck)
		{
			prepare();
			const uint64_t now = osGetTime();
			if (gJob != Job::NONE)
			{
				if (gProgress.mCancel)
				{
					gJob = Job::NONE;
					gPhase = Phase::IDLE;
				}
				else
				{
					updateConnection(now);
				}
			}
			else if (mayCheck && !gThreadRunning && getOwnBuild() > 0 && gPhase != Phase::INSTALLED && now >= gNextLook)
			{
				gNextLook = now + PAUSE_AFTER_FAILURE;
				startJob(Job::CHECK, false);
			}

			if (gHasMemo)
			{
				gHasMemo = false;
				std::string memo;
				{
					Locked lock;
					memo.swap(gMemo);
				}
				gNextLook = now + PAUSE;
				filewriter::writeFile(MEMO_PATH, std::vector<uint8_t>(memo.begin(), memo.end()));
			}

			// Closing the console would end the connection. And while it's installing, HOME has to wait, too
			const Phase phase = gPhase;
			const bool keepsAwake = gThreadRunning && (phase == Phase::DOWNLOADING || phase == Phase::VERIFYING || phase == Phase::INSTALLING);
			if (keepsAwake != gKeepsAwake)
			{
				gKeepsAwake = keepsAwake;
				aptSetSleepAllowed(!keepsAwake);
			}
			const bool keepsHome = gThreadRunning && (phase == Phase::INSTALLING);
			if (keepsHome != gKeepsHome)
			{
				gKeepsHome = keepsHome;
				aptSetHomeAllowed(!keepsHome);
			}
		}

		void lookSoon()
		{
			gNextLook = 0;
		}

		void check()
		{
			startJob(Job::CHECK, true);
		}

		void install()
		{
			startJob(Job::INSTALL, true);
		}

		void cancel()
		{
			if (needsInternet() && gPhase != Phase::INSTALLING)
				gProgress.mCancel = true;
		}

		void acknowledge()
		{
			if (!needsInternet() && gPhase != Phase::INSTALLED)
				gPhase = Phase::IDLE;
		}

		bool canRestart()
		{
			return isInstalledTitle();
		}

		bool prepareRestart()
		{
			if (gPhase != Phase::INSTALLED || !isInstalledTitle())
				return false;
			aptSetChainloaderToSelf();
			return true;
		}

		void requestStop()
		{
			gExit = true;
			gProgress.mCancel = true;
		}

		void stop()
		{
			requestStop();
			for (int k = 0; gThreadRunning && (k < 1000 || (gPhase == Phase::INSTALLING && k < 12000)); ++k)		// Up to 5 seconds, or a minute if it's installing
				svcSleepThread(5 * 1000 * 1000);
		}

	#endif
	}
}

#endif
