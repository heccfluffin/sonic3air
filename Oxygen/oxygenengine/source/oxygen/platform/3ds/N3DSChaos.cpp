/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <3ds.h>
#include <stdio.h>
#include <algorithm>
#include <string>
#include <vector>


namespace n3ds
{
	namespace chaos
	{
		namespace
		{
			const char* FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_chaos.txt";

			// Only acts that end with a results screen: not Angel Island 1 (it burns into act 2), Lava Reef 2 and Death Egg 2 (they go
			// on in another place), and not the one-off zones
			const uint8_t ACTS[][2] =
			{
				{ 0, 1 }, { 1, 0 }, { 1, 1 }, { 2, 0 }, { 2, 1 }, { 3, 0 }, { 3, 1 }, { 4, 0 }, { 4, 1 }, { 5, 0 }, { 5, 1 },
				{ 6, 0 }, { 6, 1 }, { 7, 0 }, { 7, 1 }, { 8, 0 }, { 8, 1 }, { 9, 0 }, { 11, 0 }
			};
			const int NUM_ACTS = (int)(sizeof(ACTS) / sizeof(ACTS[0]));

			Daily gDaily;
			const size_t MAX_WON = 200;
			std::vector<uint32_t> gWon;		// The days with a beaten challenge, YYYYMMDD
			std::string gSavedText;
			bool gLoaded = false;

			uint32_t today()
			{
				const n3ds::profile::LocalTime now = n3ds::profile::getLocalTime();
				return (uint32_t)(now.mYear * 10000 + now.mMonth * 100 + now.mDay);
			}

			int getDayNumber(uint32_t date)
			{
				// Days since some day long ago, for "the day before" and for the draws
				int year = (int)(date / 10000);
				const int month = (int)(date / 100 % 100);
				const int day = (int)(date % 100);
				if (month <= 2)
					--year;
				return 365 * year + year / 4 - year / 100 + year / 400 + (153 * ((month + 9) % 12) + 2) / 5 + day - 1;
			}

			// The draw for a day out of "count" possibilities, like from a shuffled deck: each one comes up once before any comes again
			// (and never twice in a row, also not when a new deck starts)
			int draw(int day, int count, uint32_t salt)
			{
				const auto getCard = [count, salt](int deck, int position)
				{
					uint32_t random = ((uint32_t)deck * 2654435761u) ^ salt;
					std::vector<int> cards((size_t)count);
					for (int k = 0; k < count; ++k)
						cards[(size_t)k] = k;
					for (int k = count - 1; k > 0; --k)
					{
						random = random * 1103515245u + 12345u;
						std::swap(cards[(size_t)k], cards[(size_t)((random >> 8) % (uint32_t)(k + 1))]);
					}
					return cards[(size_t)position];
				};
				const int deck = day / count;
				const int position = day % count;
				if (position <= 1 && deck > 0 && getCard(deck, 0) == getCard(deck - 1, count - 1))
					return getCard(deck, 1 - position);		// The first two cards change places
				return getCard(deck, position);
			}

			bool isSuperDay(uint32_t date)
			{
				return draw(getDayNumber(date), SUPER_EVERY_DAYS, 0x5b9e12u) == 0;
			}

			uint32_t getDayBefore(uint32_t date)
			{
				const int year = (int)(date / 10000);
				const int month = (int)(date / 100 % 100);
				if (date % 100 > 1)
					return date - 1;
				if (month == 1)
					return (uint32_t)((year - 1) * 10000 + 1231);
				static const uint8_t LENGTHS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
				const int length = LENGTHS[month - 2] + ((month == 3 && (year % 4) == 0) ? 1 : 0);
				return (uint32_t)(year * 10000 + (month - 1) * 100 + length);
			}

			bool isDoomDay(uint32_t date)
			{
				// Not on holidays: then it comes right after them
				if (getHoliday(date) != Holiday::NONE)
					return false;
				while (true)
				{
					if (draw(getDayNumber(date), DOOM_EVERY_DAYS, 0xd00a15u) == 0)
						return true;
					date = getDayBefore(date);
					if (getHoliday(date) == Holiday::NONE)
						return false;
				}
			}

