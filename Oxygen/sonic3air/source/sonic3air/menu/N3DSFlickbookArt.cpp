/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the emojis and small pictures of FLICKBOOK, painted in code
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSFlickbookArt.h"
#include "oxygen/platform/3ds/N3DSFlickbook.h"

#include <algorithm>
#include <cmath>


namespace n3ds
{
	namespace flickbookart
	{
		namespace
		{
			using namespace flickbook;

			const uint32_t NOTHING = 0xffffffff;
			const uint32_t OUTLINE = 0x100818;
			const float LINE = 0.15f;

			// Distances: below 0 is inside. All pictures go from -1 to 1, and y goes down
			float circle(float x, float y, float cx, float cy, float r)		{ return std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r; }
			float ellipse(float x, float y, float cx, float cy, float a, float b)
			{
				const float dx = (x - cx) / a;
				const float dy = (y - cy) / b;
				return (std::sqrt(dx * dx + dy * dy) - 1.0f) * std::min(a, b);
			}
			float box(float x, float y, float cx, float cy, float w, float h, float round = 0.0f)
			{
				const float dx = std::abs(x - cx) - w + round;
				const float dy = std::abs(y - cy) - h + round;
				return std::sqrt(std::max(dx, 0.0f) * std::max(dx, 0.0f) + std::max(dy, 0.0f) * std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - round;
			}
			float line(float x, float y, float ax, float ay, float bx, float by, float r)
			{
				const float vx = bx - ax;
				const float vy = by - ay;
				const float t = std::max(0.0f, std::min(((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy), 1.0f));
				return circle(x, y, ax + vx * t, ay + vy * t, r);
			}
			// Corners one after the other
			float polygon(float x, float y, const float (*points)[2], int count)
			{
				float distance = 100.0f;
				bool isInside = false;
				for (int k = 0, before = count - 1; k < count; before = k++)
				{
					const float* a = points[k];
					const float* b = points[before];
					distance = std::min(distance, line(x, y, a[0], a[1], b[0], b[1], 0.0f));
					if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0])
						isInside = !isInside;
				}
				return isInside ? -distance : distance;
			}
			float star(float x, float y, float cx, float cy, float outer, float inner, int spikes)
			{
				float points[16][2];
				for (int k = 0; k < spikes * 2; ++k)
				{
					const float angle = 3.14159265f * ((float)k / (float)spikes - 0.5f);
					const float r = (k & 1) ? inner : outer;
					points[k][0] = cx + std::cos(angle) * r;
					points[k][1] = cy + std::sin(angle) * r;
				}
				return polygon(x, y, points, spikes * 2);
			}

			// Light in hard steps, from the upper left
			uint32_t shade(float x, float y, uint32_t light, uint32_t middle, uint32_t dark, float bend = 0.0f)
			{
				const float value = x * 0.5f + y * 0.85f + bend;
				return (value < -0.42f) ? light : (value < 0.42f) ? middle : dark;
			}

