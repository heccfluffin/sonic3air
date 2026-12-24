/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: friends nearby and what they're playing, by local wireless (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSNearby.h"

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <atomic>


namespace n3ds
{
	namespace friends
	{
		namespace
		{
			// The start is the same as in N3DSNearby's beacons, with a kind of its own, so a single scan finds both:
			// 0 magic, 4 version, 5 kind, 8 ID; then 16 activity, 17 zone, 18 act, 19 characters, 20 medal level,
			// 24 name (31 and a zero), 56 today's team partner, 64 position in the rhythm
			const uint8_t MAGIC[4] = { 'S', '3', 'N', 'B' };
			const uint8_t VERSION = 1;
			const uint8_t KIND_NOTE = 3;
			const size_t NEARBY_SIZE = 56;		// Of N3DSNearby's

			void put(uint8_t* data, uint64_t value, int bytes)	{ for (int k = 0; k < bytes; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			uint64_t read(const uint8_t* data, int bytes)		{ uint64_t value = 0; for (int k = 0; k < bytes; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			std::string readName(const uint8_t* data)
			{
				// It comes from outside: only complete UTF-8 without control characters, and never empty
				std::string name;
				for (size_t k = 0; k < 31 && data[k] != 0; )
				{
					const uint8_t first = data[k];
					const size_t length = (first < 0x80) ? 1 : (first >= 0xc2 && first < 0xe0) ? 2 : (first >= 0xe0 && first < 0xf0) ? 3 : (first >= 0xf0 && first < 0xf5) ? 4 : 0;
					bool valid = (length > 0 && k + length <= 31 && first >= 0x20 && first != 0x7f);
					for (size_t i = 1; i < length && valid; ++i)
						valid = ((data[k + i] & 0xc0) == 0x80);
					if (!valid)
					{
						++k;
						continue;
					}
					name.append((const char*)&data[k], length);
					k += length;
				}
				return (name.find_first_not_of(' ') == std::string::npos) ? std::string("A player") : name;
			}
		}


		std::vector<uint8_t> makeNote(const Note& note)
		{
			std::vector<uint8_t> data(NOTE_SIZE, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			data[5] = KIND_NOTE;
			put(&data[8], note.mId, 8);
			data[16] = (uint8_t)note.mActivity;
			data[17] = note.mZone;
			data[18] = note.mAct;
			data[19] = note.mCharacters;
			put(&data[20], note.mMedalLevel, 2);
			memcpy(&data[24], note.mName.data(), std::min<size_t>(note.mName.size(), 31));
			put(&data[56], note.mTeamPartner, 8);
			put(&data[64], note.mRhythm, 4);
			return data;
		}

		bool readNote(const uint8_t* data, size_t size, Note& outNote)
		{
			if (size < NEARBY_SIZE || memcmp(data, MAGIC, 4) != 0 || data[4] != VERSION)
				return false;
			Note note;
			note.mId = read(&data[8], 8);
			note.mName = readName(&data[24]);
			if (note.mId == 0)
				return false;
			if (data[5] == KIND_NOTE)
			{
				if (size < NOTE_SIZE || data[16] >= (uint8_t)Activity::_NUM)
					return false;
				note.mActivity = (Activity)data[16];
				note.mZone = data[17];
				note.mAct = data[18];
				note.mCharacters = data[19];
				note.mMedalLevel = (uint16_t)read(&data[20], 2);
				note.mTeamPartner = read(&data[56], 8);
				note.mRhythm = (uint32_t)read(&data[64], 4);
				note.mHasRhythm = (note.mRhythm < Rhythm::PERIOD);
			}
			else if (data[5] == (uint8_t)nearby::Kind::GHOST || data[5] == (uint8_t)nearby::Kind::TEAM)
			{
				note.mActivity = (data[5] == (uint8_t)nearby::Kind::GHOST) ? Activity::SWAPPING_GHOSTS : Activity::FINDING_TEAM;
				note.mTeamPartner = read(&data[16], 8);
			}
			else
			{
				return false;
			}
			outNote = note;
			return true;
		}


		uint32_t Rhythm::getPosition(uint64_t clock) const
		{
			return (uint32_t)((clock + mOffset) % PERIOD);
		}

		bool Rhythm::isOnAir(uint64_t clock) const
		{
			return (getPosition(clock) < ON_AIR) || (clock < mOldUntil && (clock + mOldOffset) % PERIOD < ON_AIR);
		}

		void Rhythm::onNote(uint64_t myId, const Note& note, uint64_t clock)
		{
			// The lowest ID sets the rhythm. One that's gone for a while doesn't any more
			if (!note.mHasRhythm || note.mId >= myId)
				return;
			const bool leaderGone = (mLeader == 0 || clock < mLeaderSeen || clock > mLeaderSeen + List::NEARBY_TIME * 2);
			if (note.mId > mLeader && !leaderGone)
				return;
			mLeader = note.mId;
			mLeaderSeen = clock;
			const uint32_t offset = (uint32_t)((note.mRhythm + PERIOD - (uint32_t)(clock % PERIOD)) % PERIOD);
			const uint32_t change = (offset + PERIOD - mOffset) % PERIOD;
			if (change > 3000 && change < PERIOD - 3000)
			{
				mOldOffset = mOffset;
				mOldUntil = clock + PERIOD * 5 / 2;
			}
			mOffset = offset;
		}


		bool List::onNote(const Note& note, uint64_t now)
		{
			for (Friend& other : mFriends)
			{
				if (other.mNote.mId != note.mId)
					continue;
				const bool wasAway = !isNearby(other, now);
				const Note before = other.mNote;
				other.mNote = note;
				if (note.mActivity == Activity::SWAPPING_GHOSTS || note.mActivity == Activity::FINDING_TEAM)
				{
					other.mNote.mMedalLevel = before.mMedalLevel;		// Not in those beacons
					if (note.mActivity == Activity::SWAPPING_GHOSTS)
						other.mNote.mTeamPartner = before.mTeamPartner;
				}
				other.mLastSeen = now;
				return wasAway;
			}

			if (mFriends.size() >= MAX_FRIENDS)
			{
				// The one not seen for the longest makes room
				size_t oldest = 0;
				for (size_t k = 1; k < mFriends.size(); ++k)
				{
					if (mFriends[k].mLastSeen < mFriends[oldest].mLastSeen)
						oldest = k;
				}
				mFriends.erase(mFriends.begin() + oldest);
			}
			Friend other;
			other.mNote = note;
			other.mLastSeen = now;
			mFriends.push_back(other);
			return true;
		}

		void List::update(uint64_t now)
		{
			mFriends.erase(std::remove_if(mFriends.begin(), mFriends.end(), [now](const Friend& other) { return now >= other.mLastSeen + FORGET_TIME; }), mFriends.end());
			// In the order they came, so nobody jumps around under the cursor; only the ones who left go to the end
			std::stable_sort(mFriends.begin(), mFriends.end(), [now](const Friend& a, const Friend& b) { return isNearby(a, now) && !isNearby(b, now); });
		}


#if !defined(N3DS_HOST_TEST)
		namespace
		{
			const uint32_t WLAN_COMM_ID = 0x53334e42;		// The same as N3DSNearby's
			const char PASSPHRASE[] = "Sonic 3 A.I.R. 3DS notes, nobody joins";
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_friends.txt";
			const uint32_t SHARED_MEMORY_SIZE = 0x3000;		// Hardly any data arrives
			const uint32_t RECEIVE_BUFFER_SIZE = 0x1000;

			LightLock gLock;
			bool gLockReady = false;
			Note gMine;						// These three with the lock
			List gList;
			Rhythm gRhythm;

			bool gSettingsLoaded = false;
			std::atomic<bool> gVisible(false);
			std::atomic<bool> gPageOpen(false);
			std::atomic<bool> gBlocked(true);
			std::atomic<bool> gSuspended(false);		// HOME menu, or the lid is closed
			std::atomic<bool> gExit(false);
			std::atomic<bool> gThreadRunning(false);
			std::atomic<bool> gRadioOn(false);
			std::atomic<bool> gUnavailable(false);
			std::atomic<bool> gInternetOpen(true);		// Until the main thread says something else
			std::atomic<uint32_t> gLastResult(0);		// Of what failed last
			std::atomic<int> gHolds(0);
			aptHookCookie gAptHookCookie;

			struct Locked
			{
				Locked()  { LightLock_Lock(&gLock); }
				~Locked() { LightLock_Unlock(&gLock); }
			};

			void onAptEvent(APT_HookType hook, void*)
			{
				if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP)
					gSuspended = true;
				else if (hook == APTHOOK_ONRESTORE || hook == APTHOOK_ONWAKEUP)
					gSuspended = false;
				else if (hook == APTHOOK_ONEXIT)
					gExit = true;
			}

			bool isTimeForAir()
			{
				if (gExit || gBlocked || gSuspended || gHolds > 0)
					return false;
				if (gPageOpen)
					return true;
				if (!gVisible)
					return false;
				Locked lock;
				return gRhythm.isOnAir(osGetTime());
			}

			inline bool shouldBeOnAir()  { return !gInternetOpen && isTimeForAir(); }

			void scan(void* buffer, size_t bufferSize)
			{
				udsNetworkScanInfo* networks = nullptr;
				size_t totalNetworks = 0;
				memset(buffer, 0, bufferSize);
				if (R_FAILED(udsScanBeacons(buffer, bufferSize, &networks, &totalNetworks, WLAN_COMM_ID, 0, nullptr, false)))
					return;
				for (size_t k = 0; k < totalNetworks; ++k)
				{
					uint8_t data[NOTE_SIZE] = { 0 };
					size_t size = 0;
					Note note;
					if (R_FAILED(udsGetNetworkStructApplicationData(&networks[k].network, data, sizeof(data), &size)) || !readNote(data, std::min(size, sizeof(data)), note))
						continue;
					Locked lock;
					if (note.mId == gMine.mId)
						continue;
					gRhythm.onNote(gMine.mId, note, osGetTime());
					if (gList.onNote(note, getTime()))
						RMX_LOG_INFO("Friends: " << note.mName << " is nearby");
				}
				free(networks);
			}

			bool tell(uint32_t& random)
			{
				udsNetworkStruct network;
				udsBindContext bindContext;
				udsGenerateDefaultNetworkStruct(&network, WLAN_COMM_ID, 0, 2);
				const Result result = udsCreateNetwork(&network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, 1, RECEIVE_BUFFER_SIZE);
				if (R_FAILED(result))
				{
					RMX_LOG_INFO("Friends: creating a network failed with " << rmx::hexString(result, 8));
					gLastResult = (uint32_t)result;
					return false;
				}
				// For a random time, so two consoles don't keep telling and listening in step
				random = random * 1103515245u + 12345u;
				const uint64_t until = getTime() + 1200 + ((random >> 8) % 1800);
				std::vector<uint8_t> last;
				while (shouldBeOnAir() && getTime() < until)
				{
					Note mine;
					{
						Locked lock;
						mine = gMine;
						mine.mRhythm = gRhythm.getPosition(osGetTime());
					}
					const std::vector<uint8_t> data = makeNote(mine);
					if (data != last)
						udsSetApplicationData(data.data(), data.size());
					last = data;
					for (int k = 0; k < 5 && shouldBeOnAir(); ++k)
						svcSleepThread(50 * 1000 * 1000);
				}
				udsDestroyNetwork();
				udsUnbind(&bindContext);
				return true;
			}

			void threadFunc(void*)
			{
				const size_t scanBufferSize = 0x4000;
				void* scanBuffer = malloc(scanBufferSize);
				uint32_t random = (uint32_t)svcGetSystemTick();
				uint64_t retryAt = 0;
				while (!gExit && nullptr != scanBuffer)
				{
					if (getTime() < retryAt || !shouldBeOnAir())
					{
						svcSleepThread(100 * 1000 * 1000);
						continue;
					}

					gRadioOn = true;
					if (gHolds > 0)			// Someone came just in between
					{
						gRadioOn = false;
						continue;
					}
					const Result result = udsInit(SHARED_MEMORY_SIZE, nullptr);
					bool okay = R_SUCCEEDED(result);
					if (okay)
					{
						int failures = 0;
						while (shouldBeOnAir() && failures < 3)
						{
							scan(scanBuffer, scanBufferSize);
							if (!shouldBeOnAir())
								break;
							if (tell(random))
								failures = 0;
							else
								++failures;
						}
						okay = (failures < 3);
						udsExit();
					}
					else
					{
						RMX_LOG_INFO("Friends: udsInit failed with " << rmx::hexString(result, 8) << ", network state " << (int)OS_SharedConfig->network_state);
						gLastResult = (uint32_t)result;
					}
					gUnavailable = !okay;
					if (!okay)
						retryAt = getTime() + (isWirelessOff() ? 2 : 10) * 1000;		// Soon after it's switched on
					gRadioOn = false;
				}
				free(scanBuffer);
				gThreadRunning = false;
			}

			void loadSettings()
			{
				if (gSettingsLoaded)
					return;
				gSettingsLoaded = true;
				FILE* file = fopen(FILE_PATH, "r");
				if (nullptr != file)
				{
					char line[64];
					int value = 0;
					while (nullptr != fgets(line, sizeof(line), file))
					{
						if (sscanf(line, "visible=%d", &value) == 1)
							gVisible = (value != 0);
					}
					fclose(file);
				}
			}

			void prepare()
			{
				if (gLockReady)
					return;
				LightLock_Init(&gLock);
				gLockReady = true;
				aptHook(&gAptHookCookie, &onAptEvent, nullptr);
			}
		}

		uint64_t getTime()
		{
			return svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000);
		}

		bool isVisible()
		{
			loadSettings();
			return gVisible;
		}

		void setVisible(bool visible)
		{
			loadSettings();
			gVisible = visible;
			const std::string text = std::string("visible=") + (visible ? "1" : "0") + "\n";
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("Friends: could not save " << FILE_PATH);
			});
		}

