/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Badnik Radar in the Sonic Gear (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSPetArt.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using badniks::Info;
			using badniks::Rarity;
			using gearsounds::Sound;
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			const int SEARCH_TICKS = 26;
			const float LOCK_STEP = 1.0f / 38.0f;		// Two and a half seconds with the finger on it
			const float REACH = 20.0f;
			const float SCOPE_MARGIN = 14.0f;			// The blip stays that far away from the edge

			// How the game puts each of them together. The frames are those of its own animations
			enum class Layer : uint8 { NONE, BEHIND, FRONT };
			struct Part
			{
				uint8 mFrames[2];
				int16 mX;
				int16 mY;
				Layer mLayer;
				bool mFlipped = false;
				uint16 mAttributes = 0;		// If they aren't the same: other colors, or tiles
				uint32 mMapping = 0;		// If it isn't the same
			};
			struct Look
			{
				ArtLoad mLoad;
				uint32 mPalette;
				uint32 mMapping;
				uint16 mAttributes;
				uint8 mFrames[2];
				Part mParts[7];
				ArtLoad mSecondLoad;		// If the parts need more
			};
			const uint8 HIDDEN = 0xff;		// Instead of a frame
			// The palettes are those of the first acts. Only Angel Island's is a different one: its first act starts with that of the intro
			const Look LOOKS[badniks::NUM_BADNIKS] =
			{
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x367dca, 0xa540, 0 }, 0x0a8b7c, 0x3616c0, 0x252a, { 0, 2 }, { } },		// Bloominator
				{ { ArtLoad::Type::OBJECT_FRAME, 0x36156e, 0, 0x36732a }, 0x0a8b7c, 0x3615a8, 0x2000, { 0, 0 }, { } },		// Rhinobot
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36800c, 0xa900, 0 }, 0x0a8b7c, 0x361776, 0x2548, { 0, 1 }, { { { 3, 3 }, -12, 0, Layer::FRONT }, { { 3, 3 }, -18, -4, Layer::FRONT }, { { 3, 3 }, -23, -9, Layer::FRONT }, { { 4, 4 }, -28, -15, Layer::FRONT } } },		// Monkey Dude
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x3681fe, 0xabe0, 0 }, 0x0a8b7c, 0x361a18, 0xa55f, { 0, 0 }, { { { 1, 1 }, 11, 0, Layer::BEHIND }, { { 1, 1 }, 23, 0, Layer::BEHIND }, { { 1, 1 }, 35, 0, Layer::BEHIND }, { { 2, 2 }, 45, 0, Layer::BEHIND }, { { 3, 3 }, 53, 0, Layer::BEHIND, false, 0xa548, 0x361776 }, { { 3, 3 }, 59, 0, Layer::BEHIND, false, 0xa548, 0x361776 }, { { HIDDEN, 3 }, 11, 0, Layer::BEHIND } }, { ArtLoad::Type::KOSINSKI_MODULED, 0x36800c, 0xa900, 0 } },		// Caterkiller Jr., with the end of its tail (from Monkey Dude's arm) and a flame
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36a7c6, 0xa720, 0 }, 0x0a8d9c, 0x360dd0, 0xa539, { 0, 1 }, { } },		// Blastoid
				{ { ArtLoad::Type::NEMESIS, 0x36a3e0, 0x8980, 0 }, 0x0a8d9c, 0x360eb4, 0xa44c, { 1, 2 }, { } },		// Buggernaut
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36a6c4, 0xa9a0, 0 }, 0x0a8d9c, 0x360f26, 0x254d, { 0, 1 }, { } },		// Mega Chopper
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36ad8a, 0xab20, 0 }, 0x0a8d9c, 0x360e72, 0xa559, { 0, 2 }, { } },		// Pointdexter
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36a968, 0xa000, 0 }, 0x0a8d9c, 0x361212, 0x2500, { 0, 1 }, { { { 3, 3 }, 4, 0, Layer::BEHIND } } },		// Turbo Spiker
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36a552, 0xa720, 0 }, 0x0a8d9c, 0x361364, 0xa539, { 0, 1 }, { } },		// Jawz
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36e0c4, 0xa600, 0 }, 0x0a8f5c, 0x361cb8, 0x2530, { 0, 1 }, { { { 3, 3 }, -16, 12, Layer::BEHIND, true }, { { 3, 3 }, 16, 12, Layer::BEHIND } } },		// Spiker, with what it shoots from on both sides
				{ { ArtLoad::Type::OBJECT_FRAME, 0x361c40, 0, 0x36d6a4 }, 0x0a8f5c, 0x361c68, 0xa000, { 0, 4 }, { } },		// Bubbles
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x36b02c, 0xa9e0, 0 }, 0x0a8f5c, 0x361d26, 0x254f, { 0, 1 }, { { { 5, 5 }, -9, -11, Layer::FRONT } }, { ArtLoad::Type::KOSINSKI_MODULED, 0x36d572, 0xae00, 0 } },		// Mantis. Its eye and its feet are somewhere else
				{ { ArtLoad::Type::OBJECT_FRAME, 0x361a78, 0, 0x36ef18 }, 0x0a8fbc, 0x361abc, 0xa000, { 0, 6 }, { } },		// Clamer
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x3700ca, 0xa480, 0 }, 0x0a8fbc, 0x361b34, 0xa524, { 0, 1 }, { } },		// Sparkle
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x3703ec, 0xaa40, 0 }, 0x0a8fbc, 0x361bd0, 0xa552, { 0, 2 }, { { { 5, 5 }, 0, 3, Layer::FRONT }, { { 3, 4 }, 0, 16, Layer::BEHIND } } },		// Batbot
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x0dc9c4, 0xa5c0, 0 }, 0x0a909c, 0x089b78, 0xa52e, { 0, 1 }, { { { 2, 3 }, 20, 4, Layer::BEHIND } } },		// Technosqueek
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x0dc6c2, 0xa0c0, 0 }, 0x0a909c, 0x08977c, 0xa506, { 0, 1 }, { } },		// Blaster
				{ { ArtLoad::Type::OBJECT_FRAME, 0x361e4e, 0, 0x374154 }, 0x0a915c, 0x361e90, 0x2000, { 0, 1 }, { } },		// Penguinator
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x3751c6, 0xa900, 0 }, 0x0a915c, 0x361fae, 0x2548, { 0, 0 }, { { { 1, 1 }, -18, 0, Layer::FRONT }, { { 1, 1 }, 18, 0, Layer::FRONT }, { { 1, 1 }, 0, -18, Layer::FRONT }, { { 1, 1 }, 0, 18, Layer::FRONT } } },		// Star Pointer
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x377996, 0xa480, 0 }, 0x0a929c, 0x360400, 0x2524, { 0, 4 }, { { { 5, HIDDEN }, -8, 4, Layer::FRONT }, { { HIDDEN, 7 }, -8, 0, Layer::FRONT }, { { HIDDEN, 7 }, -8, 7, Layer::FRONT } } },		// Snale Blaster, with two guns behind its lid
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x377d1a, 0xadc0, 0 }, 0x0a929c, 0x3604a4, 0x256e, { 0, 0 }, { { { 1, 1 }, -16, 0, Layer::FRONT }, { { 1, 1 }, 16, 0, Layer::FRONT }, { { 1, 1 }, 0, -16, Layer::FRONT }, { { 1, 1 }, 0, 16, Layer::FRONT } } },		// Orbinaut
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x377be8, 0xa8e0, 0 }, 0x0a929c, 0x3604b8, 0x2547, { 0, 3 }, { { { 7, HIDDEN }, -26, 1, Layer::FRONT }, { { 7, HIDDEN }, 26, 1, Layer::FRONT }, { { 6, HIDDEN }, -18, 0, Layer::FRONT }, { { 6, HIDDEN }, 18, 0, Layer::FRONT }, { { HIDDEN, 7 }, 0, -26, Layer::FRONT }, { { HIDDEN, 6 }, 0, -18, Layer::FRONT } } },		// Ribot, and its weights
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x377dfc, 0xab00, 0 }, 0x0a929c, 0x3605c2, 0x2558, { 0, 0 }, { { { 1, 2 }, 0, 12, Layer::FRONT } } },		// Corkey
				{ { ArtLoad::Type::OBJECT_FRAME, 0x3607ec, 0, 0x377ebe }, 0x0a929c, 0x36065a, 0xa000, { 0, 4 }, { } },		// Flybot767
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x165f02, 0xa8a0, 0 }, 0x0a943c, 0x08d9f2, 0x0545, { 0, 1 }, { { { 13, 13 }, 0, 17, Layer::BEHIND } } },		// Madmole, on its hatch
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x166234, 0xada0, 0 }, 0x0a943c, 0x08dcf8, 0x256d, { 1, 3 }, { { { 0, 0 }, 0, 0, Layer::FRONT, false, 0x456d } } },		// Mushmeanie, and its hat
				{ { ArtLoad::Type::OBJECT_FRAME, 0x08e160, 0, 0x16652a }, 0x0a943c, 0x08e12e, 0xa000, { 0, 3 }, { } },		// Butterdroid
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x166386, 0xa700, 0 }, 0x0a943c, 0x08dfda, 0xa538, { 2, 2 }, { { { 7, 8 }, 0, 0, Layer::BEHIND }, { { 5, 5 }, 0, 14, Layer::BEHIND }, { { 5, 5 }, 0, 21, Layer::BEHIND }, { { 5, 5 }, 0, 28, Layer::BEHIND }, { { 6, 6 }, 0, 35, Layer::BEHIND } } },		// Dragonfly
				{ { ArtLoad::Type::OBJECT_FRAME, 0x08e4b8, 0, 0x166a8a }, 0x0a943c, 0x08e546, 0xa000, { 0, 6 }, { } },		// Cluckoid
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x16adc6, 0xa6c0, 0 }, 0x0a94fc, 0x186c84, 0x2536, { 0, 1 }, { { { 3, 3 }, 16, -14, Layer::BEHIND }, { { 3, 3 }, 18, -20, Layer::BEHIND }, { { 3, 3 }, 16, -26, Layer::BEHIND }, { { 3, 3 }, 11, -31, Layer::BEHIND }, { { 4, 4 }, 4, -34, Layer::FRONT } } },		// Skorp
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x16b2ba, 0xa000, 0 }, 0x0a94fc, 0x08f086, 0x2500, { 0, 1 }, { { { 3, 3 }, 20, -8, Layer::FRONT } } },		// Rock'n
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x16b038, 0xaae0, 0 }, 0x0a94fc, 0x186d10, 0x2557, { 0, 2 }, { { { 1, 1 }, 11, 0, Layer::BEHIND }, { { 1, 1 }, 22, 3, Layer::BEHIND }, { { 1, 1 }, 32, 8, Layer::BEHIND }, { { 1, 1 }, 42, 14, Layer::BEHIND } } },		// Sandworm
				{ { ArtLoad::Type::OBJECT_FRAME, 0x08faa6, 0, 0x16efb2 }, 0x0a967c, 0x08fabe, 0xa000, { 1, 3 }, { { { 1, 1 }, 16, 2, Layer::BEHIND, false, 0xa512, 0x08fa5c }, { { 1, 1 }, 31, 1, Layer::BEHIND, false, 0xa512, 0x08fa5c }, { { 1, 1 }, 46, -3, Layer::BEHIND, false, 0xa512, 0x08fa5c }, { { 4, 5 }, 16, -12, Layer::BEHIND, false, 0xa512, 0x08fa5c }, { { 5, 4 }, 31, -13, Layer::BEHIND, false, 0xa512, 0x08fa5c } }, { ArtLoad::Type::KOSINSKI_MODULED, 0x16f332, 0xa240, 0 } },		// Fireworm
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x16f4e4, 0xa600, 0 }, 0x0a967c, 0x08fc90, 0x0530, { 3, 5 }, { } },		// Iwamodoki
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x16f7e6, 0xac40, 0 }, 0x0a967c, 0x09008e, 0xa562, { 1, 1 }, { { { 4, 5 }, -14, 6, Layer::FRONT }, { { 3, 4 }, -22, 1, Layer::FRONT }, { { 0, 0 }, 0, 24, Layer::BEHIND } } },		// Toxomister, on its column
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x17b17e, 0xa000, 0 }, 0x0a973c, 0x184f34, 0x8500, { 1, 3 }, { { { 4, 5 }, -12, 28, Layer::FRONT }, { { 2, 2 }, -28, -4, Layer::FRONT } } },		// Egg Robo
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x18008c, 0xa000, 0 }, 0x0a98bc, 0x184e5c, 0xa500, { 0, 0 }, { { { 1, 1 }, 0, 20, Layer::BEHIND } } },		// Spikebonker
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x1803ee, 0xa840, 0 }, 0x0a98bc, 0x184e8a, 0xa542, { 0, 3 }, { { { 2, 2 }, 0, 20, Layer::BEHIND }, { { 2, 2 }, 0, -20, Layer::BEHIND, false, 0xb542 } } },		// Chainspike
				{ { ArtLoad::Type::OBJECT_FRAME, 0x185852, 0, 0x175a9e }, 0x07d850, 0x1853aa, 0x2000, { 0, 16 }, { } },		// Mecha Sonic
			};

			// The top of the head, from the sprite's origin, even if wings or weights are up there. Some move it in their second frame
			struct HeadPlace
			{
				uint8 mBadnik;
				int8 mX;
				int8 mY;
				int8 mMoveX;		// Of the second frame
				int8 mMoveY;
			};
			const HeadPlace HEADS[] =
			{
				{ 0, 0, -22, 0, -8 }, { 1, -4, -10, 0, 0 }, { 2, -2, -20, 0, -2 }, { 3, -3, -7, 0, 0 }, { 4, -7, -9, 0, 0 }, { 5, -5, -8, 0, 0 }, { 6, -3, -6, 0, 0 }, { 7, 0, -5, 0, -5 },
				{ 8, -10, -12, 0, 0 }, { 9, -6, -4, 0, 0 }, { 10, 0, 7, 0, 0 }, { 11, 3, -11, 0, 0 }, { 12, 0, -9, 0, 0 }, { 13, 0, -11, 0, 0 }, { 14, -2, -11, 0, 0 }, { 15, 0, -7, 0, 0 },
				{ 16, -2, -6, 0, 0 }, { 17, 3, -9, 0, -1 }, { 18, -1, -15, 0, 0 }, { 19, 0, -7, 0, 0 }, { 20, 5, -12, 0, -1 }, { 21, 0, -7, 0, 0 }, { 22, 0, -10, 0, 0 }, { 23, 0, -5, 0, 0 },
				{ 24, -5, -5, 0, 0 }, { 25, 2, -13, 0, 0 }, { 26, 0, -7, 0, 0 }, { 27, -7, -2, 0, 1 }, { 28, 0, -7, 0, 0 }, { 29, -2, -13, 0, 0 }, { 30, -6, -8, 0, -1 }, { 31, 3, -11, 0, 0 },
				{ 32, 0, -5, 0, 0 }, { 33, 0, -8, 0, 0 }, { 34, 0, -9, 0, 0 }, { 35, -4, -6, 0, 0 }, { 36, -5, -23, 0, 0 }, { 37, -2, -11, 0, 0 }, { 38, 0, -11, 0, 0 }, { 39, -2, -24, -3, 5 }
			};

			bool drawBadnik(int index, int frame, bool onlyBody, Bitmap& outBitmap, Vec2i& outOrigin)
			{
				const Look& look = LOOKS[index];
				RomSprite sprite;
				sprite.mLoads[0] = look.mLoad;
				if (look.mLoad.mType == ArtLoad::Type::OBJECT_FRAME)
					sprite.mLoads[0].mTarget = look.mFrames[frame];
				sprite.mLoads[1] = look.mSecondLoad;
				sprite.mPaletteLine1 = look.mPalette;
				sprite.mPaletteLine2 = look.mPalette + 0x20;		// A level's palette lines are next to each other
				size_t count = 0;
				const auto add = [&](uint8 mappingFrame, int16 x, int16 y, uint16 priority, bool flipped = false, uint16 attributes = 0, uint32 mapping = 0)
				{
					romsprites::SpritePart& part = sprite.mParts[count++];
					part.mMapping = (mapping != 0) ? mapping : look.mMapping;
					part.mAttributes = ((attributes != 0) ? attributes : look.mAttributes) ^ (flipped ? 0x0800 : 0);		// Only right for frames that are in the middle
					part.mFrame = mappingFrame;
					part.mX = x;
					part.mY = y;
					part.mPriority = priority;
				};
				add(look.mFrames[frame], 0, 0, 0x200);
				for (const Part& part : look.mParts)
				{
					if (part.mLayer != Layer::NONE && part.mFrames[frame] != HIDDEN && !onlyBody)
						add(part.mFrames[frame], part.mX, part.mY, (part.mLayer == Layer::BEHIND) ? 0x280 : 0x180, part.mFlipped, part.mAttributes, part.mMapping);
				}
				if (!romsprites::draw(sprite, false, outBitmap, &outOrigin))
					return false;

				// The tiles often go on below its feet, but it should stand on the floor and not above it
				const int width = outBitmap.getWidth();
				int height = outBitmap.getHeight();
				const auto isEmptyRow = [&outBitmap, width](int y)
				{
					for (int x = 0; x < width; ++x)
					{
						if ((outBitmap.getPixel(x, y) >> 24) != 0)
							return false;
					}
					return true;
				};
				while (height > 1 && isEmptyRow(height - 1))
					--height;
				if (height < outBitmap.getHeight())
				{
					Bitmap cut;
					cut.create(width, height);
					memcpy(cut.getData(), outBitmap.getData(), (size_t)width * height * sizeof(uint32));
					outBitmap = std::move(cut);
				}
				return true;
			}

			int getCurrentZone()
			{
				EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
				return ((emulatorInterface.readMemory8(0xfffff600) & 0x7f) == 0x0c) ? badniks::getZone(emulatorInterface.readMemory8(0xfffffe10)) : -1;
			}

			std::string getZoneName(int zone)
			{
				std::string name = getZoneText((uint8)zone, 0);
				if (name.length() > 2 && name[name.length() - 2] == ' ')
					name.resize(name.length() - 2);
				return name;
			}
		}


		bool getBadnikHead(int index, int frame, Vec2i& outPosition)
		{
			for (const HeadPlace& place : HEADS)
			{
				if (place.mBadnik == index)
				{
					outPosition = (frame == 0) ? Vec2i(place.mX, place.mY) : Vec2i(place.mX + place.mMoveX, place.mY + place.mMoveY);
					return true;
				}
			}
			return false;
		}

		void drawBadnikFrames(int index, const uint8* frames, int count, bool ofParts, const std::function<void(int, Bitmap&, const Vec2i&)>& receive)
		{
			// The parts of some have mappings of their own
			const Look& look = LOOKS[index];
			const Part* other = nullptr;
			for (const Part& part : look.mParts)
			{
				if (nullptr == other && part.mMapping != 0)
					other = &part;
			}
			RomSprite sprite;
			sprite.mLoads[0] = look.mLoad;
			sprite.mLoads[1] = look.mSecondLoad;
			sprite.mPaletteLine1 = look.mPalette;
			sprite.mPaletteLine2 = look.mPalette + 0x20;
			sprite.mParts[0].mMapping = (ofParts && nullptr != other) ? other->mMapping : look.mMapping;
			sprite.mParts[0].mAttributes = (ofParts && nullptr != other) ? other->mAttributes : look.mAttributes;
			sprite.mParts[0].mPriority = 0x100;
			romsprites::drawFrames(sprite, frames, count, receive);
		}

		uint32 getRarityColor(Rarity rarity)
		{
			switch (rarity)
			{
				case Rarity::COMMON:	return rgb(0x58c870);
				case Rarity::UNCOMMON:	return rgb(0x40a8ff);
				case Rarity::RARE:		return rgb(0xc868ff);
				default:				return rgb(0xff5038);
			}
		}

		const char* getRarityName(Rarity rarity)
		{
			static const char* const NAMES[4] = { "COMMON", "UNCOMMON", "RARE", "LEGEND" };
			return NAMES[(int)rarity];
		}


		void BadnikPicture::set(int index, bool onlyBody)
		{
			if (mIndex == index && mOnlyBody == onlyBody)
				return;
			mIndex = index;
			mOnlyBody = onlyBody;
			mPrepared = 0;
			for (Bitmap& frame : mFrames)
				frame = Bitmap();
		}

		bool BadnikPicture::prepare()
		{
			if (mIndex < 0 || mPrepared >= 2)
				return false;
			if (!drawBadnik(mIndex, mPrepared, mOnlyBody, mFrames[mPrepared], mOrigins[mPrepared]))
			{
				RMX_LOG_INFO("Badnik Radar: " << badniks::getInfo(mIndex).mName << " could not be drawn from the ROM");
				mFrames[mPrepared] = Bitmap();
			}
			++mPrepared;
			return true;
		}

		void BadnikPicture::draw(Canvas& canvas, int centerX, int centerY, int maxWidth, int maxHeight, int frame, Canvas::Look look, uint32 color, bool enlarge) const
		{
			if (frame >= mPrepared || mFrames[frame].empty())
				frame = 0;
			if (mPrepared == 0 || mFrames[frame].empty())
				return;
			// Both frames are lined up by their origins, with the first one right in the middle
			const Bitmap& bitmap = mFrames[frame];
			Vec2i offset = Vec2i(mOrigins[0].x - mOrigins[frame].x - mFrames[0].getWidth() / 2, mOrigins[0].y - mOrigins[frame].y - mFrames[0].getHeight() / 2);
			int size = std::max(mFrames[0].getWidth() * 256 / maxWidth, mFrames[0].getHeight() * 256 / maxHeight);
			if (enlarge && size <= 128)
				size = 128;			// Twice as large
			else if (size <= 256)
			{
				canvas.drawBitmap(bitmap, centerX + offset.x, centerY + offset.y, look, color);
				return;
			}
			// Too large (or small), so with fewer (or more) pixels
			Bitmap scaled;
			const int width = std::max(bitmap.getWidth() * 256 / size, 1);
			const int height = std::max(bitmap.getHeight() * 256 / size, 1);
			scaled.create(width, height);
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
					scaled.setPixel(x, y, bitmap.getPixel(std::min((x * 2 + 1) * size / 512, bitmap.getWidth() - 1), std::min((y * 2 + 1) * size / 512, bitmap.getHeight() - 1)));
			}
			canvas.drawBitmap(scaled, centerX + offset.x * 256 / size, centerY + offset.y * 256 / size, look, color);
		}


		// ----- The radar -----

		void BadnikRadar::open()
		{
			mState = State::IDLE;
			mStateTicks = 0;
			mZone = getCurrentZone();
			mRandom = mRandom * 1664525u + (uint32)badniks::get().getNumKinds() + 1013904223u;
			mTouched = false;
			mScope.clear();
		}

		void BadnikRadar::release()
		{
			mState = State::IDLE;
			mScope = std::vector<uint32>();
			mAngles = std::vector<uint8>();
			mPicture.set(-1);
		}

		bool BadnikRadar::prepare()
		{
			return mPicture.prepare();
		}

		void BadnikRadar::start()
		{
			mZone = getCurrentZone();
			mSignal = badniks::getSignal(mZone);
			mState = State::SEARCHING;
			mStateTicks = 0;
			mLock = 0.0f;
			mTouched = false;
			mRandom = mRandom * 1664525u + 1013904223u;
			mDirection = (float)(mRandom >> 16 & 0xff) / 256.0f * 6.2831853f;
			mBlip = Vec2f(std::cos(mDirection), std::sin(mDirection)) * 42.0f;
			mPicture.set(mSignal.mIndex);
			gearsounds::play(Sound::PING);
		}

		void BadnikRadar::stop()
		{
			mState = State::IDLE;
			mStateTicks = 0;
			mTouched = false;
		}

		float BadnikRadar::getHeat() const
		{
			if (!mTouched)
				return 0.0f;
			const float dx = mFinger.x - mBlip.x;
			const float dy = mFinger.y - mBlip.y;
			return saturate(1.0f - (std::sqrt(dx * dx + dy * dy) - REACH * 0.5f) / 60.0f);
		}

		void BadnikRadar::step(const Recti& scope, bool touched, const Vec2i& finger)
		{
			++mTick;
			++mStateTicks;
			mFinger = Vec2f((float)(finger.x - scope.x) - (float)scope.width * 0.5f, (float)(finger.y - scope.y) - (float)scope.height * 0.5f);
			mTouched = touched && scope.contains(finger);
			if (mState == State::SEARCHING && mStateTicks >= SEARCH_TICKS)
			{
				mState = State::TRACKING;
				mStateTicks = 0;
				mSinceBeep = 0;
				gearsounds::play(Sound::BLIP);
			}
			else if (mState == State::TRACKING)
			{
				// It wanders around, and turns back at the edge. The rarer, the faster, and it gets nervous towards the end
				static const float SPEEDS[4] = { 1.0f, 1.5f, 2.1f, 2.7f };
				mRandom = mRandom * 1664525u + 1013904223u;
				mDirection += ((float)(mRandom >> 16 & 0xff) / 255.0f - 0.5f) * 0.9f;
				const float speed = SPEEDS[(int)badniks::getInfo(mSignal.mIndex).mRarity] * ((mLock > 0.6f) ? 1.3f : 1.0f);
				Vec2f next = mBlip + Vec2f(std::cos(mDirection), std::sin(mDirection)) * speed;
				const float limit = (float)scope.width * 0.5f - SCOPE_MARGIN;
				if (next.x * next.x + next.y * next.y > limit * limit)
				{
					mDirection = std::atan2(-mBlip.y, -mBlip.x) + ((float)(mRandom >> 8 & 0xff) / 255.0f - 0.5f) * 1.6f;
					next = mBlip + Vec2f(std::cos(mDirection), std::sin(mDirection)) * speed;
				}
				mBlip = next;

				const float dx = mFinger.x - mBlip.x;
				const float dy = mFinger.y - mBlip.y;
				const bool onIt = mTouched && (dx * dx + dy * dy < REACH * REACH);
				mLock = onIt ? (mLock + LOCK_STEP) : std::max(mLock - LOCK_STEP * 0.5f, 0.0f);
				const float heat = getHeat();
				const int beepAfter = onIt ? std::max(5 - (int)(mLock * 3.0f), 2) : (heat > 0.0f) ? (16 - (int)(heat * 9.0f)) : 30;
				if (mLock >= 1.0f)
				{
					catchIt();
				}
				else if (++mSinceBeep >= beepAfter)
				{
					mSinceBeep = 0;
					gearsounds::play((beepAfter == 30) ? Sound::PING : Sound::BLIP);
				}
			}
		}

		void BadnikRadar::catchIt()
		{
			mState = State::CAUGHT;
			mStateTicks = 0;
			mCatch = badniks::add(mSignal);
			const Info& info = badniks::getInfo(mSignal.mIndex);
			RMX_LOG_INFO("Badnik Radar: caught " << info.mName << (mSignal.mGold ? " (gold)" : "") << ", " << badniks::get().getNumKinds() << " of " << badniks::NUM_BADNIKS);

			mRewards.clear();
			uint32 xp = !mCatch.mIsNew ? 15 : (info.mRarity == Rarity::LEGEND) ? 500 : 40;
			if (mCatch.mIsNewGold)
				xp += 60;
			if (mCatch.mZoneDone)
			{
				journal::addVouchers(1);
				mRewards.push_back(getZoneName(info.mZone) + " done:");
				mRewards.push_back("+1 voucher!");
			}
			if (mCatch.mAllDone)
			{
				for (int k = 0; k < 3; ++k)
					journal::addBonusBox();
				xp += 500;
				mRewards.push_back("+3 bonus boxes!");
			}
			mRewards.insert(mRewards.begin(), "+" + std::to_string(xp) + " XP");
			challenges::addXp(xp);
			gearsounds::play(Sound::CATCH);
			notificationlight::pulse(notificationlight::Color::PINK);
		}

		std::string BadnikRadar::getZoneText() const
		{
			return (mZone >= 0) ? getZoneName(mZone) : std::string();
		}

		std::string BadnikRadar::getStatus() const
		{
			switch (mState)
			{
				case State::SEARCHING:	return "Searching...";
				case State::TRACKING:	return (mLock > 0.75f) ? "Nearly got it! Stay on it!" : (mLock > 0.0f) ? "That's it! Follow it with your finger!" : "There! Put your finger on the signal!";
				case State::CAUGHT:
				{
					if (mCatch.mAllDone)
						return "That's all of them?! Then what's THAT signal...";
					if (mSignal.mIndex == badniks::LEGEND && mCatch.mIsNew)
						return "Robotnik: MECHA SONIC?! Give him back! Now!";
					return badniks::getInfo(mSignal.mIndex).mNote;
				}
				default:
				{
					if (badniks::getSignalsLeft() == 0)
						return "Nothing else out there today. Tomorrow, then!";
					return (mZone >= 0) ? ("A signal! Most likely from " + getZoneText() + ".") : std::string("A signal! Scan in a zone to find who lives there.");
				}
			}
		}

		void BadnikRadar::makeScope(Canvas& canvas, const Recti& scope, uint32 neon)
		{
			// Its picture without the beam, and the direction of each pixel
			const int size = scope.width;
			const float middle = (float)size * 0.5f;
			mScope.resize(size * size);
			mAngles.resize(size * size);
			canvas.drawBackground(scope);
			canvas.drawPanel(scope, neon, 14, 10, Canvas::ALL);
			for (int y = 0; y < size; ++y)
			{
				for (int x = 0; x < size; ++x)
				{
					const float dx = (float)x + 0.5f - middle;
					const float dy = (float)y + 0.5f - middle;
					const float distance = std::sqrt(dx * dx + dy * dy);
					const float angle = std::atan2(dy, dx) + 3.1415927f;
					uint32 color = canvas.access(scope.x + x, scope.y + y);
					if (distance < middle - 3.0f)
					{
						const uint32 inside = mix(mix(rgb(0x000000), neon, 60), rgb(0x000000), std::min((int)(distance * 3.0f), 256));
						float line = std::max(saturate(1.0f - std::fabs(dx)), saturate(1.0f - std::fabs(dy)));
						for (int k = 1; k <= 3; ++k)
							line = std::max(line, saturate(1.0f - std::fabs(distance - (float)k * (middle - 12.0f) / 3.0f)));
						color = mix(inside, neon, (int)(line * 90.0f));
						// Marks all around, like on a compass
						if (distance > middle - 11.0f && distance < middle - 6.0f)
						{
							const float steps = angle / 6.2831853f * 72.0f;
							const float off = std::fabs(steps - std::floor(steps + 0.5f)) * 6.2831853f / 72.0f * distance;
							const bool large = ((int)(steps + 0.5f) % 6 == 0);
							if (off < 0.6f && (large || distance > middle - 9.0f))
								color = mix(color, neon, large ? 230 : 130);
						}
						const float edge = saturate(distance - (middle - 5.5f));
						if (edge > 0.0f)
							color = mix(color, mix(neon, rgb(0xffffff), 60), (int)(edge * 256.0f));
					}
					mScope[x + y * size] = color;
					mAngles[x + y * size] = (distance < middle - 5.0f) ? (uint8)std::min((int)(angle / 6.2831853f * 255.0f) + 1, 255) : 0;
				}
			}
		}

		void BadnikRadar::drawScope(Canvas& canvas, const Recti& scope, uint32 neon)
		{
			if (mScope.empty())
				makeScope(canvas, scope, neon);
			const int size = scope.width;
			const float middleX = (float)scope.x + (float)size * 0.5f;
			const float middleY = (float)scope.y + (float)size * 0.5f;
			const uint32 bright = mix(neon, rgb(0xffffff), 90);
			const uint32 rare = getRarityColor(badniks::getInfo(mSignal.mIndex).mRarity);
			const bool caught = (mState == State::CAUGHT);
			// Faster while searching
			const float speed = (mState == State::SEARCHING) ? (1.0f / 13.0f) : (1.0f / 40.0f);
			const int beam = (int)(std::fmod((float)mStateTicks * speed, 1.0f) * 255.0f) + 1;
			for (int y = 0; y < size; ++y)
			{
				const uint32* src = &mScope[y * size];
				const uint8* angles = &mAngles[y * size];
				uint32* dst = &canvas.access(scope.x, scope.y + y);
				for (int x = 0; x < size; ++x)
				{
					uint32 color = src[x];
					if (angles[x] != 0)
					{
						if (caught)
						{
							// Rays behind it, turning slowly
							const int ray = ((int)angles[x] * 12 + mStateTicks * 40) % 510;
							color = mix(color, mSignal.mGold ? rgb(0xffc828) : rare, (ray < 255) ? 120 : 30);
						}
						else
						{
							int behind = beam - (int)angles[x];
							if (behind < 0)
								behind += 255;
							if (behind < 64)
								color = mix(color, bright, (behind == 0) ? 190 : (64 - behind) * 2);
						}
					}
					dst[x] = color;
				}
			}
			canvas.setClip(scope);

			if (caught)
			{
				const float pop = saturate((float)mStateTicks / 5.0f);
				canvas.drawDisc(middleX, middleY, 46.0f * pop, rgb(0x04060c), 150);
				if (mStateTicks >= 2)
				{
					const int hop = (mStateTicks < 14) ? roundToInt(std::fabs(std::sin((float)mStateTicks * 0.52f)) * 8.0f) : 0;
					mPicture.draw(canvas, (int)middleX, (int)middleY - hop, 100, 88, (mStateTicks / 5) % 2, mSignal.mGold ? Canvas::Look::GOLD : Canvas::Look::NORMAL, 0, true);
				}
				if (mStateTicks < 6)		// A flash
					canvas.drawDisc(middleX, middleY, 20.0f + (float)mStateTicks * 11.0f, rgb(0xffffff), 230 - mStateTicks * 38);
				if (mCatch.mIsNew || mCatch.mIsNewGold)
				{
					const Recti badge(scope.x + size / 2 - 26, scope.y + 9, 52, 15);
					canvas.drawPanel(badge, (mStateTicks / 4) % 2 ? rgb(0xffc828) : rgb(0xff5038), 256, 4, Canvas::ALL);
					canvas.drawLabel(badge, mCatch.mIsNew ? "NEW!" : "GOLD!", rgb(0xffffff));
				}
			}
			else if (mState == State::TRACKING)
			{
				const float x = middleX + mBlip.x;
				const float y = middleY + mBlip.y;
				int behind = beam - ((int)((std::atan2(mBlip.y, mBlip.x) + 3.1415927f) / 6.2831853f * 255.0f) + 1);
				if (behind < 0)
					behind += 255;
				const float glow = std::max(saturate(1.0f - (float)behind / 120.0f), getHeat());
				// Rings go out from it, and a target closes in on it
				const float wave = (float)(mStateTicks % 15) / 15.0f;
				const float radius = 5.0f + wave * 14.0f;
				for (int k = 0; k < 40; ++k)
				{
					const float angle = (float)k / 40.0f * 6.2831853f;
					canvas.blend(roundToInt(x + std::cos(angle) * radius), roundToInt(y + std::sin(angle) * radius), rare, (int)((1.0f - wave) * 200.0f));
				}
				canvas.drawDisc(x, y, 8.0f, rare, 60 + (int)(glow * 100.0f));
				canvas.drawDisc(x, y, 4.2f, rgb(0x04060c));
				canvas.drawDisc(x, y, 3.2f, mix(rare, rgb(0xffffff), 60 + (int)(glow * 196.0f)));
				if (mTouched)
				{
					const float reach = 27.0f - mLock * 13.0f;
					const uint32 color = (mLock > 0.0f) ? rgb(0xffe060) : rgb(0xc0d0d8);
					for (int corner = 0; corner < 4; ++corner)
					{
						const float sx = (corner & 1) ? 1.0f : -1.0f;
						const float sy = (corner & 2) ? 1.0f : -1.0f;
						const Vec2f center = (mLock > 0.0f) ? Vec2f(x, y) : Vec2f(middleX + mFinger.x, middleY + mFinger.y);
						const Vec2f tip(center.x + sx * reach, center.y + sy * reach);
						canvas.drawLine(tip, Vec2f(tip.x - sx * 8.0f, tip.y), 0.8f, color);
						canvas.drawLine(tip, Vec2f(tip.x, tip.y - sy * 8.0f), 0.8f, color);
					}
				}
			}
			else
			{
				canvas.drawDisc(middleX, middleY, 2.6f, rgb(0xffffff));
				if (mState == State::IDLE && badniks::getSignalsLeft() > 0 && mStateTicks % 20 < 12)
				{
					// Something is out there
					const float angle = (float)(mStateTicks / 20) * 2.4f;
					canvas.drawDisc(middleX + std::cos(angle) * 40.0f, middleY + std::sin(angle) * 40.0f, 3.0f, bright, 200 - (mStateTicks % 20) * 16);
				}
			}
			canvas.resetClip();
		}

		uint64 BadnikRadar::getInfoHash() const
		{
			const uint64 base = (uint64)mState * 10 + (uint64)badniks::getSignalsLeft() * 100 + (uint64)badniks::get().getNumKinds() * 1000 + (uint64)(mZone + 1) * 100000;
			return (mState == State::TRACKING || mState == State::SEARCHING) ? (base + (uint64)mTick * 10000000) : base;		// The wave
		}

		void BadnikRadar::drawInfo(Canvas& canvas, const Recti& rect, uint32 neon)
		{
			const uint32 light = mix(neon, rgb(0xffffff), 150);
			const uint32 screen = rgb(0x04060c);
			const badniks::Collection& collection = badniks::get();
			const Info& info = badniks::getInfo(mSignal.mIndex);
			const uint32 rare = getRarityColor(info.mRarity);
			if (mState == State::CAUGHT)
			{
				canvas.drawPanel(rect, mSignal.mGold ? rgb(0xffc828) : rare, 60, 10);
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 8, rect.width, 10), mSignal.mGold ? "You caught a golden" : "You caught", 5, rgb(0xffffff));
				canvas.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 20, rect.width, 18), info.mName, 5, mSignal.mGold ? rgb(0xffe060) : rgb(0xffffff));
				canvas.drawLabel(Recti(rect.x, rect.y + 42, rect.width, 12), getRarityName(info.mRarity), mix(rare, rgb(0xffffff), 70));
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 56, rect.width, 10), getZoneName(info.mZone), 5, light);
				canvas.fill(Recti(rect.x + 12, rect.y + 71, rect.width - 24, 1), mix(rgb(0x000000), rare, 130));
				int y = rect.y + 78;
				for (const std::string& reward : mRewards)
				{
					canvas.drawText(global::mOxyfontSmall, Recti(rect.x, y, rect.width, 14), reward, 5, rgb(0xffe060));
					y += 14;
				}
				if (!mCatch.mIsNew)
					canvas.drawText(global::mOxyfontTiny, Recti(rect.x, y + 2, rect.width, 10), String(0, "Caught %d times", collection.getCount(mSignal.mIndex)).toStdString(), 5, light);
				return;
			}

			canvas.drawPanel(rect, neon, 24, 10);
			if (mState == State::IDLE)
			{
				canvas.drawLabel(Recti(rect.x, rect.y + 8, rect.width, 12), "SIGNALS TODAY", light);
				const int left = badniks::getSignalsLeft();
				const int lamps = std::max(ringbank::has(ringbank::Upgrade::SECOND_DISH) ? 2 : 1, left);
				for (int k = 0; k < lamps; ++k)
				{
					const float x = (float)(rect.x + rect.width / 2) + ((float)k - (float)(lamps - 1) * 0.5f) * 22.0f;
					canvas.drawHexagon(x, (float)(rect.y + 34), 9.0f, neon, (k < left) ? 256 : 0, k < left);
				}
				canvas.fill(Recti(rect.x + 12, rect.y + 50, rect.width - 24, 1), mix(rgb(0x000000), neon, 110));
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 58, 100, 10), "COLLECTION", 4, light);
				canvas.drawText(global::mOxyfontSmall, Recti(rect.x + 60, rect.y + 57, rect.width - 72, 12), String(0, "%d / %d", collection.getNumKinds(), badniks::NUM_BADNIKS).toStdString(), 6, rgb(0xffffff));
				const Recti bar(rect.x + 12, rect.y + 73, rect.width - 24, 6);
				canvas.fill(bar, screen);
				canvas.fill(Recti(bar.x + 1, bar.y + 1, (bar.width - 2) * collection.getNumKinds() / badniks::NUM_BADNIKS, bar.height - 2), neon);
				if (mZone >= 0)
				{
					int total = 0;
					const int count = collection.getNumInZone(mZone, total);
					canvas.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 88, 120, 10), "FROM HERE", 4, light);
					canvas.drawText(global::mOxyfontSmall, Recti(rect.x + 60, rect.y + 87, rect.width - 72, 12), String(0, "%d / %d", count, total).toStdString(), 6, (count == total) ? rgb(0xffe060) : rgb(0xffffff));
				}
				const int gold = collection.getNumGold();
				if (gold > 0)
				{
					canvas.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 104, 120, 10), "GOLDEN", 4, light);
					canvas.drawText(global::mOxyfontSmall, Recti(rect.x + 60, rect.y + 103, rect.width - 72, 12), std::to_string(gold), 6, rgb(0xffe060));
				}
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 125, rect.width, 10), (mZone >= 0) ? "Other zones have others!" : "Better in the middle of a zone!", 5, light);
				return;
			}

			// The signal, on a little oscilloscope
			const bool tracking = (mState == State::TRACKING);
			canvas.drawLabel(Recti(rect.x, rect.y + 8, rect.width, 12), tracking ? getRarityName(info.mRarity) : "SCANNING", tracking ? mix(rare, rgb(0xffffff), 70) : light);
			const Recti display(rect.x + 10, rect.y + 26, rect.width - 20, 64);
			canvas.fill(display, screen);
			for (int x = 0; x < display.width; x += 17)
				canvas.fill(Recti(display.x + x, display.y, 1, display.height), mix(screen, neon, 40));
			for (int y = 0; y < display.height; y += 16)
				canvas.fill(Recti(display.x, display.y + y, display.width, 1), mix(screen, neon, 40));
			const float heat = tracking ? std::max(getHeat(), mLock) : 0.0f;
			canvas.setClip(display);
			Vec2f last;
			for (int x = 0; x < display.width; x += 2)
			{
				const float t = (float)x * 0.14f + (float)mTick * 0.9f;
				const float noise = (float)((((uint32)(x + mTick * 57) * 2654435761u) ^ ((uint32)(x + mTick * 57) * 2654435761u >> 15)) * 2246822519u >> 24) / 128.0f - 1.0f;
				const float envelope = std::sin((float)x / (float)display.width * 3.1415927f);
				const float value = (std::sin(t) + std::sin(t * 2.3f) * 0.4f) * heat * 19.0f * envelope + noise * (4.0f - heat * 3.0f);
				const Vec2f point((float)(display.x + x), (float)(display.y + display.height / 2) + value);
				if (x > 0)
					canvas.drawLine(last, point, 0.7f, tracking ? mix(neon, rare, (int)(heat * 256.0f)) : neon);
				last = point;
			}
			canvas.resetClip();
			canvas.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 98, 60, 10), "LOCK", 4, light);
			canvas.drawText(global::mOxyfontSmall, Recti(rect.x + 60, rect.y + 97, rect.width - 72, 12), std::to_string((int)(mLock * 100.0f)) + "%", 6, rgb(0xffffff));
			const Recti bar(rect.x + 10, rect.y + 113, rect.width - 20, 12);
			canvas.fill(bar, screen);
			const int parts = 17;
			for (int k = 0; k < parts; ++k)
			{
				const bool lit = tracking && ((float)k < mLock * (float)parts);
				const uint32 color = (k > parts * 3 / 4) ? rgb(0xffe060) : neon;
				canvas.fill(Recti(bar.x + 1 + k * 8, bar.y + 1, 6, bar.height - 2), lit ? color : mix(screen, color, 40));
			}
		}


		// ----- The collection -----

		void BadnikAlbum::open()
		{
			mSelected = -1;
			showPage();
		}

		void BadnikAlbum::release()
		{
			for (BadnikPicture& picture : mPictures)
				picture.set(-1);
		}

		void BadnikAlbum::showPage()
		{
			for (int k = 0; k < CELLS; ++k)
				mPictures[k].set((getIndex(k) < badniks::NUM_BADNIKS) ? getIndex(k) : -1);
		}

		bool BadnikAlbum::prepare()
		{
			// The first frames of all of them before the others
			for (int frame = 0; frame < 2; ++frame)
			{
				for (BadnikPicture& picture : mPictures)
				{
					if (picture.mPrepared <= frame && picture.prepare())
						return true;
				}
			}
			return false;
		}

		void BadnikAlbum::turnPage(int direction)
		{
			mPage = (mPage + direction + NUM_PAGES) % NUM_PAGES;
			mSelected = -1;
			showPage();
		}

		void BadnikAlbum::select(int cell)
		{
			const int index = getIndex(cell);
			mSelected = (index == mSelected || index >= badniks::NUM_BADNIKS) ? -1 : index;
		}

		std::string BadnikAlbum::getStatus() const
		{
			const badniks::Collection& collection = badniks::get();
			if (mSelected < 0)
				return String(0, "%d of %d caught, %d of them golden", collection.getNumKinds(), badniks::NUM_BADNIKS, collection.getNumGold()).toStdString();
			const Info& info = badniks::getInfo(mSelected);
			if (collection.getCount(mSelected) == 0)
				return (info.mRarity == Rarity::LEGEND) ? std::string("???: Only shows up when all others are here") : (std::string("???: ") + getRarityName(info.mRarity) + ", lives in " + getZoneName(info.mZone));
			return std::string(info.mName) + ": " + info.mNote;
		}

		void BadnikAlbum::drawCell(Canvas& canvas, const Recti& rect, int cell, int tick, bool pressed) const
		{
			const int index = getIndex(cell);
			if (index >= badniks::NUM_BADNIKS)
				return;
			const badniks::Collection& collection = badniks::get();
			const Info& info = badniks::getInfo(index);
			const bool caught = (collection.getCount(index) > 0);
			const bool gold = collection.hasGold(index);
			const bool selected = (index == mSelected);
			const uint32 rare = getRarityColor(info.mRarity);
			canvas.drawPanel(rect, selected ? rgb(0xffe060) : gold ? rgb(0xffc828) : caught ? rare : mix(rare, rgb(0x404858), 200), pressed ? 256 : selected ? 100 : caught ? 50 : 6, 6);
			canvas.setClip(Recti(rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4));
			mPictures[cell].draw(canvas, rect.x + rect.width / 2, rect.y + 29, rect.width - 8, 46, (caught && selected) ? (tick / 5) % 2 : 0,
								 !caught ? Canvas::Look::SILHOUETTE : gold ? Canvas::Look::GOLD : Canvas::Look::NORMAL, rare);
			canvas.resetClip();
			if (caught && pet::getLevel(pet::get().getPet(index).mFriendship) >= pet::MAX_LEVEL)
				canvas.drawBitmap(getPetThing(PetThing::HEART), rect.x + rect.width - 13, rect.y + 5);
			// Long names take two lines
			const std::string name = caught ? info.mName : "???";
			const uint32 color = gold ? rgb(0xffe060) : caught ? rgb(0xffffff) : rgb(0x8890a8);
			const size_t space = name.find(' ');
			const bool split = (space != std::string::npos && global::mOxyfontTiny.getWidth(name) > rect.width - 8);
			if (split)
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + rect.height - 22, rect.width, 10), name.substr(0, space), 5, color);
			canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + rect.height - 13, rect.width, 10), split ? name.substr(space + 1) : name, 5, color);
		}
	}
}

#endif