			void chooseHoliday(Daily& daily, int day)
			{
				// The holiday's own modifier, and two others that suit it, in a fitting place
				struct Festival { uint8_t mZone, mAct;  Modifier mOthers[2]; };
				static const Festival FESTIVALS[(int)Holiday::_NUM][2] =
				{
					{ { 0, 1, { Modifier::ICE, Modifier::DISCO } },				{ 0, 1, { Modifier::ICE, Modifier::DISCO } } },					// (none)
					{ { 5, 0, { Modifier::ICE, Modifier::HICCUPS } },			{ 5, 1, { Modifier::ICE, Modifier::MOON_GRAVITY } } },			// Christmas: IceCap
					{ { 3, 0, { Modifier::TURBO, Modifier::DISCO } },			{ 3, 1, { Modifier::DISCO, Modifier::MIRROR_CONTROLS } } },		// New Year: Carnival Night. The morning after is a bit confusing
					{ { 2, 0, { Modifier::MOON_GRAVITY, Modifier::UPSIDE_DOWN } }, { 2, 0, { Modifier::MOON_GRAVITY, Modifier::UPSIDE_DOWN } } },	// Valentine's Day: head over heels
					{ { 7, 0, { Modifier::MOON_GRAVITY, Modifier::HICCUPS } },	{ 0, 1, { Modifier::HICCUPS, Modifier::TURBO } } },				// Easter: hopping like a bunny
					{ { 1, 1, { Modifier::TURBO, Modifier::HICCUPS } },			{ 1, 1, { Modifier::TURBO, Modifier::HICCUPS } } },				// Sonic's birthday (that's from the chili)
					{ { 7, 1, { Modifier::SHADOW, Modifier::MOON_GRAVITY } },		{ 7, 1, { Modifier::SHADOW, Modifier::MOON_GRAVITY } } }			// Halloween: Mushroom Hill in autumn colors, by moonlight
				};
				const Festival& festival = FESTIVALS[(int)daily.mHoliday][day & 1];
				daily.mZone = festival.mZone;
				daily.mAct = festival.mAct;
				daily.mModifiers[0] = (Modifier)(FIRST_HOLIDAY + (int)daily.mHoliday - 1);
				daily.mModifiers[1] = festival.mOthers[0];
				daily.mModifiers[2] = festival.mOthers[1];
				daily.mNumModifiers = 3;
			}

			// The set number "index" of those with "size" out of "count" things, as bits
			int getNumSets(int count, int size)
			{
				int numSets = 0;
				for (int bits = 0; bits < (1 << count); ++bits)
					numSets += (__builtin_popcount((unsigned)bits) == size) ? 1 : 0;
				return numSets;
			}
			int getSet(int count, int size, int index)
			{
				for (int bits = 0; bits < (1 << count); ++bits)
				{
					if (__builtin_popcount((unsigned)bits) == size && --index < 0)
						return bits;
				}
				return 0;
			}

			// Mecha Sonic and the twins are always there, and four of the others
			const int DOOM_OTHERS = NUM_DOOM_KINDS - 2;
			void setDoomModifiers(Daily& daily, int others)
			{
				daily.mModifiers[0] = Modifier::MECHA_HUNT;
				daily.mModifiers[1] = Modifier::EVIL_TWINS;
				daily.mNumModifiers = 2;
				for (int k = 0; k < DOOM_OTHERS; ++k)
				{
					if (others & (1 << k))
						daily.mModifiers[daily.mNumModifiers++] = (Modifier)(FIRST_DOOM + 2 + k);
				}
			}

			void chooseDoom(Daily& daily, int day)
			{
				const int index = draw(day / DOOM_EVERY_DAYS, getNumSets(DOOM_OTHERS, NUM_DOOM_MODIFIERS - 2), 0x6d0063u);
				setDoomModifiers(daily, getSet(DOOM_OTHERS, NUM_DOOM_MODIFIERS - 2, index));
			}

