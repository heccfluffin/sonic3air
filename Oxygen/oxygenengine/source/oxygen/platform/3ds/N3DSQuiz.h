/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's Quiz. The questions, and the rules of the show; how it looks is in "menu/N3DSQuizShow"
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
	namespace quiz
	{
		enum class Kind : uint8_t
		{
			TEXT,		// Just the question
			GAG,		// One of Robotnik's own: every answer is right
			BADNIK,		// Who is it? The subject is the badnik, as in "badniks"
			SHADOW,		// The same, but there's only its shadow
			HOME,		// In which zone it lives
			MUSIC,		// Where it plays; the subject is the game's number for it
			SOUND,		// What it is; the same
			PLACE,		// A picture of a zone; the subject is zone and act, as the game counts them
			ORDER,		// Which zone is next
			SONG,		// When it plays; music that isn't from a zone
			CLUE,		// A badnik again, but there's only what Robotnik says about it
			RESIDENT,	// Which badnik is from a zone
			FIRST,		// Of four zones, the first or the last one
			MATH,		// Made up each time; the answers near the right one are the mistakes one could make
			TRICK,		// He really wants you to fall for these
			ACT,		// Music of a zone: which act, or isn't it from there at all? The subject is the music in the lowest byte, as for the next ones
			NEXT_MUSIC,	// Which zone comes after the one with this music
			HOME_MUSIC,	// Which badnik lives where this plays
			SEQUENCE,	// Three sounds, a byte of the subject for each, and in the one above them which of them is asked for
			NEXT_PLACE,	// Which zone comes after the one in the picture
			HOME_PLACE,	// Which badnik lives in it
			ODD,		// Three badniks from a zone, and one who isn't
			ANAGRAM,	// A zone's name, shaken well
			NUMBER		// Which zone is number something
		};
		static const int NUM_KINDS = (int)Kind::NUMBER + 1;

		inline bool isMusic(Kind kind)		{ return kind == Kind::MUSIC || kind == Kind::SONG || kind == Kind::ACT || kind == Kind::NEXT_MUSIC || kind == Kind::HOME_MUSIC; }
		inline bool isSound(Kind kind)		{ return kind == Kind::SOUND || kind == Kind::SEQUENCE; }
		inline bool isPlace(Kind kind)		{ return kind == Kind::PLACE || kind == Kind::NEXT_PLACE || kind == Kind::HOME_PLACE; }

		// The host doesn't always play fair
		enum class Mischief : uint8_t
		{
			NONE,
			SWAP,		// The answers trade their places while you're still reading
			LIE,		// He recommends an answer, and it's never the right one
			RUSH		// His clock is a bit fast
		};

		struct Question
		{
			static const int NUM_ANSWERS = 4;
			Kind mKind = Kind::TEXT;
			int mSubject = 0;
			int mDifficulty = 0;					// 0 to 2
			std::string mText;
			std::string mAnswers[NUM_ANSWERS];
			int mCorrect = 0;						// -1 if all of them are
			std::string mNote;						// Something about it, for afterwards
			Mischief mMischief = Mischief::NONE;
			int mLie = -1;							// What he recommends

			inline bool isCorrect(int answer) const  { return answer >= 0 && answer < NUM_ANSWERS && (mCorrect < 0 || mCorrect == answer); }
		};

		void swapAnswers(Question& question);		// For the mischief: each one goes somewhere else

		// What there is; the answers of these are in order, the right one first
		int getNumTexts();
		Question getText(int index);
		int getNumGags();
		Question getGag(int index);
		int getNumTricks();
		Question getTrick(int index);

		class Random
		{
		public:
			explicit Random(uint32_t seed) : mState(seed * 2654435761u ^ 0x9e3779b9u)  { if (mState == 0) mState = 1; next(); next(); }
			uint32_t next()						{ mState ^= mState << 13; mState ^= mState >> 17; mState ^= mState << 5; return mState; }
			int get(int range)					{ return (range <= 1) ? 0 : (int)((next() >> 3) % (uint32_t)range); }
		private:
			uint32_t mState;
		};

		// The show of the day has the same questions for everybody
		static const int DAILY_QUESTIONS = 10;
		std::vector<Question> makeDailyShow(uint32_t date);		// YYYYMMDD

		// The other one goes on until the third mistake, and gets harder
		static const int ENDLESS_LIVES = 3;
		class EndlessShow
		{
		public:
			explicit EndlessShow(uint32_t seed, const uint32_t* textsSeen = nullptr) : mRandom(seed)
			{
				for (int k = 0; k < 3 && nullptr != textsSeen; ++k)
					mTextsSeen[k] = textsSeen[k];
			}
			Question next();
			const uint32_t* getTextsSeen() const  { return mTextsSeen; }
		private:
			Random mRandom;
			int mNumber = 0;
			uint32_t mTextsSeen[3] = { 0, 0, 0 };		// For each difficulty: the next show goes on from there
			std::vector<uint32_t> mUsed;		// The last ones, so nothing comes twice in a short time
		};

		float getSeconds(bool daily, int number, Kind kind = Kind::TEXT);	// For an answer
		int getPoints(float secondsLeft, float seconds, int streak);	// For a right one; the streak without it

		struct Reward
		{
			uint32_t mXp = 0;
			uint32_t mRings = 0;
			int mVouchers = 0;
		};
		Reward getReward(int numRight);			// For the show of the day

		// What's kept. The show of the day can be left and continued later
		struct Record
		{
			uint32_t mDate = 0;
			int mAnswered = 0;
			uint32_t mResults = 0;				// A bit for each right one
			int mRight = 0;
			int mPoints = 0;
			int mStreak = 0;
			int mJokers = 0;					// The ones used, a bit for each
			bool mPaid = false;

			uint32_t mShows = 0;				// Finished ones of the day, in total
			uint32_t mPerfect = 0;
			uint32_t mTotalRight = 0;			// Both kinds of show
			int mBestDaily = 0;					// Points
			int mBestEndless = 0;				// Right answers
			uint32_t mTextsSeen[3] = { 0, 0, 0 };	// By the endless show, for each difficulty

			void startDay(uint32_t date);		// Nothing changes if it's still the same one
			void onAnswer(bool right, int points);
			bool finish(Reward& outReward);		// True once a day, after the last question
			void onEndless(int numRight);

			std::string toText() const;
			void fromText(const std::string& text);
		};

		// The one of this player; main thread only
		const Record& get();					// Already on today's show
		uint32_t getToday();
		void onAnswer(bool right, int points);
		void onJoker(int joker);
		bool finish(Reward& outReward);			// Pays, too
		bool onEndless(int numRight);			// True for a new record
		void setTextsSeen(const uint32_t* textsSeen);
	}
}

#endif
