/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's Quiz on the top screen (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSQuizShow.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSFaceCam.h"
#include "sonic3air/data/SharedDatabase.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/resources/SpriteCollection.h"

#include <3ds.h>


namespace n3ds
{
	namespace quiz
	{
		namespace
		{
			const uint8 MUSIC_SHOW = 0;				// "Final Answer", the show's own
			const uint8 MUSIC_HURRY = 0x31;			// The one for when there's no air left
			const uint8 MUSIC_PERFECT = 0x2b;		// An emerald
			const uint8 MUSIC_MENU = 0x2f;
			const uint8 SFX_MOVE = 0x5b;
			const uint8 SFX_RIGHT = 0x63;
			const uint8 SFX_WRONG = 0xb2;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_SPLAT = 0x3d;
			const uint8 SFX_BACK = 0xad;
			const uint8 SFX_JOKER = 0x45;
			const uint8 SFX_JUMP = 0x62;

			const float HURRY_SECONDS = 6.0f;
			const float HIT_AT = 0.45f;				// Seconds after the answer
			const float PIE_FROM = 0.25f;
			const float PIE_AT = 0.65f;
			const float ANSWERED_SECONDS = 4.2f;
			const float SWAP_AT = 0.3f;				// Part of the time
			const float SWAP_SECONDS = 0.45f;
			const float RUSH_SPEED = 1.6f;
			const int FLOOR = 106;
			const int PLAYER_X = 170;
			const int MACHINE_X = 326;
			const int MACHINE_Y = 62;
			const Recti STAGE_RECT(284, 87, 84, 19);		// He's hovering over it
			const int JOKER_HALF = 0;
			const int JOKER_HELPER = 1;

			const char* const WELCOME[] = { "Welcome to MY quiz show! I ask, you fail!", "Tonight's candidate: a rodent! Hohoho!", "Ten questions, one genius. Me!", "The show with the best mustache on TV!" };
			const char* const ENDLESS_WELCOME[] = { "This show only ends when you do! Hohoho!", "Three mistakes, and it's pie for you!", "I have questions for WEEKS, hedgehog!" };
			const char* const RIGHT[] = { "WHAT?! That's... correct.", "Ouch! Who told you that?!", "Lucky guess! It must be!", "Hmph! That one was easy.", "Who let you read my notes?!", "Stop hitting the host!" };
			const char* const STREAK[] = { "You're CHEATING! Admit it!", "My beautiful machine!", "Are the answers on your shoes?!", "Somebody stop that rodent!" };
			const char* const WRONG[] = { "WRONG! Hohoho! Pie for you!", "Wrong, wrong, WRONG!", "I could watch this all day!", "My badniks know that one!", "Direct hit! Hohoho!" };
			const char* const TOO_LATE[] = { "Time's up! And here comes the pie!", "Too slow! And you call yourself fast?", "Zzz... oh, time's up!" };
			const char* const ALL_RIGHT[] = { "Correct! What excellent taste!", "Finally, a clever answer!" };
			const char* const HURRY[] = { "Tick, tock! Hohoho!", "I love this song!", "Hurry! Or don't!" };
			const char* const ASKING[] = { "Think fast, hedgehog!", "You'll never get this one.", "Ha! This one's a killer.", "Even Tails doesn't know that.", "Hmm? Cat got your tongue?", "I wrote this one myself." };
			const char* const TRICKING[] = { "Read this one very carefully. Or don't!", "There's NO trick here. Promise!", "This one is SO easy. Hohoho!", "Quick! Don't think! Just press!" };
			const char* const CALCULATING[] = { "Time for some math! Where are you going?", "Count on your fingers! All of them!", "Numbers! My second favorite thing!", "I already know this one. I'm a genius!" };
			const char* const SWAPPING[] = { "Oops! My finger slipped! Hohoho!", "Let's mix that up a little!", "Were you about to press that? Too bad!" };
			const char* const RUSHING[] = { "Did somebody touch the clock? Not me!", "My clock's a bit fast today. Hohoho!", "Time flies when I'm having fun!" };
			const char* const LYING[] = { "Psst! It's number %d. Trust me!", "I'd take number %d. Would I ever lie?", "Between friends: number %d!", "My mustache says it's number %d." };
			const char* const HALF[] = { "Fine! I'll take two of them away.", "Half the answers for half a brain!" };

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			template<int COUNT> constexpr int getCount(const char* const (&)[COUNT])  { return COUNT; }

			void playSound(uint8 sfx)  { GameMenuBase::playMenuSound(sfx); }

			Color withAlpha(uint32 rgb, float alpha)
			{
				return Color((float)((rgb >> 16) & 0xff) / 255.0f, (float)((rgb >> 8) & 0xff) / 255.0f, (float)(rgb & 0xff) / 255.0f, alpha);
			}

			// Characters for pixels, others are see-through
			void drawPixels(Drawer& drawer, const char* const* rows, int count, int x, int y, int size, float alpha, const std::initializer_list<std::pair<char, uint32>>& colors)
			{
				for (int row = 0; row < count; ++row)
				{
					const char* line = rows[row];
					for (int column = 0; line[column] != 0; )
					{
						int end = column + 1;
						while (line[end] == line[column])
							++end;
						for (const auto& pair : colors)
						{
							if (pair.first == line[column])
								drawer.drawRect(Recti(x + column * size, y + row * size, (end - column) * size, size), withAlpha(pair.second, alpha));
						}
						column = end;
					}
				}
			}

			const char* const PIE[9] = { "....wwww....", "..wwwwwwww..", ".wwwwrrwwww.", "wwwwwrrwwwww", "wswwwwwwwwsw", "bbbbbbbbbbbb", ".bdbdbdbdbb.", "..tttttttt..", "...tttttt..." };
			const char* const SPLAT[10] = { "...w.....w...", ".w..www.....w", "...wwwwww.w..", ".wwwwwwwwww..", "w.wwwwrwwwww.", "..wwwwwwwww..", "..wwwwwwwwsw.", ".w.wwswwww...", "....w..ww..w.", "..w.....w...." };
			const char* const NOTE[10] = { "....mmmmmm", "....mmmmmm", "....m....m", "....m....m", "....m....m", "....m....m", ".mmmm.mmmm", "mmmmmmmmmm", "mmmmmmmmmm", ".mmm..mmm." };
			const char* const MARK[10] = { ".qqqqq.", "qqqqqqq", "qqq.qqq", "....qqq", "...qqq.", "..qqq..", "..qqq..", ".......", "..qqq..", "..qqq.." };
			const char* const SPEAKER[11] = { ".....pp", "....ppp", "...pppp", "ppppppp", "ppppppp", "ppppppp", "ppppppp", "ppppppp", "...pppp", "....ppp", ".....pp" };

			void drawBox(Drawer& drawer, const Recti& rect, const Color& border, const Color& inside)
			{
				// With cut corners, like the game's own boxes
				drawer.drawRect(Recti(rect.x + 2, rect.y, rect.width - 4, rect.height), border);
				drawer.drawRect(Recti(rect.x, rect.y + 2, 2, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + rect.width - 2, rect.y + 2, 2, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4), inside);
			}

			void printWrapped(Drawer& drawer, const Recti& rect, const std::string& text, const Color& color)
			{
				// In the middle of the rect, and a bit smaller if it needs two lines
				const bool isLong = (global::mOxyfontRegular.getWidth(text) > rect.width);
				Font& font = isLong ? global::mOxyfontSmall : global::mOxyfontRegular;
				const int lineHeight = isLong ? 12 : 14;
				std::vector<std::wstring> lines;
				font.wordWrapText(lines, rect.width, String(text));
				const int top = rect.y + (rect.height - (int)lines.size() * lineHeight + 1) / 2;
				for (size_t k = 0; k < lines.size(); ++k)
					drawer.printText(font, Recti(rect.x, top + (int)k * lineHeight, rect.width, lineHeight), WString(lines[k]), 5, color);
			}

