/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Golden Vaults, acts that are made up anew each time
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <string>
#include <vector>


namespace n3ds
{
	namespace goldvault
	{
		// They're built from the pieces of Death Egg 1, 128 x 128 pixels each, room after room
		static const uint16_t ZONE_ACT = 0x0b00;
		static const int PIECE = 128;
		static const int NUM_ROWS = 32;
		static const uint8_t PIECE_AIR = 0x00;
		static const uint8_t PIECE_FILLED = 0x01;
		static const uint8_t PIECE_BALCONY = 0x2d;		// Its lowest 32 pixels

		struct Column
		{
			int8_t mFloorRow = 0;
			uint8_t mFloor = 0;
			int8_t mCeilingRow = -1;	// -1 for none
			uint8_t mCeiling = 0;
			int8_t mMiddleRow = -1;		// A second floor (of PIECE_BALCONY) in between, -1 for none
		};
		struct Object
		{
			int mX = 0, mY = 0;
			uint8_t mType = 0;			// In S&K's object list
			uint8_t mSubtype = 0;
		};
		enum class RingKind : uint8_t { RING, BIG, FRENZY };
		struct Ring
		{
			int mX = 0, mY = 0;
			RingKind mKind = RingKind::RING;
		};

		enum class Room : uint8_t
		{
			HILLS = 0, STAIRS_UP, STAIRS_DOWN, SHAFT, PILLARS, SLIDE, SPIKES, TUNNEL, TREASURE, CANYON, SPRINGS, NOOK, TEETH, ALLEY, BALCONY, ISLANDS,
			_NUM_USUAL,
			// The crazy ones, only now and then
			PICTURE = _NUM_USUAL, GREAT_FALL, MONITOR_BANK, GIANT_RINGS, STAMPEDE, SPEEDWAY, TOWER, WAVES, DOUBLE_DECKER, PYRAMID,
			_NUM
		};
		static const int NUM_USUAL_ROOMS = (int)Room::_NUM_USUAL;
		static const int NUM_ROOMS = (int)Room::_NUM;
		static const int NUM_PICTURES = 9;

		// For a whole vault, most have none
		enum class Twist : uint8_t { NONE = 0, RAINBOW, MOON, STORM };
		static const int NUM_TWISTS = 4;
		static const int NUM_METALS = 4;		// Yellow gold, rose gold, white gold, and emerald

		struct Vault
		{
			std::string mName;
			std::vector<Column> mColumns;
			std::vector<Object> mObjects;
			std::vector<Ring> mRings;			// Sorted by where they are
			std::vector<Room> mRooms;
			std::vector<int> mCrazyX;			// Where the crazy ones start
			Twist mTwist = Twist::NONE;
			int mMetal = 0;
			int mGateX = 0, mGateY = 0;
			inline int getWidth() const  { return (int)mColumns.size() * PIECE; }
		};
		int getFloor(const Column& column, int x);		// "x" from 0 to 128
		int getCeiling(const Column& column);			// Where it ends

		Vault build(uint32_t seed);				// Always one that can be played
		bool isOpen(const Vault& vault, int x, int y, int below = 0);		// "below": how much room there has to be under it
		bool isPlayable(const Vault& vault);	// Walks through all of it
		int getSeconds(const Vault& vault);
		const char* getName(Room room);			// For the crazy ones
		const char* getName(Twist twist);
	}
}

#endif
