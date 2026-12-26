/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: cork floors and rocks can't crush anybody (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSCrushGuard.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace crushguard
	{
		namespace
		{
			const uint32 CHARACTER = 0xffffb000;
			const uint32 SIZE = 0x4a;
			uint8 gBefore[SIZE] = {};		// The character, while everything was still fine
			bool gHasBefore = false;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			bool isUnderHarmlessBlock(int x, int y)
			{
				for (uint32 address = 0xffffb0de; address < 0xffffb0de + SIZE * 0x5a; address += SIZE)
				{
					switch (emu().readMemory32(address))
					{
						case 0x02a618:		// Cork floors: the three kinds of them
						case 0x02a502:
						case 0x02a6d4:
						case 0x01faf2:		// Rocks
						case 0x01fd08:
						case 0x01ff48:
						case 0x020002:
							break;
						default:
							continue;
					}
					const int dx = std::abs(x - emu().readMemory16(address + 0x10));
					const int dy = y - emu().readMemory16(address + 0x14);
					if (dx <= emu().readMemory8(address + 0x07) + 16 && dy > 0 && dy <= emu().readMemory8(address + 0x06) + 28)
						return true;
				}
				return false;
			}

			int getFloor(int x, int y)
			{
				for (int k = y - 12; k < y + 60; ++k)
				{
					if (robotnikraid::isSolid(x, k))
						return k;
				}
				return y + 60;
			}
		}

		void update(bool isInGame)
		{
			EmulatorInterface& emulatorInterface = emu();
			if (!isInGame || emulatorInterface.readMemory8(0xfffff600) != 0x0c)
			{
				gHasBefore = false;
				return;
			}
			const uint8 baseState = emulatorInterface.readMemory8(CHARACTER + 0x05);
			if (baseState == 0x02)
			{
				for (uint32 k = 0; k < SIZE; ++k)
					gBefore[k] = emulatorInterface.readMemory8(CHARACTER + k);
				gHasBefore = true;
				return;
			}
			if (baseState != 0x06 || !gHasBefore)
				return;
			gHasBefore = false;
			const int x = (gBefore[0x10] << 8) | gBefore[0x11];
			const int y = (gBefore[0x14] << 8) | gBefore[0x15];
			if ((gBefore[0x2a] & 0x02) != 0 || !isUnderHarmlessBlock(x, y))		// Nobody gets crushed in the air
				return;

			// Never happened; and on down the slope, out from under it
			for (uint32 k = 0; k < SIZE; ++k)
				emulatorInterface.writeMemory8(CHARACTER + k, gBefore[k]);
			const int left = getFloor(x - 6, y);
			const int right = getFloor(x + 6, y);
			const int direction = (left > right) ? -1 : 1;
			const int newX = x + direction * 4;
			emulatorInterface.writeMemory16(CHARACTER + 0x10, (uint16)newX);
			emulatorInterface.writeMemory16(CHARACTER + 0x14, (uint16)(y + clamp(getFloor(newX, y) - getFloor(x, y), 0, 6)));
			emulatorInterface.writeMemory16(CHARACTER + 0x1c, (uint16)(int16)(direction * 0x180));		// groundspeed
			AudioOut::instance().stopSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			RMX_LOG_INFO("Not crushed by a block that never moves, at " << x << ", " << y);
		}
	}
}

#endif
