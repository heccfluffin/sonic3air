/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: who can walk around on the pages of the Sonic Gear (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/menu/N3DSRomSprites.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			const Moves MOVES[3] =
			{
				{ 0xba, 0x9c, 0x8d, { 7, 8, 1, 2, 3, 4, 5, 6 }, { 0x21, 0x22, 0x23, 0x24 }, { 0x97, 0x98, 0x99, 0x9a }, { 0x86, 0x87, 0x86, 0x88, 0x86, 0x89, 0x86, 0x8a, 0x86, 0x8b }, { 0xb2, 0xb1, 0xb2, 0xb3 }, { 0x96, 0x96 } },
				{ 0xad, 0x99, 0x8a, { 7, 8, 1, 2, 3, 4, 5, 6 }, { 0x21, 0x22, 0x23, 0x24 }, { 0x96, 0x97, 0x98, 0x97 }, { 0x86, 0x87, 0x88, 0x86, 0x87, 0x88, 0x86, 0x87, 0x88, 0x87 }, { 0x9a, 0x9b, 0x9a, 0x9b }, { 0xa0, 0xa0 } },
				{ 0x56, 0x9c, 0x8d, { 7, 8, 1, 2, 3, 4, 5, 6 }, { 0x21, 0x22, 0x23, 0x24 }, { 0x96, 0x97, 0x98, 0x99 }, { 0x86, 0x87, 0x86, 0x88, 0x86, 0x89, 0x86, 0x8a, 0x86, 0x8b }, { 0xb3, 0xb2, 0xb3, 0xb4 }, { 0xc0, 0xcb } }
			};

			struct Art
			{
				uint32 mPieces;
				uint32 mSource;
				uint32 mMapping;
				uint32 mPalette;
			};
			const uint32 KNUCKLES_COLORS = 0x0a8afc;
			const Art ARTS[3] =
			{
				{ 0x148182, 0x100000, 0x146620, 0 },
				{ 0x14a08a, 0x3200e0, 0x148eb8, 0 },
				{ 0x14bd0a, 0x1200e0, 0x14a8d6, KNUCKLES_COLORS }
			};
			const Art TAILS_ART = { 0x344d74, 0x336620, 0x344bb8, 0 };		// An object of their own
			const uint8 TAILS_FRAMES[7] = { 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28 };		// The last two are for flying

			bool drawFrame(const Art& art, SpriteFrame& frame)
			{
				RomSprite sprite = { { { ArtLoad::Type::CHARACTER_FRAME, art.mPieces, frame.mFrame, art.mSource } }, 0x0a8a3c, { { art.mMapping, 0x0000, (uint8)frame.mFrame, 0, 0, 0x100 } } };
				sprite.mPaletteLine0 = art.mPalette;
				if (romsprites::draw(sprite, false, frame.mBitmap, &frame.mOrigin))
					return true;
				RMX_LOG_INFO("Gear: frame " << rmx::hexString(frame.mFrame, 2) << " could not be drawn from the ROM");
				frame.mBitmap = Bitmap();
				return false;
			}
		}


		const Moves& getMoves(Character character)
		{
			return MOVES[(int)character];
		}

		void Actor::set(Character character, bool withMoves, const std::string& extraCharacter)
		{
			release();
			mExtraCharacter = extraCharacter;
			mCharacter = character;
			const Moves& moves = getMoves(character);
			const auto add = [this](const uint8* frames, size_t count)
			{
				for (size_t k = 0; k < count; ++k)
				{
					const uint8 number = frames[k];
					if (std::any_of(mFrames.begin(), mFrames.end(), [number](const SpriteFrame& frame) { return frame.mFrame == number; }))
						continue;
					mFrames.emplace_back();
					mFrames.back().mFrame = number;
				}
			};
			add(&moves.mStand, 1);
			add(moves.mWalk, 8);
			add(moves.mRun, 4);
			add(moves.mCheer, 4);
			add(&moves.mHurt, 1);
			if (withMoves)
			{
				add(&moves.mDuck, 1);
				add(moves.mRoll, 4);
				add(moves.mCharge, 10);
				add(moves.mSpecial, 2);
			}
			if (character == Character::TAILS)
			{
				for (const uint8 number : TAILS_FRAMES)
				{
					mTails.emplace_back();
					mTails.back().mFrame = number;
				}
			}
		}

		void Actor::release()
		{
			mPrepared = 0;
			mFrames = std::vector<SpriteFrame>();
			mTails = std::vector<SpriteFrame>();
		}

		bool Actor::prepare()
		{
			if (mPrepared < mFrames.size())
			{
				SpriteFrame& frame = mFrames[mPrepared];
				if (mExtraCharacter.empty() || !extrachars::drawFrame(mExtraCharacter, frame.mFrame, frame.mBitmap, frame.mOrigin))
					drawFrame(ARTS[(int)mCharacter], frame);
				const Bitmap& bitmap = frame.mBitmap;
				frame.mBottom = 0;
				for (int k = bitmap.getPixelCount() - 1; k >= 0 && frame.mBottom == 0; --k)
				{
					if ((bitmap.getData()[k] >> 24) != 0)
						frame.mBottom = k / bitmap.getWidth() - frame.mOrigin.y;
				}
				bool found = false;
				for (int row = 0; row < bitmap.getHeight() && !found; ++row)
				{
					// Not just the tip of a spike
					int first = -1;
					int last = -1;
					for (int x = 0; x < bitmap.getWidth(); ++x)
					{
						if ((bitmap.getPixel(x, row) >> 24) == 0)
							continue;
						first = (first < 0) ? x : first;
						last = x;
					}
					found = (first >= 0 && last - first >= 5);
					if (found)
						frame.mTop = Vec2i((first + last + 1) / 2, row) - frame.mOrigin;
				}
			}
			else if (mPrepared < mFrames.size() + mTails.size())
				drawFrame(TAILS_ART, mTails[mPrepared - mFrames.size()]);
			else
				return false;
			++mPrepared;
			return true;
		}

		void Actor::draw(Canvas& canvas, int x, int y, uint8 frame, bool flip, int size, int flash, uint32 tint) const
		{
			for (const SpriteFrame& other : mFrames)
			{
				if (other.mFrame == frame)
				{
					drawSprite(canvas, other, x, y, flip, flash, size, tint);
					return;
				}
			}
		}

		const SpriteFrame* Actor::getFrame(uint8 frame) const
		{
			for (const SpriteFrame& other : mFrames)
			{
				if (other.mFrame == frame && !other.mBitmap.empty())
					return &other;
			}
			return nullptr;
		}

		const SpriteFrame* Actor::getTails(int tick, bool flying) const
		{
			const size_t index = (size_t)(flying ? (5 + (tick / 2) % 2) : ((tick / 8) % 5));
			return (index < mTails.size() && !mTails[index].mBitmap.empty()) ? &mTails[index] : nullptr;
		}

		int Actor::getBottom(uint8 frame) const
		{
			for (const SpriteFrame& other : mFrames)
			{
				if (other.mFrame == frame)
					return other.mBottom;
			}
			return 0;
		}

		Vec2i Actor::getTop(uint8 frame) const
		{
			for (const SpriteFrame& other : mFrames)
			{
				if (other.mFrame == frame)
					return other.mTop;
			}
			return Vec2i(0, -16);
		}

		void Actor::drawTails(Canvas& canvas, int x, int y, int tick, bool flying, bool flip) const
		{
			if (!mTails.empty())
				drawSprite(canvas, mTails[flying ? (5 + (tick / 2) % 2) : ((tick / 8) % 5)], x, y, flip);
		}

		bool drawCritter(bool isFlicky, uint8 frame, SpriteFrame& outFrame)
		{
			const RomSprite sprite = { { { ArtLoad::Type::NEMESIS, isFlicky ? 0x1931d6u : 0x1935a8u, 0 } }, 0x0a8a3c, { { isFlicky ? 0x02cebau : 0x02ced8u, 0x0000, frame, 0, 0, 0x100 } } };
			return romsprites::draw(sprite, false, outFrame.mBitmap, &outFrame.mOrigin);
		}

		bool drawMonitor(uint8 frame, SpriteFrame& outFrame)
		{
			const RomSprite sprite = { { { ArtLoad::Type::NEMESIS, 0x190f4a, 0x9880 } }, 0x0a8a3c, { { 0x01dba2, 0x04c4, frame, 0, 0, 0x100 } } };
			return romsprites::draw(sprite, false, outFrame.mBitmap, &outFrame.mOrigin);
		}

		void drawSprite(Canvas& canvas, const Bitmap& bitmap, int left, int top, bool flip, int flash, int size, uint32 tint)
		{
			if (size == 2 && flash <= 0 && tint == 0)
			{
				canvas.drawRows(bitmap, 0, bitmap.getHeight(), left, top, nullptr, flip);
				return;
			}
			const int width = bitmap.getWidth();
			const auto finish = [&](uint32 pixel)
			{
				if (tint != 0)
				{
					const int light = std::min((int)((pixel & 0xff) * 5 + (pixel >> 8 & 0xff) * 8 + (pixel >> 16 & 0xff) * 3) / 16 + 12, 255);
					pixel = (light < 128) ? mix(mix(rgb(0x000000), tint, 50), tint, light * 2) : mix(tint, rgb(0xfffcf0), (light - 128) * 2);
				}
				return (flash > 0) ? mix(pixel, rgb(0xfcfcfc), flash) : pixel;
			};
			if (size == 1)
			{
				// Each pixel is made of four
				for (int y = 0; y + 1 < bitmap.getHeight(); y += 2)
				{
					const uint32* rows[2] = { bitmap.getPixelPointer(0, y), bitmap.getPixelPointer(0, y + 1) };
					for (int x = 0; x + 1 < width; x += 2)
					{
						uint32 red = 0, green = 0, blue = 0, count = 0;
						for (int k = 0; k < 4; ++k)
						{
							const uint32 pixel = rows[k >> 1][x + (k & 1)];
							if ((pixel >> 24) == 0)
								continue;
							red += pixel & 0xff;
							green += pixel >> 8 & 0xff;
							blue += pixel >> 16 & 0xff;
							++count;
						}
						if (count >= 2)
							canvas.blend(left + (flip ? ((width - 1 - x) / 2) : (x / 2)), top + y / 2, finish(0xff000000 | (blue / count << 16) | (green / count << 8) | (red / count)), 255);
					}
				}
				return;
			}
			if (size == 4)
			{
				// Twice as large, with the edges rounded off: each corner takes the color of its neighbors if these two are the same
				const int height = bitmap.getHeight();
				for (int y = 0; y < height; ++y)
				{
					const uint32* row = bitmap.getPixelPointer(0, y);
					const uint32* above = bitmap.getPixelPointer(0, std::max(y - 1, 0));
					const uint32* below = bitmap.getPixelPointer(0, std::min(y + 1, height - 1));
					for (int x = 0; x < width; ++x)
					{
						const uint32 middle = row[x];
						const uint32 a = above[x];
						const uint32 b = below[x];
						const uint32 l = row[std::max(x - 1, 0)];
						const uint32 r = row[std::min(x + 1, width - 1)];
						if ((middle >> 24) == 0 && ((a | b) >> 24) == 0)
							continue;
						const bool different = (a != b && l != r);
						const uint32 corners[4] = { (different && l == a) ? a : middle, (different && r == a) ? a : middle, (different && l == b) ? b : middle, (different && r == b) ? b : middle };
						for (int k = 0; k < 4; ++k)
						{
							if ((corners[k] >> 24) != 0)
								canvas.blend(left + (flip ? (width * 2 - 1 - x * 2 - (k & 1)) : (x * 2 + (k & 1))), top + y * 2 + (k >> 1), finish(corners[k]), 255);
						}
					}
				}
				return;
			}
			const int scale = std::max(size / 2, 1);
			for (int y = 0; y < bitmap.getHeight(); ++y)
			{
				const uint32* pixels = bitmap.getPixelPointer(0, y);
				for (int x = 0; x < width; ++x)
				{
					uint32 pixel = pixels[flip ? (width - 1 - x) : x];
					if ((pixel >> 24) == 0)
						continue;
					pixel = finish(pixel);
					for (int k = 0; k < scale * scale; ++k)
						canvas.blend(left + x * scale + k % scale, top + y * scale + k / scale, pixel, 255);
				}
			}
		}

		void drawSprite(Canvas& canvas, const SpriteFrame& frame, int x, int y, bool flip, int flash, int size, uint32 tint)
		{
			if (!frame.mBitmap.empty())
				drawSprite(canvas, frame.mBitmap, x - (flip ? (frame.mBitmap.getWidth() - frame.mOrigin.x) : frame.mOrigin.x) * size / 2, y - frame.mOrigin.y * size / 2, flip, flash, size, tint);
		}
	}
}

#endif
