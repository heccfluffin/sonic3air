/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: The rides through Eggspionage's bigger places.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyRides.h"
#include "sonic3air/menu/N3DSSpyDepths.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSGearCanvas.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"

#include <3ds.h>


namespace n3ds
{
	namespace spygame
	{
		namespace rides
		{
			namespace
			{
				using gear::rgb;
				using gear::mix;

				const int W = ROOM_WIDTH;
				const int H = DECK_HEIGHT;
				const int TUBE = 17;				// From its middle to the outside
				const int BODY = 16;				// How far the middle of somebody rolling is above the path
				const int ROPE = 46;

				Color toColor(uint32 color, float alpha)
				{
					return Color((float)((color >> 16) & 0xff) / 255.0f, (float)((color >> 8) & 0xff) / 255.0f, (float)(color & 0xff) / 255.0f, alpha);
				}

				// ----- The zones' own things -----

				enum Thing { GEYSER = 0, SPRAY, FAN = SPRAY + 3, CANNON = FAN + 5, FOOT = CANNON + 3, CUP, MOTOR, POLE, CAPSULE, TROLLEY, LINK, GRIP, PLATFORM, BAR = PLATFORM + 3, CHUTE, NUM_THINGS };
				struct Picture
				{
					DrawerTexture mTexture;
					Vec2i mSize;
					Vec2i mOrigin;
				};
				std::unique_ptr<Picture> gThings[NUM_THINGS];
				const uint32 IS_GEYSER = 0x80000000;
				const uint32 HAS_PROPELLERS = 0x40000000;
				const int CHUTE_HEIGHT = 32;		// Below that, there's a bomb on it

				bool isLevel(const Ride& ride)		// From one side of a gap to the other
				{
					return std::abs(ride.mPath[ride.mCount - 1].mX - ride.mPath[0].mX) > W / 2;
				}

				// Unpacked on the side, and they become textures where that's allowed
				struct Unpacked
				{
					int mThing = 0;
					Bitmap mBitmap;
					Vec2i mOrigin;
				};
				std::vector<Unpacked> gUnpacked;

				void load(int thing, const romsprites::RomSprite& sprite, const uint8* frames, int count)
				{
					if (gThings[thing])
						return;
					romsprites::drawFrames(sprite, frames, count, [&](int k, Bitmap& bitmap, const Vec2i& origin)
					{
						gUnpacked.emplace_back();
						gUnpacked.back().mThing = thing + k;
						gUnpacked.back().mBitmap = bitmap;
						gUnpacked.back().mOrigin = origin;
					});
				}

				void draw(int thing, int x, int y, float alpha, int from = 0, int height = 10000)
				{
					if (thing < 0 || thing >= NUM_THINGS || !gThings[thing] || x < -80 || x > 480)
						return;
					Picture& picture = *gThings[thing];
					height = std::min(height, picture.mSize.y - from);
					if (height > 0)
						EngineMain::instance().getDrawer().drawRect(Recti(x - picture.mOrigin.x, y - picture.mOrigin.y + from, picture.mSize.x, height), picture.mTexture, Recti(0, from, picture.mSize.x, height), Color(1.0f, 1.0f, 1.0f, alpha));
				}

				const int DOME = 44;				// The top of the geyser. What's below looks the same again after each WAVE lines
				const int WAVE = 32;

				struct Near
				{
					float mDistance = 1.0e6f;
					float mSide = 0.0f;				// Above or left of it is negative
					float mAlong = 0.0f;
					int mPart = 0;
				};

