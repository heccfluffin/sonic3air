/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: backgrounds of other zones behind the made-up acts (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeBackdrop.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <map>


namespace n3ds
{
	namespace madebackdrop
	{
		namespace
		{
			using madeact::Act;
			using Backdrop = madeact::Backdrop;

			const int WIDTH = 512;			// All of them start over after that
			const int HEIGHT = 256;			// A bit more than the screen, so it can move up and down
			const int MAX_STRIPS = 4;

			struct Strip					// Part of the picture that moves at its own speed
			{
				int mSourceY;				// In the zone's background
				int mHeight;
				int mSpeed;					// Of 256, compared to the foreground
				int mDrift;					// Pixels in 256 frames, on its own
			};
			struct Look
			{
				uint8 mZone, mAct;
				int mSourceX;
				int mHue;					// Its main color, in degrees
				Strip mStrips[MAX_STRIPS];
			};
			// In the order of "madeact::Backdrop", from the second one on
			const Look LOOKS[(int)Backdrop::_NUM - 1] =
			{
				{ 0, 1, 0,    28, { { 300, 96, 88, 0 }, { 396, 160, 48, 0 } } },							// The jungle on fire
				{ 1, 0, 0,   254, { { 80, 256, 56, 0 } } },													// Halls with candles
				{ 2, 1, 0,    89, { { 230, 72, 32, 0 }, { 302, 184, 64, 0 } } },							// Temple
				{ 3, 0, 0,   240, { { 256, 256, 40, 0 } } },												// The city at night
				{ 4, 0, 512, 209, { { 0, 208, 20, 24 }, { 208, 48, 44, 12 } } },							// Night sky
				{ 5, 1, 0,   220, { { 0, 80, 20, 0 }, { 80, 48, 36, 0 }, { 128, 56, 60, 0 }, { 184, 72, 92, 0 } } },	// Icebergs
				{ 6, 1, 0,   254, { { 176, 72, 12, 28 }, { 248, 72, 28, 44 }, { 320, 112, 16, 16 } } },		// Above the clouds
				{ 7, 0, 0,   124, { { 340, 256, 64, 0 } } },												// Forest
				{ 8, 0, 0,    15, { { 126, 104, 8, 0 }, { 254, 58, 36, 0 }, { 312, 94, 72, 0 } } }			// Sunset over the dunes
			};
			// The main color of each theme's ground
			const int GROUND_HUES[] = { 115, 45, 215, 20, 90, 265, 235, 20 };
			const int NOT_ENOUGH = 55;			// Closer than that, and it's hard to see where the ground ends
			const int FAR_ENOUGH = 130;

			uint64 gKeys[MAX_STRIPS] = {};
			const Look* gLook = nullptr;
			bool gIsHiding = false;
			int gFrames = 0;

			void setHiding(bool isHiding)
			{
				// Both halves of the zone's own background
				PlaneManager& planeManager = RenderParts::instance().getPlaneManager();
				planeManager.setDefaultPlaneEnabled(0, !isHiding);
				planeManager.setDefaultPlaneEnabled(2, !isHiding);
				gIsHiding = isHiding;
			}

			int getGroundHue(const Act& act)
			{
				for (int k = 0; k < madeact::getNumThemes() && k < (int)(sizeof(GROUND_HUES) / sizeof(GROUND_HUES[0])); ++k)
				{
					uint8 zone = 0, number = 0;
					madeact::getTheme(k, zone, number);
					if (zone == act.mZone && number == act.mAct)
						return GROUND_HUES[k];
				}
				return 0;
			}
		}

		void clear()
		{
			if (gIsHiding)
				setHiding(false);
			for (uint64& key : gKeys)
			{
				if (key == 0)
					continue;
				// Half a megabyte that's not needed any more
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				static_cast<ComponentSprite*>(item.mSprite)->accessBitmap().create(1, 1, 0);
				++item.mChangeCounter;
				key = 0;
			}
			gLook = nullptr;
		}

		void prepare(const Act& act)
		{
			clear();
			if (act.mBackdrop == Backdrop::OWN || act.mLoopWidth != 0)
				return;
			const Look& look = LOOKS[(int)act.mBackdrop - 1];
			// Turned by the same amount as the act's own colors, so they still go together. If it's the ground's color anyway, it gets another one
			const int distance = (look.mHue - getGroundHue(act) + 540) % 360 - 180;
			const int extra = (std::abs(distance) >= NOT_ENOUGH) ? 0 : (distance >= 0) ? (FAR_ENOUGH - distance) : (-FAR_ENOUGH - distance);
			int factors[3][3];
			PaletteManager::getHueFactors(act.mHue - extra, factors);		// This one counts the other way around
			for (auto& row : factors)
			{
				for (int& factor : row)
					factor = factor * (act.mIsDuel ? 5 : 7) / 8;		// And a bit darker: it's far away. Even darker when Mecha Sonic waits there
			}
			std::map<uint32, uint32> colors;
			int targetY = 0;
			for (int k = 0; k < MAX_STRIPS && look.mStrips[k].mHeight > 0; ++k)
			{
				const Strip& strip = look.mStrips[k];
				romsprites::LevelView view;
				view.mZone = look.mZone;
				view.mAct = look.mAct;
				view.mBackgroundX = (int16)look.mSourceX;
				view.mBackgroundY = (int16)strip.mSourceY;
				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_madebackdrop_%d", k));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				if (!romsprites::drawLevel(view, WIDTH, strip.mHeight, bitmap))
				{
					clear();
					return;
				}
				uint32 last = 0, lastTurned = 0;
				for (int y = 0; y < bitmap.getHeight(); ++y)
				{
					uint32* pixels = bitmap.getPixelPointer(0, y);
					for (int x = 0; x < WIDTH; ++x)
					{
						if (pixels[x] != last || last == 0)
						{
							last = pixels[x];
							const auto it = colors.find(last);
							lastTurned = (it != colors.end()) ? it->second : (colors[last] = PaletteManager::getTurned(last, factors));
						}
						pixels[x] = lastTurned;
					}
				}
				sprite.mOffset = Vec2i(0, targetY);
				++item.mChangeCounter;
				gKeys[k] = key;
				targetY += strip.mHeight;
			}
			gLook = &look;
			gFrames = 0;
			RMX_LOG_INFO("Act Machine: background of zone " << (int)look.mZone << " act " << (look.mAct + 1) << ", " << colors.size() << " colors");
		}

		void beginFrame()
		{
			// Special stages and the like have their own ones, and this gets hidden again right away in the act
			if (gIsHiding)
				setHiding(false);
		}

		void draw(const Act& act, int cameraX, int cameraY)
		{
			if (nullptr == gLook)
				return;
			EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
			if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || emulatorInterface.readMemory8(0xffffff97) != 0)
				return;
			++gFrames;
			setHiding(true);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const int room = std::max(HEIGHT - (int)VideoOut::instance().getScreenHeight(), 0);
			const int y = -clamp(cameraY * room / std::max(act.mBottom - 224, 1), 0, room);
			for (int k = 0; k < MAX_STRIPS && gKeys[k] != 0; ++k)
			{
				const Strip& strip = gLook->mStrips[k];
				const int moved = (cameraX * strip.mSpeed + gFrames * strip.mDrift) >> 8;
				for (int x = -(moved % WIDTH); x < screenWidth; x += WIDTH)
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[k], Vec2i(x, y), 0, 0, 0x1800, Color::WHITE);
			}
		}
	}
}

#endif
