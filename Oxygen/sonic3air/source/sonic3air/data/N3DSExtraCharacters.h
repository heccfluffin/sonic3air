/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the characters of the "Extra Character Framework" mod (like Mighty, Ray and Amy) in this port's own modes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <rmxbase.h>

class PaletteBase;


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
		void forgetChoice();						// Something else starts
		void onLoading();							// An act is about to be loaded: with the one from above, no matter what

		int getPlaying();						// Which one the player is in this level, or -1
		void exchangePlaying(uint64& name, uint16& number);		// Puts in another one and gives back who it was; 0 for one of the game's own. Nothing happens without the mod
		uint64 getSpriteKey(int index, uint16 animationSprite);		// They have the same numbers as Sonic's; 0 if there's none
		uint64 getExtraSpriteKey(int index, uint16 animationSprite, uint32 time);	// What some have on top of that, like Ray's tail while he stands, or Amy's hammer; 0 if there's none

		void update();							// Each frame: remembers who was played last
		std::string getLastKey();				// Empty for one of the game's own
		void onSelected(uint8 characters);		// In a menu, that counts as well

		// For friends without the mod, see "Look"
		const Look& getLook(int index);			// Not set if there's no such character
		int find(const Look& look);				// The same one here, or -1 if this console doesn't have that mod
		const Look& getOwnLook();				// Of who was played last; also of a Sonic that a mod gave other pictures. Not set for the game's own
		const Look& getSonicLook();				// Only that Sonic
		bool isFromFramework(uint16 characters);	// In the place of one of the game's own, by one of the frameworks with slots
		const Look& getNumberedLook(uint16 characters);		// The MISC mods (Metal Madness, Fang and others) have their own numbers after the game's. Not set if it isn't one of those, or not known yet

		// A face for the menus: one of its own for those that have one (see "N3DSEmotes.h"), or the mod's own little picture if
		// it's here, or Sonic's in the character's colors
		void paintFace(uint32* outPixels, int size, uint8 characters, const Look& look, uint8 emote);
		std::string getLookName(uint8 characters, const Look& look);		// Like "Mighty", or "Sonic & Tails"

		// The palettes to draw someone else in, above and below the water line: in the colors of "index" if that's not -1, or else Sonic's
		// own, as the look says. Whoever is played here can have changed the ones of the game
		void updatePalettes(PaletteBase (&outPalettes)[2], int index, const Look& look);

		bool drawFrame(const std::string& key, uint16 animationSprite, Bitmap& outBitmap, Vec2i& outOrigin);
	}
}

#endif