				Near findNearest(const Ride& ride, float x, float y, int first, int last)
				{
					Near result;
					float along = 0.0f;
					for (int k = first; k < last; ++k)
					{
						const Point& from = ride.mPath[k];
						const Point& to = ride.mPath[k + 1];
						const float dx = (float)(to.mX - from.mX);
						const float dy = (float)(to.mY - from.mY);
						const float length = std::max(std::sqrt(dx * dx + dy * dy), 0.001f);
						const float px = x - (float)from.mX;
						const float py = y - (float)from.mY;
						const float way = clamp((px * dx + py * dy) / length, 0.0f, length);
						const float ox = px - dx * way / length;
						const float oy = py - dy * way / length;
						const float distance = std::sqrt(ox * ox + oy * oy);
						if (distance < result.mDistance)
						{
							result.mDistance = distance;
							result.mSide = (std::fabs(dx) >= std::fabs(dy) * 0.5f) ? oy : ox;
							result.mAlong = along + way;
							result.mPart = k;
						}
						along += length;
					}
					return result;
				}

				struct Painter
				{
					Bitmap& mBitmap;
					int mTop;
					int mLeft, mUp;					// Where the room is

					uint32 get(int x, int y) const	{ return mBitmap.getPixel(x, mTop + y); }
					void set(int x, int y, uint32 color)
					{
						if (x >= 0 && y >= 0 && x < W && y < H)
							mBitmap.setPixel(x, mTop + y, color | 0xff000000);
					}
					void tint(int x, int y, uint32 color, int strength)
					{
						if (x < 0 || y < 0 || x >= W || y >= H)
							return;
						const uint32 pixel = get(x, y);
						if ((pixel >> 24) < 0x80)
							mBitmap.setPixel(x, mTop + y, ((uint32)strength << 24) | (color & 0xffffff));		// There's only the sky behind it
						else
							set(x, y, mix(pixel, color, strength));
					}
					void rect(int x, int y, int width, int height, uint32 color)
					{
						for (int k = 0; k < height; ++k)
						{
							for (int i = 0; i < width; ++i)
								set(x + i, y + k, color);
						}
					}
					void box(int x, int y, int width, int height, uint32 color)
					{
						rect(x, y, width, height, rgb(0x100818));
						rect(x + 1, y + 1, width - 2, height - 2, color);
						rect(x + 1, y + 1, width - 2, 1, mix(color, rgb(0xffffff), 130));
						rect(x + 1, y + height - 2, width - 2, 1, mix(color, rgb(0x000000), 110));
					}
					void arrow(int x, int y, bool up)
					{
						for (int k = 0; k < 6; ++k)
							rect(x - k - 1, up ? (y + k) : (y - k), k * 2 + 3, 1, rgb(0x100818));
						for (int k = 0; k < 5; ++k)
							rect(x - k, up ? (y + 1 + k) : (y - 1 - k), k * 2 + 1, 1, rgb(0xfcd800));
					}
				};

				uint32 getMetal(float side, float radius, uint32 color)
				{
					// Round, with the light from the upper left
					const float place = side / radius;
					const int light = roundToInt(120.0f - std::fabs(place + 0.4f) * 190.0f);
					return (light > 0) ? mix(color, rgb(0xffffff), light) : mix(color, rgb(0x100818), std::min(-light, 200));
				}

				void paintBase(Painter& paint, const Ride& ride, bool back)
				{
					// What they climb onto. It's on the floor of its room
					const Point end = ride.getEnd(back);
					const int x = end.mX - paint.mLeft;
					const int floor = end.mY - paint.mUp;
					if (x < -40 || x > W + 40 || floor != FLOOR_Y)
						return;
					const bool begins = (!back ? ride.mBothWays : true);
					switch (ride.mKind)
					{
						case RideKind::CANNON:
						{
							if (begins)
								paint.arrow(x, floor - 84, true);
							break;
						}
						case RideKind::ZIPLINE:
						{
							const Point& high = ride.mPath[back ? 1 : (ride.mCount - 2)];
							const int rope = high.mY - paint.mUp - ROPE;
							for (int y = rope + 6; y < floor; ++y)
							{
								// A steel pole with a base
								const int half = (y >= floor - 3) ? 9 : (y >= floor - 7) ? 6 : 4;
								for (int i = -half; i < half; ++i)
									paint.set(x + i, y, (i == -half || i == half - 1 || y == floor - 1) ? rgb(0x100818) : getMetal((float)i + 0.5f, (float)half, ((y / 16) & 1) && half == 4 ? rgb(0xfcb424) : rgb(0xb4b4d8)));
							}
							if (begins)
								paint.arrow(x + 14, floor - 44, true);
							break;
						}
						case RideKind::SLIDE:
						{
							if (begins)
								paint.arrow(x, floor - 38, false);
							break;
						}
						default:
						{
							if (!begins)
								break;
							paint.arrow(x, floor - 62, true);
							break;
						}
					}
				}
			}

