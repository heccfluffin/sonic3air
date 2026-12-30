/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Where the challenges' own enemies and attacks have to hold back, so every act stays beatable.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace fairplay
	{
		namespace
		{
			// A hit throws the character about 130 pixels to the side: what's that close to a loop counts as well
			const int LOOP_REACH_X = 8;			// In blocks of 16 pixels
			const int LOOP_REACH_Y = 5;
			const int SWITCH_REACH = 288;		// How far a loop's path switches are away at most, in pixels

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// The level's 16 x 16 block at a position (see N3DSRobotnikRaid) has walls for only one of the two ways through a loop
			bool isLoopBlock(int blockX, int blockY)
			{
				EmulatorInterface& emulatorInterface = emu();
				const int chunkX = blockX >> 3;
				const int chunkY = blockY >> 3;
				if (blockX < 0 || blockY < 0 || chunkX >= emulatorInterface.readMemory16(0xffff8000) || chunkY >= std::max<int>(emulatorInterface.readMemory16(0xffff8004), 1))
					return false;
				const uint32 row = emulatorInterface.readMemory16(0xffff8008 + (chunkY & 0x1f) * 4);
				const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + chunkX);
				const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
				const uint16 block = emulatorInterface.readMemory16(chunkData + (blockY & 7) * 16 + (blockX & 7) * 2);
				if ((block & 0xf000) == 0)
					return false;
				const uint32 index = (block & 0x03ff) * 2;
				const bool firstWay = (block & 0x3000) != 0 && emulatorInterface.readMemory8(emulatorInterface.readMemory32(0xfffff7b4) + index) != 0;
				const bool secondWay = (block & 0xc000) != 0 && emulatorInterface.readMemory8(emulatorInterface.readMemory32(0xfffff7b8) + index) != 0;
				return firstWay != secondWay;
			}

			// The objects that switch between the two ways are at every loop. Different walls alone aren't enough: Flying Battery has
			// them nearly everywhere, for the inside and the outside of the ship. From the act's object list (see N3DSEggRobos)
			bool isNearPathSwitch(int x, int y)
			{
				EmulatorInterface& emulatorInterface = emu();
				const bool inSandopolis = (emulatorInterface.readMemory8(0xfffffe10) == 0x08);
				for (uint32 address = 0x810000; address < 0x810000 + 6 * 2048; address += 6)
				{
					const int switchX = emulatorInterface.readMemory16(address);
					if (switchX > x + SWITCH_REACH)			// Sorted from left to right, with 0xffff at the end
						return false;
					if (switchX < x - SWITCH_REACH)
						continue;
					const uint8 type = emulatorInterface.readMemory8(address + 4);
					if (type != 0x02 && !(inSandopolis && (type == 0x3a || type == 0x3b)))
						continue;
					if (std::abs((int)(emulatorInterface.readMemory16(address + 2) & 0x0fff) - y) <= SWITCH_REACH)
						return true;
				}
				return false;
			}

			// Other things that go wrong when the character gets thrown out of the middle of them
			bool isHeldBySomething()
			{
				EmulatorInterface& emulatorInterface = emu();
				if (emulatorInterface.readMemory8(0xffffb02e) != 0 ||				// char.control_flags: in a tube, on a rope...
					emulatorInterface.readMemory8(0xffffb02d) != 0 ||				// char.flags2d: on a corkscrew, a turning cylinder or wound up in a vine
					(emulatorInterface.readMemory8(0xffffb037) & 0x80) != 0)		// char.protection_flag: the game itself doesn't let anything hurt them, like on a spinning top
					return true;
				if ((emulatorInterface.readMemory8(0xffffb03d) & 0x80) != 0)		// Rolling through a tunnel that doesn't let them stand up
					return true;
				const uint8 state = emulatorInterface.readMemory8(0xffffb020);		// char.state: on a pulley, grabbed, holding on, hanging
				return state == 0x0b || state == 0x0e || state == 0x11 || state == 0x14;
			}
		}

		bool isInLoop()
		{
			if (isHeldBySomething())
				return true;

			// The answer stays the same for the whole frame
			static uint32 answeredFor[2] = { 0xffffffff, 0xffffffff };
			static bool answer = false;
			EmulatorInterface& emulatorInterface = emu();
			const int x = emulatorInterface.readMemory16(0xffffb010);
			const int y = emulatorInterface.readMemory16(0xffffb014);
			const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
			const uint8 rotation = emulatorInterface.readMemory8(0xffffb026);
			const uint32 question[2] = { ((uint32)x << 16) | (uint32)y, ((uint32)emulatorInterface.readMemory16(0xfffffe04) << 16) | ((uint32)rotation << 8) | (flags & 0x02) };		// level.framecounter
			if (question[0] == answeredFor[0] && question[1] == answeredFor[1])
				return answer;
			answeredFor[0] = question[0];
			answeredFor[1] = question[1];

			// Running along a wall or upside down (more than 45 degrees)
			answer = (flags & 0x02) == 0 && std::abs((int)(int8)rotation) > 0x20;
			if (answer || !isNearPathSwitch(x, y))
				return answer;
			for (int dy = -LOOP_REACH_Y; dy <= LOOP_REACH_Y && !answer; ++dy)
			{
				for (int dx = -LOOP_REACH_X; dx <= LOOP_REACH_X && !answer; ++dx)
					answer = isLoopBlock((x >> 4) + dx, (y >> 4) + dy);
			}
			return answer;
		}

		bool isSafeToHop()
		{
			EmulatorInterface& emulatorInterface = emu();
			const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
			if ((flags & 0x26) != 0 || emulatorInterface.readMemory8(0xffffb005) != 0x02 || emulatorInterface.readMemory8(0xffffb03d) != 0)		// In the air, rolling, pushing; spin dash
				return false;
			const uint8 animation = emulatorInterface.readMemory8(0xffffb020);
			if (animation == 0x08 || animation == 0x09 || std::abs((int)(int8)emulatorInterface.readMemory8(0xffffb026)) > 0x18 || isInLoop() || isWaiting())		// Crouching, or it's steep
				return false;

			// A hop takes about three quarters of a second
			const int x = emulatorInterface.readMemory16(0xffffb010);
			const int y = emulatorInterface.readMemory16(0xffffb014);
			const int way = (int16)emulatorInterface.readMemory16(0xffffb01c) * 45 / 0x100;
			const int left = x - 72 + std::min(way, 0) * 5 / 4;
			const int right = x + 72 + std::max(way, 0) * 5 / 4;
			for (uint32 address = 0xffffb0de; address < 0xffffcfcb - 0x4a; address += 0x4a)
			{
				const uint32 code = emulatorInterface.readMemory32(address);
				if (code == 0)
					continue;
				const int objectX = emulatorInterface.readMemory16(address + 0x10);
				const int objectY = emulatorInterface.readMemory16(address + 0x14);
				if (objectX < left - 24 || objectX > right + 24 || std::abs(objectY - y) > 150)
					continue;
				if (code >= 0x023f84 && code < 0x024456)		// All kinds of spikes, also the ones to push
					return false;
				if (code >= 0x01ccae && code < 0x01d100)		// The switches at a loop
					return false;
				const uint8 touch = emulatorInterface.readMemory8(address + 0x28);
				if (touch != 0 && (touch & 0x40) == 0)			// A badnik, or something that hurts
					return false;
			}
			for (int place = left; place <= right; place += 24)
			{
				bool isThere = false;
				for (int depth = -48; depth < 130 && !isThere; depth += 8)
					isThere = robotnikraid::isSolid(place, y + depth);
				if (!isThere)
					return false;
			}
			return true;
		}

		bool isWaiting()
		{
			EmulatorInterface& emulatorInterface = emu();
			if (emulatorInterface.readMemory16(0xfffffe10) == 0x0801 && emulatorInterface.readMemory16(0xffffeeb2) == 0x10)		// level.special_scrolling: the sand is rising
				return true;
			if (emulatorInterface.readMemory8(0xffffb02e) != 0)		// char.control_flags: held by something
				return true;
			const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
			if ((flags & 0x02) != 0)
				return false;
			if ((flags & 0x20) != 0)			// Pushing
				return true;
			return (flags & 0x08) != 0 && emulatorInterface.readMemory16(0xffffb01c) == 0;		// Standing still on an object
		}
	}
}

#endif