			uint32_t shadeFace(int emoji, float x, float y)
			{
				const float d = circle(x, y, 0.0f, 0.0f, 0.92f);
				if (d > 0.0f)
					return NOTHING;
				if (d > -LINE)
					return OUTLINE;
				const uint32_t brown = 0x482008;
				const float side = std::abs(x);
				uint32_t skin = shade(x, y, 0xfcf080, 0xfccc20, 0xe88c00);
				switch (emoji)
				{
					case LAUGH:
						if (line(side, y, 0.24f, -0.18f, 0.38f, -0.32f, 0.075f) < 0.0f || line(side, y, 0.38f, -0.32f, 0.52f, -0.18f, 0.075f) < 0.0f)
							return brown;
						if (y > 0.08f && ellipse(x, y, 0.0f, 0.08f, 0.52f, 0.52f) < 0.0f)
							return (y < 0.2f) ? 0xfcfcfc : (circle(x, y, 0.0f, 0.62f, 0.26f) < 0.0f) ? 0xfc6070 : 0x782020;
						if (ellipse(side, y, 0.66f, 0.12f, 0.15f, 0.22f) < 0.0f)
							return 0x58b8fc;
						return skin;
					case SMILE:
						if (ellipse(side, y, 0.32f, -0.18f, 0.12f, 0.2f) < 0.0f)
							return (circle(side, y, 0.28f, -0.26f, 0.06f) < 0.0f) ? 0xfcfcfc : brown;
						if (y > 0.2f && std::abs(circle(x, y, 0.0f, 0.02f, 0.5f)) < 0.07f)
							return brown;
						if (circle(side, y, 0.58f, 0.18f, 0.13f) < 0.0f)
							return 0xfc8858;
						return skin;
					case LOVE:
					{
						const float hx = (side - 0.36f) / 0.27f;
						const float hy = (y + 0.18f) / 0.27f;
						if (hx * hx + (hy + 0.15f - std::sqrt(std::abs(hx)) * 0.72f) * (hy + 0.15f - std::sqrt(std::abs(hx)) * 0.72f) < 0.95f)
							return (hx < -0.2f && hy < -0.2f) ? 0xfc90a0 : 0xe81838;
						if (y > 0.26f && ellipse(x, y, 0.0f, 0.26f, 0.36f, 0.36f) < 0.0f)
							return 0x782020;
						return skin;
					}
					case COOL:
						if (box(x, y, 0.0f, -0.3f, 0.75f, 0.07f) < 0.0f)
							return 0x181828;
						if (box(side, y, 0.36f, -0.14f, 0.28f, 0.2f, 0.1f) < 0.0f)
							return (x - y > 0.36f * ((x < 0.0f) ? -1.0f : 1.0f) + 0.02f && x - y < 0.36f * ((x < 0.0f) ? -1.0f : 1.0f) + 0.2f) ? 0x7898c8 : 0x181828;
						if (line(x, y, -0.2f, 0.42f, 0.34f, 0.32f, 0.07f) < 0.0f)
							return brown;
						return skin;
					case CRY:
						if (line(side, y, 0.2f, -0.34f, 0.5f, -0.24f, 0.05f) < 0.0f)
							return brown;
						if (ellipse(side, y, 0.34f, -0.06f, 0.1f, 0.14f) < 0.0f)
							return brown;
						if (box(side, y, 0.4f, 0.4f, 0.12f, 0.42f, 0.1f) < 0.0f)
							return (side < 0.36f) ? 0xb8e8fc : 0x3898f0;
						if (y < 0.46f && std::abs(circle(x, y, 0.0f, 0.56f, 0.2f)) < 0.06f)
							return brown;
						return skin;
					case ANGRY:
						skin = shade(x, y, 0xfc9868, 0xf04820, 0xb01808);
						if (line(side, y, 0.12f, -0.16f, 0.52f, -0.4f, 0.075f) < 0.0f)
							return 0x300808;
						if (circle(side, y, 0.32f, -0.06f, 0.13f) < 0.0f)
							return 0x300808;
						if (box(x, y, 0.0f, 0.42f, 0.36f, 0.14f, 0.06f) < 0.0f)
							return (std::abs(std::fmod(x + 1.0f, 0.24f) - 0.12f) > 0.09f || std::abs(y - 0.42f) < 0.03f) ? 0x300808 : 0xfcfcfc;
						return skin;
					case SHOCK:
						if (circle(side, y, 0.34f, -0.2f, 0.22f) < 0.0f)
							return (circle(side, y, 0.34f, -0.2f, 0.08f) < 0.0f) ? brown : 0xfcfcfc;
						if (ellipse(x, y, 0.0f, 0.42f, 0.18f, 0.26f) < 0.0f)
							return 0x782020;
						return skin;
					case SLEEP:
						if (y > -0.1f && std::abs(circle(side, y, 0.34f, -0.12f, 0.17f)) < 0.055f)
							return brown;
						if (ellipse(x, y, -0.05f, 0.4f, 0.13f, 0.1f) < 0.0f)
							return 0x782020;
						return skin;
				}
				return skin;
			}

