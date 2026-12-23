/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge - every day a random act with three wild modifiers, the same for everyone. As many tries
*	as it takes; once beaten, the next one comes tomorrow.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>


namespace n3ds
{
	namespace chaos
	{
		static const uint32_t REWARD_XP = 100;		// As much as the first four daily challenges together, and more than a medal level
		static const uint32_t REWARD_VOUCHERS = 1;
		static const uint32_t SUPER_REWARD_XP = 300;
		static const uint32_t SUPER_REWARD_VOUCHERS = 3;

		enum class Modifier : uint8_t
		{
			// How things move
			MOON_GRAVITY = 0,
			TURBO,
			ICE,
			WIND,
			HICCUPS,			// Jumps all by himself now and then
			// What's after you
			ONE_HIT,
			EGG_ROBOS,
			SHADOW,
			RING_TIMER,			// The rings run out, and then it's over
			ROBOTNIK,			// Flies in and throws the items from Competition mode
			// What went wrong
			UPSIDE_DOWN,
			MIRROR_WORLD,
			MIRROR_CONTROLS,
			DISCO,
			LIGHTS_OUT,
			_NUM
		};
		static const int NUM_KINDS = 3;
		static const int MODIFIERS_PER_KIND = 5;
		static const int NUM_MODIFIERS = 3;			// One of each kind, so they never get in each other's way
		static const int NUM_SUPER_MODIFIERS = 5;	// The Super challenge: three dangers at once
		static const int SUPER_EVERY_DAYS = 12;		// One Super challenge in each 12 days, on any one of them

		struct Daily
		{
			uint32_t mDate = 0;			// YYYYMMDD
			uint8_t mZone = 0;			// In the game's numbering
			uint8_t mAct = 0;
			bool mIsSuper = false;
			int mNumModifiers = NUM_MODIFIERS;
			Modifier mModifiers[NUM_SUPER_MODIFIERS] = { Modifier::MOON_GRAVITY, Modifier::ONE_HIT, Modifier::DISCO, Modifier::_NUM, Modifier::_NUM };		// In the order of their kinds
			uint32_t mTries = 0;		// Today
			bool mBeaten = false;		// Today
			uint32_t mTotalBeaten = 0;	// Ever
			uint32_t mStreak = 0;		// Days in a row, as of the last one beaten
			uint32_t mLastBeaten = 0;	// YYYYMMDD

			inline uint32_t getXp() const		{ return mIsSuper ? SUPER_REWARD_XP : REWARD_XP; }
			inline uint32_t getVouchers() const	{ return mIsSuper ? SUPER_REWARD_VOUCHERS : REWARD_VOUCHERS; }
			inline bool has(Modifier modifier) const
			{
				for (int k = 0; k < mNumModifiers; ++k)
				{
					if (mModifiers[k] == modifier)
						return true;
				}
				return false;
			}
		};

		const Daily& get();			// Today's
		void addTry();
		bool beat(uint32_t date);	// Of the day the try was started on (it may be past midnight by now); true if this gave the reward
		void save();				// Writes the file if something changed; also called at exit

		const char* getName(Modifier modifier);		// Like "Moon gravity"
		const char* getHint(Modifier modifier);		// Like "Jump twice as high"
	}
}

#endif
