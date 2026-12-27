/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Egg Robo patrols.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/SpriteManager.h"
#include "oxygen/rendering/parts/palette/Palette.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/rendering/utils/Kosinski.h"
#include "oxygen/rendering/utils/RenderUtils.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <lemon/program/DataType.h>
#include <3ds.h>


namespace n3ds
{
	namespace eggrobos
	{
		namespace
		{
			const int MAX_ROBOS = 2;
			const int MAX_LASERS = 4;
			const int HOVER_DISTANCE = 120;		// Pixels to the side of the character
			const int CHARGE_FRAMES = 31;		// Like the original: the laser blinks at the gun for half a second...
			const int COOLDOWN_FRAMES = 95;		// ...and then the gun needs a bit more than 1.5 seconds
			const int SHOTS = 3;				// Before flying off again
			const int MAX_AGE = 15 * 60;		// Frames, also flying off after that
			const int LASER_SPEED = 8;
			const uint8 SFX_LASER = 0x5e;
			const uint8 SFX_DEFLECT = 0x3d;

			// The Egg Robo in the ROM: its art (Kosinski compressed) and mappings; sprite frames 1 body, 2 gun arm, 3 body with the
			// jet flame, 4 to 6 legs, 7 laser
			const uint32 ART_ADDRESS = 0x17b17e;
			const uint32 MAPPINGS_ADDRESS = 0x184f34;
			const int FRAME_BODY = 1;
			const int FRAME_ARM = 2;
			const int FRAME_BODY_FLAME = 3;
			const int FRAME_LEGS = 4;
			const int FRAME_LASER = 7;

			enum class State
			{
				FLY_IN,
				HOVER,
				CHARGE,
				LEAVE
			};

			struct Robo
			{
				bool mActive = false;
				State mState = State::FLY_IN;
				float mX = 0.0f;
				float mY = 0.0f;
				float mVelocityX = 0.0f;
				float mVelocityY = 0.0f;
				int mSide = 1;			// Which side of the character it hovers at
				int mFacing = -1;		// -1 left (as in the ROM), 1 right
				int mTimer = 0;
				int mCooldown = 60;
				int mShots = 0;
				int mAge = 0;
				int mTargetY = 0;
			};

			struct Laser
			{
				bool mActive = false;
				float mX = 0.0f;
				float mY = 0.0f;
				float mVelocityX = 0.0f;	// Aimed at the character: mostly sideways, up to about 35 degrees up or down
				float mVelocityY = 0.0f;
				int mDirection = 1;
			};

			// Red Eye, the Death Egg's first boss, as a security camera: it hovers at the top of the screen sweeping to and fro, its eye
			// following the character, and when it's right above them it sounds the alarm, charges its laser and fires it down - and
			// the Egg Robos come
			const uint32 RED_EYE_ART_ADDRESS = 0x1805a0;
			const uint32 RED_EYE_MAPPINGS_ADDRESS = 0x184fba;
			const int RED_EYE_FRAME_BODY = 0;			// Its core (as it is after breaking out of its pillar)...
			const int RED_EYE_FRAME_EYE = 2;			// ...and the eye in the middle: 2 to 5, looking more and more to the side
			const int RED_EYE_FRAME_GLOW = 6;			// The laser charging, at the nozzle underneath
			const int RED_EYE_FRAME_SPLASH = 8;			// 8 to 10: where the laser hits the floor
			const int RED_EYE_FRAME_BEAM = 27;			// 27 to 34: the laser, 24 to 136 pixels long
			const int NUM_RED_EYE_SPRITES = 17;			// All of these...
			const int NUM_RED_EYE_BODY_SPRITES = 6;		// ...and without the laser
			const int RED_EYE_REST_FRAMES = 3 * 60;		// After firing, before it watches again
			const int RED_EYE_SWEEP = 64;				// How far it sweeps to each side of its post
			const int RED_EYE_FOLLOW = 208;				// How far its laser follows the character from its post
			const int RED_EYE_AWAKE_X = 320;			// It only watches (and shows) with the character this close
			const int RED_EYE_AWAKE_Y = 224;
			const int RED_EYE_CHARGE_FRAMES = 60;		// The alarm and the glow at the nozzle: a second to get away
			const int RED_EYE_FIRE_FRAMES = 200;
			const float RED_EYE_AIM_SPEED = 2.6f;		// While it charges...
			const float RED_EYE_BEAM_SPEED = 3.4f;		// ...and as fast as the laser gets in the end: they have to run
			const int RED_EYE_HITS = 4;					// As a small boss
			const int RED_EYE_FLASH_FRAMES = 32;
			const uint8 SFX_ALARM = 0x86;				// Launch Base's alarm
			const uint8 SFX_RED_EYE_LASER = 0xc4;		// Its laser in the boss fight

			enum class EyeState
			{
				SCAN,		// At its post, sweeping to and fro around it
				CHARGE,
				FIRE,
				REST,		// After firing: back to its post, then watching again
				LEAVE		// Only for boss fights
			};

			struct RedEye
			{
				bool mActive = false;
				EyeState mState = EyeState::SCAN;
				float mX = 0.0f;
				float mY = 0.0f;
				int mHomeX = 0;				// Its post in the act (see "findRedEyePost")
				int mHomeY = 0;
				int mDirection = 1;
				int mTimer = 0;
				int mAge = 0;
				int mLookX = 0;				// Where the character is, for the eye to follow
				int mBeamLength = 0;		// Down to the ground (or as long as the laser gets)
				bool mBeamHitsGround = false;
				float mSpeed = 0.0f;		// Of the laser, sideways
				int mBeamGrowth = 0;		// The laser comes out a frame at a time
				bool mHasFired = false;		// Until then, its armor holds
				int mBounced = 0;			// Frames until the character can bounce off it again
				int mHits = 0;
				int mFlash = 0;
			};

			// Mecha Sonic, the squad's leader: when Red Eye sounds the alarm, he drops in where the character was a moment ago and
			// chases them along their own way (like the shadow, so no level collision needed), rolled up, a bit faster than they
			// run; now and then he stops, revs a spindash and lunges. Three hits and he's beaten - and his Egg Robos retreat.
			const uint32 MECHA_ART_ADDRESS = 0x175a9e;		// Uncompressed, loaded a few patterns at a time (see "setupDplcSprite")
			const uint32 MECHA_DPLC_ADDRESS = 0x185852;
			const uint32 MECHA_MAPPINGS_ADDRESS = 0x1853aa;
			const uint32 MECHA_PALETTE_ADDRESS = 0x07d850;	// His palette line in the Sky Sanctuary fight
			const int MECHA_FRAME_STAND = 0;
			const int MECHA_FRAME_BALL = 3;				// 3 to 5, spinning
			const int MECHA_FRAME_UNFOLD = 6;			// 6 to 10, from rolled up to standing (facing the screen at the end)
			const int MECHA_FRAME_CROUCH = 14;			// 14 and 15: ducking for a spindash (16 is in the air already)
			const int MECHA_FRAME_JUMP = 18;
			const int MECHA_PATH_SIZE = 600;			// Recorded positions of the character, 10 seconds
			const int MECHA_START_DELAY = 90;			// He lands where the character was at least 1.5 seconds ago, and some way off...
			const int MECHA_START_DISTANCE = 112;
			const float MECHA_CHASE_SPEED = 1.5f;		// ...and rolls along their way half again as fast as it was run
			const float MECHA_DASH_SPEED = 3.5f;
			const int MECHA_CHARGE_FRAMES = 50;
			const int MECHA_DUCK_FRAMES = 22;			// Of those; then he spins on the spot
			const int MECHA_DASH_FRAMES = 50;
			const int MECHA_CHASE_FRAMES = 150;			// Before he stops to rev a spindash (sooner when he's close)
			const int MECHA_TAUNT_FRAMES = 50;
			const int MECHA_HITS = 3;
			const int MECHA_FLASH_FRAMES = 32;			// After a hit: flashing, and no more hits for that long
			const int MECHA_KNOCK_BACK = 60;			// Path positions he gets thrown back by a hit
			const int MECHA_LIFETIME = 40 * 60;			// Then he gives up
			const int MECHA_EXPLODE_FRAMES = 64;
			const int MECHA_SQUAD_INTERVAL = 8 * 60;	// He calls in another Egg Robo this often
			const int MECHA_DOOM_FIRST = 30 * 60;		// In the Doom challenge he's on his own, but he keeps coming back
			const int MECHA_DOOM_MIN_AWAY = 40 * 60;
			const int MECHA_DOOM_MAX_AWAY = 65 * 60;
			const int MECHA_DOOM_LIFETIME = 17 * 60;
			const int MECHA_DOOM_PAUSE = 100;			// There's enough going on there, so he waits this much longer between his attacks
			const uint8 SFX_SPINDASH_CHARGE = 0xab;
			const uint8 SFX_SPINDASH_RELEASE = 0xb6;
			const uint8 SFX_BOSS_HIT = 0x6e;
			const uint8 SFX_LAND = 0x96;

			enum class MechaState
			{
				ARRIVE,		// Dropping in, rolled up
				TAUNT,		// Unfolding and standing there for a moment
				CHASE,		// Rolling along the character's way
				CHARGE,		// Revving a spindash
				RETREAT,	// Bouncing back along the way after hitting the character, to where he can stand
				DASH,		// Lunging along the way
				KNOCKED,	// Thrown back along the way by a hit
				EXPLODE,	// Beaten
				LEAVE		// Jumping off (after a while, or for a boss fight)
			};

			struct Mecha
			{
				bool mActive = false;
				MechaState mState = MechaState::ARRIVE;
				float mIndex = 0.0f;		// Where on the character's recorded way he is (counting from the start of the recording)
				float mX = 0.0f;
				float mY = 0.0f;			// While arriving and leaving: free in the air
				float mVelocityY = 0.0f;
				int mFacing = 1;			// 1 right, -1 left
				int mTimer = 0;
				int mAge = 0;
				int mStateAge = 0;
				int mHits = 0;
				int mFlash = 0;
				int mSquadTimer = 0;
				int mDashes = 0;
			};

			struct PathPoint
			{
				int16 mX = 0;
				int16 mY = 0;
				int16 mStandingY = 0;		// Where the character's middle would be when standing there (it's lower while rolling)
				bool mCanStand = false;		// On the ground, and not in a loop or on something that might have moved on
			};

