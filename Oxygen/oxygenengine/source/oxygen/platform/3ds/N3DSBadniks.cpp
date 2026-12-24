/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the badnik collection (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"

#include <inttypes.h>
#include <stdio.h>
#include <algorithm>


namespace n3ds
{
	namespace badniks
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_badniks.txt";
			const char* const FIRST_LINE = "badniks 1";

			const Info INFOS[NUM_BADNIKS] =
			{
				{ "Bloominator",	 0, Rarity::COMMON,		"A plant that spits spikes. Don't water it." },
				{ "Rhinobot",		 0, Rarity::COMMON,		"All gas, no brakes. Literally: it skids." },
				{ "Monkey Dude",	 0, Rarity::UNCOMMON,	"Throws coconuts, and never says sorry." },
				{ "Caterkiller Jr.", 0, Rarity::UNCOMMON,	"Senior is on a well-earned vacation." },
				{ "Blastoid",		 1, Rarity::COMMON,		"Guards one wall. It's very proud of that wall." },
				{ "Buggernaut",		 1, Rarity::COMMON,		"Follows you everywhere. It just wants a friend." },
				{ "Mega Chopper",	 1, Rarity::COMMON,		"Bites on and eats your rings. Rude." },
				{ "Pointdexter",	 1, Rarity::UNCOMMON,	"Puffs up when it's nervous. So, always." },
				{ "Turbo Spiker",	 1, Rarity::UNCOMMON,	"Launches its own house at people." },
				{ "Jawz",			 1, Rarity::RARE,		"Half shark, half torpedo, no plan." },
				{ "Spiker",			 2, Rarity::COMMON,		"Two eyes and four spikes under a floor." },
				{ "Bubbles",		 2, Rarity::UNCOMMON,	"A flying balloon, right up to the spikes." },
				{ "Mantis",			 2, Rarity::UNCOMMON,	"Jumps for joy whenever you walk by." },
				{ "Clamer",			 3, Rarity::COMMON,		"Hates visitors. Has a cannon for them." },
				{ "Sparkle",		 3, Rarity::UNCOMMON,	"Carnival Night's electrician. Unlicensed." },
				{ "Batbot",			 3, Rarity::RARE,		"Only comes out for the light show." },
				{ "Technosqueek",	 4, Rarity::COMMON,		"Runs along pipes all day. Good cardio." },
				{ "Blaster",		 4, Rarity::UNCOMMON,	"A tiny tank with a big, big temper." },
				{ "Penguinator",	 5, Rarity::COMMON,		"Slides first, thinks later." },
				{ "Star Pointer",	 5, Rarity::UNCOMMON,	"Brings its own snowflakes to the fight." },
				{ "Snale Blaster",	 6, Rarity::COMMON,		"Slow, but its shots aren't." },
				{ "Orbinaut",		 6, Rarity::COMMON,		"Has been in more games than most heroes." },
				{ "Ribot",			 6, Rarity::UNCOMMON,	"A frog that does weight training." },
				{ "Corkey",			 6, Rarity::UNCOMMON,	"Slides on a rail, and shoots at your shoes." },
				{ "Flybot767",		 6, Rarity::RARE,		"Your flight to Launch Base was canceled." },
				{ "Madmole",		 7, Rarity::COMMON,		"Throws mushrooms. Not the good kind." },
				{ "Mushmeanie",		 7, Rarity::COMMON,		"Lose the hat, and it's just a spring." },
				{ "Butterdroid",	 7, Rarity::COMMON,		"Wants a hug. It will chase you for one." },
				{ "Dragonfly",		 7, Rarity::UNCOMMON,	"Up and down, up and down, all day long." },
				{ "Cluckoid",		 7, Rarity::RARE,		"Big lungs. Very strong opinions." },
				{ "Skorp",			 8, Rarity::COMMON,		"Its tail reaches farther than you think." },
				{ "Rock'n",			 8, Rarity::UNCOMMON,	"Pretends to be a rock. A bad actor." },
				{ "Sandworm",		 8, Rarity::RARE,		"The sand moved. That wasn't the wind." },
				{ "Fireworm",		 9, Rarity::COMMON,		"Lives in lava, and complains about it." },
				{ "Iwamodoki",		 9, Rarity::UNCOMMON,	"A rock until you touch it. Then: boom." },
				{ "Toxomister",		 9, Rarity::RARE,		"Its smoke clings to you. So does the smell." },
				{ "Egg Robo",		10, Rarity::RARE,		"Robotnik's best student. Same silhouette." },
				{ "Spikebonker",	11, Rarity::UNCOMMON,	"Shares its spiky ball with everyone." },
				{ "Chainspike",		11, Rarity::RARE,		"Spikes left, spikes right. Pick one." },
				{ "Mecha Sonic",	10, Rarity::LEGEND,		"It came for its army. Now it's in it." }
			};

			Collection gCollection;
			bool gLoaded = false;

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr == file)
					return;
				std::string text(8 * 1024, 0);
				text.resize(fread(&text[0], 1, text.size(), file));
				fclose(file);
				gCollection.fromText(text);
			}

			void save()
			{
				const std::string text = gCollection.toText();
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Badnik Radar: could not save " << FILE_PATH);
				});
			}

			uint32_t getDate()
			{
				const profile::LocalTime local = profile::getLocalTime();
				return (uint32_t)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
			}

			uint64_t nextRandom(uint64_t& state)
			{
				state += 0x9e3779b97f4a7c15ull;
				uint64_t value = state;
				value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ull;
				value = (value ^ (value >> 27)) * 0x94d049bb133111ebull;
				return value ^ (value >> 31);
			}
		}


		const Info& getInfo(int index)
		{
			return INFOS[std::max(0, std::min(index, NUM_BADNIKS - 1))];
		}

		int getZone(uint8_t zone)
		{
			if (zone < NUM_ZONES)
				return zone;
			return (zone == 0x0c) ? 11 : (zone == 0x16) ? 9 : -1;		// Doomsday, and the end of Lava Reef
		}


		int Collection::getNumKinds() const
		{
			return (int)std::count_if(mCounts, mCounts + NUM_BADNIKS, [](uint16_t count) { return count != 0; });
		}

		int Collection::getNumGold() const
		{
			int count = 0;
			for (int k = 0; k < NUM_BADNIKS; ++k)
				count += hasGold(k) ? 1 : 0;
			return count;
		}

		int Collection::getNumInZone(int zone, int& outTotal) const
		{
			int count = 0;
			outTotal = 0;
			for (int k = 0; k < LEGEND; ++k)
			{
				if (INFOS[k].mZone == zone)
				{
					++outTotal;
					count += (mCounts[k] != 0) ? 1 : 0;
				}
			}
			return count;
		}

		int Collection::getSignalsLeft(uint32_t date, bool secondDish) const
		{
			const int signals = 1 + (secondDish ? 1 : 0) + ((mFriendDate == date) ? 1 : 0);
			return std::max(signals - ((mDate == date) ? mCaughtToday : 0), 0);
		}

		Signal Collection::getSignal(uint64_t seed, uint32_t date, int zone, bool lure, bool goldDetector) const
		{
			Signal signal;
			uint64_t state = seed ^ ((uint64_t)date * 0x2545f4914f6cdd1dull) ^ ((uint64_t)((mDate == date) ? mCaughtToday : 0) << 56);
			const bool fromHere = (nextRandom(state) % 8 != 0);
			const uint64_t goldRandom = nextRandom(state);
			signal.mGold = goldDetector && (goldRandom % 8 == 0);

			const bool complete = std::all_of(mCounts, mCounts + LEGEND, [](uint16_t count) { return count != 0; });
			if (complete && mCounts[LEGEND] == 0)
			{
				signal.mIndex = LEGEND;
				return signal;
			}

			// Where it comes from: here, if there's still one missing
			int total = 0;
			const bool onlyHere = (zone >= 0 && fromHere && (complete || getNumInZone(zone, total) < total));
			uint32_t weights[NUM_BADNIKS] = { 0 };
			uint32_t sum = 0;
			for (int k = 0; k < NUM_BADNIKS; ++k)
			{
				if ((k == LEGEND && !complete) || (onlyHere && INFOS[k].mZone != zone))
					continue;
				static const uint32_t WEIGHTS[4] = { 40, 20, 8, 4 };
				weights[k] = WEIGHTS[(int)INFOS[k].mRarity];
				if (lure && INFOS[k].mRarity >= Rarity::RARE)
					weights[k] *= 4;
				const bool missing = (mCounts[k] == 0) || (signal.mGold && !hasGold(k));
				if (!missing)
					weights[k] = std::max<uint32_t>(weights[k] / 8, 1);
				sum += weights[k];
			}
			uint32_t position = (uint32_t)(nextRandom(state) % sum);
			for (int k = 0; k < NUM_BADNIKS; ++k)
			{
				if (position < weights[k])
				{
					signal.mIndex = k;
					break;
				}
				position -= weights[k];
			}
			return signal;
		}

		bool Collection::onFriendNearby(uint32_t date)
		{
			if (mFriendDate == date)
				return false;
			mFriendDate = date;
			return true;
		}

		Collection::Catch Collection::add(const Signal& signal, uint32_t date)
		{
			Catch result;
			if (signal.mIndex < 0 || signal.mIndex >= NUM_BADNIKS)
				return result;
			if (mDate != date)
			{
				mDate = date;
				mCaughtToday = 0;
			}
			++mCaughtToday;
			uint16_t& count = mCounts[signal.mIndex];
			result.mIsNew = (count == 0);
			if (count < 9999)
				++count;
			if (signal.mGold)
			{
				result.mIsNewGold = !hasGold(signal.mIndex);
				mGold |= (1ull << signal.mIndex);
			}
			if (result.mIsNew && signal.mIndex != LEGEND)
			{
				int total = 0;
				result.mZoneDone = (getNumInZone(INFOS[signal.mIndex].mZone, total) == total);
				result.mAllDone = std::all_of(mCounts, mCounts + LEGEND, [](uint16_t other) { return other != 0; });
			}
			return result;
		}

		std::string Collection::toText() const
		{
			char line[100];
			snprintf(line, sizeof(line), "%s\ncaught=%u %d\nfriend=%u\n", FIRST_LINE, (unsigned)mDate, mCaughtToday, (unsigned)mFriendDate);
			std::string text = line;
			for (int k = 0; k < NUM_BADNIKS; ++k)
			{
				if (mCounts[k] != 0)
				{
					snprintf(line, sizeof(line), "%d %u %d\n", k, (unsigned)mCounts[k], hasGold(k) ? 1 : 0);
					text += line;
				}
			}
			return text;
		}

		void Collection::fromText(const std::string& text)
		{
			*this = Collection();
			if (text.compare(0, std::char_traits<char>::length(FIRST_LINE), FIRST_LINE) != 0)
				return;
			size_t position = 0;
			while (position < text.size())
			{
				const size_t end = text.find('\n', position);
				if (end == std::string::npos)
					break;			// Cut off
				const std::string line = text.substr(position, end - position);
				position = end + 1;

				unsigned date = 0;
				unsigned count = 0;
				int number = 0;
				int gold = 0;
				if (sscanf(line.c_str(), "caught=%u %d", &date, &number) == 2)
				{
					mDate = date;
					mCaughtToday = std::max(0, std::min(number, 100));
				}
				else if (sscanf(line.c_str(), "friend=%u", &date) == 1)
				{
					mFriendDate = date;
				}
				else if (sscanf(line.c_str(), "%d %u %d", &number, &count, &gold) == 3 && number >= 0 && number < NUM_BADNIKS && count > 0)
				{
					mCounts[number] = (uint16_t)std::min(count, 9999u);
					if (gold != 0)
						mGold |= (1ull << number);
				}
			}
		}


		const Collection& get()
		{
			load();
			return gCollection;
		}

		int getSignalsLeft()
		{
			return ringbank::has(ringbank::Upgrade::BADNIK_RADAR) ? get().getSignalsLeft(getDate(), ringbank::has(ringbank::Upgrade::SECOND_DISH)) : 0;
		}

		bool wasFriendNearby()
		{
			return get().wasFriendNearby(getDate());
		}

		Signal getSignal(int zone)
		{
			return get().getSignal(journal::getSwapId(), getDate(), zone, ringbank::has(ringbank::Upgrade::LURE), ringbank::has(ringbank::Upgrade::GOLD_DETECTOR));
		}

		Collection::Catch add(const Signal& signal)
		{
			load();
			const Collection::Catch result = gCollection.add(signal, getDate());
			save();
			return result;
		}

		bool onFriendNearby()
		{
			if (!ringbank::has(ringbank::Upgrade::BADNIK_RADAR))
				return false;
			load();
			if (!gCollection.onFriendNearby(getDate()))
				return false;
			save();
			return true;
		}
	}
}

#endif
