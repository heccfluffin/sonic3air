/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: co-op, the part that keeps two worlds the same (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSCoop.h"
#include "sonic3air/data/N3DSActTransit.h"
#include "sonic3air/data/N3DSLiveRace.h"
#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSMadeGuests.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSSecretGoal.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/Game.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace coop
	{
		namespace
		{
			enum Kind : uint8
			{
				KIND_RING = 1,		// Value: which one
				KIND_OBJECT,		// Value: its place in the act's list
				KIND_MONITOR,		// The same
				KIND_BOSS_HIT,		// Value: the same, or 0xffff for one that isn't in the list; extra: what it looks like
				KIND_BOSS_DOWN,		// The same for the last hit. The counts can differ if one of them had to start over
				KIND_LOST_TRY,
				KIND_GUEST,			// Value: which one of the Act Machine's badniks from elsewhere
				KIND_MADE_BOSS,		// One hit for the boss of a full zone
				KIND_GOAL_FOUND		// The hidden one
			};

			const uint32 RING_STATES = 0xffffe700;		// A word for each ring, 0 as long as it's there
			const uint32 RING_ANIMATIONS = 0xffffef80;	// How many are turning into sparkles, and then their addresses
			const int MAX_RINGS = 0x200;
			const uint32 OBJECT_FLAGS = 0xffffeb00;		// A byte for each object of the act's list
			const uint16 MAX_OBJECTS = 0x300;
			const uint32 FIRST_OBJECT = 0xffffb094;		// After the two characters
			const uint32 OBJECT_SIZE = 0x4a;
			const int NUM_OBJECTS = 107;
			const uint32 MONITOR = 0x01d566;
			const uint32 MONITOR_OPENED = 0x01d61e;		// Right in the frame when it happens
			const uint8 ROBOTNIK_MONITOR = 0x01;
			const uint32 EXPLOSION = 0x01e5e0;
			const uint32 EXPLOSION_RUNNING = 0x01e66e;
			const uint32 STAR_POST_RECORD = 0xfffffe2a;	// Number, place, camera and so on
			const size_t STAR_POST_RECORD_SIZE = 30;

			struct Slot
			{
				uint32 mAddress = 0;		// Of its code
				uint16 mListed = 0;			// Address of its flags, 0 if it's not in the act's list
				uint8 mState = 0;
				uint8 mSavedCollision = 0;
				uint8 mCollision = 0;
				uint8 mHits = 0;
			};

			struct BossHit
			{
				uint16 mListed = 0;
				uint16 mLook = 0;
				bool mIsLast = false;
			};

			bool gRunning = false;
			int gChoice = 0;
			uint32 gNumber = 0;
			bool gWillBeMade = false;
			bool gIsMade = false;
			bool gHasHiddenGoal = false;
			bool gGoalTold = false;
			bool gOtherFoundIt = false;
			int gTheme = 0;
			uint32 gSeed = 0;
			std::string gActName;
			int gZoneAct = -1;						// 0 and 1 in a full zone, otherwise -1
			uint32 gNameSeed = 0;

			// The boss of a full zone
			const int BOSS_WAITS = 230;				// The act's name has to be gone first
			const int BOSS_LEVEL = 3;				// Two against one: it needs some more hits
			bool gHasBoss = false;
			bool gBossBegun = false;
			int gBossDamage = 0;					// By both
			int gBossBeaten = 0;					// Frames since then
			int gRunFrames = 0;						// Since the act was loaded the last time

			// The way there and the way out
			const int LEAVES_FRAME = 190;			// After the goal
			bool gToArrive = false;
			bool gHasLeft = false;
			int gLastTransit = -1;
			transit::Kind gTransit = transit::Kind::RUN;

			uint32 gOwnFrames = 0;
			int gClockShift = 0;
			int gGoalFrames = 0;
			uint16 gFrameNumber = 0;

			int gNumRings = 0;						// In the act, taken or not
			bool gHasLast = false;					// What the world was like after the last frame
			uint16 gLastRings[MAX_RINGS];
			Slot gLastSlots[NUM_OBJECTS];
			bool gWasDying = false;
			std::vector<bool> gGoneRings;			// Of both. When the act gets loaded again after a lost try, that doesn't bring anything back
			std::vector<bool> gGoneObjects;
			std::vector<bool> gGoneGuests;
			std::vector<BossHit> gBossHits;			// Of the other one, not landed yet
			bool gIsDifferent = false;				// The two acts aren't the same: nothing can be shared then
			bool gWorldChecked = false;

			uint8 gOwnPost = 0;						// The last star post touched here
			int gRingsToKeep = -1;					// While catching up
			std::vector<News> gNews;
			Score gScore;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			uint32 getSlotAddress(int k)	{ return FIRST_OBJECT + (uint32)k * OBJECT_SIZE; }

			Slot readSlot(uint32 address)
			{
				Slot slot;
				slot.mAddress = emu().readMemory32(address);
				if (slot.mAddress == 0)
					return slot;
				slot.mListed = emu().readMemory16(address + 0x48);
				slot.mState = emu().readMemory8(address + 0x05);
				slot.mSavedCollision = emu().readMemory8(address + 0x25);
				slot.mCollision = emu().readMemory8(address + 0x28);
				slot.mHits = emu().readMemory8(address + 0x29);
				return slot;
			}

			bool isExplosion(uint32 address)  { return address == EXPLOSION || address == EXPLOSION_RUNNING; }

			uint16 getIndex(uint16 listed)
			{
				const uint16 index = (uint16)(listed - (uint16)OBJECT_FLAGS);
				return (listed != 0 && index < MAX_OBJECTS) ? index : 0xffff;
			}

			// "level.total_rings" is only right at the start: the game counts it down with each ring, for the perfect bonus
			int getRingsLeft()	{ return clamp((int)emu().readMemory16(0xffffff04), 0, MAX_RINGS); }
			int getNumRings()	{ return gNumRings; }

			void addEvent(race::Session& session, Kind kind, uint16 value = 0, uint16 extra = 0)
			{
				race::Event event;
				event.mKind = kind;
				event.mValue = value;
				event.mExtra = extra;
				session.addEvent(event);
			}

			void addNews(News news)
			{
				if (gNews.empty() || gNews.back() != news)
					gNews.push_back(news);
			}

			int getNumGuests()
			{
				const int number = gIsMade ? madeguests::getNumGuests() : 0;
				if ((int)gGoneGuests.size() < number)
					gGoneGuests.resize((size_t)number, false);
				return number;
			}

			// ----- What happened here -----

			void lookAround(race::Session& session)
			{
				const int numRings = getNumRings();
				for (int k = 0; k < numRings; ++k)
				{
					if (gLastRings[k] == 0 && emu().readMemory16(RING_STATES + (uint32)k * 2) != 0)
					{
						addEvent(session, KIND_RING, (uint16)k);
						gGoneRings[k] = true;
						++gScore.mRings;
					}
				}

				for (int k = 0; k < NUM_OBJECTS; ++k)
				{
					const uint32 address = getSlotAddress(k);
					const Slot now = readSlot(address);
					const Slot& last = gLastSlots[k];
					if (now.mAddress == 0 || last.mAddress == 0 || now.mListed != last.mListed)
						continue;
					const uint16 index = getIndex(now.mListed);
					if (isExplosion(now.mAddress))
					{
						if (!isExplosion(last.mAddress) && index != 0xffff)
						{
							addEvent(session, KIND_OBJECT, index);
							gGoneObjects[index] = true;
							++gScore.mBadniks;
						}
					}
					else if (now.mAddress == MONITOR || now.mAddress == MONITOR_OPENED)
					{
						if (now.mAddress == MONITOR_OPENED && last.mAddress == MONITOR && index != 0xffff)
							addEvent(session, KIND_MONITOR, index);
					}
					else if (last.mHits > 0 && now.mHits == last.mHits - 1 && last.mCollision != 0 && (last.mCollision & 0xc0) == 0 && now.mCollision == 0 && now.mSavedCollision == last.mCollision)
					{
						addEvent(session, (now.mHits == 0) ? KIND_BOSS_DOWN : KIND_BOSS_HIT, index, emu().readMemory16(address + 0x0e));
						++gScore.mBossHits;
					}
				}

				for (int k = 0; k < getNumGuests(); ++k)
				{
					if (madeguests::isGone(k) && !gGoneGuests[k])
					{
						addEvent(session, KIND_GUEST, (uint16)k);
						gGoneGuests[k] = true;
						++gScore.mBadniks;
					}
				}

				const bool isDying = (emu().readMemory8(0xffffb005) >= 0x06);
				if (isDying && !gWasDying)
					addEvent(session, KIND_LOST_TRY);
				gWasDying = isDying;
			}

			// ----- What happened over there -----

			uint32 findListed(uint16 index)
			{
				const uint16 listed = (uint16)(OBJECT_FLAGS + index);
				for (int k = 0; k < NUM_OBJECTS; ++k)
				{
					const uint32 address = getSlotAddress(k);
					if (emu().readMemory32(address) != 0 && emu().readMemory16(address + 0x48) == listed)
						return address;
				}
				return 0;
			}

			void takeRing(uint16 index)
			{
				if (index >= getNumRings())
					return;
				gGoneRings[index] = true;
				const uint32 state = RING_STATES + (uint32)index * 2;
				if (emu().readMemory16(state) != 0)
					return;			// Both got it at the same time
				++gScore.mOtherRings;
				if (getRingsLeft() > 0)
					emu().writeMemory16(0xffffff04, (uint16)(getRingsLeft() - 1));
				pranktools::changeRings(1);
				const uint16 numAnimated = emu().readMemory16(RING_ANIMATIONS);
				if (numAnimated < 32)
				{
					for (uint32 place = RING_ANIMATIONS + 2; place < RING_ANIMATIONS + 0x7e; place += 2)
					{
						if (emu().readMemory16(place) == 0)
						{
							emu().writeMemory16(state, 0x0604);
							emu().writeMemory16(place, (uint16)state);
							emu().writeMemory16(RING_ANIMATIONS, numAnimated + 1);
							return;
						}
					}
				}
				emu().writeMemory16(state, 0xffff);
			}

			// Just what the game does when the character jumps on it
			void destroyObject(uint16 index)
			{
				if (index >= MAX_OBJECTS)
					return;
				const uint32 flags = OBJECT_FLAGS + index;
				emu().writeMemory8(flags, emu().readMemory8(flags) | 0x80);		// Won't show up any more
				gGoneObjects[index] = true;
				++gScore.mOtherBadniks;
				const uint32 address = findListed(index);
				if (address == 0 || isExplosion(emu().readMemory32(address)))
					return;
				const uint8 status = emu().readMemory8(address + 0x2a);
				if (status & 0x04)
				{
					const uint32 parent = 0xffff0000 + emu().readMemory16(address + 0x3c);
					emu().writeMemory8(parent, emu().readMemory8(parent) & ~(1 << (emu().readMemory8(address + 0x3b) & 7)));
				}
				emu().writeMemory8(address + 0x2a, status | 0x80);
				emu().writeMemory8(address + 0x05, 0);
				emu().writeMemory32(address, EXPLOSION);
			}

			void takeGuestAway(uint16 index)
			{
				if (index >= getNumGuests() || gGoneGuests[index])
					return;
				gGoneGuests[index] = true;
				++gScore.mOtherBadniks;
				madeguests::takeAway(index, true);
			}

			// What's inside is for both (unless it's Robotnik), but only if it's close enough. Otherwise it stays there for whoever comes by
			void openMonitor(uint16 index)
			{
				const uint32 address = (index < MAX_OBJECTS) ? findListed(index) : 0;
				if (address == 0 || emu().readMemory32(address) != MONITOR || emu().readMemory8(address + 0x05) != 0x02 || emu().readMemory8(address + 0x2c) == ROBOTNIK_MONITOR)
					return;
				emu().writeMemory8(address + 0x05, 0x04);
				emu().writeMemory16(address + 0x42, 0xb000);		// Whose it is
			}

			// One hit after the other, each time the boss can be hit
			void hitBoss()
			{
				if (gBossHits.empty())
					return;
				BossHit& hit = gBossHits.front();
				for (int k = 0; k < NUM_OBJECTS; ++k)
				{
					const uint32 address = getSlotAddress(k);
					const Slot slot = readSlot(address);
					if (slot.mAddress == 0 || slot.mHits == 0 || slot.mCollision == 0 || (slot.mCollision & 0xc0) != 0 || getIndex(slot.mListed) != hit.mListed || emu().readMemory16(address + 0x0e) != hit.mLook)
						continue;
					emu().writeMemory8(address + 0x1c, 0);
					emu().writeMemory8(address + 0x25, slot.mCollision);
					emu().writeMemory8(address + 0x28, 0);
					emu().writeMemory8(address + 0x29, hit.mIsLast ? 0 : (slot.mHits - 1));
					if (hit.mIsLast || slot.mHits == 1)
						emu().writeMemory8(address + 0x2a, emu().readMemory8(address + 0x2a) | 0x80);
					gBossHits.erase(gBossHits.begin());
					++gScore.mOtherBossHits;
					return;
				}
			}

			// ----- The boss of a full zone -----

			bool isBossDown()	{ return gBossDamage >= madeboss::getMostHits(); }

			void updateBoss()
			{
				if (!gHasBoss)
					return;
				if (!gBossBegun)
				{
					if (!madezone::isInArena() || gRunFrames < BOSS_WAITS)
						return;
					if (isBossDown())
					{
						madezone::openArena();		// The other one has already done it
						return;
					}
					gBossBegun = true;
					gBossBeaten = 0;
					madeboss::begin(madezone::getArenaFrom(), madezone::getArenaTo());
					madeboss::setHitsLeft(madeboss::getMostHits() - gBossDamage);
				}
				madeboss::update();
				if (madeboss::isBeaten() && ++gBossBeaten == 190)
					madezone::openArena();
			}

			void lookAtBoss(race::Session& session)
			{
				if (!gBossBegun)
					return;
				for (const int left = madeboss::getHitsLeft(); madeboss::getMostHits() - gBossDamage > left; ++gBossDamage)
				{
					addEvent(session, KIND_MADE_BOSS);
					++gScore.mBossHits;
				}
			}

			void takeBossHit()
			{
				if (!gHasBoss || isBossDown())
					return;
				++gBossDamage;
				if (gScore.mOtherBossHits == 0 && gScore.mBossHits == 0)
					addNews(News::BOSS);
				++gScore.mOtherBossHits;
				if (gBossBegun)
					madeboss::hitFromAfar();
				if (isBossDown())
					addNews(News::BOSS_DOWN);
			}

			void takeEvents(race::Session& session)
			{
				race::Event event;
				while (session.takeEvent(event))
				{
					if (event.mKind == KIND_LOST_TRY)
						addNews(News::LOST_TRY);
					if (event.mKind == KIND_GOAL_FOUND && gHasHiddenGoal && !secretgoal::isFound())
					{
						gGoalTold = true;		// It goes on in "onControls", where the race looks for the end
						gOtherFoundIt = true;
					}
					if (gIsDifferent)
						continue;
					switch (event.mKind)
					{
						case KIND_RING:		takeRing(event.mValue);  break;
						case KIND_OBJECT:	destroyObject(event.mValue);  break;
						case KIND_MONITOR:	openMonitor(event.mValue);  break;
						case KIND_GUEST:	takeGuestAway(event.mValue);  break;
						case KIND_MADE_BOSS:	takeBossHit();  break;
						case KIND_BOSS_HIT:
						case KIND_BOSS_DOWN:
						{
							BossHit hit;
							hit.mListed = event.mValue;
							hit.mLook = event.mExtra;
							hit.mIsLast = (event.mKind == KIND_BOSS_DOWN);
							gBossHits.push_back(hit);
							if (gScore.mOtherBossHits == 0 && gScore.mBossHits == 0 && gBossHits.size() == 1)
								addNews(News::BOSS);
							break;
						}
						default:
							break;
					}
				}
			}

			// ----- Star posts: one is enough for both -----

			void readPost(race::TeamState& state)
			{
				for (size_t k = 0; k < STAR_POST_RECORD_SIZE; ++k)
					state.mPost[k] = emu().readMemory8(STAR_POST_RECORD + (uint32)k);
				state.mPost[30] = emu().readMemory8(0xffffff9a);
				state.mPost[31] = emu().readMemory8(0xffffff9b);
				state.mPostNumber = state.mPost[0] & 0x7f;
			}

			void writePost(const race::TeamState& state)
			{
				for (size_t k = 0; k < STAR_POST_RECORD_SIZE; ++k)
					emu().writeMemory8(STAR_POST_RECORD + (uint32)k, state.mPost[k]);
				emu().writeMemory8(0xffffff9a, state.mPost[30]);
				emu().writeMemory8(0xffffff9b, state.mPost[31]);
			}

			Vec2i getPostPosition(const race::TeamState& state)
			{
				return Vec2i(((int)state.mPost[4] << 8) | state.mPost[5], (int16)(((int)state.mPost[6] << 8) | state.mPost[7]));
			}

			void updatePosts(race::Session& session)
			{
				race::TeamState& mine = session.accessMyState();
				const race::TeamState& theirs = session.getTheirState();
				const uint8 number = emu().readMemory8(STAR_POST_RECORD) & 0x7f;
				if (number != 0 && number != mine.mPostNumber)
				{
					readPost(mine);
					gOwnPost = std::max(gOwnPost, number);
				}
				if (!gIsDifferent && theirs.mPostNumber > mine.mPostNumber)
				{
					writePost(theirs);
					readPost(mine);
					addNews(News::STAR_POST);
					RMX_LOG_INFO("Co-op: star post " << (int)theirs.mPostNumber << " is the other one's");
				}
				if (theirs.mPostNumber > gOwnPost)
				{
					// The game doesn't tell when somebody runs past a star post that already counts for them
					const int x = emu().readMemory16(0xffffb010);
					const int y = (int16)emu().readMemory16(0xffffb014);
					const Vec2i post = getPostPosition(theirs);
					if ((std::abs(x - post.x) <= 40 && std::abs(y - post.y) <= 96) || (gIsMade && x > post.x))		// Those of the Act Machine only go to the right
					{
						gOwnPost = theirs.mPostNumber;
						RMX_LOG_INFO("Co-op: past star post " << (int)gOwnPost << " as well");
					}
				}
			}

			// The start of the act's lists. The same ROM, mods and settings make the same list
			uint32 getWorldChecksum()
			{
				uint32 hash = 2166136261u;
				const auto add = [&hash](uint16 value)
				{
					hash = (hash ^ (value & 0xff)) * 16777619u;
					hash = (hash ^ (value >> 8)) * 16777619u;
				};
				add(emu().readMemory16(0xfffffe10));
				add(gIsMade ? 1 : 0);
				add((uint16)(gIsMade ? gSeed : 0));
				add((uint16)(gIsMade ? (gSeed >> 16) : 0));
				add((uint16)getNumRings());
				uint32 address = emu().readMemory32(0xfffff776);		// dynobjects.addr.begin
				for (int k = 0; k < 400 && address != 0; ++k, address += 6)
				{
					const uint16 x = emu().readMemory16(address);
					add(x);
					if (x == 0xffff)
						break;
					add(emu().readMemory16(address + 2));
					add(emu().readMemory16(address + 4));
				}
				address = emu().readMemory32(0xffffee42);				// rings.around.first
				for (int k = 0; k < MAX_RINGS && address != 0; ++k, address += 4)
				{
					const uint16 x = emu().readMemory16(address);
					if (x == 0xffff)
						break;
					add(x);
					add(emu().readMemory16(address + 2));
				}
				return std::max<uint32>(hash, 1);
			}

			void checkWorld(const race::Session& session)
			{
				const uint32 mine = const_cast<race::Session&>(session).accessMyState().mWorld;
				const uint32 theirs = session.getTheirState().mWorld;
				if (gWorldChecked || mine == 0 || theirs == 0)
					return;
				gWorldChecked = true;
				gIsDifferent = (mine != theirs);
				RMX_LOG_INFO("Co-op: the act is " << rmx::hexString(mine, 8) << " here and " << rmx::hexString(theirs, 8) << " there" << (gIsDifferent ? ": NOT the same" : ""));
				if (gIsDifferent)
					addNews(News::OTHER_ACT);
			}

			// ----- Colors that run in circles, like those of Lava Reef's crystals -----
			// They start with the act. Whoever has lost a try, or has only stopped for a moment, would have other ones from then on

			struct Cycle
			{
				uint16 mZoneAndAct;
				uint8 mFrame, mTimer;				// Addresses, from 0xfffff600 on
				uint8 mTicks, mStep;
				uint16 mEnd;
			};
			const Cycle CYCLES[] =
			{
				{ 0x0100, 0x32, 0x34,  8,  8, 0x20 },
				{ 0x0300, 0x32, 0x34,  4,  6, 0x60 }, { 0x0300, 0x54, 0x58,  3,  4, 0x40 },
				{ 0x0301, 0x32, 0x34,  4,  6, 0x60 }, { 0x0301, 0x54, 0x58,  3,  4, 0x40 },
				{ 0x0500, 0x32, 0x34,  6,  4, 0x40 }, { 0x0500, 0x52, 0x58, 10,  4, 0x48 }, { 0x0500, 0x54, 0x5a,  8,  4, 0x18 }, { 0x0500, 0x56, 0x5a,  8,  4, 0x40 },
				{ 0x0501, 0x32, 0x34,  6,  4, 0x40 }, { 0x0501, 0x52, 0x58, 10,  4, 0x48 }, { 0x0501, 0x54, 0x5a,  8,  4, 0x18 }, { 0x0501, 0x56, 0x5a,  8,  4, 0x40 },
				{ 0x0600, 0x32, 0x34,  4,  6, 0x12 }, { 0x0601, 0x32, 0x34,  4,  6, 0x12 },
				{ 0x0800, 0x54, 0x5a,  6,  8, 0x20 },
				{ 0x0900, 0x32, 0x34, 16,  8, 0x80 }, { 0x0900, 0x52, 0x34, 16,  4, 0x1c }, { 0x0900, 0x54, 0x58,  8,  2, 0x22 },
				{ 0x0901, 0x32, 0x34, 16,  8, 0x80 }, { 0x0901, 0x52, 0x34, 16,  4, 0x1c }, { 0x0901, 0x54, 0x58, 16,  8, 0x100 },
				{ 0x0b00, 0x32, 0x34,  5,  4, 0x30 }, { 0x0b00, 0x52, 0x58, 20, 10, 0x28 }, { 0x0b00, 0x54, 0x5a, 16,  8, 0x30 },
				{ 0x0b01, 0x32, 0x34,  5,  4, 0x30 }, { 0x0b01, 0x52, 0x58, 20, 10, 0x28 }
			};

			void keepColorsInStep()
			{
				if (gOwnFrames == 0)
					return;
				const uint32 clock = gOwnFrames + (uint32)gClockShift;
				const uint16 zoneAndAct = emu().readMemory16(0xfffffe10);
				for (const Cycle& cycle : CYCLES)
				{
					if (cycle.mZoneAndAct != zoneAndAct)
						continue;
					// The next color comes when the timer goes below zero
					emu().writeMemory16(0xfffff600 + cycle.mTimer, (uint16)(cycle.mTicks - 1 - clock % cycle.mTicks));
					emu().writeMemory16(0xfffff600 + cycle.mFrame, (uint16)((clock / cycle.mTicks * cycle.mStep) % cycle.mEnd));
				}
			}

			// Right after the act was loaded again
			void restoreWorld()
			{
				const int numRings = getNumRings();
				int numGone = 0;
				for (int k = 0; k < numRings; ++k)
				{
					if (gGoneRings[k])
					{
						emu().writeMemory16(RING_STATES + (uint32)k * 2, 0xffff);
						++numGone;
					}
				}
				emu().writeMemory16(0xffffff04, (uint16)(numRings - numGone));
				for (uint32 k = 0; k < MAX_OBJECTS; ++k)
				{
					if (gGoneObjects[k])
						emu().writeMemory8(OBJECT_FLAGS + k, emu().readMemory8(OBJECT_FLAGS + k) | 0x80);
				}
				for (int k = 0; k < getNumGuests(); ++k)
				{
					if (gGoneGuests[k])
						madeguests::takeAway(k, false);
				}
				for (int k = 0; k < NUM_OBJECTS; ++k)		// Those next to the star post are there already
				{
					const uint32 address = getSlotAddress(k);
					const uint16 index = (emu().readMemory32(address) != 0) ? getIndex(emu().readMemory16(address + 0x48)) : 0xffff;
					if (index != 0xffff && gGoneObjects[index])
					{
						for (uint32 offset = 0; offset < OBJECT_SIZE; offset += 2)
							emu().writeMemory16(address + offset, 0);
					}
				}
			}

			void remember()
			{
				const int numRings = getNumRings();
				for (int k = 0; k < numRings; ++k)
					gLastRings[k] = emu().readMemory16(RING_STATES + (uint32)k * 2);
				for (int k = 0; k < NUM_OBJECTS; ++k)
					gLastSlots[k] = readSlot(getSlotAddress(k));
				gHasLast = true;
			}

			// The two in the seed's number don't have to be random, only different from act to act
			uint32 getSeed(uint32 round)
			{
				uint32 seed = gNumber + round * 0x9e3779b9u;
				seed = (seed ^ (seed >> 16)) * 0x45d9f3bu;
				seed = (seed ^ (seed >> 16)) * 0x45d9f3bu;
				return seed ^ (seed >> 16);
			}

			void clearAct()
			{
				gIsMade = false;
				gHasHiddenGoal = false;
				gGoalTold = false;
				gOtherFoundIt = false;
				secretgoal::endTogether();
				gActName.clear();
				gGoalFrames = 0;
				gNumRings = 0;
				gHasLast = false;
				gWasDying = false;
				gGoneRings.assign(MAX_RINGS, false);
				gGoneObjects.assign(MAX_OBJECTS, false);
				gGoneGuests.clear();
				gBossHits.clear();
				gIsDifferent = false;
				gWorldChecked = false;
				gOwnPost = 0;
				gRingsToKeep = -1;
				gNews.clear();
				gScore = Score();
				if (gHasBoss)
					madeboss::clear();
				transit::clear();
				gZoneAct = -1;
				gHasBoss = gBossBegun = false;
				gBossDamage = gBossBeaten = gRunFrames = 0;
				gToArrive = gHasLeft = false;
				gOwnFrames = 0;
				gClockShift = 0;
			}

			int getFirstZoneChoice()	{ return chaos::getNumActs() + 1 + madeact::getNumThemes(); }

			int getWishedTheme()		{ return (isZoneChoice(gChoice) ? (gChoice - getFirstZoneChoice()) : (gChoice - chaos::getNumActs())) - 1; }
		}


		// First the game's acts, then "any" of the Act Machine's, and its themes. And the same again for full zones
		// At last, the hidden goal
		int getNumChoices()						{ return getFirstZoneChoice() + 1 + madeact::getNumThemes() + 1; }
		bool isGoalChoice(int choice)			{ return choice == getNumChoices() - 1; }
		bool isZoneChoice(int choice)			{ return choice >= getFirstZoneChoice() && !isGoalChoice(choice); }
		bool isMadeChoice(int choice)			{ return choice >= chaos::getNumActs(); }

		std::string getChoiceText(int choice)
		{
			uint8 zone = 0;
			uint8 act = 0;
			if (!isMadeChoice(choice))
			{
				chaos::getAct(choice, zone, act);
				return gear::getZoneText(zone, act);
			}
			if (isGoalChoice(choice))
				return "Secret Goal";
			const bool isZone = isZoneChoice(choice);
			const int theme = choice - (isZone ? getFirstZoneChoice() : chaos::getNumActs()) - 1;
			if (theme < 0)
				return isZone ? "Full Zone" : "Act Machine";
			if (theme == madeact::SNOW_ZONE)
				return isZone ? "Full Frostpine" : "New Frostpine";
			if (theme == madeact::TUNE_ZONE)
				return isZone ? "Full Chimewood" : "New Chimewood";
			if (theme == madeact::CASTLE_ZONE)
				return isZone ? "Full Wawario Castle" : "Wawario Castle";
			if (theme == madeact::ROBOTNIKLAND)
				return isZone ? "Full Robotnikland" : "Robotnikland";
			madeact::getTheme(theme, zone, act);
			std::string name = gear::getZoneText(zone, 0);
			if (name.length() > 2 && name[name.length() - 2] == ' ')
				name.resize(name.length() - 2);
			return (isZone ? "Full " : "New ") + name;
		}

		void begin(int choice, uint32 number)
		{
			gRunning = true;
			gChoice = clamp(choice, 0, getNumChoices() - 1);
			gNumber = number;
			gLastTransit = -1;
			clearAct();
		}

		uint16 chooseAct(uint32 round)
		{
			clearAct();
			uint8 zone = 0;
			uint8 act = 0;
			if (isGoalChoice(gChoice))
			{
				gWillBeMade = false;
				gHasHiddenGoal = true;
				return secretgoal::chooseTogether(getSeed(round));
			}
			gWillBeMade = isMadeChoice(gChoice);
			if (gWillBeMade)
			{
				gSeed = gNameSeed = getSeed(round);
				if (isZoneChoice(gChoice))
				{
					gZoneAct = (int)(round & 1);
					gNameSeed = getSeed(round & ~1u);		// The first act's. It's the same zone, after all
				}
				const int wished = getWishedTheme();
				gTheme = (wished >= 0) ? wished : (int)((gNameSeed >> 8) % (uint32)madeact::getNumThemes());
				madeact::getTheme(gTheme, zone, act);
			}
			else
			{
				chaos::getAct((gChoice + (int)round) % chaos::getNumActs(), zone, act);
			}
			return ((uint16)zone << 8) | act;
		}

		void install()
		{
			if (!gRunning || !gWillBeMade)
				return;
			// If that doesn't work, it's the zone's own act. The checksum tells if it's that way on both sides
			gIsMade = madezone::install(gTheme, gSeed, gNameSeed, gZoneAct == 1, gZoneAct);
			if (gIsMade)
			{
				gActName = madezone::getName();
				if (gZoneAct >= 0)
				{
					gActName += (gZoneAct == 0) ? " 1" : " 2";
					gToArrive = true;
					if (gZoneAct == 0 || gLastTransit < 0)
					{
						gTransit = transit::pick(gSeed, gLastTransit);
						gLastTransit = (int)gTransit;
					}
					transit::prepare(gTransit);
					madezone::setArrivalHeight(transit::getStartHeight(gTransit));
				}
				gHasBoss = (gZoneAct == 1);
				if (gHasBoss)
				{
					madeboss::plan(gSeed, BOSS_LEVEL, madeboss::Who::ROBOTNIK);
					RMX_LOG_INFO("Co-op: the boss is " << madeboss::getName() << ", " << madeboss::getMostHits() << " hits");
				}
			}
			RMX_LOG_INFO("Co-op: a new act, " << (gIsMade ? gActName : std::string("but it can't be made")));
		}

		void end()
		{
			if (!gRunning)
				return;
			gRunning = false;
			if (gIsMade)
				madezone::remove();
			clearAct();
		}

		bool isRunning()						{ return gRunning; }
		bool isMadeAct()						{ return gRunning && gIsMade; }
		const std::string& getActName()			{ return gActName; }
		bool isAtGoal()							{ return gGoalFrames > 0 || (gHasHiddenGoal && secretgoal::isFound()); }
		bool isCelebrationOver()				{ return (gHasHiddenGoal && secretgoal::isShowOver()) || (gGoalFrames >= 230 && gZoneAct < 0) || transit::isGone() || gGoalFrames >= 900; }
		bool isArriving()						{ return gToArrive || (gGoalFrames == 0 && transit::isRunning()); }
		const Score& getScore()					{ return gScore; }

		News takeNews()
		{
			if (gNews.empty())
				return News::NONE;
			const News news = gNews.front();
			gNews.erase(gNews.begin());
			return news;
		}

		void onControls()
		{
			if (!gRunning || emu().readMemory8(0xfffff600) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)		// global.level_started
				return;
			keepColorsInStep();
			if (gHasHiddenGoal)
			{
				if (gOtherFoundIt)
					secretgoal::onOtherFound();
				gOtherFoundIt = false;
				secretgoal::updateTogether((int)liverace::getView().mTime);
			}
			if (!isMadeAct())
				return;
			const uint16 frameNumber = emu().readMemory16(0xfffffe04);
			if (frameNumber == gFrameNumber)
				return;
			gFrameNumber = frameNumber;
			madezone::update();
			if (gToArrive)
			{
				gToArrive = false;
				transit::arrive(gTransit, madezone::getStartX());
			}
			transit::update();
			++gRunFrames;
			if (gGoalFrames > 0)
			{
				++gGoalFrames;
				if (gZoneAct < 0)
					return;
				if (gGoalFrames == LEAVES_FRAME - 20)
				{
					// To the next act, and in the next one it goes on with the same
					gTransit = transit::pick(gSeed + 1, gLastTransit);
					gLastTransit = (int)gTransit;
					transit::prepare(gTransit);
				}
				if (gGoalFrames >= LEAVES_FRAME && !gHasLeft && ((pranktools::isOnGround() && !pranktools::isRolling()) || gGoalFrames > LEAVES_FRAME + 140))
				{
					gHasLeft = true;
					transit::leave(gTransit);
				}
				return;
			}
			if (transit::isRunning())
				return;
			updateBoss();
			const uint8 state = emu().readMemory8(0xffffb005);
			if (state >= 0x02 && state < 0x06 && madezone::isAtGate(emu().readMemory16(0xffffb010)))
			{
				gGoalFrames = 1;
				madezone::onGate();
				emu().writeMemory8(0xfffffe1e, 0);		// The time stops
				AudioOut::instance().playAudioDirect(0xb8, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				AudioOut::instance().playAudioDirect(0x29, AudioOut::SoundRegType::JINGLE, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
			}
		}

		void onStarted()
		{
			gNumRings = getRingsLeft();
			if (gHasHiddenGoal)
				secretgoal::startTogether();
		}

		bool hasHiddenGoal()  { return gRunning && gHasHiddenGoal; }

		void onOtherPosition(const Vec2i& position)
		{
			if (gRunning && gHasHiddenGoal)
				secretgoal::setOther(position);
		}

		void onReady(race::Session& session)
		{
			gHasLast = false;
			session.accessMyState().mWorld = getWorldChecksum();
		}

		void onFrame(race::Session& session, bool levelRunning)
		{
			if (!gRunning)
				return;
			++gOwnFrames;
			if (!levelRunning)
			{
				gRunFrames = 0;
				if (gBossBegun)
				{
					// It waits there again, with the hits it had left
					madeboss::clear();
					gBossBegun = false;
					gBossBeaten = 0;
				}
				gHasLast = false;			// Everything's there again afterwards
				gBossHits.clear();
				return;						// The other one's news can wait
			}
			checkWorld(session);
			if (gRingsToKeep >= 0)
			{
				pranktools::changeRings(gRingsToKeep - (int)emu().readMemory16(0xfffffe20));
				gRingsToKeep = -1;
			}
			// First what happened here, then what comes from the other side: like this, nothing is sent back to where it came from
			if (!gIsDifferent)
			{
				if (gHasLast)
				{
					lookAround(session);
					lookAtBoss(session);
				}
				else
					restoreWorld();
			}
			takeEvents(session);
			if (gHasHiddenGoal && !gGoalTold && secretgoal::isFound())
			{
				gGoalTold = true;
				addEvent(session, KIND_GOAL_FOUND);
			}
			hitBoss();
			updatePosts(session);
			remember();
		}

		void onFrameDrawn()
		{
			if (!isMadeAct())
				return;
			madezone::draw();
			if (gBossBegun)
				madeboss::draw();
			transit::draw();
		}

		// Both take the clock of the one who's ahead. Small differences are only the time the news takes
		void onOtherFrame(uint32 number)
		{
			const uint32 DELAY = 12;
			const int ahead = std::max((int)(number + DELAY) - (int)gOwnFrames, 0);
			if (std::abs(ahead - gClockShift) > 14)
				gClockShift = ahead;
		}

		void render(Drawer& drawer, int width, int height)
		{
			if (gHasHiddenGoal)
				secretgoal::renderTogether(drawer, width, height);
			if (!isMadeAct())
				return;
			const int pictureTop = (height - VideoOut::instance().getScreenHeight()) / 2;
			if (gBossBegun)
				madeboss::render(drawer, width, height, pictureTop);
			transit::render(drawer, width, height, pictureTop);
		}

		bool isPastTheirPost(const race::Session& session)
		{
			return (int)emu().readMemory16(0xffffb010) > getPostPosition(session.getTheirState()).x + 200;
		}

		bool canCatchUp(const race::Session& session)
		{
			return gRunning && !gIsDifferent && gGoalFrames == 0 && gRingsToKeep < 0 && session.getTheirState().mPostNumber > gOwnPost && emu().readMemory8(0xffffb005) == 0x02;
		}

		void catchUp(const race::Session& session)
		{
			if (!canCatchUp(session))
				return;
			writePost(session.getTheirState());
			gOwnPost = session.getTheirState().mPostNumber;
			gRingsToKeep = emu().readMemory16(0xfffffe20);
			RMX_LOG_INFO("Co-op: on to star post " << (int)gOwnPost << ", with " << gRingsToKeep << " rings");
			Game::instance().restartAtCheckpoint();
		}
	}
}

#endif
