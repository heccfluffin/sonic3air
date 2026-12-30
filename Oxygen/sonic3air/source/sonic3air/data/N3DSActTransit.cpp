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
#include "sonic3air/menu/N3DSRomSprites.h"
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

			enum Look : uint8 { RUNNING = 0x00, ROLLING = 0x02, STANDING = 0x05, WOBBLING = 0x06, LOOKING_UP = 0x07, CROUCHING = 0x08, TUMBLING = 0x0f, ARMS_UP = 0x10, FLAILING = 0x1b };		// Of the character
			enum Picture
			{
				HOLE = 0, TAXI_SIGN, PUFF,							// Drawn here
				EXPLOSION,											// And these are the game's own
				SMOKE = EXPLOSION + 6,
				FLAME = SMOKE + 2,
				THRUSTER,
				BOOSTER,
				CANNON = BOOSTER + 2,
				CANNON_FOOT = CANNON + 9,
				BALLOON,
				RING = BALLOON + 4,
				RING_FLASH = RING + 12,
				GEYSER = RING_FLASH + 4,
				DEBRIS,
				NUM_PICTURES = DEBRIS + 8
			};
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
			const uint8 SFX_LAUNCH = 0x81;
			const uint8 SFX_CRASH = 0x59;
			const uint8 SFX_RUMBLE = 0x95;
			const uint8 SFX_TURNS = 0xc7;
			const uint8 SFX_BREAKS = 0x57;
			const uint8 SFX_SPLASH = 0x39;
			const uint16 BEHIND = 0x9b18;			// The characters are over 0x9c00
			const uint16 IN_FRONT = 0x9e18;
			const Vec2f WING(30.0f, -42.0f);		// Where to stand on the Tornado; Tails' head is behind it

			const float SCREEN_Y = 96.0f;			// Where on the screen the game's camera has the character
			const float FASTEST_CAMERA = 14.0f;		// The game draws two rows of blocks each frame at most
			const float THRUSTER_HEIGHT = 64.0f;
			const float MUZZLE_ANGLE = 1.1781f;		// Of the cannon's sixth picture

			struct Puff
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
				int mLife = 34;
				float mSize = 1.0f;
				float mGravity = 0.0f;
				Picture mPicture = PUFF;			// EXPLOSION, SMOKE, PUFF or DEBRIS; for NUM_PICTURES, it's a drop of water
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
			float gCameraRest = 0.0f;			// Its place when the character stands
			float gCameraTop = 0.0f;			// The highest it goes
			int gShaking = 0;					// Frames left; it gets less towards the end
			bool gIsGone = false;
			int gStep = 0;						// For those that take as long as the way is
			int gStepFrame = 0;
			Vec2f gPosition;					// The character's right now
			Vec2f gFrom;						// Of a jump
			float gSize = 1.0f;
			Vec2f gThing;						// Whatever takes them along
			float gThingSpeed = 0.0f;
			float gThingAngle = 0.0f;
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

			// The ones that aren't in the game
			void paint(int picture, Bitmap& bitmap, Vec2i& origin)
			{
				switch (picture)
				{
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

			void setPicture(int picture, Bitmap& bitmap, const Vec2i& origin, bool isUpright = false)
			{
				gKeys[picture] = rmx::getMurmur2_64(String(0, "n3ds_transit_%d", picture));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[picture]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				if (isUpright)
				{
					// Looks to the right in the game; here, that's up. It stands on its origin
					Bitmap& target = sprite.accessBitmap();
					target.create(bitmap.getHeight(), bitmap.getWidth(), 0);
					for (int y = 0; y < bitmap.getHeight(); ++y)
					{
						for (int x = 0; x < bitmap.getWidth(); ++x)
							target.setPixel(y, bitmap.getWidth() - 1 - x, bitmap.getPixel(x, y));
					}
					sprite.mOffset = Vec2i(-bitmap.getHeight() / 2, -bitmap.getWidth());
				}
				else
				{
					sprite.accessBitmap().swap(bitmap);
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
				}
				++item.mChangeCounter;
			}

			bool hasPicture(int picture)  { return gKeys[picture] != 0 && SpriteCollection::instance().hasSprite(gKeys[picture]); }

			void loadFrames(const romsprites::RomSprite& sprite, int picture, const uint8* frames, int count, bool isUpright = false)
			{
				if (!hasPicture(picture))
					romsprites::drawFrames(sprite, frames, count, [&](int k, Bitmap& bitmap, const Vec2i& origin) { setPicture(picture + k, bitmap, origin, isUpright); });
			}

			void preparePictures(Kind kind)
			{
				using namespace romsprites;
				static const uint8 COUNTING[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
				for (int k = HOLE; k <= PUFF; ++k)
				{
					if (hasPicture(k))
						continue;
					Bitmap bitmap;
					Vec2i origin;
					paint(k, bitmap, origin);
					setPicture(k, bitmap, origin);
				}
				loadFrames(RomSprite { { { ArtLoad::Type::NEMESIS, 0x0d73ce, 0xa000 } }, 0x0a8a3c, { { 0x083ffc, 0x8500, 0, 0, 0, 0x100 } } }, EXPLOSION, COUNTING, 6);

				switch (kind)
				{
					case Kind::ROCKET:
					{
						// One of the big thrusters of the Doomsday Zone's Death Ball... and two of the fat rockets that come out of it
						static const uint8 FRAMES_SMOKE[3] = { 0x18, 0x19, 0x14 };
						static const uint8 FRAMES_THRUSTER[3] = { 0x02, 0x31, 0x32 };
						const RomSprite sprite { { { ArtLoad::Type::KOSINSKI_MODULED, 0x18322a, 0x5b60 } }, 0x0a997c, { { 0x0832e2, 0x42db, 0, 0, 0, 0x100 } }, 0, 0, 0x0a999c };
						loadFrames(sprite, SMOKE, FRAMES_SMOKE, 3);
						loadFrames(sprite, THRUSTER, FRAMES_THRUSTER, 3, true);
						break;
					}

					case Kind::CANNON:
					{
						// Carnival Night's. The end of the barrel has art of its own for each direction
						static const uint8 FRAMES_FOOT[1] = { 9 };
						RomSprite sprite { { { ArtLoad::Type::NEMESIS, 0x394ab6, 0x6a20 } }, 0x0a8fbc, { { 0x230a32, 0x4374, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8fdc };
						loadFrames(sprite, CANNON_FOOT, FRAMES_FOOT, 1);
						sprite.mLoads[1] = sprite.mLoads[0];
						sprite.mLoads[0] = { ArtLoad::Type::CHARACTER_FRAME, 0x031b72, 0, 0x28ce74, 0x8900 };
						loadFrames(sprite, CANNON, COUNTING, 9);
						break;
					}

					case Kind::BALLOONS:
					{
						static const uint8 FRAMES_BALLOON[4] = { 0, 10, 5, 10 };
						loadFrames(RomSprite { { { ArtLoad::Type::NEMESIS, 0x394ab6, 0x6a20 } }, 0x0a8fbc, { { 0x230502, 0x0351, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8fdc }, BALLOON, FRAMES_BALLOON, 4);
						break;
					}

					case Kind::RING:
						loadFrames(RomSprite { { { ArtLoad::Type::OBJECT_FRAME, 0x061abe, 0, 0x0d8766 } }, 0x0a8b7c, { { 0x0619e0, 0x2000, 0, 0, 0, 0x100 } } }, RING, COUNTING, 12);
						loadFrames(RomSprite { { { ArtLoad::Type::OBJECT_FRAME, 0x061bfa, 0, 0x0dae66 } }, 0x0a8b7c, { { 0x061b28, 0x2000, 0, 0, 0, 0x100 } } }, RING_FLASH, COUNTING, 4);
						break;

					case Kind::GEYSER:
					{
						// Hydrocity's, on the way to Marble Garden
						static const uint8 FRAMES_GEYSER[1] = { 1 };
						const ArtLoad art = { ArtLoad::Type::KOSINSKI_MODULED, 0x391394, 0xa000 };
						loadFrames(RomSprite { { art }, 0x0a8d9c, { { 0x22ee10, 0x4500, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8dbc }, GEYSER, FRAMES_GEYSER, 1);
						loadFrames(RomSprite { { art }, 0x0a8d9c, { { 0x22ef0e, 0x4558, 0, 0, 0, 0x100 } }, 0, 0, 0x0a8dbc }, DEBRIS, COUNTING, 8);
						break;
					}

					default:
						break;
				}
			}

			Vec2i toScreen(const Vec2f& position)  { return Vec2i(roundToInt(position.x) - (int)emu().readMemory16(0xffffee80), roundToInt(position.y) - (int)(int16)emu().readMemory16(0xffffee84)); }

			void drawIt(int picture, const Vec2f& position, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				if (gKeys[picture] == 0)
					return;
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], toScreen(position), 0, 0x40, queue, color, angle, scale);
			}

			const size_t MOST_PUFFS = 70;

			void addPuffs(const Vec2f& position, int count, float force, const Color& color = Color::WHITE)
			{
				for (int k = 0; k < count && gPuffs.size() < MOST_PUFFS; ++k)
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

			// Something the game has, or drops of water
			void addEffect(Picture picture, const Vec2f& position, const Vec2f& speed, int life, float size = 1.0f, float gravity = 0.0f)
			{
				if (gPuffs.size() >= MOST_PUFFS)
					return;
				Puff puff;
				puff.mPicture = picture;
				puff.mPosition = position;
				puff.mSpeed = speed;
				puff.mLife = life;
				puff.mSize = size;
				puff.mGravity = gravity;
				gPuffs.push_back(puff);
			}

			void explode(const Vec2f& position, const Vec2f& speed = Vec2f(), float size = 1.0f)  { addEffect(EXPLOSION, position, speed, 30, size); }

			void shake(int frames)  { gShaking = std::max(gShaking, frames); }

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

			// Goes along, up to the top of the act and down to where the character will stand
			void follow(float y, float share = 0.25f)
			{
				const float target = clamp(y - SCREEN_Y, gCameraTop, gCameraRest);
				gCamera.y += clamp((target - gCamera.y) * share, -FASTEST_CAMERA, FASTEST_CAMERA);
			}

			void holdCamera()
			{
				EmulatorInterface& emulatorInterface = emu();
				const bool isFree = (gKind == Kind::RUN && gLeaving);
				if (gLeaving && !isFree)
				{
					// Whoever arrives in a hurry is far off the middle of the picture, and what's coming would be right at its edge
					const float off = gPlace.x + ((gKind == Kind::CANNON) ? 64.0f : 0.0f) - (float)VideoOut::instance().getScreenWidth() * 0.5f - gCamera.x;
					const float most = (gKind == Kind::CANNON) ? 0.0f : 48.0f;		// All others don't need it that exactly
					if (std::fabs(off) > most)
						gCamera.x = std::max(gCamera.x + clamp(((off > 0.0f) ? (off - most) : (off + most)) * 0.12f, -6.0f, 6.0f), 0.0f);
				}
				int shaking = 0;
				if (gShaking > 0)
				{
					shaking = std::min(gShaking / 8 + 1, 4) * ((gFrames & 1) ? 1 : -1);
					--gShaking;
				}
				const uint16 x = (uint16)roundToInt(gCamera.x), y = (uint16)std::max(roundToInt(gCamera.y) + shaking, 0);
				if (!isFree)
				{
					for (uint32 address : { 0xffffee0cu, 0xffffee0eu, 0xffffee14u, 0xffffee16u })		// move_area: left and right, target and current
						emulatorInterface.writeMemory16(address, x);
				}
				for (uint32 address : { 0xffffee10u, 0xffffee12u, 0xffffee18u, 0xffffee1au })			// top and bottom
					emulatorInterface.writeMemory16(address, y);
				if (!isFree)
				{
					emulatorInterface.writeMemory16(0xffffee7c, y);			// It only looks at the limits when the character makes it move
					if (gLeaving)
						emulatorInterface.writeMemory16(0xffffee78, x);
				}
			}

			// Off the screen, and not just for a moment
			bool isOutside(const Vec2f& position)
			{
				const Vec2i place = toScreen(position);
				return place.x > VideoOut::instance().getScreenWidth() + 40 || place.y < -40;
			}

			void next(int step)
			{
				gStep = step;
				gStepFrame = 0;
			}

			// Down to the ground, with the camera; gThing is the character's place. True when they're there
			bool fall(Look look, float fastest = 13.0f, float fromX = 0.0f)
			{
				if (gFrames == 1)
				{
					gThing = Vec2f(gPlace.x + fromX, gCamera.y - 24.0f);
					gFrom = gThing;
					gThingSpeed = 1.0f;
				}
				gThingSpeed = std::min(gThingSpeed + 0.16f, fastest);
				gThing.y = std::min(gThing.y + gThingSpeed, gPlace.y);
				gThing.x = gPlace.x + (gFrom.x - gPlace.x) * (gPlace.y - gThing.y) / std::max(gPlace.y - gFrom.y, 1.0f);
				place(gThing, look, 0xa00);
				follow(gThing.y);
				return gThing.y >= gPlace.y;
			}

			void letDebrisFly(const Vec2f& position, int count, float force)
			{
				for (int k = 0; k < count; ++k)
					addEffect(DEBRIS, position + Vec2f((roll() - 0.5f) * 40.0f, 0.0f), Vec2f((roll() - 0.5f) * force, -force * (0.5f + roll() * 0.6f)), 70, 1.0f, 0.22f);
			}

			void splash(const Vec2f& position, int count, float force)
			{
				for (int k = 0; k < count; ++k)
					addEffect(NUM_PICTURES, position + Vec2f((roll() - 0.5f) * 36.0f, 0.0f), Vec2f((roll() - 0.5f) * force, -force * (0.3f + roll() * 0.7f)), 46, 2.0f + roll() * 2.5f, 0.2f);
			}

			// ----- Away -----

			void finish()  { gIsGone = true; }

			void updateLeaving()
			{
				const int t = gFrames;
				gSize = 1.0f;
				switch (gKind)
				{
					case Kind::CANNON:
					{
						const Vec2f middle(gPlace.x + 64.0f, gGround - 24.0f);
						if (t == 1)
							playSound(SFX_RUMBLE);
						if (t < 30)
							shake(3);
						if (t == 34)
							playSound(SFX_JUMP);
						if (t < 34)
						{
							place(gPlace, STANDING, 0);
						}
						else if (t < 68)
						{
							place(getArc(gPlace, middle, getShare(34, 68), 74.0f), ROLLING);
						}
						else if (t < 146)
						{
							place(middle, ROLLING);
							gSize = 0.0f;
							if (t % 26 == 0)
								playSound(SFX_TURNS);
						}
						else
						{
							const Vec2f way(std::cos(MUZZLE_ANGLE), -std::sin(MUZZLE_ANGLE));
							if (t == 146)
							{
								playSound(SFX_LAUNCH);
								playSound(SFX_BOOM);
								shake(22);
							}
							if (t <= 158 && t % 4 == 2)
								explode(middle + way * 36.0f, way * 5.0f);
							const float time = (float)(t - 146);
							place(middle + way * (24.0f + time * 14.5f) + Vec2f(0.0f, time * time * 0.025f), ROLLING, 0xa00);
							follow(gPosition.y + 40.0f, 0.4f);
						}
						if (t > 170 && (isOutside(gPosition) || t > 230))
							finish();
						break;
					}

					case Kind::TORNADO:
					{
						const float share = smoothen(getShare(0, 76));
						if (t < 84)
							gThing = Vec2f(gPlace.x - 300.0f + 300.0f * share, gPlace.y - 26.0f + std::sin((float)t * 0.1f) * 3.0f);
						else		// It climbs, and only gets away after that
							gThing = gThing + Vec2f((t < 170) ? std::min((float)(t - 84) * 0.03f, 1.2f) : std::min(1.2f + (float)(t - 170) * 0.2f, 9.0f), -std::min((float)(t - 84) * 0.09f, 5.5f));
						const Vec2f seat = gThing + WING;
						if (t == 50)
							playSound(SFX_JUMP);
						if (t < 50)
							place(gPlace, STANDING, 0);
						else if (t < 82)
							place(getArc(gPlace, seat, getShare(50, 82), 46.0f), ROLLING);
						else
							place(seat, (t > 110) ? CROUCHING : STANDING, 0);
						if (t > 84)
							follow(seat.y - 10.0f, 0.2f);
						if (t % 40 == 1)
							playSound(0x4f);
						if (t > 170 && (isOutside(gThing + Vec2f(-20.0f, 0.0f)) || t > 260))
							finish();
						break;
					}

					case Kind::RING:
					{
						const Vec2f ring(gPlace.x + 74.0f, gGround - 52.0f);
						if (t == 88)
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
						if (t == 138)
							shake(16);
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
							gThing = gThing + Vec2f((t < 210) ? std::min((float)(t - 140) * 0.03f, 1.0f) : 6.0f, -std::min((float)(t - 140) * 0.08f, 5.0f));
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
						if (t > 140)
							follow(seat.y, 0.2f);
						if (t > 200 && (isOutside(gThing) || t > 290))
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
						follow(gPosition.y - 20.0f, 0.12f);
						if (t > 250)
							finish();
						break;
					}

					case Kind::WHIRLWIND:
					{
						const float time = (float)std::max(t - 34, 0);
						place(gPlace + Vec2f(std::sin(time * 0.24f) * std::min(time * 0.5f, 18.0f), -0.030f * time * time), (t < 34) ? STANDING : TUMBLING, 0x800);
						if (t % 24 == 1)
							playSound(SFX_WIND);
						if (t > 40)
							follow(gPosition.y + 20.0f, 0.2f);
						if (t > 110 && (isOutside(gPosition) || t > 230))
							finish();
						break;
					}

					case Kind::ROCKET:
					{
						const float x = gPlace.x + 56.0f;
						if (t == 1)
						{
							gThingSpeed = 0.0f;
							next(0);
						}
						if (t <= 30)
						{
							// It comes down from above, just as fast as something that heavy does
							gThing = Vec2f(x, gGround - 0.31f * (float)((30 - t) * (30 + t)));
							if (t == 30)
							{
								playSound(SFX_CRASH);
								shake(30);
								addPuffs(Vec2f(x, gGround - 4.0f), 12, 3.0f);
							}
						}
						const Vec2f seat = gThing + Vec2f(0.0f, -THRUSTER_HEIGHT - 19.0f);
						if (t == 58)
							playSound(SFX_JUMP);
						if (t < 58)
						{
							place(gPlace, (t < 30) ? LOOKING_UP : STANDING, 0);
							break;
						}
						if (t < 92)
						{
							place(getArc(gPlace, seat, getShare(58, 92), 40.0f), ROLLING);
							break;
						}
						const int IGNITION = 112, LIFTOFF = 172;
						if (t == IGNITION || t == IGNITION + 30)
							playSound(SFX_RUMBLE);
						if (t >= IGNITION && t < LIFTOFF)
						{
							// First it only makes a lot of fire along the ground
							shake(6 + (t - IGNITION) / 4);
							gThing.x = x + ((t & 2) ? 1.0f : 0.0f);
							if (t % 4 == 0)
							{
								const float side = (t & 4) ? 1.0f : -1.0f;
								explode(Vec2f(x + side * 8.0f, gGround - 8.0f), Vec2f(side * (2.0f + (float)(t - IGNITION) * 0.05f), -0.3f), 0.8f + (float)(t - IGNITION) * 0.008f);
								addEffect(SMOKE, Vec2f(x - side * 16.0f, gGround - 6.0f), Vec2f(-side * (2.5f + roll() * 2.0f), -0.6f - roll()), 44, 1.6f);
							}
							if (t % 12 == 0)
								playSound(SFX_EXPLOSION);
						}
						if (t == LIFTOFF)
						{
							playSound(SFX_LAUNCH);
							playSound(SFX_BOOM);
							for (int k = 0; k < 10; ++k)
								explode(Vec2f(x + (float)(k - 5) * 13.0f, gGround - 8.0f - (float)(k % 3) * 6.0f), Vec2f((float)(k - 5) * 0.8f, -0.4f), 1.2f);
							shake(40);
						}
						if (t >= LIFTOFF)
						{
							gThingSpeed = std::min(gThingSpeed + 0.055f + gThingSpeed * 0.02f, 13.5f);
							gThing.y -= gThingSpeed;
							gThing.x = x + ((gThingSpeed < 5.0f && (t & 2)) ? 1.0f : 0.0f);
							if (gThingSpeed < 8.0f)
								shake(4);
							if (t % 3 == 0)
								addEffect(SMOKE, gThing + Vec2f((roll() - 0.5f) * 12.0f, 18.0f), Vec2f((roll() - 0.5f) * 1.6f, 1.0f), 40, 1.5f);
							if (t % 5 == 0)
								explode(gThing + Vec2f((roll() - 0.5f) * 8.0f, 14.0f), Vec2f((roll() - 0.5f), 2.0f), 0.8f);
							if (t % 22 == 0)
								playSound(SFX_FLAME);
							++gStepFrame;
							if (gStep == 0 && gThingSpeed > 7.0f)
							{
								// The two at its sides have done their work
								next(1);
								playSound(SFX_EXPLOSION);
								explode(gThing + Vec2f(-22.0f, -26.0f), Vec2f(-1.0f, -gThingSpeed * 0.5f));
								explode(gThing + Vec2f(22.0f, -26.0f), Vec2f(1.0f, -gThingSpeed * 0.5f));
							}
						}
						const Vec2f now = gThing + Vec2f(0.0f, -THRUSTER_HEIGHT - 19.0f);
						place(now, (t < IGNITION) ? STANDING : (gThingSpeed > 4.5f) ? CROUCHING : WOBBLING, 0);
						if (t >= LIFTOFF)
							follow(now.y, 0.3f);
						if (t > LIFTOFF + 60 && (isOutside(gThing + Vec2f(0.0f, 10.0f)) || t > LIFTOFF + 210))
							finish();
						break;
					}

					case Kind::GEYSER:
					{
						const int BREAKS_OUT = 62;
						if (t == 1 || t == 32)
							playSound(SFX_RUMBLE);
						if (t < BREAKS_OUT)
						{
							// The ground doesn't look like it will hold
							shake(4 + t / 4);
							place(gPlace, (t < 24) ? STANDING : WOBBLING, 0);
							gThing = Vec2f(gPlace.x, gGround + 70.0f);
							gThingSpeed = 6.0f;
							if (t > 20 && t % 6 == 0)
								splash(Vec2f(gPlace.x + (roll() - 0.5f) * 40.0f, gGround - 2.0f), 2, 4.0f);
							if (t > 20 && t % 14 == 0)
								letDebrisFly(Vec2f(gPlace.x, gGround - 4.0f), 1, 4.0f);
							break;
						}
						if (t == BREAKS_OUT)
						{
							playSound(SFX_BREAKS);
							playSound(SFX_SPLASH);
							shake(40);
							letDebrisFly(Vec2f(gPlace.x, gGround - 6.0f), 9, 8.0f);
							splash(Vec2f(gPlace.x, gGround - 6.0f), 16, 7.0f);
						}
						gThingSpeed = std::min(gThingSpeed + 0.1f, 11.0f);
						gThing.y -= gThingSpeed;
						place(Vec2f(gPlace.x + std::sin((float)t * 0.2f) * 5.0f, std::min(gThing.y + 6.0f, gPlace.y)), FLAILING, 0);
						follow(gPosition.y + 10.0f, 0.3f);
						if (t % 3 == 0)
							splash(gThing + Vec2f(0.0f, 10.0f), 1, 5.0f);
						if (t % 40 == 0)
							playSound(SFX_SPLASH);
						if (t > BREAKS_OUT + 40 && (isOutside(gPosition) || t > BREAKS_OUT + 190))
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
				letGo(rolls ? 4.0f : 0.0f, rolls ? -3.5f : 0.0f, rolls);
				gThingSpeed = 0.0f;
				next(1);
			}

			void updateArriving()
			{
				const int t = gFrames;
				const float top = gCamera.y;
				gSize = 1.0f;
				const int LONG = 100000;			// Until a while after they're on the ground
				int length = 100;
				if (gStep == 1)
					++gStepFrame;
				switch (gKind)
				{
					case Kind::CANNON:
					{
						length = LONG;
						if (gHolds && fall(ROLLING, 13.0f, -150.0f))
						{
							shake(8);
							land(true);
						}
						break;
					}

					case Kind::GEYSER:			// Still wet
					{
						length = LONG;
						if (t == 1)
							playSound(SFX_SPLASH);
						if (gHolds && t % 4 == 0)
							splash(gPosition + Vec2f(0.0f, -10.0f), 1, 2.0f);
						if (gHolds && fall(FLAILING))
						{
							splash(Vec2f(gPlace.x, gGround - 4.0f), 14, 5.0f);
							playSound(SFX_SPLASH);
							shake(8);
							land();
						}
						break;
					}

					case Kind::TORNADO:
					{
						length = LONG;
						// Through the clouds, down to where somebody can jump off
						if (t == 1)
						{
							gThing = Vec2f(gPlace.x - 220.0f, gCamera.y + 90.0f);
							gThingSpeed = 0.0f;
							gFrom = Vec2f();
						}
						else if (gFrom.y == 0.0f)
						{
							const float left = gCameraRest + 96.0f - gThing.y;		// To the lowest it goes
							gThingSpeed = clamp(left * 0.05f, 0.0f, std::min((float)t * 0.12f, 7.0f));
							gThing.y += gThingSpeed;
							gThing.x = std::min(gThing.x + 2.4f, gPlace.x - 40.0f + std::sin((float)t * 0.05f) * 8.0f);
							place(gThing + WING, STANDING, 0);
							follow(gThing.y + WING.y + 30.0f, 0.2f);
							if (left < 12.0f && t > 60)
							{
								gFrom = gThing + WING;
								gStepFrame = 0;
								playSound(SFX_JUMP);
							}
						}
						else
						{
							gThing = gThing + Vec2f(std::min(2.0f + (float)gStepFrame * 0.1f, 8.0f), (gStepFrame > 20) ? -1.6f : 0.0f);
							if (gHolds)
							{
								++gStepFrame;
								place(getArc(gFrom, gPlace, saturate((float)gStepFrame / 36.0f), 34.0f), ROLLING);
								follow(gPosition.y, 0.2f);
								if (gStepFrame >= 36)
									land();
							}
						}
						if (t % 40 == 1 && gStep == 0)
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
						length = LONG;
						if (t == 1)
							playSound(0x4b);
						if (gHolds)
						{
							const bool isThere = fall(TUMBLING);
							gSize = saturate((float)t / 16.0f);
							if (isThere)
							{
								gSize = 1.0f;
								shake(8);
								land();
							}
						}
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
						if (t == 1)
							gFrom = Vec2f(0.0f, gPlace.y - top + 34.0f);
						const float share = getShare(0, 150);
						const float high = gFrom.y * (1.0f - share);
						if (t == 90 || t == 112 || t == 134 || t == 150)
						{
							--gBalloonsLeft;
							playSound(SFX_POP);
						}
						if (gHolds)
							place(Vec2f(gPlace.x + std::sin((1.0f - share) * 7.0f) * 24.0f * (1.0f - share), gPlace.y - high), ARMS_UP, 0);
						follow(gPlace.y - high - 20.0f, 0.2f);
						if (t == 150)
							land();
						break;
					}

					case Kind::WHIRLWIND:
					{
						length = 140;
						if (t == 1)
							gFrom = Vec2f(0.0f, gPlace.y - top + 40.0f);
						const float share = smoothen(getShare(0, 100));
						if (gHolds)
							place(Vec2f(gPlace.x + std::sin((float)t * 0.24f) * 18.0f * (1.0f - share), gPlace.y - gFrom.y * (1.0f - share)), TUMBLING, 0x800);
						follow(gPosition.y, 0.3f);
						if (t % 24 == 1 && t < 96)
							playSound(SFX_WIND);
						if (t == 100)
							land();
						break;
					}

					case Kind::ROCKET:
					{
						// Out of fuel, somewhere up there
						length = LONG;
						if (t == 1)
						{
							gThing = Vec2f(gPlace.x, gCamera.y + SCREEN_Y + THRUSTER_HEIGHT - 60.0f);
							gThingSpeed = 1.0f;
							gThingAngle = 0.0f;
							playSound(SFX_FLAME);
						}
						if (gStep < 3)		// It hasn't crashed yet; in step 0 the character is on it, in 2 and 1 in the air and on the ground
						{
							gThingSpeed = std::min(gThingSpeed + 0.12f, 12.5f);
							gThing.y += gThingSpeed;
							if (t % 3 == 0)
								addEffect(SMOKE, gThing + Vec2f((roll() - 0.5f) * 16.0f, -6.0f), Vec2f((roll() - 0.5f) * 1.6f, gThingSpeed * 0.3f), 40, 1.6f);
							if (t % 14 == 0)
							{
								explode(gThing + Vec2f((roll() - 0.5f) * 28.0f, -THRUSTER_HEIGHT * roll()), Vec2f(0.0f, gThingSpeed * 0.6f), 0.7f);
								playSound(SFX_EXPLOSION);
							}
						}
						if (gStep == 0 && gHolds)
						{
							const Vec2f seat = gThing + Vec2f(0.0f, -THRUSTER_HEIGHT - 19.0f);
							place(seat, (t < 30) ? CROUCHING : WOBBLING, 0);
							follow(seat.y + 30.0f, 0.3f);
							if (gGround - gThing.y < 170.0f)
							{
								gFrom = seat;
								next(2);
								playSound(SFX_JUMP);
							}
						}
						else if (gHolds)
						{
							++gStepFrame;
							place(getArc(gFrom, gPlace, saturate((float)gStepFrame / 44.0f), 56.0f), ROLLING, 0xa00);
							follow(gPosition.y, 0.2f);
						}
						if (gStep == 2)
						{
							gThing.x += 4.0f;
							gThingAngle = std::min(gThingAngle + 0.035f, 1.2f);
							if (gThing.y >= gGround)
							{
								gThing.y = gGround;
								playSound(SFX_CRASH);
								playSound(SFX_BOOM);
								shake(44);
								for (int k = 0; k < 14; ++k)
									explode(gThing + Vec2f((float)(k % 7 - 3) * 15.0f, -6.0f - (float)(k / 7) * 26.0f - roll() * 20.0f), Vec2f((float)(k % 7 - 3) * 0.7f, -0.8f - roll() * 1.5f), 1.0f + roll() * 0.4f);
								for (int k = 0; k < 8; ++k)
									addEffect(SMOKE, gThing + Vec2f((roll() - 0.5f) * 60.0f, -10.0f), Vec2f((roll() - 0.5f) * 3.0f, -1.0f - roll() * 2.0f), 56, 2.0f);
								gStep = 3;			// The character is still in the air
							}
						}
						if (gStep == 3 && gHolds && gStepFrame >= 44)
							land(true);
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
				if (t >= length || (length == LONG && gStep == 1 && !gHolds && gStepFrame > 70))
				{
					letGo(0.0f, 0.0f, false);
					gActive = false;
					gPuffs.clear();
				}
			}

			void drawBalloons()
			{
				const Vec2f hand = gPosition + Vec2f(0.0f, -14.0f);
				for (int k = 0; k < gBalloonsLeft; ++k)
				{
					const float sway = std::sin((float)gFrames * 0.06f + (float)k * 1.7f);
					const Vec2f knot = gPosition + (gLeaving ? gThing : Vec2f()) + Vec2f(((float)k - 1.5f) * 16.0f + sway * 4.0f, -58.0f - (float)((k * 7) % 4) * 6.0f);
					const Vec2f way = hand - knot;
					const int steps = 14;
					for (int i = 0; i < steps && (!gLeaving || gFrames > 40); ++i)
						drawBar(knot.x + way.x * (float)i / (float)steps, knot.y + way.y * (float)i / (float)steps, 1.0f, std::fabs(way.y) / (float)steps + 1.0f, Color(0.95f, 0.95f, 0.95f, 0.8f), 0x9b20);
					drawIt(BALLOON + k, knot, 0x9e13, Color::WHITE, sway * 0.12f);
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

			// As in the game: it comes out of a spark, and then it turns
			void drawBigRing(const Vec2f& position, int age, int flash)
			{
				if (age >= 0 && flash < 8)
					drawIt((age < 40) ? (RING + age / 5) : (RING + 8 + (age / 5) % 4), position, BEHIND);
				if (flash >= 0 && flash < 16)
					drawIt(RING_FLASH + flash / 4, position, IN_FRONT);
			}

			// The air rushes by
			void drawSpeed(float speed)
			{
				if (std::fabs(speed) < 5.0f)
					return;
				const int width = VideoOut::instance().getScreenWidth();
				const float left = (float)emu().readMemory16(0xffffee80), top = (float)(int16)emu().readMemory16(0xffffee84);
				const float alpha = saturate((std::fabs(speed) - 5.0f) / 8.0f) * 0.5f;
				for (int k = 0; k < 12; ++k)
				{
					const float y = (float)(((int)((float)gFrames * speed * (1.2f + (float)(k % 3) * 0.3f)) + k * 97) % 300);
					drawBar(left + (float)((k * 149 + 30) % width), top + ((y < 0.0f) ? (y + 300.0f) : y) - 40.0f, 1.0f, 18.0f + std::fabs(speed) * 2.0f, Color(1.0f, 1.0f, 1.0f, alpha), 0x9b10);
				}
			}

			void drawThruster(const Vec2f& position, float angle, float fire, bool hasBoosters)
			{
				const int t = gFrames;
				if (fire > 0.0f)
				{
					for (int k = 3; k >= 0; --k)
					{
						const float size = (2.0f - (float)k * 0.34f) * fire * (((t + k) & 2) ? 1.0f : 0.8f);
						drawIt(FLAME, position + Vec2f(0.0f, 4.0f + (float)k * 11.0f * fire), BEHIND, Color::WHITE, 0.0f, Vec2f(size, size * 1.2f));
					}
				}
				if (hasBoosters)
				{
					for (int side = -1; side <= 1; side += 2)
					{
						const Vec2f place = position + Vec2f((float)side * 22.0f, -6.0f);
						if (fire > 0.0f)
							drawIt(FLAME, place + Vec2f(0.0f, 5.0f), BEHIND, Color::WHITE, 0.0f, Vec2f(1.2f, 1.5f) * (fire * (((t + side) & 2) ? 1.0f : 0.75f)));
						drawIt(BOOSTER + ((t / 2) & 1), place, BEHIND + 1);
					}
				}
				drawIt(THRUSTER, position, BEHIND + 2, Color::WHITE, angle);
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
			preparePictures(kind);
			if (kind == Kind::TORNADO)
				giftdrop::preparePlane();
			if (kind == Kind::HOLE || kind == Kind::TAXI)
				robotnikraid::prepareRobotnik();
		}

		int getStartHeight(Kind kind)
		{
			switch (kind)
			{
				case Kind::ROCKET:		return 1000;
				case Kind::GEYSER:		return 800;
				case Kind::CANNON:		return 640;
				case Kind::HOLE:		return 640;
				case Kind::TORNADO:		return 440;
				case Kind::BALLOONS:	return 420;
				case Kind::WHIRLWIND:	return 420;
				default:				return 0;
			}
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
			gCameraRest = gCamera.y;
			gCameraTop = std::min(gCamera.y, 8.0f);
			gShaking = 0;
			gIsGone = false;
			next(0);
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
			gCameraTop = gCamera.y;
			gCameraRest = std::max(gCamera.y, gPlace.y - SCREEN_Y);			// It may still be high above that (see "getStartHeight")
			gShaking = 0;
			gIsGone = false;
			next(0);
			madezone::endArrivalHeight();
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
		bool isGone()     { return gActive && gLeaving && gIsGone; }

		void update()
		{
			if (!gActive)
				return;
			for (Puff& puff : gPuffs)
			{
				++puff.mAge;
				puff.mPosition += puff.mSpeed;
				if (puff.mGravity != 0.0f)
					puff.mSpeed.y += puff.mGravity;
				else
					puff.mSpeed = puff.mSpeed * 0.93f;
			}
			gPuffs.erase(std::remove_if(gPuffs.begin(), gPuffs.end(), [](const Puff& puff) { return puff.mAge >= puff.mLife; }), gPuffs.end());
			if (gTextFrames > 0)
			{
				--gTextFrames;
				++gTextAge;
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
				const float alpha = saturate((float)(puff.mLife - puff.mAge) / 18.0f);
				if (puff.mPicture == EXPLOSION)
					drawIt(EXPLOSION + std::min(puff.mAge / 5, 5), puff.mPosition, IN_FRONT, Color::WHITE, 0.0f, Vec2f(puff.mSize, puff.mSize));
				else if (puff.mPicture == SMOKE)
					drawIt(SMOKE + ((puff.mAge > puff.mLife / 2) ? 1 : 0), puff.mPosition, (gKind == Kind::ROCKET && gStep < 3) ? BEHIND : IN_FRONT, Color(1.0f, 1.0f, 1.0f, alpha), 0.0f, Vec2f(1.0f, 1.0f) * (puff.mSize * (1.0f + (float)puff.mAge * 0.02f)));
				else if (puff.mPicture == DEBRIS)
					drawIt(DEBRIS + (puff.mAge / 4) % 8, puff.mPosition, IN_FRONT, Color(1.0f, 1.0f, 1.0f, alpha));
				else if (puff.mPicture == NUM_PICTURES)
					drawBar(puff.mPosition.x, puff.mPosition.y, puff.mSize, puff.mSize * 1.4f, Color(0.45f, 0.85f, 1.0f, alpha), IN_FRONT);
				else
				{
					const float size = puff.mSize * (0.6f + (float)puff.mAge * 0.03f);
					drawIt(PUFF, puff.mPosition, IN_FRONT, Color(puff.mColor.r, puff.mColor.g, puff.mColor.b, alpha), 0.0f, Vec2f(size, size));
				}
			}
			const int t = gFrames;
			switch (gKind)
			{
				case Kind::CANNON:
					if (gLeaving)
					{
						static const uint8 TURNS[20] = { 4, 4, 3, 3, 2, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6, 6, 5, 5, 5 };		// Left, right, and back a bit
						const float sinks = 70.0f * (1.0f - getShare(0, 28));
						const Vec2f middle(gPlace.x + 64.0f, gGround - 24.0f + sinks);
						const int turn = (t < 68) ? 4 : TURNS[std::min((t - 68) / 4, 19)];
						drawIt(CANNON + turn, middle, IN_FRONT + 1);
						drawIt(CANNON_FOOT, middle, IN_FRONT + 2);		// The ball swings around the lamp on top of it, behind it
					}
					break;

				case Kind::GEYSER:
					if (gLeaving && t >= 62)
					{
						const float bottom = std::min(gGround, gCamera.y + 260.0f);
						const Vec2f top(gPlace.x, gThing.y + 96.0f);
						for (float y = top.y; y - 128.0f < bottom; y += 128.0f)
							drawIt(GEYSER, Vec2f(top.x, y + (float)((t / 3) & 1) * 2.0f), (y == top.y) ? IN_FRONT : (IN_FRONT - 1), Color(1.0f, 1.0f, 1.0f, 0.85f));
						drawSpeed(gThingSpeed);
					}
					else if (!gLeaving && gHolds)
					{
						drawSpeed(-gThingSpeed);
					}
					break;

				case Kind::TORNADO:
					giftdrop::drawPlane(toScreen(gThing), gFrames);
					if (gHolds && gStep == 0 && (gLeaving ? (t > 110) : (gFrom.y == 0.0f)))
						drawSpeed(gLeaving ? 7.0f : -gThingSpeed - 2.0f);
					break;

				case Kind::RING:
				{
					if (gLeaving)
						drawBigRing(Vec2f(gPlace.x + 74.0f, gGround - 52.0f), t, t - 88);
					else
						drawBigRing(Vec2f(gPlace.x, gGround - 66.0f), t, t - 78);
					break;
				}

				case Kind::HOLE:
				{
					const float size = gLeaving ? (smoothen(getShare(124, 140)) * (1.0f - smoothen(getShare(210, 226)))) : (smoothen(getShare(0, 14)) * (1.0f - smoothen(getShare(24, 44))));
					if (size > 0.0f)
						drawIt(HOLE, gLeaving ? Vec2f(gPlace.x, gGround + 4.0f) : Vec2f(gPlace.x, gCameraTop + 14.0f), BEHIND, Color::WHITE, 0.0f, Vec2f(size, size));
					if (!gLeaving && gHolds)
						drawSpeed(-gThingSpeed);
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
					madezone::drawWhirlwind(roundToInt(gPlace.x), roundToInt(gCameraTop) - 40, roundToInt(gGround), alpha);
					break;
				}

				case Kind::ROCKET:
					if (gLeaving)
					{
						const int IGNITION = 112, LIFTOFF = 172;
						const float fire = (t < IGNITION) ? 0.0f : (t < LIFTOFF) ? (0.3f + 0.4f * getShare(IGNITION, LIFTOFF)) : (0.8f + saturate(gThingSpeed / 10.0f) * 0.6f);
						drawThruster(gThing, 0.0f, fire, gStep == 0);
						if (gStep == 1)
						{
							for (int side = -1; side <= 1; side += 2)
								drawIt(BOOSTER, gThing + Vec2f((float)side * (22.0f + (float)gStepFrame * 1.6f), -6.0f + (float)gStepFrame * 4.0f), BEHIND + 1, Color::WHITE, (float)side * (float)gStepFrame * 0.09f);
						}
						drawSpeed(gThingSpeed);
					}
					else if (gHolds && gStep != 3)
					{
						drawThruster(gThing, gThingAngle, (gStep == 0 && (t % 26) < 7) ? 0.6f : 0.0f, false);
						if (gStep == 0)
							drawSpeed(-gThingSpeed);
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
			if (gTextFrames > 0 && (gKind == Kind::HOLE || gKind == Kind::TAXI))
			{
				const Vec2i place = toScreen(gThing);
				drawSpeech(drawer, width, height, gText, gTextAge, gTextFrames, Vec2i(place.x, place.y + pictureTop - 40));
			}
		}
	}
}

#endif
