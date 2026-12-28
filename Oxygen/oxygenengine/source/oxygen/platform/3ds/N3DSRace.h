/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a live race of two consoles over local wireless. Each one plays its own game; what goes over the air, 20 times a
*	second, is where the character is, how long they've been racing, and whether they got to the end.
*	The co-op mode uses the same: there it's also what happened in the act (a ring is gone, a badnik is destroyed), as numbered events
*	that get sent until the other side has confirmed them, so both worlds stay the same no matter which packets get lost.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace race
	{
		// The character in one frame of the game, as the other console draws it
		struct Frame
		{
			uint16_t mX = 0;
			uint16_t mY = 0;
			uint16_t mSprite = 0;
			uint8_t mRotation = 0;
			uint8_t mFlags = 0;
			uint8_t mDirection = 0;
		};

		enum class Outcome : uint8_t { NONE = 0, WON, LOST, DRAW };

		// Only for co-op: something that happens once
		struct Event
		{
			uint8_t mKind = 0;			// See "n3ds::coop"
			uint16_t mValue = 0;
			uint16_t mExtra = 0;
		};

		// Also only for co-op: what's always sent as it is right now
		struct TeamState
		{
			static const size_t POST_SIZE = 32;
			uint8_t mFlags = 0;
			uint8_t mPostNumber = 0;				// The star post touched last, 0 for none
			uint8_t mPost[POST_SIZE] = { 0 };		// What the game has saved there
			uint32_t mWorld = 0;					// A checksum of the act, 0 for not known yet
		};

		// One side of a race. The times that count are in frames of the game, so nobody loses because of a console that's a bit slower.
		// No 3DS code in here (see the host test); "now" is in milliseconds, and packets can get lost, doubled or come late.
		class Session
		{
		public:
			static const uint64_t COUNTDOWN = 3600;			// Until "go", once both are there
			static const uint64_t LOST_AFTER = 10 * 1000;	// Nothing heard for this long
			static const size_t FRAMES_PER_PACKET = 12;		// Each frame goes out about four times
			static const size_t MAX_PACKET_SIZE = 48 + FRAMES_PER_PACKET * 9;
			static const size_t EVENTS_PER_PACKET = 40;
			static const uint32_t MAX_ROUNDS = 1000;

		public:
			Session() {}
			Session(bool isHost, uint64_t myId, uint64_t partner, uint32_t number, uint8_t character);

			// What this console does
			inline void setLook(const Look& look)	{ mLook = look; }	// Of a character from a mod
			void setReady(uint64_t now);		// The act is loaded
			void go();
			void addFrame(const Frame& frame, uint16_t zoneAndAct);		// Each frame after "go"
			void addWaiting(uint32_t frames);	// The game stood still that long, but the clock runs on
			void finish();
			void leave();

			// Co-op. The rounds are the acts one after another, with everything else from the start again
			inline void setTeam()						{ mIsTeam = true; }
			inline bool isTeam() const					{ return mIsTeam; }
			void addEvent(const Event& event);
			bool takeEvent(Event& outEvent);			// The other one's: each one once, and in the right order
			inline TeamState& accessMyState()			{ return mMyState; }
			inline const TeamState& getTheirState() const	{ return mTheirState; }
			inline uint32_t getRound() const			{ return mRound; }
			void nextRound();
			inline bool hasOtherMovedOn() const			{ return mOtherMovedOn; }	// Is in the next round already
			std::vector<uint8_t> makeTeamPacket();		// Empty in a race

			std::vector<uint8_t> makePacket(uint64_t now);
			std::vector<uint8_t> makeLookPacket();		// Empty without a look. It has to go out every now and then
			void onPacket(const uint8_t* data, size_t size, uint64_t now);

			int getCountdown(uint64_t now) const;		// In milliseconds; 0 for "go", -1 as long as someone's still loading
			inline bool isConnected() const				{ return mLastHeard != 0; }
			bool isLost(uint64_t now) const				{ return mLastHeard != 0 && now >= mLastHeard + LOST_AFTER; }
			inline bool hasOtherLeft() const			{ return mTheirPhase == PHASE_LEFT; }
			inline uint8_t getOtherCharacter() const	{ return mTheirCharacter; }
			inline const Look& getOtherLook() const		{ return mTheirLook; }
			inline uint32_t getTime() const				{ return mTime; }
			inline uint32_t getFinish() const			{ return mFinish; }				// 0 for not there yet
			inline uint32_t getOtherFinish() const		{ return mTheirFinish; }
			Outcome getOutcome() const;		// Can be clear before both are there: once one took longer than the other one's time

			// The other one's next frame, a bit in the past so they come smoothly; false if there's nothing to show yet.
			// Call it once in each frame of the game
			bool getNextFrame(Frame& outFrame, uint16_t& outZoneAndAct, uint32_t& outIndex);

		private:
			enum Phase : uint8_t { PHASE_LOADING = 0, PHASE_READY, PHASE_RACING, PHASE_FINISHED, PHASE_LEFT, NUM_PHASES };
			struct Numbered
			{
				uint32_t mIndex = 0;
				Frame mFrame;
			};

		private:
			void setGoTime(uint64_t now);
			void onTeamPacket(const uint8_t* data, size_t size);
			bool isRightRound(uint32_t number, uint64_t now);

		private:
			bool mIsHost = false;
			uint64_t mMyId = 0;
			uint64_t mPartner = 0;
			uint32_t mNumber = 0;
			uint8_t mCharacter = 0;
			Look mLook;

			uint8_t mPhase = PHASE_LOADING;
			uint32_t mTime = 0;
			uint32_t mFinish = 0;
			uint32_t mNumFrames = 0;
			std::vector<Numbered> mMyFrames;		// The latest ones
			uint16_t mMyZoneAndAct = 0;
			uint32_t mPacketCount = 0;

			uint8_t mTheirPhase = PHASE_LOADING;
			uint8_t mTheirCharacter = 0;
			Look mTheirLook;
			uint32_t mTheirTime = 0;
			uint32_t mTheirFinish = 0;
			uint32_t mTheirPacketCount = 0;
			uint16_t mTheirZoneAndAct = 0;
			uint64_t mLastHeard = 0;
			uint64_t mGoAt = 0;						// 0 for not known yet

			std::vector<Numbered> mTheirFrames;		// Not shown yet
			uint32_t mTheirLastIndex = 0;
			uint32_t mPlayIndex = 0;				// 0 for not started yet (the first frame is number 1)
			Numbered mShown;

			bool mIsTeam = false;
			uint32_t mRound = 0;
			bool mOtherMovedOn = false;
			TeamState mMyState;
			TeamState mTheirState;
			std::vector<Event> mMyEvents;			// Not confirmed yet
			uint32_t mConfirmed = 0;				// How many of them were before those
			std::vector<Event> mTheirEvents;		// Not taken yet
			uint32_t mNumTheirEvents = 0;			// Ever
			uint32_t mTeamCount = 0;
			uint32_t mTheirTeamCount = 0;
		};

		struct Request
		{
			bool mIsHost = false;
			uint64_t mMyId = 0;
			std::string mMyName;
			uint64_t mPartner = 0;
			uint32_t mNumber = 0;			// Agreed on, see N3DSRaceTalk
			uint8_t mCharacter = 0;			// 1 Sonic, 2 Tails, 3 Knuckles
			Look mLook;						// Of a character from a mod, then it's Sonic to those who don't know it
			bool mIsTeam = false;			// Co-op
		};

		enum class LinkState : uint8_t
		{
			OFF = 0,
			CONNECTING,
			CONNECTED,
			FAILED			// Never found each other, or lost each other; see "getProblem"
		};

		void start(const Request& request);
		void end();				// Tells the other side that this one's leaving and disconnects, in the background
		void stop();			// The same, but waits for it (at exit)
		bool isRunning();
		LinkState getLinkState();
		std::string getProblem();

		// The session of the running race, not to be used by the wireless thread at the same time
		struct LockedSession
		{
			LockedSession();
			~LockedSession();
			Session* operator->();
		};
	}
}

#endif
