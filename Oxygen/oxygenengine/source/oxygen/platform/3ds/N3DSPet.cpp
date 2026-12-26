/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a badnik as a pet (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSPet.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <algorithm>
#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace pet
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_pet.txt";
			const char* const FIRST_LINE = "pet 1";
			const uint32_t MAX_FRIENDSHIP = 999999;
			const float SAVE_AFTER = 5.0f;

			// One day with everything is worth about 130
			const uint32_t LEVELS[MAX_LEVEL] = { 0, 30, 100, 250, 500 };
			struct Worth
			{
				uint32_t mPoints;
				int mPerDay;
			};
			const Worth WORTH[(int)Care::_NUM] = { { 10, 3 }, { 1, 20 }, { 2, 10 }, { 2, 15 }, { 10, 3 } };

			Keeper gKeeper;
			bool gLoaded = false;
			float gSaveIn = 0.0f;		// 0 for nothing to save
			std::string gReward;

			// A new best friend: a voucher for each one, and a box for every tenth
			void onCared(int friendsBefore)
			{
				const int friends = gKeeper.countBestFriends();
				if (friends <= friendsBefore)
					return;
				journal::addVouchers(1);
				gReward = "+1 voucher!";
				if (friends % 10 == 0)
				{
					journal::addBonusBox();
					gReward = "+1 voucher and a bonus box!";
				}
				if (friends == FRIENDS_FOR_HALO)
					gReward += " And a halo for all pets!";
				else if (friends == badniks::NUM_BADNIKS)
					gReward += " ALL of them love you!";
				RMX_LOG_INFO("Pet: best friend number " << friends << ": " << gReward);
			}

			int getMonth()	{ return profile::getLocalTime().mMonth; }

			uint32_t getDate()
			{
				const profile::LocalTime local = profile::getLocalTime();
				return (uint32_t)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
			}

			int getDayNumber(uint32_t date)			// Only differences matter
			{
				int year = (int)(date / 10000);
				int month = (int)(date / 100 % 100);
				const int day = (int)(date % 100);
				if (month < 3)
				{
					--year;
					month += 12;
				}
				return year * 365 + year / 4 - year / 100 + year / 400 + (month * 153 - 457) / 5 + day;
			}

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
				gKeeper.fromText(text);
				gKeeper.validate(badniks::get(), getMonth());
			}

			void changed()
			{
				if (gSaveIn <= 0.0f)
					gSaveIn = SAVE_AFTER;
			}
		}


		const char* getColorName(Color color)
		{
			static const char* const NAMES[NUM_COLORS] = { "Normal", "Red", "Orange", "Yellow", "Green", "Teal", "Blue", "Purple", "Pink", "Snow", "Shadow", "Gold", "Rainbow" };
			return NAMES[std::min((int)color, NUM_COLORS - 1)];
		}

		const char* getHatName(Hat hat)
		{
			static const char* const NAMES[NUM_HATS] = { "Nothing", "Bow", "Party hat", "Flower", "Top hat", "Crown", "Santa's hat", "Halo" };
			return NAMES[std::min((int)hat, NUM_HATS - 1)];
		}

		int getHatLevel(Hat hat)
		{
			return (hat == Hat::SANTA || hat == Hat::HALO) ? 0 : std::max((int)hat, 1);
		}

		const char* getSkill(int level)
		{
			static const char* const SKILLS[MAX_LEVEL] = { "follows you around", "finds rings for you", "bops badniks that come close", "brings back lost rings, and air under water", "brings a shield when you've got nothing left" };
			return SKILLS[std::max(1, std::min(level, MAX_LEVEL)) - 1];
		}

		int getLevel(uint32_t friendship)
		{
			int level = 1;
			while (level < MAX_LEVEL && friendship >= LEVELS[level])
				++level;
			return level;
		}

		uint32_t getFriendshipFor(int level)
		{
			return LEVELS[std::max(1, std::min(level, MAX_LEVEL)) - 1];
		}

		uint16_t Look::pack() const
		{
			if (!isValid())
				return 0;
			return (uint16_t)((mKind + 1) | ((int)mColor << 6) | ((int)mHat << 10) | (mLevel << 13));
		}

		Look Look::unpack(uint16_t data)
		{
			Look look;
			const int kind = (data & 63) - 1;
			const int color = (data >> 6) & 15;
			const int hat = (data >> 10) & 7;
			const int level = data >> 13;
			if (kind >= 0 && kind < badniks::NUM_BADNIKS && color < NUM_COLORS && hat < NUM_HATS && level >= 1 && level <= MAX_LEVEL)
			{
				look.mKind = kind;
				look.mColor = (Color)color;
				look.mHat = (Hat)hat;
				look.mLevel = (uint8_t)level;
			}
			return look;
		}

		bool canFly(int kind)
		{
			// Buggernaut, Mega Chopper, Pointdexter, Jawz, Bubbles, Sparkle, Batbot, Star Pointer, Orbinaut, Corkey, Flybot767, Butterdroid, Dragonfly,
			// Fireworm, Toxomister, Egg Robo, Spikebonker and Chainspike
			static const uint8_t FLIERS[] = { 5, 6, 7, 9, 11, 14, 15, 19, 21, 23, 24, 27, 28, 33, 35, 36, 37, 38 };
			return std::find(std::begin(FLIERS), std::end(FLIERS), kind) != std::end(FLIERS);
		}


		Look Keeper::getLook() const
		{
			Look look;
			if (mCurrent >= 0)
			{
				const Pet& pet = mPets[mCurrent];
				look.mKind = mCurrent;
				look.mColor = pet.mColor;
				look.mHat = pet.mHat;
				look.mLevel = (uint8_t)getLevel(pet.mFriendship);
			}
			return look;
		}

		bool Keeper::adopt(int kind, const badniks::Collection& collection)
		{
			if (kind < 0 || kind >= badniks::NUM_BADNIKS || collection.getCount(kind) == 0)
				return false;
			mCurrent = kind;
			return true;
		}

		bool Keeper::setColor(Color color, const badniks::Collection& collection)
		{
			if (mCurrent < 0 || color >= Color::_NUM || (color == Color::GOLD && !collection.hasGold(mCurrent)) || (color == Color::RAINBOW && getLevel(mPets[mCurrent].mFriendship) < MAX_LEVEL))
				return false;
			mPets[mCurrent].mColor = color;
			return true;
		}

		bool Keeper::setHat(Hat hat, int month)
		{
			if (mCurrent < 0 || hat >= Hat::_NUM || getLevel(mPets[mCurrent].mFriendship) < getHatLevel(hat) || (hat == Hat::SANTA && month != 12) || (hat == Hat::HALO && countBestFriends() < FRIENDS_FOR_HALO))
				return false;
			mPets[mCurrent].mHat = hat;
			return true;
		}

		void Keeper::startDay(uint32_t date)
		{
			if (mDate == date)
				return;
			mDate = date;
			std::fill(std::begin(mCounts), std::end(mCounts), 0);
			std::fill(std::begin(mVisitors), std::end(mVisitors), 0);
		}

		uint32_t Keeper::care(Care kind, uint32_t date)
		{
			if (mCurrent < 0 || kind >= Care::_NUM)
				return 0;
			startDay(date);
			const Worth& worth = WORTH[(int)kind];
			if (mCounts[(int)kind] >= worth.mPerDay)
				return 0;
			++mCounts[(int)kind];
			uint32_t& friendship = mPets[mCurrent].mFriendship;
			const uint32_t points = worth.mPoints * (uint32_t)getFactor();
			friendship = std::min(friendship + points, MAX_FRIENDSHIP);
			return points;
		}

		bool Keeper::visit(uint64_t friendId, uint32_t date)
		{
			if (mCurrent < 0 || friendId == 0)
				return false;
			startDay(date);
			for (uint64_t& visitor : mVisitors)
			{
				if (visitor == friendId)
					return false;
				if (visitor == 0)
				{
					visitor = friendId;
					return care(Care::VISIT, date) > 0;
				}
			}
			return false;
		}

		int Keeper::countBestFriends() const
		{
			int count = 0;
			for (const Pet& pet : mPets)
				count += (getLevel(pet.mFriendship) >= MAX_LEVEL) ? 1 : 0;
			return count;
		}

		int Keeper::getFactor() const
		{
			const int friends = countBestFriends();
			return (friends >= 15) ? 3 : (friends >= 5) ? 2 : 1;
		}

		int Keeper::getMealsLeft(uint32_t date) const
		{
			return WORTH[(int)Care::MEAL].mPerDay - ((mDate == date) ? mCounts[(int)Care::MEAL] : 0);
		}

		int Keeper::getDaysAway(uint32_t date) const
		{
			return (mDate == 0 || mDate >= date) ? 0 : (getDayNumber(date) - getDayNumber(mDate));
		}

		void Keeper::validate(const badniks::Collection& collection, int month)
		{
			if (mCurrent >= 0 && collection.getCount(mCurrent) == 0)
				mCurrent = -1;
			for (int k = 0; k < badniks::NUM_BADNIKS; ++k)
			{
				Pet& pet = mPets[k];
				if ((pet.mColor == Color::GOLD && !collection.hasGold(k)) || (pet.mColor == Color::RAINBOW && getLevel(pet.mFriendship) < MAX_LEVEL))
					pet.mColor = Color::NORMAL;
				if (getLevel(pet.mFriendship) < getHatLevel(pet.mHat) || (pet.mHat == Hat::SANTA && month != 12) || (pet.mHat == Hat::HALO && countBestFriends() < FRIENDS_FOR_HALO))
					pet.mHat = Hat::NONE;
			}
		}

		std::string Keeper::toText() const
		{
			char line[160];
			snprintf(line, sizeof(line), "%s\ncurrent=%d %d\ntoday=%u %d %d %d %d %d\nvisitors=%llu %llu %llu\n", FIRST_LINE, mCurrent, mFollows ? 1 : 0, (unsigned)mDate, mCounts[0], mCounts[1], mCounts[2], mCounts[3], mCounts[4],
					 (unsigned long long)mVisitors[0], (unsigned long long)mVisitors[1], (unsigned long long)mVisitors[2]);
			std::string text = line;
			for (int k = 0; k < badniks::NUM_BADNIKS; ++k)
			{
				const Pet& pet = mPets[k];
				if (pet.mFriendship == 0 && pet.mColor == Color::NORMAL && pet.mHat == Hat::NONE)
					continue;
				snprintf(line, sizeof(line), "%d %u %d %d\n", k, (unsigned)pet.mFriendship, (int)pet.mColor, (int)pet.mHat);
				text += line;
			}
			return text;
		}

		void Keeper::fromText(const std::string& text)
		{
			*this = Keeper();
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

				int numbers[5] = { 0 };
				unsigned number = 0;
				unsigned long long ids[3] = { 0 };
				if (sscanf(line.c_str(), "current=%d %d", &numbers[0], &numbers[1]) == 2)
				{
					mCurrent = (numbers[0] >= 0 && numbers[0] < badniks::NUM_BADNIKS) ? numbers[0] : -1;
					mFollows = (numbers[1] != 0);
				}
				else if (sscanf(line.c_str(), "today=%u %d %d %d %d %d", &number, &numbers[0], &numbers[1], &numbers[2], &numbers[3], &numbers[4]) == 6)
				{
					mDate = number;
					for (int k = 0; k < (int)Care::_NUM; ++k)
						mCounts[k] = std::max(0, std::min(numbers[k], WORTH[k].mPerDay));
				}
				else if (sscanf(line.c_str(), "visitors=%llu %llu %llu", &ids[0], &ids[1], &ids[2]) == 3)
				{
					std::copy(std::begin(ids), std::end(ids), std::begin(mVisitors));
				}
				else if (sscanf(line.c_str(), "%d %u %d %d", &numbers[0], &number, &numbers[1], &numbers[2]) == 4)
				{
					if (numbers[0] < 0 || numbers[0] >= badniks::NUM_BADNIKS)
						continue;
					Pet& pet = mPets[numbers[0]];
					pet.mFriendship = std::min<uint32_t>(number, MAX_FRIENDSHIP);
					pet.mColor = (numbers[1] >= 0 && numbers[1] < NUM_COLORS) ? (Color)numbers[1] : Color::NORMAL;
					pet.mHat = (numbers[2] >= 0 && numbers[2] < NUM_HATS) ? (Hat)numbers[2] : Hat::NONE;
				}
			}
		}


		const Keeper& get()
		{
			load();
			return gKeeper;
		}

		bool adopt(int kind)
		{
			load();
			if (!gKeeper.adopt(kind, badniks::get()))
				return false;
			changed();
			return true;
		}

		void setFollowing(bool follow)
		{
			load();
			gKeeper.setFollowing(follow);
			changed();
		}

		bool setColor(Color color)
		{
			load();
			if (!gKeeper.setColor(color, badniks::get()))
				return false;
			changed();
			return true;
		}

		bool setHat(Hat hat)
		{
			load();
			if (!gKeeper.setHat(hat, getMonth()))
				return false;
			changed();
			return true;
		}

		bool isHatThere(Hat hat)
		{
			return get().getCurrent() >= 0 && getLevel(gKeeper.getPet(gKeeper.getCurrent()).mFriendship) >= getHatLevel(hat) && (hat != Hat::SANTA || getMonth() == 12) && (hat != Hat::HALO || gKeeper.countBestFriends() >= FRIENDS_FOR_HALO);
		}

		uint32_t care(Care kind)
		{
			load();
			const int friends = gKeeper.countBestFriends();
			const uint32_t points = gKeeper.care(kind, getDate());
			if (points > 0)
				changed();
			onCared(friends);
			return points;
		}

		bool visit(uint64_t friendId)
		{
			load();
			const int friends = gKeeper.countBestFriends();
			if (!gKeeper.visit(friendId, getDate()))
				return false;
			changed();
			onCared(friends);
			return true;
		}

		std::string takeReward()
		{
			std::string reward;
			reward.swap(gReward);
			return reward;
		}

		int getMealsLeft()	{ return get().getMealsLeft(getDate()); }
		int getDaysAway()	{ return get().getDaysAway(getDate()); }

		void update(float timeElapsed)
		{
			if (gSaveIn <= 0.0f)
				return;
			gSaveIn -= timeElapsed;
			if (gSaveIn <= 0.0f)
				save();
		}

		void save()
		{
			if (!gLoaded)
				return;
			gSaveIn = 0.0f;
			const std::string text = gKeeper.toText();
			static std::string saved;
			if (text == saved)
				return;
			saved = text;
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
				{
					saved.clear();
					RMX_LOG_INFO("Pet: could not save " << FILE_PATH);
				}
			});
		}
	}
}

#endif
