/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the emotes' faces (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if !defined(N3DS_HOST_TEST)
	#include "sonic3air/pch.h"
#endif

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSEmotes.h"

#include <algorithm>
#include <cmath>


namespace n3ds
{
	namespace emotes
	{
		namespace
		{
			enum Emote : uint8_t { HI = 0, NICE, HAHA, OH_NO, GRR, GO };

			struct Rgb { float r, g, b; };
			constexpr Rgb rgb(uint32_t hex)  { return { (float)((hex >> 16) & 0xff), (float)((hex >> 8) & 0xff), (float)(hex & 0xff) }; }

			const Rgb OUTLINE = rgb(0x101028);
			const Rgb WHITE = rgb(0xffffff);
			const Rgb SKIN = rgb(0xffc890);
			const Rgb MOUTH = rgb(0x801828);
			const Rgb TONGUE = rgb(0xf06070);

			struct Point { float x, y; };

			struct Paint { Rgb mColor, mDark, mSkin; };

			// Those from mods. The game's own three are drawn a bit differently
			struct Style
			{
				Rgb mColor, mDark, mSkin;
				Rgb mPupil;
				Rgb mEye;
				float mEyeX;
				float mMuzzleWidth;		// 0 for none
				bool mEyesTouch;
				bool mLashes;
			};
			const Style& getStyle(Face face)
			{
				static const Rgb LIGHT = rgb(0xffffff);
				static const Style STYLES[(size_t)Face::_NUM - 3] =
				{
					{ rgb(0xf87cb4), rgb(0xc04080), rgb(0xffc890), rgb(0x109048), LIGHT, 0.24f, 0.45f, true,  true },		// Amy
					{ rgb(0x34343e), rgb(0x1c1c26), rgb(0xffc890), rgb(0x2868d8), LIGHT, 0.24f, 0.45f, true,  false },		// Mighty
					{ rgb(0xffb828), rgb(0xe07c10), rgb(0xffcc9c), rgb(0x2068d0), LIGHT, 0.24f, 0.50f, true,  false },		// Ray
					{ rgb(0xfcd8a8), rgb(0xe08848), rgb(0xfff4e4), rgb(0x90502c), LIGHT, 0.26f, 0.42f, false, true },		// Cream
					{ rgb(0xf4f4fc), rgb(0xb4b8d4), rgb(0xf8bc8c), rgb(0x10a098), LIGHT, 0.25f, 0.54f, false, true },		// Rouge
					{ rgb(0x2c60f0), rgb(0x1434a0), rgb(0xc4ccdc), rgb(0xff2828), rgb(0x0c0c18), 0.24f, 0.44f, true, false },	// Metal Sonic
					{ rgb(0x2438c0), rgb(0x101c70), rgb(0xb0b8cc), rgb(0xff3020), rgb(0x0c0c18), 0.25f, 0.50f, true, false },	// Mecha Sonic
					{ rgb(0x8c50d0), rgb(0x5c2c98), rgb(0xf4ecf4), rgb(0x2050b0), LIGHT, 0.25f, 0.56f, false, false },		// Fang
					{ rgb(0xf8c49c), rgb(0xd08c64), rgb(0xf8c49c), rgb(0xe4f0ff), rgb(0x3470e8), 0.25f, 0.0f, false, false },	// Eggman
					{ rgb(0x3c3c46), rgb(0x202028), rgb(0xf8c090), rgb(0xd81820), LIGHT, 0.23f, 0.45f, true,  false },		// Shadow
					{ rgb(0xe8ecf4), rgb(0xa4acc4), rgb(0xffcc9c), rgb(0xe09c00), LIGHT, 0.24f, 0.47f, true,  false },		// Silver
					{ rgb(0xb084e0), rgb(0x7c4cb0), rgb(0xfff0e0), rgb(0xe8a000), LIGHT, 0.26f, 0.46f, false, true },		// Blaze
					{ rgb(0xc840a0), rgb(0x842068), rgb(0xffc890), rgb(0xd09400), LIGHT, 0.25f, 0.48f, false, false },		// Espio
					{ rgb(0x38b048), rgb(0x1c7430), rgb(0xf8e098), rgb(0xe88010), LIGHT, 0.24f, 0.62f, false, false },		// Vector
					{ rgb(0xc09850), rgb(0x78542c), rgb(0xfad4b0), rgb(0x283048), LIGHT, 0.24f, 0.45f, true,  false }		// Norbert, see N3DSNorbert
				};
				return STYLES[(size_t)face - 3];
			}
			inline bool isFromMod(Face face)  { return face > Face::KNUCKLES; }

			Rgb fromAbgr(uint32_t abgr)  { return { (float)(abgr & 0xff), (float)((abgr >> 8) & 0xff), (float)((abgr >> 16) & 0xff) }; }

			Paint getPaint(Face face, const Look& look)
			{
				if (isFromMod(face))
				{
					const Style& style = getStyle(face);
					return { style.mColor, style.mDark, style.mSkin };
				}
				static const Rgb COLORS[3] = { rgb(0x2858e8), rgb(0xf8a818), rgb(0xe82830) };
				static const Rgb DARK[3] = { rgb(0x1838a8), rgb(0xd07810), rgb(0xa81420) };
				if (!look.isSet())
					return { COLORS[(int)face], DARK[(int)face], SKIN };
				const Rgb fur = fromAbgr(look.getColor(Look::FUR));
				return { fur, { fur.r * 0.68f, fur.g * 0.68f, fur.b * 0.68f }, fromAbgr(look.getColor(Look::SKIN)) };
			}

			inline float square(float value)  { return value * value; }
			inline bool inEllipse(Point p, float x, float y, float rx, float ry)  { return square((p.x - x) / rx) + square((p.y - y) / ry) <= 1.0f; }

