/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the page of the Ring Bank in the Sonic Gear (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearBank.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/data/N3DSPranks.h"

#include "oxygen/helper/FileHelper.h"

#include <3ds.h>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using ringbank::Prize;
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			// On foot, as he watches the Death Egg boss: two frames calm, two with his mustache flaring
			constexpr RomSprite robotnik(uint8 frame)
			{
				return { { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x76, 0 } }, 0x069e80, { { 0x06847c, 0x8466, frame, 0, 0, 0x200 } } };
			}
			const RomSprite ROBOTNIK[4] = { robotnik(0), robotnik(1), robotnik(2), robotnik(3) };

			// The capsules on the Flying Battery really have rings in them. Whole, open, the button on top, and three pieces that fly off
			constexpr RomSprite capsule(uint8 frame)
			{
				return { { { ArtLoad::Type::NEMESIS, 0x0dd990, 0x9280 } }, 0x0a8a3c, { { 0x086bfc, 0x8494, frame, 0, 0, 0x200 } } };
			}
			// The explosions of a boss
			constexpr RomSprite explosion(uint8 frame)
			{
				return { { { ArtLoad::Type::NEMESIS, 0x0d73ce, 0xa000 } }, 0x0a8a3c, { { 0x083ffc, 0x8500, frame, 0, 0, 0x100 } } };
			}
			const RomSprite CAPSULE[12] =
			{
				capsule(0), capsule(1), capsule(5), capsule(2), capsule(3), capsule(4),
				explosion(0), explosion(1), explosion(2), explosion(3), explosion(4), explosion(5)
			};

			// Everything in the room, in its own coordinates
			const int FLOOR_Y = 135;
			const int PODIUM_Y = 111;
			const int CAPSULE_X = 53;			// The middle
			const int DOME_Y = 26;
			const int DOME_HEIGHT = 16;
			const int BASE_HEIGHT = 25;
			const int GLASS_Y = DOME_Y + DOME_HEIGHT;
			const int GLASS_BOTTOM = FLOOR_Y + 1 - BASE_HEIGHT;
			const int GLASS_SIZE = 30;			// To each side
			const int HATCH_X = 115;
			const int HATCH_Y = 39;
			const int PIPE_Y = 4;
			const int PIPE_SIZE = 18;
			const int PIPE_GLASS_X = 98;		// Solid metal up to there
			const int ELBOW_X = 70;
			const int ELBOW_SIZE = 14;
			const int CLAMPS[3] = { 98, 138, 178 };
			const int CLAMP_SIZE = 7;

			const uint8 FLYING_BATTERY = 4;
			const romsprites::LevelPiece ROOM[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, 0, 320, 152), 60, 0 },				// The wall far behind
				{ false, 0x0900, 0x0400, Recti(83, 7, 128, 128), 76, 0 },				// Two of the big riveted plates
				{ false, 0x0900, 0x0400, Recti(211, 7, 109, 128), 76, 0 },
				{ false, 0x1160, 0x06b0, Recti(HATCH_X, HATCH_Y, 64, 64), 0, 0 },		// A round hatch fits right into the opening
				{ false, 0x08a0, 0x0380, Recti(0, FLOOR_Y, 320, 17), 0, 0xff181014 },	// The grating as the floor
				{ false, 0x10c0, 0x0680, Recti(HATCH_X, PODIUM_Y, 64, 24), 0, 0 }		// One more piece of it, so he looks taller
			};

			const float FALL = 5.0f;		// The last few rings in the capsule are still falling
			const int DROP_PERIOD = 32;
			const int DROP_TICKS = 9;
			const int GLINT_PERIOD = 18;
			const int GLINT_TICKS = 5;
			const int BURST_TICKS = 30;

			const uint32 OUTLINE = rgb(0x242424);

			// Metal pipes in bands of color, like the game's own
			uint32 getMetal(int position, int size)
			{
				static const uint32 BANDS[14] = { OUTLINE, rgb(0x906c90), rgb(0xd8b4d8), rgb(0xfcd8fc), rgb(0xfcd8fc), rgb(0xd8b4d8), rgb(0xb490b4), rgb(0xb490b4), rgb(0x906c90), rgb(0x906c90), rgb(0x6c486c), rgb(0x6c486c), rgb(0x482448), OUTLINE };
				return (position == size - 1) ? OUTLINE : BANDS[position * 14 / size];
			}

			uint32 getClamp(int position, int size)
			{
				static const uint32 BANDS[10] = { OUTLINE, rgb(0xfc9000), rgb(0xfcfcfc), rgb(0xfcfcfc), rgb(0xfcb46c), rgb(0xfc9000), rgb(0xfc9000), rgb(0xb44800), rgb(0x902400), OUTLINE };
				return (position == size - 1) ? OUTLINE : BANDS[position * 10 / size];
			}

			// Some rows of a sprite; "flash" makes it brighter (of 256)
			void drawRows(Canvas& canvas, const Bitmap& bitmap, int firstRow, int rows, int x0, int y0, int flash = 0)
			{
				for (int y = 0; y < rows && firstRow + y < bitmap.getHeight(); ++y)
				{
					for (int x = 0; x < bitmap.getWidth(); ++x)
					{
						const uint32 pixel = bitmap.getPixel(x, firstRow + y);
						if ((pixel >> 24) != 0)
							canvas.blend(x0 + x, y0 + y, (flash > 0) ? mix(pixel, rgb(0xfcfcfc), flash) : pixel, 255);
					}
				}
			}

			// With hard edges, as in the game
			void drawPuff(Canvas& canvas, int centerX, int centerY, int radius, uint32 color, uint32 edge)
			{
				for (int y = -radius; y <= radius; ++y)
				{
					for (int x = -radius; x <= radius; ++x)
					{
						const int distance = x * x + y * y;
						if (distance <= radius * radius + 1)
							canvas.blend(centerX + x, centerY + y, (distance < (radius - 1) * (radius - 1)) ? color : edge, 255);
					}
				}
			}

			void drawCrack(Canvas& canvas, int x, int y, int toX, int toY)
			{
				const int steps = std::max(std::max(std::abs(toX - x), std::abs(toY - y)), 1);
				for (int k = 0; k <= steps; ++k)
				{
					const int px = x + (toX - x) * k / steps;
					const int py = y + (toY - y) * k / steps;
					canvas.blend(px + 1, py + 1, rgb(0x000048), 255);
					canvas.blend(px, py, rgb(0xfcfcfc), 255);
				}
			}
		}


		void BankMachine::open()
		{
			makeRoom();
			loadRings();
			makePile();
			while (mPrepared <= BUTTON)		// The capsule is there right away, the rest follows bit by bit
				prepare();
			mLine = chooseLine();
			mSpoken = 0;
			mLevel = 0.0f;
			mKicks = 0;
			mShaking = 0;
			mSinceBurst = 1000;
			mHasPrize = false;
			mSparks.clear();
		}

		void BankMachine::release()
		{
			for (Bitmap& bitmap : mRobotnik)
				bitmap = Bitmap();
			for (Bitmap& bitmap : mCapsule)
				bitmap = Bitmap();
			for (Bitmap& bitmap : mRings)
				bitmap = Bitmap();
			mPile = std::vector<Resting>();
			mPrepared = 0;
			mPreparedFaces = 0;
			mHasRobotnik = true;
			mHasCapsule = true;
			mSparks = std::vector<Spark>();
			mRoom = std::vector<uint32>();
		}

		bool BankMachine::prepare()
		{
			if (mPrepared > BUTTON && mPreparedFaces < NUM_FACES && mHasRobotnik)
			{
				mHasRobotnik = romsprites::draw(ROBOTNIK[mPreparedFaces], false, mRobotnik[mPreparedFaces], &mOrigins[mPreparedFaces]);
				if (!mHasRobotnik)
					RMX_LOG_INFO("Ring Bank: Robotnik could not be drawn from the ROM");
				++mPreparedFaces;
				return true;
			}
			if (mPrepared < NUM_CAPSULE_FRAMES)
			{
				mHasCapsule = romsprites::draw(CAPSULE[mPrepared], false, mCapsule[mPrepared]) && mHasCapsule;
				if (!mHasCapsule)
					RMX_LOG_INFO("Ring Bank: the capsule could not be drawn from the ROM");
				++mPrepared;
				return true;
			}
			return false;
		}

		float BankMachine::getGoal() const
		{
			uint64_t rings = 0;
			uint64_t size = 1;
			ringbank::get().getLevel(ringbank::getOwnRings(), rings, size);
			if (rings == 0)
				return 0.0f;
			return std::max(std::floor((float)rings * (float)mPile.size() / (float)size), 1.0f) + FALL;
		}

		void BankMachine::step()
		{
			++mTick;
			const std::string line = chooseLine();
			if (line != mLine)
			{
				mLine = line;
				mSpoken = 0;
			}
			mSpoken = std::min(mSpoken + 2, mLine.length());
			mShaking = std::max(mShaking - 1, 0);
			mSinceBurst = std::min(mSinceBurst + 1, 1000);
			const float goal = getGoal();
			if (mSinceBurst > BURST_TICKS && !mHasPrize)		// It stays empty until the prize is taken
				mLevel = (mLevel < goal) ? std::min(mLevel + std::max((goal - mLevel) * 0.05f, 1.0f), goal) : goal;
			else
				mLevel = std::max(mLevel - 8.0f, 0.0f);
			for (Spark& spark : mSparks)
			{
				spark.mPosition += spark.mSpeed;
				spark.mSpeed.y += 1.5f;
			}
			if (mSinceBurst > BURST_TICKS)
				mSparks.clear();
		}

		bool BankMachine::kick()
		{
			if (mHasPrize || !ringbank::isFull())
				return false;
			mShaking = 7;
			if (++mKicks < KICKS)
				return false;
			mKicks = 0;
			if (!ringbank::take(mPrize))
				return false;
			mHasPrize = true;
			mShaking = 14;
			mSinceBurst = 0;
			mSparks.clear();
			static const int SPEEDS[14][2] = { { -7, 11 }, { 5, 14 }, { 1, 9 }, { -3, 15 }, { 7, 10 }, { -5, 8 }, { 3, 12 }, { -1, 13 }, { 9, 13 }, { -4, 12 }, { 6, 8 }, { 0, 15 }, { -8, 14 }, { 2, 7 } };
			for (int k = 0; k < 14; ++k)
			{
				Spark spark;
				spark.mPiece = (k >= 9) ? (PIECE_1 + k % 3) : -1;
				spark.mSpeed = Vec2f((float)SPEEDS[k][0], -(float)SPEEDS[k][1]);
				mSparks.push_back(spark);
			}
			return true;
		}

		void BankMachine::closePrize()
		{
			mHasPrize = false;
		}

		std::string BankMachine::chooseLine() const
		{
			if (mHasPrize)
			{
				static const char* const LINES[4] = { "You broke it! Again! Do you know what a capsule costs?", "My rings! My beautiful rings! And that was MINE!", "THIEF! That was for my birthday!", "Fine, take it. I'll just fill it up again. With YOUR rings!" };
				return LINES[ringbank::get().getNumTaken() % 4];
			}
			if (mKicks == 1)
				return "OW! Hands off! And feet off, too!";
			if (mKicks >= 2)
				return "NOT THE BUTTON! It can't take another one!";
			uint64_t rings = 0;
			uint64_t size = 1;
			ringbank::get().getLevel(ringbank::getOwnRings(), rings, size);
			if (rings >= size)
				return "It's FULL! Nobody kick it now, it's very sensitive!";
			if (rings * 10 >= size * 8)
				return "Nearly full! That noise? It's supposed to do that.";
			if (rings * 10 >= size * 4)
				return "More! Each ring you find is safe with me. Hohoho!";
			if (ringbank::get().getNumTaken() == 0)
				return "Welcome to my Ring Bank! I only borrow your rings.";
			static const char* const LINES[3] = { "Good as new! This time it won't break. Promise!", "I got a bigger capsule. For no special reason.", "Your rings are borrowed for science. MY science!" };
			return LINES[ringbank::get().getNumTaken() % 3];
		}

		uint64 BankMachine::getTankHash() const
		{
			const bool moving = (mShaking > 0 || !mSparks.empty() || mKicks > 0);
			return (uint64)(mLevel * 8.0f) * 1000 + (uint64)mKicks * 10 + ((ringbank::isFull() && !mHasPrize) ? (uint64)((mTick / 5) % 2 + 1) : 0) + (uint64)(getGlint() * 16 + getDrop()) * 2000000000 + (moving ? (uint64)(mTick % 1000) * 1000000 : 0);
		}

		void BankMachine::makeRoom()
		{
			// A room on the Flying Battery, put together from pieces of the level in the ROM
			const int width = Canvas::WIDTH;
			mRoom.assign(width * ROOM_HEIGHT, rgb(0x100818));
			const uint64 startTicks = svcGetSystemTick();
			Bitmap bitmap;
			if (romsprites::drawLevelPieces(FLYING_BATTERY, 0, ROOM, sizeof(ROOM) / sizeof(ROOM[0]), width, ROOM_HEIGHT, bitmap))
			{
				for (int y = 0; y < ROOM_HEIGHT; ++y)
					for (int x = 0; x < width; ++x)
						mRoom[x + y * width] = bitmap.getPixel(x, y);
				RMX_LOG_INFO("Ring Bank: room drawn from the ROM in " << (uint32)((svcGetSystemTick() - startTicks) * 1000 / SYSCLOCK_ARM11) << " ms");
			}
			else
			{
				RMX_LOG_INFO("Ring Bank: the room could not be drawn from the ROM");
			}

			// The pipe along the ceiling: first glass, then metal, and down to the capsule
			for (int y = 0; y < PIPE_SIZE; ++y)
			{
				for (int x = ELBOW_X; x < width; ++x)
				{
					const bool outside = (y == 0 || y == PIPE_SIZE - 1);
					uint32 color = outside ? OUTLINE : (y == 1) ? rgb(0x6c90d8) : (y == PIPE_SIZE - 2) ? rgb(0x244890) : rgb(0x000024);
					if (x < PIPE_GLASS_X)
					{
						const int fromLeft = x - ELBOW_X;
						if (fromLeft + y < 3)
							continue;		// A round corner
						const bool corner = (fromLeft < ELBOW_SIZE && fromLeft * PIPE_SIZE < y * ELBOW_SIZE);
						color = (fromLeft + y == 3) ? OUTLINE : corner ? getMetal(fromLeft, ELBOW_SIZE) : getMetal(y, PIPE_SIZE);
					}
					mRoom[x + (PIPE_Y + y) * width] = color;
				}
			}
			for (int y = PIPE_Y + PIPE_SIZE; y < GLASS_Y; ++y)
			{
				for (int x = 0; x < ELBOW_SIZE; ++x)
					mRoom[ELBOW_X + x + y * width] = getMetal(x, ELBOW_SIZE);
			}
			for (const int clamp : CLAMPS)
			{
				for (int y = 0; y < PIPE_SIZE + 2; ++y)
				{
					for (int x = 0; x < CLAMP_SIZE; ++x)
						mRoom[clamp + x + (PIPE_Y - 1 + y) * width] = (x == 0 || x == CLAMP_SIZE - 1) ? OUTLINE : getClamp(y, PIPE_SIZE + 2);
				}
			}
			for (int y = 0; y < 5; ++y)
			{
				for (int x = -1; x <= ELBOW_SIZE; ++x)
					mRoom[ELBOW_X + x + (PIPE_Y + PIPE_SIZE + y) * width] = (y == 0 || y == 4) ? OUTLINE : getClamp(x + 1, ELBOW_SIZE + 2);
			}
		}

		void BankMachine::loadRings()
		{
			// Each with an outline, so they can be told apart in the pile
			Bitmap rings;
			if (!FileHelper::loadBitmap(rings, L"data/sprites/objects/rings.bmp", false) || rings.getWidth() < 128 || rings.getHeight() < 16)
				return;
			for (int k = 0; k < 8; ++k)
			{
				const auto isSolid = [&](int x, int y)  { return x >= 0 && y >= 0 && x < 16 && y < 16 && (rings.getPixel(k * 16 + x, y) & 0xffffff) != 0; };
				mRings[k].create(18, 18, 0);
				mRings[k + 8].create(18, 18, 0);
				for (int y = 0; y < 18; ++y)
				{
					for (int x = 0; x < 18; ++x)
					{
						if (isSolid(x - 1, y - 1))
							mRings[k].setPixel(x, y, rings.getPixel(k * 16 + x - 1, y - 1) | 0xff000000);
						else if (isSolid(x - 2, y - 1) || isSolid(x, y - 1) || isSolid(x - 1, y - 2) || isSolid(x - 1, y))
							mRings[k].setPixel(x, y, rgb(0x482400));
						mRings[k + 8].setPixel(y, x, mRings[k].getPixel(x, y));
					}
				}
			}
		}

		void BankMachine::makePile()
		{
			// A heap like in a real treasure chamber: most of them lie flat, some lean or stand, and each one rolls to where there's room
			static const int FRAMES[7] = { 10, 14, 10, 14, 9, 15, 0 };
			const int width = GLASS_SIZE * 2 - 6;
			const int height = GLASS_BOTTOM - GLASS_Y;
			int heights[GLASS_SIZE * 2] = { 0 };
			uint32 random = 7;
			const auto next = [&random](int range)  { random = random * 1103515245 + 12345; return (int)((random >> 16) & 0x7fff) % range; };
			mPile.clear();
			for (int misses = 0; misses < 12 && mPile.size() < 100; )
			{
				Resting resting;
				resting.mFrame = FRAMES[next(7)];
				const Bitmap& ring = mRings[resting.mFrame];
				if (ring.empty())
					break;
				int left = 18, right = 0, top = 18, bottom = 0;
				for (int y = 0; y < 18; ++y)
				{
					for (int x = 0; x < 18; ++x)
					{
						if ((ring.getPixel(x, y) >> 24) == 0)
							continue;
						left = std::min(left, x);
						right = std::max(right, x + 1);
						top = std::min(top, y);
						bottom = std::max(bottom, y + 1);
					}
				}
				int bestX = 0;
				int bestHeight = 1000;
				for (int k = 0; k < 5; ++k)
				{
					const int x = next(width - (right - left) + 3) - 1;
					int ground = 0;
					for (int column = std::max(x + 5, 0); column < std::min(x + right - left - 5, width); ++column)
						ground = std::max(ground, heights[column]);
					if (ground < bestHeight)
					{
						bestHeight = ground;
						bestX = x;
					}
				}
				if (bestHeight + bottom - top > height - 2)
				{
					++misses;
					continue;
				}
				for (int column = std::max(bestX + 5, 0); column < std::min(bestX + right - left - 5, width); ++column)
					heights[column] = bestHeight + std::max((bottom - top) / 3, 3);
				resting.mX = bestX - left + 1;			// For "drawRing", which doesn't count the outline
				resting.mY = height - bestHeight - bottom + 2;
				mPile.push_back(resting);
			}
		}

		int BankMachine::getDrop() const
		{
			// Once the heap is there, one more comes in from time to time
			const int phase = mTick % DROP_PERIOD;
			return (phase < DROP_TICKS && mLevel >= FALL && mLevel >= getGoal() && !ringbank::isFull() && !mHasPrize) ? (phase + 1) : 0;
		}

		int BankMachine::getGlint() const
		{
			const int phase = mTick % GLINT_PERIOD;
			return (phase < GLINT_TICKS && mLevel >= FALL + 1.0f) ? (phase + 1) : 0;
		}

		void BankMachine::drawRing(Canvas& canvas, int x0, int y0, int frame, const Recti& clip) const
		{
			const Bitmap& ring = mRings[frame & 15];
			for (int y = 0; y < ring.getHeight(); ++y)
			{
				for (int x = 0; x < ring.getWidth(); ++x)
				{
					const uint32 pixel = ring.getPixel(x, y);
					if ((pixel >> 24) != 0 && clip.contains(Vec2i(x0 - 1 + x, y0 - 1 + y)))
						canvas.blend(x0 - 1 + x, y0 - 1 + y, pixel, 255);
				}
			}
		}

		void BankMachine::drawRoom(Canvas& canvas, const Recti& rect) const
		{
			if (mRoom.empty())
				return;
			const int top = std::max(rect.y, ROOM_Y + 0);
			const int bottom = std::min(rect.y + rect.height, ROOM_Y + ROOM_HEIGHT);
			for (int y = top; y < bottom; ++y)
				memcpy(&canvas.access(rect.x, y), &mRoom[rect.x + (y - ROOM_Y) * Canvas::WIDTH], (size_t)rect.width * 4);
		}

		void BankMachine::drawTank(Canvas& canvas, const Recti& rect)
		{
			if (mPrepared <= BUTTON || !mHasCapsule)
				return;
			const int shake = (mShaking == 0) ? 0 : ((mTick & 1) ? 1 : -1) * std::min(1 + mShaking / 3, 3);
			const bool full = ringbank::isFull() && !mHasPrize && mSinceBurst > BURST_TICKS;
			const bool blink = full && (mTick / 5) % 2 == 0;
			const int centerX = CAPSULE_X + shake;
			const int glassTop = ROOM_Y + GLASS_Y;
			const int glassBottom = ROOM_Y + GLASS_BOTTOM;
			canvas.setClip(rect);

			if (mHasPrize)
			{
				// Broken open: just the two rods between the parts
				for (int y = glassTop; y < glassBottom - 6; ++y)
				{
					for (const int rod : { -15, 11 })
					{
						for (int x = 0; x < 4; ++x)
							canvas.blend(centerX + rod + x, y, ((y - glassTop) % 16 == 15) ? OUTLINE : (x == 1 || x == 2) ? rgb(0xb4b4d8) : rgb(0x6c6c90), 255);
					}
				}
			}
			else
			{
				// The glass, with what's behind it in blue
				for (int y = glassTop; y < glassBottom; ++y)
				{
					for (int x = -GLASS_SIZE; x < GLASS_SIZE; ++x)
					{
						const int fromEdge = std::min(x + GLASS_SIZE, GLASS_SIZE - 1 - x);
						uint32& pixel = canvas.access(centerX + x, y);
						pixel = (fromEdge == 0 || fromEdge == 2) ? OUTLINE : (fromEdge == 1) ? rgb(0x9090b4) : mix(pixel, (fromEdge < 9) ? rgb(0x002448) : rgb(0x000024), 200);
					}
				}

				const Recti inside(centerX - GLASS_SIZE + 3, glassTop, GLASS_SIZE * 2 - 6, glassBottom - glassTop);
				const int count = std::min((int)(getGoal() - FALL), (int)mPile.size());
				const int drop = getDrop();
				if (drop > 0)		// Disappears behind the others
					drawRing(canvas, inside.x + 3 + (mTick / DROP_PERIOD * 13) % 34, glassTop - 16 + drop * drop, mTick & 7, Recti(inside.x, inside.y, inside.width, inside.height - 6));
				for (int k = 0; k < count && (float)k < mLevel; ++k)
				{
					const Resting& resting = mPile[k];
					int y = glassTop + resting.mY;
					const float falling = saturate(1.0f - (mLevel - (float)k) / FALL);
					if (falling > 0.0f)
						y += roundToInt((float)(glassTop - 17 - y) * falling);
					drawRing(canvas, inside.x + resting.mX, y, (falling > 0.0f) ? ((mTick + k * 3) & 7) : resting.mFrame, inside);
				}

				// One of them glints now and then, usually near the top
				const int glint = getGlint();
				if (glint > 0)
				{
					const int landed = clamp((int)(mLevel - FALL), 1, (int)mPile.size());
					const Resting& resting = mPile[landed - 1 - (mTick / GLINT_PERIOD * 7) % std::min(landed, 16)];
					const int x = inside.x + resting.mX + 5;
					const int y = glassTop + resting.mY + ((resting.mFrame < 8) ? 2 : 5);
					const int size = 3 - std::abs(glint - 3);
					for (int k = -size - 1; k <= size + 1; ++k)
					{
						const uint32 color = (std::abs(k) <= size) ? rgb(0xfcfcfc) : rgb(0xfcfc90);
						canvas.blend(x + k, y, color, 255);
						canvas.blend(x, y + k, color, 255);
					}
				}

				// The shine on it, and what the kicks did
				for (int y = glassTop + 2; y < glassBottom - 2; ++y)
				{
					for (int x = 0; x < 6; ++x)
					{
						if (x != 4)
							canvas.blend(centerX - 24 + x, y, rgb(0xd8fcfc), 88);
					}
					canvas.blend(centerX + 23, y, rgb(0xd8fcfc), 88);
				}
				static const int CRACKS[2][5][2] = { { { 0, 44 }, { 12, 37 }, { 19, 47 }, { 31, 40 }, { 38, 45 } }, { { 12, 37 }, { 17, 24 }, { 30, 21 }, { 33, 9 }, { 45, 4 } } };
				for (int crack = 0; crack < mKicks; ++crack)
				{
					for (int k = 0; k < 4; ++k)
						drawCrack(canvas, inside.x + CRACKS[crack][k][0], inside.y + CRACKS[crack][k][1], inside.x + CRACKS[crack][k + 1][0], inside.y + CRACKS[crack][k + 1][1]);
				}
			}

			// The capsule's lower part; once it's open, with torn metal
			const Bitmap& body = mCapsule[mHasPrize ? OPENED : CLOSED];
			const int baseHeight = mHasPrize ? (BASE_HEIGHT + 6) : BASE_HEIGHT;
			drawRows(canvas, body, body.getHeight() - baseHeight, baseHeight, centerX - body.getWidth() / 2, ROOM_Y + FLOOR_Y + 1 - baseHeight);

			// The dome hops with the pressure, and jumps when it bursts. A kick pushes the button on top down
			int lift = (mShaking > 0) ? (mShaking & 3) : blink ? 1 : 0;
			if (mSinceBurst <= BURST_TICKS)
				lift = (mSinceBurst < 5) ? (mSinceBurst * 3) : std::max(12 - (mSinceBurst - 5) * 2, 0);
			const int domeY = ROOM_Y + DOME_Y - lift;
			const bool pushed = (mShaking > 0 || mHasPrize);
			drawRows(canvas, mCapsule[BUTTON], 0, 16, centerX - mCapsule[BUTTON].getWidth() / 2, domeY - 16 + (pushed ? 7 : 0), blink ? 130 : 0);
			drawRows(canvas, body, 0, DOME_HEIGHT, centerX - body.getWidth() / 2, domeY);

			// Steam where it isn't tight any more
			for (int k = 0; k < mKicks * 4; ++k)
			{
				const int age = (mTick + k * 5) % 8;
				const int side = (k & 1) ? 1 : -1;
				if (age < 7)
					drawPuff(canvas, CAPSULE_X + side * (28 + age * 2), glassTop - 2 - age * 2, 1 + age / 2, rgb(0xfcfcfc), (age < 4) ? rgb(0xd8d8fc) : rgb(0x9090b4));
			}
			canvas.resetClip();
			drawBurst(canvas, rect);
		}

		void BankMachine::drawBurst(Canvas& canvas, const Recti& clip) const
		{
			if (mSinceBurst > BURST_TICKS || mPrepared < NUM_CAPSULE_FRAMES)
				return;
			canvas.setClip(clip);
			const int glassTop = ROOM_Y + GLASS_Y;
			for (const Spark& spark : mSparks)
			{
				const int x = CAPSULE_X + roundToInt(spark.mPosition.x);
				const int y = glassTop + 34 + roundToInt(spark.mPosition.y);
				if (spark.mPiece < 0)
					drawRing(canvas, x - 8, y - 8, (mTick + roundToInt(spark.mSpeed.x)) & 7, clip);
				else if ((mTick & 1) == 0 || mSinceBurst < 12)
					drawRows(canvas, mCapsule[spark.mPiece], 0, 32, x - mCapsule[spark.mPiece].getWidth() / 2, y - 8);
			}
			for (int k = 0; k < 11; ++k)
			{
				const int frame = mSinceBurst - k;		// One after the other, all over the capsule
				if (frame >= 0 && frame < 6)
				{
					const Bitmap& bitmap = mCapsule[EXPLOSION + frame];
					canvas.drawBitmap(bitmap, CAPSULE_X - 30 + (k * 37) % 61 - bitmap.getWidth() / 2, glassTop + 4 + (k * 29) % 68 - bitmap.getHeight() / 2);
				}
			}
			canvas.resetClip();
		}

		void BankMachine::drawRobotnik(Canvas& canvas, const Recti& rect)
		{
			// The room is there already. The middle of the hatch turns back and forth, as if he couldn't stop checking that it's locked
			canvas.setClip(rect);
			const bool upset = (mHasPrize || mKicks > 0 || mShaking > 0);
			if (!mRoom.empty())
			{
				const float turn = upset ? ((float)mTick * 0.39269908f) : (std::floor(std::sin((float)mTick * 0.035f) * 16.0f) * 0.19634954f);		// In steps, like a sprite
				const float cosine = std::cos(turn);
				const float sine = std::sin(turn);
				for (int y = -22; y < 22; ++y)
				{
					for (int x = -22; x < 22; ++x)
					{
						const float dx = (float)x + 0.5f;
						const float dy = (float)y + 0.5f;
						if (dx * dx + dy * dy >= 21.0f * 21.0f)
							continue;
						const int sourceX = HATCH_X + 32 + (int)std::floor(dx * cosine + dy * sine);
						const int sourceY = HATCH_Y + 32 + (int)std::floor(dy * cosine - dx * sine);
						canvas.blend(HATCH_X + 32 + x, ROOM_Y + HATCH_Y + 32 + y, mRoom[sourceX + sourceY * Canvas::WIDTH], 255);
					}
				}

				// Rings roll through the pipe, as long as there's some room left for them. They go behind its clamps
				if (!ringbank::isFull() && !mHasPrize && mSinceBurst > BURST_TICKS)
				{
					const Recti glass(PIPE_GLASS_X, ROOM_Y + PIPE_Y + 1, rect.x + rect.width - PIPE_GLASS_X, PIPE_SIZE - 2);
					for (int k = 0; k < 4; ++k)
						drawRing(canvas, rect.x + rect.width - ((mTick * 2 + k * 30) % 120), glass.y, ((mTick + k * 3) / 2) & 7, glass);
					for (int x = glass.x; x < glass.x + glass.width; ++x)
						canvas.blend(x, glass.y + 1, rgb(0xd8fcfc), 120);
					for (const int clamp : CLAMPS)
					{
						for (int y = 0; y < PIPE_SIZE + 2; ++y)
							for (int x = 0; x < CLAMP_SIZE; ++x)
								canvas.blend(clamp + x, ROOM_Y + PIPE_Y - 1 + y, mRoom[clamp + x + (PIPE_Y - 1 + y) * Canvas::WIDTH], 255);
					}
				}
			}

			// Calm, or mad: always lined up by the frames' origins, so his feet stay where they are
			const bool speaking = (mSpoken < mLine.length());		// He only moves his mouth while there's something to say
			const int face = upset ? (2 + (mShaking > 0 ? mTick : mTick / 2) % 2) : speaking ? ((mTick / 3) % 2) : 0;
			if (mHasRobotnik && face < mPreparedFaces && !mRobotnik[face].empty())
			{
				const int shaking = (mShaking > 0) ? (((mTick & 1) != 0) ? 1 : -1) : 0;
				canvas.drawBitmap(mRobotnik[face], HATCH_X + 32 - mRobotnik[0].getWidth() / 2 + mOrigins[0].x - mOrigins[face].x + shaking, ROOM_Y + PODIUM_Y - mRobotnik[0].getHeight() + mOrigins[0].y - mOrigins[face].y);
			}
			canvas.resetClip();
			drawBurst(canvas, rect);		// Some of it flies up to here
		}

		void BankMachine::drawCase(Canvas& canvas, const Recti& rect, const Prize& prize, uint32 neon)
		{
			// Rays turn slowly behind the prize, which floats a bit
			const float centerX = (float)rect.x + (float)rect.width * 0.5f;
			const float centerY = (float)rect.y + (float)rect.height * 0.5f;
			const float turn = (float)mTick * (mHasPrize ? 0.05f : 0.015f);
			const uint32 dark = mix(rgb(0x04060c), neon, 26);
			const int glow = mHasPrize ? 190 : 100;
			for (int y = 0; y < rect.height; ++y)
			{
				for (int x = 0; x < rect.width; ++x)
				{
					const float dx = (float)(rect.x + x) - centerX;
					const float dy = (float)(rect.y + y) - centerY;
					const float steps = (std::atan2(dy, dx) + turn) / 6.2831853f * 10.0f;
					const float ray = steps - std::floor(steps);
					const float distance = (dx * dx + dy * dy * 2.0f) / 2600.0f;
					canvas.access(rect.x + x, rect.y + y) = mix(dark, neon, (int)(saturate(1.0f - distance) * (float)glow * ((ray < 0.5f) ? 1.0f : 0.45f)));
				}
			}
			canvas.setClip(rect);
			drawPicture(canvas, prize, (int)centerX, (int)centerY + roundToInt(std::sin((float)mTick * 0.13f) * 2.0f));
			for (int k = 0; k < 9; ++k)		// The shine of the glass wanders over it now and then
			{
				const int x = rect.x + (mTick * 5) % 400 + k;
				canvas.drawLine(Vec2f((float)(x + 10), (float)rect.y), Vec2f((float)(x - 10), (float)(rect.y + rect.height)), 0.5f, rgb(0xffffff), 34);
			}
			const uint32 frame = mix(neon, rgb(0xffffff), 60);
			canvas.fill(Recti(rect.x, rect.y, rect.width, 1), frame);
			canvas.fill(Recti(rect.x, rect.y + rect.height - 1, rect.width, 1), frame);
			canvas.fill(Recti(rect.x, rect.y, 1, rect.height), frame);
			canvas.fill(Recti(rect.x + rect.width - 1, rect.y, 1, rect.height), frame);
			canvas.resetClip();
		}

		std::string BankMachine::getName(const Prize& prize)
		{
			switch (prize.mKind)
			{
				case Prize::Kind::THEME:	return getTheme(prize.mValue).mName;
				case Prize::Kind::PRANK:	return pranks::getName((uint8)prize.mValue);
				case Prize::Kind::BOX:		return "Bonus box";
				default:					return std::to_string(prize.mValue) + ((prize.mValue == 1) ? " voucher" : " vouchers");
			}
		}

		std::string BankMachine::getDescription(const Prize& prize)
		{
			switch (prize.mKind)
			{
				case Prize::Kind::THEME:	return "Gear theme";
				case Prize::Kind::PRANK:	return "New prank";
				case Prize::Kind::BOX:		return "In the Journal";
				default:					return "For the shop";
			}
		}

		void BankMachine::drawPicture(Canvas& canvas, const Prize& prize, int centerX, int centerY)
		{
			if (prize.mKind == Prize::Kind::THEME)
			{
				const Theme& theme = getTheme(prize.mValue);
				const uint32 neons[3] = { theme.mFriends, theme.mRace, theme.mLog };
				for (int k = 0; k < 3; ++k)
					canvas.drawHexagon((float)(centerX - 18 + k * 18), (float)(centerY + ((k == 1) ? 5 : -5)), 11.0f, neons[k], 256, true);
				return;
			}
			const Icon icon = (prize.mKind == Prize::Kind::PRANK) ? (Icon)((int)Icon::PRANK_BOX + prize.mValue) : (prize.mKind == Prize::Kind::BOX) ? Icon::PRANK_BOX : Icon::VOUCHER;
			canvas.drawIcon(icon, centerX - Canvas::ICON_SIZE, centerY - Canvas::ICON_SIZE, 256, 2);
		}
	}
}

#endif
