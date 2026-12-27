/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnikland (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSRobotnikland.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Configuration.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace robotnikland
	{
		namespace
		{
			using madeact::Attraction;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// ----- Pictures: the port's own, and Robotnik comes from the player's ROM -----

			// From dark to light: k a b c d e w
			const char* const PEDESTAL[16] =
			{
				".kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk.",
				".keeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeek.",
				".kddddddddddddddddddddddddddddddddddddddddddddddk.",
				".kkkkddddddddddddddddddddddddddddddddddddddddkkkk.",
				".....kcccccccccccccccccccccccccccccccccccccck.....",
				".....kdcdcaaaaaaaaaaaaaaaaaaaaaaaaaaaaaadcdck.....",
				".....kccccakkeeekeeekeekkeeekekekeeekkkacccck.....",
				".....kdcdcakkekkkeekkekekkekkekekekkkkkadcdck.....",
				".....kccccakkekekekkkekekkekkekekkeekkkacccck.....",
				".....kdcdcakkeeekeeekekekeeekeeekeekkkkadcdck.....",
				".....kccccaaaaaaaaaaaaaaaaaaaaaaaaaaaaaacccck.....",
				".....kdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdck.....",
				"kkkkkdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdckkkkk",
				"kddddddddddddddddddddddddddddddddddddddddddddddddk",
				"kdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdck",
				"kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
			};
			const char* const BALL[17] =
			{
				".......kk........",
				".......wsk.......",
				"..kk..kwsk..kk...",
				"..kwskkkkkkkwsk..",
				"...ksgggaaaaask..",
				"....ggwwgaaaak...",
				"...kgwwggaaaaak..",
				"kkkaggggaaaaaakkk",
				"wwssagggaaaaawwss",
				"kssaaaaaaaaaakssk",
				"...kaaaaaaaaaak..",
				"...kaaaaaaaaak...",
				"..kwsaaaaaaakws..",
				"..kskkkaaakkksk..",
				"..kk...kwsk..kk..",
				".......kssk......",
				"........kk......."
			};
			const char* const GLINT[7] = { "...e...", "...e...", "...w...", "eewwwee", "...w...", "...e...", "...e..." };

			enum Picture { GATE_1 = 0, GATE_2, BULB_1, BULB_2, STATUE_FIGURE, STATUE_PEDESTAL, SPIKE_BALL, SPARKLE, _NUM_PICTURES };
			uint64 gKeys[_NUM_PICTURES] = {};
			int gStatueHeight = 68;

			void makeGate(int number, Bitmap& bitmap, Vec2i& origin)
			{
				// The gate of the best place on earth (says one person)
				// The gate of the best place on earth (says one person)
				static const char* const LETTERS[8][7] =
				{
					{ "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#" },		// R
					{ ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." },		// O
					{ "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####." },		// B
					{ "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.." },		// T
					{ "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#" },		// N
					{ "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####" },		// I
					{ "#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#" },		// K
					{ "#....", "#....", "#....", "#....", "#....", "#....", "#####" }		// L
				};
				static const char* const LETTER_A[7] = { ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" };
				static const char* const LETTER_D[7] = { "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." };
				static const int WORD[12] = { 0, 1, 2, 1, 3, 4, 5, 6, 7, 8, 4, 9 };		// ROBOTNIKLAND
				const int WIDTH = 164;
				const int HEIGHT = 124;
				const int BOARD = 30;
				bitmap.create(WIDTH, HEIGHT, 0);
				for (int y = 0; y < HEIGHT; ++y)
				{
					for (int x = 0; x < WIDTH; ++x)
					{
						if (y < BOARD)
						{
							const bool edge = (y < 1 || y >= BOARD - 1 || x < 1 || x >= WIDTH - 1);
							const bool rim = (y < 6 || y >= BOARD - 6 || x < 6 || x >= WIDTH - 6);
							bitmap.setPixel(x, y, edge ? 0xff180810 : rim ? 0xff20a0f0 : 0xff2818b0);
						}
						else if ((x >= 8 && x < 18) || (x >= WIDTH - 18 && x < WIDTH - 8))
						{
							// Striped posts
							const int inside = (x < 20) ? (x - 8) : (x - (WIDTH - 18));
							const bool edge = (inside == 0 || inside == 9);
							bitmap.setPixel(x, y, edge ? 0xff180810 : (((inside + y) / 7) & 1) ? 0xfff0f0f8 : 0xff2828d0);
						}
					}
				}
				for (int k = 0; k < 12; ++k)
				{
					for (int y = 0; y < 14; ++y)
					{
						for (int x = 0; x < 10; ++x)
						{
							const char* row = (WORD[k] == 8) ? LETTER_A[y / 2] : (WORD[k] == 9) ? LETTER_D[y / 2] : LETTERS[WORD[k]][y / 2];
							if (row[x / 2] != '#')
								continue;
							const int left = 11 + k * 12;
							bitmap.setPixel(left + x + 1, 8 + y + 1, 0xff180810);
							bitmap.setPixel(left + x, 8 + y, (y < 6) ? 0xffa0ffff : 0xff20d0ff);
						}
					}
				}
				for (int k = 0; k < 40; ++k)
				{
					// Light bulbs around it take turns
					const int x = (k < 32) ? (3 + (k / 2) * 10) : ((k & 1) ? (WIDTH - 5) : 3);
					const int y = (k < 32) ? ((k & 1) ? (BOARD - 5) : 2) : (6 + ((k - 32) / 2) * 5);
					const bool on = (((k / 2 + (k & 1)) & 1) == number);
					for (int i = 0; i < 9; ++i)
					{
						if (x + i % 3 < WIDTH && y + i / 3 < BOARD)
							bitmap.setPixel(x + i % 3, y + i / 3, on ? 0xfff0ffff : 0xff2060a0);
					}
				}
				origin = Vec2i(WIDTH / 2, HEIGHT);
			}

			void makeBulb(bool isRed, Bitmap& bitmap)
			{
				static const char* const SHAPE[5] = { ".KKK.", "KWCCK", "KCCCK", "KCCDK", ".KKK." };
				bitmap.create(5, 5, 0);
				for (int y = 0; y < 5; ++y)
				{
					for (int x = 0; x < 5; ++x)
					{
						const char pixel = SHAPE[y][x];
						const bool red = isRed;
						if (pixel != '.')
							bitmap.setPixel(x, y, (pixel == 'K') ? 0xff201018 : (pixel == 'W') ? 0xffffffff : (pixel == 'C') ? (red ? 0xff4048f8 : 0xff40e8ff) : (red ? 0xff2020a8 : 0xff1898d8));
					}
				}
			}

			const uint32 GOLD[7] = { 0xff081028, 0xff083070, 0xff0858a8, 0xff1090e0, 0xff28c8f8, 0xff88f0ff, 0xffe8ffff };

			// He's the one from the game's ending, hands on his hips: out of the player's ROM. The arm that points up is new, and then all of it gets
			// dipped in gold
			bool makeStatue(Bitmap& bitmap, Vec2i& origin)
			{
				romsprites::RomSprite sprite;
				sprite.mLoads[0].mType = romsprites::ArtLoad::Type::KOSINSKI_MODULED;
				sprite.mLoads[0].mAddress = 0x163246;
				sprite.mLoads[0].mTarget = 0x6000;
				sprite.mPaletteLine1 = 0x060bca;
				sprite.mParts[0].mMapping = 0x060a14;
				sprite.mParts[0].mAttributes = 0xa300;
				Bitmap source;
				Vec2i middle;
				if (!romsprites::draw(sprite, false, source, &middle))
					return false;

				// Back to the numbers of his colors
				static const uint8 COLORS[16][3] =
				{
					{ 0, 0, 0 }, { 7, 7, 7 }, { 7, 2, 4 }, { 6, 0, 2 }, { 3, 0, 1 }, { 0, 4, 0 }, { 7, 0, 0 }, { 4, 0, 0 },
					{ 7, 5, 0 }, { 7, 4, 0 }, { 7, 5, 4 }, { 5, 3, 2 }, { 6, 6, 7 }, { 5, 5, 6 }, { 3, 3, 4 }, { 1, 1, 1 }
				};
				const uint8 RED = 6, DARK_RED = 7, SKIN = 10, DARK_SKIN = 11, BLACK = 15;
				const int OWN_WIDTH = 38, OWN_HEIGHT = 50;
				const int LEFT = 4, TOP = 18;			// Some room around him
				const int WIDTH = 54, HEIGHT = OWN_HEIGHT + TOP;
				std::vector<uint8> pixels((size_t)(WIDTH * HEIGHT), 0);
				const auto at = [&](int x, int y) -> uint8&  { return pixels[(size_t)((x + LEFT) + (y + TOP) * WIDTH)]; };		// From his upper left corner
				for (int y = 0; y < OWN_HEIGHT; ++y)
				{
					for (int x = 0; x < OWN_WIDTH; ++x)
					{
						const int sourceX = middle.x - 20 + x, sourceY = middle.y - 22 + y;
						if (sourceX < 0 || sourceY < 0 || sourceX >= source.getWidth() || sourceY >= source.getHeight())
							continue;
						const uint32 color = source.getPixel(sourceX, sourceY);
						if ((color >> 24) < 0x80)
							continue;
						int least = 0x7fffffff;
						for (int k = 1; k < 16; ++k)
						{
							int difference = 0;
							for (int c = 0; c < 3; ++c)
								difference += std::abs((int)((color >> (c * 8)) & 0xff) - (int)COLORS[k][c] * 255 / 7);
							if (difference < least)
							{
								least = difference;
								at(x, y) = (uint8)k;
							}
						}
					}
				}

				// One of his arms goes away...
				for (int y = 6; y < 22; ++y)
				{
					const int edge = (y < 11) ? 31 : 32;
					for (int x = (y < 9) ? 33 : 28; x < OWN_WIDTH; ++x)
						at(x, y) = (y == 21 && x < 33) ? BLACK : (x > edge) ? 0 : (x == edge || (x == 31 && y > 15)) ? DARK_RED : RED;
				}
				// ... and points up instead
				struct Limb
				{
					float mFromX, mFromY, mToX, mToY;
					float mFromSize, mToSize;
					uint8 mColor, mShadow;
				};
				const Limb LIMBS[4] =
				{
					{ 30.0f, 11.5f, 37.5f, 6.0f, 3.9f, 3.3f, RED, DARK_RED },
					{ 37.5f, 6.0f, 39.5f, -3.0f, 3.2f, 2.5f, RED, DARK_RED },
					{ 39.8f, -6.2f, 40.4f, -7.2f, 3.2f, 3.0f, SKIN, DARK_SKIN },
					{ 40.8f, -9.0f, 41.8f, -14.0f, 1.3f, 1.15f, SKIN, DARK_SKIN }
				};
				for (const Limb& limb : LIMBS)
				{
					const float dx = limb.mToX - limb.mFromX, dy = limb.mToY - limb.mFromY;
					for (int y = -TOP; y < OWN_HEIGHT; ++y)
					{
						for (int x = -LEFT; x < WIDTH - LEFT; ++x)
						{
							const float px = (float)x + 0.5f - limb.mFromX, py = (float)y + 0.5f - limb.mFromY;
							const float share = saturate((px * dx + py * dy) / (dx * dx + dy * dy));
							const float size = limb.mFromSize + (limb.mToSize - limb.mFromSize) * share;
							const float u = px - dx * share, v = py - dy * share;
							const float distance = std::sqrt(u * u + v * v);
							if (distance < size)
								at(x, y) = (u + v > size * 0.62f || (distance > size - 0.35f && u > 0.0f)) ? limb.mShadow : limb.mColor;
						}
					}
				}
				for (int x = 37; x < 44; ++x)
				{
					if (at(x, -4) != 0)
						at(x, -4) = (x < 40) ? 12 : 13;			// The cuff
				}

				// Gold: how bright each of his colors is, and the light comes from the upper left
				static const float TONES[16] = { 0.0f, 6.2f, 4.0f, 3.0f, 1.0f, 2.0f, 3.3f, 1.3f, 4.9f, 4.4f, 4.4f, 2.9f, 5.6f, 4.6f, 2.8f, 2.1f };
				static const float GRAIN[4] = { -0.165f, 0.055f, 0.165f, -0.055f };
				bitmap.create(WIDTH, HEIGHT, 0);
				for (int y = -TOP; y < OWN_HEIGHT; ++y)
				{
					for (int x = -LEFT; x < WIDTH - LEFT; ++x)
					{
						const uint8 color = at(x, y);
						if (color == 0)
						{
							const bool isEdge = (x > -LEFT && at(x - 1, y) != 0) || (x < WIDTH - LEFT - 1 && at(x + 1, y) != 0) || (y > -TOP && at(x, y - 1) != 0) || (y < OWN_HEIGHT - 1 && at(x, y + 1) != 0);
							if (isEdge)
								bitmap.setPixel(x + LEFT, y + TOP, GOLD[0]);
							continue;
						}
						const bool isArm = (x > 32 && y < 12);
						const float radius = isArm ? 12.0f : 19.0f;
						const float dx = ((float)x - (isArm ? 38.0f : 18.0f)) / radius, dy = ((float)y - (isArm ? 0.0f : 21.0f)) / radius;
						float tone = TONES[color] - (dx * 0.55f + dy * 0.7f) * 1.25f + GRAIN[((x + LEFT) & 1) + ((y + TOP) & 1) * 2];
						if (color == RED || color == 8 || color == 9 || color == BLACK)
							tone += std::max(0.0f, 0.32f - std::sqrt((dx + 0.35f) * (dx + 0.35f) + (dy + 0.42f) * (dy + 0.42f))) * 5.0f;
						bitmap.setPixel(x + LEFT, y + TOP, GOLD[std::max(0, std::min(roundToInt(tone), 6))]);
					}
				}
				origin = Vec2i(LEFT + 15, HEIGHT - 1);
				return true;
			}

			void makePicture(const char* const* rows, int height, bool isGold, Bitmap& bitmap)
			{
				const int width = (int)strlen(rows[0]);
				bitmap.create(width, height, 0);
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						uint32 color = 0;
						switch (rows[y][x])
						{
							case 'k':  color = isGold ? GOLD[0] : 0xff100808;  break;
							case 'a':  color = isGold ? GOLD[1] : 0xff302424;  break;
							case 'b':  color = GOLD[2];  break;
							case 'c':  color = GOLD[3];  break;
							case 'd':  color = GOLD[4];  break;
							case 'e':  color = GOLD[5];  break;
							case 'g':  color = 0xff604c4c;  break;
							case 's':  color = 0xffa89090;  break;
							case 'w':  color = isGold ? GOLD[6] : 0xffffffff;  break;
							default:  break;
						}
						if (color != 0)
							bitmap.setPixel(x, y, color);
					}
				}
			}

			// The player's own statue: the color in its upper left corner is the background, unless it's transparent anyway
			bool loadStatue(Bitmap& bitmap, Vec2i& origin)
			{
				const std::wstring path = Configuration::instance().mAppDataPath + L"statue.png";
				if (!FTX::FileSystem->exists(path))
					return false;
				Bitmap picture;
				const int MOST = 256;
				if (!FileHelper::loadBitmap(picture, path, false) || picture.getWidth() < 8 || picture.getHeight() < 8 || picture.getWidth() > MOST || picture.getHeight() > MOST)
				{
					RMX_LOG_INFO("Robotnikland: statue.png can't be used, it has to be a picture of up to " << MOST << " x " << MOST << " pixels");
					return false;
				}
				const uint32 background = picture.getPixel(0, 0);
				int left = MOST, right = -1, top = MOST, bottom = -1;
				for (int y = 0; y < picture.getHeight(); ++y)
				{
					for (int x = 0; x < picture.getWidth(); ++x)
					{
						const uint32 color = picture.getPixel(x, y);
						if (color == background || (color >> 24) < 0x80)
						{
							picture.setPixel(x, y, 0);
							continue;
						}
						left = std::min(left, x);
						right = std::max(right, x);
						top = std::min(top, y);
						bottom = y;
					}
				}
				if (right - left < 4 || bottom - top < 4 || bottom - top > 150)
					return false;
				bitmap.create(right - left + 1, bottom - top + 1, 0);
				for (int y = 0; y < bitmap.getHeight(); ++y)
				{
					for (int x = 0; x < bitmap.getWidth(); ++x)
						bitmap.setPixel(x, y, picture.getPixel(left + x, top + y));
				}
				origin = Vec2i(bitmap.getWidth() / 2, bitmap.getHeight());
				RMX_LOG_INFO("Robotnikland: the statue is from statue.png, " << bitmap.getWidth() << " x " << bitmap.getHeight());
				return true;
			}

			void prepare()
			{
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				for (int k = 0; k < _NUM_PICTURES; ++k)
				{
					Bitmap bitmap;
					Vec2i origin(-1, -1);
					switch (k)
					{
						case GATE_1:
						case GATE_2:			makeGate(k - GATE_1, bitmap, origin);  break;
						case BULB_1:
						case BULB_2:			makeBulb(k == BULB_2, bitmap);  break;
						case STATUE_PEDESTAL:	makePicture(PEDESTAL, 16, true, bitmap);  origin = Vec2i(25, 16);  break;
						case SPIKE_BALL:		makePicture(BALL, 17, false, bitmap);  break;
						case SPARKLE:			makePicture(GLINT, 7, true, bitmap);  break;
						default:
							if (!loadStatue(bitmap, origin) && !makeStatue(bitmap, origin))
								bitmap.create(1, 1, 0);
							gStatueHeight = bitmap.getHeight();
							break;
					}
					if (origin.x < 0)
						origin = Vec2i(bitmap.getWidth() / 2, bitmap.getHeight() / 2);
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_robotnikland_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					sprite.accessBitmap().swap(bitmap);
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				}
			}

			void drawPicture(int picture, int x, int y, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, float scale = 1.0f)
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], Vec2i(x, y), 0, (scale != 1.0f) ? 0x40 : 0, queue, color, angle, scale);
			}

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			// ----- What's said -----

			std::string gText;
			int gTextTicks = 0;			// Left
			int gTextAge = 0;

			void announce(const char* text, int ticks = 240)
			{
				if (gText != text || gTextTicks == 0)
					gTextAge = 0;
				gText = text;
				gTextTicks = ticks;
			}

			// ----- The statue, and what it's guarded by -----

			const uint8 SFX_ALARM = 0xc7, SFX_CLANG = 0x7d, SFX_LAND = 0x5d, SFX_BOUNCE = 0xb1, SFX_RINGS = 0x33, SFX_REWARD = 0x63;
			const int RAIN_FRAMES = 250;
			const int BALL_EVERY = 13;
			const int REWARD_RINGS = 20;

			struct SpikeBall
			{
				float mX = 0.0f, mY = 0.0f;
				float mSpeedX = 0.0f, mSpeedY = 0.0f;
				bool mHasLanded = false;
			};
			std::vector<SpikeBall> gBalls;
			int gRainTicks = 0;			// Since it was touched, or 0
			int gRainX = 0;				// Which statue it was
			int gShakeTicks = 0;
			bool gWasHit = false;
			bool gIsAway = true;		// The character has to leave first until it can be touched again
			std::set<int> gPaidStatues;
			int gTicks = 0;
			uint32 gDice = 0x1f2e3d4c;

			struct Dancer				// In the parade
			{
				int mTicks = 0;			// Since somebody jumped on his head, or 0
				bool mHasPaid = false;
			};
			std::map<int, Dancer> gDancers;		// By their place in the act
			const int NUM_DANCERS = 5;
			const int DIZZY_FRAMES = 80;

			int roll(int range)
			{
				gDice = gDice * 1664525u + 1013904223u;
				return (int)((gDice >> 12) % (uint32)range);
			}

			void giveRings(int count)
			{
				emu().writeMemory16(0xfffffe20, (uint16)std::min(emu().readMemory16(0xfffffe20) + count, 999));
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// Shows it
				playSound(SFX_RINGS);
			}

			struct Character
			{
				float mX = 0.0f, mY = 0.0f;
				int mSpeedY = 0;
				bool mIsInAir = false;
				bool mIsFine = false;		// Alive, and nothing else has hold of them
			};
			Character getCharacter()
			{
				Character character;
				character.mX = (float)emu().readMemory16(0xffffb010);
				character.mY = (float)emu().readMemory16(0xffffb014);
				character.mSpeedY = (int16)emu().readMemory16(0xffffb01a);
				character.mIsInAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
				character.mIsFine = emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop();
				return character;
			}

			void updateStatue(int x, int ground, const Character& character, bool isSafe)
			{
				if (gRainTicks > 0 && gRainX != x)
					return;
				const float dx = character.mX - (float)x;
				const float dy = character.mY - (float)ground;
				const bool isTouched = (std::fabs(dx) < 30.0f && dy < 0.0f && dy > -(float)std::min(gStatueHeight, 110) - 4.0f);
				if (gRainTicks == 0 && std::fabs(dx) > 90.0f)
					gIsAway = true;
				if (gRainTicks > 0 || !isTouched || !gIsAway || !character.mIsFine)
					return;
				gRainTicks = 1;
				gRainX = x;
				gShakeTicks = 30;
				gWasHit = false;
				gIsAway = false;
				playSound(SFX_CLANG);
				playSound(SFX_ALARM);
				static const char* const TEXTS[4] = { "HANDS OFF! That's solid gold!", "Who touched it?! Now you've done it!", "Fingerprints! On MY statue! Release the spikes!", "You break it, you buy it! And now: some weather." };
				announce(isSafe ? "HANDS OFF! ...the spikes are made of rubber. My lawyer insisted." : TEXTS[roll(4)]);
				RMX_LOG_INFO("Robotnikland: somebody touched the statue at " << x);
			}

			void updateRain(const Character& character, bool isSafe)
			{
				gShakeTicks = std::max(gShakeTicks - 1, 0);
				const int cameraY = (int16)emu().readMemory16(0xffffee84);
				if (gRainTicks > 0)
				{
					++gRainTicks;
					if (gRainTicks > 24 && gRainTicks < RAIN_FRAMES && gRainTicks % BALL_EVERY == 0)
					{
						// Everywhere around, so standing still doesn't help
						SpikeBall ball;
						ball.mX = character.mX + (float)(roll(300) - 150);
						ball.mY = (float)cameraY - 14.0f;
						ball.mSpeedX = (float)(roll(100) - 50) * 0.008f;
						ball.mSpeedY = 0.6f;
						gBalls.push_back(ball);
					}
					if (gRainTicks >= RAIN_FRAMES && gBalls.empty())
					{
						if (!gWasHit && character.mIsFine && !isSafe && gPaidStatues.count(gRainX) == 0)
						{
							gPaidStatues.insert(gRainX);
							giveRings(REWARD_RINGS);
							playSound(SFX_REWARD);
							announce("Not a scratch?! ...On the statue, I mean. Fine, take 20 rings and go.");
						}
						gRainTicks = 0;
					}
				}
				for (SpikeBall& ball : gBalls)
				{
					ball.mSpeedY = std::min(ball.mSpeedY + 0.13f, 5.0f);
					ball.mX += ball.mSpeedX;
					ball.mY += ball.mSpeedY;
					if (!ball.mHasLanded && ball.mSpeedY > 0.0f && robotnikraid::isSolid(roundToInt(ball.mX), roundToInt(ball.mY) + 7))
					{
						// Once, and then it falls out of the picture
						ball.mHasLanded = true;
						ball.mSpeedY = -2.6f;
						ball.mSpeedX = (roll(2) == 0) ? -1.1f : 1.1f;
						if (std::fabs(ball.mX - character.mX) < 220.0f)
							playSound(SFX_LAND);
					}
					if (std::fabs(ball.mX - character.mX) < 15.0f && std::fabs(ball.mY - character.mY) < 23.0f && !ball.mHasLanded && character.mIsFine)
					{
						if (isSafe)
						{
							ball.mHasLanded = true;
							ball.mSpeedY = -3.2f;
							ball.mSpeedX = (ball.mX < character.mX) ? -1.6f : 1.6f;
							playSound(SFX_BOUNCE);
						}
						else if (eggrobos::canCharacterBeHurt())
						{
							gWasHit = true;
							robotnikraid::hurtCharacter(character.mX < ball.mX);
							announce("HO HO HO! Right on the head!");
						}
					}
				}
				gBalls.erase(std::remove_if(gBalls.begin(), gBalls.end(), [&](const SpikeBall& ball)
				{
					return ball.mY > (float)cameraY + 260.0f || std::fabs(ball.mX - character.mX) > 500.0f;
				}), gBalls.end());
			}

			float getDancerUp(int number, const Dancer& dancer)
			{
				if (dancer.mTicks > 0)
					return 0.0f;
				return std::fabs(std::sin((float)gTicks * 0.07f + (float)number * 0.8f)) * 26.0f;
			}

			void updateParade(int x, const Character& character, bool isSafe)
			{
				for (int k = 0; k < NUM_DANCERS; ++k)
				{
					const int dancerX = x - 128 + k * 64;
					Dancer& dancer = gDancers[dancerX];
					if (dancer.mTicks > 0 && ++dancer.mTicks > DIZZY_FRAMES)
						dancer.mTicks = 0;
					const float dy = character.mY - ((float)madezone::getGround(dancerX) - 34.0f - getDancerUp(k, dancer));
					if (dancer.mTicks == 0 && character.mIsFine && character.mIsInAir && character.mSpeedY > 0 && std::fabs(character.mX - (float)dancerX) < 26.0f && dy > -46.0f && dy < -12.0f)
					{
						// He makes a good trampoline
						dancer.mTicks = 1;
						robotnikraid::bounceCharacter();
						playSound(SFX_BOUNCE);
						if (!dancer.mHasPaid && !isSafe)
							giveRings(3);
						dancer.mHasPaid = true;
						static const char* const TEXTS[4] = { "OW! That was my GOOD head!", "Don't jump on the entertainment!", "The parade is for WATCHING!", "Hey! He's paid by the hour!" };
						announce(TEXTS[k & 3], 180);
					}
				}
			}

			// ----- What there is to see -----

			void drawGate(int x, int ground, int cameraX, int cameraY)
			{
				drawPicture(((gTicks / 16) & 1) ? GATE_2 : GATE_1, x - cameraX, ground - cameraY, 0x9a00);
			}

			void drawWheel(int wheelX, int ground, int cameraX, int cameraY)
			{
				// The big wheel, with him in every seat
				const float turn = (float)gTicks * 0.010f;
				const int x = wheelX - cameraX;
				const int y = ground - 70 - cameraY;
				for (int k = 0; k < 24; ++k)
				{
					const float angle = turn + (float)k * 0.2618f;
					const int bulb = (((k + gTicks / 10) & 1) != 0) ? BULB_1 : BULB_2;
					drawPicture(bulb, x + roundToInt(std::cos(angle) * 50.0f), y + roundToInt(std::sin(angle) * 50.0f), 0x9a00);
					if (k % 4 == 0)
					{
						for (int step = 0; step < 4; ++step)
							drawPicture(bulb, x + roundToInt(std::cos(angle) * (float)(7 + step * 11)), y + roundToInt(std::sin(angle) * (float)(7 + step * 11)), 0x9a00, Color(0.8f, 0.8f, 0.9f));
					}
				}
				for (int k = 0; k < 6; ++k)
				{
					const float angle = turn + (float)k * 1.0472f;
					const int seatX = x + roundToInt(std::cos(angle) * 50.0f);
					const int seatY = y + roundToInt(std::sin(angle) * 50.0f) + 12;
					const int laugh = (gTicks + k * 45) % 270;
					if (laugh < robotnikraid::Visitor::LAUGH_FRAMES)
						robotnikraid::Visitor::drawLaughing(laugh, seatX, seatY, (k & 1) != 0, 1.0f, 0.46f);
					else
						robotnikraid::drawRobotnik(0, seatX, seatY, (k & 1) != 0, 1.0f, Vec2f(0.46f, 0.46f));
				}
			}

			void drawStatue(int statueX, int ground, int cameraX, int cameraY)
			{
				const int shake = (gShakeTicks > 0 && gRainX == statueX) ? (((gShakeTicks / 2) & 1) ? 2 : -2) : 0;
				const int x = statueX - cameraX;
				const int y = ground - cameraY;
				drawPicture(STATUE_FIGURE, x + shake, y - 16, 0x9b10);
				drawPicture(STATUE_PEDESTAL, x, y, 0x9b11);
				for (int k = 0; k < 7; ++k)
					drawPicture((((k + gTicks / 10) & 1) != 0) ? BULB_1 : BULB_2, x - 42 + k * 14, y - 2, 0x9b12);
				// Polished every morning
				static const int8 PLACES[4][2] = { { 5, -62 }, { -8, -50 }, { 27, -78 }, { 7, -38 } };
				const int glint = (gTicks / 50) % 4;
				const float size = std::sin((float)(gTicks % 50) / 50.0f * 3.1416f);
				if (size > 0.2f)
					drawPicture(SPARKLE, x + shake + PLACES[glint][0], y + PLACES[glint][1], 0x9b13, Color(1.0f, 1.0f, 1.0f, size), (float)gTicks * 0.05f, size);
			}

			void drawParade(int paradeX, int cameraX, int cameraY)
			{
				for (int k = 0; k < NUM_DANCERS; ++k)
				{
					const int x = paradeX - 128 + k * 64;
					const Dancer& dancer = gDancers[x];
					const Color color = (k == 2) ? Color::WHITE : (k & 1) ? Color(0.75f, 1.0f, 0.75f) : Color(0.75f, 0.85f, 1.0f);
					const bool isDizzy = (dancer.mTicks > 0);
					const float squash = (isDizzy && dancer.mTicks < 16) ? std::sin((float)dancer.mTicks / 16.0f * 3.1416f) * 0.35f : 0.0f;
					const int y = madezone::getGround(x) - 34 - roundToInt(getDancerUp(k, dancer) - squash * 34.0f);
					robotnikraid::drawRobotnik(isDizzy ? 2 : ((gTicks / 12 + k) & 1), x - cameraX, y - cameraY, ((gTicks / 90) & 1) != 0, 1.0f, Vec2f(0.8f + squash * 0.5f, 0.8f - squash), color);
				}
			}

			void drawBalls(int cameraX, int cameraY)
			{
				for (const SpikeBall& ball : gBalls)
					drawPicture(SPIKE_BALL, roundToInt(ball.mX) - cameraX, roundToInt(ball.mY) - cameraY, 0xaf00, Color::WHITE);
			}

			inline bool isVisible(int x, int size, int cameraX)  { return x > cameraX - size && x < cameraX + VideoOut::instance().getScreenWidth() + size; }

			// Of the prank's attractions, the one that's closest: it's always the same few, as the way starts over after a while
			int getPlace(int place, int middle)
			{
				return middle + (((place - middle) % 2048) + 2048 + 1024) % 2048 - 1024;
			}
			const int PARK_GATE = 560, PARK_WHEEL = 1040, PARK_STATUE = 1520, PARK_PARADE = 2000;

			void tick()
			{
				++gTicks;
				++gTextAge;
				gTextTicks = std::max(gTextTicks - 1, 0);
			}
		}

		void restart()
		{
			gBalls.clear();
			gDancers.clear();
			gPaidStatues.clear();
			gRainTicks = 0;
			gShakeTicks = 0;
			gIsAway = true;
			gTextTicks = 0;
		}

		void update(const madeact::Act& act)
		{
			if (act.mAttractions.empty() || (int8)emu().readMemory8(0xfffff711) <= 0)
				return;
			tick();
			prepare();
			const Character character = getCharacter();
			if (emu().readMemory8(0xffffb005) >= 0x06)
				return;
			for (const Attraction& attraction : act.mAttractions)
			{
				const float distance = std::fabs(character.mX - (float)attraction.mX);
				if (distance > 500.0f)
					continue;
				switch (attraction.mKind)
				{
					case Attraction::Kind::GATE:
						if (distance < 30.0f && gTextTicks == 0)
							announce("Welcome to ROBOTNIKLAND! Fun for all of me! Please don't touch the statue.", 300);
						break;
					case Attraction::Kind::WHEEL:
						if (distance < 30.0f && gTextTicks == 0)
							announce(((gTicks / 512) & 1) ? "All rides are closed. For you." : "Guests today: 1. A new record!");
						break;
					case Attraction::Kind::STATUE:
						updateStatue(attraction.mX, madezone::getGround(attraction.mX), character, false);
						break;
					case Attraction::Kind::PARADE:
						updateParade(attraction.mX, character, false);
						break;
				}
			}
			updateRain(character, false);
		}

		void draw(const madeact::Act& act, int cameraX, int cameraY)
		{
			if (act.mAttractions.empty())
				return;
			prepare();
			robotnikraid::prepareRobotnik();
			for (const Attraction& attraction : act.mAttractions)
			{
				if (!isVisible(attraction.mX, 220, cameraX))
					continue;
				const int ground = madezone::getGround(attraction.mX);
				switch (attraction.mKind)
				{
					case Attraction::Kind::GATE:	drawGate(attraction.mX, ground, cameraX, cameraY);  break;
					case Attraction::Kind::WHEEL:	drawWheel(attraction.mX, ground, cameraX, cameraY);  break;
					case Attraction::Kind::STATUE:	drawStatue(attraction.mX, ground, cameraX, cameraY);  break;
					case Attraction::Kind::PARADE:	drawParade(attraction.mX, cameraX, cameraY);  break;
				}
			}
			drawBalls(cameraX, cameraY);
		}

		void updatePark()
		{
			tick();
			prepare();
			const Character character = getCharacter();
			const int middle = (int)character.mX;
			const int statue = getPlace(PARK_STATUE, middle);
			updateStatue(statue, madezone::getGround(statue), character, true);
			updateParade(getPlace(PARK_PARADE, middle), character, true);
			updateRain(character, true);
		}

		void drawPark(int frames, int cameraX, int cameraY)
		{
			if (frames <= 1)
				restart();
			prepare();
			robotnikraid::prepareRobotnik();
			const int middle = cameraX + VideoOut::instance().getScreenWidth() / 2;
			const int gate = getPlace(PARK_GATE, middle), wheel = getPlace(PARK_WHEEL, middle), statue = getPlace(PARK_STATUE, middle), parade = getPlace(PARK_PARADE, middle);
			if (isVisible(gate, 90, cameraX))
				drawGate(gate, madezone::getGround(gate), cameraX, cameraY);
			if (isVisible(wheel, 130, cameraX))
				drawWheel(wheel, madezone::getGround(wheel), cameraX, cameraY);
			if (isVisible(statue, 90, cameraX))
				drawStatue(statue, madezone::getGround(statue), cameraX, cameraY);
			if (isVisible(parade, 200, cameraX))
				drawParade(parade, cameraX, cameraY);
			drawBalls(cameraX, cameraY);
		}

		void prepareStatue()		{ prepare(); }
		void drawStatueAt(int x, int ground, int cameraX, int cameraY)  { ++gTicks; drawStatue(x, ground, cameraX, cameraY); }

		const std::string& getAnnouncement()
		{
			static const std::string NOTHING;
			return (gTextTicks > 0) ? gText : NOTHING;
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			if (!playing || gTextTicks <= 0 || !madezone::isInstalled() || !madeact::isRobotnikland(madezone::getName()))
				return;
			const float in = saturate(std::min((float)gTextAge / 12.0f, (float)gTextTicks / 12.0f));
			const int y = height - roundToInt(in * 26.0f);
			drawer.drawRect(Recti(0, y, width, 26), Color(0.05f, 0.0f, 0.10f, 0.78f));
			drawer.drawRect(Recti(0, y, width, 1), Color(1.0f, 0.8f, 0.2f));
			drawer.printText(global::mOxyfontTiny, Recti(0, y + 3, width, 10), "ROBOTNIKLAND PARK RADIO", 5, Color(1.0f, 0.8f, 0.3f));
			drawer.printText(global::mOxyfontSmall, Recti(0, y + 12, width, 10), gText, 5, Color::WHITE);
		}
	}
}

#endif
