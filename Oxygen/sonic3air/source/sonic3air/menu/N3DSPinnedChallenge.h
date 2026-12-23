/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the card of the daily challenge that's pinned in the 3DS menu, for the main menu and the pause menu
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace pinnedchallenge
	{
		static const int CARD_WIDTH = 160;

		int getCardHeight();		// As high as its text needs; 0 if none is pinned
		void drawCard(Drawer& drawer, int x, int bottom, float alpha);		// It fits into a corner at the bottom left
	}
}

#endif
