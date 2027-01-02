/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, what happens before the bell. An idea of heccfluffin.
*	Every shot begins with a bar of its song (see build/_3ds/music/weighin.py), which has 24 of them, 112 ticks each
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSBoxingRing.h"
#include "sonic3air/menu/N3DSBoxingPaint.h"

#include "oxygen/platform/3ds/N3DSPixelFont.h"

#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace boxing
	{
		namespace
		{
			const int BAR = INTRO_BAR;
			// Which bar each shot begins with
			enum Shot { SKY_SHOT = 0, LIGHTS = 2, CHALLENGER = 4, CHALLENGER_CLOSE = 6, STEPS = 8, GLOVES = 10, EYES = 11, CHAMPION = 12, ALONE = 14, SPEECH = 15, LAST_LINE = 21, VERSUS = 22, RING_SHOT = 23 };
			const int STEP_TICKS = 28;				// Two of them for each hit of the drum
			const int TOP = 22, BOTTOM = 212;		// What the black bars leave

			const uint32_t WHITE = 0xffffffff;
			const uint32_t BLACK = 0xff000000;
			const uint32_t YELLOW = 0xff22ddff;
			const uint32_t GREY = 0xff998888;

			struct Who
			{
				const char* mStats[4];				// The first one while the name slams in, the others one after the other
				const char* mFacts[2];
				const char* mKind;					// What he calls them
				uint32_t mColors[4];				// Behind them, from dark to light
				uint8_t mFrames[6];					// The game's own pictures: two for standing there, four for showing off
			};
			const Who WHO[3] =
			{
				{ { "IN THE BLUE CORNER:", "HEIGHT: 100 CM", "WEIGHT: 35 KG", "SPEED: YES" }, { "HE SAVED THE WORLD. SEVERAL TIMES.", "HE STILL CAN'T SWIM." }, "HEDGEHOG", { 0x000066, 0x1133aa, 0x2266ee, 0x88ccff }, { 0xba, 0xa0, 0xb1, 0xb2, 0xb1, 0xb2 } },
				{ { "IN THE ORANGE CORNER:", "HEIGHT: 80 CM, ON TIPTOES", "WEIGHT: 20 KG", "TAILS: 2" }, { "HE BUILT HIS OWN PLANE.", "HE IS EIGHT." }, "FOX", { 0x662200, 0xbb5500, 0xee8811, 0xffdd88 }, { 0xa6, 0xa6, 0xa6, 0xa6, 0xa6, 0xa6 } },
				{ { "IN THE RED CORNER:", "HEIGHT: 110 CM", "WEIGHT: 40 KG", "GLOVES: NO, THANK YOU" }, { "HE NEVER LEAVES THE MASTER EMERALD ALONE.", "SO... WHO'S WITH IT RIGHT NOW?" }, "ECHIDNA", { 0x550011, 0xaa1122, 0xdd3344, 0xffaa99 }, { 0xd2, 0xd7, 0xd7, 0xd8, 0xd7, 0xdd } }
			};
			const uint32_t HIS_COLORS[4] = { 0x441100, 0xaa3300, 0xee7700, 0xffdd44 };
			const char* const HIS_STATS[4] = { "IN ALL THE OTHER CORNERS:", "HEIGHT: TALL. WEIGHT: YES", "BEATEN: NEVER", "(HE LOST THE LIST)" };
			const char* const HIS_BOASTS[2] = { "THE CHAMPION OF EVERYTHING!", "HE SAID SO HIMSELF." };

			const char* const LINES[14] =			// Below the picture, one for each bar before he speaks. Where there's none, the picture has its own
			{
				"TONIGHT, EVEN THE DEATH EGG HAS COME TO WATCH.", "IT COULDN'T GET A SEAT ANY CLOSER.", "ONE RING. ONE BELT.", "NO REFUNDS.", nullptr, nullptr, nullptr, nullptr,
				"DO YOU HEAR THAT?", "THAT'S NOT PART OF THE SONG.", "THOSE GLOVES HAVE SEEN THINGS.", "...", nullptr, nullptr
			};
			// And suddenly he has something to say. He means every word of it
			const char* const SPEECHES[Ring::NUM_SPEECHES][8] =
			{
				{
					"...YOU KNOW...", "FIRST THERE WAS ONE WITH A RED CAP.", "THEN THERE WAS ONE WITH A YELLOW CAP.", "AND THEN THERE WAS ME. NOBODY HAD ASKED.",
					"SO I BUILT MY OWN CASTLE. I WROTE MY OWN SONGS.", "I BEAT MYSELF FOR THIS BELT. IT WAS VERY CLOSE.", "EVERY HERO NEEDS SOMEBODY WHO LOSES.", "BUT NOT TONIGHT, %s."
				},
				{
					"...MY GRANDMOTHER HAD A GARDEN.", "ONLY GARLIC. NOTHING ELSE DARED TO GROW THERE.", "SHE SAID: ONE CLOVE ALONE IS NOTHING, WAWARIO.", "BUT TEN OF THEM, TOGETHER...",
					"...AND NOBODY SITS NEXT TO YOU ON THE BUS.", "I NEVER FORGOT THAT.", "I STILL DON'T KNOW WHAT IT MEANS.", "THIS ONE IS FOR HER, %s."
				},
				{
					"...THIS MORNING I LOOKED INTO THE MIRROR.", "HE LOOKED BACK. NEITHER OF US BLINKED.", "FORTY MINUTES.", "AND I THOUGHT: WHAT IF I'M THE REFLECTION?",
					"WHAT IF HE HAS THE CASTLE, AND I HAVE THE TAXES?", "THEN MY TOAST BURNED.", "WE ARE ALL SOMEBODY'S TOAST.", "TONIGHT IT'S YOUR TURN, %s."
				}
			};

			struct Spot { float mFromX, mX, mY, mRadiusX, mRadiusY; };
			// Everything gets dark, except for where a light points at
			void shine(uint32_t* pixels, int dark, const Spot* spots, int count, int from = 0, int to = Ring::HEIGHT)
			{
				uint16_t light[Ring::WIDTH];
				for (int y = std::max(from, 0); y < std::min(to, (int)Ring::HEIGHT); ++y)
				{
					for (int x = 0; x < Ring::WIDTH; ++x)
						light[x] = (uint16_t)dark;
					const auto add = [&](float middle, float half, int amount)
					{
						for (int x = std::max(toInt(middle - half), 0); x < std::min(toInt(middle + half), (int)Ring::WIDTH); ++x)
							light[x] = (uint16_t)std::min(light[x] + amount, 256);
					};
					for (int k = 0; k < count; ++k)
					{
						const Spot& spot = spots[k];
						const float way = ((float)y + 30.0f) / (spot.mY + 30.0f);
						if (way < 1.0f)
						{
							const float half = mix(4.0f, spot.mRadiusX, way);
							add(mix(spot.mFromX, spot.mX, way), half, 34);
							add(mix(spot.mFromX, spot.mX, way), half * 0.72f, 26);
						}
						const float dy = ((float)y + 0.5f - spot.mY) / spot.mRadiusY;
						if (std::fabs(dy) < 1.0f)
						{
							const float half = spot.mRadiusX * std::sqrt(1.0f - dy * dy);
							add(spot.mX, half, 110);
							add(spot.mX, half * 0.84f, 110);
						}
					}
					uint32_t* line = pixels + y * Ring::WIDTH;
					for (int x = 0; x < Ring::WIDTH; ++x)
						line[x] = 0xff000000u | ((((line[x] & 0xff00ff) * light[x]) >> 8) & 0xff00ff) | ((((line[x] & 0xff00) * light[x]) >> 8) & 0xff00);
				}
			}

			// Speed lines, between two edges that may lean
			void paintLines(uint32_t* pixels, const uint32_t* rgb, int clock, int speed, float left0, float left1, float right0, float right1)
			{
				uint32_t colors[4];
				for (int k = 0; k < 4; ++k)
					colors[k] = toPixel(rgb[k]);
				for (int y = TOP; y < BOTTOM; ++y)
				{
					const float way = (float)(y - TOP) / (float)(BOTTOM - TOP);
					const int from = std::max(toInt(mix(left0, left1, way)), 0), to = std::min(toInt(mix(right0, right1, way)), (int)Ring::WIDTH);
					const int off = std::abs(y - (TOP + BOTTOM) / 2);
					uint32_t* line = pixels + y * Ring::WIDTH;
					const uint32_t ground = (off > 78 || (off > 70 && (y & 1))) ? colors[0] : (off < 30 || (off < 38 && (y & 1))) ? mixPixel(colors[1], colors[2], 90) : colors[1];
					for (int x = from; x < to; ++x)
						line[x] = ground;
					const int row = y / 3;
					const uint32_t seed = (uint32_t)row * 2654435761u;
					for (int k = 0; k < 2; ++k)
					{
						const uint32_t own = seed >> (k * 7 + 3);
						const int length = 50 + (int)(own % 120);
						int start = (int)((own >> 5) % 640) + clock * speed * (3 + (int)(own % 4)) / 3;
						start = ((start % 640) + 640) % 640 - length;
						const uint32_t color = ((own >> 9) % 5 == 0) ? colors[3] : ((own >> 9) % 5 < 3) ? colors[2] : colors[0];
						for (int x = std::max(start, from); x < std::min(start + length, to); ++x)
							line[x] = color;
					}
				}
			}
		}


		bool Ring::isIntro(const Match& match)
		{
			return match.getPhase() == Phase::ENTRANCE && !match.isShort();
		}

		void Ring::makePortraits()
		{
			// The player from the front: the game's own sprites, as they stand around in the acts
			struct Art { uint32_t mMappings, mLoads, mArt, mPalette; };
			static const Art ART[3] =
			{
				{ 0x146620, 0x148182, 0x100000, 0x0a8a3c },
				{ 0x148eb8, 0x14a08a, 0x3200e0, 0x0a8a3c },
				{ 0x14a8d6, 0x14bd0a, 0x1200e0, 0x0a8afc }
			};
			const Art& art = ART[mCharacter];
			const auto read16 = [&](uint32_t address)
			{
				uint8_t data[2] = { 0, 0 };
				if (nullptr != mReadRom)
					mReadRom(address, data, 2);
				return (int)data[0] << 8 | data[1];
			};
			uint32_t colors[16];
			for (int k = 0; k < 16; ++k)
			{
				const int value = read16(art.mPalette + k * 2);
				colors[k] = mHasColors ? toPixel(mPlayerColors[k]) : toPixel((uint32_t)((value & 14) * 18) << 16 | (uint32_t)(((value >> 4) & 14) * 18) << 8 | (uint32_t)(((value >> 8) & 14) * 18));
			}
			for (int index = 0; index < 6; ++index)
			{
				Small& frame = mPortraits[index];
				frame.mWidth = frame.mHeight = 96;
				frame.mOriginX = 48;
				frame.mOriginY = 68;				// Where the feet are
				frame.mPixels.assign(96 * 96, 0);
				const int number = WHO[mCharacter].mFrames[index];
				const uint32_t loads = art.mLoads + (uint32_t)(int16_t)read16(art.mLoads + number * 2);
				const uint32_t mapping = art.mMappings + (uint32_t)(int16_t)read16(art.mMappings + number * 2);
				const int numLoads = read16(loads), numParts = read16(mapping);
				if (numLoads > 20 || numParts > 20)
					continue;
				std::vector<uint8_t> tiles;
				for (int k = 0; k < numLoads; ++k)
				{
					const int load = read16(loads + 2 + k * 2);
					const size_t size = (size_t)((load >> 12) + 1) * 32;
					tiles.resize(tiles.size() + size);
					if (nullptr == mReadRom || !mReadRom(art.mArt + (uint32_t)(load & 0xfff) * 32, &tiles[tiles.size() - size], size))
						break;
				}
				for (int k = numParts - 1; k >= 0; --k)
				{
					const uint32_t part = mapping + 2 + k * 6;
					const int first = read16(part), attributes = read16(part + 2);
					const int top = (int)(int8_t)(first >> 8) + 48, left = (int)(int16_t)read16(part + 4) + 48;
					const int width = (((first >> 2) & 3) + 1) * 8, height = ((first & 3) + 1) * 8;
					for (int y = 0; y < height; ++y)
					{
						for (int x = 0; x < width; ++x)
						{
							const size_t address = (size_t)((attributes & 0x7ff) + (x / 8) * (height / 8) + y / 8) * 32 + (size_t)((y & 7) * 4 + (x & 7) / 2);
							if (address >= tiles.size())
								continue;
							const int color = ((x & 1) == 0) ? (tiles[address] >> 4) : (tiles[address] & 15);
							const int px = left + ((attributes & 0x0800) ? (width - 1 - x) : x);
							const int py = top + ((attributes & 0x1000) ? (height - 1 - y) : y);
							if (color != 0 && px >= 0 && px < 96 && py >= 0 && py < 96)
								frame.mPixels[(size_t)(py * 96 + px)] = colors[color];
						}
					}
				}
			}
		}

		int Ring::getIntroSound(int ticks)
		{
			const int bar = ticks / BAR, t = ticks % BAR;
			switch (bar)
			{
				case LIGHTS:
				case LIGHTS + 1:		return (t % 56 == 0) ? 0x5b : 0;
				case CHALLENGER:		return (t == 1) ? 0x42 : (t == 16) ? 0x49 : 0;
				case CHALLENGER_CLOSE:	return (t == 1) ? 0x42 : 0;
				case STEPS:
				case STEPS + 1:			return (t % STEP_TICKS == 0) ? 0x5f : 0;
				case GLOVES:			return (t % STEP_TICKS == 0) ? 0x49 : 0;
				case EYES:				return (t == 58) ? 0x33 : 0;
				case CHAMPION:			return (t == 1) ? 0x42 : (t == 16) ? 0x49 : 0;
				case CHAMPION + 1:		return (t == 4) ? 0x8a : 0;
				case ALONE:				return (t == 0) ? 0x5b : 0;
				case LAST_LINE:			return (t == 76) ? 0x33 : 0;
				case VERSUS:			return (t == 1) ? 0x42 : (t == 14) ? 0x6e : 0;
				case RING_SHOT:			return (t == 2) ? 0x51 : (t == 56) ? 0x61 : 0;
				default:				return 0;
			}
		}

		void Ring::stepIntro(const Match& match)
		{
			const int pt = match.getPhaseTicks();
			const int bar = pt / BAR, t = pt % BAR;
			const auto getPan = [](int ticks)  { return (ticks < LIGHTS * BAR) ? (560.0f * (1.0f - ease((float)(ticks - 40) / 176.0f))) : 0.0f; };
			mPanBefore = getPan(pt - 1);
			mPan = getPan(pt);
			mPatience = std::max(mPatience - 1, 0);
			mShownHealth = mShownHis = (bar < RING_SHOT) ? 0.0f : mShownHis;
			if (t == 0 && bar != SKY_SHOT && bar != CHALLENGER + 1 && bar != CHALLENGER_CLOSE + 1 && bar != LIGHTS + 1 && bar != STEPS + 1)
				mParticles.clear();
			if ((bar == STEPS || bar == STEPS + 1) && t % STEP_TICKS == 0)
			{
				// The dust comes down from wherever it was
				shake(3.0f + (float)(pt - STEPS * BAR) * 0.022f);
				for (int k = 0; k < 7; ++k)
					addSpark(Spark::STARLET, (float)random(400), (float)(TOP + random(30)), 0.0f, 0.4f, 0.05f, 40, 2.0f, 0x998877);
			}
			if (bar == GLOVES && t % STEP_TICKS == 0)
			{
				shake(9.0f);
				for (int k = 0; k < 12; ++k)
				{
					const float angle = (float)random(628) * 0.01f, speed = 2.0f + (float)random(50) * 0.1f;
					addSpark((k & 1) ? Spark::STREAK : Spark::STARLET, 200.0f, 116.0f, std::cos(angle) * speed, std::sin(angle) * speed, 0.1f, 22 + (int)random(14), 5.0f, (k % 3 == 0) ? 0xffffff : 0xffcc22);
				}
			}
			if ((bar == CHALLENGER || bar == CHAMPION) && t == 16)
				shake(7.0f);
			if (bar == VERSUS && t == 14)
			{
				shake(14.0f);
				mFlash = 1.0f;
			}
			if (bar == VERSUS && t > 104)
				mFlash = std::min((float)(t - 104) / 7.0f, 1.0f);
			if (bar == RING_SHOT && t == 0)
				mFlash = 1.0f;
		}

		void Ring::drawCaption(uint32_t* pixels, int x, int y, const char* text, uint32_t color, int letters)
		{
			char part[80];
			snprintf(part, sizeof(part), "%s", text);
			const int width = pixelfont::getWidth(part);
			if (letters >= 0 && letters < (int)strlen(part))
				part[letters] = 0;
			pixelfont::draw(pixels, WIDTH, HEIGHT, x - width / 2, y, part, color, BLACK);
		}

		void Ring::paintIntroBars(const Match& match, uint32_t* pixels)
		{
			const int pt = match.getPhaseTicks();
			const int bar = pt / BAR, t = pt % BAR;
			if (bar == RING_SHOT)
			{
				// Out of the way, it's serious now
				const int left = toInt((1.0f - ease((float)(t - 44) / 16.0f)) * (float)TOP);
				fill(pixels, 0, 0, WIDTH, left, BLACK);
				fill(pixels, 0, HEIGHT - left, WIDTH, left, BLACK);
				return;
			}
			int top = TOP, bottom = BOTTOM;
			if (bar == EYES)
			{
				const float closed = ease((float)t / 12.0f);
				top = toInt(mix((float)TOP, 78.0f, closed));
				bottom = toInt(mix((float)BOTTOM, 158.0f, closed));
			}
			fill(pixels, 0, 0, WIDTH, top, BLACK);
			fill(pixels, 0, bottom, WIDTH, HEIGHT - bottom, BLACK);
			const char* const hint = !match.canSkip() ? "HE PRACTICED THIS. PLEASE LISTEN." : "A: SKIP";		// The first time he gets to finish his speech
			if ((match.canSkip() && pt > 30) || mPatience > 0)
				pixelfont::draw(pixels, WIDTH, HEIGHT, WIDTH - 8 - pixelfont::getWidth(hint), 7, hint, match.canSkip() ? GREY : WHITE, BLACK);

			char text[80] = { 0 };
			if (bar >= ALONE && bar <= LAST_LINE)
				snprintf(text, sizeof(text), SPEECHES[mSpeech][bar - ALONE], WHO[mCharacter].mKind);
			else if (bar < ALONE && nullptr != LINES[bar])
				snprintf(text, sizeof(text), "%s", LINES[bar]);
			else if (bar == CHALLENGER_CLOSE || bar == CHALLENGER_CLOSE + 1)
				snprintf(text, sizeof(text), "%s", WHO[mCharacter].mFacts[bar - CHALLENGER_CLOSE]);
			else if (bar == CHAMPION || bar == CHAMPION + 1)
				snprintf(text, sizeof(text), "%s", HIS_BOASTS[bar - CHAMPION]);
			if (text[0] != 0)
				drawCaption(pixels, WIDTH / 2, 222, text, (bar >= ALONE) ? YELLOW : WHITE, std::max(t - ((bar == ALONE) ? 24 : 3), 0) * 10 / 12);
		}

		void Ring::paintIntro(const Match& match, uint32_t* pixels)
		{
			const int pt = match.getPhaseTicks();
			const int bar = pt / BAR, t = pt % BAR;
			const Who& who = WHO[mCharacter];
			const int shakeX = toInt(std::sin((float)mClock * 2.3f) * mShake);
			const int shakeY = toInt(std::cos((float)mClock * 1.9f) * mShake * 0.8f);
			const float jolt = (float)shakeX;
			const auto paintHall = [&]()
			{
				fill(pixels, 0, 176, WIDTH, HEIGHT - 176, 0xff220011);
				paintStage(pixels);
				paintRing(pixels, shakeX, shakeY);
			};
			const auto slam = [&](int pic, int ticks, float x, float y)
			{
				if (ticks >= 0)
					drawPic(pixels, pic, x, y, (ticks < 7) ? mix(3.0f, 1.0f, ease((float)ticks / 7.0f)) : 1.0f, (ticks < 7) ? mix(3.0f, 1.0f, ease((float)ticks / 7.0f)) : 1.0f, false, 0xffffff, (ticks < 9) ? 130 : 0);
			};
			const auto paintStats = [&](const char* const* stats, int ticks, int x, int y)
			{
				for (int k = 0; k < 4; ++k)
				{
					const int own = ticks - ((k == 0) ? 20 : 20 + k * 42);
					if (own >= 0)
						drawCaption(pixels, x + ((own < 4) ? (4 - own) * 10 : 0), y + k * 16 + ((k > 0) ? 4 : 0), stats[k], (k == 0) ? YELLOW : WHITE, -1);
				}
			};
			const auto paintStanding = [&](int frame, float x, float y, float scale)
			{
				drawSmall(pixels, mPortraits[frame], x - 10.0f, y + 4.0f, scale, scale, 0.0f, false, who.mColors[0], 256);		// So they stick out of the lines
				drawSmall(pixels, mPortraits[frame], x, y, scale, scale, 0.0f, false);
			};

			if (bar < LIGHTS)
			{
				// Down from the stars, and there it is, in the dark
				if (mPan < (float)HEIGHT)
				{
					paintHall();
					shine(pixels, 56, nullptr, 0);
				}
				paintSky(pixels);
			}
			else if (bar < CHALLENGER)
			{
				// One light after the other. They look around, and then they find somebody
				const int ticks = pt - LIGHTS * BAR;
				paintHall();
				const float found = ease((float)(ticks - 176) / 24.0f);
				Spot spots[4];
				int count = 0;
				static const float FROM[3] = { 40.0f, 360.0f, 200.0f };
				for (int k = 0; k < 3; ++k)
				{
					if (ticks < k * 56)
						break;
					const float look = (float)ticks * 0.035f + (float)k * 2.1f;
					spots[count++] = { FROM[k], mix(200.0f + std::sin(look) * 130.0f, 200.0f, found), mix(176.0f + std::cos(look * 0.7f) * 18.0f, 222.0f, found), mix(44.0f, 52.0f, found), mix(13.0f, 16.0f, found) };
				}
				if (ticks >= 168)
					paintPlayer(match, pixels);
				shine(pixels, 46, spots, count);
			}
			else if (bar < STEPS)
			{
				const int ticks = pt - CHALLENGER * BAR;
				if (bar < CHALLENGER_CLOSE)
				{
					paintLines(pixels, who.mColors, mClock, 7, -1.0f, -1.0f, 401.0f, 401.0f);
					const int frame = (ticks < 90) ? 0 : 1;
					paintStanding(frame, mix(-120.0f, 104.0f, ease((float)ticks / 14.0f)) + jolt, 208.0f - ((ticks >= 90 && ticks < 102) ? 12.0f * std::sin((float)(ticks - 90) / 12.0f * 3.14159f) : 0.0f), 4.0f);
					slam(W_SONIC + mCharacter, ticks - 14, 284.0f + jolt, 62.0f);
					paintStats(who.mStats, ticks, 284, 92);
				}
				else
				{
					// So close that one can count the pixels
					const int own = pt - CHALLENGER_CLOSE * BAR;
					paintLines(pixels, who.mColors, mClock, -9, -1.0f, -1.0f, 401.0f, 401.0f);
					const int frame = 2 + (own / 14) % 4;
					paintStanding(frame, mix(330.0f, 214.0f, ease((float)own / 12.0f)) - (float)own * 0.09f, (mCharacter == 1) ? 290.0f : 340.0f, (mCharacter == 1) ? 7.0f : 8.0f);
				}
			}
			else if (bar < GLOVES)
			{
				// Something comes, and with each step there's more of it
				const int ticks = pt - STEPS * BAR;
				const int step = ticks / STEP_TICKS;
				const float within = ease((float)(ticks % STEP_TICKS) / 10.0f);
				const float size = mix(0.34f, 1.34f, std::pow(((float)step + within) / 8.0f, 1.5f));
				paintHall();
				shine(pixels, 84, nullptr, 0, 0, 170);
				shine(pixels, 60, nullptr, 0, 170, HEIGHT);
				const float x = 200.0f + ((step & 1) ? 1.0f : -1.0f) * (1.0f - within * 0.5f) * 7.0f + jolt;
				const float y = mix(156.0f, 214.0f, (size - 0.34f) / 1.0f);
				drawPic(pixels, (step & 1) ? STOMP0 : STOMP1, x, y, size, size, false, 0x08020c, 256);
				if (step >= 5)
				{
					const float shine_ = std::fabs(std::sin((float)ticks * 0.11f));
					drawBurst(pixels, x - 13.0f * size, y - 112.0f * size, 3.0f + 6.0f * shine_, 4, (float)ticks * 0.05f);
					drawBurst(pixels, x + 13.0f * size, y - 112.0f * size, 3.0f + 6.0f * shine_, 4, (float)ticks * -0.05f);
				}
				paintPlayer(match, pixels);
			}
			else if (bar == GLOVES)
			{
				static const uint32_t COLORS[4] = { 0x220000, 0x550008, 0x881100, 0xff7711 };
				paintLines(pixels, COLORS, mClock, 5, -1.0f, -1.0f, 401.0f, 401.0f);
				const int own = t % STEP_TICKS;
				const float apart = (own < 12) ? mix(54.0f, 118.0f, ease((float)own / 12.0f)) : mix(118.0f, 54.0f, std::pow((float)(own - 12) / 16.0f, 3.0f));
				const float flat = (own < 5) ? 0.86f : 1.0f;
				if (own < 9)
					drawBurst(pixels, 200.0f, 116.0f, 104.0f - (float)own * 6.0f, 12, (float)(t / STEP_TICKS) * 0.7f);
				drawPic(pixels, GLOVE, 200.0f + apart + jolt, 118.0f, 0.92f * flat, 0.92f * (2.0f - flat), false);
				drawPic(pixels, GLOVE, 200.0f - apart + jolt, 118.0f, 0.92f * flat, 0.92f * (2.0f - flat), true);
				paintParticles(pixels);
			}
			else if (bar == EYES)
			{
				fill(pixels, 0, 0, WIDTH, HEIGHT, 0xff100418);
				drawPic(pixels, STARE, 200.0f + mix(16.0f, -8.0f, (float)t / 112.0f), 74.0f, 2.0f, 2.0f, false, 0x200020, 50);
				if (t >= 56 && t < 84)
				{
					const float glint = std::sin((float)(t - 56) / 28.0f * 3.14159f);
					drawBurst(pixels, 296.0f, 112.0f, 30.0f * glint, 4, (float)t * 0.06f);
				}
			}
			else if (bar < ALONE)
			{
				const int ticks = pt - CHAMPION * BAR;
				paintLines(pixels, HIS_COLORS, mClock, -8, -1.0f, -1.0f, 401.0f, 401.0f);
				const bool isLaughing = (bar > CHAMPION);
				const int pic = isLaughing ? (((mClock / 7) & 1) ? LAUGH1 : LAUGH0) : ((mClock / 16) & 1) ? TAUNT : CHAMP;
				const float x = mix(560.0f, 292.0f, ease((float)ticks / 14.0f)) + jolt, y = 207.0f - std::fabs(std::sin((float)ticks * 0.112f)) * 7.0f;
				drawPic(pixels, pic, x + 9.0f, y + 4.0f, 1.08f, 1.08f, false, HIS_COLORS[0], 256);
				drawPic(pixels, pic, x, y, 1.08f, 1.08f, false);
				slam(W_WAWARIO, ticks - 14, 112.0f + jolt, 62.0f);
				paintStats(HIS_STATS, ticks, 112, 92);
			}
			else if (bar == ALONE)
			{
				// Somebody has switched off everything
				paintHall();
				const Spot spot = { 200.0f, 200.0f, 190.0f, 66.0f, 15.0f };
				shine(pixels, 8, &spot, (t >= 6) ? 1 : 0);
				if (t >= 6)
				{
					drawShade(pixels, 200.0f, 191.0f, 46.0f, 7.0f);
					drawPic(pixels, DIZZY1, 200.0f, 192.0f, 0.72f, 0.72f, false, 0x101848, 70);
				}
			}
			else if (bar < VERSUS)
			{
				// Only he, a light, and the dust in it
				const int ticks = pt - SPEECH * BAR;
				const bool isLast = (bar == LAST_LINE);
				const bool isLate = (bar >= SPEECH + 3);
				fill(pixels, 0, 0, WIDTH, HEIGHT, 0xff14060a);
				const float beam = isLate ? 250.0f : 150.0f;
				for (int y = TOP; y < BOTTOM; ++y)
				{
					const float half = 30.0f + (float)y * 0.62f;
					for (int k = 0; k < 2; ++k)
					{
						const float own = (k == 0) ? half : half * 0.62f;
						fill(pixels, std::max(toInt(beam - own), 0), y, std::min(toInt(beam + own), (int)WIDTH) - std::max(toInt(beam - own), 0), 1, (k == 0) ? 0xff301018 : 0xff481c22);
					}
				}
				for (int k = 0; k < 14; ++k)
				{
					const uint32_t own = (uint32_t)(k + 1) * 2654435761u;
					const int x = (int)(beam + std::sin((float)ticks * 0.008f + (float)k) * 30.0f) + (int)((own >> 8) % 170) - 85;
					const int y = BOTTOM - (int)(((own >> 16) + (uint32_t)(ticks * (1 + k % 3))) / 5 % (BOTTOM - TOP));
					fill(pixels, x, y, 1 + (k & 1), 1 + (k & 1), (k % 3 == 0) ? 0xffaa8888 : 0xff774850);
				}
				char line[80];
				snprintf(line, sizeof(line), SPEECHES[mSpeech][bar - ALONE], who.mKind);
				const int letter = (t - 3) * 10 / 12;
				const bool isTalking = (letter >= 0 && letter < (int)strlen(line) && line[letter] != '.');
				const uint32_t mouth = ((uint32_t)(pt / 6) * 2654435761u) >> 28;
				const int pic = isLast ? STARE : !isTalking ? TALK0 : (mouth < 5) ? TALK2 : (mouth < 12) ? TALK1 : TALK0;
				const float size = isLast ? 1.45f : isLate ? 1.2f : 1.0f;
				const float x = isLast ? 200.0f : isLate ? mix(226.0f, 206.0f, (float)(ticks - 3 * BAR) / 336.0f) : mix(176.0f, 196.0f, (float)ticks / 336.0f);
				drawPic(pixels, pic, x, (isLast ? 110.0f : isLate ? 126.0f : 117.0f) + std::sin((float)ticks * 0.04f) * 1.5f, size, size, isLate && !isLast, 0x101848, 74);
				if (isLast && t >= 74)
				{
					const float glint = std::sin(std::min((float)(t - 74) / 26.0f, 1.0f) * 3.14159f);
					drawBurst(pixels, 268.0f, 138.0f, 24.0f * glint, 4, (float)t * 0.06f);
				}
			}
			else
			{
				// Both at once, and what's between them
				const float in = ease((float)t / 12.0f);
				fill(pixels, 0, 0, WIDTH, HEIGHT, BLACK);
				paintLines(pixels, who.mColors, mClock, 10, -1.0f, -1.0f, 232.0f * in, 172.0f * in);
				paintLines(pixels, HIS_COLORS, mClock, -10, 400.0f - 168.0f * in, 400.0f - 228.0f * in, 401.0f, 401.0f);
				const float closer = (float)t * 0.08f;
				paintStanding(1, mix(-140.0f, 84.0f, in) + closer + jolt, 206.0f, 4.0f);
				const float x = mix(540.0f, 312.0f, in) - closer + jolt;
				drawPic(pixels, WIND, x + 8.0f, 212.0f, 1.0f, 1.0f, false, HIS_COLORS[0], 256);
				drawPic(pixels, WIND, x, 208.0f, 1.0f, 1.0f, false);
				for (int y = TOP; y < BOTTOM; ++y)
				{
					const float way = (float)(y - TOP) / (float)(BOTTOM - TOP);
					const int edge = toInt(mix(232.0f, 172.0f, way)) + ((((y / 9) + mClock / 2) & 1) ? 3 : -3);
					if (in > 0.95f)
						fill(pixels, edge - 3, y, 7, 1, ((y / 9 + mClock / 2) % 3 == 0) ? YELLOW : WHITE);
				}
				slam(W_VS, t - 14, 202.0f + jolt, 116.0f);
			}
			if (bar == STEPS || bar == STEPS + 1)
				paintParticles(pixels);
			paintIntroBars(match, pixels);
		}
	}
}

#endif
