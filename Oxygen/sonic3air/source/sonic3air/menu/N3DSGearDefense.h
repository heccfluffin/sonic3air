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

#include "oxygen/platform/3ds/N3DSHeists.h"


namespace n3ds
{
	namespace gear
	{
		class VaultDefense
		{
		public:
			enum class Phase { OFF, LOADING, PLAYING, CHOICE, OVER, RESULT };		// In "CHOICE", it's time for a power-up
			enum class Kind { HEIST, ALARM, DAILY, RAID };
			struct Setup
			{
				Kind mKind = Kind::HEIST;
				uint8 mSquad = 0;			// For a raid: who comes, see "n3ds::heists"
				std::string mFrom;			// And whose they are
				std::string mRival;			// For the heist of the day: the best friend nearby, if there's one
				uint32 mRivalScore = 0;
			};

		public:
			void start(BankMachine& bank, uint8 characters, const Setup& setup);		// Also for another try
			void again();				// The next one, or the same if it's the one of the day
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
			inline int getNumWaves() const	{ return (int)mPlan.mWaves.size(); }
			inline Kind getKind() const		{ return mSetup.mKind; }
			bool takeRaidResult(int& outStolen);		// Once after each raid, also if the player left
			static Recti getPerkRect(int index)	{ return Recti(8 + index * 104, 48, 96, 124); }		// Those three to choose from
			void choosePerk(int index);
			inline int getScore() const		{ return mScore; }
			std::string getHint() const;	// How to play, empty after a while

		private:
			enum class Role : uint8 { RUNNER, WALKER, HOPPER, FLIER, SPIKY, BOSS, SPECIAL, SHOOTER, _NUM };		// "SPECIAL" is one of the special bosses
			enum class State : uint8 { COMING, GRABBING, FLEEING, SHOOTING, BEATEN, GONE };
			enum class Mode : uint8 { NORMAL, BALL, CHARGE, FLYING, GLIDING, HURT };

			struct Thief
			{
				Role mRole = Role::RUNNER;
				int mVariant = 0;			// Which one of them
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
				float mKnock = 0.0f;		// Thrown back that fast
				int mSize = 2;				// In halves
				bool mShield = false;		// In front of them
				int mClang = 0;				// Ticks after a hit on that
				bool mGolden = false;
				int mVisits = 0;			// A special boss comes back that many times
				int mMove = 0;				// What Mecha Sonic is up to
				int mMoveTicks = 0;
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
				bool mLost = false;			// It got shot out of the capsule: gone in a moment, unless someone catches it
			};
			struct Shot
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mTicks = 0;
				int mBadnik = 0;
				bool mAtVault = false;		// Or at the player
				bool mKnockedAway = false;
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
			struct Bird
			{
				Vec2f mPosition;
				bool mToRight = false;
				int mTicks = 0;				// It's tired for so long
			};
			struct Body
			{
				float mSpeed;
				int mHalfWidth;				// To be hit
				int mHalfHeight;
				int mPoints;
			};
			struct Blast
			{
				float mX = 0.0f;
				float mY = 0.0f;
				int mTicks = 0;
			};

