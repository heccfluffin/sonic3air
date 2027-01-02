/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/platform/3ds/N3DSMadeRooms.h"
#include "oxygen/platform/3ds/N3DSSnowZone.h"
#include "oxygen/platform/3ds/N3DSTuneZone.h"
#include "oxygen/platform/3ds/N3DSCastleZone.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>


namespace n3ds
{
	namespace madeact
	{
		namespace
		{
			// Objects that are the same in all zones
			const uint8_t MONITOR = 0x01;
			const uint8_t PATH_SWAPPER = 0x02;
			const uint8_t SPRING = 0x07;
			const uint8_t SPIKES = 0x08;
			const uint8_t STAR_POST = 0x34;
			const uint8_t LAVA_REEF_CHAIN = 0x20, LAVA_REEF_NOZZLE = 0x29;		// Only there
			const uint8_t RED_UP = 0x00, YELLOW_UP = 0x02, RED_SIDE = 0x10, YELLOW_SIDE = 0x12;

			const int STEP = 64;				// Everybody can jump that high
			const int MOST_RAMP = 336;			// A spin dash takes everybody up there
			const int YELLOW_REACH = 176;		// With some to spare
			const int FILL = 0x100;				// In a loop's rows: the usual ground
			const int BLOCKS = PIECE / BLOCK;

			// The ground's pieces, by their numbers in the zone. Heights are those of the ground at the left and right end, from the piece's
			// top; so they always sit where they'd also be in the zone's own acts, and everything fits together.
			struct Slope
			{
				uint8_t mPiece;
				uint8_t mAbove;
				int16_t mFrom;
				int16_t mTo;
			};
			struct Flat
			{
				uint16_t mPiece;
				uint16_t mAbove;
				int16_t mHeight;
				uint8_t mWeight;
			};
			struct Corner				// Where the ground ends and it goes down (or up from the other side)
			{
				uint8_t mPiece;
				uint8_t mAbove;
				int16_t mHeight;
			};
			struct Platform				// Can be jumped through from below
			{
				uint8_t mPiece;
				int8_t mHeight;			// Of its surface
				int8_t mFirstRow;		// Of blocks
				int8_t mLastRow;
			};
			struct LoopObject
			{
				uint8_t mSubtype;
				int16_t mX, mY;
			};
			struct Loop
			{
				int mColumns;
				int mGroundRow;			// Which one of these the way in is in
				int mFrom, mTo;			// From the top of that row
				uint16_t mPieces[3][5];
				LoopObject mSwappers[4];
			};
			struct Badnik
			{
				uint8_t mType;
				uint8_t mSubtype;
				uint8_t mUp;			// From the ground to its middle
				bool mOnGround;
			};
			struct Toy					// Something that belongs to the zone, good to jump on
			{
				uint8_t mType;
				uint8_t mSubtype;
				uint8_t mUp;
				uint8_t mDistance;
			};

			struct Linked				// An object that belongs to one of the pieces, which has its picture
			{
				uint8_t mPiece;
				uint8_t mType;
				uint8_t mSubtype;
				uint8_t mX, mY;
			};

			struct Under				// What the land of the upper routes ends with, below
			{
				uint8_t mPiece;
				uint8_t mRows;			// Only these of its blocks
				uint8_t mSupport;		// Pillars from there to the ground (in the back), or 0
				uint8_t mWeight;
				int8_t mShift;			// Of the pillars, in blocks
				uint8_t mLeftEnd;		// The pieces that belong to the ends; or 0, then it's cut off there
				uint8_t mRightEnd;
			};
			struct Strip				// Something in the back that needs at least three pieces of flat ground
			{
				uint8_t mLeft, mMiddle, mRight;
				int16_t mHeight;		// Of the ground
			};

			struct Gadget				// The zone's own machines and such, see the rooms
			{
				Room mRoom;
				uint8_t mType;
				uint8_t mSubtype;
				uint8_t mUp;			// From where the character's feet are to its middle; the other way round for CROSSING
				uint8_t mSize;			// Half of its width, with what it needs to move
			};
			struct Style				// How the zone is built
			{
				std::vector<Room> mRooms;	// The deck
				int mRelief;				// In pieces: how much the bottom route goes up and down
				int mShortest, mLongest;	// The upper routes' islands
				int mFlat;					// All of these are chances in percent: flat ground on the islands...
				int mThick;					// ... a row more below them
				int mSupport;
				int mSlide;					// ... a long slope instead of a cliff on the way down
				int mNear, mFar;			// How far it is from one island to the next, in pieces
				int mAccent;				// ... something else in the ground
				std::vector<uint8_t> mAccents;
			};

			// What makes the pieces of a zone fit together
			struct Kit
			{
				std::vector<Corner> mRightFeet;		// Where the lower ground begins, to the right of a wall: both in one piece
				std::vector<Corner> mLeftFeet;
				std::vector<Slope> mSteps;			// Like the slopes, but to jump on
				uint8_t mLeftEnd, mRightEnd;		// Of the platforms; the same one twice: it's mirrored for the left side
				bool mAreHalves;					// These ends begin and end in the middle of their pieces
				bool mHasShelves;					// The things over a pit grow out of the walls here
				std::vector<Corner> mRamps;			// Like the left feet, but round: that's how to run up a wall
			};

			struct Theme
			{
				uint8_t mZone, mAct;
				int mHighestRow, mLowestRow;		// For the ground
				std::vector<Flat> mFlats;
				std::vector<Slope> mSlopes;
				std::vector<uint8_t> mFill;
				int mWallpaper;						// Behind everything, or -1
				std::vector<Corner> mRightCorners;	// It goes down to the right of them
				uint8_t mRightWall;
				std::vector<Corner> mLeftCorners;
				uint8_t mLeftWall;
				int mCornerWidth;					// In blocks
				int mRightWidth, mLeftWidth;		// The same for the walls
				std::vector<Platform> mPlatforms;
				std::vector<Loop> mLoops;
				std::vector<Badnik> mBadniks;
				std::vector<Toy> mToys;
				std::vector<Linked> mLinked;
				bool mHasSpikes;
				int mSpikesUp;
				const char* mNames[16];				// Eight first words, eight second ones: with letters of the game's title cards only (not J, Q and X)
				std::vector<Under> mUnders;
				std::vector<Strip> mStrips;
				std::vector<Gadget> mGadgets;
				Style mStyle;
			};

			// What breaks in the zones' own acts. All of the walls are 32 pixels wide and 64 high, and need a character that rolls into them.
			// The platforms fall apart a moment after somebody has landed on them, with their surface 16 pixels above the position
			struct Breakable
			{
				int8_t mWall;						// -1 if there are none
				int8_t mFalling;
				uint8_t mHalfWidth;
			};
			const Breakable BREAKABLES[] =
			{
				{ 0x00, -1, 0 }, { 0x04, 0x02, 32 }, { -1, -1, 0 }, { 0x02, -1, 0 }, { 0x00, 0x02, 64 },
				{ 0x00, 0x00, 32 }, { -1, -1, 0 }, { 0x02, -1, 0 }, { -1, -1, 0 }, { -1, -1, 0 }, { -1, -1, 0 }, { -1, -1, 0 }
			};

			// Robotnik's own park. Everything is borrowed from Carnival Night, but he put his name on it
			const uint8_t BALLOON_PARK = 0x21;			// The song of the Competition mode's stage
			const uint8_t PARK_CODE = 0xc0;

			// The snow zone only has five first words
			const uint8_t SNOW_CODE = 0xd8;
			const int NUM_SNOW_NAMES = 40;
			const int ICE_CAP = 2;
			const int MARBLE_GARDEN = 4;			// The zone made of music does it the same way

			std::vector<Theme> addRobotnikland(std::vector<Theme> themes)
			{
				themes.push_back(themes[CARNIVAL_NIGHT]);
				themes.push_back(themes[ICE_CAP]);
				static const char* const NAMES[16] = { "SNOWBOUND", "WINTER", "SILENT", "MOONLIT", "EVERGREEN", "SNOWBOUND", "WINTER", "MOONLIT", "PINES", "FOREST", "HOLLOW", "WOODS", "TRAIL", "GROVE", "VALLEY", "LODGE" };
				std::copy(std::begin(NAMES), std::end(NAMES), std::begin(themes.back().mNames));
				themes.push_back(themes[MARBLE_GARDEN]);
				static const char* const TUNE_NAMES[16] = { "SINGING", "CHIMING", "HUMMING", "GOLDEN", "MELODIC", "SINGING", "CHIMING", "GOLDEN", "GARDEN", "ORCHARD", "BELLS", "KEYS", "HORNS", "STRINGS", "WALTZ", "CHORDS" };
				std::copy(std::begin(TUNE_NAMES), std::end(TUNE_NAMES), std::begin(themes.back().mNames));
				themes.push_back(themes[MARBLE_GARDEN]);			// The castle only has got one name, see below
				themes.push_back(themes[DEATH_EGG]);				// Only for what has to be in there: it's built in a different way, see "N3DSMadeRooms"
				themes.back().mZone = 4;
				themes.back().mAct = 0;
				themes.back().mFlats.clear();
				themes.back().mSlopes.clear();
				themes.back().mLinked.clear();
				static const char* const SHIP_NAMES[16] = { "IRON", "STEAM", "ENGINE", "RIVET", "TURBINE", "PISTON", "ROARING", "MIDNIGHT", "BATTERY", "HANGAR", "DECK", "AIRSHIP", "BOILER", "GANGWAY", "FLEET", "ARMADA" };
				std::copy(std::begin(SHIP_NAMES), std::end(SHIP_NAMES), std::begin(themes.back().mNames));
				return themes;
			}

			const std::vector<Theme>& getThemes()
			{
				static const std::vector<Theme> THEMES = addRobotnikland(
				{
					// Mushroom Hill
					{
						7, 0, 9, 17,
						{ { 0x23, 0, 64, 3 }, { 0x46, 0, 64, 2 }, { 0x45, 0, 64, 1 }, { 0x55, 0x1e, 0, 4 }, { 0x55, 0xb2, 0, 2 } },
						{ { 0xe1, 0, 0, 32 }, { 0x1a, 0, 32, 64 }, { 0x59, 0, 0, 64 }, { 0x11, 0, 64, 128 }, { 0x54, 0, 0, 128 }, { 0x9c, 0, 64, 32 }, { 0x50, 0, 32, 0 }, { 0x9d, 0xb1, 32, 0 }, { 0xa2, 0, 64, 0 }, { 0x0a, 0, 128, 64 } },
						{ 0x2b, 0x2c, 0x2f, 0x30 }, -1,
						{ { 0x18, 0xb9, 0 } }, 0x06,
						{ { 0x1b, 0x32, 0 }, { 0x49, 0, 64 } }, 0x05, 8, 4, 4,
						{ { 0x7d, 80, 3, 7 } },
						{ { 4, 1, 64, 192, { { 0, 0x67, 0x5c, 0 }, { 0x75, 0xfa, 0xfb, 0 }, { FILL, FILL, 0xfc, 0xfd } }, { { 0x90, 256, -64 }, { 0x0d, 352, -128 }, { 0x12, 408, 8 }, { 0x10, 408, 168 } } } },
						{ { 0x8c, 0, 4, true }, { 0x8d, 0, 8, true }, { 0x8e, 0, 64, false }, { 0x8f, 0, 90, false } },
						{},
						{ { 0x46, 0x23, 0, 80, 48 }, { 0x1a, 0x23, 0, 80, 32 }, { 0x9c, 0x23, 0, 48, 32 }, { 0x11, 0x23, 0, 80, 80 }, { 0x0a, 0x23, 0, 48, 80 }, { 0x45, 0x23, 0x81, 48, 32 }, { 0xb2, 0x23, 0x81, 80, 64 } },		// Bouncy mushrooms
						true, 16,
						{ "MOSSY", "MUSHROOM", "WINDY", "SPORE", "TANGLED", "OVERGROWN", "LEAFY", "DAPPLED", "RIDGE", "MEADOW", "HOLLOW", "TRAIL", "GROVE", "CANOPY", "THICKET", "GLADE" },
						{ { 0x03, 8, 0, 3, 0, 0x07, 0x08 }, { 0x15, 8, 0xbb, 2, 0, 0, 0 } }, {},
						{ { Room::CROSSING, 0x11, 0x01, 16, 32 } },
						{ { Room::RAMP, Room::RAMP, Room::HILLS, Room::HILLS, Room::LOOP, Room::LOOP, Room::CROSSING, Room::CROSSING, Room::STEPS_UP, Room::STEPS_DOWN, Room::PLATFORMS, Room::HIGH_ROAD, Room::BADNIKS, Room::NOOK, Room::LEAP, Room::SPIKES, Room::TREASURE }, 2, 3, 7, 45, 25, 60, 20, 1, 2, 45,
						  { 0x21, 0x26, 0x4d, 0x6a, 0x82, 0x04, 0x2a, 0x80, 0xab, 0x71, 0xb5, 0x33, 0x65, 0x6b, 0xc3, 0xc4, 0xe6, 0xe3, 0x6e, 0xd4, 0xd5, 0xd6 } }
					},
					// Sandopolis
					{
						8, 0, 9, 17,
						{ { 0x01, 0, 64, 4 }, { 0x0d, 0, 32, 3 }, { 0x0c, 0, 96, 3 } },
						{ { 0x3c, 0, 0, 32 }, { 0x04, 0, 32, 64 }, { 0x06, 0, 32, 96 }, { 0x02, 0, 64, 96 }, { 0x37, 0, 64, 128 }, { 0x52, 0, 96, 128 },
						  { 0x48, 0, 128, 96 }, { 0x07, 0, 96, 64 }, { 0x36, 0, 96, 64 }, { 0x03, 0, 96, 32 }, { 0x05, 0, 64, 32 }, { 0x3d, 0, 32, 0 }, { 0xbe, 0, 64, 0 } },
						{ 0x12 }, -1,
						{ { 0x21, 0, 64 } }, 0x29,
						{ { 0xbd, 0, 96 }, { 0x20, 0, 64 } }, 0x28, 6, 4, 4,
						{ { 0x81, 32, 2, 5 } },
						{},
						{ { 0x94, 0x20, 12, true }, { 0x94, 0x40, 12, true } },
						{}, {},
						true, 12,
						{ "SUNKEN", "GOLDEN", "SCORCHED", "BLAZING", "BURNING", "ENDLESS", "CURSED", "LOST", "DUNES", "TEMPLE", "RUINS", "MIRAGE", "TOMB", "SANDS", "PYRAMID", "OASIS" },
						{ { 0x1a, 8, 0, 3, 0, 0x30, 0x31 }, { 0x62, 8, 0x54, 2, 0, 0, 0 } }, {},
						{ { Room::RUBBLE, 0x44, 0x00, 16, 24 } },
						{ { Room::RAMP, Room::RAMP, Room::SAND_SLIDE, Room::QUICKSAND, Room::QUICKSAND, Room::SLIDE, Room::RUBBLE, Room::HILLS, Room::TOWER, Room::NOOK, Room::STEPS_UP, Room::STEPS_DOWN, Room::SPEEDWAY, Room::SPIKES, Room::CANYON, Room::BADNIKS, Room::TREASURE }, 2, 5, 11, 70, 0, 95, 70, 2, 3, 30,
						  { 0x97, 0x50, 0x5a, 0x3f, 0x4a, 0x9b, 0x9d, 0xa7, 0xaf } }
					},
					// IceCap, out in the snow
					{
						5, 1, 5, 12,
						{ { 0x1f, 0, 64, 4 }, { 0xa8, 0, 64, 1 }, { 0x04, 0, 0, 3 }, { 0x11, 0xad, 0, 1 }, { 0x11, 0x12, 0, 1 } },
						{ { 0x1a, 0, 0, 32 }, { 0x2c, 0, 0, 64 }, { 0x1b, 0, 32, 64 }, { 0x63, 0, 32, 96 }, { 0x1c, 0, 64, 96 }, { 0x72, 0, 64, 96 }, { 0x2d, 0, 64, 128 }, { 0x1d, 0, 96, 128 },
						  { 0x16, 0, 128, 96 }, { 0x17, 0, 96, 64 }, { 0x18, 0, 64, 32 }, { 0x19, 0, 32, 0 } },
						{ 0x01 }, -1,
						{ { 0x05, 0, 0 }, { 0x0d, 0, 64 } }, 0x42,
						{ { 0x03, 0, 0 } }, 0x43, 8, 8, 8,
						{ { 0x87, 64, 3, 7 }, { 0x88, 64, 3, 7 } },
						{ { 5, 1, 32, 192, { { 0, 0x94, 0x26, 0x27, 0x95 }, { 0x98, 0x1c, 0x92, 0x93, 0 }, { FILL, FILL, 0x91, 0x37, 0x98 } }, { { 0x12, 32, -80 }, { 0x91, 384, 0 }, { 0x12, 536, 48 }, { 0, 0, 0 } } } },
						{ { 0xad, 0x20, 16, true }, { 0xad, 0x10, 16, true }, { 0xae, 0, 64, false } },
						{}, {},
						false, 0,
						{ "FROZEN", "CRYSTAL", "SNOWY", "NORTHERN", "DIAMOND", "SILVER", "CHILLY", "AURORA", "PEAK", "GLACIER", "SLOPES", "CAVERN", "SUMMIT", "TUNDRA", "AVALANCHE", "ICEFALL" },
						{ { 0x22, 8, 0, 1, 0, 0x22, 0x22 } }, {},
						{ { Room::RUBBLE, 0xb6, 0x00, 15, 24 } },
						{ { Room::SLIDE, Room::SLIDE, Room::LOOP, Room::LOOP, Room::RUBBLE, Room::RUBBLE, Room::HILLS, Room::PLATFORMS, Room::HIGH_ROAD, Room::BIG_JUMP, Room::CANYON, Room::SPEEDWAY, Room::BADNIKS, Room::TREASURE }, 2, 4, 9, 30, 15, 0, 85, 2, 3, 20,
						  { 0x1e, 0x25, 0x35, 0x14, 0x15, 0x7f, 0x91, 0x70, 0x71, 0x45 } }
					},
					// Carnival Night
					{
						3, 0, 7, 14,
						{ { 0x02, 0, 64, 5 }, { 0x9f, 0, 64, 2 }, { 0x97, 0, 64, 2 }, { 0x05, 0, 96, 2 }, { 0xb3, 0, 96, 2 } },
						{ { 0x03, 0, 64, 96 }, { 0x08, 0, 64, 128 }, { 0x11, 0, 0, 64 }, { 0x2f, 0, 0, 128 }, { 0x04, 0, 96, 64 }, { 0x1f, 0, 128, 64 }, { 0x26, 0, 64, 0 }, { 0x2e, 0, 128, 0 } },
						{ 0x01 }, -1,
						{ { 0x0b, 0, 64 }, { 0x3e, 0, 96 } }, 0x13,
						{ { 0x0a, 0, 64 }, { 0x3d, 0, 96 } }, 0x12, 4, 4, 4,
						{ { 0xaa, 64, 1, 7 }, { 0xa9, 64, 4, 7 }, { 0xab, 64, 4, 7 } },
						{},
						{ { 0xa3, 0, 16, true }, { 0xa5, 0, 86, false } },
						{ { 0x41, 0x01, 64, 64 }, { 0x41, 0x02, 64, 64 }, { 0x41, 0x04, 64, 64 } },		// Balloons
						{},
						true, 16,
						{ "MIDNIGHT", "NEON", "DIZZY", "LUCKY", "BOUNCY", "SPINNING", "CANDY", "SHOWTIME", "PARADE", "FUNFAIR", "ARCADE", "CIRCUS", "CASCADE", "GALA", "FIESTA", "MIDWAY" },
						{ { 0x32, 8, 0, 2, 0, 0x31, 0x38 } }, { { 0xf9, 0xfa, 0xfb, 64 } },
						{ { Room::CROSSING, 0x43, 0x00, 17, 48 }, { Room::HAZARDS, 0x4a, 0x00, 88, 24 }, { Room::WHEEL, 0x4a, 0x80, 160, 80 } },
						{ { Room::RAMP, Room::RAMP, Room::TOYS, Room::TOYS, Room::HAZARDS, Room::HAZARDS, Room::WHEEL, Room::HILLS, Room::HILLS, Room::CROSSING, Room::BIG_JUMP, Room::HIGH_ROAD, Room::TOWER, Room::STEPS_UP, Room::STEPS_DOWN, Room::SPIKES, Room::SPEEDWAY, Room::TREASURE }, 2, 3, 6, 40, 20, 0, 20, 1, 2, 35,
						  { 0x10, 0x27, 0x16, 0x3f, 0x48, 0x3c, 0xb5 } }
					},
					// Marble Garden
					{
						2, 1, 9, 17,
						{ { 0x9a, 0, 16, 3 }, { 0x03, 0, 48, 3 }, { 0x01, 0, 80, 4 }, { 0xc6, 0, 80, 1 }, { 0x02, 0xc2, 16, 1 }, { 0x02, 0xfc, 16, 1 }, { 0x04, 0, 112, 3 } },
						{ { 0x13, 0, 16, 48 }, { 0x0d, 0, 16, 80 }, { 0x14, 0, 48, 80 }, { 0x15, 0, 80, 112 }, { 0x12, 0x16, -16, 16 }, { 0x26, 0x22, 16, -16 }, { 0x23, 0, 112, 80 }, { 0x24, 0, 80, 48 }, { 0x25, 0, 48, 16 }, { 0x1d, 0, 80, 16 } },
						{ 0x10 }, -1,
						{ { 0x34, 0, 16 }, { 0x07, 0, 80 }, { 0x2a, 0, 112 } }, 0xd6,
						{ { 0x33, 0, 16 }, { 0x06, 0, 80 }, { 0x29, 0, 112 } }, 0x28, 5, 4, 4,
						{ { 0x05, 16, 0, 3 } },
						{},
						{ { 0x9b, 0, 82, false }, { 0x9c, 0, 11, true }, { 0x9d, 0, 24, true } },
						{}, {},
						true, 20,
						{ "MARBLE", "ANCIENT", "SKYWARD", "FORGOTTEN", "HANGING", "IVORY", "MOSAIC", "SACRED", "GARDENS", "TERRACE", "COLUMNS", "HEIGHTS", "PALACE", "COURTYARD", "SHRINE", "STEPS" },
						{ { 0x3f, 4, 0, 3, 0, 0x43, 0x38 }, { 0x3f, 4, 0xd6, 1, 2, 0x43, 0x38 } }, {},
						{ { Room::CROSSING, 0x51, 0x03, 32, 32 }, { Room::CROSSING, 0x51, 0x00, 32, 32 }, { Room::HAZARDS, 0x58, 0x00, 24, 100 }, { Room::WHEEL, 0x53, 0x80, 144, 90 } },
						{ { Room::RAMP, Room::RAMP, Room::CROSSING, Room::CROSSING, Room::WHEEL, Room::WHEEL, Room::HAZARDS, Room::STEPS_UP, Room::STEPS_UP, Room::STEPS_DOWN, Room::PLATFORMS, Room::NOOK, Room::HILLS, Room::TOWER, Room::LEAP, Room::BADNIKS, Room::SPIKES, Room::TREASURE }, 2, 3, 5, 55, 0, 75, 15, 2, 2, 45,
						  { 0xc3, 0xc0, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf, 0x61, 0x63, 0x64, 0x65, 0x67, 0x68, 0x79, 0x91, 0x93, 0xb6 } }
					},
					// Lava Reef, where the crystals are
					{
						9, 1, 7, 15,
						{ { 0x11, 0, 64, 4 }, { 0xd4, 0, 64, 2 }, { 0x23, 0, 64, 2 }, { 0x14, 0xd3, 0, 4 } },
						{ { 0x37, 0, 0, 32 }, { 0x38, 0, 32, 64 }, { 0x35, 0, 64, 96 }, { 0x36, 0, 96, 128 }, { 0x5c, 0, 128, 96 }, { 0x5d, 0, 96, 64 }, { 0x83, 0, 96, 64 }, { 0x48, 0, 64, 32 }, { 0x49, 0, 32, 0 } },
						{ 0x0a }, 0x0c,
						{ { 0xbd, 0, 0 } }, 0x22,
						{ { 0xa0, 0, 0 } }, 0x24, 4, 4, 4,
						{ { 0xb7, 64, 2, 6 }, { 0xa6, 64, 2, 7 } },
						{},
						{ { 0x9a, 0, 11, true }, { 0x9b, 0, 40, true } },
						{}, {},
						true, 14,
						{ "CRYSTAL", "BURIED", "SHINING", "COBALT", "GLOWING", "SAPPHIRE", "HOLLOW", "DEEP", "MINE", "GROTTO", "DEPTHS", "GEODE", "CHASM", "VAULT", "TUNNELS", "CORE" },
						{ { 0x1b, 5, 0, 2, 0, 0x2c, 0x2a }, { 0x6b, 4, 0, 1, 0, 0x2c, 0x2a } }, {},
						{ { Room::CROSSING, 0x2d, 0x04, 32, 32 }, { Room::CROSSING, 0x2d, 0x14, 32, 32 }, { Room::RUBBLE, 0x05, 0xf4, 32, 32 }, { Room::HAZARDS, 0x2b, 0x00, 16, 44 } },
						{ { Room::CROSSING, Room::CROSSING, Room::RUBBLE, Room::HAZARDS, Room::HAZARDS, Room::SPIKES, Room::NOOK, Room::NOOK, Room::HILLS, Room::STEPS_UP, Room::STEPS_DOWN, Room::PLATFORMS, Room::CANYON, Room::BADNIKS, Room::TREASURE }, 1, 6, 12, 72, 85, 0, 30, 1, 1, 30,
						  { 0x09, 0x43, 0x54, 0xb1, 0xaf, 0xaa, 0xb2, 0xcc, 0x40 } }
					},
					// Death Egg
					{
						11, 0, 11, 19,
						{ { 0x04, 0, 0, 2 }, { 0x2e, 0, 32, 2 }, { 0x02, 0, 64, 4 }, { 0x2d, 0, 96, 2 } },
						{ { 0x1a, 0, 0, 32 }, { 0x1b, 0, 32, 64 }, { 0x1c, 0, 64, 96 }, { 0x1d, 0, 96, 128 }, { 0x22, 0, 128, 96 }, { 0x23, 0, 96, 64 }, { 0x24, 0, 64, 32 }, { 0x2f, 0, 32, 0 } },
						{ 0x01 }, -1,
						{ { 0x0b, 0, 64 } }, 0x09,
						{ { 0x0a, 0, 64 } }, 0x08, 4, 4, 4,
						{ { 0x2d, 96, 6, 7 } },
						{},
						{ { 0xa4, 0x20, 44, true }, { 0xa5, 0, 84, false } },
						{}, {},
						true, 14,
						{ "ORBITAL", "IRON", "SILENT", "EGG", "COSMIC", "LUNAR", "TITANIUM", "STELLAR", "STATION", "DECK", "REACTOR", "HANGAR", "ENGINE", "ARSENAL", "BRIDGE", "ORBIT" },
						{ { 0x03, 8, 0, 3, 0, 0x0e, 0x0f }, { 0x05, 8, 0, 2, 0, 0x14, 0x15 }, { 0x93, 8, 0x90, 1, 0, 0x0e, 0x0f } }, {},
						{ { Room::CROSSING, 0x55, 0x07, 8, 64 }, { Room::CROSSING, 0x55, 0x87, 8, 64 }, { Room::STAIRCASE, 0x4f, 0x04, 16, 64 } },
						{ { Room::RAMP, Room::RAMP, Room::STAIRCASE, Room::STAIRCASE, Room::CROSSING, Room::CROSSING, Room::STEPS_UP, Room::STEPS_DOWN, Room::SPIKES, Room::SPIKES, Room::HIGH_ROAD, Room::SPEEDWAY, Room::TOWER, Room::CANYON, Room::BADNIKS, Room::TREASURE }, 1, 4, 10, 92, 35, 45, 0, 2, 2, 40,
						  { 0x39, 0x1e, 0x1f, 0x27, 0x38, 0x3a, 0x25, 0x3b, 0x3c } }
					}
				});
				return THEMES;
			}

			// In the same order
			// Stretches of the zones' own acts that can be put anywhere: hills, steps, ruins and all, with what's standing around there. Only where
			// they are; the pieces come out of the ROM
			struct Stretch
			{
				uint8_t mColumn, mRow, mCount;		// In pieces
				uint8_t mHeight;					// Of the ground at its left end, from the top of that row
				int16_t mRise;						// How much lower the other end is
				uint8_t mAboves;					// One bit for each piece: does the one above it belong to it, too?
				int8_t mRows[8];
			};
			inline bool isPark(const Theme& theme)  { return &theme == &getThemes()[ROBOTNIKLAND]; }
			inline bool isSnow(const Theme& theme)  { return &theme == &getThemes()[SNOW_ZONE]; }
			inline bool isTune(const Theme& theme)  { return &theme == &getThemes()[TUNE_ZONE]; }
			inline bool isCastle(const Theme& theme)  { return &theme == &getThemes()[CASTLE_ZONE]; }
			inline bool isShip(const Theme& theme)  { return &theme == &getThemes()[FLYING_BATTERY]; }
			inline int getLocals(const Theme& theme)  { return isTune(theme) ? 0 : isSnow(theme) ? 1 : isCastle(theme) ? 2 : isPark(theme) ? 3 : -1; }
			inline bool isPainted(const Theme& theme)  { return isSnow(theme) || isTune(theme) || isCastle(theme); }
			inline size_t getHome(const Theme& theme)  { return isPark(theme) ? (size_t)CARNIVAL_NIGHT : isSnow(theme) ? (size_t)ICE_CAP : (isTune(theme) || isCastle(theme)) ? (size_t)MARBLE_GARDEN : (size_t)(&theme - getThemes().data()); }		// Whose pieces it's made of

			const std::vector<Stretch>& getStretches(const Theme& theme)
			{
				static const std::vector<Stretch> STRETCHES[] =
				{
					{	// Mushroom Hill
						{ 0, 19, 7, 0, 128, 0x7f, { 0, 0, 0, 0, 0, 1, 1 } }, { 25, 14, 8, 0, 64, 0xff, { 0, 0, 0, 0, 1, 1, 1, 1 } }, { 14, 12, 6, 64, 0, 0x3f, { 0, 0, 0, 0, 0, 1 } },
						{ 35, 20, 6, 0, 0, 0x3b, { 0, 0, 0, 0, 0, 0 } }, { 11, 20, 6, 0, 0, 0x3d, { 0, 0, 0, 0, 0, 0 } }, { 35, 6, 4, 64, 64, 0x0f, { 1, 1, 1, 1 } },
						{ 132, 15, 8, 64, 0, 0xff, { 0, 0, 0, 0, 0, 0, 0, 0 } }, { 53, 11, 5, 0, 64, 0x1f, { 0, 1, 1, 1, 1 } }, { 47, 15, 3, 64, -64, 0x03, { 0, 0, 0 } },
						{ 22, 8, 3, 64, 0, 0x07, { 0, 0, 0 } }, { 2, 11, 3, 0, 0, 0x07, { 0, 0, 0 } }
					},
					{	// Sandopolis
						{ 42, 6, 4, 64, 128, 0x0f, { 0, 1, 1, 1 } }, { 83, 22, 4, 32, -192, 0x0f, { 0, 0, -1, -1 } }, { 6, 17, 5, 64, 128, 0x1f, { 0, 0, 1, 1, 1 } },
						{ 74, 13, 3, 96, 96, 0x07, { 1, 1, 1 } }, { 117, 9, 4, 64, 0, 0x0f, { 0, 1, 1, 0 } }, { 90, 7, 4, 64, 0, 0x0f, { 0, 0, 0, 0 } },
						{ 44, 13, 3, 96, 64, 0x07, { 1, 1, 1 } }, { 1, 13, 3, 32, 32, 0x07, { 0, 0, 0 } }
					},
					{	// IceCap
						{ 16, 7, 8, 0, 256, 0xff, { 0, 0, 0, 1, 1, 2, 2, 2 } }, { 8, 17, 8, 64, 192, 0xfd, { 0, 0, 1, 1, 1, 2, 2, 2 } }, { 3, 8, 8, 0, 96, 0xe0, { 0, 0, 0, 0, 0, 0, 0, 0 } },
						{ 126, 14, 8, 64, -96, 0x81, { 0, 0, 0, 0, 0, 0, 0, -1 } }, { 34, 4, 5, 0, -32, 0x0f, { 0, -1, -1, -1, -1 } }, { 102, 19, 4, 0, 0, 0x0f, { 0, 0, 0, 0 } },
						{ 83, 8, 7, 96, 0, 0x3f, { 0, 1, 1, 1, 1, 0, 0 } }, { 74, 4, 5, 0, -32, 0x07, { 0, 0, 0, -1, -1 } }, { 104, 8, 4, 96, 32, 0x0e, { 0, 1, 1, 1 } },
						{ 84, 21, 6, 0, 64, 0x3e, { 0, 0, 0, 0, 0, 0 } }, { 21, 9, 4, 0, 0, 0x0f, { 0, 0, 0, 0 } }, { 135, 13, 7, 64, 32, 0x7f, { 0, 0, 0, 0, 0, 0, 0 } },
						{ 66, 18, 3, 0, 0, 0x05, { 0, 0, 0 } }, { 42, 12, 3, 64, -64, 0x07, { 0, 0, 0 } }, { 123, 14, 4, 0, 0, 0x0e, { 0, 0, 0, 0 } },
						{ 63, 10, 3, 0, 0, 0x04, { 0, 0, 0 } }, { 36, 12, 3, 0, -32, 0x01, { 0, -1, -1 } }
					},
					{	// Carnival Night
						{ 79, 21, 4, 64, -128, 0x0a, { 0, 0, -1, -1 } }, { 39, 21, 8, 64, 0, 0x81, { 0, 0, 0, 0, 0, 0, 0, 0 } }, { 0, 13, 5, 96, -32, 0x1f, { 0, 0, 0, 0, 0 } },
						{ 66, 14, 4, 96, 0, 0x0f, { 1, 1, 1, 1 } }
					},
					{	// Marble Garden
						{ 30, 7, 5, 48, 160, 0x1f, { 0, 0, 1, 1, 1 } }, { 68, 17, 4, 80, 128, 0x0f, { 1, 1, 1, 1 } }, { 59, 6, 4, 80, 128, 0x0f, { 1, 1, 1, 1 } },
						{ 26, 15, 4, 80, 160, 0x0f, { 1, 1, 1, 1 } }, { 15, 16, 3, 16, 128, 0x07, { 0, 0, 1 } }, { 104, 11, 3, 80, -64, 0x07, { 0, 0, 0 } },
						{ 65, 15, 3, 16, 0, 0x07, { 0, 0, 0 } }, { 51, 6, 3, 48, -96, 0x07, { 0, 0, 0 } }
					},
					{	// Lava Reef
						{ 29, 14, 4, 0, 128, 0x0f, { 0, 0, 0, 1 } }, { 58, 14, 4, 64, -128, 0x0f, { 0, 0, 0, 0 } }, { 65, 17, 4, 64, -64, 0x0d, { 0, 0, 0, 0 } },
						{ 51, 14, 4, 64, 0, 0x0b, { 1, 1, 1, 1 } }, { 91, 10, 3, 0, 64, 0x07, { 0, 0, 0 } }, { 76, 10, 3, 0, -64, 0x07, { 0, 0, 0 } }
					},
					{	// Death Egg
						{ 89, 8, 5, 64, -64, 0x1f, { 0, 0, 0, 0, 0 } }, { 13, 18, 3, 0, 64, 0x07, { 0, 0, 0 } }, { 57, 9, 3, 64, 64, 0x07, { 0, 1, 1 } },
						{ 84, 14, 3, 0, 64, 0x07, { 0, 0, 0 } }
					}
				};
				return STRETCHES[getHome(theme)];
			}

			const Kit& getKit(const Theme& theme)
			{
				static const std::vector<Kit> KITS =
				{
					{ {}, {}, { { 0x17, 0, 32, 0 }, { 0xa8, 0, 32, 0 }, { 0x6d, 0, 0, 32 }, { 0x31, 0, 0, 32 }, { 0x8a, 0, 0, 32 }, { 0x6f, 0, 32, 64 }, { 0x2d, 0, 64, 0 } }, 0x87, 0x87, true, true, { { 0x02, 0, 64 } } },
					{ {}, {}, { { 0xb2, 0, 64, 96 } }, 0, 0, false, false, { { 0x0b, 0, 64 } } },
					{ {}, {}, {}, 0x87, 0x88, false, false, {} },
					{ { { 0x0c, 0, 64 } }, { { 0x49, 0, 64 } }, { { 0x0d, 0, 64, 96 }, { 0x4e, 0, 96, 64 } }, 0xa9, 0xab, false, false, { { 0x28, 0, 64 } } },
					{ { { 0x2c, 0, 16 }, { 0x37, 0, 80 } }, { { 0x2b, 0, 16 }, { 0x3c, 0, 80 } }, { { 0x39, 0, 48, 16 }, { 0x3a, 0, 16, 48 }, { 0x3b, 0, 48, 80 }, { 0x2d, 0, 80, 112 }, { 0x2e, 0, 112, 80 }, { 0x2f, 0, 80, 48 } }, 0x0f, 0x17, true, false, { { 0xcc, 0, 80 } } },
					{ { { 0x17, 0, 64 }, { 0x1d, 0, 0 } }, { { 0x18, 0, 64 }, { 0x1e, 0, 0 } }, { { 0x25, 0, 64, 0 }, { 0x26, 0, 0, 64 } }, 0xb7, 0xb6, false, false, {} },
					{ { { 0x0c, 0, 64 } }, { { 0x0d, 0, 64 } }, { { 0x30, 0, 0, 32 }, { 0x31, 0, 32, 64 }, { 0x32, 0, 64, 96 }, { 0x35, 0, 96, 64 }, { 0x36, 0, 64, 32 }, { 0x37, 0, 32, 0 } }, 0x34, 0x33, true, false, { { 0x19, 0x11, 0 } } }
				};
				return KITS[getHome(theme)];
			}

			struct Random
			{
				uint32_t mState;
				explicit Random(uint32_t seed) : mState((seed ^ 0x4d414445u) * 2654435761u | 1)  { for (int k = 0; k < 4; ++k) next(); }
				uint32_t next()
				{
					mState ^= mState << 13;
					mState ^= mState >> 17;
					mState ^= mState << 5;
					return mState >> 4;
				}
				int get(int range)					{ return (int)(next() % (uint32_t)range); }
				int between(int from, int to)		{ return from + get(to - from + 1); }
				bool chance(int percent)			{ return get(100) < percent; }
				template<typename T> const T& pick(const std::vector<T>& list)  { return list[(size_t)get((int)list.size())]; }
			};

			// ----- What's in the ROM -----

			class Rom
			{
			public:
				Rom(const uint8_t* data, size_t size) : mData(data), mSize(size) {}
				uint8_t get8(uint32_t address) const	{ return (address < mSize) ? mData[address] : 0; }
				uint16_t get16(uint32_t address) const	{ return (uint16_t)((get8(address) << 8) | get8(address + 1)); }
				uint32_t get32(uint32_t address) const	{ return ((uint32_t)get16(address) << 16) | get16(address + 2); }

				bool unpack(uint32_t address, std::vector<uint8_t>& out, size_t maxSize) const		// Kosinski
				{
					uint32_t bits = 0;
					int left = 0;
					const auto refill = [&]()  { bits = (uint32_t)get8(address) | ((uint32_t)get8(address + 1) << 8);  address += 2;  left = 16; };
					const auto bit = [&]()
					{
						const uint32_t result = bits & 1;
						bits >>= 1;
						if (--left == 0)
							refill();
						return result;
					};
					refill();
					while (address < mSize && out.size() < maxSize)
					{
						if (bit())
						{
							out.push_back(get8(address++));
							continue;
						}
						int length = 0, offset = 0;
						if (bit())
						{
							const uint8_t low = get8(address), high = get8(address + 1);
							address += 2;
							offset = (((int)(high & 0xf8) << 5) | low) - 0x2000;
							length = high & 7;
							if (length != 0)
							{
								length += 2;
							}
							else
							{
								length = get8(address++);
								if (length == 0)
									return true;
								if (length == 1)
									continue;
								++length;
							}
						}
						else
						{
							length = (int)bit() << 1;
							length |= (int)bit();
							length += 2;
							offset = (int)get8(address++) - 0x100;
						}
						if (offset + (int)out.size() < 0)
							return false;
						for (int k = 0; k < length; ++k)
							out.push_back(out[out.size() + (size_t)(ptrdiff_t)offset]);
					}
					return false;
				}

			private:
				const uint8_t* mData;
				size_t mSize;
			};

			struct RingGroup			// As they are in the zone's own acts
			{
				enum class Kind { ROW, BLOCK, FALL, RISE, OTHER };
				Kind mKind = Kind::OTHER;
				int mWidth = 0, mHeight = 0;
				std::vector<Ring> mRings;		// From the upper left
			};

			class Zone
			{
			public:
				Rom mRom;
				std::vector<uint8_t> mPieces;
				uint32_t mLayout = 0;
				uint32_t mCollision = 0;
				std::vector<uint8_t> mBlockData;	// Four 8 x 8 patterns for each block
				std::vector<uint32_t> mBeside, mBelow;	// Which blocks sit next to each other in the zone's own act: left and right, above and below
				std::vector<int8_t> mSolid;			// For each block's 16 pixel columns; that's asked for a lot
				std::vector<bool> mHasSolid;

				Zone(const uint8_t* rom, size_t romSize) : mRom(rom, romSize) {}

				std::vector<RingGroup> mRingGroups;
				std::vector<Flat> mFlats;			// The theme's, and more
				bool mHasThinCrust = false;

				bool hasRingGroup(RingGroup::Kind kind, int width, int height, size_t least) const
				{
					for (const RingGroup& group : mRingGroups)
					{
						if (group.mKind == kind && group.mWidth <= width && group.mHeight <= height && group.mRings.size() >= least)
							return true;
					}
					return false;
				}
				void loadRings(int zone)
				{
					const int NEAR = 40;		// Up to here, they belong together
					for (int act = 0; act < 2; ++act)
					{
						uint32_t address = mRom.get32(0x1e3e58 + (uint32_t)(zone * 8 + act * 4)) & 0xffffff;
						std::vector<Ring> rings;
						for (; rings.size() < 0x200; address += 4)
						{
							Ring ring;
							ring.mX = mRom.get16(address);
							ring.mY = mRom.get16(address + 2);
							if ((ring.mX & 0x8000) != 0)
								break;
							rings.push_back(ring);
						}
						while (!rings.empty())
						{
							std::vector<Ring> found(1, rings.back());
							rings.pop_back();
							for (size_t k = 0; k < found.size(); ++k)
							{
								for (size_t n = 0; n < rings.size(); )
								{
									const int x = std::abs(rings[n].mX - found[k].mX), y = std::abs(rings[n].mY - found[k].mY);
									if (x > NEAR || y > NEAR)
									{
										++n;
										continue;
									}
									if (x != 0 || y != 0)
										found.push_back(rings[n]);
									rings.erase(rings.begin() + n);
								}
							}
							if (found.size() >= 3 && found.size() <= 16)
								addRingGroup(found);
						}
					}
				}
				void addRingGroup(std::vector<Ring>& rings)
				{
					std::sort(rings.begin(), rings.end(), [](const Ring& a, const Ring& b) { return (a.mX != b.mX) ? (a.mX < b.mX) : (a.mY < b.mY); });
					RingGroup group;
					int top = rings[0].mY, bottom = top;
					for (const Ring& ring : rings)
					{
						top = std::min<int>(top, ring.mY);
						bottom = std::max<int>(bottom, ring.mY);
					}
					const int left = rings.front().mX;
					group.mWidth = rings.back().mX - left;
					group.mHeight = bottom - top;
					int atBottom = 0, down = 0, up = 0;
					for (size_t k = 0; k < rings.size(); ++k)
					{
						atBottom += (rings[k].mY == bottom) ? 1 : 0;
						if (k > 0 && rings[k].mX > rings[k - 1].mX)
						{
							down += (rings[k].mY > rings[k - 1].mY) ? 1 : 0;
							up += (rings[k].mY < rings[k - 1].mY) ? 1 : 0;
						}
					}
					const int steps = (int)rings.size() - 1;
					if (group.mWidth == 0)
						return;
					if (group.mHeight == 0)
						group.mKind = RingGroup::Kind::ROW;
					else if (down == steps)
						group.mKind = RingGroup::Kind::FALL;
					else if (up == steps)
						group.mKind = RingGroup::Kind::RISE;
					else if (atBottom >= 2 && atBottom * 3 >= (int)rings.size())
						group.mKind = RingGroup::Kind::BLOCK;		// Something to pick up from the ground
					for (Ring& ring : rings)
					{
						ring.mX -= left;
						ring.mY -= top;
					}
					group.mRings = rings;
					mRingGroups.push_back(group);
				}

				bool load(const Theme& theme)
				{
					const uint32_t levelData = 0x91f0c + (uint32_t)(theme.mZone * 16 + theme.mAct * 8) * 3;
					const uint32_t first = mRom.get32(levelData + 16) & 0xffffff;
					const uint32_t second = mRom.get32(levelData + 20) & 0xffffff;
					if (!mRom.unpack(first, mPieces, 0x9000) || (second != first && !mRom.unpack(second, mPieces, 0x9000)))
						return false;
					if (mPieces.size() < 0x4000 || mPieces.size() > 0x8000)
						return false;
					mPieces.resize(0x8000, 0);
					const uint32_t firstBlocks = mRom.get32(levelData + 8) & 0xffffff;
					const uint32_t secondBlocks = mRom.get32(levelData + 12) & 0xffffff;
					if (!mRom.unpack(firstBlocks, mBlockData, 0x2000) || (secondBlocks != firstBlocks && !mRom.unpack(secondBlocks, mBlockData, 0x2000)))
						return false;
					mBlockData.resize(0x2000, 0);
					loadRings(theme.mZone);
					mLayout = mRom.get32(0x9d5c0 + (uint32_t)(theme.mZone * 8 + theme.mAct * 4));
					mCollision = mRom.get32(0x98100 + (uint32_t)(theme.mZone * 8 + theme.mAct * 4));
					mSolid.resize(0x400 * BLOCK);
					mHasSolid.resize(0x400);
					for (uint32_t block = 0; block < 0x400; ++block)
					{
						const uint32_t shape = mRom.get8(mCollision + block * 2);
						for (uint32_t x = 0; x < (uint32_t)BLOCK; ++x)
						{
							mSolid[block * BLOCK + x] = (int8_t)mRom.get8(0x96100 + shape * 16 + x);
							if (mSolid[block * BLOCK + x] != 0)
								mHasSolid[block] = true;
						}
					}
					learn();
					addFlats(theme);
					return true;
				}
				// The zone's own pieces are only level at some heights. But below its surface, the ground is the same everywhere, no matter where it's cut off:
				// so there's also level ground at all other heights, with new pieces that have numbers from 256 on
				void addFlats(const Theme& theme)
				{
					mFlats = theme.mFlats;
					mHasThinCrust = (theme.mZone == 9 || theme.mZone == 11);
					const int crust = mHasThinCrust ? 1 : 2;		// So many blocks belong to the surface
					for (int height = 0; height <= PIECE - crust * BLOCK; height += BLOCK)
					{
						if (std::any_of(theme.mFlats.begin(), theme.mFlats.end(), [&](const Flat& flat)  { return flat.mHeight == height; }))
							continue;
						for (size_t k = 0; k < theme.mFlats.size(); ++k)
						{
							const Flat& flat = theme.mFlats[k];
							if (std::any_of(theme.mLinked.begin(), theme.mLinked.end(), [&](const Linked& linked)  { return linked.mPiece == flat.mPiece || (flat.mAbove != 0 && linked.mPiece == flat.mAbove); }) || flat.mHeight + crust * BLOCK > PIECE)
								continue;
							const int number = (int)mPieces.size() / 128;
							bool hasAbove = false;
							for (int row = -BLOCKS; row < BLOCKS; ++row)
							{
								const int from = row + (flat.mHeight - height) / BLOCK;
								for (int x = 0; x < BLOCKS; ++x)
								{
									uint16_t block = 0;
									if (row >= height / BLOCK + crust)
										block = getBlock(theme.mFill.front(), x, row);
									else if (from >= 0)
										block = getBlock(flat.mPiece, x, from);
									else if (from >= -BLOCKS && flat.mAbove != 0)
										block = getBlock(flat.mAbove, x, from + BLOCKS);
									if (theme.mWallpaper >= 0 && row < height / BLOCK && from < BLOCKS && from >= -BLOCKS && block == getBlock(theme.mWallpaper, x, from & (BLOCKS - 1)))
										block = 0;
									hasAbove = hasAbove || (row < 0 && (block & 0x3ff) != 0);
									mPieces.push_back((uint8_t)(block >> 8));
									mPieces.push_back((uint8_t)block);
								}
							}
							Flat other = flat;
							other.mPiece = (uint16_t)(number + 1);
							other.mAbove = hasAbove ? (uint16_t)number : 0;
							other.mHeight = (int16_t)height;
							mFlats.push_back(other);
						}
					}
				}
				// Not only the block's number counts, but also how it's turned
				static inline uint32_t makePair(uint16_t first, uint16_t second)  { return ((uint32_t)(first & 0xfff) << 12) | (second & 0xfff); }
				void learn()
				{
					for (int piece = 0; piece < 256; ++piece)
					{
						for (int k = 0; k < 64; ++k)
						{
							const uint16_t block = getBlock(piece, k % 8, k / 8);
							if (k % 8 < 7)
								mBeside.push_back(makePair(block, getBlock(piece, k % 8 + 1, k / 8)));
							if (k / 8 < 7)
								mBelow.push_back(makePair(block, getBlock(piece, k % 8, k / 8 + 1)));
						}
					}
					const int width = mRom.get16(mLayout);
					const int height = std::min<int>(mRom.get16(mLayout + 4), NUM_ROWS);
					const auto getPiece = [&](int x, int row)  { return (int)mRom.get8(mLayout + (uint32_t)(mRom.get16(mLayout + 8 + (uint32_t)row * 4) - 0x8000) + (uint32_t)x); };
					std::vector<bool> isKnown[2] = { std::vector<bool>(0x10000), std::vector<bool>(0x10000) };
					for (int row = 0; row < height; ++row)
					{
						for (int x = 0; x < width; ++x)
						{
							const int piece = getPiece(x, row);
							const int right = (x + 1 < width) ? getPiece(x + 1, row) : -1;
							const int below = (row + 1 < height) ? getPiece(x, row + 1) : -1;
							if (right >= 0 && !isKnown[0][(size_t)(piece * 256 + right)])
							{
								isKnown[0][(size_t)(piece * 256 + right)] = true;
								for (int k = 0; k < 8; ++k)
									mBeside.push_back(makePair(getBlock(piece, 7, k), getBlock(right, 0, k)));
							}
							if (below >= 0 && !isKnown[1][(size_t)(piece * 256 + below)])
							{
								isKnown[1][(size_t)(piece * 256 + below)] = true;
								for (int k = 0; k < 8; ++k)
									mBelow.push_back(makePair(getBlock(piece, k, 7), getBlock(below, k, 0)));
							}
						}
					}
					for (std::vector<uint32_t>* pairs : { &mBeside, &mBelow })
					{
						std::sort(pairs->begin(), pairs->end());
						pairs->erase(std::unique(pairs->begin(), pairs->end()), pairs->end());
						pairs->shrink_to_fit();
					}
				}
				int getLayoutPiece(int x, int row) const		// Of the zone's own act
				{
					if (x < 0 || row < 0 || x >= mRom.get16(mLayout) || row >= mRom.get16(mLayout + 4))
						return 0;
					return (int)mRom.get8(mLayout + (uint32_t)(mRom.get16(mLayout + 8 + (uint32_t)row * 4) - 0x8000) + (uint32_t)x);
				}
				inline bool canBeBeside(uint16_t left, uint16_t right) const	{ return std::binary_search(mBeside.begin(), mBeside.end(), makePair(left, right)); }
				inline bool canBeBelow(uint16_t above, uint16_t below) const	{ return std::binary_search(mBelow.begin(), mBelow.end(), makePair(above, below)); }
				bool isInFront(uint16_t block) const		// Any part of it
				{
					const size_t offset = (size_t)(block & 0x3ff) * 8;
					return ((mBlockData[offset] | mBlockData[offset + 2] | mBlockData[offset + 4] | mBlockData[offset + 6]) & 0x80) != 0;
				}
				bool isUnseen(uint16_t block) const
				{
					const uint8_t* data = &mBlockData[(size_t)(block & 0x3ff) * 8];
					return std::all_of(data, data + 4, [&](const uint8_t& tile)  { return ((data[(&tile - data) * 2] & 7) | data[(&tile - data) * 2 + 1]) == 0; });
				}
				uint16_t getBlock(int piece, int x, int y) const
				{
					const size_t offset = (size_t)(piece * 128 + y * 16 + x * 2);
					return (uint16_t)((mPieces[offset] << 8) | mPieces[offset + 1]);
				}
				// How much of a block's pixel column is solid from the bottom up; negative: from the top down
				int getTilt(int piece, int above, int x) const		// How much its surface goes down in one block from there
				{
					int heights[2] = { 0, 0 };
					for (int k = 0; k < 2; ++k)
					{
						const int at = x + k * BLOCK;
						bool found = false;
						for (int row = (above != 0) ? -BLOCKS : 0; row < BLOCKS && !found; ++row)
						{
							const int solid = getSolid((uint16_t)getBlock((row < 0) ? above : piece, at / BLOCK, row & (BLOCKS - 1)), at % BLOCK);
							if (solid == 0)
								continue;
							found = true;
							heights[k] = row * BLOCK + ((solid > 0) ? (BLOCK - solid) : 0);
						}
						if (!found)
							return 0;
					}
					return heights[1] - heights[0];
				}
				int getSolid(uint16_t block, int x) const
				{
					if ((block & 0x1000) == 0)
						return 0;
					int height = mSolid[(size_t)((block & 0x3ff) * BLOCK + ((block & 0x400) ? (15 - x) : x))];
					if ((block & 0x800) != 0 && height != 16)
						height = -height;
					return height;
				}
				bool isGround(uint16_t block) const
				{
					return (block & 0x1000) != 0 && mHasSolid[(size_t)(block & 0x3ff)];
				}
			};

			// What an island looks like from the side: each zone has its own mix, and so does each act
			enum class Shape { MIXED, RIDGE, VALLEY, TERRACES_UP, TERRACES_DOWN, PYRAMID, PIT, WAVES, CHUTE, CLIMB, PLAIN, LOOP, STRETCH, WOVEN };

			// What kind of land an act has: all of it, from the hills to what's up in the air. Without this they'd all be a bit of everything.
			// There are twelve of them, one after the other, so it takes a while until there's one again
			struct Character
			{
				int mRunLeast, mRunMost;			// Blocks until new land goes the other way
				int mLevel;							// How often it stays level for a while in between, in percent
				int mLongest;						// Of the new land, in pieces
				int mWoven;							// How often there is some instead of level ground, in percent
				std::vector<int> mCliffs;			// How high they can be
				std::vector<int> mSteps;			// Of the islands. Upwards it's never too high to jump
				int mIslandShortest, mIslandLongest;
				int mNear, mFar;					// More or less room between them
				int mAir[2];						// How often there's nothing for a while, for both routes
				std::vector<Shape> mShapes;
				std::vector<Room> mRooms;			// What there's more of
			};
			const std::vector<Character>& getCharacters()
			{
				static const std::vector<Character> CHARACTERS =
				{
					// Large hills
					{ 12, 28, 15, 9, 90, { 96, 160 }, { 32, 48 }, 5, 9, 1, 2, { 5, 40 }, { Shape::VALLEY, Shape::RIDGE, Shape::LOOP }, { Room::HILLS, Room::BOWL, Room::SPEEDWAY, Room::LOOP, Room::HILLS } },
					// Full of cracks
					{ 3, 8, 20, 4, 50, { 112, 176 }, { 80, 112 }, 1, 3, 1, 1, { 10, 0 }, { Shape::PLAIN, Shape::PIT }, { Room::PILLARS, Room::TRENCHES, Room::PLATFORMS, Room::PILLARS, Room::BRIDGE } },
					// One terrace over the other
					{ 6, 14, 55, 5, 60, { 64, 80, 128 }, { 64, 80 }, 3, 6, 1, 2, { 0, 10 }, { Shape::TERRACES_UP, Shape::TERRACES_DOWN }, { Room::STEPS_UP, Room::ZIGGURAT, Room::CASCADE, Room::STEPS_UP, Room::STAIRCASE } },
					// Canyons
					{ 5, 16, 30, 6, 75, { 256, 336, 400 }, { 96, 144 }, 6, 10, 2, 4, { 25, 0 }, { Shape::PIT, Shape::MIXED }, { Room::CANYON, Room::BRIDGE, Room::CANYON, Room::CROSSING, Room::LEAP } },
					// Far down and up again
					{ 16, 32, 25, 8, 85, { 224, 288 }, { 64, 128 }, 2, 5, 1, 3, { 40, 5 }, { Shape::CHUTE, Shape::CLIMB }, { Room::BIG_JUMP, Room::LEAP, Room::BOWL, Room::BIG_JUMP, Room::SLIDE } },
					// One bump after the other
					{ 3, 6, 5, 8, 100, { 48, 96 }, { 32, 48 }, 3, 7, 1, 2, { 10, 25 }, { Shape::WAVES, Shape::VALLEY }, { Room::HILLS, Room::TRENCHES, Room::BADNIKS, Room::HILLS, Room::LOOP } },
					// Towers
					{ 4, 10, 40, 4, 55, { 144, 192, 368 }, { 48, 64 }, 1, 2, 2, 3, { 0, 0 }, { Shape::PLAIN, Shape::PYRAMID }, { Room::TOWER, Room::ZIGGURAT, Room::PILLARS, Room::TOWER, Room::STEPS_UP } },
					// Lots of sky
					{ 8, 24, 25, 9, 90, { 128, 240 }, { 80, 112 }, 4, 8, 2, 3, { 65, 20 }, { Shape::RIDGE, Shape::PYRAMID }, { Room::HIGH_ROAD, Room::BIG_JUMP, Room::PLATFORMS, Room::HIGH_ROAD, Room::HILLS } },
					// Lots of land up there
					{ 6, 20, 35, 7, 70, { 64, 208 }, { 32, 64 }, 8, 14, 1, 1, { 0, 0 }, { Shape::MIXED, Shape::VALLEY, Shape::PIT }, { Room::SPEEDWAY, Room::NOOK, Room::BADNIKS, Room::CROSSING, Room::SPIKES } },
					// Down a mountain
					{ 9, 18, 45, 6, 80, { 176, 320 }, { 112, 160 }, 3, 5, 1, 2, { 15, 30 }, { Shape::TERRACES_DOWN, Shape::CHUTE }, { Room::CASCADE, Room::STEPS_DOWN, Room::SLIDE, Room::CASCADE, Room::BOWL } },
					// Islands and ditches
					{ 4, 12, 15, 5, 65, { 80, 144 }, { 96, 128 }, 2, 4, 2, 3, { 20, 10 }, { Shape::PIT, Shape::RIDGE }, { Room::TRENCHES, Room::BRIDGE, Room::PLATFORMS, Room::TRENCHES, Room::HAZARDS } },
					// Some of everything
					{ 4, 24, 25, 7, 75, { 64, 112, 192, 272 }, { 48, 80, 128 }, 2, 9, 1, 3, { 15, 15 }, { Shape::MIXED, Shape::LOOP, Shape::PYRAMID, Shape::WAVES }, { Room::HILLS, Room::CASCADE, Room::BRIDGE, Room::WHEEL, Room::BOWL } }
				};
				return CHARACTERS;
			}

			// ----- New land -----

			// The ground of the zone's own act, cut into strips that are one block wide, and which of them is there to the right of which other
			// one. Going from one to the next gives land that isn't anywhere in the game, but with nothing side by side that isn't there, too
			class Weaver
			{
			public:
				// One block below the surface belongs to it; the rest is what's in the ground everywhere. With a thin one, only below slopes
				bool mIsThin = false;
				struct Next
				{
					int16_t mStrip = 0;
					int8_t mDown = 0;				// In blocks
					int8_t mTilt = 0;			// Down to the right, if positive. Together with the next one, that's what "weave" looks at all the time
					uint8_t mWayOut = 99;
				};
				struct Strip
				{
					std::vector<uint16_t> mBlocks;	// From the top
					int8_t mAbove = 0;				// That many of them are over the surface
					int8_t mLeft = 0, mRight = 0;	// The ground's height, from the top of the first block of the surface
					std::vector<Next> mNext;
				};
				std::vector<Strip> mStrips;
				std::vector<uint64_t> mOnFill;		// One bit for each place in a piece

				struct Woven						// New land: which strips, and how far down from the first one's place
				{
					std::vector<int16_t> mStrips;
					std::vector<int16_t> mRows;		// In blocks
					int mEnd = 0;					// The height of the level ground after it
					int mTop = 0, mBottom = 0;
					int mGrid = 0;
					int mUses = 0;
				};

				void learn(const Zone& zone, const Theme& theme)
				{
					mIsThin = zone.mHasThinCrust;
					const int width = zone.mRom.get16(zone.mLayout) * BLOCKS;
					const int height = std::min<int>(zone.mRom.get16(zone.mLayout + 4), NUM_ROWS) * BLOCKS;
					const auto getBlock = [&](int x, int y)
					{
						if (x < 0 || y < 0 || x >= width || y >= height)
							return (uint16_t)0;
						const int piece = zone.getLayoutPiece(x / BLOCKS, y / BLOCKS);
						const uint16_t block = zone.getBlock(piece, x % BLOCKS, y % BLOCKS);
						return (theme.mWallpaper >= 0 && block == zone.getBlock(theme.mWallpaper, x % BLOCKS, y % BLOCKS)) ? (uint16_t)0 : block;
					};
					const auto isLinked = [&](int x, int y)
					{
						const int piece = zone.getLayoutPiece(x / BLOCKS, y / BLOCKS);
						for (const Linked& linked : theme.mLinked)
						{
							if (piece != 0 && linked.mPiece == piece)
								return true;
						}
						return false;
					};
					// What stands there with one of the zone's objects on top isn't complete without it
					std::vector<std::pair<int, int>> objects;
					uint32_t address = zone.mRom.get32(0x1e3d98 + (uint32_t)(theme.mZone * 8 + theme.mAct * 4)) & 0xffffff;
					for (int k = 0; k < 0x400 && zone.mRom.get16(address) != 0xffff; ++k, address += 6)
					{
						const uint8_t type = zone.mRom.get8(address + 4);
						if (type > 0x02 && type != SPRING && type != SPIKES && type != STAR_POST)
							objects.push_back(std::make_pair((int)zone.mRom.get16(address), (int)(zone.mRom.get16(address + 2) & 0xfff)));
					}
					const auto isWithObject = [&](int x, int y, int above)
					{
						for (const std::pair<int, int>& object : objects)
						{
							if (std::abs(object.first - x * BLOCK - 8) < 44 && object.second > (y - above) * BLOCK - 40 && object.second < y * BLOCK - 20)
								return true;
						}
						return false;
					};
					struct Place { int16_t mStrip; int16_t mY; };
					std::vector<Place> before, now;
					for (int x = 0; x < width; ++x)
					{
						now.clear();
						int air = 8;
						for (int y = 0; y < height; ++y)
						{
							const uint16_t first = getBlock(x, y);
							if (!zone.isGround(first))
							{
								++air;
								continue;
							}
							const int room = air;
							air = 0;
							if (room < 6)
								continue;
							Strip strip;
							int16_t place = -1;
							if (makeStrip(strip, zone, getBlock, isLinked, x, y, height, mIsThin) && (strip.mAbove < 3 || !isWithObject(x, y, strip.mAbove)))
							{
								place = add(strip);
								now.push_back(Place { place, (int16_t)y });
							}
						}
						for (const Place& left : before)
						{
							for (const Place& right : now)
							{
								const int down = right.mY - left.mY;
								if (std::abs(down * BLOCK + mStrips[(size_t)right.mStrip].mLeft - mStrips[(size_t)left.mStrip].mRight) > 3)
									continue;
								std::vector<Next>& list = mStrips[(size_t)left.mStrip].mNext;
								const bool isKnown = std::any_of(list.begin(), list.end(), [&](const Next& next)  { return next.mStrip == right.mStrip && next.mDown == down; });
								if (!isKnown)
								{
									Next next;
									next.mStrip = right.mStrip;
									next.mDown = (int8_t)down;
									list.push_back(next);
								}
							}
						}
						before.swap(now);
					}
					// Where level pieces begin
					for (const Flat& flat : zone.mFlats)
					{
						const auto getFlat = [&](int x, int y)
						{
							return (x < 0 || x >= BLOCKS || y < 0 || y >= BLOCKS * 3) ? (uint16_t)0 : (y < BLOCKS) ? ((flat.mAbove != 0) ? zone.getBlock(flat.mAbove, x, y) : (uint16_t)0) :
								   (y < BLOCKS * 2) ? zone.getBlock(flat.mPiece, x, y - BLOCKS) : zone.getBlock(theme.mFill.front(), x, y - BLOCKS * 2);
						};
						Strip strip;
						Entry entry;
						entry.mHeight = (int16_t)flat.mHeight;
						if (makeStrip(strip, zone, getFlat, [](int, int)  { return false; }, 0, BLOCKS + flat.mHeight / BLOCK, BLOCKS * 3, mIsThin))
						{
							entry.mStrip = add(strip);
							mEntries.push_back(entry);
						}
					}
					// Those that never are side by side there, but could be: every single block of them is, somewhere
					// All of them the other way round as well
					for (size_t k = 0, count = mStrips.size(); k < count; ++k)
					{
						Strip strip = mStrips[k];
						std::swap(strip.mLeft, strip.mRight);
						strip.mNext.clear();
						for (uint16_t& block : strip.mBlocks)
							block = flip(block);
						add(strip);
					}
					mOnFill.assign(mStrips.size(), 0);
					for (size_t k = 0; k < mStrips.size(); ++k)
					{
						for (int n = 0; n < BLOCKS * BLOCKS; ++n)
							mOnFill[k] |= isOnFill(zone, theme, mStrips[k], n % BLOCKS, n / BLOCKS + BLOCKS) ? (1ull << n) : 0;
					}
					for (Strip& left : mStrips)
						link(left, zone);
					// How far it is from each of them to level ground
					mWayOut.assign(mStrips.size(), 99);
					for (const Entry& entry : mEntries)
						mWayOut[(size_t)entry.mStrip] = 0;
					for (int n = 1; n < 40; ++n)
					{
						for (size_t k = 0; k < mStrips.size(); ++k)
						{
							if (mWayOut[k] == 99 && std::any_of(mStrips[k].mNext.begin(), mStrips[k].mNext.end(), [&](const Next& next)  { return mWayOut[(size_t)next.mStrip] == n - 1; }))
								mWayOut[k] = (uint8_t)n;
						}
					}
					for (Strip& strip : mStrips)
					{
						for (Next& next : strip.mNext)
							next.mWayOut = mWayOut[(size_t)next.mStrip];
					}
				}

				// What's at the right end of that land, with its surface at that height
				const Strip* getEnd(const std::vector<uint16_t>& column, int y, const Zone& zone, const Theme& theme) const
				{
					const auto getBlock = [&](int, int row)
					{
						if (row < 0 || row >= NUM_ROWS * BLOCKS)
							return (uint16_t)0;
						const uint16_t block = column[(size_t)(row * BLOCKS + BLOCKS - 1)];
						return (theme.mWallpaper >= 0 && block == zone.getBlock(theme.mWallpaper, BLOCKS - 1, row % BLOCKS)) ? (uint16_t)0 : block;
					};
					Strip strip;
					if (!makeStrip(strip, zone, getBlock, [](int, int)  { return false; }, 0, y / BLOCK, NUM_ROWS * BLOCKS, mIsThin))
						return nullptr;
					const auto result = mEnds.emplace(getKey(strip), strip);
					if (result.second)
						link(result.first->second, zone);
					return result.first->second.mNext.empty() ? nullptr : &result.first->second;
				}

				// Level ground that new land can begin after comes more often than the rest
				void weigh(Zone& zone, const Theme& theme) const
				{
					for (Flat& flat : zone.mFlats)
					{
						std::vector<uint16_t> column((size_t)(NUM_ROWS * BLOCKS * BLOCKS));
						for (int k = 0; k < 5 * BLOCKS * BLOCKS; ++k)
						{
							const int row = k / (BLOCKS * BLOCKS);
							const int piece = (row == 0) ? flat.mAbove : (row == 1) ? flat.mPiece : theme.mFill.front();
							column[(size_t)(k + 5 * BLOCKS * BLOCKS)] = (row == 0 && piece == 0) ? 0 : zone.getBlock(piece, k % BLOCKS, k / BLOCKS % BLOCKS);
						}
						const Strip* strip = getEnd(column, 6 * PIECE + flat.mHeight, zone, theme);
						if (nullptr != strip && strip->mNext.size() >= 4)
							flat.mWeight = (uint8_t)std::min(flat.mWeight * 5, 200);
					}
				}

				// "from" is what's there to the left, with its surface in block "row". Goes up and down as it likes, but not further than told
				bool weave(Random& random, const Strip& from, int row, int grid, int least, int most, int trend, int highest, int lowest, const Character& character, Woven& result) const
				{
					const auto isGood = [&](int strip, int x, int y)  { return ((mOnFill[(size_t)strip] >> ((((y - grid) & (BLOCKS - 1)) * BLOCKS) + (x & (BLOCKS - 1)))) & 1) != 0; };
					std::vector<uint8_t> visits;
					std::vector<int> weights;
					Woven best;
					int bestCost = 9999, found = 0;
					for (int tries = 0; tries < 80; ++tries)
					{
						if (found >= 3)
							break;
						Woven out;
						visits.assign(mStrips.size(), 0);
						const Strip* own = &from;
						int y = row;
						int direction = 0, left = random.get(8), last = -trend;
						int top = 9999, bottom = 0, climb = 0, misses = 0;
						const int length = random.between(least, most) * BLOCKS;
						const int start = row * BLOCK + from.mRight;
						bool isDone = false;
						for (int x = 0; x < most * BLOCKS && !isDone; ++x)
						{
							if (left-- <= 0)
							{
								direction = (last == 0) ? (random.chance(50) ? 1 : -1) : random.chance(character.mLevel) ? 0 : -last;
								if (y * BLOCK > lowest - 60)
									direction = -1;
								else if (y * BLOCK < highest + 60)
									direction = 1;
								last = (direction != 0) ? direction : last;
								left = (direction == 0) ? random.between(1, 5) : random.between(character.mRunLeast, character.mRunMost);
							}
							int total = 0;
							const int blocksLeft = std::max(most * BLOCKS - 1 - x, 0);
							weights.assign(own->mNext.size(), 0);
							for (size_t k = 0; k < own->mNext.size(); ++k)
							{
								const Next& next = own->mNext[k];
								const int tilt = next.mTilt;
								if (next.mWayOut > blocksLeft || std::abs(tilt) > 17 || (tilt < -9 && climb > 80) || (y + next.mDown) * BLOCK < highest || (y + next.mDown) * BLOCK > lowest)
									continue;
								int weight = (direction == 0) ? ((std::abs(tilt) <= 1) ? 40 : 8) : (tilt * direction > 1) ? (40 + std::abs(tilt) * 6) : (tilt * direction < -1) ? 3 : 10;
								const int before = visits[(size_t)next.mStrip];
								if (before > 0)
									weight = weight * 6 / (6 + before * 5);
								if (!isGood(next.mStrip, x, y + next.mDown))
									weight = (weight + 5) / 6;
								weights[k] = std::max(weight, 1);
								total += weights[k];
							}
							if (total == 0)
								break;
							int number = random.get(total);
							size_t choice = 0;
							while ((number -= weights[choice]) >= 0)
								++choice;
							y += own->mNext[choice].mDown;
							const int16_t strip = own->mNext[choice].mStrip;
							const Strip& now = mStrips[(size_t)strip];
							own = &now;
							visits[(size_t)strip] = (uint8_t)std::min(visits[(size_t)strip] + 1, 40);
							misses += isGood(strip, x, y) ? 0 : 1;
							const int tilt = now.mRight - now.mLeft;
							climb = (tilt < -9) ? (climb - tilt) : 0;
							top = std::min(top, y * BLOCK + now.mRight);
							bottom = std::max(bottom, y * BLOCK + now.mRight);
							out.mStrips.push_back(strip);
							out.mRows.push_back((int16_t)y);
							// Is this a good place to stop?
							if (x % BLOCKS != BLOCKS - 1 || x + 1 < length)
								continue;
							for (size_t k = 0; k < now.mNext.size() && !isDone; ++k)
							{
								const Next& next = now.mNext[k];
								for (const Entry& entry : mEntries)
								{
									if (isDone)
										break;
									const int end = (y + next.mDown) * BLOCK + mStrips[(size_t)entry.mStrip].mLeft;
									if (entry.mStrip != next.mStrip || ((end - grid * BLOCK + PIECE) & (PIECE - 1)) != entry.mHeight || std::max(bottom, start) - std::min(top, start) < ((most <= 2) ? 16 : 40) || (end - start) * trend < 0 || (trend != 0 && std::abs(end - start) < 32))
										continue;
									out.mEnd = end;
									out.mTop = std::min(top, start);
									out.mBottom = std::max(bottom, start);
									const int cost = misses * 100 / (x + 1) - std::min(out.mBottom - out.mTop, 160) / 8;
									isDone = true;
									++found;
									if (cost < bestCost)
									{
										bestCost = cost;
										best = out;
									}
								}
							}
						}
					}
					result = best;
					result.mGrid = grid;
					return (found > 0);
				}
				// Does what's in the ground there go on below it without a seam?
				static bool isOnFill(const Zone& zone, const Theme& theme, const Strip& strip, int x, int row)
				{
					const int below = row + (int)strip.mBlocks.size() - strip.mAbove;
					for (const uint8_t fill : theme.mFill)
					{
						if (zone.canBeBelow(strip.mBlocks.back(), zone.getBlock(fill, x % BLOCKS, below % BLOCKS)) || zone.canBeBelow(flip(strip.mBlocks.back()), flip(zone.getBlock(fill, x % BLOCKS, below % BLOCKS))))
							return true;
					}
					return false;
				}

			private:
				struct Entry
				{
					int16_t mStrip = 0;
					int16_t mHeight = 0;
				};
				std::vector<Entry> mEntries;
				std::vector<uint8_t> mWayOut;		// In blocks
				std::map<std::vector<uint16_t>, int16_t> mKnown;
				mutable std::map<std::vector<uint16_t>, Strip> mEnds;

				static inline uint16_t flip(uint16_t block)  { return ((block & 0x3ff) != 0) ? (uint16_t)(block ^ 0x400) : block; }
				void link(Strip& left, const Zone& zone) const
				{
					for (size_t k = 0; k < mStrips.size(); ++k)
					{
						const Strip& right = mStrips[k];
						const int rise = left.mRight - right.mLeft;
						const int down = (rise >= 0) ? ((rise + 3) / BLOCK) : -((-rise + 3) / BLOCK);
						if (std::abs(down * BLOCK - rise) > 3)
							continue;
						bool isFine = true;
						for (const Next& next : left.mNext)
							isFine = isFine && (next.mStrip != (int16_t)k);
						const int from = std::min(-left.mAbove, down - right.mAbove);
						const int leftEnd = (int)left.mBlocks.size() - left.mAbove, rightEnd = down + (int)right.mBlocks.size() - right.mAbove;
						// With a thin crust, what's below it is only filling
						const int end = !mIsThin ? std::min(leftEnd, rightEnd) : std::min(std::min(leftEnd, rightEnd), std::max<int>(left.mRight, down * BLOCK + right.mLeft) / BLOCK + 1);
						for (int y = from; y < end && isFine; ++y)
						{
							const uint16_t one = (y < -left.mAbove) ? 0 : left.mBlocks[(size_t)(y + left.mAbove)];
							const uint16_t other = (y < down - right.mAbove) ? 0 : right.mBlocks[(size_t)(y - down + right.mAbove)];
							isFine = zone.canBeBeside(one, other) || zone.canBeBeside(flip(other), flip(one));
						}
						if (!isFine)
							continue;
						Next next;
						next.mStrip = (int16_t)k;
						next.mDown = (int8_t)down;
						next.mTilt = (int8_t)std::max(-99, std::min(right.mRight - right.mLeft, 99));
						if (k < mWayOut.size())
							next.mWayOut = mWayOut[k];
						left.mNext.push_back(next);
					}
				}
				static std::vector<uint16_t> getKey(const Strip& strip)
				{
					std::vector<uint16_t> key = strip.mBlocks;
					key.push_back((uint16_t)strip.mAbove);
					return key;
				}
				int16_t add(const Strip& strip)
				{
					const auto result = mKnown.emplace(getKey(strip), (int16_t)mStrips.size());
					if (result.second)
						mStrips.push_back(strip);
					return result.first->second;
				}
				template<class GetBlock, class IsLinked>
				static bool makeStrip(Strip& strip, const Zone& zone, const GetBlock& getBlock, const IsLinked& isLinked, int x, int y, int height, bool isThin)
				{
					int lowest = 0;
					int ground[BLOCK];
					for (int k = 0; k < BLOCK; ++k)
					{
						ground[k] = -1;
						for (int n = 0; n < 4 && ground[k] < 0; ++n)
						{
							const int solid = zone.getSolid(getBlock(x, y + n), k);
							if (solid < 0)
								return false;
							if (solid > 0)
								ground[k] = n * BLOCK + BLOCK - solid;
						}
						if (ground[k] < 0 || (k > 0 && std::abs(ground[k] - ground[k - 1]) > 4))
							return false;
						lowest = std::max(lowest, ground[k]);
					}
					strip.mLeft = (int8_t)ground[0];
					strip.mRight = (int8_t)ground[BLOCK - 1];
					// What stands on it, all of it or nothing
					int above = 0;
					while ((getBlock(x, y - above - 1) & 0x3ff) != 0)
					{
						if (++above > 8 || zone.isGround(getBlock(x, y - above)))
							return false;
					}
					const int last = y + lowest / BLOCK + ((isThin && (lowest & (BLOCK - 1)) <= 3) ? 0 : 1);
					if (last >= height)
						return false;
					for (int k = y - above; k <= last; ++k)
					{
						const uint16_t block = getBlock(x, k);
						if ((block & 0x3ff) == 0 || isLinked(x, k))
							return false;
						if (k >= y && k <= y + lowest / BLOCK && ((block >> 12) & 3) != (block >> 14))		// Loops and such
							return false;
						if (zone.isUnseen(block))		// Carnival Night walls off an arena with something solid that can't be seen
							return false;
						strip.mBlocks.push_back(block);
					}
					strip.mAbove = (int8_t)above;
					return true;
				}
			};

			// ----- Building -----

			class Builder
			{
			public:
				Builder(Act& act, const Theme& theme, const Zone& zone, uint32_t seed) : mAct(act), mTheme(theme), mKit(getKit(theme)), mZone(zone), mRandom(seed), mStyle(theme.mStyle) {}

				Act& mAct;
				const Theme& mTheme;
				const Kit& mKit;
				const Zone& mZone;
				Random mRandom;
				Style mStyle;							// The zone's, a bit different for each act
				int mY = 0;								// The ground right now
				int mHighest = 0, mLowest = 0;			// If set, it stays between those
				int mFirstRow = 0, mLastRow = NUM_ROWS;	// Only those get filled: islands don't need more
				const std::vector<int16_t>* mOn = nullptr;	// Another ground than the usual one, for what's placed on it
				typedef std::vector<uint16_t> Column;	// 8 blocks wide
				std::vector<Column> mColumns;
				// The land made for this act, for the ground and for everything over it
				struct Loom
				{
					std::vector<Weaver::Woven> mLand;
					int mTriesLeft = 300;				// (It takes its time)
					int mColumnsLeft = 0;				// There's only room for so many new pieces
				};
				const Weaver* mWeaver = nullptr;
				Loom* mLoom = nullptr;
				const Character* mCharacter = &getCharacters().back();
				std::vector<size_t> mFromLoom;			// What has been used here

			public:
				inline int getX() const				{ return (int)mColumns.size() * PIECE; }
				// Each part of the land has its own grid: that many blocks lower than where the zone's own pieces are. So it can be at any height
				int mGrid = 0;
				std::vector<int> mGrids = { 0 };		// What there is in this act
				std::vector<std::vector<uint8_t>> mRowGrids;	// For each row of blocks in each column
				inline int inGrid(int y) const		{ return y - mGrid * BLOCK; }
				static inline int inPiece(int y, int grid)	{ return (y - grid * BLOCK + PIECE) & (PIECE - 1); }
				static inline int getRowTop(int y, int grid)	{ return (y - grid * BLOCK + PIECE) / PIECE * PIECE - PIECE + grid * BLOCK; }
				inline int getRow() const			{ return inGrid(mY) / PIECE; }
				int getGridAt(int column, int y) const
				{
					return (column >= 0 && column < (int)mRowGrids.size() && y >= 0 && y < NUM_ROWS * PIECE) ? mRowGrids[(size_t)column][(size_t)(y / BLOCK)] : 0;
				}
				inline int getHeight() const		{ return inPiece(mY, mGrid); }		// In its row
				inline int getHighest() const		{ return (mHighest > 0) ? mHighest : (mTheme.mHighestRow * PIECE); }
				inline int getLowest() const		{ return (mLowest > 0) ? mLowest : (mTheme.mLowestRow * PIECE + PIECE - 1); }
				inline uint16_t& at(Column& column, int x, int y)  { return column[(size_t)(x + y * BLOCKS)]; }

				Column newColumn() const			{ return Column((size_t)(BLOCKS * BLOCKS * NUM_ROWS), 0); }
				void paint(Column& column, int row, int piece, int width = BLOCKS, bool fromRight = false)
				{
					if (piece == 0 || row < 0 || row >= NUM_ROWS)
						return;
					for (int y = 0; y < BLOCKS; ++y)
					{
						for (int x = 0; x < BLOCKS; ++x)
						{
							if ((fromRight ? (BLOCKS - 1 - x) : x) >= width || row * BLOCKS + y + mGrid >= NUM_ROWS * BLOCKS)
								continue;
							const uint16_t block = mZone.getBlock(piece, x, y);
							if ((block & 0x3ff) != 0)
								at(column, x, row * BLOCKS + y + mGrid) = block;
						}
					}
				}
				void finish(Column& column, bool isLoop = false, const int* groundFrom = nullptr)		// With where to look for the ground, for each block from the left
				{
					// No holes in the ground, and the wallpaper
					const int fill = mRandom.pick(mTheme.mFill);
					int highest = 0;
					for (int x = 0; x < BLOCKS; ++x)
					{
						int first = NUM_ROWS * BLOCKS;
						if (isLoop)
						{
							while (first > 0 && (at(column, x, first - 1) & 0x3ff) == 0)
								--first;
						}
						else
						{
							for (int y = (nullptr != groundFrom) ? groundFrom[x] : 0; y < NUM_ROWS * BLOCKS && first == NUM_ROWS * BLOCKS; ++y)
							{
								if (mZone.isGround(at(column, x, y)))
									first = y;
							}
						}
						for (int y = mFirstRow * BLOCKS; y < mLastRow * BLOCKS; ++y)
						{
							uint16_t& block = at(column, x, y);
							if ((block & 0x3ff) != 0)
								continue;
							if (y > first || (isLoop && y == first))
								block = mZone.getBlock(fill, x, (y - mGrid) & (BLOCKS - 1));
							else if (mTheme.mWallpaper >= 0)
								block = mZone.getBlock(mTheme.mWallpaper, x, y % BLOCKS);
						}
						highest = std::max(highest, first);
					}
					// Some variety for what's in the ground
					for (int row = std::max(highest - mGrid, 0) / BLOCKS + 1; row < mLastRow - ((mGrid != 0) ? 1 : 0); ++row)
					{
						bool isPlain = true;
						for (int k = 0; k < BLOCKS * BLOCKS && isPlain; ++k)
							isPlain = (at(column, k % BLOCKS, row * BLOCKS + mGrid + k / BLOCKS) == mZone.getBlock(fill, k % BLOCKS, k / BLOCKS));
						if (!isPlain)
							continue;
						paint(column, row, mRandom.pick(mTheme.mFill));		// More of that later, see "mend"
					}
					int solidFrom = 0;			// Nothing solid over that, for each block from the left
					for (int x = 0; x < PIECE; ++x)
					{
						int ground = -1;
						if (x % BLOCK == 0 && !isLoop)
						{
							solidFrom = 0;
							while (solidFrom < NUM_ROWS * BLOCKS && !mZone.isGround(at(column, x / BLOCK, solidFrom)))
								++solidFrom;
						}
						for (int y = solidFrom; y < NUM_ROWS * BLOCKS && ground < 0 && !isLoop; ++y)
						{
							const int solid = mZone.getSolid(at(column, x / BLOCK, y), x % BLOCK);
							if (solid != 0)
								ground = y * BLOCK + ((solid > 0) ? (BLOCK - solid) : 0);
						}
						mAct.mGround.push_back((int16_t)ground);
					}
					mColumns.push_back(column);
					mRowGrids.push_back(std::vector<uint8_t>((size_t)(NUM_ROWS * BLOCKS), (uint8_t)mGrid));
					++mStreak;
				}

				void addGround(int piece, int above, int row)
				{
					Column column = newColumn();
					paint(column, row, piece);
					paint(column, row - 1, above);
					finish(column);
					for (const Linked& linked : mTheme.mLinked)
					{
						if (linked.mPiece == piece)
							addObject(getX() - PIECE + linked.mX, row * PIECE + mGrid * BLOCK + linked.mY, linked.mType, linked.mSubtype);
						else if (linked.mPiece == above && above != 0)
							addObject(getX() - PIECE + linked.mX, (row - 1) * PIECE + mGrid * BLOCK + linked.mY, linked.mType, linked.mSubtype);
					}
				}
				bool hasLinked(int piece) const
				{
					for (const Linked& linked : mTheme.mLinked)
					{
						if (linked.mPiece == piece && piece != 0)
							return true;
					}
					return false;
				}
				// How many blocks of a piece don't go together with what's there to its left
				int getSeam(int piece, int row)
				{
					if (mColumns.empty() || row < 0 || row >= NUM_ROWS)
						return 0;
					int count = 0;
					for (int y = 0; y < BLOCKS; ++y)
					{
						if (row * BLOCKS + y + mGrid >= NUM_ROWS * BLOCKS)
							break;
						const uint16_t left = at(mColumns.back(), BLOCKS - 1, row * BLOCKS + y + mGrid);
						const uint16_t right = mZone.getBlock(piece, 0, y);
						count += ((left & 0x3ff) != 0 && (right & 0x3ff) != 0 && !mZone.canBeBeside(left, right)) ? 1 : 0;
					}
					return count;
				}
				const Flat* chooseFlat(int height, bool plain = false)		// Plain: nothing on it that's in the way
				{
					if (plain)
					{
						std::vector<const Flat*> flats;
						for (const Flat& flat : mZone.mFlats)
						{
							if (flat.mHeight == height && !hasLinked(flat.mPiece) && !hasLinked(flat.mAbove))
								flats.push_back(&flat);
						}
						if (!flats.empty())
							return mRandom.pick(flats);
					}
					// Only what fits to the one before
					int least = 99, total = 0;
					for (const Flat& flat : mZone.mFlats)
						least = (flat.mHeight == height) ? std::min(least, getSeam(flat.mPiece, getRow())) : least;
					std::vector<const Flat*> flats;
					for (const Flat& flat : mZone.mFlats)
					{
						if (flat.mHeight != height || getSeam(flat.mPiece, getRow()) > least + 1)
							continue;
						flats.push_back(&flat);
						total += flat.mWeight;
					}
					if (total == 0)
						return nullptr;
					int number = mRandom.get(total);
					for (const Flat* flat : flats)
					{
						if ((number -= flat->mWeight) < 0)
							return flat;
					}
					return nullptr;
				}
				inline bool canBeFlat(int height) const
				{
					for (const Flat& flat : mZone.mFlats)
					{
						if (flat.mHeight == height)
							return true;
					}
					return false;
				}
				// Pieces that are steep at one end belong to others that are just as steep there: the way up gets steep, stays like that and
				// gets level again. Otherwise there'd be a sharp tip where they meet
				static bool canFollow(int tilt, int next)	{ return std::abs(tilt - next) <= 10; }
				int getTilt() const		// Of the ground so far, down over its last block; 0 if there's a step or a wall
				{
					const int x = getX() - 1;
					if (mColumns.empty() || x < 16 || ground(x) < 0 || ground(x - 16) < 0)
						return 0;
					const int tilt = ground(x) - ground(x - 16);
					return (std::abs(tilt) > 24) ? 0 : tilt;
				}
				// Is there a way to go on at that height, down to level ground?
				bool canGoOn(int y, int tilt, int depth = 0) const
				{
					const int height = inPiece(y, mGrid);
					if (canFollow(tilt, 0) && canBeFlat(height))
						return true;
					if (depth >= 4)
						return false;
					for (const std::vector<Slope>* slopes : { &mTheme.mSlopes, &mKit.mSteps })
					{
						for (const Slope& slope : *slopes)
						{
							const int next = y + slope.mTo - slope.mFrom;
							if (((slope.mFrom + PIECE) & (PIECE - 1)) == height && next >= getHighest() && next <= getLowest() &&
								canFollow(tilt, mZone.getTilt(slope.mPiece, slope.mAbove, 0)) && canGoOn(next, mZone.getTilt(slope.mPiece, slope.mAbove, PIECE - 17), depth + 1))
								return true;
						}
					}
					return false;
				}
				bool addSlope(int direction, bool isStep = false, bool isLastResort = false)	// 1 is down
				{
					const int tilt = getTilt();
					std::vector<const Slope*> slopes;
					int least = 99;
					for (int pass = 0; pass < 2; ++pass)
					{
						for (const Slope& slope : (isStep ? mKit.mSteps : mTheme.mSlopes))
						{
							const int y = mY + slope.mTo - slope.mFrom;
							if ((slope.mTo - slope.mFrom) * direction <= 0 || ((slope.mFrom + PIECE) & (PIECE - 1)) != getHeight() || y < getHighest() || y > getLowest())
								continue;
							if (!isLastResort && (!canFollow(tilt, mZone.getTilt(slope.mPiece, slope.mAbove, 0)) || !canGoOn(y, mZone.getTilt(slope.mPiece, slope.mAbove, PIECE - 17))))
								continue;
							const int seam = getSeam(slope.mPiece, (inGrid(mY) - slope.mFrom) / PIECE);
							if (pass == 0)
								least = std::min(least, seam);
							else if (seam <= least + 1)
								slopes.push_back(&slope);
						}
					}
					if (slopes.empty())
						return false;
					const Slope& slope = *mRandom.pick(slopes);
					addGround(slope.mPiece, slope.mAbove, (inGrid(mY) - slope.mFrom) / PIECE);
					mY += slope.mTo - slope.mFrom;
					return true;
				}
				void makeFlat()		// Goes on until there can be flat ground
				{
					for (int tries = 0; tries < 8 && (!canBeFlat(getHeight()) || !canFollow(getTilt(), 0)); ++tries)
					{
						const int direction = mRandom.chance(50) ? 1 : -1;
						if (!addSlope(direction) && !addSlope(-direction) && !canBeFlat(getHeight()))
						{
							// A tip is better than no ground at all
							if (!addSlope(direction, false, true))
								addSlope(-direction, false, true);
						}
					}
				}
				void flat(int count = 1, bool plain = false)
				{
					makeFlat();
					const Strip* strip = (count >= 3 && !plain) ? chooseStrip(getHeight()) : nullptr;
					for (int k = 0; k < count; ++k)
					{
						const Flat* flat = chooseFlat(getHeight(), plain);
						if (nullptr == flat)
							return;
						addGround(flat->mPiece, (nullptr == strip) ? flat->mAbove : (k == 0) ? strip->mLeft : (k == count - 1) ? strip->mRight : strip->mMiddle, getRow());
					}
				}
				int getCliff(int least, int most)		// Roughly that high, in 32 pixels each
				{
					const int height = mRandom.pick(mCharacter->mCliffs);
					return std::max(least * 20, std::min(height, most * 48));
				}
				// Something that has been made for this act. It begins right where the ground is, and ends where there can be a flat piece
				int mStreak = 0;		// So many pieces since then that other acts have, too
				bool addWoven(int least, int most, int trend = 0)
				{
					if (nullptr == mWeaver || nullptr == mLoom || mColumns.empty())
						return false;
					most = (most <= 2) ? most : std::max(least + 1, most * mCharacter->mLongest / 6);
					makeFlat();
					const Weaver::Strip* found = mWeaver->getEnd(mColumns.back(), mY, mZone, mTheme);
					if (nullptr == found)
						return false;
					const Weaver::Strip& end = *found;
					const int highest = getHighest() + 8, lowest = getLowest() - 8;
					std::vector<size_t> fitting;
					const auto isFitting = [&](const Weaver::Woven& land)
					{
						const int count = (int)land.mStrips.size() / BLOCKS;
						const int down = getDown(land, end);
						if (trend != 0 && (land.mEnd + down - mY) * trend < 32)
							return false;
						if (down == 9999 || count < least || count > most || land.mTop + down < highest || land.mBottom + down > lowest)
							return false;
						return (land.mUses == 0) ? (mLoom->mColumnsLeft >= count) : (land.mUses < 2);
					};
					for (int pass = 0; pass < 2 && fitting.empty(); ++pass)		// What nobody has seen yet, if there's any
					{
						for (size_t k = 0; k < mLoom->mLand.size(); ++k)
						{
							if (mLoom->mLand[k].mUses == pass && isFitting(mLoom->mLand[k]))
								fitting.push_back(k);
						}
						if (pass == 0 && fitting.size() < 3 && mLoom->mLand.size() < 300 && mLoom->mColumnsLeft >= least && (!mIsIsland || mLoom->mTriesLeft > 0))
						{
							--mLoom->mTriesLeft;
							Weaver::Woven land;
							if (mWeaver->weave(mRandom, end, mY / BLOCK, mGrid, least, most, trend, highest, lowest, *mCharacter, land))
							{
								mLoom->mLand.push_back(land);
								if (isFitting(land))
									fitting.push_back(mLoom->mLand.size() - 1);
							}
						}
					}
					if (fitting.empty())
						return false;
					const size_t index = mRandom.pick(fitting);
					const Weaver::Woven& land = mLoom->mLand[index];
					const int down = getDown(land, end);
					for (size_t first = 0; first < land.mStrips.size(); first += BLOCKS)
					{
						Column column = newColumn();
						for (int x = 0; x < BLOCKS; ++x)
						{
							const Weaver::Strip& strip = mWeaver->mStrips[(size_t)land.mStrips[first + (size_t)x]];
							for (size_t k = 0; k < strip.mBlocks.size(); ++k)
							{
								const int row = land.mRows[first + (size_t)x] + down / BLOCK - strip.mAbove + (int)k;
								if (row >= 0 && row < NUM_ROWS * BLOCKS)
									at(column, x, row) = strip.mBlocks[k];
							}
						}
						finish(column);
					}
					mY = land.mEnd + down;
					mFromLoom.push_back(index);
					mStreak = 0;
					if (mIsIsland == false)
						useLand(index);
					return true;
				}
				bool mIsIsland = false;
				void useLand(size_t index)
				{
					Weaver::Woven& land = mLoom->mLand[index];
					if (land.mUses++ == 0)
						mLoom->mColumnsLeft -= (int)land.mStrips.size() / BLOCKS;
				}
				// How much lower it would be than where it was made, or 9999 if it doesn't go on from there. Always by whole pieces: they're the same ones then
				int getDown(const Weaver::Woven& land, const Weaver::Strip& end) const
				{
					for (const Weaver::Next& next : end.mNext)
					{
						const int down = mY / BLOCK + next.mDown - land.mRows.front();
						if (next.mStrip == land.mStrips.front() && ((down + land.mGrid - mGrid) & (BLOCKS - 1)) == 0)
							return down * BLOCK;
					}
					return 9999;
				}
				// Some ground to go on with: level, or whatever this act has
				void land(int count, int chance = -1)
				{
					if (mRandom.chance((chance >= 0) ? chance : mCharacter->mWoven) && addWoven(2, std::max(4, count + 1)))
						flat(1);
					else
						rest(count);
				}
				const Strip* chooseStrip(int height)
				{
					for (const Strip& strip : mTheme.mStrips)
					{
						if (strip.mHeight == height && mRandom.chance(60))
							return &strip;
					}
					return nullptr;
				}
				// Somewhere to land, or to run a bit; nothing's placed there that needs it to be exactly that long
				void rest(int count = 1)
				{
					if (mStreak + count > 0 && addWoven(1, 2))
						--count;
					if (count > 0)
						flat(count);
				}
				void slope(int direction, int count)
				{
					if (mRandom.chance(95) && addWoven((count + 1) / 2, count + 1, direction))
						return;
					for (int k = 0; k < count; ++k)
					{
						if (!addSlope(direction))
							break;
					}
					makeFlat();
				}

				// Where the lower ground begins at a wall: some zones have a piece for that, and the wall has to be in the row above it
				const Corner* getFoot(int y, bool upwards, int grid) const
				{
					for (const Corner& foot : (!upwards ? mKit.mRightFeet : mIsRamp ? mKit.mRamps : mKit.mLeftFeet))
					{
						if (foot.mHeight == inPiece(y, grid))
							return &foot;
					}
					return nullptr;
				}
				bool canHaveCliff(int high, int low, bool upwards, int grid) const		// The grid is the lower ground's
				{
					const Corner* foot = getFoot(low, upwards, grid);
					if (upwards && mIsRamp)
						return nullptr != foot && high < getRowTop(low, grid) - ((foot->mAbove != 0) ? PIECE : 0);
					if ((upwards ? mKit.mLeftFeet : mKit.mRightFeet).empty())
						return canBeFlat(inPiece(low, grid));
					return nullptr != foot && high < getRowTop(low, grid);
				}
				std::vector<int> shuffleGrids()
				{
					std::vector<int> grids = mGrids;
					for (int k = (int)grids.size() - 1; k > 0; --k)
						std::swap(grids[(size_t)k], grids[(size_t)mRandom.get(k + 1)]);
					return grids;
				}

				// Straight down: "distance" is only about how much
				bool dropDown(int distance)
				{
					// First to where there's a corner for it
					const Corner* corner = nullptr;
					for (int tries = 0; tries < 6 && nullptr == corner; ++tries)
					{
						for (const Corner& one : mTheme.mRightCorners)
							corner = (one.mHeight == getHeight()) ? &one : corner;
						if (nullptr == corner && mTheme.mRightCorners.empty() && canBeFlat(getHeight()))
							break;
						if (nullptr == corner && !addSlope(1) && !addSlope(-1))
							return false;
					}
					if (nullptr == corner && !mTheme.mRightCorners.empty())
						return false;
					int low = -1, lowGrid = 0;
					const std::vector<int> grids = shuffleGrids();
					for (int away = 0; away <= PIECE * 2 && low < 0; away += 16)
					{
						for (int side = -1; side <= 1; side += 2)
						{
							const int one = ((mY + distance + 8) & ~15) + away * side;
							for (const int grid : grids)
							{
								if (one >= mY + 48 && one <= getLowest() && canHaveCliff(mY, one, false, grid))
								{
									low = one;
									lowGrid = grid;
								}
							}
						}
					}
					if (low < 0)
						return false;
					addCliff(mY, mGrid, corner, low, lowGrid, false);
					mY = low;
					mGrid = lowGrid;
					return true;
				}
				bool isOverhanging(const Corner& corner) const		// Over where a ramp's wall is
				{
					for (int k = 0; k < BLOCKS * BLOCKS; ++k)
					{
						if (k % BLOCKS < BLOCKS / 2 && getAnySolid(mZone.getBlock(corner.mPiece, k % BLOCKS, k / BLOCKS), 8) != 0)
							return true;
					}
					return false;
				}
				bool goUpRamp(int distance)
				{
					if (mKit.mRamps.empty())
						return false;
					flat(1, true);
					mIsRamp = true;
					const bool result = goUp(distance, false);
					mIsRamp = false;
					return result;
				}
				bool mIsRamp = false;
				bool goUp(int distance, bool isWithSpring = true)
				{
					makeFlat();
					for (int tries = 0; tries < 6 && !canHaveCliff(0, mY, true, mGrid); ++tries)
					{
						if (!addSlope(1) && !addSlope(-1))
							return false;
					}
					if (!canHaveCliff(0, mY, true, mGrid))
						return false;
					int best = -1, bestGrid = 0;
					const Corner* corner = nullptr;
					const std::vector<int> grids = shuffleGrids();
					for (int y = (std::max(mY - distance, getHighest()) + 15) & ~15; y <= mY - 32 && best < 0; y += 16)
					{
						if (!canHaveCliff(y, mY, true, mGrid))
							break;
						for (const int grid : grids)
						{
							if (mTheme.mLeftCorners.empty())
							{
								if (canBeFlat(inPiece(y, grid)))
								{
									best = y;
									bestGrid = grid;
								}
								continue;
							}
							for (const Corner& one : mTheme.mLeftCorners)
							{
								if (one.mHeight == inPiece(y, grid) && (!mIsRamp || !isOverhanging(one)))
								{
									best = y;
									bestGrid = grid;
									corner = &one;
								}
							}
						}
					}
					if (best < 0)
						return false;
					if (mY - best > STEP && isWithSpring)
					{
						flat(1, true);
						addObject(getX() - 44, mY - 8, SPRING, (mY - best > YELLOW_REACH) ? RED_UP : YELLOW_UP);
					}
					if (mIsRamp)
					{
						Ramp ramp;
						ramp.mX = getX() + PIECE / 2;
						ramp.mTop = best;
						ramp.mBottom = mY;
						mAct.mRamps.push_back(ramp);
						for (int y = mY - 110; y > best - 60; y -= 32)
							ring(ramp.mX - 18, y);
					}
					addCliff(best, bestGrid, corner, mY, mGrid, true);
					mY = best;
					mGrid = bestGrid;
					return true;
				}
				// How many columns of blocks are empty at that side of a piece
				int getEmpty(int piece, bool fromRight) const
				{
					for (int x = 0; x < BLOCKS; ++x)
					{
						for (int y = 0; y < BLOCKS; ++y)
						{
							if ((mZone.getBlock(piece, fromRight ? (BLOCKS - 1 - x) : x, y) & 0x3ff) != 0)
								return x;
						}
					}
					return BLOCKS;
				}
				bool isFill(uint16_t block) const
				{
					for (const uint8_t piece : mTheme.mFill)
					{
						for (int k = 0; k < BLOCKS * BLOCKS; ++k)
						{
							if (((mZone.getBlock(piece, k % BLOCKS, k / BLOCKS) ^ block) & 0x3ff) == 0)
								return true;
						}
					}
					return false;
				}
				// How far a wall can be moved in its piece, with some of the ground next to it
				int getMore(const Corner* corner, bool upwards)
				{
					int room = BLOCKS - (upwards ? mTheme.mLeftWidth : mTheme.mRightWidth);
					if (nullptr != corner)
					{
						room = std::min(room, getEmpty(corner->mPiece, !upwards));
						room = (corner->mAbove != 0) ? std::min(room, getEmpty(corner->mAbove, !upwards)) : room;
					}
					// What's in the ground has to go on behind the wall, and some zones have a pattern there
					if (mTheme.mZone == 3 || mTheme.mZone == 11)
						room = 0;
					else if (mTheme.mZone == 8)
						room = std::min(room, 1);
					else if (mTheme.mZone == 9)
						return (room >= 4 && mRandom.chance(50)) ? 4 : 0;
					return mRandom.get(std::max(room, 0) + 1);
				}
				void addMore(Column& cliff, int more, bool upwards, const Flat* flat, int highRow, int highBlock, int endRow)
				{
					if (more == 0 || nullptr == flat)
						return;
					Column ground = newColumn();
					paint(ground, highRow, flat->mPiece);
					paint(ground, highRow - 1, flat->mAbove);
					for (int row = highRow + 1; row < endRow && row < NUM_ROWS; ++row)
						paint(ground, row, mTheme.mFill.front());
					for (int k = 0; k < NUM_ROWS * BLOCKS * BLOCKS; ++k)
					{
						const int x = k % BLOCKS;
						const int from = x + (upwards ? more : -more);
						if (from < 0 || from >= BLOCKS)
							continue;
						// What's in the ground behind the wall stays where it always is
						const uint16_t block = at(cliff, from, k / BLOCKS);
						if (k / BLOCKS < highBlock || !isFill(block))
							at(ground, x, k / BLOCKS) = block;
						else
							at(ground, x, k / BLOCKS) = mZone.getBlock(mTheme.mFill.front(), x, (k / BLOCKS - mGrid) & (BLOCKS - 1));
					}
					cliff.swap(ground);
				}
				void addCliff(int high, int highGrid, const Corner* corner, int low, int lowGrid, bool upwards)
				{
					const int before = mGrid;
					mGrid = lowGrid;
					// The wall ends where the lower ground is
					const int wall = upwards ? mTheme.mLeftWall : mTheme.mRightWall;
					const int wallWidth = upwards ? mTheme.mLeftWidth : mTheme.mRightWidth;
					const int highRow = (high - highGrid * BLOCK) / PIECE;
					const int lowRow = (low - lowGrid * BLOCK) / PIECE;
					const int highBlock = high / BLOCK;
					const Corner* foot = getFoot(low, upwards, lowGrid);
					// It isn't always at the same place in its piece: with that many blocks of the higher ground
					int more = 0;
					const Flat* next = mIsRamp ? nullptr : chooseFlat(inPiece(high, highGrid), true);
					const Flat* lowFlat = chooseFlat(inPiece(low, lowGrid), true);
					if (nullptr != next && nullptr != lowFlat)
						more = getMore(corner, upwards);
					const auto isShifted = [&](int x)	{ return more == 0 || (upwards ? (x + more < BLOCKS) : (x >= more)); };
					const int move = upwards ? more : -more;
					Column column = newColumn();
					if (nullptr != foot && more == 0)
					{
						paint(column, lowRow, foot->mPiece);
						paint(column, lowRow - 1, foot->mAbove);
					}
					else if (nullptr != lowFlat)
					{
						paint(column, lowRow, lowFlat->mPiece);
						for (int k = 0; k < BLOCKS * BLOCKS * 2 && nullptr != foot; ++k)
						{
							// Without its own level ground
							const int x = k % BLOCKS, y = (lowRow - 1) * BLOCKS + lowGrid + k / BLOCKS;
							const uint16_t block = (k < BLOCKS * BLOCKS) ? ((foot->mAbove != 0) ? mZone.getBlock(foot->mAbove, x, k / BLOCKS) : (uint16_t)0) : mZone.getBlock(foot->mPiece, x, k / BLOCKS - BLOCKS);
							const int to = x - move;
							if (to < 0 || to >= BLOCKS || y < 0 || y >= NUM_ROWS * BLOCKS || (upwards ? (BLOCKS - 1 - x) : x) >= wallWidth)
								continue;
							if ((block & 0x3ff) != 0)
								at(column, to, y) = block;
						}
					}
					mGrid = highGrid;
					Column cliff = newColumn();
					// With another grid, the land down there doesn't go on in the same way: the wall is in between, all the way down
					const bool isDeep = (highGrid != lowGrid && mTheme.mZone != 5 && mTheme.mZone != 7);
					for (int row = highRow; row <= (isDeep ? mLastRow : low / PIECE) && row < NUM_ROWS; ++row)
						paint(cliff, row, wall);
					for (int y = 0; y < highBlock; ++y)
					{
						for (int x = 0; x < BLOCKS; ++x)
							at(cliff, x, y) = 0;
					}
					// Its top
					const Flat* flat = (nullptr == corner) ? chooseFlat(inPiece(high, highGrid)) : nullptr;
					const int piece = (nullptr != corner) ? corner->mPiece : (nullptr != flat) ? flat->mPiece : 0;
					paint(cliff, highRow, piece, (nullptr != corner) ? BLOCKS : mTheme.mCornerWidth, upwards);
					if (nullptr != corner)
						paint(cliff, highRow - 1, corner->mAbove);
					addMore(cliff, more, upwards, next, highRow, highBlock, isDeep ? mLastRow : (low / PIECE + 1));
					// Decoration of the lower ground isn't seen through the wall
					int groundFrom[BLOCKS] = {};
					for (int x = 0; x < BLOCKS; ++x)
					{
						const bool isGround = !isShifted(x);
						const bool isWall = (upwards ? (BLOCKS - 1 - x) : x) < wallWidth + more;
						groundFrom[x] = isWall ? 0 : std::max(low / BLOCK - 1, 0);		// There's nothing but air below an overhanging edge
						for (int y = 0; y < NUM_ROWS * BLOCKS; ++y)
						{
							const bool isInFoot = (nullptr != foot && !isGround && y >= lowRow * BLOCKS + lowGrid);
							if (isInFoot && (!isDeep || y < (lowRow + 1) * BLOCKS + lowGrid))
								continue;
							if (isWall && isDeep && y > low / BLOCK && y < mLastRow * BLOCKS)
								at(column, x, y) = at(cliff, x, y);
							else if (isInFoot)
								continue;
							else if (isWall && y > low / BLOCK)
								at(column, x, y) = 0;			// It's all the same land down there
							else if ((at(cliff, x, y) & 0x3ff) != 0 || (isWall && y >= highBlock))
								at(column, x, y) = at(cliff, x, y);
						}
					}
					mGrid = lowGrid;
					finish(column, false, groundFrom);
					mGrid = before;
				}

				void addLoop(const Loop& loop)
				{
					const int row = (inGrid(mY) - loop.mFrom) / PIECE - loop.mGroundRow;
					const int x = getX();
					const int top = (row + loop.mGroundRow) * PIECE + mGrid * BLOCK;
					for (int k = 0; k < loop.mColumns; ++k)
					{
						Column column = newColumn();
						int firstFill = NUM_ROWS;
						for (int y = 0; y < 3; ++y)
						{
							paint(column, row + y, (loop.mPieces[y][k] == FILL) ? mRandom.pick(mTheme.mFill) : loop.mPieces[y][k]);
							if (loop.mPieces[y][k] == FILL && firstFill == NUM_ROWS)
								firstFill = row + y;
						}
						int fills[BLOCKS];
						for (int x = 0; x < BLOCKS; ++x)
						{
							fills[x] = NUM_ROWS * BLOCKS;
							while (fills[x] > 0 && (at(column, x, fills[x] - 1) & 0x3ff) == 0)
								--fills[x];
							fills[x] = std::min(fills[x], firstFill * BLOCKS + mGrid);
						}
						finish(column, true);
						for (int x = 0; x < BLOCKS; ++x)
							fillBelow((int)mColumns.size() - 1, x, fills[x]);
					}
					for (const LoopObject& swapper : loop.mSwappers)
					{
						if (swapper.mSubtype != 0)
							addObject(x + swapper.mX, top + swapper.mY, PATH_SWAPPER, swapper.mSubtype);
					}
					mY += loop.mTo - loop.mFrom;
				}

				// A loop's ways out are thin and slanted, and the ground below them comes in whole blocks: so there's some of it behind them, too
				void fillBelow(int column, int x, int firstRow)
				{
					const Column& blocks = mColumns[(size_t)column];
					for (int y = firstRow - 1; y >= 0 && y >= firstRow - 4; --y)
					{
						const uint16_t block = blocks[(size_t)(x + y * BLOCKS)];
						if ((block & 0x3ff) == 0)
							return;
						Behind behind;
						behind.mX = (int16_t)(column * BLOCKS + x);
						behind.mY = (int16_t)y;
						behind.mBlock = (uint16_t)(mZone.getBlock(mTheme.mFill.front(), x, (y - mGrid) & (BLOCKS - 1)) & 0x0fff);
						bool isGround = false;
						for (int k = 0; k < BLOCK; ++k)
						{
							const int solid = getAnySolid(block, k);
							behind.mTop[k] = (uint8_t)((solid > 0) ? (BLOCK - solid) : 0);
							isGround = isGround || solid != 0;
						}
						if (isGround)
						{
							// Where the ground is in the block below already, there's only air in this one
							for (int k = 0; k < BLOCK; ++k)
							{
								if (getAnySolid(block, k) == 0)
									behind.mTop[k] = BLOCK;
							}
						}
						mAct.mBehind.push_back(behind);
						if (isGround)
							return;
					}
				}

				// From the surface of a platform down to its lower side: there has to be some air between that and the ground
				int mThickness = 0;
				int getThickness()
				{
					if (mThickness != 0)
						return mThickness;
					mThickness = BLOCK;
					const auto measure = [&](int piece, int height, int firstRow, int lastRow)
					{
						for (int row = firstRow; row <= lastRow; ++row)
						{
							for (int x = 0; x < BLOCKS; ++x)
							{
								if ((mZone.getBlock(piece, x, row) & 0x3ff) != 0)
									mThickness = std::max(mThickness, (row + 1) * BLOCK - (height & ~15));
							}
						}
					};
					for (const Platform& platform : mTheme.mPlatforms)
					{
						measure(platform.mPiece, platform.mHeight, platform.mFirstRow, platform.mLastRow);
						for (int end : { (int)mKit.mLeftEnd, (int)mKit.mRightEnd })
						{
							if (end != 0)
								measure(end, platform.mHeight, 0, BLOCKS - 1);
						}
					}
					return mThickness;
				}
				inline bool isThickPlatform()  { return getThickness() > 48; }		// Too thick for one that can be reached with a jump

				// Over ground that's already there; both in whole pieces from the left
				void addPlatform(int column, int count, int y)
				{
					y &= ~15;
					// Some ends have a dip in their other half
					const auto isLevelPiece = [&](int piece, int row)
					{
						for (int x = 0; x < BLOCKS; ++x)
						{
							if (!mZone.isGround(mZone.getBlock(piece, x, row)))
								return false;
						}
						return true;
					};
					// The ends only belong to the ends. In between, there's one of the others; or the inner halves of both ends, if there are none
					std::vector<const Platform*> middles;
					for (const Platform& platform : mTheme.mPlatforms)
					{
						if (platform.mPiece != mKit.mLeftEnd && platform.mPiece != mKit.mRightEnd)
							middles.push_back(&platform);
					}
					const bool areOnlyEnds = middles.empty();
					const Platform& anyPlatform = mTheme.mPlatforms.front();
					const int firstBlock = y / BLOCK - anyPlatform.mHeight / BLOCK;
					enum class Half { MIDDLE, LEFT_END, RIGHT_END };
					// Calls back for each of its blocks
					const auto forEachBlock = [&](int x, Half half, const Platform& platform, const auto& function)
					{
						int piece = platform.mPiece, from = x;
						uint16_t turned = 0;
						if (half == Half::LEFT_END)
						{
							piece = mKit.mLeftEnd;
							if (mKit.mLeftEnd == mKit.mRightEnd)
							{
								from = BLOCKS / 2 - 1 - x;
								turned = 0x400;
							}
							else if (mKit.mAreHalves)
								from = x + BLOCKS / 2;
						}
						else if (half == Half::RIGHT_END)
						{
							piece = mKit.mRightEnd;
							from = mKit.mAreHalves ? (x - BLOCKS / 2) : x;
						}
						else if (areOnlyEnds)
							piece = (x < BLOCKS / 2) ? mKit.mRightEnd : mKit.mLeftEnd;
						const bool isEnd = (piece != platform.mPiece || areOnlyEnds);
						const int first = firstBlock + anyPlatform.mHeight / BLOCK - platform.mHeight / BLOCK;
						bool onTop = true;
						for (int row = (isEnd ? 0 : platform.mFirstRow); row <= (isEnd ? (BLOCKS - 1) : platform.mLastRow); ++row)
						{
							const uint16_t block = mZone.getBlock(piece, from, row);
							if ((block & 0x3ff) == 0 || first + row < 0)
								continue;
							const bool isTop = onTop && (isEnd || row >= platform.mHeight / BLOCK) && mZone.isGround(block);
							onTop = onTop && !isTop;
							function(first + row, (uint16_t)(((block & 0x0fff) ^ turned) | (isTop ? 0x5000 : 0)));		// Only from above, on both paths
						}
					};
					// Right next to another one at the same height: they become one, without an end in between
					const auto join = [&](int neighbor, Half half)
					{
						if (neighbor < 0 || neighbor >= (int)mColumns.size() || mKit.mLeftEnd == 0 || mKit.mRightEnd == 0)
							return false;
						Column& target = mColumns[(size_t)neighbor];
						const int from = (half == Half::LEFT_END) ? 0 : (BLOCKS / 2);
						bool isSame = true;
						for (int x = from; x < from + BLOCKS / 2; ++x)
							forEachBlock(x, half, anyPlatform, [&](int row, uint16_t block)  { isSame = isSame && (at(target, x, row) == block); });
						if (!isSame)
							return false;
						for (int x = from; x < from + BLOCKS / 2; ++x)
						{
							forEachBlock(x, half, anyPlatform, [&](int row, uint16_t)  { at(target, x, row) = 0; });
							forEachBlock(x, Half::MIDDLE, areOnlyEnds ? anyPlatform : *middles.front(), [&](int row, uint16_t block)  { at(target, x, row) = block; });
						}
						return true;
					};
					const bool isLeftJoined = join(column - 1, Half::RIGHT_END);
					const bool isRightJoined = join(column + count, Half::LEFT_END);
					for (int k = 0; k < count; ++k)
					{
						if (column + k < 0 || column + k >= (int)mColumns.size())
							return;
						const Platform& platform = areOnlyEnds ? anyPlatform : *middles[(size_t)mRandom.get((int)middles.size())];
						Column& target = mColumns[(size_t)(column + k)];
						for (int x = 0; x < BLOCKS; ++x)
						{
							// Which piece this comes from: all of them have their surface at the same height
							const bool isLeft = (x < BLOCKS / 2);
							Half half = Half::MIDDLE;
							if (mKit.mLeftEnd != 0 && k == 0 && (isLeft || (count > 1 && !mKit.mAreHalves)))
								half = (isLeft && isLeftJoined) ? Half::MIDDLE : Half::LEFT_END;
							else if (mKit.mRightEnd != 0 && k == count - 1 && (!isLeft || (count > 1 && !mKit.mAreHalves && (mTheme.mZone != 9 || isLevelPiece(mKit.mRightEnd, platform.mHeight / BLOCK)))))
								half = (!isLeft && isRightJoined) ? Half::MIDDLE : Half::RIGHT_END;
							forEachBlock(x, half, platform, [&](int row, uint16_t block)  { at(target, x, row) = block; });
						}
					}
				}

				// ----- What's on the ground -----

				inline int ground(int x) const
				{
					const std::vector<int16_t>& heights = (nullptr != mOn) ? *mOn : mAct.mGround;
					return (x >= 0 && x < (int)heights.size()) ? heights[(size_t)x] : -1;
				}
				// ----- Sandopolis: moving sand -----

				bool goToHeight(int height)		// The nearest slopes that lead there
				{
					makeFlat();
					for (int tries = 0; tries < 8 && getHeight() != height; ++tries)
					{
						const int direction = (tries < 6) ? 1 : -1;
						if (!addSlope(direction) && !addSlope(-direction))
							return false;
						makeFlat();
					}
					return (getHeight() == height);
				}
				// It's as deep as the ground beside it is thick; there's a floor, and whatever has been lost in there
				bool addPool(int count)
				{
					if (mGrid != 0 || !goToHeight(64) || mY / PIECE + 3 >= NUM_ROWS)		// (Here and with the slides: the game knows these pieces by their numbers)
						return false;
					const int row = mY / PIECE;
					const auto addColumn = [&](int upper, int lower)
					{
						Column column = newColumn();
						paint(column, row, upper);
						paint(column, row + 1, lower);
						finish(column);
					};
					addColumn(0x1e, 0x26);
					Pool pool;
					pool.mFromX = getX();
					for (int k = 0; k < count; ++k)
						addColumn(0x24, 0x38);
					pool.mToX = getX();
					pool.mSurface = mY;
					pool.mBottom = row * PIECE + PIECE + 64;
					addColumn(0x1f, 0x27);
					mAct.mPools.push_back(pool);
					const int middle = (pool.mFromX + pool.mToX) / 2;
					for (int k = 0; k < 2; ++k)
						addObject(middle, row * PIECE + 112 + k * 64, 0x38, (uint8_t)(0xc0 | (count * 8)));
					if (count >= 3)
						addObject(middle, row * PIECE + 92, 0x95, 0x00, mRandom.chance(50));		// A sandworm
					if (mRandom.chance(55))
					{
						const int x = pool.mFromX + mRandom.between(1, count * 2 - 1) * 64;
						if (mRandom.chance(40))
							reward(x, pool.mBottom);
						else
							ringGroup(x, pool.mBottom - 24, 90, 60, (1u << (int)RingGroup::Kind::ROW) | (1u << (int)RingGroup::Kind::BLOCK));
					}
					else
						ringsInTheAir(middle, mY - 64, count * PIECE - 60);
					keepOpen(pool.mFromX - 30, pool.mToX + 30, mY - 150, pool.mBottom + 16);
					return true;
				}
				// ----- Pits -----

				const Pit* getPit(int x) const
				{
					for (const Pit& pit : mAct.mPits)
					{
						if (x >= pit.mFromX && x < pit.mToX && pit.mIsBottomless)
							return &pit;
					}
					return nullptr;
				}
				bool addPit(Pit::Shape shape = Pit::Shape::GAP, int land = 2)
				{
					if (mTheme.mRightCorners.empty() || mTheme.mLeftCorners.empty())
						return false;
					flat(land, true);
					const Corner* corner = nullptr;
					for (int tries = 0; tries < 6 && nullptr == corner; ++tries)
					{
						for (const Corner& one : mTheme.mRightCorners)
							corner = (one.mHeight == getHeight()) ? &one : corner;
						if (nullptr == corner && !addSlope(1) && !addSlope(-1))
							return false;
					}
					if (nullptr == corner)
						return false;
					const int row = getRow();
					const Corner* other = nullptr;
					int otherRow = 0;
					const bool isChasm = (shape == Pit::Shape::CHASM);
					for (int k = isChasm ? 0 : -1; k <= (isChasm ? 2 : 1); ++k)
					{
						for (const Corner& one : mTheme.mLeftCorners)
						{
							const int y = (row + k) * PIECE + mGrid * BLOCK + one.mHeight;
							if ((isChasm ? (y - mY >= 90 && y - mY <= 250) : (std::abs(y - mY) <= 48)) && y <= getLowest() && (nullptr == other || std::abs(y - mY) < std::abs(otherRow * PIECE + mGrid * BLOCK + other->mHeight - mY)))
							{
								other = &one;
								otherRow = row + k;
							}
						}
					}
					if (nullptr == other)
						return false;
					const int startX = getX();
					const auto addSide = [&](const Corner& one, int firstRow, int wall, bool upwards)
					{
						Column column = newColumn();
						for (int k = firstRow + 1; k < NUM_ROWS; ++k)
							paint(column, k, wall);
						paint(column, firstRow, one.mPiece);
						paint(column, firstRow - 1, one.mAbove);
						const Flat* flat = chooseFlat(one.mHeight, true);
						const int more = (nullptr != flat) ? getMore(&one, upwards) : 0;
						addMore(column, more, upwards, flat, firstRow, firstRow * BLOCKS + mGrid + one.mHeight / BLOCK, NUM_ROWS);
						int groundFrom[BLOCKS];
						for (int x = 0; x < BLOCKS; ++x)
							groundFrom[x] = ((upwards ? (BLOCKS - 1 - x) : x) < more + (upwards ? mTheme.mLeftWidth : mTheme.mRightWidth)) ? 0 : NUM_ROWS * BLOCKS;		// Only air below an overhanging edge
						finish(column, false, groundFrom);
					};
					addSide(*corner, row, mTheme.mRightWall, false);
					const int left = getX();
					addSide(*other, otherRow, mTheme.mLeftWall, true);
					// How wide would it be without anything in between?
					int gap = 0;
					for (int x = startX; x < getX(); ++x)
						gap += (mAct.mGround[(size_t)x] < 0) ? 1 : 0;
					if (shape == Pit::Shape::LEDGE && mY + 170 > NUM_ROWS * PIECE - 48)
						shape = Pit::Shape::GAP;		// No room for that
					const int steps = mRandom.between(1, 2);
					const int more = isChasm ? mRandom.between(4, 6) : (shape == Pit::Shape::STEPS) ? (steps * 2 + 1) : (shape == Pit::Shape::BALLOONS) ? mRandom.between(3, 4) : (shape == Pit::Shape::LEDGE) ? 2 : (gap < 150) ? 1 : 0;
					const int firstMore = (int)mColumns.size() - 1;
					if (more > 0)
					{
						const Column last = mColumns.back();
						mColumns.pop_back();
						mRowGrids.pop_back();
						mAct.mGround.resize((size_t)left);
						for (int k = 0; k < more; ++k)
						{
							Column nothing = newColumn();
							finish(nothing);		// With its ground
						}
						mColumns.push_back(last);
						mRowGrids.push_back(std::vector<uint8_t>((size_t)(NUM_ROWS * BLOCKS), (uint8_t)mGrid));
						mAct.mGround.resize(mAct.mGround.size() + PIECE, -1);
						for (int x = 0; x < PIECE; ++x)
						{
							int ground = -1;
							for (int y = 0; y < NUM_ROWS * BLOCKS && ground < 0; ++y)
							{
								const uint16_t block = last[(size_t)(x / BLOCK + y * BLOCKS)];
								const int solid = mZone.isGround(block) ? mZone.getSolid(block, x % BLOCK) : 0;
								if (solid != 0)
									ground = y * BLOCK + ((solid > 0) ? (BLOCK - solid) : 0);
							}
							mAct.mGround[(size_t)(getX() - PIECE + x)] = (int16_t)ground;
						}
					}
					Pit pit;
					pit.mShape = shape;
					pit.mSurface = mY;
					pit.mFromX = startX;
					pit.mToX = getX();
					while (pit.mFromX < getX() && mAct.mGround[(size_t)pit.mFromX] >= 0)
						++pit.mFromX;
					while (pit.mToX > pit.mFromX && mAct.mGround[(size_t)pit.mToX - 1] >= 0)
						--pit.mToX;
					mAct.mPits.push_back(pit);
					mY = otherRow * PIECE + mGrid * BLOCK + other->mHeight;
					const int middle = (pit.mFromX + pit.mToX) / 2;
					if (shape == Pit::Shape::STEPS)
					{
						for (int k = 0; k < steps; ++k)
						{
							const int column = firstMore + 1 + k * 2;
							const int y = (std::min(pit.mSurface, mY) - 16 * mRandom.between(0, 2) * ((k & 1) ? 1 : -1)) & ~15;
							addPlatform(column, 1, y);
							ring(column * PIECE + PIECE / 2 - 12, y - 24);
							ring(column * PIECE + PIECE / 2 + 12, y - 24);
						}
					}
					else if (shape == Pit::Shape::BALLOONS)
					{
						const int count = std::max(2, (pit.mToX - pit.mFromX - 80) / 112);
						for (int k = 0; k < count; ++k)
						{
							const int x = pit.mFromX + (pit.mToX - pit.mFromX) * (k * 2 + 1) / (count * 2);
							const int y = std::min(pit.mSurface, mY) + ((k & 1) ? 12 : -8);
							bounce(-1, x, y);
							ring(x, y - 92);
						}
					}
					else if (shape == Pit::Shape::LEDGE)
					{
						// Not that bottomless: a few rings on the way down, a spring to get out again
						const int low = (pit.mSurface + 150) & ~15;
						const bool isLeft = mRandom.chance(50);
						addPlatform(firstMore, 2, low);
						const int ledgeX = (firstMore + 1) * PIECE;
						addObject(ledgeX + (isLeft ? -84 : 84), low - 8, SPRING, YELLOW_UP);
						reward(ledgeX + (isLeft ? 72 : -72), low);
						reward(ledgeX + (isLeft ? 28 : -28), low);
						for (int k = 0; k < 3; ++k)
							ring(ledgeX, pit.mSurface + 14 + k * 28);
						++mAct.mTreasures;
					}
					else if (isChasm && pit.mSurface + 180 < NUM_ROWS * PIECE - 48)
					{
						// Whoever jumps past the hook gets a second chance
						const int low = (pit.mSurface + 176) & ~15;
						addPlatform(firstMore, 2, low);
						addObject((firstMore + 1) * PIECE - 84, low - 8, SPRING, YELLOW_UP);
					}
					if (shape == Pit::Shape::GAP || shape == Pit::Shape::LEDGE)
						ringsInTheAir(middle, pit.mSurface - 72, pit.mToX - pit.mFromX);
					keepOpen(pit.mFromX - 30, pit.mToX + 30, pit.mSurface - 190, NUM_ROWS * PIECE);
					return true;
				}
				// "Jump in!" says the sign
				bool addTrap()
				{
					if (!mTheme.mHasSpikes || mY + 230 > getLowest())
						return false;
					flat(2, true);
					const int startX = getX();
					Pit pit;
					pit.mIsBottomless = false;
					pit.mIsHonest = mRandom.chance(25);
					if (!dropDown(224))
						return false;
					pit.mFromX = startX;
					while (pit.mFromX < getX() - 2 && (mAct.mGround[(size_t)pit.mFromX] < 0 || mAct.mGround[(size_t)pit.mFromX + 1] - mAct.mGround[(size_t)pit.mFromX] < 40))
						++pit.mFromX;
					++pit.mFromX;
					pit.mSurface = mAct.mGround[(size_t)pit.mFromX - 24];
					pit.mSignX = pit.mFromX - 92;
					pit.mSignY = mAct.mGround[(size_t)pit.mSignX];
					const int bottom = mY;
					flat(1, true);
					if (!goUp(bottom - pit.mSurface))
						return false;
					pit.mToX = getX() - 1;
					while (pit.mToX > pit.mFromX && mAct.mGround[(size_t)pit.mToX] < bottom - 40)
						--pit.mToX;
					int springX = pit.mToX;
					for (const Object& object : mAct.mObjects)
					{
						if (object.mType == SPRING && object.mX > pit.mFromX && object.mX < pit.mToX)
							springX = object.mX;
					}
					for (int x = pit.mFromX + 24; x < springX - 56; x += pit.mIsHonest ? 56 : 32)
					{
						if (std::abs(ground(x) - bottom) > 6)
							continue;
						if (pit.mIsHonest)
							reward(x + 12, ground(x));
						else
							addObject(x + 8, getLowestGround(x - 8, x + 23) - mSpikesUp, SPIKES, 0);
					}
					if (pit.mToX - pit.mFromX > 230 && !isThickPlatform())
						addPlatform((pit.mFromX + pit.mToX) / 2 / PIECE, 1, pit.mSurface);
					mAct.mPits.push_back(pit);
					keepOpen(pit.mSignX - 40, pit.mToX + 20, pit.mSurface - 150, bottom + 10);
					return true;
				}
				// Down on a slide where the sand pulls everybody along. The game knows it by the numbers of its pieces, see "makeLayout"
				void paintSlide(Column& column, int row, int piece)
				{
					paint(column, row, piece);
					for (int k = 0; k < BLOCKS * BLOCKS; ++k)
					{
						// These are its underside, but here's more land below it
						uint16_t& block = at(column, k % BLOCKS, row * BLOCKS + k / BLOCKS);
						const int number = block & 0x3ff;
						if ((number >= 0xc7 && number <= 0xc9) || (number >= 0x38 && number <= 0x3b) || number == 0x74 || number == 0x75)
							block = 0;
					}
				}
				bool addSandSlide(int count)		// Each one is one piece deep, and two of them wide
				{
					if (mGrid != 0 || !goToHeight(64))
						return false;
					count = std::min(count, (getLowest() - mY) / PIECE);
					if (count < 2)
						return false;
					const int startX = getX();
					addGround(0x76, 0, mY / PIECE);
					for (int k = 0; k < count; ++k)
					{
						Column upper = newColumn();
						paint(upper, mY / PIECE, 0x77);
						paintSlide(upper, mY / PIECE + 1, 0x7f);
						finish(upper);
						Column lower = newColumn();
						paintSlide(lower, mY / PIECE + 1, 0x7e);
						finish(lower);
						mY += PIECE;
					}
					addGround(0x6c, 0, mY / PIECE);
					for (int x = startX + 200; x < getX() - 200; x += 300)
						ringLine(x, 4);
					keepOpen(startX, getX(), mY - count * PIECE - 60, mY + 60);
					++mAct.mSlides;
					return true;
				}
				void paintSand(int left, int fromY, int toY)		// 64 pixels wide
				{
					static const uint16_t BLOCKS_OF_SAND[4] = { 0x0857, 0x0858, 0x0c58, 0x0c57 };
					for (int y = fromY / BLOCK; y < toY / BLOCK; ++y)
					{
						for (int k = 0; k < 4; ++k)
							blockAt(left / BLOCK + k, y) = BLOCKS_OF_SAND[(k + ((y & 1) ? 2 : 0)) % 4];
					}
					// Where it comes out of the ground or falls onto it
					static const uint16_t FEET[2][4] = { { 0x50dd, 0x50de, 0x50dd, 0x50de }, { 0x50e0, 0x50e1, 0x50e0, 0x50e1 } };
					for (int row = 0; row < 2; ++row)
					{
						for (int k = 0; k < 4; ++k)
						{
							uint16_t& block = blockAt(left / BLOCK + k, toY / BLOCK + row);
							const int number = block & 0x3ff;
							if (number == ((row == 0) ? 1 : 3) || number == ((row == 0) ? 2 : 4))
								block = FEET[row][k];
						}
					}
				}
				inline uint16_t& blockAt(int x, int y)	{ return at(mColumns[(size_t)(x / BLOCKS)], x % BLOCKS, y); }
				// Up from the ground to the left of an island, like a fountain
				bool addRisingSand(int layer, int edge, int surface)
				{
					const int left = ((edge - 76) / BLOCK) * BLOCK;
					const int floor = getFloor(layer, left - 8, left + 72, 0);
					const int total = floor - surface;
					if (floor < 0 || (floor & (BLOCK - 1)) != 0 || total < 140 || total > 800 || !isOpen(left - 6, left + 70, surface - 112, floor - 24))
						return false;
					const int top = (surface - 8) & ~15;
					paintSand(left, top, floor);
					static const uint16_t TOP[4] = { 0x00e2, 0x00e3, 0x00e2, 0x00e3 };
					for (int k = 0; k < 4; ++k)
						blockAt(left / BLOCK + k, top / BLOCK) = TOP[k];
					addSandObject(left + 32, top - 16, floor, true);
					for (int y = floor - 120; y > surface + 20; y -= 96)
						ring(left + 32, y);
					keepOpen(left - 16, left + 80, surface - 112, floor);
					return true;
				}
				void addSandObject(int x, int top, int bottom, bool isRising)
				{
					const int half = std::min((bottom - top + 15) / 16, 63);
					addObject(x, bottom - half * 8, 0x38, (uint8_t)(0x80 | half));
					mAct.mObjects.back().mIsUpsideDown = isRising;
				}
				// Out of the underside of an island, down to whatever is below it
				void addSandfalls()
				{
					int last = 0;
					for (int x = 704; x < getX() - 900; x += BLOCK)
					{
						if (x < last + 1300 || !mRandom.chance(25))
							continue;
						for (int layer = 0; layer < 2; ++layer)
						{
							const std::vector<int16_t>& undersides = mAct.mUnderside[layer];
							const int underside = undersides[(size_t)x + 32];
							if (underside < 0 || (underside & (BLOCK - 1)) != 0 || underside - mAct.mSurface[layer][(size_t)x + 32] < 80)
								continue;
							bool isFine = true;
							for (int k = -24; k < 88 && isFine; k += 4)
								isFine = (undersides[(size_t)(x + k)] == underside && mAct.mSurface[layer][(size_t)(x + k)] >= 0);
							for (int k = 0; k < 4 && isFine; ++k)
								isFine = ((blockAt(x / BLOCK + k, underside / BLOCK - 1) & 0xf000) == 0xa000 && (blockAt(x / BLOCK + k, underside / BLOCK) & 0x3ff) == 0);		// Not where a pillar is
							const int floor = isFine ? getFloor(layer, x - 8, x + 72, 0) : -1;
							if (floor < 0 || (floor & (BLOCK - 1)) != 0 || floor - underside < 128 || floor - underside > 640 || !isOpen(x - 8, x + 72, underside + 8, floor - 24))
								continue;
							static const uint16_t SPOUT[3][4] = { { 0x08e8, 0x08e9, 0x08e8, 0x08e9 }, { 0xa8e6, 0xa8e7, 0xa8e4, 0xa8e5 }, { 0xa8e4, 0xa8e5, 0xa8e6, 0xa8e7 } };
							for (int row = 0; row < 3; ++row)
							{
								for (int k = 0; k < 4; ++k)
									blockAt(x / BLOCK + k, underside / BLOCK - 3 + row) = SPOUT[row][k];
							}
							paintSand(x, underside, floor);
							addSandObject(x + 32, underside, floor, false);
							keepOpen(x - 20, x + 84, underside, floor);
							++mAct.mSandfalls;
							last = x;
							break;
						}
					}
				}

				const int mSpikesUp = isPainted(mTheme) ? 16 : mTheme.mSpikesUp;		// The zones' own surfaces are drawn a bit higher or lower than they are; the painted ones aren't
				int getLowestGround(int from, int to) const		// Where something that wide doesn't float at either end
				{
					int y = ground(from);
					for (int x = from + 1; x <= to; ++x)
						y = std::max(y, ground(x));
					return y;
				}
				bool isWithoutSteps(int from, int to) const		// Slopes are fine
				{
					for (int x = from; x < to; x += 2)
					{
						if (std::abs(ground(x) - ground(x + 2)) > 8)
							return false;
					}
					return true;
				}
				bool isLevel(int from, int to, int tolerance = 4) const
				{
					const int y = ground(from);
					for (int x = from; x <= to; x += 4)
					{
						if (y < 0 || ground(x) < 0 || std::abs(ground(x) - y) > tolerance)
							return false;
					}
					return true;
				}
				void addObject(int x, int y, uint8_t type, uint8_t subtype, bool flipped = false)
				{
					Object object;
					object.mX = x;
					object.mY = y;
					object.mType = type;
					object.mSubtype = subtype;
					object.mFlipped = flipped;
					mAct.mObjects.push_back(object);
				}
				struct LoopArea
				{
					const std::vector<int16_t>* mOn = nullptr;
					int mFromX = 0, mToX = 0;
				};
				std::vector<LoopArea> mLoopAreas;		// Of the upper routes: nothing gets into the way there
				void attraction(Attraction::Kind kind, int x)
				{
					Attraction attraction;
					attraction.mKind = kind;
					attraction.mX = x;
					mAct.mAttractions.push_back(attraction);
					static const int WIDTH[4] = { 100, 80, 80, 180 };		// Springs and everything else on the way up stay out of it
					keepOpen(x - WIDTH[(int)kind], x + WIDTH[(int)kind], ground(x) - 150, ground(x) - 4);
				}
				bool isFree(int x, int distance) const
				{
					for (const Attraction& attraction : mAct.mAttractions)
					{
						static const int SPACE[4] = { 60, 90, 190, 210 };
						if (std::abs(attraction.mX - x) < SPACE[(int)attraction.mKind] && (nullptr == mOn || std::abs(ground(attraction.mX) - ground(x)) < 160))
							return false;
					}
					for (const LoopArea& area : mLoopAreas)
					{
						if (area.mOn == mOn && x > area.mFromX - 70 && x < area.mToX + 70)
							return false;
					}
					for (const Object& object : mAct.mObjects)
					{
						if (std::abs(object.mX - x) < distance && object.mType != PATH_SWAPPER && (nullptr == mOn || std::abs(object.mY - ground(x)) < 160))
							return false;
					}
					for (const Guest& guest : mAct.mGuests)
					{
						if (std::abs(guest.mX - x) < distance && (nullptr == mOn || std::abs(guest.mY - ground(x)) < 160))
							return false;
					}
					for (const Visitor& visitor : mAct.mVisitors)
					{
						if (std::abs(visitor.mX - x) < distance && (nullptr == mOn || std::abs(visitor.mY - ground(x)) < 160))
							return false;
					}
					return true;
				}
				void ring(int x, int y)
				{
					Ring ring;
					ring.mX = x;
					ring.mY = y;
					mAct.mRings.push_back(ring);
				}
				void ringLine(int x, int count, int up = 24)
				{
					// It doesn't always have to be a line
					if (count >= 3 && count <= 5 && x > 0 && mRandom.chance(45) && isLevel(x - 12, x + count * 24, 2))
					{
						ringGroup(x + (count - 1) * 12, ground(x) - up, count * 24 + 24, 80, (1u << (int)RingGroup::Kind::ROW) | (1u << (int)RingGroup::Kind::BLOCK), 4);
						return;
					}
					for (int k = 0; k < count; ++k, x += 24)
					{
						if (ground(x) > 0)
							ring(x, ground(x) - up);
					}
				}
				// The same groups of rings as in the zone's own acts. "x" is their middle, "y" is where the lowest ones are
				int ringGroup(int x, int y, int width, int height, uint32_t kinds, size_t least = 3)
				{
					// Simple rows are most of them, so the others get a bit of help
					const uint32_t blocks = 1u << (int)RingGroup::Kind::BLOCK;
					if ((kinds & blocks) != 0 && kinds != blocks && mRandom.chance(40) && mZone.hasRingGroup(RingGroup::Kind::BLOCK, width, height, least))
						kinds = blocks;
					std::vector<const RingGroup*> groups;
					for (const RingGroup& group : mZone.mRingGroups)
					{
						if (((kinds >> (int)group.mKind) & 1) != 0 && group.mWidth <= width && group.mHeight <= height && group.mRings.size() >= least)
							groups.push_back(&group);
					}
					if (groups.empty())
					{
						for (int k = 0; k < 3; ++k)
							ring(x - 24 + k * 24, y);
						return 48;
					}
					const RingGroup& group = *mRandom.pick(groups);
					for (const Ring& one : group.mRings)
						ring(x - group.mWidth / 2 + one.mX, y - group.mHeight + one.mY);
					return group.mWidth;
				}
				void ringsInTheAir(int x, int y, int width)
				{
					ringGroup(x, y, width, 48, (1u << (int)RingGroup::Kind::ROW) | (1u << (int)RingGroup::Kind::BLOCK));
				}
				// Along the way down from an edge
				void ringsOverEdge(int x, int y)
				{
					for (const RingGroup& group : mZone.mRingGroups)
					{
						if (group.mKind == RingGroup::Kind::FALL && group.mHeight >= 36 && group.mHeight <= 150)
						{
							const int width = std::min(group.mWidth, 130);
							ringGroup(x + width / 2, y + group.mHeight, group.mWidth, group.mHeight, 1u << (int)RingGroup::Kind::FALL);
							return;
						}
					}
					ringsInTheAir(x + 40, y, 80);
				}
				std::vector<Ring> mUsualMonitors;		// Those that may go again if there are too many
				bool mHasLife = false;
				void reward(int x, int y)		// For whoever finds a secret or gets somewhere that's hard to reach
				{
					static const uint8_t KINDS[8] = { 1, 5, 6, 7, 8, 8, 3, 3 };
					int kind = KINDS[mRandom.get(8)];
					if (kind == 1 && mHasLife)
						kind = 3;
					mHasLife = mHasLife || (kind == 1);
					monitor(x, y, kind);
					mUsualMonitors.pop_back();
				}
				// One here and there is something to be glad about, but a whole row of them isn't
				void removeSomeMonitors(int most)
				{
					for (size_t index = 0; index < mUsualMonitors.size(); )
					{
						const Ring place = mUsualMonitors[index];
						const bool isCrowded = std::any_of(mAct.mObjects.begin(), mAct.mObjects.end(), [&place](const Object& object)
						{
							return object.mType == MONITOR && std::abs(object.mX - place.mX) < 420 && std::abs(object.mY + 16 - place.mY) < 230 && (object.mX != place.mX || object.mY + 16 != place.mY);
						});
						if (!isCrowded)
						{
							++index;
							continue;
						}
						mUsualMonitors.erase(mUsualMonitors.begin() + (int)index);
						removeMonitor(place);
					}
					while ((int)mUsualMonitors.size() > most)
					{
						const size_t index = (size_t)mRandom.get((int)mUsualMonitors.size());
						const Ring place = mUsualMonitors[index];
						mUsualMonitors.erase(mUsualMonitors.begin() + (int)index);
						removeMonitor(place);
					}
				}
				// Whoever comes back at a star post has no rings, so no badnik should be there already
				void makePostsSafe()
				{
					std::vector<Object> posts;
					for (const Object& object : mAct.mObjects)
					{
						if (object.mType == STAR_POST)
							posts.push_back(object);
					}
					const auto isAtPost = [&](int x, int y)
					{
						return x < mAct.mStartX + 240 || std::any_of(posts.begin(), posts.end(), [&](const Object& post) { return std::abs(post.mX - x) < 240 && std::abs(post.mY - y) < 140; });
					};
					mAct.mGuests.erase(std::remove_if(mAct.mGuests.begin(), mAct.mGuests.end(), [&](const Guest& guest) { return isAtPost(guest.mX, guest.mY); }), mAct.mGuests.end());
					mAct.mObjects.erase(std::remove_if(mAct.mObjects.begin(), mAct.mObjects.end(), [&](const Object& object)
					{
						return isAtPost(object.mX, object.mY) && std::any_of(mTheme.mBadniks.begin(), mTheme.mBadniks.end(), [&](const Badnik& badnik) { return badnik.mType == object.mType; });
					}), mAct.mObjects.end());
				}
				void removeMonitor(const Ring& place)
				{
					for (size_t k = 0; k < mAct.mObjects.size(); ++k)
					{
						const Object& object = mAct.mObjects[k];
						if (object.mType != MONITOR || object.mX != place.mX || object.mY != place.mY - 16)
							continue;
						mAct.mObjects.erase(mAct.mObjects.begin() + (int)k);
						break;
					}
				}
				void monitor(int x, int y, int kind = -1)
				{
					Ring place;
					place.mX = x;
					place.mY = y;
					mUsualMonitors.push_back(place);
					static const uint8_t KINDS[10] = { 3, 3, 3, 3, 4, 5, 6, 7, 3, 8 };		// Mostly rings; shoes, the shields, invincibility
					addObject(x, y - 16, MONITOR, (kind >= 0) ? (uint8_t)kind : KINDS[mRandom.get(10)]);
				}
				void badnik(int x)
				{
					if (mTheme.mBadniks.empty() || !isFree(x, 90))
						return;
					const int locals = getLocals(mTheme);
					if (locals >= 0 && mRandom.chance(48))
					{
						// About half of them are the zone's very own ones
						static const VisitorKind ENEMIES[4][6] = { { VisitorKind::METRONOME, VisitorKind::DRUMBUG, VisitorKind::HORN, VisitorKind::METRONOME, VisitorKind::DRUMBUG, VisitorKind::HORN },
																   { VisitorKind::AURORA, VisitorKind::PLOW, VisitorKind::GATHERER, VisitorKind::AURORA, VisitorKind::PLOW, VisitorKind::GATHERER },
																   { VisitorKind::CRAB, VisitorKind::BAT, VisitorKind::WORM, VisitorKind::CRAB, VisitorKind::BAT, VisitorKind::WORM },
																   { VisitorKind::JACK, VisitorKind::MOUSE, VisitorKind::JACK, VisitorKind::MOUSE, VisitorKind::JACK, VisitorKind::MOUSE } };
						// Chimewood's marching band is something special: there aren't many of them
						if (locals == 0 && mRandom.chance(40) && !std::any_of(mAct.mVisitors.begin(), mAct.mVisitors.end(), [x](const Visitor& other)  { return std::abs(other.mX - x) < ((other.mKind == VisitorKind::BAND) ? 4500 : 200); }) && visitor(x, VisitorKind::BAND))
							return;
						const VisitorKind kind = ENEMIES[locals][mRandom.get(6)];
						const bool isTooClose = std::any_of(mAct.mVisitors.begin(), mAct.mVisitors.end(), [x, kind](const Visitor& other)  { return std::abs(other.mX - x) < ((other.mKind == VisitorKind::BAND) ? 240 : (other.mKind == kind) ? 280 : 110); });
						if (!isTooClose && visitor(x, kind))
							return;
					}
					if (mAct.mGuestKinds[0] != mAct.mGuestKinds[1] && mRandom.chance(50))
					{
						// One from somewhere else. All of them need some room
						if (!isLevel(x - 40, x + 40, 20))
							return;
						Guest guest;
						guest.mX = x;
						guest.mY = ground(x);
						guest.mKind = (uint8_t)mRandom.get(Act::NUM_GUEST_KINDS);
						guest.mLayer = (int8_t)((mOn == &mAct.mSurface[0]) ? 0 : (mOn == &mAct.mSurface[1]) ? 1 : -1);
						mAct.mGuests.push_back(guest);
						return;
					}
					const Badnik& badnik = mRandom.pick(mTheme.mBadniks);
					if (badnik.mOnGround && !isLevel(x - 24, x + 24, 8))
						return;
					if (ground(x) > 0)
						addObject(x, ground(x) - badnik.mUp, badnik.mType, badnik.mSubtype);
				}
				bool isAtSecret(int x, int y) const		// Nobody can see what's in there, and the way in stays open
				{
					for (const Secret& secret : mAct.mSecrets)
					{
						if (x > secret.mFromX - 200 && x < secret.mToX + 170 && y > secret.mFromY && y < secret.mToY + 60)
							return true;
					}
					return false;
				}
				bool spikes(int x, int count)		// Only on level ground, with room to land behind them
				{
					if (!mTheme.mHasSpikes || !isLevel(x - 64, x + count * 32 + 48) || !isFree(x + count * 16, count * 16 + 60) || isAtSecret(x, ground(x)))
						return false;
					for (int k = 0; k < count; ++k)
						addObject(x + 16 + k * 32, getLowestGround(x + k * 32, x + k * 32 + 31) - mSpikesUp, SPIKES, 0);
					return true;
				}

				// A spring to the side always sits at a wall, so it goes down a step first
				void addBooster()
				{
					const int before = mY;
					if (before + 200 > getLowest())
						goUp(224);
					flat(1);
					if (!dropDown(96))
						return;
					const int x = getX() - PIECE + mTheme.mRightWidth * BLOCK + 8;
					flat(1, true);
					if (isLevel(x - 4, x + 40))
						addObject(x, ground(x) - 16, SPRING, RED_SIDE);
				}

				// ----- The land over the ground: the middle and the top route -----

				// What an island looks like from the side: each zone has its own mix
				struct Island
				{
					std::vector<Column> mColumns;
					std::vector<int16_t> mSurface, mUnderside;
					std::vector<Object> mObjects;
					std::vector<Ring> mRings;
					std::vector<Behind> mBehind;
					int mGrid = 0;
					int mPillarTop = 0;				// In blocks
					int mSupportColumn = -1;		// With pillars below
					int mSupport = 0, mShift = 0;
					int mStretches = 0;
					int mLoopFrom = -1, mLoopTo = -1;	// In pixels
					std::vector<size_t> mFromLoom;
					std::vector<std::pair<int, int>> mMorePillars;	// Columns, and where they begin
				};

				bool canBeTaken(uint8_t type, uint8_t subtype) const		// Out of the zone's own act: what does something on its own, wherever it is
				{
					if (type == MONITOR || type == SPIKES || type == 0x2f)
						return true;
					if (type == SPRING)
						return (subtype == RED_UP || subtype == YELLOW_UP);
					switch (mTheme.mZone)
					{
						case 7:  return (type == 0x23);
						case 3:  return (type == 0x41);
						default: break;
					}
					for (const Badnik& badnik : mTheme.mBadniks)
					{
						if (badnik.mType == type)
							return true;
					}
					return false;
				}
				// Part of the zone's own act, if there's one that goes on from here
				bool addStretch(int most)
				{
					if (mTheme.mZone == 8 && mGrid != 0)
						return false;
					const int tilt = getTilt();
					std::vector<const Stretch*> fitting;
					int least = 99;
					for (int pass = 0; pass < 2; ++pass)
					{
						for (const Stretch& stretch : getStretches(mTheme))
						{
							if (stretch.mCount > most || stretch.mHeight != getHeight() || &stretch == mLastStretch || !canFollow(tilt, mZone.getTilt(mZone.getLayoutPiece(stretch.mColumn, stretch.mRow), 0, 0)))
								continue;
							bool isFine = true;
							for (int k = 0; k < stretch.mCount && isFine; ++k)
							{
								const int top = (getRow() + stretch.mRows[k]) * PIECE + mGrid * BLOCK;
								isFine = (top >= getHighest() - PIECE + 1 && top <= getLowest());
							}
							if (!isFine || mY + stretch.mRise < getHighest() || mY + stretch.mRise > getLowest())
								continue;
							const int seam = getSeam(mZone.getLayoutPiece(stretch.mColumn, stretch.mRow), getRow());
							if (pass == 0)
								least = std::min(least, seam);
							else if (seam <= least + 1)
								fitting.push_back(&stretch);
						}
					}
					if (fitting.empty() || least > 2)
						return false;
					const Stretch& stretch = *mRandom.pick(fitting);
					mLastStretch = &stretch;
					const int left = getX();
					const int firstRow = getRow();
					for (int k = 0; k < stretch.mCount; ++k)
					{
						const int x = stretch.mColumn + k, row = stretch.mRow + stretch.mRows[k];
						addGround(mZone.getLayoutPiece(x, row), ((stretch.mAboves >> k) & 1) ? mZone.getLayoutPiece(x, row - 1) : 0, firstRow + stretch.mRows[k]);
					}
					mY += stretch.mRise;
					// And what's there
					const int fromX = stretch.mColumn * PIECE, toX = fromX + stretch.mCount * PIECE;
					const int down = (firstRow - stretch.mRow) * PIECE + mGrid * BLOCK;
					const auto isHere = [&](int x, int y)
					{
						if (x < fromX + 8 || x >= toX - 8)
							return false;
						const int height = ground(x - fromX + left) - (y + down);
						return (height > -20 && height < 170);
					};
					uint32_t address = mZone.mRom.get32(0x1e3d98 + (uint32_t)(mTheme.mZone * 8 + mTheme.mAct * 4)) & 0xffffff;
					for (int k = 0; k < 0x400 && mZone.mRom.get16(address) != 0xffff; ++k, address += 6)
					{
						const int x = mZone.mRom.get16(address), other = mZone.mRom.get16(address + 2), y = other & 0xfff;
						const uint8_t type = mZone.mRom.get8(address + 4), subtype = mZone.mRom.get8(address + 5);
						if (!isHere(x, y) || !canBeTaken(type, subtype))
							continue;
						const int newX = x - fromX + left, newY = y + down;
						bool isThere = false;			// Some of them come with their piece
						for (const Object& object : mAct.mObjects)
							isThere = isThere || (object.mType == type && std::abs(object.mX - newX) < 24 && std::abs(object.mY - newY) < 40);
						if (!isThere)
							addObject(newX, newY, type, subtype, (other & 0x2000) != 0);
					}
					address = mZone.mRom.get32(0x1e3e58 + (uint32_t)(mTheme.mZone * 8 + mTheme.mAct * 4)) & 0xffffff;
					for (int k = 0; k < 0x200 && (mZone.mRom.get16(address) & 0x8000) == 0; ++k, address += 4)
					{
						const int x = mZone.mRom.get16(address), y = mZone.mRom.get16(address + 2);
						if (isHere(x, y))
							ring(x - fromX + left, y + down);
					}
					++mAct.mStretches;
					return true;
				}
				const Stretch* mLastStretch = nullptr;
				const std::vector<Shape>& getShapes() const
				{
					static const std::vector<Shape> MUSHROOM_HILL = { Shape::RIDGE, Shape::RIDGE, Shape::WAVES, Shape::WAVES, Shape::VALLEY, Shape::LOOP, Shape::LOOP, Shape::LOOP, Shape::CLIMB, Shape::CHUTE, Shape::MIXED };
					static const std::vector<Shape> SANDOPOLIS = { Shape::PYRAMID, Shape::PYRAMID, Shape::PYRAMID, Shape::CHUTE, Shape::CHUTE, Shape::RIDGE, Shape::PLAIN, Shape::PLAIN, Shape::MIXED };
					static const std::vector<Shape> ICECAP = { Shape::CHUTE, Shape::CHUTE, Shape::CHUTE, Shape::WAVES, Shape::WAVES, Shape::VALLEY, Shape::VALLEY, Shape::LOOP, Shape::LOOP, Shape::CLIMB, Shape::PLAIN };
					static const std::vector<Shape> CARNIVAL_NIGHT = { Shape::VALLEY, Shape::VALLEY, Shape::PIT, Shape::PIT, Shape::WAVES, Shape::TERRACES_UP, Shape::TERRACES_DOWN, Shape::PYRAMID, Shape::PLAIN };
					static const std::vector<Shape> MARBLE_GARDEN = { Shape::TERRACES_UP, Shape::TERRACES_DOWN, Shape::TERRACES_DOWN, Shape::PYRAMID, Shape::PIT, Shape::PIT, Shape::VALLEY, Shape::RIDGE, Shape::MIXED };
					static const std::vector<Shape> LAVA_REEF = { Shape::PLAIN, Shape::PLAIN, Shape::PIT, Shape::PIT, Shape::TERRACES_UP, Shape::TERRACES_DOWN, Shape::RIDGE, Shape::PYRAMID, Shape::MIXED };
					static const std::vector<Shape> DEATH_EGG = { Shape::TERRACES_UP, Shape::TERRACES_UP, Shape::TERRACES_DOWN, Shape::PYRAMID, Shape::PYRAMID, Shape::PIT, Shape::PLAIN, Shape::PLAIN, Shape::VALLEY };
					switch (mTheme.mZone)
					{
						case 7:   return MUSHROOM_HILL;
						case 8:   return SANDOPOLIS;
						case 5:   return ICECAP;
						case 3:   return CARNIVAL_NIGHT;
						case 2:   return MARBLE_GARDEN;
						case 9:   return LAVA_REEF;
						default:  return DEATH_EGG;
					}
				}
				void step(int direction)		// Something to jump up or down, or at least a slope
				{
					const int height = mRandom.pick(mCharacter->mSteps);
					if (mRandom.chance(35) && addWoven(2, 4))
						return;
					if ((!mRandom.chance(40) || !addSlope(direction, true)) && !((direction > 0) ? dropDown(height) : goUp(std::min(height, STEP + 16), false)))
						slope(direction, 1);
				}
				bool addShape(Shape shape, int count)
				{
					const auto isDone = [&](int left)  { return (int)mColumns.size() >= count - 1 - left; };
					const int half = std::max(1, (count - 3) / 2);
					switch (shape)
					{
						case Shape::RIDGE:
						case Shape::VALLEY:
						{
							const int direction = (shape == Shape::RIDGE) ? -1 : 1;
							rest(1);
							slope(direction, half);
							if (mRandom.chance(60))
								rest(1);
							slope(-direction, half);
							break;
						}
						case Shape::TERRACES_UP:
						case Shape::TERRACES_DOWN:
							for (int k = 0; k < 3 && !isDone(1); ++k)
							{
								rest(mRandom.between(1, 2));
								step((shape == Shape::TERRACES_UP) ? -1 : 1);
							}
							break;
						case Shape::PYRAMID:
						case Shape::PIT:
						{
							const int direction = (shape == Shape::PYRAMID) ? -1 : 1;
							const int steps = std::max(1, std::min((count - 3) / 3, 2));
							for (int k = 0; k < steps; ++k)
							{
								rest(1);
								step(direction);
							}
							rest(mRandom.between(1, 2));
							for (int k = 0; k < steps; ++k)
							{
								step(-direction);
								rest(1);
							}
							break;
						}
						case Shape::WAVES:
							for (int direction = mRandom.chance(50) ? 1 : -1; !isDone(1); direction = -direction)
							{
								const size_t before = mColumns.size();
								slope(direction, mRandom.between(1, 2));
								if (mColumns.size() == before)		// There may be none from here
									rest(1);
								if (mColumns.size() == before)
									return false;
							}
							break;
						case Shape::CHUTE:
						case Shape::CLIMB:
							rest(1);
							for (int k = 0; k < 6 && !isDone(1); ++k)
							{
								if (!addSlope((shape == Shape::CHUTE) ? 1 : -1))
									break;
							}
							makeFlat();
							break;
						case Shape::STRETCH:
							// The ground may have to be at another height first
							for (int tries = 0; tries < 3; ++tries)
							{
								if (addStretch(std::max(count, 6)))
									break;
								if (!addSlope(mRandom.chance(50) ? 1 : -1))
									return false;
							}
							if (mColumns.size() < 3)
								return false;
							makeFlat();
							break;
						case Shape::WOVEN:
							rest(1);
							for (int k = 0; k < 4 && !isDone(1); ++k)
							{
								if (!addWoven(2, std::max(3, std::min(count, 6))))
									break;
								if (!isDone(1) && mRandom.chance(50))
									rest(1);
							}
							if (mFromLoom.empty())
								return false;
							break;
						case Shape::LOOP:
						{
							if (mTheme.mLoops.empty())
								return false;
							const Loop& loop = mRandom.pick(mTheme.mLoops);
							const bool isLarge = (loop.mTo - loop.mFrom > 130);
							flat(1);
							slope(isLarge ? -1 : 1, isLarge ? 1 : 2);
							for (int tries = 0; tries < 8 && getHeight() != loop.mFrom; ++tries)
							{
								if (!addSlope((isLarge && mY + loop.mTo - loop.mFrom + 40 > getLowest()) ? -1 : 1))
									addSlope(isLarge ? 1 : -1);
							}
							if (getHeight() != loop.mFrom || mY + loop.mTo - loop.mFrom > getLowest())
								return false;
							addLoop(loop);
							flat(1);
							return true;
						}
						default:
							break;
					}
					while (!isDone(0))		// The rest: long for something plain, or whatever comes
					{
						if (shape == Shape::MIXED && !mRandom.chance(mTheme.mStyle.mFlat))
						{
							if (!mRandom.chance(20) || !addSlope(mRandom.chance(50) ? 1 : -1, true))
								slope(mRandom.chance(50) ? 1 : -1, 1);
						}
						else
						{
							const size_t before = mColumns.size();
							rest(1);
							if (mColumns.size() == before)
								return false;
						}
					}
					return true;
				}

				struct Pillar
				{
					int mColumn = 0;
					int mTop = 0;					// In blocks
					int mPiece = 0, mShift = 0;
					int mBottoms[BLOCKS] = { 0 };	// The last ones, behind the ground
				};
				std::vector<Pillar> mPillars;

				// Like in getSolid, but for the sides that hold from below, too
				inline int getAnySolid(uint16_t block, int x) const
				{
					return ((block & 0x3000) != 0) ? mZone.getSolid((uint16_t)(block | 0x1000), x) : 0;
				}
				void addPlaceholder()
				{
					mColumns.push_back(newColumn());
					mRowGrids.push_back(std::vector<uint8_t>((size_t)(NUM_ROWS * BLOCKS), (uint8_t)mGrid));
					mAct.mGround.resize(mAct.mGround.size() + PIECE, -1);
				}
				bool findCorner(const std::vector<Corner>& corners, const Corner*& out)		// Goes on until there can be one
				{
					out = nullptr;
					for (int tries = 0; tries < 6; ++tries)
					{
						for (const Corner& corner : corners)
							out = (corner.mHeight == getHeight()) ? &corner : out;
						if (nullptr != out || (corners.empty() && canBeFlat(getHeight())))
							return true;
						if (!addSlope(1) && !addSlope(-1))
							return false;
					}
					return false;
				}
				// The left or right end of an island, down to the last row over its underside
				Column makeEnd(int high, const Corner* corner, int bottomRow, bool isLeft)
				{
					const int width = isLeft ? mTheme.mLeftWidth : mTheme.mRightWidth;
					const int fill = mTheme.mFill.front();
					Column column = newColumn();
					for (int row = inGrid(high) / PIECE; row < bottomRow; ++row)
						paint(column, row, isLeft ? mTheme.mLeftWall : mTheme.mRightWall);
					for (int y = 0; y < high / BLOCK; ++y)
					{
						for (int x = 0; x < BLOCKS; ++x)
							at(column, x, y) = 0;
					}
					const Flat* flat = (nullptr == corner) ? chooseFlat(inPiece(high, mGrid)) : nullptr;
					paint(column, inGrid(high) / PIECE, (nullptr != corner) ? corner->mPiece : (nullptr != flat) ? flat->mPiece : 0, (nullptr != corner) ? BLOCKS : mTheme.mCornerWidth, isLeft);
					if (nullptr != corner)
						paint(column, inGrid(high) / PIECE - 1, corner->mAbove);
					for (int y = high / BLOCK + 1; y < bottomRow * BLOCKS + mGrid; ++y)
					{
						for (int x = 0; x < BLOCKS; ++x)
						{
							if ((isLeft ? (BLOCKS - 1 - x) : x) < width && (at(column, x, y) & 0x3ff) == 0)
								at(column, x, y) = mZone.getBlock(fill, x, (y - mGrid) & (BLOCKS - 1));
						}
					}
					return column;
				}
				void paintUnder(Column& column, int row, const Under& under, int end = 0)		// -1 and 1 are the left and right one
				{
					const int endPiece = (end < 0) ? under.mLeftEnd : (end > 0) ? under.mRightEnd : 0;
					const int width = (end == 0 || endPiece != 0) ? BLOCKS : (end < 0) ? mTheme.mLeftWidth : mTheme.mRightWidth;
					const bool fromRight = (end < 0);
					for (int y = 0; y < ((endPiece != 0) ? BLOCKS : under.mRows); ++y)
					{
						for (int x = 0; x < BLOCKS; ++x)
						{
							const uint16_t block = mZone.getBlock((endPiece != 0) ? endPiece : under.mPiece, x, y);
							if ((fromRight ? (BLOCKS - 1 - x) : x) < width && (block & 0x3ff) != 0 && row * BLOCKS + y + mGrid < NUM_ROWS * BLOCKS)
								at(column, x, row * BLOCKS + y + mGrid) = block;
						}
					}
				}
				// Lava Reef: where an underside goes down to a lower one beside it, there's a round pipe, the wall and an elbow
				void paintBend(Column& column, int row, int lower, bool isLeft)		// The lower one is on the left
				{
					paint(column, row, isLeft ? 0x1a : 0x1c);
					for (int y = row + 1; y < lower; ++y)
						paint(column, y, isLeft ? mTheme.mRightWall : mTheme.mLeftWall, isLeft ? mTheme.mRightWidth : mTheme.mLeftWidth, !isLeft);
					paintUnder(column, lower, mTheme.mUnders.front(), isLeft ? 1 : -1);
				}
				bool makeIsland(Island& island, int y, int count, bool isThick, Shape shape = Shape::MIXED, bool isOnPillars = false)
				{
					if (mTheme.mZone == 9 && (count < 4 || isOnPillars))		// Nothing small there has pipes all around, that's what the crystals are for
						return false;
					// Its surface gets built like any other ground first, somewhere else
					Act act;
					Builder land(act, mTheme, mZone, mRandom.next());
					land.mHighest = y - 200;
					land.mLowest = y + 200;
					land.mFirstRow = std::max(0, (y - 200) / PIECE - 1);
					land.mLastRow = std::min<int>(NUM_ROWS, (y + 200) / PIECE + 6);
					land.mWeaver = mWeaver;
					land.mLoom = mLoom;
					land.mCharacter = mCharacter;
					land.mIsIsland = true;
					land.mGrids = { 0, 1, 2, 3, 4, 5, 6, 7 };		// All alone up there: it doesn't have to fit to anything else
					if (shape == Shape::PLAIN && count >= 3 && !isOnPillars && mRandom.chance(90))
						shape = Shape::WOVEN;
					const std::vector<int> grids = shuffleGrids();
					const Corner* leftCorner = nullptr;
					int best = 0x7fff;
					for (int one = (y & ~15) - 96; one <= y + 96; one += 16)
					{
						if (std::abs(one - y) >= std::abs(best - y))
							continue;
						for (const int grid : grids)
						{
							if (mTheme.mLeftCorners.empty() && canBeFlat(inPiece(one, grid)))
							{
								best = one;
								land.mGrid = grid;
							}
							for (const Corner& corner : mTheme.mLeftCorners)
							{
								if (corner.mHeight == inPiece(one, grid))
								{
									best = one;
									land.mGrid = grid;
									leftCorner = &corner;
								}
							}
						}
					}
					if (best == 0x7fff)
						return false;
					land.mGrids = { land.mGrid };
					land.mY = best;
					land.addPlaceholder();
					if (!land.addShape(shape, count) || (int)land.mColumns.size() > std::max(count, 9) + 6)
						return false;
					const Corner* rightCorner = nullptr;
					if (!land.findCorner(mTheme.mRightCorners, rightCorner))
						return false;
					const int last = land.mY;
					land.addPlaceholder();

					int lowest = std::max(best, last), highest = std::min(best, last);
					for (const int16_t ground : act.mGround)
					{
						lowest = std::max<int>(lowest, ground);
						highest = (ground < 0) ? highest : std::min<int>(highest, ground);
					}
					const int bottomRow = land.inGrid(lowest) / PIECE + (isThick ? 2 : 1);
					const int bottomBlock = bottomRow * BLOCKS + land.mGrid;
					island.mGrid = land.mGrid;
					const int columns = (int)land.mColumns.size();
					if (shape == Shape::LOOP)
					{
						for (int x = PIECE; x < (columns - 1) * PIECE; ++x)
						{
							if (act.mGround[(size_t)x] < 0)
							{
								island.mLoopFrom = (island.mLoopFrom < 0) ? x : island.mLoopFrom;
								island.mLoopTo = x;
							}
						}
					}
					land.mColumns.front() = land.makeEnd(best, leftCorner, bottomRow, true);
					land.mColumns.back() = land.makeEnd(last, rightCorner, bottomRow, false);

					// Its underside: mostly the same
					std::vector<const Under*> usual, supported;
					for (const Under& under : mTheme.mUnders)
					{
						for (int k = 0; k < under.mWeight; ++k)
							((under.mSupport != 0) ? supported : usual).push_back(&under);
					}
					island.mSupportColumn = (!supported.empty() && columns >= 3 && (isOnPillars || mRandom.chance(mTheme.mStyle.mSupport))) ? mRandom.between(1, columns - 2) : -1;
					const Under& support = (island.mSupportColumn >= 0) ? *mRandom.pick(supported) : *usual.front();
					const Under& under = (island.mSupportColumn >= 0) ? *usual.front() : *mRandom.pick(usual);		// The first one is made for pillars
					for (int k = 0; k < columns; ++k)
					{
						Column& column = land.mColumns[(size_t)k];
						for (int block = bottomBlock; block < NUM_ROWS * BLOCKS; ++block)
						{
							for (int x = 0; x < BLOCKS; ++x)
								at(column, x, block) = 0;
						}
						if (k == island.mSupportColumn)
						{
							island.mSupport = support.mSupport;
							island.mShift = support.mShift;
							island.mPillarTop = bottomBlock + ((support.mRows < BLOCKS) ? (support.mRows - 1) : BLOCKS);
							land.paintUnder(column, bottomRow, support);
						}
						else
							land.paintUnder(column, bottomRow, under, (k == 0) ? -1 : (k == columns - 1) ? 1 : 0);
						for (int x = 0; x < PIECE; ++x)
						{
							int surface = -1, underside = -1;
							const int last = std::min(bottomBlock + BLOCKS, NUM_ROWS * BLOCKS);
							// In a loop it's the lower way
							const int atX = k * PIECE + x;
							const bool isLoop = (atX >= island.mLoopFrom && atX <= island.mLoopTo);
							for (int block = (isLoop ? (act.mGround[(size_t)island.mLoopFrom - 1] - 8) : highest) / BLOCK - 1; block < last && surface < 0; ++block)
							{
								const int top = mZone.getSolid(at(column, x / BLOCK, block), x % BLOCK);
								if (top != 0)
									surface = block * BLOCK + ((top > 0) ? (BLOCK - top) : 0);
							}
							for (int block = last - 1; block > 0 && surface >= 0 && underside < 0; --block)
							{
								const int solid = getAnySolid(at(column, x / BLOCK, block), x % BLOCK);
								if (solid != 0)
									underside = block * BLOCK + ((solid > 0) ? BLOCK : -solid);
							}
							island.mSurface.push_back((int16_t)surface);
							island.mUnderside.push_back((int16_t)((surface < 0) ? -1 : underside));
						}
					}
					island.mColumns.swap(land.mColumns);
					island.mObjects.swap(act.mObjects);
					island.mRings.swap(act.mRings);
					island.mStretches = act.mStretches;
					island.mFromLoom.swap(land.mFromLoom);
					island.mBehind.swap(act.mBehind);
					// Not always right where a piece begins
					if (island.mSupportColumn < 0 && island.mStretches == 0)
						shift(island, mRandom.get(BLOCKS));
					return true;
				}
				void shift(Island& island, int blocks)
				{
					if (blocks == 0)
						return;
					const int size = (int)island.mColumns.size();
					std::vector<Column> columns((size_t)(size + 1), newColumn());
					for (int column = 0; column < size; ++column)
					{
						for (int x = 0; x < BLOCKS; ++x)
						{
							const int to = column * BLOCKS + x + blocks;
							for (int y = 0; y < NUM_ROWS * BLOCKS; ++y)
								at(columns[(size_t)(to / BLOCKS)], to % BLOCKS, y) = at(island.mColumns[(size_t)column], x, y);
						}
					}
					island.mColumns.swap(columns);
					for (std::vector<int16_t>* heights : { &island.mSurface, &island.mUnderside })
					{
						heights->insert(heights->begin(), (size_t)(blocks * BLOCK), -1);
						heights->resize((size_t)((size + 1) * PIECE), -1);
					}
					for (Object& object : island.mObjects)
						object.mX += blocks * BLOCK;
					for (Ring& ring : island.mRings)
						ring.mX += blocks * BLOCK;
					for (Behind& behind : island.mBehind)
						behind.mX = (int16_t)(behind.mX + blocks);
					if (island.mLoopFrom >= 0)
					{
						island.mLoopFrom += blocks * BLOCK;
						island.mLoopTo += blocks * BLOCK;
					}
				}

				bool isClear(int fromX, int toX, int fromY, int toY)		// Nothing to stand on in there, not even a platform
				{
					for (int x = std::max(fromX, 0) / BLOCK; x <= toX / BLOCK; ++x)
					{
						if (x / BLOCKS >= (int)mColumns.size())
							return false;
						for (int y = std::max(fromY, 0) / BLOCK; y <= std::min(toY / BLOCK, NUM_ROWS * BLOCKS - 1); ++y)
						{
							if (mZone.isGround(at(mColumns[(size_t)(x / BLOCKS)], x % BLOCKS, y)))
								return false;
						}
						// Some of what hangs up there is hollow: only its surface is solid
						for (int layer = 0; layer < 2; ++layer)
						{
							const size_t middle = (size_t)(x * BLOCK + BLOCK / 2);
							if (middle < mAct.mUnderside[layer].size() && mAct.mUnderside[layer][middle] >= fromY && mAct.mSurface[layer][middle] >= 0 && mAct.mSurface[layer][middle] <= toY)
								return false;
						}
					}
					return true;
				}
				// Below something that's at "layer"
				inline int getSupport(int layer, int x) const
				{
					if (layer == 1 && x >= 0 && x < (int)mAct.mSurface[0].size() && mAct.mSurface[0][(size_t)x] >= 0)
						return mAct.mSurface[0][(size_t)x];
					if (nullptr != getPit(x))
						return 4095;
					return (x >= 0 && x < (int)mAct.mGround.size()) ? mAct.mGround[(size_t)x] : -1;
				}
				// Whoever comes from the side has to be able to get onto it or below it
				static bool isInTheWay(int ground, int surface, int underside)
				{
					return ground > surface + STEP && ground < underside + 100;
				}
				bool isEndOpen(const Island& island, int layer, int left, bool isLeftEnd) const
				{
					const int size = (int)island.mSurface.size();
					int edge = isLeftEnd ? 0 : (size - 1);
					while (edge >= 0 && edge < size && island.mSurface[(size_t)edge] < 0)
						edge += isLeftEnd ? 1 : -1;
					if (edge < 0 || edge >= size)
						return false;
					int underside = 0;
					for (int k = 0; k < 64; ++k)
					{
						const int x = edge + (isLeftEnd ? k : -k);
						if (x >= 0 && x < size)
							underside = std::max<int>(underside, island.mUnderside[(size_t)x]);
					}
					for (int away = 4; away < 116; away += 4)
					{
						const int x = left + edge + (isLeftEnd ? -away : away);
						if (x < 0 || x >= (int)mAct.mGround.size())
							continue;
						if (isInTheWay(mAct.mGround[(size_t)x], island.mSurface[(size_t)edge], underside))
							return false;
						if (layer == 1 && mAct.mSurface[0][(size_t)x] >= 0 && isInTheWay(mAct.mSurface[0][(size_t)x], island.mSurface[(size_t)edge], underside))
							return false;
					}
					return true;
				}
				bool fits(const Island& island, int layer, int column, int to, int skip = 0)		// Without that much on the left, where it grows out of the land
				{
					const int ROOM = 150;		// Between the routes
					if (column + (int)island.mColumns.size() > to)
						return false;
					const int left = column * PIECE;
					if ((skip == 0 && !isEndOpen(island, layer, left, true)) || !isEndOpen(island, layer, left, false))
						return false;
					if (layer == 1 && island.mSupportColumn >= 0)
					{
						// Pillars that are only partly behind the island below don't look good
						const int x = left + island.mSupportColumn * PIECE;
						const bool isBehind = (mAct.mSurface[0][(size_t)x] >= 0);
						for (int k = 16; k < PIECE; k += 16)
						{
							if ((mAct.mSurface[0][(size_t)(x + k)] >= 0) != isBehind)
								return false;
						}
					}
					if (island.mSupportColumn >= 0)		// And neither do those at the edge of a cliff
					{
						const int x = left + island.mSupportColumn * PIECE;
						if (std::abs(getSupport(layer, x + 24) - getSupport(layer, x + PIECE - 24)) > 70)
							return false;
					}
					for (int x = skip; x < (int)island.mSurface.size(); x += 4)
					{
						const int surface = island.mSurface[(size_t)x];
						if (surface < 0)
							continue;
						const int underside = island.mUnderside[(size_t)x];
						const int support = getSupport(layer, left + x);
						if (surface < ROOM || support < 0 || support - underside < ROOM || (mAct.mGround[(size_t)(left + x)] < 0 && nullptr == getPit(left + x)))
							return false;
						if (x % BLOCK == 0 && !isClear(left + x, left + x, surface - 112, underside + ROOM - 20))
							return false;
						if (x % BLOCK == 0 && isInArea(left + x, left + x, surface - 60, underside))
							return false;
					}
					if (island.mLoopFrom >= 0)
					{
						const int bottom = island.mSurface[(size_t)island.mLoopFrom - 1];
						if (bottom < 460 || !isClear(left + island.mLoopFrom - 40, left + island.mLoopTo + 40, bottom - 420, bottom) || isInArea(left + island.mLoopFrom - 40, left + island.mLoopTo + 40, bottom - 420, bottom))
							return false;
					}
					for (const Object& object : mAct.mObjects)
					{
						if (object.mType != SPRING || (object.mSubtype != RED_UP && object.mSubtype != YELLOW_UP))
							continue;
						const int reach = (object.mSubtype == RED_UP) ? 590 : 240;
						for (int x = std::max(object.mX - 30 - left, 0); x <= object.mX + 30 - left && x < (int)island.mSurface.size(); ++x)
						{
							if (island.mSurface[(size_t)x] >= 0 && island.mSurface[(size_t)x] < object.mY && island.mUnderside[(size_t)x] > object.mY - reach)
								return false;
						}
					}
					return true;
				}
				// The zone's own pillars, for ledges as well: they belong to the ground then, instead of just hovering
				bool addPost(int layer, int column, int y)
				{
					std::vector<const Under*> supported;
					for (const Under& under : mTheme.mUnders)
					{
						if (under.mSupport != 0)
							supported.push_back(&under);
					}
					if (supported.empty() || column < 0 || column >= (int)mColumns.size())
						return false;
					for (const Pillar& pillar : mPillars)
					{
						if (std::abs(pillar.mColumn - column) < 2)		// Not a whole forest of them
							return false;
					}
					const int left = column * PIECE;
					const bool isBehind = (layer == 1 && mAct.mSurface[0][(size_t)left] >= 0);
					int lowest = 0, highest = 0x7fff;
					for (int x = left; x < left + PIECE; x += 8)
					{
						const int support = getSupport(layer, x);
						if (support < y + 96 || (layer == 1 && (mAct.mSurface[0][(size_t)x] >= 0) != isBehind))
							return false;
						lowest = std::max(lowest, support);
						highest = std::min(highest, support);
					}
					if (lowest - highest > 70)
						return false;
					const Under& under = *mRandom.pick(supported);
					Island island;
					island.mSupport = under.mSupport;
					island.mShift = under.mShift;
					island.mPillarTop = y / BLOCK + 1;
					addPillar(island, layer, column);
					return true;
				}
				// A balloon, with its middle there
				void bounce(int layer, int x, int y)
				{
					if (mTheme.mZone == 3)
					{
						static const uint8_t COLORS[3] = { 0x01, 0x02, 0x04 };
						addObject(x, y, 0x41, COLORS[mRandom.get(3)]);
						return;
					}
					Visitor visitor;
					visitor.mX = x;
					visitor.mY = y + 60;
					visitor.mUp = 60;
					visitor.mKind = VisitorKind::BALLOON;
					visitor.mLayer = (int8_t)layer;
					mAct.mVisitors.push_back(visitor);
				}
				// Down to what's there; with 2 for the layer it's something on top of the top route. They get painted once everything else is there, see "paintPillars"
				void addPillar(const Island& island, int layer, int column)
				{
					Pillar pillar;
					pillar.mColumn = column;
					pillar.mTop = island.mPillarTop;
					pillar.mPiece = island.mSupport;
					pillar.mShift = island.mShift;
					for (int x = 0; x < BLOCKS; ++x)
					{
						int ground = -1;
						for (int i = 0; i < BLOCK; ++i)
						{
							const int at = (pillar.mColumn * BLOCKS + x) * BLOCK + i;
							ground = std::max<int>(ground, (layer == 2) ? mAct.mSurface[1][(size_t)at] : getSupport(layer, at));
						}
						pillar.mBottoms[x] = (ground >= 0) ? (ground / BLOCK + 1) : -1;
					}
					mPillars.push_back(pillar);
				}
				void place(const Island& island, int layer, int column)
				{
					const int left = column * PIECE;
					for (size_t k = 0; k < island.mColumns.size(); ++k)
					{
						Column& target = mColumns[(size_t)column + k];
						for (size_t n = 0; n < target.size(); ++n)
						{
							if ((island.mColumns[k][n] & 0x3ff) == 0)
								continue;
							target[n] = island.mColumns[k][n];
							mRowGrids[(size_t)column + k][n / BLOCKS] = (uint8_t)island.mGrid;
						}
						if ((int)k != island.mSupportColumn)
							continue;
						addPillar(island, layer, column + (int)k);
					}
					for (const std::pair<int, int>& one : island.mMorePillars)
					{
						Island pillar;
						pillar.mSupport = island.mSupport;
						pillar.mShift = island.mShift;
						pillar.mPillarTop = one.second;
						addPillar(pillar, layer, column + one.first);
					}
					for (size_t x = 0; x < island.mSurface.size(); ++x)
					{
						mAct.mSurface[layer][(size_t)left + x] = island.mSurface[x];
						mAct.mUnderside[layer][(size_t)left + x] = island.mUnderside[x];
					}
					for (Object object : island.mObjects)
					{
						object.mX += left;
						mAct.mObjects.push_back(object);
					}
					mAct.mStretches += island.mStretches;
					for (const size_t index : island.mFromLoom)
						useLand(index);
					for (Ring ring : island.mRings)
					{
						ring.mX += left;
						mAct.mRings.push_back(ring);
					}
					if (island.mLoopFrom >= 0)
					{
						LoopArea area;
						area.mOn = &mAct.mSurface[layer];
						area.mFromX = left + island.mLoopFrom;
						area.mToX = left + island.mLoopTo;
						mLoopAreas.push_back(area);
						keepOpen(area.mFromX - 40, area.mToX + 40, island.mSurface[(size_t)island.mLoopFrom - 1] - 420, island.mSurface[(size_t)island.mLoopTo + 1] - 24);
					}
					for (Behind behind : island.mBehind)
					{
						behind.mX = (int16_t)(behind.mX + column * BLOCKS);
						mAct.mBehind.push_back(behind);
					}
				}

				// Where there's something in front of a pillar (the grass on the ground, a slope, a plant, a platform), it goes on behind that
				void paintPillars()
				{
					for (const Pillar& pillar : mPillars)
					{
						Column& target = mColumns[(size_t)pillar.mColumn];
						for (int x = pillar.mShift; x < BLOCKS; ++x)
						{
							for (int y = pillar.mTop; y <= pillar.mBottoms[x] && y < NUM_ROWS * BLOCKS; ++y)
							{
								const uint16_t part = (uint16_t)(mZone.getBlock(pillar.mPiece, x - pillar.mShift, y % ((mTheme.mZone == 11) ? BLOCKS : (BLOCKS - 1))) & 0x0fff);		// Without their last row, that's where most of them would end
								if ((part & 0x3ff) == 0)
									continue;
								uint16_t& block = at(target, x, y);
								if ((block & 0x3ff) == 0)
								{
									block = part;
									continue;
								}
								Behind behind;
								behind.mX = (int16_t)(pillar.mColumn * BLOCKS + x);
								behind.mY = (int16_t)y;
								behind.mBlock = part;
								mAct.mBehind.push_back(behind);
							}
						}
					}
				}

				// Mushroom Hill: the pole that the lift climbs, from the ground up to whatever is above
				void paintPoles()
				{
					if (mTheme.mZone != 7)
						return;
					for (const Object& object : mAct.mObjects)
					{
						if (object.mType != 0x06)
							continue;
						const int middle = object.mY / BLOCK;
						for (int side = 0; side < 2; ++side)
						{
							const int x = object.mX / BLOCK - 1 + side;
							if (x < 0 || x >= (int)mColumns.size() * BLOCKS)
								continue;
							const uint16_t part = (side == 0) ? 0x066 : 0x466;
							const auto paint = [&](int y)
							{
								uint16_t& block = at(mColumns[(size_t)(x / BLOCKS)], x % BLOCKS, y);
								if ((block & 0x3ff) == 0)
								{
									block = part;
									return true;
								}
								Behind behind;
								behind.mX = (int16_t)x;
								behind.mY = (int16_t)y;
								behind.mBlock = part;
								mAct.mBehind.push_back(behind);
								return false;
							};
							for (int y = middle + 1; y <= middle + 9 && y < NUM_ROWS * BLOCKS; ++y)
								paint(y);
							for (int y = middle; y >= 0 && paint(y); --y)
							{
							}
						}
					}
				}

				// To the left end of an island, from what's below it
				bool addStairs(int layer, int column, int surface)
				{
					const int left = (column - 2) * PIECE;
					if (left < 0)
						return false;
					const int support = getSupport(layer, left + 64);
					const int total = support - surface;
					if (support < 0 || total < 120 || total > STEP * 5)
						return false;
					for (int x = left; x < left + PIECE * 2; x += 8)
					{
						if (std::abs(getSupport(layer, x) - support) > 6 || mAct.mSurface[layer][(size_t)x] >= 0)
							return false;
					}
					if (!isClear(left, left + PIECE * 2 - 1, surface - 112, support - 40) || isInArea(left, left + PIECE * 2 - 1, surface - 112, support - 40) || hasMushroom(left, left + PIECE * 2 - 1, surface - 112, support - 40))
						return false;
					int first = total % STEP;
					first += (first <= 8) ? STEP : 0;
					int k = 0;
					for (int y = surface + first; y <= support - STEP + 8; y += STEP, ++k)
					{
						const int one = column - 1 - k % 2;
						addPlatform(one, 1, y);
						if (k % 3 != 2)
						{
							ring(one * PIECE + 52, (y & ~15) - 20);
							ring(one * PIECE + 76, (y & ~15) - 20);
						}
					}
					return k > 0;
				}
				bool addSpringTo(int layer, int edge, int surface)
				{
					const int x = edge - 36;
					const int support = getSupport(layer, x);
					const int total = support - surface;
					if (support < 0 || total < 80 || total > 530)
						return false;
					for (int k = x - 24; k <= x + 24; k += 4)
					{
						if (std::abs(getSupport(layer, k) - support) > 3)
							return false;
					}
					if (!isClear(x - 28, x + 28, surface - 112, support - 20) || isInArea(x - 28, x + 28, surface - 112, support - 20))
						return false;
					for (const Object& object : mAct.mObjects)
					{
						if (isMoving(object.mType) && std::abs(object.mX - x) < 100 && object.mY > surface - 140 && object.mY < support)
							return false;
					}
					for (const Object& object : mAct.mObjects)
					{
						if (std::abs(object.mX - x) < 64 && std::abs(object.mY - support) < 140)
							return false;
					}
					addObject(x, support - 8, SPRING, (total > YELLOW_REACH) ? RED_UP : YELLOW_UP);
					for (int k = 0; k < 4; ++k)
						ring(x, surface - 20 + k * 24);
					return true;
				}
				// Three steps that belong together, with something on top: mostly in Sandopolis
				bool addPyramid(int from, int to)
				{
					for (int column = from / PIECE + 1; (column + 4) * PIECE < to; ++column)
					{
						const int x = column * PIECE, right = x + 3 * PIECE;
						const int surface = ground(x);
						const int y = (surface - 60) & ~15;
						if (surface < 420 || !isLevel(x - 30, right + 30) || !isOpen(x - 30, right + 30, y - 210, surface - 24) || !isFree(x + 60, 100) || !isFree(right - 60, 100) || !isFree((x + right) / 2, 80))
							continue;
						addPlatform(column, 3, y);
						addPlatform(column + 1, 1, y - 64);
						monitor((x + right) / 2, y - 64);
						for (int k = 0; k < 3; ++k)
						{
							ring(x + 32 + k * 24, y - 20);
							ring(right - 32 - k * 24, y - 20);
						}
						keepOpen(x - 30, right + 30, y - 170, surface - 24);
						return true;
					}
					return false;
				}
				// Over an island: something for those who look around
				void addLookout(int layer, int from, int to)
				{
					for (int tries = 0; tries < 6; ++tries)
					{
						const int column = mRandom.between(from / PIECE + 1, std::max(from / PIECE + 1, to / PIECE - 2));
						const int x = column * PIECE;
						const int surface = ground(x);
						const bool isHigh = mRandom.chance(60) || isThickPlatform();
						const int y = (surface - (isHigh ? 160 : 72)) & ~15;
						if (x + 2 * PIECE > to || surface < 0 || !isLevel(x - 24, x + 2 * PIECE - 24) || y < 180 || !isOpen(x - 30, x + 2 * PIECE, y - 110, surface - 24) || !isFree(x + 60, 100))
							continue;
						if (isHigh)
						{
							if (!isFree(x + 4, 40))
								continue;
							addObject(x + 4, surface - 8, SPRING, YELLOW_UP);
							for (int k = 0; k < 3; ++k)
								ring(x + 4, y - 10 + k * 26);
						}
						addPlatform(column + (isHigh ? 1 : 0), 1, y);
						const int middle = x + (isHigh ? PIECE : 0) + PIECE / 2;
						if (mRandom.chance(65))
							monitor(middle, y);
						else
						{
							for (int k = 0; k < 6; ++k)
								ring(middle - 24 + (k % 3) * 24, y - 20 - (k / 3) * 24);
						}
						keepOpen(x - 20, x + 2 * PIECE - 1, y - 100, surface - 24);
						return;
					}
				}
				// A roof over a part of an island, thick enough to be the rest of a cave or a building
				// The hall looks like it's all rock, but that's only a picture. Inside there's more than usual
				void addSecret(int left, int right, const std::vector<int>& tops, int grid)
				{
					Secret secret;
					secret.mFromX = left;
					secret.mToX = right;
					secret.mFromY = *std::min_element(tops.begin(), tops.end()) * BLOCK;		// What hangs down from the roof doesn't show either
					secret.mToY = 0;
					for (int x = left; x < right; ++x)
						secret.mToY = std::max(secret.mToY, ground(x));
					const int columns = (right - left) / BLOCK;
					int fill = mRandom.pick(mTheme.mFill);
					for (int x = 0; x < columns; ++x)
					{
						if (x % BLOCKS == 0)
							fill = mRandom.pick(mTheme.mFill);
						for (int y = tops[(size_t)x]; y <= (secret.mToY - 1) / BLOCK; ++y)
						{
							Behind front;
							front.mX = (int16_t)(left / BLOCK + x);
							front.mY = (int16_t)y;
							if (x < mTheme.mLeftWidth)
								front.mBlock = mZone.getBlock(mTheme.mLeftWall, BLOCKS - mTheme.mLeftWidth + x, (y - grid) & (BLOCKS - 1));
							else if (x >= columns - mTheme.mRightWidth)
								front.mBlock = mZone.getBlock(mTheme.mRightWall, x - (columns - mTheme.mRightWidth), (y - grid) & (BLOCKS - 1));
							if ((front.mBlock & 0x3ff) == 0)
								front.mBlock = mZone.getBlock(fill, x % BLOCKS, (y - grid) & (BLOCKS - 1));
							mAct.mFronts.push_back(front);
						}
					}
					mAct.mSecrets.push_back(secret);
					mAct.mObjects.erase(std::remove_if(mAct.mObjects.begin(), mAct.mObjects.end(), [&secret](const Object& object)
					{
						return object.mType == SPIKES && object.mX > secret.mFromX - 200 && object.mX < secret.mToX + 150 && object.mY > secret.mFromY && object.mY < secret.mToY + 60;
					}), mAct.mObjects.end());
					const int middle = (left + right) / 2;
					for (int k = -1; k <= 1; ++k)
					{
						if (isLevel(middle + k * 48 - 16, middle + k * 48 + 16))
							reward(middle + k * 48, ground(middle + k * 48));
					}
				}
				// From one small platform to the next, far over the top route
				bool addTreasure()
				{
					const bool isThick = isThickPlatform();
					for (int tries = 0; tries < 60; ++tries)
					{
						const int hops = mRandom.between(2, 4);
						const int side = mRandom.chance(50) ? 1 : -1;
						const int column = mRandom.between(10, (int)mColumns.size() - 12);
						const int last = column + side * (1 + hops * 2);
						if (last < 6 || last + 2 >= (int)mColumns.size() - 6)
							continue;
						const int x = column * PIECE + PIECE / 2;
						mOn = &mAct.mSurface[1];
						const int surface = ground(x);
						const bool isFine = (surface > 400 && isLevel(x - 60, x + 60) && isFree(x, 60));
						mOn = nullptr;
						if (!isFine)
							continue;
						std::vector<int> heights(1, (surface - 160) & ~15);
						for (int k = 0; k < hops; ++k)
							heights.push_back(heights.back() - mRandom.between(isThick ? 0 : 1, 3) * 16);
						const int fromX = std::min(column, last) * PIECE - 20, toX = (std::max(column, last) + 2) * PIECE;
						if (heights.back() < 190 || !isOpen(fromX, toX, heights.back() - 130, heights.front() + 40) || !isOpen(x - 40, x + 40, heights.back() - 130, surface - 24))
							continue;
						addObject(x, surface - 8, SPRING, YELLOW_UP);
						for (int k = 0; k <= hops; ++k)
						{
							const int at = column + side * (1 + k * 2);
							const bool isLast = (k == hops);
							addPlatform(at - ((isLast && side < 0) ? 1 : 0), isLast ? 2 : 1, heights[(size_t)k]);
							if (!isLast)
								ring(at * PIECE + PIECE / 2, heights[(size_t)k] - 24);
							else
							{
								for (int n = -1; n <= 1; ++n)
									reward((at + ((side < 0) ? 0 : 1)) * PIECE + n * 56, heights[(size_t)k]);
							}
						}
						keepOpen(fromX, toX, heights.back() - 130, heights.front() + 40);
						keepOpen(x - 40, x + 40, heights.back() - 130, surface - 24);
						++mAct.mTreasures;
						return true;
					}
					return false;
				}
				// A tunnel into a wall. It looks like any other wall, until someone walks in
				bool addCave(int& after)
				{
					const std::vector<int16_t>& heights = mAct.mGround;
					int solid = -1;			// Something to close it with where there's only a picture of stones
					const auto isFullBlock = [&](int number)
					{
						for (int x = 0; x < BLOCK; ++x)
						{
							if (mZone.mSolid[(size_t)(number * BLOCK + x)] != 16)
								return false;
						}
						return (number != 0);
					};
					for (int k = 0; k < BLOCKS * BLOCKS && solid < 0; ++k)
					{
						const uint16_t block = mZone.getBlock(mTheme.mFill.front(), k % BLOCKS, k / BLOCKS);
						if (isFullBlock(block & 0x3ff))
							solid = block & 0x0fff;
					}
					for (int x = std::max(after, 40 * BLOCK); x < (int)heights.size() - 700; x += BLOCK)
					{
						const int wishedLength = mRandom.between(10, 15);
						for (int side = -1; side <= 1; side += 2)
						{
							int length = wishedLength;
							// "side" is where the tunnel leads to
							const int outside = x - side * 24 - ((side > 0) ? 0 : 1);
							int low = heights[(size_t)outside];
							if (low < 0 || (side > 0 && !mRandom.chance(50)))
								continue;
							// Flat ground isn't that flat in some of the zones
							const Flat* flat = nullptr;
							const int inside = low + PIECE - getGridAt(outside / PIECE, low + 24) * BLOCK;
							for (const Flat& one : mZone.mFlats)
								flat = (std::abs(((inside - one.mHeight + PIECE / 2) & (PIECE - 1)) - PIECE / 2) <= 6 && (nullptr == flat || one.mAbove == 0)) ? &one : flat;
							if (nullptr == flat)
								continue;
							low = low - (((inside - flat->mHeight + PIECE / 2) & (PIECE - 1)) - PIECE / 2);
							bool isFine = true;
							for (int k = 8; k < 90 && isFine; k += 4)
								isFine = (std::abs(heights[(size_t)(x - side * k - ((side > 0) ? 0 : 1))] - low) <= 6);
							for (int k = 0; k < (length + 1) * BLOCK && isFine; k += 4)
							{
								const int high = heights[(size_t)(x + side * k - ((side > 0) ? 0 : 1))];
								isFine = (high >= 0 && high <= low - 7 * BLOCK);
							}
							for (const Ramp& ramp : mAct.mRamps)
								isFine = isFine && std::abs(ramp.mX - x) > 400;
							for (const Object& object : mAct.mObjects)
								isFine = isFine && !(std::abs(object.mX - (x - side * 40)) < 56 && object.mY > low - 90 && object.mY < low + 10);
							const int left = (side > 0) ? (x / BLOCK) : (x / BLOCK - length);
							const int floor = low / BLOCK;
							for (const Tube& tube : mAct.mTubes)
								isFine = isFine && ((left + length) * BLOCK + 200 < std::min(tube.mFromX, tube.mToX) || left * BLOCK - 200 > std::max(tube.mFromX, tube.mToX));
							// The wall itself is one more block there, with nothing on top of it that counts as ground
							if (isFine && side < 0 && (blockAt(left + length, floor - 1) & 0x3ff) != 0 && (blockAt(left + length, floor - 1) & 0xf000) != 0)
								++length;
							for (int k = -1; k <= length && isFine; ++k)
							{
								for (int y = floor - 6; y < floor + 2 && isFine; ++y)
									isFine = (k == ((side > 0) ? -1 : length)) || (blockAt(left + k, y) & 0x3ff) != 0;
							}
							if (!isFine)
								continue;
							const auto close = [&](int blockX, int blockY)
							{
								uint16_t& block = blockAt(blockX, blockY);
								if (isFullBlock(block & 0x3ff))
									block |= 0xa000;
								else if (solid >= 0)
									block = (uint16_t)(solid | 0xa000);
							};
							Secret secret;
							secret.mFromX = left * BLOCK;
							secret.mToX = (left + length) * BLOCK;
							secret.mFromY = (floor - 5) * BLOCK;
							secret.mToY = low;
							secret.mIsCave = true;
							secret.mIsFromLeft = (side > 0);
							mAct.mSecrets.push_back(secret);
							// Either a wall that breaks, or something to shoot at, or nothing at all
							const Breakable& breakable = BREAKABLES[&mTheme - getThemes().data()];
							const bool hasWall = (breakable.mWall >= 0 && (low & 15) <= 4 && mRandom.chance(55));
							const auto isMouth = [&](int k)  { return hasWall && ((side > 0) ? (k < 2) : (k >= length - 2)); };
							if (hasWall)
							{
								addObject(((side > 0) ? secret.mFromX : secret.mToX) + side * 16, low - 32, 0x0d, (uint8_t)breakable.mWall);
							}
							else if (mRandom.chance(65))
							{
								// Its flat back against the wall, and nobody gets in before its eye is broken
								Visitor head;
								head.mKind = VisitorKind::ARROWS;
								head.mX = x - side * 16;
								head.mY = low;
								head.mSecret = (int8_t)(mAct.mSecrets.size() - 1);
								mAct.mVisitors.push_back(head);
								const auto isInTheWay = [&](const auto& other)  { return std::abs(other.mX - head.mX) < 72 && other.mY > low - 130 && other.mY < low + 10; };
								mAct.mGuests.erase(std::remove_if(mAct.mGuests.begin(), mAct.mGuests.end(), isInTheWay), mAct.mGuests.end());
								const auto isInTheWayToo = [&](const Visitor& other)
								{
									// Nobody could dodge its arrows on top of a row of drums
									const bool isWide = (other.mKind == VisitorKind::NOTES || other.mKind == VisitorKind::KEYS || other.mKind == VisitorKind::STAFF || other.mKind == VisitorKind::PILE);
									return isInTheWay(other) || (isWide && std::abs(other.mX - head.mX) < 170 && other.mY > low - 130 && other.mY < low + 40);
								};
								mAct.mVisitors.erase(std::remove_if(mAct.mVisitors.begin(), mAct.mVisitors.end() - 1, isInTheWayToo), mAct.mVisitors.end() - 1);
							}
							for (int k = 0; k < length; ++k)
							{
								if (isMouth(k))
								{
									for (int y = floor - 4; y < floor; ++y)
										blockAt(left + k, y) = 0;
									close(left + k, floor - 5);
								}
								for (int y = floor - 5; y < floor && !isMouth(k); ++y)
								{
									Behind front;
									front.mX = (int16_t)(left + k);
									front.mY = (int16_t)y;
									front.mBlock = blockAt(left + k, y);
									mAct.mFronts.push_back(front);
									blockAt(left + k, y) = 0;
								}
								close(left + k, floor - 6);
								for (int row = 0; row < 2; ++row)
								{
									const uint16_t block = mZone.getBlock(flat->mPiece, (left + k) % BLOCKS, flat->mHeight / BLOCK + row);
									if (flat->mHeight / BLOCK + row < BLOCKS && (block & 0x3ff) != 0)
										blockAt(left + k, floor + row) = block;
								}
							}
							for (int y = floor - 5; y < floor; ++y)
								close((side > 0) ? (left + length) : (left - 1), y);
							const int end = (side > 0) ? secret.mToX : secret.mFromX;
							for (int k = 0; k < 2; ++k)
								reward(end - side * (28 + k * 44), low);
							for (int k = 0; k < 3; ++k)
								ring(end - side * (116 + k * 20), low - 24);
							after = x + 1500;
							return true;
						}
					}
					return false;
				}
				void addRoof(int layer, int from, int to)
				{
					for (int tries = 0; tries < 12; ++tries)
					{
						const int most = std::max(3, std::min(8, (to - from) / PIECE - 2));
						const int count = (tries < 5) ? std::max(most - tries / 2, 3) : mRandom.between(3, most);
						const int column = from / PIECE + 1 + ((tries + 1) % 3);
						const int left = column * PIECE, right = (column + count) * PIECE;
						if (right > to - 60)
							continue;
						int highest = 99999;
						for (int x = left - 60; x < right + 60; x += 8)
							highest = std::min(highest, (ground(x) < 0) ? 0 : ground(x));
						Island roof;
						if (highest < 620 || !makeIsland(roof, highest - 296 - (tries % 4) * 40, count, mRandom.chance(40), Shape::PLAIN, true) || (int)roof.mColumns.size() != count)
							continue;
						int underside = 0, top = 99999;
						for (size_t x = 0; x < roof.mSurface.size(); ++x)
						{
							underside = std::max<int>(underside, roof.mUnderside[x]);
							top = (roof.mSurface[x] < 0) ? top : std::min<int>(top, roof.mSurface[x]);
						}
						if (highest - underside < 104 || highest - underside > 230 || !isOpen(left, right, top - 112, highest - 24))
							continue;
						bool isFine = true;
						for (const Object& object : mAct.mObjects)
							isFine = isFine && !(object.mX > left - 60 && object.mX < right + 60 && object.mY < highest && object.mY > top - 130);
						if (!isFine)
							continue;
						for (int k = 0; k < count; ++k)
						{
							Column& target = mColumns[(size_t)(column + k)];
							for (size_t n = 0; n < target.size(); ++n)
							{
								if ((roof.mColumns[(size_t)k][n] & 0x3ff) == 0)
									continue;
								target[n] = roof.mColumns[(size_t)k][n];
								mRowGrids[(size_t)(column + k)][n / BLOCKS] = (uint8_t)roof.mGrid;
							}
						}
						if (roof.mSupportColumn >= 0)
							addPillar(roof, 2, column + roof.mSupportColumn);
						keepOpen(left - 30, right + 30, top - 112, highest - 24);
						const bool isSecret = (count >= 3 && mRandom.chance(33));
						if (isSecret)
						{
							int first = 0, last = count * BLOCKS - 1;		// Its ends aren't always where the pieces end
							while (first < last && roof.mSurface[(size_t)(first * BLOCK + 12)] < 0)
								++first;
							while (last > first && roof.mSurface[(size_t)(last * BLOCK + 4)] < 0)
								--last;
							std::vector<int> tops;			// Right below the roof's last blocks
							for (int x = first; x <= last; ++x)
							{
								Column& piece = roof.mColumns[(size_t)(x / BLOCKS)];
								int row = NUM_ROWS * BLOCKS - 1;
								while (row > 0 && (at(piece, x % BLOCKS, row) & 0x3ff) == 0)
									--row;
								tops.push_back((row > 0) ? row : (underside / BLOCK));
							}
							addSecret(left + first * BLOCK, left + (last + 1) * BLOCK, tops, roof.mGrid);
						}
						// The rings lead into it, wall or not
						for (int x = left + (isSecret ? -12 : 60); x < right - (isSecret ? 0 : 60); x += 26)
							ring(x, ground(x) - 20);
						// And something on top of it, for whoever finds the way
						const int springX = left - 40;
						if (springX > from + 40 && isLevel(springX - 20, springX + 20) && isFree(springX, 40) && isOpen(springX - 20, springX + 20, std::max(highest - 540, 60), highest - 24))
							addObject(springX, ground(springX) - 8, SPRING, RED_UP);
						reward((left + right) / 2, top);
						return;
					}
				}

				void furnish(int layer, int from, int to, bool isLong)
				{
					mOn = &mAct.mSurface[layer];
					const int zone = mTheme.mZone;
					if (layer == 1 && isLong && mRandom.chance((zone == 9) ? 75 : (zone == 8) ? 60 : (zone == 11 || zone == 5) ? 45 : (zone == 2) ? 30 : 0))
						addRoof(layer, from, to);
					if (isLong && mRandom.chance((zone == 8) ? 75 : (zone == 7) ? 0 : 15) && addPyramid(from, to))
						return finishFurnishing(from, to, isLong, layer);
					if (isLong && mRandom.chance((layer == 1) ? 55 : 30))
						addLookout(layer, from, to);
					finishFurnishing(from, to, isLong, layer);
				}
				void finishFurnishing(int from, int to, bool isLong, int layer)
				{
					for (int x = from + 90; x < to - 80; x += mRandom.between(170, 260))
					{
						const int what = mRandom.get(100);
						if (what < 22 || (what < 34 && layer == 1))
						{
							if (isLevel(x - 24, x + 24) && isFree(x, 56))
								monitor(x, ground(x));
						}
						else if (what < 52)
							badnik(x);
						else if (what < 62 && isLong)
							spikes(x, mRandom.between(1, 2));
						else if (isFree(x + 36, 60))
							ringLine(x, 4);
					}
					// Over to whatever is next
					if (mRandom.chance(60))
						ringsOverEdge(to + 8, ground(to - 8) - 24);
					mOn = nullptr;
				}

				// ----- Everywhere it would still be empty -----

				bool visitor(int x, VisitorKind kind)
				{
					Visitor one;
					one.mX = x;
					one.mY = ground(x);
					one.mKind = kind;
					one.mLayer = (int8_t)((mOn == &mAct.mSurface[0]) ? 0 : (mOn == &mAct.mSurface[1]) ? 1 : -1);
					const auto isHigh = [&](int half, int up)  { return isOpen(x - half, x + half, one.mY - up, one.mY - 24); };
					switch (kind)
					{
						case VisitorKind::VINE:
						case VisitorKind::MINE:
							if (!isLevel(x - 20, x + 24, 4))
								return false;
							break;
						case VisitorKind::MUSHROOM:
							if (!isLevel(x - 36, x + 36, 5) || !isHigh(36, 210))
								return false;
							for (int k = 0; k < 4; ++k)
								ring(x, one.mY - 84 - k * 24);
							break;
						case VisitorKind::BALLOON:
							if (!isLevel(x - 20, x + 20, 30) || !isHigh(20, 230))
								return false;
							one.mUp = 60;
							ring(x - 12, one.mY - 170);
							ring(x + 12, one.mY - 170);
							break;
						case VisitorKind::BUMPER:
							if (!isLevel(x - 20, x + 20, 30) || !isHigh(20, 130))
								return false;
							one.mUp = (uint8_t)mRandom.between(52, 84);
							break;
						case VisitorKind::SPIKE_BALL:
							// Room enough to run through while it's up
							if (!isLevel(x - 90, x + 90, 40) || !isLevel(x - 16, x + 16, 5) || !isHigh(90, 190))
								return false;
							one.mUp = 100;
							ring(x - 12, one.mY - 24);
							ring(x + 12, one.mY - 24);
							break;
						case VisitorKind::LOG:
							// Runners fit below it, and jumpers get something for getting over it
							if (!isLevel(x - 70, x + 70, 16) || !isHigh(70, 150))
								return false;
							one.mUp = (uint8_t)mRandom.between(66, 78);
							for (int k = -1; k <= 1; ++k)
								ring(x + k * 24, one.mY - one.mUp - 40);
							break;
						case VisitorKind::MORTAR:
							if (!isLevel(x - 24, x + 24, 4) || !isHigh(20, 200))
								return false;
							break;
						case VisitorKind::BOMBS:
							if (!isLevel(x - 100, x + 100, 40) || !isLevel(x - 20, x + 20, 3) || !isHigh(90, 180))
								return false;
							if (one.mLayer >= 0 && (mAct.mUnderside[one.mLayer][(size_t)x] < one.mY + 44 || mAct.mUnderside[one.mLayer][(size_t)(x - 20)] < one.mY + 44 || mAct.mUnderside[one.mLayer][(size_t)(x + 20)] < one.mY + 44))
								return false;			// The box is in the ground
							break;
						case VisitorKind::LIGHTNING:
							if (!isLevel(x - 40, x + 40, 6) || !isHigh(24, 140))
								return false;
							one.mUp = 104;
							break;
						case VisitorKind::ARROWS:
							return false;			// Only on walls, see "addCave"
						case VisitorKind::ICE:
							if (!isLevel(x - 56, x + 56, 4) || !isHigh(40, 100))
								return false;
							break;
						case VisitorKind::FIREBALL:
							if (!isLevel(x - 60, x + 60, 6) || !isHigh(60, 150))
								return false;
							one.mUp = 0;
							break;
						case VisitorKind::FAN:
							if (!isLevel(x - 30, x + 30, 5) || !isHigh(30, 210))
								return false;
							for (int k = 0; k < 4; ++k)
								ring(x + ((k & 1) ? 10 : -10), one.mY - 90 - k * 26);
							break;
						case VisitorKind::NOTES:
							// Each of the keys stands on the ground below it
							if (!isLevel(x - 84, x + 84, 22) || !isHigh(84, 150))
								return false;
							for (int k = 0; k < 6; ++k)
								ring(x - 68 + k * 27, ground(x - 68 + k * 27) - 78 - ((k == 2 || k == 3) ? 16 : (k == 1 || k == 4) ? 10 : 0));
							break;
						case VisitorKind::CYMBAL:
						case VisitorKind::SAPLING:
						case VisitorKind::CUSHION:
							if (!isLevel(x - 36, x + 36, 5) || !isHigh(36, 210))
								return false;
							for (int k = 0; k < 4; ++k)
								ring(x, one.mY - 90 - k * 24);
							break;
						case VisitorKind::STRIKER:
							if (!isLevel(x - 66, x + 24, 5) || !isHigh(66, 230))
								return false;
							for (int k = 0; k < 4; ++k)
								ring(x - 38, one.mY - 90 - k * 26);
							break;
						case VisitorKind::PILE:
						case VisitorKind::CHEST:
							if (!isLevel(x - 30, x + 30, (kind == VisitorKind::PILE) ? 6 : 3) || (kind == VisitorKind::CHEST && !mRandom.chance(35)))
								return false;
							break;
						case VisitorKind::AXE:
							if (!isLevel(x - 48, x + 48, 8) || !isHigh(60, 130))
								return false;
							break;
						case VisitorKind::METRONOME:
						case VisitorKind::DRUMBUG:
						case VisitorKind::GATHERER:
						case VisitorKind::PLOW:
						case VisitorKind::CRAB:
						case VisitorKind::WORM:
						case VisitorKind::MOUSE:
							if (!isLevel(x - 60, x + 60, 30) || !isWithoutSteps(x - 60, x + 60))
								return false;
							break;
						case VisitorKind::BAND:
							// Room to march, with three of them behind
							if (!isLevel(x - 120, x + 120, 30) || !isWithoutSteps(x - 120, x + 120) || !isHigh(110, 80))
								return false;
							break;
						case VisitorKind::JACK:
							if (!isLevel(x - 24, x + 24, 4) || !isHigh(24, 110))
								return false;
							break;
						case VisitorKind::HORN:
						case VisitorKind::BAT:
							if (!isLevel(x - 60, x + 60, 50) || !isHigh(60, 120))
								return false;
							one.mUp = (kind == VisitorKind::HORN) ? 72 : 88;
							break;
						case VisitorKind::AURORA:
							if (!isLevel(x - 70, x + 70, 40) || !isHigh(70, 150))
								return false;
							one.mUp = 94;
							break;
						case VisitorKind::KEYS:
							// They're flush with the ground
							if (!isLevel(x - 100, x + 100, 6) || !isHigh(90, 90))
								return false;
							break;
						case VisitorKind::STAFF:
							// A sheet that flies up to the right, with something at the end of it
							if (!isLevel(x - 110, x + 20, 24) || !isHigh(120, 320))
								return false;
							for (int k = 0; k < 6; ++k)
								ring(x + 58 + (k % 3) * 20, one.mY - 286 - (k / 3) * 20);
							break;
						default:	// FLAME
							if (!isLevel(x - 24, x + 28, 4) || !isHigh(16, 120))
								return false;
							break;
					}
					mAct.mVisitors.push_back(one);
					return true;
				}

				// Something the zone's own acts have a lot of
				bool ownThing(int x)
				{
					const int y = ground(x);
					const std::vector<const Gadget*> rubble = getGadgets(Room::RUBBLE);
					const std::vector<const Gadget*> hazards = getGadgets(Room::HAZARDS);
					const int kind = mRandom.get(3);
					if (kind == 0 && !mTheme.mToys.empty())
					{
						const Toy& toy = mRandom.pick(mTheme.mToys);
						if (!isLevel(x - 28, x + 28) || !isFree(x, toy.mDistance + 20) || !isOpen(x - 28, x + 28, y - 200, y - 24))
							return false;
						addObject(x, y - toy.mUp, toy.mType, toy.mSubtype);
						for (int k = 0; k < 2; ++k)
							ring(x - 12 + k * 24, y - toy.mUp - 84);
						return true;
					}
					if (kind == 1 && !rubble.empty())
					{
						const Gadget& gadget = *rubble.front();
						const int wide = (gadget.mUp > 24) ? 1 : mRandom.between(1, 2);
						if (!isLevel(x - gadget.mSize - 4, x + (wide * 2 - 1) * gadget.mSize + 4) || !isFree(x, 120))
							return false;
						for (int n = 0; n < wide; ++n)
							addObject(x + n * 2 * gadget.mSize, y - gadget.mUp, gadget.mType, gadget.mSubtype);
						return true;
					}
					if (kind == 2 && !hazards.empty())
					{
						const Gadget& gadget = *hazards.front();
						const int half = std::max<int>(gadget.mSize, 40);
						if (!isLevel(x - half - 20, x + half + 20) || !isFree(x, half + 80) || !isOpen(x - half, x + half, y - 150, y - 24))
							return false;
						addObject(x, y - gadget.mUp, gadget.mType, gadget.mSubtype);
						return true;
					}
					return false;
				}

				void fill(int layer, int from, int to)
				{
					mOn = (layer < 0) ? &mAct.mGround : &mAct.mSurface[layer];
					const auto isQuiet = [&](int x)		// No loops, ramps and ways up around here
					{
						const int y = ground(x);
						if (isInArea(x - 36, x + 36, y - 90, y - 16))
							return false;
						for (const Object& object : mAct.mObjects)
						{
							if (object.mType == PATH_SWAPPER && std::abs(object.mX - x) < 230 && std::abs(object.mY - y) < 260)
								return false;
						}
						for (const Ramp& ramp : mAct.mRamps)
						{
							if (x > ramp.mX - 420 && x < ramp.mX + 90 && y > ramp.mTop + 20 && y < ramp.mBottom + 60)
								return false;
						}
						return true;
					};
					for (int x = from; x < to; x += 16)
					{
						const int y = ground(x);
						if (y < 0 || ground(x - 56) < 0 || ground(x + 56) < 0 || std::abs(ground(x - 56) - ground(x + 56)) > 90 || !isFree(x, 104) || !isQuiet(x))
							continue;
						// Whoever lands here or comes over the edge needs a moment before something hurts
						bool isFair = true;
						for (int k = 16; k <= 176 && isFair; k += 16)
							isFair = (ground(x - k) >= 0 && std::abs(ground(x - k) - y) < 110);
						isFair = isFair && !isAtSecret(x, y);
						bool isThere = false;
						for (int tries = 0; tries < 4 && !isThere; ++tries)
						{
							const size_t before = mAct.mObjects.size() + mAct.mGuests.size();
							const int what = mRandom.get(100);
							if (what < 38)
							{
								const VisitorKind kind = mAct.mVisitorKinds[mRandom.get(Act::NUM_VISITOR_KINDS)];
								isThere = (isFair || !canHurt(kind)) && isFree(x, 120) && visitor(x, kind);
							}
							else if (what < 58)
							{
								if (isFair)
									badnik(x);
							}
							else if (what < 78)
								isThere = isFair && ownThing(x);
							else if (what < 86)
								isThere = isFair && spikes(x - 16, mRandom.between(1, 2));
							else if (what < 90)
							{
								if (isLevel(x - 24, x + 24))
									monitor(x, y);
							}
							else if (what < 95)
							{
								if (isLevel(x - 20, x + 20) && isOpen(x - 24, x + 24, y - 230, y - 24))
								{
									addObject(x, y - 8, SPRING, YELLOW_UP);
									ringsInTheAir(x, y - 150, 60);
									isThere = true;
								}
							}
							else
							{
								ringLine(x - 36, 4);
								isThere = true;
							}
							isThere = isThere || (mAct.mObjects.size() + mAct.mGuests.size() > before);
						}
						if (isThere)
							x += mRandom.between(3, 9) * 16;
					}
					mOn = nullptr;
				}

				// ----- What only this zone has -----

				bool isMoving(int type) const
				{
					for (const Gadget& gadget : mTheme.mGadgets)
					{
						if (gadget.mType == type && gadget.mRoom != Room::RUBBLE)
							return true;
					}
					return false;
				}
				std::vector<const Gadget*> getGadgets(Room room) const
				{
					std::vector<const Gadget*> gadgets;
					for (const Gadget& gadget : mTheme.mGadgets)
					{
						if (gadget.mRoom == room)
							gadgets.push_back(&gadget);
					}
					return gadgets;
				}
				// Between two islands
				void addLink(int layer, int edge)
				{
					const std::vector<const Gadget*> gadgets = getGadgets(Room::CROSSING);
					if (gadgets.empty())
						return;
					const Gadget& gadget = *mRandom.pick(gadgets);
					const int x = edge + (mKit.mHasShelves ? 33 : std::max<int>(gadget.mSize + 8, 72));
					const int y = mAct.mSurface[layer][(size_t)edge];
					if (!isClear(x - gadget.mSize + (mKit.mHasShelves ? 16 : 0), x + gadget.mSize, y - 100, y + 100) || isInArea(x - gadget.mSize, x + gadget.mSize, y - 100, y + 100))
						return;
					for (const Object& object : mAct.mObjects)
					{
						if (object.mType == SPRING && std::abs(object.mX - x) < gadget.mSize + 30 && object.mY > y && object.mY < y + 620)
							return;
					}
					addObject(x, y + gadget.mUp, gadget.mType, gadget.mSubtype);
				}

				// ----- Ways up to an island, from what's below its left end -----

				struct Area
				{
					int mFromX = 0, mToX = 0, mFromY = 0, mToY = 0;
				};
				std::vector<Area> mAreas;		// Something moves through them

				bool isInArea(int fromX, int toX, int fromY, int toY) const
				{
					for (const Area& area : mAreas)
					{
						if (area.mFromX <= toX && area.mToX >= fromX && area.mFromY <= toY && area.mToY >= fromY)
							return true;
					}
					return false;
				}
				bool isOpen(int fromX, int toX, int fromY, int toY)
				{
					if (fromX < 0 || fromY >= toY || toX >= getX() || isInArea(fromX, toX, fromY, toY) || !isClear(fromX, toX, fromY, toY))
						return false;
					for (const Object& object : mAct.mObjects)
					{
						if (isMoving(object.mType) && object.mX > fromX - 80 && object.mX < toX + 80 && object.mY > fromY - 60 && object.mY < toY + 60)
							return false;
						// Nothing to stand on that a spring throws the character at from below
						if (object.mType == SPRING && object.mX > fromX - 24 && object.mX < toX + 24 && object.mY > fromY && object.mY < toY + 400)
							return false;
					}
					return !hasMushroom(fromX, toX, fromY, toY);
				}
				// Nothing should grow through one of the big ones, or between its cap and the ground
				bool hasMushroom(int fromX, int toX, int fromY, int toY) const
				{
					if (mTheme.mZone != 7)
						return false;
					for (const Object& object : mAct.mObjects)
					{
						if (object.mType == 0x23 && object.mX > fromX - 40 && object.mX < toX + 40 && object.mY > fromY && object.mY < toY + 16)
							return true;
					}
					return false;
				}
				void keepOpen(int fromX, int toX, int fromY, int toY)
				{
					Area area;
					area.mFromX = fromX;
					area.mToX = toX;
					area.mFromY = fromY;
					area.mToY = toY;
					mAreas.push_back(area);
				}
				// The ground there, if it's more or less level and nothing is in the way on it
				int getFloor(int layer, int fromX, int toX, int tolerance = 6, bool isEmpty = true) const
				{
					if (fromX < 0 || toX >= getX())
						return -1;
					const int floor = getSupport(layer, (fromX + toX) / 2);
					for (int x = fromX; x <= toX; x += 4)
					{
						if (floor < 0 || std::abs(getSupport(layer, x) - floor) > tolerance)
							return -1;
					}
					for (const Object& object : mAct.mObjects)
					{
						if (object.mX > fromX - 20 && object.mX < toX + 20 && object.mY > floor - 130 && object.mY < floor + 8 && object.mType != PATH_SWAPPER && (object.mType != 0x23 || mTheme.mZone != 7 || !isEmpty))
							return -1;
					}
					return floor;
				}

				bool isLevelBelow(int layer, int x, int floor) const		// For a spring: they never stand on a slope
				{
					for (int side = -16; side <= 16; side += 4)
					{
						if (std::abs(getSupport(layer, x + side) - floor) > 3)
							return false;
					}
					return true;
				}
				// Large platforms one over the other, with a spring at the left and the right end in turns
				bool addSpringTower(int layer, int column, int edge, int surface)
				{
					const int left = (column - 2) * PIECE;
					const int right = std::min(edge - 36, column * PIECE - 28);
					int floor = -1, total = 0, count = 0;
					for (int start = 0; start < 2; ++start)		// Which end it starts at depends on how many there are
					{
						const int x = (start == 0) ? right : (left + 40);
						floor = getFloor(layer, x - 24, x + 24);
						total = floor - surface;
						count = std::max(2, (total + 171) / 172);
						if (floor >= 0 && total >= 216 && total <= 690 && (count - 1) % 2 == start && isLevelBelow(layer, x, floor) && isOpen(x - 28, x + 28, surface - 112, floor - 24))
							break;
						floor = -1;
					}
					if (floor < 0 || !isOpen(left, left + PIECE * 2 - 1, surface - 112, floor - total / count + 48))
						return false;
					int y = floor;
					for (int k = 0; k < count; ++k)
					{
						const bool isRight = ((count - 1 - k) % 2 == 0);
						const int x = isRight ? right : (left + 40);
						if (k > 0 && mRandom.chance(50))		// Not just springs all the way up
						{
							bounce(layer, x - 14, y - 78);
							bounce(layer, x + 14, y - 158);
						}
						else
						{
							addObject(x, y - 8, SPRING, YELLOW_UP);
							for (int n = 0; n < 3; ++n)
								ring(x, y - 64 - n * 24);
						}
						if (k == count - 1)
							break;
						y = (floor - total * (k + 1) / count) & ~15;
						// Some reach further out
						const int more = isOpen(left - PIECE * 2, left - 1, y - 112, y + 48) ? mRandom.get(3) : isOpen(left - PIECE, left - 1, y - 112, y + 48) ? mRandom.get(2) : 0;
						bool isOverLand = true;
						for (int x2 = left - more * PIECE - 8; x2 < left && more > 0; x2 += 8)
							isOverLand = isOverLand && getSupport(layer, x2) > y + 112;
						const int wide = isOverLand ? more : 0;
						addPlatform(column - 2 - wide, 2 + wide, y);
						addPost(layer, column - 1 - mRandom.get(2 + wide), y);
						if (wide > 0)
						{
							keepOpen(left - wide * PIECE, left - 1, y - 112, y + 48);
							if (mRandom.chance(50))
								monitor(left - wide * PIECE + 44, y);
							else
								ringsInTheAir(left - wide * PIECE / 2, y - 20, 80);
						}
						else if (mRandom.chance(35))
							monitor(left + PIECE, y);
					}
					keepOpen(left, left + PIECE * 2 - 1, surface - 112, floor - 24);
					return true;
				}
				// A climb from far away: ledges, and always something else to get from one to the next. It also turns round sometimes
				bool addDiagonal(int layer, int column, int surface)
				{
					enum class Move { JUMP, SPRING, MUSHROOM, BALLOON, BALLOONS, GADGET, _NUM };
					struct Ledge
					{
						int mColumn, mCount, mY;
						Move mMove;				// To the one before in this list, that's the one over it
						bool mToLeft;			// Where that one is
						int mFromX, mToX;		// Between the two
					};
					const std::vector<const Gadget*> gadgets = getGadgets(Room::CROSSING);
					const bool hasGadgets = !gadgets.empty() && !mKit.mHasShelves && mTheme.mZone != 11;
					for (int tries = 0; tries < 40; ++tries)
					{
						std::vector<Ledge> ledges;
						const int firstCount = mRandom.between(1, 2);
						ledges.push_back({ column - firstCount, firstCount, (surface + mRandom.between(2, 3) * 16 + 8) & ~15, Move::JUMP, false, 0, 0 });
						int used[(int)Move::_NUM] = {};
						int last = -1;
						int springX = 0, springY = 0;
						bool isDone = false;
						while (true)
						{
							const Ledge& ledge = ledges.back();
							const int left = ledge.mColumn * PIECE, right = (ledge.mColumn + ledge.mCount) * PIECE;
							int support = 0x7fff, lowest = 0;
							for (int x = left - 56; x <= right + 8 && support >= 0; x += 8)
							{
								const int here = (ledge.mColumn >= 1 && x < getX()) ? getSupport(layer, x) : -1;
								support = std::min(support, here);
								lowest = std::max(lowest, here);
							}
							// Either there's level ground below it, or it's high enough over it: nothing that's partly inside of a slope
							const bool isLevelBelow = (support >= 0 && lowest - support <= 10);
							const int up = (ledge.mMove == Move::SPRING) ? 250 : (ledge.mMove == Move::MUSHROOM) ? 200 : 104;
							if (support < 0 || support - ledge.mY < (isLevelBelow ? std::max(64, std::min(getThickness() + 48, 84)) : std::max(112, getThickness() + 48)) || ledges.size() > 6 || !isOpen(left, right - 1, ledge.mY - up, ledge.mY + 40))
								break;
							isDone = (isLevelBelow && support - ledge.mY <= STEP + 26);		// It's still possible to jump that high
							if (isDone)
								break;
							const int floor = (support - ledge.mY <= 168) ? getFloor(layer, left - 60, left - 20) : -1;
							if (floor > ledge.mY && floor - ledge.mY <= 168 && this->isLevelBelow(layer, left - 36, floor) && isOpen(left - 64, left - 8, ledge.mY - 104, floor - 24))
							{
								springX = left - 36;
								springY = floor;
								isDone = true;
								break;
							}
							static const int CHANCES[(int)Move::_NUM] = { 12, 24, 24, 26, 20, 34 };
							int total = 0;
							const auto getChance = [&](int k)  { return (k == last || used[k] >= ((k == 0) ? 1 : 2) || (k == (int)Move::GADGET && !hasGadgets)) ? 0 : CHANCES[k]; };
							for (int k = 0; k < (int)Move::_NUM; ++k)
								total += getChance(k);
							int choice = mRandom.get(total), kind = 0;
							while (choice >= getChance(kind))
								choice -= getChance(kind++);
							const Move move = (Move)kind;
							last = kind;
							++used[kind];
							const int down = (move == Move::JUMP) ? mRandom.between(3, 4) * 16 : (move == Move::SPRING) ? mRandom.between(8, 9) * 16 : (move == Move::MUSHROOM) ? 112 :
											 (move == Move::BALLOON) ? 112 : (move == Move::BALLOONS) ? 192 : 80;
							const int gap = (move == Move::JUMP) ? mRandom.get(2) : (move == Move::SPRING || move == Move::MUSHROOM) ? 0 : (move == Move::BALLOONS) ? mRandom.between(1, 2) : 1;
							const int count = (move == Move::MUSHROOM) ? mRandom.between(1, 2) : (mRandom.chance(20) ? 3 : mRandom.between(1, 2));
							const bool toLeft = (ledges.size() >= 2 && mRandom.chance(40));
							Ledge next = { toLeft ? (ledge.mColumn + ledge.mCount + gap) : (ledge.mColumn - gap - count), count, ledge.mY + down, move, toLeft, 0, 0 };
							next.mFromX = toLeft ? right : (left - gap * PIECE);
							next.mToX = next.mFromX + gap * PIECE;
							if (gap > 0 && !isOpen(next.mFromX, next.mToX - 1, ledge.mY - 104, next.mY - 20))
								break;
							bool isFine = true;			// Not into the ones that are there already
							for (const Ledge& other : ledges)
								isFine = isFine && (next.mColumn >= other.mColumn + other.mCount || next.mColumn + next.mCount <= other.mColumn || next.mY - other.mY >= ((next.mMove == Move::SPRING) ? 300 : 190));
							if (!isFine)
								break;
							ledges.push_back(next);
						}
						if (!isDone || ledges.size() < 2)
							continue;
						if (springY > 0)
						{
							addObject(springX, springY - 8, SPRING, YELLOW_UP);
							for (int k = 0; k < 3; ++k)
								ring(springX, springY - 70 - k * 24);
						}
						for (size_t n = ledges.size(); n-- > 0; )
						{
							const Ledge& ledge = ledges[n];
							const int left = ledge.mColumn * PIECE, right = (ledge.mColumn + ledge.mCount) * PIECE;
							addPlatform(ledge.mColumn, ledge.mCount, ledge.mY);
							addPost(layer, ledge.mColumn + mRandom.get(ledge.mCount), ledge.mY);
							int up = 104;
							if (n > 0)
							{
								const int end = ledge.mToLeft ? (left + 36) : (right - 36);
								const int middle = (ledge.mFromX + ledge.mToX) / 2;
								switch (ledge.mMove)
								{
									case Move::SPRING:
										up = 250;
										addObject(end, ledge.mY - 8, SPRING, YELLOW_UP);
										for (int k = 0; k < 3; ++k)
											ring(end, ledge.mY - 64 - k * 24);
										break;
									case Move::MUSHROOM:
									{
										up = 200;
										Visitor visitor;
										visitor.mX = ledge.mToLeft ? (left + 48) : (right - 48);
										visitor.mY = ledge.mY;
										visitor.mKind = VisitorKind::MUSHROOM;
										visitor.mLayer = (int8_t)layer;
										mAct.mVisitors.push_back(visitor);
										break;
									}
									case Move::BALLOON:
										bounce(layer, middle, ledge.mY - 78);
										break;
									case Move::BALLOONS:
									{
										const int side = (ledge.mToLeft ? -1 : 1) * (ledge.mToX - ledge.mFromX) / 5;
										bounce(layer, middle - side, ledge.mY - 78);
										bounce(layer, middle + side, ledge.mY - 158);
										break;
									}
									case Move::GADGET:
									{
										const Gadget& gadget = *mRandom.pick(gadgets);
										addObject(middle, ledge.mY - 40 + gadget.mUp, gadget.mType, gadget.mSubtype);
										break;
									}
									default:
										break;
								}
								if (ledge.mToX > ledge.mFromX)
									keepOpen(ledge.mFromX, ledge.mToX - 1, ledges[n - 1].mY - 104, ledge.mY - 20);
							}
							const int free = ledge.mToLeft ? (right - 40) : (left + 40);		// The other end
							if (ledge.mCount > 1 && mRandom.chance(50))
								monitor(free, ledge.mY);
							else if (ledge.mCount > 1 || ledge.mMove == Move::JUMP)
								ringsInTheAir(free + (ledge.mToLeft ? -16 : 16), ledge.mY - 20, 80);
							keepOpen(left, right - 1, ledge.mY - up, ledge.mY + 40);
						}
						return true;
					}
					return false;
				}
				// A piece of land halfway up, with other ways to get there and on from there
				bool addStop(int layer, int column, int edge, int surface)
				{
					if (mIsAtStop)
						return false;
					for (int tries = 0; tries < 14; ++tries)
					{
						const int count = mRandom.between(2, 4);
						const int one = column - count - ((tries & 1) ? 1 : 0);
						const int y = surface + ((tries < 7) ? mRandom.between(6, 9) : mRandom.between(2, 3)) * 16;
						if (one < 2)
							continue;
						Island island;
						if (!makeIsland(island, y, count, false, (count >= 3) ? pickShape(0) : Shape::PLAIN) || !fits(island, layer, one, column + 1))
							continue;
						int first = 0, last = (int)island.mSurface.size() - 1;
						while (first < last && island.mSurface[(size_t)first] < 0)
							++first;
						while (last > first && island.mSurface[(size_t)last] < 0)
							--last;
						const int end = one * PIECE + last;
						const int high = island.mSurface[(size_t)last];
						const int rise = high - surface;
						if (edge - end < 40 || edge - end > 150 || rise > 150 || rise < -40)
							continue;
						const std::vector<Column> columns = mColumns;
						const Act act = mAct;
						const std::vector<Area> areas = mAreas;
						const std::vector<LoopArea> loops = mLoopAreas;
						const std::vector<Pillar> pillars = mPillars;
						place(island, layer, one);
						const std::vector<int16_t>* on = mOn;
						mOn = &mAct.mSurface[layer];
						bool isFine = true;
						if (rise > STEP)
						{
							const int x = end - 40;
							isFine = isLevel(x - 20, x + 20);
							if (isFine && mRandom.chance(50))
								addObject(x, high - 8, SPRING, YELLOW_UP);
							else if (isFine)
							{
								Visitor visitor;
								visitor.mX = x;
								visitor.mY = high;
								visitor.mKind = VisitorKind::MUSHROOM;
								visitor.mLayer = (int8_t)layer;
								mAct.mVisitors.push_back(visitor);
								isFine = (rise <= 128);
							}
							for (int k = 0; k < 3; ++k)
								ring(x, high - 80 - k * 24);
							keepOpen(x - 30, x + 30, high - 260, high - 24);
						}
						mOn = on;
						Way way = Way::SPRING;
						mIsAtStop = true;
						isFine = isFine && addWayUp(layer, one, one * PIECE + first, island.mSurface[(size_t)first], way);
						mIsAtStop = false;
						if (isFine)
						{
							if (count >= 3)
							{
								mOn = &mAct.mSurface[layer];
								const int x = one * PIECE + (first + last) / 2 - 20;
								if (isLevel(x - 24, x + 24) && isFree(x, 60))
									monitor(x, ground(x));
								mOn = on;
							}
							return true;
						}
						mColumns = columns;
						mAct = act;
						mAreas = areas;
						mLoopAreas = loops;
						mPillars = pillars;
					}
					return false;
				}
				bool mIsAtStop = false;
				bool addWhirlwind(int layer, int edge, int surface)
				{
					const int x = edge - 44;
					const int floor = getFloor(layer, x - 28, x + 28, 16);
					const int total = floor - surface;
					if (floor < 0 || total < 130 || total > 700 || !isOpen(x - 32, x + 32, surface - 112, floor - 24))
						return false;
					Whirlwind whirlwind;
					whirlwind.mX = x;
					whirlwind.mTop = surface;
					whirlwind.mBottom = floor;
					mAct.mWhirlwinds.push_back(whirlwind);
					for (int y = floor - 100; y > surface + 20; y -= 72)
						ring(x, y);
					keepOpen(x - 32, x + 32, surface - 112, floor - 24);
					return true;
				}
				// Mushroom Hill: hold on to it and pull, it goes up by 16 pixels each time
				bool addElevator(int layer, int edge, int surface)
				{
					const int x = edge - 112;		// Between two blocks, for its pole
					const int floor = getFloor(layer, x - 66, x + 66, 20, false);
					const int total = floor - surface;
					if (floor < 0 || total < 170 || total > 700 || !isOpen(x - 70, x + 70, surface - 130, floor - 36))
						return false;
					const int y = (floor - 144) & ~15;
					addObject(x, y, 0x06, (uint8_t)((y + 79 + 24 - surface + 15) / 16));
					addObject(x, floor - 4, 0x2f, 0x1a);		// Some grass at the foot of the pole, see "paintPoles"
					for (int k = floor - 190; k > surface - 10; k -= 64)
						ring(x + 50, k);
					keepOpen(x - 70, x + 70, surface - 130, floor - 24);
					return true;
				}
				// Sandopolis: platforms on an arm; they swing from the lowest to the highest place when someone's on them
				bool addArms(int layer, int edge, int surface)
				{
					const int right = edge - 46;
					for (int count = 1; count <= 2; ++count)
					{
						const int x = right - (count - 1) * 88;		// Of the first one
						const int floor = getFloor(layer, x - 64, x + 16);
						const int total = floor - surface;
						if (floor < 0)
							continue;
						for (int links = 3; links <= 8; ++links)
						{
							const int radius = 16 * (links + 1);
							const int highest = 32 + count * radius * 2 + (count - 1) * 40;		// Of the last one, from the ground
							if (total > highest + 56 || total < highest - 90)
								continue;
							if (!isOpen(x - radius - 60, right + 36, floor - highest - 60, floor - 34))
								continue;
							int y = floor - 16 - radius;
							for (int k = 0; k < count; ++k)
							{
								addObject(x + k * 88, y, 0x43, (uint8_t)(0x10 + links));
								y -= radius * 2 + 40;
							}
							keepOpen(x - radius - 60, right + 36, floor - highest - 60, floor - 34);
							return true;
						}
					}
					return false;
				}
				// Carnival Night: from one balloon to the next
				bool addBalloons(int layer, int edge, int surface)
				{
					const int x = edge - 54;
					const int floor = getFloor(layer, x - 40, x + 40, 20);
					const int total = floor - surface;
					if (floor < 0 || total < 150 || total > 660 || !isOpen(x - 46, x + 46, surface - 112, floor - 24))
						return false;
					static const uint8_t COLORS[3] = { 0x01, 0x02, 0x04 };
					int side = mRandom.chance(50) ? 1 : -1;
					int color = mRandom.get(3);
					for (int y = floor - 74;; y -= 80)
					{
						addObject(x + side * 22, y, 0x41, COLORS[color % 3]);
						if (y <= surface + 56)
							break;
						side = -side;
						++color;
					}
					keepOpen(x - 46, x + 46, surface - 112, floor - 24);
					return true;
				}
				bool addFans(int layer, int column, int edge, int surface)
				{
					const int x = edge - 52;
					const int floor = getFloor(layer, x - 42, x + 42);
					const int total = floor - surface;
					if (floor < 0 || total < 130 || total > 500 || !isOpen(x - 44, x + 44, surface - 112, floor - 24))
						return false;
					int y = floor;
					int rest = total;
					if (total > 264)
					{
						const int half = std::min(240, total / 2 + 20) & ~15;
						const int platform = (floor - half) & ~15;
						if (!isOpen((column - 1) * PIECE, column * PIECE - 1, platform - 16, platform + 32))
							return false;
						addObject(x, y, 0x46, (uint8_t)(0x90 + std::max(0, (floor - platform + 36 + 15) / 16 - 4)));
						addPlatform(column - 1, 1, platform);
						y = platform;
						rest = platform - surface;
					}
					addObject(x, y, 0x46, (uint8_t)(0x90 + std::max(0, (rest + 36 + 15) / 16 - 4)));
					for (int k = floor - 80; k > surface + 20; k -= 48)
						ring(x, k);
					keepOpen(x - 44, x + 44, surface - 112, floor - 24);
					return true;
				}
				bool addCannon(int layer, int edge, int surface)
				{
					const int x = edge - 150;
					const int floor = getFloor(layer, x - 48, x + 48, 3);
					const int total = floor - surface;
					if (floor < 0 || total < 190 || total > 470 || !isOpen(x - 52, edge - 8, surface - 170, floor - 90) || !isOpen(x - 52, x + 52, floor - 90, floor - 24))
						return false;
					addObject(x, floor - 24, 0x42, 0x00);
					for (int k = 0; k < 6; ++k)
						ring(x + 14 + k * 15, floor - 100 - k * (total - 60) / 5);
					keepOpen(x - 52, edge - 8, surface - 170, floor - 24);
					return true;
				}
				// Platforms that go up and down, always the next one at the bottom while this one is at the top
				bool addMovers(int layer, int column, int edge, int surface)
				{
					const bool isSolid = (mTheme.mZone == 9);		// These can't be jumped through: never down to someone's head
					const int first = isSolid ? 120 : 66;
					for (int count = 1; count <= 4; ++count)
					{
						const int right = edge - ((isSolid && count % 2 != 0) ? 88 : 54);		// Not too far from the platform next to the first one
						const int left = right - 100;
						const int start = (count % 2 != 0) ? right : left;
						const int floor = isSolid ? getFloor(layer, left - 48, edge - 10, 12) : getFloor(layer, start - 44, start + 44);
						const int total = floor - surface;
						if (floor < 0 || !isOpen(start - 48, start + 46, surface - 130, floor - 24) || !isOpen(left - 48, edge - 8, surface - 130, floor - (isSolid ? 24 : 100)))
							continue;
						const int each = (total - first - count * 128) / count;
						if (total < first || each < -24 || each > 48)
							continue;
						for (int k = 0; k < count; ++k)
						{
							const bool isRight = ((count - 1 - k) % 2 == 0);
							const int low = floor - first - k * (128 + each) + 33;
							addObject(isRight ? right : left, isSolid ? (low - 64) : low, isSolid ? 0x2d : 0x51, isSolid ? 0x05 : 0x04, k % 2 != 0);
							for (int n = 0; n < 2; ++n)
								ring((isRight ? right : left) - 12 + n * 24, low - 33 - 150);
						}
						if (isSolid)
							addPlatform(column - 2, 1, floor - STEP);
						keepOpen(left - 48, edge - 8, surface - 130, floor - 24);
						return true;
					}
					return false;
				}
				// Marble Garden: a block that starts to rise when stepping on it. It would never stop, that's what the lift is for
				bool addRisers(int layer, int edge, int surface)
				{
					const int x = edge - 36;
					const int floor = getFloor(layer, x - 44, x + 32);
					const int total = floor - surface;
					if (floor < 0 || total < 170 || total > 690 || !isOpen(x - 44, x + 34, surface - 130, floor - 24))
						return false;
					Lift lift;
					lift.mX = x;
					lift.mTop = surface + 33;
					lift.mBottom = floor - 60 + 33;
					addObject(x, lift.mBottom, 0x51, 0x07);
					mAct.mLifts.push_back(lift);
					for (int y = floor - 150; y > surface - 10; y -= 64)
						ring(x, y);
					keepOpen(x - 44, x + 34, surface - 130, floor - 24);
					return true;
				}
				// Death Egg: each of them goes a quarter of a circle, 128 pixels up; to the right and to the left in turns
				bool addPads(int layer, int edge, int surface)
				{
					for (int count = 1; count <= 4; ++count)
					{
						int fromX[4], toX[4];		// Of the middle
						for (int k = count - 1; k >= 0; --k)
						{
							const bool isToRight = ((count - 1 - k) % 2 == 0);
							toX[k] = (k == count - 1) ? (edge - 36) : (fromX[k + 1] - 54);
							fromX[k] = toX[k] + (isToRight ? -128 : 128);
						}
						const int floor = getFloor(layer, fromX[0] - 30, fromX[0] + 30);
						const int total = floor - surface;
						if (floor < 0)
							continue;
						const int gap = std::min(std::max((total - count * 128) / (count + 1), 22), 54);
						const int last = total - count * (128 + gap);		// From the last one up to the island
						if (last < -50 || last > 56)
							continue;
						bool isOkay = true;
						for (int pass = 0; pass < 2 && isOkay; ++pass)
						{
							for (int k = 0; k < count && isOkay; ++k)
							{
								const int low = floor - gap - k * (128 + gap) + 8;		// Its middle
								const int minX = std::min(fromX[k], toX[k]) - 30, maxX = std::max(fromX[k], toX[k]) + 28;
								const int bottom = std::min(low + 14, floor - 24);
								if (pass == 0)
									isOkay = isOpen(minX, maxX, low - 128 - 64, bottom);
								else
								{
									if (toX[k] > fromX[k])
										addObject(toX[k] + 32, low, 0x4e, 0x07);
									else
										addObject(toX[k] + 160, low - 128, 0x4e, 0x37);
									keepOpen(minX, maxX, low - 128 - 64, bottom);
									ring(toX[k] - 12, low - 128 - 40);
									ring(toX[k] + 12, low - 128 - 40);
								}
							}
						}
						if (isOkay)
							return true;
					}
					return false;
				}

				// Mushroom Hill: a trunk with a cap at both ends. Whoever stands on the right one gets thrown up by the weight on the other one
				bool addCatapult(int layer, int column, int edge, int surface)
				{
					const int one = column - 1;
					const int left = one * PIECE;
					const int x = left + 96;
					if (one < 1)
						return false;
					const int floor = getFloor(layer, left, left + PIECE - 1, 0);
					const int total = floor - surface;
					if (floor < 0 || floor != mAct.mGround[(size_t)x] || (floor & (PIECE - 1)) != 64 || getGridAt(x / PIECE, floor + 24) != 0 || edge - x > 110 || total < 200 || total > 390 || !isOpen(x - 40, x + 40, surface - 112, floor - 40))
						return false;
					Column& target = mColumns[(size_t)one];
					{
						const int before = mGrid;
						mGrid = 0;
						paint(target, floor / PIECE, 0x01);
						mGrid = before;
					}
					addObject(left + 32, floor - 52, 0x13, 0x00);
					for (int k = 0; k < 6; ++k)
						ring(x, floor - 130 - k * 32);
					keepOpen(left, left + PIECE - 1, floor - 130, floor - 24);
					keepOpen(x - 40, x + 40, surface - 112, floor - 24);
					return true;
				}
				// IceCap: jump while it goes up, and it's higher each time. Blocks of snow are the steps
				bool addTrampoline(int layer, int edge, int surface)
				{
					const int x = edge - 88;
					const int floor = getFloor(layer, x - 100, x + 60, 24);
					const int total = floor - surface;
					if (floor < 0 || total < 210 || total > 420 || !isOpen(x - 100, x + 60, surface - 112, floor - 40))
						return false;
					const int y = std::min(floor - 100, surface + 200);
					addObject(x, y, 0xba, 0x00);
					bool isLeft = true;
					for (int step = floor - 60; ; step -= 68, isLeft = !isLeft)		// Up to where it's no problem to get onto it
					{
						addObject(x - (isLeft ? 80 : 130), step, 0xbb, 0x00);
						if (step <= y + 60)
							break;
					}
					for (int k = 0; k < 4; ++k)
						ring(x, y - 80 - k * 28);
					keepOpen(x - 150, x + 60, surface - 112, floor - 24);
					return true;
				}

				bool addWay(Way way, int layer, int column, int edge, int surface)
				{
					switch (way)
					{
						case Way::SPRING:		return addSpringTo(layer, edge, surface);
						case Way::STAIRS:		return addStairs(layer, column, surface);
						case Way::SPRING_TOWER:	return addSpringTower(layer, column, edge, surface);
						case Way::DIAGONAL:		return addDiagonal(layer, column, surface);
						case Way::WHIRLWIND:	return addWhirlwind(layer, edge, surface);
						case Way::ELEVATOR:		return addElevator(layer, edge, surface);
						case Way::ARMS:			return addArms(layer, edge, surface);
						case Way::BALLOONS:		return addBalloons(layer, edge, surface);
						case Way::FANS:			return addFans(layer, column, edge, surface);
						case Way::CANNON:		return addCannon(layer, edge, surface);
						case Way::MOVERS:		return addMovers(layer, column, edge, surface);
						case Way::RISERS:		return addRisers(layer, edge, surface);
						case Way::PADS:			return addPads(layer, edge, surface);
						case Way::CATAPULT:		return addCatapult(layer, column, edge, surface);
						case Way::TRAMPOLINE:	return addTrampoline(layer, edge, surface);
						case Way::STOP:			return addStop(layer, column, edge, surface);
						case Way::RISING_SAND:	return addRisingSand(layer, edge, surface);
						default:				return false;
					}
				}
				// Always something else than the last time, if there's room for it
				bool addWayUp(int layer, int column, int edge, int surface, Way& outWay)
				{
					int weights[NUM_WAYS] = {};
					weights[(int)Way::SPRING] = 20;
					weights[(int)Way::SPRING_TOWER] = 26;
					weights[(int)Way::DIAGONAL] = 9;
					weights[(int)Way::STOP] = 70;
					weights[(int)Way::WHIRLWIND] = (mTheme.mZone == 5) ? 60 : 16;
					const auto addOwn = [&](Way way, int weight)  { weights[(int)way] = weight; };
					switch (mTheme.mZone)
					{
						case 2:		addOwn(Way::MOVERS, 45);  addOwn(Way::RISERS, 45);  break;
						case 3:		addOwn(Way::BALLOONS, 40);  addOwn(Way::FANS, 35);  addOwn(Way::CANNON, 40);  addOwn(Way::WHIRLWIND, 0);  break;
						case 5:		addOwn(Way::TRAMPOLINE, 80);  break;
						case 7:		addOwn(Way::ELEVATOR, 60);  addOwn(Way::CATAPULT, 90);  break;
						case 8:		addOwn(Way::ARMS, 50);  addOwn(Way::RISING_SAND, 110);  break;
						case 9:		addOwn(Way::MOVERS, 70);  break;
						case 11:	addOwn(Way::PADS, 80);  addOwn(Way::WHIRLWIND, 0);  break;
						default:	break;
					}
					for (int k = 0; k < NUM_WAYS; ++k)
					{
						weights[k] = weights[k] * 12 / (1 + mAct.mWayKinds[k] * 2);
						if (mAct.mWayKinds[k] >= ((k == (int)Way::DIAGONAL || (k == (int)Way::WHIRLWIND && mTheme.mZone != 5)) ? 2 : 3))
							weights[k] = 0;
						if (k == mLastWays[0])
							weights[k] = std::min(weights[k], 1);
						else if (k == mLastWays[1])
							weights[k] /= 4;
					}
					while (true)
					{
						int total = 0;
						for (const int weight : weights)
							total += weight;
						if (total == 0)
							break;
						int choice = mRandom.get(total);
						int way = 0;
						while (choice >= weights[way])
							choice -= weights[way++];
						weights[way] = 0;
						if (!addWay((Way)way, layer, column, edge, surface))
							continue;
						outWay = (Way)way;
						++mAct.mWayKinds[way];
						mLastWays[1] = mLastWays[0];
						mLastWays[0] = way;
						return true;
					}
					// The usual stairs: only if there's nothing else
					if (mAct.mWayKinds[(int)Way::STAIRS] >= 1 || !addWay(Way::STAIRS, layer, column, edge, surface))
						return false;
					outWay = Way::STAIRS;
					++mAct.mWayKinds[(int)Way::STAIRS];
					return true;
				}
				int mLastWays[2] = { -1, -1 };

				// Most places are too narrow, and having a look first is a lot quicker than building something for nothing. Roughly the same as "fits", which knows it exactly
				bool mayFit(int layer, int column, int to, int y, int count)
				{
					const int ROOM = 126, EDGE = 64;
					if (column + count > to)
						return false;
					const int from = column * PIECE + EDGE, end = (column + count) * PIECE;
					for (int x = from; x < end; x += 32)
					{
						const int support = getSupport(layer, x);
						const int underside = y + ((x < from + 96) ? 112 : 80);
						if (support < 0 || support - underside < ROOM || (mAct.mGround[(size_t)x] < 0 && nullptr == getPit(x)) || !isClear(x, x, y - 80, underside + ROOM - 20) || isInArea(x, x, y - 20, underside - 20))
							return false;
					}
					for (int away = 4; away < 116; away += 8)
					{
						for (const int x : { from - away, end + away })
						{
							if (x < 0 || x >= (int)mAct.mGround.size())
								continue;
							if (isInTheWay(mAct.mGround[(size_t)x], y + 16, y + 100) || (layer == 1 && mAct.mSurface[0][(size_t)x] >= 0 && isInTheWay(mAct.mSurface[0][(size_t)x], y + 16, y + 100)))
								return false;
						}
					}
					return true;
				}

				// One more island behind the one that ends at "before". Moves the column to where there's room for something else again
				bool addNext(int layer, int base, int& column, int to, int& before, int height = -1, bool isOnPillars = false)
				{
					const Style& style = mStyle;
					const bool isBehindChain = (height >= 0);
					if (!isBehindChain)
						height = mAct.mSurface[layer][(size_t)before];
					const int nearest = before / PIECE + 1;
					int built = 0;
					for (int tries = 0; tries < 30; ++tries)
					{
						const int one = nearest + (((tries & 1) != 0) ? 1 : 0);
						if (one >= to - 2)
							return false;
						Island island;
						const int count = (tries < 10) ? mRandom.between(style.mShortest + 1, style.mLongest + 3) : (tries < 20) ? mRandom.between(3, 5) : mRandom.between(2, 3);
						const int y = std::max(base - 112, std::min(height + mRandom.between(-3, 5) * 16, base + 112));
						if (one * PIECE - before > 196 || !mayFit(layer, one, to, y, isOnPillars ? 3 : count))
							continue;
						if (++built > 10)
							return false;
						if (!makeIsland(island, y, isOnPillars ? 3 : count, tries < 4 && mRandom.chance(style.mThick), isOnPillars ? Shape::PLAIN : (tries < 20) ? pickShape(layer) : Shape::MIXED, isOnPillars) || !fits(island, layer, one, to))
							continue;
						int first = 0, last = (int)island.mSurface.size() - 1;
						while (first < last && island.mSurface[(size_t)first] < 0)
							++first;
						while (last > first && island.mSurface[(size_t)last] < 0)
							--last;
						const int surface = island.mSurface[(size_t)first];
						const int gap = one * PIECE + first - before;
						if (surface < height - STEP + 8 || surface > height + 112 || gap < 72 || gap > 196)
							continue;
						place(island, layer, one);
						// Over the gap: nothing, or something to step on
						if (gap >= 150 && !isBehindChain && mRandom.chance(50))
							addLink(layer, before);
						before = one * PIECE + last;
						furnish(layer, one * PIECE + first, before, island.mColumns.size() >= 6);
						column = one + (int)island.mColumns.size() + mRandom.between(style.mNear, style.mFar) + (mRandom.chance(75) ? 1 : 0);
						return true;
					}
					return false;
				}
				// Something to step on or to bounce off, between two ledges
				bool addStone(int x, int y, int size)
				{
					const std::vector<const Gadget*> gadgets = getGadgets(Room::CROSSING);
					switch (mTheme.mZone)
					{
						case 3:
						{
							static const uint8_t COLORS[3] = { 0x01, 0x02, 0x04 };
							for (int k = 0; k < size; ++k)
								addObject(x + (k * 2 - size + 1) * 50, y - 8 - k * 20, 0x41, COLORS[mRandom.get(3)]);
							break;
						}
						case 5:
							for (int k = 0; k < size; ++k)
								addObject(x + (k * 2 - size + 1) * 46, y + 16 - k * 24, 0xbb, 0x00);
							break;
						case 2:
						case 9:
						{
							const Gadget& gadget = *mRandom.pick(gadgets);
							addObject(x, y + gadget.mUp, gadget.mType, gadget.mSubtype);
							break;
						}
						default:
						{
							for (int k = 0; k < size; ++k)
							{
								Visitor visitor;
								visitor.mX = x + (k * 2 - size + 1) * 54;
								visitor.mY = y + 40 - k * 20;
								visitor.mUp = 60;
								visitor.mKind = VisitorKind::BALLOON;
								visitor.mLayer = 0;
								mAct.mVisitors.push_back(visitor);
							}
							break;
						}
					}
					ringsInTheAir(x, y - 96, 60);
					return true;
				}
				bool addFork(int& column, int to, int& before)
				{
					const std::vector<int16_t>& land = mAct.mGround;
					// No need to try if there can't be anything: it has to be far enough over the ground there
					const auto isRoom = [&](int edge, int y)
					{
						for (int x = edge + 160; x <= edge + 320; x += 32)
						{
							if (x >= (int)land.size() || land[(size_t)x] < y + 170)
								return false;
						}
						return true;
					};
					for (int x = std::max((column - 2) * PIECE, 128); x < (column + 3) * PIECE && x < (to - 5) * PIECE; x += 4)
					{
						const int high = land[(size_t)(x - 8)];
						if (high < 0 || land[(size_t)(x + 8)] < high + 90 || std::abs(land[(size_t)(x - 60)] - high) > 24 || !isRoom(x, high))
							continue;
						int next = column, end = x;
						if (!addNext(0, high, next, to, end, high))
							return false;
						column = next;
						before = end;
						++mAct.mForks;
						return true;
					}
					// A long slope: some platforms lead straight on from its top
					for (int x = std::max((column - 2) * PIECE, 128); x < (column + 4) * PIECE && x < (to - 10) * PIECE; x += 8)
					{
						const int high = land[(size_t)x];
						if (high < 0 || std::abs(land[(size_t)(x - 60)] - high) > 10 || land[(size_t)(x + 24)] <= high)
							continue;
						int y = (high - mRandom.between(2, 3) * 16) & ~15;
						const int room = std::max(84, getThickness() + 36);
						int first = x / PIECE + 1;
						while ((first + 1) * PIECE - x <= 200 && land[(size_t)(first * PIECE)] < y + room)
							++first;
						while (y > high - STEP && land[(size_t)(first * PIECE)] < y + room)
							y -= 16;
						const int length = mRandom.between(1, 2);
						for (int count = 1; count <= 6; ++count)
						{
							int column2 = first, end = 0;
							bool isFine = true;
							std::vector<std::pair<int, int>> parts;		// Column and length
							for (int k = 0; k < count && isFine; ++k)
							{
								const int size = (k % 2 == 0) ? length : (3 - length);
								const int left = column2 * PIECE;
								end = left + size * PIECE;
								if (end + PIECE * 3 > to * PIECE)
									return false;
								for (int i = left; i < end && isFine; i += 16)
									isFine = (land[(size_t)i] >= y + room);
								isFine = isFine && isOpen(left, end - 1, y - 110, y + 60);
								parts.push_back(std::make_pair(column2, size));
								column2 += size + 1;
							}
							if (!isFine)
								break;
							if (!isRoom(end, y))
								continue;
							int next = column, before2 = end;
							if (!addNext(0, y + 32, next, to, before2, y))
								continue;
							bool wasLand = false;
							for (size_t n = 0; n < parts.size(); ++n)
							{
								const int one = parts[n].first, size = parts[n].second;
								const int middle = one * PIECE + size * PIECE / 2;
								// Not ledge after ledge: something else in between, and not all at the same height
								if (n > 0 && wasLand && addStone(middle, y, size))
								{
									wasLand = false;
									keepOpen(one * PIECE, (one + size) * PIECE - 1, y - 110, y + 50);
									continue;
								}
								wasLand = true;
								const int here = y - ((n > 0 && n + 1 < parts.size()) ? mRandom.get(3) * 16 : 0);
								addPlatform(one, size, here);
								keepOpen(one * PIECE, (one + size) * PIECE - 1, y - 110, y + 50);
								if (size == 1 || mRandom.chance(60))
									ringsInTheAir(middle, here - 20, 90);
								else
									monitor(one * PIECE + PIECE, here);
							}
							column = next;
							before = before2;
							++mAct.mForks;
							return true;
						}
						return false;
					}
					return false;
				}
				// The middle route's end: over to where the ground comes back up to it
				void addJoin(int before)
				{
					const std::vector<int16_t>& land = mAct.mGround;
					const int high = mAct.mSurface[0][(size_t)before];
					int wall = before + 40;
					while (wall < before + 1300 && wall < (int)land.size() && (land[(size_t)wall] < 0 || land[(size_t)wall] > high + 330))		// Falling down there is fine
						wall += 4;
					if (wall >= before + 1300 || wall >= (int)land.size() || land[(size_t)wall] < high - 140 || wall - before <= 190)
						return;
					const int goal = land[(size_t)wall];
					const std::vector<const Gadget*> gadgets = getGadgets(Room::CROSSING);
					int from = before, y = high;
					for (int k = 0; k < 7 && wall - from > 210; ++k)
					{
						// Not the same thing all the time
						int left = 0, size = 0, next = 0;
						for (int tries = 0; tries < 24 && size == 0; ++tries)
						{
							static const int8_t MORE[6] = { 0, 1, -1, 2, 3, -2 };
							left = ((from + 72 + PIECE - 1) / PIECE + ((tries / 6) & 1)) * PIECE;
							size = (k % 2 == 0 && tries < 12 && mRandom.chance(50)) ? 2 : 1;
							next = (std::max(y - 48, std::min(goal, y + 64)) & ~15) + MORE[tries % 6] * 16;
							if (left - from > 215 || left + size * PIECE > wall - 24 || !isOpen(left, left + size * PIECE - 1, next - 84, next + 44))
								size = 0;
						}
						if (size == 0)
							return;
						const bool isGadget = !gadgets.empty() && !mKit.mHasShelves && mTheme.mZone != 11 && k % 2 != 0 && mRandom.chance(65);
						if (isGadget)
						{
							const Gadget& gadget = *mRandom.pick(gadgets);
							const int x = from + 84 + gadget.mSize;
							addObject(x, y + gadget.mUp, gadget.mType, gadget.mSubtype);
							keepOpen(from + 20, x + gadget.mSize + 10, y - 100, y + 60);
							ringsInTheAir(x, y - 40, 60);
							from = x + gadget.mSize;
							continue;
						}
						addPlatform(left / PIECE, size, next);
						keepOpen(left, left + size * PIECE - 1, next - 84, next + 44);
						if (size > 1)
							monitor(left + PIECE + 30, next);
						else
							ringsInTheAir(left + PIECE / 2, next - 20, 90);
						y = next;
						from = left + size * PIECE;
					}
				}
				Shape pickShape(int layer)
				{
					if (mRandom.chance(mCharacter->mWoven * 2 / 3))
						return Shape::WOVEN;
					if (mRandom.chance(std::min(20, (int)getStretches(mTheme).size() * 2)))
						return Shape::STRETCH;
					// What this act has, and now and then what the zone usually has
					const Shape shape = mRandom.pick(mRandom.chance(75) ? mCharacter->mShapes : getShapes());
					return (shape == Shape::LOOP && layer == 0) ? Shape::WAVES : shape;
				}
				// A stretch without land: from one thing to the next one, mostly what the zone has. Whoever falls is on the route below
				bool addChain(int layer, int base, int& column, int to, int& before)
				{
					const int height = mAct.mSurface[layer][(size_t)before];
					const std::vector<const Gadget*> gadgets = getGadgets(Room::CROSSING);
					const int zone = mTheme.mZone;
					enum Kind { PLATFORMS, GADGETS, BALLOONS, SNOW };
					Kind kind = PLATFORMS;
					if (zone == 3 && mRandom.chance(65))
						kind = BALLOONS;
					else if (zone == 5 && mRandom.chance(70))
						kind = SNOW;
					else if (!gadgets.empty() && !mKit.mHasShelves && zone != 3 && mRandom.chance(70))
						kind = GADGETS;
					const int count = mRandom.between(2, 4);
					const int size = (kind == GADGETS) ? gadgets.front()->mSize : 16;
					const int pitch = (kind == PLATFORMS) ? PIECE * 2 : (kind == GADGETS) ? (size * 2 + 72) : (kind == BALLOONS) ? 124 : 112;
					const int first = (kind == PLATFORMS) ? ((before / PIECE + 2) * PIECE - (((before % PIECE) < 40) ? PIECE : 0) + PIECE / 2) : (before + size + 72);
					const int last = first + (count - 1) * pitch;
					const int half = (kind == PLATFORMS) ? PIECE / 2 : size;
					if (last / PIECE + 4 > to || first - half - before > 190 || !isOpen(before + 30, last + half + 60, height - 130, height + 110))
						return false;
					for (int x = before + 20; x < last + 100; x += 8)
					{
						if (mAct.mGround[(size_t)x] < 0 || getSupport(layer, x) < height + 210)
							return false;
					}
					int end = last + half;
					if (!addNext(layer, base, column, to, end, height))
						return false;
					int high = height;
					for (int k = 0; k < count; ++k)
					{
						const int x = first + k * pitch;
						if (kind == PLATFORMS)
						{
							high = height + ((k % 2 != 0) ? 0 : (mRandom.chance(50) ? 32 : -32));
							addPlatform(x / PIECE, 1, high);
							high &= ~15;
						}
						else if (kind == GADGETS)
						{
							const Gadget& gadget = *gadgets[(size_t)k % gadgets.size()];
							addObject(x, high + gadget.mUp, gadget.mType, gadget.mSubtype);
						}
						else if (kind == BALLOONS)
						{
							static const uint8_t COLORS[3] = { 0x01, 0x02, 0x04 };
							addObject(x, height - 8 - ((k % 2 != 0) ? 24 : 0), 0x41, COLORS[k % 3]);
						}
						else
						{
							high = height + ((k % 2 != 0) ? -28 : 12);
							addObject(x, high + 16, 0xbb, 0x00);
						}
						for (int n = 0; n < 2; ++n)
							ring(x - 12 + n * 24, high - ((kind == BALLOONS) ? 84 : 24));
					}
					keepOpen(before + 20, last + half + 20, height - 120, height + 100);
					before = end;
					return true;
				}
				// How far down the underside of something can go in that column, if the surface is around "y": there has to be room for whoever is below it
				int getRoomBelow(int layer, int column, int y)
				{
					int lowest = 4095;
					for (int x = column * PIECE; x < (column + 1) * PIECE; x += BLOCK)
					{
						const int support = getSupport(layer, x);
						if (support < 0 || x >= (int)mAct.mGround.size() || (mAct.mGround[(size_t)x] < 0 && nullptr == getPit(x)))
							return 0;
						lowest = std::min(lowest, support - 154);
						for (int to = std::max(y - 176, 0); to < lowest + 140; to += BLOCK)
						{
							if (isInArea(x, x + BLOCK - 1, to, to + BLOCK - 1) || !isClear(x, x, to, to))
							{
								lowest = std::min(lowest, to - 154);
								break;
							}
						}
					}
					for (const Object& object : mAct.mObjects)
					{
						if (object.mX < column * PIECE - 40 || object.mX > (column + 1) * PIECE + 40 || object.mY < y - 60)
							continue;
						if (object.mType == SPRING && (object.mSubtype == RED_UP || object.mSubtype == YELLOW_UP))
							lowest = std::min(lowest, object.mY - ((object.mSubtype == RED_UP) ? 600 : 250));
						else
							lowest = std::min(lowest, object.mY - 110);
					}
					return lowest;
				}
				// The land goes further down in one column than in the one beside it: a wall there
				void carve(Column& column, int fromRow, int toRow, const Under& under, bool isLeft)
				{
					const int width = isLeft ? mTheme.mLeftWidth : mTheme.mRightWidth;
					for (int row = fromRow; row < toRow; ++row)
					{
						Column wall = newColumn();
						paint(wall, row, isLeft ? mTheme.mLeftWall : mTheme.mRightWall);
						for (int y = 0; y < BLOCKS && row * BLOCKS + mGrid + y < NUM_ROWS * BLOCKS; ++y)
						{
							for (int x = 0; x < BLOCKS; ++x)
							{
								uint16_t block = at(wall, x, row * BLOCKS + mGrid + y);
								if ((isLeft ? (BLOCKS - 1 - x) : x) >= width)
									block = (row == fromRow && y < under.mRows) ? mZone.getBlock(under.mPiece, x, y) : (uint16_t)0;
								else if ((block & 0x3ff) == 0)
									block = mZone.getBlock(mTheme.mFill.front(), x, y);
								at(column, x, row * BLOCKS + mGrid + y) = block;
							}
						}
					}
				}
				// A whole path up there, like the zones' own acts have them: long, never the same for more than a few steps, and hanging down
				// further here and less there. It either grows out of the land where that goes down, or it's a jump away, or it needs a way up
				bool addRoad(int layer, int base, int& column, int to, int& before, bool isGrowing = false)
				{
					const bool isNext = (before >= 0);
					const int nearest = isNext ? (before / PIECE + 1) : column;
					int start = nearest, y = isNext ? mAct.mSurface[layer][(size_t)before] : base;
					int inLand = 0;			// So much of the first piece is over the old land
					if (isGrowing)			// Out of the cliff in that column, instead of its edge
					{
						int x = std::max(column * PIECE, 64);
						while (x < (column + 1) * PIECE && mAct.mGround[(size_t)x] <= mAct.mGround[(size_t)x - 1] + 150)
							++x;
						y = mAct.mGround[(size_t)x - 1];
						if (x >= (column + 1) * PIECE || y < 470 || mAct.mGround[(size_t)x - 32] != y)
							return false;
						inLand = x - column * PIECE;
						const int grid = getGridAt((x - 1) / PIECE, y + 1);
						if ((inLand & (BLOCK - 1)) != 0 || !canBeFlat(inPiece(y, grid)))
							return false;
						start = column;
					}
					else if (!isNext)		// The land below it isn't at the same height everywhere
					{
						for (int x = start * PIECE; x < std::min(start + 9, to) * PIECE; x += 32)
							y = std::min(y, getSupport(layer, x) - 372);
						if (y < 470)
							return false;
					}
					// So far it can go
					std::vector<int> rooms;
					for (int one = start + (isGrowing ? 1 : 0); one < to - 1 && rooms.size() < 26; ++one)
					{
						const int room = getRoomBelow(layer, one, y);
						if (room < y + (isGrowing ? 130 : 190))
							break;
						rooms.push_back(room);
					}
					if (isGrowing)
						rooms.insert(rooms.begin(), rooms.empty() ? 0 : rooms.front());
					int longest = (int)rooms.size() - 1;
					if (longest < 7)
						return false;
					const int lowestOfAll = *std::min_element(rooms.begin(), rooms.end());

					for (int tries = 0; tries < 6; ++tries)
					{
						Act act;
						Builder land(act, mTheme, mZone, mRandom.next());
						land.mHighest = std::max(y - 288, 240 + layer * 0);
						land.mLowest = std::min(y + 144, lowestOfAll - 110);
						land.mFirstRow = std::max(0, land.mHighest / PIECE - 2);
						land.mLastRow = NUM_ROWS;
						land.mWeaver = mWeaver;
						land.mLoom = mLoom;
						land.mCharacter = mCharacter;
						land.mIsIsland = true;
						const Corner* leftCorner = nullptr;
						int first = 0x7fff;
						if (isGrowing)
						{
							land.mGrid = getGridAt((start * PIECE + inLand - 1) / PIECE, y + 1);
							first = y;
						}
						else
						{
							const int wanted = isNext ? (y + mRandom.between(-2, 3) * 16) : (y + mRandom.between(-4, 2) * 16);
							const std::vector<int> grids = { 0, 1, 2, 3, 4, 5, 6, 7 };
							for (int away = 0; away <= 48 && first == 0x7fff; away += 16)
							{
								for (int side = -1; side <= 1 && first == 0x7fff; side += 2)
								{
									const int one = (wanted & ~15) + away * side;
									for (const int grid : grids)
									{
										if (first == 0x7fff && mTheme.mLeftCorners.empty() && canBeFlat(inPiece(one, grid)))
										{
											first = one;
											land.mGrid = grid;
										}
										for (const Corner& corner : mTheme.mLeftCorners)
										{
											if (first == 0x7fff && corner.mHeight == inPiece(one, grid))
											{
												first = one;
												land.mGrid = grid;
												leftCorner = &corner;
											}
										}
									}
								}
							}
							if (first == 0x7fff || (isNext && (first < y - STEP + 8 || first > y + 112)))
								continue;
						}
						if (first >= land.mLowest || first <= land.mHighest)
							continue;
						land.mGrids = { land.mGrid };
						land.mY = first;
						if (!isGrowing)
							land.addPlaceholder();
						land.flat(isGrowing ? 2 : 1);
						const int goal = std::min(longest - 2, mRandom.between(9, 24)) - tries / 2;
						bool hasLoop = false;
						int last = -1;
						for (int k = 0; k < 40 && (int)land.mColumns.size() < goal; ++k)
						{
							const int left = goal - (int)land.mColumns.size();
							const int direction = (land.mY > first + 60) ? -1 : (land.mY < first - 150) ? 1 : mRandom.chance(50) ? 1 : -1;
							const int what = (mTheme.mSlopes.size() < 12 && mRandom.chance(40)) ? 2 : mRandom.get(7);
							if (what == last && mRandom.chance((what == 2) ? 30 : 75))
								continue;
							last = what;
							switch (what)
							{
								case 0:			// A hill or a valley
									land.slope(direction, mRandom.between(1, 2));
									land.rest(1);
									land.slope(-direction, mRandom.between(1, 2));
									break;
								case 1:
									land.step(direction);
									land.rest(mRandom.between(1, 2));
									break;
								case 2:
								case 3:
									land.addWoven(2, std::max(3, std::min(left, 7)));
									break;
								case 4:
									if (left > 4 && land.addStretch(std::min(left, 8)))
										land.makeFlat();
									break;
								case 5:
									if (hasLoop || left < 5 || mTheme.mLoops.empty())
										break;
									hasLoop = land.addShape(Shape::LOOP, 0);
									land.makeFlat();
									break;
								default:
									land.slope(direction, mRandom.between(1, 3));
									break;
							}
						}
						const Corner* rightCorner = nullptr;
						if ((int)land.mColumns.size() < 7 || !land.findCorner(mTheme.mRightCorners, rightCorner))
							continue;
						const int end = land.mY;
						land.addPlaceholder();
						const int size = (int)land.mColumns.size();
						if (size > longest)
							continue;

						// Its underside
						std::vector<const Under*> usual, supported;
						for (const Under& under : mTheme.mUnders)
						{
							for (int k = 0; k < under.mWeight; ++k)
								((under.mSupport != 0) ? supported : usual).push_back(&under);
						}
						const bool isPiped = (mTheme.mZone == 9);
						const Under& under = isPiped ? *usual.front() : *mRandom.pick(usual);
						std::vector<int> least((size_t)size), most((size_t)size), rows((size_t)size);
						int highest = 0x7fff, before2 = first;
						bool isFine = true;
						for (int k = 0; k < size; ++k)
						{
							int lowest = std::max(before2, (k == size - 1) ? end : 0);
							for (int x = k * PIECE; x < (k + 1) * PIECE; ++x)
							{
								int ground = act.mGround[(size_t)x];
								for (int to = x; ground < 0 && to < size * PIECE; to += 16)		// In a loop: as low as the land after it
									ground = act.mGround[(size_t)to];
								if (ground < 0)
									continue;
								lowest = std::max(lowest, ground);
								if (act.mGround[(size_t)x] < 0)
									continue;
								highest = std::min(highest, ground);
								before2 = ground;
							}
							least[(size_t)k] = land.inGrid(lowest) / PIECE + 1;
							most[(size_t)k] = (rooms[(size_t)k] - land.mGrid * BLOCK - under.mRows * BLOCK) / PIECE;
							isFine = isFine && (most[(size_t)k] >= least[(size_t)k]);
						}
						if (!isFine)
							continue;
						// Whole lumps of it, at least two pieces wide
						for (int k = 0; k < size; )
						{
							int count = std::min(mRandom.between(2, 4), size - k);
							count = (size - k - count == 1) ? (count + 1) : count;
							int low = 0, limit = NUM_ROWS;
							for (int n = k; n < k + count; ++n)
							{
								low = std::max(low, least[(size_t)n]);
								limit = std::min(limit, most[(size_t)n]);
							}
							if (low > limit)
							{
								isFine = false;
								break;
							}
							const int row = std::min(limit, low + (mRandom.chance((mTheme.mZone == 9) ? 20 : 40) ? 0 : mRandom.between(1, (count < 3) ? 1 : (mTheme.mZone == 9) ? 4 : 3)));
							for (int n = k; n < k + count; ++n)
								rows[(size_t)n] = row;
							k += count;
						}
						// Where crystals hang: only at the low parts, see "addCeiling"
						std::vector<bool> isCrystal((size_t)size, false);
						for (int k = 0; k < size && isPiped; )
						{
							int next = k;
							while (next < size && rows[(size_t)next] == rows[(size_t)k])
								++next;
							const bool isLow = (k == 0 || rows[(size_t)k - 1] < rows[(size_t)k]) && (next == size || rows[(size_t)next] < rows[(size_t)k]);
							if (isLow && mRandom.chance(45))
								std::fill(isCrystal.begin() + k, isCrystal.begin() + next, true);
							// The walls down to them are over the land beside them
							isFine = isFine && (k == 0 || rows[(size_t)k] <= most[(size_t)k - 1] || rows[(size_t)k - 1] > rows[(size_t)k]) && (next == size || rows[(size_t)k] <= most[(size_t)next]);
							k = next;
						}
						if (!isFine)
							continue;

						Island island;
						island.mGrid = land.mGrid;
						for (int x = PIECE; x < (size - 1) * PIECE; ++x)
						{
							if (act.mGround[(size_t)x] < 0)
							{
								island.mLoopFrom = (island.mLoopFrom < 0) ? x : island.mLoopFrom;
								island.mLoopTo = x;
							}
						}
						if (island.mLoopTo - island.mLoopFrom > PIECE * 5)		// More than one of them
							continue;
						if (!isGrowing)
							land.mColumns.front() = land.makeEnd(first, leftCorner, rows.front(), true);
						land.mColumns.back() = land.makeEnd(end, rightCorner, rows.back(), false);
						std::vector<int> pillars;
						for (int k = 0; k < size; ++k)
						{
							Column& own = land.mColumns[(size_t)k];
							const int row = rows[(size_t)k];
							const int bottomBlock = row * BLOCKS + land.mGrid;
							for (int block = bottomBlock; block < NUM_ROWS * BLOCKS; ++block)
							{
								for (int x = 0; x < BLOCKS; ++x)
									at(own, x, block) = 0;
							}
							const int left = (k > 0) ? rows[(size_t)k - 1] : row, right = (k < size - 1) ? rows[(size_t)k + 1] : row;
							const int lower = std::max(row, std::max(left, right));
							const bool isEven = (left == row && right == row && k > 1 && k < size - 2);
							int support = -1;
							if (isEven && !supported.empty() && (pillars.empty() || k - pillars.back() > 4) && mRandom.chance(45))
							{
								int high = 0x7fff, low = 0;
								bool isBehind = true;
								const int x0 = (start + k) * PIECE;
								for (int x = x0; x < x0 + PIECE; x += 8)
								{
									const int one = getSupport(layer, x);
									high = std::min(high, one);
									low = std::max(low, one);
									isBehind = isBehind && nullptr == getPit(x) && (layer == 0 || (mAct.mSurface[0][(size_t)x] >= 0) == (mAct.mSurface[0][(size_t)x0] >= 0));
								}
								support = (isBehind && low - high <= 70) ? 1 : -1;
							}
							if (support > 0)
							{
								const Under& one = *mRandom.pick(supported);
								land.paintUnder(own, row, one);
								Island stub;
								stub.mSupport = one.mSupport;
								stub.mShift = one.mShift;
								stub.mPillarTop = bottomBlock + ((one.mRows < BLOCKS) ? (one.mRows - 1) : BLOCKS);
								island.mMorePillars.push_back(std::make_pair(k, stub.mPillarTop));
								island.mSupport = one.mSupport;
								island.mShift = one.mShift;
								pillars.push_back(k);
							}
							else if (isPiped)
							{
								if (lower > row)
									land.paintBend(own, row, lower, left > row);
								else
									land.paintUnder(own, row, isCrystal[(size_t)k] ? *usual.back() : under, (k == 0 && !isGrowing) ? -1 : (k == size - 1) ? 1 : 0);
							}
							else
							{
								const bool isLeftEnd = (left < row || (k == 0 && !isGrowing)), isRightEnd = (right < row || k == size - 1);
								land.paintUnder(own, row, under, isLeftEnd ? -1 : isRightEnd ? 1 : 0);
							}
							if (isPiped)		// (There are walls already)
								;
							else if (left < row)
								land.carve(own, left, row, under, true);
							else if (right < row)
								land.carve(own, right, row, under, false);
							if (k == 0 && isGrowing)
							{
								// The wall below it is still there
								for (int y2 = bottomBlock; y2 < NUM_ROWS * BLOCKS; ++y2)
								{
									for (int x = 0; x < inLand / BLOCK; ++x)
										at(own, x, y2) = 0;
								}
							}
							for (int x = 0; x < PIECE; ++x)
							{
								int surface = -1, underside = -1;
								const int lastBlock = std::min((isPiped ? (lower * BLOCKS + land.mGrid) : bottomBlock) + BLOCKS, NUM_ROWS * BLOCKS);
								const int atX = k * PIECE + x;
								const bool isLoop = (atX >= island.mLoopFrom && atX <= island.mLoopTo);
								const bool isLand = (k == 0 && isGrowing && mAct.mGround[(size_t)(start * PIECE + x)] < first + 60);
								for (int block = (isLoop ? (act.mGround[(size_t)island.mLoopFrom - 1] - 8) : highest) / BLOCK - 1; block < lastBlock && surface < 0 && !isLand; ++block)
								{
									const int top = mZone.getSolid(at(own, x / BLOCK, block), x % BLOCK);
									if (top != 0)
										surface = block * BLOCK + ((top > 0) ? (BLOCK - top) : 0);
								}
								for (int block = lastBlock - 1; block > 0 && surface >= 0 && underside < 0; --block)
								{
									const int solid = getAnySolid(at(own, x / BLOCK, block), x % BLOCK);
									if (solid != 0)
										underside = block * BLOCK + ((solid > 0) ? BLOCK : -solid);
								}
								island.mSurface.push_back((int16_t)surface);
								island.mUnderside.push_back((int16_t)((surface < 0) ? -1 : underside));
							}
						}
						island.mColumns.swap(land.mColumns);
						island.mObjects.swap(act.mObjects);
						island.mRings.swap(act.mRings);
						island.mStretches = act.mStretches;
						island.mFromLoom.swap(land.mFromLoom);
						island.mBehind.swap(act.mBehind);

						int from = 0, till = (int)island.mSurface.size() - 1;
						while (from < till && island.mSurface[(size_t)from] < 0)
							++from;
						while (till > from && island.mSurface[(size_t)till] < 0)
							--till;
						const int edge = start * PIECE + from;
						if (isNext && edge - before < 72)		// A bit further then
						{
							++start;
							rooms.erase(rooms.begin());
							--longest;
							continue;
						}
						if (isNext && edge - before > 200)
							continue;
						if (!fits(island, layer, start, to, isGrowing ? PIECE : 0))
							continue;
						place(island, layer, start);
						// What would be in the middle of it now
						std::vector<Ring>& rings = mAct.mRings;
						const std::vector<int16_t>& tops = mAct.mSurface[layer];
						const std::vector<int16_t>& bottoms = mAct.mUnderside[layer];
						rings.erase(std::remove_if(rings.begin(), rings.end(), [&](const Ring& one)
						{
							return one.mX >= start * PIECE && one.mX < (start + size) * PIECE && tops[(size_t)one.mX] >= 0 && one.mY > tops[(size_t)one.mX] - 4 && one.mY < bottoms[(size_t)one.mX] + 12;
						}), rings.end());
						if (!isGrowing && !isNext)
						{
							Way way = Way::SPRING;
							if (addWayUp(layer, start, edge, island.mSurface[(size_t)from], way))
								++mAct.mWaysUp[layer];
						}
						if (isGrowing)
							++mAct.mForks;
						before = start * PIECE + till;
						furnish(layer, edge + (isGrowing ? 60 : 0), before, true);
						++mAct.mRoads;
						column = start + size + (mRandom.chance(40) ? 1 : 0);
						return true;
					}
					return false;
				}
				void addLayer(int layer, int from, int to)
				{
					{
						for (int k = 0; k < 2; ++k)
						{
							mAct.mSurface[k].resize(mAct.mGround.size(), -1);
							mAct.mUnderside[k].resize(mAct.mGround.size(), -1);
						}
						// It rises and sinks on the way, and not the same way in each act
						const int usual = (mTheme.mLowestRow - 4 - 4 * layer) * PIECE + 64;
						const int length = mRandom.between(22, 44), shift = mRandom.get(44);
						const int most = (layer == 0) ? 40 : 112;
						const auto getBase = [&](int at)
						{
							const int along = (at + shift) % length;
							const int wave = (along * 2 < length) ? (along * 4 * most / length - most) : (3 * most - along * 4 * most / length);		// From -most to +most and back
							return usual + ((layer == 0) ? wave : ((wave - most) / 2 + 16));
						};
						// First where the land goes down: a path goes straight on from there, and whoever wants to go down takes the next gap
						for (int one = from + 2; one < to - 9 && layer == 0; ++one)
						{
							const int x = one * PIECE;
							if (mAct.mGround[(size_t)(x + PIECE - 1)] < mAct.mGround[(size_t)x - 1] + 200 || !mRandom.chance(80))
								continue;
							int next = one, end = -1;
							if (addRoad(0, 0, next, to, end, true))
								one = next + 1;
						}
						int column = from + ((layer == 0) ? 1 : mRandom.between(0, 3));
						int air = 0;
						int before = -1;		// The right end of the island before
						int numInRow = 0, ruins = 0;
						while (column < to - 2)
						{
							const int base = getBase(column);
							// There already is something?
							int there = column * PIECE;
							while (there < (column + 1) * PIECE && mAct.mSurface[layer][(size_t)there] < 0)
								++there;
							if (there < (column + 1) * PIECE)
							{
								while (there < (int)mAct.mGround.size() - 1 && mAct.mSurface[layer][(size_t)there + 1] >= 0)
									++there;
								before = there;
								column = there / PIECE + 1;
								numInRow = 1;
								continue;
							}
							if (air == 0 && column > from + 6 && mRandom.chance(mCharacter->mAir[layer] / 4))
							{
								// Nothing but sky for a while
								air = 1;
								if (layer == 0 && before >= 0)
									addJoin(before);
								before = -1;
								numInRow = 0;
								column += mRandom.between(6, 14);
								continue;
							}
							// Most of the way it's a real path up there
							if (mRandom.chance((numInRow == 0) ? 85 : 60) && addRoad(layer, base, column, to, before))
							{
								numInRow = 1;
								continue;
							}
							// Where the ground goes down, there's also the way straight on
							if (layer == 0 && before < 0)
							{
								int nextColumn = column;
								if (addFork(nextColumn, to, before))
								{
									column = nextColumn;
									numInRow = 1;
									continue;
								}
							}
							// Mostly it goes on up there: with a jump, and there's no need for a way up then
							if (before >= 0 && numInRow < ((layer == 0) ? 5 : 7) && mRandom.chance((numInRow < 3) ? 90 : 65))
							{
								if (mRandom.chance((layer == 1) ? 45 : 30) && addChain(layer, base, column, to, before))
								{
									++numInRow;
									continue;
								}
								// Old columns, one after the other: ruins, tree trunks, ...
								if (ruins == 0 && mRandom.chance((mTheme.mZone == 2) ? 40 : (mTheme.mZone == 7 || mTheme.mZone == 8) ? 18 : 8))
									ruins = mRandom.between(2, 4);
								const bool isRuin = (ruins > 0);
								ruins = std::max(ruins - 1, 0);
								if ((isRuin && addNext(layer, base, column, to, before, -1, true)) || addNext(layer, base, column, to, before))
								{
									++numInRow;
									continue;
								}
							}
							// No need to try it where there's something in the way anyway
							bool hasRoom = true;
							for (int x = column * PIECE; x < (column + 3) * PIECE && hasRoom; x += BLOCK)
								hasRoom = (getSupport(layer, x) >= base + 230 && mAct.mGround[(size_t)x] >= 0);
							if (!hasRoom)
							{
								++column;
								continue;
							}
							Island island;
							bool isThere = false;
							for (int tries = 0; tries < 8 && !isThere; ++tries)
							{
								island = Island();
								const Style& style = mStyle;
								const int count = (tries < 5) ? mRandom.between(style.mShortest + 1, style.mLongest + 3) : mRandom.between(3, 4);
								isThere = makeIsland(island, base + mRandom.between(-5, 4) * 16, count, tries < 3 && mRandom.chance(style.mThick), (tries < 5) ? pickShape(layer) : Shape::MIXED) && fits(island, layer, column, to);
							}
							if (!isThere)
							{
								++column;
								continue;
							}
							place(island, layer, column);
							int first = 0, last = (int)island.mSurface.size() - 1;
							while (island.mSurface[(size_t)first] < 0)
								++first;
							while (island.mSurface[(size_t)last] < 0)
								--last;
							const int edge = column * PIECE + first;
							const int surface = island.mSurface[(size_t)first];
							Way way = Way::SPRING;
							const bool isReachable = addWayUp(layer, column, edge, surface, way);
							if (isReachable)
								++mAct.mWaysUp[layer];
							if (before >= 0 && way == Way::SPRING && edge - before >= PIECE * 3 / 2)
								addLink(layer, before);
							if (mKit.mHasShelves && !isReachable && edge > 80 && mRandom.chance(35) && isClear(edge - 64, edge - 16, surface - 80, surface + 100) && !isInArea(edge - 64, edge - 16, surface - 80, surface + 100))
							{
								const Gadget& gadget = *getGadgets(Room::CROSSING).front();
								addObject(edge - 33, surface + gadget.mUp, gadget.mType, gadget.mSubtype, true);
							}
							before = column * PIECE + last;
							numInRow = 0;
							furnish(layer, edge, column * PIECE + last, island.mColumns.size() >= 6);
							column += (int)island.mColumns.size() + mRandom.between(mStyle.mNear, mStyle.mFar);
							if (mRandom.chance(75))
								++column;		// Room for a larger way up
						}
						if (layer == 0 && before >= 0)
							addJoin(before);
					}
				}

				// Everything inside of the land gets the pieces that go together best, like in the zone's own acts
				// Lava Reef's ribbed rollers: they carry whoever is on them, and it isn't the same all the way along
				bool addRoller()
				{
					if (mTheme.mZone != 9)
						return false;
					for (int tries = 0; tries < 8 && getHeight() != 0; ++tries)
					{
						if (!addSlope(mRandom.chance(50) ? 1 : -1))
							addSlope(mRandom.chance(50) ? 1 : -1);
					}
					if (getHeight() != 0 || !canBeFlat(0))
						return false;
					flat(1, true);
					const int startX = getX(), row = getRow(), count = mRandom.between(1, 3);
					for (int k = 0; k < count + 2; ++k)
					{
						Column column = newColumn();
						paint(column, row, (k == 0) ? 0x3a : (k <= count) ? 0x3b : 0x3c);
						paint(column, row + 1, (k == 0) ? 0x17 : (k <= count) ? 0xd4 : 0x18);
						finish(column);
					}
					const int last = startX + (count + 1) * PIECE + 40;
					uint8_t phase = 0;
					for (int x = last; x >= startX + 88; x -= 24, phase = (uint8_t)(phase + 0x10))
						addObject(x, mY + 40, 0x2c, phase);
					keepOpen(startX + 40, last + 40, mY - 40, mY + 60);
					ringsInTheAir((startX + last) / 2 + 40, mY - 60, 120);
					flat(1, true);
					return true;
				}
				// Lava Reef's tubes: in at a funnel, along the golden line through the rock and out at the other end, "rows" further down (or up).
				// It's the game's own object. It has its ways in the ROM, five of them for this act: those get replaced, see "RomPatch"
				bool addTube(int rows, bool isUp)
				{
					static const uint32_t WAYS[5] = { 0x1f6cde, 0x1f6d10, 0x1f6d92, 0x1f6dc0, 0x1f6e1a };
					const int number = (int)mAct.mTubes.size();
					if (mTheme.mZone != 9 || number >= 5 || rows < 3)
						return false;
					for (int tries = 0; tries < 8 && getHeight() != 0; ++tries)
					{
						if (!addSlope(mRandom.chance(50) ? 1 : -1))
							addSlope(mRandom.chance(50) ? 1 : -1);
					}
					if (getHeight() != 0 || !canBeFlat(0))
						return false;
					const int floor = getRow();
					const int floor2 = floor + (isUp ? -rows : rows);
					const int roof = std::min(floor, floor2) - 2;			// That's also a way: over all of it
					if (roof < 3 || (!isUp && mY + rows * PIECE > getLowest()))
						return false;
					if (mColumns.empty() || mRandom.chance(30))
						flat(1, true);
					const int start = getX();
					const int before = mRandom.between(1, 3), first = mRandom.between(1, 3), second = mRandom.between(0, 2), after = mRandom.between(1, 3);
					const int in = before + 1, bend = in + first + 1, out = bend + second + 1, count = out + after + 2;
					const int row = floor - 1, row2 = floor2 - 1;			// Of the two funnels
					// The way over it goes up and down
					std::vector<int> top((size_t)count, 0x14);
					bool isLow = false;
					for (int k = 1; k < count - 1; )
					{
						const int left = count - 1 - k, what = mRandom.get(4);
						if (!isLow && left >= 4 && what <= 1)
						{
							top[(size_t)k] = 0x37;
							top[(size_t)k + 1] = 0x38;
							isLow = true;
							k += 2;
						}
						else if (!isLow && left >= 3 && what == 2)
						{
							top[(size_t)k++] = 0x9f;
							isLow = true;
						}
						else if (isLow && left >= 2 && (what <= 1 || left == 2))
						{
							top[(size_t)k] = 0x48;
							top[(size_t)k + 1] = 0x49;
							isLow = false;
							k += 2;
						}
						else if (isLow && (what == 2 || left == 1))
						{
							top[(size_t)k++] = 0x25;
							isLow = false;
						}
						else
							top[(size_t)k++] = isLow ? 0x11 : 0x14;
					}
					for (int k = 0; k < count; ++k)
					{
						Column column = newColumn();
						const bool isBefore = (k < in), isAfter = (k > out);
						const int own = isAfter ? floor2 : floor;
						paint(column, roof, (k == 0) ? 0xa0 : (k == count - 1) ? 0xbd : top[(size_t)k]);
						if (isBefore || isAfter)
						{
							// Under a roof of rock, up to the funnel
							for (int y = roof + 1; y < own - 1; ++y)
								paint(column, y, (k == 0) ? 0x24 : (k == count - 1) ? 0x22 : mRandom.pick(mTheme.mFill));
							paint(column, own - 1, (k == 0) ? 0x2c : (k == count - 1) ? 0x2a : 0x1b);
							paint(column, own, 0x14);
							int from[BLOCKS];
							std::fill(from, from + BLOCKS, own * BLOCKS + mGrid);
							finish(column, false, from);
							std::fill(mAct.mGround.end() - PIECE, mAct.mGround.end(), (int16_t)(own * PIECE + mGrid * BLOCK));		// That's the way, not the one over the roof
							continue;
						}
						if (k == in)
							paint(column, floor, 0x14);
						if (k == out)
							paint(column, floor2, 0x14);
						if (k < bend)
							paint(column, row, (k == in) ? 0x19 : 0x79);
						else if (k > bend)
							paint(column, row2, (k == out) ? 0x31 : 0x79);
						else if (isUp)
						{
							paint(column, row, 0x7a);
							for (int y = row - 1; y > row2 + 1; --y)
								paint(column, y, 0x7b);
							paint(column, row2 + 1, 0x80);
							paint(column, row2, 0x7f);
						}
						else
						{
							paint(column, row, 0x7c);
							paint(column, row + 1, 0x7d);
							for (int y = row + 2; y < row2; ++y)
								paint(column, y, 0x7b);
							paint(column, row2, 0x7e);
						}
						finish(column);
					}
					mY = floor2 * PIECE + mGrid * BLOCK;

					// From one point to the next, always eleven
					const int fromX = start + in * PIECE + 56, toX = start + out * PIECE + 72, bendX = start + bend * PIECE;
					const int fromY = row * PIECE + mGrid * BLOCK + 112, toY = row2 * PIECE + mGrid * BLOCK + 112, y1 = fromY - 112, y2 = toY - 112;
					const int DOWN[11][2] = { { fromX, fromY }, { bendX - 16, fromY }, { bendX + 16, y1 + 115 }, { bendX + 33, y1 + 126 }, { bendX + 45, y1 + 144 }, { bendX + 48, y1 + 176 },
											  { bendX + 48, y2 + 48 }, { bendX + 50, y2 + 81 }, { bendX + 63, y2 + 100 }, { bendX + 86, y2 + 112 }, { toX, toY } };
					const int UP[11][2] = { { fromX, fromY }, { bendX - 16, fromY }, { bendX + 16, y1 + 110 }, { bendX + 35, y1 + 96 }, { bendX + 47, y1 + 74 }, { bendX + 48, y1 + 48 },
											{ bendX + 48, y2 + 176 }, { bendX + 50, y2 + 145 }, { bendX + 60, y2 + 127 }, { bendX + 112, y2 + 112 }, { toX, toY } };
					RomPatch patch;
					patch.mAddress = WAYS[number] - 2;
					const auto add = [&](int value)
					{
						patch.mData.push_back((uint8_t)(value >> 8));
						patch.mData.push_back((uint8_t)value);
					};
					add(11 * 4);
					for (int k = 0; k < 11; ++k)
					{
						add(isUp ? UP[k][0] : DOWN[k][0]);
						add(isUp ? UP[k][1] : DOWN[k][1]);
					}
					mAct.mRomPatches.push_back(patch);
					addObject(fromX, fromY, 0x24, (uint8_t)(0x55 + number));
					addObject(toX, toY, 0x24, (uint8_t)(0xd5 + number));
					Tube tube;
					tube.mFromX = start + in * PIECE;
					tube.mToX = start + (out + 1) * PIECE;
					mAct.mTubes.push_back(tube);
					keepOpen(start - 32, tube.mFromX, floor * PIECE + mGrid * BLOCK - 100, floor * PIECE + mGrid * BLOCK);
					keepOpen(tube.mToX, start + count * PIECE + 32, floor2 * PIECE + mGrid * BLOCK - 100, floor2 * PIECE + mGrid * BLOCK);
					flat(1, true);
					return true;
				}
				// Windows with a grate: only where there's nothing but rock
				void addWindows(std::vector<int8_t>& there, int width)
				{
					const auto isRock = [&](int column, int row)
					{
						return column >= 0 && column < width && row >= 0 && row < NUM_ROWS && there[(size_t)(row * width + column)] >= 0;
					};
					const auto put = [&](int column, int row, int piece)
					{
						paint(mColumns[(size_t)column], row, piece);
						there[(size_t)(row * width + column)] = -1;
					};
					const int bottom = std::min(NUM_ROWS, mAct.mBottom / PIECE + 1);
					for (int k = 0; k < width / 9; ++k)
					{
						const int column = mRandom.between(1, width - 2);
						int row = mRandom.get(bottom);
						if (isRock(column, row) && isRock(column - 1, row) && isRock(column + 1, row) && isRock(column, row - 1))
							put(column, row, 0x44);
					}
				}
				// Lava Reef: nozzles and balls on chains hang from Robotnik's pipes, where it's low under them
				void addTraps(int from, int to)
				{
					if (mTheme.mZone != 9)
						return;
					const uint16_t PIPE = (uint16_t)(mZone.getBlock(mTheme.mUnders.front().mPiece, 4, 3) & 0x3ff);
					int left = mRandom.between(7, 11);
					for (int column = from; column < to && left > 0; ++column)
					{
						Column& own = mColumns[(size_t)column];
						for (int y = 1; y < NUM_ROWS * BLOCKS - 16 && left > 0; ++y)
						{
							if ((at(own, 4, y - 1) & 0x3ff) != PIPE || (at(own, 3, y - 1) & 0x3ff) == 0)
								continue;
							int end = y;
							while (end < NUM_ROWS * BLOCKS && !mZone.isGround(at(own, 4, end)))
								++end;
							const int x = column * PIECE + PIECE / 2 + 8, underside = y * BLOCK, floor = end * BLOCK;
							if (floor - underside < 112 || floor - underside > 260 || x < mAct.mStartX + 400 || !mRandom.chance(60))
								continue;
							bool isAlone = true;
							for (const Object& object : mAct.mObjects)
							{
								const int distance = (object.mType == SPRING || object.mType == STAR_POST) ? 170 : (object.mType == LAVA_REEF_NOZZLE || object.mType == LAVA_REEF_CHAIN) ? 230 : 90;
								isAlone = isAlone && (std::abs(object.mX - x) > distance || object.mY < underside - 20 || object.mY > floor + 40);
							}
							for (const Ramp& ramp : mAct.mRamps)
								isAlone = isAlone && std::abs(ramp.mX - x) > 200;
							for (const Whirlwind& wind : mAct.mWhirlwinds)
								isAlone = isAlone && std::abs(wind.mX - x) > 120;
							if (!isAlone)
								continue;
							if (mRandom.chance(60))
								addObject(x, underside + 8, LAVA_REEF_NOZZLE, 0x96);
							else
								addObject(x, floor - 72, LAVA_REEF_CHAIN, 2, mRandom.chance(50));
							--left;
						}
					}
				}
				// Lava Reef is all caves: rock over everything as well, with high halls and low passages. It's only open where it begins and ends
				void addCeiling(int from, int to)
				{
					if (mTheme.mZone != 9)
						return;
					const Under& under = mTheme.mUnders.front();
					const int size = to - from;
					// So far down it can go in each column
					std::vector<int> lowest((size_t)size, 0);
					const auto limit = [&](int x, int y)
					{
						for (int column = (x - 40) / PIECE; column <= (x + 40) / PIECE; ++column)
						{
							if (column >= from && column < to)
								lowest[(size_t)(column - from)] = std::min(lowest[(size_t)(column - from)], y);
						}
					};
					for (int k = 0; k < size; ++k)
					{
						int top = 0;
						const Column& own = mColumns[(size_t)(from + k)];
						while (top < NUM_ROWS * BLOCKS)
						{
							bool isThere = false;
							for (int x = 0; x < BLOCKS; ++x)
								isThere = isThere || mZone.isGround(own[(size_t)(x + top * BLOCKS)]);
							if (isThere)
								break;
							++top;
						}
						lowest[(size_t)k] = top * BLOCK - 136;
					}
					for (const Object& object : mAct.mObjects)
						limit(object.mX, object.mY - ((object.mType == SPRING) ? 170 : 64));
					for (const Ring& ring : mAct.mRings)
						limit(ring.mX, ring.mY - 28);
					for (const Visitor& visitor : mAct.mVisitors)
						limit(visitor.mX, visitor.mY - visitor.mUp - 90);
					std::vector<int> rows((size_t)size, 0);
					std::vector<bool> isCrystal((size_t)size, false);
					for (int k = 0; k < size; )
					{
						// A hall or a passage
						const bool isHall = mRandom.chance(40);
						int count = std::min(isHall ? mRandom.between(3, 7) : mRandom.between(2, 5), size - k);
						count = (size - k - count == 1) ? (count + 1) : count;
						int most = 9999;
						for (int n = k; n < k + count; ++n)
							most = std::min(most, lowest[(size_t)n]);
						const int row = (most - under.mRows * BLOCK + PIECE * 16) / PIECE - 16 - (isHall ? mRandom.between(1, 2) : 0);
						for (int n = k; n < k + count; ++n)
							rows[(size_t)n] = std::max(row, -1);
						k += count;
					}
					// As in the zone itself, it's all pipes. Crystals only hang where it's lower than on both sides: there, the pipes go down and end in an elbow
					for (int k = 1; k < size - 1; )
					{
						int end = k;
						while (end < size && rows[(size_t)end] == rows[(size_t)k])
							++end;
						if (end < size && rows[(size_t)k - 1] < rows[(size_t)k] && rows[(size_t)end] < rows[(size_t)k] && mRandom.chance(60))
							std::fill(isCrystal.begin() + k, isCrystal.begin() + end, true);
						k = end;
					}
					const int grid = mGrid;
					mGrid = 0;
					for (int k = 0; k < size; ++k)
					{
						const int row = rows[(size_t)k];
						const int left = (k > 0) ? rows[(size_t)k - 1] : 99, right = (k < size - 1) ? rows[(size_t)k + 1] : 99;
						Column rock = newColumn();
						for (int y = 0; y < row; ++y)
							paint(rock, y, mRandom.pick(mTheme.mFill));
						const bool isEdge = (k == 0 || k == size - 1);		// There, it's the end of all the rock
						if (isEdge)
						{
							const int width = (k == 0) ? mTheme.mLeftWidth : mTheme.mRightWidth;
							rock = newColumn();
							for (int y = 0; y < row; ++y)
								paint(rock, y, (k == 0) ? mTheme.mLeftWall : mTheme.mRightWall, width, k == 0);
							paintUnder(rock, row, under, (k == 0) ? -1 : 1);
						}
						const int beside = (left < 99 && left > row) ? left : (right < 99 && right > row) ? right : row;
						const bool isLeft = (left < 99 && left > row);
						if (beside > row && !isEdge)
							paintBend(rock, row, beside, isLeft);
						else if (!isEdge && isCrystal[(size_t)k])
							paintUnder(rock, row, mTheme.mUnders.back());
						else if (!isEdge)
							paint(rock, row, mRandom.chance(8) ? 0x42 : under.mPiece);
						Column& target = mColumns[(size_t)(from + k)];
						for (int y = 0; y < (std::max(beside, row) + 1) * BLOCKS; ++y)
						{
							for (int x = 0; x < BLOCKS; ++x)
							{
								if ((at(rock, x, y) & 0x3ff) != 0)
									at(target, x, y) = at(rock, x, y);
							}
							mRowGrids[(size_t)(from + k)][(size_t)y] = 0;
						}
					}
					mGrid = grid;
				}
				void mend()
				{
					uint32_t grids = 0;
					for (const std::vector<uint8_t>& rows : mRowGrids)
					{
						for (const uint8_t grid : rows)
							grids |= 1u << grid;
					}
					for (int grid = 0; grid < BLOCKS; ++grid)
					{
						mGrid = grid;
						if ((grids >> grid & 1) != 0)
							mendGrid();
					}
				}
				void mendGrid()
				{
					std::vector<int> pieces;
					for (const uint8_t piece : mTheme.mFill)
						pieces.push_back(piece);
					for (const uint8_t piece : mTheme.mStyle.mAccents)
					{
						bool isFull = true;
						for (int k = 0; k < BLOCKS * BLOCKS && isFull; ++k)
							isFull = ((mZone.getBlock(piece, k % BLOCKS, k / BLOCKS) & 0x3ff) != 0);
						if (isFull)
							pieces.push_back(piece);
					}
					const int count = (int)pieces.size();
					const int numFills = (int)mTheme.mFill.size();
					const int width = (int)mColumns.size();
					// Which of them is there: -1 is something else, that stays
					std::vector<int8_t> there((size_t)(width * NUM_ROWS), -1);
					for (int column = 0; column < width; ++column)
					{
						for (int row = 0; row < NUM_ROWS; ++row)
						{
							if (row * BLOCKS + mGrid + BLOCKS > NUM_ROWS * BLOCKS || mRowGrids[(size_t)column][(size_t)(row * BLOCKS + mGrid)] != mGrid || mRowGrids[(size_t)column][(size_t)(row * BLOCKS + mGrid + BLOCKS - 1)] != mGrid)
								continue;
							for (int k = 0; k < numFills && there[(size_t)(row * width + column)] < 0; ++k)
							{
								bool isIt = true;
								for (int n = 0; n < BLOCKS * BLOCKS && isIt; ++n)
									isIt = (at(mColumns[(size_t)column], n % BLOCKS, row * BLOCKS + mGrid + n / BLOCKS) == mZone.getBlock(pieces[(size_t)k], n % BLOCKS, n / BLOCKS));
								if (isIt)
									there[(size_t)(row * width + column)] = (int8_t)k;
							}
						}
					}
					if (mTheme.mZone == 9)
						addWindows(there, width);
					std::vector<uint8_t> beside((size_t)(count * count)), below((size_t)(count * count));
					for (int a = 0; a < count; ++a)
					{
						for (int b = 0; b < count; ++b)
						{
							for (int k = 0; k < BLOCKS; ++k)
							{
								beside[(size_t)(a * count + b)] += mZone.canBeBeside(mZone.getBlock(pieces[(size_t)a], BLOCKS - 1, k), mZone.getBlock(pieces[(size_t)b], 0, k)) ? 0 : 1;
								below[(size_t)(a * count + b)] += mZone.canBeBelow(mZone.getBlock(pieces[(size_t)a], k, BLOCKS - 1), mZone.getBlock(pieces[(size_t)b], k, 0)) ? 0 : 1;
							}
						}
					}
					const auto getCost = [&](int column, int row, int piece)
					{
						int cost = 0;
						for (int side = 0; side < 4; ++side)
						{
							static const int8_t WAYS[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
							const int otherColumn = column + WAYS[side][0], otherRow = row + WAYS[side][1];
							if (otherColumn < 0 || otherColumn >= width || otherRow < 0 || otherRow >= NUM_ROWS)
								continue;
							const int other = there[(size_t)(otherRow * width + otherColumn)];
							if (other >= 0)
							{
								cost += (side == 0) ? beside[(size_t)(other * count + piece)] : (side == 1) ? beside[(size_t)(piece * count + other)] :
										(side == 2) ? below[(size_t)(other * count + piece)] : below[(size_t)(piece * count + other)];
								continue;
							}
							for (int k = 0; k < BLOCKS; ++k)
							{
								const int atRow = otherRow * BLOCKS + mGrid + ((side == 2) ? (BLOCKS - 1) : (side == 3) ? 0 : k);
								if (atRow >= NUM_ROWS * BLOCKS)
									break;
								const uint16_t block = at(mColumns[(size_t)otherColumn], (side == 0) ? (BLOCKS - 1) : (side == 1) ? 0 : k, atRow);
								const uint16_t own = mZone.getBlock(pieces[(size_t)piece], (side == 0) ? 0 : (side == 1) ? (BLOCKS - 1) : k, (side == 2) ? 0 : (side == 3) ? (BLOCKS - 1) : k);
								if ((block & 0x3ff) != 0)
									cost += ((side == 0) ? mZone.canBeBeside(block, own) : (side == 1) ? mZone.canBeBeside(own, block) : (side == 2) ? mZone.canBeBelow(block, own) : mZone.canBeBelow(own, block)) ? 0 : 1;
							}
						}
						return cost;
					};
					for (int pass = 0; pass < 3; ++pass)
					{
						for (int row = 0; row < NUM_ROWS; ++row)
						{
							for (int column = 0; column < width; ++column)
							{
								int8_t& own = there[(size_t)(row * width + column)];
								if (own < 0 || (pass > 0 && getCost(column, row, own) == 0))
									continue;
								int least = 999;
								std::vector<int8_t> best[2];		// The usual ones and the others
								for (int piece = 0; piece < ((column == 0) ? numFills : count); ++piece)		// At the edge, anything would fit
								{
									const int cost = getCost(column, row, piece);
									if (cost > least)
										continue;
									if (cost < least)
									{
										least = cost;
										best[0].clear();
										best[1].clear();
									}
									best[(piece < numFills) ? 0 : 1].push_back((int8_t)piece);
								}
								const int kind = best[0].empty() ? 1 : best[1].empty() ? 0 : mRandom.chance(mTheme.mStyle.mAccent) ? 1 : 0;
								own = mRandom.pick(best[kind]);
							}
						}
					}
					for (int column = 0; column < width; ++column)
					{
						for (int row = 0; row < NUM_ROWS; ++row)
						{
							const int piece = there[(size_t)(row * width + column)];
							if (piece >= 0)
								paint(mColumns[(size_t)column], row, pieces[(size_t)piece]);
						}
					}
				}

				bool isSolidAt(int x, int y) const
				{
					if (x < 0 || x >= (int)mAct.mGround.size() || (mAct.mGround[(size_t)x] < 0 && nullptr == getPit(x)) || (mAct.mGround[(size_t)x] >= 0 && y > mAct.mGround[(size_t)x]))
						return true;
					for (int layer = 0; layer < 2; ++layer)
					{
						if ((size_t)x < mAct.mSurface[layer].size() && mAct.mSurface[layer][(size_t)x] >= 0 && y > mAct.mSurface[layer][(size_t)x] && y < mAct.mUnderside[layer][(size_t)x])
							return true;
					}
					return false;
				}

				// Spikes with only a bit of room between them and a wall, or the next ones: whoever lands in there can't take a run-up any more
				static const int RUN_UP = 120;
				bool hasRoomBeside(int edge, int direction, int surface) const
				{
					int y = surface;
					for (int away = 4; away < RUN_UP; away += 4)
					{
						const int x = edge + away * direction;
						if (isSolidAt(x, y - 20))
							return away <= 8;			// Right next to it, nobody fits in there
						for (int k = 0; k < 24 && isSolidAt(x, y - 1); ++k)
							--y;
						int down = 0;
						while (down < 24 && !isSolidAt(x, y + down + 1))
							++down;
						if (down >= 24)
							return true;				// It goes down there, that's a way out
						y += down;
					}
					return true;
				}
				// The land right below there, as it's in the act now
				int getLandBelow(int x, int y)
				{
					if (x < 0 || x / PIECE >= (int)mColumns.size())
						return -1;
					for (int row = std::max(y / BLOCK, 0); row < NUM_ROWS * BLOCKS; ++row)
					{
						const int height = mZone.getSolid(at(mColumns[(size_t)(x / PIECE)], (x / BLOCK) % BLOCKS, row), x % BLOCK);
						const int top = (height > 0) ? ((row + 1) * BLOCK - height) : (row * BLOCK);
						if (height != 0 && top + BLOCK > y)
							return top;
					}
					return -1;
				}
				// Roofs and platforms aren't always as high as their highest place, and later things may have changed what's below. Nothing stays in the air
				void settleMonitors()
				{
					std::vector<Object>& objects = mAct.mObjects;
					for (size_t k = 0; k < objects.size(); )
					{
						Object& object = objects[k];
						if (object.mType != MONITOR || object.mIsUpsideDown)
						{
							++k;
							continue;
						}
						const int feet = object.mY + 16;
						int land = 99999;
						for (int side = -10; side <= 10; side += 10)
						{
							const int here = getLandBelow(object.mX + side, feet - 12);
							land = (here < 0) ? land : std::min(land, here);
						}
						if (land > feet + 6)
						{
							bool isFine = (land <= feet + 200);
							for (const Object& other : objects)
								isFine = isFine && (&other == &object || std::abs(other.mX - object.mX) >= 36 || other.mY < feet - 20 || other.mY > land + 20);
							if (!isFine)
							{
								objects.erase(objects.begin() + (std::ptrdiff_t)k);
								continue;
							}
							object.mY = land - 16;
						}
						++k;
					}
				}
				// How they stand there in the zones' own acts: on a slope or in a dip it's the lowest place below their foot that counts, so none
				// of it hangs in the air. Some zones have their springs a bit deeper in the ground
				void settleFeet()
				{
					static const int SPRINGS_DOWN[] = { 0, 2, 3, 0, 0, 4, 2, 0, 2, 0, 0 };
					const int index = (int)(&mTheme - &getThemes()[0]);
					const int springsDown = (index >= 0 && index < (int)(sizeof(SPRINGS_DOWN) / sizeof(SPRINGS_DOWN[0]))) ? SPRINGS_DOWN[index] : 0;
					std::vector<Object>& objects = mAct.mObjects;
					for (Object& object : objects)
					{
						if (object.mIsUpsideDown)
							continue;
						const bool isSpring = (object.mType == SPRING && (object.mSubtype & 0xf0) == 0);
						const int up = (object.mType == MONITOR) ? 16 : isSpring ? 8 : (object.mType == STAR_POST) ? 24 : 0;
						if (up == 0)
							continue;
						const int half = (object.mType == MONITOR) ? 14 : isSpring ? 8 : 6;
						const int feet = object.mY + up;
						// The highest and the lowest ground below it
						const auto look = [&](int x, int& high, int& low)
						{
							high = 99999;
							low = -1;
							for (int side = -half; side < half; side += 2)
							{
								const int here = getLandBelow(x + side, feet - 12);
								if (here < 0)
									return false;
								high = std::min(high, here);
								low = std::max(low, here);
							}
							return true;
						};
						int x = object.mX, high = 0, low = 0;
						bool isFine = look(x, high, low);
						const int steep = isSpring ? 3 : 6;
						if (!isFine || low - high > steep)
						{
							// At an edge, or too steep: there may be a better place right next to it
							int best = isFine ? (low - high) : 99999;
							for (int away = 4; away <= ((object.mType == MONITOR) ? 64 : isSpring ? 48 : 24) && best > (isSpring ? 2 : 4); away += 4)
							{
								for (int side = -1; side <= 1; side += 2)
								{
									const int there = object.mX + side * away;
									int top = 0, bottom = 0;
									if (!look(there, top, bottom) || bottom - top >= best || std::abs(top - feet) > 20)
										continue;
									bool isInTheWay = false;		// Whoever it throws up there must not hit something
									for (int above = 24; above <= 168 && isSpring && !isInTheWay; above += 12)
										isInTheWay = (isSolidAt(there - 8, top - above) && !isSolidAt(object.mX - 8, feet - above)) || (isSolidAt(there + 8, top - above) && !isSolidAt(object.mX + 8, feet - above));
									if (isInTheWay)
										continue;
									if (std::any_of(objects.begin(), objects.end(), [&](const Object& other)  { return &other != &object && std::abs(other.mX - there) < 36 && std::abs(other.mY - object.mY) < 48; }))
										continue;
									best = bottom - top;
									x = there;
									high = top;
									low = bottom;
									isFine = true;
								}
							}
						}
						if (!isFine || high > feet + 24 || high < feet - 12)
							continue;			// It's on something else
						object.mX = x;
						object.mY = std::min(low, high + 8) - up + (isSpring ? springsDown : 0);
						if (object.mType == MONITOR && low - high > 8)
							object.mType = 0xff;		// Nowhere to stand on a slope like that
					}
					objects.erase(std::remove_if(objects.begin(), objects.end(), [](const Object& object)  { return object.mType == 0xff; }), objects.end());
					for (Guest& guest : mAct.mGuests)
						stepAside(guest.mX, guest.mY);
					for (Visitor& visitor : mAct.mVisitors)
					{
						if (isEnemy(visitor.mKind) && visitor.mUp == 0)
							stepAside(visitor.mX, visitor.mY);
					}
				}
				// Is it flat there, as wide as that to both sides?
				bool isFlatAt(int x, int y, int half)
				{
					for (int side = -half; side <= half; side += 4)
					{
						const int here = getLandBelow(x + side, y - 12);
						if (here < 0 || std::abs(here - y) > 3)
							return false;
					}
					return true;
				}
				// Along the ground from there, until there's a wall or an edge, or until somebody wants to stop
				enum class Walk { FAR, WALL, EDGE, STOPPED };
				template<typename STOP>
				Walk walk(int& x, int& y, int direction, int most, const STOP& stop)
				{
					for (int away = 0; away < most; away += 4)
					{
						const int there = x + direction * 4;
						if (there < mAct.mStartX - 40 || there >= (int)mAct.mGround.size() - 8 || isSolidAt(there, y - 20) || isSolidAt(there, y - 12))
							return Walk::WALL;
						const int land = getLandBelow(there, y - 12);
						if (land < 0 || land > y + 16)
							return Walk::EDGE;
						x = there;
						y = land;
						if (stop(x, y))
							return Walk::STOPPED;
					}
					return Walk::FAR;
				}
				bool isPlaceTaken(int x, int y, int room, const void* whoever)		// By something that needs it more
				{
					const auto isNear = [&](int otherX, int otherY, int width, int height)  { return std::abs(otherX - x) < width && std::abs(otherY - y) < height; };
					for (const Object& other : mAct.mObjects)
					{
						if (&other != whoever && isNear(other.mX, other.mY, room, 72))
							return true;
					}
					for (const Visitor& other : mAct.mVisitors)
					{
						if (&other != whoever && isNear(other.mX, other.mY, room + 20, 72))
							return true;
					}
					for (const Guest& other : mAct.mGuests)
					{
						if (&other != whoever && isNear(other.mX, other.mY, room, 72))
							return true;
					}
					for (const Whirlwind& other : mAct.mWhirlwinds)
					{
						if (std::abs(other.mX - x) < 64 && y > other.mTop - 40 && y < other.mBottom + 40)
							return true;
					}
					for (const Lift& other : mAct.mLifts)
					{
						if (std::abs(other.mX - x) < 72 && y > other.mTop - 60 && y < other.mBottom + 60)
							return true;
					}
					for (const Ramp& other : mAct.mRamps)
					{
						if (std::abs(other.mX - x) < 140 && y > other.mTop - 40 && y < other.mBottom + 40)
							return true;
					}
					for (const Pool& other : mAct.mPools)
					{
						if (x > other.mFromX - 24 && x < other.mToX + 24 && y > other.mSurface - 40)
							return true;
					}
					for (const Cable& other : mAct.mCables)
					{
						for (const Cable::Post& post : other.mPosts)
						{
							if (std::abs(post.mX - x) < 40 && y > post.mTop && y < post.mFoot + 20)
								return true;
						}
					}
					for (const LoopArea& other : mLoopAreas)
					{
						if (x > other.mFromX - 70 && x < other.mToX + 70)
							return true;
					}
					return std::any_of(mAct.mAttractions.begin(), mAct.mAttractions.end(), [&](const Attraction& other)  { return std::abs(other.mX - x) < 210; });
				}
				// In the zones' own acts, about half of the monitors are right beside a wall, a quarter at an edge, and hardly any just stand in the
				// middle of a long way. They like company, too. And it's always level below them
				void placeMonitors()
				{
					std::vector<Object>& objects = mAct.mObjects;
					const auto never = [](int, int)  { return false; };
					std::vector<Object> left;			// There's no good place for these
					for (size_t k = 0; k < objects.size(); )
					{
						if (objects[k].mType != MONITOR || objects[k].mIsUpsideDown)
						{
							++k;
							continue;
						}
						const Object monitor = objects[k];
						const int feet = monitor.mY + 16;
						const bool isAtHome = std::any_of(mAct.mSecrets.begin(), mAct.mSecrets.end(), [&](const Secret& secret)
							{ return monitor.mX > secret.mFromX - 24 && monitor.mX < secret.mToX + 24 && monitor.mY > secret.mFromY - 24 && monitor.mY < secret.mToY + 24; })
							|| std::abs(getLandBelow(monitor.mX, feet - 12) - feet) > 12;		// Or on something else than the ground
						bool isFine = isAtHome;
						int bestX = -1, bestY = 0, best = 99999;
						for (int side = -1; side <= 1 && !isFine; side += 2)
						{
							int x = monitor.mX, y = feet;
							const Walk end = walk(x, y, side, 1500, never);
							if (end == Walk::FAR)
								continue;
							const int away = std::abs(x - monitor.mX);
							if (away <= 72 && isFlatAt(monitor.mX, feet, 16))
								isFine = true;
							// Right there, or beside the one that's there already
							for (int step = 0; step < 6 && !isFine; ++step)
							{
								int there = x - side * ((end == Walk::WALL) ? 20 : 28) - side * step * 34;
								if ((there - monitor.mX) * side < 0)
									break;
								const int land = getLandBelow(there, y - 28);
								if (land < 0 || land > y + 16 || !isFlatAt(there, land, 16))
									break;
								if (isPlaceTaken(there, land - 16, 33, &objects[k]))
									continue;
								const int cost = away + ((end == Walk::WALL) ? 0 : 1000);
								if (cost < best)
								{
									best = cost;
									bestX = there;
									bestY = land;
								}
								break;
							}
						}
						if (isFine)
						{
							++k;
							continue;
						}
						if (bestX < 0)
						{
							left.push_back(monitor);
							objects.erase(objects.begin() + (std::ptrdiff_t)k);
							continue;
						}
						objects[k].mX = bestX;
						objects[k].mY = bestY - 16;
						++k;
					}
					// Never one inside of another
					for (size_t k = 0; k < objects.size(); )
					{
						const Object& object = objects[k];
						const bool isDouble = object.mType == MONITOR && std::any_of(objects.begin(), objects.begin() + (std::ptrdiff_t)k, [&](const Object& other)
							{ return other.mType == MONITOR && std::abs(other.mX - object.mX) < 28 && std::abs(other.mY - object.mY) < 28; });
						if (isDouble)
							objects.erase(objects.begin() + (std::ptrdiff_t)k);
						else
							++k;
					}
					// They keep one that's alone company
					for (const Object& monitor : left)
					{
						int bestX = -1, bestY = 0, best = 1600;
						for (const Object& other : objects)
						{
							if (other.mType != MONITOR || other.mIsUpsideDown || std::abs(other.mX - monitor.mX) >= best || std::any_of(objects.begin(), objects.end(), [&](const Object& third)
								{ return &third != &other && third.mType == MONITOR && std::abs(third.mX - other.mX) < 110 && std::abs(third.mY - other.mY) < 40; }))
								continue;
							for (int side = -1; side <= 1; side += 2)
							{
								const int there = other.mX + side * 34;
								if (!isFlatAt(there, other.mY + 16, 16) || isSolidAt(there + side * 16, other.mY) || isPlaceTaken(there, other.mY, 33, nullptr))
									continue;
								best = std::abs(other.mX - monitor.mX);
								bestX = there;
								bestY = other.mY;
								break;
							}
						}
						if (bestX < 0)
							continue;
						Object moved = monitor;
						moved.mX = bestX;
						moved.mY = bestY;
						objects.push_back(moved);
					}
				}
				// Badniks are mostly on level ground. Slopes are for running and for rings
				void clearSlopes()
				{
					const auto settle = [&](int& x, int& y, const void* whoever)
					{
						if (isFlatAt(x, y, 24))
							return true;
						int bestX = -1, bestY = 0, best = 99999;
						for (int side = -1; side <= 1; side += 2)
						{
							int there = x, land = y;
							if (walk(there, land, side, 260, [&](int atX, int atY)  { return isFlatAt(atX, atY, 24) && !isPlaceTaken(atX, atY - 16, 70, whoever); }) != Walk::STOPPED || std::abs(there - x) >= best)
								continue;
							best = std::abs(there - x);
							bestX = there;
							bestY = land;
						}
						if (bestX < 0)
							return false;
						x = bestX;
						y = bestY;
						return true;
					};
					std::vector<Guest>& guests = mAct.mGuests;
					for (size_t k = 0; k < guests.size(); )
					{
						if (settle(guests[k].mX, guests[k].mY, &guests[k]))
							++k;
						else
							guests.erase(guests.begin() + (std::ptrdiff_t)k);
					}
					std::vector<Visitor>& visitors = mAct.mVisitors;
					for (size_t k = 0; k < visitors.size(); )
					{
						if (!isEnemy(visitors[k].mKind) || visitors[k].mUp != 0 || settle(visitors[k].mX, visitors[k].mY, &visitors[k]))
							++k;
						else
							visitors.erase(visitors.begin() + (std::ptrdiff_t)k);
					}
					std::vector<Object>& objects = mAct.mObjects;
					for (size_t k = 0; k < objects.size(); )
					{
						const Object& object = objects[k];
						const auto badnik = std::find_if(mTheme.mBadniks.begin(), mTheme.mBadniks.end(), [&](const Badnik& other)  { return other.mType == object.mType; });
						if (badnik == mTheme.mBadniks.end() || badnik->mUp > 30 || object.mIsUpsideDown)
						{
							++k;
							continue;
						}
						int x = object.mX, y = object.mY + badnik->mUp;
						const int land = getLandBelow(x, y - 16);
						if (std::abs(land - y) > 16)
						{
							++k;			// On something else
							continue;
						}
						const int up = land - object.mY;
						y = land;
						if (!settle(x, y, &objects[k]))
						{
							objects.erase(objects.begin() + (std::ptrdiff_t)k);
							continue;
						}
						objects[k].mX = x;
						objects[k].mY = y - up;
						++k;
					}
				}
				// Nobody stands with one half over an edge
				void stepAside(int& x, int& y)
				{
					const auto getFeet = [&](int there)
					{
						int lowest = -1, last = -1;
						for (int side = -18; side <= 18; side += 2)
						{
							const int here = getLandBelow(there + side, y - 20);
							if (here < 0 || here > y + 20 || (last >= 0 && std::abs(here - last) > 8))
								return -1;
							last = here;
							lowest = (std::abs(side) <= 6) ? std::max(lowest, here) : lowest;
						}
						return lowest;
					};
					if (getFeet(x) >= 0)
						return;
					for (int away = 4; away <= 40; away += 4)
					{
						for (int side = -1; side <= 1; side += 2)
						{
							const int feet = getFeet(x + side * away);
							if (feet < 0)
								continue;
							x += side * away;
							y = feet;
							return;
						}
					}
				}
				// Chimewood: instead of some of the springs in front of a wall, there's a snail that carries whoever sits on it up there
				void addSnails()
				{
					std::vector<Object>& objects = mAct.mObjects;
					const auto isEven = [this](int from, int to, int y)
					{
						for (int x = from; x <= to; x += 6)
						{
							if (x < 0 || x >= (int)mAct.mGround.size() || std::abs(mAct.mGround[(size_t)x] - y) > 7)
								return false;
						}
						return true;
					};
					int lastX = -2000;
					for (size_t k = 0; k < objects.size(); ++k)
					{
						const Object spring = objects[k];
						const int feet = spring.mY + 8;
						if (spring.mType != SPRING || (spring.mSubtype != YELLOW_UP && spring.mSubtype != RED_UP) || spring.mX - lastX < 900 || !isEven(spring.mX - 100, spring.mX + 12, feet))
							continue;
						int wall = spring.mX + 16;
						while (wall < spring.mX + 112 && wall < (int)mAct.mGround.size() && mAct.mGround[(size_t)wall] > feet - 40)
							++wall;
						if (wall >= spring.mX + 112 || wall + 120 >= (int)mAct.mGround.size())
							continue;
						const int ledge = mAct.mGround[(size_t)(wall + 24)];
						if (ledge <= 0 || ledge > feet - 64 || !isEven(wall + 24, wall + 110, ledge) || std::abs(getLandBelow(wall - 14, ledge - 40) - feet) > 7 || std::abs(getLandBelow(wall - 60, ledge - 40) - feet) > 7)
							continue;
						const auto isInTheWay = [&](int x, int y, int room)  { return (x > spring.mX - 80 && x < wall && y > ledge - 90 && y < feet + 20) || (std::abs(x - wall - 50) < 60 + room && std::abs(y - ledge + 20) < 50); };
						bool isFine = true;
						for (const Object& other : objects)
							isFine = isFine && (&other == &objects[k] || !isInTheWay(other.mX, other.mY, 0) || (other.mX > wall && (other.mType == SPRING || other.mType == MONITOR)));
						if (!isFine)
							continue;
						// Whoever else is there has to go
						mAct.mVisitors.erase(std::remove_if(mAct.mVisitors.begin(), mAct.mVisitors.end(), [&](const Visitor& other)
							{ return isInTheWay(other.mX, other.mY - 10, 40) || (std::abs(other.mX - spring.mX) <= 150 && std::abs(other.mY - feet) <= 100); }), mAct.mVisitors.end());
						mAct.mGuests.erase(std::remove_if(mAct.mGuests.begin(), mAct.mGuests.end(), [&](const Guest& other)
							{ return isInTheWay(other.mX, other.mY - 10, 20) || (std::abs(other.mX - spring.mX) <= 120 && std::abs(other.mY - feet) <= 100); }), mAct.mGuests.end());
						Visitor snail;
						snail.mX = wall - 58;
						snail.mY = mAct.mGround[(size_t)snail.mX];
						snail.mKind = VisitorKind::SNAIL;
						mAct.mVisitors.push_back(snail);
						lastX = spring.mX;
						objects.erase(objects.begin() + (std::ptrdiff_t)k);
						--k;
					}
				}
				void removeTraps()
				{
					std::vector<Object>& objects = mAct.mObjects;
					const auto isSpikes = [](const Object& object)  { return object.mType == SPIKES && !object.mIsUpsideDown && object.mSubtype == 0; };
					std::stable_sort(objects.begin(), objects.end(), [](const Object& a, const Object& b)  { return a.mX < b.mX; });
					for (size_t k = 0; k < objects.size(); ++k)
					{
						if (!isSpikes(objects[k]))
							continue;
						std::vector<size_t> row(1, k);
						size_t next = objects.size();
						for (size_t n = k + 1; n < objects.size() && objects[n].mX < objects[row.back()].mX + 32 + RUN_UP; ++n)
						{
							if (!isSpikes(objects[n]) || std::abs(objects[n].mY - objects[row.back()].mY) > 48)
								continue;
							if (objects[n].mX <= objects[row.back()].mX + 40)
								row.push_back(n);
							else
							{
								next = n;
								break;
							}
						}
						const int surface = objects[k].mY + mSpikesUp;
						const int last = objects[row.back()].mX;
						const bool isTrap = (next < objects.size() || row.size() > 3 || !hasRoomBeside(objects[k].mX - 16, -1, surface) || !hasRoomBeside(last + 16, 1, objects[row.back()].mY + mSpikesUp));
						if (!isTrap)
						{
							k = row.back();
							continue;
						}
						for (size_t n = row.size(); n > 0; --n)
							objects.erase(objects.begin() + (std::ptrdiff_t)row[n - 1]);
						--k;			// Unsigned, but it comes back
					}
				}

				// ----- The rooms: all of them start and end on flat ground -----

				void build(Room room)
				{
					const int startX = getX();
					const int start = (int)mColumns.size();
					switch (room)
					{
						case Room::HILLS:
						{
							const int count = mRandom.between(2, 3);
							for (int k = 0; k < count; ++k)
							{
								const int side = (mRandom.chance(50) == (k % 2 == 0)) ? 1 : -1;
								if (mRandom.chance(75) && addWoven(3, 6))
								{
									flat(1);
									continue;
								}
								if (!mRandom.chance(25) || !addSlope(side, true))
									slope(side, mRandom.between(1, 3));
								rest(mRandom.between(1, 2));
							}
							for (int x = startX + 80; x < getX() - 150; x += mRandom.between(220, 330))
							{
								if (mRandom.chance(60))
									ringLine(x, mRandom.between(3, 5));
								else
									badnik(x);
							}
							break;
						}
						case Room::STEPS_UP:
						case Room::STEPS_DOWN:
						{
							const int count = mRandom.between(2, 3);
							for (int k = 0; k < count; ++k)
							{
								const int x = getX();
								const int side = (room == Room::STEPS_UP) ? -1 : 1;
								if (mRandom.chance(45) && addSlope(side, true))
								{
									while (mRandom.chance(60) && addSlope(side, true)) {}
								}
								else if (room == Room::STEPS_UP)
									goUp(mRandom.chance(65) ? STEP : getCliff(3, 5));
								else if (dropDown(getCliff(3, 6)))
									ringsInTheAir(getX() + 10, mY - 24, 110);
								land(mRandom.between(1, 2));
								if (mRandom.chance(40))
									badnik(getX() - 70);
								else if (room == Room::STEPS_UP && getX() > x + 200)
									ringLine(getX() - 110, 4);
							}
							break;
						}
						case Room::LEAP:
						{
							// A big drop at the end of a run downhill
							slope(-1, 1);
							slope(1, 2);
							ringLine(getX() - 200, 6);
							const int x = getX();
							if (dropDown(getCliff(6, 10)))
								ringsOverEdge(x + 40, mAct.mGround[(size_t)x] - 24);
							land(3);
							break;
						}
						case Room::RAMP:
						{
							// Run up the wall
							flat(3);
							const int before = mY;
							if (!goUpRamp(mRandom.between(6, 10) * 32) || before - mY <= STEP)
								goUp(192);
							land(2);
							monitor(getX() - 70, ground(getX() - 70));
							break;
						}
						case Room::BIG_JUMP:
						{
							// Up a wall with a spring
							flat();
							const int before = mY;
							if (goUp(getCliff(5, 9)) && before - mY > STEP)
							{
								const int springX = mAct.mObjects.back().mX;
								for (int k = 0; k < 4; ++k)
									ring(springX, mY - 60 + k * 24);
							}
							land(2);
							monitor(getX() - 60, ground(getX() - 60));
							break;
						}
						case Room::LOOP:
						{
							if (mTheme.mLoops.empty())
							{
								addWoven(3, 7);
								flat(1);
								break;
							}
							const Loop& loop = mRandom.pick(mTheme.mLoops);
							addBooster();		// Enough speed for everybody
							for (int tries = 0; tries < 12 && (getHeight() != loop.mFrom || mY + loop.mTo - loop.mFrom > getLowest()); ++tries)
							{
								if (!addSlope((mY > getLowest() - 300) ? -1 : 1))
									addSlope(-1);
							}
							if (getHeight() == loop.mFrom && mY + loop.mTo - loop.mFrom <= getLowest())
							{
								addLoop(loop);
							}
							flat(2);
							ringLine(getX() - 220, 6);
							break;
						}
						case Room::PLATFORMS:
						{
							const int count = mRandom.between(3, 4);
							flat(1);
							flat(count, true);		// No mushroom that a platform would cut in two
							flat(1);
							// Thick ones are further up, and there's a spring
							const int low = isThickPlatform() ? 152 : 72;
							if (isThickPlatform())
								addObject(startX + 90, mY - 8, SPRING, YELLOW_UP);
							for (int k = 0; k < count; ++k)
							{
								const int y = mY - low - ((k % 2 != 0) ? 64 : 0);
								const Breakable& breakable = BREAKABLES[&mTheme - getThemes().data()];
								if (breakable.mFalling >= 0 && k > 0 && mRandom.chance(60))
								{
									for (int x = breakable.mHalfWidth; x < PIECE; x += breakable.mHalfWidth * 2)
										addObject(startX + (1 + k) * PIECE + x, (y & ~15) + 16, 0x0f, (uint8_t)breakable.mFalling);
								}
								else
									addPlatform(start + 1 + k, 1, y);
								if (mRandom.chance(70))
								{
									for (int n = 0; n < 4; ++n)
										ring(startX + (1 + k) * PIECE + 28 + n * 24, (y & ~15) - 20);
								}
							}
							badnik(startX + mRandom.between(2, count) * PIECE + 30);
							spikes(startX + (count + 1) * PIECE + 20, 2);
							break;
						}
						case Room::HIGH_ROAD:
						{
							// Up there with a spring; the way below is just fine, too
							const int count = mRandom.between(4, 6);
							flat(1, true);
							flat(count + 1);
							addObject(startX + 90, mY - 8, SPRING, YELLOW_UP);
							const int y = (mY - 160) & ~15;
							addPlatform(start + 1, count, y);
							for (int k = 0; k < count * 2; ++k)
							{
								if (k == count)
									monitor(startX + PIECE + k * 64 + 30, y);
								else if (k != count - 1)
									ring(startX + PIECE + k * 64 + 32, y - 20);
							}
							for (int k = 2; k < count; k += 2)
								badnik(startX + k * PIECE + 64);
							break;
						}
						case Room::TOWER:
						{
							const int floors = mRandom.between(3, 4);
							flat(1);
							flat(2, true);
							flat(1);
							if (mRandom.chance(85))
							{
								// A balcony, with a spring
								const int y = (mY - 168) & ~15;
								addObject(startX + PIECE + 40, mY - 8, SPRING, YELLOW_UP);
								addPlatform(start + 1, 2, y);
								monitor(startX + PIECE * 2 + 40, y);
								monitor(startX + PIECE * 2 + 88, y);
								for (int k = 0; k < 3; ++k)
									ring(startX + PIECE + 40, y - 20 + k * 24);
								break;
							}
							for (int k = 0; k < floors; ++k)
							{
								const int y = (mY - 72 - k * 64) & ~15;
								const int column = start + 1 + (k % 2);
								addPlatform(column, 1, y);
								if (k == floors - 1)
								{
									monitor(column * PIECE + 40, y);
									monitor(column * PIECE + 88, y);
								}
								else
								{
									ring(column * PIECE + 52, y - 20);
									ring(column * PIECE + 76, y - 20);
								}
							}
							break;
						}
						case Room::CANYON:
						{
							// Down there, and platforms over it for those who'd rather stay up
							const int high = mY;
							if (!dropDown(getCliff(6, 8)))
								break;
							const int first = (int)mColumns.size();
							const int count = mRandom.between(3, 5);
							flat(count, mY - high >= 128);
							if (mY - high >= 128)
							{
								for (int k = 0; k + 1 < count; k += 2)
								{
									addPlatform(first + k, 1, high + ((k % 4 == 0) ? 0 : 32));
									ringsInTheAir((first + k) * PIECE + 128, high - 36, 90);
								}
							}
							ringLine(first * PIECE + 60, 5);
							badnik((first + count - 1) * PIECE);
							goUp(mY - high);
							rest(1);
							break;
						}
						case Room::SPIKES:
						{
							const int count = mRandom.between(2, 3);
							flat(count * 2);
							for (int k = 0; k < count; ++k)
							{
								const int x = startX + 80 + k * 2 * PIECE;
								const int width = mRandom.between(1, 2);
								if (spikes(x, width))
									ringsInTheAir(x + width * 16, mY - 72, 100);
								else
									badnik(x);
							}
							break;
						}
						case Room::BADNIKS:
						{
							const int count = mRandom.between(3, 4);
							land(count, 80);
							slope(mRandom.chance(50) ? 1 : -1, 1);
							for (int x = startX + 80; x < getX() - 80; x += PIECE)
								badnik(x);
							monitor(getX() - 50, ground(getX() - 50));
							break;
						}
						case Room::SPEEDWAY:
						{
							addBooster();
							slope(1, mRandom.between(2, 3));
							land(mRandom.between(3, 4));
							for (int x = startX + 160; x < getX() - 200; x += 170)
								ringLine(x, 4);
							break;
						}
						case Room::NOOK:
						{
							// A hole with something in it
							const int high = mY;
							if (!dropDown(getCliff(4, 6)))
								break;
							flat(2);
							monitor(getX() - 190, mY, 3);
							if (mRandom.chance(50))
								monitor(getX() - 145, mY);
							goUp(mY - high);
							rest(1);
							break;
						}
						case Room::TOYS:
						{
							const int count = mRandom.between(3, 4);
							flat(count + 1);
							if (mTheme.mToys.empty())
								break;
							const int distance = mTheme.mToys[0].mDistance;
							for (int x = startX + 90; x < getX() - 120; x += distance * 2)
							{
								const Toy& toy = mRandom.pick(mTheme.mToys);
								if (!isFree(x, distance))
									continue;
								addObject(x, mY - toy.mUp, toy.mType, toy.mSubtype);
								ring(x - 12, mY - toy.mUp - 84);
								ring(x + 12, mY - toy.mUp - 84);
							}
							break;
						}
						case Room::CROSSING:
						{
							// Something that moves over a pit. Whoever falls down there gets out again, too
							const std::vector<const Gadget*> gadgets = getGadgets(Room::CROSSING);
							const int high = mY;
							if (gadgets.empty() || !dropDown(getCliff(6, 7)))
								break;
							const int left = getX() - PIECE + mTheme.mRightWidth * BLOCK;
							const int first = (int)mColumns.size();
							if (mKit.mHasShelves)
							{
								// One on each side
								const Gadget& gadget = *gadgets.front();
								flat(2);
								addObject(left + 32, high + gadget.mUp, gadget.mType, gadget.mSubtype);
								ringsInTheAir(left + 150, high - 40, 100);
								const int low = mY;
								if (goUp(mY - high) && low - mY >= 130)
									addObject(getX() - mTheme.mLeftWidth * BLOCK - 32, mY + gadget.mUp, gadget.mType, gadget.mSubtype, true);
								flat(1);
								break;
							}
							flat(mRandom.between(3, 4));
							flat(1, true);		// Where the spring will be
							const int right = getX() + PIECE / 2;
							const int size = gadgets.front()->mSize;
							const int count = std::max(2, (right - left - 40) / (size * 2 + 76));
							for (int k = 0; k < count; ++k)
							{
								const Gadget& gadget = *gadgets[(size_t)k % gadgets.size()];
								const int x = left + (right - left) * (k * 2 + 1) / (count * 2);
								addObject(x, high + gadget.mUp, gadget.mType, gadget.mSubtype);
								ring(x - 12, high - 28);
								ring(x + 12, high - 28);
							}
							if (mRandom.chance(60))
								spikes(first * PIECE + mRandom.between(60, 130), 2);
							else
								monitor(first * PIECE + 60, ground(first * PIECE + 60));
							goUp(mY - high);
							rest(1);
							break;
						}
						case Room::RUBBLE:
						{
							// Rows of something that breaks when jumping on it; low enough to just jump over it
							const std::vector<const Gadget*> gadgets = getGadgets(Room::RUBBLE);
							const int count = mRandom.between(2, 3);
							flat(count * 2, true);
							if (gadgets.empty())
								break;
							const Gadget& gadget = *gadgets.front();
							for (int k = 0; k < count; ++k)
							{
								const int x = startX + 100 + k * PIECE * 2;
								const int wide = (gadget.mUp > 24) ? 1 : mRandom.between(1, 3);
								for (int n = 0; n < wide; ++n)		// Never one on top of another: it would stay up there when those below are gone
									addObject(x + n * 2 * gadget.mSize, mY - gadget.mUp, gadget.mType, gadget.mSubtype);
								const int behind = x + wide * gadget.mSize * 2 + 24;
								if (mRandom.chance(35))
									monitor(behind, ground(behind));
								else
									ringLine(behind - 10, 3);
								ringsInTheAir(x + (wide - 1) * gadget.mSize, mY - 100, 100);
							}
							break;
						}
						case Room::QUICKSAND:
						{
							const int count = mRandom.between(2, 4);
							if (addPool(count))
								flat(1);
							else
								badnik(getX() - 60);
							break;
						}
						case Room::SAND_SLIDE:
						{
							// First somewhere it can go down from
							if (mY > getHighest() + 2 * PIECE)
								goUp(getCliff(5, 8));
							addSandSlide(mRandom.between(2, 4));
							flat(1);
							break;
						}
						case Room::SLIDE:
						{
							// All the way down, as fast as possible
							slope(-1, 2);
							const int x = getX();
							slope(1, mRandom.between(4, 6));
							for (int k = x + 40; k < getX() - 120; k += 230)
								ringLine(k, 5);
							flat(2);
							if (mRandom.chance(50))
								badnik(getX() - 60);
							break;
						}
						case Room::HAZARDS:
						{
							if (mTheme.mZone == 9)
							{
								const int kind = mRandom.get(10);
								if (kind < 3 && addRoller())
									break;
								if (kind < 8)
								{
									// Nozzles in the ground with fire coming out of them, or balls with spikes going round on their chains
									const bool isFire = (kind & 1) != 0;
									const int count = mRandom.between(2, 4), distance = mRandom.between(9, 12) * BLOCK;
									flat((count * distance + 160) / PIECE + 1, true);
									for (int k = 0; k < count; ++k)
									{
										const int x = startX + 130 + k * distance;
										if (isFire)
											addObject(x, mY - 8, LAVA_REEF_NOZZLE, 0x96, true);
										else
											addObject(x, mY - 64 - ((k & 1) ? 40 : 0), LAVA_REEF_CHAIN, (k & 1) ? 3 : 2, (k & 1) != 0);
										ringsInTheAir(x + distance / 2, mY - 40, 60);
									}
									break;
								}
							}
							const std::vector<const Gadget*> gadgets = getGadgets(Room::HAZARDS);
							const int count = mRandom.between(2, 3);
							flat(count * 2, true);
							if (gadgets.empty())
								break;
							const Gadget& gadget = *gadgets.front();
							for (int k = 0; k < count; ++k)
							{
								const int x = startX + 150 + k * PIECE * 2;
								if (mTheme.mZone == 3)
								{
									// Bumpers in all kinds of rows
									const int kind = mRandom.get(3);
									for (int n = 0; n < 3; ++n)
										addObject(x + (n - 1) * 60, mY - gadget.mUp - ((kind == 0) ? 0 : (kind == 1) ? (n * 28) : ((n == 1) ? 44 : 0)), gadget.mType, gadget.mSubtype);
									ringLine(x - 36, 4);
								}
								else
								{
									addObject(x, mY - gadget.mUp, gadget.mType, gadget.mSubtype);
									ringsInTheAir(x, mY - 96, 100);
								}
							}
							break;
						}
						case Room::WHEEL:
						{
							// Three of them going round
							const std::vector<const Gadget*> gadgets = getGadgets(Room::WHEEL);
							flat(4, true);
							if (gadgets.empty())
								break;
							const Gadget& gadget = *gadgets.front();
							const int x = startX + PIECE * 2;
							static const uint8_t PLACES[3] = { 0x80, 0x2b, 0xd5 };
							for (const uint8_t place : PLACES)
								addObject(x, mY - gadget.mUp, gadget.mType, place);
							for (int k = 0; k < 4; ++k)
								ring(x + ((k & 1) ? 12 : -12), mY - gadget.mUp + ((k & 2) ? 12 : -12));
							if (mTheme.mZone != 3)
								ringsInTheAir(x, mY - gadget.mUp - 120, 100);
							badnik(startX + 90);
							break;
						}
						case Room::STAIRCASE:
						{
							// It rises when stepping on it
							const std::vector<const Gadget*> gadgets = getGadgets(Room::STAIRCASE);
							const int floors = mRandom.between(1, 2);
							for (int k = 0; k < floors && !gadgets.empty(); ++k)
							{
								if (mY - 128 < getHighest() && !dropDown(224))
									break;
								flat(2, true);
								const int before = mY;
								const int wall = getX() + PIECE - mTheme.mLeftWidth * BLOCK;
								if (!goUp(144, false))
									break;
								if (before - mY > STEP)
									addObject(wall - 112, before - gadgets.front()->mUp, gadgets.front()->mType, gadgets.front()->mSubtype, true);
								flat(2);
								ringLine(getX() - 180, 4);
							}
							break;
						}
						case Room::BOWL:
						{
							// Down and up again, best at full speed
							const int count = mRandom.between(1, 2);
							const int deep = mRandom.between(2, 4);
							for (int k = 0; k < count; ++k)
							{
								if (mRandom.chance(60) && addWoven(3, 6))
								{
									flat(1);
									continue;
								}
								slope(1, deep);
								rest(1);
								if (mRandom.chance(50))
									badnik(getX() - 60);
								slope(-1, deep);
							}
							for (int x = startX + 60; x < getX() - 150; x += mRandom.between(200, 300))
								ringLine(x, 4);
							flat(1);
							break;
						}
						case Room::ZIGGURAT:
						{
							// Stairs for giants, and something nice at the top
							const int floors = mRandom.between(2, 3);
							int steps = 0;
							for (int k = 0; k < floors && goUp(STEP); ++k, ++steps)
								rest(1);
							flat(1);
							if (steps > 0)
							{
								monitor(getX() - 70, mY, (steps >= 3) ? 3 : -1);
								for (int k = 0; k < steps; ++k)
								{
									if (!dropDown(STEP))
										break;
									flat(1);
								}
							}
							badnik(getX() - 60);
							break;
						}
						case Room::TRENCHES:
						{
							// One little hole after the other
							const int count = mRandom.between(2, 4);
							for (int k = 0; k < count; ++k)
							{
								const int high = mY;
								if (!dropDown(STEP))
									break;
								const int from = getX();
								rest(mRandom.between(1, 2));
								if (k % 2 != 0 || !spikes(from + 60, 1))
									ringLine(from + 40, 3);
								if (!goUp(mY - high))
									break;
								flat(1);
								if (mRandom.chance(40))
									badnik(getX() - 50);
							}
							break;
						}
						case Room::PILLARS:
						{
							// Land that has been left standing: from one to the next with a good jump, or down there and up again
							const int high = mY;
							const int count = mRandom.between(2, 3);
							for (int k = 0; k < count; ++k)
							{
								if (!dropDown(getCliff(5, 7)))
									break;
								ringsInTheAir(getX() + 30, high - 50, 130);
								rest(1);
								if (k == 0 || mRandom.chance(40))
									ringLine(getX() - 100, 3);
								if (!goUp(mY - high + mRandom.between(-1, 1) * 48))
									break;
								rest(1);
								if (k + 1 < count && mRandom.chance(35))
									monitor(getX() - 60, ground(getX() - 60));
							}
							break;
						}
						case Room::BRIDGE:
						{
							// A whole way across. Down there, nobody's been for a while
							const int high = mY;
							if (!dropDown(getCliff(6, 8)))
								break;
							const int first = (int)mColumns.size();
							const int count = mRandom.between(4, 6);
							flat(count, true);
							if (mY - high >= 160)
							{
								const int hole = mRandom.between(1, count - 2);
								addPlatform(first, hole, high & ~15);
								if (count - hole - 1 > 0)
									addPlatform(first + hole + 1, count - hole - 1, high & ~15);
								for (int k = 0; k < count - 1; ++k)
								{
									if (k != hole && mRandom.chance(60))
										ringLine((first + k) * PIECE + 30, 3, mY - high + 24);
								}
							}
							badnik(first * PIECE + mRandom.between(1, count - 1) * PIECE);
							monitor(first * PIECE + 60, mY, mRandom.chance(40) ? 3 : -1);
							goUp(mY - high);
							rest(1);
							break;
						}
						case Room::CASCADE:
						{
							// Like down a waterfall
							const int count = mRandom.between(2, 4);
							for (int k = 0; k < count; ++k)
							{
								const int x = getX();
								if (!dropDown(getCliff(4, 6)))
									break;
								ringsOverEdge(x + 40, mAct.mGround[(size_t)x] - 24);
								land(mRandom.between(1, 2));
							}
							break;
						}
						default:	// TREASURE
						{
							flat(3);
							for (int x = startX + 60; x < startX + 300; )
							{
								// The largest ones they have
								const int width = std::min(200, startX + 350 - x);
								size_t least = 9;
								while (least > 3 && !mZone.hasRingGroup(RingGroup::Kind::BLOCK, width, 110, least))
									--least;
								x += 60 + ringGroup(x + width / 2, mY - 24, width, 110, 1u << (int)RingGroup::Kind::BLOCK, least);
							}
							break;
						}
					}
				}
			};

			std::string getName(const Theme& theme, uint32_t seed)
			{
				Random random(seed ^ 0x6e616d65u);
				const int first = random.get(8);
				int second = random.get(8);
				if (isPark(theme))
					return "ROBOTNIKLAND";
				if (isCastle(theme))
					return "WAWARIO CASTLE";
				if (std::strcmp(theme.mNames[first], theme.mNames[8 + second]) == 0)
					second = (second + 1) % 8;
				return std::string(theme.mNames[first]) + " " + theme.mNames[8 + second];
			}

			// Which rooms, in which order: like from a shuffled deck, and what goes up is followed by something else
			// Only a few of all there are, so that each act has got its own ones
			std::vector<Room> chooseRooms(const Theme& theme, const Character& character, Random& random)
			{
				const auto shuffle = [&random](std::vector<Room>& deck)
				{
					for (int k = (int)deck.size() - 1; k > 0; --k)
						std::swap(deck[(size_t)k], deck[(size_t)random.get(k + 1)]);
				};
				std::vector<Room> own = theme.mStyle.mRooms;
				shuffle(own);
				std::vector<Room> land = { Room::BOWL, Room::ZIGGURAT, Room::TRENCHES, Room::PILLARS, Room::BRIDGE, Room::CASCADE };
				for (const Room room : { Room::STEPS_UP, Room::LEAP, Room::BIG_JUMP, Room::CANYON, Room::HILLS, Room::PLATFORMS, Room::HIGH_ROAD, Room::TOWER, Room::NOOK, Room::SPEEDWAY })
				{
					if (std::find(own.begin(), own.end(), room) == own.end())
						land.push_back(room);
				}
				shuffle(land);
				// What there's more of in this act comes early, and twice
				std::vector<Room> favorites = character.mRooms;
				shuffle(favorites);
				land.insert(land.begin(), favorites.begin(), favorites.end());
				// What the zone is known for first, then the others in between
				std::vector<Room> deck;
				size_t nextOwn = 0, nextLand = 0;
				while (deck.size() < 12 && (nextOwn < own.size() || nextLand < land.size()))
				{
					const bool isOwn = (nextLand >= land.size() || (nextOwn < own.size() && random.chance(45)));
					const Room room = isOwn ? own[nextOwn++] : land[nextLand++];
					if (std::find(deck.begin(), deck.end(), room) == deck.end() || (!isOwn && nextLand <= favorites.size() && deck.back() != room))
						deck.push_back(room);
				}
				// Quicksand always comes up early enough
				if (std::find(own.begin(), own.end(), Room::QUICKSAND) != own.end())
				{
					const auto it = std::find(deck.begin(), deck.end(), Room::QUICKSAND);
					const size_t place = (size_t)random.get(3);
					if (it != deck.end())
						std::swap(*it, deck[place]);
					else
						deck[place] = Room::QUICKSAND;
				}
				return deck;
			}

			// Where the land goes from star post to star post. Never the same way twice in a row, and always with some land low enough for the
			// middle route over it
			std::vector<Part> chooseParts(int& outLevel, int numParts, bool isPark, Random& random)
			{
				std::vector<Part> parts;
				for (int tries = 0; tries < 50; ++tries)
				{
					parts.clear();
					int level = random.chance(40) ? 1 : random.chance(50) ? 0 : 2;
					if (isPark)
						level = 1;
					outLevel = level;
					int low = 0;
					while ((int)parts.size() < numParts)
					{
						std::vector<Part> list;
						if (level == 0)
							list = { Part::BASIN, Part::CLIMB, Part::CLIMB, Part::MOUNTAIN, Part::MOUNTAIN };
						else if (level == 1)
							list = { Part::VALLEY, Part::VALLEY, Part::TWINS, Part::RIDGE, Part::MOUNTAIN, Part::DESCENT };
						else
							list = { Part::DESCENT, Part::DESCENT, Part::DESCENT, Part::RIDGE };
						Part part = random.pick(list);
						if (!parts.empty() && parts.back() == part)
							continue;
						parts.push_back(part);
						low += (part == Part::RIDGE) ? 0 : 1;
						// (Where it ends)
						level = (part == Part::BASIN || part == Part::DESCENT) ? 0 : (part == Part::MOUNTAIN) ? ((level == 0) ? 1 : 0) : (part == Part::CLIMB) ? 1 : level;
					}
					if (low >= numParts - 1)
						break;
				}
				return parts;
			}

			// The numbers of the pieces the background needs: those stay
			std::vector<bool> getBackground(const Zone& zone)
			{
				std::vector<bool> used(256, false);
				used[0] = true;
				const int width = zone.mRom.get16(zone.mLayout + 2);
				const int height = std::min<int>(zone.mRom.get16(zone.mLayout + 6), NUM_ROWS);
				for (int row = 0; row < height; ++row)
				{
					const uint32_t address = zone.mLayout + (uint32_t)(zone.mRom.get16(zone.mLayout + 10 + (uint32_t)row * 4) - 0x8000);
					for (int x = 0; x < width; ++x)
						used[zone.mRom.get8(address + (uint32_t)x)] = true;
				}
				return used;
			}

			void add16(std::vector<uint8_t>& data, int value)
			{
				data.push_back((uint8_t)(value >> 8));
				data.push_back((uint8_t)value);
			}

			// What fills the ground isn't solid everywhere, as nobody gets there in the game's own acts: where it's next to the open air, it needs to be.
			// Only the land, though: the same blocks also make pillars that stand in front of the way
			void closeSides(Act& act, const Theme& theme, const Zone& zone)
			{
				std::vector<bool> isFull(0x400);
				for (int block = 1; block < 0x400; ++block)
				{
					isFull[(size_t)block] = true;
					for (int x = 0; x < BLOCK; ++x)
						isFull[(size_t)block] = isFull[(size_t)block] && (zone.mSolid[(size_t)(block * BLOCK + x)] == 16);
				}
				std::vector<bool> isWallpaper(0x400);
				isWallpaper[0] = true;
				for (int k = 0; k < BLOCKS * BLOCKS && theme.mWallpaper >= 0; ++k)
					isWallpaper[(size_t)(zone.getBlock(theme.mWallpaper, k % BLOCKS, k / BLOCKS) & 0x3ff)] = true;
				const int width = act.mColumns * BLOCKS;
				const int height = NUM_ROWS * BLOCKS;
				const std::vector<uint16_t> blocks = act.mBlocks;
				const auto isInLand = [&](int x, int y)
				{
					const size_t middle = (size_t)(x * BLOCK + BLOCK / 2);
					for (int layer = 0; layer < 2; ++layer)
					{
						if (middle < act.mSurface[layer].size() && act.mSurface[layer][middle] >= 0 && y >= act.mSurface[layer][middle] / BLOCK && y * BLOCK < act.mUnderside[layer][middle])
							return true;
					}
					return (middle < act.mGround.size() && act.mGround[middle] >= 0 && y >= act.mGround[middle] / BLOCK);
				};
				const auto isAir = [&](int x, int y)
				{
					if (x < 0 || x >= width || y < 0 || y >= height)
						return false;
					const uint16_t block = blocks[(size_t)(y * width + x)];
					if ((block & 0xf000) != 0)
						return false;
					if (isWallpaper[(size_t)(block & 0x3ff)])
						return true;
					const size_t middle = (size_t)(x * BLOCK + BLOCK / 2);
					return middle < act.mGround.size() && act.mGround[middle] >= 0 && !isInLand(x, y);		// Plants and such
				};
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const uint16_t block = blocks[(size_t)(y * width + x)];
						const bool isSame = ((block >> 12) & 3) == (block >> 14);		// Not where a loop has two ways
						if (isSame && isFull[(size_t)(block & 0x3ff)] && isInLand(x, y) && (isAir(x - 1, y) || isAir(x + 1, y) || isAir(x, y + 1)))
							act.mBlocks[(size_t)(y * width + x)] |= 0xa000;
					}
				}
			}

			// A zone's pieces of ground are made for the open caves: with the wallpaper around them, it has to go on behind them, or there are holes to look through
			void hangWallpaper(Act& act, const Theme& theme, const Zone& zone)
			{
				if (theme.mWallpaper < 0)
					return;
				const int width = act.mColumns * BLOCKS;
				const int height = NUM_ROWS * BLOCKS;
				const auto getPaper = [&](int x, int y) { return zone.getBlock(theme.mWallpaper, x % BLOCKS, y % BLOCKS); };
				const auto isPaper = [&](int x, int y)
				{
					return x >= 0 && x < width && y >= 0 && y < height && act.mBlocks[(size_t)(y * width + x)] == getPaper(x, y);
				};
				// It doesn't start at the same place everywhere: rooms are put together at any height
				std::vector<bool> isPart(0x400, false);
				for (int k = 0; k < BLOCKS * BLOCKS; ++k)
					isPart[(size_t)(getPaper(k % BLOCKS, k / BLOCKS) & 0x3ff)] = true;
				isPart[0] = false;
				std::vector<Behind> papers;
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						if ((act.mBlocks[(size_t)(y * width + x)] & 0x3ff) == 0 || isPaper(x, y))
							continue;
						// Two blocks away is enough for the biggest slopes and crystals
						bool isNear = false;
						for (int k = 0; k < 25 && !isNear; ++k)
							isNear = isPaper(x + k % 5 - 2, y + k / 5 - 2);
						int shift = 0;
						if (!isNear)
						{
							// The start that most of it around here fits to
							if (isPart[(size_t)(act.mBlocks[(size_t)(y * width + x)] & 0x3ff)])
								continue;
							uint16_t around[25];
							int found = 0;
							for (int k = 0; k < 25; ++k)
							{
								const int otherX = x + k % 5 - 2, otherY = y + k / 5 - 2;
								const bool isInside = (otherX >= 0 && otherX < width && otherY >= 0 && otherY < height);
								around[k] = isInside ? act.mBlocks[(size_t)(otherY * width + otherX)] : (uint16_t)0;
								if (!isPart[(size_t)(around[k] & 0x3ff)])
									around[k] = 0;
								found += (around[k] != 0) ? 1 : 0;
							}
							if (found == 0)
								continue;
							int most = -1;
							for (int start = 0; start < BLOCKS * BLOCKS; ++start)
							{
								int same = 0;
								for (int k = 0; k < 25; ++k)
									same += (around[k] != 0 && ((around[k] ^ getPaper(x + BLOCKS + k % 5 - 2 + start % BLOCKS, y + BLOCKS + k / 5 - 2 + start / BLOCKS)) & 0x0fff) == 0) ? 1 : 0;
								if (same > most)
								{
									most = same;
									shift = start;
								}
							}
						}
						Behind paper;
						paper.mX = (int16_t)x;
						paper.mY = (int16_t)y;
						paper.mBlock = (uint16_t)(getPaper(x + shift % BLOCKS, y + shift / BLOCKS) & 0x0fff);
						papers.push_back(paper);
					}
				}
				act.mBehind.insert(act.mBehind.begin(), papers.begin(), papers.end());		// Ground goes over it
			}

			// Of some decoration, only a part is left where something else took the place of the rest: half a bush, hanging in the air. In the zone's own act, these
			// are never that narrow
			struct Decoration
			{
				int mZone;
				uint16_t mFrom, mTo;		// Blocks
				int mLeast;					// How many of them are next to each other at least
			};
			const Decoration DECORATIONS[] = { { 2, 0x151, 0x156, 4 }, { 2, 0x159, 0x164, 4 }, { 2, 0x18f, 0x192, 4 }, { 7, 0x066, 0x066, 2 } };	// Marble Garden's bushes and palms, Mushroom Hill's poles
			void clearLeftovers(Act& act)
			{
				if (act.mSnow != Act::Snow::NONE)
					return;
				const int width = act.mColumns * BLOCKS;
				const int height = NUM_ROWS * BLOCKS;
				for (int y = 0; y < height; ++y)
				{
					uint16_t* row = &act.mBlocks[(size_t)(y * width)];
					const auto isDecoration = [row](int x)  { return (row[x] & 0x3ff) != 0 && (row[x] & 0xf000) == 0; };
					for (int from = 0; from < width; ++from)
					{
						if (!isDecoration(from))
							continue;
						int to = from;
						while (to + 1 < width && isDecoration(to + 1))
							++to;
						int least = 0;
						for (int x = from; x <= to; ++x)
						{
							const uint16_t number = (uint16_t)(row[x] & 0x3ff);
							const Decoration* one = std::find_if(std::begin(DECORATIONS), std::end(DECORATIONS), [&](const Decoration& decoration)  { return decoration.mZone == act.mZone && number >= decoration.mFrom && number <= decoration.mTo; });
							if (one == std::end(DECORATIONS))
							{
								least = 0;
								break;
							}
							least = one->mLeast;
						}
						if (to - from + 1 < least)
						{
							for (int x = from; x <= to; ++x)
							{
								row[x] = 0;
								// The same in the grass it stood in
								if (y + 1 < height && act.mZone == 2 && x > 0)
								{
									uint16_t* grass = &row[x + width];
									const uint16_t number = (uint16_t)(grass[0] & 0x3ff);
									if ((grass[0] & 0xf000) == 0 && (number == 0x157 || number == 0x158 || number == 0x165 || number == 0x166) && ((grass[-1] & 0xfff) == 0x07e || (grass[-1] & 0xfff) == 0x47f))
										grass[0] = (uint16_t)((grass[-1] & 0xf000) | (((grass[-1] & 0xfff) == 0x07e) ? 0x47f : 0x07e));
								}
							}
						}
						from = to;
					}
				}
			}

			// Whatever stands around where the character walks is behind them. In the zones' own acts, some of it is in front: for that, there are new blocks that look
			// the same. Only for what's more than the edge of the grass, and not in the loops
			void moveBehind(Act& act, const Zone& zone)
			{
				const int width = act.mColumns * BLOCKS;
				const int height = NUM_ROWS * BLOCKS;
				std::vector<bool> used(0x400, false);
				for (const uint16_t block : act.mBlocks)
					used[(size_t)(block & 0x3ff)] = true;
				for (const Behind& front : act.mFronts)
					used[(size_t)(front.mBlock & 0x3ff)] = true;
				for (const Behind& behind : act.mBehind)
					used[(size_t)(behind.mBlock & 0x3ff)] = true;
				const std::vector<bool> background = getBackground(zone);
				for (int piece = 0; piece < 256; ++piece)
				{
					for (int k = 0; k < BLOCKS * BLOCKS && background[(size_t)piece]; ++k)
						used[(size_t)(zone.getBlock(piece, k % BLOCKS, k / BLOCKS) & 0x3ff)] = true;
				}
				int next = 0x2ff;
				std::map<uint16_t, uint16_t> known;
				const auto getOther = [&](uint16_t block) -> uint16_t
				{
					const uint16_t number = (uint16_t)(block & 0x3ff);
					const auto it = known.find(number);
					if (it != known.end())
						return (uint16_t)((block & 0xfc00) | it->second);
					while (next > 0 && used[(size_t)next])
						--next;
					if (next <= 0)
						return block;
					act.mBlockNumbers.push_back((uint16_t)next);
					for (int k = 0; k < 8; ++k)
						act.mBlockData.push_back((uint8_t)(zone.mBlockData[(size_t)(number * 8 + k)] & ((k & 1) ? 0xff : 0x7f)));
					known[number] = (uint16_t)next;
					return (uint16_t)((block & 0xfc00) | next--);
				};
				for (int x = 0; x < width; ++x)
				{
					const size_t middle = (size_t)(x * BLOCK + BLOCK / 2);
					if (act.mGround[middle] < 0)
						continue;
					int run = 0;		// How many blocks without a gap over the ground that are in front
					for (int y = height - 1; y >= 0; --y)
					{
						uint16_t& block = act.mBlocks[(size_t)(y * width + x)];
						bool isLand = (y >= act.mGround[middle] / BLOCK);
						for (int layer = 0; layer < 2; ++layer)
							isLand = isLand || (middle < act.mSurface[layer].size() && act.mSurface[layer][middle] >= 0 && y >= act.mSurface[layer][middle] / BLOCK && y * BLOCK < act.mUnderside[layer][middle]);
						if (isLand || (block & 0x3ff) == 0 || (block & 0xf000) != 0)
						{
							run = 0;
							continue;
						}
						if (++run == 2)
							act.mBlocks[(size_t)((y + 1) * width + x)] = zone.isInFront(act.mBlocks[(size_t)((y + 1) * width + x)]) ? getOther(act.mBlocks[(size_t)((y + 1) * width + x)]) : act.mBlocks[(size_t)((y + 1) * width + x)];
						if (run >= 2 && zone.isInFront(block))
							block = getOther(block);
					}
				}
			}

			// Sandopolis: the numbers of all pieces that move the character. All of it, the left half or the right one to the right; the others do something else
			struct SandPiece
			{
				uint8_t mNumber;
				int8_t mKind;
			};
			const SandPiece SAND_PIECES[] = { { 0x7e, 1 }, { 0x7f, 1 }, { 0x85, 1 }, { 0x8a, 1 }, { 0x77, 1 }, { 0x6c, 2 }, { 0x76, 3 }, { 0x0f, -1 }, { 0x13, -1 }, { 0x14, -1 }, { 0x15, -1 }, { 0x16, -1 }, { 0x17, -1 },
											  { 0x35, -1 }, { 0x6d, -1 }, { 0x8c, -1 }, { 0x90, -1 } };
			int getSandKind(const std::vector<uint8_t>& piece, int zone)
			{
				if (zone != 8)
					return 0;
				bool isFlat[2] = { false, false };
				for (int k = 0; k < BLOCKS * BLOCKS; ++k)
				{
					const int number = ((piece[(size_t)k * 2] << 8) | piece[(size_t)k * 2 + 1]) & 0x3ff;
					if ((number >= 0xca && number <= 0xce) || number == 0xdc)
						return 1;
					if (number == 0xd4)
						isFlat[k % BLOCKS / 4] = true;
				}
				return isFlat[0] ? 2 : isFlat[1] ? 3 : 0;
			}

			// Nothing that hurts where the sand carries the character along, or right after it: there'd be no way around it
			bool isOnMovingSand(const Act& act, const Zone& zone, int x, int y)
			{
				const int column = x / PIECE, row = y / PIECE;
				if (zone.mPieces.empty() || act.mZone != 8 || x < 0 || y < 0 || column >= act.mColumns || row >= NUM_ROWS)
					return false;
				std::vector<uint8_t> data(128);
				for (int k = 0; k < BLOCKS * BLOCKS; ++k)
				{
					const uint16_t block = act.mBlocks[(size_t)((row * BLOCKS + k / BLOCKS) * act.mColumns * BLOCKS + column * BLOCKS + k % BLOCKS)];
					data[(size_t)k * 2] = (uint8_t)(block >> 8);
					data[(size_t)k * 2 + 1] = (uint8_t)block;
				}
				int kind = getSandKind(data, act.mZone);
				for (const SandPiece& piece : SAND_PIECES)
				{
					if (kind == 0 && piece.mKind > 0 && std::equal(data.begin(), data.end(), zone.mPieces.begin() + (size_t)piece.mNumber * 128))
						kind = piece.mKind;
				}
				return (kind == 1) || (kind == 2 && x % PIECE < PIECE / 2) || (kind == 3 && x % PIECE >= PIECE / 2);
			}
			// Some of the acts are partly under water, but only in the two zones that have the pictures for it anyway. The lowest route gets wet,
			// everybody who stays up there doesn't. Air comes out of the ground often enough
			void addWater(Act& act, const Theme& theme, uint32_t seed)
			{
				const int themeIndex = (int)(&theme - &getThemes()[0]);
				if (act.mIsDuel || (themeIndex != ICE_CAP && themeIndex != CARNIVAL_NIGHT))
					return;
				Random random(seed ^ 0x57a7e2u);
				if (random.get(100) >= 60)
					return;
				const int width = (int)act.mGround.size();
				const int ground = theme.mLowestRow * PIECE;
				int highest = std::max(act.mStartY, act.mGateY) + 48;		// It must not be higher than that
				for (int x = act.mArenaFrom; x < act.mArenaTo && x < width; ++x)
					highest = std::max(highest, act.mGround[(size_t)x] + 64);
				// Whoever stands with the feet 13 to 22 pixels below the surface only dips in when curling up for a jump. The game takes that for a fall
				// into the water, and hardly anything is left of the jump. So no level floor should be there
				const auto getLongestShallow = [&act, width](int level)
				{
					int longest = 0;
					for (const std::vector<int16_t>* land : { &act.mGround, &act.mSurface[0] })
					{
						int run = 0;
						for (int x = 8; x < width - 8; ++x)
						{
							const int y = (*land)[(size_t)x];
							const bool isShallow = (y >= level + 13 && y <= level + 22 && std::abs((*land)[(size_t)(x - 8)] - y) <= 3 && std::abs((*land)[(size_t)(x + 8)] - y) <= 3);
							run = isShallow ? (run + 1) : 0;
							longest = std::max(longest, run);
						}
					}
					return longest;
				};
				int shortestShallow = 25;			// No water at all rather than more than that
				const int firstLevel = std::max(ground - 256, highest);
				for (int level = firstLevel; level <= ground + 32 && shortestShallow > 0; level += 4)
				{
					int wet = 0;
					int longest = 0, run = 0, last = 0;
					bool isFine = true;
					for (int x = 0; x < width && isFine; ++x)
					{
						const int y = act.mGround[(size_t)x];
						if (y >= 0)
							last = y;
						const bool isWet = (last > level + 30);
						isFine = (y >= 0 || !isWet);			// Nobody is fast enough for a loop down there
						wet += isWet ? 1 : 0;
						run = isWet ? (run + 1) : 0;
						longest = std::max(longest, run);
					}
					if (!isFine || longest > 4400 || wet > width * 42 / 100)
						continue;
					if (wet < width * 9 / 100)
						break;
					const int shallow = getLongestShallow(level);
					if (shallow < shortestShallow)
					{
						shortestShallow = shallow;
						act.mWaterLevel = level;
					}
				}
				if (act.mWaterLevel == 0)
					return;

				act.mBackdrop = Backdrop::OWN;		// The other ones don't know about water
				if (random.chance(75))
				{
					act.mMusic = SNOW_MUSIC;
					act.mOwnSong = (int8_t)DEEP_SEA_SONG;
				}
				act.mHue = 0;						// Water looks best in the zone's own colors
				const auto isTaken = [&act](int x, int y, int room)
				{
					const auto isClose = [x, y, room](const auto& thing)  { return std::abs(thing.mX - x) < room && std::abs(thing.mY - y) < 72; };
					return std::any_of(act.mObjects.begin(), act.mObjects.end(), isClose) || std::any_of(act.mVisitors.begin(), act.mVisitors.end(), isClose)
						|| std::any_of(act.mPits.begin(), act.mPits.end(), [x](const Pit& pit)  { return x > pit.mFromX - 40 && x < pit.mToX + 40; });
				};
				std::vector<Object> sources;
				for (int layer = 0; layer < 2; ++layer)
				{
					const std::vector<int16_t>& land = (layer == 0) ? act.mGround : act.mSurface[0];
					int next = 0;				// Where the next one should be
					bool wasWet = false;
					for (int x = 40; x < width - 40; x += 4)
					{
						const int y = land[(size_t)x];
						if (y < act.mWaterLevel + 70)
						{
							if (y >= 0)
								wasWet = false;
							continue;
						}
						if (!wasWet)
							next = x + 260;
						wasWet = true;
						if (x < next || std::abs(land[(size_t)(x - 16)] - y) > 3 || std::abs(land[(size_t)(x + 16)] - y) > 3 || isTaken(x, y, (x < next + 300) ? 44 : 26))
							continue;
						Object source;
						source.mX = x;
						source.mY = y + 3;		// Then a big one is fully grown right when it gets to the face of whoever stands there, small or tall
						source.mType = AIR_BUBBLES;
						source.mSubtype = (uint8_t)(0x80 | random.get(2));		// Every one or every second time, there's a big one
						sources.push_back(source);
						next = x + 620 + random.get(260);
					}
				}
				act.mObjects.insert(act.mObjects.end(), sources.begin(), sources.end());
				std::stable_sort(act.mObjects.begin(), act.mObjects.end(), [](const Object& a, const Object& b)  { return a.mX < b.mX; });
				// Nothing burns down there
				act.mVisitors.erase(std::remove_if(act.mVisitors.begin(), act.mVisitors.end(), [&act](const Visitor& visitor)
				{
					const VisitorKind kind = visitor.mKind;
					return visitor.mY > act.mWaterLevel + 8 && (kind == VisitorKind::FLAME || kind == VisitorKind::FIREBALL || kind == VisitorKind::LIGHTNING || kind == VisitorKind::MORTAR);
				}), act.mVisitors.end());
			}

			void clearMovingSand(Act& act, const Zone& zone)
			{
				if (act.mZone != 8)
					return;
				const auto isThere = [&](int x, int y)
				{
					for (int before = -24; before <= 264; before += 24)		// The sand always goes to the right
					{
						if (isOnMovingSand(act, zone, x - before, y) || isOnMovingSand(act, zone, x - before, y + 32))
							return true;
					}
					return false;
				};
				act.mObjects.erase(std::remove_if(act.mObjects.begin(), act.mObjects.end(), [&](const Object& object)  { return object.mType == SPIKES && isThere(object.mX, object.mY); }), act.mObjects.end());
				act.mVisitors.erase(std::remove_if(act.mVisitors.begin(), act.mVisitors.end(), [&](const Visitor& visitor)
				{
					return canHurt(visitor.mKind) && isThere(visitor.mX, visitor.mY - 8);
				}), act.mVisitors.end());
			}

			// From blocks to pieces: mostly the zone's own ones. False if it's too much for the game's memory.
			bool makeLayout(Act& act, const Zone& zone)
			{
				typedef std::vector<uint8_t> Data;
				std::map<Data, int> known;
				for (int k = 255; k >= 0; --k)
					known[Data(zone.mPieces.begin() + k * 128, zone.mPieces.begin() + k * 128 + 128)] = k;		// The first one with the same content counts
				std::vector<bool> used = getBackground(zone);
				const bool isPainted = (act.mSnow != Act::Snow::NONE);		// None of the zone's own pieces is good for anything then
				if (isPainted)
				{
					known.clear();
					known[Data(128, 0)] = 0;
					std::fill(used.begin(), used.end(), false);
					used[0] = true;
				}

				// New ones get numbers from 256 on at first
				std::vector<Data> added;
				std::vector<std::vector<int>> places;		// The columns each of them is in
				std::vector<int> numbers((size_t)(act.mColumns * NUM_ROWS));
				const int lastRow = std::min(act.mBottom / PIECE + 1, NUM_ROWS - 1);		// Nobody ever sees the ones below that: all the same, or they'd take the space of a longer act
				Data data(128);
				for (int row = 0; row < NUM_ROWS; ++row)
				{
					for (int column = 0; column < act.mColumns; ++column)
					{
						if (row > lastRow)
						{
							numbers[(size_t)(row * act.mColumns + column)] = numbers[(size_t)(lastRow * act.mColumns + column)];
							continue;
						}
						for (int k = 0; k < BLOCKS * BLOCKS; ++k)
						{
							const uint16_t block = act.mBlocks[(size_t)((row * BLOCKS + k / BLOCKS) * act.mColumns * BLOCKS + column * BLOCKS + k % BLOCKS)];
							data[(size_t)k * 2] = (uint8_t)(block >> 8);
							data[(size_t)k * 2 + 1] = (uint8_t)block;
						}
						const auto it = known.find(data);
						int number = 0;
						if (it != known.end())
						{
							number = it->second;
						}
						else
						{
							number = 256 + (int)added.size();
							known[data] = number;
							added.push_back(data);
							places.push_back(std::vector<int>());
						}
						if (number < 256)
							used[(size_t)number] = true;
						else
							places[(size_t)number - 256].push_back(column);
						numbers[(size_t)(row * act.mColumns + column)] = number;
					}
				}
				// There are only 256 numbers, but nobody sees all of the act at once. So one of them can be something else further on: what's near the
				// character is right, see "Act::getPieceAt"
				struct Part
				{
					int mFrom = 0, mTo = 0;		// Columns
					int mAdded = 0;
				};
				std::vector<Part> parts;
				for (size_t k = 0; k < added.size(); ++k)
				{
					std::vector<int>& columns = places[k];
					std::sort(columns.begin(), columns.end());
					for (size_t n = 0; n < columns.size(); ++n)
					{
						if (n == 0 || columns[n] - columns[n - 1] >= Act::PIECES_APART)
						{
							parts.push_back(Part());
							parts.back().mFrom = columns[n];
							parts.back().mAdded = (int)k;
						}
						parts.back().mTo = columns[n];
					}
				}
				std::stable_sort(parts.begin(), parts.end(), [](const Part& a, const Part& b)  { return a.mFrom < b.mFrom; });
				std::vector<std::map<int, int>> numberAt(added.size());		// From which column on it has which one
				std::vector<int> busyTo(256, -1000);
				std::vector<int> kinds(256, 0);
				if (act.mZone == 8)			// The game moves whoever stands on a piece with one of these numbers
				{
					for (const SandPiece& piece : SAND_PIECES)
						kinds[piece.mNumber] = piece.mKind;
				}
				int numUsed = 0;
				for (const Part& part : parts)
				{
					const int kind = getSandKind(added[(size_t)part.mAdded], act.mZone);
					int place = 0;
					for (int number = 255; number > 0; --number)
					{
						// The one that has been used the last time not too long ago: some stay free
						if (!used[(size_t)number] && kinds[(size_t)number] == kind && busyTo[(size_t)number] + Act::PIECES_APART <= part.mFrom && (place == 0 || busyTo[(size_t)number] > busyTo[(size_t)place]))
							place = number;
					}
					if (place == 0)
						return false;
					numUsed += (busyTo[(size_t)place] < 0) ? 1 : 0;
					busyTo[(size_t)place] = part.mTo;
					numberAt[(size_t)part.mAdded][part.mFrom] = place;
					act.mPieceNumbers.push_back((uint8_t)place);
					act.mPieceColumns.push_back(std::make_pair((int16_t)part.mFrom, (int16_t)part.mTo));
					act.mPieces.insert(act.mPieces.end(), added[(size_t)part.mAdded].begin(), added[(size_t)part.mAdded].end());
				}
				act.mNumbersUsed = numUsed + (int)std::count(used.begin(), used.end(), true);

				// Sizes of foreground and background, pointers to the rows of both (it will be at 0x8000 in RAM), then the rows; those that look the same are only there once
				const int backgroundWidth = zone.mRom.get16(zone.mLayout + 2);
				const int backgroundHeight = zone.mRom.get16(zone.mLayout + 6);
				const int start = 8 + NUM_ROWS * 4;
				std::vector<Data> rows;
				std::vector<int> starts;
				int size = start;
				const auto addRow = [&](const Data& data)
				{
					for (size_t k = 0; k < rows.size(); ++k)
					{
						if (rows[k] == data)
							return starts[k];
					}
					rows.push_back(data);
					starts.push_back(0x8000 + size);
					size += (int)data.size();
					return starts.back();
				};
				add16(act.mLayout, act.mColumns);
				add16(act.mLayout, backgroundWidth);
				add16(act.mLayout, NUM_ROWS);
				add16(act.mLayout, backgroundHeight);
				for (int row = 0; row < NUM_ROWS; ++row)
				{
					Data data((size_t)act.mColumns);
					for (int column = 0; column < act.mColumns; ++column)
					{
						const int number = numbers[(size_t)(row * act.mColumns + column)];
						data[(size_t)column] = (uint8_t)((number < 256) ? number : std::prev(numberAt[(size_t)(number - 256)].upper_bound(column))->second);
					}
					add16(act.mLayout, addRow(data));
					int backgroundRow = 0;
					if (row < backgroundHeight)
					{
						const uint32_t address = zone.mLayout + (uint32_t)(zone.mRom.get16(zone.mLayout + 10 + (uint32_t)row * 4) - 0x8000);
						Data background((size_t)backgroundWidth);
						for (int x = 0; x < backgroundWidth; ++x)
							background[(size_t)x] = isPainted ? 0 : zone.mRom.get8(address + (uint32_t)x);
						backgroundRow = addRow(background);
					}
					add16(act.mLayout, backgroundRow);
				}
				for (const Data& data : rows)
					act.mLayout.insert(act.mLayout.end(), data.begin(), data.end());
				return act.mLayout.size() <= 0x1000;
			}

			// The snow zone: IceCap's land, but with own patterns, blocks and colors. And the one made of music, with Marble Garden's
			bool paintSnow(Act& act, const Theme& theme, const Zone& zone, const uint8_t* rom, size_t romSize, uint32_t seed)
			{
				const uint32_t NUM_BLOCKS = 0x300;
				const uint32_t shapes = zone.mCollision;			// Both ways through a loop, one after the other. Two bytes each, but only one of them counts
				const uint32_t otherShapes = shapes + NUM_BLOCKS * 2;
				std::vector<uint8_t> pairs(0x800, 0);
				for (uint32_t k = 0; k < NUM_BLOCKS; ++k)
				{
					pairs[k * 2] = zone.mRom.get8(shapes + k * 2);
					pairs[k * 2 + 1] = zone.mRom.get8(otherShapes + k * 2);
				}
				// Not where the game keeps changing the patterns, for the background it had
				std::vector<bool> usedPatterns(0x800, false);
				if (isTune(theme) || isCastle(theme))
				{
					std::fill(usedPatterns.begin() + 0x222, usedPatterns.begin() + 0x253, true);
					std::fill(usedPatterns.begin() + tunezone::FIRST_DRUM_PATTERN, usedPatterns.begin() + tunezone::FIRST_DRUM_PATTERN + tunezone::NUM_DRUM_PATTERNS, true);
				}
				else
				{
					std::fill(usedPatterns.begin() + 0x10e, usedPatterns.begin() + 0x132, true);
				}
				snowzone::Source source;
				source.mSolid = zone.mSolid.data();
				source.mShapes = pairs.data();
				source.mUsedPatterns = &usedPatterns;
				if (!snowzone::paintLand(act, source, act.mSnow))
					return false;
				snowzone::addDecors(act, seed, act.mSnow);
				if (!isTune(theme) && !isCastle(theme))
					snowzone::seatObjects(act);
				if (isTune(theme) || isCastle(theme))
				{
					// The platforms are made of the zone's patterns: now they're drums, or barrels. And no ruins
					const std::vector<uint8_t> drum = isCastle(theme) ? castlezone::paintBarrelPatterns(act.mSnow == Act::Snow::TOWER) : tunezone::paintDrumPatterns(act.mSnow == Act::Snow::BOX);
					act.mTiles.insert(act.mTiles.end(), drum.begin(), drum.end());
					for (int k = 0; k < tunezone::NUM_DRUM_PATTERNS; ++k)
						act.mTileNumbers.push_back((uint16_t)(tunezone::FIRST_DRUM_PATTERN + k));
					act.mObjects.erase(std::remove_if(act.mObjects.begin(), act.mObjects.end(), [](const Object& object)  { return object.mType == 0x2f; }), act.mObjects.end());
				}
				act.mRomPatches.clear();
				for (int way = 0; way < 2; ++way)
				{
					RomPatch patch;
					patch.mAddress = act.mShapeTables[way] = (way == 0) ? shapes : otherShapes;
					patch.mData.assign(rom + patch.mAddress, rom + patch.mAddress + NUM_BLOCKS * 2 - 1);
					for (size_t k = 0; k < act.mBlockNumbers.size(); ++k)
						patch.mData[(size_t)act.mBlockNumbers[k] * 2] = (uint8_t)((way == 0) ? (act.mBlockShapes[k] >> 8) : act.mBlockShapes[k]);
					act.mRomPatches.push_back(patch);
				}
				// The zone's colors are 48 in a row, from the second row on
				const uint32_t palette = zone.mRom.get32(0x0a872c + (zone.mRom.get32(0x91f0c + (uint32_t)(theme.mZone * 16 + theme.mAct * 8) * 3 + 8) >> 24) * 8);
				if (palette + 0x60 > romSize)
					return false;
				RomPatch patch;
				patch.mAddress = palette + 0x20;
				for (int row = 0; row < 2; ++row)
				{
					for (int k = 0; k < 16; ++k)
						add16(patch.mData, snowzone::getColors(act.mSnow, row == 1)[k]);
				}
				act.mRomPatches.push_back(patch);
				return true;
			}

			// Carnival Night: the tents don't just stop at a wall that goes on down there, they end with a post and a strip of lights.
			// And the signs in front of the walls are either there or not
			void mendCarnival(Act& act, const Theme& theme, const Zone& zone)
			{
				const int width = act.mColumns * BLOCKS, height = NUM_ROWS * BLOCKS;
				const auto cell = [&](int x, int y) -> uint16_t&  { return act.mBlocks[(size_t)(y * width + x)]; };
				std::vector<int> pieces;
				for (const uint8_t piece : theme.mFill)
					pieces.push_back(piece);
				for (const uint8_t piece : theme.mStyle.mAccents)
					pieces.push_back(piece);
				static const int POST = 0xac;
				for (int side = 0; side < 2; ++side)			// The land is on the left of the wall, or on the right
				{
					const int wall = (side == 0) ? theme.mLeftWall : theme.mRightWall;
					const int edge = (side == 0) ? (BLOCKS - theme.mLeftWidth) : (theme.mRightWidth - 1);
					const int step = (side == 0) ? -1 : 1;
					for (int y = 0; y < height; ++y)
					{
						for (int x = BLOCKS; x < width - BLOCKS; ++x)
						{
							bool isWall = false;
							for (int row = 0; row < BLOCKS && !isWall; ++row)
								isWall = ((zone.getBlock(wall, edge, row) ^ cell(x, y)) & 0xfff) == 0;
							if (!isWall)
								continue;
							int phase = -1;
							for (size_t k = 0; k < pieces.size() && phase < 0; ++k)
							{
								for (int row = 0; row < BLOCKS && phase < 0; ++row)
								{
									bool isSame = true;
									for (int i = 1; i <= BLOCKS / 2 && isSame; ++i)
									{
										const uint16_t block = zone.getBlock(pieces[k], (side == 0) ? (BLOCKS / 2 - i) : (BLOCKS / 2 - 1 + i), row);
										isSame = (block & 0x3ff) != 0 && ((block ^ cell(x + i * step, y)) & 0xfff) == 0;
									}
									phase = isSame ? row : -1;
								}
							}
							for (int i = 1; i <= BLOCKS / 2 && phase >= 0; ++i)
							{
								uint16_t& block = cell(x + i * step, y);
								block = (uint16_t)((block & 0xf000) | ((zone.getBlock(POST, BLOCKS - i, phase) & 0xfff) ^ ((side == 0) ? 0 : 0x400)));
							}
						}
					}
				}
				uint16_t sign[4];
				for (int k = 0; k < 4; ++k)
					sign[k] = zone.getBlock(theme.mLeftWall, 1 + (k & 1), 1 + k / 2) & 0xfff;
				for (int y = 1; y < height - 1; ++y)
				{
					for (int x = 1; x < width - 1; ++x)
					{
						for (int part = 0; part < 4; ++part)
						{
							if ((cell(x, y) & 0xfff) != sign[part])
								continue;
							const int left = x - (part & 1), top = y - part / 2;
							bool isWhole = true, hasRoom = true;
							for (int k = 0; k < 4; ++k)
							{
								const uint16_t block = cell(left + (k & 1), top + k / 2);
								isWhole = isWhole && (block & 0xfff) == sign[k];
								hasRoom = hasRoom && ((block & 0xfff) == sign[k] || (block & 0x3ff) == 0);
							}
							const uint16_t flags = cell(x, y) & 0xf000;
							for (int k = 0; k < 4 && !isWhole; ++k)
							{
								uint16_t& block = cell(left + (k & 1), top + k / 2);
								if (hasRoom)
									block = flags | sign[k];
								else if ((block & 0xfff) == sign[k])
									block = 0;
							}
							break;
						}
					}
				}
			}

			// Sandopolis: there's always something standing on some of the bricks, a pillar or a wall. Without it, they'd be cut off at the top: sand goes over them
			void coverBricks(Act& act, const Theme& theme, const Zone& zone)
			{
				if (theme.mZone != 8)
					return;
				std::vector<bool> isBrick(0x400, false), isNew(0x400, false);
				for (const int number : { 0x04, 0x07, 0x09, 0x0c, 0x10, 0x11, 0x12, 0x13, 0x14, 0x18, 0x23, 0x24, 0x25, 0x29, 0x2a, 0x2e, 0x2f, 0x31, 0x32 })
					isBrick[(size_t)number] = true;
				for (const uint16_t number : act.mBlockNumbers)
					isNew[(size_t)(number & 0x3ff)] = true;
				const auto isFull = [&](uint16_t block)
				{
					for (int x = 0; x < BLOCK; ++x)
					{
						if (zone.mSolid[(size_t)((block & 0x3ff) * BLOCK + x)] != 16)
							return false;
					}
					return (block & 0xf000) != 0;
				};
				if (!isFull(0x1001) || !isFull(0x1002) || !isFull(0x1003))
					return;
				const int width = act.mColumns * BLOCKS;
				const int height = NUM_ROWS * BLOCKS;
				for (int x = 0; x < width; ++x)
				{
					for (int y = height - 2; y > 0; --y)
					{
						uint16_t& block = act.mBlocks[(size_t)(y * width + x)];
						uint16_t& lower = act.mBlocks[(size_t)((y + 1) * width + x)];
						const uint16_t above = act.mBlocks[(size_t)((y - 1) * width + x)];
						const bool isOpen = ((above & 0x3ff) == 0 || ((above & 0xf000) == 0 && isNew[(size_t)(above & 0x3ff)]));
						if (!isOpen || !isBrick[(size_t)(block & 0x3ff)] || !isFull(block))
							continue;
						block = (uint16_t)((block & 0xf000) | (1 + (x & 1)));
						if (isFull(lower))
							lower = (uint16_t)((lower & 0xf000) | (3 + (x & 1)));
					}
				}
			}

			// Some walls begin a block further in than their piece does, and a platform that ends right there looked as if it had been forgotten to go on
			void closeGaps(Act& act, const Theme& theme, const Zone& zone, const Kit& kit)
			{
				if (theme.mPlatforms.empty())
					return;
				const int width = act.mColumns * BLOCKS, height = NUM_ROWS * BLOCKS;
				const auto cell = [&](int x, int y) -> uint16_t&  { return act.mBlocks[(size_t)(y * width + x)]; };
				const auto isWall = [&](int x, int y)  { return (cell(x, y) & 0xa000) != 0; };
				int middles[2] = { -1, -1 };		// The left and the right half of what's between the ends
				for (const Platform& platform : theme.mPlatforms)
				{
					if (platform.mPiece != kit.mLeftEnd && platform.mPiece != kit.mRightEnd && middles[0] < 0)
						middles[0] = middles[1] = platform.mPiece;
				}
				if (middles[0] < 0 && !kit.mAreHalves && kit.mLeftEnd != kit.mRightEnd)
				{
					middles[0] = kit.mRightEnd;
					middles[1] = kit.mLeftEnd;
				}
				if (middles[0] < 0)
					return;
				for (int y = 4; y < height - 8; ++y)
				{
					for (int x = BLOCKS; x < width - BLOCKS; ++x)
					{
						const uint16_t end = cell(x, y);
						if ((end & 0xf000) == 0 || (end & 0xa000) != 0)
							continue;
						const int step = ((x % BLOCKS) == BLOCKS - 1) ? 1 : ((x % BLOCKS) == 0) ? -1 : 0;
						if (step == 0 || cell(x + step, y) != 0 || !isWall(x + step * 2, y) || !isWall(x + step * 2, y - 1) || (cell(x - step * 3, y) & 0xf000) != (end & 0xf000))
							continue;
						// Its end becomes a middle part, and that goes on for one more block
						for (int k = -3; k <= 1; ++k)
						{
							const int at = x + step * k, column = (at + BLOCKS) % BLOCKS;
							const int piece = middles[(column < BLOCKS / 2) ? 0 : 1];
							int top = 0;
							while (top < BLOCKS && !zone.isGround(zone.getBlock(piece, column, top)))
								++top;
							if (top >= BLOCKS)
								continue;
							if (k <= 0)
							{
								for (int side = -1; side <= 1; side += 2)
								{
									for (int row = (side < 0) ? 0 : 1; row < 4 && cell(at, y + side * row) != 0 && (cell(at, y + side * row) & 0xa000) == 0; ++row)
										cell(at, y + side * row) = 0;
								}
							}
							for (int row = std::max(top - 4, 0); row < BLOCKS; ++row)
							{
								const uint16_t block = zone.getBlock(piece, column, row);
								uint16_t& target = cell(at, y + row - top);
								if ((block & 0x3ff) != 0 && target == 0)
									target = (uint16_t)((block & 0x0fff) | ((row == top) ? 0x5000 : 0));
							}
						}
					}
				}
			}

			// For the same reason, there was a slit where two islands meet, just as wide as a block and closed at the top
			void closeSlits(Act& act, const Theme& theme, const Zone& zone, int grid)
			{
				if (theme.mFill.empty())
					return;
				const int width = act.mColumns * BLOCKS, height = NUM_ROWS * BLOCKS;
				const auto cell = [&](int x, int y) -> uint16_t&  { return act.mBlocks[(size_t)(y * width + x)]; };
				const auto isSolid = [&](int x, int y)  { return (cell(x, y) & 0xa000) != 0; };
				const auto isOpen = [&](int x, int y)  { return (cell(x, y) & ((act.mSnow != Act::Snow::NONE) ? 0xf000 : 0xffff)) == 0; };		// Not with pictures of its own, then only what's solid counts
				for (int x = 1; x < width - 1; ++x)
				{
					for (int y = 1; y < height; ++y)
					{
						if (!isOpen(x, y) || !isSolid(x, y - 1) || !isSolid(x - 1, y) || !isSolid(x + 1, y))
							continue;
						int end = y;
						while (end < height && isOpen(x, end) && isSolid(x - 1, end) && isSolid(x + 1, end))
							++end;
						for (int row = y; row < end && end - y >= 2; ++row)
							cell(x, row) = (uint16_t)((zone.getBlock(theme.mFill.front(), x % BLOCKS, (row - grid) & (BLOCKS - 1)) & 0x0fff) | 0xf000);
						y = end;
					}
				}
			}

			void finishAct(Act& act, const Builder& builder)
			{
				act.mColumns = (int)builder.mColumns.size();
				act.mBlocks.resize((size_t)(act.mColumns * BLOCKS * NUM_ROWS * BLOCKS));
				for (int column = 0; column < act.mColumns; ++column)
				{
					for (int y = 0; y < NUM_ROWS * BLOCKS; ++y)
					{
						for (int x = 0; x < BLOCKS; ++x)
							act.mBlocks[(size_t)(y * act.mColumns * BLOCKS + column * BLOCKS + x)] = builder.mColumns[(size_t)column][(size_t)(x + y * BLOCKS)];
					}
				}
				if (act.mZone == 3)
					mendCarnival(act, builder.mTheme, builder.mZone);
				coverBricks(act, builder.mTheme, builder.mZone);
				closeGaps(act, builder.mTheme, builder.mZone, builder.mKit);
				closeSides(act, builder.mTheme, builder.mZone);
				closeSlits(act, builder.mTheme, builder.mZone, builder.mGrid);
			}

			// Who can come along from the other zones. The same numbers as in N3DSBadniks, only those that don't need water or rails
			void chooseMood(Act& act, uint32_t seed)
			{
				struct Traveler
				{
					uint8_t mBadnik;
					uint8_t mZone;
				};
				static const Traveler TRAVELERS[] =
				{
					{ 0, 0 }, { 1, 0 }, { 2, 0 }, { 5, 1 }, { 11, 2 }, { 12, 2 }, { 13, 3 }, { 15, 3 }, { 16, 4 }, { 17, 4 }, { 18, 5 }, { 19, 5 }, { 21, 6 }, { 22, 6 }, { 24, 6 },
					{ 25, 7 }, { 26, 7 }, { 27, 7 }, { 28, 7 }, { 30, 8 }, { 34, 9 }, { 37, 11 },
					{ 3, 0 }, { 4, 1 }, { 8, 1 }, { 10, 2 }, { 14, 3 }, { 20, 6 }, { 29, 7 }, { 31, 8 }, { 32, 8 }, { 33, 9 }, { 35, 9 }, { 38, 11 }
				};
				static const int NUM_TRAVELERS = (int)(sizeof(TRAVELERS) / sizeof(TRAVELERS[0]));
				Random random(seed ^ 0x6d6f6f64u);
				for (int k = 0; k < Act::NUM_GUEST_KINDS; )
				{
					const Traveler& traveler = TRAVELERS[random.get(NUM_TRAVELERS)];
					bool isNew = (traveler.mZone != act.mZone);
					for (int i = 0; i < k; ++i)
						isNew = isNew && (act.mGuestKinds[i] != traveler.mBadnik);
					if (isNew)
						act.mGuestKinds[k++] = traveler.mBadnik;
				}
				// And five kinds of things from other zones
				static const uint8_t HOMES[NUM_FOREIGN_KINDS] = { 7, 7, 3, 3, 2, 4, 4, 0, 9, 4, 11, 2, 5, 9, 1 };
				for (int k = 0; k < Act::NUM_VISITOR_KINDS; )
				{
					const VisitorKind kind = (VisitorKind)random.get(NUM_FOREIGN_KINDS);
					bool isNew = (HOMES[(int)kind] != act.mZone && kind != VisitorKind::ARROWS);
					for (int i = 0; i < k; ++i)
						isNew = isNew && (act.mVisitorKinds[i] != kind);
					if (isNew)
						act.mVisitorKinds[k++] = kind;
				}
				// Three out of four times it doesn't have the zone's own colors, and then it's easy to see
				if (random.chance(75))
					act.mHue = random.between(3, 33) * 10;
				if (act.mZone == 5 && act.mHue >= 130 && act.mHue <= 250)
					act.mHue += (act.mHue < 200) ? -100 : 70;		// Not those: from olive to rust, ice would be sand
				static const uint8_t SONGS[] =
				{
					0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
					0x20, 0x21, 0x22, 0x23, 0x24		// Those of the Competition mode
				};
				const int NUM_LOOSE = NUM_LOOSE_SONGS;
				const int song = random.get((int)sizeof(SONGS) + NUM_LOOSE * 2 + 2);		// Those that can only be heard here come up more often, celi's most of all
				if (song < (int)sizeof(SONGS))
				{
					act.mMusic = SONGS[song];
				}
				else
				{
					act.mMusic = SNOW_MUSIC;
					act.mOwnSong = (int8_t)(FIRST_LOOSE_SONG + std::min((song - (int)sizeof(SONGS)) / 2, NUM_LOOSE - 1));
				}
				if (random.chance(55))
					act.mWeather = (Weather)random.between(1, (int)Weather::BUBBLES);
				if (act.mZone != 9 && random.chance(60))		// In Lava Reef, there's rock behind everything anyway
				{
					static const uint8_t BACKDROP_HOMES[(int)Backdrop::_NUM] = { 0xff, 0, 1, 2, 3, 4, 5, 6, 7, 8 };
					const int backdrop = random.between(1, (int)Backdrop::_NUM - 1);
					if (BACKDROP_HOMES[backdrop] != act.mZone)
						act.mBackdrop = (Backdrop)backdrop;
				}
			}

			Act tryBuild(const Theme& theme, uint32_t seed, uint32_t blueprint, const Zone& zone, const Weaver& weaver, int newColumns, int& length, bool hasArena, bool isDuel = false, bool hasChasms = false)
			{
				Act act;
				act.mIsDuel = isDuel;
				act.mZone = theme.mZone;
				act.mAct = theme.mAct;
				chooseMood(act, seed);
				if (isPark(theme))
				{
					act.mMusic = BALLOON_PARK;
					act.mOwnSong = -1;
					act.mWeather = Weather::CONFETTI;
					act.mBackdrop = Backdrop::OWN;
					act.mHue = ((seed & 1) == 0) ? 0 : act.mHue;
				}
				if (isSnow(theme))
				{
					act.mSnow = hasArena ? Act::Snow::CAVE : Act::Snow::FOREST;
					act.mMusic = SNOW_MUSIC;
					act.mWeather = hasArena ? Weather::STARDUST : Weather::SNOW;
					act.mBackdrop = Backdrop::OWN;
					act.mHue = 0;
				}
				if (isTune(theme))
				{
					act.mSnow = hasArena ? Act::Snow::BOX : Act::Snow::GARDEN;
					act.mMusic = SNOW_MUSIC;
					act.mWeather = hasArena ? Weather::STARDUST : Weather::PETALS;
					act.mBackdrop = Backdrop::OWN;
					act.mHue = 0;
				}
				if (isCastle(theme))
				{
					act.mSnow = hasArena ? Act::Snow::TOWER : Act::Snow::COURTYARD;
					act.mMusic = SNOW_MUSIC;
					act.mWeather = hasArena ? Weather::STARDUST : Weather::EMBERS;
					act.mBackdrop = Backdrop::OWN;
					act.mHue = 0;
				}
				// Things that are only there. They leave some room for those from other zones
				static const VisitorKind LOCALS[4][3] = { { VisitorKind::NOTES, VisitorKind::KEYS, VisitorKind::STAFF }, { VisitorKind::SAPLING, VisitorKind::PILE, VisitorKind::SAPLING },
														  { VisitorKind::CUSHION, VisitorKind::AXE, VisitorKind::CHEST }, { VisitorKind::STRIKER, VisitorKind::STRIKER, VisitorKind::STRIKER } };
				const int locals = getLocals(theme);
				for (int k = 0; k < 3 && locals >= 0; ++k)
					act.mVisitorKinds[k] = LOCALS[locals][k];
				if (locals == 0 && ((blueprint >> 3) & 1) != 0)
					act.mVisitorKinds[0] = VisitorKind::CYMBAL;
				if (act.mSnow != Act::Snow::NONE)
					act.mOwnSong = (int8_t)(isCastle(theme) ? (CASTLE_SONG + (hasArena ? 1 : 0)) : ((int)act.mSnow - 1));
				act.mBottom = std::min((theme.mLowestRow + 2) * PIECE, NUM_ROWS * PIECE);
				Builder builder(act, theme, zone, seed);
				Builder::Loom loom;
				loom.mColumnsLeft = newColumns;
				builder.mWeaver = &weaver;
				builder.mLoom = &loom;
				builder.mCharacter = &getCharacters()[blueprint % getCharacters().size()];
				Random& random = builder.mRandom;
				if (!isDuel)
				{
					Random grids(blueprint ^ 0x67726964u);
					if (theme.mZone == 5)			// Its ice only fits to itself like that
						builder.mGrids.push_back(4);
					while (builder.mGrids.size() < 3 && theme.mZone != 5)
					{
						const int grid = grids.between(1, BLOCKS - 1);
						if (std::find(builder.mGrids.begin(), builder.mGrids.end(), grid) == builder.mGrids.end())
							builder.mGrids.push_back(grid);
					}
				}

				// The start, the star posts and the goal are at the height of the middle route, where all of them meet. In between, it goes down
				// to the bottom one, with the other two over it
				const int ground = theme.mLowestRow * PIECE;
				const Flat& first = random.pick(theme.mFlats);
				const int NUM_PARTS = isDuel ? 0 : 3;
				const int LEVELS[3] = { ground, ground - 4 * PIECE + 64, ground - 6 * PIECE + 32 };		// Down there, at the height of the middle route, and even higher
				if (!isDuel)
				{
					act.mParts = chooseParts(act.mStartLevel, NUM_PARTS, isPark(theme), random);
					// More land up there, or more air
					const Character& character = *builder.mCharacter;
					Style& style = builder.mStyle;
					style.mShortest = character.mIslandShortest;
					style.mLongest = character.mIslandLongest;
					style.mNear = character.mNear;
					style.mFar = character.mFar;
					style.mLongest = std::max(style.mLongest, style.mShortest + 1);
				}
				builder.mHighest = ground - ((act.mStartLevel == 2) ? 7 : 5) * PIECE;
				builder.mY = ((act.mStartLevel == 0) ? (ground - PIECE) : (act.mStartLevel == 2) ? (ground - 6 * PIECE) : (ground - 4 * PIECE)) + first.mHeight;
				builder.flat(4);
				act.mStartX = 200;
				act.mStartY = builder.ground(200);
				builder.ringLine(360, 3);

				// The way into the park, and what there is to see between its three parts, where nothing is over the ground
				std::vector<Attraction::Kind> attractions = { Attraction::Kind::STATUE, Attraction::Kind::WHEEL, Attraction::Kind::PARADE };
				if (isPark(theme))
				{
					builder.flat(3, true);
					builder.attraction(Attraction::Kind::GATE, 620);
					Random order(seed ^ 0x7061726bu);
					for (int k = 2; k > 0; --k)
						std::swap(attractions[(size_t)k], attractions[(size_t)order.get(k + 1)]);
				}

				const std::vector<Room> rooms = chooseRooms(theme, *builder.mCharacter, random);
				const auto isWayDown = [](Room room)  { return room == Room::LEAP || room == Room::STEPS_DOWN || room == Room::CANYON || room == Room::CROSSING; };
				if (isDuel)
				{
					// Some rings and a shield, and then it's only the two of them
					act.mWeather = Weather::STARDUST;
					act.mHue = 0;
					act.mBackdrop = Backdrop::CLOUDS;
					builder.flat(5);
					builder.ringLine(560, 5);
					builder.ringLine(740, 5);
					static const uint8_t SHIELDS[3] = { 5, 6, 7 };
					builder.monitor(920, builder.ground(920), 3);
					builder.monitor(980, builder.ground(980), SHIELDS[random.get(3)]);
				}
				size_t next = 0;
				int pitsLeft = random.between(2, 4);
				int chasmsLeft = hasChasms ? 2 : 0;
				int slidesLeft = random.chance(theme.mStyle.mSlide) ? 2 : 1;
				int trapPart = random.chance(75) ? random.get(NUM_PARTS) : -1;
				Room lastRoom = Room::_NUM;
				std::vector<int> partStarts;

				// So many pieces of rooms, around that height
				const auto addRooms = [&](int columns, int height)
				{
					const int most = std::max(3, columns * length / 100);
					const int enough = (int)partStarts.size() * (12 + 35 * std::min(length, 92) / 92);
					if ((int)builder.mColumns.size() > enough + 24)
						return;			// Not even one: it would only get too long, and all of the work would be for nothing
					const int from = (int)builder.mColumns.size();
					for (int tries = 0; tries < 24 && (int)builder.mColumns.size() - from < most; ++tries)
					{
						if ((int)builder.mColumns.size() > enough && (int)builder.mColumns.size() > from)
							break;			// Long enough by now
						const Room room = rooms[next++ % rooms.size()];
						if (room == lastRoom)
							continue;
						if ((isWayDown(room) || room == Room::PILLARS || room == Room::BRIDGE || room == Room::CASCADE || room == Room::NOOK) && builder.mY > builder.getLowest() - 100)
							continue;
						if (random.chance(50) ? builder.addWoven(3, 7) : (random.chance(std::min(20, (int)getStretches(theme).size() * 2)) && builder.addStretch(8)))
							builder.rest(1);
						act.mRooms.push_back(room);
						lastRoom = room;
						builder.build(room);
						builder.rest(1);
						if (chasmsLeft > 0 && builder.mY < builder.getLowest() - 200 && random.chance(60) && builder.addPit(Pit::Shape::CHASM, 3))
						{
							--chasmsLeft;
							builder.rest(3);			// Whoever comes flying off the zipline needs some room
						}
						else if (pitsLeft > 0 && random.chance(40) && builder.addPit((Pit::Shape)random.get((int)Pit::Shape::_NUM)))
						{
							--pitsLeft;
							if (random.chance(35))
								builder.addPit(random.chance(50) ? Pit::Shape::STEPS : Pit::Shape::GAP, 0);		// And another one, with just a bit of land in between
							builder.rest(1);
						}
						// Not too far away from where it's supposed to be
						if (height >= 0 && builder.mY > height + 200)
							builder.goUp(builder.mY - height);
						else if (height >= 0 && builder.mY < height - 200)
							builder.dropDown(height - builder.mY);
						if (std::abs(builder.mY - height) > 0)
							builder.rest(1);
					}
				};
				const auto goDown = [&](int height)
				{
					for (int tries = 0; tries < 5 && builder.mY < height - 80; ++tries)
					{
						const int before = builder.mY;
						if (tries == 0 && theme.mZone == 9 && height - builder.mY >= 3 * PIECE && random.chance(75) && builder.addTube(std::min((height - builder.mY) / PIECE, 6), false))
							act.mRooms.push_back(Room::HAZARDS);
						else if (tries == 0 && height - builder.mY >= 340 && random.chance(60))		// All at once: a path goes straight on from up there, see "addRoad"
						{
							builder.dropDown(std::min(height - builder.mY, random.between(20, 28) * BLOCK));
						}
						else if (theme.mZone == 8 && random.chance(65) && builder.addSandSlide(8))
						{
							act.mRooms.push_back(Room::SAND_SLIDE);
						}
						else if (slidesLeft > 0 && random.chance(theme.mStyle.mSlide))
						{
							--slidesLeft;
							const int x = builder.getX();
							for (int k = 0; k < 14 && builder.mY < height - 40; ++k)
							{
								if (!builder.addSlope(1))
									break;
							}
							for (int k = x + 60; k < builder.getX() - 130; k += random.between(200, 320))
							{
								if (random.chance(75))
									builder.ringLine(k, 5);
								else
									builder.badnik(k);
							}
							act.mRooms.push_back(Room::SLIDE);
						}
						else
						{
							static const Room WAYS[4] = { Room::LEAP, Room::STEPS_DOWN, Room::CASCADE, Room::STEPS_DOWN };
							const int way = random.get(5);
							if (way < 4)
							{
								act.mRooms.push_back(WAYS[way]);
								builder.build(WAYS[way]);
							}
							else
								builder.dropDown(random.between(8, 14) * 32);
						}
						builder.land(1);
						if (tries >= 3 || builder.mY <= before)
							break;
					}
					if (builder.mY < height - 80)
						builder.dropDown(height + 32 - builder.mY);
					builder.rest(1);
				};
				const auto goUp = [&](int height)
				{
					for (int tries = 0; tries < 6 && builder.mY > height + 40; ++tries)
					{
						const int before = builder.mY;
						const int way = random.get(10);
						const int distance = builder.mY - height;
						if (tries == 0 && distance >= 3 * PIECE && random.chance(60) && builder.addTube(std::min(distance / PIECE, 6), true))
							act.mRooms.push_back(Room::HAZARDS);
						else if (way < 5 && builder.goUpRamp(std::min(distance, MOST_RAMP)))
						{
							act.mRooms.push_back(Room::RAMP);
						}
						else if (way >= 8 && distance > 160)
						{
							act.mRooms.push_back(Room::STEPS_UP);
							builder.build(Room::STEPS_UP);
						}
						else
							builder.goUp(std::min(distance, (distance > 640) ? 400 : 496));
						builder.land(1);
						if (builder.mY >= before && tries >= 3)
							break;
					}
				};
				// The game doesn't know positions of 32768 or more. The next one is going to be shorter then
				const auto isTooLong = [&](int more)
				{
					const int over = (int)builder.mColumns.size() + more - 224;
					if (over > 0)
						length = std::max(length - std::max(15, over), 15);
					return (over > 0);
				};
				const int LEAST_AFTER = (hasArena ? 7 : 0) + 5;		// Coming after the last part in any case
				for (int part = 0; part < NUM_PARTS; ++part)
				{
					partStarts.push_back((int)builder.mColumns.size());
					if (part == trapPart)
					{
						builder.addTrap();
						builder.flat(1);
					}
					if (theme.mZone == 9 && part > 0 && random.chance(70))
					{
						const int rows = random.between(3, 5);
						if (builder.addTube(rows, false) || builder.addTube(rows, true) || builder.addTube(3, false) || builder.addTube(3, true))
							builder.rest(1);
					}
					const int from = (int)builder.mColumns.size();
					const int deep = ground - theme.mStyle.mRelief * PIECE;
					const int middle = LEVELS[1], high = LEVELS[2];
					const bool isLastPart = (part + 1 == NUM_PARTS);
					switch (act.mParts[(size_t)part])
					{
						case Part::VALLEY:
							goDown(ground);
							builder.mHighest = deep;
							addRooms(random.between(8, 14), -1);
							builder.mHighest = ground - 5 * PIECE;
							goUp(middle);
							break;
						case Part::TWINS:
							for (int k = 0; k < 2; ++k)
							{
								goDown(ground - ((k == 0) ? 0 : PIECE));
								builder.mHighest = deep;
								addRooms(random.between(5, 8), -1);
								builder.mHighest = ground - 5 * PIECE;
								goUp(middle);
								builder.flat(k == 0 ? 2 : 1);
							}
							break;
						case Part::RIDGE:
						{
							// Stays up there
							const int height = (builder.mY < middle - 128) ? high : middle;
							builder.mHighest = height - 2 * PIECE;
							addRooms(random.between(9, 14), height);
							break;
						}
						case Part::MOUNTAIN:
						{
							// Up to the top and down again
							const bool isFromBelow = (builder.mY > middle + 128);
							builder.mHighest = high - PIECE;
							goUp(isFromBelow ? middle : high);
							addRooms(random.between(4, 7), isFromBelow ? middle : high);
							if (isFromBelow)
							{
								goUp(high);
								if (random.chance(50))
									addRooms(4, high);
								goDown(middle);
							}
							else
							{
								goDown(random.chance(50) ? (middle + PIECE) : ground);
								if (builder.mY < ground - 200)
								{
									addRooms(4, -1);
									goDown(ground);
								}
								addRooms(6, -1);
							}
							break;
						}
						case Part::DESCENT:
						{
							// One floor after the other
							builder.mHighest = builder.mY - 2 * PIECE;
							const int start = builder.mY;
							for (int k = 1; k <= 3; ++k)
							{
								const int height = start + (ground - start) * k / 3;
								goDown(height);
								addRooms((k == 3) ? random.between(4, 7) : random.between(2, 3), height);
							}
							break;
						}
						case Part::CLIMB:
						{
							const int goal = random.chance(50) ? high : middle;
							builder.mHighest = goal - PIECE;
							const int start = builder.mY;
							addRooms(random.between(4, 7), ground);
							const int floors = (goal == high) ? 3 : 2;
							for (int k = 1; k <= floors; ++k)
							{
								const int height = start + (goal - start) * k / floors;
								goUp(height);
								addRooms(random.between(3, 5), height);
							}
							break;
						}
						default:
							// All the way down there
							builder.mHighest = deep;
							addRooms(random.between(10, 15), -1);
							break;
					}
					builder.mHighest = std::min(builder.mY - PIECE, ground - 5 * PIECE);
					const int to = (int)builder.mColumns.size() + 1;
					builder.flat(3);
					if (!isLastPart)
					{
						const int x = builder.getX() - 200;
						builder.addObject(x, builder.ground(x) - 24, STAR_POST, (uint8_t)(part + 2));		// The start counts as the first one
						builder.monitor(x + 60, builder.ground(x + 60), 3);
					}
					if (isPark(theme))
					{
						builder.flat(5, true);
						builder.attraction(attractions[(size_t)part], builder.getX() - 320);
					}
					if (isTooLong(LEAST_AFTER))
						return Act();
					builder.addLayer(0, from, to);
				}
				if (!isDuel)
				{
					// The top route is there nearly all the way: sometimes there's nothing but sky
					const int end = (int)builder.mColumns.size() - 2;
					const int open = random.chance(45) ? random.get((int)partStarts.size()) : -1;
					for (int k = 0; k < (int)partStarts.size(); )
					{
						if (k == open)
						{
							++k;
							continue;
						}
						const int from = std::max(6, partStarts[(size_t)k]);
						while (k < (int)partStarts.size() && k != open)
							++k;
						builder.addLayer(1, from, (k < (int)partStarts.size()) ? (partStarts[(size_t)k] - 1) : end);
					}
					if (theme.mZone == 8)
						builder.addSandfalls();
					for (int k = random.between(1, 2); k > 0; --k)
						builder.addTreasure();
					builder.fill(-1, 560, builder.getX() - 380);
					builder.fill(0, 560, builder.getX() - 380);
					builder.fill(1, 560, builder.getX() - 380);
				}
				if (hasArena)
				{
					// Even ground with nothing on it, and a star post in front of it: nobody wants to come all the way again
					builder.flat(2, true);
					const int x = builder.getX() - 150;
					builder.addObject(x, builder.ground(x) - 24, STAR_POST, (uint8_t)(NUM_PARTS + 1));
					if (isDuel)
						builder.ringLine(x + 28, 3);		// For each new try
					act.mArenaFrom = builder.getX();
					builder.flat(5, true);
					act.mArenaTo = builder.getX();
					builder.keepOpen(act.mArenaFrom, act.mArenaTo, builder.mY - 300, builder.mY - 4);
				}
				builder.flat(5);
				act.mGateX = builder.getX() - 420;
				act.mGateY = builder.ground(act.mGateX);
				for (int layer = 0; layer < 2; ++layer)
				{
					act.mSurface[layer].resize(act.mGround.size(), -1);
					act.mUnderside[layer].resize(act.mGround.size(), -1);
				}
				if (!isDuel)
				{
					builder.addCeiling(3, (int)builder.mColumns.size() - (hasArena ? 15 : 10));
					builder.addTraps(3, (int)builder.mColumns.size() - (hasArena ? 15 : 10));
				}
				act.mColumns = (int)builder.mColumns.size();
				if (isTooLong(0))
					return Act();
				if (!isPlayable(act))
					return Act();
				builder.mend();
				builder.paintPillars();
				builder.paintPoles();
				int caves = 900 + random.get(1500);
				for (int k = 0; k < 3 && !isDuel; ++k)
				{
					if (!builder.addCave(caves))
						break;
				}
				builder.settleMonitors();
				builder.removeTraps();
				if (isTune(theme))
					builder.addSnails();
				if (!isDuel)
				{
					builder.removeSomeMonitors(act.getWidth() / 2200);
					builder.makePostsSafe();
				}
				finishAct(act, builder);
				hangWallpaper(act, theme, zone);
				clearLeftovers(act);
				moveBehind(act, zone);
				builder.settleFeet();
				if (!isDuel)
				{
					builder.clearSlopes();
					builder.placeMonitors();
				}

				// None of the rings inside of something
				const auto isInGround = [&](const Ring& ring)
				{
					for (const Object& object : act.mObjects)		// Or in a monitor
					{
						if (object.mType == MONITOR && std::abs(object.mX - ring.mX) < 24 && std::abs(object.mY - ring.mY) < 24)
							return true;
					}
					for (const Secret& secret : act.mSecrets)
					{
						if (secret.mIsCave && ring.mX > secret.mFromX && ring.mX < secret.mToX && ring.mY > secret.mFromY && ring.mY < secret.mToY)
							return false;
					}
					for (int k = 0; k < 4; ++k)
					{
						if (builder.isSolidAt(ring.mX + ((k & 1) ? 8 : -8), ring.mY + ((k & 2) ? 8 : -8)))
							return true;
					}
					return ring.mY < 16;
				};
				act.mRings.erase(std::remove_if(act.mRings.begin(), act.mRings.end(), isInGround), act.mRings.end());
				std::stable_sort(act.mRings.begin(), act.mRings.end(), [](const Ring& a, const Ring& b)  { return a.mX < b.mX; });
				// None of them on top of each other
				std::vector<Ring> rings;
				for (const Ring& ring : act.mRings)
				{
					bool isNew = true;
					for (size_t k = rings.size(); k > 0 && isNew && rings[k - 1].mX > ring.mX - 16; --k)
						isNew = (std::abs(rings[k - 1].mY - ring.mY) >= 16);
					if (isNew)
						rings.push_back(ring);
				}
				// And not more than in the zones' own acts: some of the groups go
				std::vector<int> groups(rings.size(), -1);
				std::vector<int> sizes;
				for (size_t k = 0; k < rings.size(); ++k)
				{
					if (groups[k] < 0)
					{
						groups[k] = (int)sizes.size();
						sizes.push_back(0);
					}
					++sizes[(size_t)groups[k]];
					for (size_t n = k + 1; n < rings.size() && rings[n].mX <= rings[k].mX + 30; ++n)
					{
						if (groups[n] < 0 && std::abs(rings[n].mY - rings[k].mY) <= 30)
							groups[n] = groups[k];
					}
				}
				const int most = act.getWidth() * 9 / 1000;
				int left = (int)rings.size();
				for (int tries = 0; tries < 2000 && left > most && !sizes.empty(); ++tries)
				{
					int& size = sizes[(size_t)random.get((int)sizes.size())];
					left -= size;
					size = 0;
				}
				act.mRings.clear();
				for (size_t k = 0; k < rings.size(); ++k)
				{
					if (sizes[(size_t)groups[k]] > 0)
						act.mRings.push_back(rings[k]);
				}
				std::stable_sort(act.mObjects.begin(), act.mObjects.end(), [](const Object& a, const Object& b)  { return a.mX < b.mX; });
				act.mGuests.erase(std::remove_if(act.mGuests.begin(), act.mGuests.end(), [&act](const Guest& guest)
				{
					// Something else came to the same place later on
					return std::any_of(act.mObjects.begin(), act.mObjects.end(), [&guest](const Object& object)  { return std::abs(object.mX - guest.mX) < 24 && std::abs(object.mY - guest.mY) < 28; });
				}), act.mGuests.end());
				std::stable_sort(act.mGuests.begin(), act.mGuests.end(), [](const Guest& a, const Guest& b)  { return a.mX < b.mX; });
				std::stable_sort(act.mVisitors.begin(), act.mVisitors.end(), [](const Visitor& a, const Visitor& b)  { return a.mX < b.mX; });
				if (hasArena)
				{
					const auto isInArena = [&act](const auto& thing)  { return thing.mX > act.mArenaFrom - 40 && thing.mX < act.mArenaTo + 40; };
					act.mObjects.erase(std::remove_if(act.mObjects.begin(), act.mObjects.end(), isInArena), act.mObjects.end());
					act.mRings.erase(std::remove_if(act.mRings.begin(), act.mRings.end(), isInArena), act.mRings.end());
					act.mGuests.erase(std::remove_if(act.mGuests.begin(), act.mGuests.end(), isInArena), act.mGuests.end());
					act.mVisitors.erase(std::remove_if(act.mVisitors.begin(), act.mVisitors.end(), isInArena), act.mVisitors.end());
				}
				return act;
			}
		}

		int getNumThemes()  { return (int)getThemes().size(); }

		void getTheme(int index, uint8_t& zone, uint8_t& act)
		{
			const Theme& theme = getThemes()[(size_t)std::max(0, std::min(index, getNumThemes() - 1))];
			zone = theme.mZone;
			act = theme.mAct;
		}

		std::string makeName(int theme, uint32_t seed)
		{
			return getName(getThemes()[(size_t)std::max(0, std::min(theme, getNumThemes() - 1))], seed);
		}

		uint8_t getNameCode(uint8_t zone, const std::string& name)
		{
			if (name == "NOWHERE" || name == "TIME-OUT")
				return (name == "NOWHERE") ? CODE_NOWHERE : CODE_TIME_OUT;
			for (const Theme& theme : getThemes())
			{
				if (theme.mZone != zone)
					continue;
				if ((isPark(theme) && isRobotnikland(name)) || (isCastle(theme) && isCastle(name)))
					return PARK_CODE;
				if (isCastle(theme))
					continue;
				if (isPainted(theme))
				{
					for (int k = 0; k < NUM_SNOW_NAMES; ++k)
					{
						if (std::string(theme.mNames[k / 8]) + " " + theme.mNames[8 + k % 8] == name)
							return (uint8_t)(SNOW_CODE + k);
					}
					continue;
				}
				for (int k = 0; k < 64; ++k)
				{
					if (std::string(theme.mNames[k / 8]) + " " + theme.mNames[8 + k % 8] == name)
						return (uint8_t)(0x80 | k);
				}
			}
			return 0;
		}

		std::string getNameFromCode(uint8_t zone, uint8_t code)
		{
			std::string name;
			if (code >= CODE_GOLDEN_VAULT && code <= CODE_TIME_OUT)
			{
				static const char* const PLACES[4] = { "a Golden Vault", "the Escape Zone", "Nowhere", "Time-Out" };
				return PLACES[code - CODE_GOLDEN_VAULT];
			}
			if (code == PARK_CODE && zone == getThemes()[ROBOTNIKLAND].mZone)
				return "Robotnikland";
			if (code == PARK_CODE && zone == getThemes()[CASTLE_ZONE].mZone)
				return "Wawario Castle";
			for (const Theme& theme : getThemes())
			{
				if (isCastle(theme))
					continue;
				const int number = isPainted(theme) ? (code - SNOW_CODE) : (code >= 0xc0) ? -1 : (code - 0x80);
				if (theme.mZone != zone || number < 0 || !name.empty())
					continue;
				name = std::string(theme.mNames[number / 8]) + " " + theme.mNames[8 + (number & 7)];
				for (size_t k = 1; k < name.length(); ++k)
				{
					if (name[k] >= 'A' && name[k] <= 'Z' && name[k - 1] != ' ')
						name[k] = (char)(name[k] + 32);
				}
			}
			return name;
		}

		Act buildPrison(Prison prison, int themeIndex, uint32_t seed, const uint8_t* rom, size_t romSize)
		{
			if (themeIndex == FLYING_BATTERY)
				themeIndex = DEATH_EGG;			// That's how halls of steel without an end look
			const Theme& theme = getThemes()[(size_t)std::max(0, std::min(themeIndex, getNumThemes() - 1))];
			Zone zone(rom, romSize);
			if (!zone.load(theme))
				return Act();
			for (uint32_t tries = 0; tries < 20; ++tries)
			{
				Act act;
				act.mSeed = seed;
				act.mZone = theme.mZone;
				act.mAct = theme.mAct;
				act.mBottom = std::min((theme.mLowestRow + 2) * PIECE, NUM_ROWS * PIECE);
				Builder builder(act, theme, zone, seed + tries * 0x9e3779b9u);
				const Flat& first = builder.mRandom.pick(theme.mFlats);
				if (prison == Prison::HALLWAY)
				{
					const int PERIOD = 16;		// In pieces: 2048 pixels are a multiple of the size of what's on screen, so moving by that doesn't show
					builder.mY = (theme.mHighestRow + theme.mLowestRow) / 2 * PIECE + first.mHeight;
					builder.flat(PERIOD, true);
					if ((int)builder.mColumns.size() != PERIOD || !act.mObjects.empty())
						continue;
					builder.mend();
					for (int k = 0; k < PERIOD * 3; ++k)
					{
						builder.mColumns.push_back(builder.mColumns[(size_t)k]);
						for (int x = 0; x < PIECE; ++x)
							act.mGround.push_back(act.mGround[(size_t)(k * PIECE + x)]);
					}
					act.mLoopWidth = PERIOD * PIECE;
					act.mLoopFrom = act.mLoopWidth;
					act.mStartX = act.mLoopWidth + 400;
					act.mName = "NOWHERE";
				}
				else
				{
					// Two walls that are too high, and springs for all the fun there is
					builder.mY = theme.mHighestRow * PIECE + first.mHeight;
					builder.flat(6, true);
					if (!builder.dropDown(330))
						continue;
					const int from = builder.getX();
					builder.flat(3, true);
					const int low = builder.mY;
					const size_t numObjects = act.mObjects.size();
					if (!builder.goUp(330) || low - builder.mY < 256)
						continue;
					const int to = builder.getX() - PIECE;
					builder.flat(6, true);
					if (numObjects > 0 && !act.mObjects.empty())
						continue;
					act.mObjects.clear();
					for (int x = from + 48; x < to - 40; x += 96)
						builder.addObject(x, builder.ground(x) - 8, SPRING, YELLOW_UP);
					builder.mend();
					act.mLoopFrom = from;
					act.mLoopWidth = to - from;
					act.mStartX = from + 96;
					act.mName = "TIME-OUT";
				}
				act.mStartY = builder.ground(act.mStartX);
				act.mGateX = 0x7fff;		// There's none
				finishAct(act, builder);
				hangWallpaper(act, theme, zone);
				clearLeftovers(act);
				moveBehind(act, zone);
				if (makeLayout(act, zone))
					return act;
			}
			return Act();
		}

		bool isPlayable(const Act& act, std::string* outProblem)
		{
			const auto fail = [&](const char* text, int x)
			{
				if (nullptr != outProblem)
					*outProblem = std::string(text) + " at " + std::to_string(x);
				return false;
			};
			if (act.mZone == 4)
				return maderooms::isPlayable(act, outProblem);
			if (!act.isValid() || act.mGateX < (act.mIsDuel ? 1500 : 5000) || act.mGateX > act.getWidth() - 300)
				return fail("no gate", act.mGateX);
			if ((int)act.mGround.size() != act.mColumns * PIECE)
				return fail("ground that's not where the pieces are", (int)act.mGround.size());
			for (int x = 1; x < act.mGateX + 100; ++x)
			{
				const int before = act.mGround[(size_t)x - 1];
				int now = act.mGround[(size_t)x];
				if (before < 0 && now < 0)
					continue;		// Inside of a loop
				if (now >= (NUM_ROWS - 1) * PIECE || before >= (NUM_ROWS - 1) * PIECE)
					return fail("a hole", x);
				if (before < 0 || now < 0)
					continue;
				// Anything too steep to walk on: seen over a bit more than a block, for walls with a round edge
				if (before - now <= 12)
					continue;
				for (int k = x; k < std::min(x + 24, act.getWidth()); ++k)
				{
					if (act.mGround[(size_t)k] >= 0)
						now = std::min<int>(now, act.mGround[(size_t)k]);
				}
				int height = before - now;
				if (height <= STEP + 8)
					continue;
				bool hasSpring = false;
				for (const Object& object : act.mObjects)
				{
					if (object.mType == 0x4f && act.mZone == 11 && object.mX < x && object.mX > x - 180 && std::abs(object.mY + 16 - before) < 8 && height <= 168)
						hasSpring = true;		// Stairs
					if (object.mType == SPRING && object.mX < x && object.mX > x - 180 && std::abs(object.mY + 8 - before) < 8 && (object.mSubtype == RED_UP || (object.mSubtype == YELLOW_UP && height <= YELLOW_REACH + 24)))
						hasSpring = true;
				}
				for (const Visitor& visitor : act.mVisitors)
				{
					if (visitor.mKind == VisitorKind::SNAIL && visitor.mX < x && visitor.mX > x - 90 && std::abs(visitor.mY - before) < 8)
						hasSpring = true;		// Slow, but it gets there
				}
				for (const Ramp& ramp : act.mRamps)
				{
					if (std::abs(ramp.mX - x) < 28 && ramp.mBottom - ramp.mTop <= MOST_RAMP + 16)
						hasSpring = true;
				}
				for (const Pool& pool : act.mPools)
				{
					if (std::abs(pool.mToX - x) < 28 && before == pool.mBottom)
						hasSpring = true;		// Jumping works in there
				}
				for (const Tube& tube : act.mTubes)
				{
					if (std::abs(tube.mFromX - x) < 28)
						hasSpring = true;		// Not up there, but into the funnel
				}
				if (!hasSpring)
					return fail("a wall", x);
			}
			for (const Object& spring : act.mObjects)
			{
				if (spring.mType != SPRING || (spring.mSubtype != RED_UP && spring.mSubtype != YELLOW_UP))
					continue;
				for (const Object& other : act.mObjects)
				{
					if (&other != &spring && std::abs(other.mX - spring.mX) < 36 && other.mY < spring.mY + 16 && other.mY > spring.mY - 40)
						return fail("something on a spring", spring.mX);
				}
			}
			// Nothing in the way of the springs: only platforms, those can be jumped through. And nothing dangerous right at the start or at the star posts
			for (const Object& object : act.mObjects)
			{
				if (object.mType != SPIKES)
					continue;
				if (object.mX < act.mStartX + 200)
					return fail("spikes at the start", object.mX);
				for (const Object& other : act.mObjects)
				{
					if ((other.mType == STAR_POST || other.mType == SPRING) && std::abs(other.mX - object.mX) < 40 && std::abs(other.mY - object.mY) < 100)
						return fail("spikes in the way", object.mX);
				}
			}
			// Their ends aren't in the way: it's possible to get onto them or below them
			for (int layer = 0; layer < 2; ++layer)
			{
				const std::vector<int16_t>& surfaces = act.mSurface[layer];
				for (int x = 1; x < (int)surfaces.size(); ++x)
				{
					if ((surfaces[(size_t)x] < 0) == (surfaces[(size_t)x - 1] < 0))
						continue;
					const int side = (surfaces[(size_t)x] < 0) ? 1 : -1;		// Where it's open
					const int edge = (side > 0) ? (x - 1) : x;
					int underside = 0;
					for (int k = 0; k < 64; ++k)
						underside = std::max<int>(underside, act.mUnderside[layer][(size_t)std::max(0, std::min(edge - k * side, (int)surfaces.size() - 1))]);
					for (int away = 4; away < 116; away += 4)
					{
						const int at = edge + away * side;
						if (at < 0 || at >= (int)surfaces.size())
							continue;
						for (int below = -1; below < layer; ++below)
						{
							const int ground = (below < 0) ? act.mGround[(size_t)at] : act.mSurface[below][(size_t)at];
							if (ground > surfaces[(size_t)edge] + STEP && ground < underside + 100)
								return fail("a dead end", at);
						}
					}
				}
			}
			// There's enough room below the upper routes, and none of the springs is right under one
			for (int layer = 0; layer < 2; ++layer)
			{
				for (int x = 0; x < (int)act.mUnderside[layer].size(); ++x)
				{
					const int underside = act.mUnderside[layer][(size_t)x];
					if (underside < 0)
						continue;
					if (act.mGround[(size_t)x] >= 0 && act.mGround[(size_t)x] - underside < 100)
						return fail("too low", x);
					if (layer == 1 && act.mSurface[0][(size_t)x] >= 0 && act.mSurface[0][(size_t)x] - underside < 100)
						return fail("too low up there", x);
				}
				for (const Object& object : act.mObjects)
				{
					if (object.mType != SPRING || (object.mSubtype != RED_UP && object.mSubtype != YELLOW_UP))
						continue;
					for (int x = std::max(object.mX - 16, 0); x < std::min(object.mX + 16, (int)act.mUnderside[layer].size()); ++x)
					{
						const int underside = act.mUnderside[layer][(size_t)x];
						if (underside >= 0 && object.mY > underside && object.mY - underside < ((object.mSubtype == RED_UP) ? 540 : 200))
							return fail("a spring under something", x);
					}
				}
			}
			return true;
		}

		Act build(int themeIndex, uint32_t seed, const uint8_t* rom, size_t romSize)
		{
			return build(themeIndex, seed, rom, romSize, Wishes());
		}

		Act build(int themeIndex, uint32_t seed, const uint8_t* rom, size_t romSize, const Wishes& wishes)
		{
			const Theme& theme = getThemes()[(size_t)std::max(0, std::min(themeIndex, getNumThemes() - 1))];
			Zone zone(rom, romSize);
			if (!zone.load(theme))
				return Act();
			if (isShip(theme))
			{
				maderooms::Source source;
				source.mRom = rom;
				source.mRomSize = romSize;
				source.mPieces = zone.mPieces.data();
				source.mSolid = zone.mSolid.data();
				for (uint32_t tries = 0; tries < 12; ++tries)
				{
					Act act;
					act.mZone = theme.mZone;
					act.mAct = theme.mAct;
					chooseMood(act, seed);
					act.mBackdrop = Backdrop::OWN;			// It's all inside of the ship
					act.mWeather = Weather::NONE;
					if ((seed >> 5) % 5 < 2)
						act.mHue = 0;
					if (!maderooms::build(act, seed + tries * 0x9e3779b9u, source, wishes.mHasArena) || !isPlayable(act) || !makeLayout(act, zone))
						continue;
					act.mSeed = seed;
					act.mName = getName(theme, (wishes.mNameSeed != 0) ? wishes.mNameSeed : seed);
					return act;
				}
				return Act();
			}
			Weaver weaver;
			weaver.learn(zone, theme);
			weaver.weigh(zone, theme);
			int newColumns = (theme.mZone == 9 || isSnow(theme)) ? 240 : (theme.mZone == 8) ? 270 : 400;		// Those have so much of their own that it hardly ever fits otherwise
			int length = 92;
			for (uint32_t tries = 0; tries < 40; ++tries)
			{
				Act act = tryBuild(theme, seed + tries * 0x9e3779b9u, seed + (tries / 6) * 0x9e3779b9u, zone, weaver, newColumns, length, wishes.mHasArena, wishes.mIsDuel, isSnow(theme) && !wishes.mIsDuel && tries < 24);
				clearMovingSand(act, zone);
				// Where the ground goes down and the middle route straight on, that's a way to get there as well
				const int waysToMiddle = act.mWaysUp[0] + std::min(act.mForks, 2);
				if (!act.isValid() || (tries < 14 && !act.mIsDuel && (waysToMiddle < 1 || act.mWaysUp[1] < 1 || waysToMiddle + act.mWaysUp[1] < ((tries < 4) ? 4 : 3))) || !isPlayable(act))
					continue;
				if ((isPainted(theme) && !paintSnow(act, theme, zone, rom, romSize, seed)) || !makeLayout(act, zone))
				{
					newColumns = newColumns * 3 / 4;		// Too many different pieces
					continue;
				}
				if (isSnow(theme) && !act.mIsDuel && !snowzone::addCables(act, seed))
					continue;
				// Scenery isn't mixed up with the things that do something
				act.mDecors.erase(std::remove_if(act.mDecors.begin(), act.mDecors.end(), [&act](const Decor& decor)
				{
					return std::any_of(act.mVisitors.begin(), act.mVisitors.end(), [&decor](const Visitor& visitor)
					{
						const VisitorKind kind = visitor.mKind;
						const bool isThing = (kind == VisitorKind::CYMBAL || kind == VisitorKind::PILE || kind == VisitorKind::SAPLING || kind == VisitorKind::CUSHION || kind == VisitorKind::AXE || kind == VisitorKind::CHEST);
						return isThing && std::abs(decor.mX - visitor.mX) < ((kind == VisitorKind::AXE) ? 84 : 62) && std::abs(decor.mY - visitor.mY) < 60;
					});
				}), act.mDecors.end());
				addWater(act, theme, seed);
				act.mSeed = seed;
				act.mName = getName(theme, (wishes.mNameSeed != 0) ? wishes.mNameSeed : seed);
				return act;
			}
			return Act();
		}
	}
}

#endif
