/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what's in the wardrobe of "Eggspionage", and the levels that open it. All of it is drawn in the code. Hats are only
*	for the looks, the game itself doesn't know about them. No 3DS code in here (see the host test).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS) || defined(N3DS_HOST_TEST)

#include <cstdint>
#include <string>


namespace n3ds
{
	namespace spygame
	{
		struct Record;

		namespace hats
		{
			enum Hat : uint8_t
			{
				NONE = 0,
				PARTY, FLOWER, CONE, GAMER, PROPELLER, CHEF, STRAW, EGGSHELL, DETECTIVE, HEADPHONES, CAPTAIN, NEST, TOPHAT, COWBOY, MUSHROOM, SANTA, PIRATE, WIZARD, HALO, CROWN, GOGGLES,
				GARLIC, SPARK,				// These two have their own rules
				NUM_HATS
			};
			static const int MAX_SIZE = 32;

			struct Info
			{
				const char* mName;
				const char* mText;
				int mLevel;					// 0 for a secret
				int mWidth;
				int mHeight;
				int mDepth;					// How far its lower end is below the place where a hat's band sits. Less than 0 for something that floats
				int mShift;					// And how far its middle is in front of it
				bool mTurns;				// Whether it's the other way around for somebody who looks to the left. Not with something to read on it
				bool mMoves;				// Has a second picture
			};
			const Info& getInfo(int hat);
			void paint(int hat, int frame, uint32_t* outPixels);		// ABGR8888, "width" x "height"

			bool isUnlocked(int hat, const Record& record, int month);
			std::string getHint(int hat);		// How to get there
			uint8_t getForCpu(uint32_t seed, int seat);		// Some of the CPUs like hats as well. The same on all consoles

			// The levels
			int getLevel(uint32_t xp);
			uint32_t getXpFor(int level);		// All in all
			static const int MAX_LEVEL = 99;
		}
	}
}

#endif
