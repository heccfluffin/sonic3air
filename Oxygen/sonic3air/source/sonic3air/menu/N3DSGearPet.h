/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: where the pet lives on the Sonic Gear, a corner of its own zone. It can be petted, fed and played with, and pets
*	of friends nearby come to visit.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSPetArt.h"


namespace n3ds
{
	namespace gear
	{
		class PetRoom
		{
		public:
			// Everything in here is drawn in half the resolution, so the pet is nice and large
			static const int WIDTH = 154;
			static const int HEIGHT = 60;

		public:
			void open();
			void release();
			bool prepare();				// One thing each time. False if there's nothing left to do
			void step(bool touched, const Vec2i& finger);		// 15 times a second; the finger in this room's pixels
			void draw(Canvas& canvas, int x, int y);

			void changeLook();			// After another color or hat
			bool feed();				// False if it doesn't want anything now, see the status
			void tellSkills();			// In the status, something else each time
			void setVisitor(uint64 id, const std::string& name, const pet::Look& look);		// 0 for nobody

			inline const std::string& getStatus() const  { return mLine; }
			void say(const std::string& line, int ticks = 60);
			inline bool isOwnColor(pet::Color color) const  { return mPet.mPicture.isOwnColor(color); }
			void wonder(pet::Color color, bool isAgain);	// Robotnik does, about paint in the color that it has already

		private:
			enum class State { STAY, WALK, HOP, PETTED, EAT, TRICK, SLEEP };
			struct Buddy
			{
				PetPicture mPicture;
				State mState = State::STAY;
				int mTicks = 0;			// In that state
				int mWait = 20;
				float mX = 77.0f;
				float mGoal = 77.0f;
				float mHeight = 0.0f;	// Above the ground
				float mSpeed = 0.0f;	// Upwards
				bool mToRight = false;
			};
			struct Particle
			{
				PetThing mThing = PetThing::HEART;
				float mX = 0.0f;
				float mY = 0.0f;
				float mSpeedX = 0.0f;
				float mSpeedY = 0.0f;
				int mAge = 0;
				int mLife = 20;
			};
			struct Treat			// A ring that was thrown, or one for lunch
			{
				bool mActive = false;
				bool mIsMeal = false;
				float mX = 0.0f;
				float mY = 0.0f;
				float mSpeedX = 0.0f;
				float mSpeedY = 0.0f;
				int mTicks = 0;
			};

		private:
			int random(int range);
			std::string getName() const;
			void setState(Buddy& buddy, State state);
			void moveBuddy(Buddy& buddy, bool isVisitor);
			bool walk(Buddy& buddy, float goal, float speed);		// True if it's there
			void stepPet(bool touched, const Vec2i& finger);
			void stepTreat();
			void onCare(pet::Care care);
			void addParticle(PetThing thing, float x, float y, float speedX, float speedY, int life);
			void addHearts(const Buddy& buddy, int count);
			Recti getBox(const Buddy& buddy) const;
			int getGround(const Buddy& buddy) const;
			float getMiddle(const Buddy& buddy) const;

			void blit(const Bitmap& bitmap, int left, int top, bool flip, int turned = 0, int squash = 0);
			void drawBuddy(const Buddy& buddy);
			void drawWonder();

		private:
			std::vector<uint32> mBackground;
			std::vector<uint32> mPixels;
			int mKind = -1;
			int mTick = 0;
			uint32 mRandom = 12345;
			bool mIsNight = false;

			Buddy mPet;
			Buddy mVisitor;
			uint64 mVisitorId = 0;
			std::string mVisitorName;
			std::vector<Particle> mParticles;
			Treat mTreat;

			bool mWasTouched = false;
			bool mIsPetting = false;
			Vec2i mLastFinger;
			int mStroked = 0;				// Pixels
			int mStrokes = 0;
			int mSinceTouch = 0;
			int mPlayed = 0;
			int mSkillLine = 0;

			int mWonder = 0;				// Ticks since he's there, 0 for not at all
			uint32 mPaint = 0;				// What color it drips in
			int mWonders = 0;				// How often it happened

			std::string mLine;
			int mLineTicks = 0;
		};
	}
}

#endif