			uint64 getPlacePicture(int subject, Vec2i& outSize)
			{
				const SharedDatabase::Zone* zone = SharedDatabase::getZoneByInternalIndex((uint8)(subject >> 8));
				if (nullptr == zone)
					return 0;
				for (int act = (subject & 0xff) + 1; act >= 1; --act)
				{
					const uint64 key = rmx::getMurmur2_64(zone->mShortName.substr(0, 6) + "_act" + std::to_string(act) + "a");
					const SpriteCollection::Item* item = SpriteCollection::instance().getSprite(key);
					if (nullptr != item && nullptr != item->mSprite)
					{
						outSize = item->mSprite->getSize();
						return key;
					}
				}
				return 0;
			}
		}


		void Show::start(bool daily, uint8 character)
		{
			stop();
			mDaily = daily;
			const gear::Character player = (character == 2) ? gear::Character::TAILS : (character == 3) ? gear::Character::KNUCKLES : gear::Character::SONIC;
			mPlayer.set(player, true);
			mHelper.set((player == gear::Character::TAILS) ? gear::Character::SONIC : gear::Character::TAILS, true);
			mClock = 0.0f;
			mLeaving = false;
			mOwnSong = false;
			mResults.clear();
			mNumber = 0;
			mStreak = 0;
			mPoints = 0;
			mRight = 0;
			mJokers = 0;
			mLives = ENDLESS_LIVES;
			mIsBest = false;
			mPaidNow = false;
			mHelperTime = -1.0f;
			mCream = false;
			mHost = Host::IDLE;
			mFace = Face::CALM;
			mConfetti.clear();
			if (daily)
			{
				const Record& record = get();
				mQuestions = makeDailyShow(record.mDate);
				mNumber = record.mAnswered;
				mRight = record.mRight;
				mPoints = record.mPoints;
				mStreak = record.mStreak;
				mJokers = record.mJokers;
				for (int k = 0; k < mNumber; ++k)
					mResults.push_back(((record.mResults >> k) & 1) != 0);
			}
			else
			{
				mEndless.reset(new EndlessShow((uint32_t)svcGetSystemTick(), get().mTextsSeen));
			}
			mShownPoints = mPoints;
			if (daily && mNumber >= DAILY_QUESTIONS)
			{
				showResult(false);
				return;
			}
			setPhase(Phase::WELCOME);
			playMusic(MUSIC_SHOW);
			if (daily && mNumber > 0)
				say("Oh, you're back! Where were we...?");
			else if (daily)
				say(WELCOME, getCount(WELCOME));
			else
				say(ENDLESS_WELCOME, getCount(ENDLESS_WELCOME));
		}

		void Show::stop()
		{
			mPlayer.release();
			mHelper.release();
			mActorPictures.clear();
			mMachine.reset();
			for (auto& head : mHeads)
				head.reset();
			for (auto& picture : mBadnikPictures)
				picture.reset();
			mBadnik.set(-1);
			mEndless.reset();
			mQuestions.clear();
		}

		void Show::prepare()
		{
			// One thing each frame
			if (!mMachine)
			{
				mMachine.reset(new Picture());
				if (facecam::drawMachine(mMachine->mTexture.accessBitmap(), mMachine->mOrigin))
				{
					mMachine->mSize = mMachine->mTexture.accessBitmap().getSize();
					mMachine->mTexture.bitmapUpdated();
				}
				return;
			}
			for (int k = 0; k < 3; ++k)
			{
				if (mHeads[k])
					continue;
				mHeads[k].reset(new Picture());
				if (facecam::drawHead(k, mHeads[k]->mTexture.accessBitmap(), mHeads[k]->mOrigin))
				{
					mHeads[k]->mSize = mHeads[k]->mTexture.accessBitmap().getSize();
					mHeads[k]->mTexture.bitmapUpdated();
				}
				return;
			}
			if (mBadnik.mIndex >= 0 && mBadnik.mPrepared < 2)
			{
				const int frame = mBadnik.mPrepared;
				mBadnik.prepare();
				if (!mBadnik.mFrames[frame].empty())
				{
					mBadnikPictures[frame].reset(new Picture());
					mBadnikPictures[frame]->mTexture.accessBitmap() = mBadnik.mFrames[frame];
					mBadnikPictures[frame]->mTexture.bitmapUpdated();
					mBadnikPictures[frame]->mSize = mBadnik.mFrames[frame].getSize();
					mBadnikPictures[frame]->mOrigin = mBadnik.mOrigins[frame];
				}
				return;
			}
			if (!mPlayer.prepare())
				mHelper.prepare();
		}

		void Show::playMusic(uint8 music)
		{
			if (music == MUSIC_SHOW)
			{
				if (!mOwnSong)
					AudioOut::instance().setMenuMusic(AudioOut::instance().prepareQuizMusic());
				mOwnSong = true;
			}
			else
			{
				AudioOut::instance().setMenuMusic(music);
				mOwnSong = false;
			}
		}

		void Show::stopMusic()
		{
			AudioOut::instance().stopSoundContext(AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_MUSIC);
			mOwnSong = false;
		}

		void Show::setPhase(Phase phase)
		{
			mPhase = phase;
			mTime = 0.0f;
			mImpact = false;
		}

		void Show::say(const std::string& line)
		{
			mLine = line;
			mLineTime = 0.0f;
		}

		void Show::say(const char* const* lines, int count)
		{
			int index = (int)random((uint32)count);
			if (lines[index] == mLine)
				index = (index + 1) % count;
			say(std::string(lines[index]));
		}

		void Show::setHost(Host host, Face face, float seconds)
		{
			mHost = host;
			mFace = face;
			mHostTime = 0.0f;
			mHostLeft = seconds;
		}

		void Show::nextQuestion()
		{
			setPhase(Phase::QUESTION);
			mQuestion = mDaily ? mQuestions[mNumber] : mEndless->next();
			mSelected = 0;
			mGiven = -1;
			for (bool& hidden : mHidden)
				hidden = false;
			mSeconds = getSeconds(mDaily, mNumber, mQuestion.mKind);
			mSecondsLeft = mSeconds;
			mTick = 0;
			mHurry = false;
			mHelperTime = -1.0f;
			mCream = false;
			mNextSound = 0.5f;
			mSoundsPlayed = 0;
			mMischiefTime = -1.0f;
			setHost(Host::NODDING, Face::CALM, 1.5f);
			if ((mNumber % 3) == 1 || mQuestion.mKind == Kind::GAG)
				say((mQuestion.mKind == Kind::GAG) ? "And now, the most important question!" : "Think about it. Not too long!");
			else if (mQuestion.mKind == Kind::TRICK)
				say(TRICKING, getCount(TRICKING));
			else if (mQuestion.mKind == Kind::MATH)
				say(CALCULATING, getCount(CALCULATING));
			else
				say(ASKING, getCount(ASKING));

			const bool withBadnik = (mQuestion.mKind == Kind::BADNIK || mQuestion.mKind == Kind::SHADOW || mQuestion.mKind == Kind::HOME || mQuestion.mKind == Kind::CLUE || mQuestion.mKind == Kind::RESIDENT);
			for (auto& picture : mBadnikPictures)
				picture.reset();
			mBadnik.set(withBadnik ? mQuestion.mSubject : -1);
			mPlaceKey = isPlace(mQuestion.mKind) ? getPlacePicture(mQuestion.mSubject, mPlaceSize) : 0;
			if (isMusic(mQuestion.mKind))
				playMusic((uint8)mQuestion.mSubject);
			else if (isSound(mQuestion.mKind))
				stopMusic();
			else
				playMusic(MUSIC_SHOW);
			RMX_LOG_INFO("Quiz: question " << (mNumber + 1) << ": " << mQuestion.mText << " " << ((mQuestion.mCorrect < 0) ? std::string("(all)") : (std::to_string(mQuestion.mCorrect + 1) + " " + mQuestion.mAnswers[mQuestion.mCorrect])));
		}

