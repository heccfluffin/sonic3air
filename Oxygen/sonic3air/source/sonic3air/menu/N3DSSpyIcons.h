/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the monitors in Eggspionage. The game's own ones, with an icon for each job, and what the little games are made of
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
		namespace icons
		{
			const int ICON_SIZE = 16;
			const int WINDOW_WIDTH = 272;		// The big monitor for the little games
			const int WINDOW_HEIGHT = 168;
			const int SCREEN_X = 16;
			const int SCREEN_Y = 14;
			const int SCREEN_WIDTH = 240;
			const int SCREEN_HEIGHT = 132;

			enum Special { LIGHTNING = -1, FIRE = -2, STATIC = -3 };		// The game's own icons, for those who take a station

			void paintIcon(Bitmap& target, int x, int y, int station);		// 16 x 16
			void paintMonitor(Bitmap& target, int centerX, int floorY, int station, uint32 tint = 0);
			void paintRing(Bitmap& target, int x, int y, int size);
			void paintSphere(Bitmap& target, int x, int y, int size, uint32 color);	// Like the blue ones
			void paintButton(Bitmap& target, int x, int y);					// A tile with a golden frame, 26 x 26
			void paintWindow(Bitmap& target);
		}
	}
}

#endif
