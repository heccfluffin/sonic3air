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

			Rgb fromAbgr(uint32_t abgr)  { return { (float)(abgr & 0xff), (float)((abgr >> 8) & 0xff), (float)((abgr >> 16) & 0xff) }; }

			Paint getPaint(Face face, const Look& look)
			{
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

			// The color of one point, from the front to the back; false for see-through
			bool getColor(Point p, Face face, Emote emote, const Paint& paint, Rgb& out)
			{
				static const Rgb PUPILS[3] = { rgb(0x108030), rgb(0x2060d0), rgb(0x6030b0) };
				const Rgb color = paint.mColor;
				const Rgb dark = paint.mDark;
				const Point side = { std::fabs(p.x), p.y };
				const float line = 0.055f;

				// What's drawn on top of the face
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

				if (!inHead(p, 0.0f))
				{
					// Behind the head
					if (inHead(p, line))
					{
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
				if (inEllipse(p, 0.0f, 0.13f, 0.115f, 0.075f))
				{
					out = inEllipse(p, -0.03f, 0.105f, 0.035f, 0.02f) ? rgb(0x9098b0) : rgb(0x080810);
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
				if (mouth)
				{
					out = inEllipse(p, 0.0f, (emote == HAHA) ? 0.56f : 0.50f, 0.17f, 0.12f) ? TONGUE : MOUTH;
					return true;
				}

				// The eyes
				const float eyeX = (face == Face::SONIC) ? 0.23f : 0.25f;
				const bool closed = (emote == HAHA) || (emote == NICE && p.x > 0.0f);
				if (closed)
				{
					// ^
					const float d = std::min(getDistance(side, { eyeX - 0.17f, -0.04f }, { eyeX, -0.20f }), getDistance(side, { eyeX, -0.20f }, { eyeX + 0.17f, -0.04f }));
					if (d < 0.05f)
					{
						out = OUTLINE;
						return true;
					}
					if (emote == HAHA && inEllipse(side, 0.47f, 0.08f, 0.08f, 0.11f))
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
					const bool inEye = inEllipse(side, eyeX, eyeY, radiusX, radiusY) || (face == Face::SONIC && side.x < 0.12f && p.y > eyeY && p.y < eyeY + 0.13f);
					if (inEye && p.y > lid)
					{
						const float pupilX = (emote == GO) ? eyeX - 0.02f : (eyeX - 0.06f);
						const float pupilSize = wide ? 0.045f : 0.085f;
						const float pupilY = wide ? -0.12f : -0.08f;
						if (inEllipse(side, pupilX, pupilY, pupilSize, pupilSize * 1.6f))
							out = (!wide && inEllipse(p, ((p.x > 0.0f) ? pupilX : -pupilX) - 0.03f, pupilY - 0.05f, 0.032f, 0.045f)) ? WHITE : (wide || inEllipse(side, pupilX, pupilY, pupilSize * 0.6f, pupilSize)) ? OUTLINE : PUPILS[(int)face];
						else
							out = WHITE;
						return true;
					}
					if (inEllipse(side, eyeX, eyeY, radiusX + line * 0.8f, radiusY + line * 0.8f) && p.y > lid - line * 1.6f && (emote == GRR || emote == GO || !inEye))
					{
						out = OUTLINE;
						return true;
					}
				}

				// The muzzle
				const float muzzleWidth = (face == Face::TAILS) ? 0.56f : 0.47f;
				if (inEllipse(p, 0.0f, 0.32f, muzzleWidth, 0.29f))
				{
					out = (face == Face::TAILS) ? rgb(0xfff4e0) : paint.mSkin;
					return true;
				}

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

		const char* getText(uint8_t emote)
		{
			static const char* const TEXTS[6] = { "HI!", "NICE!", "HAHAHA!", "OH NO!", "GRRR!", "LET'S GO!" };
			return (emote < 6) ? TEXTS[emote] : "...";
		}

		void paint(uint32_t* outPixels, int size, Face face, uint8_t emote, const Look& look)
		{
			if (look.isSet())
				face = Face::SONIC;
			const Paint paint = getPaint(face, look);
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
						if (!getColor(point, face, (Emote)std::min<uint8_t>(emote, GO), paint, color))
							continue;
						sum.r += color.r;
						sum.g += color.g;
						sum.b += color.b;
						++hits;
					}
					uint32_t pixel = 0;
					if (hits > 0)
					{
						const uint32_t alpha = (uint32_t)(hits * 255 / (SAMPLES * SAMPLES));
						pixel = (uint32_t)(sum.r / (float)hits + 0.5f) | ((uint32_t)(sum.g / (float)hits + 0.5f) << 8) | ((uint32_t)(sum.b / (float)hits + 0.5f) << 16) | (alpha << 24);
					}
					outPixels[x + y * size] = pixel;
				}
			}
		}
	}
}

#endif
