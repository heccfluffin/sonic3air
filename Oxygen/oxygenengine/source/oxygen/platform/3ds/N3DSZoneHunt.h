/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Hide and Seek inside of the zones. The rules and everybody who's played by the CPU; the real character runs through
*	the real act, and only tells where it is. No 3DS code in here, see the host test.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSHideNav.h"

#include <string>


namespace n3ds
{
	namespace zonehunt
	{
		static const int SECOND = 60;						// Frames of the game
		static const int HIDE_FRAMES = 25 * SECOND;			// The seekers count
		static const int CALL_EVERY = 40 * SECOND;			// Everybody who hides makes a noise
		static const int CALL_FRAMES = 5 * SECOND;			// For so long the map shows where that was
		static const int SEARCH_FRAMES = 26;
		static const int DIZZY_FRAMES = 80;					// Nobody was in there
		static const int FOUND_FRAMES = 100;
		static const int WHISTLE_PAUSE = 6 * SECOND;
		static const int LOST_FRAMES = 6 * SECOND;			// Somewhere nobody else gets to
		static constexpr float SEARCH_REACH = 30.0f;
		static constexpr float HEARING = 210.0f;
		static const int SECOND_CHANCE = 2;					// Whoever gets found still wins by finding that many of the others
		static const int MIN_PLAYERS = 4;
		static const int MAX_PLAYERS = 12;
		static const int MAX_KINDS = 8;

		// Where to play in one of the game's own acts
		struct Place
		{
			uint8_t mZone = 0;
			uint8_t mAct = 0;
			int16_t mX = 0, mY = 0;			// The start. That's the ground there
		};
		inline int getNumSeekers(int players)	{ return (players >= 10) ? 3 : (players >= 8) ? 2 : 1; }
		static const int AREA_WIDTH = 1800;
		static const int AREA_HEIGHT = 1040;
		int getNumPlaces();
		const Place& getPlace(int index);
		hidenav::Area getArea(int startX, int startY, int levelWidth, int levelHeight);

		enum class Role : uint8_t { ANY = 0, HIDE, SEEK, ALL_SEEK };
		enum class Phase : uint8_t { HIDE = 0, SEEK, OVER };

		enum class Event : uint8_t { TICK, SEEK, DISGUISED, UNDISGUISED, NO_ROOM, SEARCHES, EMPTY, FOUND, WHISTLE, CALL, LAST_ONE, HURRY, LOST, TOO_FAR, ALL_FOUND, STILL_HIDDEN };
		struct EventInfo { Event mEvent; int mWho; int mWhat; };

		enum class Pose : uint8_t { STAND = 0, WALK, RUN, JUMP, SPRUNG, SEARCH, DIZZY, COVER, CHEER, _NUM };

		struct Input					// Of somebody real
		{
			float mX = 0.0f, mY = 0.0f;			// The feet
			bool mIsOnGround = true;
			bool mFacesLeft = false;
			bool mAttacks = false;				// Rolling or jumping
			bool mAction = false;				// Just pressed: turn into something and back, or search
			bool mWhistle = false;
			bool mLeaves = false;				// Jumped, so it's no disguise any more
			int mKind = 0;						// What to turn into
			int mSprite = -1;					// Only for the looks, if it comes from another console
			uint8_t mTurn = 0;
		};

		struct Player
		{
			bool mIsReal = false;
			bool mSeeks = false;
			bool mSoughtFirst = false;
			float mX = 0.0f, mY = 0.0f;
			float mSpeedX = 0.0f, mSpeedY = 0.0f;
			bool mFacesLeft = false;
			bool mIsOnGround = true;
			Pose mPose = Pose::STAND;
			int mPoseFrames = 0;
			int mKind = -1;						// Looks like that thing, or -1
			int mWobble = 0;					// Frames left; a thing that somebody looks into, or that has just moved
			int mSearch = 0;					// Frames left
			int mSearchThing = -1;
			int mDizzy = 0;
			int mFoundFrames = 0;				// Left, for whoever has just been found
			int mWhistle = 0;					// Frames until the next one is possible
			int mShout = 0;						// Frames left to show it
			int mLost = 0;
			int mFinds = 0;
			int mHidden = 0;					// Frames
			int mWhistles = 0;
			int mFoundBy = -1;
			bool mWasFound = false;
			bool mAttacked = false;
			int mSprite = -1;					// See "Input"
			uint8_t mTurn = 0;
		};
		struct Thing
		{
			float mX = 0.0f, mY = 0.0f;			// The ground below it
			uint8_t mKind = 0;
			int mWobble = 0;
		};
		struct Call { float mX = 0.0f, mY = 0.0f; int mWho = 0; int mFrames = 0; };

		struct Setup
		{
			int mNumPlayers = 8;
			int mNumSeekers = 2;
			int mNumKinds = 5;
			uint32_t mSeed = 1;
			Role mRole = Role::ANY;				// Of the real ones: all of them hide, or at least one of them seeks, or as many as possible
			int mNumReal = 1;					// These are the first ones
			float mStartX = 0.0f, mStartY = 0.0f;
		};

		class Game
		{
		public:
			static const int PLAYER = 100;		// For what's searched: these are players that look like a thing

