/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: exchanging data with another player nearby, by local wireless (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSNearby.h"
#include "oxygen/platform/3ds/N3DSFriends.h"

#include <3ds.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>


namespace n3ds
{
	namespace nearby
	{
		namespace
		{
			const uint8_t MAGIC[4] = { 'S', '3', 'N', 'B' };
			const uint8_t VERSION = 1;
			const uint8_t TYPE_PIECE = 1;
			const uint8_t TYPE_ACK = 2;

			const uint64_t RESEND_AFTER = 300;		// A piece the partner didn't confirm by then gets sent again
			const uint64_t ACK_EVERY = 40;			// While pieces are coming in
			const uint64_t ACK_IDLE = 250;			// Also without anything new, as confirmations can get lost too

			// Little-endian
			void put16(uint8_t* data, uint32_t value)	{ for (int k = 0; k < 2; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			void put32(uint8_t* data, uint32_t value)	{ for (int k = 0; k < 4; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			void put64(uint8_t* data, uint64_t value)	{ for (int k = 0; k < 8; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			uint32_t get16(const uint8_t* data)			{ return (uint32_t)data[0] | ((uint32_t)data[1] << 8); }
			uint32_t get32(const uint8_t* data)			{ uint32_t value = 0; for (int k = 0; k < 4; ++k) value |= (uint32_t)data[k] << (k * 8); return value; }
			uint64_t get64(const uint8_t* data)			{ uint64_t value = 0; for (int k = 0; k < 8; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			uint32_t getHash(const uint8_t* data, size_t size, uint32_t hash = 2166136261u)		// FNV-1a
			{
				for (size_t k = 0; k < size; ++k)
					hash = (hash ^ data[k]) * 16777619u;
				return hash;
			}

			// Packet: 0 magic, 4 version, 5 kind, 6 type, 8 sender ID, 16 size and 20 hash of the block it's about, 24 piece index,
			// 26 number of pieces, 28 payload size, 32 hash of the whole packet (with zero here), 36 payload
			uint32_t getPacketHash(const uint8_t* data, size_t size)
			{
				static const uint8_t ZERO[4] = { 0, 0, 0, 0 };
				return getHash(data + 36, size - 36, getHash(ZERO, 4, getHash(data, 32)));
			}
		}


		BlobExchange::BlobExchange(Kind kind, uint64_t myId, const std::vector<uint8_t>& myBlob) :
			mKind(kind), mMyId(myId), mBlob(myBlob)
		{
			mBlobHash = getHash(mBlob.data(), mBlob.size());
			const size_t numPieces = (mBlob.size() + PIECE_SIZE - 1) / PIECE_SIZE;
			mPieceArrived.resize(numPieces, 0);
			mPieceSent.resize(numPieces, 0);
		}

		std::vector<uint8_t> BlobExchange::makePacket(uint8_t type, uint32_t blobSize, uint32_t blobHash, size_t index, size_t count, const uint8_t* payload, size_t payloadSize) const
		{
			std::vector<uint8_t> packet(HEADER_SIZE + payloadSize, 0);
			memcpy(&packet[0], MAGIC, 4);
			packet[4] = VERSION;
			packet[5] = (uint8_t)mKind;
			packet[6] = type;
			put64(&packet[8], mMyId);
			put32(&packet[16], blobSize);
			put32(&packet[20], blobHash);
			put16(&packet[24], (uint32_t)index);
			put16(&packet[26], (uint32_t)count);
			put16(&packet[28], (uint32_t)payloadSize);
			if (payloadSize > 0)
				memcpy(&packet[HEADER_SIZE], payload, payloadSize);
			put32(&packet[32], getPacketHash(packet.data(), packet.size()));
			return packet;
		}

		void BlobExchange::onPacket(const uint8_t* data, size_t size, uint64_t now)
		{
			if (size < HEADER_SIZE || memcmp(data, MAGIC, 4) != 0 || data[4] != VERSION || data[5] != (uint8_t)mKind || size != HEADER_SIZE + get16(&data[28]) ||
				get32(&data[32]) != getPacketHash(data, size))
				return;
			const uint64_t sender = get64(&data[8]);
			if (sender == mMyId || (mPartnerId != 0 && sender != mPartnerId))
				return;

			const uint32_t blobSize = get32(&data[16]);
			const uint32_t blobHash = get32(&data[20]);
			const size_t index = get16(&data[24]);
			const size_t count = get16(&data[26]);
			const uint8_t* payload = &data[HEADER_SIZE];
			const size_t payloadSize = size - HEADER_SIZE;

			if (data[6] == TYPE_PIECE)
			{
				// The first piece to arrive (whichever it is) tells how much there is
				if (blobSize == 0 || blobSize > MAX_BLOB_SIZE || count != (blobSize + PIECE_SIZE - 1) / PIECE_SIZE || index >= count ||
					payloadSize != std::min<size_t>(PIECE_SIZE, blobSize - index * PIECE_SIZE))
					return;
				if (mPieceReceived.empty())
				{
					mPartnerId = sender;
					mReceived.resize(blobSize);
					mReceivedHash = blobHash;
					mPieceReceived.resize(count, 0);
				}
				else if (blobSize != mReceived.size() || blobHash != mReceivedHash)
				{
					return;
				}

				mAckNeeded = true;
				if (mPieceReceived[index] == 0)
				{
					memcpy(&mReceived[index * PIECE_SIZE], payload, payloadSize);
					mPieceReceived[index] = 1;
					++mNumReceived;
					mLastProgress = now;
					if (mNumReceived == mPieceReceived.size())
					{
						if (getHash(mReceived.data(), mReceived.size()) == mReceivedHash)
						{
							mReceivedAll = true;
						}
						else
						{
							// Can't really happen, with each packet checked already: everything again
							std::fill(mPieceReceived.begin(), mPieceReceived.end(), 0);
							mNumReceived = 0;
						}
					}
				}
			}
			else if (data[6] == TYPE_ACK)
			{
				// One bit for each piece of this side's block that arrived there
				if (blobSize != mBlob.size() || blobHash != mBlobHash || count != mPieceArrived.size() || payloadSize < (count + 7) / 8)
					return;
				mPartnerId = sender;
				for (size_t k = 0; k < count; ++k)
				{
					if ((payload[k / 8] & (1 << (k % 8))) != 0 && mPieceArrived[k] == 0)
					{
						mPieceArrived[k] = 1;
						++mNumArrived;
						mLastProgress = now;
					}
				}
				mDelivered = (mNumArrived == mPieceArrived.size());
			}
		}

		void BlobExchange::collectPackets(uint64_t now, int maxPieces, std::vector<std::vector<uint8_t>>& outPackets)
		{
			// What arrived here
			if (!mPieceReceived.empty() && now >= mLastAck + (mAckNeeded ? ACK_EVERY : ACK_IDLE))
			{
				std::vector<uint8_t> bits((mPieceReceived.size() + 7) / 8, 0);
				for (size_t k = 0; k < mPieceReceived.size(); ++k)
				{
					if (mPieceReceived[k] != 0)
						bits[k / 8] |= (uint8_t)(1 << (k % 8));
				}
				outPackets.push_back(makePacket(TYPE_ACK, (uint32_t)mReceived.size(), mReceivedHash, 0, mPieceReceived.size(), bits.data(), bits.size()));
				mLastAck = now;
				mAckNeeded = false;
			}

			// The next pieces that aren't there yet, going round
			for (size_t tries = 0; tries < mPieceArrived.size() && maxPieces > 0 && !mDelivered; ++tries)
			{
				const size_t index = mNextPiece;
				mNextPiece = (mNextPiece + 1) % mPieceArrived.size();
				if (mPieceArrived[index] != 0 || (mPieceSent[index] != 0 && now < mPieceSent[index] + RESEND_AFTER))
					continue;
				const size_t position = index * PIECE_SIZE;
				outPackets.push_back(makePacket(TYPE_PIECE, (uint32_t)mBlob.size(), mBlobHash, index, mPieceArrived.size(), &mBlob[position], std::min(PIECE_SIZE + 0, mBlob.size() - position)));
				mPieceSent[index] = std::max<uint64_t>(now, 1);
				--maxPieces;
			}
		}

		float BlobExchange::getProgress() const
		{
			const float sent = mPieceArrived.empty() ? 1.0f : ((float)mNumArrived / (float)mPieceArrived.size());
			const float received = mPieceReceived.empty() ? 0.0f : ((float)mNumReceived / (float)mPieceReceived.size());
			return (sent + received) * 0.5f;
		}


#if !defined(N3DS_HOST_TEST)
		namespace
		{
			const uint32_t WLAN_COMM_ID = 0x53334e42;		// This game's own ID for local wireless ("S3NB"), not the postcards'
			const char PASSPHRASE[] = "Sonic 3 A.I.R. 3DS nearby link";
			const uint8_t DATA_CHANNEL = 1;
			const int SEARCH_SECONDS = 60;
			const size_t APPDATA_SIZE = 56;			// In the network's beacon: magic, version, kind, the host's ID, the only partner it wants, and its name
			const uint32_t SHARED_MEMORY_SIZE = 0x10000;
			const uint32_t RECEIVE_BUFFER_SIZE = 0x8000;
			const int PIECES_PER_ROUND = 3;			// Every 10 ms, so up to 300 KB per second; the receive buffer holds about 20

			struct Shared
			{
				LightLock mLock;
				Status mStatus;
				std::vector<uint8_t> mReceived;
			};
			Shared gShared;
			bool gSharedReady = false;
			volatile bool gStopRequested = false;
			volatile bool gThreadRunning = false;
			Request gRequest;			// Set by "start", for the thread

			struct Locked
			{
				Locked()  { LightLock_Lock(&gShared.mLock); }
				~Locked() { LightLock_Unlock(&gShared.mLock); }
			};

			struct Beacon
			{
				uint64_t mId = 0;
				uint64_t mOnlyPartner = 0;
				std::string mName;
			};

			uint64_t nowMs()
			{
				return svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000);
			}

			std::vector<uint8_t> makeAppData()
			{
				std::vector<uint8_t> appData(APPDATA_SIZE, 0);
				memcpy(&appData[0], MAGIC, 4);
				appData[4] = VERSION;
				appData[5] = (uint8_t)gRequest.mKind;
				put64(&appData[8], gRequest.mMyId);
				put64(&appData[16], gRequest.mOnlyPartner);
				memcpy(&appData[24], gRequest.mMyName.data(), std::min<size_t>(gRequest.mMyName.size(), 31));
				return appData;
			}

			bool readAppData(const uint8_t* appData, size_t size, Beacon& outBeacon)
			{
				if (size < APPDATA_SIZE || memcmp(appData, MAGIC, 4) != 0 || appData[4] != VERSION || appData[5] != (uint8_t)gRequest.mKind)
					return false;
				outBeacon.mId = get64(&appData[8]);
				outBeacon.mOnlyPartner = get64(&appData[16]);
				char name[32] = { 0 };
				memcpy(name, &appData[24], 31);
				outBeacon.mName = name;
				return true;
			}

			void finish(bool success, const std::string& message)
			{
				Locked lock;
				gShared.mStatus.mPhase = Phase::DONE;
				gShared.mStatus.mSuccess = success;
				gShared.mStatus.mMessage = message;
			}

			// Connected: true once this side has everything
			bool exchange(udsBindContext& bindContext, BlobExchange& blobExchange)
			{
				{
					Locked lock;
					gShared.mStatus.mPhase = Phase::EXCHANGING;
					gShared.mStatus.mProgress = 0.0f;
				}
				const uint64_t start = nowMs();
				std::vector<uint8_t> buffer(UDS_DATAFRAME_MAXSIZE);
				std::vector<std::vector<uint8_t>> packets;
				uint64_t completeSince = 0;
				while (!gStopRequested)
				{
					while (true)
					{
						size_t size = 0;
						u16 sender = 0;
						if (R_FAILED(udsPullPacket(&bindContext, buffer.data(), buffer.size(), &size, &sender)) || size == 0)
							break;
						blobExchange.onPacket(buffer.data(), size, nowMs());
					}

					const uint64_t now = nowMs();
					packets.clear();
					blobExchange.collectPackets(now, PIECES_PER_ROUND, packets);
					for (const std::vector<uint8_t>& packet : packets)
						udsSendTo(UDS_BROADCAST_NETWORKNODEID, DATA_CHANNEL, UDS_SENDFLAG_Default, packet.data(), packet.size());
					{
						Locked lock;
						gShared.mStatus.mProgress = blobExchange.getProgress();
					}

					if (blobExchange.hasReceived() && blobExchange.isDelivered())
					{
						// Both have everything; a moment longer, so the last confirmations get through to the other side
						if (completeSince == 0)
							completeSince = now;
						if (now >= completeSince + 800)
							break;
					}
					// Nothing new for a while: the other one is gone (maybe with everything it needed)
					if (now >= std::max(start, blobExchange.getLastProgressTime()) + 6000)
						break;
					svcSleepThread(10 * 1000 * 1000);
				}
				return blobExchange.hasReceived();
			}

			void run()
			{
				const friends::WirelessHold hold;		// Only one can use it at a time
				Result result = udsInit(SHARED_MEMORY_SIZE, nullptr);
				if (R_FAILED(result))
				{
					RMX_LOG_INFO("Nearby: udsInit failed with " << rmx::hexString(result, 8));
					finish(false, "Local wireless isn't available. Is wireless communication turned on?");
					return;
				}

				const uint64_t deadline = nowMs() + SEARCH_SECONDS * 1000;
				const size_t scanBufferSize = 0x4000;
				void* scanBuffer = malloc(scanBufferSize);
				const std::vector<uint8_t> appData = makeAppData();
				uint32_t random = (uint32_t)(gRequest.mMyId ^ svcGetSystemTick());
				int failures = 0;
				std::string busyName;			// Someone was there, but wants another partner
				bool sawOther = false;			// Someone was there, but isn't the partner wanted here
				bool connected = false;
				bool isHost = false;
				Beacon partner;
				udsBindContext bindContext;

				while (!gStopRequested && nowMs() < deadline && !connected && failures < 6 && nullptr != scanBuffer)
				{
					{
						Locked lock;
						gShared.mStatus.mPhase = Phase::SEARCHING;
						gShared.mStatus.mSecondsLeft = (int)((deadline - nowMs() + 999) / 1000);
					}

					// Look for the other console's network...
					udsNetworkScanInfo* networks = nullptr;
					size_t totalNetworks = 0;
					memset(scanBuffer, 0, scanBufferSize);
					result = udsScanBeacons(scanBuffer, scanBufferSize, &networks, &totalNetworks, WLAN_COMM_ID, 0, nullptr, false);
					if (R_FAILED(result))
					{
						++failures;
						RMX_LOG_INFO("Nearby: scanning failed with " << rmx::hexString(result, 8));
						svcSleepThread(300 * 1000 * 1000);
					}
					for (size_t k = 0; k < totalNetworks && !connected && !gStopRequested; ++k)
					{
						uint8_t data[APPDATA_SIZE] = { 0 };
						size_t size = 0;
						Beacon beacon;
						if (R_FAILED(udsGetNetworkStructApplicationData(&networks[k].network, data, sizeof(data), &size)) || !readAppData(data, size, beacon) || beacon.mId == gRequest.mMyId)
							continue;
						if (gRequest.mOnlyPartner != 0 && beacon.mId != gRequest.mOnlyPartner)
						{
							sawOther = true;
							continue;
						}
						if (beacon.mOnlyPartner != 0 && beacon.mOnlyPartner != gRequest.mMyId)
						{
							busyName = beacon.mName;
							continue;
						}
						result = udsConnectNetwork(&networks[k].network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, UDS_BROADCAST_NETWORKNODEID, UDSCONTYPE_Client, DATA_CHANNEL, RECEIVE_BUFFER_SIZE);
						if (R_SUCCEEDED(result))
						{
							connected = true;
							partner = beacon;
							RMX_LOG_INFO("Nearby: joined " << beacon.mName << "'s network");
						}
						else
						{
							RMX_LOG_INFO("Nearby: joining failed with " << rmx::hexString(result, 8));
						}
					}
					free(networks);
					if (connected || gStopRequested)
						break;

					// ...and if there's none, open one for a moment (a random time, so two consoles don't keep doing the same)
					udsNetworkStruct network;
					udsGenerateDefaultNetworkStruct(&network, WLAN_COMM_ID, 0, 2);
					result = udsCreateNetwork(&network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, DATA_CHANNEL, RECEIVE_BUFFER_SIZE);
					if (R_FAILED(result))
					{
						++failures;
						RMX_LOG_INFO("Nearby: creating a network failed with " << rmx::hexString(result, 8));
						svcSleepThread(300 * 1000 * 1000);
						continue;
					}
					udsSetApplicationData(appData.data(), appData.size());
					random = random * 1103515245u + 12345u;
					const uint64_t hostUntil = nowMs() + 1500 + ((random >> 8) % 2500);
					while (!gStopRequested && nowMs() < hostUntil)
					{
						udsConnectionStatus status;
						if (R_SUCCEEDED(udsGetConnectionStatus(&status)) && status.total_nodes >= 2)
						{
							connected = true;
							isHost = true;
							RMX_LOG_INFO("Nearby: another console joined");
							break;
						}
						svcSleepThread(50 * 1000 * 1000);
					}
					if (!connected)
					{
						udsDestroyNetwork();
						udsUnbind(&bindContext);
					}
				}
				free(scanBuffer);

				BlobExchange blobExchange(gRequest.mKind, gRequest.mMyId, gRequest.mBlob);
				const uint64_t startExchange = nowMs();
				const bool complete = connected && !gStopRequested && exchange(bindContext, blobExchange);
				if (connected)
				{
					if (isHost)
						udsDestroyNetwork();
					else
						udsDisconnectNetwork();
					udsUnbind(&bindContext);
				}
				udsExit();

				if (gStopRequested)
				{
					finish(false, "Cancelled.");
				}
				else if (complete)
				{
					RMX_LOG_INFO("Nearby: sent " << gRequest.mBlob.size() << " bytes" << (blobExchange.isDelivered() ? "" : " (not confirmed)") << ", received " << blobExchange.getReceived().size() <<
								 " bytes in " << (int)(nowMs() - startExchange) << " ms");
					{
						// The host only learns who joined from their data, the name is in there too
						Locked lock;
						gShared.mStatus.mPartnerId = blobExchange.getPartnerId();
						gShared.mStatus.mPartnerName = partner.mName;
						gShared.mReceived = blobExchange.getReceived();
					}
					finish(true, std::string());
				}
				else if (connected)
					finish(false, "The connection was lost. Try again, a bit closer together.");
				else if (failures >= 6 || nullptr == scanBuffer)
					finish(false, "Local wireless isn't working right now. Is wireless communication turned on?");
				else if (sawOther)
					finish(false, "Someone is nearby, but not " + gRequest.mOnlyPartnerName + ", your partner for today.");
				else if (!busyName.empty())
					finish(false, busyName + " is nearby, but has a partner for today already.");
				else
					finish(false, "Nobody found. Both of you need to open this at the same time.");
			}

			void threadFunc(void*)
			{
				run();
				gThreadRunning = false;
			}
		}

		void start(const Request& request)
		{
			stop();
			if (!gSharedReady)
			{
				LightLock_Init(&gShared.mLock);
				gSharedReady = true;
			}
			{
				Locked lock;
				gShared.mStatus = Status();
				gShared.mReceived.clear();
				gShared.mStatus.mPhase = Phase::SEARCHING;
				gShared.mStatus.mSecondsLeft = SEARCH_SECONDS;
			}
			if (request.mBlob.empty() || request.mBlob.size() > MAX_BLOB_SIZE)
			{
				finish(false, "There's nothing to send, or it's too big.");
				return;
			}
			gRequest = request;

			gStopRequested = false;
			gThreadRunning = true;
			s32 mainPriority = 0x30;
			svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
			const s32 priority = std::min<s32>(mainPriority + 1, 0x3f);
			Thread thread = threadCreate(threadFunc, nullptr, 0x8000, priority, 1, true);
			if (nullptr == thread)
				thread = threadCreate(threadFunc, nullptr, 0x8000, priority, -2, true);
			if (nullptr == thread)
			{
				gThreadRunning = false;
				finish(false, "Couldn't start local wireless.");
			}
		}

		void stop()
		{
			if (!gThreadRunning)
				return;
			gStopRequested = true;
			for (int k = 0; k < 1000 && gThreadRunning; ++k)		// Up to 5 seconds (a scan in progress has to end first)
				svcSleepThread(5 * 1000 * 1000);
		}

		Status getStatus()
		{
			if (!gSharedReady)
				return Status();
			Locked lock;
			return gShared.mStatus;
		}

		std::vector<uint8_t> getReceived()
		{
			if (!gSharedReady)
				return std::vector<uint8_t>();
			Locked lock;
			return gShared.mReceived;
		}

		bool isRunning()
		{
			return gThreadRunning;
		}
#endif
	}
}

#endif
