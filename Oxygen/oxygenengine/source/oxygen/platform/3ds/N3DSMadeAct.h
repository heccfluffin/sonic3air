/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts - new acts for the game's own zones, built from the pieces of their real ones (which come from
*	the ROM; there's nothing of them in here but their numbers)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <string>
#include <algorithm>
#include <utility>
#include <vector>


namespace n3ds
{
	namespace madeact
	{
		static const int PIECE = 128;
		static const int BLOCK = 16;
		static const int NUM_ROWS = 32;

		struct Object
		{
			int mX = 0, mY = 0;
			uint8_t mType = 0;			// In the zone's object list
			uint8_t mSubtype = 0;
			bool mFlipped = false;
			bool mIsUpsideDown = false;
		};
		struct Ring
		{
			int mX = 0, mY = 0;
		};
		struct Guest					// A badnik from another zone
		{
			int mX = 0, mY = 0;			// Its feet; for the ones in the air, the ground below
			uint8_t mKind = 0;			// One of Act::mGuestKinds
			int8_t mLayer = -1;			// On the ground, or on one of the routes over it
		};
		// Things from other zones; not the game's own objects either, see "N3DSMadeVisitors"
		enum class VisitorKind : uint8_t { VINE = 0, MUSHROOM, BALLOON, BUMPER, SPIKE_BALL, MINE, FLAME, LOG, MORTAR, BOMBS, LIGHTNING, ARROWS, ICE, FIREBALL, FAN,
			// Those that only live in one of the zones made up for this, see "N3DSMadeLocals"
			NOTES, CYMBAL, METRONOME, DRUMBUG, HORN, SNAIL, KEYS, STAFF, PILE, SAPLING, AURORA, GATHERER, PLOW, CUSHION, AXE, CHEST, CRAB, BAT, WORM, STRIKER, JACK, MOUSE, BAND, _NUM };
		static const int NUM_FOREIGN_KINDS = (int)VisitorKind::FAN + 1;
		inline bool isEnemy(VisitorKind kind)
		{
			return (kind >= VisitorKind::METRONOME && kind <= VisitorKind::HORN) || (kind >= VisitorKind::AURORA && kind <= VisitorKind::PLOW) || (kind >= VisitorKind::CRAB && kind <= VisitorKind::WORM) || kind >= VisitorKind::JACK;
		}
		inline bool canHurt(VisitorKind kind)
		{
			return (kind >= VisitorKind::SPIKE_BALL && kind <= VisitorKind::ARROWS) || kind == VisitorKind::FIREBALL || kind == VisitorKind::AXE || isEnemy(kind);
		}
		struct Visitor
		{
			int mX = 0, mY = 0;			// The ground there
			VisitorKind mKind = VisitorKind::VINE;
			int8_t mLayer = -1;
			uint8_t mUp = 0;			// How high over the ground, for those in the air
			int8_t mSecret = -1;		// The cave that a stone head keeps shut
		};
		struct Decor					// Only in the snow zone, see "N3DSSnowZone"
		{
			int mX = 0, mY = 0;			// The middle of its lower edge
			uint8_t mKind = 0;
			bool mFlipped = false;
		};
		struct RomPatch					// What has to look different in the ROM while the act is there
		{
			uint32_t mAddress = 0;
			std::vector<uint8_t> mData;
		};
		struct Secret					// What looks like a wall there isn't one
		{
			int mFromX = 0, mToX = 0, mFromY = 0, mToY = 0;
			bool mIsCave = false;	// Inside of the ground, and not on the top route
			bool mIsFromLeft = true;	// Of a cave: where the way in is
		};
		struct Behind					// A block that shows behind the foreground's own one
		{
			int16_t mX = 0, mY = 0;		// In blocks
			uint16_t mBlock = 0;
			uint8_t mTop[16] = { 0 };	// How much of it stays empty, for each pixel column
		};
		enum class Weather : uint8_t { NONE = 0, SNOW, LEAVES, PETALS, EMBERS, STARDUST, BUBBLES, CONFETTI, _NUM };

		// Behind it all: the zone's own background, or one from somewhere else, see "N3DSMadeBackdrop"
		enum class Backdrop : uint8_t { OWN = 0, JUNGLE, HALLS, TEMPLE, CITY, NIGHT_SKY, ICEBERGS, CLOUDS, FOREST, SUNSET, _NUM };

		enum class Room : uint8_t
		{
			HILLS = 0, STEPS_UP, STEPS_DOWN, LEAP, BIG_JUMP, LOOP, PLATFORMS, HIGH_ROAD, TOWER, CANYON, SPIKES, BADNIKS, SPEEDWAY, NOOK, TOYS, TREASURE,
			CROSSING, RUBBLE, SLIDE, HAZARDS, WHEEL, STAIRCASE, RAMP, QUICKSAND, SAND_SLIDE,		// Each of these only in some of the zones
			BOWL, ZIGGURAT, TRENCHES, PILLARS, BRIDGE, CASCADE,		// Shapes of the land
			_NUM
		};
		static const int NUM_ROOMS = (int)Room::_NUM;