			Mecha gMecha;
			PathPoint gPath[MECHA_PATH_SIZE];
			uint32 gPathCount = 0;
			bool gMechaBeaten = false;			// In this act: he doesn't come back
			int gMechaReturn = MECHA_DOOM_FIRST;	// The Doom challenge: frames until he comes (back)
			int gMechaPending = 0;				// Called in: frames left to find a spot away from the character
			uint64 gMechaKeys[22] = { 0 };
			PaletteBase gMechaPalette;
			bool gMechaReady = false;

			RedEye gRedEye;
			uint16 gRedEyePostAct = 0xffff;		// The act its post was looked for in
			bool gRedEyeHasPost = false;
			int gRedEyePostX = 0;
			int gRedEyePostY = 0;
			bool gRedEyeGone = false;			// Popped (it's back after losing a life, like a badnik)
			uint64 gRedEyeKeys[35] = { 0 };
			PaletteBase gRedEyePalette;
			bool gRedEyeReady = false;

			Robo gRobos[MAX_ROBOS];
			Laser gLasers[MAX_LASERS];
			uint64 gSpriteKeys[8] = { 0 };
			PaletteBase gPalette;
			bool gPaletteReady = false;
			int gSpawnTimer = -1;
			uint16 gZoneAct = 0xffff;
			bool gHasFrameNumber = false;
			uint16 gFrameNumber = 0;
			int gActFrames = 0;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			// Runs one of the game's script functions now, between frames; the game's registers are put back afterwards
			void callGameScript(const char* functionName, uint32 a0, CodeExec::FunctionExecData* execData = nullptr)
			{
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = a0;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = a0;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction(functionName, false, execData);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}

			// The level's 16 x 16 block at a position: its upper bits say how solid it is (0x1000 / 0x4000 top, 0x2000 / 0x8000
			// the sides and bottom, for the two collision paths)
			uint16 getBlock(int x, int y)
			{
				EmulatorInterface& emulatorInterface = emu();
				if (x < 0 || y < 0)
					return 0;
				const int widthInChunks = emulatorInterface.readMemory16(0xffff8000);
				const int heightInChunks = emulatorInterface.readMemory16(0xffff8004);
				if ((x >> 7) >= widthInChunks || (y >> 7) >= std::max(heightInChunks, 1))
					return 0;
				const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((y >> 7) & 0x1f) * 4);
				const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (x >> 7));
				const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
				return emulatorInterface.readMemory16(chunkData + ((y >> 4) & 7) * 16 + ((x >> 4) & 7) * 2);
			}

			inline bool isWall(int x, int y)		{ return (getBlock(x, y) & 0xa000) != 0; }		// Something a laser can't go through
			inline bool isSolid(int x, int y)		{ return (getBlock(x, y) & 0xf000) != 0; }

			// Room for an Egg Robo: its body clear of anything solid (the legs may dangle over the ground, like in Sky Sanctuary)
			bool isClearSpot(int x, int y)
			{
				for (int dy = -24; dy <= 8; dy += 16)
				{
					for (int dx = -24; dx <= 24; dx += 16)
					{
						if (isSolid(x + dx, y + dy))
							return false;
					}
				}
				return true;
			}

			// Nothing solid on the straight line between its gun and the character
			bool hasLineOfFire(int fromX, int fromY, int toX, int toY)
			{
				const int steps = std::max(std::abs(toX - fromX), std::abs(toY - fromY)) / 12;
				for (int k = 0; k < steps; ++k)
				{
					if (isWall(fromX + (toX - fromX) * k / steps, fromY + (toY - fromY) * k / steps))
						return false;
				}
				return true;
			}

			// Builds a sprite frame from art compressed in the ROM (Kosinski, in modules of up to 4 KB) and its mappings. Done here
			// rather than with the engine's own ROM sprite setup: that one only gets the first module right, and art in several
			// modules (like Red Eye's) overran its buffer.
			uint64 createSpriteFromMappings(const std::vector<RenderUtils::PatternPixelContent>& patternBuffer, uint32 artAddress, uint32 mappingsAddress, int frame,
											uint8 (*recolor)(int x, int y, uint8 color));

			uint64 setupSprite(uint32 artAddress, uint32 mappingsAddress, int frame, uint8 (*recolor)(int x, int y, uint8 color) = nullptr)
			{
				EmulatorInterface& emulatorInterface = emu();
				static uint32 cachedArtAddress = 0;
				static std::vector<RenderUtils::PatternPixelContent> patternBuffer;
				if (cachedArtAddress != artAddress)
				{
					// Unpack the art: module by module, each starting on a 16 bytes boundary
					const uint16 totalSize = emulatorInterface.readMemory16(artAddress);
					const uint32 start = artAddress + 2;
					uint32 input = start;
					std::vector<uint8> art;
					art.reserve(totalSize);
					static uint8 buffer[0x4000];		// A module is never more than 0x1000 bytes; lots of room to spare
					while (art.size() < totalSize)
					{
						uint8* pointer = buffer;
						Kosinski::decompress(emulatorInterface, pointer, input);
						const size_t bytes = (size_t)(pointer - buffer);
						if (bytes == 0 || bytes > 0x1000)
						{
							RMX_LOG_INFO("Egg Robos: unexpected art data at " << rmx::hexString(artAddress, 6));
							break;
						}
						art.insert(art.end(), buffer, buffer + bytes);
						input = start + ((input - start + 15) & ~15u);
					}
					art.resize(art.size() / 32 * 32);
					patternBuffer.clear();
					RenderUtils::expandMultiplePatternDataFromROM(patternBuffer, art.data(), (uint32)(art.size() / 32));
					cachedArtAddress = artAddress;
				}

				return createSpriteFromMappings(patternBuffer, artAddress, mappingsAddress, frame, recolor);
			}

			// A sprite frame from its mappings (pieces of 8 x 8 patterns), with the patterns already unpacked
			uint64 createSpriteFromMappings(const std::vector<RenderUtils::PatternPixelContent>& patternBuffer, uint32 artAddress, uint32 mappingsAddress, int frame,
											uint8 (*recolor)(int x, int y, uint8 color))
			{
				EmulatorInterface& emulatorInterface = emu();
				std::vector<RenderUtils::SinglePattern> patterns;
				const uint32 mappingAddress = mappingsAddress + emulatorInterface.readMemory16(mappingsAddress + frame * 2);
				const int count = emulatorInterface.readMemory16(mappingAddress);
				for (int k = 0; k < count && k < 64; ++k)
					RenderUtils::fillPatternsFromSpriteData(patterns, emulatorInterface.getRom() + mappingAddress + 2 + k * 6, patternBuffer, 0);

				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_rom_sprite_%06x_%02x", artAddress, frame));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreatePaletteSprite(key);
				PaletteSprite& sprite = *static_cast<PaletteSprite*>(item.mSprite);
				sprite.createFromSpritePatterns(patterns);
				if (nullptr != recolor)
				{
					// Pixels moved to other palette lines, by where they are in the sprite (relative to its pivot)
					PaletteBitmap& bitmap = sprite.accessBitmap();
					for (int y = 0; y < bitmap.getHeight(); ++y)
					{
						for (int x = 0; x < bitmap.getWidth(); ++x)
						{
							uint8& pixel = *bitmap.getPixelPointer(x, y);
							if (pixel != 0)
								pixel = recolor(x + sprite.mOffset.x, y + sprite.mOffset.y, pixel);
						}
					}
				}
				++item.mChangeCounter;
				return key;
			}

			// A sprite frame from uncompressed art that's loaded a few patterns at a time, like the characters' (the frame's pattern
			// load list, "DPLC", says which ones)
			uint64 setupDplcSprite(uint32 artAddress, uint32 dplcAddress, uint32 mappingsAddress, int frame)
			{
				EmulatorInterface& emulatorInterface = emu();
				std::vector<uint8> art;
				const uint32 list = dplcAddress + emulatorInterface.readMemory16(dplcAddress + frame * 2);
				const int entries = emulatorInterface.readMemory16(list) + 1;
				for (int k = 0; k < entries && k < 32; ++k)
				{
					const uint16 entry = emulatorInterface.readMemory16(list + 2 + k * 2);
					const uint32 source = artAddress + (entry & 0x7ff0) * 2;
					const int bytes = ((entry & 0x000f) + 1) * 32;
					art.insert(art.end(), emulatorInterface.getRom() + source, emulatorInterface.getRom() + source + bytes);
				}
				std::vector<RenderUtils::PatternPixelContent> patternBuffer;
				RenderUtils::expandMultiplePatternDataFromROM(patternBuffer, art.data(), (uint32)(art.size() / 32));
				return createSpriteFromMappings(patternBuffer, artAddress, mappingsAddress, frame, nullptr);
			}

			void setupGraphics()
			{
				EmulatorInterface& emulatorInterface = emu();
				SpriteCollection& spriteCollection = SpriteCollection::instance();
				for (int frame = FRAME_BODY; frame <= FRAME_LASER; ++frame)
				{
					if (gSpriteKeys[frame] != 0 && spriteCollection.hasSprite(gSpriteKeys[frame]))
						continue;
					gSpriteKeys[frame] = setupSprite(ART_ADDRESS, MAPPINGS_ADDRESS, frame);
				}

				if (!gPaletteReady)
				{
					// Their colors as in Sky Sanctuary: palette line 0 (Sonic's, for the jet flame) and the zone's lines 1 to 3,
					// both from the game's own palette tables
					static const uint8 LEVELS[8] = { 0x00, 0x24, 0x49, 0x6d, 0x92, 0xb6, 0xdb, 0xff };
					const auto convert = [](uint16 md) -> uint32
					{
						return 0xff000000 | ((uint32)LEVELS[(md >> 9) & 7] << 16) | ((uint32)LEVELS[(md >> 5) & 7] << 8) | (uint32)LEVELS[(md >> 1) & 7];
					};
					uint32 colors[64];
					const uint32 sonicPalette = emulatorInterface.readMemory32(0x0a872c + 0x03 * 8);
					const uint32 skySanctuaryPalette = emulatorInterface.readMemory32(0x0a872c + 0x1e * 8);
					for (int k = 0; k < 16; ++k)
						colors[k] = convert(emulatorInterface.readMemory16(sonicPalette + k * 2));
					for (int k = 0; k < 48; ++k)
						colors[16 + k] = convert(emulatorInterface.readMemory16(skySanctuaryPalette + k * 2));
					for (int line = 0; line < 4; ++line)
						colors[line * 16] = 0;		// The first color of each line is see-through
					gPalette.initPalette(0x5ad0e9b0u, 64, BitFlagSet<PaletteBase::Properties>(), "n3ds_eggrobo");
					gPalette.writeRawColors(colors, 64);
					gPaletteReady = true;
				}
			}

