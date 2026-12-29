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
#include "sonic3air/menu/N3DSGearAttacks.h"
#include "sonic3air/menu/N3DSGearBank.h"
#include "sonic3air/menu/N3DSGearRadar.h"

#include "oxygen/platform/3ds/N3DSHeists.h"
#include "oxygen/platform/3ds/N3DSRaidCrew.h"


namespace n3ds
{
	namespace gear
	{
		class VaultDefense
		{
		public:
			enum class Phase { OFF, LOADING, PLAYING, CHOICE, CHASE, OVER, RESULT };		// In "CHOICE", it's time for a power-up, and "CHASE" is after the stolen Egg Mobile
			enum class Kind { HEIST, ALARM, DAILY, RAID };
			struct Setup
			{
				Kind mKind = Kind::HEIST;
				uint8 mSquad = 0;			// For a raid from an older build: who comes, see "n3ds::heists"
				bool mHasCrew = false;		// For all others
				raids::Crew mCrew;
				bool mIsPractice = false;	// The player's own badniks, just for fun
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
			inline bool isPractice() const	{ return mSetup.mIsPractice; }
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
				int mAttack = 0;			// 0: nothing, 1: about to, 2: right now
				int mAttackTicks = 0;
				int mAttackIn = 0;			// Until the next one
				Vec2f mAim;
				int mStars = 4;				// What's still flying around it
				bool mLaunched = false;		// It has no shell anymore
				std::vector<Vec2f> mTrail;	// Where the head was, pixel by pixel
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
				bool mBounced = false;		// Up for as long as it takes, whatever the button does
				bool mInWater = false;
				int mMist = 0;				// Ticks in Toxomister's gas
				int mShakes = 0;			// How often he turned around, one time after the other
				int mShakeTicks = 0;
				int mLastWay = 0;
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
				uint8 mRole = 0;			// Whose pictures it uses
				uint8 mVariant = 0;
				int8 mFirst = -1;			// The first of them, or none
				uint8 mCount = 1;
				float mGravity = 0.0f;
				bool mAtVault = false;		// Or at the player
				bool mKnockedAway = false;
				bool mRolls = false;		// One of the big balls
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
			struct Hazard			// What hurts, apart from themselves
			{
				Vec2f mPosition;
				float mHalfWidth;
				float mHalfHeight;
				bool mHarmlessToBalls;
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
				bool mIsIce = false;		// Just a splinter
				Vec2f mSpeed;
			};

			// What else there is to do, see N3DSGearJobs.cpp
			struct Bomb
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mFuse = 0;
				float mTurn = 0.0f;
				bool mCarried = false;
				bool mKicked = false;		// On its way back
				int mPause = 0;				// Until it can be hit again
			};
			enum class ClawState : uint8 { AWAY, COMES, GRABS, LEAVES, FOLLOWS, SHAKES, DROPS, RESTS, RISES, GONE };
			struct Claw
			{
				ClawState mState = ClawState::AWAY;
				float mX = 160.0f;
				float mY = 0.0f;
				float mSpeedY = 0.0f;
				int mTicks = 0;
				int mHits = 0;
				int mLoot = 0;
				int mFlash = 0;
				int mVisits = 0;
				int mDrops = 0;
			};
			struct Mound				// Somebody is about to come up there
			{
				heists::Robber mRobber;
				float mX = 0.0f;
				int mTicks = 0;
			};
			enum class ChaseStage : uint8 { NONE, STEAL, RUN, WON, LOST, DONE };
			struct Obstacle
			{
				enum Kind : uint8 { CRATE, SPIKES, BAR };
				Kind mKind = CRATE;
				float mX = 0.0f;
				bool mGone = false;
			};
			struct Chase
			{
				ChaseStage mStage = ChaseStage::NONE;
				int mTicks = 0;
				float mScroll = 0.0f;
				Vec2f mCar;
				int mHits = 0;
				int mFlash = 0;
				int mLoot = 0;
				int mMissed = 0;			// Rings that fell off and nobody caught
				int mNext = 0;				// Until the next obstacle
				int mBombIn = 0;
				int mLeakIn = 0;
				std::vector<Obstacle> mObstacles;
				std::vector<Shot> mBombs;
				std::vector<LooseRing> mRings;
			};
			static const int NUM_SWITCHES = 3;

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
			void stepIcicle();
			void stepGimmickOfPlayer();		// What bounces it, and the water
			bool isIcy() const;
			inline bool isUnderWater(float y) const	{ return mWater > 0.0f && y > mWater; }
			void drawThings(Canvas& canvas) const;
			void drawWater(Canvas& canvas, const Recti& room) const;
			bool prepare();
			void step(uint32 held, uint32 pressed);
			void stepPlayer(uint32 held, uint32 pressed);
			void stepThief(Thief& thief);
			void stepMechaSonic(Thief& thief, float speed);