			bool inTriangle(Point p, Point a, Point b, Point c)
			{
				const auto side = [](Point p, Point a, Point b) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); };
				const float s1 = side(p, a, b);
				const float s2 = side(p, b, c);
				const float s3 = side(p, c, a);
				return (s1 >= 0.0f && s2 >= 0.0f && s3 >= 0.0f) || (s1 <= 0.0f && s2 <= 0.0f && s3 <= 0.0f);
			}

			float getDistance(Point p, Point a, Point b)
			{
				const float dx = b.x - a.x;
				const float dy = b.y - a.y;
				const float t = std::min(std::max(((p.x - a.x) * dx + (p.y - a.y) * dy) / (dx * dx + dy * dy), 0.0f), 1.0f);
				return std::sqrt(square(p.x - a.x - dx * t) + square(p.y - a.y - dy * t));
			}

			// Both faces' halves are the same, up to the wink: "p.x" is positive here
			bool inEar(Point p, Face face, float grow)
			{
				if (face == Face::KNUCKLES)
					return false;
				if (face == Face::TAILS)
					return inTriangle(p, { 0.10f - grow, -0.42f }, { 0.66f + grow, -0.98f - grow * 1.6f }, { 0.78f + grow, -0.18f });
				return inTriangle(p, { 0.14f - grow, -0.42f }, { 0.56f + grow * 0.6f, -0.96f - grow * 1.6f }, { 0.68f + grow, -0.28f });
			}

			bool inSpikes(Point p, Face face, float grow)
			{
				switch (face)
				{
					case Face::SONIC:
						return inTriangle(p, { 0.40f, -0.36f - grow }, { 0.99f + grow, -0.14f }, { 0.42f, 0.18f + grow }) ||
							   inTriangle(p, { 0.40f, -0.04f - grow }, { 0.94f + grow, 0.36f + grow * 0.5f }, { 0.34f, 0.50f + grow });
					case Face::TAILS:		// Fur on the cheeks
						return inTriangle(p, { 0.46f, 0.00f - grow }, { 0.92f + grow, 0.22f }, { 0.44f, 0.38f + grow }) ||
							   inTriangle(p, { 0.40f, 0.18f - grow }, { 0.80f + grow, 0.52f + grow * 0.6f }, { 0.30f, 0.60f + grow });
					default:				// Dreadlocks
						return inEllipse(p, 0.62f, 0.10f, 0.20f + grow, 0.58f + grow) || inEllipse(p, 0.82f, 0.22f, 0.13f + grow, 0.44f + grow);
				}
			}

			bool inHair(Point p, Face face, float grow)
			{
				// With the sign of x
				if (face != Face::TAILS)
					return false;
				return inTriangle(p, { -0.16f - grow, -0.52f }, { -0.14f, -0.88f - grow }, { 0.10f + grow, -0.52f }) ||
					   inTriangle(p, { -0.06f - grow, -0.52f }, { 0.14f, -0.80f - grow }, { 0.20f + grow, -0.50f });
			}

			inline bool inHead(Point p, float grow)  { return inEllipse(p, 0.0f, 0.0f, 0.66f + grow, 0.64f + grow); }

			bool inTriangle(Point p, Point a, Point b, Point c, float grow)
			{
				return inTriangle(p, a, b, c) || (grow > 0.0f && std::min(std::min(getDistance(p, a, b), getDistance(p, b, c)), getDistance(p, c, a)) < grow);
			}