			void choose(Daily& daily, uint32_t date)
			{
				const int day = getDayNumber(date);
				const int act = draw(day, NUM_ACTS, 0x0c4a05u);
				daily.mDate = date;
				daily.mZone = ACTS[act][0];
				daily.mAct = ACTS[act][1];
				int holidayDay = 0;
				daily.mHoliday = getHoliday(date, &holidayDay);
				daily.mIsDoom = isDoomDay(date);
				daily.mIsSuper = isSuperDay(date) && !daily.mIsDoom && !daily.isHoliday();
				daily.mTries = 0;
				daily.mBeaten = false;
				daily.mEscaping = false;
				daily.mIsMade = !daily.mIsDoom && !daily.isHoliday() && draw(day, MADE_EVERY_DAYS, 0x4d61de5u) == 0;
				if (daily.mIsMade)
				{
					daily.mTheme = draw(day / MADE_EVERY_DAYS, madeact::ROBOTNIKLAND, 0x7e3a1fu);
					daily.mSeed = date * 2654435761u;
					if (daily.mTheme == madeact::CARNIVAL_NIGHT && (daily.mSeed >> 20) % 2 == 0)
						daily.mTheme = madeact::ROBOTNIKLAND;			// The other days stay the same as in older builds
					if (daily.mTheme == 2 && (daily.mSeed >> 20) % 2 == 0)
						daily.mTheme = madeact::SNOW_ZONE;
					if (daily.mTheme == 4 && (daily.mSeed >> 20) % 2 == 0)
						daily.mTheme = ((daily.mSeed >> 21) % 3 == 0) ? madeact::CASTLE_ZONE : madeact::TUNE_ZONE;
					if (daily.mTheme == madeact::DEATH_EGG && (daily.mSeed >> 20) % 2 == 0)
						daily.mTheme = madeact::FLYING_BATTERY;
					madeact::getTheme(daily.mTheme, daily.mZone, daily.mAct);
				}
				if (daily.mIsDoom)
				{
					chooseDoom(daily, day);
					return;
				}
				if (daily.isHoliday())
				{
					chooseHoliday(daily, holidayDay);
					return;
				}
				daily.mNumModifiers = 0;
				for (int kind = 0; kind < NUM_KINDS; ++kind)
				{
					const int count = getNumOfKind(kind);
					const int drawn = draw(day, count, 0x3c6ef372u * (uint32_t)(kind + 1));
					if (daily.mIsSuper && kind == 1)
					{
						// Three of the dangers: any three, each set of them once before one comes again
						const int bits = getSet(count, 3, draw(day / SUPER_EVERY_DAYS, getNumSets(count, 3), 0x77d1a3u));
						for (int k = 0; k < count; ++k)
						{
							if (bits & (1 << k))
								daily.mModifiers[daily.mNumModifiers++] = (Modifier)(KIND_STARTS[kind] + k);
						}
					}
					else
					{
						daily.mModifiers[daily.mNumModifiers++] = (Modifier)(KIND_STARTS[kind] + drawn);
					}
				}
			}

