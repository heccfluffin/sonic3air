/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: turns the character that's being played into another one (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSCharacterSwap.h"
#include "sonic3air/data/N3DSExtraCharacters.h"

#include "oxygen/application/Application.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace characterswap
	{
		namespace
		{
			const uint32 CHARACTER = 0xffffb000;
			const uint32 TAILS_TAILS = 0xffffcc0a;			// Three objects right behind each other
			const uint32 DUST = 0xffffcc54;
			const uint32 DUST_OF_TAILS = 0xffffcc9e;
			const uint32 SHIELD = 0xffffcce8;
			const uint32 OBJECT_SIZE = 0x4a;
			const uint32 INSTA_SHIELD_INIT = 0x0194ce;
			const uint32 TAILS_TAILS_INIT = 0x0160a6;

			// Character.BaseUpdate of each one, and their sprites' mappings
			const uint32 CODE[3] = { 0x010a94, 0x01365c, 0x016444 };
			const uint32 SLOT_MACHINE_CODE = 0x04b958;
			const uint32 MAPPINGS[3] = { 0x146620, 0x148eb8, 0x14a8d6 };

			// In the memory the scripts share with this side: nothing else uses it there, and it's a part of each saved state
			const uint32 MARK = 0x801300;
			const uint8 MARK_SET = 0x40;

			// Characters from mods are one of these three, too, plus a number (MISC mods) or a name (Extra Character Framework). That's what
			// their looks and moves depend on, so it has to go for a while as well
			const uint32 SELECTED = 0xffffff08;				// global.characters: the MISC mods have their own ones after the game's
			const uint32 MISC_NUMBER = CHARACTER + 0x29;
			const uint32 KEPT = MARK + 0x10;				// 1 if there's something kept here
			const uint32 KEPT_SELECTED = MARK + 0x12;
			const uint32 KEPT_MISC_NUMBER = MARK + 0x14;
			const uint32 KEPT_NUMBER = MARK + 0x16;
			const uint32 KEPT_NAME = MARK + 0x18;
			const uint32 KEPT_TAIL = MARK + 0x20;			// Some have one, like Fang
			const uint32 KEPT_ROW = MARK + 0x15;
			const uint32 KEPT_COLORS = MARK + 0x70;
			const uint16 LAST_OF_THE_GAME = 3;

			// Nobody needs two of Tails: if the character becomes him, the one who follows along is put aside, with his tails and his dust
			const uint32 FOLLOWER = 0xffffb04a;
			const uint32 KEPT_FOLLOWER = MARK + 0x180;		// 1 if he's kept here
			const uint32 KEPT_OBJECTS = MARK + 0x182;
			const uint32 FOLLOWER_OBJECTS[3] = { FOLLOWER, TAILS_TAILS, DUST_OF_TAILS };

			// Each of the three has a row of colors in these: above and below the water line, as it's shown and without any fading
			const uint32 PALETTES[4] = { 0x802000, 0x802180, 0x802300, 0x802480 };
			const uint32 ROW_SIZE = 0x40;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint8 getCurrent()		{ return emu().readMemory8(CHARACTER + 0x38); }

			void clearObject(uint32 address)
			{
				for (uint32 k = 0; k < OBJECT_SIZE; ++k)
					emu().writeMemory8(address + k, 0);
			}

			void copy(uint32 to, uint32 from, uint32 size)
			{
				for (uint32 k = 0; k < size; ++k)
					emu().writeMemory8(to + k, emu().readMemory8(from + k));
			}

			bool hasFollower()		{ return emu().readMemory32(FOLLOWER) == CODE[1]; }

			void putFollowerAway()
			{
				if (!hasFollower())
					return;
				for (uint32 k = 0; k < 3; ++k)
				{
					copy(KEPT_OBJECTS + k * OBJECT_SIZE, FOLLOWER_OBJECTS[k], OBJECT_SIZE);
					clearObject(FOLLOWER_OBJECTS[k]);
				}
				emu().writeMemory8(KEPT_FOLLOWER, 1);
			}

			// He comes flying in, like after he got lost
			void bringBackFollower(bool stillThere)
			{
				EmulatorInterface& memory = emu();
				if (memory.readMemory8(KEPT_FOLLOWER) == 0)
					return;
				memory.writeMemory8(KEPT_FOLLOWER, 0);
				if (!stillThere || memory.readMemory32(FOLLOWER) != 0)
					return;
				for (uint32 k = 0; k < 3; ++k)
					copy(FOLLOWER_OBJECTS[k], KEPT_OBJECTS + k * OBJECT_SIZE, OBJECT_SIZE);
				memory.writeMemory8(FOLLOWER + 0x05, 0x02);
				memory.writeMemory16(FOLLOWER + 0x10, 0x7f00);
				memory.writeMemory16(FOLLOWER + 0x14, 0);
				memory.writeMemory32(FOLLOWER + 0x18, 0);			// Both speeds
				memory.writeMemory16(FOLLOWER + 0x1c, 0);
				memory.writeMemory8(FOLLOWER + 0x2a, 0x02);			// In the air
				memory.writeMemory8(FOLLOWER + 0x2e, 0x81);
				memory.writeMemory8(FOLLOWER + 0x2f, 0);
				memory.writeMemory16(0xfffff702, 0);				// tails.control_counter
				memory.writeMemory16(0xfffff704, 0);				// tails.respawn_counter
				memory.writeMemory16(0xfffff708, 2);				// tails.ai_routine
			}

			// Characters from mods are one of the game's own, too, but with a number or a name
			bool isFromMod()
			{
				uint64 name = 0;
				uint16 number = 0;
				extrachars::exchangePlaying(name, number);
				const bool hasName = (name != 0);
				if (hasName)
					extrachars::exchangePlaying(name, number);
				return hasName || emu().readMemory16(SELECTED) > LAST_OF_THE_GAME || emu().readMemory8(MISC_NUMBER) > LAST_OF_THE_GAME;
			}

			// The mod's character can have its own colors where the ones of the new character should be
			void loadColors(uint8 character)
			{
				EmulatorInterface& memory = emu();
				static const uint8 UNDERWATER[7] = { 1, 3, 0, 4, 0, 2, 4 };			// By zone
				const uint8 zone = memory.readMemory8(0xfffffe10);
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = memory.getRegister(k);
				for (int k = 0; k < 4; ++k)
				{
					const uint32 row = PALETTES[k] + character * ROW_SIZE;
					copy(KEPT_COLORS + k * ROW_SIZE, row, ROW_SIZE);
					const uint8 variant = (k < 2) ? 0 : (zone < 7) ? UNDERWATER[zone] : 0;
					if (k >= 2 && variant == 0)
						continue;
					memory.getRegister(EmulatorInterface::Register::A0) = CHARACTER;
					CodeExec::FunctionExecData execData;
					execData.addParam(lemon::PredefinedDataTypes::UINT_8, character);
					execData.addParam(lemon::PredefinedDataTypes::UINT_32, row);
					execData.addParam(lemon::PredefinedDataTypes::UINT_8, variant);
					Application::instance().getSimulation().getCodeExec().executeScriptFunction("loadCharacterPalette", false, &execData);
				}
				for (size_t k = 0; k < 16; ++k)
					memory.getRegister(k) = registers[k];
				memory.writeMemory8(KEPT_ROW, character);
			}

			void hideModCharacter(uint8 to)
			{
				EmulatorInterface& memory = emu();
				if (memory.readMemory8(KEPT) != 0)
					return;
				uint64 name = 0;
				uint16 number = 0;
				extrachars::exchangePlaying(name, number);
				const uint16 selected = memory.readMemory16(SELECTED);
				const uint8 miscNumber = memory.readMemory8(MISC_NUMBER);
				if (name == 0 && selected <= LAST_OF_THE_GAME && miscNumber <= LAST_OF_THE_GAME)
					return;				// One of the game's own
				memory.writeMemory8(KEPT, 1);
				memory.writeMemory16(KEPT_SELECTED, selected);
				memory.writeMemory8(KEPT_MISC_NUMBER, miscNumber);
				memory.writeMemory16(KEPT_NUMBER, number);
				memory.writeMemory32(KEPT_NAME, (uint32)(name >> 32));
				memory.writeMemory32(KEPT_NAME + 4, (uint32)name);
				copy(KEPT_TAIL, TAILS_TAILS, OBJECT_SIZE);
				if (selected > LAST_OF_THE_GAME)
					memory.writeMemory16(SELECTED, (uint16)(getCurrent() + 1));		// The one it's based on, so all the ways through the act stay the same
				memory.writeMemory8(MISC_NUMBER, 0);
				if (getCurrent() != 1 && !hasFollower())
					clearObject(TAILS_TAILS);
				loadColors(to);
				memory.writeMemory8(0xfffff766, 0xff);			// Even if it's the same frame of the same character: with other sprites now
				RMX_LOG_INFO("Character swap: it's a mod's character, number " << selected << ", name " << rmx::hexString(name, 16));
			}

			void bringBackModCharacter(bool stillThere)
			{
				EmulatorInterface& memory = emu();
				if (memory.readMemory8(KEPT) == 0)
					return;
				memory.writeMemory8(KEPT, 0);
				if (memory.readMemory16(SELECTED) <= LAST_OF_THE_GAME)
					memory.writeMemory16(SELECTED, memory.readMemory16(KEPT_SELECTED));
				uint64 name = ((uint64)memory.readMemory32(KEPT_NAME) << 32) | memory.readMemory32(KEPT_NAME + 4);
				uint16 number = memory.readMemory16(KEPT_NUMBER);
				if (name != 0)
					extrachars::exchangePlaying(name, number);
				if (stillThere)
				{
					for (int k = 0; k < 4; ++k)
						copy(PALETTES[k] + std::min<uint32>(memory.readMemory8(KEPT_ROW), 2) * ROW_SIZE, KEPT_COLORS + k * ROW_SIZE, ROW_SIZE);
					memory.writeMemory8(MISC_NUMBER, memory.readMemory8(KEPT_MISC_NUMBER));
					copy(TAILS_TAILS, KEPT_TAIL, OBJECT_SIZE);
					memory.writeMemory8(0xfffff766, 0xff);
				}
			}

			bool isHidingModCharacter()		{ return (emu().readMemory8(MARK) & 0xfc) == MARK_SET && emu().readMemory8(KEPT) != 0; }

			// What Character.Initialization.shared does, but without starting over
			void change(uint8 to)
			{
				EmulatorInterface& memory = emu();
				const uint8 from = getCurrent();
				if (from == to || from > 2 || to > 2)
					return;
				memory.writeMemory32(CHARACTER, CODE[to]);
				memory.writeMemory8(CHARACTER + 0x38, to);
				memory.writeMemory32(CHARACTER + 0x0c, MAPPINGS[to]);
				memory.writeMemory16(CHARACTER + 0x0a, (memory.readMemory16(CHARACTER + 0x0a) & 0xf800) | (((to == 1) ? 0xd400 : 0xd000) >> 5));

				const uint8 flags = memory.readMemory8(CHARACTER + 0x2a);
				const uint8 height = (to == 1) ? 15 : 19;
				memory.writeMemory8(CHARACTER + 0x44, height);
				memory.writeMemory8(CHARACTER + 0x45, 9);
				if ((flags & 0x04) == 0)						// Everybody is the same size as a ball
				{
					// The feet stay where they are
					const float angle = (float)memory.readMemory8(CHARACTER + 0x26) / 128.0f * PI_FLOAT;
					const float taller = (float)((int)height - (int)memory.readMemory8(CHARACTER + 0x1e));
					memory.writeMemory8(CHARACTER + 0x1e, height);
					memory.writeMemory8(CHARACTER + 0x1f, 9);
					memory.writeMemory16(CHARACTER + 0x10, (uint16)((int)memory.readMemory16(CHARACTER + 0x10) + roundToInt(std::sin(angle) * taller)));
					memory.writeMemory16(CHARACTER + 0x14, (uint16)((int)memory.readMemory16(CHARACTER + 0x14) - roundToInt(std::cos(angle) * taller)));
				}

				// The moves nobody else has are over: flying, gliding, climbing, the drop dash
				uint8 state = memory.readMemory8(CHARACTER + 0x20);
				if (state >= 0x1e)
				{
					state = 0;
					if (memory.readMemory8(CHARACTER + 0x05) == 0x02)
						memory.writeMemory8(CHARACTER + 0x2a, flags | 0x02);		// In the air
				}
				memory.writeMemory8(CHARACTER + 0x20, state);
				memory.writeMemory8(CHARACTER + 0x21, 0xff);						// The animation starts from the beginning
				memory.writeMemory8(CHARACTER + 0x23, 0);
				memory.writeMemory8(CHARACTER + 0x24, 0);
				memory.writeMemory8(CHARACTER + 0x25, 0);
				memory.writeMemory8(CHARACTER + 0x2f, 0);
				memory.writeMemory8(CHARACTER + 0x3d, 0);							// The spin dash
				memory.writeMemory16(CHARACTER + 0x3e, 0);
				memory.writeMemory8(0xfffff766, 0xff);								// Which sprites are loaded
				memory.writeMemory8(0xfffff7de, 0xff);
				memory.writeMemory8(0xfffff74e, 0);									// knuckles.glideclimbstate
				memory.writeMemory16(0xffffee2c, 0x60);								// Not looking up or down
				memory.writeMemory16(0xffffee2e, 0x60);

				// Tails has some things of his own
				if (to == 1)
				{
					copy(0xfffffec0, 0xfffff760, 6);								// How fast
					clearObject(TAILS_TAILS);
					memory.writeMemory32(TAILS_TAILS, TAILS_TAILS_INIT);
					memory.writeMemory16(TAILS_TAILS + 0x30, 0xb000);
					copy(DUST_OF_TAILS, DUST, OBJECT_SIZE);
					memory.writeMemory8(DUST_OF_TAILS + 0x38, 1);
					clearObject(DUST);
					memory.writeMemory16(0xfffff708, 0);							// tails.ai_routine
				}
				else if (from == 1)
				{
					copy(0xfffff760, 0xfffffec0, 6);
					clearObject(TAILS_TAILS);
					copy(DUST, DUST_OF_TAILS, OBJECT_SIZE);
					memory.writeMemory8(DUST + 0x38, 0);
					clearObject(DUST_OF_TAILS);
				}
				if (to == 0 && memory.readMemory32(SHIELD) == 0)
				{
					memory.writeMemory32(SHIELD, INSTA_SHIELD_INIT);
					memory.writeMemory16(SHIELD + 0x42, 0xb000);
				}
			}
		}


		bool canSwap()
		{
			EmulatorInterface& memory = emu();
			const uint8 current = getCurrent();
			return current <= 2 && memory.readMemory32(CHARACTER) == CODE[current] && memory.readMemory8(CHARACTER + 0x05) == 0x02 &&
				   memory.readMemory8(CHARACTER + 0x2e) == 0 && memory.readMemory8(0xfffffe19) == 0 && memory.readMemory8(0xfffff667) == 0;		// Super, both
		}

		bool canSwapTo(uint8 character)
		{
			if (!canSwap())
				return false;
			if (character != 1 || !hasFollower())
				return true;
			// He might hang on to something. Unless he's away or on his way back, that has the same mark
			const uint16 routine = emu().readMemory16(0xfffff708);
			return emu().readMemory8(FOLLOWER + 0x05) == 0x02 && (emu().readMemory8(FOLLOWER + 0x2e) == 0 || routine == 0x02 || routine == 0x04);
		}

		bool canBecome(uint8 character)
		{
			return character <= 2 && (character != getCurrent() || isFromMod());
		}

		bool canSwapInBonusStage()
		{
			if (emu().readMemory8(0xfffffe10) != 0x15)
				return canSwap();
			return getCurrent() <= 2 && emu().readMemory32(CHARACTER) == SLOT_MACHINE_CODE && emu().readMemory8(CHARACTER + 0x05) == 0x02;
		}

		uint8 pick()
		{
			const uint8 current = getCurrent();
			const bool withTails = (emu().readMemory32(0xffffb04a) != 0);
			uint8 choices[3];
			size_t count = 0;
			for (uint8 k = 0; k < 3; ++k)
			{
				if (k != current && !(k == 1 && withTails))
					choices[count++] = k;
			}
			return choices[(size_t)(svcGetSystemTick() >> 6) % count];
		}

		void swapTo(uint8 character)
		{
			const uint8 before = getCurrent();
			if (character == 1 && before != 1)
				putFollowerAway();
			const bool inSlotMachine = (emu().readMemory32(CHARACTER) == SLOT_MACHINE_CODE);
			hideModCharacter(character);
			change(character);
			if (inSlotMachine)
			{
				emu().writeMemory32(CHARACTER, SLOT_MACHINE_CODE);
				clearObject(SHIELD);					// Nobody has one in there
			}
			if (character != 1)
				bringBackFollower(true);
			if ((emu().readMemory8(MARK) & 0xfc) != MARK_SET)		// Otherwise it has who they really are already
				emu().writeMemory8(MARK, MARK_SET | before);
			RMX_LOG_INFO("Character swap: from " << (int)before << " to " << (int)character);
		}

		bool isSwapped()
		{
			const uint8 mark = emu().readMemory8(MARK);
			return (mark & 0xfc) == MARK_SET && (mark & 0x03) != getCurrent();
		}

		bool isNow(uint8 character)
		{
			return getCurrent() == character && (isSwapped() || isHidingModCharacter());
		}

		bool hidesModCharacter()
		{
			return isHidingModCharacter();
		}

		void swapBack()
		{
			if (isSwapped() || isHidingModCharacter())
			{
				RMX_LOG_INFO("Character swap: back to " << (int)(emu().readMemory8(MARK) & 0x03));
				change(emu().readMemory8(MARK) & 0x03);
				bringBackModCharacter(true);
				bringBackFollower(true);
			}
			bringBackModCharacter(false);
			bringBackFollower(false);
			emu().writeMemory8(MARK, 0);
		}

		void onControls(bool isGoingOn)
		{
			EmulatorInterface& memory = emu();
			if (memory.readMemory8(MARK) == 0)
				return;
			const uint8 current = getCurrent();
			if ((memory.readMemory8(0xfffff600) & 0x7f) != 0x0c || current > 2 || memory.readMemory32(CHARACTER) != CODE[current])
			{
				if ((int8)memory.readMemory8(0xfffff711) <= 0)
				{
					bringBackModCharacter(false);
					bringBackFollower(false);
					memory.writeMemory8(MARK, 0);			// Another act: everybody is themselves again
				}
				return;
			}
			if (!isGoingOn || !(isSwapped() || isHidingModCharacter()))
			{
				swapBack();
				return;
			}
			// Without that, he's taken for the one who follows along, and those don't get to fly on their own
			if (current == 1)
				memory.writeMemory16(0xfffff702, 600);		// tails.control_counter
		}
	}
}

#endif
