/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Vault Defense, a little game on the page of the Ring Bank. Robotnik's own badniks try to rob it: Sonic, Tails or
*	Knuckles stop them, with the console's buttons, while everything else stands still. What's left in the capsule pays a bonus once a day.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearBank.h"
#include "sonic3air/menu/N3DSGearRadar.h"


namespace n3ds
{
	namespace gear
	{
		class VaultDefense
		{
		public:
			enum class Phase { OFF, LOADING, PLAYING, OVER, RESULT };

		public:
			void start(BankMachine& bank, uint8 characters, bool isAlarm);		// Also for another try
			void stop();				// The buttons, the music and the game go back to where they were
			void update(float seconds, uint32 heldKeys);			// Those of the 3DS
			bool takeChanged();			// There's something new to draw
			void draw(Canvas& canvas, const Recti& room);

			inline Phase getPhase() const	{ return mPhase; }
			inline bool isRunning() const	{ return mPhase != Phase::OFF; }
			inline bool isPaused() const	{ return mPaused; }
			inline bool wantsToLeave() const  { return mWantsToLeave; }
			inline int getRings() const		{ return mRings; }
			inline int getWave() const		{ return mWave; }
			inline int getNumWaves() const	{ return (int)mWaves.size(); }
			inline bool isAlarm() const		{ return mIsAlarm; }
			inline int getScore() const		{ return mScore; }
			std::string getHint() const;	// How to play, empty after a while

		private:
			enum class Role : uint8 { RUNNER, WALKER, HOPPER, FLIER, SPIKY, BOSS, _NUM };
			enum class State : uint8 { COMING, GRABBING, FLEEING, GONE };
			enum class Mode : uint8 { NORMAL, BALL, CHARGE, FLYING, GLIDING, HURT };

			struct Thief
			{
				Role mRole = Role::RUNNER;
				State mState = State::COMING;
				float mX = 0.0f;			// The middle
				float mY = 0.0f;
				float mSpeedY = 0.0f;
				bool mOnFloor = false;
				float mGoal = 0.0f;
				int mSide = 1;				// Where they came from: -1 for the left
				bool mToRight = false;
				int mTicks = 0;
				int mLoot = 0;
				int mHits = 1;
				int mFlash = 0;
			};
			struct Player
			{
				Mode mMode = Mode::NORMAL;
				float mX = 0.0f;
				float mY = 0.0f;			// The middle
				float mSpeedX = 0.0f;
				float mSpeedY = 0.0f;
				bool mOnGround = true;
				bool mToRight = true;
				bool mDucking = false;
				bool mUsedMove = false;		// The one in the air
				int mDrop = 0;				// How long the button has been held for a drop dash
				float mCharge = 0.0f;
				float mStride = 0.0f;
				int mSafe = 0;				// Ticks after a hit
				int mFlight = 0;
				int mCombo = 0;
			};
			struct LooseRing
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mTicks = 0;
			};
			struct Critter
			{
				float mX = 0.0f;
				float mY = 0.0f;
				float mSpeedX = 0.0f;
				float mSpeedY = 0.0f;
				bool mIsFlicky = false;
				bool mLanded = false;
			};
			struct Note			// Points, or what got lost
			{
				float mX = 0.0f;
				float mY = 0.0f;
				int mTicks = 0;
				std::string mText;
				uint32 mColor = 0;
			};
			struct Blast
			{
				float mX = 0.0f;
				float mY = 0.0f;
				int mTicks = 0;
			};

		private:
			int random(int range);
			void makeWaves();
			float getSpeed() const;			// Of the robbers
			int getGrabTicks() const;
			int getLoot(const Thief& thief) const;		// What fits into the sack
			float getLiftY() const;			// On the screen
			float findSurface(float x, float feet, float newFeet) const;		// Where they land, or a negative value
			void stepGimmick();
			bool prepare();
			void step(uint32 held, uint32 pressed);
			void stepPlayer(uint32 held, uint32 pressed);
			void stepThief(Thief& thief);
			void stepWaves();
			void stepThings();
			void checkHits();
			void spawn(Role role);
			void pop(Thief& thief, bool byGadget = false);
			void stepGadgets();
			float getOilReach() const;		// 0 without any
			void hurt(float fromX);
			void setMode(Mode mode);
			float getRadius() const;
			void finish();
			void addNote(float x, float y, const std::string& text, uint32 color);
			const BadnikPicture& getPicture(const Thief& thief) const  { return mPictures[(int)thief.mRole]; }
			void drawThief(Canvas& canvas, const Thief& thief) const;
			void drawLoot(Canvas& canvas, const Thief& thief, const Vec2i& back, const Vec2i& bottom) const;
			void drawPlayer(Canvas& canvas) const;
			void drawResult(Canvas& canvas, const Recti& room) const;

		private:
			BankMachine* mBank = nullptr;
			Phase mPhase = Phase::OFF;
			int mPhaseTicks = 0;
			int mTick = 0;
			float mTime = 0.0f;
			uint32 mHeld = 0;
			uint32 mPressed = 0;
			bool mPaused = false;
			bool mChanged = false;
			bool mWantsToLeave = false;
			bool mGameHeld = false;			// It stood still for this
			float mGameSpeed = 1.0f;
			uint32 mRandom = 1;

			Actor mActor;
			BadnikPicture mPictures[(int)Role::_NUM];
			Vec2i mHats[(int)Role::_NUM][2];		// Where one would sit, on each frame
			Vec2i mBacks[(int)Role::_NUM][2];		// The same for the sack
			bool mIsChristmas = false;
			SpriteFrame mCritters[2][3];
			int mPreparedCritters = 0;

			Player mPlayer;
			int mHeist = 1;					// Which one it is in this vault: they get better
			bool mIsAlarm = false;			// Pays more
			std::vector<std::string> mWaves;
			int mGimmickTicks = 0;
			float mWind = 0.0f;				// -1 to 1
			float mBelt = 0.0f;				// Pixels per tick
			float mBeltMotion = 0.0f;
			int mGadgets[4] = { 0, 0, 0, 0 };		// Levels, see "ringbank::Gadget"
			int mZapperTicks = 0;			// Until the next one
			int mZapTicks = 0;				// The beam
			Vec2f mZapFrom;
			Vec2f mZapTo;
			Vec2f mBird;
			bool mBirdToRight = false;
			int mBirdTicks = 0;				// It's tired for so long
			int mShieldTicks = 0;			// Until it's back
			std::vector<Thief> mThieves;
			std::vector<LooseRing> mLooseRings;
			std::vector<Critter> mFreed;
			std::vector<Note> mNotes;
			std::vector<Blast> mBlasts;
			int mRings = 0;
			int mWave = 0;
			int mSpawned = 0;
			int mSpawnIn = 0;
			int mScore = 0;
			int mPopped = 0;

			int mSaved = 0;
			uint32 mPaid = 0;
			bool mWasPaid = false;			// Today, before this one
			bool mNewBest = false;
		};
	}
}

#endif
