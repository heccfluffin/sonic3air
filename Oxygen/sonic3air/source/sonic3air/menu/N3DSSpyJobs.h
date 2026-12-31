/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: The work aboard Eggspionage's ship. There's a little game for each station, on the bottom screen: all of them can be
*	played with the stylus and with the buttons.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearCanvas.h"

#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		class LittleGame
		{
		public:
			struct Controls
			{
				bool mDown = false;				// Just now
				bool mHeld = false;
				bool mReleased = false;
				float mX = 0.0f;
				float mY = 0.0f;
				uint32 mPressed = 0;			// Keys
				uint32 mKeys = 0;				// Held
			};

		public:
			void start(int station, bool isTrick, uint32 seed, const std::string& name, bool isUpload);
			void stop()							{ mActive = false; }
			void update(float timeElapsed, const Controls& controls);
			void draw(gear::Canvas& canvas);
			static void setBackdrop(const Bitmap& bitmap, const Vec2i& from);		// Of what's seen behind it: 160 x 88 pixels from there
			static void loadPictures();
			static void release();

			inline bool isActive() const		{ return mActive; }
			inline int getStation() const		{ return mStation; }
			inline bool isOver() const			{ return mDone >= 0.55f; }
			inline bool wantsToStop() const		{ return mStops; }
			uint8 takeSound();					// 0 for none

		private:
			int random(int range);
			float randomFloat()					{ return (float)random(1000) * 0.001f; }
			void mistake();
			void swipe();
			void goOn(uint8 sound);				// One step done
			void playSound(uint8 sound)			{ mSound = sound; }
			bool isAt(float x, float y, float radius) const;		// The stylus
			bool isTapped(float x, float y, float radius) const	{ return mControls.mDown && isAt(x, y, radius); }
			float getSway(int spot) const;		// Of a balloon
			Vec2f getDirection() const;			// The D-Pad or the Circle Pad

			void prepare();
			void play(float timeElapsed);
			void drawGame(gear::Canvas& canvas);

		private:
			bool mActive = false;
			bool mStops = false;
			bool mIsTrick = false;
			int mStation = 0;
			std::string mName;
			bool mIsUpload = false;				// The second half of a job in two places
			Work mWork = Work::PUMP;
			Controls mControls;
			uint32 mRandom = 1;
			uint8 mSound = 0;
			float mTime = 0.0f;
			float mFlash = -1.0f;				// Since the last mistake
			float mDone = -1.0f;				// Since it's finished
			int mStep = 0;
			int mLength = 1;					// Steps until it's done

			// What they mean is up to each game
			static const int NUM_SPOTS = 9;
			int mOrder[NUM_SPOTS] = { 0 };
			float mValues[NUM_SPOTS] = { 0.0f };
			Vec2f mSpots[NUM_SPOTS];
			Vec2f mPosition;
			Vec2f mLast;
			float mTimer = 0.0f;
			float mAngle = 0.0f;
			float mAnimation = 0.0f;
			int mCursor = 0;
			int mRefusals = 0;					// It works sooner or later
			int mExcuse = 0;
			bool mIsHolding = false;
			bool mIsReady = false;
		};
	}
}

#endif