			// Sets up the next of the first sprites, returns false if they're all there
			bool setupNextRedEyeSprite(int numSprites)
			{
				EmulatorInterface& emulatorInterface = emu();
				SpriteCollection& spriteCollection = SpriteCollection::instance();
				// Its core, the eye, the glow at the nozzle, the laser and its splash on the floor, all as in the ROM
				static const int FRAMES[] = { 0, 2, 3, 4, 5, 6, 8, 9, 10, 27, 28, 29, 30, 31, 32, 33, 34 };
				for (int k = 0; k < numSprites; ++k)
				{
					const int frame = FRAMES[k];
					if (gRedEyeKeys[frame] != 0 && spriteCollection.hasSprite(gRedEyeKeys[frame]))
						continue;
					gRedEyeKeys[frame] = setupSprite(RED_EYE_ART_ADDRESS, RED_EYE_MAPPINGS_ADDRESS, frame);
					return true;
				}

				if (!gRedEyeReady)
				{
					// The colors it starts its boss fight with (palette line 1), and its two "anger" palettes (lines 2 and 3: the chrome
					// turning red, colors 11 to 13), which it flashes between once it spotted the character
					static const uint8 LEVELS[8] = { 0x00, 0x24, 0x49, 0x6d, 0x92, 0xb6, 0xdb, 0xff };
					uint32 colors[64] = { 0 };
					for (int k = 1; k < 16; ++k)
					{
						const uint16 md = emulatorInterface.readMemory16(0x07effc + k * 2);
						const uint32 color = 0xff000000 | ((uint32)LEVELS[(md >> 9) & 7] << 16) | ((uint32)LEVELS[(md >> 5) & 7] << 8) | (uint32)LEVELS[(md >> 1) & 7];
						colors[16 + k] = colors[32 + k] = colors[48 + k] = color;
					}
					static const uint32 ANGER_1[3] = { 0xff6c6cb6, 0xff494992, 0xff24246d };		// ABGR
					static const uint32 ANGER_2[3] = { 0xff6c6cdb, 0xff4949b6, 0xff242492 };
					for (int k = 0; k < 3; ++k)
					{
						colors[32 + 11 + k] = ANGER_1[k];
						colors[48 + 11 + k] = ANGER_2[k];
					}
					gRedEyePalette.initPalette(0x5ad0e9b3u, 64, BitFlagSet<PaletteBase::Properties>(), "n3ds_redeye");
					gRedEyePalette.writeRawColors(colors, 64);
					gRedEyeReady = true;
				}
				return false;
			}

			void setupRedEyeGraphics()
			{
				while (setupNextRedEyeSprite(NUM_RED_EYE_SPRITES)) {}
			}

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			void setupMechaGraphics()
			{
				EmulatorInterface& emulatorInterface = emu();
				SpriteCollection& spriteCollection = SpriteCollection::instance();
				static const int FRAMES[] = { 0, 3, 4, 5, 6, 7, 8, 9, 10, 14, 15, 16, 18 };
				for (int frame : FRAMES)
				{
					if (gMechaKeys[frame] != 0 && spriteCollection.hasSprite(gMechaKeys[frame]))
						continue;
					gMechaKeys[frame] = setupDplcSprite(MECHA_ART_ADDRESS, MECHA_DPLC_ADDRESS, MECHA_MAPPINGS_ADDRESS, frame);
				}

				if (!gMechaReady)
				{
					// Line 0: his colors; line 1: the same, flashing like the boss when hit (some of them gray and white)
					static const uint8 LEVELS[8] = { 0x00, 0x24, 0x49, 0x6d, 0x92, 0xb6, 0xdb, 0xff };
					const auto convert = [](uint16 md) -> uint32
					{
						return 0xff000000 | ((uint32)LEVELS[(md >> 9) & 7] << 16) | ((uint32)LEVELS[(md >> 5) & 7] << 8) | (uint32)LEVELS[(md >> 1) & 7];
					};
					uint32 colors[32] = { 0 };
					for (int k = 1; k < 16; ++k)
						colors[k] = colors[16 + k] = convert(emulatorInterface.readMemory16(MECHA_PALETTE_ADDRESS + k * 2));
					static const int FLASH_INDICES[5] = { 4, 10, 11, 12, 14 };		// Like the boss (its flash colors at 0x07d3cc and 0x07d3e0)
					for (int k = 0; k < 5; ++k)
						colors[16 + FLASH_INDICES[k]] = convert(emulatorInterface.readMemory16(0x07d3e0 + k * 2));
					gMechaPalette.initPalette(0x5ad0e9b4u, 32, BitFlagSet<PaletteBase::Properties>(), "n3ds_mechasonic");
					gMechaPalette.writeRawColors(colors, 32);
					gMechaReady = true;
				}
			}

