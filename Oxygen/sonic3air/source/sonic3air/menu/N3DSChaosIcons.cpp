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
#include "sonic3air/data/N3DSBossGuests.h"
#include "sonic3air/data/N3DSChaosToys.h"
#include "sonic3air/data/N3DSFestival.h"
#include "sonic3air/data/N3DSSlotMachine.h"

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

					case Modifier::RUBBER_SOLES:
					{
						// A ball, and its way so far: hop, hop, hop
						crop(icon, SECRET("dropdash"), 14, 1);
						Bitmap ball = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							const int bx = (x - 23) * 11 / 7;
							const int by = (y - 8) * 11 / 7;
							if (bx * bx + by * by <= 11 * 11)
							{
								const Pixel pixel = fromABGR(ball.getPixel(clamp(17 + bx, 0, WIDTH - 1), clamp(12 + by, 0, HEIGHT - 1)));
								return toABGR(pixel.r, pixel.g, pixel.b);
							}
							if (y >= 20)
								return (y == 20) ? toABGR(255, 190, 220) : ((x + y) % 8 < 4) ? toABGR(225, 60, 130) : toABGR(180, 40, 110);
							const float t = (float)(x % 11) / 11.0f;
							const int hop = 19 - roundToInt((x < 11 ? 7.0f : 13.0f) * 4.0f * t * (1.0f - t));
							if (x < 22 && std::abs(y - hop) <= 1 && (x & 1) == 0)
								return toABGR(255, 255, 255);
							return toABGR(50 + y * 3, 110 + y * 5, 205 + y);
						});
						break;
					}

					case Modifier::SUGAR_RUSH:
						// A lollipop
						changePixels(icon, [](int x, int y, Pixel)
						{
							const float dx = (float)x - 15.5f;
							const float dy = (float)y - 9.5f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							if (distance < 9.2f)
							{
								if (distance > 8.2f)
									return toABGR(120, 20, 70);
								if ((x == 11 || x == 12) && (y == 5 || y == 6))
									return toABGR(255, 255, 255);
								const float turn = std::atan2(dy, dx) / 6.2831853f + distance * 0.17f;
								return ((int)std::floor(turn * 3.0f + 30.0f) % 3 == 0) ? toABGR(255, 245, 250) : ((int)std::floor(turn * 3.0f + 30.0f) % 3 == 1) ? toABGR(255, 80, 150) : toABGR(255, 200, 60);
							}
							if (y > 17 && (x == 15 || x == 16))
								return toABGR(245, 245, 245);
							return ((x / 4 + y / 4) & 1) ? toABGR(70, 190, 200) : toABGR(60, 170, 190);
						});
						break;

					case Modifier::FLAPPY:
						// A ball with little wings, over the clouds
						crop(icon, SECRET("dropdash"), 14, 1);
						{
							Bitmap ball = icon;
							changePixels(icon, [&](int x, int y, Pixel)
							{
								const int bx = (x - 16) * 11 / 7;
								const int by = (y - 12) * 11 / 7;
								if (bx * bx + by * by <= 11 * 11)
								{
									const Pixel pixel = fromABGR(ball.getPixel(clamp(17 + bx, 0, WIDTH - 1), clamp(12 + by, 0, HEIGHT - 1)));
									return toABGR(pixel.r, pixel.g, pixel.b);
								}
								const int side = std::abs(x * 2 - 32) / 2 - 6;		// Away from the ball
								if (side >= 0 && side < 9)
								{
									const int top = 10 - side + ((side > 5) ? (side - 5) * 2 : 0);
									const int bottom = 13 - side / 3 + ((side % 3 == 1) ? 1 : 0);
									if (y >= top && y <= bottom)
										return (y == bottom) ? toABGR(150, 170, 215) : toABGR(255, 255, 255);
								}
								const int cloud = 21 - ((x * 5 / 8) % 7 < 4 ? 2 : 0);
								return (y >= cloud) ? toABGR(235, 245, 255) : toABGR(70 + y * 4, 150 + y * 3, 240);
							});
						}
						break;

					case Modifier::CANNONBALL:
						// Heavy, fast, and a trail of fire
						changePixels(icon, [](int x, int y, Pixel)
						{
							const float dx = (float)x - 21.5f;
							const float dy = (float)y - 11.5f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							if (distance < 7.6f)
							{
								const float light = clamp(0.55f - (dx + dy) * 0.07f, 0.0f, 1.0f);
								if ((x == 18 || x == 19) && (y == 8 || y == 9))
									return toABGR(235, 240, 255);
								return toABGR(24 + (int)(light * 80.0f), 26 + (int)(light * 84.0f), 40 + (int)(light * 100.0f));
							}
							if (dx < 0.0f)
							{
								const float width = 7.5f + dx * 0.24f + std::sin((float)x * 1.1f + dy * 0.6f) * 1.4f;
								const float inside = 1.0f - std::fabs(dy) / std::max(width, 0.1f);
								if (inside > 0.55f && x > 6)
									return toABGR(255, 240, 130);
								if (inside > 0.3f)
									return toABGR(255, 165, 40);
								if (inside > 0.0f)
									return toABGR(225, 60, 25);
							}
							return toABGR(60, 34 + y, 60 + y * 2);
						});
						break;

					case Modifier::SMOKE_POLES:
						// The pole, its head and a cloud
						changePixels(icon, [](int x, int y, Pixel)
						{
							static const uint8 PUFFS[5][3] = { { 6, 15, 5 }, { 13, 16, 5 }, { 9, 11, 5 }, { 3, 19, 4 }, { 15, 20, 4 } };		// Center, radius
							for (const uint8* puff : PUFFS)
							{
								const int dx = x - puff[0];
								const int dy = y - puff[1];
								if (dx * dx + dy * dy <= puff[2] * puff[2])
									return (dy > 1 && dx * dx + dy * dy > (puff[2] - 2) * (puff[2] - 2)) ? toABGR(250, 165, 245) : toABGR(255, 250, 255);
							}
							const int px = x - 20;
							if (px >= 0 && px < 8 && y >= 12)
							{
								static const uint8 SHINE[8] = { 110, 170, 225, 255, 235, 185, 140, 95 };
								return toABGR(SHINE[px] * 85 / 100, SHINE[px] * 85 / 100, SHINE[px]);
							}
							if (y >= 10 && y < 12 && px >= -2 && px < 10)
								return (px & 2) ? toABGR(255, 230, 60) : toABGR(235, 50, 30);
							if (y >= 3 && y < 10 && px >= 0 && px < 8 && (px + (9 - y)) > 1)
								return (y < 5) ? toABGR(240, 60, 190) : (y == 6 && px < 4) ? toABGR(20, 20, 30) : toABGR(205, 205, 225);
							return toABGR(80 + y * 5, 18 + y * 2, 24);
						});
						break;

					case Modifier::HIGH_STAKES:
						// Three in a row
						changePixels(icon, [](int x, int y, Pixel)
						{
							if (y < 2 || y >= HEIGHT - 2)
								return toABGR(240, 200, 60);
							const int column = x % 11;
							if (x >= 32 || column == 10)
								return toABGR(120, 70, 20);
							uint32 color = 0;
							// Each at a bit more than half its size, by the columns that are there
							if (y >= 4 && y < 20 && slotmachine::getSevenPixel(3 + column * 13 / 10, 1 + (y - 4), color))
								return color;
							const int edge = std::min(y - 2, HEIGHT - 3 - y);
							return (edge < 3) ? toABGR(170 + edge * 25, 165 + edge * 25, 160 + edge * 25) : toABGR(250, 246, 236);
						});
						break;

					case Modifier::TIMBER:
					case Modifier::BOWLING:
					case Modifier::HEAT_ARMS:
						// The bosses themselves, on a bit of where they come from: the forest, the lanes, the lava
						changePixels(icon, [&](int x, int y, Pixel)
						{
							if (modifier == Modifier::TIMBER)
								return ((x + y / 6) % 9 < 3) ? toABGR(54, 34, 26) : toABGR(24, 60 + y * 2, 52);
							if (modifier == Modifier::BOWLING)
								return (y < 15) ? toABGR(40 + y * 3, 34 + y * 2, 92 + y * 2) : ((x * 2 + y) % 14 < 2) ? toABGR(150, 92, 40) : toABGR(205, 140, 70);
							return toABGR(70 + y * 6, 12 + y * 3, 20);
						});
						bossguests::paintIcon((bossguests::Kind)((int)modifier - (int)Modifier::TIMBER), false, icon);
						break;

					case Modifier::BAD_COMPANY:
						changePixels(icon, [](int x, int y, Pixel)
						{
							return ((x + y) % 10 < 5) ? toABGR(130, 14, 18) : toABGR(88, 6, 14);
						});
						bossguests::paintIcon(bossguests::Kind::HEAT_ARMS, true, icon);
						break;

					case Modifier::BUMPERS:
						icon.create(WIDTH, HEIGHT, toABGR(20, 14, 60));
						for (int k = 0; k < 9; ++k)
							icon.setPixel((k * 11 + 3) % WIDTH, (k * 7 + 2) % HEIGHT, toABGR(250, 220, 110));
						chaostoys::paintBumper(icon.getData(), WIDTH, HEIGHT, 11, 14, 9.5f);
						chaostoys::paintBumper(icon.getData(), WIDTH, HEIGHT, 26, 7, 5.5f);
						break;

					case Modifier::HOT_FLOOR:
						// Flames out of the ground
						changePixels(icon, [](int x, int y, Pixel)
						{
							if (y >= 19)
								return ((x * 5 + y * 3) % 11 < 3) ? toABGR(255, 190, 40) : toABGR(120, 24, 16);
							static const uint8 FLAMES[5][3] = { { 4, 9, 5 }, { 10, 15, 6 }, { 17, 11, 6 }, { 23, 17, 6 }, { 29, 10, 5 } };		// Center, height, half its width
							float hottest = 0.0f;
							for (const uint8* flame : FLAMES)
							{
								const float up = (float)(19 - y) / (float)flame[1];
								if (up <= 1.0f)
									hottest = std::max(hottest, 1.0f - std::fabs((float)x - (float)flame[0]) / ((float)flame[2] * std::sqrt(1.0f - up) + 0.01f) * 0.8f - up * 0.2f);
							}
							if (hottest > 0.65f)
								return toABGR(255, 240, 120);
							if (hottest > 0.4f)
								return toABGR(255, 160, 30);
							if (hottest > 0.12f)
								return toABGR(225, 60, 20);
							return toABGR(50 + y * 4, 12, 24);
						});
						break;

					case Modifier::SEASICK:
					{
						// All wavy, and a bit green around the nose
						crop(icon, SECRET("superpeelout"), 16, 2);
						Bitmap picture = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							const int shift = roundToInt(std::sin((float)y * 0.55f) * 3.0f) + (12 - y) / 4;
							const Pixel pixel = fromABGR(picture.getPixel(clamp(x + shift, 0, WIDTH - 1), y));
							return toABGR(pixel.r * 70 / 100, 35 + pixel.g * 85 / 100, pixel.b * 70 / 100);
						});
						break;
					}

					case Modifier::ROULETTE:
						// The wheel, and its pointer at the top
						changePixels(icon, [](int x, int y, Pixel)
						{
							const float dx = (float)x - 15.5f;
							const float dy = (float)y - 13.0f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							if (y < 6 && std::abs(x * 2 - 31) <= (5 - y) * 2)
								return toABGR(255, 255, 255);
							if (distance < 2.2f || (distance > 9.0f && distance < 10.6f))
								return toABGR(255, 215, 80);
							if (distance <= 9.0f)
							{
								static const uint8 SECTORS[8][3] = { { 235, 50, 60 }, { 255, 170, 40 }, { 250, 235, 70 }, { 70, 200, 80 }, { 50, 190, 220 }, { 60, 90, 230 }, { 160, 70, 220 }, { 240, 90, 180 } };
								const uint8* sector = SECTORS[(int)std::floor(std::atan2(dy, dx) / 0.7853982f + 8.0f) & 7];
								return toABGR(sector[0], sector[1], sector[2]);
							}
							return toABGR(24, 70 + y, 44);
						});
						break;

					case Modifier::TOO_CLOSE:
					{
						// Right into the face
						crop(icon, SECRET("title_sk"), 2, 4);
						Bitmap picture = icon;
						changePixels(icon, [&](int x, int y, Pixel)
						{
							const bool corner = (x < 7 || x >= WIDTH - 7) && (y < 6 || y >= HEIGHT - 6);
							if (corner && (x == 1 || x == WIDTH - 2 || y == 1 || y == HEIGHT - 2) && x > 0 && y > 0 && x < WIDTH - 1 && y < HEIGHT - 1)
								return toABGR(255, 255, 255);		// Like in a viewfinder
							const Pixel pixel = fromABGR(picture.getPixel(4 + x / 2, 3 + y / 2));
							return toABGR(pixel.r, pixel.g, pixel.b);
						});
						break;
					}

					case Modifier::JUST_ROBOTNIK:
					{
						// See-through, over the lights of Carnival Night
						changePixels(icon, [](int x, int y, Pixel)
						{
							if ((x + y * 2) % 9 == 0 && y % 4 == 1)
								return (x % 2) ? toABGR(255, 210, 70) : toABGR(255, 90, 170);
							return ((x / 4 + y / 4) & 1) ? toABGR(46, 30, 110) : toABGR(34, 20, 86);
						});
						Bitmap background = icon;
						copyPart(icon, L"data/sprites/objects/monitors.bmp", Recti(80, 48, 16, 16), 8, 4);
						changePixels(icon, [&](int x, int y, Pixel pixel)
						{
							const Pixel behind = fromABGR(background.getPixel(x, y));
							return toABGR((pixel.r * 7 + behind.r * 3) / 10, (pixel.g * 7 + behind.g * 3) / 10, (pixel.b * 7 + behind.b * 3) / 10);
						});
						break;
					}

					case Modifier::FACE_CAM:
					{
						// On a screen with lines, on air
						changePixels(icon, [](int x, int y, Pixel)  { return toABGR(20 + (x + y) / 3, 16, 46 + y); });
						copyPart(icon, L"data/sprites/objects/monitors.bmp", Recti(80, 48, 16, 16), 8, 5);
						changePixels(icon, [](int x, int y, Pixel pixel)
						{
							const int dx = x - 27;
							const int dy = y - 4;
							if (dx * dx + dy * dy <= 5)
								return toABGR(255, 40, 40);
							const int light = (y & 1) ? 78 : 100;
							return toABGR(pixel.r * light / 100, pixel.g * light / 100, pixel.b * light / 100);
						});
						break;
					}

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
			const float* color = COLORS[chaos::getKind(modifier)];		// The last one is Doom
			return Color(color[0] * brightness, color[1] * brightness, color[2] * brightness, alpha);
		}
	}
}

#endif
