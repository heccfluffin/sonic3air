/*
*	Part of the unofficial New 3DS port of Sonic 3 A.I.R.
*
*	Eggspionage: the Illusioner, a role by celi. Makes the others see somebody who isn't there: one who chases them, one who's hard at work, and one who runs away into a vent.
*	An illusion walks with the same feet as everybody else. But it never jumps for fun, leaves no prints in the snow, doesn't show up on the cameras, and the machines don't count its work.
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
			const float TOUCH_REACH = 70.0f;		// For those who want to do something to somebody, and get hold of thin air
			const float LENS_REACH = 120.0f;		// A detective looks closer
			const float CATCH_REACH = 18.0f;
			const float CHASE_LEAST = 50.0f;
			const float CHASE_MOST = 760.0f;
			const float STATION_REACH = 60.0f;		// A place that's marked that close to one is right in front of it
			const int CHASE_TICKS = 11 * TICKS;
			const int GUARD_TICKS = 26 * TICKS;
			const int FLEE_TICKS = 16 * TICKS;
			const int WAIT_TICKS = 9 * TICKS;		// Nobody must see it appear
			const int GRACE_TICKS = 4 * TICKS;		// Nor go away. But not forever
			const int PAUSE_TICKS = 32 * TICKS;
		}

		const char* getTrickName(Illusion::Kind kind)
		{
			static const char* const NAMES[(int)Illusion::Kind::_NUM] = { "Chaser", "Alibi", "Runaway" };
			return NAMES[(int)kind % (int)Illusion::Kind::_NUM];
		}

		bool Game::canSeeIllusion(int viewer, const Illusion& illusion) const
		{
			if (!illusion.isThere() || mSetup.mIsHunt)
				return false;
			const Player& player = mPlayers[viewer];
			if (player.mIsOut)
				return true;
			if (player.mWatch == 1)
				return false;						// A camera doesn't believe in magic
			if (player.mVent >= 0 && illusion.mBody.getRoom() != player.getRoom())
				return false;
			return canSeePlace(viewer, illusion.mBody.mX, illusion.mBody.getDeck());
		}

		bool Game::isIllusionWatched(const Illusion& illusion) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (!mPlayers[k].mIsOut && !isFriend(k, illusion.mBy) && k != illusion.mBy && mPlayers[k].mVent < 0 && mPlayers[k].mWatch != 1 && canSeePlace(k, illusion.mBody.mX, illusion.mBody.getDeck()))
					return true;
			}
			return false;
		}

		const Player* Game::findSeen(int viewer, int as, bool& outFake) const
		{
			outFake = false;
			const int there = findLook(viewer, as);
			if (there >= 0)
				return &mPlayers[there];
			if (mPlayers[viewer].mHypnoTicks > 0 || mPlayers[viewer].mIsSpy || as == viewer)
				return nullptr;
			for (const Illusion& illusion : mIllusions)
			{
				if (illusion.mAs == as && canSeeIllusion(viewer, illusion))
				{
					outFake = true;
					return &illusion.mBody;
				}
			}
			return nullptr;
		}

		int Game::getNearIllusion(int index, float reach) const
		{
			// The closest one, if nobody real is closer. Spies know better
			const Player& player = mPlayers[index];
			if (player.mIsSpy || player.mIsOut || mIllusions.empty())
				return -1;
			int best = -1;
			float bestDistance = reach;
			for (size_t k = 0; k < mIllusions.size(); ++k)
			{
				const Illusion& illusion = mIllusions[k];
				const float distance = std::fabs(illusion.mBody.mX - player.mX);
				if (distance > bestDistance || std::fabs(illusion.mBody.mY - player.mY) > 60.0f || illusion.mBody.mRide >= 0 || !canSeeIllusion(index, illusion))
					continue;
				best = (int)k;
				bestDistance = distance;
			}
			if (best >= 0 && player.mRole != Role::DETECTIVE)
			{
				const int target = getSkillTarget(index);
				if (target >= 0 && std::fabs(mPlayers[target].mX - player.mX) < bestDistance)
					return -1;
			}
			return best;
		}

		int Game::getIllusionInReach(int index) const
		{
			const Player& player = mPlayers[index];
			switch (player.mRole)
			{
				case Role::DETECTIVE:	return getNearIllusion(index, LENS_REACH);
				case Role::TRACKER:		return (player.mTracks < 0) ? getNearIllusion(index, TOUCH_REACH) : -1;
				case Role::MEDIC:		return (player.mUses > 0) ? getNearIllusion(index, TOUCH_REACH) : -1;
				case Role::HUNTSMAN:	return (player.mPreyTicks == 0 && !player.mHasProof) ? getNearIllusion(index, TOUCH_REACH) : -1;
				case Role::SHERIFF:
				case Role::GLITCH:		return getNearIllusion(index, TOUCH_REACH);
				default:				return -1;
			}
		}

		int Game::getFakeVictim(int index) const
		{
			// A glitch can be fooled as well
			const Player& player = mPlayers[index];
			if (player.mRole != Role::GLITCH || player.mCooldown > 0 || player.mVent >= 0 || player.mRide >= 0 || player.mHackTicks > 0 || player.mChecks || mPhase != Phase::PLAYING || getVictim(index) >= 0)
				return -1;
			return getNearIllusion(index, 48.0f);
		}

		int Game::getTrickFace(int index) const
		{
			// The last one they've stood next to, or the one before if that one's in a capsule by now
			const Player& player = mPlayers[index];
			for (const int who : { (int)player.mSample, (int)player.mSampleBefore })
			{
				if (who >= 0 && !mPlayers[who].mIsOut)
					return who;
			}
			return -1;
		}

		int Game::getTrickVictim(int index, int as) const
		{
			// Whom it chases: the one they're after themselves, or whoever's closest to the one it looks like
			if (as < 0)
				return -1;
			const Player& from = mPlayers[as];
			const int wanted = mPlayers[index].mIsHuman ? -1 : mMinds[index].mTarget;
			int best = -1;
			float bestDistance = CHASE_MOST;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == index || k == as || other.mIsOut || isFriend(index, k) || other.mVent >= 0 || other.mRide >= 0 || other.getDeck() != from.getDeck())
					continue;
				const float distance = std::fabs(other.mX - from.mX);
				if (distance < CHASE_LEAST || distance > CHASE_MOST)
					continue;
				if (k == wanted)
					return k;
				if (distance < bestDistance)
				{
					best = k;
					bestDistance = distance;
				}
			}
			return best;
		}

		bool Game::hasIllusion(int index) const
		{
			for (const Illusion& illusion : mIllusions)
			{
				if (illusion.mBy == index)
					return true;
			}
			return false;
		}

		bool Game::canTrick(int index) const
		{
			const Player& player = mPlayers[index];
			if (hasIllusion(index))
				return false;
			switch (player.mTrick)
			{
				case Illusion::Kind::CHASING:	return getTrickVictim(index, getSkillTarget(index)) >= 0;
				case Illusion::Kind::GUARDING:	return player.mMarked || player.mOnGround;
				default:
				{
					bool isWatched = false;
					return player.mOnGround && getTrickFace(index) >= 0 && getEscapeVent(index, isWatched) >= 0;
				}
			}
		}

		int Game::getEscapeVent(int index, bool& outWatched) const
		{
			// The closest one. But what's the use if nobody sees it? So it can be a bit further away if somebody's on the way
			const Player& player = mPlayers[index];
			const Map& map = getMap();
			int best = -1;
			float bestWay = 1e9f;
			outWatched = false;
			for (int k = 0; k < map.mVents.mCount; ++k)
			{
				const float ventX = (float)map.mVents[k].mX;
				const int deck = map.mVents[k].mRoom / map.mPerDeck;
				float way = getDistance(player.mX, player.getDeck(), ventX, deck);
				bool isLocked = false;
				for (int column = 1; column < map.mPerDeck && deck == player.getDeck(); ++column)
					isLocked = isLocked || (isShut(deck, column) && ((float)(column * ROOM_WIDTH) > player.mX) != ((float)(column * ROOM_WIDTH) > ventX));
				if (isLocked || way > 2200.0f)
					continue;					// It can't open doors, and it hasn't got all day
				bool isWatched = false;
				for (int i = 0; i < getNumPlayers() && !isWatched; ++i)
				{
					const Player& other = mPlayers[i];
					if (i != index && !other.mIsOut && !isFriend(i, index) && other.mVent < 0 && other.mWatch != 1)
						isWatched = canSeePlace(i, ventX, deck);
				}
				isWatched = isWatched && way < 1000.0f;			// Later on they'd be somewhere else
				way -= isWatched ? 900.0f : 0.0f;
				if (way >= bestWay)
					continue;
				best = k;
				bestWay = way;
				outWatched = isWatched;
			}
			return best;
		}

		void Game::startIllusion(int index)
		{
			Player& player = mPlayers[index];
			const Map& map = getMap();
			if (player.mTrick == Illusion::Kind::GUARDING && !player.mMarked)
			{
				// Where it's going to be. In front of a machine, if there's one
				player.mMarked = true;
				player.mMarkX = player.mX;
				player.mMarkDeck = (int8_t)player.getDeck();
				player.mMarkStation = -1;
				float best = STATION_REACH;
				for (int k = 0; k < map.mStations.mCount; ++k)
				{
					const Station& station = map.mStations[k];
					const float distance = std::fabs((float)station.mX - player.mX);
					if (station.mRoom != player.getRoom() || station.mY != FLOOR_Y || distance >= best)
						continue;
					best = distance;
					player.mMarkStation = (int8_t)k;
					player.mMarkX = (float)station.mX;
				}
				player.mSkillTicks = 2 * TICKS;
				return;
			}

			const int as = (player.mTrick == Illusion::Kind::CHASING) ? getSkillTarget(index) : (player.mTrick == Illusion::Kind::GUARDING) ? index : getTrickFace(index);
			if (as < 0)
				return;
			Illusion illusion;
			illusion.mKind = player.mTrick;
			illusion.mBy = (int8_t)index;
			illusion.mAs = (int8_t)as;
			Player& body = illusion.mBody;
			body.mCharacter = mPlayers[as].mCharacter;
			body.mModifier = (mPlayers[as].mModifier == Modifier::GIANT || mPlayers[as].mModifier == Modifier::MINI) ? mPlayers[as].mModifier : Modifier::NONE;
			switch (illusion.mKind)
			{
				case Illusion::Kind::CHASING:
					illusion.mTarget = (int8_t)getTrickVictim(index, as);
					illusion.mEnds = CHASE_TICKS;
					body.mX = mPlayers[as].mX;			// Out of the one it looks like, so nobody can tell who made it
					body.mY = mPlayers[as].mY;
					body.mToRight = mPlayers[as].mToRight;
					break;
				case Illusion::Kind::GUARDING:
					illusion.mEnds = GUARD_TICKS;
					illusion.mWaits = WAIT_TICKS;
					illusion.mStation = player.mMarkStation;
					illusion.mGoalX = body.mX = player.mMarkX;
					illusion.mGoalDeck = player.mMarkDeck;
					body.mY = (float)getFloor(player.mMarkDeck, player.mMarkX);
					body.mStation = player.mMarkStation;
					illusion.mPause = 5 * TICKS;
					player.mMarked = false;
					break;
				default:
				{
					illusion.mEnds = FLEE_TICKS;
					body.mX = player.mX;
					body.mY = player.mY;
					body.mToRight = player.mToRight;
					bool isWatched = false;
					illusion.mVent = (int8_t)getEscapeVent(index, isWatched);
					if (illusion.mVent < 0)
						return;
					illusion.mGoalX = (float)map.mVents[illusion.mVent].mX;
					illusion.mGoalDeck = map.mVents[illusion.mVent].mRoom / map.mPerDeck;
					notice(index, 0.35f);
					break;
				}
			}
			body.mOnGround = true;
			body.mY = (float)getFloor(body.getDeck(), body.mX);
			illusion.mLastX = body.mX;
			mIllusions.push_back(illusion);
			player.mSkillTicks = PAUSE_TICKS;
		}

		Input Game::stepIllusion(Illusion& illusion, float x, int deck, bool stands, bool& outThere)
		{
			// It borrows the feet of whoever has made it. Nobody must notice: no sounds, no prints
			const int by = illusion.mBy;
			const size_t events = mEvents.size();
			const size_t prints = mPrints.size();
			std::swap(mPlayers[by], illusion.mBody);
			Input input;
			if (!stands)
				input = walkTo(by, x, deck, outThere, FLOOR_Y);
			if (mPlayers[by].mRide >= 0)
				input = Input();
			move(by, input);
			std::swap(mPlayers[by], illusion.mBody);
			if (mEvents.size() > events)
				mEvents.erase(mEvents.begin() + events, mEvents.end());
			while (mPrints.size() > prints)
				mPrints.pop_back();
			return input;
		}

		void Game::updateIllusions()
		{
			for (size_t k = 0; k < mIllusions.size(); )
			{
				if (updateIllusion(mIllusions[k]))
					++k;
				else
					mIllusions.erase(mIllusions.begin() + k);
			}
		}

		bool Game::updateIllusion(Illusion& illusion)
		{
			Player& body = illusion.mBody;
			if (illusion.mGone > 0)
				return --illusion.mGone > 0;
			if (mPlayers[illusion.mBy].mIsOut || mPlayers[illusion.mAs].mIsOut)
			{
				// Without them, there's nothing to see. Or somebody who's in a capsule can't be here as well
				if (illusion.isThere() && isIllusionWatched(illusion))
				{
					burst(illusion);
					return true;
				}
				return false;
			}
			if (illusion.mWaits > 0)
			{
				if (isIllusionWatched(illusion))
				{
					if (--illusion.mWaits > 0)
						return true;
					mPlayers[illusion.mBy].mSkillTicks = std::min(mPlayers[illusion.mBy].mSkillTicks, 8 * TICKS);		// There's always somebody there
					return false;
				}
				illusion.mWaits = 0;
			}
			++illusion.mTicks;
			if (illusion.mTicks >= illusion.mEnds)
			{
				if (!isIllusionWatched(illusion))
					return false;
				if (illusion.mTicks >= illusion.mEnds + GRACE_TICKS)
				{
					burst(illusion);					// In front of everybody!
					return true;
				}
			}

			bool there = false;
			switch (illusion.mKind)
			{
				case Illusion::Kind::CHASING:
				{
					if (illusion.mTarget >= 0)
					{
						Player& victim = mPlayers[illusion.mTarget];
						if (victim.mIsOut || victim.mVent >= 0 || victim.mRide >= 0)
							illusion.mTarget = -1;
						else if (victim.getDeck() == body.getDeck() && std::fabs(victim.mX - body.mX) < CATCH_REACH && std::fabs(victim.mY - body.mY) < 40.0f)
						{
							// Right into them! They have to sort themselves out first, and it's off and away
							const int who = illusion.mTarget;
							illusion.mTarget = -1;
							victim.mDazeTicks = DAZE_TICKS;
							victim.mSpeedX = 0.0f;
							cancelWork(who);
							addEvent(Event::BUMPED, who);
							if (!victim.mIsHuman && !isHunter(who))
								suspect(who, illusion.mAs, 0.14f);
						}
						if (illusion.mTarget >= 0)
						{
							illusion.mGoalX = victim.mX;
							illusion.mGoalDeck = victim.getDeck();
						}
						else
						{
							illusion.mEnds = std::min(illusion.mEnds, illusion.mTicks + 2 * TICKS);
							const float way = (body.mToRight ? 1.0f : -1.0f) * 1.6f * (float)ROOM_WIDTH;
							illusion.mGoalX = std::max(40.0f, std::min(body.mX + way, (float)getMap().getWidth() - 40.0f));
							illusion.mGoalDeck = body.getDeck();
						}
					}
					stepIllusion(illusion, illusion.mGoalX, illusion.mGoalDeck, false, there);
					break;
				}
				case Illusion::Kind::GUARDING:
				{
					// Works for a while, steps back, has a look, and goes on
					if (--illusion.mPause <= 0)
					{
						illusion.mIsAway = !illusion.mIsAway;
						illusion.mPause = illusion.mIsAway ? (45 + (int)random(50)) : ((illusion.mStation >= 0) ? (4 * TICKS + (int)random(4 * TICKS)) : (TICKS + (int)random(3 * TICKS)));
						illusion.mSide = (float)(20 + (int)random((illusion.mStation >= 0) ? 24 : 60)) * ((random(2) == 0) ? 1.0f : -1.0f);
						if ((int)(illusion.mGoalX + illusion.mSide) / ROOM_WIDTH != (int)illusion.mGoalX / ROOM_WIDTH || illusion.mGoalX + illusion.mSide < 0.0f)
							illusion.mSide = -illusion.mSide;			// An alibi has to stay in the same room
					}
					const float goal = illusion.mGoalX + (illusion.mIsAway ? illusion.mSide : 0.0f);
					if (illusion.mIsAway)
						body.mStation = -1;
					stepIllusion(illusion, goal, illusion.mGoalDeck, body.mStation >= 0, there);
					if (!illusion.mIsAway && there && body.mSpeedX == 0.0f)
						body.mStation = illusion.mStation;
					if (isIllusionWatched(illusion) || illusion.mTicks < TICKS)
					{
						mPlayers[illusion.mBy].mAlibiRoom = (int8_t)body.getRoom();		// That's what they can tell in the next meeting
						mPlayers[illusion.mBy].mAlibiTick = mTick;
					}
					break;
				}
				default:
				{
					stepIllusion(illusion, illusion.mGoalX, illusion.mGoalDeck, false, there);
					if (there || (body.mOnGround && body.getDeck() == illusion.mGoalDeck && std::fabs(body.mX - illusion.mGoalX) < 12.0f))
					{
						fakeVent(illusion);
						illusion.mGone = 30;			// It climbs in
						illusion.mClimbs = true;
						body.mSpeedX = 0.0f;
					}
					break;
				}
			}
			// Stuck behind a door? Then that's all there is to it
			if (std::fabs(body.mX - illusion.mLastX) > 1.0f || illusion.mKind == Illusion::Kind::GUARDING)
			{
				illusion.mLastX = body.mX;
				illusion.mStuck = 0;
			}
			else if (++illusion.mStuck == 3 * TICKS)
				illusion.mEnds = std::min(illusion.mEnds, illusion.mTicks);
			return true;
		}

		void Game::fakeVent(Illusion& illusion)
		{
			const int as = illusion.mAs;
			const int room = getMap().mVents[illusion.mVent].mRoom;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Mind& mind = mMinds[k];
				if (k == as || k == illusion.mBy || mPlayers[k].mIsOut || isFriend(k, illusion.mBy) || mPlayers[k].mVent >= 0 || ((mind.mKnowsFake >> as) & 1) || !canSeeIllusion(k, illusion))
					continue;
				if (!mPlayers[k].mIsHuman)
				{
					// Isn't that the other one over there? And a good detective has an eye for it
					if (mPlayers[k].mRole == Role::DETECTIVE && random(2) == 0)
					{
						realize(k, as, room);
						continue;
					}
					if (random(5) < 2)
					{
						suspect(k, as, 0.22f);
						mind.mFooled |= (1u << as);
						continue;
					}
				}
				if (!mind.mCertain[as])
					mind.mFooled |= (1u << as);
				mind.mCertain[as] = true;
				mind.mOnCams[as] = -1;
				mind.mSeenVent[as] = true;
				mind.mVentRoom[as] = (int8_t)room;
				if (mPlayers[k].mIsHuman)
					continue;
				mind.mSuspicion[as] = 1.0f;
				mind.mPlan = Plan::IDLE;
				mind.mPause = 12 + (int)random(20);
				cancelWork(k);
			}
		}

		void Game::realize(int who, int as, int room)
		{
			// What they've seen of them wasn't real, so it doesn't count
			Mind& mind = mMinds[who];
			mind.mKnowsFake |= (1u << as);
			mind.mFakeRoom[as] = (int8_t)room;
			mind.mMorph = std::min(mind.mMorph + 0.35f, 1.0f);
			std::vector<Note>& notes = mind.mNotes[as];
			notes.erase(std::remove_if(notes.begin(), notes.end(), [](const Note& note) { return note.mIsFake; }), notes.end());
			mind.mChased[as] = 0;
			if ((mind.mFooled >> as) & 1)
			{
				mind.mFooled &= ~(1u << as);
				mind.mCertain[as] = false;
				mind.mSeenVent[as] = false;
				mind.mSuspicion[as] = std::min(mind.mSuspicion[as], 0.25f);
			}
		}

		void Game::burst(Illusion& illusion)
		{
			// Now everybody who's there knows
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut || isFriend(k, illusion.mBy) || k == illusion.mAs || !canSeeIllusion(k, illusion))
					continue;
				realize(k, illusion.mAs, illusion.mBody.getRoom());
			}
			illusion.mGone = 30;
			illusion.mClimbs = false;
			illusion.mBody.mSpeedX = 0.0f;
			addEvent(Event::BURST, illusion.mAs);
		}

		bool Game::touchIllusion(int index, int which)
		{
			if (which < 0 || which >= (int)mIllusions.size())
				return false;
			burst(mIllusions[which]);
			Player& player = mPlayers[index];
			player.mSkillTicks = std::max(player.mSkillTicks, (player.mRole == Role::DETECTIVE) ? (3 * TICKS) : (8 * TICKS));
			return true;
		}

		bool Game::considerIllusion(int bot)
		{
			// Would a CPU reach for it? They don't know that it isn't real, apart from a detective who's got a feeling
			const int which = getIllusionInReach(bot);
			if (which < 0 || mPlayers[bot].mSkillTicks > 0 || isBlocked(bot) || isBusy(mPlayers[bot]))
				return false;
			const float suspicion = mMinds[bot].mSuspicion[mIllusions[which].mAs];
			bool uses = false;
			switch (mPlayers[bot].mRole)
			{
				case Role::DETECTIVE:	uses = (random(3) == 0);  break;
				case Role::TRACKER:
				case Role::HUNTSMAN:	uses = (suspicion > 0.35f);  break;
				case Role::SHERIFF:		uses = (suspicion > 0.54f || mMinds[bot].mCertain[mIllusions[which].mAs]);  break;
				case Role::GLITCH:		uses = (random(10) == 0);  break;
				default:				break;
			}
			return uses && touchIllusion(bot, which);
		}

		void Game::planTrick(int bot, int seenBy)
		{
			Player& player = mPlayers[bot];
			const Mind& mind = mMinds[bot];
			if (player.mSkillTicks > 0 || hasIllusion(bot))
				return;
			const auto use = [&](Illusion::Kind kind)
			{
				player.mTrick = kind;
				if (canUseSkill(bot))
					useSkill(bot);
			};
			if (mind.mPlan == Plan::FLEE || (mind.mBodyRoom >= 0 && mTick - mind.mBodyTick < 12 * TICKS))
			{
				// Right after it. Is there anybody who could see somebody run?
				bool isHeard = false;
				for (int k = 0; k < getNumPlayers(); ++k)
					isHeard = isHeard || (k != bot && !mPlayers[k].mIsOut && !isFriend(bot, k) && mPlayers[k].getDeck() == player.getDeck() && std::fabs(mPlayers[k].mX - player.mX) < 2.5f * (float)ROOM_WIDTH);
				if (player.mMarked && (!isHeard || random(3) == 0))
					use(Illusion::Kind::GUARDING);
				else if (seenBy == 0 && getTrickFace(bot) >= 0)
				{
					bool isWatched = false;
					getEscapeVent(bot, isWatched);
					if (isWatched)
						use(Illusion::Kind::FLEEING);
				}
				return;
			}
			if (player.mMarked && player.mCooldown == 0 && seenBy <= 1 && random(3) == 0)
			{
				use(Illusion::Kind::GUARDING);			// It's going to happen soon, so better be somewhere else
				return;
			}
			if (!player.mMarked && seenBy == 0 && player.mCooldown < 20 * TICKS && player.mOnGround && random(6) == 0)
			{
				for (int k = 0; k < getMap().mStations.mCount; ++k)
				{
					const Station& station = getMap().mStations[k];
					if (station.mRoom != player.getRoom() || station.mY != FLOOR_Y || std::fabs((float)station.mX - player.mX) > STATION_REACH)
						continue;
					use(Illusion::Kind::GUARDING);
					return;
				}
			}
			if (player.mCooldown < 2 * TICKS && seenBy >= 1 && seenBy <= 2 && random(5) == 0)
				use(Illusion::Kind::CHASING);
		}
	}
}
