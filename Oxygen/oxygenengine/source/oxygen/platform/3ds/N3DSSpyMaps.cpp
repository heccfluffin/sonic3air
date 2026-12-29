/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the maps of Eggspionage
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if __has_include("oxygen/pch.h")
	#include "oxygen/pch.h"
#endif
#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSSpyGame.h"
#else
	#include "N3DSSpyGame.h"
#endif


// The places for Eggspionage: where everything is, and what they're called. What they look like is in N3DSSpyRooms
namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			constexpr int at(int column, int x)  { return column * ROOM_WIDTH + x; }
			#define LIST(array) { array, (int)(sizeof(array) / sizeof(array[0])) }

			// The one it began with: Robotnik's airship, with two long decks

			const Room SHIP_ROOMS[NUM_ROOMS] =
			{
				{ "Sun Garden", "in", true, Ground::PLAIN },
				{ "Las Eggas", "in", false, Ground::PLAIN },
				{ "Dining Hall", "in", true, Ground::PLAIN },
				{ "Sky Deck", "on", true, Ground::PLAIN },
				{ "Palace Pool", "at", true, Ground::PLAIN },
				{ "Bridge", "on", true, Ground::PLAIN },
				{ "Boiler Room", "in", true, Ground::PLAIN },
				{ "Engine Room", "in", true, Ground::PLAIN },
				{ "Cargo Hold", "in", true, Ground::PLAIN },
				{ "Ice Box", "in", true, Ground::ICE },
				{ "Mushroom Cellar", "in", true, Ground::PLAIN },
				{ "Vault", "in", true, Ground::PLAIN }
			};
			const Platform SHIP_PLATFORMS[] =
			{
				{ 0, 56, 96, 84, true },   { 0, 250, 112, 80, true },
				{ 1, 92, 84, 52, true },   { 1, 190, 84, 84, true },   { 1, 270, 84, 60, true },
				{ 2, 18, 104, 80, true },  { 2, 296, 104, 80, true },
				{ 3, 236, 128, 78, false },
				{ 4, 38, 28, 39, false },  { 4, 118, 28, 71, false },  { 4, 220, 128, 84, true },
				{ 5, 152, 144, 80, true },
				{ 6, 84, 96, 80, true },   { 6, 240, 128, 84, true },
				{ 7, 240, 128, 82, false },
				{ 8, 104, 128, 88, false }, { 8, 242, 67, 103, false }, { 8, 259, 33, 71, false },		// The crates
				{ 9, 80, 128, 80, true },
				{ 10, 84, 112, 82, true },
				{ 11, 214, 128, 80, true }
			};
			const Shaft SHIP_SHAFTS[] =
			{
				{ 1, at(0, 40),	 at(0, 90) },		// Boiler Room to the Sun Garden
				{ 1, at(2, 40),	 at(2, 90) },		// Cargo Hold to the Dining Hall
				{ 1, at(3, 380), at(3, 330) },		// Ice Box to the Sky Deck
				{ 1, at(5, 376), at(5, 326) }		// Vault to the Bridge
			};
			const Station SHIP_STATIONS[] =
			{
				// In the order of the icons
				{ 3, at(3, 150),  FLOOR_Y, Work::PUMP,	  "Pump up the balloon" },
				{ 3, at(3, 300),  78,	   Work::FEED,	  "Feed the Flickies" },
				{ 5, at(5, 224),  80,	   Work::STEER,	  "Set the course" },
				{ 5, at(5, 130),  FLOOR_Y, Work::PHONE,	  "Answer the phone" },
				{ 1, at(1, 130),  FLOOR_Y, Work::REELS,	  "Try the slot machine" },
				{ 1, at(1, 312),  60,	   Work::BULBS,	  "Change the light bulbs" },
				{ 0, at(0, 200),  FLOOR_Y, Work::WATER,	  "Water the palm trees" },
				{ 9, at(3, 136),  80,	   Work::CUT,	  "Cut the ice cream" },
				{ 10, at(4, 240), FLOOR_Y, Work::BELLOWS, "Air the cellar" },
				{ 2, at(2, 352),  FLOOR_Y, Work::WIPE,	  "Do the dishes" },
				{ 8, at(2, 220),  FLOOR_Y, Work::SORT,	  "Sort the parcels" },
				{ 4, at(4, 190),  FLOOR_Y, Work::MIX,	  "Test the water" },
				{ 7, at(1, 200),  FLOOR_Y, Work::BOLTS,	  "Tighten the bolts" },
				{ 7, at(1, 310),  82,	   Work::OIL,	  "Oil the engine" },
				{ 11, at(5, 278), 80,	   Work::DIAL,	  "Open the safe" },
				{ 6, at(0, 210),  FLOOR_Y, Work::STIR,	  "Stir the lava" }
			};
			const Vent SHIP_VENTS[] =
			{
				// Three ways through the ship, with three rooms each
				{ 1, at(1, 380), 1 },  { 8, at(2, 330), 2 }, { 4, at(4, 330), 0 },
				{ 7, at(1, 60), 4 },   { 3, at(3, 60), 5 },	 { 11, at(5, 60), 3 },
				{ 0, at(0, 370), 7 },  { 10, at(4, 340), 8 }, { 9, at(3, 262), 6 }
			};

			// Three decks in the snow, with tracks to read and floors to slide on

			const Room ICE_ROOMS[NUM_ROOMS] =
			{
				{ "Snow Terrace", "on", true, Ground::SNOW },
				{ "Lookout", "at", true, Ground::SNOW },
				{ "Pine Grove", "in", true, Ground::SNOW },
				{ "Crystal Garden", "in", true, Ground::SNOW },
				{ "Glacier Cave", "in", true, Ground::SNOW },
				{ "Crystal Hall", "in", true, Ground::ICE },
				{ "Mirror Hall", "in", true, Ground::ICE },
				{ "Freezer", "in", true, Ground::ICE },
				{ "Deep Cave", "in", true, Ground::SNOW },
				{ "Hot Spring", "at", true, Ground::PLAIN },
				{ "Generator Room", "in", true, Ground::PLAIN },
				{ "Store Room", "in", true, Ground::PLAIN }
			};
			const Platform ICE_PLATFORMS[] =
			{
				{ 0, 250, 96, 84, true },
				{ 1, 60, 96, 84, true },
				{ 2, 230, 112, 80, true },
				{ 3, 180, 96, 88, true },
				{ 4, 90, 90, 96, true },
				{ 5, 18, 104, 80, true },
				{ 5, 296, 104, 80, true },
				{ 6, 150, 100, 76, true },
				{ 7, 180, 112, 84, true },
				{ 8, 200, 90, 92, true },
				{ 9, 60, 100, 88, true },
				{ 10, 250, 112, 80, true },
				{ 11, 110, 90, 84, true }
			};
			const Shaft ICE_SHAFTS[] =
			{
				{ 1, at(0, 40), at(0, 90) },
				{ 1, at(3, 376), at(3, 326) },
				{ 2, at(1, 40), at(1, 90) },
				{ 2, at(3, 376), at(3, 326) }
			};
			const Station ICE_STATIONS[] =
			{
				{ 1, at(1, 200), FLOOR_Y, Work::PUMP, "Pump up the balloon" },
				{ 2, at(2, 286), 80, Work::FEED, "Feed the Flickies" },
				{ 0, at(0, 298), 84, Work::STEER, "Steer the supply plane" },
				{ 7, at(3, 110), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 9, at(1, 150), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 6, at(2, 200), 76, Work::BULBS, "Change the light bulbs" },
				{ 2, at(2, 130), FLOOR_Y, Work::WATER, "Water the pine trees" },
				{ 7, at(3, 236), 84, Work::CUT, "Cut the ice cream" },
				{ 8, at(0, 130), FLOOR_Y, Work::BELLOWS, "Air the cave" },
				{ 5, at(1, 352), FLOOR_Y, Work::WIPE, "Do the dishes" },
				{ 11, at(3, 240), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 9, at(1, 330), FLOOR_Y, Work::MIX, "Test the hot water" },
				{ 10, at(2, 190), FLOOR_Y, Work::BOLTS, "Tighten the bolts" },
				{ 10, at(2, 306), 80, Work::OIL, "Oil the generator" },
				{ 3, at(3, 228), 88, Work::DIAL, "Open the frozen safe" },
				{ 4, at(0, 200), FLOOR_Y, Work::STIR, "Stir the lava heater" }
			};
			const Vent ICE_VENTS[] =
			{
				{ 1, at(1, 340), 1 },
				{ 6, at(2, 300), 2 },
				{ 9, at(1, 235), 0 },
				{ 0, at(0, 200), 4 },
				{ 8, at(0, 245), 5 },
				{ 10, at(2, 366), 3 },
				{ 3, at(3, 140), 7 },
				{ 4, at(0, 340), 8 },
				{ 11, at(3, 160), 6 }
			};

			// Four short decks, and the light doesn't last

			const Room PYRAMID_ROOMS[NUM_ROOMS] =
			{
				{ "Dunes", "in", true, Ground::PLAIN },
				{ "Dig Site", "at", true, Ground::PLAIN },
				{ "Front Gate", "at", true, Ground::PLAIN },
				{ "Hall of Columns", "in", true, Ground::PLAIN },
				{ "Throne Room", "in", true, Ground::PLAIN },
				{ "Mural Room", "in", true, Ground::PLAIN },
				{ "Sand Cellar", "in", true, Ground::PLAIN },
				{ "Library", "in", true, Ground::PLAIN },
				{ "Broken Stairs", "at", true, Ground::PLAIN },
				{ "Crystal Mine", "in", true, Ground::PLAIN },
				{ "Lava Chamber", "in", true, Ground::PLAIN },
				{ "Treasury", "in", true, Ground::PLAIN }
			};
			const Platform PYRAMID_PLATFORMS[] =
			{
				{ 0, 250, 112, 80, true },
				{ 1, 210, 90, 84, true },
				{ 2, 190, 96, 84, true },
				{ 3, 150, 100, 76, true },
				{ 4, 18, 104, 80, true },
				{ 4, 296, 104, 80, true },
				{ 5, 215, 84, 88, true },
				{ 6, 240, 80, 92, true },
				{ 7, 200, 112, 80, true },
				{ 8, 200, 100, 88, true },
				{ 9, 80, 90, 88, true },
				{ 10, 270, 84, 90, true },
				{ 11, 120, 90, 84, true }
			};
			const Shaft PYRAMID_SHAFTS[] =
			{
				{ 1, at(0, 40), at(0, 90) },
				{ 1, at(2, 376), at(2, 326) },
				{ 2, at(1, 40), at(1, 90) },
				{ 2, at(2, 376), at(2, 326) },
				{ 3, at(0, 40), at(0, 90) },
				{ 3, at(1, 376), at(1, 326) }
			};
			const Station PYRAMID_STATIONS[] =
			{
				{ 1, at(1, 130), FLOOR_Y, Work::PUMP, "Pump up the balloon" },
				{ 0, at(0, 306), 80, Work::FEED, "Feed the Flickies" },
				{ 1, at(1, 255), 84, Work::STEER, "Fly over the desert" },
				{ 2, at(2, 100), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 8, at(2, 130), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 3, at(0, 200), 76, Work::BULBS, "Change the light bulbs" },
				{ 0, at(0, 200), FLOOR_Y, Work::WATER, "Water the palm trees" },
				{ 7, at(1, 256), 80, Work::CUT, "Cut the ice cream" },
				{ 6, at(0, 200), FLOOR_Y, Work::BELLOWS, "Air the tomb" },
				{ 5, at(2, 190), FLOOR_Y, Work::WIPE, "Clean the mural" },
				{ 7, at(1, 130), FLOOR_Y, Work::SORT, "Sort the finds" },
				{ 8, at(2, 250), 88, Work::MIX, "Test the water" },
				{ 9, at(0, 220), FLOOR_Y, Work::BOLTS, "Tighten the bolts" },
				{ 2, at(2, 238), 84, Work::OIL, "Oil the stone door" },
				{ 11, at(2, 230), FLOOR_Y, Work::DIAL, "Open the golden safe" },
				{ 10, at(1, 230), FLOOR_Y, Work::STIR, "Stir the lava" }
			};
			const Vent PYRAMID_VENTS[] =
			{
				{ 1, at(1, 340), 1 },
				{ 5, at(2, 120), 2 },
				{ 9, at(0, 330), 0 },
				{ 2, at(2, 265), 4 },
				{ 7, at(1, 215), 5 },
				{ 10, at(1, 160), 3 },
				{ 3, at(0, 130), 7 },
				{ 8, at(2, 300), 8 },
				{ 11, at(2, 340), 6 }
			};
			const Lever PYRAMID_LEVERS[] =
			{
				{ 5, at(2, 60) },
				{ 6, at(0, 330) },
				{ 11, at(2, 70) }
			};

			// In orbit, where everybody's a lot lighter

			const Room DEATH_EGG_ROOMS[NUM_ROOMS] =
			{
				{ "Observatory", "in", true, Ground::PLAIN },
				{ "Control Room", "in", true, Ground::PLAIN },
				{ "Star Deck", "on", true, Ground::PLAIN },
				{ "Space Dock", "at", true, Ground::PLAIN },
				{ "Reactor", "at", true, Ground::PLAIN },
				{ "Core Hall", "in", true, Ground::PLAIN },
				{ "Conveyor", "on", true, Ground::PLAIN },
				{ "Machine Room", "in", true, Ground::PLAIN },
				{ "Lift Hall", "in", true, Ground::PLAIN },
				{ "Pipe Room", "in", true, Ground::PLAIN },
				{ "Badnik Barracks", "in", true, Ground::PLAIN },
				{ "Workshop", "in", true, Ground::PLAIN }
			};
			const Platform DEATH_EGG_PLATFORMS[] =
			{
				{ 0, 240, 90, 88, true },
				{ 1, 160, 100, 84, true },
				{ 2, 200, 96, 84, true },
				{ 3, 60, 100, 80, true },
				{ 4, 70, 84, 92, true },
				{ 5, 18, 104, 80, true },
				{ 5, 296, 104, 80, true },
				{ 6, 220, 96, 84, true },
				{ 7, 170, 84, 84, true },
				{ 8, 230, 90, 88, true },
				{ 9, 250, 100, 80, true },
				{ 10, 220, 112, 80, true },
				{ 11, 60, 112, 84, true }
			};
			const Shaft DEATH_EGG_SHAFTS[] =
			{
				{ 1, at(0, 40), at(0, 90) },
				{ 1, at(2, 376), at(2, 326) },
				{ 2, at(1, 40), at(1, 90) },
				{ 2, at(3, 376), at(3, 326) }
			};
			const Station DEATH_EGG_STATIONS[] =
			{
				{ 8, at(0, 200), FLOOR_Y, Work::PUMP, "Fill the air tanks" },
				{ 10, at(2, 276), 80, Work::FEED, "Feed the Flickies" },
				{ 1, at(1, 210), 84, Work::STEER, "Set the course" },
				{ 1, at(1, 330), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 10, at(2, 130), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 9, at(1, 300), 80, Work::BULBS, "Change the light bulbs" },
				{ 0, at(0, 200), FLOOR_Y, Work::WATER, "Water the space palms" },
				{ 11, at(3, 116), 84, Work::CUT, "Cut the ice cream" },
				{ 7, at(3, 130), FLOOR_Y, Work::BELLOWS, "Air the station" },
				{ 5, at(1, 352), FLOOR_Y, Work::WIPE, "Do the dishes" },
				{ 6, at(2, 200), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 4, at(0, 190), FLOOR_Y, Work::MIX, "Test the coolant" },
				{ 11, at(3, 250), FLOOR_Y, Work::BOLTS, "Tighten the bolts" },
				{ 7, at(3, 212), 84, Work::OIL, "Oil the robots" },
				{ 2, at(2, 248), 84, Work::DIAL, "Open the safe" },
				{ 3, at(3, 110), 80, Work::STIR, "Stir the plasma" }
			};
			const Vent DEATH_EGG_VENTS[] =
			{
				{ 0, at(0, 340), 1 },
				{ 6, at(2, 110), 2 },
				{ 9, at(1, 200), 0 },
				{ 1, at(1, 90), 4 },
				{ 4, at(0, 250), 5 },
				{ 10, at(2, 350), 3 },
				{ 2, at(2, 230), 7 },
				{ 7, at(3, 245), 8 },
				{ 8, at(0, 90), 6 }
			};

			const Map MAPS[NUM_MAPS] =
			{
				{
					"Egg Carrier",
					"Two long decks above the clouds",
					2, 6, SHIP_ROOMS, LIST(SHIP_PLATFORMS), LIST(SHIP_SHAFTS), LIST(SHIP_STATIONS), LIST(SHIP_VENTS), { nullptr, 0 },
					2, at(2, 208),
					{ 5, 6, 10 }, { at(5, 60), at(0, 330), at(4, 60) }, 4, at(4, 60),
					1.0f, 2,
					"ship", "engine",
					"All the work is done, and the ship arrives in one piece!",
					"Everything's broken! The ship turns around, to the Death Egg...",
					"The engine! Everyone out! EVERYONE OUT!"
				},
				{
					"Ice Cap Station",
					"Slippery floors, and tracks in the snow",
					3, 4, ICE_ROOMS, LIST(ICE_PLATFORMS), LIST(ICE_SHAFTS), LIST(ICE_STATIONS), LIST(ICE_VENTS), { nullptr, 0 },
					5, at(1, 208),
					{ 3, 8, 1 }, { at(3, 60), at(0, 330), at(1, 60) }, 10, at(2, 60),
					1.0f, 3,
					"station", "generator",
					"All the work is done, and everybody's cozy and warm!",
					"Everything's broken! It's getting VERY cold in here...",
					"The generator! Everyone out! EVERYONE OUT!"
				},
				{
					"Sandopolis Pyramid",
					"The light fades. Pull a lever before it's dark!",
					4, 3, PYRAMID_ROOMS, LIST(PYRAMID_PLATFORMS), LIST(PYRAMID_SHAFTS), LIST(PYRAMID_STATIONS), LIST(PYRAMID_VENTS), LIST(PYRAMID_LEVERS),
					4, at(1, 208),
					{ 2, 10, 4 }, { at(2, 190), at(1, 100), at(1, 330) }, 9, at(0, 130),
					1.0f, 1,
					"pyramid", "lava pump",
					"All the work is done, and the pyramid keeps its secrets!",
					"Everything's broken! The sand is coming in...",
					"The lava pump! Everyone out! EVERYONE OUT!"
				},
				{
					"Death Egg",
					"Low gravity: high jumps, and a long way down",
					3, 4, DEATH_EGG_ROOMS, LIST(DEATH_EGG_PLATFORMS), LIST(DEATH_EGG_SHAFTS), LIST(DEATH_EGG_STATIONS), LIST(DEATH_EGG_VENTS), { nullptr, 0 },
					5, at(1, 208),
					{ 3, 4, 8 }, { at(3, 210), at(0, 330), at(0, 330) }, 6, at(2, 290),
					0.55f, 3,
					"station", "reactor",
					"All the work is done, and the Death Egg stays in orbit!",
					"Everything's broken! The Death Egg is falling...",
					"The reactor! Everyone out! EVERYONE OUT!"
				}
			};
			const Map* mCurrent = &MAPS[0];
		}

		const Map& getMap(int index)	{ return MAPS[(unsigned)index % NUM_MAPS]; }
		const Map& getMap()				{ return *mCurrent; }
		void useMap(int index)			{ mCurrent = &getMap(index); }
	}
}
