/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the goal of a Ring Rush's acts (see header). The ring is the one that leads to the special stages, straight from the ROM
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSRushGate.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/platform/3ds/N3DSRingRush.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace rushgate
	{
		namespace
		{
			using ringrush::NUM_PRIZES;

			enum Picture { RING = 0, SHINY_RING = 12, FLASH = 24, POINTER = 28, FIRST_PRIZE, NUM_PICTURES = FIRST_PRIZE + NUM_PRIZES };
			enum Look : uint8 { ROLLING = 0x02, ARMS_UP = 0x10 };		// Of the character
			const uint8 SFX_TICK = 0x5b;
			const uint8 SFX_PRIZE = 0xb3;
			const uint8 SFX_JACKPOT = 0xaf;
			const uint8 SFX_JUMP = 0x62;
			// The characters are over 0x9c00
			const uint16 QUEUE_RING = 0x9b18;
			const uint16 QUEUE_WHEEL = 0x9e18;
			const int RING_FRAMES = 12;				// 0 to 7: it grows. From then on it turns, see TURNING
			const uint8 TURNING[4] = { 10, 9, 8, 11 };
			const int PRIZE_SIZE = 29;
			const float WHEEL_RADIUS = 63.0f;
			const int WHEEL_STARTS = 28;
			const int RING_CLOSES = 208;

			uint64 gKeys[NUM_PICTURES] = {};
			bool gIsLast = false;
			bool gRunning = false;
			int gFrames = 0;
			int gSlot = 0;
			int gLastTick = 0;
			Vec2i gCenter;
			Vec2f gFrom;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 toPixel(int red, int green, int blue)  { return 0xff000000 | ((uint32)clamp(blue, 0, 255) << 16) | ((uint32)clamp(green, 0, 255) << 8) | (uint32)clamp(red, 0, 255); }
			float smoothen(float share)  { share = saturate(share); return share * share * (3.0f - 2.0f * share); }
			float getShare(int from, int to)  { return saturate((float)(gFrames - from) / (float)(to - from)); }

			// ----- Pictures -----

			// Half as large again, but with edges as smooth as before: three times as large by the rules of "Scale3x", and every second pixel of that
			void enlarge(const Bitmap& source, Bitmap& target)
			{
				const int width = source.getWidth(), height = source.getHeight();
				const auto get = [&](int x, int y)  { return (x < 0 || y < 0 || x >= width || y >= height) ? 0u : source.getPixel(x, y); };
				target.create(width * 3 / 2, height * 3 / 2, 0);
				for (int ty = 0; ty < target.getHeight(); ++ty)
				{
					for (int tx = 0; tx < target.getWidth(); ++tx)
					{
						const int x = tx * 2 / 3, y = ty * 2 / 3;
						const int part = (tx * 2 % 3) + (ty * 2 % 3) * 3;
						const uint32 a = get(x - 1, y - 1), b = get(x, y - 1), c = get(x + 1, y - 1), d = get(x - 1, y), e = get(x, y), f = get(x + 1, y);
						const uint32 g = get(x - 1, y + 1), h = get(x, y + 1), i = get(x + 1, y + 1);
						uint32 color = e;
						if (b != h && d != f)
						{
							switch (part)
							{
								case 0:	color = (d == b) ? d : e;  break;
								case 1:	color = ((d == b && e != c) || (b == f && e != a)) ? b : e;  break;
								case 2:	color = (b == f) ? f : e;  break;
								case 3:	color = ((d == b && e != g) || (d == h && e != a)) ? d : e;  break;
								case 5:	color = ((b == f && e != i) || (h == f && e != c)) ? f : e;  break;
								case 6:	color = (d == h) ? d : e;  break;
								case 7:	color = ((d == h && e != i) || (h == f && e != g)) ? h : e;  break;
								case 8:	color = (h == f) ? f : e;  break;
							}
						}
						target.setPixel(tx, ty, color);
					}
				}
			}

			void setPicture(int picture, Bitmap& bitmap, const Vec2i& origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[picture]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap().swap(bitmap);
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			void loadPictures()
			{
				using namespace romsprites;
				static const uint8 FRAMES[RING_FRAMES] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
				const uint32 paletteLine1 = 0x550de;			// In all of the zones, its colors are the same
				drawFrames(RomSprite { { { ArtLoad::Type::OBJECT_FRAME, 0x061abe, 0, 0x0d8766 } }, paletteLine1, { { 0x0619e0, 0x2000, 0, 0, 0, 0x280 } } }, FRAMES, RING_FRAMES, [](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					Bitmap large;
					enlarge(bitmap, large);
					Bitmap shiny = large;			// The last one takes on any color
					for (int k = 0; k < shiny.getPixelCount(); ++k)
					{
						uint32& pixel = shiny.getData()[k];
						const uint32 level = ((pixel & 0xff) >= 0xe0) ? 0xff : ((pixel & 0xff) * 5 / 4);
						pixel = (pixel & 0xff000000) | (level << 16) | (level << 8) | level;
					}
					const Vec2i middle(origin.x * 3 / 2, origin.y * 3 / 2);
					setPicture(RING + index, large, middle);
					setPicture(SHINY_RING + index, shiny, middle);
				});
				drawFrames(RomSprite { { { ArtLoad::Type::OBJECT_FRAME, 0x061bfa, 0, 0x0dae66 } }, paletteLine1, { { 0x061b28, 0x2000, 0, 0, 0, 0x200 } } }, FRAMES, 4, [](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					Bitmap large;
					enlarge(bitmap, large);
					setPicture(FLASH + index, large, Vec2i(origin.x * 3 / 2, origin.y * 3 / 2));
				});
			}

			void paintRows(Bitmap& bitmap, const char* const* rows, int count, int scale)
			{
				const int width = (int)std::strlen(rows[0]);
				bitmap.create(width * scale, count * scale, 0);
				for (int y = 0; y < count * scale; ++y)
				{
					for (int x = 0; x < width * scale; ++x)
					{
						const char pixel = rows[y / scale][x / scale];
						if (pixel != '.')
							bitmap.setPixel(x, y, (pixel == '#') ? toPixel(110, 52, 0) : (pixel == 'o') ? toPixel(244, 180, 28) : (pixel == '+') ? toPixel(255, 236, 120) : (pixel == 'r') ? toPixel(240, 60, 70) : toPixel(70, 130, 255));
					}
				}
			}

			void paintPrize(Bitmap& bitmap, int prize)
			{
				// 3 x 5 pixels each, twice as large on the disc: the digits, and an "x" for the time once more
				static const uint16 DIGITS[11] = { 075557, 026227, 071747, 071717, 055711, 074717, 074757, 071122, 075757, 075717, 005250 };
				const int middle = PRIZE_SIZE / 2;
				const bool isTime = (prize == ringrush::PRIZE_TIME);
				const uint32 fill = isTime ? toPixel(40, 120, 220) : (prize >= 200) ? toPixel(214, 36, 60) : (prize >= 100) ? toPixel(160, 50, 190) : (prize >= 40) ? toPixel(28, 140, 76) : toPixel(60, 56, 110);
				bitmap.create(PRIZE_SIZE, PRIZE_SIZE, 0);
				for (int y = 0; y < PRIZE_SIZE; ++y)
				{
					for (int x = 0; x < PRIZE_SIZE; ++x)
					{
						const float dx = (float)(x - middle), dy = (float)(y - middle);
						const float distance = std::sqrt(dx * dx + dy * dy);
						if (distance <= 14.4f)
							bitmap.setPixel(x, y, (distance > 13.4f) ? toPixel(96, 44, 0) : (distance > 11.2f) ? ((dx + dy < 0.0f) ? toPixel(255, 236, 120) : toPixel(228, 156, 20)) : fill);
					}
				}
				int glyphs[3] = {};
				int count = 0;
				if (isTime)
				{
					glyphs[count++] = 10;
					glyphs[count++] = 2;
				}
				else
				{
					for (int divisor = (prize >= 100) ? 100 : 10; divisor > 0; divisor /= 10)
						glyphs[count++] = prize / divisor % 10;
				}
				const int across = (count == 3) ? 1 : 2;		// Three of them are only taller
				const int step = 3 * across + ((count == 3) ? 2 : 2);
				const int left = middle - (count * step - 2) / 2;
				for (int pass = 0; pass < 2; ++pass)			// With a shadow
				{
					for (int k = 0; k < count; ++k)
					{
						for (int y = 0; y < 10; ++y)
						{
							for (int x = 0; x < 3 * across + ((across == 1) ? 1 : 0); ++x)
							{
								const int column = (across == 1) ? std::min(x * 3 / 4, 2) : (x / 2);
								if ((DIGITS[glyphs[k]] >> (14 - (y / 2 * 3 + column))) & 1)
									bitmap.setPixel(left + k * step + x + (1 - pass), middle - 5 + y + (1 - pass), (pass == 0) ? toPixel(20, 8, 30) : toPixel(255, 255, 255));
							}
						}
					}
				}
			}

			void drawIt(int picture, const Vec2i& position, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], position, 0, 0x40, queue, color, angle, scale);
			}

			void drawSpark(float x, float y, int size, const Color& color, uint16 queue)
			{
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				spriteManager.addRectangle(Recti(roundToInt(x) - size, roundToInt(y), size * 2 + 1, 1), color, queue, SpriteManager::Space::SCREEN, false);
				spriteManager.addRectangle(Recti(roundToInt(x), roundToInt(y) - size, 1, size * 2 + 1), color, queue, SpriteManager::Space::SCREEN, false);
			}

			void drawRing(const Vec2i& center, int frame, int frames)
			{
				Color color = Color::WHITE;
				if (gIsLast)
				{
					// One emerald's color after the other
					static const Color COLORS[7] = { Color(0.35f, 1.0f, 0.45f), Color(1.0f, 0.85f, 0.25f), Color(1.0f, 0.55f, 0.75f), Color(0.45f, 0.65f, 1.0f), Color(0.85f, 0.9f, 1.0f), Color(1.0f, 0.4f, 0.35f), Color(0.8f, 0.5f, 1.0f) };
					const Color& from = COLORS[frames / 24 % 7];
					const Color& to = COLORS[(frames / 24 + 1) % 7];
					const float share = saturate((float)(frames % 24 - 12) / 12.0f);
					color = Color(from.r + (to.r - from.r) * share, from.g + (to.g - from.g) * share, from.b + (to.b - from.b) * share);
				}
				drawIt((gIsLast ? SHINY_RING : RING) + frame, center, QUEUE_RING, color);
				for (int k = 0; k < 5 && frame >= 8; ++k)
				{
					// It glitters
					const int age = (frames + k * 11) % 55;
					const int number = (frames + k * 11) / 55 * 5 + k;
					const float angle = (float)(number * 47 % 63) * 0.1f;
					if (age < 14)
						drawSpark((float)center.x + std::cos(angle) * 40.0f, (float)center.y + std::sin(angle) * 40.0f, (age < 4 || age >= 10) ? 1 : (age < 6 || age >= 8) ? 2 : 4, Color(1.0f, 1.0f, 0.9f), QUEUE_RING + 2);
				}
			}

			// How far the wheel has turned, in prizes. It gets slower and slower, and stops with the right one at the top
			float getTurn()  { const float left = 1.0f - getShare(WHEEL_STARTS, WHEEL_STOPS); return (float)(NUM_PRIZES * 3) - left * left * left * 26.0f; }

			void place(const Vec2f& position, Look look)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint32 address = 0xffffb000;
				emulatorInterface.writeMemory16(address + 0x10, (uint16)(int16)roundToInt(position.x));
				emulatorInterface.writeMemory16(address + 0x14, (uint16)(int16)roundToInt(position.y));
				emulatorInterface.writeMemory32(address + 0x18, 0);
				emulatorInterface.writeMemory16(address + 0x1c, (look == ROLLING) ? 0x800 : 0);
				emulatorInterface.writeMemory8(address + 0x20, (uint8)look);
				emulatorInterface.writeMemory8(address + 0x26, 0);
				emulatorInterface.writeMemory8(address + 0x27, 0);
				emulatorInterface.writeMemory8(address + 0x2a, emulatorInterface.readMemory8(address + 0x2a) & ~0x2f);
				emulatorInterface.writeMemory8(address + 0x2e, 0x81);
				emulatorInterface.writeMemory8(address + 0x34, 0);
				emulatorInterface.writeMemory8(address + 0x3d, 0);
			}
		}

		void prepare(int round)
		{
			gRunning = false;
			gIsLast = (round >= ringrush::NUM_ROUNDS - 1);
			for (int k = 0; k < NUM_PICTURES; ++k)
				gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_rushgate_%d", k));
			if (!SpriteCollection::instance().hasSprite(gKeys[RING]))
				loadPictures();
			for (int k = POINTER; k < NUM_PICTURES; ++k)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				switch (k)
				{
					case POINTER:
					{
						static const char* const ROWS[7] = { "......#......", ".....#+#.....", "....#++o#....", "...#++ooo#...", "..#++ooooo#..", ".#++ooooooo#.", "#############" };
						paintRows(bitmap, ROWS, 7, 1);
						break;
					}
					default:		paintPrize(bitmap, ringrush::getPrize(k - FIRST_PRIZE, round));  break;
				}
				sprite.mOffset = Vec2i(-bitmap.getWidth() / 2, -bitmap.getHeight() / 2);
				++item.mChangeCounter;
			}
		}

		void clear()  { gRunning = false; }

		void enter(const Vec2i& center, int slot)
		{
			gRunning = true;
			gFrames = 0;
			gSlot = slot;
			gLastTick = 0;
			gCenter = center;
			gFrom = Vec2f((float)emu().readMemory16(0xffffb010), (float)(int16)emu().readMemory16(0xffffb014));
			if (std::fabs(gFrom.y - (float)center.y) > 200.0f)		// In acts that go on at the top again
				gFrom = Vec2f((float)center.x, (float)center.y);
		}

		bool isRunning()  { return gRunning; }
		int getFrames()   { return gFrames; }

		void hurry()
		{
			if (gRunning && gFrames > WHEEL_STARTS && gFrames < WHEEL_STOPS - 1)
				gFrames = WHEEL_STOPS - 1;
		}

		void update()
		{
			if (!gRunning)
				return;
			++gFrames;
			emu().writeMemory8(0xfffff7ca, 0xff);			// player1.control_override
			emu().writeMemory16(0xfffff602, 0);
			const Vec2f center((float)gCenter.x, (float)gCenter.y);
			if (gFrames < WHEEL_STOPS)
			{
				const float share = getShare(0, PULL_FRAMES);
				place(Vec2f(gFrom.x + (center.x - gFrom.x) * share, gFrom.y + (center.y - gFrom.y) * share - std::sin(share * 3.1416f) * 14.0f), ROLLING);
				if (gFrames == PULL_FRAMES)
					pranktools::playSound(SFX_JUMP);
				const int tick = (int)(getTurn() + 0.5f);
				if (gFrames > WHEEL_STARTS && tick != gLastTick)
					pranktools::playSound(SFX_TICK);
				gLastTick = tick;
			}
			else
			{
				place(center - Vec2f(0.0f, std::sin(getShare(WHEEL_STOPS, WHEEL_STOPS + 34) * 3.1416f) * 16.0f), ARMS_UP);
				if (gFrames == WHEEL_STOPS)
					pranktools::playSound(SFX_PRIZE);
				if (gFrames == WHEEL_STOPS + 14 && ringrush::isJackpot(gSlot))
					pranktools::playSound(SFX_JACKPOT);
			}
		}

		void drawWaiting(const Vec2i& center, int frames)
		{
			drawRing(center, TURNING[frames / 7 % 4], frames);
		}

		void drawShow(const Vec2i& center)
		{
			const float closing = smoothen(getShare(RING_CLOSES, SHOW_FRAMES - 6));
			if (gFrames < RING_CLOSES)
				drawRing(center, TURNING[gFrames / ((gFrames < WHEEL_STOPS) ? 3 : 6) % 4], gFrames * 2);
			else if (closing < 1.0f)
				drawRing(center, clamp(7 - (gFrames - RING_CLOSES) / 3, 0, 7), gFrames * 2);
			// The flash that comes with the way into a special stage, too
			for (int from : { PULL_FRAMES - 8, WHEEL_STOPS - 8 })
			{
				static const uint8 FLASHES[8] = { 0, 1, 2, 3, 3, 2, 1, 0 };
				const int step = (gFrames - from) / 2;
				if (gFrames >= from && step < 8)
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[FLASH + FLASHES[step]], center, 0, (step >= 4) ? 0x41 : 0x40, QUEUE_WHEEL - 1);
			}

			// The character, smaller and smaller, and back with the prize
			const float size = (gFrames < WHEEL_STOPS) ? (1.0f - smoothen(getShare(PULL_FRAMES - 16, PULL_FRAMES))) : smoothen(getShare(WHEEL_STOPS, WHEEL_STOPS + 10));
			if (size < 1.0f)
			{
				const Color tint(1.0f, 1.0f, 1.0f, (size <= 0.05f) ? 0.0f : 1.0f);
				pranktools::changeCharacter(Vec2f(std::max(size, 0.05f), std::max(size, 0.05f)), &tint);
			}

			if (gFrames >= WHEEL_STARTS)
			{
				const float radius = WHEEL_RADIUS * smoothen(getShare(WHEEL_STARTS, WHEEL_STARTS + 14)) * (1.0f - closing);
				const float turn = getTurn();
				const bool stopped = (gFrames >= WHEEL_STOPS);
				const float fade = stopped ? (1.0f - getShare(WHEEL_STOPS + 8, WHEEL_STOPS + 24)) : 1.0f;
				for (int k = 0; k < NUM_PRIZES; ++k)
				{
					const bool isPrize = (k == gSlot);
					const float angle = ((float)(k - gSlot) + turn) * 6.2832f / (float)NUM_PRIZES - 1.5708f;
					const Vec2i position(center.x + roundToInt(std::cos(angle) * radius), center.y + roundToInt(std::sin(angle) * radius));
					if (!isPrize)
						drawIt(FIRST_PRIZE + k, position, QUEUE_WHEEL, Color(1.0f, 1.0f, 1.0f, fade));
					else
					{
						const float beat = stopped ? (1.0f + 0.6f * smoothen(getShare(WHEEL_STOPS, WHEEL_STOPS + 8)) * (1.0f - closing)) : 1.0f;
						drawIt(FIRST_PRIZE + k, position, QUEUE_WHEEL + 1, Color::WHITE, 0.0f, Vec2f(beat, beat));
						for (int n = 0; n < 10 && stopped && closing <= 0.0f; ++n)
						{
							const float way = 18.0f + (float)((gFrames * 2 + n * 11) % 34);
							drawSpark((float)position.x + std::cos((float)n * 0.6283f) * way, (float)position.y + std::sin((float)n * 0.6283f) * way, 2, Color(1.0f, 0.95f, 0.6f, 1.0f - (way - 18.0f) / 34.0f), QUEUE_WHEEL);
						}
					}
				}
				if (!stopped)
					drawIt(POINTER, center - Vec2i(0, 43), QUEUE_WHEEL + 2);
			}

			// A flash when it swallows somebody, and when it gives them back
			for (int from : { PULL_FRAMES - 4, WHEEL_STOPS - 2 })
			{
				const float light = (gFrames >= from) ? (1.0f - getShare(from, from + 12)) : 0.0f;
				if (light > 0.0f)
					RenderParts::instance().getSpriteManager().addRectangle(Recti(-8, -8, 440, 256), Color(1.0f, 0.97f, 0.8f, light * 0.25f), 0xa980, SpriteManager::Space::SCREEN, false);
			}
		}
	}
}

#endif
