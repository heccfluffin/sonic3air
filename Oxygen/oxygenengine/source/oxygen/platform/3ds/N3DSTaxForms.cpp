/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's taxes, the paperwork
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if __has_include("oxygen/pch.h")
	#include "oxygen/pch.h"
#endif

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSTaxForms.h"

#include <algorithm>
#include <cmath>


namespace n3ds
{
	namespace taxforms
	{
		namespace
		{
			const char* const COMMANDS[(int)Kind::_NUM] = { "STAMP IT!", "DEDUCT IT!", "ANSWER IT!", "SIGN IT!", "SHRED IT!", "HIDE IT!", "SEND IT!", "BALANCE IT!", "SWAT IT!", "PAY IT!", "FOLLOW IT!", "POUR IT!" };
			const int LIMITS[(int)Kind::_NUM] = { 600, 660, 600, 480, 420, 780, 540, 480, 540, 660, 520, 600 };

			const Rule RULES[] =
			{
				{ "ONLY FOOD IS A BUSINESS EXPENSE!",	"pizza|cheese|sandwich|banana|cake|fish|garlic|spaghetti",	"sock|trumpet|hammer|umbrella|cactus|television|hat|wrench" },
				{ "GARLIC ONLY! NOTHING BUT GARLIC!",	"garlic",													"onion|potato|cheese|shoe|melon|trophy|mushroom|duck" },
				{ "WAWA NEEDS CLOTHES! ONLY CLOTHES!",	"shoe|sock|hat|glove|scarf",								"pizza|violin|fish|monitor|traffic cone|banana|spoon|door" },
				{ "IF IT SHINES, IT COUNTS!",			"giant ring|emerald|trophy|disco",							"sock|potato|cactus|pillow|sandwich|diary|broccoli|crate" }
			};
			const int NUM_RULES = (int)(sizeof(RULES) / sizeof(RULES[0]));
			const int NUM_THINGS = 6;

			// The right answer is always the one he'd give
			const Question QUESTIONS[] =
			{
				{ "YOUR OCCUPATION?",						{ "PLUMBER", "GENIUS", "NONE" }, 1 },
				{ "HOW MANY CASTLES DO YOU OWN?",			{ "ONE", "TOO MANY", "WHAT CASTLE?" }, 2 },
				{ "WHERE IS ALL THAT GOLD FROM?",			{ "I FOUND IT", "I STOLE IT", "FROM A BANK" }, 0 },
				{ "CHILDREN, PETS, OTHERS TO FEED?",		{ "NOBODY", "400 GARLICS", "ONE CAT" }, 1 },
				{ "INCOME, LAST YEAR?",						{ "A MILLION", "A BILLION", "1 COIN. A SAD ONE" }, 2 },
				{ "THE 12 METER STATUE OF YOU IS...",		{ "MEDICAL EQUIPMENT", "A LUXURY", "UGLY" }, 0 },
				{ "YOUR PRANKS ARE...",						{ "CRIMES", "CHARITY WORK", "NOT FUNNY" }, 1 },
				{ "THE POOL FULL OF COINS IS...",			{ "SAVINGS", "INCOME", "JUST A PUDDLE" }, 2 },
				{ "ANYTHING ELSE TO DECLARE?",				{ "WAWARIO IS THE BEST", "YES, SORRY", "MY GOLD" }, 0 },
				{ "WHO ATE LAST YEAR'S TAX RETURN?",		{ "I DID", "THE DOG. I HAVE NO DOG", "NOBODY" }, 1 },
				{ "THE MOTORBIKE IS FOR...",				{ "FUN", "CRIME", "GARLIC DELIVERIES" }, 2 },
				{ "HOW HONEST ARE YOU?",					{ "VERY! LOOK, A BIRD!", "NOT AT ALL", "A LITTLE" }, 0 }
			};
			const int NUM_QUESTIONS = (int)(sizeof(QUESTIONS) / sizeof(QUESTIONS[0]));