		void update(const Note& mine, bool blocked)
		{
			prepare();
			loadSettings();
			{
				Locked lock;
				gMine = mine;
				gList.update(getTime());
			}
			gBlocked = blocked;

			// The thread starts with the first use
			if ((gVisible || gPageOpen) && !gThreadRunning && !gExit)
			{
				gThreadRunning = true;
				s32 mainPriority = 0x30;
				svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
				const s32 priority = std::min<s32>(mainPriority + 2, 0x3f);
				Thread thread = threadCreate(threadFunc, nullptr, 0x8000, priority, 1, true);
				if (nullptr == thread)
					thread = threadCreate(threadFunc, nullptr, 0x8000, priority, -2, true);
				if (nullptr == thread)
				{
					gThreadRunning = false;
					gUnavailable = true;
					gExit = true;		// No point in trying again each frame
				}
			}
		}

		void setPageOpen(bool open)
		{
			gPageOpen = open;
		}

		bool isPageOpen()
		{
			return gPageOpen;
		}

		bool isWirelessWanted()
		{
			return gLockReady && (gHolds > 0 || ((gVisible || gPageOpen) && isTimeForAir()));
		}

		void setInternetOpen(bool open)
		{
			gInternetOpen = open;
		}

		void stop()
		{
			gExit = true;
			for (int k = 0; k < 1000 && gThreadRunning; ++k)		// Up to 5 seconds (a scan in progress has to end first)
				svcSleepThread(5 * 1000 * 1000);
		}

