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
			constexpr int down(int deck, int y)  { return deck * DECK_HEIGHT + y; }
			#define LIST(array) { array, (int)(sizeof(array) / sizeof(array[0])) }

			// The one it began with: Robotnik's airship, with two long decks

			const Room SHIP_ROOMS[] =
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

			const Room ICE_ROOMS[] =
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

			const Room PYRAMID_ROOMS[] =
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

			const Room DEATH_EGG_ROOMS[] =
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

			// The first big one: loops around a great hall, a lift through the rock, glass tubes, and a launch pad

			const Room LAUNCH_ROOMS[] =
			{
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Watchtower", "on", true, Ground::PLAIN },
				{ "Skywalk", "on", true, Ground::PLAIN },
				{ "Observatory", "in", true, Ground::PLAIN },
				{ "Antenna Deck", "on", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Launch Pad", "on", true, Ground::PLAIN },
				{ "Pump Room", "in", true, Ground::PLAIN },
				{ "Great Hall", "in", true, Ground::PLAIN },
				{ "Golden Gate", "at", true, Ground::PLAIN },
				{ "Hangar", "in", true, Ground::PLAIN },
				{ "Cargo Yard", "in", true, Ground::PLAIN },
				{ "Fuel Depot", "at", true, Ground::PLAIN },
				{ "Pipe Works", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Archive", "in", true, Ground::PLAIN },
				{ "Bunk Room", "in", true, Ground::PLAIN },
				{ "Power Plant", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Old Cellar", "in", true, Ground::PLAIN },
				{ "Cooling Plant", "in", true, Ground::PLAIN },
				{ "Engine Room", "in", true, Ground::PLAIN },
				{ "Sub Dock", "at", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN }
			};
			const Platform LAUNCH_PLATFORMS[] =
			{
				{ 1, 240, 100, 82, true },
				{ 2, 156, 108, 86, true },
				{ 3, 84, 92, 90, true },
				{ 4, 192, 100, 78, true },
				{ 6, 212, 92, 86, true },
				{ 7, 240, 100, 90, true },
				{ 8, 44, 108, 78, true },
				{ 9, 84, 92, 82, true },
				{ 10, 272, 100, 86, true },
				{ 12, 140, 92, 78, true },
				{ 13, 180, 100, 82, true },
				{ 15, 132, 92, 90, true },
				{ 16, 280, 100, 78, true },
				{ 17, 232, 108, 82, true },
				{ 19, 240, 100, 90, true },
				{ 20, 112, 108, 78, true },
				{ 21, 140, 92, 82, true },
				{ 22, 168, 100, 86, true }
			};
			const Shaft LAUNCH_SHAFTS[] =
			{
				{ 2, at(0, 60), at(0, 110) },
				{ 1, at(3, 356), at(3, 300) },
				{ 3, at(1, 60), at(1, 120) },
				{ 2, at(4, 200), at(4, 250) },
				{ 3, at(3, 60), at(3, 120) }
			};
			const Station LAUNCH_STATIONS[] =
			{
				{ 1, at(1, 208), FLOOR_Y, Work::PUMP, "Pump up the balloon" },
				{ 2, at(2, 208), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 3, at(3, 130), 90, Work::STEER, "Plan the rocket's flight" },
				{ 8, at(2, 60), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 16, at(4, 306), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 15, at(3, 178), 90, Work::BULBS, "Change the light bulbs" },
				{ 2, at(2, 210), 86, Work::WATER, "Water the roof garden" },
				{ 10, at(4, 322), 86, Work::CUT, "Cut the ice cream" },
				{ 7, at(1, 208), FLOOR_Y, Work::BELLOWS, "Air the cellar" },
				{ 16, at(4, 330), 78, Work::WIPE, "Do the dishes" },
				{ 11, at(5, 34), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 20, at(2, 88), FLOOR_Y, Work::MIX, "Mix the coolant" },
				{ 6, at(0, 258), 86, Work::BOLTS, "Tighten the rocket's bolts" },
				{ 21, at(3, 186), 82, Work::OIL, "Oil the engine" },
				{ 15, at(3, 230), FLOOR_Y, Work::DIAL, "Open the safe" },
				{ 19, at(1, 208), FLOOR_Y, Work::STIR, "Stir the soup" },
				{ 9, at(3, 208), FLOOR_Y, Work::CARD, "Show the pass" },
				{ 17, at(5, 258), FLOOR_Y, Work::WIRES, "Connect the cables" },
				{ 1, at(1, 290), 82, Work::SHOOT, "Shoot down the balloons" },
				{ 6, at(0, 238), FLOOR_Y, Work::CODE, "Start the countdown" },
				{ 4, at(4, 242), 78, Work::ANTENNA, "Point the antenna" },
				{ 19, at(1, 290), 90, Work::TUNE, "Repeat the tune" },
				{ 10, at(4, 102), FLOOR_Y, Work::WEIGH, "Weigh the cargo" },
				{ 13, at(1, 230), 82, Work::MARBLE, "Guide the marble" }
			};
			const Vent LAUNCH_VENTS[] =
			{
				{ 1, at(1, 312), 1 },
				{ 7, at(1, 104), 2 },
				{ 12, at(0, 208), 0 },
				{ 3, at(3, 86), 4 },
				{ 9, at(3, 104), 5 },
				{ 15, at(3, 334), 3 },
				{ 11, at(5, 382), 7 },
				{ 17, at(5, 362), 8 },
				{ 22, at(4, 208), 6 },
				{ 13, at(1, 230), 10 },
				{ 19, at(1, 312), 11 },
				{ 21, at(3, 312), 9 }
			};
			const Wall LAUNCH_WALLS[] =
			{
				{ 1, 4 },
				{ 3, 3 },
				{ 2, 5 }
			};
			const Ride LAUNCH_RIDES[] =
			{
				{ RideKind::TUBE, true, 4, { { at(1, 360), down(2, FLOOR_Y) }, { at(1, 360), down(2, 56) }, { at(3, 50), down(2, 56) }, { at(3, 50), down(2, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(2, 300), down(3, FLOOR_Y) }, { at(2, 300), down(1, FLOOR_Y) } } },
				{ RideKind::CANNON, false, 6, { { at(0, 130), down(1, FLOOR_Y) }, { at(0, 130), down(0, 40) }, { at(0, 200), down(0, 12) }, { at(1, 20), down(0, 12) }, { at(1, 90), down(0, 50) }, { at(1, 90), down(0, FLOOR_Y) } } },
				{ RideKind::SLIDE, false, 4, { { at(4, 372), down(0, FLOOR_Y) }, { at(5, 30), down(0, FLOOR_Y) }, { at(5, 270), down(1, FLOOR_Y) }, { at(5, 300), down(1, FLOOR_Y) } } },
				{ RideKind::TUBE, true, 4, { { at(5, 150), down(2, FLOOR_Y) }, { at(5, 150), down(3, 60) }, { at(4, 350), down(3, 60) }, { at(4, 350), down(3, FLOOR_Y) } } }
			};

			// Islands and temples, with nothing but sky in between, and caves below

			const Room GARDEN_ROOMS[] =
			{
				{ "Cloud Shrine", "at", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Sky Garden", "in", true, Ground::PLAIN },
				{ "Lookout", "at", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Old Temple", "in", true, Ground::PLAIN },
				{ "Courtyard", "in", true, Ground::PLAIN },
				{ "Marble Hall", "in", true, Ground::PLAIN },
				{ "Terrace", "on", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Bell Tower", "at", true, Ground::PLAIN },
				{ "Column Room", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Ruins", "in", true, Ground::PLAIN },
				{ "Stair Hall", "in", true, Ground::PLAIN },
				{ "Dig Site", "at", true, Ground::PLAIN },
				{ "Orchard", "in", true, Ground::PLAIN },
				{ "Crystal Cave", "in", true, Ground::PLAIN },
				{ "Lava Grotto", "in", true, Ground::PLAIN },
				{ "Lake Cave", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Treasury", "in", true, Ground::PLAIN },
				{ "Moss Cave", "in", true, Ground::PLAIN }
			};
			const Platform GARDEN_PLATFORMS[] =
			{
				{ 0, 84, 92, 78, true },
				{ 3, 132, 92, 90, true },
				{ 4, 120, 100, 78, true },
				{ 6, 132, 92, 86, true },
				{ 7, 240, 100, 90, true },
				{ 8, 44, 108, 78, true },
				{ 9, 140, 92, 82, true },
				{ 11, 180, 108, 90, true },
				{ 12, 140, 92, 78, true },
				{ 14, 124, 108, 86, true },
				{ 15, 84, 92, 90, true },
				{ 16, 124, 100, 78, true },
				{ 17, 152, 108, 82, true },
				{ 18, 84, 92, 86, true },
				{ 19, 64, 100, 90, true },
				{ 20, 156, 108, 78, true },
				{ 22, 240, 100, 86, true },
				{ 23, 152, 108, 90, true }
			};
			const Shaft GARDEN_SHAFTS[] =
			{
				{ 2, at(2, 300), at(2, 350) },
				{ 3, at(4, 60), at(4, 120) },
				{ 2, at(0, 60), at(0, 110) },
				{ 3, at(0, 356), at(0, 300) },
				{ 1, at(3, 60), at(3, 120) },
				{ 2, at(3, 356), at(3, 300) },
				{ 3, at(2, 60), at(2, 120) },
				{ 2, at(5, 60), at(5, 120) }
			};
			const Station GARDEN_STATIONS[] =
			{
				{ 7, at(1, 208), FLOOR_Y, Work::PUMP, "Pump up the balloon" },
				{ 3, at(3, 230), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 4, at(4, 170), 78, Work::STEER, "Fly the kite" },
				{ 11, at(5, 238), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 16, at(4, 210), FLOOR_Y, Work::REELS, "Try the old machine" },
				{ 12, at(0, 186), 78, Work::BULBS, "Change the light bulbs" },
				{ 9, at(3, 190), FLOOR_Y, Work::WATER, "Water the flowers" },
				{ 7, at(1, 290), 90, Work::CUT, "Cut the ice cream" },
				{ 18, at(0, 208), FLOOR_Y, Work::BELLOWS, "Air the cave" },
				{ 8, at(2, 60), FLOOR_Y, Work::WIPE, "Clean the mosaic" },
				{ 22, at(4, 208), FLOOR_Y, Work::SORT, "Sort the treasures" },
				{ 20, at(2, 208), FLOOR_Y, Work::MIX, "Mix the spring water" },
				{ 11, at(5, 234), 90, Work::BOLTS, "Tighten the bell" },
				{ 16, at(4, 174), 78, Work::OIL, "Oil the spinning top" },
				{ 22, at(4, 290), 86, Work::DIAL, "Open the treasure chest" },
				{ 19, at(1, 84), FLOOR_Y, Work::STIR, "Stir the lava" },
				{ 15, at(3, 104), FLOOR_Y, Work::CARD, "Show the ticket" },
				{ 23, at(5, 206), 90, Work::WIRES, "Untie the vines" },
				{ 0, at(0, 130), 78, Work::SHOOT, "Shoot down the balloons" },
				{ 6, at(0, 220), FLOOR_Y, Work::CODE, "Step on the stones" },
				{ 3, at(3, 178), 90, Work::ANTENNA, "Turn the sundial" },
				{ 14, at(2, 178), 86, Work::TUNE, "Repeat the birds' tune" },
				{ 17, at(5, 134), FLOOR_Y, Work::WEIGH, "Weigh the oranges" },
				{ 14, at(2, 212), FLOOR_Y, Work::MARBLE, "Guide the marble" }
			};
			const Vent GARDEN_VENTS[] =
			{
				{ 7, at(1, 312), 1 },
				{ 12, at(0, 190), 2 },
				{ 18, at(0, 104), 0 },
				{ 3, at(3, 334), 4 },
				{ 9, at(3, 126), 5 },
				{ 15, at(3, 282), 3 },
				{ 8, at(2, 112), 7 },
				{ 14, at(2, 382), 8 },
				{ 20, at(2, 312), 6 },
				{ 11, at(5, 186), 10 },
				{ 16, at(4, 382), 11 },
				{ 23, at(5, 208), 9 }
			};
			const Wall GARDEN_WALLS[] =
			{
				{ 1, 3 },
				{ 2, 4 },
				{ 3, 2 }
			};
			const Ride GARDEN_RIDES[] =
			{
				{ RideKind::DRAFT, false, 4, { { at(1, 50), down(1, FLOOR_Y) }, { at(1, 50), down(0, 70) }, { at(0, 376), down(0, 50) }, { at(0, 376), down(0, FLOOR_Y) } } },
				{ RideKind::ZIPLINE, false, 4, { { at(0, 300), down(0, FLOOR_Y) }, { at(0, 300), down(0, 62) }, { at(3, 40), down(0, 100) }, { at(3, 40), down(0, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(4, 300), down(2, FLOOR_Y) }, { at(4, 300), down(0, FLOOR_Y) } } },
				{ RideKind::ZIPLINE, false, 4, { { at(4, 372), down(0, FLOOR_Y) }, { at(4, 372), down(0, 60) }, { at(5, 130), down(1, 90) }, { at(5, 130), down(1, FLOOR_Y) } } },
				{ RideKind::SLIDE, false, 4, { { at(0, 376), down(1, FLOOR_Y) }, { at(1, 30), down(1, FLOOR_Y) }, { at(1, 230), down(2, FLOOR_Y) }, { at(1, 376), down(3, FLOOR_Y) } } },
				{ RideKind::CANNON, false, 5, { { at(5, 340), down(3, FLOOR_Y) }, { at(5, 340), down(1, 50) }, { at(5, 360), down(1, 40) }, { at(5, 376), down(1, 60) }, { at(5, 376), down(1, FLOOR_Y) } } }
			};

			// Deep down, where the water does the work

			const Room HYDRO_ROOMS[] =
			{
				{ "Aqueduct", "at", true, Ground::PLAIN },
				{ "Rain Gallery", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Mosaic Room", "in", true, Ground::PLAIN },
				{ "Cistern", "at", true, Ground::PLAIN },
				{ "Fountain", "at", true, Ground::PLAIN },
				{ "Arcades", "in", true, Ground::PLAIN },
				{ "Great Basin", "in", true, Ground::PLAIN },
				{ "Pump Station", "in", true, Ground::PLAIN },
				{ "Tile Room", "in", true, Ground::PLAIN },
				{ "Domino Hall", "in", true, Ground::PLAIN },
				{ "Pipe Gallery", "in", true, Ground::PLAIN },
				{ "Slide Room", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Water Works", "at", true, Ground::PLAIN },
				{ "Sunken Temple", "in", true, Ground::PLAIN },
				{ "Long Drain", "in", true, Ground::PLAIN },
				{ "Whirlpool", "at", true, Ground::PLAIN },
				{ "Crypt", "in", true, Ground::PLAIN },
				{ "Cold Store", "in", true, Ground::PLAIN }
			};
			const Platform HYDRO_PLATFORMS[] =
			{
				{ 0, 84, 92, 78, true },
				{ 1, 180, 100, 82, true },
				{ 3, 180, 92, 90, true },
				{ 4, 184, 100, 78, true },
				{ 5, 152, 108, 82, true },
				{ 6, 140, 92, 86, true },
				{ 8, 112, 108, 78, true },
				{ 9, 28, 92, 82, true },
				{ 10, 160, 100, 86, true },
				{ 11, 156, 108, 90, true },
				{ 12, 84, 92, 78, true },
				{ 14, 224, 108, 86, true },
				{ 15, 84, 92, 90, true },
				{ 16, 240, 100, 78, true },
				{ 17, 112, 108, 82, true },
				{ 18, 84, 92, 86, true },
				{ 19, 176, 100, 90, true }
			};
			const Shaft HYDRO_SHAFTS[] =
			{
				{ 2, at(4, 190), at(4, 250) },
				{ 1, at(1, 60), at(1, 110) },
				{ 1, at(4, 356), at(4, 300) },
				{ 2, at(0, 60), at(0, 110) },
				{ 3, at(1, 60), at(1, 120) },
				{ 3, at(4, 356), at(4, 300) }
			};
			const Station HYDRO_STATIONS[] =
			{
				{ 0, at(0, 208), FLOOR_Y, Work::PUMP, "Pump up the balloon" },
				{ 1, at(1, 220), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 4, at(4, 234), 78, Work::STEER, "Steer the submarine" },
				{ 9, at(4, 92), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 10, at(0, 208), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 3, at(3, 226), 90, Work::BULBS, "Change the light bulbs" },
				{ 5, at(0, 282), FLOOR_Y, Work::WATER, "Water the ferns" },
				{ 19, at(4, 226), 90, Work::CUT, "Cut the ice cream" },
				{ 17, at(2, 166), 82, Work::BELLOWS, "Blow bubbles" },
				{ 9, at(4, 74), 82, Work::WIPE, "Clean the tiles" },
				{ 19, at(4, 208), FLOOR_Y, Work::SORT, "Sort the frozen fish" },
				{ 14, at(4, 122), FLOOR_Y, Work::MIX, "Mix the water" },
				{ 8, at(3, 166), 78, Work::BOLTS, "Tighten the bolts" },
				{ 12, at(2, 130), 78, Work::OIL, "Oil the water wheel" },
				{ 18, at(3, 130), 86, Work::DIAL, "Open the old door" },
				{ 15, at(0, 208), FLOOR_Y, Work::STIR, "Stir the seaweed soup" },
				{ 6, at(1, 208), FLOOR_Y, Work::CARD, "Show the pass" },
				{ 11, at(1, 210), 90, Work::WIRES, "Connect the pipes" },
				{ 16, at(1, 208), FLOOR_Y, Work::SHOOT, "Shoot down the balloons" },
				{ 15, at(0, 130), 90, Work::CODE, "Press the old buttons" },
				{ 0, at(0, 130), 78, Work::ANTENNA, "Listen for whales" },
				{ 10, at(0, 210), 86, Work::TUNE, "Repeat the tune" },
				{ 14, at(4, 278), 86, Work::WEIGH, "Weigh the pearls" },
				{ 6, at(1, 186), 86, Work::MARBLE, "Guide the marble" }
			};
			const Vent HYDRO_VENTS[] =
			{
				{ 0, at(0, 104), 1 },
				{ 5, at(0, 168), 2 },
				{ 10, at(0, 134), 0 },
				{ 1, at(1, 288), 4 },
				{ 6, at(1, 312), 5 },
				{ 16, at(1, 312), 3 },
				{ 4, at(4, 190), 7 },
				{ 9, at(4, 34), 8 },
				{ 14, at(4, 242), 6 },
				{ 12, at(2, 200), 10 },
				{ 15, at(0, 104), 11 },
				{ 18, at(3, 192), 9 }
			};
			const Wall HYDRO_WALLS[] =
			{
				{ 1, 3 },
				{ 3, 2 },
				{ 2, 2 }
			};
			const Ride HYDRO_RIDES[] =
			{
				{ RideKind::SLIDE, false, 4, { { at(3, 44), down(0, FLOOR_Y) }, { at(2, 386), down(0, FLOOR_Y) }, { at(2, 130), down(1, FLOOR_Y) }, { at(2, 104), down(1, FLOOR_Y) } } },
				{ RideKind::DRAFT, false, 4, { { at(2, 300), down(3, FLOOR_Y) }, { at(2, 300), down(1, 80) }, { at(2, 330), down(1, 60) }, { at(2, 340), down(1, FLOOR_Y) } } },
				{ RideKind::TUBE, true, 4, { { at(4, 50), down(2, FLOOR_Y) }, { at(4, 50), down(2, 56) }, { at(2, 372), down(2, 56) }, { at(2, 372), down(2, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(0, 340), down(2, FLOOR_Y) }, { at(0, 340), down(0, FLOOR_Y) } } },
				{ RideKind::CANNON, false, 5, { { at(3, 300), down(3, FLOOR_Y) }, { at(3, 300), down(1, 50) }, { at(3, 320), down(1, 36) }, { at(3, 350), down(1, 60) }, { at(3, 350), down(1, FLOOR_Y) } } },
				{ RideKind::ZIPLINE, false, 4, { { at(1, 360), down(0, FLOOR_Y) }, { at(1, 360), down(0, 58) }, { at(3, 100), down(0, 100) }, { at(3, 100), down(0, FLOOR_Y) } } }
			};

			const Map MAPS[NUM_MAPS] =
			{
				{
					"Egg Carrier",
					"Two long decks above the clouds",
					2, 6, SHIP_ROOMS, LIST(SHIP_PLATFORMS), LIST(SHIP_SHAFTS), LIST(SHIP_STATIONS), LIST(SHIP_VENTS), { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, 0xfc6,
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
					3, 4, ICE_ROOMS, LIST(ICE_PLATFORMS), LIST(ICE_SHAFTS), LIST(ICE_STATIONS), LIST(ICE_VENTS), { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, 0xff0,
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
					4, 3, PYRAMID_ROOMS, LIST(PYRAMID_PLATFORMS), LIST(PYRAMID_SHAFTS), LIST(PYRAMID_STATIONS), LIST(PYRAMID_VENTS), LIST(PYRAMID_LEVERS), { nullptr, 0 }, { nullptr, 0 }, 0xff8,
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
					3, 4, DEATH_EGG_ROOMS, LIST(DEATH_EGG_PLATFORMS), LIST(DEATH_EGG_SHAFTS), LIST(DEATH_EGG_STATIONS), LIST(DEATH_EGG_VENTS), { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, 0xff2,
					5, at(1, 208),
					{ 3, 4, 8 }, { at(3, 210), at(0, 330), at(0, 330) }, 6, at(2, 290),
					0.55f, 3,
					"station", "reactor",
					"All the work is done, and the Death Egg stays in orbit!",
					"Everything's broken! The Death Egg is falling...",
					"The reactor! Everyone out! EVERYONE OUT!"
				},
				{
					"Launch Base",
					"A big hall in the middle, and a cannon to the roof",
					4, 6, LAUNCH_ROOMS, LIST(LAUNCH_PLATFORMS), LIST(LAUNCH_SHAFTS), LIST(LAUNCH_STATIONS), LIST(LAUNCH_VENTS), { nullptr, 0 }, LIST(LAUNCH_WALLS), LIST(LAUNCH_RIDES), 0xaee180,
					8, at(2, 208),
					{ 3, 21, 4 }, { at(3, 190), at(3, 208), at(4, 208) }, 20, at(2, 192),
					1.0f, 4,
					"base", "engine",
					"All the work is done, and the rocket lifts off on time!",
					"Everything's broken! The rocket isn't going anywhere...",
					"The engine! Everyone out! EVERYONE OUT!"
				},
				{
					"Marble Garden",
					"Old temples in the sky. Mind the gaps!",
					4, 6, GARDEN_ROOMS, LIST(GARDEN_PLATFORMS), LIST(GARDEN_SHAFTS), LIST(GARDEN_STATIONS), LIST(GARDEN_VENTS), { nullptr, 0 }, LIST(GARDEN_WALLS), LIST(GARDEN_RIDES), 0xfcb140,
					8, at(2, 208),
					{ 17, 19, 4 }, { at(5, 208), at(1, 188), at(4, 192) }, 15, at(3, 208),
					1.0f, 4,
					"garden", "lava pump",
					"All the work is done, and the garden's in full bloom!",
					"Everything's broken! The islands are sinking...",
					"The lava pump! Everyone out! EVERYONE OUT!"
				},
				{
					"Hydrocity",
					"A geyser up the middle, and slides down",
					4, 5, HYDRO_ROOMS, LIST(HYDRO_PLATFORMS), LIST(HYDRO_SHAFTS), LIST(HYDRO_STATIONS), LIST(HYDRO_VENTS), { nullptr, 0 }, LIST(HYDRO_WALLS), LIST(HYDRO_RIDES), 0xfffff,
					7, at(2, 208),
					{ 5, 8, 3 }, { at(0, 220), at(3, 200), at(3, 208) }, 11, at(1, 230),
					1.0f, 3,
					"city", "pump",
					"All the work is done, and the city stays dry!",
					"Everything's broken! The water is rising...",
					"The pump! Everyone out! EVERYONE OUT!"
				}
			};
			const Map* mCurrent = &MAPS[0];
		}

		const Map& getMap(int index)	{ return MAPS[(unsigned)index % NUM_MAPS]; }
		const Map& getMap()				{ return *mCurrent; }
		void useMap(int index)			{ mCurrent = &getMap(index); }
		int getMapIndex()				{ return (int)(mCurrent - MAPS); }
	}
}