		// The parts between the star posts, and how the land goes there
		enum class Part : uint8_t { VALLEY = 0, TWINS, RIDGE, MOUNTAIN, DESCENT, CLIMB, BASIN, _NUM };
		static const int NUM_PART_KINDS = (int)Part::_NUM;

		// How to get up to the next route
		enum class Way : uint8_t
		{
			SPRING = 0, STAIRS, SPRING_TOWER, DIAGONAL, WHIRLWIND,
			ELEVATOR, ARMS, BALLOONS, FANS, CANNON, MOVERS, RISERS, PADS, CATAPULT, TRAMPOLINE, STOP, RISING_SAND,		// Each of these only in some of the zones
			_NUM
		};
		static const int NUM_WAYS = (int)Way::_NUM;

		struct Tube						// Through the rock, see "addTube"
		{
			int mFromX = 0;				// Where the rock with the two funnels in it begins and ends
			int mToX = 0;
		};
		struct Whirlwind			// Carries the character up; not one of the game's own objects, see "N3DSMadeZone"
		{
			int mX = 0;
			int mTop = 0;			// The surface next to its upper end
			int mBottom = 0;
		};

		struct Cable				// Only in the snow zone: something to ride on, see "N3DSMadeRides"
		{
			enum class Kind : uint8_t { ZIPLINE = 0, CHAIRS };		// One goes down, the other one up
			struct Post { int mX = 0, mTop = 0, mFoot = 0; };
			Kind mKind = Kind::ZIPLINE;
			int mFromX = 0, mFromY = 0;		// Of the cable itself; it always goes to the right
			int mToX = 0, mToY = 0;
			int mSag = 0;					// How far it hangs down in the middle
			int mStart = 20;				// So far from its start is where the trolley waits
			std::vector<Post> mPosts;		// The first and the last one are where people get on and off

			float getY(float x) const
			{
				// The chairs go straight ahead for a bit at both ends, so there's time to get on and off
				const float level = (mKind == Kind::CHAIRS) ? 72.0f : 0.0f;
				const float share = std::max(0.0f, std::min((x - (float)mFromX - level) / ((float)(mToX - mFromX) - level * 1.5f), 1.0f));
				return (float)mFromY + (float)(mToY - mFromY) * share + (float)mSag * 4.0f * share * (1.0f - share);
			}
		};
		// How far below the cable: the handle to hold on to, how much its chain adds to that while somebody rides, and the seat of a chair
		static const int CABLE_HANDLE = 25, CABLE_CHAIN = 40, CABLE_SEAT = 54;

		struct Lift					// One of the game's objects that starts when stepping on it, but wouldn't stop
		{
			int mX = 0;
			int mTop = 0;			// Of its middle
			int mBottom = 0;
		};

		struct Pool					// Quicksand: the ground there is what's at the bottom of it
		{
			int mFromX = 0, mToX = 0;
			int mSurface = 0;		// Of the ground at both sides
			int mBottom = 0;
		};

		struct Pit					// No ground at all; or there is some, but with a surprise
		{
			int mFromX = 0, mToX = 0;
			int mSurface = 0;
			int mSignX = 0, mSignY = 0;		// Robotnik recommends to jump in...
			enum class Shape : uint8_t { GAP = 0, STEPS, BALLOONS, LEDGE, _NUM, CHASM = _NUM };		// The last one is far too wide to jump: Frostpine's ziplines go across
			Shape mShape = Shape::GAP;		// Steps or balloons to get across, or something to find down there
			bool mIsBottomless = true;
			bool mIsHonest = false;			// ... and sometimes he's even right
		};

		struct Attraction			// Only in Robotnikland, see "N3DSRobotnikland"
		{
			enum class Kind : uint8_t { GATE = 0, WHEEL, STATUE, PARADE };
			Kind mKind = Kind::GATE;
			int mX = 0;				// Its middle, on flat ground
		};

		struct Ramp					// A wall with a round foot: run up there, best with a spin dash
		{
			int mX = 0;
			int mTop = 0;
			int mBottom = 0;
		};

