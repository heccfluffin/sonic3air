/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik's faces for the Sonic Gear (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearFaces.h"
#include "sonic3air/menu/N3DSRomSprites.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using romsprites::ArtLoad;

			SpriteFrame gFrames[(int)Mood::_NUM];
			bool gTried[(int)Mood::_NUM] = { false };
			Bitmap gIcons[(int)Mood::_NUM];

			bool contains(const std::string& text, const char* const* words, int count)
			{
				for (int k = 0; k < count; ++k)
				{
					if (text.find(words[k]) != std::string::npos)
						return true;
				}
				return false;
			}
		}


		const SpriteFrame* getRobotnik(Mood mood)
		{
			const int index = (int)mood;
			SpriteFrame& frame = gFrames[index];
			if (!gTried[index])
			{
				gTried[index] = true;
				// See boss_fbz2.lemon for the dome, and boss_dez2.lemon where he stands and watches
				const bool onFoot = (mood >= Mood::STANDING);
				romsprites::RomSprite sprite;
				sprite.mLoads[0].mType = ArtLoad::Type::PATTERN_LOADING_CUE;
				sprite.mLoads[0].mAddress = onFoot ? 0x76 : 0x6f;
				sprite.mPaletteLine1 = onFoot ? 0x069e80 : 0x070f94;
				sprite.mParts[0].mMapping = onFoot ? 0x06847c : 0x068454;
				sprite.mParts[0].mAttributes = onFoot ? 0x8466 : 0x0430;
				sprite.mParts[0].mFrame = (uint8)(index % 4);
				sprite.mParts[0].mPriority = 0x200;
				if (!romsprites::draw(sprite, false, frame.mBitmap, &frame.mOrigin))
				{
					RMX_LOG_INFO("Gear: Robotnik's face " << index << " could not be drawn from the ROM");
					frame.mBitmap = Bitmap();
				}
			}
			return frame.mBitmap.empty() ? nullptr : &frame;
		}

		Mood getMoodOf(const std::string& words)
		{
			static const char* const SHOCK[] = { "NO!", "No!", "oh no", "Oh no", "Hands off", "How DARE", "ALARM", "RUINED", "?!", "robbing", "It got away", "He got away", "Careful", "Sniff", "PINK", "Too late", "need", "Come back with" };
			static const char* const JOY[] = { "Hoho", "HOHO", "Ho ho", "Hehe", "SOLD", "Sold", "GENIUS", "genius", "JACKPOT", "YES", "ours", "Enjoy", "Ha!", "Well done", "Good", "PERFECT", "interest" };
			if (contains(words, JOY, (int)(sizeof(JOY) / sizeof(JOY[0]))))
				return Mood::HAPPY;
			return contains(words, SHOCK, (int)(sizeof(SHOCK) / sizeof(SHOCK[0]))) ? Mood::SHOCKED : Mood::SLY;
		}

		const Bitmap& getRobotnikIcon(Mood mood)
		{
			// The head and as much of the mustache as there's room for
			Bitmap& icon = gIcons[(int)mood];
			const SpriteFrame* frame = getRobotnik(mood);
			if (icon.empty() && nullptr != frame)
			{
				icon.create(24, 16, 0);
				for (int y = 0; y < 16; ++y)
				{
					for (int x = 0; x < icon.getWidth(); ++x)
					{
						const int fromX = frame->mOrigin.x - icon.getWidth() / 2 + x;
						if (fromX >= 0 && fromX < frame->mBitmap.getWidth() && y < frame->mBitmap.getHeight())
							icon.setPixel(x, y, frame->mBitmap.getPixel(fromX, y));
					}
				}
			}
			return icon;
		}
	}
}

#endif
