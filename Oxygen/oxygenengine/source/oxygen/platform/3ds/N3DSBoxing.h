/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, the rules. He's a lot bigger than anybody else, and he tells what he's going to do just a bit
*	too early: step aside, duck or block, and then it's your turn. Three rounds, and a last punch that's larger than the ring.
*	The picture is "sonic3air/menu/N3DSBoxingRing". No graphics, sound or system calls in "Match", so it can be tested on a PC
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace boxing
	{
		static const int NUM_ROUNDS = 3;
		static const int INTRO_BAR = 112;			// Before the first round: as long as its song, which has 24 bars, unless somebody skips it
		static const int INTRO_TICKS = 24 * INTRO_BAR;
		static const int INTRO_DROP = 23 * INTRO_BAR + 5;	// Then he comes down, and lands right on the beat
		static const int KNOCKOUT_CRASH = 112;		// He flies for a while, and then there's something in the way
		static const int KNOCKOUT_TICKS = 252;
		static const int MAX_HEALTH = 100;
		static const int MAX_RINGS = 3;
		static const int COUNT_TICKS = 50;			// From one number to the next one while somebody's down
		static const int SHORT_MATCH_TICKS = 90 * 60;		// Then there's the bell, when he's just visiting

		enum class Phase : uint8_t { ENTRANCE, ROUND, FIGHT, HE_IS_DOWN, PLAYER_DOWN, LAST_PUNCH, ULTIMATE, KNOCKOUT, WON, LOST, BELL };

		// The very end: every move there is, one after the other, and each one has to be dodged. Then comes one that wants to go home
		static const int NUM_ULTIMATE = 9;
		static const int NUM_VOLLEYS = 3;

		enum class Move : uint8_t { STRAIGHT, FEINT, HOOK, BUMP, POUND, FLURRY, BREATH, BALL, SPIN, PHANTOMS, COMBO, GARLIC, CHARGE, COUNT };

		// One thing to get out of the way of
		enum class Hit : uint8_t { STRAIGHT, HOOK, BUMP, POUND, BREATH, BALL, SPIN, PHANTOM, CHARGE };

		struct Strike
		{
			Hit mHit = Hit::STRAIGHT;
			int8_t mSide = 1;						// Where it comes from, on the screen: -1 left, 1 right; PHANTOM can be 0
			int16_t mWind = 50;						// Ticks until it's there
			bool mIsRed = false;					// BALL: can be punched back
		};

		// What he does
		enum class Boxer : uint8_t
		{
			GUARD,				// Waits, gloves in front of something
			WIND,				// It's coming
			SWING,				// Just hit, or didn't
			OPEN,				// Missed. Now!
			HURT,				// Got one of many
			BLOCKED,			// Not there!
			LAUGH,				// Got one in, and is very happy about it
			GARLIC,				// Eats. It's good for him
			STAGGER,			// Shakes his head, and then he's back
			SWAY				// Gets out of the way himself! But whoever hits where he went...
		};

		enum class Player : uint8_t { READY, LEFT, RIGHT, DUCK, BLOCK, PUNCH, RING_PUNCH, HURT };

		struct Event
		{
			enum class Type : uint8_t
			{
				BELL, WIND, GLINT, SWING, MISSED, PLAYER_HIT, PLAYER_BLOCKED, HIT, COUNTER, GUARDED, RING, RING_PUNCH, NO_RING, BALL_BACK, LAND, LAUGH,
				EAT, HEALED, DOWN, COUNT, UP, PLAYER_DOWN, PLAYER_UP, LAST_PUNCH, PUSH, KNOCKOUT, WON, LOST, DODGE, DUCK, PUNCH, SAVED, SWAY, ULTIMATE, PASSED, AGAIN, VOLLEY, RAGE, STOMP, FULL, TELL, EARLY, PUNISH
			};
			Type mType;
			int mValue = 0;							// Damage, number, or which one
			int mSide = 0;
		};

		struct Buttons
		{
			bool mLeft = false, mRight = false, mDown = false, mUp = false, mBlock = false;		// Held
			bool mPunchLeft = false, mPunchRight = false, mRingPunch = false;					// Just pressed
		};

		class Match
		{
		public:
			// Whoever lost may go on with that round. The lesson is for the very first time: whatever's new comes one after the other then
			void start(uint32_t seed, bool isShort, int round = 0, bool isLesson = false, bool canSkip = true);
			void step(const Buttons& buttons, std::vector<Event>& outEvents);		// 60 times a second

			inline Phase getPhase() const			{ return mPhase; }
			inline int getPhaseTicks() const		{ return mPhaseTicks; }
			inline int getRound() const				{ return mRound; }				// From 0
			inline int getFirstRound() const		{ return mFirstRound; }
			inline bool isShort() const				{ return mIsShort; }
			inline bool canSkip() const				{ return mCanSkip; }
			inline int getTicks() const				{ return mTicks; }				// Of fighting

			inline Boxer getBoxer() const			{ return mBoxer; }
			inline int getBoxerTicks() const		{ return mBoxerTicks; }			// Since that began
			inline int getBoxerLength() const		{ return mBoxerLength; }		// How long it takes
			inline bool isGuardLow() const			{ return mIsGuardLow; }
			inline int getSwaySide() const			{ return mSwaySide; }		// -1 left, 1 right
			inline int getHurtSide() const			{ return mHurtSide; }			// Which glove it was
			inline bool isHurtHigh() const			{ return mIsHurtHigh; }
			inline bool isHurtHard() const			{ return mIsHurtHard; }
			inline Move getMove() const				{ return mMove; }
			inline Move getFavorite() const			{ return mFavorite; }			// What he can't stop doing in this round
			inline int getRage() const				{ return mRage; }				// Counts up while he stomps with rage and his bar fills up for the next round, otherwise 0
			inline bool isUltimate() const			{ return mIsUltimate; }
			inline int getPassed() const			{ return mPassed; }			// How many of them were dodged, NUM_ULTIMATE: it's the last one
			inline bool isLastBall() const			{ return mIsUltimate && mPassed >= NUM_ULTIMATE && mPhase == Phase::FIGHT; }		// He's up in the sky, with a huge bowling ball
			inline int getFlight() const			{ return (mBoxerLength > 100) ? 74 : (mBoxerLength - 12); }		// How long that one comes flying
			inline int getVolley() const			{ return mVolley; }			// How often it went back
			inline const Strike& getStrike() const	{ return mStrikes[mStrike]; }
			inline int getStrikeIndex() const		{ return mStrike; }
			inline int getNumStrikes() const		{ return mNumStrikes; }
			inline bool isGreen() const				{ return mIsGreen; }			// Garlic breath
			inline bool isBallReturned() const		{ return mIsBallReturned; }
			inline int getHitsLeft() const			{ return mHitsLeft; }

			inline Player getPlayer() const			{ return mPlayer; }
			inline int getPlayerTicks() const		{ return mPlayerTicks; }
			inline bool isPunchHigh() const			{ return mIsPunchHigh; }
			inline int getPunchSide() const			{ return mPunchSide; }

			inline int getHealth() const			{ return mHealth; }
			inline int getHisHealth() const			{ return mHisHealth; }
			inline int getHisMaxHealth() const		{ return mHisMaxHealth; }
			inline int getRings() const				{ return mRings; }
			inline int getCount() const				{ return mCount; }
			inline int getEffort() const			{ return mEffort; }				// Percent of what it takes to get up, or to push back the last punch
			inline int getTimesDown() const			{ return mTimesDown; }
			inline int getHitsTaken() const			{ return mHitsTaken; }
			inline int getDodges() const			{ return mDodges; }

		private:
			uint32_t random(uint32_t range);
			void setPhase(Phase phase);
			void setBoxer(Boxer boxer, int length);
			void startRound();
			void guard(int ticks);
			void pickMove();
			void startMove(Move move);
			void startStrike();
			void strike();
			void startUltimate();
			bool punish();
			void open(int ticks, int hits);
			bool isEvaded(const Strike& strike) const;
			void stepBoxer();
			void stepPlayer(const Buttons& buttons);
			void land();							// The player's glove
			void hurtBoxer(int damage, bool isHard);
			void hurtPlayer(int damage);
			void add(Event::Type type, int value = 0, int side = 0);

		private:
			std::vector<Event>* mEvents = nullptr;
			uint32_t mRandom = 1;
			Phase mPhase = Phase::ENTRANCE;
			int mPhaseTicks = 0;
			int mRound = 0;
			int mFirstRound = 0;
			int mTicks = 0;
			bool mIsShort = false;
			bool mCanSkip = true;					// What happens before the first bell
			bool mIsLesson = false;

			Boxer mBoxer = Boxer::GUARD;
			int mBoxerTicks = 0;
			int mBoxerLength = 60;
			bool mIsGuardLow = false;
			int mSwaySide = 1;
			bool mHasSwayed = false;				// Since he last did something
			bool mIsGreen = false;
			bool mIsBallReturned = false;
			bool mWasHit = false;					// By the strike that's just been
			int mHurtSide = 1;
			bool mIsHurtHigh = false;
			bool mIsHurtHard = false;
			int mOpenTicks = 0;						// What's left of it after he got hit
			int mHitsLeft = 0;
			int mPokes = 0;							// Hits through his guard since he last did something
			Move mMove = Move::STRAIGHT;
			Move mLastMove = Move::COUNT;
			Move mFavorite = Move::COUNT;
			int mTaste[(int)Move::COUNT] = { 0 };	// How much he likes each one in this round, in percent
			int mMoves = 0;							// In this round
			Strike mStrikes[8];
			int mRage = 0;
			bool mIsUltimate = false;
			bool mWasDodged = false;
			int mPassed = 0;
			int mVolley = 0;
			bool mWasInSky = false;
			int mWasted = 0;						// Punches that only met his gloves, or air
			uint8_t mOrder[NUM_ULTIMATE] = { 0 };
			int mNumStrikes = 0;
			int mStrike = 0;

			Player mPlayer = Player::READY;
			int mPlayerTicks = 0;
			int mPunchSide = 1;
			bool mIsPunchHigh = false;
			bool mWasGuarded = false;
			bool mWasLeft = false, mWasRight = false, mWasDown = false;
			int mWanted = 0;						// A punch that was pressed a bit too early: -1, 1, or 2 for the one with the ring
			int mWantedTicks = 0;

			int mHealth = MAX_HEALTH;
			int mHisHealth = 0;
			int mHisMaxHealth = 1;
			int mRings = 0;
			int mCount = 0;
			int mEffort = 0;
			int mEffortParts = 0;
			int mTimesDown = 0;
			int mHitsTaken = 0;
			int mDodges = 0;
		};

		// Somebody who knows how it's done, more or less: for tests, and for showing it
		class Bot
		{
		public:
			void start(uint32_t seed, int skill);	// 0 to 100
			Buttons think(const Match& match);

		private:
			uint32_t random(uint32_t range);

		private:
			uint32_t mRandom = 1;
			int mSkill = 100;
			int mPlan = 0;							// For this strike: when, before it arrives
			int mPlanned = -1;						// Which strike that was for
			bool mGetsIt = true;
			int mCooldown = 0;
			int mStrikes = 0;
			int mLastTicks = 0;
		};

		struct Record
		{
			int mWins = 0;
			int mLosses = 0;
			int mBestTicks = 0;						// Of fighting, 0 for none
			int mFewestHits = -1;
			int mIntros = 0;						// Watched until the end
			uint32_t mPaidOn = 0;					// YYYYMMDD of the last voucher: one a day, for a win

			std::string toText() const;
			bool fromText(const std::string& text);
		};
		const Record& getRecord();
		void onIntroSeen();
		bool onOver(const Match& match, bool& outIsBest);		// True if there's a voucher for it
	}
}

#endif
