/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: What there is to see while the Act Machine builds an act.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeLoading.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>
#include <atomic>


namespace n3ds
{
	namespace madeloading
	{
		namespace
		{
			using romsprites::ArtLoad;
			using romsprites::LevelPiece;

			const int GROUND_Y = 176;
			const int SONIC_X = 128;
			const int LOOP_WIDTH = 512;				// Of the background
			const int TILE = 32;					// The floor comes in slices that wide
			const int FLOOR_WIDTH = 128;
			const int FLOOR_ABOVE = 24;				// How much of the floor's picture is above the ground, like grass
			const int FLOOR_HEIGHT = 240 - GROUND_Y + FLOOR_ABOVE;
			const float SPEED = 190.0f;				// Pixels per second
			const float QUICK = 0.35f;				// If it's done that fast, there's no need for any of this
			const float SHORTEST = 1.6f;			// And if not, then at least that long. Else it's only a flash

			// Places that look the same again after the width above. For each of the machine's themes
			struct Place
			{
				uint8 mZone, mAct;
				int16 mBackgroundY;
				int16 mFloorX;
				int16 mFloorY;						// Of the ground
				int mAbove;							// How much to take from above that
			};
			const Place PLACES[] =
			{
				{ 7, 0, 0x0100, 0x0380, 0x067c, 0 },	// Mushroom Hill
				{ 8, 0, 0x0090, 0x3300, 0x03c0, 0 },	// Sandopolis
				{ 5, 0, 0x0100, 0x3f80, 0x0380, 0 },	// Ice Cap
				{ 3, 0, 0x0110, 0x1100, 0x093f, 0 },	// Carnival Night
				{ 2, 0, 0x0000, 0x1b80, 0x03d0, 0 },	// Marble Garden
				{ 9, 1, 0x0000, 0x0ce4, 0x0740, 0 },	// Lava Reef
				{ 11, 0, 0x0010, 0x36c0, 0x0340, 0 },	// Death Egg
				{ 3, 0, 0x0110, 0x1100, 0x093f, 0 },	// Robotnikland
				{ 5, 1, 0x0018, 0x4480, 0x06c0, 0 },	// Frostpine
				{ 7, 0, 0x0100, 0x0380, 0x067c, 0 }		// Chimewood
			};
			const int NUM_PLACES = sizeof(PLACES) / sizeof(Place);

			const int NUM_FRAMES = 4;
			const uint16 FRAMES[NUM_FRAMES] = { 0x21, 0x22, 0x23, 0x24 };		// Running

			const char* const STEPS[] =
			{
				"Piling up some hills...", "Digging holes. Mind the gap!", "Hiding a secret or two...", "Polishing the rings...", "Waking up the badniks...",
				"Bending a loop into shape...", "Testing the springs. Boing!", "Asking Robotnik for spikes...", "Building a wall. And a way through it...", "Throwing away a boring part...",
				"Putting monitors where nobody looks...", "Painting the background...", "Measuring Sonic's jumps...", "Making sure that it's never the same..."
			};
			const int NUM_STEPS = sizeof(STEPS) / sizeof(STEPS[0]);

			struct Work
			{
				int mTheme = 0;
				uint32 mSeed = 0;
				madeact::Wishes mWishes;
				const uint8* mRom = nullptr;
				size_t mRomSize = 0;
				madeact::Act mResult;
				float mSeconds = 0.0f;
				std::atomic<bool> mDone { false };
			};

			void threadFunc(void* argument)
			{
				Work& work = *(Work*)argument;
				const u64 start = osGetTime();
				work.mResult = madeact::build(work.mTheme, work.mSeed, work.mRom, work.mRomSize, work.mWishes);
				work.mSeconds = (float)(osGetTime() - start) * 0.001f;
				work.mDone.store(true, std::memory_order_release);
			}