			// A shape with a line around it
			template<typename SHAPE>
			uint32_t outlined(float x, float y, SHAPE shape, uint32_t fill, float line = LINE)
			{
				const float d = shape(x, y);
				return (d > 0.0f) ? NOTHING : (d > -line) ? OUTLINE : fill;
			}

			uint32_t shadeThing(int emoji, float x, float y)
			{
				switch (emoji)
				{
					case HEART:
						return outlined(x, y, [](float px, float py)
						{
							const float side = std::abs(px);
							static const float TIP[4][2] = { { -0.02f, -0.45f }, { 0.86f, -0.12f }, { 0.0f, 0.9f }, { -0.2f, 0.0f } };
							return std::min(circle(side, py, 0.43f, -0.32f, 0.49f), polygon(side, py, TIP, 4));
						}, (circle(x, y, -0.44f, -0.42f, 0.16f) < 0.0f) ? 0xfcfcfc : shade(x, y, 0xfc7088, 0xec1c38, 0xa00828));

					case STAR:
						return outlined(x, y, [](float px, float py)  { return star(px, py, 0.0f, 0.08f, 1.04f, 0.54f, 5); }, shade(x, y, 0xfcf8a0, 0xfcd010, 0xe07800), 0.08f);

					case FIRE:
					{
						const auto flame = [](float px, float py)
						{
							static const float P[11][2] = { { 0.02f, -0.96f }, { 0.34f, -0.5f }, { 0.42f, -0.2f }, { 0.6f, -0.42f }, { 0.74f, 0.2f }, { 0.52f, 0.76f }, { 0.0f, 0.94f }, { -0.52f, 0.76f }, { -0.74f, 0.2f }, { -0.5f, -0.3f }, { -0.3f, -0.12f } };
							return polygon(px, py, P, 11);
						};
						static const float INNER[6][2] = { { 0.0f, -0.22f }, { 0.34f, 0.3f }, { 0.24f, 0.7f }, { 0.0f, 0.78f }, { -0.24f, 0.7f }, { -0.34f, 0.3f } };
						const float inner = polygon(x, y, INNER, 6);
						return outlined(x, y, flame, (inner < -0.14f) ? 0xfcfcb0 : (inner < 0.0f) ? 0xfcd020 : (x > 0.36f || y > 0.72f) ? 0xc82800 : 0xfc6010);
					}

					case SNOW:
					{
						const float r = std::sqrt(x * x + y * y);
						const float angle = std::atan2(y, x);
						const float part = 3.14159265f / 3.0f;
						const float bent = std::abs(angle - part * std::floor(angle / part + 0.5f));
						const float ax = r * std::cos(bent);
						const float ay = r * std::sin(bent);
						const float d = std::min(line(ax, ay, 0.0f, 0.0f, 0.82f, 0.0f, 0.1f), line(ax, ay, 0.44f, 0.0f, 0.68f, 0.24f, 0.085f));
						return (d < 0.0f) ? ((r < 0.34f) ? 0xfcfcfc : 0xa0e0fc) : (d < 0.09f) ? 0x1848a8 : NOTHING;
					}

					case RING:
					{
						const float r = std::sqrt(x * x + y * y);
						if (r > 0.92f || r < 0.36f)
							return NOTHING;
						if (r > 0.92f - LINE || r < 0.36f + 0.1f)
							return 0x502800;
						return (x * 0.6f + y < -0.5f) ? 0xfcfcfc : (r > 0.64f) ? shade(x, y, 0xfcf870, 0xfcc800, 0xd07800) : shade(-x, -y, 0xfcf870, 0xfcc800, 0xc06000);
					}

					case EMERALD:
					{
						const auto gem = [](float px, float py)
						{
							static const float P[6][2] = { { -0.48f, -0.7f }, { 0.48f, -0.7f }, { 0.94f, -0.2f }, { 0.0f, 0.88f }, { -0.94f, -0.2f }, { -0.94f, -0.2f } };
							return polygon(px, py, P, 6);
						};
						uint32_t color = 0;
						if (y < -0.2f)
							color = (std::abs(x) < 0.3f + (y + 0.7f) * 0.3f) ? 0x98fcb0 : (x < 0.0f) ? 0x48e878 : 0x18b050;
						else
							color = (std::abs(x) < 0.44f * (0.88f - y) / 1.08f) ? 0x40e070 : (x < 0.0f) ? 0x20b858 : 0x087838;
						if (std::abs(y + 0.2f) < 0.045f)
							color = 0xd0fcd8;
						return outlined(x, y, gem, color);
					}

					case CHILI_DOG:
					{
						// Along the diagonal
						const float u = (x - y) * 0.7071f;
						const float v = (x + y) * 0.7071f;
						const float bun = box(u, v, 0.0f, 0.06f, 0.82f, 0.5f, 0.42f);
						const float sausage = box(u, v, 0.0f, -0.04f, 1.0f, 0.24f, 0.24f);
						const float d = std::min(bun, sausage);
						if (d > 0.0f)
							return NOTHING;
						if (d > -0.12f)
							return OUTLINE;
						const float wave = std::sin(u * 11.0f) * 0.09f - 0.04f;
						if (std::abs(v - wave) < 0.055f && std::abs(u) < 0.72f)
							return 0xfce030;
						if (sausage < 0.0f)
							return (v < -0.12f) ? 0xf07848 : 0xb83018;
						return (v < -0.1f) ? 0xfcd890 : (v < 0.34f) ? 0xe8a048 : 0xb86820;
					}

					case GARLIC_BULB:
					{
						const auto bulb = [](float px, float py)  { return std::min(ellipse(px, py, 0.0f, 0.32f, 0.78f, 0.6f), std::min(line(px, py, 0.0f, 0.0f, 0.0f, -0.55f, 0.24f), line(px, py, 0.0f, -0.55f, 0.16f, -0.8f, 0.17f))); };
						const bool isLine = (std::abs(ellipse(x, y, 0.0f, 0.3f, 0.36f, 0.62f)) < 0.045f && y > -0.2f);
						return outlined(x, y, bulb, isLine ? 0xb090b8 : (y < -0.45f) ? 0x88c050 : shade(x, y - 0.25f, 0xfcfcfc, 0xf0e4ec, 0xc0a0c8));
					}

					case HAMMER:
					{
						const float u = (x + y) * 0.7071f;
						const float v = (y - x) * 0.7071f;		// Along the handle
						const float handle = box(u, v, 0.0f, 0.3f, 0.15f, 0.76f, 0.08f);
						const float head = box(u, v, 0.0f, -0.42f, 0.8f, 0.42f, 0.1f);
						if (head < 0.0f)
							return (head > -0.13f) ? OUTLINE : (std::abs(u) > 0.42f) ? 0xfcd020 : (v < -0.5f) ? 0xfc8078 : (v < -0.26f) ? 0xe82828 : 0xa01020;
						return (handle > 0.0f) ? NOTHING : (handle > -0.09f) ? OUTLINE : 0xfcd890;
					}

					case EGG:
					{
						const float white = std::min(ellipse(x, y, -0.06f, 0.1f, 0.88f, 0.66f), std::min(circle(x, y, 0.42f, -0.22f, 0.46f), circle(x, y, -0.4f, -0.2f, 0.42f)));
						if (white > 0.0f)
							return NOTHING;
						if (white > -LINE * 0.9f)
							return OUTLINE;
						const float yolk = circle(x, y, 0.0f, 0.0f, 0.36f);
						if (yolk < 0.0f)
							return (circle(x, y, -0.12f, -0.12f, 0.1f) < 0.0f) ? 0xfcfcc0 : (y > 0.14f) ? 0xe88000 : 0xfcb818;
						return (y > 0.42f) ? 0xc8d4e8 : 0xfcfcfc;
					}

					case MUSTACHE:
					{
						// His
						const float side = std::abs(x);
						static const float P[9][2] = { { -0.05f, -0.42f }, { 0.34f, -0.5f }, { 0.7f, -0.28f }, { 0.98f, -0.4f }, { 0.94f, 0.08f }, { 0.72f, 0.42f }, { 0.44f, 0.5f }, { 0.16f, 0.2f }, { -0.05f, 0.14f } };
						const float d = polygon(side, y, P, 9);
						if (d > 0.0f && !(side < 0.1f && y > -0.42f && y < 0.14f))
							return NOTHING;
						if (d > -0.11f && side > 0.1f)
							return OUTLINE;
						return (y < -0.2f + side * 0.2f) ? 0xfc9850 : (y < 0.12f + side * 0.1f) ? 0xe05c18 : 0xa03808;
					}

					case SKULL:
					{
						const auto skull = [](float px, float py)  { return std::min(ellipse(px, py, 0.0f, -0.16f, 0.82f, 0.74f), box(px, py, 0.0f, 0.55f, 0.42f, 0.36f, 0.08f)); };
						const float side = std::abs(x);
						if (ellipse(side, y, 0.34f, -0.08f, 0.22f, 0.25f) < 0.0f)
							return OUTLINE;
						if (y > 0.14f && y < 0.34f && side < (y - 0.14f) * 0.6f)
							return OUTLINE;
						if (y > 0.5f && y < 0.8f && (side < 0.04f || std::abs(side - 0.2f) < 0.04f))
							return OUTLINE;
						return outlined(x, y, skull, shade(x, y, 0xfcfcfc, 0xe4e8f4, 0xa8b0cc));
					}

					case SPARK:
					{
						// Eight thin rays, and a warm middle
						const float r = std::sqrt(x * x + y * y);
						const float angle = std::atan2(y, x);
						const float part = 3.14159265f / 4.0f;
						const float sector = std::floor(angle / part + 0.5f);
						const float bent = angle - part * sector;
						const float ax = r * std::cos(bent);
						const float ay = r * std::abs(std::sin(bent));
						const bool isLong = (((int)sector % 2) == 0);
						const float length = isLong ? 0.96f : 0.66f;
						const float d = ay - 0.17f * (1.0f - ax / length);
						if (ax > length || d > 0.06f)
							return NOTHING;
						return (r < 0.22f) ? 0xfffff0 : (d > 0.0f) ? 0x903808 : (r < 0.45f) ? 0xfcc878 : 0xe88848;
					}

					case FLICKY:
					{
						// A small blue bird, from the side
						const auto body = [](float px, float py)
						{
							static const float TAIL[3][2] = { { -0.3f, 0.2f }, { -0.98f, -0.06f }, { -0.8f, 0.5f } };
							return std::min(std::min(circle(px, py, 0.22f, -0.3f, 0.48f), ellipse(px, py, -0.02f, 0.28f, 0.64f, 0.5f)), polygon(px, py, TAIL, 3));
						};
						static const float BEAK[3][2] = { { 0.58f, -0.42f }, { 1.0f, -0.18f }, { 0.56f, -0.06f } };
						const float beak = polygon(x, y, BEAK, 3);
						if (beak < 0.0f)
							return (beak > -0.06f) ? OUTLINE : 0xfcb020;
						if (circle(x, y, 0.36f, -0.36f, 0.16f) < 0.0f)
							return (circle(x, y, 0.42f, -0.36f, 0.08f) < 0.0f) ? OUTLINE : 0xfcfcfc;
						if (y > 0.74f && y < 0.98f && (std::abs(x + 0.1f) < 0.05f || std::abs(x - 0.18f) < 0.05f))
							return 0xe07800;
						const float wing = ellipse(x, y, -0.16f, 0.24f, 0.32f, 0.2f);
						return outlined(x, y, body, (wing < 0.0f && wing > -0.06f) ? 0x0838a0 : (wing < 0.0f) ? 0x2078e8 : (ellipse(x, y, 0.2f, 0.42f, 0.36f, 0.3f) < 0.0f) ? 0xf0f4fc : shade(x, y, 0x90d0fc, 0x3898fc, 0x1858c8));
					}

					case BOLT:
						return outlined(x, y, [](float px, float py)
						{
							static const float P[7][2] = { { 0.08f, -1.0f }, { -0.72f, 0.2f }, { -0.16f, 0.2f }, { -0.42f, 1.0f }, { 0.74f, -0.26f }, { 0.18f, -0.26f }, { 0.62f, -1.0f } };
							return polygon(px, py, P, 7);
						}, shade(x, y, 0xfcfcb8, 0xfce020, 0xf0a000), 0.07f);

					case NOTE:
						return outlined(x, y, [](float px, float py)
						{
							const float heads = std::min(ellipse(px, py, -0.52f, 0.6f, 0.44f, 0.36f), ellipse(px, py, 0.48f, 0.44f, 0.44f, 0.36f));
							const float stems = std::min(box(px, py, -0.24f, 0.0f, 0.16f, 0.66f), box(px, py, 0.76f, -0.16f, 0.16f, 0.66f));
							static const float BAR[4][2] = { { -0.4f, -0.76f }, { 0.92f, -0.98f }, { 0.92f, -0.42f }, { -0.4f, -0.2f } };
							return std::min(heads, std::min(stems, polygon(px, py, BAR, 4)));
						}, shade(x, y, 0xfca8f0, 0xe850d0, 0xb830b8), 0.08f);
				}
				return NOTHING;
			}