			std::string toText()
			{
				char text[288];			// The days follow below
				snprintf(text, sizeof(text), "date=%u\ntries=%u\nbeaten=%d\nescaping=%d\ntotal=%u\nstreak=%u\nlast_beaten=%u\nemeralds=%u\nsuper_emeralds=%u\n", (unsigned)gDaily.mDate, (unsigned)gDaily.mTries,
						 gDaily.mBeaten ? 1 : 0, gDaily.mEscaping ? 1 : 0, (unsigned)gDaily.mTotalBeaten, (unsigned)gDaily.mStreak, (unsigned)gDaily.mLastBeaten, (unsigned)gDaily.mEmeralds, (unsigned)gDaily.mSuperEmeralds);
				std::string result = text;
				for (uint32_t date : gWon)
					result += "won=" + std::to_string(date) + "\n";
				return result;
			}

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				unsigned int date = 0, tries = 0, beaten = 0, escaping = 0;
				bool hasEmeralds = false;
				FILE* file = fopen(FILE_PATH, "r");
				if (nullptr != file)
				{
					char line[64];
					while (nullptr != fgets(line, sizeof(line), file))
					{
						unsigned int value = 0;
						if (sscanf(line, "date=%u", &value) == 1)				date = value;
						else if (sscanf(line, "tries=%u", &value) == 1)			tries = value;
						else if (sscanf(line, "beaten=%u", &value) == 1)		beaten = value;
						else if (sscanf(line, "escaping=%u", &value) == 1)		escaping = value;
						else if (sscanf(line, "total=%u", &value) == 1)			gDaily.mTotalBeaten = value;
						else if (sscanf(line, "streak=%u", &value) == 1)		gDaily.mStreak = value;
						else if (sscanf(line, "last_beaten=%u", &value) == 1)	gDaily.mLastBeaten = value;
						else if (sscanf(line, "emeralds=%u", &value) == 1)		{ gDaily.mEmeralds = value;  hasEmeralds = true; }
						else if (sscanf(line, "super_emeralds=%u", &value) == 1)	gDaily.mSuperEmeralds = value;
						else if (sscanf(line, "won=%u", &value) == 1)			gWon.push_back(value);
					}
					fclose(file);
				}
				if (gWon.empty() && gDaily.mLastBeaten != 0)
				{
					// From before each day was written down: at least the current row of them is known
					uint32_t day = gDaily.mLastBeaten;
					for (uint32_t k = 0; k < std::min<uint32_t>(std::max<uint32_t>(gDaily.mStreak, 1), MAX_WON); ++k, day = getDayBefore(day))
						gWon.insert(gWon.begin(), day);
				}
				if (!hasEmeralds)
					gDaily.mEmeralds = gDaily.mTotalBeaten * REWARD_EMERALDS;	// From before there were any: those wins count as well
				choose(gDaily, today());
				if (date == gDaily.mDate)
				{
					gDaily.mTries = tries;
					gDaily.mBeaten = (beaten != 0);
					gDaily.mEscaping = (escaping != 0 && gDaily.mIsDoom && !gDaily.mBeaten);
				}
				gSavedText = toText();
			}
		}

		const Daily& get()
		{
			load();
			const uint32_t date = today();
			if (gDaily.mDate != date)
				choose(gDaily, date);
			return gDaily;
		}

		void addTry()
		{
			get();
			++gDaily.mTries;
			save();
		}

		void reachEscape(uint32_t date)
		{
			get();
			if (gDaily.mDate == date && gDaily.mIsDoom && !gDaily.mBeaten)
			{
				gDaily.mEscaping = true;
				save();
			}
		}

		bool beat(uint32_t date)
		{
			get();
			if (date == 0 || gDaily.mLastBeaten == date || (gDaily.mDate == date && gDaily.mBeaten))
				return false;
			gDaily.mStreak = (gDaily.mLastBeaten != 0 && getDayNumber(date) - getDayNumber(gDaily.mLastBeaten) == 1) ? (gDaily.mStreak + 1) : 1;
			gDaily.mLastBeaten = date;
			gWon.push_back(date);
			if (gWon.size() > MAX_WON)
				gWon.erase(gWon.begin());
			if (gDaily.mDate == date)
			{
				gDaily.mBeaten = true;
				gDaily.mEscaping = false;
			}
			++gDaily.mTotalBeaten;
			Daily that;
			that.mHoliday = getHoliday(date);
			that.mIsDoom = isDoomDay(date);
			that.mIsSuper = isSuperDay(date);		// Doom comes first
			challenges::addXp(that.getXp());
			journal::addVouchers(that.getVouchers());
			gDaily.mEmeralds += that.getEmeralds();
			gDaily.mSuperEmeralds += that.getSuperEmeralds();
			if (that.isHoliday())
				journal::addBonusBox();
			n3ds::notificationlight::pulse(n3ds::notificationlight::Color::RED);
			save();
			RMX_LOG_INFO("Chaos Challenge: beaten, " << gDaily.mTotalBeaten << " in total, " << gDaily.mStreak << " in a row");
			return true;
		}

		Daily getForDate(uint32_t date)
		{
			const Daily& daily = get();
			if (date == daily.mDate)
				return daily;
			Daily other;
			choose(other, date);
			other.mBeaten = wasBeaten(date);
			return other;
		}

		bool wasBeaten(uint32_t date)
		{
			get();
			return std::find(gWon.begin(), gWon.end(), date) != gWon.end();
		}

