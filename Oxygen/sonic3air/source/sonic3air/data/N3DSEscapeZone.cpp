/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the way out of the exploding Death Egg (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSEscapeZone.h"

#include "oxygen/resources/RawDataCollection.h"


namespace n3ds
{
	namespace escapezone
	{
		namespace
		{
			// The act in columns of its 128 x 128 pixel pieces ("chunks"): the piece with the floor's surface and the one with the
			// ceiling's, each with its row. Above the ceiling and below the floor everything is filled with girders, in between is air.
			//  1. out of the hall, over a hill			4. pillars over a pit (with springs in it)
			//  2. up the broken stairs					5. a long way down
			//  3. a spring up a shaft, and a sprint	6. up in hops, a spring, and the last sprint into the open
			struct Column
			{
				int8 mFloorRow;
				uint8 mFloor;
				int8 mCeilingRow;		// -1 for none
				uint8 mCeiling;
			};
			struct ObjectEntry
			{
				uint16 mX;
				uint16 mY;
				uint8 mType;			// In S&K's object list: 0x01 monitor, 0x07 spring, 0x08 spikes, 0xa4 Spikebonker
				uint8 mSubtype;
			};

			const Column COLUMNS[] =
			{
				{ 19, 0x02, 17, 0x03 }, { 19, 0x02, 17, 0x03 }, { 19, 0x02, 17, 0x03 }, { 19, 0x02, 17, 0x03 }, { 19, 0x24, 17, 0x03 }, { 19, 0x2f, 16, 0x05 },
				{ 19, 0x04, 16, 0x05 }, { 19, 0x1a, 16, 0x05 }, { 19, 0x1b, 17, 0x03 }, { 19, 0x1c, 17, 0x03 }, { 19, 0x2d, 17, 0x05 }, { 19, 0x2d, 17, 0x05 },
				{ 19, 0x2d, 17, 0x05 }, { 19, 0x2e, 17, 0x03 }, { 18, 0x2d, 16, 0x05 }, { 18, 0x2e, 16, 0x03 }, { 18, 0x2e, 16, 0x03 }, { 17, 0x2d, 15, 0x05 },
				{ 17, 0x2d, 15, 0x05 }, { 17, 0x2d, 12, 0x03 }, { 14, 0x02, 12, 0x03 }, { 14, 0x1c, 12, 0x03 }, { 14, 0x2d, 12, 0x05 }, { 14, 0x2d, 12, 0x05 },
				{ 14, 0x2d, 12, 0x05 }, { 14, 0x2d, 12, 0x05 }, { 14, 0x2d, 12, 0x05 }, { 14, 0x2d, 12, 0x05 }, { 14, 0x2d, 12, 0x05 }, { 16, 0x2e, 11, 0x05 },
				{ 14, 0x2d, 11, 0x05 }, { 16, 0x2e, 11, 0x05 }, { 14, 0x2d, 11, 0x05 }, { 16, 0x2e, 11, 0x05 }, { 16, 0x2e, 11, 0x05 }, { 14, 0x2d, 11, 0x05 },
				{ 14, 0x2d, 11, 0x05 }, { 14, 0x2d, 12, 0x05 }, { 14, 0x1d, 12, 0x05 }, { 15, 0x1a, 12, 0x05 }, { 15, 0x1b, 13, 0x03 }, { 15, 0x1c, 13, 0x03 },
				{ 15, 0x1d, 13, 0x05 }, { 16, 0x1a, 13, 0x05 }, { 16, 0x1b, 14, 0x03 }, { 16, 0x02, 14, 0x03 }, { 16, 0x02, 14, 0x03 }, { 16, 0x02, 14, 0x03 },
				{ 16, 0x02, 14, 0x03 }, { 16, 0x04, 13, 0x05 }, { 15, 0x02, 13, 0x03 }, { 15, 0x04, 12, 0x05 }, { 14, 0x22, 12, 0x05 }, { 14, 0x23, 12, 0x03 },
				{ 14, 0x02, 12, 0x03 }, { 14, 0x02, 10, 0x05 }, { 13, 0x04, 10, 0x05 }, { 13, 0x04, 10, 0x05 }, { 13, 0x1a, 10, 0x05 }, { 13, 0x1b, 11, 0x03 },
				{ 13, 0x1c, 11, 0x03 }, { 13, 0x2d, 11, 0x05 }, { 13, 0x2d, 11, 0x05 }, { 13, 0x2d, 11, 0x05 }, { 13, 0x2d, 11, 0x05 }, { 13, 0x2d, 11, 0x05 },
				{ 13, 0x2d, 11, 0x05 }, { 13, 0x23, 11, 0x03 }, { 13, 0x24, 11, 0x03 }, { 13, 0x2f, 10, 0x05 }, { 13, 0x04, -1, 0x00 }, { 13, 0x04, -1, 0x00 },
				{ 13, 0x04, -1, 0x00 }, { 13, 0x04, -1, 0x00 }, { 13, 0x04, -1, 0x00 }, { 13, 0x04, -1, 0x00 }, { 13, 0x04, -1, 0x00 }, { 13, 0x04, -1, 0x00 },
			};
			const ObjectEntry OBJECTS[] =
			{
				{ 1576, 2512, 0x08, 0x10 }, { 2000, 2276, 0xa4, 0x20 }, { 2544, 2264, 0x07, 0x00 }, { 3264, 1872, 0x08, 0x10 },
				{ 3520, 1798, 0xa4, 0x20 }, { 3520, 1872, 0x08, 0x10 }, { 3824, 2072, 0x07, 0x02 }, { 4080, 2072, 0x07, 0x02 },
				{ 4264, 1764, 0xa4, 0x30 }, { 4464, 2072, 0x07, 0x02 }, { 4800, 1872, 0x01, 0x03 }, { 6160, 2096, 0x08, 0x00 },
				{ 7152, 1848, 0x07, 0x02 }, { 8128, 1744, 0x08, 0x10 },
			};
			const uint16 RINGS[][2] =
			{
				{ 384, 2476 }, { 408, 2476 }, { 432, 2476 }, { 456, 2476 }, { 480, 2476 }, { 788, 2412 }, { 812, 2412 }, { 836, 2412 },
				{ 860, 2412 }, { 1280, 2505 }, { 1304, 2508 }, { 1328, 2508 }, { 1352, 2508 }, { 1376, 2508 }, { 1400, 2508 }, { 1624, 2458 },
				{ 1656, 2434 }, { 1688, 2426 }, { 1720, 2434 }, { 1752, 2444 }, { 2192, 2252 }, { 2216, 2252 }, { 2240, 2252 }, { 2264, 2252 },
				{ 2536, 1872 }, { 2536, 1928 }, { 2536, 1984 }, { 2536, 2040 }, { 2536, 2096 }, { 2536, 2152 }, { 2816, 1865 }, { 2840, 1868 },
				{ 2864, 1868 }, { 2888, 1868 }, { 2912, 1868 }, { 2936, 1868 }, { 2960, 1868 }, { 2984, 1868 }, { 3692, 1858 }, { 3725, 1826 },
				{ 3759, 1810 }, { 3792, 1810 }, { 3826, 1826 }, { 3860, 1858 }, { 3948, 1858 }, { 3981, 1826 }, { 4015, 1810 }, { 4048, 1810 },
				{ 4082, 1826 }, { 4116, 1858 }, { 5760, 2089 }, { 5784, 2092 }, { 5808, 2092 }, { 5832, 2092 }, { 5856, 2092 }, { 5880, 2092 },
				{ 5904, 2092 }, { 5928, 2092 }, { 5952, 2092 }, { 5976, 2092 }, { 7178, 1644 }, { 7202, 1644 }, { 7226, 1644 }, { 7250, 1644 },
				{ 8448, 1740 }, { 8472, 1740 }, { 8496, 1740 }, { 8520, 1740 }, { 8544, 1740 }, { 8568, 1740 }, { 8592, 1733 }, { 8616, 1727 },
				{ 8640, 1721 }, { 8664, 1715 },
			};

			const int NUM_COLUMNS = (int)(sizeof(COLUMNS) / sizeof(COLUMNS[0]));
			const int OPEN_COLUMNS = 8;		// The last ones, under the open sky
			const uint8 CHUNK_AIR = 0x00;
			const uint8 CHUNK_GIRDERS = 0x01;

			void add16(std::vector<uint8>& data, int value)
			{
				data.push_back((uint8)(value >> 8));
				data.push_back((uint8)value);
			}
		}

		void install()
		{
			std::vector<uint8> pieces;
			for (int row = 0; row < NUM_ROWS; ++row)
			{
				for (const Column& column : COLUMNS)
				{
					pieces.push_back((row == column.mFloorRow) ? column.mFloor : (row > column.mFloorRow || row < column.mCeilingRow) ? CHUNK_GIRDERS :
									 (row == column.mCeilingRow) ? column.mCeiling : CHUNK_AIR);
				}
			}
			std::vector<uint8> objects;
			for (const ObjectEntry& entry : OBJECTS)
			{
				add16(objects, entry.mX);
				add16(objects, entry.mY);
				objects.push_back(entry.mType);
				objects.push_back(entry.mSubtype);
			}
			std::vector<uint8> rings;
			for (const uint16 (&ring)[2] : RINGS)
			{
				add16(rings, ring[0]);
				add16(rings, ring[1]);
			}
			installPieces(pieces, NUM_COLUMNS, objects, rings);
		}

		void installPieces(const std::vector<uint8>& pieces, int columns, std::vector<uint8> objects, const std::vector<uint8>& ringPositions)
		{
			// Layout: sizes of foreground and background, pointers to the rows of both (the layout is at 0x8000 in RAM), then the rows
			std::vector<uint8> layout;
			const int BACKGROUND_COLUMNS = 3;
			const int BACKGROUND_ROWS = 2;
			add16(layout, columns);
			add16(layout, BACKGROUND_COLUMNS);
			add16(layout, NUM_ROWS);
			add16(layout, BACKGROUND_ROWS);
			const int rowsStart = 0x8000 + 8 + NUM_ROWS * 4;
			for (int row = 0; row < NUM_ROWS; ++row)
			{
				add16(layout, rowsStart + row * columns);
				add16(layout, (row < BACKGROUND_ROWS) ? (rowsStart + NUM_ROWS * columns + row * BACKGROUND_COLUMNS) : 0);
			}
			layout.insert(layout.end(), pieces.begin(), pieces.end());
			layout.resize(layout.size() + BACKGROUND_ROWS * BACKGROUND_COLUMNS, CHUNK_AIR);		// A.I.R. draws the background as a picture of its own
			add16(objects, 0xffff);

			std::vector<uint8> rings;
			add16(rings, 0);
			add16(rings, 0);
			rings.insert(rings.end(), ringPositions.begin(), ringPositions.end());
			add16(rings, 0xffff);
			add16(rings, 0xffff);

			RawDataCollection& rawDataCollection = RawDataCollection::instance();
			rawDataCollection.setOverride(rmx::getMurmur2_64(std::string_view("dez1_layout")), layout);
			rawDataCollection.setOverride(rmx::getMurmur2_64(std::string_view("dez1_objects")), objects);
			rawDataCollection.setOverride(rmx::getMurmur2_64(std::string_view("dez1_rings")), rings);
		}

		void remove()
		{
			RawDataCollection::instance().clearOverrides();
		}

		int getWidth()		{ return NUM_COLUMNS * 128; }
		int getGateX()		{ return (NUM_COLUMNS - OPEN_COLUMNS) * 128 + 192; }
	}
}

#endif
