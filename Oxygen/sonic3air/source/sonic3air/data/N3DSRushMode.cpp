/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Ring Rush while it's being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSRushMode.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSEscapeZone.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSRushGate.h"
#include "sonic3air/Game.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSGoldVault.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSRingRush.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace rushmode
	{
		namespace
		{
			using namespace ringrush;
			using State = Rush::State;

			const uint8 SFX_RING = 0x33;
			const uint8 SFX_CLOCK = 0x5b;
			const uint8 SFX_POST = 0x63;
			const uint8 SFX_BIG_RING = 0xb3;
			const uint8 SFX_GATE = 0xaf;
			const uint8 SFX_TIME_UP = 0x86;
			const uint8 MUSIC[NUM_ROUNDS] = { 0x20, 0x23, 0x24 };	// The game's competition stages: Azure Lake, Chrome Gadget, Endless Mine
			const uint8 MUSIC_RESULTS = 0x29;

			// Which parts of the level can be reached, in blocks of 16 x 16: found by spreading out from the character, a bit each frame
			const int MAP_WIDTH = 0x600;
			const int MAP_HEIGHT = 0x100;
			const int SPREAD_PER_FRAME = 140;
			const int CELLS_X = MAP_WIDTH / 8;
			const int CELLS_Y = MAP_HEIGHT / 8;

			enum class Kind : uint8 { RING, BIG, FRENZY };
			struct Placed
			{
				int16 mX = 0, mY = 0;
				Kind mKind = Kind::RING;
				uint8 mIndex = 0;			// In its cell
				uint16 mCell = 0;
			};
			struct Loose
			{
				bool mActive = false;
				bool mHoming = false;
				float mX = 0.0f, mY = 0.0f;
				float mSpeedX = 0.0f, mSpeedY = 0.0f;
				int mAge = 0;
				int mWait = 0;				// Until it can be collected, or comes along by itself
				int mValue = 1;
			};
			struct Pop
			{
				int mX = 0, mY = 0;
				int mAge = 99;
				float mScale = 1.0f;
			};
			const int MAX_LOOSE = 56;
			const int MAX_POPS = 20;
			const int LOOSE_FRAMES = 260;

			// All the texts, painted once into a picture for the GPU
			enum Text { TEXT_TITLE = 0, TEXT_CRAZY_3, TEXT_GATE, TEXT_TIME_UP, TEXT_GOAL, TEXT_RAIN, TEXT_MAGNET, TEXT_DOUBLE, TEXT_SHOES, TEXT_EXTRA, TEXT_CRAZY_1, TEXT_CRAZY_2, TEXT_RINGS, TEXT_TIME_BONUS, TEXT_PERFECT, TEXT_JACKPOT, TEXT_ACT, NUM_TEXTS };		// The last one may be longer, it has a row for itself
			const int CRAZY_TEXTS[3] = { TEXT_CRAZY_1, TEXT_CRAZY_2, TEXT_CRAZY_3 };
			std::string gTexts[NUM_TEXTS];
			const int TEXT_HEIGHT = 24;
			const int TEXT_COLUMN = 196;
			const int DIGIT_WIDTH = 16;
			const int DIGITS_Y = 9 * TEXT_HEIGHT;
			const int PAINTED_WIDTH = 2 * TEXT_COLUMN;
			const int PAINTED_HEIGHT = 10 * TEXT_HEIGHT + 8;
			const int TWINKLE_X = 400;			// Next to the texts
			const int TWINKLE_SIZE = 17;
			const int GLEAM_X = 400;
			const int GLEAM_Y = 32;
			const int ARROW_X = 400;
			const int ARROW_Y = 72;
			const int ARROW_SIZE = 27;			// Eight directions in two rows, from the right on clockwise
			const int GLEAM_SIZE = 32;			// Half as wide as its picture, each one below goes on where this one ends
			int gTextWidth[NUM_TEXTS] = {};
			bool gImageMade = false;

			bool gRunning = false;
			bool gStarting = false;			// The next act that starts belongs to the rush
			uint8 gCharacters = 0;
			Rush gRush;
			Plan gNextPlan;

			// A vault instead of an act
			goldvault::Vault gVault;
			bool gInVault = false;
			std::string gVaultNames[NUM_ROUNDS];
			enum : uint8 { VAULT_RING_WAITS = 0, VAULT_RING_PLACED, VAULT_RING_TAKEN };
			std::vector<uint8> gVaultRings;
			size_t gCrazyRooms = 0;			// Seen so far

			// Little lights on the gold
			struct Twinkle
			{
				int mX = 0, mY = 0;
				int mAge = 99;
			};
			const int MAX_TWINKLES = 7;
			const int TWINKLE_FRAMES = 26;
			Twinkle gTwinkles[MAX_TWINKLES];
			const int GLEAM_EVERY = 430;
			const int GLEAM_FRAMES = 42;

			// The act
			std::vector<uint8> gReached;	// A bit for each block
			std::vector<uint32> gOpen;		// Blocks to spread out from
			std::vector<uint32> gFar;		// The same, too far away for now
			std::vector<uint16> gTaken;		// For each cell: which of its rings are gone
			std::vector<uint8> gCells;		// CELL_...
			enum : uint8 { CELL_REACHED = 1, CELL_ACTIVE = 2 };
			int gFarX = 0, gFarY = 0;		// Where the camera was when "gFar" was looked at
			std::vector<Placed> gPlaced;
			std::vector<Vec2i> gNearRings;	// The act's own
			std::vector<Recti> gBlockers;	// Large objects around
			std::vector<Recti> gWalls;		// Only for Knuckles
			bool gOnlyOpenAir = false;		// Nothing in front of what looks like a wall
			std::vector<Vec2i> gStarPosts;	// All of the act's, from the ROM
			std::vector<Vec2i> gGates;		// The ones that end it
			int gGoalX = 0;
			Loose gLoose[MAX_LOOSE];
			Pop gPops[MAX_POPS];
			int gNextPop = 0;

			int gFrames = 0;				// Of the game, since the act (re)started
			int gActFrames = 0;				// Since it started for the first time
			bool gHasFrameNumber = false;
			uint16 gFrameNumber = 0;
			bool gNewTry = true;
			bool gDying = false;
			int gShownRings = 0;			// What the game was told
			uint8 gStarPost = 0;
			uint16 gBonusCounter = 0;
			uint32 gScore = 0;
			int gRingSound = 0;
			int gMessage = -1;				// One of the texts
			int gMessageFrames = 0;
			int gEndFrames = 0;				// After the gate, or the time is up
			int gLastX = 0;					// The character's
			Vec2i gGateAt;					// The middle of the one that was reached
			int gPrizeSlot = 0;
			bool gPerfect = false;
			bool gFading = false;
			bool gEmeraldsTaken = false;
			uint16 gEmeralds = 0;
			uint8 gTradedEmeralds = 0;
			int gLostRings = 0;

			// The results
			bool gResults = false;
			float gResultTime = 0.0f;
			uint32 gPaid = 0;
			bool gNewRecord = false;
			int gCountedRings = 0;
			bool gLeaving = false;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			void callGameScript(const char* functionName)
			{
				// Between frames, so the game's registers are put back afterwards
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction(functionName, false);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}

			void setGolden(int metal)
			{
				RenderParts::instance().getPaletteManager().setGolden(metal);
			}

			// Some acts go on at the top where they end at the bottom
			int getHeightMask()
			{
				return (emu().readMemory16(0xffffee18) == 0xff00) ? emu().readMemory16(0xffffeeaa) : 0;		// level.vertical_wrap, level.height.bitmask
			}

			inline int getDistanceY(int y, int from, int mask)
			{
				if (mask == 0)
					return y - from;
				const int distance = (y - from) & mask;
				return (distance > mask / 2) ? (distance - mask - 1) : distance;
			}

			// ----- Where the character can get to -----

			inline bool isReached(int blockX, int blockY)
			{
				if (blockX < 0 || blockY < 0 || blockX >= MAP_WIDTH || blockY >= MAP_HEIGHT)
					return false;
				const int index = blockX + blockY * MAP_WIDTH;
				return (gReached[index >> 3] & (1 << (index & 7))) != 0;
			}

			// Walls that only Knuckles breaks. What's behind them isn't for anyone else
			void findKnucklesWalls()
			{
				gWalls.clear();
				EmulatorInterface& emulatorInterface = emu();
				if (emulatorInterface.readMemory8(0xffffb038) == 2)
					return;
				const uint16 zoneAct = emulatorInterface.readMemory16(0xffffee4e);			// global.zone_act.apparent, the walls' look and size go by the zone
				const int zone = zoneAct >> 8;
				if (zone > 0x0b || gInVault)
					return;
				uint32 address = emulatorInterface.readMemory32(0x1e3d98 + ((uint32)zone * 2 + (zoneAct & 1)) * 4);		// The act's objects
				for (int k = 0; k < 1000 && emulatorInterface.readMemory16(address) != 0xffff; ++k, address += 6)
				{
					if (emulatorInterface.readMemory8(address + 4) != 0x0d)
						continue;
					const uint8 subtype = emulatorInterface.readMemory8(address + 5);
					const bool onlyKnuckles = (zone >= 0x06 && zone <= 0x08) || ((zone == 0x01 || zone == 0x03) && (subtype & 0x0f) == 2) || (zone == 0x02 && (subtype & 0x10) != 0);
					if (!onlyKnuckles)
						continue;
					const int sizeX = (zone == 0x02) ? 0x20 : ((zone == 0x01) ? 0x18 : 0x10);
					const int sizeY = (zone == 0x02) ? 0x28 : ((zone == 0x08 && (subtype & 0x0f) == 4) ? 0x30 : 0x20);
					gWalls.emplace_back((int)emulatorInterface.readMemory16(address) - sizeX, (int)(emulatorInterface.readMemory16(address + 2) & 0x0fff) - sizeY, sizeX * 2, sizeY * 2);
				}
				if (!gWalls.empty())
					RMX_LOG_INFO("Ring Rush: " << gWalls.size() << " walls here are only for Knuckles");
			}

			bool isKnucklesWall(int x, int y)
			{
				for (const Recti& wall : gWalls)
				{
					if (x + 15 >= wall.x && x < wall.x + wall.width && y + 15 >= wall.y && y < wall.y + wall.height)
						return true;
				}
				return false;
			}

			void reach(int blockX, int blockY)
			{
				if (blockX < 0 || blockY < 0 || blockX >= MAP_WIDTH || blockY >= MAP_HEIGHT || isReached(blockX, blockY) || robotnikraid::isBlockSolid(blockX << 4, blockY << 4) || isKnucklesWall(blockX << 4, blockY << 4))
					return;
				const int index = blockX + blockY * MAP_WIDTH;
				gReached[index >> 3] |= (uint8)(1 << (index & 7));
				gCells[(blockX >> 3) + (blockY >> 3) * CELLS_X] |= CELL_REACHED;
				gOpen.push_back((uint32)index);
			}

			void spreadOut(int characterX, int characterY, int cameraX, int cameraY, int screenWidth, int mask)
			{
				reach(characterX >> 4, characterY >> 4);
				if (!gFar.empty() && (std::abs(cameraX - gFarX) >= 48 || std::abs(cameraY - gFarY) >= 48))
				{
					gOpen.insert(gOpen.begin(), gFar.begin(), gFar.end());
					gFar.clear();
				}
				if (gFar.empty())
				{
					gFarX = cameraX;
					gFarY = cameraY;
				}
				// Not around the ends of the act and into the hollow ground from there
				const int areaLeft = emu().readMemory16(0xffffee14);		// camera.min.x, camera.max.x, camera.max.y
				const int areaRight = emu().readMemory16(0xffffee16) + screenWidth;
				const int areaBottom = (mask == 0) ? ((int)emu().readMemory16(0xffffee1a) + 240) : 0x10000;
				for (int k = 0; k < SPREAD_PER_FRAME && !gOpen.empty(); ++k)
				{
					const uint32 index = gOpen.back();
					gOpen.pop_back();
					const int blockX = (int)(index % MAP_WIDTH);
					const int blockY = (int)(index / MAP_WIDTH);
					const int x = (blockX << 4) - cameraX;
					const int y = getDistanceY(blockY << 4, cameraY, mask);
					const bool outside = ((blockX << 4) + 15 < areaLeft || (blockX << 4) > areaRight || (blockY << 4) > areaBottom);
					if (x < -300 || x > screenWidth + 300 || y < -240 || y > 240 + 240 || outside)
					{
						gFar.push_back(index);
						continue;
					}
					const int wrap = (mask == 0) ? (MAP_HEIGHT * 2 - 1) : (mask >> 4);
					reach(blockX - 1, blockY);
					reach(blockX + 1, blockY);
					reach(blockX, (blockY - 1) & ((mask == 0) ? -1 : wrap));
					reach(blockX, (blockY + 1) & ((mask == 0) ? -1 : wrap));
				}
			}

			// ----- The rings -----

			void findNearRings(int cameraX, int screenWidth)
			{
				// They're sorted by their position, and the game knows which ones are on the screen
				gNearRings.clear();
				EmulatorInterface& emulatorInterface = emu();
				const uint32 first = emulatorInterface.readMemory32(0xffffee42);		// rings.around.first
				if (first == 0 || (first & 1) != 0 || first == 0xffffffff)
					return;
				for (int direction = -1; direction <= 1; direction += 2)
				{
					uint32 address = (direction > 0) ? first : (first - 4);
					for (int k = 0; k < 160; ++k, address += (uint32)(direction * 4))
					{
						const int x = emulatorInterface.readMemory16(address);
						if (x == 0 || x == 0xffff || x < cameraX - 400 || x > cameraX + screenWidth + 400)
							break;
						gNearRings.push_back(Vec2i(x, emulatorInterface.readMemory16(address + 2)));
					}
				}
			}

			// Whether the level's front hides what's there. Hidden ways lead through what looks like a wall
			bool isPainted(int x, int y, bool onlyInFront)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((y >> 7) & 0x1f) * 4);
				const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (x >> 7));
				const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
				const uint16 block = emulatorInterface.readMemory16(chunkData + ((y >> 4) & 7) * 16 + ((x >> 4) & 7) * 2);
				if (block & 0x0400)
					x ^= 15;
				if (block & 0x0800)
					y ^= 15;
				const uint16 tile = emulatorInterface.readMemory16(0xffff9000 + (block & 0x03ff) * 8 + ((y >> 3) & 1) * 4 + ((x >> 3) & 1) * 2);
				if (onlyInFront && (tile & 0x8000) == 0)
					return false;
				const PatternManager::CacheItem& pattern = RenderParts::instance().getPatternManager().getPatternCache()[tile & 0x07ff];
				return (pattern.mFlipVariation[(tile >> 11) & 3].mPixels[(x & 7) + (y & 7) * 8] & 0x0f) != 0;
			}

			inline bool isCovered(int x, int y)		{ return isPainted(x, y, true); }

			// Some hills are hollow and open somewhere, and still look like a wall all over
			bool isInsideWall(int x, int y)
			{
				return isPainted(x, y, false) && isPainted(x - 9, y - 7, false) && isPainted(x + 9, y - 7, false) && isPainted(x - 9, y + 7, false) && isPainted(x + 9, y + 7, false);
			}

			// Breakable rocks and the like aren't part of the level itself: rings are only there once they're gone
			void findBlockers()
			{
				gBlockers.clear();
				EmulatorInterface& emulatorInterface = emu();
				for (uint32 address = 0xffffb0de + 0x4a; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emulatorInterface.readMemory32(address) == 0 || (emulatorInterface.readMemory8(address + 0x04) & 0x04) == 0)		// render_flags: in the level, not on the screen
						continue;
					const int sizeX = emulatorInterface.readMemory8(address + 0x07);		// box_size: half of it
					const int sizeY = emulatorInterface.readMemory8(address + 0x06);
					if (std::max(sizeX, sizeY) > 0x80)
						continue;
					if (std::min(sizeX, sizeY) < 0x10 || std::max(sizeX, sizeY) < 0x18)
					{
						// Spikes, springs and monitors are smaller. Badniks have about their size as well, but don't stay
						const uint8 touch = emulatorInterface.readMemory8(address + 0x28);		// collision_attribute
						if (std::min(sizeX, sizeY) < 0x0e || (touch != 0 && touch != 0x46))
							continue;
					}
					gBlockers.emplace_back((int)emulatorInterface.readMemory16(address + 0x10) - sizeX - 6, (int)emulatorInterface.readMemory16(address + 0x14) - sizeY - 6, sizeX * 2 + 12, sizeY * 2 + 12);
				}
			}

			inline bool isBlocked(const Placed& placed)
			{
				for (const Vec2i& gate : gGates)
				{
					if (std::abs(gate.x - placed.mX) < 60 && std::abs(gate.y - rushgate::CENTER_UP - placed.mY) < 60)
						return true;		// That's the giant ring's place
				}
				for (const Recti& blocker : gBlockers)
				{
					if (placed.mX >= blocker.x && placed.mX < blocker.x + blocker.width && placed.mY >= blocker.y && placed.mY < blocker.y + blocker.height)
						return true;
				}
				return false;
			}

			// In some zones the inside of a cave looks like a wall as well, e.g. in Lava Reef: the act's own rings tell
			void checkOwnRings()
			{
				gOnlyOpenAir = false;
				EmulatorInterface& emulatorInterface = emu();
				const uint32 first = emulatorInterface.readMemory32(0xffffee42);		// rings.around.first
				if (first == 0 || (first & 1) != 0 || first == 0xffffffff)
					return;
				int count = 0;
				int inWalls = 0;
				for (int direction = -1; direction <= 1; direction += 2)
				{
					uint32 address = (direction > 0) ? first : (first - 4);
					for (int k = 0; k < 600; ++k, address += (uint32)(direction * 4))
					{
						const int x = emulatorInterface.readMemory16(address);
						if (x == 0 || x == 0xffff)
							break;
						++count;
						inWalls += isInsideWall(x, emulatorInterface.readMemory16(address + 2)) ? 1 : 0;
					}
				}
				gOnlyOpenAir = (count >= 20 && inWalls * 7 < count);
				RMX_LOG_INFO("Ring Rush: " << inWalls << " of the act's " << count << " rings are in front of a wall" << (gOnlyOpenAir ? ", so only open air" : ""));
			}

			// Room for a whole ring
			bool isFree(int x, int y, int radius)
			{
				if (!isReached(x >> 4, y >> 4) || y < radius)
					return false;
				static const int8 AROUND[8][2] = { { 10, 0 }, { 7, 7 }, { 0, 10 }, { -7, 7 }, { -10, 0 }, { -7, -7 }, { 0, -10 }, { 7, -7 } };
				int covered = 0;
				for (int k = 0; k < 8; ++k)
				{
					const int dx = AROUND[k][0] * radius / 10;
					const int dy = AROUND[k][1] * radius / 10;
					if (robotnikraid::isSolidForAnyone(x + dx, y + dy))
						return false;
					covered += isCovered(x + dx / 2, y + dy / 2) ? 1 : 0;
				}
				return (covered < 4) && !(gOnlyOpenAir && isInsideWall(x, y));
			}

			// The ground in a cell, from a reached block above it; the one closest to "height", or the first one from the top
			int findGround(int x, int cellY, int height)
			{
				int best = -1;
				for (int blockY = cellY * 8; blockY < cellY * 8 + 8; ++blockY)
				{
					if (!isReached(x >> 4, blockY) || isReached(x >> 4, blockY + 1))
						continue;
					int y = blockY * 16 + 14;
					const int end = y + 18;
					while (y < end && !robotnikraid::isSolid(x, y))
						++y;
					if (y >= end)
						continue;
					if (height < 0)
						return y;
					if (std::abs(y - height) <= 56 && (best < 0 || std::abs(y - height) < std::abs(best - height)))
						best = y;
				}
				return best;
			}

			void placeCell(int cellX, int cellY)
			{
				const int cell = cellX + cellY * CELLS_X;
				gCells[cell] |= CELL_ACTIVE;
				const int middle = cellX * CELL_SIZE + CELL_SIZE / 2;
				int ground[NUM_COLUMNS];
				ground[2] = findGround(middle, cellY, -1);
				if (ground[2] < 0)
					ground[0] = findGround(middle + getColumnX(0), cellY, -1);		// A gap, maybe
				const int height = (ground[2] >= 0) ? ground[2] : ground[0];
				if (height < 0)
					return;
				for (int k = 0; k < NUM_COLUMNS; ++k)
				{
					if (k != 2)
						ground[k] = findGround(middle + getColumnX(k), cellY, height);
				}

				// It's decided once, so what has been taken stays gone
				Pattern pattern = (Pattern)(gCells[cell] >> 4);
				Spot spots[MAX_SPOTS];
				const auto getPlaceOf = [&](const Spot& spot, Vec2i& outPlace)
				{
					int base = (spot.mColumn < 0) ? ground[2] : ground[spot.mColumn];
					if (pattern == Pattern::JUMP)
						base = (ground[0] < 0 || ground[4] < 0) ? -1 : (ground[0] + (ground[4] - ground[0]) * (spot.mX + 54) / 108);
					outPlace = Vec2i(middle + spot.mX, base - spot.mUp);
					return base >= 0 && isFree(outPlace.x, outPlace.y, (pattern == Pattern::BIG_RING && spot.mColumn < 0) ? 15 : 9);
				};
				if ((gCells[cell] >> 4) == 0)
				{
					const Pattern wish = getPattern(gRush.getPlan().mSeed + (uint32)gRush.getRound() * 0x1000193u, cellX, cellY);
					pattern = (wish == Pattern::NOTHING) ? wish : getSuitable(wish, ground);
					if (getWithoutShape(pattern) != pattern)
					{
						// Only whole ones, half a circle doesn't look like anything
						const int count = getSpots(pattern, spots);
						Vec2i place;
						for (int k = 0; k < count; ++k)
						{
							if (!getPlaceOf(spots[k], place))
							{
								pattern = getWithoutShape(pattern);
								break;
							}
						}
					}
					gCells[cell] |= (uint8)((int)pattern << 4);
				}

				const int count = getSpots(pattern, spots);
				for (int k = 0; k < count; ++k)
				{
					Vec2i place;
					if ((gTaken[cell] & (1 << k)) != 0 || !getPlaceOf(spots[k], place))
						continue;
					bool taken = false;
					for (const Vec2i& other : gNearRings)
						taken = taken || (std::abs(other.x - place.x) < 14 && std::abs(other.y - place.y) < 14);
					if (taken)
						continue;
					gPlaced.emplace_back();
					Placed& placed = gPlaced.back();
					placed.mX = (int16)place.x;
					placed.mY = (int16)place.y;
					placed.mKind = (pattern == Pattern::FRENZY) ? Kind::FRENZY : (pattern == Pattern::BIG_RING && k == 0) ? Kind::BIG : Kind::RING;
					placed.mIndex = (uint8)k;
					placed.mCell = (uint16)cell;
				}
			}

			void updateCells(int cameraX, int cameraY, int screenWidth, int mask)
			{
				const auto isNear = [&](int cellX, int cellY, int border)
				{
					const int x = cellX * CELL_SIZE - cameraX;
					const int y = getDistanceY(cellY * CELL_SIZE, cameraY, mask);
					return x + CELL_SIZE > -border && x < screenWidth + border && y + CELL_SIZE > -border && y < 240 + border;
				};

				// The ones far behind
				for (size_t k = 0; k < gPlaced.size(); )
				{
					const int cell = gPlaced[k].mCell;
					if (isNear(cell % CELLS_X, cell / CELLS_X, 260))
					{
						++k;
						continue;
					}
					gCells[cell] &= (uint8)~CELL_ACTIVE;
					gPlaced[k] = gPlaced.back();
					gPlaced.pop_back();
				}

				// And new ones; before the character has been everywhere around, there may still be parts missing
				bool listed = false;
				const int rows = (mask == 0) ? CELLS_Y : std::min((mask + 1) / CELL_SIZE, CELLS_Y);
				for (int row = -1; row <= 3; ++row)
				{
					int cellY = (cameraY >> 7) + row;
					if (mask != 0)
						cellY = (cellY + rows * 4) % rows;
					if (cellY < 0 || cellY >= rows)
						continue;
					for (int cellX = std::max((cameraX - 160) >> 7, 0); cellX <= std::min((cameraX + screenWidth + 160) >> 7, CELLS_X - 1); ++cellX)
					{
						const uint8 state = gCells[cellX + cellY * CELLS_X];
						if ((state & (CELL_REACHED | CELL_ACTIVE)) != CELL_REACHED || !(gOpen.empty() || isNear(cellX, cellY, 30)) || gPlaced.size() > 260)
							continue;
						if (!listed)
							findNearRings(cameraX, screenWidth);
						listed = true;
						placeCell(cellX, cellY);
					}
				}
			}

			// The vault's rings, sorted from left to right
			void updateVaultRings(int cameraX, int screenWidth)
			{
				for (size_t k = 0; k < gPlaced.size(); )
				{
					if (gPlaced[k].mX > cameraX - 260 && gPlaced[k].mX < cameraX + screenWidth + 260)
					{
						++k;
						continue;
					}
					gVaultRings[gPlaced[k].mCell] = VAULT_RING_WAITS;
					gPlaced[k] = gPlaced.back();
					gPlaced.pop_back();
				}
				const std::vector<goldvault::Ring>& rings = gVault.mRings;
				size_t index = std::lower_bound(rings.begin(), rings.end(), cameraX - 180, [](const goldvault::Ring& ring, int x)  { return ring.mX < x; }) - rings.begin();
				for (; index < rings.size() && rings[index].mX < cameraX + screenWidth + 180; ++index)
				{
					if (gVaultRings[index] != VAULT_RING_WAITS)
						continue;
					gVaultRings[index] = VAULT_RING_PLACED;
					gPlaced.emplace_back();
					Placed& placed = gPlaced.back();
					placed.mX = (int16)rings[index].mX;
					placed.mY = (int16)rings[index].mY;
					placed.mKind = (rings[index].mKind == goldvault::RingKind::FRENZY) ? Kind::FRENZY : (rings[index].mKind == goldvault::RingKind::BIG) ? Kind::BIG : Kind::RING;
					placed.mCell = (uint16)index;
				}
			}

			void setTaken(const Placed& placed)
			{
				if (gInVault)
					gVaultRings[placed.mCell] = VAULT_RING_TAKEN;
				else
					gTaken[placed.mCell] |= (uint16)(1 << placed.mIndex);
			}

			inline bool isOpen(int x, int y)
			{
				return gInVault ? goldvault::isOpen(gVault, x, y) : isReached(x >> 4, y >> 4);
			}

			void updateTwinkles(int cameraX, int cameraY, int screenWidth)
			{
				for (Twinkle& twinkle : gTwinkles)
					++twinkle.mAge;
				if ((gFrames % 5) != 0)
					return;
				for (Twinkle& twinkle : gTwinkles)
				{
					if (twinkle.mAge < TWINKLE_FRAMES)
						continue;
					// Somewhere on the ground or a wall: the first solid block from the top, or a bit into it
					const int x = cameraX + (int)random((uint32)screenWidth);
					int y = cameraY + (int)random(100);
					for (int k = 0; k < 12 && !robotnikraid::isBlockSolid(x, y); ++k)
						y += 16;
					if (robotnikraid::isBlockSolid(x, y))
					{
						twinkle.mX = x;
						twinkle.mY = (y & ~15) + 4 + (int)random(40);
						twinkle.mAge = 0;
					}
					return;
				}
			}

			void pop(int x, int y, float scale = 1.0f)
			{
				Pop& next = gPops[gNextPop];
				gNextPop = (gNextPop + 1) % MAX_POPS;
				next.mX = x;
				next.mY = y;
				next.mAge = 0;
				next.mScale = scale;
			}

			void collect(int count, int x, int y, float scale = 1.0f)
			{
				gRush.addRings(count);
				pop(x, y, scale);
				if (count >= BIG_RING_RINGS)
				{
					playSound(SFX_BIG_RING);
				}
				else if (gRingSound <= 0)		// Not each of them: they come quickly
				{
					playSound(SFX_RING);
					gRingSound = 5;
				}
			}

			Loose* addLoose(float x, float y, float speedX, float speedY, int wait)
			{
				for (Loose& loose : gLoose)
				{
					if (loose.mActive)
						continue;
					loose = Loose();
					loose.mActive = true;
					loose.mX = x;
					loose.mY = y;
					loose.mSpeedX = speedX;
					loose.mSpeedY = speedY;
					loose.mWait = wait;
					return &loose;
				}
				return nullptr;
			}

			// They fly up, and then to the character
			void burst(int x, int y, int count)
			{
				for (int k = 0; k < count; ++k)
				{
					const float angle = ((float)k + 0.5f) / (float)count * 3.1416f;
					Loose* loose = addLoose((float)x, (float)y, std::cos(angle) * 3.0f, -1.5f - std::sin(angle) * 3.0f, 22 + k);
					if (nullptr == loose)
						gRush.addRings(1);		// It still counts
					else
						loose->mHoming = true;
				}
			}

			void showMessage(int text, int frames)
			{
				gMessage = text;
				gMessageFrames = frames;
			}

			void startFrenzy()
			{
				const Frenzy frenzy = gRush.startFrenzy(random(0x10000));
				showMessage(TEXT_RAIN + (int)frenzy - 1, 110);
				playSound(SFX_POST);
				if (frenzy == Frenzy::GOLD_SHOES)
					robotnikraid::giveSpeedShoes(true);
				RMX_LOG_INFO("Ring Rush: " << getName(frenzy));
			}

			void updateRings(int characterX, int characterY, int cameraX, int cameraY, int screenWidth, int mask)
			{
				const bool canCollect = emu().readMemory8(0xffffb034) < 90;		// char.invuln.countdown: as the game's own rings
				const bool magnet = (gRush.getFrenzy() == Frenzy::MAGNET);
				if (gRingSound > 0)
					--gRingSound;
				for (size_t k = 0; k < gPlaced.size() && canCollect; )
				{
					const Placed placed = gPlaced[k];
					const int x = placed.mX - characterX;
					const int y = getDistanceY(placed.mY, characterY, mask);
					const int size = (placed.mKind == Kind::RING) ? 0 : 8;
					const bool touched = std::abs(x) <= 14 + size && std::abs(y) <= 22 + size;
					const bool pulled = magnet && placed.mKind == Kind::RING && !touched && x * x + y * y < 110 * 110;
					if ((!touched && !pulled) || isBlocked(placed))
					{
						++k;
						continue;
					}
					if (pulled)
					{
						Loose* loose = addLoose((float)placed.mX, (float)placed.mY, 0.0f, 0.0f, 0);
						if (nullptr == loose)
						{
							++k;
							continue;
						}
						loose->mHoming = true;
					}
					setTaken(placed);
					gPlaced[k] = gPlaced.back();
					gPlaced.pop_back();
					if (!touched)
						continue;
					if (placed.mKind == Kind::FRENZY)
					{
						pop(placed.mX, placed.mY, 2.0f);
						startFrenzy();
						break;		// The list may be different now
					}
					collect((placed.mKind == Kind::BIG) ? BIG_RING_RINGS : 1, placed.mX, placed.mY, (placed.mKind == Kind::BIG) ? 2.0f : 1.0f);
				}

				for (Loose& loose : gLoose)
				{
					if (!loose.mActive)
						continue;
					++loose.mAge;
					if (loose.mWait > 0)
						--loose.mWait;
					const float x = (float)characterX - loose.mX;
					const float y = -(float)getDistanceY(roundToInt(loose.mY), characterY, mask);
					if (loose.mHoming && loose.mWait == 0)
					{
						const float distance = std::max(std::sqrt(x * x + y * y), 1.0f);
						const float speed = std::min(5.0f + (float)loose.mAge * 0.3f, 24.0f);
						loose.mSpeedX = x / distance * std::min(speed, distance);
						loose.mSpeedY = y / distance * std::min(speed, distance);
					}
					else
					{
						loose.mSpeedY = std::min(loose.mSpeedY + 0.12f, 4.0f);
						if (!loose.mHoming && loose.mSpeedY > 0.0f && robotnikraid::isSolid(roundToInt(loose.mX), roundToInt(loose.mY) + 8))
							loose.mSpeedY = (loose.mSpeedY > 1.2f) ? loose.mSpeedY * -0.6f : 0.0f;
					}
					loose.mX += loose.mSpeedX;
					loose.mY += loose.mSpeedY;
					if (loose.mWait == 0 && canCollect && std::abs(x) <= 16.0f && std::abs(y) <= 24.0f)
					{
						loose.mActive = false;
						collect(loose.mValue, roundToInt(loose.mX), roundToInt(loose.mY));
					}
					else if (loose.mAge > LOOSE_FRAMES || std::abs(x) > 700.0f || std::abs(y) > 500.0f)
					{
						loose.mActive = false;
					}
				}

				const bool storm = gInVault && gVault.mTwist == goldvault::Twist::STORM && gRush.getState() == State::PLAYING;
				if ((gRush.getFrenzy() == Frenzy::RAIN && (gFrames % 5) == 0) || (storm && (gFrames % 12) == 0))
				{
					// Mostly ahead of the character
					const int ahead = (int16)emu().readMemory16(0xffffb018) / 8;		// Where they'd be in about half a second
					const int x = clamp(characterX + ahead - 150 + (int)random(300), cameraX + 8, cameraX + screenWidth - 8);
					if (isOpen(x, cameraY + 20) || isOpen(x, characterY - 60))
						addLoose((float)x, (float)(isOpen(x, cameraY + 20) ? cameraY + 4 : characterY - 60), 0.0f, 1.0f, 6);
				}
				if (gRush.getFrenzy() == Frenzy::GOLD_SHOES && (gFrames % 7) == 0)
				{
					const int speedX = (int16)emu().readMemory16(0xffffb018);
					const int speedY = (int16)emu().readMemory16(0xffffb01a);
					if (std::abs(speedX) + std::abs(speedY) >= 0x500)
						collect(1, characterX - speedX / 64, characterY + 8);
				}
				for (Pop& one : gPops)
				{
					if (one.mAge < 99)
						++one.mAge;
				}
			}

			// ----- The act -----

			void findStarPosts()
			{
				// In the ROM's list of the act's objects
				gStarPosts.clear();
				gGates.clear();
				if (gInVault)
				{
					gStarPosts.push_back(Vec2i(gVault.mGateX, gVault.mGateY));
					return;
				}
				EmulatorInterface& emulatorInterface = emu();
				const Act& act = gRush.getCurrentAct();
				uint32 address = emulatorInterface.readMemory32(0x1e3d98 + (act.mZone * 2 + act.mAct) * 4);
				if (address < 0x1e0000 || address >= 0x200000)
					return;
				for (int k = 0; k < 1200; ++k, address += 6)
				{
					const uint16 x = emulatorInterface.readMemory16(address);
					if (x == 0xffff)
						break;
					if (emulatorInterface.readMemory8(address + 4) == 0x34)
						gStarPosts.push_back(Vec2i(x, emulatorInterface.readMemory16(address + 2) & 0x0fff));
				}
			}

			void chooseGates(int startX)
			{
				// Knuckles starts further into some acts: the goal moves along then
				gGoalX = gInVault ? gVault.mGateX : gRush.getCurrentAct().mGoalX;
				if (!gInVault && startX + 3000 > gGoalX)
				{
					int next = 0;
					for (const Vec2i& starPost : gStarPosts)
					{
						if (starPost.x >= startX + 3500 && (next == 0 || starPost.x < next))
							next = starPost.x;
					}
					if (next > gGoalX)
						gGoalX = next;
				}
				gGates.clear();
				for (const Vec2i& starPost : gStarPosts)
				{
					if (starPost.x >= gGoalX)
						gGates.push_back(starPost);
				}
				RMX_LOG_INFO("Ring Rush: from " << startX << " to the gate at " << gGoalX << ", " << gGates.size() << " of " << gStarPosts.size() << " star posts");
			}

			void buildVault(uint32 seed)
			{
				gVault = goldvault::build(seed);
				gVaultRings.assign(gVault.mRings.size(), VAULT_RING_WAITS);
				const int columns = (int)gVault.mColumns.size();
				std::vector<uint8> pieces((size_t)(columns * goldvault::NUM_ROWS));
				for (int row = 0; row < goldvault::NUM_ROWS; ++row)
				{
					for (int k = 0; k < columns; ++k)
					{
						const goldvault::Column& column = gVault.mColumns[(size_t)k];
						pieces[(size_t)(row * columns + k)] = (row == column.mFloorRow) ? column.mFloor : (row > column.mFloorRow || row < column.mCeilingRow) ? goldvault::PIECE_FILLED :
															  (row == column.mCeilingRow) ? column.mCeiling : (row == column.mMiddleRow) ? goldvault::PIECE_BALCONY : goldvault::PIECE_AIR;
					}
				}
				std::vector<uint8> objects;
				for (const goldvault::Object& object : gVault.mObjects)
				{
					const uint8 entry[6] = { (uint8)(object.mX >> 8), (uint8)object.mX, (uint8)(object.mY >> 8), (uint8)object.mY, object.mType, object.mSubtype };
					objects.insert(objects.end(), entry, entry + 6);
				}
				escapezone::installPieces(pieces, columns, objects, std::vector<uint8>());		// The rings are all from here
				RMX_LOG_INFO("Ring Rush: built the vault \"" << gVault.mName << "\" from " << seed << ", " << columns << " pieces, " << gVault.mRooms.size() << " rooms (" << gVault.mCrazyX.size() << " crazy), " << gVault.mRings.size() << " rings, metal " << gVault.mMetal << ", twist " << (int)gVault.mTwist);
			}

			void prepareTexts()
			{
				static const char* const FIXED[NUM_TEXTS] = { "RING RUSH", "", "FIND THE GOAL", "TIME UP", "GOAL", "RING RAIN", "RING MAGNET", "DOUBLE RINGS", "GOLDEN SHOES", "EXTRA TIME", "", "", "RINGS", "TIME BONUS", "PERFECT JUMP", "JACKPOT", "" };
				for (int k = 0; k < NUM_TEXTS; ++k)
					gTexts[k] = FIXED[k];
				gTexts[TEXT_ACT] = "ACT " + std::to_string(gRush.getRound() + 1) + " OF 3";
				if (gInVault)
				{
					gTexts[TEXT_TITLE] = "GOLDEN VAULT";
					gTexts[TEXT_ACT] = gVault.mName;
					if (gVault.mTwist != goldvault::Twist::NONE)
						gTexts[TEXT_GATE] = goldvault::getName(gVault.mTwist);
					int count = 0;
					for (const goldvault::Room room : gVault.mRooms)
					{
						if ((int)room >= goldvault::NUM_USUAL_ROOMS && count < 3)
							gTexts[CRAZY_TEXTS[count++]] = goldvault::getName(room);
					}
				}
				gImageMade = false;
			}

			void beginRound()
			{
				const int round = (gRush.getState() == State::GOAL) ? (gRush.getRound() + 1) : 0;
				gInVault = gRush.isVault(round);
				if (gInVault)
				{
					buildVault(gRush.getPlan().mSeed + (uint32)round * 0x1000193u);
					gVaultNames[round] = gVault.mName;
				}
				else
				{
					escapezone::remove();
				}
				gCrazyRooms = 0;
				gRush.beginAct(gInVault ? goldvault::getSeconds(gVault) : 0);
				prepareTexts();
				const Act& act = gRush.getCurrentAct();
				RMX_LOG_INFO("Ring Rush: act " << (gRush.getRound() + 1) << " is zone " << (int)act.mZone << " act " << (act.mAct + 1) << ", " << gRush.getRings() << " rings so far");
				gReached.assign(MAP_WIDTH * MAP_HEIGHT / 8, 0);
				gOpen.clear();
				gFar.clear();
				gTaken.assign(CELLS_X * CELLS_Y, 0);
				gCells.assign(CELLS_X * CELLS_Y, 0);
				gPlaced.clear();
				gPlaced.reserve(280);
				gNearRings.clear();
				gBlockers.clear();
				gWalls.clear();
				for (Loose& loose : gLoose)
					loose.mActive = false;
				for (Pop& one : gPops)
					one.mAge = 99;
				for (Twinkle& twinkle : gTwinkles)
					twinkle.mAge = 99;
				findStarPosts();
				gGoalX = 0;
				gFrames = 0;
				gActFrames = 0;
				gHasFrameNumber = false;
				gNewTry = true;
				gDying = false;
				gShownRings = 0;
				gStarPost = 0;
				gMessage = -1;
				gEndFrames = 0;
				gPerfect = false;
				rushgate::prepare(gRush.getRound());
				gFading = false;
				gResults = false;
				gLeaving = false;
				setGolden(gInVault ? (1 + gVault.mMetal) : 1);
			}

			void stop()
			{
				if (!gRunning)
					return;
				gRunning = false;
				gResults = false;
				gFading = false;
				gLeaving = false;
				if (gEmeraldsTaken)
				{
					// For the acts after this
					emu().writeMemory16(0xffffffb0, gEmeralds);
					emu().writeMemory8(0xffffffba, gTradedEmeralds);
				}
				gEmeraldsTaken = false;
				setGolden(0);
				if (gInVault)
					escapezone::remove();
				gInVault = false;
				rushgate::clear();
				gVault = goldvault::Vault();
				gpu::clearImageParts();
				gReached = std::vector<uint8>();
				gTaken = std::vector<uint16>();
				gCells = std::vector<uint8>();
				gOpen = std::vector<uint32>();
				gFar = std::vector<uint32>();
				gPlaced.clear();
				gGates.clear();
				RMX_LOG_INFO("Ring Rush: over");
			}

			void beginTry()
			{
				gNewTry = false;
				gDying = false;
				gFrames = 0;
				EmulatorInterface& emulatorInterface = emu();
				gStarPost = std::max(gStarPost, (uint8)(emulatorInterface.readMemory8(0xfffffe2a) & 0x7f));		// Also after "Restart" in the pause menu: each one counts once
				gBonusCounter = emulatorInterface.readMemory16(0xfffff7d0);
				gScore = emulatorInterface.readMemory32(0xfffffe26);
				for (Loose& loose : gLoose)
					loose.mActive = false;
				if (!gEmeraldsTaken)
				{
					gEmeraldsTaken = true;
					gEmeralds = emulatorInterface.readMemory16(0xffffffb0);			// global.chaos_emeralds, global.super_emeralds
					gTradedEmeralds = emulatorInterface.readMemory8(0xffffffba);	// global.traded_emeralds
				}
				if (gGoalX == 0)
				{
					chooseGates(emulatorInterface.readMemory16(0xffffb010));
					if (!gInVault)
						checkOwnRings();
					findKnucklesWalls();
				}
				gShownRings = -1;
				gLastX = emulatorInterface.readMemory16(0xffffb010);
				emulatorInterface.writeMemory8(0xffffff91, MUSIC[gRush.getRound()]);		// level.default_music, so it also comes back after anything else
				if (!musiclock::isPlaying(MUSIC[gRush.getRound()]))
					callGameScript("chooseFittingMusic");
			}

			void end(int text)
			{
				gEndFrames = 1;
				showMessage(text, 200);
				RMX_LOG_INFO("Ring Rush: " << gTexts[text] << " with " << gRush.getRings() << " rings, " << gRush.getTimeBonus() << " of them for the time");
			}

			void onGate(int x, int y)
			{
				const int mask = getHeightMask();
				gRush.onGoal();
				playSound(SFX_GATE);
				// Usually there's one of them right here. If not (ran past it), it comes along
				Vec2i center(x, y);
				gPerfect = false;
				for (const Vec2i& gate : gGates)
				{
					const int up = getDistanceY(gate.y - rushgate::CENTER_UP, y, mask);
					if (std::abs(gate.x - x) > 60 || std::abs(up) > 130)
						continue;
					center = Vec2i(gate.x, y + up);
					gPerfect = (std::abs(up) <= 18 && (emu().readMemory8(0xffffb02a) & 0x02) != 0);		// Through the middle, in the air
				}
				gPrizeSlot = pickPrize(random(0x10000));
				gGateAt = center;
				rushgate::enter(center, gPrizeSlot);
				end(TEXT_GOAL);
			}

			void givePrize()
			{
				const int rings = gRush.onPrize(gPrizeSlot, gPerfect);
				const int x = emu().readMemory16(0xffffb010);
				const int y = emu().readMemory16(0xffffb014);
				for (int k = 0; k < std::min(rings, 40); ++k)
				{
					// Only to look at, they're counted already
					const float angle = (float)k * 2.4f;
					const float speed = 2.0f + (float)(k % 5) * 0.7f;
					addLoose((float)x, (float)y, std::cos(angle) * speed, std::sin(angle) * speed - 2.0f, 999);
				}
				RMX_LOG_INFO("Ring Rush: the wheel gives " << rings << " rings" << (gPerfect ? ", twice as many for a perfect jump" : ""));
			}

			void syncRings(uint8 baseState)
			{
				// What the game counted by itself since the last frame: the act's own rings, monitors, and getting hit
				EmulatorInterface& emulatorInterface = emu();
				const int rings = emulatorInterface.readMemory16(0xfffffe20);
				if (gShownRings >= 0)
				{
					if (rings > gShownRings)
						gRush.addRings(rings - gShownRings);
					else if (rings == 0 && gShownRings > 0 && baseState == 0x04)
						gRush.hit();
				}
				const int now = std::min(gRush.getRings(), 999);
				if (now != rings)
				{
					emulatorInterface.writeMemory16(0xfffffe20, (uint16)now);								// ring_counter
					emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x80);	// hud.dirty.rings
				}
				gShownRings = now;
				emulatorInterface.writeMemory8(0xfffffe1b, emulatorInterface.readMemory8(0xfffffe1b) | 0x07);		// extra_lives_granted: no jingle in between
				emulatorInterface.writeMemory16(0xffffffb0, 0);			// No super forms, they'd eat up the rings
				emulatorInterface.writeMemory8(0xffffffba, 0);
			}

			void showClock()
			{
				// The game's own clock, only backwards
				const int frames = gRush.getFrames();
				emu().writeMemory32(0xfffffe22, ((uint32)(frames / 3600) << 16) | ((uint32)(frames / 60 % 60) << 8) | (uint32)(frames % 60));
			}

			void updateBadniks(int characterX, int characterY)
			{
				// Each one adds 2 to the game's chain counter, together with its points
				const uint16 counter = emu().readMemory16(0xfffff7d0);
				const uint32 score = emu().readMemory32(0xfffffe26);
				if (counter > gBonusCounter && score > gScore)
					burst(characterX, characterY, BADNIK_RINGS);
				gBonusCounter = counter;
				gScore = score;
			}

			void openResults()
			{
				gResults = true;
				gResultTime = 0.0f;
				gCountedRings = 0;
				gNewRecord = (uint32)gRush.getRings() > ringbank::get().getRushBest();
				gPaid = ringbank::payRush((uint32)gRush.getRings());
				setGolden(0);
				musiclock::nextFrame();
				emu().writeMemory8(0xffffff91, MUSIC_RESULTS);
				emu().writeMemory8(0xffffb02c, 30);			// Not drowning meanwhile
				emu().writeMemory8(0xfffff7aa, 0);
				emu().writeMemory8(0xfffff7ca, 0);			// player1.control_override
				callGameScript("chooseFittingMusic");
				Application::instance().getSimulation().setSpeed(0.0f);
				RMX_LOG_INFO("Ring Rush: " << gRush.getRings() << " rings, " << gPaid << " into the Ring Bank");
			}

			void startAct()
			{
				gStarting = true;
				const Plan& plan = gRush.getPlan();
				const Act& act = getAct(plan.mActs[(gRush.getState() == State::GOAL) ? (gRush.getRound() + 1) : 0]);
				const uint8 characters = gCharacters;
				Game::instance().startIntoLevel(Game::Mode::ACT_SELECT, 0, (uint16)((act.mZone << 8) | act.mAct), characters);
				GameApp::instance().getGameView().setFadedIn();
			}

			// The game's star posts are easily jumped over
			bool isAtGate(int characterX, int characterY, int mask)
			{
				if (gInVault && characterX > gGoalX + 24)
					return true;
				for (const Vec2i& gate : gGates)
				{
					// Close to the middle, or past it since the last frame
					const bool passed = (std::abs(characterX - gLastX) < 40 && (characterX - gate.x) * (gLastX - gate.x) <= 0);
					if ((std::abs(characterX - gate.x) <= 8 || passed) && std::abs(getDistanceY(characterY, gate.y - 40, mask)) <= 90)
						return true;
				}
				return false;
			}

			void removeStarPosts(int cameraX, int screenWidth)
			{
				// Those of the gates, the giant ring takes their place
				for (const Vec2i& gate : gGates)
				{
					if (gate.x < cameraX - 300 || gate.x > cameraX + screenWidth + 300)
						continue;
					for (uint32 address = 0xffffb0de; address < 0xffffb0de + 0x5a * 0x4a; address += 0x4a)
					{
						if (emu().readMemory32(address) == 0 || emu().readMemory16(address + 0x10) != (uint16)gate.x || (emu().readMemory16(address + 0x14) & 0x0fff) != (uint16)gate.y)
							continue;
						RMX_LOG_INFO("Ring Rush: the star post at " << gate.x << ", " << gate.y << " makes room for the ring, " << rmx::hexString(emu().readMemory32(address), 8));
						for (uint32 k = 0; k < 0x4a; k += 2)
							emu().writeMemory16(address + k, 0);
					}
				}
			}

			void hideTitleCard()
			{
				// This isn't the Death Egg Zone
				for (uint32 address = 0xffffb0de; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emu().readMemory32(address + 0x0c) == 0x02ee10)		// mapping_offset
					{
						// Far off the screen; not in the direction it's coming from, the level waits until it has arrived
						const bool isRedBar = (emu().readMemory32(address) == 0x02d8e2);
						emu().writeMemory16(address + (isRedBar ? 0x10 : 0x14), 0xc000);
					}
				}
			}

			void updateVault(int characterX, uint8 baseState, int screenWidth)
			{
				EmulatorInterface& emulatorInterface = emu();
				const int right = gVault.getWidth() - screenWidth;
				emulatorInterface.writeMemory16(0xffffee0e, (uint16)right);		// move_area.right, target and current
				emulatorInterface.writeMemory16(0xffffee16, (uint16)right);
				const uint16 bottom = (uint16)(goldvault::NUM_ROWS * goldvault::PIECE - 240);
				emulatorInterface.writeMemory16(0xffffee12, bottom);			// And the bottom: vaults go deeper down than Death Egg 1
				emulatorInterface.writeMemory16(0xffffee1a, bottom);

				if (gCrazyRooms < gVault.mCrazyX.size() && gCrazyRooms < 3 && gActFrames > 170 && characterX > gVault.mCrazyX[gCrazyRooms] - 40 && gRush.getState() == State::PLAYING)
				{
					showMessage(CRAZY_TEXTS[gCrazyRooms], 110);
					playSound(SFX_POST);
					++gCrazyRooms;
				}
				if (gVault.mTwist == goldvault::Twist::RAINBOW && (gFrames % 6) == 0)
					setGolden(PaletteManager::METAL_RAINBOW + (gFrames / 6) % PaletteManager::NUM_RAINBOW_STEPS);
				if (gVault.mTwist == goldvault::Twist::MOON && baseState == 0x02 && emulatorInterface.readMemory8(0xffffb02e) == 0 && (emulatorInterface.readMemory8(0xffffb02a) & 0x42) == 0x02)
				{
					// Half the gravity, as in the Chaos Challenge
					const bool flying = emulatorInterface.readMemory8(0xffffb038) != 0 && emulatorInterface.readMemory8(0xffffb02f) != 0;
					if (!flying)
						emulatorInterface.writeMemory16(0xffffb01a, (uint16)((int16)emulatorInterface.readMemory16(0xffffb01a) - 0x1c));
				}
			}

			// ----- Pictures -----

			void drawRing(SpriteManager& spriteManager, int x, int y, int phase, const Color& color = Color::WHITE, float scale = 1.0f, uint16 queue = 0xa000)
			{
				static uint64 keys[8] = {};
				if (keys[0] == 0)
				{
					for (int k = 0; k < 8; ++k)
						keys[k] = rmx::getMurmur2_64(String(0, "ring_0%d", k));
				}
				spriteManager.drawCustomSprite(keys[phase & 7], Vec2i(x, y), 0, 0, queue, color, 0.0f, scale);
			}

			inline int getTextX(int text)  { return (text == TEXT_ACT) ? 0 : ((text % 2) * TEXT_COLUMN); }
			inline int getTextY(int text)  { return ((text == TEXT_ACT) ? 8 : (text / 2)) * TEXT_HEIGHT; }

			void paintTexts(Drawer& drawer)
			{
				for (int k = 0; k < NUM_TEXTS; ++k)
				{
					const Color color = (k == TEXT_TIME_UP) ? Color(1.0f, 0.35f, 0.25f) : (k == TEXT_ACT && !gInVault) ? Color(1.0f, 0.85f, 0.2f) : (k == TEXT_CRAZY_1 || k == TEXT_CRAZY_2 || k == TEXT_CRAZY_3) ? Color(1.0f, 0.6f, 0.9f) : (k >= TEXT_RAIN) ? Color(1.0f, 1.0f, 1.0f) : Color(1.0f, 0.85f, 0.2f);
					drawer.printText(global::mSonicFontC, Recti(getTextX(k) + 2, getTextY(k) + 3, 0, 18), gTexts[k], 1, color);
				}
				for (int k = 0; k < 10; ++k)
					drawer.printText(global::mSonicFontC, Recti(k * DIGIT_WIDTH + DIGIT_WIDTH / 2, DIGITS_Y + 3, 0, 18), std::to_string(k), 5, Color::WHITE);
				drawer.drawRect(Recti(0, DIGITS_Y + TEXT_HEIGHT, 8, 8), Color(1.0f, 0.82f, 0.13f));		// For the bar
				drawer.drawRect(Recti(8, DIGITS_Y + TEXT_HEIGHT, 8, 8), Color(0.1f, 0.04f, 0.16f));
			}

			void makeImage(Drawer& drawer)
			{
				// Painted on black and on white: the difference tells how see-through each pixel is (as in the Chaos Challenge)
				for (int k = 0; k < NUM_TEXTS; ++k)
					gTextWidth[k] = std::min(global::mSonicFontC.getWidth(gTexts[k]) + 4, (k == TEXT_ACT) ? (2 * TEXT_COLUMN) : TEXT_COLUMN);
				Bitmap painted[2];
				for (int k = 0; k < 2; ++k)
				{
					DrawerTexture texture;
					texture.setupAsRenderTarget(PAINTED_WIDTH, PAINTED_HEIGHT);
					const Recti rect(0, 0, PAINTED_WIDTH, PAINTED_HEIGHT);
					drawer.setRenderTarget(texture, rect);
					drawer.drawRect(rect, (k == 0) ? Color(0.0f, 0.0f, 0.0f) : Color(1.0f, 1.0f, 1.0f));
					paintTexts(drawer);
					drawer.setWindowRenderTarget(FTX::screenRect());
					drawer.performRendering();
					painted[k] = texture.accessBitmap();
				}
				if (painted[0].getWidth() != PAINTED_WIDTH || painted[0].getHeight() != PAINTED_HEIGHT || painted[1].getPixelCount() != painted[0].getPixelCount())
					return;
				std::vector<uint32> pixels((size_t)(gpu::IMAGE_WIDTH * gpu::IMAGE_HEIGHT), 0);
				for (int y = 0; y < PAINTED_HEIGHT; ++y)
				{
					for (int x = 0; x < PAINTED_WIDTH; ++x)
					{
						const uint32 onBlack = painted[0].getData()[x + y * PAINTED_WIDTH];
						const uint32 onWhite = painted[1].getData()[x + y * PAINTED_WIDTH];
						const int through = (int)((onWhite >> 8) & 0xff) - (int)((onBlack >> 8) & 0xff);
						pixels[(size_t)(x + y * gpu::IMAGE_WIDTH)] = (onBlack & 0xffffff) | ((uint32)(255 - clamp(through, 0, 255)) << 24);
					}
				}
				const auto setPixel = [&pixels](int x, int y, float alpha, float blue)
				{
					// Its color is multiplied with that already
					const uint32 level = (uint32)(saturate(alpha) * 255.0f);
					pixels[(size_t)(x + y * gpu::IMAGE_WIDTH)] = level | (level << 8) | ((uint32)((float)level * blue) << 16) | (level << 24);
				};
				for (int y = 0; y < TWINKLE_SIZE; ++y)
				{
					// A star with four points
					for (int x = 0; x < TWINKLE_SIZE; ++x)
					{
						const float dx = std::abs((float)(x - TWINKLE_SIZE / 2)) / (float)(TWINKLE_SIZE / 2);
						const float dy = std::abs((float)(y - TWINKLE_SIZE / 2)) / (float)(TWINKLE_SIZE / 2);
						setPixel(TWINKLE_X + x, y, (1.0f - std::sqrt(dx) - std::sqrt(dy)) * 3.0f + ((dx + dy < 0.3f) ? 1.0f : 0.0f), 0.85f);
					}
				}
				for (int y = 0; y < GLEAM_SIZE; ++y)
				{
					for (int x = 0; x < GLEAM_SIZE; ++x)
					{
						const float part = (float)x / (float)(GLEAM_SIZE - 1);
						setPixel(GLEAM_X + (GLEAM_SIZE - 1 - y) + x, GLEAM_Y + y, (part < 0.7f) ? (part / 0.7f) * 0.5f : 0.15f, 0.7f);
					}
				}
				for (int k = 0; k < 8; ++k)
				{
					// An arrow like on the game's signs: gold with a dark border
					const float angle = (float)k * 0.7854f;
					const float ax = std::cos(angle);
					const float ay = std::sin(angle);
					const auto getDistance = [&](float px, float py)
					{
						// Outside of it: above 0
						const float along = px * ax + py * ay;
						const float across = std::abs(py * ax - px * ay);
						const float head = std::max(-along - 0.5f, (along - 10.0f + across) * 0.7071f);
						const float shaft = std::max(std::max(-along - 9.0f, along), across - 3.5f);
						return std::min(head, shaft);
					};
					for (int y = 0; y < ARROW_SIZE; ++y)
					{
						for (int x = 0; x < ARROW_SIZE; ++x)
						{
							const float distance = getDistance((float)(x - ARROW_SIZE / 2), (float)(y - ARROW_SIZE / 2));
							const float alpha = saturate(2.5f - distance);
							const float gold = saturate(0.5f - distance);
							const uint32 a = (uint32)(alpha * 255.0f);
							const uint32 r = (uint32)(alpha * (40.0f + gold * 215.0f));
							const uint32 g = (uint32)(alpha * (16.0f + gold * (190.0f - 60.0f * (float)y / (float)ARROW_SIZE)));
							const uint32 b = (uint32)(alpha * (60.0f - gold * 20.0f));
							pixels[(size_t)(ARROW_X + (k % 4) * ARROW_SIZE + x + (ARROW_Y + (k / 4) * ARROW_SIZE + y) * gpu::IMAGE_WIDTH)] = r | (g << 8) | (b << 16) | (a << 24);
						}
					}
				}
				gpu::setImage((const uint32_t*)pixels.data(), gpu::IMAGE_WIDTH, gpu::IMAGE_HEIGHT);
			}

			void addPart(int sourceX, int sourceY, int width, int height, float centerX, float centerY, float scale, float alpha)
			{
				gpu::ImagePart part;
				part.mSourceX = (float)sourceX;
				part.mSourceY = (float)sourceY;
				part.mSourceWidth = (float)width;
				part.mSourceHeight = (float)height;
				part.mWidth = (float)width * scale;
				part.mHeight = (float)height * scale;
				part.mX = (float)roundToInt(centerX - part.mWidth * 0.5f);
				part.mY = (float)roundToInt(centerY - part.mHeight * 0.5f);
				part.mAlpha = alpha;
				gpu::addImagePart(part);
			}

			void showText(int text, float centerX, float centerY, float scale, float alpha = 1.0f)
			{
				addPart(getTextX(text), getTextY(text), gTextWidth[text], TEXT_HEIGHT, centerX, centerY, scale, alpha);
			}

			void showNumber(int number, float centerX, float centerY, float scale, float alpha)
			{
				const std::string digits = std::to_string(number);
				for (size_t k = 0; k < digits.length(); ++k)
					addPart((digits[k] - '0') * DIGIT_WIDTH, DIGITS_Y, DIGIT_WIDTH, TEXT_HEIGHT, centerX + ((float)k - (float)(digits.length() - 1) * 0.5f) * (float)(DIGIT_WIDTH - 2) * scale, centerY, scale, alpha);
			}

			void showArrow(int direction, float x, float y, float scale, float alpha)
			{
				addPart(ARROW_X + (direction & 3) * ARROW_SIZE, ARROW_Y + ((direction >> 2) & 1) * ARROW_SIZE, ARROW_SIZE, ARROW_SIZE, x, y, scale, alpha);
			}

			// Where the gate is: an arrow at the edge of the screen, or right above it
			void showWay(int width, int top, int cameraX, int cameraY, int mask)
			{
				if (gRush.getState() != State::PLAYING || gActFrames < 30 || gGates.empty())
					return;
				const int characterX = emu().readMemory16(0xffffb010);
				const int characterY = emu().readMemory16(0xffffb014);
				const Vec2i* nearest = nullptr;
				float best = 0.0f;
				for (const Vec2i& gate : gGates)
				{
					const float dx = (float)(gate.x - characterX);
					const float dy = (float)getDistanceY(gate.y, characterY, mask);
					const float distance = std::sqrt(dx * dx + dy * dy);
					if (nullptr == nearest || distance < best)
					{
						nearest = &gate;
						best = distance;
					}
				}
				const float bob = std::sin((float)gFrames * 0.16f) * 4.0f;
				const float x = (float)(nearest->x - cameraX);
				const float y = (float)(top + getDistanceY(nearest->y, cameraY, mask));
				if (x > 10.0f && x < (float)width - 10.0f && y > (float)top + 20.0f && y < (float)(top + 250))
				{
					// A pillar of light, seen from far away
					gpu::ImagePart light;
					light.mSourceX = 2.0f;
					light.mSourceY = (float)(DIGITS_Y + TEXT_HEIGHT + 2);
					light.mSourceWidth = 4.0f;
					light.mSourceHeight = 4.0f;
					for (int k = 0; k < 3; ++k)
					{
						light.mWidth = 60.0f - (float)k * 18.0f + bob;
						light.mX = x - light.mWidth * 0.5f;
						light.mY = (float)top;
						light.mHeight = y + 16.0f - (float)top;
						light.mAlpha = 0.13f;
						gpu::addImagePart(light);
					}
					const float above = y - 98.0f;
					showText(TEXT_GOAL, x, std::max(above - 18.0f, (float)top + 14.0f) + bob * 0.5f, 1.0f);
					if (above > (float)top + 28.0f)			// Not in front of the ring
						showArrow(2, x, above + 6.0f + bob, 1.2f, 1.0f);
					return;
				}

				const float centerX = (float)width * 0.5f;
				const float centerY = (float)(top + 98);
				float dx = (float)(nearest->x - characterX) / std::max(best, 1.0f);
				float dy = (float)getDistanceY(nearest->y, characterY, mask) / std::max(best, 1.0f);
				// Along the border, below the texts at the top
				const float reachX = centerX - 28.0f + bob;
				const float reachY = 50.0f;
				const float larger = std::max(std::max(std::abs(dx), std::abs(dy)), 0.001f);
				const float ax = centerX + dx / larger * reachX;
				const float ay = centerY + dy / larger * reachY;
				const int direction = (roundToInt(std::atan2(dy, dx) / 0.7854f) + 8) & 7;
				showArrow(direction, ax, ay, 1.2f, 0.95f);
				const float labelX = clamp(ax, 30.0f, (float)width - 30.0f);
				showText(TEXT_GOAL, labelX, ay + 22.0f, 0.75f, 0.95f);
				showNumber((int)(best / 16.0f), labelX, ay + 36.0f, 0.75f, 0.95f);
			}

			void showWithNumber(int text, int number, bool before, float centerX, float y, float scale)
			{
				const int digits = (int)std::to_string(number).length();
				const float numberWidth = (float)(digits * (DIGIT_WIDTH - 2)) * scale;
				const float left = centerX - (numberWidth + 8.0f + (float)gTextWidth[text] * scale) * 0.5f;
				showNumber(number, left + (before ? (numberWidth * 0.5f) : ((float)gTextWidth[text] * scale + 8.0f + numberWidth * 0.5f)), y, scale, 1.0f);
				showText(text, left + (float)gTextWidth[text] * scale * 0.5f + (before ? (numberWidth + 8.0f) : 0.0f), y, scale);
			}

			void showPrize(float centerX, int top)
			{
				const int frames = rushgate::getFrames();
				const int since = frames - rushgate::WHEEL_STOPS;
				if (since < 0)
				{
					const float grow = 1.0f - saturate((float)frames / 8.0f);
					if (frames < rushgate::PULL_FRAMES)			// The wheel needs that place
						showText(TEXT_GOAL, centerX, (float)(top + 24), 1.0f + grow, 1.0f);
					if (gRush.getTimeBonus() > 0 && frames > 14)
						showWithNumber(TEXT_TIME_BONUS, gRush.getTimeBonus(), false, centerX, (float)(top + 200), 1.0f);
					if (gPerfect && ((frames / 5) & 3) != 3)
						showText(TEXT_PERFECT, centerX, (float)(top + 178), 1.0f);
					return;
				}
				const float grow = 1.0f - saturate((float)since / 8.0f);
				showWithNumber(TEXT_RINGS, gRush.getPrizeRings(gRush.getRound()), true, centerX, (float)(top + 188), 1.5f + grow);
				if (isJackpot(gPrizeSlot) && ((since / 5) & 3) != 3)
					showText(TEXT_JACKPOT, centerX, (float)(top + 162), 1.3f + grow, 1.0f);
				else if (gPerfect && !isJackpot(gPrizeSlot))
					showText(TEXT_PERFECT, centerX, (float)(top + 164), 1.0f + grow, 1.0f);
			}

			void showOverlay(int width, int top)
			{
				const float centerX = (float)width * 0.5f;

				// Shiny!
				const int cameraX = emu().readMemory16(0xffffee80);
				const int cameraY = (int16)emu().readMemory16(0xffffee84);
				const int mask = getHeightMask();
				for (const Twinkle& twinkle : gTwinkles)
				{
					if (twinkle.mAge < TWINKLE_FRAMES)
					{
						const float size = std::sin((float)(twinkle.mAge + 1) / (float)(TWINKLE_FRAMES + 1) * 3.1416f);
						addPart(TWINKLE_X, 0, TWINKLE_SIZE, TWINKLE_SIZE, (float)(twinkle.mX - cameraX), (float)(top + getDistanceY(twinkle.mY, cameraY, mask)), 0.3f + 0.7f * size, size);
					}
				}
				const int gleam = gActFrames % GLEAM_EVERY - (GLEAM_EVERY - GLEAM_FRAMES);
				if (gleam >= 0 && gRush.getState() == State::PLAYING)
				{
					// A stripe of light from the left to the right
					const float x = (float)gleam / (float)GLEAM_FRAMES * (float)(width + 300);
					for (int y = 0; y * GLEAM_SIZE < 240; ++y)
						addPart(GLEAM_X, GLEAM_Y, GLEAM_SIZE * 2 - 1, GLEAM_SIZE, x - (float)(y * GLEAM_SIZE), (float)(top + y * GLEAM_SIZE + GLEAM_SIZE / 2), 1.0f, 0.6f);
				}

				showWay(width, top, cameraX, cameraY, mask);

				if (gActFrames < 170 && gRush.getState() == State::PLAYING)
				{
					// Swinging in from both sides
					const float in = 1.0f - saturate((float)gActFrames / 16.0f);
					const float out = saturate((float)(gActFrames - 155) / 15.0f);
					showText(TEXT_TITLE, centerX - in * in * 300.0f, (float)(top + 54), 2.0f, 1.0f - out);
					showText(TEXT_ACT, centerX + in * in * 300.0f, (float)(top + 84), 1.0f, 1.0f - out);
					if (gActFrames > 30)
						showText(TEXT_GATE, centerX, (float)(top + 106), 1.0f, 1.0f - out);
				}
				else if (gMessageFrames > 0 && gMessage >= 0)
				{
					const bool isEnd = (gMessage == TEXT_TIME_UP || gMessage == TEXT_GOAL);
					const int age = isEnd ? gEndFrames : (110 - gMessageFrames);
					const float grow = 1.0f - saturate((float)age / 8.0f);
					if (gMessage == TEXT_GOAL)
						showPrize(centerX, top);
					else
						showText(gMessage, centerX, (float)(top + (isEnd ? 84 : 52)), (isEnd ? 2.0f : 1.0f) * (1.0f + grow), isEnd ? 1.0f : saturate((float)gMessageFrames / 10.0f));
				}

				if (gRush.getFrenzy() != Frenzy::NONE && gActFrames >= 170)
				{
					// How long it lasts
					const float part = (float)gRush.getFrenzyFrames() / (float)FRENZY_FRAMES;
					const bool blink = gRush.getFrenzyFrames() < 120 && ((gFrames / 6) & 1) != 0;
					gpu::ImagePart bar;
					bar.mSourceX = 10.0f;
					bar.mSourceY = (float)(DIGITS_Y + TEXT_HEIGHT + 2);
					bar.mSourceWidth = 4.0f;
					bar.mSourceHeight = 4.0f;
					bar.mX = centerX - 52.0f;
					bar.mY = (float)(top + 8);
					bar.mWidth = 104.0f;
					bar.mHeight = 8.0f;
					gpu::addImagePart(bar);
					bar.mSourceX = 2.0f;
					bar.mX += 2.0f;
					bar.mY += 2.0f;
					bar.mWidth = 100.0f * part;
					bar.mHeight = 4.0f;
					if (!blink)
						gpu::addImagePart(bar);
				}

				if (gRush.isHurry() && gRush.getFrames() > 0)
				{
					// The last seconds, each one with a beat
					const int inSecond = 59 - (gRush.getFrames() - 1) % 60;
					const float beat = 1.0f - saturate((float)inSecond / 20.0f);
					showNumber(gRush.getSeconds(), centerX, (float)(top + 34), 2.0f + beat, 0.9f);
				}
			}

			void drawResults(Drawer& drawer, int width, int height)
			{
				const int centerX = width / 2;
				const Color gold(1.0f, 0.85f, 0.25f);
				const Color soft(0.85f, 0.78f, 1.0f);
				for (int y = 0; y < height; y += 8)
				{
					const float part = (float)y / (float)height;
					drawer.drawRect(Recti(0, y, width, 8), Color(0.07f + 0.24f * part, 0.03f + 0.12f * part, 0.16f - 0.06f * part));
				}
				// Rings, falling behind it
				for (int k = 0; k < 26; ++k)
				{
					const float speed = 38.0f + (float)((k * 29) % 40);
					const int x = (k * 61 + 17) % width;
					const int y = (int)std::fmod(gResultTime * speed + (float)((k * 97) % 300), (float)(height + 40)) - 20;
					const uint64 key = rmx::getMurmur2_64(String(0, "ring_0%d", ((int)(gResultTime * 14.0f) + k) & 7));
					drawer.drawSprite(Vec2i(x, y), key, key, Color(1.0f, 1.0f, 1.0f, 0.4f));
				}
				drawer.drawRect(Recti(centerX - 142, 14, 284, height - 28), Color(0.05f, 0.02f, 0.12f, 0.82f));
				drawer.drawRect(Recti(centerX - 142, 14, 284, 2), gold);
				drawer.drawRect(Recti(centerX - 142, height - 16, 284, 2), gold);

				const bool finished = (gRush.getState() == State::FINISHED);
				drawer.printText(global::mSonicFontC, Recti(centerX, 24, 0, 18), finished ? "RUSH COMPLETE" : "TIME UP", 5, finished ? gold : Color(1.0f, 0.45f, 0.3f));
				for (int k = 0; k < NUM_ROUNDS; ++k)
				{
					const Act& act = getAct(gRush.getPlan().mActs[k]);
					const bool beaten = finished || k < gRush.getRound();
					const bool reached = k <= gRush.getRound();
					const Color color = beaten ? Color(0.6f, 1.0f, 0.65f) : reached ? Color(1.0f, 0.7f, 0.55f) : Color(0.5f, 0.45f, 0.6f);
					drawer.printText(global::mOxyfontSmall, Recti(centerX - 124, 52 + k * 15, 0, 10), gRush.isVault(k) ? String((beaten || reached) ? gVaultNames[k] : std::string("A Golden Vault")) : String(0, "%s %d", challenges::getZoneName(act.mZone), act.mAct + 1), 1, color);
					drawer.printText(global::mOxyfontSmall, Recti(centerX + 124, 52 + k * 15, 0, 10), beaten ? ((gRush.getPrizeRings(k) > 0) ? String(0, "GOAL  +%d", gRush.getPrizeRings(k)) : String("GOAL REACHED")) : reached ? "SO CLOSE" : "-", 3, color);
				}

				// Counted up
				const int rings = gRush.getRings();
				const float part = saturate((gResultTime - 0.6f) / 1.6f);
				const int counted = (int)((float)rings * part);
				if (counted != gCountedRings)
				{
					gCountedRings = counted;
					if ((int)(gResultTime * 20.0f) % 2 == 0)
						playSound(SFX_RING);
				}
				drawer.printText(global::mSonicFontC, Recti(centerX, 104, 0, 18), String(0, "%d RINGS", counted), 5, Color::WHITE);
				if (part >= 1.0f)
				{
					if (gPaid > 0)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 132, 0, 12), String(0, "+%u into the Ring Bank!", (unsigned)gPaid), 5, gold);
					else
						drawer.printText(global::mOxyfontSmall, Recti(centerX, 132, 0, 12), (rings == 0) ? "Not a single one? Robotnik is delighted" : "The bank only takes your best rush of the day", 5, soft);
					if (gNewRecord && ((int)(gResultTime * 3.0f) % 4) != 3)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 152, 0, 12), "NEW RECORD!", 5, Color(1.0f, 0.55f, 0.4f));
					else if (!gNewRecord)
						drawer.printText(global::mOxyfontSmall, Recti(centerX, 153, 0, 12), String(0, "Your record: %u rings", (unsigned)ringbank::get().getRushBest()), 5, soft);
					drawer.printText(global::mOxyfontTiny, Recti(centerX, 171, 0, 10), String(0, "Best of today: %u rings", (unsigned)ringbank::getRushToday()), 5, soft);
				}
				if (part >= 1.0f)
				{
					const char* line = (rings == 0) ? "Robotnik: \"My gold is SAFE! Hohoho!\"" : gNewRecord ? "Robotnik: \"My gold! My beautiful gold!\"" : finished ? "Robotnik: \"Did you leave me ANYTHING?\"" : "Robotnik: \"Too slow, hedgehog! Hohoho!\"";
					drawer.printText(global::mOxyfontTiny, Recti(centerX, 185, 0, 10), line, 5, Color(1.0f, 0.75f, 0.5f));
				}
				drawer.printText(global::mOxyfontSmall, Recti(centerX - 70, height - 34, 0, 10), "A: Another rush", 5, Color::WHITE);
				drawer.printText(global::mOxyfontSmall, Recti(centerX + 70, height - 34, 0, 10), "B: Back to the menu", 5, Color::WHITE);
			}

			void updateResults()
			{
				gResultTime += std::min(FTX::getTimeDifference(), 0.1f);
				if (gResultTime < 0.5f)
					return;
				const InputManager::ControllerScheme& controller = InputManager::instance().getController(0);
				if (controller.A.justPressed())
				{
					if (gResultTime < 2.2f)
					{
						gResultTime = 2.2f;		// First the whole number
						return;
					}
					Plan plan = makePlan((uint32)svcGetSystemTick());
					gRush.start(plan);
					startAct();
				}
				else if (controller.B.justPressed())
				{
					stop();
					Game::instance().returnToMainMenu();
				}
			}
		}

		void prepare(uint8 characters)
		{
			gNextPlan = makePlan((uint32)svcGetSystemTick());
			gCharacters = characters;
			gRush.start(gNextPlan);
			gStarting = true;
		}

		uint16 getStartZoneAct()
		{
			const Act& act = getAct(gNextPlan.mActs[0]);
			return (uint16)((act.mZone << 8) | act.mAct);
		}

		void onGameStarts()
		{
			if (!gStarting)
			{
				stop();
				return;
			}
			gStarting = false;
			gRunning = true;
			beginRound();
		}

		bool isRunning()  { return gRunning; }
		bool isInVault()  { return gRunning && gInVault; }

		void onControls(bool allowed)
		{
			if (!gRunning || gResults)
				return;
			if (!allowed)
			{
				stop();
				return;
			}

			musiclock::keep(MUSIC[gRush.getRound()]);
			EmulatorInterface& emulatorInterface = emu();
			if ((int8)emulatorInterface.readMemory8(0xfffff711) == 0)		// global.level_started: the level gets loaded (again)
			{
				gNewTry = true;
				chaosmode::skipLevelIntro();
			}
			if (gInVault && (gNewTry || gFrames < 120))
				hideTitleCard();
			if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0)
				return;
			const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);		// level.framecounter
			const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
			gHasFrameNumber = true;
			gFrameNumber = frameNumber;
			if (!newFrame)
				return;

			const uint8 baseState = emulatorInterface.readMemory8(0xffffb005);
			if (baseState < 0x02)
				return;
			++gFrames;
			++gActFrames;
			if (gMessageFrames > 0)
				--gMessageFrames;
			if (baseState >= 0x06)
			{
				if (!gDying && gRush.getState() == State::PLAYING)
				{
					const int lost = gRush.loseLife();
					RMX_LOG_INFO("Ring Rush: lost a life and " << lost << " rings");
				}
				gDying = true;
				gNewTry = true;
				gShownRings = -1;
				if (gRush.getState() == State::PLAYING)
					return;
			}
			else if (gNewTry)
			{
				beginTry();
			}

			const int characterX = emulatorInterface.readMemory16(0xffffb010);
			const int characterY = emulatorInterface.readMemory16(0xffffb014);
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int cameraY = (int16)emulatorInterface.readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const int mask = getHeightMask();

			if (!gDying)
				syncRings(baseState);
			if (gRush.getState() == State::PLAYING)
			{
				const int giantRings = chaosmode::takeGiantRings(true);
				if (giantRings > 0)
				{
					gRush.addRings(giantRings * GIANT_RING_RINGS);
					pop(characterX, characterY, 3.0f);
				}
				updateBadniks(characterX, characterY);

				const uint8 starPost = emulatorInterface.readMemory8(0xfffffe2a) & 0x7f;		// checkpoint.number
				if (isAtGate(characterX, characterY, mask))
				{
					onGate(characterX, characterY);
				}
				else if (starPost > gStarPost)
				{
					gStarPost = starPost;
					if (emulatorInterface.readMemory16(0xfffffe2e) + 24 >= gGoalX)
					{
						onGate(characterX, characterY);
					}
					else
					{
						gRush.onStarPost();
						showMessage(TEXT_EXTRA, 110);
						playSound(SFX_POST);
						burst(characterX, characterY - 20, 10);
					}
				}

				// The clock waits during scenes the player has no say in
				const bool waits = (int8)emulatorInterface.readMemory8(0xfffff7ca) != 0 || emulatorInterface.readMemory8(0xfffffe1e) == 0;		// player1.control_override, hud.dirty.timer
				if (!waits && gRush.getState() == State::PLAYING)
				{
					if (gRush.tick())
					{
						playSound(SFX_TIME_UP);
						end(TEXT_TIME_UP);
					}
					else if (gRush.isHurry() && (gRush.getFrames() % 60) == 0)
					{
						playSound(SFX_CLOCK);
					}
				}
			}
			else
			{
				// Nothing happens to the character anymore
				if (rushgate::isRunning())
				{
					const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
					if (keys.A.justPressed() || keys.B.justPressed() || keys.X.justPressed() || keys.Y.justPressed())
						rushgate::hurry();
					rushgate::update();
					if (rushgate::getFrames() == rushgate::WHEEL_STOPS)
						givePrize();
				}
				else if (emulatorInterface.readMemory8(0xffffb034) < 60 && baseState < 0x06)
					emulatorInterface.writeMemory8(0xffffb034, 60);
				++gEndFrames;
				if ((rushgate::isRunning() ? (rushgate::getFrames() >= rushgate::SHOW_FRAMES) : (gEndFrames >= 110)) && !gFading)
				{
					gFading = true;
					GameApp::instance().getGameView().startFadingOut(0.5f);
				}
			}
			gLastX = characterX;
			showClock();
			if (gInVault)
			{
				updateVault(characterX, baseState, screenWidth);
				if ((gFrames % 4) == 1)
					updateVaultRings(cameraX, screenWidth);
			}
			else
			{
				spreadOut(characterX, characterY, cameraX, cameraY, screenWidth, mask);
				if ((gFrames % 4) == 1)
					updateCells(cameraX, cameraY, screenWidth, mask);
			}
			updateTwinkles(cameraX, cameraY, screenWidth);
			removeStarPosts(cameraX, screenWidth);
			findBlockers();
			updateRings(characterX, characterY, cameraX, cameraY, screenWidth, mask);
		}

		void onPostFrame()
		{
			if (!gRunning || gResults || (emu().readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const int mask = getHeightMask();
			const int phase = gFrames / 4;
			const auto isVisible = [screenWidth](int x, int y)  { return x > -20 && x < screenWidth + 20 && y > -20 && y < 260; };

			for (const Placed& placed : gPlaced)
			{
				const int x = placed.mX - cameraX;
				const int y = getDistanceY(placed.mY, cameraY, mask);
				if (!isVisible(x, y) || isBlocked(placed))
					continue;
				if (placed.mKind == Kind::RING)
				{
					drawRing(spriteManager, x, y, phase);
				}
				else if (placed.mKind == Kind::BIG)
				{
					drawRing(spriteManager, x, y, phase / 2, Color::WHITE, 2.0f);
				}
				else
				{
					// Flashing in all colors, with a glow
					const float time = (float)gFrames * 0.12f;
					const Color color(0.6f + 0.4f * std::sin(time), 0.6f + 0.4f * std::sin(time + 2.1f), 0.6f + 0.4f * std::sin(time + 4.2f));
					const int bob = roundToInt(std::sin(time * 0.6f) * 3.0f);
					drawRing(spriteManager, x, y + bob, 0, Color(color.r, color.g, color.b, 0.35f), 2.6f + 0.3f * std::sin(time * 1.5f), 0x9fff);
					drawRing(spriteManager, x, y + bob, phase / 2, color, 1.8f);
				}
			}
			for (const Loose& loose : gLoose)
			{
				if (!loose.mActive || (loose.mAge > LOOSE_FRAMES - 60 && ((loose.mAge / 4) & 1) != 0))
					continue;
				const int x = roundToInt(loose.mX) - cameraX;
				const int y = getDistanceY(roundToInt(loose.mY), cameraY, mask);
				if (isVisible(x, y))
					drawRing(spriteManager, x, y, phase + loose.mAge / 8);
			}
			for (const Pop& one : gPops)
			{
				if (one.mAge >= 12)
					continue;
				const float part = (float)one.mAge / 12.0f;
				drawRing(spriteManager, one.mX - cameraX, getDistanceY(one.mY, cameraY, mask) - one.mAge, 0, Color(1.0f, 1.0f, 0.8f, 0.8f * (1.0f - part)), one.mScale * (1.0f + part * 0.9f), 0xa001);
			}

			// The gate: a big ring around the star post, with more rings circling around it
			if (rushgate::isRunning())
				rushgate::drawShow(gGateAt - Vec2i(cameraX, cameraY));
			for (const Vec2i& gate : gGates)
			{
				const int x = gate.x - cameraX;
				const int y = getDistanceY(gate.y - rushgate::CENTER_UP, cameraY, mask);
				if (x < -100 || x > screenWidth + 100 || y < -100 || y > 340 || rushgate::isRunning())
					continue;
				rushgate::drawWaiting(Vec2i(x, y), gFrames);
				for (int k = 0; k < 10; ++k)
				{
					const float angle = (float)gFrames * 0.045f + (float)k * 0.6283f;
					drawRing(spriteManager, x + roundToInt(std::cos(angle) * 72.0f), y + roundToInt(std::sin(angle) * 16.0f), phase + k, Color::WHITE, 1.0f, (std::sin(angle) > 0.0f) ? 0xa000 : 0x2000);
				}
			}
		}

		bool onActCompleted()
		{
			if (!gRunning)
				return false;
			if (gRush.getState() == State::PLAYING)		// Ran past the gate
				onGate(emu().readMemory16(0xffffb010), emu().readMemory16(0xffffb014));
			return true;
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			if (!gRunning)
				return;
			gpu::clearImageParts();
			if (gResults)
			{
				if (GameApp::instance().getGameView().isFadedOut())
				{
					drawResults(drawer, width, height);
					updateResults();
				}
				return;
			}
			if (!gImageMade)
			{
				gImageMade = true;		// While the act is still loading
				makeImage(drawer);
			}
			if (gFading && GameApp::instance().getGameView().isFadedOut())
			{
				gFading = false;
				if (gRush.getState() == State::GOAL)
					startAct();
				else
					openResults();
				return;
			}
			if (playing && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && gActFrames > 0)
				showOverlay(width, (height - VideoOut::instance().getScreenHeight()) / 2);
		}
	}
}

#endif
