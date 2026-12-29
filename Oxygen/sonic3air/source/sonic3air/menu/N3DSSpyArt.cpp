/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pictures for Eggspionage (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyArt.h"
#include "sonic3air/menu/N3DSSpyRooms.h"
#include "sonic3air/menu/N3DSSpyIcons.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/data/N3DSNorbert.h"
#include "sonic3air/data/N3DSNorbertArt.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSTitleCard.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			using gear::rgb;
			using gear::mix;
			using romsprites::ArtLoad;
			using romsprites::RomSprite;

			const int W = ROOM_WIDTH;
			const int H = DECK_HEIGHT;

			// Norbert has brought his colleagues. Who they're based on, and the color of their fur
			struct Member
			{
				const char* mName;
				int mBody;				// 0 Sonic, 1 Tails, 2 Knuckles, 3 Norbert
				uint32 mFur;			// 0 for their own
			};
			const Member CREW[MAX_PLAYERS] =
			{
				{ "SONIC",	  0, 0 },
				{ "TAILS",	  1, 0 },
				{ "KNUCKLES", 2, 0 },
				{ "NORBERT",  3, 0 },
				{ "GILBERT",  0, rgb(0x28a838) },
				{ "HILDA",	  1, rgb(0xf070b0) },
				{ "EGBERT",	  2, rgb(0xd8b020) },
				{ "RUPERT",	  0, rgb(0x8890a0) },
				{ "WILMA",	  1, rgb(0x9058e0) },
				{ "OTTO",	  2, rgb(0x18a0a8) },
				{ "PERCY",	  0, rgb(0xf088c0) },
				{ "AGNES",	  1, rgb(0x50a8f0) },
				{ "WALDO",	  2, rgb(0x4858c8) },
				{ "HUGO",	  0, rgb(0xa83048) },
				{ "MABEL",	  1, rgb(0x88c038) },
				{ "FERGUS",	  2, rgb(0x38a060) },
				{ "CLYDE",	  0, rgb(0xd8c040) },
				{ "BERTHA",	  1, rgb(0xd85058) },
				{ "MONTY",	  0, rgb(0x30b8b0) },
				{ "DORIS",	  2, rgb(0xb058c0) }
			};
			const Member MILTON = { "MILTON", 0, rgb(0xe07020) };		// As long as Norbert is a secret

			const int BADNIKS[MAX_PLAYERS] = { 1, 17, 12, 18, 21, 22, 26, 27, 29, 36, 30, 5, 15, 16, 37, 0, 2, 3, 25, 28 };

			bool isFlying(int badnik)	{ return (badnik == 21 || badnik == 27 || badnik == 36 || badnik == 5 || badnik == 15 || badnik == 37 || badnik == 28); }

			const Member& getMember(int character)
			{
				return (character == 3 && !norbert::get().mUnlocked) ? MILTON : CREW[character % MAX_PLAYERS];
			}

			uint32 dye(uint32 pixel, int body, uint32 fur)
			{
				// Only what has the color of their fur
				const int r = pixel & 0xff;
				const int g = pixel >> 8 & 0xff;
				const int b = pixel >> 16 & 0xff;
				const int high = std::max(r, std::max(g, b));
				const int low = std::min(r, std::min(g, b));
				if (high - low < 40)
					return pixel;
				bool isFur = false;
				if (body == 0)
					isFur = (b == high && b > r + 20);
				else if (body == 1)
					isFur = (r == high && g > b + 24 && g > r / 4 && (r - b) * 2 > r);		// Orange, but neither the shoes nor the white parts
				else
					isFur = (r == high && r > g * 2 && r > b * 3 / 2);
				if (!isFur)
					return pixel;
				const int light = std::min((r * 5 + g * 6 + b * 5) * 256 / (16 * 150), 255);
				return (light < 128) ? mix(mix(rgb(0x000000), fur, 60), fur, light * 2) : mix(fur, rgb(0xfffcf0), (light - 128) * 3 / 2);
			}

			void shrink(const Bitmap& bitmap, const Recti& from, uint32* target)
			{
				// To 16 x 16
				for (int y = 0; y < 16; ++y)
				{
					for (int x = 0; x < 16; ++x)
					{
						int sum[3] = { 0, 0, 0 };
						int count = 0;
						for (int k = 0; k < 9; ++k)
						{
							const int fromX = from.x + (x * 3 + k % 3) * from.width / 48;
							const int fromY = from.y + (y * 3 + k / 3) * from.height / 48;
							if (fromX < 0 || fromY < 0 || fromX >= bitmap.getWidth() || fromY >= bitmap.getHeight())
								continue;
							const uint32 pixel = bitmap.getPixel(fromX, fromY);
							if ((pixel >> 24) < 0x80)
								continue;
							++count;
							for (int i = 0; i < 3; ++i)
								sum[i] += (pixel >> (i * 8)) & 0xff;
						}
						target[x + y * 16] = (count < 4) ? 0 : (0xff000000 | (uint32)(sum[0] / count) | ((uint32)(sum[1] / count) << 8) | ((uint32)(sum[2] / count) << 16));
					}
				}
			}

			void paintStars(Bitmap& bitmap, int count)
			{
				// Only where it's completely black, that's outer space
				uint32 random = 12345;
				const auto isBlack = [&](int x, int y)  { return (bitmap.getPixel(x, y) & 0xffffff) == 0; };
				for (int k = 0; k < count; ++k)
				{
					random = random * 1664525u + 1013904223u;
					const int x = 2 + (int)(random >> 8) % (bitmap.getWidth() - 4);
					const int y = 2 + (int)((random >> 4) ^ (random >> 17)) % (bitmap.getHeight() - 4);
					if (isBlack(x, y) && isBlack(x - 2, y) && isBlack(x + 2, y) && isBlack(x, y - 2) && isBlack(x, y + 2))
						bitmap.setPixel(x, y, (k % 3 == 0) ? 0xffffffff : 0xffa08070);
				}
			}

			struct Painter
			{
				Bitmap& mBitmap;
				int mX, mY;
				void rect(int x, int y, int width, int height, uint32 color)
				{
					for (int k = std::max(mY + y, 0); k < std::min(mY + y + height, mBitmap.getHeight()); ++k)
					{
						for (int i = std::max(mX + x, 0); i < std::min(mX + x + width, mBitmap.getWidth()); ++i)
							mBitmap.setPixel(i, k, color);
					}
				}
				void box(int x, int y, int width, int height, uint32 color)
				{
					rect(x, y, width, height, rgb(0x100818));
					rect(x + 1, y + 1, width - 2, height - 2, color);
					rect(x + 1, y + 1, width - 2, 1, mix(color, rgb(0xffffff), 110));
					rect(x + 1, y + 1, 1, height - 2, mix(color, rgb(0xffffff), 70));
					rect(x + 1, y + height - 2, width - 2, 1, mix(color, rgb(0x000000), 110));
				}
			};

			void paintProps(Painter paint, int map, int room)
			{
				const bool isShip = (map == 0);
				const int column = room % getMap().mPerDeck;
				const int deck = room / getMap().mPerDeck;
				const int left = column * ROOM_WIDTH;

				if (getMap().mRooms[room].mGround == Ground::ICE)
				{
					// So smooth that it shines
					for (int y = FLOOR_Y; y < H; ++y)
					{
						for (int x = 0; x < W; ++x)
						{
							uint32 color = mix(paint.mBitmap.getPixel(paint.mX + x, paint.mY + y), rgb(0x58b8f0), 110 + (y - FLOOR_Y) * 6);
							if (y < FLOOR_Y + 2 || (x + y * 3) % 88 < 9 || (x + y * 3) % 88 == 13)
								color = mix(color, rgb(0xffffff), (y < FLOOR_Y + 2) ? 170 : 110);
							paint.rect(x, y, 1, 1, color);
						}
					}
				}
				if (isShip && room == 5)
				{
					// The big windows' frames, and a rail in front of them
					const uint32 steel = rgb(0xb4b4d8);
					for (int k = 0; k < 5; ++k)
						paint.box(18 + k * 94, 70, 5, 65, steel);
					paint.box(8, 119, 400, 4, steel);
				}
				if (isShip && room == 8)
				{
					// The cargo. Two of them on the ground, and one on top
					static const int CRATES[3][2] = { { 242, 103 }, { 276, 103 }, { 259, 71 } };
					for (const auto& crate : CRATES)
					{
						const uint32 wood = rgb(0xb46c24);
						paint.box(crate[0], crate[1], 33, 32, wood);
						paint.rect(crate[0] + 5, crate[1] + 5, 23, 22, rgb(0x6c3600));
						for (int k = 0; k < 22; ++k)
						{
							paint.rect(crate[0] + 4 + k, crate[1] + 5 + k, 4, 1, rgb(0xd89048));
							paint.rect(crate[0] + 25 - k, crate[1] + 5 + k, 4, 1, wood);
						}
						for (int k = 0; k < 4; ++k)
							paint.rect(crate[0] + ((k & 1) ? 29 : 2), crate[1] + ((k & 2) ? 28 : 2), 2, 2, rgb(0xfcd8a0));
					}
				}
				if (room == getMap().mHall)
				{
					// The long table, with the button in the middle
					const int middle = getMap().mButtonX - left;
					paint.box(middle - 70, 112, 140, 6, rgb(0xb46c24));
					for (int k = 0; k < 4; ++k)
						paint.box(middle - 64 + k * 41, 117, 5, 18, rgb(0x6c3600));
					for (int k = 0; k < 6; ++k)
					{
						const int x = middle - 62 + k * 22 + ((k >= 3) ? 8 : 0);
						paint.rect(x, 110, 11, 2, rgb(0xfcfcfc));
						paint.rect(x + 2, 108, 7, 2, (k & 1) ? rgb(0xfc9048) : rgb(0xd86c48));
					}
					paint.box(middle - 9, 107, 18, 6, rgb(0xfcd800));
					paint.box(middle - 6, 102, 12, 6, rgb(0xfc2424));
				}
				if ((isShip || map == 2) && room == 11)
				{
					// Robotnik's rings
					const int pileX = isShip ? 84 : 96;
					for (int k = 0; k < 46; ++k)
					{
						const int row = (k < 16) ? 0 : (k < 29) ? 1 : (k < 39) ? 2 : 3;
						const int first = (row == 0) ? 0 : (row == 1) ? 16 : (row == 2) ? 29 : 39;
						const int x = pileX + row * 7 + (k - first) * 5;
						const int y = 129 - row * 4;
						if (x > pileX + 86)
							continue;
						icons::paintRing(paint.mBitmap, paint.mX + x - 2, paint.mY + y - 4, 10);
					}
				}
				for (const Platform& platform : getMap().mPlatforms)
				{
					if (platform.mRoom != room || !platform.mIsLedge)
						continue;
					// Made of the room's own floor, on two brackets
					const int THICKNESS = 12;
					const int from = clamp(platform.mX, 12, W - 12 - platform.mWidth);
					for (int k = 0; k < 2; ++k)
					{
						const int x = platform.mX + ((k == 0) ? 10 : (platform.mWidth - 15));
						for (int y = 0; y < 14; ++y)
						{
							const int width = 5 + (14 - y) / 3 * 2;
							paint.rect(x + 2 - width / 2, platform.mY + THICKNESS + y, width, 1, (y == 13) ? rgb(0x100818) : rgb(0x484868));
							paint.rect(x + 2 - width / 2, platform.mY + THICKNESS + y, 1, 1, rgb(0x9090b4));
							paint.rect(x + 1 + width / 2, platform.mY + THICKNESS + y, 1, 1, rgb(0x100818));
						}
					}
					for (int y = 0; y < THICKNESS; ++y)
					{
						for (int x = 0; x < platform.mWidth; ++x)
						{
							const bool isEdge = (x == 0 || x == platform.mWidth - 1 || y == THICKNESS - 1);
							uint32 color = paint.mBitmap.getPixel(paint.mX + from + x, paint.mY + FLOOR_Y + y);
							if (y >= THICKNESS - 4)
								color = mix(color, rgb(0x000000), 90);
							paint.rect(platform.mX + x, platform.mY + y, 1, 1, isEdge ? rgb(0x100818) : color);
						}
					}
				}
				const int repair[3] = { getRepairRoom(Sabotage::LIGHTS), getRepairRoom(Sabotage::ENGINE), getRepairRoom(Sabotage::COMMS) };
				for (int k = 0; k < 2; ++k)
				{
					if (repair[k] != room)
						continue;
					const int x = getRepairX((k == 0) ? Sabotage::LIGHTS : Sabotage::ENGINE) - left;
					icons::paintMonitor(paint.mBitmap, paint.mX + x, paint.mY + FLOOR_Y, (k == 0) ? icons::LIGHTNING : icons::FIRE, (k == 0) ? rgb(0xfcb400) : rgb(0xd82424));
				}
				if (repair[2] == room)
				{
					// The radio, with a mast and its waves
					const int x = getRepairX(Sabotage::COMMS) - left;
					icons::paintMonitor(paint.mBitmap, paint.mX + x, paint.mY + FLOOR_Y, icons::STATIC, rgb(0x3890e0));
					paint.box(x - 7, FLOOR_Y - 29, 14, 14, rgb(0x102850));
					paint.rect(x - 1, FLOOR_Y - 23, 2, 7, rgb(0xfcfcfc));
					for (int k = -1; k <= 1; k += 2)
					{
						paint.rect(x + k * 3 - ((k < 0) ? 1 : 0), FLOOR_Y - 24, 1, 5, rgb(0x80d8fc));
						paint.rect(x + k * 5 - ((k < 0) ? 1 : 0), FLOOR_Y - 26, 1, 8, rgb(0x80d8fc));
					}
				}
				if (getMap().mVitalsRoom == room)
				{
					// Who's still well: a green line on a dark screen
					static const int BEAT[20] = { 0, 0, 0, 0, 0, -1, 0, 1, -5, -8, 4, 6, 0, 0, -2, -1, 0, 0, 0, 0 };
					const int x = getMap().mVitalsX - left;
					paint.box(x - 3, FLOOR_Y - 18, 6, 18, rgb(0x687090));
					paint.box(x - 15, FLOOR_Y - 42, 30, 25, rgb(0xd8d8fc));
					paint.rect(x - 12, FLOOR_Y - 39, 24, 19, rgb(0x082818));
					for (int k = 0; k < 20; ++k)
						paint.rect(x - 10 + k, FLOOR_Y - 29 + BEAT[k], 1, (k > 0 && std::abs(BEAT[k] - BEAT[k - 1]) > 2) ? 4 : 2, rgb(0x50fc70));
					paint.rect(x + 7, FLOOR_Y - 37, 3, 1, rgb(0xfc4040));
					paint.rect(x + 8, FLOOR_Y - 38, 1, 3, rgb(0xfc4040));
				}
				for (int k = 0; k < NUM_STATIONS; ++k)
				{
					if (getMap().mStations[k].mRoom == room)
						icons::paintMonitor(paint.mBitmap, paint.mX + getMap().mStations[k].mX - left, paint.mY + getMap().mStations[k].mY, k);
				}
				for (const Lever& lever : getMap().mLevers)
				{
					if (lever.mRoom != room)
						continue;
					// A handle on a rope
					const int x = lever.mX - left;
					for (int y = 0; y < 86; ++y)
						paint.rect(x - 1, y, 3, 1, ((y / 3) & 1) ? rgb(0xd8a860) : rgb(0x906020));
					paint.box(x - 9, 84, 19, 6, rgb(0xfcb424));
					for (int k = 0; k < 360; k += 6)
					{
						const float angle = (float)k * 0.0174533f;
						paint.rect(x + roundToInt(std::cos(angle) * 6.0f), 96 + roundToInt(std::sin(angle) * 6.0f), 2, 2, (k < 180) ? rgb(0xb46c10) : rgb(0xfcd848));
					}
				}
				for (const Vent& vent : getMap().mVents)
				{
					if (vent.mRoom != room)
						continue;
					const int x = vent.mX - left;
					// In a yellow and black frame, so that nobody has to look for it
					for (int k = 0; k < 44; ++k)
					{
						for (int i = 0; i < 28; ++i)
							paint.rect(x - 22 + k, 107 + i, 1, 1, (k == 0 || k == 43 || i == 0) ? rgb(0x100818) : (((k + i) / 5) & 1) ? rgb(0xfcd800) : rgb(0x202028));
					}
					paint.rect(x - 18, 111, 36, 24, rgb(0x04040a));
					for (int k = 0; k < 4; ++k)
					{
						paint.rect(x - 17, 113 + k * 6, 34, 1, rgb(0xb4b4d8));
						paint.rect(x - 17, 114 + k * 6, 34, 2, rgb(0x6c6c90));
					}
				}
				for (const Shaft& shaft : getMap().mShafts)
				{
					if (shaft.mDeck == deck && shaft.mSpringX / ROOM_WIDTH == column)
					{
						const int x = shaft.mSpringX - left;
						// One of the game's own
						const RomSprite spring = { { { ArtLoad::Type::NEMESIS, 0x1927fe, 0x9280 } }, 0x0a8b7c, { { 0x02375c, 0x04a4, 0 } } };
						Bitmap picture;
						Vec2i origin;
						if (romsprites::draw(spring, false, picture, &origin))
						{
							for (int y = 0; y < picture.getHeight(); ++y)
							{
								for (int i = 0; i < picture.getWidth(); ++i)
								{
									const uint32 pixel = picture.getPixel(i, y);
									if ((pixel >> 24) >= 0x80)
										paint.rect(x - origin.x + i, FLOOR_Y - picture.getHeight() + y, 1, 1, pixel);
								}
							}
						}
						// Up there's an arrow
						for (int k = 0; k < 5; ++k)
							paint.rect(x - k, 40 + k, k * 2 + 1, 1, rgb(0xfcd800));
						paint.rect(x - 2, 45, 5, 7, rgb(0xfcd800));
					}
					if (shaft.mDeck == deck + 1 && shaft.mTrapX / ROOM_WIDTH == column)
					{
						const int x = shaft.mTrapX - left;
						for (int k = 0; k < TRAP_WIDTH; ++k)
						{
							const bool yellow = (((k + 2) / 4) & 1) != 0;
							paint.rect(x - TRAP_WIDTH / 2 + k, 135, 1, 5, yellow ? rgb(0xfcd800) : rgb(0x181818));
						}
						paint.rect(x - TRAP_WIDTH / 2, 140, TRAP_WIDTH, 1, rgb(0x100818));
						for (int k = 0; k < 5; ++k)
							paint.rect(x - k, 131 - k, k * 2 + 1, 1, rgb(0xfcd800));
					}
				}

				// The walls end above the doorways. There's nothing beyond the ship's own
				const uint32 steel = rgb(getMapArt(map).mWalls);
				for (int side = 0; side < 2; ++side)
				{
					const bool isHull = (side == 0) ? (column == 0) : (column == getMap().mPerDeck - 1);
					const int x = (side == 0) ? 0 : (ROOM_WIDTH - 8);
					paint.box(x, 0, 8, isHull ? 135 : 66, steel);
					for (int k = 6; k < (isHull ? 130 : 62); k += 12)
						paint.rect(x + 3, k, 2, 2, rgb(0xd8d8fc));
					if (!isHull)
						paint.box(x - (side == 0 ? 0 : 2), 62, 10, 6, rgb(0xfcb424));
				}
			}

			std::unique_ptr<Art::Picture> makePicture(const Bitmap& bitmap, const Vec2i& origin, bool flip, const std::function<uint32(uint32)>& change = std::function<uint32(uint32)>())
			{
				std::unique_ptr<Art::Picture> picture(new Art::Picture());
				Bitmap& target = picture->mTexture.accessBitmap();
				const int width = bitmap.getWidth();
				const int height = bitmap.getHeight();
				target.create(std::max(width, 1), std::max(height, 1), 0);
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						uint32 pixel = bitmap.getPixel(x, y);
						if ((pixel >> 24) == 0)
							continue;
						if (change)
							pixel = change(pixel);
						target.setPixel(flip ? (width - 1 - x) : x, y, pixel);
					}
				}
				picture->mTexture.bitmapUpdated();
				picture->mSize = Vec2i(width, height);
				picture->mOrigin = Vec2i(flip ? (width - origin.x) : origin.x, origin.y);
				return picture;
			}
		}


		const std::string& Art::getName(bool badniks, int character)
		{
			static std::string names[2][MAX_PLAYERS];
			std::string& name = names[badniks ? 1 : 0][character % MAX_PLAYERS];
			if (badniks)
			{
				if (name.empty())
				{
					name = badniks::getInfo(BADNIKS[character % MAX_PLAYERS]).mName;
					std::transform(name.begin(), name.end(), name.begin(), [](char ch) { return (char)toupper(ch); });
				}
			}
			else
				name = getMember(character).mName;
			return name;
		}

		void Art::start()
		{
			release();
			mActors[0].set(gear::Character::SONIC, true);
			mActors[1].set(gear::Character::TAILS, true);
			mActors[2].set(gear::Character::KNUCKLES, true);
		}

		void Art::release()
		{
			mStep = 0;
			mMapStep = 0;
			mFailed = false;
			for (auto& column : mColumns)
				column.reset();
			mSky.reset();
			mLogo.reset();
			mParts.reset();
			mCapsule.reset();
			mCostumes.clear();
			for (std::unique_ptr<Picture>& doctor : mDoctor)
				doctor.reset();
			for (auto& frame : mFlicky)
			{
				for (auto& picture : frame)
					picture.reset();
			}
			for (auto& badnik : mBadniks)
			{
				for (auto& frame : badnik)
				{
					for (auto& picture : frame)
						picture.reset();
				}
			}
			mBadnik.set(-1);
			for (gear::Actor& actor : mActors)
				actor.release();
			mPictures.clear();
		}

		int Art::getPercent() const
		{
			return std::min((mStep + mMapStep * 4) * 100 / ((int)getMapArt(mMap).mNumBatches * 4 + MAX_PLAYERS * 2 + 90), 100);
		}

		void Art::finishRoom(int room, const Bitmap& bitmap, int fromY)
		{
			std::unique_ptr<DrawerTexture>& column = mColumns[room % ATLAS_COLUMNS];
			if (!column)
			{
				column.reset(new DrawerTexture());
				column->accessBitmap().create(W, H * ATLAS_ROWS, 0xff000000);
			}
			Bitmap& target = column->accessBitmap();
			const int top = room / ATLAS_COLUMNS * H;
			for (int y = 0; y < H; ++y)
			{
				for (int x = 0; x < W; ++x)
					target.setPixel(x, top + y, bitmap.getPixel(x, fromY + y) | 0xff000000);
			}
			paintProps(Painter { target, 0, top }, mMap, room);

			column->bitmapUpdated();
		}

		int Art::getCostume(const guests::Look& look)
		{
			if (look.mGuest == 0)
				return -1;
			for (size_t k = 0; k < mCostumes.size(); ++k)
			{
				if (mCostumes[k]->mLook == look)
					return mCostumes[k]->mIsThere ? (FIRST_COSTUME + (int)k) : -1;
			}
			std::unique_ptr<Costume> costume(new Costume());
			costume->mLook = look;
			costume->mIsThere = guests::load(look.mGuest, costume->mGuest);
			if (costume->mIsThere)
				guests::dye(costume->mGuest, look.mDye);
			mCostumes.push_back(std::move(costume));
			return mCostumes.back()->mIsThere ? (FIRST_COSTUME + (int)mCostumes.size() - 1) : -1;
		}

		void Art::clearCostumes()	{ mCostumes.clear(); }

		Art::Picture* Art::getGuestPicture(int costume, Pose pose, float ticks, bool flip, int& outBottom)
		{
			const int index = costume - FIRST_COSTUME;
			if (index >= (int)mCostumes.size() || !mCostumes[index]->mIsThere)
				return nullptr;
			Costume& source = *mCostumes[index];
			int number = guests::STAND;
			switch (pose)
			{
				case Pose::WALK:	number = guests::WALK + ((int)(ticks / 5.0f) & 7);  break;
				case Pose::BALL:	number = guests::ROLL + ((int)(ticks / 3.0f) & 3);  break;
				case Pose::WORK:	number = (((int)(ticks / 14.0f) & 3) == 3) ? guests::DUCK : guests::STAND;  break;
				case Pose::HURT:	number = guests::HURT;  break;
				default:			break;
			}
			if (source.mGuest.mFrames[number].mPixels.empty())
				number = guests::STAND;
			const guests::Frame& frame = source.mGuest.mFrames[number];
			const guests::Frame& ground = (pose == Pose::BALL) ? frame : source.mGuest.mFrames[guests::STAND];
			outBottom = (int)ground.mHeight - ground.mOriginY;
			std::unique_ptr<Picture>& picture = source.mPictures[number][flip ? 1 : 0];
			if (!picture)
			{
				Bitmap bitmap;
				bitmap.create(std::max<int>(frame.mWidth, 1), std::max<int>(frame.mHeight, 1), 0);
				for (int k = 0; k < (int)std::min(frame.mPixels.size(), (size_t)frame.mWidth * frame.mHeight); ++k)
				{
					const uint8 color = frame.mPixels[k];
					if (color != 0 && color < source.mGuest.mPalette.size())
						bitmap.setPixel(k % frame.mWidth, k / frame.mWidth, source.mGuest.mPalette[color] | 0xff000000);
				}
				picture = makePicture(bitmap, Vec2i(frame.mOriginX, frame.mOriginY), flip);
			}
			return picture.get();
		}

		void Art::setMap(int map)
		{
			if (mMap == map)
				return;
			mMap = map;
			mMapStep = 0;
		}

		bool Art::prepareRooms()
		{
			// The game might still have another one
			useMap(mMap);
			const MapArt& art = getMapArt(mMap);
			if (mMapStep == 0)
			{
				std::unique_ptr<Picture> sky(new Picture());
				Bitmap& bitmap = sky->mTexture.accessBitmap();
				if (!romsprites::drawLevelPieces(art.mSkyZone, art.mSkyAct, art.mSky, 1, 512, 128, bitmap))
					return false;
				if (art.mHasStars)
					paintStars(bitmap, 90);
				sky->mTexture.bitmapUpdated();
				sky->mSize = Vec2i(512, 128);
				mSky = std::move(sky);
				++mMapStep;
				return true;
			}
			const MapArt::Batch& batch = art.mBatches[mMapStep - 1];
			Bitmap bitmap;
			if (!romsprites::drawLevelPieces(batch.mZone, batch.mAct, batch.mPieces, batch.mCount, W, H * batch.mNumRooms, bitmap, 0xff100818))
				return false;
			if (art.mHasStars && batch.mZone == art.mSkyZone && batch.mAct == art.mSkyAct)
				paintStars(bitmap, 130 * batch.mNumRooms);
			for (int k = 0; k < batch.mNumRooms; ++k)
				finishRoom(batch.mRooms[k], bitmap, k * H);
			++mMapStep;
			return true;
		}

		void Art::prepareParts()
		{
			LittleGame::loadPictures();
			mParts.reset(new DrawerTexture());
			Bitmap& bitmap = mParts->accessBitmap();
			bitmap.create(64, 32, 0);
			icons::paintRing(bitmap, 32, 0, 16);
			for (int k = 0; k < 4; ++k)
				icons::paintIcon(bitmap, (k & 1) * 16, (k >> 1) * 16, icons::STATIC);
			mParts->bitmapUpdated();
		}

		void Art::drawPart(Part part, int index, const Recti& rect, const Color& color)
		{
			if (!mParts)
				return;
			const Recti from = (part == Part::RING) ? Recti(32, 0, 16, 16) : Recti(index % 8, index / 8 % 8, 16, 16);
			EngineMain::instance().getDrawer().drawRect(rect, *mParts, from, color);
		}

		void Art::getFace(bool badniks, int character, uint32* outPixels)
		{
			memset(outPixels, 0, 16 * 16 * sizeof(uint32));
			if (badniks)
			{
				memcpy(outPixels, mBadnikFaces[character % MAX_PLAYERS], 16 * 16 * sizeof(uint32));
				return;
			}
			if (character >= FIRST_COSTUME)
			{
				int bottom = 0;
				const Picture* picture = getGuestPicture(character, Pose::STAND, 0.0f, false, bottom);
				if (nullptr != picture)
				{
					const int size = std::min(26, picture->mSize.y);
					shrink(const_cast<DrawerTexture&>(picture->mTexture).accessBitmap(), Recti(picture->mOrigin.x - size / 2, 0, size, size), outPixels);
				}
				return;
			}
			const Member& member = getMember(character);
			const int body = (member.mBody == 3) ? 0 : member.mBody;
			const uint8 stand = gear::getMoves((gear::Character)body).mStand;
			if (member.mBody == 3)
			{
				Bitmap bitmap;
				Vec2i origin;
				if (norbertart::drawFrame(stand, bitmap, origin))
					shrink(bitmap, Recti(origin.x - 14, 0, 26, 26), outPixels);
				return;
			}
			const gear::SpriteFrame* frame = mActors[body].getFrame(stand);
			if (nullptr == frame)
				return;
			shrink(frame->mBitmap, Recti(frame->mOrigin.x - 13, 0, 26, 26), outPixels);
			for (int k = 0; k < 16 * 16 && member.mFur != 0; ++k)
				outPixels[k] = (outPixels[k] & 0xff000000) | (dye(outPixels[k], member.mBody, member.mFur) & 0xffffff);
		}

		void Art::prepareLogo()
		{
			// The title cards' letters in gold, with the doctor behind them and two who'd rather not be seen
			mLogo.reset(new Picture());
			const int WIDTH = 236;
			const int HEIGHT = 52;
			const int TEXT_Y = 25;
			Bitmap logo;
			logo.create(WIDTH, HEIGHT, 0);
			const auto place = [&](const Bitmap& source, int left, int top, int endY, bool flip)
			{
				for (int y = 0; y < source.getHeight(); ++y)
				{
					for (int x = 0; x < source.getWidth(); ++x)
					{
						const int toX = left + (flip ? (source.getWidth() - 1 - x) : x);
						const uint32 pixel = source.getPixel(x, y);
						if ((pixel >> 24) >= 0x80 && toX >= 0 && toX < WIDTH && top + y >= 0 && top + y < endY)
							logo.setPixel(toX, top + y, pixel);
					}
				}
			};
			Bitmap bitmap;
			Vec2i origin;
			const RomSprite doctor = { { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6b, 0 } }, 0x069e80, { { 0x06820c, 0x052e, 10, 0, 0, 0x280 }, { 0x06820c, 0x052e, 0, 0, -28, 0x280 } } };
			if (romsprites::draw(doctor, false, bitmap, &origin))
				place(bitmap, WIDTH / 2 - bitmap.getWidth() / 2, 0, TEXT_Y + 8, false);
			const int sides[2] = { 36, 18 };		// Egg Robo and Penguinator
			for (int k = 0; k < 2; ++k)
			{
				mBadnik.set(sides[k]);
				mBadnik.prepare();
				const Bitmap& frame = mBadnik.mFrames[0];
				if (!frame.empty())
					place(frame, (k == 0) ? 26 : (WIDTH - 26 - frame.getWidth()), (k == 0) ? 1 : 6, TEXT_Y + 8, k == 0);
			}

			Bitmap word;
			if (titlecard::drawWord("EGGSPIONAGE", word))
			{
				// Only what's bright in there belongs to the letters. Bolder here, and evenly spaced
				std::vector<uint8> mask(WIDTH * HEIGHT, 0);
				static const uint8 WIDTHS[11] = { 16, 16, 16, 16, 16, 8, 24, 16, 16, 16, 16 };
				int inkFrom[11];
				int inkTo[11];
				int total = 0;
				const auto isInk = [&](int x, int y)  { const uint32 pixel = word.getPixel(x, y);  return (pixel >> 24) != 0 && std::max(pixel & 0xff, (pixel >> 8) & 0xff) >= 0x60; };
				const int GAP = 4;
				for (int k = 0, from = 0; k < 11; from += WIDTHS[k], ++k)
				{
					inkFrom[k] = from + WIDTHS[k];
					inkTo[k] = from;
					for (int x = from; x < from + WIDTHS[k] && x < word.getWidth(); ++x)
					{
						for (int y = 0; y < word.getHeight(); ++y)
						{
							if (isInk(x, y))
							{
								inkFrom[k] = std::min(inkFrom[k], x);
								inkTo[k] = std::max(inkTo[k], x + 1);
							}
						}
					}
					total += std::max(inkTo[k] - inkFrom[k], 0) + 1 + ((k > 0) ? GAP : 0);
				}
				int to = (WIDTH - total) / 2;

				// A banner in front of them all, with pointed ends
				const int BANNER_TOP = TEXT_Y - 1;
				const int BANNER_HEIGHT = HEIGHT - BANNER_TOP;
				for (int y = 0; y < BANNER_HEIGHT; ++y)
				{
					const int fromMiddle = std::abs(y * 2 - (BANNER_HEIGHT - 1)) / 2;
					const int left = std::max(to - 21, 0) + fromMiddle / 2 * 2;
					const int right = WIDTH - left;
					for (int x = left; x < right; ++x)
					{
						const int edge = std::min(std::min(y, BANNER_HEIGHT - 1 - y), std::min(x - left, right - 1 - x) / 2);
						logo.setPixel(x, BANNER_TOP + y, (edge == 0) ? 0xff200800 : (edge == 1) ? ((y < BANNER_HEIGHT / 2) ? 0xff60d8ff : 0xff0878d8) : (edge == 2) ? 0xff200800 : ((x + y) & 8) ? 0xff581808 : 0xff681c08);
					}
				}

				for (int k = 0; k < 11; ++k)
				{
					for (int y = 0; y < word.getHeight(); ++y)
					{
						for (int x = inkFrom[k]; x < inkTo[k]; ++x)
						{
							const int toX = to + x - inkFrom[k];
							if (isInk(x, y) && toX >= 0 && toX + 1 < WIDTH && TEXT_Y + y < HEIGHT)
								mask[toX + (TEXT_Y + y) * WIDTH] = mask[toX + 1 + (TEXT_Y + y) * WIDTH] = 1;
						}
					}
					to += inkTo[k] - inkFrom[k] + 1 + GAP;
				}
				const auto isLetter = [&](int x, int y)  { return x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && mask[x + y * WIDTH] != 0; };
				for (int y = 0; y < HEIGHT; ++y)
				{
					for (int x = 0; x < WIDTH; ++x)
					{
						if (isLetter(x, y))
						{
							// From light yellow over gold to red, with a bright edge at the top left
							const float part = clamp((float)(y - TEXT_Y) / 23.0f, 0.0f, 1.0f);
							const bool shines = !isLetter(x, y - 1) || !isLetter(x - 1, y);
							const int step = (int)(part * 7.99f);			// Only a few colors, like the console had
							static const uint32 COLORS[8] = { 0xff60f8ff, 0xff40e8ff, 0xff20d0ff, 0xff00b4ff, 0xff0094ff, 0xff0070f8, 0xff004ce8, 0xff0030c8 };
							logo.setPixel(x, y, shines ? 0xffd8ffff : COLORS[step]);
							continue;
						}
						int distance = 9;
						for (int dy = -2; dy <= 2; ++dy)
						{
							for (int dx = -2; dx <= 2; ++dx)
							{
								if (isLetter(x + dx, y + dy))
									distance = std::min(distance, dx * dx + dy * dy);
							}
						}
						if (distance <= 2)
							logo.setPixel(x, y, 0xff200400);
					}
				}
			}
			mLogo = makePicture(logo, Vec2i(WIDTH / 2, 0), false);
		}

		void Art::drawLogo(float ticks, int centerX, int y, const Color& color)
		{
			if (!mLogo)
				return;
			draw(*mLogo, (float)centerX, (float)y, 1.0f, color);
			(void)ticks;
		}

		bool Art::prepare()
		{
			if (mFailed)
				return false;
			if (!mLogo)
			{
				prepareLogo();
				return true;
			}
			if (mMapStep <= (int)getMapArt(mMap).mNumBatches)
			{
				mFailed = !prepareRooms();
				return !mFailed;
			}
			const int step = mStep++;
			if (step == 0)
			{
				Bitmap bitmap;
				Vec2i origin;
				const RomSprite capsule = { { { ArtLoad::Type::NEMESIS, 0x0dd990, 0x9280 } }, 0x0a8a3c, { { 0x086bfc, 0x8494, 0, 0, 0, 0x200 } } };
				romsprites::draw(capsule, false, bitmap, &origin);
				mCapsule = makePicture(bitmap, Vec2i(bitmap.getWidth() / 2, bitmap.getHeight()), false);
				prepareParts();
				for (int k = 0; k < 2; ++k)
				{
					Bitmap doctor;
					Vec2i center;
					if (robotnikraid::paintRobotnik(k, false, doctor, center))
						mDoctor[k] = makePicture(doctor, center, false);
				}
				for (int k = 0; k < 2; ++k)
				{
					gear::SpriteFrame frame;
					if (!gear::drawCritter(true, (uint8)k, frame))
						continue;
					for (int flip = 0; flip < 2; ++flip)
						mFlicky[k][flip] = makePicture(frame.mBitmap, Vec2i(frame.mBitmap.getWidth() / 2, frame.mBitmap.getHeight() / 2), flip != 0);
				}
				return true;
			}
			const int badnikStep = step - 1;
			if (badnikStep < MAX_PLAYERS * 2)
			{
				const int index = badnikStep / 2;
				const int frame = badnikStep % 2;
				if (frame == 0)
					mBadnik.set(BADNIKS[index]);
				mBadnik.prepare();
				if (mBadnik.mFrames[frame].empty())
					return true;
				if (frame == 0)
				{
					const int size = clamp(std::min(mBadnik.mFrames[0].getWidth(), mBadnik.mFrames[0].getHeight()), 16, 32);
					shrink(mBadnik.mFrames[0], Recti((mBadnik.mFrames[0].getWidth() - size) / 2, 0, size, size), mBadnikFaces[index]);
				}
				// The two pictures have to fit together, or they'd jump around. Those who walk always have their feet on the ground
				const Bitmap& first = mBadnik.mFrames[mBadnik.mFrames[0].empty() ? frame : 0];
				const Vec2i& firstOrigin = mBadnik.mOrigins[mBadnik.mFrames[0].empty() ? frame : 0];
				Vec2i origin(first.getWidth() / 2 + mBadnik.mOrigins[frame].x - firstOrigin.x, mBadnik.mFrames[frame].getHeight());
				if (isFlying(BADNIKS[index]))
					origin.y = first.getHeight() + mBadnik.mOrigins[frame].y - firstOrigin.y;
				for (int flip = 0; flip < 2; ++flip)
					mBadniks[index][frame][flip] = makePicture(mBadnik.mFrames[frame], origin, flip != 0);
				return true;
			}
			for (gear::Actor& actor : mActors)
			{
				if (actor.prepare())
					return true;
			}
			return false;
		}

		void Art::drawRoom(int room, int x, int y, const Color& color)
		{
			std::unique_ptr<DrawerTexture>& column = mColumns[room % ATLAS_COLUMNS];
			if (column)
				EngineMain::instance().getDrawer().drawRect(Recti(x, y, W, H), *column, Recti(0, room / ATLAS_COLUMNS * H, W, H), color);
		}

		void Art::setBackdrop(int station)
		{
			// The place around it, or the sky for those who steer
			const Station& job = getMap().mStations[station];
			if (job.mWork == Work::STEER)
			{
				if (mSky)
					LittleGame::setBackdrop(mSky->mTexture.accessBitmap(), Vec2i(180, 40));
				return;
			}
			std::unique_ptr<DrawerTexture>& column = mColumns[job.mRoom % ATLAS_COLUMNS];
			if (!column)
				return;
			const int place = job.mX % ROOM_WIDTH;			// Without the machine itself, that would only be in the way
			const int x = clamp((place > W / 2) ? (place - 182) : (place + 22), 8, W - 168);
			const int y = clamp(job.mY - 74, 0, H - 88);
			LittleGame::setBackdrop(column->accessBitmap(), Vec2i(x, job.mRoom / ATLAS_COLUMNS * H + y));
		}

		void Art::drawSky(int x, const Recti& rect, const Color& color)
		{
			if (!mSky)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.pushScissor(rect);
			const int width = mSky->mSize.x * 2;
			for (int left = rect.x - ((x % width) + width) % width; left < rect.x + rect.width; left += width)
				drawer.drawRect(Recti(left, rect.y + rect.height - mSky->mSize.y * 2, width, mSky->mSize.y * 2), mSky->mTexture, color);
			drawer.popScissor();
		}

		void Art::draw(const Picture& picture, float x, float y, float size, const Color& color)
		{
			if (picture.mSize.x <= 0)
				return;
			const Rectf rect((float)roundToInt(x - (float)picture.mOrigin.x * size), (float)roundToInt(y - (float)picture.mOrigin.y * size), (float)picture.mSize.x * size, (float)picture.mSize.y * size);
			EngineMain::instance().getDrawer().drawRect(rect, const_cast<DrawerTexture&>(picture.mTexture), color);
		}

		Art::Picture* Art::getActorPicture(int character, const gear::SpriteFrame* frame, bool flip)
		{
			if (nullptr == frame)
				return nullptr;
			const uint64 key = ((uint64)(size_t)frame << 8) | (uint64)(character * 2 + (flip ? 1 : 0));
			std::unique_ptr<Picture>& picture = mPictures[key];
			if (!picture)
			{
				const Member& member = getMember(character);
				if (member.mFur != 0)
					picture = makePicture(frame->mBitmap, frame->mOrigin, flip, [&](uint32 pixel) { return dye(pixel, member.mBody, member.mFur); });
				else
					picture = makePicture(frame->mBitmap, frame->mOrigin, flip);
			}
			return picture.get();
		}

		Art::Picture* Art::getNorbertPicture(uint8 frame, bool flip)
		{
			std::unique_ptr<Picture>& picture = mPictures[0x100 | (uint64)frame * 2 | (flip ? 1 : 0)];
			if (!picture)
			{
				Bitmap bitmap;
				Vec2i origin;
				if (!norbertart::drawFrame(frame, bitmap, origin))
					return nullptr;
				picture = makePicture(bitmap, origin, flip);
			}
			return picture.get();
		}

		Art::Picture* Art::getCrewPicture(int character, Pose pose, float ticks, bool flip, int& outBottom)
		{
			if (character >= FIRST_COSTUME)
				return getGuestPicture(character, pose, ticks, flip, outBottom);
			const Member& member = getMember(character);
			const int body = (member.mBody == 3) ? 0 : member.mBody;
			const gear::Actor& actor = mActors[body];
			const gear::Moves& moves = gear::getMoves((gear::Character)body);
			uint8 frame = moves.mStand;
			switch (pose)
			{
				case Pose::WALK:	frame = moves.mWalk[(int)(ticks / 5.0f) & 7];  break;
				case Pose::BALL:	frame = moves.mRoll[(int)(ticks / 3.0f) & 3];  break;
				case Pose::WORK:	frame = (((int)(ticks / 14.0f) & 3) == 3) ? moves.mDuck : moves.mStand;  break;
				case Pose::HURT:	frame = moves.mHurt;  break;
				default:			break;
			}
			outBottom = actor.getBottom((pose == Pose::BALL) ? frame : moves.mStand);
			return (member.mBody == 3) ? getNorbertPicture(frame, flip) : getActorPicture(character, actor.getFrame(frame), flip);
		}

		void Art::drawCharacter(bool badniks, int character, Pose pose, float ticks, float x, float y, bool toRight, const Color& color, float scale)
		{
			if (badniks)
			{
				const int frame = ((int)(ticks / 9.0f) & 1);
				const auto& pictures = mBadniks[character % MAX_PLAYERS];
				const Picture* picture = pictures[pictures[frame][0] ? frame : 0][toRight ? 1 : 0].get();
				if (nullptr == picture)
					return;
				const Picture& first = pictures[0][0] ? *pictures[0][0] : *picture;
				const float size = std::min(1.0f, std::min(46.0f / (float)first.mSize.y, 60.0f / (float)first.mSize.x));
				const int kind = BADNIKS[character % MAX_PLAYERS];
				if (isFlying(kind))
					y -= 7.0f - std::sin(ticks * 0.08f) * 2.5f;		// Those three fly
				const float hop = (pose == Pose::WALK) ? std::fabs(std::sin(ticks * 0.16f)) * 3.0f : 0.0f;
				draw(*picture, x, y - hop, size * scale, color);
				return;
			}
			int bottom = 0;
			Picture* picture = getCrewPicture(character, pose, ticks, !toRight, bottom);
			if (nullptr == picture)
				return;
			const float centerY = y - (float)bottom * scale;
			if (character < FIRST_COSTUME && getMember(character).mBody == 1 && pose != Pose::BALL && pose != Pose::HURT)
			{
				Picture* tails = getActorPicture(character, mActors[1].getTails((int)ticks, false), !toRight);
				if (nullptr != tails)
					draw(*tails, x, centerY, scale, color);
			}
			draw(*picture, x, centerY, scale, color);
		}

		void Art::drawPortrait(bool badniks, int character, const Recti& rect, const Color& color)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.pushScissor(rect);
			if (badniks)
			{
				const Picture* picture = mBadniks[character % MAX_PLAYERS][0][1].get();
				if (nullptr != picture)
				{
					const float size = std::min(1.0f, std::max((float)rect.height / (float)picture->mSize.y, (float)rect.width / (float)picture->mSize.x));
					draw(*picture, (float)(rect.x + rect.width / 2), (float)rect.y + std::max((float)picture->mSize.y * size, (float)rect.height), size, color);
				}
			}
			else
			{
				int bottom = 0;
				Picture* picture = getCrewPicture(character, Pose::STAND, 0.0f, false, bottom);
				if (nullptr != picture)
					draw(*picture, (float)(rect.x + rect.width / 2) - 1.0f, (float)(rect.y + picture->mOrigin.y), 1.0f, color);
			}
			drawer.popScissor();
		}

		void Art::drawCapsule(float x, float y, const Color& color)
		{
			if (mCapsule)
				draw(*mCapsule, x, y, 1.0f, color);
		}

		void Art::drawDoctor(float ticks, float x, float y, const Color& color)
		{
			const std::unique_ptr<Picture>& picture = mDoctor[((int)ticks / 8) & 1];		// He laughs
			if (picture)
				draw(*picture, x, y, 1.0f, color);
		}

		void Art::drawFlicky(float ticks, float x, float y, bool toRight, const Color& color)
		{
			const Picture* picture = mFlicky[(int)(ticks / 5.0f) & 1][toRight ? 0 : 1].get();
			if (nullptr != picture)
				draw(*picture, x, y, 1.0f, color);
		}
	}
}

#endif
