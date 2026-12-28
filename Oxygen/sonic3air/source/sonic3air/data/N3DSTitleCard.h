/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: another name on a zone's title card, from the letters of all the names the game has
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace titlecard
	{
		void setName(const std::string& name, uint8 zone);		// In capitals (without J, Q and X), for this zone. "ZONE" stays below it
		void clear();
		bool drawWord(const std::string& word, Bitmap& outBitmap);		// Its letters only, 24 high, with the dark box behind them. False if it isn't the right ROM
		void draw();			// In each frame, while the act is loaded
	}
}

#endif
