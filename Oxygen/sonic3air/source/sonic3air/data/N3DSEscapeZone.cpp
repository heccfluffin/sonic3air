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
#include "sonic3air/data/N3DSTitleCard.h"

#include "oxygen/platform/3ds/N3DSEscapeMaps.h"
#include "oxygen/resources/RawDataCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace escapezone
	{
		namespace
		{
			escapemaps::Map gMap;
			const uint8 CHUNK_AIR = 0x00;
			std::vector<uint16> gPillarTiles;		// Only used by the pillars. The first one has a color that's gone after repainting
			bool gIsInstalled = false;

			void add16(std::vector<uint8>& data, int value)
			{
				data.push_back((uint8)(value >> 8));
				data.push_back((uint8)value);
			}
		}

		void install(int theme, uint32 seed)
		{
			gMap = escapemaps::build(theme, seed);
			std::vector<uint8> objects;
			for (const escapemaps::Object& object : gMap.mObjects)
			{
				add16(objects, object.mX);
				add16(objects, object.mY);
				objects.push_back(object.mType);
				objects.push_back(object.mSubtype);
			}
			std::vector<uint8> rings;
			for (const escapemaps::Ring& ring : gMap.mRings)
			{
				add16(rings, ring.mX);
				add16(rings, ring.mY);
			}
			installPieces(gMap.mPieces, gMap.mColumns, objects, rings);
			titlecard::setName("ESCAPE", (uint8)(ZONE_ACT >> 8));
			RMX_LOG_INFO("Escape Zone: " << gMap.mName << " from " << seed << ", " << gMap.mColumns << " columns, " << gMap.mRooms.size() << " rooms, " << gMap.mObjects.size() << " objects, " << gMap.mRings.size() << " rings, out at " << gMap.mGateX);
		}

		void installPieces(const std::vector<uint8>& pieces, int columns, std::vector<uint8> objects, const std::vector<uint8>& ringPositions)
		{
			// Layout: sizes of foreground and background, pointers to the rows of both (the layout is at 0x8000 in RAM), then the rows
			std::vector<uint8> layout;
			const int BACKGROUND_COLUMNS = escapemaps::BACKGROUND_COLUMNS;
			const int BACKGROUND_ROWS = escapemaps::BACKGROUND_ROWS;
			add16(layout, columns);
			add16(layout, BACKGROUND_COLUMNS);
			add16(layout, NUM_ROWS);
			add16(layout, BACKGROUND_ROWS);
			const int rowsStart = 0x8000 + 8 + NUM_ROWS * 4;

			// If it's too much, rows that are the same share their place
			const bool sharesRows = rowsStart + NUM_ROWS * columns + BACKGROUND_ROWS * BACKGROUND_COLUMNS > 0x8000 + escapemaps::MAX_LAYOUT_SIZE;
			std::vector<int> places;
			std::vector<uint8> rows;
			for (int row = 0; row < NUM_ROWS; ++row)
			{
				const auto start = pieces.begin() + row * columns;
				int place = (int)rows.size();
				for (int other = 0; other < row && sharesRows; ++other)
				{
					if (std::equal(start, start + columns, pieces.begin() + other * columns))
					{
						place = places[(size_t)other];
						break;
					}
				}
				places.push_back(place);
				if (place == (int)rows.size())
					rows.insert(rows.end(), start, start + columns);
			}
			for (int row = 0; row < NUM_ROWS; ++row)
			{
				add16(layout, rowsStart + places[(size_t)row]);
				add16(layout, (row < BACKGROUND_ROWS) ? (rowsStart + (int)rows.size() + row * BACKGROUND_COLUMNS) : 0);
			}
			layout.insert(layout.end(), rows.begin(), rows.end());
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
			gIsInstalled = true;
		}

		void repaintPillars()
		{
			EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
			const auto isUnpainted = [&emulatorInterface](uint16 tile)
			{
				for (int k = 0; k < 16; ++k)
				{
					const uint16 pixels = emulatorInterface.readVRam16((uint16)(tile * 32 + k * 2));
					for (int shift = 0; shift < 16; shift += 4)
					{
						if (((pixels >> shift) & 15) == 9)
							return true;
					}
				}
				return false;
			};
			if (!gPillarTiles.empty() && !isUnpainted(gPillarTiles[0]))
				return;

			// Their blocks are the ones with the second palette line
			static const uint8 PILLARS[] = { 0xbb, 0xd4, 0xd5, 0xdc };
			gPillarTiles.clear();
			for (const uint8 piece : PILLARS)
			{
				for (int k = 0; k < 64; ++k)
				{
					const uint32 block = 0xffff9000 + (emulatorInterface.readMemory16(0xffff0000 + piece * 0x80 + k * 2) & 0x3ff) * 8;
					for (int part = 0; part < 4; ++part)
					{
						const uint16 pattern = emulatorInterface.readMemory16(block + part * 2);
						if ((pattern & 0x6000) != 0x2000)
							continue;
						emulatorInterface.writeMemory16(block + part * 2, pattern & 0x7fff);
						const uint16 tile = pattern & 0x7ff;
						if (std::find(gPillarTiles.begin(), gPillarTiles.end(), tile) == gPillarTiles.end())
							gPillarTiles.push_back(tile);
					}
				}
			}
			const auto first = std::find_if(gPillarTiles.begin(), gPillarTiles.end(), isUnpainted);
			if (first == gPillarTiles.end())
			{
				gPillarTiles.clear();
				return;
			}
			std::swap(*gPillarTiles.begin(), *first);

			// From Red Eye's shades of gray to those of the act
			static const uint8 COLORS[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 14, 10, 11, 12, 13, 14, 14, 15 };
			for (const uint16 tile : gPillarTiles)
			{
				for (int k = 0; k < 16; ++k)
				{
					const uint16 address = (uint16)(tile * 32 + k * 2);
					const uint16 pixels = emulatorInterface.readVRam16(address);
					uint16 result = 0;
					for (int shift = 0; shift < 16; shift += 4)
						result |= (uint16)(COLORS[(pixels >> shift) & 15] << shift);
					if (result != pixels)
						emulatorInterface.writeVRam16(address, result);
				}
			}
			RMX_LOG_INFO("Escape Zone: painted " << gPillarTiles.size() << " tiles of the pillars");
		}

		void remove()
		{
			// Also gets called when anything else starts, and that may just have put its own level there
			if (!gIsInstalled)
				return;
			gIsInstalled = false;
			gPillarTiles.clear();
			RawDataCollection::instance().clearOverrides();
			titlecard::clear();
		}

		int getWidth()			{ return gMap.mColumns * 128; }
		int getGateX()			{ return gMap.mGateX; }
		int getLastStretchX()	{ return gMap.mLastStretchX; }
		int getMeltdownX()		{ return gMap.mMeltdownX; }

		bool isNearSpringOrSpikes(int x, int y)
		{
			return std::any_of(gMap.mObjects.begin(), gMap.mObjects.end(), [&](const escapemaps::Object& object)
			{
				return (object.mType == 0x07 || object.mType == 0x08) && std::abs(object.mX - x) < 105 && std::abs(object.mY - y) < 120;
			});
		}
	}
}

#endif