			struct Pictures
			{
				DrawerTexture mBackground;
				DrawerTexture mFloor;
				DrawerTexture mSonic[NUM_FRAMES];
				Vec2i mOrigins[NUM_FRAMES];
				bool mHasLevel = false;
				bool mHasSonic = true;

				explicit Pictures(int theme)
				{
					const Place& place = PLACES[std::max(theme, 0) % NUM_PLACES];
					const LevelPiece background[] = { { true, 0, place.mBackgroundY, Recti(0, 0, LOOP_WIDTH, 240), 50, 0 } };
					const LevelPiece floor[] = { { false, place.mFloorX, (int16)(place.mFloorY - place.mAbove), Recti(0, FLOOR_ABOVE - place.mAbove, FLOOR_WIDTH, FLOOR_HEIGHT - FLOOR_ABOVE + place.mAbove), 0, 0 } };
					mHasLevel = romsprites::drawLevelPieces(place.mZone, place.mAct, background, 1, LOOP_WIDTH, 240, mBackground.accessBitmap()) &&
								romsprites::drawLevelPieces(place.mZone, place.mAct, floor, 1, FLOOR_WIDTH, FLOOR_HEIGHT, mFloor.accessBitmap(), 0);
					mBackground.bitmapUpdated();
					mFloor.bitmapUpdated();
					for (int k = 0; k < NUM_FRAMES; ++k)
					{
						const romsprites::RomSprite sprite = { { { ArtLoad::Type::CHARACTER_FRAME, 0x148182, FRAMES[k], 0x100000 } }, 0x0a8a3c, { { 0x146620, 0x0000, (uint8)FRAMES[k], 0, 0, 0x100 } } };
						mHasSonic = mHasSonic && romsprites::draw(sprite, false, mSonic[k].accessBitmap(), &mOrigins[k]);
						mSonic[k].bitmapUpdated();
					}
				}
			};

			float getHash(int number)
			{
				uint32 value = (uint32)number * 2654435761u;
				value ^= value >> 15;
				return (float)((value * 2246822519u) >> 22) / 1023.0f;
			}

