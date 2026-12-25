/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the characters of the "Extra Character Framework" mod (like Mighty, Ray and Amy) in this port's own modes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace extrachars
	{
		// Where the game's own have 0 to 4 (see "global.characters"), these start at 0x10
		static const uint8 FIRST = 0x10;
		struct ExtraCharacter
		{
			std::string mKey;		// The mod's own name for it, like "JUWL-Mighty"
			std::string mName;		// Like "MIGHTY"
		};
		const std::vector<ExtraCharacter>& getAll();		// Empty without the mod; main thread only

		uint8 select(uint8 characters);			// For a level that's just being started. Returns which of the game's own it's based on

		int getPlaying();						// Which one the player is in this level, or -1
		uint64 getSpriteKey(int index, uint16 animationSprite);		// They have the same numbers as Sonic's; 0 if there's none

		void update();							// Each frame: remembers who was played last
		std::string getLastKey();				// Empty for one of the game's own
		void onSelected(uint8 characters);		// In a menu, that counts as well

		bool drawFrame(const std::string& key, uint16 animationSprite, Bitmap& outBitmap, Vec2i& outOrigin);
	}
}

#endif
