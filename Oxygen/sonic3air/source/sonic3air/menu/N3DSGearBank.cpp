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
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSPetArt.h"
#include "sonic3air/menu/N3DSSpark.h"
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
				{ false, 0x10c0, 0x0680, Recti(HATCH_X, PODIUM_Y, PODIUM_WIDTH, PODIUM_HEIGHT), 0, 0 }		// One more piece of it, so he looks taller
			};

			// Everything's further to the right there, with room on both sides
			const int DEFENSE_SHIFT = VAULT_SHIFT;

			const uint32 GOLDEN_CAPSULE = 4;			// Which one is the first of them
			const uint32 EMERALD_CAPSULE = 8;
			const int EGG_ROBO = 36;					// See "badniks::getInfo"
			const int VISIT_LENGTHS[5] = { 0, 82, 122, 175, 138 };
			const int LUCKY_SPEED = 2;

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
				if (flash <= 0)
				{
					canvas.drawRows(bitmap, firstRow, rows, x0, y0);
					return;
				}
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


		void BankMachine::open(int vault)
		{
			mVault = (vault >= 0) ? vault : ringbank::get().getCurrentVault();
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
			mSaid.clear();
			mSaidTicks = 0;
			mUpset = 0;
			if (getVaultTheme(mVault).mWelcome[0] != 0)
			{
				mSaid = getVaultTheme(mVault).mWelcome;
				mSaidTicks = 75;
			}
			chooseVisitor();
		}

		void BankMachine::startDefense()
		{
			mShift = DEFENSE_SHIFT;
			mVisitor = Visitor::NONE;
			mLuckyIn = 0;
			mSaid.clear();
			mSaidTicks = 0;
			setMotion(0, 0, 0);
			makeRoom();
			mLevel = 1000.0f;		// All of them are there already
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
			mTurned = Bitmap();
			mMoving = std::vector<uint32>();
			mShift = 0;
			mVisitor = Visitor::NONE;
			mVisitTicks = 0;
			mLuckyRing = 0;
			mActor.release();
			mEggRobo.set(-1);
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
				if (mHasCapsule && mPrepared < EXPLOSION)
					paintCapsule(mCapsule[mPrepared]);
				if (!mHasCapsule)
					RMX_LOG_INFO("Ring Bank: the capsule could not be drawn from the ROM");
				++mPrepared;
				return true;
			}
			if (mVisitor != Visitor::NONE && !mVisitorReady)
			{
				mVisitorReady = (mVisitor == Visitor::SPARK) ? true : (mVisitor == Visitor::EGG_ROBO) ? !mEggRobo.prepare() : !mActor.prepare();
				return !mVisitorReady;
			}
			return false;
		}

		float BankMachine::getGoal() const
		{
			if (isDefended())
				return (mVaultRings <= 0) ? 0.0f : (std::ceil((float)mVaultRings * (float)mPile.size() / (float)mVaultSize) + FALL);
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
			// A lot happens in a heist, but he always gets to finish, with a moment to read it. After that, it's whatever is the newest
			mSpokenTicks = (mSpoken < mLine.length()) ? 0 : (mSpokenTicks + 1);
			const bool waits = (isDefended() && !mLine.empty() && mSpokenTicks < 14);
			if (line != mLine && !waits)
			{
				mLine = line;
				mSpoken = 0;
				mSpokenTicks = 0;
			}
			mSpoken = std::min(mSpoken + 2, mLine.length());
			mShaking = std::max(mShaking - 1, 0);
			mUpset = std::max(mUpset - 1, 0);
			if (mSaidTicks > 0 && --mSaidTicks == 0)
				mSaid.clear();
			stepVisitor();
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
			if (isDefended())
				return mSaid;
			if (mHasPrize)
			{
				if ((ringbank::get().getNumTaken() & 1) != 0)
					return "No, my beautiful non-fungible rings! They've been stolen!";
				static const char* const LINES[4] = { "You broke it! Again! Do you know what a capsule costs?", "My rings! My beautiful rings! And that was MINE!", "THIEF! That was for my birthday!", "Fine, take it. I'll just fill it up again. With YOUR rings!" };
				return LINES[(ringbank::get().getNumTaken() / 2) % 4];
			}
			if (mKicks == 1)
				return "OW! Hands off! And feet off, too!";
			if (mKicks >= 2)
				return "NOT THE BUTTON! It can't take another one!";
			if (!mSaid.empty())
				return mSaid;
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
			mTurned = Bitmap();
			const uint64 startTicks = svcGetSystemTick();
			Bitmap bitmap;
			mMoving.clear();
			if (mVault != 0 || isDefended())
			{
				VaultPicture picture;
				if (!drawVault(mVault, isDefended(), picture))
					RMX_LOG_INFO("Ring Bank: the vault could not be drawn from the ROM");
				mRoom.swap(picture.mRoom);
				mMoving.swap(picture.mMoving);
				RMX_LOG_INFO("Ring Bank: vault " << mVault << " drawn from the ROM in " << (uint32)((svcGetSystemTick() - startTicks) * 1000 / SYSCLOCK_ARM11) << " ms");
			}
			else if (romsprites::drawLevelPieces(FLYING_BATTERY, 0, ROOM, sizeof(ROOM) / sizeof(ROOM[0]), width, ROOM_HEIGHT, bitmap))
			{
				completePodium(bitmap, HATCH_X, PODIUM_Y);
				for (int y = 0; y < ROOM_HEIGHT; ++y)
					for (int x = 0; x < width; ++x)
						mRoom[x + y * width] = bitmap.getPixel(x, y);
				RMX_LOG_INFO("Ring Bank: room drawn from the ROM in " << (uint32)((svcGetSystemTick() - startTicks) * 1000 / SYSCLOCK_ARM11) << " ms");
			}
			else
			{
				RMX_LOG_INFO("Ring Bank: the room could not be drawn from the ROM");
			}

			// The ring around the hatch shows how good the vault is. A door that's made of something else keeps its look, only the rim is painted
			const uint32 level = ringbank::get().getVault(mVault).mLevel;
			if (getHatchColor(level, 0) != 0)
			{
				const bool onlyRim = hasOwnDoor(mVault);
				const int inside = onlyRim ? 58 : 42;
				for (int y = 0; y < 64; ++y)
				{
					for (int x = 0; x < 64; ++x)
					{
						const int distance = (x * 2 - 63) * (x * 2 - 63) + (y * 2 - 63) * (y * 2 - 63);		// Twice as large, squared
						uint32& pixel = mRoom[HATCH_X + mShift + x + (HATCH_Y + y) * width];
						const int r = (int)(pixel & 0xff);
						const int g = (int)(pixel >> 8 & 0xff);
						const int b = (int)(pixel >> 16 & 0xff);
						if (distance > 64 * 64 || distance < inside * inside || (!onlyRim && r < b + 40))
							continue;
						pixel = getHatchColor(level, std::min((r + g + b) * 256 / 600, 255));
					}
				}
			}

			// The pipe along the ceiling: first glass, then metal, and down to the capsule
			for (int y = 0; y < PIPE_SIZE; ++y)
			{
				for (int x = ELBOW_X; x < width - mShift; ++x)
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
					mRoom[mShift + x + (PIPE_Y + y) * width] = color;
				}
			}
			for (int y = PIPE_Y + PIPE_SIZE; y < GLASS_Y; ++y)
			{
				for (int x = 0; x < ELBOW_SIZE; ++x)
					mRoom[mShift + ELBOW_X + x + y * width] = getMetal(x, ELBOW_SIZE);
			}
			for (const int clamp : CLAMPS)
			{
				for (int y = 0; y < PIPE_SIZE + 2; ++y)
				{
					for (int x = 0; x < CLAMP_SIZE; ++x)
						mRoom[mShift + clamp + x + (PIPE_Y - 1 + y) * width] = (x == 0 || x == CLAMP_SIZE - 1) ? OUTLINE : getClamp(y, PIPE_SIZE + 2);
				}
			}
			for (int y = 0; y < 5; ++y)
			{
				for (int x = -1; x <= ELBOW_SIZE; ++x)
					mRoom[mShift + ELBOW_X + x + (PIPE_Y + PIPE_SIZE + y) * width] = (y == 0 || y == 4) ? OUTLINE : getClamp(x + 1, ELBOW_SIZE + 2);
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
			return (phase < DROP_TICKS && mLevel >= FALL && mLevel >= getGoal() && !isDefended() && !ringbank::isFull() && !mHasPrize) ? (phase + 1) : 0;
		}

		int BankMachine::getGlint() const
		{
			const int phase = mTick % GLINT_PERIOD;
			return (phase < GLINT_TICKS && mLevel >= FALL + 1.0f) ? (phase + 1) : 0;
		}

		void BankMachine::drawRing(Canvas& canvas, int x0, int y0, int frame, const Recti& clip) const
		{
			const Bitmap& ring = mRings[frame & 15];
			canvas.drawRows(ring, 0, ring.getHeight(), x0 - 1, y0 - 1, &clip);
		}

		void BankMachine::drawScrolled(Canvas& canvas, const Recti& rect, int scroll) const
		{
			if (mRoom.empty())
				return;
			const int WIDTH = Canvas::WIDTH;
			const int top = std::max(rect.y, ROOM_Y + 0);
			const int bottom = std::min(rect.y + rect.height, ROOM_Y + ROOM_HEIGHT);
			const Gimmick gimmick = mMoving.empty() ? Gimmick::NONE : getVaultTheme(mVault).mGimmick;
			for (int y = top; y < bottom; ++y)
			{
				const uint32* room = &mRoom[(size_t)((y - ROOM_Y) * WIDTH)];
				uint32* target = &canvas.access(0, y);
				const bool isBelt = (gimmick == Gimmick::BELT && y - ROOM_Y >= VAULT_FLOOR_Y);
				if (isBelt)
				{
					const uint32* belt = &mMoving[(size_t)((y - ROOM_Y - VAULT_FLOOR_Y) * BELT_WIDTH)];
					for (int x = 0; x < WIDTH; ++x)
						target[x] = belt[(x + scroll) & (BELT_WIDTH - 1)];
					continue;
				}
				const bool hasSky = (gimmick == Gimmick::WIND);
				if (hasSky)
				{
					const uint32* sky = &mMoving[(size_t)((y - ROOM_Y) * SKY_WIDTH)];
					for (int x = 0; x < WIDTH; ++x)
						target[x] = sky[(x + mSkyMotion + scroll / 4) & (SKY_WIDTH - 1)];
				}
				for (int x = 0; x < WIDTH; )
				{
					const int place = (x + scroll) % (WIDTH * 2);
					const bool mirrored = (place >= WIDTH);
					const int count = std::min((mirrored ? (WIDTH * 2) : WIDTH) - place, WIDTH - x);
					if (!mirrored && !hasSky)
					{
						memcpy(&target[x], &room[place], (size_t)count * 4);
					}
					else
					{
						const uint32* source = mirrored ? &room[WIDTH * 2 - 1 - place] : &room[place];
						const int step = mirrored ? -1 : 1;
						for (int k = 0; k < count; ++k, source += step)
						{
							if (!hasSky || (*source >> 24) != 0)
								target[x + k] = *source;
						}
					}
					x += count;
				}
			}
		}

		void BankMachine::drawRoom(Canvas& canvas, const Recti& rect) const
		{
			if (mRoom.empty())
				return;
			const int top = std::max(rect.y, ROOM_Y + 0);
			const int bottom = std::min(rect.y + rect.height, ROOM_Y + ROOM_HEIGHT);
			const Gimmick gimmick = mMoving.empty() ? Gimmick::NONE : getVaultTheme(mVault).mGimmick;
			for (int y = top; y < bottom; ++y)
			{
				const uint32* room = &mRoom[rect.x + (y - ROOM_Y) * Canvas::WIDTH];
				uint32* target = &canvas.access(rect.x, y);
				if (gimmick == Gimmick::WIND)
				{
					// Only a few longer stretches of each: the sky first, then what's in front of it
					const uint32* sky = &mMoving[(size_t)((y - ROOM_Y) * SKY_WIDTH)];
					const int from = (rect.x + mSkyMotion) & (SKY_WIDTH - 1);
					const int count = std::min(SKY_WIDTH - from, rect.width);
					memcpy(target, &sky[from], (size_t)count * 4);
					if (count < rect.width)
						memcpy(target + count, sky, (size_t)(rect.width - count) * 4);
					const uint32* const end = room + rect.width;
					const uint32* pixel = room;
					while (pixel < end)
					{
						while (pixel < end && (*pixel >> 24) == 0)
							++pixel;
						const uint32* first = pixel;
						while (pixel < end && (*pixel >> 24) != 0)
							++pixel;
						if (pixel != first)
							memcpy(target + (first - room), first, (size_t)(pixel - first) * 4);
					}
				}
				else if (gimmick == Gimmick::BELT && y - ROOM_Y >= VAULT_FLOOR_Y)
				{
					const uint32* belt = &mMoving[(size_t)((y - ROOM_Y - VAULT_FLOOR_Y) * BELT_WIDTH)];
					for (int x = 0; x < rect.width; ++x)
						target[x] = belt[(rect.x + x - mBeltMotion) & (BELT_WIDTH - 1)];
				}
				else
				{
					memcpy(target, room, (size_t)rect.width * 4);
				}
			}
			if (gimmick == Gimmick::LIFT)
			{
				// It hangs on two rods
				const int rodsX = (LIFT_WIDTH - 32) / 2;
				for (int y = 0; y < mLiftY + LIFT_HEIGHT; ++y)
				{
					const bool rods = (y < mLiftY);
					const uint32* source = &mMoving[(size_t)((rods ? (y % LIFT_HEIGHT) : (y - mLiftY)) * BELT_WIDTH + (rods ? LIFT_ROD_X : 0))];
					for (int x = 0; x < (rods ? 32 : LIFT_WIDTH); ++x)
					{
						if ((source[x] >> 24) != 0)
							canvas.access(LIFT_X + (rods ? rodsX : 0) + x, ROOM_Y + y) = source[x];
					}
				}
			}
		}

		void BankMachine::drawTank(Canvas& canvas, const Recti& rect)
		{
			if (mPrepared <= BUTTON || !mHasCapsule)
				return;
			const int shake = (mShaking == 0) ? 0 : ((mTick & 1) ? 1 : -1) * std::min(1 + mShaking / 3, 3);
			const bool full = !isDefended() && ringbank::isFull() && !mHasPrize && mSinceBurst > BURST_TICKS;
			const bool blink = full && (mTick / 5) % 2 == 0;
			const int centerX = CAPSULE_X + mShift + shake;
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
			const int hatchX = HATCH_X + mShift;
			const bool upset = (mHasPrize || mKicks > 0 || mShaking > 0 || mUpset > 0);
			if (!mRoom.empty())
			{
				const float turn = upset ? ((float)mTick * 0.39269908f) : (std::floor(std::sin((float)mTick * 0.035f) * 16.0f) * 0.19634954f);		// In steps, like a sprite
				// It mostly stands still, so what was turned last is kept
				const float cosine = std::cos(turn);
				const float sine = std::sin(turn);
				const bool isNew = (mTurned.empty() || mTurn != turn);
				if (isNew)
				{
					mTurn = turn;
					mTurned.create(44, 44);
					mTurned.clear(0);
				}
				for (int y = -22; isNew && y < 22; ++y)
				{
					for (int x = -22; x < 22; ++x)
					{
						const float dx = (float)x + 0.5f;
						const float dy = (float)y + 0.5f;
						if (dx * dx + dy * dy >= 21.0f * 21.0f)
							continue;
						const int sourceX = hatchX + 32 + (int)std::floor(dx * cosine + dy * sine);
						const int sourceY = HATCH_Y + 32 + (int)std::floor(dy * cosine - dx * sine);
						mTurned.setPixel(x + 22, y + 22, mRoom[sourceX + sourceY * Canvas::WIDTH]);
					}
				}
				canvas.drawRows(mTurned, 0, 44, hatchX + 10, ROOM_Y + HATCH_Y + 10);

				if (ringbank::get().ownsVault(mVault))		// The heist of the day can be in any
					canvas.drawLabel(Recti(hatchX, ROOM_Y + 24, 64, 14), "LV " + std::to_string(ringbank::get().getVault(mVault).mLevel), rgb(0xfcfcfc));

				// Rings roll through the pipe, as long as there's some room left for them. They go behind its clamps
				if (!isDefended() && !ringbank::isFull() && !mHasPrize && mSinceBurst > BURST_TICKS)
				{
					const Recti glass(PIPE_GLASS_X, ROOM_Y + PIPE_Y + 1, rect.x + rect.width - PIPE_GLASS_X, PIPE_SIZE - 2);
					for (int k = 0; k < 4; ++k)
						drawRing(canvas, rect.x + rect.width - ((mTick * 2 + k * 30) % 120), glass.y, ((mTick + k * 3) / 2) & 7, glass);
					if (mLuckyRing > 0)
					{
						// It shines in all colors, and leaves a trail of sparks
						static const uint32 COLORS[4] = { rgb(0xfc90d8), rgb(0x90fcfc), rgb(0x90fc90), rgb(0xfcfcfc) };
						const Recti place = getLuckyRect();
						const int x = place.x + place.width / 2 - 8;
						canvas.setClip(glass);
						for (int column = -26; column <= 26; ++column)
						{
							for (int row = 0; row < glass.height; ++row)
								canvas.blend(x + 8 + column, glass.y + row, COLORS[mTick / 2 % 4], 200 - std::abs(column) * 7);
						}
						for (int k = 0; k < 4; ++k)
						{
							const int sparkX = x + 18 + k * 9 + (mTick * 5 + k * 3) % 5;
							const int sparkY = glass.y + 3 + (mTick * 3 + k * 7) % 10;
							const int size = ((mTick + k) % 3 == 0) ? 2 : 1;
							for (int i = -size; i <= size; ++i)
							{
								canvas.blend(sparkX + i, sparkY, COLORS[(mTick + k) % 4], 255);
								canvas.blend(sparkX, sparkY + i, COLORS[(mTick + k) % 4], 255);
							}
						}
						const Bitmap& ring = mRings[(mTick / 2) & 7];
						for (int row = 0; row < ring.getHeight(); ++row)
						{
							for (int column = 0; column < ring.getWidth(); ++column)
							{
								const uint32 pixel = ring.getPixel(column, row);
								if ((pixel >> 24) != 0)
									canvas.blend(x - 1 + column, glass.y - 1 + row, mix(pixel, COLORS[mTick / 2 % 4], ((pixel & 0xff) > 0x80) ? 170 : 40), 255);
							}
						}
						canvas.setClip(rect);
					}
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
			const int face = upset ? (2 + (mShaking > 0 || mUpset > 0 ? mTick : mTick / 2) % 2) : speaking ? ((mTick / 3) % 2) : 0;
			if (mHasRobotnik && !mIsAway && face < mPreparedFaces && !mRobotnik[face].empty())
			{
				const int shaking = (mShaking > 0 || mUpset > 0) ? (((mTick & 1) != 0) ? 1 : -1) : 0;
				canvas.drawBitmap(mRobotnik[face], hatchX + 32 - mRobotnik[0].getWidth() / 2 + mOrigins[0].x - mOrigins[face].x + shaking, ROOM_Y + PODIUM_Y - mRobotnik[0].getHeight() + mOrigins[0].y - mOrigins[face].y);
			}
			canvas.resetClip();
			drawBurst(canvas, rect);		// Some of it flies up to here
		}

		// ----- Visitors -----

		void BankMachine::chooseVisitor()
		{
			// Not each time, so it stays something special
			uint32 random = (uint32)(svcGetSystemTick() >> 8);
			const auto next = [&random](int range)  { random = random * 1103515245 + 12345; return (int)((random >> 16) & 0x7fff) % range; };
			mVisitor = Visitor::NONE;
			mVisitorReady = false;
			mVisitTicks = 0;
			mVisitIn = 50 + next(100);
			mLuckyRing = 0;
			mLuckyIn = (ringbank::isLuckyRingOpen() && next(100) < 40) ? (75 + next(250)) : 0;
			mSparkCaught = 0;
			if (next(100) < 10)
			{
				// A small one, with eyes. Somebody has to look after the wiring
				mVisitor = Visitor::SPARK;
				mVisitorX = 9.0f;		// In the corner next to the capsule, there's nothing in front of it
				for (int k = 0; k < 3 && mSparkFrames[k].empty(); ++k)
					mSparkFrames[k] = makeSpark(k);
			}
			else if (next(100) < 65)
			{
				mVisitor = (Visitor)(1 + next(3));
				if (mVisitor == Visitor::EGG_ROBO)
					mEggRobo.set(EGG_ROBO);
				else
					mActor.set((mVisitor == Visitor::TAILS) ? Character::TAILS : Character::KNUCKLES, false);
			}
		}

		void BankMachine::stepVisitor()
		{
			if (isDefended())
				return;
			const bool calm = (!mHasPrize && mKicks == 0 && mSinceBurst > BURST_TICKS);

			if (mLuckyRing > 0)
			{
				mLuckyRing += LUCKY_SPEED;
				if (mLuckyRing > 192 - PIPE_GLASS_X + 24 || ringbank::isFull() || !calm)
					mLuckyRing = 0;
			}
			else if (mLuckyIn > 0 && calm && !ringbank::isFull() && --mLuckyIn == 0)
			{
				mLuckyRing = 1;
				gearsounds::play(gearsounds::Sound::PING);
			}

			if (mVisitor == Visitor::NONE || !mVisitorReady)
				return;
			if (mVisitTicks == 0 && (!calm || --mVisitIn > 0))
				return;
			++mVisitTicks;
			const int tick = mVisitTicks;
			switch (mVisitor)
			{
				case Visitor::SPARK:
				{
					if (mSparkCaught > 0)
					{
						// Down to the floor, two hops, and off
						if (++mSparkCaught > 34)
							mVisitorX -= 6.0f;
						if (mSparkCaught == 30)
							mSaid = "It works for BOTH of us?! Hmpf. Nice wiring, though.";
						mVisitTicks = (mSparkCaught > 85) ? VISIT_LENGTHS[(int)Visitor::SPARK] : 1;
						break;
					}
					if (tick == 34)
						mSaid = "Hm? Is that a loose wire up there?";
					if (tick == 72)
						mSaid = "It has EYES! I'm calling the electrician!";
					break;
				}

				case Visitor::TAILS:
				{
					// Just wants to have a look at how it works
					mVisitorX = (tick < 14) ? (float)(-24 + tick * 3) : (tick < 64) ? 15.0f : (float)(15 - (tick - 64) * 5);
					if (tick == 30)
						mSaid = "Is somebody there? I heard... tails.";
					if (tick == 54)
					{
						mSaid = "FOX! Fingers off my technology! SHOO!";
						mUpset = 16;
						gearsounds::play(gearsounds::Sound::SQUEAK);
					}
					break;
				}

				case Visitor::KNUCKLES:
				{
					mVisitorX = (tick < 41) ? (float)(-24 + tick * 3) : (tick < 98) ? 99.0f : (float)(99 - (tick - 98) * 6);
					if (tick == 48)
						mSaid = "Knuckles! Guard this for me. It's, uh... an emerald.";
					if (tick == 84)
						mSaid = "No, you can't see it. No, it isn't round. GUARD!";
					break;
				}

				default:
				{
					// Sweeps up the ring dust, back and forth
					const int sweep = (tick - 24) % 80;
					mVisitorX = (tick < 24) ? (float)(-44 + tick * 3) : (tick > 144) ? (float)(28 - (tick - 144) * 3) : (float)(28 + ((sweep < 40) ? sweep : (80 - sweep)) * 3 / 2);
					if (tick == 30)
						mSaid = "Egg Robo! There's ring dust EVERYWHERE!";
					if (tick == 100)
						mSaid = "You missed a spot. And the airship is next.";
					break;
				}
			}
			if (mVisitTicks >= VISIT_LENGTHS[(int)mVisitor])
			{
				mVisitor = Visitor::NONE;
				mVisitTicks = 0;
				mSaid.clear();
			}
		}

		void BankMachine::drawVisitor(Canvas& canvas) const
		{
			if (!hasVisitor())
				return;
			canvas.setClip(Recti(0, ROOM_Y + 4, 190, ROOM_HEIGHT - 6));
			const int x = roundToInt(mVisitorX);
			const int tick = mVisitTicks;
			const int floor = ROOM_Y + FLOOR_Y;
			if (mVisitor == Visitor::SPARK)
			{
				const int ceiling = ROOM_Y + 4;
				if (mSparkCaught > 0)
				{
					const int fallen = mSparkCaught * mSparkCaught * 2;
					const int hop = (mSparkCaught > 12) ? std::abs(roundToInt(std::sin((float)(mSparkCaught - 12) * 0.45f) * 9.0f)) : 0;
					const int y = std::min(ceiling - 8 + fallen, floor - n3dsspark::HEIGHT) - hop;
					const bool runs = (mSparkCaught > 34);
					drawSprite(canvas, mSparkFrames[runs ? (1 + mSparkCaught / 2 % 2) : 0], x, y, runs);
				}
				else
				{
					// Only its head, upside down, and it looks around
					const int shown = std::min({ (tick - 1) * 2, 15, std::max(SPARK_LEAVES + 8 - tick, 0) * 2 });
					const int side = (tick > 20 && tick < 30) ? 1 : (tick > 50 && tick < 62) ? -1 : 0;
					const bool blinks = (tick % 23 < 2);
					const Bitmap& bitmap = mSparkFrames[0];
					for (int row = 0; row < bitmap.getHeight(); ++row)
					{
						const int fromY = bitmap.getHeight() - 1 - row;
						for (int column = 0; column < bitmap.getWidth(); ++column)
						{
							uint32 pixel = bitmap.getPixel(column, fromY);
							if (blinks && (pixel == 0xffffffff || pixel == 0xff281828) && fromY != 8)
								pixel = 0xff4678e8;
							const int targetY = ceiling + shown - bitmap.getHeight() + row;
							if ((pixel >> 24) != 0 && targetY >= ceiling)
								canvas.blend(x + side + column, targetY, pixel, 255);
						}
					}
					// It is one, after all
					for (int k = 0; k < 3; ++k)
					{
						if ((tick + k * 5) % 11 < 4)
							canvas.blend(x + 10 + (int)std::lround(std::cos((float)(tick / 4 + k * 2)) * 14.0f), ceiling + shown / 2 + (k * 7 + tick) % 12, rgb(0xfce890), 255);
					}
				}
			}
			else if (mVisitor == Visitor::EGG_ROBO)
			{
				const bool toRight = (tick < 24) || (tick <= 144 && (tick - 24) % 80 < 40);
				const int bob = roundToInt(std::sin((float)tick * 0.35f) * 2.0f);
				const int side = toRight ? 1 : -1;
				const int y = floor - 40 + bob;
				// The broom, held out in front
				const int tipX = x + side * (27 + (tick / 2) % 3 * 3);
				for (int k = -1; k <= 1; ++k)
					canvas.drawLine(Vec2f((float)(x + side * 17 + k), (float)(y - 12)), Vec2f((float)(tipX + k), (float)(floor - 7)), 0.6f, (k == 0) ? rgb(0xb46c24) : OUTLINE);
				for (int row = 0; row < 7; ++row)
				{
					for (int column = -3 - row / 2; column <= 3 + row / 2; ++column)
						canvas.blend(tipX + column, floor - 7 + row, (row == 0) ? rgb(0x902400) : ((column + 8) % 2 == 0) ? rgb(0xfcd848) : rgb(0xd89000), 255);
				}
				for (int k = 0; k < 2; ++k)
				{
					const int age = (tick + k * 4) % 8;
					if (age < 6)
						drawPuff(canvas, tipX + side * (6 + age * 2 + k * 3), floor - 3 - age, 1 + age / 3, rgb(0xd8d8fc), rgb(0x9090b4));
				}
				const int frame = (tick / 2) % 2;
				const Bitmap& bitmap = mEggRobo.mFrames[frame];
				if (!bitmap.empty() && !mEggRobo.mFrames[0].empty())
				{
					// Both frames lined up by their origins
					const int width = mEggRobo.mFrames[0].getWidth();
					const int offsetX = mEggRobo.mOrigins[0].x - mEggRobo.mOrigins[frame].x;
					const int left = toRight ? (width - offsetX - bitmap.getWidth()) : offsetX;
					drawSprite(canvas, bitmap, x - width / 2 + left, y - mEggRobo.mFrames[0].getHeight() / 2 + mEggRobo.mOrigins[0].y - mEggRobo.mOrigins[frame].y, toRight);
				}
			}
			else
			{
				const Moves& moves = getMoves(mActor.getCharacter());
				const bool isTails = (mVisitor == Visitor::TAILS);
				const int arrived = isTails ? 14 : 41;
				const int leaves = isTails ? 64 : 98;
				const int y = floor - 19;
				if (tick < arrived)
				{
					mActor.draw(canvas, x, y, moves.mWalk[tick / 2 % 8], false);
				}
				else if (tick >= leaves)
				{
					mActor.draw(canvas, x, y, moves.mRun[tick % 4], true);
				}
				else if (isTails && tick >= 54)
				{
					const int jump = std::max(12 - (tick - 58) * (tick - 58), 0);		// What a fright
					mActor.draw(canvas, x, y - jump, moves.mHurt, false);
				}
				else
				{
					const bool impatient = (!isTails && tick >= 62);
					mActor.drawTails(canvas, x, y, tick * 4, false, !isTails);
					mActor.draw(canvas, x, y, impatient ? moves.mCheer[tick / 3 % 4] : moves.mStand, !isTails && tick < 72);
				}
			}
			canvas.resetClip();
		}

		Recti BankMachine::getSparkRect() const
		{
			return Recti(roundToInt(mVisitorX) - 6, ROOM_Y, n3dsspark::WIDTH + 12, 32);
		}

		void BankMachine::catchSpark()
		{
			mSparkCaught = 1;
			mSaid = "Wait. You KNOW that thing?!";
			mUpset = 16;
		}

		Recti BankMachine::getLuckyRect() const
		{
			return Recti(192 - mLuckyRing - 18, ROOM_Y - 2, 36, PIPE_SIZE + 16);
		}

		void BankMachine::takeLuckyRing()
		{
			if (mLuckyRing == 0)
				return;
			mLuckyRing = 0;
			mSaid = "My LUCKY RING! I was saving that one! Give it back!";
			mSaidTicks = 70;
			mUpset = 30;
		}

		// ----- Capsules -----

		int BankMachine::getTier() const
		{
			if (mVault != 0)
				return 3;
			const uint32 taken = ringbank::get().getNumTaken();
			return (taken >= EMERALD_CAPSULE) ? 2 : (taken >= GOLDEN_CAPSULE) ? 1 : 0;
		}

		void BankMachine::paintCapsule(Bitmap& bitmap) const
		{
			const int tier = getTier();
			if (tier == 0)
				return;
			// From dark to light, in the ROM's own steps of colors. Each emerald is another one of the seven
			static const uint32 GOLD[4] = { rgb(0x482400), rgb(0xb46c00), rgb(0xfcd800), rgb(0xfcfcb4) };
			static const uint32 EMERALDS[7][4] =
			{
				{ rgb(0x003600), rgb(0x009024), rgb(0x24fc48), rgb(0xd8fcd8) },
				{ rgb(0x480048), rgb(0xb400b4), rgb(0xfc6cfc), rgb(0xfcd8fc) },
				{ rgb(0x000048), rgb(0x0048d8), rgb(0x48b4fc), rgb(0xd8fcfc) },
				{ rgb(0x480000), rgb(0xd80000), rgb(0xfc6c48), rgb(0xfcd8d8) },
				{ rgb(0x004848), rgb(0x009090), rgb(0x24fcfc), rgb(0xfcfcfc) },
				{ rgb(0x482400), rgb(0xd86c00), rgb(0xfcb424), rgb(0xfcfcb4) },
				{ rgb(0x484848), rgb(0x9090b4), rgb(0xd8d8fc), rgb(0xfcfcfc) }
			};
			const uint32* colors = (tier == 3) ? getVaultTheme(mVault).mCapsule : (tier == 1) ? GOLD : EMERALDS[(ringbank::get().getNumTaken() - EMERALD_CAPSULE) % 7];
			for (int y = 0; y < bitmap.getHeight(); ++y)
			{
				for (int x = 0; x < bitmap.getWidth(); ++x)
				{
					const uint32 pixel = bitmap.getPixel(x, y);
					const int r = (int)(pixel & 0xff);
					const int g = (int)(pixel >> 8 & 0xff);
					const int b = (int)(pixel >> 16 & 0xff);
					// Only the bare metal, not the stripes and lamps; the outline stays as well
					if ((pixel >> 24) == 0 || std::abs(r - g) > 20 || b < r || b - r > 80 || b < 0x40)
						continue;
					const int light = clamp((r + g + b) / 3 - 40, 0, 209);
					const int step = std::min(light / 70, 2);
					bitmap.setPixel(x, y, mix(colors[step], colors[step + 1], (light - step * 70) * 256 / 70));
				}
			}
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
