/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's vaults for the Ring Bank, places on the Flying Battery put together from pieces of the level in the
*	player's ROM
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <functional>
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"


namespace n3ds
{
	namespace gear
	{
		// What makes the Vault Defense different there
		enum class Gimmick : uint8 { NONE, WIND, LIFT, BELT, MUSHROOMS, WATER, ICICLES, BUMPERS };

		struct Platform			// Everyone can jump up through it
		{
			int mX;
			int mWidth;
			int mY;
		};

		struct VaultTheme
		{
			const char* mName;
			const char* mDescription;
			const char* mWelcome;			// Robotnik's
			Gimmick mGimmick;
			uint32 mCapsule[4];				// From dark to light; all 0 for the colors that come with the prizes
			Platform mPlatforms[3];			// Without a width: not there
		};
		const VaultTheme& getVaultTheme(int vault);

		// What stands around in there: mushrooms, bumpers or floating ice. The middle, for mushrooms the floor below it
		static const int NUM_VAULT_THINGS = 3;
		const Vec2i* getVaultThings(int vault);		// Without an x: not there
		void drawVaultThings(int vault, const std::function<void(int, Bitmap&, const Vec2i&)>& receive);		// All their pictures

		// A room is wider than the screen: the Vault Defense shows its left part, the page of the bank the rest
		static const int VAULT_HEIGHT = 152;
		static const int VAULT_SHIFT = 107;				// To the bank's part
		static const int SKY_WIDTH = 512;				// It starts over after that
		static const int BELT_WIDTH = 128;
		static const int VAULT_FLOOR_Y = 135;
		static const int LIFT_X = 48;
		static const int LIFT_WIDTH = 64;
		static const int LIFT_HEIGHT = 32;
		static const int LIFT_ROD_X = 64;				// Next to the lift in "mMoving"

		struct VaultPicture
		{
			std::vector<uint32> mRoom;		// As wide as the canvas. See-through where the sky is, if it moves
			std::vector<uint32> mMoving;	// The sky, the lift or the belt; only for the Vault Defense
		};
		bool drawVault(int vault, bool isDefended, VaultPicture& outPicture);
		void drawVaultCard(int vault, int width, int height, std::vector<uint32>& outPixels);		// At half the size

		// Robotnik's podium only has a right end in the zone, this gives it a mirrored left one
		static const int PODIUM_WIDTH = 64;
		static const int PODIUM_HEIGHT = 24;
		void completePodium(Bitmap& bitmap, int x, int y);

		// A name for each level, the numbers never end
		std::string getLevelName(uint32 level);
		bool hasOwnDoor(int vault);		// Not the hatch from Flying Battery
		uint32 getHatchColor(uint32 level, int light);		// Of 256; a new one every five levels, 0 for the original
	}
}

#endif