			const char* const TITLES[(int)Kind::_NUM][3] =
			{
				{ "FORM 7-G: GARLIC, PRIVATE USE OF", "FORM 112: PERMIT TO HAVE PERMITS", "FORM W-A: WHO IS THIS WAWARIO" },
				{ "FORM 23: EXPENSES, ALL REAL", "FORM 24: EXPENSES, MOSTLY REAL", "FORM 25: THINGS I SAT ON" },
				{ "FORM 9: QUESTIONS, NOSY ONES", "FORM 9-B: MORE QUESTIONS", "FORM 404: FORM NOT FOUND" },
				{ "FORM 1: I DID ALL OF THIS MYSELF", "FORM 88: SIGN HERE, DON'T READ", "FORM 51: LAST ONE, PROMISE" },
				{ "FORM 13: THE TRUTH. OOPS", "RECEIPT: 1 CASTLE, SLIGHTLY USED", "LETTER: FINAL WARNING NO. 62" },
				{ "FORM 30: VALUABLES: NONE", "FORM 31: NO, REALLY, NONE", "FORM 32: STOP ASKING" },
				{ "FORM 77: FORWARD TO ANOTHER DESK", "FORM 78: FORWARD IT BACK", "FORM 79: NOT MY DEPARTMENT" },
				{ "FORM 60: BALANCE OF THE YEAR", "FORM 61: PROPERTY, IN ONE PILE", "FORM 62: FRAGILE. VERY" },
				{ "FORM 5: PEST CONTROL, BY HAND", "FORM 5-Z: BZZZ", "FORM 6: BUGS IN THE SYSTEM" },
				{ "FORM 40: WHAT I OWE. OUCH", "FORM 41: PAID IN SMALL COINS", "FORM 42: NOT ONE COIN MORE" },
				{ "FORM 3: FILED UNDER 'SOMEWHERE'", "FORM 3-B: NOW WHERE WAS IT", "FORM 3-C: WATCH CLOSELY" },
				{ "FORM 15: COFFEE, MEDICAL", "FORM 15-B: MORE COFFEE", "FORM 16: WAWA'S BREAK, NOT YOURS" }
			};

			const char* const HELLO_LINES[] = { "WELCOME TO WAWA'S OFFICE!", "IT'S TAX DAY! MY TAXES! YOUR JOB!", "6 FORMS IN 1 MINUTE! OR ELSE...!" };
			const char* const SOLVED_LINES[] =
			{
				"BEAUTIFUL! LIKE MY MUSTACHE!", "YOU'RE HIRED! FOR NOTHING!", "ONE DOWN! 4,000 TO GO!", "PERFECT CRIME! I MEAN FORM!", "WAHAHA! MONEY! MY MONEY!", "FASTER THAN MY LAWYER!",
				"THAT'S ART! FRAME IT!", "EVEN THE COMMAS LIE!", "I'M CRYING! IT'S SO ILLEGAL!", "GIVE THEM A RAISE! NO, DON'T!", "WAWA SO PROUD! BACK TO WORK!", "ONE CLOVE FOR YOU! LATER!"
			};
			const char* const FAILED_LINES[] =
			{
				"THAT'S COMING OUT OF YOUR PAY!", "WHAT PAY? EXACTLY!", "MY GRANDMA DOES IT BETTER! IN HER SLEEP!", "THAT WAS THE ONLY COPY!", "DID YOU USE YOUR FEET?!", "NOW I OWE THEM A CASTLE!",
				"WRONG! WRONGER! WRONGEST!", "WHO HIRED YOU?! ...OH.", "FINE! WE BLAME ROBOTNIK!", "I'LL DO IT MYSELF! HAHA! NO!", "LUNCH BREAK CANCELED!", "WAWA'S EYE IS TWITCHING!"
			};
			const char* const WORK_LINES[] =
			{
				"TICK, TOCK!", "ARE YOU DONE? ARE YOU DONE NOW?", "WHAT'S A DECIMAL?", "I'M HELPING! WITH MY PRESENCE!", "DON'T READ IT! JUST DO IT!", "MY FOOT FELL ASLEEP! LUCKY FOOT!",
				"YOU MISSED A SPOT!", "SMELLS LIKE WORK IN HERE!", "WHO TAXES THE TAX MAN?!", "LESS BREATHING, MORE PAPER!", "I INVENTED NUMBERS, YOU KNOW!", "IS THAT MY PEN?! IT'S MINE NOW!",
				"THE COFFEE'S FOR ME!", "IF IT MOVES, TAX IT!", "I HAD A SYSTEM! I ATE IT!", "WAWA BORED! ENTERTAIN ME! WITH FORMS!"
			};
			const char* const INSPECTOR_LINES[] = { "THE TAX COLLECTOR! HIDE THE GOLD!", "HE'S HERE! ACT NORMAL! NOT LIKE THAT!", "GOLD? WHAT GOLD? HIDE THAT GOLD!" };
			const char* const CAUGHT_LINES[] = { "I'VE NEVER SEEN THIS PERSON BEFORE!", "IT'S CHOCOLATE, OFFICER! ALL OF IT!", "THEY DID IT! THE SMALL ONE!" };
			const char* const PAUSE_LINES[] =
			{
				"PAUSE? FILL IN FORM P-1 FIRST!", "BREAKS ARE TAXED, TOO!", "YOU CAN'T PAUSE THE GOVERNMENT!", "NOBODY LEAVES BEFORE THE STAMP!", "PAUSE REQUEST: DENIED! STAMP!", "I DEDUCTED THE EXIT! IT'S GONE!"
			};
			const char* const CLOSING_LINES[] = { "TIME'S UP! PENS DOWN! HANDS UP!", "LET'S SEE... MH-HM... OH! OH!!", "*CHOMP* ...NEEDS SALT.", "SAME TIME NEXT YEAR! NOW SHOO!" };
			const char* const MOOD_LINES[] = { "GREAT WORK! ...I JUST FEEL LIKE IT!", "PERFECT! SO PERFECT IT'S BORING!", "WELL DONE! HERE'S YOUR BONUS!", "SIX OUT OF SIX! NOW FLY!", "NICE! BUT I LIKE THROWING THINGS!", "YOU EARNED A HOLIDAY! RIGHT NOW!" };