		struct Act
		{
			uint32_t mSeed = 0;
			uint8_t mZone = 0;			// In the game's numbering
			uint8_t mAct = 0;
			std::string mName;
			int mStartX = 0, mStartY = 0;		// Where the character's feet are
			int mGateX = 0, mGateY = 0;			// The goal
			int mColumns = 0;
			int mBottom = 0;			// The camera's lower border
			std::vector<uint16_t> mBlocks;		// The foreground: 16 x 16 pixels each, "mColumns * 8" in a row
			std::vector<int16_t> mGround;		// For each pixel from the left; -1 where there's more than one way (loops)
			// The land over it, for each pixel: its surface and its underside, or -1. The first one is the middle route, the other one the top route
			std::vector<int16_t> mSurface[2];
			std::vector<int16_t> mUnderside[2];
			int mWaysUp[2] = { 0, 0 };			// How many lead there
			int mWayKinds[NUM_WAYS] = {};
			std::vector<Whirlwind> mWhirlwinds;
			std::vector<Lift> mLifts;
			std::vector<Cable> mCables;		// From left to right
			std::vector<Ramp> mRamps;
			std::vector<Pool> mPools;
			std::vector<Pit> mPits;
			std::vector<Attraction> mAttractions;		// From left to right
			int mSlides = 0, mSandfalls = 0;	// Moving sand
			int mTreasures = 0;					// High up, for good jumpers
			std::vector<Object> mObjects;		// Both of them sorted by where they are
			std::vector<Ring> mRings;
			std::vector<Guest> mGuests;
			std::vector<Visitor> mVisitors;
			std::vector<Secret> mSecrets;
			std::vector<Behind> mFronts;		// The blocks in front of the secrets
			std::vector<Behind> mBehind;
			std::vector<Room> mRooms;
			std::vector<Part> mParts;
			int mStartLevel = 1;				// 0 is all the way down, 2 is high up
			// What makes it look and sound different each time
			static const int NUM_GUEST_KINDS = 5;
			uint8_t mGuestKinds[NUM_GUEST_KINDS] = { 0 };		// See N3DSBadniks
			static const int NUM_VISITOR_KINDS = 5;
			VisitorKind mVisitorKinds[NUM_VISITOR_KINDS] = { VisitorKind::VINE, VisitorKind::VINE, VisitorKind::VINE, VisitorKind::VINE, VisitorKind::VINE };
			int mForks = 0;						// Where the ground goes down, but the way on at the same height is there, too
			int mRoads = 0;				// Whole paths up there
			int mStretches = 0;					// Parts of the zone's own act
			int mHue = 0;						// How far its colors are turned, in degrees; 0 for the zone's own ones
			uint8_t mMusic = 0;					// The game's number of a song, or 0 for the act's own
			int8_t mOwnSong = -1;				// One of those made for this port instead, see "AudioOut::setOwnSong"
			Weather mWeather = Weather::NONE;
			Backdrop mBackdrop = Backdrop::OWN;
			int mLoopFrom = 0, mLoopWidth = 0;	// Only in a prison
			int mArenaFrom = 0, mArenaTo = 0;	// Room for a boss, right before the goal; only if it was asked for
			bool mIsDuel = false;
			int mWaterLevel = 0;				// Everything below is under water; 0 if there's none

			// How the game wants it
			std::vector<uint8_t> mLayout;
			std::vector<uint8_t> mPieces;		// New pieces, 128 bytes each...
			std::vector<uint8_t> mPieceNumbers;	// ... and which of the zone's own ones they take the place of (not needed in this act)
			std::vector<std::pair<int16_t, int16_t>> mPieceColumns;		// Where they are, from the first to the last one: in between others with the same number
			static const int PIECES_APART = 16;	// So many columns are between two with the same number at least
			static const int PAINTED_APART = 10;	// The same for painted patterns and blocks: they change halfway, more than a screen away
			int mNumbersUsed = 0;
			std::vector<uint8_t> mBlockData;	// The same for blocks, 8 bytes each
			std::vector<uint16_t> mBlockNumbers;
			std::vector<std::pair<int16_t, int16_t>> mBlockColumns;		// As with the pieces; those without any are always there

			// The snow zone paints everything on its own, see "N3DSSnowZone"
			enum class Snow : uint8_t { NONE = 0, FOREST, CAVE, GARDEN, BOX, COURTYARD, TOWER };		// Two of them are the zone made of music, and the last two are the castle
			Snow mSnow = Snow::NONE;
			std::vector<uint8_t> mTiles;		// Patterns, 32 bytes each...
			std::vector<uint16_t> mTileNumbers;	// ... and where they go
			std::vector<std::pair<int16_t, int16_t>> mTileColumns;
			std::vector<uint16_t> mBlockShapes;	// The number of each new block's shape: one byte for each way through a loop
			std::vector<Tube> mTubes;
			std::vector<RomPatch> mRomPatches;	// Shapes and colors
			std::vector<Decor> mDecors;			// From left to right

			uint32_t mShapeTables[2] = { 0, 0 };	// Where the shapes are in the ROM, if there are any new ones

