/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: little pictures for the Chaos Challenge's modifiers (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSChaosIcons.h"
#include "sonic3air/data/N3DSFestival.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/helper/FileHelper.h"


namespace n3ds
{
	namespace chaosicons
	{
		namespace
		{
			using chaos::Modifier;

			// The data folder is the official one that players copy themselves, so there can't be any new image files in it: these are cut
			// out of the achievement and secret pictures (64 x 48) and some of the game's sprites
			#define ACHIEVEMENT(name)	L"data/images/achievements/" name L".png"
			#define SECRET(name)		L"data/images/secrets/" name L".png"

			struct Icon
			{
				DrawerTexture mTexture;
				bool mMade = false;
			};
			Icon gIcons[(size_t)Modifier::_NUM];

			struct Pixel { int r, g, b; };

			inline Pixel fromABGR(uint32 color)  { return Pixel { (int)(color & 0xff), (int)((color >> 8) & 0xff), (int)((color >> 16) & 0xff) }; }
			inline uint32 toABGR(int r, int g, int b)
			{
				return 0xff000000 | ((uint32)clamp(b, 0, 255) << 16) | ((uint32)clamp(g, 0, 255) << 8) | (uint32)clamp(r, 0, 255);
			}

			// Copies a part of an image file over the icon, leaving out see-through pixels
			void copyPart(Bitmap& icon, const wchar_t* filename, const Recti& part, int px, int py, bool flipX = false, bool flipY = false)
			{
				Bitmap image;
				if (!FileHelper::loadBitmap(image, filename, false))
					return;
				for (int y = 0; y < part.height; ++y)
				{
					for (int x = 0; x < part.width; ++x)
					{
						const int sx = part.x + (flipX ? (part.width - 1 - x) : x);
						const int sy = part.y + (flipY ? (part.height - 1 - y) : y);
						const int dx = px + x;
						const int dy = py + y;
						if (sx < 0 || sy < 0 || sx >= image.getWidth() || sy >= image.getHeight() || dx < 0 || dy < 0 || dx >= WIDTH || dy >= HEIGHT)
							continue;
						const uint32 color = image.getPixel(sx, sy);
						if ((color >> 24) >= 0x80)
							icon.setPixel(dx, dy, color | 0xff000000);
					}
				}
			}

			inline void crop(Bitmap& icon, const wchar_t* filename, int x, int y, bool flipY = false)
			{
				copyPart(icon, filename, Recti(x, y, WIDTH, HEIGHT), 0, 0, false, flipY);
			}

			template<typename FUNC>
			void changePixels(Bitmap& icon, FUNC func)
			{
				for (int y = 0; y < HEIGHT; ++y)
					for (int x = 0; x < WIDTH; ++x)
						icon.setPixel(x, y, func(x, y, fromABGR(icon.getPixel(x, y))));
			}

			void make(Bitmap& icon, Modifier modifier)
			{
				icon.create(WIDTH, HEIGHT, 0xff302020);
				switch (modifier)
				{
					case Modifier::MOON_GRAVITY:
					{
						// Rolled up over the moon, among the stars
						crop(icon, SECRET("dropdash"), 14, 1);
						Bitmap ball = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							static const uint8 STARS[7][2] = { { 3, 9 }, { 2, 2 }, { 21, 3 }, { 28, 2 }, { 25, 7 }, { 4, 17 }, { 17, 2 } };
							for (const uint8* star : STARS)
							{
								if (x == star[0] && y == star[1])
									return toABGR(255, 255, 255);
							}
							// The ball at half its size
							const int bx = x * 2 - 20;
							const int by = y * 2 - 20;
							if (bx * bx + by * by <= 11 * 11 && y * 2 + 0 < HEIGHT + 8)
							{
								const Pixel pixel = fromABGR(ball.getPixel(clamp(17 + bx, 0, WIDTH - 1), clamp(12 + by, 0, HEIGHT - 1)));
								return toABGR(pixel.r, pixel.g, pixel.b);
							}
							const int moon = (x - 25) * (x - 25) + (y - 25) * (y - 25);
							if (moon < 15 * 15)
							{
								const bool crater = ((x - 23) * (x - 23) + (y - 15) * (y - 15) <= 4) || ((x - 29) * (x - 29) + (y - 20) * (y - 20) <= 6) || ((x - 18) * (x - 18) + (y - 21) * (y - 21) <= 2);
								return (crater || moon > 13 * 13) ? toABGR(155, 160, 190) : toABGR(205, 210, 230);
							}
							return toABGR(8, 10, 32);
						});
						break;
					}