			#define LINES(list)  { list, (int)(sizeof(list) / sizeof(list[0])) }
			struct Lines { const char* const* mList; int mCount; };
			const Lines TALKS[(int)Talk::_NUM] = { LINES(HELLO_LINES), LINES(SOLVED_LINES), LINES(FAILED_LINES), LINES(WORK_LINES), LINES(INSPECTOR_LINES), LINES(CAUGHT_LINES), LINES(PAUSE_LINES), LINES(CLOSING_LINES), LINES(MOOD_LINES) };
			#undef LINES

			float clampTo(float value, float least, float most)  { return std::max(least, std::min(value, most)); }

			std::vector<std::string> split(const char* words)
			{
				std::vector<std::string> out(1);
				for (const char* letter = words; *letter != 0; ++letter)
				{
					if (*letter == '|')
						out.emplace_back();
					else
						out.back() += *letter;
				}
				return out;
			}
		}


		uint32_t Office::roll(uint32_t count)
		{
			mRandom = mRandom * 1103515245u + 12345u;
			return (mRandom >> 16) % count;
		}

		void Office::setPhase(Phase phase)
		{
			mPhase = phase;
			mPhaseTicks = 0;
		}

		void Office::start(uint32_t seed)
		{
			*this = Office();
			mRandom = seed ^ 0x5a17u;
			for (int k = 0; k < 4; ++k)
				roll(2);
		}

		int Office::getSecondsLeft() const  { return (std::max(OFFICE_TICKS - mTicks, 0) + 59) / 60; }
		int Office::getRings() const		{ return std::min(mSolved * RINGS_PER_FORM, MAX_RINGS); }

