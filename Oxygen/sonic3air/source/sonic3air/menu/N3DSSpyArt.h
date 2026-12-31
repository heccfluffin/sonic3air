/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pictures for Eggspionage (see N3DSSpyShow). The rooms are put together from the zones in the ROM.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyRides.h"
#include "sonic3air/menu/N3DSSpyProps.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSGuests.h"
#include "sonic3air/menu/N3DSSpyJobs.h"

#include <map>
#include <memory>


namespace n3ds
{
	namespace spygame
	{
		enum class Pose : uint8 { STAND, WALK, BALL, WORK, HURT };

		enum class Part : uint8 { RING, STATIC };

		class Art
		{
		public:
			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mSize;
				Vec2i mOrigin;
				Vec2i mHead = Vec2i(-1, 0);		// The middle of its upper end, once somebody has asked for it
			};

		public:
			void start();
			void release();
			void setMap(int map);				// Its rooms need to be prepared then
			int getMapIndex() const				{ return mMap; }
			bool prepare();						// One thing each time. False if everything is there
			int getPercent() const;
			bool hasFailed() const				{ return mFailed; }		// Not the right ROM

			// Characters from mods. They're drawn like one of the crew, with the number from here. -1 if there's no such one
			int getCostume(const guests::Look& look);
			void clearCostumes();
			void setHat(bool badniks, int character, int hat);		// From then on, wherever they're drawn. 0 for none
			void clearHats()					{ mHats.clear(); }
			void drawHat(int hat, int frame, float x, float y, bool flip, const Color& color, float scale);		// On its own. The position is the middle of its lower end

			void drawLogo(bool isHunt, int centerX, int y, const Color& color);
			inline bool hasRide(int room) const	{ return ((mGapsWithRide >> room) & 1) != 0; }
			void drawRoom(int room, int x, int y, const Color& color, int from = 0, int width = spygame::ROOM_WIDTH);
			void setBackdrop(int station);		// For its little game
			void drawSky(int x, const Recti& rect, const Color& color);
			// The feet are at the position
			void drawCharacter(bool badniks, int character, Pose pose, float ticks, float x, float y, bool toRight, const Color& color, float scale = 1.0f, const Vec2f& stretch = Vec2f(1.0f, 1.0f));
			// The whole figure with its feet at the lower end of the rectangle, and smaller if it doesn't fit in there
			void drawFigure(bool badniks, int character, const Recti& rect, const Color& color);
			Rectf getBounds(bool badniks, int character);		// What there is to see of them while they stand around, seen from their feet
			void drawPortrait(bool badniks, int character, const Recti& rect, const Color& color, float zoom = 1.0f);		// The head
			void drawCapsule(float x, float y, const Color& color, float scale = 1.0f);
			void drawDoctor(float ticks, float x, float y, const Color& color);		// Robotnik himself, in his Egg Mobile
			void drawProp(props::Prop prop, float x, float y, bool flip, const Color& color, float scale = 1.0f);
			void drawThing(int kind, float x, float y, const Color& color, const Vec2f& stretch = Vec2f(1.0f, 1.0f));		// For hide and seek
			void makeHole(int room, int x);		// In the wall, in the shape of somebody who's jumped through it
			void repairHoles();
			void drawWawarioPortrait(const Recti& rect, bool laughs, const Color& color);
			void drawFlicky(float ticks, float x, float y, bool toRight, const Color& color);

			void getFace(bool badniks, int character, uint32* outPixels);		// 16 x 16, for the map
			bool getFigure(bool badniks, int character, int size, uint32* outPixels);		// All of them, "size" x "size", for the select screen
			void drawPart(Part part, int index, const Recti& rect, const Color& color);

			static const std::string& getName(bool badniks, int character);
			static int getCrewBody(int character);			// 0 Sonic, 1 Tails, 2 Knuckles
			static uint32 getCrewFur(int character);		// 0 for their own
			static uint32 dye(uint32 pixel, int body, uint32 fur);
			static const char* getKind(bool badniks, int character);		// Who that's supposed to be

		private:
			Picture* getActorPicture(int character, const gear::SpriteFrame* frame, bool flip);
			Picture* getNorbertPicture(uint8 frame, bool flip);
			Picture* getCrewPicture(int character, Pose pose, float ticks, bool flip, int& outBottom);
			Picture* getGuestPicture(int costume, Pose pose, float ticks, bool flip, int& outBottom);
			void drawHatOn(bool badniks, int character, Picture& picture, float ticks, float x, float y, bool toRight, float size, const Color& color);
			Picture* getHatPicture(int hat, int frame, bool flip);
			static void draw(const Picture& picture, float x, float y, float size, const Color& color);
			bool prepareRooms();
			void prepareGaps();
			void prepareLogo(bool isHunt);
			void prepareParts();
			bool finishRoom(int room, const Bitmap& bitmap, int fromY, int bodyY);

		private:
			int mStep = 0;
			int mMap = 0;
			int mMapStep = 0;
			int mGapStep = 0;
			bool mIsPainting = false;			// One of the rooms, right now
			rides::Progress mPaintProgress;
			bool mFailed = false;
			static const int ATLAS_COLUMNS = 6;			// Up to six rooms fit into one picture
			uint32 mGapsWithRide = 0;
			std::unique_ptr<DrawerTexture> mColumns[ATLAS_COLUMNS];
			struct Repair { int mColumn = 0; Recti mRect; std::vector<uint32> mPixels; };		// What was there before
			std::vector<Repair> mRepairs;
			std::unique_ptr<Picture> mLogo[2];
			bool mSkyIsOpaque = false;
			std::unique_ptr<Picture> mSky;
			std::unique_ptr<DrawerTexture> mParts;
			std::unique_ptr<Picture> mCapsule;
			std::unique_ptr<Picture> mDoctor[2];
			std::unique_ptr<Picture> mFlicky[2][2];
			std::unique_ptr<Picture> mProps[props::NUM_PROPS][2];
			std::unique_ptr<Picture> mThings[hunt::NUM_KINDS];
			std::unique_ptr<Picture> mBadniks[MAX_PLAYERS][2][2];
			gear::BadnikPicture mBadnik;
			uint32 mBadnikFaces[MAX_PLAYERS][16 * 16] = { { 0 } };
			gear::Actor mActors[3];
			gear::SpriteFrame mNorbertStand;
			std::map<uint64, std::unique_ptr<Picture>> mPictures;
			static const int FIRST_COSTUME = 100;
			struct Costume
			{
				guests::Look mLook;
				guests::Guest mGuest;
				bool mIsThere = false;
				std::unique_ptr<Picture> mPictures[guests::NUM_FRAMES][2];
			};
			std::vector<std::unique_ptr<Costume>> mCostumes;
			std::map<int, Rectf> mBounds;
			std::map<int, int> mHats;				// By the character
			std::map<int, std::unique_ptr<Picture>> mHatPictures;
		};
	}
}

#endif
