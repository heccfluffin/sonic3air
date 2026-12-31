/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge while it's being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSZoneHuntShow.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSBossGuests.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSDoom.h"
#include "sonic3air/data/N3DSAbduction.h"
#include "sonic3air/data/N3DSEscapeZone.h"
#include "sonic3air/data/N3DSChaosToys.h"
#include "sonic3air/data/N3DSFaceCam.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSFestival.h"
#include "sonic3air/data/N3DSJourney.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPranks.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSSlotMachine.h"
#include "sonic3air/data/N3DSSmokePoles.h"
#include "sonic3air/Game.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/N3DSChaosIcons.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace chaosmode
	{
		namespace
		{
			using chaos::Modifier;

			const int INTRO_FRAMES = 240;			// The day's modifiers on screen; the screen effects start after it
			const int DOOM_RULES_FRAMES = 330;		// There are six of them
			const int GIANT_RING_RINGS = 25;
			const int SUPER_RINGS = 100;
			const int HOLIDAY_SUPER_RINGS = 50;		// As usual: it's a holiday
			const int HOLIDAY_START_RINGS = 20;
			const int START_RINGS = 40;				// Ring timer
			const int SOME_RINGS = 10;				// So the first mistake isn't the end already
			const int RING_FRAMES = 100;			// A ring gone this often
			const int NO_RINGS_FRAMES = 10 * 60;	// This long to find a new one
			const int GUST_FRAMES = 5 * 60;
			const int GUST_PAUSE = 90;
			const int OFFER_FRAMES = 45 * 60;
			const uint8 SFX_ROULETTE = 0x63;
			const int ROULETTE_FRAMES = 15 * 60;
			const int FLAP_FORCE = 0x440;			// A jump is 0x680
			const int HICCUP_WARNING = 42;		// In frames
			const uint8 SFX_FLAP = 0x62;
			const int CANNONBALL_SPEED = 0xb00;
			const float CLOSE_UP = 1.5f;

			bool gRunning = false;
			chaos::Daily gToday;			// As it was at the start (the day may change while playing)
			int gFrames = 0;				// Frames of the game since the act (re)started
			bool gHasFrameNumber = false;
			uint16 gFrameNumber = 0;
			bool gFreshLife = false;		// The first frame of a try
			bool gNewTry = true;			// False when coming back from a bonus stage
			int gNoRings = 0;
			int gRingTimer = 0;
			struct Hiccup
			{
				int mNext = 120;			// Until the next one
				int mWarning = 0;			// Something's coming up: a jump of one's own gets rid of it
				int mHold = 0;				// The button is held for him
				int mCalm = 0;				// Not right after a roll, a spin dash or a landing
				bool mIsHop = false;		// In the air because of one: there's still a proper jump left
				bool mIsKick = false;		// That was it
				bool mWasPressed = false;
				const char* mText = "";
				int mTextTicks = 0;
			};
			Hiccup gHiccup;
			int gWind = 0;					// -1 to the left, 1 to the right
			bool gBossFight = false;
			int gOfferFrames = 0;			// After beating it: the way back to the challenges is open for this long
			bool gSelectPressed = false;
			bool gLeaving = false;
			int gToEscape = 0;				// Doom: frames until the escape starts, after the act is beaten
			bool gStartingEscape = false;
			bool gPracticeNext = false;		// Doom practice, chosen in the menu
			chaos::Daily gPractice;
			int gEscaped = 0;				// Doom and made-up acts: frames until the menu comes back by itself
			bool gMadeItThere = false;		// Through the gate of a made-up act
			uint8 gCharacters = 0;
			bool gEmeraldsTaken = false;	// Super and Doom: these are what was there before
			uint16 gEmeralds = 0;
			uint8 gTradedEmeralds = 0;
			bool gSuperReady = false;
			bool gImageMade = false;
			float gLight = 0.0f;			// The lights out circle's size right now
			Modifier gRoulette = Modifier::_NUM;		// The extra rule right now
			int gRouletteTime = 0;			// It's been there for this long
			bool gWasInAir = false;			// Rubber soles: how it was in the last frame
			bool gWasFlying = false;
			int gFallSpeed = 0;
			int gBreather = 0;				// Sugar rush: a moment without running, after running into a wall
			float gSway = 0.0f;				// Seasick: how much of it
			int gFlaps = 0;					// Flap flap: since the character left the ground
			bool gJumpPressed = false;
			float gZoom = 1.0f;				// Too close

			// He's just there: always a bit behind
			const uint8 MUSIC_CARNIVAL_NIGHT_1 = 0x07;
			struct Follower
			{
				robotnikraid::Visitor mVisitor;
				bool mMusicChanged = false;
				uint8 mOriginalMusic = 0;
			};
			Follower gFollower;

			// What the roulette can come up with: nothing that attacks, so there's always just one kind of danger
			const Modifier ROULETTE_RULES[] =
			{
				Modifier::MOON_GRAVITY, Modifier::TURBO, Modifier::ICE, Modifier::WIND, Modifier::HICCUPS, Modifier::RUBBER_SOLES, Modifier::SUGAR_RUSH, Modifier::FLAPPY,
				Modifier::UPSIDE_DOWN, Modifier::MIRROR_WORLD, Modifier::MIRROR_CONTROLS, Modifier::DISCO, Modifier::LIGHTS_OUT, Modifier::SEASICK
			};
			const int NUM_ROULETTE_RULES = (int)(sizeof(ROULETTE_RULES) / sizeof(ROULETTE_RULES[0]));

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			inline bool has(Modifier modifier)  { return gToday.has(modifier) || modifier == gRoulette; }
			inline bool isWindy()  { return has(Modifier::WIND) || has(Modifier::FACE_CAM); }		// He has a fan
			inline uint8 getZone()  { return doom::isEscape() ? (uint8)(escapezone::ZONE_ACT >> 8) : gToday.mZone; }

			void callGameScript(const char* functionName, uint32 objectAddress = 0xffffb000)
			{
				// Between frames, so the game's registers are put back afterwards
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = objectAddress;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction(functionName, false);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}

			inline void die()  { callGameScript("Character.Die"); }

			void setRings(int rings)
			{
				emu().writeMemory16(0xfffffe20, (uint16)rings);								// ring_counter
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
			}

			// Super, Doom and holidays: going super takes 100 rings (or 50; there are no emeralds in a challenge otherwise), and there's no hyper form.
			// So the emeralds are only there while there are that many rings. And giant rings just give some more rings.
			inline bool hasRingRules()  { return gToday.mIsSuper || gToday.mIsDoom || gToday.isHoliday(); }

			void updateEmeralds()
			{
				EmulatorInterface& emulatorInterface = emu();
				if (!gEmeraldsTaken)
				{
					gEmeraldsTaken = true;
					gEmeralds = emulatorInterface.readMemory16(0xffffffb0);			// global.chaos_emeralds, global.super_emeralds
					gTradedEmeralds = emulatorInterface.readMemory8(0xffffffba);	// global.traded_emeralds
				}
				const uint16 rings = emulatorInterface.readMemory16(0xfffffe20);
				if (emulatorInterface.readMemory8(0xfffffe19) != 0)		// super.active
				{
					// Doom takes the rings twice as fast; the last one is left for the game, which ends it then
					if (gToday.mIsDoom && (gFrames % 60) == 0 && rings > 1)
						setRings(rings - 1);
					return;
				}

				const bool ready = (rings >= (gToday.isHoliday() ? HOLIDAY_SUPER_RINGS : SUPER_RINGS) && !doom::isEscape());
				if (ready && !gSuperReady)
				{
					RMX_LOG_INFO("Chaos Challenge: ready to go super");
					if (gToday.mIsDoom)
						doom::onSuperReady();
					AudioOut::instance().playAudioDirect(0x63, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				}
				gSuperReady = ready;
				const bool isTails = (emulatorInterface.readMemory8(0xffffb038) == 1);		// His only super form takes all 14
				emulatorInterface.writeMemory16(0xffffffb0, !ready ? 0 : isTails ? 0x0707 : 0x0700);
				emulatorInterface.writeMemory8(0xffffffba, 0);
			}

			int takeTouchedGiantRings(bool removeStars)
			{
				int taken = 0;
				EmulatorInterface& emulatorInterface = emu();
				const int characterX = emulatorInterface.readMemory16(0xffffb010);
				const int characterY = emulatorInterface.readMemory16(0xffffb014);
				const int moreX = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb018)) >> 8;		// Where they are after the next frame counts
				const int moreY = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb01a)) >> 8;
				for (uint32 address = 0xffffb0de; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					const uint32 updateAddress = emulatorInterface.readMemory32(address);
					if (updateAddress == 0x02cfa8 && removeStars && emulatorInterface.readMemory8(address + 0x05) == 0x08)
					{
						callGameScript("UnloadObject", address);		// The stars over a star post: there's no leaving Doom for a bonus stage
						continue;
					}
					if (updateAddress != 0x061682 || emulatorInterface.readMemory8(address + 0x05) != 0x02 || emulatorInterface.readMemory8(address + 0x22) < 6)
						continue;		// Not GiantRing.BaseUpdate, or not (or no longer) waiting there. It lets the character in as soon as it's all grown (8), so be faster
					const int dx = characterX - emulatorInterface.readMemory16(address + 0x10);
					const int dy = characterY - emulatorInterface.readMemory16(address + 0x14);
					if (dx < -0x24 - moreX || dx >= 0x24 + moreX || dy < -0x34 - moreY || dy >= 0x34 + moreY)		// A bit more than the ring's own size, to be faster than it
						continue;

					// Collected for good, and it goes away like after jumping into it
					const uint32 flag = (uint32)1 << (emulatorInterface.readMemory8(address + 0x2c) & 0x1f);
					emulatorInterface.writeMemory32(0xffffff92, emulatorInterface.readMemory32(0xffffff92) | flag);		// level.giantrings_clear
					emulatorInterface.writeMemory8(address + 0x05, 0x04);
					emulatorInterface.writeMemory8(address + 0x38, emulatorInterface.readMemory8(address + 0x38) | 0x20);
					++taken;
					AudioOut::instance().playAudioDirect(0xb3, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				}
				return taken;
			}

			void updateGiantRings()
			{
				const int taken = takeTouchedGiantRings(gToday.mIsDoom);
				if (taken > 0)
				{
					setRings(std::min(emu().readMemory16(0xfffffe20) + GIANT_RING_RINGS * taken, 999));
					RMX_LOG_INFO("Chaos Challenge: giant ring");
				}
			}

			// A new life in the act. The game's own "level started" call doesn't come when restarting from a star post, so this goes
			// by the character coming back
			void beginTry()
			{
				gNewTry = false;
				gFreshLife = true;
				gFrames = 0;
				gNoRings = 0;
				gRingTimer = 0;
				gHiccup = Hiccup();
				gWind = 0;
				gLight = 400.0f;
				gRoulette = Modifier::_NUM;
				gRouletteTime = 0;
				gWasInAir = false;
				gBreather = 0;
				gSway = 0.0f;
				gFlaps = 0;
				gJumpPressed = true;		// In case it's held right now
				gZoom = 1.0f;
				gFollower.mVisitor.mAge = 0;
				gFollower.mVisitor.mAlpha = 0.0f;
				robotnikraid::clear();
				chaostoys::clear();
				smokepoles::clear();
				bossguests::clearDangers();
				slotmachine::beginTry();
				facecam::beginTry();
				if (doom::isRunning())
					doom::beginTry();
				festival::beginTry();
				if (!gToday.mIsPractice)
					chaos::addTry();
			}

			void updateRoulette()
			{
				if (!gToday.has(Modifier::ROULETTE) || gFrames < INTRO_FRAMES)
					return;
				if (gRoulette != Modifier::_NUM && ++gRouletteTime < ROULETTE_FRAMES)
					return;

				EmulatorInterface& emulatorInterface = emu();
				if ((gRoulette == Modifier::TURBO || gRoulette == Modifier::ICE) && (emulatorInterface.readMemory8(0xffffb02b) & 0x04) == 0 && emulatorInterface.readMemory8(0xfffffe19) == 0)
				{
					// Back to how the game has it (global.move: speed cap, acceleration, deceleration)
					const int shift = (emulatorInterface.readMemory8(0xffffb02a) & 0x40) ? 1 : 0;
					emulatorInterface.writeMemory16(0xfffff760, (uint16)(0x0600 >> shift));
					emulatorInterface.writeMemory16(0xfffff762, (uint16)(0x000c >> shift));
					emulatorInterface.writeMemory16(0xfffff764, (uint16)(0x0080 >> shift));
				}
				Modifier next = gRoulette;
				for (int tries = 0; tries < 50; ++tries)
				{
					next = ROULETTE_RULES[random((uint32)NUM_ROULETTE_RULES)];
					const bool noGrip = (next == Modifier::ICE && gToday.has(Modifier::TURBO)) || (next == Modifier::TURBO && gToday.has(Modifier::ICE));		// Both change the same thing
					if (next != gRoulette && !gToday.has(next) && !noGrip)
						break;
				}
				gRoulette = next;
				gRouletteTime = 0;
				gHiccup = Hiccup();
				gHiccup.mNext = 60;
				gLight = 400.0f;
				gWind = 0;
				AudioOut::instance().playAudioDirect(SFX_ROULETTE, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				RMX_LOG_INFO("Chaos Roulette: " << chaos::getName(gRoulette));
			}

			// Bounces off the ground after a fall, a bit lower each time
			void updateRubberSoles(uint8 baseState, bool isFree)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const uint16 input = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const bool flatGround = std::abs((int)(int8)emulatorInterface.readMemory8(0xffffb026)) <= 0x18;
				if (gWasInAir && !gWasFlying && (flags & 0x0a) == 0 && baseState == 0x02 && isFree && flatGround && (input & (uint16)ControlsIn::Button::DOWN) == 0 && !fairplay::isInLoop())
				{
					const bool held = (input & ((uint16)ControlsIn::Button::A | (uint16)ControlsIn::Button::B | (uint16)ControlsIn::Button::C)) != 0;
					const int force = held ? clamp(gFallSpeed, 0x480, 0x800) : (gFallSpeed * 7 / 10);
					if (gFallSpeed >= 0x200 && force >= 0x1c0)
					{
						// The bubble shield's bounce, but not with that one's speed. And the shield's own animation (if there's one) stays as it is.
						const uint16 velocityX = emulatorInterface.readMemory16(0xffffb018);
						const uint8 shield = emulatorInterface.readMemory8(0xffffcce8 + 0x20);
						callGameScript("SonicLandingBubbleBounce");
						emulatorInterface.writeMemory16(0xffffb018, velocityX);
						emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)-force);
						emulatorInterface.writeMemory8(0xffffcce8 + 0x20, shield);
					}
				}
				gWasInAir = (emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0;
				gWasFlying = emulatorInterface.readMemory8(0xffffb038) != 0 && emulatorInterface.readMemory8(0xffffb02f) != 0;
				gFallSpeed = (int16)emulatorInterface.readMemory16(0xffffb01a);
			}

			// Runs on by himself to where he's facing. Ducking or looking up stops him.
			void updateSugarRush(uint8 baseState, bool isFree)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const uint16 DIRECTIONS = (uint16)ControlsIn::Button::LEFT | (uint16)ControlsIn::Button::RIGHT | (uint16)ControlsIn::Button::UP | (uint16)ControlsIn::Button::DOWN;
				const bool timeRuns = emulatorInterface.readMemory8(0xfffffe1e) != 0;		// hud.dirty.timer: not at the end of the act
				if (flags & 0x20)
					gBreather = 60;			// Pushing: a wall in the way
				else if (gBreather > 0)
					--gBreather;
				if (gFrames < INTRO_FRAMES || gBossFight || !timeRuns || baseState != 0x02 || !isFree || gBreather > 0 || (flags & 0x02) != 0 || fairplay::isWaiting())
					return;
				if ((ControlsIn::instance().getGamepad(0).mCurrentInput & DIRECTIONS) == 0)
					ControlsIn::instance().addInputFlags(0, (uint16)((flags & 0x01) ? ControlsIn::Button::LEFT : ControlsIn::Button::RIGHT));
			}

			// Another jump in the air, and another one, each a bit weaker than the one before
			void updateFlapping(uint8 baseState, bool isFree, bool inAir, bool flying)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint16 JUMP = (uint16)ControlsIn::Button::A | (uint16)ControlsIn::Button::B | (uint16)ControlsIn::Button::C;
				const bool pressed = (ControlsIn::instance().getGamepad(0).mCurrentInput & JUMP) != 0;
				const bool newPress = pressed && !gJumpPressed;
				gJumpPressed = pressed;
				if (!inAir)
					gFlaps = 0;
				else if (newPress && !flying && baseState == 0x02 && isFree && !fairplay::isInLoop())
				{
					const int force = std::max(roundToInt((float)FLAP_FORCE * std::pow(0.93f, (float)gFlaps)), 0x180);
					++gFlaps;
					if ((int16)emulatorInterface.readMemory16(0xffffb01a) > -force)
						emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)-force);
					AudioOut::instance().playAudioDirect(SFX_FLAP, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				}
			}

			// Hops out of nowhere, but never into something: they announce themselves, and only come where there's room for it
			void updateHiccups(uint8 baseState, bool isFree, bool inAir)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint16 JUMP = (uint16)ControlsIn::Button::A | (uint16)ControlsIn::Button::B | (uint16)ControlsIn::Button::C;
				const uint16 input = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const bool pressed = (input & JUMP) != 0;
				const bool newPress = pressed && !gHiccup.mWasPressed;
				gHiccup.mWasPressed = pressed;
				gHiccup.mTextTicks = std::max(gHiccup.mTextTicks - 1, 0);
				const auto say = [](const char* text, int ticks) { gHiccup.mText = text;  gHiccup.mTextTicks = ticks; };
				const auto next = [&]()
				{
					// Fewer of them on ice, where it takes a while to get going again
					const bool icy = has(Modifier::ICE) || emulatorInterface.readMemory8(0xfffffe10) == 5;		// Ice Cap
					gHiccup.mNext = icy ? (240 + (int)random(260)) : (130 + (int)random(170));
				};

				if (gHiccup.mHold > 0)
				{
					// Holding the button for a moment, for a proper jump
					--gHiccup.mHold;
					gHiccup.mWasPressed = false;		// Whoever wants to jump right now can still do it
					ControlsIn::instance().addInputFlags(0, (uint16)ControlsIn::Button::A);
					return;
				}
				if (gHiccup.mIsKick)
				{
					gHiccup.mIsKick = false;
					if (inAir)
						emulatorInterface.writeMemory8(0xffffb040, 1);		// char.jumping: from now on, it's one like all others
				}
				if (gHiccup.mIsHop)
				{
					const int velocity = (int16)emulatorInterface.readMemory16(0xffffb01a);
					if (!inAir || baseState != 0x02 || !isFree || has(Modifier::FLAPPY))
					{
						gHiccup.mIsHop = false;
					}
					else if (newPress)
					{
						// The hop didn't use up the jump
						const bool underwater = (emulatorInterface.readMemory8(0xffffb02a) & 0x40) != 0;
						const int force = underwater ? 0x380 : (emulatorInterface.readMemory8(0xffffb038) == 2) ? 0x600 : 0x680;
						if (velocity > -force)
							emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)-force);
						emulatorInterface.writeMemory8(0xffffb040, 0);
						AudioOut::instance().playAudioDirect(SFX_FLAP, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
						gHiccup.mIsHop = false;
						gHiccup.mIsKick = true;
					}
					else if (velocity > -0x400)
					{
						emulatorInterface.writeMemory8(0xffffb040, 0);		// So the next press isn't an insta-shield, a flight or a glide
					}
				}

				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				if ((flags & 0x24) != 0 || emulatorInterface.readMemory8(0xffffb03d) != 0 || (input & (uint16)ControlsIn::Button::DOWN) != 0)
					gHiccup.mCalm = 45;
				else if (inAir)
					gHiccup.mCalm = std::max(gHiccup.mCalm, 20);
				else
					gHiccup.mCalm = std::max(gHiccup.mCalm - 1, 0);

				if (gHiccup.mWarning > 0)
				{
					if (newPress || inAir)
					{
						gHiccup.mWarning = 0;
						say("GULP", 40);
						next();
					}
					else if (gHiccup.mCalm > 0 || baseState != 0x02 || !isFree)
					{
						gHiccup.mWarning = 0;
						gHiccup.mTextTicks = 0;
						gHiccup.mNext = 40;
					}
					else if (--gHiccup.mWarning == 0)
					{
						if (fairplay::isSafeToHop())
						{
							gHiccup.mHold = 4 + (int)random(10);
							gHiccup.mIsHop = true;
							say("HIC!", 36);
							gearsounds::play(gearsounds::Sound::SQUEAK);
							next();
						}
						else
						{
							gHiccup.mNext = 20;
						}
					}
					return;
				}
				if (gHiccup.mNext > 0)
				{
					--gHiccup.mNext;
				}
				else if (gFrames >= INTRO_FRAMES && gHiccup.mCalm == 0 && baseState == 0x02 && isFree && !inAir && (gFrames % 8) == 0 && fairplay::isSafeToHop())
				{
					gHiccup.mWarning = HICCUP_WARNING;
					say("UH OH", HICCUP_WARNING);
					gearsounds::play(gearsounds::Sound::SQUEAK_STEP);
				}
			}

			// Rolling on the ground gets faster and faster, but braking still works
			void updateCannonball(uint8 baseState, bool isFree, uint8 flags)
			{
				if (baseState != 0x02 || !isFree || (flags & 0x06) != 0x04 || (flags & 0x20) != 0)		// Rolling, not in the air, not pushing
					return;
				const uint16 input = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const int speed = (int16)emu().readMemory16(0xffffb01c);
				const bool braking = (input & (uint16)((speed > 0) ? ControlsIn::Button::LEFT : ControlsIn::Button::RIGHT)) != 0;
				if (!braking && std::abs(speed) >= 0x80 && std::abs(speed) < CANNONBALL_SPEED)
					emu().writeMemory16(0xffffb01c, (uint16)(int16)(speed + ((speed > 0) ? 0x18 : -0x18)));
			}

			void updateFollower(bool bossFight)
			{
				EmulatorInterface& emulatorInterface = emu();
				gFollower.mVisitor.update(bossFight ? 0.0f : 0.5f);		// There's another one of him in there

				// As the act's own music, so it also comes back after invincibility, an extra life or drowning (like in Doom)
				const uint8 current = emulatorInterface.readMemory8(0xffffff91);		// level.default_music
				if (current != MUSIC_CARNIVAL_NIGHT_1 && gFollower.mVisitor.mAge > 20 && !bossFight && emulatorInterface.readMemory8(0xfffff7aa) == 0 && emulatorInterface.readMemory8(0xfffffe1e) != 0)		// level.boss_encounter, hud.dirty.timer
				{
					gFollower.mOriginalMusic = current;
					gFollower.mMusicChanged = true;
					emulatorInterface.writeMemory8(0xffffff91, MUSIC_CARNIVAL_NIGHT_1);
					callGameScript("chooseFittingMusic");
					RMX_LOG_INFO("Chaos Challenge: he's just there (and so is the music, instead of " << rmx::hexString(current, 2) << ")");
				}
			}

			void restoreMusic()
			{
				if (gFollower.mMusicChanged && emu().readMemory8(0xffffff91) == MUSIC_CARNIVAL_NIGHT_1)
					emu().writeMemory8(0xffffff91, gFollower.mOriginalMusic);
				gFollower.mMusicChanged = false;
			}

			void updateMovement(uint8 baseState, bool isFree)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const uint8 bonus = emulatorInterface.readMemory8(0xffffb02b);
				const bool inAir = (flags & 0x02) != 0;
				const bool underwater = (flags & 0x40) != 0;
				const bool isSuper = emulatorInterface.readMemory8(0xfffffe19) != 0;
				const uint8 character = emulatorInterface.readMemory8(0xffffb038);
				const bool flying = (character != 0) && emulatorInterface.readMemory8(0xffffb02f) != 0;		// Tails' flight and Knuckles' glide have a gravity of their own

				if (has(Modifier::MOON_GRAVITY) && baseState == 0x02 && isFree && inAir && !underwater && !flying)
				{
					// The game adds 0x38 each frame: half of it back
					emulatorInterface.writeMemory16(0xffffb01a, (uint16)((int16)emulatorInterface.readMemory16(0xffffb01a) - 0x1c));
				}

				// Not over shoes (speed shoes, or the slow ones Robotnik throws) or Super Sonic
				const bool turbo = has(Modifier::TURBO);
				if ((turbo || has(Modifier::ICE)) && !isSuper && (bonus & 0x04) == 0)
				{
					const int shift = underwater ? 1 : 0;
					emulatorInterface.writeMemory16(0xfffff760, (uint16)((turbo ? 0x0c00 : 0x0600) >> shift));		// global.move: speed cap, acceleration, deceleration
					emulatorInterface.writeMemory16(0xfffff762, (uint16)((turbo ? 0x0020 : 0x0005) >> shift));
					emulatorInterface.writeMemory16(0xfffff764, (uint16)((turbo ? 0x0100 : 0x0014) >> shift));
				}

				if (has(Modifier::FACE_CAM) && !has(Modifier::WIND))
					gWind = facecam::getWind();
				if (has(Modifier::WIND))
				{
					// A gust to one side, a moment of calm, then to the other side
					const int time = gFrames % ((GUST_FRAMES + GUST_PAUSE) * 2);
					const int phase = time % (GUST_FRAMES + GUST_PAUSE);
					gWind = (phase < GUST_PAUSE || gFrames < INTRO_FRAMES) ? 0 : (time < GUST_FRAMES + GUST_PAUSE) ? 1 : -1;
				}
				if (gWind != 0 && isWindy() && baseState == 0x02 && isFree && inAir)
				{
					const int velocity = (int16)emulatorInterface.readMemory16(0xffffb018);
					if (velocity * gWind < 0x700)
						emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(velocity + gWind * 0x10));
				}

				if (has(Modifier::RUBBER_SOLES))
					updateRubberSoles(baseState, isFree);
				if (has(Modifier::SUGAR_RUSH))
					updateSugarRush(baseState, isFree);
				if (has(Modifier::FLAPPY))
					updateFlapping(baseState, isFree, inAir, flying);
				if (has(Modifier::CANNONBALL))
					updateCannonball(baseState, isFree, flags);

				if (has(Modifier::HICCUPS))
					updateHiccups(baseState, isFree, inAir);
			}

			void updateRingTimer(uint8 baseState)
			{
				EmulatorInterface& emulatorInterface = emu();
				const int rings = emulatorInterface.readMemory16(0xfffffe20);
				const bool timeRuns = emulatorInterface.readMemory8(0xfffffe1e) != 0;		// hud.dirty.timer: not at the end of the act
				if (gBossFight || !timeRuns || baseState >= 0x06)
				{
					gNoRings = 0;		// Nothing to find any more, so the countdown's message has to go as well
					return;
				}
				if (baseState != 0x02)
					return;
				if (rings > 0)
				{
					gNoRings = 0;
					if (++gRingTimer >= RING_FRAMES)
					{
						gRingTimer = 0;
						setRings(rings - 1);
					}
				}
				else if (++gNoRings >= NO_RINGS_FRAMES)
				{
					gNoRings = 0;
					die();
				}
			}

			// The banner with the day's rules, and the strip that's there after beating them: on the same see-through panel with a slanted side
			// as the pause menu. Both are painted once into a picture, and then the GPU puts the pieces of it over the game (see "setImage").
			const int PANEL_WIDTH = 240;
			const int PANEL_HEIGHT = 140;
			const int TITLE_HEIGHT = 20;
			const int OFFER_Y = 200;			// In the picture; six rows are above it
			const int OFFER_HEIGHT = 16;

			inline int getNumRows()			{ return gToday.mNumModifiers + (gToday.mIsMade ? 1 : 0); }		// A made-up act's name comes first
			inline int getRowHeight()		{ return (gToday.mNumModifiers > chaos::NUM_MODIFIERS) ? 25 : 30; }		// Five or six of them have to fit in there; their frames touch
			inline int getRowY(int row)		{ return (row < 0) ? 0 : (TITLE_HEIGHT + 1 + row * (getRowHeight() + 1)); }

			void paintPanel(Drawer& drawer, int y, int height, int panelY)
			{
				// The sprite is 240 x 140, its left side going from x = 47 at the top to 0. Below its end, it goes on in the same direction
				// (moved down by 3 pixels for each one to the left).
				constexpr uint64 PANEL = rmx::constMurmur2_64("pause_screen_lower");
				const int shift = std::max((y - panelY + height - PANEL_HEIGHT + 2) / 3, 0);
				drawer.pushScissor(Recti(0, y, PANEL_WIDTH, height));
				drawer.drawSprite(Vec2i(-shift, panelY + shift * 3), PANEL);
				drawer.popScissor();
				if (shift > 0)
					drawer.drawRect(Recti(PANEL_WIDTH - shift, y, shift, height), Color(0.0f, 0.0f, 0.0f, 131.0f / 255.0f));
			}

			void paintImage(Drawer& drawer)
			{
				const Color white(1.0f, 1.0f, 1.0f);
				const Color gold(1.0f, 0.85f, 0.2f);
				paintPanel(drawer, 0, TITLE_HEIGHT, 0);
				drawer.printText(global::mSonicFontB, Recti(45, 0, 190, TITLE_HEIGHT), journey::isRunning() ? journey::getTitle() : gToday.mIsPractice ? "Doom Practice" : gToday.mIsDoom ? "Doom Challenge" : gToday.isHoliday() ? chaos::getGreeting(gToday.mHoliday) : gToday.mIsSuper ? "Super Chaos" : "Chaos Challenge", 5,
								 gToday.mIsDoom ? Color(1.0f, 0.3f, 0.2f) : (gToday.mIsSuper || gToday.isHoliday()) ? gold : Color(1.0f, 0.7f, 0.6f));

				const int rowHeight = getRowHeight();
				const int firstRow = getNumRows() - gToday.mNumModifiers;
				if (firstRow > 0)
				{
					const int y = getRowY(0);
					const int left = 47 - (y + rowHeight) / 3 + 7;
					paintPanel(drawer, y, rowHeight, 0);
					// Long names in smaller letters, and the text in two lines if there isn't enough room for it
					const int width = PANEL_WIDTH - left - 8;
					const std::string name = madezone::getName();
					Font& nameFont = (global::mSonicFontC.getWidth(name) <= width) ? global::mSonicFontC : global::mSonicFontB;
					drawer.printText(nameFont, Recti(left + 4, y + rowHeight / 2 - 12, 0, 18), name, 1, Color(0.6f, 0.95f, 1.0f));
					drawer.printText(global::mOxyfontTiny, Recti(left + 4, y + rowHeight / 2 + 5, 0, 10), journey::isRunning() ? String(journey::getSubtitle(challenges::getZoneName(gToday.mZone))) : String(0, "Brand-new, built from %s", challenges::getZoneName(gToday.mZone)), 1, white);
				}
				for (int k = 0; k < gToday.mNumModifiers; ++k)
				{
					const int y = getRowY(firstRow + k);
					const int left = 47 - (y + rowHeight) / 3 + 7;		// Following the slanted side
					const chaos::Modifier modifier = gToday.mModifiers[k];
					paintPanel(drawer, y, rowHeight, 0);
					chaosicons::draw(drawer, modifier, left, y + (rowHeight - chaosicons::HEIGHT) / 2, 1.0f);
					drawer.printText(global::mOxyfontSmall, Recti(left + chaosicons::WIDTH + 7, y + rowHeight / 2 - 10, 0, 10), chaos::getName(modifier), 1, chaosicons::getColor(modifier, 1.0f));
					drawer.printText(global::mOxyfontTiny, Recti(left + chaosicons::WIDTH + 7, y + rowHeight / 2 + 2, 0, 10), chaos::getHint(modifier), 1, white);
				}

				paintPanel(drawer, OFFER_Y, OFFER_HEIGHT, OFFER_Y);
				drawer.printText(global::mOxyfontSmall, Recti(52, OFFER_Y + 3, 0, 10), "SELECT:", 1, gold);
				drawer.printText(global::mOxyfontTiny, Recti(100, OFFER_Y + 3, 0, 10), "Back to Robotnik's challenges", 1, white);
				if (gToday.has(Modifier::HIGH_STAKES))
					slotmachine::paintTexts(drawer);
			}

			// All of the roulette's rules, for when it's their turn: on the picture's right side, in two columns
			const int LABEL_WIDTH = 132;
			const int LABEL_HEIGHT = 26;
			inline Recti getRouletteLabel(int index)  { return Recti((index % 2) * (LABEL_WIDTH + 2), (index / 2) * (LABEL_HEIGHT + 1), LABEL_WIDTH, LABEL_HEIGHT); }

			void paintRouletteLabels(Drawer& drawer)
			{
				for (int k = 0; k < NUM_ROULETTE_RULES; ++k)
				{
					const Recti rect = getRouletteLabel(k);
					// Slanted like the other panels
					for (int y = 0; y < LABEL_HEIGHT; y += 3)
						drawer.drawRect(Recti(rect.x + (LABEL_HEIGHT - y) / 3, rect.y + y, rect.width - (LABEL_HEIGHT - y) / 3, std::min(3, LABEL_HEIGHT - y)), Color(0.0f, 0.0f, 0.0f, 131.0f / 255.0f));
					chaosicons::draw(drawer, ROULETTE_RULES[k], rect.x + 11, rect.y + 1, 1.0f);
					drawer.printText(global::mOxyfontSmall, Recti(rect.x + 11 + chaosicons::WIDTH + 6, rect.y + 8, 0, 10), chaos::getName(ROULETTE_RULES[k]), 1, chaosicons::getColor(ROULETTE_RULES[k], 1.0f));
				}
			}

			void showRoulette(int width, int top)
			{
				int index = 0;
				while (index < NUM_ROULETTE_RULES - 1 && ROULETTE_RULES[index] != gRoulette)
					++index;
				// Slides in with a new rule, and it blinks when the next one is about to come
				const int left = ROULETTE_FRAMES - gRouletteTime;
				const float in = saturate((float)gRouletteTime / 12.0f);
				if (left < 120 && ((left / 10) & 1) != 0)
					return;
				const Recti rect = getRouletteLabel(index);
				const int away = roundToInt((1.0f - in) * (1.0f - in) * (float)LABEL_WIDTH);
				const int x = has(Modifier::MIRROR_WORLD) ? -away : (width - LABEL_WIDTH + away);		// The score is on the right side there
				n3ds::gpu::addImagePart(doom::PICTURE_X + rect.x, rect.y, rect.width, rect.height, (float)x, (float)(top + 4));
			}

			void makeImage(Drawer& drawer)
			{
				// Painted on black and on white: the difference tells how see-through each pixel is, and the one on black is already the
				// color multiplied with that. In two halves, as nothing can be painted beyond the screen's size.
				const int PAINTED_WIDTH = n3ds::gpu::IMAGE_WIDTH;
				const int PAINTED_HEIGHT = n3ds::gpu::IMAGE_HEIGHT;
				std::vector<uint32> pixels((size_t)(PAINTED_WIDTH * PAINTED_HEIGHT), 0);
				const bool withRoulette = gToday.has(Modifier::ROULETTE);
				const bool withFaceCam = gToday.has(Modifier::FACE_CAM);
				for (int half = 0; half < ((gToday.mIsDoom || withRoulette || withFaceCam) ? 2 : 1); ++half)
				{
					const int width = (half == 0) ? PANEL_WIDTH : doom::PICTURE_WIDTH;
					const int height = (half != 0) ? doom::PICTURE_HEIGHT : gToday.has(Modifier::HIGH_STAKES) ? 240 : (OFFER_Y + OFFER_HEIGHT);
					Bitmap painted[2];
					for (int k = 0; k < 2; ++k)
					{
						DrawerTexture texture;
						texture.setupAsRenderTarget(width, height);
						const Recti rect(0, 0, width, height);
						drawer.setRenderTarget(texture, rect);
						drawer.drawRect(rect, (k == 0) ? Color(0.0f, 0.0f, 0.0f) : Color(1.0f, 1.0f, 1.0f));
						if (half == 0)
							paintImage(drawer);
						else if (withRoulette)
							paintRouletteLabels(drawer);
						else if (withFaceCam)
							facecam::paintTexts(drawer);
						else
							doom::paintTexts(drawer);
						drawer.setWindowRenderTarget(FTX::screenRect());
						drawer.performRendering();
						painted[k] = texture.accessBitmap();
					}
					if (painted[0].getWidth() != width || painted[0].getHeight() != height || painted[1].getPixelCount() != painted[0].getPixelCount())
						return;

					const uint32* onBlack = painted[0].getData();
					const uint32* onWhite = painted[1].getData();
					const int left = (half == 0) ? 0 : doom::PICTURE_X;
					for (int y = 0; y < height; ++y)
					{
						for (int x = 0; x < width; ++x)
						{
							const int k = x + y * width;
							const int through = (int)((onWhite[k] >> 8) & 0xff) - (int)((onBlack[k] >> 8) & 0xff);
							pixels[(size_t)(left + x + y * PAINTED_WIDTH)] = (onBlack[k] & 0xffffff) | ((uint32)(255 - clamp(through, 0, 255)) << 24);
						}
					}
				}
				if (gToday.mIsDoom)
					doom::paintPixels(pixels.data(), PAINTED_WIDTH, PAINTED_HEIGHT);
				else if (!gToday.isHoliday())
					chaostoys::paintPixels(pixels.data(), PAINTED_WIDTH, PAINTED_HEIGHT);
				if (withFaceCam)
					facecam::paintPixels(pixels.data(), PAINTED_WIDTH, PAINTED_HEIGHT);
				if (gToday.has(Modifier::HIGH_STAKES))
					slotmachine::paintPixels(pixels.data(), PAINTED_WIDTH, PAINTED_HEIGHT);
				if (gToday.isHoliday())
					festival::paintPixels(pixels.data(), PAINTED_WIDTH, PAINTED_HEIGHT);
				n3ds::gpu::setImage((const uint32_t*)pixels.data(), PAINTED_WIDTH, PAINTED_HEIGHT);
			}

			void showIntro(int width, int top, int frames, int length)
			{
				const float out = saturate((float)(frames - (length - 15)) / 15.0f);
				for (int k = -1; k < getNumRows(); ++k)
				{
					// One after the other, sliding in from the side; and out again
					const float in = saturate(((float)frames - ((k < 0) ? 0.0f : (10.0f + k * 12.0f))) / 15.0f);
					const int offset = roundToInt(((1.0f - in) * (1.0f - in) + out * out) * (float)PANEL_WIDTH);
					if (offset < PANEL_WIDTH)
						n3ds::gpu::addImagePart(0, getRowY(k), PANEL_WIDTH, (k < 0) ? TITLE_HEIGHT : getRowHeight(), (float)(width - PANEL_WIDTH + offset), (float)(top + getRowY(k)));
				}
			}

			void showOffer(int width, int top)
			{
				const float in = saturate(std::min((float)(OFFER_FRAMES - gOfferFrames - 30), (float)gOfferFrames) / 15.0f);
				if (in > 0.0f)
					n3ds::gpu::addImagePart(0, OFFER_Y, PANEL_WIDTH, OFFER_HEIGHT, (float)(width - PANEL_WIDTH + roundToInt((1.0f - in) * (1.0f - in) * 200.0f)), (float)top);
			}

			void updateOffer()
			{
				const bool pressed = InputManager::instance().getController(0).Back.isPressed();
				if (pressed && !gSelectPressed && !gLeaving && gOfferFrames < OFFER_FRAMES - 30)
				{
					RMX_LOG_INFO("Chaos Challenge: back to the challenges");
					gLeaving = true;
					GameApp::instance().getGameView().startFadingOut();
				}
				gSelectPressed = pressed;
				if (gOfferFrames > 0 && !gLeaving)
					--gOfferFrames;
			}

			bool isHouseWinning()
			{
				if (!has(Modifier::HIGH_STAKES) || slotmachine::isPaid())
					return false;
				RMX_LOG_INFO("Chaos Challenge: not enough rings, so it doesn't count");
				GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, "The house wins",
													   String(0, "You never had %d rings at once, so this one doesn't count. Double or nothing?", slotmachine::GOAL).toStdString());
				return true;
			}

			bool giveReward()
			{
				if (!chaos::beat(gToday.mDate))
					return false;
				// In A.I.R.'s own window for achievements
				if (gToday.isHoliday())
					GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, chaos::getGreeting(gToday.mHoliday),
														   String(0, "+%u XP, five vouchers, a Chaos Emerald and a Bonus Box! Enjoy the holiday.", (unsigned)gToday.getXp()).toStdString());
				else
					GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, gToday.mIsSuper ? "Super Chaos beaten" : "Chaos beaten",
														   String(0, "+%u XP, %s! Come back tomorrow for more.", (unsigned)gToday.getXp(), gToday.mIsSuper ? "three Robotnik vouchers" : "a Robotnik voucher and a Chaos Emerald").toStdString());
				return true;
			}

			void onMadeActGate()
			{
				gMadeItThere = true;
				madezone::onGate();
				robotnikraid::clear();
				emu().writeMemory8(0xfffffe1e, 0);		// hud.dirty.timer: the time stops
				AudioOut::instance().playAudioDirect(0xb8, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);		// The signpost
				AudioOut::instance().playAudioDirect(0x29, AudioOut::SoundRegType::JINGLE, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);		// Act clear
				const int seconds = emu().readMemory8(0xfffffe23) * 60 + emu().readMemory8(0xfffffe24);
				RMX_LOG_INFO("Act Machine: through the gate after " << seconds << " seconds");
				if (journey::isRunning())
				{
					journey::onGate();
					return;
				}
				if (!isHouseWinning())
				{
					giveReward();
				}
				gEscaped = 8 * 60;
				gOfferFrames = OFFER_FRAMES;
				gSelectPressed = true;
			}

			void onEscaped()
			{
				// The end of a Doom challenge
				if (gToday.mIsPractice)
				{
					GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, "Practice makes perfect",
														   "You'd have made it! Nothing to win here, but on a real Doom day, all this counts.");
				}
				else if (chaos::beat(gToday.mDate))
				{
					GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, "Doom beaten",
														   String(0, "+%u XP, %u Robotnik vouchers and a Super Emerald! Even Robotnik is impressed.", (unsigned)gToday.getXp(), (unsigned)gToday.getVouchers()).toStdString());
				}
				gEscaped = 9 * 60;
				gOfferFrames = OFFER_FRAMES;
				gSelectPressed = true;
			}

			void drawWind(int width, int height)
			{
				for (int k = 0; k < 9; ++k)
				{
					const int speed = 7 + (k * 5) % 6;
					const int length = 18 + (k * 13) % 30;
					const int range = width + 120;
					int x = (gFrames * speed + k * 97) % range - 60;
					if (gWind < 0)
						x = width - x - length;
					n3ds::gpu::addStreak((float)x, (float)(30 + (k * 47) % (height - 50)), (float)length);
				}
			}

			uint32 getMoonlightTint()
			{
				// A violet night comes up slowly; dark, but everything can still be seen
				const float night = saturate((float)(gFrames - INTRO_FRAMES) / 120.0f);
				const auto channel = [night](float value)  { return (uint32)roundToInt((1.0f + (value - 1.0f) * night) * 255.0f); };
				return 0xff000000 | (channel(0.95f) << 16) | (channel(0.52f) << 8) | channel(0.68f);
			}

			uint32 getDiscoTint(float strength = 1.0f)
			{
				// Soft colors, slowly going round
				const float phase = (float)gFrames * 0.02f;
				uint32 tint = 0xff000000;
				for (int k = 0; k < 3; ++k)
				{
					const float value = 1.0f - strength * (0.28f - 0.28f * std::sin(phase + (float)k * 2.094f));
					tint |= (uint32)roundToInt(value * 255.0f) << (k * 8);
				}
				return tint;
			}
		}

		uint16 getStartZoneAct()
		{
			const chaos::Daily& daily = gPracticeNext ? gPractice : chaos::get();
			return (daily.mIsDoom && daily.mEscaping) ? escapezone::ZONE_ACT : (uint16)(((uint16)daily.mZone << 8) | daily.mAct);
		}

		void preparePractice(int act)
		{
			gPractice = chaos::makeDoomPractice(std::max(act, PRACTICE_RANDOM), (uint32)svcGetSystemTick());
			gPractice.mEscaping = (act == PRACTICE_ESCAPE);
			gPracticeNext = true;
		}

		void prepareMadeAct(int theme, machine::Journey kind)
		{
			journey::prepare(kind, theme);
			gPractice = journey::getAct();
			gPracticeNext = true;
		}

		void cancelPractice()
		{
			gPracticeNext = false;
			journey::cancel();
		}

		void start(uint8 characters)
		{
			const bool isJourney = !gStartingEscape && gPracticeNext && gPractice.mIsMade;
			gToday = gStartingEscape ? gToday : gPracticeNext ? gPractice : chaos::get();		// The escape belongs to the day it all started, even if it's past midnight
			gCharacters = characters;
			gToEscape = 0;
			gEscaped = 0;
			gMadeItThere = false;
			if (gToday.mIsMade && !(isJourney ? journey::install() : madezone::install(gToday.mTheme, gToday.mSeed)))
				gToday.mIsMade = false;		// Then it's the zone's own act
			if (isJourney && gToday.mIsMade)
				journey::start();
			if (gToday.mIsDoom)
				doom::start(gToday, gStartingEscape || gToday.mEscaping);
			gStartingEscape = false;
			gPracticeNext = false;
			festival::start(gToday.mHoliday);
			smokepoles::clear();
			bossguests::clearDangers();
			slotmachine::start();
			facecam::start();
			gFollower = Follower();
			gRunning = true;
			gNewTry = true;
			gFrames = 0;
			gFreshLife = false;
			gHasFrameNumber = false;
			robotnikraid::clear();
			gRoulette = Modifier::_NUM;
			chaosicons::preload(gToday);
			gImageMade = false;
			std::string list;
			for (int k = 0; k < gToday.mNumModifiers; ++k)
				list += std::string((k == 0) ? "" : ", ") + chaos::getName(gToday.mModifiers[k]);
			RMX_LOG_INFO((gToday.mIsDoom ? (doom::isEscape() ? "Doom escape" : "Doom challenge") : gToday.mIsSuper ? "Super Chaos Challenge" : "Chaos Challenge") << ": zone " << (int)gToday.mZone << " act " << (gToday.mAct + 1) << (gToday.mIsMade ? " (made up)" : "") << " with " << list);
		}

		void stop()
		{
			if (gRunning)
			{
				robotnikraid::clear();
				smokepoles::clear();
				bossguests::clearDangers();
				restoreMusic();
			}
			doom::stop();
			abduction::stop();
			festival::stop();
			journey::stop();
			if (!zonehuntshow::isInMadeAct())
				madezone::remove();
			if (gEmeraldsTaken)
			{
				// For the acts after this
				emu().writeMemory16(0xffffffb0, gEmeralds);
				emu().writeMemory8(0xffffffba, gTradedEmeralds);
			}
			gEmeraldsTaken = false;
			gSuperReady = false;
			gRoulette = Modifier::_NUM;
			gRunning = false;
			gOfferFrames = 0;
			gLeaving = false;
			gToEscape = 0;
			gEscaped = 0;
		}

		void skipLevelIntro()
		{
			EmulatorInterface& emulatorInterface = emu();
			// Sonic's long flight to Angel Island: skipped, just like with the START button
			if (emulatorInterface.readMemory8(0xfffff600) == 0x0c && emulatorInterface.readMemory16(0xfffffe10) == 0 && emulatorInterface.readMemory8(0xfffffe2a) == 0)		// checkpoint.number
			{
				RMX_LOG_INFO("The intro of the act gets skipped");
				emulatorInterface.writeMemory32(0xfffffe22, 0);			// timer.alldata
				emulatorInterface.writeMemory8(0xfffffe2a, 1);			// checkpoint.number
				emulatorInterface.writeMemory16(0xfffffe2e, 0x13a0);	// checkpoint.x
				emulatorInterface.writeMemory16(0xfffffe30, 0x041a);	// checkpoint.y
				callGameScript("Checkpoint.SaveCurrentState");
				emulatorInterface.writeMemory16(0xfffffe3c, 0x1308);	// checkpoint.camera.x
				emulatorInterface.writeMemory16(0xfffffe3e, 0x0390);	// checkpoint.camera.y
				emulatorInterface.writeMemory16(0xfffffe02, 1);			// level.restart
			}
		}

		int takeGiantRings(bool removeStars)	{ return takeTouchedGiantRings(removeStars); }
		bool isRunning()		{ return gRunning; }
		bool isMadeAct()		{ return gRunning && gToday.mIsMade; }
		bool allowsPranks()		{ return isMadeAct() && !journey::isBusy(); }
		bool wantsEggRobos()	{ return gRunning && has(Modifier::EGG_ROBOS); }
		bool wantsShadow()		{ return gRunning && (has(Modifier::SHADOW) || wantsTwins()); }
		bool wantsTwins()		{ return gRunning && has(Modifier::EVIL_TWINS) && !doom::isEscape() && gToEscape == 0; }
		bool wantsMecha()		{ return gRunning && has(Modifier::MECHA_HUNT) && !doom::isEscape() && gToEscape == 0; }

		void onControls(bool allowed)
		{
			if (gOfferFrames > 0)
			{
				if (allowed)
					updateOffer();
				else
					stop();
			}
			if (!gRunning)
				return;
			if (!allowed)
			{
				RMX_LOG_INFO("Chaos Challenge: left");
				gStartingEscape = false;
				stop();
				return;
			}

			if (pranks::isGone())			// Off to somewhere else because of a friend. All of it goes on after that
				return;

			// Wrong way: left and right change places
			if (has(Modifier::MIRROR_CONTROLS) && emu().readMemory16(0xfffff63a) == 0)		// Not in the pause menu (global.game.paused)
			{
				ControlsIn::Gamepad& gamepad = ControlsIn::instance().getGamepad(0);
				const uint16 LEFT = (uint16)ControlsIn::Button::LEFT;
				const uint16 RIGHT = (uint16)ControlsIn::Button::RIGHT;
				const uint16 input = gamepad.mCurrentInput;
				gamepad.mCurrentInput = (uint16)((input & ~(LEFT | RIGHT)) | ((input & LEFT) ? RIGHT : 0) | ((input & RIGHT) ? LEFT : 0));
			}

			// Only with new frames of the game, in the level (not in a bonus or special stage), and not in cutscenes
			EmulatorInterface& emulatorInterface = emu();
			if ((int8)emulatorInterface.readMemory8(0xfffff711) == 0)		// global.level_started: the level gets loaded again
			{
				robotnikraid::clear();
				chaostoys::clear();
				smokepoles::clear();
				bossguests::clearDangers();
				facecam::clear();
				doom::clear();
				festival::clear();
				journey::onLoading();
				if (emulatorInterface.readMemory8(0xffffff97) == 0)		// global.in_extra_stage
					gNewTry = true;		// Restarted from the pause menu; coming back from a bonus stage goes on with the same try

				skipLevelIntro();
			}
			if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0 ||		// global.level_started
				(emulatorInterface.readMemory8(0xffffee4e) != getZone() && gToEscape == 0))		// global.zone_act.apparent
				return;
			const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);		// level.framecounter
			const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
			gHasFrameNumber = true;
			gFrameNumber = frameNumber;
			if (!newFrame)
				return;
			madezone::update();
			++gFrames;		// (also while losing a life, for what's moving on the screen)
			if ((gFrames % 16) == 1)
				gBossFight = n3ds::isBossFight();
			doom::updateAlways();
			abduction::update();
			if (gToEscape > 0 && --gToEscape == 0)
			{
				RMX_LOG_INFO("Doom: on to the escape");
				gStartingEscape = true;
				GameApp::instance().getGameView().startFadingOut(0.2f);
			}
			if (gEscaped > 0 && --gEscaped == 0 && !gLeaving)
			{
				gLeaving = true;
				GameApp::instance().getGameView().startFadingOut();
			}

			const uint8 baseState = emulatorInterface.readMemory8(0xffffb005);
			const bool isFree = emulatorInterface.readMemory8(0xffffb02e) == 0 && (int8)emulatorInterface.readMemory8(0xfffff7ca) == 0;		// char.control_flags, player1.control_override
			if (baseState < 0x02)
				return;
			if (journey::update(baseState))
			{
				if (journey::isArriving())
					gFrames = 0;		// The rules can wait until the character is there
				return;
			}
			if (gMadeItThere)
				return;
			if (gToday.mIsMade && baseState < 0x06 && madezone::isAtGate(emulatorInterface.readMemory16(0xffffb010)))
			{
				onMadeActGate();
				return;
			}
			if (baseState >= 0x06)
			{
				gNewTry = true;		// Lost a life: nobody left to go after, so off they all go
				if (doom::isRunning())
					doom::updateWhileDying();
				festival::update(true);
				if (has(Modifier::ROBOTNIK))
					robotnikraid::update(true);
				if (has(Modifier::FACE_CAM))
					facecam::updateWhileDying();
				return;
			}
			if (gNewTry)
				beginTry();

			if (hasRingRules())
			{
				updateEmeralds();
				updateGiantRings();
			}
			updateRoulette();
			updateMovement(baseState, isFree);
			if (doom::isRunning())
			{
				gFreshLife = false;
				const doom::Result result = doom::update(gBossFight);
				if (result == doom::Result::DIE)
					die();
				else if (result == doom::Result::ESCAPED)
					onEscaped();
				return;
			}

			if (has(Modifier::RING_TIMER))
			{
				if (gFreshLife)
					setRings(std::max<int>(emulatorInterface.readMemory16(0xfffffe20), START_RINGS));
				updateRingTimer(baseState);
			}
			if (gFreshLife && (has(Modifier::HOT_FLOOR) || has(Modifier::SMOKE_POLES) || has(Modifier::TIMBER) || has(Modifier::BOWLING) || has(Modifier::HEAT_ARMS)))
				setRings(std::max<int>(emulatorInterface.readMemory16(0xfffffe20), SOME_RINGS));
			if (has(Modifier::HIGH_STAKES))
			{
				if (gFreshLife)
					setRings(std::max<int>(emulatorInterface.readMemory16(0xfffffe20), slotmachine::START_RINGS));
				if (gFrames >= INTRO_FRAMES)
					slotmachine::update(gBossFight);
			}
			if (festival::isRunning())
			{
				if (gFreshLife)
					setRings(std::max<int>(emulatorInterface.readMemory16(0xfffffe20), HOLIDAY_START_RINGS));
				festival::update(gBossFight || (int8)emulatorInterface.readMemory8(0xfffff7ca) != 0 || emulatorInterface.readMemory8(0xfffffe1e) == 0);		// player1.control_override, hud.dirty.timer
			}
			gFreshLife = false;

			const bool quiet = gBossFight || gFrames < INTRO_FRAMES || (int8)emulatorInterface.readMemory8(0xfffff7ca) != 0 || emulatorInterface.readMemory8(0xfffffe1e) == 0;		// player1.control_override, hud.dirty.timer
			if (has(Modifier::FACE_CAM))
			{
				facecam::Situation situation;
				situation.mBossFight = gBossFight;
				situation.mQuiet = quiet;
				situation.mFinished = emulatorInterface.readMemory8(0xfffffe1e) == 0;
				situation.mOwnThrower = has(Modifier::ROBOTNIK);
				situation.mWindy = has(Modifier::WIND);
				facecam::update(situation);
			}
			if (has(Modifier::ONE_HIT) && baseState == 0x04)		// base_state.HURT
			{
				die();
				return;
			}
			if (has(Modifier::ROBOTNIK))
				robotnikraid::update(gBossFight || (int8)emulatorInterface.readMemory8(0xfffff7ca) != 0);
			if (has(Modifier::BUMPERS))
				chaostoys::updateBumpers(quiet);
			if (has(Modifier::HOT_FLOOR))
				chaostoys::updateHotFloor(quiet);
			if (has(Modifier::SMOKE_POLES) && smokepoles::update(quiet))
			{
				die();
				return;
			}
			for (int k = 0; k < (int)bossguests::Kind::_NUM; ++k)
			{
				if (has((Modifier)((int)Modifier::TIMBER + k)))
					bossguests::updateDanger((bossguests::Kind)k, quiet);
			}
			if (has(Modifier::JUST_ROBOTNIK))
				updateFollower(gBossFight);
		}

		void onPostFrame()
		{
			if (pranks::isGone())
				return;
			if (gRunning && has(Modifier::ROBOTNIK))
				robotnikraid::draw();
			else if (gRunning && has(Modifier::FACE_CAM))
				facecam::draw();
			if (gRunning && has(Modifier::SMOKE_POLES))
				smokepoles::draw();
			if (gRunning)
				bossguests::drawDangers();
			if (gRunning && has(Modifier::JUST_ROBOTNIK))
				gFollower.mVisitor.draw();
			if (gRunning && doom::isRunning())
			{
				doom::draw();
				abduction::draw();
			}
			if (gRunning)
				festival::draw();
			if (gRunning && gToday.mIsMade)
				madezone::draw();
			if (gRunning)
				journey::draw();
		}

		bool onActCompleted(uint8 zone, uint8 act)
		{
			if (!gRunning || gToday.mIsMade || zone != gToday.mZone || act != gToday.mAct || doom::isEscape())
				return false;
			if (gToday.mIsDoom)
			{
				// No reward yet: first the results, and then there's a way out to be found
				if (gToEscape == 0)
				{
					if (!gToday.mIsPractice)
						chaos::reachEscape(gToday.mDate);
					doom::onActCompleted();
					abduction::start();
					gToEscape = abduction::ACT_FRAMES;
				}
				return false;
			}
			if (isHouseWinning())
			{
				stop();
				gOfferFrames = OFFER_FRAMES;
				gSelectPressed = true;
				return false;
			}
			const bool rewarded = giveReward();
			stop();
			gOfferFrames = OFFER_FRAMES;
			gSelectPressed = true;		// In case it's held right now
			return rewarded;
		}

		void render(Drawer& drawer, int width, int height, bool playing, bool paused)
		{
			const bool gone = pranks::isGone();
			const bool inLevel = gRunning && playing && !gone && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && (emu().readMemory8(0xffffee4e) == getZone() || gToEscape > 0);
			const bool effects = inLevel && gFrames >= INTRO_FRAMES;		// So the messages can be read first
			// The whole screen's effects stay on while the level fades out (game mode 0x8c)
			const bool screenEffects = gRunning && playing && !gone && !journey::isDone() && gFrames >= INTRO_FRAMES && (emu().readMemory8(0xfffff600) & 0x7f) == 0x0c && emu().readMemory8(0xffffee4e) == gToday.mZone;
			uint32 tint = (screenEffects && has(Modifier::DISCO)) ? getDiscoTint() : (screenEffects && gToday.mHoliday == chaos::Holiday::HALLOWEEN) ? getMoonlightTint() : 0xffffffff;
			if (screenEffects && has(Modifier::FACE_CAM) && facecam::getDisco() > 0.0f)
				tint = getDiscoTint(facecam::getDisco());
			bool flipX = screenEffects && has(Modifier::MIRROR_WORLD);
			bool flipY = screenEffects && has(Modifier::UPSIDE_DOWN);
			if (inLevel && doom::isRunning())
				doom::getEffects(tint, flipX, flipY);
			const bool pausedInDoom = paused && gRunning && doom::isRunning() && emu().readMemory8(0xfffff600) == 0x0c && emu().readMemory8(0xffffee4e) == getZone();
			if (pausedInDoom)
			{
				// It stays dark behind the pause menu, but that has to be readable
				doom::getEffects(tint, flipX, flipY);
				flipX = flipY = false;
			}
			n3ds::gpu::setEffects(tint, flipX, flipY);
			gSway = (screenEffects && has(Modifier::SEASICK)) ? std::min(gSway + 0.01f, 1.0f) : 0.0f;
			const float seaTime = (float)gFrames * 0.03f;
			n3ds::gpu::setSway(gSway * (0.055f * std::sin(seaTime) + 0.02f * std::sin(seaTime * 2.3f)), gSway * 3.0f, seaTime * 2.0f);
			const bool looksCloser = has(Modifier::FACE_CAM) && facecam::getZoom() > 1.0f;
			if (screenEffects && (has(Modifier::TOO_CLOSE) || looksCloser) && (inLevel || emu().readMemory8(0xfffff600) == 0x8c))		// Not the act's title card
			{
				gZoom = looksCloser ? facecam::getZoom() : std::min(gZoom + 0.008f, CLOSE_UP);
				const int x = (int16)(emu().readMemory16(0xffffb010) - emu().readMemory16(0xffffee80));
				const int border = (height - VideoOut::instance().getScreenHeight()) / 2;
				const int y = (int16)(emu().readMemory16(0xffffb014) - emu().readMemory16(0xffffee84)) + border;
				n3ds::gpu::setZoom(gZoom, (float)x, (float)y, (float)border);
			}
			else
			{
				n3ds::gpu::setZoom(1.0f);
			}
			n3ds::gpu::clearStreaks();
			n3ds::gpu::setLight(false);
			n3ds::gpu::clearImageParts();
			const int pictureTop = (height - VideoOut::instance().getScreenHeight()) / 2;		// The game's picture is a bit lower than the screen
			if (gRunning && !gImageMade)
			{
				gImageMade = true;		// While the act is still loading
				makeImage(drawer);
			}

			if (gRunning && gStartingEscape && GameApp::instance().getGameView().isFadedOut())
			{
				if (abduction::renderScene(drawer, width, height))
					return;
				const uint8 characters = gCharacters;
				Game::instance().startIntoLevel(Game::Mode::ACT_SELECT, 0, escapezone::ZONE_ACT, characters, true);
				GameApp::instance().getGameView().setFadedIn();
				return;
			}
			if (doom::isRunning())
			{
				if (pausedInDoom)
					doom::renderPaused();
				else
					doom::render(width, height, pictureTop, inLevel);
				if (inLevel && doom::isIntroOver() && doom::getRulesFrame() < DOOM_RULES_FRAMES)
					showIntro(width, pictureTop, doom::getRulesFrame(), DOOM_RULES_FRAMES);
			}
			if (playing && gRunning)
				abduction::renderAct(drawer, width, height, pictureTop);
			if (gLeaving && GameApp::instance().getGameView().isFadedOut())
			{
				stop();
				Game::instance().returnToMainMenu();
				return;
			}
			switch (gRunning ? journey::render(drawer, width, height, pictureTop, inLevel) : journey::Wish::NOTHING)
			{
				case journey::Wish::NEXT_ACT:
				{
					gPractice = journey::getAct();
					gPracticeNext = true;
					const uint8 characters = gCharacters;
					Game::instance().startIntoLevel(Game::Mode::ACT_SELECT, 0, getStartZoneAct(), characters, true);
					GameApp::instance().getGameView().setFadedIn();
					return;
				}
				case journey::Wish::LEAVE:
					stop();
					Game::instance().returnToMainMenu();
					return;
				default:
					break;
			}
			if (gOfferFrames > 0 && playing)
				showOffer(width, pictureTop);

			if (inLevel)
			{
				Vec2i messagePosition(width / 2, 60);
				festival::render(width, height, pictureTop, gFrames);
				if (gWind != 0 && isWindy())
					drawWind(width, height);
				if (has(Modifier::HICCUPS) && gHiccup.mTextTicks > 0)
				{
					const int x = (int16)(emu().readMemory16(0xffffb010) - emu().readMemory16(0xffffee80));
					const int y = (int16)(emu().readMemory16(0xffffb014) - emu().readMemory16(0xffffee84)) + pictureTop;
					const bool isComing = (gHiccup.mWarning > 0);
					const int shake = isComing ? (((gHiccup.mTextTicks / 3) & 1) ? 1 : -1) : 0;
					const Color color = isComing ? Color(1.0f, 1.0f, 1.0f) : Color(1.0f, 0.85f, 0.25f, saturate((float)gHiccup.mTextTicks / 10.0f));
					drawer.printText(global::mSonicFontC, Recti(x - 60 + shake, clamp(y - 48, 30, height - 30), 120, 18), gHiccup.mText, 5, color);
				}
				if (has(Modifier::BUMPERS) || has(Modifier::HOT_FLOOR))
					chaostoys::render(pictureTop);
				if (has(Modifier::FACE_CAM) && gFrames >= INTRO_FRAMES)
					facecam::render(width, height, pictureTop);
				if (gRoulette != Modifier::_NUM)
					showRoulette(width, pictureTop);
				if (has(Modifier::HIGH_STAKES) && gFrames >= INTRO_FRAMES)
					slotmachine::render(width, pictureTop, VideoOut::instance().getScreenHeight(), has(Modifier::MIRROR_WORLD));

				if (effects && has(Modifier::LIGHTS_OUT))
				{
					// The dark closing in around the character; more light in boss fights
					// The stars of invincibility light everything up, until shortly before they're gone; a super form glows a bit, too
					float target = gBossFight ? 110.0f : 74.0f;
					float brighter = 1.5f;
					if ((emu().readMemory8(0xffffb02b) & 0x02) != 0 && emu().readMemory8(0xffffb035) > 8)
					{
						target = 480.0f;
						brighter = 10.0f;
					}
					else if (emu().readMemory8(0xfffffe19) != 0)
					{
						target += 50.0f;
						brighter = 4.0f;
					}
					gLight += clamp(target - gLight, -5.0f, brighter);
					const int offsetY = (height - VideoOut::instance().getScreenHeight()) / 2;
					const int x = (int16)(emu().readMemory16(0xffffb010) - emu().readMemory16(0xffffee80));
					const int y = (int16)(emu().readMemory16(0xffffb014) - emu().readMemory16(0xffffee84)) + offsetY;
					if (std::abs(x) < 1000 && std::abs(y) < 1000)
					{
						n3ds::gpu::setLight(true, (float)x, (float)y, gLight);
						messagePosition.set(x, y - 48);		// Where it can be seen
					}
				}

				if (gFrames < INTRO_FRAMES && gFrames > 0 && !gToday.mIsDoom)
					showIntro(width, pictureTop, gFrames, INTRO_FRAMES);

				if (smokepoles::isCaught() && ((gFrames / 10) % 3) != 2)
				{
					// How to get rid of it, right over them
					const int x = (int16)(emu().readMemory16(0xffffb010) - emu().readMemory16(0xffffee80));
					const int y = (int16)(emu().readMemory16(0xffffb014) - emu().readMemory16(0xffffee84)) + pictureTop;
					drawer.printText(global::mSonicFontC, Recti(clamp(x, 80, width - 80), std::max(y - 46, 40), 0, 18), "SHAKE IT OFF", 5, Color(1.0f, 0.75f, 0.95f));
				}
				if (gNoRings > 0)
				{
					const int seconds = (NO_RINGS_FRAMES - gNoRings + 59) / 60;
					const bool flash = ((gNoRings / 15) & 1) == 0;
					drawer.printText(global::mSonicFontC, Recti(messagePosition.x, messagePosition.y, 0, 18), String(0, has(Modifier::LIGHTS_OUT) ? "RING  %d" : "FIND A RING  %d", seconds), 5, flash ? Color(1.0f, 0.3f, 0.25f) : Color(1.0f, 1.0f, 1.0f));
				}
			}
		}
	}
}

#endif
