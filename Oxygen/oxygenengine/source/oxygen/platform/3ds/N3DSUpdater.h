/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: looks for a newer build of the port, downloads it and installs it.
*
*	Every published build comes with an "update.txt" (see build/_3ds/make_update_info.py): its number, how large the files are, their
*	SHA-256, and what's new. That small file is all that gets loaded to look for an update. The player decides about the rest.
*	Nothing about the player or the console is sent, it's just downloading from GitHub.
*	As a .cia, the game installs the new one over itself, like FBI does, and starts again. As a .3dsx, it replaces its own file.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSWhatsNew.h"

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace updater
	{
		struct File
		{
			uint64_t mSize = 0;
			std::string mHash;			// SHA-256, 64 hex digits
		};

		struct Info
		{
			int mBuild = 0;
			std::string mLabel;			// Like "b139-1234567"
			File mCia;
			File m3dsx;
			std::vector<whatsnew::Entry> mNews;		// Of this build and some before, newest first
		};

		// "update.txt": "sonic3air-3ds update 1", then lines like "build=139" and "cia=<size> <hash>", then What's New in its own format
		bool parseInfo(const std::string& text, Info& outInfo);

		// "b139-1234567" and "v0.1.0-b139" are 139; 0 for builds without a number
		int getBuildNumber(const std::string& label);

		// What changed since the given build, newest first
		std::vector<whatsnew::Entry> getNewsSince(const Info& info, int build);

		class Sha256
		{
		public:
			Sha256();
			void add(const void* data, size_t size);
			std::string finish();		// In hex

		private:
			void addBlock(const uint8_t* block);

		private:
			uint32_t mState[8];
			uint8_t mBlock[64];
			size_t mFilled = 0;
			uint64_t mSize = 0;
		};

	#if !defined(N3DS_HOST_TEST)

		enum class Phase
		{
			IDLE,
			CONNECTING,			// Waiting for the Internet
			CHECKING,
			CHECKED,			// See "isAvailable"
			DOWNLOADING,
			VERIFYING,
			INSTALLING,			// Can't be stopped any more
			INSTALLED,			// The new build runs from the next start on
			FAILED
		};

		struct Status
		{
			Phase mPhase = Phase::IDLE;
			uint64_t mBytes = 0;		// Of the current phase
			uint64_t mTotalBytes = 0;
			std::string mError;
		};

		int getOwnBuild();
		bool isAvailable();				// A newer build is there, as far as known
		Info getInfo();					// Of that build
		uint64_t getDownloadSize();
		Status getStatus();

		// Once per frame. "mayCheck": now's a good time for the automatic look every few hours (in the main menu, and it's switched on)
		void update(bool mayCheck);
		bool needsInternet();			// Local wireless has to wait

		void lookSoon();				// At the next opportunity, there might be something
		void check();					// The player wants to know now
		void install();					// Downloads and installs the newest build
		void cancel();					// Not while it's installing
		void acknowledge();				// The player has seen the result

		bool canRestart();				// By itself: not as a .3dsx

		// After "INSTALLED": sets everything up so that ending the game starts the new build. False if the player has to start it
		bool prepareRestart();

		void requestStop();				// At the end of the game
		void stop();

	#endif
	}
}

#endif
