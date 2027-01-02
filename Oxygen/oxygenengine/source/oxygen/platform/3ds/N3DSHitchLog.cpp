/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSHitchLog.h"

#include <3ds.h>

#include <sys/iosupport.h>
#include <dirent.h>
#include <algorithm>
#include <string.h>


namespace n3ds
{
	namespace hitchlog
	{
		namespace
		{
			uint32 gMainThreadId = 0;
			const devoptab_t* gOriginal = nullptr;
			devoptab_t gWatched;
			char gFiles[1024][28];		// What the open ones are called, by the number in their handle's address

			bool isMainThread()
			{
				u32 id = 0;
				return R_SUCCEEDED(svcGetThreadId(&id, CUR_THREAD_HANDLE)) && id == gMainThreadId;
			}

			// Only the last part of a path
			const char* getName(const char* path)
			{
				const char* slash = (nullptr != path) ? strrchr(path, '/') : nullptr;
				return (nullptr == path) ? "?" : (nullptr != slash && slash[1] != 0) ? slash + 1 : path;
			}

			char* getFileName(void* handle)
			{
				return gFiles[((uintptr_t)handle >> 3) % 1024];
			}

			class FileStep
			{
			public:
				FileStep(const char* what, const char* name) : mWhat(what), mName(name), mStart(getTime()) {}

				~FileStep()
				{
					const int milliseconds = (int)(getTime() - mStart);
					if (milliseconds < 25 || !isMainThread())
						return;
					const int error = errno;
					char text[48];
					snprintf(text, sizeof(text), "SD %s %s", mWhat, mName);
					addStep(text, milliseconds);
					errno = error;
				}

			private:
				const char* mWhat;
				const char* mName;
				uint64 mStart;
			};

			int openFile(struct _reent* r, void* handle, const char* path, int flags, int mode)
			{
				if (isMainThread())
					snprintf(getFileName(handle), sizeof(gFiles[0]), "%s", getName(path));
				FileStep step("open", getName(path));
				return gOriginal->open_r(r, handle, path, flags, mode);
			}

			int closeFile(struct _reent* r, void* handle)
			{
				FileStep step("close", getFileName(handle));
				return gOriginal->close_r(r, handle);
			}

			ssize_t readFile(struct _reent* r, void* handle, char* data, size_t size)
			{
				FileStep step("read", getFileName(handle));
				return gOriginal->read_r(r, handle, data, size);
			}

			ssize_t writeFile(struct _reent* r, void* handle, const char* data, size_t size)
			{
				FileStep step("write", getFileName(handle));
				return gOriginal->write_r(r, handle, data, size);
			}

			int statFile(struct _reent* r, const char* path, struct stat* info)
			{
				FileStep step("look for", getName(path));
				return gOriginal->stat_r(r, path, info);
			}

			DIR_ITER* openDirectory(struct _reent* r, DIR_ITER* state, const char* path)
			{
				FileStep step("list", getName(path));
				return gOriginal->diropen_r(r, state, path);
			}

			int nextInDirectory(struct _reent* r, DIR_ITER* state, char* name, struct stat* info)
			{
				FileStep step("list", "next");
				return gOriginal->dirnext_r(r, state, name, info);
			}

			// Short ones are only counted, and now and then there's a line about what took long in them
			struct Slow
			{
				char mName[48];
				int mTimes = 0;
				int mMilliseconds = 0;
			};
			const int MAX_SLOW = 24;
			const uint64 TALLY_TIME = 20000;
			Slow gSlow[MAX_SLOW];
			int gNumSlow = 0;
			int gRounds = 0, gSlowRounds = 0, gSlowest = 0;
			uint64 gTallyStart = 0;

			void countSlow(int milliseconds)
			{
				++gSlowRounds;
				gSlowest = std::max(gSlowest, milliseconds);
				for (int k = 0; k < gNumSteps; ++k)
				{
					int index = 0;
					while (index < gNumSlow && strcmp(gSlow[index].mName, gSteps[k].mName) != 0)
						++index;
					if (index == gNumSlow)
					{
						if (gNumSlow == MAX_SLOW)
							continue;
						gSlow[gNumSlow] = Slow();
						snprintf(gSlow[gNumSlow].mName, sizeof(gSlow[0].mName), "%s", gSteps[k].mName);
						++gNumSlow;
					}
					++gSlow[index].mTimes;
					gSlow[index].mMilliseconds += gSteps[k].mMilliseconds;
				}
			}

			void tally(uint64 now)
			{
				static int numLogged = 0;
				if (gTallyStart != 0 && now - gTallyStart < TALLY_TIME)
					return;
				if (gSlowRounds >= 3 && numLogged < 200)
				{
					++numLogged;
					std::sort(gSlow, gSlow + gNumSlow, [](const Slow& a, const Slow& b)  { return a.mMilliseconds > b.mMilliseconds; });
					std::string text;
					for (int k = 0; k < std::min(gNumSlow, 8); ++k)
						text += std::string((k == 0) ? ": " : ", ") + gSlow[k].mName + " " + std::to_string(gSlow[k].mTimes) + "x" + std::to_string(gSlow[k].mMilliseconds / gSlow[k].mTimes);
					RMX_LOG_INFO("Small hitches: " << gSlowRounds << " of " << gRounds << " pictures took 50 to " << gSlowest << " ms" << text);
				}
				gTallyStart = now;
				gRounds = gSlowRounds = gSlowest = gNumSlow = 0;
			}
		}

		uint64 getTime()
		{
			return svcGetSystemTick() / CPU_TICKS_PER_MSEC;
		}

		void watchFiles()
		{
			u32 id = 0;
			const int device = FindDevice("sdmc:");
			if (nullptr != gOriginal || device < 0 || R_FAILED(svcGetThreadId(&id, CUR_THREAD_HANDLE)))
				return;
			gMainThreadId = id;
			gOriginal = devoptab_list[device];
			gWatched = *gOriginal;
			gWatched.open_r = &openFile;
			gWatched.close_r = &closeFile;
			gWatched.read_r = &readFile;
			gWatched.write_r = &writeFile;
			gWatched.stat_r = &statFile;
			gWatched.diropen_r = &openDirectory;
			gWatched.dirnext_r = &nextInDirectory;
			devoptab_list[device] = &gWatched;
		}

		void addStep(const char* name, int milliseconds)
		{
			if (milliseconds < 25 || gNumSteps >= MAX_STEPS)
				return;
			Step& step = gSteps[gNumSteps++];
			snprintf(step.mName, sizeof(step.mName), "%s", name);
			step.mMilliseconds = milliseconds;
			step.mDepth = gDepth;
		}

		void onRoundDone()
		{
			static uint64 last = 0;
			static int numLogged = 0;
			const uint64 now = getTime();
			const int milliseconds = (last == 0) ? 0 : (int)(now - last);
			last = now;
			if (milliseconds >= 200 && numLogged < 100)
			{
				// The inner steps end before the ones around them, so it's read backwards
				++numLogged;
				std::string text;
				for (int k = gNumSteps - 1; k >= 0; --k)
				{
					text += text.empty() ? ": " : ", ";
					text.append((size_t)gSteps[k].mDepth, '>');
					text += std::string(gSteps[k].mName) + " " + std::to_string(gSteps[k].mMilliseconds);
				}
				RMX_LOG_INFO("Hitch: " << milliseconds << " ms" << text);
			}
			++gRounds;
			if (milliseconds >= 50 && milliseconds < 200)
				countSlow(milliseconds);
			tally(now);
			gNumSteps = 0;
		}
	}
}

#endif