		void Office::nextForm()
		{
			const unsigned ALL = (1u << (int)Kind::_NUM) - 1;
			if ((mKindsDone & ALL) == ALL)
				mKindsDone = 1u << (int)mKind;			// Not the same one again
			int next = (int)roll((uint32_t)Kind::_NUM);
			while ((mKindsDone & (1u << next)) != 0)
				next = (next + 1) % (int)Kind::_NUM;
			mKind = (Kind)next;
			mKindsDone |= 1u << next;
			++mForm;
			mTitle = (int)roll(3);
			mDone = mStun = mMistakes = mShake = 0;
			mWasSolved = false;
			// He gets impatient. Not too much
			const float hurry = 1.0f - 0.22f * std::min((float)mTicks / (float)OFFICE_TICKS, 1.0f);
			mLimit = (int)((float)LIMITS[next] * hurry);
			switch (mKind)
			{
				case Kind::STAMP:
					mNeeded = 3;
					for (int k = 0; k < 3; ++k)
					{
						mBoxes[k].mX = 0.17f + 0.33f * (float)k + ((float)roll(100) / 100.0f - 0.5f) * 0.11f;
						mBoxes[k].mIsStamped = false;
					}
					mBlots.clear();
					mMarkerAge = 0.0f;
					mMarker = 0.0f;
					mStampTicks = 100;
					break;

				case Kind::SORT:
				{
					mRule = (int)roll((uint32_t)NUM_RULES);
					mNeeded = NUM_THINGS;
					std::vector<std::string> good = split(RULES[mRule].mGood);
					std::vector<std::string> bad = split(RULES[mRule].mBad);
					mThings.clear();
					int numGood = 2 + (int)roll(3);
					for (int k = 0; k < NUM_THINGS; ++k)
					{
						Thing thing;
						thing.mIsGood = (k < numGood);
						std::vector<std::string>& from = thing.mIsGood ? good : bad;
						const size_t index = roll((uint32_t)from.size());
						thing.mName = from[index];
						if (from.size() > 1)
							from.erase(from.begin() + (ptrdiff_t)index);
						mThings.insert(mThings.begin() + (ptrdiff_t)roll((uint32_t)mThings.size() + 1), thing);
					}
					mThingTicks = 0;
					mFlies = 0;
					break;
				}

				case Kind::QUESTION:
				{
					mNeeded = 1;
					mChoice = 1;
					mQuestion = Question();
					if (roll(10) < 4)
					{
						// The boring kind
						static const char* const THINGS[4] = { "GARLICS", "COINS", "CASTLES", "MUSTACHES" };
						const char* what = THINGS[roll(4)];
						const int a = 3 + (int)roll(10), b = 2 + (int)roll(8);
						const bool minus = (roll(3) == 0 && a > b);
						const int result = minus ? (a - b) : (a + b);
						mQuestion.mIsSum = true;
						mQuestion.mText = std::to_string(a) + (minus ? " - " : " + ") + std::to_string(b) + " " + what + " =";
						mQuestion.mRight = (int)roll(3);
						const int step = 1 + (int)roll(2);
						const int first = (result - mQuestion.mRight * step >= 0) ? (result - mQuestion.mRight * step) : -1;
						for (int k = 0; k < 3; ++k)
							mQuestion.mAnswers[k] = std::to_string((first >= 0) ? (first + k * step) : (result + (k - mQuestion.mRight + 3) % 3));
					}
					else
					{
						if ((mQuestionsDone + 1) >> NUM_QUESTIONS)
							mQuestionsDone = 0;
						int index = (int)roll((uint32_t)NUM_QUESTIONS);
						while ((mQuestionsDone & (1u << index)) != 0)
							index = (index + 1) % NUM_QUESTIONS;
						mQuestionsDone |= 1u << index;
						mQuestion = QUESTIONS[index];
					}
					break;
				}

				case Kind::SIGN:
					mNeeded = SIGN_STROKES;
					mPenIsLeft = true;
					break;

				case Kind::SHRED:
					mNeeded = 18;
					break;

				case Kind::HIDE:
					mNeeded = 10;
					mLook = Look::AWAY;
					mLookTicks = 60 + (int)roll(50);
					break;

				case Kind::ROUTE:
					mNeeded = 7;
					mRoute.clear();
					for (int k = 0; k < mNeeded; ++k)
					{
						uint8_t next4 = (uint8_t)roll(4);
						if (k >= 2 && next4 == mRoute[(size_t)k - 1] && next4 == mRoute[(size_t)k - 2])
							next4 = (uint8_t)((next4 + 1 + roll(3)) % 4);
						mRoute.push_back(next4);
					}
					break;

				case Kind::BALANCE:
				{
					mNeeded = 5;				// Seconds, more or less
					mTilt = (roll(2) == 0) ? 0.10f : -0.10f;
					mTiltSpeed = 0.0f;
					std::vector<std::string> things = split("crate|melon|cake|trophy|television|garlic|cactus|pizza|snow globe|cheese|duck|traffic cone");
					mPile.clear();
					for (int k = 0; k < 4; ++k)
					{
						const size_t index = roll((uint32_t)things.size());
						mPile.push_back(things[index]);
						things.erase(things.begin() + (ptrdiff_t)index);
					}
					break;
				}

				case Kind::SWAT:
					mNeeded = 4;
					mFly = mFlyBefore = (int)roll(4);
					mFlyTicks = FLY_TICKS;
					mFlyStays = 80;
					mHitTicks = 100;
					break;

				case Kind::PAY:
				{
					mNeeded = 10 * (int)roll(3) + 5 * (int)roll(2) + 1 + (int)roll(3);
					if (mNeeded < 6)
						mNeeded += 10;
					mLastCoin = 0;
					mCoinTicks = 100;
					break;
				}

				case Kind::FOLLOW:
					mNeeded = 1;
					for (int k = 0; k < 3; ++k)
						mPlaces[k] = mPlacesBefore[k] = k;
					mRoute.assign(1, (uint8_t)roll(3));		// The folder it's in
					mSwaps = 4;
					mSwapTicks = -SHOW_TICKS;
					mPicked = -1;
					break;

				case Kind::POUR:
					mNeeded = 2;
					mLevel = 0.0f;
					mLine = 0.50f + 0.01f * (float)roll(36);
					mPourTicks = 20;
					break;

				default:
					break;
			}
			mEvents |= EVENT_NEW_FORM;
			setPhase(Phase::INTRO);
		}