			void hurtCharacter(bool fromRight)
			{
				EmulatorInterface& emulatorInterface = emu();
				callGameScript("Character.GettingHurt", 0xffffb000);
				if (emulatorInterface.readMemory8(0xffffb005) == 0x04)		// base_state.HURT: thrown away from what hit
				{
					const int speed = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb018));
					emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(fromRight ? -speed : speed));
				}
			}

			bool canBeHurt()
			{
				EmulatorInterface& emulatorInterface = emu();
				return emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xffffb034) == 0 &&		// char.base_state, char.invuln.countdown
					   emulatorInterface.readMemory8(0xffffb02e) == 0 && (emulatorInterface.readMemory8(0xffffb02b) & 0x02) == 0 &&	// char.control_flags, invincible
					   emulatorInterface.readMemory8(0xfffffe19) == 0 &&	// super.active
					   !n3ds::fairplay::isInLoop();
			}

			// Popped like a badnik: the game's own explosion object (with its points, the score chain and a freed animal), and the
			// character bounces off
			// The game's own explosion object at a position, in a free object slot (with its pop sound, and a freed critter if wanted);
			// returns its address (or 0 if there's no room)
			uint32 spawnExplosion(int x, int y, bool withCritter = true)
			{
				EmulatorInterface& emulatorInterface = emu();
				for (uint32 address = 0xffffb0de + 0x4a; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emulatorInterface.readMemory32(address) != 0)
						continue;
					for (uint32 k = 0; k < 0x4a; ++k)
						emulatorInterface.writeMemory8(address + k, 0);
					emulatorInterface.writeMemory32(address, 0x01e5e0);		// SmallExplosion.BaseUpdate
					emulatorInterface.writeMemory16(address + 0x10, (uint16)x);
					emulatorInterface.writeMemory16(address + 0x14, (uint16)y);
					if (!withCritter)
						emulatorInterface.writeMemory8(address + 0x05, 0x02);		// base_state: straight to the explosion
					return address;
				}
				return 0;
			}

			void popAt(int x, int y)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint32 address = spawnExplosion(x, y);
				if (address != 0)
				{
					CodeExec::FunctionExecData execData;
					execData.mParams.mReturnType = &lemon::PredefinedDataTypes::VOID;
					execData.addParam(lemon::PredefinedDataTypes::UINT_32, address);
					execData.addParam(lemon::PredefinedDataTypes::UINT_32, 0x010216);		// The badniks' score table
					callGameScript("Enemy.addScore", 0xffffb000, &execData);
				}

				const int characterY = emulatorInterface.readMemory16(0xffffb014);
				int velocityY = (int16)emulatorInterface.readMemory16(0xffffb01a);		// char.velocity.y
				if (velocityY < 0)
					velocityY += 0x100;
				else if (characterY >= y)
					velocityY -= 0x100;
				else
					velocityY = -velocityY;
				emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)velocityY);
			}

			void pop(Robo& robo)
			{
				popAt(roundToInt(robo.mX), roundToInt(robo.mY));
				robo.mActive = false;
				RMX_LOG_INFO("Egg Robo: popped");
			}

			bool isAttacking()
			{
				// Like hitting a badnik: rolling or jumping, spindashing, the insta-shield, a shield move or gliding, invincible or Super
				EmulatorInterface& emulatorInterface = emu();
				const uint8 animation = emulatorInterface.readMemory8(0xffffb020);		// char.state: 0x02 or 0x03 rolling (and jumping)
				const uint8 character = emulatorInterface.readMemory8(0xffffb038);
				return animation == 0x02 || animation == 0x03 || emulatorInterface.readMemory8(0xffffb03d) != 0 ||
					   (emulatorInterface.readMemory8(0xffffb02f) == 1 && character != 1) ||
					   (emulatorInterface.readMemory8(0xffffb02b) & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;
			}

			void fireLaser(const Robo& robo, int characterX, int characterY)
			{
				for (Laser& laser : gLasers)
				{
					if (laser.mActive)
						continue;
					laser.mActive = true;
					laser.mDirection = robo.mFacing;
					laser.mX = (float)(roundToInt(robo.mX) + robo.mFacing * 39);		// At the gun's muzzle
					laser.mY = (float)(roundToInt(robo.mY) - 8);

					// Aimed at about where the character will be when it gets there: most of their speed sideways counts, up or down a little
					// (jumps curve); never backwards or steeper than about 35 degrees
					EmulatorInterface& emulatorInterface = emu();
					const float speedX = (float)(int16)emulatorInterface.readMemory16(0xffffb018) / 256.0f;		// char.velocity.x
					const float speedY = (float)(int16)emulatorInterface.readMemory16(0xffffb01a) / 256.0f;		// char.velocity.y
					const float time = std::abs((float)characterX - laser.mX) / (float)LASER_SPEED;
					float dx = (float)characterX + speedX * time * 0.75f - laser.mX;
					const float dy = (float)characterY + clamp(speedY * time * 0.3f, -24.0f, 24.0f) - laser.mY;
					if (dx * (float)robo.mFacing < 16.0f)
						dx = (float)robo.mFacing * 16.0f;
					const float slope = clamp(dy / std::abs(dx), -0.7f, 0.7f);
					const float length = std::sqrt(1.0f + slope * slope);
					laser.mVelocityX = (float)robo.mFacing * (float)LASER_SPEED / length;
					laser.mVelocityY = slope * (float)LASER_SPEED / length;
					AudioOut::instance().playAudioDirect(SFX_LASER, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
					return;
				}
			}

			bool trySpawn(int characterX, int characterY, int cameraX, int screenWidth, int forcedSide = 0)
			{
				// A clear spot at the character's height, preferably on the side they're running towards, else the other side,
				// else a bit higher or lower
				const bool facingLeft = (emu().readMemory8(0xffffb02a) & 0x01) != 0;		// char.flags: FACING_LEFT
				const int preferredSide = (forcedSide != 0) ? forcedSide : (random(10) < 7) ? (facingLeft ? -1 : 1) : (facingLeft ? 1 : -1);
				static const int HEIGHTS[3] = { 0, -32, 32 };
				for (int sideIndex = 0; sideIndex < 2; ++sideIndex)
				{
					const int side = (sideIndex == 0) ? preferredSide : -preferredSide;
					for (int height : HEIGHTS)
					{
						const int x = characterX + side * HOVER_DISTANCE;
						const int y = characterY - 4 + height;
						if (!isClearSpot(x, y))
							continue;

						for (Robo& robo : gRobos)
						{
							if (robo.mActive)
								continue;
							robo = Robo();
							robo.mActive = true;
							robo.mState = State::FLY_IN;
							robo.mSide = side;
							robo.mX = (float)((side > 0) ? (cameraX + screenWidth + 40) : (cameraX - 40));
							robo.mY = std::min((float)(y - 56), (float)(emu().readMemory16(0xffffee84) - 32));		// From above, so they don't just run into it
							robo.mFacing = (side > 0) ? -1 : 1;
							robo.mTargetY = height;
							RMX_LOG_INFO("Egg Robo: flying in from the " << ((side > 0) ? "right" : "left"));
							return true;
						}
						return false;
					}
				}
				return false;
			}

			void updateRobo(Robo& robo, int characterX, int characterY, int cameraX, int cameraY, int screenWidth, int screenHeight)
			{
				++robo.mAge;
				if (robo.mCooldown > 0)
					--robo.mCooldown;
				robo.mFacing = (characterX < robo.mX) ? -1 : 1;

				if (robo.mState != State::LEAVE)
				{
					// Done, or too far away: off it goes
					if (robo.mShots >= SHOTS || robo.mAge > MAX_AGE || std::abs(characterX - robo.mX) > 360 || std::abs(characterY - robo.mY) > 240)
					{
						robo.mState = State::LEAVE;
						robo.mVelocityY = -1.0f;
					}
				}

				if (robo.mState == State::LEAVE)
				{
					// Up and away, then gone
					robo.mVelocityY = std::max(robo.mVelocityY - 0.15f, -4.0f);
					robo.mVelocityX = (float)robo.mSide * 1.5f;
					robo.mX += robo.mVelocityX;
					robo.mY += robo.mVelocityY;
					if (robo.mY < cameraY - 80 || robo.mX < cameraX - 120 || robo.mX > cameraX + screenWidth + 120)
						robo.mActive = false;
					return;
				}

				// Its spot next to the character, bobbing a little; if that's in a wall, the other side
				int targetX = characterX + robo.mSide * HOVER_DISTANCE;
				int targetY = characterY - 4 + robo.mTargetY + roundToInt(std::sin(robo.mAge * 0.08f) * 2.0f);
				if (!isClearSpot(targetX, targetY))
				{
					if (isClearSpot(characterX - robo.mSide * HOVER_DISTANCE, targetY))
					{
						robo.mSide = -robo.mSide;
						targetX = characterX + robo.mSide * HOVER_DISTANCE;
					}
					else if (isClearSpot(targetX, characterY - 4))
					{
						robo.mTargetY = 0;
						targetY = characterY - 4;
					}
				}
				const float maxSpeed = (robo.mState == State::FLY_IN) ? 4.0f : (robo.mState == State::CHARGE) ? 0.5f : 2.5f;
				robo.mVelocityX = clamp(((float)targetX - robo.mX) * 0.08f, -maxSpeed, maxSpeed);
				robo.mVelocityY = clamp(((float)targetY - robo.mY) * 0.1f, -maxSpeed, maxSpeed);
				robo.mX += robo.mVelocityX;
				robo.mY += robo.mVelocityY;
				if (robo.mState == State::FLY_IN && std::abs(targetX - robo.mX) < 12.0f && std::abs(targetY - robo.mY) < 12.0f)
				{
					robo.mState = State::HOVER;
					robo.mCooldown = std::max(robo.mCooldown, 90);		// A moment to see it coming before the first shot
				}

				const int gunY = roundToInt(robo.mY) - 8;
				if (robo.mState == State::HOVER)
				{
					// Fires when the character is roughly at its height (it aims a little up or down) and nothing's in between
					const int dy = characterY - gunY;
					if (robo.mCooldown == 0 && std::abs(dy) <= 56 && std::abs(characterX - robo.mX) < 256 &&
						hasLineOfFire(roundToInt(robo.mX) + robo.mFacing * 39, gunY, characterX, characterY))
					{
						robo.mState = State::CHARGE;
						robo.mTimer = CHARGE_FRAMES;
					}
				}
				else if (robo.mState == State::CHARGE)
				{
					--robo.mTimer;
					if (robo.mTimer <= 0)
					{
						fireLaser(robo, characterX, characterY);
						RMX_LOG_INFO("Egg Robo: fired (age " << robo.mAge << " frames)");
						++robo.mShots;
						robo.mCooldown = COOLDOWN_FRAMES;
						robo.mState = State::HOVER;
					}
				}

				// Touching the character: popped if they attack, otherwise a hit for them
				const int dx = characterX - roundToInt(robo.mX);
				const int dyBody = characterY - roundToInt(robo.mY) - 8;
				if (std::abs(dx) < 26 && std::abs(dyBody) < 38)
				{
					if (isAttacking())
						pop(robo);
					else if (canBeHurt())
					{
						RMX_LOG_INFO("Egg Robo: bumped into the character");
						hurtCharacter(dx < 0);
					}
				}
			}

			// ----- Mecha Sonic -----

			inline uint32 oldestPathIndex()
			{
				return (gPathCount > (uint32)MECHA_PATH_SIZE) ? gPathCount - MECHA_PATH_SIZE : 0;
			}

			const PathPoint& getPathPoint(float index)
			{
				const uint32 clamped = std::min(std::max((uint32)std::max(index, 0.0f), oldestPathIndex()), gPathCount - 1);
				return gPath[clamped % MECHA_PATH_SIZE];
			}

			void summonMecha()
			{
				if (!gMecha.mActive && !gMechaBeaten)
					gMechaPending = 10 * 60;
			}

			// Drops in once there's a spot on the character's way that's far enough from them (they might have been standing still)
			void tryMechaArrival(int cameraY)
			{
				--gMechaPending;
				const PathPoint& now = gPath[(gPathCount - 1) % MECHA_PATH_SIZE];
				uint32 index = 0;
				bool found = false;
				const uint32 longest = std::min<uint32>(gPathCount - oldestPathIndex(), MECHA_PATH_SIZE - 180);		// Not where the recording is about to end, he'd be gone right away
				for (uint32 back = MECHA_START_DELAY; back < longest && !found; back += 4)
				{
					index = gPathCount - 1 - back;
					const PathPoint& candidate = gPath[index % MECHA_PATH_SIZE];
					found = candidate.mCanStand && (std::abs(candidate.mX - now.mX) >= MECHA_START_DISTANCE || std::abs(candidate.mY - now.mY) >= MECHA_START_DISTANCE);
				}
				if (!found)
					return;

				gMechaPending = 0;
				setupMechaGraphics();
				gMecha = Mecha();
				gMecha.mActive = true;
				gMecha.mState = MechaState::ARRIVE;
				gMecha.mIndex = (float)index;
				const PathPoint& point = getPathPoint(gMecha.mIndex);
				gMecha.mX = (float)point.mX;
				gMecha.mY = (float)std::min<int>(point.mY - 64, cameraY - 48);
				gMecha.mFacing = (now.mX >= point.mX) ? 1 : -1;
				gMecha.mSquadTimer = MECHA_SQUAD_INTERVAL;
				RMX_LOG_INFO("Mecha Sonic: dropping in");
			}

			void setMechaState(MechaState state, int timer = 0)
			{
				gMecha.mState = state;
				gMecha.mTimer = timer;
				gMecha.mStateAge = 0;
			}

			void sendSquadAway()
			{
				for (Robo& robo : gRobos)
				{
					if (robo.mActive && robo.mState != State::LEAVE)
					{
						robo.mState = State::LEAVE;
						robo.mVelocityY = -1.0f;
					}
				}
			}

			void leaveMecha()
			{
				if (gMecha.mState == MechaState::LEAVE || gMecha.mState == MechaState::EXPLODE)
					return;
				setMechaState(MechaState::LEAVE);
				gMecha.mVelocityY = -6.0f;
				playSound(SFX_SPINDASH_RELEASE);
				sendSquadAway();
				RMX_LOG_INFO("Mecha Sonic: leaving");
			}

			// Where his sprite's middle is compared to the character's: he's a bit taller standing, about the same rolled up
			int getMechaOffsetY(MechaState state)
			{
				return (state == MechaState::TAUNT || state == MechaState::CHARGE) ? -12 : -2;
			}

			void hitMecha(int characterX)
			{
				Mecha& mecha = gMecha;
				++mecha.mHits;
				mecha.mFlash = MECHA_FLASH_FRAMES;
				playSound(SFX_BOSS_HIT);

				// The character bounces off, like off a boss
				if (!n3ds::fairplay::isInLoop())
				{
					EmulatorInterface& emulatorInterface = emu();
					const int16 speedX = (int16)emulatorInterface.readMemory16(0xffffb018);
					const int16 speedY = (int16)emulatorInterface.readMemory16(0xffffb01a);
					emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)((characterX < mecha.mX) ? -std::max<int>(std::abs(speedX), 0x200) : std::max<int>(std::abs(speedX), 0x200)));
					emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)std::min<int>(-std::abs(speedY), -0x300));
				}

				if (mecha.mHits >= MECHA_HITS)
				{
					setMechaState(MechaState::EXPLODE, MECHA_EXPLODE_FRAMES);
					mecha.mX = (float)getPathPoint(mecha.mIndex).mX;
					mecha.mY = (float)(getPathPoint(mecha.mIndex).mStandingY + getMechaOffsetY(MechaState::TAUNT));
					sendSquadAway();
					RMX_LOG_INFO("Mecha Sonic: beaten");
				}
				else
				{
					setMechaState(MechaState::KNOCKED, 20);
					RMX_LOG_INFO("Mecha Sonic: hit " << mecha.mHits << " of " << MECHA_HITS);
				}
			}

			void updateMecha(int characterX, int characterY, int cameraX, int cameraY, int screenWidth)
			{
				Mecha& mecha = gMecha;
				++mecha.mAge;
				++mecha.mStateAge;
				if (mecha.mFlash > 0)
					--mecha.mFlash;
				const float newest = (float)(gPathCount - 1);

				switch (mecha.mState)
				{
					case MechaState::ARRIVE:
					{
						// Falling onto his spot on the character's way, rolled up
						const PathPoint& point = getPathPoint(mecha.mIndex);
						mecha.mX = (float)point.mX;
						mecha.mVelocityY = std::min(mecha.mVelocityY + 0.25f, 8.0f);
						mecha.mY += mecha.mVelocityY;
						const float landY = (float)(point.mStandingY + getMechaOffsetY(MechaState::TAUNT));
						if (mecha.mY >= landY)
						{
							mecha.mY = landY;
							playSound(SFX_LAND);
							setMechaState(MechaState::TAUNT, MECHA_TAUNT_FRAMES);
						}
						break;
					}

					case MechaState::TAUNT:
					case MechaState::CHARGE:
					{
						// Standing on his spot
						const PathPoint& point = getPathPoint(mecha.mIndex);
						mecha.mX = (float)point.mX;
						mecha.mY = (float)(point.mStandingY + getMechaOffsetY(mecha.mState));
						mecha.mFacing = (characterX >= mecha.mX) ? 1 : -1;
						if (mecha.mState == MechaState::CHARGE && (mecha.mStateAge % 16) == 1)
							playSound(SFX_SPINDASH_CHARGE);
						if (--mecha.mTimer <= 0)
						{
							if (mecha.mState == MechaState::TAUNT)
							{
								setMechaState(MechaState::CHASE, MECHA_CHASE_FRAMES);
								playSound(SFX_SPINDASH_RELEASE);
							}
							else
							{
								mecha.mDashes = std::min(mecha.mDashes + 1, 100);
								setMechaState(MechaState::DASH, MECHA_DASH_FRAMES);
								playSound(SFX_SPINDASH_RELEASE);
							}
						}
						break;
					}

					case MechaState::CHASE:
					case MechaState::DASH:
					case MechaState::KNOCKED:
					case MechaState::RETREAT:
					{
						// Along the way: forward (as fast as he goes, never ahead of the character), or thrown back. When it's time to
						// stop but the character was in the air there, he goes on as fast as they did until he gets to where they landed
						const bool wantsToStop = (mecha.mState == MechaState::CHASE) && (mecha.mTimer <= 1 || (newest - mecha.mIndex < 70.0f && mecha.mStateAge > ((n3ds::chaosmode::wantsMecha() && mecha.mDashes > 0) ? (40 + MECHA_DOOM_PAUSE) : 40)));
						const float speed = (mecha.mState == MechaState::CHASE) ? (wantsToStop ? 1.0f : MECHA_CHASE_SPEED) : (mecha.mState == MechaState::RETREAT) ? -2.0f : (mecha.mState == MechaState::DASH) ? MECHA_DASH_SPEED : -(float)MECHA_KNOCK_BACK / 20.0f;
						const float before = mecha.mIndex;
						mecha.mIndex = clamp(mecha.mIndex + speed, (float)oldestPathIndex(), newest);
						const PathPoint& point = getPathPoint(mecha.mIndex);
						const PathPoint& previous = getPathPoint(before);
						if (point.mX != previous.mX && speed > 0.0f)
							mecha.mFacing = (point.mX > previous.mX) ? 1 : -1;
						mecha.mX = (float)point.mX;
						mecha.mY = (float)(point.mY + getMechaOffsetY(mecha.mState));

						const float behind = newest - mecha.mIndex;
						if (mecha.mState == MechaState::KNOCKED)
						{
							if (--mecha.mTimer <= 0)
								setMechaState(MechaState::CHASE, MECHA_CHASE_FRAMES);
						}
						else if (mecha.mState == MechaState::RETREAT)
						{
							if (--mecha.mTimer <= 0 && point.mCanStand)
								setMechaState(MechaState::TAUNT, MECHA_TAUNT_FRAMES + 20);		// A moment to get away
							else if (mecha.mIndex <= (float)oldestPathIndex())
								setMechaState(MechaState::CHASE, MECHA_CHASE_FRAMES);
						}
						else if (mecha.mState == MechaState::DASH)
						{
							if (--mecha.mTimer <= 0 || behind < 1.0f)
								setMechaState(MechaState::CHASE, MECHA_CHASE_FRAMES);
						}
						else
						{
							// Close enough (or chasing long enough): stop and rev up
							mecha.mTimer = std::max(mecha.mTimer - 1, 0);
							if (wantsToStop && point.mCanStand)
								setMechaState(MechaState::CHARGE, MECHA_CHARGE_FRAMES);
						}
						break;
					}

					case MechaState::EXPLODE:
					{
						// Like a boss: explosions all over him, then 1000 points
						if ((mecha.mStateAge % 8) == 1)
							spawnExplosion(roundToInt(mecha.mX) + (int)random(32) - 16, roundToInt(mecha.mY) + (int)random(40) - 20, false);
						if (--mecha.mTimer <= 0)
						{
							CodeExec::FunctionExecData execData;
							execData.mParams.mReturnType = &lemon::PredefinedDataTypes::VOID;
							execData.addParam(lemon::PredefinedDataTypes::UINT_32, 100);		// In tens: 1000 points
							callGameScript("addScore", 0xffffb000, &execData);
							spawnExplosion(roundToInt(mecha.mX), roundToInt(mecha.mY));		// And a critter that was inside
							mecha.mActive = false;
							gMechaBeaten = true;
						}
						return;
					}

					case MechaState::LEAVE:
					{
						mecha.mVelocityY += 0.2f;
						mecha.mY += mecha.mVelocityY;
						mecha.mX += (float)mecha.mFacing * 2.0f;
						if (mecha.mY > cameraY + 400 || mecha.mY < cameraY - 200)
							mecha.mActive = false;
						if (mecha.mVelocityY > 0.0f && mecha.mY > cameraY + VideoOut::instance().getScreenHeight() + 64)
							mecha.mActive = false;
						return;
					}
				}

				// Too far behind (the recording doesn't go back that far), or he's been at it long enough: off he goes
				const bool alone = n3ds::chaosmode::wantsMecha();
				if (mecha.mState != MechaState::ARRIVE && (mecha.mAge > (alone ? MECHA_DOOM_LIFETIME : MECHA_LIFETIME) || (mecha.mIndex <= (float)oldestPathIndex() + 1.0f && gPathCount > (uint32)MECHA_PATH_SIZE)))
				{
					leaveMecha();
					return;
				}

				// His squad: another Egg Robo now and then
				if (!alone && --mecha.mSquadTimer <= 0)
				{
					mecha.mSquadTimer = MECHA_SQUAD_INTERVAL;
					trySpawn(characterX, characterY, cameraX, screenWidth);
				}

				// Touching the character: hit by an attack (except mid-lunge, when it just bounces them off), else a hit for them
				if (mecha.mState == MechaState::ARRIVE || mecha.mState == MechaState::KNOCKED || mecha.mState == MechaState::RETREAT || mecha.mFlash > 0)
					return;
				const int dx = characterX - roundToInt(mecha.mX);
				const int dy = characterY - roundToInt(mecha.mY);
				const bool rolled = (mecha.mState == MechaState::CHASE || mecha.mState == MechaState::DASH);
				if (std::abs(dx) < (rolled ? 24 : 22) && std::abs(dy) < (rolled ? 24 : 32))
				{
					if (isAttacking())
					{
						if (mecha.mState == MechaState::DASH && !n3ds::fairplay::isInLoop())
						{
							EmulatorInterface& emulatorInterface = emu();
							emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)((dx < 0) ? -0x400 : 0x400));
							emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)-0x300);
							playSound(SFX_DEFLECT);
							mecha.mFlash = 8;		// Not a hit, just a moment before the next touch counts
						}
						else
						{
							hitMecha(characterX);
						}
					}
					else if (canBeHurt())
					{
						RMX_LOG_INFO("Mecha Sonic: hit the character");
						hurtCharacter(dx < 0);
						setMechaState(MechaState::RETREAT, 12);
					}
				}
			}

			void drawMecha(int cameraX, int cameraY)
			{
				const Mecha& mecha = gMecha;
				int x = roundToInt(mecha.mX) - cameraX;
				int y = roundToInt(mecha.mY) - cameraY;
				if (x < -64 || x > VideoOut::instance().getScreenWidth() + 64 || y < -64 || y > VideoOut::instance().getScreenHeight() + 64)
					return;
				if (mecha.mFlash > 0 && mecha.mHits < MECHA_HITS && mecha.mState != MechaState::DASH && (mecha.mFlash & 2))
					return;		// Blinking after a hit

				int frame = MECHA_FRAME_STAND;
				switch (mecha.mState)
				{
					case MechaState::ARRIVE:
					case MechaState::CHASE:
					case MechaState::DASH:
					case MechaState::KNOCKED:
					case MechaState::RETREAT:
						frame = MECHA_FRAME_BALL + (mecha.mAge / ((mecha.mState == MechaState::DASH) ? 1 : 2)) % 3;
						break;
					case MechaState::TAUNT:
						frame = (mecha.mStateAge < 25) ? MECHA_FRAME_UNFOLD + std::min(mecha.mStateAge / 5, 4) : MECHA_FRAME_STAND;
						break;
					case MechaState::CHARGE:
						// Down once, and then he stays there until he's off
						if (mecha.mStateAge < MECHA_DUCK_FRAMES)
						{
							frame = MECHA_FRAME_CROUCH + ((mecha.mStateAge < 5) ? 0 : 1);
						}
						else
						{
							frame = MECHA_FRAME_BALL + mecha.mStateAge % 3;
							y += getMechaOffsetY(MechaState::DASH) - getMechaOffsetY(MechaState::CHARGE);		// Rolled up, his middle is lower
							x += (mecha.mStateAge & 2) ? 1 : 0;
						}
						break;
					case MechaState::EXPLODE:
						frame = getPathPoint(mecha.mIndex).mCanStand ? MECHA_FRAME_STAND : MECHA_FRAME_JUMP;
						break;
					case MechaState::LEAVE:
						frame = MECHA_FRAME_JUMP;
						break;
				}
				if (gMechaKeys[frame] == 0)
					return;
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				spriteManager.setCustomSpritePaletteOverride(&gMechaPalette, &gMechaPalette);
				const bool flashing = (mecha.mFlash > 0 && (mecha.mFlash & 1)) || (mecha.mState == MechaState::EXPLODE && (mecha.mStateAge & 2));
				const bool flip = (mecha.mFacing > 0);		// The ROM's Mecha Sonic faces left
				spriteManager.drawCustomSprite(gMechaKeys[frame], Vec2i(x, y), flashing ? 0x10 : 0x00, flip ? 0x01 : 0x00, 0x9e07, Color::WHITE);
				spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
			}

			// Room for Red Eye (about 48 pixels across) at a spot, and nothing in the way of its laser down to the ground
			bool isClearForRedEye(int x, int y, int groundY)
			{
				for (int dy = -24; dy <= 24; dy += 8)
				{
					for (int dx = -24; dx <= 24; dx += 8)
					{
						if (isSolid(x + dx, y + dy))
							return false;
					}
				}
				for (int beamY = y + RED_EYE_NOZZLE; beamY < groundY - 4; beamY += 4)
				{
					if (isSolid(x, beamY))
						return false;
				}
				return true;
			}

			// Its post in this act: somewhere along the way, with a good stretch of ground below. Badniks, springs and monitors tell where the
			// player passes; they come from the act's object list, which the game builds at 0x810000 when the act starts (6 bytes each: x, y with
			// flags in the upper bits, type, subtype). Never close to a checkpoint: that's where the character comes back after losing a life or
			// from a bonus stage, and Red Eye would be right in front of them. And several screens away from where they are now.
			bool findRedEyePost(int characterX, int characterY, int& outX, int& outY)
			{
				EmulatorInterface& emulatorInterface = emu();
				std::vector<Vec2i> checkpoints;
				std::vector<Vec2i> landmarks;
				std::vector<Vec2i> loops;
				for (uint32 address = 0x810000; address < 0x810000 + 6 * 4096; address += 6)
				{
					const uint16 x = emulatorInterface.readMemory16(address);
					if (x == 0xffff)
						break;
					const Vec2i position((int)x, (int)(emulatorInterface.readMemory16(address + 2) & 0x0fff));
					const uint8 type = emulatorInterface.readMemory8(address + 4);
					if (type == 0x34)			// Checkpoint / star post
						checkpoints.push_back(position);
					else if (type == 0x02)		// Path switch, at loops
						loops.push_back(position);
					else if (type == 0x01 || type == 0x07 || type >= 0x8c)		// Monitor, spring, badniks
						landmarks.push_back(position);
				}
				const auto isNear = [](const Vec2i& position, int x, int y, int distanceX, int distanceY)
				{
					return std::abs(position.x - x) < distanceX && std::abs(position.y - y) < distanceY;
				};

				// A random one of all the good spots; if there aren't any, not quite that far away
				static const int DISTANCES[3][2] = { { 1200, 960 }, { 1000, 640 }, { 800, 440 } };		// From the character, from checkpoints
				for (const int* distances : DISTANCES)
				{
					int found = 0;
					for (const Vec2i& landmark : landmarks)
					{
						const int x = landmark.x;
						if (isNear(Vec2i(characterX, characterY), x, landmark.y, distances[0], 640))
							continue;
						bool blocked = false;
						for (const Vec2i& checkpoint : checkpoints)
							blocked = blocked || isNear(checkpoint, x, landmark.y, distances[1], 320);
						for (const Vec2i& loop : loops)
							blocked = blocked || isNear(loop, x, landmark.y, 200, 200);
						if (blocked)
							continue;

						// The ground there, going on to both sides without a pit or a steep slope
						const auto findGround = [](int px, int py)
						{
							for (int y = py; y <= py + 128; y += 4)
							{
								if (isSolid(px, y))
									return y & ~3;
							}
							return -1;
						};
						const int groundY = findGround(x, landmark.y - 8);
						if (groundY < 0)
							continue;
						for (int dx = -96; dx <= 96 && !blocked; dx += 24)
						{
							const int thatY = findGround(x + dx, groundY - 40);
							blocked = (thatY < 0 || std::abs(thatY - groundY) > 36 || thatY <= groundY - 40);
						}
						if (blocked)
							continue;
						for (int height = 104; height >= 80; height -= 8)
						{
							// Also where it sweeps to
							if (!isClearForRedEye(x, groundY - height, groundY) || !isClearForRedEye(x - 48, groundY - height, groundY - 40) || !isClearForRedEye(x + 48, groundY - height, groundY - 40))
								continue;
							++found;
							if (random((uint32)found) == 0)
							{
								outX = x;
								outY = groundY - height;
							}
							break;
						}
					}
					if (found > 0)
					{
						RMX_LOG_INFO("Red Eye: " << found << " good spots in this act, at least " << distances[0] << " pixels away");
						return true;
					}
				}
				return false;
			}

			void placeRedEye()
			{
				gRedEye = RedEye();
				gRedEye.mActive = true;
				gRedEye.mState = EyeState::SCAN;
				gRedEye.mHomeX = gRedEyePostX;
				gRedEye.mHomeY = gRedEyePostY;
				gRedEye.mX = (float)gRedEyePostX;
				gRedEye.mY = (float)gRedEyePostY;
				gRedEye.mDirection = (random(2) == 0) ? -1 : 1;
			}

			void updateRedEye(int characterX, int characterY, int cameraX, int cameraY, int screenWidth)
			{
				RedEye& eye = gRedEye;
				++eye.mAge;
				eye.mLookX = characterX;
				if (eye.mState == EyeState::LEAVE)
				{
					// Boss fight: it rises out of the way
					eye.mBeamGrowth = std::max(eye.mBeamGrowth - 1, 0);
					eye.mY -= 3.0f;
					if (eye.mY < cameraY - 64)
						eye.mActive = false;
					return;
				}
				// Hovering at its post, bobbing gently
				const float hoverY = (float)eye.mHomeY + std::sin((float)eye.mAge * 0.05f) * 2.0f;
				eye.mY += clamp(hoverY - eye.mY, -1.0f, 1.0f);

				// How far down its laser would reach: until the ground
				const int eyeX = roundToInt(eye.mX);
				const int beamTop = roundToInt(eye.mY) + RED_EYE_NOZZLE;
				eye.mBeamLength = 136;
				eye.mBeamHitsGround = false;
				for (int d = 8; d <= 136; d += 4)
				{
					if (isSolid(eyeX, beamTop + d))
					{
						eye.mBeamLength = d;
						eye.mBeamHitsGround = true;
						break;
					}
				}
				const bool below = (characterY > beamTop) && (characterY < beamTop + eye.mBeamLength + 16);

				if (eye.mState == EyeState::SCAN)
				{
					// Sweeping to and fro around its post
					eye.mX += (float)eye.mDirection * 0.75f;
					if ((eye.mDirection > 0 && eye.mX > eye.mHomeX + RED_EYE_SWEEP) || (eye.mDirection < 0 && eye.mX < eye.mHomeX - RED_EYE_SWEEP))
						eye.mDirection = -eye.mDirection;

					// Right above the character: spotted
					if (std::abs(characterX - eyeX) < 20 && below)
					{
						eye.mState = EyeState::CHARGE;
						eye.mTimer = RED_EYE_CHARGE_FRAMES;
						playSound(SFX_ALARM);
						RMX_LOG_INFO("Red Eye: spotted the character");
					}
				}
				else if (eye.mState == EyeState::REST)
				{
					// Back to its post, then watching again
					eye.mX += clamp((float)eye.mHomeX - eye.mX, -1.0f, 1.0f);
					eye.mBeamGrowth = std::max(eye.mBeamGrowth - 1, 0);
					if (--eye.mTimer <= 0)
						eye.mState = EyeState::SCAN;
				}
				else if (eye.mState == EyeState::CHARGE)
				{
					// The alarm, and its laser charging; then it fires, and the Egg Robos come from both sides
					const int elapsed = RED_EYE_CHARGE_FRAMES - eye.mTimer;
					if (eye.mTimer > 14)		// Then it holds still, so there's a moment to get out of there
					{
						const float ahead = (float)(int16)emu().readMemory16(0xffffb018) / 256.0f * 18.0f;
						eye.mX += clamp((float)characterX + ahead - eye.mX, -RED_EYE_AIM_SPEED, RED_EYE_AIM_SPEED);
						eye.mX = clamp(eye.mX, (float)(eye.mHomeX - RED_EYE_FOLLOW), (float)(eye.mHomeX + RED_EYE_FOLLOW));
					}
					eye.mSpeed = 0.0f;
					if (elapsed > 0 && elapsed % 30 == 0)
						playSound(SFX_ALARM);
					if (--eye.mTimer <= 0)
					{
						eye.mState = EyeState::FIRE;
						eye.mTimer = RED_EYE_FIRE_FRAMES;
						eye.mBeamGrowth = 0;
						eye.mHasFired = true;
						setupGraphics();
						trySpawn(characterX, characterY, cameraX, screenWidth, 1);
						trySpawn(characterX, characterY, cameraX, screenWidth, -1);
						summonMecha();		// And their leader
						RMX_LOG_INFO("Red Eye: firing");
					}
				}
				else if (eye.mState == EyeState::FIRE)
				{
					// The laser comes out, then chases the character
					const int elapsed = RED_EYE_FIRE_FRAMES - eye.mTimer;
					eye.mBeamGrowth = std::min(eye.mBeamGrowth + 1, 8);		// The longest of its 8 laser frames
					if (elapsed % 32 == 0)
						playSound(SFX_RED_EYE_LASER);
					if (elapsed % 30 == 15)
						playSound(SFX_ALARM);
					// It speeds up, and goes too far when they turn around: that's the way to trick it
					const float limit = std::min(1.2f + (float)elapsed * 0.022f, RED_EYE_BEAM_SPEED);
					eye.mSpeed = clamp(eye.mSpeed + ((characterX > eye.mX) ? 0.09f : -0.09f), -limit, limit);
					eye.mX += eye.mSpeed;
					eye.mX = clamp(eye.mX, (float)(eye.mHomeX - RED_EYE_FOLLOW), (float)(eye.mHomeX + RED_EYE_FOLLOW));		// It doesn't leave its post

					const int reach = std::min(eye.mBeamLength, 24 + 16 * eye.mBeamGrowth);
					if (std::abs(characterX - roundToInt(eye.mX)) < 15 && characterY > beamTop && characterY < beamTop + reach + 16 && canBeHurt())
					{
						RMX_LOG_INFO("Red Eye: the laser hit the character");
						hurtCharacter(characterX < eye.mX);
					}
					if (--eye.mTimer <= 0)
					{
						eye.mState = EyeState::REST;
						eye.mTimer = RED_EYE_REST_FRAMES;
					}
				}

				// It can be popped too, if the character gets up there
				if (eye.mBounced > 0)
					--eye.mBounced;
				if (eye.mFlash > 0)
					--eye.mFlash;
				if (eye.mState != EyeState::LEAVE && eye.mFlash == 0 && std::abs(characterX - eyeX) < 40 && std::abs(characterY - roundToInt(eye.mY)) < 40 && isAttacking())
				{
					EmulatorInterface& emulatorInterface = emu();
					const bool unstoppable = (emulatorInterface.readMemory8(0xffffb02b) & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;		// Invincible or super
					if (!eye.mHasFired && !unstoppable)
					{
						// Its armor holds for as long as it hasn't fired: they bounce off, and now it's awake
						if (eye.mBounced == 0)
						{
							eye.mBounced = 20;
							emulatorInterface.writeMemory16(0xffffb018, (characterX < eyeX) ? 0xfd00 : 0x0300);
							emulatorInterface.writeMemory16(0xffffb01a, (characterY < roundToInt(eye.mY)) ? 0xfc00 : 0x0100);
							playSound(SFX_BOSS_HIT);
							RMX_LOG_INFO("Red Eye: the character bounced off its armor");
							if (eye.mState == EyeState::SCAN)
							{
								eye.mState = EyeState::CHARGE;
								eye.mTimer = RED_EYE_CHARGE_FRAMES;
								playSound(SFX_ALARM);
							}
						}
						return;
					}
					if (++eye.mHits < RED_EYE_HITS)
					{
						// The way every boss does it: it flashes, and they're thrown back the way they came
						eye.mFlash = RED_EYE_FLASH_FRAMES;
						if (!unstoppable)
						{
							emulatorInterface.writeMemory16(0xffffb018, (uint16)-(int16)emulatorInterface.readMemory16(0xffffb018));
							emulatorInterface.writeMemory16(0xffffb01a, (uint16)-(int16)emulatorInterface.readMemory16(0xffffb01a));
							emulatorInterface.writeMemory16(0xffffb01c, (uint16)-(int16)emulatorInterface.readMemory16(0xffffb01c));
						}
						playSound(SFX_BOSS_HIT);
						RMX_LOG_INFO("Red Eye: hit " << eye.mHits << " of " << RED_EYE_HITS);
						return;
					}
					Robo asRobo;
					asRobo.mX = eye.mX;
					asRobo.mY = eye.mY;
					pop(asRobo);
					eye.mActive = false;
					gRedEyeGone = true;
					RMX_LOG_INFO("Red Eye: popped");
				}
			}

			void updateLaser(Laser& laser, int characterX, int characterY, int cameraX, int screenWidth)
			{
				laser.mX += laser.mVelocityX;
				laser.mY += laser.mVelocityY;
				const int tipX = roundToInt(laser.mX + laser.mVelocityX * 3.0f);
				const int tipY = roundToInt(laser.mY + laser.mVelocityY * 3.0f);
				if (laser.mX < cameraX - 64 || laser.mX > cameraX + screenWidth + 64 || isWall(tipX, tipY))
				{
					laser.mActive = false;
					return;
				}
				if (std::abs(characterX - laser.mX) < 30 && std::abs(characterY - laser.mY) < 20)
				{
					EmulatorInterface& emulatorInterface = emu();
					if ((emulatorInterface.readMemory8(0xffffb02b) & 0x70) != 0)		// An elemental shield bounces it off
					{
						laser.mActive = false;
						AudioOut::instance().playAudioDirect(SFX_DEFLECT, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
					}
					else if (canBeHurt())
					{
						laser.mActive = false;
						RMX_LOG_INFO("Egg Robo: the laser hit the character");
						hurtCharacter(laser.mDirection < 0);
					}
				}
			}

			void drawPart(int frame, int x, int y, bool flipX, uint16 renderQueue, float angle = 0.0f)
			{
				if (gSpriteKeys[frame] == 0)
					return;
				RenderParts::instance().getSpriteManager().drawCustomSprite(gSpriteKeys[frame], Vec2i(x, y), 0, flipX ? 0x01 : 0x00, renderQueue, Color::WHITE, angle);
			}
		}

		// Everything goes white or black: that's in the palettes
		bool isScreenFading()
		{
			// The first two lines are the character's and the one of the rings and badniks: never all white or all black
			const PaletteBase& palette = RenderParts::instance().getPaletteManager().getMainPalette(0);
			int white = 0, black = 0, count = 0;
			for (int k = 1; k < 0x20; ++k)
			{
				if ((k & 15) == 0)
					continue;
				const uint32 color = palette.getEntry(k);
				const int r = (int)(color & 0xff), g = (int)((color >> 8) & 0xff), b = (int)((color >> 16) & 0xff);
				++count;
				if (std::min(std::min(r, g), b) > 0xd0)
					++white;
				if (std::max(std::max(r, g), b) < 0x28)
					++black;
			}
			return white >= count * 3 / 4 || black >= count * 3 / 4;
		}

		void drawRedEye()
		{
			EmulatorInterface& emulatorInterface = emu();
			const RedEye& eye = gRedEye;
			const int x = roundToInt(eye.mX) - emulatorInterface.readMemory16(0xffffee80);
			const int y = roundToInt(eye.mY) - emulatorInterface.readMemory16(0xffffee84);
			if (x < -64 || x > VideoOut::instance().getScreenWidth() + 64 || y < -64 || y > VideoOut::instance().getScreenHeight() + 160)
				return;		// Not on the screen
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			spriteManager.setCustomSpritePaletteOverride(&gRedEyePalette, &gRedEyePalette);
			// Angry once it spotted the character: flashing between its two anger palettes
			const bool angry = (eye.mState == EyeState::CHARGE || eye.mState == EyeState::FIRE);
			const uint16 atex = !angry ? 0x10 : ((eye.mAge / 4) % 2) ? 0x30 : 0x20;
			const auto draw = [&](int frame, int px, int py, bool flipX, uint16 renderQueue, const Color& tint)
			{
				if (gRedEyeKeys[frame] != 0)
					spriteManager.drawCustomSprite(gRedEyeKeys[frame], Vec2i(px, py), atex, flipX ? 0x01 : 0x00, renderQueue, tint);
			};

			// The laser, coming out of the nozzle a frame at a time like in the boss fight (from behind the body), and splashing on
			// the floor
			if (eye.mBeamGrowth > 0)
			{
				const int needed = clamp((eye.mBeamLength - 24 + 15) / 16, 0, 7);
				const int step = std::min(needed, eye.mBeamGrowth - 1);
				const int beamTop = y + RED_EYE_NOZZLE;
				draw(RED_EYE_FRAME_BEAM + step, x, beamTop + 8 + step * 8, false, 0x9dfe, Color::WHITE);
				if (eye.mBeamHitsGround && step == needed && eye.mState == EyeState::FIRE)
				{
					const int splash = RED_EYE_FRAME_SPLASH + (eye.mAge / 8) % 3;
					const int floorY = beamTop + eye.mBeamLength - 4;
					draw(splash, x - 16, floorY, false, 0x9e06, Color::WHITE);
					draw(splash, x + 16, floorY, true, 0x9e06, Color::WHITE);
				}
			}

			spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
			drawRedEyeAt(x, y, eye.mLookX - roundToInt(eye.mX), eye.mAge, angry, eye.mState == EyeState::CHARGE, eye.mFlash > 0 && (eye.mFlash & 2) != 0);
		}

		void drawRedEyeAt(int x, int y, int lookX, int age, bool angry, bool charging, bool flash)
		{
			if (!gRedEyeReady)
				return;
			EmulatorInterface& emulatorInterface = emu();
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			spriteManager.setCustomSpritePaletteOverride(&gRedEyePalette, &gRedEyePalette);
			const uint16 atex = !angry ? 0x10 : ((age / 4) % 2) ? 0x30 : 0x20;
			const auto draw = [&](int frame, int px, int py, bool flipX, uint16 renderQueue, const Color& tint)
			{
				if (gRedEyeKeys[frame] != 0)
					spriteManager.drawCustomSprite(gRedEyeKeys[frame], Vec2i(px, py), atex, flipX ? 0x01 : 0x00, renderQueue, tint);
			};

			// Its core
			draw(RED_EYE_FRAME_BODY, x, y, false, 0x9e04, flash ? Color(2.5f, 2.5f, 2.5f) : Color::WHITE);

			// The eye, following the character like in the boss fight (the ROM's table of how far it moves, and which frame); dimming
			// for a blink now and then
			const int index = (std::min(std::abs(lookX), 0xa0) >> 3) & 0xfe;
			int eyeOffset = emulatorInterface.readMemory8(0x07edba + index);
			const int eyeFrame = clamp((int)emulatorInterface.readMemory8(0x07edba + index + 1), 2, 5);
			if (lookX < 0)
				eyeOffset = -eyeOffset;
			Color eyeTint = Color::WHITE;
			if (!angry && (age % 180) < 8)
				eyeTint = Color(0.45f, 0.45f, 0.45f, 1.0f);
			draw(eyeFrame, x + eyeOffset, y - 4, lookX < 0, 0x9e05, eyeTint);

			// Charging: the glow at the nozzle, blinking
			if (charging && (age & 1))
				draw(RED_EYE_FRAME_GLOW, x, y + 30, false, 0x9e06, Color::WHITE);
			spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
		}

		bool prepareRedEye()
		{
			return setupNextRedEyeSprite(NUM_RED_EYE_BODY_SPRITES);
		}

		bool isMechaThere()
		{
			return gMecha.mActive && gMecha.mState != MechaState::LEAVE;
		}

		uint64 createKosinskiSprite(uint32 artAddress, uint32 mappingsAddress, int frame)
		{
			return setupSprite(artAddress, mappingsAddress, frame);
		}

		uint64 createDplcSprite(uint32 artAddress, uint32 dplcAddress, uint32 mappingsAddress, int frame)
		{
			return setupDplcSprite(artAddress, dplcAddress, mappingsAddress, frame);
		}

		void clear()
		{
			for (Robo& robo : gRobos)
				robo.mActive = false;
			for (Laser& laser : gLasers)
				laser.mActive = false;
			gRedEye.mActive = false;
			gRedEyeGone = false;
			gRedEyePostAct = 0xffff;		// Another spot, away from where the character comes back
			gRedEyeHasPost = false;
			gMecha.mActive = false;
			gMechaBeaten = false;
			gMechaPending = 0;
			gMechaReturn = MECHA_DOOM_FIRST;
			gPathCount = 0;
			gHasFrameNumber = false;
			gActFrames = 0;
		}

		void onControls(bool allowed)
		{
			EmulatorInterface& emulatorInterface = emu();
			// In the Chaos Challenge only if they're part of it, and then lots of them
			const int setting = n3ds::chaosmode::isRunning() ? (n3ds::chaosmode::wantsEggRobos() ? 4 : 0) : n3ds::features::isOn(n3ds::features::Feature::EXTRAS) ? n3ds::challenges::getEggRoboSetting() : 0;
			const bool onlyMecha = n3ds::chaosmode::wantsMecha();
			const bool levelRunning = (emulatorInterface.readMemory8(0xfffff600) == 0x0c) && ((int8)emulatorInterface.readMemory8(0xfffff711) > 0);	// global.level_started
			const uint16 zoneAct = emulatorInterface.readMemory16(0xfffffe10);
			if (!allowed || !levelRunning || zoneAct != gZoneAct || (setting <= 0 && !onlyMecha))
			{
				if (gHasFrameNumber || gActFrames > 0)
					clear();
				gZoneAct = zoneAct;
				gSpawnTimer = -1;
				return;
			}

			// Only with new frames of the game, and not in cutscenes or while the character is out of the game
			const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);		// level.framecounter
			const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
			gHasFrameNumber = true;
			gFrameNumber = frameNumber;
			if (!newFrame || (int8)emulatorInterface.readMemory8(0xfffff7ca) != 0)		// player1.control_override
				return;
			if (emulatorInterface.readMemory8(0xffffb005) >= 0x06)		// char.base_state: died
			{
				clear();
				gHasFrameNumber = true;
				return;
			}
			++gActFrames;

			const int characterX = emulatorInterface.readMemory16(0xffffb010);
			const int characterY = emulatorInterface.readMemory16(0xffffb014);
			PathPoint& pathPoint = gPath[gPathCount % MECHA_PATH_SIZE];		// The character's way, for Mecha Sonic to follow
			pathPoint.mX = (int16)characterX;
			pathPoint.mY = (int16)characterY;
			{
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const int8 rotation = (int8)emulatorInterface.readMemory8(0xffffb026);
				pathPoint.mStandingY = (int16)(characterY + emulatorInterface.readMemory8(0xffffb01e) - 0x13);		// char.radius.y, and Sonic's when standing
				pathPoint.mCanStand = (flags & 0x0a) == 0 && std::abs((int)rotation) <= 0x20 && emulatorInterface.readMemory8(0xffffb02e) == 0 && emulatorInterface.readMemory8(0xfffff7c6) == 0;		// Not with the gravity reversed
			}
			++gPathCount;
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int cameraY = emulatorInterface.readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const int screenHeight = VideoOut::instance().getScreenHeight();
			const bool bossFight = n3ds::isBossFight();

			if (onlyMecha)
			{
				const bool timeRuns = emulatorInterface.readMemory8(0xfffffe1e) != 0;		// hud.dirty.timer: not at the end of the act
				if (bossFight || !timeRuns)
				{
					gMechaPending = 0;
					gMechaReturn = std::max(gMechaReturn, 6 * 60);
					if (gMecha.mActive)
						leaveMecha();
				}
				else if (!gMecha.mActive && gMechaPending == 0 && !n3ds::fairplay::isWaiting() && --gMechaReturn <= 0)
				{
					gMechaBeaten = false;
					summonMecha();
					gMechaReturn = MECHA_DOOM_MIN_AWAY + (int)random(MECHA_DOOM_MAX_AWAY - MECHA_DOOM_MIN_AWAY);
				}
				if (gMechaPending > 0)
				{
					tryMechaArrival(cameraY);
					if (gMechaPending == 0 && !gMecha.mActive)
						gMechaReturn = 60;		// Nobody moved: he'll be back in a moment
				}
				if (gMecha.mActive)
					updateMecha(characterX, characterY, cameraX, cameraY, screenWidth);
				return;
			}

			// Now and then, a new one (never in boss fights, nor in the first seconds of an act)
			static const int MIN_SECONDS[5] = { 0, 90, 45, 20, 6 };
			static const int MAX_SECONDS[5] = { 0, 150, 75, 35, 12 };
			const int index = clamp(setting, 1, 4);
			if (gSpawnTimer < 0)
				gSpawnTimer = (MIN_SECONDS[index] + (int)random((uint32)(MAX_SECONDS[index] - MIN_SECONDS[index]))) * 60;
			if (gSpawnTimer > 0)
				--gSpawnTimer;
			if (gSpawnTimer == 0 && !bossFight && gActFrames > 10 * 60)
			{
				setupGraphics();
				if (trySpawn(characterX, characterY, cameraX, screenWidth))
					gSpawnTimer = -1;
				else
					gSpawnTimer = 3 * 60;		// No room right now: try again in a moment
			}

			for (Robo& robo : gRobos)
			{
				if (robo.mActive)
				{
					if (bossFight && robo.mState != State::LEAVE)
						robo.mState = State::LEAVE;
					updateRobo(robo, characterX, characterY, cameraX, cameraY, screenWidth, screenHeight);
				}
			}
			for (Laser& laser : gLasers)
			{
				if (laser.mActive)
					updateLaser(laser, characterX, characterY, cameraX, screenWidth);
			}
			if (gMechaPending > 0 && !bossFight)
				tryMechaArrival(cameraY);
			if (gMecha.mActive)
			{
				if (bossFight)
					leaveMecha();
				updateMecha(characterX, characterY, cameraX, cameraY, screenWidth);
			}
			// Red Eye at its post in this act (looked for once the act's objects are there)
			if (gRedEyePostAct != zoneAct && gActFrames > 2)
			{
				gRedEyePostAct = zoneAct;
				gRedEyeHasPost = findRedEyePost(characterX, characterY, gRedEyePostX, gRedEyePostY);
				if (gRedEyeHasPost)
				{
					RMX_LOG_INFO("Red Eye: its post in this act is at " << gRedEyePostX << ", " << gRedEyePostY);
				}
				else
				{
					RMX_LOG_INFO("Red Eye: no post in this act");
				}
			}
			if (gRedEyeHasPost && !gRedEyeGone && !gRedEye.mActive && !bossFight)
			{
				setupRedEyeGraphics();
				placeRedEye();
			}
			if (gRedEye.mActive)
			{
				if (bossFight && gRedEye.mState != EyeState::LEAVE)
					gRedEye.mState = EyeState::LEAVE;
				// It only watches with the character close by (and keeps its state otherwise)
				const bool awake = (gRedEye.mState == EyeState::LEAVE) ||
								   (std::abs(characterX - gRedEye.mHomeX) < RED_EYE_AWAKE_X && std::abs(characterY - gRedEye.mHomeY) < RED_EYE_AWAKE_Y);
				if (awake)
					updateRedEye(characterX, characterY, cameraX, cameraY, screenWidth);
			}
		}

		void onPostFrame()
		{
			bool any = false;
			for (const Robo& robo : gRobos)
				any = any || robo.mActive;
			for (const Laser& laser : gLasers)
				any = any || laser.mActive;
			EmulatorInterface& emulatorInterface = emu();
			if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || isScreenFading())
				return;			// Their colors don't fade with everything else's: off to a special stage, for example
			if (gRedEye.mActive && gRedEyeReady)
				drawRedEye();
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int cameraY = emulatorInterface.readMemory16(0xffffee84);
			if (gMecha.mActive && gMechaReady)
				drawMecha(cameraX, cameraY);
			if (!any || !gPaletteReady)
				return;

			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			spriteManager.setCustomSpritePaletteOverride(&gPalette, &gPalette);

			for (const Robo& robo : gRobos)
			{
				if (!robo.mActive)
					continue;
				const int x = roundToInt(robo.mX) - cameraX;
				const int y = roundToInt(robo.mY) - cameraY;
				const bool flip = (robo.mFacing > 0);		// The ROM's Egg Robo faces left
				const int mirror = flip ? -1 : 1;
				const bool moving = (robo.mState == State::FLY_IN || robo.mState == State::LEAVE || std::abs(robo.mVelocityX) > 1.5f);
				const int legsFrame = FRAME_LEGS + (robo.mAge / 8) % 3;
				drawPart(legsFrame, x - 12 * mirror, y + 28, flip, 0x9e00);
				drawPart((moving && (robo.mAge & 2)) ? FRAME_BODY_FLAME : FRAME_BODY, x, y, flip, 0x9e01);
				drawPart(FRAME_ARM, x - 28 * mirror, y - 4, flip, 0x9e02);
				if (robo.mState == State::CHARGE && (robo.mTimer & 1))
					drawPart(FRAME_LASER, x - 39 * mirror, y - 8, flip, 0x9e03);		// The laser blinking at the gun, charging
			}
			for (const Laser& laser : gLasers)
			{
				if (laser.mActive)
				{
					// Tilted the way it flies (the ROM's laser points left)
					const float angle = (laser.mDirection > 0) ? std::atan2(laser.mVelocityY, laser.mVelocityX) : -std::atan2(laser.mVelocityY, -laser.mVelocityX);
					drawPart(FRAME_LASER, roundToInt(laser.mX) - cameraX, roundToInt(laser.mY) - cameraY, laser.mDirection > 0, 0x9e03, angle);
				}
			}
			spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
		}

		bool isCharacterAttacking()		{ return isAttacking(); }
		bool canCharacterBeHurt()		{ return canBeHurt(); }
		void popBadnik(int x, int y)	{ popAt(x, y); }
	}
}

#endif
