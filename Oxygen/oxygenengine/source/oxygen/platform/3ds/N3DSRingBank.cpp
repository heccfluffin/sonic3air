/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Ring Bank (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSRingRush.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <3ds.h>
#include <inttypes.h>
#include <stdio.h>
#include <algorithm>


namespace n3ds
{
	namespace ringbank
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_ringbank.txt";
			const char* const FIRST_LINE = "ringbank 1";

			uint32_t getToday()
			{
				const profile::LocalTime local = profile::getLocalTime();
				return (uint32_t)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
			}

			// An act has 100 to 200 rings to collect: the first prize takes a few of them, the last one weeks
			const Prize PRIZES[] =
			{
				{ Prize::Kind::THEME,	 8,						500 },
				{ Prize::Kind::BOX,		 1,						1500 },
				{ Prize::Kind::PRANK,	 friends::PRANK_RAIN,	3000 },
				{ Prize::Kind::PRANK,	 friends::PRANK_SPRINGS, 4500 },
				{ Prize::Kind::VOUCHERS, 2,						6000 },
				{ Prize::Kind::PRANK,	 friends::PRANK_WEIGHT,	8000 },
				{ Prize::Kind::THEME,	 9,						10000 },
				{ Prize::Kind::PRANK,	 friends::PRANK_GOLD,	15000 },
				{ Prize::Kind::PRANK,	 friends::PRANK_BOUNCE,	18000 },
				{ Prize::Kind::VOUCHERS, 3,						22000 },
				{ Prize::Kind::THEME,	 10,					30000 }
			};
			const uint32_t NUM_PRIZES = sizeof(PRIZES) / sizeof(PRIZES[0]);
			const uint64_t MORE_EVERY = 10000;

			const uint32_t VAULT_PRICES[NUM_VAULTS] = { 0, 5000, 10000, 20000, 30000, 40000, 50000, 60000 };
			const uint32_t GADGET_PRICES[NUM_GADGETS] = { 1000, 500, 1200, 800 };		// Times the level
			const uint32_t MAX_LEVEL = 1000000;			// Nobody gets there

			const uint32_t UPGRADE_PRICES[NUM_UPGRADES] = { 300, 800, 1500, 2500, 4000, 8000 };

			Bank gBank;
			bool gLoaded = false;
			float gSaveIn = 0.0f;		// 0 for nothing to save
			float gMinute = 0.0f;
			int gUnsavedMinutes = 0;

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr == file)
					return;
				std::string text(16 * 1024, 0);
				text.resize(fread(&text[0], 1, text.size(), file));
				fclose(file);
				gBank.fromText(text);
			}
		}


		uint32_t getVaultPrice(int vault)
		{
			return VAULT_PRICES[vault];
		}

		uint32_t getLevelPrice(uint32_t level)
		{
			return level * 250;
		}

		uint32_t getVaultRate(int vault, uint32_t level)
		{
			if (level == 0)
				return 0;
			// One more at level 2, then at 4, 7, 11, 16...
			uint32_t rate = 1 + (uint32_t)vault / 3;
			for (uint32_t step = 1, next = 2; next <= level; ++step, next += step)
				++rate;
			return rate;
		}

		uint32_t getGadgetPrice(Gadget gadget, int level)
		{
			return GADGET_PRICES[(int)gadget] * (uint32_t)(level + 1);
		}

		uint32_t getHeistBonus(int saved, int vault, uint32_t level, uint32_t heist)
		{
			// 100 if nothing is missing, and more in a better vault or against better robbers
			const uint32_t rings = (uint32_t)std::max(saved, 0) * 2 + ((saved >= HEIST_RINGS) ? 40 : 0);
			return rings * (100 + (uint32_t)vault * 25 + (std::max<uint32_t>(level, 1) - 1) * 5 + (std::max<uint32_t>(heist, 1) - 1) * 10) / 100;
		}

		Prize getPrize(uint32_t index)
		{
			if (index < NUM_PRIZES)
				return PRIZES[index];
			// Boxes and vouchers forever
			const uint32_t more = index - NUM_PRIZES;
			Prize prize;
			prize.mKind = (more % 2 == 0) ? Prize::Kind::BOX : Prize::Kind::VOUCHERS;
			prize.mValue = (more % 2 == 0) ? 1 : 2;
			prize.mRings = PRIZES[NUM_PRIZES - 1].mRings + (uint64_t)(more + 1) * MORE_EVERY;
			return prize;
		}

		int findPrize(Prize::Kind kind, int value)
		{
			for (uint32_t k = 0; k < NUM_PRIZES; ++k)
			{
				if (PRIZES[k].mKind == kind && PRIZES[k].mValue == value)
					return (int)k;
			}
			return -1;
		}


		uint32_t getUpgradePrice(Upgrade upgrade)
		{
			return UPGRADE_PRICES[(int)upgrade];
		}

		bool needsBadnikRadar(Upgrade upgrade)
		{
			return (upgrade == Upgrade::SECOND_DISH || upgrade == Upgrade::LURE || upgrade == Upgrade::GOLD_DETECTOR);
		}


		uint64_t Bank::getBalance(uint64_t own) const
		{
			const uint64_t total = getTotal(own);
			return (total > mSpent) ? (total - mSpent) : 0;		// The journal may have started over
		}

		bool Bank::buy(Upgrade upgrade, uint64_t own)
		{
			if (has(upgrade) || getBalance(own) < getUpgradePrice(upgrade) || (needsBadnikRadar(upgrade) && !has(Upgrade::BADNIK_RADAR)))
				return false;
			mSpent += getUpgradePrice(upgrade);
			mUpgrades |= (1u << (int)upgrade);
			mChanged = true;
			return true;
		}

		bool Bank::spend(uint32_t rings, uint64_t own)
		{
			if (getBalance(own) < rings)
				return false;
			mSpent += rings;
			mChanged = true;
			return true;
		}

		uint32_t Bank::payInterest(uint32_t date)
		{
			if (!has(Upgrade::SAVINGS) || date == mInterestDate)
				return 0;
			mInterestDate = date;
			const uint32_t pay = getDailyPay();
			mInterest += pay;
			mChanged = true;
			return pay;
		}

		uint32_t Bank::getDailyPay() const
		{
			uint32_t pay = INTEREST;
			for (int k = 0; k < NUM_VAULTS; ++k)
			{
				if (!ownsVault(k))
					continue;
				pay += (k == 0) ? 0 : 50;
				pay += std::min<uint32_t>(std::max<uint32_t>(mVaults[k].mLevel, 1) - 1, 30) * 10;
			}
			return pay;
		}

		uint32_t Bank::getRingsPerMinute() const
		{
			uint32_t rings = has(Upgrade::SAVINGS) ? 1 : 0;
			for (int k = 0; k < NUM_VAULTS; ++k)
				rings += getVaultRate(k, mVaults[k].mLevel);
			return rings;
		}

		void Bank::onMinute()
		{
			mInterest += getRingsPerMinute();
		}

		void Bank::setStation(int station)
		{
			if (mStation == station)
				return;
			mStation = station;
			mChanged = true;
		}

		bool Bank::setCurrentVault(int vault)
		{
			if (!ownsVault(vault))
				return false;
			mChanged = mChanged || (mCurrentVault != vault);
			mCurrentVault = vault;
			return true;
		}

		bool Bank::buyVault(int vault, uint64_t own)
		{
			if (ownsVault(vault) || getBalance(own) < getVaultPrice(vault))
				return false;
			mSpent += getVaultPrice(vault);
			mVaults[vault].mLevel = 1;
			mCurrentVault = vault;
			mChanged = true;
			return true;
		}

		bool Bank::upgradeVault(int vault, uint64_t own)
		{
			uint32_t& level = mVaults[vault].mLevel;
			if (level == 0 || level >= MAX_LEVEL || getBalance(own) < getLevelPrice(level))
				return false;
			mSpent += getLevelPrice(level);
			++level;
			mChanged = true;
			return true;
		}

		uint32_t Bank::getVaultSteps() const
		{
			uint32_t steps = 0;
			for (const Vault& vault : mVaults)
				steps += vault.mLevel;
			for (const int level : mGadgets)
				steps += (uint32_t)level;
			return (steps > 0) ? (steps - 1) : 0;			// His first one was there from the start
		}

		bool Bank::buyGadget(Gadget gadget, uint64_t own)
		{
			int& level = mGadgets[(int)gadget];
			const uint32_t price = getGadgetPrice(gadget, level);
			if (level >= MAX_GADGET_LEVEL || getBalance(own) < price)
				return false;
			mSpent += price;
			++level;
			mChanged = true;
			return true;
		}

		bool Bank::isHeistOpen(int vault, uint32_t date) const
		{
			return ownsVault(vault) && (mVaults[vault].mDate != date || mVaults[vault].mPaid == 0);
		}

		uint32_t Bank::payDaily(uint32_t date, int saved, uint32_t score)
		{
			if (mDailyDate != date)
			{
				mDailyDate = date;
				mDailyPaid = 0;
				mDailyBest = 0;
			}
			const int rings = std::min(std::max(saved, 0), HEIST_RINGS);
			const uint32_t bonus = (uint32_t)rings * 4 + ((rings >= HEIST_RINGS) ? 80 : 0);
			const uint32_t paid = (bonus > mDailyPaid) ? (bonus - mDailyPaid) : 0;
			mDailyPaid += paid;
			mDailyBest = std::max(mDailyBest, score);
			mInterest += paid;
			mChanged = true;
			return paid;
		}

		uint32_t Bank::payRaid(uint32_t date, uint32_t rings)
		{
			if (mRaidDate != date)
			{
				mRaidDate = date;
				mRaids = 0;
			}
			if (rings == 0 || mRaids >= MAX_PAID_RAIDS)
				return 0;
			++mRaids;
			mInterest += rings;
			mChanged = true;
			return rings;
		}

		uint32_t Bank::payRush(uint32_t date, uint32_t rings)
		{
			if (mRushDate != date)
			{
				mRushDate = date;
				mRushPaid = 0;
			}
			const uint32_t paid = (rings > mRushPaid) ? (rings - mRushPaid) : 0;
			mRushPaid += paid;
			mRushBest = std::max(mRushBest, rings);
			++mRushes;
			mInterest += paid;
			mChanged = true;
			return paid;
		}

		bool Bank::announceRush(uint64_t own)
		{
			if (mRushAnnounced || getTotal(own) < ringrush::UNLOCK_RINGS)
				return false;
			mRushAnnounced = true;
			mChanged = true;
			return true;
		}

		uint32_t Bank::payHeist(int index, uint32_t date, int saved, uint32_t score, bool isAlarm, int jackpots)
		{
			Vault& vault = mVaults[index];
			const uint32_t bonus = getHeistBonus(std::min(saved, HEIST_RINGS), index, vault.mLevel, vault.mHeist) + (uint32_t)std::max(jackpots, 0) * JACKPOT;
			uint32_t paid = 0;
			if (isAlarm)
			{
				paid = bonus * 2;
			}
			else
			{
				if (vault.mDate != date)
				{
					vault.mDate = date;
					vault.mPaid = 0;
				}
				paid = (bonus > vault.mPaid) ? (bonus - vault.mPaid) : 0;
				vault.mPaid += paid;
			}
			mInterest += paid;
			vault.mBestScore = std::max(vault.mBestScore, score);
			// Beaten robbers learn from it; those who got everything get careless
			if (saved * 2 >= HEIST_RINGS)
				vault.mHeist = std::min(vault.mHeist + 1, MAX_LEVEL);
			else if (saved <= 0)
				vault.mHeist = std::max<uint32_t>(vault.mHeist, 2) - 1;
			mChanged = true;
			return paid;
		}

		uint32_t Bank::getLuckyRing() const
		{
			return LUCKY_RING + (mVaults[mCurrentVault].mLevel - 1) * 5;
		}

		uint32_t Bank::payLuckyRing(uint32_t date)
		{
			if (mLuckyDate == date)
				return 0;
			mLuckyDate = date;
			mInterest += getLuckyRing();
			mChanged = true;
			return getLuckyRing();
		}

		bool Bank::isFull(uint64_t own) const
		{
			return getTotal(own) >= getPrize(mTaken).mRings;
		}

		void Bank::getLevel(uint64_t own, uint64_t& outRings, uint64_t& outSize) const
		{
			const uint64_t start = (mTaken == 0) ? 0 : getPrize(mTaken - 1).mRings;
			const uint64_t total = getTotal(own);
			outSize = getPrize(mTaken).mRings - start;
			outRings = (total <= start) ? 0 : std::min(total - start, outSize);
		}

		bool Bank::isTaken(Prize::Kind kind, int value) const
		{
			const int index = findPrize(kind, value);
			return (index >= 0 && (uint32_t)index < mTaken);
		}

		uint32_t Bank::onFriend(uint64_t id, uint64_t rings, uint32_t day)
		{
			if (id == 0)
				return 0;
			auto it = std::find_if(mFriends.begin(), mFriends.end(), [id](const Friend& other) { return other.mId == id; });
			uint32_t added = 0;
			if (it == mFriends.end())
			{
				if (mFriends.size() >= MAX_FRIENDS)
					mFriends.erase(mFriends.begin());
				Friend newFriend;
				newFriend.mId = id;
				newFriend.mRings = rings;
				newFriend.mDay = day;
				added = newFriend.mToday = (uint32_t)std::min<uint64_t>(rings, FIRST_TIME);
				mFriends.push_back(newFriend);
				mChanged = true;
			}
			else
			{
				if (it->mRings == rings)
					return 0;
				Friend other = *it;
				if (other.mDay != day)
				{
					other.mDay = day;
					other.mToday = 0;
				}
				// Less than before: they started over
				if (rings > other.mRings)
					added = (uint32_t)std::min<uint64_t>(rings - other.mRings, (uint64_t)MAX_PER_DAY - std::min<uint32_t>(other.mToday, MAX_PER_DAY));
				other.mToday += added;
				other.mRings = rings;
				mFriends.erase(it);
				mFriends.push_back(other);
				mChanged = true;
			}
			mFromFriends += added;
			return added;
		}

		bool Bank::take(uint64_t own, Prize& outPrize)
		{
			if (!isFull(own))
				return false;
			outPrize = getPrize(mTaken);
			++mTaken;
			mChanged = true;
			return true;
		}

		std::string Bank::toText() const
		{
			char line[200];
			snprintf(line, sizeof(line), "%s\nprizes=%u\nfriends=%" PRIu64 "\n", FIRST_LINE, (unsigned)mTaken, mFromFriends);
			std::string text = line;
			snprintf(line, sizeof(line), "upgrades=%u\nspent=%" PRIu64 "\ninterest=%" PRIu64 "\ninterestdate=%u\nstation=%d\n", (unsigned)mUpgrades, mSpent, mInterest, (unsigned)mInterestDate, mStation);
			text += line;
			snprintf(line, sizeof(line), "lucky=%u\ndaily=%u %u %u\nraids=%u %u\n", (unsigned)mLuckyDate, (unsigned)mDailyDate, (unsigned)mDailyPaid, (unsigned)mDailyBest, (unsigned)mRaidDate, (unsigned)mRaids);
			text += line;
			snprintf(line, sizeof(line), "rush=%u %u %u %u %u\n", (unsigned)mRushDate, (unsigned)mRushPaid, (unsigned)mRushBest, (unsigned)mRushes, mRushAnnounced ? 1u : 0u);
			text += line;
			for (int k = 0; k < NUM_VAULTS; ++k)
			{
				const Vault& vault = mVaults[k];
				snprintf(line, sizeof(line), "vault=%d %u %u %u %u %u\n", k, (unsigned)vault.mLevel, (unsigned)vault.mHeist, (unsigned)vault.mDate, (unsigned)vault.mPaid, (unsigned)vault.mBestScore);
				text += line;
			}
			snprintf(line, sizeof(line), "current=%d\ngadgets=%d %d %d %d\n", mCurrentVault, mGadgets[0], mGadgets[1], mGadgets[2], mGadgets[3]);
			text += line;
			for (const Friend& other : mFriends)
			{
				snprintf(line, sizeof(line), "%016" PRIx64 " %" PRIu64 " %u %u\n", other.mId, other.mRings, (unsigned)other.mDay, (unsigned)other.mToday);
				text += line;
			}
			return text;
		}

		void Bank::fromText(const std::string& text)
		{
			*this = Bank();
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

				unsigned values[5];
				int index = 0;
				uint64_t number = 0;
				int station = -1;
				Friend other;
				if (sscanf(line.c_str(), "taken=%u", &values[0]) == 1)
				{
					// Up to b130 there were fewer: nobody loses one they had, and those in between are theirs now, too
					static const uint32_t NOW[9] = { 0, 1, 2, 3, 5, 7, 8, 10, 11 };
					mTaken = (values[0] < 9) ? NOW[values[0]] : (std::min<uint32_t>(values[0], 1000000) + 3);
				}
				else if (sscanf(line.c_str(), "prizes=%u", &values[0]) == 1)
				{
					mTaken = std::min<uint32_t>(values[0], 1000010);
				}
				else if (sscanf(line.c_str(), "friends=%" SCNu64, &number) == 1)
				{
					mFromFriends = std::min<uint64_t>(number, 1000000000000ull);
				}
				else if (sscanf(line.c_str(), "upgrades=%u", &values[0]) == 1)
				{
					mUpgrades = values[0] & ((1u << NUM_UPGRADES) - 1);
				}
				else if (sscanf(line.c_str(), "spent=%" SCNu64, &number) == 1)
				{
					mSpent = std::min<uint64_t>(number, 1000000000000ull);
				}
				else if (sscanf(line.c_str(), "interest=%" SCNu64, &number) == 1)
				{
					mInterest = std::min<uint64_t>(number, 1000000000000ull);
				}
				else if (sscanf(line.c_str(), "interestdate=%u", &values[0]) == 1)
				{
					mInterestDate = values[0];
				}
				else if (sscanf(line.c_str(), "station=%d", &station) == 1)
				{
					mStation = std::max(station, -1);
				}
				else if (sscanf(line.c_str(), "vault=%d %u %u %u %u %u", &index, &values[0], &values[1], &values[2], &values[3], &values[4]) == 6)
				{
					if (index >= 0 && index < NUM_VAULTS)
					{
						Vault& vault = mVaults[index];
						vault.mLevel = std::min<uint32_t>(std::max<uint32_t>(values[0], (index == 0) ? 1 : 0), MAX_LEVEL);
						vault.mHeist = std::min<uint32_t>(std::max<uint32_t>(values[1], 1), MAX_LEVEL);
						vault.mDate = values[2];
						vault.mPaid = values[3];
						vault.mBestScore = values[4];
					}
				}
				else if (sscanf(line.c_str(), "gadgets=%u %u %u %u", &values[0], &values[1], &values[2], &values[3]) == 4)
				{
					for (int k = 0; k < NUM_GADGETS; ++k)
						mGadgets[k] = (int)std::min<unsigned>(values[k], MAX_GADGET_LEVEL);
				}
				else if (sscanf(line.c_str(), "current=%d", &index) == 1)
				{
					if (index >= 0 && index < NUM_VAULTS && ownsVault(index))
						mCurrentVault = index;
				}
				else if (sscanf(line.c_str(), "daily=%u %u %u", &values[0], &values[1], &values[2]) == 3)
				{
					mDailyDate = values[0];
					mDailyPaid = values[1];
					mDailyBest = values[2];
				}
				else if (sscanf(line.c_str(), "rush=%u %u %u %u %u", &values[0], &values[1], &values[2], &values[3], &values[4]) == 5)
				{
					mRushDate = values[0];
					mRushPaid = values[1];
					mRushBest = values[2];
					mRushes = values[3];
					mRushAnnounced = (values[4] != 0);
				}
				else if (sscanf(line.c_str(), "raids=%u %u", &values[0], &values[1]) == 2)
				{
					mRaidDate = values[0];
					mRaids = values[1];
				}
				else if (sscanf(line.c_str(), "lucky=%u", &values[0]) == 1)
				{
					mLuckyDate = values[0];
				}
				else if (sscanf(line.c_str(), "%" SCNx64 " %" SCNu64 " %u %u", &other.mId, &other.mRings, &values[0], &values[1]) == 4 && other.mId != 0 && mFriends.size() < MAX_FRIENDS &&
						 std::none_of(mFriends.begin(), mFriends.end(), [&other](const Friend& known) { return known.mId == other.mId; }))
				{
					other.mDay = values[0];
					other.mToday = std::min<uint32_t>(values[1], MAX_PER_DAY);
					mFriends.push_back(other);
				}
			}
		}

		bool Bank::takeChanged()
		{
			const bool changed = mChanged;
			mChanged = false;
			return changed;
		}


		const Bank& get()
		{
			load();
			return gBank;
		}

		uint64_t getOwnRings()
		{
			return journal::get().mRings;
		}

		bool isFull()
		{
			return get().isFull(getOwnRings());
		}

		uint32_t onFriend(uint64_t id, uint64_t rings)
		{
			load();
			return gBank.onFriend(id, rings, (uint32_t)(osGetTime() / 86400000ull));
		}

		bool take(Prize& outPrize)
		{
			load();
			if (!gBank.take(getOwnRings(), outPrize))
				return false;
			save();			// Before the prize, so nobody gets it twice
			if (outPrize.mKind == Prize::Kind::VOUCHERS)
			{
				journal::addVouchers(outPrize.mValue);
			}
			else if (outPrize.mKind == Prize::Kind::BOX)
			{
				for (int k = 0; k < outPrize.mValue; ++k)
					journal::addBonusBox();
			}
			return true;
		}

		uint64_t getBalance()
		{
			return get().getBalance(getOwnRings());
		}

		bool has(Upgrade upgrade)
		{
			return get().has(upgrade);
		}

		bool buy(Upgrade upgrade)
		{
			load();
			if (!gBank.buy(upgrade, getOwnRings()))
				return false;
			save();
			return true;
		}

		uint32_t payInterest()
		{
			load();
			return gBank.payInterest(getToday());
		}

		bool setCurrentVault(int vault)
		{
			load();
			return gBank.setCurrentVault(vault);
		}

		bool buyVault(int vault)
		{
			load();
			if (!gBank.buyVault(vault, getOwnRings()))
				return false;
			save();
			return true;
		}

		bool upgradeVault(int vault)
		{
			load();
			if (!gBank.upgradeVault(vault, getOwnRings()))
				return false;
			save();
			return true;
		}

		bool spend(uint32_t rings)
		{
			load();
			return gBank.spend(rings, getOwnRings());		// "update" saves it
		}

		bool buyGadget(Gadget gadget)
		{
			load();
			if (!gBank.buyGadget(gadget, getOwnRings()))
				return false;
			save();
			return true;
		}

		bool isHeistOpen(int vault)
		{
			return get().isHeistOpen(vault, getToday());
		}

		bool isAnyHeistOpen()
		{
			for (int k = 0; k < NUM_VAULTS; ++k)
			{
				if (isHeistOpen(k))
					return true;
			}
			return false;
		}

		uint32_t payHeist(int vault, int saved, uint32_t score, bool isAlarm, int jackpots)
		{
			load();
			const uint32_t paid = gBank.payHeist(vault, getToday(), saved, score, isAlarm, jackpots);
			save();
			return paid;
		}

		uint32_t payDaily(int saved, uint32_t score)
		{
			load();
			const uint32_t paid = gBank.payDaily(getToday(), saved, score);
			save();
			return paid;
		}

		uint32_t getDailyBest()
		{
			return get().getDailyBest(getToday());
		}

		bool isDailyOpen()
		{
			return get().isDailyOpen(getToday());
		}

		uint32_t payRaid(uint32_t rings)
		{
			load();
			const uint32_t paid = gBank.payRaid(getToday(), rings);
			save();
			return paid;
		}

		uint32_t payRush(uint32_t rings)
		{
			load();
			const uint32_t paid = gBank.payRush(getToday(), rings);
			save();
			return paid;
		}

		uint32_t getRushToday()
		{
			return get().getRushToday(getToday());
		}

		bool isRushUnlocked()
		{
			return get().getTotal(getOwnRings()) >= ringrush::UNLOCK_RINGS;
		}

		bool announceRush()
		{
			load();
			if (!gBank.announceRush(getOwnRings()))
				return false;
			save();
			return true;
		}

		bool isLuckyRingOpen()
		{
			return get().isLuckyRingOpen(getToday());
		}

		uint32_t payLuckyRing()
		{
			load();
			const uint32_t paid = gBank.payLuckyRing(getToday());
			save();
			return paid;
		}

		void payBonus(uint32_t rings)
		{
			load();
			gBank.payBonus(rings);
			save();
		}

		void setStation(int station)
		{
			load();
			gBank.setStation(station);
		}

		bool hasTheme(int theme)
		{
			return findPrize(Prize::Kind::THEME, theme) < 0 || get().isTaken(Prize::Kind::THEME, theme);
		}

		bool hasPrank(int prank)
		{
			return findPrize(Prize::Kind::PRANK, prank) < 0 || get().isTaken(Prize::Kind::PRANK, prank);
		}

		void update(float timeElapsed)
		{
			load();
			gMinute += std::min(timeElapsed, 1.0f);		// Not for the time it was asleep
			if (gMinute >= 60.0f)
			{
				gMinute -= 60.0f;
				gBank.onMinute();
				if (++gUnsavedMinutes >= 10 && gSaveIn <= 0.0f)
					gSaveIn = 1.0f;
			}

			// A friend's rings come in all the time while they play, so this can wait: the SD card is slow. Nothing gets lost by that, the
			// next time they just bring more
			if (gBank.takeChanged() && gSaveIn <= 0.0f)
				gSaveIn = 60.0f;
			if (gSaveIn <= 0.0f)
				return;
			gSaveIn -= timeElapsed;
			if (gSaveIn <= 0.0f)
				save();
		}

		void save()
		{
			const bool changed = gBank.takeChanged() || gSaveIn != 0.0f || gUnsavedMinutes > 0;
			gSaveIn = 0.0f;
			gUnsavedMinutes = 0;
			if (!gLoaded || !changed)
				return;
			const std::string text = gBank.toText();
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("Ring Bank: could not save " << FILE_PATH);
			});
		}
	}
}

#endif
