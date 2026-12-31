/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: whom to send to a friend's vault.
*	Three badniks lead a wave each, and bring something along. Everything has its price in crew points.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSHeists.h"

#include <cstdint>


namespace n3ds
{
	namespace raids
	{
		// What a wave brings along
		enum class Extra : uint8_t
		{
			NONE = 0,
			PAIRS,			// From both sides at once
			HELMETS,		// One more hit
			SHIELDS,		// Not from the front
			BOMBS,
			CLAW,
			MOLES,
			POWER,
			_NUM
		};
		static const int NUM_EXTRAS = (int)Extra::_NUM;
		static const int NUM_WAVES = 3;
		static const int NUM_BOSSES = 7;		// As in "heists::Boss"
		static const int NUM_TAUNTS = 15;
		static const int NUM_CREWS = 3;			// To choose from

		struct Crew
		{
			uint8_t mBadniks[NUM_WAVES] = { 1, 5, 8 };			// See "badniks::getInfo"
			Extra mExtras[NUM_WAVES] = { Extra::NONE, Extra::NONE, Extra::NONE };
			heists::Twist mTwist = heists::Twist::NONE;
			heists::Boss mBoss = heists::Boss::EGG_ROBO;
			uint8_t mTaunt = 0;

			inline bool operator==(const Crew& other) const  { return mBadniks[0] == other.mBadniks[0] && mBadniks[1] == other.mBadniks[1] && mBadniks[2] == other.mBadniks[2] && mExtras[0] == other.mExtras[0] && mExtras[1] == other.mExtras[1] && mExtras[2] == other.mExtras[2] && mTwist == other.mTwist && mBoss == other.mBoss && mTaunt == other.mTaunt; }
		};

		struct Text
		{
			const char* mName;
			const char* mDescription;
		};
		const Text& getExtraText(Extra extra);
		const Text& getTwistText(heists::Twist twist);
		const Text& getBossText(heists::Boss boss);
		const char* getTaunt(int taunt);

		// Can that badnik lead a wave at all? And its kind, see "heists::Robber"
		bool canLead(int badnik);
		char getKind(int badnik);
		bool isAlwaysThere(int badnik);			// Even if the player hasn't caught it yet

		int getCost(int badnik);
		int getCost(Extra extra);
		int getCost(heists::Twist twist);		// Some help the other side, so they give points
		int getCost(heists::Boss boss);
		int getCost(const Crew& crew);
		int getBudget(uint32_t stolen, uint32_t vaultSteps = 0);	// All rings ever stolen, and everything ever bought for the own vaults
		int getVaultPoints(uint32_t steps);		// How many of them come from the vaults
		int getStepsToNext(uint32_t steps);
		static const int OLD_BUDGET = 18;		// More than that is refused by builds before b175
		int getRingsToNext(uint32_t stolen);	// For one more point, 0 if there's no more

		// Fits into a message: the value is one that builds before b165 refuse, the rest is in its number.
		// The salt makes the same crew a different message
		static const uint8_t FIRST_VALUE = 216;
		void pack(const Crew& crew, uint32_t salt, uint8_t& outValue, uint32_t& outNumber);
		bool unpack(uint8_t value, uint32_t number, Crew& outCrew);
		uint8_t makeOldSquad(const Crew& crew);	// The closest that older builds know

		// The variant of each robber says which of the three it is
		heists::Plan makePlan(const Crew& crew, int heist, uint32_t seed);

		struct Record
		{
			Crew mCrews[NUM_CREWS];
			int mCurrent = 0;
			uint32_t mStolen = 0;
			uint32_t mSent = 0;
			uint32_t mSalt = 0;

			Record();
			std::string write() const;
			void read(const std::string& text);
		};
		Record& get();							// Loaded with the first call
		void save();
	}
}

#endif