		void Show::updateMischief(float timeElapsed)
		{
			if (mMischiefTime >= 0.0f)
			{
				const float before = mMischiefTime;
				mMischiefTime += timeElapsed;
				if (mQuestion.mMischief == Mischief::SWAP && before < SWAP_SECONDS && mMischiefTime >= SWAP_SECONDS)
				{
					// They've arrived. The cursor stays where it is, and that's the mean part
					swapAnswers(mQuestion);
					std::rotate(mHidden, mHidden + 1, mHidden + Question::NUM_ANSWERS);
					while (mHidden[mSelected])
						mSelected = (mSelected + 1) % Question::NUM_ANSWERS;
					mHelperTime = -1.0f;			// He's talking about the old numbers
				}
				return;
			}
			switch (mQuestion.mMischief)
			{
				case Mischief::SWAP:
					if (mSecondsLeft > mSeconds * (1.0f - SWAP_AT))
						return;
					say(SWAPPING, getCount(SWAPPING));
					playSound(SFX_THROW);
					break;
				case Mischief::RUSH:
					if (mTime < 1.8f)
						return;
					say(RUSHING, getCount(RUSHING));
					break;
				case Mischief::LIE:
					if (mTime < 2.2f || mHidden[mQuestion.mLie])
						return;
					say(String(0, LYING[random((uint32)getCount(LYING))], mQuestion.mLie + 1).toStdString());
					break;
				default:
					return;
			}
			mMischiefTime = 0.0f;
			setHost(Host::LAUGHING, Face::CALM, 1.6f);
		}

		void Show::answer(int index)
		{
			mGiven = index;
			mWasRight = mQuestion.isCorrect(index);
			const int points = mWasRight ? getPoints(mSecondsLeft, mSeconds, mStreak) : 0;
			mStreak = mWasRight ? (mStreak + 1) : 0;
			mPoints += points;
			if (mWasRight)
				++mRight;
			mResults.push_back(mWasRight);
			++mNumber;
			if (mDaily)
				onAnswer(mWasRight, points);
			else if (!mWasRight)
				--mLives;
			setPhase(Phase::ANSWERED);
			playSound(mWasRight ? SFX_RIGHT : SFX_WRONG);
			if (mHurry)
				playMusic(MUSIC_SHOW);
			if (!mWasRight)
			{
				setHost(Host::LAUGHING, Face::CALM, 3.5f);
				if (index < 0)
					say(TOO_LATE, getCount(TOO_LATE));
				else
					say(WRONG, getCount(WRONG));
			}
			else if (mQuestion.mCorrect < 0)
			{
				setHost(Host::NODDING, Face::CALM, 3.5f);
				say(ALL_RIGHT, getCount(ALL_RIGHT));
			}
		}

		void Show::useHalf()
		{
			mJokers |= (1 << JOKER_HALF);
			if (mDaily)
				onJoker(JOKER_HALF);
			const int keep = (mQuestion.mCorrect < 0) ? (int)random(4) : mQuestion.mCorrect;
			int left = 3;
			while (left > 1)
			{
				const int k = (int)random(4);
				if (k == keep || mHidden[k])
					continue;
				mHidden[k] = true;
				--left;
			}
			while (mHidden[mSelected])
				mSelected = (mSelected + 1) % 4;
			playSound(SFX_JOKER);
			say(HALF, getCount(HALF));
		}

		void Show::askHelper()
		{
			mJokers |= (1 << JOKER_HELPER);
			if (mDaily)
				onJoker(JOKER_HELPER);
			// Usually right, but not always
			static const uint32 CHANCES[3] = { 95, 85, 70 };
			int guess = (mQuestion.mCorrect < 0) ? (int)random(4) : mQuestion.mCorrect;
			const bool isSure = (random(100) < CHANCES[clamp(mQuestion.mDifficulty, 0, 2)]);
			if (!isSure || mHidden[guess])
			{
				do
				{
					guess = (int)random(4);
				}
				while (mHidden[guess]);
			}
			static const char* const SURE[3] = { "It's number %d! I'm sure!", "That's number %d, isn't it?", "Number %d! I read about it!" };
			static const char* const UNSURE[3] = { "Umm... number %d, maybe?", "I'd just guess: number %d.", "No idea! Try number %d?" };
			mHelperLine = String(0, isSure ? SURE[random(3)] : UNSURE[random(3)], guess + 1).toStdString();
			mHelperTime = 0.0f;
			playSound(SFX_JUMP);
			say((mPlayer.getCharacter() == gear::Character::TAILS) ? "Hey! Only ONE rodent at a time!" : "Who let the fox into my studio?!");
		}

		void Show::showResult(bool isNew)
		{
			setPhase(Phase::RESULT);
			mHelperTime = -1.0f;
			mCream = false;
			mReward = Reward();
			mPaidNow = false;
			if (mDaily)
			{
				if (finish(mReward))
					mPaidNow = true;
				else
					mReward = getReward(mRight);
			}
			else
			{
				mIsBest = onEndless(mRight) && mRight > 0;
				setTextsSeen(mEndless->getTextsSeen());
			}
			const bool great = mDaily ? (mRight >= 8) : mIsBest;
			if (great)
			{
				setHost(Host::IDLE, (mDaily && mRight >= DAILY_QUESTIONS) ? Face::SOOTY : Face::SHOCKED, 9999.0f);
				for (int k = 0; k < 40; ++k)
					mConfetti.push_back({ (float)random(400), -(float)random(200), 30.0f + (float)random(40), (float)random(628) * 0.01f, (int)random(5) });
			}
			else
				setHost((mRight < 4) ? Host::LAUGHING : Host::IDLE, Face::CALM, (mRight < 4) ? 4.0f : 0.0f);
			if (isNew)
				playMusic((mDaily && mRight >= DAILY_QUESTIONS) ? MUSIC_PERFECT : MUSIC_SHOW);
			if (!isNew && mDaily)
				say("That's all for today! New questions tomorrow.");
			else if (!mDaily)
				say(mIsBest ? "A new record?! Stop the recording!" : (mRight == 0) ? "Zero! ZERO! Hohoho! Come again!" : "Out you go! Hohoho! Come again!");
			else if (mRight >= DAILY_QUESTIONS)
				say("ALL of them?! I... I need new questions!");
			else if (mRight >= 8)
				say("Hmph! Not bad. For a hedgehog.");
			else if (mRight >= 4)
				say("Average! Nothing beats a mustache, eh?");
			else
				say("Hohoho! Did you even listen?");
		}

