/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's Quiz on the top screen. The host sits in his machine, and everybody comes from the player's ROM.
*	The questions and rules are in "oxygen/platform/3ds/N3DSQuiz"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSQuiz.h"

#include <map>
#include <memory>


namespace n3ds
{
	namespace quiz
	{
		class Show
		{
		public:
			void start(bool daily, uint8 character);		// 1 for Sonic (and any other number), 2 for Tails, 3 for Knuckles
			void stop();
			bool update(float timeElapsed);					// False once the player wants to go
			void render(float alpha);

		private:
			enum class Phase : uint8 { WELCOME, QUESTION, ANSWERED, RESULT };
			enum class Face : uint8 { CALM, SHOCKED, SOOTY };
			enum class Host : uint8 { IDLE, LAUGHING, HIT, NODDING };

			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mSize;
				Vec2i mOrigin;
			};
			struct Confetti
			{
				float mX, mY, mSpeed, mSwing;
				int mColor;
			};

			void prepare();
			void setPhase(Phase phase);
			void nextQuestion();
			void answer(int index);							// -1 when the time is up
			void useHalf();
			void askHelper();
			void showResult(bool isNew);
			void say(const char* const* lines, int count);
			void say(const std::string& line);
			void setHost(Host host, Face face, float seconds);
			void playMusic(uint8 music);					// 0 for the show's own song
			void updateMischief(float timeElapsed);
			void stopMusic();

			Picture* getActorPicture(const gear::SpriteFrame* frame);
			void drawPicture(const Picture& picture, int x, int y, int size, const Color& color);
			void renderScreen(const Recti& rect, float alpha);
			void renderHost(float alpha);
			void renderPlayers(float alpha);
			void renderQuestion(float alpha);
			void renderResult(float alpha);
			void renderHeader(float alpha);

		private:
			bool mDaily = true;
			Phase mPhase = Phase::WELCOME;
			float mTime = 0.0f;				// In this phase
			float mClock = 0.0f;			// Of everything that moves
			bool mLeaving = false;			// Asking whether to go

			std::vector<Question> mQuestions;		// Of the day's show
			std::unique_ptr<EndlessShow> mEndless;
			Question mQuestion;
			int mNumber = 0;				// Of the question, from 0
			int mSelected = 0;
			int mGiven = -1;				// Answer
			bool mWasRight = false;
			bool mHidden[Question::NUM_ANSWERS] = { false, false, false, false };
			float mSecondsLeft = 0.0f;
			float mSeconds = 0.0f;
			int mTick = 0;					// The last seconds that made a sound
			bool mHurry = false;
			float mNextSound = 0.0f;
			int mSoundsPlayed = 0;			// Of three in a row
			float mMischiefTime = -1.0f;	// Since he has done something mean, -1 for not yet
			bool mOwnSong = false;			// It's playing, and it goes on during the next question
			std::vector<bool> mResults;		// So far, for the lights at the top
			int mStreak = 0;
			int mPoints = 0;
			int mShownPoints = 0;
			int mRight = 0;
			int mLives = 0;
			int mJokers = 0;				// The ones used, a bit for each
			float mHelperTime = -1.0f;		// Since the helper came, -1 for not there
			std::string mHelperLine;
			bool mIsBest = false;
			bool mPaidNow = false;
			Reward mReward;

			std::string mLine;				// What Robotnik says
			float mLineTime = 0.0f;
			int mLastLine = -1;
			Host mHost = Host::IDLE;
			Face mFace = Face::CALM;
			float mHostTime = 0.0f;
			float mHostLeft = 0.0f;
			bool mImpact = false;			// The pie, or the player, has hit
			bool mCream = false;			// Still some of it there

			gear::Actor mPlayer;
			gear::Actor mHelper;
			gear::BadnikPicture mBadnik;
			std::map<const gear::SpriteFrame*, std::unique_ptr<Picture>> mActorPictures;
			std::unique_ptr<Picture> mMachine;
			std::unique_ptr<Picture> mHeads[3];
			std::unique_ptr<Picture> mBadnikPictures[2];
			std::vector<Confetti> mConfetti;
			uint64 mPlaceKey = 0;
			Vec2i mPlaceSize;
		};
	}
}

#endif
