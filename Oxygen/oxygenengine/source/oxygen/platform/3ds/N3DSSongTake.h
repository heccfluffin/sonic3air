/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: songs that go on where a song of the game would start over, and take that song's own notes from the ROM for it
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>


namespace n3ds
{
	// "song" has the song of the game at its place already. "table" is what comes behind "TAKE", see take() in build/_3ds/music/bigarms.py: the tracks of that song and how long to follow them,
	// then the places that get some of its notes. What is there already says how far they move up or down. Places behind "end" are left alone
	inline void takeNotes(std::vector<unsigned char>& song, const unsigned char* table, size_t size, size_t end)
	{
		struct Note { unsigned char mNote, mLength; };
		std::vector<Note> notes;
		const auto getWord = [&](size_t index)  { return (index + 2 <= size) ? ((size_t)table[index] << 8 | table[index + 1]) : 0; };
		const auto getByte = [&](size_t index)  { return (index < song.size()) ? song[index] : (unsigned char)0xf2; };
		const auto getPlace = [&](size_t index)  { return ((size_t)getByte(index) | (size_t)getByte(index + 1) << 8) & 0x7fff; };
		if (size < 3)
			return;
		const size_t numTracks = table[0];
		const int duration = (int)getWord(1);
		for (size_t track = 0; track < numTracks; ++track)
		{
			const size_t pointer = 3 + track * 2;
			if (pointer + 2 > size)
				return;
			size_t place = ((size_t)table[pointer] | (size_t)table[pointer + 1] << 8) & 0x7fff;
			unsigned char loops[256] = { 0 };
			std::vector<size_t> back;
			Note now = { 0, 0 };
			int time = 0;
			for (int steps = 0; time < duration && steps < 0x4000; ++steps)
			{
				const unsigned char command = getByte(place++);
				if (command < 0xe0)
				{
					if (command >= 0x80)
					{
						now.mNote = command;
						if (getByte(place) < 0x80)
							now.mLength = getByte(place++);
					}
					else
					{
						now.mLength = command;
					}
					notes.push_back(now);
					time += now.mLength;
					continue;
				}
				switch (command)
				{
					case 0xe3: case 0xe7: case 0xe9: case 0xfa:  break;
					case 0xe5:  place += 2;  break;
					case 0xf0:  place += 4;  break;
					case 0xf2:  steps = 0x4000;  break;
					case 0xf6:  place = getPlace(place);  break;
					case 0xf7:
					{
						unsigned char& loop = loops[getByte(place)];
						loop = (unsigned char)((loop ? loop : getByte(place + 1)) - 1);
						place = loop ? getPlace(place + 2) : (place + 4);
						break;
					}
					case 0xf8:  back.push_back(place + 2);  place = getPlace(place);  break;
					case 0xf9:
						if (back.empty())
							return;
						place = back.back();
						back.pop_back();
						break;
					default:  ++place;  break;
				}
			}
		}

		const size_t first = 3 + numTracks * 2;
		const size_t count = getWord(first);
		for (size_t k = 0; k < count; ++k)
		{
			const size_t entry = first + 2 + k * 5;
			if (entry + 5 > size)
				return;
			const size_t target = getWord(entry);
			const size_t from = getWord(entry + 2);
			const size_t number = table[entry + 4];
			if (target + number * 2 > end || from + number > notes.size())
				continue;
			for (size_t n = 0; n < number; ++n)
			{
				song[target + n * 2] = (unsigned char)(song[target + n * 2] + notes[from + n].mNote);
				song[target + n * 2 + 1] = (unsigned char)(song[target + n * 2 + 1] + notes[from + n].mLength);
			}
		}
	}
}