					case Modifier::TURBO:
						crop(icon, SECRET("gamespeed"), 16, 6);
						break;

					case Modifier::ICE:
						crop(icon, ACHIEVEMENT("snowboarding"), 18, 0);
						break;

					case Modifier::WIND:
						// A squirrel, carried off
						crop(icon, ACHIEVEMENT("animals"), 28, 8);
						for (int x = 0; x < 9; ++x)
							icon.setPixel(x, 3, toABGR(200, 225, 255));
						for (int x = 22; x < 31; ++x)
							icon.setPixel(x, 12, toABGR(200, 225, 255));
						for (int x = 3; x < 15; ++x)
							icon.setPixel(x, 20, toABGR(200, 225, 255));
						break;

					case Modifier::HICCUPS:
						crop(icon, ACHIEVEMENT("hyperform"), 24, 4);
						break;

					case Modifier::ONE_HIT:
						crop(icon, ACHIEVEMENT("electrocution"), 18, 12);
						break;

					case Modifier::EGG_ROBOS:
						icon.create(WIDTH, HEIGHT, toABGR(12, 20, 60));
						copyPart(icon, L"data/sprites/objects/eggrobo_fbz.png", Recti(32, 0, 32, 16), -14, 2);
						copyPart(icon, L"data/sprites/objects/eggrobo_fbz.png", Recti(32, 0, 32, 16), 14, 2);
						copyPart(icon, L"data/sprites/objects/eggrobo_fbz.png", Recti(64, 0, 32, 16), 0, 8);
						break;

					case Modifier::SHADOW:
						// Sonic, but gray, with the rest in his red
						crop(icon, SECRET("superpeelout"), 18, 4);
						changePixels(icon, [](int, int, Pixel pixel)
						{
							const int gray = (pixel.r * 3 + pixel.g * 6 + pixel.b) / 10;
							if (pixel.b > pixel.r + 25 && pixel.b > pixel.g + 10 && pixel.g <= 150)
								return toABGR(gray * 9 / 10 + 14, gray * 9 / 10 + 14, gray + 15);
							if (pixel.r > 140 && pixel.g > 140)
								return toABGR(255, 60, 40);
							return toABGR(20 + gray * 55 / 100, gray * 6 / 100, gray * 8 / 100);
						});
						break;

					case Modifier::RING_TIMER:
						crop(icon, ACHIEVEMENT("rings"), 10, 2);
						break;

					case Modifier::ROBOTNIK:
						crop(icon, ACHIEVEMENT("monitors"), 32, 9);
						break;

					case Modifier::UPSIDE_DOWN:
						crop(icon, SECRET("superpeelout"), 16, 2, true);
						break;

					case Modifier::MIRROR_WORLD:
						// Half a Tails, twice
						copyPart(icon, ACHIEVEMENT("staydry"), Recti(2, 8, WIDTH / 2, HEIGHT), 0, 0);
						copyPart(icon, ACHIEVEMENT("staydry"), Recti(2, 8, WIDTH / 2, HEIGHT), WIDTH / 2, 0, true);
						break;

					case Modifier::MIRROR_CONTROLS:
						// The two arrow keys, in each other's place
						icon.create(WIDTH, HEIGHT, toABGR(150, 30, 30));
						copyPart(icon, L"data/sprites/input/input_icons.png", Recti(208, 32, 16, 16), 0, 4);
						copyPart(icon, L"data/sprites/input/input_icons.png", Recti(192, 32, 16, 16), 16, 4);
						break;