		public:
			// False if there's not enough room
			bool start(const Setup& setup, const hidenav::Map& map);
			void setInput(int player, const Input& input)	{ mInputs[(size_t)player] = input; }
			void update();								// Once in each frame
			void leave(int player);						// Somebody real is gone, now it's a CPU
			uint32_t getChecksum() const;				// The same on all consoles, or something went wrong

			inline int getHideFrames() const			{ return mHideFrames; }
			inline Phase getPhase() const				{ return mPhase; }
			inline int getPhaseFrames() const			{ return mPhaseFrames; }
			int getFramesLeft() const;
			int countHidden() const;
			inline const std::vector<Player>& getPlayers() const	{ return mPlayers; }
			inline const std::vector<Thing>& getThings() const		{ return mThings; }
			inline const std::vector<Call>& getCalls() const		{ return mCalls; }
			inline const std::vector<EventInfo>& getEvents() const	{ return mEvents; }		// Of the last update
			inline const hidenav::Map& getMap() const	{ return *mMap; }
			float getClosest(int player, bool seekers) const;		// How far away the next seeker (or the next one who hides) is
			int getSearchable(int player) const;		// What's close enough, or -1
			float getThingX(int what) const				{ return (what >= PLAYER) ? mPlayers[(size_t)(what - PLAYER)].mX : mThings[(size_t)what].mX; }
			float getThingY(int what) const				{ return (what >= PLAYER) ? mPlayers[(size_t)(what - PLAYER)].mY : mThings[(size_t)what].mY; }
			int getGoal() const							{ return (mSetup.mNumPlayers - mSetup.mNumSeekers + 1) / 2; }		// Half of them have to be found
			int countFound() const						{ return mSetup.mNumPlayers - mSetup.mNumSeekers - countHidden(); }
			bool hasWon(int player) const;				// Never found, made up for it, or among those who sought from the start and reached the goal

		private:
			struct Mind
			{
				std::vector<uint16_t> mPath;
				size_t mStep = 0;
				int mAt = -1;					// The place where it is, or was last
				int mArcFrame = 0;				// 0 for not in the air
				hidenav::Arc mArc;
				float mFromX = 0.0f, mFromY = 0.0f;
				bool mIsSprung = false;
				int mWait = 0;
				int mRest = 0;
				int mTarget = -1;				// Of a seeker: what it wants to search, or a player it runs after (with "mIsChasing")
				bool mIsChasing = false;
				int mGoal = -1;					// Of somebody who hides: a place
				int mKind = 0;
				int mNextPath = 0;
				int mGiveUp = 0;
				float mPace = 1.0f;
				float mNerves = 0.5f;
				std::vector<uint32_t> mSearched;		// When, for things and players
			};

		private:
			uint32_t random(uint32_t range);
			inline float randomShare()		{ return (float)random(1000) / 1000.0f; }
			void addEvent(Event event, int who = -1, int what = -1);
			void setPhase(Phase phase);
			void placeThings();
			bool isFree(float x, float y, float distance) const;
			void moveReal(int index);
			void moveCpu(int index);
			bool walkOn(int index, float speed);		// True once it's there
			bool goTo(int index, int node);
			void stop(int index);
			void thinkAsHider(int index);
			void thinkAsSeeker(int index);
			int pickHidingPlace(int index, bool flees);
			int pickTarget(int index);
			int getRest(bool isKeen);
			bool canNotice(int seeker, int other) const;
			void disguise(int index, int kind);
			void undisguise(int index);
			void beginSearch(int index, int what);
			void finishSearch(int index);
			void find(int seeker, int other);
			void setPose(Player& player, Pose pose);
			void finish(bool allFound);

		private:
			const hidenav::Map* mMap = nullptr;
			Setup mSetup;
			uint32_t mRandom = 1;
			uint32_t mTime = 1;
			Phase mPhase = Phase::HIDE;
			int mPhaseFrames = 0;
			int mHideFrames = HIDE_FRAMES;
			int mSeekFrames = 0;
			int mNextCall = 0;
			int mStartNode = 0;
			int mPathsThisFrame = 0;
			std::vector<Player> mPlayers;
			std::vector<Mind> mMinds;
			std::vector<Input> mInputs;
			std::vector<Thing> mThings;
			std::vector<Call> mCalls;
			std::vector<EventInfo> mEvents;
			std::vector<uint16_t> mDistances;
		};

		int getXp(const Game& game, int player);
		uint32_t getRings(const Game& game, int player);

		// What's saved
		struct Record
		{
			uint32_t mRounds = 0;
			uint32_t mWins = 0;				// Never found, or found all of them
			uint32_t mFinds = 0;
			uint32_t mLongest = 0;			// Seconds hidden
			uint32_t mWhistles = 0;
			uint32_t mDate = 0;				// Of the last round with rings
			uint32_t mPaid = 0;

			std::string toText() const;
			void fromText(const std::string& text);
		};
		const Record& getRecord();
		static const uint32_t PAID_ROUNDS = 5;		// A day
		uint32_t onRound(const Game& game, int player);		// Saves it, and returns how many rings went to the Ring Bank
	}
}

#endif
