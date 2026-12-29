/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of the Vault Defense (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSHeists.h"

#include <algorithm>
#include <string>


namespace n3ds
{
	namespace heists
	{
		namespace
		{
			const char* const WAVES[3] = { "rwrhwr", "fhrfwfhr", "srfhsfrw" };

			const uint8_t RUNNERS[3] = { 1, 16, 18 };		// Rhinobot, Technosqueek, Penguinator
			const uint8_t WALKERS[4] = { 17, 25, 3, 4 };	// Blaster, Madmole, Caterkiller Jr., Blastoid
			const uint8_t HOPPERS[2] = { 26, 22 };			// Mushmeanie, Ribot
			const uint8_t FLIERS[4] = { 5, 15, 24, 27 };	// Buggernaut, Batbot, Flybot767, Butterdroid
			const uint8_t SPIKIES[2] = { 8, 30 };			// Turbo Spiker, Skorp
			const uint8_t EGG_ROBO = 36;

			// All zones have someone who's good at it. In the order of the kinds r, w, h, f, s and t
			const std::vector<uint8_t> EVERYONE[6] =
			{
				{ 1, 16, 18, 31 },							// Rhinobot, Technosqueek, Penguinator, Rock'n
				{ 17, 25, 3, 34 },							// Blaster, Madmole, Caterkiller Jr., Iwamodoki
				{ 26, 22, 12, 32, 6 },						// Mushmeanie, Ribot, Mantis, Sandworm, Mega Chopper
				{ 5, 15, 24, 27, 11, 14, 23, 28, 33, 9 },	// Buggernaut, Batbot, Flybot767, Butterdroid, Bubbles, Sparkle, Corkey, Dragonfly, Fireworm, Jawz
				{ 8, 30, 19, 21, 37, 38, 7 },				// Turbo Spiker, Skorp, Star Pointer, Orbinaut, Spikebonker, Chainspike, Pointdexter
				{ 0, 4, 2, 13, 35, 10, 20, 29 }				// Bloominator, Blastoid, Monkey Dude, Clamer, Toxomister, Spiker, Snale Blaster, Cluckoid
			};

			uint32_t scramble(uint32_t value)
			{
				value ^= value >> 16;
				value *= 0x45d9f3bu;
				value ^= value >> 16;
				value *= 0x45d9f3bu;
				return value ^ (value >> 16);
			}

			std::vector<Robber> makeWave(const std::string& kinds, int heist, Twist twist, Random& random)
			{
				// The first ones have nothing. It never stops getting harder: more and more of them, and thicker helmets at some point
				const int helmets = std::min((heist - 5) * 3, 80);
				const int shields = std::min((heist - 9) * 2, 55);
				std::vector<Robber> wave;
				for (const char kind : kinds)
				{
					Robber robber;
					robber.mKind = kind;
					if (kind == 'r' || kind == 'w' || kind == 'h' || kind == 'f')
					{
						if (random.next(100) < helmets)
							robber.mHelmet = (uint8_t)std::min(1 + heist / 40, 9);
						if ((kind == 'r' || kind == 'w') && random.next(100) < shields)
							robber.mShield = true;
					}
					wave.push_back(robber);
					if (twist == Twist::PAIRS && kind != 'B' && kind != 'X' && random.next(5) < 3)
					{
						robber.mTogether = true;
						wave.push_back(robber);
					}
				}
				if (twist == Twist::GOLDEN)
				{
					Robber robber;
					robber.mKind = 'G';
					wave.insert(wave.begin() + 1 + random.next((int)wave.size() - 1), robber);
				}
				return wave;
			}

			// Nobody can be everywhere: a wave with something else to do has fewer robbers
			void thinOut(std::vector<Robber>& wave)
			{
				int count = 0;
				for (size_t k = 1; k < wave.size(); ++k)
				{
					const char kind = wave[k].mKind;
					const bool isUsual = (kind == 'r' || kind == 'w' || kind == 'h' || kind == 'f');
					const bool inPair = wave[k].mTogether || (k + 1 < wave.size() && wave[k + 1].mTogether);
					if (isUsual && !inPair && (++count % 3) == 0)
						wave.erase(wave.begin() + (int)k--);
				}
			}

			void addJobs(Plan& plan, bool isDaily)
			{
				// With numbers of its own, so the robbers stay who they are
				const int count = (int)plan.mWaves.size();
				Random random(scramble(plan.mSeed + 4242u));
				plan.mJobs.assign((size_t)count, Job::NONE);
				if (plan.mHeist == 1)
				{
					// Always the same, like everything else in there
					plan.mJobs[1] = Job::BOMBS;
					plan.mJobs[2] = Job::CLAW;
					plan.mGetaway = 1;
				}
				else
				{
					Job jobs[NUM_JOBS - 1];
					for (int k = 0; k < NUM_JOBS - 1; ++k)
						jobs[k] = (Job)(k + 1);
					for (int k = NUM_JOBS - 2; k > 0; --k)
						std::swap(jobs[k], jobs[random.next(k + 1)]);
					int next = 0;
					for (int k = (plan.mHeist == 2) ? 1 : 0; k < count; ++k)
					{
						if (k == count - 1 && plan.mBoss != Boss::EGG_ROBO)
							break;									// That's enough to do
						Job job = jobs[next++ % (NUM_JOBS - 1)];
						if (job == Job::POWER && plan.mTwist == Twist::DARK)
							job = jobs[next++ % (NUM_JOBS - 1)];	// The lights are out anyway
						plan.mJobs[(size_t)k] = job;
					}
					if (isDaily || random.next(3) < 2)
						plan.mGetaway = 1 + random.next(count - 2);
				}
				for (int k = 0; k < count; ++k)
				{
					if (plan.mJobs[(size_t)k] != Job::NONE)
						thinOut(plan.mWaves[(size_t)k]);
				}
			}
		}


		int Random::next(int range)
		{
			mState = mState * 1103515245u + 12345u;
			return (int)((mState >> 16) & 0x7fff) % range;
		}

		static Plan makeWaves(int heist, uint32_t seed, Twist last)
		{
			Plan plan;
			plan.mHeist = std::max(heist, 1);
			plan.mSeed = scramble(seed);
			Random random(plan.mSeed);
			const int more = plan.mHeist - 1;
			const bool isSpecial = (plan.mHeist % BOSS_EVERY == 0);
			if (isSpecial)
				plan.mBoss = (Boss)(1 + (plan.mHeist / BOSS_EVERY - 1) % NUM_SPECIAL_BOSSES);		// That's enough of a surprise
			else if (plan.mHeist >= 3)
			{
				plan.mTwist = (Twist)(1 + random.next(NUM_TWISTS - 1));
				if (plan.mTwist == last)
					plan.mTwist = (Twist)(1 + (int)last % (NUM_TWISTS - 1));
			}

			// The first ones are always the same, but more and more others come along
			const int count = 3 + ((more >= 4) ? 1 : 0) + ((more >= 9) ? 1 : 0) + ((more >= 24) ? 1 : 0);
			for (int k = 0; k < count; ++k)
			{
				std::string wave = WAVES[std::min(k, 2)];
				for (int extra = std::min(more / 2, 8) + std::min(std::max(more - 16, 0) / 6, 20); extra > 0; --extra)
					wave.insert((size_t)random.next((int)wave.length() + 1), 1, "rhwfs"[random.next((k > 0) ? 5 : 3)]);
				if (plan.mHeist >= 2 && (k > 0 || plan.mHeist >= 6))
				{
					// Those stay back and shoot
					for (int shooters = 1 + std::min(more / 10, 2); shooters > 0; --shooters)
						wave.insert((size_t)(1 + random.next((int)wave.length())), 1, 't');
				}
				if (k == count - 1)
				{
					wave += isSpecial ? 'X' : 'B';
					for (int extra = isSpecial ? 0 : std::min(more / 5, 3); extra > 0; --extra)
						wave += "rfB"[random.next(3)];
				}
				plan.mWaves.push_back(makeWave(wave, plan.mHeist, plan.mTwist, random));
			}
			return plan;
		}

		Plan makePlan(int heist, uint32_t seed, Twist last)
		{
			Plan plan = makeWaves(heist, seed, last);
			addJobs(plan, false);
			return plan;
		}

		Plan makeDailyPlan(uint32_t date)
		{
			// Always with everything: four waves, a twist and a boss
			const uint32_t seed = scramble(date * 2654435761u + 77);
			Random random(seed);
			const int heist = 6 + random.next(4);
			Plan plan = makeWaves(heist, seed, Twist::NONE);
			plan.mBoss = (Boss)(1 + random.next(NUM_SPECIAL_BOSSES));
			std::vector<Robber>& last = plan.mWaves.back();
			last.erase(std::remove_if(last.begin(), last.end(), [](const Robber& robber) { return robber.mKind == 'B'; }), last.end());
			Robber boss;
			boss.mKind = 'X';
			last.push_back(boss);
			addJobs(plan, true);
			return plan;
		}

		int getDailyVault(uint32_t date, int numVaults)
		{
			return (int)(scramble(date * 31 + 5) % (uint32_t)numVaults);
		}

		void makeOffer(uint32_t seed, int wave, uint32_t owned, bool ringsMissing, Perk (&outPerks)[3])
		{
			int perks[NUM_PERKS];
			for (int k = 0; k < NUM_PERKS; ++k)
				perks[k] = k;
			Random random(scramble(seed + (uint32_t)wave * 7919u));
			for (int k = NUM_PERKS - 1; k > 0; --k)
				std::swap(perks[k], perks[random.next(k + 1)]);
			int count = 0;
			for (int k = 0; k < NUM_PERKS && count < 3; ++k)
			{
				if ((owned & (1u << perks[k])) == 0 && (perks[k] != (int)Perk::SPARE || ringsMissing))
					outPerks[count++] = (Perk)perks[k];
			}
			for (; count < 3; ++count)			// Not with that few waves
				outPerks[count] = Perk::SPARE;
		}

		int getBadnik(char kind, uint32_t date)
		{
			const uint32_t day = scramble(date);
			switch (kind)
			{
				case 'r':  return RUNNERS[day % 3];
				case 'w':  return WALKERS[(day >> 4) % 4];
				case 'h':  return HOPPERS[(day >> 8) % 2];
				case 'f':  return FLIERS[(day >> 12) % 4];
				case 's':  return SPIKIES[(day >> 16) % 2];
				default:   return EGG_ROBO;
			}
		}

		void getBadniks(char kind, uint32_t seed, int (&outBadniks)[NUM_VARIANTS])
		{
			const size_t index = std::string("rwhfst").find(kind);
			if (index == std::string::npos)
			{
				for (int& badnik : outBadniks)
					badnik = EGG_ROBO;
				return;
			}
			std::vector<uint8_t> all = EVERYONE[index];
			Random random(scramble(seed + (uint32_t)index * 104729u));
			for (int& badnik : outBadniks)
			{
				const size_t chosen = (size_t)random.next((int)all.size());
				badnik = all[chosen];
				all.erase(all.begin() + chosen);
			}
		}

		bool isGoodAt(int badnik, char kind)
		{
			const size_t index = std::string("rwhfst").find(kind);
			return index != std::string::npos && std::find(EVERYONE[index].begin(), EVERYONE[index].end(), badnik) != EVERYONE[index].end();
		}

		uint8_t makeSquad(const int (&kinds)[SQUAD_SIZE])
		{
			return (uint8_t)(kinds[0] + kinds[1] * 6 + kinds[2] * 36);
		}

		bool readSquad(uint8_t squad, int (&outKinds)[SQUAD_SIZE])
		{
			if (squad >= 216)
				return false;
			int robos = 0;
			for (int k = 0; k < SQUAD_SIZE; ++k)
			{
				outKinds[k] = squad % 6;
				squad /= 6;
				robos += (SQUAD_KINDS[outKinds[k]] == 'B') ? 1 : 0;
			}
			return (robos <= 1);
		}

		Plan makeRaidPlan(uint8_t squad, int heist, uint32_t seed)
		{
			// As strong as the vault is used to, but not without a chance
			Plan plan;
			plan.mHeist = std::min(std::max(heist, 1), 20);
			plan.mSeed = scramble(seed);
			Random random(plan.mSeed);
			int kinds[SQUAD_SIZE] = { 0, 0, 0 };
			readSquad(squad, kinds);
			for (int k = 0; k < SQUAD_SIZE; ++k)
			{
				const char kind = SQUAD_KINDS[kinds[k]];
				std::string wave = (kind == 'B') ? std::string("rwr") : std::string((size_t)(3 + k), kind);
				for (int extra = 2 + plan.mHeist / 4; extra > 0; --extra)
					wave.insert((size_t)random.next((int)wave.length() + 1), 1, "rhwf"[random.next(4)]);
				if (kind == 'B')
					wave += 'B';
				plan.mWaves.push_back(makeWave(wave, plan.mHeist, Twist::NONE, random));
			}
			// Everybody who was sent comes, but the vault makes trouble of its own in the middle of it
			static const Job JOBS[3] = { Job::BOMBS, Job::CLAW, Job::POWER };
			plan.mJobs.assign(SQUAD_SIZE, Job::NONE);
			plan.mJobs[1] = JOBS[Random(scramble(plan.mSeed + 4242u)).next(3)];
			return plan;
		}
	}
}

#endif
