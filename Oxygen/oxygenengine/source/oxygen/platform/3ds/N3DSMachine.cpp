/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the Act Machine pays for its acts, and what it remembers of them (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMachine.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"

#include <algorithm>
#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace machine
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_machine.txt";
			const int MOST_COUNTED_RINGS = 300;		// Of a single act
			const int MOST_COUNTED_ACTS = 20;		// Of a gauntlet

			Records gRecords;
			bool gLoaded = false;

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				if (FILE* file = fopen(FILE_PATH, "r"))
				{
					char buffer[1024];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gRecords.fromText(std::string(buffer, size));
				}
			}

			void save()
			{
				const std::string text = gRecords.toText();
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Act Machine: could not save " << FILE_PATH);
				});
			}

			const Reward& pay(const Reward& reward)
			{
				save();
				if (reward.mRings > 0)
					ringbank::payBonus(reward.mRings);
				if (reward.mXp > 0)
					challenges::addXp(reward.mXp);
				if (reward.mVouchers > 0)
					journal::addVouchers((int)reward.mVouchers);
				for (uint32_t k = 0; k < reward.mBoxes; ++k)
					journal::addBonusBox();
				RMX_LOG_INFO("Act Machine: pays " << reward.mRings << " rings, " << reward.mXp << " XP, " << reward.mVouchers << " vouchers, " << reward.mBoxes << " boxes");
				return reward;
			}
		}

		void Reward::add(const Reward& other)
		{
			mRings += other.mRings;
			mXp += other.mXp;
			mVouchers += other.mVouchers;
			mBoxes += other.mBoxes;
			mIsNewMedal = mIsNewMedal || other.mIsNewMedal;
			mIsRecord = mIsRecord || other.mIsRecord;
			mIsFirstToday = mIsFirstToday || other.mIsFirstToday;
		}

		int getGoodSeconds(const Result& result)
		{
			return result.mIsDuel ? GOOD_DUEL_SECONDS : (25 + result.mWidth / 110 + (result.mHasBoss ? 45 : 0));
		}

		int getPoints(const Result& result)
		{
			const int good = getGoodSeconds(result);
			const int late = std::max(result.mSeconds - good, 0);
			const int time = std::max(50 - late * 50 / std::max(good, 1), 0);		// Nothing for twice as long
			const int rings = result.mIsDuel ? 30 : (std::max(0, std::min(result.mRings, 60)) / 2);		// There are hardly any
			const int care = std::max(20 - result.mHits * 5 - result.mLives * 10, 0);
			return time + rings + care;
		}

		Rank getRank(const Result& result)
		{
			const int points = getPoints(result);
			return (points >= 85 && result.mLives == 0) ? Rank::S : (points >= 65) ? Rank::A : (points >= 40) ? Rank::B : Rank::C;
		}

		Rank getTogether(Rank first, Rank second)
		{
			return (Rank)(((int)first + (int)second) / 2);		// An S takes two of them
		}

		Reward Records::onAct(const Result& result, uint32_t date)
		{
			static const uint32_t RINGS[4] = { 50, 100, 200, 400 };
			static const uint32_t XP[4] = { 5, 10, 15, 25 };
			const int rank = (int)getRank(result);
			Reward reward;
			reward.mRings = RINGS[rank] + (uint32_t)std::max(0, std::min(result.mRings, MOST_COUNTED_RINGS));
			reward.mXp = XP[rank];
			if (date != 0 && mFirstDate != date)
			{
				mFirstDate = date;
				reward.mIsFirstToday = true;
				reward.mRings *= 2;
				reward.mXp *= 2;
			}
			++mActs;
			if (result.mHasBoss)
				++mBosses;
			if (mActs % ACTS_PER_BOX == 0)
				reward.mBoxes = 1;
			return reward;
		}

		Reward Records::onZone(int theme, Rank rank, uint32_t date)
		{
			static const uint32_t RINGS[4] = { 500, 750, 1000, 1500 };
			static const uint32_t XP[4] = { 40, 50, 70, 100 };
			Reward reward;
			reward.mRings = RINGS[(int)rank];
			reward.mXp = XP[(int)rank];
			++mZones;
			if (date != 0 && mVoucherDate != date)
			{
				mVoucherDate = date;
				reward.mVouchers = 1;
			}
			if (theme >= 0 && theme < NUM_THEMES && mMedals[theme] < (uint8_t)rank + 1)
			{
				if (mMedals[theme] == 0)
					reward.mBoxes = 1;
				mMedals[theme] = (uint8_t)rank + 1;
				reward.mIsNewMedal = true;
			}
			return reward;
		}

		Reward Records::onGauntlet(int acts, uint32_t date)
		{
			Reward reward;
			++mGauntlets;
			if (acts <= 0)
				return reward;
			const uint32_t counted = (uint32_t)std::min(acts, MOST_COUNTED_ACTS);
			reward.mRings = 100 * counted * (counted + 1) / 2;
			reward.mXp = 15 * counted;
			if (acts >= 3 && date != 0 && mGauntletDate != date)
			{
				mGauntletDate = date;
				reward.mVouchers = 1 + (uint32_t)std::min(acts / 5, 2);
			}
			if ((uint32_t)acts > mGauntletBest)
			{
				mGauntletBest = (uint32_t)acts;
				reward.mIsRecord = true;
			}
			return reward;
		}

		Reward Records::onDuel(int seconds, Rank rank, uint32_t date)
		{
			static const uint32_t RINGS[4] = { 1000, 1500, 2000, 3000 };
			static const uint32_t XP[4] = { 60, 80, 100, 150 };
			Reward reward;
			reward.mRings = RINGS[(int)rank];
			reward.mXp = XP[(int)rank];
			if (mDuels == 0)
				reward.mBoxes = 1;
			++mDuels;
			if (date != 0 && mDuelDate != date)
			{
				mDuelDate = date;
				reward.mVouchers = 1;
			}
			else
			{
				reward.mRings /= 4;			// He gets rebuilt quickly, but there's not much to get from the same scrap
				reward.mXp /= 4;
			}
			if (seconds > 0 && (mDuelBest == 0 || (uint32_t)seconds < mDuelBest))
			{
				reward.mIsRecord = (mDuelBest != 0);
				mDuelBest = (uint32_t)seconds;
			}
			return reward;
		}

		int Records::getNumMedals() const
		{
			return (int)std::count_if(std::begin(mMedals), std::end(mMedals), [](uint8_t medal) { return medal != 0; });
		}

		std::string Records::toText() const
		{
			char text[400];
			snprintf(text, sizeof(text), "acts=%u\nzones=%u\nbosses=%u\ngauntlets=%u\nbest=%u\nfirst=%u\nvoucher=%u\ngauntlet=%u\nduels=%u\nduelbest=%u\nduel=%u\nmedals=", (unsigned)mActs, (unsigned)mZones, (unsigned)mBosses,
					 (unsigned)mGauntlets, (unsigned)mGauntletBest, (unsigned)mFirstDate, (unsigned)mVoucherDate, (unsigned)mGauntletDate, (unsigned)mDuels, (unsigned)mDuelBest, (unsigned)mDuelDate);
			std::string result = text;
			for (const uint8_t medal : mMedals)
				result += (char)('0' + medal);
			return result + "\n";
		}

		void Records::fromText(const std::string& text)
		{
			*this = Records();
			struct Value { const char* mName; uint32_t* mTarget; };
			const Value values[] =
			{
				{ "acts=", &mActs }, { "zones=", &mZones }, { "bosses=", &mBosses }, { "gauntlets=", &mGauntlets }, { "best=", &mGauntletBest }, { "first=", &mFirstDate },
				{ "voucher=", &mVoucherDate }, { "gauntlet=", &mGauntletDate }, { "duels=", &mDuels }, { "duelbest=", &mDuelBest }, { "duel=", &mDuelDate }
			};
			size_t position = 0;
			while (position < text.length())
			{
				const size_t end = std::min(text.find('\n', position), text.length());
				const std::string line = text.substr(position, end - position);
				position = end + 1;
				for (const Value& value : values)
				{
					const size_t length = strlen(value.mName);
					if (line.compare(0, length, value.mName) == 0)
						*value.mTarget = (uint32_t)strtoul(line.c_str() + length, nullptr, 10);
				}
				if (line.compare(0, 7, "medals=") == 0)
				{
					for (size_t k = 0; k < (size_t)NUM_THEMES && 7 + k < line.length(); ++k)
						mMedals[k] = (line[7 + k] >= '0' && line[7 + k] <= '4') ? (uint8_t)(line[7 + k] - '0') : 0;
				}
			}
		}

		const Records& get()
		{
			load();
			return gRecords;
		}

		Reward payAct(const Result& result)
		{
			load();
			return pay(gRecords.onAct(result, chaos::get().mDate));
		}

		Reward payZone(int theme, Rank rank)
		{
			load();
			return pay(gRecords.onZone(theme, rank, chaos::get().mDate));
		}

		Reward payDuel(int seconds, Rank rank)
		{
			load();
			return pay(gRecords.onDuel(seconds, rank, chaos::get().mDate));
		}

		Reward payGauntlet(int acts)
		{
			load();
			return pay(gRecords.onGauntlet(acts, chaos::get().mDate));
		}
	}
}

#endif
