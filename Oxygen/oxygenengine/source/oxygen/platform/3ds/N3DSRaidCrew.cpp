/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: whom to send to a friend's vault (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSRaidCrew.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"

#include <algorithm>
#include <cstdio>
#include <vector>


namespace n3ds
{
	namespace raids
	{
		namespace
		{
			using heists::Boss;
			using heists::Twist;

			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_raids.txt";

			const int NUM_LEADERS = 38;			// All but the Egg Robo and Mecha Sonic
			const uint32_t NUM_SALTS = 7;
			const uint32_t TAUNTS_PER_VALUE = 3;
			const int FIRST_BUDGET = 8;
			const int LAST_BUDGET = 18;			// From raids alone
			const int MAX_VAULT_POINTS = 8;
			const uint32_t VAULT_STEPS[MAX_VAULT_POINTS] = { 1, 3, 6, 10, 15, 21, 28, 36 };		// Vaults, their levels, gadgets
			const uint32_t RINGS_PER_POINT = 25;

			const Text EXTRAS[NUM_EXTRAS] =
			{
				{ "ALONE",		"Just them, no tricks" },
				{ "PAIRS",		"From both sides at once" },
				{ "HELMETS",	"One more hit for each" },
				{ "SHIELDS",	"Can't be hit from the front" },
				{ "BOMBS",		"Bombs roll in, too" },
				{ "THE CLAW",	"A claw comes down from above" },
				{ "TUNNELS",	"They dig their way in" },
				{ "POWER CUT",	"Someone turns off the lights" }
			};
			const int EXTRA_COSTS[NUM_EXTRAS] = { 0, 2, 2, 2, 2, 2, 1, 1 };

			const Text TWISTS[heists::NUM_TWISTS] =
			{
				{ "NO TWIST",		"An honest robbery" },
				{ "LIGHTS OUT",		"Dark from start to end" },
				{ "MOON GRAVITY",	"Everybody floats a bit" },
				{ "TINY ROBBERS",	"Small, quick, hard to hit" },
				{ "GOLDEN ROBBER",	"Brings THEM a jackpot" },
				{ "SLIPPERY FLOOR",	"With ice. Lots of it" },
				{ "BOUNCY",			"Everybody hops" },
				{ "DOUBLE TROUBLE",	"Pairs, in every wave" }
			};
			const int TWIST_COSTS[heists::NUM_TWISTS] = { 0, 3, 1, 2, -2, 2, 1, 4 };

			const Text BOSSES[NUM_BOSSES] =
			{
				{ "EGG ROBO",		"Flies in at the very end" },
				{ "GIANT RHINOBOT",	"Somebody fed it too much" },
				{ "A RIVAL",		"Knuckles. Or Sonic!" },
				{ "MECHA SONIC",	"Three dashes, rings gone" },
				{ "HEY HO",			"Brings an axe" },
				{ "HEAT ARMS",		"Comes through the floor" },
				{ "DEATH BALL",		"It's bowling night" }
			};
			const int BOSS_COSTS[NUM_BOSSES] = { 0, 3, 3, 4, 3, 4, 3 };

			const char* const TAUNTS[NUM_TAUNTS] =
			{
				"Your rings are mine!",
				"Knock knock!",
				"Nothing personal. Okay, a bit.",
				"Catch us if you can!",
				"I hope you like badniks!",
				"This is a robbery! Please.",
				"Special delivery!",
				"Is this the ring store?",
				"Say goodbye to your rings!",
				"We're just here to look. Honest.",
				"Revenge!!!",
				"You left the door open :)",
				"Surprise!",
				"Trick or treat!",
				"Sorry in advance!"
			};

			char findKind(int badnik)
			{
				for (const char kind : std::string("rwhfst"))
				{
					if (heists::isGoodAt(badnik, kind))
						return kind;
				}
				return 0;
			}
		}


