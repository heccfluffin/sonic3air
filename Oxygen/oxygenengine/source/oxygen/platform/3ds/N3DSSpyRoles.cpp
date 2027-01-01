/*
*	Part of the unofficial New 3DS port of Sonic 3 A.I.R.
*
*	Eggspionage (celi's idea): what everybody's role can do, and what they are on top of it.
*	Most of them work like in Among Us or its mod Town of Us.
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
			const float SKILL_REACH = 70.0f;
			const float CAPSULE_REACH = 40.0f;
			const int DISGUISE_TICKS = 13 * TICKS;
			const int HACK_TICKS = 12 * TICKS;
			const int HYPNO_TICKS = 22 * TICKS;
			const int ALERT_TICKS = 8 * TICKS;
			const int PREY_TICKS = 30 * TICKS;

			bool isAccusing(Say say)
			{
				return isPressing(say) || say == Say::VENTJUMP || say == Say::NOTINTHERE || say == Say::HARDROOM || say == Say::CAMKILL || say == Say::SUSPECT || say == Say::WITNESS || say == Say::VENTED || say == Say::PROOF || say == Say::NEAR || say == Say::BET || say == Say::AGREE || say == Say::VOTEFOR ||
					   say == Say::SELFREPORT || say == Say::LIAR || say == Say::TAMPER || say == Say::LASTCHANCE || say == Say::HARDSAW || say == Say::HARDVENT || say == Say::DETAILSAW || say == Say::DETAILVENT || say == Say::TURNAROUND || say == Say::CULPRIT || say == Say::CHASED || say == Say::EXHIBIT;
			}
		}

		const char* getRoleName(Role role)
		{
			static const char* const NAMES[(int)Role::_NUM] =
			{
				"Crew Member", "Noisemaker", "Engineer", "Tracker", "Scientist", "Guardian", "Medic", "Sheriff", "Veteran", "Swapper", "Detective", "Hunter", "Vigilante",
				"Jester", "Glitch",
				"Shapeshifter", "Phantom", "Morphling", "Swooper", "Bomber", "Escapist", "Hypnotist", "Janitor", "Viper", "Illusioner"
			};
			return NAMES[(int)role % (int)Role::_NUM];
		}

		const char* getModifierName(Modifier modifier)
		{
			static const char* const NAMES[(int)Modifier::_NUM] = { "", "Button Barry", "Bait", "Lover", "Shy", "Sixth Sense", "Tiebreaker", "Giant", "Mini" };
			return NAMES[(int)modifier % (int)Modifier::_NUM];
		}

		bool isSpyRole(Role role)		{ return role >= Role::SHAPESHIFTER && role < Role::_NUM; }
		bool isNeutralRole(Role role)	{ return role == Role::JESTER || role == Role::GLITCH; }


		void Game::giveRoles()
		{
			std::vector<int> crew;
			std::vector<int> spies;
			for (int k = 0; k < getNumPlayers(); ++k)
				(mPlayers[k].mIsSpy ? spies : crew).push_back(k);
			const size_t numSpies = spies.size();
			const size_t numCrew = crew.size();
			const auto takeOne = [&](std::vector<int>& people)
			{
				const size_t pick = random((uint32_t)people.size());
				const int who = people[pick];
				people.erase(people.begin() + pick);
				return who;
			};
			const auto give = [&](std::vector<int>& people, int first, int number, int most)
			{
				std::vector<int> roles;
				for (int k = 0; k < number; ++k)
				{
					if ((Role)(first + k) != mSetup.mWanted)
						roles.push_back(first + k);
				}
				for (int k = 0; k < most && !roles.empty() && !people.empty(); ++k)
				{
					const size_t role = random((uint32_t)roles.size());
					mPlayers[takeOne(people)].mRole = (Role)roles[role];
					roles.erase(roles.begin() + role);
				}
			};

			// The one that has been chosen
			const Role wanted = (mSetup.mHumans == 1) ? mSetup.mWanted : Role::NONE;
			if (wanted != Role::NONE && isSpyRole(wanted) == mPlayers[0].mIsSpy)
			{
				mPlayers[0].mRole = wanted;
				std::vector<int>& people = mPlayers[0].mIsSpy ? spies : crew;
				people.erase(std::remove(people.begin(), people.end(), 0), people.end());
			}

			// On nobody's side: not on a small ship, there wouldn't be enough left for the others
			// Two at most: now and then with ten, often from fifteen on
			if (getNumPlayers() >= 7)
			{
				const bool isBig = (getNumPlayers() >= 15);
				const bool isFirst = isNeutralRole(wanted) || random(100) < (isBig ? 85 : 60);
				const Role role = isNeutralRole(wanted) ? wanted : (random(2) == 0) ? Role::JESTER : Role::GLITCH;
				if (isFirst && role != wanted)
					mPlayers[takeOne(crew)].mRole = role;
				if (isFirst && random(100) < (isBig ? 60 : (getNumPlayers() >= 10) ? 20 : 0))
					mPlayers[takeOne(crew)].mRole = (role == Role::JESTER) ? Role::GLITCH : Role::JESTER;
			}
			give(crew, (int)Role::NOISEMAKER, NUM_CREW_ROLES, std::min((int)numCrew * 3 / 5, NUM_CREW_ROLES) - ((numSpies == 1) ? 2 : 0));
			give(spies, (int)Role::SHAPESHIFTER, NUM_SPY_ROLES, (int)numSpies);

			// And what they are on top of it
			std::vector<int> all;
			for (int k = 0; k < getNumPlayers(); ++k)
				all.push_back(k);
			int left = getNumPlayers() / 3;
			if (getNumPlayers() >= 7 && random(3) == 0)
			{
				// One of the crew, and anybody. But not two spies
				std::vector<int> first;
				std::vector<int> second;
				for (int k : all)
				{
					if (isNeutral(k))
						continue;
					if (!mPlayers[k].mIsSpy)
						first.push_back(k);
					second.push_back(k);
				}
				const int a = takeOne(first);
				second.erase(std::remove(second.begin(), second.end(), a), second.end());
				const int b = takeOne(second);
				mPlayers[a].mModifier = mPlayers[b].mModifier = Modifier::LOVER;
				mPlayers[a].mLover = (int8_t)b;
				mPlayers[b].mLover = (int8_t)a;
				all.erase(std::remove_if(all.begin(), all.end(), [&](int k) { return k == a || k == b; }), all.end());
				left -= 2;
			}
			std::vector<Modifier> modifiers = { Modifier::BARRY, Modifier::BAIT, Modifier::SHY, Modifier::SIXTH_SENSE, Modifier::TIEBREAKER, Modifier::GIANT, Modifier::MINI };
			for (; left > 0 && !modifiers.empty() && !all.empty(); --left)
			{
				const size_t pick = random((uint32_t)modifiers.size());
				const Modifier modifier = modifiers[pick];
				modifiers.erase(modifiers.begin() + pick);
				const int who = takeOne(all);
				// Those don't fit: a glitch has another thing to do already, and nobody locks up the spies
				if (isHunter(who) && (modifier == Modifier::BAIT || modifier == Modifier::BARRY))
					continue;
				mPlayers[who].mModifier = modifier;
			}

			for (Player& player : mPlayers)
			{
				player.mSkillTicks = isSpyRole(player.mRole) ? (14 * TICKS) : (player.mRole == Role::SHERIFF || player.mRole == Role::HUNTSMAN) ? (20 * TICKS) : (4 * TICKS);
				player.mOtherTicks = 12 * TICKS;
				player.mUses = (player.mRole == Role::VETERAN) ? 3 : 1;
			}
		}


		bool Game::isBlocked(int index) const
		{
			const Player& player = mPlayers[index];
			return player.mHackTicks > 0 || (mSabotage == Sabotage::COMMS && !isHunter(index) && player.mRole != Role::JESTER);
		}

		bool Game::isShut(int deck, int column) const
		{
			const int perDeck = getMap().mPerDeck;
			if (column <= 0 || column >= perDeck || deck < 0 || deck >= getMap().mDecks)
				return false;
			return mDoorTicks[deck * perDeck + column - 1] > 0 || mDoorTicks[deck * perDeck + column] > 0;
		}

		bool Game::hasWon(int index) const
		{
			const Player& player = mPlayers[index];
			switch (mEnding)
			{
				case Ending::NONE:		return false;
				case Ending::JESTER:
				case Ending::GLITCH:	return index == mWinner;
				case Ending::ALL_FOUND:
				case Ending::STILL_HIDDEN: return !player.mSeeks || (player.mSoughtFirst ? (countFound() >= getHuntGoal()) : (player.mFinds >= hunt::SECOND_CHANCE));
				case Ending::LOVERS:	return player.mModifier == Modifier::LOVER;
				default:				return !isNeutral(index) && player.mIsSpy == haveSpiesWon();
			}
		}

		int Game::getLook(int viewer, int index) const
		{
			const Player& player = mPlayers[index];
			if (viewer == index || mPlayers[viewer].mIsOut)
				return index;
			if (mPlayers[viewer].mHypnoTicks > 0 && !player.mIsOut)
			{
				// Everybody seems to be the next one, or the one after that, ...
				int others[MAX_PLAYERS];
				int count = 0;
				int position = 0;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == viewer || mPlayers[k].mIsOut)
						continue;
					if (k == index)
						position = count;
					others[count++] = k;
				}
				if (count >= 2)
					return others[(position + 1 + viewer % (count - 1)) % count];
			}
			if (player.mLooksLike < 0 || (mPlayers[viewer].mIsSpy && player.mIsSpy))
				return index;
			return player.mLooksLike;
		}

		int Game::findLook(int viewer, int as) const
		{
			if (as != viewer && !mPlayers[as].mIsOut && getLook(viewer, as) == as && canSee(viewer, as))
				return as;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != as && k != viewer && !mPlayers[k].mIsOut && getLook(viewer, k) == as && canSee(viewer, k))
					return k;
			}
			return -1;
		}

		int Game::findCapsule(int index) const
		{
			const Player& player = mPlayers[index];
			int best = -1;
			float bestDistance = CAPSULE_REACH;
			for (size_t k = 0; k < mCapsules.size(); ++k)
			{
				const float distance = std::fabs(mCapsules[k].mX - player.mX);
				if (mCapsules[k].mDeck != player.getDeck() || distance > bestDistance)
					continue;
				best = (int)k;
				bestDistance = distance;
			}
			return best;
		}

		int Game::getSkillTarget(int index) const
		{
			const Player& player = mPlayers[index];
			int best = -1;
			float bestDistance = SKILL_REACH;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == index || other.mIsOut || other.mVent >= 0 || other.mRide >= 0 || std::fabs(other.mY - player.mY) > 60.0f)
					continue;
				const float distance = std::fabs(other.mX - player.mX);
				if (distance > bestDistance)
					continue;
				if ((player.mRole == Role::GUARDIAN && other.mShieldTicks > 0) || (player.mRole == Role::HYPNOTIST && (other.mIsSpy || other.mHypnotized)) || (player.mRole == Role::ILLUSIONER && isFriend(index, k)) || (player.mRole == Role::GLITCH && other.mHackTicks > 0) ||
					(player.mRole == Role::MEDIC && other.mMedic >= 0) || (player.mRole == Role::HUNTSMAN && player.mHasProof && k != player.mPrey) || !canSee(index, k))
					continue;
				best = k;
				bestDistance = distance;
			}
			return best;
		}

		bool Game::canUseSkill(int index) const
		{
			const Player& player = mPlayers[index];
			if (mPhase != Phase::PLAYING || player.mSkillTicks > 0 || player.mActiveTicks > 0 || player.mVent >= 0 || player.mRide >= 0 || player.mHackTicks > 0 || isBusy(player))
				return false;
			if (player.mRole == Role::GUARDIAN)
				return player.mIsOut && !isBlocked(index) && getSkillTarget(index) >= 0;
			if (player.mIsOut)
				return false;
			if (player.mRole == Role::ENGINEER)
				return player.mUses > 0 && (mSabotage == Sabotage::LIGHTS || mSabotage == Sabotage::ENGINE || mSabotage == Sabotage::COMMS);		// Even without the radio, that's their job
			if (isBlocked(index))
				return false;
			if (getIllusionInReach(index) >= 0)
				return true;						// Looks just like the real one
			switch (player.mRole)
			{
				case Role::TRACKER:			return player.mTracks < 0 && getSkillTarget(index) >= 0;
				case Role::SCIENTIST:		return true;
				case Role::MEDIC:			return player.mUses > 0 && getSkillTarget(index) >= 0;
				case Role::VETERAN:			return player.mUses > 0;
				case Role::HUNTSMAN:		return (player.mPreyTicks == 0 || player.mHasProof) && getSkillTarget(index) >= 0;
				case Role::SHERIFF:
				case Role::GLITCH:			return getSkillTarget(index) >= 0;
				case Role::DETECTIVE:		return findCapsule(index) >= 0 || (player.mScene >= 0 && getSkillTarget(index) >= 0);
				case Role::SHAPESHIFTER:	return countActive(false) > 1;
				case Role::PHANTOM:
				case Role::SWOOPER:			return true;
				case Role::MORPHLING:		return (player.mSample >= 0) ? !mPlayers[player.mSample].mIsOut : (getSkillTarget(index) >= 0);
				case Role::BOMBER:			return player.mCooldown == 0 && player.mOnGround;
				case Role::ESCAPIST:		return player.mMarked || player.mOnGround;
				case Role::HYPNOTIST:
				{
					if (getSkillTarget(index) >= 0)
						return true;
					for (const Player& other : mPlayers)
					{
						if (other.mHypnotized && !other.mIsOut)
							return true;
					}
					return false;
				}
				case Role::JANITOR:			return findCapsule(index) >= 0;
				case Role::ILLUSIONER:		return canTrick(index);
				default:					return false;
			}
		}

		void Game::notice(int index, float change)
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == index || mPlayers[k].mIsHuman || mPlayers[k].mIsOut || isFriend(k, index) || !canSee(k, index))
					continue;
				const int look = getLook(k, index);
				if (look != k)
					suspect(k, look, change);
			}
		}

		void Game::disguise(int index, int as, int ticks)
		{
			notice(index, 0.45f);			// Right in front of somebody, that's not very clever
			mPlayers[index].mLooksLike = (int8_t)as;
			mPlayers[index].mActiveTicks = ticks;
		}

		void Game::expose(int index)
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Player& player = mPlayers[k];
				if (player.mRole != Role::HUNTSMAN || player.mIsOut || player.mPrey != index || player.mHasProof || player.mPreyTicks == 0)
					continue;
				player.mHasProof = true;
				player.mSkillTicks = std::max(TICKS, 14 * TICKS - mPhaseTicks);		// Not while everybody's still leaving the hall
				addEvent(Event::PREY, k);
				if (!player.mIsHuman)
				{
					mMinds[k].mCertain[index] = true;
					suspect(k, index, 1.0f);
				}
			}
		}

		bool Game::isGuess(int player, Guess guess) const
		{
			const Role role = mPlayers[player].mRole;
			return (role == Role::JESTER) ? (guess == Guess::JESTER) : (role == Role::GLITCH) ? (guess == Guess::GLITCH) : (mPlayers[player].mIsSpy && guess == Guess::SPY);
		}

		void Game::chooseGuess()
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsHuman || !canGuess(k))
					continue;
				// Only somebody who won't go anyway, and only if there's hardly any doubt left
				const Mind& mind = mMinds[k];
				int best = -1;
				for (int i = 0; i < getNumPlayers(); ++i)
				{
					if (i == k || i == mThrown || mPlayers[i].mIsOut || mPlayers[k].mLover == i)
						continue;
					const float value = mind.mSuspicion[i] + (mind.mCertain[i] ? 1.0f : 0.0f);
					if (value > ((best < 0) ? 0.82f : (mind.mSuspicion[best] + (mind.mCertain[best] ? 1.0f : 0.0f))))
						best = i;
				}
				if (best < 0)
					continue;
				int spies = 0;
				for (int i = 0; i < getNumPlayers(); ++i)
					spies += (mPlayers[i].mIsSpy && !isNeutral(i) && !mPlayers[i].mIsOut && i != mThrown) ? 1 : 0;
				mGuessBy = k;
				mGuessWho = best;
				mGuess = (spies == 0) ? Guess::GLITCH : Guess::SPY;			// Everybody knows how many there were
			}
		}

		void Game::resolveGuess()
		{
			if (mGuessBy < 0)
				return;
			mIsGuessRight = isGuess(mGuessWho, mGuess);
			if (mPlayers[mGuessWho].mIsOut || (mPlayers[mGuessBy].mIsOut && !mIsGuessRight))
			{
				mGuessBy = -1;				// That one has to go anyway. Those who are thrown out in the same vote may still be right, as the last thing they do
				return;
			}
			--mPlayers[mGuessBy].mUses;
			int who = mIsGuessRight ? mGuessWho : mGuessBy;
			addEvent(Event::GUESSED, who);
			while (who >= 0 && !mPlayers[who].mIsOut)
			{
				Player& player = mPlayers[who];
				player.mIsOut = true;
				player.mOutTick = mTick;
				player.mWasThrown = isHunter(who) || isNeutral(who);
				who = player.mLover;
				if (who >= 0 && !mPlayers[who].mIsOut)
					addEvent(Event::HEARTBREAK, who);
			}
		}

		bool Game::meetsVeteran(int index, int target)
		{
			if (mPlayers[target].mRole != Role::VETERAN || mPlayers[target].mActiveTicks == 0)
				return false;
			addEvent(Event::ALERT, target);
			lockUp(index, target, true);
			return true;
		}

		void Game::useSkill(int index)
		{
			if (!canUseSkill(index))
				return;
			Player& player = mPlayers[index];
			if (touchIllusion(index, (player.mRole == Role::DETECTIVE && findCapsule(index) >= 0) ? -1 : getIllusionInReach(index)))
				return;
			const int target = getSkillTarget(index);
			const auto touch = [&]()
			{
				if (mPlayers[target].mModifier == Modifier::SIXTH_SENSE)
					addEvent(Event::SENSE, target);
			};
			// Somebody else, anybody. Rather not one of those who are right here
			const auto findOther = [&]()
			{
				std::vector<int> others;
				for (int pass = 0; pass < 2 && others.empty(); ++pass)
				{
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != index && !mPlayers[k].mIsOut && !isFriend(index, k) && (pass == 1 || !canSee(index, k)))
							others.push_back(k);
					}
				}
				return others.empty() ? -1 : others[random((uint32_t)others.size())];
			};
			if (isHunter(index) && player.mRole != Role::MORPHLING)
				expose(index);
			switch (player.mRole)
			{
				case Role::ENGINEER:
					--player.mUses;
					mSabotage = Sabotage::NONE;
					mSabotagePause = SABOTAGE_PAUSE;
					for (Player& other : mPlayers)
						other.mRepairs = false;
					addEvent(Event::REPAIRED);
					break;
				case Role::TRACKER:
					player.mTracks = (int8_t)getLook(index, target);
					touch();
					break;
				case Role::SCIENTIST:
					player.mChecks = true;
					player.mSpeedX = 0.0f;
					player.mWorkTicks = 80;
					player.mSkillTicks = 25 * TICKS;
					break;
				case Role::GUARDIAN:
					mPlayers[target].mShieldTicks = 15 * TICKS;
					player.mSkillTicks = 40 * TICKS;
					addEvent(Event::SHIELD, target);
					touch();
					break;
				case Role::MEDIC:
					--player.mUses;
					mPlayers[target].mMedic = (int8_t)index;
					addEvent(Event::SHIELD, target);
					touch();
					break;
				case Role::VETERAN:
					--player.mUses;
					player.mActiveTicks = ALERT_TICKS;
					player.mSkillTicks = ALERT_TICKS + 20 * TICKS;
					break;
				case Role::SHERIFF:
				{
					player.mSkillTicks = 25 * TICKS;
					touch();
					if (meetsVeteran(index, target))
						return;
					const bool isRight = isHunter(target);
					if (isRight)
						player.mArrested = (int8_t)target;
					addEvent(Event::ARREST, isRight ? target : index);
					lockUp(isRight ? target : index, isRight ? index : -1, !isRight);
					return;
				}
				case Role::HUNTSMAN:
					touch();
					if (player.mHasProof)
					{
						// No doubt about it
						if (meetsVeteran(index, target))
							return;
						player.mHasProof = false;
						player.mPrey = -1;
						player.mPreyTicks = 0;
						player.mSkillTicks = 25 * TICKS;
						addEvent(Event::ARREST, target);
						lockUp(target, index, false);
						return;
					}
					player.mPrey = (int8_t)target;
					player.mPreyTicks = PREY_TICKS;
					player.mSkillTicks = PREY_TICKS + 6 * TICKS;
					break;
				case Role::DETECTIVE:
				{
					const int capsule = findCapsule(index);
					if (capsule >= 0)
					{
						player.mScene = (int8_t)mCapsules[capsule].mBy;
						player.mFinding = 0;
						player.mFindingWho = -1;
						examine(index, mCapsules[capsule]);
						player.mSkillTicks = 2 * TICKS;
						break;
					}
					const int look = getLook(index, target);
					player.mFindingWho = (int8_t)look;
					player.mFinding = (target == player.mScene) ? 2 : 1;
					player.mSkillTicks = 20 * TICKS;
					touch();
					if (!player.mIsHuman)
					{
						if (player.mFinding == 2)
							suspect(index, look, 0.6f);
						else
							suspect(index, look, -0.25f);
					}
					addEvent(Event::EXAMINED, index);
					break;
				}
				case Role::GLITCH:
					player.mSkillTicks = 30 * TICKS;
					touch();
					if (meetsVeteran(index, target))
						return;
					cancelWork(target);
					mPlayers[target].mHackTicks = HACK_TICKS;
					addEvent(Event::HACKED, target);
					break;
				case Role::SHAPESHIFTER:
				{
					const int other = findOther();
					if (other < 0)
						return;
					disguise(index, other, DISGUISE_TICKS);
					player.mSkillTicks = 40 * TICKS;
					break;
				}
				case Role::MORPHLING:
					if (player.mSample < 0)
					{
						touch();
						if (meetsVeteran(index, target))
							return;
						player.mSample = (int8_t)target;
						player.mSkillTicks = 3 * TICKS;
						break;
					}
					disguise(index, player.mSample, DISGUISE_TICKS);
					player.mSkillTicks = 32 * TICKS;
					break;
				case Role::PHANTOM:
					notice(index, 0.45f);
					player.mActiveTicks = 7 * TICKS;
					player.mSkillTicks = 35 * TICKS;
					break;
				case Role::SWOOPER:
					notice(index, 0.45f);
					player.mActiveTicks = 4 * TICKS;
					player.mSkillTicks = 32 * TICKS;
					break;
				case Role::BOMBER:
				{
					Bomb bomb;
					bomb.mX = player.mX;
					bomb.mDeck = player.getDeck();
					bomb.mTicks = BOMB_TICKS;
					bomb.mBy = index;
					mBombs.push_back(bomb);
					player.mCooldown = getCooldown();
					player.mSkillTicks = 5 * TICKS;
					addEvent(Event::BOMB, index);
					break;
				}
				case Role::ESCAPIST:
					if (!player.mMarked)
					{
						player.mMarked = true;
						player.mMarkX = player.mX;
						player.mMarkDeck = (int8_t)player.getDeck();
						player.mSkillTicks = 3 * TICKS;
						break;
					}
					notice(index, 0.6f);
					player.mX = player.mMarkX;
					player.mY = (float)getFloor(player.mMarkDeck, player.mX);
					player.mSpeedX = player.mSpeedY = 0.0f;
					player.mOnGround = true;
					player.mMarked = false;
					player.mSkillTicks = 30 * TICKS;
					notice(index, 0.6f);
					addEvent(Event::TELEPORT, index);
					break;
				case Role::HYPNOTIST:
					if (target >= 0)
					{
						touch();
						if (meetsVeteran(index, target))
							return;
						mPlayers[target].mHypnotized = true;
						player.mSkillTicks = 12 * TICKS;
						addEvent(Event::HYPNOTIZED, target);
						break;
					}
					for (Player& other : mPlayers)
					{
						if (other.mHypnotized && !other.mIsOut)
							other.mHypnoTicks = HYPNO_TICKS;
						other.mHypnotized = false;
					}
					player.mSkillTicks = 40 * TICKS;
					addEvent(Event::HYSTERIA, index);
					break;
				case Role::JANITOR:
					notice(index, 0.7f);
					mCapsules.erase(mCapsules.begin() + findCapsule(index));
					player.mCooldown = std::max(player.mCooldown, 5 * TICKS);
					addEvent(Event::CLEANED, index);
					break;
				case Role::ILLUSIONER:
					startIllusion(index);
					break;
				default:
					break;
			}
			addEvent(Event::SKILL, index);
		}

		bool Game::canUseOther(int index) const
		{
			const Player& player = mPlayers[index];
			if (mSetup.mIsHunt)
				return mPhase == Phase::PLAYING && !player.mSeeks && player.mSkillTicks == 0 && getHidingTicksLeft() == 0;
			if (mPhase != Phase::PLAYING || player.mIsOut || player.mVent >= 0 || player.mRide >= 0 || player.mHackTicks > 0 || isBusy(player))
				return false;
			if (player.mRole == Role::ILLUSIONER)
				return true;						// Chooses the next trick
			if (player.mRole == Role::GLITCH)
				return player.mOtherTicks == 0 && player.mActiveTicks == 0 && countActive(false) + countActive(true) > 2;
			return player.mModifier == Modifier::BARRY && player.mCalls > 0 && mSabotage == Sabotage::NONE && player.mOtherTicks == 0;
		}

		void Game::useOther(int index)
		{
			if (!canUseOther(index))
				return;
			Player& player = mPlayers[index];
			if (player.mRole == Role::ILLUSIONER)
			{
				player.mTrick = (Player::Trick)(((int)player.mTrick + 1) % (int)Player::Trick::_NUM);
				addEvent(Event::TRICK_CHOSEN, index);
				return;
			}
			if (player.mRole != Role::GLITCH)
			{
				--player.mCalls;
				callMeeting(index, -1);
				return;
			}
			std::vector<int> others;
			for (int pass = 0; pass < 2 && others.empty(); ++pass)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != index && !mPlayers[k].mIsOut && (pass == 1 || !canSee(index, k)))
						others.push_back(k);
				}
			}
			disguise(index, others[random((uint32_t)others.size())], 10 * TICKS);
			player.mOtherTicks = 35 * TICKS;
			addEvent(Event::SKILL, index);
		}

		void Game::updateSkills(int index)
		{
			Player& player = mPlayers[index];
			player.mSkillTicks = std::max(player.mSkillTicks - 1, 0);
			player.mOtherTicks = std::max(player.mOtherTicks - 1, 0);
			player.mShieldTicks = std::max(player.mShieldTicks - 1, 0);
			player.mHackTicks = std::max(player.mHackTicks - 1, 0);
			player.mHypnoTicks = std::max(player.mHypnoTicks - 1, 0);
			player.mPreyTicks = std::max(player.mPreyTicks - 1, 0);
			if (player.mRole == Role::ILLUSIONER && !player.mIsOut && player.mVent < 0)
			{
				// They remember the last two faces they've been close to
				const int near = getSkillTarget(index);
				if (near >= 0 && near != player.mSample)
				{
					player.mSampleBefore = player.mSample;
					player.mSample = (int8_t)near;
				}
			}
			if (player.mPrey >= 0 && ((player.mPreyTicks == 0 && !player.mHasProof) || mPlayers[player.mPrey].mIsOut))
			{
				player.mPrey = -1;
				player.mPreyTicks = 0;
				player.mHasProof = false;
				player.mSkillTicks = std::min(player.mSkillTicks, 6 * TICKS);
			}
			if (player.mActiveTicks > 0 && --player.mActiveTicks == 0)
			{
				player.mLooksLike = -1;
				if (player.mRole == Role::ENGINEER)
				{
					player.mSkillTicks = 15 * TICKS;
					if (player.mVent >= 0)
						leaveVent(index);				// It's hot in there
				}
				else
				{
					if (player.mRole != Role::VETERAN)
						notice(index, 0.45f);
					addEvent(Event::SKILL, index);
				}
			}
			if (!player.mIsHuman && !player.mWasThrown && ((mTick + (uint32_t)index) % 30) == 0)
				useSkillOfBot(index);
		}

		void Game::useSkillOfBot(int index)
		{
			Player& player = mPlayers[index];
			Mind& mind = mMinds[index];
			if (player.mRole == Role::GLITCH && random(5) == 0 && canUseOther(index))
			{
				useOther(index);
				return;
			}
			if (player.mRole == Role::GUARDIAN && player.mIsOut && player.mSkillTicks == 0 && !isBlocked(index))
			{
				if (random(6) != 0)
					return;
				// Whoever's on their own, and Flickies are fast
				std::vector<int> others;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (!mPlayers[k].mIsOut && !isHunter(k) && mPlayers[k].mVent < 0)
						others.push_back(k);
				}
				if (others.empty())
					return;
				const int target = others[random((uint32_t)others.size())];
				mPlayers[target].mShieldTicks = 15 * TICKS;
				player.mSkillTicks = 40 * TICKS;
				addEvent(Event::SHIELD, target);
				return;
			}
			if (considerIllusion(index) || !(canUseSkill(index) || (player.mRole == Role::ILLUSIONER && player.mSkillTicks == 0 && !player.mIsOut && player.mVent < 0 && player.mRide < 0 && player.mHackTicks == 0 && !isBusy(player))))
				return;

			const int target = getSkillTarget(index);
			const float suspicion = (target >= 0) ? mind.mSuspicion[getLook(index, target)] : 0.0f;
			int seenBy = 0;				// By those who'd wonder about it
			float worst = 0.0f;			// The one they trust the least of those
			const bool isKnown = (target >= 0 && (mMinds[target].mRoleClaim == Role::SHERIFF || mMinds[target].mRoleClaim == Role::DETECTIVE));
			const bool isLater = (mPhaseTicks > 35 * TICKS);
			int close = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == index || mPlayers[k].mIsOut || isFriend(index, k) || mPlayers[k].mVent >= 0)
					continue;
				if (canSee(k, index))
				{
					++seenBy;
					worst = std::max(worst, mind.mSuspicion[getLook(index, k)]);
				}
				close += (mPlayers[k].getDeck() == player.getDeck() && std::fabs(mPlayers[k].mX - player.mX) < (float)BOMB_REACH && !isSpared(index, k)) ? 1 : 0;
			}
			bool uses = false;
			switch (player.mRole)
			{
				case Role::ENGINEER:		uses = (random((mSabotage == Sabotage::ENGINE) ? 8 : 40) == 0);  break;
				case Role::TRACKER:			uses = (suspicion > 0.35f || (target >= 0 && isLater && suspicion > 0.12f && random(12) == 0));  break;
				case Role::SCIENTIST:		uses = (random(isLater ? 14 : 45) == 0);  break;
				case Role::MEDIC:			uses = (suspicion < 0.30f && random(isKnown ? 2 : (suspicion < 0.12f) ? 6 : 14) == 0);  break;
				case Role::VETERAN:			uses = (seenBy == 1 && random((worst > 0.3f) ? 3 : 16) == 0);  break;
				case Role::SHERIFF:			uses = (player.mLover != target && (suspicion > ((countActive(false) <= 5) ? 0.48f : 0.54f) || (target >= 0 && mind.mCertain[getLook(index, target)])));  break;
				case Role::HUNTSMAN:		uses = player.mHasProof || (suspicion > 0.33f) || (target >= 0 && isLater && random(14) == 0);  break;
				case Role::DETECTIVE:		uses = (findCapsule(index) >= 0 || random((suspicion > 0.25f) ? 2 : 9) == 0);  break;
				case Role::GLITCH:			uses = (random((player.mCooldown < 3 * TICKS && seenBy <= 1) ? 2 : isKnown ? 3 : 10) == 0);  break;		// Best right before it happens, or somebody who knows too much
				case Role::SHAPESHIFTER:	uses = (seenBy == 0 && (mind.mPlan == Plan::FLEE || (player.mCooldown < 6 * TICKS && random(5) == 0)));  break;
				case Role::PHANTOM:			uses = (seenBy == 0 && (mind.mPlan == Plan::FLEE || (player.mCooldown < 2 * TICKS && random(8) == 0)));  break;
				case Role::MORPHLING:		uses = (player.mSample < 0) ? (target >= 0 && !isFriend(index, target) && random(3) == 0) : (seenBy == 0 && (mind.mPlan == Plan::FLEE || (player.mCooldown < 5 * TICKS && random(5) == 0)));  break;
				case Role::SWOOPER:			uses = (seenBy == 0 && player.mCooldown < 2 * TICKS && random(5) == 0);  break;
				case Role::BOMBER:			uses = (close >= 2 && seenBy <= 3 && random(4) == 0);  break;
				case Role::ESCAPIST:		uses = !player.mMarked ? (seenBy == 0 && random(12) == 0) : (mind.mPlan == Plan::FLEE && seenBy == 0);  break;
				case Role::HYPNOTIST:
				{
					int ready = 0;
					for (const Player& other : mPlayers)
						ready += (other.mHypnotized && !other.mIsOut) ? 1 : 0;
					uses = (target >= 0) ? (random(3) == 0) : (ready >= 2 && player.mCooldown < 3 * TICKS && random(4) == 0);
					break;
				}
				case Role::JANITOR:			uses = (seenBy == 0 && random(2) == 0);  break;
				case Role::ILLUSIONER:		planTrick(index, seenBy);  return;
				default:					break;
			}
			if (uses && getIllusionInReach(index) < 0)		// (That's been decided already)
				useSkill(index);
		}

		void Game::updateBombs()
		{
			mDoorPause = std::max(mDoorPause - 1, 0);
			for (int room = 0; room < MAX_ROOMS; ++room)
			{
				if (mDoorTicks[room] > 0)
				{
					--mDoorTicks[room];
					mShutTick[room] = mTick;
				}
			}
			for (Player& player : mPlayers)
			{
				if (!player.mIsOut && mDoorTicks[player.getRoom()] > 0)
				{
					player.mLockedRoom = (int8_t)player.getRoom();
					player.mLockedTick = mTick;
				}
			}

			mCapsules.erase(std::remove_if(mCapsules.begin(), mCapsules.end(), [&](const Capsule& capsule) { return capsule.mMelts && mTick - capsule.mTick >= (uint32_t)MELT_TICKS; }), mCapsules.end());

			for (size_t k = 0; k < mBombs.size(); )
			{
				if (--mBombs[k].mTicks > 0)
				{
					++k;
					continue;
				}
				const Bomb bomb = mBombs[k];
				mBombs.erase(mBombs.begin() + k);
				addEvent(Event::BOOM, bomb.mBy);
				int left = 2;
				for (int i = 0; i < getNumPlayers() && left > 0; ++i)
				{
					Player& player = mPlayers[i];
					if (player.mIsOut || player.mVent >= 0 || player.mRide >= 0 || i == bomb.mBy || isFriend(bomb.mBy, i) || player.getDeck() != bomb.mDeck || std::fabs(player.mX - bomb.mX) > (float)BOMB_REACH || std::fabs(player.mY - (float)getFloor(bomb.mDeck, bomb.mX)) > 50.0f)
						continue;
					if (player.mShieldTicks > 0 || player.mMedic >= 0)
					{
						player.mShieldTicks = 0;
						player.mMedic = -1;
						addEvent(Event::SHIELDED, i);
						continue;
					}
					--left;
					++mMinds[bomb.mBy].mCaptures;
					++mTotalCaptures;
					lockUp(i, bomb.mBy, true);
					if (mPhase != Phase::PLAYING)
						return;
				}
			}
		}

		void Game::lockUp(int victim, int by, bool leavesCapsule)
		{
			Player& player = mPlayers[victim];
			if (player.mIsOut)
				return;
			if (player.mRide >= 0)
				endRide(victim);					// There, and not halfway
			const float x = player.mX;
			const int deck = player.getDeck();
			if (leavesCapsule)
			{
				Capsule capsule;
				capsule.mWho = victim;
				capsule.mX = x;
				capsule.mDeck = deck;
				capsule.mTick = mTick;
				capsule.mBy = by;
				capsule.mMelts = (by >= 0 && mPlayers[by].mRole == Role::VIPER);
				mCapsules.push_back(capsule);
			}
			player.mIsOut = true;
			player.mOutTick = std::max<uint32_t>(mTick, 1);
			player.mWasThrown = isHunter(victim) || isNeutral(victim);		// The others may go on with their work as a Flicky
			player.mStation = -1;
			player.mRepairs = false;
			player.mTampers = false;
			player.mChecks = false;
			player.mWatch = 0;
			player.mVent = -1;
			player.mSpeedX = 0.0f;
			player.mSpeedY = -1.5f;
			player.mY -= 24.0f;
			player.mActiveTicks = 0;
			player.mLooksLike = -1;
			player.mTracks = -1;
			player.mHypnotized = false;
			player.mHypnoTicks = 0;
			player.mHackTicks = 0;
			player.mBaitTicks = 0;
			mMinds[victim].mPlan = Plan::IDLE;
			mMinds[victim].mPause = 60;
			if (player.mRole == Role::HYPNOTIST)
			{
				// That was that
				for (Player& other : mPlayers)
				{
					other.mHypnotized = false;
					other.mHypnoTicks = 0;
				}
			}
			addEvent(Event::CAPTURE, victim);
			if (player.mRole == Role::NOISEMAKER)
			{
				mNoise.mX = x;
				mNoise.mDeck = deck;
				mNoise.mTicks = 9 * TICKS;
				mNoise.mWho = victim;
				addEvent(Event::NOISE, victim);
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					Mind& mind = mMinds[k];
					if (mPlayers[k].mIsOut || isHunter(k) || mPlayers[k].mIsHuman || mind.mPlan == Plan::REPORT || mind.mPlan == Plan::BUTTON || random(3) == 0)
						continue;
					cancelWork(k);
					mind.mPlan = Plan::WANDER;
					mind.mPlanTicks = 15 * TICKS;
					mind.mPause = 15 + (int)random(30);
					mind.mGoalX = x;
					mind.mGoalDeck = deck;
				}
			}
			if (player.mLover >= 0 && !mPlayers[player.mLover].mIsOut)
			{
				addEvent(Event::HEARTBREAK, player.mLover);
				lockUp(player.mLover, -1, true);
				return;
			}
			checkEnding();
		}

		void Game::finishVitals(int bot)
		{
			mPlayers[bot].mChecks = false;
			mPlayers[bot].mWatch = 0;
			Mind& mind = mMinds[bot];
			mind.mPlan = Plan::IDLE;
			mind.mPause = 20;
			bool isMissing = false;
			for (const Player& player : mPlayers)
				isMissing = isMissing || (player.mIsOut && player.mOutTick != 0);
			if (!isMissing || isHunter(bot))
				return;
			mind.mScanned = true;
			if (mPlayers[bot].mCalls > 0 && random(3) != 0)
			{
				mind.mPlan = Plan::BUTTON;
				mind.mPlanTicks = 15 * TICKS;
				mind.mGoalX = (float)getMap().mButtonX;
				mind.mGoalDeck = getMap().mHall / getMap().mPerDeck;
			}
		}


		// ----- Wawario -----

		void Game::updateVisitor()
		{
			const float SPEED = 4.3f;
			Visitor& visitor = mVisitor;
			if (visitor.mStage == Visitor::AWAY || visitor.mStage == Visitor::STAYS)
			{
				const bool wasHere = (visitor.mStage == Visitor::STAYS);
				if (wasHere)
				{
					// Up and down, as if it was all his. Neither doors nor walls can stop him
					++visitor.mTicks;
					const float floor = (float)getFloor(visitor.mDeck, visitor.mX);
					visitor.mY += std::max(-5.0f, std::min(floor - visitor.mY, 5.0f));
					if (visitor.mRest > 0)
						--visitor.mRest;
					else if (std::fabs(visitor.mGoal - visitor.mX) > 2.0f)
					{
						visitor.mToRight = (visitor.mGoal > visitor.mX);
						visitor.mX += visitor.mToRight ? 1.8f : -1.8f;
					}
					else
					{
						const int column = std::max(0, std::min((int)visitor.mX / ROOM_WIDTH, getMap().mPerDeck - 1));
						const int next = column + (int)random(3) - 1;
						const int there = (next >= 0 && next < getMap().mPerDeck && getMap().hasRoom(visitor.mDeck * getMap().mPerDeck + next)) ? next : column;
						visitor.mGoal = (float)(there * ROOM_WIDTH + 60 + (int)random(ROOM_WIDTH - 120));
						visitor.mRest = 2 * TICKS + (int)random(4 * TICKS);
						visitor.mTicks = 0;
					}
				}
				if (mVisitTicks == 0 || --mVisitTicks > 0)
					return;
				std::vector<int> targets;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (!mPlayers[k].mIsOut && mPlayers[k].mVent < 0 && mPlayers[k].mRide < 0)
						targets.push_back(k);
				}
				if (targets.empty())
				{
					mVisitTicks = 60;				// He just tries again
					return;
				}
				if (wasHere)
				{
					// Somebody who isn't too far away, if there's anybody
					std::vector<int> near;
					for (const int k : targets)
					{
						if (std::fabs(mPlayers[k].mX - visitor.mX) + std::fabs(mPlayers[k].mY - visitor.mY) * 2.0f < 1100.0f)
							near.push_back(k);
					}
					if (!near.empty())
						targets.swap(near);
				}
				const Visitor before = visitor;
				visitor = Visitor();
				visitor.mWasHere = wasHere;
				visitor.mStage = Visitor::COMES;
				visitor.mTarget = targets[random((uint32_t)targets.size())];
				// The last one's for good, so that's rare even for him
				visitor.mGag = (random(mHasVisited ? 40 : 12) == 0) ? Gag::LAUNCH : (Gag)random((uint32_t)Gag::LAUNCH);
				if (!mHoles.empty() && !mSetup.mIsHunt)
				{
					// They've thrown him out, and he's back. Now for those who have booed him! But he doesn't forget his fans, either
					std::vector<int> booers, fans;
					for (const int k : targets)
					{
						if (mBooers >> k & 1)
							booers.push_back(k);
						else if (mFans >> k & 1)
							fans.push_back(k);
					}
					if (!fans.empty() && (booers.empty() || random(100) < 35))
					{
						visitor.mMood = Visitor::GRATEFUL;
						visitor.mTarget = fans[random((uint32_t)fans.size())];
						visitor.mGag = Gag::HELP;
					}
					else if (!booers.empty())
					{
						static const Gag REVENGE[7] = { Gag::BONK, Gag::SQUASH, Gag::CARRY, Gag::STINK, Gag::DIZZY, Gag::SHOUT, Gag::LAUNCH };
						visitor.mMood = Visitor::ANGRY;
						visitor.mTarget = booers[random((uint32_t)booers.size())];
						visitor.mGag = REVENGE[random(7)];
					}
				}
				if (mSetup.mWantsGag >= 0)
					visitor.mGag = (Gag)mSetup.mWantsGag;
				// From the side where there's more room, and not out of thin air
				const Player& target = mPlayers[visitor.mTarget];
				const float width = (float)getMap().getWidth();
				visitor.mToRight = (target.mX > width * 0.5f);
				visitor.mX = target.mX + (visitor.mToRight ? -330.0f : 330.0f);
				visitor.mY = (float)getFloor(target.getDeck(), visitor.mX);
				if (wasHere)
				{
					visitor.mX = before.mX;
					visitor.mY = before.mY;
					visitor.mToRight = (target.mX > visitor.mX);
				}
				addEvent(Event::VISIT, visitor.mTarget);
				mHasVisited = true;
				return;
			}

			++visitor.mTicks;
			Player& target = mPlayers[visitor.mTarget];
			if (visitor.mStage == Visitor::LEAVES)
			{
				if (mSetup.mIsHunt)
				{
					visitor.mX += visitor.mToRight ? SPEED : -SPEED;
					if (visitor.mTicks > 110)
						dismissVisitor();
					return;
				}
				// Just a few steps away
				const float next = visitor.mX + (visitor.mToRight ? SPEED : -SPEED);
				const int deck = std::max(0, std::min((int)(visitor.mY - 1.0f) / DECK_HEIGHT, getMap().mDecks - 1));
				if (visitor.mTicks < 60 && next > 40.0f && next < (float)getMap().getWidth() - 40.0f && getMap().hasRoom(deck * getMap().mPerDeck + (int)next / ROOM_WIDTH))
					visitor.mX = next;
				if (visitor.mTicks > 110)
					settleVisitor(visitor.mX, deck);
				return;
			}
			if (target.mIsOut && !(visitor.mStage == Visitor::ACTS && visitor.mGag == Gag::LAUNCH))
			{
				visitor.mStage = Visitor::LEAVES;
				visitor.mTicks = 0;
				addEvent(Event::VISITOR_LEAVES, visitor.mTarget);
				return;
			}
			if (visitor.mStage == Visitor::COMES)
			{
				// Neither doors nor floors can stop him
				if (target.mVent < 0 && target.mRide < 0)
				{
					const float floor = (float)getFloor(target.getDeck(), visitor.mX);
					visitor.mY += std::max(-5.0f, std::min(floor - visitor.mY, 5.0f));
					if (std::fabs(target.mX - visitor.mX) > SPEED)
					{
						visitor.mToRight = (target.mX > visitor.mX);
						visitor.mX += visitor.mToRight ? SPEED : -SPEED;
					}
					if (std::fabs(target.mX - visitor.mX) < 20.0f && std::fabs(floor - visitor.mY) < 1.0f)
					{
						if (visitor.mGag == Gag::LAUNCH && !mayLaunch(visitor.mTarget))
							visitor.mGag = Gag::BONK;
						visitor.mStage = Visitor::ACTS;
						visitor.mTicks = 0;
						if (visitor.mGag != Gag::BONK && visitor.mGag != Gag::STINK)
							playGag();
						return;
					}
				}
				if (visitor.mTicks > 12 * TICKS)
				{
					visitor.mStage = Visitor::LEAVES;		// Too fast for him
					visitor.mTicks = 0;
					addEvent(Event::VISITOR_LEAVES, visitor.mTarget);
				}
				return;
			}

			int duration = 3 * TICKS;
			if (visitor.mGag == Gag::BONK || visitor.mGag == Gag::STINK)
			{
				// These take a moment
				const int windup = (visitor.mGag == Gag::BONK) ? BONK_TICKS : BURP_TICKS;
				if (visitor.mTicks < windup)
				{
					target.mStunTicks = 2;
					target.mSpeedX = 0.0f;
				}
				else if (visitor.mTicks == windup)
					playGag();
			}
			if (visitor.mGag == Gag::LAUNCH)
			{
				duration = 4 * TICKS;
				if (visitor.mTicks < LAUNCH_TICKS)
					target.mStunTicks = 2;
				else if (visitor.mTicks == LAUNCH_TICKS)
				{
					// Through the roof, and gone. There's no capsule to be found
					addEvent(Event::LAUNCHED, visitor.mTarget);
					lockUp(visitor.mTarget, -1, false);
					return;
				}
			}
			if (visitor.mGag == Gag::SQUASH)
			{
				duration = 4 * TICKS;
				target.mStunTicks = 2;
				target.mSpeedX = 0.0f;
				visitor.mX = target.mX;
			}
			else if (visitor.mGag == Gag::CARRY)
			{
				duration = 7 * TICKS;
				target.mStunTicks = 2;
				if (std::fabs(visitor.mGoal - visitor.mX) > SPEED)
				{
					visitor.mToRight = (visitor.mGoal > visitor.mX);
					visitor.mX += visitor.mToRight ? SPEED : -SPEED;
					target.mX = visitor.mX;
					target.mY = visitor.mY - 76.0f;
					target.mSpeedX = target.mSpeedY = 0.0f;
					target.mOnGround = false;
				}
				else
					duration = visitor.mTicks;			// And drops them
			}
			if (visitor.mTicks >= duration)
			{
				visitor.mStage = Visitor::LEAVES;
				visitor.mTicks = 0;
				addEvent(Event::VISITOR_LEAVES, visitor.mTarget);
			}
		}

		bool Game::mayLaunch(int player) const
		{
			// He's funny, but he doesn't decide who wins
			const int spies = countActive(true);
			const int others = countActive(false);
			const Player& target = mPlayers[player];
			return (target.mShieldTicks <= 0 && target.mMedic < 0 && target.mLover < 0 && !isNeutral(player) && (isHunter(player) ? (spies > 1) : (others > spies + 3)));
		}

		void Game::playGag()
		{
			const int index = mVisitor.mTarget;
			Player& target = mPlayers[index];
			target.mStation = -1;
			target.mRepairs = false;
			target.mChecks = false;
			target.mWatch = 0;
			target.mTampers = false;
			target.mWorkTicks = 0;
			switch (mVisitor.mGag)
			{
				case Gag::BONK:
					target.mSpeedX = mVisitor.mToRight ? 2.7f : -2.7f;
					target.mSpeedY = -5.0f;
					target.mOnGround = false;
					target.mRolling = true;
					target.mSprung = true;
					target.mStunTicks = 80;
					break;
				case Gag::CARRY:
				{
					// To the next room, or the one after that
					const float way = (float)ROOM_WIDTH * (0.8f + randomFloat());
					const float width = (float)getMap().getWidth();
					const bool toRight = (target.mX + way > width - 60.0f) ? false : (target.mX - way < 60.0f) ? true : (random(2) == 0);
					mVisitor.mGoal = std::max(60.0f, std::min(target.mX + (toRight ? way : -way), width - 60.0f));
					// Not into the gaps
					if (!getMap().hasRoom(target.getDeck() * getMap().mPerDeck + (int)mVisitor.mGoal / ROOM_WIDTH))
						mVisitor.mGoal = (float)(target.getRoom() % getMap().mPerDeck * ROOM_WIDTH) + (toRight ? (float)(ROOM_WIDTH - 60) : 60.0f);
					break;
				}
				case Gag::STINK:
					target.mStinkTicks = 30 * TICKS;
					target.mStunTicks = 50;
					break;
				case Gag::DIZZY:
					target.mStunTicks = 40;
					target.mDizzyTicks = 9 * TICKS;
					break;
				case Gag::HELP:
				{
					// He's in a good mood. And nobody touches his fans for a while
					if (mVisitor.mMood == Visitor::GRATEFUL)
						target.mShieldTicks = std::max(target.mShieldTicks, 25 * TICKS);
					for (Job& job : target.mJobs)
					{
						if (job.mDone)
							continue;
						job.mDone = true;
						addEvent(Event::JOB_DONE, index);
						break;
					}
					break;
				}
				case Gag::SHOUT:
					// WAAA! So everybody knows where they are
					target.mStunTicks = 60;
					mNoise.mX = target.mX;
					mNoise.mDeck = target.getDeck();
					mNoise.mTicks = 8 * TICKS;
					mNoise.mWho = index;
					break;
				default:
					break;
			}
			addEvent(Event::VISITED, index);
			checkEnding();
		}

		void Game::settleVisitor(float x, int deck)
		{
			mVisitor = Visitor();
			mVisitor.mStage = Visitor::STAYS;
			mVisitor.mX = mVisitor.mGoal = x;
			mVisitor.mDeck = deck;
			mVisitor.mY = (float)getFloor(deck, x);
			mVisitor.mRest = 3 * TICKS;
			mVisitTicks = 16 * TICKS + (int)random(26 * TICKS);		// Until he thinks of something new
		}
		void Game::dismissVisitor()
		{
			// Just for the meeting. Only being voted out keeps him away
			mVisitor = Visitor();
		}

		// ----- Throwing him out -----

		int Game::chooseOther(int bot, int best, float certainty)
		{
			// Whoever isn't sure could at least get rid of him. The more of them think so, and the more he's been told off, the better
			if (!isWawarioAround() || (best >= 0 && certainty > 0.6f))
				return best;
			float chance = 0.10f + mMinds[bot].mTraits.mBold * 0.15f;
			for (int k = 0; k < getNumPlayers(); ++k)
				chance += (mVotes[k] == WAWARIO_VOTE) ? 0.14f : 0.0f;
			chance += hasRapped() ? 0.10f : 0.0f;		// They've heard enough
			for (const Line& line : mLines)
				chance += (line.mSay != Say::WAWARIO) ? 0.0f : (line.mExtra == 1) ? -0.05f : (line.mExtra == 0 || line.mExtra == 5) ? 0.12f : 0.03f;
			chance *= (best >= 0) ? 0.6f : 1.0f;
			return (randomFloat() < std::min(chance, 0.9f)) ? WAWARIO_VOTE : best;
		}

		void Game::throwWawario()
		{
			// Is that it? The first time it's more likely that he comes back
			Hole hole = { 0, 0 };
			if ((int)random(100) < (mHoles.empty() ? 45 : 20) && (int)mHoles.size() < MAX_HOLES && findHole(hole))
				mHoles.push_back(hole);
			else
				mIsWawarioGone = true;
		}

		bool Game::findHole(Hole& outHole)
		{
			// Some rooms are outside or have a view, so there's no wall
			const Map& map = getMap();
			std::vector<Hole> places;
			std::vector<Hole> crossed;		// By a ride
			for (const Ride& ride : map.mRides)
			{
				for (int ticks = 0; ticks <= ride.getTicks(); ticks += 4)
				{
					float x = 0.0f;
					float y = 0.0f;
					ride.getPosition(ticks, false, x, y);
					crossed.push_back({ getRoomAt(x, y), (int)x });
				}
			}
			for (int room = 0; room < map.getNumRooms(); ++room)
			{
				if (((map.mInside >> room) & 1) == 0 || !map.hasRoom(room) || room == map.mHall || std::any_of(mHoles.begin(), mHoles.end(), [&](const Hole& hole) { return hole.mRoom == room; }))
					continue;
				const int left = room % map.mPerDeck * ROOM_WIDTH;
				std::vector<Hole> free;
				for (int x = HOLE_REACH + 12; x <= ROOM_WIDTH - HOLE_REACH - 12; x += 6)
				{
					// Nothing may be in front of it
					const auto isClose = [&](int place, int reach)  { return std::abs(place - (left + x)) < HOLE_REACH + reach; };
					bool fits = true;
					for (const Platform& platform : map.mPlatforms)
						fits = fits && !(platform.mRoom == room && platform.mX < x + HOLE_REACH && platform.mX + platform.mWidth > x - HOLE_REACH);
					for (const Shaft& shaft : map.mShafts)
					{
						fits = fits && !(shaft.mDeck == room / map.mPerDeck && isClose(shaft.mSpringX, 10));
						fits = fits && !(shaft.mDeck == room / map.mPerDeck && isClose(shaft.mTrapX, TRAP_WIDTH / 2));
					}
					for (const Station& station : map.mStations)
						fits = fits && !(station.mRoom == room && isClose(station.mX, 4));
					for (const Vent& vent : map.mVents)
						fits = fits && !(vent.mRoom == room && isClose(vent.mX, 10));
					for (const Lever& lever : map.mLevers)
						fits = fits && !(lever.mRoom == room && isClose(lever.mX, 6));
					for (int k = 0; k < 3; ++k)
						fits = fits && !(map.mRepairRoom[k] == room && isClose(map.mRepairX[k], 6));
					fits = fits && !(map.mVitalsRoom == room && isClose(map.mVitalsX, 10));
					for (const Hole& place : crossed)
						fits = fits && !(place.mRoom == room && isClose(place.mX, 26));
					if (fits)
						free.push_back({ room, x });
				}
				if (!free.empty())
					places.push_back(free[random((uint32_t)free.size())]);
			}
			if (places.empty())
				return false;
			outHole = places[random((uint32_t)places.size())];
			return true;
		}

		// ----- The showdown -----

		void Game::findCornered()
		{
			int active = 0;
			uint32_t accusers[MAX_PLAYERS] = { 0 };
			for (int k = 0; k < getNumPlayers(); ++k)
				active += mPlayers[k].mIsOut ? 0 : 1;
			for (const Line& line : mLines)
			{
				if (line.mWho >= 0 && line.mFrom >= 0 && line.mWho != line.mFrom && isAccusing(line.mSay))
					accusers[line.mWho] |= (1u << line.mFrom);
				else if (line.mWho >= 0 && line.mFrom >= 0 && (line.mSay == Say::DOUBT || line.mSay == Say::VOUCH || line.mSay == Say::BACK || line.mSay == Say::CONVINCED || line.mSay == Say::FAIRPOINT || line.mSay == Say::TAKEBACK || line.mSay == Say::LEAVEALONE || line.mSay == Say::HEAROUT))
					accusers[line.mWho] &= ~(1u << line.mFrom);		// Has changed their mind
			}
			// Whoever has been caught lying doesn't count anymore. That's a way out, if it can be shown
			uint32_t liars = 0;
			for (const Line& line : mLines)
			{
				if (line.mWho >= 0 && (line.mSay == Say::NOTWITHME || line.mSay == Say::SAWYOU || line.mSay == Say::METHERE || line.mSay == Say::NOVENT || line.mSay == Say::BEFORE))
					liars |= (1u << line.mWho);
			}
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if ((liars & (1u << k)) == 0)
					accusers[k] &= ~liars;
			}
			const int needed = std::max(3, active / 2);
			int best = -1;
			int most = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				int count = 0;
				for (uint32_t bits = accusers[k]; bits != 0; bits &= bits - 1)
					++count;
				if (!mPlayers[k].mIsOut && count >= needed && (count > most || (count == most && k == mCornered)))
				{
					best = k;
					most = count;
				}
			}
			mAgainst = (best >= 0) ? accusers[best] : 0;
			if (best == mCornered)
				return;
			mCornered = best;
			if (best < 0)
				return;
			mOvertime = std::max(mOvertime, std::max(mPhaseTicks + 25 * TICKS - getTalkingTicks(), 0));
			mMinds[best].mTurn = std::min(mMinds[best].mTurn, 40);
		}

		std::vector<Line> Game::getOpenAccusations(int against) const
		{
			std::vector<Line> list;
			for (size_t k = mLines.size(); k > 0; --k)
			{
				const Line& line = mLines[k - 1];
				if (line.mWho == against && line.mFrom >= 0 && line.mFrom != against && !line.mIsAnswered && !mPlayers[line.mFrom].mIsOut && isAccusing(line.mSay) &&
					std::none_of(list.begin(), list.end(), [&](const Line& other) { return other.mFrom == line.mFrom || other.mSay == line.mSay; }))
					list.push_back(line);
			}
			return list;
		}

		void Game::judgeDefense(Line line)
		{
			// Everybody's against them, but they also listen now. What counts is an answer to what has really been said, and what can be proven
			const int from = line.mFrom;
			if (from < 0 || from != mCornered || mPhase != Phase::TALKING)
				return;
			for (size_t k = 0; k + 1 < mLines.size(); ++k)
			{
				const Line& other = mLines[k];
				if (other.mFrom == from && other.mSay == line.mSay && other.mWho == line.mWho && other.mPlace == line.mPlace && other.mExtra == line.mExtra)
					return;							// "You've said that already"
			}
			const auto convince = [&](int bot, float change)
			{
				if (bot == from || mPlayers[bot].mIsOut || mPlayers[bot].mIsHuman)
					return;
				suspect(bot, from, change * (0.7f + mMinds[bot].mTraits.mGullible * 0.6f));
			};
			const auto convinceAll = [&](float change)
			{
				if (change < 0.0f)
				{
					// The more there was already, the less is left to gain
					change *= std::max(1.0f - mRelief / 0.42f, 0.0f);
					mRelief -= change;
				}
				for (int k = 0; k < getNumPlayers(); ++k)
					convince(k, change);
			};

			if (line.mSay == Say::ALLWRONG)
			{
				for (Mind& mind : mMinds)
					mind.mPatience = std::min(mind.mPatience + 0.05f, 0.30f);
				return;
			}
			if (line.mSay == Say::HARDALIBI)
			{
				// The other one knows whether that's true
				const int who = line.mWho;
				const bool isTrue = (who >= 0 && (isFriend(who, from) || mMinds[who].mSeen[from].mTogether > 2 * TICKS));
				convinceAll(isTrue ? -0.20f : 0.07f);
			}
			else if (line.mSay == Say::HARDJOB)
			{
				bool isTrue = false;
				for (const Job& job : mPlayers[from].mJobs)
					isTrue = isTrue || (job.mDone && getMap().mStations[job.mStation].mRoom == line.mPlace);
				if (isTrue || random(5) < 2)		// Not every lie gets noticed
					convinceAll(-0.15f);
				else
					convinceAll(0.07f);
				for (int k = 0; k < getNumPlayers() && isTrue; ++k)
				{
					if (mMinds[k].mSeenWork[from])
						convince(k, -0.12f);
				}
			}
			else
			{
				static const Say LAME[] = { Say::FAIRPOINT, Say::TAKEBACK, Say::WHATEVER, Say::STANDBY, Say::REGRET, Say::SAYSYOU, Say::ADMIT, Say::DUNNO, Say::NOJOB, Say::VOTEDARE, Say::CONFESS, Say::HOHO };
				if (std::find(std::begin(LAME), std::end(LAME), line.mSay) != std::end(LAME))
					return;
				for (size_t k = mLines.size() - 1; k > 0; --k)
				{
					Line& accusation = mLines[k - 1];
					if (accusation.mWho != from || accusation.mFrom < 0 || accusation.mFrom == from || accusation.mIsAnswered || !isAccusing(accusation.mSay))
						continue;
					const std::vector<Say> answers = getComebacks(accusation);
					if (std::find(answers.begin(), answers.end(), line.mSay) == answers.end())
						continue;
					// That fits! Everybody who has said the same gets it as well
					const Say about = accusation.mSay;
					const bool isSmooth = isHunter(from) && random(5) < 2;		// Lies don't always hold
					convince(accusation.mFrom, isSmooth ? -0.04f : -0.14f);
					convinceAll(isSmooth ? 0.0f : -0.065f);
					for (Line& other : mLines)
					{
						if (other.mWho == from && other.mSay == about && !other.mIsAnswered)
						{
							other.mIsAnswered = true;
							if (other.mFrom >= 0 && other.mFrom != from && other.mFrom != accusation.mFrom)
								convince(other.mFrom, isSmooth ? 0.0f : -0.08f);
						}
					}
					break;
				}
			}

			// Who has had enough of this?
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Mind& mind = mMinds[k];
				if (k == from || mPlayers[k].mIsOut || mPlayers[k].mIsHuman || ((mAgainst >> k) & 1) == 0 || mind.mCertain[from] || mind.mTakesBack >= 0)
					continue;
				if (mind.mSuspicion[from] < 0.45f + mind.mTraits.mGullible * 0.10f && random(3) != 0)
				{
					mind.mTakesBack = from;
					mind.mTurn = std::min(mind.mTurn, 60 + (int)random(160));
				}
			}
		}

		bool Game::isTakenForJester(int index) const
		{
			return std::any_of(mLines.begin(), mLines.end(), [index](const Line& line) { return line.mWho == index && (line.mSay == Say::JESTERISH || line.mSay == Say::JESTERTRAP); });
		}

		int Game::getOddness(const Line& line) const
		{
			const bool isOdd = (line.mSay == Say::ADMIT || line.mSay == Say::HOHO || line.mSay == Say::DUNNO || line.mSay == Say::NOJOB || line.mSay == Say::CORRECT || (line.mSay == Say::ALONE && line.mPlace == mMeetingPlace));
			return (line.mSay == Say::VOTEDARE) ? 2 : isOdd ? 1 : 0;
		}

		int Game::getOddness(int who) const
		{
			int sum = 0;
			for (const Line& line : mLines)
				sum += (line.mFrom == who) ? getOddness(line) : 0;
			return sum;
		}

		int Game::findOdd(int bot) const
		{
			int counts[MAX_PLAYERS] = { 0 };
			int best = -1;
			for (const Line& line : mLines)
			{
				if (line.mFrom < 0 || line.mFrom == bot || mPlayers[line.mFrom].mIsOut || isFriend(bot, line.mFrom))
					continue;
				counts[line.mFrom] += getOddness(line);
				if (counts[line.mFrom] >= 2 && (best < 0 || counts[line.mFrom] > counts[best]))
					best = line.mFrom;
			}
			return best;
		}

		bool Game::playJester(int bot, int place)
		{
			// They win if the others throw them out. But nobody would do that if it's too clear that they want it
			Mind& mind = mMinds[bot];
			int said = 0;
			int odd = 0;
			for (const Line& line : mLines)
			{
				said += (line.mFrom == bot) ? 1 : 0;
				odd += (line.mFrom == bot && getOddness(line) > 0) ? 1 : 0;
			}
			if (isTakenForJester(bot))
			{
				// Oh no, they know! Quickly, as innocent as a spy who's been caught
				if (random(2) == 0)
					return false;
				const Say say = !hasBeenSaid(Say::DENY, bot) ? Say::DENY : !hasBeenSaid(Say::TRUSTME, bot) ? Say::TRUSTME : Say::NONE;
				if (say == Say::NONE)
					return false;
				addLine(bot, say, -1, -1);
				return true;
			}
			// Everybody's against them already? Then that's enough
			float against = 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
				against += (k != bot && !mPlayers[k].mIsOut) ? mMinds[k].mSuspicion[bot] : 0.0f;
			const bool isEnough = (against > 0.62f * (float)(countActive(false) - 1));
			if (said >= 4 || isEnough || random(100) >= 40)
				return false;
			// One odd thing is a clumsy spy, and two of them in a row a Jester. So there's a second one only much later, if nobody has minded the first
			const bool isLate = (mPhaseTicks > getTalkingTicks() * 3 / 5);
			if (odd >= 2 || (odd == 1 && !(isLate && against < 0.35f * (float)(countActive(false) - 1))))
				return false;

			const auto say = [&](Say what, int who, int where)
			{
				if (hasBeenSaid(what, bot))
					return false;
				addLine(bot, what, who, where);
				return true;
			};
			switch (mind.mTactic)
			{
				case Tactic::LOITERER:
					// Has been there, and doesn't have a good reason for it
					if (mMeetingPlace >= 0 && say(Say::ALONE, -1, mMeetingPlace))
						return true;
					return say((random(2) == 0) ? Say::ADMIT : Say::DUNNO, -1, -1);
				case Tactic::LIAR:
				{
					int other = randomRoom();
					if (mind.mClaim < 0)
						return say(Say::WHERE, -1, other);
					if (other == mind.mClaim)
						other = place;
					return (other != mind.mClaim && say(Say::CORRECT, -1, other)) || say(Say::NOJOB, -1, -1);
				}
				case Tactic::ACCUSER:
				{
					// Always another one
					int who = -1;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && !mPlayers[k].mIsOut && std::none_of(mLines.begin(), mLines.end(), [&](const Line& line) { return line.mFrom == bot && line.mWho == k; }) && (who < 0 || random(3) == 0))
							who = k;
					}
					return who >= 0 && (say(Say::BET, who, -1) || say(Say::SUSPECT, who, -1) || say(Say::QUICK, who, -1));
				}
				case Tactic::DARER:
					// Not right at the start
					if (said == 0)
						return say(Say::HOHO, -1, -1);
					return say((said >= 3) ? Say::VOTEDARE : Say::ADMIT, -1, -1);
				default:
					return say((random(2) == 0) ? Say::NOJOB : Say::DUNNO, -1, -1) || (mMeetingPlace >= 0 && say(Say::ALONE, -1, mMeetingPlace));
			}
		}

		bool Game::showdown(int bot, int place)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			if (player.mRole == Role::JESTER && playJester(bot, place))
				return true;
			if (player.mIsSpy && mCornered == bot && isShowdown() && random(12) == 0 && !hasBeenSaid(Say::CONFESS))
			{
				// It's over. But whom do they take along? Hardly ever the right one
				std::vector<int> others;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != bot && !mPlayers[k].mIsOut && (!isFriend(bot, k) || random(4) == 0))
						others.push_back(k);
				}
				if (!others.empty())
				{
					addLine(bot, Say::CONFESS, others[random((uint32_t)others.size())], -1);
					return true;
				}
			}
			if (player.mRole != Role::JESTER && mSetup.mHasRoles && mind.mAccused && mind.mTraits.mBold > 0.45f && random(player.mIsSpy ? 45 : 60) == 0 && !hasBeenSaid(Say::VOTEDARE))
			{
				// Maybe they'll think it's the Jester
				mind.mAccused = false;
				addLine(bot, Say::VOTEDARE, -1, -1);
				return true;
			}
			if (mFooled >= 0 && mPhaseTicks > 3 * TICKS && mind.mMorph > 0.25f && !isHunter(bot) && random(3) == 0)
			{
				const int who = mFooled;
				mFooled = -1;
				addLine(bot, Say::TOLDYOU, who, -1);
				return true;
			}
			if (mSplit[bot] > 0 && mind.mAccused && !hasBeenSaid(Say::NOTBOTH, bot) && random(isHunter(bot) ? 6 : 2) == 0)
			{
				addLine(bot, Say::NOTBOTH, -1, mind.mClaim);
				return true;
			}
			if (mind.mRealizes >= 0)
			{
				const int who = mind.mRealizes;
				mind.mRealizes = -1;
				int count = 0;
				for (const Line& line : mLines)
					count += (line.mWho == who && (line.mSay == Say::TWOPLACES || line.mSay == Say::TWICE || line.mSay == Say::MAYBEMORPH || line.mSay == Say::WASMORPH)) ? 1 : 0;
				if (!mPlayers[who].mIsOut && count < 4)
				{
					const bool hasAccused = ((mind.mAccusedOnes >> who) & 1) != 0;
					mind.mAccusedOnes &= ~(1u << who);
					if (mind.mAccuses == who)
						mind.mAccuses = -1;
					if (mind.mTakesBack == who)
						mind.mTakesBack = -1;
					if (!hasBeenSaid(Say::TWOPLACES))
						addLine(bot, Say::TWOPLACES, who, -1);
					else if (hasAccused)
						addLine(bot, Say::WASMORPH, who, -1);
					else
						addLine(bot, (random(3) == 0) ? Say::TWICE : Say::MAYBEMORPH, who, -1);
					return true;
				}
			}
			if (mind.mTakesBack >= 0)
			{
				const int who = mind.mTakesBack;
				mind.mTakesBack = -1;
				if (!mPlayers[who].mIsOut && !mind.mCertain[who] && ((mAgainst >> bot) & 1) != 0)
				{
					mind.mAccusedOnes &= ~(1u << who);
					addLine(bot, (random(2) == 0) ? Say::FAIRPOINT : Say::TAKEBACK, who, -1);
					return true;
				}
			}
			if (mCornered < 0)
				return false;
			const auto countHard = [&]()
			{
				int count = 0;
				for (const Line& line : mLines)
					count += (line.mFrom == bot && isHard(line.mSay)) ? 1 : 0;
				return count;
			};
			if (mCornered == bot)
			{
				if (!hasBeenSaid(Say::ALLWRONG, bot))
				{
					addLine(bot, Say::ALLWRONG, -1, -1);
					mind.mTurn = 70;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && (mMinds[k].mAccusedOnes & (1u << bot)) != 0)
							mMinds[k].mTurn = std::min(mMinds[k].mTurn, 100 + (int)random(200));
					}
					return true;
				}
				const int count = countHard();
				if (count >= 2)
					return false;
				mind.mTurn = 200;
				// Who was with them, the longest time
				int best = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != bot && !mPlayers[k].mIsOut && mind.mSeen[k].mTogether > 4 * TICKS && (best < 0 || mind.mSeen[k].mTogether > mind.mSeen[best].mTogether))
						best = k;
				}
				if (best >= 0 && !hasBeenSaid(Say::HARDALIBI, bot))
				{
					addLine(bot, Say::HARDALIBI, best, isHunter(bot) ? place : player.getRoom());
					return true;
				}
				if (hasBeenSaid(Say::HARDJOB, bot))
					return false;
				for (const Job& job : player.mJobs)
				{
					if (!job.mDone && !isHunter(bot))
						continue;
					addLine(bot, Say::HARDJOB, -1, getMap().mStations[job.mStation].mRoom);		// A spy only says so
					return true;
				}
				if (!isHunter(bot) || random(2) == 0)
					return false;
				// All or nothing
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == bot || mPlayers[k].mIsOut || (!isFriend(bot, k) && (mMinds[k].mAccusedOnes & (1u << bot)) != 0))
						continue;
					best = (best < 0 || isFriend(bot, k)) ? k : best;
				}
				if (best < 0)
					return false;
				addLine(bot, Say::HARDALIBI, best, place);
				return true;
			}
			if (!isShowdown() || countHard() > 0 || isFriend(bot, mCornered))
				return false;
			if (mind.mCertain[mCornered])
			{
				if (mind.mSeenVent[mCornered])
					addLine(bot, Say::HARDVENT, mCornered, mind.mVentRoom[mCornered]);
				else if (int other = -1; canDeny(bot, mCornered, other) && random(3) != 0)
					addLine(bot, Say::HARDROOM, mCornered, mMinds[mCornered].mClaim);
				else
					addLine(bot, Say::HARDSAW, mCornered, -1);
				return true;
			}
			if (isHunter(bot) && (mind.mAccusedOnes & (1u << mCornered)) != 0 && random(6) == 0)
			{
				addLine(bot, Say::HARDSAW, mCornered, -1);				// Risky
				return true;
			}
			return false;
		}
	}
}
