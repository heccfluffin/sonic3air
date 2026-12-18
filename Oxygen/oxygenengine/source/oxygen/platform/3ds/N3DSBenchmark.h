/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a repeatable benchmark run for the profiler. If "sdmc:/3ds/sonic3air/benchmark.txt" exists at
*	startup, the game plays a fixed list of acts by itself, with the same inputs on the same frames every time, then
*	writes the profiler report and quits. The file is renamed to "benchmark_done.txt" at the end, so the next start is a
*	normal one again.
*
*	benchmark.txt: one act per line, "<zone and act in hex> <seconds>", like "0100 30" for Hydrocity 1 for 30 seconds
*	(in game time: 60 game frames a second, however long they take). "characters <n>" picks who plays (0 Sonic & Tails,
*	1 Sonic, 2 Tails, 3 Knuckles); lines starting with # are comments. An empty file runs the default list.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>


namespace n3ds
{
	namespace benchmark
	{
		// Reads the benchmark file, if there is one (once, at startup); true if a benchmark runs
		bool load();
		bool isActive();
		bool isBenchmarkRun();		// This session is a benchmark run (still running or finished): no challenges, surprises or journal

		// The act to start now (zone and act as in the game's RAM), or -1; the game then starts it
		int takeLevelToStart();
		uint8_t getCharacters();

		// Each game frame while a benchmark runs: the controller input to use instead of the real one. Also counts the
		// act's frames and asks for the next act when they're used up.
		bool getInput(uint16_t& outInput);

		// All acts played: the game quits (the profiler report gets written on the way out)
		bool isFinished();
		void finish();		// Renames the benchmark file, so the next start is a normal one
	}
}

#endif
