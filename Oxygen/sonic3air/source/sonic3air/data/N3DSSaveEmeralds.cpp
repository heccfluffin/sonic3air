/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: puts the Chaos and Super Emeralds won in the Chaos Challenge into one of the Data Select saves (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSSaveEmeralds.h"

#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/simulation/PersistentData.h"


namespace n3ds
{
	namespace saveemeralds
	{
		namespace
		{
			// As the game's scripts (saveslots.lemon) store them: 8 slots with 10 bytes each. Byte 0 is 0x80 for an empty one, with the lowest
			// two bits set for a completed game; byte 2 has the characters in its upper half; byte 3 is the zone, in the order they're played;
			// bytes 6 and 7 are the emeralds, two bits each from the top: 0 = missing, 1 = Chaos Emerald, 2 = handed in, 3 = Super Emerald
			const char* FILE_NAME = "s3air_saveslots";
			const char* KEY = "SRAM_Saveslots";
			const int NUM_SLOTS = 8;
			const size_t SLOT_SIZE = 10;

			const std::vector<uint8>& readSlots()
			{
				return PersistentData::instance().getData(rmx::getMurmur2_64(std::string_view(FILE_NAME)), rmx::getMurmur2_64(std::string_view(KEY)));
			}

			inline int getShift(int emerald)  { return 14 - emerald * 2; }

			enum State { MISSING = 0, CHAOS = 1, HANDED_IN = 2, SUPER = 3 };

			inline int getState(uint16 states, int emerald)  { return (states >> getShift(emerald)) & 3; }

			int countStates(uint16 states, State state)
			{
				int count = 0;
				for (int k = 0; k < NUM_EMERALDS; ++k)
				{
					if (getState(states, k) == state)
						++count;
				}
				return count;
			}

			inline int countEmeralds(uint16 states)  { return NUM_EMERALDS - countStates(states, MISSING); }

			std::vector<Save> collectSaves(bool forSuper)
			{
				std::vector<Save> saves;
				const std::vector<uint8>& data = readSlots();
				if (data.size() < NUM_SLOTS * SLOT_SIZE)
					return saves;

				for (int slot = 0; slot < NUM_SLOTS; ++slot)
				{
					const uint8* bytes = &data[(size_t)slot * SLOT_SIZE];
					if (bytes[0] & 0x80)
						continue;
					Save save;
					save.mSlot = slot;
					const uint16 states = (uint16)((bytes[6] << 8) | bytes[7]);
					save.mEmeralds = countEmeralds(states);
					save.mSuperEmeralds = countStates(states, SUPER);
					save.mHandedIn = (save.mSuperEmeralds + countStates(states, HANDED_IN) > 0);
					if (forSuper ? (save.mEmeralds < NUM_EMERALDS || countStates(states, HANDED_IN) == 0) : (save.mEmeralds >= NUM_EMERALDS))
						continue;

					static const char* const CHARACTERS[5] = { "Sonic & Tails", "Sonic", "Tails", "Knuckles", "Knuckles & Tails" };
					const int characters = bytes[2] >> 4;
					save.mCharacters = (characters < 5) ? CHARACTERS[characters] : "Someone";

					static const uint8 ZONES[13] = { 0, 1, 2, 3, 5, 6, 7, 4, 8, 9, 0xff, 10, 11 };
					if (bytes[0] & 0x03)
						save.mPlace = "Completed";
					else if (bytes[3] >= 13)
						save.mPlace = "Doomsday";
					else if (ZONES[bytes[3]] == 0xff)
						save.mPlace = "Hidden Palace";
					else
						save.mPlace = challenges::getZoneName(ZONES[bytes[3]]);
					saves.push_back(save);
				}
				return saves;
			}
		}

		std::vector<Save> getSaves()			{ return collectSaves(false); }
		std::vector<Save> getSavesForSuper()	{ return collectSaves(true); }

		bool fill(int slot)
		{
			std::vector<uint8> data = readSlots();
			if (slot < 0 || slot >= NUM_SLOTS || data.size() < NUM_SLOTS * SLOT_SIZE)
				return false;
			uint8* bytes = &data[(size_t)slot * SLOT_SIZE];
			uint16 states = (uint16)((bytes[6] << 8) | bytes[7]);
			if ((bytes[0] & 0x80) || countEmeralds(states) >= NUM_EMERALDS)
				return false;

			for (int k = 0; k < NUM_EMERALDS; ++k)
			{
				if (getState(states, k) == MISSING)
					states |= (uint16)(CHAOS << getShift(k));
			}
			bytes[6] = (uint8)(states >> 8);
			bytes[7] = (uint8)states;
			PersistentData::instance().setData(FILE_NAME, KEY, data);
			RMX_LOG_INFO("Chaos Emeralds: save " << (slot + 1) << " has all seven now");
			return true;
		}

		int addSuper(int slot)
		{
			std::vector<uint8> data = readSlots();
			if (slot < 0 || slot >= NUM_SLOTS || data.size() < NUM_SLOTS * SLOT_SIZE)
				return 0;
			uint8* bytes = &data[(size_t)slot * SLOT_SIZE];
			if (bytes[0] & 0x80)
				return 0;
			uint16 states = (uint16)((bytes[6] << 8) | bytes[7]);
			if (countEmeralds(states) < NUM_EMERALDS)
				return 0;
			for (int k = 0; k < NUM_EMERALDS; ++k)
			{
				if (getState(states, k) != HANDED_IN)
					continue;
				states |= (uint16)(SUPER << getShift(k));
				bytes[6] = (uint8)(states >> 8);
				bytes[7] = (uint8)states;
				PersistentData::instance().setData(FILE_NAME, KEY, data);
				const int count = countStates(states, SUPER);
				RMX_LOG_INFO("Super Emeralds: save " << (slot + 1) << " has " << count << " now");
				return count;
			}
			return 0;
		}
	}
}

#endif
