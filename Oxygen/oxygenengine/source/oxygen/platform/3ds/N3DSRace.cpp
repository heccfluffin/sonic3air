/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a live race of two consoles over local wireless (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSRace.h"
#include "oxygen/platform/3ds/N3DSFriends.h"

#include <3ds.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <atomic>


namespace n3ds
{
	namespace race
	{
		namespace
		{
			// Packets: 0 magic, 4 version, 5 kind, 6 phase, 7 character, 8 sender's ID, 16 the race's number, 20 packet count, 24 time,
			// 28 finish (0 for not yet), 32 countdown (0xffff for none), 34 zone and act, 36 index of the first frame, 40 number of
			// frames, 44 hash of everything (with zero here), 48 frames (9 bytes each)
			const uint8_t MAGIC[4] = { 'S', '3', 'N', 'B' };
			const uint8_t VERSION = 1;
			const uint8_t KIND_RACE = 4;			// See the kinds in N3DSFriends
			// The look of a character from a mod has packets of its own, which builds before b134 leave alone: 0 to 5 and 8 to 16 as above,
			// 20 which one it is and its name, 35 its colors, 44 hash
			const uint8_t KIND_LOOK = 5;
			// Co-op (from b153 on): 0 to 5 and 8 to 20 as above, with a packet count of its own, 6 flags, 7 the last star post's number,
			// 24 how many events were confirmed before the first one in here, 28 how many of the other side's have arrived, 32 the
			// act's checksum, 36 number of events, 44 hash, 48 what's saved at the star post, 80 events (5 bytes each)
			const uint8_t KIND_TEAM = 6;
			const size_t TEAM_HEADER_SIZE = 48 + TeamState::POST_SIZE;
			const size_t EVENT_SIZE = 5;
			const size_t HEADER_SIZE = 48;
			const size_t FRAME_SIZE = 9;

			void put(uint8_t* data, uint64_t value, int bytes)	{ for (int k = 0; k < bytes; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			uint64_t read(const uint8_t* data, int bytes)		{ uint64_t value = 0; for (int k = 0; k < bytes; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			uint32_t getHash(const uint8_t* data, size_t size)		// FNV-1a, with the hash itself as zero
			{
				uint32_t hash = 2166136261u;
				for (size_t k = 0; k < size; ++k)
					hash = (hash ^ ((k >= 44 && k < 48) ? 0 : data[k])) * 16777619u;
				return hash;
			}
		}


		Session::Session(bool isHost, uint64_t myId, uint64_t partner, uint32_t number, uint8_t character) :
			mIsHost(isHost), mMyId(myId), mPartner(partner), mNumber(number), mCharacter(character)
		{
		}

		void Session::setReady(uint64_t now)
		{
			if (mPhase == PHASE_LOADING)
				mPhase = PHASE_READY;
			setGoTime(now);
		}

		void Session::setGoTime(uint64_t now)
		{
			// The host sets the time for both
			if (mIsHost && mPhase == PHASE_READY && mTheirPhase == PHASE_READY && mGoAt == 0)
				mGoAt = now + COUNTDOWN;
		}

		void Session::go()
		{
			if (mPhase == PHASE_READY)
				mPhase = PHASE_RACING;
		}

		void Session::addFrame(const Frame& frame, uint16_t zoneAndAct)
		{
			if (mPhase != PHASE_RACING && mPhase != PHASE_FINISHED)
				return;
			if (mPhase == PHASE_RACING)
				++mTime;
			Numbered numbered;
			numbered.mIndex = ++mNumFrames;
			numbered.mFrame = frame;
			mMyFrames.push_back(numbered);
			if (mMyFrames.size() > FRAMES_PER_PACKET)
				mMyFrames.erase(mMyFrames.begin());
			mMyZoneAndAct = zoneAndAct;
		}

		void Session::addWaiting(uint32_t frames)
		{
			if (mPhase == PHASE_RACING)
				mTime += frames;
		}

		void Session::finish()
		{
			if (mPhase != PHASE_RACING)
				return;
			mPhase = PHASE_FINISHED;
			mFinish = std::max<uint32_t>(mTime, 1);
		}

		void Session::leave()
		{
			mPhase = PHASE_LEFT;
		}

		void Session::addEvent(const Event& event)
		{
			if (mIsTeam)
				mMyEvents.push_back(event);
		}

		bool Session::takeEvent(Event& outEvent)
		{
			if (mTheirEvents.empty())
				return false;
			outEvent = mTheirEvents.front();
			mTheirEvents.erase(mTheirEvents.begin());
			return true;
		}

		void Session::nextRound()
		{
			Session next(mIsHost, mMyId, mPartner, mNumber, mCharacter);
			next.mLook = mLook;
			next.mIsTeam = mIsTeam;
			next.mRound = mRound + 1;
			next.mPacketCount = mPacketCount;
			next.mTeamCount = mTeamCount;
			next.mTheirCharacter = mTheirCharacter;
			next.mTheirLook = mTheirLook;
			next.mTheirPacketCount = mTheirPacketCount;
			next.mTheirTeamCount = mTheirTeamCount;
			next.mLastHeard = mLastHeard;
			if (mTheirPhase == PHASE_LEFT)
				next.mTheirPhase = PHASE_LEFT;
			*this = next;
		}

		bool Session::isRightRound(uint32_t number, uint64_t now)
		{
			const uint32_t round = number - mNumber;
			if (round == mRound)
				return true;
			// One of them is always a bit earlier in the next act, that's still the same connection
			if (mIsTeam && round < MAX_ROUNDS)
			{
				mLastHeard = std::max<uint64_t>(now, 1);
				if (round == mRound + 1)
					mOtherMovedOn = true;
			}
			return false;
		}

		std::vector<uint8_t> Session::makeTeamPacket()
		{
			std::vector<uint8_t> data;
			if (!mIsTeam)
				return data;
			const size_t numEvents = std::min<size_t>(mMyEvents.size(), EVENTS_PER_PACKET);
			data.resize(TEAM_HEADER_SIZE + numEvents * EVENT_SIZE, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			data[5] = KIND_TEAM;
			data[6] = mMyState.mFlags;
			data[7] = mMyState.mPostNumber;
			put(&data[8], mMyId, 8);
			put(&data[16], mNumber + mRound, 4);
			put(&data[20], ++mTeamCount, 4);
			put(&data[24], mConfirmed, 4);
			put(&data[28], mNumTheirEvents, 4);
			put(&data[32], mMyState.mWorld, 4);
			data[36] = (uint8_t)numEvents;
			memcpy(&data[48], mMyState.mPost, TeamState::POST_SIZE);
			for (size_t k = 0; k < numEvents; ++k)
			{
				uint8_t* out = &data[TEAM_HEADER_SIZE + k * EVENT_SIZE];
				out[0] = mMyEvents[k].mKind;
				put(&out[1], mMyEvents[k].mValue, 2);
				put(&out[3], mMyEvents[k].mExtra, 2);
			}
			put(&data[44], getHash(data.data(), data.size()), 4);
			return data;
		}

		void Session::onTeamPacket(const uint8_t* data, size_t size)
		{
			const uint32_t count = (uint32_t)read(&data[20], 4);
			if (count <= mTheirTeamCount)
				return;			// An old one that took its time
			mTheirTeamCount = count;
			mTheirState.mFlags = data[6];
			mTheirState.mPostNumber = data[7];
			mTheirState.mWorld = (uint32_t)read(&data[32], 4);
			memcpy(mTheirState.mPost, &data[48], TeamState::POST_SIZE);

			// What the other side has by now doesn't have to be sent again
			const uint32_t arrived = (uint32_t)read(&data[28], 4);
			if (arrived > mConfirmed && arrived - mConfirmed <= mMyEvents.size())
			{
				mMyEvents.erase(mMyEvents.begin(), mMyEvents.begin() + (arrived - mConfirmed));
				mConfirmed = arrived;
			}

			const uint32_t before = (uint32_t)read(&data[24], 4);
			for (uint32_t k = 0; k < data[36]; ++k)
			{
				if (before + k != mNumTheirEvents)
					continue;			// This one is known already
				const uint8_t* in = &data[TEAM_HEADER_SIZE + k * EVENT_SIZE];
				Event event;
				event.mKind = in[0];
				event.mValue = (uint16_t)read(&in[1], 2);
				event.mExtra = (uint16_t)read(&in[3], 2);
				mTheirEvents.push_back(event);
				++mNumTheirEvents;
			}
		}

		std::vector<uint8_t> Session::makePacket(uint64_t now)
		{
			std::vector<uint8_t> data(HEADER_SIZE + mMyFrames.size() * FRAME_SIZE, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			data[5] = KIND_RACE;
			data[6] = mPhase;
			data[7] = mCharacter;
			put(&data[8], mMyId, 8);
			put(&data[16], mNumber + mRound, 4);
			put(&data[20], ++mPacketCount, 4);
			put(&data[24], mTime, 4);
			put(&data[28], mFinish, 4);
			put(&data[32], (mIsHost && mGoAt != 0) ? std::min<uint64_t>((mGoAt > now) ? (mGoAt - now) : 0, 0xfffe) : 0xffff, 2);
			put(&data[34], mMyZoneAndAct, 2);
			put(&data[36], mMyFrames.empty() ? 0 : mMyFrames.front().mIndex, 4);
			data[40] = (uint8_t)mMyFrames.size();
			for (size_t k = 0; k < mMyFrames.size(); ++k)
			{
				const Frame& frame = mMyFrames[k].mFrame;
				uint8_t* out = &data[HEADER_SIZE + k * FRAME_SIZE];
				put(&out[0], frame.mX, 2);
				put(&out[2], frame.mY, 2);
				put(&out[4], frame.mSprite, 2);
				out[6] = frame.mRotation;
				out[7] = frame.mFlags;
				out[8] = frame.mDirection;
			}
			put(&data[44], getHash(data.data(), data.size()), 4);
			return data;
		}

		std::vector<uint8_t> Session::makeLookPacket()
		{
			std::vector<uint8_t> data;
			if (!mLook.isSet())
				return data;
			data.resize(HEADER_SIZE, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			data[5] = KIND_LOOK;
			put(&data[8], mMyId, 8);
			put(&data[16], mNumber, 4);
			mLook.packName(&data[20]);
			mLook.packColors(&data[35]);
			put(&data[44], getHash(data.data(), data.size()), 4);
			return data;
		}

		void Session::onPacket(const uint8_t* data, size_t size, uint64_t now)
		{
			if (size == HEADER_SIZE && memcmp(data, MAGIC, 4) == 0 && data[4] == VERSION && data[5] == KIND_LOOK)
			{
				if ((uint32_t)read(&data[44], 4) == getHash(data, size) && read(&data[8], 8) == mPartner && (uint32_t)read(&data[16], 4) == mNumber)
					mTheirLook = Look::unpack(&data[20], &data[35]);
				return;
			}
			if (size >= TEAM_HEADER_SIZE && memcmp(data, MAGIC, 4) == 0 && data[4] == VERSION && data[5] == KIND_TEAM)
			{
				if (mIsTeam && data[36] <= EVENTS_PER_PACKET && size == TEAM_HEADER_SIZE + (size_t)data[36] * EVENT_SIZE && (uint32_t)read(&data[44], 4) == getHash(data, size) &&
					read(&data[8], 8) == mPartner && isRightRound((uint32_t)read(&data[16], 4), now))
					onTeamPacket(data, size);
				return;
			}
			if (size < HEADER_SIZE || memcmp(data, MAGIC, 4) != 0 || data[4] != VERSION || data[5] != KIND_RACE || data[6] >= NUM_PHASES ||
				data[40] > FRAMES_PER_PACKET || size != HEADER_SIZE + (size_t)data[40] * FRAME_SIZE || (uint32_t)read(&data[44], 4) != getHash(data, size))
				return;
			if (read(&data[8], 8) != mPartner)
				return;
			if (!isRightRound((uint32_t)read(&data[16], 4), now))
			{
				if (mIsTeam && data[6] == PHASE_LEFT && (uint32_t)read(&data[16], 4) - mNumber < MAX_ROUNDS)
					mTheirPhase = PHASE_LEFT;		// That counts in any round
				return;
			}
			const uint32_t packetCount = (uint32_t)read(&data[20], 4);
			if (packetCount <= mTheirPacketCount || mTheirPhase == PHASE_LEFT)
				return;			// An old one that took its time
			mTheirPacketCount = packetCount;
			mLastHeard = std::max<uint64_t>(now, 1);
			mTheirPhase = data[6];
			mTheirCharacter = data[7];
			mTheirTime = (uint32_t)read(&data[24], 4);
			if (mTheirFinish == 0)
				mTheirFinish = (uint32_t)read(&data[28], 4);
			mTheirZoneAndAct = (uint16_t)read(&data[34], 2);

			const uint32_t countdown = (uint32_t)read(&data[32], 2);
			if (!mIsHost && countdown != 0xffff)
			{
				// The packet that was on its way for the shortest time is the closest to the truth
				const uint64_t goAt = now + countdown;
				if (mGoAt == 0 || goAt < mGoAt)
					mGoAt = goAt;
			}
			setGoTime(now);

			const uint32_t first = (uint32_t)read(&data[36], 4);
			for (size_t k = 0; k < data[40]; ++k)
			{
				Numbered numbered;
				numbered.mIndex = first + (uint32_t)k;
				if (numbered.mIndex <= mTheirLastIndex || numbered.mIndex == 0)
					continue;
				const uint8_t* in = &data[HEADER_SIZE + k * FRAME_SIZE];
				numbered.mFrame.mX = (uint16_t)read(&in[0], 2);
				numbered.mFrame.mY = (uint16_t)read(&in[2], 2);
				numbered.mFrame.mSprite = (uint16_t)read(&in[4], 2);
				numbered.mFrame.mRotation = in[6];
				numbered.mFrame.mFlags = in[7];
				numbered.mFrame.mDirection = in[8];
				mTheirLastIndex = numbered.mIndex;
				mTheirFrames.push_back(numbered);
			}
			if (mTheirFrames.size() > 180)		// This console didn't show any for seconds
				mTheirFrames.erase(mTheirFrames.begin(), mTheirFrames.end() - 180);
		}

		int Session::getCountdown(uint64_t now) const
		{
			if (mGoAt == 0)
				return -1;
			return (now >= mGoAt) ? 0 : (int)(mGoAt - now);
		}

		Outcome Session::getOutcome() const
		{
			if (mFinish != 0 && mTheirFinish != 0)
				return (mFinish < mTheirFinish) ? Outcome::WON : (mFinish > mTheirFinish) ? Outcome::LOST : Outcome::DRAW;
			if (mFinish != 0)
				return (mTheirTime > mFinish || mTheirPhase == PHASE_LEFT) ? Outcome::WON : Outcome::NONE;
			if (mTheirFinish != 0)
				return (mTime > mTheirFinish || mPhase == PHASE_LEFT) ? Outcome::LOST : Outcome::NONE;
			return (mTheirPhase == PHASE_LEFT && mPhase == PHASE_RACING) ? Outcome::WON : Outcome::NONE;
		}

		bool Session::getNextFrame(Frame& outFrame, uint16_t& outZoneAndAct, uint32_t& outIndex)
		{
			const uint32_t DELAY = 9;			// Three packets, so a lost one doesn't show
			if (mPlayIndex == 0)
			{
				if (mTheirLastIndex < DELAY)
					return false;
				mPlayIndex = std::max<uint32_t>(mTheirLastIndex - DELAY, 1);
			}
			else
			{
				// Catching up if there's too much waiting, and not running ahead if there's nothing
				const uint32_t waiting = (mTheirLastIndex > mPlayIndex) ? (mTheirLastIndex - mPlayIndex) : 0;
				if (waiting > 90)
					mPlayIndex = mTheirLastIndex - DELAY;
				else if (waiting > 24)
					mPlayIndex += 2;
				else if (waiting > 0)
					++mPlayIndex;
			}
			size_t passed = 0;
			while (passed < mTheirFrames.size() && mTheirFrames[passed].mIndex <= mPlayIndex)
				mShown = mTheirFrames[passed++];
			mTheirFrames.erase(mTheirFrames.begin(), mTheirFrames.begin() + passed);
			if (mShown.mIndex == 0)
				return false;
			outFrame = mShown.mFrame;
			outZoneAndAct = mTheirZoneAndAct;
			outIndex = mShown.mIndex;
			return true;
		}


#if !defined(N3DS_HOST_TEST)
		namespace
		{
			const uint32_t WLAN_COMM_ID = 0x53334e42;		// The same as N3DSNearby's and N3DSFriends'
			const char PASSPHRASE[] = "Sonic 3 A.I.R. 3DS live race";
			const uint8_t DATA_CHANNEL = 1;
			const uint32_t SHARED_MEMORY_SIZE = 0x8000;
			const uint32_t RECEIVE_BUFFER_SIZE = 0x4000;
			const size_t BEACON_SIZE = 60;
			const uint64_t SEARCH_TIME = 45 * 1000;
			const uint64_t PACKET_EVERY = 50;

			LightLock gLock;
			bool gLockReady = false;
			Session gSession;					// With the lock
			std::string gProblem;				// This one, too
			Request gRequest;
			std::atomic<LinkState> gState(LinkState::OFF);
			std::atomic<bool> gRunning(false);
			std::atomic<bool> gEnding(false);

			void prepare()
			{
				if (!gLockReady)
				{
					LightLock_Init(&gLock);
					gLockReady = true;
				}
			}

			struct Locked
			{
				Locked()  { LightLock_Lock(&gLock); }
				~Locked() { LightLock_Unlock(&gLock); }
			};

			void fail(const std::string& problem)
			{
				RMX_LOG_INFO("Race: " << problem);
				{
					Locked lock;
					gProblem = problem;
				}
				gState = LinkState::FAILED;
			}

			// The host waits here for the other console
			bool host(udsBindContext& bindContext, uint64_t deadline, uint32_t& lastResult)
			{
				udsNetworkStruct network;
				udsGenerateDefaultNetworkStruct(&network, WLAN_COMM_ID, 0, 2);
				const Result result = udsCreateNetwork(&network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, DATA_CHANNEL, RECEIVE_BUFFER_SIZE);
				if (R_FAILED(result))
				{
					RMX_LOG_INFO("Race: creating a network failed with " << rmx::hexString((uint32_t)result, 8));
					lastResult = (uint32_t)result;
					return false;
				}
				std::vector<uint8_t> beacon(BEACON_SIZE, 0);
				memcpy(&beacon[0], MAGIC, 4);
				beacon[4] = VERSION;
				beacon[5] = KIND_RACE;
				put(&beacon[8], gRequest.mMyId, 8);
				put(&beacon[16], gRequest.mPartner, 8);
				memcpy(&beacon[24], gRequest.mMyName.data(), std::min<size_t>(gRequest.mMyName.size(), 31));
				put(&beacon[56], gRequest.mNumber, 4);
				udsSetApplicationData(beacon.data(), beacon.size());
				while (!gEnding && friends::getTime() < deadline)
				{
					udsConnectionStatus status;
					if (R_SUCCEEDED(udsGetConnectionStatus(&status)) && status.total_nodes >= 2)
						return true;
					svcSleepThread(50 * 1000 * 1000);
				}
				udsDestroyNetwork();
				udsUnbind(&bindContext);
				return false;
			}

			bool join(udsBindContext& bindContext, uint32_t& lastResult)
			{
				const size_t scanBufferSize = 0x4000;
				void* scanBuffer = malloc(scanBufferSize);
				if (nullptr == scanBuffer)
					return false;
				memset(scanBuffer, 0, scanBufferSize);
				udsNetworkScanInfo* networks = nullptr;
				size_t totalNetworks = 0;
				bool joined = false;
				Result result = udsScanBeacons(scanBuffer, scanBufferSize, &networks, &totalNetworks, WLAN_COMM_ID, 0, nullptr, false);
				if (R_FAILED(result))
				{
					lastResult = (uint32_t)result;
					svcSleepThread(300 * 1000 * 1000);
				}
				for (size_t k = 0; k < totalNetworks && !joined && !gEnding; ++k)
				{
					uint8_t beacon[BEACON_SIZE] = { 0 };
					size_t size = 0;
					if (R_FAILED(udsGetNetworkStructApplicationData(&networks[k].network, beacon, sizeof(beacon), &size)) || size < BEACON_SIZE || memcmp(beacon, MAGIC, 4) != 0 ||
						beacon[4] != VERSION || beacon[5] != KIND_RACE || read(&beacon[8], 8) != gRequest.mPartner || (uint32_t)read(&beacon[56], 4) != gRequest.mNumber)
						continue;
					result = udsConnectNetwork(&networks[k].network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, UDS_BROADCAST_NETWORKNODEID, UDSCONTYPE_Client, DATA_CHANNEL, RECEIVE_BUFFER_SIZE);
					joined = R_SUCCEEDED(result);
					if (!joined)
					{
						lastResult = (uint32_t)result;
						RMX_LOG_INFO("Race: joining failed with " << rmx::hexString((uint32_t)result, 8));
					}
				}
				free(networks);
				free(scanBuffer);
				return joined;
			}

			void run()
			{
				const friends::WirelessHold hold;		// Only one can use it at a time
				const Result result = (Result)friends::startRadio(SHARED_MEMORY_SIZE);
				if (R_FAILED(result))
				{
					fail(friends::describeProblem((uint32_t)result));
					return;
				}

				const uint64_t deadline = friends::getTime() + SEARCH_TIME;
				udsBindContext bindContext;
				uint32_t lastResult = 0;
				bool connected = false;
				for (int tries = 0; !connected && !gEnding && friends::getTime() < deadline; ++tries)
				{
					if (tries > 0)
						svcSleepThread(200 * 1000 * 1000);
					connected = gRequest.mIsHost ? host(bindContext, deadline, lastResult) : join(bindContext, lastResult);
				}
				if (!connected)
				{
					udsExit();
					if (gEnding)
						gState = LinkState::OFF;
					else
						fail((lastResult != 0) ? friends::describeProblem(lastResult) : std::string("The other 3DS never showed up."));
					return;
				}
				RMX_LOG_INFO("Race: connected as the " << (gRequest.mIsHost ? "host" : "guest"));

				std::vector<uint8_t> buffer(UDS_DATAFRAME_MAXSIZE);
				const uint64_t start = friends::getTime();
				uint64_t nextPacket = 0;
				uint64_t nextLook = 0;
				uint32_t numSent = 0;
				uint32_t numReceived = 0;
				int goodbyes = 0;
				while (goodbyes < 6)
				{
					bool lost = false;
					while (true)
					{
						size_t size = 0;
						u16 sender = 0;
						if (R_FAILED(udsPullPacket(&bindContext, buffer.data(), buffer.size(), &size, &sender)) || size == 0)
							break;
						++numReceived;
						Locked lock;
						gSession.onPacket(buffer.data(), size, friends::getTime());
					}

					const uint64_t now = friends::getTime();
					if (now >= nextPacket)
					{
						nextPacket = std::max(nextPacket + PACKET_EVERY, now + PACKET_EVERY / 2);
						std::vector<uint8_t> packet;
						std::vector<uint8_t> lookPacket;
						std::vector<uint8_t> teamPacket;
						{
							Locked lock;
							if (now >= nextLook)
							{
								lookPacket = gSession.makeLookPacket();
								nextLook = now + 1000;
							}
							if (gEnding)
								gSession.leave();
							packet = gSession.makePacket(now);
							teamPacket = gSession.makeTeamPacket();
							lost = gSession.isLost(now) || (!gSession.isConnected() && now >= start + Session::LOST_AFTER);
							if (gSession.isConnected() && gState == LinkState::CONNECTING)
								gState = LinkState::CONNECTED;
						}
						udsSendTo(UDS_BROADCAST_NETWORKNODEID, DATA_CHANNEL, UDS_SENDFLAG_Default, packet.data(), packet.size());
						if (!teamPacket.empty())
							udsSendTo(UDS_BROADCAST_NETWORKNODEID, DATA_CHANNEL, UDS_SENDFLAG_Default, teamPacket.data(), teamPacket.size());
						if (!lookPacket.empty())
							udsSendTo(UDS_BROADCAST_NETWORKNODEID, DATA_CHANNEL, UDS_SENDFLAG_Default, lookPacket.data(), lookPacket.size());
						++numSent;
						if (gEnding)
							++goodbyes;		// A few of them, some could get lost
					}
					if (lost)
						break;
					svcSleepThread(8 * 1000 * 1000);
				}
				if (gRequest.mIsHost)
					udsDestroyNetwork();
				else
					udsDisconnectNetwork();
				udsUnbind(&bindContext);
				udsExit();
				RMX_LOG_INFO("Race: over after " << (uint32_t)((friends::getTime() - start) / 1000) << " s, " << numSent << " packets sent, " << numReceived << " received");
				if (gEnding)
					gState = LinkState::OFF;
				else
					fail("The connection was lost.");
			}

			void threadFunc(void*)
			{
				run();
				gRunning = false;
			}
		}

		void start(const Request& request)
		{
			prepare();
			stop();
			gRequest = request;
			{
				Locked lock;
				gSession = Session(request.mIsHost, request.mMyId, request.mPartner, request.mNumber, request.mCharacter);
				gSession.setLook(request.mLook);
				if (request.mIsTeam)
					gSession.setTeam();
				gProblem.clear();
			}
			gEnding = false;
			gState = LinkState::CONNECTING;
			gRunning = true;
			// More important than the others that use the wireless, but the game comes first
			s32 mainPriority = 0x30;
			svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
			const s32 priority = std::min<s32>(mainPriority + 1, 0x3f);
			Thread thread = threadCreate(threadFunc, nullptr, 0x8000, priority, 1, true);
			if (nullptr == thread)
				thread = threadCreate(threadFunc, nullptr, 0x8000, priority, -2, true);
			if (nullptr == thread)
			{
				gRunning = false;
				fail("Couldn't start local wireless.");
			}
		}

		void end()
		{
			gEnding = true;
		}

		void stop()
		{
			gEnding = true;
			for (int k = 0; k < 1000 && gRunning; ++k)		// Up to 5 seconds
				svcSleepThread(5 * 1000 * 1000);
		}

		bool isRunning()
		{
			return gRunning;
		}

		LinkState getLinkState()
		{
			return gState;
		}

		std::string getProblem()
		{
			prepare();
			Locked lock;
			return gProblem;
		}

		LockedSession::LockedSession()
		{
			prepare();
			LightLock_Lock(&gLock);
		}

		LockedSession::~LockedSession()
		{
			LightLock_Unlock(&gLock);
		}

		Session* LockedSession::operator->()
		{
			return &gSession;
		}
#endif
	}
}

#endif
