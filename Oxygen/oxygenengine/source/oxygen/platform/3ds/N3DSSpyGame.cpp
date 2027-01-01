/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of Eggspionage (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if __has_include("oxygen/pch.h")
	#include "oxygen/pch.h"
#endif
#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSFileWriter.h"
	#include "oxygen/platform/3ds/N3DSQuiz.h"
	#include "oxygen/platform/3ds/N3DSRingBank.h"
#endif

#include "N3DSSpyGame.h"
#include "N3DSSpyHats.h"
#include "N3DSWawaRaps.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			constexpr int at(int column, int x)  { return column * ROOM_WIDTH + x; }

			const int TRY_AGAIN = 90;
			const float GRAVITY = 0.21875f;
			const float JUMP_SPEED = 6.0f;
			const float SHORT_JUMP = 3.0f;
			const float SPRING_SPEED = 8.6f;		// Just enough for the next deck
			const float TOP_SPEED = 2.7f;
			const float ACCELERATION = 0.14f;
			const float BRAKING = 0.34f;
			const float BRAKING_ON_ICE = 0.085f;
			const float LIGHTER = 1.2f;				// How much higher everybody jumps with less gravity
			const int LIGHT_TICKS = 38 * TICKS;		// From full light to complete darkness
			const size_t MAX_PRINTS = 260;

			const float CAPTURE_REACH = 34.0f;
			const float USE_REACH = 22.0f;
			const float VISION = 200.0f;
			const float VISION_DARK = 74.0f;
			const float DOORWAY = 76.0f;			// From here, there's something to see of the next room
			const int FIRST_COOLDOWN = 25 * TICKS;
			const int NEXT_COOLDOWN = 30 * TICKS;		// After each meeting: everybody's in the same room then, and needs some time to get to work
			const int HUNGER_TICKS = 18 * TICKS;	// The CPUs get less picky with time about the place
			const int COOLDOWN = 45 * TICKS;		// The same for everybody, on every ship
			const int ENGINE_TICKS = 45 * TICKS;
			const int REPAIR_TICKS = 3 * TICKS;
			const int TRICK_TICKS = 6 * TICKS;
			const int TRICKS_PER_SPY = 2;
			const int ALARM_TICKS = 150;
			const int TALKING_TICKS = 40 * TICKS;
			const int VOTING_TICKS = 15 * TICKS;
			const int REVEAL_TICKS = 6 * TICKS;
			const int BLAME_TICKS = 9 * TICKS;			// If there's more to read: whose idea that was
			const int RETURN_TICKS = 11 * TICKS;			// Somebody comes back
			const int OUT = -1;

			const int NUM_DATA = 12;
			const char* const DATA[NUM_DATA] = { "the flight plan", "Robotnik's diary", "the pizza menu", "the high scores", "the weather report", "the holiday photos", "the badnik plans", "the ring count", "the elevator music", "the fan mail", "the security update", "the mustache guide" };

			//                              gullible talk  bold  eyes  work
			const Personality PERSONALITIES[NUM_PERSONALITIES] =
			{
				{ 0.45f, 0.70f, 0.75f, 0.80f, 1.25f },		// Sonic can't wait
				{ 0.35f, 0.65f, 0.40f, 1.00f, 1.15f },		// Tails notices everything
				{ 1.00f, 0.60f, 0.90f, 0.70f, 0.95f },		// Knuckles believes everything
				{ 0.55f, 0.95f, 0.30f, 0.85f, 0.70f },		// Norbert has it all written down
				{ 0.50f, 0.45f, 0.50f, 0.75f, 1.00f },
				{ 0.60f, 0.80f, 0.65f, 0.85f, 1.00f },
				{ 0.80f, 0.35f, 0.35f, 0.65f, 0.90f },
				{ 0.25f, 0.55f, 0.80f, 0.90f, 1.05f },
				{ 0.70f, 0.70f, 0.45f, 0.75f, 1.10f },
				{ 0.40f, 0.30f, 0.60f, 0.95f, 0.85f },
				{ 0.65f, 0.60f, 0.40f, 0.70f, 1.05f },
				{ 0.45f, 0.75f, 0.55f, 0.90f, 0.95f },
				{ 0.75f, 0.40f, 0.75f, 0.70f, 1.10f },
				{ 0.35f, 0.50f, 0.35f, 0.95f, 0.90f },
				{ 0.55f, 0.65f, 0.70f, 0.80f, 1.00f },
				{ 0.90f, 0.85f, 0.50f, 0.60f, 0.95f },
				{ 0.30f, 0.45f, 0.65f, 0.85f, 1.10f },
				{ 0.60f, 0.90f, 0.45f, 0.75f, 0.80f },
				{ 0.50f, 0.55f, 0.85f, 0.70f, 1.05f },
				{ 0.70f, 0.35f, 0.55f, 0.90f, 1.00f }
			};

			bool isInside(int room, float x)
			{
				const int column = room % getMap().mPerDeck;
				return x >= (float)(column * ROOM_WIDTH) && x < (float)((column + 1) * ROOM_WIDTH);
			}
			bool areNeighbors(int a, int b)
			{
				return a >= 0 && b >= 0 && a / getMap().mPerDeck == b / getMap().mPerDeck && (a == b || (std::abs(a - b) == 1 && !getMap().isWall(a / getMap().mPerDeck, std::max(a, b) % getMap().mPerDeck)));
			}
			float clampTo(float value, float low, float high)  { return std::max(low, std::min(value, high)); }

			float getBraking(int room, bool onGround)	{ return (onGround && getMap().mRooms[room].mGround == Ground::ICE) ? BRAKING_ON_ICE : BRAKING; }
			float getGravity()							{ return GRAVITY * getMap().mGravity; }
			float getJump(float speed)					{ return (getMap().mGravity < 1.0f) ? (speed * std::sqrt(getMap().mGravity) * LIGHTER) : speed; }

			bool isAt(const Player& player, const Station& station)
			{
				return player.getRoom() == station.mRoom && std::fabs(player.mX - (float)station.mX) <= USE_REACH && std::fabs(player.mY - (float)getStationY(station)) <= (player.mIsOut ? 46.0f : 18.0f);
			}

			const Platform* findPlatform(int deck, float x, int height)
			{
				for (const Platform& platform : getMap().mPlatforms)
				{
					const float left = (float)at(platform.mRoom % getMap().mPerDeck, platform.mX);
					if (platform.mRoom / getMap().mPerDeck == deck && platform.mY == height && x >= left && x <= left + (float)platform.mWidth)
						return &platform;
				}
				return nullptr;
			}

			bool isOn(const Platform& platform, const Player& player)
			{
				const float left = (float)at(platform.mRoom % getMap().mPerDeck, platform.mX);
				return (int)player.mY == platform.mRoom / getMap().mPerDeck * DECK_HEIGHT + platform.mY && player.mX >= left - 4.0f && player.mX <= left + (float)platform.mWidth + 4.0f;
			}

			int getHeight(const Player& player)
			{
				// Of the platform they're on, if it can be reached from the floor
				const int height = (int)player.mY - player.getDeck() * DECK_HEIGHT;
				if ((int)player.mY == getFloor(player.getDeck(), player.mX))
					return FLOOR_Y;
				return (player.mOnGround && !player.mIsOut && height >= FLOOR_Y - 76) ? height : FLOOR_Y;
			}

			bool isMild(Say say)	{ return say == Say::SAW || say == Say::HEADING || say == Say::QUICK || say == Say::LAZY || say == Say::ALWAYS || say == Say::QUIET || say == Say::ODD || say == Say::FRAMED; }

			float findSurface(int deckBelow, float x, float from, float to)
			{
				// The first one on the way down, or -1
				for (float y = std::floor(from); y <= to + 1.0f; y += 1.0f)
				{
					if (y < from || y > to)
						continue;
					const int iy = (int)y;
					const int deck = std::min(iy / DECK_HEIGHT, getMap().mDecks - 1);
					if (deck != deckBelow && iy == getFloor(deck, x))
						return y;
					for (const Platform& platform : getMap().mPlatforms)
					{
						const int left = at(platform.mRoom % getMap().mPerDeck, platform.mX);
						if (iy == (platform.mRoom / getMap().mPerDeck) * DECK_HEIGHT + platform.mY && x >= (float)(left - 4) && x <= (float)(left + platform.mWidth + 4))
							return y;
					}
				}
				return -1.0f;
			}
		}


		const char* getRoomName(int room)	{ return getMap().hasRoom(room) ? getMap().mRooms[room].mName : "vents"; }
		const Personality& getPersonality(int index)  { return PERSONALITIES[(unsigned)index % NUM_PERSONALITIES]; }

		int getRoomAt(float x, float y)
		{
			const int column = std::max(0, std::min((int)x / ROOM_WIDTH, getMap().mPerDeck - 1));
			const int deck = std::max(0, std::min(((int)y - 1) / DECK_HEIGHT, getMap().mDecks - 1));
			const int room = deck * getMap().mPerDeck + column;
			if (getMap().hasRoom(room))
				return room;
			// On a ride through nowhere: whichever side is nearer
			const bool leftFirst = (x - (float)(column * ROOM_WIDTH) < (float)ROOM_WIDTH * 0.5f);
			for (int k = 1; k < getMap().mPerDeck; ++k)
			{
				for (int side = 0; side < 2; ++side)
				{
					const int other = ((side == 0) == leftFirst) ? (column - k) : (column + k);
					if (other >= 0 && other < getMap().mPerDeck && getMap().hasRoom(deck * getMap().mPerDeck + other))
						return deck * getMap().mPerDeck + other;
				}
			}
			return room;
		}


		// ----- Rides -----

		namespace
		{
			float getRideSpeed(RideKind kind)
			{
				static const float SPEEDS[(int)RideKind::_NUM] = { 7.5f, 1.8f, 7.0f, 4.2f, 5.0f, 2.8f, 2.8f, 2.2f };
				return SPEEDS[(int)kind % (int)RideKind::_NUM];
			}
			float getPart(const Ride& ride, int k)
			{
				const float dx = (float)(ride.mPath[k + 1].mX - ride.mPath[k].mX);
				const float dy = (float)(ride.getPoint(k + 1).mY - ride.getPoint(k).mY);
				return std::sqrt(dx * dx + dy * dy);
			}
		}

		Point Ride::getPoint(int index) const
		{
			Point point = mPath[index];
			if (index == 0 || index == mCount - 1)
				point.mY -= getRise((point.mY - 1) / DECK_HEIGHT, (float)point.mX);
			return point;
		}

		int Ride::getTicks() const
		{
			float length = 0.0f;
			for (int k = 0; k + 1 < mCount; ++k)
				length += getPart(*this, k);
			return (int)(length / getRideSpeed(mKind)) + 1 + ((mKind == RideKind::CANNON) ? LOADING_TICKS : 0);
		}

		void Ride::getPosition(int ticks, bool back, float& outX, float& outY) const
		{
			float way = (float)std::max((mKind == RideKind::CANNON) ? (ticks - LOADING_TICKS) : ticks, 0) * getRideSpeed(mKind);
			for (int k = 0; k + 1 < mCount; ++k)
			{
				const int part = back ? (mCount - 2 - k) : k;
				const float length = getPart(*this, part);
				if (way < length)
				{
					const Point from = getPoint(back ? (part + 1) : part);
					const Point to = getPoint(back ? part : (part + 1));
					outX = (float)from.mX + (float)(to.mX - from.mX) * way / length;
					outY = (float)from.mY + (float)(to.mY - from.mY) * way / length;
					return;
				}
				way -= length;
			}
			outX = (float)getEnd(back).mX;
			outY = (float)getEnd(back).mY;
		}

		bool Map::isWall(int deck, int column) const
		{
			if (column <= 0 || column >= mPerDeck || deck < 0 || deck >= mDecks)
				return true;
			if (!hasRoom(deck * mPerDeck + column - 1) || !hasRoom(deck * mPerDeck + column))
				return true;
			for (const Wall& wall : mWalls)
			{
				if (wall.mDeck == deck && wall.mColumn == column)
					return true;
			}
			return false;
		}


		// ----- The way from one place to another -----

		namespace
		{
			// All the ways out of a deck, and how far it is from one of them to the next. Everybody has their own taste, so they don't all go the same way
			struct Link
			{
				int mDeck, mToDeck;
				float mX, mToX;
				float mLength;
				bool mUp;				// The button for it
			};
			const int NUM_TASTES = 4;
			const float UNREACHABLE = 1.0e6f;
			struct Routes
			{
				const Map* mMap = nullptr;
				std::vector<Link> mLinks;
				std::vector<float> mCosts[NUM_TASTES];			// Of each one
				std::vector<float> mBetween[NUM_TASTES];		// From getting on one of them until getting on the other one
			};
			Routes mRoutes;

			bool canWalk(const Map& map, int deck, float from, float to)
			{
				const int last = map.mPerDeck - 1;
				const int a = std::max(0, std::min((int)std::min(from, to) / ROOM_WIDTH, last));
				const int b = std::max(0, std::min((int)std::max(from, to) / ROOM_WIDTH, last));
				for (int column = a + 1; column <= b; ++column)
				{
					if (map.isWall(deck, column))
						return false;
				}
				return true;
			}

			const Routes& getRoutes()
			{
				const Map& map = getMap();
				if (mRoutes.mMap == &map)
					return mRoutes;
				mRoutes.mMap = &map;
				std::vector<Link>& links = mRoutes.mLinks;
				links.clear();
				for (const Shaft& shaft : map.mShafts)
				{
					links.push_back({ shaft.mDeck, shaft.mDeck - 1, (float)shaft.mSpringX, (float)shaft.mSpringX, 170.0f, true });
					links.push_back({ shaft.mDeck - 1, shaft.mDeck, (float)shaft.mTrapX, (float)shaft.mTrapX, 120.0f, false });
				}
				for (const Ride& ride : map.mRides)
				{
					const float length = (float)ride.getTicks() * TOP_SPEED + 60.0f;
					for (int back = 0; back < (ride.mBothWays ? 2 : 1); ++back)
					{
						const Point from = ride.getEnd(back == 0);
						const Point to = ride.getEnd(back != 0);
						links.push_back({ from.mY / DECK_HEIGHT, to.mY / DECK_HEIGHT, (float)from.mX, (float)to.mX, length, to.mY <= from.mY });
					}
				}
				const size_t count = links.size();
				for (int taste = 0; taste < NUM_TASTES; ++taste)
				{
					std::vector<float>& costs = mRoutes.mCosts[taste];
					std::vector<float>& between = mRoutes.mBetween[taste];
					costs.resize(count);
					between.assign(count * count, UNREACHABLE);
					for (size_t k = 0; k < count; ++k)
						costs[k] = links[k].mLength * (1.0f + (float)((k * 5 + (size_t)taste * 3) % 7) * 0.12f);
					for (size_t a = 0; a < count; ++a)
					{
						for (size_t b = 0; b < count; ++b)
						{
							if (a == b)
								between[a * count + b] = 0.0f;
							else if (links[a].mToDeck == links[b].mDeck && canWalk(map, links[b].mDeck, links[a].mToX, links[b].mX))
								between[a * count + b] = costs[a] + std::fabs(links[a].mToX - links[b].mX);
						}
					}
					for (size_t via = 0; via < count; ++via)
					{
						for (size_t a = 0; a < count; ++a)
						{
							for (size_t b = 0; b < count; ++b)
								between[a * count + b] = std::min(between[a * count + b], between[a * count + via] + between[via * count + b]);
						}
					}
				}
				return mRoutes;
			}

			float findWay(int taste, float x, int deck, float toX, int toDeck, const Link*& outFirst)
			{
				// Either on foot, or with the first link to take
				const Routes& routes = getRoutes();
				const size_t count = routes.mLinks.size();
				const std::vector<float>& costs = routes.mCosts[(unsigned)taste % NUM_TASTES];
				const std::vector<float>& between = routes.mBetween[(unsigned)taste % NUM_TASTES];
				outFirst = nullptr;
				float best = (deck == toDeck && canWalk(getMap(), deck, x, toX)) ? std::fabs(toX - x) : UNREACHABLE;
				float ends[64];
				for (size_t b = 0; b < count && b < 64; ++b)
				{
					const Link& link = routes.mLinks[b];
					ends[b] = (link.mToDeck == toDeck && canWalk(getMap(), toDeck, link.mToX, toX)) ? (costs[b] + std::fabs(toX - link.mToX)) : UNREACHABLE;
				}
				for (size_t a = 0; a < count && a < 64; ++a)
				{
					const Link& link = routes.mLinks[a];
					if (link.mDeck != deck || !canWalk(getMap(), deck, x, link.mX))
						continue;
					const float start = std::fabs(link.mX - x);
					for (size_t b = 0; b < count && b < 64 && start < best; ++b)
					{
						const float way = start + between[a * count + b] + ends[b];
						if (way < best)
						{
							best = way;
							outFirst = &link;
						}
					}
				}
				return best;
			}

			float getWayLength(float x, int deck, float toX, int toDeck)
			{
				const Link* first = nullptr;
				return findWay(0, x, deck, toX, toDeck, first);
			}
		}

		float getDistance(float x, int deck, float toX, int toDeck)	{ return getWayLength(x, deck, toX, toDeck); }
		int getRepairRoom(Sabotage sabotage)	{ return getMap().mRepairRoom[(sabotage == Sabotage::LIGHTS) ? 0 : (sabotage == Sabotage::COMMS) ? 2 : 1]; }
		int getRepairX(Sabotage sabotage)		{ return getMap().mRepairX[(sabotage == Sabotage::LIGHTS) ? 0 : (sabotage == Sabotage::COMMS) ? 2 : 1]; }

		float Tension::getWeight(Say say)
		{
			switch (say)
			{
				case Say::WITNESS:
				case Say::VENTED:
				case Say::PROOF:
				case Say::CHASED:
				case Say::CULPRIT:
				case Say::BACK:
				case Say::TAMPER:
				case Say::BET:
				case Say::CAMKILL:
					return 1.6f;
				case Say::LIAR:
				case Say::EXHIBIT:
				case Say::REALDET:
				case Say::NOCLUES:
				case Say::ASK_EVIDENCE:
				case Say::SELFREPORT:
				case Say::SAWYOU:
				case Say::VOTEFOR:
				case Say::LASTCHANCE:
				case Say::HOHO:
				case Say::STOODBY:
				case Say::NOREPORT:
				case Say::WALKEDOFF:
				case Say::WHATDOING:
				case Say::ONLYYOU:
				case Say::INROOM:
				case Say::FRESH:
				case Say::FASTONE:
				case Say::LASTWITH:
				case Say::INTHEDARK:
				case Say::NOHELP:
				case Say::LEFTUS:
				case Say::ONLYLEFT:
				case Say::ONCAMS:
				case Say::NOTATCAMS:
				case Say::ONEOFTWO:
				case Say::BOTHSPIES:
				case Say::REVENGE:
					return 1.1f;
				case Say::SUSPECT:
				case Say::AGREE:
				case Say::NEAR:
				case Say::STALKS:
				case Say::CHANGED:
				case Say::BEFORE:
				case Say::NOTWITHME:
				case Say::NOTTHERE:
				case Say::NOVENT:
				case Say::METHERE:
				case Say::ODD:
				case Say::MISLED:
				case Say::ASK_YOU:
					return 0.7f;
				case Say::DENY:
				case Say::NOTSELF:
				case Say::FRAMED:
				case Say::SPARED:
				case Say::FLED:
				case Say::QUICK:
				case Say::QUIET:
				case Say::COVERS:
				case Say::ASK_WHY:
				case Say::NOTYOU:
				case Say::WATCH:
					return 0.4f;
				case Say::CALM:
				case Say::JOKE:
				case Say::GRATEFUL:
				case Say::SORRY:
				case Say::CONVINCED:
				case Say::SKIP:
				case Say::WASWITHME:
					return -0.5f;
				default:
					return 0.0f;
			}
		}

		int Tension::update(const Game& game)
		{
			if (game.getPhase() == Phase::VOTING)
				return 2;
			if (game.getPhase() != Phase::TALKING)
			{
				reset();
				return 0;
			}
			const std::vector<Line>& lines = game.getLines();
			if (lines.size() < mLines)
				mLines = 0;
			for (; mLines < lines.size(); ++mLines)
				mHeat = std::max(0.0f, std::min(mHeat + getWeight(lines[mLines].mSay), 5.0f));
			mHeat = std::max(0.0f, mHeat - 1.0f / (7.0f * TICKS));

			// The last seconds are always exciting
			int level = (mHeat >= 3.8f) ? 2 : (mHeat >= 1.9f) ? 1 : 0;
			const int left = game.getTalkingTicksLeft();
			level = std::max(level, (left < 10 * TICKS) ? 2 : (left < 20 * TICKS) ? 1 : 0);
			if (level > mLevel)
			{
				mLevel = level;
				mHold = 7 * TICKS;			// At least three bars
			}
			else if (level == mLevel)
				mHold = std::max(mHold, 2 * TICKS);
			else if (--mHold <= 0)
			{
				--mLevel;
				mHold = 3 * TICKS;
			}
			return mLevel;
		}

		int Player::getJobsDone() const
		{
			int count = 0;
			for (const Job& job : mJobs)
				count += job.mDone ? 1 : 0;
			return count;
		}

		bool needsWho(Say say)
		{
			switch (say)
			{
				case Say::SAW: case Say::HEADING: case Say::SUSPECT: case Say::WITNESS: case Say::VOUCH: case Say::ASK: case Say::LIAR: case Say::BACK:
				case Say::WITH: case Say::NEAR: case Say::VENTED: case Say::SEENWORK: case Say::STALKS: case Say::QUICK: case Say::AGREE: case Say::CHANGED:
				case Say::VOTEFOR: case Say::ASK_WHO: case Say::ASK_SEEN: case Say::ASK_WHY: case Say::GRATEFUL: case Say::TAMPER: case Say::ASK_DOING: case Say::LAZY: case Say::ALWAYS:
				case Say::BET: case Say::DOUBT: case Say::STAY: case Say::WATCH: case Say::MISLED:
				case Say::NOTWITHME: case Say::SAWYOU: case Say::WASWITHME: case Say::NOTTHERE: case Say::BEFORE: case Say::METHERE: case Say::NOVENT: case Say::JUSTBEFORE:
				case Say::ITRUST: case Say::YESYOU: case Say::NOTYOU: case Say::TRACKED: case Say::ASK_WAY: case Say::ASK_JOB: case Say::ASK_TRUST: case Say::ASK_THINK: case Say::ASK_ME: case Say::ASK_ROLE:
				case Say::SPARED: case Say::FRAMED: case Say::TOOFAR: case Say::CONVINCED: case Say::ODD: case Say::QUIET: case Say::COVERS: case Say::HEAROUT: case Say::LASTCHANCE: case Say::SELFREPORT: case Say::FINDER:
				case Say::PROOF: case Say::ASK_LAST: case Say::LASTSEEN: case Say::NEVERSAW: case Say::ASK_YOU: case Say::ASK_SAWME: case Say::SAWME: case Say::NOTSEENYOU:
				case Say::HARDALIBI: case Say::HARDSAW: case Say::HARDVENT: case Say::HABITYOU:
				case Say::WHICHJOB: case Say::NOBODYSAW: case Say::TOOEASY: case Say::EXCUSES: case Say::PROVEIT: case Say::THENWHY: case Say::APOLOGIZE: case Say::STANDBY: case Say::SAYSYOU:
				case Say::FAIRPOINT: case Say::TAKEBACK: case Say::WHATEVER: case Say::LEAVEALONE: case Say::WHYPROTECT: case Say::KNOWTHEM:
				case Say::NICETRY: case Say::TURNAROUND: case Say::DETAILSAW: case Say::DETAILVENT: case Say::CALLWITNESS:
				case Say::CULPRIT: case Say::CLEARED: case Say::REALDET: case Say::NOCLUES: case Say::CHECKAGAIN: case Say::EXHIBIT: case Say::ASK_EVIDENCE: case Say::HONEST: case Say::WHICHONE:
				case Say::WRONGONE: case Say::ALLONONE: case Say::VOTEME: case Say::OLDONE:
				case Say::DEFENDED: case Say::FOOLEDME: case Say::CHASED: case Say::SAMEWAY: case Say::STICKWITH: case Say::OTHERWAY: case Say::JESTERISH: case Say::JESTERTRAP:
				case Say::STOODBY: case Say::NOREPORT: case Say::WALKEDOFF: case Say::WHATDOING: case Say::ONLYYOU: case Say::FRESH: case Say::YOUTOO: case Say::BADSHERIFF: case Say::FASTONE: case Say::LASTWITH: case Say::INTHEDARK: case Say::NOHELP: case Say::LEFTUS: case Say::ONLYLEFT: case Say::ONCAMS: case Say::CAMKILL: case Say::NOTATCAMS: case Say::ONEOFTWO: case Say::BOTHSPIES: case Say::REVENGE:
				case Say::ISAWIT: case Say::GOODIDEA: case Say::BADIDEA: case Say::GLADROLE: case Say::ROLEDOUBT: case Say::THATSME:
				case Say::INROOM: case Say::MIXEDUP: case Say::WASMORPH: case Say::CONVENIENT: case Say::MAYBEMORPH: case Say::TWICE: case Say::NOTSHUT: case Say::YES: case Say::NO:
				case Say::JUSTMISSED: case Say::DUMBSPY: case Say::LASTSPY: case Say::WHYME: case Say::CONFESS:
				case Say::VENTJUMP: case Say::NOTINTHERE: case Say::HARDROOM: case Say::ARRESTED: case Say::HARDCLEAR: case Say::MARINATE: case Say::THIRDSPY: case Say::FAKEWORK: case Say::NERVOUS: case Say::TWOPLACES: case Say::NOLOG: case Say::ILLUSION:
					return true;
				default:
					return false;
			}
		}

		bool isAboutLocked(Say say)	{ return say == Say::ASK_LAST || say == Say::LASTSEEN || say == Say::NEVERSAW || say == Say::OLDONE || say == Say::BADSHERIFF; }
		bool isPressing(Say say)	{ return say >= Say::STOODBY && say <= Say::ONLYLEFT; }
		bool isBetweenTwo(Say say)	{ return say == Say::ONEOFTWO || say == Say::BOTHSPIES || say == Say::REVENGE; }
		bool isQuestion(Say say)		{ return say == Say::ASK || say == Say::ASK_WHO || say == Say::ASK_SEEN || say == Say::ASK_WHY || say == Say::ASK_DOING ||
													 say == Say::ASK_WAY || say == Say::ASK_JOB || say == Say::ASK_TRUST || say == Say::ASK_THINK || say == Say::ASK_ME || say == Say::ASK_ROLE || say == Say::ASK_YOU || say == Say::ASK_SAWME || say == Say::ASK_EVIDENCE || say == Say::LASTCHANCE; }
		bool isAskingAll(Say say)	{ return say == Say::ASK_VOTE || say == Say::ASK_PROOF || say == Say::ASK_SKIP || say == Say::ASK_ROLES || say == Say::ASK_LAST || say == Say::ASK_CAMS || say == Say::ASK_TWICE || say == Say::CLAIM; }
		bool hasExtra(Say say)		{ return say == Say::MYJOB || say == Say::MIDJOB || say == Say::MYROLE || say == Say::CLAIM || say == Say::HARDJOB || say == Say::WAWARIO || say == Say::OPINION || say == Say::CLUEAGE || say == Say::LOGGED; }
		bool isHard(Say say)		{ return say == Say::HARDALIBI || say == Say::HARDJOB || say == Say::HARDSAW || say == Say::HARDVENT || say == Say::HARDROOM; }

		bool needsPlace(Say say)
		{
			return say == Say::ILLUSION || say == Say::TWOPLACES || say == Say::NOTBOTH || say == Say::CLUEWAY || say == Say::LOGGED || say == Say::LOCKEDIN || say == Say::VENTJUMP || say == Say::NOTINTHERE || say == Say::HARDROOM || say == Say::NOTSHUT || say == Say::NOBODYTHERE || say == Say::ONCAMS || say == Say::CAMKILL || say == Say::WATCHING || say == Say::CHASED || say == Say::EXHIBIT || say == Say::CORRECT || say == Say::EARLIER || say == Say::WITHALL || say == Say::MIDJOB || say == Say::DETAILSAW || say == Say::DETAILVENT || say == Say::CALLWITNESS || say == Say::HABITJOB || say == Say::HABITWAY || say == Say::HABITLIKE || say == Say::HARDALIBI || say == Say::HARDVENT || say == Say::MEETAT || say == Say::LASTSEEN || say == Say::SAWME || say == Say::SAWYOU || say == Say::NOTTHERE || say == Say::BEFORE || say == Say::METHERE || say == Say::NOVENT || say == Say::CAMEFROM || say == Say::GOINGTO || say == Say::JUSTBEFORE || say == Say::TRACKED ||
				   say == Say::FOUND || say == Say::WHERE || say == Say::SAW || say == Say::HEADING || say == Say::WITH || say == Say::ALONE || say == Say::WORKING ||
				   say == Say::PASSING || say == Say::NOBODY || say == Say::VENTED || say == Say::SEENWORK || say == Say::TAMPER || say == Say::ASK_DOING || say == Say::ALWAYS || say == Say::ASK_PLACE;
		}

		bool isAccusation(Say say)
		{
			switch (say)
			{
				case Say::NOLOG: case Say::SUSPECT: case Say::WITNESS: case Say::VENTED: case Say::TAMPER: case Say::NEAR: case Say::LAZY: case Say::ALWAYS: case Say::STALKS: case Say::QUICK: case Say::SELFREPORT: case Say::VENTJUMP: case Say::NOTINTHERE: case Say::HARDROOM: case Say::MARINATE: case Say::FAKEWORK: case Say::NERVOUS:
				case Say::DETAILSAW: case Say::DETAILVENT: case Say::TURNAROUND: case Say::CULPRIT: case Say::EXHIBIT: case Say::SAWYOU: case Say::CHASED: case Say::DEFENDED:
				case Say::STOODBY: case Say::NOREPORT: case Say::WALKEDOFF: case Say::WHATDOING: case Say::ONLYYOU: case Say::INROOM: case Say::FRESH: case Say::BOTHSPIES: case Say::CAMKILL:
				case Say::FASTONE: case Say::LASTWITH: case Say::INTHEDARK: case Say::NOHELP: case Say::LEFTUS: case Say::ONLYLEFT: case Say::THATSME:
				case Say::BET: case Say::PROOF: case Say::CHANGED: case Say::LIAR: case Say::WATCH: case Say::ODD: case Say::AGREE: case Say::VOTEFOR: case Say::COVERS: case Say::QUIET:
					return true;
				default:
					return false;
			}
		}

		bool isNice(Say say)
		{
			switch (say)
			{
				case Say::HARDCLEAR: case Say::VOUCH: case Say::BACK: case Say::DOUBT: case Say::SEENWORK: case Say::WASWITHME: case Say::ITRUST: case Say::YESYOU: case Say::SAWME: case Say::TOOFAR: case Say::CONVINCED:
				case Say::CLEARED: case Say::WRONGONE: case Say::ALLONONE: case Say::VOTEME: case Say::FINDER: case Say::HEAROUT: case Say::LEAVEALONE: case Say::JESTERTRAP: case Say::FAIRPOINT: case Say::TAKEBACK:
				case Say::GRATEFUL: case Say::GOODIDEA: case Say::GLADROLE: case Say::MIXEDUP: case Say::WASMORPH: case Say::MAYBEMORPH: case Say::TWICE: case Say::ILLUSION:
					return true;
				default:
					return false;
			}
		}

		bool isComeback(Say say)	{ return (say >= Say::WASNTME && say <= Say::SHOWYOU) || (say >= Say::WHICHJOB && say <= Say::STAYOUT) || say == Say::NICETRY || say == Say::JESTERISH || say == Say::TURNAROUND || say == Say::CALLWITNESS || say == Say::CHECKAGAIN || say == Say::HONEST || say == Say::WHICHONE || say == Say::SAMEWAY || say == Say::STICKWITH || say == Say::OTHERWAY || say == Say::FOOLEDME; }

		bool canBeYesOrNo(const Line& line)
		{
			switch (line.mSay)
			{
				case Say::ASK_ME: case Say::ASK_YOU: case Say::ASK_SAWME: case Say::ASK_SEEN: case Say::ASK_PROOF: case Say::ASK_SKIP: case Say::ASK_CAMS: case Say::ASK_TWICE: case Say::CLAIM:
				case Say::JESTERISH: case Say::LASTCHANCE: case Say::STAY: case Say::MEETAT: case Say::PAIRS: case Say::JOBSFIRST: case Say::SKIP: case Say::CHECKME: case Say::SHOWYOU: case Say::APOLOGIZE:
					return true;
				default:
					return isAccusation(line.mSay);
			}
		}

		Say getMeaning(const Line& question, bool isYes)
		{
			switch (question.mSay)
			{
				case Say::ASK_ME:		return isYes ? Say::YESYOU : Say::NOTYOU;
				case Say::ASK_SAWME:	return isYes ? Say::SAWME : Say::NOTSEENYOU;
				case Say::ASK_SEEN:		return isYes ? Say::NONE : Say::SAWNOBODY;
				case Say::ASK_PROOF:	return isYes ? Say::NONE : Say::NOPROOF;
				case Say::ASK_CAMS:
				case Say::ASK_TWICE:	return isYes ? Say::NONE : Say::NOIDEA;
				case Say::ASK_SKIP:		return isYes ? Say::SKIP : Say::NONE;
				case Say::STAY: case Say::MEETAT: case Say::PAIRS: case Say::JOBSFIRST: case Say::SKIP: case Say::CHECKME: case Say::SHOWYOU:
					return isYes ? Say::GOODIDEA : Say::BADIDEA;
				case Say::CLAIM:		return isYes ? Say::THATSME : Say::GLADROLE;
				case Say::APOLOGIZE:	return isYes ? Say::MIXEDUP : Say::STANDBY;
				default:				return isYes ? Say::VOTEDARE : Say::DENY;		// "It was you!" - "Yes!" Who says that?
			}
		}

		bool isClosing(Say say)
		{
			switch (say)
			{
				case Say::SAYSYOU: case Say::STANDBY: case Say::NICETRY: case Say::LASTSPY: case Say::WHATEVER: case Say::STAYOUT: case Say::SORRY: case Say::HONEST: case Say::CORRECT: case Say::EARLIER:
				case Say::LOGGED: case Say::NOPROOF: case Say::FEELING: case Say::NOIDEA: case Say::DUNNO: case Say::ADMIT: case Say::TRUSTME: case Say::DENY: case Say::WASNTME: case Say::MYJOB: case Say::MIDJOB: case Say::HARDJOB: case Say::HARDALIBI:
				case Say::JOBSDONE: case Say::CHECKME: case Say::SHOWYOU: case Say::COINCIDENCE: case Say::SOWHAT: case Say::REGRET: case Say::BOLD: case Say::WHERE: case Say::ALONE: case Say::PASSING: case Say::CAMEFROM: case Say::GOINGTO:
				case Say::HABITWAY: case Say::HABITLIKE: case Say::HABITJOB: case Say::WORKING: case Say::WITH: case Say::SAWNOBODY: case Say::DARK: case Say::REPAIR: case Say::LOST: case Say::FLED: case Say::NOJOB: case Say::SPARED: case Say::FRAMED:
				case Say::NOBODYTHERE: case Say::NOTREALME: case Say::CONVENIENT: case Say::BIGBRAIN: case Say::NOROLE: case Say::MYROLE: case Say::SHORTCUT: case Say::JUSTMISSED: case Say::CORNER: case Say::MAYVENT: case Say::BARMOVED: case Say::DUMBSPY:
				case Say::WHYME: case Say::SAMEWAY: case Say::STICKWITH: case Say::OTHERWAY: case Say::FOOLEDME: case Say::CHECKAGAIN: case Say::REALDET: case Say::NOCLUES: case Say::WEREFINE: case Say::TOOLATE: case Say::BLURRY: case Say::WATCHING:
				case Say::ABOUTTO: case Say::FORHELP: case Say::DIDNTSEE: case Say::THROUGHVENT: case Say::NOSHERIFF: case Say::KNOWTHEM: case Say::LOCKEDIN: case Say::WITHALL: case Say::NOTSELF: case Say::ALLWRONG: case Say::YES: case Say::NO:
				case Say::OLDONE: case Say::BADIDEA: case Say::ROLEDOUBT: case Say::NOVENT: case Say::MARINATE: case Say::HOHO: case Say::VOTEDARE:
					return true;
				default:
					return isNice(say);
			}
		}

		std::vector<Say> getComebacks(const Line& line)
		{
			if (line.mSay == Say::YES || line.mSay == Say::NO)
			{
				Line meant = line;
				meant.mSay = (Say)(uint8_t)line.mExtra;
				if (meant.mSay != Say::NONE && meant.mSay != Say::YES && meant.mSay != Say::NO)
					return getComebacks(meant);
				return (line.mSay == Say::YES) ? std::vector<Say> { Say::ASK_EVIDENCE, Say::FAIRPOINT, Say::WHATEVER } : std::vector<Say> { Say::FAIRPOINT, Say::WHATEVER };
			}
			if (line.mDepth >= 5)
				return (line.mSay == Say::WHATEVER || line.mSay == Say::FAIRPOINT || line.mSay == Say::TAKEBACK) ? std::vector<Say>() : std::vector<Say> { Say::FAIRPOINT, Say::WHATEVER };
			switch (line.mSay)
			{
				// They've explained themselves
				case Say::WORKING:
				case Say::HABITJOB:
					return { Say::WHICHJOB, Say::NOBODYSAW, Say::EXCUSES, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::MYJOB:
				case Say::MIDJOB:
				case Say::HARDJOB:
					return { Say::NOBODYSAW, Say::PROVEIT, Say::TOOEASY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::WHERE:
				case Say::ALONE:
				case Say::PASSING:
				case Say::CAMEFROM:
				case Say::GOINGTO:
				case Say::HABITWAY:
				case Say::HABITLIKE:
					return { Say::NOBODYSAW, Say::TOOEASY, Say::ASK_WHO, Say::INROOM, Say::ASK_JOB, Say::PROVEIT, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::SAWNOBODY:
					return { Say::ASK, Say::ASK_JOB, Say::EXCUSES, Say::TOOEASY, Say::FAIRPOINT };
				case Say::DENY:
				case Say::TRUSTME:
				case Say::NOTSELF:
				case Say::ALLWRONG:
					return { Say::TOOEASY, Say::LASTSPY, Say::PROVEIT, Say::STANDBY, Say::INROOM, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::DARK:
				case Say::REPAIR:
				case Say::LOST:
				case Say::FLED:
				case Say::COINCIDENCE:
				case Say::NOJOB:
				case Say::DUNNO:
				case Say::ADMIT:
					return { Say::JESTERISH, Say::EXCUSES, Say::LASTSPY, Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::CHECKME:
				case Say::SHOWYOU:
					return { Say::GOODIDEA, Say::BADIDEA, Say::TOOEASY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::SPARED:
				case Say::FRAMED:
				case Say::HABITYOU:
					return { Say::SAYSYOU, Say::EXCUSES, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::NOBODYTHERE:
					return { Say::STANDBY, Say::TOOEASY, Say::SAYSYOU, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::LOGGED:
					return { Say::NOLOG, Say::FAIRPOINT, Say::MAYBEMORPH, Say::TAKEBACK };
				case Say::NOLOG:
					return { Say::CHECKAGAIN, Say::REGRET, Say::DENY, Say::TRUSTME, Say::WHATEVER };
				case Say::NOTREALME:
					return { Say::CONVENIENT, Say::MAYBEMORPH, Say::ISAWIT, Say::WASMORPH, Say::FAIRPOINT };
				case Say::CONVENIENT:
					return { Say::TRUSTME, Say::SHOWYOU, Say::SAYSYOU, Say::REGRET, Say::WHATEVER };
				case Say::BOLD:
					return { Say::NOVOTE, Say::APOLOGIZE, Say::JESTERISH, Say::FAIRPOINT, Say::WHATEVER };
				case Say::MIXEDUP:
				case Say::MAYBEMORPH:
					return { Say::FAIRPOINT, Say::WHATEVER };
				case Say::WASMORPH:
				case Say::TWICE:
				case Say::ILLUSION:
					return { Say::MAYBEMORPH, Say::CONVENIENT, Say::FAIRPOINT, Say::WHATEVER };
				case Say::WASNTME:
					return { Say::ISAWIT, Say::STANDBY, Say::NICETRY, Say::MAYBEMORPH, Say::WASMORPH, Say::MIXEDUP, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::REGRET:
					return { Say::STANDBY, Say::TOOEASY, Say::JESTERISH, Say::FAIRPOINT, Say::TAKEBACK };
				// They've got nothing
				case Say::NOPROOF:
				case Say::FEELING:
				case Say::NOIDEA:
					return { Say::THENWHY, Say::NOVOTE, Say::APOLOGIZE, Say::SAYSYOU, Say::WHATEVER };
				case Say::CORRECT:
				case Say::EARLIER:
					return { Say::FAIRPOINT, Say::NOBODYSAW, Say::TOOEASY, Say::ASK_WHO, Say::PROVEIT, Say::TAKEBACK };
				case Say::HONEST:
					return { Say::FAIRPOINT, Say::WHICHONE, Say::EXCUSES, Say::LASTSPY, Say::TOOEASY, Say::TAKEBACK };
				case Say::WHICHONE:
					return { Say::CORRECT, Say::EARLIER, Say::HONEST, Say::SORRY, Say::DUNNO };
				case Say::SORRY:
					return { Say::FAIRPOINT, Say::WHICHONE, Say::TOOEASY, Say::EXCUSES, Say::WHATEVER };
				// And back again
				case Say::WHICHJOB:
					return { Say::MYJOB, Say::MIDJOB, Say::BARMOVED, Say::NOJOB, Say::CHECKME, Say::DUNNO };
				case Say::NOBODYSAW:
					return { Say::CHECKME, Say::BARMOVED, Say::SOWHAT, Say::TRUSTME, Say::DENY, Say::SHOWYOU };
				case Say::TOOEASY:
				case Say::EXCUSES:
					return { Say::SAYSYOU, Say::PROVEIT, Say::JOBSDONE, Say::CHECKME, Say::TRUSTME, Say::REGRET, Say::DENY };
				case Say::PROVEIT:
					return { Say::PROOF, Say::WITNESS, Say::ISAWIT, Say::BOLD, Say::CHECKME, Say::MYJOB, Say::SHOWYOU, Say::NOPROOF, Say::FEELING, Say::STANDBY, Say::TRUSTME };
				case Say::ISAWIT:
					return { Say::WASNTME, Say::PROVEIT, Say::SAYSYOU, Say::REGRET, Say::WHATEVER };
				case Say::THENWHY:
				case Say::NOVOTE:
					return { Say::FEELING, Say::ISAWIT, Say::STANDBY, Say::BOLD, Say::MIXEDUP, Say::WASMORPH, Say::TAKEBACK, Say::SORRY, Say::WHATEVER };
				case Say::APOLOGIZE:
					return { Say::SORRY, Say::STANDBY, Say::TAKEBACK, Say::MIXEDUP, Say::WASMORPH, Say::BOLD, Say::WHATEVER };
				case Say::STANDBY:
					return { Say::PROVEIT, Say::REGRET, Say::SAYSYOU, Say::WHATEVER };
				case Say::SAYSYOU:
					return { Say::PROVEIT, Say::STANDBY, Say::TOOEASY, Say::WHATEVER };
				case Say::SOWHAT:
					return { Say::STANDBY, Say::EXCUSES, Say::JESTERISH, Say::FAIRPOINT, Say::WHATEVER };
				case Say::LEAVEALONE:
					return { Say::WHYPROTECT, Say::STANDBY, Say::COVERS, Say::TAKEBACK, Say::WHATEVER };
				case Say::WHYPROTECT:
					return { Say::KNOWTHEM, Say::PROVEIT, Say::STAYOUT, Say::WHATEVER };
				case Say::KNOWTHEM:
					return { Say::TOOEASY, Say::FAIRPOINT, Say::COVERS, Say::WHATEVER };
				case Say::LOCKEDIN:
					return { Say::NOTSHUT, Say::NOBODYSAW, Say::TOOEASY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::WITHALL:
					return { Say::TOOEASY, Say::PROVEIT, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::NICETRY:
					return { Say::TURNAROUND, Say::PROVEIT, Say::DENY, Say::REGRET, Say::WHATEVER };
				case Say::CALLWITNESS:
					return { Say::BACK, Say::NOTWITHME, Say::SAWNOBODY, Say::DUNNO, Say::STAYOUT };
				case Say::MARINATE:
					return { Say::COINCIDENCE, Say::SAYSYOU, Say::PROVEIT, Say::WHATEVER, Say::TURNAROUND };
				case Say::FAKEWORK:
					return { Say::BARMOVED, Say::JOBSDONE, Say::CHECKME, Say::ASK_EVIDENCE, Say::SAYSYOU };
				case Say::NERVOUS:
					return { Say::SOWHAT, Say::DENY, Say::TRUSTME, Say::SAYSYOU, Say::HONEST };
				case Say::THIRDSPY:
					return { Say::KNOWTHEM, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::ARRESTED:
					return { Say::THATSME, Say::GLADROLE, Say::ROLEDOUBT, Say::PROVEIT, Say::TOOEASY, Say::FAIRPOINT };
				case Say::BIGBRAIN:
					return { Say::FAIRPOINT, Say::EXCUSES, Say::WHATEVER };
				// What to do now
				case Say::DONTSKIP:
				case Say::STAY:
				case Say::PAIRS:
				case Say::MEETAT:
				case Say::JOBSFIRST:
				case Say::SKIP:
					return { Say::GOODIDEA, Say::BADIDEA, Say::FAIRPOINT };
				// Who are they really?
				case Say::CLAIM:
				case Say::MYROLE:
					return { Say::GLADROLE, Say::ROLEDOUBT, Say::THATSME, Say::TOOEASY, Say::FAIRPOINT };
				case Say::NOROLE:
					return { Say::FAIRPOINT, Say::TOOEASY, Say::ASK_JOB };
				case Say::ROLEDOUBT:
					return { Say::SHOWYOU, Say::TRUSTME, Say::REGRET, Say::WHATEVER };
				case Say::THATSME:
					return { Say::ROLEDOUBT, Say::STANDBY, Say::LIAR, Say::SORRY, Say::WHATEVER };
				// Caught, so it's one word against the other
				case Say::VENTJUMP:
					return { Say::SHORTCUT, Say::MAYVENT, Say::TURNAROUND, Say::WASNTME, Say::PROVEIT, Say::NOTREALME, Say::REGRET, Say::SAYSYOU };
				case Say::VENTED:
					return { Say::MAYVENT, Say::TURNAROUND, Say::WASNTME, Say::PROVEIT, Say::NOTREALME, Say::REGRET, Say::SAYSYOU };
				case Say::CONFESS:
					return { Say::NICETRY, Say::WASNTME, Say::TOOEASY, Say::JOBSDONE, Say::DENY, Say::REGRET };
				case Say::SHORTCUT:
				case Say::JUSTMISSED:
				case Say::CORNER:
					return { Say::NOBODYSAW, Say::STANDBY, Say::TOOEASY, Say::LASTSPY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::MAYVENT:
					return { Say::THATSME, Say::ROLEDOUBT, Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::BARMOVED:
				case Say::JOBSDONE:
					return { Say::WHICHJOB, Say::NOBODYSAW, Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::DUMBSPY:
					return { Say::BIGBRAIN, Say::EXCUSES, Say::LASTSPY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::LASTSPY:
					return { Say::SAYSYOU, Say::TRUSTME, Say::JOBSDONE, Say::REGRET, Say::WHATEVER };
				case Say::WHYME:
					return { Say::STANDBY, Say::ISAWIT, Say::COINCIDENCE, Say::MIXEDUP, Say::FAIRPOINT, Say::WHATEVER };
				case Say::WITNESS:
				case Say::TAMPER:
					return { Say::TURNAROUND, Say::WASNTME, Say::PROVEIT, Say::NOTREALME, Say::REGRET, Say::SAYSYOU };
				case Say::LIAR:
					return { Say::TURNAROUND, Say::PROVEIT, Say::STANDBY, Say::SAYSYOU };
				case Say::TURNAROUND:
					return { Say::NICETRY, Say::PROVEIT, Say::STANDBY, Say::SAYSYOU };
				case Say::HARDSAW:
				case Say::HARDVENT:
					return { Say::MAYVENT, Say::TURNAROUND, Say::WASNTME, Say::ASK_EVIDENCE, Say::NOTREALME, Say::REGRET, Say::SAYSYOU };
				case Say::SELFREPORT:
					return { Say::NOTSELF, Say::DUMBSPY, Say::TURNAROUND, Say::ASK_EVIDENCE, Say::PROVEIT, Say::SAYSYOU };
				case Say::CHASED:
					return { Say::SAMEWAY, Say::STICKWITH, Say::OTHERWAY, Say::NOTREALME, Say::WASNTME, Say::ASK_EVIDENCE, Say::COINCIDENCE };
				case Say::JESTERISH:
					return { Say::VOTEDARE, Say::DENY, Say::TRUSTME, Say::SAYSYOU };
				case Say::VOTEDARE:
					return { Say::JESTERISH, Say::GOODIDEA, Say::STANDBY, Say::WHATEVER };
				case Say::JESTERTRAP:
					return { Say::WHYPROTECT, Say::COVERS, Say::FAIRPOINT, Say::STANDBY, Say::WHATEVER };
				case Say::DEFENDED:
					return { Say::FOOLEDME, Say::SORRY, Say::KNOWTHEM, Say::COINCIDENCE };
				case Say::FOOLEDME:
					return { Say::TOOEASY, Say::EXCUSES, Say::FAIRPOINT, Say::STANDBY, Say::WHATEVER };
				case Say::SAMEWAY:
				case Say::STICKWITH:
					return { Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::EXCUSES, Say::TAKEBACK };
				case Say::OTHERWAY:
					return { Say::NICETRY, Say::STANDBY, Say::SAYSYOU, Say::WHATEVER };
				// A detective, or at least somebody who says so
				case Say::CULPRIT:
					return { Say::CHECKAGAIN, Say::REALDET, Say::NOCLUES, Say::ASK_EVIDENCE, Say::TURNAROUND, Say::REGRET };
				case Say::CHECKAGAIN:
					return { Say::STANDBY, Say::NICETRY, Say::TAKEBACK, Say::WHATEVER };
				case Say::REALDET:
				case Say::NOCLUES:
					return { Say::STANDBY, Say::TURNAROUND, Say::SAYSYOU, Say::ASK_EVIDENCE, Say::TAKEBACK, Say::WHATEVER };
				case Say::CLEARED:
					return { Say::ASK_EVIDENCE, Say::WHYPROTECT, Say::FAIRPOINT, Say::TAKEBACK };
				// Their story has got a hole
				case Say::NOTINTHERE:
				case Say::HARDROOM:
					return { Say::CORNER, Say::JUSTMISSED, Say::CORRECT, Say::EARLIER, Say::HONEST, Say::NOTREALME, Say::SORRY, Say::PROVEIT };
				case Say::EXHIBIT:
				case Say::NOTSHUT:
				case Say::SAWYOU:
				case Say::BEFORE:
				case Say::CHANGED:
				case Say::NOTTHERE:
					return { Say::CORRECT, Say::EARLIER, Say::HONEST, Say::NOBODYTHERE, Say::NOTREALME, Say::SORRY, Say::WASNTME, Say::PROVEIT };
				case Say::NOTWITHME:
				case Say::METHERE:
					return { Say::CORRECT, Say::EARLIER, Say::HONEST, Say::SORRY, Say::ISAWIT, Say::SAYSYOU };
				case Say::OLDONE:
					return { Say::TOOEASY, Say::PROVEIT, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::NOVENT:
					return { Say::HONEST, Say::SORRY, Say::STANDBY, Say::ISAWIT };
				// Seen in the wrong place
				case Say::SAW:
				case Say::HEADING:
				case Say::NEAR:
				case Say::JUSTBEFORE:
				case Say::TRACKED:
					return { Say::COINCIDENCE, Say::SOWHAT, Say::WASNTME, Say::NOBODYTHERE, Say::NOTREALME, Say::MYJOB, Say::LOCKEDIN, Say::ASK_EVIDENCE };
				case Say::ALWAYS:
					return { Say::COINCIDENCE, Say::SOWHAT, Say::MYJOB, Say::NOBODYTHERE, Say::ASK_EVIDENCE };
				// By the capsule! And what they say to that
				case Say::STOODBY:
				case Say::FRESH:
				case Say::WHATDOING:
				case Say::ONLYYOU:
				case Say::INROOM:
					return { Say::ABOUTTO, Say::DIDNTSEE, Say::THROUGHVENT, Say::YOUTOO, Say::DUMBSPY, Say::FORHELP, Say::WASNTME };
				case Say::NOREPORT:
				case Say::WALKEDOFF:
					return { Say::DIDNTSEE, Say::FORHELP, Say::ABOUTTO, Say::YOUTOO, Say::WASNTME };
				case Say::FASTONE:
				case Say::ONLYLEFT:
					return { Say::DIDNTSEE, Say::THROUGHVENT, Say::COINCIDENCE, Say::YOUTOO, Say::PROVEIT, Say::REGRET };
				case Say::LASTWITH:
				case Say::LEFTUS:
					return { Say::WEREFINE, Say::MYJOB, Say::COINCIDENCE, Say::NOTREALME, Say::PROVEIT };
				case Say::INTHEDARK:
					return { Say::DARK, Say::COINCIDENCE, Say::DIDNTSEE, Say::PROVEIT };
				case Say::NOHELP:
					return { Say::TOOLATE, Say::LOCKEDIN, Say::MYJOB, Say::MIDJOB, Say::DUNNO };
				case Say::WEREFINE:
				case Say::TOOLATE:
				case Say::BLURRY:
					return { Say::TOOEASY, Say::EXCUSES, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::ONCAMS:
					return { Say::COINCIDENCE, Say::BLURRY, Say::NOTATCAMS, Say::NOBODYTHERE, Say::NOTREALME, Say::SOWHAT, Say::WASNTME, Say::MYJOB };
				case Say::CAMKILL:
					return { Say::BLURRY, Say::NOTATCAMS, Say::WASNTME, Say::NOTREALME, Say::TURNAROUND, Say::REGRET };
				case Say::NOTATCAMS:
					return { Say::WATCHING, Say::NICETRY, Say::ISAWIT, Say::SORRY };
				case Say::WATCHING:
					return { Say::FAIRPOINT, Say::TOOEASY, Say::PROVEIT, Say::TAKEBACK };
				case Say::ABOUTTO:
				case Say::FORHELP:
					return { Say::NOREPORT, Say::WALKEDOFF, Say::ONLYYOU, Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::DIDNTSEE:
					return { Say::STOODBY, Say::WHATDOING, Say::FRESH, Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::THROUGHVENT:
					return { Say::ONLYYOU, Say::FRESH, Say::WHATDOING, Say::EXCUSES, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::YOUTOO:
					return { Say::NOTSELF, Say::NICETRY, Say::STANDBY, Say::SAYSYOU };
				case Say::BADSHERIFF:
					return { Say::NOSHERIFF, Say::TOOEASY, Say::STANDBY, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::NOSHERIFF:
					return { Say::PROVEIT, Say::WHATEVER, Say::FAIRPOINT };
				// Somebody's having fun with the two of them
				case Say::ONEOFTWO:
				case Say::BOTHSPIES:
				case Say::REVENGE:
					return { Say::STAYOUT, Say::PROVEIT, Say::SAYSYOU, Say::TURNAROUND };
				// Somebody speaks up for the one they've accused
				case Say::HARDCLEAR:
				case Say::VOUCH:
				case Say::WASWITHME:
				case Say::DOUBT:
				case Say::HEAROUT:
				case Say::TOOFAR:
				case Say::ITRUST:
				case Say::FINDER:
				case Say::CONVINCED:
				case Say::SEENWORK:
				case Say::WRONGONE:
				case Say::ALLONONE:
				case Say::VOTEME:
					return { Say::WHYPROTECT, Say::PROVEIT, Say::STANDBY, Say::COVERS, Say::FAIRPOINT, Say::TAKEBACK };
				case Say::DETAILVENT:
					return { Say::MAYVENT, Say::WASNTME, Say::TURNAROUND, Say::PROVEIT, Say::REGRET, Say::SAYSYOU };
				case Say::DETAILSAW:
					return { Say::WASNTME, Say::TURNAROUND, Say::COINCIDENCE, Say::PROVEIT, Say::SAYSYOU };
				// Accused, just like that
				case Say::VOTEFOR:
					return { Say::ASK_WHY, Say::WHYME, Say::JOBSDONE, Say::REGRET, Say::PROVEIT, Say::SAYSYOU };
				case Say::WATCH:
					return { Say::CHECKME, Say::ASK_WHY, Say::SAYSYOU };
				case Say::LAZY:
					return { Say::JOBSDONE, Say::MYJOB, Say::MIDJOB, Say::BARMOVED, Say::NOJOB, Say::CHECKME, Say::SAYSYOU };
				case Say::QUIET:
					return { Say::NOIDEA, Say::ASK_WHY, Say::SAYSYOU };
				case Say::SUSPECT:
				case Say::BET:
				case Say::STALKS:
				case Say::QUICK:
				case Say::ODD:
				case Say::AGREE:
				case Say::PROOF:
				case Say::COVERS:
				case Say::MISLED:
				case Say::NOTYOU:
					return { Say::ASK_WHY, Say::ASK_EVIDENCE, Say::PROVEIT, Say::REGRET, Say::SAYSYOU };
				default:
					return std::vector<Say>();
			}
		}

		bool haveTunnel(int room, int other)
		{
			for (int k = 0; k < getMap().mVents.mCount; ++k)
			{
				for (int i = k / 3 * 3; i < k / 3 * 3 + 3 && i < getMap().mVents.mCount && room != other; ++i)
				{
					if (getMap().mVents[k].mRoom == room && getMap().mVents[i].mRoom == other)
						return true;
				}
			}
			return false;
		}

		bool hasVent(int room)
		{
			for (const Vent& vent : getMap().mVents)
			{
				if (vent.mRoom == room)
					return true;
			}
			return false;
		}

		std::string getPlaceText(int room, bool withIn, bool isStart)
		{
			if (room < 0)
				return isStart ? "In ..." : withIn ? "in ..." : "...";
			const Room& place = getMap().mRooms[getMap().hasRoom(room) ? room : getMap().mHall];
			std::string text;
			if (withIn)
				text = std::string(place.mIn) + " ";
			text += std::string(place.mHasArticle ? "the " : "") + place.mName;
			if (isStart)
				text[0] = (char)(text[0] - 'a' + 'A');
			return text;
		}

		static const char* getDirectText(const Line& line)
		{
			// "How do you know that it was me?"
			struct Reason { Say mSay; const char* mTexts[3]; };
			static const Reason REASONS[] =
			{
				{ Say::ASK_WHY,	{ "How do you know it was me, @?", "Me? Why me, @?", "And how do you know that, @?" } },
				{ Say::WITNESS,	{ "Because I SAW you do it, @!", "I was there, @! I saw EVERYTHING!", "You did it right in front of me, @!" } },
				{ Say::ONCAMS,	{ "I saw you on the cameras, @! %!", "The cameras don't lie, @: you were %!", "I was watching, @. You were %!" } },
				{ Say::CAMKILL,	{ "You're on CAMERA, @! You did it %!", "Smile, @! There's a camera %!", "I saw you do it from far away, @! %!" } },
				{ Say::FASTONE,	{ "That was FAST, @! And you were close!", "Seconds, not more! And who was right there? You, @!", "Nobody's THAT quick, @, except if they were already there!" } },
				{ Say::LASTWITH, { "You were the last one with ~, @!", "~ was with you, @, and then ~ was gone!", "Who was with ~ at the end? You, @!" } },
				{ Say::INTHEDARK, { "The lights go out, and you're right there, @? Sure!", "You were close by in the dark, @!", "You used the darkness, @!" } },
				{ Say::NOHELP,	{ "Everybody helped with the repairs, @. Where were you?", "I was there to fix it, @. You weren't!", "You didn't help us, @! Busy with something else?" } },
				{ Say::LEFTUS,	{ "You left us, @, and right after that, somebody's gone!", "One moment you're with us, @, and then: this!", "Why did you run off, @?" } },
				{ Say::ONLYLEFT, { "I know where the others were, @. Only you are left!", "Count them, @! It can only be you!", "If it wasn't any of the others, it was you, @!" } },
				{ Say::VENTED,	{ "You came out of a vent %, @!", "Because you use the vents, @! ^!", "I saw you crawl into a vent %, @!" } },
				{ Say::PROOF,	{ "I have PROOF, @! It was you!", "I can prove it, @. Give up!", "Proof? Plenty! It was you, @!" } },
				{ Say::CULPRIT,	{ "I'm the DETECTIVE, @! I examined you. It WAS you!", "My magnifying glass never lies, @: you did it!", "All the clues lead to you, @! Case closed!" } },
				{ Say::DEFENDED,	{ "You were defending ~, @! And ~ was a SPY!", "You stood up for ~ the spy, @! Why?", "You told us to trust ~, @. Funny, that!" } },
				{ Say::CHASED,	{ "You were chasing me %, @!", "You were right behind me %, @! You tried to get me!", "I had to run from you, @! ^!" } },
				{ Say::TAMPER,	{ "You broke something %, @!", "What did you do to that machine %, @?", "There were sparks % when you were there, @!" } },
				{ Say::SAW,		{ "Because you were %, @!", "I saw you %, @. That's why.", "You were %, @. Explain that!" } },
				{ Say::HEADING,	{ "You were on your way to #, @!", "I saw you run to #, @!", "Because you went to #, @." } },
				{ Say::JUSTBEFORE, { "You were % just before the alarm, @!", "Right before it, you were %, @!", "A moment before the alarm: you, %, @!" } },
				{ Say::NEAR,	{ "You were right next to it, @!", "Nobody was closer than you, @!", "Because you were right there, @!" } },
				{ Say::CHANGED,	{ "Your story keeps changing, @!", "First you say this and then that, @!", "Because you've told us two different things, @!" } },
				{ Say::LAZY,	{ "I've never seen you work, @!", "You just stand around all day, @!", "Have you done ANY job, @? See!" } },
				{ Say::STALKS,	{ "You follow me around, @!", "You're always right behind me, @. Creepy!", "Because you were after me, @!" } },
				{ Say::QUICK,	{ "You found that capsule very quickly, @!", "Funny that it's you who found it, @.", "How did you find it that fast, @?" } },
				{ Say::SELFREPORT,	{ "Because that was a self report, @!", "You locked them up yourself, @, and then you reported it!", "Self report, @! Nobody else was there!" } },
				{ Say::ALWAYS,	{ "It's always # with you, @!", "You say # each time, @!", "Always the same story with #, @!" } },
				{ Say::SUSPECT,	{ "I just think it's you, @.", "You act so strange, @!", "Look at you, @! So nervous!" } },
				{ Say::BET,		{ "I'd bet all my rings on you, @!", "It can only be you, @!", "I'm sure about you, @!" } },
				{ Say::TRACKED,	{ "I had a tracker on you, @! %!", "My tracker says you were %, @!", "You can't hide from my tracker, @: %!" } }
			};
			for (const Reason& reason : REASONS)
			{
				if (reason.mSay == line.mSay)
					return reason.mTexts[line.mVariant % 3];
			}
			return nullptr;
		}

		static int countVariants(const char* const (&texts)[NUM_VARIANTS])
		{
			int count = 1;
			while (count < NUM_VARIANTS && nullptr != texts[count])
				++count;
			return count;
		}

		static std::string makeText(const Line& line, const std::string* names, int* outWording);

		std::string getText(const Line& line, const std::string* names)
		{
			return makeText(line, names, nullptr);
		}

		static int getWording(const Line& line, uint8_t variant)
		{
			Line copy = line;
			copy.mVariant = variant;
			int wording = -1;
			makeText(copy, nullptr, &wording);
			return wording;
		}

		static std::string makeText(const Line& line, const std::string* names, int* outWording)
		{
			// @ is who it's about, # is the place, and with % or ^ it's "in the ..." or "In the ..."
			static const char* const TEXTS[(int)Say::_NUM][NUM_VARIANTS] =
			{
				{ "...", "...", "..." },
				{ "I found a capsule! ^!", "Somebody's locked up! ^!", "There's a capsule %!", "Come quick! There's a capsule %!", "Oh no, a capsule! ^!", "Look what I've found %: a capsule!" },
				{ "We need to talk!", "Everybody, come here!", "I pressed it. It's important!", "Meeting! Now!", "Sorry to bother you, but this can't wait!", "Listen up, everybody!" },
				{ "I was %.", "Me? ^, all the time.", "I was busy %.", "Where was I? ^!", "I was %. Same as always.", "^. You can ask anybody!", "Let me think... ^, yes." },
				{ "I saw @ %.", "@ was %.", "I ran into @. ^.", "Look who was %: @!", "@ and I met %.", "I passed @ %.", "^? That's where @ was!" },
				{ "I saw @ heading for #!", "@ was on the way to #.", "@ went off to #.", "@ was running towards #!", "@ looked busy, and went to #.", "I passed @ on the way to #." },
				{ "@ is acting weird.", "I don't trust @.", "It's got to be @!", "Something's off about @.", "My nose says it's @.", "I've got my eye on @.", "@... yes, I think it's @.", "Nobody else looks as guilty as @." },
				{ "I SAW it! It's @!", "It's @! I was THERE!", "@ did it! With my own eyes!", "It was @! I saw everything!", "I was right there! @ did it!", "These eyes don't lie: it was @!" },
				{ "@ was with me.", "@ is fine, trust me.", "It can't be @.", "I can speak for @.", "Leave @ out of it, it wasn't them.", "If @ is a spy, I'll eat my shoes.", "@ didn't do it. I'd know!" },
				{ "@, where were you?", "And where was @?", "What about you, @?", "@? Where have you been?", "You're so quiet, @. Where were you?", "Your turn, @! Where were you?", "Let's hear it, @: where were you?" },
				{ "That's a LIE, @!", "Not true, @! I saw you!", "@ is lying!", "You're making that up, @!", "What a load of nonsense, @!", "Lies, @! All lies!" },
				{ "@ is right! I saw it, too!", "It's true! Listen to @!", "@ isn't lying. I was there!", "What @ says is true!", "I can confirm that. @ is right!", "Same here! I saw what @ saw!" },
				{ "It wasn't me!", "Me?! Never!", "You've got the wrong one!", "No! Wasn't me!", "Wrong! Try again!", "I had nothing to do with it!", "Not guilty!" },
				{ "I was with @, %.", "@ and I were %.", "Ask @! We were % together.", "Together with @, %.", "@ can tell you: we were %.", "Me and @, side by side, %.", "Not alone: @ was % as well." },
				{ "I was all alone %.", "Nobody was with me. I was %.", "On my own, %.", "^, and nobody else was there.", "Just me and the echo, %.", "Quiet place. I was alone %.", "I had it all to myself: I was %." },
				{ "I was doing my job %.", "Working! ^.", "I had work to do %.", "I was busy with a job %.", "Somebody has to do the work! ^!", "I was hard at work %.", "My list is long. I was working %." },
				{ "I was only passing through #.", "I just went through #.", "Only for a moment! On my way through #." },
				{ "There was nobody %.", "I looked around %. Nobody!", "^? Empty!" },
				{ "I didn't see anybody.", "Nobody. Not a soul.", "I was busy, I saw nobody.", "Not a single one of you.", "It was all quiet.", "Only my own shadow." },
				{ "@ was right next to the capsule!", "@ stood there, right beside it!", "I saw @ close to the capsule." },
				{ "@ came out of a vent %!", "@ was in the VENTS! ^!", "Who climbs through vents? @ does! ^!" },
				{ "I saw @ working %.", "@ was busy %. A real job!", "@ did a job %, I was there." },
				{ "@ was following me.", "@ was after me all the time!", "Why does @ keep following me?" },
				{ "@ found it awfully fast...", "Funny that @ was there first.", "And who found it? @. Again." },
				{ "I think so, too: @!", "Yes, @! I agree.", "@, exactly.", "Same here. It's @.", "That's what I'm thinking: @!", "@. No doubt about it.", "You took the words out of my mouth: @!", "Count me in: it's @." },
				{ "@ said something else before!", "First this, then that. Right, @?", "Make up your mind, @!" },
				{ "Let's vote for @!", "@ has to go.", "Everyone, vote for @!", "I'm voting for @.", "My vote goes to @.", "Out with @!", "@. Let's get this over with." },
				{ "@, who was with you?", "Anyone with you, @?", "Who can confirm that, @?", "@, did anybody see you there?", "Alone, @? Or was somebody with you?", "Has anyone seen @ there?" },
				{ "@, have you seen anyone?", "What did you see, @?", "@, who was around?", "@, did you meet anybody?", "Anybody around you, @?", "Think, @! Who did you see?" },
				{ "@, how do you know?", "Why do you say that, @?", "Any proof, @?" },
				{ "That's right. So what?", "Yes, that was me. And?", "True. Is that forbidden?" },
				{ "Just a feeling.", "I can't prove it.", "Call it instinct." },
				{ "I don't remember.", "No idea!", "Hmm... I don't know.", "Err... let me think...", "Good question...", "My mind's blank!", "Uh... can I pass?" },
				{ "Sorry, I mixed that up.", "Wait, no. I was wrong.", "Forget what I said before!" },
				{ "Thank you, @!", "See? @ knows it.", "At least @ believes me.", "Finally! @ gets it!", "@, you're a true friend!", "Phew! Thanks, @!" },
				{ "@ broke something %!", "I saw @ at the machines, %! Sparks everywhere!", "That was no work @ did %!", "@ is the one who breaks things! ^, I saw it!" },
				{ "@, what were you doing %?", "What was that %, @?", "@, those sparks % ... what was that?" },
				{ "I've never seen @ work.", "Does @ ever do a job?", "@ just walks around all day." },
				{ "@ is ALWAYS %. Every time!", "%, again, @? Really?", "Funny. @ always says that: %." },
				{ "Who was %?", "Was anybody %?", "Has anyone seen somebody %?" },
				{ "Where was everybody?", "One after another: where were you?", "Everyone, where were you?" },
				{ "Please, you've got to believe me!", "I'm one of you, I swear!", "You can trust me. Really!" },
				{ "If it isn't @, throw me out next!", "I'd bet all my rings that it's @!", "It's @, or I'll eat my shoes!" },
				{ "I'm not so sure that it's @.", "@? I don't think so.", "Wait. What if it isn't @?" },
				{ "@, let's stay together!", "@, stick with me!", "@, we'll go together from here on." },
				{ "Nobody walks around alone!", "Let's all stay in pairs!", "Always two of us together, OK?" },
				{ "Keep an eye on @!", "Somebody should follow @.", "Don't let @ out of your sight!" },
				{ "Let's think about it calmly.", "One at a time, please!", "Don't panic!", "No shouting, please." },
				{ "My rings are on the ghost of Sandopolis.", "Can we eat first?", "I blame the Flickies.", "Is it too late to get off?", "Whoever it was: nice shoes!" },
				{ "Let's skip this one.", "We don't know enough.", "I'd rather wait." },
				{ "Last time, @ got the wrong one thrown out!", "@ was SO sure last time. And wrong!", "Don't listen to @! Remember last time?", "Innocent, and gone! Thanks to @." },
				{ "With me, @? I never saw you!", "@, you were NOT with me!", "Me? With @? Since when?", "That's news to me, @!", "@, I was there, and you weren't!", "Not with me, @. Nice try!" },
				{ "@? I saw you %!", "Funny, @. I saw you %.", "But you were %, @!", "Then who was that %, @? Your twin?" },
				{ "It can't be @, we were together!", "@ was with me the whole time!", "No way. I had @ next to me all the time." },
				{ "That can't be. @ was %!", "@? But I saw them %!", "No, no. @ was %." },
				{ "@, before that it was %!", "Wait, @. Didn't you say % before?", "First %, and now somewhere else, @?" },
				{ "And what about me, @? I was %!", "I was % too, @. Didn't you see me?", "Nobody? I waved at you %, @!" },
				{ "There's no vent %, @!", "A vent %? There isn't one, @." },
				{ "I came from #.", "I'd just been %.", "From #, why?" },
				{ "I was on the way to #.", "I had to go to #.", "To #. There's still work to do!" },
				{ "I had this to do %: *.", "My job %: *. Done!", "^. *. You're welcome!", "^? I did this there: *.", "One job less: *, %.", "*. That was my job %." },
				{ "I haven't done a single job yet...", "Work? I was just about to start!", "Nothing yet. I got lost." },
				{ "@ was % just before the alarm!", "Right before the alarm, I saw @ %.", "A moment before that, @ was %!" },
				{ "I trust @.", "@ seems fine to me.", "@. If I had to pick one." },
				{ "No idea. You all look so innocent.", "I really don't know yet.", "If I only knew!", "Ask me again next time.", "It could be anybody.", "I've been wondering, too.", "Don't look at me, I have no clue.", "Give me a minute. Or ten." },
				{ "Sure, @. You're fine.", "Yes, @. We're good.", "@, I'd lend you my rings." },
				{ "You, @? Not really.", "Trust you, @? Ha!", "@... let me think. No." },
				{ "I'm the *!", "If you must know: *.", "*, that's me." },
				{ "Nothing special, I'm just one of the crew.", "No special role. I do my jobs.", "Just a normal passenger!", "Me? Just the usual jobs.", "I'm nobody special, promise.", "No secret powers here!" },
				{ "I had a tracker on @: %!", "My tracker says that @ was %.", "Tracked @ the whole time. Last stop: #." },
				{ "My scanner says somebody's gone!", "Bad news from my scanner!", "My scanner went off. We've lost someone!" },
				{ "@, where were you going?", "Where did you want to go, @?", "And where to, @?" },
				{ "@, which job did you do?", "What have you done so far, @?", "Any work done, @?", "@, what were you working on?", "Tell us about your jobs, @!", "So, @, what did you get done?" },
				{ "@, whom do you trust?", "Is there anyone you trust, @?" },
				{ "@, who do you think it is?", "Any idea who it is, @?", "What do you think, @?" },
				{ "@, do you trust me?", "Are we good, @?", "Do you believe me, @?" },
				{ "@, what's your role?", "Do you have a special role, @?", "What are you here for, @?", "What can you do, @?", "@, are you anything special?", "Tell us your role, @!" },
				{ "Who are we voting for?", "So, who are we voting out?", "Whom do we vote for?" },
				{ "Does anybody have proof?", "Has anyone really SEEN something?", "Any proof? Anyone?" },
				{ "Should we skip this one?", "Do we skip?", "Skip? Or is somebody sure?" },
				{ "Who has a special role?", "What are your roles?", "Tell us your roles, everyone!" },
				{ "No proof, sorry.", "I haven't seen anything for sure.", "Proof? I wish I had some." },
				{ "I have PROOF: it's @!", "Yes! I can prove it was @!", "Proof? I've got some. It's @!" },
				{ "Who saw @ last?", "Where was @ before that?", "Did anyone see @ before it happened?", "When did you last see @?", "Poor @! Who was with them?", "Does anybody know where @ went?" },
				{ "I last saw @ %.", "@ was % when I walked by.", "@? A while ago, %.", "@ ran past me %.", "Wasn't @ %?", "The last time I saw @? ^.", "^, that's where @ was." },
				{ "I haven't seen @ at all.", "@? No, not since the last time.", "Sorry, I never met @ this time.", "@? Hm... no.", "I didn't meet @.", "@ wasn't where I was." },
				{ "Are you the spy, @?", "@, be honest: is it you?", "It's you, @, isn't it?" },
				{ "@, did you see me?", "You saw me, @, didn't you?", "@, can you say where I was?" },
				{ "Yes, @, you were %.", "I saw you %, @. That's true.", "@ was %, I can confirm that." },
				{ "No, I didn't see you, @.", "You, @? Not that I remember.", "Sorry, @. I don't know where you were." },
				{ "It was Robotnik! He's behind you!", "Robotnik! Right behind you!", "I smell eggs. Robotnik is here!", "What if it's Robotnik himself?", "Did anybody else hear that laugh?" },
				{ "Ho ho ho! I mean... how funny!", "That pesky hedgehog! Er, I mean... our dear friend.", "Of course not! I've got an IQ of 300. Um, 30.", "My beautiful ship! I mean... our ship.", "Snooping as usual, I see!" },
				{ "I couldn't see a thing, it was too dark!", "In that darkness? Anybody could've done it!", "It was pitch-black! What should I have seen?" },
				{ "I was on my way to fix it!", "Somebody had to repair it, so I ran there.", "The alarm went off, so I went to help!" },
				{ "I got lost. This place is huge!", "Honestly? I took the wrong spring.", "All these rooms look the same to me!", "I was looking for the bathroom, OK?" },
				{ "I ran away! Somebody was after me!", "Somebody followed me, so I ran.", "I heard something creepy and ran off." },
				{ "That's just a coincidence!", "Wrong place, wrong time. That's all.", "Pure bad luck, I swear!" },
				{ "Come along and watch me work!", "Follow me around if you like. You'll see!", "Stay with me next time, then you'll know." },
				{ "If it was me, @, you'd be in a capsule by now!", "@, we were alone, and you're still here!", "I had every chance to get @. And did I?" },
				{ "@ wants to frame me!", "@ just wants to get rid of me!", "Why does @ want me out so badly?", "Ask yourselves why it's always @ who blames me!" },
				{ "@ was much too far away!", "It can't be @, that's way too far!", "@? On the other side of the place?" },
				{ "OK, @, that makes sense.", "Fine, @. I believe you.", "Good point, @." },
				{ "That makes no sense, @.", "Hm. That sounds odd, @.", "@, that doesn't add up." },
				{ "@ hasn't said a word yet!", "Why is @ so quiet?", "And @? Not a single word!" },
				{ "@ is covering for somebody!", "Why does @ protect them?", "@ and somebody else are in it together!" },
				{ "Let @ explain it first!", "Wait! What does @ say?", "Give @ a chance to talk!" },
				{ "Last chance, @: the truth!", "@, out with it! What did you do?", "Tell us everything, @. Now!" },
				{ "Let's all meet %!", "Everybody goes to # afterwards!", "Meet me %, all of you!", "We're safe if we're all %." },
				{ "Let's finish the jobs! Then we've won.", "Less talking, more working!", "Back to work, and stay in sight!" },
				{ "Self report! It was @!", "@ did it, and then reported it. Self report!", "That's a self report if I've ever seen one, @!", "Nobody else was there. Self report, @!" },
				{ "Why would I report my own capsule?", "If it was me, I'd have run away!", "I report it, and that's the thanks I get?", "A self report? I was just the first one there!" },
				{ "@ only found it. That's helpful!", "A spy would've run away. @ is fine.", "Somebody had to find it, and it was @. So what?" },
				{ "The vitals say that somebody's gone!", "I looked at the vitals. We've lost someone!", "Check the vitals! One of us is missing!" },
				{ "You've got it ALL WRONG!", "HOLD IT! You've got it all WRONG!", "NO! That's not how it was AT ALL!", "STOP! You're making a HUGE mistake!", "No, no, NO! It was completely different!", "Wait! You're about to vote for the wrong one!" },
				{ "LISTEN! I was % with @! Ask them!", "@ can PROVE it! We were %!", "My alibi is @! % the WHOLE time!" },
				{ "I was %, doing THIS: *! Go and look!", "% there's a job I've DONE: *!", "Here's what I did %: *. THAT'S my proof!" },
				{ "TAKE THAT! I saw EVERYTHING, @!", "It was YOU, @, and I can PROVE it!", "I was THERE, @! There's NO way out!", "Give it UP, @! I saw you DO it!" },
				{ "THE VENTS, @! You came out of one %!", "EXPLAIN THIS, @: the vent %!", "@ climbed out of a VENT %! I SAW it!" },
				{ "I was doing a job %! Again!", "There's always a job for me %!", "Somebody has to do the jobs %!" },
				{ "I always pass through #! It's on the way!", "#? I only pass through it!", "Everything's on the other side of #!" },
				{ "I like it %! Is that a crime?", "#'s just my favorite place!", "It's nice and quiet %, OK?" },
				{ "And how would YOU know that, @?", "Then you're always there, too, @!", "Are you counting, @? Creepy!" },
				{ "Oh yeah? WHICH job, @?", "Which one, then, @?", "What kind of job, @? Tell us!" },
				{ "Nobody saw you do it, @!", "And who can confirm that, @? Nobody!", "Funny, @. Nobody saw you there." },
				{ "That's what a spy would say, @!", "Of COURSE you'd say that, @!", "Everybody says that, @!", "Very convincing, @. NOT!", "Sounds rehearsed, @!", "How convenient, @!", "I've heard better ones, @!" },
				{ "Excuses, @! Nothing but excuses!", "Did you just make that up, @?", "That's a bad excuse, @!", "Next you'll blame the Flickies, @!" },
				{ "Prove it, @!", "Can you prove that, @?", "Big words, @! Where's the proof?", "Says who, @?", "Show me, @!", "That's quite a story, @. Got any proof?", "And I should believe that, @?" },
				{ "Then why accuse me, @?!", "You can't prove it, and still you blame me, @?!", "So you just made it up, @?!", "Then keep my name out of it, @!" },
				{ "No proof, no vote!", "Without any proof, that's just talk!", "Come back when you've got proof!" },
				{ "I'm waiting for an apology, @!", "Say sorry, @!", "You owe me an apology, @!" },
				{ "I'm sticking with it, @!", "I know what I know, @!", "You won't change my mind, @!", "I'm not taking that back, @!" },
				{ "Says you, @!", "Look who's talking, @!", "Right back at you, @!" },
				{ "So what?", "And? Is that forbidden?", "What about it?" },
				{ "Fair point, @.", "OK, @. That makes sense.", "Hm. You're right, @.", "Alright, @. You've got me there.", "Hm, that's true, @.", "Can't argue with that, @.", "Well... OK, @." },
				{ "I take it back, @.", "OK, @, maybe I was wrong.", "Forget what I said, @." },
				{ "Whatever, @. Let's drop it.", "We're going in circles, @.", "Enough of this, @. Next!", "Fine, @. Let the others decide." },
				{ "Leave @ alone!", "Hey! What has @ ever done to you?", "Pick on somebody else! Not @!", "Stop it! @ is one of us!" },
				{ "Why do you protect them, @?", "Are you two in this together, @?", "Who asked YOU, @?", "And why do you care, @?" },
				{ "Because that's not fair, @!", "Because somebody has to, @!", "Because I believe them, @!" },
				{ "Stop fighting, you two!", "Enough! Both of you!", "Get a room, you two! No, not THAT vent!" },
				{ "I'm staying out of this.", "Not my fight.", "I'll just watch. Got any popcorn?", "Leave me out of it.", "You two sort that out.", "I'm on nobody's side." },
				{ "Nice try, @! I know what I saw!", "Don't you turn this around, @!", "Good one, @. But I was THERE!", "That won't work, @!" },
				{ "It was YOU, @! That's why you blame me!", "You just want to blame me, @, because it was YOU!", "Look at @! Who's REALLY the spy here?" },
				{ "I saw @ % about * seconds before the alarm!", "@, %, * seconds before the alarm. I'm sure!", "^! * seconds before the alarm! That was you, @!", "* seconds before the alarm, @ was %! I remember it well!", "@ was % when it happened! * seconds before the alarm!" },
				{ "@ came out of the vent %, * seconds before the alarm!", "The vent %! * seconds before the alarm! Explain THAT, @!", "@ popped out of the floor %! * seconds before the alarm!" },
				{ "Ask @! They were %, too!", "I'm not the only one! @ was % and saw it!", "@ was there, %! Tell them, @!", "@ can confirm it! They were %!", "Don't take my word for it. Ask @, who was % as well!", "@, you were %! Say something!" },
				{ "I was % with &!", "&: we were all %!", "There were lots of us %: & and me!", "Ask them! & were % with me!" },
				{ "I was in the middle of a job %! *!", "The alarm came right in the middle of it! *, %!", "Half done, and then the alarm! *, %!", "I was just doing this %: *!", "I had just started! ^: *!", "Now I can start all over again! *, %!" },
				{ "I'm the DETECTIVE, and I examined @. It WAS @!", "My magnifying glass never lies: @ did it!", "All the clues lead to @! I checked them myself!", "Case closed! I examined @, and those are the fingerprints!" },
				{ "I'm the detective. I examined @: it wasn't @!", "The clues don't fit @. I checked!", "@ is clean. My magnifying glass says so!" },
				{ "YOU, a detective, @? But I'M the detective!", "There's only one detective here, @, and that's ME!", "Funny, @. Then who am I? I'm the REAL detective!" },
				{ "Which clues, @? There wasn't even a capsule!", "A detective without a case, @? Nobody's gone yet!", "What did you examine, @? The wallpaper?" },
				{ "Then check again, @! It wasn't me!", "Your magnifying glass is broken, @!", "Those clues are WRONG, @! Look again!", "Some detective you are, @!" },
				{ "@, you said you were $. But I saw you %!", "That doesn't add up, @! You told us $, but you were %!", "Exhibit A: @ says $. I say %!", "Funny, @: not $ at all, but %!" },
				{ "What's your proof, @?", "Proof, @? Then show it!", "Let's see that proof, @!", "And how can you prove that, @?", "What makes you so sure, @?", "Did you SEE it, @? Or are you guessing?", "Talk is cheap, @. Any proof?" },
				{ "Sorry, wrong room! I was %!", "No, wait, I meant %! They all look the same!", "I mixed up the rooms. It was %!" },
				{ "First I was $, and then %!", "Both are true! $ first, and % after that!", "$? That was before! At the end I was %!" },
				{ "It was an honest mistake, @! A spy would have a better story!", "Come on, @, everybody mixes things up!", "If I was lying, @, I'd be better at it!", "I got confused, @. It's a big place!" },
				{ "So which one is it now, @?", "First this, then that, @? Which one?", "Make up your mind, @! Where were you?" },
				{ "You've got the wrong one! @ helped us all day!", "It can't be @! Look at somebody else!", "Not @! You're making a big mistake!" },
				{ "Everybody against @? That's just what the spy wants!", "That's too easy. Somebody WANTS us to throw out @!", "Why is it only about @? The spy is laughing at us!" },
				{ "If it's @, throw ME out next!", "I promise it isn't @. If I'm wrong, vote for me!", "I'd bet my own capsule: it's not @!" },
				{ "That capsule was probably already there last round!", "@ has been gone for a while. That's an old capsule!", "Look at the dust on it! @ was locked up long ago!", "Who saw @ this round? Nobody! So that's an old one!" },
				{ "@ was chasing me %! They tried to get me!", "I had to run from @! ^! I was almost next!", "@ was right behind me %, all the way! That was no accident!", "Somebody was after me %, and it was @!", "Why did @ run after me %?", "@ followed me %, and not to say hello!" },
				{ "I was just going the same way, @!", "Chasing you? There's only one hallway, @!", "Same way, same time, @. That's all!" },
				{ "I wanted to stay with you, @! Together it's safer!", "I was protecting you, @!", "I followed you because I trust you, @!" },
				{ "No, @, YOU were chasing ME!", "It was the other way around, @!", "I ran from YOU, @, and you know it!" },
				{ "@ was defending ~, and ~ was a SPY!", "Remember who stood up for ~ the spy? It was @!", "@ told us to trust ~. A SPY!", "First ~, and now @? They were a team!" },
				{ "They fooled me, too, @!", "I trusted the wrong one, @. That's not a crime!", "How should I have known, @? You didn't, either!", "I feel terrible about it, @! I really believed them!" },
				{ "You WANT us to throw you out, @! Are you the JESTER?", "Nobody's that suspicious by accident, @. Jester!", "Nice try, @! That's a Jester's trick!", "Hmm... a real spy would hide it better, @. Jester?" },
				{ "Go on, vote for me! I dare you!", "Vote for me, then. You'll see what happens!", "Me? Throw me out, if you're so sure!", "Do it! Vote for me! Hahaha!" },
				{ "Don't vote for @! That's just what a JESTER wants!", "Careful, everyone! What if @ is the Jester?", "It's too obvious. I think @ is the Jester!", "If we throw out @ and it's the Jester, we ALL lose!" },
				{ "You stood right over the capsule, @!", "You were THIS close to it, @! Explain that!", "I saw you by the capsule, @! Right next to it!" },
				{ "Then why didn't you report it, @?", "You were there, @, and you said NOTHING!", "Anybody else would have called us, @! Why didn't you?" },
				{ "You just walked away from that capsule, @!", "A capsule, and you walk off, @?!", "You were in a hurry to get away from it, @!" },
				{ "What were you DOING there, @?", "That's no answer, @! What did you do by that capsule?", "Once more, @: why were you there?" },
				{ "Nobody else was there, @! It HAS to be you!", "Only you were near it, @! Who else could it be?", "There was you, @, and there was the capsule. That's it!" },
				{ "You were in the ROOM, @! Where it happened!", "You were there, @! In the same room!", "I saw you in that very room, @!" },
				{ "The capsule was still warm, @! And who was there? You!", "It had JUST happened, and you were right there, @!", "It was brand new, @! Nobody had time to run. Except you!" },
				{ "That was FAST! It has to be somebody who was close. Like @!", "Seconds, not more! And who was right there? @!", "Nobody's THAT quick, except if they were already there. @!" },
				{ "@ was the last one I saw with ~!", "~ was with @, and then ~ was gone!", "Who was with ~ at the end? @!" },
				{ "The lights go out, and @ is right there? Sure!", "@ was close by in the dark! That's no accident!", "Somebody used the darkness. And @ was near!" },
				{ "Everybody helped with the repairs. Where was @?", "I was there to fix it, and @ wasn't!", "@ didn't help us! Too busy with something else?", "@, where were you when we needed help?", "Alarm everywhere, and no @ to be seen!" },
				{ "@ left us, and right after that, somebody's gone!", "One moment @ was with us, and the next moment: this!", "Why did you run off, @? And then THIS happens!" },
				{ "I know where the others were. Only @ is left!", "Count them! It can't be anybody else than @!", "If it wasn't any of the others, it was @!" },
				{ "They were fine when I left!", "We said bye, and everything was all right!", "I left before anything happened!" },
				{ "It was fixed before I got there!", "I was on my way! You were faster!", "I was too far away to help!" },
				{ "I was just about to report it!", "I'd only just found it myself!", "Give me a second! I was going to call you all!" },
				{ "I didn't even see it!", "There was a capsule? I ran right past it!", "I had no idea! I would have said something!" },
				{ "I was running for help!", "I got scared, and ran! Wouldn't you?", "I went to get somebody! I didn't want to be next!" },
				{ "And YOU, @? You were there, too!", "Funny, @. How do you know? Because YOU were there!", "If I was close enough, @, so were you!" },
				{ "The spy must have left through the vent!", "Look at the vent! They were gone before I came!", "There's a vent right there! That's how they got away!" },
				{ "Maybe there was no spy. @ could be a failed SHERIFF!", "What if @ was the Sheriff, and picked the wrong one?", "Could be a failed Sheriff! Then nobody here did it!", "Think about it: a SHERIFF who's wrong gets locked up. Maybe @ was one!" },
				{ "A Sheriff? Nobody ever said they're the Sheriff!", "Oh, sure, a failed Sheriff. How convenient!", "That wasn't a Sheriff. That was a SPY!" },
				{ "It's one of you two! @ or ~!", "One of them is lying: @ or ~!", "Vote for @, and if it's wrong, it's ~!" },
				{ "You're BOTH spies, @ and ~! This is all an act!", "@ and ~ only pretend to fight! They're a TEAM!", "What if it's @ AND ~? Two spies, one show!" },
				{ "You just want to get back at ~, @!", "Is this about ~, @, or about your bad mood?", "@ has been after ~ all day! That's revenge, not proof!" },
				{ "Ooh, this is getting good!", "Fight! Fight! Fight!", "Don't stop now! I want to hear this!", "Somebody bring popcorn!" },
				{ "I saw @ on the cameras, %!", "The cameras showed @ %!", "I was watching, and @ was %!", "On the screen, %: @!", "The camera doesn't lie: @ was %!", "Smile, @! You were on camera %!" },
				{ "I saw it on the CAMERAS! @ did it, %!", "It's on camera, @! ^! I saw EVERYTHING!", "Smile, @! There's a camera %!", "I was watching from far away. It was @, %!" },
				{ "I was watching all of you, %!", "I had a look at everybody, %!", "I kept an eye on all of you, %!", "I had my eyes on you, %!", "I was looking around, %. Somebody has to!", "I know what you all did! I was watching, %!" },
				{ "That picture's awful! It could be anybody!", "On that tiny screen? That wasn't me!", "Clean the lens! That wasn't me!" },
				{ "You weren't even near the cameras, @!", "How did you see that, @? You weren't watching!", "@ was somewhere else, and not at any camera!" },
				{ "Has anybody watched the cameras?", "Who was at the cameras?", "Did anybody see it on a screen?", "Who had an eye on the screens?", "There are cameras! Did nobody look?", "Any pictures from the cameras?" },
				{ "That wasn't me! I wasn't even there!", "You must have seen somebody else!", "Somebody who looks like me, maybe. Not me!" },
				{ "I know what I saw, @!", "I've got good eyes, @!", "I saw it, @, and I won't forget it!" },
				{ "If you throw me out, you'll see that I was right!", "You'll regret this! I'm no spy!", "Go ahead, and the spies win!" },
				{ "Good idea, @!", "I'm in, @!", "Yes, @! Let's do that!" },
				{ "No way, @!", "Bad idea, @!", "I'd rather not, @." },
				{ "Good to know, @! We need you!", "Be careful, @! They'll come for you now!", "Not so loud, @! The spies can hear you!" },
				{ "You, @? Really? I don't buy it!", "Anybody can say that, @!", "Funny, @. I haven't seen any of that!" },
				{ "But that's MY role, @!", "There's only one of those, @, and that's ME!", "Wrong, @! That's what I am!" },
				{ "Nobody got locked up %!", "^? But nobody's missing there!", "The capsule wasn't even %!" },
				{ "I was just being bold!", "It was worth a try!", "I wanted to see what happens!", "Somebody had to say SOMETHING!" },
				{ "Sorry, @! I mixed you up with somebody!", "My mistake, @! That was somebody else!", "Oops. It wasn't you, @. Sorry!" },
				{ "I thought it was @, but that might have been a MORPHLING!", "It LOOKED like @. But what if it was a Morphling?", "Sorry, @! A Morphling must have fooled me!" },
				{ "That wasn't me, that was a MORPHLING!", "Somebody turned into me! I swear!", "A Morphling stole my looks!", "You saw a fake! I'm the real one!", "You saw an ILLUSION! I wasn't even there!" },
				{ "A Morphling? How convenient, @!", "Oh sure, @, it's ALWAYS a Morphling!", "And who says YOU aren't the Morphling, @?" },
				{ "Could be, @! Never trust your eyes!", "True, @. Morphlings can look like anybody!", "Hm, @. That would explain a lot!", "What if that wasn't @ at all?", "Somebody who looks like @? That's possible!", "Oh! So who was it REALLY, @?", "I didn't think of that, @. A Morphling!", "Or somebody makes us see things, @!" },
				{ "The doors % weren't even shut, @!", "Locked in, @? Those doors were OPEN!", "@, nobody shut any doors %!" },
				{ "Just wait, I'll show you next round!", "Stay close to me next time, and you'll see it!", "You'll see it soon enough!" },
				{ "There were TWO of @! One must be a Morphling!", "I saw @ twice, in two places!", "@ can't be in two rooms at once! That's a MORPHLING!", "One @ here, one @ there! Which one's real?", "Since when does @ have a twin?", "I counted: that makes TWO of @!" },
				{ "Has anybody seen the same one TWICE?", "Is there a Morphling among us?", "Was anybody in two places at once?", "Did anybody see double today?", "Could one of you be a fake?", "Is everybody really who they look like?" },
				{ "I was LOCKED IN %! Somebody shut the doors!", "The doors shut on me %! I couldn't get out!", "Me? I was stuck %, behind shut doors!", "I knocked and knocked! The doors were shut %!", "Somebody locked me in %! Very funny!", "I couldn't get out! All doors were shut %!" },
				{ "Yes!", "Yes, @!", "Yep!" },
				{ "No!", "No, @!", "Nope!" },
				{ "I'm HARD CLEARING @! It can't be them!", "@ is 100% clear! I'd bet all my rings!", "It can NEVER be @! Clear them!" },
				{ "You only spared me so I'd trust you, @!", "@ let me live to look innocent!", "Being nice to me won't fool me, @!" },
				{ "You're helping the spies, @! Without knowing it!", "@, you're like one more spy for them!", "With friends like @, who needs spies?" },
				{ "You were FAKING that job, @!", "@ just stood there! The work never moved!", "Nice acting, @! But that job wasn't done!" },
				{ "Why so nervous, @?", "You're sweating, @!", "@ sounds awfully nervous!" },
				{ "We can't skip now! They'd WIN!", "Don't skip! It's now or never!", "If we skip this one, it's over!" },
				{ "I'm the SHERIFF! I ARRESTED @!", "That was me! @ was a spy, so I arrested them!", "@ is under ARREST! Sheriff's orders!" },
				{ "Claiming *, =. Can anyone disprove this?", "=, claiming *! Does anybody say otherwise?", "I claim *! If that's a lie, speak up now!" },
				{ "First $, then %, @? The VENT!", "$, and suddenly %? VENT, @!", "Look at the map, @! $, then %: a VENT!" },
				{ "I was % myself, @! And I didn't see YOU!", "Funny, @. I was %, and you weren't!", "^? I was there, @. You WEREN'T!" },
				{ "I was % the WHOLE time, @! You were NOT!", "HARD evidence: I was %, and @ wasn't!", "I was right there %! NO sign of you, @!" },
				{ "That's no vent, I'm just FAST! Have you forgotten who we are?", "There's a quick way! It's not a vent!", "Ever heard of spin dashing? That's how!" },
				{ "I'm the ENGINEER! I'm ALLOWED to use the vents!", "Of course I was in the vent! I'm the Engineer!", "Engineers fix the vents from the INSIDE!" },
				{ "But I was there! In the corner! You ran right past me!", "I was in there! You just didn't look!", "I was behind the pillar, doing my job!" },
				{ "I came in when you'd left, @!", "You must have just missed me, @!", "Then you left too early, @!" },
				{ "The WORK bar went up when I did it! Look at it!", "Then who moved the bar? A ghost? That was ME!", "The bar doesn't lie! I did that job!" },
				{ "I've done * already! Would a spy do that?", "* done, and you think I'm the spy?", "I've done *! What have YOU done?" },
				{ "Would a spy be THAT dumb, @?", "Right in front of everybody? Come on, @!", "If I was the spy, @, I'd be better at it!" },
				{ "That's what the LAST spy said, @!", "The last one sounded just like that, @!", "Heard that before, @! From a SPY!" },
				{ "Why is it always ME, @?", "You said that last time, too, @!", "Not this again, @!" },
				{ "OK, you got me! But @ is a spy, too!", "Fine, it was me! And @ helped me!", "If I go, @ comes with me! We're BOTH spies!" },
				{ "Nobody's that obvious! It's a trick!", "That's just what they WANT us to think!", "That would be a 1000 IQ move!" },
				{ "*" },
				{ "*" },
				{ "Wait! @ was %, but ALSO $? That doesn't add up!", "@ %, and @ $? Nobody's that fast! MORPHLING!", "Hold on! @ can't be % AND $! One's a FAKE!", "First @ was %, now $? Make up your minds!", "If @ was %, who was that $?" },
				{ "I was %, but somebody saw me $? That can't both be ME!", "Me, % AND $ at once? That's a MORPHLING!", "Think about it! I was %. Who was that $?!" },
				{ "@ was innocent! They TOLD us it was a Morphling!", "We should have listened to @! There IS a Morphling!", "@ said it wasn't them! So who did we really see?" },
				{ "I examined the capsule! It happened * seconds before the alarm!", "DETECTIVE here! That capsule was only * seconds old!", "My magnifying glass says: * seconds before the alarm!" },
				{ "DETECTIVE here! The tracks at the capsule lead to #!", "I followed the footprints! They went to #!", "Whoever did it ran to #! The tracks are clear!" },
				{ "DETECTIVE here! The scratches say they left by VENT!", "The tracks end at a vent! That's how they got away!", "I found clues: the spy took the VENT!" },
				{ "Check the log! I was at work % * seconds before the alarm!", "Nobody saw me? The MACHINE did, %, * seconds before the alarm!", "The log says it: * seconds before the alarm, I was %!" },
				{ "I've checked the log, @! There's NOTHING in it!", "The log's EMPTY, @! You never worked there!", "That machine has never heard of you, @!" },
				{ "That @ % wasn't real! It was an ILLUSION!", "I looked closely! @ % was only an ILLUSION!", "Don't blame @! What we saw % was made of thin air!", "There's an ILLUSIONER! The @ I saw % just went POOF!", "@ %? I could see right through that one!" }
			};
			static const char* const TO_WAWARIO[NUM_WAWARIO_TALKS] =
			{
				"Get OUT of here, Wawario!", "Wawario is right!", "What do YOU think, Wawario?", "Nobody asked you, Wawario!", "Who let Wawario in?!", "HE's the spy! It's Wawario!",
				"Where were you, Wawario?", "Please stop talking, Wawario!", "Nice cap, Wawario!", "Want some garlic, Wawario?", "What's two plus two, Wawario?", "Was that YOU, Wawario?! It stinks!",
				"Take that cap off, Wawario!", "How can you SEE anything, Wawario?", "You have no EYES, Wawario!", "Then who am I, Wawario?!", "Is the cap wearing YOU, Wawario?",			// About the cap
				"Is that SOUP in your shoe, Wawario?", "Soup goes in a BOWL, Wawario!", "Shoes aren't bowls, Wawario!", "...what flavor, Wawario?", "Give me a spoon, Wawario!",			// About soup
				"Give my shoe back, Wawario!", "That's not how shoes work, Wawario!", "You only have TWO feet, Wawario!", "It doesn't even FIT you, Wawario!", "Keep it! Take BOTH, Wawario!",			// About a stolen shoe
				"Are you even the REAL Wawario?", "Prove you're Wawario, Wawario!", "That's a picture of a ham, Wawario!", "So the HAM is Wawario, Wawario?", "I'm voting for the ham, Wawario!",			// About the real one
				"Can you even COUNT, Wawario?", "LUNCH isn't a number, Wawario!", "...that's ALMOST right, Wawario.", "So, lunch PLUS lunch, Wawario?", "You've SOLVED math, Wawario!",			// About numbers
				"That's MY chair, Wawario!", "You BROKE it, Wawario!", "Chairs need LEGS, Wawario!", "Is my chair a SNAKE now, Wawario?", "I'm scared of my chair, Wawario!",			// About a chair
				"Who are you TALKING to, Wawario?", "That's a LAMP, Wawario!", "You can't MARRY a lamp, Wawario!", "Just turn her off, Wawario!", "I'm sorry, Mrs. Wawario!",			// About a lamp
				"Where are you FROM, Wawario?", "Nobody's born in a fridge, Wawario!", "Your family is YOGURT, Wawario?", "How IS your brother, Wawario?", "Say hi to the yogurt, Wawario!",			// About his family
				"You owe me RINGS, Wawario!", "Just ONE ring, Wawario!", "That's an ONION, Wawario!", "I don't WANT an onion, Wawario!", "Now I owe YOU onions, Wawario?!",			// About rings
				"Why are you YELLING, Wawario?", "Use your INDOOR voice, Wawario!", "whisper, wawario... like this...", "WHY AM I YELLING NOW, WAWARIO?!", "I CAN'T STOP, WAWARIO! HELP!",			// About yelling
				"What happened to the DOOR, Wawario?", "You walked THROUGH it, Wawario!", "You could have KNOCKED, Wawario!", "Apologize to the door, Wawario!", "The door says it's OK, Wawario!",			// About a door
				"Then YOU find the spy, Wawario!", "A crate can't be a spy, Wawario!", "It's full of SOCKS, Wawario!", "It WAS very quiet, Wawario...", "Throw out the CRATE, Wawario!",			// About a crate
				"The sea is NOT a soup, Wawario!", "Soup is HOT, Wawario!", "People SWIM in the sea, Wawario!", "So what's the BEACH, Wawario?", "I've been SWIMMING in soup, Wawario?!",			// About the sea
				"What does that even MEAN, Wawario?", "That makes NO sense, Wawario!", "Did you really just say that, Wawario?", "Are you feeling OK, Wawario?", "I'm lost. Are YOU lost, Wawario?", "Is this a joke, Wawario?", "Say that again, Wawario? Slowly?", "You don't even work here, Wawario!",		// Confused
				"Don't lick that, Wawario!", "My head hurts, Wawario!", "I'm telling your mom, Wawario!", "You're getting DUMBER, Wawario!", "This is a MEETING, Wawario!", "Can we get another Wawario?", "Make it STOP! Wawario, stop!", "Fight me, Wawario! After lunch!",		// Annoyed
				"There's a SPY here, Wawario!", "PLEASE, Wawario! The SPY!", "I forgot who's gone, Wawario...", "I give up. You win, Wawario.", "I was smart before this, Wawario!", "Wait. Wawario has a POINT!", "I can hear COLORS, Wawario!", "Just let us VOTE, Wawario!",		// Desperate
				"WAWA!", "WAWA? WAWAWA!", "ALL HAIL KING WAWARIO!", "Wawario, I AM the sandwich!", "MY name is Wawario now!", "WAAAAAAAAAAAAAAA!", "Who AM I, Wawario?!", "Marry my crate, Wawario!"		// And that was it
			};
			static const char* const TOGETHER[2][NUM_VARIANTS] =
			{
				{ "~ and I were %, @! We didn't see YOU!", "@, I was % with ~. You weren't there!", "Ask ~, @! We were %, and you weren't!" },
				{ "~ and I were BOTH %! @ was NOT!", "HARD evidence: ~ and I were %, and @ wasn't!", "Two of us were %, @! ~ and me! Not YOU!" }
			};
			const bool isTogether = ((line.mSay == Say::NOTINTHERE || line.mSay == Say::HARDROOM) && line.mExtra >= 0);
			const char* const direct = line.mIsDirect ? getDirectText(line) : nullptr;
			const int numVariants = countVariants(TEXTS[(int)line.mSay]);
			if (nullptr != outWording)
			{
				*outWording = (isTogether || nullptr != direct) ? (line.mVariant % 3) : (line.mVariant % numVariants);
				return std::string();
			}
			const std::string source = isTogether ? TOGETHER[(line.mSay == Say::HARDROOM) ? 1 : 0][line.mVariant % 3] : (nullptr != direct) ? direct : TEXTS[(int)line.mSay][line.mVariant % numVariants];
			std::string text;
			if (line.mSay == Say::WITHALL && (line.mCompany & Line::EVERYBODY) != 0)
				return "We were all " + getPlaceText(line.mPlace, true) + "!";
			for (const char ch : source)
			{
				if (ch == '@')
					text += (line.mWho >= 0) ? names[line.mWho] : std::string("...");
				else if (ch == '=')
					text += (line.mFrom >= 0) ? names[line.mFrom] : std::string("...");
				else if (ch == '~')
					text += (line.mExtra >= 0 && line.mExtra < MAX_PLAYERS) ? names[line.mExtra] : std::string("...");
				else if (ch == '#')
					text += getPlaceText(line.mPlace, false);
				else if (ch == '*')
				{
					if (line.mSay == Say::OPINION)
						text += wawaraps::getOpinion(line.mExtra);
					else if (line.mSay == Say::WAWARIO)
						text += TO_WAWARIO[std::max((int)line.mExtra, 0) % NUM_WAWARIO_TALKS];
					else if (line.mSay == Say::JOBSDONE)
						text += (line.mExtra == 1) ? std::string("a job") : (std::to_string(std::max((int)line.mExtra, 2)) + " jobs");
					else if (line.mSay == Say::MYROLE || line.mSay == Say::CLAIM)
						text += getRoleName((Role)std::max((int)line.mExtra, 0));
					else if (line.mSay == Say::DETAILSAW || line.mSay == Say::DETAILVENT || line.mSay == Say::CLUEAGE || line.mSay == Say::LOGGED)
						text += std::to_string(std::max((int)line.mExtra, 5));
					else
						text += (line.mExtra >= 0) ? getMap().mStations[line.mExtra % getMap().mStations.mCount].mName : "...";
				}
				else if (ch == '&')
				{
					int left = 0;
					for (uint32_t bits = line.mCompany & ~Line::EVERYBODY; bits != 0; bits &= bits - 1)
						++left;
					const bool isLong = (left > 4);
					for (int k = 0, count = 0; k < MAX_PLAYERS && left > 0; ++k)
					{
						if (((line.mCompany >> k) & 1) == 0)
							continue;
						if (isLong && count == 3)
						{
							text += " and " + std::to_string(left) + " others";
							break;
						}
						--left;
						text += ((count++ == 0) ? "" : (left == 0) ? " and " : ", ") + names[k];
					}
				}
				else if (ch == '$' || ch == '%' || ch == '^')
				{
					// A new sentence?
					const bool isFirst = (ch == '^' || text.empty() || (text.length() >= 2 && text.back() == ' ' && (text[text.length() - 2] == '!' || text[text.length() - 2] == '?' || text[text.length() - 2] == '.')));
					text += getPlaceText((ch == '$') ? line.mExtra : line.mPlace, true, isFirst);
				}
				else
					text += ch;
			}
			const size_t dots = text.find("....");
			if (dots != std::string::npos)
				text.erase(dots, 1);
			return text;
		}


		int Game::getWawarioStep() const
		{
			const int count = (int)std::count_if(mLines.begin(), mLines.end(), [](const Line& line) { return line.mSay == Say::WAWARIO; });
			return (count < 2) ? count : std::min(count / 2 + 1, 4);
		}

		int Game::getNextArgument() const
		{
			// -1 if there's nothing left to say about it. As if there had been anything
			if (mArgument < 0)
				return -1;
			const int first = NUM_WAWARIO_FIRST + mArgument * ARGUMENT_LENGTH;
			int next = first;
			for (const Line& line : mLines)
			{
				if (line.mSay == Say::WAWARIO && line.mExtra >= next && line.mExtra < first + ARGUMENT_LENGTH)
					next = line.mExtra + 1;
			}
			return (next < first + ARGUMENT_LENGTH) ? next : -1;
		}

		std::vector<int> Game::getWawarioTalks() const
		{
			std::vector<int> talks;
			const uint32_t start = mLines.empty() ? 0 : (mLines[0].mTick / 7);
			if (mArgument >= 0)
			{
				if (getNextArgument() >= 0)
					talks.push_back(getNextArgument());
			}
			else
			{
				for (uint32_t k = 0; k < NUM_ARGUMENTS && talks.size() < 6; ++k)
				{
					const uint32_t argument = (start + k * 5) % NUM_ARGUMENTS;
					if ((mArguments >> argument & 1) == 0)
						talks.push_back(NUM_WAWARIO_FIRST + (int)argument * ARGUMENT_LENGTH);
				}
			}
			const int step = getWawarioStep();
			for (int k = 0; k < NUM_WAWARIO_REACTIONS && step > 0 && talks.size() < 9; ++k)
				talks.push_back(FIRST_REACTION + (step - 1) * NUM_WAWARIO_REACTIONS + k);
			for (uint32_t k = 0; talks.size() < 12; ++k)
				talks.push_back((int)((start + k * 5) % NUM_WAWARIO_FIRST));
			return talks;
		}

		uint32_t Game::random(uint32_t range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (range == 0) ? 0 : ((mRandom >> 3) % range);
		}

		void Game::addEvent(Event event, int who)
		{
			if (mEvents.size() < 64)
				mEvents.push_back({ event, who });
		}

		bool Game::takeEvent(EventInfo& outEvent)
		{
			if (mEvents.empty())
				return false;
			outEvent = mEvents.front();
			mEvents.erase(mEvents.begin());
			return true;
		}

		void Game::setPhase(Phase phase)
		{
			mPhase = phase;
			mPhaseTicks = 0;
		}

		void Game::start(const Setup& setup)
		{
			*this = Game();
			mSetup = setup;
			useMap(setup.mMap);
			mDarkTick = mBrokenTick = 0;
			mBrokenRoom = -1;
			mLightTicks = LIGHT_TICKS;
			mSetup.mPlayers = std::max(4, std::min(setup.mPlayers, MAX_PLAYERS));
			mSetup.mSpies = std::max(1, std::min(setup.mSpies, (mSetup.mPlayers - 1) / 3));
			mRandom = setup.mSeed * 2654435761u | 1;
			for (int k = 0; k < 8; ++k)
				random(2);
			const int count = mSetup.mPlayers;
			mPlayers.resize((size_t)count);
			mMinds.resize((size_t)count);

			// Who's there: the humans have chosen, the others are mixed
			const int humans = std::max(1, std::min(setup.mHumans, count));
			mSetup.mHumans = humans;
			std::vector<int> chosen(1, setup.mCharacter);
			for (int k = 1; k < humans; ++k)
				chosen.push_back(setup.mOthers[k]);
			std::vector<int> cast;
			for (int k = 0; k < MAX_PLAYERS; ++k)
			{
				if (std::find(chosen.begin(), chosen.end(), k) == chosen.end())
					cast.push_back(k);
			}
			for (size_t k = cast.size() - 1; k > 0; --k)
				std::swap(cast[k], cast[random((uint32_t)k + 1)]);
			for (int k = 0; k < count; ++k)
			{
				mPlayers[k].mCharacter = (uint8_t)((k < humans) ? chosen[k] : cast[k - humans]);
				mPlayers[k].mIsHuman = (k < humans && !setup.mAllBots);
			}

			int spies = mSetup.mSpies;
			const Role wanted = (humans == 1 && setup.mHasRoles) ? setup.mWanted : Role::NONE;
			const int part = (wanted == Role::NONE) ? setup.mRole : isSpyRole(wanted) ? 2 : 1;
			if (part == 2)
			{
				mPlayers[(humans > 1) ? random((uint32_t)humans) : 0].mIsSpy = true;
				--spies;
			}
			else if (setup.mRole == 3)
			{
				// Friends against the rest of the ship
				for (int left = humans; left > 0 && spies > 0; --left)
				{
					int pick = (int)random((uint32_t)left);
					for (int k = 0; k < humans; ++k)
					{
						if (mPlayers[k].mIsSpy || pick-- > 0)
							continue;
						mPlayers[k].mIsSpy = true;
						--spies;
						break;
					}
				}
			}
			while (spies > 0)
			{
				const int index = (int)random((uint32_t)count);
				if (mPlayers[index].mIsSpy || (index < humans && part == 1))
					continue;
				mPlayers[index].mIsSpy = true;
				--spies;
			}

			// That reader, and the others that nobody likes: either everybody has to go to one of them, or nobody has to
			std::vector<int> annoying;
			for (int i = 0; i < getMap().mStations.mCount; ++i)
			{
				if (isAnnoying(getMap().mStations[i].mWork))
					annoying.push_back(i);
			}
			int card = annoying.empty() ? -1 : annoying[random((uint32_t)annoying.size())];
			if (card >= 0 && random(10) >= 7)
				card = -2;
			for (int k = 0; k < count; ++k)
			{
				Player& player = mPlayers[k];
				player.mCooldown = FIRST_COOLDOWN + (player.mIsHuman ? 0 : (int)random(8 * TICKS));
				// Spies have a list, too, for pretending
				std::vector<int> stations;
				std::vector<int> terminals;
				for (int i = 0; i < getMap().mStations.mCount; ++i)
				{
					if (card != -2 || !isAnnoying(getMap().mStations[i].mWork))
						((getMap().mStations[i].mWork == Work::LOAD) ? terminals : stations).push_back(i);
				}
				// Something has to be fetched on one side of the place, and brought to the other
				const int errands = std::min((count >= 15) ? 3 : std::max(getNumJobs() / 3, 1), (int)terminals.size() / 2);
				for (int i = 0; i < errands; ++i)
				{
					Job job;
					job.mData = (int8_t)random((uint32_t)NUM_DATA);
					for (size_t n = 0; n < player.mJobs.size(); ++n)
					{
						if (player.mJobs[n].mData == job.mData)
						{
							job.mData = (int8_t)((job.mData + 1) % NUM_DATA);		// Something else
							n = (size_t)-1;
						}
					}
					const size_t pick = random((uint32_t)terminals.size());
					job.mStation = (int8_t)terminals[pick];
					terminals.erase(terminals.begin() + pick);
					const Station& from = getMap().mStations[job.mStation];
					size_t best = 0;
					int bestWay = -1;
					for (size_t n = 0; n < terminals.size(); ++n)
					{
						const Station& to = getMap().mStations[terminals[n]];
						const int way = std::abs(to.mX - from.mX) + std::abs(to.mRoom / getMap().mPerDeck - from.mRoom / getMap().mPerDeck) * 500 + (int)random(500);
						if (way <= bestWay)
							continue;
						best = n;
						bestWay = way;
					}
					job.mNext = (int8_t)terminals[best];
					terminals.erase(terminals.begin() + best);
					player.mJobs.push_back(job);
				}
				const int jobs = getNumJobs();
				if (card >= 0 && errands < jobs)
				{
					Job job;
					job.mStation = (int8_t)card;
					stations.erase(std::find(stations.begin(), stations.end(), card));
					player.mJobs.push_back(job);
				}
				while ((int)player.mJobs.size() < jobs)
				{
					const size_t pick = random((uint32_t)stations.size());
					Job job;
					job.mStation = (int8_t)stations[pick];
					stations.erase(stations.begin() + pick);
					player.mJobs.push_back(job);
				}
				for (int i = 0; i < count; ++i)
					mMinds[k].mSuspicion[i] = 0.25f + randomFloat() * 0.1f;
				mMinds[k].mPause = 15 + (int)random(100) + ((random(4) == 0) ? (int)random(150) : 0);
				// In a different mood each time
				Personality& traits = mMinds[k].mTraits;
				traits = PERSONALITIES[player.mCharacter];
				const auto vary = [&](float& value, float range, float highest)  { value = std::max(0.1f, std::min(value + (randomFloat() * 2.0f - 1.0f) * range, highest)); };
				vary(traits.mGullible, 0.20f, 1.0f);
				vary(traits.mTalkative, 0.15f, 1.0f);
				vary(traits.mBold, 0.22f, 1.0f);
				vary(traits.mEyes, 0.10f, 1.0f);
				vary(traits.mWork, 0.10f, 1.4f);
				chooseStyle(k);
			}
			while ((int)mTricks.size() < ((mSetup.mSpies == 1) ? 2 : 1) + mSetup.mSpies * ((getMap().getNumRooms() >= 20) ? (TRICKS_PER_SPY + 1) : TRICKS_PER_SPY) + ((getMap().getNumRooms() >= 30) ? 2 : 0))		// There's more time in the bigger places
			{
				Job trick;
				trick.mStation = (int8_t)random((uint32_t)getMap().mStations.mCount);
				bool isNew = true;
				for (const Job& other : mTricks)
					isNew = isNew && (getMap().mStations[other.mStation].mRoom != getMap().mStations[trick.mStation].mRoom);
				if (isNew)
					mTricks.push_back(trick);
			}
			mSabotagePause = SABOTAGE_PAUSE;

			// Sometimes, Robotnik doesn't leave it to his badniks. Nobody gets to know, not even the other spies
			{
				std::vector<int> spyList;
				for (int k = 0; k < count; ++k)
				{
					if (mPlayers[k].mIsSpy)
						spyList.push_back(k);
				}
				const int pick = spyList[random((uint32_t)spyList.size())];
				if (random(5) == 0 && !mPlayers[pick].mIsHuman)
					mRobotnik = pick;
			}
			if (mSetup.mHasRoles)
				giveRoles();
			for (int8_t& defended : mDefended)
				defended = -1;
			placeEveryone();
			if (mSetup.mWantsVisitor)
				mVisitTicks = 5 * TICKS;
			else if (random(8) == 0 || mSetup.mIsVisitDue)
				mVisitTicks = (15 + (int)random(45)) * TICKS;
			if (mSetup.mIsHunt)
				startHunt();
			setPhase(Phase::PLAYING);
			mWorkTick = mTick;
		}

		std::string Job::getName() const
		{
			const Station& station = getMap().mStations[mStation];
			return (mData < 0) ? std::string(station.mName) : ((mIsLoaded ? "Upload " : "Download ") + std::string(DATA[mData % NUM_DATA]));
		}

		std::string Game::getWorkName(int index, int station) const
		{
			if (station < 0 || station >= getMap().mStations.mCount)
				return std::string();
			for (const Job& job : mPlayers[index].mJobs)
			{
				if (job.mStation == station && !job.mDone)
					return job.getName();
			}
			return getMap().mStations[station].mName;
		}

		int Game::getTricksDone() const
		{
			int done = 0;
			for (const Job& trick : mTricks)
				done += trick.mDone ? 1 : 0;
			return done;
		}

		int Game::getTrick(int index) const
		{
			const Player& player = mPlayers[index];
			if (!player.mIsSpy || player.mIsOut)
				return -1;
			for (const Job& trick : mTricks)
			{
				const Station& station = getMap().mStations[trick.mStation];
				if (!trick.mDone && isAt(player, station))
					return trick.mStation;
			}
			return -1;
		}

		bool Game::isWatched(int spy) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != spy && !mPlayers[k].mIsOut && !isFriend(spy, k) && !isAbsorbed(k) && canSee(spy, k))
					return true;
			}
			return false;
		}

		void Game::finishTrick(int spy)
		{
			for (Job& trick : mTricks)
			{
				if (trick.mStation == mPlayers[spy].mStation)
					trick.mDone = true;
			}
			mPlayers[spy].mStation = -1;
			mPlayers[spy].mTampers = false;
			addEvent(Event::TRICK);

			// Something that was in order isn't anymore
			std::vector<Job*> jobs;
			for (Player& player : mPlayers)
			{
				for (Job& job : player.mJobs)
				{
					if (job.mDone && !player.mIsSpy && !isNeutralRole(player.mRole))
						jobs.push_back(&job);
				}
			}
			if (!jobs.empty())
				jobs[random((uint32_t)jobs.size())]->mDone = false;
			checkEnding();
		}

		void Game::placeEveryone()
		{
			mCornered = -1;
			for (uint32_t& tick : mShutTick)
				tick = 0;
			for (Player& player : mPlayers)
				player.mLockedRoom = player.mArrested = -1;
			int place = 0;
			int active = 0;
			for (const Player& player : mPlayers)
				active += player.mIsOut ? 0 : 1;
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				Player& player = mPlayers[k];
				player.mSpeedX = 0.0f;
				player.mSpeedY = 0.0f;
				player.mStation = -1;
				player.mRepairs = false;
				player.mTampers = false;
				player.mWorkTicks = 0;
				player.mVent = -1;
				player.mRide = -1;
				player.mRideTicks = 0;
				player.mActiveTicks = 0;
				player.mLooksLike = -1;
				player.mTracks = -1;
				player.mShieldTicks = 0;
				player.mSample = player.mSampleBefore = -1;
				player.mAlibiRoom = -1;
				player.mDazeTicks = 0;
				player.mHypnoTicks = 0;
				player.mHackTicks = 0;
				player.mStunTicks = player.mDizzyTicks = player.mStinkTicks = 0;
				player.mMarked = false;
				player.mChecks = false;
				player.mWatch = 0;
				player.mStillTicks = 0;
				player.mBaitTicks = 0;
				player.mOutTick = 0;			// Everybody knows about that by now
				Mind& mind = mMinds[k];
				mind.mPlan = Plan::IDLE;
				mind.mPlanTicks = 0;
				mind.mPause = 10 + (int)random(90) + ((random(3) == 0) ? (int)random(200) : 0);			// Not all of them at once
				std::fill(mind.mChased, mind.mChased + MAX_PLAYERS, 0);
				mind.mStuck = 0;
				mind.mLurks = false;
				mind.mKnowsFake = mind.mToldFake = 0;
				if (player.mIsOut)
					continue;
				// Around the table
				const int half = active / 2;
				const int chair = (active > 12) ? 22 : 26;
				const int offset = (place < half) ? -(half - place) * chair - 14 : (place - half) * chair + 40;
				player.mX = (float)(getMap().mButtonX - 13 + offset);
				player.mY = (float)getFloor(getMap().mHall / getMap().mPerDeck, player.mX);
				player.mOnGround = true;
				player.mRolling = false;
				player.mToRight = (offset < 0);
				++place;
			}
			offerStarts();
		}

		// ----- Where to start, idea by heccfluffin: as on a big airship, everybody comes aboard somewhere else -----

		void Game::offerStarts()
		{
			mStartTicks = 0;
			if (mSetup.mIsHunt || getStart(0) < 0 || !(mSetup.mChoosesStart || mSetup.mAllBots))
				return;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Player& player = mPlayers[k];
				if (player.mIsOut)
					continue;
				int8_t rooms[NUM_STARTS];
				for (int i = 0; i < NUM_STARTS; ++i)
					rooms[i] = (int8_t)getStart(i);
				for (int i = 0; i < 3; ++i)
				{
					std::swap(rooms[i], rooms[i + (int)random((uint32_t)(NUM_STARTS - i))]);
					player.mStarts[i] = rooms[i];
				}
				std::sort(player.mStarts, player.mStarts + 3, [](int a, int b)  { return a % getMap().mPerDeck < b % getMap().mPerDeck; });		// As they are on the map
				player.mStart = (int8_t)random(3);
				player.mStartMove = 0;
				player.mHasStart = !player.mIsHuman;
				placeAtStart(k);
				if (player.mIsHuman)
					mStartTicks = START_TICKS;
			}
		}

		void Game::placeAtStart(int index)
		{
			Player& player = mPlayers[index];
			const int room = player.mStarts[player.mStart];
			player.mX = (float)(room % getMap().mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2 + ((index * 7) % 9 - 4) * 15);
			player.mY = (float)getFloor(room / getMap().mPerDeck, player.mX);
			player.mToRight = (index & 1) != 0;
		}

		void Game::updateStarts(const Input* inputs)
		{
			bool all = true;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Player& player = mPlayers[k];
				if (player.mIsOut || !player.mIsHuman || player.mHasStart)
					continue;
				const Input& input = inputs[k];
				const int8_t move = (int8_t)((input.mMove > 0) ? 1 : (input.mMove < 0) ? -1 : 0);
				if (move != 0 && move != player.mStartMove)
				{
					player.mStart = (int8_t)((player.mStart + 3 + move) % 3);
					placeAtStart(k);
				}
				player.mStartMove = move;
				if ((input.mJump || input.mUse) && mStartTicks < START_TICKS - 20)
					player.mHasStart = true;
				else
					all = false;
			}
			mStartTicks = all ? std::min(mStartTicks - 1, 24) : (mStartTicks - 1);
			if (mStartTicks <= 0)
			{
				mStartTicks = 0;
				for (Player& player : mPlayers)
					player.mHasStart = true;
				mWorkTick = mTick;
				addEvent(Event::STARTED);
			}
		}

		int Game::countActive(bool spies) const
		{
			int count = 0;
			for (const Player& player : mPlayers)
				count += (!player.mIsOut && player.mIsSpy == spies) ? 1 : 0;
			return count;
		}

		int Game::getWorkPercent() const
		{
			int done = 0;
			int total = 0;
			for (const Player& player : mPlayers)
			{
				if (player.mIsSpy || isNeutralRole(player.mRole))
					continue;
				done += player.getJobsDone();
				total += (int)player.mJobs.size();
			}
			return (total == 0) ? 0 : (done * 100 / total);
		}

		int Game::getRepairPercent() const	{ return std::min(mRepair * 100 / REPAIR_TICKS, 100); }

		float Game::getVision(int index) const
		{
			const Player& player = mPlayers[index];
			if (player.mIsOut)
				return 9999.0f;
			return isHunter(index) ? VISION : (mSabotage == Sabotage::LIGHTS) ? VISION_DARK : (VISION_DARK + (VISION - VISION_DARK) * getLight(player.getDeck()));
		}

		float Game::getLight(int deck) const
		{
			if (getMap().mLevers.mCount == 0 || deck < getMap().mBrightDecks)
				return 1.0f;
			return std::min((float)mLightTicks / (float)(LIGHT_TICKS * 2 / 3), 1.0f);		// It stays bright for a while
		}

		bool Game::canSeePlace(int from, float x, int deck) const
		{
			const Player& player = mPlayers[from];
			if (player.mIsOut)
				return true;
			if (player.mWatch == 1)
			{
				const int there = getLookout().mCams[player.mCam];
				return deck == there / getMap().mPerDeck && isInside(there, x);
			}
			if (player.mWatch == 2)
				return std::fabs(x - player.mLookX) < (float)SCOPE_X && std::fabs((float)getFloor(deck, x) - 24.0f - player.mLookY) < (float)SCOPE_Y;
			const int room = player.getRoom();
			if (deck != room / getMap().mPerDeck || std::fabs(x - player.mX) > getVision(from))
				return false;
			if (isAbsorbed(from))
				return false;
			if (isInside(room, x))
				return true;
			// Through the doorway
			const int column = room % getMap().mPerDeck + (x > player.mX ? 1 : 0);
			const float wall = (float)(column * ROOM_WIDTH);
			return !isShut(deck, column) && !getMap().isWall(deck, column) && std::fabs(player.mX - wall) < DOORWAY;
		}

		bool Game::areCamsOn() const
		{
			return std::any_of(mPlayers.begin(), mPlayers.end(), [](const Player& player) { return player.mWatch == 1 && !player.mIsOut; });
		}

		int Game::getCamAt(int room)
		{
			for (int k = 0; k < NUM_CAMS; ++k)
			{
				if (getLookout().mCams[k] == room)
					return k;
			}
			return -1;
		}

		int Game::getVictimOf() const
		{
			if (const Capsule* reported = getReported())
				return reported->mWho;
			int last = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut && !mPlayers[k].mWasThrown && mPlayers[k].mOutTick != 0 && (last < 0 || mPlayers[k].mOutTick > mPlayers[last].mOutTick))
					last = k;
			}
			return last;
		}

		void Game::updateWatch(int index, const Input& input)
		{
			Player& player = mPlayers[index];
			Mind& mind = mMinds[index];
			mind.mWatched = mTick;
			if ((player.mWatch == 1 && mSabotage == Sabotage::COMMS) || (player.mIsHuman ? (input.mUse || input.mJump) : (--player.mWorkTicks <= 0 || mSabotage == Sabotage::ENGINE)))
			{
				player.mWatch = 0;
				mind.mPause = player.mIsHuman ? 0 : 20;
				return;
			}
			player.mCamPause = std::max(player.mCamPause - 1, 0);
			if (player.mWatch == 1)
			{
				// One step for each time it's pressed, or held for a while
				const int step = !player.mIsHuman ? ((player.mCamPause == 0) ? 1 : 0) : (input.mMove != 0 && player.mCamPause == 0) ? input.mMove : 0;
				if (step != 0)
				{
					player.mCam = (uint8_t)((player.mCam + NUM_CAMS + step) % NUM_CAMS);
					player.mCamPause = player.mIsHuman ? 24 : (90 + (int)random(110));
				}
				else if (player.mIsHuman && input.mMove == 0)
					player.mCamPause = 0;
				return;
			}
			float moveX = (float)input.mMove;
			float moveY = input.mUp ? -1.0f : input.mDown ? 1.0f : 0.0f;
			if (!player.mIsHuman)
			{
				// Slowly from room to room
				if (mind.mScopeGoal < 0 || !getMap().hasRoom(mind.mScopeGoal))
					mind.mScopeGoal = randomRoom();
				const float wayX = (float)(mind.mScopeGoal % getMap().mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2) - player.mLookX;
				const float wayY = (float)(getFloor(mind.mScopeGoal / getMap().mPerDeck) - 40) - player.mLookY;
				moveX = (wayX > 6.0f) ? 1.0f : (wayX < -6.0f) ? -1.0f : 0.0f;
				moveY = (wayY > 6.0f) ? 1.0f : (wayY < -6.0f) ? -1.0f : 0.0f;
				if (moveX == 0.0f && moveY == 0.0f && player.mCamPause == 0)
				{
					player.mCamPause = 60 + (int)random(80);
					mind.mScopeGoal = -1;
				}
			}
			player.mLookX = clampTo(player.mLookX + moveX * 5.0f, 100.0f, (float)getMap().getWidth() - 100.0f);
			player.mLookY = clampTo(player.mLookY + moveY * 3.5f, 60.0f, (float)getMap().getHeight() - 50.0f);
		}

		bool Game::canSee(int from, int to) const
		{
			if (mSetup.mIsHunt)
				return canSeeInHunt(from, to);
			const Player& other = mPlayers[to];
			if (from == to)
				return true;
			if (other.mVent >= 0)
				return false;
			if (mPlayers[from].mVent >= 0 && !(other.getRoom() == mPlayers[from].getRoom() && !other.mIsOut))
				return false;						// Through the slats, only what's right above them
			if (isInvisible(to) && !mPlayers[from].mIsSpy && !mPlayers[from].mIsOut)
				return false;
			if (other.mIsOut)
				return mPlayers[from].mIsOut && !other.mWasThrown;
			if (other.mModifier == Modifier::SHY && other.mStillTicks > 2 * TICKS && !mPlayers[from].mIsOut && std::fabs(other.mX - mPlayers[from].mX) > 60.0f)
				return false;
			return canSeePlace(from, other.mX, other.getDeck());
		}

		int Game::getVictim(int index) const
		{
			const Player& spy = mPlayers[index];
			if (!isHunter(index) || spy.mIsOut || spy.mCooldown > 0 || spy.mVent >= 0 || spy.mRide >= 0 || spy.mHackTicks > 0 || spy.mChecks || (spy.mRole == Role::PHANTOM && spy.mActiveTicks > 0) || mPhase != Phase::PLAYING)
				return -1;
			int best = -1;
			float bestDistance = CAPTURE_REACH;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == index || other.mIsOut || isFriend(index, k) || other.mVent >= 0 || other.mRide >= 0 || other.mStunTicks > 0 || std::fabs(other.mY - spy.mY) > 40.0f || other.getDeck() != spy.getDeck())
					continue;
				const float distance = std::fabs(other.mX - spy.mX);
				if (distance <= bestDistance)
				{
					best = k;
					bestDistance = distance;
				}
			}
			return best;
		}

		int Game::getStation(int index) const
		{
			const Player& player = mPlayers[index];
			if (player.mIsOut ? player.mIsSpy : (isHunter(index) && !player.mIsHuman))
				return -1;
			const int trick = getTrick(index);
			if (trick >= 0)
				return trick;
			for (const Job& job : player.mJobs)
			{
				const Station& station = getMap().mStations[job.mStation];
				if (!job.mDone && isAt(player, station))
					return job.mStation;
			}
			return -1;
		}

		Game::Action Game::getAction(int index) const
		{
			const Player& player = mPlayers[index];
			if (mPhase != Phase::PLAYING || mSetup.mIsHunt)
				return Action::NONE;
			if (player.mVent >= 0)
				return Action::LEAVE_VENT;
			if (player.mHackTicks > 0 || player.mRide >= 0)
				return Action::NONE;
			const int room = player.getRoom();
			if (!player.mIsOut)
			{
				for (const Capsule& capsule : mCapsules)
				{
					if (!capsule.mIsOld && capsule.mDeck == room / getMap().mPerDeck && std::fabs(capsule.mX - player.mX) < 60.0f && canSeePlace(index, capsule.mX, capsule.mDeck))
						return Action::REPORT;
				}
				if (mSabotage != Sabotage::NONE && room == getRepairRoom(mSabotage) && std::fabs(player.mX - (float)getRepairX(mSabotage)) <= USE_REACH)
					return Action::REPAIR;
			}
			if (getStation(index) >= 0)
				return Action::WORK;
			if (player.mIsOut)
				return Action::NONE;
			if (room == getMap().mVitalsRoom && mSabotage != Sabotage::COMMS && player.mOnGround && (int)player.mY == getFloor(player.getDeck(), player.mX) && std::fabs(player.mX - (float)getMap().mVitalsX) <= USE_REACH)
				return Action::VITALS;
			if (player.mOnGround && player.mVent < 0 && (int)player.mY == getFloor(player.getDeck(), player.mX))
			{
				if (room == getLookout().mCamsRoom && mSabotage != Sabotage::COMMS && std::fabs(player.mX - (float)getLookout().mCamsX) <= USE_REACH)
					return Action::CAMS;
				if (room == getLookout().mScopeRoom && std::fabs(player.mX - (float)getLookout().mScopeX) <= USE_REACH)
					return Action::SCOPE;
			}
			for (const Lever& lever : getMap().mLevers)
			{
				if (lever.mRoom == room && mLightTicks < LIGHT_TICKS - 5 * TICKS && mSabotage != Sabotage::LIGHTS && player.mOnGround && std::fabs(player.mX - (float)lever.mX) <= USE_REACH)
					return Action::LEVER;
			}
			if ((player.mIsSpy || (player.mRole == Role::ENGINEER && player.mSkillTicks == 0 && !isBlocked(index))) && player.mOnGround)
			{
				for (const Vent& vent : getMap().mVents)
				{
					if (vent.mRoom == room && std::fabs(player.mX - (float)vent.mX) <= USE_REACH)
						return Action::VENT;
				}
			}
			if (room == getMap().mHall && player.mCalls > 0 && mSabotage != Sabotage::ENGINE && std::fabs(player.mX - (float)getMap().mButtonX) <= USE_REACH)
				return Action::BUTTON;
			for (const Capsule& capsule : mCapsules)
			{
				// The old ones don't get in the way of anything else that's there
				if (capsule.mIsOld && capsule.mDeck == room / getMap().mPerDeck && std::fabs(capsule.mX - player.mX) < 60.0f && canSeePlace(index, capsule.mX, capsule.mDeck))
					return Action::REPORT;
			}
			return Action::NONE;
		}

		void Game::finishWork(int index)
		{
			Player& player = mPlayers[index];
			if (player.mStation < 0)
				return;
			if (player.mTampers)
			{
				finishTrick(index);
				return;
			}
			for (Job& job : player.mJobs)
			{
				if (job.mStation != player.mStation || job.mDone)
					continue;
				player.mLogRoom = (int8_t)getMap().mStations[job.mStation].mRoom;
				player.mLogTick = mTick;
				if (job.mNext >= 0)
				{
					job.mStation = job.mNext;
					job.mNext = -1;
					job.mIsLoaded = true;
					addEvent(Event::JOB_HALF, index);
					break;
				}
				job.mDone = true;
				addEvent(Event::JOB_DONE, index);
				if (player.mIsOut && isNeutral(index))
				{
					// There's nothing left to win for them, so that helps the crew. Those who aren't there anymore first, and no job a human would like to do
					std::vector<Job*> open;
					for (int pass = 0; pass < 3 && open.empty(); ++pass)
					{
						for (Player& other : mPlayers)
						{
							if (other.mIsSpy || isNeutralRole(other.mRole) || (pass < 2 && other.mIsHuman) || (pass == 0 && !other.mIsOut))
								continue;
							for (Job& theirs : other.mJobs)
							{
								if (!theirs.mDone)
									open.push_back(&theirs);
							}
						}
					}
					if (!open.empty())
						open[random((uint32_t)open.size())]->mDone = true;
					continue;
				}
				if (player.mIsSpy || isNeutral(index))
				{
					// All just for show. Most of them fall for it, but the bar hasn't moved at all
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != index && !mPlayers[k].mIsHuman && !mPlayers[k].mIsOut && canSee(k, index))
							suspect(k, index, (randomFloat() < mMinds[k].mTraits.mEyes * 0.25f) ? 0.10f : -0.06f);
					}
					continue;
				}
				// Those who look closely see the bar go up
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != index && !mPlayers[k].mIsHuman && !player.mIsOut && !mPlayers[k].mIsOut && canSee(k, index) && randomFloat() < mMinds[k].mTraits.mEyes * 0.35f)
						suspect(k, index, -0.12f);
				}
			}
			player.mStation = -1;
			checkEnding();
		}

		void Game::cancelWork(int index)
		{
			mPlayers[index].mStation = -1;
			mPlayers[index].mRepairs = false;
			mPlayers[index].mTampers = false;
			mPlayers[index].mChecks = false;
			mPlayers[index].mWatch = 0;
		}


		void Game::update(const Input* inputs)
		{
			useMap(mSetup.mMap);
			++mTick;
			++mPhaseTicks;
			updateEmotes();
			updateTraces();
			switch (mPhase)
			{
				case Phase::PLAYING:
					if (mSetup.mIsHunt)
						updateHunt(inputs);
					else
						updatePlaying(inputs);
					break;
				case Phase::ALARM:
					if (mPhaseTicks >= ALARM_TICKS)
						startTalking();
					break;
				case Phase::TALKING:	updateTalking();  break;
				case Phase::VOTING:
				{
					bool all = true;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (mPlayers[k].mIsOut)
							continue;
						if (!mPlayers[k].mIsHuman && mVotes[k] == NO_VOTE && mPhaseTicks >= mMinds[k].mVoteAt)
							vote(k, chooseVote(k));
						all = all && (mVotes[k] != NO_VOTE);
					}
					mAllVotedTicks = all ? (mAllVotedTicks + 1) : 0;		// The last one wants to be seen, too
					if (mPhaseTicks >= getVotingTicks() || mAllVotedTicks > 50)
						countVotes();
					break;
				}
				case Phase::REVEAL:
					if (mPhaseTicks >= (hasWawarioReturned() ? RETURN_TICKS : (mThrown >= 0 && getMisleader() >= 0) ? BLAME_TICKS : REVEAL_TICKS))
					{
						// Those that nobody has found are still there in the next round
						mCapsules.erase(std::remove_if(mCapsules.begin(), mCapsules.end(), [&](const Capsule& capsule) { return capsule.mMelts || getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)) == mMeetingPlace; }), mCapsules.end());
						for (Player& player : mPlayers)
							player.mHasTrace = false;
						for (Capsule& capsule : mCapsules)
							capsule.mIsOld = true;
						mPrints.clear();
						mLightTicks = LIGHT_TICKS;
						mLines.clear();
			mArgument = -1;
						if (mEnding != Ending::NONE)
						{
							setPhase(Phase::OVER);
							addEvent(Event::OVER);
							break;
						}
						setPhase(Phase::PLAYING);
						mWorkTick = mTick;
						checkEnding();
						if (mPhase == Phase::PLAYING)
							placeEveryone();
						for (int k = 0; k < getNumPlayers(); ++k)
						{
							mPlayers[k].mCooldown = NEXT_COOLDOWN + ((mPlayers[k].mIsHuman || !mPlayers[k].mIsSpy) ? 0 : (int)random((mSetup.mSpies < 2) ? (10 * TICKS) : (getNumPlayers() >= 18) ? (18 * TICKS) : (40 * TICKS)));		// Not all of them at once, as soon as they can
							mMinds[k].mStrikes = false;
							mMinds[k].mAim = 0;
							mMinds[k].mBodyRoom = -1;
							if (mPlayers[k].mRole == Role::SHERIFF)
								mPlayers[k].mSkillTicks = std::max(mPlayers[k].mSkillTicks, NEXT_COOLDOWN);
							else if (mPlayers[k].mRole == Role::HUNTSMAN)
								mPlayers[k].mSkillTicks = std::max(mPlayers[k].mSkillTicks, 14 * TICKS);		// Everybody's still in the hall, a head start is only fair
						}
						if (isWawarioAround() && mPhase == Phase::PLAYING && !mSetup.mIsHunt)
							settleVisitor((float)getMap().mButtonX + 90.0f, getMap().mHall / getMap().mPerDeck);		// He's not done yet, until somebody votes him out
						else if (mHasVisited)
							mVisitTicks = 0;
						else if (mVisitTicks > 0)
							mVisitTicks = std::max(mVisitTicks, 11 * TICKS);		// A moment of peace, from him as well
						mIsWawarioThrown = false;
					}
					break;
				case Phase::OVER:
					break;
			}
		}

		void Game::updatePlaying(const Input* inputs)
		{
			if (mStartTicks > 0)
			{
				updateStarts(inputs);
				return;
			}
			if (mPhaseTicks % TICKS == 0)
			{
				checkEnding();
				if (mPhase != Phase::PLAYING)
					return;
			}
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Player& player = mPlayers[k];
				player.mCooldown = std::max(player.mCooldown - ((player.mIsOut) ? 0 : 1), 0);
				updateSkills(k);
				if (player.mWasThrown && !player.mIsHuman)
				{
					// Out of the game, but not out of ideas: a spy still helps the one who's left
					if (player.mIsSpy && mSabotage == Sabotage::NONE && mSabotagePause == 0 && random(12 * TICKS) == 0)
						startSabotage(k, (random(3) == 0) ? Sabotage::ENGINE : (random(2) == 0) ? Sabotage::LIGHTS : Sabotage::COMMS);
					else if (player.mIsSpy && mDoorPause == 0 && random(9 * TICKS) == 0)
						startSabotage(k, Sabotage::DOORS, randomRoom());
					continue;
				}
				if (!player.mIsOut && ((mTick + (uint32_t)k) % 8) == 0)
				{
					takeNotes(k);
					if (!player.mIsHuman)
						look(k);
				}
				Input input = player.mIsHuman ? inputs[k] : think(k);
				player.mStinkTicks = std::max(player.mStinkTicks - 1, 0);
				if (player.mStunTicks > 0)
				{
					--player.mStunTicks;
					input = Input();
				}
				else if (player.mDazeTicks > 0)
				{
					--player.mDazeTicks;
					input = Input();
				}
				else if (player.mDizzyTicks > 0)
				{
					--player.mDizzyTicks;
					input.mMove = -input.mMove;
				}
				act(k, input);
				if (mPhase != Phase::PLAYING)
					return;
				move(k, input);
				if (player.mBaitTicks > 0 && --player.mBaitTicks == 0 && !player.mIsOut)
				{
					callMeeting(k, player.getRoom());		// They just had to touch it
					return;
				}
			}
			updateBombs();
			if (mPhase != Phase::PLAYING)
				return;
			updateIllusions();
			updateVisitor();
			if (mPhase != Phase::PLAYING)
				return;

			mNoise.mTicks = std::max(mNoise.mTicks - 1, 0);
			if (mSabotage != Sabotage::LIGHTS)
				mLightTicks = std::max(mLightTicks - 1, 0);
			if (mSabotage == Sabotage::LIGHTS || (getMap().mLevers.mCount != 0 && mLightTicks < LIGHT_TICKS / 3))
				mDarkTick = mTick;
			if (mSabotage != Sabotage::NONE)
			{
				mBrokenTick = mTick;
				mBrokenRoom = getRepairRoom(mSabotage);
			}
			while (!mPrints.empty() && (mTick - mPrints.front().mTick > (uint32_t)PRINT_TICKS || mPrints.size() > MAX_PRINTS))
				mPrints.pop_front();
			if (mSabotagePause > 0 && mSabotage == Sabotage::NONE)
				--mSabotagePause;
			if (mSabotage != Sabotage::NONE)
			{
				int repairs = 0;
				for (const Player& player : mPlayers)
					repairs = std::max(repairs, !player.mRepairs ? 0 : (player.mRole == Role::ENGINEER && mSabotage != Sabotage::COMMS) ? 2 : 1);
				mRepair += repairs;
				if (mRepair >= REPAIR_TICKS)
				{
					mSabotage = Sabotage::NONE;
					mSabotagePause = SABOTAGE_PAUSE;
					for (Player& player : mPlayers)
						player.mRepairs = false;
					addEvent(Event::REPAIRED);
				}
				else if (mSabotage == Sabotage::ENGINE && --mSabotageTicks <= 0)
				{
					mEnding = Ending::ENGINE;
					setPhase(Phase::OVER);
					addEvent(Event::OVER);
				}
			}
		}

		void Game::move(int index, const Input& input)
		{
			Player& player = mPlayers[index];
			if (player.mVent >= 0)
			{
				++player.mVentTicks;
				return;
			}
			if (player.mRide >= 0)
			{
				// Just hold on
				const Ride& ride = getMap().mRides[player.mRide];
				const float before = player.mX;
				ride.getPosition(++player.mRideTicks, player.mRidesBack, player.mX, player.mY);
				player.mSpeedX = player.mX - before;
				if (player.mSpeedX != 0.0f)
					player.mToRight = (player.mSpeedX > 0.0f);
				if (player.mRideTicks >= ride.getTicks())
					endRide(index);
				return;
			}
			player.mRideTicks = std::max(player.mRideTicks - 1, 0);
			const bool busy = isBusy(player);
			const int direction = busy ? 0 : input.mMove;
			const float braking = player.mIsOut ? BRAKING : getBraking(player.getRoom(), player.mOnGround);
			if (direction != 0)
			{
				player.mToRight = (direction > 0);
				const bool turns = (player.mSpeedX != 0.0f && (player.mSpeedX > 0.0f) != (direction > 0));
				player.mSpeedX += (float)direction * (turns ? std::max(braking, ACCELERATION) : ACCELERATION);
			}
			else
			{
				player.mSpeedX = (player.mSpeedX > 0.0f) ? std::max(player.mSpeedX - braking, 0.0f) : std::min(player.mSpeedX + braking, 0.0f);
			}
			const float top = player.mIsOut ? TOP_SPEED * 1.25f : (player.mModifier == Modifier::GIANT) ? TOP_SPEED * 0.8f : (player.mModifier == Modifier::MINI) ? TOP_SPEED * 1.15f : player.mSeeks ? TOP_SPEED * 1.08f : (player.mDisguise != 0) ? TOP_SPEED * 0.4f : TOP_SPEED;
			player.mSpeedX = clampTo(player.mSpeedX, -top, top);
			const float before = player.mX;
			const int deckBefore = player.getDeck();
			const int groundBefore = getFloor(deckBefore, before);
			player.mX = clampTo(player.mX + player.mSpeedX, 14.0f, (float)(getMap().getWidth() - 14));
			player.mStillTicks = (player.mX == before && player.mOnGround) ? (player.mStillTicks + 1) : 0;
			if (!player.mIsOut)
			{
				// Shut doors
				const int column = (int)(before + 0.5f * (float)ROOM_WIDTH) / ROOM_WIDTH;		// The nearest one
				const float wall = (float)(column * ROOM_WIDTH);
				if (column > 0 && column < getMap().mPerDeck && (isShut(player.getDeck(), column) || getMap().isWall(player.getDeck(), column)) && (std::fabs(player.mX - wall) < 12.0f || (player.mX < wall) != (before < wall)))
				{
					player.mX = (before < wall) ? std::min(player.mX, wall - 12.0f) : std::max(player.mX, wall + 12.0f);
					player.mSpeedX = 0.0f;
				}
			}

			if (player.mIsOut)
			{
				// A Flicky goes wherever it wants
				const float wanted = busy ? 0.0f : input.mUp ? -2.4f : input.mDown ? 2.4f : 0.0f;
				player.mSpeedY += clampTo(wanted - player.mSpeedY, -0.2f, 0.2f);
				player.mY = clampTo(player.mY + player.mSpeedY, 30.0f, (float)getFloor(getMap().mDecks - 1));
				player.mOnGround = false;
				return;
			}

			if (player.mOnGround && (int)player.mY == groundBefore)
			{
				player.mY = (float)getFloor(deckBefore, player.mX);
			}
			else if (!player.mOnGround && player.mY <= (float)groundBefore && player.mY > (float)getFloor(deckBefore, player.mX))
			{
				// Into the slope, and up with it
				player.mY = (float)getFloor(deckBefore, player.mX);
				if (player.mSpeedY > 0.0f)
				{
					player.mSpeedY = 0.0f;
					player.mOnGround = true;
					player.mRolling = false;
				}
			}

			if (player.mOnGround && getMap().mRooms[player.getRoom()].mGround == Ground::SNOW && std::fabs(player.mX - player.mPrintX) >= (float)PRINT_STEP && (int)player.mY == getFloor(player.getDeck(), player.mX))
			{
				// Even those who can't be seen leave them
				Print print;
				print.mX = (int16_t)player.mX;
				print.mDeck = (int8_t)player.getDeck();
				print.mToRight = (player.mSpeedX > 0.0f);
				print.mTick = mTick;
				if (std::fabs(player.mX - player.mPrintX) < 200.0f)
					mPrints.push_back(print);
				player.mPrintX = player.mX;
			}

			const int deck = player.getDeck();
			if (player.mOnGround)
			{
				if (findSurface(OUT, player.mX, player.mY, player.mY) < 0.0f)
					player.mOnGround = false;			// Over the edge
			}
			if (player.mOnGround && !busy)
			{
				const bool onFloor = ((int)player.mY == getFloor(deck, player.mX));
				if (onFloor && player.mRideTicks == 0 && (input.mUp || input.mDown))
				{
					bool back = false;
					const int ride = getRide(index, back);
					if (ride >= 0)
					{
						player.mRide = (int8_t)ride;
						player.mRidesBack = back;
						player.mRideTicks = 0;
						player.mX = (float)getMap().mRides[ride].getEnd(!back).mX;
						player.mSpeedX = player.mSpeedY = 0.0f;
						player.mOnGround = false;
						player.mRolling = false;
						player.mSprung = false;
						addEvent(Event::RIDE, index);
						return;
					}
				}
				if (onFloor && (input.mUp || input.mJump))
				{
					for (const Shaft& shaft : getMap().mShafts)
					{
						if (shaft.mDeck == deck && std::fabs(player.mX - (float)shaft.mSpringX) < 18.0f)
						{
							// The ground up there may be higher than the one down here
							const int higher = std::max(getRise(deck - 1, player.mX) - getRise(deck, player.mX), 0);
							player.mSpeedY = -SPRING_SPEED * std::sqrt(getMap().mGravity * (1.0f + (float)higher / (float)DECK_HEIGHT));
							player.mOnGround = false;
							player.mRolling = true;
							player.mSprung = true;
							addEvent(Event::SPRING, index);
							return;
						}
					}
				}
				if (input.mJump)
				{
					player.mSpeedY = -getJump(JUMP_SPEED);
					player.mOnGround = false;
					player.mRolling = true;
					player.mSprung = false;
					addEvent(Event::JUMP, index);
				}
				else if (input.mDown)
				{
					bool drops = !onFloor;
					for (const Shaft& shaft : getMap().mShafts)
						drops = drops || (onFloor && shaft.mDeck == deck + 1 && std::fabs(player.mX - (float)shaft.mTrapX) < (float)TRAP_WIDTH * 0.5f + 4.0f);
					if (drops)
					{
						player.mY += 2.0f;			// It's behind us now
						player.mSpeedY = 1.0f;
						player.mOnGround = false;
						player.mRolling = false;
					}
				}
			}
			if (!player.mOnGround)
			{
				if (player.mSpeedY < -getJump(SHORT_JUMP) && !input.mJumpHeld && player.mIsHuman && !player.mSprung)
					player.mSpeedY = -getJump(SHORT_JUMP);
				player.mSpeedY = std::min(player.mSpeedY + getGravity(), 7.0f);
				if (player.mSpeedY > 0.0f)
				{
					const float ground = findSurface(OUT, player.mX, player.mY, player.mY + player.mSpeedY);
					if (ground >= 0.0f)
					{
						player.mY = ground;
						player.mSpeedY = 0.0f;
						player.mOnGround = true;
						player.mRolling = false;
						return;
					}
				}
				player.mY += player.mSpeedY;
				const float ceiling = (float)(deck * DECK_HEIGHT + ((getMap().mGravity < 1.0f) ? 27 : 14));
				if (!player.mSprung && player.mSpeedY < 0.0f && player.mY < ceiling)
				{
					// High enough for a bump on the head
					player.mY = ceiling;
					player.mSpeedY = 0.0f;
				}
				if (player.mY < 30.0f)
				{
					player.mY = 30.0f;
					player.mSpeedY = std::max(player.mSpeedY, 0.0f);
				}
			}
		}

		int Game::getRide(int index, bool& outBack) const
		{
			const Player& player = mPlayers[index];
			if (player.mIsOut || !player.mOnGround)
				return -1;
			for (int k = 0; k < getMap().mRides.mCount; ++k)
			{
				const Ride& ride = getMap().mRides[k];
				for (int back = 0; back < (ride.mBothWays ? 2 : 1); ++back)
				{
					const Point place = ride.getEnd(back == 0);
					if ((int)player.mY != place.mY || std::fabs(player.mX - (float)place.mX) > (float)RIDE_REACH)
						continue;
					outBack = (back != 0);
					return k;
				}
			}
			return -1;
		}

		void Game::endRide(int index)
		{
			Player& player = mPlayers[index];
			const Point end = getMap().mRides[player.mRide].getEnd(player.mRidesBack);
			player.mX = (float)end.mX;
			player.mY = (float)end.mY;
			player.mSpeedX = player.mSpeedY = 0.0f;
			player.mOnGround = true;
			player.mRolling = false;
			addEvent(Event::RIDE_ENDS, index);
			player.mRide = -1;
			player.mRideTicks = 40;				// Not right back again
		}

		int Game::randomRoom()
		{
			int room = 0;
			do
				room = (int)random((uint32_t)getMap().getNumRooms());
			while (!getMap().hasRoom(room));
			return room;
		}

		void Game::act(int index, const Input& input)
		{
			Player& player = mPlayers[index];
			if (input.mSabotage != Sabotage::NONE)
				startSabotage(index, input.mSabotage, input.mRoom);
			if (input.mSpecial)
				useSkill(index);
			if (input.mOther)
				useOther(index);
			if (mPhase != Phase::PLAYING || player.mHackTicks > 0 || player.mRide >= 0)
				return;

			if (player.mVent >= 0)
			{
				if (player.mVentTicks > 20 && input.mMove != 0)
				{
					const int next = getMap().mVents[player.mVent].mNext;
					player.mVent = (int8_t)((input.mMove > 0) ? next : getMap().mVents[next].mNext);		// There are three of them each
					player.mVentTicks = 0;
					player.mX = (float)getMap().mVents[player.mVent].mX;
					player.mY = (float)getFloor(getMap().mVents[player.mVent].mRoom / getMap().mPerDeck, player.mX);
				}
				else if (player.mVentTicks > 10 && (input.mUse || input.mJump))
					leaveVent(index);
				return;
			}

			if (input.mCapture)
			{
				const int victim = getVictim(index);
				if (victim >= 0)
				{
					capture(index, victim);
					return;
				}
				if (touchIllusion(index, getFakeVictim(index)))
				{
					player.mCooldown = 6 * TICKS;		// Hey!
					return;
				}
			}

			if (isBusy(player))
			{
				if (player.mRepairs && (mSabotage == Sabotage::NONE || (player.mIsHuman && (input.mUse || input.mJump))))
					player.mRepairs = false;
				if (player.mWatch != 0)
					updateWatch(index, input);
				if (player.mChecks)
				{
					if (mSabotage == Sabotage::COMMS || (player.mIsHuman && (input.mUse || input.mJump)))
						player.mChecks = false;
					else if (!player.mIsHuman && --player.mWorkTicks <= 0)
						finishVitals(index);
				}
				if (player.mStation >= 0 && !player.mIsHuman && --player.mWorkTicks <= 0)
				{
					if (player.mTampers)
						finishTrick(index);
					else if (isHunter(index))
					{
						// Crosses it off the list, so it's not the same one again
						for (Job& job : player.mJobs)
						{
							if (job.mStation != player.mStation || job.mDone)
								continue;
							job.mDone = (job.mNext < 0);
							if (job.mNext >= 0)
							{
								job.mStation = job.mNext;
								job.mNext = -1;
								job.mIsLoaded = true;
							}
							break;
						}
						player.mStation = -1;
					}
					else
						finishWork(index);
					if (mPhase != Phase::PLAYING)
						return;
				}
				return;
			}
			if (!input.mUse)
				return;
			switch (getAction(index))
			{
				case Action::REPORT:
				{
					for (const Capsule& capsule : mCapsules)
					{
						if (capsule.mDeck == player.getDeck() && std::fabs(capsule.mX - player.mX) < 60.0f)
						{
							callMeeting(index, getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)));
							return;
						}
					}
					break;
				}
				case Action::REPAIR:
					player.mRepairs = true;
					player.mSpeedX = 0.0f;
					break;
				case Action::WORK:
					player.mStation = (int8_t)getStation(index);
					player.mTampers = (getTrick(index) >= 0);
					player.mSpeedX = 0.0f;
					player.mWorkTicks = getWorkTicks(index, player.mStation);
					addEvent(Event::BUSY, index);
					break;
				case Action::VENT:
				{
					for (int k = 0; k < getMap().mVents.mCount; ++k)
					{
						if (getMap().mVents[k].mRoom == player.getRoom() && std::fabs(player.mX - (float)getMap().mVents[k].mX) <= USE_REACH)
							enterVent(index, k);
					}
					break;
				}
				case Action::LEVER:
					mLightTicks = LIGHT_TICKS;
					addEvent(Event::LEVER, index);
					break;
				case Action::VITALS:
					player.mChecks = true;
					player.mSpeedX = 0.0f;
					player.mWorkTicks = 80;
					break;
				case Action::CAMS:
				case Action::SCOPE:
					player.mWatch = (getAction(index) == Action::CAMS) ? 1 : 2;
					player.mSpeedX = 0.0f;
					player.mCamPause = 24;
					player.mWorkTicks = 7 * TICKS + (int)random(6 * TICKS);
					player.mLookX = clampTo(player.mX, 100.0f, (float)getMap().getWidth() - 100.0f);
					player.mLookY = clampTo(player.mY - 40.0f, 60.0f, (float)getMap().getHeight() - 50.0f);
					mMinds[index].mScopeGoal = -1;
					break;
				case Action::BUTTON:
					--player.mCalls;
					callMeeting(index, -1);
					break;
				default:
					break;
			}
		}

		void Game::capture(int spy, int victim)
		{
			Player& other = mPlayers[victim];
			if (meetsVeteran(spy, victim))
				return;
			if (other.mShieldTicks > 0 || (other.mMedic >= 0 && !mPlayers[other.mMedic].mIsOut))
			{
				// There's a Flicky in the way!
				other.mShieldTicks = 0;
				other.mMedic = -1;
				mPlayers[spy].mCooldown = 6 * TICKS;
				addEvent(Event::SHIELDED, victim);
				const int culprit = getLook(victim, spy);
				if (!other.mIsHuman && culprit != victim)
				{
					mMinds[victim].mCertain[culprit] = true;
					mMinds[victim].mSuspicion[culprit] = 1.0f;
					mMinds[victim].mPlan = Plan::IDLE;
					cancelWork(victim);
				}
				return;
			}
			mPlayers[spy].mCooldown = getCooldown() * ((mPlayers[spy].mRole == Role::GLITCH && getNumPlayers() >= 10) ? 3 : 4) / 4;
			++mMinds[spy].mCaptures;
			++mTotalCaptures;
			const uint32_t captureTick = mTick;
			lockUp(victim, spy, true);
			if (mPhase == Phase::PLAYING)
				expose(spy);
			if (mPhase == Phase::PLAYING && !mCapsules.empty() && mCapsules.back().mTick == captureTick)
			{
				witness(spy);
				mMinds[spy].mBodyRoom = (int8_t)getRoomAt(mCapsules.back().mX, (float)getFloor(mCapsules.back().mDeck));
				mMinds[spy].mBodyTick = mTick;
				if (other.mModifier == Modifier::BAIT && !mPlayers[spy].mIsOut)
					mPlayers[spy].mBaitTicks = 50;
			}
		}

		int Game::chooseCrowd(int bot, int avoid) const
		{
			const Player& player = mPlayers[bot];
			const Mind& mind = mMinds[bot];
			int best = -1;
			float bestValue = 0.0f;
			for (int room = 0; room < getMap().getNumRooms(); ++room)
			{
				if (room == avoid || !getMap().hasRoom(room))
					continue;
				int others = 0;
				for (int k = 0; k < getNumPlayers(); ++k)
					others += (k != bot && !mPlayers[k].mIsOut && !isFriend(bot, k) && mind.mSeen[k].mTick != 0 && mTick - mind.mSeen[k].mTick < 14 * TICKS && mind.mSeen[k].mRoom == room) ? 1 : 0;
				if (others < 2)
					continue;
				const float value = (float)std::min(others, 4) * 350.0f - getWayLength(player.mX, player.getDeck(), (float)at(room % getMap().mPerDeck, ROOM_WIDTH / 2), room / getMap().mPerDeck);
				if (best < 0 || value > bestValue)
				{
					best = room;
					bestValue = value;
				}
			}
			return best;
		}

		Sabotage Game::chooseDistraction(int bot, int room, float& outAway) const
		{
			static const Sabotage ALL[] = { Sabotage::ENGINE, Sabotage::LIGHTS, Sabotage::COMMS };
			Sabotage best = Sabotage::NONE;
			outAway = 0.0f;
			for (const Sabotage sabotage : ALL)
			{
				const float away = getWayLength((float)at(room % getMap().mPerDeck, ROOM_WIDTH / 2), room / getMap().mPerDeck, (float)getRepairX(sabotage), getRepairRoom(sabotage) / getMap().mPerDeck);
				if (best == Sabotage::NONE || away > outAway + ((mMinds[bot].mStyle == Style::SABOTEUR) ? 200.0f : 0.0f))
				{
					best = sabotage;
					outAway = away;
				}
			}
			return best;
		}

		int Game::getCooldown() const
		{
			return COOLDOWN + std::max(mSetup.mSpies - 1, 0) * 5 * TICKS;		// The more of them, the longer. Else it's too much at once
		}

		void Game::witness(int spy, int ventRoom)
		{
			if (ventRoom < 0)
			{
				// The other spy takes care of a witness, if it's the only one
				int count = 0;
				const int witness = getWitness(spy, spy, count);
				const int partner = (count == 1 && witness >= 0 && !mPlayers[witness].mIsHuman) ? getPartner(spy, witness) : -1;
				if (partner >= 0)
					mMinds[partner].mStrikes = true;
			}
			// One against many, or a lot of eyes everywhere: spies would never have a chance if nobody ever missed anything
			const int each = (getNumPlayers() - mSetup.mSpies) * 10 / mSetup.mSpies;
			const float blur = (mPlayers[spy].mRole == Role::GLITCH && getNumPlayers() >= 10) ? 0.88f :		// All flickering, and nobody helps this one
							   (each > 50) ? 0.82f : (getNumPlayers() > 15) ? 0.84f : (getNumPlayers() > 10 && mSetup.mSpies < 4) ? 0.66f : 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == spy || mPlayers[k].mIsOut || isFriend(k, spy) || mPlayers[k].mVent >= 0 || !canSee(k, spy))
					continue;
				const int culprit = getLook(k, spy);			// Or whoever that seems to be
				if (culprit == k)
					continue;						// "That's ME!"
				if (!isHunter(spy))
				{
					// An engineer? Maybe, but who knows
					if (!mPlayers[k].mIsHuman)
						suspect(k, culprit, 0.18f);
					continue;
				}
				if (!mPlayers[k].mIsHuman && ((blur > 0.0f && randomFloat() < blur) || (mPlayers[k].mWatch != 0 && random(5) < 2)))		// Small, and far away
				{
					suspect(k, culprit, 0.22f);		// Something was odd, but it all went so fast
					continue;
				}
				mMinds[k].mCertain[culprit] = true;
				mMinds[k].mOnCams[culprit] = (int8_t)((mPlayers[k].mWatch != 0) ? mPlayers[spy].getRoom() : -1);
				mMinds[k].mSeenVent[culprit] = (ventRoom >= 0);
				mMinds[k].mVentRoom[culprit] = (int8_t)ventRoom;
				if (mPlayers[k].mIsHuman)
					continue;					// They know what to do
				mMinds[k].mSuspicion[culprit] = 1.0f;
				mMinds[k].mPlan = Plan::IDLE;
				mMinds[k].mPause = 12 + (int)random(20);			// What was THAT?!
				cancelWork(k);
			}
		}

		void Game::enterVent(int spy, int vent)
		{
			witness(spy, getMap().mVents[vent].mRoom);
			Player& player = mPlayers[spy];
			player.mVent = (int8_t)vent;
			player.mVentTicks = 0;
			player.mSpeedX = 0.0f;
			if (isHunter(spy))
				expose(spy);
			if (!player.mIsSpy)
				player.mActiveTicks = 10 * TICKS;
			addEvent(Event::VENT, spy);
		}

		void Game::leaveVent(int spy)
		{
			Player& player = mPlayers[spy];
			player.mX = (float)getMap().mVents[player.mVent].mX;
			player.mY = (float)getFloor(getMap().mVents[player.mVent].mRoom / getMap().mPerDeck, player.mX);
			player.mVent = -1;
			player.mVentTicks = 0;
			player.mOnGround = true;
			player.mRolling = false;
			if (!player.mIsSpy)
			{
				player.mActiveTicks = 0;
				player.mSkillTicks = std::max(player.mSkillTicks, 15 * TICKS);
			}
			addEvent(Event::VENT, spy);
			witness(spy, player.getRoom());
		}

		void Game::startSabotage(int spy, Sabotage sabotage, int room)
		{
			const Player& player = mPlayers[spy];
			if (sabotage == Sabotage::DOORS)
			{
				if (!player.mIsSpy || mDoorPause > 0 || mSabotage == Sabotage::ENGINE)
					return;
				room = getMap().hasRoom(room) ? room : player.getRoom();
				mDoorTicks[room] = 9 * TICKS;
				mDoorPause = 26 * TICKS;
				addEvent(Event::DOORS, room);
				return;
			}
			if (!player.mIsSpy || mSabotage != Sabotage::NONE || mSabotagePause > 0)		// Even as a Flicky
				return;
			mSabotage = sabotage;
			mSabotageTicks = ENGINE_TICKS;
			mRepair = 0;
			if (sabotage == Sabotage::LIGHTS)
				mLightTicks = LIGHT_TICKS;			// As soon as it's been repaired
			addEvent(Event::SABOTAGE);
		}

		void Game::callMeeting(int caller, int place)
		{
			mCaller = caller;
			mMeetingPlace = place;
			mMeetingTick = mTick;
			mSabotage = Sabotage::NONE;
			mSabotagePause = SABOTAGE_PAUSE;
			mNoise.mTicks = 0;
			for (Player& player : mPlayers)
			{
				player.mActiveTicks = 0;			// Everybody's themselves again
				if (player.mStation >= 0)
					player.mInterrupted = player.mTampers ? -1 : player.mStation;
				else
					player.mInterrupted = -1;
				player.mLooksLike = -1;
				player.mHypnoTicks = 0;
				player.mBaitTicks = 0;
				player.mChecks = false;
				player.mWatch = 0;
			}
			mBombs.clear();
			mIllusions.clear();
			for (int& ticks : mDoorTicks)
				ticks = 0;
			mDoorPause = 10 * TICKS;
			mClue = -1;
			for (Player& player : mPlayers)
			{
				// The clues are on the table, so the detective only has to find out who fits them
				const Capsule* reported = getReported();
				if (player.mRole == Role::DETECTIVE && !player.mIsOut && player.mScene < 0 && nullptr != reported)
					player.mScene = (int8_t)reported->mBy;
				if (player.mRole == Role::DETECTIVE && !player.mIsOut && !player.mHasTrace && nullptr != reported)
					examine((int)(&player - mPlayers.data()), *reported);
			}
			for (const Capsule& capsule : mCapsules)
			{
				if (place < 0 || mPlayers[caller].mRole != Role::MEDIC || getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)) != place)
					continue;
				mClueAge = (int)(mTick - capsule.mTick);
				mClue = (mClueAge < 14 * TICKS) ? capsule.mBy : -1;
				if (mClue >= 0 && !mPlayers[caller].mIsHuman)
				{
					// Only a hint, it could be two of them
					suspect(caller, mClue, 0.25f);
					suspect(caller, (int)random((uint32_t)getNumPlayers()), 0.25f);
				}
			}
			setPhase(Phase::ALARM);
			addEvent(Event::ALARM, caller);
		}

		void Game::checkEnding()
		{
			if (mPhase == Phase::OVER)
				return;
			const int spies = countActive(true);
			const int others = countActive(false);
			int glitch = -1;
			int lovers = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				glitch = (mPlayers[k].mRole == Role::GLITCH) ? k : glitch;
				lovers += (mPlayers[k].mModifier == Modifier::LOVER) ? 1 : 0;
			}
			if (getWorkPercent() >= 100)
				mEnding = Ending::WORK_DONE;
			else if (lovers == 2 && spies + others <= 3)
				mEnding = Ending::LOVERS;
			else if (glitch >= 0 && spies + others <= std::max(getNumPlayers() / 3, 3))
			{
				mEnding = Ending::GLITCH;
				mWinner = glitch;
			}
			else if (spies == 0 && glitch < 0)
				mEnding = Ending::SPIES_OUT;			// As long as somebody still locks up others, nobody's safe
			else if (glitch >= 0)
			{
				// The spies haven't won yet as long as this one's around
				if (!mTricks.empty() && getTricksDone() == (int)mTricks.size())
					mEnding = Ending::TRICKS;
				else
					return;
			}
			else if (!mTricks.empty() && getTricksDone() == (int)mTricks.size())
				mEnding = Ending::TRICKS;
			else if (spies >= others)
				mEnding = Ending::FEW_LEFT;
			else
				return;
			setPhase(Phase::OVER);
			addEvent(Event::OVER);
		}

		// ----- What goes on in the others' heads -----

		void Game::suspect(int bot, int who, float change)
		{
			if (bot == who || who < 0 || (mPlayers[bot].mLover == who && change > 0.0f))
				return;
			Mind& mind = mMinds[bot];
			if (!mind.mCertain[who])
				mind.mSuspicion[who] = clampTo(mind.mSuspicion[who] + change, 0.02f, 0.97f);
		}

		void Game::takeNotes(int index)
		{
			Mind& mind = mMinds[index];
			{
				// Their own way, too
				std::vector<Note>& own = mind.mNotes[index];
				const int room = mPlayers[index].getRoom();
				if (own.empty() || own.back().mRoom != room)
				{
					if (own.size() >= MAX_NOTES)
						own.erase(own.begin());
					Note note;
					note.mRoom = (int8_t)room;
					own.push_back(note);
					own.back().mSince = mTick;
				}
				own.back().mTick = mTick;
				own.back().mWorked = own.back().mWorked || (mPlayers[index].mStation >= 0);
			}
			const float eyes = mPlayers[index].mIsHuman ? 1.0f : mMinds[index].mTraits.mEyes;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == index || (other.mIsOut && !mind.mInSight[k]))
					continue;
				std::vector<Note>& notes = mind.mNotes[k];
				bool isFake = false;
				const Player* const seen = other.mIsOut ? nullptr : (mPlayers[index].mTracks == k) ? &other : findSeen(index, k, isFake);
				if (!mIllusions.empty() && nullptr != seen && !isFake && !mPlayers[index].mIsSpy)
				{
					// Two of them at once? So one of them can't be real
					for (const Illusion& illusion : mIllusions)
					{
						if (illusion.mAs == k && ((mind.mKnowsFake >> k) & 1) == 0 && canSeeIllusion(index, illusion) && (mPlayers[index].mIsHuman || random(6) == 0))
							realize(index, k, illusion.mBody.getRoom());
					}
				}
				if (nullptr == seen)
				{
					if (mind.mInSight[k] && !notes.empty() && !other.mIsOut && other.mVent < 0 && randomFloat() < eyes)
					{
						// Through the door, or up or down a shaft
						const int room = other.getRoom();
						if (room != notes.back().mRoom)
							notes.back().mHeading = (int8_t)room;
						else if (std::fabs(other.mSpeedX) > 1.0f)
						{
							const int column = room % getMap().mPerDeck + ((other.mSpeedX > 0.0f) ? 1 : -1);
							if (!getMap().isWall(room / getMap().mPerDeck, std::max(column, room % getMap().mPerDeck)))
								notes.back().mHeading = (int8_t)(room / getMap().mPerDeck * getMap().mPerDeck + column);
						}
					}
					mind.mInSight[k] = false;
					continue;
				}
				if (!mind.mInSight[k] && randomFloat() > eyes)
					continue;						// Hasn't noticed yet
				mind.mInSight[k] = true;
				const int room = seen->getRoom();
				const bool byCam = (mPlayers[index].mWatch != 0);
				if (notes.empty() || notes.back().mRoom != room || notes.back().mHeading >= 0 || notes.back().mByCam != byCam || notes.back().mIsFake != isFake)
				{
					if (notes.size() >= MAX_NOTES)
						notes.erase(notes.begin());
					Note note;
					note.mRoom = (int8_t)room;
					note.mByCam = byCam;
					note.mIsFake = isFake;
					note.mSince = mTick;
					notes.push_back(note);
				}
				notes.back().mTick = mTick;
				notes.back().mWorked = notes.back().mWorked || (seen->mStation >= 0);
				// Right behind them, and just as fast? Once is nothing, but if it goes on...
				const Player& me = mPlayers[index];
				const float way = me.mX - seen->mX;
				const bool isBehind = (!byCam && me.getDeck() == seen->getDeck() && std::fabs(way) > 10.0f && std::fabs(way) < 130.0f && me.mSpeedX * way > 0.0f && std::fabs(me.mSpeedX) > 0.7f && seen->mSpeedX * way > 0.0f && std::fabs((*seen).mSpeedX) > 0.7f);
				if (isBehind)
				{
					mind.mChased[k] += 8;
					mind.mChasedRoom[k] = (int8_t)room;
				}
			}
		}

		bool Game::hasRecentlySeen(int of, int about, uint32_t within) const
		{
			const Sighting& sighting = mMinds[of].mSeen[about];
			return sighting.mTick != 0 && sighting.mTick + within > mMeetingTick;
		}

		bool Game::canHaveWalked(int from, int to, uint32_t ticks) const
		{
			if (from < 0 || to < 0 || areNeighbors(from, to))
				return true;
			const float way = getWayLength((float)at(from % getMap().mPerDeck, ROOM_WIDTH / 2), from / getMap().mPerDeck, (float)at(to % getMap().mPerDeck, ROOM_WIDTH / 2), to / getMap().mPerDeck);
			return (way - (float)ROOM_WIDTH) <= (float)ticks * TOP_SPEED;		// From one edge to the other is enough
		}

		bool Game::isCloseToIt(int room) const
		{
			return mMeetingPlace >= 0 && room >= 0 && (room == mMeetingPlace || areNeighbors(room, mMeetingPlace) || canHaveWalked(room, mMeetingPlace, 2 * TICKS));
		}

		const Note* Game::findNote(int of, int about, int room, uint32_t within) const
		{
			const std::vector<Note>& notes = mMinds[of].mNotes[about];
			for (size_t k = notes.size(); k > 0; --k)
			{
				const Note& note = notes[k - 1];
				if (note.mTick + within < mMeetingTick)
					break;
				if (note.mRoom == room || note.mHeading == room)
					return &note;
			}
			return nullptr;
		}

		void Game::look(int bot)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const float eyes = mMinds[bot].mTraits.mEyes;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Sighting& sighting = mind.mSeen[k];
				bool isFake = false;
				const Player* const seen = (k == bot || mPlayers[k].mIsOut) ? nullptr : findSeen(bot, k, isFake);
				if (nullptr == seen || randomFloat() > eyes)
				{
					sighting.mTogether = std::max(sighting.mTogether - 2, 0);
					continue;
				}
				const Player& other = *seen;
				if (other.mTampers && !player.mIsSpy)		// (A glitch notices that, too)
				{
					// What are they doing there? The more somebody is trusted, the longer it takes to believe it
					const int before = mind.mTamperTicks[k];
					mind.mTamperTicks[k] += 8;
					const int needed = 24 + (int)((1.0f - mind.mSuspicion[k]) * 40.0f);
					if (before < needed && mind.mTamperTicks[k] >= needed)
					{
						suspect(bot, k, 0.10f + 0.65f * mind.mSuspicion[k]);
						mind.mTamperRoom[k] = (int8_t)other.getRoom();
					}
				}
				else
					mind.mTamperTicks[k] = 0;
				if (other.mStation >= 0 || other.mRepairs)
					mind.mSeenWork[k] = true;
				else
					mind.mIdleTicks[k] += 8;
				sighting.mTick = mTick;
				sighting.mRoom = (int8_t)other.getRoom();
				if (player.mWatch == 0)
					sighting.mTogether = std::min(sighting.mTogether + 8, 20 * TICKS);
			}
			if (isHunter(bot))
				study(bot);
			if (mind.mPlan == Plan::REPORT || player.mVent >= 0)
				return;
			for (const Capsule& capsule : mCapsules)
			{
				if (capsule.mIsOld || !canSeePlace(bot, capsule.mX, capsule.mDeck) || randomFloat() > eyes * 0.6f)		// Everybody knows about the old ones
					continue;
				// Easy to miss for somebody who's busy, or looks the other way
				const float way = capsule.mX - player.mX;
				if (player.mWatch == 0 && std::fabs(way) > ((player.mStation >= 0) ? 50.0f : ((way > 0.0f) == player.mToRight) ? 130.0f : 50.0f))
					continue;
				// In a hurry, one runs past it, too. It's decided once each time they come by, not over and over again
				uint32_t luck = (mSetup.mSeed ^ (capsule.mTick * 2654435761u)) + (uint32_t)bot * 40503u + mTick / (6 * TICKS) * 69069u;
				luck ^= luck >> 15;
				luck *= 2246822519u;
				luck ^= luck >> 13;
				if (std::fabs(way) > 14.0f && player.mWatch == 0 && (float)(luck % 1000) * 0.001f > 0.25f + eyes * 0.5f)
					continue;
				if (isHunter(bot))
				{
					// Not a good idea right after it, but later on it looks innocent
					if (mTick - capsule.mTick < 6 * TICKS || random(30) != 0)
						continue;
				}
				if (player.mRole == Role::JESTER && mind.mLoitered < (int)mCapsules.size() && player.mStation < 0)
				{
					// Doesn't tell anybody. How suspicious!
					mind.mLoitered = (int)mCapsules.size();
					if (mind.mTactic == Tactic::LOITERER || random(3) == 0)
					{
						mind.mLoiter = (9 + (int)random(8)) * TICKS;
						mind.mLoiterX = capsule.mX;
						mind.mLoiterDeck = capsule.mDeck;
					}
				}
				if (mind.mLoiter > 0)
					return;
				mind.mPlan = Plan::REPORT;
				mind.mGoalX = capsule.mX;
				mind.mGoalDeck = capsule.mDeck;
				mind.mPlanTicks = 15 * TICKS;
				mind.mPause = 10 + (int)random(25);
				cancelWork(bot);
				return;
			}
		}

		void Game::study(int spy)
		{
			Mind& mind = mMinds[spy];
			const Player& player = mPlayers[spy];
			int around = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
				around += (k != spy && !mPlayers[k].mIsOut && !isFriend(spy, k) && mind.mSeen[k].mTick == mTick) ? 1 : 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == spy || mPlayers[k].mIsOut || isFriend(spy, k) || mind.mSeen[k].mTick != mTick)
					continue;
				const Player& other = mPlayers[k];
				mind.mLoner[k] += ((around == 1 ? 1.0f : 0.0f) - mind.mLoner[k]) * 0.01f;
				// On the move, and they come along
				const float way = player.mX - other.mX;
				const bool follows = (std::fabs(way) < 110.0f && other.getDeck() == player.getDeck() && std::fabs(player.mSpeedX) > 0.5f && player.mSpeedX * other.mSpeedX > 0.0f && player.mSpeedX * way > 0.0f);
				// Whoever stays close all the time and doesn't say anything bad seems to like them
				if (mind.mSeen[k].mTogether > 8 * TICKS)
					bond(spy, k, 0.0006f);
				if (follows)
					mind.mTrails[k] = std::min(mind.mTrails[k] + 0.03f, 1.0f);
				else
					mind.mTrails[k] *= 0.998f;
			}
		}

		int Game::getWitness(int spy, int victim, int& outCount) const
		{
			// Whom they've noticed around here just now. Somebody they've missed can still catch them in the act
			int witness = -1;
			outCount = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == spy || k == victim || other.mIsOut || isFriend(spy, k) || (isAbsorbed(k) && !mPlayers[k].mIsHuman))
					continue;
				const uint32_t tick = mMinds[spy].mSeen[k].mTick;
				if ((mPlayers[spy].mIsHuman ? !canSee(spy, k) : (tick == 0 || tick + 45 < mTick)) || (!canSee(k, spy) && !canSee(k, victim) && std::fabs(other.mX - mPlayers[spy].mX) > 260.0f))
					continue;
				witness = k;
				++outCount;
			}
			if (witness < 0 && !mPlayers[spy].mIsHuman && mMinds[spy].mTraits.mEyes > 0.6f && getCamAt(mPlayers[spy].getRoom()) >= 0 && areCamsOn())
				++outCount;							// The red light on the camera! Not now
			return witness;
		}

		int Game::getDanger(int spy, int victim) const
		{
			const Player& player = mPlayers[spy];
			const int room = player.getRoom();
			int danger = (room == getMap().mHall) ? 3 : areNeighbors(room, getMap().mHall) ? 1 : 0;
			// Whom have they just seen around here? They only know about those
			int around = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Sighting& seen = mMinds[spy].mSeen[k];
				if (k == spy || k == victim || mPlayers[k].mIsOut || isFriend(spy, k) || seen.mTick == 0 || seen.mTick + 9 * TICKS < mTick)
					continue;
				around += (seen.mRoom == room) ? 3 : areNeighbors(seen.mRoom, room) ? 1 : 0;
				// Somebody busy next to them doesn't notice a thing. But they'd stumble over the capsule a moment later
				if (isAbsorbed(k) && seen.mTick + 3 * TICKS >= mTick && mPlayers[k].getDeck() == player.getDeck() && std::fabs(mPlayers[k].mX - player.mX) < 300.0f)
					around += 3;
			}
			danger += std::min(around, 8);
			if (getCamAt(room) >= 0 && areCamsOn())
				danger += 2;
			// Behind shut doors or in the dark, nobody sees it. And with a vent, they're gone in no time
			if (mDoorTicks[room] > TICKS)
				danger -= 3;
			if (mSabotage == Sabotage::LIGHTS)
				danger -= 2;
			if (player.mIsSpy && hasVent(room))
				danger -= 1;
			if (!areNeighbors(room, room - 1) || !areNeighbors(room, room + 1))
				danger -= 1;							// Only one way in
			return danger;
		}

		void Game::chooseStyle(int bot)
		{
			Mind& mind = mMinds[bot];
			mind.mFriend = -1;
			mind.mStyle = (Style)random((mPlayers[bot].mIsSpy && mPlayers[bot].mHackTicks == 0) ? (uint32_t)Style::_NUM : (uint32_t)NUM_CREW_STYLES);
			if (mPlayers[bot].mRole == Role::JESTER)
			{
				// Still there, so the last one hasn't worked
				const int before = (int)mind.mTactic;
				mind.mTactic = (before == 0) ? (Tactic)(1 + random((uint32_t)Tactic::_NUM - 1)) : (Tactic)(1 + (before - 1 + 1 + random((uint32_t)Tactic::_NUM - 2)) % ((int)Tactic::_NUM - 1));
				mind.mStyle = Style::PLAIN;			// Nobody's shadow all the time, that would be too obvious
				mind.mNextOdd = mTick + (12 + random(25)) * TICKS;
			}
		}

		int Game::chooseFriend(int bot)
		{
			// Somebody they like (or who likes them, if they're a spy). It stays the same one as long as possible
			Mind& mind = mMinds[bot];
			if (mind.mFriend >= 0 && !mPlayers[mind.mFriend].mIsOut && mind.mSuspicion[mind.mFriend] < 0.5f)
				return mind.mFriend;
			mind.mFriend = -1;
			float best = 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || (mPlayers[bot].mIsSpy && mPlayers[k].mIsSpy))
					continue;
				const float value = (mPlayers[bot].mIsSpy ? mind.mBonds[k] : -mind.mSuspicion[k]) + randomFloat() * 0.6f;
				if (mind.mFriend < 0 || value > best)
				{
					mind.mFriend = k;
					best = value;
				}
			}
			return mind.mFriend;
		}

		void Game::bond(int spy, int who, float change)
		{
			if (spy < 0 || who < 0 || spy == who || !mPlayers[spy].mIsSpy)
				return;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				// A friend of one of them is useful for the other one, too
				if (mPlayers[k].mIsSpy)
					mMinds[k].mBonds[who] = clampTo(mMinds[k].mBonds[who] + ((k == spy) ? change : (change * 0.8f)), -1.0f, 1.0f);
			}
		}

		bool Game::isSpared(int spy, int victim) const
		{
			// Only as long as there are others
			int others = 0;
			int bots = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == victim || k == spy || mPlayers[k].mIsOut || isFriend(spy, k))
					continue;
				++others;
				bots += mPlayers[k].mIsHuman ? 0 : 1;
			}
			if (mPlayers[spy].mLover == victim)
				return true;
			if (others - 1 <= countActive(true))
				return false;
			if (mPlayers[victim].mIsHuman && mTotalCaptures == 0 && bots > 0)
				return true;				// It's no fun to be the very first one
			return victim == mMinds[spy].mFriend || mMinds[spy].mBonds[victim] >= 0.35f;
		}

		int Game::getPartner(int spy, int witness) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == spy || !other.mIsSpy || other.mIsOut || other.mIsHuman || other.mCooldown > 0 || other.mVent >= 0 || !other.mOnGround)
					continue;
				if (other.getDeck() == mPlayers[witness].getDeck() && std::fabs(other.mX - mPlayers[witness].mX) <= CAPTURE_REACH && canSee(k, witness))
					return k;
			}
			return -1;
		}

		Input Game::getWay(int index, int station) const
		{
			bool there = false;
			return walkTo(index, (float)getMap().mStations[station].mX, getMap().mStations[station].mRoom / getMap().mPerDeck, there, getMap().mStations[station].mY);
		}

		void Game::goToStation(int bot, int station)
		{
			mMinds[bot].mGoalStation = station;
			mMinds[bot].mGoalX = (float)getMap().mStations[station].mX;
			mMinds[bot].mGoalDeck = getMap().mStations[station].mRoom / getMap().mPerDeck;
		}

		Input Game::walkTo(int bot, float x, int deck, bool& outThere, int height) const
		{
			const Player& player = mPlayers[bot];
			Input input;
			outThere = false;
			if (player.mIsOut)
			{
				const float dx = x - player.mX;
				const float dy = (float)(deck * DECK_HEIGHT + height - 24) - player.mY;
				input.mMove = (dx > 6.0f) ? 1 : (dx < -6.0f) ? -1 : 0;
				input.mDown = (dy > 6.0f);
				input.mUp = (dy < -6.0f);
				outThere = (std::fabs(dx) < 16.0f && std::fabs(dy) < 20.0f);
				return input;
			}
			if (!player.mOnGround)
			{
				// Straight up and down through a shaft
				input.mJumpHeld = true;
				if (player.mRolling && !player.mSprung && std::fabs(player.mSpeedX) > 0.8f)
					input.mMove = (player.mSpeedX > 0.0f) ? 1 : -1;			// ... unless it's just a hop
				return input;
			}
			const int here = player.getDeck();
			const bool onFloor = ((int)player.mY == getFloor(here, player.mX));
			const Platform* platform = (deck == here && height != FLOOR_Y) ? findPlatform(deck, x, height) : nullptr;
			const bool isUp = (nullptr != platform && isOn(*platform, player));
			if (!onFloor && !isUp)
			{
				input.mDown = true;			// Off that platform
				return input;
			}
			float goal = x;
			float reach = 8.0f;
			bool up = false;
			bool down = false;
			if (nullptr != platform && !isUp)
			{
				// Right below it, and then up there
				const float left = (float)at(platform->mRoom % getMap().mPerDeck, platform->mX);
				goal = clampTo(player.mX, left + 16.0f, left + (float)platform->mWidth - 16.0f);
				reach = 12.0f;
			}
			const Link* link = nullptr;
			if (!isUp)
				findWay(bot, player.mX, here, x, deck, link);
			if (nullptr != link)
			{
				platform = nullptr;
				goal = link->mX;
				up = link->mUp;
				down = !up;
				reach = 12.0f;
			}
			const float distance = goal - player.mX;
			const float brakes = player.mSpeedX * player.mSpeedX / (2.0f * getBraking(player.getRoom(), true));
			if (std::fabs(distance) <= reach)
			{
				if (std::fabs(player.mSpeedX) < 0.6f)
				{
					input.mUp = up;
					input.mDown = down;
					input.mJump = input.mJumpHeld = (nullptr != platform && !isUp);
					outThere = (!up && !down && !input.mJump);
				}
				return input;
			}
			const bool toRight = (distance > 0.0f);
			const bool isMoving = (player.mSpeedX != 0.0f && (player.mSpeedX > 0.0f) == toRight);
			if (!isMoving || std::fabs(distance) > brakes + 2.0f)
				input.mMove = toRight ? 1 : -1;
			return input;
		}

		bool Game::lookAround(int bot)
		{
			Mind& mind = mMinds[bot];
			if (random((mind.mStyle == Style::WATCHER) ? 7 : 16) == 0)
			{
				// What are the others doing?
				int watching = 0;
				for (const Player& other : mPlayers)
					watching += (other.mWatch != 0) ? 1 : 0;
				const bool atCams = (mSabotage != Sabotage::COMMS && random(5) < 3);
				if (watching < 2)
				{
					mind.mPlan = Plan::WATCH;
					mind.mGoalX = (float)(atCams ? getLookout().mCamsX : getLookout().mScopeX);
					mind.mGoalDeck = (atCams ? getLookout().mCamsRoom : getLookout().mScopeRoom) / getMap().mPerDeck;
					return true;
				}
			}
			if (mSabotage != Sabotage::COMMS && random(15) == 0)
			{
				// Is everybody still there?
				mind.mPlan = Plan::VITALS;
				mind.mGoalX = (float)getMap().mVitalsX;
				mind.mGoalDeck = getMap().mVitalsRoom / getMap().mPerDeck;
				return true;
			}
			return false;
		}

		int Game::chooseBreak()
		{
			// After something's done: off right away, a short moment, or a longer look around. The same for everybody, spies as well
			const int kind = (int)random(20);
			return (kind < 4) ? (4 + (int)random(16)) : (kind < 15) ? (20 + (int)random(80)) : (kind < 19) ? (90 + (int)random(100)) : (180 + (int)random(150));
		}

		int Game::getHurry() const
		{
			// The hunters can see the bar as well. Once the others have nearly made it, there's no time left for the perfect moment
			const int percent = getWorkPercent();
			return ((percent >= 40) ? 1 : 0) + ((percent >= 65) ? 1 : 0) + ((percent >= 85) ? 1 : 0);
		}

		bool Game::isAnnoying(Work work)
		{
			return (work == Work::CARD || work == Work::FISH || work == Work::DIG || work == Work::UPDATE || work == Work::CRANE || work == Work::SCAN);
		}

		int Game::getNumJobs() const
		{
			if (mSetup.mJobs > 0)
				return mSetup.mJobs;
			// The more hunters there are, the more has to be done before they have lost
			const int count = (int)mPlayers.size();
			return (count >= 15) ? 8 : 7;
		}

		int Game::getWorkTicks(int index, int station)
		{
			// It hangs or breaks off for the others, too, and nobody gets that card through the first time
			if (getMap().mStations[station].mWork == Work::LOAD)
				return LOAD_TICKS + (int)random(TICKS) + ((random(3) == 0) ? (4 * TICKS) : 0);
			if (isAnnoying(getMap().mStations[station].mWork))
			{
				int ticks = 3 * TICKS;
				for (int tries = 0; tries < 7 && random(10) < 7; ++tries)
					ticks += 5 * TICKS / 2 + (int)random(TICKS);
				return ticks;
			}
			return (int)((5.0f + randomFloat() * 4.0f) * (float)TICKS / mMinds[index].mTraits.mWork * ((getNumPlayers() >= 20) ? 1.8f : (getNumPlayers() >= 15) ? 1.5f : 1.2f));		// That many of them get in each other's way
		}

		int Game::chooseJob(int bot)
		{
			const Player& player = mPlayers[bot];
			const Mind& mind = mMinds[bot];
			// The nearest job, but not always; the others would know where to wait
			int best = -1;
			float bestWay = 0.0f;
			for (size_t k = 0; k < player.mJobs.size(); ++k)
			{
				if (player.mJobs[k].mDone)
					continue;
				const Station& station = getMap().mStations[player.mJobs[k].mStation];
				float way = getWayLength(player.mX, player.getDeck(), (float)station.mX, station.mRoom / getMap().mPerDeck) + (float)random(500);
				if (mind.mStyle == Style::FRIEND && mind.mFriend >= 0 && mind.mSeen[mind.mFriend].mRoom == station.mRoom)
					way -= 500.0f;
				if (best < 0 || way < bestWay)
				{
					best = (int)k;
					bestWay = way;
				}
			}
			return best;
		}

		void Game::stroll(int bot, Input& way)
		{
			// Nobody walks in a straight line all the time
			const Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			if (player.mIsOut || !player.mOnGround || way.mMove == 0 || way.mJump || way.mUp || way.mDown || player.mHackTicks > 0 || std::fabs(player.mSpeedX) < 1.0f)
				return;
			if (mind.mHops == 0)
				mind.mHops = 500 + (int)random(1600);
			if (random((uint32_t)mind.mHops) == 0)
			{
				// Not onto a spring by accident
				bool isFree = ((int)player.mY == getFloor(player.getDeck(), player.mX));
				for (const Shaft& shaft : getMap().mShafts)
					isFree = isFree && (std::abs(shaft.mDeck - player.getDeck()) > 1 || (std::fabs((float)shaft.mSpringX - player.mX) > 110.0f && std::fabs((float)shaft.mTrapX - player.mX) > 110.0f));
				if (isFree)
					way.mJump = way.mJumpHeld = true;
				return;
			}
			if (mind.mPlan != Plan::WORK && mind.mPlan != Plan::WANDER && mind.mPlan != Plan::TRICK && mind.mPlan != Plan::WATCH && mind.mPlan != Plan::VITALS)
				return;
			if (random(1100) == 0)
				mind.mPause = 12 + (int)random(60);				// Was there something?
			else if (random(2200) == 0)
				mind.mPlan = Plan::IDLE;						// Oh, something else first
		}

		bool Game::joinsRepair(int spy) const
		{
			// Whoever only stands next to it doesn't look good. But why help if nobody would know?
			int watching = 0;
			bool isAtIt = false;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == spy || mPlayers[k].mIsOut || isFriend(spy, k) || isAbsorbed(k) || !canSee(spy, k))
					continue;
				++watching;
				isAtIt = isAtIt || mPlayers[k].mRepairs;
			}
			const uint32_t mood = (mSetup.mSeed + (uint32_t)spy * 7919u + (uint32_t)mTotalCaptures * 104729u + mTick / (20 * TICKS) * 31337u) * 2654435761u >> 16;
			return isAtIt ? (mood % 10 < 9) : (watching > 0) ? (mood % 10 < ((mSabotage == Sabotage::ENGINE) ? 4u : 7u)) : (mood % 10 < 3);
		}

		bool Game::hasChance(int spy) const
		{
			// Exactly one of the others is around, and nobody else would see it
			if (mPlayers[spy].mCooldown > 0 || mMinds[spy].mCareful != 0)
				return false;
			int count = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == spy || mPlayers[k].mIsOut || isFriend(spy, k) || !canSee(spy, k))
					continue;
				if (++count > 1 || isSpared(spy, k))
					return false;
			}
			return count == 1;
		}

		void Game::choosePlan(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			mind.mPlanTicks = 40 * TICKS;
			mind.mJob = -1;
			const Personality& personality = mMinds[bot].mTraits;
			const bool hasEscorted = (mind.mPlan == Plan::ESCORT);

			if (!player.mIsOut)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// Whoever has seen it goes and tells everyone
					if (mind.mCertain[k] && !mPlayers[k].mIsOut && player.mCalls > 0 && mSabotage != Sabotage::ENGINE && mPhaseTicks > 40 * TICKS)		// Let everybody get some work done first
					{
						mind.mPlan = Plan::BUTTON;
						mind.mGoalX = (float)getMap().mButtonX;
						mind.mGoalDeck = getMap().mHall / getMap().mPerDeck;
						return;
					}
				}
				if (lookAround(bot))
					return;
				if (mSabotage != Sabotage::NONE)
				{
					// The nearest ones go there, and more of them if it's urgent
					const int room = getRepairRoom(mSabotage);
					const auto getWay = [&](const Player& someone)
					{
						return getWayLength(someone.mX, someone.getDeck(), (float)getRepairX(mSabotage), room / getMap().mPerDeck);
					};
					int nearer = 0;
					for (int k = 0; k < getNumPlayers(); ++k)
						nearer += (k != bot && !mPlayers[k].mIsOut && !mPlayers[k].mIsHuman && getWay(mPlayers[k]) < getWay(player)) ? 1 : 0;
					if (nearer < ((mSabotage == Sabotage::ENGINE) ? 4 : 2))
					{
						mind.mPlan = Plan::REPAIR;
						mind.mGoalX = (float)getRepairX(mSabotage);
						mind.mGoalDeck = room / getMap().mPerDeck;
						return;
					}
				}
			}

			if (!player.mIsOut && mind.mMeetAt >= 0)
			{
				// As agreed
				const int room = mind.mMeetAt;
				mind.mMeetAt = -1;
				mind.mPlan = Plan::WANDER;
				mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
				mind.mGoalDeck = room / getMap().mPerDeck;
				return;
			}
			if (!player.mIsOut && player.mRole != Role::NONE && chooseRolePlan(bot, hasEscorted))
				return;
			if (!player.mIsOut && mind.mStyle != Style::PLAIN && mind.mEager == 0 && !hasEscorted && random(3) == 0)
			{
				// Together with a friend, or after somebody who's up to something
				int other = -1;
				if (mind.mStyle == Style::FRIEND)
					other = chooseFriend(bot);
				else
				{
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && !mPlayers[k].mIsOut && mind.mSuspicion[k] > ((other < 0) ? 0.45f : mind.mSuspicion[other]))
							other = k;
					}
				}
				// Not if both would only wait for each other
				if (other >= 0 && !(mMinds[other].mPlan == Plan::ESCORT && !mPlayers[other].mIsHuman) && mind.mSeen[other].mTick != 0 && mTick - mind.mSeen[other].mTick < 6 * TICKS)
				{
					mind.mPlan = Plan::ESCORT;
					mind.mGap = 34.0f + (float)random(70);
					mind.mTarget = other;
					mind.mPlanTicks = (7 + (int)random(9)) * TICKS;
					return;
				}
			}

			if (player.mRole == Role::ENGINEER && !player.mIsOut && player.mSkillTicks == 0 && !isBlocked(bot) && random(7) == 0)
			{
				// The quick way
				int best = 0;
				for (int k = 1; k < getMap().mVents.mCount; ++k)
				{
					const auto getWay = [&](const Vent& vent)  { return getWayLength(player.mX, player.getDeck(), (float)vent.mX, vent.mRoom / getMap().mPerDeck); };
					if (getWay(getMap().mVents[k]) < getWay(getMap().mVents[best]))
						best = k;
				}
				mind.mPlan = Plan::LURK;
				mind.mTarget = best;
				mind.mGoalX = (float)getMap().mVents[best].mX;
				mind.mGoalDeck = getMap().mVents[best].mRoom / getMap().mPerDeck;
				return;
			}

			int best = chooseJob(bot);
			if (mind.mEager > 0)
				--mind.mEager;
			else if (best >= 0 && !player.mIsOut && randomFloat() >= 0.55f + personality.mWork * 0.12f)
				best = -1;
			if (best >= 0)
			{
				mind.mPlan = Plan::WORK;
				mind.mJob = best;
				goToStation(bot, player.mJobs[best].mStation);
				return;
			}
			mind.mPlan = Plan::WANDER;
			const int room = randomRoom();
			mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
			mind.mGoalDeck = room / getMap().mPerDeck;
		}

		bool Game::goAfter(int bot, int who, int seconds)
		{
			Mind& mind = mMinds[bot];
			if (who < 0 || mPlayers[who].mIsOut || mind.mSeen[who].mTick == 0 || mTick - mind.mSeen[who].mTick >= 6 * TICKS || (mMinds[who].mPlan == Plan::ESCORT && !mPlayers[who].mIsHuman))
				return false;
			mind.mPlan = Plan::ESCORT;
			mind.mGap = 34.0f + (float)random(70);
			mind.mTarget = who;
			mind.mPlanTicks = seconds * TICKS;
			mind.mTailed |= 1u << who;
			return true;
		}

		bool Game::chooseRolePlan(int bot, bool hasEscorted)
		{
			// What somebody with that role would want to do next. Most of the time there's nothing, and then they're like everybody else
			const Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			if (isBlocked(bot) && player.mRole != Role::JESTER)
				return false;
			// The best one of those they've just seen
			const auto find = [&](auto getValue, float least)
			{
				int best = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == bot || mPlayers[k].mIsOut || isFriend(bot, k) || mind.mSeen[k].mTick == 0 || mTick - mind.mSeen[k].mTick >= 6 * TICKS)
						continue;
					const float value = getValue(k);
					if (value > least)
					{
						least = value;
						best = k;
					}
				}
				return best;
			};
			const bool isReady = (player.mSkillTicks < 3 * TICKS && player.mActiveTicks == 0);
			switch (player.mRole)
			{
				case Role::JESTER:
				{
					// Works like everybody else, and now and then there's something about them that's a bit odd
					if (mTick < mind.mNextOdd)
						return false;
					const int near = find([&](int k) { return ((mind.mTailed >> k) & 1) ? 0.0f : (0.1f + randomFloat()); }, 0.05f);
					if (near < 0)
						return false;				// Nobody would see it
					mind.mNextOdd = mTick + (28 + random(30)) * TICKS;
					if (mind.mTactic == Tactic::SHADOW || random(4) == 0)
						return goAfter(bot, near, 4 + (int)random(4));		// Never the same one twice, and not for long
					if (random(2) == 0)
					{
						// What are they doing at that vent?
						int best = -1;
						float bestWay = 700.0f;
						for (int k = 0; k < getMap().mVents.mCount; ++k)
						{
							const Vent& vent = getMap().mVents[k];
							const float way = getWayLength(player.mX, player.getDeck(), (float)vent.mX, vent.mRoom / getMap().mPerDeck);
							if (way < bestWay)
							{
								best = k;
								bestWay = way;
							}
						}
						if (best >= 0)
						{
							mind.mLoiter = (3 + (int)random(3)) * TICKS;
							mind.mLoiterX = (float)getMap().mVents[best].mX;
							mind.mLoiterDeck = getMap().mVents[best].mRoom / getMap().mPerDeck;
							return false;
						}
					}
					// Or turns around and goes away, as if they had seen a ghost
					const int room = randomRoom();
					mind.mPlan = Plan::WANDER;
					mind.mPlanTicks = 9 * TICKS;
					mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
					mind.mGoalDeck = room / getMap().mPerDeck;
					return true;
				}
				case Role::SHERIFF:
					// Not out of sight anymore, until it's clear
					return !hasEscorted && isReady && goAfter(bot, find([&](int k) { return mind.mCertain[k] ? 2.0f : mind.mSuspicion[k]; }, 0.45f), 8 + (int)random(6));
				case Role::HUNTSMAN:
					// With proof, nothing else matters anymore. Without it, somebody who's a bit suspicious
					if (player.mHasProof)
						return goAfter(bot, find([&](int k) { return (k == player.mPrey) ? 2.0f : 0.0f; }, 0.45f), 14 + (int)random(6));
					return !hasEscorted && isReady && player.mPrey < 0 && goAfter(bot, find([&](int k) { return mind.mSuspicion[k]; }, 0.25f), 6 + (int)random(6));
				case Role::TRACKER:
					return !hasEscorted && player.mTracks < 0 && goAfter(bot, find([&](int k) { return mind.mSuspicion[k]; }, 0.25f), 6 + (int)random(5));
				case Role::DETECTIVE:
					// There's something to compare with, so it's about who's next
					return !hasEscorted && isReady && player.mScene >= 0 && goAfter(bot, find([&](int k) { return mind.mSuspicion[k] + (((mind.mTailed >> k) & 1) ? 0.0f : 0.25f); }, 0.20f), 6 + (int)random(5));
				case Role::MEDIC:
					// Those who are worth the most to the others
					return !hasEscorted && isReady && player.mUses > 0 && random(2) == 0 && goAfter(bot, find([&](int k) { return ((mMinds[k].mRoleClaim == Role::SHERIFF || mMinds[k].mRoleClaim == Role::DETECTIVE) ? 0.9f : 0.5f) - mind.mSuspicion[k]; }, 0.25f), 6 + (int)random(4));
				case Role::VETERAN:
				{
					// All alone, somewhere quiet. If somebody follows, that's their problem
					if (!isReady || player.mUses <= 0 || random(4) != 0)
						return false;
					const int room = randomRoom();
					mind.mPlan = Plan::WANDER;
					mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
					mind.mGoalDeck = room / getMap().mPerDeck;
					return true;
				}
				case Role::HYPNOTIST:
				case Role::MORPHLING:
				{
					// A friendly walk together, while there's nothing else to do
					if (!isReady || player.mCooldown < 6 * TICKS || (player.mRole == Role::MORPHLING && player.mSample >= 0) || random(2) == 0)
						return false;
					return goAfter(bot, find([&](int k) { return ((player.mRole == Role::HYPNOTIST) && mPlayers[k].mHypnotized) ? 0.0f : (0.1f + randomFloat()); }, 0.05f), 5 + (int)random(5));
				}
				case Role::BOMBER:
				{
					if (!isReady || player.mCooldown > 3 * TICKS || random(3) == 0)
						return false;
					const int crowd = chooseCrowd(bot, mind.mBodyRoom);
					if (crowd < 0)
						return false;
					blendIn(bot, crowd);
					return true;
				}
				default:
					return false;
			}
		}

		void Game::blendIn(int bot, int room)
		{
			// Stands at one of the stations there and looks busy, or just strolls in
			Mind& mind = mMinds[bot];
			int station = -1;
			int count = 0;
			for (int k = 0; k < getMap().mStations.mCount; ++k)
			{
				if (getMap().mStations[k].mRoom == room && k != mind.mLastStation && random(++count) == 0)
					station = k;
			}
			mind.mPlanTicks = 14 * TICKS;
			if (station >= 0)
			{
				mind.mPlan = Plan::WORK;
				goToStation(bot, station);
				return;
			}
			mind.mPlan = Plan::WANDER;
			mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
			mind.mGoalDeck = room / getMap().mPerDeck;
		}

		void Game::chooseSpyPlan(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			mind.mPlanTicks = 14 * TICKS;
			mind.mTarget = -1;
			mind.mJob = -1;
			if (player.mRole != Role::NONE && chooseRolePlan(bot, false))
				return;
			if (player.mIsSpy && player.mCalls > 0 && player.mCooldown > 6 * TICKS && mPhaseTicks > 45 * TICKS && mSabotage == Sabotage::NONE && random(45) == 0)
			{
				// Whoever calls a meeting must be one of the good ones, mustn't they?
				mind.mPlan = Plan::BUTTON;
				mind.mPlanTicks = 30 * TICKS;
				mind.mGoalX = (float)getMap().mButtonX;
				mind.mGoalDeck = getMap().mHall / getMap().mPerDeck;
				return;
			}
			if (player.mCooldown > 4 * TICKS && lookAround(bot))
				return;				// Nothing to do yet, so why not
			if (mind.mStyle == Style::FRIEND || mind.mStyle == Style::WATCHER)
			{
				// Most of the time they're somebody's shadow, and look like a good friend
				// But only for a while, and then they're off to do something else. Always the same one behind you, who wouldn't wonder?
				const int other = (mTick >= mind.mNextOdd && (player.mCooldown > 4 * TICKS || random(4) == 0)) ? chooseFriend(bot) : -1;
				if (other >= 0 && mind.mSeen[other].mTick != 0 && mTick - mind.mSeen[other].mTick < 8 * TICKS)
				{
					mind.mPlan = Plan::ESCORT;
					mind.mGap = 34.0f + (float)random(70);
					mind.mTarget = other;
					mind.mPlanTicks = (5 + (int)random(6)) * TICKS;
					mind.mNextOdd = mTick + mind.mPlanTicks + (16 + random(16)) * TICKS;
					if (random(2) == 0)
						mind.mFriend = -1;				// And then with somebody else
					return;
				}
			}
			if (mind.mStyle == Style::LURKER && player.mCooldown < 6 * TICKS && random(4) != 0)
			{
				// To the nearest vent, and then wait in there
				int best = 0;
				float bestWay = 0.0f;
				for (int k = 0; k < getMap().mVents.mCount; ++k)
				{
					const float way = getWayLength(player.mX, player.getDeck(), (float)getMap().mVents[k].mX, getMap().mVents[k].mRoom / getMap().mPerDeck) + (float)random(600);
					if (k == 0 || way < bestWay)
					{
						best = k;
						bestWay = way;
					}
				}
				mind.mPlan = Plan::LURK;
				mind.mPlanTicks = 20 * TICKS;
				mind.mTarget = best;
				mind.mGoalX = (float)getMap().mVents[best].mX;
				mind.mGoalDeck = getMap().mVents[best].mRoom / getMap().mPerDeck;
				return;
			}
			if (mind.mStyle == Style::SABOTEUR && mSabotage == Sabotage::LIGHTS && random(3) != 0)
			{
				// Everybody who wants to repair it has to come by here
				mind.mPlan = Plan::WANDER;
				mind.mGoalX = (float)(getRepairX(mSabotage) + 60 + (int)random(220));
				mind.mGoalDeck = getRepairRoom(mSabotage) / getMap().mPerDeck;
				return;
			}
			const bool isPatient = (mind.mStyle == Style::PATIENT && mTotalCaptures > 0 && random(3) != 0);
			if (player.mCooldown < 4 * TICKS && mind.mCareful == 0 && !isPatient)
			{
				// Somebody who's alone
				int best = -1;
				int bestCompany = 0;
				float bestWay = 0.0f;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Player& other = mPlayers[k];
					if (k == bot || other.mIsOut || isFriend(bot, k) || (isSpared(bot, k) && random(8) != 0))
						continue;
					int company = 0;
					for (int i = 0; i < getNumPlayers(); ++i)
						company += (i != k && i != bot && !mPlayers[i].mIsOut && !mPlayers[i].mIsSpy && mind.mSeen[i].mTick + 5 * TICKS > mTick && mind.mSeen[i].mTick != 0 && mind.mSeen[i].mRoom == mind.mSeen[k].mRoom) ? 1 : 0;
					if (company == 1)
					{
						// With the other spy around, two of them aren't a problem
						for (int i = 0; i < getNumPlayers(); ++i)
							company -= (i != bot && mPlayers[i].mIsSpy && !mPlayers[i].mIsOut && canSee(bot, i) && mPlayers[i].mCooldown < 3 * TICKS && company > 0) ? 1 : 0;
					}
					// They don't know where everyone is, so only by what they saw lately. Those far away are a guess
					const bool known = canSee(bot, k) || (mind.mSeen[k].mTick != 0 && mTick - mind.mSeen[k].mTick < 8 * TICKS);
					float way = known ? getWayLength(player.mX, player.getDeck(), other.mX, other.getDeck()) : (700.0f + (float)random(500));
					way += (float)(company * 900) + (float)random(300) - mind.mTrails[k] * 200.0f - mind.mLoner[k] * 150.0f;
					way += mind.mBonds[k] * 1100.0f;			// Those who believe them are worth a lot, and those who don't are a problem
					if (k == mind.mLastTarget)
						way += 1200.0f;						// Not always after the same one
					if (best < 0 || way < bestWay)
					{
						best = k;
						bestCompany = company;
						bestWay = way;
					}
				}
				const int crowd = (best >= 0 && bestCompany >= 2 && player.mIsSpy && random(4) != 0) ? chooseCrowd(bot, mind.mBodyRoom) : -1;
				if (crowd >= 0)
				{
					// Nobody's alone right now. So be one of them, and see who leaves first
					blendIn(bot, crowd);
					return;
				}
				if (best >= 0)
				{
					mind.mPlan = Plan::HUNT;
					mind.mTarget = best;
					mind.mLastTarget = best;
					return;
				}
			}
			if (mSabotage != Sabotage::NONE && random(3) != 0)
			{
				choosePlan(bot);				// Everyone goes there, so it would look odd not to
				return;
			}
			if (player.mIsSpy && ((mind.mBodyRoom >= 0 && mTick - mind.mBodyTick < 20 * TICKS) || random(4) == 0))
			{
				// An alibi: with the others, and busy
				const int crowd = chooseCrowd(bot, mind.mBodyRoom);
				if (crowd >= 0)
				{
					blendIn(bot, crowd);
					return;
				}
			}
			if (random(20) < ((getNumPlayers() >= 15) ? 14 : 10) || (mind.mStyle == Style::PATIENT && random(2) == 0))
			{
				// One of the secret jobs, not always the nearest
				int best = -1;
				float bestWay = 0.0f;
				for (const Job& trick : mTricks)
				{
					const Station& station = getMap().mStations[trick.mStation];
					const float way = getWayLength(player.mX, player.getDeck(), (float)station.mX, station.mRoom / getMap().mPerDeck) + (float)random(500);
					if (!trick.mDone && trick.mStation != mind.mLastStation && (best < 0 || way < bestWay))
					{
						best = trick.mStation;
						bestWay = way;
					}
				}
				if (best >= 0)
				{
					mind.mPlan = Plan::TRICK;
					mind.mPlanTicks = 25 * TICKS;
					goToStation(bot, best);
					return;
				}
			}
			// Does what the others do as well: a look at the cameras, or the work on the list. It's all for show
			if (lookAround(bot))
				return;
			const int job = chooseJob(bot);
			if (job >= 0 && randomFloat() < 0.55f + mind.mTraits.mWork * 0.12f)
			{
				mind.mPlan = Plan::WORK;
				mind.mPlanTicks = std::min(40 * TICKS, std::max((int)player.mCooldown, 0) + 10 * TICKS);
				goToStation(bot, player.mJobs[job].mStation);
				return;
			}
			mind.mPlan = Plan::WANDER;
			mind.mPlanTicks = 25 * TICKS;
			const int room = randomRoom();
			mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
			mind.mGoalDeck = room / getMap().mPerDeck;
		}

		Input Game::think(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			Input input;

			if (player.mRide >= 0)
				return input;
			if (player.mVent >= 0)
			{
				if (mind.mLurks)
				{
					// Until somebody walks by, all alone
					int near = 0;
					int others = 0;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						const Player& other = mPlayers[k];
						if (other.mIsOut || other.mIsSpy || other.getDeck() != player.getDeck() || std::fabs(other.mX - player.mX) > VISION)
							continue;
						++others;
						near += (std::fabs(other.mX - player.mX) < CAPTURE_REACH - 6.0f && std::fabs(other.mY - player.mY) < 40.0f && !isSpared(bot, k)) ? 1 : 0;
					}
					if (near == 1 && others == 1 && player.mCooldown == 0 && player.mVentTicks > 30 && (getDanger(bot, -1) <= 2 + mind.mHunger / HUNGER_TICKS + getHurry() || countActive(false) - 1 <= countActive(true)))
					{
						mind.mLurks = false;
						mind.mAim = 12;						// Out of nowhere
						mind.mPlan = Plan::IDLE;
						input.mUse = true;
					}
					else if (player.mVentTicks > 14 * TICKS)
						mind.mLurks = false;
					return input;
				}
				// On to another one, and out if nobody's there
				if (player.mVentTicks == 40)
					input.mMove = 1;
				else if (player.mVentTicks > 20 && player.mVentTicks < 40 && mind.mStuck < 2 && random(12) == 0)
				{
					input.mMove = (random(2) == 0) ? 1 : -1;
					++mind.mStuck;
				}
				else if (player.mVentTicks > 60 || (mind.mStuck > 0 && player.mVentTicks > 24 && player.mVentTicks < 14 * TICKS))
				{
					input.mUse = true;
					mind.mStuck = 0;
					mind.mPlan = Plan::IDLE;
					mind.mPause = 10;
				}
				return input;
			}

			if (mind.mLoiter > 0 && !player.mIsOut)
			{
				bool there = false;
				if (--mind.mLoiter == 0)
					mind.mPlan = Plan::IDLE;
				return walkTo(bot, clampTo(mind.mLoiterX + ((bot & 1) ? 16.0f : -16.0f), 20.0f, (float)(getMap().getWidth() - 20)), mind.mLoiterDeck, there, FLOOR_Y);
			}
			if (player.mHackTicks > 0 && !player.mIsOut)
				mind.mAim = 0;
			if (isHunter(bot) && !player.mIsOut)
			{
				const int victim = getVictim(bot);
				mind.mHunger = (player.mCooldown == 0) ? (mind.mHunger + 1) : 0;
				mind.mCareful = std::max(mind.mCareful - 1, 0);
				if (victim >= 0 && !mind.mStrikes && isSpared(bot, victim))
					mind.mAim = 0;
				else if (victim >= 0 && (mind.mStrikes || ((mTick + (uint32_t)bot) % 6) == 0))
				{
					int witnesses = 0;
					const int witness = getWitness(bot, victim, witnesses);
					const bool last = (countActive(false) - 1 <= countActive(true));		// Then it doesn't matter anymore
					// Not in the room where they all meet, even if it's dark, and nobody seems to look
					const int hall = getMap().mHall;
					int inHall = 0;
					for (int k = 0; k < getNumPlayers() && player.getRoom() == hall; ++k)
						inHall += (k != bot && k != victim && !mPlayers[k].mIsOut && !isFriend(bot, k) && mPlayers[k].getRoom() == hall) ? 1 : 0;
					// Two of them against two others: both at the same moment
					const bool isSudden = !mPlayers[victim].mIsHuman && (witness < 0 || !mPlayers[witness].mIsHuman);		// Humans should have a chance
					const int partner = (witnesses == 1 && witness >= 0 && isSudden) ? getPartner(bot, witness) : -1;
					mind.mStrikes = mind.mStrikes && isSudden;
					bool strikes = mind.mStrikes || (partner >= 0 && player.getRoom() != hall);		// Never in front of the others, and least of all where they all meet
					// A better place comes sooner or later. But nobody waits for it forever
					const int patience = mind.mHunger / HUNGER_TICKS + ((mind.mTraits.mEyes < 0.3f) ? 1 : 0) + getHurry();
					const bool isSafe = last || getDanger(bot, victim) <= patience;
					if (inHall > 0 && !last)
						strikes = false;
					else if (!strikes && witnesses == 0 && !isSafe)
						mind.mAim = 0;
					else if (!strikes && (last || (witnesses == 0 && mind.mCareful == 0)))
					{
						// A moment to look around. Those who take their time get caught less often, and the others have a chance to run away. Except in the dark
						mind.mAim += (mSabotage == Sabotage::LIGHTS) ? 10 : 6;
						strikes = (mind.mAim >= 40 + (int)(mMinds[bot].mTraits.mEyes * 35.0f));
					}
					else if (!strikes && witnesses > 0 && mind.mAim > 0)
					{
						// Somebody's coming! Nothing to see here...
						mind.mAim = 0;
						mind.mCareful = 3 * TICKS + (int)random(3 * TICKS);
						mind.mPlan = Plan::IDLE;
					}
					if (strikes)
					{
						mind.mStrikes = false;
						mind.mAim = 0;
						if (partner >= 0)
							mMinds[partner].mStrikes = true;
					}
					if (strikes)
					{
						input.mCapture = true;
						mind.mStuck = 0;
						if (mind.mStyle == Style::ACTOR && witnesses == 0 && !last && random(5) < 2 && mHabits[bot].mReports < 2)
						{
							// "Oh no! I've found a capsule!"
							mind.mPlan = Plan::REPORT;
							mind.mPlanTicks = 12 * TICKS;
							mind.mPause = 70 + (int)random(120);
							mind.mGoalX = mPlayers[victim].mX;
							mind.mGoalDeck = mPlayers[victim].getDeck();
							return input;
						}
						mind.mPlan = Plan::FLEE;
						mind.mPlanTicks = 7 * TICKS;
						// The vent, if it's in this room, or just away
						const int room = player.getRoom();
						int next = (random(4) != 0) ? chooseCrowd(bot, room) : -1;		// Quickly to the others, as if they had been there all the time
						if (next < 0)
							next = room;
						while (next == room)
							next = randomRoom();
						mind.mGoalX = (float)at(next % getMap().mPerDeck, 80 + (int)random(ROOM_WIDTH - 160));
						mind.mGoalDeck = next / getMap().mPerDeck;
						mind.mTarget = -1;
						for (int k = 0; k < getMap().mVents.mCount; ++k)
						{
							if (player.mIsSpy && getMap().mVents[k].mRoom == room && random(3) != 0)
							{
								mind.mGoalX = (float)getMap().mVents[k].mX;
								mind.mGoalDeck = room / getMap().mPerDeck;
								mind.mTarget = k;
							}
						}
						return input;
					}
				}
				else if (victim < 0)
				{
					mind.mAim = 0;
					mind.mStrikes = false;
				}
				bool wantsDoors = false;
				if (player.mIsSpy && mind.mBodyRoom >= 0 && mTick - mind.mBodyTick > 30 && mTick - mind.mBodyTick < 25 * TICKS && random(TICKS) == 0)
				{
					// Everybody shall go to the other side of the map, away from the capsule. Or at least not get in there
					float away = 0.0f;
					const Sabotage distraction = chooseDistraction(bot, mind.mBodyRoom, away);
					if (mSabotage == Sabotage::NONE && mSabotagePause == 0 && away > (float)ROOM_WIDTH * 1.5f)
						input.mSabotage = distraction;
					else if (mDoorPause == 0 && mSabotage != Sabotage::ENGINE && player.getRoom() != mind.mBodyRoom)
					{
						input.mSabotage = Sabotage::DOORS;
						input.mRoom = mind.mBodyRoom;
						wantsDoors = true;
					}
				}
				if (input.mSabotage != Sabotage::NONE || wantsDoors)
				{
				}
				else if (mSabotage == Sabotage::NONE && mSabotagePause == 0 && random(((mind.mStyle == Style::SABOTEUR) ? (4 * TICKS) : (10 * TICKS)) * ((player.mCooldown > 5 * TICKS) ? 4 : 1)) == 0)
				{
					// Before a hunt: the others run off to repair it, and somebody stays behind alone. Or it gets dark
					float away = 0.0f;
					input.mSabotage = (random(3) != 0) ? chooseDistraction(bot, player.getRoom(), away) : (random(3) != 0) ? Sabotage::LIGHTS : Sabotage::COMMS;
				}
				else if (player.mIsSpy && mDoorPause == 0 && player.mCooldown < TICKS && mSabotage != Sabotage::ENGINE && random(30) == 0)
				{
					// Alone with somebody, and nobody shall come in
					int alone = -1;
					int around = 0;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut || isFriend(bot, k) || !canSee(bot, k) || mPlayers[k].getRoom() != player.getRoom())
							continue;
						alone = k;
						++around;
					}
					if (around == 1 && !isSpared(bot, alone))
						input.mSabotage = Sabotage::DOORS;
				}
			}

			if (player.mModifier == Modifier::BARRY && !player.mIsOut && !isHunter(bot) && canUseOther(bot) && ((mTick + (uint32_t)bot) % 30) == 0)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
					input.mOther = input.mOther || (mind.mCertain[k] && !mPlayers[k].mIsOut);
				if (input.mOther)
					return input;
			}
			if (isBusy(player))
			{
				if (player.mTampers && random(90) == 0 && isWatched(bot))
				{
					cancelWork(bot);				// Quick! And act naturally
					mind.mPlan = Plan::IDLE;
					mind.mPause = 20 + (int)random(60);
					return input;
				}
				if (player.mIsSpy && !player.mTampers && !player.mRepairs && player.mStation >= 0 && random(24) == 0 && hasChance(bot))
				{
					cancelWork(bot);		// It's only for show, after all
					mind.mPlan = Plan::IDLE;
					mind.mPause = (int)random(20);
					return input;
				}
				if (player.mRepairs && player.mIsSpy && random(45) == 0 && !joinsRepair(bot))
					cancelWork(bot);			// They're gone
				// Something's wrong with the ship: the work can wait
				if (player.mStation >= 0 && mSabotage == Sabotage::ENGINE && !player.mIsOut && !isHunter(bot) && random(60) == 0)
					cancelWork(bot);
				return input;
			}
			if (mind.mPause > 0)
			{
				--mind.mPause;
				if (mind.mPause > 20 && player.mIsSpy && !player.mIsOut && random(30) == 0 && hasChance(bot))
					mind.mPause = (int)random(20);
				return input;
			}
			if (getMap().mLevers.mCount != 0 && !player.mIsOut && player.mOnGround && mLightTicks < LIGHT_TICKS / 2 && mSabotage != Sabotage::LIGHTS && player.mStation < 0 && !player.mRepairs)
			{
				if (mind.mPlan == Plan::LEVER && mLightTicks > LIGHT_TICKS * 2 / 5)
					mind.mPlan = Plan::IDLE;			// Somebody else was faster
				if (!player.mIsSpy && mLightTicks < LIGHT_TICKS / 3 && (mind.mPlan == Plan::WORK || mind.mPlan == Plan::WANDER) && random(240) == 0)
				{
					// To the nearest one
					float best = 0.0f;
					for (const Lever& lever : getMap().mLevers)
					{
						const int deck = lever.mRoom / getMap().mPerDeck;
						const float way = getWayLength(player.mX, player.getDeck(), (float)lever.mX, deck);
						if (mind.mPlan == Plan::LEVER && way >= best)
							continue;
						mind.mPlan = Plan::LEVER;
						mind.mPlanTicks = 20 * TICKS;
						mind.mGoalX = (float)lever.mX;
						mind.mGoalDeck = deck;
						best = way;
					}
				}
			}
			if (mSabotage != Sabotage::NONE && !player.mIsOut && mind.mPlan != Plan::REPAIR && mind.mPlan != Plan::REPORT && mind.mPlan != Plan::HUNT && mind.mPlan != Plan::FLEE && random(50) == 0)
				mind.mPlan = Plan::IDLE;

			if (mind.mPlan == Plan::IDLE || --mind.mPlanTicks <= 0)
			{
				if (isHunter(bot) && !player.mIsOut)
					chooseSpyPlan(bot);
				else
					choosePlan(bot);
			}

			if (!isHunter(bot) && !player.mIsOut && mind.mPlan != Plan::REPORT && mind.mPlan != Plan::BUTTON && ((mTick + (uint32_t)bot) % 20) == 0)
			{
				// Alone with somebody they don't trust at all? Better go where the others are
				int stranger = -1;
				int around = 0;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == bot || mPlayers[k].mIsOut || mind.mSeen[k].mTick + 40 < mTick || mind.mSeen[k].mTick == 0)
						continue;
					++around;
					if (mind.mSuspicion[k] > 0.62f && std::fabs(mPlayers[k].mX - player.mX) < 130.0f)
						stranger = k;
				}
				mind.mUneasy = (stranger >= 0 && around == 1) ? (mind.mUneasy + 1) : 0;
				if (mind.mUneasy > 3)
				{
					mind.mUneasy = -30;					// Not again right away
					mind.mPlan = Plan::WANDER;
					mind.mPlanTicks = 12 * TICKS;
					mind.mGoalX = (float)(getMap().mButtonX + 60 - (int)random(120));
					mind.mGoalDeck = getMap().mHall / getMap().mPerDeck;
				}
			}

			bool there = false;
			switch (mind.mPlan)
			{
				case Plan::HUNT:
				{
					const Player& target = mPlayers[mind.mTarget];
					if (target.mIsOut || player.mCooldown > 5 * TICKS)
					{
						mind.mPlan = Plan::IDLE;
						return input;
					}
					if (mind.mCareful > 0 || (mind.mTrails[mind.mTarget] > 0.45f && canSee(bot, mind.mTarget) && random(400) == 0))
					{
						// This one comes along anyway: off to a quiet place
						mind.mPlan = Plan::WANDER;
						mind.mPlanTicks = 8 * TICKS;
						const int room = randomRoom();
						mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
						mind.mGoalDeck = room / getMap().mPerDeck;
						return input;
					}
					Input way;
					const Sighting& sighting = mind.mSeen[mind.mTarget];
					if (sighting.mTick != 0 && sighting.mTick + 40 > mTick)
					{
						way = walkTo(bot, target.mX + ((target.mX > player.mX) ? -20.0f : 20.0f), target.getDeck(), there, getHeight(target));
						if (there)
							mind.mPlanTicks -= 2;				// No good chance here
					}
					else
					{
						// Lost them, so where did they go? Or where might they be?
						const std::vector<Note>& notes = mind.mNotes[mind.mTarget];
						const int room = notes.empty() ? ((mind.mTarget * 5 + (int)(mTick >> 9)) % getMap().getNumRooms()) : (notes.back().mHeading >= 0) ? notes.back().mHeading : notes.back().mRoom;
						way = walkTo(bot, (float)at(room % getMap().mPerDeck, ROOM_WIDTH / 2), room / getMap().mPerDeck, there);
						if (there)
						{
							// Not here either
							const int other = randomRoom();
							mind.mPlan = Plan::WANDER;
							mind.mPlanTicks = 10 * TICKS;
							mind.mGoalX = (float)at(other % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
							mind.mGoalDeck = other / getMap().mPerDeck;
						}
					}
					way.mSabotage = input.mSabotage;
					return way;
				}
				case Plan::ESCORT:
				{
					const int leader = mind.mTarget;
					const bool isLost = (leader >= 0 && mind.mSeen[leader].mTick + 5 * TICKS < mTick);
					if (leader < 0 || mPlayers[leader].mIsOut || isLost)
					{
						mind.mPlan = Plan::IDLE;
						return input;
					}
					const Player& other = mPlayers[leader];
					if (other.mVent < 0 && other.getDeck() == player.getDeck() && isBusy(other) && std::fabs(other.mX - player.mX) < 90.0f)
					{
						// Nobody just stands there for as long as that takes. From one side to the other, now and then
						const bool side = ((((int)mTick + bot * 97) / (5 * TICKS + (int)mind.mGap * 5)) & 1) != 0;
						return walkTo(bot, other.mX + (side ? 1.0f : -1.0f) * (18.0f + mind.mGap * 0.4f), other.getDeck(), there);
					}
					if (other.mVent >= 0 || (other.getDeck() == player.getDeck() && std::fabs(other.mX - player.mX) < mind.mGap))
					{
						// No use in standing around, except next to somebody who's busy
						if (!isBusy(other) && std::fabs(other.mSpeedX) < 0.5f)
							mind.mPlanTicks -= 4;
						return input;
					}
					Input way = walkTo(bot, other.mX + ((other.mX > player.mX) ? (12.0f - mind.mGap) : (mind.mGap - 12.0f)), other.getDeck(), there);
					stroll(bot, way);
					return way;
				}
				default:
					break;
			}

			const bool isWork = (mind.mPlan == Plan::WORK || mind.mPlan == Plan::TRICK);
			Input way = walkTo(bot, mind.mGoalX, mind.mGoalDeck, there, isWork ? getMap().mStations[mind.mGoalStation].mY : FLOOR_Y);
			way.mSabotage = input.mSabotage;
			if (mind.mPlan == Plan::REPORT && player.mRole == Role::DETECTIVE && findCapsule(bot) >= 0 && player.mScene < 0 && canUseSkill(bot))
				useSkill(bot);				// The scene first
			if (mind.mPlan == Plan::REPORT && getAction(bot) == Action::REPORT)
			{
				way.mUse = true;
				return way;
			}
			if (!there)
			{
				stroll(bot, way);
				return way;
			}
			switch (mind.mPlan)
			{
				case Plan::TRICK:
				{
					const int trick = getTrick(bot);
					mind.mPlan = Plan::IDLE;
					if (trick < 0)
						break;
					player.mStation = (int8_t)trick;
					player.mTampers = !isWatched(bot);		// With somebody around, it's just for show
					player.mWorkTicks = player.mTampers ? (TRICK_TICKS + (int)random(2 * TICKS)) : getWorkTicks(bot, trick);
					mind.mLastStation = trick;
					mind.mPause = chooseBreak();
					break;
				}
				case Plan::WATCH:
					way.mUse = (getAction(bot) == Action::CAMS || getAction(bot) == Action::SCOPE);
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::VITALS:
					way.mUse = (getAction(bot) == Action::VITALS);
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::WORK:
					if (isHunter(bot))
					{
						// Stands there and looks busy
						player.mStation = (int8_t)mind.mGoalStation;
						player.mWorkTicks = getWorkTicks(bot, mind.mGoalStation);
						mind.mLastStation = mind.mGoalStation;
						mind.mPlan = Plan::IDLE;
						mind.mPause = chooseBreak();
					}
					else if (getAction(bot) == Action::WORK)
					{
						way.mUse = true;
						mind.mPlan = Plan::IDLE;
						mind.mPause = chooseBreak();
					}
					else
						mind.mPlan = Plan::IDLE;
					break;
				case Plan::REPAIR:
					if (getAction(bot) == Action::REPAIR && (!player.mIsSpy || joinsRepair(bot)))
						way.mUse = true;
					else
						mind.mPause = 20 + (int)random(60);			// A spy just stands around
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::LEVER:
					if (getAction(bot) == Action::LEVER)
						way.mUse = true;
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::BUTTON:
					way.mUse = (getAction(bot) == Action::BUTTON);
					mind.mPlan = Plan::IDLE;
					mind.mPause = 20;
					break;
				case Plan::FLEE:
					if (mind.mTarget >= 0 && getAction(bot) != Action::REPORT)
						way.mUse = (player.mIsSpy && getAction(bot) == Action::VENT);
					else if (mind.mTarget >= 0)
						enterVent(bot, mind.mTarget);
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::LURK:
					mind.mPlan = Plan::IDLE;
					if (getAction(bot) == Action::VENT && !isWatched(bot))
					{
						enterVent(bot, mind.mTarget);
						mind.mLurks = player.mIsSpy;
					}
					break;
				case Plan::REPORT:
					mind.mPlan = Plan::IDLE;		// It's gone
					break;
				default:
					mind.mPlan = Plan::IDLE;
					mind.mPause = 20 + (int)random(90);
					break;
			}
			return way;
		}

		// ----- The meeting -----

		int Game::getTalkingTicksLeft() const	{ return std::max(getTalkingTicks() + mOvertime - mPhaseTicks, 0); }
		int Game::getVotingTicksLeft() const	{ return std::max(getVotingTicks() - mPhaseTicks, 0); }
		int Game::getVotingTicks() const		{ return hasHumans(true) ? (VOTING_TICKS + 10 * TICKS) : VOTING_TICKS; }

		void Game::show(int index, Emote emote)
		{
			mEmotes[index].mEmote = emote;
			mEmotes[index].mTick = mTick;
		}

		Emote Game::getEmote(int index, int& age) const
		{
			const Shown& shown = mEmotes[index];
			age = (int)(mTick - shown.mTick);
			return (mPlayers[index].mIsOut && age < EMOTE_TICKS) ? shown.mEmote : Emote::NONE;
		}

		void Game::updateTraces()
		{
			// Where does somebody go after that? There are tracks, for those who know how to look for them
			if (mPhase != Phase::PLAYING)
				return;
			for (Capsule& capsule : mCapsules)
			{
				if (capsule.mWay >= 0 || capsule.mTookVent || capsule.mBy < 0 || mTick - capsule.mTick > (uint32_t)(12 * TICKS))
					continue;
				const Player& player = mPlayers[capsule.mBy];
				const int room = player.getRoom();
				if (player.mVent >= 0)
					capsule.mTookVent = true;
				else if (room != getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)))
					capsule.mWay = (int8_t)room;
			}
		}

		void Game::examine(int index, const Capsule& capsule)
		{
			Player& player = mPlayers[index];
			player.mHasTrace = true;
			player.mTraceWay = capsule.mWay;
			player.mTraceVent = capsule.mTookVent;
			player.mTraceTick = capsule.mTick;
		}

		Say Game::getTrace(int index, int& place) const
		{
			const Player& player = mPlayers[index];
			place = -1;
			if (player.mRole != Role::DETECTIVE || !player.mHasTrace)
				return Say::NONE;
			if (player.mTraceVent)
				return Say::CLUEVENT;
			place = player.mTraceWay;
			return (place >= 0) ? Say::CLUEWAY : Say::CLUEAGE;
		}

		void Game::updateEmotes()
		{
			// The CPUs among the Flickies have a face for everything, too
			if (mSetup.mIsHunt || mTick % 20 != 0 || mPhase == Phase::OVER)
				return;
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				const Player& player = mPlayers[bot];
				if (!player.mIsOut || player.mIsHuman || (mEmotes[bot].mEmote != Emote::NONE && mTick - mEmotes[bot].mTick < (uint32_t)(EMOTE_TICKS + 2 * TICKS)))
					continue;
				Emote emote = Emote::NONE;
				if (mPhase == Phase::REVEAL)
				{
					if (mThrown >= 0 && mPhaseTicks > 40 && random(6) == 0)
						emote = isHunter(mThrown) ? ((random(2) == 0) ? Emote::LOVE : Emote::LAUGH) : (random(3) == 0) ? Emote::CRY : (random(2) == 0) ? Emote::SHOCK : Emote::LAUGH;
				}
				else if (mPhase == Phase::TALKING || mPhase == Phase::VOTING)
				{
					// The best show there is. And they know a lot more than those who are arguing
					if (mCornered >= 0 && random(24) == 0)
						emote = (random(2) == 0) ? Emote::POPCORN : (random(2) == 0) ? Emote::EYES : isHunter(mCornered) ? Emote::LOVE : Emote::ANGRY;
				}
				else if (mPhase == Phase::PLAYING)
				{
					for (const Capsule& capsule : mCapsules)
					{
						if (mTick - capsule.mTick < (uint32_t)(3 * TICKS) && capsule.mWho != bot && random(3) == 0)
							emote = (random(3) == 0) ? Emote::SKULL : Emote::SHOCK;
					}
					for (int k = 0; k < getNumPlayers() && emote == Emote::NONE; ++k)
					{
						if (!mPlayers[k].mIsOut && isHunter(k) && mPlayers[k].getRoom() == player.getRoom() && random(60) == 0)
							emote = (random(2) == 0) ? Emote::EYES : Emote::ANGRY;
					}
				}
				for (int k = 0; k < getNumPlayers() && emote == Emote::NONE; ++k)
				{
					// Whatever a friend from another console shows gets an answer
					int age = 0;
					const Emote theirs = (k != bot && mPlayers[k].mIsHuman) ? getEmote(k, age) : Emote::NONE;
					if (theirs != Emote::NONE && age > 25 && random(6) == 0)
						emote = (theirs == Emote::LOVE) ? Emote::LOVE : (theirs == Emote::CRY) ? ((random(2) == 0) ? Emote::CRY : Emote::LOVE) : (random(2) == 0) ? theirs : Emote::LAUGH;
				}
				if (emote != Emote::NONE)
					show(bot, emote);
			}
		}

		static const int THE_LOG = -2;
		static bool isClaim(Say say);

		Game::Lie Game::rateLie(int of, const Line& line) const
		{
			if (!isHunter(of) || mPhase != Phase::TALKING)
				return Lie::NONE;
			const auto isPartner = [&](int k)  { return mPlayers[of].mIsSpy && mPlayers[k].mIsSpy; };
			const int room = line.mPlace;
			const int who = line.mWho;
			if (line.mSay == Say::LOGGED)
				return Lie::RISKY;							// Anybody can check that
			if (isClaim(line.mSay) && line.mSay != Say::LOCKEDIN)
			{
				if (room < 0)
					return Lie::NONE;
				if (room == getFreshAlibi(of) && line.mSay != Say::WITH && line.mSay != Say::WITHALL)
					return Lie::GOOD;						// That's what the illusion was for
				if (line.mSay == Say::WITH && who >= 0 && !isPartner(who) && !mPlayers[who].mIsOut)
				{
					// They'd know. Unless it's true
					const Note* const note = findNote(of, who, room, 20 * TICKS);
					return (nullptr != note) ? Lie::GOOD : Lie::RISKY;
				}
				if (room == mMeetingPlace)
					return Lie::RISKY;
				if (nullptr != findNote(of, of, room, 5 * TICKS))
					return Lie::NONE;						// It's really where they've been
				const int before = mMinds[of].mClaim;
				if (before >= 0 && before != room && !canHaveWalked(before, room, 10 * TICKS))
					return Lie::RISKY;						// They've said something else
				for (const Line& other : mLines)
				{
					// Seen somewhere else, or somebody else was there
					if (other.mFrom >= 0 && other.mWho == of && other.mPlace >= 0 && other.mPlace != room && !isPartner(other.mFrom) && !isQuestion(other.mSay) && !canHaveWalked(other.mPlace, room, 5 * TICKS))
						return Lie::RISKY;
				}
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == of || mPlayers[k].mIsOut || isPartner(k))
						continue;
					if (mMinds[k].mClaim == room || nullptr != findNote(of, k, room, 12 * TICKS))
						return Lie::RISKY;
				}
				return (nullptr != findNote(of, of, room, 60 * TICKS) || canHaveWalked(getRoomAt(mPlayers[of].mX, mPlayers[of].mY), room, 6 * TICKS)) ? Lie::GOOD : Lie::FAIR;
			}
			if (who >= 0 && who != of && isAccusation(line.mSay) && !isPressing(line.mSay) && !mPlayers[who].mIsOut)
			{
				if (isPartner(who))
					return Lie::NONE;
				if (room >= 0 && nullptr != findNote(of, who, room, 25 * TICKS))
					return Lie::NONE;						// That's true
				bool isAccused = false;
				for (const Line& other : mLines)
				{
					if (other.mFrom < 0 || other.mFrom == of || other.mFrom == who || other.mWho != who)
						continue;
					if (other.mSay == Say::WITH || other.mSay == Say::VOUCH || other.mSay == Say::WASWITHME || other.mSay == Say::SEENWORK || other.mSay == Say::HARDCLEAR || other.mSay == Say::CLEARED)
						return Lie::RISKY;					// Somebody knows better
					isAccused = isAccused || isAccusation(other.mSay);
				}
				return isAccused ? Lie::GOOD : Lie::FAIR;
			}
			return Lie::NONE;
		}

		int Game::getGoodAlibi(int of, int room) const
		{
			if (getFreshAlibi(of) >= 0 && getFreshAlibi(of) != room)
				return getFreshAlibi(of);
			int best = -1;
			float bestWay = 0.0f;
			for (int k = 0; k < getMap().getNumRooms(); ++k)
			{
				Line line;
				line.mSay = Say::WHERE;
				line.mPlace = (int8_t)k;
				if (!getMap().hasRoom(k) || k == room || rateLie(of, line) != Lie::GOOD)
					continue;
				const float way = getWayLength((float)at(room % getMap().mPerDeck, ROOM_WIDTH / 2), room / getMap().mPerDeck, (float)at(k % getMap().mPerDeck, ROOM_WIDTH / 2), k / getMap().mPerDeck);
				if (best < 0 || way < bestWay)
				{
					best = k;
					bestWay = way;
				}
			}
			return best;
		}

		int Game::getLogged(int index, int& seconds) const
		{
			const Player& player = mPlayers[index];
			seconds = 0;
			if (player.mLogRoom < 0 || isHunter(index) || isNeutral(index) || player.mLogTick + 30 * TICKS < mMeetingTick)
				return -1;
			seconds = (int)(mMeetingTick - player.mLogTick) / TICKS;
			return player.mLogRoom;
		}

		Game::Split Game::findSplit(int who, int own) const
		{
			Split best;
			if (who < 0 || !mSetup.mHasRoles || mPhase != Phase::TALKING)
				return best;
			struct Place { int mRoom; int mBy; uint32_t mTick; };
			std::vector<Place> places;
			if (mMinds[who].mClaim >= 0 || own >= 0)
				places.push_back({ (mMinds[who].mClaim >= 0) ? mMinds[who].mClaim : own, who, mMeetingTick });
			for (const Line& line : mLines)
			{
				if (line.mSay == Say::LOGGED && line.mFrom == who)
				{
					// Nobody was there? But the machine was!
					int seconds = 0;
					const int logged = getLogged(who, seconds);
					if (logged >= 0)
						places.push_back({ logged, THE_LOG, mMeetingTick - (uint32_t)(seconds * TICKS) });
				}
				if (line.mWho != who || line.mFrom < 0 || line.mFrom == who)
					continue;
				int room = line.mPlace;
				switch (line.mSay)
				{
					case Say::SAW: case Say::JUSTBEFORE: case Say::DETAILSAW: case Say::DETAILVENT: case Say::SEENWORK: case Say::ONCAMS: case Say::CAMKILL: case Say::VENTED: case Say::WITH: case Say::HARDALIBI: case Say::HARDSAW: case Say::HARDVENT:
					case Say::SAWYOU: case Say::NOTTHERE: case Say::EXHIBIT: case Say::TRACKED: case Say::SAWME:
						break;
					case Say::WITNESS: case Say::NEAR:
						room = (room >= 0) ? room : mMeetingPlace;
						break;
					default:
						continue;
				}
				if (room < 0 || !getMap().hasRoom(room))
					continue;
				// When was that? Maybe they can have walked there. Whoever has made it up doesn't say
				const Note* const note = findNote(line.mFrom, who, room, 25 * TICKS);
				if (nullptr == note && !mPlayers[line.mFrom].mIsHuman && !isHunter(line.mFrom))
					continue;
				places.push_back({ room, line.mFrom, (nullptr != note) ? note->mTick : mMeetingTick });
			}
			for (size_t a = 0; a < places.size(); ++a)
			{
				for (size_t b = 0; b < places.size(); ++b)
				{
					const Place& one = places[a];
					const Place& two = places[b];
					if (one.mBy == two.mBy || two.mBy == who || two.mBy == THE_LOG || one.mRoom == two.mRoom || areNeighbors(one.mRoom, two.mRoom))
						continue;
					const uint32_t apart = (one.mTick > two.mTick) ? (one.mTick - two.mTick) : (two.mTick - one.mTick);
					if (apart > 5 * TICKS && canHaveWalked(one.mRoom, two.mRoom, apart + 2 * TICKS))
						continue;				// Not at the same time, and it isn't far
					int strength = (one.mBy == who) ? 1 : 2;
					for (const Place& other : places)
						strength = (other.mBy != one.mBy && other.mBy != two.mBy && other.mRoom == one.mRoom) ? 2 : strength;
					// Best of all, somebody else says that they were where they say
					strength = strength * 2 + ((one.mBy == who) ? 1 : 0);
					if (strength > best.mStrength)
						best = { strength, { one.mRoom, two.mRoom }, { one.mBy, two.mBy } };
				}
			}
			best.mStrength /= 2;
			return best;
		}

		void Game::judgeSplit(int who, bool isPleading)
		{
			if (!mSetup.mHasRoles || mPhase != Phase::TALKING || mPlayers[who].mIsOut)
				return;
			const Split split = findSplit(who);
			const bool isNew = (split.mStrength > mSplit[who]);
			const bool isFirst = (isPleading && ((mPleaded >> who) & 1) == 0);
			if (isPleading)
				mPleaded |= (1u << who);
			mSplit[who] = (int8_t)std::max((int)mSplit[who], split.mStrength);
			if (!isNew && !isFirst)
				return;
			const bool pleads = ((mPleaded >> who) & 1) != 0;
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				Mind& mind = mMinds[bot];
				if (bot == who || mPlayers[bot].mIsOut || mPlayers[bot].mIsHuman)
					continue;
				// Not everybody gets it, and some believe it when they shouldn't
				float chance = (split.mStrength >= 2) ? 0.42f : (split.mStrength == 1) ? 0.05f : 0.0f;
				if (pleads)
					chance += (split.mStrength > 0) ? 0.30f : (0.05f + mind.mTraits.mGullible * 0.10f);
				if (chance > 0.0f)
					chance += ((mNumTalks <= 2) ? 0.14f : 0.0f) + mind.mMorph * 0.40f;		// At first, all of the spies are still around
				if (pleads && split.mStrength == 1)
				{
					// Nobody else was there, so it's one word against another. But have they seen them anywhere near that place before?
					const Note* const note = mind.mNotes[who].empty() ? nullptr : &mind.mNotes[who].back();
					if (nullptr != note && note->mTick + 25 * TICKS > mMeetingTick && (note->mRoom == split.mPlaces[0] || areNeighbors(note->mRoom, split.mPlaces[0])))
						chance += 0.30f;
				}
				if (bot == split.mWitness[1])
					chance *= 0.6f;				// "I know what I saw!"
				if (mind.mCertain[who])
					chance *= 0.4f;
				if (isHunter(bot))
					chance = isHunter(who) ? 0.45f : (chance * 0.3f);		// Better not help them
				if ((float)random(1000) >= chance * 1000.0f)
					continue;
				mind.mMorph = std::min(mind.mMorph + 0.15f + 0.12f * (float)split.mStrength, 1.0f);
				if (split.mStrength == 0)
				{
					suspect(bot, who, -0.06f);
					continue;
				}
				if (mind.mCertain[who] && !isHunter(bot) && split.mStrength >= 2)
				{
					mind.mCertain[who] = false;
					mind.mSuspicion[who] = std::min(mind.mSuspicion[who], 0.55f);
				}
				suspect(bot, who, -0.10f - 0.07f * (float)split.mStrength);
				mind.mRealizes = who;
				mind.mTurn = std::min(mind.mTurn, 50 + (int)random(180));
				// And who hasn't been seen by anybody in the meantime?
				for (int k = 0; k < getNumPlayers() && split.mStrength >= 2; ++k)
				{
					if (k == bot || k == who || mPlayers[k].mIsOut || (isHunter(bot) && isHunter(k)))
						continue;
					const bool hasAlibi = std::any_of(mLines.begin(), mLines.end(), [&](const Line& line) { return line.mWho == k && line.mPlace >= 0 && !isAccusation(line.mSay); });
					if (!hasAlibi && (mind.mNotes[k].empty() || mind.mNotes[k].back().mTick + 20 * TICKS < mMeetingTick))
						suspect(bot, k, 0.05f);
				}
			}
		}

		void Game::startTalking()
		{
			// Everyone thinks about what they've seen before anyone talks
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				Mind& mind = mMinds[bot];
				mind.mSpoken = 0;
				mind.mAskedBy = -1;
				mind.mAsked = Say::NONE;
				mind.mAccusedOf = Say::NONE;
				mind.mConfirms = -1;
				mind.mThanks = -1;
				mind.mNumClaims = 0;
				mind.mBored = -1;
				mind.mHasNewStyle = false;
				mind.mDoubts = -1;
				mind.mPlaceAsked = -1;
				mThinkBudget[bot] = 50 * TICKS;
				mind.mSaidLazy = false;
				mind.mPatience = 0.0f;
				mind.mSorries = 0;
				mind.mAsksProof = -1;
				mind.mWantsVote = false;
				mind.mConvinced = mind.mPuzzled = -1;
				mind.mMeetAt = -1;
				mind.mEager = 0;
				mind.mWonders = -1;
				mind.mAccused = false;
				mind.mDenied = false;
				mind.mLiar = -1;
				mind.mHasComeback = false;
				mind.mSupports = -1;
				mind.mAskedAll = Say::NONE;
				mind.mSaidNoRole = false;
				mind.mSlipped = false;
				mind.mAccuser = -1;
				mind.mPastAccused |= mind.mAccusedOnes;
				mind.mAccusedOnes = 0;
				for (int& witnesses : mind.mWitnesses)
					witnesses = 0;
				mind.mClaim = -1;
				mind.mAccuses = -1;
				mind.mTurn = mPlayers[bot].mIsHuman ? 0 : (30 + (int)random(300));
				for (uint32_t& heard : mind.mHeard)
					heard = 0;
				mReady[bot] = false;
				mVotes[bot] = NO_VOTE;
				if (mPlayers[bot].mLover >= 0)
					mind.mSuspicion[mPlayers[bot].mLover] = 0.02f;
				if (mPlayers[bot].mIsOut || mPlayers[bot].mIsSpy || mMeetingPlace < 0)
					continue;
				uint32_t since = mMeetingTick;
				for (const Capsule& capsule : mCapsules)
				{
					if (!capsule.mIsOld && getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)) == mMeetingPlace)
						since = capsule.mTick;
				}
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Sighting& sighting = mind.mSeen[k];
					if (k == bot || mPlayers[k].mIsOut || sighting.mTick == 0)
						continue;
					const uint32_t apart = (sighting.mTick > since) ? (sighting.mTick - since) : (since - sighting.mTick);
					if (sighting.mTogether > 9 * TICKS)
					{
						// Was with me for a while. But that could be on purpose, if it happens every time
						suspect(bot, k, -0.16f / (float)(1 + mind.mCompany[k]));
						++mind.mCompany[k];
					}
					else if (apart < 7 * TICKS)
					{
						if (sighting.mRoom == mMeetingPlace)
							suspect(bot, k, 0.24f);
						else if (areNeighbors(sighting.mRoom, mMeetingPlace))
							suspect(bot, k, 0.10f);
						else
							suspect(bot, k, -0.12f);		// Too far away
					}
					const Note* note = findNote(bot, k, mMeetingPlace, 25 * TICKS);
					if (nullptr != note && note->mHeading == mMeetingPlace && k != mCaller && sighting.mTogether <= 9 * TICKS)
						suspect(bot, k, 0.14f);				// Went there, and then that happened
				}
			}
			if (mMeetingPlace >= 0)
			{
				// Finding one is nothing special. Finding all of them is
				const int reports = ++mHabits[mCaller].mReports;
				uint32_t since = 0;
				for (const Capsule& capsule : mCapsules)
					since = std::max(since, capsule.mTick);
				const bool isFresh = (mMeetingTick - std::min(since, mMeetingTick) < 4 * TICKS);
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (bot != mCaller && !mPlayers[bot].mIsOut && mMinds[bot].mSeen[mCaller].mTogether < 6 * TICKS)
						suspect(bot, mCaller, (float)(reports - 1) * 0.06f + (isFresh ? 0.05f : 0.0f));
				}
			}
			dismissVisitor();
			mLines.clear();
			mArgument = -1;
			mSilence = 0;
			mNextLine = 100;
			mAwaited = -1;
			mThinkTicks = 0;
			mGraceTicks = 0;
			mCornered = -1;
			mAgainst = 0;
			++mNumTalks;
			mPleaded = 0;
			for (int8_t& split : mSplit)
				split = 0;
			for (Mind& mind : mMinds)
			{
				mind.mRealizes = -1;
				mind.mToldTrace = false;
				mind.mMorph *= 0.85f;
			}
			mRelief = 0.0f;
			for (Mind& mind : mMinds)
				mind.mTakesBack = -1;
			mOvertime = 0;
			mHoldTicks = 0;
			mHoldBudget = 60 * TICKS;
			mSwap[0] = mSwap[1] = -1;
			mGuessBy = mGuessWho = -1;
			mGuess = Guess::NONE;
			mIsGuessRight = false;
			mRap = Rap();
			mOpinions = 0;
			mRapAt = (isWawarioAround() && !mSetup.mIsHunt && (random(10) < 3 || mSetup.mWantsRap)) ? (3 + (int)random(4)) : 0;
			setPhase(Phase::TALKING);
			addLine(mCaller, (mMeetingPlace >= 0) ? Say::FOUND : Say::CALLED, -1, mMeetingPlace);
		}

		static bool isClaim(Say say)		{ return say == Say::LOGGED || say == Say::LOCKEDIN || say == Say::WATCHING || say == Say::WHERE || say == Say::WITH || say == Say::HARDALIBI || say == Say::ALONE || say == Say::WORKING || say == Say::MIDJOB || say == Say::WITHALL || say == Say::PASSING; }
		static bool isExposing(Say say)		{ return say == Say::NOLOG || say == Say::VENTJUMP || say == Say::NOTINTHERE || say == Say::NOTSHUT || say == Say::NOTATCAMS || say == Say::EXHIBIT || say == Say::REALDET || say == Say::NOCLUES || say == Say::NOTWITHME || say == Say::SAWYOU || say == Say::BEFORE || say == Say::METHERE || say == Say::NOVENT || say == Say::LIAR; }

		uint8_t Game::chooseVariant(const Line& line)
		{
			// Not in the same words as somebody a moment ago, if there are any others
			uint8_t best = 0;
			int bestValue = 1000;
			for (int tries = 0; tries < 6; ++tries)
			{
				const uint8_t variant = (uint8_t)random(240);
				const int which = getWording(line, variant);
				int value = 0;
				int age = 0;
				for (size_t k = mLines.size(); k > 0 && age < 40; --k, ++age)
				{
					const Line& other = mLines[k - 1];
					if (other.mSay == line.mSay && other.mIsDirect == line.mIsDirect && getWording(other, other.mVariant) == which)
						value += 40 - age;
				}
				if (value >= bestValue)
					continue;
				best = variant;
				bestValue = value;
				if (value == 0)
					break;
			}
			return best;
		}

		void Game::shrug(int bot, bool isAsked)
		{
			// The third one who doesn't know anything either doesn't have to say so
			int count = 0;
			for (size_t k = mLines.size(); k > 0 && k + 9 > mLines.size(); --k)
				count += (mLines[k - 1].mSay == Say::NOIDEA) ? 1 : 0;
			if (count == 0 || (count == 1 && random(3) == 0))
				addLine(bot, Say::NOIDEA, -1, -1);
			else if (isAsked)
				addLine(bot, Say::DUNNO, -1, -1);
			else
				mNextLine = 5;
		}

		void Game::defend(int bot, int who)
		{
			const Mind& mind = mMinds[bot];
			const bool isFar = (mMeetingPlace >= 0 && hasRecentlySeen(bot, who, 9 * TICKS) && !areNeighbors(mind.mSeen[who].mRoom, mMeetingPlace));
			if (random(3) == 0 && !hasBeenSaid(Say::LEAVEALONE, bot))
				addLine(bot, Say::LEAVEALONE, who, -1);
			else if (random(3) == 0 && !hasBeenSaid(Say::WRONGONE) && !hasBeenSaid(Say::ALLONONE))
				addLine(bot, (random(2) == 0) ? Say::WRONGONE : Say::ALLONONE, who, -1);
			else
				addLine(bot, (who == mCaller && mMeetingPlace >= 0 && random(2) == 0 && !hasBeenSaid(Say::FINDER, bot)) ? Say::FINDER : isFar ? Say::TOOFAR : (random(3) == 0) ? Say::HEAROUT : Say::DOUBT, who, -1);
		}

		void Game::addLine(int from, Say say, int who, int place)
		{
			Line line;
			if (!mPlayers[from].mIsHuman && who >= 0)
			{
				// Has it been on a screen?
				if ((say == Say::WITNESS || say == Say::VENTED || say == Say::PROOF) && mMinds[from].mOnCams[who] >= 0)
				{
					place = mMinds[from].mOnCams[who];
					say = Say::CAMKILL;
				}
				else if (say == Say::SAW || say == Say::JUSTBEFORE || say == Say::DETAILSAW)
				{
					const Note* note = findNote(from, who, place, 60 * TICKS);
					if (nullptr != note && note->mByCam)
						say = Say::ONCAMS;
				}
			}
			if (say == Say::LASTWITH)
			{
				line.mExtra = (int8_t)getVictimOf();
				if (line.mExtra < 0)
					say = Say::SUSPECT;
			}
			if (say == Say::WATCHING && place != getLookout().mCamsRoom && place != getLookout().mScopeRoom)
				place = getLookout().mCamsRoom;
			if (say == Say::VENTJUMP)
			{
				int before = -1;
				int after = -1;
				bool isFast = false;
				if (who >= 0 && findVentTrip(from, who, before, after, isFast))
				{
					line.mExtra = (int8_t)before;
					place = after;
				}
				else
				{
					// Made up
					line.mExtra = -1;
					for (int room = 0; room < getMap().getNumRooms() && line.mExtra < 0 && place >= 0; ++room)
						line.mExtra = (int8_t)(haveTunnel(room, place) ? room : -1);
					if (line.mExtra < 0)
						line.mSay = say = Say::VENTED;
				}
			}
			if (say == Say::TWOPLACES || say == Say::NOTBOTH)
			{
				const Split split = findSplit((say == Say::NOTBOTH) ? from : who, (say == Say::NOTBOTH) ? place : -1);
				if (say == Say::NOTBOTH && split.mStrength > 0)
					mMinds[from].mClaim = split.mPlaces[0];
				if (split.mStrength > 0)
				{
					place = split.mPlaces[0];
					line.mExtra = (int8_t)split.mPlaces[1];
				}
				else
				{
					say = (say == Say::NOTBOTH) ? Say::NOTREALME : Say::TWICE;
					place = -1;
				}
			}
			if ((say == Say::NOTINTHERE || say == Say::HARDROOM) && who >= 0)
			{
				int other = -1;
				canDeny(from, who, other);
				line.mExtra = (int8_t)other;
				if (place < 0)
					place = (mMinds[who].mClaim >= 0) ? mMinds[who].mClaim : mPlayers[from].getRoom();
			}
			if (say == Say::LOGGED)
			{
				int seconds = 0;
				const int logged = getLogged(from, seconds);
				line.mExtra = (int8_t)((logged >= 0) ? seconds : (6 + (int)random(12)));
				line.mPlace = (int8_t)((logged >= 0) ? logged : place);
				place = line.mPlace;
			}
			if (say == Say::CLUEAGE)
				line.mExtra = (int8_t)std::max(1, std::min(mPlayers[from].mHasTrace ? ((int)(mMeetingTick - mPlayers[from].mTraceTick) / TICKS) : (5 + (int)random(20)), 99));
			if (say == Say::ARRESTED)
				line.mExtra = (int8_t)Role::SHERIFF;
			if (say == Say::LOCKEDIN && place < 0)
				place = wasLockedIn(from) ? mPlayers[from].mLockedRoom : (mMinds[from].mClaim >= 0) ? mMinds[from].mClaim : (isHunter(from) && mPlayers[from].getRoom() == mMeetingPlace) ? getMap().mHall : mPlayers[from].getRoom();
			if (say == Say::WITHALL)
				line.mCompany = getCompany(from, place);
			if (say == Say::MIDJOB)
			{
				int station = mPlayers[from].mInterrupted;
				if (place < 0)
					place = (station >= 0) ? getMap().mStations[station].mRoom : (mMinds[from].mClaim >= 0) ? mMinds[from].mClaim : (isHunter(from) && mPlayers[from].getRoom() == mMeetingPlace) ? getMap().mHall : mPlayers[from].getRoom();
				if (station >= 0 && getMap().mStations[station].mRoom != place)
					station = -1;
				for (int k = 0; k < getMap().mStations.mCount && station < 0 && (isHunter(from) || isNeutral(from)); ++k)
					station = (getMap().mStations[k].mRoom == place) ? k : station;
				if (station < 0)
					say = Say::WORKING;
				line.mExtra = (int8_t)station;
			}
			else if (say == Say::MYJOB || say == Say::HARDJOB)
			{
				// Which one is there? The crew only talks about what's really done
				int station = -1;
				for (int k = 0; k < getMap().mStations.mCount && station < 0; ++k)
				{
					if (getMap().mStations[k].mRoom != place)
						continue;
					bool fits = isHunter(from) || isNeutral(from);
					for (const Job& job : mPlayers[from].mJobs)
						fits = fits || (job.mStation == k && job.mDone);
					if (fits)
						station = k;
				}
				if (station < 0)
				{
					say = Say::NOJOB;
					place = -1;
				}
				line.mExtra = (int8_t)station;
			}
			else if (say == Say::WAWARIO)
			{
				line.mExtra = (int8_t)(std::max(place, 0) % NUM_WAWARIO_TALKS);
				if (line.mExtra >= NUM_WAWARIO_FIRST && line.mExtra < FIRST_REACTION)
				{
					mArgument = (line.mExtra - NUM_WAWARIO_FIRST) / ARGUMENT_LENGTH;
					mArguments |= 1u << mArgument;
				}
				place = -1;
			}
			else if (say == Say::OPINION)
			{
				line.mExtra = (int8_t)(std::max(place, 0) % wawaraps::NUM_OPINIONS);
				place = -1;
			}
			else if (say == Say::MAYVENT)
			{
				line.mExtra = (int8_t)Role::ENGINEER;
				mMinds[from].mRoleClaim = Role::ENGINEER;
				place = -1;
			}
			else if (say == Say::JOBSDONE)
				line.mExtra = (int8_t)getJobsToTell(from);
			else if (say == Say::MYROLE || say == Say::CLAIM)
			{
				// The place is the role here
				const Role role = (Role)(1 + std::max(place - 1, 0) % NUM_CREW_ROLES);
				line.mExtra = (int8_t)role;
				mMinds[from].mRoleClaim = role;
				place = -1;
			}
			// Sometimes the others keep it short, too
			const Line* const asked = getQuestion(from);
			const bool isShort = (nullptr != asked && canBeYesOrNo(*asked));
			if (isShort && !mPlayers[from].mIsHuman && !isAskingAll(asked->mSay) && (who < 0 || who == asked->mFrom) && (say == getMeaning(*asked, true) || say == getMeaning(*asked, false)) && random(3) == 0)
			{
				say = (say == getMeaning(*asked, true)) ? Say::YES : Say::NO;
				who = asked->mFrom;
				place = -1;
			}
			if (say == Say::YES || say == Say::NO)
			{
				const Say meaning = isShort ? getMeaning(*asked, say == Say::YES) : Say::NONE;
				line.mExtra = (int8_t)meaning;
				if (meaning == Say::SAWME && who >= 0)
					place = mMinds[from].mNotes[who].empty() ? mPlayers[who].getRoom() : mMinds[from].mNotes[who].back().mRoom;
			}
			line.mFrom = (int8_t)from;
			line.mSay = say;
			line.mWho = (int8_t)who;
			line.mIsDirect = isDirect(from, who);
			if (say == Say::DETAILSAW || say == Say::DETAILVENT)
				line.mExtra = (int8_t)getSeconds(from, who, place);
			if (say == Say::DEFENDED)
				line.mExtra = (who >= 0) ? mDefended[who] : (int8_t)-1;
			if (isBetweenTwo(say))
			{
				// The two of them, whoever's arguing with that one
				const int other = getRival(who, from);
				if (other < 0)
					line.mSay = say = (say == Say::REVENGE) ? Say::PROVEIT : Say::SUSPECT;
				line.mExtra = line.mTo = (int8_t)other;
				line.mDepth = 1;
			}
			if (say == Say::EXHIBIT)
			{
				line.mExtra = (int8_t)((who >= 0) ? mMinds[who].mClaim : -1);
				if (line.mExtra < 0 || line.mExtra == place)
					line.mSay = say = Say::SAWYOU;
			}
			else if (say == Say::EARLIER)
			{
				line.mExtra = (int8_t)mMinds[from].mClaim;
				if (line.mExtra < 0 || line.mExtra == place)
					line.mSay = say = Say::CORRECT;
			}
			if (say == Say::LEAVEALONE || say == Say::VOUCH || say == Say::HARDCLEAR || say == Say::WASWITHME || say == Say::DOUBT || say == Say::HEAROUT || say == Say::TOOFAR || say == Say::CLEARED || say == Say::WRONGONE || say == Say::ALLONONE || say == Say::VOTEME)
			{
				line.mDepth = (say == Say::LEAVEALONE) ? 0 : 2;
				// To whoever has accused them last
				for (const Line& other : mLines)
					line.mTo = (other.mWho == who && other.mFrom != from && isAccusation(other.mSay)) ? other.mFrom : line.mTo;
			}
			else if (isBetweenTwo(say))
				{}
			else if (say == Say::BADSHERIFF)
			{
				// To whoever has accused somebody last
				for (const Line& other : mLines)
				{
					if (other.mWho >= 0 && other.mFrom != from && isAccusation(other.mSay) && !mPlayers[other.mFrom].mIsOut)
						line.mTo = other.mFrom;
				}
				line.mDepth = 1;
			}
			else if (const Line* question = (nullptr != asked) ? asked : mPlayers[from].mIsHuman ? getRemark(from) : nullptr)
			{
				// (Somebody who only says where they were doesn't answer that)
				const bool isElsewhere = isAskingAll(question->mSay) && (isClaim(say) || say == Say::MYJOB || say == Say::MIDJOB || say == Say::NOJOB || say == Say::DUNNO) && say != Say::WATCHING;
				if (isElsewhere)
					{}
				else if (who < 0 ? !getComebacks(line).empty() : (who == question->mFrom))
				{
					line.mTo = question->mFrom;
					line.mDepth = (uint8_t)std::min(question->mDepth + 1, 9);
				}
			}
			line.mPlace = (int8_t)place;
			line.mVariant = chooseVariant(line);
			line.mTick = mTick;
			if (isHunter(from) && rateLie(from, line) != Lie::NONE && mPlayers[from].mLies < 250)
				++mPlayers[from].mLies;
			mLines.push_back(line);
			mSilence = 0;
			mNextLine = getReadingTicks(line);
			addEvent(Event::LINE, from);
			await(line);
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != from && !mPlayers[k].mIsOut && !mPlayers[k].mIsHuman)
					hear(k, line);
			}
			judgeDefense(line);
			if (isClaim(say))
			{
				Mind& mind = mMinds[from];
				if (mind.mClaim < 0)
					++mHabits[from].mAlibis[place];
				if (say != Say::PASSING || mind.mClaim < 0)
				{
					if (mind.mClaim != place)
						++mind.mNumClaims;
					mind.mClaim = place;
				}
			}
			else if (say == Say::ARRESTED)
				mMinds[from].mRoleClaim = Role::SHERIFF;
			else if (say == Say::SORRY)
			{
				mMinds[from].mClaim = -1;
				++mMinds[from].mSorries;
			}
			else if (say == Say::CORRECT || say == Say::EARLIER)
			{
				// The first time isn't held against them
				Mind& mind = mMinds[from];
				if (mind.mSorries > 0 && mind.mClaim != place)
					++mind.mNumClaims;
				mind.mClaim = place;
				++mind.mSorries;
			}
			else if (say == Say::CULPRIT || say == Say::CLEARED || say == Say::REALDET || say == Say::CLUEAGE || say == Say::CLUEWAY || say == Say::CLUEVENT)
				mMinds[from].mRoleClaim = Role::DETECTIVE;
			if ((say == Say::PROOF || say == Say::CULPRIT || say == Say::SUSPECT || say == Say::WITNESS || say == Say::VENTED || say == Say::NEAR || say == Say::BET || say == Say::HARDSAW || say == Say::HARDVENT || say == Say::CAMKILL || isPressing(say)) && who >= 0)
			{
				if (mMinds[from].mAccusedOnes == 0)
					++mHabits[from].mAccusations;
				mMinds[from].mAccusedOnes |= (1u << who);
			}
			findCornered();
			// Do the places still add up?
			judgeSplit(from, say == Say::NOTREALME || say == Say::NOTBOTH);
			if (who >= 0 && who != from)
				judgeSplit(who, say == Say::TWICE || say == Say::TWOPLACES);
		}

		bool Game::canSay(int index) const
		{
			return mPhase == Phase::TALKING && !mPlayers[index].mIsOut && mMinds[index].mTurn <= 0 && !isRapping();
		}

		void Game::apply(int index, const Command& command)
		{
			// They could come from another console, so anything's possible
			if (index < 0 || index >= getNumPlayers() || !mPlayers[index].mIsHuman)
				return;
			if (mStartTicks > 0 && command.mKind != Command::LEAVE)
				return;
			const bool hasWho = (command.mWho >= 0 && command.mWho < getNumPlayers());
			switch (command.mKind)
			{
				case Command::SAY:
					if ((needsWho(command.mSay) && (!hasWho || command.mWho == index || (mPlayers[command.mWho].mIsOut && !isAboutLocked(command.mSay)))) || (needsPlace(command.mSay) && (command.mPlace < 0 || !getMap().hasRoom(command.mPlace))))
						break;
					say(index, command.mSay, hasWho ? command.mWho : -1, (command.mPlace >= 0 && command.mPlace < ((command.mSay == Say::WAWARIO) ? NUM_WAWARIO_TALKS : (command.mSay == Say::OPINION) ? (hasRapped() ? wawaraps::NUM_OPINIONS : 0) : getMap().getNumRooms())) ? command.mPlace : -1);  break;
				case Command::SWAP:
					if (canSwap(index) && hasWho && command.mPlace >= 0 && command.mPlace < getNumPlayers() && command.mPlace != command.mWho && !mPlayers[command.mWho].mIsOut && !mPlayers[command.mPlace].mIsOut)
					{
						mSwap[0] = command.mWho;
						mSwap[1] = command.mPlace;
					}
					break;
				case Command::GUESS:
					if (canGuess(index) && hasWho && command.mWho != index && !mPlayers[command.mWho].mIsOut && command.mPlace > (int)Guess::NONE && command.mPlace < (int)Guess::NUM)
					{
						mGuessBy = index;
						mGuessWho = command.mWho;
						mGuess = (Guess)command.mPlace;
					}
					break;
				case Command::VOTE:		vote(index, hasWho ? command.mWho : (command.mPlace == 1 && isWawarioAround()) ? WAWARIO_VOTE : SKIP_VOTE);  break;
				case Command::READY:	if (mPhase == Phase::TALKING) setReady(index);  break;
				case Command::FINISH:	if (mPhase == Phase::PLAYING) finishWork(index);  break;
				case Command::CANCEL:	cancelWork(index);  break;
				case Command::THINK:	hesitate(index);  break;
				case Command::EMOTE:
					if (mPlayers[index].mIsOut && command.mPlace >= 0 && command.mPlace < NUM_EMOTES)
						show(index, (Emote)command.mPlace);
					break;
				case Command::BOO:
				case Command::CHEER:
					// The first word counts
					if (isJudging())
						((command.mKind == Command::CHEER) ? mRap.mCheers : mRap.mJeers) |= ((mRap.mCheers | mRap.mJeers) >> index & 1) ? 0 : (1u << index);
					else if (isRapping() && command.mKind == Command::BOO)
						mRap.mBoos |= (1u << index);
					break;
				case Command::LEAVE:
				{
					Player& player = mPlayers[index];
					Mind& mind = mMinds[index];
					player.mIsHuman = false;
					player.mRepairs = false;
					player.mWorkTicks = std::max(player.mWorkTicks, 2 * TICKS);
					mind.mPlan = Plan::IDLE;
					mind.mPlanTicks = 0;
					mind.mPause = 60;
					mind.mStuck = 0;
					mind.mTurn = std::max(mind.mTurn, 60);
					mind.mVoteAt = mPhaseTicks + 60 + (int)random(3 * TICKS);
					break;
				}
				default:  break;
			}
		}

		uint32_t Game::getChecksum() const
		{
			uint32_t hash = 2166136261u;
			const auto add = [&](uint32_t value)  { hash = (hash ^ value) * 16777619u; hash ^= hash >> 15; };
			const auto addFloat = [&](float value)  { uint32_t bits = 0; memcpy(&bits, &value, 4); add(bits); };
			add(mRandom);
			add(mTick);
			add((uint32_t)mLightTicks | ((uint32_t)mPrints.size() << 16));
			add((uint32_t)mPhase | ((uint32_t)mPhaseTicks << 4));
			add((uint32_t)mSabotage | ((uint32_t)mSabotageTicks << 4));
			add((uint32_t)mLines.size() | ((uint32_t)mCapsules.size() << 16) | ((uint32_t)mBombs.size() << 24));
			add((uint32_t)mDoorPause | ((uint32_t)(mCornered + 1) << 16) | ((uint32_t)(mSwap[0] + 1) << 21) | ((uint32_t)(mSwap[1] + 1) << 26));
			add((uint32_t)(mGuessBy + 1) | ((uint32_t)(mGuessWho + 1) << 8) | ((uint32_t)mGuess << 16));
			add((uint32_t)mVisitTicks | ((uint32_t)mVisitor.mStage << 14) | ((uint32_t)mVisitor.mGag << 17) | ((uint32_t)(mVisitor.mTarget + 1) << 21));
			add((uint32_t)(mRap.mTrack + 1) | ((uint32_t)(mRap.mVictim + 1) << 6) | ((uint32_t)mRap.mTicks << 12) | ((uint32_t)mOpinions << 28));
			add(mRap.mBoos ^ (mRap.mCheers << 7) ^ (mRap.mJeers << 13));
			add(mFans ^ (mBooers << 9));
			addFloat(mVisitor.mX);
			for (const Illusion& illusion : mIllusions)
			{
				add((uint32_t)illusion.mKind | ((uint32_t)illusion.mBy << 2) | ((uint32_t)illusion.mAs << 8) | ((uint32_t)illusion.mTicks << 14) | ((uint32_t)illusion.mGone << 26));
				addFloat(illusion.mBody.mX + illusion.mBody.mY * 4096.0f);
			}
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				const Player& player = mPlayers[k];
				add((uint32_t)player.mDazeTicks | ((uint32_t)player.mTrick << 10) | ((uint32_t)(player.mSampleBefore + 1) << 12));
				add((uint32_t)player.mStunTicks | ((uint32_t)player.mDizzyTicks << 10) | ((uint32_t)player.mStinkTicks << 20));
				addFloat(player.mX);
				addFloat(player.mY);
				addFloat(player.mSpeedX);
				add((player.mIsOut ? 1 : 0) | (player.mIsHuman ? 2 : 0) | ((uint32_t)(player.mStation + 1) << 4) | ((uint32_t)(player.mVent + 1) << 12) | ((uint32_t)player.getJobsDone() << 20));
				add((uint32_t)(player.mRide + 1) | ((uint32_t)player.mRideTicks << 8));
				add((uint32_t)player.mWatch | ((uint32_t)player.mCam << 2) | ((uint32_t)player.mCamPause << 5));
				addFloat(player.mLookX + player.mLookY * 4096.0f);
				add((player.mSeeks ? 1 : 0) | ((uint32_t)(player.mBehind + 1) << 1) | ((uint32_t)player.mDisguise << 9) | ((uint32_t)player.mSearchTicks << 14) | ((uint32_t)player.mFinds << 22));
				add((uint32_t)mVotes[k]);
				if (k < mHoles.size())
					add((uint32_t)(mHoles[k].mRoom * 1000 + mHoles[k].mX));
				add((uint32_t)player.mSkillTicks | ((uint32_t)player.mHackTicks << 14) | (player.mChecks ? 0x40000000u : 0) | (player.mHypnotized ? 0x80000000u : 0));
				add((uint32_t)player.mHypnoTicks | ((uint32_t)(player.mMedic + 1) << 12) | ((uint32_t)(player.mSample + 1) << 17) | ((uint32_t)(player.mScene + 1) << 22));
				add((uint32_t)player.mPreyTicks | ((uint32_t)(player.mPrey + 1) << 14) | (player.mHasProof ? 0x80000000u : 0));
				for (size_t i = 0; i < mPlayers.size(); ++i)
					addFloat(mMinds[k].mSuspicion[i]);
			}
			return hash;
		}

		bool Game::say(int index, Say say, int who, int place)
		{
			if (!canSay(index) || (say == Say::ALLWRONG && mCornered != index) || (isHard(say) && (!isShowdown() || (mCornered == index) != (say == Say::HARDALIBI || say == Say::HARDJOB))))
				return false;
			mMinds[index].mTurn = 60;
			addLine(index, say, who, place);
			return true;
		}

		float Game::getCredibility(int player) const
		{
			// Those who accuse somebody in each meeting aren't taken seriously anymore, even less if they were wrong
			const Habits& habits = mHabits[player];
			return 1.0f / (1.0f + (float)std::max(habits.mAccusations - 2, 0) * 0.20f + (float)habits.mMistakes * 0.35f);
		}

		void Game::judgeTalking()
		{
			// How somebody has behaved in this meeting, not only what they've said
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				int lines = 0;
				bool hasReason = false;
				for (const Line& line : mLines)
				{
					if (line.mFrom != k || line.mSay == Say::FOUND || line.mSay == Say::CALLED)
						continue;
					++lines;
					hasReason = hasReason || isPressing(line.mSay) || line.mSay == Say::ONCAMS || line.mSay == Say::CAMKILL || line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::TAMPER || line.mSay == Say::SAW || line.mSay == Say::HEADING ||
								line.mSay == Say::NEAR || line.mSay == Say::SUSPECT || line.mSay == Say::LAZY || line.mSay == Say::ALWAYS || line.mSay == Say::ASK_DOING || line.mSay == Say::BET || line.mSay == Say::WATCH || line.mSay == Say::ASK_PLACE;
				}
				float change = 0.0f;
				if (lines == 0)
					change += 0.05f * (float)std::min(++mHabits[k].mSilences, 3);		// Very quiet over there
				else if (lines > 9)
					change += 0.02f * (float)std::min(lines - 9, 6);					// Talks and talks and talks
				if (k == mCaller && mMeetingPlace < 0 && !hasReason)
					change += 0.14f;													// And why did they press the button?
				if (change == 0.0f)
					continue;
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (bot != k && !mPlayers[bot].mIsHuman && !mPlayers[bot].mIsOut)
						suspect(bot, k, change * (0.6f + randomFloat() * 0.8f));
				}
			}
		}

		bool Game::isDirect(int from, int who) const
		{
			const Line* question = (who >= 0) ? getQuestion(from) : nullptr;
			return (nullptr != question && question->mFrom == who && question->mWho == from);
		}

		const Line* Game::getQuestion(int player) const
		{
			// Everything that's still waiting for an answer. What's meant for them comes before what's meant for all, and a question before a remark
			const bool isHuman = mPlayers[player].mIsHuman;
			std::vector<const Line*> open;
			// (People get asked about what's been said last, they can't look for something that's scrolled away)
			const auto getUrgency = [&](const Line& line)  { return (isAskingAll(line.mSay) || line.mSay == Say::ASK_ALL) ? 0 : (!isHuman && line.mWho == player && isQuestion(line.mSay)) ? 2 : 1; };
			const auto pick = [&]()
			{
				const Line* best = nullptr;
				for (const Line* line : open)
				{
					if (nullptr == best || getUrgency(*line) >= getUrgency(*best))
						best = line;
				}
				return best;
			};
			for (const Line& line : mLines)
			{
				if (line.mFrom == player)
				{
					const Line* const answered = isHuman ? pick() : nullptr;
					if (nullptr == answered)
						open.clear();
					// One answer for each of them, so nobody's missed
					const int to = (nullptr != answered) ? answered->mFrom : -1;
					open.erase(std::remove_if(open.begin(), open.end(), [&](const Line* other) { return other->mFrom == to || getUrgency(*other) == 0; }), open.end());
				}
				else if (mPlayers[line.mFrom].mIsOut)
					continue;
				else if (isAskingAll(line.mSay) || line.mSay == Say::ASK_ALL)
					open.push_back(&line);
				else if (line.mWho == player && isNice(line.mSay) && (!isHuman || line.mSay == Say::GRATEFUL || line.mSay == Say::GOODIDEA || line.mSay == Say::GLADROLE))
					{}							// Nothing to answer. At most a thank you
				else if (isHuman && isClosing(line.mSay))
					{}							// The same with whatever they say about themselves
				else if (line.mWho == player)
					open.push_back(&line);
				else if (line.mTo == player && !getComebacks(line).empty())
					open.push_back(&line);			// That was an answer to them. Is it good enough?
			}
			// Remarks don't matter any more after a while
			open.erase(std::remove_if(open.begin(), open.end(), [&](const Line* line) { return isHuman && getUrgency(*line) == 1 && line->mTick + (isQuestion(line->mSay) ? 45 : 25) * TICKS < mTick; }), open.end());
			return pick();
		}

		const Line* Game::getRemark(int player) const
		{
			for (size_t k = mLines.size(); k > 0; --k)
			{
				const Line& line = mLines[k - 1];
				if (line.mFrom == player || line.mTick + 14 * TICKS < mTick)
					break;
				if (line.mFrom >= 0 && !mPlayers[line.mFrom].mIsOut && (line.mTo == player || line.mWho == player) && !isAskingAll(line.mSay) && !getComebacks(line).empty())
					return &line;
			}
			return nullptr;
		}

		bool Game::doesFit(int of, const Line& line, Say reply) const
		{
			// The same as what the others think about before they say something, but without any luck
			const Mind& mind = mMinds[of];
			const Player& player = mPlayers[of];
			const int from = line.mFrom;
			const bool lies = isHunter(of);
			if (from < 0)
				return true;
			const auto wasThere = [&](int seconds)  { return line.mPlace >= 0 && nullptr != findNote(of, of, line.mPlace, seconds * TICKS); };
			const bool sawThem = (mMeetingPlace >= 0 && nullptr != findNote(of, from, mMeetingPlace, 25 * TICKS));
			const bool hasDone = std::any_of(player.mJobs.begin(), player.mJobs.end(), [](const Job& job) { return job.mDone; });
			if (hasBeenSaid(reply, of) && reply != Say::FAIRPOINT && reply != Say::ASK_EVIDENCE && reply != Say::WHATEVER)
				return false;
			switch (reply)
			{
				case Say::STOODBY: case Say::NOREPORT: case Say::WALKEDOFF: case Say::WHATDOING: case Say::ONLYYOU: case Say::INROOM: case Say::FRESH:
					return isAboutCapsule() && from != mCaller && (lies || sawThem);
				case Say::ABOUTTO: case Say::FORHELP: case Say::DIDNTSEE:
					return isAboutCapsule() && of != mCaller && (lies || nullptr != findNote(of, of, mMeetingPlace, 25 * TICKS));
				case Say::YOUTOO:		return from == mCaller || sawThem;
				case Say::THROUGHVENT:	return isAboutCapsule() && hasVent(mMeetingPlace);
				case Say::NOTSELF:		return of == mCaller && isAboutCapsule();
				case Say::DUMBSPY:		return isAboutCapsule();
				case Say::DARK:			return wasDark();
				case Say::NOTATCAMS:	return lies || (hasRecentlySeen(of, from, 10 * TICKS) && mind.mSeen[from].mRoom != getLookout().mCamsRoom && mind.mSeen[from].mRoom != getLookout().mScopeRoom);
				case Say::WATCHING:		return lies || hasWatched(of);
				case Say::MAYVENT:		return lies || player.mRole == Role::ENGINEER;
				case Say::NOLOG:
				{
					int seconds = 0;
					return getLogged(from, seconds) < 0;
				}
				case Say::REALDET:		return lies || player.mRole == Role::DETECTIVE;
				case Say::NOCLUES:		return !isAnyoneLocked();
				case Say::SHOWYOU:		return lies || player.mRole != Role::NONE;
				case Say::THATSME:		return player.mRole != Role::NONE && (lies || player.mRole == (Role)line.mExtra);
				case Say::GLADROLE:		return !lies || player.mRole != (Role)line.mExtra;
				case Say::MYJOB: case Say::MIDJOB:	return lies || hasDone || player.mInterrupted >= 0;
				case Say::JOBSDONE: case Say::BARMOVED:	return lies || hasDone;
				case Say::NOJOB:		return !hasDone;
				case Say::SHORTCUT:		return line.mSay == Say::VENTJUMP || line.mPlace >= 0;
				case Say::CORNER: case Say::JUSTMISSED:	return lies || wasThere(60);
				case Say::WASNTME: case Say::NOTREALME:	return lies || !wasThere(60);
				case Say::NOBODYSAW:	return !mind.mSeenWork[from];
				case Say::PROOF: case Say::WITNESS:	return lies || mind.mCertain[from] || mind.mSuspicion[from] > 0.8f;
				case Say::LOCKEDIN:		return lies || wasLockedIn(of);
				case Say::NOTSHUT:		return lies || (!wasShut(line.mPlace) && wasThere(40));
				case Say::SAMEWAY: case Say::STICKWITH:	return true;
				case Say::OTHERWAY:		return lies || mind.mChased[from] >= 2 * TICKS;
				case Say::ASK:			return mMinds[from].mClaim < 0;
				case Say::WHATEVER:		return line.mDepth >= 1;
				case Say::VOTEDARE:		return lies || player.mRole == Role::JESTER;
				case Say::JESTERISH:	return mSetup.mHasRoles && (line.mSay == Say::VOTEDARE || getOddness(from) > 0);
				default:				return true;
			}
		}

		int Game::getSeconds(int from, int who, int place) const
		{
			const Note* note = (who >= 0 && place >= 0) ? findNote(from, who, place, 90 * TICKS) : nullptr;
			if (nullptr == note)
				return 5 + 5 * ((from * 7 + who * 3 + place) % 5);			// Sounds just as good
			return clampTo((int)((mMeetingTick - note->mTick) / TICKS + 2) / 5 * 5, 5, 90);
		}

		bool Game::isAnyoneLocked() const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut && !mPlayers[k].mWasThrown)
					return true;
			}
			return false;
		}

		int Game::getChaser(int player) const
		{
			int best = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != player && !mPlayers[k].mIsOut && mMinds[player].mChased[k] >= 3 * TICKS && (best < 0 || mMinds[player].mChased[k] > mMinds[player].mChased[best]))
					best = k;
			}
			return best;
		}

		const Capsule* Game::getReported() const
		{
			const Capsule* best = nullptr;
			for (const Capsule& capsule : mCapsules)
			{
				if (mMeetingPlace >= 0 && getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)) == mMeetingPlace && (nullptr == best || best->mIsOld))
					best = &capsule;
			}
			return best;
		}

		bool Game::findVentTrip(int from, int who, int& outBefore, int& outAfter, bool& outFast) const
		{
			outFast = false;
			bool found = false;
			const std::vector<Note>& notes = mMinds[from].mNotes[who];
			for (size_t k = notes.size(); k > 1 && !outFast; --k)
			{
				const Note& before = notes[k - 2];
				const Note& after = notes[k - 1];
				if (before.mTick < mWorkTick)
					break;							// Everybody was at the table in between
				const uint32_t ticks = after.mSince - before.mTick;
				if (!haveTunnel(before.mRoom, after.mRoom) || areNeighbors(before.mRoom, after.mRoom) || ticks > 40 * TICKS)
					continue;
				const bool isFast = !canHaveWalked(before.mRoom, after.mRoom, ticks);
				if (found && !isFast)
					continue;						// The latest one, unless there's a better one
				found = true;
				outFast = isFast;
				outBefore = before.mRoom;
				outAfter = after.mRoom;
			}
			return found;
		}

		int Game::countJobsDone(int player) const
		{
			int count = 0;
			for (const Job& job : mPlayers[player].mJobs)
				count += job.mDone ? 1 : 0;
			return count;
		}

		int Game::getJobsToTell(int player) const
		{
			return (isHunter(player) || isNeutral(player)) ? (2 + (int)((mMeetingTick / 7 + (uint32_t)player) % 3)) : countJobsDone(player);
		}

		bool Game::knowsTheSpy(int bot) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != bot && !mPlayers[k].mIsOut && mMinds[bot].mCertain[k])
					return true;
			}
			return false;
		}

		bool Game::canDeny(int from, int who, int& outOther) const
		{
			outOther = -1;
			const int claim = mMinds[who].mClaim;
			if (claim < 0 || from == who || nullptr == findNote(from, from, claim, 25 * TICKS))
				return false;
			uint32_t latest = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == from || k == who || mPlayers[k].mIsOut)
					continue;
				const Note* note = findNote(from, k, claim, 25 * TICKS);
				if (nullptr != note && note->mRoom == claim && note->mTick >= latest)
				{
					outOther = k;
					latest = note->mTick;
				}
			}
			return nullptr == findNote(from, who, claim, 60 * TICKS);
		}

		int Game::getContradiction(int from, int who) const
		{
			const int claim = mMinds[who].mClaim;
			const std::vector<Note>& notes = mMinds[from].mNotes[who];
			if (claim < 0 || from == who || notes.empty() || notes.back().mTick + 9 * TICKS < mMeetingTick)
				return -1;
			const int seen = notes.back().mRoom;
			return (nullptr != findNote(from, who, claim, 20 * TICKS) || areNeighbors(seen, claim)) ? -1 : seen;
		}

		std::vector<Line> Game::getEvidence(int from, int who) const
		{
			std::vector<Line> list;
			const Line* accusation = nullptr;
			for (const Line& line : mLines)
				accusation = (line.mFrom == from && line.mWho == who && isAccusation(line.mSay)) ? &line : accusation;
			if (nullptr == accusation || who < 0 || mPlayers[who].mIsOut)
				return list;
			const auto add = [&](Say say, int about, int place)
			{
				for (const Line& line : list)
				{
					if (line.mSay == say && line.mPlace == place)
						return;
				}
				Line line;
				line.mSay = say;
				line.mFrom = (int8_t)from;
				line.mWho = (int8_t)about;
				line.mPlace = (int8_t)place;
				line.mExtra = (int8_t)((say == Say::CALLWITNESS) ? -1 : getSeconds(from, about, place));
				list.push_back(line);
			};
			const std::vector<Note>& notes = mMinds[from].mNotes[who];
			const bool isVent = (accusation->mSay == Say::VENTED || accusation->mSay == Say::HARDVENT || accusation->mSay == Say::DETAILVENT);
			const int center = (accusation->mPlace >= 0) ? accusation->mPlace : (mMeetingPlace >= 0) ? mMeetingPlace : getMap().mHall;
			if (isVent && accusation->mPlace >= 0)
				add(Say::DETAILVENT, who, accusation->mPlace);
			int place = -1;
			uint32_t tick = mMeetingTick;
			for (size_t k = notes.size(); k > 0 && list.size() < 2; --k)
			{
				if (notes[k - 1].mTick + 90 * TICKS < mMeetingTick)
					break;
				add(Say::DETAILSAW, who, notes[k - 1].mRoom);
				if (place < 0)
				{
					place = notes[k - 1].mRoom;
					tick = notes[k - 1].mTick;
				}
			}
			if (place < 0)
			{
				// Out of thin air
				place = center;
				add(Say::DETAILSAW, who, center);
			}
			// Was there somebody else?
			int other = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == from || k == who || mPlayers[k].mIsOut)
					continue;
				const Note* note = findNote(from, k, place, 90 * TICKS);
				if (nullptr != note && note->mTick + 10 * TICKS > tick && note->mTick < tick + 10 * TICKS)
				{
					other = k;
					break;
				}
			}
			for (int k = 0; k < getNumPlayers() && other < 0 && (isHunter(from) || isNeutral(from)); ++k)
				other = (k != from && k != who && !mPlayers[k].mIsOut) ? k : other;
			if (other >= 0)
				add(Say::CALLWITNESS, other, place);
			return list;
		}

		const Line* Game::getDispute(int player) const
		{
			const Line* dispute = nullptr;
			const size_t first = (mLines.size() > 7) ? (mLines.size() - 7) : 0;
			for (size_t k = first; k < mLines.size(); ++k)
			{
				const Line& line = mLines[k];
				if (line.mFrom == player)
					dispute = nullptr;
				else if (line.mWho >= 0 && line.mWho != player && isAccusation(line.mSay) && !mPlayers[line.mWho].mIsOut && !mPlayers[line.mFrom].mIsOut)
					dispute = &line;
			}
			return dispute;
		}

		bool Game::hasHumans(bool onlyActive) const
		{
			for (const Player& player : mPlayers)
			{
				if (player.mIsHuman && !(onlyActive && player.mIsOut))
					return true;
			}
			return false;
		}

		int Game::getReadingTicks(const Line& line) const
		{
			// CPUs are quick, everybody else wants to read it
			if (!hasHumans(false))
				return 85;
			static const std::vector<std::string> NAMES(MAX_PLAYERS, "SOMEBODY");
			return 110 + (int)getText(line, NAMES.data()).length() * 7 / 2;
		}

		void Game::await(const Line& line)
		{
			if (line.mFrom == mAwaited)
				mAwaited = -1;
			if (line.mFrom == mThinking)
				mThinkTicks = 0;
			const int who = (line.mWho < 0 && line.mDepth > 0 && line.mDepth < 5) ? line.mTo : line.mWho;
			if (who < 0 || who == line.mFrom || !mPlayers[who].mIsHuman || mPlayers[who].mIsOut || mReady[who] || isClosing(line.mSay))
				return;
			mAwaited = who;
			mAwaitedTicks = (isQuestion(line.mSay) ? 16 : 11) * TICKS;
			mHoldTicks = std::min((isQuestion(line.mSay) ? 9 : 6) * TICKS + getReadingTicks(line) / 2, mHoldBudget);
		}

		int Game::getTalkingTicks() const
		{
			const int more = std::max(getNumPlayers() - 10, 0) * 3 * TICKS;		// A big ship has a lot to talk about
			for (const Player& player : mPlayers)
			{
				if (player.mIsHuman && !player.mIsOut)
					return TALKING_TICKS + 70 * TICKS + more;		// They have to read all that, and find their words
			}
			return TALKING_TICKS + more;
		}

		uint32_t Game::getCompany(int from, int place) const
		{
			uint32_t company = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Note* note = (k != from && !mPlayers[k].mIsOut) ? findNote(from, k, place, 12 * TICKS) : nullptr;
				if (nullptr != note && !note->mByCam)
					company |= 1u << k;
			}
			if (company == 0 && (isHunter(from) || isNeutral(from)))
			{
				for (int k = 1, count = 0; k < getNumPlayers() && count < 2; ++k)
				{
					const int who = (from + k * 3) % getNumPlayers();
					if (who == from || mPlayers[who].mIsOut || ((company >> who) & 1) != 0)
						continue;
					company |= 1u << who;
					++count;
				}
			}
			int others = 0;
			bool isEverybody = true;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == from || mPlayers[k].mIsOut)
					continue;
				++others;
				isEverybody = isEverybody && ((company >> k) & 1) != 0;
			}
			return (isEverybody && others >= 3) ? (company | Line::EVERYBODY) : company;
		}

		bool Game::areOthersDone(int index) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == index || mPlayers[k].mIsOut)
					continue;
				if (mPlayers[k].mIsHuman)
					return true;					// They decide that together
			}
			if (mPhase != Phase::TALKING || mSilence > 5 * TICKS)
				return true;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Mind& mind = mMinds[k];
				if (k != index && !mPlayers[k].mIsOut && (mind.mSpoken == 0 || mind.mAskedBy >= 0 || mind.mHasComeback))
					return false;
			}
			return true;
		}

		void Game::setReady(int index)
		{
			if (!areOthersDone(index))
				return;
			mReady[index] = true;
			if (mAwaited == index)
				mAwaited = -1;
			if (mThinking == index)
				mThinkTicks = 0;
		}

		void Game::hesitate(int index)
		{
			if (!canSay(index) || mReady[index] || (mThinkTicks > 0 && mThinking != index))
				return;
			mThinking = index;
			mThinkTicks = 5 * TICKS;
		}

		void Game::startRap()
		{
			// Somebody has to be the victim, and nobody's safe
			std::vector<int> players;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (!mPlayers[k].mIsOut)
					players.push_back(k);
			}
			mRapAt = 0;
			if (players.empty())
				return;
			mRap = Rap();
			mRap.mVictim = (int8_t)players[random((uint32_t)players.size())];
			mRap.mTrack = (int8_t)((mSetup.mFirstRap + mRapsDone) % wawaraps::NUM_TRACKS);
			mRap.mVerdictAt = Rap::GRAB_TICKS + wawaraps::getTrack(mRap.mTrack).mTicks + 20;
			mRap.mEnd = mRap.mVerdictAt + Rap::VERDICT_TICKS + Rap::END_TICKS;
			++mRapsDone;
			addEvent(Event::RAP, mRap.mVictim);
		}

		void Game::updateRap()
		{
			// Everything else has to wait, the clock as well
			++mRap.mTicks;
			++mOvertime;
			if (!mRap.mBooed && mRap.mTicks > Rap::GRAB_TICKS && mRap.mTicks < mRap.mVerdictAt)
			{
				// Those who are still there decide. The ones who are out only do if there's nobody else
				uint32_t humans = 0;
				uint32_t flickies = 0;
				for (int k = 0; k < getNumPlayers(); ++k)
					((mPlayers[k].mIsOut) ? flickies : humans) |= mPlayers[k].mIsHuman ? (1u << k) : 0;
				humans = (humans != 0) ? humans : flickies;
				if (humans != 0 && (mRap.mBoos & humans) == humans)
				{
					mRap.mBooed = true;
					mRap.mEnd = mRap.mTicks + Rap::END_TICKS;
					mRap.mJeers = mRap.mBoos;
					remember();
					addEvent(Event::BOOED, mRap.mVictim);
				}
			}
			if (isJudging())
			{
				// The CPUs make up their minds one after the other. Good taste is widespread, but there's always somebody
				const int ticks = mRap.mTicks - mRap.mVerdictAt;
				bool areAllDone = true;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const uint32_t bit = 1u << k;
					const bool hasVoted = ((mRap.mCheers | mRap.mJeers) & bit) != 0;
					if (!hasVoted && !mPlayers[k].mIsHuman && ticks >= 40 + (k * 73 + mRap.mTrack * 31) % 190)
						((random(100) < ((k == mRap.mVictim) ? 5u : 19u)) ? mRap.mCheers : mRap.mJeers) |= bit;
					else
						areAllDone = areAllDone && hasVoted;
				}
				if (areAllDone || ticks >= Rap::VERDICT_TICKS)
				{
					mRap.mIsDecided = true;
					mRap.mEnd = mRap.mTicks + Rap::END_TICKS;
					remember();
					addEvent(Event::VERDICT, mRap.mVictim);
				}
			}
			if (mRap.mTicks < mRap.mEnd)
				return;
			int bots = 0;
			for (const Player& player : mPlayers)
				bots += (!player.mIsHuman && !player.mIsOut) ? 1 : 0;
			mOpinions = std::min(2 + (int)random(2), bots);
			mOpinionPause = 30;
			mSilence = 0;
			addEvent(Event::RAP_ENDS, mRap.mVictim);
		}

		void Game::remember()
		{
			// Whoever has changed their mind since the last track is forgiven. Or not
			mFans = (mFans & ~mRap.mJeers) | mRap.mCheers;
			mBooers = (mBooers & ~mRap.mCheers) | mRap.mJeers;
		}

		void Game::updateOpinions()
		{
			// The victim comes first, if that's a CPU
			++mOvertime;
			if (--mOpinionPause > 0)
				return;
			const auto hasSpoken = [&](int player)  { return std::any_of(mLines.begin(), mLines.end(), [&](const Line& line) { return line.mSay == Say::OPINION && line.mFrom == player; }); };
			std::vector<int> bots;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (!mPlayers[k].mIsHuman && !mPlayers[k].mIsOut && !hasSpoken(k))
					bots.push_back(k);
			}
			--mOpinions;
			if (bots.empty())
			{
				mOpinions = 0;
				return;
			}
			const bool isVictim = (std::find(bots.begin(), bots.end(), (int)mRap.mVictim) != bots.end());
			const int bot = isVictim ? (int)mRap.mVictim : bots[random((uint32_t)bots.size())];
			int opinion = mRap.mTrack;
			for (int tries = 0; tries < 6 && !isVictim; ++tries)
			{
				opinion = wawaraps::NUM_TRACKS + (int)random(wawaraps::NUM_REVIEWS);
				if (std::none_of(mLines.begin(), mLines.end(), [&](const Line& line) { return line.mSay == Say::OPINION && line.mExtra == opinion; }))
					break;
			}
			addLine(bot, Say::OPINION, -1, opinion);
			mOpinionPause = 110;
			mNextLine = std::max(mNextLine, 110);
		}

		void Game::updateTalking()
		{
			if (isRapping())
			{
				updateRap();
				return;
			}
			if (mOpinions > 0)
			{
				updateOpinions();
				return;
			}
			if (mAwaited >= 0)
			{
				// Their answer may still come, but nobody stands around until then
				if (!mPlayers[mAwaited].mIsHuman || mPlayers[mAwaited].mIsOut || --mAwaitedTicks <= 0)
					mAwaited = -1;
			}
			if (mThinkTicks > 0)
			{
				// Somebody's looking for the right words
				--mThinkBudget[mThinking];
				if (mThinkBudget[mThinking] <= 0 || mPlayers[mThinking].mIsOut || !mPlayers[mThinking].mIsHuman)
					mThinkTicks = 0;
				else
					--mThinkTicks;
			}
			else if (mAwaited < 0)
				++mSilence;
			// Whoever has just been spoken to gets a moment for the answer
			const bool isHolding = (mAwaited >= 0 && mHoldTicks > 0);
			if (isHolding)
			{
				--mHoldTicks;
				--mHoldBudget;
				++mOvertime;
			}
			if (mRapAt > 0 && (int)mLines.size() >= mRapAt && mAwaited < 0 && mThinkTicks <= 0 && !isHolding && mCornered < 0 && mTick > mLines.back().mTick + 70)
			{
				// Not while somebody's waiting for an answer
				bool isQuiet = true;
				for (int k = 0; k < getNumPlayers(); ++k)
					isQuiet = isQuiet && (mPlayers[k].mIsOut || mPlayers[k].mIsHuman || mMinds[k].mAskedBy < 0);
				if (isQuiet)
				{
					startRap();
					return;
				}
			}
			--mNextLine;
			bool humansReady = true;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				Mind& mind = mMinds[k];
				--mind.mTurn;
				if (mPlayers[k].mIsHuman)
					humansReady = humansReady && mReady[k];
			}
			if (mNextLine <= 0 && !isHolding)
			{
				// Those who got asked come first
				const auto getUrgency = [](const Mind& mind)  { return (mind.mAskedBy >= 0) ? 2 : (mind.mAskedAll != Say::NONE) ? 1 : 0; };
				int next = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Mind& mind = mMinds[k];
					if (mPlayers[k].mIsOut || mPlayers[k].mIsHuman || (mind.mTurn > 0 && mind.mAskedBy < 0))
						continue;
					// The one who's just been spoken to
					const bool isMeant = (!mLines.empty() && mLines.back().mWho == k && (mind.mAskedBy >= 0 || mind.mTurn <= 60));
					if (isMeant)
					{
						next = k;
						break;
					}
					if (next < 0 || getUrgency(mind) > getUrgency(mMinds[next]) || (getUrgency(mind) == getUrgency(mMinds[next]) && mind.mTurn < mMinds[next].mTurn))
						next = k;
				}
				if (next >= 0)
					speak(next);
			}
			bool anyHuman = false;
			for (const Player& player : mPlayers)
				anyHuman = anyHuman || (player.mIsHuman && !player.mIsOut);
			// Whoever is in the middle of a sentence may finish it
			const bool isInTime = (mPhaseTicks < getTalkingTicks() + mOvertime || (mThinkTicks > 0 && ++mGraceTicks < 7 * TICKS));
			if (!isInTime || (mSilence > (anyHuman ? 16 : 7) * TICKS) || (anyHuman && humansReady && mPhaseTicks > 120))
			{
				if (mRapAt > 0)
				{
					startRap();						// One moment! Nobody votes before they've heard this!
					return;
				}
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// No answer is an answer, too
					const Line* question = getQuestion(k);
					if (!mPlayers[k].mIsHuman || mPlayers[k].mIsOut || nullptr == question || !isQuestion(question->mSay))
						continue;
					for (int bot = 0; bot < getNumPlayers(); ++bot)
					{
						if (bot != k && !mPlayers[bot].mIsHuman)
							suspect(bot, k, (bot == question->mFrom) ? 0.12f : 0.05f);
					}
				}
				judgeTalking();
				for (const Line& line : mLines)
				{
					// A role that nobody has disproved counts for something
					if (line.mSay != Say::CLAIM || mPlayers[line.mFrom].mIsOut)
						continue;
					bool isOpen = true;
					for (const Line& other : mLines)
						isOpen = isOpen && !(other.mWho == line.mFrom && (other.mSay == Say::THATSME || (other.mSay == Say::YES && (Say)(uint8_t)other.mExtra == Say::THATSME)));
					for (int k = 0; k < getNumPlayers(); ++k)
						isOpen = isOpen && (k == line.mFrom || mMinds[k].mRoleClaim != (Role)line.mExtra);
					for (int k = 0; k < getNumPlayers() && isOpen; ++k)
					{
						if (k != line.mFrom && !mPlayers[k].mIsOut && !mPlayers[k].mIsHuman && !isHunter(k) && !mMinds[k].mCertain[line.mFrom])
							suspect(k, line.mFrom, -0.16f * (0.4f + mMinds[k].mTraits.mGullible));
					}
				}
				setPhase(Phase::VOTING);
				mAllVotedTicks = 0;
				addEvent(Event::VOTE);
				for (int k = 0; k < getNumPlayers(); ++k)
					mMinds[k].mVoteAt = 40 + (int)((1.3f - mMinds[k].mTraits.mBold) * (float)random(8 * TICKS));
			}
		}

		void Game::speak(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			const Personality& personality = mMinds[bot].mTraits;
			const int asked = mind.mAskedBy;
			mind.mAskedBy = -1;
			mind.mTurn = 260 + (int)((1.4f - personality.mTalkative) * (float)random(700));
			++mind.mSpoken;
			if (asked < 0 && mind.mAskedAll == Say::NONE && talkToWawario(bot))
				return;

			// The place to talk about: spies don't admit having been there
			int place = player.getRoom();
			if (mind.mClaim >= 0)
				place = mind.mClaim;
			else if (isHunter(bot) && (place == mMeetingPlace || random(6) == 0))
			{
				const int neighbor = (place % getMap().mPerDeck == 0) ? (place + 1) : (place % getMap().mPerDeck == getMap().mPerDeck - 1) ? (place - 1) : (place + ((random(2) == 0) ? 1 : -1));
				place = (random(3) == 0 || !getMap().hasRoom(neighbor)) ? randomRoom() : neighbor;
				while (place == mMeetingPlace || !getMap().hasRoom(place))
					place = (place + 1) % getMap().getNumRooms();		// Not by decks: on some maps there's just one room in a column
			}

			// Whom they'd accuse. A spy goes along with the others, and never accuses their own kind
			int top = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || (player.mIsSpy && mPlayers[k].mIsSpy))
					continue;
				if (top < 0 || mind.mSuspicion[k] > mind.mSuspicion[top])
					top = k;
			}
			if (showdown(bot, place))
				return;
			// An answer first, whatever else is on their mind. That comes right after it
			if (asked >= 0 || mind.mAskedAll != Say::NONE)
			{
				const Say question = (asked >= 0) ? mind.mAsked : mind.mAskedAll;
				((asked >= 0) ? mind.mAsked : mind.mAskedAll) = Say::NONE;
				const bool hasMore = (top >= 0 && mind.mCertain[top] && (mind.mHeard[top] & (1u << bot)) == 0) || mind.mLiar >= 0 || mind.mAccuser >= 0;
				if (hasMore)
					mind.mTurn = std::min(mind.mTurn, 90);
				answer(bot, question, asked, top, place);
				return;
			}
			if (player.mRole == Role::DETECTIVE && !mind.mToldTrace && player.mHasTrace && mPhaseTicks > 3 * TICKS && random(3) == 0)
			{
				int way = -1;
				const Say trace = getTrace(bot, way);
				mind.mToldTrace = true;
				if (trace != Say::NONE)
				{
					addLine(bot, trace, -1, way);
					return;
				}
			}
			if (player.mRole == Role::HUNTSMAN && player.mHasProof && !mPlayers[player.mPrey].mIsOut && !hasBeenSaid(Say::PROOF, bot))
			{
				// Caught red-handed, and everybody should know
				mind.mAccuses = player.mPrey;
				mind.mHeard[player.mPrey] |= (1u << bot);
				addLine(bot, Say::PROOF, player.mPrey, -1);
				return;
			}
			if (player.mRole == Role::DETECTIVE && player.mFindingWho >= 0 && player.mFindingWho != mind.mToldFinding && !mPlayers[player.mFindingWho].mIsOut)
			{
				const int who = player.mFindingWho;
				mind.mToldFinding = who;
				if (player.mFinding == 2)
				{
					mind.mAccuses = who;
					mind.mHeard[who] |= (1u << bot);
				}
				addLine(bot, (player.mFinding == 2) ? Say::CULPRIT : Say::CLEARED, who, -1);
				return;
			}
			if (isHunter(bot) && mSetup.mHasRoles && top >= 0 && mMeetingPlace >= 0 && mPhaseTicks > 6 * TICKS && (mind.mRoleClaim == Role::NONE || mind.mRoleClaim == Role::DETECTIVE) && !hasBeenSaid(Say::CULPRIT) && !hasBeenSaid(Say::CLEARED) && random(mind.mAccused ? 24 : 130) == 0)
			{
				// Nobody knows who's really the detective. Except for the detective
				int partner = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
					partner = (k != bot && player.mIsSpy && mPlayers[k].mIsSpy && !mPlayers[k].mIsOut) ? k : partner;
				if (partner >= 0 && random(4) == 0)
					addLine(bot, Say::CLEARED, partner, -1);
				else if (mind.mSeen[top].mRoom >= 0 && mind.mSeen[top].mRoom != mMeetingPlace && !hasBeenSaid(Say::CLUEWAY) && random(3) == 0)
					addLine(bot, Say::CLUEWAY, -1, mind.mSeen[top].mRoom);			// Made up, but they were there
				else
				{
					mind.mAccuses = top;
					addLine(bot, Say::CULPRIT, top, -1);
				}
				return;
			}
			if (const Capsule* reported = getReported())
			{
				if (!hasBeenSaid(Say::OLDONE) && reported->mIsOld && random(2) == 0)
				{
					addLine(bot, Say::OLDONE, reported->mWho, -1);
					return;
				}
			}
			if (asked < 0 && player.mIsSpy)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == bot || !mPlayers[k].mIsSpy || mPlayers[k].mIsOut)
						continue;
					int count = 0;
					for (const Line& line : mLines)
						count += (line.mWho == k && isAccusation(line.mSay)) ? 1 : 0;
					if (count == 0 || random(12) != 0)
						continue;
					if (count >= 2 && random(12) == 0 && !hasBeenSaid(Say::VOTEME))
						addLine(bot, Say::VOTEME, k, -1);
					else
						defend(bot, k);			// In the same words as anybody else
					return;
				}
			}
			if (asked < 0 && !hasBeenSaid(Say::CHASED, bot))
			{
				const int chaser = getChaser(bot);
				const bool isReal = (chaser >= 0 && !(player.mIsSpy && mPlayers[chaser].mIsSpy) && (isHunter(bot) || mind.mSuspicion[chaser] > 0.30f) && random(4) == 0);
				if (isReal || (isHunter(bot) && top >= 0 && random(150) == 0))
				{
					const int who = isReal ? chaser : top;
					mind.mAccuses = who;
					addLine(bot, Say::CHASED, who, isReal ? mind.mChasedRoom[who] : place);
					return;
				}
			}
			if (mind.mAsksProof >= 0)
			{
				const int who = mind.mAsksProof;
				mind.mAsksProof = -1;
				bool isKnown = mPlayers[who].mIsOut;
				for (const Line& line : mLines)
					isKnown = isKnown || (line.mSay == Say::ASK_EVIDENCE && line.mWho == who);
				if (!isKnown)
				{
					addLine(bot, Say::ASK_EVIDENCE, who, -1);
					return;
				}
			}
			if (top >= 0 && mind.mCertain[top] && (mind.mHeard[top] & (1u << bot)) == 0)
			{
				mind.mHeard[top] |= (1u << bot);
				mind.mAccuses = top;
				// Has somebody said it already? Then they need some help
				for (const Line& line : mLines)
				{
					if ((line.mSay == Say::WITNESS || line.mSay == Say::VENTED) && line.mWho == top && line.mFrom != bot && !mPlayers[line.mFrom].mIsOut)
					{
						addLine(bot, Say::BACK, line.mFrom, -1);
						return;
					}
				}
				if (random(7) == 0 && !hasBeenSaid(Say::PROOF))
					addLine(bot, Say::PROOF, top, -1);
				else if (mind.mSeenVent[top])
					addLine(bot, Say::VENTED, top, mind.mVentRoom[top]);
				else
					addLine(bot, Say::WITNESS, top, -1);
				return;
			}
			if (isHunter(bot) && mind.mAccuser >= 0)
			{
				// Caught! So it's one word against the other
				const int accuser = mind.mAccuser;
				mind.mAccuser = -1;
				if (random(3) != 0 && !mPlayers[accuser].mIsSpy)
				{
					mind.mAccuses = accuser;
					mind.mAccused = false;
					const uint32_t which = random(5);
					addLine(bot, (which == 0) ? Say::WITNESS : (which == 1) ? Say::ASK_EVIDENCE : (which == 2 && !hasBeenSaid(Say::PROVEIT, bot)) ? Say::PROVEIT : Say::LIAR, accuser, -1);
					return;
				}
			}
			if (mind.mLiar >= 0)
			{
				const int liar = mind.mLiar;
				mind.mLiar = -1;
				// Once is enough, except for those it's about
				const bool isPersonal = (mind.mLieSay == Say::NOTWITHME || mind.mLieSay == Say::METHERE || mind.mLieSay == Say::LIAR);
				if (!mPlayers[liar].mIsOut && !isExposed(liar, isPersonal ? bot : -1) && (mind.mLieWho < 0 || !mPlayers[mind.mLieWho].mIsOut))
				{
					addLine(bot, mind.mLieSay, (mind.mLieWho >= 0) ? mind.mLieWho : liar, mind.mLiePlace);
					return;
				}
			}
			if (mind.mSupports >= 0)
			{
				const int who = mind.mSupports;
				mind.mSupports = -1;
				if (!mPlayers[who].mIsOut && !(mind.mSupportsAgainst >= 0 && mPlayers[mind.mSupportsAgainst].mIsOut))
				{
					addLine(bot, Say::BACK, who, -1);
					return;
				}
			}
			if (mind.mHasComeback)
			{
				mind.mHasComeback = false;
				if (comeBack(bot))
					return;
			}
			if (mLines.size() >= 4 && mLines.back().mDepth >= 2 && mLines.back().mFrom != bot && mLines.back().mTo != bot && random(9) == 0)
			{
				const Say say = (random(3) == 0) ? Say::STAYOUT : Say::ENOUGH;
				if (!hasBeenSaid(say))
				{
					addLine(bot, say, -1, -1);
					return;
				}
			}
			if (mind.mScanned && asked < 0)
			{
				mind.mScanned = false;
				if (mMeetingPlace < 0 && !hasBeenSaid(Say::SCAN) && !hasBeenSaid(Say::VITALS))
				{
					addLine(bot, (player.mRole == Role::SCIENTIST) ? Say::SCAN : Say::VITALS, -1, -1);			// That's why we're here
					return;
				}
			}
			if (mind.mKnowsFake != mind.mToldFake && asked < 0 && !isHunter(bot) && random(2) == 0)
			{
				// "That wasn't them!" Once is enough, the others have ears
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (((mind.mKnowsFake & ~mind.mToldFake) >> k & 1) == 0)
						continue;
					mind.mToldFake |= (1u << k);
					const bool isOld = std::any_of(mLines.begin(), mLines.end(), [&](const Line& line) { return line.mSay == Say::ILLUSION && line.mWho == k; });
					if (k == bot || mPlayers[k].mIsOut || isOld || !getMap().hasRoom(mind.mFakeRoom[k]))
						continue;
					addLine(bot, Say::ILLUSION, k, mind.mFakeRoom[k]);
					return;
				}
			}
			if (player.mTracks >= 0 && asked < 0 && !mPlayers[player.mTracks].mIsOut && !mind.mNotes[player.mTracks].empty() && !hasBeenSaid(Say::TRACKED, bot) && random(2) == 0)
			{
				mind.mHeard[player.mTracks] |= (1u << bot);
				addLine(bot, Say::TRACKED, player.mTracks, mind.mNotes[player.mTracks].back().mRoom);
				return;
			}
			if (asked < 0 && mPhaseTicks > 5 * TICKS)
			{
				const bool isHere = hasBeenSaid(Say::ROBOTNIK) && !hasBeenSaid(Say::ROBOTNIK, bot);
				if ((bot == mRobotnik) ? (!mind.mSlipped && random(isHere ? 5 : 30) == 0) : (mLines.back().mSay == Say::ROBOTNIK && mLines.back().mFrom != bot && random(4) == 0))
				{
					mind.mSlipped = true;			// He just can't help it. And some think that's funny
					addLine(bot, Say::HOHO, -1, -1);
					return;
				}
				if (!hasBeenSaid(Say::ROBOTNIK) && random(45) == 0)
				{
					addLine(bot, Say::ROBOTNIK, -1, -1);
					return;
				}
			}
			if (mind.mPlaceAsked >= 0 && asked < 0)
			{
				int who = -1;
				const int room = mind.mPlaceAsked;
				mind.mPlaceAsked = -1;
				const Note* note = findSomebody(bot, room, who);
				if (nullptr != note)
				{
					mind.mHeard[who] |= (1u << bot);
					addLine(bot, note->mWorked ? Say::SEENWORK : (note->mRoom != room) ? Say::HEADING : Say::SAW, who, room);
					return;
				}
			}
			if (mind.mDoubts >= 0 && asked < 0)
			{
				const int who = mind.mDoubts;
				mind.mDoubts = -1;
				if (!mPlayers[who].mIsOut && mind.mSuspicion[who] < 0.42f)
				{
					defend(bot, who);
					return;
				}
			}
			if ((mind.mConvinced >= 0 || mind.mPuzzled >= 0) && asked < 0)
			{
				const bool isFine = (mind.mConvinced >= 0);
				const int who = isFine ? mind.mConvinced : mind.mPuzzled;
				mind.mConvinced = mind.mPuzzled = -1;
				if (!mPlayers[who].mIsOut && random(3) != 0)
				{
					addLine(bot, isFine ? Say::CONVINCED : Say::ODD, who, -1);
					return;
				}
			}
			if (mind.mBored >= 0 && asked < 0)
			{
				const int who = mind.mBored;
				mind.mBored = -1;
				if (!mPlayers[who].mIsOut && mMinds[who].mClaim >= 0)
				{
					addLine(bot, Say::ALWAYS, who, mMinds[who].mClaim);
					return;
				}
			}
			if (asked < 0 && mMeetingPlace < 0 && !isHunter(bot) && mPhaseTicks > 9 * TICKS && mLines.back().mFrom != mCaller && bot != mCaller && !mPlayers[mCaller].mIsOut)
			{
				// So? Why are we here?
				bool isExplained = false;
				for (const Line& line : mLines)
					isExplained = isExplained || (line.mSay != Say::CALLED && line.mFrom == mCaller) || (line.mSay == Say::ASK_WHY && line.mWho == mCaller);
				if (!isExplained)
				{
					addLine(bot, Say::ASK_WHY, mCaller, -1);
					return;
				}
			}
			if (mSetup.mHasRoles && !hasBeenSaid(Say::ARRESTED))
			{
				// The sheriff has caught one! Or a spy says so, but that's bold
				const Capsule* const reported = getReported();
				const bool isBluff = (isHunter(bot) && nullptr != reported && !reported->mIsOld && reported->mBy == bot && mind.mRoleClaim == Role::NONE && !mind.mSaidNoRole && getCornered() == bot && random(4) == 0);
				if (isBluff || (mPlayers[bot].mArrested >= 0 && random(4) != 0))
				{
					addLine(bot, Say::ARRESTED, isBluff ? reported->mWho : mPlayers[bot].mArrested, -1);
					return;
				}
			}
			if (mind.mConfirms >= 0)
			{
				// Somebody's alibi, and it's true. Or both of them are spies
				const int who = mind.mConfirms;
				mind.mConfirms = -1;
				if (!mPlayers[who].mIsOut && (mind.mHeard[who] & (1u << bot)) == 0)
				{
					mind.mHeard[who] |= (1u << bot);
					const std::vector<Note>& notes = mind.mNotes[who];
					if (!notes.empty() && notes.back().mWorked && random(2) == 0)
						addLine(bot, Say::SEENWORK, who, notes.back().mRoom);
					else
						addLine(bot, (mind.mSeen[who].mTogether > 12 * TICKS && random(2) == 0) ? Say::HARDCLEAR : Say::VOUCH, who, -1);
					return;
				}
			}
			if (asked < 0)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// Something they've seen with their own eyes. Those they trust get asked about it first
					if (mind.mTamperRoom[k] < 0 || mPlayers[k].mIsOut || (mind.mHeard[k] & (1u << bot)) != 0)
						continue;
					const int room = mind.mTamperRoom[k];
					mind.mTamperRoom[k] = -1;
					if (mind.mSuspicion[k] < 0.52f)
					{
						mind.mWonders = k;
						addLine(bot, Say::ASK_DOING, k, room);
					}
					else
					{
						mind.mHeard[k] |= (1u << bot);
						mind.mAccuses = k;
						// Somebody else has seen it, too, and has already said so
						int first = -1;
						for (const Line& line : mLines)
							first = (first < 0 && line.mSay == Say::TAMPER && line.mWho == k && line.mPlace == room && line.mFrom != bot) ? line.mFrom : first;
						if (first >= 0 && !mPlayers[first].mIsOut)
							addLine(bot, Say::BACK, first, -1);
						else
							addLine(bot, Say::TAMPER, k, room);
					}
					return;
				}
			}
			if (!mCapsules.empty() && !mCapsules.back().mIsOld && !hasBeenSaid(Say::ASK_LAST) && mPhaseTicks > 4 * TICKS && random(12) == 0)
			{
				addLine(bot, Say::ASK_LAST, mCapsules.back().mWho, -1);
				return;
			}
			if (hasWatched(bot) && mind.mClaim < 0 && random(2) == 0)
			{
				const int room = player.getRoom();
				if (room == getLookout().mCamsRoom || room == getLookout().mScopeRoom)
				{
					addLine(bot, Say::WATCHING, -1, room);
					return;
				}
			}
			if (mind.mAccuses >= 0 && !mPlayers[mind.mAccuses].mIsOut && !mind.mCertain[mind.mAccuses] && (mMinds[bot].mAccusedOnes & (1u << mind.mAccuses)) != 0 &&
				mind.mSuspicion[mind.mAccuses] < (isHunter(bot) ? 0.60f : 0.36f) && random(isHunter(bot) ? 14 : 4) == 0 && !hasBeenSaid(Say::MIXEDUP, bot) && !hasBeenSaid(Say::WASMORPH, bot) && !hasBeenSaid(Say::BOLD, bot))
			{
				// They've changed their mind, and say so
				const int who = mind.mAccuses;
				mind.mAccuses = -1;
				const Say say = (mSetup.mHasRoles && random(3) == 0) ? Say::WASMORPH : (random(4) == 0) ? Say::BOLD : Say::MIXEDUP;
				addLine(bot, say, needsWho(say) ? who : -1, -1);
				return;
			}
			if (mSetup.mHasRoles && !hasBeenSaid(Say::ASK_TWICE) && mPhaseTicks > 5 * TICKS && random((hasBeenSaid(Say::NOTREALME) || hasBeenSaid(Say::WASMORPH)) ? 8 : 60) == 0)
			{
				addLine(bot, Say::ASK_TWICE, -1, -1);
				return;
			}
			if (!hasBeenSaid(Say::ASK_CAMS) && !mCapsules.empty() && mPhaseTicks > 5 * TICKS && random(26) == 0)
			{
				addLine(bot, Say::ASK_CAMS, -1, -1);
				return;
			}
			if (mind.mClaim < 0 && random(2) != 0)
			{
				tellWhere(bot, place);
				return;
			}
			if (mind.mAccused)
			{
				mind.mAccused = false;
				const Say reason = mind.mAccusedOf;
				if (mSetup.mHasRoles && mind.mRoleClaim == Role::NONE && !mind.mSaidNoRole && (isHunter(bot) || player.mRole != Role::NONE) && random(6) == 0)
				{
					tellRole(bot);						// Then they'll have to believe it
					return;
				}
				const int accuser = mind.mAccusedFrom;
				if (reason == Say::ALWAYS && mind.mAskedPlace >= 0 && random(5) != 0)
				{
					// There's a good reason for that. Or at least one that sounds good
					const int room = mind.mAskedPlace;
					bool hasJob = isHunter(bot) && random(2) == 0;
					for (const Job& job : player.mJobs)
						hasJob = hasJob || (getMap().mStations[job.mStation].mRoom == room);
					const bool hasAccuser = (accuser >= 0 && !mPlayers[accuser].mIsOut);
					const uint32_t which = random(5);
					const Say say = (which <= 1 && hasJob) ? Say::HABITJOB : (which == 3 && hasAccuser) ? Say::HABITYOU : (random(2) == 0) ? Say::HABITLIKE : Say::HABITWAY;
					addLine(bot, say, (say == Say::HABITYOU) ? accuser : -1, (say == Say::HABITYOU) ? -1 : room);
				}
				else if ((reason == Say::SAW || reason == Say::HEADING || reason == Say::NEAR || reason == Say::STOODBY || reason == Say::WHATDOING) && !mind.mDenied && random(3) != 0)
				{
					mind.mDenied = true;
					if ((reason == Say::SAW || reason == Say::HEADING) && random(2) == 0)
						addLine(bot, Say::ADMIT, -1, -1);
					else
						addLine(bot, Say::PASSING, -1, (mMeetingPlace >= 0) ? mMeetingPlace : place);
				}
				else if (mind.mSorries == 0 && mind.mClaim >= 0 && (reason == Say::CHANGED || reason == Say::BEFORE || reason == Say::EXHIBIT || reason == Say::SAWYOU) && random(4) != 0)
				{
					// Everybody mixes things up. Maybe they get away with it
					const int slip = getSlip(bot);
					mind.mDenied = true;
					if (slip >= 0 && slip != mind.mClaim && random(4) != 0)
						addLine(bot, (random(2) == 0) ? Say::CORRECT : Say::EARLIER, -1, slip);
					else if (accuser >= 0 && !mPlayers[accuser].mIsOut && random(2) == 0)
						addLine(bot, Say::HONEST, accuser, -1);
					else
						addLine(bot, Say::SORRY, -1, -1);
				}
				else if (reason == Say::CHANGED || reason == Say::BEFORE || ((reason == Say::SAWYOU || reason == Say::EXHIBIT) && random(2) == 0) || (reason == Say::LIAR && mind.mSorries == 0 && random(4) == 0))
				{
					addLine(bot, (mind.mSorries == 0) ? Say::SORRY : Say::DENY, -1, -1);
					mind.mDenied = true;
				}
				else if (top >= 0 && mind.mAccuses != top && (mind.mDenied || randomFloat() < personality.mBold * 0.6f))
				{
					mind.mAccuses = top;
					if (!accuse(bot, top))
						addLine(bot, Say::SUSPECT, top, -1);
				}
				else if (accuser >= 0 && !mPlayers[accuser].mIsOut && (reason == Say::SUSPECT || reason == Say::AGREE || reason == Say::VOTEFOR) && random(2) == 0)
					addLine(bot, (random(3) == 0 && !hasBeenSaid(Say::PROVEIT, bot)) ? Say::PROVEIT : (random(3) == 0) ? Say::ASK_EVIDENCE : Say::ASK_WHY, accuser, -1);
				else if (!mind.mDenied)
				{
					mind.mDenied = true;
					if (random(5) < 2 || !excuse(bot, accuser))
						addLine(bot, Say::DENY, -1, -1);
				}
				else if (!hasBeenSaid(Say::TRUSTME, bot) && random(2) == 0)
					addLine(bot, Say::TRUSTME, -1, -1);
				else if (random(3) == 0 || !excuse(bot, accuser))
					mNextLine = 5;					// Speechless
				return;
			}
			if (mind.mThanks >= 0)
			{
				const int who = mind.mThanks;
				mind.mThanks = -1;
				if (!mPlayers[who].mIsOut && random(3) == 0)
				{
					addLine(bot, Say::GRATEFUL, who, -1);
					return;
				}
			}
			const int misleader = getMisleader();
			if (misleader >= 0 && misleader != bot && !(player.mIsSpy && mPlayers[misleader].mIsSpy) && !mind.mCertain[misleader] && random(3) == 0)
			{
				// That hasn't been forgotten
				bool isKnown = false;
				for (const Line& line : mLines)
					isKnown = isKnown || (line.mSay == Say::MISLED || line.mSay == Say::THIRDSPY);
				if (!isKnown)
				{
					addLine(bot, (random(3) == 0) ? Say::THIRDSPY : Say::MISLED, misleader, -1);
					return;
				}
			}
			if (top >= 0 && isHunter(bot) && mMeetingPlace >= 0 && mind.mAccuses < 0 && random(20) == 0)
			{
				mind.mAccuses = top;					// The big lie
				if (random(3) != 0)
					addLine(bot, Say::VENTED, top, (random(3) == 0) ? randomRoom() : getMap().mVents[random((uint32_t)getMap().mVents.mCount)].mRoom);		// Is there really one?
				else
					addLine(bot, Say::WITNESS, top, -1);
				return;
			}
			if (top >= 0 && isHunter(bot) && mind.mAccuses != top && mind.mSuspicion[top] < 0.70f && random(5) < 2 && mind.mSpoken < 5)
			{
				// Asks the others questions, like everybody who doesn't know anything
				std::vector<int> others;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					int questions = 0;
					for (const Line& line : mLines)
						questions += (isQuestion(line.mSay) && line.mWho == k) ? 1 : 0;
					if (k != bot && !mPlayers[k].mIsOut && k != mCaller && questions < 2)
						others.push_back(k);
				}
				if (!others.empty())
				{
					askSomething(bot, others[random((uint32_t)others.size())]);
					return;
				}
			}
			if (top >= 0 && mind.mAccuses != top && mind.mSuspicion[top] > (isHunter(bot) ? 0.44f : 0.62f) - personality.mBold * 0.15f)
			{
				mind.mAccuses = top;
				if (hasChangedStory(top) && random(2) == 0)
					addLine(bot, Say::CHANGED, top, -1);
				else if (accuse(bot, top) || (random(2) == 0 && deduce(bot, top)))
					{}
				else if (mind.mSuspicion[top] > (isHunter(bot) ? 0.55f : 0.72f) && randomFloat() < personality.mBold * 0.4f && !hasBeenSaid(Say::BET, bot))
					addLine(bot, Say::BET, top, -1);
				else if (top == mCaller && mMeetingPlace >= 0 && random(2) == 0)
					addLine(bot, (random(2) == 0) ? Say::SELFREPORT : Say::QUICK, top, -1);
				else
				{
					bool isKnown = false;
					for (const Line& line : mLines)
						isKnown = isKnown || (line.mWho == top && line.mFrom != bot && (line.mSay == Say::SUSPECT || line.mSay == Say::NEAR || line.mSay == Say::SAW));
					addLine(bot, (isKnown && random(3) != 0) ? Say::AGREE : (mind.mSeen[top].mTogether > 4 * TICKS && random(3) == 0) ? ((random(3) == 0) ? Say::MARINATE : Say::STALKS) : Say::SUSPECT, top, -1);
				}
				return;
			}
			if (top >= 0 && mind.mAccuses == top && random(3) != 0 && (press(bot, top) || deduce(bot, top)))
				return;
			if (mLines.size() >= 5 && random(7) == 0 && stepIn(bot))
				return;
			if (top >= 0 && !mind.mWantsVote && mPhaseTicks > getTalkingTicks() * 6 / 10 && mind.mSuspicion[top] > (isHunter(bot) ? 0.50f : 0.70f))
			{
				mind.mWantsVote = true;
				addLine(bot, Say::VOTEFOR, top, -1);
				return;
			}
			// Somebody who was with them, or somebody who hasn't said anything
			std::vector<int> friends;
			std::vector<int> silent;
			std::vector<int> curious;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut)
					continue;
				if ((mind.mSeen[k].mTogether > 7 * TICKS || (player.mIsSpy && mPlayers[k].mIsSpy && random(14) == 0)) && (mind.mHeard[k] & (1u << bot)) == 0)
					friends.push_back(k);
				// Asking twice is enough
				int questions = 0;
				for (const Line& line : mLines)
					questions += (isQuestion(line.mSay) && line.mWho == k) ? 1 : 0;
				if (mMinds[k].mClaim < 0 && k != mCaller && questions < 2)
					silent.push_back(k);
				else if (questions < 2)
					curious.push_back(k);
			}
			if (random(4) == 0 && suggest(bot, top))
				return;
			if (!friends.empty() && random(3) != 0)
			{
				const int who = friends[random((uint32_t)friends.size())];
				mind.mHeard[who] |= (1u << bot);
				addLine(bot, ((mind.mSeen[who].mTogether > 12 * TICKS || (isHunter(bot) && mPlayers[who].mIsSpy)) && random(2) == 0) ? Say::HARDCLEAR : Say::VOUCH, who, -1);
			}
			else if (!silent.empty() && random(5) != 0)
			{
				askSomething(bot, silent[random((uint32_t)silent.size())]);
			}
			else if (!curious.empty() && random(3) == 0)
				askSomething(bot, curious[random((uint32_t)curious.size())]);
			else if (mind.mSpoken < 5 && random(3) != 0)
			{
				// Somebody who's never been seen with any work
				int idle = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != bot && !mPlayers[k].mIsOut && !(player.mIsSpy && mPlayers[k].mIsSpy) && !mind.mSeenWork[k] && mind.mIdleTicks[k] > 9 * TICKS && (idle < 0 || mind.mIdleTicks[k] > mind.mIdleTicks[idle]))
						idle = k;
				}
				if (idle >= 0 && !mind.mSaidLazy)
				{
					mind.mSaidLazy = true;
					suspect(bot, idle, 0.06f);
					addLine(bot, Say::LAZY, idle, -1);
				}
				else
					tellSeen(bot);
			}
			else if (top >= 0 && mind.mAccuses < 0 && !mPlayers[top].mIsOut && mind.mSuspicion[top] > 0.33f && randomFloat() < personality.mBold * 0.45f)
			{
				mind.mAccuses = top;					// Just a hunch, but somebody has to say something
				addLine(bot, Say::SUSPECT, top, -1);
			}
			else if (mind.mSpoken < 5 && random(2) == 0 && (top < 0 || mind.mSuspicion[top] < 0.62f))
				addLine(bot, Say::SKIP, -1, -1);
			else if (random(3) != 0 || !suggest(bot, top))
			{
				mind.mTurn = 900;				// Nothing more to say
				mNextLine = 5;
			}
		}

		bool Game::isExposed(int liar, int by) const
		{
			for (const Line& line : mLines)
			{
				if (line.mWho == liar && isExposing(line.mSay) && (by < 0 || line.mFrom == by))
					return true;
			}
			return false;
		}

		void Game::askSomething(int bot, int who)
		{
			const Mind& mind = mMinds[bot];
			const bool isQuiet = (mMinds[who].mClaim < 0 && who != mCaller);
			switch (random(isQuiet ? 6 : 7))
			{
				case 0:		addLine(bot, isQuiet ? Say::ASK : Say::ASK_WAY, who, -1);  break;
				case 1:		addLine(bot, isQuiet ? Say::ASK : Say::ASK_THINK, who, -1);  break;
				case 2:		addLine(bot, isQuiet ? Say::ASK_WHO : Say::ASK_TRUST, who, -1);  break;
				case 3:		addLine(bot, Say::ASK_SEEN, who, -1);  break;
				case 4:		addLine(bot, Say::ASK_JOB, who, -1);  break;
				case 5:		addLine(bot, (mSetup.mHasRoles && mMinds[who].mRoleClaim == Role::NONE && !mMinds[who].mSaidNoRole) ? Say::ASK_ROLE : Say::ASK_THINK, who, -1);  break;
				default:	addLine(bot, (mind.mSuspicion[who] > 0.45f || random(4) == 0) ? Say::ASK_YOU : (random(2) != 0) ? Say::ASK_ME : Say::ASK_SAWME, who, -1);  break;
			}
		}

		void Game::giveReason(int bot, int who)
		{
			// What there is against somebody, even if it isn't much
			const Mind& mind = mMinds[bot];
			if (accuse(bot, who))
				return;
			std::vector<Say> reasons;
			if (hasChangedStory(who))
				reasons.push_back(Say::CHANGED);
			if (!mind.mSeenWork[who] && mind.mIdleTicks[who] > 9 * TICKS)
				reasons.push_back(Say::LAZY);
			if (mind.mSeen[who].mTogether > 4 * TICKS)
				reasons.push_back((mind.mBonds[who] > -0.2f && random(3) == 0) ? Say::MARINATE : Say::STALKS);		// Alone with them for a while, and still here?
			if (who == mCaller && mMeetingPlace >= 0)
				reasons.push_back((random(2) == 0) ? Say::SELFREPORT : Say::QUICK);
			if (isHunter(bot) ? (random(5) == 0) : (mind.mSeenWork[who] && isHunter(who) && mind.mSuspicion[who] > 0.45f && random(2) == 0))
				reasons.push_back(Say::FAKEWORK);
			int said = 0;
			for (const Line& line : mLines)
				said += (line.mFrom == who) ? 1 : 0;
			if (said >= 4 && random(2) == 0)
				reasons.push_back(Say::NERVOUS);
			if (reasons.empty() || random(5) == 0)
				addLine(bot, Say::FEELING, -1, -1);
			else
				addLine(bot, reasons[random((uint32_t)reasons.size())], who, -1);
		}

		bool Game::wasRecent(uint32_t tick) const	{ return tick != 0 && tick + 25 * TICKS > mMeetingTick; }

		int Game::getSlip(int bot)
		{
			const Mind& mind = mMinds[bot];
			if (!isHunter(bot))
				return mPlayers[bot].getRoom();
			// Best of all what the other one has seen, and it isn't a problem
			const int room = (mind.mAskedPlace >= 0) ? mind.mAskedPlace : mPlayers[bot].getRoom();
			return (room != mMeetingPlace) ? room : mind.mClaim;
		}

		void Game::showEvidence(int bot, int from)
		{
			// "What's your proof?"
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const int who = mind.mAccuses;
			if (player.mRole == Role::DETECTIVE && player.mFindingWho >= 0 && !mPlayers[player.mFindingWho].mIsOut && (who < 0 || who == player.mFindingWho) && !hasBeenSaid(Say::CULPRIT, bot) && !hasBeenSaid(Say::CLEARED, bot))
			{
				addLine(bot, (player.mFinding == 2) ? Say::CULPRIT : Say::CLEARED, player.mFindingWho, -1);
				return;
			}
			if (who >= 0 && !mPlayers[who].mIsOut)
			{
				int before = -1;
				int after = -1;
				bool isFast = false;
				if (findVentTrip(bot, who, before, after, isFast) && isFast && !hasBeenSaid(Say::VENTJUMP, bot))
				{
					addLine(bot, Say::VENTJUMP, who, after);
					return;
				}
				int other = -1;
				if (!knowsTheSpy(bot) && canDeny(bot, who, other) && !hasBeenSaid(Say::NOTINTHERE, bot) && random(3) != 0)
				{
					addLine(bot, Say::NOTINTHERE, who, mMinds[who].mClaim);
					return;
				}
				const int seen = getContradiction(bot, who);
				if (seen >= 0 && (isCloseToIt(seen) || mind.mSeenVent[who]) && !hasBeenSaid(Say::EXHIBIT, bot))
				{
					addLine(bot, Say::EXHIBIT, who, seen);
					return;
				}
				for (const Line& piece : getEvidence(bot, who))
				{
					bool fits = isHunter(bot) ? (random(3) == 0) : (piece.mSay == Say::DETAILVENT) ? mind.mSeenVent[who] : (piece.mSay == Say::DETAILSAW && nullptr != findNote(bot, who, piece.mPlace, 90 * TICKS));
					fits = fits && (piece.mSay != Say::DETAILSAW || isCloseToIt(piece.mPlace));
					for (const Line& other : mLines)
						fits = fits && !(other.mFrom == bot && other.mSay == piece.mSay && other.mPlace == piece.mPlace);
					if (fits)
					{
						addLine(bot, piece.mSay, piece.mWho, piece.mPlace);
						return;
					}
				}
				if (!isHunter(bot) && random(2) == 0)
				{
					giveReason(bot, who);
					return;
				}
			}
			addLine(bot, (random(4) == 0) ? Say::FEELING : Say::NOPROOF, -1, -1);
		}

		Say Game::chooseReply(int bot, const Line& line, const std::vector<Say>& replies)
		{
			// Usually something good, but nobody's always got the best answer
			int total = 0;
			std::vector<int> weights;
			for (const Say say : replies)
			{
				const int rating = rateReply(bot, line, say) + 1;
				weights.push_back(rating * rating);
				total += weights.back();
			}
			int left = (int)random((uint32_t)std::max(total, 1));
			for (size_t k = 0; k < replies.size(); ++k)
			{
				left -= weights[k];
				if (left < 0)
					return replies[k];
			}
			return replies[0];
		}

		int Game::rateReply(int of, const Line& line, Say reply) const
		{
			const Mind& mind = mMinds[of];
			const Player& player = mPlayers[of];
			const int from = line.mFrom;
			const Say what = line.mSay;
			const bool lies = isHunter(of);
			const bool isMe = (line.mWho == of);
			const bool isVentTalk = (what == Say::VENTED || what == Say::VENTJUMP || what == Say::DETAILVENT || what == Say::HARDVENT);
			const bool isWorkTalk = (what == Say::FAKEWORK || what == Say::LAZY || what == Say::NOBODYSAW || what == Say::WHICHJOB || what == Say::ASK_JOB || what == Say::ASK_DOING || what == Say::PROVEIT);
			const bool isPlaceTalk = (what == Say::NOTINTHERE || what == Say::HARDROOM || what == Say::METHERE || what == Say::NOTWITHME || what == Say::SAWNOBODY);
			const bool wasThere = (line.mPlace >= 0 && nullptr != findNote(of, of, line.mPlace, 60 * TICKS));
			const float doubt = (from >= 0) ? mind.mSuspicion[from] : 0.5f;
			const int jobs = countJobsDone(of);
			int rating = 2;
			switch (reply)
			{
				case Say::THATSME: case Say::CULPRIT:	rating = 10;  break;
				case Say::NOLOG:		rating = 9;  break;
				case Say::REALDET:		rating = (player.mRole == Role::DETECTIVE) ? 9 : 3;  break;
				case Say::PROOF: case Say::WITNESS:	rating = (from >= 0 && mind.mCertain[from]) ? 9 : 3;  break;
				case Say::MAYVENT:		rating = !isVentTalk ? 1 : (player.mRole == Role::ENGINEER) ? 9 : 5;  break;
				case Say::SHORTCUT:		rating = (what == Say::VENTJUMP) ? 7 : isVentTalk ? 1 : 4;  break;
				case Say::CORNER: case Say::JUSTMISSED:	rating = isPlaceTalk ? ((wasThere || lies) ? 8 : 3) : 3;  break;
				case Say::NOTREALME:	rating = (isMe && line.mPlace >= 0 && !wasThere) ? ((mSplit[of] > 0) ? 9 : 5) : (mSplit[of] > 0) ? 6 : 2;  break;
				case Say::WASNTME:		rating = (isMe && line.mPlace >= 0 && !wasThere) ? 6 : 2;  break;
				case Say::MYJOB: case Say::MIDJOB:	rating = (jobs > 0 || lies) ? (isWorkTalk ? 8 : 5) : 1;  break;
				case Say::BARMOVED:		rating = isWorkTalk ? 8 : 3;  break;
				case Say::JOBSDONE:		rating = (jobs >= 3 || lies) ? (isWorkTalk ? 7 : 5) : 2;  break;
				case Say::LOCKEDIN:		rating = wasLockedIn(of) ? 8 : 3;  break;
				case Say::NOTSELF:		rating = (what == Say::SELFREPORT || what == Say::QUICK) ? 8 : 4;  break;
				case Say::WATCHING:		rating = hasWatched(of) ? 7 : 3;  break;
				case Say::NOTATCAMS:	rating = 7;  break;
				case Say::YOUTOO:		rating = isPressing(what) ? 6 : 3;  break;
				case Say::DARK:			rating = wasDark() ? 5 : 2;  break;
				case Say::SPARED:		rating = (from >= 0 && mind.mSeen[from].mTogether > 5 * TICKS) ? 6 : 2;  break;
				case Say::ISAWIT:		rating = 5;  break;
				case Say::TURNAROUND:	rating = (doubt > 0.5f) ? 6 : 1;  break;
				case Say::ASK_EVIDENCE:	rating = (line.mPlace < 0 && isAccusation(what)) ? 6 : 3;  break;
				case Say::FAIRPOINT: case Say::TAKEBACK:	rating = (doubt < 0.35f) ? 4 : 0;  break;
				case Say::STANDBY:		rating = (doubt > 0.5f) ? 4 : 1;  break;
				case Say::TRUSTME: case Say::COINCIDENCE:	rating = 1;  break;
				case Say::WHATEVER: case Say::REGRET: case Say::SAYSYOU: case Say::HOHO:	rating = 0;  break;
				default:  break;
			}
			// The same thing over and over doesn't convince anybody
			for (size_t k = 0; k < mLines.size(); ++k)
			{
				if (mLines[k].mSay == reply)
					rating -= (mLines[k].mFrom == of) ? 6 : (k + 8 > mLines.size()) ? 2 : 0;
			}
			return std::max(rating, 0);
		}

		std::vector<Say> Game::getReplies(int of, const Line& line) const
		{
			std::vector<Say> list = getComebacks(line);
			// Have they accused each other of something, or only told where they were?
			bool hasAccused = false;
			bool hasSeen = false;
			for (const Line& other : mLines)
			{
				if (other.mFrom != of || other.mWho != line.mFrom || line.mFrom < 0)
					continue;
				hasAccused = hasAccused || isAccusation(other.mSay) || other.mSay == Say::SAW || other.mSay == Say::ONCAMS;
				hasSeen = hasSeen || other.mSay == Say::SAW || other.mSay == Say::ONCAMS || other.mSay == Say::WITNESS || other.mSay == Say::VENTED || other.mSay == Say::NEAR || other.mSay == Say::HEADING || other.mSay == Say::JUSTBEFORE || other.mSay == Say::DETAILSAW ||
									 other.mSay == Say::DETAILVENT || other.mSay == Say::CAMKILL || other.mSay == Say::SAWYOU || other.mSay == Say::EXHIBIT || other.mSay == Say::TAMPER || other.mSay == Say::CHASED;
			}
			const bool isDemand = (line.mSay == Say::PROVEIT);
			const bool isCrew = (!isHunter(of) && !isNeutral(of));
			bool wasSpyOut = false;
			for (const Player& other : mPlayers)
				wasSpyOut = wasSpyOut || (other.mWasThrown && other.mIsSpy);
			const bool isAgain = (line.mFrom >= 0 && ((mMinds[line.mFrom].mPastAccused >> of) & 1) != 0);
			if (isAgain && isAccusation(line.mSay) && std::find(list.begin(), list.end(), Say::WHYME) == list.end())
				list.push_back(Say::WHYME);
			list.erase(std::remove_if(list.begin(), list.end(), [&](Say say)
			{
				switch (say)
				{
					// About somebody else, or about themselves?
					case Say::PROOF: case Say::WITNESS: case Say::NOPROOF: case Say::FEELING:	return isDemand && !hasAccused;
					case Say::CHECKME: case Say::MYJOB: case Say::SHOWYOU: case Say::TRUSTME:	return isDemand && hasAccused;
					case Say::STANDBY:		return !hasAccused;
					case Say::TAKEBACK:		return !hasAccused;
					case Say::ISAWIT:		return !hasSeen;
					case Say::THENWHY: case Say::APOLOGIZE: case Say::NOVOTE:
					{
						// Only if there was something
						for (const Line& other : mLines)
						{
							if (other.mFrom == line.mFrom && other.mWho == of && isAccusation(other.mSay))
								return false;
						}
						return true;
					}
					case Say::MAYVENT:		return !mSetup.mHasRoles;
					case Say::NOLOG:
					{
						int seconds = 0;
						return getLogged(line.mFrom, seconds) >= 0;
					}
					case Say::LASTSPY:		return !wasSpyOut;
					case Say::WHYME:		return !isAgain;
					case Say::BARMOVED: case Say::JOBSDONE:	return isCrew && countJobsDone(of) == 0;
					case Say::JESTERISH:	return !mSetup.mHasRoles;
					case Say::BOLD: case Say::MIXEDUP:	return !hasAccused;
					case Say::WASMORPH:		return !hasAccused || !mSetup.mHasRoles;
					case Say::NOTREALME: case Say::CONVENIENT: case Say::MAYBEMORPH:	return !mSetup.mHasRoles;
					case Say::INROOM:		return !isAboutCapsule();
					case Say::NOBODYTHERE:	return !isAboutCapsule() || line.mPlace < 0 || line.mPlace == mMeetingPlace;
					default:				return false;
				}
			}), list.end());
			return list;
		}

		bool Game::comeBack(int bot)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const Line line = mind.mComeback;
			const int from = line.mFrom;
			if (from < 0 || mPlayers[from].mIsOut)
				return false;
			const bool isPartner = (player.mIsSpy && mPlayers[from].mIsSpy);
			const bool doubts = !isPartner && (isHunter(bot) ? (random(2) == 0) : (mind.mSuspicion[from] > 0.42f));
			int room = -1;
			for (const Job& job : player.mJobs)
				room = (job.mDone && room < 0) ? getMap().mStations[job.mStation].mRoom : room;
			if (!isPartner && line.mSay != Say::DEFENDED && random(5) != 0)
			{
				// Is there more than that? Whoever makes it up takes a risk
				std::vector<Line> evidence;
				for (const Line& piece : getEvidence(bot, from))
				{
					bool fits = isHunter(bot) ? (random(3) == 0) : (piece.mSay == Say::DETAILVENT) ? mind.mSeenVent[from] : (piece.mSay == Say::CALLWITNESS || nullptr != findNote(bot, from, piece.mPlace, 90 * TICKS));
					fits = fits && (isHunter(bot) || doubts);
					fits = fits && (piece.mSay != Say::DETAILSAW || isCloseToIt(piece.mPlace));
					for (const Line& other : mLines)
						fits = fits && !(other.mFrom == bot && other.mSay == piece.mSay && other.mPlace == piece.mPlace);
					if (fits)
						evidence.push_back(piece);
				}
				if (!evidence.empty())
				{
					const Line& piece = evidence[(random(2) == 0) ? 0 : random((uint32_t)evidence.size())];
					mind.mAccuses = from;
					addLine(bot, piece.mSay, piece.mWho, piece.mPlace);
					return true;
				}
			}
			const int slip = getSlip(bot);
			std::vector<Say> list;
			for (const Say say : getReplies(bot, line))
			{
				bool fits = !hasBeenSaid(say, bot);
				switch (say)
				{
					case Say::FAIRPOINT: case Say::TAKEBACK:	fits = fits && !doubts;  break;
					case Say::WHATEVER:		fits = fits && line.mDepth >= 2;  break;
					case Say::STOODBY: case Say::NOREPORT: case Say::WALKEDOFF: case Say::WHATDOING: case Say::ONLYYOU: case Say::INROOM: case Say::FRESH:
						fits = fits && doubts && mMeetingPlace >= 0 && from != mCaller && (isHunter(bot) || nullptr != findNote(bot, from, mMeetingPlace, 25 * TICKS));  break;
					case Say::ABOUTTO: case Say::FORHELP:	fits = fits && bot != mCaller && !hasBeenSaid(Say::DIDNTSEE, bot) && (isHunter(bot) || nullptr != findNote(bot, bot, mMeetingPlace, 25 * TICKS));  break;
					case Say::DARK:			fits = fits && (wasDark() || isHunter(bot));  break;
					case Say::NOTATCAMS:	fits = fits && hasRecentlySeen(bot, from, 10 * TICKS) && mind.mSeen[from].mTogether > 4 * TICKS && mind.mSeen[from].mRoom != getLookout().mCamsRoom && mind.mSeen[from].mRoom != getLookout().mScopeRoom;  break;
					case Say::WATCHING:		fits = fits && (hasWatched(bot) || isHunter(bot));  break;
					case Say::DIDNTSEE:		fits = fits && bot != mCaller && ((!hasBeenSaid(Say::ABOUTTO, bot) && !hasBeenSaid(Say::FORHELP, bot)) || random(5) == 0);  break;		// Oops
					case Say::YOUTOO:		fits = fits && !isPartner && (isHunter(bot) || from == mCaller || nullptr != findNote(bot, from, mMeetingPlace, 25 * TICKS));  break;
					case Say::THROUGHVENT:	fits = fits && hasVent(mMeetingPlace);  break;
					case Say::NOTSELF:		fits = fits && bot == mCaller && mMeetingPlace >= 0;  break;
					case Say::JESTERISH:	fits = fits && mSetup.mHasRoles && !mind.mCertain[from] && !isTakenForJester(from) && (line.mSay == Say::VOTEDARE || findOdd(bot) == from || random(6) == 0);  break;
					case Say::VOTEDARE:		fits = fits && (isHunter(bot) || player.mRole == Role::JESTER || random(4) == 0);  break;
					case Say::STANDBY: case Say::TOOEASY: case Say::EXCUSES: case Say::COVERS: case Say::NICETRY:	fits = fits && doubts;  break;
					case Say::TURNAROUND:	fits = fits && !isPartner && (isHunter(bot) || doubts);  break;
					case Say::BACK: case Say::NOTWITHME: case Say::SAWNOBODY:	fits = false;  break;			// Has got its own place
					case Say::SHORTCUT:		fits = fits && (!isHunter(bot) || random(2) == 0);  break;
					case Say::MAYVENT:		fits = fits && (player.mRole == Role::ENGINEER || (isHunter(bot) && mind.mRoleClaim == Role::NONE && random(3) == 0));  break;
					case Say::CORNER:		fits = fits && !hasBeenSaid(Say::JUSTMISSED, bot) && (isHunter(bot) ? (random(2) == 0) : (nullptr != findNote(bot, bot, line.mPlace, 60 * TICKS)));  break;
					case Say::JUSTMISSED:	fits = fits && !hasBeenSaid(Say::CORNER, bot) && (isHunter(bot) ? (random(2) == 0) : (nullptr != findNote(bot, bot, line.mPlace, 60 * TICKS)));  break;
					case Say::DUMBSPY:		fits = fits && random(2) == 0;  break;
					case Say::LASTSPY:		fits = fits && doubts;  break;
					case Say::BIGBRAIN:		fits = fits && doubts && !hasBeenSaid(Say::BIGBRAIN);  break;
					case Say::NOBODYSAW:	fits = fits && doubts && !mind.mSeenWork[from];  break;
					case Say::PROOF: case Say::WITNESS:	fits = fits && mind.mCertain[from];  break;
					case Say::NOPROOF: case Say::FEELING:	fits = fits && !mind.mCertain[from];  break;
					case Say::MYJOB:		fits = fits && (room >= 0 || isHunter(bot));  break;
					case Say::NOJOB:		fits = fits && room < 0;  break;
					case Say::REALDET:		fits = fits && !isPartner && (player.mRole == Role::DETECTIVE || (isHunter(bot) && mind.mRoleClaim == Role::NONE && random(4) == 0));  break;
					case Say::NOCLUES:		fits = fits && !isAnyoneLocked();  break;
					case Say::WASNTME:		fits = fits && (isHunter(bot) || line.mPlace < 0 || nullptr == findNote(bot, bot, line.mPlace, 60 * TICKS));  break;
					case Say::NOTREALME:	fits = fits && (mSplit[bot] > 0 || mind.mMorph > 0.35f || random(3) == 0) && (isHunter(bot) || line.mPlace < 0 || nullptr == findNote(bot, bot, line.mPlace, 60 * TICKS));  break;
					case Say::CONVENIENT:	fits = fits && doubts;  break;
					case Say::MAYBEMORPH:	fits = fits && !doubts;  break;
					case Say::LOCKEDIN:		fits = fits && (wasLockedIn(bot) || (isHunter(bot) && random(8) == 0));  break;
					case Say::NOTSHUT:		fits = fits && !isPartner && (isHunter(bot) ? (random(4) == 0) : (!wasShut(line.mPlace) && nullptr != findNote(bot, bot, line.mPlace, 40 * TICKS)));  break;
					case Say::BOLD:			fits = fits && !mind.mCertain[from] && random(2) == 0;  break;
					case Say::MIXEDUP: case Say::WASMORPH:	fits = fits && !doubts && !mind.mCertain[from];  break;
					case Say::ISAWIT:		fits = fits && (doubts || isHunter(bot));  break;
					case Say::REGRET:		fits = fits && (line.mDepth >= 1 || line.mSay == Say::VOTEFOR || getCornered() == bot || random(4) == 0);  break;
					case Say::GOODIDEA:		fits = fits && !doubts;  break;
					case Say::BADIDEA:		fits = fits && (doubts || random(5) == 0);  break;
					case Say::GLADROLE:		fits = fits && !doubts && !(player.mRole == (Role)line.mExtra);  break;
					case Say::ROLEDOUBT:	fits = fits && doubts;  break;
					case Say::THATSME:		fits = fits && !isPartner && ((!isHunter(bot) && player.mRole != Role::NONE && player.mRole == (Role)line.mExtra) || (isHunter(bot) && mind.mRoleClaim == (Role)line.mExtra));  break;
					case Say::SHOWYOU:		fits = fits && (isHunter(bot) || player.mRole != Role::NONE);  break;
					case Say::ASK:			fits = fits && mMinds[from].mClaim < 0;  break;
					case Say::OTHERWAY:		fits = fits && (isHunter(bot) || mind.mChased[from] >= 2 * TICKS);  break;
					case Say::WHICHONE:		fits = fits && doubts;  break;
					case Say::CORRECT: case Say::EARLIER:	fits = fits && mind.mClaim >= 0 && mind.mClaim != slip && mind.mSorries == 0;  break;
					case Say::HONEST:		fits = fits && mind.mSorries == 0;  break;
					default:  break;
				}
				if (fits)
					list.push_back(say);
			}
			if (list.empty())
				return false;
			// What they can't deny comes first, and then whatever fits best
			const Say say = (std::find(list.begin(), list.end(), Say::THATSME) != list.end()) ? Say::THATSME : chooseReply(bot, line, list);
			if (say == Say::PROVEIT || say == Say::ASK_EVIDENCE)
				mind.mAsksProof = -1;
			if ((say == Say::MIXEDUP || say == Say::WASMORPH) && mind.mAccuses == from)
				mind.mAccuses = -1;
			addLine(bot, say, needsWho(say) ? from : -1, (say == Say::CORRECT || say == Say::EARLIER) ? slip : (say == Say::WATCHING) ? getLookout().mCamsRoom : (say == Say::NOBODYTHERE || say == Say::NOTSHUT) ? line.mPlace : (say != Say::MYJOB) ? -1 : (room >= 0) ? room : getMap().mStations[random((uint32_t)getMap().mStations.mCount)].mRoom);
			return true;
		}

		bool Game::excuse(int bot, int accuser)
		{
			// Whatever sounds good. The honest ones only say what's true, and still don't always get believed
			const Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			if (bot == mCaller && mMeetingPlace >= 0 && (mind.mAccusedOf == Say::SELFREPORT || mind.mAccusedOf == Say::QUICK) && !hasBeenSaid(Say::NOTSELF, bot))
			{
				addLine(bot, Say::NOTSELF, -1, -1);
				return true;
			}
			{
				// The machine has seen it! And very rarely, somebody hopes that nobody checks
				int seconds = 0;
				const int logged = getLogged(bot, seconds);
				if (!hasBeenSaid(Say::LOGGED, bot) && ((logged >= 0 && random(4) != 0) || (logged < 0 && isHunter(bot) && mind.mClaim >= 0 && random(16) == 0)))
				{
					addLine(bot, Say::LOGGED, -1, (logged >= 0) ? logged : mind.mClaim);
					return true;
				}
			}
			std::vector<Say> excuses;
			const auto add = [&](Say say)
			{
				if (!hasBeenSaid(say, bot))
					excuses.push_back(say);
			};
			const bool isVentTalk = (mind.mAccusedOf == Say::VENTED || mind.mAccusedOf == Say::VENTJUMP || mind.mAccusedOf == Say::DETAILVENT);
			if (isVentTalk && mSetup.mHasRoles && !hasBeenSaid(Say::MAYVENT, bot) && (player.mRole == Role::ENGINEER || (isHunter(bot) && mind.mRoleClaim == Role::NONE && random(4) == 0)))
			{
				addLine(bot, Say::MAYVENT, -1, -1);
				return true;
			}
			// What fits best has got the best chances
			const auto addOften = [&](Say say)
			{
				for (int k = 0; k < 3; ++k)
					add(say);
			};
			switch (mind.mAccusedOf)
			{
				case Say::VENTJUMP: case Say::BEFORE: case Say::SAWYOU:
					addOften(Say::SHORTCUT);
					break;
				case Say::NOTINTHERE:
					addOften(hasBeenSaid(Say::JUSTMISSED, bot) || random(2) == 0 ? Say::CORNER : Say::JUSTMISSED);
					break;
				case Say::FAKEWORK: case Say::LAZY: case Say::NOBODYSAW:
					if (isHunter(bot) || isNeutral(bot) || countJobsDone(bot) > 0)
						addOften(Say::BARMOVED);
					break;
				default:
					if (isPressing(mind.mAccusedOf) || mind.mAccusedOf == Say::NEAR)
						add(Say::DUMBSPY);
					break;
			}
			if (random(3) == 0 && (isHunter(bot) ? (random(3) == 0) : countJobsDone(bot) >= 3))
				add(Say::JOBSDONE);
			if (accuser >= 0 && ((mMinds[accuser].mPastAccused >> bot) & 1) != 0 && random(2) == 0)
				add(Say::WHYME);
			if (wasRecent(mDarkTick) || (isHunter(bot) && random(8) == 0))
				add(Say::DARK);
			if (wasRecent(mBrokenTick) && (isHunter(bot) || nullptr != findNote(bot, bot, mBrokenRoom, 25 * TICKS)))
				if (!isHunter(bot) || random(4) == 0)
					add(Say::REPAIR);
			if (random(4) == 0)
				add(Say::LOST);
			if (random(4) == 0)
				add(Say::FLED);
			add(Say::COINCIDENCE);
			if (random(2) == 0)
				add(Say::CHECKME);
			if (couldBeSheriff() && random(3) == 0 && !hasBeenSaid(Say::BADSHERIFF))
				excuses.push_back(Say::BADSHERIFF);
			const bool isAccused = (accuser >= 0 && !mPlayers[accuser].mIsOut && !(player.mIsSpy && mPlayers[accuser].mIsSpy));
			if (isAccused && (mind.mSeen[accuser].mTogether > 5 * TICKS || (isHunter(bot) && random(6) == 0)))
				add(Say::SPARED);
			if (isAccused)
				add(Say::FRAMED);
			if (excuses.empty())
				return false;
			Line accusation;
			for (const Line& line : mLines)
				accusation = (line.mFrom == accuser && line.mWho == bot && isAccusation(line.mSay)) ? line : accusation;
			accusation.mWho = (int8_t)bot;
			const Say say = chooseReply(bot, accusation, excuses);
			addLine(bot, say, (say == Say::BADSHERIFF) ? getReported()->mWho : needsWho(say) ? accuser : -1, -1);
			return true;
		}

		bool Game::couldBeSheriff() const
		{
			const Capsule* reported = getReported();
			if (!mSetup.mHasRoles || nullptr == reported || reported->mIsOld)
				return false;
			// Not if there's one who's still here, at least they say so
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (!mPlayers[k].mIsOut && mMinds[k].mRoleClaim == Role::SHERIFF)
					return false;
			}
			return (mMinds[reported->mWho].mRoleClaim == Role::NONE || mMinds[reported->mWho].mRoleClaim == Role::SHERIFF);
		}

		int Game::getRival(int who, int without) const
		{
			int rival = -1;
			if (who < 0)
				return rival;
			for (const Line& line : mLines)
			{
				// Either way round
				const int other = !isAccusation(line.mSay) ? -1 : (line.mWho == who) ? line.mFrom : (line.mFrom == who) ? line.mWho : -1;
				if (other >= 0 && other != without && other != who && !mPlayers[other].mIsOut)
					rival = other;
			}
			return rival;
		}

		bool Game::press(int bot, int who)
		{
			const Mind& mind = mMinds[bot];
			if (mMeetingPlace < 0 || who < 0 || who == mCaller || mPlayers[who].mIsOut || mind.mCertain[who])
				return false;
			const Note* note = findNote(bot, who, mMeetingPlace, 25 * TICKS);
			if (nullptr == note && !(isHunter(bot) && random(3) == 0))
				return false;
			int count = 0;
			for (const Line& line : mLines)
				count += (line.mFrom == bot && isPressing(line.mSay)) ? 1 : 0;
			if (count >= 3)
				return false;
			// The honest ones only say what they've seen
			const bool lies = (nullptr == note);
			bool isAlone = true;
			for (int k = 0; k < getNumPlayers(); ++k)
				isAlone = isAlone && (k == bot || k == who || nullptr == findNote(bot, k, mMeetingPlace, 25 * TICKS));
			const Capsule* reported = getReported();
			std::vector<Say> list;
			const auto add = [&](Say say)
			{
				if (!hasBeenSaid(say))
					list.push_back(say);
			};
			if (lies || note->mTick + 8 * TICKS > mMeetingTick)
				add(Say::STOODBY);
			if (lies || (note->mHeading >= 0 && note->mHeading != mMeetingPlace))
				add(Say::WALKEDOFF);
			add(Say::NOREPORT);
			add(Say::INROOM);
			if (count > 0)
				add(Say::WHATDOING);
			if (isAlone || lies)
				add(Say::ONLYYOU);
			if (nullptr != reported && !reported->mIsOld && (lies || reported->mTick + 14 * TICKS > mMeetingTick))
				add(Say::FRESH);
			if (list.empty())
				return false;
			addLine(bot, list[random((uint32_t)list.size())], who, -1);
			return true;
		}

		std::vector<Say> Game::getConclusions(int of, int who) const
		{
			// Two and two together, from what they've seen
			std::vector<Say> list;
			if (who < 0 || who == of || mPlayers[who].mIsOut)
				return list;
			const Mind& mind = mMinds[of];
			const int victim = getVictimOf();
			const std::vector<Note>& notes = mind.mNotes[who];
			const bool isRecent = (!notes.empty() && notes.back().mTick + 25 * TICKS > mMeetingTick);
			const bool wasClose = isRecent && mMeetingPlace >= 0 && who != mCaller && (notes.back().mRoom == mMeetingPlace || areNeighbors(notes.back().mRoom, mMeetingPlace));
			if (wasFast() && wasClose)
				list.push_back(Say::FASTONE);
			if (victim >= 0 && !mind.mNotes[victim].empty())
			{
				// Both in the same room, and nobody has seen the other one after that
				const Note& last = mind.mNotes[victim].back();
				if (std::any_of(notes.begin(), notes.end(), [&](const Note& note) { return note.mRoom == last.mRoom && last.mTick + 60 * TICKS > mMeetingTick && note.mTick + 5 * TICKS > last.mTick && last.mTick + 5 * TICKS > note.mTick; }))
					list.push_back(Say::LASTWITH);
			}
			if (wasDark() && wasClose)
				list.push_back(Say::INTHEDARK);
			bool isOnly = (mMeetingPlace >= 0 && who != mCaller && (wasClose || !isRecent || notes.back().mTick + 6 * TICKS <= mMeetingTick));
			for (int k = 0; k < getNumPlayers() && isOnly; ++k)
				isOnly = (k == of || k == who || k == mCaller || mPlayers[k].mIsOut || (hasRecentlySeen(of, k, 12 * TICKS) && mind.mSeen[k].mRoom != mMeetingPlace));
			if (isOnly)
				list.push_back(Say::ONLYLEFT);
			if (wasBroken() && nullptr != findNote(of, of, mBrokenRoom, 30 * TICKS) && nullptr == findNote(of, who, mBrokenRoom, 40 * TICKS))
				list.push_back(Say::NOHELP);
			if (isRecent && notes.back().mHeading >= 0 && mind.mSeen[who].mTogether > 3 * TICKS && victim >= 0 && mMeetingPlace >= 0)
				list.push_back(Say::LEFTUS);
			return list;
		}

		bool Game::deduce(int bot, int who)
		{
			const Mind& mind = mMinds[bot];
			if (who < 0 || mPlayers[who].mIsOut || mind.mCertain[who])
				return false;
			int count = 0;
			for (const Line& line : mLines)
				count += (line.mFrom == bot && isPressing(line.mSay)) ? 1 : 0;
			if (count >= 3)
				return false;
			std::vector<Say> list = getConclusions(bot, who);
			if (isHunter(bot) && random(4) == 0 && mMeetingPlace >= 0 && who != mCaller)
			{
				// Or just make something up
				if (wasFast())
					list.push_back(Say::FASTONE);
				if (wasDark())
					list.push_back(Say::INTHEDARK);
				list.push_back(Say::ONLYLEFT);
			}
			list.erase(std::remove_if(list.begin(), list.end(), [&](Say say) { return hasBeenSaid(say); }), list.end());
			if (list.empty())
				return false;
			addLine(bot, list[random((uint32_t)list.size())], who, -1);
			return true;
		}

		bool Game::stepIn(int bot)
		{
			// Who's in the middle of it? The latest ones
			const Mind& mind = mMinds[bot];
			const Line* fight = nullptr;
			for (size_t k = (mLines.size() > 5) ? (mLines.size() - 5) : 0; k < mLines.size(); ++k)
			{
				const Line& line = mLines[k];
				if (line.mWho >= 0 && line.mWho != bot && line.mFrom != bot && isAccusation(line.mSay) && !mPlayers[line.mWho].mIsOut && !mPlayers[line.mFrom].mIsOut)
					fight = &line;
			}
			if (nullptr == fight)
				return false;
			const int accuser = fight->mFrom;
			const int accused = fight->mWho;
			const bool isSpy = mPlayers[bot].mIsSpy;
			const bool isPartner = isSpy && (mPlayers[accuser].mIsSpy || mPlayers[accused].mIsSpy);
			std::vector<Say> list;
			const auto add = [&](Say say)
			{
				if (!hasBeenSaid(say))
					list.push_back(say);
			};
			if (couldBeSheriff() && mPlayers[bot].mRole != Role::SHERIFF && mind.mSuspicion[accused] < 0.5f)
				add(Say::BADSHERIFF);
			if (!isPartner && !mind.mCertain[accused] && !mind.mCertain[accuser])
			{
				add(Say::ONEOFTWO);
				if (isHunter(bot) ? (random(2) == 0) : (mind.mSuspicion[accuser] > 0.36f && mind.mSuspicion[accused] > 0.36f && random(2) == 0))
					add(Say::BOTHSPIES);
			}
			if (!(isSpy && mPlayers[accuser].mIsSpy) && mind.mSuspicion[accused] < 0.45f)
				add(Say::REVENGE);
			if (mPhaseTicks > 12 * TICKS && (mPlayers[bot].mRole == Role::JESTER || random(3) == 0))
				add(Say::STIRUP);
			if (list.empty())
				return false;
			const Say say = list[random((uint32_t)list.size())];
			if (isBetweenTwo(say) && getRival((say == Say::REVENGE) ? accuser : accused, bot) < 0)
				return false;
			addLine(bot, say, (say == Say::BADSHERIFF) ? getReported()->mWho : (say == Say::REVENGE) ? accuser : (say == Say::STIRUP) ? -1 : accused, -1);
			return true;
		}

		void Game::tellRole(int bot)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			Role role = player.mRole;
			if (isHunter(bot))
			{
				// Sticks to the story, and doesn't take what somebody else has already claimed
				role = mind.mRoleClaim;
				if (role == Role::NONE && !mind.mSaidNoRole && random(8) < 5)
				{
					role = (Role)(1 + random(NUM_CREW_ROLES));
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && mMinds[k].mRoleClaim == role)
							role = Role::NONE;
					}
				}
			}
			else if (mind.mRoleClaim != Role::NONE)
				role = mind.mRoleClaim;				// Sticks to it
			else if (mind.mSaidNoRole)
				role = Role::NONE;
			else if (role != Role::NONE && random(5) == 0)
				role = Role::NONE;					// Better not to tell anybody
			else if (role == Role::NONE && random(8) == 0)
			{
				// A bluff, so that the spies think twice
				role = (random(3) == 0) ? Role::VETERAN : (random(2) == 0) ? Role::SHERIFF : Role::GUARDIAN;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != bot && mMinds[k].mRoleClaim == role)
						role = Role::NONE;
				}
			}
			mind.mSaidNoRole = (role == Role::NONE);
			if (role == Role::NONE)
				addLine(bot, Say::NOROLE, -1, -1);
			else
				addLine(bot, (!hasBeenSaid(Say::CLAIM, bot) && random(2) == 0) ? Say::CLAIM : Say::MYROLE, -1, (int)role);
		}

		void Game::answer(int bot, Say question, int from, int top, int place)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const auto getJobRoom = [&](int wanted)
			{
				// Where they've really done something
				int room = -1;
				for (const Job& job : player.mJobs)
				{
					if (job.mDone && (wanted < 0 || getMap().mStations[job.mStation].mRoom == wanted))
						room = getMap().mStations[job.mStation].mRoom;
				}
				return room;
			};
			switch (question)
			{
				case Say::ASK_DOING:
				{
					const int room = mind.mAskedPlace;
					if (room < 0)
						tellWhere(bot, place);
					else if (random(6) == 0)
						addLine(bot, (random(2) == 0) ? Say::DUNNO : Say::DENY, -1, -1);
					else if ((isHunter(bot) ? (random(3) == 0) : (getJobRoom(room) >= 0)) && random(3) != 0)
						addLine(bot, Say::MYJOB, -1, room);
					else
						addLine(bot, (random(4) == 0) ? Say::PASSING : Say::WORKING, -1, room);
					break;
				}
				case Say::ASK_SEEN:
					if (top >= 0 && mind.mCertain[top] && accuse(bot, top))
					{
						mind.mHeard[top] |= (1u << bot);
						mind.mAccuses = top;
					}
					else
						tellSeen(bot);
					break;
				case Say::ASK_WHY:
				{
					// Whom had they accused?
					const int who = mind.mAccuses;
					if (who < 0 || mPlayers[who].mIsOut)
						addLine(bot, (from == -1 || random(2) == 0) ? Say::FEELING : Say::NOIDEA, -1, -1);
					else
						giveReason(bot, who);
					break;
				}
				case Say::ASK_WHO:
				{
					int friendly = -1;
					bool isAlone = true;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut)
							continue;
						isAlone = isAlone && !hasRecentlySeen(bot, k, 10 * TICKS);
						if (mind.mSeen[k].mTogether > 5 * TICKS && hasRecentlySeen(bot, k, 8 * TICKS) && (friendly < 0 || mind.mSeen[k].mTogether > mind.mSeen[friendly].mTogether))
							friendly = k;
					}
					if (friendly >= 0 && place == player.getRoom())
						addLine(bot, Say::WITH, friendly, place);
					else if (isAlone || isHunter(bot))
						addLine(bot, (random(3) == 0) ? Say::SAWNOBODY : Say::ALONE, -1, place);
					else
						tellSeen(bot);
					break;
				}
				case Say::ASK_WAY:
				{
					const std::vector<Note>& own = mind.mNotes[bot];
					const int goal = getRoomAt(mind.mGoalX, (float)getFloor(mind.mGoalDeck));
					const int before = (own.size() >= 2) ? own[own.size() - 2].mRoom : -1;
					if (before >= 0 && before != place && !(isHunter(bot) && before == mMeetingPlace) && random(2) == 0)
						addLine(bot, Say::CAMEFROM, -1, before);
					else if (goal != place && goal != mMeetingPlace)
						addLine(bot, Say::GOINGTO, -1, goal);
					else if (getJobRoom(-1) >= 0)
						addLine(bot, Say::MYJOB, -1, getJobRoom(-1));
					else
						addLine(bot, Say::DUNNO, -1, -1);
					break;
				}
				case Say::ASK_JOB:
				{
					int room = getJobRoom(-1);
					if (isHunter(bot))
						room = (random(5) == 0) ? -1 : getMap().mStations[random((uint32_t)getMap().mStations.mCount)].mRoom;
					addLine(bot, (room >= 0) ? Say::MYJOB : Say::NOJOB, -1, room);
					break;
				}
				case Say::ASK_TRUST:
				{
					int best = -1;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut)
							continue;
						if (best < 0 || mind.mSuspicion[k] < mind.mSuspicion[best])
							best = k;
					}
					if (best >= 0 && mind.mSuspicion[best] < 0.36f)
						addLine(bot, Say::ITRUST, best, -1);
					else
						shrug(bot, from >= 0);
					break;
				}
				case Say::ASK_ME:
				{
					const bool likes = isHunter(bot) ? (mind.mBonds[from] > -0.3f) : (mind.mSuspicion[from] < 0.27f);
					addLine(bot, likes ? Say::YESYOU : Say::NOTYOU, from, -1);
					break;
				}
				case Say::ASK_ROLE:
				case Say::ASK_ROLES:
					tellRole(bot);
					break;
				case Say::ASK_LAST:
				{
					const int who = mind.mAskedAbout;
					if (who < 0)
						break;
					const std::vector<Note>& notes = mind.mNotes[who];
					const bool knows = (!notes.empty() && notes.back().mTick + 45 * TICKS > mMeetingTick);
					// A spy who's just been with them won't say so
					const auto count = [&](Say say)  { return (int)std::count_if(mLines.begin(), mLines.end(), [&](const Line& line) { return line.mSay == say; }); };
					const int limit = 1 + (int)((mSetup.mSeed + mMeetingTick) % 3);
					const bool isInARow = (mLines.size() >= 2 && std::all_of(mLines.end() - 2, mLines.end(), [](const Line& line) { return line.mSay == Say::LASTSEEN || line.mSay == Say::NEVERSAW; }));
					if (from < 0 && (isInARow || count(Say::LASTSEEN) + count(Say::NEVERSAW) >= limit || (!knows && count(Say::NEVERSAW) > 0)))
						mNextLine = 5;				// They've heard enough
					else if (knows && isHunter(bot) && notes.back().mRoom == mMeetingPlace)
					{
						// Somewhere else, a bit earlier
						int room = -1;
						for (const Note& note : notes)
							room = (note.mRoom != mMeetingPlace) ? note.mRoom : room;
						if (room < 0 || random(4) == 0)
						{
							room = randomRoom();
							while (room == mMeetingPlace)
								room = randomRoom();
						}
						addLine(bot, Say::LASTSEEN, who, room);
					}
					else if (knows)
						addLine(bot, Say::LASTSEEN, who, notes.back().mRoom);
					else
						addLine(bot, Say::NEVERSAW, who, -1);
					break;
				}
				case Say::ASK_SAWME:
				{
					const std::vector<Note>& notes = mind.mNotes[from];
					if (!notes.empty() && notes.back().mTick + 14 * TICKS > mMeetingTick)
						addLine(bot, Say::SAWME, from, notes.back().mRoom);
					else
						addLine(bot, Say::NOTSEENYOU, from, -1);
					break;
				}
				case Say::ASK_EVIDENCE:
					showEvidence(bot, from);
					break;
				case Say::LASTCHANCE:
					bond(bot, from, -0.15f);
					if (random(3) == 0)
						tellWhere(bot, place);
					else if (!excuse(bot, from))
						addLine(bot, Say::DENY, -1, -1);
					break;
				case Say::ASK_YOU:
					bond(bot, from, -0.15f);
					if (bot == mRobotnik && random(2) == 0)
						addLine(bot, Say::HOHO, -1, -1);
					else if (random(4) == 0 && !hasBeenSaid(Say::ASK_YOU, bot))
						addLine(bot, Say::ASK_YOU, from, -1);				// "Are YOU?"
					else
						addLine(bot, (random(3) == 0) ? Say::TRUSTME : Say::DENY, -1, -1);
					break;
				case Say::ASK_CAMS:
				{
					// Whom have they seen there?
					int best = -1;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						const std::vector<Note>& notes = mind.mNotes[k];
						if (k != bot && !mPlayers[k].mIsOut && !notes.empty() && notes.back().mByCam && !(player.mIsSpy && mPlayers[k].mIsSpy) && (best < 0 || mind.mSuspicion[k] > mind.mSuspicion[best]))
							best = k;
					}
					if (best >= 0 && hasWatched(bot))
						addLine(bot, mind.mCertain[best] ? Say::WITNESS : Say::SAW, best, mind.mNotes[best].back().mRoom);
					else if (hasWatched(bot) && !hasBeenSaid(Say::WATCHING, bot))
						addLine(bot, Say::WATCHING, -1, getLookout().mCamsRoom);
					else
						addLine(bot, Say::SAWNOBODY, -1, -1);
					break;
				}
				case Say::CLAIM:
				{
					const int who = mind.mAskedAbout;
					if (who < 0 || who == bot || mPlayers[who].mIsOut)
						break;
					if (isHunter(bot) && mind.mRoleClaim != Role::NONE && mind.mRoleClaim == mMinds[who].mRoleClaim && !(player.mIsSpy && mPlayers[who].mIsSpy))
						addLine(bot, Say::THATSME, who, -1);				// Too bad that they've said the same
					else
						addLine(bot, (mind.mSuspicion[who] > 0.45f || (isHunter(bot) && !mPlayers[who].mIsSpy && random(2) == 0)) ? Say::ROLEDOUBT : (random(3) != 0) ? Say::GLADROLE : Say::NO, who, -1);
					break;
				}
				case Say::ASK_TWICE:
				{
					// Somebody else saw them where they can't have been
					int best = -1;
					for (const Line& other : mLines)
					{
						const int who = other.mWho;
						if (who < 0 || who == bot || other.mFrom == bot || mPlayers[who].mIsOut || other.mPlace < 0 || (other.mSay != Say::SAW && other.mSay != Say::JUSTBEFORE && other.mSay != Say::DETAILSAW && other.mSay != Say::ONCAMS))
							continue;
						const std::vector<Note>& notes = mind.mNotes[who];
						if (!notes.empty() && notes.back().mTick + 12 * TICKS > mMeetingTick && notes.back().mRoom != other.mPlace && nullptr == findNote(bot, who, other.mPlace, 40 * TICKS))
							best = who;
					}
					if (best < 0 && isHunter(bot) && random(3) == 0)
					{
						for (int k = 0; k < getNumPlayers(); ++k)
							best = (k != bot && !mPlayers[k].mIsOut && isFriend(bot, k)) ? k : best;
					}
					if (best >= 0)
						addLine(bot, Say::TWICE, best, -1);
					else
						shrug(bot, from >= 0);
					break;
				}
				case Say::ASK_THINK:
				case Say::ASK_PROOF:
				{
					const float needed = isHunter(bot) ? 0.38f : 0.45f;
					if (question == Say::ASK_PROOF && top >= 0 && (mind.mCertain[top] || (isHunter(bot) && random(8) == 0)) && !hasBeenSaid(Say::PROOF, bot) && random(2) == 0)
					{
						mind.mAccuses = top;
						addLine(bot, Say::PROOF, top, -1);
						break;
					}
					if (top >= 0 && mind.mSuspicion[top] > needed && accuse(bot, top))
					{
						mind.mAccuses = top;
						mind.mHeard[top] |= (1u << bot);
					}
					else if (question == Say::ASK_PROOF)
						addLine(bot, Say::NOPROOF, -1, -1);
					else if (top >= 0 && mind.mSuspicion[top] > needed)
					{
						mind.mAccuses = top;
						addLine(bot, (mind.mSuspicion[top] > 0.65f) ? Say::BET : Say::SUSPECT, top, -1);
					}
					else
						shrug(bot, from >= 0);
					break;
				}
				case Say::ASK_VOTE:
				case Say::ASK_SKIP:
				{
					// One more, and they've won
					const bool isLastChance = !isHunter(bot) && question == Say::ASK_SKIP && countActive(false) <= countActive(true) + 2;
					if (top >= 0 && (mind.mCertain[top] || mind.mSuspicion[top] > (isHunter(bot) ? 0.45f : 0.56f)))
					{
						mind.mWantsVote = true;
						addLine(bot, Say::VOTEFOR, top, -1);
					}
					else
						addLine(bot, isLastChance ? Say::DONTSKIP : (question == Say::ASK_SKIP || random(2) == 0) ? Say::SKIP : Say::NOIDEA, -1, -1);
					break;
				}
				default:
					if (random(12) == 0)
						addLine(bot, Say::DUNNO, -1, -1);
					else if (mind.mClaim >= 0 && random(3) == 0)
						answer(bot, Say::ASK_WAY, from, top, place);		// They've told them already
					else
						tellWhere(bot, place);
					break;
			}
		}

		bool Game::hasBeenSaid(Say say, int from) const
		{
			for (const Line& line : mLines)
			{
				if (line.mSay == say && (from < 0 || line.mFrom == from))
					return true;
			}
			return false;
		}

		const Note* Game::findSomebody(int bot, int place, int& outWho) const
		{
			const Note* best = nullptr;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || (mPlayers[bot].mIsSpy && mPlayers[k].mIsSpy) || (mMinds[bot].mHeard[k] & (1u << bot)) != 0)
					continue;
				const Note* note = findNote(bot, k, place, 30 * TICKS);
				if (nullptr != note && (nullptr == best || note->mTick > best->mTick))
				{
					best = note;
					outWho = k;
				}
			}
			return best;
		}

		bool Game::talkToWawario(int bot)
		{
			int active = 0;
			for (const Player& player : mPlayers)
				active += player.mIsOut ? 0 : 1;
			if (!isWawarioAround() || mLines.size() < 3)
				return false;
			// They'd like to have a word with Wawario, too. Once somebody has started, the next ones can't help it, and he always has the last word
			const auto isToHim = [](const Line& line) { return line.mSay == Say::WAWARIO; };
			const int count = (int)std::count_if(mLines.begin(), mLines.end(), isToHim);
			const int own = (int)std::count_if(mLines.begin(), mLines.end(), [&](const Line& line) { return isToHim(line) && line.mFrom == bot; });
			const bool isArguing = isToHim(mLines.back()) || isToHim(mLines[mLines.size() - 2]);
			if (count < std::min(active, 9) && own < 2 && mLines.back().mFrom != bot && random(100) < (isArguing ? 72u : (count > 0) ? 14u : (getCornered() >= 0) ? 0u : 7u))
			{
				const int step = getWawarioStep();
				int which = 0;
				if (step > 0 && mArgument < 0)
				{
					// Something they haven't had yet in this round
					std::vector<int> fresh;
					for (int k = 0; k < NUM_ARGUMENTS; ++k)
					{
						if ((mArguments >> k & 1) == 0)
							fresh.push_back(k);
					}
					mArgument = fresh.empty() ? (int)random(NUM_ARGUMENTS) : fresh[random((uint32_t)fresh.size())];
				}
				const int next = getNextArgument();
				if (step > 0 && next >= 0 && random(100) < 62)
					which = next;
				else
				{
					for (int tries = 0; tries < 6; ++tries)
					{
						which = (step > 0) ? (FIRST_REACTION + (step - 1) * NUM_WAWARIO_REACTIONS + (int)random(NUM_WAWARIO_REACTIONS)) : (random(5) == 0) ? 1 : (int)random(NUM_WAWARIO_FIRST);
						if (std::none_of(mLines.begin(), mLines.end(), [&](const Line& line) { return isToHim(line) && line.mExtra == which; }))
							break;
					}
				}
				addLine(bot, Say::WAWARIO, -1, which);
				return true;
			}
			return false;
		}

		bool Game::suggest(int bot, int top)
		{
			Mind& mind = mMinds[bot];
			const Personality& personality = mind.mTraits;
			int claims = 0;
			int active = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				active += mPlayers[k].mIsOut ? 0 : 1;
				claims += (!mPlayers[k].mIsOut && mMinds[k].mClaim >= 0) ? 1 : 0;
			}
			const bool isSpy = mPlayers[bot].mIsSpy;
			const bool isLate = (mPhaseTicks > getTalkingTicks() / 2);
			if (mSetup.mHasRoles && random(5) == 0 && !hasBeenSaid(Say::JESTERISH))
			{
				const int odd = findOdd(bot);
				if (odd >= 0 && !mind.mCertain[odd])
				{
					addLine(bot, Say::JESTERISH, odd, -1);
					return true;
				}
			}
			const int cornered = getCornered();
			if (mSetup.mHasRoles && cornered >= 0 && cornered != bot && !mind.mCertain[cornered] && !isTakenForJester(cornered) && random(getOddness(cornered) > 0 ? 4 : 24) == 0)
			{
				// Everybody's against them, and they don't even seem to mind. Wait a moment!
				addLine(bot, Say::JESTERTRAP, cornered, -1);
				return true;
			}
			if (mSetup.mHasRoles && isLate && random(6) == 0 && !hasBeenSaid(Say::JESTERTRAP))
			{
				// They all want the same one. Isn't that a bit too easy? A spy likes to say that, too
				int counts[MAX_PLAYERS] = { 0 };
				int most = -1;
				for (const Line& line : mLines)
				{
					if (line.mWho >= 0 && line.mFrom != bot && isAccusation(line.mSay) && !mPlayers[line.mWho].mIsOut && ++counts[line.mWho] >= 3 && (most < 0 || counts[line.mWho] > counts[most]))
						most = line.mWho;
				}
				if (most >= 0 && most != bot && !mind.mCertain[most] && (mind.mJester[most] > 0.1f || (isSpy && mPlayers[most].mIsSpy) || random(3) == 0))
				{
					addLine(bot, Say::JESTERTRAP, most, -1);
					return true;
				}
			}
			if (random(2) == 0 && !hasBeenSaid(Say::DEFENDED))
			{
				// Has somebody defended a spy?
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const int who = (k + bot) % getNumPlayers();
					if (who == bot || mPlayers[who].mIsOut || mDefended[who] < 0 || mDefended[who] == bot || (isSpy && mPlayers[who].mIsSpy) || mind.mBonds[who] >= 0.35f)
						continue;
					addLine(bot, Say::DEFENDED, who, -1);
					return true;
				}
			}
			switch (random(21))
			{
				case 13:
				case 20:
				{
					// Who's hiding there?
					int quiet = -1;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut || (isSpy && mPlayers[k].mIsSpy) || std::any_of(mLines.begin(), mLines.end(), [k](const Line& line) { return line.mFrom == k; }))
							continue;
						if (quiet < 0 || mind.mSuspicion[k] > mind.mSuspicion[quiet])
							quiet = k;
					}
					if (quiet < 0 || mPhaseTicks < 7 * TICKS || hasBeenSaid(Say::QUIET))
						return false;
					addLine(bot, Say::QUIET, quiet, -1);
					return true;
				}
				case 14:
				{
					if (hasBeenSaid(Say::MEETAT))
						return false;
					// The others think of a safe place. Spies don't
					int place = isSpy ? getMap().mVents[random((uint32_t)getMap().mVents.mCount)].mRoom : randomRoom();
					if (!isSpy && hasVent(place))
						place = getMap().mHall;
					mind.mMeetAt = place;
					addLine(bot, Say::MEETAT, -1, place);
					return true;
				}
				case 15:
				case 16:
					if (hasBeenSaid(Say::JOBSFIRST) || getWorkPercent() < (isSpy ? 20 : 45))
						return false;
					mind.mEager = 1;
					addLine(bot, Say::JOBSFIRST, -1, -1);
					return true;
				case 17:
				case 18:
					if (hasBeenSaid(Say::COVERS))
						return false;
					for (const Line& line : mLines)
					{
						// For somebody who might be one of them?
						if ((line.mSay != Say::VOUCH && line.mSay != Say::ITRUST && line.mSay != Say::DOUBT && line.mSay != Say::WASWITHME && line.mSay != Say::TOOFAR && line.mSay != Say::FINDER) || line.mWho < 0 || line.mWho == bot || line.mFrom == bot)
							continue;
						if (mPlayers[line.mFrom].mIsOut || mPlayers[line.mWho].mIsOut || mind.mSuspicion[line.mWho] < 0.45f || (isSpy && mPlayers[line.mFrom].mIsSpy))
							continue;
						addLine(bot, Say::COVERS, line.mFrom, -1);
						return true;
					}
					return false;
				case 19:
					if (top < 0 || !isLate || mind.mSuspicion[top] < 0.55f || hasBeenSaid(Say::LASTCHANCE))
						return false;
					addLine(bot, Say::LASTCHANCE, top, -1);
					return true;
				case 8:
				case 9:
					if (!isLate || hasBeenSaid(Say::ASK_VOTE))
						return false;
					addLine(bot, Say::ASK_VOTE, -1, -1);
					return true;
				case 10:
					if (hasBeenSaid(Say::ASK_PROOF) || !(hasBeenSaid(Say::SUSPECT) || hasBeenSaid(Say::BET)))
						return false;
					addLine(bot, Say::ASK_PROOF, -1, -1);
					return true;
				case 11:
					if (!isLate || hasBeenSaid(Say::ASK_SKIP) || (top >= 0 && mind.mSuspicion[top] > 0.5f))
						return false;
					addLine(bot, Say::ASK_SKIP, -1, -1);
					return true;
				case 12:
					if (!mSetup.mHasRoles || hasBeenSaid(Say::ASK_ROLES))
						return false;
					addLine(bot, Say::ASK_ROLES, -1, -1);
					return true;
				case 0:
					if (mMeetingPlace < 0 || hasBeenSaid(Say::ASK_PLACE))
						return false;
					addLine(bot, Say::ASK_PLACE, -1, mMeetingPlace);
					return true;
				case 1:
					if (claims * 2 > active || hasBeenSaid(Say::ASK_ALL))
						return false;
					addLine(bot, Say::ASK_ALL, -1, -1);
					return true;
				case 2:
					if (top < 0 || mind.mAccuses >= 0 || mind.mSuspicion[top] < (isSpy ? 0.45f : 0.72f) || randomFloat() > personality.mBold)
						return false;
					mind.mAccuses = top;
					addLine(bot, Say::BET, top, -1);
					return true;
				case 3:
				{
					const int other = chooseFriend(bot);
					if (other < 0 || mind.mSuspicion[other] > 0.38f || hasBeenSaid(Say::STAY, bot))
						return false;
					mind.mStyle = Style::FRIEND;
					mind.mHasNewStyle = true;
					addLine(bot, Say::STAY, other, -1);
					return true;
				}
				case 4:
					if (countActive(false) + countActive(true) < 5 || hasBeenSaid(Say::PAIRS))
						return false;
					addLine(bot, Say::PAIRS, -1, -1);
					return true;
				case 5:
					if (top < 0 || mind.mSuspicion[top] < 0.42f || hasBeenSaid(Say::WATCH, bot))
						return false;
					mind.mStyle = Style::WATCHER;
					mind.mHasNewStyle = true;
					addLine(bot, Say::WATCH, top, -1);
					return true;
				case 6:
					if (mLines.size() < 6 || hasBeenSaid(Say::CALM))
						return false;
					addLine(bot, Say::CALM, -1, -1);
					return true;
				default:
					if (!isHunter(bot) && countActive(false) <= countActive(true) + 2 && !hasBeenSaid(Say::DONTSKIP) && random(2) == 0)
					{
						addLine(bot, Say::DONTSKIP, -1, -1);
						return true;
					}
					if (mLines.size() > 5 && !hasBeenSaid(Say::BIGBRAIN) && random(3) == 0)
					{
						addLine(bot, Say::BIGBRAIN, -1, -1);
						return true;
					}
					if (hasBeenSaid(Say::JOKE) || randomFloat() > personality.mTalkative)
						return false;
					addLine(bot, Say::JOKE, -1, -1);
					return true;
			}
		}

		void Game::tellWhere(int bot, int place)
		{
			const Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			if (isHunter(bot) && getFreshAlibi(bot) >= 0 && getFreshAlibi(bot) != mMeetingPlace && random(8) != 0)
			{
				// "I was doing this job!" And somebody may even have seen it
				addLine(bot, (random(3) != 0) ? Say::WORKING : Say::WHERE, -1, getFreshAlibi(bot));
				return;
			}
			// Who was with them?
			int friendly = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut)
					continue;
				if (isHunter(bot) && place != player.getRoom())
				{
					// They cover for each other. Or somebody is said to have been there who doesn't know about it
					if ((mPlayers[k].mIsSpy && random(14) == 0) || random(200) == 0)
						friendly = k;
				}
				else if (mind.mSeen[k].mTogether > 5 * TICKS && hasRecentlySeen(bot, k, 8 * TICKS) && (friendly < 0 || mind.mSeen[k].mTogether > mind.mSeen[friendly].mTogether))
					friendly = k;
			}
			bool worked = false;
			bool alone = (friendly < 0);
			if (isHunter(bot))
			{
				worked = (random(3) == 0);
				alone = alone && (random(4) == 0);
			}
			else
			{
				const Note* own = findNote(bot, bot, place, 15 * TICKS);
				worked = (nullptr != own && own->mWorked);
				for (int k = 0; k < getNumPlayers(); ++k)
					alone = alone && (k == bot || !hasRecentlySeen(bot, k, 10 * TICKS));
			}
			if (wasLockedIn(bot) && player.mLockedRoom != mMeetingPlace && (player.mLockedRoom == place || player.mLockedTick + 25 * TICKS > mMeetingTick) && (isHunter(bot) ? (random(4) == 0) : (random(4) != 0)))		// (Who has shut them?)
				addLine(bot, Say::LOCKEDIN, -1, player.mLockedRoom);
			else if (isHunter(bot) && random(wasShut(place) ? 8 : 40) == 0)
				addLine(bot, Say::LOCKEDIN, -1, place);						// It can be made up, too
			else if (player.mInterrupted >= 0 && getMap().mStations[player.mInterrupted].mRoom == place && random(3) != 0)
				addLine(bot, Say::MIDJOB, -1, place);
			else if (friendly >= 0 && random(3) != 0)
			{
				int company = 0;		// Only those who were really there
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Note* note = (k != bot && !mPlayers[k].mIsOut) ? findNote(bot, k, place, 12 * TICKS) : nullptr;
					company += (nullptr != note && !note->mByCam) ? 1 : 0;
				}
				if (company >= 2 && random(4) != 0)
					addLine(bot, Say::WITHALL, -1, place);
				else
					addLine(bot, Say::WITH, friendly, place);
			}
			else if (isHunter(bot) && random(110) == 0)
				addLine(bot, Say::WITHALL, -1, place);						// How brave
			else if (worked && random(2) == 0)
				addLine(bot, (isHunter(bot) && random(2) == 0) ? Say::MIDJOB : Say::WORKING, -1, place);
			else if (alone && random(2) == 0)
				addLine(bot, Say::ALONE, -1, place);
			else
				addLine(bot, Say::WHERE, -1, place);
		}

		void Game::tellSeen(int bot)
		{
			const Mind& mind = mMinds[bot];
			int best = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || mind.mNotes[k].empty() || mind.mNotes[k].back().mTick + 25 * TICKS < mMeetingTick || (mind.mHeard[k] & (1u << bot)) != 0)
					continue;
				if (best < 0 || mind.mNotes[k].back().mTick > mind.mNotes[best].back().mTick)
					best = k;
			}
			if (best < 0)
			{
				const Note* own = (mMeetingPlace >= 0) ? findNote(bot, bot, mMeetingPlace, 40 * TICKS) : nullptr;
				if (nullptr != own && random(2) == 0)
					addLine(bot, Say::NOBODY, -1, mMeetingPlace);
				else
					addLine(bot, Say::SAWNOBODY, -1, -1);
				return;
			}
			mMinds[bot].mHeard[best] |= (1u << bot);
			const Note& note = mind.mNotes[best].back();
			if (note.mHeading >= 0 && note.mHeading != note.mRoom)
				addLine(bot, Say::HEADING, best, note.mHeading);
			else if (note.mTick + 4 * TICKS > mMeetingTick && random(2) == 0)
				addLine(bot, Say::JUSTBEFORE, best, note.mRoom);
			else
				addLine(bot, note.mWorked ? Say::SEENWORK : Say::SAW, best, note.mRoom);
		}

		bool Game::accuse(int bot, int who)
		{
			// With whatever they really have against that one
			const Mind& mind = mMinds[bot];
			if (mind.mSeenVent[who])
				addLine(bot, Say::VENTED, who, mind.mVentRoom[who]);
			else if (mind.mCertain[who])
				addLine(bot, Say::WITNESS, who, -1);
			else
			{
				const Note* note = (mMeetingPlace >= 0) ? findNote(bot, who, mMeetingPlace, 25 * TICKS) : nullptr;
				if (nullptr == note && mMeetingPlace >= 0 && !hasBeenSaid(Say::SAW, bot))
				{
					// Next door, right before that?
					const std::vector<Note>& notes = mind.mNotes[who];
					for (size_t k = notes.size(); k > 0 && notes[k - 1].mTick + 14 * TICKS > mMeetingTick; --k)
					{
						if (isCloseToIt(notes[k - 1].mRoom) && who != mCaller)
						{
							addLine(bot, (notes[k - 1].mTick + 7 * TICKS > mMeetingTick) ? Say::JUSTBEFORE : Say::SAW, who, notes[k - 1].mRoom);
							return true;
						}
					}
				}
				if (nullptr == note && isHunter(bot) && mind.mSeen[who].mRoom >= 0 && random(7) == 0)
				{
					// Made up. If only those who tell the truth ever said that, it would be proof
					const int room = mind.mSeen[who].mRoom;
					if (mMinds[who].mClaim >= 0 && mMinds[who].mClaim != room && random(2) == 0)
						addLine(bot, Say::NOTTHERE, who, room);
					else if (random(2) == 0 && !hasBeenSaid(Say::TAMPER))
						addLine(bot, Say::TAMPER, who, room);
					else
						addLine(bot, Say::ASK_DOING, who, room);
					return true;
				}
				if (nullptr == note)
					return false;
				if (note->mHeading == mMeetingPlace)
					addLine(bot, Say::HEADING, who, mMeetingPlace);
				else if (note->mTick + 6 * TICKS > mMeetingTick && who != mCaller && random(2) == 0)
					addLine(bot, Say::NEAR, who, -1);
				else
					addLine(bot, Say::SAW, who, mMeetingPlace);
			}
			return true;
		}

		void Game::hear(int bot, const Line& original)
		{
			// In a showdown, everything counts more. Also what's wrong with it
			Line line = original;
			const bool hard = isHard(original.mSay);
			line.mSay = (original.mSay == Say::CAMKILL) ? Say::WITNESS : (original.mSay == Say::ONCAMS) ? Say::SAW : (original.mSay == Say::WATCHING) ? Say::WHERE : (original.mSay == Say::EXHIBIT) ? Say::SAWYOU : (original.mSay == Say::MIDJOB) ? Say::WORKING : (original.mSay == Say::LOCKEDIN) ? Say::WHERE : (original.mSay == Say::HARDCLEAR) ? Say::VOUCH : (original.mSay == Say::HARDROOM) ? Say::NOTINTHERE : (original.mSay == Say::CLAIM || original.mSay == Say::MAYVENT) ? Say::MYROLE : (original.mSay == Say::WITHALL) ? Say::WHERE : (original.mSay == Say::HARDALIBI) ? Say::WITH : (original.mSay == Say::HARDJOB) ? Say::MYJOB : (original.mSay == Say::HARDSAW) ? Say::WITNESS : (original.mSay == Say::HARDVENT) ? Say::VENTED : original.mSay;
			if (original.mSay == Say::YES || original.mSay == Say::NO)
			{
				// What it means depends on what it's about
				line.mSay = (Say)(uint8_t)original.mExtra;
				line.mExtra = -1;
				if (line.mSay == Say::VOTEDARE)
					suspect(bot, original.mFrom, 0.10f);
				if (line.mSay == Say::NONE)
				{
					// "Yes!" And then nothing?
					if (original.mSay == Say::YES && !isHunter(bot) && random(4) == 0)
					{
						mMinds[bot].mAsksProof = original.mFrom;
						mMinds[bot].mTurn = std::min(mMinds[bot].mTurn, 80);
					}
					return;
				}
				if (!needsWho(line.mSay))
					line.mWho = -1;
			}
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const Personality& personality = mMinds[bot].mTraits;
			const int from = line.mFrom;
			const int who = line.mWho;
			const float trust = 1.0f - mind.mSuspicion[from];
			const float faith = trust * (0.45f + personality.mGullible * 0.65f) * getCredibility(from) * (hard ? 1.4f : 1.0f) * ((who >= 0 && who != bot && isAccusation(line.mSay)) ? (1.0f - mind.mMorph * 0.30f) : 1.0f);		// It may not even have been them
			const uint32_t bit = (1u << from);
			// Remembers what's wrong with it, to say so
			const auto expose = [&](Say say, int about, int place)
			{
				mind.mLiar = from;
				mind.mLieSay = say;
				mind.mLieWho = about;
				mind.mLiePlace = place;
				mind.mTurn = std::min(mind.mTurn, 60);
			};

			if (line.mSay == Say::OPINION)
				return;							// They're all of the same opinion
			if (line.mSay == Say::WAWARIO)
			{
				// Somebody agrees with HIM?! And whoever throws him out can't be that bad. But only once
				int count = 0;
				for (const Line& other : mLines)
					count += (other.mFrom == from && other.mSay == Say::WAWARIO && other.mExtra == line.mExtra) ? 1 : 0;
				if (count == 1 && (line.mExtra <= 1 || line.mExtra == WAWARIO_POINT))
					suspect(bot, from, (line.mExtra != 0) ? 0.07f : -0.03f);
				return;
			}
			if ((line.mTo == bot || (who == bot && (line.mSay == Say::STAY || isComeback(line.mSay) || isPressing(line.mSay) || isBetweenTwo(line.mSay) || line.mSay == Say::YOUTOO || line.mSay == Say::CULPRIT || line.mSay == Say::CHASED || line.mSay == Say::DEFENDED))) && !isQuestion(line.mSay) && !isAskingAll(line.mSay) && !(who == bot && isNice(line.mSay)))
			{
				// Does that call for an answer? The longer it takes, the less they care
				static const int CHANCES[] = { 80, 70, 50, 32, 15, 40 };
				const int chance = CHANCES[std::min((int)line.mDepth, 5)] + (mPlayers[from].mIsHuman ? 15 : 0) - ((mPhaseTicks > 45 * TICKS) ? 25 : 0);
				const bool isHabit = (line.mSay == Say::ALWAYS && random(3) != 0);		// There are special answers to that
				if (line.mDepth <= 5 && !isHabit && (int)random(100) < chance && !getComebacks(original).empty())
				{
					mind.mHasComeback = true;
					mind.mComeback = original;
					mind.mTurn = std::min(mind.mTurn, 55);
				}
			}
			if (mSetup.mHasRoles && !mPlayers[from].mIsOut && (line.mSay == Say::ADMIT || line.mSay == Say::HOHO || line.mSay == Say::DUNNO || line.mSay == Say::NOJOB || line.mSay == Say::CORRECT || line.mSay == Say::ALONE) && findOdd(bot) == from)
				mind.mJester[from] = std::min(mind.mJester[from] + 0.10f + 0.20f * (1.0f - personality.mGullible), 1.0f);		// One odd thing after another? That's no accident
			if (isComeback(line.mSay))
			{
				switch (line.mSay)
				{
					case Say::NOBODYSAW:
						if (who != bot && mind.mSeenWork[who])
						{
							suspect(bot, who, -0.10f);			// "I did!"
							suspect(bot, from, 0.04f);
						}
						else if (who != bot)
							suspect(bot, who, 0.04f * faith);
						break;
					case Say::TOOEASY:
					case Say::EXCUSES:
					case Say::WHYPROTECT:
						if (who != bot)
							suspect(bot, who, 0.03f * faith);
						break;
					case Say::THENWHY:
					case Say::APOLOGIZE:
						if (who != bot)
							suspect(bot, who, 0.05f * faith);
						suspect(bot, from, -0.03f * personality.mGullible);
						break;
					case Say::NOVOTE:
						suspect(bot, from, -0.03f * personality.mGullible);
						break;
					case Say::FAIRPOINT:
					case Say::TAKEBACK:
						if (who == bot)
							bond(bot, from, 0.20f);
						else
							suspect(bot, who, -0.05f * faith);
						break;
					case Say::LEAVEALONE:
						if (who == bot)
						{
							bond(bot, from, 0.35f);
							suspect(bot, from, -0.08f);
							mind.mThanks = from;
							mind.mTurn = std::min(mind.mTurn, 80);
						}
						else
							suspect(bot, who, -0.09f * faith);
						break;
					case Say::NICETRY:
						if (who != bot)
							suspect(bot, who, 0.03f * faith);
						break;
					case Say::TURNAROUND:
						if (who != bot && (mind.mHeard[who] & bit) == 0)
							suspect(bot, who, 0.07f * faith);
						break;
					case Say::CALLWITNESS:
					{
						// Have they really been there? And seen the same?
						int about = -1;
						for (const Line& other : mLines)
							about = (other.mFrom == from && other.mWho >= 0 && isAccusation(other.mSay) && other.mWho != who) ? other.mWho : about;
						if (who != bot)
						{
							suspect(bot, from, -0.03f * personality.mGullible);
							break;
						}
						const bool wasThere = (nullptr != findNote(bot, bot, line.mPlace, 60 * TICKS));
						if (about >= 0 && about != bot && !mPlayers[about].mIsOut && ((player.mIsSpy && mPlayers[from].mIsSpy) || (wasThere && nullptr != findNote(bot, about, line.mPlace, 60 * TICKS))))
						{
							mind.mSupports = from;
							mind.mSupportsAgainst = about;
							suspect(bot, about, 0.20f);
							mind.mTurn = std::min(mind.mTurn, 50);
						}
						else if (!wasThere)
						{
							suspect(bot, from, 0.24f);
							expose(Say::NOTWITHME, -1, -1);
						}
						break;
					}
					case Say::ILLUSION:
						if (who == bot)
						{
							bond(bot, from, 0.25f);
							mind.mThanks = from;
							mind.mTurn = std::min(mind.mTurn, 80);
							break;
						}
						if (randomFloat() < 0.25f + faith * 0.5f)
						{
							// That would explain what they've seen. If it's true
							if (((mind.mFooled >> who) & 1) != 0 && !isHunter(bot))
								realize(bot, who, line.mPlace);
							mind.mToldFake |= (1u << who);
							mind.mMorph = std::min(mind.mMorph + 0.15f, 1.0f);
							suspect(bot, who, -0.16f);
						}
						else if (mind.mCertain[who])
							suspect(bot, from, 0.06f);			// "I know what I saw!"
						break;
					case Say::MIXEDUP:
					case Say::WASMORPH:
					case Say::MAYBEMORPH:
						if (who == bot)
						{
							bond(bot, from, 0.20f);
							if (line.mSay != Say::MAYBEMORPH && random(2) == 0)
							{
								mind.mThanks = from;
								mind.mTurn = std::min(mind.mTurn, 80);
							}
						}
						else
							suspect(bot, who, -0.06f * faith);
						break;
					case Say::CONVENIENT:
						if (who != bot)
							suspect(bot, who, 0.03f * faith);
						break;
					case Say::BOLD:
						suspect(bot, from, (personality.mGullible > 0.5f) ? -0.03f : 0.04f);
						break;
					case Say::NOBODYTHERE:
					case Say::NOTREALME:
					case Say::WASNTME:
					case Say::REGRET:
					case Say::SHOWYOU:
						suspect(bot, from, -0.04f * personality.mGullible);
						break;
					case Say::ISAWIT:
					case Say::ROLEDOUBT:
						if (who != bot)
							suspect(bot, who, 0.03f * faith);
						break;
					case Say::THATSME:
						// One of the two must be lying
						if (who != bot)
							suspect(bot, who, 0.11f * faith);
						suspect(bot, from, 0.04f);
						break;
					case Say::GOODIDEA:
					case Say::GLADROLE:
						if (who == bot)
							bond(bot, from, 0.15f);
						break;
					case Say::FOOLEDME:
					case Say::SAMEWAY:
					case Say::STICKWITH:
						suspect(bot, from, -0.04f * personality.mGullible);
						break;
					case Say::OTHERWAY:
						if (who != bot && (mind.mHeard[who] & bit) == 0)
							suspect(bot, who, 0.05f * faith);
						break;
					case Say::HONEST:
						if (mMinds[from].mSorries <= 1)
							suspect(bot, from, -0.05f * personality.mGullible);
						break;
					case Say::WHICHONE:
						if (who != bot && mMinds[who].mSorries > 0)
							suspect(bot, who, 0.04f * faith);
						break;
					case Say::ENOUGH:
						mind.mPatience = std::min(mind.mPatience + 0.04f * trust, 0.30f);
						break;
					default:
						break;
				}
				return;
			}
			if (isAskingAll(line.mSay))
			{
				// Not all of them at once, and only those who want to
				bool answers = (random(3) != 0);
				if (line.mSay == Say::ASK_CAMS)
					answers = hasWatched(bot) ? (random(6) != 0) : (random(9) == 0);
				if (line.mSay == Say::ASK_TWICE)
					answers = (random(3) == 0);
				if (line.mSay == Say::ASK_LAST)
				{
					// Better those who know something
					const std::vector<Note>& notes = mind.mNotes[who];
					answers = (!notes.empty() && notes.back().mTick + 45 * TICKS > mMeetingTick) ? (random(5) != 0) : (random(6) == 0);
				}
				if (answers)
				{
					mind.mAskedAbout = who;
					mind.mAskedAll = line.mSay;
					mind.mTurn = std::min(mind.mTurn, 40 + (int)random(300));
				}
				return;
			}
			if (who == bot)
			{
				if (isQuestion(line.mSay))
				{
					mind.mAskedBy = from;
					mind.mAsked = line.mSay;
					mind.mAskedPlace = line.mPlace;
				}
				else if (line.mSay == Say::WITH)
				{
					// Well? Was that so?
					const bool isTrue = (mind.mSeen[from].mTogether > 4 * TICKS || hasRecentlySeen(bot, from, 9 * TICKS));
					if (isTrue || (player.mIsSpy && mPlayers[from].mIsSpy))
					{
						mind.mConfirms = from;
						suspect(bot, from, hard ? -0.35f : -0.10f);
					}
					else
					{
						suspect(bot, from, 0.42f);
						if (!isHunter(bot) || random(2) == 0)
							expose(Say::NOTWITHME, -1, -1);
					}
					mind.mTurn = std::min(mind.mTurn, 50);
				}
				else if (isPressing(line.mSay) || isBetweenTwo(line.mSay) || line.mSay == Say::YOUTOO || line.mSay == Say::SUSPECT || line.mSay == Say::WITNESS || line.mSay == Say::SAW || line.mSay == Say::HEADING || line.mSay == Say::LIAR || line.mSay == Say::NEAR ||
						 line.mSay == Say::VENTED || line.mSay == Say::TAMPER || line.mSay == Say::STALKS || line.mSay == Say::QUICK || line.mSay == Say::SELFREPORT || line.mSay == Say::AGREE || line.mSay == Say::CHANGED || line.mSay == Say::VOTEFOR || line.mSay == Say::LAZY || line.mSay == Say::ALWAYS ||
						 line.mSay == Say::BET || line.mSay == Say::WATCH || line.mSay == Say::PROOF || line.mSay == Say::CULPRIT || line.mSay == Say::CHASED || line.mSay == Say::DEFENDED || line.mSay == Say::QUIET || line.mSay == Say::ODD || line.mSay == Say::COVERS || line.mSay == Say::FRAMED || isExposing(line.mSay))
				{
					bond(bot, from, isMild(line.mSay) ? -0.15f : -0.45f);
					mind.mAccused = true;
					mind.mAccusedOf = line.mSay;
					if (line.mSay == Say::ALWAYS || line.mSay == Say::SAWYOU)
						mind.mAskedPlace = line.mPlace;
					mind.mAccusedFrom = from;
					mind.mTurn = std::min(mind.mTurn, 60);
					const bool isBig = (line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::PROOF || line.mSay == Say::CULPRIT);
					if (isBig)
						mind.mAccuser = from;
					if (!isHunter(bot))
						suspect(bot, from, isBig ? 0.55f : (line.mSay == Say::SAW || line.mSay == Say::HEADING || line.mSay == Say::QUICK || line.mSay == Say::BEFORE || line.mSay == Say::METHERE) ? 0.04f : 0.14f);		// I know that it wasn't me
				}
				else if (line.mSay == Say::HEAROUT)
				{
					bond(bot, from, 0.20f);
					mind.mAskedBy = from;
					mind.mAsked = Say::ASK;
				}
				else if (line.mSay == Say::SPARED)
				{
					// Were they really alone, and nothing happened?
					if (mind.mSeen[from].mTogether > 5 * TICKS)
						suspect(bot, from, -0.16f);
					else
						suspect(bot, from, 0.08f);
				}
				else if (line.mSay == Say::STAY)
				{
					// Why not? If it isn't somebody they'd rather keep away from
					bond(bot, from, 0.30f);
					if (mind.mSuspicion[from] < 0.5f)
					{
						mind.mFriend = from;
						mind.mStyle = (isHunter(bot) && random(2) == 0) ? mind.mStyle : Style::FRIEND;
						mind.mHasNewStyle = true;
						suspect(bot, from, -0.05f * personality.mGullible);
						mind.mThanks = from;
						mind.mTurn = std::min(mind.mTurn, 60);
					}
				}
				else if (line.mSay == Say::VOUCH || line.mSay == Say::BACK || line.mSay == Say::SEENWORK || line.mSay == Say::DOUBT || line.mSay == Say::WASWITHME || line.mSay == Say::ITRUST || line.mSay == Say::YESYOU || line.mSay == Say::SAWME || line.mSay == Say::CLEARED || line.mSay == Say::WRONGONE || line.mSay == Say::ALLONONE || line.mSay == Say::VOTEME || line.mSay == Say::TOOFAR || line.mSay == Say::FINDER || line.mSay == Say::CONVINCED)
				{
					suspect(bot, from, -0.08f);
					bond(bot, from, 0.40f);
					mind.mThanks = from;
				}
				else if (line.mSay == Say::NOTYOU)
					bond(bot, from, -0.30f);
				return;
			}
			if (isHunter(bot) && who >= 0 && mPlayers[who].mIsSpy)
				return;

			const bool isNew = (who < 0) || (mind.mHeard[who] & bit) == 0;

			// Bad liars give themselves away, and the innocent ones who talk nonsense look just the same. They hear what exactly was wrong
			const auto catchLie = [&](float weight, Say say = Say::NONE, int about = -1, int place = -1)
			{
				suspect(bot, from, hard ? (weight * 1.8f) : weight);
				if (isHunter(from) && !isHunter(bot) && mPlayers[from].mCaughtTick != line.mTick + 1)
				{
					mPlayers[from].mCaughtTick = line.mTick + 1;
					++mPlayers[from].mLiesCaught;
				}
				if (!isHunter(bot) && say != Say::NONE)
					expose(say, about, place);
			};
			if (isClaim(line.mSay) && line.mSay != Say::PASSING && mMinds[from].mClaim >= 0 && mMinds[from].mClaim != line.mPlace)
			{
				// A moment ago, that was another room. Well, who stays in one place all the time? It only matters if one of them is where it happened
				const int before = mMinds[from].mClaim;
				if (nullptr != findNote(bot, from, line.mPlace, 60 * TICKS) && nullptr != findNote(bot, from, before, 60 * TICKS))
					suspect(bot, from, -0.05f);
				else if (isCloseToIt(before) != isCloseToIt(line.mPlace) || mind.mSeenVent[from])
					catchLie(0.22f, Say::BEFORE, -1, before);
				else if (!canHaveWalked(before, line.mPlace, 10 * TICKS))
					suspect(bot, from, 0.05f);
			}
			if ((line.mSay == Say::SAW || line.mSay == Say::HEADING || line.mSay == Say::WITNESS || line.mSay == Say::NEAR || line.mSay == Say::VENTED) && isNew && mind.mSeen[who].mTogether > 9 * TICKS && line.mPlace != player.getRoom())
				catchLie(0.12f, Say::WASWITHME, who);			// But that one was with me!
			if (isClaim(line.mSay) && line.mSay != Say::PASSING && mHabits[from].mAlibis[line.mPlace] >= 1 && mMinds[from].mClaim < 0 && nullptr == findNote(bot, from, line.mPlace, 20 * TICKS))
			{
				// That one again?
				const bool isOften = (mHabits[from].mAlibis[line.mPlace] >= 2);
				if (isOften)
					suspect(bot, from, 0.05f * (float)std::min(mHabits[from].mAlibis[line.mPlace], 4));
				if (random(isOften ? 2 : 4) == 0)
					mind.mBored = from;
			}
			// What they've seen for themselves of the one it's about
			const bool knowsBetter = (who >= 0 && line.mPlace >= 0 && hasRecentlySeen(bot, who, 6 * TICKS) && nullptr == findNote(bot, who, line.mPlace, 45 * TICKS) && !canHaveWalked(mind.mSeen[who].mRoom, line.mPlace, 8 * TICKS));
			const bool wasThere = (line.mPlace >= 0 && nullptr != findNote(bot, bot, line.mPlace, 6 * TICKS));
			if (who >= 0 && !isHunter(bot) && !mind.mCertain[who] && mind.mSuspicion[who] < 0.27f && (line.mSay == Say::SUSPECT || line.mSay == Say::BET || line.mSay == Say::VOTEFOR || line.mSay == Say::AGREE) && random(4) == 0)
			{
				mind.mDoubts = who;
				mind.mTurn = std::min(mind.mTurn, 80);
			}
			if (line.mSay == Say::SUSPECT || line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::NEAR || line.mSay == Say::BET || line.mSay == Say::PROOF)
			{
				uint32_t others = mMinds[from].mAccusedOnes & ~(1u << who);
				int count = 0;
				for (; others != 0; others &= others - 1)
					++count;
				if (count >= 2)
					suspect(bot, from, 0.08f * (float)(count - 1));		// One after another
			}
			if (mind.mWonders == from && !isQuestion(line.mSay))
			{
				// So what's the explanation?
				mind.mWonders = -1;
				if (line.mSay == Say::WORKING || line.mSay == Say::WITH || line.mSay == Say::MYJOB)
				{
					suspect(bot, from, -0.16f * personality.mGullible - 0.05f * trust);
					mind.mConvinced = from;
				}
				else
				{
					if (line.mSay != Say::PASSING)
						mind.mPuzzled = from;
					suspect(bot, from, (line.mSay == Say::PASSING) ? 0.03f : 0.14f);
				}
			}
			if ((original.mSay == Say::CAMKILL || original.mSay == Say::ONCAMS) && hasRecentlySeen(bot, from, 10 * TICKS) && mPlayers[from].mX >= 0.0f)
			{
				// Have they been anywhere near a screen?
				const int seenIn = mind.mSeen[from].mRoom;
				const Lookout& lookout = getLookout();
				if (seenIn != lookout.mCamsRoom && seenIn != lookout.mScopeRoom && !areNeighbors(seenIn, lookout.mCamsRoom) && !areNeighbors(seenIn, lookout.mScopeRoom) && mind.mSeen[from].mTogether > 4 * TICKS)
					catchLie(0.22f, Say::NOTATCAMS, from);
			}
			if (original.mSay == Say::WITHALL)
			{
				if (((line.mCompany >> bot) & 1) != 0)
				{
					// "Yes, we were!" Or not
					if (nullptr != findNote(bot, from, line.mPlace, 15 * TICKS) || (player.mIsSpy && mPlayers[from].mIsSpy))
					{
						suspect(bot, from, -0.12f);
						if (random(3) == 0)
						{
							mind.mConfirms = from;
							mind.mTurn = std::min(mind.mTurn, 80);
						}
					}
					else
						catchLie(0.30f, Say::NOTWITHME);
				}
				else if (mPlayers[bot].getRoom() == line.mPlace && nullptr == findNote(bot, from, line.mPlace, 15 * TICKS))
					catchLie(0.22f, Say::LIAR, from);
				else
					suspect(bot, from, -0.05f * (0.4f + personality.mGullible));		// So many of them can't be wrong
			}
			if (original.mSay == Say::MIDJOB && mPlayers[bot].getRoom() == line.mPlace)
			{
				// "I was in there, too, at the same time!"
				const Note* note = findNote(bot, from, line.mPlace, 4 * TICKS);
				if (nullptr != note)
					suspect(bot, from, note->mWorked ? -0.18f : -0.04f);
				else if (!isAbsorbed(bot))
					catchLie(0.28f, Say::LIAR, from);
			}
			if (original.mSay == Say::LOCKEDIN)
			{
				if (player.mLockedRoom == line.mPlace && wasLockedIn(bot))
				{
					// "Yes, with me!" Or not
					if (nullptr != findNote(bot, from, line.mPlace, 60 * TICKS))
					{
						suspect(bot, from, -0.25f);
						mind.mConfirms = from;
						mind.mTurn = std::min(mind.mTurn, 80);
					}
					else
						catchLie(0.30f, Say::NOTWITHME);
				}
				else if (!wasShut(line.mPlace) && nullptr != findNote(bot, bot, line.mPlace, 40 * TICKS))
					catchLie(0.32f, Say::NOTSHUT, -1, line.mPlace);			// It was open all the time!
				else
					suspect(bot, from, (wasShut(line.mPlace) ? -0.10f : -0.04f) * (0.5f + personality.mGullible));
			}
			// A good reputation helps, and a bad one doesn't
			const float standing = (who >= 0) ? (0.72f + mind.mSuspicion[who] * 0.85f) : 1.0f;
			if (who >= 0 && (line.mSay == Say::PROOF || line.mSay == Say::CULPRIT || line.mSay == Say::BET) && mind.mSuspicion[who] < 0.6f && !(player.mIsSpy && mPlayers[from].mIsSpy) && random(4) == 0)
			{
				mind.mAsksProof = from;
				mind.mTurn = std::min(mind.mTurn, 70);
			}
			switch (line.mSay)
			{
				case Say::CLUEWAY:
				case Say::CLUEVENT:
				case Say::CLUEAGE:
				{
					if (!isHunter(bot) && player.mRole == Role::DETECTIVE)
					{
						catchLie(0.45f, Say::REALDET);
						break;
					}
					for (int k = 0; k < getNumPlayers() && line.mSay != Say::CLUEAGE; ++k)
					{
						if (k == bot || k == from || mPlayers[k].mIsOut)
							continue;
						if (line.mSay == Say::CLUEVENT ? mind.mSeenVent[k] : (nullptr != findNote(bot, k, line.mPlace, 25 * TICKS)))
						{
							suspect(bot, k, 0.13f * faith);
							mind.mPlaceAsked = (line.mSay == Say::CLUEWAY && mind.mPlaceAsked < 0 && random(2) == 0) ? line.mPlace : mind.mPlaceAsked;		// "I saw somebody there!"
							mind.mTurn = std::min(mind.mTurn, 90 + (int)random(120));
						}
					}
					break;
				}
				case Say::CULPRIT:
				case Say::CLEARED:
				{
					// Is that really the detective? Sometimes it just can't be
					if (!isHunter(bot) && player.mRole == Role::DETECTIVE)
					{
						catchLie(0.60f, Say::REALDET);
						break;
					}
					const bool accuses = (line.mSay == Say::CULPRIT);
					const Role before = mMinds[from].mRoleClaim;
					bool fits = true;
					if (before != Role::NONE && before != Role::DETECTIVE)
					{
						catchLie(0.25f, Say::CHANGED);					// A moment ago that was the medic
						fits = false;
					}
					else if (!isAnyoneLocked())
					{
						catchLie(0.32f, Say::NOCLUES);
						fits = false;
					}
					else if (accuses && mMeetingPlace >= 0 && mind.mSeen[who].mTogether > 12 * TICKS)
					{
						catchLie(0.18f, Say::WASWITHME, who);
						fits = false;
					}
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || k == from || mMinds[k].mRoleClaim != Role::DETECTIVE || mPlayers[k].mIsOut || isHunter(bot))
							continue;
						suspect(bot, k, 0.10f);							// Two of them?
						suspect(bot, from, 0.14f);
						fits = false;
					}
					if (isNew)
						suspect(bot, who, accuses ? ((fits ? 0.34f : 0.06f) * faith * standing) : ((fits ? -0.22f : -0.03f) * faith));
					break;
				}
				case Say::CHASED:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (mind.mSeen[who].mTogether > 12 * TICKS)
						catchLie(0.10f, Say::WASWITHME, who);
					else if (isNew)
						suspect(bot, who, ((mind.mChased[who] >= 2 * TICKS) ? 0.26f : 0.13f) * faith * standing);		// After them, too?
					break;
				case Say::JESTERISH:
				case Say::JESTERTRAP:
					// That's a thought. But it helps a real spy as well
					if (who != bot && !mind.mCertain[who])
					{
						mind.mJester[who] = std::min(mind.mJester[who] + 0.30f * faith, 1.0f);
						suspect(bot, who, -0.05f * faith);
					}
					break;
				case Say::VOTEDARE:
					// Who would say that? A Jester. Or a spy who wants them to think so
					if (mSetup.mHasRoles)
						mind.mJester[from] = std::min(mind.mJester[from] + 0.12f + 0.16f * personality.mGullible, 1.0f);
					suspect(bot, from, 0.05f);
					break;
				case Say::WRONGONE:
				case Say::ALLONONE:
				case Say::VOTEME:
					// Brave. But why are they so sure?
					if (mind.mCertain[who] || mind.mSuspicion[who] > 0.65f)
						suspect(bot, from, isHunter(bot) ? 0.0f : 0.07f);
					else
						suspect(bot, who, ((line.mSay == Say::VOTEME) ? -0.17f : -0.10f) * faith);
					break;
				case Say::OLDONE:
				{
					const Capsule* reported = getReported();
					float relief = 0.03f;
					if (nullptr != reported && reported->mIsOld)
					{
						suspect(bot, from, -0.04f);
						relief = 0.12f;
					}
					else if (nullptr != reported && !mind.mNotes[reported->mWho].empty())
					{
						// "But I've just seen them!"
						suspect(bot, from, 0.16f);
						relief = 0.0f;
						if (!isHunter(bot))
						{
							mind.mAskedAbout = reported->mWho;
							mind.mAskedAll = Say::ASK_LAST;
							mind.mTurn = std::min(mind.mTurn, 60);
						}
					}
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						// Then it doesn't matter who's been around there
						bool isMeant = false;
						for (const Line& other : mLines)
							isMeant = isMeant || (other.mWho == k && (other.mSay == Say::NEAR || other.mSay == Say::SAW || other.mSay == Say::HEADING || other.mSay == Say::JUSTBEFORE));
						if (isMeant && k != bot && !mPlayers[k].mIsOut)
							suspect(bot, k, -relief);
					}
					break;
				}
				case Say::REALDET:
					suspect(bot, who, 0.26f * faith);
					break;
				case Say::NOCLUES:
					if (isAnyoneLocked())
						catchLie(0.08f);
					else
						suspect(bot, who, 0.12f * trust);
					break;
				case Say::CORRECT:
				case Say::EARLIER:
				{
					// Could that be? Once, it's all right. And if they've seen it themselves, it's fine
					const bool isRecent = (mind.mSeen[from].mTick != 0 && mMeetingTick - std::min(mind.mSeen[from].mTick, mMeetingTick) < 6 * TICKS);
					if (mMinds[from].mSorries > 0)
						suspect(bot, from, 0.10f);
					else if (nullptr != findNote(bot, from, line.mPlace, 20 * TICKS))
					{
						suspect(bot, from, -0.20f);
						mind.mConvinced = (random(3) == 0) ? from : mind.mConvinced;
					}
					else if (isRecent && !canHaveWalked(mind.mSeen[from].mRoom, line.mPlace, 6 * TICKS))
						catchLie(0.20f, Say::WHICHONE);
					else
						suspect(bot, from, -0.10f * personality.mGullible);
					if (line.mSay == Say::EARLIER && line.mExtra >= 0 && nullptr != findNote(bot, from, line.mExtra, 60 * TICKS))
						suspect(bot, from, -0.08f);						// Yes, they were there, too
					break;
				}
				case Say::LAZY:
					if (mind.mSeenWork[who])
						suspect(bot, from, 0.05f);			// "I have!"
					else if (isNew)
						suspect(bot, who, 0.06f * faith);
					break;
				case Say::ALWAYS:
					if (mHabits[who].mAlibis[line.mPlace] >= 2)
						suspect(bot, who, 0.08f * faith);
					else
						catchLie(0.08f);
					break;
				case Say::TAMPER:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, 0.32f * faith * standing);
					break;
				case Say::WHERE:
				case Say::ALONE:
				case Say::WORKING:
				case Say::WITH:
				{
					const Note* seen = findNote(bot, from, line.mPlace, 20 * TICKS);
					if (line.mSay == Say::WORKING)
					{
						if (nullptr != seen && seen->mWorked)
							suspect(bot, from, -0.10f);
					}
					else if (line.mSay == Say::ALONE)
						suspect(bot, from, (wasThere && nullptr != seen) ? 0.08f : 0.03f);		// Nobody to confirm it
					else if (line.mSay == Say::WITH)
					{
						if (knowsBetter)
							catchLie(0.18f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);		// That one was somewhere else
						else
							suspect(bot, from, -0.05f * faith);
					}
					if (mind.mCertain[from] && !isHunter(bot) && mind.mLiar < 0 && line.mPlace != mMeetingPlace && mMeetingPlace >= 0)
					{
						// Nobody talks themselves out of it in front of someone who was there
						const int room = mind.mSeen[from].mRoom;
						if (mind.mSeen[from].mTick != 0 && room != line.mPlace)
							expose(Say::SAWYOU, -1, room);
						else
							expose(Say::LIAR, -1, -1);
					}
					// Does that fit with what they've seen?
					const Sighting& sighting = mind.mSeen[from];
					const uint32_t since = mMeetingTick - std::min(sighting.mTick, mMeetingTick);
					if (sighting.mTick != 0 && since < 9 * TICKS)
					{
						if (nullptr != findNote(bot, from, line.mPlace, 60 * TICKS))
							suspect(bot, from, -0.10f);			// That's in the notes
						else if (sighting.mRoom != line.mPlace && !isCloseToIt(sighting.mRoom) && !mind.mSeenVent[from])
							suspect(bot, from, canHaveWalked(sighting.mRoom, line.mPlace, since + 8 * TICKS) ? 0.0f : 0.05f);		// They've been somewhere else before or after that. So what?
						else if (!areNeighbors(sighting.mRoom, line.mPlace))
						{
							// They were close to it, and don't say so. Or they've come out of a vent
							suspect(bot, from, 0.32f);
							if (!isHunter(bot))
							{
								expose((random(2) == 0) ? Say::EXHIBIT : Say::SAWYOU, -1, sighting.mRoom);
							}
						}
					}
					else if (line.mPlace == player.getRoom() && mMeetingPlace != line.mPlace)
					{
						suspect(bot, from, 0.07f);					// I was there, and nobody else. But maybe before that?
						if (!isHunter(bot) && !isAbsorbed(bot) && nullptr == findNote(bot, from, line.mPlace, 60 * TICKS) && !knowsTheSpy(bot) && isCloseToIt(line.mPlace))
							expose(Say::NOTINTHERE, -1, line.mPlace);
					}
					if (line.mPlace == mMeetingPlace && from != mCaller)
						suspect(bot, from, 0.10f);
					break;
				}
				case Say::PASSING:
				case Say::ADMIT:
					suspect(bot, from, (line.mSay == Say::ADMIT ? -0.05f : -0.03f) * personality.mGullible);		// At least they don't deny it
					break;
				case Say::NOBODY:
					if (wasThere)
						catchLie(0.14f, Say::METHERE, -1, line.mPlace);			// "And what about me?"
					break;
				case Say::SAWNOBODY:
					if (hasRecentlySeen(bot, from, 5 * TICKS) && mind.mSeen[from].mTogether > 4 * TICKS)
						catchLie(0.10f, Say::METHERE, -1, player.getRoom());			// They were together
					break;
				case Say::DUNNO:
					suspect(bot, from, 0.07f);
					break;
				case Say::FEELING:
					suspect(bot, from, 0.03f);
					break;
				case Say::SORRY:
					suspect(bot, from, (mMinds[from].mSorries == 0) ? (-0.12f * personality.mGullible) : 0.10f);
					break;
				case Say::SEENWORK:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, -0.14f * faith);
					break;
				case Say::TWICE:
					if (who != bot && isNew)
						suspect(bot, who, -0.08f * faith);
					break;
				case Say::NEAR:
					if (knowsBetter)
						catchLie(0.16f);
					else if (isNew)
						suspect(bot, who, 0.20f * faith);
					break;
				case Say::STOODBY:
				case Say::NOREPORT:
				case Say::WALKEDOFF:
				case Say::WHATDOING:
				case Say::ONLYYOU:
				case Say::INROOM:
				case Say::FRESH:
				{
					// The more often it's the same one who says it, the less it counts
					int count = 0;
					for (const Line& other : mLines)
						count += (other.mFrom == from && other.mWho == who && isPressing(other.mSay)) ? 1 : 0;
					const bool seesIt = (mMeetingPlace >= 0 && nullptr != findNote(bot, who, mMeetingPlace, 25 * TICKS));
					const Capsule* reported = getReported();
					if (mMeetingPlace < 0 || (who == mCaller && (line.mSay == Say::NOREPORT || line.mSay == Say::WALKEDOFF)))
						catchLie(0.10f);			// There's no capsule. Or they DID report it
					else if (!seesIt && hasRecentlySeen(bot, who, 6 * TICKS) && !areNeighbors(mind.mSeen[who].mRoom, mMeetingPlace) && mind.mSeen[who].mRoom != mMeetingPlace)
						catchLie(0.15f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (line.mSay == Say::FRESH && nullptr != reported && reported->mIsOld)
						catchLie(0.08f);
					else
					{
						const float weight = (line.mSay == Say::STOODBY) ? 0.15f : (line.mSay == Say::FRESH) ? 0.14f : (line.mSay == Say::ONLYYOU) ? 0.13f : (line.mSay == Say::WHATDOING) ? 0.06f : 0.11f;
						suspect(bot, who, weight * (seesIt ? 1.6f : 1.0f) * faith * standing / (float)std::max(count, 1));
					}
					break;
				}
				case Say::FASTONE:
				case Say::LASTWITH:
				case Say::INTHEDARK:
				case Say::NOHELP:
				case Say::LEFTUS:
				case Say::ONLYLEFT:
				{
					int count = 0;
					for (const Line& other : mLines)
						count += (other.mFrom == from && other.mWho == who && isPressing(other.mSay)) ? 1 : 0;
					const int room = (mind.mSeen[who].mTick != 0) ? mind.mSeen[who].mRoom : -1;
					const bool wasElsewhere = (mMeetingPlace >= 0 && hasRecentlySeen(bot, who, 8 * TICKS) && room != mMeetingPlace && !areNeighbors(room, mMeetingPlace));
					float weight = 0.07f;
					bool fits = true;
					switch (line.mSay)
					{
						case Say::FASTONE:		fits = wasFast() && !wasElsewhere;  weight = 0.11f;  break;
						case Say::INTHEDARK:	fits = wasDark() && !wasElsewhere;  weight = 0.09f;  break;
						case Say::NOHELP:		fits = wasBroken() && nullptr == findNote(bot, who, mBrokenRoom, 40 * TICKS);  weight = 0.08f;  break;
						case Say::ONLYLEFT:		fits = !wasElsewhere;  weight = 0.10f;  break;
						case Say::LASTWITH:
						{
							// Or has somebody else been with them after that?
							const std::vector<Note>& notes = mind.mNotes[std::max((int)line.mExtra, 0)];
							if (!notes.empty() && notes.back().mTick + 30 * TICKS > mMeetingTick)
								fits = (nullptr != findNote(bot, who, notes.back().mRoom, 40 * TICKS));
							weight = 0.14f;
							break;
						}
						default:	break;
					}
					if (fits)
						suspect(bot, who, weight * faith * standing / (float)std::max(count, 1));
					else
						catchLie(0.09f);
					break;
				}
				case Say::WEREFINE:
				case Say::TOOLATE:
					suspect(bot, from, -0.05f * (0.4f + personality.mGullible));
					break;
				case Say::BLURRY:
					suspect(bot, from, -0.08f * (0.2f + personality.mGullible));
					break;
				case Say::ABOUTTO:
				case Say::FORHELP:
				case Say::DIDNTSEE:
				{
					// They can't have seen it, and not seen it
					const bool hasSeen = hasBeenSaid(Say::ABOUTTO, from) || hasBeenSaid(Say::FORHELP, from);
					if (hasSeen && hasBeenSaid(Say::DIDNTSEE, from))
						catchLie(0.16f, Say::LIAR, from);
					else
						suspect(bot, from, -0.05f * (0.4f + personality.mGullible));
					break;
				}
				case Say::YOUTOO:
					if (mMeetingPlace >= 0 && (who == mCaller || nullptr != findNote(bot, who, mMeetingPlace, 25 * TICKS)))
						suspect(bot, who, 0.08f * faith);
					else
						suspect(bot, who, 0.03f * faith);
					break;
				case Say::THROUGHVENT:
					if (mMeetingPlace >= 0 && hasVent(mMeetingPlace))
						suspect(bot, from, -0.07f * (0.4f + personality.mGullible));
					else
						catchLie(0.10f);			// Which vent?
					break;
				case Say::BADSHERIFF:
				{
					if (std::count_if(mLines.begin(), mLines.end(), [](const Line& other) { return other.mSay == Say::BADSHERIFF; }) > 1)
						break;
					const Capsule* reported = getReported();
					if (player.mRole == Role::SHERIFF || !couldBeSheriff() || reported->mWho != who)
					{
						catchLie(0.10f);			// "But I'm the Sheriff!" Or somebody else is
						break;
					}
					// Then maybe nobody has to go
					const float relief = ((mMinds[who].mRoleClaim == Role::SHERIFF) ? 0.20f : 0.09f) * faith;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						const bool isMeant = std::any_of(mLines.begin(), mLines.end(), [k](const Line& other) { return other.mWho == k && isAccusation(other.mSay); });
						if (isMeant && k != bot && !mPlayers[k].mIsOut && !mind.mCertain[k])
							suspect(bot, k, -relief);
					}
					break;
				}
				case Say::NOSHERIFF:
					for (const Line& other : mLines)
					{
						if (other.mSay == Say::BADSHERIFF && other.mFrom != bot && other.mFrom != from)
							suspect(bot, other.mFrom, 0.04f * faith);
					}
					break;
				case Say::ONEOFTWO:
				case Say::BOTHSPIES:
					for (const int k : { (int)line.mWho, (int)line.mExtra })
					{
						if (k >= 0 && k != bot && !mind.mCertain[k])
							suspect(bot, k, 0.05f * faith * standing);
					}
					if (line.mExtra == bot)
						suspect(bot, from, isHunter(bot) ? 0.0f : 0.08f);
					break;
				case Say::REVENGE:
					suspect(bot, who, 0.06f * faith);
					if (line.mExtra >= 0 && line.mExtra != bot && !mind.mCertain[line.mExtra])
						suspect(bot, line.mExtra, -0.05f * faith);
					break;
				case Say::STIRUP:
					suspect(bot, from, 0.02f);
					break;
				case Say::STALKS:
					if (isNew)
						suspect(bot, who, 0.07f * faith);
					break;
				case Say::QUICK:
					if (who != mCaller || mMeetingPlace < 0)
						catchLie(0.10f);			// That was somebody else
					else if (isNew)
						suspect(bot, who, 0.10f * faith);
					break;
				case Say::SELFREPORT:
					if (who != mCaller || mMeetingPlace < 0)
						catchLie(0.10f);
					else if (mind.mSeen[who].mTogether > 6 * TICKS)
						suspect(bot, from, 0.05f);			// Was with them all the time
					else if (isNew)
						suspect(bot, who, 0.13f * faith);
					break;
				case Say::NOTSELF:
					if (from == mCaller && mMeetingPlace >= 0)
						suspect(bot, from, (personality.mGullible > 0.5f) ? -0.07f : -0.02f);
					break;
				case Say::FINDER:
					if (who == mCaller && mMeetingPlace >= 0)
						suspect(bot, who, -0.06f * trust);
					break;
				case Say::AGREE:
					if (isNew)
						suspect(bot, who, 0.04f * faith);
					break;
				case Say::CHANGED:
					if (hasChangedStory(who))
						suspect(bot, who, 0.10f * trust);
					else
						catchLie(0.08f);
					break;
				case Say::VOTEFOR:
					suspect(bot, who, ((mind.mSuspicion[who] > 0.45f) ? 0.04f : 0.01f) * faith);
					break;
				case Say::HEADING:
					if (isNew && line.mPlace == mMeetingPlace)
						suspect(bot, who, 0.17f * faith);
					break;
				case Say::SAW:
					if (isNew && line.mPlace == mMeetingPlace)
						suspect(bot, who, 0.20f * faith);
					else if (isNew && isCloseToIt(line.mPlace))
						suspect(bot, who, 0.07f * faith);
					else if (isNew)
						suspect(bot, who, -0.05f * faith);
					break;
				case Say::SUSPECT:
					if (isNew)
					{
						const bool wasWithMe = (mind.mSeen[who].mTogether > 9 * TICKS);
						suspect(bot, who, wasWithMe ? 0.01f : 0.09f * faith);
						if (wasWithMe)
							suspect(bot, from, 0.10f);
					}
					break;
				case Say::DETAILSAW:
				case Say::DETAILVENT:
				{
					// That's exact enough to be checked
					const uint32_t then = mMeetingTick - std::min((uint32_t)std::max((int)line.mExtra, 0) * TICKS, mMeetingTick);
					const auto getRoomThen = [&](int about)
					{
						const Note* best = nullptr;
						for (const Note& note : mind.mNotes[about])
							best = (note.mTick < then + 6 * TICKS && note.mTick + 6 * TICKS > then) ? &note : best;
						return (nullptr != best) ? (int)best->mRoom : -1;
					};
					const int seen = getRoomThen(who);
					if (who == bot)
						break;
					if (line.mSay == Say::DETAILVENT && !hasVent(line.mPlace))
						catchLie(0.45f, Say::NOVENT, -1, line.mPlace);
					else if (seen == line.mPlace)
					{
						// "I've seen that, too!"
						const bool matters = (line.mSay == Say::DETAILVENT || isCloseToIt(line.mPlace));
						suspect(bot, who, matters ? 0.20f : 0.02f);
						if (matters && (!isHunter(bot) || mPlayers[from].mIsSpy))
						{
							mind.mSupports = from;
							mind.mSupportsAgainst = who;
							mind.mTurn = std::min(mind.mTurn, 70);
						}
					}
					else if (getRoomThen(bot) == line.mPlace && player.getRoom() == line.mPlace)
						catchLie(0.24f, Say::LIAR, from);					// But I was there!
					else if (seen >= 0 && line.mSay == Say::DETAILSAW && !areNeighbors(seen, line.mPlace))
						catchLie(0.30f, Say::NOTTHERE, who, seen);
					else if (hasBeenSaid(line.mSay, from))
					{
						int count = 0;
						for (const Line& other : mLines)
							count += (other.mFrom == from && other.mWho == who && (other.mSay == Say::DETAILSAW || other.mSay == Say::DETAILVENT)) ? 1 : 0;
						suspect(bot, who, ((count <= 2 && (line.mSay == Say::DETAILVENT || isCloseToIt(line.mPlace))) ? 0.10f : 0.02f) * faith * standing);
					}
					break;
				}
				case Say::VENTED:
					if (!hasVent(line.mPlace))
					{
						catchLie(0.45f, Say::NOVENT, -1, line.mPlace);			// There's none in that room!
						break;
					}
					// But they can be anywhere in no time with those, so it doesn't matter where else they've been seen
					// fall through
				case Say::WITNESS:
					if (isNew)
					{
						const bool wasWithMe = (mind.mSeen[who].mTogether > 9 * TICKS);
						// Does it fit? And if several have seen it, there's hardly any doubt left
						const Sighting& accuser = mind.mSeen[from];
						const Sighting& accused = mind.mSeen[who];
						const uint32_t recent = 10 * TICKS;
						float weight = 0.52f * standing;
						if (mMeetingPlace >= 0 && accused.mTick != 0 && accused.mTick + recent > mMeetingTick)
							weight *= areNeighbors(accused.mRoom, mMeetingPlace) ? 1.35f : 0.55f;
						if (mMeetingPlace >= 0 && accuser.mTick != 0 && accuser.mTick + recent > mMeetingTick && !areNeighbors(accuser.mRoom, mMeetingPlace))
							weight *= 0.6f;
						if (++mind.mWitnesses[who] >= 2)
							weight += 0.40f;
						suspect(bot, who, wasWithMe ? 0.08f : weight * faith);
						if (wasWithMe)
							suspect(bot, from, 0.35f);
					}
					break;
				case Say::BACK:
					// For the witness, and against the one they've accused
					if (isNew)
					{
						suspect(bot, who, -0.25f * faith);
						for (const Line& earlier : mLines)
						{
							if (earlier.mSay == Say::TAMPER && earlier.mFrom == who && earlier.mWho >= 0 && earlier.mWho != bot && !(player.mIsSpy && mPlayers[earlier.mWho].mIsSpy))
								suspect(bot, earlier.mWho, 0.32f * faith);
							if ((earlier.mSay != Say::WITNESS && earlier.mSay != Say::VENTED) || earlier.mFrom != who || earlier.mWho < 0 || earlier.mWho == bot || (player.mIsSpy && mPlayers[earlier.mWho].mIsSpy))
								continue;
							++mind.mWitnesses[earlier.mWho];
							suspect(bot, earlier.mWho, 0.75f * faith);
						}
					}
					break;
				case Say::LIAR:
				case Say::NOTWITHME:
				case Say::SAWYOU:
				case Say::NOVENT:
					suspect(bot, who, 0.10f * faith);
					break;
				case Say::BEFORE:
				case Say::CONFESS:
					// Well, that's one of them. But the other one?
					suspect(bot, from, isTakenForJester(from) ? 0.10f : 0.45f);
					if (who != bot && who >= 0)
						suspect(bot, who, 0.06f * (0.5f + personality.mGullible));
					break;
				case Say::SHORTCUT:
				case Say::CORNER:
				case Say::JUSTMISSED:
				case Say::BARMOVED:
				case Say::JOBSDONE:
				case Say::DUMBSPY:
					// A bit of sense, but no proof
					if (!isHunter(bot))
						suspect(bot, from, (mind.mSeenWork[from] ? -0.06f : -0.03f) * (0.4f + personality.mGullible));
					break;
				case Say::LASTSPY:
					if (who != bot && who >= 0)
						suspect(bot, who, 0.02f);
					break;
				case Say::VENTJUMP:
				{
					// Is there one at all, and is it that fast?
					int before = -1;
					int after = -1;
					bool isFast = false;
					if (who == bot || !isNew)
						break;
					if (!haveTunnel(original.mExtra, line.mPlace))
						catchLie(0.35f, Say::NOVENT, -1, line.mPlace);
					else if (findVentTrip(from, who, before, after, isFast) && isFast)
						suspect(bot, who, ((mMinds[who].mRoleClaim == Role::ENGINEER) ? 0.06f : 0.42f) * faith * standing);
					else
						suspect(bot, who, 0.07f * faith * standing);
					break;
				}
				case Say::NOTINTHERE:
				{
					// Do those who were there say the same?
					if (who == bot)
						break;
					if (nullptr != findNote(bot, who, line.mPlace, 60 * TICKS))
						catchLie(0.26f, Say::LIAR, from);			// But they WERE there!
					else if (original.mExtra == bot && nullptr != findNote(bot, bot, line.mPlace, 40 * TICKS))
					{
						suspect(bot, who, 0.14f);
						mind.mSupports = from;						// "It's true!"
						mind.mSupportsAgainst = who;
						mind.mTurn = std::min(mind.mTurn, 60);
					}
					else if (original.mExtra == bot && !isHunter(bot))
						catchLie(0.24f, Say::LIAR, from);			// I wasn't even there
					else if (isNew)
						suspect(bot, who, ((original.mExtra >= 0) ? 0.14f : 0.08f) * faith * standing);
					break;
				}
				case Say::METHERE:
					suspect(bot, who, 0.05f * faith);
					break;
				case Say::JUSTBEFORE:
				case Say::TRACKED:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, ((line.mPlace == mMeetingPlace) ? 0.24f : isCloseToIt(line.mPlace) ? 0.09f : -0.05f) * faith);
					break;
				case Say::WASWITHME:
					if (isNew)
						suspect(bot, who, -0.13f * faith);
					break;
				case Say::ITRUST:
					if (isNew)
						suspect(bot, who, -0.05f * faith);
					break;
				case Say::LOGGED:
				{
					// Anybody can check that
					int seconds = 0;
					if (getLogged(from, seconds) < 0)
					{
						if (random(5) != 0)
							catchLie(0.50f, Say::NOLOG, from);
						break;
					}
					if (isNew || !hasBeenSaid(Say::LOGGED, from))
						suspect(bot, from, (line.mPlace != mMeetingPlace && !canHaveWalked(line.mPlace, mMeetingPlace, (uint32_t)(seconds * TICKS))) ? -0.16f : -0.05f);
					break;
				}
				case Say::MYJOB:
				{
					const Note* seen = findNote(bot, from, line.mPlace, 90 * TICKS);
					suspect(bot, from, (nullptr != seen && seen->mWorked) ? -0.08f : -0.01f);
					break;
				}
				case Say::NOJOB:
					suspect(bot, from, 0.03f);
					break;
				case Say::SAWME:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew && line.mPlace != mMeetingPlace)
						suspect(bot, who, -0.10f * faith);
					break;
				case Say::LASTSEEN:
					// Whoever's seen them right there must have been close
					if (line.mPlace == mMeetingPlace && from != mCaller)
						suspect(bot, from, 0.02f);
					break;
				case Say::MYROLE:
				{
					const Role role = (Role)line.mExtra;
					if (!isHunter(bot) && player.mRole == role)
					{
						catchLie(0.60f, Say::THATSME);		// "But that's ME!"
						break;
					}
					if (original.mSay == Say::CLAIM && ((isHunter(bot) && mind.mRoleClaim == role && !(player.mIsSpy && mPlayers[from].mIsSpy)) || random(4) == 0))
					{
						mind.mAskedAbout = from;
						mind.mAskedAll = Say::CLAIM;
						mind.mTurn = std::min(mind.mTurn, 60 + (int)random(200));
					}
					bool isTaken = false;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						// Two of them can't be right
						if (k == bot || k == from || mMinds[k].mRoleClaim != role || mPlayers[k].mIsOut || isHunter(bot))
							continue;
						isTaken = true;
						suspect(bot, k, 0.10f);
						suspect(bot, from, 0.18f);
					}
					if (!isTaken)
						suspect(bot, from, -0.05f * personality.mGullible);
					break;
				}
				case Say::HOHO:
					suspect(bot, from, 0.06f);				// ...wait
					break;
				case Say::VOUCH:
					if (isNew)
						suspect(bot, who, ((original.mSay == Say::HARDCLEAR) ? -0.20f : -0.13f) * faith);
					if (original.mSay == Say::HARDCLEAR && mind.mCertain[who] && !isHunter(bot))
						suspect(bot, from, 0.12f);				// "Them? CLEAR?"
					break;
				case Say::ARRESTED:
				{
					bool fits = (player.mRole != Role::SHERIFF || isHunter(bot)) && (mMinds[from].mRoleClaim == Role::NONE || mMinds[from].mRoleClaim == Role::SHERIFF);
					for (int k = 0; k < getNumPlayers(); ++k)
						fits = fits && (k == from || mPlayers[k].mIsOut || mMinds[k].mRoleClaim != Role::SHERIFF);
					if (!fits)
					{
						catchLie(0.36f);					// There's only one of those
						break;
					}
					suspect(bot, from, -0.28f * (0.4f + personality.mGullible));
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						// Then it doesn't matter who's been around there
						bool isMeant = false;
						for (const Line& other : mLines)
							isMeant = isMeant || (other.mWho == k && (other.mSay == Say::NEAR || other.mSay == Say::SAW || other.mSay == Say::HEADING || other.mSay == Say::JUSTBEFORE));
						if (isMeant && k != bot && k != from && !mPlayers[k].mIsOut)
							suspect(bot, k, -0.08f);
					}
					break;
				}
				case Say::MARINATE:
				case Say::NERVOUS:
					if (isNew && who != bot)
						suspect(bot, who, 0.05f * faith);
					break;
				case Say::FAKEWORK:
				{
					// They've seen them work, too. But has the bar moved?
					if (who == bot)
						break;
					if (mind.mSeenWork[who] && !isHunter(who))
						catchLie(0.10f);
					else if (isNew)
						suspect(bot, who, 0.13f * faith * standing);
					break;
				}
				case Say::THIRDSPY:
					if (who != bot)
						suspect(bot, who, -0.03f * faith);		// Not a spy, only wrong all the time
					break;
				case Say::DONTSKIP:
					mind.mPatience = std::max(mind.mPatience - 0.10f * trust, -0.06f);
					break;
				case Say::SKIP:
				{
					// Is there really not enough to go on? Then that's sensible, especially for the careful ones
					float highest = 0.0f;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && k != from && !mPlayers[k].mIsOut && !(player.mIsSpy && mPlayers[k].mIsSpy))
							highest = std::max(highest, mind.mSuspicion[k]);
					}
					if (highest < 0.58f)
						mind.mPatience = std::min(mind.mPatience + (1.35f - personality.mBold) * 0.14f * trust, 0.30f);
					else if (highest > 0.80f && !isHunter(bot))
						suspect(bot, from, 0.08f);				// "Skip? NOW?"
					break;
				}
				case Say::DENY:
					suspect(bot, from, -0.03f * personality.mGullible);
					break;
				case Say::ASK_PLACE:
				{
					int somebody = -1;
					if (nullptr != findSomebody(bot, line.mPlace, somebody))
					{
						mind.mPlaceAsked = line.mPlace;
						mind.mTurn = std::min(mind.mTurn, 40);
					}
					break;
				}
				case Say::ASK_ALL:
					if (mind.mClaim < 0)
						mind.mTurn = std::min(mind.mTurn, 60 + (int)random(240));
					break;
				case Say::TRUSTME:
				case Say::ROBOTNIK:
				case Say::JOKE:
				{
					// Fine once, and then it gets a bit suspicious
					int count = 0;
					for (const Line& earlier : mLines)
						count += (earlier.mSay == line.mSay && earlier.mFrom == from) ? 1 : 0;
					suspect(bot, from, (count <= 1) ? -0.04f * personality.mGullible : 0.05f);
					break;
				}
				case Say::BET:
					if (isNew)
						suspect(bot, who, 0.17f * faith);
					break;
				case Say::PROOF:
					// Those who have already said what they've seen are believed even more
					suspect(bot, who, (isNew ? 0.30f : 0.16f) * faith * standing);
					break;
				case Say::DOUBT:
					suspect(bot, who, -0.08f * faith);
					break;
				case Say::STAY:
					break;
				case Say::PAIRS:
					if (random(2) == 0 && trust > 0.4f)
					{
						mind.mStyle = Style::FRIEND;
						mind.mHasNewStyle = true;
					}
					break;
				case Say::WATCH:
					if (isNew)
						suspect(bot, who, 0.05f * faith);
					if (random(2) == 0 && mind.mSuspicion[who] > 0.35f)
					{
						mind.mStyle = Style::WATCHER;
						mind.mHasNewStyle = true;
					}
					break;
				case Say::MISLED:
					if (who != mMisleader)
						catchLie(0.10f);			// It wasn't their idea at all
					else if (isNew)
						suspect(bot, who, 0.05f * faith);
					break;
				case Say::DARK:
					if (wasRecent(mDarkTick))
						suspect(bot, from, -0.05f * personality.mGullible);
					else
						catchLie(0.12f);				// In broad daylight?
					break;
				case Say::REPAIR:
				{
					if (!wasRecent(mBrokenTick))
						catchLie(0.16f);				// Nothing was broken!
					else
						suspect(bot, from, (nullptr != findNote(bot, from, mBrokenRoom, 25 * TICKS)) ? -0.12f : -0.04f * personality.mGullible);
					break;
				}
				case Say::HABITJOB:
				{
					// Is there anything to do at all?
					bool hasStation = false;
					for (const Station& station : getMap().mStations)
						hasStation = hasStation || (station.mRoom == line.mPlace);
					if (!hasStation)
						catchLie(0.12f);
					else
						suspect(bot, from, mind.mSeenWork[from] ? -0.12f : -0.05f * personality.mGullible);
					break;
				}
				case Say::NOTSHUT:
					if (who == bot)
						break;
					if (wasShut(line.mPlace) && nullptr != findNote(bot, bot, line.mPlace, 60 * TICKS))
						catchLie(0.24f, Say::LIAR, from);					// They were!
					else if (isNew)
						suspect(bot, who, 0.14f * faith * standing);
					break;
				case Say::HABITWAY:
					suspect(bot, from, -0.05f * personality.mGullible);
					break;
				case Say::HABITYOU:
					suspect(bot, who, 0.03f * faith);
					break;
				case Say::HABITLIKE:
				case Say::LOST:
				case Say::COINCIDENCE:
				case Say::FLED:
					suspect(bot, from, (personality.mGullible > 0.5f) ? -0.03f : 0.03f);
					if (mind.mSuspicion[from] > 0.3f && random(6) == 0)
						mind.mPuzzled = from;
					break;
				case Say::CHECKME:
					suspect(bot, from, -0.05f * personality.mGullible);
					if (random(3) == 0 && !isHunter(bot))
					{
						mind.mFriend = from;
						mind.mStyle = Style::FRIEND;
						mind.mHasNewStyle = true;
					}
					break;
				case Say::SPARED:
					suspect(bot, from, -0.03f * personality.mGullible);
					break;
				case Say::FRAMED:
					if ((mMinds[who].mAccusedOnes & bit) != 0)
					{
						suspect(bot, who, 0.07f * faith);
						suspect(bot, from, -0.04f * personality.mGullible);
					}
					else
						catchLie(0.08f);				// That one hasn't said anything like that
					break;
				case Say::TOOFAR:
					if (mMeetingPlace >= 0 && hasRecentlySeen(bot, who, 6 * TICKS) && areNeighbors(mind.mSeen[who].mRoom, mMeetingPlace))
						catchLie(0.12f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, -0.12f * faith);
					break;
				case Say::CONVINCED:
					suspect(bot, who, -0.04f * faith);
					break;
				case Say::ODD:
					suspect(bot, who, 0.04f * faith);
					break;
				case Say::QUIET:
					if (std::any_of(mLines.begin(), mLines.end(), [who](const Line& earlier) { return earlier.mFrom == who; }))
						catchLie(0.06f);				// But they have
					else
						suspect(bot, who, 0.06f * faith);
					break;
				case Say::DEFENDED:
					// Everybody was there. It counts less once it has been said
					if (line.mExtra >= 0 && (mPlayers[bot].mIsSpy || std::count_if(mLines.begin(), mLines.end(), [who](const Line& earlier) { return earlier.mSay == Say::DEFENDED && earlier.mWho == who; }) <= 1))
						suspect(bot, who, 0.09f * faith);
					break;
				case Say::COVERS:
				{
					bool does = false;
					for (const Line& earlier : mLines)
						does = does || (earlier.mFrom == who && (earlier.mSay == Say::VOUCH || earlier.mSay == Say::HARDCLEAR || earlier.mSay == Say::ITRUST || earlier.mSay == Say::DOUBT || earlier.mSay == Say::WASWITHME || earlier.mSay == Say::TOOFAR || earlier.mSay == Say::FINDER || earlier.mSay == Say::BACK));
					if (does)
						suspect(bot, who, 0.08f * faith);
					else
						catchLie(0.06f);
					break;
				}
				case Say::HEAROUT:
					mind.mPatience = std::min(mind.mPatience + 0.04f * trust, 0.30f);
					break;
				case Say::MEETAT:
					if (trust > 0.5f && random(2) == 0)
						mind.mMeetAt = line.mPlace;
					break;
				case Say::JOBSFIRST:
					if (trust > 0.5f && !isHunter(bot) && random(2) == 0)
						mind.mEager = std::max(mind.mEager, 1);
					break;
				case Say::CALM:
					mind.mPatience = std::min(mind.mPatience + 0.05f * trust, 0.30f);
					break;
				default:
					break;
			}
			if (who >= 0 && !isQuestion(line.mSay) && line.mSay != Say::LIAR && line.mSay != Say::WITH && line.mSay != Say::GRATEFUL && line.mSay != Say::CHANGED && line.mSay != Say::VOTEFOR && line.mSay != Say::STAY && line.mSay != Say::DOUBT &&
				line.mSay != Say::QUIET && line.mSay != Say::ODD && line.mSay != Say::CONVINCED && line.mSay != Say::HEAROUT && line.mSay != Say::SPARED && line.mSay != Say::FRAMED && line.mSay != Say::COVERS && line.mSay != Say::DEFENDED && line.mSay != Say::FINDER &&
				!isExposing(line.mSay) && line.mSay != Say::YESYOU && line.mSay != Say::NOTYOU && line.mSay != Say::HABITYOU)
				mind.mHeard[who] |= bit;
		}

		int Game::chooseVote(int bot)
		{
			const Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const Personality& personality = mMinds[bot].mTraits;
			int best = -1;
			float bestScore = 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || player.mLover == k)
					continue;
				float score = mind.mSuspicion[k];
				if (!mind.mCertain[k])
					score *= 1.0f - mind.mJester[k] * 0.55f;		// Then nobody but the Jester would win
				if (isHunter(bot))
				{
					// With the majority, as long as it doesn't hit one of them
					if (isFriend(bot, k))
						continue;
					for (int i = 0; i < getNumPlayers(); ++i)
						score += (mVotes[i] == k) ? 0.15f : 0.0f;
				}
				if (best < 0 || score > bestScore)
				{
					best = k;
					bestScore = score;
				}
			}
			if (player.mRole == Role::JESTER && player.mHackTicks == 0)
			{
				// Anybody but the one with the most votes, that has to be somebody else
				int fewest = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == bot || mPlayers[k].mIsOut)
						continue;
					const auto countVotes = [&](int who)  { return std::count(mVotes, mVotes + getNumPlayers(), who); };
					if (fewest < 0 || countVotes(k) < countVotes(fewest) || (countVotes(k) == countVotes(fewest) && random(2) == 0))
						fewest = k;
				}
				return (fewest >= 0) ? fewest : SKIP_VOTE;
			}
			// The fewer are left, the less can they afford to wait
			const int spare = countActive(false) - countActive(true);
			float needed = 0.66f - personality.mBold * 0.12f;
			if (spare <= 2)
				needed -= 0.14f;
			else if (getNumPlayers() - mSetup.mSpies > 5 * mSetup.mSpies || getNumPlayers() > 15)
				needed += 0.09f;			// There's still time, and so many who it could be
			if (isHunter(bot))
				needed = 0.48f;
			else
				needed -= 0.045f * (float)std::min(mQuietVotes, 3);		// It can't go on like this
			needed += mind.mPatience;
			if (best >= 0 && bestScore < needed && bestScore > 0.36f && !isHunter(bot))
			{
				// The bold ones gamble. Might be a spy, might be a friend
				if (randomFloat() < personality.mBold * 0.30f - mind.mPatience * 0.6f)
					return best;
			}
			return chooseOther(bot, (best >= 0 && bestScore >= needed) ? best : SKIP_VOTE, bestScore);
		}

		void Game::vote(int index, int who)
		{
			if (mPhase != Phase::VOTING || mPlayers[index].mIsOut || mVotes[index] != NO_VOTE || (who >= 0 && mPlayers[who].mIsOut))
				return;
			mVotes[index] = who;
			addEvent(Event::VOTED, index);
		}

		void Game::blameForMistake()
		{
			// Somebody innocent is gone. Whose idea was that? The first one who's said so, or else the first one who's said something bad about them
			int first = -1;
			int hint = -1;
			for (const Line& line : mLines)
			{
				if (line.mWho != mThrown || line.mFrom < 0 || line.mFrom == mThrown)
					continue;
				switch (line.mSay)
				{
					case Say::VOTEFOR: case Say::BET: case Say::SUSPECT: case Say::WITNESS: case Say::VENTED: case Say::CAMKILL:
						first = (first < 0) ? line.mFrom : first;
						break;
					case Say::STOODBY: case Say::NOREPORT: case Say::WALKEDOFF: case Say::WHATDOING: case Say::ONLYYOU: case Say::INROOM: case Say::FRESH: case Say::BOTHSPIES:
					case Say::LIAR: case Say::TAMPER: case Say::NEAR: case Say::CHANGED: case Say::STALKS: case Say::QUICK: case Say::SELFREPORT: case Say::LAZY: case Say::ALWAYS: case Say::WATCH:
						hint = (hint < 0) ? line.mFrom : hint;
						break;
					default:
						break;
				}
			}
			mMisleader = (first >= 0) ? first : hint;
			if (mMisleader < 0)
				return;
			if (((mMinds[mMisleader].mAccusedOnes >> mThrown) & 1) == 0)
				++mHabits[mMisleader].mMistakes;			// The others get counted anyway
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				// Even the spies, or else it would be easy to tell who they are
				suspect(bot, mMisleader, 0.17f * (1.0f - mMinds[bot].mMorph * 0.6f));		// Or they've been fooled as well
			}
		}

		void Game::countVotes()
		{
			const int WAWARIO = MAX_PLAYERS + 1;
			int counts[MAX_PLAYERS + 2] = { 0 };		// The last ones are for skipping, and for somebody who isn't even part of the crew
			const auto getSlot = [&](int vote)  { return (vote >= 0) ? vote : (vote == WAWARIO_VOTE) ? WAWARIO : MAX_PLAYERS; };
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				if (mVotes[k] == NO_VOTE)
					mVotes[k] = SKIP_VOTE;
				++counts[getSlot(mVotes[k])];
			}
			int best = MAX_PLAYERS;
			bool tie = false;
			const auto findBest = [&]()
			{
				best = MAX_PLAYERS;
				tie = false;
				for (int n = 0; n <= getNumPlayers(); ++n)
				{
					const int k = (n < getNumPlayers()) ? n : WAWARIO;
					if (counts[k] > counts[best])
					{
						best = k;
						tie = false;
					}
					else if (counts[k] == counts[best] && counts[k] > 0)
						tie = true;
				}
			};
			findBest();
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mRole != Role::SWAPPER || mPlayers[k].mIsHuman || mPlayers[k].mIsOut || mSwap[0] >= 0 || best >= MAX_PLAYERS || tie)
					continue;
				// They only do it if they're quite sure
				const Mind& mind = mMinds[k];
				int target = -1;
				for (int i = 0; i < getNumPlayers(); ++i)
				{
					if (i != k && i != best && !mPlayers[i].mIsOut && mind.mSuspicion[i] > ((target < 0) ? 0.70f : mind.mSuspicion[target]))
						target = i;
				}
				if (target >= 0 && (best == k || mind.mSuspicion[best] < 0.45f))
				{
					mSwap[0] = best;
					mSwap[1] = target;
				}
			}
			if (mSwap[0] >= 0 && counts[mSwap[0]] != counts[mSwap[1]])
			{
				std::swap(counts[mSwap[0]], counts[mSwap[1]]);
				addEvent(Event::SWAPPED);
				findBest();
			}
			for (int k = 0; k < getNumPlayers() && tie; ++k)
			{
				const int choice = getSlot(mVotes[k]);
				if (mPlayers[k].mModifier != Modifier::TIEBREAKER || mPlayers[k].mIsOut || counts[choice] != counts[best])
					continue;
				best = choice;
				tie = false;
			}
			mThrown = (best >= MAX_PLAYERS || tie) ? -1 : best;
			mQuietVotes = (mThrown >= 0) ? 0 : (mQuietVotes + 1);
			mIsWawarioThrown = (best == WAWARIO && !tie);
			if (mIsWawarioThrown)
				throwWawario();
			mIsTie = tie;
			mMisleader = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				// The spies don't forget who has voted for them
				if (mVotes[k] >= 0)
					bond(mVotes[k], k, -0.35f);
				if (!mPlayers[k].mIsOut && !mMinds[k].mHasNewStyle && (random(3) == 0 || mPlayers[k].mRole == Role::JESTER))
					chooseStyle(k);					// Now for something else
			}
			chooseGuess();
			setPhase(Phase::REVEAL);
			addEvent(Event::THROWN, mThrown);
			if (mThrown < 0)
			{
				resolveGuess();
				return;
			}
			Player& thrown = mPlayers[mThrown];
			thrown.mIsOut = true;
			thrown.mOutTick = mTick;
			thrown.mWasThrown = isHunter(mThrown) || isNeutral(mThrown);		// The others may go on with their work as a Flicky
			if (thrown.mRole == Role::JESTER)
			{
				mEnding = Ending::JESTER;				// As soon as everybody has seen it
				mWinner = mThrown;
			}
			if (thrown.mLover >= 0 && !mPlayers[thrown.mLover].mIsOut)
			{
				Player& lover = mPlayers[thrown.mLover];
				lover.mIsOut = true;
				lover.mOutTick = mTick;
				lover.mWasThrown = isHunter(thrown.mLover) || isNeutral(thrown.mLover);
				addEvent(Event::HEARTBREAK, thrown.mLover);
			}
			resolveGuess();

			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if ((mMinds[k].mAccusedOnes >> mThrown) & 1)
					mHabits[k].mMistakes += isHunter(mThrown) ? 0 : 1;
				// Whoever has voted for a friend has some explaining to do, and whoever let a spy get away with it, too
				const float change = isHunter(mThrown) ? ((mVotes[k] == mThrown) ? -0.05f : 0.05f) : ((mVotes[k] == mThrown) ? 0.04f : -0.02f);
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (bot != k && !mPlayers[k].mIsOut && !mPlayers[bot].mIsSpy)
						suspect(bot, k, change);
				}
			}

			if (mSetup.mHasRoles && !isHunter(mThrown) && !isNeutral(mThrown))
			{
				// They've said it wasn't them, and it's true. So what about those who have seen them?
				bool hasDenied = ((mPleaded >> mThrown) & 1) != 0;
				bool wasSeen = (mSplit[mThrown] > 0);
				const bool isTold = hasDenied;
				for (const Line& line : mLines)
				{
					hasDenied = hasDenied || (line.mFrom == mThrown && (line.mSay == Say::WASNTME || line.mSay == Say::DENY || line.mSay == Say::REGRET || line.mSay == Say::ALLWRONG || line.mSay == Say::NOTREALME || line.mSay == Say::SAYSYOU));
					wasSeen = wasSeen || (line.mWho == mThrown && line.mFrom >= 0 && !isHunter(line.mFrom) && (line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::CAMKILL || line.mSay == Say::HARDSAW || line.mSay == Say::HARDVENT || line.mSay == Say::DETAILSAW || line.mSay == Say::DETAILVENT || line.mSay == Say::NEAR || line.mSay == Say::LIAR));
				}
				const float change = (isTold ? 0.35f : hasDenied ? 0.10f : 0.0f) + ((wasSeen && hasDenied) ? 0.25f : 0.0f);
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (change > 0.0f && random(4) != 0)		// Some never learn
						mMinds[bot].mMorph = std::min(mMinds[bot].mMorph + change, 1.0f);
				}
				if (change >= 0.30f)
					mFooled = (int8_t)mThrown;
			}
			else if (mPlayers[mThrown].mRole == Role::MORPHLING || mPlayers[mThrown].mRole == Role::SHAPESHIFTER || mPlayers[mThrown].mRole == Role::ILLUSIONER)
			{
				for (Mind& mind : mMinds)
					mind.mMorph *= 0.25f;
			}
			if (!isHunter(mThrown))
				blameForMistake();
			else
			{
				// Who was on their side all the time? Unless they've changed their mind in the end
				for (const Line& line : mLines)
				{
					if (line.mWho == mThrown && line.mFrom >= 0 && line.mFrom != mThrown && mVotes[line.mFrom] != mThrown &&
						(line.mSay == Say::VOUCH || line.mSay == Say::HARDCLEAR || line.mSay == Say::ITRUST || line.mSay == Say::WASWITHME || line.mSay == Say::TOOFAR || line.mSay == Say::CLEARED || line.mSay == Say::LEAVEALONE || line.mSay == Say::WRONGONE || line.mSay == Say::ALLONONE || line.mSay == Say::VOTEME))
						mDefended[line.mFrom] = (int8_t)mThrown;
				}
			}

			// Now everyone knows who was right
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				for (const Line& line : mLines)
				{
					if (line.mWho != mThrown || line.mFrom == bot || line.mFrom < 0)
						continue;
					const float weight = (line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::CULPRIT || line.mSay == Say::CAMKILL) ? 0.55f : (line.mSay == Say::VOTEME) ? -0.45f : (line.mSay == Say::CLEARED) ? -0.25f : (line.mSay == Say::WASWITHME || line.mSay == Say::WRONGONE || line.mSay == Say::ALLONONE) ? -0.14f : (line.mSay == Say::BET || line.mSay == Say::PROOF) ? 0.40f : (line.mSay == Say::DOUBT) ? -0.10f : (line.mSay == Say::SUSPECT || line.mSay == Say::LIAR || line.mSay == Say::NEAR || line.mSay == Say::TAMPER || line.mSay == Say::VOTEFOR) ? 0.10f : (line.mSay == Say::VOUCH) ? -0.16f : 0.0f;
					suspect(bot, line.mFrom, isHunter(mThrown) ? -weight : weight);
				}
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// It fades a bit from one meeting to the next
					if (!mMinds[bot].mCertain[k])
						mMinds[bot].mSuspicion[k] += (0.3f - mMinds[bot].mSuspicion[k]) * 0.2f;
				}
			}
		}


		// ----- The record -----

		std::string Record::toText() const
		{
			char text[320];
			snprintf(text, sizeof(text), "eggspionage 1\ntotal=%u %u %u %u %u\npaid=%u %u\nvisits=%u\ndry=%d\nxp=%u %u %u\ndue=%u\nraps=%u\n", (unsigned)mPlayed, (unsigned)mCrewWins, (unsigned)mSpyWins, (unsigned)mCaptures, (unsigned)mCorrectVotes, (unsigned)mPaidDate, (unsigned)mPaidWins, (unsigned)mVisits, (int)mDry, (unsigned)mXp, (unsigned)mHat, (unsigned)mOtherWins, (unsigned)mDueDate, (unsigned)mRaps);
			return text;
		}

		void Record::fromText(const std::string& text)
		{
			*this = Record();
			unsigned values[7] = { 0 };
			if (sscanf(text.c_str(), "eggspionage 1 total=%u %u %u %u %u paid=%u %u", &values[0], &values[1], &values[2], &values[3], &values[4], &values[5], &values[6]) != 7)
				return;
			mPlayed = values[0];
			mCrewWins = values[1];
			mSpyWins = values[2];
			mCaptures = values[3];
			mCorrectVotes = values[4];
			mPaidDate = values[5];
			mPaidWins = values[6];
			const size_t position = text.find("visits=");		// Not in older ones
			mVisits = (position == std::string::npos) ? 0 : (uint32_t)strtoul(text.c_str() + position + 7, nullptr, 10);
			const size_t dry = text.find("dry=");				// The same. Whoever has played a lot and never met him doesn't have to wait any longer
			mDry = (dry != std::string::npos) ? (int32_t)strtol(text.c_str() + dry + 4, nullptr, 10) : (mVisits == 0) ? (int32_t)std::min<uint32_t>(mPlayed, (uint32_t)VISIT_DUE_AFTER) : 0;
			const size_t due = text.find("due=");
			mDueDate = (due == std::string::npos) ? 0 : (uint32_t)strtoul(text.c_str() + due + 4, nullptr, 10);
			const size_t raps = text.find("raps=");
			mRaps = (raps == std::string::npos) ? 0 : (uint32_t)strtoul(text.c_str() + raps + 5, nullptr, 10);
			const size_t xp = text.find("xp=");
			unsigned more[3] = { 0 };
			if (xp != std::string::npos && sscanf(text.c_str() + xp, "xp=%u %u %u", &more[0], &more[1], &more[2]) == 3)
			{
				mXp = more[0];
				mHat = more[1];
				mOtherWins = more[2];
			}
			else
				mXp = mPlayed * 25 + (mCrewWins + mSpyWins) * 25 + (mCaptures + mCorrectVotes) * 10;		// All the rounds from before there were levels count as well
		}

		void Record::onVisit(uint32_t date)
		{
			if (isVisitDue(date))
				mDueDate = date;				// The next time today takes a bit longer
			++mVisits;
			mDry = -1;							// This round doesn't count
		}

		uint32_t Record::onResult(uint32_t date, const Result& result)
		{
			// Playing along always counts, and whoever does something for their side gets more
			const int before = hats::getLevel(mXp);
			mLastXp = 20 + result.mJobs * 4 + result.mCaptures * 10 + result.mCorrectVotes * 10 + std::min<uint32_t>(result.mLies, 8) * 3 + (result.mWon ? 25 : 0) + (result.mIsHunt ? result.mHuntXp : 0);
			mXp += mLastXp;
			const uint32_t levelRings = (uint32_t)(hats::getLevel(mXp) - before) * 50;

			mIsPaid = false;
			++mPlayed;
			if (!result.mIsHunt)
				++mDry;
			mCaptures += result.mCaptures;
			mCorrectVotes += result.mCorrectVotes;
			if (!result.mWon)
				return levelRings;
			if (!result.mIsHunt)
				++(result.mWasSpy ? mSpyWins : result.mWasOther ? mOtherWins : mCrewWins);
			if (mPaidDate != date)
			{
				mPaidDate = date;
				mPaidWins = 0;
			}
			if (mPaidWins >= 3)
				return levelRings;
			++mPaidWins;
			mIsPaid = true;
			return levelRings + (result.mWasSpy ? 80 : 60);
		}
	}
}

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_eggspionage.txt";
			Record gRecord;
			bool gLoaded = false;

			void saveRecord()
			{
				const std::string text = gRecord.toText();
				filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Eggspionage: could not save " << FILE_PATH);
				});
			}
		}

		bool isVisitDue()
		{
			return getRecord().isVisitDue(quiz::getToday());
		}

		void onVisit()
		{
			getRecord();
			gRecord.onVisit(quiz::getToday());
			saveRecord();
		}

		int getNextRap(uint32_t dice)
		{
			return wawaraps::chooseTrack(getRecord().mRaps, dice);
		}

		void onRap(int track)
		{
			getRecord();
			if (track < 0 || track >= wawaraps::NUM_TRACKS || (gRecord.mRaps >> track & 1))
				return;
			gRecord.mRaps |= 1u << track;
			saveRecord();
		}

		const Record& getRecord()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					char buffer[512];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gRecord.fromText(std::string(buffer, size));
				}
			}
			return gRecord;
		}

		void setHat(int hat)
		{
			getRecord();
			gRecord.mHat = (uint32_t)hat;
			saveRecord();
		}

		uint32_t onResult(const Record::Result& result, uint32_t extraRings)
		{
			getRecord();
			uint32_t rings = gRecord.onResult(quiz::getToday(), result);
			if (gRecord.mIsPaid)
				rings += extraRings;
			saveRecord();
			if (rings > 0)
				ringbank::payBonus(rings);
			return rings;
		}
	}
}

#endif
