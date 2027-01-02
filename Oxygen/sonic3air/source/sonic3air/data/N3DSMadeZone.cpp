/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts while they're being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeZone.h"
#include "oxygen/platform/3ds/N3DSHitchLog.h"
#include "sonic3air/data/N3DSCoop.h"
#include "sonic3air/data/N3DSMadeBackdrop.h"
#include "sonic3air/data/N3DSMadeLoading.h"
#include "sonic3air/data/N3DSMadeMusic.h"
#include "sonic3air/data/N3DSMadeGuests.h"
#include "sonic3air/data/N3DSMadeVisitors.h"
#include "sonic3air/data/N3DSMadeWater.h"
#include "sonic3air/data/N3DSMadeRides.h"
#include "sonic3air/data/N3DSRobotnikland.h"
#include "sonic3air/data/N3DSTitleCard.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/RawDataCollection.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/LemonScriptRuntime.h"


namespace n3ds
{
	namespace madezone
	{
		namespace
		{
			madeact::Act gAct;
			madeact::Act gBefore;		// While gAct is a prison
			int gFrames = 0;
			int gGateX = 0;
			std::vector<int16> gFirstBlocks;		// See "getBlock"
			std::vector<int16> gNextBlocks;
			std::vector<madeact::RomPatch> gOwnRom;		// What was there before
			std::vector<uint16> gTileWords;
			std::vector<int> gNearPieces, gNearBlocks, gNearTiles;		// Those that have their number around the camera
			int gPieceColumn = -1;				// Where the camera was the last time
			int gArrivalHeight = 0;
			int gGateFrames = 0;		// Since the character went through
			bool gHasArrived = false;	// The act has started since it was loaded
			bool gIsPosing = false;
			int gNumber = -1;			// The act's, on the title card
			enum class Arena : uint8 { NONE, WAITING, LOCKED, OPEN };
			Arena gArena = Arena::NONE;
			int gArenaFrames = 0;		// Since it was locked or opened
			int gArenaBottom = -1;		// The camera's limit there: with the ground further down in the picture, there's space for somebody big
			uint64 gSignKeys[8] = {};	// The faces: Sonic, Tails, Knuckles, Robotnik, three of it turning; and the stick

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// The ROM's table with each act's song: the game's own copy of it is in the RAM, so another one can be in there for a while.
			// That way, it's the right one from the first note on
			int gOwnMusic = -1;			// Of both acts, one in each byte
			uint32 gLimitsAddress = 0;	// The same for how far the camera goes
			uint8 gOwnLimits[8] = {};

			void setMusic(int music)
			{
				// Both acts': the game goes by the number on the title card, and in a full zone, that's a different one
				uint8* songs = emu().getRom() + 0x005f82 + (uint32)gAct.mZone * 2;
				if (music >= 0 && gOwnMusic < 0)
					gOwnMusic = (songs[0] << 8) + songs[1];
				if (gOwnMusic >= 0)
				{
					songs[0] = (uint8)((music >= 0) ? music : (gOwnMusic >> 8));
					songs[1] = (uint8)((music >= 0) ? music : gOwnMusic);
				}
				if (music < 0)
					gOwnMusic = -1;
			}

			void setHue(int degrees)	{ RenderParts::instance().getPaletteManager().setHue(degrees); }

			void add16(std::vector<uint8>& data, int value)
			{
				data.push_back((uint8)(value >> 8));
				data.push_back((uint8)value);
			}

			const char* getInitials(uint8 zone)
			{
				static const char* const INITIALS[12] = { "aiz", "hcz", "mgz", "cnz", "fbz", "icz", "lbz", "mhz", "soz", "lrz", "ssz", "dez" };
				return INITIALS[(zone < 12) ? zone : 0];
			}

			void setSprite(uint64 key, Bitmap& bitmap, Vec2i origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap().swap(bitmap);
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			// The signpost from the end of the game's own first acts
			void prepareSign()
			{
				using namespace romsprites;
				if (gSignKeys[0] != 0 && SpriteCollection::instance().hasSprite(gSignKeys[0]))
					return;
				for (int k = 0; k < 8; ++k)
					gSignKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeact_sign_%d", k));
				static const uint8 FACES[7] = { 0, 1, 2, 3, 4, 5, 6 };
				const uint32 paletteLine1 = 0x0a8a3c;		// Not needed for it
				drawFrames(RomSprite { { { ArtLoad::Type::OBJECT_FRAME, 0x083b6c, 0, 0x0dcc76 } }, paletteLine1, { { 0x083b9e, 0x0000, 0, 0, 0, 0x300 } } }, FACES, 7, [](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					setSprite(gSignKeys[index], bitmap, origin);
				});
				Bitmap bitmap;
				Vec2i origin;
				if (draw(RomSprite { { { ArtLoad::Type::NEMESIS, 0x0dd976, 0xd3c0 } }, paletteLine1, { { 0x083bfc, 0x069e, 0, 0, 0, 0x300 } } }, false, bitmap, &origin))
					setSprite(gSignKeys[7], bitmap, origin);
			}

			// The level's own scenery has 0x2000 and 0x4000, and the characters are over 0x9c00: whatever stands there is in between, so that no tree or
			// mushroom hides it
			const uint16 IN_FRONT = 0x9b00;

			void drawSign(int cameraX, int cameraY)
			{
				const int x = gAct.mGateX - cameraX;
				int up = 0;
				if (gArena != Arena::NONE)
				{
					// It comes down like the real one after a boss, turning on its way
					if (gArena != Arena::OPEN)
						return;
					up = std::max(260 - gArenaFrames * 3, 0);
				}
				const int y = gAct.mGateY - 0x1e - up - cameraY;
				if (x < -60 || x > VideoOut::instance().getScreenWidth() + 60 || y < -60 || y > 300)
					return;
				// Robotnik's face at first; then it turns around like the real one, slower and slower, and it's the character's
				static const uint8 TURNING[12] = { 3, 4, 5, 6, 0, 4, 5, 6, 1, 4, 5, 6 };
				static const uint8 FACES[4] = { 0, 0, 1, 2 };
				const uint8 face = FACES[emu().readMemory8(0xffffff09) & 3];		// global.characters
				int picture = 3;
				if (up > 0)
					picture = TURNING[(gArenaFrames / 2) % 12];
				if (gGateFrames > 0)
					picture = (gGateFrames < 90) ? TURNING[(gGateFrames / 2) % 12] : (gGateFrames < 126) ? TURNING[(gGateFrames / 3) % 12] : face;
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				spriteManager.drawCustomSprite(gSignKeys[7], Vec2i(x, y + 24), 0, 0, IN_FRONT, Color::WHITE);
				spriteManager.drawCustomSprite(gSignKeys[picture], Vec2i(x, y), 0, 0, IN_FRONT + 1, Color::WHITE);
			}

			// ----- Robotnik's signs in front of a pit. He'd never lie... -----

			const char* const SIGN_TEXTS[] = { "JUMP IN!", "FREE RINGS", "SHORTCUT", "TRUST ME", "BOTTOMLESS!", "SECRET LAB", "NO SPIKES!", "V.I.P. ONLY" };
			const char* const SIGN_LAUGHS[] = { "HO HO HO!", "GOTCHA!", "TOLD YOU!" };			// The last one if it was true
			const int NUM_SIGN_TEXTS = (int)(sizeof(SIGN_TEXTS) / sizeof(SIGN_TEXTS[0]));
			std::vector<bool> gHasFallen;		// One for each pit

			uint64 getBoard(int number)
			{
				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_madeact_board_%d", number));
				if (SpriteCollection::instance().hasSprite(key))
					return key;
				const char* text = (number < NUM_SIGN_TEXTS) ? SIGN_TEXTS[number] : SIGN_LAUGHS[number - NUM_SIGN_TEXTS];
				const bool hasArrow = (number < NUM_SIGN_TEXTS);
				const int width = (global::mSmallfont.getWidth(text) + 17) | 1;
				const int height = hasArrow ? 42 : 34;
				const int boardHeight = hasArrow ? 26 : 18;
				const uint32 dark = 0xff101828, red = 0xff2030c8, yellow = 0xff28c8f8, plate = 0xff584838, light = 0xffa89078, post = 0xff787078;
				Bitmap bitmap;
				bitmap.create(width, height, 0);
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const int edge = std::min(std::min(x, width - 1 - x), std::min(y, boardHeight - 1 - y));
						uint32 color = 0;
						if (y < boardHeight)
							color = (edge == 0) ? dark : (edge <= 2) ? ((((x + y) / 4) % 2 != 0) ? red : yellow) : (edge == 3) ? dark : (y == 4) ? light : plate;
						else if (std::abs(x - width / 4) <= 2 || std::abs(x - width * 3 / 4) <= 2)
							color = (std::abs(x - width / 4) == 2 || std::abs(x - width * 3 / 4) == 2) ? dark : post;
						if (color != 0)
							bitmap.setPixel(x, y, color);
					}
				}
				Bitmap letters;
				Vec2i position;
				global::mSmallfont.printBitmap(letters, position, Recti(0, 0, width, 12), text, 1);
				for (int y = 0; y < letters.getHeight(); ++y)
				{
					for (int x = 0; x < letters.getWidth(); ++x)
					{
						const uint32 color = letters.getPixel(x, y);
						const int toX = (width - letters.getWidth()) / 2 + x, toY = 5 + y;
						if ((color >> 24) >= 0x80 && toX > 3 && toX < width - 4 && toY < boardHeight - 3)
							bitmap.setPixel(toX, toY, color | 0xff000000);
					}
				}
				for (int k = 0; k < 5 && hasArrow; ++k)
				{
					for (int x = -(4 - k); x <= 4 - k; ++x)
						bitmap.setPixel(width / 2 + x, 17 + k, yellow);
				}
				setSprite(key, bitmap, Vec2i(width / 2, height));
				return key;
			}

