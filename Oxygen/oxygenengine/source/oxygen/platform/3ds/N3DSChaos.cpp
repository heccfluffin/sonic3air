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

			void choose(uint32_t date)
			{
				const int day = getDayNumber(date);
				const int act = draw(day, NUM_ACTS, 0x0c4a05u);
				gDaily.mDate = date;
				gDaily.mZone = ACTS[act][0];
				gDaily.mAct = ACTS[act][1];
				gDaily.mIsSuper = isSuperDay(date);
				gDaily.mNumModifiers = 0;
				for (int kind = 0; kind < NUM_KINDS; ++kind)
				{
					const int drawn = draw(day, MODIFIERS_PER_KIND, 0x3c6ef372u * (uint32_t)(kind + 1));
					if (gDaily.mIsSuper && kind == 1)
					{
						// All of the dangers but two
						static const uint8_t LEFT_OUT[10][2] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 2, 3 }, { 2, 4 }, { 3, 4 } };
						const uint8_t* leftOut = LEFT_OUT[draw(day / SUPER_EVERY_DAYS, 10, 0x77d1a3u)];
						for (int k = 0; k < MODIFIERS_PER_KIND; ++k)
						{
							if (k != leftOut[0] && k != leftOut[1])
								gDaily.mModifiers[gDaily.mNumModifiers++] = (Modifier)(kind * MODIFIERS_PER_KIND + k);
						}
					}
					else
					{
						gDaily.mModifiers[gDaily.mNumModifiers++] = (Modifier)(kind * MODIFIERS_PER_KIND + drawn);
					}
				}
				gDaily.mTries = 0;
				gDaily.mBeaten = false;
			}

			std::string toText()
			{
				char text[160];
				snprintf(text, sizeof(text), "date=%u\ntries=%u\nbeaten=%d\ntotal=%u\nstreak=%u\nlast_beaten=%u\n", (unsigned)gDaily.mDate, (unsigned)gDaily.mTries,
						 gDaily.mBeaten ? 1 : 0, (unsigned)gDaily.mTotalBeaten, (unsigned)gDaily.mStreak, (unsigned)gDaily.mLastBeaten);
				return text;
			}

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				unsigned int date = 0, tries = 0, beaten = 0;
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
						else if (sscanf(line, "total=%u", &value) == 1)			gDaily.mTotalBeaten = value;
						else if (sscanf(line, "streak=%u", &value) == 1)		gDaily.mStreak = value;
						else if (sscanf(line, "last_beaten=%u", &value) == 1)	gDaily.mLastBeaten = value;
					}
					fclose(file);
				}
				choose(today());
				if (date == gDaily.mDate)
				{
					gDaily.mTries = tries;
					gDaily.mBeaten = (beaten != 0);
				}
				gSavedText = toText();
			}
		}

		const Daily& get()
		{
			load();
			const uint32_t date = today();
			if (gDaily.mDate != date)
				choose(date);
			return gDaily;
		}

		void addTry()
		{
			get();
			++gDaily.mTries;
			save();
		}

		bool beat(uint32_t date)
		{
			get();
			if (date == 0 || gDaily.mLastBeaten == date || (gDaily.mDate == date && gDaily.mBeaten))
				return false;
			gDaily.mStreak = (gDaily.mLastBeaten != 0 && getDayNumber(date) - getDayNumber(gDaily.mLastBeaten) == 1) ? (gDaily.mStreak + 1) : 1;
			gDaily.mLastBeaten = date;
			gDaily.mBeaten = (gDaily.mDate == date);
			++gDaily.mTotalBeaten;
			const bool isSuper = isSuperDay(date);
			challenges::addXp(isSuper ? SUPER_REWARD_XP : REWARD_XP);
			journal::addVouchers(isSuper ? SUPER_REWARD_VOUCHERS : REWARD_VOUCHERS);
			n3ds::notificationlight::pulse(n3ds::notificationlight::Color::RED);
			save();
			RMX_LOG_INFO("Chaos Challenge: beaten, " << gDaily.mTotalBeaten << " in total, " << gDaily.mStreak << " in a row");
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
				case Modifier::ONE_HIT:			return "One Hit";
				case Modifier::EGG_ROBOS:		return "Egg Robo Swarm";
				case Modifier::SHADOW:			return "Shadow Hunt";
				case Modifier::RING_TIMER:		return "Ring Timer";
				case Modifier::ROBOTNIK:		return "Robotnik's Toybox";
				case Modifier::UPSIDE_DOWN:		return "Upside Down";
				case Modifier::MIRROR_WORLD:	return "Mirror World";
				case Modifier::MIRROR_CONTROLS:	return "Wrong Way";
				case Modifier::DISCO:			return "Disco";
				case Modifier::LIGHTS_OUT:		return "Lights Out";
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
				case Modifier::HICCUPS:			return "Hic! Jumps out of nowhere";
				case Modifier::ONE_HIT:			return "Rings won't save you";
				case Modifier::EGG_ROBOS:		return "They're everywhere";
				case Modifier::SHADOW:			return "Keep moving, he's right behind you";
				case Modifier::RING_TIMER:		return "Your rings run out. Don't let them";
				case Modifier::ROBOTNIK:		return "Bananas, bombs and more from above";
				case Modifier::UPSIDE_DOWN:		return "The world is on its head";
				case Modifier::MIRROR_WORLD:	return "Right is the new left";
				case Modifier::MIRROR_CONTROLS:	return "Left goes right, right goes left";
				case Modifier::DISCO:			return "Who touched the lights?";
				case Modifier::LIGHTS_OUT:		return "Bring your own light";
				default:						return "";
			}
		}
	}
}

#endif
