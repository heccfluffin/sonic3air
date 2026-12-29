/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of the Vault Defense: who comes in which wave, the twists, bosses and power-ups, the heist of the day (the
*	same one for everybody) and the badniks sent to a friend's vault. Nothing in here depends on the console.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <vector>


namespace n3ds
{
	namespace heists
	{
		// One of three, after each wave but the last one. Just for that heist
		enum class Perk : uint8_t
		{
			FIRE = 0,			// Burns who touches the player
			MAGNET,				// Pulls the rings out of the sacks
			MEGA,				// Rolls up twice as large
			BIRD,				// One more Flicky
			SHOES,
			GLASS,				// The capsule takes longer to open
			SPARE,				// Some rings back, only if some are missing
			SLOW,
			BOOM,				// Popped badniks take others with them
			HOLES,				// In the sacks
			SPARK,				// Zaps who comes close
			BUBBLE,				// Takes a hit now and then
			STARS,				// Invincible at the start of each wave
			SUPER,				// The same after two at once
			EXTRA_LIFE,			// Some rings are back once the capsule is empty
			EGGMAN,				// His own monitor, but this time it does something good
			_NUM
		};
		static const int NUM_PERKS = (int)Perk::_NUM;

		// From the third heist on, a different one each time
		enum class Twist : uint8_t
		{
			NONE = 0,
			DARK,				// Only the player has a light
			MOON,				// Low gravity
			TINY,				// Small and quick robbers
			GOLDEN,				// One in each wave that carries a jackpot
			ICE,				// A slippery floor
			BOUNCY,				// Robbers that hop
			PAIRS,				// From both sides at once
			_NUM
		};
		static const int NUM_TWISTS = (int)Twist::_NUM;

		// Who leads the last wave
		enum class Boss : uint8_t { EGG_ROBO = 0, RHINOBOT, KNUCKLES, MECHA_SONIC, HEY_HO, HEAT_ARMS, DEATH_BALL };
		static const int NUM_SPECIAL_BOSSES = 6;		// Without the Egg Robo
		static const int BOSS_EVERY = 5;		// Someone else than the Egg Robo

		// What else is going on during a wave
		enum class Job : uint8_t
		{
			NONE = 0,
			BOMBS,				// They roll in and have to get out again
			CLAW,				// Takes the rings from above
			MOLES,				// Robbers dig their way in
			POWER,				// Three switches to turn the lights on again
			_NUM
		};
		static const int NUM_JOBS = (int)Job::_NUM;

		struct Robber
		{
			// 'r' runner, 'w' walker, 'h' hopper, 'f' flier, 's' spiky, 't' shoots from a distance, 'B' Egg Robo, 'X' the boss, 'G' the golden one
			char mKind = 'r';
			uint8_t mHelmet = 0;		// So many hits more
			bool mShield = false;		// In front
			bool mTogether = false;		// With the one before, from the other side
			int8_t mVariant = -1;		// Which one of those with the same job, or anyone
		};
		struct Plan
		{
			int mHeist = 1;				// How strong they are
			uint32_t mSeed = 0;
			Twist mTwist = Twist::NONE;
			Boss mBoss = Boss::EGG_ROBO;
			std::vector<std::vector<Robber>> mWaves;
			std::vector<Job> mJobs;		// One for each wave
			int mGetaway = -1;			// After this wave, someone takes off with Robotnik's Egg Mobile and a lot of rings. Never after the last one
		};

		class Random
		{
		public:
			explicit Random(uint32_t seed) : mState(seed) {}
			int next(int range);

		private:
			uint32_t mState = 0;
		};

		Plan makePlan(int heist, uint32_t seed, Twist last);		// "last" doesn't come again right away

		// The heist of the day. The date is YYYYMMDD
		Plan makeDailyPlan(uint32_t date);
		int getDailyVault(uint32_t date, int numVaults);
		inline uint16_t getShortDate(uint32_t date)  { return (uint16_t)(date % 10000); }		// Enough for friends

		// Three different ones the player doesn't have yet. The same seed and wave offer the same, as far as possible
		void makeOffer(uint32_t seed, int wave, uint32_t owned, bool ringsMissing, Perk (&outPerks)[3]);

		// The badniks of the day, see "badniks::getInfo"; for the kinds r, w, h, f, s and B
		int getBadnik(char kind, uint32_t date);

		// Three different ones out of all zones for a heist, also for the kind t
		static const int NUM_VARIANTS = 3;
		void getBadniks(char kind, uint32_t seed, int (&outBadniks)[NUM_VARIANTS]);

		bool isGoodAt(int badnik, char kind);	// One of "rwhfst"

		// A raid as builds before b165 know it: three badniks, each leads a wave. Fits into a byte
		static const char SQUAD_KINDS[6] = { 'r', 'w', 'h', 'f', 's', 'B' };
		static const int SQUAD_SIZE = 3;
		uint8_t makeSquad(const int (&kinds)[SQUAD_SIZE]);
		bool readSquad(uint8_t squad, int (&outKinds)[SQUAD_SIZE]);		// False for one that isn't allowed: there's just one Egg Robo
		Plan makeRaidPlan(uint8_t squad, int heist, uint32_t seed);

		// How a raid ended: so many rings stolen, or one of these
		static const uint8_t RAID_NOBODY_CAME = 254;
		static const uint8_t RAID_BUSY = 255;
		static const uint8_t RAID_MAX_RINGS = 30;
		inline bool isRaidResult(uint8_t value)  { return value <= RAID_MAX_RINGS || value >= RAID_NOBODY_CAME; }
	}
}

#endif
