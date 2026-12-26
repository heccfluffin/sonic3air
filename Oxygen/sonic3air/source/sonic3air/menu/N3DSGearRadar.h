/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Badnik Radar in the Sonic Gear. A scan finds the signal of a wild badnik, which drifts around on the screen:
*	keep a finger on it until it's locked. Everything caught goes into the collection, with the pictures from the player's ROM.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearCanvas.h"

#include "oxygen/platform/3ds/N3DSBadniks.h"


namespace n3ds
{
	namespace gear
	{
		struct BadnikPicture		// Two frames, so it moves a bit
		{
			int mIndex = -1;
			bool mOnlyBody = false;	// Someone else takes care of the parts that move
			int mPrepared = 0;
			Bitmap mFrames[2];
			Vec2i mOrigins[2];

			void set(int index, bool onlyBody = false);
			bool prepare();			// One frame each time. True if something is new
			void draw(Canvas& canvas, int centerX, int centerY, int maxWidth, int maxHeight, int frame, Canvas::Look look = Canvas::Look::NORMAL, uint32 color = 0, bool enlarge = false) const;
		};

		bool getBadnikHead(int index, int frame, Vec2i& outPosition);		// Where a hat goes, from the origin; false if it isn't known

		// Single frames of its mappings, for attacks and the like. "ofParts" for the ones that belong to its parts, if these are separate
		void drawBadnikFrames(int index, const uint8* frames, int count, bool ofParts, const std::function<void(int, Bitmap&, const Vec2i&)>& receive);

		uint32 getRarityColor(badniks::Rarity rarity);
		const char* getRarityName(badniks::Rarity rarity);

		class BadnikRadar
		{
		public:
			enum class State { IDLE, SEARCHING, TRACKING, CAUGHT };

		public:
			void open();
			void release();
			bool prepare();
			void step(const Recti& scope, bool touched, const Vec2i& finger);		// 15 times a second

			void start();			// Only with a signal left
			void stop();			// The signal stays for the next time

			inline State getState() const	{ return mState; }
			std::string getStatus() const;
			std::string getZoneText() const;		// Where the player is, empty if that's nowhere special

			void drawScope(Canvas& canvas, const Recti& scope, uint32 neon);
			void drawInfo(Canvas& canvas, const Recti& rect, uint32 neon);
			uint64 getInfoHash() const;

		private:
			void makeScope(Canvas& canvas, const Recti& scope, uint32 neon);
			void catchIt();
			float getHeat() const;		// 1 with the finger right on it

		private:
			State mState = State::IDLE;
			int mTick = 0;
			int mStateTicks = 0;
			int mZone = -1;
			uint32 mRandom = 1;

			badniks::Signal mSignal;
			Vec2f mBlip;				// From the middle of the scope
			float mDirection = 0.0f;
			float mLock = 0.0f;			// 1 is caught
			bool mTouched = false;
			Vec2f mFinger;
			int mSinceBeep = 0;

			badniks::Collection::Catch mCatch;
			std::vector<std::string> mRewards;
			BadnikPicture mPicture;

			std::vector<uint32> mScope;
			std::vector<uint8> mAngles;		// 0 outside of it
		};

		class BadnikAlbum
		{
		public:
			static const int CELLS = 10;
			static const int NUM_PAGES = (badniks::NUM_BADNIKS + CELLS - 1) / CELLS;

		public:
			void open();
			void release();
			bool prepare();
			void turnPage(int direction);
			void select(int cell);			// For its note
			inline int getPage() const		{ return mPage; }
			inline int getSelected() const	{ return mSelected; }		// Which badnik, or -1
			std::string getStatus() const;
			void drawCell(Canvas& canvas, const Recti& rect, int cell, int tick, bool pressed) const;
			inline int getIndex(int cell) const		{ return mPage * CELLS + cell; }

		private:
			void showPage();

		private:
			int mPage = 0;
			int mSelected = -1;
			BadnikPicture mPictures[CELLS];
		};
	}
}

#endif
