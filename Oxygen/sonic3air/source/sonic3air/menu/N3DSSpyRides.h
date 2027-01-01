/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: The rides through Eggspionage's bigger places.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		namespace rides
		{
			// All parts that don't move, as far as they're in that room (or in the gap between the rooms)
			struct Progress
			{
				int mRide = 0, mY = 0;
			};
			bool paint(Bitmap& target, int top, int room, Progress& progress);		// Takes a few frames. False if it needs to go on
			bool isCrossed(int room);

			// Over there: "Up: into the tube to the Archive"
			std::string getHint(const Ride& ride, bool back);
			uint32 getColor(RideKind kind);

			// Pictures of what moves, from the game's own zones. Only what the map needs
			uint32 getKinds();				// The ones on this map
			void unpack(uint32 kinds);		// Their pictures. May be done on the side
			void finish();					// Once that's done
			void release();

			// Behind and in front of the people. The position of the rider on the screen, and how long they've been on it
			void drawAir(const Ride& ride, int left, int top, float clock, float alpha, int riders, int loading);		// How many are on it, and for how long somebody has been in the cannon
			void drawLift(int x, int floor, float alpha);
			bool drawPlatformOf(const Ride& ride, int left, int top, int x, int y, float clock, float alpha);		// Propellers instead of a lift. False if there are none here
			void drawChute(int x, int floor, float alpha);
			void drawHandle(int x, int floor, float alpha);
			void drawGlass(int x, int floor, float alpha);
			void drawSmoke(int x, int floor, int ticks, float alpha);
		}
	}
}

#endif