			uint32_t shadeSign(int sign, float x, float y, uint32_t color)
			{
				const uint32_t white = 0xfcfcfc;
				switch (sign)
				{
					case THUMB_DOWN:
						y = -y;
						// Fall through
					case THUMB_UP:
					{
						const float thumb = line(x, y, 0.1f, -0.02f, 0.02f, -0.66f, 0.21f);
						const float hand = box(x, y, 0.24f, 0.3f, 0.56f, 0.44f, 0.18f);
						const float cuff = box(x, y, -0.66f, 0.3f, 0.2f, 0.46f, 0.04f);
						const float d = std::min(std::min(thumb, hand), cuff);
						const bool gap = std::abs(x + 0.4f) < 0.05f || (x > 0.34f && x < 0.8f && (std::abs(y - 0.15f) < 0.04f || std::abs(y - 0.44f) < 0.04f));
						return (d > 0.13f) ? NOTHING : (d > 0.0f || gap) ? OUTLINE : color;
					}
					case BUBBLE:
					{
						static const float TIP[3][2] = { { -0.5f, 0.3f }, { -0.62f, 0.86f }, { 0.0f, 0.4f } };
						const float d = std::min(box(x, y, 0.0f, -0.12f, 0.84f, 0.56f, 0.3f), polygon(x, y, TIP, 3));
						if (std::abs(y + 0.12f) < 0.12f && (std::abs(x) < 0.12f || std::abs(std::abs(x) - 0.42f) < 0.12f))
							return OUTLINE;
						return (d > 0.12f) ? NOTHING : (d > 0.0f) ? OUTLINE : color;
					}
					case ENVELOPE:
					{
						const float d = box(x, y, 0.0f, 0.04f, 0.88f, 0.6f, 0.08f);
						const float flap = std::abs(y - 0.18f + std::abs(x) * 0.78f);
						return (d > 0.12f) ? NOTHING : (d > 0.0f || (flap < 0.08f && y < 0.2f)) ? OUTLINE : (y < 0.14f - std::abs(x) * 0.78f) ? white : color;
					}
					case PEN:
					{
						const float u = (x - y) * 0.7071f;
						const float v = (x + y) * 0.7071f;
						const float shaft = box(u, v, 0.22f, 0.0f, 0.72f, 0.24f, 0.04f);
						static const float TIP[3][2] = { { -0.46f, -0.25f }, { -1.02f, 0.0f }, { -0.46f, 0.25f } };
						const float tip = polygon(u, v, TIP, 3);
						const float d = std::min(shaft, tip);
						return (d > 0.12f) ? NOTHING : (d > 0.0f) ? OUTLINE : (tip < 0.0f) ? ((u < -0.78f) ? OUTLINE : 0xfcd8a0) : (u > 0.66f) ? 0xfc8098 : (v < -0.06f) ? white : color;
					}
					case FEED:
					{
						for (int k = 0; k < 3; ++k)
						{
							const float cy = -0.6f + (float)k * 0.6f;
							const float d = std::min(circle(x, y, -0.66f, cy, 0.19f), box(x, y, 0.28f, cy, 0.62f, 0.15f, 0.08f));
							if (d < 0.1f)
								return (d > 0.0f) ? OUTLINE : (x < -0.4f) ? white : color;
						}
						return NOTHING;
					}
					case PERSON:
					{
						const float d = std::min(circle(x, y, 0.0f, -0.42f, 0.42f), (y > 0.12f) ? std::max(ellipse(x, y, 0.0f, 0.9f, 0.8f, 0.76f), y - 0.88f) : 1.0f);
						return (d > 0.1f) ? NOTHING : (d > 0.0f) ? OUTLINE : (y < 0.02f) ? white : color;
					}
					case DICE:
					{
						const float d = box(x, y, 0.0f, 0.0f, 0.8f, 0.8f, 0.22f);
						const float side = std::abs(x);
						const float height = std::abs(y);
						const bool isDot = (circle(side, height, 0.42f, 0.42f, 0.16f) < 0.0f || circle(x, y, 0.0f, 0.0f, 0.16f) < 0.0f);
						return (d > 0.12f) ? NOTHING : (d > 0.0f || isDot) ? OUTLINE : (y > 0.55f) ? 0xb8c0d8 : white;
					}
					case FRAME:
					{
						// A photo
						const float d = box(x, y, 0.0f, 0.0f, 0.88f, 0.72f, 0.06f);
						if (d > 0.12f)
							return NOTHING;
						if (d > 0.0f)
							return OUTLINE;
						if (d > -0.14f)
							return white;
						if (circle(x, y, 0.38f, -0.26f, 0.16f) < 0.0f)
							return 0xfce040;
						return (y > 0.5f - std::max(0.0f, 0.62f - std::abs(x + 0.24f) * 1.3f) || y > 0.44f - std::max(0.0f, 0.3f - std::abs(x - 0.4f))) ? 0x30a050 : 0x68c0fc;
					}
				}
				return NOTHING;
			}
		}


