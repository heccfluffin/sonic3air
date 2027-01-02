/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: writing the log file in the background.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLog.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSMemoryPool.h"

#include <3ds.h>
#include <algorithm>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

extern "C" u32 __ctru_linear_heap_size;		// From libctru, like in rmxbase's Logging.cpp


namespace rmx
{
	namespace detail
	{
		std::string getTimestampString();		// In rmxbase's Logging.cpp, for the same timestamps as rmx::FileLogger
	}
}


namespace n3ds
{
	namespace log
	{
		namespace
		{
			FILE* gFile = nullptr;				// Used by the background thread, or by the main thread once synchronous
			bool gSynchronous = false;
			bool gFinishing = false;			// No more background jobs (guarded by gPendingLock)

			const char* const END_LINE = "--- THE END ---";
			std::string gPath;
			std::string gCrashedPath;

			LightLock gPendingLock;
			std::string gPending;				// Lines not written yet (guarded by gPendingLock)
			bool gFlushQueued = false;			// Whether a background job for writing them is queued (guarded by gPendingLock)

			void writeToFile(const std::string& text)
			{
				if (nullptr != gFile && !text.empty())
				{
					fwrite(text.data(), 1, text.length(), gFile);
					fflush(gFile);
				}
			}

			void flushPending()
			{
				// Background thread (or main thread, once synchronous)
				LightLock_Lock(&gPendingLock);
				std::string text;
				text.swap(gPending);
				gFlushQueued = false;
				LightLock_Unlock(&gPendingLock);
				writeToFile(text);
			}

			class AsyncFileLogger final : public rmx::LoggerBase
			{
			protected:
				void log(rmx::LogLevel logLevel, const std::string& string) override
				{
					// Same format as rmx::FileLogger: timestamp, memory in use, the message
					std::string line = rmx::detail::getTimestampString();
					{
						const struct mallinfo info = mallinfo();
						const u32 linearUsed = __ctru_linear_heap_size - linearSpaceFree();
						char memoryString[80];
						const int length = snprintf(memoryString, sizeof(memoryString), "[heap %.1f, arena %.1f, pool %.1f, linear %.1f MB] ",
													(double)info.uordblks / 1048576.0, (double)info.arena / 1048576.0, (double)memorypool::getUsed() / 1048576.0, (double)linearUsed / 1048576.0);
						if (length > 0 && length < (int)sizeof(memoryString))
							line.append(memoryString, (size_t)length);
					}
					line += string;
					line += "\r\n";

					if (gSynchronous)
					{
						writeToFile(line);
						return;
					}

					LightLock_Lock(&gPendingLock);
					gPending += line;
					const bool queueJob = !gFlushQueued && !gFinishing;
					gFlushQueued = true;
					LightLock_Unlock(&gPendingLock);

					// One job takes all lines that came in until it runs. Not reported if slow: that report would be a log line
					// itself, queueing another slow write, and so on while the SD card is slow.
					if (queueJob)
						n3ds::filewriter::runInBackground(nullptr, &flushPending, nullptr);
				}
			};
		}

		void addAsyncFileLogger(const std::wstring& filename)
		{
			LightLock_Init(&gPendingLock);

			// Create the directory if needed, like rmx::FileLogger
			const size_t slashPosition = filename.find_last_of(L"/\\");
			if (slashPosition != std::wstring::npos)
				FTX::FileSystem->createDirectory(filename.substr(0, slashPosition));

			gPath = rmx::convertToUTF8(filename);
			gCrashedPath = gPath + ".crashed.txt";

			// The last time's gets kept if the game didn't get to its end
			if (FILE* old = fopen(gPath.c_str(), "rb"))
			{
				char end[4096] = { 0 };
				fseek(old, 0, SEEK_END);
				fseek(old, std::max(ftell(old) - (long)sizeof(end) + 1, 0L), SEEK_SET);
				const size_t size = fread(end, 1, sizeof(end) - 1, old);
				fclose(old);
				remove(gCrashedPath.c_str());
				if (size > 0 && nullptr == strstr(end, END_LINE))
					rename(gPath.c_str(), gCrashedPath.c_str());
			}
			gFile = fopen(gPath.c_str(), "wb");
			rmx::Logging::addLogger(*new AsyncFileLogger());
		}

		const std::string& getFilePath()	 { return gPath; }
		const std::string& getCrashedPath()	 { return gCrashedPath; }

		void setSynchronous()
		{
			if (gSynchronous)
				return;
			gSynchronous = true;
			n3ds::filewriter::waitUntilDone();
			flushPending();		// Anything still left (e.g. if the background thread could not be started)
			writeToFile(std::string(END_LINE) + "\r\n");
		}

		void finish()
		{
			LightLock_Lock(&gPendingLock);
			gFinishing = true;
			LightLock_Unlock(&gPendingLock);
			n3ds::filewriter::waitUntilDone();
			flushPending();
			writeToFile(std::string(END_LINE) + "\r\n");
			FILE* file = gFile;
			gFile = nullptr;
			if (nullptr != file)
				fclose(file);
		}
	}
}

#endif