		private:
			int random(int range);
			void restart();
			void applyPerk(heists::Perk perk);
			inline bool has(heists::Perk perk) const	{ return (mPerks & (1u << (int)perk)) != 0; }
			inline bool isTwist(heists::Twist twist) const	{ return mPlan.mTwist == twist; }
			float getGravity(float gravity) const	{ return isTwist(heists::Twist::MOON) ? (gravity * 0.5f) : gravity; }
			Body getBody(const Thief& thief) const;
			bool isHero() const			{ return mPlan.mBoss == heists::Boss::KNUCKLES; }		// The special boss
			int getVaultLevel() const;
			float getTopSpeed() const;
			bool isFlying(const Thief& thief) const;
			float getHalf(const Thief& thief) const;		// Of their height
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
			void stepMechaSonic(Thief& thief, float speed);
			bool stepBeaten(Thief& thief);
			void stepWaves();
			void stepThings();
			void checkHits();
			void spawn(const heists::Robber& robber);
			void shoot(const Thief& thief, bool atVault);
			void stepShots();
			bool shieldHolds(float fromX);		// True if it took the hit
			int getShieldLevel() const;
			inline bool isStarry() const	{ return mStarTicks > 0; }		// Nothing hurts
			void hit(Thief& thief, bool byGadget);		// Off with the helmet, or it's popped
			void pop(Thief& thief, bool byGadget);
			void spillRings(Thief& thief, int count, float spread, float up);
			void stepBird(Bird& bird, int level);
			void stepGadgets();
			float getOilReach() const;		// 0 without any
			void hurt(float fromX);
			void setMode(Mode mode);
			float getRadius() const;
			void finish();
			void addNote(float x, float y, const std::string& text, uint32 color);
			const BadnikPicture& getPicture(const Thief& thief) const  { return mPictures[(int)thief.mRole][thief.mVariant]; }
			void drawThief(Canvas& canvas, const Thief& thief) const;
			void drawLoot(Canvas& canvas, const Thief& thief, const Vec2i& back, const Vec2i& bottom) const;
			void drawPlayer(Canvas& canvas) const;
			void drawShieldOf(Canvas& canvas, const Thief& thief, int frontX, int middleY) const;
			std::string getBossName() const;
			void drawDarkness(Canvas& canvas, const Recti& room) const;
			void drawBossBar(Canvas& canvas, const Recti& room) const;
			void drawChoice(Canvas& canvas, const Recti& room) const;
			void drawShots(Canvas& canvas) const;
			void drawFireRing(Canvas& canvas) const;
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

			Setup mSetup;
			heists::Plan mPlan;
			heists::Twist mLastTwist = heists::Twist::NONE;
			int mLoadingTicks = 0;
			uint32 mPerks = 0;				// A bit for each
			heists::Perk mOffer[3] = { heists::Perk::FIRE, heists::Perk::FIRE, heists::Perk::FIRE };
			int mChosen = 1;
			SpriteFrame mMonitors[3];		// With what's on offer
			int mFireTicks = 0;				// Until it burns again
			int mSparkTicks = 0;
			int mStarTicks = 0;				// How long it lasts
			bool mIsSuper = false;			// The golden kind of it
			bool mUsedLife = false;
			bool mSawShooter = false;
			int mJackpots = 0;
			int mRaidStolen = -1;			// -1 for nothing to tell
			int mBossHits = 1;				// All of them at the start

			Actor mActor;
			Actor mRival;					// If it's one of the heroes who comes for the rings
			BadnikPicture mPictures[(int)Role::_NUM][heists::NUM_VARIANTS];
			Vec2i mHats[(int)Role::_NUM][heists::NUM_VARIANTS][2];		// Where one would sit, on each frame
			Vec2i mBacks[(int)Role::_NUM][heists::NUM_VARIANTS][2];		// The same for the sack
			bool mIsChristmas = false;
			SpriteFrame mCritters[2][3];
			int mPreparedCritters = 0;

			Player mPlayer;
			uint32 mDate = 0;				// Today
			int mHeist = 1;					// Which one it is in this vault: they get better
			int mGimmickTicks = 0;
			float mWind = 0.0f;				// -1 to 1
			float mBelt = 0.0f;				// Pixels per tick
			float mBeltMotion = 0.0f;
			int mGadgets[4] = { 0, 0, 0, 0 };		// Levels, see "ringbank::Gadget"
			int mZapperTicks = 0;			// Until the next one
			int mZapTicks = 0;				// The beam
			Vec2f mZapFrom;
			Vec2f mZapTo;
			Bird mBirds[2];
			int mShieldTicks = 0;			// Until it's back
			std::vector<Thief> mThieves;
			std::vector<LooseRing> mLooseRings;
			std::vector<Shot> mShots;
			std::vector<Critter> mFreed;
			std::vector<Note> mNotes;
			std::vector<Blast> mBlasts;
			int mRings = 0;
			int mWave = 0;
			int mSpawned = 0;
			int mSpawnIn = 0;
			heists::Random mSpawns = heists::Random(1);		// Where they come from; the same each time for the heist of the day
			int mLastSides = 0;				// How many came from the same side: negative for the left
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