			bool isCrossed(int room)
			{
				const Map& map = getMap();
				for (const Ride& ride : map.mRides)
				{
					for (int ticks = 0; ticks <= ride.getTicks(); ++ticks)
					{
						float x = 0.0f;
						float y = 0.0f;
						ride.getPosition(ticks, false, x, y);
						if ((int)(y - 1.0f) / H * map.mPerDeck + (int)x / W == room)
							return true;
					}
				}
				return false;
			}

			bool paint(Bitmap& target, int top, int room, Progress& progress)
			{
				// Lots of pixels. Not all of them within one frame
				const uint64 started = svcGetSystemTick();
				const int BLOCK = 16;
				const float REACH = 62.0f;			// Nothing is further away from the path, and it's from the middle of a block
				const Map& map = getMap();
				Painter paint { target, top, room % map.mPerDeck * W, room / map.mPerDeck * H };
				const bool isGap = !map.hasRoom(room);
				const bool isShaft = (getMapIndex() == DEPTHS_MAP && (room == 9 || room == 21));		// Nothing but air in there
				int index = -1;
				for (const Ride& ride : map.mRides)
				{
					if (++index < progress.mRide)
						continue;
					const int last = ride.mCount - 1;
					float length = 0.0f;
					Recti area(1 << 20, 1 << 20, 0, 0);
					Vec2i corner(-(1 << 20), -(1 << 20));
					for (int k = 0; k <= last; ++k)
					{
						if (k > 0)
							length += std::sqrt((float)((ride.mPath[k].mX - ride.mPath[k - 1].mX) * (ride.mPath[k].mX - ride.mPath[k - 1].mX) + (ride.getPoint(k).mY - ride.getPoint(k - 1).mY) * (ride.getPoint(k).mY - ride.getPoint(k - 1).mY)));
						area.x = std::min(area.x, ride.mPath[k].mX - 30);
						area.y = std::min(area.y, ride.getPoint(k).mY - 70);
						corner.x = std::max(corner.x, ride.mPath[k].mX + 30);
						corner.y = std::max(corner.y, ride.getPoint(k).mY + 20);
					}
					const int fromX = std::max(area.x - paint.mLeft, 0);
					const int toX = std::min(corner.x - paint.mLeft, W);
					const int fromY = std::max(area.y - paint.mUp, 0);
					const int toY = std::min(corner.y - paint.mUp, H);
					if (fromX >= toX || fromY >= toY)
						continue;
					for (int blockY = std::max(progress.mY, fromY); blockY < toY; blockY += BLOCK)
					{
						if (svcGetSystemTick() - started > (uint64)268111 * 8)
						{
							progress.mRide = index;
							progress.mY = blockY;
							return false;
						}
						for (int blockX = fromX; blockX < toX; blockX += BLOCK)
						{
							if (findNearest(ride, (float)(paint.mLeft + blockX + BLOCK / 2), (float)(paint.mUp + blockY + BLOCK / 2), 0, last).mDistance > REACH)
								continue;
							for (int y = blockY; y < std::min(blockY + BLOCK, toY); ++y)
							{
								for (int x = blockX; x < std::min(blockX + BLOCK, toX); ++x)
								{
									const float placeX = (float)(paint.mLeft + x);
									const float placeY = (float)(paint.mUp + y);
									const bool isSolid = !isShaft && ((paint.get(x, y) >> 24) >= 0x80) && (isGap || y >= FLOOR_Y - getRise(room / map.mPerDeck, placeX) || y < 6 + getDrop(room / map.mPerDeck, placeX) || x < 10 || x >= W - 10);
									const bool isFree = (ride.mKind == RideKind::ZIPLINE || ride.mKind == RideKind::BARS || ride.mKind == RideKind::PARACHUTE || (ride.mKind == RideKind::LIFT && isLevel(ride)));
									if (!isFree && isSolid)
									{
										// A way through the floor, the wall or the rock. Not where it begins, though
										const Near body = findNearest(ride, placeX, placeY + (float)BODY, 0, last);
										const int space = (ride.mKind == RideKind::LIFT || (ride.mKind == RideKind::DRAFT && getMapIndex() == 6)) ? 33 : (ride.mKind == RideKind::SLIDE) ? 26 : 22;
										if (body.mDistance < (float)space && body.mAlong > 26.0f && body.mAlong < length - 26.0f)
											paint.tint(x, y, (body.mDistance > (float)(space - 2)) ? rgb(0x100818) : rgb(0x181028), (body.mDistance > (float)(space - 2)) ? 255 : 215);
									}
									switch (ride.mKind)
									{
										case RideKind::TUBE:
										{
											const Near near = findNearest(ride, placeX, placeY + (float)BODY, 0, last);
											const float distance = near.mDistance;
											if (distance > (float)TUBE || placeY >= (float)std::max(ride.mPath[near.mPart].mY, ride.mPath[near.mPart + 1].mY) + 2.0f)
												break;
											const int joint = (int)near.mAlong % 56;
											if (joint < 6 && near.mAlong > 8.0f && near.mAlong < length - 8.0f)
												paint.set(x, y, (distance > (float)TUBE - 1.2f || joint == 0 || joint == 5) ? rgb(0x100818) : getMetal(near.mSide, (float)TUBE, rgb(0xfcb424)));
											else if (distance > (float)TUBE - 1.2f)
												paint.set(x, y, rgb(0x143060));
											else if (distance > (float)TUBE - 3.4f)
												paint.set(x, y, (near.mSide < 0.0f) ? rgb(0xc8f8ff) : rgb(0x60b0e0));
											else
												paint.tint(x, y, (near.mSide > -11.0f && near.mSide < -7.5f) ? rgb(0xffffff) : rgb(0x3068c0), (near.mSide > -11.0f && near.mSide < -7.5f) ? 170 : 120);
											break;
										}
										case RideKind::LIFT:
										{
											if (isLevel(ride))
												break;
											const Near near = findNearest(ride, placeX, placeY, 0, last);
											const float side = std::fabs(placeX - (float)ride.mPath[0].mX);
											if (near.mDistance > side + 0.5f && placeY > (float)ride.mPath[0].mY)
												break;
											// Only the way through the floors. The pole is drawn later
											if (side > 34.0f || !isSolid || y >= FLOOR_Y + 40 || near.mAlong < 26.0f || near.mAlong > length - 26.0f)
												break;
											paint.set(x, y, (side > 32.0f) ? rgb(0x100818) : rgb(0x181028));
											break;
										}
										case RideKind::CANNON:
										{
											// Just a hint of where they'll fly
											const Near near = findNearest(ride, placeX, placeY + (float)BODY, 0, last);
											if (near.mDistance < 1.6f && (int)near.mAlong % 18 < 4 && near.mAlong > 60.0f)
												paint.tint(x, y, rgb(0xffffff), 150);
											break;
										}
										case RideKind::ZIPLINE:
										{
											const Near near = findNearest(ride, placeX, placeY + (float)ROPE, 1, last - 1);
											if (near.mDistance < 1.3f)
												paint.set(x, y, (((int)near.mAlong / 4) & 1) ? rgb(0xf0d090) : rgb(0xc09048));
											else if (near.mDistance < 2.4f)
												paint.set(x, y, rgb(0x100818));
											break;
										}
										case RideKind::SLIDE:
										{
											const Near near = findNearest(ride, placeX, placeY, 0, last);
											if (near.mSide < 0.0f || near.mDistance > 13.0f || (y >= FLOOR_Y && !isGap && (near.mAlong < 26.0f || near.mAlong > length - 26.0f)))
												break;
											static const uint32 SURFACES[3] = { 0xfcb424, 0x58c828, 0x38a0f8 };
											static const uint32 BELOW[3] = { 0x8848c0, 0xb08050, 0x2058b8 };
											const int style = (getMapIndex() == 5 || getMapIndex() == 6) ? (getMapIndex() - 4) : 0;
											const float depth = near.mDistance;
											if (depth > 11.5f)
												paint.set(x, y, rgb(0x100818));
											else if (depth < 4.0f)
												paint.set(x, y, mix(rgb(SURFACES[style]), rgb(0xffffff), (depth < 1.5f) ? 170 : 40));
											else
												paint.set(x, y, mix(rgb(BELOW[style]), rgb(0x100818), (((int)near.mAlong / 14) & 1) ? 70 : 10));
											break;
										}
										default:
											break;		// It's the air (or the water) that does it
									}
								}
							}
						}
					}
					progress.mY = 0;
					paintBase(paint, ride, true);
					paintBase(paint, ride, false);
				}
				progress = Progress();
				return true;
			}

