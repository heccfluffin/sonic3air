/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what's in Robotnik's capsule machine (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSCapsules.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"

#include <3ds.h>

#include <stdio.h>
#include <string.h>
#include <algorithm>


namespace n3ds
{
	namespace capsules
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_capsules.txt";
			const char* const FIRST_LINE = "capsules 1";

			const Info CAST[NUM_FIGURES - badniks::NUM_BADNIKS] =
			{
				{ "Sonic",			Rarity::RARE,		"Robotnik says it's for throwing darts at." },
				{ "Tails",			Rarity::RARE,		"The tails really spin. Keep away from soup." },
				{ "Knuckles",		Rarity::RARE,		"Comes with a switch that opens your floor." },
				{ "Flicky",			Rarity::UNCOMMON,	"Was inside of another figure. Free at last!" },
				{ "Ring Monitor",	Rarity::UNCOMMON,	"Ten rings inside. No, you can't have them." },
				{ "S Monitor",		Rarity::LEGEND,		"Nobody at the factory remembers making it." },
				{ "Dr. Robotnik",	Rarity::LEGEND,		"His favorite. He modeled for it for weeks." },
				{ "Giant Ring",		Rarity::RARE,		"Leads to a very, very small special stage." }
			};

			const uint32_t GOLD_PERCENT = 6;

			Collection gCollection;
			bool gLoaded = false;

			uint32_t mix(uint32_t value)
			{
				value ^= value >> 16;
				value *= 0x7feb352dul;
				value ^= value >> 15;
				value *= 0x846ca68bul;
				value ^= value >> 16;
				return value;
			}

			uint32_t getWeight(Rarity rarity)
			{
				switch (rarity)
				{
					case Rarity::COMMON:	return 10;
					case Rarity::UNCOMMON:	return 6;
					case Rarity::RARE:		return 3;
					default:				return 1;
				}
			}

			void save()
			{
				const std::string text = gCollection.toText();
				filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Capsules: could not save");
				});
			}
		}


		Info getInfo(int figure)
		{
			if (figure >= badniks::NUM_BADNIKS)
				return CAST[std::min(figure, NUM_FIGURES - 1) - badniks::NUM_BADNIKS];
			const badniks::Info& info = badniks::getInfo(std::max(figure, 0));
			return Info { info.mName, info.mRarity, info.mNote };
		}

		uint32_t getDoubleRings(Rarity rarity)
		{
			switch (rarity)
			{
				case Rarity::COMMON:	return 50;
				case Rarity::UNCOMMON:	return 100;
				case Rarity::RARE:		return 200;
				default:				return 500;
			}
		}


		int Collection::getNumKinds() const
		{
			return (int)(NUM_FIGURES - std::count(mCounts, mCounts + NUM_FIGURES, (uint16_t)0));
		}

		int Collection::getNumGold() const
		{
			int count = 0;
			for (int k = 0; k < NUM_FIGURES; ++k)
				count += hasGold(k) ? 1 : 0;
			return count;
		}

		Capsule Collection::open(uint32_t random)
		{
			Capsule capsule;
			const int kinds = getNumKinds();
			const bool onlyNew = (kinds < NUM_FIGURES && mDoubles >= SURE_AFTER);
			uint32_t total = 0;
			for (int k = 0; k < NUM_FIGURES; ++k)
				total += (onlyNew && mCounts[k] > 0) ? 0 : getWeight(getInfo(k).mRarity);
			uint32_t place = mix(random) % total;
			for (int k = 0; k < NUM_FIGURES; ++k)
			{
				if (onlyNew && mCounts[k] > 0)
					continue;
				const uint32_t weight = getWeight(getInfo(k).mRarity);
				if (place < weight)
				{
					capsule.mFigure = k;
					break;
				}
				place -= weight;
			}

			// With all of them on the shelves, it's about the gold ones: twice as many
			capsule.mIsGold = (mix(random ^ 0x474f4c44ul) % 100 < GOLD_PERCENT * ((kinds == NUM_FIGURES) ? 2 : 1));
			capsule.mIsNew = (mCounts[capsule.mFigure] == 0);
			capsule.mIsNewGold = (capsule.mIsGold && !hasGold(capsule.mFigure));
			if (mCounts[capsule.mFigure] < 0xffff)
				++mCounts[capsule.mFigure];
			if (mOpened < 0xffffffffu)
				++mOpened;

			const uint32_t rings = getDoubleRings(getInfo(capsule.mFigure).mRarity);
			if (capsule.mIsNew)
			{
				mDoubles = 0;
				capsule.mHasBox = ((kinds + 1) % BOX_EVERY == 0);
				if (kinds + 1 == NUM_FIGURES)
				{
					capsule.mAllDone = true;
					capsule.mRings += ALL_RINGS;
				}
			}
			else
			{
				++mDoubles;
				capsule.mRings += rings;
			}
			if (capsule.mIsNewGold)
			{
				mGold |= (1ull << capsule.mFigure);
				capsule.mRings += rings * 3;
				if (getNumGold() == NUM_FIGURES)
				{
					capsule.mAllGold = true;
					capsule.mRings += ALL_GOLD_RINGS;
				}
			}
			else if (capsule.mIsGold)
			{
				capsule.mRings += rings * 3;
			}
			return capsule;
		}

		std::string Collection::toText() const
		{
			char buffer[64];
			std::string text = std::string(FIRST_LINE) + "\n";
			snprintf(buffer, sizeof(buffer), "opened=%lu %d\n", (unsigned long)mOpened, mDoubles);
			text += buffer;
			for (int k = 0; k < NUM_FIGURES; ++k)
			{
				if (mCounts[k] == 0)
					continue;
				snprintf(buffer, sizeof(buffer), "figure=%d %d %d\n", k, (int)mCounts[k], hasGold(k) ? 1 : 0);
				text += buffer;
			}
			return text;
		}

		void Collection::fromText(const std::string& text)
		{
			*this = Collection();
			if (text.compare(0, strlen(FIRST_LINE), FIRST_LINE) != 0)
				return;
			size_t position = 0;
			while (position < text.size())
			{
				const size_t end = text.find('\n', position);
				if (end == std::string::npos)
					break;			// Cut off
				const std::string line = text.substr(position, end - position);
				position = end + 1;
				unsigned long opened = 0;
				int values[3] = { 0 };
				if (sscanf(line.c_str(), "opened=%lu %d", &opened, &values[0]) == 2)
				{
					mOpened = (uint32_t)opened;
					mDoubles = std::max(0, std::min(values[0], 1000));
				}
				else if (sscanf(line.c_str(), "figure=%d %d %d", &values[0], &values[1], &values[2]) == 3 && values[0] >= 0 && values[0] < NUM_FIGURES)
				{
					mCounts[values[0]] = (uint16_t)std::max(0, std::min(values[1], 0xffff));
					if (values[2] != 0 && values[1] > 0)
						mGold |= (1ull << values[0]);
				}
			}
		}


		const Collection& get()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					char buffer[2048];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gCollection.fromText(std::string(buffer, size));
				}
			}
			return gCollection;
		}

		bool buy(int count, std::vector<Capsule>& outCapsules)
		{
			get();
			outCapsules.clear();
			if (!journal::useVoucher(count))
				return false;
			uint32_t rings = 0;
			uint32_t xp = 0;
			for (int k = 0; k < count; ++k)
			{
				const uint64_t tick = svcGetSystemTick();
				const Capsule capsule = gCollection.open((uint32_t)tick ^ (uint32_t)(tick >> 32) ^ (gCollection.getOpened() * 0x9e3779b1ul));
				outCapsules.push_back(capsule);
				rings += capsule.mRings;
				if (capsule.mHasBox)
					journal::addBonusBox();
				if (capsule.mAllDone)
					xp += ALL_XP;
				RMX_LOG_INFO("Capsules: " << getInfo(capsule.mFigure).mName << (capsule.mIsGold ? " in gold" : "") << (capsule.mIsNew ? ", new" : "") << ", " << capsule.mRings << " rings, " << gCollection.getNumKinds() << " of " << NUM_FIGURES);
			}
			save();
			if (rings > 0)
				ringbank::payBonus(rings);
			if (xp > 0)
				challenges::addXp(xp);
			return true;
		}
	}
}

#endif