			inline int getWidth() const  { return mColumns * PIECE; }
			inline bool isValid() const  { return mColumns > 0; }
		};

		// There are more pieces, blocks and patterns in an act than there are numbers for them. For each number, this one tells which of those that have it
		// is the right one around a column: the nearest one. "result" gets their indices
		template<typename NUMBER>
		void getNearest(const std::vector<NUMBER>& numbers, const std::vector<std::pair<int16_t, int16_t>>& columns, int column, std::vector<int>& result)
		{
			std::vector<int> best(0x800, -1), distances(0x800, 0);
			for (size_t k = 0; k < numbers.size(); ++k)
			{
				const int distance = (k >= columns.size()) ? 0 : (column < columns[k].first) ? (columns[k].first - column) : std::max(column - columns[k].second, 0);
				const size_t number = numbers[k];
				if (best[number] >= 0 && distances[number] <= distance)
					continue;
				best[number] = (int)k;
				distances[number] = distance;
			}
			result.clear();
			for (const int index : best)
			{
				if (index >= 0)
					result.push_back(index);
			}
		}

		static const uint8_t AIR_BUBBLES = 0x54;	// One of the game's own objects: where they come out of the ground
		int getNumThemes();
		static const int CARNIVAL_NIGHT = 3;
		static const int DEATH_EGG = 6;
		static const int ROBOTNIKLAND = 7;			// Carnival Night, under new management
		static const uint8_t SNOW_MUSIC = 0x20;		// It gets the number of a song that only the Competition mode has, and that one is replaced while the act is there
		static const int FIRST_LOOSE_SONG = 4;		// Of the ones made for this port: up to there, each belongs to an act of the zones below
		static const int NUM_OWN_SONGS = 14;		// After the loose ones, there's one that's only for the radio, two that belong to the castle, and one for the acts under water
		static const int BIG_ARMS_SONG = 100;		// Not in any act either, but the radio has it
		static const int NUM_LOOSE_SONGS = 6;
		static const int CASTLE_SONG = 11;
		static const int DEEP_SEA_SONG = 13;
		static const int SNOW_ZONE = 8;				// Frostpine: IceCap's hills, but everything on them is new. A forest, then a cave
		static const int TUNE_ZONE = 9;				// Chimewood: the same with Marble Garden's hills. A garden made of instruments, then the inside of a music box
		static const int CASTLE_ZONE = 10;			// Wawario's: once more on Marble Garden's hills. A courtyard by night, then his clock tower, and he's waiting at the top
		static const int FLYING_BATTERY = 11;		// Rooms and corridors instead of hills, see "N3DSMadeRooms"
		// Other places that borrow one of the game's acts, for the notes to friends as well
		static const uint8_t CODE_GOLDEN_VAULT = 0xd0;
		static const uint8_t CODE_ESCAPE_ZONE = 0xd1;
		static const uint8_t CODE_NOWHERE = 0xd2;		// Prisons, see below
		static const uint8_t CODE_TIME_OUT = 0xd3;
		inline bool isMadeActCode(uint8_t code)  { return (code >= 0x80 && code <= 0xc0) || code >= 0xd8; }
		inline bool isCastle(const std::string& name)  { return name == "WAWARIO CASTLE"; }
		inline bool isRobotnikland(const std::string& name)  { return name == "ROBOTNIKLAND"; }
		void getTheme(int index, uint8_t& zone, uint8_t& act);

		// Always the same act for the same seed. Always one that can be finished; not valid only if this isn't the right ROM
		struct Wishes
		{
			uint32_t mNameSeed = 0;		// For acts that belong together: they have the same name then. 0 is the act's own
			bool mHasArena = false;
			bool mIsDuel = false;		// Hardly anything but the arena
		};
		Act build(int theme, uint32_t seed, const uint8_t* rom, size_t romSize, const Wishes& wishes);
		Act build(int theme, uint32_t seed, const uint8_t* rom, size_t romSize);
		std::string makeName(int theme, uint32_t seed);			// Also without a ROM
		// The name in place of an act's number, for the notes to friends: always 0x80 or more, and 0 if it's none of the zone's names.
		// Builds that don't know this only show the zone then.
		uint8_t getNameCode(uint8_t zone, const std::string& name);
		std::string getNameFromCode(uint8_t zone, uint8_t code);		// Like "Mossy Ridge"; empty if there's none

		// Places without a way out, for a prank: the hallway repeats itself, so whoever's in it can be moved by that much at any time
		enum class Prison : uint8_t { HALLWAY = 0, CELL };
		Act buildPrison(Prison prison, int theme, uint32_t seed, const uint8_t* rom, size_t romSize);

		bool isPlayable(const Act& act, std::string* outProblem = nullptr);		// Walks through all of it
	}
}

#endif
