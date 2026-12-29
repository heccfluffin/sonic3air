/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: characters from mods as guests in this port's own modes, like Eggspionage. Only a few pictures of each one get
*	cut out of the mod's sprite sheets and kept in a small file; nothing of the mod is run, and it doesn't have to be turned on. They can
*	also come without the mod, see "takePictures". No 3DS code in here except for the thread (see the host test).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace guests
	{
		enum FrameNumber { STAND = 0, DUCK, HURT, WALK, ROLL = WALK + 8, NUM_FRAMES = ROLL + 4 };
		static const int MAX_SIZE = 96;				// Of a picture, in each direction
		static const size_t MAX_GUESTS = 32;

		struct Frame
		{
			uint8_t mWidth = 0;
			uint8_t mHeight = 0;
			int16_t mOriginX = 0;
			int16_t mOriginY = 0;
			std::vector<uint8_t> mPixels;			// 0 is transparent
		};

		struct Info
		{
			uint32_t mId = 0;						// From the name, so "CREAM" is the same for two friends with different mods of her
			std::string mName;						// Like "CREAM"
			std::string mMod;						// Where it's from, and who made it
			std::string mAuthor;
			bool mIsBuiltIn = false;
			bool mWithoutMod = false;				// Only the pictures are here
		};

		struct Guest
		{
			Info mInfo;
			std::vector<uint32_t> mPalette;			// ABGR8888
			Frame mFrames[NUM_FRAMES];
		};

		// The mods folder has a look taken at it in the background, but only at what's new. Can be called often
		void refresh(const std::string& modsDirectory, const std::string& storeDirectory);
		void stop();								// Waits for that
		bool isBusy();
		std::vector<Info> getAll();					// Sorted by name
		bool load(uint32_t id, Guest& outGuest);

		// From a mod that's been unpacked somewhere else and won't be installed: only keeps the pictures. Returns how many characters there were
		// "source" is any number to find them again with, like the mod's on GameBanana, and the author is for those who don't have one in their files.
		// "outStored" has the names of the new ones: there's no second one of somebody who's there already
		int takePictures(const std::string& modDirectory, const std::string& storeDirectory, uint32_t source = 0, const std::string& author = std::string(), std::vector<std::string>* outStored = nullptr);
		void prepare(const std::string& storeDirectory);		// For the next two, if there hasn't been a "refresh" yet
		bool hasPictures(uint32_t source);
		void removePicturesFrom(uint32_t source);
		void removePictures(uint32_t id);			// Only for those without their mod

		// What somebody looks like: a guest, maybe in other colors and with another name then
		struct Look
		{
			uint32_t mGuest = 0;					// 0 for none
			uint8_t mDye = 0;						// 0 for the original
			Look() {}
			Look(uint32_t guest, uint8_t dye) : mGuest(guest), mDye(dye) {}
			inline bool operator==(const Look& other) const	{ return mGuest == other.mGuest && mDye == other.mDye; }
		};
		static const int NUM_DYES = 11;				// With the original
		static const int MAX_SEATS = 15;
		void dye(Guest& guest, int dye);			// Repaints what most of them has
		std::string getName(const Look& look, const std::string& original);		// Like "FREDERICK"
		const char* getColor(const Look& look);		// Like "orange". For a red one, there's no use in red: that's "black" then
		// Who comes along: everybody's own choice first, and then some of the CPUs, a different mix each time. The same seed means the same ones
		std::vector<Look> cast(const std::vector<Look>& humans, const std::vector<uint32_t>& known, uint32_t seed);

		// For the above, and the tests
		std::vector<Guest> readMod(const std::string& modDirectory);
		std::vector<uint8_t> pack(const Guest& guest);
		bool unpack(const uint8_t* data, size_t size, Guest& outGuest);
		std::string findName(const std::string& key, const std::string& modName);
		uint32_t getId(const std::string& name);
	}
}

#endif