			// The bosses out of the levels, see N3DSGearBosses.cpp
			bool isMachine() const;			// One of those is the special boss
			bool prepareMachine();
			Body getMachineBody() const;
			bool stepMachine(Thief& thief);
			void stepHeatArms(Thief& thief);
			void hitMachine(Thief& thief);
			void stepRoll(Shot& ball);
			Vec2f getReturn(const Shot& ball) const;
			Vec2f getJoint(int arm, int joint) const;
			void stepArms(Thief& thief);
			void hitArm(Thief& thief, int index);
			bool takesHit(Thief& thief);
			int getMachineHazards(const Thief& thief, Hazard (&outHazards)[8]) const;
			void drawMachine(Canvas& canvas, const Thief& thief, int flash) const;
			void drawPanic(Canvas& canvas) const;

			// What else there is to do, see N3DSGearJobs.cpp
			bool prepareJobs();
			void releaseJobs();
			heists::Job getJob() const;
			const char* getJobName() const;
			const char* getJobHint() const;
			void startJob();				// With each wave
			void stepJob();
			void finishJob();
			bool isJobBusy() const;			// The wave isn't over yet
			void explode(const Vec2f& position);
			void explodeBomb(Bomb& bomb);
			void stepBombs();
			uint32 stepCarrying(uint32 pressed);	// Returns the buttons that are left
			void stepClaw();
			bool digIn(const heists::Robber& robber);		// True if it comes out of the floor
			void stepMounds();
			void stepPower();
			bool areOutagesOver() const;
			bool startChase();				// False if there's none now
			inline bool isRacing() const	{ return mPhase == Phase::CHASE && mChase.mStage != ChaseStage::STEAL; }
			float getChaseX(float x) const;	// Where that is in the room
			void stumble(float fromX);
			void hitCar();
			void stepRunner(uint32 held, uint32 pressed);
			void stepCar();
			void stepChase(uint32 held, uint32 pressed);
			void endChase();
			void offerPerks();
			void drawCar(Canvas& canvas, int x, int y, bool flip) const;
			void drawJob(Canvas& canvas) const;
			void drawSwitches(Canvas& canvas) const;
			void drawInside(Canvas& canvas, const Recti& room);		// The vault and everyone in it
			void drawChase(Canvas& canvas, const Recti& room) const;
			void drawWipe(Canvas& canvas, const Recti& room) const;
			void drawSack(Canvas& canvas, int x, int y) const;

