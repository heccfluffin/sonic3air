/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Hide and Seek inside of the zones (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSZoneHunt.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSQuiz.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>


namespace n3ds
{
	namespace zonehunt
	{
		namespace
		{
			// Where the ground goes on for a while, with more than one height where possible. Found with a search through all acts,
			// starting from the places where the Secret Goal can be
			// The height has to be the real one of the ground there, and nothing that crushes, and none of the game's invisible killing blocks close to it
			const Place PLACES[] =
			{
				{ 0x00, 0, 9320, 1328 }, { 0x00, 0, 8040, 1168 }, { 0x00, 0, 6480, 1072 },
				{ 0x01, 0, 6376, 1792 }, { 0x01, 0, 7128, 898 }, { 0x01, 0, 4144, 256 }, { 0x01, 0, 7320, 2304 },
				{ 0x02, 0, 7040, 3920 }, { 0x02, 0, 7400, 912 }, { 0x02, 0, 4980, 2704 },
				{ 0x02, 1, 3440, 1488 }, { 0x02, 1, 3864, 2512 }, { 0x02, 1, 4256, 1360 }, { 0x02, 1, 3640, 257 },
				{ 0x03, 0, 6024, 1344 }, { 0x03, 0, 1384, 1696 }, { 0x03, 0, 6544, 2880 }, { 0x03, 0, 4824, 2304 },
				{ 0x03, 1, 4828, 2816 }, { 0x03, 1, 9776, 1578 }, { 0x03, 1, 10856, 320 }, { 0x03, 1, 5736, 2944 },
				{ 0x04, 0, 3928, 512 }, { 0x04, 0, 3320, 1536 },
				{ 0x05, 1, 3080, 1152 }, { 0x05, 1, 2096, 2436 }, { 0x05, 1, 10024, 480 },
				{ 0x06, 0, 3464, 896 },
				{ 0x06, 1, 2496, 1600 }, { 0x06, 1, 3392, 1600 }, { 0x06, 1, 3560, 384 },
				{ 0x07, 0, 2456, 2368 }, { 0x07, 0, 4208, 1856 }, { 0x07, 0, 4944, 896 },
								{ 0x08, 0, 1664, 2336 }, { 0x08, 0, 5624, 1760 },
				{ 0x09, 0, 2576, 1760 }, { 0x09, 0, 2688, 2368 },
				{ 0x09, 1, 5416, 2432 }, { 0x09, 1, 8704, 768 }, { 0x09, 1, 4496, 640 },
				{ 0x0b, 0, 4632, 2304 }, { 0x0b, 0, 1464, 2272 }, { 0x0b, 0, 4728, 1280 }
			};

			const float TAG_REACH = 18.0f;
			const float TAG_HEIGHT = 32.0f;
			const float RUN = 4.2f;
			const float WALK = 2.0f;
			const float CHASE = 4.5f;
			const uint32_t FORGOTTEN = 55 * SECOND;		// Then a CPU looks there again
			const int THING_SPACE = 30;
			const int MORE_REST = 800;
			const int REST = 900;						// Between two things a CPU looks into

			float getDistance(float dx, float dy)	{ return std::sqrt(dx * dx + dy * dy); }
		}

		int getNumPlaces()					{ return (int)(sizeof(PLACES) / sizeof(PLACES[0])); }
		const Place& getPlace(int index)	{ return PLACES[(size_t)std::max(0, std::min(index, getNumPlaces() - 1))]; }

		hidenav::Area getArea(int startX, int startY, int levelWidth, int levelHeight)
		{
			hidenav::Area area;
			area.mLeft = std::max(16, std::min(startX - AREA_WIDTH / 2, levelWidth - AREA_WIDTH)) & ~15;
			area.mRight = std::min(area.mLeft + AREA_WIDTH, levelWidth);
			area.mTop = std::max(0, startY - AREA_HEIGHT / 2) & ~7;
			area.mBottom = std::min(area.mTop + AREA_HEIGHT, levelHeight);
			return area;
		}


		uint32_t Game::random(uint32_t range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (range == 0) ? 0 : ((mRandom >> 3) % range);
		}

		void Game::addEvent(Event event, int who, int what)
		{
			mEvents.push_back(EventInfo { event, who, what });
		}

		void Game::setPhase(Phase phase)
		{
			mPhase = phase;
			mPhaseFrames = 0;
		}

		void Game::setPose(Player& player, Pose pose)
		{
			if (player.mPose == pose)
				return;
			player.mPose = pose;
			player.mPoseFrames = 0;
		}

		bool Game::start(const Setup& setup, const hidenav::Map& map)
		{
			mMap = &map;
			mSetup = setup;
			mSetup.mNumPlayers = std::max(MIN_PLAYERS, std::min(setup.mNumPlayers, MAX_PLAYERS));
			mSetup.mNumReal = std::max(0, std::min(setup.mNumReal, mSetup.mNumPlayers));
			mSetup.mNumSeekers = std::max(1, std::min(setup.mNumSeekers, mSetup.mNumPlayers / 2));
			mSetup.mNumKinds = std::max(1, std::min(setup.mNumKinds, MAX_KINDS));
			mRandom = (setup.mSeed * 2654435761u) ^ 0x5bd1e995u;
			if (mRandom == 0)
				mRandom = 1;
			for (int k = 0; k < 8; ++k)
				random(1);
			mStartNode = map.findNearest(setup.mStartX, setup.mStartY, 160.0f);
			mPlayers.assign((size_t)mSetup.mNumPlayers, Player());
			mMinds.assign((size_t)mSetup.mNumPlayers, Mind());
			mInputs.assign((size_t)mSetup.mNumPlayers, Input());
			mThings.clear();
			mCalls.clear();
			mEvents.clear();
			mTime = 1;
			if (mStartNode < 0 || map.getNodes().size() < 40)
				return false;
			placeThings();
			if (mThings.size() < 5)
				return false;

			// Who seeks
			std::vector<int> order;
			for (int k = 0; k < mSetup.mNumPlayers; ++k)
				order.push_back(k);
			for (int k = mSetup.mNumPlayers - 1; k > 0; --k)
				std::swap(order[(size_t)k], order[random((uint32_t)k + 1)]);
			if (mSetup.mRole == Role::HIDE || mSetup.mRole == Role::ALL_SEEK)
			{
				if (mSetup.mRole == Role::ALL_SEEK)
					mSetup.mNumSeekers = std::max(mSetup.mNumSeekers, std::min(mSetup.mNumReal, mSetup.mNumPlayers / 2));
				const bool isFront = (mSetup.mRole == Role::ALL_SEEK);
				std::stable_partition(order.begin(), order.end(), [&](int index) { return (index < mSetup.mNumReal) == isFront; });
			}
			else if (mSetup.mRole == Role::SEEK)
			{
				// One of the real ones, whoever comes first
				const auto it = std::find_if(order.begin(), order.end(), [&](int index) { return index < std::max(mSetup.mNumReal, 1); });
				std::rotate(order.begin(), it, it + 1);
			}
			bool isSomebodyRealHiding = (mSetup.mNumReal == 0);
			for (int k = 0; k < mSetup.mNumPlayers; ++k)
			{
				Player& player = mPlayers[(size_t)order[(size_t)k]];
				player.mSeeks = player.mSoughtFirst = (k < mSetup.mNumSeekers);
				if (order[(size_t)k] < mSetup.mNumReal && !player.mSeeks)
					isSomebodyRealHiding = true;
			}
			// Nobody likes to stare into the dark for long
			mHideFrames = isSomebodyRealHiding ? HIDE_FRAMES : (13 * SECOND);

			for (int k = 0; k < mSetup.mNumPlayers; ++k)
			{
				Player& player = mPlayers[(size_t)k];
				Mind& mind = mMinds[(size_t)k];
				player.mIsReal = (k < mSetup.mNumReal);
				// All next to each other
				int at = mStartNode;
				for (int step = 0; step < (k + 1) / 2; ++step)
				{
					const hidenav::Node& node = map.getNodes()[(size_t)at];
					for (int way = 0; way < node.mCount; ++way)
					{
						const hidenav::Way& info = map.getWay(node.mFirst + way);
						if (info.mMove == hidenav::Move::WALK && (map.getNodes()[info.mTo].mX < node.mX) == ((k & 1) != 0))
						{
							at = info.mTo;
							break;
						}
					}
				}
				mind.mAt = at;
				player.mX = (float)map.getNodes()[(size_t)at].mX;
				player.mY = (float)map.getNodes()[(size_t)at].mY;
				player.mFacesLeft = (k & 1) != 0;
				if (player.mIsReal)
				{
					player.mX = setup.mStartX;
					player.mY = setup.mStartY;
				}
				mInputs[(size_t)k].mX = player.mX;
				mInputs[(size_t)k].mY = player.mY;
				mind.mSearched.assign(mThings.size() + mPlayers.size(), 0);
				mind.mWait = 10 + (int)random(50);
				mind.mPace = 0.88f + randomShare() * 0.24f;
				mind.mNerves = randomShare();
				mind.mKind = (int)random((uint32_t)mSetup.mNumKinds);
			}
			const int hiders = mSetup.mNumPlayers - mSetup.mNumSeekers;
			mSeekFrames = (66 + 6 * hiders + (int)map.getNodes().size() / 9) * SECOND;
			mNextCall = CALL_EVERY;
			setPhase(Phase::HIDE);
			return true;
		}

		int Game::getFramesLeft() const
		{
			return (mPhase == Phase::HIDE) ? std::max(mHideFrames - mPhaseFrames, 0) : (mPhase == Phase::SEEK) ? std::max(mSeekFrames - mPhaseFrames, 0) : 0;
		}

		int Game::countHidden() const
		{
			return (int)std::count_if(mPlayers.begin(), mPlayers.end(), [](const Player& player) { return !player.mSeeks; });
		}

		bool Game::hasWon(int index) const
		{
			const Player& player = mPlayers[(size_t)index];
			return mPhase == Phase::OVER && (!player.mSeeks || (player.mSoughtFirst ? (countFound() >= getGoal()) : (player.mFinds >= SECOND_CHANCE)));
		}

		bool Game::isFree(float x, float y, float distance) const
		{
			for (const Thing& thing : mThings)
			{
				if (std::fabs(thing.mX - x) < distance && std::fabs(thing.mY - y) < 44.0f)
					return false;
			}
			for (const Player& player : mPlayers)
			{
				if (player.mKind >= 0 && std::fabs(player.mX - x) < distance && std::fabs(player.mY - y) < 44.0f)
					return false;
			}
			return true;
		}

		void Game::placeThings()
		{
			const std::vector<hidenav::Node>& nodes = mMap->getNodes();
			std::vector<int> level;
			for (size_t k = 0; k < nodes.size(); ++k)
			{
				if (nodes[k].mIsLevel)
					level.push_back((int)k);
			}
			if (level.empty())
				return;
			const int wanted = std::max(10, std::min((int)level.size() * 2 / 7, 26));
			// Mostly the same two kinds in one part, so one more of them doesn't look strange
			uint8_t usual[16][2];
			for (uint8_t (&pair)[2] : usual)
			{
				pair[0] = (uint8_t)random((uint32_t)mSetup.mNumKinds);
				pair[1] = (uint8_t)random((uint32_t)mSetup.mNumKinds);
			}
			for (int tries = 0; tries < 400 && (int)mThings.size() < wanted; ++tries)
			{
				const hidenav::Node& node = nodes[(size_t)level[random((uint32_t)level.size())]];
				const float space = (tries < 280) ? 78.0f : 58.0f;
				if (!isFree(node.mX, node.mY, space) || (std::fabs((float)node.mX - mSetup.mStartX) < 50.0f && std::fabs((float)node.mY - mSetup.mStartY) < 60.0f))
					continue;
				Thing thing;
				thing.mX = (float)node.mX;
				thing.mY = (float)node.mY;
				const int part = std::max(0, std::min((node.mX - mMap->getArea().mLeft) / 360 + ((node.mY - mMap->getArea().mTop) / 350) * 5, 15));
				thing.mKind = (random(5) == 0) ? (uint8_t)random((uint32_t)mSetup.mNumKinds) : usual[part][random(2)];
				mThings.push_back(thing);
			}
		}

		float Game::getClosest(int index, bool seekers) const
		{
			const Player& me = mPlayers[(size_t)index];
			float best = 9999.0f;
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				const Player& other = mPlayers[k];
				if ((int)k != index && other.mSeeks == seekers && other.mFoundFrames == 0)
					best = std::min(best, getDistance(other.mX - me.mX, other.mY - me.mY));
			}
			return best;
		}

		int Game::getSearchable(int index) const
		{
			const Player& me = mPlayers[(size_t)index];
			int result = -1;
			float best = SEARCH_REACH;
			const auto check = [&](float x, float y, int what)
			{
				const float distance = std::fabs(x - me.mX);
				if (distance < best && std::fabs(y - me.mY) < 40.0f)
				{
					best = distance;
					result = what;
				}
			};
			for (size_t k = 0; k < mThings.size(); ++k)
				check(mThings[k].mX, mThings[k].mY, (int)k);
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				if (mPlayers[k].mKind >= 0 && !mPlayers[k].mSeeks)
					check(mPlayers[k].mX, mPlayers[k].mY, PLAYER + (int)k);
			}
			return result;
		}


		// ----- Everybody -----

		void Game::disguise(int index, int kind)
		{
			Player& player = mPlayers[(size_t)index];
			if (player.mSeeks || player.mKind >= 0)
				return;
			if (!isFree(player.mX, player.mY, 15.0f))
			{
				addEvent(Event::NO_ROOM, index);
				return;
			}
			player.mKind = std::max(0, std::min(kind, mSetup.mNumKinds - 1));
			player.mWobble = 14;
			player.mSpeedX = player.mSpeedY = 0.0f;
			setPose(player, Pose::STAND);
			for (Mind& mind : mMinds)		// That's a new one there
				mind.mSearched[mThings.size() + (size_t)index] = 0;
			addEvent(Event::DISGUISED, index, player.mKind);
		}

		void Game::undisguise(int index)
		{
			Player& player = mPlayers[(size_t)index];
			if (player.mKind < 0)
				return;
			addEvent(Event::UNDISGUISED, index, player.mKind);
			player.mKind = -1;
		}

		void Game::beginSearch(int index, int what)
		{
			Player& player = mPlayers[(size_t)index];
			player.mSearch = SEARCH_FRAMES;
			player.mSearchThing = what;
			player.mFacesLeft = getThingX(what) < player.mX;
			if (what >= PLAYER)
				mPlayers[(size_t)(what - PLAYER)].mWobble = SEARCH_FRAMES;
			else
				mThings[(size_t)what].mWobble = SEARCH_FRAMES;
			setPose(player, Pose::SEARCH);
			addEvent(Event::SEARCHES, index, what);
		}

		void Game::finishSearch(int index)
		{
			Player& player = mPlayers[(size_t)index];
			const int what = player.mSearchThing;
			player.mSearchThing = -1;
			if (what < 0)
				return;
			const size_t memory = (what >= PLAYER) ? (mThings.size() + (size_t)(what - PLAYER)) : (size_t)what;
			mMinds[(size_t)index].mSearched[memory] = mTime;
			if (what >= PLAYER)
			{
				const Player& other = mPlayers[(size_t)(what - PLAYER)];
				if (!other.mSeeks && std::fabs(other.mX - player.mX) < SEARCH_REACH + 14.0f && std::fabs(other.mY - player.mY) < 44.0f)
					find(index, what - PLAYER);
				return;
			}
			player.mDizzy = DIZZY_FRAMES;
			setPose(player, Pose::DIZZY);
			addEvent(Event::EMPTY, index, what);
		}

		void Game::find(int seeker, int index)
		{
			Player& player = mPlayers[(size_t)index];
			if (player.mSeeks)
				return;
			player.mKind = -1;
			player.mSeeks = true;
			player.mWasFound = true;
			mMinds[(size_t)index].mRest = 12 * SECOND;			// CPUs first have to get over it
			player.mFoundBy = seeker;
			player.mFoundFrames = FOUND_FRAMES;
			player.mSearch = 0;
			player.mSpeedX = 0.0f;
			player.mLost = 0;
			setPose(player, Pose::DIZZY);
			stop(index);
			if (seeker >= 0)
			{
				++mPlayers[(size_t)seeker].mFinds;
				setPose(mPlayers[(size_t)seeker], Pose::CHEER);
				if (!mPlayers[(size_t)seeker].mIsReal)
					mMinds[(size_t)seeker].mWait = 45;
				stop(seeker);
			}
			addEvent(Event::FOUND, seeker, index);
			const int hidden = countHidden();
			if (hidden == 1)
			{
				for (size_t k = 0; k < mPlayers.size(); ++k)
				{
					if (!mPlayers[k].mSeeks)
						addEvent(Event::LAST_ONE, (int)k);
				}
			}
			else if (hidden == 0)
			{
				finish(true);
			}
		}

		void Game::finish(bool allFound)
		{
			setPhase(Phase::OVER);
			addEvent(allFound ? Event::ALL_FOUND : Event::STILL_HIDDEN);
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				Player& player = mPlayers[k];
				player.mKind = -1;
				player.mSearch = player.mDizzy = 0;
				stop((int)k);
				if (mMinds[k].mArcFrame == 0)
					setPose(player, hasWon((int)k) ? Pose::CHEER : Pose::STAND);
			}
		}

		void Game::leave(int index)
		{
			Player& player = mPlayers[(size_t)index];
			if (!player.mIsReal)
				return;
			player.mIsReal = false;
			player.mSprite = -1;
			player.mTurn = 0;
			const int node = mMap->findNearest(player.mX, player.mY, 9999.0f);
			mMinds[(size_t)index] = Mind();
			mMinds[(size_t)index].mSearched.assign(mThings.size() + mPlayers.size(), 0);
			mMinds[(size_t)index].mAt = std::max(node, 0);
			player.mKind = -1;
			player.mX = (float)mMap->getNodes()[(size_t)std::max(node, 0)].mX;
			player.mY = (float)mMap->getNodes()[(size_t)std::max(node, 0)].mY;
		}

		uint32_t Game::getChecksum() const
		{
			uint32_t hash = 2166136261u;
			const auto add = [&hash](int value) { hash = (hash ^ (uint32_t)value) * 16777619u; };
			add((int)mRandom);
			add((int)mPhase * 100000 + mPhaseFrames);
			add((int)mMap->getNodes().size());
			add((int)mThings.size() * 16 + mSetup.mNumKinds);
			for (const Player& player : mPlayers)
			{
				add((int)(player.mX * 8.0f));
				add((int)(player.mY * 8.0f));
				add(player.mKind * 4 + (player.mSeeks ? 2 : 0) + (player.mIsReal ? 1 : 0));
			}
			return hash;
		}

		void Game::moveReal(int index)
		{
			Player& player = mPlayers[(size_t)index];
			const Input& input = mInputs[(size_t)index];
			player.mSpeedX = input.mX - player.mX;
			player.mSpeedY = input.mY - player.mY;
			player.mX = input.mX;
			player.mY = input.mY;
			player.mIsOnGround = input.mIsOnGround;
			player.mFacesLeft = input.mFacesLeft;
			player.mAttacked = input.mAttacks;
			player.mSprite = input.mSprite;
			player.mTurn = input.mTurn;
			if (mPhase == Phase::OVER)
				return;
			if (player.mKind >= 0)
			{
				if (std::fabs(player.mSpeedX) + std::fabs(player.mSpeedY) > 0.1f)
				{
					player.mWobble = std::max(player.mWobble, 4);
					for (Mind& mind : mMinds)
						mind.mSearched[mThings.size() + (size_t)index] = 0;
				}
				if (input.mAction || input.mLeaves || !input.mIsOnGround)
					undisguise(index);
			}
			else if (!player.mSeeks)
			{
				if (input.mAction && input.mIsOnGround)
					disguise(index, input.mKind);
			}
			else if (mPhase == Phase::SEEK && player.mSearch == 0 && player.mDizzy == 0 && player.mFoundFrames == 0)
			{
				const int what = getSearchable(index);
				if (what >= 0 && input.mIsOnGround && (input.mAction || (input.mAttacks && ((what >= PLAYER) ? mPlayers[(size_t)(what - PLAYER)].mWobble : mThings[(size_t)what].mWobble) == 0)))
				{
					beginSearch(index, what);
					if (input.mAttacks)
						player.mSearch = 6;			// Right into it
				}
			}
			if (input.mWhistle && !player.mSeeks && player.mWhistle == 0 && mPhase == Phase::SEEK)
			{
				player.mWhistle = WHISTLE_PAUSE;
				player.mShout = 90;
				++player.mWhistles;
				addEvent(Event::WHISTLE, index);
			}

			// Where nobody else gets to, it's no fun
			if (!player.mSeeks && mPhase == Phase::SEEK)
			{
				if ((mPhaseFrames + index) % 10 == 0 && input.mIsOnGround)
				{
					if (mMap->findNear(player.mX, player.mY, 110.0f) >= 0)
						player.mLost = 0;
					else
						player.mLost += 10;
					if (player.mLost == 10)
						addEvent(Event::TOO_FAR, index);
				}
				if (player.mLost >= LOST_FRAMES)
				{
					addEvent(Event::LOST, index);
					find(-1, index);
				}
			}
		}


		// ----- The CPU players -----

		void Game::stop(int index)
		{
			// Whoever is in the air lands first
			Mind& mind = mMinds[(size_t)index];
			if (mind.mPath.size() > mind.mStep + 1)
				mind.mPath.resize(mind.mStep + 1);
			mind.mIsChasing = false;
			mind.mTarget = -1;
			mind.mGoal = -1;
		}

		bool Game::goTo(int index, int node)
		{
			Mind& mind = mMinds[(size_t)index];
			mind.mStep = 0;
			++mPathsThisFrame;
			return mMap->findPath(mind.mAt, node, mind.mPath);
		}

		bool Game::walkOn(int index, float speed)
		{
			Player& player = mPlayers[(size_t)index];
			Mind& mind = mMinds[(size_t)index];
			player.mSpeedX = player.mSpeedY = 0.0f;
			const float fromX = player.mX;
			const float fromY = player.mY;
			float left = speed;
			while (left > 0.0f && mind.mStep < mind.mPath.size())
			{
				const int next = mind.mPath[mind.mStep];
				const hidenav::Node& to = mMap->getNodes()[(size_t)next];
				const hidenav::Node& from = mMap->getNodes()[(size_t)mind.mAt];
				const hidenav::Way* way = mMap->findWay(mind.mAt, next);
				if (nullptr == way)
				{
					mind.mPath.clear();
					break;
				}
				if (way->mMove != hidenav::Move::WALK)
				{
					if (mind.mArcFrame == 0)
					{
						mind.mArc = hidenav::getArc(to.mX - from.mX, to.mY - from.mY, way->mMove);
						mind.mFromX = (float)from.mX;
						mind.mFromY = (float)from.mY;
						mind.mIsSprung = (way->mMove >= hidenav::Move::SPRING);
					}
					++mind.mArcFrame;
					const float t = (float)mind.mArcFrame;
					player.mX = mind.mFromX + mind.mArc.mSpeedX * t;
					player.mY = mind.mFromY + mind.mArc.mSpeedY * t + 0.5f * hidenav::GRAVITY * t * t;
					if (std::fabs(mind.mArc.mSpeedX) > 0.2f)
						player.mFacesLeft = (mind.mArc.mSpeedX < 0.0f);
					player.mIsOnGround = false;
					setPose(player, (mind.mIsSprung && mind.mArc.mSpeedY + hidenav::GRAVITY * t < 0.0f) ? Pose::SPRUNG : Pose::JUMP);
					if (mind.mArcFrame < mind.mArc.mFrames)
						break;
					mind.mArcFrame = 0;
					player.mIsOnGround = true;
					player.mX = (float)to.mX;
					player.mY = (float)to.mY;
					mind.mAt = next;
					++mind.mStep;
					break;
				}
				const float distance = (float)to.mX - player.mX;
				player.mFacesLeft = (distance < 0.0f);
				const float move = std::min(std::fabs(distance), left);
				left -= move;
				player.mX += (distance < 0.0f) ? -move : move;
				const float share = (to.mX == from.mX) ? 1.0f : std::max(0.0f, std::min((player.mX - (float)from.mX) / (float)(to.mX - from.mX), 1.0f));
				player.mY = (float)from.mY + (float)(to.mY - from.mY) * share;
				player.mIsOnGround = true;
				setPose(player, (speed > 3.2f) ? Pose::RUN : Pose::WALK);
				if (std::fabs((float)to.mX - player.mX) < 0.01f)
				{
					player.mX = (float)to.mX;
					player.mY = (float)to.mY;
					mind.mAt = next;
					++mind.mStep;
				}
			}
			player.mSpeedX = player.mX - fromX;
			player.mSpeedY = player.mY - fromY;
			return mind.mStep >= mind.mPath.size();
		}

		int Game::pickHidingPlace(int index, bool flees)
		{
			const Mind& mind = mMinds[(size_t)index];
			const std::vector<hidenav::Node>& nodes = mMap->getNodes();
			++mPathsThisFrame;
			mMap->getDistances(mind.mAt, mDistances);
			const hidenav::Node& start = nodes[(size_t)mStartNode];
			int result = -1;
			float best = -99999.0f;
			for (int tries = 0; tries < 26; ++tries)
			{
				const int at = (int)random((uint32_t)nodes.size());
				const hidenav::Node& node = nodes[(size_t)at];
				if (!node.mIsLevel || mDistances[(size_t)at] == 0xffff || !isFree(node.mX, node.mY, (float)THING_SPACE))
					continue;
				const float fromStart = getDistance((float)(node.mX - start.mX), (float)(node.mY - start.mY) * 1.5f);
				float score = std::min(fromStart, 700.0f) * (flees ? 0.0f : 0.5f) + randomShare() * 260.0f - (float)mDistances[(size_t)at] * (flees ? 1.0f : 0.2f);
				if (fromStart < 130.0f && !flees)
					score -= 400.0f;
				// Next to others like it, nobody notices one more
				float next = 9999.0f;
				for (const Thing& thing : mThings)
					next = std::min(next, getDistance(thing.mX - (float)node.mX, (thing.mY - (float)node.mY) * 2.0f));
				if (next > 220.0f)
					score -= 90.0f;
				for (size_t k = 0; k < mPlayers.size(); ++k)
				{
					const Player& other = mPlayers[k];
					if ((int)k == index)
						continue;
					const float distance = getDistance(other.mX - (float)node.mX, (other.mY - (float)node.mY) * 1.5f);
					if (other.mSeeks && mPhase == Phase::SEEK)
						score -= std::max(420.0f - distance, 0.0f) * 1.6f;
					else if (!other.mSeeks && mMinds[k].mGoal >= 0)
						score -= std::max(120.0f - getDistance((float)(nodes[(size_t)mMinds[k].mGoal].mX - node.mX), (float)(nodes[(size_t)mMinds[k].mGoal].mY - node.mY)), 0.0f) * 2.0f;
				}
				if (score > best)
				{
					best = score;
					result = at;
				}
			}
			return result;
		}

		bool Game::canNotice(int seeker, int index) const
		{
			const Player& me = mPlayers[(size_t)seeker];
			const Player& other = mPlayers[(size_t)index];
			if (other.mSeeks || me.mDizzy > 0 || me.mFoundFrames > 0)
				return false;
			const bool moves = std::fabs(other.mSpeedX) + std::fabs(other.mSpeedY) > 0.1f;
			if (other.mKind >= 0 && !moves)
				return false;
			const float dx = other.mX - me.mX;
			const float dy = other.mY - me.mY;
			const float reach = (other.mKind >= 0) ? 130.0f : moves ? 260.0f : 170.0f;
			if (std::fabs(dx) > reach || std::fabs(dy) > 110.0f)
				return false;
			if ((dx < 0.0f) != me.mFacesLeft && std::fabs(dx) > 40.0f)
				return false;
			return mMap->canSee(me.mX, me.mY - 20.0f, other.mX, other.mY - 20.0f);
		}

		void Game::thinkAsHider(int index)
		{
			Player& player = mPlayers[(size_t)index];
			Mind& mind = mMinds[(size_t)index];
			const bool isPlanning = (mind.mArcFrame == 0 && player.mX == (float)mMap->getNodes()[(size_t)mind.mAt].mX);

			// Who's near
			float closest = 9999.0f;
			int seeker = -1;
			if (mPhase == Phase::SEEK)
			{
				for (size_t k = 0; k < mPlayers.size(); ++k)
				{
					const Player& other = mPlayers[k];
					if (!other.mSeeks || other.mFoundFrames > 0)
						continue;
					const float distance = getDistance(other.mX - player.mX, (other.mY - player.mY) * 1.5f);
					if (distance < closest)
					{
						closest = distance;
						seeker = (int)k;
					}
				}
			}

			if (mind.mGoal >= 0)
			{
				// On the way
				const float speed = ((mPhase == Phase::HIDE || closest < 380.0f) ? RUN : (WALK + 0.8f)) * mind.mPace * ((mHideFrames < HIDE_FRAMES && mPhase == Phase::HIDE) ? 1.35f : 1.0f);
				if (walkOn(index, speed))
				{
					mind.mGoal = -1;
					mind.mWait = 6 + (int)random(16);
					player.mSpeedX = 0.0f;
					setPose(player, Pose::STAND);
				}
				else if (isPlanning && mind.mArcFrame == 0 && player.mX == (float)mMap->getNodes()[(size_t)mind.mAt].mX && seeker >= 0 && closest < 130.0f && mind.mNextPath <= 0 && mPathsThisFrame == 0)
				{
					// Right into their arms? Better somewhere else
					const Player& other = mPlayers[(size_t)seeker];
					if ((other.mX < player.mX) == player.mFacesLeft)
					{
						const int place = pickHidingPlace(index, true);
						if (place >= 0 && goTo(index, place))
							mind.mGoal = place;
					}
					mind.mNextPath = 40;
				}
				return;
			}
			if (!walkOn(index, RUN))
				return;
			if (mind.mWait > 0)
			{
				--mind.mWait;
				return;
			}

			if (player.mKind < 0)
			{
				// Nobody there who could see it
				bool isSeen = false;
				if (mPhase == Phase::SEEK)
				{
					for (size_t k = 0; k < mPlayers.size() && !isSeen; ++k)
						isSeen = mPlayers[k].mSeeks && canNotice((int)k, index);
				}
				const bool isPlace = mMap->getNodes()[(size_t)mind.mAt].mIsLevel && isFree(player.mX, player.mY, (float)THING_SPACE - 4.0f) &&
									 getDistance(player.mX - (float)mMap->getNodes()[(size_t)mStartNode].mX, player.mY - (float)mMap->getNodes()[(size_t)mStartNode].mY) > 100.0f;
				if ((isPlace || mind.mGiveUp > 3) && !isSeen && isFree(player.mX, player.mY, 16.0f))
				{
					// Mostly like what's around there
					mind.mKind = (int)random((uint32_t)mSetup.mNumKinds);
					float best = 300.0f;
					for (const Thing& thing : mThings)
					{
						const float distance = getDistance(thing.mX - player.mX, (thing.mY - player.mY) * 2.0f);
						if (distance < best && random(6) != 0)
						{
							best = distance;
							mind.mKind = thing.mKind;
						}
					}
					mind.mGiveUp = 0;
					mind.mWait = 120 + (int)random(200);
					disguise(index, mind.mKind);
					return;
				}
				if (mPathsThisFrame == 0 && isPlanning)
				{
					++mind.mGiveUp;
					const int place = pickHidingPlace(index, mPhase == Phase::SEEK);
					if (place >= 0 && goTo(index, place))
						mind.mGoal = place;
					else
						mind.mWait = 10;
				}
				return;
			}

			if (mPhase != Phase::SEEK)
				return;
			player.mSpeedX = 0.0f;
			// Some can't stand it when somebody looks right next to them, and some get bored
			bool leaves = false;
			if (seeker >= 0 && closest < 75.0f)
			{
				const Player& other = mPlayers[(size_t)seeker];
				const bool isBusy = (other.mSearch > 0 && other.mSearchThing != PLAYER + index) || other.mDizzy > 20;
				leaves = isBusy && random(1000) < (uint32_t)(1.0f + mind.mNerves * 6.0f);
				if (!leaves && player.mWhistle == 0 && random(4000) == 0)
				{
					player.mWhistle = WHISTLE_PAUSE;
					player.mShout = 90;
					addEvent(Event::WHISTLE, index);
				}
			}
			else if (closest > 330.0f && mPhaseFrames > 20 * SECOND)
			{
				leaves = random(3600) < (uint32_t)(1.0f + mind.mNerves * 2.0f);
			}
			if (leaves && mPathsThisFrame == 0)
			{
				const int place = pickHidingPlace(index, true);
				if (place >= 0 && place != mind.mAt && goTo(index, place))
				{
					mind.mGoal = place;
					undisguise(index);
				}
			}
		}

		int Game::getRest(bool isKeen)
		{
			// The more of them, the longer: else it would be over in no time
			const int seekers = (int)mPlayers.size() - countHidden();
			const int rest = REST + seekers * MORE_REST;
			return (isKeen ? (rest / 2) : (rest * 2)) * (70 + (int)random(60)) / 100;
		}

		int Game::pickTarget(int index)
		{
			const Player& me = mPlayers[(size_t)index];
			const Mind& mind = mMinds[(size_t)index];
			++mPathsThisFrame;
			mMap->getDistances(mind.mAt, mDistances);
			int result = -1;
			float best = 99999.0f;
			const int numThings = (int)mThings.size();
			for (int k = 0; k < numThings + (int)mPlayers.size(); ++k)
			{
				const bool isPlayer = (k >= numThings);
				if (isPlayer && (mPlayers[(size_t)(k - numThings)].mSeeks || mPlayers[(size_t)(k - numThings)].mKind < 0))
					continue;
				const int what = isPlayer ? (PLAYER + k - numThings) : k;
				if (mind.mSearched[(size_t)k] != 0 && mTime - mind.mSearched[(size_t)k] < FORGOTTEN)
					continue;
				const int node = mMap->findNear(getThingX(what), getThingY(what), 100.0f);
				if (node < 0 || mDistances[(size_t)node] == 0xffff)
					continue;
				float score = (float)mDistances[(size_t)node] * (0.5f + randomShare()) + randomShare() * 60.0f;
				for (size_t j = 0; j < mPlayers.size(); ++j)
				{
					if ((int)j == index || !mPlayers[j].mSeeks)
						continue;
					// They share the work, more or less
					if (!mPlayers[j].mIsReal && mMinds[j].mTarget == what && !mMinds[j].mIsChasing)
						score += 260.0f;
					if (mMinds[j].mSearched[(size_t)k] != 0 && mTime - mMinds[j].mSearched[(size_t)k] < FORGOTTEN / 2)
						score += 60.0f;
				}
				for (const Call& call : mCalls)
				{
					if (getDistance(call.mX - getThingX(what), call.mY - getThingY(what)) < 150.0f)
						score -= 40.0f;
				}
				if (score < best)
				{
					best = score;
					result = what;
				}
			}
			(void)me;
			return result;
		}

		void Game::thinkAsSeeker(int index)
		{
			Player& player = mPlayers[(size_t)index];
			Mind& mind = mMinds[(size_t)index];
			const bool isPlanning = (mind.mArcFrame == 0 && player.mX == (float)mMap->getNodes()[(size_t)mind.mAt].mX);

			// Somebody runs around there?
			if ((mTime + (uint32_t)index * 3) % 8 == 0)
			{
				int seen = -1;
				float best = 9999.0f;
				for (size_t k = 0; k < mPlayers.size(); ++k)
				{
					const float distance = std::fabs(mPlayers[k].mX - player.mX);
					if (distance < best && canNotice(index, (int)k))
					{
						best = distance;
						seen = (int)k;
					}
				}
				if (seen >= 0)
				{
					if (!mind.mIsChasing || mind.mTarget != seen)
						mind.mNextPath = 4 + (int)random(14);		// Needs a moment to notice
					mind.mIsChasing = true;
					mind.mTarget = seen;
					mind.mGiveUp = 100;
				}
			}
			if (mind.mIsChasing)
			{
				const Player& other = mPlayers[(size_t)mind.mTarget];
				--mind.mGiveUp;
				if (other.mSeeks || mind.mGiveUp <= 0)
				{
					mind.mIsChasing = false;
					mind.mTarget = -1;
					if (mind.mPath.size() > mind.mStep + 1)
						mind.mPath.resize(mind.mStep + 1);
					return;
				}
				if (other.mKind >= 0 && std::fabs(other.mX - player.mX) < 90.0f && std::fabs(other.mY - player.mY) < 60.0f && isPlanning)
				{
					// Turned into something, right in front of them
					mind.mIsChasing = false;
					mind.mTarget += PLAYER;
					mind.mPath.clear();
					mind.mNextPath = 0;
				}
				else
				{
					if (isPlanning && mind.mNextPath <= 0 && mPathsThisFrame == 0)
					{
						const int node = mMap->findNear(other.mX, other.mY, 260.0f);
						if (node >= 0)
							goTo(index, node);
						mind.mNextPath = 18;
					}
					if (walkOn(index, CHASE * mind.mPace))
						setPose(player, Pose::STAND);
					return;
				}
			}

			if (mind.mTarget < 0)
			{
				if (!walkOn(index, WALK + 0.8f))
					return;
				if (mind.mWait > 0)
				{
					--mind.mWait;
					setPose(player, Pose::STAND);
					return;
				}
				if (mind.mRest > 0)
				{
					// Has a look around, a bit further on
					if (isPlanning && mPathsThisFrame == 0)
					{
						const hidenav::Node& here = mMap->getNodes()[(size_t)mind.mAt];
						const int node = mMap->findNearest((float)here.mX + (player.mFacesLeft ? -1.0f : 1.0f) * (60.0f + randomShare() * 240.0f) * ((random(4) == 0) ? -1.0f : 1.0f), (float)here.mY + (randomShare() - 0.5f) * 160.0f, 300.0f);
						if (node >= 0 && node != mind.mAt)
							goTo(index, node);
						else
							player.mFacesLeft = !player.mFacesLeft;
						mind.mWait = 25 + (int)random(60);
					}
					return;
				}
				if (!isPlanning || mPathsThisFrame > 0)
					return;
				mind.mTarget = pickTarget(index);
				if (mind.mTarget < 0)
				{
					// All of them were empty. For a walk, then
					const int node = (int)random((uint32_t)mMap->getNodes().size());
					goTo(index, node);
					mind.mWait = 20;
					return;
				}
				mind.mPath.clear();
				mind.mGiveUp = 20 * SECOND;
				mind.mNextPath = 1;
				return;
			}

			// To what it wants to look into
			const int what = mind.mTarget;
			if (what >= PLAYER && (mPlayers[(size_t)(what - PLAYER)].mSeeks || mPlayers[(size_t)(what - PLAYER)].mKind < 0))
			{
				mind.mTarget = -1;
				return;
			}
			const float dx = getThingX(what) - player.mX;
			if (mind.mArcFrame == 0 && std::fabs(dx) < 20.0f && std::fabs(getThingY(what) - player.mY) < 36.0f)
			{
				mind.mTarget = -1;
				mind.mWait = 30;
				mind.mRest = getRest(player.mSoughtFirst);
				if (mind.mPath.size() > mind.mStep + 1)
					mind.mPath.resize(mind.mStep + 1);
				beginSearch(index, what);
				return;
			}
			if (isPlanning && mind.mStep >= mind.mPath.size() && mPathsThisFrame == 0)
			{
				const int node = mMap->findNear(getThingX(what), getThingY(what), 100.0f);
				if (node < 0 || node == mind.mAt || !goTo(index, node))
				{
					mind.mSearched[(what >= PLAYER) ? (mThings.size() + (size_t)(what - PLAYER)) : (size_t)what] = mTime;
					mind.mTarget = -1;
					return;
				}
			}
			if (--mind.mGiveUp <= 0)
				mind.mTarget = -1;
			walkOn(index, (std::fabs(dx) > 260.0f ? (RUN - 0.8f) : (WALK + 0.4f)) * mind.mPace);
		}

		void Game::moveCpu(int index)
		{
			Player& player = mPlayers[(size_t)index];
			Mind& mind = mMinds[(size_t)index];
			if (mind.mNextPath > 0)
				--mind.mNextPath;
			if (mind.mRest > 0)
				--mind.mRest;
			if (player.mFoundFrames > 0 || player.mDizzy > 0 || mPhase == Phase::OVER)
			{
				if (mind.mArcFrame > 0)
					walkOn(index, 1.0f);
				else if (mPhase == Phase::OVER && player.mPose != Pose::CHEER)
					setPose(player, Pose::STAND);
				player.mSpeedX = 0.0f;
				return;
			}
			if (player.mSearch > 0)
				return;
			if (!player.mSeeks)
				thinkAsHider(index);
			else if (mPhase == Phase::SEEK)
				thinkAsSeeker(index);
			else
				setPose(player, Pose::COVER);
		}

		void Game::update()
		{
			mEvents.clear();
			++mTime;
			++mPhaseFrames;
			mPathsThisFrame = 0;
			for (Thing& thing : mThings)
				thing.mWobble = std::max(thing.mWobble - 1, 0);
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				Player& player = mPlayers[k];
				++player.mPoseFrames;
				for (int* timer : { &player.mWobble, &player.mWhistle, &player.mShout, &player.mDizzy, &player.mFoundFrames })
					*timer = std::max(*timer - 1, 0);
				if (!player.mSeeks && mPhase == Phase::SEEK)
					++player.mHidden;
				if (player.mSearch > 0 && mPhase == Phase::SEEK)
				{
					if (--player.mSearch == 0)
						finishSearch((int)k);
				}
			}
			// Another one is the first to get a new way in each frame, so nobody waits for long
			const int count = (int)mPlayers.size();
			for (int k = 0; k < count; ++k)
			{
				const int index = (k + (int)(mTime % (uint32_t)count)) % count;
				if (mPlayers[(size_t)index].mIsReal)
					moveReal(index);
				else
					moveCpu(index);
			}
			for (int k = (int)mCalls.size() - 1; k >= 0; --k)
			{
				if (--mCalls[(size_t)k].mFrames <= 0)
					mCalls.erase(mCalls.begin() + k);
			}

			if (mPhase == Phase::HIDE)
			{
				const int left = getFramesLeft();
				if (left <= 5 * SECOND && left > 0 && left % SECOND == 0)
					addEvent(Event::TICK, -1, left / SECOND);
				if (left == 0)
				{
					setPhase(Phase::SEEK);
					addEvent(Event::SEEK);
				}
				return;
			}
			if (mPhase != Phase::SEEK)
				return;

			// Caught
			for (int k = 0; k < count && mPhase == Phase::SEEK; ++k)
			{
				const Player& seeker = mPlayers[(size_t)k];
				if (!seeker.mSeeks || seeker.mDizzy > 0 || seeker.mFoundFrames > 0 || seeker.mSearch > 0)
					continue;
				for (int j = 0; j < count; ++j)
				{
					const Player& other = mPlayers[(size_t)j];
					if (!other.mSeeks && other.mKind < 0 && std::fabs(other.mX - seeker.mX) < TAG_REACH && std::fabs(other.mY - seeker.mY) < TAG_HEIGHT)
					{
						find(k, j);
						break;
					}
				}
			}
			if (mPhase != Phase::SEEK)
				return;

			if (--mNextCall <= 0)
			{
				mNextCall = CALL_EVERY;
				mCalls.clear();
				for (int k = 0; k < count; ++k)
				{
					Player& player = mPlayers[(size_t)k];
					if (player.mSeeks)
						continue;
					Call call;
					call.mX = player.mX;
					call.mY = player.mY;
					call.mWho = k;
					call.mFrames = CALL_FRAMES;
					mCalls.push_back(call);
				}
				addEvent(Event::CALL);
			}
			const int left = getFramesLeft();
			if (left == 30 * SECOND)
				addEvent(Event::HURRY);
			if (left <= 5 * SECOND && left > 0 && left % SECOND == 0)
				addEvent(Event::TICK, -1, left / SECOND);
			if (left == 0)
				finish(false);
		}


		// ----- What it brings -----

		int getXp(const Game& game, int index)
		{
			const Player& player = game.getPlayers()[(size_t)index];
			int xp = 5 + player.mHidden / (10 * SECOND) * 2 + player.mFinds * 6 + std::min(player.mWhistles, 6) * 5;
			if (game.hasWon(index))
				xp += 15;
			return xp;
		}

		uint32_t getRings(const Game& game, int index)
		{
			const Player& player = game.getPlayers()[(size_t)index];
			uint32_t rings = 10 + (uint32_t)(player.mHidden / (10 * SECOND)) * 5 + (uint32_t)player.mFinds * 15;
			if (game.hasWon(index))
				rings += 50;
			return std::min<uint32_t>(rings, 200);
		}

		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_zonehunt.txt";
			Record gRecord;
			bool gLoaded = false;
		}

		std::string Record::toText() const
		{
			char buffer[160];
			snprintf(buffer, sizeof(buffer), "1 %u %u %u %u %u %u %u\n", (unsigned)mRounds, (unsigned)mWins, (unsigned)mFinds, (unsigned)mLongest, (unsigned)mWhistles, (unsigned)mDate, (unsigned)mPaid);
			return buffer;
		}

		void Record::fromText(const std::string& text)
		{
			unsigned values[8] = { 0 };
			if (sscanf(text.c_str(), "%u %u %u %u %u %u %u %u", &values[0], &values[1], &values[2], &values[3], &values[4], &values[5], &values[6], &values[7]) != 8 || values[0] != 1)
				return;
			mRounds = values[1];
			mWins = std::min(values[2], values[1]);
			mFinds = values[3];
			mLongest = values[4];
			mWhistles = values[5];
			mDate = values[6];
			mPaid = values[7];
		}

		const Record& getRecord()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					char buffer[256];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gRecord.fromText(std::string(buffer, size));
				}
			}
			return gRecord;
		}

		uint32_t onRound(const Game& game, int index)
		{
			getRecord();
			const Player& player = game.getPlayers()[(size_t)index];
			++gRecord.mRounds;
			if (game.hasWon(index))
				++gRecord.mWins;
			gRecord.mFinds += (uint32_t)player.mFinds;
			gRecord.mWhistles += (uint32_t)player.mWhistles;
			gRecord.mLongest = std::max(gRecord.mLongest, (uint32_t)(player.mHidden / SECOND));
			const uint32_t today = quiz::getToday();
			if (gRecord.mDate != today)
			{
				gRecord.mDate = today;
				gRecord.mPaid = 0;
			}
			uint32_t rings = 0;
			if (gRecord.mPaid < PAID_ROUNDS)
			{
				++gRecord.mPaid;
				rings = getRings(game, index);
			}
			const std::string text = gRecord.toText();
			filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()));
			if (rings > 0)
				ringbank::payBonus(rings);
			return rings;
		}
	}
}

#endif
