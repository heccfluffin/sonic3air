/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the nastier pranks (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMischief.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace mischief
	{
		namespace
		{
			using namespace pranktools;
			using gearsounds::Sound;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2f getSpeed()			{ return Vec2f((float)(int16)emu().readMemory16(0xffffb018) / 256.0f, (float)(int16)emu().readMemory16(0xffffb01a) / 256.0f); }
			Vec2i getCamera()			{ return Vec2i(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84)); }
			bool isFacingLeft()			{ return (emu().readMemory8(0xffffb02a) & 0x01) != 0; }
			bool isInWater()			{ return (emu().readMemory8(0xffffb02a) & 0x40) != 0; }
			inline int rollInt(int count)	{ return std::min((int)(roll() * (float)count), count - 1); }

			Kind gKind = Kind::NONE;
			std::string gFrom;
			int gTicks = 0;					// Of whatever goes on right now
			int gNext = 0;					// Ticks until the next one
			int gCount = 0;

			// What the character says or what's written above
			std::string gShout;
			int gShoutTicks = 0;			// Left
			int gShoutSize = 0;
			void shout(const std::string& text, int ticks, int size = 0)
			{
				gShout = text;
				gShoutTicks = ticks;
				gShoutSize = size;
			}

			// ----- Mixed-up buttons -----

			enum class Mix { NONE, SIDES, UP_DOWN, ALL };
			Mix gMix = Mix::NONE;
			Mix gNextMix = Mix::SIDES;
			const int MIX_WARNING = 45;

			void updateButtons(int left)
			{
				++gTicks;
				if (--gNext <= 0 && left > 100)
				{
					if (gMix == Mix::NONE)
					{
						gMix = gNextMix;
						++gCount;
						gNextMix = (gCount % 3 == 0) ? Mix::ALL : (gCount % 3 == 2) ? Mix::UP_DOWN : Mix::SIDES;
						gNext = (gMix == Mix::UP_DOWN) ? (110 + rollInt(60)) : (150 + rollInt(150));
						gearsounds::play(Sound::POWER_ON);
					}
					else
					{
						gMix = Mix::NONE;
						gNext = 90 + rollInt(110);
						gearsounds::play(Sound::POWER_OFF);
					}
					gTicks = 0;
				}
				else if (gMix == Mix::NONE && gNext == MIX_WARNING)
				{
					gearsounds::play(Sound::BLIP);
				}
				if (left <= 100)
					gMix = Mix::NONE;
				if (gMix == Mix::NONE)
					return;

				ControlsIn::Gamepad& gamepad = ControlsIn::instance().getGamepad(0);
				const uint16 LEFT = (uint16)ControlsIn::Button::LEFT;
				const uint16 RIGHT = (uint16)ControlsIn::Button::RIGHT;
				const uint16 UP = (uint16)ControlsIn::Button::UP;
				const uint16 DOWN = (uint16)ControlsIn::Button::DOWN;
				uint16 input = gamepad.mCurrentInput;
				const auto swap = [&](uint16 a, uint16 b)
				{
					input = (uint16)((input & ~(a | b)) | ((input & a) ? b : 0) | ((input & b) ? a : 0));
				};
				if (gMix != Mix::UP_DOWN)
					swap(LEFT, RIGHT);
				if (gMix != Mix::SIDES)
					swap(UP, DOWN);
				gamepad.mCurrentInput = input;
			}

			void drawArrow(Drawer& drawer, int x, int y, int direction, const Color& color)		// 0 left, 1 right, 2 up, 3 down
			{
				for (int k = 0; k < 6; ++k)
				{
					if (direction < 2)
						drawer.drawRect(Recti((direction == 0) ? (x + k) : (x + 10 - k), y + 5 - k, 1, k * 2 + 1), color);
					else
						drawer.drawRect(Recti(x + 5 - k, (direction == 2) ? (y + k) : (y + 10 - k), k * 2 + 1, 1), color);
				}
				if (direction < 2)
					drawer.drawRect(Recti((direction == 0) ? (x + 6) : x, y + 4, 5, 3), color);
				else
					drawer.drawRect(Recti(x + 4, (direction == 2) ? (y + 6) : y, 3, 5), color);
			}

			void renderButtons(Drawer& drawer, int width, int left)
			{
				const bool isWarning = (gMix == Mix::NONE && gNext <= MIX_WARNING && left > 100);
				if (gMix == Mix::NONE && !isWarning && gTicks > 60)
					return;
				if (isWarning && ((gNext / 6) & 1))
					return;
				static const char* const TEXTS[4] = { "BACK TO NORMAL. FOR NOW...", "LEFT IS RIGHT! RIGHT IS LEFT!", "UP IS DOWN! DOWN IS UP!", "EVERYTHING IS WRONG!" };
				const Mix mix = isWarning ? gNextMix : gMix;
				const char* text = isWarning ? "WATCH YOUR THUMBS..." : TEXTS[(int)mix];
				const Color color = (gMix != Mix::NONE) ? Color(1.0f, 0.45f, 0.9f) : isWarning ? Color(1.0f, 0.85f, 0.2f) : Color(0.5f, 1.0f, 0.6f);
				const int boxWidth = global::mOxyfontTiny.getWidth(text) + 46;
				const int shake = (gMix != Mix::NONE && gTicks < 14) ? (((gTicks / 2) & 1) ? 3 : -3) : 0;
				const Recti box((width - boxWidth) / 2 + shake, 48, boxWidth, 17);
				drawer.drawRect(box, Color(0.08f, 0.04f, 0.14f, 0.85f));
				drawer.drawRect(Recti(box.x, box.y, box.width, 1), color);
				drawer.drawRect(Recti(box.x, box.y + box.height - 1, box.width, 1), color);
				drawer.printText(global::mOxyfontTiny, box, text, 5, Color::WHITE);
				const bool upDown = (mix == Mix::UP_DOWN || (mix == Mix::ALL && ((gTicks / 20) & 1)));
				const bool swapped = (gMix != Mix::NONE);
				drawArrow(drawer, box.x + 6, box.y + 3, upDown ? (swapped ? 3 : 2) : (swapped ? 1 : 0), color);
				drawArrow(drawer, box.x + box.width - 17, box.y + 3, upDown ? (swapped ? 2 : 3) : (swapped ? 0 : 1), color);
			}

			// ----- A crash, or so it seems -----

			const int CRASH_FRAMES = 330;
			const int CRASH_JOKE = 240;			// From here on, it's clear
			enum class CrashPhase { WAITING, CRASHED, DONE };
			CrashPhase gCrashPhase = CrashPhase::WAITING;
			int gCrashKind = 0;
			uint32 gTimeBefore = 0;
			bool gIsMuted = false;

			void mute(bool on)
			{
				if (gIsMuted == on)
					return;
				gIsMuted = on;
				if (on)
				{
					AudioOut::instance().pauseSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
					AudioOut::instance().pauseSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				}
				else
				{
					AudioOut::instance().resumeSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
					AudioOut::instance().resumeSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				}
			}

			bool updateCrash(int left)
			{
				if (gCrashPhase == CrashPhase::WAITING)
				{
					// Only where nothing can happen in the meantime: on solid ground that stays where it is
					const bool isSafe = isOnGround() && isFree() && (emu().readMemory8(0xffffb02a) & 0x08) == 0 && !isInWater();
					if (!isSafe || left < CRASH_FRAMES + 10)
						return left >= CRASH_FRAMES + 10;
					gCrashPhase = CrashPhase::CRASHED;
					gTicks = 0;
					gTimeBefore = emu().readMemory32(0xfffffe22);
					mute(true);
					return true;
				}
				if (gCrashPhase == CrashPhase::DONE)
					return false;
				++gTicks;
				ControlsIn::instance().getGamepad(0).mCurrentInput = 0;
				emu().writeMemory16(0xffffb018, 0);
				emu().writeMemory16(0xffffb01c, 0);
				emu().writeMemory32(0xfffffe22, gTimeBefore);		// It would be unfair otherwise
				protect(100);
				if (gTicks == CRASH_JOKE)
				{
					mute(false);
					gearsounds::play(Sound::WIN);
				}
				if (gTicks >= CRASH_FRAMES)
				{
					gCrashPhase = CrashPhase::DONE;
					return false;
				}
				return true;
			}

			void renderCrash(Drawer& drawer, int width, int height)
			{
				if (gCrashPhase != CrashPhase::CRASHED)
					return;
				Font& small = global::mOxyfontSmall;
				Font& tiny = global::mOxyfontTiny;
				if (gTicks >= CRASH_JOKE)
				{
					// The curtain opens
					const float open = saturate((float)(gTicks - CRASH_JOKE - 50) / 34.0f);
					const int half = roundToInt((float)(width / 2) * (1.0f - open * open));
					const Color red(0.72f, 0.08f, 0.16f);
					for (int side = 0; side < 2; ++side)
					{
						const int x = (side == 0) ? (half - width / 2) : (width - half);
						drawer.drawRect(Recti(x, 0, width / 2, height), red);
						for (int k = 0; k < 9; ++k)
							drawer.drawRect(Recti(x + 6 + k * width / 18, 0, 7, height), Color(0.52f, 0.04f, 0.10f));
						drawer.drawRect(Recti((side == 0) ? (half - 3) : x, 0, 3, height), Color(1.0f, 0.8f, 0.25f));
					}
					if (gTicks < CRASH_JOKE + 60)
					{
						const int bounce = roundToInt(std::fabs(std::sin((float)gTicks * 0.16f)) * 8.0f);
						drawer.printText(global::mSonicFontC, Recti(0, height / 2 - 24 - bounce, width, 18), "JUST KIDDING", 5, Color(1.0f, 0.95f, 0.4f));
						drawer.printText(small, Recti(0, height / 2 + 6, width, 12), "with love from " + gFrom, 5, Color::WHITE);
					}
					return;
				}

				const bool blink = ((gTicks / 16) & 1) != 0;
				const auto line = [&](Font& font, int x, int y, const std::string& text, const Color& color)  { drawer.printText(font, Recti(x, y, 0, 10), text, 1, color); };
				const Color white(1.0f, 1.0f, 1.0f), gray(0.65f, 0.7f, 0.75f);
				switch (gCrashKind)
				{
					case 0:
					{
						// The kind that knows too much
						drawer.drawRect(Recti(0, 0, width, height), Color(0.0f, 0.0f, 0.0f));
						static const char* const LINES[] =
						{
							"HEDGEHOG EXCEPTION OCCURRED", "", "Processor: tired    Mood: blue    Lives: some",
							"r0  50N1C000    r1  7A115000", "r2  C0FFEE00    r3  C4111D06", "sp  chili dog   lr  left or right?",
							"pc  is a computer. This is a 3DS", "", "Stack dump: ring ring ring ring ring ring", "It fell over. Rings everywhere", "", "Reason: too much blue. Not enough blast processing"
						};
						const int shown = std::min<int>(gTicks / 5, (int)(sizeof(LINES) / sizeof(LINES[0])));
						for (int k = 0; k < shown; ++k)
							line((k == 0) ? small : tiny, 14, 14 + k * 14, LINES[k], (k == 0) ? Color(1.0f, 0.35f, 0.3f) : white);
						if (gTicks > 110)
							line(tiny, 14, 14 + 13 * 14, "Dumping hedgehog to SD card... " + std::to_string(std::min((gTicks - 110) * 2, 194)) + "%", Color(0.5f, 1.0f, 0.5f));
						break;
					}
					case 1:
					{
						drawer.drawRect(Recti(0, 0, width, height), Color(0.05f, 0.25f, 0.70f));
						// Sad. Not the font's strong side
						for (int k = 0; k < 2; ++k)
							drawer.drawRect(Recti(26, 32 + k * 14, 6, 6), white);
						for (int k = 0; k < 9; ++k)
							drawer.drawRect(Recti(46 - ((k < 5) ? k : (8 - k)), 26 + k * 4 - 2, 4, 5), white);
						line(small, 24, 66, "Your hedgehog ran into a problem.", white);
						line(small, 24, 80, "(It was a wall.)", white);
						line(tiny, 24, 108, "We're just collecting some rings, and then", white);
						line(tiny, 24, 120, "we'll restart Angel Island for you.", white);
						const int percent = (gTicks < 150) ? (gTicks * 2 / 3) : std::max(99 - (gTicks - 150) * 3, 2);		// And back again
						line(small, 24, 144, std::to_string(percent) + "% complete" + ((gTicks >= 150) ? " ...oops, dropped them" : ""), white);
						line(tiny, 24, 176, "Stop code: GOTTA_GO_SLOW", Color(0.75f, 0.85f, 1.0f));
						break;
					}
					case 2:
					{
						drawer.drawRect(Recti(0, 0, width, height), Color(0.93f, 0.94f, 0.96f));
						const Color ink(0.2f, 0.22f, 0.28f);
						drawer.printText(small, Recti(0, 50, width, 12), "Installing update 1 of 4096", 5, ink);
						drawer.printText(tiny, Recti(0, 68, width, 12), "Please do not turn off the hedgehog.", 5, ink);
						const float share = (gTicks < 60) ? ((float)gTicks / 60.0f * 0.99f) : 0.99f;		// The last percent takes forever
						const Recti bar(width / 2 - 110, 100, 220, 14);
						drawer.drawRect(bar, ink);
						drawer.drawRect(Recti(bar.x + 1, bar.y + 1, bar.width - 2, bar.height - 2), white);
						drawer.drawRect(Recti(bar.x + 2, bar.y + 2, roundToInt((float)(bar.width - 4) * share), bar.height - 4), Color(0.2f, 0.7f, 0.95f));
						static const char* const NEWS[6] = { "- New: hedgehogs are 3% bluer", "- Fixed: Tails had one tail too many", "- Removed: Robotnik's diet plan", "- Fixed: rings were round", "- Added: 11 more kinds of walls", "- Time left: 4 years, 2 minutes" };
						for (int k = 0; k < 6 && gTicks > 60 + k * 26; ++k)
							drawer.printText(tiny, Recti(bar.x, 126 + k * 13, 0, 10), NEWS[k], 1, ink);
						drawer.printText(tiny, Recti(bar.x, 86, bar.width, 10), std::to_string(roundToInt(share * 100.0f)) + "%", 5, ink);
						break;
					}
					default:
					{
						drawer.drawRect(Recti(0, 0, width, height), Color(0.02f, 0.05f, 0.02f));
						const Color green(0.35f, 1.0f, 0.45f);
						static const char* const LINES[] = { "> run hedgehog", "ERROR: hedgehog not found", "> find hedgehog", "Looking under the couch... no", "Looking in Robotnik's pants... NO", "Found: 1 echidna. Close enough?", "> no", "Installing echidna anyway..." };
						const int letters = gTicks * 3 / 2;
						int used = 0;
						for (int k = 0; k < 8 && used < letters; ++k)
						{
							const std::string text = std::string(LINES[k]).substr(0, (size_t)std::max(letters - used, 0));
							line(small, 16, 22 + k * 19, text + ((used + (int)strlen(LINES[k]) >= letters && blink) ? "_" : ""), (LINES[k][0] == '>') ? green : (k == 1) ? Color(1.0f, 0.5f, 0.35f) : gray);
							used += (int)strlen(LINES[k]) + 4;
						}
						break;
					}
				}
			}

			// ----- Hiccups -----

			void updateHiccups(int left)
			{
				if (gCount < 0)
					return;				// Cured
				if (isInWater() && gTicks > 60)
				{
					// Everyone knows that
					shout("*GULP* Ahh! Water always helps.", 130);
					gCount = -1;
					return;
				}
				++gTicks;
				if (left == 150)
				{
					shout("BOO", 60, 1);
					playSound(0x5f);
					if (isFree() && isOnGround())
						push(0.0f, -6.0f, true);
					protect(60);
					return;
				}
				if (left < 150)
				{
					if (left == 88)
						shout("Phew! It scared them away. Thanks?", 85);
					return;
				}
				if (--gNext > 0 || left < 200 || !isFree() || isRolling() || !isOnGround())
					return;
				if (!fairplay::isSafeToHop())		// It's embarrassing, not deadly
				{
					gNext = 8;
					return;
				}
				++gCount;
				const bool isBig = (gCount % 5 == 0);
				shout(isBig ? "HIIIIC" : (gCount % 3 == 1) ? "HIC!" : (gCount % 3 == 2) ? "*hic*" : "HICCUP!", isBig ? 55 : 38, isBig ? 1 : 0);
				const Vec2f speed = getSpeed();
				push(speed.x * 0.8f, isBig ? -7.2f : (-2.4f - roll() * 1.8f), false);
				gearsounds::play(Sound::SQUEAK);
				gNext = (roll() < 0.25f) ? 26 : (70 + rollInt(110));		// Sometimes two in a row
			}

			// ----- Somebody at the light switch -----

			struct Eyes { Vec2f mPosition; int mTicks = 0; int mLength = 0; float mGap = 0.0f; };
			Eyes gEyes[5];
			float gLight = 400.0f;
			bool gLightsOn = false;
			struct Cord { bool mIsThere = false; Vec2f mPosition; int mTicks = 0; float mPull = 0.0f; };		// Where its knob is
			Cord gCord;

			bool updateDark(int left)
			{
				++gTicks;
				if (gLightsOn)
				{
					gCord.mPull = std::max(gCord.mPull - 0.5f, 0.0f);
					return (++gNext < 70);
				}
				if (left == 45 || (gTicks % 230 == 200))
					gearsounds::play(Sound::BLIP);			// It flickers
				// The switch is somewhere ahead
				const Vec2f character = getCharacter();
				if (gTicks > 240 && (!gCord.mIsThere || std::fabs(gCord.mPosition.x - character.x) > 420.0f || std::fabs(gCord.mPosition.y - character.y) > 260.0f))
				{
					gCord = Cord();
					const float x = character.x + (isFacingLeft() ? -1.0f : 1.0f) * (150.0f + roll() * 120.0f);
					float ground = 0.0f;
					if (findGround(roundToInt(x), roundToInt(character.y) - 70, 150, ground) && ground > character.y - 50.0f)
					{
						gCord.mIsThere = true;
						gCord.mPosition = Vec2f(x, ground - 46.0f);
					}
				}
				if (gCord.mIsThere)
				{
					++gCord.mTicks;
					if (std::fabs(character.x - gCord.mPosition.x) < 16.0f && std::fabs(character.y - gCord.mPosition.y) < 32.0f)
					{
						gLightsOn = true;
						gNext = 0;
						gCord.mPull = 12.0f;
						gearsounds::play(Sound::CATCH);
						shout("Found the switch!", 70);
					}
				}
				return true;
			}

			void renderDark(Drawer& drawer, int width, int height, int left)
			{
				const Vec2i camera = getCamera();
				const Vec2f character = getCharacter();
				const int offsetY = (height - VideoOut::instance().getScreenHeight()) / 2;
				const Vec2f center(character.x - (float)camera.x, character.y - (float)camera.y + (float)offsetY);
				const bool isEnding = (gLightsOn || left < 45);
				float target = isEnding ? 420.0f : 62.0f;
				if (!isEnding && gTicks % 230 > 200 && ((gTicks / 5) & 1))
					target = 34.0f;
				// The stars of invincibility light everything up, until shortly before they're gone
				const bool isShining = (emu().readMemory8(0xffffb02b) & 0x02) != 0 && emu().readMemory8(0xffffb035) > 8;
				if (isShining)
					target = 480.0f;
				gLight += clamp(target - gLight, -11.0f, (isEnding || isShining) ? 14.0f : 6.0f);
				// Drawn right here instead of with "gpu::setLight", so that there can still be something in the dark
				const int STEP = 4;
				for (int y = 0; y < height && gLight < 400.0f; y += STEP)
				{
					const float dy = (float)y + (float)STEP * 0.5f - center.y;
					const auto getHalf = [&](float radius)  { return (std::fabs(dy) < radius) ? std::sqrt(radius * radius - dy * dy) : 0.0f; };
					const float inner = getHalf(gLight), outer = getHalf(gLight + 12.0f);
					const int x[4] = { clamp(roundToInt(center.x - outer), 0, width), clamp(roundToInt(center.x - inner), 0, width), clamp(roundToInt(center.x + inner), 0, width), clamp(roundToInt(center.x + outer), 0, width) };
					const Color black(0.0f, 0.0f, 0.02f), gray(0.0f, 0.0f, 0.02f, 0.55f);
					if (x[0] > 0)
						drawer.drawRect(Recti(0, y, x[0], STEP), black);
					if (x[3] < width)
						drawer.drawRect(Recti(x[3], y, width - x[3], STEP), black);
					if (x[1] > x[0])
						drawer.drawRect(Recti(x[0], y, x[1] - x[0], STEP), gray);
					if (x[3] > x[2])
						drawer.drawRect(Recti(x[2], y, x[3] - x[2], STEP), gray);
				}

				// It isn't empty, out there
				for (Eyes& eyes : gEyes)
				{
					const Vec2f way = center - eyes.mPosition;
					const float distance = std::sqrt(way.x * way.x + way.y * way.y);
					if (++eyes.mTicks > eyes.mLength || distance < gLight + 24.0f)
					{
						eyes.mTicks = -20 - rollInt(90);
						eyes.mLength = 80 + rollInt(140);
						eyes.mPosition = Vec2f(16.0f + roll() * (float)(width - 32), 46.0f + roll() * (float)(height - 70));
						eyes.mGap = 3.0f + roll() * 3.0f;
						continue;
					}
					if (eyes.mTicks < 0 || isEnding || gLight > 120.0f)
						continue;
					const bool isBlinking = (eyes.mTicks % 57 < 5 || eyes.mTicks < 4 || eyes.mTicks > eyes.mLength - 4);
					const int lookX = clamp(roundToInt(way.x / 60.0f), -1, 1), lookY = clamp(roundToInt(way.y / 50.0f), -1, 1);
					for (int side = -1; side <= 1; side += 2)
					{
						const int x = roundToInt(eyes.mPosition.x + (float)side * eyes.mGap) - 2;
						const int y = roundToInt(eyes.mPosition.y);
						drawer.drawRect(Recti(x, isBlinking ? (y + 2) : y, 5, isBlinking ? 1 : 5), Color(1.0f, 0.95f, 0.55f));
						if (!isBlinking)
							drawer.drawRect(Recti(x + 1 + lookX, y + 1 + lookY, 3, 3), Color(0.5f, 0.0f, 0.05f));
					}
				}
				if (gCord.mIsThere && !gLightsOn && gLight < 120.0f)
				{
					// It glows in the dark, as good ones do
					const int x = roundToInt(gCord.mPosition.x) - camera.x, y = roundToInt(gCord.mPosition.y) - camera.y + offsetY;
					const float glow = 0.55f + 0.35f * std::sin((float)gTicks * 0.1f);
					if (x > -10 && x < width + 10)
					{
						drawer.drawRect(Recti(x - 3, y - 3, 7, 7), Color(0.4f, 1.0f, 0.5f, glow));
						drawer.drawRect(Recti(x - 1, y - 1, 3, 3), Color(0.9f, 1.0f, 0.9f, glow));
					}
					else if ((gTicks / 20) & 1)
					{
						drawer.printText(global::mOxyfontTiny, Recti((x < 0) ? 8 : (width - 8), 120, 0, 10), (x < 0) ? "< Light switch" : "Light switch >", (x < 0) ? 1 : 3, Color(0.6f, 1.0f, 0.65f));
					}
				}
			}

			// ----- Bees -----

			struct Bee
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				float mAngle = 0.0f;
				int mScared = 0;
			};
			std::vector<Bee> gBees;
			float gCalm = 0.0f;			// How long they've been standing around

			void updateBees(int frame, int left)
			{
				const Vec2f character = getCharacter();
				if (gBees.empty())
				{
					for (int k = 0; k < 11; ++k)
					{
						Bee bee;
						bee.mPosition = character + Vec2f(((k & 1) ? 1.0f : -1.0f) * (240.0f + roll() * 60.0f), -90.0f + roll() * 60.0f);
						bee.mAngle = (float)k * 0.571f;
						gBees.push_back(bee);
					}
				}
				const Vec2f speed = getSpeed();
				const float fast = std::fabs(speed.x) + std::fabs(speed.y) * 0.5f;
				gCalm = clamp(gCalm + ((fast < 2.0f) ? 1.0f : -2.5f), 0.0f, 90.0f);
				const bool leaving = (left < 110);
				if (frame % 38 == 0 && !leaving)
					gearsounds::play(Sound::BUZZ);
				bool stung = false;
				const float radius = 62.0f - gCalm * 0.62f;		// Closer and closer
				for (size_t k = 0; k < gBees.size(); ++k)
				{
					Bee& bee = gBees[k];
					bee.mAngle += (k & 1) ? 0.055f : -0.047f;
					bee.mScared = std::max(bee.mScared - 1, 0);
					Vec2f goal = character + Vec2f(std::cos(bee.mAngle) * radius * 1.25f, std::sin(bee.mAngle * 1.3f) * radius * 0.7f - 8.0f);
					if (leaving)
						goal = character + Vec2f((k & 1) ? 420.0f : -420.0f, -260.0f);
					const Vec2f way = goal - bee.mPosition;
					const float strength = (bee.mScared > 0) ? 0.0f : 0.014f;
					bee.mSpeed = bee.mSpeed * ((bee.mScared > 0) ? 0.985f : 0.88f) + way * strength + Vec2f(roll() - 0.5f, roll() - 0.5f) * 0.9f;
					const float limit = 7.0f;
					bee.mSpeed = Vec2f(clamp(bee.mSpeed.x, -limit, limit), clamp(bee.mSpeed.y, -limit, limit));
					bee.mPosition += bee.mSpeed;
					const Vec2f distance = bee.mPosition - character;
					if (bee.mScared > 0 || leaving || std::fabs(distance.x) > 22.0f || std::fabs(distance.y) > 26.0f)
						continue;
					if (isRolling())
					{
						// They don't like that at all
						bee.mScared = 130 + rollInt(60);
						bee.mSpeed = Vec2f((distance.x < 0.0f) ? -1.0f : 1.0f, -0.6f - roll() * 0.6f) * (5.0f + roll() * 2.0f);
						gearsounds::play(Sound::SQUEAK_STEP);
					}
					else if (gCalm >= 70.0f && std::fabs(distance.x) < 13.0f)
					{
						stung = true;
						bee.mScared = 60;
						bee.mSpeed = Vec2f((distance.x < 0.0f) ? -4.0f : 4.0f, -3.0f);
					}
				}
				if (stung && isFree() && !isUntouchable())
				{
					static const char* const OUCHES[4] = { "OUCH!", "YEOW!", "Not THERE!", "BEEEES!" };
					shout(OUCHES[gCount++ & 3], 60);
					push(isFacingLeft() ? -2.6f : 2.6f, -4.6f, true);		// Off they go
					protect(80);
					gearsounds::play(Sound::KICK);
					gCalm = 0.0f;
				}
				if (frame == 60)
					shout("Keep moving! Or roll!", 100);
			}

			// ----- A marker on the loose -----

			const int DOODLE_SIZE = 64;
			const int NUM_DOODLES = 6;
			const int DOODLE_STEP = 80;		// Frames for each
			struct Doodle
			{
				DrawerTexture mTexture;
				std::vector<Vec2f> mPath;		// x < 0 lifts the marker
				Color mColor;
				Vec2f mPlace;					// Of its upper left corner, as a share of the screen
				float mScale = 1.0f;
				bool mIsReady = false;
			};
			Doodle gDoodles[NUM_DOODLES];

			void addCurve(std::vector<Vec2f>& path, float x, float y, float radiusX, float radiusY, float from, float to)		// In turns
			{
				const int steps = std::max((int)(std::fabs(to - from) * std::max(radiusX, radiusY) * 3.6f), 4);
				for (int k = 0; k <= steps; ++k)
				{
					const float angle = (from + (to - from) * (float)k / (float)steps) * 6.2832f;
					path.push_back(Vec2f(x + std::cos(angle) * radiusX, y + std::sin(angle) * radiusY));
				}
			}

			void addLine(std::vector<Vec2f>& path, float x1, float y1, float x2, float y2)
			{
				const int steps = std::max((int)(std::max(std::fabs(x2 - x1), std::fabs(y2 - y1)) / 1.6f), 1);
				for (int k = 0; k <= steps; ++k)
					path.push_back(Vec2f(x1 + (x2 - x1) * (float)k / (float)steps, y1 + (y2 - y1) * (float)k / (float)steps));
			}

			void lift(std::vector<Vec2f>& path)  { path.push_back(Vec2f(-1.0f, 0.0f)); }

			void makePath(int kind, std::vector<Vec2f>& path)
			{
				path.clear();
				switch (kind)
				{
					case 0:		// A smile, with its tongue out
						addCurve(path, 32, 32, 26, 26, 0.0f, 1.0f);  lift(path);
						addCurve(path, 23, 25, 3, 4, 0.0f, 1.0f);  lift(path);
						addCurve(path, 41, 25, 3, 4, 0.0f, 1.0f);  lift(path);
						addCurve(path, 32, 36, 15, 11, 0.02f, 0.48f);  lift(path);
						addCurve(path, 38, 46, 5, 9, 0.98f, 1.52f);
						break;
					case 1:		// Whoever this is: a round head, a mustache, glasses
						addCurve(path, 32, 30, 20, 24, 0.0f, 1.0f);  lift(path);
						addCurve(path, 24, 24, 6, 5, 0.0f, 1.0f);  addLine(path, 30, 24, 34, 24);  addCurve(path, 40, 24, 6, 5, 0.5f, 1.5f);  lift(path);
						addCurve(path, 32, 33, 4, 4, 0.0f, 1.0f);  lift(path);
						for (int k = 0; k < 5; ++k)
							addLine(path, 32, 40, 4.0f + (float)k * 1.5f, 34.0f + (float)k * 3.4f);
						for (int k = 0; k < 5; ++k)
							addLine(path, 32, 40, 60.0f - (float)k * 1.5f, 34.0f + (float)k * 3.4f);
						break;
					case 2:		// A flower
						for (int k = 0; k < 6; ++k)
						{
							const float angle = (float)k / 6.0f * 6.2832f;
							addCurve(path, 32.0f + std::cos(angle) * 12.0f, 22.0f + std::sin(angle) * 12.0f, 7, 7, 0.0f, 1.0f);
							lift(path);
						}
						addCurve(path, 32, 22, 5, 5, 0.0f, 1.0f);  lift(path);
						addLine(path, 32, 41, 31, 62);  addCurve(path, 38, 53, 7, 4, 0.5f, 1.5f);
						break;
					case 3:		// A cat
						addCurve(path, 32, 36, 23, 19, 0.0f, 1.0f);  lift(path);
						addLine(path, 14, 24, 13, 5);  addLine(path, 13, 5, 27, 17);  lift(path);
						addLine(path, 50, 24, 51, 5);  addLine(path, 51, 5, 37, 17);  lift(path);
						addLine(path, 23, 28, 23, 35);  lift(path);  addLine(path, 41, 28, 41, 35);  lift(path);
						addCurve(path, 28, 41, 4, 4, 0.0f, 0.5f);  lift(path);  addCurve(path, 36, 41, 4, 4, 0.0f, 0.5f);  lift(path);
						addLine(path, 16, 40, 2, 37);  lift(path);  addLine(path, 16, 44, 3, 47);  lift(path);
						addLine(path, 48, 40, 62, 37);  lift(path);  addLine(path, 48, 44, 61, 47);
						break;
					case 4:		// Round and round
						for (float angle = 0.0f; angle < 27.0f; angle += 1.7f / (2.0f + angle))
						{
							const float radius = 2.0f + angle;
							path.push_back(Vec2f(32.0f + std::cos(angle) * radius, 32.0f + std::sin(angle) * radius));
						}
						break;
					case 5:		// A star, in one go
						for (int k = 0; k < 5; ++k)
						{
							const float a = ((float)(k * 2) / 5.0f - 0.25f) * 6.2832f, b = ((float)(k * 2 + 2) / 5.0f - 0.25f) * 6.2832f;
							addLine(path, 32.0f + std::cos(a) * 28.0f, 34.0f + std::sin(a) * 28.0f, 32.0f + std::cos(b) * 28.0f, 34.0f + std::sin(b) * 28.0f);
						}
						break;
					case 6:		// A house, with smoke
						addLine(path, 10, 60, 10, 30);  addLine(path, 10, 30, 32, 10);  addLine(path, 32, 10, 54, 30);  addLine(path, 54, 30, 54, 60);  addLine(path, 54, 60, 10, 60);  lift(path);
						addLine(path, 26, 60, 26, 44);  addLine(path, 26, 44, 36, 44);  addLine(path, 36, 44, 36, 60);  lift(path);
						addLine(path, 46, 22, 46, 10);  lift(path);  addCurve(path, 50, 5, 4, 3, 0.0f, 1.6f);
						break;
					default:	// Just scribbling. It's what markers are for
						for (int k = 0; k < 14; ++k)
							addLine(path, (k & 1) ? 58.0f : 5.0f, 6.0f + (float)k * 4.0f, (k & 1) ? 5.0f : 58.0f, 10.0f + (float)k * 4.0f);
						break;
				}
			}

			void makeDoodle(Doodle& doodle)
			{
				Bitmap& bitmap = doodle.mTexture.accessBitmap();
				bitmap.create(DOODLE_SIZE, DOODLE_SIZE, 0);
				const uint32 color = doodle.mColor.getABGR32();
				for (const Vec2f& point : doodle.mPath)
				{
					if (point.x < 0.0f)
						continue;
					for (int y = -1; y <= 1; ++y)
					{
						for (int x = -1; x <= 1; ++x)
						{
							const Vec2i pixel(roundToInt(point.x) + x, roundToInt(point.y) + y);
							if (pixel.x >= 0 && pixel.x < DOODLE_SIZE && pixel.y >= 0 && pixel.y < DOODLE_SIZE)
								bitmap.setPixel(pixel.x, pixel.y, color);
						}
					}
				}
				doodle.mTexture.bitmapUpdated();
				doodle.mIsReady = true;
			}

			void startScribbles()
			{
				static const Color COLORS[6] = { Color(0.90f, 0.10f, 0.15f), Color(0.10f, 0.35f, 0.95f), Color(0.05f, 0.60f, 0.20f), Color(0.10f, 0.08f, 0.14f), Color(0.75f, 0.15f, 0.80f), Color(1.0f, 0.50f, 0.05f) };
				static const Vec2f PLACES[NUM_DOODLES] = { Vec2f(0.56f, 0.26f), Vec2f(0.10f, 0.42f), Vec2f(0.76f, 0.52f), Vec2f(0.34f, 0.30f), Vec2f(0.50f, 0.58f), Vec2f(0.02f, 0.16f) };
				int kinds[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
				for (int k = 7; k > 0; --k)
					std::swap(kinds[k], kinds[rollInt(k + 1)]);
				const int firstColor = rollInt(6);
				for (int k = 0; k < NUM_DOODLES; ++k)
				{
					Doodle& doodle = gDoodles[k];
					makePath(kinds[k], doodle.mPath);
					doodle.mColor = COLORS[(firstColor + k) % 6];
					doodle.mPlace = PLACES[k] + Vec2f((roll() - 0.5f) * 0.05f, (roll() - 0.5f) * 0.05f);
					doodle.mScale = 1.05f + roll() * 0.45f;
					doodle.mIsReady = false;
				}
			}

			void updateScribbles(int frame, int left)
			{
				if (frame < NUM_DOODLES * DOODLE_STEP && frame % 9 == 0 && frame % DOODLE_STEP < DOODLE_STEP - 14)
					gearsounds::play(Sound::SQUEAK_STEP);		// It's that kind of marker
				if (left == 90)
				{
					shout("Oh! It's washable.", 80);
					gearsounds::play(Sound::BUY);
				}
			}

			void renderScribbles(Drawer& drawer, int width, int height, int frame, int left)
			{
				// Somebody wipes it all off in the end, from left to right
				const int wiped = (left < 70) ? roundToInt((float)(width + 40) * (float)(70 - left) / 70.0f) : 0;
				Vec2f marker(-100.0f, 0.0f);
				for (int k = 0; k < NUM_DOODLES; ++k)
				{
					Doodle& doodle = gDoodles[k];
					const int age = frame - k * DOODLE_STEP;
					if (age < 0 || doodle.mPath.empty())
						break;
					const Vec2f corner(doodle.mPlace.x * (float)width, doodle.mPlace.y * (float)height);
					const float size = (float)DOODLE_SIZE * doodle.mScale;
					const int needed = DOODLE_STEP - 14;
					if (age >= needed)
					{
						if (!doodle.mIsReady)
							makeDoodle(doodle);
						if (wiped < roundToInt(corner.x + size * 0.5f))
							drawer.drawRect(Rectf(corner.x, corner.y, size, size), doodle.mTexture, Color(1.0f, 1.0f, 1.0f, 0.93f));
						continue;
					}
					const size_t shown = doodle.mPath.size() * (size_t)age / (size_t)needed;
					const int thick = roundToInt(3.0f * doodle.mScale);
					for (size_t i = 0; i < shown; ++i)
					{
						const Vec2f& point = doodle.mPath[i];
						if (point.x < 0.0f)
							continue;
						marker = corner + point * doodle.mScale;
						drawer.drawRect(Recti(roundToInt(marker.x) - thick / 2, roundToInt(marker.y) - thick / 2, thick, thick), doodle.mColor);
					}
				}
				if (marker.x > -50.0f)
				{
					// The marker itself: held at an angle, its tip is where it draws
					const int x = roundToInt(marker.x), y = roundToInt(marker.y);
					const Color ink = gDoodles[clamp(frame / DOODLE_STEP, 0, NUM_DOODLES - 1)].mColor;
					for (int k = 0; k < 90; ++k)			// Its outline first, all of it
					{
						const int i = k % 45;
						const int half = (i < 4) ? 1 : (i < 12) ? 3 : 5;
						const Color color = (i < 4) ? ink : (i < 12) ? Color(0.75f, 0.75f, 0.8f) : (i > 34) ? ink : (i == 12 || i == 34) ? Color(0.6f, 0.6f, 0.65f) : Color(0.97f, 0.97f, 1.0f);
						if (k < 45)
							drawer.drawRect(Recti(x + i * 2 / 3 - half - 1, y - i - 1, half * 2 + 2, 3), Color(0.08f, 0.06f, 0.1f));
						else
							drawer.drawRect(Recti(x + i * 2 / 3 - half, y - i, half * 2, 1), color);
					}
				}
				if (left < 70)
				{
					// The sponge
					const int x = wiped - 28, y = height / 2 + roundToInt(std::sin((float)left * 0.35f) * 60.0f);
					drawer.drawRect(Recti(x - 1, y - 25, 36, 50), Color(0.35f, 0.25f, 0.05f));
					drawer.drawRect(Recti(x, y - 24, 34, 48), Color(1.0f, 0.85f, 0.3f));
					for (int k = 0; k < 9; ++k)
						drawer.drawRect(Recti(x + 4 + (k * 11) % 26, y - 20 + (k * 17) % 40, 4, 4), Color(0.85f, 0.65f, 0.15f));
				}
			}
		}


		// ----- Out of air. Not really -----

		namespace
		{
			const int AIR_STEP = 112;					// Between two numbers, as when it's serious
			const int AIR_FIRST = 24;
			const int AIR_OUT = AIR_FIRST + AIR_STEP * 5 + 76;
			const int AIR_HONK = AIR_OUT + 52;
			const int AIR_OVER = AIR_HONK + 210;
			bool gHasJingle = false;

			uint64 getDigit(int index, bool isPale)
			{
				// The game's own numbers: first as thin bubbles, then in their colors. They aren't in the order of a countdown
				static const uint8 PALE[6] = { 1, 2, 2, 1, 3, 0 };
				const int frame = isPale ? PALE[index] : (index == 5) ? 4 : (5 + index);
				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_mischief_digit_%d", frame));
				if (SpriteCollection::instance().hasSprite(key))
					return key;
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				bitmap.create(16, 24, 0);
				const uint32 art = 0x0a9dfc + frame * 0xc0, colors = 0x0a8a3c;
				for (int y = 0; y < 24; ++y)
				{
					for (int x = 0; x < 16; ++x)
					{
						const uint8 pair = emu().readMemory8(art + ((x / 8) * 3 + y / 8) * 32 + (y & 7) * 4 + (x & 7) / 2);
						const int color = (x & 1) ? (pair & 0x0f) : (pair >> 4);
						if (color == 0)
							continue;
						const uint16 packed = emu().readMemory16(colors + color * 2);
						bitmap.setPixel(x, y, 0xff000000 | ((uint32)((packed & 0x0e) * 18)) | ((uint32)(((packed >> 4) & 0x0e) * 18) << 8) | ((uint32)(((packed >> 8) & 0x0e) * 18) << 16));
					}
				}
				sprite.mOffset = Vec2i(-8, -12);
				++item.mChangeCounter;
				return key;
			}

			void endJingle()
			{
				if (!gHasJingle)
					return;
				gHasJingle = false;
				if (emu().readMemory8(0xfffff600) == 0x0c)
					changeMusic(emu().readMemory8(0xffffff91));
			}

			bool updateDrowning(int frame)
			{
				if (frame <= 1)
				{
					gHasJingle = true;
					AudioOut::instance().playAudioDirect(0x31, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
				}
				// Whatever it looks like: nobody drowns while this goes on
				if (isInWater())
				{
					if (frame >= AIR_HONK)
						emu().writeMemory8(0xffffb02c, 30);
					else if (emu().readMemory8(0xffffb02c) < 13)
						emu().writeMemory8(0xffffb02c, 13);
				}
				if (frame >= AIR_OUT && frame < AIR_HONK && isFree() && isOnGround() && !isRolling())
				{
					// That's it. Farewell...
					ControlsIn::instance().removeInputFlags(0, 0x007f);
					emu().writeMemory16(0xffffb018, 0);
					emu().writeMemory16(0xffffb01c, 0);
					emu().writeMemory8(0xffffb020, 0x17);
				}
				if (frame == AIR_OUT)
				{
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					playSound(0x3b);
				}
				if (frame == AIR_HONK)
				{
					gearsounds::play(Sound::HONK);
					shout("HONK HONK!", 62, 1);
					protect(60);
				}
				if (frame == AIR_HONK + 66)
				{
					static const char* const LINES[4] = { "Phew! ...Wait. WHAT?!", "I can BREATHE?! Who did that?!", "That wasn't funny! ...Okay, a little.", "Since when do I drown on LAND?!" };
					shout(isInWater() ? "Fresh air! ...Under water?!" : LINES[rollInt(4)], 110);
					endJingle();
				}
				return frame < AIR_OVER;
			}

			void drawDigits(int frame)
			{
				for (int k = 0; k < 6; ++k)
				{
					const int age = frame - AIR_FIRST - k * AIR_STEP;
					if (age < 0 || age >= 92 || frame >= AIR_HONK)
						continue;
					// Out of the mouth and upwards, until it stops and blinks
					const Vec2f character = getCharacter();
					const Vec2i camera = getCamera();
					const float way = std::min((float)age, 36.0f);
					const float x = character.x - (float)camera.x + (isFacingLeft() ? -8.0f : 8.0f) + std::sin(way * 0.22f) * 4.0f;
					const float y = character.y - (float)camera.y - 8.0f - way * 1.05f;
					if (age > 68 && ((age / 4) & 1))
						continue;
					const bool isPale = (age < 16) || (age > 40 && age < 68 && ((age / 5) & 1));
					const float size = std::min(0.35f + (float)age * 0.05f, 1.0f);
					RenderParts::instance().getSpriteManager().drawCustomSprite(getDigit(k, isPale), Vec2i(roundToInt(x), roundToInt(y)), 0, 0x40, 0x9e30, Color::WHITE, 0.0f, Vec2f(size, size));
				}
			}

			void renderConfetti(Drawer& drawer, int width, int height, int age)
			{
				if (age < 0 || age > 170)
					return;
				static const Color COLORS[6] = { Color(1.0f, 0.25f, 0.2f), Color(1.0f, 0.85f, 0.1f), Color(0.2f, 0.85f, 0.35f), Color(0.25f, 0.55f, 1.0f), Color(0.95f, 0.4f, 0.9f), Color(1.0f, 1.0f, 1.0f) };
				for (int k = 0; k < 64; ++k)
				{
					// From both lower corners, up and then slowly down
					const float side = (k & 1) ? 1.0f : -1.0f;
					const float speed = 1.6f + (float)((k * 37) % 29) * 0.11f, lift = 5.2f + (float)((k * 53) % 31) * 0.09f;
					const float time = (float)age;
					const float drag = (1.0f - std::pow(0.97f, time)) / 0.03f;
					const float x = (float)width * 0.5f - side * ((float)width * 0.5f + 4.0f - speed * drag);
					const float y = (float)height - lift * drag + time * 1.25f;
					const int flat = ((age / 5 + k) % 4);
					Color color = COLORS[k % 6];
					color.a = saturate((float)(170 - age) / 30.0f);
					drawer.drawRect(Recti(roundToInt(x), roundToInt(y), (flat == 1) ? 2 : 4, (flat == 3) ? 1 : 3), color);
				}
			}
		}


		void start(Kind kind, const std::string& from)
		{
			stop();
			gKind = kind;
			gFrom = from;
			gTicks = gCount = 0;
			gNext = 30;
			gShoutTicks = 0;
			gMix = Mix::NONE;
			gNextMix = Mix::SIDES;
			gCrashPhase = CrashPhase::WAITING;
			gCrashKind = rollInt(4);
			gLight = 400.0f;
			gLightsOn = false;
			gCord = Cord();
			for (Eyes& eyes : gEyes)
				eyes = Eyes();
			gCalm = 0.0f;
			if (kind == Kind::BUTTONS)
				gNext = MIX_WARNING + 10;
			else if (kind == Kind::BEES)
				visitjobs::preparePictures();
			else if (kind == Kind::SCRIBBLES)
				startScribbles();
			else if (kind == Kind::DARK)
				gearsounds::play(Sound::PHONE);			// Click
		}

		bool update(int frame, int left)
		{
			gShoutTicks = std::max(gShoutTicks - 1, 0);
			switch (gKind)
			{
				case Kind::BUTTONS:		updateButtons(left);			break;
				case Kind::CRASH:		return updateCrash(left);
				case Kind::HICCUPS:		updateHiccups(left);			break;
				case Kind::DARK:		return updateDark(left);
				case Kind::BEES:		updateBees(frame, left);		break;
				case Kind::SCRIBBLES:	updateScribbles(frame, left);	break;
				case Kind::DROWNING:	return updateDrowning(frame);
				default:				return false;
			}
			return gCount >= 0 || gShoutTicks > 0;
		}

		void draw(int frame, int left)
		{
			if (gKind == Kind::BEES)
			{
				for (size_t k = 0; k < gBees.size(); ++k)
				{
					const Bee& bee = gBees[k];
					visitjobs::drawPicture((((frame + (int)k) / 2) & 1) ? visitjobs::BEE_2 : visitjobs::BEE_1, bee.mPosition.x, bee.mPosition.y, 0x9e15, Color::WHITE, 0.0f, Vec2f(1.0f, 1.0f), bee.mSpeed.x < 0.0f);
				}
			}
			else if (gKind == Kind::DARK && gCord.mIsThere)
			{
				// From somewhere up in the dark
				const float x = gCord.mPosition.x, y = gCord.mPosition.y + gCord.mPull;
				drawBar(x, y - 180.0f, 1.0f, 178.0f, Color(0.85f, 0.85f, 0.9f), 0x9e10);
				drawBar(x - 3.0f, y - 3.0f, 7.0f, 7.0f, Color(0.2f, 0.45f, 0.25f), 0x9e11);
				drawBar(x - 2.0f, y - 2.0f, 5.0f, 5.0f, Color(0.6f, 1.0f, 0.65f), 0x9e12);
			}
			else if (gKind == Kind::DROWNING)
				drawDigits(frame);
			(void)left;
		}

		void render(Drawer& drawer, int width, int height, int frame, int left)
		{
			switch (gKind)
			{
				case Kind::BUTTONS:		renderButtons(drawer, width, left);						break;
				case Kind::CRASH:		renderCrash(drawer, width, height);						return;
				case Kind::DARK:		renderDark(drawer, width, height, left);				break;
				case Kind::SCRIBBLES:	renderScribbles(drawer, width, height, frame, left);	break;
				case Kind::DROWNING:	renderConfetti(drawer, width, height, frame - AIR_HONK);	break;
				default:				break;
			}
			if (gShoutTicks <= 0)
				return;
			const Vec2i camera = getCamera();
			const Vec2f character = getCharacter();
			const Vec2i mouth(roundToInt(character.x) - camera.x, roundToInt(character.y) - camera.y - 22 + (height - VideoOut::instance().getScreenHeight()) / 2);
			if (gShoutSize == 0)
			{
				drawSpeech(drawer, width, height, gShout, 1000, gShoutTicks, mouth);
				return;
			}
			const int shake = ((gShoutTicks / 2) & 1) ? 2 : -2;
			drawer.printText(global::mSonicFontC, Recti(mouth.x - 100 + shake, clamp(mouth.y - 30, 44, height - 40), 200, 18), gShout, 5, Color(1.0f, 0.85f, 0.25f, saturate((float)gShoutTicks / 10.0f)));
		}

		void stop()
		{
			mute(false);
			endJingle();
			gKind = Kind::NONE;
			gBees.clear();
			gShoutTicks = 0;
			for (Doodle& doodle : gDoodles)
			{
				doodle.mPath.clear();
				doodle.mPath.shrink_to_fit();
				if (doodle.mIsReady)
					doodle.mTexture.clearBitmap();
				doodle.mIsReady = false;
			}
		}
	}
}

#endif
