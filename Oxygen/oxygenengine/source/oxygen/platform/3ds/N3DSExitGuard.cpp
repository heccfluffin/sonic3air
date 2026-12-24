/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: making sure that exiting the game always returns to the HOME Menu.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSExitGuard.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"

#include <3ds.h>

extern "C" void (*__system_retAddr)(void);		// From libctru: what it calls at the very end. "aptExit" sets it to what tells the system to go on

#include <stdio.h>
#include <string.h>

#ifndef S3AIR_3DS_BUILD_ID
	#define S3AIR_3DS_BUILD_ID "local"
#endif


namespace n3ds
{
	namespace exitguard
	{
		namespace
		{
			volatile const char* gCurrentStep = "exit started";
			Thread gWatchdogThread = nullptr;
			unsigned int gTimeoutSeconds = 4;
			uint64_t gStartTicks = 0;
			bool gLeavingDirectly = false;

			// With the build in it whose short way out hung. Another build may do better, it gets a new try
			const char* const LONG_WAY_FILE = "sdmc:/3ds/sonic3air/savedata/3ds_exit_long_way.txt";

			const unsigned int NO_PROGRESS_SECONDS = 120;
			Thread gLastResortThread = nullptr;
			volatile unsigned int gLastResortSeconds = NO_PROGRESS_SECONDS;		// Without any progress
			volatile unsigned int gProgress = 0;

			void lastResortFunc(void*)
			{
				unsigned int lastProgress = 0;
				unsigned int quarters = 0;
				while (quarters < gLastResortSeconds * 4)
				{
					svcSleepThread(250 * 1000 * 1000LL);
					++quarters;
					const unsigned int progress = gProgress + n3ds::filewriter::getFinishedCount();
					if (progress != lastProgress)
					{
						lastProgress = progress;
						quarters = 0;
					}
				}
				// Nothing but this, as anything else may be what hangs. Files are safe: until a new one is complete, the old one stays
				svcExitProcess();
			}

			void watchdogFunc(void*)
			{
				svcSleepThread((s64)gTimeoutSeconds * 1000000000LL);

				// Still running: a shutdown step hangs. Note which one (with plain C file functions, independent of the engine),
				// then end the process.
				FILE* file = fopen("sdmc:/3ds/sonic3air/savedata/exit_hang.txt", "w");
				if (nullptr != file)
				{
					fprintf(file, "Exiting took longer than %u seconds, ended by the exit watchdog.\nHanging step: %s\n", gTimeoutSeconds, (const char*)gCurrentStep);
					fclose(file);
				}
				if (gLeavingDirectly)
				{
					file = fopen(LONG_WAY_FILE, "w");
					if (nullptr != file)
					{
						fputs(S3AIR_3DS_BUILD_ID, file);
						fclose(file);
					}
				}
				// Close the application properly towards the system first (like libctru's normal exit does), otherwise the
				// system shows "An error has occurred, forcing the software to close" instead of just returning to the HOME Menu
				leave();
			}
		}

		void start(unsigned int seconds)
		{
			if (nullptr != gWatchdogThread)
				return;

			gTimeoutSeconds = seconds;
			gLastResortSeconds = seconds + 3;		// In case the watchdog gets stuck, too
			remove("sdmc:/3ds/sonic3air/savedata/exit_hang.txt");	// Only keep a note of the most recent exit
			// Higher priority (lower value) than the main thread, so it gets to run even if the main thread is busy
			s32 mainPriority = 0x30;
			svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
			gWatchdogThread = threadCreate(watchdogFunc, nullptr, 0x4000, std::max(0x18, (int)mainPriority - 1), -2, true);
			RMX_LOG_INFO("Exit: watchdog started (" << seconds << " s)");
		}

		void startLastResort()
		{
			if (nullptr != gLastResortThread)
				return;
			s32 mainPriority = 0x30;
			svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
			gLastResortThread = threadCreate(lastResortFunc, nullptr, 0x1000, std::max(0x18, (int)mainPriority - 1), -2, true);
		}

		void showExitMessage()
		{
			static bool shown = false;
			if (shown)
				return;
			shown = true;

			// When the app gets closed from the HOME Menu, the screens belong to the system
			if (!aptIsActive() || aptShouldClose())
				return;

			static PrintConsole console;
			consoleInit(GFX_BOTTOM, &console);	// Clears the bottom screen (and replaces the profiler output)
			consoleSelect(&console);
			console.cursorX = 1;
			console.cursorY = 13;
			printf("          Sonic 3 A.I.R.\n\n");
			printf("     Saving settings, please wait...");

			u16 width = 0;
			u16 height = 0;
			u8* framebuffer = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &width, &height);
			if (nullptr != framebuffer)
			{
				GSPGPU_FlushDataCache(framebuffer, (u32)width * (u32)height * 2);
				gfxScreenSwapBuffers(GFX_BOTTOM, false);
			}
		}

		bool canLeaveDirectly()
		{
			// Decided once per exit
			static bool decided = false;
			if (decided)
				return gLeavingDirectly;
			decided = true;

			gLeavingDirectly = (nullptr == __system_retAddr);
			FILE* file = gLeavingDirectly ? fopen(LONG_WAY_FILE, "r") : nullptr;
			if (nullptr != file)
			{
				char build[64] = "";
				if (nullptr != fgets(build, sizeof(build), file) && strcmp(build, S3AIR_3DS_BUILD_ID) == 0)
				{
					gLeavingDirectly = false;
					RMX_LOG_INFO("Exit: the short way out hung before with this build, so this is the long one");
				}
				fclose(file);
			}
			return gLeavingDirectly;
		}

		void leave()
		{
			// The same as at the end of libctru's own exit
			aptExit();
			if (nullptr != __system_retAddr)
				__system_retAddr();
			svcExitProcess();
			while (true) {}
		}

		void step(const char* name)
		{
			gCurrentStep = name;
			gProgress = gProgress + 1;
			if (gStartTicks == 0)
				gStartTicks = svcGetSystemTick();
			RMX_LOG_INFO("Exit: " << (int)((svcGetSystemTick() - gStartTicks) * 1000 / SYSCLOCK_ARM11) << " ms: " << name);
		}
	}
}

#endif