			uint32 getColor(RideKind kind)
			{
				static const uint32 COLORS[(int)RideKind::_NUM] = { 0x50e0ff, 0xd0d0e8, 0xff7050, 0xffa0e0, 0xf0e060, 0xa0ffd0, 0xc8b0ff, 0xffffff };
				return COLORS[(int)kind % (int)RideKind::_NUM];
			}

			std::string getHint(const Ride& ride, bool back)
			{
				const Point to = ride.getEnd(back);
				const bool isUp = (to.mY <= ride.getEnd(!back).mY);
				const std::string place = getRoomName(to.mY / H * getMap().mPerDeck + to.mX / W);
				static const char* const NAMES[(int)RideKind::_NUM] = { "Tube", "Lift", "Cannon", "Zip line", "Slide", "Updraft", "Monkey bars", "Parachute" };
				return std::string(isUp ? "Up" : "Down") + ":  " + ((ride.mKind == RideKind::DRAFT && getMapIndex() == 6) ? "Geyser" : NAMES[(int)ride.mKind]) + " to the " + place;
			}

			uint32 getKinds()
			{
				uint32 kinds = 0;
				for (const Ride& ride : getMap().mRides)
					kinds |= 1u << (int)ride.mKind;
				if ((kinds >> (int)RideKind::DRAFT) & 1)
					kinds |= (getMapIndex() == 6) ? IS_GEYSER : 0;
				if (((kinds >> (int)RideKind::LIFT) & 1) && getMapIndex() == 0)
					kinds |= HAS_PROPELLERS;
				return kinds;
			}

