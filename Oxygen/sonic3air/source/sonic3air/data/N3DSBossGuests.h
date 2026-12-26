/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: three bosses that turn up in any act - Hey Ho with his axe, the machine with the iron balls (Death Ball), and
*	Heat Arms with the big hand below. As dangers of the Chaos Challenge, as chasers on Doom days, and as pranks from friends.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace bossguests
	{
		enum class Kind : uint8 { HEY_HO, BOWLER, HEAT_ARMS, _NUM };
		enum class Mode : uint8
		{
			DANGER,		// Comes, tries a few times, and leaves again
			CHASE,		// Keeps up with the character, for some seconds
			PRANK		// Doesn't hurt anybody: they get knocked around, that's all
		};
		enum class News : uint8 { NONE, GOT_THEM, SENT_BACK, THROWN, HURT, BEATEN };		// What just happened

		bool prepare(Kind kind);		// Unpacks its sprites; true if there was something to do. That takes a moment

		class Guest
		{
		public:
			void start(Kind kind, Mode mode);
			void leave();					// When it's a good moment for that
			inline void clear()				{ *this = Guest(); }
			void update();					// Before each new frame of the game, while the character is alive
			void draw() const;				// After it
			inline bool isActive() const	{ return mActive; }
			inline bool isBeaten() const	{ return mBeaten; }
			inline bool holdsCharacter() const	{ return mActive && mHolds; }
			inline News takeNews()			{ const News news = mNews; mNews = News::NONE; return news; }

		private:
			struct Ball
			{
				enum class State : uint8 { NONE, FALLING, ROLLING, BACK };
				State mState = State::NONE;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mFreeFrom = 0.0f;		// Nothing stops it above that
				float mAngle = 0.0f;
				int mAge = 0;
				bool mHit = false;
			};
			struct Bullet
			{
				bool mActive = false;
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
			};
			struct Arm
			{
				bool mActive = false;
				float mX = 0.0f;
				float mGround = 0.0f;
				float mRise = 0.0f;
				int mHits = 0;
				int mPause = 0;
				int mVolleys = 0;
				int mFlash = 0;
				bool mInwardsRight = false;
				bool mSinks = false;
			};

			int pick(int danger, int chase, int prank) const;
			float pick(float danger, float chase, float prank) const;
			void next(int move);
			void fly(const Vec2f& goal, float fastest, float acceleration);
			bool strike(bool fromRight, float speedX, float speedY);
			void takeHit();
			void updateHeyHo();
			void updateBowler();
			void updateBalls();
			void updateHeat();
			void updateArms();
			void updateHand();
			void updateBullets();
			Vec2f getJoint(int arm, int joint) const;
			void drawHeyHo() const;
			void drawBowler() const;
			void drawHeat() const;

		private:
			Kind mKind = Kind::HEY_HO;
			Mode mMode = Mode::DANGER;
			bool mActive = false;
			bool mLeaving = false;
			bool mBeaten = false;
			bool mHolds = false;
			bool mFacingRight = false;
			bool mStruck = false;			// This time
			News mNews = News::NONE;
			int mMove = 0;
			int mTicks = 0;					// Since that began
			int mAge = 0;
			int mRound = 0;
			int mHitsLeft = 0;
			int mFlash = 0;
			Vec2f mPosition;
			Vec2f mSpeed;
			float mGround = 0.0f;
			static const int NUM_BALLS = 3;
			static const int NUM_BULLETS = 10;
			Ball mBalls[NUM_BALLS];
			Bullet mBullets[NUM_BULLETS];
			Arm mArms[2];
		};

		// The Chaos Challenge's dangers, any of the three
		void clearDangers();
		void updateDanger(Kind kind, bool quiet);		// Once per frame of the game; whoever is there takes off when it's quiet
		void drawDangers();

		void paintIcon(Kind kind, bool isDoom, Bitmap& bitmap);		// Over what's there already
	}
}

#endif
