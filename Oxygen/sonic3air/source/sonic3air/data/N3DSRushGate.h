/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the goal of a Ring Rush's acts, the giant ring, and a wheel of prizes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace rushgate
	{
		static const int CENTER_UP = 48;			// From where the star post was to the middle of the ring. High enough for the whole wheel to fit above the ground
		static const int PULL_FRAMES = 26;
		static const int WHEEL_STOPS = 150;			// From here on, the prize is known
		static const int SHOW_FRAMES = 235;

		void prepare(int round);					// Its pictures, for the prizes of that act
		void clear();

		void enter(const Vec2i& center, int slot);	// The character is taken into it; "slot" is where the wheel will stop
		bool isRunning();
		int getFrames();
		void hurry();								// Right to the prize
		void update();								// Before each frame of the game: holds the character

		// After it. All of them are on the screen
		void drawWaiting(const Vec2i& center, int frames);
		void drawShow(const Vec2i& center);
	}
}

#endif