			void unpack(uint32 kinds)
			{
				using namespace romsprites;
				const auto isThere = [&](RideKind kind)  { return ((kinds >> (int)kind) & 1) != 0; };
				static const uint8 FRAMES[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
				if (isThere(RideKind::DRAFT) && (kinds & IS_GEYSER))
				{
					// Hydrocity's own geyser
					const RomSprite sprite { { { ArtLoad::Type::KOSINSKI_MODULED, 0x391394, 0xa000 } }, 0x0a8d9c, { { 0x22ee10, 0x4500, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8dbc };
					load(GEYSER, sprite, &FRAMES[1], 1);
					load(SPRAY, sprite, &FRAMES[5], 3);
				}
				else if (isThere(RideKind::DRAFT))
				{
					// And its fans
					load(FAN, RomSprite { { { ArtLoad::Type::NEMESIS, 0x38fd88, 0x7940 } }, 0x0a8d9c, { { 0x22f3aa, 0x240b, 0, 0, 0, 0x100 } } }, FRAMES, 5);
				}
				if (isThere(RideKind::CANNON))
				{
					// Carnival Night's
					static const uint8 FOOT_FRAME = 9;
					RomSprite sprite { { { ArtLoad::Type::NEMESIS, 0x394ab6, 0x6a20 } }, 0x0a8fbc, { { 0x230a32, 0x4374, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8fdc };
					load(FOOT, sprite, &FOOT_FRAME, 1);
					sprite.mLoads[1] = sprite.mLoads[0];
					sprite.mLoads[0] = { ArtLoad::Type::CHARACTER_FRAME, 0x031b72, 0, 0x28ce74, 0x8900 };
					load(CANNON, sprite, &FRAMES[3], 3);
				}
				if (isThere(RideKind::LIFT) && (kinds & HAS_PROPELLERS))
				{
					// The Flying Battery's own platform, with the propeller below
					load(PLATFORM, RomSprite { { { ArtLoad::Type::NEMESIS, 0x14c926, 0x6f20 } }, 0x0a909c, { { 0x03a742, 0x2383, 0, 0, 0, 0x100 } } }, FRAMES, 3);
				}
				else if (isThere(RideKind::LIFT))
				{
					// Launch Base's: a cup on a turning pole
					const RomSprite sprite { { { ArtLoad::Type::NEMESIS, 0x3959de, 0x7860 } }, 0x0a929c, { { 0x22619a, 0x440d, 0, 0, 0, 0x100 } }, 0, 0, 0x0a92bc };
					load(CUP, sprite, &FRAMES[0], 1);
					load(MOTOR, sprite, &FRAMES[2], 2);
				}
				if (isThere(RideKind::TUBE))
					load(CAPSULE, RomSprite { { { ArtLoad::Type::NEMESIS, 0x3964fc, 0x8aa0 } }, 0x0a929c, { { 0x2291a4, 0x2455, 0, 0, 0, 0x100 } } }, &FRAMES[0], 1);
				if (isThere(RideKind::BARS))
					load(BAR, RomSprite { { { ArtLoad::Type::NEMESIS, 0x14c926, 0x6f20 } }, 0x0a909c, { { 0x03ad8a, 0x4379, 0, 0, 0, 0x100 } }, 0, 0, 0x0a90bc }, FRAMES, 1);
				if (isThere(RideKind::PARACHUTE))
					load(CHUTE, RomSprite { { { ArtLoad::Type::NEMESIS, 0x14dbc0, 0x5ca0 } }, 0x0a909c, { { 0x03c78e, 0x232b, 0, 0, 0, 0x100 } } }, &FRAMES[3], 1);
				if (isThere(RideKind::ZIPLINE))
					load(TROLLEY, RomSprite { { { ArtLoad::Type::NEMESIS, 0x3959de, 0x7860 } }, 0x0a929c, { { 0x026930, 0x2433, 0, 0, 0, 0x100 } } }, FRAMES, 3);
			}

			void finish()
			{
				for (Unpacked& unpacked : gUnpacked)
				{
					std::unique_ptr<Picture> picture(new Picture());
					picture->mSize = unpacked.mBitmap.getSize();
					picture->mOrigin = unpacked.mOrigin;
					picture->mTexture.accessBitmap() = unpacked.mBitmap;
					picture->mTexture.bitmapUpdated();
					gThings[unpacked.mThing] = std::move(picture);
				}
				gUnpacked.clear();
			}

			void release()
			{
				for (std::unique_ptr<Picture>& thing : gThings)
					thing.reset();
			}

			void drawPlatform(int x, int y, float clock, float alpha, bool flies);

			void drawAir(const Ride& ride, int left, int top, float clock, float alpha, int riders, int loading)
			{
				const Point& start = ride.mPath[0];
				const int x = start.mX - left;
				const int floor = start.mY - top;
				Drawer& drawer = EngineMain::instance().getDrawer();
				switch (ride.mKind)
				{
					case RideKind::DRAFT:
					{
						if (x < -50 || x > 450)
							break;
						const int highest = ride.mPath[1].mY - top - 34;
						if (gThings[GEYSER])
						{
							// It never quite stands still
							const int from = highest + roundToInt(std::sin(clock * 5.0f) * 4.0f + std::sin(clock * 8.3f) * 2.0f);
							const int center = x - gThings[GEYSER]->mSize.x / 2 + gThings[GEYSER]->mOrigin.x;
							const int up = gThings[GEYSER]->mOrigin.y;
							int phase = (int)(clock * 260.0f) % WAVE;
							for (int y = from + DOME; y < floor + 4; )
							{
								const int height = std::min(floor + 4 - y, WAVE * 3 - phase);
								if (y + height > -4 && y < 244)
									draw(GEYSER, center, y - (DOME + WAVE + phase) + up, alpha, DOME + WAVE + phase, height);
								y += height;
								phase = 0;
							}
							draw(GEYSER, center, from + up, alpha, 0, DOME);
							for (int k = 0; k < 12; ++k)
							{
								// What comes down again, and what splashes at the bottom
								const float age = std::fmod(clock * 1.5f + (float)(k * 37 % 100) / 100.0f, 1.0f);
								const float side = ((k & 1) ? 1.0f : -1.0f) * (14.0f + (float)(k * 23 % 17));
								const bool isLow = (k >= 8);
								const float y = isLow ? ((float)floor - 6.0f - age * 34.0f + age * age * 40.0f) : ((float)from + 14.0f - age * 40.0f + age * age * 96.0f);
								draw(SPRAY + k % 3, x + roundToInt(side * (0.7f + age * (isLow ? 1.2f : 1.0f))), roundToInt(y), alpha * std::min((1.0f - age) * 3.0f, 1.0f));
							}
							break;
						}
						for (int k = 0; k < 12; ++k)
						{
							// It's the air that does it: thin streaks, faster in the middle
							const int offset = (k * 29) % 45 - 22;
							const float way = std::fmod((float)(k * 53 % 97) / 97.0f + clock * (1.1f - std::fabs((float)offset) * 0.02f), 1.0f);
							const int y = floor - 20 - roundToInt(way * (float)(floor - 20 - highest));
							if (y > -20 && y < 244)
								drawer.drawRect(Recti(x + offset, y, 1, 10 + (k % 3) * 4), Color(0.9f, 1.0f, 1.0f, alpha * 0.5f * std::sin(way * 3.1416f)));
						}
						for (int k = -1; k <= 1; ++k)
							draw(FAN + (int)(clock * 24.0f + (float)k + 5.0f) % 5, x + k * 26, floor - 12, alpha);
						break;
					}

					case RideKind::CANNON:
					{
						const int aim = (loading < 12) ? 0 : (ride.mPath[ride.mCount - 1].mX > start.mX) ? 1 : -1;
						const int shake = (loading > 18 && (loading & 2)) ? 1 : 0;
						draw(CANNON + 1 + aim, x + shake, floor - 24, alpha);
						draw(FOOT, x, floor - 24, alpha);
						break;
					}

					case RideKind::BARS:
					{
						// They hang from the hull above
						const int from = ride.mPath[1].mX;
						const int to = ride.mPath[ride.mCount - 2].mX;
						const int ceiling = ride.mPath[1].mY / H * H - top;
						if (gThings[BAR])
						{
							for (int at = from + (to - from) % 32 / 2; at <= to; at += 32)
								draw(BAR, at - left, ceiling + gThings[BAR]->mOrigin.y - 6, alpha);
						}
						break;
					}

					case RideKind::LIFT:
					{
						if (gThings[PLATFORM])
						{
							if (riders == 0 && isLevel(ride))
								drawPlatform(ride.mPath[1].mX - left, ride.mPath[1].mY - top, clock, alpha, true);
							else if (riders == 0)
								drawPlatform(x, floor, clock, alpha, false);
							break;
						}
						const int end = ride.mPath[ride.mCount - 1].mY - top;
						const int low = std::max(floor, end);
						const int high = std::min(floor, end) - 66;
						// Its stripes turn
						const int phase = (riders > 0) ? 47 - (int)(clock * 60.0f) % 48 : 0;
						for (int y = high + 12 - phase; y < low - 12; y += 48)
						{
							const int from = std::max(high + 12 - y, 0);
							const int height = std::min(low - 12 - y, 48) - from;
							if (gThings[POLE] && height > 0 && y + from < 244 && y + from + height > -4)
								draw(POLE, x, y + gThings[POLE]->mOrigin.y, alpha, from, height);
						}
						draw(MOTOR, x, high + 12, alpha);
						draw(MOTOR, x, low - 12, alpha);
						if (riders == 0)
							draw(CUP, x, floor - 13, alpha);
						break;
					}

					case RideKind::TUBE:
					{
						// What the pipes stand on: the lower part of Launch Base's capsules
						for (int k = 0; k < 2; ++k)
						{
							const Point end = ride.getEnd(k != 0);
							if (gThings[CAPSULE])
								draw(CAPSULE, end.mX - left, end.mY - top - 48, alpha, 68);
						}
						break;
					}

					case RideKind::ZIPLINE:
					{
						if (riders == 0 && gThings[TROLLEY])
						{
							const Point& high = ride.mPath[1];
							drawHandle(high.mX - left + ((ride.mPath[2].mX > high.mX) ? 12 : -12), high.mY - top + 1, alpha);
						}
						break;
					}

					default:
						break;
				}
			}

			void drawPlatform(int x, int y, float clock, float alpha, bool flies)
			{
				const int frame = PLATFORM + (int)(clock * 30.0f) % 3;
				if (gThings[frame])
					draw(frame, x, y + gThings[frame]->mOrigin.y, alpha, 0, flies ? 1000 : 11);
			}

			bool drawPlatformOf(const Ride& ride, int left, int top, int x, int y, float clock, float alpha)
			{
				if (!gThings[PLATFORM])
					return false;
				if (isLevel(ride))
				{
					// They get on and off with a jump, so it stays next to the deck
					const int a = std::min(ride.mPath[1].mX, ride.mPath[2].mX) - left;
					const int b = std::max(ride.mPath[1].mX, ride.mPath[2].mX) - left;
					drawPlatform(clamp(x, a, b), ride.mPath[1].mY - top, clock, alpha, true);
				}
				else
					drawPlatform(x, y, clock, alpha, true);
				return true;
			}

			void drawChute(int x, int floor, float alpha)
			{
				if (gThings[CHUTE])
					draw(CHUTE, x, floor - 40 - CHUTE_HEIGHT + gThings[CHUTE]->mOrigin.y, alpha, 0, CHUTE_HEIGHT);
			}

			void drawLift(int x, int floor, float alpha)
			{
				// They stand in it: that's its front
				draw(CUP, x, floor - 13, alpha);
			}

			void drawHandle(int x, int floor, float alpha)
			{
				const int rope = floor - ROPE;
				draw(TROLLEY, x, rope + 8, alpha);
				draw(LINK, x, rope + 10, alpha);
				draw(LINK, x, rope + 14, alpha);
				draw(GRIP, x, rope + 14, alpha);
			}

			void drawGlass(int x, int floor, float alpha)
			{
				// A flash of light on it, in front of whoever is inside
				Drawer& drawer = EngineMain::instance().getDrawer();
				drawer.drawRect(Recti(x - 10, floor - BODY - 11, 20, 3), Color(1.0f, 1.0f, 1.0f, alpha * 0.55f));
			}

			void drawSmoke(int x, int floor, int ticks, float alpha)
			{
				if (ticks < 0 || ticks > 26)
					return;
				Drawer& drawer = EngineMain::instance().getDrawer();
				const float age = (float)ticks / 26.0f;
				for (int k = 0; k < 8; ++k)
				{
					const float angle = (float)k * 0.785f;
					const int size = 12 - ticks / 4;
					drawer.drawRect(Recti(x + roundToInt(std::cos(angle) * 26.0f * age) - size / 2, floor - 40 + roundToInt(std::sin(angle) * 14.0f * age) - size / 2, size, size), toColor((k & 1) ? 0xffffff : 0xffd890, alpha * (1.0f - age)));
				}
			}
		}
	}
}

#endif
