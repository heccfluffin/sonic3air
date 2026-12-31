/*
*	Part of the unofficial New 3DS port of Sonic 3 A.I.R.
*
*	Hide and seek on Eggspionage's maps, an idea by heccfluffin: hide behind things or turn into one of them. Whoever gets found helps with the seeking.
*/

#if __has_include("oxygen/pch.h")
	#include "oxygen/pch.h"
#endif

#include "N3DSSpyGame.h"

#include <algorithm>
#include <cmath>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const float HIDE_REACH = 24.0f;
			const float TAG_REACH = 17.0f;
			const float SEARCH_REACH = 30.0f;
			const int SEARCH_TICKS = 46;
			const int WRONG_PAUSE = 60;
			const int FOUND_TICKS = 2 * TICKS;		// To get over it
			const int WHISTLE_PAUSE = 6 * TICKS;
			const uint32_t FORGOTTEN = 60 * TICKS;	// Then a CPU looks there again

			inline int getColumn(int room)	{ return room % getMap().mPerDeck; }
			inline int getDeckOf(int room)	{ return room / getMap().mPerDeck; }
		}

		int Game::getHuntTicks() const
		{
			// The more there are to find, and the more places there are, the longer it takes
			return hunt::HIDE_TICKS + (62 - 9 * mSetup.mSpies - std::max(getNumPlayers() - 8, 0) + 2 * getMap().getNumRooms() + 12 * getMap().getNumRooms() / getNumPlayers()) * TICKS;
		}

		int Game::getHuntTicksLeft() const
		{
			return std::max(getHuntTicks() - mPhaseTicks, 0);
		}

		int Game::countHidden() const
		{
			return (int)std::count_if(mPlayers.begin(), mPlayers.end(), [](const Player& player) { return !player.mSeeks; });
		}

		int Game::getHuntGoal() const
		{
			return (getNumPlayers() - mSetup.mSpies + 1) / 2;
		}

		int Game::countFound() const
		{
			return getNumPlayers() - mSetup.mSpies - countHidden();
		}

		void Game::startHunt()
		{
			// Whoever would have been a spy starts seeking
			for (Player& player : mPlayers)
			{
				player.mSeeks = player.mSoughtFirst = player.mIsSpy;
				player.mIsSpy = false;
				player.mJobs.clear();
			}
			mTricks.clear();
			mRobotnik = -1;
			mVisitTicks = 0;
			mHuntMinds.assign(mPlayers.size(), HuntMind());
			placeThings();
			for (HuntMind& mind : mHuntMinds)
			{
				mind.mSearched.assign(mThings.size(), 0);
				mind.mVisited.assign((size_t)getMap().getNumRooms(), 0);
				mind.mPause = (int)random(40);
			}
			mNextCall = hunt::HIDE_TICKS + hunt::CALL_EVERY;
		}

		bool Game::isFree(int room, int x, int distance, float space) const
		{
			const auto isClose = [&](int other, int reach)  { return std::abs(other - x) < (int)((float)reach * space); };
			// Nothing else there, and not on a steep slope
			const int deck = getDeckOf(room);
			if (x < getColumn(room) * ROOM_WIDTH + 34 || x > (getColumn(room) + 1) * ROOM_WIDTH - 34)
				return false;
			if (std::abs(getFloor(deck, (float)(x - 14)) - getFloor(deck, (float)(x + 14))) > ((space < 1.0f) ? 8 : 5))
				return false;
			for (const Shaft& shaft : getMap().mShafts)
			{
				if ((shaft.mDeck == deck && isClose(shaft.mSpringX, 38)) || (shaft.mDeck == deck + 1 && isClose(shaft.mTrapX, 40)))
					return false;
			}
			for (const Vent& vent : getMap().mVents)
			{
				if (vent.mRoom == room && isClose(vent.mX, 36))
					return false;
			}
			for (const Lever& lever : getMap().mLevers)
			{
				if (lever.mRoom == room && isClose(lever.mX, 30))
					return false;
			}
			for (const Station& station : getMap().mStations)
			{
				if (station.mRoom == room && isClose(station.mX, 32))
					return false;
			}
			for (const Ride& ride : getMap().mRides)
			{
				for (int k = 0; k < 2; ++k)
				{
					const Point end = ride.getEnd(k == 1);
					if (isClose(end.mX, 36) && std::abs(end.mY - getFloor(deck, (float)x)) < 60)
						return false;
				}
			}
			if (room == getMap().mHall && std::abs(getMap().mButtonX - 13 - x) < 70)
				return false;
			for (const Thing& thing : mThings)
			{
				if (thing.mRoom == room && std::abs(thing.mX - x) < distance)
					return false;
			}
			return true;
		}

		void Game::placeThings()
		{
			mThings.clear();
			for (int room = 0; room < getMap().getNumRooms(); ++room)
			{
				if (!getMap().hasRoom(room))
					continue;
				// Mostly the same ones in a room, so one more of them doesn't look strange
				const int kinds[2] = { (int)random(hunt::NUM_KINDS), (int)random(hunt::NUM_KINDS) };
				const int count = 4 + (int)random(2);
				for (int k = 0, tries = 0; k < count && tries < ((k < 2) ? 160 : 60); ++tries)
				{
					const int x = getColumn(room) * ROOM_WIDTH + 34 + (int)random(ROOM_WIDTH - 68);
					if (!isFree(room, x, (tries < 40) ? 48 : 42, (tries < 80) ? 1.0f : 0.7f))
						continue;
					Thing thing;
					thing.mRoom = room;
					thing.mX = x;
					thing.mKind = (uint8_t)kinds[random(3) == 0 ? 1 : 0];
					mThings.push_back(thing);
					++k;
				}
			}
		}

		int Game::getThingAt(int index, float reach) const
		{
			const Player& player = mPlayers[index];
			int best = -1;
			float nearest = reach;
			if (!player.mOnGround || player.mRide >= 0 || (int)player.mY != getFloor(player.getDeck(), player.mX))
				return -1;
			for (size_t k = 0; k < mThings.size(); ++k)
			{
				const float distance = std::fabs((float)mThings[k].mX - player.mX);
				if (mThings[k].mRoom / getMap().mPerDeck == player.getDeck() && distance < nearest)
				{
					best = (int)k;
					nearest = distance;
				}
			}
			return best;
		}

		int Game::getSomebodyBehind(int thing) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mBehind == thing)
					return k;
			}
			return -1;
		}

		int Game::getSearchTarget(int index) const
		{
			// The nearest thing, whether it's a real one or not
			const Player& player = mPlayers[index];
			int best = getThingAt(index, SEARCH_REACH);
			float nearest = (best >= 0) ? std::fabs((float)mThings[best].mX - player.mX) : SEARCH_REACH;
			if (!player.mOnGround)
				return -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (other.mSeeks || other.mDisguise == 0 || other.getDeck() != player.getDeck() || std::fabs(other.mX - player.mX) >= nearest || std::fabs(other.mY - player.mY) > 40.0f)
					continue;
				best = hunt::PLAYER + k;
				nearest = std::fabs(other.mX - player.mX);
			}
			return best;
		}

		float Game::getHeartbeat(int seeker, int& outWho) const
		{
			// Somebody's heart beats fast. 0 for nothing to be heard, 1 for right here
			outWho = -1;
			const Player& player = mPlayers[seeker];
			float loudest = 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (other.mSeeks || (other.mBehind < 0 && other.mDisguise == 0) || other.getDeck() != player.getDeck())
					continue;
				const float volume = 1.0f - std::fabs(other.mX - player.mX) / hunt::HEARING;
				if (volume > loudest)
				{
					loudest = volume;
					outWho = k;
				}
			}
			return loudest;
		}

		bool Game::canSeeInHunt(int from, int to) const
		{
			if (from == to)
				return true;
			const Player& player = mPlayers[from];
			const Player& other = mPlayers[to];
			if (player.mSeeks && mPhaseTicks < hunt::HIDE_TICKS)
				return false;						// No peeking!
			if (other.mBehind >= 0 && player.mSeeks)
				return false;
			return canSeePlace(from, other.mX, other.getDeck());
		}

		void Game::updateHunt(const Input* inputs)
		{
			if (mPhaseTicks == hunt::HIDE_TICKS)
				addEvent(Event::SEEK);
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Player& player = mPlayers[k];
				Input input = player.mIsHuman ? inputs[k] : player.mSeeks ? thinkAsSeeker(k) : thinkAsHider(k);
				player.mCooldown = std::max(player.mCooldown - 1, 0);
				if (player.mStunTicks > 0)
				{
					--player.mStunTicks;
					input = Input();
				}
				if (player.mSeeks && mPhaseTicks < hunt::HIDE_TICKS)
					input = Input();
				actInHunt(k, input);
				if (mPhase != Phase::PLAYING)
					return;
				if (player.mBehind < 0)
				{
					if (player.mDisguise != 0 && !player.mSeeks)
						input.mJump = false;		// Things don't jump. But they can go anywhere else, very slowly
					move(k, input);
					if (player.mRide >= 0)
						player.mDisguise = 0;
				}
			}
			mCalls.erase(std::remove_if(mCalls.begin(), mCalls.end(), [&](const Call& call) { return call.mTick + hunt::CALL_TICKS < mTick; }), mCalls.end());
			if (mPhaseTicks >= mNextCall)
			{
				// Nobody can hold their breath forever
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (!mPlayers[k].mSeeks)
						mCalls.push_back({ mPlayers[k].mX, mPlayers[k].getDeck(), mTick, k });
				}
				mNextCall += (getHuntTicksLeft() < 60 * TICKS) ? hunt::CALL_EVERY / 2 : hunt::CALL_EVERY;
				addEvent(Event::CALLS);
			}
			if (getHuntTicksLeft() <= 0)
			{
				mEnding = Ending::STILL_HIDDEN;
				setPhase(Phase::OVER);
				addEvent(Event::OVER);
			}
		}

		void Game::actInHunt(int index, const Input& input)
		{
			Player& player = mPlayers[index];
			if (!player.mSeeks)
			{
				if (player.mBehind >= 0)
				{
					if (input.mUse || input.mJump || input.mMove != 0)
					{
						player.mBehind = -1;
						player.mCooldown = 12;
						addEvent(Event::HIDES, index);
					}
				}
				else if (input.mUse && player.mCooldown == 0 && player.mRide < 0)
				{
					const int thing = getThingAt(index, HIDE_REACH);
					if (thing >= 0 && getSomebodyBehind(thing) < 0)
					{
						player.mBehind = (int8_t)thing;
						player.mDisguise = 0;
						player.mX = (float)mThings[thing].mX;
						player.mY = (float)getFloor(player.getDeck(), player.mX);
						player.mSpeedX = player.mSpeedY = 0.0f;
						player.mRolling = false;
						player.mCooldown = 12;
						addEvent(Event::HIDES, index);
					}
					else if (thing >= 0)
						addEvent(Event::OCCUPIED, index);
				}
				if (input.mSpecial && player.mBehind < 0 && player.mRide < 0 && player.mOnGround && player.mCooldown == 0)
				{
					if (player.mDisguise != 0)
						player.mDisguise = 0;
					else
					{
						const int thing = getThingAt(index, hunt::COPY_REACH);
						if (thing >= 0)
							player.mLastKind = mThings[thing].mKind;
						player.mDisguise = (uint8_t)(player.mLastKind + 1);
						player.mSpeedX = 0.0f;
					}
					player.mCooldown = 20;
					addEvent(Event::DISGUISED, index);
				}
				if ((input.mCapture || input.mOther) && player.mSkillTicks == 0 && mPhaseTicks > hunt::HIDE_TICKS)
				{
					// "You'll never find me!" Brings XP, and trouble
					player.mSkillTicks = WHISTLE_PAUSE;
					++player.mUses;
					mCalls.push_back({ player.mX, player.getDeck(), mTick, index });
					addEvent(Event::WHISTLE, index);
				}
				player.mSkillTicks = std::max(player.mSkillTicks - 1, 0);
				return;
			}

			if (mPhaseTicks < hunt::HIDE_TICKS || player.mStunTicks > 0)
				return;
			if (player.mSearchTicks > 0)
			{
				if (--player.mSearchTicks > 0)
					return;
				const int target = player.mSearches;
				const int who = (target >= hunt::PLAYER) ? (target - hunt::PLAYER) : getSomebodyBehind(target);
				// A thing that has walked away in the meantime isn't there anymore
				if (who >= 0 && !mPlayers[who].mSeeks && std::fabs(mPlayers[who].mX - player.mX) < SEARCH_REACH + 14.0f && mPlayers[who].getDeck() == player.getDeck())
				{
					find(who, index);
				}
				else
				{
					player.mCooldown = WRONG_PAUSE;
					addEvent(Event::EMPTY, index);
				}
				return;
			}
			if (player.mRide < 0)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Player& other = mPlayers[k];
					if (!other.mSeeks && other.mBehind < 0 && other.mDisguise == 0 && other.mRide < 0 && std::fabs(other.mX - player.mX) < TAG_REACH && std::fabs(other.mY - player.mY) < 34.0f)
					{
						find(k, index);
						return;
					}
				}
			}
			if ((input.mUse || input.mCapture) && player.mCooldown == 0)
			{
				const int target = getSearchTarget(index);
				if (target < 0)
					return;
				player.mSearches = (int8_t)target;
				player.mSearchTicks = SEARCH_TICKS;
				player.mSpeedX = 0.0f;
				if (target < hunt::PLAYER)
					mHuntMinds[index].mSearched[target] = mTick;
				addEvent(Event::SEARCHES, index);
			}
		}

		void Game::find(int who, int by)
		{
			Player& player = mPlayers[who];
			player.mBehind = -1;
			player.mDisguise = 0;
			player.mSeeks = true;
			player.mFoundBy = (int8_t)by;
			player.mOutTick = mTick;
			player.mStunTicks = FOUND_TICKS;
			player.mSpeedX = 0.0f;
			player.mSearchTicks = 0;
			++mPlayers[by].mFinds;
			mPlayers[by].mCooldown = 20;
			mHuntMinds[who].mGoal = -1;
			mHuntMinds[who].mRoom = -1;
			mHuntMinds[by].mGoal = -1;
			addEvent(Event::FOUND, who);
			const int left = countHidden();
			if (left == 0)
			{
				mEnding = Ending::ALL_FOUND;
				setPhase(Phase::OVER);
				addEvent(Event::OVER);
			}
			else if (left == 1)
				addEvent(Event::LAST_ONE);
		}


		// ----- CPUs -----

		bool Game::isSeekerNear(int index, float distance) const
		{
			const Player& player = mPlayers[index];
			return std::any_of(mPlayers.begin(), mPlayers.end(), [&](const Player& other) { return other.mSeeks && other.getDeck() == player.getDeck() && std::fabs(other.mX - player.mX) < distance; });
		}

		Input Game::thinkAsHider(int bot)
		{
			Player& player = mPlayers[bot];
			HuntMind& mind = mHuntMinds[bot];
			const Personality& traits = mMinds[bot].mTraits;
			Input input;
			const bool isOut = (mPhaseTicks >= hunt::HIDE_TICKS);		// They're coming
			if (mind.mPause > 0)
			{
				--mind.mPause;
				return input;
			}

			if (player.mBehind >= 0 || (player.mDisguise != 0 && mind.mIsSettled))
			{
				// Don't move...
				--mind.mStay;
				const bool isClose = isOut && isSeekerNear(bot, 90.0f);
				if (isClose && random(150) == 0 && randomFloat() < traits.mBold * 0.25f)
					mind.mStay = 0;			// Now or never!
				else if (!isClose && isOut && player.mSkillTicks == 0 && random(70 * TICKS) == 0 && traits.mTalkative > 0.5f)
					input.mOther = true;
				if (mind.mStay > 0)
					return input;
				if (!isClose && (isSeekerNear(bot, 380.0f) || randomFloat() > 0.1f + traits.mBold * 0.3f))
				{
					mind.mStay = (12 + (int)random(20)) * TICKS;
					return input;
				}
				mind.mIsSettled = false;
				mind.mGoal = -1;
				((player.mBehind >= 0) ? input.mUse : input.mSpecial) = true;
				mind.mPause = 14;
				return input;
			}

			if (player.mDisguise != 0 && mind.mGoal >= 0)
			{
				// Between the others, and there it stays
				bool isThere = false;
				input = walkTo(bot, mind.mSpot, player.getDeck(), isThere);
				if (isThere || --mind.mPatience <= 0)
				{
					mind.mIsSettled = true;
					mind.mStay = (18 + (int)random(30)) * TICKS;
					return Input();
				}
				return input;
			}

			if (mind.mGoal < 0 || (isOut && random(20) == 0 && isSeekerNear(bot, 170.0f) && mThings[mind.mGoal].mRoom / getMap().mPerDeck == player.getDeck() && !mind.mFlees))
			{
				// Where to? Not where everybody else goes, and not where somebody's waiting
				float bestScore = -1e9f;
				const bool flees = (isOut && isSeekerNear(bot, 220.0f));
				for (int tries = 0; tries < 9; ++tries)
				{
					const int thing = (int)random((uint32_t)mThings.size());
					const int deck = mThings[thing].mRoom / getMap().mPerDeck;
					const float distance = std::fabs((float)mThings[thing].mX - player.mX) + 500.0f * (float)std::abs(deck - player.getDeck());
					float score = randomFloat() * 700.0f;
					if (isOut)
						score -= distance * (flees ? 0.2f : 0.8f);
					else
						score -= (distance > 1900.0f) ? 900.0f : (mThings[thing].mRoom == getMap().mHall) ? 700.0f : 0.0f;		// It has to be there in time
					if (getSomebodyBehind(thing) >= 0)
						score -= 2000.0f;
					for (const Player& other : mPlayers)
					{
						if (&other == &player)
							continue;
						if (other.mSeeks && other.getDeck() == deck && std::fabs(other.mX - (float)mThings[thing].mX) < 260.0f)
							score -= 900.0f;
						else if (!other.mSeeks && other.getRoom() == mThings[thing].mRoom)
							score -= 180.0f;
					}
					if (score > bestScore)
					{
						bestScore = score;
						mind.mGoal = thing;
					}
				}
				mind.mFlees = flees;
				mind.mCopies = (random(100) < 45);
				mind.mStuck = 0;
			}

			const Thing& thing = mThings[mind.mGoal];
			bool isThere = false;
			input = walkTo(bot, (float)thing.mX, thing.mRoom / getMap().mPerDeck, isThere);
			mind.mStuck = (player.mOnGround && player.mRide < 0 && std::fabs(player.mSpeedX) < 0.05f && !isThere) ? (mind.mStuck + 1) : 0;
			if (mind.mStuck > 90)
				mind.mGoal = -1;
			if (!isThere)
				return input;
			if (getSomebodyBehind(mind.mGoal) >= 0 && !mind.mCopies)
			{
				mind.mGoal = -1;
				return Input();
			}
			mind.mFlees = false;
			if (!mind.mCopies)
			{
				if (player.mCooldown == 0)
				{
					input.mUse = true;
					mind.mStay = (18 + (int)random(35)) * TICKS;
				}
				return input;
			}
			// Turn into the same, and find a place nearby
			if (player.mCooldown > 0)
				return Input();
			input = Input();
			input.mSpecial = true;
			mind.mSpot = player.mX;
			for (int tries = 0; tries < 12; ++tries)
			{
				const int x = thing.mX + ((random(2) == 0) ? -1 : 1) * (44 + (int)random(90));
				if (isFree(thing.mRoom, x, 40))
				{
					mind.mSpot = (float)x;
					break;
				}
			}
			mind.mPatience = 6 * TICKS;
			mind.mIsSettled = false;
			return input;
		}

		Input Game::thinkAsSeeker(int bot)
		{
			const Player& player = mPlayers[bot];
			HuntMind& mind = mHuntMinds[bot];
			const Personality& traits = mMinds[bot].mTraits;
			Input input;
			if (mPhaseTicks < hunt::HIDE_TICKS || player.mStunTicks > 0 || player.mSearchTicks > 0)
				return input;
			if (mind.mPause > 0)
			{
				--mind.mPause;
				return input;
			}
			const int room = player.getRoom();
			if (getMap().hasRoom(room))
				mind.mVisited[room] = mTick;

			// Somebody who runs around?
			int prey = -1;
			float nearest = 1e9f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (other.mSeeks || other.mBehind >= 0 || !canSeeInHunt(bot, k))
					continue;
				if (other.mDisguise != 0)
				{
					// Things don't walk
					if (std::fabs(other.mSpeedX) > 0.15f && mind.mGoal != hunt::PLAYER + k && random(100) < (uint32_t)(4.0f + traits.mEyes * 8.0f))
						mind.mGoal = hunt::PLAYER + k;
					continue;
				}
				if (std::fabs(other.mX - player.mX) < nearest)
				{
					nearest = std::fabs(other.mX - player.mX);
					prey = k;
				}
			}
			bool isThere = false;
			if (prey >= 0)
			{
				mind.mLastSeen = prey;
				mind.mLastX = mPlayers[prey].mX;
				mind.mLastDeck = mPlayers[prey].getDeck();
				mind.mGoal = -1;
				mind.mRoom = -1;
				return walkTo(bot, mind.mLastX, mind.mLastDeck, isThere, (int)mPlayers[prey].mY - mind.mLastDeck * DECK_HEIGHT);
			}
			if (mind.mLastSeen >= 0)
			{
				// They were here a moment ago
				if (random(8 * TICKS) == 0 || mPlayers[mind.mLastSeen].mSeeks)
					mind.mLastSeen = -1;
				input = walkTo(bot, mind.mLastX, mind.mLastDeck, isThere);
				if (isThere)
					mind.mLastSeen = -1;
				return input;
			}

			if (mind.mGoal >= hunt::PLAYER && (mPlayers[mind.mGoal - hunt::PLAYER].mSeeks || mPlayers[mind.mGoal - hunt::PLAYER].mDisguise == 0))
				mind.mGoal = -1;
			if (mind.mGoal < 0 && player.mCooldown == 0)
			{
				// What's here to look into? For a CPU, a fake thing is a thing like all the others
				float best = 1e9f;
				for (int k = 0; k < (int)mThings.size() + getNumPlayers(); ++k)
				{
					const bool isPlayer = (k >= (int)mThings.size());
					const int who = k - (int)mThings.size();
					if (isPlayer && (mPlayers[who].mSeeks || mPlayers[who].mDisguise == 0))
						continue;
					const float x = isPlayer ? mPlayers[who].mX : (float)mThings[k].mX;
					if ((isPlayer ? mPlayers[who].getRoom() : mThings[k].mRoom) != room)
						continue;
					uint32_t& last = isPlayer ? mind.mFakes[who] : mind.mSearched[k];
					if (last != 0 && mTick - last < FORGOTTEN)
						continue;
					// The more of them there are, the less each one bothers: else nobody would have a chance to stay hidden
					if (random(100) < (uint32_t)std::min(92.0f - traits.mEyes * 24.0f + (float)std::max(getNumPlayers() - 10, 0) * 2.2f, 97.0f))
					{
						last = mTick;			// "There's nobody there anyway"
						continue;
					}
					const float distance = std::fabs(x - player.mX);
					if (distance < best)
					{
						best = distance;
						mind.mGoal = isPlayer ? (hunt::PLAYER + who) : k;
					}
				}
			}
			if (mind.mGoal >= 0)
			{
				const bool isPlayer = (mind.mGoal >= hunt::PLAYER);
				const float x = isPlayer ? mPlayers[mind.mGoal - hunt::PLAYER].mX : (float)mThings[mind.mGoal].mX;
				const int deck = isPlayer ? mPlayers[mind.mGoal - hunt::PLAYER].getDeck() : getDeckOf(mThings[mind.mGoal].mRoom);
				input = walkTo(bot, x, deck, isThere);
				mind.mStuck = (std::fabs(player.mSpeedX) < 0.05f && !isThere) ? (mind.mStuck + 1) : 0;
				if (isThere && player.mCooldown == 0)
				{
					if (isPlayer)
						mind.mFakes[mind.mGoal - hunt::PLAYER] = mTick;
					else
						mind.mSearched[mind.mGoal] = mTick;
					input = Input();
					input.mUse = true;
					mind.mGoal = -1;
					mind.mPause = (player.mSoughtFirst ? 200 : 400) + 25 * std::max(getNumPlayers() - 10, 0) + (int)random(player.mSoughtFirst ? 70 : (170 + 60 * std::max(getNumPlayers() - 6, 0)));		// Looks around. The helpers don't try as hard
				}
				if (mind.mStuck > 120)
					mind.mGoal = -1;
				return input;
			}

			// On to the next room. Where was that noise?
			if (mind.mRoom < 0 || room == mind.mRoom)
			{
				if (player.mCooldown > 0)
					return input;
				float best = -1e9f;
				for (int other = 0; other < getMap().getNumRooms(); ++other)
				{
					if (!getMap().hasRoom(other) || other == room)
						continue;
					const float ago = std::min((float)(mTick - mind.mVisited[other]) / (float)TICKS, 90.0f);
					float score = ago * 9.0f - 170.0f * (float)std::abs(getColumn(other) - getColumn(room)) - 230.0f * (float)std::abs(getDeckOf(other) - getDeckOf(room)) + randomFloat() * 260.0f;
					for (const Call& call : mCalls)
					{
						if (getRoomAt(call.mX, (float)getFloor(call.mDeck)) == other)
							score += 150.0f;
					}
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && mPlayers[k].mSeeks && (mHuntMinds[k].mRoom == other || mPlayers[k].getRoom() == other))
							score -= 350.0f;			// Somebody's already there
					}
					if (score > best)
					{
						best = score;
						mind.mRoom = other;
					}
				}
				mind.mStuck = 0;
			}
			input = walkTo(bot, (float)(getColumn(mind.mRoom) * ROOM_WIDTH + ROOM_WIDTH / 2), getDeckOf(mind.mRoom), isThere);
			mind.mStuck = (player.mOnGround && player.mRide < 0 && std::fabs(player.mSpeedX) < 0.05f) ? (mind.mStuck + 1) : 0;
			if (mind.mStuck > 120)
			{
				mind.mVisited[mind.mRoom] = mTick;
				mind.mRoom = -1;
			}
			return input;
		}
	}
}
