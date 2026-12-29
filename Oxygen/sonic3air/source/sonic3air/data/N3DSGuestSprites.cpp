/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: stored pictures of modded characters for those who play as them
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSGuestSprites.h"

#include "oxygen/application/Configuration.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSGuests.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/resources/SpriteCollection.h"


namespace n3ds
{
	namespace guestsprites
	{
		namespace
		{
			std::string gName;					// Of the look they were last searched for
			bool gIsHere = false;
			guests::Guest gGuest;
			uint64 gKeys[guests::NUM_FRAMES] = { 0 };

			bool load(const Look& look, guests::Guest& outGuest)
			{
				if (look.mName.empty())
					return false;
				guests::prepare(WString(Configuration::instance().mAppDataPath).toStdString() + "guests/");
				if (guests::load(guests::getId(look.mName), outGuest))
					return true;
				// The mods have all kinds of names for the same one
				const std::string known = guests::findName(look.mName, look.mName);
				return !known.empty() && known != look.mName && guests::load(guests::getId(known), outGuest);
			}

			void paint(Bitmap& bitmap, const guests::Frame& frame, const Recti& part)
			{
				bitmap.create(part.width, part.height, 0);
				for (int y = 0; y < part.height; ++y)
				{
					for (int x = 0; x < part.width; ++x)
					{
						const int fromX = part.x + x;
						const int fromY = part.y + y;
						if (fromX < 0 || fromY < 0 || fromX >= frame.mWidth || fromY >= frame.mHeight)
							continue;
						const size_t index = (size_t)(fromX + fromY * frame.mWidth);
						const uint8 pixel = (index < frame.mPixels.size()) ? frame.mPixels[index] : 0;
						if (pixel != 0 && pixel < gGuest.mPalette.size())
							bitmap.setPixel(x, y, gGuest.mPalette[pixel] | 0xff000000);
					}
				}
			}

			uint64 getKey(int number)
			{
				if (gGuest.mFrames[number].mPixels.empty())
					number = guests::STAND;
				uint64& key = gKeys[number];
				if (key != 0 && SpriteCollection::instance().hasSprite(key))
					return key;
				const guests::Frame& frame = gGuest.mFrames[number];
				if (frame.mPixels.empty())
					return 0;
				key = rmx::getMurmur2_64(String(0, "n3ds_guest_%d", number));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				paint(sprite.accessBitmap(), frame, Recti(0, 0, frame.mWidth, frame.mHeight));
				sprite.mOffset = Vec2i(-frame.mOriginX, -frame.mOriginY);
				++item.mChangeCounter;
				return key;
			}

			// The guests' pictures for walking start with Sonic's 7 and 8. He's got them in four directions, 45 degrees apart
			int getFrame(uint16 sprite, uint16 frameNumber, int& outTurns)
			{
				outTurns = 0;
				if (sprite >= 0x102)						// Peel-out
					return guests::WALK + ((frameNumber / 3) & 7);
				if (sprite >= 0x100)						// Drop dash
					return guests::ROLL + ((frameNumber / 2) & 3);
				if (sprite >= 0x01 && sprite <= 0x20)
				{
					outTurns = (sprite - 1) / 8;
					return guests::WALK + (((sprite - 1) & 7) + 2) % 8;
				}
				if (sprite >= 0x21 && sprite <= 0x30)		// Running: there's only one or the other of it and rolling
				{
					outTurns = (sprite - 0x21) / 4;
					return guests::WALK + ((frameNumber / 2) & 7);
				}
				if (sprite >= 0x96 && sprite <= 0x9a)
					return guests::ROLL + ((frameNumber / 2) & 3);
				if (sprite >= 0x86 && sprite <= 0x8b)		// Spin dash
					return guests::ROLL + (frameNumber & 3);
				if (sprite == 0x9b || sprite == 0x9c)
					return guests::DUCK;
				if (sprite == 0x8d || sprite == 0x8e)
					return guests::HURT;
				if (sprite >= 0xb6 && sprite <= 0xb9)		// Pushing something
					return guests::WALK + ((frameNumber / 8) & 7);
				return guests::STAND;
			}
		}


		bool prepare(const Look& look)
		{
			if (!gName.empty() && gName == look.mName)
				return gIsHere;
			gName = look.mName;
			for (uint64& key : gKeys)
				key = 0;
			gIsHere = load(look, gGuest);
			if (!gIsHere)
				gGuest = guests::Guest();
			return gIsHere;
		}

		bool isReady(const Look& look)
		{
			return gIsHere && gName == look.mName;
		}

		bool draw(const Look& look, const Vec2i& position, uint16 animationSprite, uint8 flags, uint16 frameNumber, const Color& color, const Color& offscreenColor, uint64 spriteTag)
		{
			if (!isReady(look))
				return false;
			int turns = 0;
			const int number = getFrame(animationSprite, frameNumber, turns);
			const uint64 key = getKey(number);
			if (key == 0)
				return true;

			Vec2i place = position;
			Color tint = color;
			float scale = 1.0f;
			if (offscreenColor.a > 0.0f)
			{
				const Vec2i screen = VideoOut::instance().getScreenSize();
				const float rx = (float)place.x / (float)(screen.x - 1) * 2.0f - 1.0f;
				const float ry = (float)place.y / (float)(screen.y - 1) * 2.0f - 1.0f;
				const float outside = std::max(std::abs(rx), std::abs(ry)) / 0.95f;
				if (outside > 1.0f)
				{
					place.x = roundToInt((1.0f + rx / outside) / 2.0f * (float)(screen.x - 1));
					place.y = roundToInt((1.0f + ry / outside) / 2.0f * (float)(screen.y - 1));
					tint = offscreenColor;
					scale = 0.4f;
				}
			}
			const bool outside = (scale < 1.0f);
			const bool mirrored = (((flags >> 1) ^ flags) & 0x01) != 0;
			const float angle = outside ? 0.0f : (float)turns * PI_FLOAT / 4.0f * (mirrored ? 1.0f : -1.0f);
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			spriteManager.setSpriteTagWithPosition(spriteTag, place);
			spriteManager.drawCustomSprite(key, place, 0, (flags & 0x43) | (outside ? 0x40 : 0), outside ? 0xe000 : 0x9eff, tint, angle, scale);
			spriteManager.clearSpriteTag();
			return true;
		}

		bool getPortrait(const Look& look, Bitmap& outBitmap)
		{
			const int SIZE = 22;
			guests::Guest guest;
			if (!load(look, guest))
				return false;
			const guests::Frame& frame = guest.mFrames[guests::STAND];
			if (frame.mPixels.size() < (size_t)frame.mWidth * frame.mHeight)
				return false;
			int sum = 0;
			int count = 0;
			for (int y = 0; y < std::min<int>(SIZE, frame.mHeight); ++y)
			{
				for (int x = 0; x < frame.mWidth; ++x)
				{
					if (frame.mPixels[x + y * frame.mWidth] != 0)
					{
						sum += x;
						++count;
					}
				}
			}
			if (count == 0)
				return false;
			std::swap(gGuest, guest);
			paint(outBitmap, gGuest.mFrames[guests::STAND], Recti(sum / count - SIZE / 2, 0, SIZE, SIZE));
			std::swap(gGuest, guest);
			return true;
		}
	}
}

#endif
