/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik's reaction cam (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSFaceCam.h"
#include "sonic3air/data/N3DSDoom.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace facecam
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			// Lava Reef's boss (boss_lrz2.lemon): the machine, and his head in its window
			constexpr RomSprite machineSprite(uint16 attributes, uint8 frame)
			{
				return { { { ArtLoad::Type::KOSINSKI_MODULED, 0x1715f2, 0x7980 } }, 0x07a1ee, { { 0x187382, attributes, frame, 0, 0, 0x280 } } };
			}
			const RomSprite MACHINE = machineSprite(0x23cc, 0x00);
			const RomSprite HEAD_CALM = machineSprite(0x03cc, 0x0f);
			const RomSprite HEAD_SHOCKED = machineSprite(0x03cc, 0x10);
			const RomSprite HEAD_SOOTY = machineSprite(0x03cc, 0x11);

			// The part of the machine that's in the picture, from its center; everything is shown in twice its size
			const Recti VIEW(-38, -14, 44, 26);
			const int WINDOW_X = -33;				// The window in it
			const int WINDOW_Y = -6;
			const int WINDOW_WIDTH = 42;			// On the screen
			const int WINDOW_HEIGHT = 30;
			const int CAM_WIDTH = 88;
			const int CAM_HEIGHT = 52;

			// In the shared picture, from "doom::PICTURE_X" on
			const Recti FRAME(0, 0, CAM_WIDTH, CAM_HEIGHT);
			const Recti CALM(90, 0, 32, 32);
			const Recti CALM_RIGHT(124, 0, 32, 32);	// Mirrored
			const Recti SHOCKED(158, 0, 48, 32);
			const Recti SOOTY(208, 0, 40, 32);
			const Recti SIGN(90, 34, 34, 28);
			const Recti BACK(134, 34, WINDOW_WIDTH, WINDOW_HEIGHT);
			const Recti POPCORN(178, 34, 18, 20);
			const Recti DOT(200, 34, 5, 5);
			const Recti WHITE(210, 34, 4, 4);
			const Recti DARK(216, 34, 4, 4);
			const Recti NOISE(222, 34, WINDOW_WIDTH, WINDOW_HEIGHT);
			const int TEXTS_Y = 66;					// One after the other, in as many lines as it takes
			const int TEXT_HEIGHT = 10;

			enum class Text : uint8
			{
				HELLO, HURT_1, HURT_2, DEATH_1, DEATH_2, BADNIK_1, BADNIK_2, FAST, RINGS, SHIELD, UNFAIR, SLEEP, AWAKE, BACK_AGAIN, FINISHED,
				CHAT_1, CHAT_2, CHAT_3, BUTTON, CATCH, LIGHTS, CLOSER, FAN, BOO, CHEESE, GIFT, _NUM
			};
			const char* const TEXTS[(int)Text::_NUM] =
			{
				"Is this thing on?", "Ha ha ha ha!", "That looked painful!", "GAME, SET, EGGMAN!", "Again! Again!", "Hey, that one was new!", "My poor badniks!", "No running in here!",
				"Those rings are MINE!", "A shield? Cheater!", "That's not fair!!", "Zzz...", "Huh? What'd I miss?", "That never happened.", "I let you win.",
				"I'm only here to laugh.", "The secret is... nah.", "I would've jumped there.", "What does this do?", "Catch!", "Mood lighting!", "Closer... closer...", "Feel the breeze!", "BOO!",
				"Say cheese!", "Buy a better disguise."
			};
			Recti gTextRects[(int)Text::_NUM];

			enum class Face : uint8 { CALM, SHOCKED, SOOTY };
			enum class Motion : uint8 { NONE, LAUGH, SHAKE, NOD, HIDE, POP_UP };

			// What's going on right now; something more important gets in the way of the rest
			struct Show
			{
				Text mText = Text::_NUM;
				Face mFace = Face::CALM;
				Motion mMotion = Motion::NONE;
				int mPriority = 0;
				int mLeft = 0;				// Frames
				int mAge = 0;
			};

			enum class Trick : uint8 { NONE, THROW, LIGHTS, CLOSER, FAN, BOO, CHEESE, GIFT, _NUM };

			const int BUTTON_FRAMES = 80;			// He says what he's up to before anything happens
			const int LIGHTS_FRAMES = 7 * 60;
			const int CLOSER_FRAMES = 5 * 60;
			const int FAN_FRAMES = 4 * 60;
			const int BORED_FRAMES = 6 * 60;
			const int GIFT_RINGS = 10;
			const uint8 SFX_BUTTON = 0x5b;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_BOO = 0xb6;				// Like the start of a spindash
			const uint8 SFX_CAMERA = 0x5b;
			const uint8 SFX_GIFT = 0x33;

			Show gShow;
			bool gOnAir = false;
			int gSince = 0;					// Frames since he's there
			int gAnimation = 0;
			float gFade = 1.0f;				// Less of him when the character is behind the picture
			bool gAway = false;				// At a boss fight, he has something else to do
			bool gDying = false;
			bool gFinished = false;
			int gBored = 0;
			int gFast = 0;
			int gNextTrick = 0;
			int gNextChat = 0;
			Trick gTrick = Trick::NONE;		// The one he's about to do, or doing
			Trick gLastTrick = Trick::NONE;
			int gTrickTime = 0;				// Negative before it starts
			int gFlash = 0;
			int gLookRight = 0;
			// How things were in the last frame
			bool gWasHurt = false;
			bool gWasSuper = false;
			int gRings = 0;
			uint32 gScore = 0;
			uint8 gBonus = 0;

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

			bool react(Text text, Face face, Motion motion, int priority, int frames)
			{
				if (gShow.mLeft > 0 && gShow.mPriority >= priority)
					return false;
				gShow.mText = text;
				gShow.mFace = face;
				gShow.mMotion = motion;
				gShow.mPriority = priority;
				gShow.mLeft = frames;
				gShow.mAge = 0;
				return true;
			}

			void rememberState()
			{
				EmulatorInterface& emulatorInterface = emu();
				gRings = emulatorInterface.readMemory16(0xfffffe20);
				gScore = emulatorInterface.readMemory32(0xfffffe26);
				gBonus = emulatorInterface.readMemory8(0xffffb02b);
				gWasHurt = (emulatorInterface.readMemory8(0xffffb005) == 0x04);
				gWasSuper = (emulatorInterface.readMemory8(0xfffffe19) != 0);
			}

			void watchPlayer(bool quiet)
			{
				EmulatorInterface& emulatorInterface = emu();
				const int rings = emulatorInterface.readMemory16(0xfffffe20);
				const uint32 score = emulatorInterface.readMemory32(0xfffffe26);
				const uint8 bonus = emulatorInterface.readMemory8(0xffffb02b);
				const bool hurt = (emulatorInterface.readMemory8(0xffffb005) == 0x04);
				const bool isSuper = emulatorInterface.readMemory8(0xfffffe19) != 0;
				const int speed = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb01c));
				const bool moving = speed >= 0x80 || (emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0;

				if (hurt && !gWasHurt)
					react((random(2) == 0) ? Text::HURT_1 : Text::HURT_2, Face::CALM, Motion::LAUGH, 5, 130);
				else if (!quiet)
				{
					if (((bonus & ~gBonus) & 0x02) != 0 || (isSuper && !gWasSuper))
						react(Text::UNFAIR, Face::SHOCKED, Motion::SHAKE, 4, 120);
					else if ((bonus & 0x71) != 0 && (gBonus & 0x71) == 0)
						react(Text::SHIELD, Face::SHOCKED, Motion::NONE, 3, 100);
					else if (score >= gScore + 10 && score < gScore + 1000 && random(2) == 0)		// 100 points: a badnik
						react((random(2) == 0) ? Text::BADNIK_1 : Text::BADNIK_2, Face::SHOCKED, Motion::SHAKE, 2, 90);
					else if (rings / 50 > gRings / 50 && rings > gRings)
						react(Text::RINGS, Face::SHOCKED, Motion::SHAKE, 3, 110);
					gFast = (speed >= 0xa00) ? (gFast + 1) : 0;
					if (gFast == 45)
						react(Text::FAST, Face::CALM, Motion::SHAKE, 2, 100);
				}

				// Nothing to see: he falls asleep, until something happens
				if (moving || hurt || quiet)
				{
					if (gBored >= BORED_FRAMES && gShow.mText == Text::SLEEP)
					{
						gShow.mLeft = 0;
						react(Text::AWAKE, Face::SHOCKED, Motion::POP_UP, 3, 100);
					}
					gBored = 0;
				}
				else if (++gBored >= BORED_FRAMES)
				{
					if (gShow.mText == Text::SLEEP)
						gShow.mLeft = std::max(gShow.mLeft, 2);
					else
						react(Text::SLEEP, Face::CALM, Motion::NOD, 1, 60);
				}
			}

			Trick pickTrick(const Situation& situation)
			{
				while (true)
				{
					const Trick trick = (Trick)(1 + random((uint32)Trick::_NUM - 1));
					if (trick != gLastTrick && !(trick == Trick::FAN && situation.mWindy))
						return trick;
				}
			}

			void startTrick(int camX, int camY)
			{
				EmulatorInterface& emulatorInterface = emu();
				gShow.mLeft = 0;
				switch (gTrick)
				{
					case Trick::THROW:
						react(Text::CATCH, Face::CALM, Motion::LAUGH, 4, 90);
						robotnikraid::throwRandomItem(camX + 20, camY + CAM_HEIGHT);
						playSound(SFX_THROW);
						break;

					case Trick::LIGHTS:
						react(Text::LIGHTS, Face::CALM, Motion::LAUGH, 1, 150);
						playSound(SFX_BUTTON);
						break;

					case Trick::CLOSER:
						react(Text::CLOSER, Face::SHOCKED, Motion::NONE, 1, 150);
						playSound(SFX_BUTTON);
						break;

					case Trick::FAN:
						react(Text::FAN, Face::CALM, Motion::SHAKE, 1, 150);
						playSound(SFX_BUTTON);
						break;

					case Trick::BOO:
						react(Text::BOO, Face::SHOCKED, Motion::POP_UP, 4, 80);
						playSound(SFX_BOO);
						break;

					case Trick::CHEESE:
						react(Text::CHEESE, Face::CALM, Motion::NONE, 4, 90);
						playSound(SFX_CAMERA);
						gFlash = 20;
						break;

					case Trick::GIFT:
						react(Text::GIFT, Face::CALM, Motion::LAUGH, 4, 110);
						gRings = std::min(emulatorInterface.readMemory16(0xfffffe20) + GIFT_RINGS, 999);
						emulatorInterface.writeMemory16(0xfffffe20, (uint16)gRings);
						emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
						playSound(SFX_GIFT);
						break;

					default:
						break;
				}
				static const char* const NAMES[(int)Trick::_NUM] = { "", "throws something", "lights", "closer look", "fan", "boo", "photo", "rings" };
				RMX_LOG_INFO("Face cam: " << NAMES[(int)gTrick]);
			}

			void updateTricks(const Situation& situation)
			{
				EmulatorInterface& emulatorInterface = emu();
				const bool isFree = emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop() && !fairplay::isWaiting();
				if (gTrick == Trick::NONE)
				{
					if (situation.mQuiet || --gNextTrick > 0 || !isFree || gShow.mLeft > 0)
						return;
					gTrick = pickTrick(situation);
					gTrickTime = -BUTTON_FRAMES;
					gLastTrick = gTrick;
					gNextTrick = (16 + (int)random(12)) * 60;
					react(Text::BUTTON, Face::CALM, (gTrick == Trick::BOO) ? Motion::HIDE : Motion::NOD, 4, BUTTON_FRAMES + 30);
					return;
				}
				if (situation.mQuiet)
				{
					gTrick = Trick::NONE;
					return;
				}
				if (gTrickTime < 0)
				{
					if (gTrickTime == -1 && !isFree)
						return;			// Not in the middle of a loop
					if (++gTrickTime == 0)
						startTrick(VideoOut::instance().getScreenWidth() - CAM_WIDTH - 6, 6);
					return;
				}

				++gTrickTime;
				if (gTrick == Trick::BOO && gTrickTime < 9)
				{
					// What a fright! That makes them jump, but not in the air or in a spindash
					if (gTrickTime == 1 && ((emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0 || emulatorInterface.readMemory8(0xffffb03d) != 0))
						gTrickTime = 9;
					else
						ControlsIn::instance().addInputFlags(0, (uint16)ControlsIn::Button::A);
				}
				const int length = (gTrick == Trick::LIGHTS) ? LIGHTS_FRAMES : (gTrick == Trick::CLOSER) ? CLOSER_FRAMES : (gTrick == Trick::FAN) ? FAN_FRAMES : 30;
				if (gTrickTime >= length)
					gTrick = Trick::NONE;
			}

			// How much of something that comes and goes softly
			float getAmount(Trick trick, int length)
			{
				if (gTrick != trick || gTrickTime <= 0)
					return 0.0f;
				return saturate((float)std::min(gTrickTime, length - gTrickTime) / 40.0f);
			}

			void addPart(const Recti& source, float x, float y, float width, float height, float alpha)
			{
				gpu::ImagePart part;
				part.mSourceX = (float)(doom::PICTURE_X + source.x);
				part.mSourceY = (float)source.y;
				part.mSourceWidth = (float)source.width;
				part.mSourceHeight = (float)source.height;
				part.mX = x;
				part.mY = y;
				part.mWidth = width;
				part.mHeight = height;
				part.mAlpha = alpha;
				gpu::addImagePart(part);
			}

			// Only what's in the window
			void addInWindow(const Recti& source, int x, int y, const Recti& window, float alpha)
			{
				const int left = std::max(x, window.x);
				const int top = std::max(y, window.y);
				const int right = std::min(x + source.width, window.x + window.width);
				const int bottom = std::min(y + source.height, window.y + window.height);
				if (right > left && bottom > top)
					addPart(Recti(source.x + left - x, source.y + top - y, right - left, bottom - top), (float)left, (float)top, (float)(right - left), (float)(bottom - top), alpha);
			}

		}

		void start()
		{
			gShow = Show();
			gOnAir = false;
			gSince = 0;
			gFade = 1.0f;
			gLastTrick = Trick::NONE;
			clear();
			gAway = false;
		}

		void beginTry()
		{
			const bool again = gDying;
			clear();
			gDying = false;
			gAway = false;
			gFinished = false;
			gBored = 0;
			gFast = 0;
			gNextTrick = (9 + (int)random(5)) * 60;
			gNextChat = 5 * 60;
			rememberState();
			if (again)
				gShow.mLeft = std::min(gShow.mLeft, 60);
		}

		void clear()
		{
			gTrick = Trick::NONE;
			gFlash = 0;
		}

		void update(const Situation& situation)
		{
			++gAnimation;
			if (!situation.mOwnThrower)
				robotnikraid::updateItems();
			if (gFlash > 0)
				--gFlash;
			if (gShow.mLeft > 0)
			{
				--gShow.mLeft;
				++gShow.mAge;
			}

			if (!gOnAir)
			{
				if (situation.mQuiet)
				{
					rememberState();
					return;
				}
				gOnAir = true;
				gSince = 0;
				react(Text::HELLO, Face::SHOCKED, Motion::POP_UP, 4, 130);
				RMX_LOG_INFO("Face cam: on air");
			}
			++gSince;

			// He's in the boss's machine himself now
			if (situation.mBossFight != gAway)
			{
				gAway = situation.mBossFight;
				gShow.mLeft = 0;
				if (!gAway)
					react(Text::BACK_AGAIN, Face::SOOTY, Motion::NONE, 6, 200);
			}
			if (situation.mFinished && !gFinished && !gAway)
				react(Text::FINISHED, (gShow.mFace == Face::SOOTY && gShow.mLeft > 0) ? Face::SOOTY : Face::CALM, Motion::SHAKE, 7, 300);
			gFinished = situation.mFinished;

			if (!gAway)
			{
				watchPlayer(situation.mQuiet);
				if (!situation.mQuiet && gShow.mLeft == 0 && gTrick == Trick::NONE && --gNextChat <= 0)
				{
					gNextChat = (9 + (int)random(8)) * 60;
					react((Text)((int)Text::CHAT_1 + (int)random(3)), Face::CALM, Motion::NOD, 1, 150);
				}
			}
			Situation tricks = situation;
			tricks.mQuiet = situation.mQuiet || gAway;
			updateTricks(tricks);
			rememberState();

			// He looks to where the character is
			const int x = (int16)(emu().readMemory16(0xffffb010) - emu().readMemory16(0xffffee80));
			const int y = (int16)(emu().readMemory16(0xffffb014) - emu().readMemory16(0xffffee84));
			const int left = VideoOut::instance().getScreenWidth() - CAM_WIDTH - 6;
			gLookRight = clamp(gLookRight + ((x > left + 40) ? 1 : -1), 0, 20);
			const bool behind = x > left - 14 && y < CAM_HEIGHT + 40;
			gFade += clamp((behind ? 0.35f : 1.0f) - gFade, -0.05f, 0.05f);
		}

		void updateWhileDying()
		{
			++gAnimation;
			if (gShow.mLeft > 0)
			{
				--gShow.mLeft;
				++gShow.mAge;
			}
			if (!gDying && gOnAir)
			{
				gAway = false;
				react((random(2) == 0) ? Text::DEATH_1 : Text::DEATH_2, Face::CALM, Motion::LAUGH, 8, 300);
			}
			gDying = true;
			clear();
		}

		void draw()  { robotnikraid::draw(); }

		int getWind()		{ return (gTrick == Trick::FAN && gTrickTime > 0) ? -1 : 0; }
		float getDisco()	{ return getAmount(Trick::LIGHTS, LIGHTS_FRAMES); }
		float getZoom()		{ const float amount = getAmount(Trick::CLOSER, CLOSER_FRAMES); return 1.0f + 0.4f * amount * amount * (3.0f - 2.0f * amount); }

		void render(int width, int height, int pictureTop)
		{
			if (gFlash > 0)
				addPart(WHITE, 0.0f, 0.0f, (float)width, (float)height, (float)gFlash / 20.0f * 0.8f);
			if (!gOnAir)
				return;

			const float in = 1.0f - saturate((float)gSince / 24.0f);
			const int x = width - CAM_WIDTH - 6 + roundToInt(in * in * (float)(CAM_WIDTH + 10));
			const int y = pictureTop + 6;
			const Recti window(x + (WINDOW_X - VIEW.x) * 2, y + (WINDOW_Y - VIEW.y) * 2, WINDOW_WIDTH, WINDOW_HEIGHT);
			addPart(BACK, (float)window.x, (float)window.y, (float)window.width, (float)window.height, gFade);
			const bool showing = (gShow.mLeft > 0);
			if (gSince < 40)
			{
				// The camera has to warm up
				const int shift = (gAnimation * 7) % 20;
				addInWindow(NOISE, window.x, window.y - shift, window, gFade);
				addInWindow(NOISE, window.x, window.y - shift + NOISE.height, window, gFade);
			}
			else if (gAway)
			{
				addInWindow(SIGN, window.x + 5, window.y + 2, window, gFade);
			}
			else
			{
				const Face face = showing ? gShow.mFace : Face::CALM;
				const Motion motion = showing ? gShow.mMotion : Motion::NONE;
				int offsetX = 0;
				int offsetY = 0;
				switch (motion)
				{
					case Motion::LAUGH:		offsetY = ((gShow.mAge / 5) & 1) * 4;  break;
					case Motion::SHAKE:		offsetX = (gShow.mAge < 60) ? ((((gShow.mAge / 3) & 1) != 0) ? 2 : -2) : 0;  break;
					case Motion::NOD:		offsetY = 2 + 2 * roundToInt(1.5f * std::sin((float)gShow.mAge * 0.09f));  break;
					case Motion::HIDE:		offsetY = std::min(gShow.mAge / 2, 17) * 2;  break;
					case Motion::POP_UP:	offsetY = std::max(8 - gShow.mAge, 0) * 4;  break;
					default:				break;
				}
				// All of them are drawn as in the machine: around the same middle, and down to the lower edge of the window
				const Recti& source = (face == Face::SHOCKED) ? SHOCKED : (face == Face::SOOTY) ? SOOTY : (gLookRight >= 10) ? CALM_RIGHT : CALM;
				addInWindow(source, window.x + WINDOW_WIDTH - 2 - source.width + offsetX, window.y + offsetY, window, gFade);
				if (!showing && gSince > 200)
				{
					// Something to eat while he's watching; it's shaking when he takes some
					const int munch = (gAnimation % 90) < 20 ? ((gAnimation / 4) & 1) : 0;
					addInWindow(POPCORN, window.x + 2, window.y + WINDOW_HEIGHT - 16 - munch * 2, window, gFade);
				}
			}
			addPart(FRAME, (float)x, (float)y, (float)CAM_WIDTH, (float)CAM_HEIGHT, gFade);
			if ((gAnimation / 30) & 1)
				addPart(DOT, (float)(x + CAM_WIDTH - 9), (float)(y + 4), (float)DOT.width, (float)DOT.height, gFade);

			if (showing && gShow.mText != Text::_NUM && gSince >= 24)
			{
				const Recti& source = gTextRects[(int)gShow.mText];
				const int left = x + CAM_WIDTH - source.width - 3;
				const float alpha = saturate((float)std::min(gShow.mAge, gShow.mLeft) / 6.0f);
				addPart(DARK, (float)(left - 2), (float)(y + CAM_HEIGHT + 2), (float)(source.width + 5), (float)(TEXT_HEIGHT + 2), alpha);
				addPart(source, (float)left, (float)(y + CAM_HEIGHT + 3), (float)source.width, (float)source.height, alpha);
			}
		}

		void paintTexts(Drawer& drawer)
		{
			int x = 0;
			int y = TEXTS_Y;
			for (int k = 0; k < (int)Text::_NUM; ++k)
			{
				const int textWidth = global::mOxyfontTiny.getWidth(TEXTS[k]) + 2;
				if (x + textWidth > doom::PICTURE_WIDTH)
				{
					x = 0;
					y += TEXT_HEIGHT;
				}
				gTextRects[k] = Recti(x, y, textWidth, TEXT_HEIGHT);
				drawer.printText(global::mOxyfontTiny, Recti(x + 1, y, 0, TEXT_HEIGHT), TEXTS[k], 1, Color(1.0f, 1.0f, 1.0f));
				x += textWidth + 1;
			}
			drawer.printText(global::mOxyfontSmall, Recti(SIGN.x, SIGN.y + 5, SIGN.width, 10), "BRB", 5, Color(1.0f, 0.35f, 0.25f));
		}

		bool drawMachine(Bitmap& outBitmap, Vec2i& outOrigin)
		{
			// The window has to be a hole, for what's behind it
			if (!romsprites::draw(MACHINE, false, outBitmap, &outOrigin))
				return false;
			const Vec2i seed(outOrigin.x - 20, outOrigin.y);
			if (!outBitmap.isValidPosition(seed.x, seed.y))
				return true;
			const uint32 black = outBitmap.getPixel(seed.x, seed.y);
			std::vector<Vec2i> open(1, seed);
			const Recti window(outOrigin.x + WINDOW_X, outOrigin.y + WINDOW_Y, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
			while (!open.empty())
			{
				const Vec2i position = open.back();
				open.pop_back();
				if (!window.contains(position) || !outBitmap.isValidPosition(position.x, position.y) || outBitmap.getPixel(position.x, position.y) != black)
					continue;
				outBitmap.setPixel(position.x, position.y, 0);
				open.emplace_back(position.x - 1, position.y);
				open.emplace_back(position.x + 1, position.y);
				open.emplace_back(position.x, position.y - 1);
				open.emplace_back(position.x, position.y + 1);
			}
			return true;
		}

		bool drawHead(int face, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			return romsprites::draw((face == 1) ? HEAD_SHOCKED : (face == 2) ? HEAD_SOOTY : HEAD_CALM, false, outBitmap, &outOrigin);
		}

		Recti getMachineWindow()
		{
			return Recti(WINDOW_X, WINDOW_Y, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
		}

		void paintPixels(uint32* pixels, int width, int height)
		{
			const auto access = [&](int x, int y) -> uint32&  { return pixels[(doom::PICTURE_X + x) + y * width]; };
			const auto paint = [&](const Recti& rect, const auto& getColor)
			{
				for (int y = 0; y < rect.height && rect.y + y < height; ++y)
				{
					for (int x = 0; x < rect.width; ++x)
						access(rect.x + x, rect.y + y) = getColor(x, y);
				}
			};

			Bitmap bitmap;
			Vec2i origin;
			if (drawMachine(bitmap, origin))
			{
				paint(FRAME, [&](int x, int y) -> uint32
				{
					// With a thin frame, and what isn't part of the machine is dark
					if (x == 0 || y == 0 || x == CAM_WIDTH - 1 || y == CAM_HEIGHT - 1)
						return 0xff000000;
					const Vec2i position(origin.x + VIEW.x + x / 2, origin.y + VIEW.y + y / 2);
					const uint32 color = bitmap.isValidPosition(position.x, position.y) ? bitmap.getPixel(position.x, position.y) : 0;
					if ((color >> 24) != 0)
						return color | 0xff000000;
					const Recti window((WINDOW_X - VIEW.x) * 2, (WINDOW_Y - VIEW.y) * 2, WINDOW_WIDTH, WINDOW_HEIGHT);
					return window.contains(Vec2i(x, y)) ? 0 : 0xff180810;
				});
			}
			else
			{
				RMX_LOG_INFO("Face cam: the machine could not be drawn from the ROM");
			}

			// His faces, all of them with the head's right and lower edge in the same place
			const struct { const RomSprite& mSprite; const Recti& mRect; bool mMirrored; } HEADS[] = { { HEAD_CALM, CALM, false }, { HEAD_CALM, CALM_RIGHT, true }, { HEAD_SHOCKED, SHOCKED, false }, { HEAD_SOOTY, SOOTY, false } };
			for (const auto& head : HEADS)
			{
				if (!romsprites::draw(head.mSprite, head.mMirrored, bitmap, &origin))
					continue;
				paint(head.mRect, [&](int x, int y) -> uint32
				{
					const Vec2i position(origin.x + 8 - head.mRect.width / 2 + x / 2, origin.y + 8 - head.mRect.height / 2 + y / 2);
					const uint32 color = bitmap.isValidPosition(position.x, position.y) ? bitmap.getPixel(position.x, position.y) : 0;
					return ((color >> 24) != 0) ? (color | 0xff000000) : 0;
				});
			}

			// The rest is made up here
			paint(BACK, [](int x, int y) -> uint32
			{
				const int light = std::max(0, 40 - std::abs(x - 28) - y / 2);		// The glow of his screens
				return 0xff000000 | ((uint32)(20 + light) << 16) | ((uint32)(8 + light / 2) << 8) | (uint32)(16 + light / 3);
			});
			uint32 noise = 12345;
			paint(NOISE, [&](int x, int) -> uint32
			{
				if ((x & 1) == 0)
					noise = noise * 1103515245u + 12345u;
				const uint32 value = (noise >> 16) & 0xdf;
				return 0xff000000 | value * 0x010101;
			});
			paint(DOT, [](int x, int y) -> uint32  { return ((x == 0 || x == 4) && (y == 0 || y == 4)) ? 0 : 0xff2828ff; });
			paint(WHITE, [](int, int) -> uint32  { return 0xffffffff; });
			paint(DARK, [](int, int) -> uint32  { return 0xb0000000; });
			paint(POPCORN, [](int x, int y) -> uint32
			{
				// A striped bucket, with twice as big pixels as everything else in there
				static const char* const ART[10] = { "..oo.oo..", ".oOoOoOo.", "oOoooOoOo", "rwrwrwrwr", "rwrwrwrwr", "rwrwrwrwr", ".wrwrwrw.", ".wrwrwrw.", ".wrwrwrw.", ".wrwrwrw." };
				switch (ART[y / 2][x / 2])
				{
					case 'o':	return 0xffa0e8ff;
					case 'O':	return 0xff50b8f0;
					case 'r':	return 0xff2020d8;
					case 'w':	return 0xfff0f0f0;
					default:	return 0;
				}
			});
			// The sign has its text already
			for (int y = 0; y < SIGN.height; ++y)
			{
				for (int x = 0; x < SIGN.width; ++x)
				{
					uint32& pixel = access(SIGN.x + x, SIGN.y + y);
					const bool pole = (y >= 20);
					if (pole ? (x < 15 || x >= 19) : ((x < 2 || x >= SIGN.width - 2) && (y < 2 || y >= 18)))
					{
						pixel = 0;
						continue;
					}
					const bool edge = !pole && (x < 2 || x >= SIGN.width - 2 || y < 2 || y >= 18);
					const uint32 board = pole ? 0xff30507a : edge ? 0xff406aa0 : 0xffc8e8f8;
					const uint32 through = 255 - (pixel >> 24);
					uint32 result = 0xff000000;
					for (int shift = 0; shift < 24; shift += 8)
						result |= std::min<uint32>(((pixel >> shift) & 0xff) + ((board >> shift) & 0xff) * through / 255, 255) << shift;
					pixel = result;
				}
			}
		}
	}
}

#endif
