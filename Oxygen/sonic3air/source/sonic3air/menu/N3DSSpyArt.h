/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pictures for Eggspionage (see N3DSSpyShow). The rooms are put together from the zones in the ROM.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"

#include <map>
#include <memory>


namespace n3ds
{
	namespace spygame
	{
		enum class Pose : uint8 { STAND, WALK, BALL, WORK, HURT };

		enum class Part : uint8 { ICON, SPHERE, BUTTON, RING, STATIC };		// For the little games

		class Art
		{
		public:
			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mSize;
				Vec2i mOrigin;
			};

		public:
			void start();
			void release();
			bool prepare();						// One thing each time. False if everything is there
			int getPercent() const;
			bool hasFailed() const				{ return mFailed; }		// Not the right ROM

			void drawLogo(float ticks, int centerX, int y, const Color& color);
			void drawRoom(int room, int x, int y, const Color& color);
			void drawSky(int x, const Recti& rect, const Color& color);
			// The feet are at the position
			void drawCharacter(bool badniks, int character, Pose pose, float ticks, float x, float y, bool toRight, const Color& color);
			void drawPortrait(bool badniks, int character, const Recti& rect, const Color& color);		// The head
			void drawCapsule(float x, float y, const Color& color);
			void drawFlicky(float ticks, float x, float y, bool toRight, const Color& color);

			void drawWindow(int x, int y, const Color& color);			// The big monitor
			void drawPart(Part part, int index, const Recti& rect, const Color& color);

			static const std::string& getName(bool badniks, int character);

		private:
			Picture* getActorPicture(int character, const gear::SpriteFrame* frame, bool flip);
			Picture* getNorbertPicture(uint8 frame, bool flip);
			Picture* getCrewPicture(int character, Pose pose, float ticks, bool flip, int& outBottom);
			static void draw(const Picture& picture, float x, float y, float size, const Color& color);
			bool prepareRooms(int step);
			void prepareLogo();
			void preparePuzzles();
			void finishRoom(int room, const Bitmap& bitmap, int fromY);

		private:
			int mStep = 0;
			bool mFailed = false;
			std::unique_ptr<DrawerTexture> mColumns[ROOMS_PER_DECK];
			std::unique_ptr<Picture> mLogo;
			std::unique_ptr<Picture> mSky;
			std::unique_ptr<DrawerTexture> mWindow;
			std::unique_ptr<DrawerTexture> mParts;
			std::unique_ptr<Picture> mCapsule;
			std::unique_ptr<Picture> mFlicky[2][2];
			std::unique_ptr<Picture> mBadniks[MAX_PLAYERS][2][2];
			gear::BadnikPicture mBadnik;
			gear::Actor mActors[3];
			gear::SpriteFrame mNorbertStand;
			std::map<uint64, std::unique_ptr<Picture>> mPictures;
		};
	}
}

#endif
