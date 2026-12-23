/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: swapping Time Attack ghosts with another player nearby. This is the package that goes through the air
*	(see N3DSNearby) and the check of what comes in: a recording made on another console, so nothing in it is taken on trust.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace ghostswap
	{
		struct Ghost
		{
			std::string mPlayerName;
			std::vector<uint8_t> mRecording;	// A whole ".s3rec" file (see PlayerRecorder); empty for a player without a run to share
			uint16_t mZoneAndAct = 0;			// These three get read from the recording
			uint8_t mCategory = 0;				// 0x10 = Sonic, 0x11 = Sonic - Max Control, 0x20 = Tails, 0x30 = Knuckles
			uint32_t mFrames = 0;
		};

		static const uint32_t MAX_FRAMES = 10 * 60 * 60;	// The game's own time limit

		std::vector<uint8_t> encode(const Ghost& ghost);

		// False if it isn't valid in any way
		bool decode(const std::vector<uint8_t>& data, Ghost& outGhost);

		// Reads zone, act, category and length of a recording file; false if it's not a valid one in the current format
		bool readRecording(std::vector<uint8_t>& recording, Ghost& outGhost);
	}
}

#endif
