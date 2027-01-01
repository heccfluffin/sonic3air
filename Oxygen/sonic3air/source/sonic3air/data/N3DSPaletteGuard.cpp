/*
*	Part of the Nintendo 3DS port of Sonic 3 A.I.R.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "sonic3air/data/N3DSPaletteGuard.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeZone.h"

#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace paletteguard
	{
		namespace
		{
			// Wrong colors in Hydrocity, above the water only, and worse with each jump: that was the stack, see "checkStack".
			// This is the second net: the act's own colors get compared with the ones shown, repaired, and the log tells what was wrong.
			const uint32 TABLE = 0x0a872c;			// Of all palettes in the ROM: address, target and size in 8 bytes each
			const uint32 SHOWN = 0xfffffc00;
			const uint32 SHOWN_WATER = 0xfffff080;
			const uint32 TARGET = 0xfffffc80;
			const int LEVEL_COLORS = 0x20;			// The level's are the last two of the four lines
			const int WRONG_FOR = 40;				// Frames, longer than any flash

			int gFrames = 0;
			int gWrongFrames = 0;
			int gRepairs = 0;
			uint16 gZoneAct = 0xffff;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// The game keeps a small stack in its memory (register A7), and right below it are all the colors. Some character mods put something on it
			// with each double jump and never take it off again, so it grows into the colors after a while: first the ones above the water, then the objects' ones.
			// Inside a level, the stack is as good as empty between two frames
			const uint32 STACK_TOP = 0xfffffe00;
			const uint32 STACK_TOLERANCE = 0x40;

			void checkStack()
			{
				if (emu().readMemory8(0xfffff600) != 0x0c || emu().readMemory16(0xfffff63a) != 0)	// Running level, not paused
					return;
				uint32& stackPointer = emu().getRegister(15);
				const uint32 address = stackPointer | 0xff000000;
				if (address <= STACK_TOP && address >= STACK_TOP - STACK_TOLERANCE)
					return;
				static int logged = 0;
				if (++logged <= 5)
					RMX_LOG_INFO("Stack: was at " << rmx::hexString(stackPointer, 8) << ", a script mod leaves things on it. Emptied");
				stackPointer = STACK_TOP;
			}

			uint32 getColorsInRom(int index, int firstColor)
			{
				const uint32 entry = TABLE + index * 8;
				const int start = (emu().readMemory16(entry + 4) & 0x7f) / 2;
				return emu().readMemory32(entry) + (firstColor - start) * 2;
			}

			// Flowing water, and the pools at the start of act 1
			inline bool isAnimated(int color)	{ return (color >= 0x23 && color <= 0x26) || (color >= 0x38 && color <= 0x3a); }

			int countWrong(uint32 shown, uint32 inRom)
			{
				int wrong = 0;
				for (int k = LEVEL_COLORS + 1; k < 0x40; ++k)
				{
					if (k != 0x30 && !isAnimated(k) && emu().readMemory16(shown + k * 2) != emu().readMemory16(inRom + (k - LEVEL_COLORS) * 2))
						++wrong;
				}
				return wrong;
			}

			void repair(uint32 shown, uint32 inRom)
			{
				for (int k = LEVEL_COLORS + 1; k < 0x40; ++k)
				{
					if (k == 0x30 || isAnimated(k))
						continue;
					const uint16 is = emu().readMemory16(shown + k * 2);
					const uint16 should = emu().readMemory16(inRom + (k - LEVEL_COLORS) * 2);
					if (is == should)
						continue;
					if (gRepairs < 4)
						RMX_LOG_INFO("Colors: " << rmx::hexString(shown + k * 2, 8) << " was " << rmx::hexString(is, 4) << " instead of " << rmx::hexString(should, 4));
					emu().writeMemory16(shown + k * 2, should);
				}
			}
		}

		void onPostFrame()
		{
			checkStack();

			const uint16 zoneAct = emu().readMemory16(0xfffffe10);
			const bool quiet = (zoneAct == 0x0100 || zoneAct == 0x0101) && emu().readMemory8(0xfffff600) == 0x0c	// In a level, and not loading it
				&& emu().readMemory16(0xfffffe02) == 0 && emu().readMemory16(0xffffee50) == 0						// No restart, no fading
				&& emu().readMemory16(0xfffff63a) == 0 && emu().readMemory8(0xffffb005) < 6							// Not paused, nobody's dying
				&& !madezone::isInstalled();
			if (!quiet || zoneAct != gZoneAct)
			{
				gZoneAct = quiet ? zoneAct : 0xffff;
				gWrongFrames = 0;
				return;
			}

			// Same for the colors as they get drawn: the next frame converts them all again, instead of only those that changed
			if (++gFrames % 60 == 0)
			{
				PaletteManager& paletteManager = RenderParts::instance().getPaletteManager();
				paletteManager.getMainPalette(0).invalidatePackedColorCache();
				paletteManager.getMainPalette(1).invalidatePackedColorCache();
			}

			const int act = zoneAct & 1;
			const uint32 level = getColorsInRom(0x0c + act, LEVEL_COLORS);
			// A mod with own colors for the zone has them in the target as well. Those are fine the way they are
			if (countWrong(TARGET, level) != 0 && countWrong(TARGET, getColorsInRom(0x0c, LEVEL_COLORS)) != 0)
				return;

			const uint32 water = getColorsInRom(0x31 + act, LEVEL_COLORS);
			if (countWrong(SHOWN, level) + countWrong(SHOWN_WATER, water) == 0)
			{
				gWrongFrames = 0;
				return;
			}
			if (++gWrongFrames < WRONG_FOR)
				return;
			gWrongFrames = 0;
			RMX_LOG_INFO("Colors: wrong ones in Hydrocity " << (act + 1) << ", repairing them");
			repair(SHOWN, level);
			repair(SHOWN_WATER, water);
			++gRepairs;
		}
	}
}

#endif