		void paint(uint32_t* outPixels, int size, int what, uint32_t color)
		{
			const int SAMPLES = 5;
			for (int py = 0; py < size; ++py)
			{
				for (int px = 0; px < size; ++px)
				{
					uint32_t sums[3] = { 0, 0, 0 };
					uint32_t count = 0;
					for (int k = 0; k < SAMPLES * SAMPLES; ++k)
					{
						const float x = (((float)px + ((float)(k % SAMPLES) + 0.5f) / (float)SAMPLES) / (float)size) * 2.0f - 1.0f;
						const float y = (((float)py + ((float)(k / SAMPLES) + 0.5f) / (float)SAMPLES) / (float)size) * 2.0f - 1.0f;
						const uint32_t point = (what >= THUMB_UP) ? shadeSign(what, x, y, color) : (what <= SLEEP) ? shadeFace(what, x, y) : shadeThing(what, x, y);
						if (point == NOTHING)
							continue;
						sums[0] += (point >> 16) & 0xff;
						sums[1] += (point >> 8) & 0xff;
						sums[2] += point & 0xff;
						++count;
					}
					uint32_t pixel = 0;
					if (count > 0)
						pixel = ((count * 255 / (SAMPLES * SAMPLES)) << 24) | ((sums[2] / count) << 16) | ((sums[1] / count) << 8) | (sums[0] / count);
					outPixels[py * size + px] = pixel;
				}
			}
		}
	}
}

#endif
