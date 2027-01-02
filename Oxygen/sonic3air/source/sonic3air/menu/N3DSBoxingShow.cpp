/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, everything around the fight itself (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSBoxingShow.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSPrankTools.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/platform/3ds/N3DSPixelFont.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace boxing
	{
		namespace
		{
			enum Key : uint16_t { KEY_IS_LEFT = 1, KEY_IS_RIGHT = 2, KEY_IS_UP = 4, KEY_IS_DOWN = 8, KEY_IS_A = 16, KEY_IS_B = 32, KEY_IS_X = 64, KEY_IS_Y = 128, KEY_IS_SHOULDER = 256, KEY_IS_START = 512, KEY_IS_BACK = 1024 };

			const uint32_t WHITE = 0xffffffff, BLACK = 0xff000000, YELLOW = 0xff44ddff, CYAN = 0xffffee66, GREY = 0xffccaaaa, GREEN = 0xff66ff88;

			// He shouts. Always
			const char* const HELLOS[] = { "IT'S-A ME, THE CHAMP!", "THIS BELT? WON IT. FROM ME!", "WELCOME TO YOUR NAPTIME!", "UNDEFEATED! I COUNTED MYSELF!" };
			// Half of the time there's something to say about who's in front of him
			const char* const WHOS[3][2] =
			{
				{ "FAST FEET? I HAVE FAT FISTS!", "BLUE? SOON BLACK AND BLUE!" },
				{ "TWO TAILS? SO WHAT? TWO CHINS!", "AWW! A SNACK WITH GLOVES ON!" },
				{ "NO GLOVES?! REF! REEEF!!", "THOSE SPIKES ARE NOT LEGAL!" }
			};
			const char* const ROUNDS[3][3] =
			{
				{ "I'LL GO EASY! WAHAHA! NO!", "ONE HAND IS ENOUGH! ...OR TWO!", "FIRST I PUNCH. THEN I EAT!" },
				{ "THAT WAS MY WARM-UP!", "NOW WITH MORE GARLIC!", "MY COACH SAYS: BALLS! BIG ONES!" },
				{ "NO MORE MR. NICE WAWA!", "YOU MADE MY BELLY ANGRY!", "HOW MANY OF ME DO YOU SEE?!" }
			};
			// What he's in the mood for, by move. Whoever listens knows what's coming
			const char* const MOODS[(int)Move::COUNT][2] =
			{
				{ nullptr, nullptr },
				{ "WATCH CLOSELY! ...OR MAYBE NOT!", "PATIENCE! I LOVE TO WAIT!" },
				{ "MY HOOK IS HUNGRY TODAY!", "HAIRCUT? I'LL DO IT WITH MY FIST!" },
				{ "MY BELLY WANTS TO SAY HELLO!", "I HAD A BIG BREAKFAST! FEEL IT!" },
				{ "I CAN FLY TODAY! FOR A BIT!", "LOOK UP! IT'S RAINING ME!" },
				{ "LEFT, RIGHT, LEFT! I PRACTICED!", "SO MANY FISTS! ALL MINE!" },
				{ "I ATE GARLIC ALL MORNING!", "I FORGOT TO BRUSH! FOR A YEAR!" },
				{ "WHO WANTS TO PLAY BALL?!", "I BROUGHT MY BALLS! BIG ONES!" },
				{ "I FEEL LIKE DANCING! ROUND AND ROUND!", "HELICOPTER DAY! WAWAWAWA!" },
				{ "I INVITED SOME FRIENDS! ME, ME AND ME!", "ONE OF ME IS NOT ENOUGH!" },
				{ "MY COACH TAUGHT ME A COMBO! I'M MY COACH!", "ONE, TWO, WAWA! LISTEN TO THE BEAT!" },
				{ nullptr, nullptr },
				{ "MY GLOVES ARE FULLY CHARGED!", "I PLUGGED MY FISTS IN OVERNIGHT!" }
			};
			const char* const SWAYS[] = { "TOO SLOW!", "MISSED ME!", "I TOOK DANCE LESSONS!", "SURPRISED? ME TOO!", "FLOAT LIKE A MEATBALL!", "WHOOPS! NOT HERE!" };
			const char* const RAGES[] = { "GRRRAAAAH! MAMMA MIA!", "I'M NOT ANGRY! YOU'RE ANGRY!", "NOW YOU'VE DONE IT! NOW I'M MAD!", "MY BAR! FILL UP! FILL UP!" };
			const char* const PUNISHES[] = { "MY TURN!", "STOP POKING MY GLOVES!", "KNOCK KNOCK! NOW ME!", "WRONG DOOR! HERE'S MINE!" };
			const char* const EARLIES[] = { "TOO EARLY! HA!", "PATIENCE, CHAMPION!", "THAT WAS AIR!" };
			const char* const NOES[] = { "NO! NO NO NO! THAT'S IT!", "MY GLOVE! MY BEST GLOVE!", "YOU WANT ALL OF IT? YOU GET ALL OF IT!" };
			const char* const AGAINS[] = { "AND AGAIN! DODGE IT!", "THAT ONE DOESN'T COUNT!", "NO HIDING! ONCE MORE!" };
			const char* const EMPTIES[] = { "THAT WAS EVERYTHING?! UP I GO!", "I CAN FLY! DON'T ASK HOW!", "LOOK UP! IT'S BOWLING NIGHT!" };
			const char* const VOLLEYS[] = { "HA! BACK TO YOU!", "I DON'T WANT IT!", "NO, YOU HAVE IT!", "RETURN TO SENDER!" };
			const char* const LANDED[] = { "WAHAHAHA! RIGHT IN THE FACE!", "POW! DID YOU SEE THAT?!", "THAT'S GOTTA HURT! NOT ME!", "DELIVERY FOR YOU!", "WAWA-WHAM!", "TOO SLOW, TINY... THING!" };
			const char* const LAUGHS[] = { "WAHAHAHAHA!", "THAT WAS A LOVE TAP!", "MY GRANDMA DUCKS BETTER!", "IS IT NAPTIME ALREADY?!" };
			const char* const SNACKS[] = { "TIME OUT! SNACK!", "MMMH! GARLIC!", "A CHAMP HAS TO EAT!" };
			const char* const HEALS[] = { "BURP! GOOD AS NEW!", "THAT HIT THE SPOT!" };
			const char* const SPOILED[] = { "MY SNACK!!", "I WASN'T DONE CHEWING!", "WHO HITS SOMEBODY WHO'S EATING?!" };
			const char* const OUCHES[] = { "OW! MY GOOD SIDE!", "HEY! NOT THE MUSTACHE!", "OOF! MY BELLY!", "REF! REEEF!", "THAT TICKLED! ...OW!", "I SAW THAT COMING! AFTER IT CAME!" };
			const char* const BALLS[] = { "THAT'S MY BALL!!", "NO GIVING BACK GIFTS!" };
			const char* const SLEEPS[] = { "FIVE MORE MINUTES...", "MAMA? IS IT SCHOOL TODAY?", "...GARLIC... SO MUCH GARLIC..." };
			const char* const UPS[] = { "JUST RESTING MY EYES!", "I MEANT TO DO THAT!", "THE FLOOR HIT ME FIRST!" };
			const char* const KNOCKED[] = { "NIGHTY NIGHT!", "SHOULD I FLUFF YOUR PILLOW?", "STAY DOWN! I'M HUNGRY!" };
			const char* const NOT_AGAIN[] = { "WHAT?! LIE DOWN AGAIN!", "WHO TOLD YOU TO GET UP?!" };
			const char* const LASTS[] = { "ENOUGH!! ULTRA! MEGA! WAWA!!", "ALL OF MY GARLIC! IN ONE PUNCH!" };
			const char* const GONES[] = { "WAWAAAAAAAAAAAA!!", "I'LL BE BAAAAAACK!!" };
			const char* const WINS[] = { "THE CHAMP STAYS THE CHAMP!", "TOO EASY! NEXT!", "YOUR RINGS? MY RINGS!" };
			const char* const BELLS[] = { "TIME'S UP! LET'S CALL IT A WIN!", "SAVED BY THE BELL! YOU, NOT ME!" };
			const char* const PAUSES[] = { "NO PAUSE IN THE RING!", "PAUSE? THE CHAMP NEVER PAUSES!" };

			// What to do about it, for whoever doesn't know yet
			const char* const HINTS[9] =
			{
				"HIS GLOVE GOES BACK? DODGE! < OR >", "ARM OUT TO THE SIDE? DUCK!", "PUFFED UP LIKE THAT? DODGE! < OR >", "WATCH HIS SHADOW! DODGE AT THE LAST MOMENT!",
				"GREEN? DODGE TO WHERE HE DOESN'T LOOK!", "DODGE THE BALL! RED ONES: PUNCH THEM BACK!", "HERE HE COMES, SPINNING: DUCK!", "ONLY THE REAL ONE HAS A SHADOW! DODGE AWAY!",
				"DODGE AWAY FROM THE GLOWING GLOVE!"
			};

			template<int COUNT> constexpr int getCount(const char* const (&)[COUNT])  { return COUNT; }

			uint32_t random(uint32_t range)
			{
				static uint32_t state = (uint32_t)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			bool readRom(uint32_t address, uint8_t* output, size_t size)
			{
				const uint8* rom = EmulatorInterface::instance().getRom();
				if (nullptr == rom || address + size > 0x400000)
					return false;
				memcpy(output, rom + address, size);
				return true;
			}

			std::string getTime(int ticks)
			{
				return *String(0, "%d:%02d.%02d", ticks / 3600, ticks / 60 % 60, (ticks % 60) * 100 / 60);
			}
		}


		void Show::startAny(int character, const uint32_t* colors)
		{
			mRing.reset(new Ring());
			mCharacter = character;
			mRing->start(&readRom, character, colors);
			mTexture.accessBitmap().create(Ring::WIDTH, Ring::HEIGHT, 0xff000000);
			mTexture.bitmapUpdated();
			mIsReady = mIsPaused = mIsOver = false;
			mWasPaid = mIsBest = mIsFirstWin = mIsSongOn = false;
			mHeld = 0xffff;
			mPressed = 0;
			mTicksLeft = 0.0f;
			mClock = 0;
			startMatch(0);							// The song comes once all of the pictures are there: they go together
		}

		void Show::startMenu(int character)
		{
			mIsPrank = false;
			mFrom.clear();
			startAny(character, nullptr);
		}

		void Show::startPrank(int character, const uint32_t* colors, const std::string& from)
		{
			mIsPrank = true;
			mFrom = from;
			startAny(character, colors);
		}

		void Show::startMatch(int round)
		{
			mMatch.start((uint32_t)svcGetSystemTick(), mIsPrank, round, !mIsPrank && getRecord().mWins == 0 && getRecord().mLosses == 0, mIsPrank || getRecord().mIntros > 0);
			mIsOver = false;
			mOverTicks = 0;
			mLineTicks = mHintTicks = 0;
			mLine.clear();
			mHint = nullptr;
			memset(mKnown, 0, sizeof(mKnown));
			mRing->setSpeech((getRecord().mIntros == 0) ? 0 : (int)random(Ring::NUM_SPEECHES));
		}

		void Show::stop()
		{
			mRing.reset();
			mTexture.accessBitmap().create(1, 1, 0);
			mIsReady = false;
		}

		int Show::getPrize() const
		{
			return !mIsPrank ? 0 : (mMatch.getPhase() == Phase::WON) ? 50 : (mMatch.getPhase() == Phase::BELL) ? 20 : 0;
		}

		void Show::playSound(uint8 sfx)
		{
			if (mIsPrank)
				pranktools::playSound(sfx);
			else
				GameMenuBase::playMenuSound(sfx);
		}

		void Show::setMusic(bool isOn)
		{
			AudioOut& audioOut = AudioOut::instance();
			if (isOn)
			{
				const uint64 song = Ring::isIntro(mMatch) ? audioOut.prepareWeighInMusic() : audioOut.prepareKnockoutMusic();
				if (mIsPrank)
				{
					if (!mIsSongOn)
					{
						audioOut.getAudioPlayer().stopAllSoundsByChannel(0);
						musiclock::onStop(0);
						musiclock::keepSong(song);
						pranktools::changeMusic(EmulatorInterface::instance().readMemory8(0xffffff91));
					}
					else
						musiclock::keepSong(song);
				}
				else if (!mIsSongOn || mSong != song)
					audioOut.setMenuMusic(song);
				mSong = song;
			}
			else if (mIsSongOn)
			{
				if (mIsPrank)
				{
					audioOut.getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::onStop(0);
				}
				else
					audioOut.stopSoundContext(AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_MUSIC);
			}
			mIsSongOn = isOn;
		}

		void Show::say(const char* const* lines, int count, int ticks)
		{
			mLine = lines[random((uint32_t)count)];
			mLineTicks = ticks;
		}

		void Show::refusePause()
		{
			if (mPauseTicks > 0)
				return;
			mPauseTicks = 120;
			say(PAUSES, getCount(PAUSES), 90);
			playSound(0xb2);
		}


		void Show::onEvent(const Event& event)
		{
			mRing->onEvent(event, mMatch);
			const int hit = clamp((int)mMatch.getStrike().mHit, 0, 7);
			switch (event.mType)
			{
				case Event::Type::BELL:
					playSound(0x63);
					break;
				case Event::Type::WIND:
				{
					const Hit kind = mMatch.getStrike().mHit;
					if (kind == Hit::BUMP || kind == Hit::BREATH)
						playSound(0x53);
					else if (kind == Hit::SPIN)
						playSound(0x60);
					else if (kind == Hit::CHARGE)
						playSound(0xab);			// A spin dash, in his glove
					else if (kind == Hit::PHANTOM && event.mValue >= 0)
						playSound(0x92);
					if (mKnown[(int)kind] < 2 && (mIsPrank || getRecord().mWins == 0 || mKnown[(int)kind] < 0))
					{
						mHint = HINTS[(int)kind];
						mHintTicks = mMatch.getBoxerLength() + 6;
					}
					if (mMatch.isUltimate() && mMatch.getPassed() == 0)
					{
						mHint = "DODGE THEM ALL! BLOCKING DOESN'T COUNT!";
						mHintTicks = 150;
					}
					break;
				}
				case Event::Type::GLINT:			playSound(0x65);	break;
				case Event::Type::SWING:
				{
					static const uint8 SOUNDS[9] = { 0x42, 0x42, 0x5f, 0x00, 0x97, 0x51, 0x42, 0x42, 0xb6 };
					if (SOUNDS[hit] != 0)
						playSound(SOUNDS[hit]);
					break;
				}
				case Event::Type::MISSED:
					++mKnown[hit];
					break;
				case Event::Type::PLAYER_HIT:
					playSound(0x35);
					mKnown[hit] = -1;				// Somebody should tell them again
					if (random(3) != 0)
						say(LANDED, getCount(LANDED), 80);
					break;
				case Event::Type::PLAYER_BLOCKED:	playSound(0x4c);	break;
				case Event::Type::PUNCH:			playSound(0x42);	break;
				case Event::Type::HIT:
					playSound(mMatch.isHurtHard() ? 0x6e : 0x49);
					if (mMatch.isHurtHard() && mLineTicks == 0)
						say(OUCHES, getCount(OUCHES), 70);
					break;
				case Event::Type::COUNTER:
					playSound(0x68);
					if (event.mValue == 0 && mMatch.getBoxer() == Boxer::GARLIC)
						say(SPOILED, getCount(SPOILED), 80);
					break;
				case Event::Type::GUARDED:			playSound(0x4c);	break;
				case Event::Type::SWAY:
					playSound(0x62);
					say(SWAYS, getCount(SWAYS), 60);
					break;
				case Event::Type::RING:				playSound(0x33);	break;
				case Event::Type::RING_PUNCH:		playSound(0x43);	break;
				case Event::Type::NO_RING:			playSound(0xb2);	break;
				case Event::Type::BALL_BACK:
					playSound(0x7b);
					say(BALLS, getCount(BALLS), 80);
					break;
				case Event::Type::LAND:				playSound(0x5f);	break;
				case Event::Type::LAUGH:
					playSound(0x8a);
					say(LAUGHS, getCount(LAUGHS), 64);
					break;
				case Event::Type::EAT:
					playSound(0x4a);
					say(SNACKS, getCount(SNACKS), 60);
					mHint = "HE'S EATING! HIT HIS FACE: UP + PUNCH!";
					mHintTicks = 90;
					break;
				case Event::Type::HEALED:
					playSound(0x84);
					say(HEALS, getCount(HEALS), 70);
					break;
				case Event::Type::DOWN:
					playSound(0x61);
					mHintTicks = 0;
					say(SLEEPS, getCount(SLEEPS), 150);
					break;
				case Event::Type::COUNT:			playSound(0x5b);	break;
				case Event::Type::UP:
					playSound(0x9f);
					say(UPS, getCount(UPS), 100);
					break;
				case Event::Type::PLAYER_DOWN:
					playSound(0x5f);
					mHintTicks = 0;
					say(KNOCKED, getCount(KNOCKED), 130);
					break;
				case Event::Type::PLAYER_UP:
					playSound(0x93);
					say(NOT_AGAIN, getCount(NOT_AGAIN), 80);
					break;
				case Event::Type::LAST_PUNCH:
					playSound(0x9f);
					mHintTicks = 0;
					say(LASTS, getCount(LASTS), 116);
					break;
				case Event::Type::ULTIMATE:
					playSound(0xb4);
					mHintTicks = 0;
					say(NOES, getCount(NOES), 105);
					break;
				case Event::Type::RAGE:
					playSound(0x53);
					say(RAGES, getCount(RAGES), 120);
					break;
				case Event::Type::STOMP:
					// His foot, and the bar that's being wound up
					playSound(0x5f);
					playSound(0xab);
					break;
				case Event::Type::TELL:				playSound(0x5b);	break;
				case Event::Type::PUNISH:
					playSound(0x53);
					say(PUNISHES, getCount(PUNISHES), 44);
					break;
				case Event::Type::EARLY:
					playSound(0x4c);
					say(EARLIES, getCount(EARLIES), 40);
					break;
				case Event::Type::FULL:
					playSound(0xb6);
					break;
				case Event::Type::PASSED:
					playSound((event.mValue == NUM_ULTIMATE) ? 0x68 : 0x33);
					if (event.mValue == NUM_ULTIMATE)
						say(EMPTIES, getCount(EMPTIES), 80);
					break;
				case Event::Type::AGAIN:
					playSound(0xb2);
					say(AGAINS, getCount(AGAINS), 50);
					break;
				case Event::Type::VOLLEY:
					playSound(0xb1);
					say(VOLLEYS, getCount(VOLLEYS), 50);
					break;
				case Event::Type::PUSH:				playSound(0x49);	break;
				case Event::Type::KNOCKOUT:
					playSound(0xb4);
					setMusic(false);
					say(GONES, getCount(GONES), 110);
					break;
				case Event::Type::SAVED:
					playSound(0x63);
					say(BELLS, getCount(BELLS), 150);
					break;
				case Event::Type::WON:
				case Event::Type::LOST:
					if (event.mType == Event::Type::WON)
						AudioOut::instance().playAudioDirect(0x29, mIsPrank ? AudioOut::SoundRegType::MUSIC : AudioOut::SoundRegType::SOUND, mIsPrank ? (AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC) : AudioOut::CONTEXT_SOUND);
					else
						say(WINS, getCount(WINS), 200);
					break;
				default:
					break;
			}
		}

		Buttons Show::readButtons()
		{
			Buttons buttons;
			buttons.mLeft = (mHeld & KEY_IS_LEFT) != 0;
			buttons.mRight = (mHeld & KEY_IS_RIGHT) != 0;
			buttons.mUp = (mHeld & KEY_IS_UP) != 0;
			buttons.mDown = (mHeld & KEY_IS_DOWN) != 0;
			buttons.mBlock = (mHeld & KEY_IS_SHOULDER) != 0;
			buttons.mPunchRight = (mPressed & KEY_IS_A) != 0;
			buttons.mPunchLeft = (mPressed & (KEY_IS_B | KEY_IS_Y)) != 0;
			buttons.mRingPunch = (mPressed & KEY_IS_X) != 0;
			return buttons;
		}

		void Show::step()
		{
			if (!mRing->wantsStop())
			{
				const Phase before = mMatch.getPhase();
				mEvents.clear();
				mMatch.step(readButtons(), mEvents);
				mPressed = 0;
				for (const Event& event : mEvents)
					onEvent(event);
				const Phase phase = mMatch.getPhase();
				if (phase != before && phase == Phase::ROUND)
				{
					const char* const* mood = MOODS[(int)mMatch.getFavorite()];
					if (nullptr != mood[0] && random(4) != 0)
						say(mood, 2, 120);
					else
						say(ROUNDS[clamp(mMatch.getRound(), 0, 2)], 3, 110);
				}
				if (mMatch.isLastBall() && mMatch.getBoxer() == Boxer::WIND)
				{
					const int ticks = mMatch.getBoxerTicks();
					const bool isFirst = (mMatch.getBoxerLength() > 100);
					if (isFirst && ticks == 16)
						playSound(0xb6);			// Up he goes
					else if (isFirst && ticks >= 98 && ticks < 170 && (ticks - 98) % 11 == 0)
						playSound(0xab);			// It grows
					else if (mMatch.getBoxerLength() - ticks == mMatch.getFlight())
						playSound(0x51);			// It falls
				}
				if (phase == Phase::ULTIMATE)
				{
					// Winding himself up, and off he goes
					const int ticks = mMatch.getPhaseTicks();
					if (ticks >= 56 && ticks < 110 && (ticks - 56) % 9 == 0)
						playSound(0xab);
					else if (ticks == 110)
						playSound(0x9f);
				}
				if (Ring::isIntro(mMatch))
				{
					const int sound = Ring::getIntroSound(mMatch.getPhaseTicks());
					if (sound != 0)
						playSound((uint8)sound);
					if (mMatch.getPhaseTicks() == INTRO_TICKS - 1)
						onIntroSeen();
				}
				else if (phase == Phase::ENTRANCE && mMatch.getPhaseTicks() == 78)
				{
					playSound(0x5f);
					if (random(2) != 0)
						say(WHOS[clamp(mCharacter, 0, 2)], 2, 110);
					else
						say(HELLOS, getCount(HELLOS), 100);
				}
				else if (phase == Phase::ENTRANCE && mMatch.getPhaseTicks() == 51)
					playSound(0x61);
			}
			mRing->step(mMatch);
			mLineTicks = std::max(mLineTicks - 1, 0);
			mHintTicks = std::max(mHintTicks - 1, 0);

			const Phase phase = mMatch.getPhase();
			if (phase == Phase::WON || phase == Phase::LOST || phase == Phase::BELL)
			{
				if (!mIsOver)
				{
					mIsOver = true;
					mOverTicks = 0;
					if (!mIsPrank)
					{
						mIsFirstWin = (phase == Phase::WON && getRecord().mWins == 0);
						mWasPaid = onOver(mMatch, mIsBest);
					}
				}
				++mOverTicks;
			}
		}

		bool Show::updateFrame()
		{
			if (mIsSongOn)
				setMusic(true);						// The game has other ideas now and then
			mPauseTicks = std::max(mPauseTicks - 1, 0);
			if (nullptr == mRing)
				return false;
			if (!mIsReady)
			{
				for (int k = 0; k < 2; ++k)
				{
					if (!mRing->prepare())
						mIsReady = true;
				}
				if (mIsReady)
					setMusic(true);
				return true;
			}

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const uint16_t now = (keys.Left.isPressed() ? KEY_IS_LEFT : 0) | (keys.Right.isPressed() ? KEY_IS_RIGHT : 0) | (keys.Up.isPressed() ? KEY_IS_UP : 0) | (keys.Down.isPressed() ? KEY_IS_DOWN : 0)
				| (keys.A.isPressed() ? KEY_IS_A : 0) | (keys.B.isPressed() ? KEY_IS_B : 0) | (keys.X.isPressed() ? KEY_IS_X : 0) | (keys.Y.isPressed() ? KEY_IS_Y : 0)
				| ((keys.L.isPressed() || keys.R.isPressed()) ? KEY_IS_SHOULDER : 0) | (keys.Start.isPressed() ? KEY_IS_START : 0) | (keys.Back.isPressed() ? KEY_IS_BACK : 0);
			const uint16_t pressed = now & ~mHeld;
			mPressed = (mPressed | pressed) & (KEY_IS_A | KEY_IS_B | KEY_IS_X | KEY_IS_Y);
			mHeld = now;
			++mClock;
			mIsDirty = true;

			if (mIsPrank)
			{
				if (pressed & KEY_IS_START)
					refusePause();
				step();
				return !mIsOver || mOverTicks < 170;
			}
			if (mIsPaused)
			{
				if (pressed & (KEY_IS_START | KEY_IS_A))
				{
					mIsPaused = false;
					mPressed = 0;
					playSound(0x5b);
				}
				else if (pressed & (KEY_IS_B | KEY_IS_BACK))
				{
					playSound(0xad);
					return false;
				}
				return true;
			}
			if (mIsOver && mOverTicks > 70)
			{
				if (pressed & (KEY_IS_START | KEY_IS_A))
				{
					// The round that went wrong, or all of it again
					playSound(0x63);
					startMatch((mMatch.getPhase() == Phase::LOST) ? mMatch.getRound() : 0);
					setMusic(true);
					return true;
				}
				if (pressed & (KEY_IS_B | KEY_IS_BACK))
				{
					playSound(0xad);
					return false;
				}
			}
			else if (Ring::isIntro(mMatch))
			{
				if (mMatch.canSkip())
				{
					if (pressed & (KEY_IS_START | KEY_IS_BACK | KEY_IS_B))
						mPressed |= KEY_IS_A;			// Whatever it is, they want to get on with it
				}
				else if (pressed & (KEY_IS_START | KEY_IS_BACK | KEY_IS_A | KEY_IS_B | KEY_IS_X | KEY_IS_Y))
				{
					mRing->askForPatience();
					playSound(0xb2);
				}
			}
			else if (!mIsOver && (pressed & (KEY_IS_START | KEY_IS_BACK)))
			{
				playSound(0x5b);
				mIsPaused = true;
				return true;
			}
			step();
			return true;
		}

		bool Show::update(float timeElapsed)
		{
			mTicksLeft = std::min(mTicksLeft + timeElapsed * 60.0f, 4.0f);
			while (mTicksLeft >= 0.5f)
			{
				mTicksLeft -= 1.0f;
				if (!updateFrame())
					return false;
			}
			return true;
		}


		void Show::drawText(int x, int y, const char* text, uint32_t color, int align)
		{
			const int width = pixelfont::getWidth(text);
			pixelfont::draw(reinterpret_cast<uint32_t*>(mTexture.accessBitmap().getData()), Ring::WIDTH, Ring::HEIGHT, (align < 0) ? x : (align == 0) ? (x - width / 2) : (x - width), y, text, color, BLACK);
		}

		void Show::drawPanel(int x, int y, int width, int height)
		{
			uint32_t* pixels = reinterpret_cast<uint32_t*>(mTexture.accessBitmap().getData());
			for (int py = std::max(y, 0); py < std::min(y + height, Ring::HEIGHT); ++py)
			{
				for (int px = std::max(x, 0); px < std::min(x + width, Ring::WIDTH); ++px)
				{
					uint32_t& pixel = pixels[py * Ring::WIDTH + px];
					const int edge = std::min(std::min(px - x, x + width - 1 - px), std::min(py - y, y + height - 1 - py));
					if (edge == 0 || edge == 3)
						pixel = BLACK;
					else if (edge < 3)
						pixel = (edge == 1) ? 0xff66eeff : 0xff0088ee;
					else
						pixel = (((pixel >> 2) & 0x3f3f3f) + 0x330011) | 0xff000000u;
				}
			}
		}

		void Show::drawControls(bool isLarge)
		{
			static const char* const LEFT[3] = { "<  > DODGE", "DOWN: DUCK", "HOLD L/R: BLOCK" };
			static const char* const RIGHT[3] = { "A / Y: PUNCH", "UP + PUNCH: HIGH", "X: RING PUNCH" };
			const int y = isLarge ? 98 : 198;
			for (int k = 0; k < 3; ++k)
			{
				drawText(isLarge ? 92 : 8, y + k * 12, LEFT[k], WHITE, -1);
				drawText(isLarge ? 308 : 392, y + k * 12, RIGHT[k], WHITE, 1);
			}
		}

		void Show::drawTexts()
		{
			const Phase phase = mMatch.getPhase();
			const bool isNew = (mIsPrank || getRecord().mWins == 0);
			if (isNew && !mIsPaused && ((phase == Phase::ENTRANCE && mMatch.isShort() && mMatch.getPhaseTicks() > 70) || (phase == Phase::ROUND && mMatch.getRound() == mMatch.getFirstRound())))
				drawControls(false);
			if (mLineTicks > 0)
				drawText(200 + ((mLineTicks / 3) & 1), 25, mLine.c_str(), YELLOW, 0);
			else if (mHintTicks > 0 && phase == Phase::FIGHT && nullptr != mHint)
				drawText(200, 25, mHint, CYAN, 0);
			else if (mIsPrank && phase == Phase::ENTRANCE)
				drawText(200, 25, ("THANKS TO " + mFrom).c_str(), WHITE, 0);

			if (mIsPaused)
			{
				drawPanel(76, 62, 248, 116);
				drawText(200, 74, "TIME OUT", YELLOW, 0);
				drawControls(true);
				drawText(200, 138, "HIT HIM WHEN IT GOES PING: THAT'S A RING!", CYAN, 0);
				drawText(200, 158, "A: GO ON      B: LEAVE", WHITE, 0);
				return;
			}
			if (!mIsOver || mIsPrank || mOverTicks < 50)
				return;
			if (phase == Phase::LOST)
			{
				drawPanel(96, 118, 208, 46);
				drawText(200, 129, *String(0, "A: FIGHT ROUND %d AGAIN", mMatch.getRound() + 1), WHITE, 0);
				drawText(200, 145, "B: LEAVE", GREY, 0);
				return;
			}
			const bool isWhole = (mMatch.getFirstRound() == 0);
			drawPanel(66, 102, 268, 96);
			int y = 112;
			drawText(200, y, "WORLD CHAMPION OF EVERYTHING!", YELLOW, 0);
			y += 15;
			drawText(200, y, ((isWhole ? "TIME " : "LAST ROUNDS ") + getTime(mMatch.getTicks()) + (mIsBest ? "  NEW BEST!" : (getRecord().mBestTicks > 0) ? ("   BEST " + getTime(getRecord().mBestTicks)) : "")).c_str(), mIsBest ? GREEN : WHITE, 0);
			y += 12;
			drawText(200, y, *String(0, (mMatch.getHitsTaken() == 0) ? "NOT HIT ONCE! HOW?!" : (mMatch.getHitsTaken() == 1) ? "HIT ONLY ONCE" : "HIT %d TIMES", mMatch.getHitsTaken()), (mMatch.getHitsTaken() == 0) ? GREEN : WHITE, 0);
			y += 12;
			if (mIsFirstWin)
			{
				drawText(200, y, "NEW PRANK IN THE SONIC GEAR: TITLE MATCH!", GREEN, 0);
				if (mWasPaid)
					y += 12;
			}
			if (mWasPaid)
				drawText(200, y, "+1 ROBOTNIK VOUCHER!", GREEN, 0);
			y += 15;
			drawText(200, y, "A: REMATCH      B: LEAVE", ((mClock / 20) & 1) ? WHITE : GREY, 0);
		}

		void Show::render(Drawer& drawer, const Recti& rect, float alpha)
		{
			if (mIsReady && mIsDirty && nullptr != mRing)
			{
				mIsDirty = false;
				mRing->paint(mMatch, reinterpret_cast<uint32_t*>(mTexture.accessBitmap().getData()));
				drawTexts();
				mTexture.bitmapUpdated();
			}
			drawer.drawRect(rect, mTexture, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
