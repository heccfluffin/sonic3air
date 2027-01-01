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
#include "sonic3air/menu/N3DSSpyThings.h"
#include "sonic3air/menu/N3DSSpyRooms.h"
#include "sonic3air/menu/N3DSSpyDepths.h"
#include "sonic3air/menu/N3DSSpyRides.h"
#include "sonic3air/menu/N3DSSpyIcons.h"
#include "sonic3air/menu/N3DSSpyMachines.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSSpyFurniture.h"
#include "sonic3air/data/N3DSNorbert.h"
#include "oxygen/platform/3ds/N3DSSpyHats.h"
#include "sonic3air/data/N3DSNorbertArt.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSTitleCard.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"

#include <3ds.h>
#include <atomic>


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
			// Where the band of a hat sits in each of their pictures, counted from the middle, for somebody who looks to the right
			struct Head { uint8 mFrame; int8 mX, mY; };
			const Head HEADS[3][11] =
			{
				{ { 0xba, 0, -13 }, { 0x01, 3, -14 }, { 0x02, 3, -13 }, { 0x03, 3, -12 }, { 0x04, 2, -14 }, { 0x05, 2, -14 }, { 0x06, 2, -13 }, { 0x07, 3, -13 }, { 0x08, 3, -14 }, { 0x9c, 5, -3 }, { 0x8d, -5, -18 } },
				{ { 0xad, 3, -10 }, { 0x01, 4, -10 }, { 0x02, 3, -9 }, { 0x03, 8, -10 }, { 0x04, 5, -11 }, { 0x05, 4, -10 }, { 0x06, 5, -9 }, { 0x07, 6, -10 }, { 0x08, 5, -11 }, { 0x99, 3, 0 }, { 0x8a, -3, -10 } },
				{ { 0x56, -1, -16 }, { 0x01, 3, -14 }, { 0x02, 2, -14 }, { 0x03, 1, -13 }, { 0x04, 1, -14 }, { 0x05, 1, -15 }, { 0x06, 1, -14 }, { 0x07, 2, -12 }, { 0x08, 3, -13 }, { 0x9c, -1, -3 }, { 0x8d, 0, -15 } }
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

			Recti getVisiblePart(const Bitmap& bitmap, int fromY, int toY)
			{
				Vec2i first(bitmap.getWidth(), bitmap.getHeight());
				Vec2i last(-1, -1);
				for (int y = std::max(fromY, 0); y < std::min(toY, bitmap.getHeight()); ++y)
				{
					for (int x = 0; x < bitmap.getWidth(); ++x)
					{
						if ((bitmap.getPixel(x, y) >> 24) < 0x80)
							continue;
						first = Vec2i(std::min(first.x, x), std::min(first.y, y));
						last = Vec2i(std::max(last.x, x), std::max(last.y, y));
					}
				}
				return (last.x < 0) ? Recti(0, 0, bitmap.getWidth(), bitmap.getHeight()) : Recti(first.x, first.y, last.x - first.x + 1, last.y - first.y + 1);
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

			void paintGround(Painter& paint, int deck, int left, const Bitmap& bitmap, int bodyY)
			{
				// Up and down. The floor goes along with it, and there's solid ground below
				const auto getBodyPixel = [&](int x, int y, int depth)
				{
					const uint32 pixel = bitmap.getPixel((left + x) & 127, bodyY + ((deck * H + y) & 127)) | 0xff000000;
					return mix(pixel, rgb(0x100818), std::max(150 - depth * 14, 70));
				};
				for (int x = 0; x < W; ++x)
				{
					const int rise = getRise(deck, (float)(left + x));
					if (rise > 0)
					{
						for (int y = FLOOR_Y; y < H; ++y)
							paint.rect(x, y - rise, 1, 1, paint.mBitmap.getPixel(paint.mX + x, paint.mY + y));
						for (int y = H - rise; y < H; ++y)
							paint.rect(x, y, 1, 1, getBodyPixel(x, y, y - (H - rise)));
					}
					const int drop = getDrop(deck, (float)(left + x));
					for (int y = 0; y < drop; ++y)
						paint.rect(x, y, 1, 1, getBodyPixel(x, y, 12));
					if (drop > 2)
					{
						// Its lower edge, and a bit of shade below
						paint.rect(x, drop - 4, 1, 1, mix(paint.mBitmap.getPixel(paint.mX + x, paint.mY + std::max(drop - 4, 0)), rgb(0xffffff), 60));
						paint.rect(x, drop - 3, 1, 2, mix(paint.mBitmap.getPixel(paint.mX + x, paint.mY + drop - 3), rgb(0xffffff), 120));
						paint.rect(x, drop - 1, 1, 1, rgb(0x100818));
						for (int y = 0; y < 6; ++y)
							paint.rect(x, drop + y, 1, 1, mix(paint.mBitmap.getPixel(paint.mX + x, paint.mY + drop + y), rgb(0x100818), 120 - y * 20));
					}
				}
			}

			const RomSprite SPRING = { { { ArtLoad::Type::NEMESIS, 0x1927fe, 0x9280 } }, 0x0a8b7c, { { 0x02375c, 0x04a4, 0 } } };
			struct Spring
			{
				Bitmap mBitmap;
				Vec2i mOrigin;
			};
			Spring gSpring;

			void paintProps(Painter paint, int map, int room, const Bitmap& bitmap, int bodyY)
			{
				const bool isShip = (map == 0);
				const bool isDepths = (map == DEPTHS_MAP);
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
				Bitmap floor;
				floor.create(W, H - FLOOR_Y, 0);
				for (int y = FLOOR_Y; y < H; ++y)
				{
					for (int x = 0; x < W; ++x)
						floor.setPixel(x, y - FLOOR_Y, paint.mBitmap.getPixel(paint.mX + x, paint.mY + y - (isDepths ? getRise(deck, (float)(left + x)) : 0)));
				}
				if (!isDepths)				// There it's been painted that way
					paintGround(paint, deck, left, bitmap, bodyY);
				const auto getGround = [&](int x)  { return FLOOR_Y - getRise(deck, (float)(left + x)); };

				if (isShip)
					furniture::paint(paint.mBitmap, paint.mX, paint.mY, room);
				if (room == getMap().mHall)
				{
					// The long table, with the button in the middle
					props::paint(paint.mBitmap, paint.mX + getMap().mButtonX - left, paint.mY + getGround(getMap().mButtonX - left) - 1, props::TABLE);
				}
				if (map == 2 && room == 11)
				{
					// Robotnik's rings
					const int pileX = 96;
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
							uint32 color = floor.getPixel(from + x, y);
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
					icons::paintMonitor(paint.mBitmap, paint.mX + x, paint.mY + getGround(x), (k == 0) ? icons::LIGHTNING : icons::FIRE, (k == 0) ? rgb(0xfcb400) : rgb(0xd82424));
				}
				if (repair[2] == room)
				{
					// The radio, with a mast and its waves
					props::paint(paint.mBitmap, paint.mX + getRepairX(Sabotage::COMMS) - left, paint.mY + getGround(getRepairX(Sabotage::COMMS) - left) - 1, props::RADIO);
				}
				if (getMap().mVitalsRoom == room)
				{
					// Who's still well: a green line on a dark screen
					props::paint(paint.mBitmap, paint.mX + getMap().mVitalsX - left, paint.mY + getGround(getMap().mVitalsX - left) - 1, props::VITALS);
				}
				if (getLookout().mCamsRoom == room)
				{
					// The desk with all the screens. What's on them gets drawn later, it's live
					const int x = getLookout().mCamsX - left;
					int base = getGround(x);
					for (int k = -44; k <= 44; k += 4)
						base = std::min(base, getGround(x + k));
					for (const int foot : { x - 41, x + 41 })
						paint.box(foot - 3, base - 1, 6, std::max(getGround(foot) - base + 1, 1), rgb(0x904824));
					machines::paintSecurity(paint.mBitmap, paint.mX + x, paint.mY + base);
				}
				if (getLookout().mScopeRoom == room)
				{
					// Binoculars on a stand, as on a lookout tower
					const int x = getLookout().mScopeX - left;
					const int floor = getGround(x);
					paint.box(x - 11, floor - 5, 22, 5, rgb(0x707898));
					paint.box(x - 3, floor - 27, 6, 23, rgb(0x9098b8));
					paint.box(x - 7, floor - 31, 14, 5, rgb(0x606888));
					paint.box(x - 15, floor - 42, 27, 12, rgb(0xd0a030));
					paint.box(x + 11, floor - 44, 7, 16, rgb(0xe8c050));
					paint.box(x - 19, floor - 40, 5, 8, rgb(0x383c58));
					paint.rect(x + 18, floor - 42, 2, 12, rgb(0x90e0ff));
					paint.rect(x + 18, floor - 42, 1, 4, rgb(0xffffff));
					paint.rect(x - 12, floor - 37, 21, 1, rgb(0x906818));
				}
				if (Game::getCamAt(room) >= 0)
				{
					// Below the ceiling, on an arm
					const int x = W / 2;
					paint.box(x - 2, 6, 5, 9, rgb(0x707898));
					paint.box(x - 9, 14, 21, 11, rgb(0xb0b8d0));
					paint.box(x - 14, 16, 6, 8, rgb(0x404860));
					paint.rect(x - 14, 18, 2, 4, rgb(0x90e0ff));
					paint.rect(x + 6, 21, 3, 3, rgb(0x601818));
				}
				for (int k = 0; k < getMap().mStations.mCount; ++k)
				{
					const Station& station = getMap().mStations[k];
					if (station.mRoom != room)
						continue;
					int base = getStationY(station) - deck * H;
					if (station.mY == FLOOR_Y)
					{
						// On a slope, it stands on something that's level
						const int REACH = 24;
						for (int x = -REACH; x <= REACH; x += 4)
							base = std::min(base, getFloor(deck, (float)(station.mX + x)) - deck * H);
						for (int x = -REACH; x <= REACH; ++x)
						{
							const int ground = getFloor(deck, (float)(station.mX + x)) - deck * H;
							for (int y = base; y < ground; ++y)
								paint.rect(station.mX - left + x, y, 1, 1, (y == base) ? rgb(0xb4b4d8) : (x == -REACH || x == REACH) ? rgb(0x240024) : (((x + REACH) / 6 + (y - base) / 4) & 1) ? rgb(0x48486c) : rgb(0x6c6c90));
						}
					}
					machines::paint(paint.mBitmap, paint.mX + station.mX - left, paint.mY + base, station);
				}
				for (const Lever& lever : getMap().mLevers)
				{
					if (lever.mRoom != room)
						continue;
					// A handle on a rope
					const int x = lever.mX - left;
					for (int y = 0; y < 86; ++y)
						paint.rect(x - 1, y, 3, 1, ((y / 3) & 1) ? rgb(0xd8a860) : rgb(0x906020));
					props::paint(paint.mBitmap, paint.mX + x, paint.mY + 84, props::HANDLE);
				}
				for (const Vent& vent : getMap().mVents)
				{
					if (vent.mRoom != room)
						continue;
					// In a yellow and black frame, so that nobody has to look for it
					props::paint(paint.mBitmap, paint.mX + vent.mX - left, paint.mY + getGround(vent.mX - left) - 1, props::VENT);
				}
				for (const Shaft& shaft : getMap().mShafts)
				{
					if (shaft.mDeck == deck && shaft.mSpringX / ROOM_WIDTH == column)
					{
						const int x = shaft.mSpringX - left;
						// One of the game's own
						const Bitmap& picture = gSpring.mBitmap;
						const Vec2i origin = gSpring.mOrigin;
						if (!picture.empty())
						{
							for (int y = 0; y < picture.getHeight(); ++y)
							{
								for (int i = 0; i < picture.getWidth(); ++i)
								{
									const uint32 pixel = picture.getPixel(i, y);
									if ((pixel >> 24) >= 0x80)
										paint.rect(x - origin.x + i, getGround(x) - picture.getHeight() + y, 1, 1, pixel);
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
				for (int side = 0; side < 2 && !isDepths; ++side)
				{
					const bool isHull = (side == 0) ? getMap().isWall(deck, column) : getMap().isWall(deck, column + 1);
					const int x = (side == 0) ? 0 : (ROOM_WIDTH - 8);
					paint.box(x, 0, 8, isHull ? getGround(x) : 66, steel);
					for (int k = 6; k < (isHull ? (getGround(x) - 5) : 62); k += 12)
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


		int Art::getCrewBody(int character)			{ return (getMember(character).mBody < 3) ? getMember(character).mBody : 0; }
		uint32 Art::getCrewFur(int character)		{ return (getMember(character).mBody < 3) ? getMember(character).mFur : rgb(0xf08020); }
		uint32 Art::dye(uint32 pixel, int body, uint32 fur)  { return (fur == 0) ? pixel : spygame::dye(pixel, body, fur); }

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
			mIsPainting = false;
			mFailed = false;
			rides::release();
			furniture::release();
			for (auto& column : mColumns)
				column.reset();
			mSky.reset();
			mLogo[0].reset(), mLogo[1].reset();
			mParts.reset();
			mCapsule.reset();
			mCostumes.clear();
			mHats.clear();
			mHatPictures.clear();
			for (std::unique_ptr<Picture>& doctor : mDoctor)
				doctor.reset();
			for (auto& prop : mProps)
				prop[0].reset(), prop[1].reset();
			for (std::unique_ptr<Picture>& thing : mThings)
				thing.reset();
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

		bool Art::finishRoom(int room, const Bitmap& bitmap, int fromY, int bodyY)
		{
			std::unique_ptr<DrawerTexture>& column = mColumns[room % ATLAS_COLUMNS];
			const int height = H * ((getMap().getNumRooms() + ATLAS_COLUMNS - 1) / ATLAS_COLUMNS);
			if (!column || column->accessBitmap().getHeight() != height)
			{
				column.reset(new DrawerTexture());
				column->accessBitmap().create(W, height, 0xff000000);
			}
			Bitmap& target = column->accessBitmap();
			const int top = room / ATLAS_COLUMNS * H;
			if (!mIsPainting)
			{
				for (int y = 0; y < H; ++y)
				{
					for (int x = 0; x < W; ++x)
						target.setPixel(x, top + y, bitmap.getPixel(x, fromY + y) | 0xff000000);
				}
				if (getMap().hasRoom(room))
					paintProps(Painter { target, 0, top }, mMap, room, bitmap, bodyY);
				mPaintProgress = rides::Progress();
				mIsPainting = true;
			}
			if (!rides::paint(target, top, room, mPaintProgress))
				return false;
			mIsPainting = false;
			column->bitmapUpdated();
			return true;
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

		void Art::clearCostumes()
		{
			mCostumes.clear();
			mBounds.clear();
			mHats.clear();						// Their numbers belong to others from now on
		}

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
			mIsPainting = false;
			mRepairs.clear();
		}

		namespace
		{
			// Unpacking a zone takes a moment, so that's done on the side
			struct Unpacking
			{
				int mMap = 0, mStep = 0;
				uint8 mZone = 0, mAct = 0;
				std::vector<romsprites::LevelPiece> mPieces;
				Vec2i mSize;
				uint32 mEmpty = 0;
				Bitmap mBitmap;
				bool mIsFine = false;
				std::atomic<bool> mIsDone { false };
				Thread mThread = nullptr;
				int mNextRoom = 0;
				uint32 mRides = 0;				// Their pictures, too
				std::vector<int> mRooms;		// Only for a map with art of its own
				std::vector<int8> mRises, mDrops;

				~Unpacking()
				{
					if (nullptr != mThread)
					{
						threadJoin(mThread, U64_MAX);
						threadFree(mThread);
					}
				}
			};
			std::unique_ptr<Unpacking> gUnpacking;

			void unpackFunc(void* argument)
			{
				Unpacking& work = *static_cast<Unpacking*>(argument);
				if (work.mZone == OWN_ART)
				{
					paintDepths((int)work.mRooms.size(), work.mRooms.empty() ? nullptr : &work.mRooms[0], work.mRooms.empty() ? nullptr : &work.mRises[0], work.mRooms.empty() ? nullptr : &work.mDrops[0], work.mBitmap);
					work.mIsFine = true;
				}
				else
					work.mIsFine = romsprites::drawLevelPieces(work.mZone, work.mAct, &work.mPieces[0], work.mPieces.size(), work.mSize.x, work.mSize.y, work.mBitmap, work.mEmpty);
				if (work.mStep == 0)
				{
					rides::unpack(work.mRides);
					if (work.mMap == 0)
						furniture::unpack();
					if (gSpring.mBitmap.empty())
						romsprites::draw(SPRING, false, gSpring.mBitmap, &gSpring.mOrigin);
				}
				work.mIsDone = true;
			}

			// True as soon as it's there
			bool unpack(int map, int step, uint8 zone, uint8 act, const std::vector<romsprites::LevelPiece>& pieces, int width, int height, uint32 empty, const MapArt::Batch* ownRooms = nullptr)
			{
				if (gUnpacking && !gUnpacking->mIsDone)
					return false;
				if (gUnpacking && gUnpacking->mMap == map && gUnpacking->mStep == step)
					return true;
				gUnpacking.reset(new Unpacking());		// Whatever was there was for another map
				Unpacking& work = *gUnpacking;
				work.mMap = map;
				work.mStep = step;
				work.mZone = zone;
				work.mAct = act;
				work.mPieces = pieces;
				work.mSize = Vec2i(width, height);
				work.mEmpty = empty;
				work.mRides = rides::getKinds();
				for (int k = 0; nullptr != ownRooms && k < ownRooms->mNumRooms; ++k)
				{
					// The thread can't ask for the ground, somebody might change the map in the meantime
					const int room = ownRooms->mRooms[k];
					const int left = room % getMap().mPerDeck * W;
					work.mRooms.push_back(room);
					for (int x = 0; x < W; ++x)
					{
						work.mRises.push_back((int8)getRise(room / getMap().mPerDeck, (float)(left + x)));
						work.mDrops.push_back((int8)getDrop(room / getMap().mPerDeck, (float)(left + x)));
					}
				}
				s32 priority = 0x30;
				svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
				work.mThread = threadCreate(unpackFunc, &work, 0x20000, priority + 1, 2, false);
				if (nullptr == work.mThread)
					work.mThread = threadCreate(unpackFunc, &work, 0x20000, priority + 1, -2, false);
				if (nullptr == work.mThread)
					unpackFunc(&work);
				return false;
			}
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
				if (!unpack(mMap, 0, art.mSkyZone, art.mSkyAct, (art.mSkyZone == OWN_ART) ? std::vector<romsprites::LevelPiece>() : std::vector<romsprites::LevelPiece>(art.mSky, art.mSky + 1), 512, 128, 0xff000000))
					return true;
				if (!gUnpacking->mIsFine)
					return false;
				bitmap = gUnpacking->mBitmap;
				gUnpacking.reset();
				rides::finish();
				int width = 512;
				if (art.mHasStars)
				{
					// The planet just ends somewhere. Its other half looks the same, the other way around
					const auto isEmpty = [&](int x)
					{
						for (int y = 0; y < 128; ++y)
						{
							if ((bitmap.getPixel(x, y) & 0xffffff) != 0)
								return false;
						}
						return true;
					};
					int left = 0;
					while (width > 256 && isEmpty(width - 1))
						--width;
					while (left < 128 && isEmpty(left))
						++left;
					width -= left;
					Bitmap both;
					both.create(width * 2, 128, 0);
					for (int y = 0; y < 128; ++y)
					{
						for (int x = 0; x < width; ++x)
						{
							const uint32 pixel = bitmap.getPixel(left + x, y);
							both.setPixel(x, y, pixel);
							both.setPixel(width * 2 - 1 - x, y, pixel);
						}
					}
					bitmap = both;
					width *= 2;
					paintStars(bitmap, 130);
				}
				mSkyIsOpaque = true;
				for (int k = 0; k < bitmap.getWidth() * bitmap.getHeight(); ++k)
					mSkyIsOpaque = mSkyIsOpaque && (bitmap.getData()[k] >> 24) == 0xff;
				sky->mTexture.bitmapUpdated();
				sky->mSize = Vec2i(width, 128);
				mSky = std::move(sky);
				++mMapStep;
				return true;
			}
			const MapArt::Batch& batch = art.mBatches[mMapStep - 1];
			// And what the hills are made of, below the rooms
			const int bodyY = H * batch.mNumRooms;
			const bool isOwn = (batch.mZone == OWN_ART);
			std::vector<romsprites::LevelPiece> pieces(batch.mPieces, batch.mPieces + batch.mCount);
			if (!isOwn)
			{
				pieces.push_back(getBody(batch.mZone, batch.mAct));
				pieces.back().mTarget = Recti(0, bodyY, 128, 128);
			}
			if (!unpack(mMap, mMapStep, batch.mZone, batch.mAct, pieces, W, bodyY + 128, 0xff100818, isOwn ? &batch : nullptr))
				return true;
			if (!gUnpacking->mIsFine)
				return false;
			Bitmap& bitmap = gUnpacking->mBitmap;
			int& room = gUnpacking->mNextRoom;
			if (room == 0 && art.mHasStars && batch.mZone == art.mSkyZone && batch.mAct == art.mSkyAct)
				paintStars(bitmap, 130 * batch.mNumRooms);
			if (room < batch.mNumRooms)
			{
				if (finishRoom(batch.mRooms[room], bitmap, room * H, bodyY))		// One at a time, so that nothing stutters
					++room;
				return true;
			}
			gUnpacking.reset();
			++mMapStep;
			mGapStep = 0;
			mGapsWithRide = 0;
			return true;
		}

		void Art::prepareGaps()
		{
			// What's in the gaps, one at a time, too
			while (mGapStep < getMap().getNumRooms())
			{
				const int room = mGapStep;
				if (!mIsPainting && (!getMap().isSky(room) || !rides::isCrossed(room)))
				{
					++mGapStep;
					continue;
				}
				mGapsWithRide |= 1u << room;
				std::unique_ptr<DrawerTexture>& column = mColumns[room % ATLAS_COLUMNS];
				if (!column)
				{
					++mGapStep;
					continue;
				}
				Bitmap& target = column->accessBitmap();
				const int top = room / ATLAS_COLUMNS * H;
				if (!mIsPainting)
				{
					for (int y = 0; y < H; ++y)
						memset(target.getPixelPointer(0, top + y), 0, W * sizeof(uint32));
					mPaintProgress = rides::Progress();
					mIsPainting = true;
				}
				if (!rides::paint(target, top, room, mPaintProgress))
					return;
				mIsPainting = false;
				++mGapStep;
				column->bitmapUpdated();
				return;
			}
			++mMapStep;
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
					// Some of them have a bigger head than others, and it's not always right above their feet
					const Bitmap& bitmap = const_cast<DrawerTexture&>(picture->mTexture).accessBitmap();
					const int top = getVisiblePart(bitmap, 0, bitmap.getHeight()).y;
					const Recti head = getVisiblePart(bitmap, top, top + 22);
					const int size = clamp(head.width, 24, 32);
					shrink(bitmap, Recti(head.x + (head.width - size) / 2, top, size, size), outPixels);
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

		void Art::prepareLogo(bool isHunt)
		{
			// The title cards' letters in gold, with the doctor behind them and two who'd rather not be seen
			std::unique_ptr<Picture>& result = mLogo[isHunt ? 1 : 0];
			result.reset(new Picture());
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
			if (titlecard::drawWord(isHunt ? "HIDEANDSEEK" : "EGGSPIONAGE", word))
			{
				// Only what's bright in there belongs to the letters. Bolder here, and evenly spaced
				std::vector<uint8> mask(WIDTH * HEIGHT, 0);
				static const uint8 ALL_WIDTHS[2][11] = { { 16, 16, 16, 16, 16, 8, 24, 16, 16, 16, 16 }, { 16, 8, 16, 16, 16, 16, 16, 16, 16, 16, 16 } };
				const uint8* const WIDTHS = ALL_WIDTHS[isHunt ? 1 : 0];
				const auto getGap = [&](int k)  { return (isHunt && (k == 4 || k == 7)) ? 13 : 4; };		// In front of that letter
				int inkFrom[11];
				int inkTo[11];
				int total = 0;
				const auto isInk = [&](int x, int y)  { const uint32 pixel = word.getPixel(x, y);  return (pixel >> 24) != 0 && std::max(pixel & 0xff, (pixel >> 8) & 0xff) >= 0x60; };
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
					total += std::max(inkTo[k] - inkFrom[k], 0) + 1 + ((k > 0) ? getGap(k) : 0);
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
					to += (k > 0) ? getGap(k) : 0;
					for (int y = 0; y < word.getHeight(); ++y)
					{
						for (int x = inkFrom[k]; x < inkTo[k]; ++x)
						{
							const int toX = to + x - inkFrom[k];
							if (isInk(x, y) && toX >= 0 && toX + 1 < WIDTH && TEXT_Y + y < HEIGHT)
								mask[toX + (TEXT_Y + y) * WIDTH] = mask[toX + 1 + (TEXT_Y + y) * WIDTH] = 1;
						}
					}
					to += inkTo[k] - inkFrom[k] + 1;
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
			result = makePicture(logo, Vec2i(WIDTH / 2, 0), false);
		}

		void Art::drawLogo(bool isHunt, int centerX, int y, const Color& color)
		{
			if (!mLogo[isHunt ? 1 : 0])
				prepareLogo(isHunt);
			draw(*mLogo[isHunt ? 1 : 0], (float)centerX, (float)y, 1.0f, color);
		}

		bool Art::prepare()
		{
			if (mFailed)
				return false;
			if (!mLogo[0])
			{
				prepareLogo(false);
				return true;
			}
			if (mMapStep <= (int)getMapArt(mMap).mNumBatches)
			{
				mFailed = !prepareRooms();
				return !mFailed;
			}
			if (mMapStep == (int)getMapArt(mMap).mNumBatches + 1)
			{
				useMap(mMap);
				prepareGaps();
				return true;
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

		void Art::drawRoom(int room, int x, int y, const Color& color, int from, int width)
		{
			std::unique_ptr<DrawerTexture>& column = mColumns[room % ATLAS_COLUMNS];
			if (!column)
				return;
			// There's nothing to see through in a room, so one in full light is a plain copy
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isPlain = (color.r >= 1.0f && color.g >= 1.0f && color.b >= 1.0f && color.a >= 1.0f);
			if (isPlain)
				drawer.setBlendMode(BlendMode::OPAQUE);
			drawer.drawRect(Recti(x + from, y, width, H), *column, Recti(from, room / ATLAS_COLUMNS * H, width, H), isPlain ? Color::WHITE : color);
			if (isPlain)
				drawer.setBlendMode(BlendMode::ALPHA);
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
			const int x = clamp((place > W / 2) ? (place - 196) : (place + 36), 8, W - 168);
			const int y = clamp(job.mY - 74, 0, H - 88);
			LittleGame::setBackdrop(column->accessBitmap(), Vec2i(x, job.mRoom / ATLAS_COLUMNS * H + y));
		}

		void Art::drawSky(int x, const Recti& rect, const Color& color)
		{
			if (!mSky)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.pushScissor(rect);
			const bool isPlain = (mSkyIsOpaque && color.a >= 1.0f);		// Then every second line is just a copy of the one above
			if (isPlain)
				drawer.setBlendMode(BlendMode::OPAQUE);
			const int width = mSky->mSize.x * 2;
			for (int left = rect.x - ((x % width) + width) % width; left < rect.x + rect.width; left += width)
				drawer.drawRect(Recti(left, rect.y + rect.height - mSky->mSize.y * 2, width, mSky->mSize.y * 2), mSky->mTexture, color);
			if (isPlain)
				drawer.setBlendMode(BlendMode::ALPHA);
			drawer.popScissor();
		}

		static Vec2f gStretch(1.0f, 1.0f);		// For somebody who's been sat on

		void Art::draw(const Picture& picture, float x, float y, float size, const Color& color)
		{
			if (picture.mSize.x <= 0)
				return;
			const Rectf rect((float)roundToInt(x - (float)picture.mOrigin.x * size * gStretch.x), (float)roundToInt(y - (float)picture.mOrigin.y * size * gStretch.y), (float)picture.mSize.x * size * gStretch.x, (float)picture.mSize.y * size * gStretch.y);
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
			Picture* const picture = (member.mBody == 3) ? getNorbertPicture(frame, flip) : getActorPicture(character, actor.getFrame(frame), flip);
			if (nullptr != picture && picture->mHead.x < 0)
			{
				for (const Head& head : HEADS[body])
				{
					if (head.mFrame == frame)
						picture->mHead = picture->mOrigin + Vec2i(flip ? (-1 - head.mX) : head.mX, head.mY);
				}
			}
			return picture;
		}

		void Art::drawCharacter(bool badniks, int character, Pose pose, float ticks, float x, float y, bool toRight, const Color& color, float scale, const Vec2f& stretch)
		{
			gStretch = stretch;
			struct Reset { ~Reset()  { gStretch = Vec2f(1.0f, 1.0f); } } reset;
			if (badniks)
			{
				const int frame = ((int)(ticks / 9.0f) & 1);
				const auto& pictures = mBadniks[character % MAX_PLAYERS];
				Picture* picture = pictures[pictures[frame][0] ? frame : 0][toRight ? 1 : 0].get();
				if (nullptr == picture)
					return;
				const Picture& first = pictures[0][0] ? *pictures[0][0] : *picture;
				const float size = std::min(1.0f, std::min(46.0f / (float)first.mSize.y, 60.0f / (float)first.mSize.x));
				const int kind = BADNIKS[character % MAX_PLAYERS];
				if (isFlying(kind))
					y -= 7.0f - std::sin(ticks * 0.08f) * 2.5f;		// Those three fly
				const float hop = (pose == Pose::WALK) ? std::fabs(std::sin(ticks * 0.16f)) * 3.0f : 0.0f;
				draw(*picture, x, y - hop, size * scale, color);
				drawHatOn(true, character, *picture, ticks, x, y - hop, toRight, size * scale, color);
				return;
			}
			int bottom = 0;
			Picture* picture = getCrewPicture(character, pose, ticks, !toRight, bottom);
			if (nullptr == picture)
				return;
			const float centerY = y - (float)bottom * scale * stretch.y;
			if (character < FIRST_COSTUME && getMember(character).mBody == 1 && pose != Pose::BALL && pose != Pose::HURT)
			{
				Picture* tails = getActorPicture(character, mActors[1].getTails((int)ticks, false), !toRight);
				if (nullptr != tails)
					draw(*tails, x, centerY, scale, color);
			}
			draw(*picture, x, centerY, scale, color);
			if (pose != Pose::BALL)
			{
				const float lift = (pose == Pose::HURT) ? (4.0f + std::fabs(std::sin(ticks * 0.2f)) * 5.0f) : 0.0f;		// Nearly loses it
				drawHatOn(false, character, *picture, ticks, x, centerY - lift * scale, toRight, scale, color);
			}
		}

		void Art::setHat(bool badniks, int character, int hat)
		{
			mHats[character * 2 + (badniks ? 1 : 0)] = hat;
		}

		Art::Picture* Art::getHatPicture(int hat, int frame, bool flip)
		{
			const hats::Info& info = hats::getInfo(hat);
			if (info.mWidth == 0)
				return nullptr;
			frame = info.mMoves ? (frame & 1) : 0;
			flip = flip && info.mTurns;
			std::unique_ptr<Picture>& picture = mHatPictures[hat * 4 + frame * 2 + (flip ? 1 : 0)];
			if (!picture)
			{
				Bitmap bitmap;
				bitmap.create(info.mWidth, info.mHeight, 0);
				hats::paint(hat, frame, (uint32_t*)bitmap.getData());
				picture = makePicture(bitmap, Vec2i(info.mWidth / 2, info.mHeight), flip);
			}
			return picture.get();
		}

		void Art::drawHat(int hat, int frame, float x, float y, bool flip, const Color& color, float scale)
		{
			const Picture* picture = getHatPicture(hat, frame, flip);
			if (nullptr != picture)
				draw(*picture, x, y, scale, color);
		}

		void Art::drawHatOn(bool badniks, int character, Picture& picture, float ticks, float x, float y, bool toRight, float size, const Color& color)
		{
			if (mHats.empty())
				return;
			const auto it = mHats.find(character * 2 + (badniks ? 1 : 0));
			if (it == mHats.end() || it->second == hats::NONE)
				return;
			if (picture.mHead.x < 0)
			{
				// Where's the head? The first row with more than just the tip of a spike or an ear, and then the middle of what's a bit below that
				const Bitmap& bitmap = picture.mTexture.accessBitmap();
				const auto getWidest = [&](int row)
				{
					Vec2i best;			// Where it begins, and how long it is
					for (int column = 0, length = 0; column < picture.mSize.x; ++column)
					{
						length = ((bitmap.getPixel(column, row) >> 24) >= 0x80) ? (length + 1) : 0;
						if (length > best.y)
							best = Vec2i(column - length + 1, length);
					}
					return best;
				};
				int top = 0;
				while (top < picture.mSize.y - 6 && getWidest(top).y < 9)
					++top;
				if (top >= picture.mSize.y / 2)
					top = 0;
				const Vec2i part = getWidest(std::min(top + 5, picture.mSize.y - 1));
				picture.mHead = Vec2i((part.y > 0) ? (part.x + part.y / 2) : (picture.mSize.x / 2), top + 3);
			}
			const hats::Info& info = hats::getInfo(it->second);
			const float bob = (info.mDepth < 0) ? std::sin(ticks * 0.07f) * 1.5f : 0.0f;		// Some of them float
			drawHat(it->second, (int)(ticks / 6.0f), x + (float)(picture.mHead.x - picture.mOrigin.x + (toRight ? info.mShift : -info.mShift)) * size * gStretch.x, y + ((float)(picture.mHead.y - picture.mOrigin.y + info.mDepth + 1) + bob) * size * gStretch.y, !toRight, color, size);
		}

		Rectf Art::getBounds(bool badniks, int character)
		{
			const int key = character * 2 + (badniks ? 1 : 0);
			const auto it = mBounds.find(key);
			if (it != mBounds.end())
				return it->second;
			int bottom = 0;
			float size = 1.0f;
			const Picture* picture = badniks ? mBadniks[character % MAX_PLAYERS][0][1].get() : getCrewPicture(character, Pose::STAND, 0.0f, false, bottom);
			if (nullptr == picture)
				return Rectf(-15.0f, -40.0f, 30.0f, 40.0f);		// It isn't there yet
			const Recti part = getVisiblePart(const_cast<DrawerTexture&>(picture->mTexture).accessBitmap(), 0, picture->mSize.y);
			if (badniks)
				size = std::min(1.0f, std::min(46.0f / (float)picture->mSize.y, 60.0f / (float)picture->mSize.x));
			Rectf bounds((float)(part.x - picture->mOrigin.x) * size, (float)(part.y - picture->mOrigin.y - bottom) * size, (float)part.width * size, (float)part.height * size);
			if (badniks && isFlying(BADNIKS[character % MAX_PLAYERS]))
				bounds.y -= 7.0f;
			if (!badniks && character < FIRST_COSTUME && getMember(character).mBody == 1)
			{
				bounds.x -= 12.0f;				// Two tails
				bounds.width += 12.0f;
			}
			mBounds[key] = bounds;
			return bounds;
		}

		bool Art::getFigure(bool badniks, int character, int size, uint32* outPixels)
		{
			// In their real size with every pixel, except for those that are too big for it
			std::vector<Picture*> pictures;
			if (badniks)
				pictures.push_back(mBadniks[character % MAX_PLAYERS][0][1].get());
			else
			{
				int bottom = 0;
				if (character < FIRST_COSTUME && getMember(character).mBody == 1)
					pictures.push_back(getActorPicture(character, mActors[1].getTails(0, false), false));
				pictures.push_back(getCrewPicture(character, Pose::STAND, 0.0f, false, bottom));
			}
			Recti all;								// Seen from their origin
			bool isFirst = true;
			for (Picture*& picture : pictures)
			{
				if (nullptr == picture)
					continue;
				Recti part = getVisiblePart(picture->mTexture.accessBitmap(), 0, picture->mSize.y);
				part.x -= picture->mOrigin.x;
				part.y -= picture->mOrigin.y;
				if (isFirst)
					all = part;
				const int right = std::max(all.x + all.width, part.x + part.width);
				const int bottom = std::max(all.y + all.height, part.y + part.height);
				all.x = std::min(all.x, part.x);
				all.y = std::min(all.y, part.y);
				all.width = right - all.x;
				all.height = bottom - all.y;
				isFirst = false;
			}
			memset(outPixels, 0, (size_t)(size * size) * sizeof(uint32));
			if (isFirst)
				return false;
			const int longest = std::max(size, std::max(all.width, all.height));
			const int width = all.width * size / longest;
			const int height = all.height * size / longest;
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					// The average of everything that ends up in this pixel
					const int fromX = x * longest / size;
					const int fromY = y * longest / size;
					const int toX = std::max((x + 1) * longest / size, fromX + 1);
					const int toY = std::max((y + 1) * longest / size, fromY + 1);
					int sum[3] = { 0, 0, 0 };
					int count = 0;
					for (int row = fromY; row < toY; ++row)
					{
						for (int column = fromX; column < toX; ++column)
						{
							uint32 pixel = 0;
							for (Picture* picture : pictures)
							{
								if (nullptr == picture)
									continue;
								const Bitmap& bitmap = picture->mTexture.accessBitmap();
								const int sourceX = all.x + column + picture->mOrigin.x;
								const int sourceY = all.y + row + picture->mOrigin.y;
								if (sourceX >= 0 && sourceY >= 0 && sourceX < bitmap.getWidth() && sourceY < bitmap.getHeight() && (bitmap.getPixel(sourceX, sourceY) >> 24) >= 0x80)
									pixel = bitmap.getPixel(sourceX, sourceY);
							}
							if (pixel == 0)
								continue;
							++count;
							for (int i = 0; i < 3; ++i)
								sum[i] += (pixel >> (i * 8)) & 0xff;
						}
					}
					if (count * 2 >= (toX - fromX) * (toY - fromY))
						outPixels[(size - width) / 2 + x + (size - height + y) * size] = 0xff000000 | (uint32)(sum[0] / count) | ((uint32)(sum[1] / count) << 8) | ((uint32)(sum[2] / count) << 16);
				}
			}
			return true;
		}

		void Art::drawFigure(bool badniks, int character, const Recti& rect, const Color& color)
		{
			const Rectf bounds = getBounds(badniks, character);
			const float scale = std::min(1.0f, std::min((float)rect.width / bounds.width, (float)rect.height / bounds.height));
			drawCharacter(badniks, character, Pose::STAND, 0.0f, (float)rect.x + (float)rect.width * 0.5f - (bounds.x + bounds.width * 0.5f) * scale, (float)(rect.y + rect.height) - (bounds.y + bounds.height) * scale, true, color, scale);
		}

		void Art::drawPortrait(bool badniks, int character, const Recti& rect, const Color& color, float zoom)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.pushScissor(rect);
			if (badniks)
			{
				const Picture* picture = mBadniks[character % MAX_PLAYERS][0][1].get();
				if (nullptr != picture)
				{
					const float size = std::min(zoom, std::max((float)rect.height / (float)picture->mSize.y, (float)rect.width / (float)picture->mSize.x));
					draw(*picture, (float)(rect.x + rect.width / 2), (float)rect.y + std::max((float)picture->mSize.y * size, (float)rect.height), size, color);
				}
			}
			else
			{
				int bottom = 0;
				Picture* picture = getCrewPicture(character, Pose::STAND, 0.0f, false, bottom);
				if (nullptr != picture)
				{
					// With a hat, it needs a bit more room above the head
					const auto it = mHats.find(character * 2);
					const hats::Info& hat = hats::getInfo((it != mHats.end()) ? it->second : 0);
					const int down = clamp(hat.mHeight - hat.mDepth - 5, 0, (int)((float)rect.height / zoom) / 3);
					const float x = (float)(rect.x + rect.width / 2) - 1.0f;
					const float y = (float)rect.y + (float)(picture->mOrigin.y + down) * zoom;
					draw(*picture, x, y, zoom, color);
					drawHatOn(false, character, *picture, 0.0f, x, y, true, zoom, color);
				}
			}
			drawer.popScissor();
		}

		const char* Art::getKind(bool badniks, int character)
		{
			static const char* const KINDS[4][3] = { { "Sonic's cousin", "Sonic in a costume", "Also quite fast" }, { "Tails' pen pal", "Two tails, no plane", "Knows about wires" }, { "Knuckles' neighbor", "Guards something, too", "Can't share grapes" }, { "Sonic's double", "Sonic's double", "Sonic's double" } };
			static const char* const ORIGINALS[3] = { "The one and only", "The one with the plane", "The one with the emerald" };
			if (badniks)
				return "Built by Robotnik";
			return (character < 3) ? ORIGINALS[character] : KINDS[getMember(character).mBody & 3][character % 3];
		}

		void Art::drawCapsule(float x, float y, const Color& color, float scale)
		{
			if (mCapsule)
				draw(*mCapsule, x, y, scale, color);
		}

		void Art::drawDoctor(float ticks, float x, float y, const Color& color)
		{
			const std::unique_ptr<Picture>& picture = mDoctor[((int)ticks / 8) & 1];		// He laughs
			if (picture)
				draw(*picture, x, y, 1.0f, color);
		}

		void Art::drawProp(props::Prop prop, float x, float y, bool flip, const Color& color, float scale)
		{
			std::unique_ptr<Picture>& picture = mProps[prop][flip ? 1 : 0];
			if (!picture)
			{
				const Vec2i size = props::getSize(prop);
				Bitmap bitmap;
				bitmap.create(size.x, size.y, 0);
				props::paint(bitmap, props::getOrigin(prop).x, props::getOrigin(prop).y, prop);
				picture = makePicture(bitmap, props::getOrigin(prop), flip);
			}
			draw(*picture, x, y, scale, color);
		}

		void Art::drawThing(int kind, float x, float y, const Color& color, const Vec2f& stretch)
		{
			std::unique_ptr<Picture>& picture = mThings[kind % hunt::NUM_KINDS];
			if (!picture)
			{
				Bitmap bitmap;
				things::paint(bitmap, kind);
				picture = makePicture(bitmap, Vec2i(bitmap.getWidth() / 2, bitmap.getHeight() - 1), false);
			}
			gStretch = stretch;
			draw(*picture, x, y, 1.0f, color);
			gStretch = Vec2f(1.0f, 1.0f);
		}

		void Art::makeHole(int room, int x)
		{
			std::unique_ptr<DrawerTexture>& column = mColumns[room % ATLAS_COLUMNS];
			if (!column)
				return;
			const Vec2i size = props::getSize(props::WAWARIO_JUMP);
			const Vec2i origin = props::getOrigin(props::WAWARIO_JUMP);
			Bitmap shape;
			shape.create(size.x, size.y, 0);
			props::paint(shape, origin.x, origin.y, props::WAWARIO_JUMP);

			Bitmap& target = column->accessBitmap();
			const int BORDER = 22;
			const int top = room / ATLAS_COLUMNS * H;
			const int left = clamp(x - origin.x, 0, W - size.x);
			const int ground = FLOOR_Y - getRise(room / getMap().mPerDeck, (float)(room % getMap().mPerDeck * ROOM_WIDTH + x));
			const int up = top + clamp(ground - 5 - origin.y, 0, H - size.y);
			Repair repair;
			repair.mColumn = room % ATLAS_COLUMNS;
			const int x0 = std::max(left - BORDER, 0);
			const int y0 = std::max(up - BORDER, top);
			repair.mRect = Recti(x0, y0, std::min(left + size.x + BORDER, W) - x0, std::min(up + size.y + BORDER, top + ground) - y0);
			const Recti& rect = repair.mRect;
			for (int row = 0; row < rect.height; ++row)
			{
				for (int col = 0; col < rect.width; ++col)
					repair.mPixels.push_back(target.getPixel(rect.x + col, rect.y + row));
			}

			const auto isOpen = [&](int px, int py)
			{
				px -= left;
				py -= up;
				return px >= 0 && py >= 0 && px < size.x && py < size.y && (shape.getPixel(px, py) >> 24) != 0;
			};
			const auto getNoise = [](int px, int py)  { return (((uint32)px * 374761393u + (uint32)py * 668265263u) * 1274126177u) >> 24; };
			const auto shade = [](uint32 pixel, float light)
			{
				uint32 result = 0xff000000;
				for (int shift = 0; shift < 24; shift += 8)
					result |= (uint32)clamp((int)((float)((pixel >> shift) & 0xff) * light), 0, 255) << shift;
				return result;
			};
			const auto mix = [](uint32 pixel, uint32 other, int share)
			{
				uint32_t result = 0xff000000;
				for (int shift = 0; shift < 24; shift += 8)
					result |= (uint32)(((int)((pixel >> shift) & 0xff) * (100 - share) + (int)((other >> shift) & 0xff) * share) / 100) << shift;
				return result;
			};
			const uint32 STONE = gear::rgb(0xc8b8a0);			// What's behind the color of the wall. That can be seen on dark ones, too
			const auto isInside = [&](int px, int py)  { return px >= rect.x && py >= rect.y && px < rect.x + rect.width && py < rect.y + rect.height; };

			// Cracks, away from the edges
			for (int k = 0; k < 12; ++k)
			{
				const float angle = (float)k * 0.5236f + (float)(getNoise(k, x) & 31) * 0.012f;
				float px = (float)(left + size.x / 2) + std::cos(angle) * 8.0f;
				float py = (float)(up + size.y / 2) + std::sin(angle) * 8.0f;
				int length = 9 + (int)(getNoise(x, k) % 14);
				bool wasOpen = false;
				float bend = 0.0f;
				for (int step = 0; step < 130 && length > 0; ++step)
				{
					if (step % 5 == 0)
						bend = ((float)(getNoise(k * 7 + step, room) & 63) - 31.5f) * 0.022f;
					px += std::cos(angle + bend);
					py += std::sin(angle + bend);
					const int ix = (int)px;
					const int iy = (int)py;
					if (!isInside(ix, iy))
						break;
					if (isOpen(ix, iy))
					{
						wasOpen = true;
						length = 9 + (int)(getNoise(x, k) % 14);
						continue;
					}
					if (!wasOpen)
						continue;
					const uint32 old = target.getPixel(ix, iy);
					const int light = (int)(old & 0xff) + (int)((old >> 8) & 0xff) + (int)((old >> 16) & 0xff);
					target.setPixel(ix, iy, (light < 150) ? mix(old, STONE, 38) : shade(old, 0.42f));
					--length;
				}
			}
			// The hole itself, with broken edges, and one can see how thick the wall is
			for (int row = 0; row < rect.height; ++row)
			{
				for (int col = 0; col < rect.width; ++col)
				{
					const int px = rect.x + col;
					const int py = rect.y + row;
					const uint32 pixel = repair.mPixels[(size_t)(row * rect.width + col)];
					if (isOpen(px, py))
					{
						const bool isEdge = !isOpen(px - 1, py - 1) || !isOpen(px - 2, py - 3) || !isOpen(px, py - 3) || !isOpen(px - 2, py);
						target.setPixel(px, py, isEdge ? shade(pixel, 0.30f) : 0);
						continue;
					}
					int distance = 9;
					for (int dy = -3; dy <= 3; ++dy)
					{
						for (int dx = -3; dx <= 3; ++dx)
						{
							if (isOpen(px + dx, py + dy))
								distance = std::min(distance, std::max(std::abs(dx), std::abs(dy)));
						}
					}
					if (distance > 3)
						continue;
					const uint32 noise = getNoise(px / 2, py / 2);
					if (distance == 1 && noise < 70)
						target.setPixel(px, py, 0);
					else if (distance == 1)
						target.setPixel(px, py, mix(pixel, STONE, 80));
					else if (distance == 2)
						target.setPixel(px, py, (noise < 170) ? mix(pixel, STONE, 55) : shade(pixel, 0.55f));
					else if (noise < 90)
						target.setPixel(px, py, mix(pixel, STONE, 30));
				}
			}
			column->bitmapUpdated();
			mRepairs.push_back(repair);
		}

		void Art::repairHoles()
		{
			for (size_t k = mRepairs.size(); k > 0; --k)
			{
				const Repair& repair = mRepairs[k - 1];
				std::unique_ptr<DrawerTexture>& column = mColumns[repair.mColumn];
				if (!column)
					continue;
				for (int row = 0; row < repair.mRect.height; ++row)
				{
					for (int col = 0; col < repair.mRect.width; ++col)
						column->accessBitmap().setPixel(repair.mRect.x + col, repair.mRect.y + row, repair.mPixels[(size_t)(row * repair.mRect.width + col)]);
				}
				column->bitmapUpdated();
			}
			mRepairs.clear();
		}

		void Art::drawWawarioPortrait(const Recti& rect, bool laughs, const Color& color)
		{
			// Too big for it, like for everything
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.pushScissor(rect);
			drawProp(laughs ? props::WAWARIO_LAUGH1 : props::WAWARIO_LAUGH0, (float)(rect.x + rect.width / 2), (float)(rect.y + rect.height) + 17.0f, false, color, 0.56f);
			drawer.popScissor();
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
