/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: tells what's new to have or to buy, each thing once (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSUnlocks.h"
#include "oxygen/platform/3ds/N3DSBoxing.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>


namespace n3ds
{
	namespace unlocks
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_unlocks.txt";

			Log gLog;
			bool gLoaded = false;

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				if (FILE* file = fopen(FILE_PATH, "r"))
				{
					char buffer[512];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gLog.fromText(std::string(buffer, size));
				}
			}

			void save()
			{
				const std::string text = gLog.toText();
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Unlocks: could not save " << FILE_PATH);
				});
			}

			// Everything that's within reach now, and not only since the last time
			uint32_t getVaultsInReach(const State& state)
			{
				uint32_t result = state.mVaults;
				for (int k = 0; k < ringbank::NUM_VAULTS; ++k)
					result |= (state.mBalance >= ringbank::getVaultPrice(k)) ? (1u << k) : 0;
				return result;
			}

			uint32_t getUpgradesInReach(const State& state)
			{
				uint32_t result = state.mUpgrades;
				for (int k = 0; k < ringbank::NUM_UPGRADES; ++k)
				{
					const ringbank::Upgrade upgrade = (ringbank::Upgrade)k;
					const bool isSold = !ringbank::needsBadnikRadar(upgrade) || (state.mUpgrades & (1u << (int)ringbank::Upgrade::BADNIK_RADAR)) != 0;
					result |= (isSold && state.mBalance >= ringbank::getUpgradePrice(upgrade)) ? (1u << k) : 0;
				}
				return result;
			}

			// Which of Wawario's pranks is won where: each one in a place that fits
			struct WonPrank
			{
				int mPrank;
				int mZone;
				const char* mPlace;
			};
			const WonPrank WON_PRANKS[] =
			{
				{ friends::PRANK_KICK,			 0x00, "Angel Island 2" },
				{ friends::SHOWN_WAWARIO_TAXES,	 0x03, "Carnival Night 2" },		// That's where the money is
				{ friends::SHOWN_WAWARIO_WINDOW, 0x06, "Launch Base 2" },			// Knuckles has already been thrown there
				{ friends::SHOWN_WAWARIO_PIN,	 0x05, "Ice Cap 2" }				// The smoothest lane of them all
			};

			const WonPrank* findWonPrank(int prank)
			{
				for (const WonPrank& entry : WON_PRANKS)
				{
					if (entry.mPrank == prank)
						return &entry;
				}
				return nullptr;
			}

			// Mini bosses don't count, so that's -1 for those
			int getZoneWon(uint16_t zoneAct)
			{
				const int zone = zoneAct >> 8;
				switch (zone)
				{
					case 0xff:	return 13;		// His castle
					case 0x17:	return 0x0b;	// Death Egg's last one
					case 0x16:	return 0x09;	// Lava Reef's last one is in an act of its own, and Hidden Palace is the other one
					case 0x0a:
					case 0x0c:	return zone;	// Just one act
					default:	return (zone < 0x0b && (zoneAct & 0xff) == 1) ? zone : -1;
				}
			}

			int getHighest(uint32_t bits)
			{
				int result = -1;
				for (; bits != 0; bits >>= 1)
					++result;
				return result;
			}
		}


		bool Log::take(const State& state, News& outNews)
		{
			const uint32_t vaults = getVaultsInReach(state);
			const uint32_t upgrades = getUpgradesInReach(state);
			if (!mHasStarted)
			{
				mHasStarted = true;
				mVaults = vaults;
				mUpgrades = upgrades;
				mPrizes = state.mPrizes;
				mMedalLevel = state.mMedalLevel;
				mHasPet = (state.mBadniks > 0);
				mHasEmeralds = (state.mEmeralds >= chaos::EMERALD_SET);
				mKnowsWawario = state.mKnowsWawario;
				mTitleTold = getNumWawarioWins();
				return false;
			}

			mHasEmeralds = mHasEmeralds && (state.mEmeralds >= chaos::EMERALD_SET);
			while (mPrizes < state.mPrizes)
			{
				const ringbank::Prize prize = ringbank::getPrize(mPrizes++);
				if (prize.mKind != ringbank::Prize::Kind::THEME && prize.mKind != ringbank::Prize::Kind::PRANK)
					continue;
				outNews.mKind = (prize.mKind == ringbank::Prize::Kind::THEME) ? News::Kind::THEME : News::Kind::PRANK;
				outNews.mValue = prize.mValue;
				return true;
			}
			if (mMedalLevel < state.mMedalLevel)
			{
				const int before = challenges::getSlotsForLevel(mMedalLevel);
				const int now = challenges::getSlotsForLevel(state.mMedalLevel);
				mMedalLevel = state.mMedalLevel;
				if (now > before)
				{
					outNews.mKind = News::Kind::CHALLENGE;
					outNews.mValue = now - 1;
					return true;
				}
			}
			if (!mHasEmeralds && state.mEmeralds >= chaos::EMERALD_SET)
			{
				mHasEmeralds = true;
				outNews.mKind = News::Kind::EMERALDS;
				return true;
			}
			if (!mHasPet && state.mBadniks > 0)
			{
				mHasPet = true;
				outNews.mKind = News::Kind::PET;
				return true;
			}
			if (!mKnowsWawario && state.mKnowsWawario)
			{
				mKnowsWawario = true;
				outNews.mKind = News::Kind::PRANK;
				outNews.mValue = friends::PRANK_WAWARIO;
				return true;
			}
			for (const WonPrank& entry : WON_PRANKS)
			{
				const uint32_t bit = 1u << entry.mZone;
				if ((mWins & bit) == 0 || (mWinsTold & bit) != 0)
					continue;
				mWinsTold |= bit;
				outNews.mKind = News::Kind::PRANK;
				outNews.mValue = entry.mPrank;
				return true;
			}
			const int again = mBeatenAgain;
			mBeatenAgain = 0;
			if (mTitleTold < getNumWawarioWins())
			{
				const bool wasOpen = (mTitleTold >= TITLE_ZONES);
				mTitleTold = getNumWawarioWins();
				if (!wasOpen && !state.mIsChampion)
				{
					outNews.mKind = (mTitleTold >= TITLE_ZONES) ? News::Kind::TITLE_OPEN : News::Kind::TITLE_PROGRESS;
					outNews.mValue = std::min(mTitleTold, TITLE_ZONES);
					return true;
				}
			}
			else if (again != 0 && mTitleTold < TITLE_ZONES && !state.mIsChampion)
			{
				outNews.mKind = (again == 1) ? News::Kind::TITLE_SAME_ZONE : News::Kind::TITLE_MINI_BOSS;
				outNews.mValue = mTitleTold;
				return true;
			}
			// Of what's for sale, only the best: with a lot of rings at once, it would never stop otherwise
			const uint32_t newVaults = vaults & ~(mVaults | state.mVaults);
			mVaults |= vaults;
			if (newVaults != 0)
			{
				outNews.mKind = News::Kind::VAULT;
				outNews.mValue = getHighest(newVaults);
				return true;
			}
			const uint32_t newUpgrades = upgrades & ~(mUpgrades | state.mUpgrades);
			mUpgrades |= upgrades;
			if (newUpgrades != 0)
			{
				outNews.mKind = News::Kind::UPGRADE;
				outNews.mValue = getHighest(newUpgrades);
				return true;
			}
			return false;
		}

		bool Log::onSparkFound(uint32_t date)
		{
			++mSparks;
			if (mSparkDate == date)
				return false;
			mSparkDate = date;
			return true;
		}

		bool Log::onWawarioBeaten(uint16_t zoneAct)
		{
			const int zone = getZoneWon(zoneAct);
			if (zone < 0 || (mWins & (1u << zone)) != 0)
			{
				mBeatenAgain = (zone < 0) ? 2 : 1;
				return false;
			}
			mWins |= 1u << zone;
			return true;
		}

		int Log::getNumWawarioWins() const
		{
			int count = 0;
			for (uint32_t bits = mWins; bits != 0; bits &= bits - 1)
				++count;
			return count;
		}

		bool Log::hasPrank(int prank) const
		{
			const WonPrank* entry = findWonPrank(prank);
			return nullptr == entry || (mWins & (1u << entry->mZone)) != 0;
		}

		std::string Log::toText() const
		{
			if (!mHasStarted && mSparks == 0 && mWins == 0)
				return std::string();
			char text[320];
			snprintf(text, sizeof(text), "started=%d\nvaults=%u\nupgrades=%u\nprizes=%u\nmedal=%d\npet=%d\nemeralds=%d\nwawario=%d\nsparks=%u\nspark=%u\nwins=%u\ntold=%u\ntitle=%d\n", mHasStarted ? 1 : 0, (unsigned)mVaults, (unsigned)mUpgrades,
					 (unsigned)mPrizes, mMedalLevel, mHasPet ? 1 : 0, mHasEmeralds ? 1 : 0, mKnowsWawario ? 1 : 0, (unsigned)mSparks, (unsigned)mSparkDate, (unsigned)mWins, (unsigned)mWinsTold, mTitleTold);
			return text;
		}

		void Log::fromText(const std::string& text)
		{
			*this = Log();
			const auto read = [&text](const char* name) -> uint32_t
			{
				const std::string key = std::string("\n") + name + "=";
				const size_t position = ("\n" + text).find(key);
				return (position == std::string::npos) ? 0 : (uint32_t)strtoul(text.c_str() + position + key.length() - 1, nullptr, 10);
			};
			mHasStarted = (read("started") != 0);
			mVaults = read("vaults");
			mUpgrades = read("upgrades");
			mPrizes = read("prizes");
			mMedalLevel = (int)read("medal");
			mHasPet = (read("pet") != 0);
			mHasEmeralds = (read("emeralds") != 0);
			mKnowsWawario = (read("wawario") != 0);
			mSparks = read("sparks");
			mSparkDate = read("spark");
			mWins = read("wins");
			mWinsTold = read("told");
			mTitleTold = (int)read("title");
		}


		bool take(News& outNews)
		{
			load();
			const ringbank::Bank& bank = ringbank::get();
			State state;
			state.mBalance = ringbank::getBalance();
			for (int k = 0; k < ringbank::NUM_VAULTS; ++k)
				state.mVaults |= bank.ownsVault(k) ? (1u << k) : 0;
			for (int k = 0; k < ringbank::NUM_UPGRADES; ++k)
				state.mUpgrades |= ringbank::has((ringbank::Upgrade)k) ? (1u << k) : 0;
			state.mPrizes = bank.getNumTaken();
			state.mMedalLevel = challenges::getLevel(challenges::get().mXp);
			state.mBadniks = badniks::get().getNumKinds();
			state.mEmeralds = chaos::get().mEmeralds;
			state.mKnowsWawario = knowsWawario();
			state.mIsChampion = (boxing::getRecord().mWins > 0);

			const std::string before = gLog.toText();
			const bool result = gLog.take(state, outNews);
			if (gLog.toText() != before)
				save();
			return result;
		}

		bool onSparkFound()
		{
			load();
			const bool result = gLog.onSparkFound(chaos::get().mDate);
			save();
			return result;
		}

		uint32_t getSparks()
		{
			load();
			return gLog.getSparks();
		}

		bool onWawarioBeaten(uint16_t zoneAct)
		{
			load();
			if (!gLog.onWawarioBeaten(zoneAct))
				return false;
			save();
			return true;
		}

		bool knowsWawario()
		{
			load();
			return spygame::getRecord().mVisits > 0 || gLog.getWawarioWins() != 0;
		}

		int getNumWawarioWins()
		{
			load();
			return gLog.getNumWawarioWins();
		}

		bool hasPrank(int prank)
		{
			if (prank == friends::SHOWN_WAWARIO_RING)
				return boxing::getRecord().mWins > 0;		// Only the champion may send somebody in there
			load();
			return gLog.hasPrank(prank);
		}

		const char* getPrankPlace(int prank)
		{
			const WonPrank* entry = findWonPrank(prank);
			return (nullptr == entry) ? nullptr : entry->mPlace;
		}
	}
}

#endif
