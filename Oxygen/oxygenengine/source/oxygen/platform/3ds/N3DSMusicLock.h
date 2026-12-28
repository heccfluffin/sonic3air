/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: modes with a song of their own - the acts' scripts can't fade it out or replace it by another act's or Knuckles' then.
*	Bosses, invincibility and the like still have theirs, but afterwards the mode's song comes back instead of the act's.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace musiclock
	{
		inline uint64 gKept = 0;
		inline uint64 gLast = 0;		// The song that the scripts have started last

		// Before each frame: "keep" is needed again then
		inline void nextFrame()				{ gKept = 0; }
		inline void keep(uint8 music)		{ gKept = music; }
		inline void keepSong(uint64 key)	{ gKept = key; }		// One of the port's own
		inline bool isPlaying(uint64 music)	{ return gLast == music; }

		// False if it shouldn't be played at all; it can also become another one
		inline bool onPlay(uint64& sfxId)
		{
			static const uint64 KNUCKLES[] = { rmx::getMurmur2_64(std::string_view("1f_sonic3")), rmx::getMurmur2_64(std::string_view("1f_proto")) };
			const bool isOfAct = (sfxId >= 0x01 && sfxId <= 0x17) || (sfxId >= 0x1f && sfxId <= 0x24) || sfxId == KNUCKLES[0] || sfxId == KNUCKLES[1];
			if (gKept != 0 && isOfAct && sfxId != gKept)
			{
				if (gLast == gKept)
					return false;
				sfxId = gKept;
			}
			if (isOfAct || (sfxId >= 0x18 && sfxId <= 0x30 && sfxId != 0x2a) || (sfxId >= 0xf0 && sfxId < 0x100))		// An extra life only interrupts it
				gLast = sfxId;
			return true;
		}
		inline bool onFadeOut(uint8 channel)	{ return channel != 0 || gKept == 0 || gLast != gKept; }
		inline void onStop(uint8 channel)		{ if (channel == 0)  gLast = 0; }
	}
}

#endif
