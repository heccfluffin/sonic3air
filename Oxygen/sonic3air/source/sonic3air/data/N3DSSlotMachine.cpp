/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge's slot machine (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSSlotMachine.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/InputManager.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace slotmachine
	{
		namespace
		{
			enum Symbol { RING = 0, EMERALD, SEVEN, ROBOTNIK, NUM_SYMBOLS };
			enum class Label { LEVER = 0, DOUBLE, TRIPLE, JACKPOT, BUST, FIND_RINGS, PAID, FREE_SPIN, _NUM };

			const int SMALLEST_BET = 5;
			const int FREE_BET = 20;				// In a boss fight, the house pays the bet
			const int REEL_STOPS[3] = { 40, 62, 84 };	// Frames
			const int RESULT_FRAMES = 60;
			const int PAID_FRAMES = 240;
			const uint8 SFX_SPIN = 0xab;
			const uint8 SFX_STOP = 0x5b;
			const uint8 SFX_WIN = 0xb0;
			const uint8 SFX_JACKPOT = 0x63;
			const uint8 SFX_BUST = 0x36;

			// In the shared picture (see "chaosmode")
			const int SYMBOL_SIZE = 18;
			const Vec2i SYMBOLS(372, 190);			// Next to each other
			const Recti DARK(372, 212, 4, 4);		// Plain colors, stretched to where they're needed
			const Recti GOLD(380, 212, 4, 4);
			const Recti WHITE(388, 212, 4, 4);
			const Recti SHADE(396, 212, 8, 18);		// Over the reels, darker at the top and at the bottom
			const int DIGIT_WIDTH = 8;
			const Vec2i DIGITS(0, 218);				// 0 to 9, and a slash
			const int TEXT_HEIGHT = 10;

			const char* const LABELS[(int)Label::_NUM] = { "L: Spin", "Double!", "Triple!", "JACKPOT!", "Bust...", "Find rings!", "All paid!", "L: Free spin" };
			// Next to the digits and below them; there are just 240 lines
			const Recti LABEL_RECTS[(int)Label::_NUM] =
			{
				Recti(0, 229, 44, 10), Recti(44, 229, 44, 10), Recti(88, 229, 40, 10), Recti(128, 229, 50, 10), Recti(178, 229, 40, 10),
				Recti(90, 218, 54, 10), Recti(144, 218, 44, 10), Recti(188, 218, 52, 10)
			};

			bool gPaid = false;
			int gPaidFrames = 0;
			bool gFree = false;
			bool gLeverPressed = false;
			int gSpinning = 0;						// Frames; 0 if it isn't
			int gResult = 0;						// Frames since the reels stopped, 0 if there's nothing to show
			int gBet = 0;
			int gFactor = 0;
			int gReels[3] = { RING, EMERALD, SEVEN };	// What they show (or are going to)
			int gAnimation = 0;
			int gFrames = 0;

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

			int getRings()  { return emu().readMemory16(0xfffffe20); }

			void setRings(int rings)
			{
				emu().writeMemory16(0xfffffe20, (uint16)clamp(rings, 0, 999));
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
			}

			void spin()
			{
				// Kinder than any real one: about eight spins of half the rings each take somebody from 20 to 100
				const int rings = getRings();
				gBet = gFree ? FREE_BET : std::min(std::max(rings / 2, SMALLEST_BET), rings);
				if (!gFree)
					setRings(rings - gBet);
				const uint32 roll = random(100);
				if (roll < 74)
				{
					const Symbol symbol = (roll < 48) ? RING : (roll < 64) ? EMERALD : (roll < 70) ? SEVEN : ROBOTNIK;
					gFactor = (symbol == RING) ? 2 : (symbol == EMERALD) ? 3 : (symbol == SEVEN) ? 6 : 0;
					gReels[0] = gReels[1] = gReels[2] = symbol;
				}
				else
				{
					// Nearly, of course: two of a kind
					gFactor = 0;
					const int symbol = (int)random(NUM_SYMBOLS);
					const int other = (symbol + 1 + (int)random(NUM_SYMBOLS - 1)) % NUM_SYMBOLS;
					gReels[0] = gReels[1] = symbol;
					gReels[2] = other;
				}
				gSpinning = 1;
				gResult = 0;
				playSound(SFX_SPIN);
			}

			void finish()
			{
				gSpinning = 0;
				gResult = 1;
				RMX_LOG_INFO("Slot machine: bet " << gBet << (gFree ? " (free)" : "") << ", " << gFactor << " times that back");
				if (gFactor > 0)
				{
					setRings(getRings() + gBet * gFactor);
					playSound((gFactor > 3) ? SFX_JACKPOT : SFX_WIN);
				}
				else
				{
					playSound(SFX_BUST);
				}
			}

			void addPart(const Recti& source, float x, float y, float width, float height, float alpha = 1.0f)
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
				part.mAlpha = alpha;
				gpu::addImagePart(part);
			}

			void showNumber(int number, float& x, float y)
			{
				char text[12];
				snprintf(text, sizeof(text), "%d", number);
				for (const char* digit = text; *digit != 0; ++digit)
				{
					addPart(Recti(DIGITS.x + (*digit - '0') * DIGIT_WIDTH, DIGITS.y, DIGIT_WIDTH, TEXT_HEIGHT), x, y, (float)DIGIT_WIDTH, (float)TEXT_HEIGHT);
					x += 7.0f;
				}
			}

			void showReel(int index, float x, float y)
			{
				// Two of the symbols are in the window while it's turning; it slows down towards the end
				float turned = 0.0f;
				if (gSpinning > 0 && gSpinning < REEL_STOPS[index])
				{
					const float left = (float)(REEL_STOPS[index] - gSpinning);
					turned = (left < 16.0f) ? (left * left / 16.0f * 0.5f) : (left - 8.0f);
					turned *= 0.35f;
				}
				const int whole = (int)turned;
				const int offset = (int)((turned - (float)whole) * (float)SYMBOL_SIZE);
				const auto show = [&](int symbol, int from, int height, float py)
				{
					if (height > 0)
						addPart(Recti(SYMBOLS.x + (symbol % NUM_SYMBOLS) * SYMBOL_SIZE, SYMBOLS.y + from, SYMBOL_SIZE, height), x, py, (float)SYMBOL_SIZE, (float)height);
				};
				show(gReels[index] + whole, offset, SYMBOL_SIZE - offset, y);
				show(gReels[index] + whole + 1, 0, offset, y + (float)(SYMBOL_SIZE - offset));
				addPart(SHADE, x, y, (float)SYMBOL_SIZE, (float)SYMBOL_SIZE);
			}
		}

		void start()
		{
			gPaid = false;
			gPaidFrames = 0;
			beginTry();
		}

		void beginTry()
		{
			gFree = false;
			gSpinning = 0;
			gResult = 0;
			gFrames = 0;
			gLeverPressed = true;		// In case it's held right now
		}

		bool isPaid()  { return gPaid; }

		void update(bool bossFight)
		{
			++gAnimation;
			++gFrames;
			if (gPaid)
			{
				gPaidFrames = std::min(gPaidFrames + 1, PAID_FRAMES);
				return;
			}
			EmulatorInterface& emulatorInterface = emu();
			const bool running = emulatorInterface.readMemory8(0xfffffe1e) != 0;		// hud.dirty.timer: not at the end of the act
			if (gSpinning == 0)
				gFree = bossFight;

			// Together with R it's for a screenshot
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const bool pressed = keys.L.isPressed() && !keys.R.isPressed();
			if (pressed && !gLeverPressed && gSpinning == 0 && running && emulatorInterface.readMemory8(0xffffb005) == 0x02 && (gFree || getRings() > 0))
				spin();
			gLeverPressed = pressed;

			if (gSpinning > 0)
			{
				++gSpinning;
				if (gSpinning == REEL_STOPS[0] || gSpinning == REEL_STOPS[1] || gSpinning == REEL_STOPS[2])
					playSound(SFX_STOP);
				if (gSpinning >= REEL_STOPS[2])
					finish();
			}
			else if (gResult > 0 && ++gResult > RESULT_FRAMES)
			{
				gResult = 0;
			}

			if (gSpinning == 0 && getRings() >= GOAL)
			{
				RMX_LOG_INFO("Slot machine: " << getRings() << " rings, that's enough");
				gPaid = true;
				playSound(SFX_JACKPOT);
			}
		}

		void render(int width, int pictureTop, int pictureHeight, bool leftSide)
		{
			if (gPaid && gPaidFrames >= PAID_FRAMES)
				return;

			// Comes up from below, and leaves the same way
			const float in = saturate(std::min((float)gFrames / 20.0f, gPaid ? (float)(PAID_FRAMES - gPaidFrames) / 20.0f : 1.0f));
			const float BOX_WIDTH = 68.0f;
			const float BOX_HEIGHT = 48.0f;
			const float x = leftSide ? 6.0f : ((float)width - BOX_WIDTH - 6.0f);
			const float y = (float)(pictureTop + pictureHeight) - (BOX_HEIGHT + 6.0f) * (1.0f - (1.0f - in) * (1.0f - in)) + 2.0f;
			const bool won = gPaid || (gResult > 0 && gFactor > 0);
			const bool flash = won && ((gAnimation / 5) & 1) != 0;

			addPart(DARK, x, y, BOX_WIDTH, BOX_HEIGHT);
			const Recti& frame = flash ? WHITE : GOLD;
			addPart(frame, x, y, BOX_WIDTH, 1.0f);
			addPart(frame, x, y + BOX_HEIGHT - 1.0f, BOX_WIDTH, 1.0f);
			addPart(frame, x, y + 1.0f, 1.0f, BOX_HEIGHT - 2.0f);
			addPart(frame, x + BOX_WIDTH - 1.0f, y + 1.0f, 1.0f, BOX_HEIGHT - 2.0f);

			// How many rings there are, out of those it takes
			const int rings = std::min(getRings(), 999);
			const int digits = (rings >= 100) ? 3 : (rings >= 10) ? 2 : 1;
			float textX = x + std::floor((BOX_WIDTH - (float)(digits + 4) * 7.0f) * 0.5f);
			showNumber(rings, textX, y + 3.0f);
			addPart(Recti(DIGITS.x + 10 * DIGIT_WIDTH, DIGITS.y, DIGIT_WIDTH, TEXT_HEIGHT), textX, y + 3.0f, (float)DIGIT_WIDTH, (float)TEXT_HEIGHT);
			textX += 7.0f;
			showNumber(GOAL, textX, y + 3.0f);

			for (int k = 0; k < 3; ++k)
				showReel(k, x + 5.0f + (float)k * 20.0f, y + 15.0f);

			Label label = gFree ? Label::FREE_SPIN : (getRings() > 0) ? Label::LEVER : Label::FIND_RINGS;
			if (gPaid)
				label = Label::PAID;
			else if (gResult > 0)
				label = (gFactor == 0) ? Label::BUST : (gFactor == 2) ? Label::DOUBLE : (gFactor == 3) ? Label::TRIPLE : Label::JACKPOT;
			else if (gSpinning > 0)
				return;
			if (label == Label::LEVER && ((gAnimation / 30) & 3) == 3)
				return;
			const Recti& rect = LABEL_RECTS[(int)label];
			addPart(rect, x + std::floor((BOX_WIDTH - (float)rect.width) * 0.5f), y + 35.0f, (float)rect.width, (float)rect.height);
		}

		void paintTexts(Drawer& drawer)
		{
			const Color gold(1.0f, 0.85f, 0.2f);
			const Color white(1.0f, 1.0f, 1.0f);
			for (int k = 0; k <= 10; ++k)
			{
				const char text[2] = { (k < 10) ? (char)('0' + k) : '/', 0 };
				drawer.printText(global::mOxyfontSmall, Recti(DIGITS.x + k * DIGIT_WIDTH, DIGITS.y, DIGIT_WIDTH, TEXT_HEIGHT), text, 5, white);
			}
			for (int k = 0; k < (int)Label::_NUM; ++k)
				drawer.printText(global::mOxyfontTiny, LABEL_RECTS[k], LABELS[k], 5, (k == (int)Label::BUST || k == (int)Label::FIND_RINGS) ? Color(1.0f, 0.5f, 0.4f) : gold);
		}

		bool getSevenPixel(int x, int y, uint32& outColor)
		{
			// With a light edge at its upper left
			static const uint16 ROWS[18] = { 0, 0, 0x0ffc, 0x0ffc, 0x0ffc, 0x0ffc, 0x0c3c, 0x0078, 0x0078, 0x00f0, 0x00f0, 0x01e0, 0x01e0, 0x03c0, 0x03c0, 0x03c0, 0, 0 };
			const auto isInside = [](int px, int py)  { return px >= 0 && py >= 0 && px < 16 && py < 18 && ((ROWS[py] >> (15 - px)) & 1) != 0; };
			const int px = x - 1;
			if (isInside(px, y))
			{
				outColor = (!isInside(px - 1, y) || !isInside(px, y - 1)) ? 0xffa0a0ff : 0xff2828e6;
				return true;
			}
			if (isInside(px - 1, y) || isInside(px + 1, y) || isInside(px, y - 1) || isInside(px, y + 1) || isInside(px - 1, y - 1))
			{
				outColor = 0xff180850;
				return true;
			}
			return false;
		}

		void paintPixels(uint32* pixels, int width, int height)
		{
			if (width < gpu::IMAGE_WIDTH || height < gpu::IMAGE_HEIGHT)
				return;
			const auto fill = [&](const Recti& rect, uint32 color)
			{
				for (int y = 0; y < rect.height; ++y)
					for (int x = 0; x < rect.width; ++x)
						pixels[rect.x + x + (rect.y + y) * width] = color;
			};
			fill(DARK, 0xc8180810);
			fill(GOLD, 0xff3cc8f0);
			fill(WHITE, 0xffffffff);
			for (int y = 0; y < SHADE.height; ++y)
			{
				const float distance = std::fabs((float)y + 0.5f - (float)SHADE.height * 0.5f) / ((float)SHADE.height * 0.5f);
				fill(Recti(SHADE.x, SHADE.y + y, SHADE.width, 1), (uint32)roundToInt(distance * distance * distance * 150.0f) << 24);
			}

			Bitmap monitors;
			const bool hasRobotnik = FileHelper::loadBitmap(monitors, L"data/sprites/objects/monitors.bmp", false) && monitors.getWidth() >= 96 && monitors.getHeight() >= 64;
			for (int symbol = 0; symbol < NUM_SYMBOLS; ++symbol)
			{
				for (int y = 0; y < SYMBOL_SIZE; ++y)
				{
					for (int x = 0; x < SYMBOL_SIZE; ++x)
					{
						uint32 color = 0xfff4eee6;		// The reel itself
						const float dx = (float)x - 8.5f;
						const float dy = (float)y - 8.5f;
						const float distance = std::sqrt(dx * dx + dy * dy);
						switch (symbol)
						{
							case RING:
								if (distance > 3.4f && distance < 7.8f)
									color = (distance < 4.2f || distance > 7.0f) ? 0xff0a5a96 : (dx + dy < -5.0f) ? 0xffc8ffff : (dx + dy > 5.0f) ? 0xff1e96dc : 0xff28d2ff;
								break;

							case EMERALD:
							{
								// Cut like the big ones
								const float side = std::fabs(dx);
								const bool inside = (dy < -2.0f) ? (side < 4.0f + (dy + 7.0f) * 0.75f && dy > -7.0f) : (side < 7.8f - (dy + 2.0f) * 0.85f && dy < 7.0f);
								if (inside)
								{
									const bool edge = (dy < -2.0f) ? (side > 3.0f + (dy + 7.0f) * 0.75f || dy < -6.0f) : (side > 6.6f - (dy + 2.0f) * 0.85f);
									color = edge ? 0xff285a00 : (dy < -2.0f) ? ((dx < 0.0f) ? 0xffd2ffb4 : 0xff96eb5a) : (side < 3.0f) ? 0xff78e13c : (dx < 0.0f) ? 0xffaaf582 : 0xff46aa14;
								}
								break;
							}

							case SEVEN:
								getSevenPixel(x, y, color);
								break;

							case ROBOTNIK:
								if (hasRobotnik && x >= 1 && x < 17 && y >= 1 && y < 17)
								{
									const uint32 source = monitors.getPixel(80 + x - 1, 48 + y - 1);
									if ((source >> 24) >= 0x80)
										color = source | 0xff000000;
								}
								break;
						}
						pixels[SYMBOLS.x + symbol * SYMBOL_SIZE + x + (SYMBOLS.y + y) * width] = color;
					}
				}
			}
		}
	}
}

#endif