		void Office::finish(bool solved)
		{
			mWasSolved = solved;
			mSolved += solved ? 1 : 0;
			mEvents |= solved ? EVENT_SOLVED : EVENT_FAILED;
			setPhase(Phase::RESULT);
		}

		void Office::work(const Input& input)
		{
			mStun = std::max(mStun - 1, 0);
			mShake = std::max(mShake - 1, 0);
			const auto step = [&](int event)
			{
				++mDone;
				mEvents |= (uint32_t)event;
				if (mDone >= mNeeded)
					finish(true);
			};
			switch (mKind)
			{
				case Kind::STAMP:
				{
					++mStampTicks;
					if (mStampTicks > 16)
						mMarkerAge += 1.0f;
					const float way = std::fmod(mMarkerAge / 84.0f, 2.0f);		// There and back
					mMarker = 0.04f + 0.92f * ((way < 1.0f) ? way : (2.0f - way));
					if (!input.mButton || mStampTicks <= 16)
						break;
					mStampTicks = 0;
					for (Box& box : mBoxes)
					{
						if (!box.mIsStamped && std::fabs(box.mX - mMarker) < BOX_REACH)
						{
							box.mIsStamped = true;
							step(EVENT_STAMP);
							return;
						}
					}
					mBlots.push_back(mMarker);
					mEvents |= EVENT_BLOT;
					break;
				}

				case Kind::SORT:
				{
					++mThingTicks;
					const bool left = input.mDirections[LEFT], right = input.mDirections[RIGHT];
					if (left == right || mThingTicks < 6)
						break;
					const bool isGood = mThings[(size_t)mDone].mIsGood;
					mFlies = right ? 1 : -1;
					mFlewRight = (right == isGood);
					mThingTicks = 0;
					if (!mFlewRight)
					{
						mEvents |= EVENT_WRONG;
						if (++mMistakes >= 2)
						{
							++mDone;
							finish(false);
							break;
						}
					}
					step(EVENT_STEP);
					break;
				}

				case Kind::QUESTION:
					if (input.mDirections[UP] || input.mDirections[DOWN])
					{
						mChoice = (mChoice + (input.mDirections[UP] ? 2 : 1)) % 3;
						mEvents |= EVENT_MOVE;
					}
					if (input.mButton)
					{
						if (mChoice == mQuestion.mRight)
							step(EVENT_STEP);
						else
							finish(false);
					}
					break;

				case Kind::SIGN:
					if (input.mDirections[mPenIsLeft ? LEFT : RIGHT])
					{
						mPenIsLeft = !mPenIsLeft;
						step(EVENT_STEP);
					}
					break;

				case Kind::SHRED:
					if (input.mButton)
						step(EVENT_STEP);
					break;

				case Kind::HIDE:
					if (--mLookTicks <= 0)
					{
						if (mLook == Look::AWAY)
						{
							mLook = Look::TURNS;
							mLookTicks = 34;
							mEvents |= EVENT_TURNS;
						}
						else if (mLook == Look::TURNS)
						{
							mLook = Look::LOOKS;
							mLookTicks = 50 + (int)roll(40);
						}
						else
						{
							mLook = Look::AWAY;
							mLookTicks = 64 + (int)roll(70);
						}
					}
					if (input.mButton)
					{
						if (mLook == Look::LOOKS)
							finish(false);
						else
							step(EVENT_STEP);
					}
					break;

				case Kind::ROUTE:
				{
					if (mStun > 0)
						break;
					for (int k = 0; k < 4; ++k)
					{
						if (!input.mDirections[k])
							continue;
						if (k == (int)mRoute[(size_t)mDone])
						{
							step(EVENT_STEP);
						}
						else
						{
							// Back one desk
							mDone = std::max(mDone - 1, 0);
							mStun = 14;
							mShake = 20;
							mEvents |= EVENT_WRONG;
						}
						break;
					}
					break;
				}

				case Kind::BALANCE:
				{
					// The further it leans, the faster it falls. Now and then, he sneezes
					mTiltSpeed += mTilt * 0.0010f;
					if (mPhaseTicks % 70 == 40)
						mTiltSpeed += (roll(2) == 0) ? 0.006f : -0.006f;
					if (input.mDirections[LEFT] != input.mDirections[RIGHT])
					{
						mTiltSpeed = clampTo(mTiltSpeed + (input.mDirections[LEFT] ? -0.013f : 0.013f), -0.03f, 0.03f);
						mEvents |= EVENT_MOVE;
					}
					mTilt += mTiltSpeed;
					if (std::fabs(mTilt) >= 1.0f)
						finish(false);
					else if (mPhaseTicks % 56 == 0)
						step(EVENT_STEP);
					break;
				}

				case Kind::SWAT:
				{
					++mFlyTicks;
					++mHitTicks;
					const bool sits = (mFlyTicks >= FLY_TICKS);
					for (int k = 0; k < 4 && mStun == 0; ++k)
					{
						if (!input.mDirections[k])
							continue;
						mHitAt = k;
						mHitTicks = 0;
						mWasHit = (sits && k == mFly);
						if (!mWasHit)
						{
							mStun = 18;
							mShake = 12;
							mEvents |= EVENT_BLOT;
							break;
						}
						step(EVENT_STAMP);
						mFlyStays = mFlyTicks;			// The next one's already there
						break;
					}
					if (mFlyTicks >= mFlyStays && mPhase == Phase::WORK)
					{
						mFlyBefore = mFly;
						mFly = (mFly + 1 + (int)roll(3)) % 4;
						mFlyTicks = 0;
						mFlyStays = FLY_TICKS + 52 + (int)roll(20);
					}
					break;
				}

				case Kind::PAY:
				{
					++mCoinTicks;
					const int coin = input.mDirections[LEFT] ? COINS[0] : input.mDirections[UP] ? COINS[1] : input.mDirections[RIGHT] ? COINS[2] : 0;
					if (coin == 0 || mStun > 0)
						break;
					mCoinTicks = 0;
					mLastCoin = coin;
					if (mDone + coin > mNeeded)
					{
						// He takes it all back, of course
						mDone = 0;
						mLastCoin = 0;
						mStun = 24;
						mShake = 20;
						mEvents |= EVENT_WRONG;
						break;
					}
					mDone += coin - 1;
					step(EVENT_STEP);
					break;
				}

				case Kind::FOLLOW:
					++mSwapTicks;
					if (mSwaps > 0)
					{
						if (mSwapTicks < 0 || (mSwapTicks > 0 && mSwapTicks < SWAP_TICKS))
							break;
						// Two of them change places
						for (int k = 0; k < 3; ++k)
							mPlacesBefore[k] = mPlaces[k];
						if (mSwapTicks >= SWAP_TICKS && --mSwaps == 0)
							break;
						const int stays = (int)roll(3);
						std::swap(mPlaces[(stays + 1) % 3], mPlaces[(stays + 2) % 3]);
						mSwapTicks = 0;
						mEvents |= EVENT_MOVE;
						break;
					}
					for (int k = 0; k < 3; ++k)
					{
						static const Direction WHERE[3] = { LEFT, UP, RIGHT };
						if (!input.mDirections[WHERE[k]])
							continue;
						for (int folder = 0; folder < 3; ++folder)
							mPicked = (mPlaces[folder] == k) ? folder : mPicked;
						if (mPicked == (int)mRoute[0])
							step(EVENT_STEP);
						else
							finish(false);
						break;
					}
					break;

				case Kind::POUR:
					if (mPourTicks > 0)
					{
						if (--mPourTicks == 0 && mDone > 0)
						{
							mLevel = 0.0f;
							mLine = 0.50f + 0.01f * (float)roll(36);
						}
						break;
					}
					mLevel += (mDone == 0) ? 0.0075f : 0.0105f;
					if (mLevel >= 1.0f)
					{
						mLevel = 1.0f;
						finish(false);
					}
					else if (input.mButton)
					{
						mPourTicks = 34;
						if (std::fabs(mLevel - mLine) <= LINE_REACH)
							step(EVENT_STEP);
						else
							finish(false);
					}
					break;

				default:
					break;
			}
		}