		const Text& getExtraText(Extra extra)			{ return EXTRAS[((int)extra < NUM_EXTRAS) ? (int)extra : 0]; }
		const Text& getTwistText(heists::Twist twist)	{ return TWISTS[((int)twist < heists::NUM_TWISTS) ? (int)twist : 0]; }
		const Text& getBossText(heists::Boss boss)		{ return BOSSES[((int)boss < NUM_BOSSES) ? (int)boss : 0]; }
		const char* getTaunt(int taunt)					{ return TAUNTS[(taunt >= 0 && taunt < NUM_TAUNTS) ? taunt : 0]; }

		bool canLead(int badnik)
		{
			return badnik >= 0 && badnik < badniks::NUM_BADNIKS && findKind(badnik) != 0;
		}

		char getKind(int badnik)
		{
			const char kind = findKind(badnik);
			return (kind == 0) ? 'r' : kind;
		}

		bool isAlwaysThere(int badnik)
		{
			// One for each job
			return badnik == 1 || badnik == 17 || badnik == 22 || badnik == 5 || badnik == 8 || badnik == 0;
		}

		int getCost(int badnik)				{ return 1 + (int)badniks::getInfo(badnik).mRarity; }
		int getCost(Extra extra)			{ return EXTRA_COSTS[(int)extra]; }
		int getCost(heists::Twist twist)	{ return TWIST_COSTS[(int)twist]; }
		int getCost(heists::Boss boss)		{ return BOSS_COSTS[(int)boss]; }

		int getCost(const Crew& crew)
		{
			int cost = getCost(crew.mTwist) + getCost(crew.mBoss);
			for (int k = 0; k < NUM_WAVES; ++k)
				cost += getCost((int)crew.mBadniks[k]) + getCost(crew.mExtras[k]);
			return std::max(cost, 0);
		}

		int getBudget(uint32_t stolen, uint32_t vaultSteps)
		{
			return FIRST_BUDGET + (int)std::min(stolen / RINGS_PER_POINT, (uint32_t)(LAST_BUDGET - FIRST_BUDGET)) + getVaultPoints(vaultSteps);
		}

		int getVaultPoints(uint32_t steps)
		{
			int points = 0;
			while (points < MAX_VAULT_POINTS && steps >= VAULT_STEPS[points])
				++points;
			return points;
		}

		int getStepsToNext(uint32_t steps)
		{
			const int points = getVaultPoints(steps);
			return (points >= MAX_VAULT_POINTS) ? 0 : (int)(VAULT_STEPS[points] - steps);
		}

		int getRingsToNext(uint32_t stolen)
		{
			return (getBudget(stolen) >= LAST_BUDGET) ? 0 : (int)(RINGS_PER_POINT - stolen % RINGS_PER_POINT);
		}

		void pack(const Crew& crew, uint32_t salt, uint8_t& outValue, uint32_t& outNumber)
		{
			outValue = (uint8_t)(FIRST_VALUE + (uint32_t)crew.mTwist * (NUM_TAUNTS / TAUNTS_PER_VALUE) + crew.mTaunt / TAUNTS_PER_VALUE);
			uint32_t number = salt % NUM_SALTS;
			number = number * TAUNTS_PER_VALUE + crew.mTaunt % TAUNTS_PER_VALUE;
			number = number * (uint32_t)NUM_BOSSES + (uint32_t)crew.mBoss;
			for (int k = 0; k < NUM_WAVES; ++k)
			{
				// The one gap in the list is the Egg Robo
				const uint32_t leader = (crew.mBadniks[k] > 36) ? (uint32_t)(crew.mBadniks[k] - 1) : (uint32_t)crew.mBadniks[k];
				number = number * (uint32_t)NUM_LEADERS + leader;
				number = number * (uint32_t)NUM_EXTRAS + (uint32_t)crew.mExtras[k];
			}
			outNumber = number + 1;			// 0 is for nothing
		}

