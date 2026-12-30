/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Secret Goal while it's being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSSecretGoal.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRushGate.h"
#include "sonic3air/Game.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSGoalHunt.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/platform/3ds/N3DSRingRush.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace secretgoal
	{
		namespace
		{
			using namespace goalhunt;
			using gear::rgb;

			const uint8 SFX_BEEP = 0x5b;
			const uint8 SFX_CLUE = 0x63;
			const uint8 SFX_SHOWS_UP = 0xb3;
			const uint8 SFX_MOVES = 0x73;
			const uint8 SFX_FOUND = 0xaf;
			const uint8 MUSIC_RESULTS = 0x29;

			// All the texts, painted once into a picture for the GPU
			enum Text { TEXT_TITLE = 0, TEXT_LOOK, TEXT_FREEZING, TEXT_COLD, TEXT_WARM, TEXT_HOT, TEXT_BURNING, TEXT_FOUND, TEXT_MOVED, TEXT_CLUE, TEXT_TOO_FAR, TEXT_SHOWS_UP, TEXT_THEY_FOUND, TEXT_MISSED, TEXT_TOGETHER, TEXT_RINGS, TEXT_ACT, NUM_TEXTS };		// The last one has a row for itself
			std::string gTexts[NUM_TEXTS];
			int gTextWidth[NUM_TEXTS] = {};
			const int TEXT_HEIGHT = 24;
			const int TEXT_COLUMN = 196;
			const int DIGIT_WIDTH = 16;
			const int DIGITS_Y = 9 * TEXT_HEIGHT;
			const int PAINTED_WIDTH = 2 * TEXT_COLUMN;
			const int PAINTED_HEIGHT = 10 * TEXT_HEIGHT;
			const int TWINKLE_X = 400;				// Next to the texts
			const int TWINKLE_SIZE = 17;
			const int STAR_X = 420;					// A golden one, and what's there without it
			const int STAR_SIZE = 21;
			const int DOT_X = 400;					// One for each heat, and an empty one
			const int DOT_Y = 26;
			const int DOT_SIZE = 11;
			const int CARD_X = 400;					// The photo, half as large
			const int CARD_Y = 48;
			const int CARD_WIDTH = 110;
			const int CARD_HEIGHT = 76;
			bool gImageMade = false;
			std::vector<uint32> gPixels;

			const uint32 HEAT_COLORS[5] = { 0x80d8ff, 0x4888ff, 0xffd840, 0xff9020, 0xff3820 };
			const char* const HEAT_NAMES[5] = { "FREEZING", "COLD", "WARM", "HOT", "BURNING HOT" };

			const int PHOTO_WIDTH = 208;
			const int PHOTO_HEIGHT = 128;
			const int PHOTO_GROUND = 94;			// Where the ground is in it
			std::vector<uint32> gPhoto;				// As it is
			std::vector<uint32> gBlurred;			// As it's shown

			// The hunt
			bool gActive = false;					// There's a goal in this act
			bool gTogether = false;
			int gAct = 0;
			uint32 gSeed = 1;
			uint8 gWho = BOTH;
			int gMoves = 0;
			int gAskedMoves = 0;					// With the button
			int gMovedAt = 0;						// The time then
			Spot gSpot;
			int gClue = 0;
			int gExtraClues = 0;
			int gTime = 0;							// Frames in this act
			float gDistance = 99999.0f;
			float gOtherDistance = -1.0f;
			Heat gHeat = Heat::FREEZING;
			int gHeatAge = 0;						// Frames since it changed
			int gBeepIn = 0;
			int gShownFrames = 0;					// Since it has shown itself, 0 for not yet
			bool gFound = false;
			bool gByOther = false;
			int gFoundFrames = 0;
			Vec2i gGateAt;
			int gPrizeSlot = 0;
			uint32 gPhotoVersion = 0;				// Another number for each change
			int gMessage = -1;
			int gMessageFrames = 0;
			int gActFrames = 0;						// Of the game, since the act started
			uint8 gStarPost = 0;
			uint16 gFrameNumber = 0;
			bool gHasFrameNumber = false;
			bool gNewTry = true;
			bool gHasSpark = false;

			struct Twinkle
			{
				int mX = 0, mY = 0;
				int mAge = 99;
			};
			const int MAX_TWINKLES = 8;
			const int TWINKLE_FRAMES = 26;
			Twinkle gTwinkles[MAX_TWINKLES];

			// Alone
			bool gRunning = false;
			bool gStarting = false;
			uint8 gCharacters = 0;
			Plan gPlan;
			int gRound = 0;
			int gTimes[NUM_ROUNDS] = {};			// 0 for not found
			int gStars[NUM_ROUNDS] = {};
			uint32 gRings = 0;
			bool gFading = false;
			bool gResults = false;
			float gResultTime = 0.0f;
			uint32 gPaid = 0;
			uint32 gXp = 0;
			bool gNewRecord = false;
			int gCountedStars = 0;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx, float volume = 1.0f)
			{
				AudioReference ref;
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND, &ref);
				if (volume < 1.0f)
					ref.setVolume(volume);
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

			void showMessage(int text, int frames)
			{
				gMessage = text;
				gMessageFrames = frames;
			}


			// ----- The photo -----

			uint32 getSky(int zone, int y)
			{
				struct Sky { uint32 mTop, mBottom; };
				static const Sky SKIES[12] = { { 0x2850c8, 0x90d0f0 }, { 0x103050, 0x306878 }, { 0x3070d8, 0xc0e8ff }, { 0x100830, 0x482068 }, { 0x101838, 0x384878 }, { 0x4878d8, 0xd0f0ff },
											   { 0x281858, 0xd07870 }, { 0x204828, 0x78a858 }, { 0x3868c0, 0xf0d890 }, { 0x200810, 0x602018 }, { 0x3068d0, 0xa0d0ff }, { 0x040410, 0x182048 } };
				const Sky& sky = SKIES[clamp(zone, 0, 11)];
				return gear::mix(rgb(sky.mTop), rgb(sky.mBottom), y * 256 / PHOTO_HEIGHT);
			}

			void takePhoto()
			{
				gPhoto.assign((size_t)(PHOTO_WIDTH * PHOTO_HEIGHT), 0xff000000);
				EmulatorInterface& emulatorInterface = emu();
				const uint8* vram = emulatorInterface.getVRam();
				const PaletteBase& palette = RenderParts::instance().getPaletteManager().getMainPalette(0);
				uint32 colors[64];
				for (int k = 0; k < 64; ++k)
					colors[k] = palette.getEntry(k) | 0xff000000;
				const int widthInChunks = emulatorInterface.readMemory16(0xffff8000);
				const int heightInChunks = std::max<int>(emulatorInterface.readMemory16(0xffff8004), 1);
				const int left = (int)gSpot.mX - PHOTO_WIDTH / 2;
				const int top = (int)gSpot.mY - PHOTO_GROUND;
				const int zone = getAct(gAct).mZone;
				for (int y = 0; y < PHOTO_HEIGHT; ++y)
				{
					const uint32 sky = getSky(zone, y);
					std::fill_n(&gPhoto[(size_t)(y * PHOTO_WIDTH)], PHOTO_WIDTH, sky);
				}
				for (int py = top & ~7; py < top + PHOTO_HEIGHT; py += 8)
				{
					for (int px = left & ~7; px < left + PHOTO_WIDTH; px += 8)
					{
						if (px < 0 || py < 0 || (px >> 7) >= widthInChunks || (py >> 7) >= heightInChunks)
							continue;
						const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((py >> 7) & 0x1f) * 4);
						const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (px >> 7));
						const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
						const uint16 block = emulatorInterface.readMemory16(chunkData + ((py >> 4) & 7) * 16 + ((px >> 4) & 7) * 2);
						const int column = ((px >> 3) & 1) ^ ((block & 0x0400) ? 1 : 0);
						const int line = ((py >> 3) & 1) ^ ((block & 0x0800) ? 1 : 0);
						const uint16 tile = emulatorInterface.readMemory16(0xffff9000 + (block & 0x03ff) * 8 + line * 4 + column * 2) ^ ((block & 0x0400) ? 0x0800 : 0) ^ ((block & 0x0800) ? 0x1000 : 0);
						const uint8* pattern = &vram[(tile & 0x07ff) * 0x20];
						const uint32* line64 = &colors[((tile >> 13) & 3) * 16];
						for (int y = 0; y < 8; ++y)
						{
							const int toY = py + y - top;
							if (toY < 0 || toY >= PHOTO_HEIGHT)
								continue;
							// Patterns are stored in words, their bytes swapped
							const uint8* bytes = &pattern[((tile & 0x1000) ? (7 - y) : y) * 4];
							for (int x = 0; x < 8; ++x)
							{
								const int toX = px + x - left;
								if (toX < 0 || toX >= PHOTO_WIDTH)
									continue;
								const int fromX = (tile & 0x0800) ? (7 - x) : x;
								const uint8 pair = bytes[(fromX >> 1) ^ 1];
								const uint8 color = (fromX & 1) ? (pair & 0x0f) : (pair >> 4);
								if (color != 0)
									gPhoto[(size_t)(toX + toY * PHOTO_WIDTH)] = line64[color];
							}
						}
					}
				}
				if (gHasSpark)
				{
					// Somebody looks in from the side
					const int centerX = PHOTO_WIDTH - 13;
					const int centerY = PHOTO_GROUND - 11;
					for (int y = -10; y <= 10; ++y)
					{
						for (int x = -10; x <= 10; ++x)
						{
							const float angle = std::atan2((float)y, (float)x);
							const float radius = std::sqrt((float)(x * x + y * y));
							if (radius > 5.5f + 4.0f * std::pow(std::fabs(std::cos(angle * 4.0f)), 3.0f))
								continue;
							const bool isEye = (y >= -2 && y <= 1 && (x == -3 || x == 1));
							gPhoto[(size_t)(centerX + x + (centerY + y) * PHOTO_WIDTH)] = isEye ? rgb(0x302018) : rgb(0xe08050);
						}
					}
				}
			}

			void blurPhoto()
			{
				gBlurred = gPhoto;
				const int block = getPhotoBlock(gClue);
				if (block > 1)
				{
					for (int top = 0; top < PHOTO_HEIGHT; top += block)
					{
						for (int left = 0; left < PHOTO_WIDTH; left += block)
						{
							const int right = std::min(left + block, PHOTO_WIDTH);
							const int bottom = std::min(top + block, PHOTO_HEIGHT);
							uint32 r = 0, g = 0, b = 0;
							for (int y = top; y < bottom; ++y)
							{
								for (int x = left; x < right; ++x)
								{
									const uint32 color = gPhoto[(size_t)(x + y * PHOTO_WIDTH)];
									r += color & 0xff;
									g += (color >> 8) & 0xff;
									b += (color >> 16) & 0xff;
								}
							}
							const uint32 count = (uint32)((right - left) * (bottom - top));
							const uint32 average = 0xff000000 | ((b / count) << 16) | ((g / count) << 8) | (r / count);
							for (int y = top; y < bottom; ++y)
								std::fill_n(&gBlurred[(size_t)(left + y * PHOTO_WIDTH)], right - left, average);
						}
					}
				}
				++gPhotoVersion;
			}

			void putCardIntoImage()
			{
				if (gPixels.empty() || gBlurred.empty())
					return;
				for (int y = 0; y < CARD_HEIGHT; ++y)
				{
					for (int x = 0; x < CARD_WIDTH; ++x)
					{
						uint32 color = rgb(0xf4f0e4);
						const int px = (x - 3) * 2;
						const int py = (y - 3) * 2;
						if (px >= 0 && py >= 0 && px < PHOTO_WIDTH && py < PHOTO_HEIGHT)
						{
							const uint32 a = gBlurred[(size_t)(px + py * PHOTO_WIDTH)];
							const uint32 b = gBlurred[(size_t)(px + 1 + (py + 1) * PHOTO_WIDTH)];
							color = 0xff000000 | (((a & 0xfefefe) >> 1) + ((b & 0xfefefe) >> 1));
						}
						else if (x == 0 || y == 0 || x == CARD_WIDTH - 1 || y == CARD_HEIGHT - 1)
							color = rgb(0x282430);
						gPixels[(size_t)(CARD_X + x + (CARD_Y + y) * gpu::IMAGE_WIDTH)] = color;
					}
				}
				gpu::setImage((const uint32_t*)gPixels.data(), gpu::IMAGE_WIDTH, gpu::IMAGE_HEIGHT);
			}

			void showNewPhoto()
			{
				takePhoto();		// Each time: colors fade in at first, and some patterns get loaded on the way
				blurPhoto();
				putCardIntoImage();
			}


			// ----- The goal -----

			void placeGoal()
			{
				gSpot = getSpot(gAct, gSeed, gMoves, gWho, gTogether ? -1 : getPart(gPlan.mSeed, gRound));
				gShownFrames = 0;
				gClue = 0;
				gExtraClues = 0;
				gHasSpark = (((gSeed >> 9) + (uint32)gMoves) % 9 == 0);
				RMX_LOG_INFO("Secret Goal: it's at " << gSpot.mX << ", " << gSpot.mY << ", " << gMoves << " moves");
			}

			void beginAct(int act, uint32 seed, bool together)
			{
				gActive = true;
				gTogether = together;
				gAct = act;
				gSeed = seed;
				gMoves = 0;
				gAskedMoves = 0;
				gMovedAt = 0;
				gTime = 0;
				gFound = false;
				gByOther = false;
				gFoundFrames = 0;
				gDistance = 99999.0f;
				gOtherDistance = -1.0f;
				gHeat = Heat::FREEZING;
				gHeatAge = 999;
				gBeepIn = 60;
				gMessage = -1;
				gMessageFrames = 0;
				gActFrames = 0;
				gStarPost = 0;
				gHasFrameNumber = false;
				gNewTry = true;
				gWho = BOTH;
				gPhoto.clear();
				gBlurred.clear();
				gImageMade = false;
				for (Twinkle& twinkle : gTwinkles)
					twinkle.mAge = 99;
				placeGoal();
				rushgate::prepare(0);
			}

			void endAct()
			{
				if (!gActive)
					return;
				gActive = false;
				rushgate::clear();
				gpu::clearImageParts();
				gPixels = std::vector<uint32>();
				gPhoto = std::vector<uint32>();
				gBlurred = std::vector<uint32>();
			}

			void onFound(bool byOther)
			{
				if (gFound)
					return;
				gFound = true;
				gByOther = byOther;
				gFoundFrames = 1;
				const int x = emu().readMemory16(0xffffb010);
				const int y = (int16)emu().readMemory16(0xffffb014);
				gGateAt = byOther ? Vec2i(x, y) : Vec2i((int)gSpot.mX, y + getDistanceY((int)gSpot.mY - rushgate::CENTER_UP, y, getHeightMask()));
				gPrizeSlot = ringrush::pickPrize(random(0x10000));
				if (gTogether)
				{
					// The same prize for both would need another message; the time is what counts here
					goalhunt::onFoundTogether();
				}
				rushgate::enter(gGateAt, gPrizeSlot);
				playSound(SFX_FOUND);
				showMessage(byOther ? TEXT_THEY_FOUND : TEXT_FOUND, 250);
			}

			void twinkleAt(int x, int y)
			{
				for (Twinkle& twinkle : gTwinkles)
				{
					if (twinkle.mAge < TWINKLE_FRAMES)
						continue;
					twinkle.mX = x;
					twinkle.mY = y;
					twinkle.mAge = 0;
					return;
				}
			}

			// Once for each frame of the game in the act, as long as nobody has found it
			void updateHunt(int characterX, int characterY, int mask)
			{
				// It doesn't stay forever
				const int moves = gTime / MOVE_FRAMES + gAskedMoves;
				if (gTogether ? (moves > gMoves) : (gAskedMoves > 0 || gTime - gMovedAt >= MOVE_FRAMES))
				{
					gMoves = gTogether ? moves : (gMoves + 1);
					gAskedMoves = 0;
					gMovedAt = gTogether ? (gTime / MOVE_FRAMES * MOVE_FRAMES) : gTime;
					placeGoal();
					showNewPhoto();
					showMessage(TEXT_MOVED, 150);
					playSound(SFX_MOVES);
				}

				// Clues come with the time, with star posts and with the act's own giant rings
				const uint8 starPost = emu().readMemory8(0xfffffe2a) & 0x7f;		// checkpoint.number
				if (starPost > gStarPost)
				{
					gStarPost = starPost;
					++gExtraClues;
				}
				gExtraClues += chaosmode::takeGiantRings(true) * 2;
				const int clue = std::min((gTime - gMovedAt) / CLUE_FRAMES + gExtraClues, NUM_CLUES - 1);
				if (gPhoto.empty() || gActFrames == 45 || gActFrames == 120)
				{
					gClue = clue;
					showNewPhoto();
				}
				else if (clue > gClue)
				{
					gClue = clue;
					showNewPhoto();
					if (gTime > 60)
					{
						showMessage(TEXT_CLUE, 100);
						playSound(SFX_CLUE, 0.7f);
					}
				}

				const int goalY = (int)gSpot.mY - rushgate::CENTER_UP;
				const float dx = (float)((int)gSpot.mX - characterX);
				const float dy = (float)getDistanceY(goalY, characterY, mask);
				gDistance = std::sqrt(dx * dx + dy * dy);
				const Heat heat = getHeat(gDistance);
				++gHeatAge;
				if (heat != gHeat)
				{
					gHeat = heat;
					gHeatAge = 0;
				}
				const int pause = getBeepPause(gDistance);
				if (pause == 0)
					gBeepIn = 20;
				else if (--gBeepIn <= 0 || gBeepIn > pause)
				{
					if (gBeepIn <= 0 && gShownFrames == 0)
						playSound(SFX_BEEP, 0.3f + 0.4f * getWarmth(gDistance));
					gBeepIn = pause;
				}

				if (gShownFrames == 0)
				{
					if (gDistance < 420.0f && (gActFrames % 23) == 0)
						twinkleAt((int)gSpot.mX - 30 + (int)random(60), goalY - 30 + (int)random(70));
					if (gDistance < (float)REVEAL_DISTANCE)
					{
						gShownFrames = 1;
						playSound(SFX_SHOWS_UP);
						showMessage(TEXT_SHOWS_UP, 70);
						for (int k = 0; k < MAX_TWINKLES; ++k)
						{
							gTwinkles[k].mX = (int)gSpot.mX + roundToInt(std::cos((float)k * 0.785f) * 34.0f);
							gTwinkles[k].mY = goalY + roundToInt(std::sin((float)k * 0.785f) * 34.0f);
							gTwinkles[k].mAge = k;
						}
					}
				}
				else
				{
					++gShownFrames;
					if (gShownFrames > 14 && std::fabs(dx) < 34.0f && std::fabs(dy) < 58.0f)
						onFound(false);
				}
			}

			void stayInside(int characterX)
			{
				// Further on is the end of the act, and it's never there
				const int end = (int)getAct(gAct).mEndX + 80;
				if (characterX <= end)
					return;
				emu().writeMemory16(0xffffb010, (uint16)end);
				for (const uint32 speed : { 0xffffb018u, 0xffffb01cu })
				{
					if ((int16)emu().readMemory16(speed) > 0)
						emu().writeMemory16(speed, 0);
				}
				if (gMessageFrames == 0 || gMessage != TEXT_TOO_FAR)
					showMessage(TEXT_TOO_FAR, 90);
			}

			// Returns true for a new frame of the game while the act is running
			bool isNewFrame()
			{
				EmulatorInterface& emulatorInterface = emu();
				if ((int8)emulatorInterface.readMemory8(0xfffff711) == 0)		// global.level_started: the level gets loaded (again)
				{
					gNewTry = true;
					if (!gTogether)
						chaosmode::skipLevelIntro();
				}
				if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0)
					return false;
				const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);		// level.framecounter
				const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
				gHasFrameNumber = true;
				gFrameNumber = frameNumber;
				return newFrame && emulatorInterface.readMemory8(0xffffb005) >= 0x02;
			}

			void updateAct()
			{
				EmulatorInterface& emulatorInterface = emu();
				++gActFrames;
				if (gMessageFrames > 0)
					--gMessageFrames;
				for (Twinkle& twinkle : gTwinkles)
					twinkle.mAge = std::min(twinkle.mAge + 1, 99);
				const uint8 baseState = emulatorInterface.readMemory8(0xffffb005);
				if (gNewTry && baseState < 0x06)
				{
					gNewTry = false;
					gStarPost = std::max(gStarPost, (uint8)(emulatorInterface.readMemory8(0xfffffe2a) & 0x7f));
				}
				if (gFound)
				{
					++gFoundFrames;
					if (rushgate::isRunning())
						rushgate::update();
					return;
				}
				if (baseState >= 0x06)
					return;
				const int characterX = emulatorInterface.readMemory16(0xffffb010);
				const int characterY = emulatorInterface.readMemory16(0xffffb014);
				updateHunt(characterX, characterY, getHeightMask());
				if (!gFound)
					stayInside(characterX);
			}


			// ----- The bottom screen -----

			std::string getTimeText(int frames)
			{
				return String(0, "%d:%02d", frames / 3600, frames / 60 % 60).toStdString();
			}

			class PhotoPage : public bottomscreen::Page
			{
			public:
				virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
				{
					if (touch.mDown && gActive && !gFound)
					{
						if (RESTART.contains(Vec2i(touch.mX, touch.mY)))
							mWantsRestart = true;
						else if (MOVE.contains(Vec2i(touch.mX, touch.mY)) && gTime - gMovedAt > 180)
							gAskedMoves = 1;
					}
					mParts.clear();
					mCanvas.setPixels((uint32*)canvas);
					mCanvas.resetClip();
					const auto add = [this](const Recti& rect)
					{
						Area area;
						area.mX = rect.x;
						area.mY = rect.y;
						area.mWidth = rect.width;
						area.mHeight = rect.height;
						mParts.push_back(area);
					};
					const int warmth = gFound ? 100 : roundToInt(getWarmth(gDistance) * 100.0f);
					const int seconds = gTime / 60;
					if (everything || mLastRound != gRound || mLastFound != gFound)
					{
						drawBack();
						everything = true;
					}
					if (everything || mLastPhoto != gPhotoVersion)
					{
						drawPhoto();
						add(CARD);
					}
					if (everything || mLastWarmth != warmth || mLastHeat != gHeat)
					{
						drawThermometer(warmth);
						add(TUBE);
					}
					if (everything || mLastSeconds != seconds)
					{
						drawTime();
						add(CLOCK);
					}
					mLastPhoto = gPhotoVersion;
					mLastWarmth = warmth;
					mLastHeat = gHeat;
					mLastSeconds = seconds;
					mLastRound = gRound;
					mLastFound = gFound;
					Area area;
					if (everything)
						mParts.clear();
					if (everything || !mParts.empty())
					{
						area.mWidth = gear::Canvas::WIDTH;
						area.mHeight = gear::Canvas::HEIGHT;
					}
					return area;
				}

				bool takeRestart()
				{
					const bool result = mWantsRestart;
					mWantsRestart = false;
					return result;
				}

			private:
				void drawBack()
				{
					// A desk with a map on it
					mCanvas.fill(Recti(0, 0, 320, 240), rgb(0x141830));
					for (int y = 0; y < 240; y += 16)
						mCanvas.fill(Recti(0, y, 320, 1), rgb(0x1c2244));
					for (int x = 0; x < 320; x += 16)
						mCanvas.fill(Recti(x, 0, 1, 240), rgb(0x1c2244));
					for (int k = 0; k < 26; ++k)
						mCanvas.drawDisc(236.0f - (float)k * 11.0f, 30.0f + std::sin((float)k * 0.55f) * 22.0f + (float)k * 6.5f, 2.0f, rgb(0x2c3468));
					mCanvas.drawPanel(TITLE, rgb(0xffcc33), 90);
					mCanvas.drawLabel(TITLE, "SECRET GOAL  " + std::to_string(gRound + 1) + " / " + std::to_string(NUM_ROUNDS), rgb(0xffffff));
					mCanvas.drawPanel(RESTART, rgb(0x60a8ff), gFound ? 20 : 110);
					mCanvas.drawLabel(RESTART, "BACK TO THE START", rgb(gFound ? 0x8088a0 : 0xffffff));
					mCanvas.drawPanel(MOVE, rgb(0xff80c0), gFound ? 20 : 110);
					mCanvas.drawLabel(MOVE, "HIDE IT AGAIN", rgb(gFound ? 0xa08898 : 0xffffff));
				}

				void drawPhoto()
				{
					mCanvas.fill(CARD, rgb(0xf4f0e4));
					mCanvas.fill(Recti(CARD.x, CARD.y + CARD.height - 1, CARD.width, 1), rgb(0x9890a0));
					mCanvas.fill(Recti(CARD.x + CARD.width - 1, CARD.y, 1, CARD.height), rgb(0x9890a0));
					const int left = CARD.x + 8;
					const int top = CARD.y + 7;
					if (gBlurred.empty())
						mCanvas.fill(Recti(left, top, PHOTO_WIDTH, PHOTO_HEIGHT), rgb(0x302c38));
					for (int y = 0; y < PHOTO_HEIGHT && !gBlurred.empty(); ++y)
						memcpy(&mCanvas.access(left, top + y), &gBlurred[(size_t)(y * PHOTO_WIDTH)], (size_t)PHOTO_WIDTH * sizeof(uint32));
					const Act& act = getAct(gAct);
					const std::string where = std::string(challenges::getZoneName(act.mZone)) + " " + std::to_string(act.mAct + 1);
					static const char* const NOTES[NUM_CLUES] = { "...what is that?", "...the camera moved", "...getting there", "...nearly in focus", "...right here!" };
					mCanvas.drawText(global::mOxyfontSmall, Recti(left, top + PHOTO_HEIGHT + 2, PHOTO_WIDTH, 16), where + NOTES[clamp(gClue, 0, NUM_CLUES - 1)], 5, rgb(0xffe8a8));
				}

				void drawThermometer(int warmth)
				{
					mCanvas.fill(TUBE, rgb(0x141830));
					const uint32 color = rgb(HEAT_COLORS[(int)gHeat]);
					const float x = (float)(TUBE.x + 24);
					const float top = (float)(TUBE.y + 12);
					const float bottom = (float)(TUBE.y + TUBE.height - 16);
					mCanvas.drawLine(Vec2f(x, top), Vec2f(x, bottom), 9.0f, rgb(0xc8d0e8));
					mCanvas.drawDisc(x, bottom, 15.0f, rgb(0xc8d0e8));
					mCanvas.drawLine(Vec2f(x, top), Vec2f(x, bottom), 6.5f, rgb(0x202848));
					mCanvas.drawDisc(x, bottom, 12.0f, color);
					const float level = bottom - 10.0f - (bottom - 10.0f - top) * (float)warmth / 100.0f;
					mCanvas.drawLine(Vec2f(x, level), Vec2f(x, bottom), 5.0f, color);
					mCanvas.drawDisc(x - 4.0f, bottom - 4.0f, 3.0f, rgb(0xffffff), 150);
					for (int k = 0; k < 5; ++k)
					{
						// How hot it can get. Where it is right now lights up
						const int y = roundToInt(bottom - 24.0f - (bottom - 24.0f - top) * (float)k / 4.0f);
						static const char* const SHORT[5] = { "BRRR", "COLD", "WARM", "HOT", "HOT!!" };
						mCanvas.fill(Recti(TUBE.x + 35, y, 5, 1), rgb(0x8088b0));
						mCanvas.drawText(global::mOxyfontTiny, Recti(TUBE.x + 42, y - 5, TUBE.width - 42, 10), SHORT[k], 1, (k == (int)gHeat) ? rgb(HEAT_COLORS[k]) : rgb(0x586090));
					}
				}

				void drawTime()
				{
					mCanvas.fill(CLOCK, rgb(0x141830));
					int total = gTime;
					for (int k = 0; k < gRound; ++k)
						total += gTimes[k];
					mCanvas.drawText(global::mOxyfontSmall, Recti(CLOCK.x, CLOCK.y, 90, CLOCK.height), "TIME " + getTimeText(total), 4, rgb(0xffffff));
					const int left = std::max(MOVE_FRAMES - (gTime - gMovedAt), 0);
					mCanvas.drawText(global::mOxyfontTiny, Recti(CLOCK.x + 92, CLOCK.y, CLOCK.width - 92, CLOCK.height), gFound ? std::string("FOUND!") : ("It gets bored and moves in " + getTimeText(left)), 6, (left < 20 * 60) ? rgb(0xff8060) : rgb(0xa8b0d8));
				}

			private:
				const Recti TITLE   = Recti(6, 4, 308, 20);
				const Recti CARD    = Recti(8, 30, 224, 154);
				const Recti TUBE    = Recti(238, 30, 78, 154);
				const Recti CLOCK   = Recti(10, 188, 300, 14);
				const Recti RESTART = Recti(8, 206, 150, 28);
				const Recti MOVE    = Recti(164, 206, 148, 28);

				gear::Canvas mCanvas;
				bool mWantsRestart = false;
				uint32 mLastPhoto = 0;
				int mLastWarmth = -1;
				Heat mLastHeat = Heat::FREEZING;
				int mLastSeconds = -1;
				int mLastRound = -1;
				bool mLastFound = false;
			};
			PhotoPage gPage;


			// ----- On the top screen -----

			void prepareTexts()
			{
				static const char* const FIXED[NUM_TEXTS] = { "SECRET GOAL", "FIND IT", "FREEZING", "COLD", "WARM", "HOT", "BURNING HOT", "FOUND IT", "IT MOVED", "NEW PHOTO", "WRONG WAY", "THERE IT IS", "THEY GOT IT", "IT GOT AWAY", "TEAM UP", "RINGS", "" };
				for (int k = 0; k < NUM_TEXTS; ++k)
					gTexts[k] = FIXED[k];
				const Act& act = getAct(gAct);
				std::string name = std::string(challenges::getZoneName(act.mZone)) + " " + std::to_string(act.mAct + 1);
				for (char& ch : name)
					ch = (char)toupper(ch);
				gTexts[TEXT_ACT] = name;
				gImageMade = false;
			}

			inline int getTextX(int text)  { return (text == TEXT_ACT) ? 0 : ((text % 2) * TEXT_COLUMN); }
			inline int getTextY(int text)  { return ((text == TEXT_ACT) ? 8 : (text / 2)) * TEXT_HEIGHT; }

			void paintTexts(Drawer& drawer)
			{
				for (int k = 0; k < NUM_TEXTS; ++k)
				{
					const Color gold(1.0f, 0.85f, 0.2f);
					Color color = (k == TEXT_TITLE || k == TEXT_FOUND || k == TEXT_THEY_FOUND || k == TEXT_SHOWS_UP) ? gold : (k == TEXT_MOVED || k == TEXT_TOO_FAR || k == TEXT_MISSED) ? Color(1.0f, 0.5f, 0.75f) : Color::WHITE;
					if (k >= TEXT_FREEZING && k <= TEXT_BURNING)
					{
						const uint32 heat = HEAT_COLORS[k - TEXT_FREEZING];
						color = Color((float)(heat >> 16) / 255.0f, (float)((heat >> 8) & 0xff) / 255.0f, (float)(heat & 0xff) / 255.0f);
					}
					drawer.printText(global::mSonicFontC, Recti(getTextX(k) + 2, getTextY(k) + 3, 0, 18), gTexts[k], 1, color);
				}
				for (int k = 0; k < 10; ++k)
					drawer.printText(global::mSonicFontC, Recti(k * DIGIT_WIDTH + DIGIT_WIDTH / 2, DIGITS_Y + 3, 0, 18), std::to_string(k), 5, Color::WHITE);
			}

			float getStarDistance(float x, float y, float size)
			{
				// To the edge of a star with five points: below 0 inside of it
				const float angle = std::atan2(x, -y);
				const float part = std::fabs(std::fmod(angle + 6.2832f + 0.6283f, 1.2566f) - 0.6283f);
				const float radius = std::sqrt(x * x + y * y);
				const float px = radius * std::cos(part);
				const float py = radius * std::sin(part);
				// From the tip to the corner between two of them
				const Vec2f tip(size, 0.0f);
				const Vec2f corner(size * 0.42f * std::cos(0.6283f), size * 0.42f * std::sin(0.6283f));
				const Vec2f along(corner.x - tip.x, corner.y - tip.y);
				return ((px - tip.x) * along.y - (py - tip.y) * along.x) / std::sqrt(along.x * along.x + along.y * along.y);
			}

			void makeImage(Drawer& drawer)
			{
				// Painted on black and on white: the difference tells how see-through each pixel is (as in the Ring Rush)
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
				gPixels.assign((size_t)(gpu::IMAGE_WIDTH * gpu::IMAGE_HEIGHT), 0);
				for (int y = 0; y < PAINTED_HEIGHT; ++y)
				{
					for (int x = 0; x < PAINTED_WIDTH; ++x)
					{
						const uint32 onBlack = painted[0].getData()[x + y * PAINTED_WIDTH];
						const uint32 onWhite = painted[1].getData()[x + y * PAINTED_WIDTH];
						const int through = (int)((onWhite >> 8) & 0xff) - (int)((onBlack >> 8) & 0xff);
						gPixels[(size_t)(x + y * gpu::IMAGE_WIDTH)] = (onBlack & 0xffffff) | ((uint32)(255 - clamp(through, 0, 255)) << 24);
					}
				}
				// Everything else has its color multiplied with how much of it can be seen
				const auto setPixel = [](int x, int y, uint32 color, float alpha)
				{
					const uint32 a = (uint32)(saturate(alpha) * 255.0f);
					const uint32 r = (color >> 16) * a / 255;
					const uint32 g = ((color >> 8) & 0xff) * a / 255;
					const uint32 b = (color & 0xff) * a / 255;
					gPixels[(size_t)(x + y * gpu::IMAGE_WIDTH)] = r | (g << 8) | (b << 16) | (a << 24);
				};
				for (int y = 0; y < TWINKLE_SIZE; ++y)
				{
					for (int x = 0; x < TWINKLE_SIZE; ++x)
					{
						const float dx = std::abs((float)(x - TWINKLE_SIZE / 2)) / (float)(TWINKLE_SIZE / 2);
						const float dy = std::abs((float)(y - TWINKLE_SIZE / 2)) / (float)(TWINKLE_SIZE / 2);
						setPixel(TWINKLE_X + x, y, 0xffffd8, (1.0f - std::sqrt(dx) - std::sqrt(dy)) * 3.0f + ((dx + dy < 0.3f) ? 1.0f : 0.0f));
					}
				}
				for (int k = 0; k < 2; ++k)
				{
					for (int y = 0; y < STAR_SIZE; ++y)
					{
						for (int x = 0; x < STAR_SIZE; ++x)
						{
							const float distance = getStarDistance((float)x - (float)(STAR_SIZE / 2), (float)y - (float)(STAR_SIZE / 2) - 1.0f, 8.8f);
							const float inside = saturate(0.5f - distance);
							const uint32 middle = (k == 0) ? ((y < STAR_SIZE / 2) ? 0xfff070 : 0xffc020) : 0x38305c;
							const uint32 border = (k == 0) ? 0x703008 : 0x181430;
							setPixel(STAR_X + k * (STAR_SIZE + 2) + x, y, (inside > 0.5f) ? middle : border, saturate(2.2f - distance));
						}
					}
				}
				for (int k = 0; k < 6; ++k)
				{
					for (int y = 0; y < DOT_SIZE; ++y)
					{
						for (int x = 0; x < DOT_SIZE; ++x)
						{
							const float dx = (float)(x - DOT_SIZE / 2);
							const float dy = (float)(y - DOT_SIZE / 2);
							const float radius = std::sqrt(dx * dx + dy * dy);
							const bool shines = (k < 5 && x >= 3 && x <= 4 && y >= 3 && y <= 4);
							const uint32 color = (radius > 4.0f) ? 0x140c24 : shines ? 0xffffff : (k < 5) ? HEAT_COLORS[k] : 0x3c3860;
							setPixel(DOT_X + k * (DOT_SIZE + 1) + x, DOT_Y + y, color, 5.7f - radius);
						}
					}
				}
				if (gBlurred.empty())
					gpu::setImage((const uint32_t*)gPixels.data(), gpu::IMAGE_WIDTH, gpu::IMAGE_HEIGHT);
				else
					putCardIntoImage();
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

			void showStar(bool golden, float x, float y, float scale)
			{
				addPart(STAR_X + (golden ? 0 : (STAR_SIZE + 2)), 0, STAR_SIZE, STAR_SIZE, x, y, scale, 1.0f);
			}

			void showDots(Heat heat, float centerX, float y, float scale)
			{
				for (int k = 0; k < 5; ++k)
					addPart(DOT_X + ((k <= (int)heat) ? (int)heat : 5) * (DOT_SIZE + 1), DOT_Y, DOT_SIZE, DOT_SIZE, centerX + (float)(k - 2) * 12.0f * scale, y, scale, 0.95f);
			}

			void showOverlay(int width, int top)
			{
				const float centerX = (float)width * 0.5f;
				const int cameraX = emu().readMemory16(0xffffee80);
				const int cameraY = (int16)emu().readMemory16(0xffffee84);
				const int mask = getHeightMask();
				for (const Twinkle& twinkle : gTwinkles)
				{
					if (twinkle.mAge < TWINKLE_FRAMES)
					{
						const float size = std::sin((float)(twinkle.mAge + 1) / (float)(TWINKLE_FRAMES + 1) * 3.1416f);
						addPart(TWINKLE_X, 0, TWINKLE_SIZE, TWINKLE_SIZE, (float)(twinkle.mX - cameraX), (float)(top + getDistanceY(twinkle.mY, cameraY, mask)), 0.4f + 0.8f * size, size);
					}
				}

				if (gFound)
				{
					const float grow = 1.0f - saturate((float)gFoundFrames / 8.0f);
					if (gFoundFrames < rushgate::PULL_FRAMES + 20 || (gFoundFrames > rushgate::WHEEL_STOPS && gFoundFrames < rushgate::SHOW_FRAMES))
						showText(gByOther ? TEXT_THEY_FOUND : TEXT_FOUND, centerX, (float)(top + 26), 1.5f + grow, 1.0f);
					if (!gTogether && gFoundFrames > 30)
					{
						const int stars = getStars(gTime);
						for (int k = 0; k < 3; ++k)
						{
							const float in = 1.0f - saturate((float)(gFoundFrames - 40 - k * 14) / 10.0f);
							showStar(k < stars && in < 1.0f, centerX + (float)(k - 1) * 34.0f, (float)(top + 200), 1.4f + ((k < stars && in < 1.0f) ? in * 1.5f : 0.0f));
						}
					}
					return;
				}

				if (gActFrames < 200)
				{
					// Swinging in from both sides
					const float in = 1.0f - saturate((float)gActFrames / 16.0f);
					const float out = saturate((float)(gActFrames - 185) / 15.0f);
					showText(TEXT_TITLE, centerX - in * in * 300.0f, (float)(top + 76), 2.0f, 1.0f - out);
					showText(TEXT_ACT, centerX + in * in * 300.0f, (float)(top + 106), 1.0f, 1.0f - out);
					if (gActFrames > 30)
						showText(gTogether ? TEXT_TOGETHER : TEXT_LOOK, centerX, (float)(top + 130), 1.0f, 1.0f - out);
				}
				else if (gMessageFrames > 0 && gMessage >= 0)
				{
					showText(gMessage, centerX, (float)(top + 70), 1.0f, saturate((float)gMessageFrames / 10.0f));
				}

				// How hot it is
				const float y = (float)(top + 214);
				const float pulse = (gHeatAge < 14) ? std::sin((float)gHeatAge / 14.0f * 3.1416f) * 0.4f : 0.0f;
				const float beat = (gHeat == Heat::BURNING) ? 0.08f * std::sin((float)gActFrames * 0.5f) : 0.0f;
				showDots(gHeat, centerX, y, 1.0f);
				showText(TEXT_FREEZING + (int)gHeat, centerX, y - 17.0f, 1.0f + pulse + beat, 0.95f);
				if (gTogether)
				{
					// The other one's, a bit smaller, and the photo for a while
					if (gOtherDistance >= 0.0f)
						showDots(getHeat(gOtherDistance), (float)width - 34.0f, y, 0.8f);
					const int since = (gTime - gMovedAt) % CLUE_FRAMES;
					const bool always = (gClue >= NUM_CLUES - 1);
					if (gTime > 0 && gActFrames > 30 && !gBlurred.empty())
					{
						const float in = always ? 1.0f : std::min(saturate((float)since / 12.0f), saturate((float)(600 - since) / 12.0f));
						if (in > 0.0f)
							addPart(CARD_X, CARD_Y, CARD_WIDTH, CARD_HEIGHT, 4.0f - (1.0f - in) * 130.0f + (float)CARD_WIDTH * 0.5f, (float)(top + 178), 1.0f, 0.95f);
					}
				}
			}

			void drawGoal()
			{
				if (rushgate::isRunning())
				{
					const int cameraX = emu().readMemory16(0xffffee80);
					const int cameraY = (int16)emu().readMemory16(0xffffee84);
					rushgate::drawShow(gGateAt - Vec2i(cameraX, cameraY));
					return;
				}
				if (gShownFrames == 0 || gFound || (gShownFrames < 24 && ((gShownFrames / 2) & 1) != 0))
					return;
				const int x = (int)gSpot.mX - emu().readMemory16(0xffffee80);
				const int y = getDistanceY((int)gSpot.mY - rushgate::CENTER_UP, (int16)emu().readMemory16(0xffffee84), getHeightMask());
				if (x > -100 && x < VideoOut::instance().getScreenWidth() + 100 && y > -100 && y < 340)
					rushgate::drawWaiting(Vec2i(x, y), gShownFrames);
			}


			// ----- Alone: three acts, and the results -----

			void beginRound()
			{
				beginAct(gPlan.mActs[gRound], gPlan.mSeed + (uint32)gRound * 7919, false);
				gWho = (gCharacters == 3) ? KNUCKLES : (gCharacters <= 2) ? ANYONE_ELSE : BOTH;		// Mods' characters can be like either of them
				placeGoal();
				prepareTexts();
				gFading = false;
				gResults = false;
				gear::lendScreen(&gPage);
			}

			void startAct()
			{
				gStarting = true;
				const Act& act = getAct(gPlan.mActs[gRound]);
				Game::instance().startIntoLevel(Game::Mode::ACT_SELECT, 0, (uint16)((act.mZone << 8) | act.mAct), gCharacters);
				GameApp::instance().getGameView().setFadedIn();
			}

			void stop()
			{
				if (!gRunning)
					return;
				gRunning = false;
				gResults = false;
				gFading = false;
				endAct();
				gear::lendScreen(nullptr);
				RMX_LOG_INFO("Secret Goal: over");
			}

			void openResults()
			{
				gResults = true;
				gResultTime = 0.0f;
				gCountedStars = 0;
				int found = 0, stars = 0;
				uint32 frames = 0;
				for (int k = 0; k < NUM_ROUNDS; ++k)
				{
					found += (gTimes[k] > 0) ? 1 : 0;
					stars += gStars[k];
					frames += (uint32)gTimes[k];
				}
				const uint32 best = getRecord().mBest;
				gNewRecord = (found == NUM_ROUNDS && (best == 0 || frames < best));
				gPaid = goalhunt::onHunt(found, stars, frames, gRings);
				gXp = (gPaid > 0) ? (uint32)(stars * 5) : 0;
				if (gXp > 0)
					challenges::addXp(gXp);
				gear::lendScreen(nullptr);
				rushgate::clear();
				emu().writeMemory8(0xffffff91, MUSIC_RESULTS);
				emu().writeMemory8(0xffffb02c, 30);			// Not drowning meanwhile
				emu().writeMemory8(0xfffff7aa, 0);
				emu().writeMemory8(0xfffff7ca, 0);			// player1.control_override
				callGameScript("chooseFittingMusic");
				Application::instance().getSimulation().setSpeed(0.0f);
				RMX_LOG_INFO("Secret Goal: " << found << " found, " << stars << " stars, " << frames << " frames, " << gPaid << " rings");
			}

			void drawResults(Drawer& drawer, int width, int height)
			{
				const int centerX = width / 2;
				const Color gold(1.0f, 0.85f, 0.25f);
				const Color soft(0.75f, 0.85f, 1.0f);
				for (int y = 0; y < height; y += 8)
				{
					const float part = (float)y / (float)height;
					drawer.drawRect(Recti(0, y, width, 8), Color(0.03f + 0.05f * part, 0.06f + 0.14f * part, 0.18f + 0.14f * part));
				}
				// The dots of a way on a map, going on and on
				for (int k = 0; k < 40; ++k)
				{
					const float at = (float)k * 13.0f - std::fmod(gResultTime * 16.0f, 13.0f);
					const int y = height / 2 + roundToInt(std::sin(at * 0.021f + 0.6f) * 84.0f);
					drawer.drawRect(Recti(roundToInt(at), y, 5, 3), Color(1.0f, 0.9f, 0.5f, 0.18f));
				}
				drawer.drawRect(Recti(centerX - 142, 14, 284, height - 28), Color(0.02f, 0.05f, 0.14f, 0.82f));
				drawer.drawRect(Recti(centerX - 142, 14, 284, 2), gold);
				drawer.drawRect(Recti(centerX - 142, height - 16, 284, 2), gold);

				int stars = 0, found = 0, frames = 0;
				for (int k = 0; k < NUM_ROUNDS; ++k)
				{
					stars += gStars[k];
					found += (gTimes[k] > 0) ? 1 : 0;
					frames += gTimes[k];
				}
				drawer.printText(global::mSonicFontC, Recti(centerX, 24, 0, 18), (found == NUM_ROUNDS) ? "ALL FOUND" : (found > 0) ? "HUNT OVER" : "NOT A TRACE", 5, gold);
				const int counted = std::min((int)((gResultTime - 0.6f) * 7.0f), stars);
				if (counted > gCountedStars)
				{
					gCountedStars = counted;
					playSound(0x33);
				}
				int before = 0;
				for (int k = 0; k < NUM_ROUNDS; ++k)
				{
					const Act& act = getAct(gPlan.mActs[k]);
					const int y = 54 + k * 19;
					const bool isFoundHere = (gTimes[k] > 0);
					drawer.printText(global::mOxyfontSmall, Recti(centerX - 124, y, 0, 10), String(0, "%s %d", challenges::getZoneName(act.mZone), act.mAct + 1), 1, isFoundHere ? Color::WHITE : Color(0.6f, 0.6f, 0.75f));
					drawer.printText(global::mOxyfontSmall, Recti(centerX + 44, y, 0, 10), isFoundHere ? getTimeText(gTimes[k]) : std::string("-"), 3, soft);
					for (int s = 0; s < 3; ++s)
						showStar(s < gStars[k] && before + s < counted, (float)(centerX + 72 + s * 22), (float)(y + 5), 0.9f);
					before += gStars[k];
				}
				if (gResultTime > 0.6f + (float)stars / 7.0f)
				{
					if (found == NUM_ROUNDS)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 116, 0, 12), String(0, "%s in all", getTimeText(frames).c_str()), 5, Color::WHITE);
					const uint32 best = getRecord().mBest;
					if (gNewRecord && ((int)(gResultTime * 3.0f) % 4) != 3)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 134, 0, 12), "NEW RECORD!", 5, Color(1.0f, 0.55f, 0.4f));
					else if (!gNewRecord && best > 0)
						drawer.printText(global::mOxyfontSmall, Recti(centerX, 135, 0, 12), "Your record: " + getTimeText((int)best), 5, soft);
					if (gPaid > 0)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 153, 0, 12), String(0, "+%u rings, +%u XP", (unsigned)gPaid, (unsigned)gXp), 5, gold);
					else if (found > 0)
						drawer.printText(global::mOxyfontSmall, Recti(centerX, 153, 0, 12), "The first three hunts of a day bring rings", 5, soft);
					const char* line = (found == 0) ? "Robotnik: \"Hohoho! I hid it in my OTHER pants!\"" : (stars >= 8) ? "Robotnik: \"Did you peek? You peeked!\"" : gNewRecord ? "Robotnik: \"I'll hide it better next time!\"" : "Robotnik: \"You looked behind EVERYTHING, didn't you?\"";
					drawer.printText(global::mOxyfontTiny, Recti(centerX, 176, 0, 10), line, 5, Color(1.0f, 0.75f, 0.5f));
				}
				drawer.printText(global::mOxyfontSmall, Recti(centerX - 70, height - 34, 0, 10), "A: Another hunt", 5, Color::WHITE);
				drawer.printText(global::mOxyfontSmall, Recti(centerX + 70, height - 34, 0, 10), "B: Back to the menu", 5, Color::WHITE);
			}

			void newHunt()
			{
				gPlan = makePlan((uint32)svcGetSystemTick());
				gRound = 0;
				gRings = 0;
				for (int k = 0; k < NUM_ROUNDS; ++k)
					gTimes[k] = gStars[k] = 0;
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
						gResultTime = 2.2f;		// First all the stars
						return;
					}
					newHunt();
					startAct();
				}
				else if (controller.B.justPressed())
				{
					stop();
					Game::instance().returnToMainMenu();
				}
			}

			void leaveAct()
			{
				gFading = true;
				GameApp::instance().getGameView().startFadingOut(0.5f);
			}
		}


		void prepare(uint8 characters)
		{
			gCharacters = characters;
			newHunt();
			gStarting = true;
		}

		uint16 getStartZoneAct()
		{
			const Act& act = getAct(gPlan.mActs[0]);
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

		void onReturnToMenu()  { stop(); }

		bool isRunning()  { return gRunning; }

		void onControls(bool allowed)
		{
			if (!gRunning || gResults || !gActive)
				return;
			if (!allowed)
			{
				stop();
				return;
			}
			if (gPage.takeRestart() && !gFound && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && emu().readMemory8(0xffffb005) < 0x06)
			{
				emu().writeMemory8(0xfffffe2a, 0);			// checkpoint.number: all the way back
				emu().writeMemory8(0xfffffe02, 1);			// level.restart
				gStarPost = 0x7f;							// They don't help a second time
				return;
			}
			if (!isNewFrame())
				return;
			const bool wasFound = gFound;
			updateAct();
			if (!gFound)
			{
				if (emu().readMemory8(0xffffb005) < 0x06)
					++gTime;
			}
			else if (!wasFound)
			{
				gTimes[gRound] = std::max(gTime, 1);
				gStars[gRound] = getStars(gTime);
				gRings += getRings(gStars[gRound]);
				const int prize = ringrush::getPrize(gPrizeSlot, 0);
				gRings += (prize == ringrush::PRIZE_TIME) ? getRings(gStars[gRound]) : (uint32)prize;
				RMX_LOG_INFO("Secret Goal: found after " << gTime << " frames");
			}
			else if (!gFading && rushgate::getFrames() >= rushgate::SHOW_FRAMES)
			{
				leaveAct();
			}
			// The game's own clock shows all of it
			int total = gTime;
			for (int k = 0; k < gRound; ++k)
				total += gTimes[k];
			total = std::min(total, 9 * 3600 + 59 * 60 + 59);
			emu().writeMemory32(0xfffffe22, ((uint32)(total / 3600) << 16) | ((uint32)(total / 60 % 60) << 8) | (uint32)(total % 60));
			emu().writeMemory8(0xfffffe1b, emu().readMemory8(0xfffffe1b) | 0x07);		// extra_lives_granted: no jingle in between
		}

		void onPostFrame()
		{
			if (!gActive || gResults || (emu().readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)
				return;
			drawGoal();
		}

		bool onActCompleted()
		{
			if (!gRunning)
				return false;
			// That shouldn't be possible. It counts as not found then
			if (!gFound && !gFading)
			{
				gFound = true;
				leaveAct();
			}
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
				if (gRound < NUM_ROUNDS - 1)
				{
					++gRound;
					startAct();
				}
				else
					openResults();
				return;
			}
			if (playing && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && gActFrames > 0)
				showOverlay(width, (height - VideoOut::instance().getScreenHeight()) / 2);
		}


		// ----- Together -----

		uint16 chooseTogether(uint32 random)
		{
			endAct();
			gAct = (int)(random % (uint32)getNumActs());
			gSeed = random * 7919 + 1;
			const Act& act = getAct(gAct);
			return (uint16)((act.mZone << 8) | act.mAct);
		}

		void startTogether()
		{
			beginAct(gAct, gSeed, true);
			prepareTexts();
		}

		void updateTogether(int frames)
		{
			if (!gActive || !gTogether || !isNewFrame())
				return;
			gTime = std::max(frames, 0);
			updateAct();
		}

		void setOther(const Vec2i& position)
		{
			if (!gActive)
				return;
			const float dx = (float)((int)gSpot.mX - position.x);
			const float dy = (float)getDistanceY((int)gSpot.mY - rushgate::CENTER_UP, position.y, getHeightMask());
			gOtherDistance = std::sqrt(dx * dx + dy * dy);
		}

		bool isFound()		{ return gActive && gFound; }
		bool isShowOver()	{ return gFound && gFoundFrames > rushgate::SHOW_FRAMES; }

		void onOtherFound()
		{
			if (gActive && gTogether)
				onFound(true);
		}

		void renderTogether(Drawer& drawer, int width, int height)
		{
			if (!gActive || !gTogether)
				return;
			gpu::clearImageParts();
			if (!gImageMade)
			{
				gImageMade = true;
				makeImage(drawer);
			}
			if (emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && gActFrames > 0)
				showOverlay(width, (height - VideoOut::instance().getScreenHeight()) / 2);
		}

		void endTogether()
		{
			if (gTogether)
				endAct();
			gTogether = false;
		}
	}
}

#endif