			void draw(Drawer& drawer, Pictures& pictures, float time, float fade, uint32 seed, bool isTogether)
			{
				const int way = (int)(time * SPEED);
				if (pictures.mHasLevel)
				{
					const int shift = (way / 4) % LOOP_WIDTH;
					drawer.drawRect(Recti(-shift, 0, LOOP_WIDTH, 240), pictures.mBackground, Color::WHITE);
					if (shift > LOOP_WIDTH - 400)
						drawer.drawRect(Recti(LOOP_WIDTH - shift, 0, LOOP_WIDTH, 240), pictures.mBackground, Color::WHITE);
					// The ground gets built right in front of him: each slice falls from above, and locks into its place
					for (int k = way / TILE; k * TILE - way < 400; ++k)
					{
						const float x = (float)(k * TILE - way);
						const float left = (x - (float)SONIC_X - 40.0f - getHash(k) * 60.0f) / SPEED;		// Seconds until he's there
						const float fall = clamp(left / 0.45f, 0.0f, 1.0f);
						const float bounce = (left < 0.0f && left > -0.16f) ? std::sin(left / -0.16f * PI_FLOAT) * 4.0f : 0.0f;
						const int y = GROUND_Y - FLOOR_ABOVE - roundToInt(fall * fall * 260.0f + bounce);
						if (y > -FLOOR_HEIGHT)
							drawer.drawRect(Recti((int)x, y, TILE, FLOOR_HEIGHT), pictures.mFloor, Recti((k * TILE) % FLOOR_WIDTH, 0, TILE, FLOOR_HEIGHT), Color::WHITE);
					}
				}
				else
					drawer.drawRect(Recti(0, 0, 400, 240), Color(0.05f, 0.07f, 0.22f));
				if (pictures.mHasSonic)
				{
					const int frame = (int)(time * 24.0f) % NUM_FRAMES;
					const Vec2i size = pictures.mSonic[frame].getSize();
					drawer.drawRect(Recti(SONIC_X - pictures.mOrigins[frame].x, GROUND_Y - 19 - pictures.mOrigins[frame].y, size.x, size.y), pictures.mSonic[frame], Color::WHITE);
				}

				const Color gold(1.0f, 0.8f, 0.2f);
				drawer.drawRect(Recti(0, 0, 400, 24), Color(0.02f, 0.03f, 0.10f));
				drawer.drawRect(Recti(0, 24, 400, 2), gold);
				drawer.printText(global::mSonicFontB, Recti(200, 7, 0, 10), "THE ACT MACHINE IS AT WORK", 5, Color::WHITE);
				drawer.drawRect(Recti(40, 204, 320, 28), gold);
				drawer.drawRect(Recti(42, 206, 316, 24), Color(0.05f, 0.07f, 0.24f));
				const int step = (int)(time / 1.5f);
				const int text = (int)((seed % 97 + (uint32)step * 5) % (uint32)NUM_STEPS);		// 5 and 14 have nothing in common, so all of them come up
				drawer.printText(global::mOxyfontRegular, Recti(200, 209, 0, 10), (isTogether && step == 1) ? "The same one for both of you, promised!" : STEPS[text], 5, Color::WHITE);
				// How long it takes is anybody's guess. So the bar never says that it's done
				const int width = roundToInt(300.0f * (1.0f - std::exp(-time / 4.5f)));
				drawer.drawRect(Recti(50, 223, 300, 3), Color(0.0f, 0.0f, 0.0f));
				drawer.drawRect(Recti(50, 223, width, 3), gold);
				if (fade > 0.0f)
					drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, fade));
			}
		}

		madeact::Act build(int theme, uint32 seed, const madeact::Wishes& wishes, bool isTogether)
		{
			EmulatorInterface& emulator = EmulatorInterface::instance();
			Work work;
			work.mTheme = theme;
			work.mSeed = seed;
			work.mWishes = wishes;
			work.mRom = emulator.getRom();
			work.mRomSize = emulator.getRomSize();

			// Core 2 has nothing else to do right now. It only exists on a New 3DS
			s32 priority = 0x30;
			svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
			Thread thread = threadCreate(threadFunc, &work, 0x40000, priority + 1, 2, false);
			if (nullptr == thread)
				thread = threadCreate(threadFunc, &work, 0x40000, priority + 1, -2, false);
			if (nullptr == thread)
				return madeact::build(theme, seed, work.mRom, work.mRomSize, wishes);

			const u64 start = osGetTime();
			const auto getSeconds = [&]()  { return (float)(osGetTime() - start) * 0.001f; };
			while (!work.mDone.load(std::memory_order_acquire) && getSeconds() < QUICK)
				svcSleepThread(4000000ll);
			if (!work.mDone.load(std::memory_order_acquire))
			{
				Pictures pictures(theme);
				Drawer& drawer = EngineMain::instance().getDrawer();
				const float begin = getSeconds();
				float doneAt = -1.0f;
				while (true)
				{
					const float time = getSeconds() - begin;
					if (doneAt < 0.0f && work.mDone.load(std::memory_order_acquire) && time >= SHORTEST - 0.25f)
						doneAt = time;
					const float fade = (doneAt >= 0.0f) ? clamp((time - doneAt) / 0.25f, 0.0f, 1.0f) : clamp(1.0f - time / 0.25f, 0.0f, 1.0f);
					drawer.setupRenderWindow(&EngineMain::instance().getSDLWindow());
					draw(drawer, pictures, time, fade, seed, isTogether);
					drawer.performRendering();
					drawer.presentScreen();
					if (doneAt >= 0.0f && fade >= 1.0f)
						break;
				}
				RMX_LOG_INFO("Act Machine: built in " << (int)(work.mSeconds * 1000.0f) << " ms");
			}
			threadJoin(thread, U64_MAX);
			threadFree(thread);
			return std::move(work.mResult);
		}
	}
}

#endif
