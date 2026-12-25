/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Golden Vaults, acts that are made up anew each time (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSGoldVault.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>


namespace n3ds
{
	namespace goldvault
	{
		namespace
		{
			const uint8_t MONITOR = 0x01;
			const uint8_t SPRING = 0x07;
			const uint8_t SPIKES = 0x08;
			const uint8_t STAR_POST = 0x34;
			const uint8_t GIANT_RING = 0x85;
			const uint8_t SPIKEBONKER = 0xa4;
			const uint8_t RED_SPRING = 0x00;
			const uint8_t YELLOW_SPRING = 0x02;

			const int START_Y = 19 * PIECE + 64;		// Where Death Egg 1 starts
			const int HIGHEST = 7 * PIECE;
			const int LOWEST = 27 * PIECE;
			const int RED_REACH = 460;					// How far up a spring brings everybody, with some to spare
			const int YELLOW_REACH = 200;
			const int STEP = 64;						// A jump

			const char* const PICTURES[NUM_PICTURES][9] =
			{
				{ "......#......", ".....###.....", ".....###.....", "#############", "..#########..", "...#######...", "...#######...", "..###...###..", "..#.......#.." },		// A star
				{ "..###...###..", ".#####.#####.", "#############", "#############", ".###########.", "..#########..", "...#######...", ".....###.....", "......#......" },		// A heart
				{ "...#######...", "..#.......#..", ".#..#...#..#.", "#...#...#...#", "#...........#", "#..#.....#..#", ".#..#####..#.", "..#.......#..", "...#######..." },		// A smile
				{ "....#####....", "..###...###..", ".##.......##.", "##.........##", "##.........##", "##.........##", ".##.......##.", "..###...###..", "....#####...." },		// A giant ring made of rings
				{ "..#.......#..", "..##.....##..", "..#########..", ".##.#####.##.", ".##..###..##.", "#############", "..####.####..", "...#.....#...", "....#####...." },		// A cat, or a certain fox
				{ "...#######...", "..#########..", ".##..###..##.", ".##..###..##.", "..####.####..", "#############", "##.#######.##", "#..#.###.#..#", "....#...#...." },	// Somebody with a moustache
				{ "......#......", "..#...#...#..", "...#..#..#...", "....#.#.#....", "#############", "....#.#.#....", "...#..#..#...", "..#...#...#..", "......#......" },		// A spark, for those who find it
				{ "..#########..", ".###########.", "##.##.#.##.##", "#############", ".##.##.##.##.", "..#########..", "...#######...", "....#####....", "......#......" },		// An emerald
				{ "...###.......", "..#####......", "..#####......", "..#####..##..", "...###..####.", "#############", "############.", ".####...###..", "..##.....#..." }		// A sneaker
			};

			struct Random
			{
				uint32_t mState;
				explicit Random(uint32_t seed) : mState((seed ^ 0x474f4c44u) * 2654435761u | 1)  { for (int k = 0; k < 4; ++k) next(); }
				uint32_t next()
				{
					mState ^= mState << 13;
					mState ^= mState >> 17;
					mState ^= mState << 5;
					return mState >> 4;
				}
				int get(int range)					{ return (int)(next() % (uint32_t)range); }
				int between(int from, int to)		{ return from + get(to - from + 1); }
				bool chance(int percent)			{ return get(100) < percent; }
			};

			class Builder
			{
			public:
				Builder(Vault& vault, uint32_t seed) : mVault(vault), mRandom(seed) {}

				Vault& mVault;
				Random mRandom;
				int mY = START_Y;			// The floor right now
				int mClear = 224;			// How high it is at least

			public:
				inline int getX() const  { return mVault.getWidth(); }

				void add(uint8_t floor, int row, int top, int clear)
				{
					Column column;
					column.mFloorRow = (int8_t)row;
					column.mFloor = floor;
					const int height = top - std::max(clear, mClear);
					column.mCeiling = (height % PIECE >= 64) ? 0x03 : 0x05;
					column.mCeilingRow = (int8_t)(height / PIECE - ((column.mCeiling == 0x05) ? 1 : 0));
					mVault.mColumns.push_back(column);
				}
				// A second floor over the next pieces, "height" above this one
				int getBalcony(int height) const
				{
					const int top = (mY - height) / PIECE * PIECE + 96;		// They only come at every 128 pixels
					return (mY - top < 136) ? (top - PIECE) : top;			// Enough room below
				}
				void addBalcony(int top)
				{
					mVault.mColumns.back().mMiddleRow = (int8_t)(top / PIECE);
				}
				void flat(int count = 1, int clear = 0)
				{
					static const uint8_t PIECES[4] = { 0x04, 0x2e, 0x02, 0x2d };
					for (int k = 0; k < count; ++k)
						add(PIECES[(mY % PIECE) / 32], mY / PIECE, mY, clear);
				}
				void up(int count, int clear = 0)
				{
					static const uint8_t PIECES[4] = { 0x2f, 0x24, 0x23, 0x22 };
					for (int k = 0; k < count; ++k)
					{
						const int height = (mY - 1) % PIECE + 1;		// 32 to 128
						add(PIECES[height / 32 - 1], (mY - 1) / PIECE, mY - 32, clear);
						mY -= 32;
					}
				}
				void down(int count, int clear = 0)
				{
					static const uint8_t PIECES[4] = { 0x1a, 0x1b, 0x1c, 0x1d };
					for (int k = 0; k < count; ++k)
					{
						add(PIECES[(mY % PIECE) / 32], mY / PIECE, mY, clear);
						mY += 32;
					}
				}

				// Positions from the start of the next piece, and up from the floor there
				void object(int x, int up, uint8_t type, uint8_t subtype)
				{
					Object object;
					object.mX = getX() + x;
					object.mY = mY - up;
					object.mType = type;
					object.mSubtype = subtype;
					mVault.mObjects.push_back(object);
				}
				void spring(int x, bool red)		{ object(x, 8, SPRING, red ? RED_SPRING : YELLOW_SPRING); }
				void spikes(int x)					{ object(x, 16, SPIKES, 0x10); }
				void ring(int x, int up, RingKind kind = RingKind::RING)
				{
					Ring ring;
					ring.mX = getX() + x;
					ring.mY = mY - up;
					ring.mKind = kind;
					mVault.mRings.push_back(ring);
				}
				void row(int x, int up, int count, int step = 24)
				{
					for (int k = 0; k < count; ++k)
						ring(x + k * step, up);
				}
				void block(int x, int up, int width, int height, int step = 20)
				{
					for (int k = 0; k < height; ++k)
						row(x, up + k * step, width, step);
				}
				void arc(int x, int up, int count, int width, int height)
				{
					for (int k = 0; k < count; ++k)
					{
						const float part = (float)k / (float)(count - 1);
						ring(x + (int)(part * (float)width), up + (int)(4.0f * (float)height * part * (1.0f - part)));
					}
				}
				void column(int x, int up, int count, int step = 24)
				{
					for (int k = 0; k < count; ++k)
						ring(x, up + k * step);
				}
				// Along the floor of what was built since "startX"
				void trail(int startX, int up, int step = 24)
				{
					for (int x = startX + 12; x < getX() - 8; x += step)
					{
						Ring ring;
						ring.mX = x;
						ring.mY = getFloor(mVault.mColumns[(size_t)(x / PIECE)], x % PIECE) - up;
						mVault.mRings.push_back(ring);
					}
				}

				bool canGoUp(int height) const		{ return mY - height >= HIGHEST; }
				bool canGoDown(int height) const	{ return mY + height <= LOWEST; }

				bool room(Room which);
			};

			bool Builder::room(Room which)
			{
				const int startX = getX();
				switch (which)
				{
					case Room::HILLS:
					{
						if (!canGoUp(200) || !canGoDown(200))
							return false;
						const int count = mRandom.between(2, 3);
						bool goesUp = mRandom.chance(50);
						for (int k = 0; k < count; ++k)
						{
							const int length = mRandom.between(1, 3);
							goesUp ? up(length) : down(length);
							if (mRandom.chance(60))
								flat();
							goesUp = !goesUp;
						}
						trail(startX, 18);
						if (mRandom.chance(50))
							trail(startX, 42, 48);
						break;
					}

					case Room::STAIRS_UP:
					{
						const int count = mRandom.between(3, 5);
						if (!canGoUp(count * STEP))
							return false;
						for (int k = 0; k < count; ++k)
						{
							mY -= STEP;
							if (k == 1 && mRandom.chance(50))
								object(90, 60, SPIKEBONKER, 0x20);
							block(28, 18, 4, 1 + k % 2);
							flat();
						}
						break;
					}

					case Room::STAIRS_DOWN:
					{
						const int count = mRandom.between(3, 5);
						const int step = mRandom.chance(50) ? 64 : 96;
						if (!canGoDown(count * step))
							return false;
						for (int k = 0; k < count; ++k)
						{
							const int high = mClear + step;
							mY += step;
							arc(-30, step + 20, 5, 90, 26);
							row(40, 18, 4);
							flat(1, high);
						}
						break;
					}

					case Room::SHAFT:
					{
						const int height = 32 * mRandom.between(8, 13);		// 256 to 416
						if (!canGoUp(height + 64))
							return false;
						spring(104, true);
						column(104, 52, height / 28, 28);
						if (mRandom.chance(50))
							column(74, 80, height / 40, 40);
						flat(1, height + mClear);
						mY -= height;
						row(12, 18, 9);
						flat(2);
						break;
					}

					case Room::PILLARS:
					{
						// A lower lane between them, with springs that bring back whoever falls in
						if (!canGoDown(192))
							return false;
						const int count = mRandom.between(2, 4);
						const int high = mY;
						for (int k = 0; k < count; ++k)
						{
							arc(-20, 34, 7, 168, 44);
							mY = high + 160;
							spring(112, false);
							row(16, 18, 4, 20);
							flat(1, 160 + mClear);
							mY = high;
							if (mRandom.chance(35))
								ring(64, 40, RingKind::BIG);
							else
								row(28, 18, 4);
							flat();
						}
						break;
					}

					case Room::SLIDE:
					{
						const int length = mRandom.between(5, 9);
						if (!canGoDown(length * 32))
							return false;
						flat();
						down(length);
						trail(startX + PIECE, 18, 20);
						trail(startX + PIECE, 40, 40);
						block(20, 18, 11, 3);
						flat(2);
						break;
					}

					case Room::SPIKES:
					{
						const int count = mRandom.between(2, 4);
						for (int k = 0; k < count; ++k)
						{
							spikes(64);
							arc(-8, 40, 7, 144, 56);
							flat();
							row(28, 18, 4);
							flat();
						}
						break;
					}

					case Room::TUNNEL:
					{
						const int length = mRandom.between(4, 6);
						const int before = mClear;
						mClear = 96;
						block(10, 18, length * PIECE / 20 - 1, mRandom.chance(40) ? 3 : 2);
						flat(length);
						mClear = before;
						break;
					}

					case Room::TREASURE:
					{
						block(72, 22, 13, 5);
						spring(24, false);
						ring(24, 190, RingKind::BIG);
						ring(360, 40, RingKind::BIG);
						flat(3, 320);
						break;
					}

					case Room::CANYON:
					{
						const int depth = mRandom.between(3, 4);
						if (!canGoDown(depth * 32))
							return false;
						arc(20, 30, 14, (depth * 2 + 1) * PIECE - 40, 60);
						down(depth, 288);
						block(24, 18, 5, 3);
						flat(1, 288);
						up(depth, 288);
						trail(startX, 18, 32);
						break;
					}

					case Room::SPRINGS:
					{
						const int count = mRandom.between(3, 5);
						for (int k = 0; k < count; ++k)
						{
							const bool red = mRandom.chance(30);
							spring(64, red);
							column(64, 48, red ? 13 : 7, 26);
							if (red)
								ring(64, 400, RingKind::BIG);
							else
								arc(28, 206, 4, 72, 12);
							flat(1, 448);
						}
						break;
					}

					case Room::NOOK:
					{
						flat();
						mY -= STEP;
						object(64, 16, MONITOR, 0x03);
						ring(64, 74, RingKind::BIG);
						flat();
						mY += STEP;
						row(16, 18, 5);
						flat();
						break;
					}

					case Room::TEETH:
					{
						const int count = mRandom.between(3, 5);
						for (int k = 0; k < count; ++k)
						{
							mY -= STEP;
							if (k % 2 == 1)
								ring(64, 36, RingKind::BIG);
							else
								row(28, 18, 4);
							flat(1, 256);
							mY += STEP;
							block(28, 18, 4, 3);
							flat(1, 256);
						}
						break;
					}

					case Room::ALLEY:
					{
						ring(70, 34, RingKind::FRENZY);
						flat();
						row(0, 18, 25, 20);
						row(10, 38, 24, 20);
						flat(4);
						break;
					}

					case Room::BALCONY:
					{
						// A way above and one below
						const int top = getBalcony(230);
						const int height = mY - top;
						const int count = mRandom.between(3, 5);
						const int clear = height + mClear;
						spring(96, true);
						column(96, 48, height / 26 + 2, 26);
						flat(1, clear);
						for (int k = 0; k < count; ++k)
						{
							row(16, 18, 5);
							block(20, height + 18, 5, 3);
							if (k == count - 1)
								ring(96, height + 84, RingKind::BIG);
							flat(1, clear);
							addBalcony(top);
						}
						arc(0, height + 10, 6, 110, 20);
						flat(1, clear);
						break;
					}

					case Room::ISLANDS:
					{
						// From one to the next, and springs below for another try
						const int top = getBalcony(150);
						const int height = mY - top;
						const int count = mRandom.between(2, 4);
						const int clear = height + mClear;
						spring(96, true);
						flat(1, clear);
						for (int k = 0; k < count; ++k)
						{
							if (mRandom.chance(40))
								ring(64, height + 36, RingKind::BIG);
							else
								block(34, height + 18, 4, 2);
							flat(1, clear);
							addBalcony(top);
							arc(-6, height + 30, 7, 140, 44);
							spring(64, true);
							flat(1, clear);
						}
						break;
					}

					case Room::PICTURE:
					{
						const int which = mRandom.get(NUM_PICTURES);
						spring(24, false);
						spring(360, false);
						for (int y = 0; y < 9; ++y)
						{
							for (int x = 0; x < 13; ++x)
							{
								if (PICTURES[which][y][x] == '#')
									ring(72 + x * 20, 30 + (8 - y) * 20);
							}
						}
						flat(3, 416);
						break;
					}

					case Room::GREAT_FALL:
					{
						const int depth = 32 * mRandom.between(20, 28);		// 640 to 896
						if (!canGoDown(depth))
							return false;
						flat();
						ring(-20, 40, RingKind::FRENZY);
						mY += depth;
						for (int k = 0; k * 26 < depth - 140; ++k)
						{
							const float angle = (float)k * 0.42f;
							ring(128 + (int)(std::sin(angle) * 84.0f), 110 + k * 26);
							ring(128 - (int)(std::sin(angle) * 84.0f), 122 + k * 26);
						}
						block(30, 18, 10, 3);
						flat(2, depth + mClear);
						flat();
						break;
					}

					case Room::MONITOR_BANK:
					{
						for (int k = 0; k < 7; ++k)
							object(40 + k * 48, 16, MONITOR, (k == 6) ? 0x04 : 0x03);
						row(28, 60, 15);
						flat(3);
						break;
					}

					case Room::GIANT_RINGS:
					{
						object(192, 76, GIANT_RING, 0x05);
						arc(40, 30, 13, 304, 110);
						arc(70, 30, 11, 244, 90);
						flat(3, 288);
						break;
					}

					case Room::STAMPEDE:
					{
						row(0, 110, 30);
						for (int k = 0; k < 5; ++k)
							object(130 + k * 120, 60, SPIKEBONKER, 0x20);
						flat(6);
						break;
					}

					case Room::SPEEDWAY:
					{
						ring(70, 34, RingKind::FRENZY);
						flat();
						block(0, 18, 70, 2);
						arc(80, 70, 13, 360, 40);
						arc(560, 70, 13, 360, 40);
						arc(1040, 70, 13, 360, 40);
						flat(11);
						break;
					}

					case Room::TOWER:
					{
						const int floors = 3;
						if (!canGoUp(floors * 352))
							return false;
						for (int k = 0; k < floors; ++k)
						{
							spring(104, true);
							column(104, 52, 11, 28);
							column(80, 66, 11, 28);
							flat(1, 352 + mClear);
							mY -= 352;
							ring(20, 40, RingKind::BIG);
							flat();
						}
						const int slideX = getX();
						down(8);
						trail(slideX, 18, 20);
						trail(slideX, 40, 20);
						flat();
						break;
					}

					case Room::DOUBLE_DECKER:
					{
						const int top = getBalcony(230);
						const int height = mY - top;
						const int clear = height + mClear;
						spring(40, true);
						spring(96, true);
						flat(1, clear);
						block(0, 18, 50, 2);
						block(0, height + 18, 50, 3);
						ring(-14, height + 40, RingKind::FRENZY);
						for (int k = 0; k < 8; ++k)
						{
							flat(1, clear);
							addBalcony(top);
						}
						flat(1, clear);
						break;
					}

					case Room::PYRAMID:
					{
						// Up on one side, down on the other
						const int steps = 4;
						if (!canGoUp(steps * STEP))
							return false;
						for (int k = 0; k < steps; ++k)
						{
							mY -= STEP;
							block(28, 18, 4, 2);
							flat(1, 288);
						}
						for (int k = 0; k < 8; ++k)
							row(-14 - k * 10, 60 + (7 - k) * 18, k * 1 + 1, 20);
						ring(-8, 30, RingKind::BIG);
						for (int k = 0; k < steps; ++k)
						{
							mY += STEP;
							block(28, 18, 4, 2);
							flat(1, 288);
						}
						break;
					}

					case Room::WAVES:
					{
						for (int k = 0; k < 6; ++k)
							spring(64 + k * PIECE, (k == 3));
						for (int k = 0; k < 36; ++k)
						{
							const float height = 120.0f + std::sin((float)k * 0.36f) * 70.0f;
							ring(20 + k * 20, (int)height);
							ring(20 + k * 20, (int)height + 22);
						}
						flat(6, 448);
						break;
					}

					default:
						break;
				}
				return true;
			}

			Vault buildOnce(uint32_t seed)
			{
				Vault vault;
				Builder builder(vault, seed);
				Random& random = builder.mRandom;
				vault.mMetal = random.chance(55) ? 0 : (1 + random.get(NUM_METALS - 1));
				static const char* const KINDS[] = { "DIZZY", "ROYAL", "SECRET", "GREEDY", "SNEAKY", "LUCKY", "SHINY", "GRAND", "WONKY", "LOST", "SLEEPY", "GIGGLY", "ANCIENT", "TWISTED", "COZY", "ENDLESS" };
				static const char* const PLACES[] = { "HOARD", "CELLAR", "PALACE", "STASH", "ATTIC", "PANTRY", "ARCHIVE", "GALLERY", "LABYRINTH", "TREASURY", "HALLWAY", "DEN" };
				vault.mName = std::string(KINDS[random.get(16)]) + " " + PLACES[random.get(12)];
				vault.mTwist = random.chance(55) ? Twist::NONE : (Twist)(1 + random.get(NUM_TWISTS - 1));

				builder.flat(3);
				builder.row(-80, 18, 4);

				// Usual rooms, all different ones. Mostly there's a crazy one among them, and with luck two or even three
				const int length = random.between(40, 54);
				const int numCrazy = random.chance(75) ? (random.chance(30) ? (random.chance(25) ? 3 : 2) : 1) : 0;
				uint32_t used = 0;
				int crazy = 0;
				for (int k = 0; k < 40; ++k)
				{
					const int now = (int)vault.mColumns.size();
					if (now >= length && crazy >= numCrazy)
						break;
					const bool wantsCrazy = crazy < numCrazy && now >= 8 + (length - 8) * (crazy * 2 + 1) / (numCrazy * 2 + 1);
					const int room = wantsCrazy ? (NUM_USUAL_ROOMS + random.get(NUM_ROOMS - NUM_USUAL_ROOMS)) : random.get(NUM_USUAL_ROOMS);
					if ((used & (1u << room)) != 0)
						continue;
					const int x = builder.getX();
					if (!builder.room((Room)room))
						continue;		// No space up or down for that one
					used |= 1u << room;
					vault.mRooms.push_back((Room)room);
					if (wantsCrazy)
					{
						vault.mCrazyX.push_back(x);
						++crazy;
					}
					if (random.chance(50))
						builder.flat();
				}

				// The way to the gate
				builder.row(16, 18, 5);
				builder.flat(1);
				vault.mGateX = builder.getX() + 64;
				vault.mGateY = builder.mY - 24;
				builder.object(64, 24, STAR_POST, 0x01);
				builder.flat(5);

				std::sort(vault.mObjects.begin(), vault.mObjects.end(), [](const Object& a, const Object& b)  { return a.mX < b.mX; });
				std::sort(vault.mRings.begin(), vault.mRings.end(), [](const Ring& a, const Ring& b)  { return (a.mX != b.mX) ? (a.mX < b.mX) : (a.mY < b.mY); });

				// Where two patterns cross: not two rings in one place
				std::vector<Ring> rings;
				for (const Ring& ring : vault.mRings)
				{
					bool free = true;
					for (size_t k = rings.size(); k > 0 && rings[k - 1].mX > ring.mX - 13 && free; --k)
						free = (std::abs(rings[k - 1].mY - ring.mY) >= 13);
					if (free)
						rings.push_back(ring);
				}
				vault.mRings.swap(rings);
				return vault;
			}
		}

		int getFloor(const Column& column, int x)
		{
			const int top = column.mFloorRow * PIECE;
			switch (column.mFloor)
			{
				case 0x04:	return top;
				case 0x2e:	return top + 32;
				case 0x02:	return top + 64;
				case 0x2d:	return top + 96;
				case 0x2f:	return top + 32 - x / 4;
				case 0x24:	return top + 64 - x / 4;
				case 0x23:	return top + 96 - x / 4;
				case 0x22:	return top + 128 - x / 4;
				case 0x1a:	return top + x / 4;
				case 0x1b:	return top + 32 + x / 4;
				case 0x1c:	return top + 64 + x / 4;
				case 0x1d:	return top + 96 + x / 4;
			}
			return top;
		}

		int getCeiling(const Column& column)
		{
			return (column.mCeilingRow < 0) ? 0 : (column.mCeilingRow * PIECE + ((column.mCeiling == 0x03) ? 64 : 128));
		}

		bool isOpen(const Vault& vault, int x, int y, int below)
		{
			if (x < 0 || x / PIECE >= (int)vault.mColumns.size())
				return false;
			const Column& column = vault.mColumns[(size_t)(x / PIECE)];
			if (column.mMiddleRow >= 0 && y + below > column.mMiddleRow * PIECE + 96 && y - 8 < column.mMiddleRow * PIECE + 128)
				return false;
			return y + below <= getFloor(column, x % PIECE) && y - 8 >= getCeiling(column);
		}

		bool isPlayable(const Vault& vault)
		{
			const int count = (int)vault.mColumns.size();
			if (count < 20 || count > 110 || getFloor(vault.mColumns[0], 0) != START_Y || vault.mRings.size() > 1500)
				return false;
			for (int k = 0; k < count; ++k)
			{
				const Column& column = vault.mColumns[(size_t)k];
				if (column.mFloorRow < 3 || column.mFloorRow >= NUM_ROWS - 3 || column.mCeilingRow < 1 || column.mCeilingRow >= column.mFloorRow)
					return false;
				// High enough everywhere
				if (std::min(getFloor(column, 0), getFloor(column, PIECE)) - getCeiling(column) < 90)
					return false;
				if (column.mMiddleRow >= 0)
				{
					// Room above and below, and it can be reached with a spring just before
					const int top = column.mMiddleRow * PIECE + 96;
					if (top - getCeiling(column) < 90 || std::min(getFloor(column, 0), getFloor(column, PIECE)) - (top + 32) < 80)
						return false;
				}
				if (k == 0)
					continue;

				// From the piece before: along the floor, down, by jumping, or with a spring
				const Column& before = vault.mColumns[(size_t)(k - 1)];
				const int from = getFloor(before, PIECE);
				const int to = getFloor(column, 0);
				if (std::min(from, to) - std::max(getCeiling(before), getCeiling(column)) < 80)
					return false;		// Nobody fits through there
				const int rise = from - to;
				if (rise > STEP)
				{
					int reach = 0;
					for (const Object& object : vault.mObjects)
					{
						if (object.mType == SPRING && object.mX >= (k - 1) * PIECE && object.mX < k * PIECE)
							reach = std::max(reach, (object.mSubtype == RED_SPRING) ? RED_REACH : YELLOW_REACH);
					}
					if (rise > reach || getFloor(before, PIECE) - getCeiling(before) < rise + 60)
						return false;
				}
			}

			// Everything's in the open
			for (const Ring& ring : vault.mRings)
			{
				if (!isOpen(vault, ring.mX, ring.mY, 8))
					return false;
			}
			for (const Object& object : vault.mObjects)
			{
				if (!isOpen(vault, object.mX, object.mY, 8))
					return false;
			}
			return vault.mGateX > 2000 && vault.mGateX < vault.getWidth() - 400;
		}

		Vault build(uint32_t seed)
		{
			Vault vault;
			for (uint32_t k = 0; k < 200; ++k)
			{
				vault = buildOnce(seed + k * 7717);
				if (isPlayable(vault))
					break;
			}
			return vault;
		}

		int getSeconds(const Vault& vault)
		{
			return std::max(60, std::min(vault.getWidth() / 95, 90));
		}

		const char* getName(Room room)
		{
			static const char* const NAMES[NUM_ROOMS - NUM_USUAL_ROOMS] = { "RING ART", "GREAT FALL", "MONITOR BANK", "GIANT RING", "STAMPEDE", "SPEEDWAY", "THE TOWER", "RING WAVES", "DOUBLE DECK", "THE PYRAMID" };
			return (room >= Room::_NUM_USUAL && room < Room::_NUM) ? NAMES[(int)room - NUM_USUAL_ROOMS] : "";
		}

		const char* getName(Twist twist)
		{
			static const char* const NAMES[NUM_TWISTS] = { "", "RAINBOW GOLD", "MOON GRAVITY", "RING STORM" };
			return NAMES[(int)twist];
		}
	}
}

#endif