		bool unpack(uint8_t value, uint32_t number, Crew& outCrew)
		{
			if (value < FIRST_VALUE || number == 0)
				return false;
			const uint32_t high = (uint32_t)(value - FIRST_VALUE);
			const uint32_t groups = NUM_TAUNTS / TAUNTS_PER_VALUE;
			if (high >= groups * (uint32_t)heists::NUM_TWISTS)
				return false;
			Crew crew;
			crew.mTwist = (heists::Twist)(high / groups);
			--number;
			for (int k = NUM_WAVES - 1; k >= 0; --k)
			{
				crew.mExtras[k] = (Extra)(number % (uint32_t)NUM_EXTRAS);
				number /= (uint32_t)NUM_EXTRAS;
				const uint32_t leader = number % (uint32_t)NUM_LEADERS;
				crew.mBadniks[k] = (uint8_t)((leader >= 36) ? (leader + 1) : leader);
				number /= (uint32_t)NUM_LEADERS;
			}
			crew.mBoss = (heists::Boss)(number % (uint32_t)NUM_BOSSES);
			number /= (uint32_t)NUM_BOSSES;
			crew.mTaunt = (uint8_t)((high % groups) * TAUNTS_PER_VALUE + number % TAUNTS_PER_VALUE);
			number /= TAUNTS_PER_VALUE;
			if (number >= NUM_SALTS || getCost(crew) > LAST_BUDGET + MAX_VAULT_POINTS)
				return false;
			for (const uint8_t badnik : crew.mBadniks)
			{
				if (!canLead(badnik))
					return false;
			}
			outCrew = crew;
			return true;
		}

		uint8_t makeOldSquad(const Crew& crew)
		{
			int kinds[heists::SQUAD_SIZE];
			for (int k = 0; k < NUM_WAVES; ++k)
			{
				const size_t kind = std::string("rwhfs").find(getKind(crew.mBadniks[k]));
				kinds[k] = (kind == std::string::npos) ? 1 : (int)kind;
			}
			return heists::makeSquad(kinds);
		}

		heists::Plan makePlan(const Crew& crew, int heist, uint32_t seed)
		{
			// As strong as the vault is used to, but not without a chance
			heists::Plan plan;
			plan.mHeist = std::min(std::max(heist, 1), 20);
			plan.mSeed = seed;
			plan.mTwist = crew.mTwist;
			plan.mBoss = crew.mBoss;
			heists::Random random(seed ^ 0x5a1d0u);
			const auto makeRobber = [&crew](int wave)
			{
				heists::Robber robber;
				robber.mKind = getKind(crew.mBadniks[wave]);
				robber.mVariant = (int8_t)wave;
				return robber;
			};
			for (int k = 0; k < NUM_WAVES; ++k)
			{
				const Extra extra = crew.mExtras[k];
				std::vector<heists::Robber> wave;
				for (int count = 4 + k; count > 0; --count)
					wave.push_back(makeRobber(k));
				// The others help out, but never at the very start
				for (int count = 1 + plan.mHeist / 5; count > 0; --count)
				{
					const int other = (k + 1 + random.next(NUM_WAVES - 1)) % NUM_WAVES;
					wave.insert(wave.begin() + 1 + random.next((int)wave.size()), makeRobber(other));
				}
				for (heists::Robber& robber : wave)
				{
					if (extra == Extra::HELMETS)
						robber.mHelmet = 1;
					if (extra == Extra::SHIELDS && (robber.mKind == 'r' || robber.mKind == 'w' || robber.mKind == 'h'))
						robber.mShield = true;
					else if (extra == Extra::SHIELDS && robber.mKind != 't')
						robber.mHelmet = 1;			// Nobody can hold one up there
				}
				if (extra == Extra::PAIRS || crew.mTwist == Twist::PAIRS)
				{
					// Every second one at least, but not those that stay at the edge
					for (size_t index = 0; index < wave.size(); index += 2)
					{
						if (wave[index].mKind == 't')
							continue;
						heists::Robber robber = wave[index];
						robber.mTogether = true;
						wave.insert(wave.begin() + (int)index + 1, robber);
					}
				}
				if (crew.mTwist == Twist::GOLDEN)
				{
					heists::Robber robber;
					robber.mKind = 'G';
					wave.insert(wave.begin() + 1 + random.next((int)wave.size() - 1), robber);
				}
				if (k == NUM_WAVES - 1)
				{
					heists::Robber robber;
					robber.mKind = (crew.mBoss == Boss::EGG_ROBO) ? 'B' : 'X';
					wave.push_back(robber);
				}
				plan.mWaves.push_back(wave);
				plan.mJobs.push_back((extra == Extra::BOMBS) ? heists::Job::BOMBS : (extra == Extra::CLAW) ? heists::Job::CLAW : (extra == Extra::MOLES) ? heists::Job::MOLES : (extra == Extra::POWER) ? heists::Job::POWER : heists::Job::NONE);
			}
			return plan;
		}