			// The attacks, see N3DSGearAttacks.cpp
			const Costume& getCostumeOf(const Thief& thief) const;
			const SpriteFrame* getExtra(const Thief& thief, int index) const;
			const SpriteFrame* getPose(const Thief& thief) const;		// If it's not one of the usual frames
			Vec2f getOrigin(const Thief& thief) const;		// Where the game would say it is
			Vec2f getSegment(const Thief& thief, int index) const;
			Vec2f getStar(const Thief& thief, int index) const;
			Vec2f getBall(const Thief& thief) const;
			float getChain(const Thief& thief) const;
			float getSwing(const Thief& thief) const;		// Ribot's weights		// How far they are out
			int getSegments(const Thief& thief) const;
			int getShotPause() const		{ return std::max(150 - mHeist * 2, 90); }
			bool isPuffed(const Thief& thief) const;
			bool isBiting(const Thief& thief) const;		// It holds on to the player
			bool isRock(const Thief& thief) const;
			bool letsBite(Thief& thief);					// Instead of getting hurt
			void stepBite(Thief& thief);
			bool shakesOff();								// Left, right, left, right. Or a spin dash
			void stepMist();
			void drawMist(Canvas& canvas) const;
			void stepGust(Thief& thief);
			void loseHat(Thief& thief);
			int getSink(const Thief& thief) const;			// How deep it is in its hatch
			bool isClinging(const Thief& thief) const;		// To the ceiling
			bool hasSpikesOnTop(const Thief& thief) const;
			int getWarning() const;			// Ticks before an attack
			bool wantsToAttack(const Thief& thief) const;
			void startTrail(Thief& thief);
			void followTrail(Thief& thief);
			float stepAttack(Thief& thief);	// How fast it goes on meanwhile, or a negative value if it has moved already
			void stopAttack(Thief& thief);
			void launch(const Thief& thief, const Vec2f& position, const Vec2f& speed, float gravity, int first, int count);
			void explode(Thief& thief);
			int getHazards(const Thief& thief, Hazard (&outHazards)[8]) const;
			void checkHazards();
			void drawExtra(Canvas& canvas, const Thief& thief, int index, const Vec2f& position, bool flip, int flash = 0) const;
			void drawAttack(Canvas& canvas, const Thief& thief, bool inFront) const;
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
			bool mSawAttack = false;
			int mJackpots = 0;
			int mRaidStolen = -1;			// -1 for nothing to tell
			int mBossHits = 1;				// All of them at the start

			Actor mActor;
			Actor mRival;					// If it's one of the heroes who comes for the rings
			BadnikPicture mPictures[(int)Role::_NUM][heists::NUM_VARIANTS];
			std::vector<SpriteFrame> mExtras[(int)Role::_NUM][heists::NUM_VARIANTS];		// For their attacks
			Vec2i mHats[(int)Role::_NUM][heists::NUM_VARIANTS][2];		// Where one would sit, on each frame
			Vec2i mBacks[(int)Role::_NUM][heists::NUM_VARIANTS][2];		// The same for the sack
			struct HeatArm
			{
				int mHits = 0;
				int mFlash = 0;
				int mPause = 0;			// Until it shoots
				float mRise = 0.0f;		// 1 is all the way
			};
			HeatArm mArms[2];
			std::vector<SpriteFrame> mRunner;		// Robotnik, on the run
			int mPanicTicks = 0;
			bool mPanicFromLeft = false;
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
			float mWater = 0.0f;			// Where it begins on the screen, 0 for none
			Vec2f mIcicle;
			float mIcicleSpeed = 0.0f;
			int mIcicleTicks = 0;			// Until it falls, below 0 when it does
			int mThingTicks[3] = { 0, 0, 0 };		// After something bounced off it
			int mThingPoints = 0;
			SpriteFrame mThings[3];
			bool mPreparedThings = false;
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

			heists::Random mJobRandom = heists::Random(1);	// The same for everyone, too
			int mJobTicks = 0;
			int mJobNext = 0;				// Until something happens
			int mJobDone = 0;
			int mJobFailed = 0;
			std::vector<Bomb> mBombs;
			Claw mClaw;
			std::vector<Mound> mMounds;
			float mDugFrom = 0.0f;			// Where the next one comes from, 0 for the sides
			bool mPowerOff = false;
			int mPowerFlash = 0;
			int mNextSwitch = 0;
			Vec2f mSwitches[NUM_SWITCHES];
			Chase mChase;
			std::vector<SpriteFrame> mClawFrames;
			std::vector<SpriteFrame> mCarFrames;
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
