/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's vaults for the Ring Bank (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearVaults.h"
#include "sonic3air/menu/N3DSRomSprites.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using romsprites::LevelPiece;

			const VaultTheme THEMES[ringbank::NUM_VAULTS] =
			{
				{ "The Vault",	 "Where it all began. Mine, and only a bit yours.", "", Gimmick::NONE, { 0, 0, 0, 0 }, { { 0, 0, 0 }, { 0, 0, 0 } } },
				{ "Sky Deck",	 "Out in the clouds. Mind the wind! No refunds.", "What a view! Worth every ring. Every one of YOURS.", Gimmick::WIND,
				  { rgb(0x242448), rgb(0x6c6cb4), rgb(0xb4b4fc), rgb(0xfcfcfc) }, { { 16, 96, 88 }, { 290, 60, 72 } } },
				{ "Engine Room", "Nice and warm, with a lift that never stops.", "Don't touch the pipes. Or the lift. Or anything.", Gimmick::LIFT,
				  { rgb(0x480000), rgb(0x902400), rgb(0xfc6c24), rgb(0xfcd890) }, { { 0, 32, 92 }, { 0, 0, 0 } } },
				{ "Cargo Belt",	 "The floor moves! That's modern. And expensive.", "Stand still, and you'll still get somewhere. Genius!", Gimmick::BELT,
				  { rgb(0x240048), rgb(0x6c2490), rgb(0xb46cfc), rgb(0xfcd8fc) }, { { 0, 112, 90 }, { 290, 60, 72 } } }
			};

			const uint8 FLYING_BATTERY = 4;
			const int WIDTH = 512;							// Of the bitmap for all pieces
			const int FULL = Canvas::WIDTH + VAULT_SHIFT;	// Of a room
			const int EXTRA = VAULT_HEIGHT;					// Below the room there's what moves

			// Robotnik's hatch and his podium
			const Recti PODIUM(222, 111, PODIUM_WIDTH, PODIUM_HEIGHT);
			#define HATCH_PIECES	{ false, 0x1160, 0x06b0, Recti(222, 39, 64, 64), 0, 0 },  { false, 0x10c0, 0x0680, PODIUM, 0, 0 }

			const LevelPiece FIRST[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, 0, FULL, 152), 60, 0 },						// The wall far behind
				{ false, 0x0900, 0x0400, Recti(96, 7, 128, 128), 76, 0 },						// Some of the big riveted plates
				{ false, 0x0900, 0x0400, Recti(224, 7, 203, 128), 76, 0 },
				{ false, 0x08a0, 0x0380, Recti(0, VAULT_FLOOR_Y, FULL, 17), 0, 0xff181014 },	// The grating as the floor
				HATCH_PIECES
			};
			const LevelPiece SKY[] =
			{
				{ true,  0x0200, 0x0060, Recti(0, EXTRA, SKY_WIDTH, 152), 0, 0 },
				{ false, 0x0b00, 0x0118, Recti(48, 15, 16, 120), 40, 0 },						// A mast
				{ false, 0x0b80, 0x0180, Recti(208, 7, 219, 128), 40, 0 },						// The hull of the airship
				{ false, 0x0b00, 0x0200, Recti(0, VAULT_FLOOR_Y, FULL, 17), 0, 0 },
				HATCH_PIECES,
				{ false, 0x1000, 0x0180, Recti(16, 88, 96, 32), 0, 0 },
				{ false, 0x1000, 0x0180, Recti(290, 72, 30, 32), 0, 0 }
			};
			const LevelPiece ENGINE[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, 0, FULL, 152), 60, 0 },
				{ false, 0x0280, 0x0480, Recti(0, 0, 208, 96), 96, 0 },
				{ false, 0x0900, 0x0400, Recti(208, 7, 219, 128), 76, 0 },
				{ false, 0x08a0, 0x0380, Recti(0, VAULT_FLOOR_Y, FULL, 17), 0, 0xff181014 },
				HATCH_PIECES,
				{ false, 0x1000, 0x0180, Recti(0, EXTRA, LIFT_WIDTH, LIFT_HEIGHT), 0, 0 },
				{ false, 0x0a30, 0x0700, Recti(LIFT_ROD_X, EXTRA, 32, LIFT_HEIGHT), 0, 0 },
				{ false, 0x1020, 0x0180, Recti(0, 92, 32, 32), 0, 0 }
			};
			const LevelPiece BELT[] =
			{
				{ true,  0x0000, 0x04a8, Recti(0, 0, FULL, 152), 60, 0xff080810 },
				{ false, 0x0a00, 0x0728, Recti(0, 0, 208, 96), 56, 0 },							// One of the big drums
				{ false, 0x0900, 0x0400, Recti(208, 7, 219, 128), 76, 0 },
				{ false, 0x1000, 0x0180, Recti(0, VAULT_FLOOR_Y, FULL, 17), 0, 0xff181014 },
				HATCH_PIECES,
				{ false, 0x1000, 0x0180, Recti(0, EXTRA, BELT_WIDTH, 17), 0, 0xff181014 },
				{ false, 0x1010, 0x0180, Recti(0, 90, 112, 32), 0, 0 },
				{ false, 0x1000, 0x0180, Recti(290, 72, 30, 32), 0, 0 }
			};

			struct Scene
			{
				const LevelPiece* mPieces;
				size_t mCount;
				size_t mOnlyDefended;		// The last ones, they would look odd behind the bank's panel
				int mHeight;
				Vec2i mEnds[2];				// The girders only have a left end in the zone. These places get a mirrored one, to the left of here. Without an x: not there
				Vec2i mLeftEnd;				// To be mirrored
			};
			const int END_WIDTH = 16;
			const int GIRDER_HEIGHT = 32;
			const Scene SCENES[ringbank::NUM_VAULTS] =
			{
				{ FIRST,  sizeof(FIRST) / sizeof(FIRST[0]),	  0, VAULT_HEIGHT, { Vec2i(0, 0), Vec2i(0, 0) }, Vec2i(0, 0) },
				{ SKY,	  sizeof(SKY) / sizeof(SKY[0]),		  1, EXTRA + VAULT_HEIGHT, { Vec2i(112, 88), Vec2i(0, 0) }, Vec2i(16, 88) },
				{ ENGINE, sizeof(ENGINE) / sizeof(ENGINE[0]), 0, EXTRA + LIFT_HEIGHT, { Vec2i(LIFT_WIDTH, EXTRA), Vec2i(32, 92) }, Vec2i(0, EXTRA) },
				{ BELT,	  sizeof(BELT) / sizeof(BELT[0]),	  1, EXTRA + 17, { Vec2i(112, 90), Vec2i(0, 0) }, Vec2i(290, 72) }
			};

			bool drawScene(int vault, bool isDefended, Bitmap& bitmap)
			{
				const Scene& scene = SCENES[vault];
				if (!romsprites::drawLevelPieces(FLYING_BATTERY, 0, scene.mPieces, scene.mCount - (isDefended ? 0 : scene.mOnlyDefended), WIDTH, scene.mHeight, bitmap, 0))
					return false;
				completePodium(bitmap, PODIUM.x, PODIUM.y);
				for (const Vec2i& end : scene.mEnds)
				{
					for (int y = 0; end.x > 0 && y < GIRDER_HEIGHT; ++y)
					{
						// The corner is cut off, and there may be some background: that stays as it is
						const uint32 around = bitmap.getPixel(scene.mLeftEnd.x, scene.mLeftEnd.y + GIRDER_HEIGHT - 1);
						for (int x = 0; x < END_WIDTH; ++x)
						{
							const uint32 pixel = bitmap.getPixel(scene.mLeftEnd.x + x, scene.mLeftEnd.y + y);
							const bool inCorner = (x + (GIRDER_HEIGHT - 1 - y) < 5);
							if (!inCorner || ((pixel >> 24) != 0 && pixel != around))
								bitmap.setPixel(end.x - 1 - x, end.y + y, pixel);
						}
					}
				}
				return true;
			}

			inline uint32 getScenePixel(const Bitmap& bitmap, int vault, int x, int y)
			{
				const uint32 pixel = bitmap.getPixel(x, y);
				if ((pixel >> 24) != 0)
					return pixel;
				return (THEMES[vault].mGimmick == Gimmick::WIND) ? bitmap.getPixel(x, EXTRA + y) : 0xff000000;
			}
		}


		const VaultTheme& getVaultTheme(int vault)
		{
			return THEMES[clamp(vault, 0, ringbank::NUM_VAULTS - 1)];
		}

		void completePodium(Bitmap& bitmap, int x, int y)
		{
			const int END = 16;
			for (int k = 0; k < PODIUM_HEIGHT; ++k)
			{
				for (int i = 0; i < END; ++i)
					bitmap.setPixel(x + i, y + k, bitmap.getPixel(x + PODIUM_WIDTH - 1 - i, y + k));
			}
		}

		bool drawVault(int vault, bool isDefended, VaultPicture& outPicture)
		{
			Bitmap bitmap;
			outPicture.mRoom.assign(Canvas::WIDTH * VAULT_HEIGHT, rgb(0x100818));
			outPicture.mMoving.clear();
			if (!drawScene(vault, isDefended, bitmap))
				return false;
			const int shift = isDefended ? 0 : VAULT_SHIFT;
			const Gimmick gimmick = THEMES[vault].mGimmick;
			for (int y = 0; y < VAULT_HEIGHT; ++y)
			{
				for (int x = 0; x < Canvas::WIDTH; ++x)
					outPicture.mRoom[x + y * Canvas::WIDTH] = (isDefended && gimmick == Gimmick::WIND) ? bitmap.getPixel(x + shift, y) : getScenePixel(bitmap, vault, x + shift, y);
			}
			if (isDefended && gimmick != Gimmick::NONE)
			{
				const int width = (gimmick == Gimmick::WIND) ? SKY_WIDTH : BELT_WIDTH;
				const int height = SCENES[vault].mHeight - EXTRA;
				outPicture.mMoving.resize((size_t)(width * height));
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
						outPicture.mMoving[x + y * width] = bitmap.getPixel(x, EXTRA + y);
				}
			}
			return true;
		}

		void drawVaultCard(int vault, int width, int height, std::vector<uint32>& outPixels)
		{
			outPixels.assign((size_t)(width * height), rgb(0x100818));
			Bitmap bitmap;
			if (!drawScene(vault, true, bitmap))
				return;
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					// From the bottom of the room up
					const int sourceX = x * 2 + (Canvas::WIDTH - width * 2) / 2;
					const int sourceY = VAULT_HEIGHT - (height - y) * 2;
					if (sourceX < 0 || sourceY < 0)
						continue;
					const uint32 upper = mix(getScenePixel(bitmap, vault, sourceX, sourceY), getScenePixel(bitmap, vault, sourceX + 1, sourceY), 128);
					const uint32 lower = mix(getScenePixel(bitmap, vault, sourceX, sourceY + 1), getScenePixel(bitmap, vault, sourceX + 1, sourceY + 1), 128);
					outPixels[x + y * width] = mix(upper, lower, 128) | 0xff000000;
				}
			}
		}

		std::string getLevelName(uint32 level)
		{
			static const char* const NAMES[10] = { "Piggy Bank", "Shoe Box", "Cookie Jar", "Lunch Box", "Tin Safe", "Steel Safe", "Thick Safe", "Very Thick Safe", "Egg Safe", "Egg Vault" };
			return (level <= 10) ? std::string(NAMES[std::max<uint32>(level, 1) - 1]) : ("Egg Vault Mk. " + std::to_string(level - 9));
		}

		uint32 getHatchColor(uint32 level, int light)
		{
			// Silver, gold, and then the colors of the emeralds, over and over
			static const uint32 COLORS[7][3] =
			{
				{ rgb(0x484868), rgb(0x9090b4), rgb(0xfcfcfc) },
				{ rgb(0x906c00), rgb(0xfcd800), rgb(0xfcfcb4) },
				{ rgb(0x006c24), rgb(0x24fc48), rgb(0xd8fcd8) },
				{ rgb(0x003690), rgb(0x2490fc), rgb(0xb4fcfc) },
				{ rgb(0x900048), rgb(0xfc48b4), rgb(0xfcd8fc) },
				{ rgb(0x480090), rgb(0x9048fc), rgb(0xd8d8fc) },
				{ rgb(0x900000), rgb(0xfc2424), rgb(0xfcd8d8) }
			};
			if (level <= 5)
				return 0;
			const uint32* colors = COLORS[((level - 1) / 5 - 1) % 7];
			return (light < 128) ? mix(colors[0], colors[1], light * 2) : mix(colors[1], colors[2], (light - 128) * 2);
		}
	}
}

#endif
