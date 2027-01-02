/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, the picture (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSBoxingRing.h"
#include "sonic3air/menu/N3DSBoxingPaint.h"

#include "oxygen/platform/3ds/N3DSPixelFont.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <zlib.h>


namespace n3ds
{
	namespace boxing
	{
		namespace
		{
			const int STAGE_HEIGHT = 176;			// The ring covers everything below
			// What's rolling by down there, as in the special stages: a ball with a radius of 1, and how far from its middle the camera is.
			// The camera looks right at the highest point of the horizon
			const float CAMERA = 1.25f;
			const float HORIZON_X = 200.0f, HORIZON_Y = 33.0f;
			const float ZOOM = 262.0f;
			const float FIELD = 0.088f;				// One of its squares, as an angle
			const float HORIZON_SIN = 1.0f / CAMERA;		// Of the angle between the middle of the ball and the horizon, as the camera sees it
			const float HORIZON_COS = 0.6f;
			const int RING_MARGIN = 24;				// The ring's picture is a bit higher than the screen, for when it shakes
			const float FLOOR_Y = 204.0f;			// His feet
			const float PLAYER_Y = 234.0f;
			const uint16_t STAGE_SKY = 0x8000;
			const float PI = 3.14159265f;

			struct StageColors { uint32_t mLight, mDark; };
			const StageColors STAGES[4] =
			{
				{ 0xcc77ff, 0x7722bb },
				{ 0x44ddcc, 0x117788 },
				{ 0xff6688, 0xaa1144 },
				{ 0xffbb44, 0xbb5511 }				// Only visiting
			};
			const float SKY_HEIGHT = 560.0f;		// That's how high he goes
			const uint32_t SKY[5] = { 0x000033, 0x000055, 0x110077, 0x331199, 0x5533bb };

			const uint32_t BLUE_SPHERE[4] = { 0x000088, 0x2244ee, 0x6699ff, 0xffffff };
			const uint32_t RED_SPHERE[4] = { 0x770011, 0xee0022, 0xff6666, 0xffffff };
			const uint32_t PLAYER_GLOVE[4] = { 0x660011, 0xdd1122, 0xff5555, 0xffcccc };
			const uint32_t GAS[7] = { 0x113300, 0x336600, 0x558800, 0x88bb00, 0xbbdd22, 0xeeff66, 0xffffcc };		// From its edge to where it's thickest
			const uint32_t STEAM[7] = { 0x6677aa, 0x99aadd, 0xbbccee, 0xddeeff, 0xeeffff, 0xffffff, 0xffffff };
			const uint32_t DUST[7] = { 0x443355, 0x776688, 0x9988aa, 0xbbaacc, 0xddccdd, 0xeeeeff, 0xffffff };

			std::vector<uint8_t> decode(const char* text)
			{
				std::vector<uint8_t> result;
				result.reserve(strlen(text) * 3 / 4);
				uint32_t bits = 0;
				int count = 0;
				for (; *text != 0 && *text != '='; ++text)
				{
					const char c = *text;
					const int value = (c >= 'A' && c <= 'Z') ? (c - 'A') : (c >= 'a' && c <= 'z') ? (c - 'a' + 26) : (c >= '0' && c <= '9') ? (c - '0' + 52) : (c == '+') ? 62 : 63;
					bits = (bits << 6) | (uint32_t)value;
					count += 6;
					if (count >= 8)
					{
						count -= 8;
						result.push_back((uint8_t)(bits >> count));
					}
				}
				return result;
			}

			// The special stage's players, as they are in the ROM
			float getPipX(int index)				{ return 131.0f + (float)index * 15.0f; }

			struct PlayerArt { uint32_t mMappings, mLoads, mArt; int mPaletteLine; };
			const PlayerArt PLAYERS[3] =
			{
				{ 0x0abdfc, 0x0abe14, 0x0aaa7c, 0 },
				{ 0x2908ba, 0x2908d2, 0x28f95a, 1 },
				{ 0x0ad302, 0x0ad31a, 0x0abf22, 0 }
			};
			const PlayerArt TAILS = { 0x2910e8, 0x291106, 0x2909e8, 1 };		// Tails' tails are a sprite of their own, in front of him
			const uint32_t PLAYER_PALETTE = 0x00896e;
			const uint32_t KNUCKLES_PALETTE = 0x0089ee;
		}


		uint32_t Ring::random(uint32_t range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (range == 0) ? 0 : ((mRandom >> 4) % range);
		}

		void Ring::start(ReadRom readRom, int character, const uint32_t* colors)
		{
			mReadRom = readRom;
			mCharacter = std::max(0, std::min(character, 2));
			mHasColors = (nullptr != colors);
			if (mHasColors)
				memcpy(mPlayerColors, colors, sizeof(mPlayerColors));
			mPrepared = 0;
			mIsReady = false;
			mPics.clear();
			mPics.resize(NUM_PICS);
			mParticles.clear();
			mParticles.reserve(160);
			for (int set = 0; set < 2; ++set)
			{
				for (int k = 0; k < 256; ++k)
					mColors[set][k] = (k < NUM_PIC_COLORS[set]) ? toPixel(PIC_COLORS[set][k]) : 0xff000000u;
			}
			mStageRound = -1;
			mShownHis = 0.0f;
			mShownHealth = 0.0f;
		}

		bool Ring::prepare()
		{
			if (mIsReady)
				return false;
			if (mPrepared == 0)
			{
				makeStage();
				makePlayer();
				makePortraits();
				makeSky();
				makeBall();
				mCopy.assign(WIDTH * HEIGHT, 0);
			}
			if (mPrepared < NUM_PICS)
			{
				unpack(mPrepared);
				++mPrepared;
				return true;
			}
			mIsReady = true;
			return false;
		}

		bool Ring::paintPortrait(uint32_t* pixels, int width, int height, bool isDark)
		{
			const PackedPic& source = PICS[GUARD0];
			std::vector<uint8_t> indices((size_t)source.mWidth * source.mHeight);
			uLongf length = (uLongf)indices.size();
			const std::vector<uint8_t> packed = decode(source.mData);
			if (uncompress(&indices[0], &length, &packed[0], (uLong)packed.size()) != Z_OK)
				return false;
			const int left = source.mOriginX - width;
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					// The stage behind him, and the average of four of his pixels
					const int square = (((x + y / 3) / 8 + y / 8) & 1);
					const uint32_t back = isDark ? (square ? 0x54407a : 0x443068) : (square ? 0x5c2878 : 0x401c60);
					int sum[3] = { 0, 0, 0 };
					for (int k = 0; k < 4; ++k)
					{
						const int px = left + x * 2 + (k & 1), py = y * 2 + (k >> 1) - 4;
						const uint8_t index = (px >= 0 && px < source.mWidth && py >= 0 && py < source.mHeight) ? indices[(size_t)(py * source.mWidth + px)] : 0;
						const uint32_t color = (index == 0) ? back : isDark ? 0x0c0814 : PIC_COLORS[source.mColors][index - 1];
						for (int c = 0; c < 3; ++c)
							sum[c] += (int)((color >> (16 - c * 8)) & 0xff);
					}
					pixels[y * width + x] = 0xff000000u | (uint32_t)(sum[2] / 4) << 16 | (uint32_t)(sum[1] / 4) << 8 | (uint32_t)(sum[0] / 4);
				}
			}
			return true;
		}

		void Ring::unpack(int index)
		{
			const PackedPic& source = PICS[index];
			Picture& pic = mPics[index];
			const size_t size = (size_t)source.mWidth * (size_t)source.mHeight;
			pic.mPixels.assign(size, 0);
			const std::vector<uint8_t> packed = decode(source.mData);
			uLongf length = (uLongf)size;
			if (uncompress(&pic.mPixels[0], &length, &packed[0], (uLong)packed.size()) != Z_OK)
				return;
			pic.mWidth = source.mWidth;
			pic.mHeight = source.mHeight;
			pic.mOriginX = source.mOriginX;
			pic.mOriginY = source.mOriginY;
			pic.mLeft.assign((size_t)pic.mHeight, 0);
			pic.mRight.assign((size_t)pic.mHeight, 0);
			for (int y = 0; y < pic.mHeight; ++y)
			{
				const uint8_t* line = &pic.mPixels[(size_t)(y * pic.mWidth)];
				int left = 0, right = pic.mWidth;
				while (left < right && line[left] == 0)
					++left;
				while (right > left && line[right - 1] == 0)
					--right;
				pic.mLeft[y] = (int16_t)left;
				pic.mRight[y] = (int16_t)right;
			}
		}

		void Ring::makeStage()
		{
			// For the sky, which of its colors; for the ball, where on it: it only has to be turned then
			mStage.assign((size_t)(WIDTH * STAGE_HEIGHT), 0);
			for (int y = 0; y < STAGE_HEIGHT; ++y)
			{
				for (int x = 0; x < WIDTH; ++x)
				{
					uint16_t& place = mStage[(size_t)(y * WIDTH + x)];
					// The camera is above the ball, at (0, CAMERA, 0); "forward" and "up" are how it's tilted
					const float sx = ((float)x + 0.5f - HORIZON_X) / ZOOM;
					const float sy = ((float)y + 0.5f - HORIZON_Y) / ZOOM;
					const float length = std::sqrt(1.0f + sx * sx + sy * sy);
					const float dx = sx / length;
					const float dy = (-HORIZON_COS - sy * HORIZON_SIN) / length;
					const float dz = (HORIZON_SIN - sy * HORIZON_COS) / length;
					const float half = -CAMERA * dy;
					const float inside = half * half - CAMERA * CAMERA + 1.0f;
					if (inside <= 0.0f)
					{
						place = (uint16_t)(STAGE_SKY | std::min(y / 26, 4));
						continue;
					}
					const float facing = std::sqrt(inside);			// 0 at the horizon
					const float distance = half - facing;
					const float across = std::asin(std::max(-1.0f, std::min(dx * distance, 1.0f))) / FIELD;
					const float along = std::atan2(dz * distance, CAMERA + dy * distance) / FIELD + 16.0f;
					const int light = (facing < 0.09f) ? 3 : (facing < 0.20f) ? 2 : (facing < 0.32f) ? 1 : 0;
					place = (uint16_t)((((int)std::floor(across) & 1) << 7) | ((int)(along * 64.0f) & 0x7f) | (light << 8));
				}
			}
		}

		void Ring::removeArm(Small& frame, const std::vector<uint8_t>& glovePixels, bool isLeft) const
		{
			// When they run, one arm hangs down, with a white glove. Here they wear boxing gloves, which get painted on their own, so that one has to go
			struct Arm { int mTop, mBottom, mAll, mGlove; };			// Rows from where the feet are minus 5; and how far in from the outer edge
			static const Arm ARMS[3] = { { -21, -3, 4, 9 }, { -11, 4, 2, 7 }, { -18, -3, 3, 10 } };
			const Arm& arm = ARMS[mCharacter];
			int edge = -1;
			const auto getIndex = [&](int across, int row) { return (size_t)((row + 48) * 80 + (isLeft ? (79 - across) : across)); };
			for (int row = arm.mTop; row < arm.mBottom; ++row)
			{
				for (int across = 0; across < 80; ++across)
				{
					if (frame.mPixels[getIndex(across, row)] != 0)
						edge = std::max(edge, across);
				}
			}
			for (int row = arm.mTop; row < arm.mBottom; ++row)
			{
				for (int across = std::max(edge - arm.mGlove, 0); across <= edge; ++across)
				{
					const size_t index = getIndex(across, row);
					if (across >= edge - arm.mAll || glovePixels[index] != 0)
						frame.mPixels[index] = 0;
				}
			}
		}

		void Ring::removeHands(Small& frame, const std::vector<uint8_t>& glovePixels, int firstSide, int lastSide) const
		{
			const int top = (mCharacter == 1) ? 38 : 12, bottom = (mCharacter == 1) ? 46 : 30;
			for (int row = top; row < bottom; ++row)
			{
				for (int side = firstSide; side <= lastSide; side += 2)
				{
					int across = (side < 0) ? 0 : 79;
					while (across >= 0 && across < 80 && frame.mPixels[(size_t)(row * 80 + across)] == 0)
						across -= side;
					for (int k = 0; k < 6 && across >= 0 && across < 80 && glovePixels[(size_t)(row * 80 + across)] != 0; ++k, across -= side)
						frame.mPixels[(size_t)(row * 80 + across)] = 0;
				}
			}
		}

		void Ring::makePlayer()
		{
			const PlayerArt& art = PLAYERS[mCharacter];
			const auto read16 = [&](uint32_t address)
			{
				uint8_t data[2] = { 0, 0 };
				if (nullptr != mReadRom)
					mReadRom(address, data, 2);
				return (int)data[0] << 8 | data[1];
			};
			uint32_t colors[64];
			for (int k = 0; k < 64; ++k)
			{
				const int value = read16((mCharacter == 2 && k >= 8 && k < 16) ? (KNUCKLES_PALETTE + (k - 8) * 2) : (PLAYER_PALETTE + k * 2));
				colors[k] = toPixel((uint32_t)((value & 14) * 18) << 16 | (uint32_t)(((value >> 4) & 14) * 18) << 8 | (uint32_t)(((value >> 8) & 14) * 18));
			}
			bool isGlove[64] = { false };
			for (int k = 0; k < 64; ++k)
			{
				const int value = read16((mCharacter == 2 && k >= 8 && k < 16) ? (KNUCKLES_PALETTE + (k - 8) * 2) : (PLAYER_PALETTE + k * 2));
				isGlove[k] = ((value & 14) >= 6 && std::abs((value & 14) - ((value >> 4) & 14)) <= 2);		// White and its shades
			}
			if (mHasColors)
			{
				for (int k = 0; k < 16; ++k)
					colors[art.mPaletteLine * 16 + k] = toPixel(mPlayerColors[k]);
			}
			const int numFrames = (mCharacter == 1) ? 11 + NUM_TAILS : 11;
			for (int number = 1; number <= numFrames; ++number)
			{
				const bool isTails = (number > 11);
				const int index = isTails ? (number - 11) : number;
				const PlayerArt& art = isTails ? TAILS : PLAYERS[mCharacter];
				Small& frame = isTails ? mTails[index - 1] : mFrames[index];
				frame.mWidth = 80;
				frame.mHeight = 80;
				frame.mOriginX = 40;
				frame.mOriginY = 53;				// Where the feet are, 5 below their middle
				frame.mPixels.assign(80 * 80, 0);
				std::vector<uint8_t> glovePixels(80 * 80, 0);
				const uint32_t loads = art.mLoads + (uint32_t)(int16_t)read16(art.mLoads + index * 2);
				const uint32_t mapping = art.mMappings + (uint32_t)(int16_t)read16(art.mMappings + index * 2);
				std::vector<uint8_t> tiles;
				const int numLoads = read16(loads);
				if (numLoads > 16)
					continue;
				for (int k = 0; k < numLoads; ++k)
				{
					const int load = read16(loads + 2 + k * 2);
					const size_t size = (size_t)((load >> 12) + 1) * 32;
					tiles.resize(tiles.size() + size);
					if (nullptr == mReadRom || !mReadRom(art.mArt + (uint32_t)(load & 0xfff) * 32, &tiles[tiles.size() - size], size))
						break;
				}
				const int numParts = read16(mapping);
				if (numParts > 16)
					continue;
				for (int k = numParts - 1; k >= 0; --k)
				{
					const uint32_t part = mapping + 2 + k * 6;
					const int first = read16(part);
					const int top = (int)(int8_t)(first >> 8) + 48;
					const int width = ((first >> 2) & 3) + 1, height = (first & 3) + 1;
					const int attributes = read16(part + 2);
					const int left = (int)(int16_t)read16(part + 4) + 40;
					for (int y = 0; y < height * 8; ++y)
					{
						for (int x = 0; x < width * 8; ++x)
						{
							const size_t address = (size_t)((attributes & 0x7ff) + (x / 8) * height + y / 8) * 32 + (size_t)((y & 7) * 4 + (x & 7) / 2);
							if (address >= tiles.size())
								continue;
							const int color = ((x & 1) == 0) ? (tiles[address] >> 4) : (tiles[address] & 15);
							const int px = left + ((attributes & 0x0800) ? (width * 8 - 1 - x) : x);
							const int py = top + ((attributes & 0x1000) ? (height * 8 - 1 - y) : y);
							if (color != 0 && px >= 0 && px < 80 && py >= 0 && py < 80)
							{
								const int colorIndex = ((art.mPaletteLine + (attributes >> 13)) & 3) * 16 + color;
								frame.mPixels[(size_t)(py * 80 + px)] = colors[colorIndex];
								glovePixels[(size_t)(py * 80 + px)] = isGlove[colorIndex] ? 1 : 0;
							}
						}
					}
				}
				if (isTails)
					continue;
				if (mCharacter == 2 && (index == 5 || index == 8))
					mFrames[(index == 5) ? 13 : 14] = frame;
				if (index == 5 || index == 8)
					removeArm(frame, glovePixels, index == 8);
				if (index <= 2 && mCharacter != 0)
				{
					// The same for the hands at their sides when they stand there. Knuckles needs no gloves, he's Knuckles: his only go when they're drawn somewhere else
					if (mCharacter == 1)
						removeHands(frame, glovePixels, -1, 1);
					else
					{
						Small& other = mFrames[(index == 1) ? 0 : 12];
						other = frame;
						removeHands(other, glovePixels, (index == 1) ? -1 : 1, 1);
					}
				}
				if (index == 1 && mCharacter != 2)
					mFrames[0] = frame;
				if (index == 2 && mCharacter != 2)
					mFrames[12] = frame;
			}
		}


		void Ring::addSpark(Spark kind, float x, float y, float speedX, float speedY, float fall, int life, float size, uint32_t color)
		{
			if (mParticles.size() >= 150)
				return;
			Particle particle;
			particle.mKind = kind;
			particle.mX = x;
			particle.mY = y;
			particle.mSpeedX = speedX;
			particle.mSpeedY = speedY;
			particle.mFall = fall;
			particle.mAge = 0;
			particle.mLife = life;
			particle.mSize = size;
			particle.mColor = color;
			mParticles.push_back(particle);
		}

		void Ring::addDust(float x, float y, float width, int count, float size)
		{
			// Rolls out to both sides, low and wide at the ends, higher in the middle
			for (int k = 0; k < count; ++k)
			{
				const float place = ((float)k + (float)random(100) * 0.01f) * 2.0f / (float)count - 1.0f;		// -1 to 1
				const float middle = 1.0f - std::fabs(place);
				const float grain = 0.55f + (float)random(100) * 0.007f;
				addSpark(Spark::DUST, x + place * width * 0.7f, y + (float)random(5), place * width * (0.08f + (float)random(100) * 0.0006f), -0.35f - middle * 0.9f - (float)random(100) * 0.005f, 0.012f, 20 + (int)random(16), size * grain * (0.75f + middle * 0.45f), random(60));
			}
		}

		void Ring::shake(float strength)
		{
			mShake = std::max(mShake, strength);
		}

		void Ring::showWord(int pic, int ticks, int x, int y)
		{
			mWord = pic;
			mWordTicks = ticks;
			mWordX = x;
			mWordY = y;
		}

		void Ring::onEvent(const Event& event, const Match& match)
		{
			const auto burst = [&](float x, float y, int count, float speed, Spark kind, float fall, int life, float size)
			{
				for (int k = 0; k < count; ++k)
				{
					const float angle = ((float)k + (float)random(100) * 0.01f) * 2.0f * PI / (float)count;
					const float way = speed * (0.5f + (float)random(100) * 0.007f);
					addSpark(kind, x, y, std::cos(angle) * way, std::sin(angle) * way, fall, life + (int)random(10), size, random(6));
				}
			};
			// What flies when somebody gets a glove in the face: streaks first, then drops and little stars, and most of it goes where the punch went
			const auto smash = [&](float x, float y, float side, int strength)
			{
				for (int k = 0; k < 4 + strength * 2; ++k)
				{
					const float angle = ((float)k + (float)random(100) * 0.008f) * 2.0f * PI / (float)(4 + strength * 2);
					const float way = 4.5f + 1.3f * (float)strength + (float)random(100) * 0.02f;
					addSpark(Spark::STREAK, x + std::cos(angle) * (18.0f + 8.0f * (float)strength), y + std::sin(angle) * (16.0f + 7.0f * (float)strength), std::cos(angle) * way, std::sin(angle) * way * 0.85f, 0.0f, 7 + strength * 2, 2.0f + 0.5f * (float)strength);
				}
				// A drop or two when it was a good one, and that's enough
				for (int k = 0; k < strength - 1; ++k)
				{
					const float speedX = side * (0.8f + (float)random(100) * 0.02f * (float)(1 + strength)) + ((float)random(100) - 50.0f) * 0.045f;
					addSpark(Spark::SWEAT, x + speedX * 3.0f, y - 8.0f - (float)random(14), speedX, -1.2f - (float)random(100) * 0.014f * (float)(2 + strength), 0.17f, 60, 3.1f + (float)random(100) * 0.010f);
				}
				for (int k = 0; k < strength; ++k)
				{
					const float angle = -PI * (0.12f + 0.76f * ((float)k + (float)random(100) * 0.01f) / (float)strength);
					const float way = 2.2f + 0.7f * (float)strength + (float)random(100) * 0.01f;
					addSpark(Spark::STARLET, x, y, std::cos(angle) * way, std::sin(angle) * way, 0.11f, 26 + (int)random(12), 5.5f + (float)random(100) * 0.025f + (float)strength, random(6));
				}
			};
			const float hitX = mLook.mX + (float)event.mSide * 16.0f;
			switch (event.mType)
			{
				case Event::Type::BELL:
					showWord(W_FIGHT, 50, 200, 150);
					break;
				case Event::Type::GLINT:
				{
					// On his glove: now would be a really good moment
					const bool isHook = (match.getStrike().mHit == Hit::HOOK);
					addSpark(Spark::GLINT, mLook.mX + (float)event.mSide * (isHook ? 138.0f : 112.0f), isHook ? 104.0f : 38.0f, 0.0f, 0.0f, 0.0f, 15, 17.0f);
					break;
				}
				case Event::Type::HIT:
				{
					const bool isHard = match.isHurtHard();
					const float y = match.isHurtHigh() ? 84.0f : 140.0f;
					addSpark(Spark::STAR, hitX, y, 0.0f, 0.0f, 0.0f, isHard ? 14 : 8, isHard ? 42.0f : 24.0f);
					smash(hitX, y, -(float)event.mSide, isHard ? 3 : 1);
					addSpark(Spark::SHOCK, hitX, y, 0.0f, 0.0f, 0.0f, isHard ? 14 : 9, isHard ? 84.0f : 34.0f);
					shake(isHard ? 11.0f : 4.0f);
					mStop = isHard ? 11 : 4;
					mHitClock = 0;
					// Each one in a row is worth a bit more noise
					mCombo = (mComboTicks > 0) ? (mCombo + 1) : 1;
					mComboTicks = 90;
					mFocus = 5;
					impact(hitX, y, 0, isHard ? 8 : 0, isHard ? 0.14f : (0.035f + 0.006f * (float)std::min(mCombo, 6)));
					break;
				}
				case Event::Type::COUNTER:
					showWord(W_COUNTER, 40, 200, 46);
					mFlash = 0.5f;
					break;
				case Event::Type::RING:
					addSpark(Spark::RING, mLook.mX, 90.0f, -3.0f, -3.4f, 0.14f, 40, 9.0f);
					break;
				case Event::Type::SWAY:
					addDust(200.0f - (float)event.mSide * 30.0f, 206.0f, 24.0f, 7, 8.0f);
					break;
				case Event::Type::GUARDED:
					addSpark(Spark::SHOCK, hitX, match.isPunchHigh() ? 92.0f : 142.0f, 0.0f, 0.0f, 0.0f, 9, 18.0f);
					burst(hitX, match.isPunchHigh() ? 92.0f : 142.0f, 4, 2.0f, Spark::DUST, 0.05f, 12, 3.0f);
					break;
				case Event::Type::LAND:
					shake(14.0f);
					mStop = 5;
					addDust(200.0f, 222.0f, 80.0f, 22, 13.0f);
					impact(200.0f, 200.0f, 1, 0, 0.07f);
					mCracks = 0;
					mCracksX = 200.0f;
					mCracksY = 212.0f;
					mCracksSize = 150.0f;
					break;
				case Event::Type::PLAYER_HIT:
					shake(13.0f);
					mFlash = 0.5f;
					mStop = 10;
					mCombo = mComboTicks = 0;
					impact(mPlayerX, 204.0f, 1, 7, 0.12f);
					addSpark(Spark::SHOCK, mPlayerX, 204.0f, 0.0f, 0.0f, 0.0f, 14, 70.0f);
					addSpark(Spark::STAR, mPlayerX, 204.0f, 0.0f, 0.0f, 0.0f, 13, 46.0f);
					if (match.getStrike().mHit == Hit::BALL || match.getStrike().mHit == Hit::POUND)
					{
						mCracks = 0;
						mCracksX = mPlayerX;
						mCracksY = 220.0f;
						mCracksSize = match.isLastBall() ? 190.0f : 110.0f;
					}
					burst(mPlayerX, 204.0f, 8, 4.0f, Spark::RING, 0.16f, 34, 6.0f);
					break;
				case Event::Type::PLAYER_BLOCKED:
					shake(6.0f);
					mStop = 5;
					impact(mPlayerX, 196.0f, 2, 0, 0.05f);
					addSpark(Spark::SHOCK, mPlayerX, 196.0f, 0.0f, 0.0f, 0.0f, 10, 26.0f);
					burst(mPlayerX, 200.0f, 6, 2.5f, Spark::DUST, 0.05f, 16, 4.0f);
					break;
				case Event::Type::BALL_BACK:
					showWord(W_BACK, 40, 200, 46);
				{
					// Right back where it came from. And the big one is really, really heavy
					const bool isBig = match.isLastBall();
					const float x = isBig ? mBallX : (200.0f + (float)match.getPunchSide() * 15.0f), y = isBig ? 160.0f : 142.0f;
					shake(isBig ? 16.0f : 8.0f);
					mStop = isBig ? 15 : 8;
					mFlash = isBig ? 0.0f : 0.3f;
					impact(x, y, isBig ? 3 : 2, isBig ? 15 : 6, isBig ? 0.20f : 0.10f);
					addSpark(Spark::STAR, x, y, 0.0f, 0.0f, 0.0f, isBig ? 16 : 10, isBig ? 74.0f : 40.0f);
					addSpark(Spark::SHOCK, x, y, 0.0f, 0.0f, 0.0f, isBig ? 20 : 12, isBig ? 150.0f : 66.0f);
					smash(x, y, 1.0f, isBig ? 3 : 1);
					if (isBig)
						smash(x, y, -1.0f, 3);
				}
					break;
				case Event::Type::RING_PUNCH:
					burst(mPlayerX, 212.0f, 10, -2.6f, Spark::GLINT, 0.0f, 10, 5.0f);
					break;
				case Event::Type::HEALED:
					mGreen = 40;
					burst(200.0f, 120.0f, 10, 2.2f, Spark::PUFF, -0.03f, 22, 8.0f);
					break;
				case Event::Type::DOWN:
					shake(14.0f);
					mStop = 24;
					mFlash = 0.0f;
					impact(mImpactX, mImpactY, 3, 16, 0.20f);
					mZoom = 40;
					break;
				case Event::Type::COUNT:
					showWord(D0 + std::min(event.mValue % 10, 9), 40, 200, 74);
					break;
				case Event::Type::LAST_PUNCH:
					mStop = 24;
					mFlash = 1.0f;
					shake(10.0f);
					break;
				case Event::Type::ULTIMATE:
					mStop = 20;
					mFlash = 1.0f;
					shake(14.0f);
					smash(200.0f, 150.0f, 1.0f, 2);
					smash(200.0f, 150.0f, -1.0f, 1);
					break;
				case Event::Type::RAGE:
					mStomp = 100;
					break;
				case Event::Type::STOMP:
				{
					mStomp = 0;
					++mStomps;
					const float side = (mStomps & 1) ? 1.0f : -1.0f;
					shake(4.0f + (float)event.mValue * 0.035f);
					addDust(200.0f + side * 46.0f, 204.0f, 20.0f, 9, 8.0f + (float)event.mValue * 0.03f);
					// The whistle blows
					for (int ear = -1; ear <= 1; ear += 2)
						for (int k = 0; k < 3; ++k)
							addSpark(Spark::STEAM, mLook.mX + (float)ear * 36.0f, mLook.mY - 128.0f, (float)ear * (4.2f + (float)k * 1.3f), -1.7f - (float)k * 0.5f, -0.02f, 24 + k * 5, 10.0f + (float)k, random(60));
					break;
				}
				case Event::Type::FULL:
					mFlash = 0.3f;
					break;
				case Event::Type::PASSED:
					for (int k = 0; k < 6; ++k)
						addSpark(Spark::GLINT, getPipX(event.mValue - 1) + (float)random(13) - 6.0f, 46.0f + (float)random(9) - 4.0f, 0.0f, 0.3f, 0.0f, 14, 5.0f);
					break;
				case Event::Type::VOLLEY:
					shake(12.0f);
					mFlash = 0.5f;
					mStop = 9;
					impact(200.0f, 92.0f, 0, 7, 0.12f);
					smash(200.0f, 92.0f, 1.0f, 2);
					addSpark(Spark::SHOCK, 200.0f, 92.0f, 0.0f, 0.0f, 0.0f, 14, 90.0f);
					addSpark(Spark::STAR, 200.0f, 92.0f, 0.0f, 0.0f, 0.0f, 12, 54.0f);
					break;
				case Event::Type::PUSH:
					shake(1.5f);
					if (match.getPhase() == Phase::LAST_PUNCH)
						smash(200.0f + (float)random(30) - 15.0f, 150.0f, (random(2) != 0) ? 1.0f : -1.0f, 0);
					break;
				case Event::Type::KNOCKOUT:
					mStop = 34;
					mFlash = 0.0f;
					mZoom = 60;
					shake(16.0f);
					addSpark(Spark::STAR, 200.0f, 92.0f, 0.0f, 0.0f, 0.0f, 20, 90.0f);
					smash(200.0f, 92.0f, 1.0f, 3);
					smash(200.0f, 92.0f, -1.0f, 3);
					addSpark(Spark::SHOCK, 200.0f, 92.0f, 0.0f, 0.0f, 0.0f, 18, 120.0f);
					impact(200.0f, 92.0f, 3, 28, 0.26f);
					break;
				case Event::Type::PLAYER_DOWN:
					mStop = 16;
					shake(6.0f);
					break;
				case Event::Type::SAVED:
					showWord(W_BELL, 120, 200, 104);
					break;
				default:
					break;
			}
		}

		void Ring::step(const Match& match)
		{
			++mClock;
			mStop = std::max(mStop - 1, 0);
			mZoom = std::max(mZoom - 1, 0);
			mGreen = std::max(mGreen - 1, 0);
			mFlash = std::max(mFlash - 0.07f, 0.0f);
			mShake = (mShake < 0.4f) ? 0.0f : (mShake * 0.88f);
			if (mWordTicks > 0)
				--mWordTicks;
			stepFlair(match);
			const Phase phase = match.getPhase();
			const float speed = (phase == Phase::LAST_PUNCH || phase == Phase::ULTIMATE || match.isUltimate()) ? (2.4f + (float)match.getPassed() * 0.15f) : (phase == Phase::FIGHT) ? (0.9f + (float)match.getRound() * 0.35f) : 0.6f;
			mRoll += speed;
			if (mStop > 0)
				return;								// Everybody holds their breath, only the picture goes on shaking
			++mHitClock;
			{
				const bool isAside = (phase == Phase::FIGHT && match.getBoxer() == Boxer::SWAY && match.getBoxerLength() - match.getBoxerTicks() > 7);
				mAside += ((isAside ? 58.0f * (float)match.getSwaySide() : 0.0f) - mAside) * (isAside ? 0.34f : 0.24f);
			}
			mSway += 0.045f;
			++mStomp;
			++mCracks;
			mComboTicks = std::max(mComboTicks - 1, 0);
			if (match.isLastBall())
				mSky = std::min(mSky + 0.016f, 1.0f);
			else if (phase != Phase::KNOCKOUT)
				mSky = std::max(mSky - 0.05f, 0.0f);
			const float shownHis = 100.0f * (float)match.getHisHealth() / (float)match.getHisMaxHealth();
			mShownHis += limit(shownHis - mShownHis, -0.7f, 1.6f);
			mShownHealth += limit((float)match.getHealth() - mShownHealth, -0.9f, 1.6f);

			for (Particle& particle : mParticles)
			{
				++particle.mAge;
				particle.mX += particle.mSpeedX;
				particle.mY += particle.mSpeedY;
				particle.mSpeedY += particle.mFall;
				if (particle.mKind == Spark::STREAK)
				{
					particle.mSpeedX *= 0.88f;
					particle.mSpeedY *= 0.88f;
				}
				else if (particle.mKind == Spark::SWEAT && particle.mY > 190.0f + (particle.mSize - 3.1f) * 14.0f && particle.mSpeedY > 0.0f)
				{
					// Splash!
					particle.mKind = Spark::SPLASH;
					particle.mAge = 0;
					particle.mLife = 9;
					particle.mSpeedX = particle.mSpeedY = particle.mFall = 0.0f;
				}
				if (particle.mKind == Spark::PUFF && particle.mY > 214.0f)
				{
					particle.mY = 214.0f;
					particle.mSpeedY = -0.35f - (float)random(100) * 0.004f;
					particle.mSpeedX *= 0.75f;
				}
				else if (particle.mKind == Spark::PUFF && particle.mSpeedY < 0.0f)
					particle.mSpeedX *= 0.95f;
				else if (particle.mKind == Spark::DUST)
				{
					// Fast out, and then it hangs there
					particle.mSpeedX *= 0.89f;
					particle.mSpeedY *= 0.95f;
				}
				else if (particle.mKind == Spark::STEAM)
					particle.mSpeedX *= 0.93f;
			}
			mParticles.erase(std::remove_if(mParticles.begin(), mParticles.end(), [](const Particle& particle)  { return particle.mAge >= particle.mLife; }), mParticles.end());
			if (phase == Phase::WON)
				stepWin(match);
			else if (phase != Phase::KNOCKOUT)
				mEggHit = 0;
			if (match.isLastBall() && match.getBoxer() == Boxer::SWING && match.isBallReturned())
			{
				// On fire
				for (int k = 0; k < 3; ++k)
					addSpark((k == 0) ? Spark::STEAM : Spark::STREAK, mBallX + (float)random(60) - 30.0f, mBallY + (float)random(50) - 10.0f, (float)random(100) * 0.02f - 1.0f, 2.0f + (float)random(100) * 0.02f, 0.0f, 14, (k == 0) ? 6.0f : 2.4f);
			}
			if (match.getRage() > 6 && mClock % 2 == 0)
			{
				// Out of both ears, as from a kettle
				const float force = std::min((float)match.getRage() / 60.0f, 1.0f);
				for (int ear = -1; ear <= 1; ear += 2)
					addSpark(Spark::STEAM, mLook.mX + (float)ear * 36.0f, mLook.mY - 128.0f, (float)ear * (2.2f + force * 2.6f + (float)random(100) * 0.012f), -0.8f - force * 1.0f - (float)random(100) * 0.006f, -0.02f, 20 + (int)random(10), 5.0f + force * 5.0f + (float)random(3), random(60));
			}
			// Steam, when he's about to lose it
			if ((phase == Phase::LAST_PUNCH || phase == Phase::ULTIMATE || (phase == Phase::FIGHT && match.getRound() == NUM_ROUNDS - 1 && !match.isShort() && match.getHisHealth() * 2 < match.getHisMaxHealth())) && mClock % 9 == 0 && mLook.mIsShown && mPan < 1.0f)
			{
				const float side = (random(2) != 0) ? 1.0f : -1.0f;
				addSpark(Spark::STEAM, mLook.mX + side * 36.0f, mLook.mY - 130.0f, side * 2.6f, -1.3f, -0.02f, 26, 8.0f, random(60));
			}
			if (phase == Phase::FIGHT && match.getStrike().mHit == Hit::BREATH && match.getNumStrikes() > 0
				&& match.getBoxer() == Boxer::WIND && mClock % 7 == 0 && match.getBoxerTicks() > 12 && match.getBoxerLength() - match.getBoxerTicks() > 8)
				addSpark(Spark::PUFF, mLook.mX + (float)match.getStrike().mSide * 26.0f, 92.0f, (float)match.getStrike().mSide * 0.8f + (float)random(100) * 0.01f - 0.5f, -0.9f, -0.01f, 26, 7.0f + (float)random(3));
			if (phase == Phase::FIGHT && match.getStrike().mHit == Hit::BREATH && match.getNumStrikes() > 0
				&& ((match.getBoxer() == Boxer::WIND && match.getBoxerLength() - match.getBoxerTicks() <= 8) || (match.getBoxer() == Boxer::SWING && match.getBoxerTicks() < 12)))
			{
				// It comes out fast, hits the floor and rolls over half of the ring
				const float side = (float)match.getStrike().mSide;
				for (int k = 0; k < 3; ++k)
					addSpark(Spark::PUFF, mLook.mX + side * 22.0f, 98.0f + (float)random(6), side * (1.2f + (float)random(100) * 0.066f), 5.6f + (float)random(100) * 0.03f, 0.0f, 38 + (int)random(22), 9.0f + (float)random(14), random(60));
				shake(4.0f);
			}
			makeLook(match);
			if (isIntro(match))
				stepIntro(match);
		}


		void Ring::makeLook(const Match& match)
		{
			Look look;
			const int t = match.getBoxerTicks();
			const int length = match.getBoxerLength();
			const int left = length - t;
			const int beat = mClock / 9;
			const Phase phase = match.getPhase();
			const int pt = match.getPhaseTicks() - (isIntro(match) ? INTRO_DROP : 0);
			const float sway = std::sin(mSway) * 15.0f;
			mBallSize = 0.0f;

			const auto stand = [&](int first, int second, int ticks)  { look.mPic = ((mClock / ticks) & 1) ? second : first; };
			switch (phase)
			{
				case Phase::ENTRANCE:
				{
					// From above, and hard
					if (pt < 50)
					{
						look.mPic = AIR;
						look.mY = FLOOR_Y - 300.0f + 300.0f * (float)(pt * pt) / 2500.0f;
						look.mShadow = 0.3f + 0.7f * (float)pt / 50.0f;
					}
					else if (pt < 74)
					{
						look.mPic = CROUCH;
						look.mScaleY = mix(0.82f, 1.0f, (float)(pt - 50) / 16.0f);
						look.mScaleX = mix(1.12f, 1.0f, (float)(pt - 50) / 16.0f);
						if (pt == 51)
						{
							shake(12.0f);
							addDust(200.0f, 206.0f, 74.0f, 20, 12.0f);
						}
					}
					else if (pt < 140)
					{
						stand(CHAMP, TAUNT, 16);
						look.mFlip = ((mClock / 32) & 1) != 0;
						look.mY -= std::fabs(std::sin((float)pt * 0.2f)) * 6.0f;
					}
					else
						stand(LAUGH0, LAUGH1, 7);
					break;
				}

				case Phase::ROUND:
					if (pt < 62)
						stand(TAUNT, LAUGH1, 11);
					else
						stand(GUARD0, GUARD1, 9);
					look.mY -= std::fabs(std::sin((float)pt * 0.17f)) * 3.0f;
					break;

				case Phase::HE_IS_DOWN:
				{
					const int up = 70 + (7 + match.getRound()) * COUNT_TICKS;
					if (match.getRage() > 0)
					{
						const int rage = match.getRage();
						const float shiver = (rage & 1) ? 2.0f : -2.0f;
						if (mStomps == 0 || rage < 12 || mStomp > 20)
						{
							// Something's boiling
							const float grow = ease((float)rage / 12.0f);
							look.mPic = CROUCH;
							look.mX += shiver * grow;
							look.mScaleY = 1.0f - 0.07f * grow;
						}
						else
						{
							const bool isDown = (mStomp < ((rage < 62) ? 5 : 3));
							look.mPic = isDown ? STOMP1 : STOMP0;
							look.mFlip = (((mStomps + (isDown ? 0 : 1)) & 1) == 0);
							look.mX += shiver * 0.6f;
							if (isDown)
								look.mScaleY = 0.95f + 0.01f * (float)mStomp;
							else
								look.mY -= 5.0f;
						}
						break;
					}
					if (pt < 26)
					{
						look.mPic = FALL;
						look.mY -= std::sin((float)pt / 26.0f * PI) * 30.0f;
						look.mScaleX = look.mScaleY = mix(1.0f, 0.95f, (float)pt / 26.0f);
					}
					else if (pt < up)
					{
						look.mPic = DOWN;
						const float since = (float)(pt - 26);
						if (pt == 27)
						{
							shake(13.0f);
							addDust(200.0f, 204.0f, 88.0f, 24, 13.0f);
						}
						look.mY -= std::max(0.0f, std::sin(since * 0.16f) * 14.0f * std::exp(-since * 0.07f));
						look.mScaleX = look.mScaleY = 0.95f;
						// He's trying
						if (match.getCount() >= 4)
							look.mX += std::sin((float)pt * 0.9f) * (float)(match.getCount() - 3) * 0.7f;
					}
					else if (pt < up + 42)
					{
						look.mPic = RISE;
						look.mX += std::sin((float)pt * 1.3f) * 2.0f;
						look.mScaleY = mix(0.86f, 1.0f, (float)(pt - up) / 42.0f);
					}
					else
					{
						stand(CHAMP, LAUGH1, 8);
						if (pt == up + 43)
							shake(6.0f);
					}
					break;
				}

				case Phase::PLAYER_DOWN:
				case Phase::LOST:
					if ((pt / 90) & 1)
						stand(LAUGH0, LAUGH1, 7);
					else
					{
						stand(CHAMP, TAUNT, 14);
						look.mY -= std::fabs(std::sin((float)pt * 0.16f)) * 10.0f;
					}
					break;

				case Phase::LAST_PUNCH:
				{
					look.mPic = (pt < 46) ? ((mClock / 4) & 1 ? LAUGH1 : DIZZY1) : MEGA;
					look.mX += std::sin((float)pt * 1.7f) * ((pt < 46) ? 3.0f : 2.0f);
					look.mY -= 2.0f;
					if (pt > 46)
						look.mScaleX = look.mScaleY = 1.0f + 0.05f * std::sin((float)pt * 0.3f);
					break;
				}

				case Phase::ULTIMATE:
				{
					// Can't believe it, doesn't want to believe it, and then: everything at once
					if (pt < 56)
					{
						look.mPic = ((pt / 9) & 1) ? DIZZY0 : DIZZY1;
						look.mX += std::sin((float)pt * 0.5f) * 5.0f;
					}
					else if (pt < 110)
					{
						const float grow = ease((float)(pt - 56) / 54.0f);
						look.mPic = CROUCH;
						look.mX += ((pt & 1) ? 2.5f : -2.5f) * grow;
						look.mScaleX = 1.0f + 0.08f * grow;
						look.mScaleY = 1.0f - 0.10f * grow;
					}
					else
					{
						const float out = ease((float)(pt - 110) / 8.0f);
						look.mPic = ((pt / 5) & 1) ? CHAMP : TAUNT;
						look.mScaleX = look.mScaleY = 1.0f + 0.16f * out + 0.02f * std::sin((float)pt * 0.8f);
						look.mY += 6.0f * out;
						if (pt == 110)
						{
							mFlash = 0.8f;
							shake(16.0f);
						}
						if (pt < 150 && (pt % 5) == 0)
						{
							shake(5.0f);
							addDust(200.0f, 206.0f, 60.0f, 6, 11.0f);
						}
					}
					break;
				}

				case Phase::KNOCKOUT:
				{
					// Up, up, and away. And there's that thing that came to watch...
					look.mPic = KO;
					const float way = ease((float)pt / (float)KNOCKOUT_CRASH);
					look.mX = 200.0f + 70.0f * std::sin(way * PI);
					look.mY = mix(mix(FLOOR_Y, 150.0f, mSky), 126.0f, way) - 30.0f * std::sin(way * PI);
					look.mScaleX = look.mScaleY = mix(mix(1.0f, 0.52f, mSky), 0.10f, way);
					look.mFlip = ((pt / 6) & 1) != 0 && pt > 12;
					look.mShadow = 0.0f;
					look.mIsShown = (pt < KNOCKOUT_CRASH);
					if (pt > 14 && pt < KNOCKOUT_CRASH && mClock % 2 == 0)
						addSpark(Spark::STEAM, look.mX + (float)random(20) - 10.0f, look.mY - 40.0f * look.mScaleY, 0.0f, 0.8f, 0.0f, 20, 9.0f * look.mScaleY + 2.0f);
					if (pt >= KNOCKOUT_CRASH && mEggHit == 0)
					{
						// BOOM
						mEggHit = 1;
						mStop = 12;
						mFlash = 1.0f;
						mParticles.clear();
						shake(20.0f);
						impact(200.0f, 112.0f, 3, 0, 0.24f);
						addSpark(Spark::STAR, 200.0f, 112.0f, 0.0f, 0.0f, 0.0f, 22, 100.0f);
						addSpark(Spark::SHOCK, 200.0f, 112.0f, 0.0f, 0.0f, 0.0f, 26, 170.0f);
						for (int k = 0; k < 26; ++k)
						{
							const float angle = (float)k * 2.0f * PI / 26.0f, speed = 2.5f + (float)random(100) * 0.03f;
							addSpark((k % 3 == 0) ? Spark::STEAM : (k % 3 == 1) ? Spark::STREAK : Spark::STARLET, 200.0f, 112.0f, std::cos(angle) * speed, std::sin(angle) * speed, 0.04f, 34 + (int)random(20), (k % 3 == 0) ? 9.0f : 5.0f, random(6));
						}
						showWord(W_KO, 74, 200, 196);
					}
					else if (mEggHit > 0)
					{
						++mEggHit;
						if (pt < 190 && mEggHit % 8 == 0)
						{
							const float x = 130.0f + (float)random(140), y = 50.0f + (float)random(110);
							addSpark(Spark::STAR, x, y, 0.0f, 0.0f, 0.0f, 10, 12.0f + (float)random(14));
							addSpark(Spark::STEAM, 200.0f, 110.0f, (float)random(100) * 0.02f - 1.0f, -1.6f, -0.02f, 40, 8.0f, random(60));
						}
					}
					break;
				}

				case Phase::WON:
					look.mIsShown = false;
					break;

				case Phase::BELL:
					stand(CHAMP, LAUGH1, 12);
					break;

				case Phase::FIGHT:
				{
					const Strike& strike = match.getStrike();
					const float side = (float)strike.mSide;
					look.mX += sway + mAside * 0.45f;
					look.mLean = mAside * 0.0062f;
					switch (match.getBoxer())
					{
						case Boxer::GUARD:
							stand(match.isGuardLow() ? LOW0 : GUARD0, match.isGuardLow() ? LOW1 : GUARD1, 9);
							look.mFlip = ((beat / 4) & 1) != 0;
							look.mY -= std::fabs(std::sin((float)mClock * 0.17f)) * 4.0f;
							if (match.getPlayer() == Player::HURT)
								stand(LAUGH0, LAUGH1, 6);
							break;

						case Boxer::WIND:
							look.mFlip = (strike.mSide < 0);
							look.mX = mix(look.mX, 200.0f, (float)t / 16.0f);
							switch (strike.mHit)
							{
								case Hit::STRAIGHT:
									look.mPic = (left <= 4) ? PUNCH0 : (t < 4) ? GUARD1 : WIND;
									look.mX += (left > 4) ? side * ease((float)t / 14.0f) * 10.0f : 0.0f;
									// Pretends. Twice, if he feels like it
									if (match.getMove() == Move::FEINT && left > 30 && t > 16 && ((t / 9) % 3) == 1)
										look.mPic = PUNCH0;
									break;
								case Hit::CHARGE:
									// The one that glows is the one that comes
									look.mPic = (left <= 4) ? PUNCH0 : WIND;
									look.mX += (left > 4) ? side * ease((float)t / 8.0f) * 12.0f + ((mClock & 1) ? 1.0f : -1.0f) : 0.0f;
									if (left > 8 && (t & 1) == 0)
									{
										const float angle = (float)random(628) * 0.01f;
										const float gloveX = look.mX + side * 112.0f;
										addSpark(Spark::GLINT, gloveX + std::cos(angle) * 46.0f, 36.0f + std::sin(angle) * 40.0f, -std::cos(angle) * 4.6f, -std::sin(angle) * 4.0f, 0.0f, 9, 5.0f);
									}
									break;
								case Hit::HOOK:
									look.mPic = (left <= 3) ? HOOK1 : (t < 4) ? GUARD1 : HOOK0;
									look.mX += (left > 3) ? side * ease((float)t / 14.0f) * 7.0f : 0.0f;
									break;
								case Hit::BUMP:
								{
									const float grow = ease((float)t / (float)(length - 10));
									look.mPic = (left <= 9) ? BUMP : PUFF;
									look.mScaleX = look.mScaleY = (left <= 9) ? mix(1.36f, 1.08f, (float)left / 9.0f) : 1.0f + 0.10f * grow;
									look.mY += (left <= 9) ? mix(24.0f, -16.0f, (float)left / 9.0f) : 0.0f;
									if (left > 9)
										look.mScaleX += std::sin((float)t * 0.7f) * 0.025f * grow;
									break;
								}
								case Hit::POUND:
								{
									const int jump = length * 30 / 100;
									if (t < jump)
									{
										look.mPic = CROUCH;
										look.mScaleY = 1.0f - 0.10f * ease((float)t / (float)jump);
									}
									else
									{
										look.mPic = (left < 14) ? SIT : AIR;
										const float up = (float)(t - jump);
										look.mY = (left < 14) ? mix(222.0f, -40.0f, (float)left / 14.0f) : (FLOOR_Y - up * 15.0f);
										look.mScaleX = look.mScaleY = (left < 14) ? 1.25f : 1.0f;
										look.mIsShown = (look.mY > -30.0f);
										look.mShadow = mix(0.25f, 1.25f, 1.0f - (float)left / (float)(length - jump));
										look.mX = 200.0f;
									}
									break;
								}
								case Hit::BREATH:
									look.mPic = (left <= 8) ? BREATH1 : BREATH0;
									if (left == 8)
										showWord(W_BURP, 46, 200 - strike.mSide * 104, 74);
									// He swells and swells
									look.mScaleX = (left <= 8) ? 1.06f : 1.0f + 0.16f * ease((float)t / (float)length) + std::sin((float)t * 0.55f) * 0.03f;
									look.mScaleY = (left <= 8) ? 1.0f : 1.0f + 0.05f * ease((float)t / (float)length) - std::sin((float)t * 0.55f) * 0.02f;
									look.mX += std::sin((float)t * 1.1f) * 1.5f;
									break;
								case Hit::BALL:
								{
									const int flight = 34;
									look.mPic = (left <= flight) ? THROW1 : THROW0;
									if (left <= flight)
									{
										const float way = 1.0f - (float)left / (float)flight;
										mBallX = mix(200.0f + side * 46.0f, 200.0f, way);
										mBallY = mix(128.0f, 196.0f, way * way) - std::sin(way * PI) * 34.0f;
										mBallSize = mix(0.35f, 1.15f, way * way);
									}
									else
									{
										mBallX = look.mX + side * 78.0f;
										mBallY = 40.0f + std::sin((float)t * 0.4f) * 2.0f;
										mBallSize = 0.5f;
									}
									break;
								}
								case Hit::SPIN:
								{
									static const int TURN[8] = { SPIN0, SPIN1, SPIN2, SPIN3, SPIN4, SPIN3, SPIN2, SPIN1 };
									const int step = (t / ((t < length / 2) ? 3 : 2)) & 7;
									look.mPic = TURN[step];
									look.mFlip = (step > 4);
									look.mX = 200.0f + side * 96.0f * std::sin(ease((float)t / (float)length) * PI * 0.94f);
									look.mY += 10.0f * ease((float)t / (float)length);
									look.mScaleX = look.mScaleY = mix(1.0f, 1.14f, (float)t / (float)length);
									break;
								}
								default:
									look.mPic = (left <= 4) ? PUNCH0 : (t < 12) ? GUARD0 : WIND;
									look.mX = 200.0f + side * 112.0f * ease((float)t / 12.0f);
									if (strike.mSide == 0)
										look.mFlip = ((match.getTicks() / 128) & 1) != 0;
									if (left <= 4)
										look.mX = mix(200.0f + side * 50.0f, look.mX, (float)left / 4.0f);
									break;
							}
							break;

						case Boxer::SWING:
							look.mFlip = (strike.mSide < 0);
							look.mX = 200.0f;
							switch (strike.mHit)
							{
								case Hit::STRAIGHT:
									look.mPic = (t < 11) ? PUNCH1 : PUNCH0;
									look.mScaleX = look.mScaleY = (t < 11) ? 1.07f : 1.0f;
									look.mX += side * 22.0f;
									break;
								case Hit::CHARGE:
									look.mPic = PUNCH0;			// The glove itself is painted on top, it comes straight at whoever stands there
									look.mScaleX = look.mScaleY = (t < 11) ? 1.06f : 1.0f;
									look.mX += side * 16.0f;
									break;
								case Hit::HOOK:
									look.mPic = (t < 3) ? HOOK1 : HOOK2;
									look.mScaleX = look.mScaleY = 1.05f;
									look.mX -= side * ease((float)t / 12.0f) * 14.0f;
									break;
								case Hit::BUMP:
									look.mPic = BUMP;
									look.mScaleX = look.mScaleY = mix(1.36f, 1.0f, (float)(t - 4) / 12.0f);
									look.mY += mix(24.0f, 0.0f, (float)(t - 4) / 12.0f);
									break;
								case Hit::POUND:
									look.mPic = SIT;
									look.mScaleX = mix(1.38f, 1.12f, (float)t / 10.0f);
									look.mScaleY = mix(0.98f, 1.12f, (float)t / 10.0f);
									look.mY = mix(222.0f, 212.0f, (float)t / 16.0f);
									break;
								case Hit::BREATH:
									look.mPic = BREATH1;
									look.mScaleX = 1.06f + ((t & 2) ? 0.02f : 0.0f);
									look.mY += (t & 2) ? 1.0f : 0.0f;
									break;
								case Hit::BALL:
									look.mPic = THROW1;
									if (match.isBallReturned())
									{
										const float way = (float)t / (float)length;
										mBallX = mix(mPlayerX, 200.0f, way);
										mBallY = mix(176.0f, 84.0f, way);
										mBallSize = mix(1.0f, 0.5f, way);
									}
									else if (match.getPlayer() != Player::HURT && t < 10)
									{
										mBallX = 200.0f;
										mBallY = 196.0f + (float)t * 9.0f;
										mBallSize = 1.15f + (float)t * 0.09f;
									}
									break;
								case Hit::SPIN:
								{
									static const int TURN[8] = { SPIN0, SPIN1, SPIN2, SPIN3, SPIN4, SPIN3, SPIN2, SPIN1 };
									look.mPic = TURN[(t / 2) & 7];
									look.mFlip = (((t / 2) & 7) > 4);
									look.mX = 200.0f - side * ease((float)t / 16.0f) * 40.0f;
									look.mScaleX = look.mScaleY = mix(1.16f, 1.02f, (float)t / 16.0f);
									look.mY += 10.0f * (1.0f - (float)t / 16.0f);
									break;
								}
								default:
									look.mPic = PUNCH1;
									look.mX = 200.0f + side * 46.0f;
									look.mScaleX = look.mScaleY = 1.06f;
									if (strike.mSide == 0)
										look.mFlip = ((match.getTicks() / 128) & 1) != 0;
									break;
							}
							break;

						case Boxer::OPEN:
							if (strike.mHit == Hit::POUND && t < 40 && match.getNumStrikes() > 0)
								look.mPic = SIT;
							else
							{
								look.mPic = ((t / 12) & 1) ? DIZZY1 : DIZZY0;
								look.mFlip = ((t / 24) & 1) != 0;
							}
							look.mX = 200.0f + std::sin((float)t * 0.13f) * 7.0f;
							if (t % 10 == 1)
							{
								const float angle = (float)t * 0.31f;
								addSpark(Spark::BIRD, look.mX + std::cos(angle) * 38.0f, 40.0f + std::sin(angle) * 8.0f, 0.0f, 0.0f, 0.0f, 24, 0.0f, (uint32_t)(t / 10));
							}
							break;

						case Boxer::HURT:
						{
							const float back = std::exp(-(float)t * 0.16f);
							look.mFlip = (match.getHurtSide() < 0);
							if (match.isHurtHard())
							{
								look.mPic = (t < 26) ? FACE1 : DIZZY0;
								look.mX = 200.0f - (float)match.getHurtSide() * 30.0f * back;
								look.mY -= 10.0f * std::sin(std::min((float)t / 20.0f, 1.0f) * PI);
							}
							else if (match.isHurtHigh())
							{
								look.mPic = (t < 9) ? FACE0 : DIZZY1;
								look.mX = 200.0f - (float)match.getHurtSide() * 18.0f * back;
							}
							else
							{
								look.mPic = (t < 9) ? BELLY0 : DIZZY1;
								look.mX = 200.0f - (float)match.getHurtSide() * 6.0f * back;
								look.mY -= 8.0f * back;
							}
							if (t < 5)
								look.mX += ((t & 1) ? 3.0f : -3.0f);
							{
								// There's a lot of him, and all of it wobbles
								const float wobble = std::exp(-(float)t * 0.15f) * std::cos((float)t * 0.8f) * (match.isHurtHard() ? 1.0f : 0.55f);
								look.mScaleX *= 1.0f + 0.15f * wobble;
								look.mScaleY *= 1.0f - 0.12f * wobble;
							}
							break;
						}

						case Boxer::SWAY:
							// Nobody thought he could do that
							look.mFlip = (match.getSwaySide() < 0);
							if (t < 12 || left < 8)
								look.mPic = match.isGuardLow() ? LOW1 : GUARD1;
							else
								stand(LAUGH0, LAUGH1, 5);
							look.mScaleY = 1.0f - 0.05f * std::exp(-(float)t * 0.15f);
							break;

						case Boxer::BLOCKED:
							look.mPic = match.isGuardLow() ? LOW1 : GUARD1;
							look.mY -= 3.0f * std::exp(-(float)t * 0.2f);
							look.mScaleX = 1.0f + 0.04f * std::exp(-(float)t * 0.25f);
							break;

						case Boxer::LAUGH:
							stand(LAUGH0, LAUGH1, 6);
							look.mX = mix(200.0f, look.mX, (float)t / 30.0f);
							look.mY -= ((t / 6) & 1) ? 4.0f : 0.0f;
							break;

						case Boxer::GARLIC:
							look.mX = mix(look.mX, 200.0f, (float)t / 16.0f);
							look.mPic = (t < 44) ? EAT : ((t / 7) & 1) ? CHEW : LAUGH0;
							look.mY -= (t >= 44 && ((t / 7) & 1)) ? 2.0f : 0.0f;
							break;

						case Boxer::STAGGER:
							// Shakes it off
							look.mPic = ((t / 4) & 1) ? FACE0 : GUARD1;
							look.mFlip = ((t / 8) & 1) != 0;
							break;
					}
					break;
				}
			}
			if (phase != Phase::FIGHT || (match.getBoxer() != Boxer::WIND || match.getStrike().mHit != Hit::POUND))
				look.mShadowX = look.mX;
			mPanBefore = mPan;
			mPan = 0.0f;
			if (phase == Phase::KNOCKOUT)
				mPan = SKY_HEIGHT * ease((float)(pt - 18) / 80.0f) * (1.0f - ease((float)(pt - 194) / 54.0f));
			if (mSky > 0.0f && phase != Phase::KNOCKOUT)
			{
				const float up = ease(mSky);
				look.mScaleX *= 1.0f - 0.48f * up;
				look.mScaleY *= 1.0f - 0.48f * up;
				look.mX = mix(look.mX, 200.0f, up);
				look.mY = mix(look.mY, 150.0f + std::sin((float)mClock * 0.07f) * 4.0f, up);
				look.mShadow *= 1.0f - 0.55f * up;
				look.mLean = 0.0f;
			}
			if (match.isLastBall())
			{
				const int flight = match.getFlight();
				const bool isFirst = (length > 100);
				const float skyX = look.mX, skyY = look.mY - 150.0f * look.mScaleY;
				look.mFlip = false;
				mBallSize = 0.0f;
				if (match.getBoxer() == Boxer::WIND && isFirst)
				{
					// Up, up, high above the ring, and the camera goes with him. There it grows, and grows. And then all of it comes down again
					if (t <= 1)
						mSkyFrom = mSky;
					const float rise = ease((float)(t - 16) / 84.0f);
					const float fall = ease((float)(flight - left) / 40.0f);
					mPan = SKY_HEIGHT * rise * (1.0f - fall);
					const float firstY = mix(FLOOR_Y, 150.0f, mSkyFrom), firstScale = mix(1.0f, 0.52f, mSkyFrom);
					look.mX = mix(look.mX, 200.0f, ease((float)t / 16.0f));
					look.mLean = 0.0f;
					if (t < 16)
					{
						look.mPic = CROUCH;
						look.mY = firstY;
						look.mScaleX = firstScale * (1.0f + 0.006f * (float)t);
						look.mScaleY = firstScale * (1.0f - 0.010f * (float)t);
						look.mX += (mClock & 1) ? 1.5f : -1.5f;
					}
					else if (left > flight)
					{
						const float way = ease((float)(t - 16) / 90.0f);
						look.mPic = (t < 88) ? (((t / 7) & 1) ? CHAMP : TAUNT) : CHAMP;
						look.mY = mix(firstY, 236.0f, way) - 74.0f * std::sin(limit((float)(t - 16) / 74.0f, 0.0f, 1.0f) * PI) + std::sin((float)mClock * 0.07f) * 4.0f * way;
						look.mScaleX = look.mScaleY = mix(firstScale, 0.80f, way);
					}
					else
					{
						look.mPic = (left > flight - 12) ? THROW1 : ((mClock / 6) & 1) ? LAUGH1 : LAUGH0;
						look.mY = mix(302.0f, 150.0f, fall) - 50.0f * std::sin(fall * PI);
						look.mScaleX = look.mScaleY = mix(0.80f, 0.52f, fall);
					}
					look.mShadow = std::max(1.0f - (float)std::max(t - 16, 0) / 24.0f, (left < 30) ? 0.45f : 0.0f);
					if (t == 16)
					{
						shake(9.0f);
						addDust(200.0f, 206.0f, 90.0f, 24, 14.0f);
					}

					const float grown = ease((float)(t - 96) / 74.0f);
					const float firstBallY = 236.0f + 66.0f - 152.0f - 107.0f * 0.80f;
					if (left > flight)
					{
						if (t > 96)
						{
							// On top of his gloves, and it only grows up from there. So all of them have to make room
							look.mY += 66.0f * grown;
							mBallX = 200.0f + std::sin((float)mClock * 1.7f) * 2.5f * grown;
							mBallSize = 0.05f + 0.75f * grown;
							mBallY = look.mY - 152.0f - 107.0f * mBallSize;
							shake(3.0f * grown);
						}
					}
					else
					{
						const float way = 1.0f - (float)left / (float)flight;
						mBallX = mix(200.0f, mPlayerX, way * 0.6f);
						mBallY = (way < 0.5f) ? mix(firstBallY, 96.0f, ease(way * 2.0f)) : mix(96.0f, 150.0f, ease(way * 2.0f - 1.0f));
						mBallSize = mix(0.80f, 1.02f, way * way);
					}
				}
				else if (match.getBoxer() == Boxer::WIND && left > flight)
				{
					look.mPic = CHAMP;
					look.mY += 32.0f * ease((float)t / 10.0f);
					mBallX = skyX;
					mBallY = look.mY - 143.0f;
					mBallSize = 0.46f;
				}
				else if (match.getBoxer() == Boxer::WIND)
				{
					const float way = 1.0f - (float)left / (float)flight;
					look.mPic = (way < 0.2f) ? CHAMP : ((mClock / 6) & 1) ? LAUGH1 : LAUGH0;
					mBallX = mix(skyX, mPlayerX, way * 0.6f);
					look.mY += 32.0f * (1.0f - ease(way * 2.0f));
					mBallY = mix(skyY + 32.0f - 65.0f, 150.0f, way) - std::sin(way * PI) * 10.0f;
					mBallSize = mix(0.46f, 1.02f, way * way);
				}
				else if (match.getBoxer() == Boxer::SWING)
				{
					look.mPic = match.isBallReturned() ? DIZZY1 : ((mClock / 6) & 1) ? LAUGH1 : LAUGH0;
					const float way = (float)t / (float)std::max(length, 1);
					if (match.isBallReturned())
					{
						mBallX = mix(mPlayerX, skyX, way);
						mBallY = mix(146.0f, skyY + 30.0f, way);
						mBallSize = mix(0.95f, 0.46f, way);
					}
					else if (match.getPlayer() != Player::HURT && t < 10)
					{
						mBallX = mPlayerX;
						mBallY = 150.0f + (float)t * 16.0f;
						mBallSize = 1.02f + (float)t * 0.05f;
					}
					else
						mBallSize = 0.0f;
				}
				else
					look.mPic = ((mClock / 6) & 1) ? LAUGH1 : LAUGH0;
			}
			mLook = look;
			if (mBallSize > 0.0f)
			{
				// It rolls towards whoever it gets closer to
				const float growth = (mBallBefore > 0.0f) ? (mBallSize - mBallBefore) : 0.0f;
				mBallTurn += (match.getBoxer() == Boxer::SWING && match.isBallReturned()) ? -0.055f : (growth > 0.0005f && !(match.isLastBall() && left > match.getFlight())) ? (match.isLastBall() ? 0.026f : 0.034f) : 0.004f;
			}
			mBallBefore = mBallSize;

			// And the one who's a lot smaller
			float targetX = 200.0f, targetY = PLAYER_Y;
			if (phase == Phase::FIGHT)
			{
				if (match.getPlayer() == Player::LEFT)
					targetX = 112.0f;
				else if (match.getPlayer() == Player::RIGHT)
					targetX = 288.0f;
			}
			mPlayerX += (targetX - mPlayerX) * ((targetX == 200.0f) ? 0.26f : 0.42f);
			mPlayerY = targetY;
		}


		void Ring::paintStage(uint32_t* pixels)
		{
			const bool isDark = mStageRound >= 8;
			const StageColors& colors = STAGES[mStageRound & 3];
			static const int LIGHT[4] = { 256, 205, 158, 256 };
			uint32_t fields[8];
			for (int light = 0; light < 4; ++light)
			{
				for (int k = 0; k < 2; ++k)
				{
					uint32_t pixel = toPixel(k ? colors.mDark : colors.mLight);
					pixel = (light == 3) ? 0xffffeeff : mixPixel(0xff000000u, pixel, LIGHT[light]);
					fields[light * 2 + k] = isDark ? mixPixel(pixel, 0xff180008, 150) : pixel;
				}
			}
			uint32_t sky[5];
			for (int k = 0; k < 5; ++k)
				sky[k] = isDark ? mixPixel(toPixel(SKY[k]), 0xff100010, 170) : toPixel(SKY[k]);
			const int turn = (int)mRoll;
			const uint16_t* place = &mStage[0];
			for (int k = 0; k < WIDTH * STAGE_HEIGHT; ++k, ++place, ++pixels)
			{
				const int value = *place;
				if (value & STAGE_SKY)
					*pixels = sky[value & 7];
				else
					*pixels = fields[((value >> 7) & 6) | ((((value + turn) >> 6) ^ (value >> 7)) & 1)];
			}
			pixels -= WIDTH * STAGE_HEIGHT;

			// Stars
			uint32_t seed = 77;
			for (int k = 0; k < 70; ++k)
			{
				seed = seed * 1103515245u + 12345u;
				const int speed = (k % 3 == 0) ? 3 : 1;
				const int x = (int)(((seed >> 8) % WIDTH) + (uint32_t)(mClock * speed / 8)) % WIDTH;
				const int y = (int)((seed >> 18) % 96);
				if (mStage[(size_t)(y * WIDTH + x)] & STAGE_SKY)
					pixels[y * WIDTH + x] = (k % 5 == 0) ? 0xffffffff : (k & 1) ? 0xffeeaaaa : 0xffcc6666;
			}

			// What's lying around on the ball
			const float SIZE = FIELD * 0.27f;
			static const float LOWEST = std::cos(std::acos(1.0f / CAMERA) + std::acos(1.0f / (1.0f + 2.0f * SIZE)));
			const float turned = mRoll / 64.0f;
			const int whole = (int)std::floor(turned);
			for (int j = 12; j >= -2; --j)
			{
				const float along = ((float)j - (turned - (float)whole)) * FIELD;
				const int n = whole + j;
				for (int i = -11; i <= 11; ++i)
				{
					const int u = (i + 16) & 7, v = n & 7;
					int kind = -1;
					if (u < 3 && v < 3)
						kind = (u == 1 && v == 1) ? 2 : 0;
					else if ((u == 5 && v >= 4 && v <= 6) || (v == 5 && u >= 4 && u <= 6))
						kind = 1;
					if (kind < 0)
						continue;
					const float across = (float)i * FIELD;
					const float nx = std::sin(across), ny = std::cos(across) * std::cos(along), nz = std::cos(across) * std::sin(along);
					if (ny < LOWEST)
						continue;					// Far behind the horizon
					const auto project = [&](float height, float& outX, float& outY)
					{
						const float px = nx * height, py = ny * height - CAMERA, pz = nz * height;
						const float depth = pz * HORIZON_SIN - py * HORIZON_COS;
						const float scale = ZOOM / std::max(depth, 0.05f);
						outX = HORIZON_X + px * scale;
						outY = HORIZON_Y - (pz * HORIZON_COS + py * HORIZON_SIN) * scale;
						return scale;
					};
					// They stand on it, and grow while they come closer. First there's only the top of them, then more and more
					float floorX, floorY, x, y;
					const float floorScale = project(1.0f, floorX, floorY);
					const float radius = std::max(project(1.0f + SIZE, x, y) * SIZE, 2.0f);
					if (y - radius > (float)(STAGE_HEIGHT - 4) || x < -radius || x > (float)WIDTH + radius)
						continue;
					const float slope = std::min(std::sqrt(std::max(ny * CAMERA - 1.0f, 0.0f)) * 1.3f, 0.7f);
					mIsBehindHorizon = (ny * CAMERA < 1.0f);
					if (ny * CAMERA > 1.012f)
						drawShade(pixels, floorX, floorY, floorScale * SIZE * 1.05f, std::max(floorScale * SIZE * slope, 1.0f));
					if (kind == 2)
						drawTurningRing(pixels, x, y, radius * 1.05f, (float)mClock * 0.09f);
					else
						drawDisc(pixels, x, y, radius, (kind == 0) ? BLUE_SPHERE : RED_SPHERE, 4);
				}
			}
			mIsBehindHorizon = false;
		}

		void Ring::paintRing(uint32_t* pixels, int shakeX, int shakeY)
		{
			const Picture& pic = mPics[RING];
			if (pic.mWidth == 0)
				return;
			const bool isDark = mStageRound >= 8;
			uint32_t colors[256];
			for (int k = 0; k < 256; ++k)
				colors[k] = isDark ? mixPixel(mColors[1][k], 0xff200010, 120) : mColors[1][k];
			for (int y = 0; y < HEIGHT; ++y)
			{
				const int line = y - shakeY + pic.mOriginY;
				if (line < 0 || line >= pic.mHeight)
					continue;
				const uint8_t* source = &pic.mPixels[(size_t)(line * pic.mWidth)];
				uint32_t* target = pixels + y * WIDTH;
				for (int x = std::max(shakeX, 0); x < WIDTH + std::min(shakeX, 0); ++x)
				{
					const int index = source[x - shakeX + pic.mOriginX];
					if (index != 0)
						target[x] = colors[index];
				}
				// No gap at the sides
				for (int x = 0; x < shakeX; ++x)
				{
					if (source[0] != 0)
						target[x] = colors[source[0]];
				}
				for (int x = WIDTH + shakeX; x < WIDTH; ++x)
				{
					if (source[pic.mWidth - 1] != 0)
						target[x] = colors[source[pic.mWidth - 1]];
				}
			}
		}


		void Ring::drawPic(uint32_t* pixels, int index, float x, float y, float scaleX, float scaleY, bool flip, uint32_t tint, int amount, bool half)
		{
			const Picture& pic = mPics[index];
			if (pic.mWidth == 0 || scaleX < 0.03f || scaleY < 0.03f)
				return;
			const uint32_t* colors = mColors[PICS[index].mColors];
			uint32_t tinted[256];
			if (amount > 0)
			{
				const uint32_t other = toPixel(tint);
				for (int k = 0; k < NUM_PIC_COLORS[PICS[index].mColors]; ++k)
					tinted[k] = mixPixel(colors[k], other, amount);
				colors = tinted;
			}
			const int width = std::max(toInt((float)pic.mWidth * scaleX), 1);
			const int height = std::max(toInt((float)pic.mHeight * scaleY), 1);
			const int originX = flip ? (pic.mWidth - pic.mOriginX) : pic.mOriginX;
			const int middle = toInt(x - (float)originX * scaleX);
			const int top = toInt(y - (float)pic.mOriginY * scaleY);
			const int stepX = (pic.mWidth << 16) / width;
			const int stepY = (pic.mHeight << 16) / height;
			for (int row = std::max(mClipTop - top, 0); row < height && top + row < mClipBottom; ++row)
			{
				const int line = std::min((row * stepY + stepY / 2) >> 16, pic.mHeight - 1);
				const uint8_t* source = &pic.mPixels[(size_t)(line * pic.mWidth)];
				if (mOnlyGlove && line > 50)
					break;
				const int left = middle + ((mLean != 0.0f) ? toInt(((float)pic.mOriginY * scaleY - (float)row) * mLean) : 0);
				uint32_t* target = pixels + (top + row) * WIDTH + left;
				// Only where there's something in this line
				int first = flip ? (pic.mWidth - pic.mRight[line]) : pic.mLeft[line];
				int last = flip ? (pic.mWidth - pic.mLeft[line]) : pic.mRight[line];
				first = std::max((int)(((int64_t)first << 16) / stepX) - 1, std::max(-left, 0));
				last = std::min((int)(((int64_t)last << 16) / stepX) + 2, std::min(width, WIDTH - left));
				int position = first * stepX + stepX / 2;
				for (int column = first; column < last; ++column, position += stepX)
				{
					const int place = position >> 16;
					if (place >= pic.mWidth)
						break;
					const int value = source[flip ? (pic.mWidth - 1 - place) : place];
					if (value == 0)
						continue;
					if (mOnlyGlove)
					{
						// Without the white cuff
						const uint32_t original = mColors[PICS[index].mColors][value];
						if ((flip ? (pic.mWidth - 1 - place) : place) < 163 || (line > 37 && (original & 0xff) < 2 * ((original >> 8) & 0xff)))
							continue;
					}
					target[column] = half ? mixPixel(target[column], colors[value], 176) : colors[value];
				}
			}
		}

		void Ring::drawSmall(uint32_t* pixels, const Small& small, float x, float y, float scaleX, float scaleY, float angle, bool flip, uint32_t tint, int amount)
		{
			if (small.mPixels.empty() || scaleX < 0.03f || scaleY < 0.03f)
				return;
			const float c = std::cos(angle), s = std::sin(angle);
			const float reach = (float)std::max(small.mWidth, small.mHeight) * std::max(scaleX, scaleY);
			const uint32_t other = toPixel(tint);
			const int top = std::max(toInt(y - reach), 0), bottom = std::min(toInt(y + reach), HEIGHT);
			const int left = std::max(toInt(x - reach), 0), right = std::min(toInt(x + reach), WIDTH);
			const int stepU = (int)(c / scaleX * 65536.0f) * (flip ? -1 : 1);
			const int stepV = (int)(-s / scaleY * 65536.0f);
			for (int py = top; py < bottom; ++py)
			{
				const float dx = (float)left + 0.5f - x, dy = (float)py + 0.5f - y;
				const float u = (dx * c + dy * s) / scaleX, v = (-dx * s + dy * c) / scaleY;
				int sourceX = (int)((flip ? ((float)small.mOriginX - u) : ((float)small.mOriginX + u)) * 65536.0f);
				int sourceY = (int)(((float)small.mOriginY + v) * 65536.0f);
				uint32_t* target = pixels + py * WIDTH;
				for (int px = left; px < right; ++px, sourceX += stepU, sourceY += stepV)
				{
					const int sx = sourceX >> 16, sy = sourceY >> 16;
					if (sx < 0 || sy < 0 || sx >= small.mWidth || sy >= small.mHeight)
						continue;
					const uint32_t pixel = small.mPixels[(size_t)(sy * small.mWidth + sx)];
					if (pixel != 0)
						target[px] = (amount > 0) ? mixPixel(pixel, other, amount) : pixel;
				}
			}
		}

		void Ring::drawShade(uint32_t* pixels, float x, float y, float radiusX, float radiusY)
		{
			for (int py = std::max(toInt(y - radiusY), 0); py < std::min(toInt(y + radiusY), HEIGHT); ++py)
			{
				const float dy = ((float)py + 0.5f - y) / radiusY;
				const float half = (std::fabs(dy) < 1.0f) ? std::sqrt(1.0f - dy * dy) * radiusX : 0.0f;
				for (int px = std::max(toInt(x - half), 0); px < std::min(toInt(x + half), WIDTH); ++px)
					pixels[py * WIDTH + px] = ((pixels[py * WIDTH + px] >> 1) & 0x7f7f7f) | 0xff000000u;
			}
		}

		void Ring::drawDisc(uint32_t* pixels, float x, float y, float radius, const uint32_t* colors, int count)
		{
			// Dark edge, and the light comes from the top left, like on every sphere in the game
			for (int k = 0; k < count; ++k)
			{
				static const float SIZE[4] = { 1.0f, 0.84f, 0.48f, 0.22f };
				static const float PLACE[4] = { 0.0f, 0.12f, 0.30f, 0.42f };
				const float size = radius * SIZE[k];
				if (k > 0 && size < 0.8f)
					break;
				const float cx = x - radius * PLACE[k], cy = y - radius * PLACE[k];
				const uint32_t pixel = toPixel(colors[k]);
				for (int py = std::max(toInt(cy - size), 0); py < std::min(toInt(cy + size), HEIGHT); ++py)
				{
					const float dy = (float)py + 0.5f - cy;
					const float half = std::sqrt(std::max(size * size - dy * dy, 0.0f));
					for (int px = std::max(toInt(cx - half), 0); px < std::min(toInt(cx + half), WIDTH); ++px)
					{
						if (!mIsBehindHorizon || (py < STAGE_HEIGHT && (mStage[(size_t)(py * WIDTH + px)] & STAGE_SKY)))
							pixels[py * WIDTH + px] = pixel;
					}
				}
			}
		}

		void Ring::drawDrop(uint32_t* pixels, float x, float y, float tailX, float tailY, float radius, const uint32_t* colors, bool isShiny)
		{
			// Round in front, and thinner and thinner towards its tail
			if (radius < 0.5f)
				return;
			const float ax = tailX - x, ay = tailY - y;
			const float square = std::max(ax * ax + ay * ay, 0.01f);
			for (int py = std::max(toInt(std::min(y - radius, tailY)) - 1, 0); py < std::min(toInt(std::max(y + radius, tailY)) + 2, HEIGHT); ++py)
			{
				for (int px = std::max(toInt(std::min(x - radius, tailX)) - 1, 0); px < std::min(toInt(std::max(x + radius, tailX)) + 2, WIDTH); ++px)
				{
					const float dx = (float)px + 0.5f - x, dy = (float)py + 0.5f - y;
					const float way = limit((dx * ax + dy * ay) / square, 0.0f, 1.0f);
					const float here = mix(radius, 0.5f, way);
					const float ox = dx - ax * way, oy = dy - ay * way;
					const float distance = ox * ox + oy * oy;
					if (distance >= here * here)
						continue;
					const float inside = std::max(here - 1.1f, 0.0f);
					int color = (distance >= inside * inside) ? 0 : 1;
					if (color == 1 && (isShiny ? (ox + oy < -radius * 0.25f) : (distance < here * here * 0.3f)))
						color = 2;
					if (isShiny && (dx + radius * 0.35f) * (dx + radius * 0.35f) + (dy + radius * 0.35f) * (dy + radius * 0.35f) < radius * radius * 0.09f)
						color = 3;
					pixels[py * WIDTH + px] = toPixel(colors[color]);
				}
			}
		}

		void Ring::drawTurningRing(uint32_t* pixels, float x, float y, float radius, float angle)
		{
			// Four colors from the dark edge to the light, and the far side shows while it turns
			static const uint32_t COLORS[4] = { toPixel(0x884400), toPixel(0xee9900), toPixel(0xffee22), 0xffffffff };
			const float turn = std::cos(angle);
			const float wide = std::max(std::fabs(turn) * radius, radius * 0.16f);
			const float thick = std::max(radius * 0.30f, 1.6f);
			const float insideX = wide - thick * std::max(std::fabs(turn), 0.3f), insideY = radius - thick;
			const float edge = std::max(1.0f - 1.3f / radius, 0.5f);
			for (int py = std::max(toInt(y - radius), 0); py < std::min(toInt(y + radius) + 1, HEIGHT); ++py)
			{
				const float dy = (float)py + 0.5f - y;
				for (int px = std::max(toInt(x - wide), 0); px < std::min(toInt(x + wide) + 1, WIDTH); ++px)
				{
					const float dx = (float)px + 0.5f - x;
					const float outer = dx * dx / (wide * wide) + dy * dy / (radius * radius);
					if (outer >= 1.0f)
						continue;
					if (mIsBehindHorizon && (py >= STAGE_HEIGHT || !(mStage[(size_t)(py * WIDTH + px)] & STAGE_SKY)))
						continue;
					if (insideX > 0.5f && insideY > 0.5f && dx * dx / (insideX * insideX) + dy * dy / (insideY * insideY) < 1.0f)
						continue;
					int color = (outer > edge * edge && radius >= 5.0f) ? 0 : 1;
					if (color == 1)
					{
						const float light = -(dx / wide + dy / radius);
						color = (light > 1.05f) ? 3 : (light > 0.1f) ? 2 : 1;
					}
					pixels[py * WIDTH + px] = COLORS[color];
				}
			}
		}

		void Ring::drawBurst(uint32_t* pixels, float x, float y, float radius, int spikes, float angle)
		{
			// Red, yellow, white: as loud as it gets
			static const uint32_t COLORS[3] = { 0xff0044ee, 0xff22ddff, 0xffffffff };
			const int top = std::max(toInt(y - radius), 0), bottom = std::min(toInt(y + radius), HEIGHT);
			const int left = std::max(toInt(x - radius), 0), right = std::min(toInt(x + radius), WIDTH);
			for (int py = top; py < bottom; ++py)
			{
				for (int px = left; px < right; ++px)
				{
					const float dx = (float)px + 0.5f - x, dy = (float)py + 0.5f - y;
					const float distance = std::sqrt(dx * dx + dy * dy);
					if (distance >= radius)
						continue;
					float part = (std::atan2(dy, dx) + angle) * (float)spikes / (2.0f * PI);
					part -= std::floor(part);
					const float edge = radius * (0.48f + 0.52f * std::fabs(part * 2.0f - 1.0f));
					if (distance < edge)
						pixels[py * WIDTH + px] = COLORS[(distance < edge * 0.52f) ? 2 : (distance < edge * 0.8f) ? 1 : 0];
				}
			}
		}

		void Ring::drawLine(uint32_t* pixels, float x0, float y0, float x1, float y1, int width, uint32_t color, uint32_t edge)
		{
			const int steps = std::max(toInt(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))), 1);
			for (int pass = 0; pass < 2; ++pass)
			{
				const int size = (pass == 0) ? (width + 2) : width;
				for (int k = 0; k <= steps; ++k)
				{
					const float t = (float)k / (float)steps;
					fill(pixels, toInt(mix(x0, x1, t)) - size / 2, toInt(mix(y0, y1, t)) - size / 2, size, size, toPixel((pass == 0) ? edge : color));
				}
			}
		}

		void Ring::fill(uint32_t* pixels, int x, int y, int width, int height, uint32_t color)
		{
			const int right = std::min(x + width, WIDTH), bottom = std::min(y + height, HEIGHT);
			x = std::max(x, 0);
			for (int py = std::max(y, 0); py < bottom; ++py)
			{
				for (int px = x; px < right; ++px)
					pixels[py * WIDTH + px] = color;
			}
		}


		void Ring::paintBoxer(const Match& match, uint32_t* pixels)
		{
			const Look& look = mLook;
			if (look.mShadow > 0.0f && match.getPhase() != Phase::WON)
			{
				const bool isDown = (look.mPic == DOWN);
				drawShade(pixels, look.mShadowX + 4.0f, FLOOR_Y - (isDown ? 2.0f : 5.0f) + mPan, (isDown ? 120.0f : 84.0f) * look.mShadow * (0.5f + 0.5f * look.mScaleX), 11.0f * std::min(look.mShadow, 1.2f));
			}
			uint32_t tint = 0;
			int amount = 0;
			const Phase phase = match.getPhase();
			if (phase == Phase::FIGHT && match.getBoxer() == Boxer::HURT && mHitClock < 2)
			{
				tint = 0xffffff;
				amount = 130;
			}
			else if (phase == Phase::FIGHT && match.getBoxer() == Boxer::WIND && match.getStrike().mHit == Hit::BREATH && match.getNumStrikes() > 0)
			{
				tint = 0x66cc00;
				amount = 8 + 62 * match.getBoxerTicks() / std::max(match.getBoxerLength(), 1);
			}
			else if (phase == Phase::FIGHT && match.isUltimate() && match.getBoxer() == Boxer::WIND && match.getBoxerLength() - match.getBoxerTicks() <= 20 && match.getBoxerLength() - match.getBoxerTicks() > 15)
			{
				// Here it comes
				tint = 0xffffff;
				amount = 170;
			}
			else if (match.getRage() > 0)
			{
				// Red from his toes to his cap, and a bit more with every stomp
				tint = 0xff1100;
				amount = std::min(match.getRage(), 96) + ((mStomp < 3) ? 30 : 0);
			}
			else if (match.isGreen() || mGreen > 0)
			{
				tint = 0x66dd00;
				amount = match.isGreen() ? (70 + (int)(std::sin((float)mClock * 0.4f) * 26.0f)) : mGreen;
			}
			else if (phase == Phase::LAST_PUNCH || phase == Phase::ULTIMATE || (phase == Phase::FIGHT && match.getRound() == NUM_ROUNDS - 1 && !match.isShort()))
			{
				// Red in the face
				tint = 0xff1100;
				amount = 26 + (int)(std::sin((float)mClock * 0.2f) * 18.0f) + ((phase == Phase::LAST_PUNCH || match.isUltimate()) ? 30 : 0);
			}

			if (phase == Phase::FIGHT && match.getStrike().mHit == Hit::PHANTOM && (match.getBoxer() == Boxer::WIND || match.getBoxer() == Boxer::SWING) && match.getNumStrikes() > 0)
			{
				// The other two aren't there. No shadow, and no glint either
				const int t = match.getBoxerTicks();
				const int left = match.getBoxerLength() - t;
				const float out = ease((float)t / 12.0f);
				for (int place = -1; place <= 1; ++place)
				{
					if (place == match.getStrike().mSide || match.getBoxer() == Boxer::SWING || left < 6)
						continue;
					const float wobble = std::sin((float)(mClock + place * 20) * 0.23f) * 3.0f;
					drawPic(pixels, (t < 12) ? GUARD0 : ((t / 11) & 1) ? LAUGH0 : LAUGH1, 200.0f + (float)place * 112.0f * out + wobble, FLOOR_Y, 1.0f, 1.0f, place < 0, 0x5566ff, 70, true);
				}
			}
			if (look.mIsShown)
			{
				mLean = look.mLean;
				drawPic(pixels, look.mPic, look.mX, look.mY, look.mScaleX, look.mScaleY, look.mFlip, tint, amount);
				mLean = 0.0f;
			}

			if (phase == Phase::FIGHT && match.getStrike().mHit == Hit::CHARGE && match.getNumStrikes() > 0 && match.getBoxer() == Boxer::SWING)
			{
				const float side = (float)match.getStrike().mSide;
				const int t = match.getBoxerTicks();
				const float out = (t < 11) ? ease((float)(t + 2) / 5.0f) : 1.0f - ease((float)(t - 10) / 5.0f);
				if (out > 0.0f)
				{
					const float size = mix(0.46f, 1.16f, out);
					drawPic(pixels, GLOVE, look.mX + side * mix(22.0f, 36.0f, out), mix(106.0f, 142.0f, out), size, size, side < 0.0f, (t < 3) ? 0xffffff : 0xffaa00, (t < 3) ? 150 : 40);
				}
			}
			else if (phase == Phase::FIGHT && match.getStrike().mHit == Hit::CHARGE && match.getNumStrikes() > 0 && match.getBoxer() == Boxer::WIND)
			{
				// It swells, and glows, faster and faster
				const int t = match.getBoxerTicks();
				const int left = match.getBoxerLength() - t;
				if (left > 4 && look.mPic == WIND)
				{
					// His own glove once more, a bit larger each time, from the wrist on. So it's always where it should be
					const float side = (float)match.getStrike().mSide;
					const float way = ease((float)t / (float)std::max(match.getBoxerLength() - 8, 1));
					const bool isWhite = ((t / ((left > 20) ? 4 : 2)) & 1) != 0;
					const auto drawGlove = [&](float size, uint32_t color, int strength)
					{
						mOnlyGlove = true;
						mLean = look.mLean;
						drawPic(pixels, WIND, look.mX + (side * 104.0f + 152.0f * look.mLean) * (1.0f - size), look.mY - 152.0f * (1.0f - size), size, size, look.mFlip, color, strength);
						mLean = 0.0f;
						mOnlyGlove = false;
					};
					const float size = 1.0f + 0.20f * way + ((mClock & 1) ? 0.02f : 0.0f);
					drawGlove(size + 0.05f + 0.05f * way, isWhite ? 0xffdd44 : 0xffffff, 255);
					drawGlove(size, isWhite ? 0xffffff : 0xffaa00, isWhite ? 130 : 30 + (int)(60.0f * way));
				}
			}

			if (mBallSize > 0.0f)
			{
				const Strike& strike = match.getStrike();
				const bool isGlowing = strike.mIsRed && ((mClock / 3) & 1) != 0;
				if (match.isLastBall() || (phase == Phase::KNOCKOUT && match.isUltimate()))
				{
					// Its shadow comes first
					if (match.getBoxer() == Boxer::WIND && match.getBoxerLength() - match.getBoxerTicks() <= match.getFlight())
						drawShade(pixels, mPlayerX, 212.0f + mPan, 110.0f * std::min(mBallSize, 1.0f), 16.0f * std::min(mBallSize, 1.0f));
					drawBall(pixels, mBallX, mBallY, 107.0f * mBallSize, true, 0xffffff, isGlowing ? 26 : 0);
				}
				else
					drawBall(pixels, mBallX, mBallY, 38.0f * mBallSize, strike.mIsRed, 0xffffff, isGlowing ? 90 : 0);
			}
			if (phase == Phase::LAST_PUNCH && match.getPhaseTicks() > 78)
			{
				// It fills everything, and there's only one way: back
				const float in = ease((float)(match.getPhaseTicks() - 78) / 52.0f);
				const float effort = (float)match.getEffort() / 100.0f;
				const float size = mix(0.3f, mix(2.15f, 0.95f, effort), in);
				const float wobble = (match.getPhaseTicks() > 130) ? std::sin((float)mClock * 1.9f) * 2.5f : 0.0f;
				drawPic(pixels, GLOVE, mix(300.0f, 200.0f, in) + wobble, mix(50.0f, mix(150.0f, 104.0f, effort), in), size, size, false, 0xff8800, ((mClock / 4) & 1) ? 30 : 0);
			}
		}

		void Ring::paintPlayer(const Match& match, uint32_t* pixels)
		{
			const Phase phase = match.getPhase();
			const int t = match.getPlayerTicks();
			const int pt = match.getPhaseTicks();
			float x = mPlayerX, y = mPlayerY, scaleX = 1.0f, scaleY = 1.0f, angle = 0.0f;
			int frame = ((mClock / 14) & 1) ? 2 : 1;
			bool flip = false, showsGloves = true, isUp = false;
			float gloves = 24.0f;					// How high he holds them
			uint32_t tint = 0;
			int amount = 0;
			float armX = 0.0f, armY = 0.0f;
			const float REACH = (mCharacter == 1) ? 45.0f : 53.0f;		// How far up the glove gets, from the feet
			int armSide = 0;
			if (frame == 1)
				y += 1.0f;

			const auto lie = [&](float amountUp)
			{
				frame = 2;
				showsGloves = false;
				angle = PI * 0.5f * (1.0f - amountUp);
				y = PLAYER_Y - 10.0f * (1.0f - amountUp);
				x -= 18.0f * (1.0f - amountUp);
			};
			if (phase == Phase::PLAYER_DOWN)
			{
				const float effort = (float)match.getEffort() / 100.0f;
				lie((pt < 16) ? (1.0f - ease((float)pt / 16.0f)) : effort * 0.7f);
			}
			else if (phase == Phase::LOST)
				lie(0.0f);
			else if (phase == Phase::WON || (phase == Phase::KNOCKOUT && pt > 30))
			{
				const float jump = std::fabs(std::sin((float)pt * 0.11f));
				y -= jump * 22.0f;
				frame = 2;
				isUp = true;
			}
			else if (phase == Phase::LAST_PUNCH && pt > 100)
			{
				// Everything they've got
				frame = ((mClock / 3) & 1) ? 5 : 8;
				y -= 4.0f;
				armSide = match.getPunchSide();
				y = std::min(178.0f - (float)match.getEffort() * 0.3f + REACH, PLAYER_Y) - 4.0f * (float)((mClock / 2) & 1);
				armX = x + (float)armSide * 13.0f + (float)((mClock * 7) % 5) - 2.0f;
				armY = y - REACH;
			}
			else if (phase == Phase::FIGHT)
			{
				switch (match.getPlayer())
				{
					case Player::LEFT:
					case Player::RIGHT:
						frame = (match.getPlayer() == Player::LEFT) ? 8 : 5;
						angle = ((match.getPlayer() == Player::LEFT) ? -0.32f : 0.32f) * std::exp(-(float)t * 0.05f);
						y -= 10.0f * std::sin(std::min((float)t / 12.0f, 1.0f) * PI);
						break;
					case Player::DUCK:
						frame = 1;
						scaleY = mix(1.0f, 0.62f, (float)t / 4.0f);
						scaleX = 1.12f;
						gloves = 16.0f;
						break;
					case Player::BLOCK:
						frame = 1;
						gloves = 34.0f;
						break;
					case Player::PUNCH:
					{
						const float out = (t < 5) ? ease((float)t / 5.0f) : (t < 8) ? 1.0f : 1.0f - ease((float)(t - 8) / 7.0f);
						armSide = match.getPunchSide();
						// Up to him they go: a hop for his belly, a big jump for his face
						frame = (armSide > 0) ? 5 : 8;
						y = mix(y, std::min((match.isPunchHigh() ? 92.0f : 146.0f) + REACH, y), out);
						{
							const float there = (mAside * (float)armSide > 12.0f) ? (200.0f + mAside) : 200.0f;		// Right where he went
							x = mix(x, there + (float)armSide * 3.0f, out);
						}
						armX = x + (float)armSide * 12.0f;
						armY = y - mix(REACH * 0.55f, REACH, std::min(out * 1.5f, 1.0f));
						angle = (float)armSide * -0.10f * out;
						break;
					}
					case Player::RING_PUNCH:
					{
						// The ring goes off, and up they go
						showsGloves = false;
						if (t < 8)
						{
							frame = 1;
							scaleY = 0.8f;
							tint = 0xffee44;
							amount = (t & 2) ? 160 : 60;
						}
						else
						{
							const float up = (t < 16) ? ease((float)(t - 7) / 9.0f) : (t < 20) ? 1.0f : 1.0f - ease((float)(t - 20) / 12.0f);
							frame = 9 + (mClock / 2) % 3;
							y = PLAYER_Y - up * 128.0f;
							tint = 0xffee44;
							amount = (t < 20 && (mClock & 2)) ? 140 : 30;
							if (t < 20)
							{
								static const uint32_t TRAIL[4] = { 0xcc6600, 0xffaa00, 0xffee66, 0xffffff };
								for (int k = 3; k > 0; --k)
									drawDisc(pixels, x, std::min(y + 12.0f * (float)k - 16.0f, PLAYER_Y - 12.0f), 15.0f - (float)k * 3.0f, TRAIL, 3);
							}
						}
						break;
					}
					case Player::HURT:
					{
						const float way = std::min((float)t / 24.0f, 1.0f);
						frame = 2;
						angle = 0.9f * std::sin(way * PI);
						y -= 16.0f * std::sin(way * PI);
						x += 26.0f * std::sin(way * PI);
						if (t < 5)
						{
							tint = 0xffffff;
							amount = 190;
						}
						break;
					}
					default:
						break;
				}
			}
			if (phase == Phase::FIGHT || phase == Phase::ROUND || phase == Phase::ENTRANCE || phase == Phase::BELL)
				drawShade(pixels, x, PLAYER_Y - 1.0f, 19.0f, 4.0f);

			const uint32_t skin = (mCharacter == 1) ? 0xffaa00 : (mCharacter == 2) ? 0xdd1111 : 0xffbb88;
			const uint32_t skinEdge = (mCharacter == 2) ? 0x550000 : 0x442211;
			const auto drawGlove = [&](float gx, float gy, float radius)
			{
				if (mCharacter == 2)
				{
					// No boxing gloves for him, he brought his own two fists
					static const uint32_t FIST[4] = { 0x666655, 0xccccbb, 0xffffff, 0xffffff };
					for (int side = -1; side <= 1; side += 2)
					{
						const float spikeX = gx + (float)side * radius * 0.45f;
						const int high = toInt(radius * 0.75f);
						for (int row = 0; row < high; ++row)
						{
							const int half = std::max(toInt((float)row * 0.45f), 0);
							fill(pixels, toInt(spikeX) - half - 1, toInt(gy - radius * 1.45f) + row, half * 2 + 3, 1, toPixel(0x666655));
							if (row > 0)
								fill(pixels, toInt(spikeX) - half, toInt(gy - radius * 1.45f) + row, half * 2 + 1, 1, 0xffffffff);
						}
					}
					drawDisc(pixels, gx, gy, radius, FIST, 3);
					return;
				}
				fill(pixels, toInt(gx) - 3, toInt(gy + radius) - 1, 6, 3, 0xffffffff);
				drawDisc(pixels, gx, gy, radius, PLAYER_GLOVE, 4);
			};
			const bool isBlocking = (gloves > 30.0f);
			const bool isRunning = (frame == 5 || frame == 8);
			const float shoulder = (mCharacter == 1) ? 16.0f : 27.0f;
			if (mCharacter == 2 && isRunning && armSide == 0)
				frame = (frame == 5) ? 13 : 14;		// With both of his hands
			if (mCharacter == 1 && isRunning && showsGloves)
			{
				for (int side = -1; side <= 1; side += 2)
				{
					if (side != armSide)
						drawGlove(x + (float)side * 11.0f, y - 16.0f, 4.5f);
				}
			}
			if (showsGloves && !isUp && !isBlocking && mCharacter == 0)
			{
				for (int side = -1; side <= 1; side += 2)
				{
					if (side != armSide)
						drawGlove(x + (float)side * 14.0f * scaleX, y - gloves * scaleY - (float)(((mClock / 14) + (side > 0 ? 1 : 0)) & 1), 5.5f);
				}
			}
			if (isUp)
				drawLine(pixels, x + 8.0f, y - shoulder - 2.0f, x + 15.0f, y - 50.0f, 3, skin, skinEdge);
			if (armSide != 0)
				drawLine(pixels, x + (float)armSide * 6.0f, y - shoulder, armX, armY + 6.0f, 3, skin, skinEdge);
			if (isBlocking)
			{
				// Both hands up, next to the face
				for (int side = -1; side <= 1; side += 2)
				{
					const float handX = x + (float)side * ((mCharacter == 1) ? 15.0f : 16.0f), handY = y - ((mCharacter == 1) ? 27.0f : 40.0f);
					drawLine(pixels, x + (float)side * 7.0f, y - shoulder, handX, handY + 4.0f, 3, skin, skinEdge);
				}
				frame = 0;
			}
			if (isUp && mCharacter == 2)
				frame = 12;
			drawSmall(pixels, mFrames[frame], x, y, scaleX, scaleY, angle, flip, tint, amount);
			if (mCharacter == 1 && frame < 9)
				drawSmall(pixels, mTails[(mClock / 5) % NUM_TAILS], x, y, scaleX, scaleY, angle, flip, tint, amount);
			if (isBlocking)
			{
				for (int side = -1; side <= 1; side += 2)
					drawGlove(x + (float)side * ((mCharacter == 1) ? 15.0f : 16.0f), y - ((mCharacter == 1) ? 27.0f : 40.0f), (mCharacter == 1) ? 5.0f : 5.5f);
			}
			else if (mCharacter == 1 && showsGloves && !isUp && !isRunning)
			{
				// Right where his hands are
				for (int side = -1; side <= 1; side += 2)
				{
					drawGlove(x + (float)side * 10.0f * scaleX, y - ((frame == 1) ? 11.0f : 12.5f) * scaleY, 4.5f);
				}
			}
			if (armSide != 0)
				drawGlove(armX, armY, 8.0f);
			if (isUp)
				drawGlove(x + 15.0f, y - 54.0f, 6.5f);
		}

		void Ring::paintCloud(uint32_t* pixels, Spark kind, const uint32_t* colors)
		{
			// Every puff is a round hill, and the highest one counts at each place: that gives one cloud full of bulges, with dark creases in between
			if (mGas.empty())
				mGas.assign((size_t)(WIDTH * HEIGHT), 0);
			int left = WIDTH, top = HEIGHT, right = 0, bottom = 0;
			for (const Particle& particle : mParticles)
			{
				if (particle.mKind != kind)
					continue;
				const float t = (float)particle.mAge / (float)particle.mLife;
				const float grown = particle.mSize * ((kind == Spark::STEAM) ? (0.22f + 1.15f * std::min(t * 1.7f, 1.0f)) : (kind == Spark::PUFF) ? (0.45f + 0.75f * std::min(t * 3.0f, 1.0f)) : (0.8f + 0.5f * std::min(t * 3.0f, 1.0f))) * (1.0f - std::max(t - 0.5f, 0.0f) * 1.9f);

				// A big one, and two small ones that wander around its edge
				for (int part = 0; part < 3; ++part)
				{
					const float angle = (float)particle.mColor + (float)part * 2.6f + (float)particle.mAge * 0.045f;
					const float radius = (part == 0) ? grown : (grown * 0.55f);
					const float cx = particle.mX + ((part == 0) ? 0.0f : std::cos(angle) * grown * 0.78f);
					const float cy = particle.mY + ((part == 0) ? 0.0f : std::sin(angle) * grown * 0.62f);
					if (radius < 1.5f)
						continue;
					const int x0 = std::max(toInt(cx - radius), 0), x1 = std::min(toInt(cx + radius) + 1, WIDTH);
					const int y0 = std::max(toInt(cy - radius), 0), y1 = std::min(toInt(cy + radius) + 1, HEIGHT);
					if (x0 >= x1 || y0 >= y1)
						continue;
					left = std::min(left, x0);
					right = std::max(right, x1);
					top = std::min(top, y0);
					bottom = std::max(bottom, y1);
					const int size = std::max(toInt(radius * radius), 1);
					const int scale = 65536 / size;
					const int height = 40 + toInt(radius * 6.0f);
					const int middleX = toInt(cx), middleY = toInt(cy);
					for (int py = y0; py < y1; ++py)
					{
						uint16_t* line = &mGas[(size_t)(py * WIDTH)];
						const int dy = (py - middleY) * (py - middleY);
						for (int px = x0; px < x1; ++px)
						{
							const int inside = size - dy - (px - middleX) * (px - middleX);
							if (inside > 0)
							{
								const int value = 8 + (((inside * scale) >> 8) * height >> 8);
								if (value > line[px])
									line[px] = (uint16_t)value;
							}
						}
					}
				}
			}
			if (left >= right)
				return;
			uint32_t palette[7];
			for (int k = 0; k < 7; ++k)
				palette[k] = toPixel(colors[k]);
			const auto get = [&](int px, int py)
			{
				return (px < left || px >= right || py < top || py >= bottom) ? 0 : (int)mGas[(size_t)(py * WIDTH + px)];
			};
			const int span = std::max(bottom - top, 1);
			for (int py = top; py < bottom; ++py)
			{
				const int level = 20 - 46 * (py - top) / span;		// Brighter on top of the whole cloud
				for (int px = left; px < right; ++px)
				{
					const int value = mGas[(size_t)(py * WIDTH + px)];
					if (value == 0)
						continue;
					if (get(px - 1, py) == 0 || get(px + 1, py) == 0 || get(px, py - 1) == 0 || get(px, py + 1) == 0)
					{
						pixels[py * WIDTH + px] = palette[0];
						continue;
					}
					// Lit from the top left
					const int slope = get(px + 2, py + 2) - get(px - 2, py - 2);
					const int light = slope * 2 + level;
					const int tone = (light > 92) ? 6 : (light > 58) ? 5 : (light > 20) ? 4 : (light > -18) ? 3 : (light > -56) ? 2 : 1;
					pixels[py * WIDTH + px] = palette[tone];
				}
			}
			for (int py = top; py < bottom; ++py)
				std::fill(&mGas[(size_t)(py * WIDTH + left)], &mGas[(size_t)(py * WIDTH + left)] + (right - left), (uint16_t)0);
		}

		void Ring::paintSweat(uint32_t* pixels)
		{
			for (const Particle& particle : mParticles)
			{
				const float t = (float)particle.mAge / (float)particle.mLife;
				const int y = toInt(particle.mY);
				switch (particle.mKind)
				{
					case Spark::SWEAT:
					{
						// A drop, with its tail where it comes from
						static const uint32_t WATER[4] = { 0x103c9c, 0x3c9cff, 0xa8e6ff, 0xffffff };
						const float speed = std::max(std::sqrt(particle.mSpeedX * particle.mSpeedX + particle.mSpeedY * particle.mSpeedY), 0.1f);
						const float length = particle.mSize * (1.3f + std::min(speed * 0.45f, 2.0f));
						drawDrop(pixels, particle.mX, particle.mY, particle.mX - particle.mSpeedX / speed * length, particle.mY - particle.mSpeedY / speed * length, particle.mSize * (1.0f - std::max(t - 0.75f, 0.0f) * 2.0f), WATER, true);
						break;
					}
					case Spark::SPLASH:
					{
						// Flat on the floor, with two little ones that jump up again
						const float wide = particle.mSize * (1.0f + t * 1.6f);
						fill(pixels, toInt(particle.mX - wide), y, toInt(wide * 2.0f), 1, 0xffffe6a8);
						fill(pixels, toInt(particle.mX - wide * 0.6f), y + 1, toInt(wide * 1.2f), 1, 0xffff9c3c);
						const int up = toInt(std::sin(t * PI) * 5.0f);
						fill(pixels, toInt(particle.mX - wide), y - 1 - up, 2, 2, 0xffffffff);
						fill(pixels, toInt(particle.mX + wide) - 1, y - 1 - up, 2, 2, 0xffffe6a8);
						break;
					}
					default:
						break;
				}
			}
		}

		void Ring::paintParticles(uint32_t* pixels)
		{
			static const uint32_t CONFETTI[6] = { 0xffdd00, 0xee2244, 0x22aaff, 0x44dd44, 0xff66cc, 0xffffff };
			paintCloud(pixels, Spark::DUST, DUST);
			paintCloud(pixels, Spark::STEAM, STEAM);
			paintCloud(pixels, Spark::PUFF, GAS);
			for (const Particle& particle : mParticles)
			{
				const float t = (float)particle.mAge / (float)particle.mLife;
				const int x = toInt(particle.mX), y = toInt(particle.mY);
				switch (particle.mKind)
				{
					case Spark::STAR:
						drawBurst(pixels, particle.mX, particle.mY, particle.mSize * (0.55f + 0.45f * ease(t * 3.0f)) * (1.0f - std::max(t - 0.6f, 0.0f) * 1.8f), (particle.mSize > 30.0f) ? 11 : 8, (float)(particle.mAge / 3) * 0.7f);
						break;
					case Spark::DUST:
					case Spark::STEAM:
					case Spark::PUFF:
						break;						// Already there, as a cloud
					case Spark::SWEAT:
					case Spark::SPLASH:
						break;						// That's behind everybody
					case Spark::STREAK:
					{
						static const uint32_t HOT[4] = { 0xff7711, 0xffdd33, 0xffffff, 0xffffff };
						const float speed = std::max(std::sqrt(particle.mSpeedX * particle.mSpeedX + particle.mSpeedY * particle.mSpeedY), 0.1f);
						const float length = particle.mSize * 7.0f * (1.0f - t * 0.7f);
						drawDrop(pixels, particle.mX, particle.mY, particle.mX - particle.mSpeedX / speed * length, particle.mY - particle.mSpeedY / speed * length, particle.mSize * (1.0f - t * 0.6f), HOT, false);
						break;
					}
					case Spark::STARLET:
					{
						// Five points, and it spins
						const float radius = particle.mSize * (1.0f - std::max(t - 0.55f, 0.0f) * 1.9f);
						const float turned = (float)particle.mAge * ((particle.mColor & 1) ? 0.22f : -0.22f) + (float)particle.mColor;
						for (int py = std::max(toInt(particle.mY - radius), 0); py < std::min(toInt(particle.mY + radius) + 1, HEIGHT); ++py)
						{
							for (int px = std::max(toInt(particle.mX - radius), 0); px < std::min(toInt(particle.mX + radius) + 1, WIDTH); ++px)
							{
								const float dx = (float)px + 0.5f - particle.mX, dy = (float)py + 0.5f - particle.mY;
								float part = (std::atan2(dy, dx) + turned) * 5.0f / (2.0f * PI);
								part -= std::floor(part);
								const float edge = radius * (0.42f + 0.58f * std::fabs(part - 0.5f) * 2.0f);
								const float distance = std::sqrt(dx * dx + dy * dy);
								if (distance < edge)
									pixels[py * WIDTH + px] = (distance > edge - 1.3f) ? 0xff0055cc : (distance > edge * 0.5f) ? 0xff22ddff : 0xffccffff;
							}
						}
						break;
					}
					case Spark::RING:
					{
						const float radius = particle.mSize * 0.8f;
						const float wide = std::fabs(std::cos((float)particle.mAge * 0.24f)) * radius;
						for (int a = 0; a < 18; ++a)
						{
							const float angle = (float)a * PI / 9.0f;
							fill(pixels, toInt(particle.mX + std::cos(angle) * wide), toInt(particle.mY + std::sin(angle) * radius), 2, 2, toPixel((a > 9 && a < 15) ? 0xffffaa : (a < 4) ? 0xbb6600 : 0xffcc00));
						}
						break;
					}
					case Spark::GLINT:
					{
						// Long and thin, in all four directions
						const float size = particle.mSize * std::sin(std::min(t * 1.1f, 1.0f) * PI);
						for (int k = 0; k < 4; ++k)
						{
							const int reach = toInt(size) - k * toInt(size * 0.28f);
							if (reach <= 0)
								break;
							const uint32_t color = (k == 0) ? 0xff88eeff : 0xffffffff;
							fill(pixels, x - reach, y - k / 2, reach * 2 + 1, 1 + (k & ~1) / 2 + (k > 0), color);
							fill(pixels, x - k / 2, y - reach, 1 + (k & ~1) / 2 + (k > 0), reach * 2 + 1, color);
						}
						break;
					}
					case Spark::CONFETTI:
						fill(pixels, x + toInt(std::sin((float)particle.mAge * 0.1f) * 5.0f), y, ((particle.mAge / 6) & 1) ? 4 : 2, 3, toPixel(CONFETTI[particle.mColor % 6]));
						break;
					case Spark::SHOCK:
					{
						const float radius = particle.mSize * (0.4f + 0.6f * ease(t * 1.5f));
						// A ring that gets thinner and thinner
						const float thick = std::max(5.0f * (1.0f - t), 1.0f);
						for (int py = std::max(toInt(particle.mY - radius), 0); py < std::min(toInt(particle.mY + radius) + 1, HEIGHT); ++py)
						{
							const float dy = (float)py + 0.5f - particle.mY;
							const float outer = std::sqrt(std::max(radius * radius - dy * dy, 0.0f));
							const float inner = std::sqrt(std::max((radius - thick) * (radius - thick) - dy * dy, 0.0f));
							for (int px = std::max(toInt(particle.mX - outer), 0); px < std::min(toInt(particle.mX + outer), WIDTH); ++px)
							{
								const float dx = std::fabs((float)px + 0.5f - particle.mX);
								if (dx >= inner)
									pixels[py * WIDTH + px] = (dx > outer - 1.2f) ? 0xffffcc66 : 0xffffffff;
							}
						}
						break;
					}
					case Spark::BIRD:
						// Stars around his head, that's how it's done
						drawBurst(pixels, particle.mX, particle.mY, 8.0f - t * 3.0f, 5, (float)particle.mAge * 0.1f);
						break;
				}
			}
		}

		void Ring::paintHud(const Match& match, uint32_t* pixels)
		{
			static const char* const NAMES[3] = { "SONIC", "TAILS", "KNUCKLES" };
			const auto drawBar = [&](int x, bool isRight, float value, const uint32_t* colors, bool isBlinking)
			{
				fill(pixels, x, 8, 160, 13, 0xff000000);
				fill(pixels, x + 1, 9, 158, 11, 0xffffffff);
				fill(pixels, x + 2, 10, 156, 9, 0xff110044);
				const int width = toInt(1.56f * limit(value, 0.0f, 100.0f));
				const int left = isRight ? (x + 158 - width) : (x + 2);
				for (int k = 0; k < 9; ++k)
				{
					const uint32_t color = toPixel(colors[(k < 2) ? 2 : (k < 6) ? 1 : 0]);
					fill(pixels, left, 10 + k, width, 1, isBlinking ? mixPixel(color, 0xffffffff, 130) : color);
				}
				// Notches, every quarter
				for (int k = 1; k < 4; ++k)
					fill(pixels, x + 2 + k * 39, 10, 1, 9, 0xff220022);
			};
			static const uint32_t BLUE[3] = { 0x0033aa, 0x2288ff, 0x99ddff };
			static const uint32_t RED[3] = { 0x880011, 0xee2233, 0xff9999 };
			static const uint32_t GOLD[3] = { 0xcc5500, 0xffaa00, 0xffee77 };
			const bool isLow = (match.getHealth() <= 30);
			drawBar(8, false, mShownHealth, isLow ? RED : BLUE, isLow && ((mClock / 8) & 1));
			drawBar(232, true, mShownHis, GOLD, match.getRage() > 0 && mStomp < 3);
			pixelfont::draw(pixels, WIDTH, HEIGHT, 10, 24, NAMES[mCharacter], 0xffffffff, 0xff000000);
			pixelfont::draw(pixels, WIDTH, HEIGHT, 390 - pixelfont::getWidth("WAWARIO"), 24, "WAWARIO", 0xffffffff, 0xff000000);

			// Which round, or how long he's going to stay
			fill(pixels, 172, 6, 56, 17, 0xff000000);
			fill(pixels, 173, 7, 54, 15, 0xff2299ff);
			fill(pixels, 174, 8, 52, 13, 0xff330011);
			char text[16];
			if (match.isShort())
			{
				const int seconds = std::max(SHORT_MATCH_TICKS - match.getTicks(), 0) / 60;
				snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
			}
			else
				snprintf(text, sizeof(text), "ROUND %d", match.getRound() + 1);
			pixelfont::draw(pixels, WIDTH, HEIGHT, 200 - pixelfont::getWidth(text) / 2, 11, text, 0xff66eeff, 0);

			if (match.isUltimate() && mPan < 40.0f && (match.getPhase() == Phase::FIGHT || match.getPhase() == Phase::PLAYER_DOWN))
			{
				// One light for each of his moves, and a larger one at the end
				static const uint32_t OFF[3] = { 0x220022, 0x552244, 0x884466 };
				static const uint32_t ON[3] = { 0x226600, 0x66dd00, 0xeeffaa };
				for (int k = 0; k <= NUM_ULTIMATE; ++k)
				{
					const bool isNext = (k == match.getPassed() && ((mClock / 8) & 1));
					drawDisc(pixels, getPipX(k), 43.0f, (k == NUM_ULTIMATE) ? 6.5f : 4.5f, (k < match.getPassed()) ? ON : isNext ? RED_SPHERE : (k == NUM_ULTIMATE) ? PLAYER_GLOVE : OFF, 3);
				}
			}

			for (int k = 0; k < match.getRings(); ++k)
			{
				const float wide = std::fabs(std::cos((float)mClock * 0.1f + (float)k)) * 5.0f;
				for (int a = 0; a < 16; ++a)
				{
					const float angle = (float)a * PI / 8.0f;
					fill(pixels, toInt(16.0f + (float)k * 15.0f + std::cos(angle) * wide), toInt(41.0f + std::sin(angle) * 5.0f), 2, 2, toPixel((a > 8 && a < 13) ? 0xffffaa : (a < 4) ? 0xbb6600 : 0xffcc00));
				}
			}
		}

		void Ring::paintWords(const Match& match, uint32_t* pixels)
		{
			const int pt = match.getPhaseTicks() - (isIntro(match) ? INTRO_DROP : 0);
			const auto slam = [&](int pic, int t, int x, int y)
			{
				// Comes from the front, stays, and is gone
				const float size = (t < 7) ? mix(2.6f, 1.0f, ease((float)t / 7.0f)) : 1.0f;
				if (pic == W_BURP)
				{
					const float wobble = std::sin((float)mClock * 1.7f) * 2.0f;
					drawPic(pixels, pic, (float)x + wobble, (float)y, std::min(size, 1.5f), std::min(size, 1.5f), false, 0x66dd00, 110);
				}
				else
					drawPic(pixels, pic, (float)x, (float)y, size, size, false, 0xffffff, (t < 9) ? 120 : 0);
			};
			static const uint32_t BANNERS[5][3] = { { 0x220044, 0x6611aa, 0xffcc33 }, { 0x002233, 0x008899, 0xffcc33 }, { 0x330008, 0xbb1122, 0xffcc33 }, { 0x331100, 0xcc5500, 0xffee66 }, { 0x001144, 0x1155dd, 0xffcc33 } };
			const uint32_t* const banner = BANNERS[match.isShort() ? 3 : std::min(match.getRound(), 2)];
			switch (match.getPhase())
			{
				case Phase::ENTRANCE:
					paintBanner(pixels, 152, 25, pt - 60, BANNERS[3]);
					if (pt > 62)
						slam(W_MATCH, pt - 62, 200, 152);
					break;
				case Phase::ROUND:
					if (pt > 6 && pt < 100)
					{
						const bool isFinal = (!match.isShort() && match.getRound() == NUM_ROUNDS - 1);
						paintBanner(pixels, isFinal ? 154 : 150, isFinal ? 44 : 27, std::min(pt - 4, 99 - pt), banner);
						if (match.isShort())
							slam(W_MATCH, pt - 6, 200, 150);
						else if (match.getRound() == NUM_ROUNDS - 1)
						{
							slam(W_FINAL, pt - 6, 200, 134);
							if (pt > 14)
								slam(W_ROUND, pt - 14, 200, 174);
						}
						else
						{
							slam(W_ROUND, pt - 6, 176, 150);
							if (pt > 18)
								slam(D1 + match.getRound(), pt - 18, 278, 149);
						}
					}
					break;
				case Phase::PLAYER_DOWN:
				case Phase::LAST_PUNCH:
				{
					const bool isDown = (match.getPhase() == Phase::PLAYER_DOWN);
					if (pt < (isDown ? 60 : 120))
						break;
					if (mClock % 20 < 14 || isDown)
						drawPic(pixels, isDown ? W_UP : W_MASH, 200.0f, isDown ? 128.0f : 52.0f, 1.0f, 1.0f, false);
					const int top = isDown ? 146 : 66;
					fill(pixels, 129, top, 142, 11, 0xff000000);
					fill(pixels, 130, top + 1, 140, 9, 0xff440022);
					fill(pixels, 130, top + 1, 140 * match.getEffort() / 100, 9, ((mClock / 3) & 1) ? 0xff22ddff : 0xff00aaff);
					fill(pixels, 130, top + 1, 140 * match.getEffort() / 100, 2, 0xffccffff);
					break;
				}
				case Phase::WON:
					paintBanner(pixels, 78, 27, pt + 2, BANNERS[4]);
					slam(W_WIN, pt, 200, 78);
					break;
				case Phase::LOST:
					slam(W_LOSE, pt, 200, 70);
					break;
				case Phase::ULTIMATE:
					paintCutIn(pixels, pt - 46);
					if (pt > 112)
					{
						paintBanner(pixels, 150, 27, pt - 110, BANNERS[2]);
						slam(W_ULTIMATE, pt - 112, 200, 150);
					}
					break;
				case Phase::FIGHT:
					// The one that wants to go home
					if (match.isLastBall() && match.getBoxer() == Boxer::WIND && match.getBoxerLength() - match.getBoxerTicks() <= match.getFlight() && mPan < 150.0f && mClock % 12 < 9)
						drawPic(pixels, W_PARRY, 84.0f, 178.0f, 1.0f, 1.0f, false);
					break;
				default:
					break;
			}
			if (mWordTicks > 0 && mWord >= 0)
			{
				if (mWord == W_FIGHT || mWord == W_KO)
					paintBanner(pixels, mWordY, (mWord == W_KO) ? 34 : 30, std::min(((mWord == W_KO) ? 74 : 50) - mWordTicks, mWordTicks), (mWord == W_KO) ? BANNERS[3] : banner);
				const int age = std::max(0, ((mWord == W_KO) ? 74 : (mWord == W_BELL) ? 120 : (mWord == W_FIGHT) ? 50 : 40) - mWordTicks);
				slam(mWord, age, mWordX, mWordY);
			}
		}

		void Ring::paint(const Match& match, uint32_t* pixels)
		{
			mStageRound = match.isShort() ? 3 : match.getRound();
			if (match.getPhase() == Phase::LAST_PUNCH || match.getPhase() == Phase::ULTIMATE || (match.isUltimate() && match.getPhase() != Phase::KNOCKOUT && match.getPhase() != Phase::WON))
				mStageRound |= 8;
			if (!mIsReady)
			{
				for (int k = 0; k < WIDTH * HEIGHT; ++k)
					pixels[k] = 0xff000000u;
				return;
			}
			const bool hasIntro = isIntro(match);
			if (hasIntro && match.getPhaseTicks() < INTRO_TICKS - INTRO_BAR)
			{
				paintIntro(match, pixels);
				paintFlash(pixels);
				return;
			}
			const int shakeX = toInt(std::sin((float)mClock * 2.3f) * mShake);
			const int shakeY = toInt(std::cos((float)mClock * 1.9f) * mShake * 0.8f);
			if (mPan < (float)HEIGHT)
			{
				if (mImpact > 0 && mPan < 1.0f)
					paintImpact(pixels);
				else
				{
					fill(pixels, 0, STAGE_HEIGHT, WIDTH, HEIGHT - STAGE_HEIGHT, 0xff220011);
					paintStage(pixels);
					paintRing(pixels, shakeX, shakeY);
					paintCracks(pixels, shakeX, shakeY);
					if (match.getPhase() == Phase::WON)
						paintRays(pixels);
					if (mFocus > 0)
						paintFocus(pixels, mImpactX, mImpactY, 88.0f, 16, 0.045f, 0xffffffff, 40 + mFocus * 26);
				}
			}
			if (mPan >= 1.0f)
			{
				// The ring stays behind, and everybody in it
				if (mPan < (float)HEIGHT)
				{
					paintPlayer(match, pixels);
					paintParticles(pixels);
				}
				paintSky(pixels);
			}

			// In front of them for a punch that flies over somebody's head, behind them otherwise
			const bool isPlayerBehind = (match.getPhase() == Phase::LAST_PUNCH || (match.getPhase() == Phase::FIGHT && match.getBoxer() == Boxer::SWING && match.getPlayer() == Player::DUCK));
			if (mPan < 1.0f)
				paintSweat(pixels);
			if (isPlayerBehind && mPan < 1.0f)
				paintPlayer(match, pixels);
			paintBoxer(match, pixels);
			if (mPan < 1.0f)
			{
				if (!isPlayerBehind || match.getPhase() == Phase::LAST_PUNCH || match.isLastBall())
					paintPlayer(match, pixels);
				if (match.getPhase() == Phase::WON)
					paintBelt(match, pixels);
				if (isInk())
					paintInk(pixels);
				else
					paintParticles(pixels);
			}
			else if (match.getPhase() == Phase::KNOCKOUT && mPan >= (float)HEIGHT)
				paintParticles(pixels);
			paintPunch(pixels);
			if ((!hasIntro || match.getPhaseTicks() > INTRO_DROP + 58) && (match.getPhase() != Phase::KNOCKOUT || mPan < 1.0f))
				paintHud(match, pixels);
			if (match.getPhase() == Phase::FIGHT)
				paintCombo(pixels);
			if (hasIntro)
				paintIntroBars(match, pixels);
			paintWords(match, pixels);
			paintFlash(pixels);
		}

		void Ring::paintFlash(uint32_t* pixels)
		{
			if (mFlash > 0.05f)
			{
				const int amount = (int)(mFlash * 200.0f);
				for (int k = 0; k < WIDTH * HEIGHT; ++k)
					pixels[k] = mixPixel(pixels[k], 0xffffffff, amount);
			}
		}
	}
}

#endif
