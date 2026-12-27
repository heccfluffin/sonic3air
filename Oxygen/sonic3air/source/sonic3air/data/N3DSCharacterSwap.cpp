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

#include "oxygen/simulation/EmulatorInterface.h"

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
			const uint32 MAPPINGS[3] = { 0x146620, 0x148eb8, 0x14a8d6 };

			// In the memory the scripts share with this side: nothing else uses it there, and it's a part of each saved state
			const uint32 MARK = 0x801300;
			const uint8 MARK_SET = 0x40;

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
			change(character);
			if (!isSwapped())
				emu().writeMemory8(MARK, MARK_SET | before);
			RMX_LOG_INFO("Character swap: from " << (int)before << " to " << (int)character);
		}

		bool isSwapped()
		{
			const uint8 mark = emu().readMemory8(MARK);
			return (mark & 0xfc) == MARK_SET && (mark & 0x03) != getCurrent();
		}

		void swapBack()
		{
			if (isSwapped())
			{
				RMX_LOG_INFO("Character swap: back to " << (int)(emu().readMemory8(MARK) & 0x03));
				change(emu().readMemory8(MARK) & 0x03);
			}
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
					memory.writeMemory8(MARK, 0);			// Another act: everybody is themselves again
				return;
			}
			if (!isGoingOn || !isSwapped())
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