					case Modifier::DISCO:
						// His pose for a high score is just right for it, with the lights on behind him
						crop(icon, ACHIEVEMENT("score"), 24, 8);
						changePixels(icon, [](int x, int y, Pixel pixel)
						{
							const int brightest = std::max(pixel.r, std::max(pixel.g, pixel.b));
							const bool behind = (y < 4) || (x > 16 && brightest < 75) || (x > 20 && pixel.g > pixel.b + 5 && pixel.g > pixel.r) || (x > 24 && brightest < 170);
							if (!behind)
								return toABGR(pixel.r, pixel.g, pixel.b);
							static const uint8 LIGHTS[5][3] = { { 255, 60, 170 }, { 255, 210, 40 }, { 60, 230, 110 }, { 50, 190, 255 }, { 180, 80, 255 } };
							const uint8* light = LIGHTS[(x / 4 + y / 4 * 2) % 5];
							return toABGR(light[0], light[1], light[2]);
						});
						break;

					case Modifier::LIGHTS_OUT:
						// Like the act itself will look
						crop(icon, SECRET("superpeelout"), 16, 2);
						changePixels(icon, [](int x, int y, Pixel pixel)
						{
							const int distance = (x - 16) * (x - 16) + (y - 12) * (y - 12);
							const int light = (distance < 72) ? 100 : (distance < 110) ? 35 : 10;
							return toABGR(pixel.r * light / 100, pixel.g * light / 100, pixel.b * light / 100);
						});
						break;

					case Modifier::MECHA_HUNT:
						// The metal one, on a red alert
						crop(icon, ACHIEVEMENT("decoys"), 16, 0);
						changePixels(icon, [](int, int, Pixel pixel)
						{
							if (pixel.b > 180 && pixel.r < 100 && pixel.g > 60)
								return toABGR(150, 20, 24);
							return toABGR(pixel.r, pixel.g, pixel.b);
						});
						break;

					case Modifier::EVIL_TWINS:
					{
						// A gray one and a violet one
						crop(icon, SECRET("superpeelout"), 18, 4);
						Bitmap sonic = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							const bool second = (x >= WIDTH / 2);
							const Pixel pixel = fromABGR(sonic.getPixel((x % (WIDTH / 2)) + 8, y));
							const int gray = (pixel.r * 3 + pixel.g * 6 + pixel.b) / 10;
							if (pixel.b > pixel.r + 25 && pixel.b > pixel.g + 10 && pixel.g <= 150)
								return second ? toABGR(gray + 40, gray / 2 + 10, gray + 90) : toABGR(gray + 14, gray + 14, gray + 20);
							if (pixel.r > 140 && pixel.g > 140)
								return toABGR(255, 60, 40);
							return second ? toABGR(20 + gray * 35 / 100, 4, 20 + gray * 45 / 100) : toABGR(20 + gray * 50 / 100, gray * 6 / 100, 6);
						});
						break;
					}

					case Modifier::DEATH_RAY:
						// Straight down, and somebody running
						crop(icon, SECRET("superpeelout"), 16, 2);
						changePixels(icon, [](int x, int y, Pixel pixel)
						{
							const int distance = std::abs(x * 2 - 13) / 2;
							const int splash = std::max(0, y - 17) * 2;
							if (distance <= 2 + splash / 3)
								return toABGR(255, 255, 235);
							if (distance <= 4 + splash / 2)
								return toABGR(255, 120, 90);
							if (distance <= 6 + splash / 2)
								return toABGR(215, 20, 20);
							return toABGR(35 + pixel.r * 55 / 100, pixel.g * 28 / 100, pixel.b * 38 / 100);
						});
						break;

