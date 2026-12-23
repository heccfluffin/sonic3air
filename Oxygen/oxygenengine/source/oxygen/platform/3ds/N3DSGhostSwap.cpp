/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: swapping Time Attack ghosts (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSGhostSwap.h"

#include <string.h>
#include <algorithm>


namespace n3ds
{
	namespace ghostswap
	{
		namespace
		{
			// Package: 0 magic, 4 version, 8 name (up to 31 bytes), 40 the recording
			const uint8_t MAGIC[4] = { 'S', '3', 'G', 'H' };
			const uint8_t VERSION = 1;
			const size_t HEADER_SIZE = 40;

			// Recording files, see "PlayerRecorder::serializeRecording"
			const uint16_t RECORDING_FORMAT = 0x0106;
			const size_t SETTING_SIZE = 5;		// uint32 ID, uint8 value
			const size_t FRAME_SIZE = 14;		// uint16 input, uint32 x, uint32 y, uint16 sprite, uint8 rotation, uint8 flags
			const size_t FRAME_SPRITE = 10;

			uint32_t get16(const uint8_t* data)		{ return (uint32_t)data[0] | ((uint32_t)data[1] << 8); }
			uint32_t get32(const uint8_t* data)		{ return get16(data) | (get16(data + 2) << 16); }
		}

		std::vector<uint8_t> encode(const Ghost& ghost)
		{
			std::vector<uint8_t> data(HEADER_SIZE, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			memcpy(&data[8], ghost.mPlayerName.data(), std::min<size_t>(ghost.mPlayerName.size(), 31));
			data.insert(data.end(), ghost.mRecording.begin(), ghost.mRecording.end());
			return data;
		}

		bool decode(const std::vector<uint8_t>& data, Ghost& outGhost)
		{
			outGhost = Ghost();
			if (data.size() < HEADER_SIZE || memcmp(&data[0], MAGIC, 4) != 0 || data[4] != VERSION)
				return false;

			for (size_t k = 8; k < 8 + 31 && data[k] != 0; ++k)
			{
				if (data[k] >= 0x20 && data[k] != 0x7f)		// No control characters
					outGhost.mPlayerName += (char)data[k];
			}
			if (outGhost.mPlayerName.empty())
				outGhost.mPlayerName = "A player";

			outGhost.mRecording.assign(data.begin() + HEADER_SIZE, data.end());
			return outGhost.mRecording.empty() || readRecording(outGhost.mRecording, outGhost);
		}

		bool readRecording(std::vector<uint8_t>& recording, Ghost& outGhost)
		{
			// Identifier, format version, game version, settings, zone and act, category, number of frames, frames
			if (recording.size() < 16 || memcmp(&recording[0], "S3AIRREC", 8) != 0 || get16(&recording[8]) != RECORDING_FORMAT)
				return false;
			size_t position = 16 + get16(&recording[14]) * SETTING_SIZE;
			if (recording.size() < position + 7)
				return false;

			outGhost.mZoneAndAct = (uint16_t)get16(&recording[position]);
			outGhost.mCategory = recording[position + 2];
			outGhost.mFrames = get32(&recording[position + 3]);
			position += 7;
			if ((outGhost.mZoneAndAct >> 8) > 0x16 || (outGhost.mZoneAndAct & 0xff) > 1)
				return false;
			if (outGhost.mCategory != 0x10 && outGhost.mCategory != 0x11 && outGhost.mCategory != 0x20 && outGhost.mCategory != 0x30)
				return false;
			if (outGhost.mFrames == 0 || outGhost.mFrames > MAX_FRAMES || recording.size() != position + outGhost.mFrames * FRAME_SIZE)
				return false;

			// Sprites get looked up in tables in the ROM: only those that exist (0x100 and up are A.I.R.'s own ones for Sonic,
			// drop dash and Super Peel-Out), otherwise the one before stays
			const uint32_t endSprite = (outGhost.mCategory < 0x20) ? 0x110 : 0x100;
			uint8_t lastSprite[2] = { 0, 0 };
			for (uint32_t k = 0; k < outGhost.mFrames; ++k)
			{
				uint8_t* sprite = &recording[position + k * FRAME_SIZE + FRAME_SPRITE];
				if (get16(sprite) >= endSprite)
					memcpy(sprite, lastSprite, 2);
				memcpy(lastSprite, sprite, 2);
			}
			return true;
		}
	}
}

#endif