		void Office::update(const Input& input)
		{
			mEvents = 0;
			if (mPhase == Phase::DONE)
				return;
			++mTicks;
			++mPhaseTicks;
			if (mTicks >= OFFICE_TICKS && mPhase != Phase::TALLY)
			{
				mEvents |= EVENT_CLOSING;
				mEnding = (mSolved < ENOUGH_FORMS) ? Ending::LAZY : (roll(2) == 0) ? Ending::MOOD : Ending::DOOR;
				setPhase(Phase::TALLY);
				return;
			}
			switch (mPhase)
			{
				case Phase::HELLO:
					if (mPhaseTicks >= HELLO_TICKS)
						nextForm();
					break;

				case Phase::INTRO:
					if (mPhaseTicks >= INTRO_TICKS)
					{
						mEvents |= EVENT_GO;
						setPhase(Phase::WORK);
					}
					break;

				case Phase::WORK:
					if (mPhaseTicks >= mLimit)
						finish(false);
					else
						work(input);
					break;

				case Phase::RESULT:
					// Another one doesn't make sense if there's no time for it
					if (mPhaseTicks >= RESULT_TICKS && mTicks < OFFICE_TICKS - 240)
						nextForm();
					break;

				case Phase::TALLY:
					if (mPhaseTicks >= TALLY_TICKS)
						setPhase(Phase::DONE);
					break;

				default:
					break;
			}
		}