		bool Show::update(float timeElapsed)
		{
			timeElapsed = std::min(timeElapsed, 0.1f);
			prepare();
			mClock += timeElapsed;
			mLineTime += timeElapsed;
			mHostTime += timeElapsed;
			mHostLeft -= timeElapsed;
			if (mHostLeft <= 0.0f && mHost != Host::IDLE)
			{
				mHost = Host::IDLE;
				mFace = Face::CALM;
			}
			if (mShownPoints < mPoints)
				mShownPoints = std::min(mShownPoints + 5, mPoints);
			for (Confetti& piece : mConfetti)
			{
				piece.mY += piece.mSpeed * timeElapsed;
				if (piece.mY > 240.0f)
					piece.mY -= 250.0f;
			}

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const bool accept = (keys.Start.justPressed() || keys.A.justPressed());
			const bool back = (keys.Back.justPressed() || keys.B.justPressed());
			if (mLeaving)
			{
				if (accept)
				{
					playSound(SFX_BACK);
					if (!mDaily)
					{
						onEndless(mRight);
						setTextsSeen(mEndless->getTextsSeen());
					}
					return false;
				}
				if (back)
				{
					playSound(SFX_MOVE);
					mLeaving = false;
				}
				return true;			// The clock waits
			}
			if (back && mPhase != Phase::RESULT)
			{
				playSound(SFX_MOVE);
				mLeaving = true;
				return true;
			}

			mTime += timeElapsed;
			if (mHelperTime >= 0.0f)
				mHelperTime += timeElapsed;
			switch (mPhase)
			{
				case Phase::WELCOME:
				{
					if (mTime > 3.5f || (accept && mTime > 0.6f))
						nextQuestion();
					break;
				}

				case Phase::QUESTION:
				{
					int selected = mSelected;
					if (keys.Left.justPressed() || keys.Right.justPressed())
						selected ^= 1;
					if (keys.Up.justPressed() || keys.Down.justPressed())
						selected ^= 2;
					if (mHidden[selected])
					{
						// On to the other one that's left
						for (int k = 0; k < 4; ++k)
						{
							if (k != mSelected && !mHidden[k])
								selected = k;
						}
					}
					if (selected != mSelected)
					{
						mSelected = selected;
						playSound(SFX_MOVE);
					}
					updateMischief(timeElapsed);
					const bool isMoving = (mQuestion.mMischief == Mischief::SWAP && mMischiefTime >= 0.0f && mMischiefTime < SWAP_SECONDS + 0.35f);
					if (mTime < 0.4f)
						break;				// Not with the same press of the button as the last one
					if (keys.Y.justPressed() && !isMoving && (mJokers & (1 << JOKER_HALF)) == 0)
						useHalf();
					if (keys.X.justPressed() && !isMoving && (mJokers & (1 << JOKER_HELPER)) == 0)
						askHelper();

					if (mQuestion.mKind == Kind::SOUND)
					{
						mNextSound -= timeElapsed;
						if (mNextSound <= 0.0f)
						{
							mNextSound = 3.5f;
							playSound((uint8)mQuestion.mSubject);
						}
					}
					else if (mQuestion.mKind == Kind::SEQUENCE)
					{
						mNextSound -= timeElapsed;
						if (mNextSound <= 0.0f)
						{
							playSound((uint8)(mQuestion.mSubject >> (mSoundsPlayed % 3 * 8)));
							++mSoundsPlayed;
							mNextSound = (mSoundsPlayed % 3 == 0) ? 3.2f : 1.4f;
						}
					}
					mSecondsLeft -= timeElapsed * ((mQuestion.mMischief == Mischief::RUSH && mMischiefTime >= 0.0f) ? RUSH_SPEED : 1.0f);
					if (mSecondsLeft < HURRY_SECONDS && !mHurry && !isMusic(mQuestion.mKind) && !isSound(mQuestion.mKind))
					{
						mHurry = true;
						playMusic(MUSIC_HURRY);
						say(HURRY, getCount(HURRY));
					}
					if (accept && !isMoving)
						answer(mSelected);
					else if (mSecondsLeft <= 0.0f)
						answer(-1);
					break;
				}

				case Phase::ANSWERED:
				{
					const bool isGag = (mQuestion.mCorrect < 0);
					if (mWasRight && !isGag && !mImpact && mTime >= HIT_AT)
					{
						mImpact = true;
						playSound(SFX_HIT);
						setHost(Host::HIT, (mStreak >= 3) ? Face::SOOTY : Face::SHOCKED, 3.0f);
						if (mStreak >= 3)
							say(STREAK, getCount(STREAK));
						else
							say(RIGHT, getCount(RIGHT));
					}
					if (!mWasRight)
					{
						if (mTime >= PIE_FROM && mTime - timeElapsed < PIE_FROM)
							playSound(SFX_THROW);
						if (!mImpact && mTime >= PIE_AT)
						{
							mImpact = true;
							mCream = true;
							playSound(SFX_SPLAT);
						}
					}
					if (mTime > ANSWERED_SECONDS || (accept && mTime > 1.0f))
					{
						const bool isOver = mDaily ? (mNumber >= DAILY_QUESTIONS) : (mLives <= 0);
						if (isOver)
							showResult(true);
						else
							nextQuestion();
					}
					break;
				}

				case Phase::RESULT:
				{
					if (mTime > 0.8f && (accept || back))
					{
						playSound(SFX_BACK);
						return false;
					}
					break;
				}
			}
			return true;
		}


		Show::Picture* Show::getActorPicture(const gear::SpriteFrame* frame)
		{
			if (nullptr == frame)
				return nullptr;
			std::unique_ptr<Picture>& picture = mActorPictures[frame];
			if (!picture)
			{
				picture.reset(new Picture());
				picture->mTexture.accessBitmap() = frame->mBitmap;
				picture->mTexture.bitmapUpdated();
				picture->mSize = frame->mBitmap.getSize();
				picture->mOrigin = frame->mOrigin;
			}
			return picture.get();
		}

		void Show::drawPicture(const Picture& picture, int x, int y, int size, const Color& color)
		{
			if (picture.mSize.x <= 0)
				return;
			EngineMain::instance().getDrawer().drawRect(Recti(x - picture.mOrigin.x * size, y - picture.mOrigin.y * size, picture.mSize.x * size, picture.mSize.y * size), const_cast<DrawerTexture&>(picture.mTexture), color);
		}

		void Show::renderHeader(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.drawRect(Recti(0, 0, 400, 17), Color(0.35f, 0.02f, 0.08f, alpha));
			drawer.drawRect(Recti(0, 17, 400, 1), Color(1.0f, 0.8f, 0.2f, alpha));
			// Lights that run along the edge
			for (int k = 0; k < 34; ++k)
			{
				const bool lit = ((k + (int)(mClock * 6.0f)) % 3) == 0;
				drawer.drawRect(Recti(4 + k * 12, 16, 3, 3), lit ? Color(1.0f, 1.0f, 0.7f, alpha) : Color(0.75f, 0.45f, 0.1f, alpha));
			}
			drawer.printText(global::mSonicFontB, Recti(8, 4, 0, 10), "THE ROBOTNIK QUIZ", 1, Color(1.0f, 0.9f, 0.3f, alpha));
			if (mDaily)
			{
				for (int k = 0; k < DAILY_QUESTIONS; ++k)
				{
					const bool isNow = (k == mNumber && mPhase == Phase::QUESTION);
					const Color color = (k < (int)mResults.size()) ? (mResults[k] ? Color(0.3f, 1.0f, 0.35f, alpha) : Color(1.0f, 0.25f, 0.2f, alpha)) : isNow ? Color(1.0f, 1.0f, 1.0f, alpha * (0.6f + 0.4f * std::sin(mClock * 6.0f))) : Color(0.0f, 0.0f, 0.0f, alpha * 0.55f);
					drawer.drawRect(Recti(166 + k * 11, 4, 9, 8), Color(0.0f, 0.0f, 0.0f, alpha * 0.5f));
					drawer.drawRect(Recti(167 + k * 11, 5, 7, 6), color);
				}
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(166, 3, 0, 10), String(0, "%d right", mRight), 1, Color(1.0f, 1.0f, 1.0f, alpha));
				static const char* const CROSS[5] = { "x...x", ".x.x.", "..x..", ".x.x.", "x...x" };
				for (int k = 0; k < ENDLESS_LIVES; ++k)
					drawPixels(drawer, CROSS, 5, 232 + k * 14, 4, 2, alpha, { { 'x', (k < ENDLESS_LIVES - mLives) ? 0xff5040 : 0x2a0208 } });
			}
			drawer.printText(global::mOxyfontSmall, Recti(392, 3, 0, 10), String(0, "%d points", mShownPoints), 3, Color(1.0f, 1.0f, 1.0f, alpha));
		}

