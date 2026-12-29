/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: whoever plays as a character from a mod that isn't turned on here is seen in the pictures kept for Eggspionage
*	(see "N3DSGuests.h"), instead of as a Sonic in other colors. They're fewer than a real character has, but it's them.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/platform/3ds/N3DSLook.h"

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace guestsprites
	{
		bool prepare(const Look& look);			// Gets the pictures from the SD card, if there are any; returns if there are
		bool isReady(const Look& look);

		// Like "s3air::drawPlayerSprite", with one of Sonic's animation sprites. Returns false if nothing's here for that look
		bool draw(const Look& look, const Vec2i& position, uint16 animationSprite, uint8 flags, uint16 frameNumber, const Color& color, const Color& offscreenColor, uint64 spriteTag);

		bool getPortrait(const Look& look, Bitmap& outBitmap);		// The head
	}
}

#endif
