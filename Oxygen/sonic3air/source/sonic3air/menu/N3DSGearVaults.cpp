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
				{ "The Vault",	 "Where it all began. Mine, and only a bit yours.", "", Gimmick::NONE, { 0, 0, 0, 0 }, { } },
				{ "Sky Deck",	 "Out in the clouds. Mind the wind! No refunds.", "What a view! Worth every ring. Every one of YOURS.", Gimmick::WIND,
				  { rgb(0x242448), rgb(0x6c6cb4), rgb(0xb4b4fc), rgb(0xfcfcfc) }, { { 16, 96, 88 }, { 290, 60, 72 } } },
				{ "Engine Room", "Nice and warm, with a lift that never stops.", "Don't touch the pipes. Or the lift. Or anything.", Gimmick::LIFT,
				  { rgb(0x480000), rgb(0x902400), rgb(0xfc6c24), rgb(0xfcd890) }, { { 0, 32, 92 } } },
				{ "Cargo Belt",	 "The floor moves! That's modern. And expensive.", "Stand still, and you'll still get somewhere. Genius!", Gimmick::BELT,
				  { rgb(0x240048), rgb(0x6c2490), rgb(0xb46cfc), rgb(0xfcd8fc) }, { { 0, 112, 90 }, { 290, 60, 72 } } },
				{ "Mushroom Cellar", "Deep in the woods. The mushrooms are bouncy!", "Ah, fresh air! And free lunch. Don't eat the red ones.", Gimmick::MUSHROOMS,
				  { rgb(0x003624), rgb(0x006c24), rgb(0x24d848), rgb(0xd8fc90) }, { { 0, 96, 84 }, { 290, 60, 60 }, { 100, 28, 44 } } },
				{ "Sunken Palace", "A palace! A bit damp, now and then. Very damp.", "The tide comes and goes as it likes. I can't swim, by the way!", Gimmick::WATER,
				  { rgb(0x002448), rgb(0x006cb4), rgb(0x48d8fc), rgb(0xd8fcfc) }, { { 26, 28, 72 }, { 74, 28, 40 }, { 290, 28, 72 } } },
				{ "Ice Box",	 "Rings stay fresh in here. Look out above!", "Brr! Whose idea was this? Don't slam the door, the icicles...", Gimmick::ICICLES,
				  { rgb(0x242490), rgb(0x6c6cfc), rgb(0xb4d8fc), rgb(0xfcfcfc) }, { { 4, 64, 86 }, { 72, 64, 50 }, { 288, 60, 76 } } },
				{ "Las Eggas", "Neon lights and bumpers! The bank always wins.", "Welcome to Las Eggas! What happens here gets charged to you.", Gimmick::BUMPERS,
				  { rgb(0x480024), rgb(0xb40048), rgb(0xfc48b4), rgb(0xfcd8fc) }, { { 0, 96, 91 }, { 290, 60, 73 } } }
			};

			const uint8 FLYING_BATTERY = 4;
			const uint8 HYDROCITY = 1;
			const uint8 CARNIVAL_NIGHT = 3;
			const uint8 ICE_CAP = 5;
			const uint8 MUSHROOM_HILL = 7;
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

			// In the other zones, the hatch comes from Flying Battery later. It sits in a wall made of what the zone has, and the podium is from there, too
			const LevelPiece CELLAR[] =
			{
				{ true,  0x0000, 0x0138, Recti(0, 0, FULL, 152), 70, 0 },						// The forest
				{ false, 0x1200, 0x0710, Recti(190, 23, 128, 112), 30, 0 },						// An old temple's wall
				{ false, 0x0380, 0x067a, Recti(0, 129, FULL, 23), 0, 0 },
				{ false, 0x0600, 0x050a, Recti(222, 111, PODIUM_WIDTH, PODIUM_HEIGHT), 0, 0 },
				{ false, 0x0600, 0x050a, Recti(0, 80, 96, 34), 0, 0 },
				{ false, 0x0610, 0x050a, Recti(100, 40, 28, 22), 0, 0 },
				{ false, 0x0600, 0x050a, Recti(290, 56, 64, 34), 0, 0 }
			};
			const LevelPiece SUNKEN[] =
			{
				{ true,  0x0000, 0x0060, Recti(0, 0, FULL, 152), 30, 0 },						// The great hall
				{ false, 0x0600, 0x0100, Recti(190, 7, 128, 128), 70, 0 },						// Brickwork
				{ false, 0x0620, 0x047f, Recti(0, 134, FULL, 18), 0, 0 },
				{ false, 0x0610, 0x0420, Recti(222, 111, 32, PODIUM_HEIGHT), 0, 0 },
				{ false, 0x0610, 0x0420, Recti(254, 111, 32, PODIUM_HEIGHT), 0, 0 },
				{ false, 0x0610, 0x0420, Recti(24, 71, 32, 64), 0, 0 },							// Pillars to stand on
				{ false, 0x0610, 0x0440, Recti(72, 39, 32, 32), 0, 0 },
				{ false, 0x0610, 0x0420, Recti(72, 71, 32, 64), 0, 0 },
				{ false, 0x0610, 0x0420, Recti(288, 71, 32, 64), 0, 0 }
			};
			const LevelPiece ICE[] =
			{
				{ true,  0x0000, 0x0100, Recti(0, 0, FULL, 152), 50, 0xff000000 },
				{ false, 0x2f40, 0x0180, Recti(190, 11, 64, 125), 60, 0 },						// Blocks of ice with snow on top
				{ false, 0x1a00, 0x0a80, Recti(254, 11, 64, 125), 60, 0 },
				{ false, 0x0600, 0x037a, Recti(0, 130, FULL, 22), 0, 0 },
				{ false, 0x2f40, 0x0183, Recti(222, 111, 32, PODIUM_HEIGHT), 0, 0 },
				{ false, 0x1a20, 0x0a83, Recti(254, 111, 32, PODIUM_HEIGHT), 0, 0 }
			};
			const LevelPiece CASINO[] =
			{
				{ true,  0x0000, 0x0100, Recti(0, 0, FULL, 152), 30, 0xff000000 },				// The city at night
				{ false, 0x0b90, 0x0100, Recti(206, 7, 96, 128), 80, 0 },						// The back of a ride
				{ false, 0x1100, 0x093f, Recti(0, 134, 224, 18), 0, 0xff100818 },
				{ false, 0x1100, 0x093f, Recti(224, 134, 203, 18), 0, 0xff100818 },
				{ false, 0x0600, 0x061f, Recti(222, 111, PODIUM_WIDTH, PODIUM_HEIGHT), 0, 0 },
				{ false, 0x0600, 0x061f, Recti(0, 90, 96, 33), 0, 0 },
				{ false, 0x0600, 0x061f, Recti(290, 72, 32, 33), 0, 0 }
			};

			// Not a level's own, but its objects
			const Vec2i THINGS[ringbank::NUM_VAULTS][NUM_VAULT_THINGS] =
			{
				{ }, { }, { }, { },
				{ Vec2i(48, 135), Vec2i(296, 135), Vec2i(0, 0) },
				{ },
				{ Vec2i(36, 100), Vec2i(104, 64), Vec2i(318, 90) },
				{ Vec2i(48, 52), Vec2i(118, 70), Vec2i(302, 40) }
			};

			// The door is Flying Battery's hatch, made of something else in the other zones
			const int FIRST_ZONE_VAULT = 4;
			const int ICE_VAULT = 6;
			struct Door
			{
				uint32 mRing[6];		// From dark to light
				uint32 mStripes[6];		// Every second part of the ring, all 0 for none
				uint32 mMiddle[3];
			};
			const Door DOORS[ringbank::NUM_VAULTS - FIRST_ZONE_VAULT] =
			{
				{ { rgb(0x482400), rgb(0x6c3600), rgb(0x904800), rgb(0xb46c24), rgb(0xd89048), rgb(0xfcd890) }, { }, { rgb(0x002400), rgb(0x249024), rgb(0xb4fc6c) } },		// Wood, with moss on the inside
				{ { rgb(0x003648), rgb(0x006c6c), rgb(0x249090), rgb(0x48b4a0), rgb(0x90d8c0), rgb(0xfcfcb4) }, { }, { rgb(0x000048), rgb(0x2448b4), rgb(0xb4fcfc) } },		// Old copper, and a window into the water
				{ { rgb(0x244890), rgb(0x486cd8), rgb(0x6c90fc), rgb(0x90b4fc), rgb(0xd8d8fc), rgb(0xfcfcfc) }, { }, { rgb(0x002490), rgb(0x6cb4fc), rgb(0xfcfcfc) } },		// Ice with snow on top
				{ { rgb(0x6c0000), rgb(0x900000), rgb(0xd80000), rgb(0xfc0000), rgb(0xfc6c6c), rgb(0xfcfcfc) }, { rgb(0x6c6c90), rgb(0x9090b4), rgb(0xb4b4d8), rgb(0xd8d8fc), rgb(0xfcfcfc), rgb(0xfcfcfc) }, { rgb(0x482400), rgb(0xfcb400), rgb(0xfcfcb4) } },		// Red and white, like the rides
			};

			uint32 getDoorPixel(int vault, uint32 pixel, int x, int y)
			{
				// The hatch's own colors, those of the ring from dark to light
				static const uint32 RING[6] = { rgb(0x902400), rgb(0xb44800), rgb(0xd86c00), rgb(0xfc9000), rgb(0xfcb46c), rgb(0xfcfcfc) };
				const Door& door = DOORS[vault - FIRST_ZONE_VAULT];
				const int dx = x * 2 - 63;
				const int dy = y * 2 - 63;
				const bool outside = (dx * dx + dy * dy >= 46 * 46);
				for (int k = 0; outside && k < 6; ++k)
				{
					if (pixel != RING[k])
						continue;
					const int part = (int)((std::atan2((float)dy, (float)dx) + PI_FLOAT) * 8.0f / PI_FLOAT + 0.5f);
					if (door.mStripes[0] != 0 && (part & 1) != 0)
						return door.mStripes[k];
					if (vault == ICE_VAULT && dy < -43 + ((x * 5) % 7) * 2)
						return door.mRing[std::min(std::max(k, 3) + 1, 5)];		// Snow
					return door.mRing[k];
				}
				const int light = std::min((int)((pixel & 0xff) + (pixel >> 8 & 0xff) + (pixel >> 16 & 0xff)) * 256 / 756, 255);
				if (!outside && pixel == rgb(0x242424))
					return mix(rgb(0x000000), door.mMiddle[0], 128);
				return (light < 128) ? mix(door.mMiddle[0], door.mMiddle[1], light * 2) : mix(door.mMiddle[1], door.mMiddle[2], (light - 128) * 2);
			}

			struct Scene
			{
				uint8 mZone;
				uint8 mAct;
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
				{ FLYING_BATTERY, 0, FIRST,  sizeof(FIRST) / sizeof(FIRST[0]),	  0, VAULT_HEIGHT, { Vec2i(0, 0), Vec2i(0, 0) }, Vec2i(0, 0) },
				{ FLYING_BATTERY, 0, SKY,	  sizeof(SKY) / sizeof(SKY[0]),		  1, EXTRA + VAULT_HEIGHT, { Vec2i(112, 88), Vec2i(0, 0) }, Vec2i(16, 88) },
				{ FLYING_BATTERY, 0, ENGINE, sizeof(ENGINE) / sizeof(ENGINE[0]), 0, EXTRA + LIFT_HEIGHT, { Vec2i(LIFT_WIDTH, EXTRA), Vec2i(32, 92) }, Vec2i(0, EXTRA) },
				{ FLYING_BATTERY, 0, BELT,	  sizeof(BELT) / sizeof(BELT[0]),	  1, EXTRA + 17, { Vec2i(112, 90), Vec2i(0, 0) }, Vec2i(290, 72) },
				{ MUSHROOM_HILL, 0, CELLAR, sizeof(CELLAR) / sizeof(CELLAR[0]), 1, VAULT_HEIGHT, { Vec2i(0, 0), Vec2i(0, 0) }, Vec2i(0, 0) },
				{ HYDROCITY, 0, SUNKEN, sizeof(SUNKEN) / sizeof(SUNKEN[0]), 1, VAULT_HEIGHT, { Vec2i(0, 0), Vec2i(0, 0) }, Vec2i(0, 0) },
				{ ICE_CAP, 1, ICE, sizeof(ICE) / sizeof(ICE[0]), 0, VAULT_HEIGHT, { Vec2i(0, 0), Vec2i(0, 0) }, Vec2i(0, 0) },
				{ CARNIVAL_NIGHT, 0, CASINO, sizeof(CASINO) / sizeof(CASINO[0]), 1, VAULT_HEIGHT, { Vec2i(0, 0), Vec2i(0, 0) }, Vec2i(0, 0) }
			};

			bool drawScene(int vault, bool isDefended, Bitmap& bitmap)
			{
				const Scene& scene = SCENES[vault];
				if (!romsprites::drawLevelPieces(scene.mZone, scene.mAct, scene.mPieces, scene.mCount - (isDefended ? 0 : scene.mOnlyDefended), WIDTH, scene.mHeight, bitmap, 0))
					return false;
				if (scene.mZone != FLYING_BATTERY)
				{
					// It looks different wherever he goes
					static const LevelPiece PIECES[] = { { false, 0x1160, 0x06b0, Recti(0, 0, 64, 64), 0, 0 } };
					Bitmap hatch;
					if (!romsprites::drawLevelPieces(FLYING_BATTERY, 0, PIECES, 1, 64, 64, hatch, 0))
						return false;
					for (int y = 0; y < hatch.getHeight(); ++y)
					{
						for (int x = 0; x < hatch.getWidth(); ++x)
						{
							const uint32 pixel = hatch.getPixel(x, y);
							if ((pixel >> 24) != 0)
								bitmap.setPixel(PODIUM.x + x, 39 + y, getDoorPixel(vault, pixel, x, y));
						}
					}
				}
				else
				{
					completePodium(bitmap, PODIUM.x, PODIUM.y);
				}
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

		const Vec2i* getVaultThings(int vault)
		{
			return THINGS[clamp(vault, 0, ringbank::NUM_VAULTS - 1)];
		}

		void drawVaultThings(int vault, const std::function<void(int, Bitmap&, const Vec2i&)>& receive)
		{
			using romsprites::ArtLoad;
			using romsprites::RomSprite;
			switch (getVaultTheme(vault).mGimmick)
			{
				case Gimmick::MUSHROOMS:
				{
					static const uint8 FRAMES[2] = { 0, 1 };			// The second one is squashed
					romsprites::drawFrames(RomSprite { { { ArtLoad::Type::NEMESIS, 0x14e846, 0x68e0 } }, 0x0a943c, { { 0x03e1fe, 0x4369, 0, 0, 0, 0x100 } }, 0, 0, 0x0a945c }, FRAMES, 2, receive);
					break;
				}
				case Gimmick::ICICLES:
				{
					static const uint8 FRAMES[3] = { 4, 3, 8 };			// The icicle, a floating platform, and what's left of them
					romsprites::drawFrames(RomSprite { { { ArtLoad::Type::KOSINSKI_MODULED, 0x3d4296, 0x0000 } }, 0x0a91bc, { { 0x3639c0, 0x4001, 0, 0, 0, 0x100 } }, 0, 0, 0x0a91dc }, FRAMES, 3, receive);
					break;
				}
				case Gimmick::BUMPERS:
				{
					static const uint8 FRAMES[2] = { 0, 1 };			// Also lit
					romsprites::drawFrames(RomSprite { { { ArtLoad::Type::NEMESIS, 0x394ab6, 0x6a20 } }, 0x0a8fbc, { { 0x2322ce, 0x4364, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8fdc }, FRAMES, 2, receive);
					break;
				}
				default:
					break;
			}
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
			if (isDefended && SCENES[vault].mHeight > EXTRA)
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

		bool hasOwnDoor(int vault)
		{
			return (vault >= FIRST_ZONE_VAULT);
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
