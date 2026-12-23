/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: sending data to another player nearby and getting theirs, by local wireless (like Download Play - no
*	Internet needed). Used for swapping Time Attack ghosts and for the Team Challenge.
*	Both players start it at about the same time; the consoles take turns looking for each other's little network and opening
*	one of their own until they meet, then exchange one block of data each ("BlobExchange") and part again.
*	Swapping postcards (N3DSPostcardSwap) has its own, older way of doing this, for a single message.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace nearby
	{
		// What it's for: only two consoles looking for the same find each other
		enum class Kind : uint8_t
		{
			GHOST = 1,
			TEAM = 2
		};

		static const size_t MAX_BLOB_SIZE = 1024 * 1024;

		// Both sides of exchanging a block of data over a connection that can lose, repeat or reorder packets: data goes out in
		// small numbered pieces, the other side tells which ones it has, and the missing ones get sent again. No network code
		// in here (see the host test); times are in milliseconds.
		class BlobExchange
		{
		public:
			static const size_t HEADER_SIZE = 36;
			static const size_t PIECE_SIZE = 1024;

		public:
			BlobExchange(Kind kind, uint64_t myId, const std::vector<uint8_t>& myBlob);

			void onPacket(const uint8_t* data, size_t size, uint64_t now);
			void collectPackets(uint64_t now, int maxPieces, std::vector<std::vector<uint8_t>>& outPackets);

			inline bool hasReceived() const						{ return mReceivedAll; }
			inline bool isDelivered() const						{ return mDelivered; }
			inline const std::vector<uint8_t>& getReceived() const	{ return mReceived; }
			inline uint64_t getPartnerId() const				{ return mPartnerId; }
			inline uint64_t getLastProgressTime() const			{ return mLastProgress; }		// When something new arrived last, 0 for never
			float getProgress() const;		// 0.0 to 1.0, both directions

		private:
			std::vector<uint8_t> makePacket(uint8_t type, uint32_t blobSize, uint32_t blobHash, size_t index, size_t count, const uint8_t* payload, size_t payloadSize) const;

		private:
			Kind mKind;
			uint64_t mMyId = 0;

			// Sending
			std::vector<uint8_t> mBlob;
			uint32_t mBlobHash = 0;
			std::vector<uint8_t> mPieceArrived;		// Per piece: the partner has it
			std::vector<uint64_t> mPieceSent;		// Per piece: when it was sent last, 0 for never
			size_t mNextPiece = 0;
			size_t mNumArrived = 0;
			bool mDelivered = false;

			// Receiving
			uint64_t mPartnerId = 0;
			std::vector<uint8_t> mReceived;
			uint32_t mReceivedHash = 0;
			std::vector<uint8_t> mPieceReceived;
			size_t mNumReceived = 0;
			bool mReceivedAll = false;
			bool mAckNeeded = false;
			uint64_t mLastAck = 0;
			uint64_t mLastProgress = 0;
		};

		struct Request
		{
			Kind mKind = Kind::GHOST;
			uint64_t mMyId = 0;					// The journal's swap ID
			std::string mMyName;				// Shown to the other player
			std::vector<uint8_t> mBlob;
			uint64_t mOnlyPartner = 0;			// Only this one (like today's team partner), 0 for anyone
			std::string mOnlyPartnerName;
		};

		enum class Phase
		{
			IDLE,
			SEARCHING,		// Looking for the other console (and letting it find this one)
			EXCHANGING,		// Connected, sending and receiving
			DONE			// See mSuccess and mMessage
		};

		struct Status
		{
			Phase mPhase = Phase::IDLE;
			bool mSuccess = false;
			std::string mMessage;			// What went wrong, for the player
			std::string mPartnerName;
			uint64_t mPartnerId = 0;
			float mProgress = 0.0f;			// While exchanging
			int mSecondsLeft = 0;			// While searching
		};

		void start(const Request& request);
		void stop();				// Cancels; waits for the thread to end (a moment)
		Status getStatus();
		std::vector<uint8_t> getReceived();		// After a success: the other's data (not checked, except for having arrived unchanged)
		bool isRunning();
	}
}

#endif