					case Modifier::METEORS:
					{
						// A ball on fire
						crop(icon, SECRET("dropdash"), 14, 1);
						Bitmap ball = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							const auto inBall = [&](int cx, int cy, int radius, Pixel& pixel)
							{
								const int bx = (x - cx) * 11 / radius;
								const int by = (y - cy) * 11 / radius;
								if (bx * bx + by * by > 11 * 11)
									return false;
								pixel = fromABGR(ball.getPixel(clamp(17 + bx, 0, WIDTH - 1), clamp(12 + by, 0, HEIGHT - 1)));
								return true;
							};
							Pixel pixel;
							if (inBall(10, 15, 7, pixel) || inBall(25, 18, 4, pixel))
								return toABGR(110 + pixel.b * 60 / 100, pixel.b * 45 / 100, pixel.r / 4);
							// The tails, up to the right
							const int along = (x - 10) + (15 - y);
							const int aside = std::abs((x - 10) - (15 - y));
							if (along > 0 && aside < 9 - along / 4)
								return toABGR(255, std::max(210 - along * 6 - aside * 8, 30), 30);
							const int along2 = (x - 25) + (18 - y);
							const int aside2 = std::abs((x - 25) - (18 - y));
							if (along2 > 0 && along2 < 18 && aside2 < 5 - along2 / 4)
								return toABGR(255, 150 - along2 * 6, 20);
							return toABGR(46 + y * 3, 6, 12);
						});
						break;
					}

					case Modifier::GHOSTS:
					{
						// Two of them, one peeking
						static const char* const GHOST[11] = { "...#####...", "..#######..", ".#########.", ".#..###..#.", "##o.###o.##", "##..###..##", "###########", "####...####", "###########", "##.###.####", "#...#...##." };
						changePixels(icon, [](int x, int y, Pixel)
						{
							const auto look = [](int gx, int gy) -> char
							{
								return (gx >= 0 && gx < 11 && gy >= 0 && gy < 11) ? GHOST[gy][gx] : ' ';
							};
							const char front = look(x - 4, y - 7);
							const char back = look(x - 19, y - 3);
							if (front == '#')
								return toABGR(235, 240, 255);
							if (front == 'o')
								return toABGR(255, 40, 40);
							if (front == '.' && y >= 10 && y <= 14)
								return toABGR(20, 10, 40);
							if (back == '#')
								return toABGR(120, 120, 175);
							if (back == 'o')
								return toABGR(200, 30, 60);
							return toABGR(30 + y, 12, 52 + y * 2);
						});
						break;
					}

					case Modifier::QUAKES:
						// A crack through the ground
						crop(icon, SECRET("dropdash"), 14, 23);
						changePixels(icon, [&](int x, int y, Pixel)
						{
							const int zigzag = 15 + ((y / 3) % 2 == 0 ? (y % 3) * 2 - 2 : 2 - (y % 3) * 2);
							const int ground = 8 + ((x < zigzag) ? x / 9 : 3 - x / 14);
							const int gap = std::max(1, (HEIGHT - y) / 6);
							if (y < ground)
								return toABGR(92 + y * 9, 22 + y * 5, 24);
							if (std::abs(x - zigzag) <= gap)
								return (y > 15) ? toABGR(255, 90 + (y - 15) * 12, 20) : toABGR(28, 6, 8);
							if (y < ground + 3)
								return toABGR(110, 190, 60);
							return ((x / 5 + y / 4) & 1) ? toABGR(150, 92, 48) : toABGR(118, 68, 36);
						});
						break;

					case Modifier::GLITCH:
					{
						// Torn into strips, the colors apart
						crop(icon, SECRET("superpeelout"), 16, 2);
						Bitmap picture = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							static const int8 SHIFTS[8] = { 0, 6, -4, 1, -8, 3, 9, -3 };
							const int shift = SHIFTS[(y / 3) & 7];
							const auto at = [&](int px)  { return fromABGR(picture.getPixel((px + WIDTH * 2) % WIDTH, y)); };
							return toABGR(at(x + shift + 2).r, at(x + shift).g, at(x + shift - 2).b);
						});
						break;
					}

					case Modifier::RING_TAX:
						// His face, and what he's after
						crop(icon, ACHIEVEMENT("rings"), 10, 2);
						changePixels(icon, [](int, int, Pixel pixel)
						{
							return (pixel.r > 150 && pixel.g > 110) ? toABGR(pixel.r, pixel.g, pixel.b) : toABGR(60 + pixel.r / 3, pixel.g / 5, pixel.b / 5);
						});
						copyPart(icon, L"data/sprites/objects/monitors.bmp", Recti(80, 48, 16, 16), 8, 4);
						break;

					case Modifier::SANTA:
					case Modifier::FIREWORKS:
					case Modifier::HEARTS:
					case Modifier::EGG_HUNT:
					case Modifier::BIRTHDAY:
					case Modifier::TRICK_OR_TREAT:
						festival::paintIcon(icon.getData(), WIDTH, HEIGHT, modifier);
						break;

					default:
						break;
				}
			}

			#undef ACHIEVEMENT
			#undef SECRET

			DrawerTexture& getTexture(Modifier modifier)
			{
				Icon& icon = gIcons[(size_t)modifier];
				if (!icon.mMade)
				{
					icon.mMade = true;
					make(icon.mTexture.accessBitmap(), modifier);
					icon.mTexture.bitmapUpdated();
				}
				return icon.mTexture;
			}
		}

		void preload(const chaos::Daily& daily)
		{
			for (int k = 0; k < daily.mNumModifiers; ++k)
				getTexture(daily.mModifiers[k]);
		}

		void draw(Drawer& drawer, Modifier modifier, int x, int y, float alpha, float brightness)
		{
			if (modifier >= Modifier::_NUM)
				return;
			const Color frameColor(34.0f / 255.0f, 34.0f / 255.0f, 34.0f / 255.0f, alpha);		// Like the frames of A.I.R.'s achievements
			drawer.drawRect(Recti(x - 2, y - 2, WIDTH + 4, 2), frameColor);
			drawer.drawRect(Recti(x - 2, y + HEIGHT, WIDTH + 4, 2), frameColor);
			drawer.drawRect(Recti(x - 2, y, 2, HEIGHT), frameColor);
			drawer.drawRect(Recti(x + WIDTH, y, 2, HEIGHT), frameColor);
			drawer.drawRect(Recti(x, y, WIDTH, HEIGHT), getTexture(modifier), Color(brightness, brightness, brightness, alpha));
		}

		void drawRobotnik(Drawer& drawer, int x, int y, float alpha)
		{
			static Icon icon;
			if (!icon.mMade)
			{
				icon.mMade = true;
				Bitmap& bitmap = icon.mTexture.accessBitmap();
				bitmap.create(WIDTH, HEIGHT, 0);
				copyPart(bitmap, L"data/sprites/objects/monitors.bmp", Recti(80, 48, 16, 16), 0, 0);
				icon.mTexture.bitmapUpdated();
			}
			drawer.drawRect(Recti(x, y, WIDTH, HEIGHT), icon.mTexture, Color(1.0f, 1.0f, 1.0f, alpha));
		}

		Color getColor(Modifier modifier, float alpha, float brightness)
		{
			static const float COLORS[chaos::NUM_KINDS + 1][3] = { { 0.5f, 0.95f, 1.0f }, { 1.0f, 0.55f, 0.45f }, { 0.75f, 1.0f, 0.5f }, { 1.0f, 0.42f, 0.2f } };
			if ((int)modifier >= chaos::FIRST_HOLIDAY)
				return Color(1.0f * brightness, 0.88f * brightness, 0.35f * brightness, alpha);
			const float* color = COLORS[clamp((int)modifier / chaos::MODIFIERS_PER_KIND, 0, chaos::NUM_KINDS)];		// The last one is Doom
			return Color(color[0] * brightness, color[1] * brightness, color[2] * brightness, alpha);
		}
	}
}

#endif
