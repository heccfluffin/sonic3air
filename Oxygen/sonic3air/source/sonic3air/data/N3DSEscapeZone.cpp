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


namespace n3ds
{
	namespace escapezone
	{
		namespace
		{
			escapemaps::Map gMap;
			const uint8 CHUNK_AIR = 0x00;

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
			titlecard::clear();
		}

		int getWidth()			{ return gMap.mColumns * 128; }
		int getGateX()			{ return gMap.mGateX; }
		int getLastStretchX()	{ return gMap.mLastStretchX; }
	}
}

#endif
