/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how to get from one of the Act Machine's acts to the next (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSActTransit.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace transit
	{
		namespace
		{
			using namespace pranktools;

			enum Look : uint8 { RUNNING = 0x00, ROLLING = 0x02, STANDING = 0x05, TUMBLING = 0x0f, ARMS_UP = 0x10, FLAILING = 0x1b };		// Of the character
			enum Picture { BARREL = 0, WHEEL, BIG_RING, HOLE, ROCKET, TAXI_SIGN, PUFF, NUM_PICTURES };
			const uint8 SFX_JUMP = 0x62;
			const uint8 SFX_BOOM = 0x4e;
			const uint8 SFX_EXPLOSION = 0xb4;
			const uint8 SFX_RING = 0xb3;
			const uint8 SFX_AWAY = 0xb6;
			const uint8 SFX_LAND = 0x5f;
			const uint8 SFX_POP = 0x6e;
			const uint8 SFX_BEEP = 0x5b;
			const uint8 SFX_WIND = 0x72;
			const uint8 SFX_FLAME = 0x43;
			const uint16 BEHIND = 0x9b18;			// The characters are over 0x9c00
			const uint16 IN_FRONT = 0x9e18;
			const Vec2f WING(30.0f, -42.0f);		// Where to stand on the Tornado; Tails' head is behind it

			struct Puff
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
				float mSize = 1.0f;
				Color mColor;
			};

			bool gActive = false;
			bool gLeaving = false;
			bool gHolds = false;
			Kind gKind = Kind::RUN;
			int gFrames = 0;
			Vec2f gPlace;						// The character's, standing
			float gGround = 0.0f;
			Vec2f gCamera;
			Vec2f gPosition;					// The character's right now
			Vec2f gFrom;						// Of a jump
			float gSize = 1.0f;
			Vec2f gThing;						// Whatever takes them along
			float gThingSpeed = 0.0f;
			int gBalloonsLeft = 0;
			bool gWithPartner = false;
			std::vector<Puff> gPuffs;
			std::string gText;
			int gTextFrames = 0;
			int gTextAge = 0;
			uint64 gKeys[NUM_PICTURES] = {};

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 toPixel(int red, int green, int blue)  { return 0xff000000 | ((uint32)clamp(blue, 0, 255) << 16) | ((uint32)clamp(green, 0, 255) << 8) | (uint32)clamp(red, 0, 255); }

			// ----- Pictures -----

			void paint(int picture, Bitmap& bitmap, Vec2i& origin)
			{
				switch (picture)
				{
					case BARREL:
						// Points to the right; it turns around the end with the bolt
						bitmap.create(50, 27, 0);
						for (int x = 0; x < 50; ++x)
						{
							const bool isRim = (x >= 43 || (x >= 14 && x < 18) || (x >= 30 && x < 33));
							const float half = (x < 9) ? std::sqrt(std::max(81.0f - (float)((9 - x) * (9 - x)), 0.0f)) * 1.2f : (isRim ? 13.0f : 10.5f);
							for (int y = 0; y < 27; ++y)
							{
								const float side = (float)y - 13.0f;
								if (std::fabs(side) > half)
									continue;
								const float light = (std::fabs(side) > half - 1.2f || x == 49) ? 0.15f : (side < -half * 0.55f) ? 0.85f : (side < -half * 0.2f) ? 1.35f : (side < half * 0.4f) ? 1.0f : 0.62f;
								const bool star = !isRim && x > 9;
								bitmap.setPixel(x, y, star ? toPixel((int)(200 * light), (int)(44 * light), (int)(60 * light)) : toPixel((int)(228 * light), (int)(180 * light), (int)(52 * light)));
							}
						}
						origin = Vec2i(10, 13);
						break;

					case WHEEL:
						bitmap.create(25, 25, 0);
						for (int y = 0; y < 25; ++y)
						{
							for (int x = 0; x < 25; ++x)
							{
								const float distance = std::sqrt((float)((x - 12) * (x - 12) + (y - 12) * (y - 12)));
								if (distance > 12.4f)
									continue;
								const bool isSpoke = (x == 12 || y == 12 || x == y || x + y == 24);
								bitmap.setPixel(x, y, (distance > 11.2f) ? toPixel(30, 20, 30) : (distance > 8.6f) ? toPixel(176, 112, 52) : (distance < 3.0f) ? toPixel(240, 200, 80) : isSpoke ? toPixel(140, 84, 40) : toPixel(56, 36, 40));
							}
						}
						origin = Vec2i(12, 12);
						break;

					case BIG_RING:
						bitmap.create(73, 73, 0);
						for (int y = 0; y < 73; ++y)
						{
							for (int x = 0; x < 73; ++x)
							{
								const float dx = (float)(x - 36), dy = (float)(y - 36);
								const float distance = std::sqrt(dx * dx + dy * dy);
								const float part = (distance - 25.0f) / 11.0f;		// From the inner edge to the outer one
								if (part < 0.0f || part > 1.0f)
									continue;
								const float light = (-dx - dy) / std::max(distance, 1.0f) * 0.5f + 0.35f + (0.5f - std::fabs(part - 0.42f)) * 0.9f;
								bitmap.setPixel(x, y, (part < 0.09f || part > 0.91f) ? toPixel(120, 60, 0) : (light > 0.95f) ? toPixel(255, 255, 220) : (light > 0.6f) ? toPixel(255, 224, 70) : (light > 0.2f) ? toPixel(240, 176, 24) : toPixel(188, 116, 8));
							}
						}
						origin = Vec2i(36, 36);
						break;

					case HOLE:
						bitmap.create(77, 21, 0);
						for (int y = 0; y < 21; ++y)
						{
							for (int x = 0; x < 77; ++x)
							{
								const float dx = (float)(x - 38) / 38.4f, dy = (float)(y - 10) / 10.4f;
								const float distance = std::sqrt(dx * dx + dy * dy);
								if (distance <= 1.0f)
									bitmap.setPixel(x, y, (distance > 0.92f) ? toPixel(70, 50, 110) : (dy < -0.35f) ? toPixel(6, 2, 14) : toPixel(20, 10, 36));
							}
						}
						origin = Vec2i(38, 10);
						break;

					case ROCKET:
						bitmap.create(35, 74, 0);
						for (int y = 0; y < 74; ++y)
						{
							const float half = (y < 22) ? 11.0f * std::sqrt((float)(y + 1) / 23.0f) : (y > 62) ? 8.5f : 11.0f;
							for (int x = 0; x < 35; ++x)
							{
								const float side = (float)(x - 17);
								const float fin = (y > 46) ? std::min((float)(y - 46) * 0.7f, 16.5f) : 0.0f;
								const bool inBody = std::fabs(side) <= half;
								if (!inBody && (std::fabs(side) > fin || y > 72))
									continue;
								const float light = (side < -half * 0.45f) ? 1.0f : (side < half * 0.35f) ? 1.18f : 0.68f;
								const float window = std::sqrt(side * side + (float)((y - 32) * (y - 32)));
								int red = 224, green = 226, blue = 240;
								if (!inBody || y < 20 || (y >= 48 && y < 52))
									red = 222, green = 52, blue = 48;
								else if (y > 62)
									red = 110, green = 108, blue = 130;
								if (window < 6.5f)
									red = (window > 4.6f) ? 230 : 96, green = (window > 4.6f) ? 180 : 180, blue = (window > 4.6f) ? 60 : 235;
								const bool isEdge = inBody ? (std::fabs(side) > half - 1.0f) : (std::fabs(side) > fin - 1.0f);
								bitmap.setPixel(x, y, isEdge ? toPixel(40, 24, 44) : toPixel((int)((float)red * light), (int)((float)green * light), (int)((float)blue * light)));
							}
						}
						origin = Vec2i(17, 73);
						break;

					case TAXI_SIGN:
					{
						bitmap.create(39, 19, 0);
						for (int y = 0; y < 14; ++y)
						{
							for (int x = 0; x < 39; ++x)
							{
								const bool isEdge = (x == 0 || y == 0 || x == 38 || y == 13);
								const bool isRow = (y == 1 || y == 2 || y == 11 || y == 12);
								bitmap.setPixel(x, y, isEdge ? toPixel(30, 24, 20) : isRow ? ((((x / 2) + y) & 1) ? toPixel(30, 24, 20) : toPixel(250, 250, 240)) : toPixel(255, 206, 40));
							}
						}
						for (int y = 14; y < 19; ++y)
							bitmap.setPixel(19, y, toPixel(90, 84, 90));
						for (int y = 0; y < 5; ++y)
						{
							// T, A, X and I; twice as wide as high would be too much for the sign
							static const char* const ROWS[5] = { "#####..###..#...#.###", "..#...#...#..#.#...#.", "..#...#####...#....#.", "..#...#...#..#.#...#.", "..#...#...#.#...#.###" };
							for (int x = 0; x < 21; ++x)
							{
								if (ROWS[y][x] == '#')
									bitmap.setPixel(9 + x, 4 + y + (y > 2 ? 1 : 0), toPixel(40, 24, 24));
								if (y == 2 && ROWS[y][x] == '#')
									bitmap.setPixel(9 + x, 7, toPixel(40, 24, 24));
							}
						}
						origin = Vec2i(19, 18);
						break;
					}

					default:		// PUFF
						bitmap.create(17, 17, 0);
						for (int y = 0; y < 17; ++y)
						{
							for (int x = 0; x < 17; ++x)
							{
								const float distance = std::sqrt((float)((x - 8) * (x - 8) + (y - 8) * (y - 8)));
								if (distance <= 8.2f)
									bitmap.setPixel(x, y, (distance > 6.8f && x + y > 14) ? toPixel(170, 170, 185) : (x + y < 14) ? toPixel(255, 255, 255) : toPixel(222, 222, 232));
							}
						}
						origin = Vec2i(8, 8);
						break;
				}
			}

			void preparePictures()
			{
				visitjobs::preparePictures();
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				for (int k = 0; k < NUM_PICTURES; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_transit_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Vec2i origin;
					paint(k, sprite.accessBitmap(), origin);
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				}
			}

			Vec2i toScreen(const Vec2f& position)  { return Vec2i(roundToInt(position.x) - (int)emu().readMemory16(0xffffee80), roundToInt(position.y) - (int)(int16)emu().readMemory16(0xffffee84)); }

			void drawIt(Picture picture, const Vec2f& position, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], toScreen(position), 0, 0x40, queue, color, angle, scale);
			}

			void addPuffs(const Vec2f& position, int count, float force, const Color& color = Color::WHITE)
			{
				for (int k = 0; k < count && gPuffs.size() < 60; ++k)
				{
					Puff puff;
					const float angle = roll() * 6.2832f;
					puff.mPosition = position + Vec2f((roll() - 0.5f) * 14.0f, (roll() - 0.5f) * 8.0f);
					puff.mSpeed = Vec2f(std::cos(angle), std::sin(angle) * 0.6f) * force * (0.4f + roll() * 0.6f);
					puff.mSize = 0.5f + roll() * 0.8f;
					puff.mColor = color;
					gPuffs.push_back(puff);
				}
			}

			void tell(const char* text, int frames)
			{
				gText = text;
				gTextFrames = frames;
				gTextAge = 0;
			}

			// ----- The character -----

			float smoothen(float share)
			{
				share = saturate(share);
				return share * share * (3.0f - 2.0f * share);
			}

			float getShare(int from, int to)  { return saturate((float)(gFrames - from) / (float)std::max(to - from, 1)); }

			Vec2f getArc(const Vec2f& from, const Vec2f& to, float share, float height)
			{
				return Vec2f(from.x + (to.x - from.x) * share, from.y + (to.y - from.y) * share - std::sin(share * 3.1416f) * height);
			}

			void place(const Vec2f& position, Look look, int speed = 0x600, bool facingLeft = false)
			{
				gPosition = position;
				EmulatorInterface& emulatorInterface = emu();
				for (int k = 0; k < (gWithPartner ? 2 : 1); ++k)
				{
					const uint32 address = 0xffffb000 + (uint32)k * 0x4a;
					const Vec2f at = position + ((k == 0) ? Vec2f() : Vec2f((look == RUNNING) ? -34.0f : -15.0f, 3.0f));
					emulatorInterface.writeMemory16(address + 0x10, (uint16)(int16)roundToInt(at.x));
					emulatorInterface.writeMemory16(address + 0x14, (uint16)(int16)roundToInt(at.y));
					emulatorInterface.writeMemory32(address + 0x18, 0);
					emulatorInterface.writeMemory16(address + 0x1c, (uint16)speed);
					emulatorInterface.writeMemory8(address + 0x20, (uint8)look);
					emulatorInterface.writeMemory8(address + 0x26, 0);
					emulatorInterface.writeMemory8(address + 0x27, 0);
					emulatorInterface.writeMemory8(address + 0x2a, (uint8)((emulatorInterface.readMemory8(address + 0x2a) & ~0x2f) | (facingLeft ? 0x01 : 0x00)));
					emulatorInterface.writeMemory8(address + 0x2e, 0x81);
					emulatorInterface.writeMemory8(address + 0x34, 0);
					emulatorInterface.writeMemory8(address + 0x3d, 0);
				}
			}

			void letGo(float speedX, float speedY, bool inBall)
			{
				if (!gHolds)
					return;
				gHolds = false;
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory8(0xfffff7ca, 0);			// player1.control_override
				for (int k = 0; k < (gWithPartner ? 2 : 1); ++k)
				{
					const uint32 address = 0xffffb000 + (uint32)k * 0x4a;
					emulatorInterface.writeMemory8(address + 0x2e, 0);
					emulatorInterface.writeMemory16(address + 0x18, (uint16)(int16)(speedX * 256.0f));
					emulatorInterface.writeMemory16(address + 0x1a, (uint16)(int16)(speedY * 256.0f));
					emulatorInterface.writeMemory16(address + 0x1c, (uint16)(int16)(speedX * 256.0f));
					if (speedY != 0.0f)
						emulatorInterface.writeMemory8(address + 0x2a, emulatorInterface.readMemory8(address + 0x2a) | 0x02);
					emulatorInterface.writeMemory8(address + 0x20, inBall ? ROLLING : RUNNING);
				}
			}

			void holdCamera()
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint16 x = (uint16)roundToInt(gCamera.x), y = (uint16)roundToInt(gCamera.y);
				if (gKind != Kind::RUN || !gLeaving)
				{
					for (uint32 address : { 0xffffee0cu, 0xffffee0eu, 0xffffee14u, 0xffffee16u })		// move_area: left and right, target and current
						emulatorInterface.writeMemory16(address, x);
				}
				for (uint32 address : { 0xffffee10u, 0xffffee12u, 0xffffee18u, 0xffffee1au })			// top and bottom
					emulatorInterface.writeMemory16(address, y);
			}

			Vec2f getMuzzle(float angle)  { return Vec2f(gPlace.x + 66.0f + std::cos(angle) * 30.0f, gGround - 20.0f - std::sin(angle) * 30.0f); }

			// ----- Away -----

			void finish()  { gFrames = std::max(gFrames, 10000); }

			void updateLeaving()
			{
				const int t = gFrames;
				gSize = 1.0f;
				switch (gKind)
				{
					case Kind::CANNON:
					{
						const float ANGLE = 0.95f;
						const Vec2f muzzle = getMuzzle(ANGLE);
						if (t < 34)
						{
							place(gPlace, STANDING, 0);
							if (t == 1)
								playSound(0x5a);
						}
						else if (t < 66)
						{
							if (t == 34)
								playSound(SFX_JUMP);
							place(getArc(gPlace, muzzle, getShare(34, 66), 58.0f), ROLLING);
						}
						else if (t < 128)
						{
							place(getMuzzle(ANGLE) - Vec2f(12.0f, -16.0f), ROLLING);
							gSize = 0.0f;
							if (t % 16 == 0)
								playSound(SFX_BEEP);
						}
						else
						{
							if (t == 128)
							{
								playSound(SFX_BOOM);
								playSound(SFX_EXPLOSION);
								addPuffs(muzzle, 14, 3.4f);
							}
							const float way = (float)(t - 128) * 13.0f;
							place(muzzle + Vec2f(std::cos(ANGLE) * way, -std::sin(ANGLE) * way + (float)((t - 128) * (t - 128)) * 0.05f), ROLLING, 0xa00);
						}
						if (t > 172)
							finish();
						break;
					}

					case Kind::TORNADO:
					{
						const float share = smoothen(getShare(0, 76));
						if (t < 84)
							gThing = Vec2f(gPlace.x - 300.0f + 300.0f * share, gPlace.y - 26.0f + std::sin((float)t * 0.1f) * 3.0f);
						else
							gThing = gThing + Vec2f(std::min((float)(t - 84) * 0.14f, 7.0f), -std::min((float)(t - 84) * 0.045f, 3.0f));
						const Vec2f seat = gThing + WING;
						if (t == 50)
							playSound(SFX_JUMP);
						if (t < 50)
							place(gPlace, STANDING, 0);
						else if (t < 82)
							place(getArc(gPlace, seat, getShare(50, 82), 46.0f), ROLLING);
						else
							place(seat, STANDING, 0);
						if (t % 40 == 1)
							playSound(0x4f);
						if (t > 176)
							finish();
						break;
					}

					case Kind::RING:
					{
						const Vec2f ring(gPlace.x + 74.0f, gGround - 52.0f);
						if (t == 1 || t == 88)
							playSound(SFX_RING);
						if (t == 50)
							playSound(SFX_JUMP);
						if (t < 50)
						{
							place(gPlace, STANDING, 0);
						}
						else
						{
							const float share = getShare(50, 88);
							place(getArc(gPlace, ring, share, 34.0f), ROLLING, 0x800);
							gSize = (share >= 1.0f) ? 0.0f : (1.0f - 0.55f * saturate((share - 0.6f) * 2.5f));
						}
						if (t > 124)
							finish();
						break;
					}

					case Kind::HOLE:
					{
						gThing = Vec2f(gPlace.x + 96.0f + 260.0f * (1.0f - smoothen(getShare(0, 64))), gPlace.y - 66.0f + std::sin((float)t * 0.06f) * 5.0f);
						if (t == 52)
							tell("The next act? It's right DOWN there!", 116);
						if (t == 138)
							playSound(0x5a);
						if (t == 172)
							playSound(0x4b);
						if (t < 140)
						{
							place(gPlace, STANDING, 0);
						}
						else if (t < 172)
						{
							place(gPlace + Vec2f(((t / 2) & 1) ? 1.0f : -1.0f, -3.0f), FLAILING, 0);		// There's always a moment
						}
						else
						{
							const float share = getShare(172, 206);
							place(gPlace + Vec2f(0.0f, 26.0f * share * share), TUMBLING);
							gSize = 1.0f - share;
						}
						if (t == 196)
							tell("HOHOHO! Works EVERY time!", 60);
						if (t > 238)
							finish();
						break;
					}

					case Kind::TAXI:
					{
						if (t < 140)
							gThing = Vec2f(gPlace.x + 62.0f - 330.0f * (1.0f - smoothen(getShare(0, 80))), gPlace.y - 12.0f + std::sin((float)t * 0.07f) * 3.0f);
						else
							gThing = gThing + Vec2f(std::min((float)(t - 140) * 0.10f, 5.0f), -std::min((float)(t - 140) * 0.08f, 4.0f));
						const Vec2f seat = gThing + Vec2f(-6.0f, -58.0f);
						if (t == 30)
							playSound(0x4f);
						if (t == 70)
							tell("TAXI! Next act? I know a SHORTCUT!", 120);
						if (t == 104)
							playSound(SFX_JUMP);
						if (t < 104)
							place(gPlace, STANDING, 0);
						else if (t < 136)
							place(getArc(gPlace, seat, getShare(104, 136), 40.0f), ROLLING);
						else
							place(seat, STANDING, 0);
						if (t > 222)
							finish();
						break;
					}

					case Kind::BALLOONS:
					{
						gBalloonsLeft = 4;
						const float up = (t < 60) ? 0.0f : std::min(0.012f * (float)((t - 60) * (t - 60)), 60.0f) + 1.9f * (float)std::max(t - 130, 0);
						place(gPlace + Vec2f(std::sin((float)std::max(t - 60, 0) * 0.05f) * 16.0f, -up), (t < 60) ? STANDING : ARMS_UP, 0);
						gThing = Vec2f(0.0f, -230.0f * (1.0f - smoothen(getShare(0, 54))));
						if (t == 60)
							playSound(SFX_JUMP);
						if (t > 236)
							finish();
						break;
					}

					case Kind::WHIRLWIND:
					{
						const float time = (float)std::max(t - 34, 0);
						place(gPlace + Vec2f(std::sin(time * 0.24f) * std::min(time * 0.5f, 18.0f), -0.030f * time * time), (t < 34) ? STANDING : TUMBLING, 0x800);
						if (t % 24 == 1)
							playSound(SFX_WIND);
						if (t > 136)
							finish();
						break;
					}

					case Kind::ROCKET:
					{
						const float time = (float)std::max(t - 146, 0);
						gThing = Vec2f(gPlace.x + 56.0f + ((t > 126 && t < 150) ? (((t / 2) & 1) ? 1.0f : -1.0f) : 0.0f), gGround + 84.0f * (1.0f - smoothen(getShare(0, 44))) - 0.075f * time * time);
						const Vec2f seat = gThing + Vec2f(0.0f, -90.0f);
						if (t == 1)
							playSound(0x5a);
						if (t == 46)
							playSound(SFX_JUMP);
						if (t < 46)
							place(gPlace, STANDING, 0);
						else if (t < 78)
							place(getArc(gPlace, seat, getShare(46, 78), 34.0f), ROLLING);
						else
							place(seat, STANDING, 0);
						if (t == 82 || t == 104 || t == 126)
							playSound(SFX_BEEP);
						if (t == 146)
						{
							playSound(SFX_BOOM);
							addPuffs(Vec2f(gThing.x, gGround - 6.0f), 16, 3.8f);
						}
						if (t > 126 && t % 3 == 0)
							addPuffs(gThing + Vec2f(0.0f, 8.0f), 1, 1.0f);
						if (t > 146 && t % 20 == 0)
							playSound(SFX_FLAME);
						if (t > 214)
							finish();
						break;
					}

					default:		// RUN
					{
						if (t == 1)
							gThingSpeed = 0.0f;
						if (t > 10)
							gThingSpeed = std::min(gThingSpeed + 0.12f, 11.0f);
						const Vec2f next(gPosition.x + gThingSpeed, gPlace.y + ((float)madezone::getGround(roundToInt(gPosition.x)) - gGround));
						place(next, RUNNING, std::max((int)(gThingSpeed * 256.0f), 0x100));
						if (gThingSpeed > 6.0f && t % 4 == 0)
							addPuffs(next + Vec2f(-10.0f, 16.0f), 1, 0.8f);
						if (t > 190 || toScreen(gPosition).x > VideoOut::instance().getScreenWidth() + 60)
							finish();
						break;
					}
				}
			}

			// ----- There -----

			void land(bool rolls = false)
			{
				addPuffs(Vec2f(gPlace.x, gGround - 3.0f), 7, 1.8f);
				playSound(SFX_LAND);
				letGo(rolls ? 2.5f : 0.0f, rolls ? -3.0f : 0.0f, rolls);
			}

			void updateArriving()
			{
				const int t = gFrames;
				const float top = gCamera.y;
				gSize = 1.0f;
				int length = 100;
				switch (gKind)
				{
					case Kind::CANNON:
					{
						const float share = getShare(24, 76);
						if (gHolds)
							place(Vec2f(gPlace.x - 190.0f * (1.0f - share), gPlace.y - (gPlace.y - top + 50.0f) * (1.0f - share * share)), ROLLING, 0xa00);
						if (t == 76)
							land(true);
						break;
					}

					case Kind::TORNADO:
					{
						length = 190;
						gThing = Vec2f(gPlace.x - 330.0f + (float)t * 3.6f, top + 74.0f + std::sin((float)t * 0.08f) * 4.0f);
						const Vec2f seat = gThing + WING;
						if (t == 78)
						{
							gFrom = seat;
							playSound(SFX_JUMP);
						}
						if (gHolds)
						{
							if (t < 78)
								place(seat, STANDING, 0);
							else
								place(getArc(gFrom, gPlace, getShare(78, 114), 26.0f), ROLLING);
						}
						if (t == 114)
							land();
						if (t % 40 == 1 && t < 130)
							playSound(0x4f);
						break;
					}

					case Kind::RING:
					{
						length = 116;
						const Vec2f ring(gPlace.x, gGround - 66.0f);
						if (t == 1)
							playSound(SFX_RING);
						if (t == 40)
							playSound(SFX_JUMP);
						const float share = getShare(40, 74);
						if (gHolds)
							place((t < 40) ? ring : getArc(ring, gPlace, share, 22.0f), ROLLING, 0x800);
						gSize = !gHolds ? 1.0f : (t < 40) ? 0.0f : (0.3f + 0.7f * saturate(share * 2.0f));
						if (t == 74)
							land();
						break;
					}

					case Kind::HOLE:
					{
						length = 110;
						const Vec2f hole(gPlace.x, top + 52.0f);
						const float share = getShare(34, 72);
						if (t == 34)
							playSound(0x4b);
						if (gHolds)
							place(Vec2f(gPlace.x, hole.y + (gPlace.y - hole.y) * share * share), TUMBLING);
						gSize = !gHolds ? 1.0f : (t < 34) ? 0.0f : saturate(0.2f + share * 1.6f);
						if (t == 72)
							land();
						break;
					}

					case Kind::TAXI:
					{
						length = 250;
						if (t < 170)
							gThing = Vec2f(gPlace.x - 300.0f * (1.0f - smoothen(getShare(0, 80))), top + 104.0f + std::sin((float)t * 0.07f) * 4.0f);
						else
							gThing = gThing + Vec2f(std::min((float)(t - 170) * 0.12f, 6.0f), -std::min((float)(t - 170) * 0.08f, 3.0f));
						const Vec2f seat = gThing + Vec2f(-6.0f, -58.0f);
						if (t == 70)
							tell("We're HERE! That's 500 rings!", 74);
						if (t == 118)
						{
							gFrom = seat;
							playSound(SFX_JUMP);
						}
						if (t == 160)
							tell("HEY! What about my TIP?!", 80);
						if (gHolds)
						{
							if (t < 118)
								place(seat, STANDING, 0);
							else
								place(getArc(gFrom, gPlace + Vec2f(30.0f, 0.0f), getShare(118, 152), 26.0f), ROLLING);
						}
						if (t == 152)
							land();
						break;
					}

					case Kind::BALLOONS:
					{
						length = 190;
						const float share = getShare(0, 150);
						const float high = (gPlace.y - top + 34.0f) * (1.0f - share);
						if (t == 90 || t == 112 || t == 134 || t == 150)
						{
							--gBalloonsLeft;
							playSound(SFX_POP);
						}
						if (gHolds)
							place(Vec2f(gPlace.x + std::sin((1.0f - share) * 7.0f) * 24.0f * (1.0f - share), gPlace.y - high), ARMS_UP, 0);
						if (t == 150)
							land();
						break;
					}

					case Kind::WHIRLWIND:
					{
						length = 130;
						const float share = smoothen(getShare(0, 92));
						if (gHolds)
							place(Vec2f(gPlace.x + std::sin((float)t * 0.24f) * 18.0f * (1.0f - share), gPlace.y - (gPlace.y - top + 40.0f) * (1.0f - share)), TUMBLING, 0x800);
						if (t % 24 == 1 && t < 90)
							playSound(SFX_WIND);
						if (t == 92)
							land();
						break;
					}

					case Kind::ROCKET:		// There's only a parachute left of it
					{
						length = 210;
						const float share = getShare(0, 146);
						if (gHolds)
							place(Vec2f(gPlace.x + std::sin((float)t * 0.05f) * 20.0f * (1.0f - share), gPlace.y - (gPlace.y - top + 60.0f) * (1.0f - share)), ARMS_UP, 0);
						if (t < 146)
							gThing = gPosition;
						else
							gThing = gThing + Vec2f(2.2f, -1.1f);
						if (t == 146)
							land();
						break;
					}

					default:		// RUN
					{
						if (gHolds)
							place(Vec2f(gPlace.x - 6.0f * (float)std::max(58 - t, 0), gPlace.y), RUNNING, 0x600);
						if (t == 58)
							letGo(6.0f, 0.0f, false);
						break;
					}
				}
				if (t >= length)
				{
					letGo(0.0f, 0.0f, false);
					gActive = false;
				}
			}

			void drawBalloons()
			{
				static const Color COLORS[4] = { Color(1.0f, 0.35f, 0.35f), Color(1.0f, 0.85f, 0.25f), Color(0.4f, 0.95f, 0.5f), Color(0.4f, 0.7f, 1.0f) };
				const Vec2f hand = gPosition + Vec2f(0.0f, -14.0f);
				for (int k = 0; k < gBalloonsLeft; ++k)
				{
					const float sway = std::sin((float)gFrames * 0.06f + (float)k * 1.7f);
					const Vec2f knot = gPosition + (gLeaving ? gThing : Vec2f()) + Vec2f(((float)k - 1.5f) * 16.0f + sway * 4.0f, -58.0f - (float)((k * 7) % 4) * 6.0f);
					const Vec2f way = hand - knot;
					const int steps = 14;
					for (int i = 0; i < steps && (!gLeaving || gFrames > 40); ++i)
						drawBar(knot.x + way.x * (float)i / (float)steps, knot.y + way.y * (float)i / (float)steps, 1.0f, std::fabs(way.y) / (float)steps + 1.0f, Color(0.95f, 0.95f, 0.95f, 0.8f), 0x9b20);
					visitjobs::drawPicture(visitjobs::BALLOON, knot.x, knot.y, 0x9e13, Color(COLORS[k].r * 1.3f, COLORS[k].g * 1.3f, COLORS[k].b * 1.3f), sway * 0.12f);
				}
			}

			void drawRobotnik(bool facingRight, bool hasSign)
			{
				const Vec2i place = toScreen(gThing);
				if (place.x < -80 || place.x > VideoOut::instance().getScreenWidth() + 80)
					return;
				robotnikraid::drawRobotnik((gTextFrames > 10) ? ((gFrames / 6) & 1) : ((gFrames / 20) & 1), place.x, place.y, facingRight);
				if (hasSign)
					drawIt(TAXI_SIGN, gThing + Vec2f(facingRight ? 24.0f : -24.0f, -4.0f), 0x9e13);
			}

			void drawBigRing(const Vec2f& position, float size)
			{
				if (size <= 0.0f)
					return;
				const float turn = std::cos((float)gFrames * 0.13f);
				const float width = std::max(std::fabs(turn), 0.16f);
				drawIt(BIG_RING, position, BEHIND, Color::WHITE, 0.0f, Vec2f(width * size, size));
				for (int k = 0; k < 6; ++k)
				{
					const float angle = (float)k * 1.047f + (float)gFrames * 0.09f;
					const float way = 40.0f * size + (float)((gFrames + k * 5) % 16);
					const float light = 1.0f - (float)((gFrames + k * 5) % 16) / 16.0f;
					drawBar(position.x + std::cos(angle) * way - 1.5f, position.y + std::sin(angle) * way - 1.5f, 3.0f, 3.0f, Color(1.0f, 1.0f, 0.7f, light), IN_FRONT);
				}
			}
		}


		Kind pick(uint32 random, int last)
		{
			const bool isTails = (emu().readMemory8(0xffffb038) == 1);
			Kind kind = Kind::RUN;
			for (int tries = 0; tries < 20; ++tries)
			{
				random = random * 1103515245 + 12345;
				kind = (Kind)((random >> 16) % (uint32)Kind::_NUM);
				if ((int)kind != last && !(kind == Kind::TORNADO && isTails))		// He can't be in the plane and on top of it
					break;
			}
			return kind;
		}

		void prepare(Kind kind)
		{
			preparePictures();
			if (kind == Kind::TORNADO)
				giftdrop::preparePlane();
			if (kind == Kind::HOLE || kind == Kind::TAXI)
				robotnikraid::prepareRobotnik();
		}

		void leave(Kind kind)
		{
			prepare(kind);
			gActive = gLeaving = gHolds = true;
			gKind = kind;
			gFrames = 0;
			gSize = 1.0f;
			gPuffs.clear();
			gTextFrames = 0;
			gPlace = gPosition = Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
			gGround = (float)madezone::getGround(roundToInt(gPlace.x));
			if (std::fabs(gGround - gPlace.y - 19.0f) > 12.0f)
				gGround = gPlace.y + 19.0f;
			gCamera = Vec2f((float)emu().readMemory16(0xffffee78), (float)emu().readMemory16(0xffffee7c));
			gThing = Vec2f(gPlace.x - 1000.0f, gPlace.y);
			const float partnerX = (float)emu().readMemory16(0xffffb05a);
			gWithPartner = (emu().readMemory32(0xffffb04a) != 0 && emu().readMemory8(0xffffb04f) == 0x02 && std::fabs(partnerX - gPlace.x) < 160.0f);
			RMX_LOG_INFO("Act Machine: away, number " << (int)kind);
		}

		void arrive(Kind kind, int x)
		{
			prepare(kind);
			gActive = gHolds = true;
			gLeaving = false;
			gKind = kind;
			gFrames = 0;
			gPuffs.clear();
			gTextFrames = 0;
			gBalloonsLeft = 4;
			gGround = (float)madezone::getGround(x);
			gPlace = Vec2f((float)x, gGround - 19.0f);
			if (emu().readMemory8(0xffffb038) == 1)
				gPlace.y += 4.0f;							// Tails is a bit smaller
			gCamera = Vec2f((float)emu().readMemory16(0xffffee78), (float)emu().readMemory16(0xffffee7c));
			gThing = gPosition = Vec2f(gPlace.x - 1000.0f, gPlace.y);
			gWithPartner = (emu().readMemory32(0xffffb04a) != 0);
			RMX_LOG_INFO("Act Machine: there, number " << (int)kind);
		}

		void clear()
		{
			gActive = gHolds = false;
			gPuffs.clear();
			gTextFrames = 0;
		}

		bool isRunning()  { return gActive && gHolds; }
		bool isGone()     { return gActive && gLeaving && gFrames >= 10000; }

		void update()
		{
			if (!gActive)
				return;
			for (Puff& puff : gPuffs)
			{
				++puff.mAge;
				puff.mPosition += puff.mSpeed;
				puff.mSpeed = puff.mSpeed * 0.93f;
			}
			gPuffs.erase(std::remove_if(gPuffs.begin(), gPuffs.end(), [](const Puff& puff) { return puff.mAge > 34; }), gPuffs.end());
			if (gTextFrames > 0)
			{
				--gTextFrames;
				++gTextAge;
			}
			if (isGone())
			{
				place(gPosition, ROLLING);
				holdCamera();
				return;
			}
			if (gHolds)
			{
				emu().writeMemory8(0xfffff7ca, 0xff);			// player1.control_override
				emu().writeMemory16(0xfffff602, 0);
				holdCamera();
			}
			++gFrames;
			if (gLeaving)
				updateLeaving();
			else
				updateArriving();
		}

		void draw()
		{
			if (!gActive)
				return;
			if (gHolds && gSize < 1.0f)
				changeCharacter(Vec2f(std::max(gSize, 0.001f), std::max(gSize, 0.001f)), nullptr);
			for (const Puff& puff : gPuffs)
			{
				const float size = puff.mSize * (0.6f + (float)puff.mAge * 0.03f);
				drawIt(PUFF, puff.mPosition, IN_FRONT, Color(puff.mColor.r, puff.mColor.g, puff.mColor.b, saturate((float)(34 - puff.mAge) / 18.0f)), 0.0f, Vec2f(size, size));
			}
			const int t = gFrames;
			switch (gKind)
			{
				case Kind::CANNON:
					if (gLeaving)
					{
						const float ANGLE = 0.95f;
						const float sinks = 64.0f * (1.0f - smoothen(getShare(0, 30)));
						const bool shakes = (t >= 66 && t < 128);
						const float back = (t >= 128 && t < 1000) ? std::max(9.0f - (float)(t - 128) * 0.6f, 0.0f) : 0.0f;
						const Vec2f bolt(gPlace.x + 66.0f - back + (shakes ? (((t / 2) & 1) ? 1.0f : -1.0f) : 0.0f), gGround - 20.0f + sinks);
						const float swell = shakes ? (1.0f + 0.06f * std::sin((float)t * 0.8f)) : 1.0f;
						drawIt(BARREL, bolt, IN_FRONT, Color::WHITE, -ANGLE, Vec2f(1.0f, swell));
						drawIt(WHEEL, Vec2f(bolt.x - 3.0f, gGround - 11.0f + sinks), IN_FRONT + 1);
						if (shakes)
						{
							const Vec2f fuse = bolt + Vec2f(-14.0f, 6.0f - (float)(t - 66) * 0.1f);
							for (int k = 0; k < 4; ++k)
								drawBar(fuse.x + std::cos((float)(t * 3 + k * 2)) * 6.0f, fuse.y + std::sin((float)(t * 5 + k * 3)) * 6.0f, 2.0f, 2.0f, (k & 1) ? Color(1.0f, 0.9f, 0.4f) : Color(1.0f, 0.5f, 0.2f), IN_FRONT + 2);
						}
					}
					break;

				case Kind::TORNADO:
					giftdrop::drawPlane(toScreen(gThing), gFrames);
					break;

				case Kind::RING:
				{
					const Vec2f position = gLeaving ? Vec2f(gPlace.x + 74.0f, gGround - 52.0f) : Vec2f(gPlace.x, gGround - 66.0f);
					const float size = gLeaving ? (smoothen(getShare(0, 30)) * (1.0f - smoothen(getShare(94, 116)))) : (smoothen(getShare(0, 26)) * (1.0f - smoothen(getShare(82, 108))));
					if (t < 1000)
						drawBigRing(position, size);
					break;
				}

				case Kind::HOLE:
				{
					const float size = gLeaving ? (smoothen(getShare(124, 140)) * (1.0f - smoothen(getShare(210, 226)))) : (smoothen(getShare(0, 22)) * (1.0f - smoothen(getShare(74, 96))));
					if (size > 0.0f && t < 1000)
						drawIt(HOLE, gLeaving ? Vec2f(gPlace.x, gGround + 4.0f) : Vec2f(gPlace.x, gCamera.y + 48.0f), BEHIND, Color::WHITE, 0.0f, Vec2f(size, size));
					if (gLeaving)
						drawRobotnik(false, false);
					break;
				}

				case Kind::TAXI:
					drawRobotnik(true, true);
					break;

				case Kind::BALLOONS:
					drawBalloons();
					break;

				case Kind::WHIRLWIND:
				{
					const float alpha = gLeaving ? saturate((float)t / 30.0f) : saturate((float)(126 - t) / 34.0f);
					madezone::drawWhirlwind(roundToInt(gPlace.x), roundToInt(gCamera.y) - 40, roundToInt(gGround), alpha);
					break;
				}

				case Kind::ROCKET:
					if (gLeaving)
					{
						drawIt(ROCKET, gThing, BEHIND);
						if (t > 126)
						{
							for (int k = 0; k < 3; ++k)
							{
								const float length = 10.0f + (float)((t * 7 + k * 5) % 9) + ((t > 146) ? 12.0f : 0.0f);
								const float half = 7.0f - (float)k * 2.0f;
								drawBar(gThing.x - half, gThing.y, half * 2.0f, length - (float)k * 4.0f, (k == 0) ? Color(1.0f, 0.4f, 0.1f, 0.9f) : (k == 1) ? Color(1.0f, 0.8f, 0.2f, 0.95f) : Color(1.0f, 1.0f, 0.85f), (uint16)(BEHIND + 1 + k));
							}
						}
					}
					else
					{
						visitjobs::drawPicture(visitjobs::PARACHUTE, gThing.x, gThing.y - 12.0f, BEHIND, Color::WHITE, 0.0f, Vec2f(1.7f, 1.7f));
					}
					break;

				default:
					break;
			}
		}

		void render(Drawer& drawer, int width, int height, int pictureTop)
		{
			if (!gActive)
				return;
			if (gKind == Kind::ROCKET && gLeaving && gFrames >= 82 && gFrames < 170)
			{
				const int part = (gFrames < 146) ? ((gFrames - 82) % 22) : (gFrames - 146);
				const char* text = (gFrames < 104) ? "3" : (gFrames < 126) ? "2" : (gFrames < 146) ? "1" : "LIFTOFF";
				drawer.printText(global::mSonicFontC, Recti(width / 2, pictureTop + 58 - std::max(8 - part, 0), 0, 18), text, 5, (gFrames < 146) ? Color(1.0f, 0.9f, 0.4f) : Color(1.0f, 0.5f, 0.3f));
			}
			if (gTextFrames > 0 && (gKind == Kind::HOLE || gKind == Kind::TAXI))
			{
				const Vec2i place = toScreen(gThing);
				drawSpeech(drawer, width, height, gText, gTextAge, gTextFrames, Vec2i(place.x, place.y + pictureTop - 40));
			}
		}
	}
}

#endif