		int getDaysBetween(uint32_t from, uint32_t to)  { return getDayNumber(to) - getDayNumber(from); }
		int getWeekday(uint32_t date)  { return (getDayNumber(date) + 2) % 7; }

		uint32_t addDays(uint32_t date, int days)
		{
			for (; days < 0; ++days)
				date = getDayBefore(date);
			for (; days > 0; --days)
				date = ((int)(date % 100) < getMonthLength((int)(date / 10000), (int)(date / 100 % 100))) ? (date + 1) : (date / 100 % 100 == 12) ? ((date / 10000 + 1) * 10000 + 101) : ((date / 100 + 1) * 100 + 1);
			return date;
		}

		int getMonthLength(int year, int month)
		{
			static const uint8_t LENGTHS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
			return LENGTHS[(month + 11) % 12] + ((month == 2 && (year % 4) == 0) ? 1 : 0);
		}

		int getNumActs()  { return NUM_ACTS; }

		void getAct(int index, uint8_t& zone, uint8_t& act)
		{
			index = std::max(0, std::min(index, NUM_ACTS - 1));
			zone = ACTS[index][0];
			act = ACTS[index][1];
		}

		Daily makeDoomPractice(int act, uint32_t random)
		{
			Daily practice;
			practice.mDate = today();
			practice.mIsDoom = true;
			practice.mIsPractice = true;
			getAct((act >= 0) ? act : (int)(random % (uint32_t)NUM_ACTS), practice.mZone, practice.mAct);
			random /= (uint32_t)NUM_ACTS;

			practice.mSeed = random;		// For the escape

			// As on a real Doom day
			setDoomModifiers(practice, getSet(DOOM_OTHERS, NUM_DOOM_MODIFIERS - 2, (int)(random % (uint32_t)getNumSets(DOOM_OTHERS, NUM_DOOM_MODIFIERS - 2))));
			return practice;
		}

		Daily makeMadePractice(int theme, uint32_t random)
		{
			Daily practice;
			practice.mDate = today();
			practice.mIsPractice = true;
			practice.mIsMade = true;
			practice.mTheme = (theme >= 0 && theme < madeact::getNumThemes()) ? theme : (int)(random % (uint32_t)madeact::getNumThemes());
			practice.mSeed = random;
			practice.mNumModifiers = 0;
			madeact::getTheme(practice.mTheme, practice.mZone, practice.mAct);
			return practice;
		}

		Holiday getHoliday(uint32_t date, int* outDay)
		{
			if (nullptr != outDay)
				*outDay = 0;
			struct Fixed { uint16_t mDay;  Holiday mHoliday;  int mNumber; };
			static const Fixed FIXED[] =
			{
				{ 1224, Holiday::CHRISTMAS, 0 }, { 1225, Holiday::CHRISTMAS, 1 }, { 1231, Holiday::NEW_YEAR, 0 }, { 101, Holiday::NEW_YEAR, 1 },
				{ 214, Holiday::VALENTINE, 0 }, { 623, Holiday::BIRTHDAY, 0 }, { 1031, Holiday::HALLOWEEN, 0 }
			};
			for (const Fixed& fixed : FIXED)
			{
				if (date % 10000 == fixed.mDay)
				{
					if (nullptr != outDay)
						*outDay = fixed.mNumber;
					return fixed.mHoliday;
				}
			}

			// Easter Sunday (the usual calculation for the Gregorian calendar), and the Monday after it
			const int year = (int)(date / 10000);
			const int a = year % 19;
			const int b = year / 100;
			const int c = year % 100;
			const int h = (19 * a + b - b / 4 - (b - (b + 8) / 25 + 1) / 3 + 15) % 30;
			const int l = (32 + 2 * (b % 4) + 2 * (c / 4) - h - c % 4) % 7;
			const int m = (a + 11 * h + 22 * l) / 451;
			const uint32_t easter = (uint32_t)(year * 10000 + (h + l - 7 * m + 114) / 31 * 100 + (h + l - 7 * m + 114) % 31 + 1);
			const int days = getDayNumber(date) - getDayNumber(easter);
			if (days != 0 && days != 1)
				return Holiday::NONE;
			if (nullptr != outDay)
				*outDay = days;
			return Holiday::EASTER;
		}

