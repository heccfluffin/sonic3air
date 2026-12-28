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
		static const uint32_t REWARD_EMERALDS = 1;	// Seven of them can be put into a save, another way to go super than all those Blue Spheres
		static const uint32_t SUPER_REWARD_XP = 400;
		static const uint32_t SUPER_REWARD_EMERALDS = 0;		// It's about the XP
		static const uint32_t SUPER_REWARD_VOUCHERS = 3;

		enum class Modifier : uint8_t
		{
			// How things move
			MOON_GRAVITY = 0,
			TURBO,
			ICE,
			WIND,
			HICCUPS,			// Jumps all by himself now and then
			RUBBER_SOLES,		// Bounces off the ground
			SUGAR_RUSH,			// Keeps running
			FLAPPY,				// Jumps again in the air, like a bird that isn't good at it
			CANNONBALL,			// Rolling gets faster and faster
			// What's after you
			ONE_HIT,
			EGG_ROBOS,
			SHADOW,
			RING_TIMER,			// The rings run out, and then it's over
			ROBOTNIK,			// Flies in and throws the items from Competition mode
			BUMPERS,			// Float through the act and push him around
			HOT_FLOOR,			// Don't stand still
			SMOKE_POLES,		// Lava Reef's Toxomisters
			HIGH_STAKES,		// 100 rings needed, and a slot machine to get them
			TIMBER,				// Mushroom Hill's Hey Ho, and his axe (this one and the next two: see N3DSBossGuests)
			BOWLING,			// Launch Base's Death Ball machine
			HEAT_ARMS,			// Lava Reef's
			// What went wrong
			UPSIDE_DOWN,
			MIRROR_WORLD,
			MIRROR_CONTROLS,
			DISCO,
			LIGHTS_OUT,
			SEASICK,			// The picture sways
			ROULETTE,			// Another one of the rules every now and then
			TOO_CLOSE,			// The camera moves in
			JUST_ROBOTNIK,		// He follows, and that's all he does
			FACE_CAM,			// He watches from a corner of the screen, and reacts (see N3DSFaceCam)
			// Only on Doom days: attacks, taking turns
			MECHA_HUNT,			// Mecha Sonic drops in, again and again
			EVIL_TWINS,			// Two shadows
			DEATH_RAY,
			METEORS,
			GHOSTS,				// Sandopolis' ghosts: they only come closer while nobody's looking
			QUAKES,
			GLITCH,				// The world flips for a moment
			RING_TAX,			// Robotnik comes to collect the rings
			BAD_COMPANY,		// Hey Ho, Heat Arms and the Death Ball machine, one after the other
			// Only on holidays, one for each (see N3DSFestival)
			SANTA,				// Christmas: Robotnik drops presents, and some coal
			FIREWORKS,			// New Year
			HEARTS,				// Valentine's Day
			EGG_HUNT,			// Easter
			BIRTHDAY,			// Sonic's, on June 23
			TRICK_OR_TREAT,		// Halloween
			_NUM
		};
		enum class Holiday : uint8_t { NONE = 0, CHRISTMAS, NEW_YEAR, VALENTINE, EASTER, BIRTHDAY, HALLOWEEN, _NUM };

		static const int NUM_KINDS = 3;
		static const int KIND_STARTS[NUM_KINDS + 1] = { (int)Modifier::MOON_GRAVITY, (int)Modifier::ONE_HIT, (int)Modifier::UPSIDE_DOWN, (int)Modifier::MECHA_HUNT };
		inline int getNumOfKind(int kind)	{ return KIND_STARTS[kind + 1] - KIND_STARTS[kind]; }
		inline int getKind(Modifier modifier)		// NUM_KINDS for Doom's and the holidays' own
		{
			int kind = 0;
			while (kind < NUM_KINDS && (int)modifier >= KIND_STARTS[kind + 1])
				++kind;
			return kind;
		}
		static const int NUM_MODIFIERS = 3;			// One of each kind, so they never get in each other's way
		static const int NUM_SUPER_MODIFIERS = 5;	// The Super challenge: three dangers at once
		static const int SUPER_EVERY_DAYS = 12;		// One Super challenge in each 12 days, on any one of them
		static const int FIRST_DOOM = (int)Modifier::MECHA_HUNT;
		static const int FIRST_HOLIDAY = (int)Modifier::SANTA;
		static const int NUM_DOOM_KINDS = FIRST_HOLIDAY - FIRST_DOOM;
		static const int NUM_DOOM_MODIFIERS = 6;	// The Doom challenge: Mecha Sonic, the twins and four more; and then the way out of the exploding Death Egg
		static const int DOOM_EVERY_DAYS = 30;
		static const int MADE_EVERY_DAYS = 3;		// One made-up act in each 3 days (not on holidays or Doom days)
		static const uint32_t DOOM_REWARD_XP = 666;
		static const uint32_t DOOM_REWARD_VOUCHERS = 6;
		static const uint32_t DOOM_REWARD_SUPER_EMERALDS = 1;	// Instead of a Chaos Emerald: nothing else brings them
		static const uint32_t EMERALD_SET = 7;
		static const uint32_t HOLIDAY_REWARD_XP = 500;		// It's a holiday! Easier than a Super challenge, and it brings more
		static const uint32_t HOLIDAY_REWARD_VOUCHERS = 5;
		static const uint32_t HOLIDAY_REWARD_EMERALDS = 1;	// ... and a bonus box
		static const int MAX_MODIFIERS = 6;

		struct Daily
		{
			uint32_t mDate = 0;			// YYYYMMDD
			uint8_t mZone = 0;			// In the game's numbering
			uint8_t mAct = 0;
			bool mIsSuper = false;
			bool mIsDoom = false;
			bool mIsPractice = false;	// Doom or a made-up act at any time, without a reward
			bool mIsMade = false;		// On a made-up act (see N3DSMadeAct); the zone and act are where its pieces come from
			int mTheme = 0;
			uint32_t mSeed = 0;			// Doom practice: the map of the escape
			Holiday mHoliday = Holiday::NONE;
			bool mEscaping = false;		// Doom: the act is beaten, only the escape is left (today)
			int mNumModifiers = NUM_MODIFIERS;
			Modifier mModifiers[MAX_MODIFIERS] = { Modifier::MOON_GRAVITY, Modifier::ONE_HIT, Modifier::DISCO, Modifier::_NUM, Modifier::_NUM, Modifier::_NUM };		// In the order of their kinds
			uint32_t mTries = 0;		// Today
			bool mBeaten = false;		// Today
			uint32_t mTotalBeaten = 0;	// Ever
			uint32_t mStreak = 0;		// Days in a row, as of the last one beaten
			uint32_t mLastBeaten = 0;	// YYYYMMDD
			uint32_t mEmeralds = 0;		// Chaos Emeralds won and not put into a save yet
			uint32_t mSuperEmeralds = 0;	// The same for Super Emeralds, from Doom challenges

			inline bool isHoliday() const		{ return mHoliday != Holiday::NONE; }
			inline uint32_t getXp() const		{ return mIsDoom ? DOOM_REWARD_XP : isHoliday() ? HOLIDAY_REWARD_XP : mIsSuper ? SUPER_REWARD_XP : REWARD_XP; }
			inline uint32_t getVouchers() const	{ return mIsDoom ? DOOM_REWARD_VOUCHERS : isHoliday() ? HOLIDAY_REWARD_VOUCHERS : mIsSuper ? SUPER_REWARD_VOUCHERS : REWARD_VOUCHERS; }
			inline uint32_t getEmeralds() const	{ return mIsDoom ? 0 : isHoliday() ? HOLIDAY_REWARD_EMERALDS : mIsSuper ? SUPER_REWARD_EMERALDS : REWARD_EMERALDS; }
			inline uint32_t getSuperEmeralds() const	{ return mIsDoom ? DOOM_REWARD_SUPER_EMERALDS : 0; }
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
		Daily getForDate(uint32_t date);	// Any other day's: everybody gets the same ones, so they're known long before
		bool wasBeaten(uint32_t date);
		int getDaysBetween(uint32_t from, uint32_t to);
		int getWeekday(uint32_t date);		// 0 for Monday
		uint32_t addDays(uint32_t date, int days);
		int getMonthLength(int year, int month);	// January is 1
		void addTry();
		bool beat(uint32_t date);	// Of the day the try was started on (it may be past midnight by now); true if this gave the reward
		void reachEscape(uint32_t date);	// Doom: the act of that day is beaten, the escape can be started right away from now on
		Daily makeDoomPractice(int act, uint32_t random);	// Any of the acts, or a random one with -1; the attacks are drawn as well
		Daily makeMadePractice(int theme, uint32_t random);	// A made-up act, any of the themes with -1; without any modifiers
		int getNumActs();									// The acts there are for a challenge...
		void getAct(int index, uint8_t& zone, uint8_t& act);

		Holiday getHoliday(uint32_t date, int* outDay = nullptr);	// The second day of one is 1
		const char* getGreeting(Holiday holiday);	// Like "Merry Christmas"

		bool takeEmeraldSet();		// Seven emeralds go into a save; false if there aren't that many
		bool takeSuperEmerald();	// One Super Emerald goes into a save; false if there is none
		void save();				// Writes the file if something changed; also called at exit

		const char* getName(Modifier modifier);		// Like "Moon gravity"
		const char* getHint(Modifier modifier);		// Like "Jump twice as high"
	}
}

#endif