		void Show::renderScreen(const Recti& rect, float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawBox(drawer, Recti(rect.x - 4, rect.y - 4, rect.width + 8, rect.height + 8), Color(0.75f, 0.77f, 0.85f, alpha), Color(0.25f, 0.27f, 0.36f, alpha));
			drawer.drawRect(rect, Color(0.03f, 0.05f, 0.16f, alpha));
			drawer.pushScissor(rect);
			const Vec2i center(rect.x + rect.width / 2, rect.y + rect.height / 2);
			const bool revealed = (mPhase == Phase::ANSWERED);
			Kind kind = (mPhase == Phase::QUESTION || mPhase == Phase::ANSWERED) ? mQuestion.mKind : Kind::TEXT;
			if (kind == Kind::CLUE || kind == Kind::RESIDENT)
				kind = revealed ? Kind::BADNIK : Kind::TEXT;		// The picture would give it away
			else if (isMusic(kind))
				kind = Kind::MUSIC;
			else if (isPlace(kind))
				kind = Kind::PLACE;
			switch (kind)
			{
				case Kind::BADNIK:
				case Kind::SHADOW:
				case Kind::HOME:
				{
					// Stripes that turn, like in a cartoon
					const bool dark = (kind == Kind::SHADOW && !revealed);
					for (int k = -1; k < 8; ++k)
						drawer.drawRect(Recti(rect.x + k * 16 + (int)(mClock * 12.0f) % 16, rect.y, 8, rect.height), dark ? Color(0.75f, 0.8f, 0.95f, alpha) : Color(0.1f, 0.2f, 0.5f, alpha));
					if (dark)
					{
						for (int k = -1; k < 8; ++k)
							drawer.drawRect(Recti(rect.x + k * 16 + 8 + (int)(mClock * 12.0f) % 16, rect.y, 8, rect.height), Color(0.62f, 0.7f, 0.9f, alpha));
					}
					const std::unique_ptr<Picture>& picture = mBadnikPictures[((int)(mClock * 4.0f) & 1) && mBadnikPictures[1] ? 1 : 0];
					if (picture && picture->mSize.x > 0)
					{
						const int size = (picture->mSize.x * 2 <= rect.width - 6 && picture->mSize.y * 2 <= rect.height - 4) ? 2 : 1;
						const Vec2i pictureSize(picture->mSize.x * size, picture->mSize.y * size);
						// By the first frame's middle, so it doesn't jump around
						const Picture& first = mBadnikPictures[0] ? *mBadnikPictures[0] : *picture;
						const int x = center.x - first.mSize.x * size / 2 + (first.mOrigin.x - picture->mOrigin.x) * size;
						const int y = center.y - first.mSize.y * size / 2 + (first.mOrigin.y - picture->mOrigin.y) * size;
						drawer.drawRect(Recti(x, y, pictureSize.x, pictureSize.y), picture->mTexture, dark ? Color(0.0f, 0.0f, 0.03f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
					}
					break;
				}
				case Kind::PLACE:
				{
					if (mPlaceKey != 0)
					{
						const int rangeX = std::max(mPlaceSize.x - rect.width, 0);
						const int rangeY = std::max(mPlaceSize.y - rect.height, 0);
						const float position = 0.5f - 0.5f * std::cos(mTime * 0.25f + 0.8f);
						drawer.drawSprite(Vec2i(rect.x - roundToInt((float)rangeX * position), rect.y - rangeY / 2), mPlaceKey, mPlaceKey, Color(1.0f, 1.0f, 1.0f, alpha));
					}
					break;
				}
				case Kind::MUSIC:
				{
					for (int k = 0; k < 14; ++k)
					{
						const float level = 0.5f + 0.25f * std::sin(mClock * (5.0f + (float)(k * 7 % 5)) + (float)k * 1.7f) + 0.25f * std::sin(mClock * 9.0f + (float)(k * k));
						const int bars = 1 + (int)(level * 7.0f);
						for (int i = 0; i < bars; ++i)
							drawer.drawRect(Recti(rect.x + 2 + k * 8, rect.y + rect.height - 6 - i * 5, 6, 4), (i < 4) ? Color(0.2f, 0.7f, 0.4f, alpha) : (i < 6) ? Color(0.85f, 0.75f, 0.2f, alpha) : Color(0.9f, 0.3f, 0.2f, alpha));
					}
					drawPixels(drawer, NOTE, 10, center.x - 15, rect.y + 5 + roundToInt(std::fabs(std::sin(mClock * 5.0f)) * -4.0f) + 4, 3, alpha, { { 'm', 0xffffff } });
					break;
				}
				case Kind::SOUND:
				{
					const float since = 3.5f - mNextSound;
					const bool loud = (mPhase == Phase::QUESTION && mTime > 0.5f && since < 0.8f);
					const int shake = loud ? (((int)(mClock * 30.0f) & 1) * 2 - 1) : 0;
					drawPixels(drawer, SPEAKER, 11, center.x - 34 + shake, center.y - 22, 4, alpha, { { 'p', 0xc8d0e8 } });
					for (int k = 0; k < 3; ++k)
					{
						const bool lit = loud && since > (float)k * 0.12f;
						const Color color = lit ? Color(1.0f, 0.9f, 0.3f, alpha) : Color(0.25f, 0.3f, 0.5f, alpha);
						const int height = 14 + k * 14;
						drawer.drawRect(Recti(center.x + 4 + k * 12, center.y - height / 2, 4, height), color);
						drawer.drawRect(Recti(center.x + k * 12, center.y - height / 2 - 4, 4, 4), color);
						drawer.drawRect(Recti(center.x + k * 12, center.y + height / 2, 4, 4), color);
					}
					break;
				}
				case Kind::SEQUENCE:
				{
					// Three lights, and the one that's asked for has a question mark
					const int playing = (mSoundsPlayed > 0) ? ((mSoundsPlayed - 1) % 3) : -1;
					const float pause = (playing == 2) ? 3.2f : 1.4f;
					const bool loud = (mPhase == Phase::QUESTION && playing >= 0 && pause - mNextSound < 0.9f);
					for (int k = 0; k < 3; ++k)
					{
						const bool asked = (k == (mQuestion.mSubject >> 24));
						const bool lit = (loud && k == playing);
						const int bounce = lit ? roundToInt(std::fabs(std::sin(mClock * 14.0f)) * 5.0f) : 0;
						const Recti lamp(center.x - 52 + k * 36, center.y - 16 - bounce, 32, 32);
						drawBox(drawer, lamp, lit ? Color(1.0f, 1.0f, 0.8f, alpha) : Color(0.35f, 0.4f, 0.65f, alpha), lit ? Color(1.0f, 0.75f, 0.1f, alpha) : asked ? Color(0.45f, 0.1f, 0.2f, alpha) : Color(0.12f, 0.16f, 0.36f, alpha));
						if (asked)
							drawPixels(drawer, MARK, 10, lamp.x + 9, lamp.y + 6, 2, alpha, { { 'q', 0xffffff } });
						else
							drawPixels(drawer, NOTE, 10, lamp.x + 6, lamp.y + 6, 2, alpha, { { 'm', lit ? 0xffffff : 0x7080b0 } });
					}
					break;
				}
				case Kind::MATH:
				{
					// A blackboard, and he has written all over it
					drawer.drawRect(rect, Color(0.04f, 0.2f, 0.13f, alpha));
					static const char* const SCRIBBLES[6] = { "a+b=PIE", "7x8=57?", "e=mc3", "300 IQ", "1+1=ME", "x=egg" };
					for (int k = 0; k < 6; ++k)
						drawer.printText(global::mOxyfontTiny, Recti(rect.x + 4 + (k & 1) * (rect.width / 2), rect.y + 5 + (k / 2) * (rect.height / 3), 0, 10), SCRIBBLES[(k + (int)(mClock * 0.25f)) % 6], 1, Color(0.75f, 0.9f, 0.8f, alpha * 0.45f));
					static const char* const SIGNS[4][7] =
					{
						{ "...s...", "...s...", "...s...", "sssssss", "...s...", "...s...", "...s..." },
						{ ".......", ".......", ".......", "sssssss", ".......", ".......", "......." },
						{ "s.....s", ".s...s.", "..s.s..", "...s...", "..s.s..", ".s...s.", "s.....s" },
						{ ".......", "...s...", ".......", "sssssss", ".......", "...s...", "......." }
					};
					drawPixels(drawer, SIGNS[(int)(mClock * 1.5f) & 3], 7, center.x - 17, center.y - 17 + roundToInt(std::sin(mClock * 3.0f) * 3.0f), 5, alpha, { { 's', 0xffe060 } });
					break;
				}
				case Kind::TRICK:
				case Kind::GAG:
				{
					for (int k = 0; k < 8; ++k)
						drawer.drawRect(Recti(rect.x, rect.y + k * 12 + (int)(mClock * 10.0f) % 12 - 6, rect.width, 5), Color(0.5f, 0.08f, 0.15f, alpha));
					if (mHeads[0] && mHeads[0]->mSize.x > 0)
						drawer.drawRect(Recti(center.x - mHeads[0]->mSize.x, center.y - mHeads[0]->mSize.y + roundToInt(std::sin(mClock * 3.0f) * 3.0f), mHeads[0]->mSize.x * 2, mHeads[0]->mSize.y * 2), mHeads[0]->mTexture, Color(1.0f, 1.0f, 1.0f, alpha));
					break;
				}
				default:
				{
					// Question marks falling in the back, and a big one
					for (int k = 0; k < 9; ++k)
					{
						const int x = rect.x + (k * 37) % (rect.width - 8);
						const int y = rect.y - 12 + (int)(mClock * (14.0f + (float)(k % 4) * 6.0f) + (float)(k * 53)) % (rect.height + 14);
						drawPixels(drawer, MARK, 10, x, y, 1, alpha, { { 'q', 0x28407c } });
					}
					const int y = center.y - 25 + roundToInt(std::sin(mClock * 3.0f) * 3.0f);
					drawPixels(drawer, MARK, 10, center.x - 15, y + 3, 5, alpha, { { 'q', 0x803000 } });
					drawPixels(drawer, MARK, 10, center.x - 18, y, 5, alpha, { { 'q', 0xffc820 } });
					break;
				}
			}
			// It's a TV
			for (int y = rect.y; y < rect.y + rect.height; y += 3)
				drawer.drawRect(Recti(rect.x, y, rect.width, 1), Color(0.0f, 0.0f, 0.0f, alpha * 0.18f));
			drawer.popScissor();
		}

		void Show::renderHost(float alpha)
		{
			if (!mMachine || mMachine->mSize.x <= 0)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.pushScissor(Recti(0, 18, 400, FLOOR + 6 - 18));
			const float in = (mPhase == Phase::WELCOME) ? saturate(1.0f - mTime / 0.9f) : 0.0f;
			int x = MACHINE_X;
			int y = MACHINE_Y - roundToInt(in * in * 130.0f) + roundToInt(std::sin(mClock * 2.0f) * 2.0f);
			if (mHost == Host::HIT && mHostTime < 0.5f)
			{
				x += roundToInt(std::sin(mHostTime * 40.0f) * (0.5f - mHostTime) * 14.0f);
				y += roundToInt(std::cos(mHostTime * 31.0f) * (0.5f - mHostTime) * 8.0f);
			}

			// His stage, with lamps that run along it
			drawer.drawRect(STAGE_RECT, Color(0.36f, 0.08f, 0.12f, alpha));
			drawer.drawRect(Recti(STAGE_RECT.x - 3, STAGE_RECT.y, STAGE_RECT.width + 6, 4), Color(0.95f, 0.75f, 0.3f, alpha));
			drawer.drawRect(Recti(STAGE_RECT.x - 3, STAGE_RECT.y + 4, STAGE_RECT.width + 6, 1), Color(0.5f, 0.3f, 0.1f, alpha));
			for (int k = 0; k < 9; ++k)
			{
				const bool lit = ((k + (int)(mClock * 6.0f)) % 3) == 0;
				drawer.drawRect(Recti(STAGE_RECT.x + 4 + k * 9, STAGE_RECT.y + 10, 4, 4), lit ? Color(1.0f, 0.95f, 0.5f, alpha) : Color(0.6f, 0.25f, 0.15f, alpha));
			}
			drawer.drawRect(Recti(x - 20, STAGE_RECT.y + 1, 40, 2), Color(0.0f, 0.0f, 0.0f, alpha * 0.35f));

			// The window, him, and the machine around it
			const Recti hole = facecam::getMachineWindow();
			const Recti window(x + hole.x, y + hole.y, hole.width, hole.height);
			drawer.drawRect(window, Color(0.16f, 0.09f, 0.12f, alpha));
			int offsetX = 0;
			int offsetY = 0;
			switch (mHost)
			{
				case Host::LAUGHING:	offsetY = ((int)(mHostTime * 11.0f) & 1) * 2;  break;
				case Host::NODDING:		offsetY = roundToInt(0.5f + std::sin(mHostTime * 8.0f));  break;
				case Host::HIT:			offsetX = (mHostTime < 1.0f) ? (((int)(mHostTime * 20.0f) & 1) * 2 - 1) : 0;  break;
				default:				offsetY = (mLineTime < 1.5f) ? ((int)(mLineTime * 7.0f) & 1) : 0;  break;		// Talking
			}
			const std::unique_ptr<Picture>& head = mHeads[(int)mFace];
			if (head)
			{
				drawer.pushScissor(window);
				drawPicture(*head, x - 21 + offsetX, y + 2 + offsetY, 1, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.popScissor();
			}
			const bool flash = (mHost == Host::HIT && mHostTime < 0.5f && ((int)(mHostTime * 20.0f) & 1) == 0);
			drawPicture(*mMachine, x, y, 1, flash ? Color(1.0f, 0.45f, 0.45f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
			if (mHost == Host::HIT && mFace == Face::SOOTY)
			{
				// It's smoking
				for (int k = 0; k < 6; ++k)
				{
					const float age = std::fmod(mHostTime * 1.1f + (float)k * 0.17f, 1.0f);
					const int size = 3 + (int)(age * 6.0f);
					drawer.drawRect(Recti(x - 12 + (k * 9) % 24 - size / 2 + roundToInt(std::sin(age * 5.0f + (float)k) * 3.0f), y - 14 - (int)(age * 24.0f), size, size), Color(0.8f, 0.8f, 0.85f, alpha * (1.0f - age) * 0.7f));
				}
			}

			drawer.popScissor();

			// What he says
			if (!mLine.empty() && in < 0.3f)
			{
				const Recti box(138, 21, 146, 31);
				drawBox(drawer, box, Color(0.95f, 0.35f, 0.25f, alpha), Color(0.2f, 0.03f, 0.07f, alpha));
				for (int k = 0; k < 7; ++k)
				{
					drawer.drawRect(Recti(box.x + box.width - 2 + k, box.y + 14 + k / 2, 1, 9 - k), Color(0.95f, 0.35f, 0.25f, alpha));
					if (k < 5)
						drawer.drawRect(Recti(box.x + box.width - 2 + k, box.y + 16 + k / 2, 1, 5 - k), Color(0.2f, 0.03f, 0.07f, alpha));
				}
				const std::string text = mLine.substr(0, (size_t)(mLineTime * 45.0f) + 1);
				// Wrapped as the whole line, so the words don't jump to the next one while he's talking
				std::vector<std::wstring> lines;
				global::mOxyfontTiny.wordWrapText(lines, box.width - 8, String(mLine));
				size_t left = text.length();
				const int top = box.y + (box.height - (int)lines.size() * 10) / 2 + 1;
				for (size_t k = 0; k < lines.size() && left > 0; ++k)
				{
					const std::wstring part = lines[k].substr(0, left);
					left -= std::min(left, lines[k].length() + 1);
					drawer.printText(global::mOxyfontTiny, Recti(box.x + 5, top + (int)k * 10, 0, 10), WString(part), 1, Color(1.0f, 0.95f, 0.85f, alpha));
				}
			}
		}

		void Show::renderPlayers(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			const gear::Moves& moves = gear::getMoves(mPlayer.getCharacter());
			const int tick = (int)(mClock * 60.0f);

			float x = (float)PLAYER_X;
			float up = 0.0f;
			uint8 frame = moves.mStand;
			bool isBall = false;
			if (mPhase == Phase::WELCOME && mTime < 0.9f)
			{
				// Runs in from the left
				x -= (0.9f - mTime) * 200.0f;
				frame = moves.mRun[(tick / 3) % 4];
			}
			else if (mPhase == Phase::ANSWERED)
			{
				if (mWasRight && mQuestion.mCorrect >= 0 && mTime < 0.95f)
				{
					// Right into the machine, and back
					const float part = (mTime < HIT_AT) ? (mTime / HIT_AT) : (1.0f - (mTime - HIT_AT) / 0.5f);
					x += part * 122.0f;
					up = (mTime < HIT_AT) ? (part * 28.0f + std::sin(part * 3.1416f) * 8.0f) : (part * 28.0f + std::sin(part * 3.1416f) * 10.0f);
					frame = moves.mRoll[(tick / 2) % 4];
					isBall = true;
				}
				else if (mWasRight)
				{
					frame = moves.mCheer[std::min((tick / 6) % 8, 3)];
				}
				else if (mImpact && mTime < PIE_AT + 0.7f)
				{
					const float since = (mTime - PIE_AT) / 0.7f;
					x -= std::sin(since * 1.5708f) * 14.0f;
					up = std::sin(since * 3.1416f) * 14.0f;
					frame = moves.mHurt;
				}
				else if (mImpact)
				{
					x -= 14.0f;
				}
			}
			else if (mPhase == Phase::RESULT && (mDaily ? (mRight >= 8) : mIsBest))
			{
				frame = moves.mCheer[std::min((tick / 6) % 8, 3)];
				up = std::fabs(std::sin(mClock * 4.0f)) * 8.0f;
			}

			const int px = roundToInt(x);
			const int bottom = mPlayer.getBottom(frame);
			const int py = FLOOR - bottom - roundToInt(up);
			// A shadow on the floor
			drawer.drawRect(Recti(px - 13, FLOOR + 1, 26, 2), Color(0.0f, 0.0f, 0.0f, alpha * 0.35f));
			if (mPlayer.getCharacter() == gear::Character::TAILS && !isBall)
			{
				const Picture* tails = getActorPicture(mPlayer.getTails(tick, false));
				if (nullptr != tails)
					drawPicture(*tails, px, py, 1, white);
			}
			const Picture* picture = getActorPicture(mPlayer.getFrame(frame));
			if (nullptr != picture)
				drawPicture(*picture, px, py, 1, white);
			if (mCream && mPhase == Phase::ANSWERED)
			{
				const Vec2i top = mPlayer.getTop(frame);
				if (mTime < PIE_AT + 0.25f)
					drawPixels(drawer, SPLAT, 10, px - 19, py + top.y + 1, 3, alpha, { { 'w', 0xffffff }, { 's', 0xe8dcc8 }, { 'r', 0xe03030 } });
				else
				{
					// What's left on the head
					static const char* const REST[6] = { "..ww.w....", ".wwwwwww..", "wwwrwwwwww", "wwswwwwsww", ".w.ww.ww..", ".w..w....." };
					drawPixels(drawer, REST, 6, px + top.x - 10, py + top.y - 1, 2, alpha, { { 'w', 0xffffff }, { 's', 0xe8dcc8 }, { 'r', 0xe03030 } });
				}
			}
			if (mPhase == Phase::ANSWERED && !mWasRight && mTime >= PIE_FROM && !mImpact)
			{
				const float part = (mTime - PIE_FROM) / (PIE_AT - PIE_FROM);
				drawPixels(drawer, PIE, 9, roundToInt(interpolate(290.0f, (float)PLAYER_X - 4.0f, part)), roundToInt(interpolate(56.0f, 72.0f, part) - std::sin(part * 3.1416f) * 14.0f), 2, alpha,
						   { { 'w', 0xffffff }, { 's', 0xe8dcc8 }, { 'r', 0xe03030 }, { 'b', 0xd89848 }, { 'd', 0xa06828 }, { 't', 0x9098a8 } });
			}
			if (mPhase == Phase::ANSWERED && mWasRight && mQuestion.mCorrect >= 0 && mTime >= HIT_AT && mTime < HIT_AT + 0.3f)
			{
				// Bam!
				const float since = (mTime - HIT_AT) / 0.3f;
				for (int k = 0; k < 8; ++k)
				{
					const float angle = (float)k * 0.785f + 0.3f;
					const float distance = 6.0f + since * 26.0f;
					drawer.drawRect(Recti(300 + roundToInt(std::cos(angle) * distance), 62 + roundToInt(std::sin(angle) * distance), 5, 5), Color(1.0f, 0.95f, 0.4f, alpha * (1.0f - since)));
				}
			}

			// The helper
			if (mHelperTime >= 0.0f && mPhase == Phase::QUESTION)
			{
				const gear::Moves& helperMoves = gear::getMoves(mHelper.getCharacter());
				const bool isFlying = (mHelper.getCharacter() == gear::Character::TAILS);
				const float in = saturate(1.0f - mHelperTime / 0.6f);
				const int hx = 218 - roundToInt(in * 240.0f);
				const uint8 helperFrame = isFlying ? helperMoves.mSpecial[0] : (in > 0.0f) ? helperMoves.mRun[(tick / 3) % 4] : helperMoves.mStand;
				const int hy = isFlying ? (82 + roundToInt(std::sin(mClock * 4.0f) * 3.0f)) : (FLOOR - mHelper.getBottom(helperFrame));
				if (isFlying)
				{
					const Picture* tails = getActorPicture(mHelper.getTails(tick, true));
					if (nullptr != tails)
						drawPicture(*tails, hx, hy, 1, white);
				}
				const Picture* helper = getActorPicture(mHelper.getFrame(helperFrame));
				if (nullptr != helper)
					drawPicture(*helper, hx, hy, 1, white);
			}
		}

		void Show::renderQuestion(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool answered = (mPhase == Phase::ANSWERED);
			const Recti box(6, 113, 388, 32);
			const bool showNote = (answered && mTime > 0.5f);
			drawBox(drawer, box, showNote ? (mWasRight ? Color(0.3f, 0.95f, 0.4f, alpha) : Color(1.0f, 0.35f, 0.3f, alpha)) : Color(1.0f, 0.8f, 0.2f, alpha), Color(0.05f, 0.07f, 0.24f, alpha));
			const Recti inside(box.x + 8, box.y + 2, box.width - 16, box.height - 4);
			if (showNote)
				printWrapped(drawer, inside, "\"" + mQuestion.mNote + "\"", Color(1.0f, 0.95f, 0.6f, alpha));
			else
				printWrapped(drawer, inside, mQuestion.mText, Color(1.0f, 1.0f, 1.0f, alpha));

			for (int k = 0; k < Question::NUM_ANSWERS; ++k)
			{
				// One after the other
				const float in = answered ? 0.0f : saturate(1.0f - (mTime - 0.08f * (float)k) / 0.2f);
				Recti rect(6 + (k & 1) * 196, 148 + (k / 2) * 26 + roundToInt(in * in * 70.0f), 192, 24);
				if (mQuestion.mMischief == Mischief::SWAP && mMischiefTime >= 0.0f && mMischiefTime < SWAP_SECONDS && !answered)
				{
					// On the way to the place before
					const int to = (k + Question::NUM_ANSWERS - 1) % Question::NUM_ANSWERS;
					const float part = mMischiefTime / SWAP_SECONDS;
					const float way = part * part * (3.0f - 2.0f * part);
					rect.x += roundToInt((float)((to & 1) - (k & 1)) * 196.0f * way);
					rect.y += roundToInt((float)(to / 2 - k / 2) * 26.0f * way);
				}
				const bool isRight = answered && mQuestion.isCorrect(k);
				const bool isWrong = answered && k == mGiven && !mWasRight;
				const bool isSelected = !answered && k == mSelected;
				const float shown = mHidden[k] ? 0.25f : (answered && !isRight && !isWrong) ? 0.45f : 1.0f;
				const float pulse = 0.5f + 0.5f * std::sin(mClock * 8.0f);
				const Color border = isRight ? Color(0.6f, 1.0f, 0.6f, alpha) : isWrong ? Color(1.0f, 0.6f, 0.5f, alpha) : isSelected ? Color(1.0f, 0.85f + 0.15f * pulse, 0.3f + 0.5f * pulse, alpha) : Color(0.4f, 0.5f, 0.85f, alpha * shown);
				const Color fill = isRight ? Color(0.05f, 0.45f, 0.15f, alpha) : isWrong ? Color(0.55f, 0.08f, 0.08f, alpha) : isSelected ? Color(0.2f, 0.25f, 0.65f, alpha) : Color(0.07f, 0.1f, 0.34f, alpha * std::max(shown, 0.6f));
				drawBox(drawer, rect, border, fill);
				drawer.drawRect(Recti(rect.x + 5, rect.y + 5, 15, 15), Color(1.0f, 0.8f, 0.2f, alpha * shown));
				drawer.printText(global::mOxyfontRegular, Recti(rect.x + 13, rect.y + 6, 0, 12), String(0, "%d", k + 1), 5, Color(1.0f, 1.0f, 1.0f, alpha * shown));
				if (!mHidden[k])
					drawer.printText(global::mOxyfontRegular, Recti(rect.x + 26, rect.y + 6, 0, 12), mQuestion.mAnswers[k], 1, isSelected ? Color(1.0f, 1.0f, 0.7f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha * shown));
			}

			// The time that's left
			const float part = saturate(mSecondsLeft / std::max(mSeconds, 0.1f));
			const bool isLow = (mSecondsLeft < HURRY_SECONDS);
			drawer.drawRect(Recti(6, 202, 388, 6), Color(0.0f, 0.0f, 0.0f, alpha * 0.6f));
			drawer.drawRect(Recti(7, 203, roundToInt(386.0f * part), 4), isLow ? Color(1.0f, ((int)(mClock * 6.0f) & 1) ? 0.3f : 0.6f, 0.2f, alpha) : Color(0.3f, 0.85f, 1.0f, alpha));

			const Color on(1.0f, 1.0f, 1.0f, alpha);
			const Color off(0.55f, 0.55f, 0.65f, alpha * 0.6f);
			if (answered)
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, 214, 0, 10), "A: Go on", 5, on);
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(8, 214, 0, 10), "Y: 50 / 50", 1, (mJokers & (1 << JOKER_HALF)) ? off : on);
				drawer.printText(global::mOxyfontSmall, Recti(96, 214, 0, 10), (mPlayer.getCharacter() == gear::Character::TAILS) ? "X: Ask Sonic" : "X: Ask Tails", 1, (mJokers & (1 << JOKER_HELPER)) ? off : on);
				drawer.printText(global::mOxyfontSmall, Recti(392, 214, 0, 10), "A: That's it!     B: Leave", 3, on);
			}

			// What the helper thinks
			if (mHelperTime > 0.7f && mPhase == Phase::QUESTION)
			{
				const int textWidth = global::mOxyfontTiny.getWidth(mHelperLine);
				const Recti bubble(clamp(218 - textWidth / 2, 138, 270 - textWidth) - 5, 54, textWidth + 10, 13);
				drawBox(drawer, bubble, Color(1.0f, 0.65f, 0.2f, alpha), Color(0.25f, 0.13f, 0.02f, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(bubble.x + 5, bubble.y + 2, 0, 10), mHelperLine, 1, Color(1.0f, 0.95f, 0.8f, alpha));
			}
		}

		void Show::renderResult(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Recti box(6, 113, 388, 97);
			drawBox(drawer, box, Color(1.0f, 0.8f, 0.2f, alpha), Color(0.05f, 0.07f, 0.24f, alpha));
			const Record& record = get();
			const Color yellow(1.0f, 0.85f, 0.25f, alpha);
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			const Color blue(0.65f, 0.85f, 1.0f, alpha);
			int y = box.y + 9;
			drawer.printText(global::mSonicFontB, Recti(200, y, 0, 10), mDaily ? (mRight >= DAILY_QUESTIONS ? String("PERFECT!  10 OF 10") : String(0, "%d OF %d RIGHT", mRight, DAILY_QUESTIONS)) : String(0, (mRight == 1) ? "%d RIGHT ANSWER" : "%d RIGHT ANSWERS", mRight), 5, yellow);
			y += 19;
			drawer.printText(global::mOxyfontRegular, Recti(200, y, 0, 10), String(0, "%d points", mPoints), 5, white);
			y += 18;
			if (mDaily)
			{
				std::string prizes = String(0, "+%d XP    +%d rings for the Ring Bank", (int)mReward.mXp, (int)mReward.mRings).toStdString();
				if (mReward.mVouchers > 0)
					prizes += "    +1 voucher!";
				if (mReward.mXp == 0)
					prizes = "No prize this time, just pie";
				drawer.printText(global::mOxyfontSmall, Recti(200, y, 0, 10), prizes, 5, (mPaidNow && mTime < 3.0f && ((int)(mTime * 6.0f) & 1)) ? white : Color(0.5f, 1.0f, 0.55f, alpha));
				y += 16;
				drawer.printText(global::mOxyfontTiny, Recti(200, y, 0, 10), String(0, "Best show: %d points     Shows: %d     Perfect ones: %d", record.mBestDaily, (int)record.mShows, (int)record.mPerfect), 5, blue);
				y += 14;
				drawer.printText(global::mOxyfontTiny, Recti(200, y, 0, 10), "Everybody gets the same questions today. Compare with your friends!", 5, blue);
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, y, 0, 10), mIsBest ? String("That's a new record!") : String(0, "Your record: %d", record.mBestEndless), 5, Color(0.5f, 1.0f, 0.55f, alpha));
				y += 16;
				drawer.printText(global::mOxyfontTiny, Recti(200, y, 0, 10), String(0, "Right answers in all shows: %d", (int)record.mTotalRight), 5, blue);
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, 214, 0, 10), "A: Back to the menu", 5, white);

