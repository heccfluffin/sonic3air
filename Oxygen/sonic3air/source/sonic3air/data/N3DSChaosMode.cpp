/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge while it's being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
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
			const int WON_FRAMES = 300;
			const int START_RINGS = 40;				// Ring timer
			const int RING_FRAMES = 100;			// A ring gone this often
			const int NO_RINGS_FRAMES = 10 * 60;	// This long to find a new one
			const int GUST_FRAMES = 5 * 60;
			const int GUST_PAUSE = 90;

			bool gRunning = false;
			chaos::Daily gToday;			// As it was at the start (the day may change while playing)
			int gFrames = 0;				// Frames of the game since the act (re)started
			int gWonFrames = 0;
			bool gHasFrameNumber = false;
			uint16 gFrameNumber = 0;
			bool gFreshLife = false;		// The first frame of a try
			bool gNewTry = true;			// False when coming back from a bonus stage
			int gNoRings = 0;
			int gRingTimer = 0;
			int gHiccup = 0;				// Until the next one; negative while the button is held for him
			int gWind = 0;					// -1 to the left, 1 to the right
			bool gBossFight = false;
			float gLight = 0.0f;			// The lights out circle's size right now

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			inline bool has(Modifier modifier)  { return gToday.has(modifier); }

			void die()
			{
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction("Character.Die", false);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}

			void setRings(int rings)
			{
				emu().writeMemory16(0xfffffe20, (uint16)rings);								// ring_counter
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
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
				gHiccup = 120;
				gWind = 0;
				gLight = 400.0f;
				robotnikraid::clear();
				chaos::addTry();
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

				if (has(Modifier::WIND))
				{
					// A gust to one side, a moment of calm, then to the other side
					const int time = gFrames % ((GUST_FRAMES + GUST_PAUSE) * 2);
					const int phase = time % (GUST_FRAMES + GUST_PAUSE);
					gWind = (phase < GUST_PAUSE || gFrames < INTRO_FRAMES) ? 0 : (time < GUST_FRAMES + GUST_PAUSE) ? 1 : -1;
					if (gWind != 0 && baseState == 0x02 && isFree && inAir)
					{
						const int velocity = (int16)emulatorInterface.readMemory16(0xffffb018);
						if (velocity * gWind < 0x700)
							emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(velocity + gWind * 0x10));
					}
				}

				if (has(Modifier::HICCUPS))
				{
					if (gHiccup < 0)
					{
						// Holding the button for a moment, for a proper jump
						++gHiccup;
						ControlsIn::instance().addInputFlags(0, (uint16)ControlsIn::Button::A);
					}
					else if (gHiccup == 0)
					{
						if (gFrames < INTRO_FRAMES)
							gHiccup = 60;
						else if (baseState == 0x02 && isFree && !inAir && emulatorInterface.readMemory8(0xffffb03d) == 0)		// Not in a spindash
							gHiccup = -(4 + (int)random(14));
					}
					else
					{
						--gHiccup;
					}
					if (gHiccup == -1)
						gHiccup = 100 + (int)random(160);
				}
			}

			void updateRingTimer(uint8 baseState)
			{
				EmulatorInterface& emulatorInterface = emu();
				const int rings = emulatorInterface.readMemory16(0xfffffe20);
				const bool timeRuns = emulatorInterface.readMemory8(0xfffffe1e) != 0;		// hud.dirty.timer: not at the end of the act
				if (baseState != 0x02 || gBossFight || !timeRuns)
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

			void drawBanner(Drawer& drawer, int width, int top, int height, const Color& color, float alpha)
			{
				// The color over a black that's 72% there, in one go
				const float share = color.a / (1.0f - 0.28f * (1.0f - color.a));
				drawer.drawRect(Recti(0, top + 2, width, height - 4), Color(color.r * share, color.g * share, color.b * share, (1.0f - 0.28f * (1.0f - color.a)) * alpha));
				const Color stripe(std::min(color.r * 2.2f + 0.15f, 1.0f), std::min(color.g * 2.2f + 0.15f, 1.0f), std::min(color.b * 2.2f + 0.15f, 1.0f), alpha);
				drawer.drawRect(Recti(0, top, width, 2), stripe);
				drawer.drawRect(Recti(0, top + height - 2, width, 2), stripe);
			}

			void drawIntro(Drawer& drawer, int width, float alpha)
			{
				const int top = 58;
				drawBanner(drawer, width, top, 62, Color(0.32f, 0.05f, 0.42f, 0.55f), alpha);
				drawer.printText(global::mSonicFontC, Recti(0, top + 4, width, 18), "CHAOS CHALLENGE", 5, Color(1.0f, 0.85f, 0.25f, alpha));
				static const float COLORS[chaos::NUM_MODIFIERS][3] = { { 0.5f, 0.95f, 1.0f }, { 1.0f, 0.55f, 0.45f }, { 0.75f, 1.0f, 0.5f } };
				for (int k = 0; k < chaos::NUM_MODIFIERS; ++k)
				{
					// One after the other, sliding in from the side
					const float in = saturate(((float)gFrames - 15.0f - k * 25.0f) / 12.0f);
					if (in <= 0.0f)
						continue;
					const int offset = roundToInt((1.0f - in) * (1.0f - in) * (float)width) * ((k & 1) ? -1 : 1);
					const int y = top + 25 + k * 11;
					drawer.printText(global::mOxyfontSmall, Recti(width / 2 - 8 + offset, y, 0, 10), chaos::getName(gToday.mModifiers[k]), 3, Color(COLORS[k][0], COLORS[k][1], COLORS[k][2], alpha * in));
					drawer.printText(global::mOxyfontTiny, Recti(width / 2 + 2 + offset, y, 0, 10), chaos::getHint(gToday.mModifiers[k]), 1, Color(1.0f, 1.0f, 1.0f, alpha * in));
				}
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

			uint32 getDiscoTint()
			{
				// Soft colors, slowly going round
				const float phase = (float)gFrames * 0.02f;
				uint32 tint = 0xff000000;
				for (int k = 0; k < 3; ++k)
				{
					const float value = 0.72f + 0.28f * std::sin(phase + (float)k * 2.094f);
					tint |= (uint32)roundToInt(value * 255.0f) << (k * 8);
				}
				return tint;
			}
		}

		void start()
		{
			gToday = chaos::get();
			gRunning = true;
			gNewTry = true;
			gWonFrames = 0;
			gFrames = 0;
			gFreshLife = false;
			gHasFrameNumber = false;
			robotnikraid::clear();
			RMX_LOG_INFO("Chaos Challenge: zone " << (int)gToday.mZone << " act " << (gToday.mAct + 1) << " with " << chaos::getName(gToday.mModifiers[0]) << ", "
						 << chaos::getName(gToday.mModifiers[1]) << ", " << chaos::getName(gToday.mModifiers[2]));
		}

		void stop()
		{
			if (gRunning)
				robotnikraid::clear();
			gRunning = false;
			gWonFrames = 0;
		}

		bool isRunning()		{ return gRunning; }
		bool wantsEggRobos()	{ return gRunning && has(Modifier::EGG_ROBOS); }
		bool wantsShadow()		{ return gRunning && has(Modifier::SHADOW); }

		void onControls(bool allowed)
		{
			if (gWonFrames > 0)
				--gWonFrames;
			if (!gRunning)
				return;
			if (!allowed)
			{
				RMX_LOG_INFO("Chaos Challenge: left");
				stop();
				return;
			}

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
				if (emulatorInterface.readMemory8(0xffffff97) == 0)		// global.in_extra_stage
					gNewTry = true;		// Restarted from the pause menu; coming back from a bonus stage goes on with the same try
			}
			if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0 ||		// global.level_started
				emulatorInterface.readMemory8(0xffffee4e) != gToday.mZone)		// global.zone_act.apparent
				return;
			const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);		// level.framecounter
			const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
			gHasFrameNumber = true;
			gFrameNumber = frameNumber;
			if (!newFrame)
				return;
			++gFrames;		// (also while losing a life, for what's moving on the screen)
			if ((gFrames % 16) == 1)
				gBossFight = n3ds::isBossFight();

			const uint8 baseState = emulatorInterface.readMemory8(0xffffb005);
			const bool isFree = emulatorInterface.readMemory8(0xffffb02e) == 0 && (int8)emulatorInterface.readMemory8(0xfffff7ca) == 0;		// char.control_flags, player1.control_override
			if (baseState < 0x02)
				return;
			if (baseState >= 0x06)
			{
				gNewTry = true;		// Lost a life
				return;
			}
			if (gNewTry)
				beginTry();

			updateMovement(baseState, isFree);

			if (has(Modifier::RING_TIMER))
			{
				if (gFreshLife)
					setRings(std::max<int>(emulatorInterface.readMemory16(0xfffffe20), START_RINGS));
				updateRingTimer(baseState);
			}
			gFreshLife = false;

			if (has(Modifier::ONE_HIT) && baseState == 0x04)		// base_state.HURT
			{
				die();
				return;
			}
			if (has(Modifier::ROBOTNIK))
				robotnikraid::update(gBossFight || (int8)emulatorInterface.readMemory8(0xfffff7ca) != 0);
		}

		void onPostFrame()
		{
			if (gRunning && has(Modifier::ROBOTNIK))
				robotnikraid::draw();
		}

		bool onActCompleted(uint8 zone, uint8 act)
		{
			if (!gRunning || zone != gToday.mZone || act != gToday.mAct)
				return false;
			const bool rewarded = chaos::beat(gToday.mDate);
			stop();
			gWonFrames = WON_FRAMES;
			return rewarded;
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			const bool inLevel = gRunning && playing && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && emu().readMemory8(0xffffee4e) == gToday.mZone;
			const bool effects = inLevel && gFrames >= INTRO_FRAMES;		// So the messages can be read first
			// The whole screen's effects stay on while the level fades out (game mode 0x8c)
			const bool screenEffects = gRunning && playing && gFrames >= INTRO_FRAMES && (emu().readMemory8(0xfffff600) & 0x7f) == 0x0c && emu().readMemory8(0xffffee4e) == gToday.mZone;
			n3ds::gpu::setEffects((screenEffects && has(Modifier::DISCO)) ? getDiscoTint() : 0xffffffff, screenEffects && has(Modifier::MIRROR_WORLD), screenEffects && has(Modifier::UPSIDE_DOWN));
			n3ds::gpu::clearStreaks();
			n3ds::gpu::setLight(false);

			if (inLevel)
			{
				Vec2i messagePosition(width / 2, 60);
				if (gWind != 0 && has(Modifier::WIND))
					drawWind(width, height);

				if (effects && has(Modifier::LIGHTS_OUT))
				{
					// The dark closing in around the character; more light in boss fights
					const float target = gBossFight ? 110.0f : 74.0f;
					gLight += clamp(target - gLight, -5.0f, 1.5f);
					const int offsetY = (height - VideoOut::instance().getScreenHeight()) / 2;
					const int x = (int16)(emu().readMemory16(0xffffb010) - emu().readMemory16(0xffffee80));
					const int y = (int16)(emu().readMemory16(0xffffb014) - emu().readMemory16(0xffffee84)) + offsetY;
					if (std::abs(x) < 1000 && std::abs(y) < 1000)
					{
						n3ds::gpu::setLight(true, (float)x, (float)y, gLight);
						messagePosition.set(x, y - 48);		// Where it can be seen
					}
				}

				if (gFrames < INTRO_FRAMES && gFrames > 0)
					drawIntro(drawer, width, std::min(std::min((float)gFrames / 10.0f, (float)(INTRO_FRAMES - gFrames) / 15.0f), 1.0f));

				if (gNoRings > 0)
				{
					const int seconds = (NO_RINGS_FRAMES - gNoRings + 59) / 60;
					const bool flash = ((gNoRings / 15) & 1) == 0;
					drawer.printText(global::mSonicFontC, Recti(messagePosition.x, messagePosition.y, 0, 18), String(0, has(Modifier::LIGHTS_OUT) ? "RING  %d" : "FIND A RING  %d", seconds), 5, flash ? Color(1.0f, 0.3f, 0.25f) : Color(1.0f, 1.0f, 1.0f));
				}
			}

			if (gWonFrames > 0 && playing)
			{
				const float alpha = std::min(std::min((float)(WON_FRAMES - gWonFrames) / 10.0f, (float)gWonFrames / 20.0f), 1.0f);
				drawBanner(drawer, width, 20, 38, Color(0.08f, 0.3f, 0.1f, 0.6f), alpha);
				drawer.printText(global::mSonicFontC, Recti(0, 24, width, 18), "CHAOS BEATEN", 5, Color(1.0f, 0.85f, 0.25f, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(0, 44, width, 10), String(0, "+%u XP and a Robotnik voucher. A new one comes tomorrow!", (unsigned)chaos::REWARD_XP), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}
	}
}

#endif
