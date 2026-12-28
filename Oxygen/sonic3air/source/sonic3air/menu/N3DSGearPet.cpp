/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: where the pet lives (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearPet.h"
#include "sonic3air/menu/N3DSGearFaces.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <3ds.h>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using gearsounds::Sound;
			using pet::Care;

			const int GROUND = 51;
			const float GRAVITY = 0.9f;
			const float FLYING_HEIGHT = 15.0f;
			const int BORED_AFTER = 45 * 15;		// Then it takes a nap
			const int TIRED_AFTER = 15 * 15;		// At night it's quicker

			// A nice flat place in each zone
			struct Home
			{
				uint8 mAct;
				int16 mX;
				int16 mY;
				int16 mBackgroundX;
				int16 mBackgroundY;
			};
			const Home HOMES[badniks::NUM_ZONES] =
			{
				{ 0, 10586, 1085, 40, 290 }, { 0, 11874,  589, 40, 160 }, { 1, 14547, 1357, 40, 360 }, { 0, 10131, 1165, 60, 310 },
				{ 0, 15652,  589, 40, 160 }, { 0, 14372, 1741, 40, 430 }, { 0,  5395,  205, 60,  70 }, { 0, 17158, 1933, 40, 300 },
				{ 0,  3662,  269, 40,  55 }, { 1,  7731,  141, 40,  23 }, { 0,  5122,  973, 40, 231 }, { 0,  5988,  909, 40, 160 }
			};

			void playGameSound(uint8 sound)
			{
				AudioOut::instance().playAudioDirect(sound, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);
			}
		}


		int PetRoom::random(int range)
		{
			mRandom = mRandom * 1664525u + 1013904223u;
			return (int)((mRandom >> 12) % (uint32)range);
		}

		std::string PetRoom::getName() const
		{
			return badniks::getInfo(std::max(mPet.mPicture.getLook().mKind, 0)).mName;
		}

		void PetRoom::say(const std::string& line, int ticks)
		{
			mLine = line;
			mLineTicks = ticks;
		}

		void PetRoom::open()
		{
			mRandom ^= (uint32)svcGetSystemTick();
			mPet = Buddy();
			mVisitor = Buddy();
			mVisitorId = 0;
			mParticles.clear();
			mTreat = Treat();
			mTick = mSinceTouch = mStrokes = mPlayed = mWonder = 0;
			mIsPetting = mWasTouched = false;
			const int hour = profile::getLocalTime().mHour;
			mIsNight = (hour >= 22 || hour < 7);
			changeLook();
			const int days = pet::getDaysAway();
			if (days >= 2)
				say(getName() + " missed you! " + std::to_string(days) + " whole days!", 90);
			else
				say(mIsNight ? (getName() + " was about to go to bed.") : (getName() + " is happy to see you!"));
			mPet.mGoal = 77.0f;
			setState(mPet, State::HOP);
		}

		void PetRoom::release()
		{
			mPet.mPicture.release();
			mVisitor.mPicture.release();
			mBackground = std::vector<uint32>();
			mPixels = std::vector<uint32>();
			mKind = -1;
		}

		void PetRoom::changeLook()
		{
			mPet.mPicture.set(pet::get().getLook());
		}

		bool PetRoom::prepare()
		{
			if (mPet.mPicture.prepare() || mVisitor.mPicture.prepare())
				return true;
			const int kind = mPet.mPicture.getLook().mKind;
			if (kind < 0 || mKind == kind)
				return false;
			const int zone = clamp((int)badniks::getInfo(kind).mZone, 0, badniks::NUM_ZONES - 1);
			const bool same = (mKind >= 0 && badniks::getInfo(mKind).mZone == zone);
			mKind = kind;
			if (same)
				return false;
			const Home& home = HOMES[zone];
			romsprites::LevelView view;
			view.mZone = (uint8)zone;
			view.mAct = home.mAct;
			view.mBackgroundX = home.mBackgroundX;
			view.mBackgroundY = home.mBackgroundY;
			view.mHasForeground = true;
			view.mForegroundX = home.mX;
			view.mForegroundY = home.mY;
			const uint64 startTicks = svcGetSystemTick();
			Bitmap bitmap;
			mBackground.assign(WIDTH * HEIGHT, rgb(0x182030));
			if (romsprites::drawLevel(view, WIDTH, HEIGHT, bitmap))
			{
				for (int k = 0; k < WIDTH * HEIGHT; ++k)
					mBackground[k] = mIsNight ? mix(bitmap.getData()[k], rgb(0x080830), 130) : bitmap.getData()[k];
				RMX_LOG_INFO("Pet: " << badniks::getInfo(kind).mName << "'s home drawn from the ROM in " << (uint32)((svcGetSystemTick() - startTicks) * 1000 / SYSCLOCK_ARM11) << " ms");
			}
			else
			{
				RMX_LOG_INFO("Pet: could not draw its home from the ROM");
			}
			return true;
		}

		void PetRoom::setVisitor(uint64 id, const std::string& name, const pet::Look& look)
		{
			if (id == 0 || !look.isValid())
			{
				if (mVisitorId != 0)
					say("Bye, " + std::string(badniks::getInfo(std::max(mVisitor.mPicture.getLook().mKind, 0)).mName) + "! Come back soon!");
				mVisitorId = 0;
				return;
			}
			if (mVisitorId == id)
			{
				if (mVisitor.mPicture.getLook() != look)
					mVisitor.mPicture.set(look);
				return;
			}
			mVisitorId = id;
			mVisitorName = name;
			mVisitor = Buddy();
			mVisitor.mPicture.set(look);
			mVisitor.mX = (float)WIDTH + 24.0f;
			mVisitor.mGoal = 118.0f;
			setState(mVisitor, State::WALK);
			if (mPet.mState == State::SLEEP)
				setState(mPet, State::HOP);
			mSinceTouch = 0;
			gearsounds::play(Sound::FRIEND);
			say(name + "'s " + badniks::getInfo(look.mKind).mName + " came to play!", 90);
			if (pet::visit(id))
				addHearts(mPet, 3);
		}

		void PetRoom::setState(Buddy& buddy, State state)
		{
			buddy.mState = state;
			buddy.mTicks = 0;
			if (state == State::STAY)
				buddy.mWait = 15 + random(40);
			if ((state == State::HOP || state == State::TRICK) && buddy.mHeight < 1.0f)
				buddy.mSpeed = (state == State::TRICK) ? 6.2f : 4.0f;
		}

		void PetRoom::addParticle(PetThing thing, float x, float y, float speedX, float speedY, int life)
		{
			if (mParticles.size() >= 24)
				return;
			Particle particle;
			particle.mThing = thing;
			particle.mX = x;
			particle.mY = y;
			particle.mSpeedX = speedX;
			particle.mSpeedY = speedY;
			particle.mLife = life;
			mParticles.push_back(particle);
		}

		void PetRoom::addHearts(const Buddy& buddy, int count)
		{
			for (int k = 0; k < count; ++k)
				addParticle((k % 2) ? PetThing::HEART_SMALL : PetThing::HEART, buddy.mX + (float)(random(17) - 8), std::max((float)getBox(buddy).y + 4.0f, 20.0f), (float)(random(11) - 5) * 0.1f, -0.7f - (float)random(6) * 0.1f, 18 + random(8));
		}

		int PetRoom::getGround(const Buddy& buddy) const
		{
			// The tall ones stand a bit further in front, that's room for their hats
			const int height = buddy.mPicture.isReady() ? (buddy.mPicture.getBodySize().y + ((buddy.mPicture.getLook().mHat != pet::Hat::NONE) ? 8 : 0)) : 0;
			return GROUND + clamp(height - GROUND, 0, HEIGHT - 2 - GROUND);
		}

		float PetRoom::getMiddle(const Buddy& buddy) const
		{
			// Where its origin is: its feet are on the ground
			return (float)(getGround(buddy) - buddy.mPicture.getBottom()) - buddy.mHeight;
		}

		Recti PetRoom::getBox(const Buddy& buddy) const
		{
			const Vec2i size = buddy.mPicture.isReady() ? buddy.mPicture.getBodySize() : Vec2i(24, 24);
			const int bottom = getGround(buddy) - roundToInt(buddy.mHeight);
			return Recti(roundToInt(buddy.mX) - size.x / 2, bottom - size.y, size.x, size.y);
		}

		bool PetRoom::walk(Buddy& buddy, float goal, float speed)
		{
			const float difference = goal - buddy.mX;
			if (std::fabs(difference) <= speed)
			{
				buddy.mX = goal;
				return true;
			}
			buddy.mToRight = (difference > 0.0f);
			buddy.mX += (difference > 0.0f) ? speed : -speed;
			return false;
		}

		void PetRoom::moveBuddy(Buddy& buddy, bool isVisitor)
		{
			++buddy.mTicks;
			const bool flies = pet::canFly(buddy.mPicture.getLook().mKind);
			const bool wantsDown = (buddy.mState == State::SLEEP || buddy.mState == State::EAT);
			if (flies)
			{
				const float height = wantsDown ? 0.0f : (FLYING_HEIGHT + std::sin((float)(mTick + (isVisitor ? 9 : 0)) * 0.28f) * 2.5f + ((buddy.mState == State::HOP) ? std::fabs(std::sin((float)buddy.mTicks * 0.5f)) * 7.0f : 0.0f));
				buddy.mHeight += clamp((height - buddy.mHeight) * 0.3f, -3.0f, 3.0f);
			}
			else if (buddy.mHeight > 0.0f || buddy.mSpeed > 0.0f)
			{
				buddy.mHeight += buddy.mSpeed;
				buddy.mSpeed -= GRAVITY;
				if (buddy.mHeight <= 0.0f)
				{
					buddy.mHeight = 0.0f;
					buddy.mSpeed = 0.0f;
				}
			}

			const float speed = flies ? 1.6f : 1.2f;
			switch (buddy.mState)
			{
				case State::STAY:
				{
					if (buddy.mTicks < buddy.mWait)
						break;
					const int choice = random(10);
					if (choice < 6)
					{
						const int margin = std::max(buddy.mPicture.getBodySize().x / 2 + 2, 14);
						// With company, each stays more or less on one side
						const int left = isVisitor ? 84 : margin;
						const int right = (!isVisitor && mVisitorId != 0) ? 70 : (WIDTH - margin);
						buddy.mGoal = (float)(left + random(std::max(right - left, 1)));
						setState(buddy, State::WALK);
					}
					else if (choice < 8)
					{
						setState(buddy, State::HOP);
					}
					else if (choice == 8 && buddy.mPicture.getLook().mLevel >= pet::LEVEL_KNOWS_TRICK)
					{
						setState(buddy, State::TRICK);
					}
					else
					{
						buddy.mToRight = !buddy.mToRight;		// What was that?
						setState(buddy, State::STAY);
					}
					break;
				}
				case State::WALK:
					if (walk(buddy, buddy.mGoal, speed))
						setState(buddy, State::STAY);
					break;
				case State::HOP:
					if (!flies && buddy.mHeight <= 0.0f && buddy.mTicks > 2)
					{
						if (buddy.mTicks < 14)
							buddy.mSpeed = 3.4f;
						else
							setState(buddy, State::STAY);
					}
					else if (flies && buddy.mTicks > 18)
					{
						setState(buddy, State::STAY);
					}
					break;
				case State::TRICK:
					if (buddy.mTicks == 6)
						addParticle(PetThing::STAR, buddy.mX, getMiddle(buddy) - 8.0f, 1.2f, -0.6f, 12);
					if (buddy.mTicks > 13)
						setState(buddy, State::STAY);
					break;
				default:
					break;
			}
		}

		void PetRoom::onCare(Care care)
		{
			const int before = pet::get().getLook().mLevel;
			pet::care(care);
			const int level = pet::get().getLook().mLevel;
			if (level <= before)
				return;
			static const char* const NEWS[pet::MAX_LEVEL + 1] = { "", "", " finds rings for you now! And look, a party hat!", " learned a trick, and bops badniks in acts! It gets a flower.",
																  " saves your lost rings, and brings you air under water! With a top hat.", " is your BEST FRIEND now! A crown, a shield for you, and RAINBOW colors! " };
			RMX_LOG_INFO("Pet: " << getName() << " is level " << level << " now");
			say("LEVEL " + std::to_string(level) + "! " + getName() + NEWS[level] + pet::takeReward(), (level == pet::MAX_LEVEL) ? 260 : 170);
			changeLook();
			addHearts(mPet, 8);
			for (int k = 0; k < 6; ++k)
				addParticle(PetThing::STAR, mPet.mX, getMiddle(mPet), std::cos((float)k * 1.047f) * 2.2f, std::sin((float)k * 1.047f) * 2.2f, 14);
			gearsounds::play(Sound::CATCH);
			notificationlight::pulse(notificationlight::Color::PINK);
			setState(mPet, (level >= pet::LEVEL_KNOWS_TRICK) ? State::TRICK : State::HOP);
		}

		void PetRoom::tellSkills()
		{
			const pet::Look& look = mPet.mPicture.getLook();
			const int friends = pet::get().countBestFriends();
			mSkillLine = (mSkillLine + 1) % 3;
			if (mSkillLine == 0)
				say("Best friends: " + std::to_string(friends) + " of " + std::to_string(badniks::NUM_BADNIKS) + "! Each one brings a voucher, every tenth a bonus box.", 130);
			else if (mSkillLine == 1)
				say("Level " + std::to_string(look.mLevel) + ": it " + pet::getSkill(look.mLevel) + ".", 90);
			else if (look.mLevel < pet::MAX_LEVEL)
				say("At level " + std::to_string(look.mLevel + 1) + ", it " + pet::getSkill(look.mLevel + 1) + ".", 90);
			else
				say("It can do everything a badnik can do. Now make friends with the others!", 100);
		}

		bool PetRoom::feed()
		{
			if (mTreat.mActive || mPet.mState == State::EAT)
				return false;
			if (pet::getMealsLeft() <= 0)
			{
				say(getName() + " is full! Three meals a day are enough.");
				setState(mPet, State::HOP);
				return false;
			}
			mTreat = Treat();
			mTreat.mActive = true;
			mTreat.mIsMeal = true;
			mTreat.mX = clamp(mPet.mX + ((mPet.mX < (float)WIDTH * 0.5f) ? 34.0f : -34.0f), 12.0f, (float)WIDTH - 12.0f);
			mTreat.mY = -6.0f;
			mSinceTouch = 0;
			if (mPet.mState == State::SLEEP)
				setState(mPet, State::STAY);
			say("Lunch! Rings, of course. What else?");
			return true;
		}

		void PetRoom::stepTreat()
		{
			if (!mTreat.mActive)
				return;
			++mTreat.mTicks;
			mTreat.mSpeedY += GRAVITY * 0.7f;
			mTreat.mX += mTreat.mSpeedX;
			mTreat.mY += mTreat.mSpeedY;
			if (mTreat.mX < 6.0f || mTreat.mX > (float)WIDTH - 6.0f)
			{
				mTreat.mSpeedX = -mTreat.mSpeedX;
				mTreat.mX = clamp(mTreat.mX, 6.0f, (float)WIDTH - 6.0f);
			}
			if (mTreat.mY > (float)GROUND - 5.0f)
			{
				mTreat.mY = (float)GROUND - 5.0f;
				mTreat.mSpeedY = (mTreat.mSpeedY > 1.8f) ? (-mTreat.mSpeedY * 0.62f) : 0.0f;
				mTreat.mSpeedX *= 0.75f;
			}

			// The pet runs after it
			if (mPet.mState == State::PETTED || mPet.mState == State::EAT)
				return;
			if (mPet.mState != State::WALK)
				setState(mPet, State::WALK);
			mPet.mGoal = clamp(mTreat.mX, 8.0f, (float)WIDTH - 8.0f);
			walk(mPet, mPet.mGoal, 1.4f);			// On top of its usual pace
			const Recti box = getBox(mPet);
			if (mTreat.mTicks < 7 || std::fabs(mTreat.mX - mPet.mX) > (float)(box.width / 2 + 3) || mTreat.mY < (float)box.y - 6.0f)
				return;
			if (pet::canFly(mPet.mPicture.getLook().mKind) && mTreat.mIsMeal && mTreat.mSpeedY != 0.0f)
				return;
			mTreat.mActive = false;
			if (mTreat.mIsMeal)
			{
				setState(mPet, State::EAT);
				return;
			}
			playGameSound(0x33);
			++mPlayed;
			setState(mPet, State::HOP);
			addHearts(mPet, 1);
			static const char* const LINES[5] = { "Got it! Again! Again!", "What a catch! Throw another one!", "It could do this all day.", "Hey, no fair! That one was high!", "Good badnik! GOOD badnik!" };
			say(LINES[mPlayed % 5]);
			onCare(Care::GAME);
		}

		void PetRoom::stepPet(bool touched, const Vec2i& finger)
		{
			const Recti box = getBox(mPet);
			const Recti reach(box.x - 5, box.y - 6, box.width + 10, box.height + 10);
			const bool began = touched && !mWasTouched;
			if (began)
			{
				mSinceTouch = 0;
				mLastFinger = finger;
				mIsPetting = reach.contains(finger);
				if (mPet.mState == State::SLEEP)
				{
					addParticle(PetThing::SURPRISE, mPet.mX, (float)box.y - 8.0f, 0.0f, -0.1f, 12);
					setState(mPet, State::HOP);
					say("Huh? Oh, it's you! Good morning!");
					gearsounds::play(Sound::SQUEAK);
				}
				else if (mIsPetting && mPet.mState != State::EAT)
				{
					setState(mPet, State::PETTED);
				}
				else if (!mIsPetting && !mTreat.mActive && mPet.mState != State::EAT)
				{
					// A ring to play with, from the finger
					mTreat = Treat();
					mTreat.mActive = true;
					mTreat.mX = (float)finger.x;
					mTreat.mY = (float)std::min(finger.y, GROUND - 8);
					mTreat.mSpeedX = (float)(random(21) - 10) * 0.12f;
					mTreat.mSpeedY = -3.0f;
					gearsounds::play(Sound::TAP);
				}
			}
			mWasTouched = touched;
			if (!touched)
				mIsPetting = false;

			if (mPet.mState == State::PETTED)
			{
				if (!mIsPetting)
				{
					setState(mPet, (mStroked > 0 || mPet.mTicks > 8) ? State::HOP : State::STAY);
					mStroked = 0;
				}
				else
				{
					mSinceTouch = 0;
					const Vec2i way = finger - mLastFinger;
					mLastFinger = finger;
					mStroked += std::min(std::abs(way.x) + std::abs(way.y), 14);
					if (mStroked >= 26)
					{
						mStroked -= 26;
						++mStrokes;
						addHearts(mPet, 1);
						if (mStrokes % 4 == 1)
						{
							gearsounds::play(Sound::SQUEAK_STEP);
							static const char* const LINES[6] = { "It likes that!", "Purr... or is that the motor?", "More! MORE!", "Right there, behind the antenna!", "Who's a good badnik? You are!", "Robotnik never did this." };
							say(LINES[mStrokes / 4 % 6]);
						}
						onCare(Care::STROKE);
					}
				}
			}
			else if (mPet.mState == State::EAT)
			{
				if (mPet.mTicks % 5 == 1 && mPet.mTicks < 26)
				{
					gearsounds::play(Sound::TAP);
					for (int k = 0; k < 2; ++k)
						addParticle(PetThing::STAR, mPet.mX + (mPet.mToRight ? 8.0f : -8.0f), (float)GROUND - 6.0f, (float)(random(21) - 10) * 0.13f, -1.2f, 7);
				}
				if (mPet.mTicks == 28)
				{
					static const char* const LINES[3] = { "Crunch, crunch... YUM! A bit of gold in it.", "Burp! Excuse it, please.", "All gone! It looks for more under the table." };
					say(LINES[(mTick / 7) % 3]);
					addHearts(mPet, 3);
					playGameSound(0x33);
					setState(mPet, State::HOP);
					onCare(Care::MEAL);
				}
			}
			else if (mPet.mState == State::SLEEP)
			{
				if (mPet.mTicks % 22 == 10)
					addParticle(PetThing::SLEEP, mPet.mX + (mPet.mToRight ? 9.0f : -9.0f), (float)box.y + 2.0f, 0.35f, -0.55f, 26);
			}
			else if (!mTreat.mActive && mVisitorId == 0 && ++mSinceTouch > (mIsNight ? TIRED_AFTER : BORED_AFTER))
			{
				setState(mPet, State::SLEEP);
				say("Shh... " + getName() + " fell asleep.", 90);
			}
		}

		void PetRoom::wonder(pet::Color color, bool isAgain)
		{
			// His own colors, and those of the paint that's on there
			static const char* const OWN[8] = { "Robotnik: It's %s ALREADY! That's how I BUILT it!", "Robotnik: %s on %s. Genius. I'd NEVER have thought of that.", "Robotnik: A whole bucket of %s for a %s badnik?!",
												"Robotnik: Congratulations! You painted it... the same.", "Robotnik: Did you even LOOK at it first?!", "Robotnik: Hoho! And I thought MY plans were pointless!",
												"Robotnik: I had it in %s first! Copycat!", "Robotnik: Shall we paint the sky blue next?!" };
			static const char* const AGAIN[8] = { "Robotnik: It HAS that color! It's still WET!", "Robotnik: Second coat? Good. The first one was sloppy.", "Robotnik: Who pays for all that paint?! Not me!", "Robotnik: Spot the difference! ...There is none!",
												  "Robotnik: One more layer and it won't fit in here!", "Robotnik: And they call ME mad!", "Robotnik: Tap, tap, tap. It won't get any more %s!", "Robotnik: ...I need a vacation. And a new wall." };
			std::string name = pet::getColorName(color);
			std::transform(name.begin(), name.end(), name.begin(), [](char ch) { return (char)std::tolower(ch); });
			std::string line = (color == pet::Color::NORMAL) ? ((mWonders % 2 == 0) ? "Robotnik: It's in MY colors already! They're perfect!" : "Robotnik: Still factory new. You're welcome!") : (isAgain ? AGAIN : OWN)[mWonders % 8];
			++mWonders;
			for (size_t position = line.find("%s"); position != std::string::npos; position = line.find("%s"))
			{
				line.replace(position, 2, name);
				if (position == 10)
					line[position] = (char)std::toupper(line[position]);
			}
			say(line, 75);
			mWonder = 1;
			mPaint = getPetSwatch(color);
			if (mPaint == 0)
				mPaint = rgb(0xc0c8d8);
			if (mPet.mState != State::SLEEP)
				setState(mPet, State::HOP);
			addParticle(PetThing::SURPRISE, mPet.mX, (float)getBox(mPet).y - 4.0f, 0.0f, -0.4f, 22);
		}

		void PetRoom::step(bool touched, const Vec2i& finger)
		{
			++mTick;
			if (mWonder > 0 && ++mWonder > 66)
				mWonder = 0;
			if (!mPet.mPicture.isReady())
				return;
			stepPet(touched, finger);
			stepTreat();
			moveBuddy(mPet, false);
			if (mVisitorId != 0)
			{
				moveBuddy(mVisitor, true);
				// Now and then they do something together
				if (mTick % 110 == 0 && mPet.mState <= State::WALK && !mTreat.mActive && mVisitor.mX < (float)WIDTH)
				{
					mPet.mToRight = (mVisitor.mX > mPet.mX);
					mVisitor.mToRight = !mPet.mToRight;
					const bool trick = (mPet.mPicture.getLook().mLevel >= pet::LEVEL_KNOWS_TRICK && mVisitor.mPicture.getLook().mLevel >= pet::LEVEL_KNOWS_TRICK && random(2) == 0);
					setState(mPet, trick ? State::TRICK : State::HOP);
					setState(mVisitor, trick ? State::TRICK : State::HOP);
					addHearts(mPet, 1);
					addHearts(mVisitor, 1);
				}
			}
			for (Particle& particle : mParticles)
			{
				++particle.mAge;
				particle.mX += particle.mSpeedX;
				particle.mY += particle.mSpeedY;
			}
			mParticles.erase(std::remove_if(mParticles.begin(), mParticles.end(), [](const Particle& particle) { return particle.mAge >= particle.mLife; }), mParticles.end());

			if (mLineTicks > 0 && --mLineTicks == 0)
			{
				if (mPet.mState == State::SLEEP)
					mLine = "Zzz... zzz... (Tap to wake it up.)";
				else if (mVisitorId != 0)
					mLine = getName() + " and " + mVisitorName + "'s " + badniks::getInfo(std::max(mVisitor.mPicture.getLook().mKind, 0)).mName + " get along just fine.";
				else
					mLine = "Stroke it with your finger, or tap next to it to throw a ring!";
			}
		}


		void PetRoom::blit(const Bitmap& bitmap, int left, int top, bool flip, int turned, int squash)
		{
			// Turned by quarters, or squashed by some rows (from the top)
			const int width = bitmap.getWidth();
			const int height = bitmap.getHeight();
			const bool sideways = (turned & 1) != 0;
			const int targetWidth = sideways ? height : width;
			const int targetHeight = (sideways ? width : height) - squash;
			if (sideways)
			{
				left += (width - height) / 2;
				top += (height - width) / 2;
			}
			top += squash;
			for (int y = std::max(-top, 0); y < std::min(targetHeight, HEIGHT - top); ++y)
			{
				uint32* target = &mPixels[(top + y) * WIDTH];
				const int fullY = (squash > 0) ? (y * (targetHeight + squash) / std::max(targetHeight, 1)) : y;
				for (int x = std::max(-left, 0); x < std::min(targetWidth, WIDTH - left); ++x)
				{
					int sourceX = x;
					int sourceY = fullY;
					switch (turned & 3)
					{
						case 1:  sourceX = fullY;  sourceY = height - 1 - x;  break;
						case 2:  sourceX = width - 1 - x;  sourceY = height - 1 - fullY;  break;
						case 3:  sourceX = width - 1 - fullY;  sourceY = x;  break;
						default: break;
					}
					if (flip)
						sourceX = width - 1 - sourceX;
					const uint32 pixel = bitmap.getPixel(sourceX, sourceY);
					if ((pixel >> 24) != 0)
						target[left + x] = pixel;
				}
			}
		}

		void PetRoom::drawBuddy(const Buddy& buddy)
		{
			if (!buddy.mPicture.isReady())
				return;
			const bool flies = pet::canFly(buddy.mPicture.getLook().mKind);
			const bool moving = (buddy.mState == State::WALK || buddy.mState == State::HOP);
			int frame = (buddy.mState == State::SLEEP) ? 0 : flies ? (mTick / 2) % 2 : moving ? (mTick / 3) % 2 : 0;

			// Its shadow
			const int middle = roundToInt(buddy.mX);
			const float radius = (float)buddy.mPicture.getBodySize().x * 0.42f * (1.0f - std::min(buddy.mHeight, 40.0f) * 0.012f);
			for (int y = -1; y <= 1; ++y)
			{
				const int reach = roundToInt(radius * ((y == 0) ? 1.0f : 0.8f));
				for (int x = std::max(middle - reach, 0); x <= std::min(middle + reach, WIDTH - 1); ++x)
				{
					uint32& pixel = mPixels[(getGround(buddy) + y) * WIDTH + x];
					pixel = mix(pixel, rgb(0x000010), 110);
				}
			}

			// A stretched neck doesn't fit below the ceiling, not even squashed a bit
			const int TOO_TALL = 6;
			const int ground = getGround(buddy);
			const auto getTooHigh = [&](int which)
			{
				const Bitmap& picture = buddy.mPicture.getFrame(which);
				int row = 0;
				for (bool found = false; row < picture.getHeight() && !found; row += found ? 0 : 1)
					for (int x = 0; x < picture.getWidth() && !found; ++x)
						found = ((picture.getPixel(x, row) >> 24) != 0);
				return std::max(buddy.mPicture.getOrigin(which).y - row - (ground - buddy.mPicture.getBottom()), 0);
			};
			if (frame != 0 && getTooHigh(frame) > TOO_TALL)
				frame = 0;
			const Bitmap& bitmap = buddy.mPicture.getFrame(frame);
			const Vec2i origin = buddy.mPicture.getOrigin(frame);
			int left = middle - (buddy.mToRight ? (bitmap.getWidth() - 1 - origin.x) : origin.x);
			int top = roundToInt(getMiddle(buddy)) - origin.y;
			int squash = 0;
			if (buddy.mState == State::PETTED)
				squash = 2 + ((mTick / 2) % 2);				// It leans into the hand
			else if (buddy.mState == State::EAT)
				squash = (mTick / 2) % 2 * 2;
			else if (buddy.mState == State::SLEEP)
				squash = 2 + ((mTick / 14) % 2);			// It breathes
			const int turned = (buddy.mState == State::TRICK && buddy.mTicks >= 2 && buddy.mTicks <= 11) ? ((buddy.mTicks - 2) / 2 % 4) : 0;
			if (turned == 0)
				squash += std::min(getTooHigh(frame), TOO_TALL);
			blit(bitmap, left, top, buddy.mToRight, buddy.mToRight ? turned : ((4 - turned) & 3), squash);
		}

		void PetRoom::drawWonder()
		{
			// The paint splashes, and runs down where it hit the ground
			if (mWonder < 24)
			{
				const Recti box = getBox(mPet);
				for (int k = 0; k < 18; ++k)
				{
					const float age = (float)mWonder - (float)(k % 3);
					if (age < 0.0f)
						continue;
					const float angle = (float)k * 2.4f;
					const int x = roundToInt(mPet.mX + std::cos(angle) * (4.0f + age * (1.2f + (float)(k % 4) * 0.4f)));
					const int y = roundToInt((float)(box.y + box.height / 2) + std::sin(angle) * 6.0f - age * 1.6f + age * age * 0.17f);
					const int size = (k % 3 == 0) ? 3 : 2;
					for (int row = 0; row < size; ++row)
					{
						for (int column = 0; column < size; ++column)
						{
							if (x + column >= 0 && x + column < WIDTH && y + row >= 0 && y + row < getGround(mPet) + 3)
								mPixels[(size_t)((y + row) * WIDTH + x + column)] = (row == 0) ? mix(mPaint, rgb(0xffffff), 90) : mPaint;
						}
					}
				}
			}

			// He comes up at the side where the pet isn't: first he can't believe it, then it's funny
			const SpriteFrame* frame = getRobotnik((mWonder < 30) ? Mood::SHOCKED : ((mWonder / 3) % 2 == 0) ? Mood::HAPPY : Mood::SLY);
			if (nullptr == frame)
				return;
			const int height = frame->mBitmap.getHeight();
			const int shown = std::min({ mWonder * 6, height, (67 - mWonder) * 6 });
			const int shake = (mWonder >= 10 && mWonder < 30) ? ((mWonder & 1) * 2 - 1) : 0;
			const int bob = (mWonder >= 30) ? (mWonder / 2) % 2 : 0;
			const int left = (mPet.mX < (float)(WIDTH / 2)) ? (WIDTH - frame->mBitmap.getWidth() - 4) : 4;
			blit(frame->mBitmap, left + shake, HEIGHT - shown + bob, false);
		}

		void PetRoom::draw(Canvas& canvas, int x0, int y0)
		{
			mPixels.resize(WIDTH * HEIGHT);
			if ((int)mBackground.size() == WIDTH * HEIGHT)
				mPixels = mBackground;
			else
				std::fill(mPixels.begin(), mPixels.end(), rgb(0x182030));
			if (mVisitorId != 0)
				drawBuddy(mVisitor);
			drawBuddy(mPet);
			if (mTreat.mActive)
			{
				const Bitmap& ring = getPetThing(PetThing::RING);
				blit(ring, roundToInt(mTreat.mX) - ring.getWidth() / 2, roundToInt(mTreat.mY) - ring.getHeight() / 2, false);
			}
			for (const Particle& particle : mParticles)
			{
				if (particle.mLife - particle.mAge < 5 && (particle.mAge & 1))
					continue;			// Blinking before it's gone
				const Bitmap& bitmap = getPetThing(particle.mThing);
				const float sway = (particle.mThing == PetThing::HEART || particle.mThing == PetThing::SLEEP) ? std::sin((float)particle.mAge * 0.4f) * 1.5f : 0.0f;
				blit(bitmap, roundToInt(particle.mX + sway) - bitmap.getWidth() / 2, roundToInt(particle.mY) - bitmap.getHeight() / 2, false);
			}
			if (mWonder > 0)
				drawWonder();

			for (int y = 0; y < HEIGHT; ++y)
			{
				const uint32* source = &mPixels[y * WIDTH];
				uint32* first = &canvas.access(x0, y0 + y * 2);
				uint32* second = &canvas.access(x0, y0 + y * 2 + 1);
				for (int x = 0; x < WIDTH; ++x)
				{
					first[x * 2] = first[x * 2 + 1] = source[x];
					second[x * 2] = second[x * 2 + 1] = source[x];
				}
			}
		}
	}
}

#endif