			// What's behind the head of the characters from mods: ears, hair and quills. The first one that fits is in front
			bool getBehind(Point p, Face face, const Paint& paint, float grow, Rgb& out)
			{
				const Point side = { std::fabs(p.x), p.y };
				const auto triangle = [&](Point q, Point a, Point b, Point c, Rgb color)
				{
					if (!inTriangle(q, a, b, c, grow))
						return false;
					out = color;
					return true;
				};
				const auto ellipse = [&](Point q, float x, float y, float rx, float ry, Rgb color)
				{
					if (!inEllipse(q, x, y, rx + grow, ry + grow))
						return false;
					out = color;
					return true;
				};
				const Rgb color = paint.mColor;
				const Rgb dark = paint.mDark;
				const Rgb red = rgb(0xe02838);
				switch (face)
				{
					case Face::AMY:
						return (grow == 0.0f && triangle(side, { 0.44f, -0.50f }, { 0.61f, -0.78f }, { 0.64f, -0.44f }, paint.mSkin)) ||
							   triangle(side, { 0.28f, -0.46f }, { 0.64f, -0.94f }, { 0.74f, -0.30f }, color) ||
							   triangle(p, { -0.24f, -0.52f }, { -0.16f, -0.84f }, { 0.02f, -0.54f }, color) || triangle(p, { -0.06f, -0.54f }, { 0.14f, -0.86f }, { 0.22f, -0.52f }, color) ||
							   ellipse(side, 0.62f, 0.10f, 0.22f, 0.42f, (side.x > 0.74f || side.y > 0.34f) ? dark : color) ||
							   triangle(side, { 0.54f, 0.24f }, { 0.98f, 0.62f }, { 0.46f, 0.60f }, dark);
					case Face::MIGHTY:
						return (grow == 0.0f && triangle(side, { 0.40f, -0.50f }, { 0.60f, -0.84f }, { 0.60f, -0.40f }, paint.mSkin)) ||
							   triangle(side, { 0.24f, -0.46f }, { 0.64f, -1.02f }, { 0.74f, -0.26f }, red) ||
							   triangle(side, { 0.50f, -0.36f }, { 0.90f, 0.06f }, { 0.56f, 0.28f }, (side.x > 0.72f) ? rgb(0xa01428) : red) ||
							   triangle(side, { 0.52f, 0.02f }, { 0.84f, 0.50f }, { 0.36f, 0.56f }, rgb(0xa01428));
					case Face::RAY:
						return triangle(p, { -0.24f, -0.52f }, { -0.12f, -1.04f }, { 0.12f, -0.52f }, color) || triangle(p, { -0.06f, -0.52f }, { 0.26f, -0.96f }, { 0.26f, -0.50f }, color) ||
							   (grow == 0.0f && ellipse(side, 0.56f, -0.50f, 0.07f, 0.09f, paint.mSkin)) || ellipse(side, 0.55f, -0.51f, 0.16f, 0.18f, color) ||
							   triangle(side, { 0.46f, -0.02f }, { 0.90f, 0.20f }, { 0.44f, 0.36f }, dark) || triangle(side, { 0.44f, 0.18f }, { 0.78f, 0.50f }, { 0.30f, 0.58f }, dark);
					case Face::CREAM:
						return (grow == 0.0f && ellipse(side, 0.79f, 0.12f, 0.09f, 0.36f, rgb(0xf8a8b0))) ||
							   ellipse(side, 0.80f, 0.14f, 0.19f, 0.56f, (side.y > 0.42f) ? dark : color) || ellipse(side, 0.58f, -0.50f, 0.26f, 0.20f, color);
					case Face::ROUGE:
						return (grow == 0.0f && triangle(side, { 0.44f, -0.46f }, { 0.76f, -0.86f }, { 0.70f, -0.28f }, rgb(0xf898a8))) ||
							   triangle(side, { 0.24f, -0.42f }, { 0.86f, -1.02f }, { 0.80f, -0.10f }, color) ||
							   triangle(side, { 0.46f, -0.10f }, { 0.96f, 0.30f }, { 0.44f, 0.42f }, (side.x > 0.70f) ? dark : color) ||
							   triangle(p, { -0.24f, -0.52f }, { 0.02f, -0.92f }, { 0.20f, -0.52f }, color);
					case Face::METAL:
						return triangle(side, { 0.14f, -0.40f }, { 0.50f, -1.02f }, { 0.68f, -0.24f }, (side.x > 0.50f) ? dark : color) ||
							   triangle(side, { 0.40f, -0.30f }, { 1.01f, -0.24f }, { 0.44f, 0.18f }, (side.x > 0.76f) ? dark : color) ||
							   triangle(side, { 0.40f, 0.02f }, { 0.94f, 0.42f }, { 0.34f, 0.50f }, dark);
					case Face::MECHA:
						return triangle(side, { 0.0f, -0.44f }, { 0.0f, -1.06f }, { 0.20f, -0.44f }, color) ||
							   triangle(side, { 0.20f, -0.40f }, { 0.76f, -0.92f }, { 0.68f, -0.14f }, (side.x > 0.56f) ? dark : color) ||
							   triangle(side, { 0.44f, -0.18f }, { 1.01f, 0.00f }, { 0.44f, 0.24f }, dark) || triangle(side, { 0.40f, 0.10f }, { 0.88f, 0.56f }, { 0.30f, 0.54f }, dark);
					case Face::FANG:
						return triangle(side, { 0.44f, -0.16f }, { 0.96f, 0.06f }, { 0.44f, 0.24f }, dark) || triangle(side, { 0.44f, 0.04f }, { 0.84f, 0.46f }, { 0.30f, 0.56f }, color);
					case Face::EGGMAN:
						return ellipse(side, 0.68f, 0.00f, 0.12f, 0.17f, dark);
					case Face::SHADOW:
					{
						const auto spike = [&](Point a, Point tip, Point b)
						{
							const Point middle = { (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f };
							return triangle(side, a, tip, b, (getDistance(side, middle, tip) < 0.075f && side.x < 0.90f) ? red : color);
						};
						return (grow == 0.0f && triangle(side, { 0.34f, -0.48f }, { 0.50f, -0.80f }, { 0.52f, -0.40f }, paint.mSkin)) ||
							   triangle(side, { 0.18f, -0.44f }, { 0.52f, -0.98f }, { 0.64f, -0.30f }, color) ||
							   spike({ 0.42f, -0.38f }, { 1.01f, -0.56f }, { 0.50f, 0.04f }) || spike({ 0.42f, -0.02f }, { 1.00f, 0.14f }, { 0.36f, 0.44f });
					}
					case Face::SILVER:
						return triangle(side, { 0.0f, -0.46f }, { 0.0f, -1.10f }, { 0.17f, -0.46f }, color) || triangle(side, { 0.06f, -0.46f }, { 0.40f, -1.04f }, { 0.38f, -0.40f }, color) ||
							   triangle(side, { 0.26f, -0.42f }, { 0.78f, -0.82f }, { 0.60f, -0.18f }, (side.x > 0.60f) ? dark : color) ||
							   triangle(side, { 0.46f, -0.06f }, { 0.94f, 0.46f }, { 0.34f, 0.54f }, dark);
					case Face::BLAZE:
						return (grow == 0.0f && triangle(side, { 0.40f, -0.48f }, { 0.62f, -0.80f }, { 0.62f, -0.38f }, rgb(0xf8b0b8))) ||
							   triangle(side, { 0.26f, -0.44f }, { 0.70f, -0.98f }, { 0.74f, -0.22f }, (side.y < -0.78f) ? dark : color) ||
							   (grow == 0.0f && inEllipse(p, 0.0f, -0.68f, 0.15f, 0.05f) && triangle(side, { 0.0f, -0.60f }, { 0.13f, -0.72f }, { 0.13f, -0.60f }, red)) ||
							   ellipse(p, 0.0f, -0.70f, 0.10f, 0.12f, red) || triangle(p, { -0.10f, -0.74f }, { -0.28f, -1.08f }, { 0.10f, -0.74f }, color) || triangle(p, { -0.08f, -0.74f }, { 0.26f, -1.08f }, { 0.10f, -0.72f }, dark) ||
							   triangle(side, { 0.46f, -0.02f }, { 0.90f, 0.40f }, { 0.36f, 0.46f }, (side.x > 0.70f) ? dark : color);
					case Face::ESPIO:
						return triangle(side, { 0.20f, -0.42f }, { 0.60f, -0.92f }, { 0.66f, -0.22f }, rgb(0x383040)) ||
							   triangle(side, { 0.44f, -0.30f }, { 0.96f, -0.24f }, { 0.48f, 0.16f }, dark) || triangle(side, { 0.44f, 0.00f }, { 0.88f, 0.36f }, { 0.34f, 0.48f }, rgb(0x383040));
					case Face::NORBERT:		// Tired ears and spikes, and a tie
						return triangle(side, { 0.0f, 0.62f }, { 0.13f, 0.74f }, { 0.0f, 1.04f }, rgb(0xdc2430)) || triangle(side, { 0.0f, 0.58f }, { 0.14f, 0.60f }, { 0.0f, 0.74f }, rgb(0x981024)) ||
							   (grow == 0.0f && triangle(side, { 0.38f, -0.44f }, { 0.68f, -0.68f }, { 0.60f, -0.34f }, paint.mSkin)) || triangle(side, { 0.28f, -0.46f }, { 0.80f, -0.78f }, { 0.70f, -0.22f }, color) ||
							   triangle(side, { 0.46f, -0.16f }, { 0.96f, 0.20f }, { 0.48f, 0.20f }, dark) || triangle(side, { 0.44f, 0.06f }, { 0.84f, 0.56f }, { 0.32f, 0.50f }, dark);
					case Face::VECTOR:		// The cushions of his headphones, and what's on his back
						return (grow == 0.0f && ellipse(side, 0.73f, -0.12f, 0.08f, 0.16f, rgb(0xa0a4b4))) || ellipse(side, 0.72f, -0.12f, 0.19f, 0.28f, rgb(0x44485c)) ||
							   triangle(side, { 0.0f, -0.50f }, { 0.0f, -0.98f }, { 0.18f, -0.50f }, rgb(0xe03038)) || triangle(side, { 0.46f, 0.12f }, { 0.86f, 0.40f }, { 0.36f, 0.54f }, dark);
					default:
						return false;
				}
			}

			// What's on top of the face there: hats, bangs, a moustache
			bool getFront(Point p, Face face, const Paint& paint, float grow, Rgb& out)
			{
				const Point side = { std::fabs(p.x), p.y };
				const auto triangle = [&](Point q, Point a, Point b, Point c, Rgb color)
				{
					if (!inTriangle(q, a, b, c, grow))
						return false;
					out = color;
					return true;
				};
				switch (face)
				{
					case Face::ROUGE:
						return triangle(p, { -0.36f, -0.54f }, { -0.04f, -0.30f }, { 0.04f, -0.60f }, paint.mColor) || triangle(p, { -0.04f, -0.60f }, { 0.04f, -0.36f }, { 0.34f, -0.54f }, paint.mColor);
					case Face::FANG:
					{
						const float brim = -0.46f + side.x * side.x * -0.10f;
						if (std::fabs(p.y - brim) < 0.075f + grow && side.x < 0.92f + grow)
						{
							out = rgb(0xb06820);
							return true;
						}
						if (p.y < brim && inEllipse(p, 0.0f, -0.62f, 0.48f + grow, 0.38f + grow))
						{
							out = (p.y > -0.64f) ? rgb(0x484058) : rgb(0xc88030);
							return true;
						}
						return false;
					}
					case Face::BLAZE:
						return triangle(p, { -0.07f, -0.46f }, { 0.0f, -0.58f }, { 0.07f, -0.46f }, rgb(0xff5060)) || triangle(p, { -0.07f, -0.46f }, { 0.0f, -0.34f }, { 0.07f, -0.46f }, rgb(0xd01830));
					case Face::ESPIO:
						return triangle(p, { -0.11f, -0.34f }, { 0.0f, -0.88f }, { 0.11f, -0.34f }, (p.x > 0.02f) ? rgb(0xd89c10) : rgb(0xffd030));
					case Face::NORBERT:		// Glasses, and one last hair
					{
						const float distance = std::sqrt(square((side.x - 0.27f) / 0.27f) + square((p.y + 0.12f) / 0.29f));
						const bool rim = std::fabs(distance - 1.0f) < 0.17f;
						const bool temple = (p.y > -0.17f && p.y < -0.09f && side.x > 0.52f && side.x < 0.80f);
						if (grow == 0.0f && (rim || temple))
						{
							out = rgb(0x201820);
							return true;
						}
						return triangle(p, { -0.05f, -0.60f }, { 0.16f, -1.02f }, { 0.05f, -0.60f }, paint.mDark);
					}
					case Face::VECTOR:		// The band of the headphones
					{
						const float distance = std::sqrt(square(p.x / 0.74f) + square((p.y + 0.02f) / 0.66f));
						if (p.y > -0.30f || std::fabs(distance - 0.98f) > 0.07f + grow)
							return false;
						out = rgb(0x606880);
						return true;
					}
					case Face::EGGMAN:
						if (inEllipse(p, 0.0f, 0.13f, 0.15f + grow, 0.13f + grow))
						{
							out = inEllipse(p, -0.05f, 0.08f, 0.05f, 0.035f) ? rgb(0xffd0c0) : rgb(0xf08878);
							return true;
						}
						return triangle(side, { 0.0f, 0.20f }, { 0.98f, 0.10f }, { 0.10f, 0.40f }, rgb(0xa04820)) || triangle(side, { 0.0f, 0.22f }, { 0.92f, 0.32f }, { 0.10f, 0.42f }, rgb(0x883814)) ||
							   triangle(side, { 0.0f, 0.26f }, { 0.76f, 0.50f }, { 0.04f, 0.42f }, rgb(0x702c10));
					default:
						return false;
				}
			}

			// The head of those has more than one color, too
			bool getPattern(Point p, Face face, const Paint& paint, Rgb& out)
			{
				const Point side = { std::fabs(p.x), p.y };
				switch (face)
				{
					case Face::AMY:			// The headband
					{
						const float band = p.y + side.x * side.x * -0.25f + 0.47f;
						if (std::fabs(band) > 0.11f)
							return false;
						out = (std::fabs(band) > 0.085f) ? rgb(0x801020) : rgb(0xf02030);
						return true;
					}
					case Face::MIGHTY:		// His shell
						if (p.y > -0.24f + side.x * 0.30f)
							return false;
						out = (std::fabs(p.y + 0.24f - side.x * 0.30f) < 0.045f || std::fabs(side.x - 0.20f) < 0.022f) ? rgb(0xa01428) : rgb(0xf03040);
						return true;
					case Face::CREAM:
						if (!inEllipse(side, 0.36f, -0.30f, 0.27f, 0.30f))
							return false;
						out = paint.mDark;
						return true;
					case Face::METAL:
						if (side.x > 0.05f || p.y > -0.40f)
							return false;
						out = rgb(0xc4ccdc);
						return true;
					case Face::SHADOW:
						if (p.y > -0.36f || std::fabs(side.x - 0.13f + (p.y + 0.36f) * 0.35f) > 0.055f)
							return false;
						out = rgb(0xe02838);
						return true;
					case Face::EGGMAN:		// He polishes it
						if (!inEllipse(p, -0.22f, -0.46f, 0.14f, 0.07f))
							return false;
						out = rgb(0xffe8d4);
						return true;
					default:
						return false;
				}
			}

			// What an emote adds on top of any face
			bool getOverlay(Point p, Emote emote, Rgb& out)
			{
				const float line = 0.055f;
				if (emote == OH_NO)
				{
					const bool drop = inEllipse(p, 0.74f, -0.46f, 0.12f, 0.14f) || inTriangle(p, { 0.64f, -0.52f }, { 0.74f, -0.82f }, { 0.84f, -0.52f });
					if (drop)
					{
						out = inEllipse(p, 0.70f, -0.46f, 0.04f, 0.07f) ? WHITE : rgb(0x60c8ff);
						return true;
					}
					if (inEllipse(p, 0.74f, -0.46f, 0.17f, 0.19f) || inTriangle(p, { 0.58f, -0.52f }, { 0.74f, -0.95f }, { 0.90f, -0.52f }))
					{
						out = OUTLINE;
						return true;
					}
				}
				if (emote == GRR)
				{
					// The anger mark
					const Point q = { std::fabs(p.x - 0.72f), std::fabs(p.y + 0.62f) };
					const float d = std::min(getDistance(q, { 0.07f, 0.20f }, { 0.07f, 0.07f }), getDistance(q, { 0.07f, 0.07f }, { 0.20f, 0.07f }));
					if (d < 0.05f)
					{
						out = rgb(0xff4030);
						return true;
					}
					if (d < 0.10f)
					{
						out = WHITE;
						return true;
					}
				}
				if (emote == HI)
				{
					// A waving glove
					const Point q = { p.x - 0.74f, p.y - 0.58f };
					const float fingers = std::min(std::min(getDistance(q, { -0.02f, 0.0f }, { -0.16f, -0.24f }), getDistance(q, { 0.0f, 0.0f }, { 0.02f, -0.30f })),
												   std::min(getDistance(q, { 0.02f, 0.0f }, { 0.17f, -0.22f }), getDistance(q, { -0.04f, 0.04f }, { -0.24f, -0.04f })));
					const float palm = std::sqrt(square(q.x) + square(q.y - 0.06f)) - 0.12f;
					const float d = std::min(fingers, palm);
					if (d < 0.065f)
					{
						out = (q.y > 0.13f) ? rgb(0xc8d0e8) : WHITE;
						return true;
					}
					if (d < 0.065f + line)
					{
						out = OUTLINE;
						return true;
					}
				}
				return false;
			}

			// The color of one point, from the front to the back; false for see-through
			bool getColor(Point p, Face face, Emote emote, const Paint& paint, Rgb& out)
			{
				static const Rgb PUPILS[3] = { rgb(0x108030), rgb(0x2060d0), rgb(0x6030b0) };
				const Style* style = isFromMod(face) ? &getStyle(face) : nullptr;
				const bool robot = (face == Face::METAL || face == Face::MECHA);
				const Rgb eyeColor = (nullptr != style) ? style->mEye : WHITE;
				const Rgb pupilColor = (nullptr != style) ? style->mPupil : PUPILS[(int)face];
				const Rgb color = paint.mColor;
				const Rgb dark = paint.mDark;
				const Point side = { std::fabs(p.x), p.y };
				const float line = 0.055f;

				if (getOverlay(p, emote, out))
					return true;
				if (isFromMod(face))
				{
					if (getFront(p, face, paint, 0.0f, out))
						return true;
					if (getFront(p, face, paint, line * 0.8f, out))
					{
						out = OUTLINE;
						return true;
					}
				}

				if (!inHead(p, 0.0f))
				{
					// Behind the head
					if (inHead(p, line))
					{
						out = OUTLINE;
						return true;
					}
					if (isFromMod(face))
					{
						if (getBehind(p, face, paint, 0.0f, out))
							return true;
						if (!getBehind(p, face, paint, line, out))
							return false;
						out = OUTLINE;
						return true;
					}
					if (inHair(p, face, 0.0f))
					{
						out = color;
						return true;
					}
					if (inEar(side, face, 0.0f))
					{
						const bool inner = inEar({ side.x - 0.03f, side.y - 0.10f }, face, -0.10f);
						out = inner ? ((face == Face::TAILS) ? WHITE : paint.mSkin) : (side.y < -0.80f && face == Face::TAILS) ? dark : color;
						return true;
					}
					if (inSpikes(side, face, 0.0f))
					{
						out = (face == Face::TAILS) ? WHITE : (side.x > 0.74f || side.y > 0.30f) ? dark : color;
						return true;
					}
					if (inEar(side, face, line) || inSpikes(side, face, line) || inHair(p, face, line))
					{
						out = OUTLINE;
						return true;
					}
					return false;
				}

				// The nose
				if (robot)
				{
					if (inTriangle(p, { -0.10f, 0.08f }, { 0.10f, 0.08f }, { 0.0f, 0.25f }))
					{
						out = (p.x > 0.02f) ? dark : color;
						return true;
					}
				}
				else if (face == Face::VECTOR)
				{
					if (inEllipse(side, 0.12f, 0.12f, 0.045f, 0.035f))		// Only nostrils
					{
						out = OUTLINE;
						return true;
					}
				}
				else if (face != Face::EGGMAN && inEllipse(p, 0.0f, 0.13f, 0.115f, 0.075f))
				{
					out = inEllipse(p, -0.03f, 0.105f, 0.035f, 0.02f) ? rgb(0x9098b0) : rgb(0x080810);
					return true;
				}

				// Those are always there
				if (face == Face::VECTOR && (emote == NICE || emote == GO || emote == OH_NO))
				{
					const float x = std::fmod(side.x + 0.02f, 0.36f) - 0.24f;
					const float top = (emote == NICE) ? 0.30f + (0.27f - side.x) * 0.30f : 0.34f;
					if (emote != OH_NO && side.x > 0.16f && side.x < 0.50f && p.y > top && p.y < top + 0.13f - std::fabs(x) * 1.1f && std::fabs(x) < 0.12f)
					{
						out = (p.y < top + 0.09f - std::fabs(x) * 1.1f) ? WHITE : OUTLINE;
						return true;
					}
				}
				if (face == Face::FANG && emote != GRR && emote != HAHA && inTriangle(p, { 0.14f, 0.34f }, { 0.27f, 0.32f }, { 0.22f, 0.50f }))
				{
					out = inTriangle(p, { 0.17f, 0.36f }, { 0.25f, 0.35f }, { 0.215f, 0.46f }) ? WHITE : OUTLINE;
					return true;
				}

				// The mouth
				bool mouthLine = false;
				bool mouth = false;
				switch (emote)
				{
					case HI:
						mouth = inEllipse(p, 0.0f, 0.28f, 0.25f, 0.22f) && p.y > 0.29f;
						mouthLine = !mouth && inEllipse(p, 0.0f, 0.28f, 0.25f + line, 0.22f + line) && p.y > 0.29f - line;
						break;
					case HAHA:
						mouth = inEllipse(p, 0.0f, 0.25f, 0.33f, 0.31f) && p.y > 0.26f;
						mouthLine = !mouth && inEllipse(p, 0.0f, 0.25f, 0.33f + line, 0.31f + line) && p.y > 0.26f - line;
						break;
					case OH_NO:
						mouth = inEllipse(p, 0.0f, 0.42f, 0.13f, 0.14f);
						mouthLine = !mouth && inEllipse(p, 0.0f, 0.42f, 0.13f + line, 0.14f + line);
						break;
					case GRR:
						if (side.x < 0.26f + line && p.y > 0.31f - line && p.y < 0.49f + line)
						{
							const bool inside = (side.x < 0.26f && p.y > 0.31f && p.y < 0.49f);
							const bool gap = std::fabs(p.y - 0.40f) < 0.012f || std::fabs(side.x - 0.09f) < 0.012f;
							out = (inside && !gap) ? WHITE : OUTLINE;
							return true;
						}
						break;
					case NICE:
						mouthLine = std::fabs(std::sqrt(square(p.x / 1.25f) + square(p.y - 0.16f)) - 0.25f) < line * 0.8f && p.y > 0.27f;
						break;
					case GO:
						// A smirk to one side
						mouthLine = std::min(getDistance(p, { -0.16f, 0.38f }, { 0.12f, 0.36f }), getDistance(p, { 0.12f, 0.36f }, { 0.28f, 0.24f })) < line * 0.8f;
						break;
				}
				if (mouthLine)
				{
					out = OUTLINE;
					return true;
				}
				if (mouth && robot)
				{
					out = (std::fabs(std::fmod(side.x + 0.02f, 0.13f) - 0.02f) < 0.02f) ? rgb(0x80100c) : rgb(0xff5030);		// It glows in there
					return true;
				}
				if (mouth)
				{
					out = inEllipse(p, 0.0f, (emote == HAHA) ? 0.56f : 0.50f, 0.17f, 0.12f) ? TONGUE : MOUTH;
					return true;
				}

				// The eyes
				const float eyeX = (nullptr != style) ? style->mEyeX : (face == Face::SONIC) ? 0.23f : 0.25f;
				const bool eyesTouch = (nullptr != style) ? style->mEyesTouch : (face == Face::SONIC);
				if (nullptr != style && style->mLashes && std::min(getDistance(side, { eyeX + 0.17f, -0.26f }, { eyeX + 0.32f, -0.38f }), getDistance(side, { eyeX + 0.19f, -0.18f }, { eyeX + 0.35f, -0.24f })) < 0.032f)
				{
					out = OUTLINE;
					return true;
				}
				const bool closed = (emote == HAHA) || (emote == NICE && p.x > 0.0f);
				if (closed)
				{
					// ^
					const float d = std::min(getDistance(side, { eyeX - 0.17f, -0.04f }, { eyeX, -0.20f }), getDistance(side, { eyeX, -0.20f }, { eyeX + 0.17f, -0.04f }));
					if (robot && d < 0.10f)
					{
						out = (d < 0.05f) ? pupilColor : eyeColor;
						return true;
					}
					if (d < 0.05f)
					{
						out = OUTLINE;
						return true;
					}
					if (face == Face::EGGMAN && inEllipse(side, eyeX, -0.12f, 0.22f, 0.22f))
					{
						out = eyeColor;
						return true;
					}
					if (emote == HAHA && !robot && inEllipse(side, 0.47f, 0.08f, 0.08f, 0.11f))
					{
						out = rgb(0x70d0ff);
						return true;
					}
				}
				else
				{
					const bool wide = (emote == OH_NO);
					const float radiusX = wide ? 0.235f : 0.21f;
					const float radiusY = wide ? 0.33f : 0.29f;
					const float eyeY = wide ? -0.17f : -0.14f;
					// Brows: how far the lid comes down, more in the middle when angry
					float lid = -10.0f;
					if (emote == GRR)
						lid = -0.10f - side.x * 0.75f;
					else if (emote == GO)
						lid = -0.20f - side.x * 0.30f;
					const bool inEye = inEllipse(side, eyeX, eyeY, radiusX, radiusY) || (eyesTouch && side.x < 0.12f && p.y > eyeY && p.y < eyeY + 0.13f);
					if (inEye && p.y > lid)
					{
						const float pupilX = (emote == GO) ? eyeX - 0.02f : (eyeX - 0.06f);
						const float pupilSize = wide ? 0.045f : 0.085f;
						const float pupilY = wide ? -0.12f : -0.08f;
						if (inEllipse(side, pupilX, pupilY, pupilSize, pupilSize * 1.6f))
							out = (!wide && inEllipse(p, ((p.x > 0.0f) ? pupilX : -pupilX) - 0.03f, pupilY - 0.05f, 0.032f, 0.045f)) ? WHITE : (robot || face == Face::EGGMAN) ? pupilColor : (wide || inEllipse(side, pupilX, pupilY, pupilSize * 0.6f, pupilSize)) ? OUTLINE : pupilColor;
						else
							out = eyeColor;
						return true;
					}
					if (face == Face::ROUGE && p.y < eyeY + 0.02f && p.y > lid - 0.16f && inEllipse(side, eyeX, eyeY, radiusX + 0.09f, radiusY + 0.09f))
					{
						out = rgb(0x40a4f0);
						return true;
					}
					if (inEllipse(side, eyeX, eyeY, radiusX + line * 0.8f, radiusY + line * 0.8f) && p.y > lid - line * 1.6f && (emote == GRR || emote == GO || !inEye))
					{
						out = OUTLINE;
						return true;
					}
				}

				// The muzzle
				const float muzzleWidth = (nullptr != style) ? style->mMuzzleWidth : (face == Face::TAILS) ? 0.56f : 0.47f;
				if (muzzleWidth > 0.0f && inEllipse(p, 0.0f, 0.32f, muzzleWidth, 0.29f))
				{
					out = (face == Face::TAILS) ? rgb(0xfff4e0) : paint.mSkin;
					return true;
				}

				if (nullptr != style && getPattern(p, face, paint, out))
					return true;

				// The head itself, a bit lighter at the top left and darker at the lower right
				const float light = -p.x * 0.5f - p.y;
				const float mix = std::min(std::max(0.5f - light * 0.8f, 0.0f), 1.0f);
				out.r = color.r + (dark.r - color.r) * mix * 0.55f;
				out.g = color.g + (dark.g - color.g) * mix * 0.55f;
				out.b = color.b + (dark.b - color.b) * mix * 0.55f;
				return true;
			}
		}


