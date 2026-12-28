/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pictures of a badnik as a pet (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSPetArt.h"
#include "sonic3air/menu/N3DSSpark.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using pet::Color;
			using pet::Hat;

			struct Hsv
			{
				float h = 0.0f;		// All from 0 to 1
				float s = 0.0f;
				float v = 0.0f;
			};

			Hsv toHsv(uint32 color)
			{
				const float r = (float)(color & 0xff) / 255.0f;
				const float g = (float)(color >> 8 & 0xff) / 255.0f;
				const float b = (float)(color >> 16 & 0xff) / 255.0f;
				Hsv out;
				out.v = std::max(r, std::max(g, b));
				const float range = out.v - std::min(r, std::min(g, b));
				if (range <= 0.0f)
					return out;
				out.s = range / out.v;
				out.h = ((out.v == r) ? (g - b) / range : (out.v == g) ? (2.0f + (b - r) / range) : (4.0f + (r - g) / range)) / 6.0f;
				if (out.h < 0.0f)
					out.h += 1.0f;
				return out;
			}

			void fromHsv(const Hsv& in, float (&out)[3])
			{
				const float sector = (in.h - std::floor(in.h)) * 6.0f;
				const float part = sector - std::floor(sector);
				const float p = in.v * (1.0f - in.s);
				const float q = in.v * (1.0f - in.s * part);
				const float t = in.v * (1.0f - in.s * (1.0f - part));
				switch ((int)sector)
				{
					case 0:	 out[0] = in.v; out[1] = t;	   out[2] = p;	  break;
					case 1:	 out[0] = q;	out[1] = in.v; out[2] = p;	  break;
					case 2:	 out[0] = p;	out[1] = in.v; out[2] = t;	  break;
					case 3:	 out[0] = p;	out[1] = q;	   out[2] = in.v; break;
					case 4:	 out[0] = t;	out[1] = p;	   out[2] = in.v; break;
					default: out[0] = in.v; out[1] = p;	   out[2] = q;	  break;
				}
			}

			float getBrightness(const float (&color)[3])  { return color[0] * 0.3f + color[1] * 0.59f + color[2] * 0.11f; }

			// How far apart two colors are on their circle, from -0.5 to 0.5
			float getHueDistance(float a, float b)
			{
				const float difference = a - b + 1.5f;
				return difference - std::floor(difference) - 0.5f;
			}

			const float HUES[pet::NUM_COLORS] = { 0.0f, 0.0f, 0.075f, 0.15f, 0.34f, 0.48f, 0.61f, 0.76f, 0.90f, 0.58f, 0.70f, 0.0f, 0.0f };

			// The main color of a badnik, with its lighter and darker shades; what's not colorful at all counts as gray
			void findMainColor(const Bitmap& bitmap, float& outHue, bool& outGray)
			{
				static const int STEPS = 36;
				float weights[STEPS] = { 0.0f };
				int pixels = 0;
				int colorful = 0;
				for (int k = 0; k < bitmap.getPixelCount(); ++k)
				{
					const uint32 pixel = bitmap.getData()[k];
					if ((pixel >> 24) == 0)
						continue;
					++pixels;
					const Hsv color = toHsv(pixel);
					if (color.s > 0.3f && color.v > 0.2f)
					{
						++colorful;
						weights[(int)(color.h * (float)STEPS) % STEPS] += color.s * color.v;
					}
				}
				float best = -1.0f;
				for (int k = 0; k < STEPS; ++k)
				{
					float sum = 0.0f;
					for (int j = -2; j <= 2; ++j)
						sum += weights[(k + j + STEPS) % STEPS] * (float)(3 - std::abs(j));
					if (sum > best)
					{
						best = sum;
						outHue = ((float)k + 0.5f) / (float)STEPS;
					}
				}
				outGray = (colorful * 10 < pixels * 3);
			}

			uint32 recolor(uint32 pixel, Color color, float mainHue, bool isGray, float rainbow)
			{
				if (color == Color::GOLD)
				{
					const int light = std::min((int)((pixel & 0xff) * 5 + (pixel >> 8 & 0xff) * 8 + (pixel >> 16 & 0xff) * 3) / 16 + 12, 255);
					return (light < 128) ? mix(rgb(0x301800), rgb(0xe89810), light * 2) : mix(rgb(0xe89810), rgb(0xfffce0), (light - 128) * 2);
				}
				const Hsv before = toHsv(pixel);
				const float distance = getHueDistance(before.h, mainHue);
				bool affected = (before.s > 0.2f && (std::fabs(distance) < 0.14f || color == Color::RAINBOW));
				Hsv after = before;
				if (isGray && before.s <= 0.3f && before.v > 0.2f && before.v < 0.95f)
				{
					affected = true;
					after.s = 0.62f;
				}
				if (!affected)
					return pixel;			// Eyes, metal and other parts stay as they are
				float result[3];
				if (color == Color::SNOW)
				{
					after.h = HUES[(int)color];
					after.s *= 0.22f;
					after.v = std::min(before.v * 0.45f + 0.55f, 1.0f);
					fromHsv(after, result);
				}
				else if (color == Color::SHADOW)
				{
					after.h = HUES[(int)color];
					after.s = std::min(after.s * 0.4f, 0.35f);
					after.v = before.v * 0.45f + 0.04f;
					fromHsv(after, result);
				}
				else
				{
					after.h = (color == Color::RAINBOW) ? rainbow : (HUES[(int)color] + ((before.s > 0.2f) ? distance * 0.5f : 0.0f));
					if (color == Color::RAINBOW)
						after.s = std::max(after.s, 0.65f);
					fromHsv(after, result);
					// It shouldn't look a lot darker or lighter than before
					const float original[3] = { (float)(pixel & 0xff) / 255.0f, (float)(pixel >> 8 & 0xff) / 255.0f, (float)(pixel >> 16 & 0xff) / 255.0f };
					const float factor = 1.0f + (getBrightness(original) / std::max(getBrightness(result), 0.004f) - 1.0f) * 0.35f;
					for (float& part : result)
						part = saturate(part * factor);
				}
				return (pixel & 0xff000000) | ((uint32)(result[2] * 255.0f) << 16) | ((uint32)(result[1] * 255.0f) << 8) | (uint32)(result[0] * 255.0f);
			}

			struct Drawing
			{
				int mWidth;
				int mHeight;
				const char* mRows[12];
			};
			// They sit on the head with the middle of their last row
			const Drawing HATS[pet::NUM_HATS] =
			{
				{ 0, 0, { } },
				{ 11, 6, {			// Bow
					".KK.....KK.",
					"KPPKKKKKPPK",
					"KPHPKPKPHPK",
					"KPPPKPKPPPK",
					"KPPKKKKKPPK",
					".KK.....KK." } },
				{ 9, 11, {			// Party hat
					"...YWY...",
					"...YYY...",
					"....K....",
					"...KBK...",
					"...KBK...",
					"..KBWBK..",
					"..KBBBK..",
					".KYBBBYK.",
					".KBBWBBK.",
					"KBWBBBYBK",
					"KKKKKKKKK" } },
				{ 9, 11, {			// Flower
					"..KK.KK..",
					".KWWKWWK.",
					".KWWWWWK.",
					"KKWYYYWKK",
					"KWWYOYWWK",
					"KKWYYYWKK",
					".KWWWWWK.",
					".KWWKWWK.",
					"..KKGKK..",
					"....GK...",
					"....GK..." } },
				{ 13, 10, {			// Top hat
					"...KKKKKKK...",
					"...KDLDDDK...",
					"...KDLDDDK...",
					"...KDLDDDK...",
					"...KDLDDDK...",
					"...KrRRRrK...",
					"...KrRRRrK...",
					".KKKKKKKKKKK.",
					"KDLLDDDDDDDDK",
					".KKKKKKKKKKK." } },
				{ 11, 8, {			// Crown
					"K....K....K",
					"KY..KYK..YK",
					"KYK.KYK.KYK",
					"KYYKYWYKYYK",
					"KYYYWYYYYYK",
					"KYRYYBYYRYK",
					"KOOOOOOOOOK",
					".KKKKKKKKK." } },
				{ 14, 9, {			// Santa's hat
					".....RRRR.....",
					"...RHHRRRRR...",
					"..RHRRRRRRRR..",
					"..RHRRRRRrRRr.",
					"..RRRRRRrr.WWW",
					".WWWWWWWWWWWWW",
					"WWWWWWWWWWWwWw",
					"WWWWWWWWWWWWw.",
					".wwwwwwwwwww.." } },
				{ 11, 8, {			// Halo, floating above the head
					"..OYYYYYO..",
					"OYW.....YYO",
					"OYY.....WYO",
					"..OYYYYYO..",
					"...........",
					"...........",
					"...........",
					"..........." } }
			};

			const Drawing THINGS[(int)PetThing::_NUM] =
			{
				{ 9, 8, {			// HEART
					".KKK.KKK.",
					"KRRRKRRRK",
					"KRHRRRRRK",
					"KRRRRRRrK",
					".KRRRRrK.",
					"..KRRrK..",
					"...KrK...",
					"....K...." } },
				{ 5, 5, {			// HEART_SMALL
					".R.R.",
					"RHRRR",
					"RRRRr",
					".RRr.",
					"..r.." } },
				{ 6, 6, {			// SLEEP
					"WWWWWK",
					"KKKWWK",
					"..WWK.",
					".WWK..",
					"WWWWWK",
					"KKKKKK" } },
				{ 5, 9, {			// SURPRISE
					"KKKKK",
					"KYYYK",
					"KYYYK",
					"KYYYK",
					"KKYKK",
					".KKK.",
					"KYYYK",
					"KYYYK",
					"KKKKK" } },
				{ 7, 8, {			// NOTE
					"..KKKKK",
					"..KWWWK",
					"..KWKWK",
					"..KWKWK",
					"KKKWKWK",
					"KWWWWWK",
					"KWWWWWK",
					"KKKKKKK" } },
				{ 9, 9, {			// RING
					"..KKKKK..",
					".KYWYYYK.",
					"KYWKKKYYK",
					"KWK...KYK",
					"KYK...KOK",
					"KYK...KOK",
					"KYYKKKOOK",
					".KYYOOOK.",
					"..KKKKK.." } },
				{ 5, 5, {			// STAR
					"..W..",
					"..Y..",
					"WYWYW",
					"..Y..",
					"..W.." } },
				{ 11, 11, {			// BUBBLE
					"...CCCCC...",
					".CC.....CC.",
					".C.WW....C.",
					"C.WW......C",
					"C.W.......C",
					"C.........C",
					"C.........C",
					"C.......W.C",
					".C.....W.C.",
					".CC.....CC.",
					"...CCCCC..." } },
				{ 11, 11, {			// SHIELD
					"...BBBBB...",
					".BBCCCCCBB.",
					".BCWWC.CCB.",
					"BCWW....CCB",
					"BCW......CB",
					"BCC.....CCB",
					"BC......CCB",
					"BCC....CWCB",
					".BCC.CCWCB.",
					".BBCCCCCBB.",
					"...BBBBB..." } }
			};

			uint32 getInk(char letter)
			{
				switch (letter)
				{
					case 'K':  return rgb(0x181020);
					case 'W':  return rgb(0xfcfcfc);
					case 'w':  return rgb(0xa8a8d0);
					case 'R':  return rgb(0xfc2424);
					case 'H':  return rgb(0xfcb0b0);
					case 'r':  return rgb(0xa80010);
					case 'P':  return rgb(0xfc4890);
					case 'Y':  return rgb(0xfcd800);
					case 'O':  return rgb(0xd87800);
					case 'B':  return rgb(0x3078fc);
					case 'C':  return rgb(0x90e0fc);
					case 'G':  return rgb(0x20a828);
					case 'D':  return rgb(0x303048);
					case 'L':  return rgb(0x7880a8);
				}
				return 0;
			}

			void paint(const Drawing& drawing, Bitmap& bitmap, int left, int top)
			{
				for (int y = 0; y < drawing.mHeight; ++y)
				{
					for (int x = 0; x < drawing.mWidth; ++x)
					{
						const uint32 color = getInk(drawing.mRows[y][x]);
						if (color != 0 && left + x >= 0 && top + y >= 0 && left + x < bitmap.getWidth() && top + y < bitmap.getHeight())
							bitmap.setPixel(left + x, top + y, color);
					}
				}
			}
		}


		uint32 getPetSwatch(Color color)
		{
			switch (color)
			{
				case Color::NORMAL:	return 0;
				case Color::SNOW:	return rgb(0xe8f0ff);
				case Color::SHADOW:	return rgb(0x383448);
				case Color::GOLD:	return rgb(0xffc828);
				default:			break;
			}
			Hsv hsv;
			hsv.h = HUES[(int)color];
			hsv.s = 0.85f;
			hsv.v = 0.95f;
			float result[3];
			fromHsv(hsv, result);
			return 0xff000000 | ((uint32)(result[2] * 255.0f) << 16) | ((uint32)(result[1] * 255.0f) << 8) | (uint32)(result[0] * 255.0f);
		}

		const Bitmap& getPetThing(PetThing thing)
		{
			static Bitmap bitmaps[(int)PetThing::_NUM];
			Bitmap& bitmap = bitmaps[(int)thing];
			if (bitmap.empty())
			{
				const Drawing& drawing = THINGS[(int)thing];
				bitmap.create(drawing.mWidth, drawing.mHeight, 0);
				paint(drawing, bitmap, 0, 0);
			}
			return bitmap;
		}

		Bitmap makeHatIcon(Hat hat)
		{
			const Drawing& drawing = HATS[std::min((int)hat, pet::NUM_HATS - 1)];
			Bitmap bitmap;
			if (drawing.mWidth > 0)
			{
				bitmap.create(drawing.mWidth, drawing.mHeight, 0);
				paint(drawing, bitmap, 0, 0);
			}
			return bitmap;
		}

		Bitmap makeHalfSize(const Bitmap& bitmap)
		{
			Bitmap half;
			const int width = (bitmap.getWidth() + 1) / 2;
			const int height = (bitmap.getHeight() + 1) / 2;
			half.create(width, height, 0);
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					uint32 sums[3] = { 0 };
					uint32 count = 0;
					for (int k = 0; k < 4; ++k)
					{
						const int sourceX = x * 2 + (k & 1);
						const int sourceY = y * 2 + (k >> 1);
						const uint32 pixel = (sourceX < bitmap.getWidth() && sourceY < bitmap.getHeight()) ? bitmap.getPixel(sourceX, sourceY) : 0;
						if ((pixel >> 24) == 0)
							continue;
						++count;
						for (int part = 0; part < 3; ++part)
							sums[part] += (pixel >> (part * 8)) & 0xff;
					}
					if (count >= 2)
						half.setPixel(x, y, 0xff000000 | ((sums[2] / count) << 16) | ((sums[1] / count) << 8) | (sums[0] / count));
				}
			}
			return half;
		}


		void PetPicture::recolorFrame(Bitmap& bitmap) const
		{
			if (mLook.mColor == Color::NORMAL)
				return;
			for (int y = 0; y < bitmap.getHeight(); ++y)
			{
				for (int x = 0; x < bitmap.getWidth(); ++x)
				{
					const uint32 pixel = bitmap.getPixel(x, y);
					if ((pixel >> 24) != 0)
						bitmap.setPixel(x, y, recolor(pixel, mLook.mColor, mHue, mIsGray, (float)y / (float)bitmap.getHeight() + (float)x * 0.006f));
				}
			}
		}

		Bitmap makeSpark(int frame)
		{
			Bitmap bitmap;
			bitmap.create(n3dsspark::WIDTH, n3dsspark::HEIGHT, 0);
			for (int y = 0; y < n3dsspark::HEIGHT; ++y)
			{
				for (int x = 0; x < n3dsspark::WIDTH; ++x)
					bitmap.setPixel(x, y, n3dsspark::getPixel(frame, x, y));
			}
			return bitmap;
		}

		bool PetPicture::isOwnColor(pet::Color color) const
		{
			if (!isReady() || color == Color::NORMAL || color > Color::SHADOW)
				return false;
			if (color == Color::SNOW || color == Color::SHADOW)
				return mIsGray && color == Color::SNOW;
			// The one of the swatches that's the closest
			int best = 1;
			for (int k = (int)Color::RED; k <= (int)Color::PINK; ++k)
			{
				if (std::fabs(getHueDistance(HUES[k], mHue)) < std::fabs(getHueDistance(HUES[best], mHue)))
					best = k;
			}
			return !mIsGray && (int)color == best;
		}

		void PetPicture::set(const pet::Look& look, bool onlyBody)
		{
			if (mLook == look && mOnlyBody == onlyBody && mPrepared > 0)
				return;
			mLook = look;
			mOnlyBody = onlyBody;
			mBadnik.set(look.mKind, onlyBody);
			mPrepared = 0;
		}

		void PetPicture::release()
		{
			mLook = pet::Look();
			mBadnik.set(-1);
			mPrepared = 0;
			for (Bitmap& frame : mFrames)
				frame = Bitmap();
		}

		bool PetPicture::prepare()
		{
			if (!mLook.isValid() || mPrepared >= 2)
				return false;
			while (mBadnik.mPrepared <= mPrepared && mBadnik.prepare()) {}		// They stay for the next color
			const Bitmap& source = mBadnik.mFrames[mPrepared];
			if (source.empty())
			{
				mFrames[mPrepared] = Bitmap();
				++mPrepared;
				return true;
			}
			const Vec2i origin = mBadnik.mOrigins[mPrepared];
			if (mPrepared == 0)
			{
				findMainColor(source, mHue, mIsGray);
				mBodySize = Vec2i(source.getWidth(), source.getHeight());
				mBottom = 0;
				for (int y = 0; y < source.getHeight(); ++y)
				{
					for (int x = 0; x < source.getWidth(); ++x)
					{
						if ((source.getPixel(x, y) >> 24) != 0)
							mBottom = y + 1 - origin.y;
					}
				}
				if (!getBadnikHead(mLook.mKind, 0, mHead))
				{
					// The highest point near the middle
					mHead = Vec2i(source.getWidth() / 2 - origin.x, 0);
					for (int y = source.getHeight() - 1; y >= 0; --y)
					{
						if ((source.getPixel(source.getWidth() / 2, y) >> 24) != 0)
							mHead.y = y - origin.y;
					}
				}
			}

			// With some room around it, for the hat
			const Vec2i margin(8, 12);
			Bitmap& target = mFrames[mPrepared];
			target.create(source.getWidth() + margin.x * 2, source.getHeight() + margin.y, 0);
			for (int y = 0; y < source.getHeight(); ++y)
			{
				for (int x = 0; x < source.getWidth(); ++x)
				{
					const uint32 pixel = source.getPixel(x, y);
					if ((pixel >> 24) != 0)
						target.setPixel(margin.x + x, margin.y + y, (mLook.mColor == Color::NORMAL) ? pixel : recolor(pixel, mLook.mColor, mHue, mIsGray, (float)y / (float)source.getHeight() + (float)x * 0.006f + (float)mPrepared * 0.06f));
				}
			}
			mOrigins[mPrepared] = origin + margin;
			const Drawing& hat = HATS[(int)mLook.mHat];
			if (hat.mWidth > 0)
			{
				Vec2i head = mHead;
				getBadnikHead(mLook.mKind, mPrepared, head);
				const Vec2i place = mOrigins[mPrepared] + head;
				paint(hat, target, clamp(place.x - hat.mWidth / 2, 0, target.getWidth() - hat.mWidth), std::max(place.y - hat.mHeight + ((mLook.mHat == Hat::SANTA) ? 3 : (mLook.mHat == Hat::BOW) ? 1 : 2), 0));
			}
			++mPrepared;
			return true;
		}
	}
}

#endif
