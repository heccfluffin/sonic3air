/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Doom challenge (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSDoom.h"
#include "sonic3air/data/N3DSBossGuests.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSEscapeZone.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSTitleCard.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/platform/3ds/N3DSEscapeMaps.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/SpriteManager.h"
#include "oxygen/rendering/parts/palette/Palette.h"
#include "oxygen/rendering/software/SoftwareRenderer.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace doom
	{
		namespace
		{
			using chaos::Modifier;

			// ----- Timing (in frames of the game) -----

			// The first start of the act: the music dies, alarm and WARNING, a crash, DOOM, Big Arms' theme, then the rules. Any other try
			// gets a short version.
			const int CRASH_FRAME = 230;
			const int RULES_FRAME = 330;
			const int ATTACKS_FRAME = 640;
			const int SHORT_CRASH_FRAME = 70;
			const int SHORT_ATTACKS_FRAME = 270;
			const int START_RINGS = 20;

			const int PAUSE_FIRST = 210;			// Between two attacks, shorter every time...
			const int PAUSE_LEAST = 100;
			const int PAUSE_LESS = 12;
			const int PAUSE_WITH_MECHA = 90;		// ...and longer while Mecha Sonic is there
			const int PAUSE_AFTER_HIT = 240;
			const int SURVIVED_RINGS = 10;			// For each attack without getting hurt by anything

			const int RAY_AIM_FRAMES[4] = { 90, 72, 60, 50 };		// It gets the hang of it
			const int RAY_LOCK_FRAMES = 45;
			const int RAY_LOCK_FRAMES_UNDERWATER = 75;
			const int RAY_FIRE_FRAMES = 34;
			const int RAY_SHOTS = 4;
			const float RAY_DRAG_SPEED = 0.6f;		// The beam goes after them while it's there: slower than anybody runs, but nobody should stop next to it
			const int RAY_FUNNEL = 24;				// Pixels from the nozzle until the beam is all open
			const int RAY_WIDTH = 60;
			const int RAY_LOCK_FRAMES_SHORT = 28;
			const float RAY_LEAD = 170.0f;			// It aims this far ahead of them at most, so they can see where. Who's faster than running outruns it
			const float RED_EYE_Y = 32.0f;			// Where on the screen Red Eye hovers, who fires it...
			const float RED_EYE_AIM_Y = 46.0f;		// ...and while it aims, low enough to be jumped into
			const int RED_EYE_KNOCKED_FRAMES = 95;
			const int METEOR_FRAMES = 6 * 60;
			const int GHOST_FRAMES = 8 * 60;
			const int THIRD_GHOST_AFTER = 5;		// Attacks. Until then there are only two of them
			const int QUAKE_SHOCKS = 3;
			const int QUAKE_PERIOD = 150;
			const int QUAKE_SHOCK_FRAME = 80;		// Of each period
			const int QUAKE_WARNING_FRAME = 32;
			const int GLITCH_WARNING_FRAMES = 60;
			const int GLITCH_FRAMES = 5 * 60;
			const int TAX_FRAMES = 9 * 60;
			const int TAX_EVERY = 13;
			const int CHASE_WARNING_FRAMES = 50;
			const int CHASE_FRAMES = 11 * 60;

			const int ESCAPE_FRAMES = 80 * 60;
			const int WALL_START = 6 * 60;			// The explosions start to follow; they reach the end when the time is up

			// The second half of the escape: flames out of the floor, and the Death Egg's guns
			const int JET_EVERY = 80;
			const int JET_EVERY_HURRY = 56;
			const int JET_WARNING_FRAMES = 56;
			const int JET_FRAMES = 55;
			const int JET_FADE_FRAMES = 10;
			const float JET_HEIGHT = 68.0f;
			const int MELTDOWN_RAY_EVERY = 8 * 60;

			const uint8 MUSIC_BIG_ARMS = 0x30;
			const uint8 MUSIC_DOOMSDAY = 0x1a;

			const uint8 SFX_ALARM = 0x86;
			const uint8 SFX_CRASH = 0x96;
			const uint8 SFX_RUMBLE = 0x59;
			const uint8 SFX_RAY_LOCK = 0xab;
			const uint8 SFX_RAY_FIRE = 0xc4;
			const uint8 SFX_FALL = 0x51;
			const uint8 SFX_FLAMES = 0x43;
			const uint8 SFX_POP = 0x3d;
			const uint8 SFX_GHOSTS = 0x92;
			const uint8 SFX_GHOSTS_GONE = 0x8a;
			const uint8 SFX_GLITCH = 0x41;
			const uint8 SFX_RING = 0x33;
			const uint8 SFX_RINGS_LOST = 0xb9;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_EXPLOSION = 0xb4;

			// ----- What's in the shared picture (its left side has the rules, see chaosmode) -----

			const Recti DOOM_RECT(244, 0, 74, 20);
			const Recti WARNING_RECT(318, 0, 112, 20);
			const int DIGIT_WIDTH = 20;
			const int DIGIT_HEIGHT = 20;
			const Recti DIGITS_RECT(244, 28, DIGIT_WIDTH * 11, DIGIT_HEIGHT);
			const int STRIPES_PERIOD = 32;
			const Recti STRIPES_RECT(244, 52, 256, 12);
			const Recti GLOW_TOP_RECT(244, 68, 4, 40);
			const Recti GLOW_BOTTOM_RECT(250, 68, 4, 40);
			const Recti FIRE_EDGE_RECT(256, 68, 64, 4);
			const Recti BEAM_RECT(256, 76, 64, 4);
			const Recti EMBER_RECT(256, 84, 8, 8);
			const Recti GOLD_RECT(268, 84, 8, 8);
			const Recti WHITE_RECT(282, 86, 2, 2);
			const Recti RED_RECT(290, 86, 2, 2);
			const Recti FIRE_RECT(298, 86, 2, 2);

			enum class Message { NONE = -1, DEATH_RAY = 0, METEORS, GHOSTS, JUMP, GLITCH, RING_TAX, MECHA, ESCAPE, GET_OUT, TOO_LATE, MADE_IT, NOT_OVER, SUPER, BAD_COMPANY, MELTDOWN, _NUM };
			const char* const MESSAGES[(size_t)Message::_NUM] = { "DEATH RAY", "METEORS", "GHOSTS", "JUMP", "GLITCH", "RING TAX", "MECHA SONIC", "ESCAPE", "GET OUT", "TOO LATE", "YOU MADE IT", "NOT OVER YET", "SUPER", "BAD COMPANY", "MELTDOWN" };

			// Packed by hand, by their widths
			const Recti MESSAGE_RECTS[(size_t)Message::_NUM] =
			{
				Recti(244, 112, 148, 20), Recti(244, 132, 122, 20), Recti(368, 132, 104, 20), Recti(432, 0, 72, 20),		// DEATH RAY, METEORS, GHOSTS, JUMP
				Recti(414, 152, 92, 20), Recti(392, 112, 120, 20), Recti(244, 152, 168, 20), Recti(406, 192, 106, 20),		// GLITCH, RING TAX, MECHA SONIC, ESCAPE
				Recti(376, 172, 114, 20), Recti(244, 172, 130, 20), Recti(244, 192, 161, 20), Recti(244, 212, 186, 20),		// GET OUT, TOO LATE, YOU MADE IT, NOT OVER YET
				Recti(431, 212, 81, 20), Recti(326, 72, 186, 20), Recti(244, 233, 186, 20)		// SUPER, BAD COMPANY, MELTDOWN
			};
			inline const Recti& getMessageRect(Message message)  { return MESSAGE_RECTS[(size_t)message]; }

			// ----- State -----

			enum class Attack { NONE = -1, DEATH_RAY = 0, METEORS, GHOSTS, QUAKES, GLITCH, RING_TAX, BAD_COMPANY, _NUM };
			const int NUM_ATTACKS = (int)Attack::_NUM;

			struct World
			{
				int mX = 0, mY = 0;				// The character
				int mVelocityX = 0;				// In 1/256 pixels
				int mCameraX = 0, mCameraY = 0;
				int mWidth = 0, mHeight = 0;	// Of the picture
				bool mFree = false;				// In the normal state, and not held by anything
				bool mInAir = false;
				bool mUnderwater = false;
				bool mLookingLeft = false;
				bool mUnbeatable = false;		// Blinking, invincible or super
				bool mAttacking = false;		// Rolling or something like it
				int mRings = 0;
			};

			struct Rock
			{
				bool mActive = false;
				float mX = 0.0f, mY = 0.0f;
				float mVelocityX = 0.0f, mVelocityY = 0.0f;
				bool mIsMeteor = false;			// From the sky and on fire, or else shaken loose from the ceiling
				int mFrame = 0;					// Which sprite
				int mRadius = 12;
				int mWait = 0;					// The warning before it falls
				int mAge = 0;
			};

			struct Ghost
			{
				bool mActive = false;
				float mX = 0.0f, mY = 0.0f;
				float mFear = 0.0f;				// 1 while being looked at
				bool mOnRight = false;
				int mAge = 0;
				int mPuff = 0;					// Frames since it was sent off
			};

			struct Ray
			{
				bool mActive = false;
				float mX = 0.0f;
				int mTimer = 0;					// Counts through aiming, locked and firing
				int mShots = 0;
				int mShot = 0;					// Which one it is
				bool mLeading = false;			// Aims at where the character is going
				int mLockFrames = 0;			// How long it's locked before firing
				int mKnocked = 0;				// Red Eye was hit: frames until it's back, without this shot
			};

			// Red Eye, the Death Egg's first boss: hovers at the top of the screen, right where the death ray comes from
			struct RedEye
			{
				bool mActive = false;
				float mX = 0.0f;				// In the act...
				float mY = 0.0f;				// ...and on the screen
				float mVelocityX = 0.0f, mVelocityY = 0.0f;		// After a hit
				int mAge = 0;
			};

			struct Taxman
			{
				bool mActive = false;
				float mX = 0.0f, mY = 0.0f;
				int mAge = 0;
				int mTaken = 0;
				int mHurt = 0;
				bool mLeaving = false;
			};

			struct Jet
			{
				bool mActive = false;
				int mX = 0;
				int mGround = 0;
				int mAge = 0;
			};

			const int MAX_JETS = 4;
			const int MAX_ROCKS = 14;
			const int MAX_GHOSTS = 3;
			const int MAX_EMBERS = 14;
			const int MAX_RING_SPARKS = 5;

			bool gRunning = false;
			bool gEscape = false;
			bool gActBeaten = false;
			chaos::Daily gToday;
			bool gFirstTry = true;
			bool gShortIntro = false;
			int gFrames = 0;
			int gAnimation = 0;				// Always going on
			World gWorld;

			Attack gDeck[NUM_ATTACKS];
			int gDeckSize = 0;
			int gDeckPosition = 0;
			Attack gAttack = Attack::NONE;
			int gAttackTime = 0;
			int gAttacksDone = 0;
			int gPause = 0;
			bool gMechaWasThere = false;
			bool gWasHurt = false;			// In the last frame
			bool gHurtInAttack = false;		// Since the attack started

			Rock gRocks[MAX_ROCKS];
			Ghost gGhosts[MAX_GHOSTS];
			Ray gRay;
			RedEye gRedEye;
			Taxman gTaxman;
			bossguests::Guest gChaser;
			int gNextChaser = 0;
			int gGlitchCount = 0;
			bool gFlipX = false;
			bool gFlipY = false;
			float gGlitchTint = 0.0f;

			float gShake = 0.0f;			// In pixels, calming down by itself
			float gFlash = 0.0f;			// White
			float gSky = 0.0f;				// How dark red it is
			float gSkyShown = 1.0f;			// Less of that on the background plane while it's no sky at all, see "isBackgroundGround"
			int gLightning = 0;				// Frames of the sky lighting up
			int gNextLightning = 600;
			Message gMessage = Message::NONE;
			int gMessageFrames = 0;
			int gMessageLength = 0;

			bool gMusicChanged = false;
			bool gKeepsMusic = false;		// The act's own song is wild enough
			uint8 gOriginalMusic = 0;

			int gEscapeTime = 0;			// Since the character is under control
			float gWallX = 0.0f;
			int gMeltdownTime = 0;			// Since they were halfway through
			Jet gJets[MAX_JETS];
			int gEscapedFrames = 0;			// Since the end was reached

			struct RockSprite { uint8 mFrame; uint8 mRadius; };
			const RockSprite ROCK_SPRITES[] = { { 0x26, 13 }, { 0x27, 19 }, { 0x29, 11 }, { 0x2a, 11 }, { 0x2b, 11 }, { 0x2c, 11 } };		// Two burning asteroids, four chunks
			const int NUM_ROCK_SPRITES = (int)(sizeof(ROCK_SPRITES) / sizeof(ROCK_SPRITES[0]));
			const int NUM_GHOST_FRAMES = 18;
			uint64 gRockKeys[NUM_ROCK_SPRITES] = { 0 };
			uint64 gGhostKeys[NUM_GHOST_FRAMES] = { 0 };
			PaletteBase gRockPalette;
			PaletteBase gGhostPalette;
			bool gHasPalettes = false;
			int gSpritesReady = 0;

			// ----- Helpers -----

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			inline int randomBetween(int minimum, int maximum)  { return minimum + (int)random((uint32)(maximum - minimum + 1)); }

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			// Runs one of the game's script functions now, between frames; the game's registers are put back afterwards
			void callGameScript(const char* functionName)
			{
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

			void setRings(int rings)
			{
				gWorld.mRings = rings;
				emu().writeMemory16(0xfffffe20, (uint16)rings);								// ring_counter
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
			}

			void readWorld()
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const uint8 bonus = emulatorInterface.readMemory8(0xffffb02b);
				const uint8 animation = emulatorInterface.readMemory8(0xffffb020);
				const uint8 character = emulatorInterface.readMemory8(0xffffb038);
				gWorld.mX = emulatorInterface.readMemory16(0xffffb010);
				gWorld.mY = emulatorInterface.readMemory16(0xffffb014);
				gWorld.mVelocityX = (int16)emulatorInterface.readMemory16(0xffffb018);
				gWorld.mCameraX = emulatorInterface.readMemory16(0xffffee80);
				gWorld.mCameraY = emulatorInterface.readMemory16(0xffffee84);
				gWorld.mWidth = VideoOut::instance().getScreenWidth();
				gWorld.mHeight = VideoOut::instance().getScreenHeight();
				gWorld.mFree = emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xffffb02e) == 0;
				gWorld.mInAir = (flags & 0x02) != 0;
				gWorld.mUnderwater = (flags & 0x40) != 0;
				gWorld.mLookingLeft = (flags & 0x01) != 0;
				gWorld.mUnbeatable = emulatorInterface.readMemory8(0xffffb034) != 0 || (bonus & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;
				gWorld.mAttacking = animation == 0x02 || animation == 0x03 || emulatorInterface.readMemory8(0xffffb03d) != 0 || (emulatorInterface.readMemory8(0xffffb02f) == 1 && character != 1) ||
									(bonus & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;
				gWorld.mRings = emulatorInterface.readMemory16(0xfffffe20);
			}

			bool hurt(bool fromRight, const char* what)
			{
				if (!gWorld.mFree || gWorld.mUnbeatable || fairplay::isInLoop())
					return false;
				RMX_LOG_INFO("Doom: hit by " << what);
				robotnikraid::hurtCharacter(fromRight);
				gWorld.mFree = false;		// Only one hit in a frame
				gPause = std::max(gPause, PAUSE_AFTER_HIT);
				return true;
			}

			inline void shake(float strength)  { gShake = std::max(gShake, strength); }

			void showMessage(Message message, int frames)
			{
				gMessage = message;
				gMessageFrames = 0;
				gMessageLength = frames;
			}

			inline bool isUnderSky(int x, int y)
			{
				// Nothing solid from there up to the top of the screen
				for (; y > gWorld.mCameraY; y -= 16)
				{
					if (robotnikraid::isSolid(x, y))
						return false;
				}
				return true;
			}

			// ----- Sprites from the ROM, one each frame so nothing stutters -----

			void preparePalettes()
			{
				// The asteroids from The Doomsday Zone in their own colors; the ghosts from Sandopolis as dark shapes with glowing eyes
				static const uint8 LEVELS[8] = { 0x00, 0x24, 0x49, 0x6d, 0x92, 0xb6, 0xdb, 0xff };
				uint32 colors[16] = { 0 };
				for (int k = 1; k < 16; ++k)
				{
					const uint16 md = emu().readMemory16(0x0a997c + k * 2);
					colors[k] = 0xff000000 | ((uint32)LEVELS[(md >> 9) & 7] << 16) | ((uint32)LEVELS[(md >> 5) & 7] << 8) | (uint32)LEVELS[(md >> 1) & 7];
				}
				gRockPalette.initPalette(0x5ad0d001u, 16, BitFlagSet<PaletteBase::Properties>(), "n3ds_doom_rocks");
				gRockPalette.writeRawColors(colors, 16);
				for (int k = 1; k < 16; ++k)
				{
					const uint32 light = (uint32)(k * 17);
					colors[k] = 0xff000000 | (std::min(light + 40, 255u) << 16) | (std::min(light * 9 / 10 + 14, 255u) << 8) | (light * 8 / 10 + 14);
				}
				colors[14] = 0xff2038ff;
				colors[15] = 0xff5080ff;
				gGhostPalette.initPalette(0x5ad0d002u, 16, BitFlagSet<PaletteBase::Properties>(), "n3ds_doom_ghosts");
				gGhostPalette.writeRawColors(colors, 16);
				gHasPalettes = true;
			}

			void prepareNextSprite()
			{
				if (!gHasPalettes)
					preparePalettes();
				if (gSpritesReady > 0 && !SpriteCollection::instance().hasSprite(gRockKeys[0]))
					gSpritesReady = 0;		// The sprites were cleared, e.g. as other mods got loaded
				if (gSpritesReady < NUM_ROCK_SPRITES)
					gRockKeys[gSpritesReady] = eggrobos::createKosinskiSprite(0x18322a, 0x0832e2, ROCK_SPRITES[gSpritesReady].mFrame);
				else if (gSpritesReady < NUM_ROCK_SPRITES + NUM_GHOST_FRAMES)
					gGhostKeys[gSpritesReady - NUM_ROCK_SPRITES] = eggrobos::createDplcSprite(0x16b4bc, 0x08f6dc, 0x1872b6, gSpritesReady - NUM_ROCK_SPRITES);
				else
				{
					for (int k = 0; k < (int)bossguests::Kind::_NUM && gToday.has(Modifier::BAD_COMPANY); ++k)
					{
						if (bossguests::prepare((bossguests::Kind)k))
							return;
					}
					if (!eggrobos::prepareRedEye())
						robotnikraid::prepareRobotnik();
					return;
				}
				++gSpritesReady;
			}

			// ----- Falling rocks and meteors -----

			void dropRock(int x, bool big)
			{
				for (Rock& rock : gRocks)
				{
					if (rock.mActive)
						continue;
					rock = Rock();
					rock.mActive = true;
					rock.mX = (float)x;
					rock.mIsMeteor = isUnderSky(x, gWorld.mY - 24);
					if (rock.mIsMeteor)
					{
						rock.mFrame = big ? 1 : 0;
						rock.mWait = 34;
						rock.mVelocityX = (random(2) == 0) ? -0.7f : 0.7f;
						rock.mVelocityY = 3.2f;
						rock.mX -= rock.mVelocityX * (float)(gWorld.mY - gWorld.mCameraY) / 4.0f;		// Comes down about there
						rock.mY = (float)(gWorld.mCameraY - 30);
					}
					else
					{
						// Loose at the ceiling: it trembles for a moment
						int y = gWorld.mY - 24;
						while (y > gWorld.mCameraY - 16 && !robotnikraid::isSolid(x, y))
							y -= 8;
						rock.mFrame = 2 + (int)random(4);
						rock.mWait = 30;
						rock.mY = (float)(y + 10);
						rock.mVelocityY = 0.5f;
					}
					rock.mRadius = ROCK_SPRITES[rock.mFrame].mRadius;
					return;
				}
			}

			void dropRockNearCharacter(bool canHitAtOnce)
			{
				// Around the way the character is going; now and then right where they'll be
				const int ahead = gWorld.mVelocityX * 40 / 256;
				int x = gWorld.mX + ahead;
				if (!canHitAtOnce || random(3) != 0)
					x += ((random(2) == 0) ? -1 : 1) * randomBetween(40, 170);
				dropRock(clamp(x, 16, 0x7fff), random(4) == 0);
			}

			void updateRocks()
			{
				for (Rock& rock : gRocks)
				{
					if (!rock.mActive)
						continue;
					++rock.mAge;
					if (rock.mWait > 0)
					{
						if (rock.mIsMeteor)
							rock.mY = (float)(gWorld.mCameraY - 30);
						if (--rock.mWait == 0 && rock.mIsMeteor)
							playSound(SFX_FALL);
						continue;
					}
					rock.mX += rock.mVelocityX;
					rock.mY += rock.mVelocityY;
					rock.mVelocityY = std::min(rock.mVelocityY + (rock.mIsMeteor ? 0.06f : 0.16f), 6.0f);

					const int x = roundToInt(rock.mX);
					const int y = roundToInt(rock.mY);
					if (y > gWorld.mCameraY + gWorld.mHeight + 60 || std::abs(x - gWorld.mX) > 600)
					{
						rock.mActive = false;
						continue;
					}
					if (rock.mAge > 40 && y > gWorld.mCameraY && robotnikraid::isSolid(x, y + rock.mRadius))
					{
						if (x > gWorld.mCameraX - 20 && x < gWorld.mCameraX + gWorld.mWidth + 20)
						{
							robotnikraid::spawnExplosion(x, y);
							if (rock.mIsMeteor)
								shake(1.5f);
						}
						rock.mActive = false;
						continue;
					}
					const int dx = x - gWorld.mX;
					const int dy = y - gWorld.mY;
					if (gWorld.mFree && std::abs(dx) < rock.mRadius + 9 && std::abs(dy) < rock.mRadius + 14)
					{
						if (gWorld.mAttacking)
						{
							// Smashed
							robotnikraid::spawnExplosion(x, y);
							playSound(SFX_POP);
							rock.mActive = false;
							if (gWorld.mInAir && dy > 0 && (int16)emu().readMemory16(0xffffb01a) > 0)
								emu().writeMemory16(0xffffb01a, (uint16)(int16)-0x300);
						}
						else if (hurt(dx > 0, rock.mIsMeteor ? "a meteor" : "a rock"))
						{
							robotnikraid::spawnExplosion(x, y);
							rock.mActive = false;
						}
					}
				}
			}

			bool updateMeteors()
			{
				if (gAttackTime == 1)
					showMessage(Message::METEORS, 90);
				if (gAttackTime > 30 && gAttackTime < METEOR_FRAMES - 60 && (gAttackTime % 26) == 0)
					dropRockNearCharacter(true);
				return gAttackTime < METEOR_FRAMES;
			}

			// ----- The death ray -----

			inline int getRayAimFrames()   { return RAY_AIM_FRAMES[std::min(gRay.mShot, 3)]; }
			inline int getRayLockFrames()  { return (gRay.mLockFrames > 0) ? gRay.mLockFrames : gWorld.mUnderwater ? RAY_LOCK_FRAMES_UNDERWATER : RAY_LOCK_FRAMES; }

			void startRay(int shots)
			{
				gRay = Ray();
				gRay.mActive = true;
				gRay.mShots = shots;
				gRay.mX = (float)(gWorld.mX + ((random(2) == 0) ? -160 : 160));
			}

			void endShot()
			{
				const bool leading = !gRay.mLeading;
				const float x = clamp(gRay.mX, (float)(gWorld.mX - 220), (float)(gWorld.mX + 220));
				const int shots = gRay.mShots - 1;
				const int shot = gRay.mShot + 1;
				gRay = Ray();
				if (shots > 0)
				{
					gRay.mActive = true;
					gRay.mShots = shots;
					gRay.mShot = shot;
					gRay.mX = x;
					gRay.mLeading = leading;
				}
			}

			// Jumping or rolling into Red Eye doesn't break it, but it goes flying, and there's no beam this time
			bool knockRedEye()
			{
				if (!gRedEye.mActive || !gWorld.mFree || !gWorld.mAttacking)
					return false;
				const float dx = gRedEye.mX - (float)gWorld.mX;
				const float dy = gRedEye.mY - (float)(gWorld.mY - gWorld.mCameraY);
				if (std::fabs(dx) > 36.0f || dy < -46.0f || dy > 38.0f)
					return false;
				gRay.mKnocked = RED_EYE_KNOCKED_FRAMES;
				gRedEye.mVelocityX = clamp(dx * 0.2f + (float)gWorld.mVelocityX / 256.0f, -8.0f, 8.0f);
				if (std::fabs(gRedEye.mVelocityX) < 4.0f)
					gRedEye.mVelocityX = (dx < 0.0f) ? -4.0f : 4.0f;
				gRedEye.mVelocityY = (dy < 0.0f) ? -5.0f : 3.0f;
				if (gWorld.mInAir)
				{
					const int speed = (int16)emu().readMemory16(0xffffb01a);
					emu().writeMemory16(0xffffb01a, (uint16)(int16)((dy < 0.0f) ? std::max(speed, 0x100) : std::min(speed, -0x400)));
				}
				playSound(SFX_HIT);
				shake(2.5f);
				RMX_LOG_INFO("Doom: Red Eye was knocked away");
				return true;
			}

			void updateRay()
			{
				if (!gRay.mActive)
					return;
				if (gRay.mKnocked > 0)
				{
					if (--gRay.mKnocked == 0)
						endShot();
					return;
				}
				if (knockRedEye())
					return;
				++gRay.mTimer;
				const int lockFrames = getRayLockFrames();
				const int aimFrames = getRayAimFrames();
				if (gRay.mTimer <= aimFrames)
				{
					const float speed = (float)gWorld.mVelocityX / 256.0f;
					const float lead = gRay.mLeading ? clamp(speed * (float)lockFrames, -RAY_LEAD, RAY_LEAD) : 0.0f;
					if (gRay.mLeading)
						gRay.mX += speed * 0.85f;		// Keeps up
					gRay.mX += clamp(((float)gWorld.mX + lead - gRay.mX) * 0.16f, -11.0f, 11.0f);
					if (gRay.mTimer == aimFrames)
					{
						// Fires when they'd be there
						if (gRay.mLeading && !gWorld.mUnderwater && std::fabs(speed) > 1.0f)
							gRay.mLockFrames = clamp((int)(RAY_LEAD / std::fabs(speed)), RAY_LOCK_FRAMES_SHORT, RAY_LOCK_FRAMES);
						playSound(SFX_RAY_LOCK);
					}
				}
				else if (gRay.mTimer == aimFrames + lockFrames)
				{
					playSound(SFX_RAY_FIRE);
					shake(4.0f);
				}
				else if (gRay.mTimer > aimFrames + lockFrames)
				{
					const int firing = gRay.mTimer - aimFrames - lockFrames;
					if (firing > 6)
						gRay.mX += clamp((float)gWorld.mX - gRay.mX, -1.0f, 1.0f) * (gWorld.mUnderwater ? RAY_DRAG_SPEED * 0.5f : RAY_DRAG_SPEED);
					const int dx = roundToInt(gRay.mX) - gWorld.mX;
					if (firing < RAY_FIRE_FRAMES - 6)
					{
						shake(2.5f);
						const float below = (float)(gWorld.mY - gWorld.mCameraY) - gRedEye.mY - (float)eggrobos::RED_EYE_NOZZLE;		// It's narrow at the nozzle
						if (below > 0.0f && (float)std::abs(dx) < (float)(RAY_WIDTH / 2 - 2) * std::min(0.35f + below / (float)RAY_FUNNEL * 0.65f, 1.0f))
							hurt(dx > 0, "the death ray");
					}
					if (firing >= RAY_FIRE_FRAMES)
						endShot();
				}
			}

			// Comes with the ray, stays above it, and flies off afterwards
			void updateRedEye()
			{
				if (gRay.mActive)
				{
					if (!gRedEye.mActive)
					{
						gRedEye = RedEye();
						gRedEye.mActive = true;
						gRedEye.mY = -40.0f;
					}
					if (gRay.mKnocked > 0)
					{
						// Tumbling, and then it catches itself
						gRedEye.mX += gRedEye.mVelocityX;
						gRedEye.mY = clamp(gRedEye.mY + gRedEye.mVelocityY, -60.0f, 110.0f);
						gRedEye.mVelocityX *= 0.96f;
						gRedEye.mVelocityY = (gRedEye.mVelocityY + ((gRay.mKnocked > 50) ? 0.12f : -0.12f)) * 0.97f;
						gRay.mX = gRedEye.mX;
						++gRedEye.mAge;
						return;
					}
					gRedEye.mX = gRay.mX;
					const float hoverY = (gRay.mTimer < getRayAimFrames() + getRayLockFrames()) ? RED_EYE_AIM_Y : RED_EYE_Y;
					const float bob = (gRay.mTimer < getRayAimFrames()) ? 3.0f * std::sin((float)gRedEye.mAge * 0.08f) : 0.0f;
					gRedEye.mY += clamp((hoverY + bob - gRedEye.mY) * 0.15f, -4.0f, 4.0f);
				}
				else if (gRedEye.mActive)
				{
					gRedEye.mY -= 2.5f;
					gRedEye.mActive = (gRedEye.mY > -40.0f);
				}
				++gRedEye.mAge;
			}

			bool updateDeathRay()
			{
				if (gAttackTime == 1)
				{
					showMessage(Message::DEATH_RAY, 90);
					playSound(SFX_ALARM);
					startRay(RAY_SHOTS);
				}
				updateRay();
				return gRay.mActive;
			}

			// ----- Ghosts -----

			void sendGhostOff(Ghost& ghost)
			{
				if (ghost.mPuff == 0)
					ghost.mPuff = 1;
			}

			bool updateGhosts()
			{
				if (gAttackTime == 1)
				{
					showMessage(Message::GHOSTS, 90);
					playSound(SFX_GHOSTS);
				}
				bool any = false;
				for (int k = 0; k < MAX_GHOSTS; ++k)
				{
					Ghost& ghost = gGhosts[k];
					if (gAttackTime == 20 + k * 70 && (k < 2 || gAttacksDone >= THIRD_GHOST_AFTER))
					{
						// The first one behind, the next in front, the last behind again
						ghost = Ghost();
						ghost.mActive = true;
						ghost.mOnRight = (gWorld.mLookingLeft == (k != 1));
						ghost.mX = (float)(gWorld.mX + (ghost.mOnRight ? 1 : -1) * randomBetween(150, 185));
						ghost.mY = (float)(gWorld.mY - randomBetween(10, 70));
					}
					if (!ghost.mActive)
						continue;
					any = true;
					++ghost.mAge;
					if (ghost.mPuff > 0)
					{
						if (++ghost.mPuff > 26)
							ghost.mActive = false;
						continue;
					}
					if (gAttackTime == GHOST_FRAMES)
					{
						if (k == 0)
							playSound(SFX_GHOSTS_GONE);
						sendGhostOff(ghost);
						continue;
					}

					const float dx = (float)gWorld.mX - ghost.mX;
					const float dy = (float)gWorld.mY - ghost.mY;
					const float distance = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
					if (distance > 14.0f)
						ghost.mOnRight = (dx < 0.0f);
					const bool lookedAt = (gWorld.mLookingLeft != ghost.mOnRight);
					ghost.mFear = clamp(ghost.mFear + (lookedAt ? 0.1f : -0.02f), 0.0f, 1.0f);
					float speed = 0.0f;
					if (ghost.mFear >= 0.5f)
						speed = (distance < 190.0f) ? -0.5f : 0.0f;		// Backs off a little
					else if (!lookedAt)
						speed = 0.7f + std::min((float)std::abs(gWorld.mVelocityX) / 256.0f * 0.5f, 2.8f);		// Running away from it helps
					if (distance > 280.0f)
						speed = 4.0f;		// Doesn't get lost, but who keeps running stays ahead
					ghost.mX += dx / distance * speed;
					ghost.mY += dy / distance * speed + std::sin((float)ghost.mAge * 0.09f) * 0.4f;
					if (gWorld.mAttacking && ghost.mAge > 20 && std::abs(dx) < 26.0f && std::abs(dy) < 30.0f)
					{
						// Rolling or jumping right through one scares it off for good
						playSound(SFX_GHOSTS_GONE);
						sendGhostOff(ghost);
					}
					else if (ghost.mFear < 0.5f && ghost.mAge > 40 && std::abs(dx) < 12.0f && std::abs(dy) < 20.0f)
					{
						if (hurt(dx < 0.0f, "a ghost"))
							sendGhostOff(ghost);
					}
				}
				return any || gAttackTime < 60;
			}

			// ----- Earthquakes -----

			void trip()
			{
				// Off the feet, and some rings gone
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)-0x280);
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(gWorld.mVelocityX / 4));
				emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)(gWorld.mVelocityX / 4));
				emulatorInterface.writeMemory8(0xffffb02a, (emulatorInterface.readMemory8(0xffffb02a) | 0x02) & ~0x28);		// In the air; not on an object, not pushing
				gHurtInAttack = true;
				emulatorInterface.writeMemory8(0xffffb020, 0x1a);		// The hurt animation, until landing
				if (gWorld.mRings > 0)
					setRings(std::max(gWorld.mRings - 10, 0));
				playSound(SFX_RINGS_LOST);
				RMX_LOG_INFO("Doom: tripped by an earthquake");
			}

			bool updateQuakes()
			{
				const int time = gAttackTime % QUAKE_PERIOD;
				if (time < QUAKE_SHOCK_FRAME)
				{
					shake(0.6f + 1.6f * (float)time / (float)QUAKE_SHOCK_FRAME);
					if ((time % 24) == 1)
						playSound(SFX_RUMBLE);
					if (time == QUAKE_WARNING_FRAME)
						showMessage(Message::JUMP, QUAKE_SHOCK_FRAME - QUAKE_WARNING_FRAME + 6);
				}
				else if (time == QUAKE_SHOCK_FRAME)
				{
					playSound(SFX_CRASH);
					shake(6.0f);
					if (gWorld.mFree && !gWorld.mInAir && !gWorld.mUnbeatable && !fairplay::isInLoop())
						trip();
					dropRockNearCharacter(false);
					dropRockNearCharacter(false);
				}
				return gAttackTime < QUAKE_SHOCKS * QUAKE_PERIOD - 20;
			}

			// ----- Broken reality -----

			void endGlitch()
			{
				gFlipX = false;
				gFlipY = false;
				gGlitchTint = 0.0f;
			}

			bool updateGlitch()
			{
				if (gAttackTime == 1)
				{
					showMessage(Message::GLITCH, 80);
					playSound(SFX_ALARM);
				}
				if (gAttackTime < GLITCH_WARNING_FRAMES)
				{
					gGlitchTint = (float)gAttackTime / (float)GLITCH_WARNING_FRAMES;
					shake(gGlitchTint * 1.5f);
				}
				if (gAttackTime == GLITCH_WARNING_FRAMES)
				{
					// Mirrored, on its head, then both at once
					const int kind = gGlitchCount++ % 3;
					gFlipX = (kind != 1);
					gFlipY = (kind != 0);
					gGlitchTint = 1.0f;
					playSound(SFX_GLITCH);
					shake(5.0f);
				}
				if (gAttackTime == GLITCH_WARNING_FRAMES + GLITCH_FRAMES)
				{
					endGlitch();
					playSound(SFX_GLITCH);
					shake(4.0f);
					return false;
				}
				return true;
			}

			// ----- Ring tax -----

			bool updateRingTax()
			{
				if (gAttackTime == 1)
				{
					showMessage(Message::RING_TAX, 100);
					gTaxman = Taxman();
					gTaxman.mActive = true;
					gTaxman.mX = (float)(gWorld.mX + (gWorld.mLookingLeft ? -90 : 90));
					gTaxman.mY = (float)(gWorld.mCameraY - 50);
				}
				Taxman& taxman = gTaxman;
				if (!taxman.mActive)
					return false;
				++taxman.mAge;
				if (taxman.mHurt > 0)
					--taxman.mHurt;
				if (taxman.mLeaving)
				{
					taxman.mY -= 3.5f;
					taxman.mX += 1.0f;
					if (taxman.mY < (float)(gWorld.mCameraY - 70))
						taxman.mActive = false;
					return taxman.mActive;
				}

				// Hovers over the character, low enough to be reached with a jump
				const float targetX = (float)gWorld.mX + std::sin((float)taxman.mAge * 0.05f) * 34.0f;
				const float targetY = (float)std::max(gWorld.mY - 74, gWorld.mCameraY + 40) + std::sin((float)taxman.mAge * 0.11f) * 5.0f;
				if (!gWorld.mInAir || taxman.mAge < 60)
					taxman.mY += clamp((targetY - taxman.mY) * 0.06f, -3.0f, 3.0f);
				taxman.mX += clamp((targetX - taxman.mX) * 0.09f, -6.5f, 6.5f);

				if (taxman.mAge > 80 && (taxman.mAge % TAX_EVERY) == 0 && gWorld.mRings > 1)		// One is left, so he's never the end
				{
					++taxman.mTaken;
					setRings(gWorld.mRings - 1);
					playSound(SFX_RING);
				}
				const int dx = roundToInt(taxman.mX) - gWorld.mX;
				const int dy = roundToInt(taxman.mY) - gWorld.mY;
				if (taxman.mAge > 40 && gWorld.mFree && gWorld.mAttacking && std::abs(dx) < 36 && std::abs(dy) < 34)
				{
					// All of them back, with interest
					playSound(SFX_HIT);
					robotnikraid::spawnExplosion(roundToInt(taxman.mX) + 12, roundToInt(taxman.mY) + 6);
					setRings(std::min(gWorld.mRings + taxman.mTaken + 10, 999));
					emu().writeMemory16(0xffffb01a, (uint16)(int16)((dy > 0) ? -0x400 : 0x100));
					taxman.mHurt = 60;
					taxman.mLeaving = true;
					RMX_LOG_INFO("Doom: the tax man had to give back " << taxman.mTaken << " rings");
				}
				else if (taxman.mAge > TAX_FRAMES)
				{
					taxman.mLeaving = true;
					RMX_LOG_INFO("Doom: the tax man took " << taxman.mTaken << " rings");
				}
				return true;
			}

			// ----- Three old bosses, each time another one -----

			bool updateBadCompany()
			{
				if (gAttackTime == 1)
				{
					showMessage(Message::BAD_COMPANY, 100);
					playSound(SFX_ALARM);
				}
				if (gAttackTime < CHASE_WARNING_FRAMES)
					return true;
				if (gAttackTime == CHASE_WARNING_FRAMES)
				{
					gChaser.start((bossguests::Kind)gNextChaser, bossguests::Mode::CHASE);
					gNextChaser = (gNextChaser + 1) % (int)bossguests::Kind::_NUM;
				}
				if (gAttackTime > CHASE_FRAMES)
					gChaser.leave();
				gChaser.update();
				const bossguests::News news = gChaser.takeNews();
				if (news == bossguests::News::BEATEN)
					shake(5.0f);
				else if (news == bossguests::News::HURT || news == bossguests::News::GOT_THEM)
					shake(2.5f);
				return gChaser.isActive();
			}

			// ----- Taking turns -----

			void shuffleDeck()
			{
				gDeckSize = 0;
				for (int k = 0; k < NUM_ATTACKS; ++k)
				{
					// Sandopolis' second act has ghosts of its own, that's enough of them
					if ((Attack)k == Attack::GHOSTS && emu().readMemory16(0xfffffe10) == 0x0801)
						continue;
					if (gToday.has((Modifier)((int)Modifier::DEATH_RAY + k)))
						gDeck[gDeckSize++] = (Attack)k;
				}
				const Attack last = gAttack;
				for (int k = gDeckSize - 1; k > 0; --k)
					std::swap(gDeck[k], gDeck[random((uint32)k + 1)]);
				if (gDeckSize > 1 && gDeck[0] == last)
					std::swap(gDeck[0], gDeck[1]);
				gDeckPosition = 0;
			}

			// Everything stops, for a boss or a cutscene, or at the end
			void calmDown()
			{
				endGlitch();
				gRay.mActive = false;
				for (Ghost& ghost : gGhosts)
				{
					if (ghost.mActive)
						sendGhostOff(ghost);
					if (ghost.mActive && ++ghost.mPuff > 26)
						ghost.mActive = false;
				}
				for (Rock& rock : gRocks)
				{
					if (rock.mWait > 0)
						rock.mActive = false;
				}
				if (gTaxman.mActive)
				{
					gTaxman.mLeaving = true;
					gTaxman.mY -= 3.5f;
					gTaxman.mActive = (gTaxman.mY > (float)(gWorld.mCameraY - 70));
				}
				if (gChaser.isActive())
				{
					gChaser.leave();
					gChaser.update();
				}
				gAttack = Attack::NONE;
				gPause = std::max(gPause, 150);
			}

			void clearAttacks()
			{
				endGlitch();
				gRay = Ray();
				gRedEye = RedEye();
				gTaxman = Taxman();
				gChaser.clear();
				for (Ghost& ghost : gGhosts)
					ghost.mActive = false;
				for (Rock& rock : gRocks)
					rock.mActive = false;
				for (Jet& jet : gJets)
					jet.mActive = false;
				gAttack = Attack::NONE;
				gAttackTime = 0;
			}

			void updateAttacks()
			{
				const bool mechaThere = eggrobos::isMechaThere();
				if (mechaThere && !gMechaWasThere)
				{
					showMessage(Message::MECHA, 100);
					playSound(SFX_ALARM);
				}
				gMechaWasThere = mechaThere;
				const bool isHurt = (emu().readMemory8(0xffffb005) == 0x04);
				if (isHurt && !gWasHurt)
				{
					// By anything at all: a moment to catch some rings
					gHurtInAttack = true;
					if (gAttack == Attack::NONE)
						gPause = std::max(gPause, PAUSE_AFTER_HIT);
				}
				gWasHurt = isHurt;

				if (gAttack == Attack::NONE)
				{
					if (gPause > 0)
					{
						--gPause;
						return;
					}
					if (!gWorld.mFree || gDeckSize == 0 || fairplay::isWaiting())
						return;
					if (gDeckPosition >= gDeckSize)
						shuffleDeck();
					gAttack = gDeck[gDeckPosition++];
					gAttackTime = 0;
					gHurtInAttack = false;
					RMX_LOG_INFO("Doom: attack " << (int)gAttack);
				}

				++gAttackTime;
				bool goesOn = false;
				switch (gAttack)
				{
					case Attack::DEATH_RAY:	goesOn = updateDeathRay();	break;
					case Attack::METEORS:	goesOn = updateMeteors();	break;
					case Attack::GHOSTS:	goesOn = updateGhosts();	break;
					case Attack::QUAKES:	goesOn = updateQuakes();	break;
					case Attack::GLITCH:	goesOn = updateGlitch();	break;
					case Attack::RING_TAX:	goesOn = updateRingTax();	break;
					case Attack::BAD_COMPANY:	goesOn = updateBadCompany();	break;
					default:				break;
				}
				if (!goesOn)
				{
					++gAttacksDone;
					gAttack = Attack::NONE;
					gPause = std::max(PAUSE_FIRST - gAttacksDone * PAUSE_LESS, PAUSE_LEAST) + (mechaThere ? PAUSE_WITH_MECHA : 0);
					if (gHurtInAttack)
						gPause = std::max(gPause, PAUSE_AFTER_HIT);
					else
					{
						setRings(std::min(gWorld.mRings + SURVIVED_RINGS, 999));
						playSound(SFX_RING);
						RMX_LOG_INFO("Doom: attack survived");
					}
				}
			}

			// ----- Music -----

			void applyMusic(uint8 music, bool bossFight)
			{
				// As the act's own music, so it also comes back after invincibility, an extra life or drowning
				EmulatorInterface& emulatorInterface = emu();
				const uint8 current = emulatorInterface.readMemory8(0xffffff91);		// level.default_music
				musiclock::keep(music);
				if (gMusicChanged && current != music && musiclock::isPlaying(music))
				{
					// A cutscene wanted another one. It didn't get it, so this one doesn't have to start again
					emulatorInterface.writeMemory8(0xffffff91, music);
					return;
				}
				if (current == music || bossFight || emulatorInterface.readMemory8(0xfffff7aa) != 0)		// level.boss_encounter
					return;
				gOriginalMusic = current;
				gMusicChanged = true;
				AudioOut::instance().setLongBigArms(music == MUSIC_BIG_ARMS);
				emulatorInterface.writeMemory8(0xffffff91, music);
				callGameScript("chooseFittingMusic");
				RMX_LOG_INFO("Doom: music " << rmx::hexString(music, 2) << " (instead of " << rmx::hexString(current, 2) << ")");
			}

			void restoreMusic()
			{
				musiclock::nextFrame();
				const uint8 current = emu().readMemory8(0xffffff91);
				if (gMusicChanged && (current == MUSIC_BIG_ARMS || current == MUSIC_DOOMSDAY))
					emu().writeMemory8(0xffffff91, gOriginalMusic);
				if (gMusicChanged)
					AudioOut::instance().setLongBigArms(false);
				gMusicChanged = false;
			}

			// Hydrocity 2 and a few others have a song that fits just as well as Big Arms': sometimes it stays. The same one for
			// everyone on a Doom day and for all tries, as the map of the escape
			bool choosesOwnMusic(const chaos::Daily& daily)
			{
				struct Intense { uint8 mZone; int8 mAct; uint8 mPercent; };		// Act -1: both of them
				static const Intense INTENSE[] = { { 0x01, 1, 60 }, { 0x04, -1, 35 }, { 0x06, -1, 35 }, { 0x09, 0, 35 }, { 0x0b, -1, 40 } };
				uint32 value = daily.mIsPractice ? daily.mSeed : (uint32)daily.mDate;
				value = (value ^ (value >> 15) ^ 0x5bd1e995u) * 0x2c1b3c6du;
				value ^= (value >> 12);
				for (const Intense& intense : INTENSE)
				{
					if (intense.mZone == daily.mZone && (intense.mAct < 0 || intense.mAct == daily.mAct))
						return (int)((value >> 4) % 100) < intense.mPercent;
				}
				return false;
			}

			// ----- The intro -----

			inline int getCrashFrame()		{ return gShortIntro ? SHORT_CRASH_FRAME : CRASH_FRAME; }

			void updateIntro(bool bossFight)
			{
				const int crash = getCrashFrame();
				if (gFrames == 1)
					AudioOut::instance().fadeOutChannel(0, 0.5f);
				if (gFrames < crash)
				{
					if (!gShortIntro)
					{
						if (gFrames >= 30 && gFrames < crash - 20 && (gFrames - 30) % 45 == 0)
							playSound(SFX_ALARM);
						if (gFrames > 90)
						{
							shake(3.0f * (float)(gFrames - 90) / (float)(crash - 90));
							if ((gFrames % 24) == 0)
								playSound(SFX_RUMBLE);
						}
					}
					if (gFrames == crash - 12)
						AudioOut::instance().fadeOutChannel(0, 0.1f);
				}
				else if (gFrames == crash)
				{
					playSound(SFX_CRASH);
					playSound(SFX_EXPLOSION);
					gFlash = 0.9f;
					shake(8.0f);
				}
				if (gFrames >= crash && !gKeepsMusic)
				{
					applyMusic(MUSIC_BIG_ARMS, bossFight);
				}
				else if (gFrames == crash && !bossFight)
				{
					callGameScript("chooseFittingMusic");		// It was silent before the crash: from the start again
					RMX_LOG_INFO("Doom: the act keeps its music");
				}
			}

			// Sometimes the background plane holds something solid instead: the wall that chases the character through Hydrocity 2,
			// Marble Garden 2's rising ground, Sandopolis 2's sand. Dark red, that looks as if a part of the act had the wrong colors
			bool isBackgroundGround()
			{
				EmulatorInterface& emulatorInterface = emu();
				if (emulatorInterface.readMemory16(0xfffffe10) == 0x0101 && emulatorInterface.readMemory16(0xffffeec2) < 0x10)		// level.scrolling_routine: until the wall stops and the real background is back
					return true;
				return emulatorInterface.readMemory8(0xfffff664) != 0;		// level.dualplanecollision
			}

			void updateSky()
			{
				gSkyShown = (gFrames <= 2) ? (isBackgroundGround() ? 0.0f : 1.0f) : clamp(gSkyShown + (isBackgroundGround() ? -0.05f : 0.02f), 0.0f, 1.0f);

				// Dark from the crash on, a bit before that already; lightning now and then, softly
				const float target = (gFrames >= getCrashFrame()) ? 1.0f : gShortIntro ? 0.6f : clamp((float)(gFrames - 30) / 150.0f, 0.0f, 0.7f);
				gSky += clamp(target - gSky, -0.02f, 0.03f);
				if (gLightning > 0)
				{
					--gLightning;
				}
				else if (gFrames > getCrashFrame() + 200 && --gNextLightning <= 0)
				{
					gLightning = 24;
					gNextLightning = randomBetween(7 * 60, 14 * 60);
					playSound(SFX_RUMBLE);
				}
			}

			// ----- The way out -----

			inline int getTimeLeft()  { return std::max(ESCAPE_FRAMES - gEscapeTime, 0); }
			inline int getAlertPeriod()  { return (getTimeLeft() < 15 * 60) ? 60 : (gMeltdownTime > 0) ? 80 : 120; }

			inline float getJetHeight(const Jet& jet)
			{
				const int burning = jet.mAge - JET_WARNING_FRAMES;
				return (burning < 0) ? 0.0f : JET_HEIGHT * saturate(std::min((float)(burning + 1) / 6.0f, (float)(JET_FRAMES + JET_FADE_FRAMES - burning) / (float)JET_FADE_FRAMES));
			}

			void lightJet()
			{
				// Where they'll be by then, but never so far that they can't see it coming
				const int direction = (gWorld.mVelocityX < 0) ? -1 : 1;
				const int x = gWorld.mX + direction * clamp(std::abs(gWorld.mVelocityX) * JET_WARNING_FRAMES / 256, 110, 250);
				if (robotnikraid::isSolid(x, gWorld.mY - 30))
					return;
				int y = gWorld.mY - 30;
				while (y < gWorld.mY + 140 && !robotnikraid::isSolid(x, y))
					y += 4;
				while (robotnikraid::isSolid(x, y - 1))
					--y;
				// Not in a gap, not where they'd land behind spikes or next to a spring, and with enough room to jump over it
				if (y >= gWorld.mY + 140 || robotnikraid::isSolid(x, y - 130) || escapezone::isNearSpringOrSpikes(x, y))
					return;
				for (const Jet& jet : gJets)
				{
					if (jet.mActive && std::abs(jet.mX - x) < 130)
						return;
				}
				for (Jet& jet : gJets)
				{
					if (jet.mActive)
						continue;
					jet = Jet();
					jet.mActive = true;
					jet.mX = x;
					jet.mGround = y;
					return;
				}
			}

			void updateJets()
			{
				const bool fireproof = (emu().readMemory8(0xffffb02b) & 0x10) != 0;		// The fire shield
				for (Jet& jet : gJets)
				{
					if (!jet.mActive)
						continue;
					++jet.mAge;
					if (jet.mAge == JET_WARNING_FRAMES && std::abs(jet.mX - gWorld.mX) < 300)
						playSound(SFX_FLAMES);
					if (jet.mAge >= JET_WARNING_FRAMES + JET_FRAMES + JET_FADE_FRAMES || jet.mX < gWorld.mCameraX - 200)
						jet.mActive = false;
					const float height = getJetHeight(jet);
					const int dx = jet.mX - gWorld.mX;
					if (height > 30.0f && !fireproof && std::abs(dx) < 15 && gWorld.mY < jet.mGround + 10 && (float)(gWorld.mY + 14) > (float)jet.mGround - height * 0.85f)
						hurt(dx > 0, "a burst pipe");
				}
			}

			Result updateEscape()
			{
				EmulatorInterface& emulatorInterface = emu();
				const int right = escapezone::getWidth() - gWorld.mWidth;
				emulatorInterface.writeMemory16(0xffffee0e, (uint16)right);		// move_area.right, target and current
				emulatorInterface.writeMemory16(0xffffee16, (uint16)right);
				const uint16 bottom = (uint16)(escapezone::NUM_ROWS * 128 - 240);
				emulatorInterface.writeMemory16(0xffffee12, bottom);			// move_area.bottom: the act's own one is higher than the lowest corridors
				emulatorInterface.writeMemory16(0xffffee1a, bottom);
				applyMusic(MUSIC_DOOMSDAY, false);
				gSky = 1.0f;
				escapezone::repaintPillars();

				const bool underControl = (int8)emulatorInterface.readMemory8(0xfffff7ca) == 0;		// Not while running in
				if (gEscapeTime == 0)
				{
					// The clock waits for the zone's name to be gone
					shake(1.0f);
					if (!underControl || gFrames < 60)
						return Result::NONE;
					showMessage(Message::ESCAPE, 110);
				}
				++gEscapeTime;
				const float progress = (float)gEscapeTime / (float)ESCAPE_FRAMES;
				const bool hurry = (getTimeLeft() < 15 * 60);

				// Halfway: the reactor goes
				if (gMeltdownTime > 0)
				{
					++gMeltdownTime;
				}
				else if (gWorld.mX >= escapezone::getMeltdownX())
				{
					gMeltdownTime = 1;
					gFlash = 0.8f;
					shake(7.0f);
					playSound(SFX_EXPLOSION);
					playSound(SFX_CRASH);
					showMessage(Message::MELTDOWN, 110);
					RMX_LOG_INFO("Doom: halfway out with " << getTimeLeft() / 60 << " s left");
				}
				const bool meltdown = (gMeltdownTime > 0);

				if ((gEscapeTime % getAlertPeriod()) == 1)
					playSound(SFX_ALARM);
				if (getTimeLeft() == 15 * 60)
					showMessage(Message::GET_OUT, 110);

				// It comes apart: explosions all over, the ground shaking, rocks
				shake(0.5f + progress * 1.6f + (meltdown ? 0.4f : 0.0f));
				if (random(100) < 3 + (uint32)(progress * 7.0f))
				{
					const int x = gWorld.mCameraX + (int)random((uint32)gWorld.mWidth);
					const int y = gWorld.mCameraY + (int)random((uint32)gWorld.mHeight);
					robotnikraid::spawnExplosion(x, y);
				}
				if (random(160) == 0)
				{
					playSound(SFX_EXPLOSION);
					shake(4.0f);
				}
				if (gEscapeTime > 180 && (gEscapeTime % (hurry ? 36 : meltdown ? 46 : 60)) == 0)
					dropRockNearCharacter(false);
				updateRocks();
				if (gMeltdownTime > 90 && (gMeltdownTime % (hurry ? JET_EVERY_HURRY : JET_EVERY)) == 0 && gWorld.mX < escapezone::getGateX() - 500)
					lightJet();
				updateJets();

				// The Death Egg's guns: now and then, and all the time on the last stretch
				const bool lastStretch = gWorld.mX > escapezone::getLastStretchX();
				if (!gRay.mActive && gWorld.mX < escapezone::getGateX() - 500 && (lastStretch || (gMeltdownTime % MELTDOWN_RAY_EVERY) == MELTDOWN_RAY_EVERY / 2))
					startRay(1);
				updateRay();

				// The wall of fire
				if (gEscapeTime > WALL_START)
				{
					const float wallProgress = (float)(gEscapeTime - WALL_START) / (float)(ESCAPE_FRAMES - WALL_START);
					const float slowest = -300.0f + std::pow(wallProgress, 1.7f) * (float)(escapezone::getGateX() + 300);

					// It's never far behind, however fast they are, and gets closer and closer. But once it's near, it takes its time:
					// a fall or a climb isn't the end. Nobody runs away from it for good, not even at full speed
					const float distance = 640.0f - 410.0f * saturate((float)gWorld.mX / (float)escapezone::getGateX());
					const float behind = (float)gWorld.mX - std::max(gWallX, -300.0f);
					const float speed = (behind > distance) ? std::min(1.7f + (behind - distance) * 0.05f, std::max(9.0f, std::fabs((float)gWorld.mVelocityX) / 256.0f)) : 1.7f;
					gWallX = std::max(std::max(gWallX, -300.0f) + speed, slowest);
					const float near = saturate(1.0f - ((float)gWorld.mX - gWallX - 60.0f) / 260.0f);
					shake(near * 2.4f);
					if (near > 0.0f && (gEscapeTime % 50) == 0)
						playSound(SFX_RUMBLE);
					const int wallScreenX = roundToInt(gWallX) - gWorld.mCameraX;
					if (wallScreenX > -40 && (gEscapeTime % 4) == 0)
						robotnikraid::spawnExplosion(roundToInt(gWallX) - (int)random(30), gWorld.mCameraY + (int)random((uint32)gWorld.mHeight));
					if ((float)gWorld.mX < gWallX - 8.0f)
					{
						showMessage(Message::TOO_LATE, 120);
						RMX_LOG_INFO("Doom: caught by the explosions at " << gWorld.mX << " with " << getTimeLeft() / 60 << " s left");
						return Result::DIE;
					}
				}
				if (gWorld.mX >= escapezone::getGateX())
				{
					RMX_LOG_INFO("Doom: escaped with " << getTimeLeft() / 60 << " s left");
					clearAttacks();
					restoreMusic();
					gEscapedFrames = 1;
					playSound(SFX_EXPLOSION);
					playSound(SFX_CRASH);
					showMessage(Message::MADE_IT, 200);
					return Result::ESCAPED;
				}
				if (gEscapeTime >= ESCAPE_FRAMES)
				{
					showMessage(Message::TOO_LATE, 120);
					gFlash = 1.0f;
					playSound(SFX_EXPLOSION);
					RMX_LOG_INFO("Doom: time is up at " << gWorld.mX);
					return Result::DIE;
				}
				return Result::NONE;
			}

			// ----- Drawing by the GPU -----

			// The way out: how far they are, and how close the fire is
			const float PROGRESS_WIDTH = 132.0f;
			const float PROGRESS_Y = 49.0f;

			void addPart(const Recti& source, float x, float y, float width, float height, float alpha, bool inWorld = false)
			{
				gpu::ImagePart part;
				part.mSourceX = (float)source.x;
				part.mSourceY = (float)source.y;
				part.mSourceWidth = (float)source.width;
				part.mSourceHeight = (float)source.height;
				part.mX = x;
				part.mY = y;
				part.mWidth = width;
				part.mHeight = height;
				part.mAlpha = std::min(alpha, 1.0f);
				part.mInWorld = inWorld;
				gpu::addImagePart(part);
			}

			void addCentered(const Recti& source, float x, float y, float scale, float alpha)
			{
				const float width = (float)source.width * scale;
				const float height = (float)source.height * scale;
				addPart(source, std::floor(x - width * 0.5f), std::floor(y - height * 0.5f), width, height, alpha);
			}

			void drawGlow(int width, int height, float strength)
			{
				if (strength <= 0.0f)
					return;
				addPart(GLOW_TOP_RECT, 0.0f, 0.0f, (float)width, 46.0f, strength);
				addPart(GLOW_BOTTOM_RECT, 0.0f, (float)height - 46.0f, (float)width, 46.0f, strength);
			}

			void drawEmbers(int width, int height, float strength)
			{
				for (int k = 0; k < MAX_EMBERS && strength > 0.0f; ++k)
				{
					// Rising, each at its own speed, swaying a little; the camera's movement carries them along
					const int range = height + 30;
					const float speed = 0.5f + (float)((k * 7) % 5) * 0.22f;
					const float y = (float)(height + 10) - std::fmod((float)gAnimation * speed + (float)(k * 61), (float)range);
					float x = std::fmod((float)(k * 137) - (float)gWorld.mCameraX * (0.5f + (float)(k % 3) * 0.2f) + std::sin((float)gAnimation * 0.03f + (float)k) * 9.0f, (float)(width + 20));
					if (x < 0.0f)
						x += (float)(width + 20);
					const float size = 3.0f + (float)(k % 3) * 1.5f;
					const float glow = 0.55f + 0.4f * std::sin((float)gAnimation * 0.13f + (float)(k * 2));
					addPart(EMBER_RECT, x - 10.0f, y, size, size, glow * strength);
				}
			}

			void drawIntro(int width, int height)
			{
				const int crash = getCrashFrame();
				const float centerX = (float)width * 0.5f;
				if (!gShortIntro && gFrames < crash + 10)
				{
					// Hazard stripes rolling at the top and the bottom, and WARNING in between
					const float in = saturate(std::min((float)gFrames / 20.0f, (float)(crash + 10 - gFrames) / 10.0f));
					const float offset = (float)(gAnimation % STRIPES_PERIOD);
					const float slide = (1.0f - in) * 20.0f;
					for (int x = -STRIPES_PERIOD; x < width; x += STRIPES_RECT.width)
					{
						addPart(STRIPES_RECT, (float)x + offset, 8.0f - slide, (float)STRIPES_RECT.width, (float)STRIPES_RECT.height, 1.0f);
						addPart(STRIPES_RECT, (float)x + (float)STRIPES_PERIOD - offset, (float)height - 20.0f + slide, (float)STRIPES_RECT.width, (float)STRIPES_RECT.height, 1.0f);
					}
					const float pulse = 0.65f + 0.35f * std::cos((float)(gFrames - 30) * 6.2831853f / 45.0f);
					if (gFrames >= 24)
						addCentered(WARNING_RECT, centerX, 72.0f, 2.0f, in * pulse);
				}
				if (gFrames >= crash && gFrames < crash + 110)
				{
					// DOOM: slams down from the front, trembles, and goes
					const float time = (float)(gFrames - crash);
					const float zoom = std::max(1.0f - time / 9.0f, 0.0f);
					const float out = saturate((time - 95.0f) / 15.0f);
					const float tremble = std::max(1.0f - time / 45.0f, 0.0f) * 3.0f;
					addCentered(DOOM_RECT, centerX + (float)(int)random(3) * tremble - tremble, 84.0f + (float)(int)random(3) * tremble - tremble, 4.0f + zoom * 5.0f + out * 2.0f, (1.0f - zoom * 0.6f) * (1.0f - out));
				}
			}

			void drawMessage(int width)
			{
				if (gMessage == Message::NONE || gMessageFrames >= gMessageLength)
					return;
				const float in = saturate((float)gMessageFrames / 7.0f);
				const float out = saturate((float)(gMessageLength - gMessageFrames) / 12.0f);
				const bool big = (gMessage == Message::JUMP || gMessage >= Message::ESCAPE);
				const float scale = (!big ? 1.0f : (getMessageRect(gMessage).width > 150) ? 1.5f : 2.0f) * (1.0f + (1.0f - in) * 1.5f);
				const float pulse = 0.85f + 0.15f * std::cos((float)gMessageFrames * 0.4f);
				addCentered(getMessageRect(gMessage), (float)width * 0.5f, gEscape ? 78.0f : 62.0f, scale, in * out * pulse);
			}

			void drawCountdown(int width)
			{
				if (gEscapeTime == 0)
					return;
				// Seconds and tenths, big at the top; trembling and pulsing at the end
				const int left = getTimeLeft();
				const int tenths = left * 10 / 60;
				const bool hurry = (left < 15 * 60);
				const float scale = hurry ? (1.6f + 0.25f * std::max(1.0f - (float)((ESCAPE_FRAMES - left) % 60) / 20.0f, 0.0f)) : 1.5f;
				const int symbols[4] = { tenths / 100, tenths / 10 % 10, 10, tenths % 10 };
				static const float WIDTHS[4] = { 1.0f, 1.0f, 0.55f, 1.0f };
				float x = (float)width * 0.5f - 3.55f * (float)DIGIT_WIDTH * scale * 0.4f;
				for (int k = 0; k < 4; ++k)
				{
					const float cell = (float)DIGIT_WIDTH * scale * 0.8f * WIDTHS[k];
					const Recti source(DIGITS_RECT.x + symbols[k] * DIGIT_WIDTH, DIGITS_RECT.y, DIGIT_WIDTH, DIGIT_HEIGHT);
					addPart(source, std::floor(x + (cell - (float)DIGIT_WIDTH * scale) * 0.5f), 12.0f, (float)DIGIT_WIDTH * scale, (float)DIGIT_HEIGHT * scale, 1.0f);
					x += cell;
				}

				const float left0 = std::floor(((float)width - PROGRESS_WIDTH) * 0.5f);
				const auto getPosition = [](float worldX)  { return std::floor(saturate(worldX / (float)std::max(escapezone::getGateX(), 1)) * PROGRESS_WIDTH); };
				const float fire = (gEscapeTime > WALL_START) ? getPosition(gWallX) : 0.0f;
				addPart(WHITE_RECT, left0, PROGRESS_Y, PROGRESS_WIDTH, 2.0f, 0.4f);
				addPart(FIRE_RECT, left0, PROGRESS_Y - 1.0f, fire, 4.0f, 1.0f);
				addPart(EMBER_RECT, left0 + fire - 7.0f, PROGRESS_Y - 6.0f, 14.0f, 14.0f, 0.6f + 0.3f * std::sin((float)gAnimation * 0.3f));
				addPart(WHITE_RECT, left0 + PROGRESS_WIDTH, PROGRESS_Y - 4.0f, 2.0f, 10.0f, 0.9f);		// The exit
				addPart(GOLD_RECT, left0 + getPosition((float)gWorld.mX) - 5.0f, PROGRESS_Y - 4.0f, 10.0f, 10.0f, 1.0f);
			}

			void drawWorldParts(int width, int height, int pictureTop)
			{
				// The death ray, out of Red Eye's nozzle: a thin line first, blinking when it's locked, and then the beam
				if (gRay.mActive && gRay.mKnocked == 0)
				{
					const float x = std::floor(gRay.mX) - (float)gWorld.mCameraX;
					const int locked = gRay.mTimer - getRayAimFrames();
					const int firing = locked - getRayLockFrames();
					const float top = std::max((float)pictureTop + std::floor(gRedEye.mY) + (float)eggrobos::RED_EYE_NOZZLE, 0.0f);
					const float length = (float)height - top;
					if (firing >= 0)
					{
						const float open = saturate(std::min((float)(firing + 1) / 5.0f, (float)(RAY_FIRE_FRAMES - firing) / 10.0f));
						const float beamWidth = (float)RAY_WIDTH * (0.3f + 0.9f * open) + (float)((gAnimation & 1) * 4);
						// It comes out of the nozzle as wide as that is, and opens up from there with a round shape
						const int SLICES = 8;
						const float sliceHeight = (float)(RAY_FUNNEL / SLICES);
						const float nozzle = std::min(26.0f, beamWidth);
						for (int k = 0; k < SLICES; ++k)
						{
							const float t = ((float)k + 0.5f) / (float)SLICES;
							const float sliceWidth = nozzle + (beamWidth - nozzle) * std::sqrt(1.0f - (1.0f - t) * (1.0f - t));
							addPart(BEAM_RECT, x - sliceWidth * 0.5f, top + (float)k * sliceHeight, sliceWidth, sliceHeight, open, true);
							addPart(BEAM_RECT, x - sliceWidth * 0.9f, top + (float)k * sliceHeight, sliceWidth * 1.8f, sliceHeight, open * 0.45f * t, true);
						}
						addPart(BEAM_RECT, x - beamWidth * 0.5f, top + (float)RAY_FUNNEL, beamWidth, length - (float)RAY_FUNNEL, open, true);
						addPart(BEAM_RECT, x - beamWidth * 0.9f, top + (float)RAY_FUNNEL, beamWidth * 1.8f, length - (float)RAY_FUNNEL, open * 0.45f, true);
						const float flare = (34.0f + (float)((gAnimation & 3) * 3)) * (0.5f + 0.5f * open);
						addPart(EMBER_RECT, x - flare, top - flare * 0.35f, flare * 2.0f, flare * 0.7f, open * 0.9f, true);

						// Where it hits the ground
						const int groundX = roundToInt(gRay.mX);
						for (int y = roundToInt(gRedEye.mY) + eggrobos::RED_EYE_NOZZLE + RAY_FUNNEL; y < height - pictureTop; y += 4)
						{
							if (!robotnikraid::isSolid(groundX, gWorld.mCameraY + y))
								continue;
							const float groundY = (float)(y + pictureTop);
							for (int k = 0; k < 3; ++k)
							{
								const float size = beamWidth * (0.9f + 0.5f * (float)k) + (float)(((gAnimation + k * 2) & 3) * 5);
								addPart(EMBER_RECT, x - size * 0.5f, groundY - size * (0.22f - 0.04f * (float)k), size, size * (0.44f - 0.08f * (float)k), open * 0.8f, true);
							}
							break;
						}
					}
					else if (locked >= 0)
					{
						const float strength = ((locked / 5) & 1) ? 0.95f : 0.45f;
						addPart(RED_RECT, x - 10.0f, top, 20.0f, (float)RAY_FUNNEL * 0.33f, 0.22f, true);
						addPart(RED_RECT, x - 20.0f, top + (float)RAY_FUNNEL * 0.33f, 40.0f, (float)RAY_FUNNEL * 0.67f, 0.22f, true);
						addPart(RED_RECT, x - (float)RAY_WIDTH * 0.5f, top + (float)RAY_FUNNEL, (float)RAY_WIDTH, length - (float)RAY_FUNNEL, 0.22f, true);
						addPart(RED_RECT, x - 1.0f, top, 3.0f, length, strength, true);
					}
					else
					{
						addPart(RED_RECT, x, top, 1.0f, length, 0.75f * saturate((float)gRay.mTimer / 20.0f), true);
					}
				}

				for (const Jet& jet : gJets)
				{
					if (!jet.mActive)
						continue;
					const float x = (float)(jet.mX - gWorld.mCameraX);
					const float y = (float)(jet.mGround - gWorld.mCameraY + pictureTop);
					if (jet.mAge < JET_WARNING_FRAMES)
					{
						// The floor glows, brighter and brighter, with sparks
						const float heat = (float)jet.mAge / (float)JET_WARNING_FRAMES;
						const float size = 26.0f + heat * 20.0f;
						addPart(EMBER_RECT, x - size * 0.5f, y - size * 0.2f, size, size * 0.4f, 0.4f + 0.6f * heat, true);
						addPart(FIRE_RECT, x - 12.0f, y - 1.0f, 24.0f, 2.0f, ((jet.mAge / 6) & 1) ? 0.9f : 0.4f, true);
						for (int k = 0; k < 2; ++k)
						{
							const float rise = std::fmod((float)(jet.mAge * 2 + k * 17), 34.0f);
							addPart(EMBER_RECT, x - 3.0f + (float)((k * 14) - 7), y - rise - 3.0f, 6.0f, 6.0f, (1.0f - rise / 34.0f) * heat, true);
						}
						continue;
					}
					// Slices, each a bit thinner than the one below, all of them flickering
					const float height = getJetHeight(jet);
					const int SLICES = 6;
					for (int k = 0; k < SLICES; ++k)
					{
						const float t = (float)k / (float)SLICES;
						const float sliceWidth = 30.0f * std::sqrt(1.0f - t * 0.85f) + (float)((gAnimation + k * 3) & 3) * 2.0f;
						const float sway = std::sin((float)gAnimation * 0.6f + (float)k * 1.1f) * 3.0f * t;
						const float sliceHeight = height / (float)SLICES;
						const float sliceY = y - (float)(k + 1) * sliceHeight;
						addPart(FIRE_EDGE_RECT, x + sway, sliceY, sliceWidth * 0.5f, sliceHeight + 0.5f, 1.0f - t * 0.4f, true);
						addPart(BEAM_RECT, x + sway - sliceWidth * 0.5f, sliceY, sliceWidth, sliceHeight + 0.5f, 0.9f - t * 0.5f, true);
					}
					addPart(EMBER_RECT, x - 26.0f, y - 10.0f, 52.0f, 20.0f, 0.8f, true);
				}

				// Where a meteor is about to come down
				for (const Rock& rock : gRocks)
				{
					if (rock.mActive && rock.mIsMeteor && rock.mWait > 0)
					{
						const float x = rock.mX - (float)gWorld.mCameraX;
						const float strength = ((rock.mWait / 6) & 1) ? 0.95f : 0.5f;
						addPart(FIRE_RECT, x - 1.0f, (float)pictureTop, 3.0f, 12.0f, strength, true);
						addPart(FIRE_RECT, x - 1.0f, (float)pictureTop + 15.0f, 3.0f, 3.0f, strength, true);
						addPart(EMBER_RECT, x - 12.0f, (float)pictureTop - 6.0f, 25.0f, 25.0f, strength * 0.7f, true);
					}
					else if (rock.mActive && rock.mIsMeteor)
					{
						// Its glow and tail
						const float x = rock.mX - (float)gWorld.mCameraX;
						const float y = rock.mY - (float)gWorld.mCameraY + (float)pictureTop;
						for (int k = 1; k <= 3; ++k)
						{
							const float size = (float)rock.mRadius * (2.6f - (float)k * 0.5f);
							addPart(EMBER_RECT, x - rock.mVelocityX * (float)(k * 4) - size * 0.5f, y - rock.mVelocityY * (float)(k * 3) - size * 0.5f, size, size, 0.75f - (float)k * 0.15f, true);
						}
					}
				}

				// Rings on their way up to Robotnik
				if (gTaxman.mActive && !gTaxman.mLeaving && gTaxman.mAge > 80 && gWorld.mRings > 1)
				{
					for (int k = 0; k < MAX_RING_SPARKS; ++k)
					{
						const float way = std::fmod((float)gTaxman.mAge * 0.035f + (float)k / (float)MAX_RING_SPARKS, 1.0f);
						const float x = (float)gWorld.mX + (gTaxman.mX - (float)gWorld.mX) * way - (float)gWorld.mCameraX;
						const float y = (float)gWorld.mY + (gTaxman.mY + 20.0f - (float)gWorld.mY) * way - (float)gWorld.mCameraY + (float)pictureTop;
						addPart(GOLD_RECT, x - 4.0f, y - 4.0f, 8.0f, 8.0f, 1.0f, true);
					}
				}

				// The wall of fire at the left
				if (gEscape && gEscapeTime > WALL_START && gEscapedFrames == 0)
				{
					const float x = gWallX - (float)gWorld.mCameraX + 8.0f * std::sin((float)gAnimation * 0.21f);
					if (x > 0.0f)
						addPart(FIRE_RECT, 0.0f, 0.0f, x, (float)height, 0.95f, true);
					if (x > -90.0f)
					{
						addPart(FIRE_EDGE_RECT, x, 0.0f, 90.0f, (float)height, 1.0f, true);
						addPart(FIRE_EDGE_RECT, x, 0.0f, 40.0f + 12.0f * std::sin((float)gAnimation * 0.33f), (float)height, 0.8f, true);
					}
				}
			}
		}

		// ----- The module's functions -----

		void start(const chaos::Daily& daily, bool escape)
		{
			gToday = daily;
			gRunning = true;
			gEscape = escape;
			gActBeaten = false;
			gFirstTry = true;
			gFrames = 0;
			gEscapeTime = 0;
			gMeltdownTime = 0;
			gEscapedFrames = 0;
			gGlitchCount = 0;
			gShake = 0.0f;
			gFlash = 0.0f;
			gSky = 0.0f;
			gSkyShown = 1.0f;
			gLightning = 0;
			gMessage = Message::NONE;
			gMusicChanged = false;
			gKeepsMusic = !escape && choosesOwnMusic(daily);
			gWorld = World();
			clearAttacks();
			if (escape)
			{
				// Everyone has the same map on a Doom day, for all tries: it can be learned. For practice, it's any of them
				if (daily.mIsPractice)
					escapezone::install((int)(daily.mSeed % (uint32)escapemaps::NUM_THEMES), daily.mSeed / 7);
				else
					escapezone::install(escapemaps::getThemeOfDay(daily.mDate), daily.mDate);
			}
		}

		void stop()
		{
			if (gRunning)
			{
				clearAttacks();
				restoreMusic();
			}
			gRunning = false;
			gActBeaten = false;
			gShake = 0.0f;
			gFlash = 0.0f;
			gEscapedFrames = 0;
			SoftwareRenderer::setDarkSky(0);
			gpu::setShake(0.0f, 0.0f);
			escapezone::remove();
		}

		bool isRunning()		{ return gRunning; }
		bool isEscape()			{ return gRunning && gEscape; }
		bool hasOwnMusic()		{ return gRunning && gMusicChanged; }
		bool isIntroOver()		{ return gRunning && !gEscape && !gShortIntro && gFrames >= RULES_FRAME; }
		int getRulesFrame()		{ return gFrames - RULES_FRAME; }

		void beginTry()
		{
			gShortIntro = !gFirstTry;
			gFirstTry = false;
			gFrames = 0;
			gEscapeTime = 0;
			gMeltdownTime = 0;
			gWallX = -1000.0f;
			gAttacksDone = 0;
			gPause = 0;
			gMechaWasThere = false;
			gWasHurt = false;
			gHurtInAttack = false;
			gNextLightning = 500;
			clearAttacks();
			gNextChaser = (int)random((uint32)bossguests::Kind::_NUM);
			shuffleDeck();
			readWorld();
			setRings(std::max(gWorld.mRings, START_RINGS));
		}

		Result update(bool bossFight)
		{
			if (!gRunning)
				return Result::NONE;
			++gFrames;
			readWorld();
			prepareNextSprite();
			if (gEscapedFrames > 0)
				return Result::NONE;
			if (gEscape)
			{
				const Result result = updateEscape();
				updateRedEye();
				return result;
			}
			if (gActBeaten)
			{
				calmDown();
				return Result::NONE;
			}

			updateIntro(bossFight);
			updateSky();
			const bool cutscene = (int8)emu().readMemory8(0xfffff7ca) != 0;		// player1.control_override
			const bool timeRuns = emu().readMemory8(0xfffffe1e) != 0;			// hud.dirty.timer: not at the end of the act
			if (bossFight || cutscene || !timeRuns)
				calmDown();
			else if (gFrames >= (gShortIntro ? SHORT_ATTACKS_FRAME : ATTACKS_FRAME))
				updateAttacks();
			updateRocks();
			updateRedEye();
			return Result::NONE;
		}

		void updateWhileDying()
		{
			if (!gRunning || gEscapedFrames > 0)
				return;
			readWorld();
			calmDown();
			updateRocks();
			updateRedEye();
		}

		void clear()
		{
			if (gRunning)
				clearAttacks();
		}

		void updateAlways()
		{
			if (!gRunning)
				return;
			++gAnimation;
			gShake = std::max(gShake * 0.93f - 0.02f, 0.0f);
			gFlash = std::max(gFlash - 0.035f, 0.0f);
			if (gMessageFrames < gMessageLength)
				++gMessageFrames;
			if (gEscapedFrames > 0)
			{
				++gEscapedFrames;
				if (gEscapedFrames < 90)
					shake(6.0f);
				// Everything goes white, and calm
				gFlash = saturate(std::min((float)gEscapedFrames / 25.0f, (float)(110 - gEscapedFrames) / 60.0f));
			}
		}

		void onActCompleted()
		{
			gActBeaten = true;
			restoreMusic();
			calmDown();
			showMessage(Message::NOT_OVER, 200);
		}

		void onSuperReady()
		{
			showMessage(Message::SUPER, 100);
		}

		void draw()
		{
			if (gRunning && gEscape)
				titlecard::draw();
			if (!gRunning || !gHasPalettes)
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = emu().readMemory16(0xffffee84);
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();

			spriteManager.setCustomSpritePaletteOverride(&gRockPalette, &gRockPalette);
			for (const Rock& rock : gRocks)
			{
				if (!rock.mActive || (rock.mWait > 0 && rock.mIsMeteor) || gRockKeys[rock.mFrame] == 0)
					continue;
				const int trembling = (rock.mWait > 0) ? ((rock.mAge & 2) ? 1 : -1) : 0;
				spriteManager.drawCustomSprite(gRockKeys[rock.mFrame], Vec2i(roundToInt(rock.mX) - cameraX + trembling, roundToInt(rock.mY) - cameraY), 0, (rock.mAge & 8) ? 0x01 : 0x00, 0x9e08);
			}

			spriteManager.setCustomSpritePaletteOverride(&gGhostPalette, &gGhostPalette);
			for (const Ghost& ghost : gGhosts)
			{
				if (!ghost.mActive)
					continue;
				int frame = 0;
				float alpha = 0.9f - ghost.mFear * 0.6f;
				if (ghost.mPuff > 0)
					frame = 13 + std::min(ghost.mPuff / 6, 4);
				else if (ghost.mFear > 0.5f)
					frame = (ghost.mAge / 8) % 3;			// Small and shy
				else
					frame = 9 + (ghost.mAge / 6) % 4;		// Not so shy
				alpha *= std::min((float)ghost.mAge / 30.0f, 1.0f);
				if (gGhostKeys[frame] != 0)
					spriteManager.drawCustomSprite(gGhostKeys[frame], Vec2i(roundToInt(ghost.mX) - cameraX, roundToInt(ghost.mY) - cameraY), 0, ghost.mOnRight ? 0x00 : 0x01, 0x9e09, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);

			if (gRedEye.mActive)
			{
				const int locked = gRay.mTimer - getRayAimFrames();
				const bool knocked = (gRay.mKnocked > 0);
				const bool angry = (gRay.mActive && !knocked && locked >= 0);
				const bool flash = knocked && gRay.mKnocked > RED_EYE_KNOCKED_FRAMES - 32 && ((gRay.mKnocked / 3) & 1) != 0;
				const int lookX = knocked ? roundToInt(150.0f * std::sin((float)gRay.mKnocked * 0.35f)) : (gWorld.mX - roundToInt(gRedEye.mX));		// Dizzy
				eggrobos::drawRedEyeAt(roundToInt(gRedEye.mX) - cameraX, roundToInt(gRedEye.mY), lookX, gRedEye.mAge, angry, angry && locked < getRayLockFrames(), flash);
			}
			gChaser.draw();
			if (gTaxman.mActive)
			{
				const int face = (gTaxman.mHurt > 0) ? 2 : ((gTaxman.mAge / 8) & 1);
				robotnikraid::drawRobotnik(face, roundToInt(gTaxman.mX) - cameraX, roundToInt(gTaxman.mY) - cameraY, gTaxman.mX < (float)gWorld.mX);
			}
		}

		void paintTexts(Drawer& drawer)
		{
			const Color white(1.0f, 1.0f, 1.0f);
			const auto place = [](Recti rect)  { rect.x -= PICTURE_X; return rect; };
			drawer.printText(global::mSonicFontC, place(DOOM_RECT), "Doom", 5, white);
			drawer.printText(global::mSonicFontC, place(WARNING_RECT), "Warning", 5, white);
			for (int k = 0; k < 10; ++k)
			{
				const Recti rect(DIGITS_RECT.x + k * DIGIT_WIDTH, DIGITS_RECT.y, DIGIT_WIDTH, DIGIT_HEIGHT);
				drawer.printText(global::mSonicFontC, place(rect), String(0, "%d", k), 5, white);
			}
			for (int k = 0; k < (int)Message::_NUM; ++k)
				drawer.printText(global::mSonicFontC, place(getMessageRect((Message)k)), MESSAGES[k], 5, white);
		}

		void paintPixels(uint32* pixels, int width, int height)
		{
			if (width < gpu::IMAGE_WIDTH || height < gpu::IMAGE_HEIGHT)
				return;
			const auto toPixel = [](float r, float g, float b, float a)
			{
				return ((uint32)roundToInt(saturate(a) * 255.0f) << 24) | ((uint32)roundToInt(saturate(b) * 255.0f) << 16) | ((uint32)roundToInt(saturate(g) * 255.0f) << 8) | (uint32)roundToInt(saturate(r) * 255.0f);
			};
			const auto fill = [&](const Recti& rect, auto function)
			{
				for (int y = 0; y < rect.height; ++y)
					for (int x = 0; x < rect.width; ++x)
						pixels[rect.x + x + (rect.y + y) * width] = function(x, y);
			};
			// The texts are white with dark edges so far: colored from top to bottom, like molten metal
			const auto color = [&](const Recti& rect, const Color& top, const Color& bottom)
			{
				for (int y = 0; y < rect.height; ++y)
				{
					const float t = saturate(((float)y - 3.0f) / (float)(rect.height - 7));
					const float tint[3] = { top.r + (bottom.r - top.r) * t, top.g + (bottom.g - top.g) * t, top.b + (bottom.b - top.b) * t };
					for (int x = 0; x < rect.width; ++x)
					{
						uint32& pixel = pixels[rect.x + x + (rect.y + y) * width];
						uint32 result = pixel & 0xff000000;
						for (int k = 0; k < 3; ++k)
							result |= (uint32)roundToInt((float)((pixel >> (k * 8)) & 0xff) * tint[k]) << (k * 8);
						pixel = result;
					}
				}
			};
			color(DOOM_RECT, Color(1.0f, 0.75f, 0.15f), Color(1.0f, 0.05f, 0.0f));
			color(WARNING_RECT, Color(1.0f, 0.55f, 0.4f), Color(1.0f, 0.1f, 0.05f));
			// The font has no dot
			const int dotX = DIGITS_RECT.x + 10 * DIGIT_WIDTH + DIGIT_WIDTH / 2;
			fill(Recti(dotX - 3, DIGITS_RECT.y + 11, 7, 7), [&](int x, int y)  { return (x == 0 || y == 0 || x == 6 || y == 6) ? 0xff000000u : 0xffffffffu; });
			color(DIGITS_RECT, Color(1.0f, 1.0f, 0.8f), Color(1.0f, 0.55f, 0.1f));
			for (int k = 0; k < (int)Message::_NUM; ++k)
				color(getMessageRect((Message)k), Color(1.0f, 0.9f, 0.5f), Color(1.0f, 0.25f, 0.1f));

			fill(STRIPES_RECT, [&](int x, int y)
			{
				if (y == 0 || y == STRIPES_RECT.height - 1)
					return toPixel(0.05f, 0.0f, 0.0f, 1.0f);
				const bool light = ((x + y) % STRIPES_PERIOD) < STRIPES_PERIOD / 2;
				return light ? toPixel(1.0f, 0.72f - (float)y * 0.03f, 0.0f, 1.0f) : toPixel(0.12f, 0.02f, 0.02f, 1.0f);
			});
			// Half light (added), half color
			fill(GLOW_TOP_RECT, [&](int, int y)			{ const float s = std::pow(1.0f - (float)y / 40.0f, 1.6f); return toPixel(s * 0.75f, s * 0.05f, 0.0f, s * 0.5f); });
			fill(GLOW_BOTTOM_RECT, [&](int, int y)		{ const float s = std::pow((float)(y + 1) / 40.0f, 1.6f); return toPixel(s * 0.9f, s * 0.16f, 0.0f, s * 0.5f); });
			fill(FIRE_EDGE_RECT, [&](int x, int)		{ const float s = 1.0f - (float)x / 64.0f; return toPixel(s * 1.2f, s * s * 0.75f, s * s * s * 0.3f, s * s * 0.6f); });
			fill(BEAM_RECT, [&](int x, int)
			{
				const float s = 1.0f - std::fabs((float)x - 31.5f) / 32.0f;		// White in the middle, red at the sides
				return toPixel(s * 2.2f, (s - 0.35f) * 2.2f, (s - 0.45f) * 2.4f, (s > 0.4f) ? 0.7f : s * 1.2f);
			});
			const auto dot = [&](float r, float g, float b)
			{
				return [=](int x, int y)
				{
					const float distance = std::sqrt(((float)x - 3.5f) * ((float)x - 3.5f) + ((float)y - 3.5f) * ((float)y - 3.5f)) / 4.0f;
					const float s = saturate(1.15f - distance);
					return toPixel(r * s, g * s * s, b * s * s, 0.0f);
				};
			};
			fill(EMBER_RECT, dot(1.0f, 0.6f, 0.15f));
			fill(GOLD_RECT, dot(1.2f, 1.1f, 0.3f));
			const auto fillAround = [&](const Recti& rect, uint32 pixel)  { fill(Recti(rect.x - 2, rect.y - 2, rect.width + 4, rect.height + 4), [=](int, int) { return pixel; }); };
			fillAround(WHITE_RECT, 0xffffffff);
			fillAround(RED_RECT, toPixel(1.0f, 0.08f, 0.05f, 0.6f));
			fillAround(FIRE_RECT, toPixel(1.0f, 0.55f, 0.12f, 0.9f));
		}

		void render(int width, int height, int pictureTop, bool visible)
		{
			if (!gRunning || !visible)
			{
				gpu::setShake(0.0f, 0.0f);
				SoftwareRenderer::setDarkSky(0);
				return;
			}
			// No strobing: lightning is one soft rise and fall
			const float lightning = (gLightning > 0) ? std::sin((float)gLightning * 3.14159265f / 24.0f) * 0.55f : 0.0f;
			SoftwareRenderer::setDarkSky(roundToInt(gSky * gSkyShown * (1.0f - lightning) * 256.0f));
			const float amount = std::min(gShake, 7.0f);
			gpu::setShake(std::round((float)((int)random(201) - 100) * 0.01f * amount), std::round((float)((int)random(201) - 100) * 0.01f * amount));

			const float pulse = 0.75f + 0.25f * std::sin((float)gAnimation * 0.05f);
			const float calm = (gActBeaten || gEscapedFrames > 30) ? 0.0f : 1.0f;
			drawWorldParts(width, height, pictureTop);
			drawGlow(width, height, gSky * pulse * calm);
			drawEmbers(width, height, (gSky - 0.3f) * calm);
			if (!gEscape)
				drawIntro(width, height);
			else if (gEscapedFrames == 0)
				drawCountdown(width);
			if (gFlash > 0.0f)
				addPart(WHITE_RECT, 0.0f, 0.0f, (float)width, (float)height, gFlash);
			drawMessage(width);
		}

		void renderPaused()
		{
			// Only what lasts; no shaking, no lightning
			gpu::setShake(0.0f, 0.0f);
			SoftwareRenderer::setDarkSky(gRunning ? roundToInt(gSky * gSkyShown * 256.0f) : 0);
		}

		void getEffects(uint32& tint, bool& flipX, bool& flipY)
		{
			flipX = gFlipX;
			flipY = gFlipY;
			float color[3] = { 1.0f, 1.0f, 1.0f };
			if (gRunning)
			{
				// Everything a bit darker and redder, also where there's no sky to be seen
				float strength = gEscape ? 0.0f : gSky;
				if (emu().readMemory16(0xfffffe10) == 0x0801)		// Less of it where the lights go out as well (level.palettefx.frame_4: how dark it is, up to 4)
					strength *= 1.0f - 0.18f * (float)std::min<int>(emu().readMemory16(0xfffff656), 4);
				color[0] -= 0.08f * strength;
				color[1] -= 0.26f * strength;
				color[2] -= 0.24f * strength;
			}
			if (gRunning && gGlitchTint > 0.0f)
			{
				for (int k = 0; k < 3; ++k)
					color[k] -= gGlitchTint * (0.2f + 0.2f * std::sin((float)gAnimation * 0.07f + (float)k * 2.094f));
			}
			if (gEscape && gEscapedFrames == 0)
			{
				// Red alert, in the rhythm of the alarm
				const float alert = 0.5f + 0.5f * std::cos((float)gEscapeTime * 6.2831853f / (float)getAlertPeriod());
				color[1] -= 0.18f + 0.22f * alert;
				color[2] -= 0.14f + 0.22f * alert;
			}
			tint = 0xff000000;
			for (int k = 0; k < 3; ++k)
				tint |= (uint32)roundToInt(saturate(color[k]) * 255.0f) << (k * 8);
		}
	}
}

#endif