		Face getFace(uint8_t characters)
		{
			return (characters == 2) ? Face::TAILS : (characters == 3 || characters == 4) ? Face::KNUCKLES : Face::SONIC;
		}

		Face findFace(const std::string& name)
		{
			// Only the letters and digits count, but it has to be a word of its own if it's a short one
			std::string words = " ";
			for (const char ch : name)
				words += (ch >= 'a' && ch <= 'z') ? (char)(ch - 'a' + 'A') : ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) ? ch : ' ';
			words += " ";
			struct Entry { const char* mText; Face mFace; };
			static const Entry ENTRIES[] =
			{
				{ "METAL SONIC", Face::METAL }, { "METALSONIC", Face::METAL }, { " METAL ", Face::METAL },
				{ "MECHA SONIC", Face::MECHA }, { "MECHASONIC", Face::MECHA }, { " MECHA ", Face::MECHA }, { "SILVER SONIC", Face::MECHA }, { " MKII ", Face::MECHA },
				{ " AMY ", Face::AMY }, { "MIGHTY", Face::MIGHTY }, { " RAY ", Face::RAY }, { " CREAM ", Face::CREAM }, { "ROUGE", Face::ROUGE },
				{ " FANG ", Face::FANG }, { " NACK ", Face::FANG }, { "EGGMAN", Face::EGGMAN }, { "ROBOTNIK", Face::EGGMAN },
				{ "SHADOW", Face::SHADOW }, { "SILVER", Face::SILVER }, { "BLAZE", Face::BLAZE }, { "ESPIO", Face::ESPIO }, { " VECTOR ", Face::VECTOR }, { "NORBERT", Face::NORBERT }
			};
			for (const Entry& entry : ENTRIES)
			{
				if (words.find(entry.mText) != std::string::npos)
					return entry.mFace;
			}
			return Face::SONIC;
		}

		const char* getName(Face face)
		{
			static const char* const NAMES[(size_t)Face::_NUM] = { "Sonic", "Tails", "Knuckles", "Amy", "Mighty", "Ray", "Cream", "Rouge", "Metal Sonic", "Mecha Sonic", "Fang", "Eggman", "Shadow", "Silver", "Blaze", "Espio", "Vector", "Norbert" };
			return NAMES[std::min((size_t)face, (size_t)Face::_NUM - 1)];
		}

		uint32_t getMainColor(Face face)
		{
			const Rgb color = getPaint(face, Look()).mColor;
			return (uint32_t)color.r | ((uint32_t)color.g << 8) | ((uint32_t)color.b << 16) | 0xff000000;
		}

		const char* getText(uint8_t emote)
		{
			static const char* const TEXTS[6] = { "HI!", "NICE!", "HAHAHA!", "OH NO!", "GRRR!", "LET'S GO!" };
			return (emote < 6) ? TEXTS[emote] : "...";
		}

		namespace
		{
			// Several points per pixel, so that all edges are smooth
			template<typename T>
			void paintPixels(uint32_t* outPixels, int size, T getPointColor)
			{
				const int SAMPLES = 4;		// Per pixel, in both directions
				for (int y = 0; y < size; ++y)
				{
					for (int x = 0; x < size; ++x)
					{
						Rgb sum = { 0.0f, 0.0f, 0.0f };
						int hits = 0;
						for (int k = 0; k < SAMPLES * SAMPLES; ++k)
						{
							const Point point = { (((float)x + ((float)(k % SAMPLES) + 0.5f) / (float)SAMPLES) / (float)size) * 2.1f - 1.05f,
												  (((float)y + ((float)(k / SAMPLES) + 0.5f) / (float)SAMPLES) / (float)size) * 2.1f - 1.16f };
							Rgb color;
							if (!getPointColor(point, color))
								continue;
							sum.r += color.r;
							sum.g += color.g;
							sum.b += color.b;
							++hits;
						}
						if (hits == 0)
							continue;
						const uint32_t alpha = (uint32_t)(hits * 255 / (SAMPLES * SAMPLES));
						const float share = (float)hits / (float)(SAMPLES * SAMPLES);
						const Rgb below = fromAbgr(outPixels[x + y * size]);
						const uint32_t alphaBelow = outPixels[x + y * size] >> 24;
						Rgb color = { sum.r / (float)hits, sum.g / (float)hits, sum.b / (float)hits };
						if (alphaBelow == 255)
							color = { below.r + (color.r - below.r) * share, below.g + (color.g - below.g) * share, below.b + (color.b - below.b) * share };
						outPixels[x + y * size] = (uint32_t)(color.r + 0.5f) | ((uint32_t)(color.g + 0.5f) << 8) | ((uint32_t)(color.b + 0.5f) << 16) | (std::max(alpha, alphaBelow) << 24);
					}
				}
			}
		}

		void paint(uint32_t* outPixels, int size, Face face, uint8_t emote, const Look& look)
		{
			if (look.isSet())
				face = findFace(look.mName);
			const Paint paint = getPaint(face, look);
			std::fill(outPixels, outPixels + size * size, 0);
			paintPixels(outPixels, size, [&](Point point, Rgb& color) { return getColor(point, face, (Emote)std::min<uint8_t>(emote, GO), paint, color); });
		}

		void paintPortrait(uint32_t* outPixels, int size, const uint32_t* picture, int width, int height, uint8_t emote, uint32_t frameColor)
		{
			std::fill(outPixels, outPixels + size * size, 0);
			if (nullptr == picture || width <= 0 || height <= 0)
				return;
			// As large as it fits without uneven pixels; larger ones get smaller
			const int scale = std::max((size - 4) / std::max(width, height), 1);
			const int shown = std::min(std::max(width, height) * scale, size - 4);
			const int left = (size - shown) / 2;
			const int top = (size - shown) / 2;
			for (int y = -2; y < shown + 2; ++y)
			{
				for (int x = -2; x < shown + 2; ++x)
				{
					const int fromCorner = std::min(x + 2, shown + 1 - x) + std::min(y + 2, shown + 1 - y);
					if (fromCorner < 2)
						continue;
					uint32_t color = 0xff000000 | frameColor;
					if (x >= 0 && y >= 0 && x < shown && y < shown && fromCorner > 4)
					{
						const int sourceX = x * std::max(width, height) / shown - (std::max(width, height) - width) / 2;
						const int sourceY = y * std::max(width, height) / shown - (std::max(width, height) - height) / 2;
						const uint32_t pixel = (sourceX >= 0 && sourceY >= 0 && sourceX < width && sourceY < height) ? picture[sourceX + sourceY * width] : 0;
						color = ((pixel >> 24) >= 0x80) ? (pixel | 0xff000000) : 0xff302018;
					}
					else if (x == -2 || y == -2 || x == shown + 1 || y == shown + 1 || fromCorner == 2)
					{
						color = 0xff281010;
					}
					outPixels[(left + x) + (top + y) * size] = color;
				}
			}
			paintPixels(outPixels, size, [&](Point point, Rgb& color) { return getOverlay(point, (Emote)std::min<uint8_t>(emote, GO), color); });
		}
	}
}

#endif