		int getNumRules()						{ return NUM_RULES; }
		const Rule& getRule(int index)			{ return RULES[index]; }
		int getNumQuestions()					{ return NUM_QUESTIONS; }
		const Question& getQuestion(int index)	{ return QUESTIONS[index]; }
		const char* getCommand(Kind kind)		{ return COMMANDS[(int)kind]; }

		const char* getHelp(const Office& office)
		{
			switch (office.mKind)
			{
				case Kind::STAMP:		return "A when the stamp is above a box";
				case Kind::SORT:		return "RIGHT: deduct it   LEFT: into the bin";
				case Kind::QUESTION:	return office.mQuestion.mIsSum ? "UP, DOWN and A. Do the math!" : "UP, DOWN and A. Think like Wawario!";
				case Kind::SIGN:		return "LEFT, RIGHT, LEFT, RIGHT...";
				case Kind::SHRED:		return "Press A as fast as you can!";
				case Kind::HIDE:		return "A hides the gold. STOP when he looks!";
				case Kind::ROUTE:		return "Press the arrows in this order";
				case Kind::BALANCE:		return "LEFT and RIGHT. Don't let it fall!";
				case Kind::SWAT:		return "Press the arrow where the fly sits";
				case Kind::PAY:			return "LEFT: 1   UP: 5   RIGHT: 10   Not too much!";
				case Kind::FOLLOW:		return (office.mPhase == Phase::WORK && office.mSwaps == 0) ? "LEFT, UP or RIGHT: where's the form?" : "Watch the folder with the form!";
				case Kind::POUR:		return "A stops. Right at the red line!";
				default:				return "";
			}
		}

		int getNumTitles(Kind)							{ return 3; }
		const char* getTitle(Kind kind, int index)		{ return TITLES[(int)kind][index % 3]; }
		int getNumLines(Talk talk)						{ return TALKS[(int)talk].mCount; }
		const char* getLine(Talk talk, int index)		{ return TALKS[(int)talk].mList[index % TALKS[(int)talk].mCount]; }
	}
}

#endif
