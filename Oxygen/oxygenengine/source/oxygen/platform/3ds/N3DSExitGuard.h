/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: making sure that exiting the game always returns to the HOME Menu.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once


namespace n3ds
{
	namespace exitguard
	{
		// Call when the game starts to exit (after the main loop ended, settings already saved).
		// Starts a watchdog: if the process hasn't ended after the given time (i.e. a shutdown step hangs), it ends the process
		// itself, so the 3DS returns to the HOME Menu instead of staying on a black screen. In that case, it writes the step
		// that hung to "savedata/exit_hang.txt" for debugging.
		void start(unsigned int seconds);

		// Call at the very beginning of the exit, before saving. If nothing at all gets done for two minutes (an SD card that doesn't
		// answer any more), or if the watchdog above gets stuck itself, it ends the process the hard way, with no help from anything else.
		void startLastResort();

		// Records (and logs) the shutdown step that starts now
		void step(const char* name);

		// Shows "Saving..." on the bottom screen, so the exit doesn't look frozen while settings get written to the SD card
		void showExitMessage();

		// The short way out: tells the system that the program closes and ends the process, without taking the game apart first. The system
		// frees all memory at once anyway. Files have to be written, and sound and graphics given back before that.
		// Not possible if some old homebrew launcher waits for the program to return to it, and not done any more if it ever hung with this
		// build: then the game takes the long way out, like it always did before.
		bool canLeaveDirectly();
		void leave();
	}
}