		std::vector<Friend> getFriends()
		{
			if (!gLockReady)
				return std::vector<Friend>();
			Locked lock;
			return gList.getFriends();
		}

		bool isOnAir()
		{
			return gRadioOn;
		}

		bool isUnavailable()
		{
			return gUnavailable || (gPageOpen && gBlocked);		// Nothing the player opened himself blocks it on that page: it's Ghost Sync or the like
		}

		bool isWirelessOff()
		{
			return (OS_SharedConfig->network_state == 7);		// What the HOME Menu shows
		}

		std::string describeProblem(uint32_t result)
		{
			if (isWirelessOff())
				return "Wireless communication is turned off. Turn it on in the HOME Menu: the settings icon at the top left.";
			if (gInternetOpen)
				return "The game is using the Internet, and a 3DS can't do both at once. Is Ghost Sync on? It's in the Options.";
			return "Local wireless isn't working right now (error " + rmx::hexString(result, 8, "") + "). Is wireless communication turned on?";
		}

		std::string getProblem()
		{
			return describeProblem(gLastResult);
		}

		WirelessHold::WirelessHold()
		{
			++gHolds;
			for (int k = 0; k < 600 && (gRadioOn || gInternetOpen); ++k)		// Up to 6 seconds
				svcSleepThread(10 * 1000 * 1000);
		}

		WirelessHold::~WirelessHold()
		{
			--gHolds;
		}
#endif
	}
}

#endif
