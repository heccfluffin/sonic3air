/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's taxes. Somebody has to do them, and it's never him.
*	Only the paperwork is in here, nothing of it knows how it looks: see "N3DSTaxOffice"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace taxforms
	{
		static const int OFFICE_TICKS = 60 * 60;			// One minute. No discount
		static const int HELLO_TICKS = 170;
		static const int INTRO_TICKS = 48;				// What to do
		static const int RESULT_TICKS = 46;
		static const int TALLY_TICKS = 400;
		static const int RINGS_PER_FORM = 15;			// What's in it for whoever did the work
		static const int MAX_RINGS = 100;
		static const int ENOUGH_FORMS = 6;			// Everything below that is an insult

		enum class Kind : uint8_t
		{
			STAMP,			// Three boxes, one stamp that doesn't hold still
			SORT,			// What can he deduct?
			QUESTION,		// Sums, and worse
			SIGN,			// His name. He's got a lot of it
			SHRED,			// Nobody has to see this one
			HIDE,			// The gold, while the inspector isn't looking
			ROUTE,			// Which desk it has to go to, and then which
			BALANCE,		// Everything he wants to deduct, on one tray
			SWAT,			// There's a fly in the paperwork
			PAY,			// In small coins, and not one too many
			FOLLOW,			// Three folders, and the form's in one of them
			POUR,			// He needs coffee. Up to the line
			_NUM
		};

		enum class Phase : uint8_t { HELLO, INTRO, WORK, RESULT, TALLY, DONE };

		enum Direction { LEFT = 0, RIGHT, UP, DOWN };

		struct Input
		{
			bool mButton = false;				// Each of them only in the moment it's pressed
			bool mDirections[4] = { false, false, false, false };
			bool any() const  { return mButton || mDirections[0] || mDirections[1] || mDirections[2] || mDirections[3]; }
		};

		// What can be heard of it. More than one at once is possible
		enum Event : uint32_t
		{
			EVENT_NEW_FORM	= 0x0001,
			EVENT_GO		= 0x0002,
			EVENT_STAMP		= 0x0004,
			EVENT_BLOT		= 0x0008,			// Next to the box
			EVENT_STEP		= 0x0010,			// Something went right, and there's more to do
			EVENT_WRONG		= 0x0020,
			EVENT_TURNS		= 0x0040,			// The inspector's about to look
			EVENT_SOLVED	= 0x0080,
			EVENT_FAILED	= 0x0100,
			EVENT_CLOSING	= 0x0200,
			EVENT_MOVE		= 0x0400
		};

		struct Question
		{
			std::string mText;
			std::string mAnswers[3];
			int mRight = 0;
			bool mIsSum = false;
		};

		struct Rule
		{
			const char* mText;
			const char* mGood;					// Words of things to show, see "flickbook::findItem"
			const char* mBad;
		};

		struct Office
		{
			Phase mPhase = Phase::HELLO;
			int mTicks = 0;						// All of them
			int mPhaseTicks = 0;
			int mLimit = 0;						// For this form
			uint32_t mEvents = 0;				// Of the last update
			uint32_t mRandom = 1;

			// How they leave: through the door, or through the window. That's for not enough forms, or just because he feels like it
			enum class Ending : uint8_t { DOOR, LAZY, MOOD };
			Ending mEnding = Ending::DOOR;		// Known once it's over

			Kind mKind = Kind::STAMP;
			int mForm = 0;						// Number of the form, from 1 on
			int mSolved = 0;
			bool mWasSolved = false;
			unsigned mKindsDone = 0;			// One bit for each, so all of them get their turn
			unsigned mQuestionsDone = 0;
			int mTitle = 0;						// See "getTitle"
			int mNeeded = 0;
			int mDone = 0;
			int mStun = 0;

			// STAMP
			struct Box { float mX = 0.0f; bool mIsStamped = false; };
			Box mBoxes[3];						// From 0 to 1, on the paper
			std::vector<float> mBlots;
			float mMarker = 0.0f;
			float mMarkerAge = 0.0f;
			int mStampTicks = 0;				// Since it came down

			// SORT
			int mRule = 0;
			struct Thing { std::string mName; bool mIsGood = false; };
			std::vector<Thing> mThings;
			int mThingTicks = 0;
			int mFlies = 0;						// The one before: -1 to the left, 1 to the right
			bool mFlewRight = false;			// To where it belongs
			int mMistakes = 0;

			// QUESTION
			Question mQuestion;
			int mChoice = 0;

			// SIGN
			bool mPenIsLeft = true;

			// HIDE
			enum class Look : uint8_t { AWAY, TURNS, LOOKS };
			Look mLook = Look::AWAY;
			int mLookTicks = 0;

			// ROUTE
			std::vector<uint8_t> mRoute;
			int mShake = 0;

			// BALANCE
			float mTilt = 0.0f;					// It falls at -1 and 1
			float mTiltSpeed = 0.0f;
			std::vector<std::string> mPile;

			// SWAT
			int mFly = 0;						// Which direction it sits in
			int mFlyBefore = 0;
			int mFlyTicks = 0;					// Since it took off
			int mFlyStays = 0;
			int mHitTicks = 0;					// Since it was hit, and where
			int mHitAt = 0;
			bool mWasHit = false;

			// PAY
			int mLastCoin = 0;					// What was paid last, 0 for "start over"
			int mCoinTicks = 0;

			// FOLLOW
			int mPlaces[3] = { 0, 1, 2 };		// Where each of the folders is now
			int mPlacesBefore[3] = { 0, 1, 2 };
			int mSwaps = 0;						// Still to come
			int mSwapTicks = 0;
			int mPicked = -1;

			// POUR
			float mLevel = 0.0f;				// Of 1, and where it should be
			float mLine = 0.0f;
			int mPourTicks = 0;					// Counts down between two cups

			void start(uint32_t seed);
			void update(const Input& input);
			int getSecondsLeft() const;
			int getRings() const;
			bool isOver() const  { return mPhase == Phase::DONE; }

		private:
			uint32_t roll(uint32_t count);
			void setPhase(Phase phase);
			void nextForm();
			void work(const Input& input);
			void finish(bool solved);
		};

		static const int SIGN_STROKES = 18;
		static const float BOX_REACH = 0.075f;			// To both sides
		static const int FLY_TICKS = 12;				// From one place to another; it can't be hit then
		static const int SHOW_TICKS = 44;				// The form goes into the folder
		static const int SWAP_TICKS = 24;
		static const float LINE_REACH = 0.075f;			// To both sides
		static const int COINS[3] = { 1, 5, 10 };		// For LEFT, UP and RIGHT

		int getNumRules();
		const Rule& getRule(int index);
		int getNumQuestions();
		const Question& getQuestion(int index);

		const char* getCommand(Kind kind);				// In big letters
		const char* getHelp(const Office& office);		// What to press
		int getNumTitles(Kind kind);
		const char* getTitle(Kind kind, int index);

		// What he has to say about it
		enum class Talk : uint8_t { HELLO, SOLVED, FAILED, WORK, INSPECTOR, CAUGHT, PAUSE, CLOSING, MOOD, _NUM };
		int getNumLines(Talk talk);
		const char* getLine(Talk talk, int index);
	}
}