			void drawBoards(int cameraX, int cameraY)
			{
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				const int characterX = emu().readMemory16(0xffffb010);
				const int characterY = emu().readMemory16(0xffffb014);
				gHasFallen.resize(gAct.mPits.size(), false);
				for (size_t k = 0; k < gAct.mPits.size(); ++k)
				{
					const madeact::Pit& pit = gAct.mPits[k];
					if (pit.mIsBottomless)
						continue;
					if (characterX > pit.mFromX && characterX < pit.mToX && characterY > pit.mSurface + 100 && characterY < pit.mSurface + 500 && !gHasFallen[k])
						gHasFallen[k] = true;
					const int x = pit.mSignX - cameraX;
					const int y = pit.mSignY - cameraY;
					if (x < -80 || x > VideoOut::instance().getScreenWidth() + 80 || y < -10 || y > 330)
						continue;
					const int number = !gHasFallen[k] ? (int)((gAct.mSeed / 7 + k) % (uint32)NUM_SIGN_TEXTS) : (NUM_SIGN_TEXTS + (pit.mIsHonest ? 2 : (int)(gAct.mSeed % 2)));
					const int up = gHasFallen[k] ? 34 : 42;
					spriteManager.drawCustomSprite(gSignKeys[3], Vec2i(x, y - up - 13 - (gHasFallen[k] ? ((gFrames / 4) % 2) * 2 : 0)), 0, 0, IN_FRONT, Color::WHITE);
					spriteManager.drawCustomSprite(getBoard(number), Vec2i(x, y), 0, 0, IN_FRONT + 1, Color::WHITE);
				}
			}

			// ----- Whirlwinds: they carry the character up, with snow, sand, leaves or steam in them -----

			const int NUM_RINGS = 3;
			uint64 gWindKeys[NUM_RINGS * 2 + 2] = {};		// Each ring's back and front, then two things that fly around in it

			void prepareWind()
			{
				if (gWindKeys[0] != 0 && SpriteCollection::instance().hasSprite(gWindKeys[0]))
					return;
				for (int k = 0; k < NUM_RINGS * 2 + 2; ++k)
					gWindKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeact_wind_%d", k));
				const uint32 light = 0xffffffff, middle = 0xffe8dcd0, dark = 0xffc8b0a0;		// A bit blue
				for (int k = 0; k < NUM_RINGS * 2; ++k)
				{
					const int halfWidth = 14 + (k / 2) * 5;
					const bool isFront = (k % 2 != 0);
					Bitmap bitmap;
					bitmap.create(halfWidth * 2 + 1, 13, 0);
					for (int x = -halfWidth; x <= halfWidth; ++x)
					{
						const float across = (float)x / (float)halfWidth;
						const int y = 6 + (isFront ? 1 : -1) * roundToInt(std::sqrt(1.0f - across * across) * 5.0f);
						// Open on one side, so it can be seen that it turns
						if (isFront ? (across > 0.72f) : (across < -0.3f))
							continue;
						const bool isThin = (std::abs(across) > 0.8f || !isFront);
						*bitmap.getPixelPointer(x + halfWidth, y) = isFront ? light : middle;
						if (!isThin)
						{
							*bitmap.getPixelPointer(x + halfWidth, y - 1) = (across < 0.2f) ? light : middle;
							*bitmap.getPixelPointer(x + halfWidth, y + 1) = dark;
						}
					}
					setSprite(gWindKeys[k], bitmap, Vec2i(halfWidth, 6));
				}
				static const char* const THINGS[2][5] = { { ".#...", "####.", ".####", "..##.", "....." }, { ".....", ".##..", ".##..", ".....", "....." } };
				for (int k = 0; k < 2; ++k)
				{
					Bitmap bitmap;
					bitmap.create(5, 5, 0);
					for (int i = 0; i < 25; ++i)
					{
						if (THINGS[k][i / 5][i % 5] == '#')
							*bitmap.getPixelPointer(i % 5, i / 5) = light;
					}
					setSprite(gWindKeys[NUM_RINGS * 2 + k], bitmap, Vec2i(2, 2));
				}
			}

