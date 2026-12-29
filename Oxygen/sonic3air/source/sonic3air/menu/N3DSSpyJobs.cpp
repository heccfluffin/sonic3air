/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: The work aboard Eggspionage's ship.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyJobs.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"

#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			using gear::rgb;
			using gear::mix;

			const float PI = 3.14159265f;

			// All from the game
			const uint8 SFX_MOVE = 0x5b;
			const uint8 SFX_WRONG = 0xb2;
			const uint8 SFX_PUMP = 0x3c;
			const uint8 SFX_STEP = 0x33;
			const uint8 SFX_SPLASH = 0x39;
			const uint8 SFX_SWITCH = 0x45;
			const uint8 SFX_RING = 0x4b;
			const uint8 SFX_NOTES[4] = { 0x33, 0x5b, 0x45, 0x4b };

			const uint32 BLACK = rgb(0x100818);
			const uint32 WHITE = rgb(0xffffff);
			const uint32 GOLD = rgb(0xffcc33);
			const uint32 GREEN = rgb(0x60ff78);
			const uint32 RED = rgb(0xff5548);
			const uint32 GRAY = rgb(0x707898);

			const int NUM_REELS = 3;
			const int NUM_SYMBOLS = 7;			// Those of the slot machine bonus stage
			const Vec2f BOLT_SPOTS[4] = { Vec2f(160, 74), Vec2f(236, 122), Vec2f(160, 170), Vec2f(84, 122) };

			const char* const CALLERS[] = { "\"Status report! NOW!\"", "\"Is my statue clean?\"", "\"One pizza, please!\"", "\"Wrong number!\"", "\"Who ate my eggs?\"", "\"...is this thing on?\"" };

			float wrap(float angle)
			{
				while (angle > PI)
					angle -= PI * 2.0f;
				while (angle < -PI)
					angle += PI * 2.0f;
				return angle;
			}

			// ----- Everything from the ROM that fits -----

			enum Picture
			{
				BALLOON = 0,						// Three of them, slightly different, and when it bursts
				FAN = BALLOON + 4,
				BUMPER = FAN + 3,
				MINE = BUMPER + 2,
				FLAME = MINE + 1,
				BOX = FLAME + 5,
				FLICKY = BOX + 1,					// Falling, and flying
				ROBOTNIK = FLICKY + 3,				// Silent, and talking
				GIANT_RING = ROBOTNIK + 2,
				SYMBOL = GIANT_RING + 6,			// Jackpot, Sonic, Tails, Knuckles, Robotnik, ring, bar
				PALM = SYMBOL + NUM_SYMBOLS,
				NUM_PICTURES
			};
			struct Sprite
			{
				bool mIsLoaded = false;
				Bitmap mBitmap;
				Vec2i mOrigin;
			};
			struct Pictures
			{
				Sprite mSprites[NUM_PICTURES];
				std::vector<uint32> mBackdrop;		// 160 x 88
			};
			std::unique_ptr<Pictures> gPictures;

			const Sprite& getPicture(int index)
			{
				using romsprites::ArtLoad;
				Sprite& sprite = gPictures->mSprites[index];
				if (sprite.mIsLoaded)
					return sprite;
				sprite.mIsLoaded = true;
				const auto load = [&](uint32 art, uint16 target, uint32 mapping, uint16 attributes, uint32 colors, uint8 frame)
				{
					const romsprites::RomSprite source = { { { ArtLoad::Type::NEMESIS, art, target } }, colors, { { mapping, attributes, frame } }, 0, 0, colors + 0x20 };
					romsprites::draw(source, false, sprite.mBitmap, &sprite.mOrigin);
				};
				const auto take = [&](const gear::SpriteFrame& frame)
				{
					sprite.mBitmap = frame.mBitmap;
					sprite.mOrigin = frame.mOrigin;
				};
				gear::SpriteFrame frame;
				if (index < FAN)
					load(0x394ab6, 0x6a20, 0x230502, 0x0351, 0x0a8fbc, (uint8)(5 + index - BALLOON));
				else if (index < BUMPER)
					load(0x38fd88, 0x7940, 0x22f620, 0x240b, 0x0a8d9c, (uint8)(index - FAN));
				else if (index < MINE)
					load(0x394ab6, 0x6a20, 0x2322ce, 0x4364, 0x0a8fbc, (uint8)(index - BUMPER));
				else if (index < FLAME)
					load(0x14c926, 0x6f20, 0x03ca06, 0x040a, 0x0a909c, 0);
				else if (index < BOX)
					load(0x14c926, 0x6f20, 0x03cfd0, 0x041d, 0x0a909c, (uint8)(4 + index - FLAME));
				else if (index < FLICKY)
					load(0x14dbc0, 0x5ca0, 0x03c78e, 0xa32b, 0x0a909c, 0);
				else if (index < ROBOTNIK)
				{
					if (gear::drawCritter(true, (uint8)((index - FLICKY + 2) % 3), frame))
						take(frame);
				}
				else if (index < GIANT_RING)
					robotnikraid::paintRobotnik(index - ROBOTNIK, false, sprite.mBitmap, sprite.mOrigin);
				else if (index == PALM)
				{
					// One of those at Angel Island's beach
					romsprites::LevelPiece piece;
					piece.mSourceX = 6400;
					piece.mSourceY = 896;
					piece.mTarget = Recti(0, 0, 128, 128);
					if (romsprites::drawLevelPieces(0, 0, &piece, 1, 128, 128, sprite.mBitmap, 0))
						sprite.mOrigin = Vec2i(53, 127);
				}
				else if (index >= SYMBOL)
				{
					// Sixteen tiles for each, from top to bottom
					const uint8* rom = EmulatorInterface::instance().getRom();
					const uint8* colors = rom + 0x0a9c7c;
					const uint8* art = rom + 0x158cae + (index - SYMBOL) * 0x200;
					sprite.mBitmap.create(32, 32, 0);
					sprite.mOrigin = Vec2i(16, 16);
					for (int k = 0; k < 1024; ++k)
					{
						const int value = (art[k / 2] >> ((k & 1) ? 0 : 4)) & 15;
						const int tile = k / 64;
						const int blue = (colors[value * 2] >> 1) & 7;
						const int green = (colors[value * 2 + 1] >> 5) & 7;
						const int red = (colors[value * 2 + 1] >> 1) & 7;
						sprite.mBitmap.setPixel(tile / 4 * 8 + k % 8, tile % 4 * 8 + (k / 8) % 8, 0xff000000 | (blue * 36 << 16) | (green * 36 << 8) | (red * 36));
					}
				}
				else
				{
					const uint8 number = (uint8)((index - GIANT_RING) * 2);
					const romsprites::RomSprite source = { { { ArtLoad::Type::OBJECT_FRAME, 0x061abe, number, 0x0d8766 } }, 0x0a8b7c, { { 0x0619e0, 0x2000, number, 0, 0, 0x100 } } };
					romsprites::draw(source, false, sprite.mBitmap, &sprite.mOrigin);
				}
				return sprite;
			}


			// Big pixels without any smoothing, in the colors a Mega Drive can show
			class Pixels
			{
			public:
				explicit Pixels(gear::Canvas& canvas) : mCanvas(canvas) {}

				static uint32 toConsole(uint32 color)
				{
					uint32 result = 0xff000000;
					for (int k = 0; k < 24; k += 8)
						result |= ((((color >> k) & 0xff) * 7 + 127) / 255 * 255 / 7) << k;
					return result;
				}

				void setClip(const Recti& rect)		{ mClip = rect;  mCanvas.setClip(rect); }

				void fill(const Recti& rect, uint32 color)
				{
					const int left = rect.x & ~1;
					const int top = rect.y & ~1;
					mCanvas.fill(Recti(left, top, std::max((rect.x + rect.width + 1 - left) & ~1, 2), std::max((rect.y + rect.height + 1 - top) & ~1, 2)), toConsole(color));
				}

				void fillExactly(const Recti& rect, uint32 color)	{ mCanvas.fill(rect, color); }

				void drawDisc(float x, float y, float radius, uint32 color, int strength = 255)
				{
					color = toConsole(color);
					const int bottom = (int)(y + radius);
					for (int row = (int)(y - radius) & ~1; row <= bottom; row += 2)
					{
						const float dy = (float)(row + 1) - y;
						const float square = radius * radius - dy * dy;
						if (square <= 0.0f)
							continue;
						const float half = std::sqrt(square);
						const int left = (int)std::floor((x - half) * 0.5f + 0.5f) * 2;
						const int right = (int)std::floor((x + half) * 0.5f + 0.5f) * 2;
						if (strength >= 200)
							mCanvas.fill(Recti(left, row, right - left, 2), color);
						else
						{
							// Every other pixel, that's how they did it
							for (int k = left + ((left + row) & 2); k < right; k += 4)
								mCanvas.fill(Recti(k, row, 2, 2), color);
						}
					}
				}

				void drawLine(const Vec2f& from, const Vec2f& to, float radius, uint32 color)
				{
					color = toConsole(color);
					radius = std::max(radius, 1.0f);
					const float dx = to.x - from.x;
					const float dy = to.y - from.y;
					const float length = std::max(dx * dx + dy * dy, 0.001f);
					const int left = std::max((int)std::floor(std::min(from.x, to.x) - radius) & ~1, mClip.x);
					const int right = std::min((int)(std::max(from.x, to.x) + radius), mClip.x + mClip.width - 1);
					const int top = std::max((int)std::floor(std::min(from.y, to.y) - radius) & ~1, mClip.y);
					const int bottom = std::min((int)(std::max(from.y, to.y) + radius), mClip.y + mClip.height - 1);
					for (int y = top; y <= bottom; y += 2)
					{
						int start = -1;
						for (int x = left; x <= right + 2; x += 2)
						{
							const float px = (float)(x + 1) - from.x;
							const float py = (float)(y + 1) - from.y;
							const float t = clamp((px * dx + py * dy) / length, 0.0f, 1.0f);
							const float ox = px - dx * t;
							const float oy = py - dy * t;
							const bool isInside = (x <= right && ox * ox + oy * oy <= radius * radius);
							if (isInside && start < 0)
								start = x;
							else if (!isInside && start >= 0)
							{
								mCanvas.fill(Recti(start, y, x - start, 2), color);
								start = -1;
							}
						}
					}
				}

				// The size is for one of its pixels. With a color, only its light and dark parts are taken over
				void drawPicture(int index, float x, float y, float size, uint32 tint = 0, bool onlyBlue = false, bool flip = false)
				{
					const Sprite& sprite = getPicture(index);
					const int width = sprite.mBitmap.getWidth();
					const int height = sprite.mBitmap.getHeight();
					if (sprite.mBitmap.empty())
						return;
					const float originX = (float)(flip ? (width - sprite.mOrigin.x) : sprite.mOrigin.x);
					const int left = roundToInt((x - originX * size) * 0.5f) * 2;
					const int top = roundToInt((y - (float)sprite.mOrigin.y * size) * 0.5f) * 2;
					const int cellsX = (int)((float)width * size) / 2;
					const int cellsY = (int)((float)height * size) / 2;
					for (int cellY = 0; cellY < cellsY; ++cellY)
					{
						const int row = std::min((int)(((float)cellY + 0.5f) * 2.0f / size), height - 1);
						for (int cellX = 0; cellX < cellsX; ++cellX)
						{
							const int column = std::min((int)(((float)cellX + 0.5f) * 2.0f / size), width - 1);
							uint32 pixel = sprite.mBitmap.getPixel(flip ? (width - 1 - column) : column, row);
							if ((pixel >> 24) < 0x80)
								continue;
							if (tint != 0)
							{
								const int r = pixel & 0xff, g = (pixel >> 8) & 0xff, b = (pixel >> 16) & 0xff;
								const int high = std::max(r, std::max(g, b));
								if (!onlyBlue || (b > r + 20 && b == high))
									pixel = (high < 160) ? mix(BLACK, tint, high * 255 / 160) : mix(tint, WHITE, (high - 160) * 3 / 2);
							}
							mCanvas.fill(Recti(left + cellX * 2, top + cellY * 2, 2, 2), toConsole(pixel));
						}
					}
				}

				void drawText(Font& font, const Recti& rect, const std::string& text, int alignment, uint32 color)	{ mCanvas.drawText(font, rect, text, alignment, color); }
				void drawLabel(const Recti& rect, const std::string& text, uint32 color)		{ mCanvas.drawLabel(rect, text, color); }

			private:
				gear::Canvas& mCanvas;
				Recti mClip = Recti(0, 34, 320, 176);
			};

			void drawBox(Pixels& canvas, int x, int y, int width, int height, uint32 color)
			{
				// As thick as one of the big pixels
				x &= ~1;
				y &= ~1;
				width &= ~1;
				height &= ~1;
				canvas.fill(Recti(x, y, width, height), BLACK);
				canvas.fill(Recti(x + 2, y + 2, width - 4, height - 4), color);
				canvas.fill(Recti(x + 2, y + 2, width - 4, 2), mix(color, WHITE, 110));
				canvas.fill(Recti(x + 2, y + height - 4, width - 4, 2), mix(color, BLACK, 100));
			}

			void drawBall(Pixels& canvas, float x, float y, float radius, uint32 color)
			{
				canvas.drawDisc(x, y, radius + 2.0f, BLACK);
				canvas.drawDisc(x, y, radius, mix(color, BLACK, 70));
				canvas.drawDisc(x - radius * 0.08f, y - radius * 0.10f, radius * 0.88f, color);
				canvas.drawDisc(x - radius * 0.36f, y - radius * 0.40f, radius * 0.24f, mix(color, WHITE, 190));
			}

			void drawRing(Pixels& canvas, float x, float y, float radius, uint32 color, uint32 inside)
			{
				canvas.drawDisc(x, y, radius + 2.0f, BLACK);
				canvas.drawDisc(x, y, radius, color);
				canvas.drawDisc(x - radius * 0.2f, y - radius * 0.2f, radius * 0.72f, mix(color, WHITE, 120));
				canvas.drawDisc(x, y, radius * 0.62f, inside);
			}

			void drawTriangle(Pixels& canvas, int x, int y, int size, uint32 color)
			{
				for (int k = 0; k < size; ++k)
					canvas.fill(Recti(x - k / 2, y - size / 2 + k, k / 2 * 2 + 1, 1), color);
			}

			void drawArrow(Pixels& canvas, int x, int y, int direction, int size, uint32 color)
			{
				// 0 up, 1 right, 2 down, 3 left
				for (int k = 0; k < size; ++k)
				{
					const int offset = k - size / 2;
					switch (direction)
					{
						case 0:  canvas.fill(Recti(x - k, y + offset, k * 2 + 1, 1), color);  break;
						case 1:  canvas.fill(Recti(x - offset, y - k, 1, k * 2 + 1), color);  break;
						case 2:  canvas.fill(Recti(x - k, y - offset, k * 2 + 1, 1), color);  break;
						default: canvas.fill(Recti(x + offset, y - k, 1, k * 2 + 1), color);  break;
					}
				}
			}

			// Without water its leaves hang down, and they aren't green any more
			void drawPalm(Pixels& canvas, float x, float y, float thirst)
			{
				const Sprite& palm = getPicture(PALM);
				if (palm.mBitmap.empty())
					return;
				const int left = roundToInt(x) - palm.mOrigin.x;
				const int top = roundToInt(y) - palm.mOrigin.y;
				for (int column = 0; column < palm.mBitmap.getWidth(); ++column)
				{
					const float distance = (float)(column - palm.mOrigin.x) / 48.0f;
					const int drop = roundToInt(distance * distance * thirst * 26.0f);
					int start = -1;
					uint32 last = 0;
					for (int row = 0; row <= palm.mBitmap.getHeight(); ++row)
					{
						uint32 pixel = (row < palm.mBitmap.getHeight()) ? palm.mBitmap.getPixel(column, row) : 0;
						if ((pixel >> 24) < 0x80)
							pixel = 0;
						const int r = pixel & 0xff, g = (pixel >> 8) & 0xff;
						if (pixel != 0 && g > r)
							pixel = Pixels::toConsole(mix(pixel, rgb((g > 180) ? 0xd8b850 : (g > 90) ? 0xa07028 : 0x583810), (int)(thirst * 255.0f)));
						if (pixel != last)
						{
							if (last != 0)
								canvas.fillExactly(Recti(left + column, top + start + drop, 1, row - start), last);
							start = row;
							last = pixel;
						}
					}
				}
			}

			uint32 getWaterColor(float hue, float light)
			{
				static const uint32 COLORS[5] = { rgb(0xf0e020), rgb(0x40d840), rgb(0x20d8d8), rgb(0x2860f0), rgb(0xa030e0) };
				const float position = clamp(hue, 0.0f, 1.0f) * 3.999f;
				const int index = (int)position;
				const uint32 color = mix(COLORS[index], COLORS[index + 1], (int)((position - (float)index) * 255.0f));
				return (light < 0.5f) ? mix(color, rgb(0x101020), (int)((0.5f - light) * 360.0f)) : mix(color, WHITE, (int)((light - 0.5f) * 360.0f));
			}
			const uint32 PARCEL_COLORS[3] = { rgb(0xf04038), rgb(0xf0c828), rgb(0x3878f0) };
		}


		int LittleGame::random(int range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (int)((mRandom >> 4) % (uint32)range);
		}

		void LittleGame::mistake()
		{
			mFlash = 0.0f;
			playSound(SFX_WRONG);
		}

		void LittleGame::goOn(uint8 sound)
		{
			++mStep;
			playSound(sound);
		}

		bool LittleGame::isAt(float x, float y, float radius) const
		{
			const float dx = mControls.mX - x;
			const float dy = mControls.mY - y;
			return dx * dx + dy * dy < radius * radius;
		}

		Vec2f LittleGame::getDirection() const
		{
			Vec2f direction;
			direction.x = (mControls.mKeys & KEY_RIGHT) ? 1.0f : (mControls.mKeys & KEY_LEFT) ? -1.0f : 0.0f;
			direction.y = (mControls.mKeys & KEY_DOWN) ? 1.0f : (mControls.mKeys & KEY_UP) ? -1.0f : 0.0f;
			return direction;
		}

		uint8 LittleGame::takeSound()
		{
			const uint8 sound = mSound;
			mSound = 0;
			return sound;
		}

		void LittleGame::start(int station, bool isTrick, uint32 seed)
		{
			*this = LittleGame();
			if (!gPictures)
				gPictures.reset(new Pictures());
			mActive = true;
			mStation = station;
			mWork = getMap().mStations[station].mWork;
			mIsTrick = isTrick;
			mRandom = seed | 1;
			for (int k = 0; k < 5; ++k)
				random(2);
			prepare();
		}

		void LittleGame::setBackdrop(const Bitmap& bitmap, const Vec2i& from)
		{
			if (!gPictures)
				gPictures.reset(new Pictures());
			gPictures->mBackdrop.clear();
			if (from.x < 0 || from.y < 0 || from.x + 160 > bitmap.getWidth() || from.y + 88 > bitmap.getHeight())
				return;
			gPictures->mBackdrop.resize(160 * 88);
			for (int y = 0; y < 88; ++y)
			{
				for (int x = 0; x < 160; ++x)
					gPictures->mBackdrop[x + y * 160] = Pixels::toConsole(mix(bitmap.getPixel(from.x + x, from.y + y) | 0xff000000, rgb(0x080820), 120));
			}
		}

		void LittleGame::loadPictures()
		{
			// The ones that take a moment
			if (!gPictures)
				gPictures.reset(new Pictures());
			getPicture(PALM);
		}

		void LittleGame::release()
		{
			gPictures.reset();
		}

		void LittleGame::prepare()
		{
			const auto shuffle = [&](int count)
			{
				for (int k = 0; k < count; ++k)
					mOrder[k] = k;
				for (int k = count - 1; k > 0; --k)
					std::swap(mOrder[k], mOrder[random(k + 1)]);
			};
			switch (mWork)
			{
				case Work::FEED:
					mLength = 6;
					mCursor = random(3);
					break;
				case Work::STEER:
					mPosition = Vec2f(28.0f, 122.0f);
					for (int k = 0; k < 4; ++k)
						mValues[k] = randomFloat() * PI * 2.0f;
					break;
				case Work::PHONE:
					mLength = 2;
					mTimer = 1.0f + randomFloat() * 2.0f;
					mCursor = random(6);
					break;
				case Work::REELS:
					mLength = NUM_REELS;
					mCursor = random(NUM_SYMBOLS);
					for (int k = 0; k < NUM_REELS; ++k)
						mValues[k] = randomFloat() * (float)NUM_SYMBOLS;
					break;
				case Work::BULBS:
					// Four of seven
					mLength = 4;
					shuffle(7);
					for (int k = 0; k < 7; ++k)
						mValues[mOrder[k]] = (k < mLength) ? 0.0f : 2.0f;		// Broken, 1 for none, 2 for a new one
					break;
				case Work::WATER:	mLength = 3;  break;
				case Work::CUT:		mLength = 3;  break;
				case Work::BELLOWS:	mLength = 14; mCursor = random(2);  break;
				case Work::WIPE:
					mLength = 7;
					mPosition = Vec2f(160.0f, 122.0f);
					for (int k = 0; k < mLength; ++k)
					{
						const float angle = ((float)k + randomFloat() * 0.6f) * PI * 2.0f / (float)mLength;
						const float distance = 22.0f + randomFloat() * 34.0f;
						mSpots[k] = Vec2f(160.0f + std::cos(angle) * distance, 122.0f + std::sin(angle) * distance);
						mValues[k] = 1.0f;
					}
					break;
				case Work::SORT:
					mLength = 6;
					for (int k = 0; k < mLength; ++k)
						mOrder[k] = random(3);
					mPosition = Vec2f(160.0f, 78.0f);
					break;
				case Work::MIX:
					for (int k = 0; k < 2; ++k)
					{
						mValues[k] = 0.5f;
						const float target = randomFloat() * 0.3f;
						mValues[2 + k] = (random(2) == 0) ? (0.06f + target) : (0.94f - target);
					}
					break;
				case Work::BOLTS:
					mLength = 4;
					for (int k = 0; k < mLength; ++k)
					{
						do
							mOrder[k] = random(4);
						while (k > 0 && mOrder[k] == mOrder[k - 1]);
					}
					break;
				case Work::OIL:		mLength = 3;  mAngle = randomFloat() * 6.0f;  break;
				case Work::DIAL:
					mLength = 3;
					for (int k = 0; k < mLength; ++k)
					{
						do
							mOrder[k] = random(12);
						while (mOrder[k] == ((k > 0) ? mOrder[k - 1] : 0));
					}
					break;
				default:			break;
			}
		}

		void LittleGame::update(float timeElapsed, const Controls& controls)
		{
			if (!mActive)
				return;
			mControls = controls;
			mTime += timeElapsed;
			if (mFlash >= 0.0f)
			{
				mFlash += timeElapsed;
				if (mFlash > 0.4f)
					mFlash = -1.0f;
			}
			if (mDone >= 0.0f)
			{
				mDone += timeElapsed;
				return;
			}
			if (mTime > 0.15f && ((controls.mPressed & KEY_B) || (controls.mDown && controls.mX > 284.0f && controls.mY < 32.0f)))
			{
				mStops = true;
				return;
			}
			play(timeElapsed);
			if (mStep >= mLength)
				mDone = 0.0f;
		}

		void LittleGame::play(float timeElapsed)
		{
			const Controls& controls = mControls;
			const bool pressed = (controls.mPressed & KEY_A) != 0;
			const Vec2f direction = getDirection();
			mAnimation = std::max(mAnimation - timeElapsed * 5.0f, 0.0f);
			switch (mWork)
			{
				case Work::PUMP:
				{
					// The handle goes down, and that's a bit more air
					bool push = pressed;
					if (controls.mHeld && controls.mX > 176.0f)
					{
						mAnimation = clamp((controls.mY - 74.0f) / 46.0f, 0.0f, 1.0f);
						mIsReady = mIsReady || (mAnimation < 0.3f);
						if (mAnimation > 0.8f && mIsReady)
						{
							mIsReady = false;
							push = true;
							mValues[0] += 0.08f;		// A whole stroke is worth more
						}
					}
					if (push)
					{
						mAnimation = 1.0f;
						mValues[0] += 0.095f;
						playSound(SFX_PUMP);
					}
					mValues[0] = std::max(mValues[0] - timeElapsed * 0.05f, 0.0f);
					if (mValues[0] >= 1.0f)
						goOn(SFX_RING);
					break;
				}

				case Work::FEED:
				{
					mTimer += timeElapsed;
					int choice = -1;
					for (int k = 0; k < 3; ++k)
					{
						if (isTapped(66.0f + (float)k * 94.0f, 108.0f, 40.0f))
							choice = k;
					}
					if (controls.mPressed & KEY_LEFT)		choice = 0;
					else if (controls.mPressed & (KEY_UP | KEY_DOWN))	choice = 1;
					else if (controls.mPressed & KEY_RIGHT)	choice = 2;
					bool next = (mTimer > 2.6f);
					if (choice == mCursor && mTimer > 0.25f)
					{
						mValues[choice] = 1.0f;			// Yummy
						goOn(SFX_NOTES[mStep & 3]);
						next = true;
					}
					else if (choice >= 0 && choice != mCursor)
						mistake();
					if (next)
					{
						mCursor = (mCursor + 1 + random(2)) % 3;
						mTimer = 0.0f;
					}
					for (int k = 0; k < 3; ++k)
						mValues[k] = std::max(mValues[k] - timeElapsed * 2.5f, 0.0f);
					break;
				}

				case Work::STEER:
				{
					Vec2f way = direction;
					if (controls.mHeld)
						way = Vec2f(controls.mX - mPosition.x, controls.mY - mPosition.y);
					const float length = std::sqrt(way.x * way.x + way.y * way.y);
					if (length > 0.5f)
					{
						const float speed = std::min(timeElapsed * 82.0f, controls.mHeld ? length : 1000.0f);
						mPosition.x = clamp(mPosition.x + way.x / length * speed, 14.0f, 306.0f);
						mPosition.y = clamp(mPosition.y + way.y / length * speed, 46.0f, 198.0f);
					}
					for (int k = 0; k < 4; ++k)
					{
						mSpots[k] = Vec2f(84.0f + (float)k * 46.0f, 122.0f + std::sin(mTime * (0.9f + (float)(k & 1) * 0.35f) + mValues[k]) * 62.0f);
						const float dx = mSpots[k].x - mPosition.x;
						const float dy = mSpots[k].y - mPosition.y;
						if (dx * dx + dy * dy < 21.0f * 21.0f)
						{
							mistake();
							mPosition = Vec2f(28.0f, 122.0f);
							break;
						}
					}
					if (mPosition.x > 268.0f && std::fabs(mPosition.y - 122.0f) < 24.0f)
						goOn(SFX_RING);
					break;
				}

				case Work::PHONE:
				{
					// First it's silent, then it rings, and whoever has picked it up listens for a moment
					const bool grabs = pressed || (controls.mDown && isAt(160.0f, 118.0f, 74.0f));
					if (mValues[0] > 0.0f)
					{
						mValues[0] -= timeElapsed;
						if (mValues[0] <= 0.0f)
							goOn(SFX_SWITCH);
						break;
					}
					mTimer -= timeElapsed;
					const bool rings = (mTimer <= 0.0f);
					if (rings && std::fmod(-mTimer, 0.45f) < timeElapsed)
						playSound(SFX_MOVE);
					if (grabs)
					{
						if (rings)
						{
							mValues[0] = 1.1f;
							playSound(SFX_SWITCH);
							mCursor = (mCursor + 1) % 6;
						}
						else
							mistake();
						mTimer = 1.0f + randomFloat() * 2.0f;
					}
					else if (mTimer < -1.6f)
						mTimer = 0.8f + randomFloat() * 1.5f;		// Too late, but they'll call again
					break;
				}

				case Work::REELS:
				{
					int stops = -1;
					for (int k = NUM_REELS - 1; k >= 0; --k)
					{
						const bool isSpinning = (mOrder[k] == 0);
						if (!isSpinning)
							continue;
						mValues[k] = std::fmod(mValues[k] + timeElapsed * (2.6f + (float)k * 0.35f), (float)NUM_SYMBOLS);
						if (pressed || (controls.mDown && std::fabs(controls.mX - (76.0f + (float)k * 84.0f)) < 40.0f && controls.mY > 60.0f && controls.mY < 210.0f))
							stops = k;
					}
					if (stops >= 0)
					{
						const int symbol = roundToInt(mValues[stops]) % NUM_SYMBOLS;
						if (symbol == mCursor)
						{
							mOrder[stops] = 1;
							mValues[stops] = (float)symbol;
							goOn(SFX_SWITCH);
						}
						else
							mistake();
					}
					break;
				}

				case Work::BULBS:
				{
					int choice = -1;
					if (controls.mPressed & KEY_LEFT)
						mCursor = std::max(mCursor - 1, 0);
					if (controls.mPressed & KEY_RIGHT)
						mCursor = std::min(mCursor + 1, 6);
					if (pressed)
						choice = mCursor;
					for (int k = 0; k < 7; ++k)
					{
						if (controls.mDown && std::fabs(controls.mX - (34.0f + (float)k * 42.0f)) < 21.0f && controls.mY > 50.0f)
							choice = mCursor = k;
					}
					if (choice >= 0)
					{
						// Out with the old one, in with the new one
						if (mValues[choice] >= 2.0f)
							mistake();
						else
						{
							mValues[choice] += 1.0f;
							if (mValues[choice] >= 2.0f)
								goOn(SFX_NOTES[mStep & 3]);
							else
								playSound(SFX_SWITCH);
						}
					}
					break;
				}

				case Work::WATER:
				{
					int holds = -1;
					if (controls.mHeld)
						holds = clamp((int)(controls.mX / 107.0f), 0, 2);
					else if (controls.mKeys & KEY_A)
					{
						for (int k = 2; k >= 0; --k)
							holds = (mOrder[k] == 0) ? k : holds;
					}
					if (mIsHolding && holds != mCursor && mOrder[mCursor] == 0)
					{
						// Enough?
						if (mValues[mCursor] >= 0.68f)
						{
							mOrder[mCursor] = 1;
							goOn(SFX_RING);
							mIsHolding = false;
							break;
						}
					}
					mIsHolding = (holds >= 0 && mOrder[holds] == 0 && !(mIsReady && controls.mKeys & KEY_A));
					if (!controls.mHeld && !(controls.mKeys & KEY_A))
						mIsReady = false;
					if (mIsHolding && !mIsReady)
					{
						mCursor = holds;
						mValues[holds] += timeElapsed * 0.62f;
						if (std::fmod(mTime, 0.3f) < timeElapsed)
							playSound(SFX_SPLASH);
						if (mValues[holds] > 1.0f)
						{
							mValues[holds] = 0.0f;
							mIsHolding = false;
							mIsReady = true;			// Let go first
							mistake();
						}
					}
					break;
				}

				case Work::CUT:
				{
					// Three lines, and the knife goes to and fro by itself. The stylus cuts wherever it's drawn through
					mPosition.x = 160.0f + std::sin(mTime * 1.9f) * 112.0f;
					float cutX = -1.0f;
					if (pressed)
						cutX = mPosition.x;
					if (controls.mDown)
					{
						mLast = Vec2f(controls.mX, controls.mY);
						mIsHolding = (controls.mY < 104.0f);
					}
					if (controls.mHeld && mIsHolding && controls.mY > 148.0f)
					{
						mIsHolding = false;
						cutX = (std::fabs(controls.mX - mLast.x) < 24.0f) ? ((controls.mX + mLast.x) * 0.5f) : 0.0f;
					}
					if (cutX >= 0.0f)
					{
						int line = -1;
						for (int k = 0; k < 3; ++k)
						{
							if (mOrder[k] == 0 && std::fabs(cutX - (100.0f + (float)k * 60.0f)) < 11.0f)
								line = k;
						}
						if (line >= 0)
						{
							mOrder[line] = 1;
							mAnimation = 1.0f;
							mLast.x = 100.0f + (float)line * 60.0f;
							goOn(SFX_SWITCH);
						}
						else
							mistake();
					}
					break;
				}

				case Work::BELLOWS:
				{
					int side = -1;
					if (controls.mPressed & (KEY_LEFT | KEY_L))
						side = 0;
					if (controls.mPressed & (KEY_RIGHT | KEY_R))
						side = 1;
					if (controls.mDown && controls.mY > 100.0f)
						side = (controls.mX < 160.0f) ? 0 : 1;
					mValues[2] = std::max(mValues[2] - timeElapsed * 3.0f, 0.0f);		// The fan
					mAngle += mValues[2] * timeElapsed;
					for (int k = 0; k < 2; ++k)
						mValues[k] = std::max(mValues[k] - timeElapsed * 4.0f, 0.0f);
					if (side == mCursor)
					{
						mValues[side] = 1.0f;
						mValues[2] = std::min(mValues[2] + 3.0f, 18.0f);
						mCursor ^= 1;
						goOn(SFX_PUMP);
					}
					break;
				}

				case Work::WIPE:
				{
					Vec2f next = mPosition;
					if (controls.mHeld)
						next = Vec2f(controls.mX, controls.mY);
					else
					{
						next.x = clamp(next.x + direction.x * timeElapsed * 170.0f, 80.0f, 240.0f);
						next.y = clamp(next.y + direction.y * timeElapsed * 170.0f, 46.0f, 200.0f);
					}
					const float way = controls.mDown ? 0.0f : std::min(std::fabs(next.x - mPosition.x) + std::fabs(next.y - mPosition.y), 30.0f);
					mPosition = next;
					for (int k = 0; k < mLength; ++k)
					{
						const float dx = mSpots[k].x - next.x;
						const float dy = mSpots[k].y - next.y;
						if (way <= 0.0f || mValues[k] <= 0.0f || dx * dx + dy * dy > 24.0f * 24.0f)
							continue;
						mValues[k] -= way * 0.014f;
						if (mValues[k] <= 0.0f)
							goOn(SFX_NOTES[mStep & 3]);
					}
					break;
				}

				case Work::SORT:
				{
					int chute = -1;
					if (controls.mPressed & KEY_LEFT)		chute = 0;
					else if (controls.mPressed & KEY_DOWN)	chute = 1;
					else if (controls.mPressed & KEY_RIGHT)	chute = 2;
					if (controls.mDown)
						mIsHolding = isAt(mPosition.x, mPosition.y, 34.0f);
					if (mIsHolding && controls.mHeld)
						mPosition = Vec2f(controls.mX, controls.mY);
					else if (mIsHolding)
					{
						mIsHolding = false;
						if (mPosition.y > 132.0f)
							chute = clamp((int)(mPosition.x / 107.0f), 0, 2);
						mPosition = Vec2f(160.0f, 78.0f);
					}
					if (chute >= 0)
					{
						if (chute == mOrder[mStep])
						{
							mAnimation = 1.0f;
							mCursor = chute;
							goOn(SFX_SWITCH);
						}
						else
							mistake();
					}
					break;
				}

				case Work::MIX:
				{
					if (controls.mPressed & KEY_UP)
						mCursor = 0;
					if (controls.mPressed & KEY_DOWN)
						mCursor = 1;
					if (controls.mDown && controls.mY > 140.0f)
						mCursor = (controls.mY < 180.0f) ? 0 : 1;
					if (controls.mHeld && controls.mY > 130.0f)
						mValues[mCursor] = clamp((controls.mX - 60.0f) / 200.0f, 0.0f, 1.0f);
					else
						mValues[mCursor] = clamp(mValues[mCursor] + direction.x * timeElapsed * 0.45f, 0.0f, 1.0f);
					const bool fits = std::fabs(mValues[0] - mValues[2]) < 0.065f && std::fabs(mValues[1] - mValues[3]) < 0.075f;
					mTimer = fits ? (mTimer + timeElapsed) : 0.0f;
					if (mTimer > 0.45f)
						goOn(SFX_RING);
					break;
				}

				case Work::BOLTS:
				{
					// Which one is lit, and the same once more
					const float EACH = 0.55f;
					mTimer += timeElapsed;
					const float showing = mTimer - 0.4f;
					mCursor = -1;
					if (showing < EACH * (float)mLength)
					{
						const int index = std::max((int)(showing / EACH), 0);
						if (showing >= 0.0f && showing - (float)index * EACH < EACH * 0.7f)
							mCursor = mOrder[index];
						if (showing >= 0.0f && showing - (float)index * EACH < timeElapsed)
							playSound(SFX_NOTES[mOrder[index]]);
						break;
					}
					int choice = (controls.mPressed & KEY_UP) ? 0 : (controls.mPressed & KEY_RIGHT) ? 1 : (controls.mPressed & KEY_DOWN) ? 2 : (controls.mPressed & KEY_LEFT) ? 3 : -1;
					for (int k = 0; k < 4; ++k)
					{
						if (isTapped(BOLT_SPOTS[k].x, BOLT_SPOTS[k].y, 36.0f))
							choice = k;
					}
					if (choice >= 0)
					{
						if (choice == mOrder[mStep])
						{
							mAnimation = 1.0f;
							mValues[choice] += 1.0f;
							goOn(SFX_NOTES[choice]);
							mCursor = choice;
							mOrder[7] = choice;
						}
						else
						{
							mistake();
							mStep = 0;
							mTimer = -0.3f;
						}
					}
					else if (mAnimation > 0.0f)
						mCursor = mOrder[7];
					break;
				}

				case Work::OIL:
				{
					mAngle = std::fmod(mAngle + timeElapsed * (1.7f + (float)mStep * 0.55f), PI * 2.0f);
					if (pressed || controls.mDown)
					{
						mAnimation = 1.0f;
						if (std::fabs(wrap(mAngle)) < 0.38f)
							goOn(SFX_SPLASH);
						else
							mistake();
					}
					break;
				}

				case Work::DIAL:
				{
					const float angle = std::atan2(controls.mY - 124.0f, controls.mX - 116.0f);
					if (controls.mDown)
						mIsHolding = isAt(116.0f, 124.0f, 90.0f);
					else if (controls.mHeld && mIsHolding)
						mAngle += wrap(angle - mTimer);
					mTimer = angle;
					if (!controls.mHeld)
						mAngle += direction.x * timeElapsed * 2.0f;
					mAngle = std::fmod(mAngle + PI * 2.0f, PI * 2.0f);
					// The number at the top has to stay there for a moment
					const float off = std::fabs(wrap(mAngle + (float)mOrder[mStep] * PI / 6.0f));
					mValues[0] = (off < 0.17f) ? (mValues[0] + timeElapsed) : 0.0f;
					if (mValues[0] > 0.4f)
					{
						mValues[0] = 0.0f;
						goOn(SFX_SWITCH);
					}
					break;
				}

				default:
				{
					// The spoon goes round and round, no matter which way. A quarter at a time with the buttons
					const float FULL = PI * 2.0f * 5.0f;
					if (controls.mHeld && isAt(160.0f, 122.0f, 95.0f) && !isAt(160.0f, 122.0f, 8.0f))
					{
						const float angle = std::atan2(controls.mY - 122.0f, controls.mX - 160.0f);
						if (!controls.mDown && mIsHolding)
							mTimer += clamp(wrap(angle - mAngle), -0.7f, 0.7f);
						mAngle = angle;
						mIsHolding = true;
					}
					else
						mIsHolding = false;
					static const uint32 KEYS[4] = { KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT };
					if (controls.mPressed & KEYS[mCursor])
					{
						mAngle = ((float)mCursor - 1.0f) * PI * 0.5f;
						mCursor = (mCursor + 1) & 3;
						mTimer += PI * 0.8f * ((mTimer < 0.0f) ? -1.0f : 1.0f);
					}
					if (std::fabs(mTimer - mValues[0]) > PI * 2.0f)
					{
						mValues[0] = mTimer;
						playSound(SFX_SPLASH);
					}
					if (std::fabs(mTimer) >= FULL)
						goOn(SFX_RING);
					break;
				}
			}
		}

		void LittleGame::draw(gear::Canvas& canvas)
		{
			// A closer look at the place, a bit darker
			if (gPictures && !gPictures->mBackdrop.empty())
			{
				const uint32* pixel = &gPictures->mBackdrop[0];
				for (int y = 34; y < 210; y += 2)
				{
					for (int x = 0; x < 320; x += 2, ++pixel)
						canvas.access(x, y) = canvas.access(x + 1, y) = canvas.access(x, y + 1) = canvas.access(x + 1, y + 1) = *pixel;
				}
			}
			else
				canvas.fill(Recti(0, 34, 320, 176), rgb(0x242448));
			canvas.fill(Recti(0, 0, 320, 32), rgb(0x080a1c));
			canvas.fill(Recti(0, 212, 320, 28), rgb(0x080a1c));
			const bool isDone = (mDone >= 0.0f);
			const uint32 frame = isDone ? GREEN : (mFlash >= 0.0f) ? RED : mIsTrick ? rgb(0xc03048) : rgb(0xffcc33);
			canvas.fill(Recti(0, 32, 320, 2), frame);
			canvas.fill(Recti(0, 210, 320, 2), frame);
			canvas.drawPanel(Recti(6, 5, 276, 23), mIsTrick ? RED : GOLD, 90);
			canvas.drawLabel(Recti(6, 5, 276, 23), std::string(mIsTrick ? "SABOTAGE:  " : "") + getMap().mStations[mStation].mName, WHITE);
			canvas.drawPanel(Recti(287, 5, 28, 23), RED, 120);
			canvas.drawLabel(Recti(287, 5, 28, 23), "B", WHITE);

			canvas.setClip(Recti(0, 34, 320, 176));
			drawGame(canvas);
			canvas.resetClip();

			const char* hint = "";
			switch (mWork)
			{
				case Work::PUMP:	hint = "Push the handle down, or press A!";  break;
				case Work::FEED:	hint = "Who's hungry?   (Left, Up, Right)";  break;
				case Work::STEER:	hint = "Around the mines, into the ring!";  break;
				case Work::PHONE:	hint = "Pick it up when it rings!   (A)";  break;
				case Work::REELS:	hint = "Stop all of them on the picture above!   (A)";  break;
				case Work::BULBS:	hint = "Twice for each dark one: out, and in!";  break;
				case Work::WATER:	hint = "Hold, and let go in the green part!   (A)";  break;
				case Work::CUT:		hint = "Cut along the lines!   (A)";  break;
				case Work::BELLOWS:	hint = "Left, right, left, right!";  break;
				case Work::WIPE:	hint = "Rub off all the spots!";  break;
				case Work::SORT:	hint = "To the chute with its color!   (Left, Down, Right)";  break;
				case Work::MIX:		hint = "Make both sides look the same!";  break;
				case Work::BOLTS:	hint = (mTimer - 0.4f < 0.55f * (float)mLength) ? "Watch closely..." : "And now you, in the same order!";  break;
				case Work::OIL:		hint = "A drop as soon as the hole is at the top!   (A)";  break;
				case Work::DIAL:	hint = "Turn it to these numbers!";  break;
				default:			hint = "Round and round!   (Up, Right, Down, Left)";  break;
			}
			canvas.drawText(global::mOxyfontRegular, Recti(8, 215, 304, 20), isDone ? "Done!" : (mFlash >= 0.0f) ? "Oops!" : hint, 5, isDone ? GREEN : (mFlash >= 0.0f) ? RED : WHITE);
			if (mLength > 1 && mLength < 8)
			{
				for (int k = 0; k < mLength; ++k)
				{
					canvas.fill(Recti(4, 40 + k * 14, 10, 10), BLACK);
					canvas.fill(Recti(6, 42 + k * 14, 6, 6), (k < mStep) ? GOLD : rgb(0x404868));
				}
			}
		}

		void LittleGame::drawGame(gear::Canvas& realCanvas)
		{
			Pixels canvas(realCanvas);
			switch (mWork)
			{
				case Work::PUMP:
				{
					const float value = std::min(mValues[0], 1.0f);
					const float radius = 14.0f + value * 50.0f;
					const float y = 196.0f - 26.0f - radius;
					canvas.drawLine(Vec2f(100.0f, 172.0f), Vec2f(112.0f, 198.0f), 3.0f, rgb(0x303048));
					canvas.drawLine(Vec2f(112.0f, 198.0f), Vec2f(214.0f, 198.0f), 3.0f, rgb(0x303048));
					canvas.drawPicture(BALLOON + ((mDone >= 0.0f) ? 0 : ((int)(mTime * 6.0f) % 3)), 100.0f, y, radius / 14.0f);
					const int handle = 74 + roundToInt(mAnimation * 46.0f);
					drawBox(canvas, 230, handle, 8, 140 - handle, rgb(0xd0d8e8));
					drawBox(canvas, 208, handle - 6, 52, 12, rgb(0xf04038));
					drawBox(canvas, 218, 132, 32, 72, rgb(0x3878d8));
					drawBox(canvas, 206, 198, 56, 9, rgb(0x505878));
					for (int k = 0; k < 10; ++k)
						canvas.fill(Recti(288, 192 - k * 14, 16, 11), (value * 10.0f > (float)k + 0.05f) ? ((k >= 8) ? GREEN : (k >= 5) ? GOLD : rgb(0xff9030)) : rgb(0x203058));
					break;
				}

				case Work::FEED:
				{
					canvas.drawLine(Vec2f(-10.0f, 146.0f), Vec2f(330.0f, 142.0f), 7.0f, rgb(0x603010));
					canvas.drawLine(Vec2f(-10.0f, 143.0f), Vec2f(330.0f, 139.0f), 3.0f, rgb(0x9c5820));
					static const uint32 COLORS[3] = { 0, rgb(0xf04848), rgb(0xf0c030) };
					for (int k = 0; k < 3; ++k)
					{
						const float x = 66.0f + (float)k * 94.0f;
						const bool isHungry = (k == mCursor && mTimer > 0.12f && mDone < 0.0f);
						const float hop = std::fabs(std::sin(mValues[k] * PI)) * 16.0f + (isHungry ? std::fabs(std::sin(mTime * 9.0f)) * 6.0f : 0.0f);
						const bool flaps = isHungry || mValues[k] > 0.0f;
						canvas.drawPicture(FLICKY + (flaps ? (1 + ((int)(mTime * 12.0f) & 1)) : 0), x, 114.0f - hop, 4.0f, COLORS[k], true, k == 2);
						if (isHungry)
						{
							// Thinks of nothing else
							canvas.drawDisc(x + 30.0f, 62.0f, 17.0f, BLACK);
							canvas.drawDisc(x + 30.0f, 62.0f, 15.0f, WHITE);
							canvas.drawDisc(x + 18.0f, 82.0f, 4.0f, WHITE);
							drawBall(canvas, x + 30.0f, 62.0f, 7.0f, rgb(0xe02048));
						}
						if (mValues[k] > 0.3f)
							drawBall(canvas, x, 60.0f + (1.0f - mValues[k]) * 60.0f, 5.0f, rgb(0xe02048));
						drawArrow(canvas, (int)x, 166, (k == 0) ? 3 : (k == 1) ? 0 : 1, 8, isHungry ? WHITE : rgb(0x506890));
					}
					for (int k = mStep; k < mLength; ++k)
						drawBall(canvas, (float)(125 + k * 14), 190.0f, 5.0f, rgb(0xe02048));
					break;
				}

				case Work::STEER:
				{
					canvas.drawPicture(GIANT_RING + ((int)(mTime * 10.0f) % 6), 284.0f, 122.0f, 1.0f);
					for (int k = 0; k < 4; ++k)
					{
						// The mines hang on nothing at all, they're Robotnik's
						canvas.drawPicture(MINE, mSpots[k].x, mSpots[k].y, 1.6f);
						if (std::fmod(mTime + (float)k * 0.4f, 1.0f) < 0.3f)
							canvas.fill(Recti((int)mSpots[k].x - 2, (int)mSpots[k].y - 2, 4, 4), RED);
					}
					canvas.drawPicture(ROBOTNIK + (((int)(mTime * 5.0f) & 3) == 0 ? 1 : 0), mPosition.x, mPosition.y + 6.0f, 0.6f, 0, false, true);
					break;
				}

				case Work::PHONE:
				{
					const bool isTalking = (mValues[0] > 0.0f);
					const bool rings = !isTalking && (mTimer <= 0.0f) && mDone < 0.0f;
					const int shake = rings ? (((int)(mTime * 30.0f) & 1) ? 2 : -2) : 0;
					for (int k = 0; k < 60; ++k)
						canvas.fill(Recti(160 - 60 - k / 6 + shake, 142 + k, 120 + k / 6 * 2, 1), (k < 2 || k > 57) ? BLACK : (k < 6) ? rgb(0xff8878) : rgb(0xd02830));
					canvas.drawDisc((float)(160 + shake), 172.0f, 25.0f, rgb(0xffe8c8));
					canvas.drawDisc((float)(160 + shake), 172.0f, 10.0f, rgb(0xd02830));
					for (int k = 0; k < 10; ++k)
						canvas.drawDisc(160.0f + (float)shake + std::cos((float)k * 0.56f - 1.2f) * 17.5f, 172.0f + std::sin((float)k * 0.56f - 1.2f) * 17.5f, 3.2f, rgb(0x402028));
					drawBox(canvas, 118 + shake, 130, 12, 14, rgb(0x801820));
					drawBox(canvas, 190 + shake, 130, 12, 14, rgb(0x801820));
					const float y = isTalking ? 84.0f : (122.0f + (rings ? (float)shake : 0.0f));
					for (int pass = 0; pass < 2; ++pass)
					{
						const float radius = (pass == 0) ? 1.5f : 0.0f;
						const uint32 color = (pass == 0) ? BLACK : rgb(0xe83840);
						canvas.drawLine(Vec2f(106.0f, y), Vec2f(214.0f, y), 7.0f + radius, color);
						canvas.drawDisc(104.0f, y + 7.0f, 14.0f + radius, color);
						canvas.drawDisc(216.0f, y + 7.0f, 14.0f + radius, color);
					}
					canvas.drawLine(Vec2f(110.0f, y - 3.0f), Vec2f(210.0f, y - 3.0f), 1.5f, rgb(0xffa8a0));
					if (rings)
					{
						for (int k = 0; k < 3; ++k)
						{
							const float reach = 40.0f + (float)k * 14.0f;
							const float height = (float)(k * 8 + 6);
							canvas.drawLine(Vec2f(72.0f - reach * 0.4f, y - height), Vec2f(78.0f - reach * 0.4f, y + height), 2.0f, GOLD);
							canvas.drawLine(Vec2f(248.0f + reach * 0.4f, y - height), Vec2f(242.0f + reach * 0.4f, y + height), 2.0f, GOLD);
						}
					}
					if (isTalking)
					{
						canvas.drawPicture(ROBOTNIK + ((int)(mTime * 9.0f) & 1), 262.0f, 126.0f, 1.0f);
						const std::string text = CALLERS[mCursor];
						const int width = global::mOxyfontRegular.getWidth(text) + 20;
						drawBox(canvas, 310 - width, 42, width, 24, WHITE);
						canvas.drawText(global::mOxyfontSmallNoOutline, Recti(310 - width, 44, width, 20), text, 5, rgb(0x201848));
					}
					break;
				}

				case Work::REELS:
				{
					drawBox(canvas, 24, 52, 272, 156, rgb(0xb02840));
					drawBox(canvas, 118, 55, 84, 32, rgb(0x201030));
					for (int k = 0; k < 3; ++k)
						canvas.drawPicture(SYMBOL + mCursor, 134.0f + (float)k * 26.0f, 71.0f, 0.75f);
					for (int k = 0; k < NUM_REELS; ++k)
					{
						const int x = 76 + k * 84;
						const bool isStopped = (mOrder[k] != 0);
						drawBox(canvas, x - 35, 92, 70, 92, isStopped ? GREEN : GOLD);
						canvas.fill(Recti(x - 31, 96, 62, 84), WHITE);
						canvas.setClip(Recti(x - 31, 96, 62, 84));
						const int first = (int)mValues[k];
						const float part = mValues[k] - (float)first;
						for (int i = -1; i <= 2; ++i)
							canvas.drawPicture(SYMBOL + (first + i + NUM_SYMBOLS) % NUM_SYMBOLS, (float)x, 138.0f + ((float)i - part) * 64.0f, 2.0f);
						canvas.fill(Recti(x - 31, 96, 62, 5), rgb(0xb0a890));
						canvas.fill(Recti(x - 31, 175, 62, 5), rgb(0xb0a890));
						canvas.setClip(Recti(0, 34, 320, 176));
						drawArrow(canvas, x - 34, 138, 1, 7, RED);
						canvas.drawDisc((float)x, 196.0f, 8.0f, BLACK);
						canvas.drawDisc((float)x, 196.0f, 6.5f, isStopped ? rgb(0x609068) : rgb(0xffe040));
					}
					break;
				}

				case Work::BULBS:
				{
					for (int k = 0; k < 7; ++k)
					{
						const float x = 34.0f + (float)k * 42.0f;
						const float y = 118.0f + std::sin((float)k * 1.1f) * 14.0f;
						const float next = 118.0f + std::sin((float)(k + 1) * 1.1f) * 14.0f;
						canvas.drawLine(Vec2f(x, y - 34.0f), Vec2f(x + 42.0f, next - 34.0f), 1.5f, rgb(0x181828));
						canvas.drawLine(Vec2f(x, y - 34.0f), Vec2f(x, y - 20.0f), 1.5f, rgb(0x181828));
						if (k == 0)
							canvas.drawLine(Vec2f(-4.0f, y - 30.0f), Vec2f(x, y - 34.0f), 1.5f, rgb(0x181828));
						drawBox(canvas, (int)x - 7, (int)y - 24, 14, 12, rgb(0xb0b0c8));
						if (mValues[k] >= 2.0f)
						{
							canvas.drawDisc(x, y + 2.0f, 24.0f, rgb(0xffe860), 60);
							drawBall(canvas, x, y + 2.0f, 14.0f, rgb(0xffe860));
						}
						else if (mValues[k] < 1.0f)
						{
							drawBall(canvas, x, y + 2.0f, 14.0f, rgb(0x505468));
							canvas.drawLine(Vec2f(x - 5.0f, y - 3.0f), Vec2f(x + 1.0f, y + 3.0f), 1.0f, BLACK);
							canvas.drawLine(Vec2f(x + 1.0f, y + 3.0f), Vec2f(x - 2.0f, y + 9.0f), 1.0f, BLACK);
						}
						if (k == mCursor && mDone < 0.0f)
							drawArrow(canvas, (int)x, 166 + (int)(std::fabs(std::sin(mTime * 5.0f)) * 4.0f), 0, 8, GOLD);
					}
					// The new ones
					drawBox(canvas, 106, 184, 108, 22, rgb(0xb46c24));
					for (int k = 0; k < mLength - mStep; ++k)
						drawBall(canvas, (float)(124 + k * 24), 182.0f, 8.0f, rgb(0xffe860));
					break;
				}

				case Work::WATER:
				{
					canvas.fill(Recti(0, 190, 320, 20), rgb(0xe8c878));
					for (int k = 0; k < 3; ++k)
					{
						const float x = 46.0f + (float)k * 107.0f;
						const bool isDone = (mOrder[k] != 0);
						drawPalm(canvas, x, 192.0f, isDone ? 0.0f : (1.0f - std::min(mValues[k], 1.0f) * 0.7f));
						const int tube = (int)x + 38;
						drawBox(canvas, tube, 90, 18, 102, rgb(0x182848));
						canvas.fill(Recti(tube + 3, 93 + 0, 12, 30), rgb(0x184028));
						canvas.fill(Recti(tube + 3, 93, 12, 2), rgb(0xc03030));
						const int height = roundToInt(std::min(mValues[k], 1.0f) * 95.0f);
						canvas.fill(Recti(tube + 3, 189 - height, 12, height), isDone ? GREEN : rgb(0x48b0ff));
						canvas.fill(Recti(tube - 2, 122, 22, 2), GREEN);
						if (mIsHolding && k == mCursor && !isDone)
						{
							// The can
							drawBox(canvas, (int)x - 20, 58, 26, 18, rgb(0x60a8c0));
							canvas.drawLine(Vec2f(x + 4.0f, 72.0f), Vec2f(x + 18.0f, 62.0f), 2.5f, rgb(0x60a8c0));
							for (int i = 0; i < 6; ++i)
								canvas.drawDisc(x + 18.0f + (float)((i * 5) % 7 - 3), 68.0f + std::fmod(mTime * 160.0f + (float)i * 21.0f, 118.0f), 2.2f, rgb(0x90d8ff));
						}
					}
					break;
				}

				case Work::CUT:
				{
					// Three flavors on a plate
					canvas.drawLine(Vec2f(34.0f, 164.0f), Vec2f(286.0f, 164.0f), 7.0f, rgb(0xd8e0f0));
					static const uint32 FLAVORS[3] = { rgb(0xffa8c0), rgb(0xfff4d8), rgb(0x905830) };
					int shift[4] = { 0, 0, 0, 0 };
					for (int k = 0; k < 3; ++k)
					{
						if (mOrder[k] != 0)
						{
							for (int i = 0; i < 4; ++i)
								shift[i] += (i <= k) ? -3 : 3;
						}
					}
					for (int k = 0; k < 4; ++k)
					{
						const int x = 40 + k * 60 + shift[k];
						canvas.fill(Recti(x, 100, 60, 58), BLACK);
						for (int i = 0; i < 3; ++i)
							canvas.fill(Recti(x + 1, 101 + i * 19, 58, 19), FLAVORS[i]);
						canvas.fill(Recti(x + 1, 101, 58, 3), rgb(0xffd8e4));
						canvas.fill(Recti(x + 1, 101, 2, 56), rgb(0xffffff));
					}
					for (int k = 0; k < 3; ++k)
					{
						if (mOrder[k] == 0)
						{
							for (int y = 88; y < 172; y += 8)
								canvas.fill(Recti(99 + k * 60, y, 3, 5), rgb(0xd01838));
						}
					}
					const bool isCutting = (mAnimation > 0.0f);
					const float x = isCutting ? mLast.x : (mIsHolding && mControls.mHeld) ? mControls.mX : mPosition.x;
					const float y = isCutting ? 152.0f : (mIsHolding && mControls.mHeld) ? mControls.mY : 86.0f;
					canvas.drawLine(Vec2f(x, y - 46.0f), Vec2f(x, y - 32.0f), 5.0f, BLACK);
					canvas.drawLine(Vec2f(x, y - 46.0f), Vec2f(x, y - 32.0f), 3.5f, rgb(0x904820));
					for (int k = 0; k < 30; ++k)
						canvas.fill(Recti((int)x - ((k < 24) ? 4 : (30 - k) * 2 / 3), (int)y - 30 + k, (k < 24) ? 8 : (30 - k) * 4 / 3, 1), (k & 1) ? rgb(0xe0e8f8) : rgb(0xf8fcff));
					break;
				}

				case Work::BELLOWS:
				{
					canvas.drawPicture(FAN + ((int)(mAngle * 1.5f) % 3), 160.0f, 92.0f, 3.0f);
					canvas.fill(Recti(100, 138, 120, 8), BLACK);
					canvas.fill(Recti(102, 140, 116 * std::min(mStep, mLength) / mLength, 4), GREEN);
					for (int k = 0; k < 2; ++k)
					{
						const int x = (k == 0) ? 62 : 258;
						const int down = roundToInt(mValues[k] * 22.0f);
						const bool isNext = (k == mCursor && mDone < 0.0f);
						drawBox(canvas, x - 42, 196, 84, 12, rgb(0x704018));
						for (int i = 0; i < 5; ++i)
							drawBox(canvas, x - 36 + (i & 1) * 3, 190 - i * (34 - down) / 5, 72 - (i & 1) * 6, 8, rgb(0x8850a0));
						drawBox(canvas, x - 42, 146 + down, 84, 12, isNext ? GOLD : rgb(0x906030));
						drawArrow(canvas, x, 126 + down + (isNext ? (int)(std::fabs(std::sin(mTime * 8.0f)) * 4.0f) : 0), 2, 9, isNext ? WHITE : rgb(0x605078));
					}
					break;
				}

				case Work::WIPE:
				{
					canvas.drawDisc(160.0f, 126.0f, 82.0f, rgb(0x201008), 120);
					canvas.drawDisc(160.0f, 122.0f, 80.0f, rgb(0xb8c4e0));
					canvas.drawDisc(160.0f, 122.0f, 77.0f, rgb(0xf4f8ff));
					canvas.drawDisc(160.0f, 122.0f, 56.0f, rgb(0xd8e0f4));
					canvas.drawDisc(160.0f, 123.0f, 54.0f, rgb(0xf0f4ff));
					for (int k = 0; k < mLength; ++k)
					{
						if (mValues[k] <= 0.0f)
							continue;
						const int strength = 90 + (int)(mValues[k] * 165.0f);
						const uint32 color = (k % 3 == 0) ? rgb(0xb03818) : (k % 3 == 1) ? rgb(0x805018) : rgb(0x58842c);
						canvas.drawDisc(mSpots[k].x, mSpots[k].y, 9.0f, color, strength);
						canvas.drawDisc(mSpots[k].x + 7.0f, mSpots[k].y + 5.0f, 5.0f, color, strength);
						canvas.drawDisc(mSpots[k].x - 6.0f, mSpots[k].y + 6.0f, 4.0f, color, strength);
					}
					drawBox(canvas, (int)mPosition.x - 18, (int)mPosition.y - 12, 36, 24, rgb(0xffe050));
					canvas.fill(Recti((int)mPosition.x - 17, (int)mPosition.y + 3, 34, 7), rgb(0x30a060));
					for (int k = 0; k < 6; ++k)
						canvas.fill(Recti((int)mPosition.x - 13 + (k * 11) % 28, (int)mPosition.y - 8 + (k * 5) % 9, 2, 2), rgb(0xd0a820));
					break;
				}

				case Work::SORT:
				{
					static const char* const LABELS[3] = { "LAVA", "SAND", "SEA" };
					canvas.fill(Recti(100, 92, 120, 12), rgb(0x303848));
					for (int k = 0; k < 7; ++k)
						canvas.drawDisc((float)(106 + k * 18), 98.0f, 5.0f, rgb(0x788098));
					for (int k = 0; k < 3; ++k)
					{
						const int x = 54 + k * 106;
						drawBox(canvas, x - 42, 142, 84, 66, PARCEL_COLORS[k]);
						canvas.fill(Recti(x - 34, 150, 68, 34), rgb(0x100c18));
						if (mAnimation > 0.0f && k == mCursor)
							canvas.drawPicture(BOX, (float)x, 160.0f + (1.0f - mAnimation) * 24.0f, 1.0f, PARCEL_COLORS[k]);
						canvas.fill(Recti(x - 41, 184, 82, 22), mix(PARCEL_COLORS[k], BLACK, 40));
						canvas.drawLabel(Recti(x - 42, 185, 84, 20), LABELS[k], WHITE);
						drawArrow(canvas, x, 130, (k == 0) ? 3 : (k == 1) ? 2 : 1, 6, rgb(0xc8d0e8));
					}
					if (mStep < mLength)
					{
						if (mStep + 1 < mLength)
							canvas.drawPicture(BOX, 250.0f, 78.0f, 1.0f, PARCEL_COLORS[mOrder[mStep + 1]]);
						canvas.drawPicture(BOX, mPosition.x, mPosition.y, 1.8f, PARCEL_COLORS[mOrder[mStep]]);
					}
					break;
				}

				case Work::MIX:
				{
					const uint32 wanted = getWaterColor(mValues[2], mValues[3]);
					const uint32 own = getWaterColor(mValues[0], mValues[1]);
					drawBox(canvas, 58, 52, 204, 84, rgb(0xd0d8e8));
					canvas.fill(Recti(64, 58, 96, 72), wanted);
					canvas.fill(Recti(160, 58, 96, 72), own);
					for (int k = 0; k < 6; ++k)
						canvas.fill(Recti(68 + (k * 31 + (int)(mTime * 14.0f)) % 80, 64 + k * 11, 10, 1), mix(wanted, WHITE, 120));
					canvas.drawText(global::mOxyfontSmall, Recti(64, 116, 96, 12), "The pool", 5, WHITE);
					canvas.drawText(global::mOxyfontSmall, Recti(160, 116, 96, 12), "Your sample", 5, WHITE);
					for (int row = 0; row < 2; ++row)
					{
						const int y = 152 + row * 30;
						canvas.fill(Recti(58, y - 2, 204, 18), (row == mCursor) ? WHITE : BLACK);
						for (int k = 0; k < 50; ++k)
						{
							const float value = ((float)k + 0.5f) / 50.0f;
							canvas.fill(Recti(60 + k * 4, y, 4, 14), (row == 0) ? getWaterColor(value, 0.5f) : getWaterColor(mValues[0], value));
						}
						const int x = 60 + roundToInt(mValues[row] * 200.0f);
						drawBox(canvas, x - 6, y - 5, 12, 24, (row == mCursor) ? GOLD : rgb(0xb0b8d0));
					}
					break;
				}

				case Work::BOLTS:
				{
					canvas.drawDisc(160.0f, 122.0f, 34.0f, rgb(0x141828));
					canvas.drawDisc(160.0f, 122.0f, 31.0f, rgb(0x586080));
					canvas.drawDisc(160.0f, 122.0f, 20.0f, rgb(0x303850));
					static const uint32 COLORS[4] = { rgb(0xff5040), rgb(0xffd830), rgb(0x40d850), rgb(0x4888ff) };
					for (int k = 0; k < 4; ++k)
					{
						const Vec2f& spot = BOLT_SPOTS[k];
						const bool isLit = (k == mCursor);
						canvas.drawPicture(BUMPER + (isLit ? 1 : 0), spot.x, spot.y, isLit ? 2.1f : 1.9f, isLit ? mix(COLORS[k], WHITE, 60) : mix(COLORS[k], BLACK, 70));
						// Six sides, and each push turns it a bit further
						const float turn = mValues[k] * 0.5f;
						for (int i = 0; i < 6; ++i)
						{
							const float from = turn + (float)i * PI / 3.0f;
							canvas.drawLine(Vec2f(spot.x + std::cos(from) * 13.0f, spot.y + std::sin(from) * 13.0f), Vec2f(spot.x + std::cos(from + PI / 3.0f) * 13.0f, spot.y + std::sin(from + PI / 3.0f) * 13.0f), 4.0f, rgb(0xb8c0d8));
						}
						canvas.drawDisc(spot.x, spot.y, 12.0f, rgb(0x8890b0));
						drawArrow(canvas, (int)spot.x, (int)spot.y, k, 6, isLit ? WHITE : rgb(0x303850));
					}
					break;
				}

				case Work::OIL:
				{
					const uint32 steel = rgb(0x8890b0);
					canvas.drawDisc(160.0f, 140.0f, 56.0f, BLACK);
					for (int k = 0; k < 10; ++k)
					{
						const float angle = mAngle + (float)k * PI * 0.2f;
						canvas.drawLine(Vec2f(160.0f + std::cos(angle) * 44.0f, 140.0f + std::sin(angle) * 44.0f), Vec2f(160.0f + std::cos(angle) * 58.0f, 140.0f + std::sin(angle) * 58.0f), 6.0f, steel);
					}
					canvas.drawDisc(160.0f, 140.0f, 52.0f, steel);
					canvas.drawDisc(158.0f, 138.0f, 47.0f, mix(steel, WHITE, 60));
					canvas.drawDisc(160.0f, 140.0f, 16.0f, rgb(0x303850));
					const float x = 160.0f + std::sin(mAngle) * 35.0f;
					const float y = 140.0f - std::cos(mAngle) * 35.0f;
					const bool isThere = std::fabs(wrap(mAngle)) < 0.38f;
					canvas.drawDisc(x, y, 11.0f, isThere ? GREEN : rgb(0xd04040));
					canvas.drawDisc(x, y, 8.0f, BLACK);
					for (int k = 0; k < mStep; ++k)
						canvas.drawDisc(x + (float)(k * 4 - 4), y + (float)(k & 1) * 3.0f, 3.0f, rgb(0xffd840));
					// The can above it
					drawBox(canvas, 176, 52, 34, 22, rgb(0xd87820));
					canvas.drawLine(Vec2f(178.0f, 58.0f), Vec2f(162.0f, 70.0f), 3.0f, rgb(0xd87820));
					if (mAnimation > 0.0f)
						canvas.drawDisc(160.0f, 74.0f + (1.0f - mAnimation) * 28.0f, 4.0f, rgb(0xffd840));
					break;
				}

				case Work::DIAL:
				{
					drawBox(canvas, 16, 44, 288, 164, rgb(0x586078));
					canvas.drawDisc(116.0f, 126.0f, 72.0f, BLACK);
					canvas.drawDisc(116.0f, 126.0f, 69.0f, rgb(0xc8a030));
					canvas.drawDisc(116.0f, 126.0f, 63.0f, rgb(0x202438));
					for (int k = 0; k < 12; ++k)
					{
						const float angle = mAngle + (float)k * PI / 6.0f - PI * 0.5f;
						const bool isWanted = (mStep < mLength && k == mOrder[mStep]);
						canvas.drawText(global::mOxyfontRegular, Recti((int)(116.0f + std::cos(angle) * 50.0f) - 12, (int)(126.0f + std::sin(angle) * 50.0f) - 9, 24, 18), std::to_string(k), 5, isWanted ? GOLD : WHITE);
					}
					canvas.drawDisc(116.0f, 126.0f, 34.0f, rgb(0x9098b0));
					canvas.drawDisc(114.0f, 124.0f, 29.0f, rgb(0xb8c0d8));
					canvas.drawLine(Vec2f(116.0f - std::sin(-mAngle) * 26.0f, 126.0f - std::cos(-mAngle) * 26.0f), Vec2f(116.0f + std::sin(-mAngle) * 26.0f, 126.0f + std::cos(-mAngle) * 26.0f), 5.0f, rgb(0x505870));
					drawArrow(canvas, 116, 55, 2, 9, RED);
					for (int k = 0; k < mLength; ++k)
					{
						const bool isOpen = (k < mStep);
						drawBox(canvas, 226, 62 + k * 46, 58, 38, isOpen ? rgb(0x287838) : (k == mStep) ? rgb(0x383c60) : rgb(0x24283c));
						canvas.drawLabel(Recti(226, 62 + k * 46, 58, 38), std::to_string(mOrder[k]), isOpen ? GREEN : (k == mStep) ? GOLD : GRAY);
						if (k == mStep && mValues[0] > 0.0f)
							canvas.fill(Recti(229, 94 + k * 46, (int)(std::min(mValues[0] / 0.4f, 1.0f) * 52.0f), 3), GREEN);
					}
					break;
				}

				default:
				{
					for (int k = 0; k < 4; ++k)
						canvas.drawPicture(FLAME + ((int)(mTime * 14.0f) + k) % 5, 64.0f + (float)((k >> 1) * 164 + (k & 1) * 28), 196.0f, 2.0f);
					canvas.drawDisc(160.0f, 126.0f, 82.0f, BLACK);
					canvas.drawDisc(160.0f, 124.0f, 80.0f, rgb(0x586078));
					canvas.drawDisc(160.0f, 124.0f, 70.0f, rgb(0xd83808));
					canvas.drawDisc(160.0f, 124.0f, 56.0f, rgb(0xf86810));
					// It swirls after the spoon
					for (int k = 0; k < 9; ++k)
					{
						const float angle = mTimer * 0.8f + (float)k * 2.4f;
						const float distance = 14.0f + (float)((k * 17) % 46);
						canvas.drawDisc(160.0f + std::cos(angle) * distance, 124.0f + std::sin(angle) * distance, 4.0f + (float)(k % 3) * 2.0f, (k & 1) ? rgb(0xffd840) : rgb(0xff9820));
					}
					const float reach = 42.0f;
					const float x = 160.0f + std::cos(mAngle) * reach;
					const float y = 124.0f + std::sin(mAngle) * reach;
					canvas.drawLine(Vec2f(x, y), Vec2f(x + 34.0f, y - 62.0f), 5.5f, BLACK);
					canvas.drawLine(Vec2f(x, y), Vec2f(x + 34.0f, y - 62.0f), 4.0f, rgb(0xb0b8d0));
					canvas.drawDisc(x, y, 11.0f, rgb(0x701800), 160);
					const int percent = std::min((int)(std::fabs(mTimer) * 100.0f / (PI * 10.0f)), 100);
					canvas.fill(Recti(270, 60, 18, 130), BLACK);
					canvas.fill(Recti(273, 187 - percent * 124 / 100, 12, percent * 124 / 100), GREEN);
					static const int NEXT[4] = { 0, 1, 2, 3 };
					drawBox(canvas, 20, 104, 34, 34, rgb(0x383c60));
					drawArrow(canvas, 37, 121, NEXT[mCursor], 9, GOLD);
					break;
				}
			}
		}
	}
}

#endif
