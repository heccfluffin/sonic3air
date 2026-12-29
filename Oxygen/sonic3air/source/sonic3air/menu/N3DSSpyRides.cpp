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
#include "sonic3air/menu/N3DSGearCanvas.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/drawing/Drawer.h"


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
						case RideKind::TUBE:
						{
							paint.box(x - 24, floor - 9, 48, 9, rgb(0xb4b4d8));
							for (int k = 0; k < 11; ++k)
								paint.rect(x - 22 + k * 4, floor - 5, 2, 3, (k & 1) ? rgb(0xfcd800) : rgb(0x181828));
							break;
						}
						case RideKind::LIFT:
						{
							paint.box(x - 25, floor - 62, 50, 7, rgb(0xfcb424));
							paint.arrow(x, floor - 70, ride.getEnd(!back).mY < end.mY);
							for (int k = 0; k < 12; ++k)
								paint.rect(x - 24 + k * 4, floor, 4, 4, (k & 1) ? rgb(0xfcd800) : rgb(0x181828));
							break;
						}
						case RideKind::CANNON:
						{
							if (!begins)
								break;
							// A thick barrel with golden rings
							for (int y = 0; y < 38; ++y)
							{
								const int half = (y < 7) ? 19 : (y > 30) ? 17 : 15;
								const uint32 color = (y < 7 || (y > 18 && y < 23)) ? rgb(0xfcb424) : rgb(0xc83028);
								for (int i = -half; i <= half; ++i)
									paint.set(x + i, floor - 38 + y, (std::abs(i) == half || y == 0 || y == 6 || y == 37) ? rgb(0x100818) : getMetal((float)i, (float)half, color));
							}
							for (int i = -13; i <= 13; ++i)
							{
								for (int y = 0; y < 3; ++y)
									paint.set(x + i, floor - 36 + y, rgb(0x100818));
							}
							for (int k = 0; k < 2; ++k)
							{
								for (int y = -7; y <= 7; ++y)
								{
									for (int i = -7; i <= 7; ++i)
									{
										const int square = i * i + y * y;
										if (square <= 52)
											paint.set(x + (k ? 15 : -15) + i, floor - 7 + y, (square > 34) ? rgb(0x100818) : (square > 18) ? rgb(0x585878) : (square > 5) ? rgb(0xb4b4d8) : rgb(0x303048));
									}
								}
							}
							paint.arrow(x, floor - 52, true);
							break;
						}
						case RideKind::ZIPLINE:
						{
							const Point& high = ride.mPath[back ? 1 : (ride.mCount - 2)];
							const int rope = high.mY - paint.mUp - ROPE;
							for (int y = rope - 5; y < floor; ++y)
							{
								paint.rect(x - 3, y, 6, 1, rgb(0x100818));
								paint.rect(x - 2, y, 4, 1, ((y / 6) & 1) ? rgb(0xb06828) : rgb(0x985018));
								paint.rect(x - 2, y, 1, 1, rgb(0xe0a058));
							}
							paint.box(x - 6, rope - 8, 12, 6, rgb(0xfcb424));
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
							// A grate with a fan below
							paint.box(x - 26, floor - 5, 52, 9, rgb(0x707898));
							for (int k = 0; k < 8; ++k)
								paint.rect(x - 22 + k * 6, floor - 3, 3, 5, rgb(0x181828));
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

			void paint(Bitmap& target, int top, int room)
			{
				const Map& map = getMap();
				Painter paint { target, top, room % map.mPerDeck * W, room / map.mPerDeck * H };
				const bool isGap = !map.hasRoom(room);
				for (const Ride& ride : map.mRides)
				{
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
					for (int y = fromY; y < toY; ++y)
					{
						for (int x = fromX; x < toX; ++x)
						{
							const float placeX = (float)(paint.mLeft + x);
							const float placeY = (float)(paint.mUp + y);
							const bool isSolid = ((paint.get(x, y) >> 24) >= 0x80) && (isGap || y >= FLOOR_Y - getRise(room / map.mPerDeck, placeX) || y < 6 + getDrop(room / map.mPerDeck, placeX) || x < 10 || x >= W - 10);
							if (ride.mKind != RideKind::ZIPLINE && isSolid)
							{
								// A way through the floor, the wall or the rock. Not where it begins, though
								const Near body = findNearest(ride, placeX, placeY + (float)BODY, 0, last);
								const int space = (ride.mKind == RideKind::LIFT) ? 24 : (ride.mKind == RideKind::SLIDE) ? 26 : 22;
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
									const Near near = findNearest(ride, placeX, placeY, 0, last);
									const float side = std::fabs(placeX - (float)ride.mPath[0].mX);
									if (near.mDistance > side + 0.5f && placeY > (float)ride.mPath[0].mY)
										break;
									if (side > 24.0f || placeY >= (float)std::max(ride.mPath[0].mY, ride.mPath[last].mY) || placeY < (float)std::min(ride.mPath[0].mY, ride.mPath[last].mY) - 56.0f)
										break;
									if (side >= 19.0f)
										paint.set(x, y, (side >= 23.0f || side < 20.0f) ? rgb(0x100818) : ((int)placeY % 12 < 2) ? rgb(0x585878) : rgb(0xa8b0d0));
									else if (side < 2.0f)
										paint.set(x, y, ((int)placeY % 6 < 4) ? rgb(0x888cb0) : rgb(0x202038));
									else
										paint.tint(x, y, rgb(0x181830), 120);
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
									const int style = (map.mWalls.mCount == 0) ? 0 : (getMapIndex() >= 4) ? (getMapIndex() - 4) % 3 : 0;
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
								{
									// It's the air that does it. A bit of light in it
									const Near near = findNearest(ride, placeX, placeY + (float)BODY, 0, 1);
									if (near.mDistance < 17.0f && near.mPart == 0 && placeY < (float)ride.mPath[0].mY)
										paint.tint(x, y, (getMapIndex() == 6) ? rgb(0x58c0ff) : rgb(0xd8f8ff), (near.mDistance > 14.0f) ? 40 : (getMapIndex() == 6) ? 130 : 60);
									break;
								}
							}
						}
					}
					paintBase(paint, ride, true);
					paintBase(paint, ride, false);
				}
			}

			uint32 getColor(RideKind kind)
			{
				static const uint32 COLORS[(int)RideKind::_NUM] = { 0x50e0ff, 0xd0d0e8, 0xff7050, 0xffa0e0, 0xf0e060, 0xa0ffd0 };
				return COLORS[(int)kind % (int)RideKind::_NUM];
			}

			std::string getHint(const Ride& ride, bool back)
			{
				const Point to = ride.getEnd(back);
				const bool isUp = (to.mY <= ride.getEnd(!back).mY);
				const std::string place = getRoomName(to.mY / H * getMap().mPerDeck + to.mX / W);
				static const char* const NAMES[(int)RideKind::_NUM] = { "Tube", "Lift", "Cannon", "Zip line", "Slide", "Updraft" };
				return std::string(isUp ? "Up" : "Down") + ":  " + ((ride.mKind == RideKind::DRAFT && getMapIndex() == 6) ? "Geyser" : NAMES[(int)ride.mKind]) + " to the " + place;
			}

			void drawAir(const Ride& ride, int left, int top, float clock, float alpha)
			{
				if (ride.mKind != RideKind::DRAFT)
					return;
				const int x = ride.mPath[0].mX - left;
				if (x < -20 || x > 420)
					return;
				const int bottom = ride.mPath[0].mY;
				const int height = bottom - ride.mPath[1].mY + 16;
				const bool isWater = (getMapIndex() == 6);
				Drawer& drawer = EngineMain::instance().getDrawer();
				for (int k = 0; k < height / 14; ++k)
				{
					const float way = std::fmod((float)(k * 53 % 97) / 97.0f + clock * (isWater ? 0.9f : 0.6f), 1.0f);
					const int y = bottom - 6 - roundToInt(way * (float)height) - top;
					if (y < -12 || y > 240)
						continue;
					const int offset = (k * 29) % 27 - 13;
					drawer.drawRect(Recti(x + offset, y, isWater ? 3 : 2, isWater ? 8 : 12), toColor(isWater ? ((k & 1) ? 0xffffff : 0x90e0ff) : 0xf0ffff, alpha * (isWater ? 0.75f : 0.45f) * (1.0f - way * 0.6f)));
				}
				if (isWater)
				{
					// Foam at the top
					for (int k = 0; k < 6; ++k)
						drawer.drawRect(Recti(x - 20 + k * 7, bottom - height - top + roundToInt(std::sin(clock * 9.0f + (float)k * 1.7f) * 3.0f), 6, 5), toColor((k & 1) ? 0xffffff : 0xb0ecff, alpha * 0.9f));
				}
			}

			void drawLift(int x, int floor, float alpha)
			{
				Drawer& drawer = EngineMain::instance().getDrawer();
				drawer.drawRect(Recti(x - 19, floor, 38, 7), toColor(0x100818, alpha));
				drawer.drawRect(Recti(x - 18, floor + 1, 36, 5), toColor(0xfcb424, alpha));
				drawer.drawRect(Recti(x - 18, floor + 1, 36, 1), toColor(0xfff0b0, alpha));
			}

			void drawHandle(int x, int floor, float alpha)
			{
				Drawer& drawer = EngineMain::instance().getDrawer();
				drawer.drawRect(Recti(x - 5, floor - ROPE - 3, 10, 6), toColor(0x100818, alpha));
				drawer.drawRect(Recti(x - 4, floor - ROPE - 2, 8, 4), toColor(0xd0d0e8, alpha));
				drawer.drawRect(Recti(x - 1, floor - ROPE + 3, 2, 8), toColor(0x100818, alpha));
				drawer.drawRect(Recti(x - 7, floor - ROPE + 10, 14, 3), toColor(0xe03028, alpha));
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
