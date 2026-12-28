/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a repeatable benchmark run for the profiler (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBenchmark.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <iterator>
#include <vector>


namespace n3ds
{
	namespace benchmark
	{
		namespace
		{
			const char* FILE_PATH = "sdmc:/3ds/sonic3air/benchmark.txt";
			const char* DONE_PATH = "sdmc:/3ds/sonic3air/benchmark_done.txt";

			struct Entry
			{
				uint16_t mZoneAndAct = 0;
				uint32_t mFrames = 0;
			};

			// One stretch of most zones (Angel Island 2: act 1 starts with the intro; no Sky Sanctuary: mostly a boss run)
			const Entry DEFAULT_ENTRIES[] =
			{
				{ 0x0001, 30 * 60 }, { 0x0100, 30 * 60 }, { 0x0200, 30 * 60 }, { 0x0300, 30 * 60 }, { 0x0400, 30 * 60 }, { 0x0500, 30 * 60 },
				{ 0x0600, 30 * 60 }, { 0x0700, 30 * 60 }, { 0x0800, 30 * 60 }, { 0x0900, 30 * 60 }, { 0x0b00, 30 * 60 },
			};

			bool gActive = false;
			std::vector<Entry> gEntries;
			uint8_t gCharacters = 0;
			size_t gCurrent = 0;
			uint32_t gFrame = 0;			// Within the current act
			bool gLevelPending = false;		// The current act still needs to be started
			bool gFinished = false;
		}

		bool load()
		{
			FILE* file = fopen(FILE_PATH, "r");
			if (nullptr == file)
				return false;

			char line[128];
			while (nullptr != fgets(line, sizeof(line), file))
			{
				unsigned int zoneAndAct = 0, seconds = 0, characters = 0;
				if (line[0] == '#')
					continue;
				if (sscanf(line, "characters %u", &characters) == 1)
					gCharacters = (uint8_t)std::min(characters, 63u);		// Those of mods: from 5 on for MISC, from 16 on for the Extra Character Framework
				else if (sscanf(line, "%x %u", &zoneAndAct, &seconds) == 2 && zoneAndAct <= 0xffff && seconds > 0)
					gEntries.push_back({ (uint16_t)zoneAndAct, (uint32_t)std::min(seconds, 3600u) * 60 });
			}
			fclose(file);

			if (gEntries.empty())
				gEntries.assign(std::begin(DEFAULT_ENTRIES), std::end(DEFAULT_ENTRIES));
			gActive = true;
			gCurrent = 0;
			gFrame = 0;
			gLevelPending = true;
			RMX_LOG_INFO("Benchmark: " << gEntries.size() << " acts, characters " << (int)gCharacters);
			return true;
		}

		bool isActive()
		{
			return gActive && !gFinished;
		}

		bool isBenchmarkRun()
		{
			return gActive;
		}

		int takeLevelToStart()
		{
			if (!isActive() || !gLevelPending)
				return -1;
			gLevelPending = false;
			gFrame = 0;
			char text[64];
			snprintf(text, sizeof(text), "Benchmark: act %04x for %u s", (unsigned)gEntries[gCurrent].mZoneAndAct, (unsigned)(gEntries[gCurrent].mFrames / 60));
			RMX_LOG_INFO(text);
			return gEntries[gCurrent].mZoneAndAct;
		}

		uint8_t getCharacters()
		{
			return gCharacters;
		}

		bool getInput(uint16_t& outInput)
		{
			// Only once the act was started
			if (!isActive() || gLevelPending)
				return false;

			// Run right all the time and jump now and then (a fixed pattern: the same frames every run): that gets through
			// a good part of most acts, with scrolling, badniks and rings, like playing
			const uint32_t frame = gFrame;
			uint16_t input = 0x0008;			// Right
			if ((frame % 100) >= 40 && (frame % 100) < 52)
				input |= 0x0040;				// A: jump
			outInput = input;

			++gFrame;
			if (gFrame >= gEntries[gCurrent].mFrames)
			{
				++gCurrent;
				if (gCurrent >= gEntries.size())
					gFinished = true;
				else
					gLevelPending = true;
			}
			return true;
		}

		bool isFinished()
		{
			return gActive && gFinished;
		}

		void finish()
		{
			remove(DONE_PATH);
			rename(FILE_PATH, DONE_PATH);
			RMX_LOG_INFO("Benchmark: done");
		}
	}
}

#endif