		const char* getGreeting(Holiday holiday)
		{
			switch (holiday)
			{
				case Holiday::CHRISTMAS:	return "Merry Christmas";
				case Holiday::NEW_YEAR:		return "Happy New Year";
				case Holiday::VALENTINE:	return "Lovely Chaos";
				case Holiday::EASTER:		return "Happy Easter";
				case Holiday::BIRTHDAY:		return "Sonic's Birthday";
				case Holiday::HALLOWEEN:	return "Happy Halloween";
				default:					return "";
			}
		}

		bool takeEmeraldSet()
		{
			get();
			if (gDaily.mEmeralds < EMERALD_SET)
				return false;
			gDaily.mEmeralds -= EMERALD_SET;
			save();
			return true;
		}

		bool takeSuperEmerald()
		{
			get();
			if (gDaily.mSuperEmeralds == 0)
				return false;
			--gDaily.mSuperEmeralds;
			save();
			return true;
		}

		void save()
		{
			if (!gLoaded)
				return;
			const std::string text = toText();
			if (text == gSavedText)
				return;
			gSavedText = text;
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("Chaos Challenge: could not save " << FILE_PATH);
			});
		}

		const char* getName(Modifier modifier)
		{
			switch (modifier)
			{
				case Modifier::MOON_GRAVITY:	return "Moon Gravity";
				case Modifier::TURBO:			return "Turbo";
				case Modifier::ICE:				return "Slippery Floors";
				case Modifier::WIND:			return "Stormy Winds";
				case Modifier::HICCUPS:			return "Hiccups";
				case Modifier::RUBBER_SOLES:	return "Rubber Soles";
				case Modifier::SUGAR_RUSH:		return "Sugar Rush";
				case Modifier::FLAPPY:			return "Flap Flap";
				case Modifier::CANNONBALL:		return "Cannonball";
				case Modifier::ONE_HIT:			return "One Hit";
				case Modifier::EGG_ROBOS:		return "Egg Robo Swarm";
				case Modifier::SHADOW:			return "Shadow Hunt";
				case Modifier::RING_TIMER:		return "Ring Timer";
				case Modifier::ROBOTNIK:		return "Robotnik's Toybox";
				case Modifier::BUMPERS:			return "Loose Bumpers";
				case Modifier::HOT_FLOOR:		return "Hot Floor";
				case Modifier::SMOKE_POLES:		return "Where There's Smoke";
				case Modifier::HIGH_STAKES:		return "High Stakes";
				case Modifier::TIMBER:			return "Timber!";
				case Modifier::BOWLING:			return "Bowling Night";
				case Modifier::HEAT_ARMS:		return "Heat Arms";
				case Modifier::UPSIDE_DOWN:		return "Upside Down";
				case Modifier::MIRROR_WORLD:	return "Mirror World";
				case Modifier::MIRROR_CONTROLS:	return "Wrong Way";
				case Modifier::DISCO:			return "Disco";
				case Modifier::LIGHTS_OUT:		return "Lights Out";
				case Modifier::SEASICK:			return "Seasick";
				case Modifier::ROULETTE:		return "Chaos Roulette";
				case Modifier::TOO_CLOSE:		return "Too Close";
				case Modifier::JUST_ROBOTNIK:	return "He's Just There";
				case Modifier::FACE_CAM:		return "Robotnik Reacts";
				case Modifier::MECHA_HUNT:		return "Mecha Hunt";
				case Modifier::EVIL_TWINS:		return "Evil Twins";
				case Modifier::DEATH_RAY:		return "Death Ray";
				case Modifier::METEORS:			return "Meteor Shower";
				case Modifier::GHOSTS:			return "Shy Ghosts";
				case Modifier::QUAKES:			return "Earthquakes";
				case Modifier::GLITCH:			return "Broken Reality";
				case Modifier::RING_TAX:		return "Ring Tax";
				case Modifier::BAD_COMPANY:		return "Bad Company";
				case Modifier::SANTA:			return "Santa Robotnik";
				case Modifier::FIREWORKS:		return "Fireworks";
				case Modifier::HEARTS:			return "Heart Rain";
				case Modifier::EGG_HUNT:		return "Egg Hunt";
				case Modifier::BIRTHDAY:		return "Chili Party";
				case Modifier::TRICK_OR_TREAT:	return "Trick or Treat";
				default:						return "";
			}
		}

		const char* getHint(Modifier modifier)
		{
			switch (modifier)
			{
				case Modifier::MOON_GRAVITY:	return "Jump twice as high";
				case Modifier::TURBO:			return "Twice as fast. Good luck stopping";
				case Modifier::ICE:				return "Everything is ice";
				case Modifier::WIND:			return "Gusts carry you off in the air";
				case Modifier::HICCUPS:			return "Hic! Jump to swallow it";
				case Modifier::RUBBER_SOLES:	return "Boing! Hold jump to keep bouncing";
				case Modifier::SUGAR_RUSH:		return "Can't stop running. Duck to stay put";
				case Modifier::FLAPPY:			return "Tap jump in the air to flap";
				case Modifier::CANNONBALL:		return "Roll, and you won't slow down";
				case Modifier::ONE_HIT:			return "Rings won't save you";
				case Modifier::EGG_ROBOS:		return "They're everywhere";
				case Modifier::SHADOW:			return "Keep moving, he's right behind you";
				case Modifier::RING_TIMER:		return "Your rings run out. Don't let them";
				case Modifier::ROBOTNIK:		return "Bananas, bombs and more from above";
				case Modifier::BUMPERS:			return "They got away from Carnival Night";
				case Modifier::HOT_FLOOR:		return "Don't stand still, or it burns";
				case Modifier::SMOKE_POLES:		return "They pinch back";
				case Modifier::HIGH_STAKES:		return "Gamble (L) until you have 100 rings";
				case Modifier::TIMBER:			return "Hey Ho has an axe. Hit him first!";
				case Modifier::BOWLING:			return "Roll into the balls: strike!";
				case Modifier::HEAT_ARMS:		return "Two shoot, and one grabs from below";
				case Modifier::UPSIDE_DOWN:		return "The world is on its head";
				case Modifier::MIRROR_WORLD:	return "Right is the new left";
				case Modifier::MIRROR_CONTROLS:	return "Left goes right, right goes left";
				case Modifier::DISCO:			return "Who touched the lights?";
				case Modifier::LIGHTS_OUT:		return "Bring your own light";
				case Modifier::SEASICK:			return "Who parked the island on a boat?";
				case Modifier::ROULETTE:		return "Every 15 seconds, another rule";
				case Modifier::TOO_CLOSE:		return "Personal space? Never heard of it";
				case Modifier::JUST_ROBOTNIK:	return "He won't do a thing. Enjoy the music";
				case Modifier::FACE_CAM:		return "Live! And he found the buttons";
				case Modifier::MECHA_HUNT:		return "Beat Mecha Sonic. He'll be back";
				case Modifier::EVIL_TWINS:		return "Two clones. Roll into them!";
				case Modifier::DEATH_RAY:		return "Red Eye takes aim. Dodge, or hit it!";
				case Modifier::METEORS:			return "Watch the sky, smash the rocks";
				case Modifier::GHOSTS:			return "They only move while you look away";
				case Modifier::QUAKES:			return "Rumbling? Jump!";
				case Modifier::GLITCH:			return "Up is down. For a while";
				case Modifier::RING_TAX:		return "Robotnik takes your rings. Hit him!";
				case Modifier::BAD_COMPANY:		return "Three old bosses, all after you";
				case Modifier::SANTA:			return "Presents! And coal. Mind the coal";
				case Modifier::FIREWORKS:		return "Ride the rockets, jump on the duds";
				case Modifier::HEARTS:			return "Catch hearts, not the broken ones";
				case Modifier::EGG_HUNT:		return "Catch them before they roll away";
				case Modifier::BIRTHDAY:		return "Chili dogs for all! The cakes tick...";
				case Modifier::TRICK_OR_TREAT:	return "Smash pumpkins! Not all have candy";
				default:						return "";
			}
		}
	}
}

#endif