			static const uint32 COLORS[5] = { 0xff4040, 0xffd030, 0x40d060, 0x50a0ff, 0xff70d0 };
			for (const Confetti& piece : mConfetti)
			{
				const int width = 2 + roundToInt(std::fabs(std::sin(mClock * 5.0f + piece.mSwing)) * 3.0f);
				drawer.drawRect(Recti(roundToInt(piece.mX + std::sin(mClock * 2.0f + piece.mSwing) * 6.0f), roundToInt(piece.mY), width, 4), withAlpha(COLORS[piece.mColor], alpha));
			}
		}

		void Show::render(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.04f, 0.04f, 0.13f, alpha));

			// The studio: a hall of the Death Egg, with a checkered floor
			static const uint64 BACKDROP_KEY = rmx::getMurmur2_64(std::string_view("zone13_act1b"));
			drawer.pushScissor(Recti(0, 18, 400, 92));
			drawer.drawSprite(Vec2i(-40, 18), BACKDROP_KEY, BACKDROP_KEY, Color(0.42f, 0.4f, 0.6f, alpha));
			for (int beam = 0; beam < 2; ++beam)
			{
				// Spotlights
				const float swing = std::sin(mClock * 0.7f + (float)beam * 2.0f) * 30.0f;
				for (int k = 0; k < 11; ++k)
				{
					const int width = 8 + k * 4;
					drawer.drawRect(Recti(150 + beam * 170 + roundToInt(swing * (float)k / 11.0f) - width / 2, 18 + k * 8, width, 8), Color(1.0f, 1.0f, 0.8f, alpha * 0.07f));
				}
			}
			drawer.popScissor();
			for (int k = 0; k < 25; ++k)
			{
				for (int row = 0; row < 2; ++row)
					drawer.drawRect(Recti(k * 16, FLOOR - 1 + row * 4, 16, 4), ((k + row) & 1) ? Color(0.75f, 0.3f, 0.1f, alpha) : Color(0.95f, 0.75f, 0.35f, alpha));
			}

			renderScreen(Recti(12, 25, 112, 74), alpha);
			renderHost(alpha);
			renderPlayers(alpha);
			if (mPhase == Phase::QUESTION || mPhase == Phase::ANSWERED)
				renderQuestion(alpha);
			else if (mPhase == Phase::RESULT)
				renderResult(alpha);
			else
			{
				const Recti box(6, 113, 388, 97);
				drawBox(drawer, box, Color(1.0f, 0.8f, 0.2f, alpha), Color(0.05f, 0.07f, 0.24f, alpha));
				drawer.printText(global::mSonicFontB, Recti(200, box.y + 14, 0, 10), mDaily ? "THE SHOW OF THE DAY" : "THE ENDLESS SHOW", 5, Color(1.0f, 0.85f, 0.25f, alpha));
				drawer.printText(global::mOxyfontRegular, Recti(200, box.y + 38, 0, 10), mDaily ? "Ten questions, twenty seconds for each of them" : "It goes on until the third mistake, and gets harder", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontRegular, Recti(200, box.y + 56, 0, 10), "Being fast gives more points, and so do several in a row", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 80, 0, 10), "Two jokers for each show: 50 / 50, and asking a friend", 5, Color(0.65f, 0.85f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 214, 0, 10), "A: Let's go!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			renderHeader(alpha);

			if (mLeaving)
			{
				drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, alpha * 0.55f));
				const Recti box(70, 82, 260, 66);
				drawBox(drawer, box, Color(1.0f, 0.8f, 0.2f, alpha), Color(0.05f, 0.07f, 0.24f, alpha));
				drawer.printText(global::mSonicFontB, Recti(200, box.y + 10, 0, 10), "LEAVE THE SHOW", 5, Color(1.0f, 0.85f, 0.25f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 28, 0, 10), mDaily ? String("You can go on right here, later today") : String(0, (mRight == 1) ? "Your %d right answer counts" : "Your %d right answers count", mRight), 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 46, 0, 10), "A: Leave        B: Stay", 5, Color(1.0f, 1.0f, 0.6f, alpha));
			}
		}
	}
}

#endif