		// ----- What's saved -----

		Record::Record()
		{
			mCrews[1].mBadniks[0] = 17;
			mCrews[1].mBadniks[1] = 22;
			mCrews[1].mBadniks[2] = 0;
			mCrews[2].mBadniks[0] = 5;
			mCrews[2].mBadniks[1] = 1;
			mCrews[2].mBadniks[2] = 22;
			mCrews[1].mTaunt = 5;
			mCrews[2].mTaunt = 6;
		}

		std::string Record::write() const
		{
			std::string text;
			char line[96];
			for (int k = 0; k < NUM_CREWS; ++k)
			{
				const Crew& crew = mCrews[k];
				snprintf(line, sizeof(line), "crew%d=%d %d %d %d %d %d %d %d %d\n", k, crew.mBadniks[0], crew.mBadniks[1], crew.mBadniks[2], (int)crew.mExtras[0], (int)crew.mExtras[1], (int)crew.mExtras[2], (int)crew.mTwist, (int)crew.mBoss, crew.mTaunt);
				text += line;
			}
			snprintf(line, sizeof(line), "current=%d\nstolen=%u\nsent=%u\nsalt=%u\n", mCurrent, (unsigned)mStolen, (unsigned)mSent, (unsigned)mSalt);
			return text + line;
		}

		void Record::read(const std::string& text)
		{
			size_t position = 0;
			while (position < text.length())
			{
				const size_t end = std::min(text.find('\n', position), text.length());
				const std::string line = text.substr(position, end - position);
				position = end + 1;
				int index = 0;
				int v[9];
				unsigned value = 0;
				if (sscanf(line.c_str(), "crew%d=%d %d %d %d %d %d %d %d %d", &index, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]) == 10)
				{
					bool good = (index >= 0 && index < NUM_CREWS && v[6] >= 0 && v[6] < heists::NUM_TWISTS && v[7] >= 0 && v[7] < NUM_BOSSES && v[8] >= 0 && v[8] < NUM_TAUNTS);
					for (int k = 0; k < NUM_WAVES; ++k)
						good = good && canLead(v[k]) && v[3 + k] >= 0 && v[3 + k] < NUM_EXTRAS;
					if (!good)
						continue;
					Crew& crew = mCrews[index];
					for (int k = 0; k < NUM_WAVES; ++k)
					{
						crew.mBadniks[k] = (uint8_t)v[k];
						crew.mExtras[k] = (Extra)v[3 + k];
					}
					crew.mTwist = (heists::Twist)v[6];
					crew.mBoss = (heists::Boss)v[7];
					crew.mTaunt = (uint8_t)v[8];
				}
				else if (sscanf(line.c_str(), "current=%u", &value) == 1)
					mCurrent = (value < (unsigned)NUM_CREWS) ? (int)value : 0;
				else if (sscanf(line.c_str(), "stolen=%u", &value) == 1)
					mStolen = value;
				else if (sscanf(line.c_str(), "sent=%u", &value) == 1)
					mSent = value;
				else if (sscanf(line.c_str(), "salt=%u", &value) == 1)
					mSalt = value;
			}
		}

		Record& get()
		{
			static Record record;
			static bool loaded = false;
			if (!loaded)
			{
				loaded = true;
				if (FILE* file = fopen(FILE_PATH, "rb"))
				{
					char buffer[1024];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					record.read(std::string(buffer, size));
				}
			}
			return record;
		}

		void save()
		{
			const std::string text = get().write();
			filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()));
		}
	}
}

#endif
