/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, everything that makes a hit feel like one: impact frames, speed lines, cracks in the floor
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSBoxingRing.h"
#include "sonic3air/menu/N3DSBoxingArt.h"
#include "sonic3air/menu/N3DSBoxingPaint.h"

#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace boxing
	{
		namespace
		{
			const float PI = 3.14159265f;

			// "amount" up to 256; that much of the color
			void fillTriangle(uint32_t* pixels, const float (&x)[3], const float (&y)[3], uint32_t color, int amount)
			{
				const int top = std::max(toInt(std::min(y[0], std::min(y[1], y[2]))), 0);
				const int bottom = std::min(toInt(std::max(y[0], std::max(y[1], y[2]))), (int)Ring::HEIGHT);
				for (int py = top; py < bottom; ++py)
				{
					const float line = (float)py + 0.5f;
					float left = 9999.0f, right = -9999.0f;
					for (int k = 0; k < 3; ++k)
					{
						const int next = (k + 1) % 3;
						if ((line < y[k]) == (line < y[next]))
							continue;
						const float edge = x[k] + (x[next] - x[k]) * (line - y[k]) / (y[next] - y[k]);
						left = std::min(left, edge);
						right = std::max(right, edge);
					}
					uint32_t* target = pixels + py * Ring::WIDTH;
					for (int px = std::max(toInt(left), 0); px < std::min(toInt(right), (int)Ring::WIDTH); ++px)
						target[px] = (amount >= 256) ? color : mixPixel(target[px], color, amount);
				}
			}
		}


		void Ring::impact(float x, float y, int kind, int ticks, float punch)
		{
			mImpact = std::max(mImpact, ticks);
			mImpactAge = 0;
			mImpactKind = kind;
			mImpactX = x;
			mImpactY = y;
			mPunch = std::max(mPunch, punch);
		}

		void Ring::stepFlair(const Match& match)
		{
			(void)match;
			mImpact = std::max(mImpact - 1, 0);
			++mImpactAge;
			if (mBallSize <= 0.0f)
				mBallTurn = 0.0f;
			mFocus = std::max(mFocus - 1, 0);
			mPunch = (mPunch < 0.006f) ? 0.0f : (mPunch * 0.80f);
		}

		void Ring::makeBall()
		{
			// What's on a bowling ball, by how far to the right (0 to 127) and how far around (0 to 255): swirls, and three holes for his fingers
			mBallSkin.assign(128 * 256, 0);
			static const float HOLES[3][2] = { { -0.17f, 0.20f }, { 0.17f, 0.20f }, { 0.0f, -0.14f } };
			for (int around = 0; around < 256; ++around)
			{
				const float angle = (float)around * 2.0f * PI / 256.0f;
				for (int across = 0; across < 128; ++across)
				{
					const float x = ((float)across - 63.5f) / 64.0f;
					const float ring = std::sqrt(std::max(1.0f - x * x, 0.0f));
					const float y = std::sin(angle) * ring, z = std::cos(angle) * ring;
					const float swirl = std::sin(x * 5.0f + std::sin(y * 3.4f + 0.7f) * 1.9f + z * 2.6f) + 0.55f * std::sin(z * 6.0f - y * 4.0f + std::sin(x * 6.0f) * 1.4f);
					int skin = (swirl > 1.02f) ? 1 : (swirl < -1.08f) ? 2 : 0;
					for (const float* hole : HOLES)
					{
						const float hx = hole[0] * 1.15f, hy = hole[1] * 1.15f, hz = std::sqrt(1.0f - hx * hx - hy * hy);
						const float distance = std::sqrt((x - hx) * (x - hx) + (y - hy) * (y - hy) + (z - hz) * (z - hz));
						if (distance < 0.115f)
							skin = (y - hy > 0.035f) ? 4 : 3;			// Deep inside, and where a bit of light still gets to
						else if (distance < 0.15f)
							skin = (y > hy) ? 5 : 2;					// Its edge
					}
					mBallSkin[(size_t)(around * 128 + across)] = (uint8_t)skin;
				}
			}
			// And for each place on what one sees of it: how far around that is, and how much light it gets
			mBallAround.assign(128 * 128, 0);
			mBallLight.assign(128 * 128, 0);
			for (int py = 0; py < 128; ++py)
			{
				for (int px = 0; px < 128; ++px)
				{
					const float x = ((float)px - 63.5f) / 64.0f, y = ((float)py - 63.5f) / 64.0f;
					const float z = std::sqrt(std::max(1.0f - x * x - y * y, 0.0f));
					mBallAround[(size_t)(py * 128 + px)] = (uint8_t)toInt(std::atan2(y, z) * 256.0f / (2.0f * PI));
					const float light = -0.46f * x - 0.60f * y + 0.65f * z;
					const float back = (z < 0.34f && x + y > 0.5f) ? 1.3f : 0.0f;		// A little comes back from the floor
					mBallLight[(size_t)(py * 128 + px)] = (uint8_t)std::max(0.0f, std::min((1.6f + light * 4.4f + back) * 16.0f, 127.0f));
				}
			}
		}

		void Ring::drawBall(uint32_t* pixels, float x, float y, float radius, bool isRed, uint32_t tint, int amount)
		{
			static const uint32_t RAMPS[2][7] = { { 0x08081c, 0x181830, 0x282848, 0x3c3c64, 0x585888, 0x8484b4, 0xc0c0e8 }, { 0x480008, 0x6c0010, 0x900018, 0xb40820, 0xdc1828, 0xfc4040, 0xfc9088 } };
			if (mBallSkin.empty() || radius < 1.0f)
				return;
			uint32_t ramp[7];
			for (int k = 0; k < 7; ++k)
				ramp[k] = mixPixel(toPixel(RAMPS[isRed ? 1 : 0][k]), toPixel(tint), amount);
			const uint32_t dark = toPixel(isRed ? 0x200008 : 0x000008);
			const int turned = toInt(mBallTurn * 256.0f) & 255;
			const int step = (int)(128.0f * 65536.0f / (radius * 2.0f));
			const int left = toInt(x - radius), top = toInt(y - radius), size = toInt(radius * 2.0f);
			for (int row = std::max(-top, 0); row < size && top + row < HEIGHT; ++row)
			{
				const float dy = (float)row + 0.5f - radius;
				const float half = std::sqrt(std::max(radius * radius - dy * dy, 0.0f));
				const int first = std::max(toInt(radius - half), -left), last = std::min(toInt(radius + half), std::min(size, WIDTH - left));
				const int line = std::min((row * step + step / 2) >> 16, 127) * 128;
				const float innerHalf = std::sqrt(std::max((radius - 1.6f) * (radius - 1.6f) - dy * dy, 0.0f));
				const int inner = toInt(radius - innerHalf), outer = toInt(radius + innerHalf);
				uint32_t* target = pixels + (top + row) * WIDTH + left;
				for (int column = first; column < last; ++column)
				{
					if (column < inner || column >= outer)
					{
						target[column] = dark;
						continue;
					}
					const int across = std::min((column * step + step / 2) >> 16, 127);
					const int skin = mBallSkin[(size_t)(((mBallAround[(size_t)(line + across)] - turned) & 255) * 128 + across)];
					if (skin == 3)
					{
						target[column] = dark;
						continue;
					}
					// Six bands of light; where two of them meet, every other pixel
					const int light = mBallLight[(size_t)(line + across)] + (((row ^ column) & 1) ? 3 : -3) + ((skin == 1) ? 15 : (skin == 2) ? -17 : (skin == 5) ? 22 : (skin == 4) ? -44 : 0);
					target[column] = ramp[std::max(0, std::min(light >> 4, 6))];
				}
			}
			// The shine stays where it is
			const float shineX = x - radius * 0.40f, shineY = y - radius * 0.50f;
			for (int pass = 0; pass < 2; ++pass)
			{
				const float wide = radius * ((pass == 0) ? 0.17f : 0.10f), high = radius * ((pass == 0) ? 0.11f : 0.06f);
				for (int py = std::max(toInt(shineY - high), 0); py < std::min(toInt(shineY + high), HEIGHT); ++py)
				{
					const float part = ((float)py + 0.5f - shineY) / high;
					const float reach = wide * std::sqrt(std::max(1.0f - part * part, 0.0f));
					const int lean = toInt(part * radius * -0.06f);
					fill(pixels, toInt(shineX - reach) + lean, py, toInt(reach * 2.0f), 1, (pass == 0) ? ramp[6] : 0xffffffff);
				}
			}
		}

		void Ring::paintFocus(uint32_t* pixels, float x, float y, float inner, int count, float width, uint32_t color, int amount)
		{
			// From all sides, and every second frame others
			uint32_t seed = 77 + (uint32_t)(mClock / 2) * 7919u;
			for (int k = 0; k < count; ++k)
			{
				seed = seed * 1103515245u + 12345u;
				const float angle = ((float)k + (float)((seed >> 8) % 100) * 0.008f) * 2.0f * PI / (float)count;
				const float half = width * (0.4f + (float)((seed >> 16) % 100) * 0.009f);
				const float from = inner * (0.8f + (float)((seed >> 20) % 100) * 0.008f);
				const float px[3] = { x + std::cos(angle) * from, x + std::cos(angle - half) * 480.0f, x + std::cos(angle + half) * 480.0f };
				const float py[3] = { y + std::sin(angle) * from * 0.8f, y + std::sin(angle - half) * 480.0f, y + std::sin(angle + half) * 480.0f };
				fillTriangle(pixels, px, py, color, amount);
			}
		}

		void Ring::paintImpact(uint32_t* pixels)
		{
			// For a few frames there's nothing else in the world
			static const uint32_t COLORS[4][3] = { { 0x220033, 0xffcc22, 0xffffff }, { 0x440000, 0xff2211, 0xffddaa }, { 0x001144, 0x44aaff, 0xffffff }, { 0xffffff, 0xffdd33, 0xff7711 } };
			if (isInk())
			{
				// The biggest ones are ink on paper first, and then the other way round
				const uint32_t paper = (mImpactAge < 5) ? 0xffffffff : 0xff000000, ink = ~paper | 0xff000000;
				fill(pixels, 0, 0, WIDTH, HEIGHT, paper);
				paintFocus(pixels, mImpactX, mImpactY, 96.0f, 26, 0.075f, ink, 256);
				memcpy(&mCopy[0], pixels, mCopy.size() * sizeof(uint32_t));
				return;
			}
			const uint32_t (&colors)[3] = COLORS[mImpactKind & 3];
			fill(pixels, 0, 0, WIDTH, HEIGHT, toPixel(colors[0]));
			paintFocus(pixels, mImpactX, mImpactY, 42.0f, 20, 0.11f, toPixel(colors[1]), 256);
			paintFocus(pixels, mImpactX, mImpactY, 84.0f, 20, 0.05f, toPixel(colors[2]), 256);
		}

		void Ring::paintInk(uint32_t* pixels)
		{
			// Whoever stands in front of the lines gets drawn with two colors only
			const bool isPaper = (mImpactAge < 5);
			const uint32_t light = isPaper ? 0xffffffff : 0xff000000, dark = ~light | 0xff000000;
			for (int k = 0; k < WIDTH * HEIGHT; ++k)
			{
				const uint32_t color = pixels[k];
				if (color == mCopy[(size_t)k])
					continue;
				const int bright = (int)(color & 0xff) * 2 + (int)((color >> 8) & 0xff) * 5 + (int)((color >> 16) & 0xff);
				pixels[k] = (bright > 820) ? light : dark;
			}
		}

		void Ring::paintPunch(uint32_t* pixels)
		{
			// The camera jumps at it, and comes back
			if (mPunch <= 0.0f || mCopy.size() != (size_t)(WIDTH * HEIGHT))
				return;
			memcpy(&mCopy[0], pixels, mCopy.size() * sizeof(uint32_t));
			const int step = (int)(65536.0f / (1.0f + mPunch));
			uint16_t columns[WIDTH];
			for (int x = 0; x < WIDTH; ++x)
				columns[x] = (uint16_t)std::max(0, std::min((int)mImpactX + (((x - (int)mImpactX) * step) >> 16), WIDTH - 1));
			for (int y = 0; y < HEIGHT; ++y)
			{
				const uint32_t* source = &mCopy[(size_t)(std::max(0, std::min((int)mImpactY + (((y - (int)mImpactY) * step) >> 16), HEIGHT - 1)) * WIDTH)];
				uint32_t* target = pixels + y * WIDTH;
				for (int x = 0; x < WIDTH; ++x)
					target[x] = source[columns[x]];
			}
		}

		void Ring::paintCracks(uint32_t* pixels, int shakeX, int shakeY)
		{
			// The floor remembers, for a while
			if (mCracks >= 110)
				return;
			const float length = mCracksSize * std::min((float)mCracks / 4.0f, 1.0f) * ((mCracks > 80) ? (1.0f - (float)(mCracks - 80) / 30.0f) : 1.0f);
			uint32_t seed = 1234;
			for (int k = 0; k < 11; ++k)
			{
				seed = seed * 1103515245u + 12345u;
				float angle = ((float)k + (float)((seed >> 8) % 100) * 0.007f) * 2.0f * PI / 11.0f;
				float x = mCracksX + (float)shakeX + std::cos(angle) * 7.0f, y = mCracksY + (float)shakeY + std::sin(angle) * 2.5f;
				const int numParts = 3 + (int)((seed >> 16) % 2);
				for (int part = 0; part < numParts; ++part)
				{
					seed = seed * 1103515245u + 12345u;
					const float turned = angle + ((float)((seed >> 8) % 100) - 50.0f) * 0.016f;
					const float way = length * (0.16f + (float)((seed >> 18) % 100) * 0.0022f);
					const int thick = (part == 0) ? 3 : (part == 1) ? 2 : 1;
					for (float done = 0.0f; done < way; done += 1.0f)
					{
						x += std::cos(turned);
						y += std::sin(turned) * 0.36f;
						if (y < 150.0f || y >= (float)HEIGHT)
							break;
						fill(pixels, toInt(x), toInt(y) + thick, thick + 1, 1, 0xffffeedd);
						fill(pixels, toInt(x), toInt(y), thick + 1, thick, 0xff331122);
					}
				}
			}
		}

		void Ring::paintBanner(uint32_t* pixels, int y, int half, int ticks, const uint32_t* rgb)
		{
			// Speed lines behind a word, so that nobody misses it
			if (ticks < 0)
				return;
			const int size = toInt((float)half * ease((float)ticks / 7.0f));
			const int reach = toInt((float)WIDTH * ease((float)(ticks + 2) / 7.0f));
			const uint32_t dark = toPixel(rgb[0]), middle = toPixel(rgb[1]), light = toPixel(rgb[2]);
			for (int row = -size; row <= size; ++row)
			{
				const int py = y + row;
				if (py < 0 || py >= HEIGHT)
					continue;
				uint32_t* line = pixels + py * WIDTH;
				const int off = size - std::abs(row);
				if (off < 3)
				{
					const uint32_t color = (off == 0) ? 0xff000000 : light;
					for (int x = 0; x < reach; ++x)
						line[x] = color;
					continue;
				}
				for (int x = 0; x < reach; ++x)
					line[x] = mixPixel(line[x], dark, 190);
				const uint32_t seed = (uint32_t)(row / 3 + 50) * 2654435761u;
				for (int k = 0; k < 2; ++k)
				{
					const uint32_t own = seed >> (k * 9 + 2);
					const int length = 40 + (int)(own % 110);
					const int start = (int)(((own >> 4) % 620 + (uint32_t)(mClock * (9 + (int)(own % 7)))) % 620) - length;
					for (int x = std::max(start, 0); x < std::min(start + length, reach); ++x)
						line[x] = ((own >> 11) % 4 == 0) ? light : middle;
				}
			}
		}

		void Ring::paintCutIn(uint32_t* pixels, int ticks)
		{
			// Just his eyes, right before everything comes at once
			static const uint32_t COLORS[3] = { 0x330000, 0xaa1100, 0xff8822 };
			if (ticks < 0 || ticks >= 64)
				return;
			const float open = std::min((float)ticks / 7.0f, (float)(63 - ticks) / 6.0f);
			const int half = toInt(40.0f * ease(open));
			paintBanner(pixels, 118, half, 20, COLORS);
			mClipTop = 118 - half + 3;
			mClipBottom = 118 + half - 2;
			drawPic(pixels, STARE, mix(520.0f, 214.0f, ease((float)ticks / 11.0f)) - (float)ticks * 0.35f, 104.0f, 1.7f, 1.7f, false, 0xff2200, 46);
			mClipTop = 0;
			mClipBottom = HEIGHT;
			if (ticks >= 24 && ticks < 46)
			{
				const float glint = std::sin((float)(ticks - 24) / 22.0f * PI);
				drawBurst(pixels, 266.0f, 92.0f, 30.0f * glint, 4, (float)ticks * 0.08f);
				drawBurst(pixels, 134.0f, 92.0f, 22.0f * glint, 4, (float)ticks * -0.08f);
			}
		}

		void Ring::paintCombo(uint32_t* pixels)
		{
			if (mCombo < 2 || mComboTicks <= 0)
				return;
			// One more, and one more, and it gets bigger and bigger
			const float pop = 1.0f + 0.9f * std::max(1.0f - (float)(90 - mComboTicks) / 7.0f, 0.0f);
			const float size = (0.50f + 0.05f * (float)std::min(mCombo, 8)) * pop;
			const float x = 352.0f + ((mComboTicks < 12) ? (float)(12 - mComboTicks) * 8.0f : 0.0f);
			const int shown = std::min(mCombo, 99), shine = (pop > 1.3f) ? 140 : 0;
			if (shown < 10)
			{
				drawPic(pixels, D0 + shown, x, 76.0f, size, size, false, 0xffffff, shine);
			}
			else
			{
				drawPic(pixels, D0 + shown / 10, x - 21.0f * size, 76.0f, size, size, false, 0xffffff, shine);
				drawPic(pixels, D0 + shown % 10, x + 21.0f * size, 76.0f, size, size, false, 0xffffff, shine);
			}
			drawCaption(pixels, toInt(x), 106, (mCombo >= 6) ? "HITS!!!" : (mCombo >= 4) ? "HITS!" : "HITS", 0xff22ddff, -1);
		}

		void Ring::stepWin(const Match& match)
		{
			const int pt = match.getPhaseTicks();
			for (int k = 0; k < 2; ++k)
				addSpark(Spark::CONFETTI, (float)random(WIDTH), -6.0f, (float)random(100) * 0.01f - 0.5f, 1.0f + (float)random(100) * 0.012f, 0.0f, 150, 3.0f, random(6));
			if (pt % 24 == 6 && pt < 900)
			{
				// Fireworks above the horizon
				const float x = 40.0f + (float)random(320), y = 34.0f + (float)random(50);
				addSpark(Spark::SHOCK, x, y, 0.0f, 0.0f, 0.0f, 14, 30.0f);
				for (int k = 0; k < 14; ++k)
				{
					const float angle = (float)k * 2.0f * PI / 14.0f, way = 2.2f + (float)random(100) * 0.012f;
					addSpark((k & 1) ? Spark::STREAK : Spark::STARLET, x, y, std::cos(angle) * way, std::sin(angle) * way, 0.03f, 22 + (int)random(12), (k & 1) ? 1.8f : 4.0f, random(6));
				}
			}
			if (!match.isShort() && pt > 36 && pt % 13 == 0)
				addSpark(Spark::GLINT, mPlayerX + (float)random(70) - 35.0f, 150.0f + (float)random(24), 0.0f, 0.0f, 0.0f, 16, 9.0f);
		}

		void Ring::paintRays(uint32_t* pixels)
		{
			for (int k = 0; k < 9; ++k)
			{
				const float angle = (float)k * 2.0f * PI / 9.0f + (float)mClock * 0.012f;
				const float x[3] = { 200.0f, 200.0f + std::cos(angle - 0.15f) * 460.0f, 200.0f + std::cos(angle + 0.15f) * 460.0f };
				const float y[3] = { 176.0f, 176.0f + std::sin(angle - 0.15f) * 460.0f, 176.0f + std::sin(angle + 0.15f) * 460.0f };
				fillTriangle(pixels, x, y, 0xff88eeff, 84);
			}
		}

		void Ring::paintBelt(const Match& match, uint32_t* pixels)
		{
			// The belt of everything. It comes from where he went
			const int pt = match.getPhaseTicks();
			if (match.isShort() || pt < 6)
				return;
			const float way = limit((float)(pt - 6) / 32.0f, 0.0f, 1.0f);
			const float jump = std::fabs(std::sin((float)pt * 0.11f)) * 22.0f;
			const float y = mix(-40.0f, mPlayerY - 66.0f - jump, way * way);
			const float turn = (way < 1.0f) ? std::cos((float)pt * 0.5f) : 1.0f;
			drawPic(pixels, BELT, mPlayerX + 3.0f, y, std::max(std::fabs(turn), 0.1f), 1.0f, turn < 0.0f);
		}
	}
}

#endif