			// The same way as Carnival Night's fans do it
			void updateWind()
			{
				EmulatorInterface& emulatorInterface = emu();
				if (gGateFrames > 0 || emulatorInterface.readMemory16(0xfffffe08) != 0)		// debug_mode.state
					return;
				for (const madeact::Whirlwind& whirlwind : gAct.mWhirlwinds)
				{
					for (uint32 character : { 0xffffb000u, 0xffffb04au })
					{
						const int x = emulatorInterface.readMemory16(character + 0x10);
						if (x == 0 || std::abs(x - whirlwind.mX) > 28 || emulatorInterface.readMemory8(character + 0x05) != 0x02 || emulatorInterface.readMemory8(character + 0x2e) != 0)
							continue;
						const int y = emulatorInterface.readMemory16(character + 0x14);
						const int highest = whirlwind.mTop - 52 + roundToInt(std::sin((float)gFrames * 0.08f) * 5.0f);
						if (y > whirlwind.mBottom + 4 || y < highest - 30)
							continue;
						// Slower to begin with and at the end
						const int speed = std::max(-2, std::min(std::min((y - highest) / 7, 7), 3 + (whirlwind.mBottom - y) / 12));
						emulatorInterface.writeMemory16(character + 0x14, (uint16)(y - speed));
						emulatorInterface.writeMemory16(character + 0x1a, 0);		// velocity.y
						emulatorInterface.writeMemory8(character + 0x2a, (uint8)((emulatorInterface.readMemory8(character + 0x2a) | 0x02) & ~0x18));
						emulatorInterface.writeMemory8(character + 0x2f, 0);
						emulatorInterface.writeMemory8(character + 0x40, 0);		// Not a jump
						emulatorInterface.writeMemory8(character + 0x3d, 0);		// And no spindash
						emulatorInterface.writeMemory16(character + 0x1c, 1);
						if (emulatorInterface.readMemory8(character + 0x27) == 0 || emulatorInterface.readMemory8(character + 0x20) == 0x02)
						{
							emulatorInterface.writeMemory8(character + 0x20, 0);
							emulatorInterface.writeMemory8(character + 0x27, 1);
							emulatorInterface.writeMemory8(character + 0x30, 0x7f);
							emulatorInterface.writeMemory8(character + 0x31, 8);
						}
						if (character == 0xffffb000 && (gFrames & 0x1f) == 0)
							AudioOut::instance().playAudioDirect(0x72, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
					}
				}
			}

			// Flying Battery's spinning drums take a good spin dash to get up in there. Here there may be no other way, and not everybody has got one: so whoever keeps on
			// pressing a direction isn't slower than walking in there
			void updateDrums()
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 angle = emulatorInterface.readMemory8(0xffffb026);
				if ((emulatorInterface.readMemory8(0xffffb02e) & 0x42) != 0x42 || (emulatorInterface.readMemory8(0xffffb02a) & 0x08) == 0 || emulatorInterface.readMemory8(0xffffb005) != 0x02)
					return;
				if ((angle != 0xc0 && angle != 0x40) || (emulatorInterface.readMemory8(0xfffff604) & 0x0d) == 0)
					return;
				const int direction = (angle == 0xc0) ? 1 : -1;
				const int speed = (int)(int16)emulatorInterface.readMemory16(0xffffb01c) * direction;		// Upwards
				if (speed < 0x300)
					emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)(std::min(speed + 0x60, 0x300) * direction));
			}

			// Marble Garden's rising blocks: they stop next to the island, and go back down once nobody needs them up there
			void updateLifts()
			{
				if (gAct.mLifts.empty())
					return;
				EmulatorInterface& emulatorInterface = emu();
				const uint32 SIZE = 0x4a;
				for (uint32 object = 0xffffb000 + SIZE * 3; object < 0xffffcfcb - SIZE; object += SIZE)
				{
					if (emulatorInterface.readMemory8(object + 0x2c) != 0x0e || emulatorInterface.readMemory32(object + 0x0c) != 0x025654)
						continue;
					const int x = emulatorInterface.readMemory16(object + 0x30);
					const int bottom = emulatorInterface.readMemory16(object + 0x34);
					for (const madeact::Lift& lift : gAct.mLifts)
					{
						if (lift.mX != x || lift.mBottom != bottom)
							continue;
						const int y = emulatorInterface.readMemory16(object + 0x14);
						const bool isUsed = (emulatorInterface.readMemory8(object + 0x2a) & 0x18) != 0;
						if (isUsed)
						{
							if (y <= lift.mTop)
							{
								emulatorInterface.writeMemory16(object + 0x14, (uint16)lift.mTop);
								emulatorInterface.writeMemory16(object + 0x1a, 0);
							}
							emulatorInterface.writeMemory8(object + 0x3d, 60);		// Not used by the game for these
						}
						else if (emulatorInterface.readMemory8(object + 0x3c) != 0 || y < bottom)
						{
							// It waits a second first
							const uint8 wait = emulatorInterface.readMemory8(object + 0x3d);
							emulatorInterface.writeMemory8(object + 0x3c, 0);
							emulatorInterface.writeMemory16(object + 0x1a, 0);
							if (wait > 0)
								emulatorInterface.writeMemory8(object + 0x3d, (uint8)(wait - 1));
							else
								emulatorInterface.writeMemory16(object + 0x14, (uint16)std::min(y + 3, bottom));
						}
					}
				}
			}

			void drawWhirl(int whirlX, int whirlTop, int whirlBottom, float strength, int cameraX, int cameraY);

			void drawWind(int cameraX, int cameraY)
			{
				for (const madeact::Whirlwind& whirlwind : gAct.mWhirlwinds)
					drawWhirl(whirlwind.mX, whirlwind.mTop, whirlwind.mBottom, 1.0f, cameraX, cameraY);
			}

			void drawWhirl(int whirlX, int whirlTop, int whirlBottom, float strength, int cameraX, int cameraY)
			{
				Color air = Color::WHITE, thing = Color::WHITE;
				switch (gAct.mZone)
				{
					case 7:   air = Color(0.85f, 1.0f, 0.8f);	thing = Color(1.0f, 0.62f, 0.2f);  break;		// Leaves
					case 8:   air = Color(1.0f, 0.88f, 0.55f);	thing = Color(1.0f, 0.75f, 0.3f);  break;
					case 9:   air = Color(0.85f, 0.95f, 1.0f);	thing = Color(0.5f, 0.9f, 1.0f);  break;
					case 2:   air = Color(0.95f, 1.0f, 0.9f);	thing = Color(0.5f, 0.85f, 0.3f);  break;
					default:  break;
				}
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				const int width = VideoOut::instance().getScreenWidth();
				{
					const int x = whirlX - cameraX;
					if (x < -40 || x > width + 40)
						return;
					const int height = whirlBottom - whirlTop + 24;
					const int DISTANCE = 22;
					for (int k = 0; k <= height / DISTANCE; ++k)
					{
						const int up = (k * DISTANCE + gFrames * 2) % (height + DISTANCE - height % DISTANCE);
						const int y = whirlBottom - 4 - up - cameraY;
						if (up > height || y < -10 || y > 234)
							continue;
						const float alpha = strength * 0.85f * saturate(std::min((float)(up + 10) / 24.0f, (float)(height - up) / 40.0f));
						const int size = (up < 40) ? 0 : (up < 90) ? 1 : 2;
						const int sway = roundToInt(std::sin((float)gFrames * 0.07f + (float)up * 0.03f) * 4.0f);
						const uint8 flip = (((gFrames / 5 + k) & 1) != 0) ? 0x01 : 0x00;
						spriteManager.drawCustomSprite(gWindKeys[size * 2], Vec2i(x + sway, y), 0, flip, IN_FRONT - 2, Color(air.r, air.g, air.b, alpha * 0.8f));
						spriteManager.drawCustomSprite(gWindKeys[size * 2 + 1], Vec2i(x + sway, y), 0, flip, 0xa800, Color(air.r, air.g, air.b, alpha));
						if (k % 2 == 0)
						{
							const float angle = (float)gFrames * 0.16f + (float)k * 1.9f;
							spriteManager.drawCustomSprite(gWindKeys[NUM_RINGS * 2 + (k / 2) % 2], Vec2i(x + sway + roundToInt(std::cos(angle) * (float)(16 + size * 5)), y + 8 + roundToInt(std::sin(angle) * 4.0f)),
														   0, flip, (std::sin(angle) > 0.0f) ? 0xa801 : IN_FRONT - 1, Color(thing.r, thing.g, thing.b, alpha));
						}
					}
				}
			}

			// The same as at the end of the game's acts
			void updateWinPose()
			{
				if (gGateFrames == 0 || gAct.mLoopWidth != 0)
					return;
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory8(0xfffff7ca, 0xff);			// player1.control_override
				emulatorInterface.writeMemory16(0xfffff602, 0);				// And nothing pressed
				const uint32 character = 0xffffb000;
				const uint8 flags = emulatorInterface.readMemory8(character + 0x2a);
				if (gIsPosing || gGateFrames < 60 || emulatorInterface.readMemory8(character + 0x05) != 0x02 || (flags & 0x06) != 0)		// Not in the air, and not rolling
					return;
				gIsPosing = true;
				emulatorInterface.writeMemory32(character + 0x18, 0);		// velocity
				emulatorInterface.writeMemory16(character + 0x1c, 0);		// groundspeed
				emulatorInterface.writeMemory8(character + 0x20, 0x13);		// char.state.WIN_POSE
				emulatorInterface.writeMemory8(character + 0x2a, (uint8)(flags & ~0x20));
				emulatorInterface.writeMemory8(character + 0x2e, 0x81);
				emulatorInterface.writeMemory8(character + 0x3d, 0);
			}

			// The game only has 256 different pieces, and an act is made of more than that: the ones that are in the RAM are those around the camera. The
			// others with the same number are at least "PIECES_APART" columns away, so nobody ever sees one of them change
			void updatePieces(int column)
			{
				if (column != gPieceColumn)
				{
					madeact::getNearest(gAct.mPieceNumbers, gAct.mPieceColumns, column, gNearPieces);
					madeact::getNearest(gAct.mBlockNumbers, gAct.mBlockColumns, column, gNearBlocks);
					madeact::getNearest(gAct.mTileNumbers, gAct.mTileColumns, column, gNearTiles);
					gPieceColumn = column;
				}
				uint8* ram = emu().getRam();
				for (const int index : gNearPieces)
				{
					uint8* piece = ram + (size_t)gAct.mPieceNumbers[(size_t)index] * 128;
					const uint8* data = &gAct.mPieces[(size_t)index * 128];
					if (memcmp(piece, data, 128) != 0)
						memcpy(piece, data, 128);
				}
				uint8* rom = emu().getRom();
				for (const int index : gNearBlocks)
				{
					const uint32 number = gAct.mBlockNumbers[(size_t)index];
					uint8* block = ram + 0x9000 + number * 8;
					const uint8* data = &gAct.mBlockData[(size_t)index * 8];
					if (memcmp(block, data, 8) != 0)
						memcpy(block, data, 8);
					if (gAct.mShapeTables[0] != 0 && !gOwnRom.empty())
					{
						rom[gAct.mShapeTables[0] + number * 2] = (uint8)(gAct.mBlockShapes[(size_t)index] >> 8);
						rom[gAct.mShapeTables[1] + number * 2] = (uint8)gAct.mBlockShapes[(size_t)index];
					}
				}
			}

			void updatePieces()
			{
				EmulatorInterface& emulatorInterface = emu();
				if ((gAct.mPieceNumbers.empty() && gAct.mBlockNumbers.empty()) || emulatorInterface.readMemory8(0xfffff600) != 0x0c || emulatorInterface.readMemory16(0xfffffe10) != ((gAct.mZone << 8) | gAct.mAct))
					return;
				const int column = (emulatorInterface.readMemory16(0xffffee78) + VideoOut::instance().getScreenWidth() / 2) / madeact::PIECE;
				if (column != gPieceColumn || (gFrames & 7) == 0)			// Now and then in any case: a loaded state or a rewound game has those of another time
					updatePieces(column);
			}

			void addPieces()
			{
				// The zone's own pieces have just been unpacked to the start of the RAM: the new ones take the place of some that aren't needed
				const int x = (emu().readMemory8(0xfffffe2a) != 0) ? emu().readMemory16(0xfffffe2e) : gAct.mStartX;
				updatePieces(x / madeact::PIECE);
			}
		}

		// The zone's own limits come from a table in the ROM, and the camera starts inside of them. Lava Reef 2 begins 2368 pixels in: without this, the camera would take a long ride back to the start
		void setLimits()
		{
			gLimitsAddress = 0x01bcc6 + (uint32)gAct.mZone * 16 + (uint32)gAct.mAct * 8;
			uint8* limits = emu().getRom() + gLimitsAddress;
			memcpy(gOwnLimits, limits, sizeof(gOwnLimits));
			const uint16 right = (uint16)(gAct.getWidth() - VideoOut::instance().getScreenWidth());
			const uint16 bottom = (uint16)(gAct.mBottom - 240);
			limits[0] = limits[1] = 0;
			limits[4] = limits[5] = 0;
			limits[2] = (uint8)(right >> 8);
			limits[3] = (uint8)right;
			limits[6] = (uint8)(bottom >> 8);
			limits[7] = (uint8)bottom;
		}

		// Own shapes and colors, see "N3DSSnowZone"
		void setPatches()
		{
			uint8* rom = emu().getRom();
			gOwnRom.clear();
			for (const madeact::RomPatch& patch : gAct.mRomPatches)
			{
				madeact::RomPatch own;
				own.mAddress = patch.mAddress;
				own.mData.assign(rom + patch.mAddress, rom + patch.mAddress + patch.mData.size());
				gOwnRom.push_back(own);
				memcpy(rom + patch.mAddress, &patch.mData[0], patch.mData.size());
			}
		}

		void restorePatches()
		{
			for (const madeact::RomPatch& patch : gOwnRom)
				memcpy(emu().getRom() + patch.mAddress, &patch.mData[0], patch.mData.size());
			gOwnRom.clear();
		}

		// These are indices into the act's lists: in the next act, the same ones are something else, or beyond the end. Then a pattern of the act before
		// could end up anywhere, even in place of the empty one (celi's yellow and blue squares after a taxi ride)
		void forgetNearest()
		{
			gNextBlocks.clear();
			gPieceColumn = -1;
			gNearPieces.clear();
			gNearBlocks.clear();
			gNearTiles.clear();
		}

		// The game loads the zone's own patterns in the course of some frames, and again after each special stage: whenever there's something else, the new ones take over
		void updateTiles()
		{
			if (gAct.mTileNumbers.empty())
				return;
			EmulatorInterface& emulatorInterface = emu();
			if ((emulatorInterface.readMemory8(0xfffff600) & 0x7f) != 0x0c || emulatorInterface.readMemory16(0xfffffe10) != ((gAct.mZone << 8) | gAct.mAct))
				return;
			if ((int8)emulatorInterface.readMemory8(0xfffff711) > 0)
			{
				// IceCap changes a lot of its colors on its own, depending on where the character is there
				const std::vector<uint8>& colors = gAct.mRomPatches.back().mData;
				for (uint32 k = 0; k + 1 < colors.size(); k += 2)
					emulatorInterface.writeMemory16(0xfffffc40 + k, (uint16)((colors[k] << 8) | colors[k + 1]));
			}
			const uint8* vram = emulatorInterface.getVRam();
			if (gAct.mSnow != madeact::Act::Snow::NONE)
			{
				// The empty one is wherever there's nothing at all, so the backdrop is behind it
				for (uint16 i = 0; i < 32; i += 2)
				{
					if (vram[i] != 0 || vram[i + 1] != 0)
						emulatorInterface.writeVRam16(i, 0);
				}
			}
			for (const int index : gNearTiles)
			{
				const size_t k = (size_t)index;
				const uint16 address = (uint16)(gAct.mTileNumbers[k] * 32);
				const uint16* words = &gTileWords[k * 16];
				if (memcmp(vram + address, words, 32) == 0)
					continue;
				for (uint16 i = 0; i < 16; ++i)
					emulatorInterface.writeVRam16((uint16)(address + i * 2), words[i]);
			}
		}

		void swapOwnRom()
		{
			for (madeact::RomPatch& patch : gOwnRom)
				std::swap_ranges(patch.mData.begin(), patch.mData.end(), emu().getRom() + patch.mAddress);
		}

		void restoreLimits()
		{
			if (gLimitsAddress != 0)
				memcpy(emu().getRom() + gLimitsAddress, gOwnLimits, sizeof(gOwnLimits));
			gLimitsAddress = 0;
		}

		void setUp()
		{
			restorePatches();
			setPatches();
			gTileWords.resize(gAct.mTiles.size() / 2);
			for (size_t k = 0; k < gTileWords.size(); ++k)
				gTileWords[k] = (uint16)((gAct.mTiles[k * 2] << 8) | gAct.mTiles[k * 2 + 1]);
			restoreLimits();
			setLimits();
			forgetNearest();
			std::vector<uint8> objects;
			for (const madeact::Object& object : gAct.mObjects)
			{
				add16(objects, object.mX);
				add16(objects, object.mY | (object.mFlipped ? 0x2000 : 0) | (object.mIsUpsideDown ? 0x4000 : 0));
				objects.push_back(object.mType);
				objects.push_back(object.mSubtype);
			}
			add16(objects, 0xffff);
			std::vector<uint8> rings;
			add16(rings, 0);
			add16(rings, 0);
			for (const madeact::Ring& ring : gAct.mRings)
			{
				add16(rings, ring.mX);
				add16(rings, ring.mY);
			}
			add16(rings, 0xffff);
			add16(rings, 0xffff);

			const std::string prefix = getInitials(gAct.mZone) + std::to_string((int)gAct.mAct + 1);
			RawDataCollection& rawDataCollection = RawDataCollection::instance();
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_layout"), gAct.mLayout, &addPieces);
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_objects"), objects);
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_rings"), rings);
			gFrames = 0;
			gArena = (gAct.mArenaTo > 0) ? Arena::WAITING : Arena::NONE;
			gArenaFrames = 0;
			gHasFallen.clear();
			gGateFrames = 0;
			gIsPosing = false;
			gGateX = gAct.mGateX;
			RMX_LOG_INFO("Act Machine: \"" << gAct.mName << "\" from " << gAct.mSeed << " for " << prefix << ", " << gAct.mColumns << " columns, " << gAct.mRooms.size() << " rooms, "
						 << gAct.mPieceNumbers.size() << " new pieces, " << gAct.mObjects.size() << " objects, " << gAct.mRings.size() << " rings, gate at " << gAct.mGateX);
		}

		void setUpAll()
		{
			setUp();
			prepareSign();
			prepareWind();
			swapOwnRom();			// Those from other zones have the colors from there, and one of them may be the zone that this one is made of
			madeguests::prepare(gAct);
			madevisitors::prepare(gAct);
			maderides::prepare(gAct);
			swapOwnRom();
			madebackdrop::prepare(gAct);
			mademusic::prepare(gAct);
			if (gAct.mMusic != 0)
				setMusic(gAct.mMusic);
			AudioOut::instance().setOwnSong(gAct.mOwnSong);
			titlecard::setName(gAct.mName, gAct.mZone);
		}

		void clearAct()
		{
			forgetNearest();
			RawDataCollection::instance().clearOverrides();
			restoreLimits();
			restorePatches();
			titlecard::clear();
			setMusic(-1);
			AudioOut::instance().setOwnSong(-1);
			setHue(0);
			madeguests::clear();
			madevisitors::clear();
			maderides::clear();
			madebackdrop::clear();
			mademusic::clear();
			gAct = madeact::Act();
		}

		bool install(int theme, uint32 seed, uint32 nameSeed, bool hasArena, int number, bool isDuel)
		{
			remove();
			madeact::Wishes wishes;
			wishes.mNameSeed = nameSeed;
			wishes.mHasArena = hasArena;
			wishes.mIsDuel = isDuel;
			gNumber = number;
			gAct = madeloading::build(theme, seed, wishes, coop::isRunning());
			if (!gAct.isValid())
			{
				RMX_LOG_INFO("Act Machine: couldn't build an act");
				return false;
			}
			setUpAll();
			return true;
		}

		bool installPrison(int prison, uint32 seed, int theme, int hue)
		{
			madeact::Act before;
			if (gAct.isValid() && gAct.mLoopWidth == 0)
				std::swap(before, gAct);
			clearAct();
			gBefore = std::move(before);
			for (uint32 k = 0; k < 8 && !gAct.isValid(); ++k)
				gAct = madeact::buildPrison((madeact::Prison)prison, (theme >= 0 && k < 4) ? theme : (int)((seed + k) % (uint32)madeact::getNumThemes()), seed + k, emu().getRom(), emu().getRomSize());
			if (!gAct.isValid())
				return false;
			gAct.mHue = hue;
			setUp();
			return true;
		}

		void leavePrison()
		{
			if (gAct.isValid() && gAct.mLoopWidth == 0)
				return;
			clearAct();
			if (!gBefore.isValid())
				return;
			std::swap(gAct, gBefore);
			gBefore = madeact::Act();
			setUpAll();
			setHue(gAct.mHue);
			madeguests::restart(gAct);
			madevisitors::restart(gAct);
			maderides::restart(gAct);
		}

		bool holdInPrison()
		{
			if (gAct.mLoopWidth == 0)
				return false;
			const int x = emu().readMemory16(0xffffb010);
			int move = 0;
			if (x < gAct.mLoopFrom)
				move = gAct.mLoopWidth;
			else if (x >= gAct.mLoopFrom + gAct.mLoopWidth)
				move = -gAct.mLoopWidth;
			if (move == 0)
				return false;
			if (gAct.mLoopWidth < 2048)
			{
				// Out of the cell? Back into it, from above
				emu().writeMemory16(0xffffb010, (uint16)(gAct.mLoopFrom + gAct.mLoopWidth / 2));
				emu().writeMemory16(0xffffb018, 0);
				return true;
			}
			for (uint32 character : { 0xffffb000u, 0xffffb04au })
				emu().writeMemory16(character + 0x10, (uint16)(emu().readMemory16(character + 0x10) + move));
			emu().writeMemory16(0xffffee80, (uint16)(emu().readMemory16(0xffffee80) + move));
			emu().writeMemory16(0xffffee78, (uint16)(emu().readMemory16(0xffffee78) + move));
			return true;
		}

		int getGround(int x)
		{
			return (x >= 0 && x < (int)gAct.mGround.size()) ? gAct.mGround[(size_t)x] : gAct.mStartY;
		}

		uint16 getBlock(int x, int y, uint8* outShapes)
		{
			outShapes[0] = outShapes[1] = 0;
			const int column = x >> 4;
			const size_t index = (size_t)(y >> 4) * (size_t)(gAct.mColumns * 8) + (size_t)column;
			if (x < 0 || y < 0 || column >= gAct.mColumns * 8 || index >= gAct.mBlocks.size())
				return 0;
			const uint16 block = gAct.mBlocks[index];
			const uint16 number = block & 0x03ff;
			for (int layer = 0; layer < 2; ++layer)
				outShapes[layer] = emu().readMemory8(emu().readMemory32(0xfffff7b4 + layer * 4) + number * 2);
			// Where there's more than one block with that number, the nearest one counts
			int best = 0x7fffffff;
			if (gAct.mShapeTables[0] == 0 || gAct.mBlockShapes.size() < gAct.mBlockNumbers.size())
				return block;
			if (gNextBlocks.size() != gAct.mBlockNumbers.size())
			{
				// Lists of those with the same number
				gFirstBlocks.assign(0x400, -1);
				gNextBlocks.assign(gAct.mBlockNumbers.size(), -1);
				for (size_t k = 0; k < gNextBlocks.size(); ++k)
				{
					gNextBlocks[k] = gFirstBlocks[gAct.mBlockNumbers[k] & 0x03ff];
					gFirstBlocks[gAct.mBlockNumbers[k] & 0x03ff] = (int16)k;
				}
			}
			for (int other = gFirstBlocks[number]; other >= 0; other = gNextBlocks[(size_t)other])
			{
				const size_t k = (size_t)other;
				int distance = 0;
				if (k < gAct.mBlockColumns.size() && gAct.mBlockColumns[k].second >= 0)
					distance = std::max(std::max(gAct.mBlockColumns[k].first - (column >> 3), (column >> 3) - gAct.mBlockColumns[k].second), 0);
				if (distance < best)
				{
					best = distance;
					outShapes[0] = (uint8)(gAct.mBlockShapes[k] >> 8);
					outShapes[1] = (uint8)gAct.mBlockShapes[k];
				}
			}
			return block;
		}

		bool isCalm(int x, int y)
		{
			const auto isNear = [x, y](const auto& other)  { return std::abs(other.mX - x) < 130 && std::abs(other.mY - y) < 200; };
			return std::none_of(gAct.mObjects.begin(), gAct.mObjects.end(), isNear) && std::none_of(gAct.mGuests.begin(), gAct.mGuests.end(), isNear) && std::none_of(gAct.mVisitors.begin(), gAct.mVisitors.end(), isNear);
		}

		void moveGate(int x)
		{
			gGateX = x;
			gAct.mGateY = (x >= 0 && x < (int)gAct.mGround.size()) ? gAct.mGround[(size_t)x] : gAct.mStartY;
		}

		void remove()
		{
			gBefore = madeact::Act();
			if (gAct.isValid())
				clearAct();
		}

		bool isInstalled()				{ return gAct.isValid(); }
		uint16 getZoneAct()				{ return (uint16)((gAct.mZone << 8) | gAct.mAct); }
		const std::string& getName()	{ return gAct.mName; }

		void setArrivalHeight(int height)  { gArrivalHeight = height; }

		void endArrivalHeight()
		{
			// Who loses a life starts on the ground
			if (!gAct.isValid() || emu().readMemory8(0xfffffe2a) != 1)
				return;
			emu().writeMemory16(0xfffffe30, (uint16)(gAct.mStartY - 20));
			emu().writeMemory16(0xfffffe3e, (uint16)(gAct.mStartY - 116));
		}

		// Ice Cap 2 goes indoors and back at certain places of its own act, which are just anywhere in ours: suddenly there was the cave's background with its
		// blue light, in the middle of the snow. So it's always outdoors here
		static size_t redirectIceCap(uint32* outAddresses)
		{
			if (!gAct.isValid() || getZoneAct() != 0x0501 || emu().readMemory16(0xfffffe10) != 0x0501)
				return 0;
			size_t count = 0;
			if (emu().readMemory16(0xffffeee8) != 0)
			{
				outAddresses[count++] = 0x053dfc;		// Switch to outdoors
				outAddresses[count++] = 0x23e1aa;		// Its normal colors, not the ones at the start of the zone's own act
				return count;
			}
			if (emu().readMemory16(0xfffffce2) == 0x0eec)
				outAddresses[count++] = 0x23e1aa;
			outAddresses[count++] = 0x23e0c2;			// UpdateBackgroundScrolling.ICZ2.Outdoors
			outAddresses[count++] = 0x053dca;
			return count;
		}

		void onLoading(uint16 zoneAndAct)
		{
			LemonScriptRuntime::setRedirect(0x053d60, &redirectIceCap);
			if (!gAct.isValid() || zoneAndAct != getZoneAct())
				return;
			gGateFrames = 0;
			gIsPosing = false;
			gHasArrived = false;
			gArena = (gAct.mArenaTo > 0) ? Arena::WAITING : Arena::NONE;
			gArenaFrames = 0;
			gArenaBottom = -1;
			setHue(gAct.mHue);
			madeguests::restart(gAct);
			madevisitors::restart(gAct);
			maderides::restart(gAct);
			robotnikland::restart();
			EmulatorInterface& emulatorInterface = emu();
			if (emulatorInterface.readMemory8(0xfffffe2a) != 0)		// checkpoint.number
				return;

			// From the start: as if there was a star post, as the act's own starting position is part of the ROM
			const int up = clamp(gArrivalHeight, 0, std::max(gAct.mStartY - 116 - 8, 0));
			gArrivalHeight = 0;
			const int halfWidth = VideoOut::instance().getScreenWidth() / 2;
			emulatorInterface.writeMemory8(0xfffffe2a, 1);
			emulatorInterface.writeMemory8(0xfffffe2b, 1);						// checkpoint.number.backup
			emulatorInterface.writeMemory16(0xfffffe2c, zoneAndAct);			// checkpoint.zone_act
			emulatorInterface.writeMemory16(0xffffff9a, (gNumber >= 0) ? (uint16)((zoneAndAct & 0xff00) | gNumber) : zoneAndAct);		// checkpoint.zone_act.apparent
			emulatorInterface.writeMemory16(0xfffffe2e, (uint16)gAct.mStartX);	// checkpoint.x, .y
			emulatorInterface.writeMemory16(0xfffffe30, (uint16)(gAct.mStartY - 20 - up));
			emulatorInterface.writeMemory16(0xfffffe32, 0);						// checkpoint.rings
			emulatorInterface.writeMemory32(0xfffffe34, 0);						// checkpoint.time
			emulatorInterface.writeMemory16(0xfffffe38, 0x0680);				// checkpoint.sprite_attr
			emulatorInterface.writeMemory16(0xfffffe3a, 0x0c0d);				// checkpoint.layer_flags
			emulatorInterface.writeMemory16(0xfffffe3c, (uint16)std::max(gAct.mStartX - halfWidth, 1));		// checkpoint.camera.x, .y
			emulatorInterface.writeMemory16(0xfffffe3e, (uint16)(gAct.mStartY - 116 - up));
			emulatorInterface.writeMemory16(0xfffffe40, 0x1000);				// checkpoint.water.height: nowhere
			emulatorInterface.writeMemory8(0xfffffe42, 0);
			emulatorInterface.writeMemory8(0xfffffe43, 0);						// checkpoint.lives_granted
			emulatorInterface.writeMemory16(0xfffffe44, (uint16)(gAct.mBottom - 240));		// checkpoint.move_area.bottom
			emulatorInterface.writeMemory8(0xfffffe46, 0);						// checkpoint.camera_routine
			emulatorInterface.writeMemory8(0xfffffe48, 0);						// global.stage_type
		}

		// Just as wide as the picture, in the middle of the even ground
		int getArenaFrom()		{ return gAct.mArenaFrom + std::max((gAct.mArenaTo - gAct.mArenaFrom - (int)VideoOut::instance().getScreenWidth()) / 2, 0); }
		int getArenaTo()		{ return getArenaFrom() + (int)VideoOut::instance().getScreenWidth(); }

		void update()
		{
			N3DS_HITCH_STEP("act machine");
			if (!gAct.isValid() || emu().readMemory16(0xfffff63a) != 0)		// Some mods open a menu of their own in the middle of a level
				return;
			++gFrames;
			if (gGateFrames > 0)
				++gGateFrames;
			if (!gHasArrived && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && emu().readMemory16(0xfffffe10) == getZoneAct())
			{
				// Back from a bonus stage, "global.in_extra_stage" stays on when there was a star post. Then losing a life looked like going to one
				gHasArrived = true;
				emu().writeMemory8(0xffffff97, 0);
			}
			updatePieces();
			updateWinPose();
			setHue(gAct.mHue);
			madewater::update(gAct);
			if (gAct.mLoopWidth == 0)
			{
				madeguests::update(gAct);
				madevisitors::update(gAct);
				maderides::update(gAct);
				robotnikland::update(gAct);
				mademusic::update(gAct);
				updateWind();
				updateLifts();
				if (gAct.mZone == 4)
					updateDrums();
			}
			EmulatorInterface& emulatorInterface = emu();
			uint16 right = (uint16)(gAct.getWidth() - VideoOut::instance().getScreenWidth());
			uint16 left = 0;
			if (gArena != Arena::NONE)
			{
				++gArenaFrames;
				const int cameraX = emulatorInterface.readMemory16(0xffffee78);
				if (gArena == Arena::WAITING && cameraX >= getArenaFrom() - 2 && emulatorInterface.readMemory8(0xffffb005) == 0x02)
				{
					gArena = Arena::LOCKED;
					gArenaFrames = 0;
					gArenaBottom = (int16)emulatorInterface.readMemory16(0xffffee7c);
					// Whoever loses starts again right here, with the clock as it is now. In a duel it's at the star post, with the rings between there and the arena
					const int x = gAct.mArenaFrom + (gAct.mIsDuel ? -150 : 24);
					const int y = getGround(x);
					emulatorInterface.writeMemory16(0xfffffe2e, (uint16)x);						// checkpoint.x, .y
					emulatorInterface.writeMemory16(0xfffffe30, (uint16)(y - 20));
					emulatorInterface.writeMemory32(0xfffffe34, emulatorInterface.readMemory32(0xfffffe22));	// checkpoint.time
					emulatorInterface.writeMemory16(0xfffffe3c, (uint16)std::max(x - (int)VideoOut::instance().getScreenWidth() / 2, 1));		// checkpoint.camera.x, .y
					emulatorInterface.writeMemory16(0xfffffe3e, (uint16)(y - 116));
				}
				// Afterwards, the picture goes on slowly to where the character is
				const int end = getArenaFrom();
				const int farthest = end + (int)VideoOut::instance().getScreenWidth() - 320;		// The game lets the character go as far as 296 pixels from here, no matter how wide the picture is
				if (gArena == Arena::LOCKED && cameraX != end)
					emulatorInterface.writeMemory16(0xffffee78, (uint16)(cameraX + clamp(end - cameraX, -3, 3)));
				right = (uint16)((gArena == Arena::OPEN) ? std::min<int>(farthest + gArenaFrames * 4, right) : farthest);
				left = (gArena == Arena::LOCKED) ? (uint16)std::min(end, cameraX) : 0;
			}
			emulatorInterface.writeMemory16(0xffffee0c, left);		// move_area.left, target and current
			emulatorInterface.writeMemory16(0xffffee14, left);
			emulatorInterface.writeMemory16(0xffffee0e, right);		// move_area.right
			emulatorInterface.writeMemory16(0xffffee16, right);
			emulatorInterface.writeMemory16(0xffffee10, 0);			// move_area.top: the rides between the acts hold the camera with it, and it has to be free again afterwards
			emulatorInterface.writeMemory16(0xffffee18, 0);
			uint16 bottom = (uint16)(gAct.mBottom - 240);
			if (gArenaBottom >= 0)
			{
				// Now and then, the camera stays behind for a while. The game draws two new rows of tiles in a frame at most, so it must not have to catch up at once
				gArenaBottom = std::max(gArenaBottom, (int)(int16)emulatorInterface.readMemory16(0xffffee84) - 16);
				if (gArena == Arena::LOCKED)
				{
					const int goal = std::min(getGround((gAct.mArenaFrom + gAct.mArenaTo) / 2) - 178, (int)bottom);
					gArenaBottom += clamp(goal - gArenaBottom, -1, 1);
				}
				else
				{
					gArenaBottom += 2;
				}
				if (gArenaBottom < (int)bottom)
				{
					bottom = (uint16)gArenaBottom;
					if ((int16)emulatorInterface.readMemory16(0xffffee7c) > gArenaBottom)		// It only looks at its limits when the character makes it move
						emulatorInterface.writeMemory16(0xffffee7c, bottom);
				}
				else
					gArenaBottom = -1;
			}
			emulatorInterface.writeMemory16(0xffffee12, bottom);	// move_area.bottom
			emulatorInterface.writeMemory16(0xffffee1a, bottom);
			if (gAct.mZone == 2)
			{
				// Marble Garden's own events, for the same reason as the next one: the floor that breaks away, the earthquakes (with these, the
				// ground disappeared and the background became solid), and the three places where Robotnik drills through the wall
				emulatorInterface.writeMemory16(0xffffeed6, 0x14);
				emulatorInterface.writeMemory16(0xffffeea2, 0xff00);
				emulatorInterface.writeMemory16(0xffffeed2, 0);
				emulatorInterface.writeMemory16(0xffffeee2, 0);
				for (uint32 address = 0xffffeee4; address <= 0xffffeee6; ++address)
					emulatorInterface.writeMemory8(address, 0xff);
			}
			if (gAct.mZone == 2)
				emulatorInterface.writeMemory8(0xffffee33, 4);		// Done with watching the camera: far into the act and at the height of its boss, it opened the boss' arena, and the ground fell down
			if (gAct.mZone == 5)
				emulatorInterface.writeMemory8(0xffffee33, (emulatorInterface.readMemory8(0xfffffe11) == 0) ? 4 : 2);		// IceCap watches it as well
			{
				// Whoever gets into solid ground (pushed or sucked in, with a spindash) is shoved through it by the game, 32 pixels per frame, until they
				// come out somewhere else in the act. Nothing else is that fast: back to where they were a moment ago
				static Vec2i places[2];
				static int numPlaces = 0;
				const bool isOwnMaster = (emulatorInterface.readMemory8(0xffffb02e) == 0 && emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xfffff711) != 0);
				const int speed = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb018));
				const Vec2i place(emulatorInterface.readMemory16(0xffffb010), (int16)emulatorInterface.readMemory16(0xffffb014));
				if (!isOwnMaster)
				{
					numPlaces = 0;
				}
				else if (speed >= 0x1c00)
				{
					if (numPlaces >= 2 && std::abs(places[0].x - place.x) < 400)
					{
						emulatorInterface.writeMemory16(0xffffb010, (uint16)places[0].x);
						emulatorInterface.writeMemory16(0xffffb014, (uint16)places[0].y);
						for (uint32 address = 0xffffb018; address <= 0xffffb01c; address += 2)
							emulatorInterface.writeMemory16(address, 0);
					}
				}
				else if (speed < 0x1200 && (emulatorInterface.readMemory8(0xfffffe05) & 0x07) == 0)
				{
					places[0] = places[1];
					places[1] = place;
					numPlaces = std::min(numPlaces + 1, 2);
				}
			}
			if (gAct.mZone == 8)
			{
				// Rising sand takes whoever is on the ground next to it, and spits them out at the top. Not somebody who rolls through it that fast,
				// it came as a surprise
				const bool isFast = (emulatorInterface.readMemory8(0xffffb02a) & 0x06) == 0x04 && std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb01c)) >= 0x500;
				for (uint32 address = 0xffffb094; address < 0xffffcfcc; address += 0x4a)
				{
					if (emulatorInterface.readMemory32(address) != 0x03ff80 || (emulatorInterface.readMemory8(address + 0x04) & 0x02) == 0)
						continue;
					const uint8 flags = emulatorInterface.readMemory8(address + 0x2a);
					emulatorInterface.writeMemory8(address + 0x2a, (isFast && (flags & 0x18) == 0) ? (flags & ~0x02) : (flags | 0x02));
				}
			}
			if (gAct.mZone == 7)
				emulatorInterface.writeMemory8(0xffffeed2, 0xff);	// Mushroom Hill's own events, like the boss: they're at places that are something else here
		}

		void swapPatches()		{ swapOwnRom(); }
		bool isAtGate(int x)	{ return gAct.isValid() && x >= gAct.mGateX && (gArena == Arena::NONE || gArena == Arena::OPEN); }
		int getWidth()			{ return gAct.mGateX - gAct.mStartX; }
		int getStartX()			{ return gAct.mStartX; }
		int getGuestKind(int index)	{ return (gAct.isValid() && index >= 0 && index < madeact::Act::NUM_GUEST_KINDS && gAct.mGuestKinds[index] != 0xff) ? gAct.mGuestKinds[index] : -1; }
		bool hasArena()			{ return gAct.isValid() && gArena != Arena::NONE; }
		bool isInArena()		{ return gAct.isValid() && gArena == Arena::LOCKED; }

		void openArena()
		{
			if (gArena == Arena::LOCKED)
			{
				gArena = Arena::OPEN;
				gArenaFrames = 0;
			}
		}

		void drawWhirlwind(int x, int top, int bottom, float alpha)
		{
			prepareWind();
			drawWhirl(x, top, bottom, alpha, emu().readMemory16(0xffffee80), (int16)emu().readMemory16(0xffffee84));
		}
		void onGate()			{ gGateFrames = 1; }

		void draw()
		{
			N3DS_HITCH_STEP("act machine pictures");
			if (!gAct.isValid())
				return;
			updateTiles();
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			if (gAct.mLoopWidth == 0)
			{
				madebackdrop::draw(gAct, cameraX, cameraY);
				madewater::beginDraw(gAct, cameraY);
				mademusic::draw(cameraX, cameraY);
				madeguests::draw(gAct, cameraX, cameraY);
				madevisitors::draw(gAct, cameraX, cameraY);
				maderides::draw(gAct, cameraX, cameraY);
				robotnikland::draw(gAct, cameraX, cameraY);
				madewater::endDraw(gAct, cameraX, cameraY);
				drawWind(cameraX, cameraY);
				titlecard::draw();
				drawSign(cameraX, cameraY);
				drawBoards(cameraX, cameraY);
			}
			const int x = gGateX - cameraX;
			const int y = gAct.mGateY - 40 - cameraY;
			if (x < -160 || x > VideoOut::instance().getScreenWidth() + 160 || y < -120 || y > 340 || (gArena != Arena::NONE && (gArena != Arena::OPEN || gArenaFrames < 90)))
				return;
			static uint64 keys[8] = {};
			if (keys[0] == 0)
			{
				for (int k = 0; k < 8; ++k)
					keys[k] = rmx::getMurmur2_64(String(0, "ring_0%d", k));
			}
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			// Rings circling around it, some behind it
			for (int k = 0; k < 12; ++k)
			{
				const float angle = (float)gFrames * 0.045f + (float)k * 0.5236f;
				const float spread = 34.0f + (float)std::min(gGateFrames, 60) * 1.5f;
				const float alpha = saturate((float)(120 - gGateFrames) / 40.0f);
				if (alpha > 0.0f)
					spriteManager.drawCustomSprite(keys[(gFrames / 4 + k) & 7], Vec2i(x + roundToInt(std::cos(angle) * spread), y + roundToInt(std::sin(angle * 2.0f) * 14.0f + (float)(k % 3 - 1) * 22.0f)),
												   0, 0, (std::sin(angle) > 0.0f) ? 0xa000 : 0x2000, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}
	}
}

#endif
