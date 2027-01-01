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

#include <algorithm>
#include <cstring>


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

			// Robotnik's airship: a long hull, two towers on top with nothing but air in between, and two gondolas below. Idea by heccfluffin

			const Room SHIP_ROOMS[] =
			{
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Radio Room", "in", true, Ground::PLAIN },
				{ "Egg Vault", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Meeting Room", "in", true, Ground::PLAIN },
				{ "Archive", "in", true, Ground::PLAIN },
				{ "Sun Deck", "on", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Cockpit", "in", true, Ground::PLAIN },
				{ "Armory", "in", true, Ground::PLAIN },
				{ "Engine Room", "in", true, Ground::PLAIN },
				{ "Grand Hall", "in", true, Ground::PLAIN },
				{ "Steam Room", "in", true, Ground::PLAIN },
				{ "Lounge", "in", true, Ground::PLAIN },
				{ "Cargo Bay", "in", true, Ground::PLAIN },
				{ "Tail Deck", "on", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Viewing Deck", "on", true, Ground::PLAIN },
				{ "Galley", "in", true, Ground::PLAIN },
				{ "Brig", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Security Room", "in", true, Ground::PLAIN },
				{ "Fuse Room", "in", true, Ground::PLAIN },
				{ "Sick Bay", "in", true, Ground::PLAIN }
			};
			const Platform SHIP_PLATFORMS[] =
			{
				{ 11, 302, 96, 84, true },
				{ 12, 178, 96, 84, true },
				{ 10, 226, 96, 84, true },
				{ 18, 38, 96, 84, true },
				{ 9, 118, 96, 84, true },
				{ 1, 242, 96, 84, true }
			};
			const Shaft SHIP_SHAFTS[] =
			{
				{ 1, at(1, 60), at(1, 110) },
				{ 1, at(4, 356), at(4, 300) },
				{ 2, at(1, 356), at(1, 300) },
				{ 2, at(3, 60), at(3, 110) },
				{ 2, at(5, 200), at(5, 250) },
				{ 1, at(5, 356), at(5, 300) },
				{ 2, at(7, 346), at(7, 390) }
			};
			const Station SHIP_STATIONS[] =
			{
				{ 6, at(6, 294), FLOOR_Y, Work::PUMP, "Pump up the balloon" },
				{ 17, at(1, 250), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 8, at(0, 44), FLOOR_Y, Work::STEER, "Set the course" },
				{ 1, at(1, 244), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 13, at(5, 36), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 11, at(3, 350), 84, Work::BULBS, "Change the light bulbs" },
				{ 15, at(7, 212), FLOOR_Y, Work::WATER, "Water the palm tree" },
				{ 18, at(2, 58), FLOOR_Y, Work::CUT, "Cut the ice cream" },
				{ 12, at(4, 268), FLOOR_Y, Work::BELLOWS, "Let the steam out" },
				{ 11, at(3, 186), FLOOR_Y, Work::WIPE, "Polish Robotnik's picture" },
				{ 14, at(6, 268), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 12, at(4, 226), 84, Work::MIX, "Get the water right" },
				{ 15, at(7, 36), FLOOR_Y, Work::BOLTS, "Tighten the propeller" },
				{ 10, at(2, 274), 84, Work::OIL, "Oil the engine" },
				{ 2, at(2, 54), FLOOR_Y, Work::DIAL, "Open the vault" },
				{ 18, at(2, 86), 84, Work::STIR, "Stir the soup" },
				{ 19, at(3, 118), FLOOR_Y, Work::CARD, "Show the pass" },
				{ 22, at(6, 40), FLOOR_Y, Work::WIRES, "Connect the cables" },
				{ 9, at(1, 166), 84, Work::SHOOT, "Test the cannons" },
				{ 5, at(5, 156), FLOOR_Y, Work::CODE, "Enter the code" },
				{ 1, at(1, 290), 84, Work::ANTENNA, "Point the antenna" },
				{ 13, at(5, 304), FLOOR_Y, Work::TUNE, "Repeat the tune" },
				{ 14, at(6, 136), FLOOR_Y, Work::WEIGH, "Weigh the cargo" },
				{ 23, at(7, 272), FLOOR_Y, Work::MARBLE, "Guide the marble" },
				{ 9, at(1, 168), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 8, at(0, 206), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 5, at(5, 248), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 21, at(5, 124), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 10, at(2, 234), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 17, at(1, 42), FLOOR_Y, Work::LOAD, "Load the data" }
			};
			const Vent SHIP_VENTS[] =
			{
				{ 8, at(0, 374), 1 },
				{ 17, at(1, 146), 2 },
				{ 10, at(2, 36), 0 },
				{ 2, at(2, 300), 4 },
				{ 11, at(3, 312), 5 },
				{ 18, at(2, 380), 3 },
				{ 12, at(4, 178), 7 },
				{ 21, at(5, 260), 8 },
				{ 5, at(5, 202), 6 },
				{ 14, at(6, 330), 10 },
				{ 22, at(6, 380), 11 },
				{ 15, at(7, 272), 9 }
			};
			const Ride SHIP_RIDES[] =
			{
				{ RideKind::LIFT, true, 4, { { at(2, 390), down(0, FLOOR_Y) }, { at(3, 36), down(0, 100) }, { at(3, 380), down(0, 100) }, { at(4, 26), down(0, FLOOR_Y) } } },
				{ RideKind::BARS, true, 4, { { at(3, 388), down(2, FLOOR_Y) }, { at(4, 22), down(2, 92) }, { at(4, 394), down(2, 92) }, { at(5, 28), down(2, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(6, 200), down(2, FLOOR_Y) }, { at(6, 200), down(0, FLOOR_Y) } } },
				{ RideKind::PARACHUTE, false, 4, { { at(6, 386), down(0, FLOOR_Y) }, { at(7, 14), down(0, 60) }, { at(7, 60), down(0, 30) }, { at(7, 150), down(1, FLOOR_Y) } } }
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
				{ "Security Room", "in", true, Ground::PLAIN }
			};
			const Platform ICE_PLATFORMS[] =
			{
				{ 0, 269, 80, 92, true },
				{ 0, 180, 56, 76, true },
				{ 1, 14, 116, 84, true },
				{ 2, 41, 112, 80, true },
				{ 2, 204, 72, 82, true },
				{ 3, 33, 80, 80, true },
				{ 3, 164, 56, 76, true },
				{ 4, 170, 108, 96, true },
				{ 4, 294, 56, 70, true },
				{ 5, 18, 104, 80, true },
				{ 5, 296, 104, 80, true },
				{ 6, 318, 84, 86, true },
				{ 6, 127, 56, 76, true },
				{ 6, 209, 64, 82, true },
				{ 7, 129, 96, 80, true },
				{ 7, 242, 56, 64, true },
				{ 8, 227, 84, 78, true },
				{ 9, 198, 92, 84, true },
				{ 10, 221, 112, 86, true },
				{ 11, 145, 84, 78, true }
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
				{ 2, at(2, 97), 80, Work::FEED, "Feed the Flickies" },
				{ 0, at(0, 309), 92, Work::STEER, "Steer the supply plane" },
				{ 7, at(3, 80), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 9, at(1, 150), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 6, at(2, 360), 86, Work::BULBS, "Change the light bulbs" },
				{ 2, at(2, 320), FLOOR_Y, Work::WATER, "Water the pine trees" },
				{ 7, at(3, 185), 80, Work::CUT, "Cut the ice cream" },
				{ 8, at(0, 44), FLOOR_Y, Work::BELLOWS, "Air the cave" },
				{ 5, at(1, 352), FLOOR_Y, Work::WIPE, "Do the dishes" },
				{ 11, at(3, 104), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 9, at(1, 330), FLOOR_Y, Work::MIX, "Test the hot water" },
				{ 10, at(2, 190), FLOOR_Y, Work::BOLTS, "Tighten the bolts" },
				{ 10, at(2, 285), 86, Work::OIL, "Oil the generator" },
				{ 3, at(3, 73), 80, Work::DIAL, "Open the frozen safe" },
				{ 4, at(0, 140), FLOOR_Y, Work::STIR, "Stir the lava heater" },
				{ 0, at(0, 140), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 3, at(3, 272), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 8, at(0, 190), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 11, at(3, 266), FLOOR_Y, Work::LOAD, "Load the data" }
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
				{ "Security Room", "in", true, Ground::PLAIN },
				{ "Broken Stairs", "at", true, Ground::PLAIN },
				{ "Crystal Mine", "in", true, Ground::PLAIN },
				{ "Lava Chamber", "in", true, Ground::PLAIN },
				{ "Treasury", "in", true, Ground::PLAIN }
			};
			const Platform PYRAMID_PLATFORMS[] =
			{
				{ 0, 276, 96, 74, true },
				{ 1, 200, 82, 86, true },
				{ 1, 14, 64, 70, true },
				{ 1, 330, 56, 70, true },
				{ 2, 212, 88, 86, true },
				{ 2, 141, 56, 64, true },
				{ 3, 163, 92, 74, true },
				{ 4, 18, 104, 80, true },
				{ 4, 296, 104, 80, true },
				{ 5, 72, 84, 84, true },
				{ 6, 290, 84, 72, true },
				{ 7, 200, 96, 86, true },
				{ 8, 174, 84, 86, true },
				{ 9, 252, 84, 78, true },
				{ 10, 92, 108, 90, true },
				{ 10, 216, 80, 70, true },
				{ 11, 294, 108, 84, true }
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
				{ 0, at(0, 316), 74, Work::FEED, "Feed the Flickies" },
				{ 1, at(1, 241), 86, Work::STEER, "Fly over the desert" },
				{ 2, at(2, 100), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 8, at(2, 130), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 3, at(0, 201), 74, Work::BULBS, "Change the light bulbs" },
				{ 0, at(0, 170), FLOOR_Y, Work::WATER, "Water the palm trees" },
				{ 7, at(1, 248), 86, Work::CUT, "Cut the ice cream" },
				{ 6, at(0, 218), FLOOR_Y, Work::BELLOWS, "Air the tomb" },
				{ 5, at(2, 190), FLOOR_Y, Work::WIPE, "Clean the mural" },
				{ 7, at(1, 146), FLOOR_Y, Work::SORT, "Sort the finds" },
				{ 8, at(2, 216), 86, Work::MIX, "Test the water" },
				{ 9, at(0, 220), FLOOR_Y, Work::BOLTS, "Tighten the bolts" },
				{ 2, at(2, 264), 86, Work::OIL, "Oil the stone door" },
				{ 11, at(2, 230), FLOOR_Y, Work::DIAL, "Open the golden safe" },
				{ 10, at(1, 44), FLOOR_Y, Work::STIR, "Stir the lava" },
				{ 0, at(0, 260), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 5, at(2, 270), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 6, at(0, 140), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 11, at(2, 158), FLOOR_Y, Work::LOAD, "Load the data" }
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
				{ "Security Room", "in", true, Ground::PLAIN },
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
				{ 0, 116, 84, 84, true },
				{ 1, 318, 84, 86, true },
				{ 2, 199, 96, 80, true },
				{ 3, 55, 100, 92, true },
				{ 3, 346, 56, 70, true },
				{ 4, 286, 84, 90, true },
				{ 5, 18, 104, 80, true },
				{ 5, 296, 104, 80, true },
				{ 6, 79, 84, 78, true },
				{ 7, 143, 80, 74, true },
				{ 8, 14, 100, 78, true },
				{ 8, 307, 56, 76, true },
				{ 9, 217, 84, 80, true },
				{ 9, 322, 80, 76, true },
				{ 9, 132, 64, 64, true },
				{ 10, 306, 96, 86, true },
				{ 10, 187, 88, 70, true },
				{ 11, 51, 96, 80, true }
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
				{ 8, at(0, 176), FLOOR_Y, Work::PUMP, "Fill the air tanks" },
				{ 10, at(2, 346), 86, Work::FEED, "Feed the Flickies" },
				{ 1, at(1, 352), 86, Work::STEER, "Set the course" },
				{ 1, at(1, 236), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 10, at(2, 130), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 9, at(1, 259), 80, Work::BULBS, "Change the light bulbs" },
				{ 0, at(0, 242), FLOOR_Y, Work::WATER, "Water the space palms" },
				{ 11, at(3, 107), 80, Work::CUT, "Cut the ice cream" },
				{ 7, at(3, 98), FLOOR_Y, Work::BELLOWS, "Air the station" },
				{ 5, at(1, 352), FLOOR_Y, Work::WIPE, "Do the dishes" },
				{ 6, at(2, 200), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 4, at(0, 190), FLOOR_Y, Work::MIX, "Test the coolant" },
				{ 11, at(3, 260), FLOOR_Y, Work::BOLTS, "Tighten the bolts" },
				{ 7, at(3, 183), 74, Work::OIL, "Oil the robots" },
				{ 2, at(2, 255), 80, Work::DIAL, "Open the safe" },
				{ 3, at(3, 105), 92, Work::STIR, "Stir the plasma" },
				{ 2, at(2, 130), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 3, at(3, 280), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 8, at(0, 260), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 11, at(3, 190), FLOOR_Y, Work::LOAD, "Load the data" }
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
				{ "Security Room", "in", true, Ground::PLAIN },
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
				{ 1, 260, 84, 74, true },
				{ 2, 135, 92, 86, true },
				{ 2, 275, 64, 70, true },
				{ 3, 119, 84, 86, true },
				{ 3, 14, 56, 70, true },
				{ 4, 157, 92, 80, true },
				{ 4, 74, 56, 76, true },
				{ 4, 277, 56, 76, true },
				{ 6, 162, 76, 74, true },
				{ 7, 295, 92, 84, true },
				{ 8, 50, 84, 102, true },
				{ 9, 87, 92, 84, true },
				{ 9, 14, 56, 100, true },
				{ 10, 81, 92, 80, true },
				{ 12, 233, 84, 78, true },
				{ 13, 145, 84, 74, true },
				{ 13, 253, 72, 82, true },
				{ 15, 316, 76, 80, true },
				{ 16, 72, 92, 92, true },
				{ 16, 338, 64, 76, true },
				{ 17, 302, 100, 66, true },
				{ 19, 228, 100, 80, true },
				{ 20, 45, 92, 72, true },
				{ 21, 238, 84, 74, true },
				{ 22, 77, 92, 78, true }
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
				{ 2, at(2, 68), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 3, at(3, 169), 86, Work::STEER, "Plan the rocket's flight" },
				{ 8, at(2, 60), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 16, at(4, 306), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 15, at(3, 354), 80, Work::BULBS, "Change the light bulbs" },
				{ 2, at(2, 189), 86, Work::WATER, "Water the roof garden" },
				{ 10, at(4, 119), 80, Work::CUT, "Cut the ice cream" },
				{ 7, at(1, 208), FLOOR_Y, Work::BELLOWS, "Air the cellar" },
				{ 16, at(4, 126), 92, Work::WIPE, "Do the dishes" },
				{ 11, at(5, 338), FLOOR_Y, Work::SORT, "Sort the parcels" },
				{ 20, at(2, 236), FLOOR_Y, Work::MIX, "Mix the coolant" },
				{ 6, at(0, 208), 74, Work::BOLTS, "Tighten the rocket's bolts" },
				{ 21, at(3, 280), 74, Work::OIL, "Oil the engine" },
				{ 15, at(3, 212), FLOOR_Y, Work::DIAL, "Open the safe" },
				{ 19, at(1, 170), FLOOR_Y, Work::STIR, "Stir the soup" },
				{ 9, at(3, 208), FLOOR_Y, Work::CARD, "Show the pass" },
				{ 17, at(5, 236), FLOOR_Y, Work::WIRES, "Connect the cables" },
				{ 1, at(1, 302), 74, Work::SHOOT, "Shoot down the balloons" },
				{ 6, at(0, 254), FLOOR_Y, Work::CODE, "Start the countdown" },
				{ 4, at(4, 195), 80, Work::ANTENNA, "Point the antenna" },
				{ 19, at(1, 270), 80, Work::TUNE, "Repeat the tune" },
				{ 10, at(4, 298), FLOOR_Y, Work::WEIGH, "Weigh the cargo" },
				{ 13, at(1, 187), 74, Work::MARBLE, "Guide the marble" },
				{ 3, at(3, 250), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 6, at(0, 310), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 11, at(5, 200), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 15, at(3, 280), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 19, at(1, 230), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 22, at(4, 280), FLOOR_Y, Work::LOAD, "Load the data" }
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
				{ "Security Room", "in", true, Ground::PLAIN },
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
				{ 0, 14, 92, 80, true },
				{ 3, 287, 92, 86, true },
				{ 3, 144, 56, 76, true },
				{ 4, 175, 92, 74, true },
				{ 6, 135, 84, 78, true },
				{ 7, 91, 84, 86, true },
				{ 7, 346, 56, 70, true },
				{ 8, 50, 84, 78, true },
				{ 9, 150, 84, 84, true },
				{ 11, 163, 92, 80, true },
				{ 12, 135, 76, 80, true },
				{ 14, 181, 92, 92, true },
				{ 15, 14, 92, 90, true },
				{ 16, 183, 84, 86, true },
				{ 17, 170, 92, 72, true },
				{ 18, 14, 116, 84, true },
				{ 19, 110, 84, 66, true },
				{ 19, 272, 72, 100, true },
				{ 20, 220, 100, 84, true },
				{ 22, 168, 84, 74, true },
				{ 23, 51, 100, 86, true },
				{ 23, 171, 64, 70, true }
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
				{ 4, at(4, 229), 74, Work::STEER, "Fly the kite" },
				{ 11, at(5, 238), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 16, at(4, 170), FLOOR_Y, Work::REELS, "Try the old machine" },
				{ 12, at(0, 173), 80, Work::BULBS, "Change the light bulbs" },
				{ 9, at(3, 242), FLOOR_Y, Work::WATER, "Water the flowers" },
				{ 7, at(1, 141), 86, Work::CUT, "Cut the ice cream" },
				{ 18, at(0, 208), FLOOR_Y, Work::BELLOWS, "Air the cave" },
				{ 8, at(2, 60), FLOOR_Y, Work::WIPE, "Clean the mosaic" },
				{ 22, at(4, 368), FLOOR_Y, Work::SORT, "Sort the treasures" },
				{ 20, at(2, 182), FLOOR_Y, Work::MIX, "Mix the spring water" },
				{ 11, at(5, 209), 80, Work::BOLTS, "Tighten the bell" },
				{ 16, at(4, 225), 86, Work::OIL, "Oil the spinning top" },
				{ 22, at(4, 218), 74, Work::DIAL, "Open the treasure chest" },
				{ 19, at(1, 68), FLOOR_Y, Work::STIR, "Stir the lava" },
				{ 15, at(3, 134), FLOOR_Y, Work::CARD, "Show the ticket" },
				{ 23, at(5, 109), 86, Work::WIRES, "Untie the vines" },
				{ 0, at(0, 68), 80, Work::SHOOT, "Shoot down the balloons" },
				{ 6, at(0, 248), FLOOR_Y, Work::CODE, "Step on the stones" },
				{ 3, at(3, 325), 86, Work::ANTENNA, "Turn the sundial" },
				{ 14, at(2, 227), 92, Work::TUNE, "Repeat the birds' tune" },
				{ 17, at(5, 308), FLOOR_Y, Work::WEIGH, "Weigh the oranges" },
				{ 14, at(2, 176), FLOOR_Y, Work::MARBLE, "Guide the marble" },
				{ 0, at(0, 220), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 4, at(4, 140), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 11, at(5, 300), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 12, at(0, 240), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 20, at(2, 368), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 23, at(5, 270), FLOOR_Y, Work::LOAD, "Load the data" }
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
				{ "Security Room", "in", true, Ground::PLAIN },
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
				{ 0, 95, 76, 74, true },
				{ 0, 14, 64, 76, true },
				{ 1, 218, 100, 84, true },
				{ 3, 154, 76, 86, true },
				{ 3, 271, 56, 105, true },
				{ 4, 14, 84, 86, true },
				{ 4, 172, 64, 82, true },
				{ 5, 142, 84, 84, true },
				{ 6, 138, 80, 86, true },
				{ 8, 136, 92, 86, true },
				{ 9, 14, 76, 86, true },
				{ 10, 220, 84, 80, true },
				{ 11, 300, 92, 86, true },
				{ 12, 172, 80, 74, true },
				{ 14, 134, 92, 74, true },
				{ 15, 84, 92, 86, true },
				{ 15, 14, 56, 76, true },
				{ 16, 269, 100, 84, true },
				{ 17, 86, 92, 80, true },
				{ 17, 197, 64, 64, true },
				{ 18, 91, 76, 92, true },
				{ 18, 14, 56, 76, true },
				{ 19, 120, 84, 80, true }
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
				{ 1, at(1, 176), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 4, at(4, 48), 86, Work::STEER, "Steer the submarine" },
				{ 9, at(4, 140), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 10, at(0, 188), FLOOR_Y, Work::REELS, "Try the slot machine" },
				{ 3, at(3, 192), 86, Work::BULBS, "Change the light bulbs" },
				{ 5, at(0, 272), FLOOR_Y, Work::WATER, "Water the ferns" },
				{ 19, at(4, 170), 80, Work::CUT, "Cut the ice cream" },
				{ 17, at(2, 124), 80, Work::BELLOWS, "Blow bubbles" },
				{ 9, at(4, 52), 86, Work::WIPE, "Clean the tiles" },
				{ 19, at(4, 122), FLOOR_Y, Work::SORT, "Sort the frozen fish" },
				{ 14, at(4, 110), FLOOR_Y, Work::MIX, "Mix the water" },
				{ 8, at(3, 174), 86, Work::BOLTS, "Tighten the bolts" },
				{ 12, at(2, 212), 74, Work::OIL, "Oil the water wheel" },
				{ 18, at(3, 129), 92, Work::DIAL, "Open the old door" },
				{ 15, at(0, 208), FLOOR_Y, Work::STIR, "Stir the seaweed soup" },
				{ 6, at(1, 248), FLOOR_Y, Work::CARD, "Show the pass" },
				{ 11, at(1, 354), 86, Work::WIRES, "Connect the pipes" },
				{ 16, at(1, 208), FLOOR_Y, Work::SHOOT, "Shoot down the balloons" },
				{ 15, at(0, 130), 86, Work::CODE, "Press the old buttons" },
				{ 0, at(0, 133), 74, Work::ANTENNA, "Listen for whales" },
				{ 10, at(0, 270), 80, Work::TUNE, "Repeat the tune" },
				{ 14, at(4, 172), 74, Work::WEIGH, "Weigh the pearls" },
				{ 6, at(1, 178), 86, Work::MARBLE, "Guide the marble" },
				{ 0, at(0, 280), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 4, at(4, 134), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 8, at(3, 246), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 12, at(2, 284), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 15, at(0, 280), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 19, at(4, 242), FLOOR_Y, Work::LOAD, "Load the data" }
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
			const Ride HYDRO_RIDES[] =
			{
				{ RideKind::SLIDE, false, 4, { { at(3, 44), down(0, FLOOR_Y) }, { at(2, 386), down(0, FLOOR_Y) }, { at(2, 130), down(1, FLOOR_Y) }, { at(2, 104), down(1, FLOOR_Y) } } },
				{ RideKind::DRAFT, false, 4, { { at(2, 300), down(3, FLOOR_Y) }, { at(2, 300), down(1, 80) }, { at(2, 330), down(1, 60) }, { at(2, 340), down(1, FLOOR_Y) } } },
				{ RideKind::TUBE, true, 4, { { at(4, 50), down(2, FLOOR_Y) }, { at(4, 50), down(2, 56) }, { at(2, 372), down(2, 56) }, { at(2, 372), down(2, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(0, 340), down(2, FLOOR_Y) }, { at(0, 340), down(0, FLOOR_Y) } } },
				{ RideKind::CANNON, false, 5, { { at(3, 300), down(3, FLOOR_Y) }, { at(3, 300), down(1, 50) }, { at(3, 320), down(1, 36) }, { at(3, 350), down(1, 60) }, { at(3, 350), down(1, FLOOR_Y) } } },
				{ RideKind::ZIPLINE, false, 4, { { at(1, 360), down(0, FLOOR_Y) }, { at(1, 360), down(0, 58) }, { at(3, 100), down(0, 100) }, { at(3, 100), down(0, FLOOR_Y) } } }
			};

			// The ground's height, where it isn't flat, and the ceiling's. It's flat wherever something stands, and low where a ride ends
			// It's a ship: every deck is as flat as Robotnik's jokes
			const Hill SHIP_HILLS[] =	{ { 0, 0, 0 } };
			const Hill SHIP_ROOFS[] =	{ { 0, 0, 0 } };
			const Hill SHIP_LIFTS[] =	{ { 0, 0, 0 } };
			const Hill ICE_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 120, 0 }, { 0, 174, 16 }, { 0, 226, 16 }, { 0, 295, 0 }, { 0, 357, 12 }, { 0, 452, 4 }, { 0, 500, 4 },
				{ 0, 528, 12 }, { 0, 541, 12 }, { 0, 592, 0 }, { 0, 640, 0 }, { 0, 730, 24 }, { 0, 782, 24 }, { 0, 840, 8 }, { 0, 938, 28 },
				{ 0, 986, 28 }, { 0, 1051, 12 }, { 0, 1079, 12 }, { 0, 1145, 28 }, { 0, 1284, 4 }, { 0, 1332, 4 }, { 0, 1362, 12 }, { 0, 1414, 12 },
				{ 0, 1467, 4 }, { 0, 1544, 0 }, { 0, 1663, 0 }, { 1, 0, 0 }, { 1, 70, 0 }, { 1, 176, 12 }, { 1, 224, 12 }, { 1, 263, 0 },
				{ 1, 706, 0 }, { 1, 744, 8 }, { 1, 792, 8 }, { 1, 843, 0 }, { 1, 950, 32 }, { 1, 1004, 32 }, { 1, 1106, 4 }, { 1, 1158, 4 },
				{ 1, 1186, 8 }, { 1, 1334, 28 }, { 1, 1382, 28 }, { 1, 1417, 20 }, { 1, 1544, 0 }, { 1, 1663, 0 }, { 2, 0, 0 }, { 2, 106, 16 },
				{ 2, 154, 16 }, { 2, 219, 0 }, { 2, 271, 0 }, { 2, 306, 8 }, { 2, 354, 8 }, { 2, 426, 0 }, { 2, 486, 0 }, { 2, 542, 16 },
				{ 2, 590, 16 }, { 2, 625, 8 }, { 2, 677, 8 }, { 2, 722, 0 }, { 2, 770, 0 }, { 2, 868, 20 }, { 2, 916, 20 }, { 2, 998, 0 },
				{ 2, 1046, 0 }, { 2, 1116, 20 }, { 2, 1130, 20 }, { 2, 1172, 8 }, { 2, 1224, 8 }, { 2, 1294, 20 }, { 2, 1382, 12 }, { 2, 1434, 12 },
				{ 2, 1464, 20 }, { 2, 1512, 20 }, { 2, 1594, 0 }, { 2, 1663, 0 }
			};
			const Hill ICE_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 60, 24 }, { 0, 105, 24 }, { 0, 213, 4 }, { 0, 268, 12 }, { 0, 303, 12 }, { 0, 379, 4 }, { 0, 428, 4 },
				{ 0, 483, 12 }, { 0, 541, 0 }, { 0, 631, 24 }, { 0, 725, 0 }, { 0, 810, 12 }, { 0, 865, 12 }, { 0, 952, 0 }, { 0, 1050, 16 },
				{ 0, 1116, 16 }, { 0, 1220, 0 }, { 0, 1335, 16 }, { 0, 1371, 16 }, { 0, 1467, 4 }, { 0, 1489, 4 }, { 0, 1542, 24 }, { 0, 1591, 24 },
				{ 0, 1663, 0 }, { 1, 0, 0 }, { 1, 111, 0 }, { 1, 197, 16 }, { 1, 249, 16 }, { 1, 334, 4 }, { 1, 453, 12 }, { 1, 492, 12 },
				{ 1, 605, 0 }, { 1, 722, 16 }, { 1, 824, 0 }, { 1, 893, 24 }, { 1, 1004, 8 }, { 1, 1009, 8 }, { 1, 1089, 4 }, { 1, 1156, 24 },
				{ 1, 1267, 0 }, { 1, 1367, 20 }, { 1, 1481, 0 }, { 1, 1663, 0 }, { 2, 0, 0 }, { 2, 104, 16 }, { 2, 197, 0 }, { 2, 263, 16 },
				{ 2, 295, 16 }, { 2, 358, 0 }, { 2, 521, 0 }, { 2, 640, 16 }, { 2, 730, 0 }, { 2, 778, 0 }, { 2, 891, 16 }, { 2, 903, 16 },
				{ 2, 1013, 8 }, { 2, 1116, 16 }, { 2, 1176, 0 }, { 2, 1254, 12 }, { 2, 1324, 0 }, { 2, 1401, 16 }, { 2, 1462, 0 }, { 2, 1663, 0 }
			};
			const Hill ICE_LIFTS[] =
			{
				{ 0, 0, 108 }, { 0, 362, 108 }, { 0, 430, 64 }, { 0, 820, 64 }, { 0, 870, 34 }, { 0, 1220, 34 }, { 0, 1286, 0 }
			};
			const Hill PYRAMID_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 120, 0 }, { 0, 176, 16 }, { 0, 224, 16 }, { 0, 276, 28 }, { 0, 280, 28 }, { 0, 395, 0 }, { 0, 522, 32 },
				{ 0, 570, 32 }, { 0, 641, 8 }, { 0, 730, 24 }, { 0, 782, 24 }, { 0, 851, 4 }, { 0, 874, 4 }, { 0, 908, 16 }, { 0, 956, 16 },
				{ 0, 998, 0 }, { 0, 1247, 0 }, { 1, 0, 0 }, { 1, 70, 0 }, { 1, 104, 12 }, { 1, 156, 12 }, { 1, 219, 32 }, { 1, 230, 32 },
				{ 1, 318, 0 }, { 1, 706, 0 }, { 1, 722, 4 }, { 1, 770, 4 }, { 1, 817, 12 }, { 1, 926, 4 }, { 1, 978, 4 }, { 1, 998, 12 },
				{ 1, 1046, 12 }, { 1, 1128, 0 }, { 1, 1247, 0 }, { 2, 0, 0 }, { 2, 120, 0 }, { 2, 176, 12 }, { 2, 224, 12 }, { 2, 272, 0 },
				{ 2, 277, 0 }, { 2, 354, 16 }, { 2, 426, 0 }, { 2, 486, 0 }, { 2, 522, 8 }, { 2, 570, 8 }, { 2, 605, 16 }, { 2, 657, 16 },
				{ 2, 712, 0 }, { 2, 822, 0 }, { 2, 886, 8 }, { 2, 986, 8 }, { 2, 1027, 20 }, { 2, 1106, 0 }, { 2, 1247, 0 }, { 3, 0, 0 },
				{ 3, 70, 0 }, { 3, 106, 8 }, { 3, 154, 8 }, { 3, 196, 20 }, { 3, 244, 20 }, { 3, 304, 4 }, { 3, 356, 4 }, { 3, 397, 20 },
				{ 3, 444, 20 }, { 3, 492, 12 }, { 3, 602, 12 }, { 3, 622, 8 }, { 3, 670, 8 }, { 3, 762, 0 }, { 3, 1086, 0 }, { 3, 1146, 24 },
				{ 3, 1198, 24 }, { 3, 1247, 0 }
			};
			const Hill PYRAMID_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 74, 16 }, { 0, 162, 12 }, { 0, 279, 4 }, { 0, 290, 4 }, { 0, 383, 12 }, { 0, 420, 12 }, { 0, 480, 4 },
				{ 0, 589, 16 }, { 0, 619, 16 }, { 0, 728, 0 }, { 0, 734, 0 }, { 0, 811, 12 }, { 0, 871, 0 }, { 0, 925, 16 }, { 0, 1005, 4 },
				{ 0, 1105, 20 }, { 0, 1130, 20 }, { 0, 1247, 0 }, { 1, 0, 0 }, { 1, 199, 0 }, { 1, 268, 8 }, { 1, 356, 16 }, { 1, 358, 16 },
				{ 1, 462, 0 }, { 1, 536, 16 }, { 1, 655, 4 }, { 1, 708, 4 }, { 1, 824, 0 }, { 1, 919, 0 }, { 1, 982, 20 }, { 1, 1007, 20 },
				{ 1, 1067, 0 }, { 1, 1247, 0 }, { 2, 0, 0 }, { 2, 111, 16 }, { 2, 181, 16 }, { 2, 238, 0 }, { 2, 545, 0 }, { 2, 625, 8 },
				{ 2, 696, 0 }, { 2, 697, 0 }, { 2, 813, 12 }, { 2, 815, 12 }, { 2, 905, 4 }, { 2, 1004, 20 }, { 2, 1055, 20 }, { 2, 1124, 0 },
				{ 2, 1247, 0 }, { 3, 0, 0 }, { 3, 114, 0 }, { 3, 210, 16 }, { 3, 269, 16 }, { 3, 366, 0 }, { 3, 391, 0 }, { 3, 475, 20 },
				{ 3, 532, 20 }, { 3, 581, 0 }, { 3, 955, 0 }, { 3, 1003, 20 }, { 3, 1051, 8 }, { 3, 1114, 20 }, { 3, 1133, 20 }, { 3, 1247, 0 }
			};
			const Hill PYRAMID_LIFTS[] =
			{
				{ 0, 0, 20 }, { 0, 366, 20 }, { 0, 430, 60 }, { 0, 820, 60 }, { 0, 910, 0 }
			};
			const Hill DEATH_EGG_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 120, 0 }, { 0, 176, 20 }, { 0, 224, 20 }, { 0, 314, 0 }, { 0, 366, 0 }, { 0, 395, 20 }, { 0, 426, 20 },
				{ 0, 480, 0 }, { 0, 532, 0 }, { 0, 650, 24 }, { 0, 692, 24 }, { 0, 722, 4 }, { 0, 770, 4 }, { 0, 837, 20 }, { 0, 936, 0 },
				{ 0, 938, 0 }, { 0, 1036, 20 }, { 0, 1088, 20 }, { 0, 1128, 0 }, { 0, 1238, 0 }, { 0, 1306, 4 }, { 0, 1362, 16 }, { 0, 1401, 16 },
				{ 0, 1434, 28 }, { 0, 1482, 28 }, { 0, 1535, 8 }, { 0, 1606, 24 }, { 0, 1663, 0 }, { 1, 0, 0 }, { 1, 70, 0 }, { 1, 166, 16 },
				{ 1, 276, 16 }, { 1, 306, 4 }, { 1, 354, 4 }, { 1, 426, 0 }, { 1, 706, 0 }, { 1, 744, 24 }, { 1, 792, 24 }, { 1, 842, 0 },
				{ 1, 916, 28 }, { 1, 968, 28 }, { 1, 1008, 0 }, { 1, 1056, 0 }, { 1, 1098, 16 }, { 1, 1146, 16 }, { 1, 1178, 0 }, { 1, 1238, 0 },
				{ 1, 1354, 24 }, { 1, 1402, 24 }, { 1, 1467, 4 }, { 1, 1519, 4 }, { 1, 1544, 0 }, { 1, 1663, 0 }, { 2, 0, 0 }, { 2, 64, 24 },
				{ 2, 116, 24 }, { 2, 176, 0 }, { 2, 224, 0 }, { 2, 306, 20 }, { 2, 354, 20 }, { 2, 426, 0 }, { 2, 486, 0 }, { 2, 531, 28 },
				{ 2, 590, 0 }, { 2, 642, 0 }, { 2, 707, 24 }, { 2, 827, 0 }, { 2, 938, 28 }, { 2, 986, 28 }, { 2, 1027, 4 }, { 2, 1081, 24 },
				{ 2, 1083, 24 }, { 2, 1156, 12 }, { 2, 1208, 12 }, { 2, 1253, 0 }, { 2, 1283, 0 }, { 2, 1339, 16 }, { 2, 1386, 16 }, { 2, 1474, 0 },
				{ 2, 1663, 0 }
			};
			const Hill DEATH_EGG_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 32, 0 }, { 0, 95, 16 }, { 0, 171, 0 }, { 0, 254, 16 }, { 0, 350, 4 }, { 0, 402, 12 }, { 0, 428, 12 },
				{ 0, 546, 0 }, { 0, 602, 0 }, { 0, 703, 16 }, { 0, 763, 16 }, { 0, 819, 8 }, { 0, 843, 8 }, { 0, 949, 20 }, { 0, 973, 20 },
				{ 0, 1086, 0 }, { 0, 1114, 0 }, { 0, 1227, 12 }, { 0, 1272, 12 }, { 0, 1374, 0 }, { 0, 1449, 20 }, { 0, 1463, 20 }, { 0, 1582, 8 },
				{ 0, 1663, 8 }, { 1, 0, 0 }, { 1, 112, 0 }, { 1, 193, 16 }, { 1, 243, 16 }, { 1, 361, 4 }, { 1, 461, 12 }, { 1, 543, 4 },
				{ 1, 568, 4 }, { 1, 623, 16 }, { 1, 674, 4 }, { 1, 701, 4 }, { 1, 807, 12 }, { 1, 840, 12 }, { 1, 912, 0 }, { 1, 1005, 16 },
				{ 1, 1062, 4 }, { 1, 1149, 0 }, { 1, 1311, 0 }, { 1, 1400, 12 }, { 1, 1405, 12 }, { 1, 1514, 0 }, { 1, 1663, 0 }, { 2, 0, 0 },
				{ 2, 60, 16 }, { 2, 76, 16 }, { 2, 154, 0 }, { 2, 209, 0 }, { 2, 257, 12 }, { 2, 377, 0 }, { 2, 610, 0 }, { 2, 682, 16 },
				{ 2, 685, 16 }, { 2, 758, 8 }, { 2, 838, 0 }, { 2, 889, 0 }, { 2, 969, 16 }, { 2, 1061, 0 }, { 2, 1178, 8 }, { 2, 1200, 8 },
				{ 2, 1320, 16 }, { 2, 1434, 8 }, { 2, 1441, 8 }, { 2, 1555, 0 }, { 2, 1663, 0 }
			};
			const Hill DEATH_EGG_LIFTS[] =
			{
				{ 0, 0, 0 }, { 0, 362, 0 }, { 0, 430, 44 }, { 0, 820, 44 }, { 0, 920, 76 }, { 0, 1230, 76 }, { 0, 1304, 34 }
			};
			const Hill LAUNCH_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 540, 0 }, { 0, 600, 24 }, { 0, 648, 24 }, { 0, 702, 0 }, { 0, 754, 0 }, { 0, 812, 20 }, { 0, 814, 20 },
				{ 0, 899, 0 }, { 0, 939, 0 }, { 0, 1016, 16 }, { 0, 1064, 16 }, { 0, 1102, 0 }, { 0, 1171, 20 }, { 0, 1229, 20 }, { 0, 1308, 0 },
				{ 0, 1360, 0 }, { 0, 1414, 16 }, { 0, 1462, 16 }, { 0, 1518, 0 }, { 0, 1723, 0 }, { 0, 1848, 24 }, { 0, 1896, 24 }, { 0, 2002, 0 },
				{ 0, 2495, 0 }, { 1, 0, 0 }, { 1, 164, 0 }, { 1, 214, 16 }, { 1, 262, 16 }, { 1, 353, 8 }, { 1, 420, 8 }, { 1, 494, 36 },
				{ 1, 546, 36 }, { 1, 600, 16 }, { 1, 648, 16 }, { 1, 680, 4 }, { 1, 794, 20 }, { 1, 821, 20 }, { 1, 868, 4 }, { 1, 916, 4 },
				{ 1, 958, 0 }, { 1, 1166, 0 }, { 1, 1207, 12 }, { 1, 1326, 0 }, { 1, 1378, 0 }, { 1, 1432, 16 }, { 1, 1480, 16 }, { 1, 1511, 4 },
				{ 1, 1574, 0 }, { 1, 1634, 0 }, { 1, 1678, 20 }, { 1, 1691, 20 }, { 1, 1742, 0 }, { 1, 1944, 0 }, { 1, 2003, 16 }, { 1, 2090, 4 },
				{ 1, 2138, 4 }, { 1, 2202, 32 }, { 1, 2291, 0 }, { 1, 2414, 0 }, { 1, 2436, 4 }, { 1, 2495, 4 }, { 2, 0, 0 }, { 2, 90, 0 },
				{ 2, 182, 24 }, { 2, 234, 24 }, { 2, 299, 0 }, { 2, 566, 0 }, { 2, 620, 24 }, { 2, 672, 24 }, { 2, 742, 0 }, { 2, 1398, 0 },
				{ 2, 1454, 16 }, { 2, 1502, 16 }, { 2, 1556, 0 }, { 2, 1608, 0 }, { 2, 1662, 20 }, { 2, 1747, 4 }, { 2, 1777, 4 }, { 2, 1834, 0 },
				{ 2, 1894, 0 }, { 2, 1946, 20 }, { 2, 1994, 20 }, { 2, 2030, 4 }, { 2, 2071, 4 }, { 2, 2196, 0 }, { 2, 2264, 0 }, { 2, 2314, 20 },
				{ 2, 2362, 20 }, { 2, 2416, 0 }, { 2, 2495, 0 }, { 3, 0, 0 }, { 3, 506, 0 }, { 3, 538, 12 }, { 3, 600, 0 }, { 3, 648, 0 },
				{ 3, 702, 16 }, { 3, 754, 16 }, { 3, 792, 4 }, { 3, 805, 4 }, { 3, 896, 28 }, { 3, 944, 28 }, { 3, 1000, 4 }, { 3, 1048, 4 },
				{ 3, 1098, 0 }, { 3, 1166, 0 }, { 3, 1209, 12 }, { 3, 1278, 0 }, { 3, 1338, 0 }, { 3, 1432, 24 }, { 3, 1480, 24 }, { 3, 1534, 0 },
				{ 3, 1586, 0 }, { 3, 1686, 20 }, { 3, 1689, 20 }, { 3, 1771, 0 }, { 3, 1846, 20 }, { 3, 1898, 20 }, { 3, 1980, 0 }, { 3, 2495, 0 }
			};
			const Hill LAUNCH_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 580, 0 }, { 0, 677, 12 }, { 0, 787, 4 }, { 0, 885, 12 }, { 0, 935, 4 }, { 0, 964, 4 }, { 0, 1037, 16 },
				{ 0, 1148, 4 }, { 0, 1156, 4 }, { 0, 1234, 12 }, { 0, 1235, 12 }, { 0, 1304, 4 }, { 0, 1374, 16 }, { 0, 1384, 16 }, { 0, 1464, 8 },
				{ 0, 1580, 0 }, { 0, 1625, 0 }, { 0, 1676, 12 }, { 0, 1729, 0 }, { 0, 1839, 8 }, { 0, 1923, 16 }, { 0, 2002, 0 }, { 0, 2495, 0 },
				{ 1, 0, 0 }, { 1, 283, 0 }, { 1, 358, 12 }, { 1, 438, 4 }, { 1, 481, 4 }, { 1, 561, 16 }, { 1, 583, 16 }, { 1, 643, 0 },
				{ 1, 703, 16 }, { 1, 744, 16 }, { 1, 803, 4 }, { 1, 901, 16 }, { 1, 967, 16 }, { 1, 1064, 0 }, { 1, 1205, 0 }, { 1, 1274, 8 },
				{ 1, 1326, 0 }, { 1, 1407, 12 }, { 1, 1466, 0 }, { 1, 1665, 0 }, { 1, 1771, 12 }, { 1, 1787, 12 }, { 1, 1838, 0 }, { 1, 1867, 0 },
				{ 1, 1923, 12 }, { 1, 1937, 12 }, { 1, 1994, 0 }, { 1, 2495, 0 }, { 2, 0, 0 }, { 2, 176, 0 }, { 2, 286, 12 }, { 2, 324, 12 },
				{ 2, 407, 0 }, { 2, 436, 0 }, { 2, 501, 16 }, { 2, 563, 4 }, { 2, 613, 4 }, { 2, 707, 0 }, { 2, 1330, 0 }, { 2, 1442, 8 },
				{ 2, 1531, 16 }, { 2, 1557, 16 }, { 2, 1609, 4 }, { 2, 1632, 4 }, { 2, 1694, 12 }, { 2, 1747, 0 }, { 2, 1997, 0 }, { 2, 2054, 12 },
				{ 2, 2119, 12 }, { 2, 2188, 0 }, { 2, 2253, 0 }, { 2, 2308, 4 }, { 2, 2328, 4 }, { 2, 2406, 0 }, { 2, 2495, 0 }, { 3, 0, 0 },
				{ 3, 596, 0 }, { 3, 652, 16 }, { 3, 659, 16 }, { 3, 724, 4 }, { 3, 785, 12 }, { 3, 831, 12 }, { 3, 944, 0 }, { 3, 995, 16 },
				{ 3, 1028, 16 }, { 3, 1091, 0 }, { 3, 1424, 0 }, { 3, 1485, 12 }, { 3, 1494, 12 }, { 3, 1605, 0 }, { 3, 1643, 0 }, { 3, 1762, 16 },
				{ 3, 1777, 16 }, { 3, 1846, 4 }, { 3, 1853, 4 }, { 3, 1973, 0 }, { 3, 2495, 0 }
			};
			const Hill LAUNCH_LIFTS[] =
			{
				{ 0, 0, 0 }, { 0, 308, 0 }, { 0, 420, 50 }, { 0, 802, 50 }, { 0, 870, 84 }, { 0, 1158, 84 }, { 0, 1272, 48 }, { 0, 1626, 48 },
				{ 0, 1744, 104 }, { 0, 2136, 104 }, { 0, 2204, 140 }
			};
			const Hill GARDEN_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 115, 24 }, { 0, 194, 0 }, { 0, 1398, 0 }, { 0, 1454, 16 }, { 0, 1502, 16 }, { 0, 1556, 0 }, { 0, 1608, 0 },
				{ 0, 1655, 12 }, { 0, 1673, 12 }, { 0, 1754, 32 }, { 0, 1832, 12 }, { 0, 1880, 12 }, { 0, 1930, 0 }, { 0, 2495, 0 }, { 1, 0, 0 },
				{ 1, 140, 0 }, { 1, 196, 12 }, { 1, 244, 12 }, { 1, 272, 4 }, { 1, 342, 0 }, { 1, 500, 0 }, { 1, 600, 16 }, { 1, 648, 16 },
				{ 1, 702, 0 }, { 1, 754, 0 }, { 1, 795, 12 }, { 1, 868, 0 }, { 1, 2495, 0 }, { 2, 0, 0 }, { 2, 90, 0 }, { 2, 164, 16 },
				{ 2, 216, 16 }, { 2, 270, 0 }, { 2, 982, 0 }, { 2, 1020, 8 }, { 2, 1068, 8 }, { 2, 1102, 0 }, { 2, 1162, 0 }, { 2, 1188, 8 },
				{ 2, 1240, 8 }, { 2, 1270, 0 }, { 2, 1328, 16 }, { 2, 1376, 16 }, { 2, 1432, 0 }, { 2, 1480, 0 }, { 2, 1504, 4 }, { 2, 1556, 4 },
				{ 2, 1574, 0 }, { 2, 1814, 0 }, { 2, 1850, 8 }, { 2, 1898, 8 }, { 2, 1930, 0 }, { 2, 1998, 0 }, { 2, 2020, 4 }, { 2, 2072, 4 },
				{ 2, 2110, 0 }, { 2, 2170, 0 }, { 2, 2190, 4 }, { 2, 2238, 4 }, { 2, 2264, 12 }, { 2, 2312, 12 }, { 2, 2354, 0 }, { 2, 2495, 0 },
				{ 3, 0, 0 }, { 3, 50, 0 }, { 3, 78, 8 }, { 3, 130, 8 }, { 3, 184, 0 }, { 3, 386, 0 }, { 3, 425, 4 }, { 3, 476, 16 },
				{ 3, 524, 16 }, { 3, 580, 0 }, { 3, 628, 0 }, { 3, 659, 8 }, { 3, 713, 8 }, { 3, 758, 0 }, { 3, 922, 0 }, { 3, 959, 8 },
				{ 3, 1016, 24 }, { 3, 1064, 24 }, { 3, 1118, 8 }, { 3, 1170, 8 }, { 3, 1201, 0 }, { 3, 1754, 0 }, { 3, 1848, 20 }, { 3, 1896, 20 },
				{ 3, 1944, 12 }, { 3, 2027, 4 }, { 3, 2112, 16 }, { 3, 2155, 16 }, { 3, 2209, 0 }, { 3, 2262, 8 }, { 3, 2314, 8 }, { 3, 2386, 0 },
				{ 3, 2495, 0 }
			};
			const Hill GARDEN_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 41, 0 }, { 0, 90, 12 }, { 0, 149, 12 }, { 0, 200, 0 }, { 0, 1310, 0 }, { 0, 1420, 12 }, { 0, 1441, 12 },
				{ 0, 1555, 24 }, { 0, 1618, 0 }, { 0, 1664, 0 }, { 0, 1746, 16 }, { 0, 1775, 16 }, { 0, 1883, 0 }, { 0, 2495, 0 }, { 1, 0, 0 },
				{ 1, 95, 28 }, { 1, 152, 0 }, { 1, 519, 0 }, { 1, 635, 20 }, { 1, 742, 8 }, { 1, 744, 8 }, { 1, 819, 0 }, { 1, 866, 0 },
				{ 1, 945, 16 }, { 1, 999, 8 }, { 1, 1114, 28 }, { 1, 1134, 28 }, { 1, 1216, 0 }, { 1, 1430, 0 }, { 1, 1505, 12 }, { 1, 1521, 12 },
				{ 1, 1625, 0 }, { 1, 2229, 0 }, { 1, 2307, 4 }, { 1, 2420, 0 }, { 1, 2495, 0 }, { 2, 0, 0 }, { 2, 123, 0 }, { 2, 228, 8 },
				{ 2, 282, 28 }, { 2, 288, 28 }, { 2, 403, 0 }, { 2, 875, 0 }, { 2, 929, 16 }, { 2, 987, 0 }, { 2, 1258, 0 }, { 2, 1341, 28 },
				{ 2, 1442, 0 }, { 2, 1681, 0 }, { 2, 1768, 16 }, { 2, 1805, 16 }, { 2, 1876, 0 }, { 2, 2495, 0 }, { 3, 0, 0 }, { 3, 115, 20 },
				{ 3, 142, 20 }, { 3, 256, 0 }, { 3, 389, 0 }, { 3, 477, 24 }, { 3, 534, 0 }, { 3, 978, 0 }, { 3, 1055, 12 }, { 3, 1124, 12 },
				{ 3, 1189, 28 }, { 3, 1237, 0 }, { 3, 1807, 0 }, { 3, 1868, 8 }, { 3, 1925, 8 }, { 3, 2023, 24 }, { 3, 2089, 4 }, { 3, 2144, 24 },
				{ 3, 2244, 4 }, { 3, 2303, 4 }, { 3, 2413, 0 }, { 3, 2495, 0 }
			};
			const Hill GARDEN_LIFTS[] =
			{
				{ 0, 0, 60 }, { 0, 402, 60 }, { 0, 440, 36 }, { 0, 818, 36 }, { 0, 870, 0 }, { 0, 1626, 0 }, { 0, 1702, 48 }, { 0, 2068, 48 },
				{ 0, 2118, 78 }
			};
			const Hill HYDRO_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 78, 28 }, { 0, 130, 28 }, { 0, 184, 12 }, { 0, 232, 12 }, { 0, 306, 0 }, { 0, 556, 0 }, { 0, 612, 4 },
				{ 0, 660, 4 }, { 0, 678, 0 }, { 0, 1382, 0 }, { 0, 1432, 16 }, { 0, 1480, 16 }, { 0, 1529, 0 }, { 0, 1578, 4 }, { 0, 1671, 20 },
				{ 0, 1828, 4 }, { 0, 1880, 4 }, { 0, 1934, 0 }, { 0, 2079, 0 }, { 1, 0, 0 }, { 1, 506, 0 }, { 1, 600, 20 }, { 1, 648, 20 },
				{ 1, 702, 8 }, { 1, 754, 8 }, { 1, 822, 20 }, { 1, 902, 0 }, { 1, 1206, 0 }, { 1, 1241, 12 }, { 1, 1290, 0 }, { 1, 1366, 20 },
				{ 1, 1424, 0 }, { 1, 1632, 0 }, { 1, 1672, 4 }, { 1, 1780, 4 }, { 1, 1824, 0 }, { 1, 2079, 0 }, { 2, 0, 0 }, { 2, 90, 0 },
				{ 2, 108, 4 }, { 2, 160, 4 }, { 2, 184, 0 }, { 2, 566, 0 }, { 2, 622, 16 }, { 2, 670, 16 }, { 2, 733, 4 }, { 2, 782, 20 },
				{ 2, 879, 0 }, { 2, 948, 0 }, { 2, 1006, 20 }, { 2, 1058, 20 }, { 2, 1115, 0 }, { 2, 2079, 0 }, { 3, 0, 0 }, { 3, 10, 0 },
				{ 3, 78, 12 }, { 3, 130, 12 }, { 3, 184, 0 }, { 3, 232, 0 }, { 3, 288, 12 }, { 3, 446, 0 }, { 3, 506, 0 }, { 3, 600, 20 },
				{ 3, 648, 20 }, { 3, 702, 4 }, { 3, 754, 4 }, { 3, 811, 20 }, { 3, 863, 8 }, { 3, 937, 24 }, { 3, 981, 24 }, { 3, 1098, 0 },
				{ 3, 1166, 0 }, { 3, 1197, 8 }, { 3, 1296, 16 }, { 3, 1414, 8 }, { 3, 1466, 8 }, { 3, 1514, 0 }, { 3, 1582, 0 }, { 3, 1672, 12 },
				{ 3, 1735, 12 }, { 3, 1785, 28 }, { 3, 1848, 8 }, { 3, 1896, 8 }, { 3, 1990, 0 }, { 3, 2079, 0 }
			};
			const Hill HYDRO_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 89, 16 }, { 0, 172, 0 }, { 0, 383, 0 }, { 0, 458, 16 }, { 0, 490, 16 }, { 0, 551, 4 }, { 0, 606, 20 },
				{ 0, 608, 20 }, { 0, 715, 0 }, { 0, 1398, 0 }, { 0, 1503, 20 }, { 0, 1606, 0 }, { 0, 1627, 0 }, { 0, 1733, 24 }, { 0, 1797, 24 },
				{ 0, 1849, 0 }, { 0, 1889, 0 }, { 0, 1965, 12 }, { 0, 2079, 12 }, { 1, 0, 0 }, { 1, 10, 0 }, { 1, 82, 12 }, { 1, 158, 20 },
				{ 1, 213, 20 }, { 1, 323, 0 }, { 1, 565, 0 }, { 1, 668, 24 }, { 1, 783, 12 }, { 1, 809, 12 }, { 1, 875, 0 }, { 1, 1284, 0 },
				{ 1, 1361, 16 }, { 1, 1415, 16 }, { 1, 1485, 4 }, { 1, 1542, 0 }, { 1, 1636, 0 }, { 1, 1754, 12 }, { 1, 1865, 0 }, { 1, 2079, 0 },
				{ 2, 0, 0 }, { 2, 426, 0 }, { 2, 477, 20 }, { 2, 577, 0 }, { 2, 628, 0 }, { 2, 713, 24 }, { 2, 769, 0 }, { 2, 879, 12 },
				{ 2, 904, 12 }, { 2, 1019, 0 }, { 2, 1950, 0 }, { 2, 2017, 20 }, { 2, 2079, 0 }, { 3, 0, 0 }, { 3, 60, 12 }, { 3, 121, 12 },
				{ 3, 175, 0 }, { 3, 265, 24 }, { 3, 335, 24 }, { 3, 400, 0 }, { 3, 604, 0 }, { 3, 698, 16 }, { 3, 702, 16 }, { 3, 800, 8 },
				{ 3, 860, 0 }, { 3, 927, 20 }, { 3, 1026, 0 }, { 3, 1262, 0 }, { 3, 1363, 20 }, { 3, 1382, 20 }, { 3, 1464, 0 }, { 3, 1614, 0 },
				{ 3, 1703, 8 }, { 3, 1750, 8 }, { 3, 1865, 20 }, { 3, 1929, 0 }, { 3, 2079, 0 }
			};
			const Hill HYDRO_LIFTS[] =
			{
				{ 0, 0, 100 }, { 0, 366, 100 }, { 0, 454, 50 }, { 0, 802, 50 }, { 0, 910, 0 }, { 0, 1230, 0 }, { 0, 1266, 18 }, { 0, 1624, 18 },
				{ 0, 1676, 48 }
			};

			// The whole island: snow on its mountain, a temple, dunes and a launch pad, and caves with lava, lakes and a power plant below

			const Room ISLAND_ROOMS[] =
			{
				{ "Cloud Shrine", "at", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Snowy Peak", "on", true, Ground::SNOW },
				{ "Pine Grove", "in", true, Ground::SNOW },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Telescope", "at", true, Ground::PLAIN },
				{ "Tower", "on", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Fountain", "at", true, Ground::PLAIN },
				{ "Garden", "in", true, Ground::PLAIN },
				{ "Orchard", "in", true, Ground::PLAIN },
				{ "Marble Hall", "in", true, Ground::PLAIN },
				{ "Security Room", "in", true, Ground::PLAIN },
				{ "Front Gate", "at", true, Ground::PLAIN },
				{ "Hangar", "in", true, Ground::PLAIN },
				{ "Launch Pad", "on", true, Ground::PLAIN },
				{ "Great Basin", "in", true, Ground::PLAIN },
				{ "Mosaic Room", "in", true, Ground::PLAIN },
				{ "Crystal Hall", "in", true, Ground::ICE },
				{ "Column Room", "in", true, Ground::PLAIN },
				{ "Throne Room", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Bunk Room", "in", true, Ground::PLAIN },
				{ "Pipe Works", "in", true, Ground::PLAIN },
				{ "Sunken Temple", "in", true, Ground::PLAIN },
				{ "Lake Cave", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Crystal Cave", "in", true, Ground::PLAIN },
				{ "Lava Chamber", "in", true, Ground::PLAIN },
				{ "Sand Cellar", "in", true, Ground::PLAIN },
				{ "Power Plant", "in", true, Ground::PLAIN },
				{ "Sub Dock", "at", true, Ground::PLAIN }
			};
			const Platform ISLAND_PLATFORMS[] =
			{
				{ 0, 14, 100, 96, true },
				{ 2, 206, 108, 86, true },
				{ 2, 338, 64, 70, true },
				{ 3, 14, 84, 86, true },
				{ 5, 93, 92, 74, true },
				{ 6, 251, 84, 80, true },
				{ 8, 180, 84, 72, true },
				{ 9, 310, 92, 80, true },
				{ 9, 234, 56, 82, true },
				{ 10, 237, 84, 84, true },
				{ 10, 338, 64, 70, true },
				{ 12, 14, 84, 72, true },
				{ 13, 100, 84, 84, true },
				{ 14, 228, 92, 86, true },
				{ 15, 253, 76, 92, true },
				{ 15, 346, 56, 76, true },
				{ 16, 224, 84, 80, true },
				{ 18, 318, 84, 86, true },
				{ 19, 147, 92, 86, true },
				{ 20, 170, 92, 80, true },
				{ 22, 210, 92, 92, true },
				{ 23, 302, 100, 92, true },
				{ 24, 162, 76, 80, true },
				{ 24, 333, 56, 64, true },
				{ 25, 88, 84, 84, true },
				{ 27, 14, 84, 92, true },
				{ 28, 213, 84, 78, true },
				{ 29, 310, 92, 78, true },
				{ 29, 225, 56, 76, true },
				{ 30, 318, 84, 92, true },
				{ 31, 120, 84, 98, true },
				{ 31, 14, 64, 76, true }
			};
			const Shaft ISLAND_SHAFTS[] =
			{
				{ 1, at(0, 200), at(0, 150) },
				{ 1, at(2, 60), at(2, 120) },
				{ 1, at(5, 330), at(5, 60) },
				{ 1, at(6, 60), at(6, 120) },
				{ 2, at(0, 60), at(0, 120) },
				{ 2, at(3, 60), at(3, 110) },
				{ 2, at(4, 200), at(4, 300) },
				{ 2, at(7, 60), at(7, 120) },
				{ 3, at(0, 60), at(0, 120) },
				{ 3, at(1, 330), at(1, 270) },
				{ 3, at(3, 60), at(3, 110) },
				{ 3, at(4, 60), at(4, 120) },
				{ 3, at(6, 330), at(6, 270) },
				{ 3, at(7, 330), at(7, 250) }
			};
			const Station ISLAND_STATIONS[] =
			{
				{ 6, at(6, 285), 80, Work::PUMP, "Pump up the balloon" },
				{ 10, at(2, 208), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 31, at(7, 162), 98, Work::STEER, "Steer the submarine" },
				{ 5, at(5, 254), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 22, at(6, 248), 92, Work::REELS, "Try the slot machine" },
				{ 19, at(3, 201), 86, Work::BULBS, "Change the light bulbs" },
				{ 9, at(1, 356), 80, Work::WATER, "Water the flowers" },
				{ 18, at(2, 360), 86, Work::CUT, "Cut the ice cream" },
				{ 27, at(3, 56), 92, Work::BELLOWS, "Air the cave" },
				{ 17, at(1, 218), FLOOR_Y, Work::WIPE, "Clean the mosaic" },
				{ 29, at(5, 182), FLOOR_Y, Work::SORT, "Sort the treasures" },
				{ 25, at(1, 208), FLOOR_Y, Work::MIX, "Mix the lake's water" },
				{ 15, at(7, 283), 92, Work::BOLTS, "Tighten the rocket's bolts" },
				{ 23, at(7, 360), 92, Work::OIL, "Oil the valves" },
				{ 20, at(4, 224), 80, Work::DIAL, "Open the king's chest" },
				{ 28, at(4, 182), FLOOR_Y, Work::STIR, "Stir the lava" },
				{ 13, at(5, 208), FLOOR_Y, Work::CARD, "Show the ticket" },
				{ 30, at(6, 360), 92, Work::WIRES, "Connect the cables" },
				{ 2, at(2, 268), 86, Work::SHOOT, "Shoot down the balloons" },
				{ 24, at(0, 208), 80, Work::CODE, "Press the old buttons" },
				{ 5, at(5, 147), 74, Work::ANTENNA, "Point the antenna" },
				{ 3, at(3, 48), 86, Work::TUNE, "Repeat the birds' tune" },
				{ 14, at(6, 282), 86, Work::WEIGH, "Weigh the cargo" },
				{ 16, at(0, 266), 80, Work::MARBLE, "Guide the marble" },
				{ 0, at(0, 242), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 3, at(3, 208), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 15, at(7, 206), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 17, at(1, 368), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 22, at(6, 368), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 28, at(4, 312), FLOOR_Y, Work::LOAD, "Load the data" }
			};
			const Vent ISLAND_VENTS[] =
			{
				{ 9, at(1, 208), 1 },
				{ 18, at(2, 208), 2 },
				{ 25, at(1, 104), 0 },
				{ 5, at(5, 136), 4 },
				{ 12, at(4, 34), 5 },
				{ 20, at(4, 284), 3 },
				{ 14, at(6, 312), 7 },
				{ 23, at(7, 154), 8 },
				{ 29, at(5, 104), 6 },
				{ 2, at(2, 230), 10 },
				{ 19, at(3, 220), 11 },
				{ 30, at(6, 104), 9 }
			};
			const Wall ISLAND_WALLS[] =
			{
				{ 1, 4 },
				{ 2, 4 },
				{ 3, 5 },
				{ 1, 6 },
				{ 2, 1 }
			};
			const Ride ISLAND_RIDES[] =
			{
				{ RideKind::DRAFT, false, 4, { { at(0, 300), down(3, FLOOR_Y) }, { at(0, 300), down(1, 80) }, { at(0, 330), down(1, 60) }, { at(0, 340), down(1, FLOOR_Y) } } },
				{ RideKind::ZIPLINE, false, 4, { { at(0, 300), down(0, FLOOR_Y) }, { at(0, 300), down(0, 62) }, { at(2, 40), down(0, 100) }, { at(2, 40), down(0, FLOOR_Y) } } },
				{ RideKind::CANNON, false, 5, { { at(4, 130), down(1, FLOOR_Y) }, { at(4, 130), down(0, 40) }, { at(4, 60), down(0, 12) }, { at(3, 376), down(0, 50) }, { at(3, 376), down(0, FLOOR_Y) } } },
				{ RideKind::ZIPLINE, false, 4, { { at(6, 372), down(0, FLOOR_Y) }, { at(6, 372), down(0, 60) }, { at(7, 130), down(1, 90) }, { at(7, 130), down(1, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(3, 340), down(3, FLOOR_Y) }, { at(3, 340), down(1, FLOOR_Y) } } },
				{ RideKind::TUBE, true, 4, { { at(4, 372), down(2, FLOOR_Y) }, { at(4, 372), down(2, 56) }, { at(6, 50), down(2, 56) }, { at(6, 50), down(2, FLOOR_Y) } } },
				{ RideKind::TUBE, true, 4, { { at(1, 372), down(3, FLOOR_Y) }, { at(1, 372), down(3, 56) }, { at(3, 190), down(3, 56) }, { at(3, 190), down(3, FLOOR_Y) } } },
				{ RideKind::SLIDE, false, 4, { { at(1, 40), down(1, FLOOR_Y) }, { at(1, 110), down(1, FLOOR_Y) }, { at(1, 300), down(2, FLOOR_Y) }, { at(2, 60), down(2, FLOOR_Y) } } }
			};
			const Hill ISLAND_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 16, 4 }, { 0, 64, 4 }, { 0, 120, 0 }, { 0, 982, 0 }, { 0, 1036, 20 }, { 0, 1088, 20 }, { 0, 1133, 4 },
				{ 0, 1190, 4 }, { 0, 1238, 20 }, { 0, 1329, 0 }, { 0, 1348, 0 }, { 0, 1432, 16 }, { 0, 1480, 16 }, { 0, 1508, 12 }, { 0, 1590, 0 },
				{ 0, 2170, 0 }, { 0, 2190, 4 }, { 0, 2242, 4 }, { 0, 2264, 0 }, { 0, 2646, 0 }, { 0, 2702, 20 }, { 0, 2750, 20 }, { 0, 2834, 0 },
				{ 0, 3327, 0 }, { 1, 0, 0 }, { 1, 650, 0 }, { 1, 714, 24 }, { 1, 862, 0 }, { 1, 922, 0 }, { 1, 1016, 16 }, { 1, 1064, 16 },
				{ 1, 1117, 4 }, { 1, 1278, 0 }, { 1, 1622, 0 }, { 1, 1672, 12 }, { 1, 1724, 12 }, { 1, 1760, 0 }, { 1, 1994, 0 }, { 1, 2047, 20 },
				{ 1, 2161, 4 }, { 1, 2264, 16 }, { 1, 2312, 16 }, { 1, 2380, 0 }, { 1, 2586, 0 }, { 1, 2627, 12 }, { 1, 2659, 12 }, { 1, 2680, 4 },
				{ 1, 2728, 4 }, { 1, 2782, 16 }, { 1, 2834, 16 }, { 1, 2891, 0 }, { 1, 3076, 0 }, { 1, 3126, 12 }, { 1, 3174, 12 }, { 1, 3223, 4 },
				{ 1, 3327, 4 }, { 2, 0, 0 }, { 2, 150, 0 }, { 2, 193, 16 }, { 2, 267, 0 }, { 2, 369, 0 }, { 2, 474, 28 }, { 2, 522, 28 },
				{ 2, 577, 8 }, { 2, 656, 0 }, { 2, 926, 0 }, { 2, 1014, 20 }, { 2, 1066, 20 }, { 2, 1110, 4 }, { 2, 1160, 20 }, { 2, 1278, 0 },
				{ 2, 1388, 0 }, { 2, 1442, 16 }, { 2, 1494, 16 }, { 2, 1550, 0 }, { 2, 1894, 0 }, { 2, 1922, 8 }, { 2, 1974, 8 }, { 2, 2002, 0 },
				{ 2, 2580, 0 }, { 2, 2632, 16 }, { 2, 2680, 16 }, { 2, 2736, 0 }, { 2, 3002, 0 }, { 2, 3040, 12 }, { 2, 3092, 12 }, { 2, 3132, 0 },
				{ 2, 3327, 0 }, { 3, 0, 0 }, { 3, 90, 0 }, { 3, 156, 24 }, { 3, 266, 0 }, { 3, 334, 0 }, { 3, 381, 16 }, { 3, 494, 4 },
				{ 3, 546, 4 }, { 3, 600, 20 }, { 3, 648, 20 }, { 3, 716, 0 }, { 3, 1754, 0 }, { 3, 1848, 28 }, { 3, 1896, 28 }, { 3, 1952, 8 },
				{ 3, 2000, 8 }, { 3, 2056, 20 }, { 3, 2100, 20 }, { 3, 2158, 4 }, { 3, 2210, 4 }, { 3, 2264, 24 }, { 3, 2312, 24 }, { 3, 2359, 12 },
				{ 3, 2415, 28 }, { 3, 2474, 12 }, { 3, 2574, 0 }, { 3, 2626, 0 }, { 3, 2680, 20 }, { 3, 2728, 20 }, { 3, 2796, 0 }, { 3, 2856, 0 },
				{ 3, 2888, 12 }, { 3, 2929, 12 }, { 3, 3045, 0 }, { 3, 3138, 12 }, { 3, 3165, 12 }, { 3, 3212, 0 }, { 3, 3327, 0 }
			};
			const Hill ISLAND_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 79, 12 }, { 0, 105, 12 }, { 0, 154, 0 }, { 0, 944, 0 }, { 0, 1014, 12 }, { 0, 1105, 24 }, { 0, 1176, 0 },
				{ 0, 1267, 12 }, { 0, 1362, 0 }, { 0, 1426, 24 }, { 0, 1458, 24 }, { 0, 1508, 12 }, { 0, 1596, 0 }, { 0, 2062, 0 }, { 0, 2158, 12 },
				{ 0, 2184, 12 }, { 0, 2251, 4 }, { 0, 2297, 4 }, { 0, 2352, 20 }, { 0, 2449, 0 }, { 0, 2473, 0 }, { 0, 2580, 24 }, { 0, 2629, 0 },
				{ 0, 3327, 0 }, { 1, 0, 0 }, { 1, 551, 0 }, { 1, 639, 20 }, { 1, 707, 20 }, { 1, 811, 0 }, { 1, 996, 0 }, { 1, 1077, 24 },
				{ 1, 1104, 24 }, { 1, 1169, 4 }, { 1, 1232, 8 }, { 1, 1295, 8 }, { 1, 1392, 24 }, { 1, 1396, 24 }, { 1, 1458, 0 }, { 1, 1901, 0 },
				{ 1, 1965, 12 }, { 1, 2080, 0 }, { 1, 2193, 0 }, { 1, 2302, 20 }, { 1, 2313, 20 }, { 1, 2361, 0 }, { 1, 2712, 0 }, { 1, 2762, 20 },
				{ 1, 2810, 4 }, { 1, 2925, 0 }, { 1, 3089, 0 }, { 1, 3204, 24 }, { 1, 3327, 0 }, { 2, 0, 0 }, { 2, 139, 0 }, { 2, 197, 4 },
				{ 2, 272, 0 }, { 2, 309, 0 }, { 2, 426, 8 }, { 2, 513, 0 }, { 2, 926, 0 }, { 2, 1028, 12 }, { 2, 1143, 4 }, { 2, 1199, 24 },
				{ 2, 1262, 0 }, { 2, 1605, 0 }, { 2, 1670, 12 }, { 2, 1764, 0 }, { 2, 2598, 0 }, { 2, 2660, 24 }, { 2, 2705, 24 }, { 2, 2756, 0 },
				{ 2, 2839, 20 }, { 2, 2918, 0 }, { 2, 3060, 0 }, { 2, 3130, 24 }, { 2, 3220, 0 }, { 2, 3327, 0 }, { 3, 0, 0 }, { 3, 378, 0 },
				{ 3, 495, 12 }, { 3, 549, 12 }, { 3, 609, 4 }, { 3, 660, 0 }, { 3, 1856, 0 }, { 3, 1935, 12 }, { 3, 2051, 0 }, { 3, 2158, 20 },
				{ 3, 2278, 0 }, { 3, 2311, 0 }, { 3, 2409, 20 }, { 3, 2434, 20 }, { 3, 2489, 0 }, { 3, 2508, 0 }, { 3, 2567, 24 }, { 3, 2680, 0 },
				{ 3, 2942, 0 }, { 3, 3027, 24 }, { 3, 3111, 0 }, { 3, 3327, 0 }
			};
			const Hill ISLAND_LIFTS[] =
			{
				{ 0, 0, 150 }, { 0, 366, 150 }, { 0, 520, 96 }, { 0, 800, 96 }, { 0, 900, 120 }, { 0, 1500, 120 }, { 0, 1660, 40 }, { 0, 2050, 40 },
				{ 0, 2180, 84 }, { 0, 2560, 84 }, { 0, 2700, 30 }, { 0, 3327, 30 }
			};

			// Mossy ruins, caves with dripstones, and labs somebody has built in between, around one tall shaft. Inspired by Sector 6 of Metroid Fusion, with a layout and art of its own.
			// The moss glows for a while where somebody has walked. Idea by heccfluffin
			const Room DEPTHS_ROOMS[] =
			{
				{ "Docking Bay", "in", true, Ground::PLAIN },
				{ "Moss Gallery", "in", true, Ground::SNOW },
				{ "Spore Garden", "in", true, Ground::SNOW },
				{ "Shaft Head", "at", true, Ground::SNOW },
				{ "Night Grove", "in", true, Ground::SNOW },
				{ "Watch Post", "at", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Pod Room", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Greenhouse", "in", true, Ground::SNOW },
				{ "Test Chamber", "in", true, Ground::PLAIN },
				{ "Drip Cave", "in", true, Ground::PLAIN },
				{ "Crystal Cave", "in", true, Ground::PLAIN },
				{ "Old Temple", "in", true, Ground::SNOW },
				{ "Relic Room", "in", true, Ground::SNOW },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Control Room", "in", true, Ground::PLAIN },
				{ "Deep Hollow", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Slime Lab", "in", true, Ground::PLAIN },
				{ nullptr, nullptr, false, Ground::PLAIN },
				{ "Serum Lab", "in", true, Ground::PLAIN },
				{ "Old Tunnel", "in", true, Ground::PLAIN },
				{ "Storage Room", "in", true, Ground::PLAIN },
				{ "Echo Tunnel", "in", true, Ground::PLAIN },
				{ "Reactor Room", "in", true, Ground::PLAIN },
				{ "Shaft Floor", "at", true, Ground::PLAIN },
				{ "Still Lake", "at", true, Ground::PLAIN },
				{ "Stone Chamber", "in", true, Ground::PLAIN }
			};
			const Platform DEPTHS_PLATFORMS[] =
			{
				{ 1, 242, 96, 84, true },
				{ 5, 242, 96, 84, true },
				{ 11, 190, 96, 84, true },
				{ 17, 182, 96, 84, true }
			};
			const Shaft DEPTHS_SHAFTS[] =
			{
				{ 1, at(1, 60), at(1, 110) },
				{ 2, at(1, 60), at(1, 110) },
				{ 1, at(4, 356), at(4, 300) },
				{ 1, at(5, 60), at(5, 110) },
				{ 2, at(5, 356), at(5, 300) },
				{ 3, at(0, 60), at(0, 110) },
				{ 4, at(0, 356), at(0, 300) },
				{ 3, at(2, 60), at(2, 110) },
				{ 4, at(2, 356), at(2, 300) },
				{ 4, at(4, 60), at(4, 110) },
				{ 4, at(5, 356), at(5, 300) },
				{ 3, at(5, 60), at(5, 110) }
			};
			const Station DEPTHS_STATIONS[] =
			{
				{ 28, at(4, 378), FLOOR_Y, Work::PUMP, "Pump out the lake" },
				{ 10, at(4, 46), FLOOR_Y, Work::FEED, "Feed the Flickies" },
				{ 0, at(0, 54), FLOOR_Y, Work::STEER, "Set the drone's course" },
				{ 17, at(5, 308), FLOOR_Y, Work::PHONE, "Answer the phone" },
				{ 15, at(3, 224), FLOOR_Y, Work::REELS, "Try the old machine" },
				{ 1, at(1, 290), 84, Work::BULBS, "Change the light bulbs" },
				{ 2, at(2, 368), FLOOR_Y, Work::WATER, "Water the giant fern" },
				{ 4, at(4, 214), FLOOR_Y, Work::CUT, "Cut the mushrooms" },
				{ 25, at(1, 162), FLOOR_Y, Work::BELLOWS, "Air out the tunnel" },
				{ 14, at(2, 380), FLOOR_Y, Work::WIPE, "Polish Robotnik's picture" },
				{ 24, at(0, 198), FLOOR_Y, Work::SORT, "Sort the samples" },
				{ 22, at(4, 242), FLOOR_Y, Work::MIX, "Mix the serum" },
				{ 3, at(3, 380), FLOOR_Y, Work::BOLTS, "Tighten the lift's bolts" },
				{ 27, at(3, 36), FLOOR_Y, Work::OIL, "Oil the lift" },
				{ 29, at(5, 202), FLOOR_Y, Work::DIAL, "Open the stone door" },
				{ 20, at(2, 238), FLOOR_Y, Work::STIR, "Stir the slime" },
				{ 11, at(5, 176), FLOOR_Y, Work::CARD, "Show the pass" },
				{ 26, at(2, 200), FLOOR_Y, Work::WIRES, "Connect the cables" },
				{ 5, at(5, 290), 84, Work::SHOOT, "Test the cannons" },
				{ 11, at(5, 238), 84, Work::CODE, "Enter the code" },
				{ 5, at(5, 372), FLOOR_Y, Work::ANTENNA, "Point the antenna" },
				{ 13, at(1, 178), FLOOR_Y, Work::TUNE, "Repeat the crystals' tune" },
				{ 18, at(0, 138), FLOOR_Y, Work::WEIGH, "Weigh the stones" },
				{ 23, at(5, 138), FLOOR_Y, Work::MARBLE, "Guide the marble" },
				{ 7, at(1, 240), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 2, at(2, 38), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 17, at(5, 230), 84, Work::LOAD, "Load the data" },
				{ 20, at(2, 176), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 12, at(0, 380), FLOOR_Y, Work::LOAD, "Load the data" },
				{ 29, at(5, 48), FLOOR_Y, Work::LOAD, "Load the data" }
			};
			const Vent DEPTHS_VENTS[] =
			{
				{ 0, at(0, 216), 1 },
				{ 18, at(0, 218), 2 },
				{ 25, at(1, 38), 0 },
				{ 4, at(4, 122), 4 },
				{ 17, at(5, 258), 5 },
				{ 23, at(5, 218), 3 },
				{ 10, at(4, 202), 7 },
				{ 15, at(3, 36), 8 },
				{ 22, at(4, 376), 6 },
				{ 1, at(1, 380), 10 },
				{ 20, at(2, 116), 11 },
				{ 28, at(4, 212), 9 }
			};
			const Ride DEPTHS_RIDES[] =
			{
				{ RideKind::LIFT, true, 2, { { at(3, 110), down(2, FLOOR_Y) }, { at(3, 110), down(0, FLOOR_Y) } } },
				{ RideKind::LIFT, true, 2, { { at(3, 300), down(4, FLOOR_Y) }, { at(3, 300), down(2, FLOOR_Y) } } },
				{ RideKind::TUBE, true, 4, { { at(3, 384), down(2, FLOOR_Y) }, { at(3, 384), down(2, 56) }, { at(5, 40), down(2, 56) }, { at(5, 40), down(2, FLOOR_Y) } } },
				{ RideKind::SLIDE, false, 4, { { at(0, 380), down(0, FLOOR_Y) }, { at(0, 330), down(0, FLOOR_Y) }, { at(0, 130), down(2, FLOOR_Y - 32) }, { at(0, 84), down(2, FLOOR_Y) } } },
				{ RideKind::DRAFT, false, 4, { { at(1, 300), down(4, FLOOR_Y) }, { at(1, 300), down(2, 80) }, { at(1, 330), down(2, 60) }, { at(1, 340), down(2, FLOOR_Y) } } }
			};
			const Hill DEPTHS_HILLS[] =
			{
				{ 0, 0, 0 }, { 0, 4, 0 }, { 0, 412, 0 }, { 0, 456, 16 }, { 0, 626, 16 }, { 0, 654, 14 }, { 0, 774, 14 }, { 0, 872, 16 },
				{ 0, 992, 16 }, { 0, 1020, 0 }, { 0, 1190, 0 }, { 0, 1288, 0 }, { 0, 1384, 0 }, { 0, 1412, 14 }, { 0, 1582, 14 }, { 0, 1610, 28 },
				{ 0, 1633, 28 }, { 0, 1704, 0 }, { 0, 1800, 0 }, { 0, 1828, 14 }, { 0, 1948, 14 }, { 0, 1976, 0 }, { 0, 2049, 0 }, { 0, 2084, 0 },
				{ 0, 2492, 0 }, { 0, 2495, 0 }, { 1, 0, 0 }, { 1, 4, 0 }, { 1, 412, 0 }, { 1, 420, 0 }, { 1, 828, 0 }, { 1, 836, 0 },
				{ 1, 1244, 0 }, { 1, 1252, 0 }, { 1, 1660, 0 }, { 1, 1704, 16 }, { 1, 1874, 16 }, { 1, 1902, 28 }, { 1, 2022, 28 }, { 1, 2084, 0 },
				{ 1, 2492, 0 }, { 1, 2495, 0 }, { 2, 0, 0 }, { 2, 40, 28 }, { 2, 190, 28 }, { 2, 218, 14 }, { 2, 314, 14 }, { 2, 342, 0 },
				{ 2, 385, 0 }, { 2, 456, 16 }, { 2, 552, 16 }, { 2, 580, 28 }, { 2, 730, 28 }, { 2, 758, 14 }, { 2, 801, 14 }, { 2, 872, 0 },
				{ 2, 968, 0 }, { 2, 996, 14 }, { 2, 1166, 14 }, { 2, 1194, 0 }, { 2, 1217, 0 }, { 2, 1288, 0 }, { 2, 1384, 0 }, { 2, 1412, 14 },
				{ 2, 1532, 14 }, { 2, 1560, 0 }, { 2, 1633, 0 }, { 2, 1668, 0 }, { 2, 2076, 0 }, { 2, 2084, 0 }, { 2, 2492, 0 }, { 2, 2495, 0 },
				{ 3, 0, 0 }, { 3, 40, 16 }, { 3, 210, 16 }, { 3, 238, 14 }, { 3, 334, 14 }, { 3, 362, 0 }, { 3, 385, 0 }, { 3, 420, 0 },
				{ 3, 828, 0 }, { 3, 836, 0 }, { 3, 1244, 0 }, { 3, 1252, 0 }, { 3, 1660, 0 }, { 3, 1668, 0 }, { 3, 2076, 0 }, { 3, 2120, 0 },
				{ 3, 2270, 0 }, { 3, 2298, 28 }, { 3, 2394, 28 }, { 3, 2422, 14 }, { 3, 2465, 14 }, { 3, 2495, 0 }, { 4, 0, 0 }, { 4, 4, 0 },
				{ 4, 412, 0 }, { 4, 456, 0 }, { 4, 552, 0 }, { 4, 580, 14 }, { 4, 676, 14 }, { 4, 704, 28 }, { 4, 801, 28 }, { 4, 836, 0 },
				{ 4, 1244, 0 }, { 4, 1288, 28 }, { 4, 1408, 28 }, { 4, 1436, 14 }, { 4, 1556, 14 }, { 4, 1584, 0 }, { 4, 1633, 0 }, { 4, 1704, 0 },
				{ 4, 1874, 0 }, { 4, 1902, 28 }, { 4, 2022, 28 }, { 4, 2120, 16 }, { 4, 2270, 16 }, { 4, 2298, 0 }, { 4, 2418, 0 }, { 4, 2446, 14 },
				{ 4, 2465, 14 }, { 4, 2495, 0 }
			};
			const Hill DEPTHS_ROOFS[] =
			{
				{ 0, 0, 0 }, { 0, 4, 0 }, { 0, 412, 0 }, { 0, 456, 0 }, { 0, 576, 0 }, { 0, 604, 14 }, { 0, 774, 14 }, { 0, 872, 0 },
				{ 0, 1022, 0 }, { 0, 1050, 14 }, { 0, 1217, 14 }, { 0, 1288, 0 }, { 0, 1384, 0 }, { 0, 1412, 14 }, { 0, 1532, 14 }, { 0, 1560, 0 },
				{ 0, 1633, 0 }, { 0, 1704, 16 }, { 0, 1824, 16 }, { 0, 1852, 14 }, { 0, 2022, 14 }, { 0, 2084, 0 }, { 0, 2492, 0 }, { 0, 2495, 0 },
				{ 1, 0, 0 }, { 1, 4, 0 }, { 1, 412, 0 }, { 1, 420, 0 }, { 1, 828, 0 }, { 1, 836, 0 }, { 1, 1244, 0 }, { 1, 1252, 0 },
				{ 1, 1660, 0 }, { 1, 1704, 16 }, { 1, 1824, 16 }, { 1, 1852, 14 }, { 1, 1972, 14 }, { 1, 2000, 0 }, { 1, 2049, 0 }, { 1, 2084, 0 },
				{ 1, 2492, 0 }, { 1, 2495, 0 }, { 2, 0, 0 }, { 2, 40, 28 }, { 2, 160, 28 }, { 2, 188, 0 }, { 2, 308, 0 }, { 2, 336, 28 },
				{ 2, 385, 28 }, { 2, 456, 16 }, { 2, 552, 16 }, { 2, 580, 0 }, { 2, 676, 0 }, { 2, 704, 14 }, { 2, 801, 14 }, { 2, 872, 16 },
				{ 2, 1022, 16 }, { 2, 1050, 0 }, { 2, 1217, 0 }, { 2, 1288, 0 }, { 2, 1384, 0 }, { 2, 1412, 14 }, { 2, 1532, 14 }, { 2, 1560, 0 },
				{ 2, 1633, 0 }, { 2, 1668, 0 }, { 2, 2076, 0 }, { 2, 2084, 0 }, { 2, 2492, 0 }, { 2, 2495, 0 }, { 3, 0, 0 }, { 3, 40, 0 },
				{ 3, 160, 0 }, { 3, 188, 14 }, { 3, 284, 14 }, { 3, 312, 28 }, { 3, 385, 28 }, { 3, 420, 0 }, { 3, 828, 0 }, { 3, 836, 0 },
				{ 3, 1244, 0 }, { 3, 1252, 0 }, { 3, 1660, 0 }, { 3, 1668, 0 }, { 3, 2076, 0 }, { 3, 2120, 0 }, { 3, 2216, 0 }, { 3, 2244, 14 },
				{ 3, 2364, 14 }, { 3, 2392, 28 }, { 3, 2465, 28 }, { 3, 2495, 0 }, { 4, 0, 0 }, { 4, 4, 0 }, { 4, 412, 0 }, { 4, 456, 0 },
				{ 4, 606, 0 }, { 4, 634, 14 }, { 4, 801, 14 }, { 4, 836, 0 }, { 4, 1244, 0 }, { 4, 1288, 28 }, { 4, 1408, 28 }, { 4, 1436, 0 },
				{ 4, 1532, 0 }, { 4, 1560, 28 }, { 4, 1633, 28 }, { 4, 1704, 0 }, { 4, 1800, 0 }, { 4, 1828, 14 }, { 4, 1998, 14 }, { 4, 2026, 0 },
				{ 4, 2049, 0 }, { 4, 2120, 0 }, { 4, 2216, 0 }, { 4, 2244, 14 }, { 4, 2414, 14 }, { 4, 2442, 28 }, { 4, 2465, 28 }, { 4, 2495, 0 }
			};
			const Hill DEPTHS_LIFTS[] =	{ { 0, 0, 0 } };

			const Map MAPS[NUM_MAPS] =
			{
				{
					"Egg Carrier",
					"One huge airship. Choose where you start!",
					3, 8, SHIP_ROOMS, LIST(SHIP_PLATFORMS), LIST(SHIP_SHAFTS), LIST(SHIP_STATIONS), LIST(SHIP_VENTS), { nullptr, 0 }, { nullptr, 0 }, LIST(SHIP_RIDES), LIST(SHIP_HILLS), LIST(SHIP_ROOFS), LIST(SHIP_LIFTS), 0xec7f36,
					4, at(4, 208),
					{ 22, 10, 1 }, { at(6, 292), at(2, 370), at(1, 380) }, 23, at(7, 36),
					1.0f, 3,
					"ship", "engine",
					"All the work is done, and the ship arrives in one piece!",
					"Everything's broken! The ship turns around, to the Death Egg...",
					"The engine! Everyone out! EVERYONE OUT!"
				},
				{
					"Ice Cap Station",
					"Slippery floors, and tracks in the snow",
					3, 4, ICE_ROOMS, LIST(ICE_PLATFORMS), LIST(ICE_SHAFTS), LIST(ICE_STATIONS), LIST(ICE_VENTS), { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, LIST(ICE_HILLS), LIST(ICE_ROOFS), LIST(ICE_LIFTS), 0xff0,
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
					4, 3, PYRAMID_ROOMS, LIST(PYRAMID_PLATFORMS), LIST(PYRAMID_SHAFTS), LIST(PYRAMID_STATIONS), LIST(PYRAMID_VENTS), LIST(PYRAMID_LEVERS), { nullptr, 0 }, { nullptr, 0 }, LIST(PYRAMID_HILLS), LIST(PYRAMID_ROOFS), LIST(PYRAMID_LIFTS), 0xff8,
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
					3, 4, DEATH_EGG_ROOMS, LIST(DEATH_EGG_PLATFORMS), LIST(DEATH_EGG_SHAFTS), LIST(DEATH_EGG_STATIONS), LIST(DEATH_EGG_VENTS), { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, LIST(DEATH_EGG_HILLS), LIST(DEATH_EGG_ROOFS), LIST(DEATH_EGG_LIFTS), 0xff2,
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
					4, 6, LAUNCH_ROOMS, LIST(LAUNCH_PLATFORMS), LIST(LAUNCH_SHAFTS), LIST(LAUNCH_STATIONS), LIST(LAUNCH_VENTS), { nullptr, 0 }, LIST(LAUNCH_WALLS), LIST(LAUNCH_RIDES), LIST(LAUNCH_HILLS), LIST(LAUNCH_ROOFS), LIST(LAUNCH_LIFTS), 0xaee180,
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
					4, 6, GARDEN_ROOMS, LIST(GARDEN_PLATFORMS), LIST(GARDEN_SHAFTS), LIST(GARDEN_STATIONS), LIST(GARDEN_VENTS), { nullptr, 0 }, LIST(GARDEN_WALLS), LIST(GARDEN_RIDES), LIST(GARDEN_HILLS), LIST(GARDEN_ROOFS), LIST(GARDEN_LIFTS), 0xfcb140,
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
					4, 5, HYDRO_ROOMS, LIST(HYDRO_PLATFORMS), LIST(HYDRO_SHAFTS), LIST(HYDRO_STATIONS), LIST(HYDRO_VENTS), { nullptr, 0 }, { nullptr, 0 }, LIST(HYDRO_RIDES), LIST(HYDRO_HILLS), LIST(HYDRO_ROOFS), LIST(HYDRO_LIFTS), 0xfffff,
					7, at(2, 208),
					{ 5, 8, 3 }, { at(0, 220), at(3, 200), at(3, 208) }, 11, at(1, 230),
					1.0f, 3,
					"city", "pump",
					"All the work is done, and the city stays dry!",
					"Everything's broken! The water is rising...",
					"The pump! Everyone out! EVERYONE OUT!"
				},
				{
					"Glowmoss Depths",
					"The moss glows where somebody has just walked!",
					5, 6, DEPTHS_ROOMS, LIST(DEPTHS_PLATFORMS), LIST(DEPTHS_SHAFTS), LIST(DEPTHS_STATIONS), LIST(DEPTHS_VENTS), { nullptr, 0 }, { nullptr, 0 }, LIST(DEPTHS_RIDES), LIST(DEPTHS_HILLS), LIST(DEPTHS_ROOFS), LIST(DEPTHS_LIFTS), 0x3fffffff,
					14, at(2, 208),
					{ 24, 26, 5 }, { at(0, 42), at(2, 38), at(5, 242) }, 7, at(1, 370),
					1.0f, 3,
					"depths", "reactor",
					"All the work is done, and the moss glows brighter than ever!",
					"Everything's broken! The depths are going dark...",
					"The reactor! Everyone out! EVERYONE OUT!"
				},
				{
					"Angel Island",
					"The whole island at once. Best with 10 or more!",
					4, 8, ISLAND_ROOMS, LIST(ISLAND_PLATFORMS), LIST(ISLAND_SHAFTS), LIST(ISLAND_STATIONS), LIST(ISLAND_VENTS), { nullptr, 0 }, LIST(ISLAND_WALLS), LIST(ISLAND_RIDES), LIST(ISLAND_HILLS), LIST(ISLAND_ROOFS), LIST(ISLAND_LIFTS), 0x7fff0820,
					11, at(3, 208),
					{ 14, 30, 6 }, { at(6, 208), at(6, 208), at(6, 230) }, 22, at(6, 160),
					1.0f, 2,
					"island", "lava pump",
					"All the work is done, and the island stays up in the sky!",
					"Everything's broken! The island is falling into the sea...",
					"The lava pump! Everyone out! EVERYONE OUT!"
				}
			};
			const Lookout LOOKOUTS[NUM_MAPS] =
			{
				{ 21, at(5, 330),	6, at(6, 52),	{ 4, 9, 11, 14 } },
				{ 11, at(3, 64),	1, at(1, 304),	{ 2, 5, 8, 10 } },
				{ 7, at(1, 352),	0, at(0, 80),	{ 3, 4, 6, 10 } },
				{ 1, at(1, 132),	0, at(0, 80),	{ 3, 4, 5, 7 } },
				{ 15, at(3, 100),	1, at(1, 44),	{ 6, 8, 12, 19 } },
				{ 14, at(2, 64),	4, at(4, 88),	{ 8, 12, 17, 20 } },
				{ 9, at(4, 200),	1, at(1, 96),	{ 5, 7, 12, 15 } },
				{ 17, at(5, 200),	4, at(4, 36),	{ 2, 13, 14, 27 } },
				{ 12, at(4, 260),	5, at(5, 310),	{ 3, 9, 18, 30 } }
			};
			const Map* mCurrent = &MAPS[0];

			// The ground of that one, for each pixel from left to right. Whole numbers only, it has to be the same on every console
			const int MOST_DECKS = 5;
			const int MOST_WIDTH = 8 * ROOM_WIDTH;
			const Map* mGroundOf = nullptr;
			int8_t mRises[MOST_DECKS][MOST_WIDTH] = { { 0 } };
			int8_t mDrops[MOST_DECKS][MOST_WIDTH] = { { 0 } };
			int16_t mLiftedBy[1][MOST_WIDTH] = { { 0 } };
			int mMostLift = 0;

			// Everything's built from tiles, as in the game's own acts: flat ground and ceilings, steps of whole tiles, and only one kind of slope between them.
			// The lists above only tell where it's supposed to be high or low
			const int TILE = 16;
			const int MOST_TILES = MOST_WIDTH / TILE;

			int getWanted(const List<Hill>& hills, int deck, int x)
			{
				for (int k = 0; k + 1 < hills.mCount; ++k)
				{
					const Hill& from = hills[k];
					const Hill& to = hills[k + 1];
					if (from.mDeck == deck && to.mDeck == deck && x >= from.mX && x < to.mX)
						return from.mRise + (to.mRise - from.mRise) * (x - from.mX) / (to.mX - from.mX);
				}
				return 0;
			}

			// Whatever stands on the ground needs some tiles of it for itself
			void findUsed(const Map& map, int deck, bool (&used)[MOST_TILES])
			{
				memset(used, 0, sizeof(used));
				const auto use = [&](int onDeck, int x, int reach)
				{
					for (int tile = std::max((x - reach) / TILE, 0); onDeck == deck && tile <= std::min((x + reach - 1) / TILE, MOST_TILES - 1); ++tile)
						used[tile] = true;
				};
				for (const Station& station : map.mStations)
					use(station.mRoom / map.mPerDeck, station.mX, 26);
				for (const Vent& vent : map.mVents)
					use(vent.mRoom / map.mPerDeck, vent.mX, 18);
				for (const Shaft& shaft : map.mShafts)
				{
					use(shaft.mDeck, shaft.mSpringX, 18);
					use(shaft.mDeck - 1, shaft.mTrapX, 24);
				}
				for (const Lever& lever : map.mLevers)
					use(lever.mRoom / map.mPerDeck, lever.mX, 14);
				for (int k = 0; k < 3; ++k)
					use(map.mRepairRoom[k] / map.mPerDeck, map.mRepairX[k], 26);
				use(map.mVitalsRoom / map.mPerDeck, map.mVitalsX, 22);
				use(map.mHall / map.mPerDeck, map.mButtonX, 56);
				const Lookout& lookout = LOOKOUTS[&map - MAPS];
				use(lookout.mCamsRoom / map.mPerDeck, lookout.mCamsX, 24);
				use(lookout.mScopeRoom / map.mPerDeck, lookout.mScopeX, 16);
				for (const Ride& ride : map.mRides)
				{
					for (const auto* point : { &ride.mPath[0], &ride.mPath[ride.mCount - 1] })
						use((point->mY - 1) / DECK_HEIGHT, point->mX, 26);
				}
			}

			void build(const Map& map, const List<Hill>& hills, int8_t (&heights)[MOST_DECKS][MOST_WIDTH], bool isCeiling)
			{
				memset(heights, 0, sizeof(heights));
				const int numTiles = map.getWidth() / TILE;
				for (int deck = 0; deck < map.mDecks; ++deck)
				{
					bool used[MOST_TILES];
					findUsed(map, deck, used);
					int levels[MOST_TILES + 1] = { 0 };
					for (int tile = 0; tile < numTiles; ++tile)
					{
						const int wanted = getWanted(hills, deck, tile * TILE + TILE / 2);
						levels[tile] = (wanted >= 24) ? 2 : (wanted >= (isCeiling ? 8 : 10)) ? 1 : 0;
					}
					if (isCeiling)
					{
						// Nobody on a platform should have to duck
						for (const Platform& platform : map.mPlatforms)
						{
							const int left = platform.mRoom % map.mPerDeck * ROOM_WIDTH + platform.mX;
							for (int tile = left / TILE; platform.mRoom / map.mPerDeck == deck && tile <= (left + platform.mWidth) / TILE; ++tile)
								levels[tile] = std::min(levels[tile], (platform.mY >= 96) ? 1 : 0);
						}
					}
					else
					{
						// One height for each thing
						for (int from = 0; from < numTiles; ++from)
						{
							int to = from;
							while (to < numTiles && used[to])
								++to;
							const int level = levels[(from + to) / 2];
							for (int tile = from; tile < to; ++tile)
								levels[tile] = level;
							from = std::max(from, to);
						}
					}
					// Nothing narrow: what's too short gets as high or low as what's next to it
					const int SHORTEST = isCeiling ? 4 : 6;
					for (int pass = 0; pass < 6; ++pass)
					{
						for (int from = 0; from < numTiles; )
						{
							int to = from;
							while (to < numTiles && levels[to] == levels[from])
								++to;
							if (to - from < SHORTEST && (from > 0 || to < numTiles))
							{
								const int before = (from > 0) ? levels[from - 1] : levels[to];
								const int after = (to < numTiles) ? levels[to] : before;
								const int level = (std::abs(before - levels[from]) <= std::abs(after - levels[from])) ? before : after;
								for (int tile = from; tile < to; ++tile)
									levels[tile] = level;
							}
							from = to;
						}
					}
					for (int x = 0; x < numTiles * TILE; ++x)
						heights[deck][x] = (int8_t)(levels[x / TILE] * TILE);
					if (isCeiling)
						continue;
					// Two tiles of slope for each one of height, where there's space for it
					for (int tile = 1; tile < numTiles; ++tile)
					{
						const int difference = levels[tile] - levels[tile - 1];
						if (difference == 0)
							continue;
						const int length = std::abs(difference) * 2;
						int best = tile - length / 2;
						int least = 1000;
						for (int start = tile - length; start <= tile; ++start)
						{
							int inTheWay = std::abs(start * 2 + length - tile * 2);
							for (int k = start; k < start + length; ++k)
								inTheWay += (k < 0 || k >= numTiles || used[k]) ? 20 : 0;
							if (inTheWay < least)
							{
								least = inTheWay;
								best = start;
							}
						}
						for (int x = std::max(best * TILE, 0); x < std::min((best + length) * TILE, MOST_WIDTH); ++x)
							heights[deck][x] = (int8_t)(levels[tile - 1] * TILE + (difference > 0 ? 1 : -1) * ((x - best * TILE) / 2));
					}
				}
			}

			template<typename T, int DECKS> int getHeightAt(const T (&heights)[DECKS][MOST_WIDTH], int deck, float x)
			{
				if (mGroundOf != mCurrent)
					useMap((int)(mCurrent - MAPS));
				return heights[std::max(0, std::min(deck, DECKS - 1))][std::max(0, std::min((int)x, MOST_WIDTH - 1))];
			}
		}

		int getStart(int which)
		{
			static const int8_t SHIP_STARTS[NUM_STARTS] = { 1, 5, 9, 10, 13, 18 };
			return (mCurrent == &MAPS[0] && which >= 0 && which < NUM_STARTS) ? SHIP_STARTS[which] : -1;
		}

		const Map& getMap(int index)	{ return MAPS[(unsigned)index % NUM_MAPS]; }
		const Map& getMap()				{ return *mCurrent; }
		const Lookout& getLookout()		{ return LOOKOUTS[mCurrent - MAPS]; }
		void useMap(int index)
		{
			const Map* map = &getMap(index);
			if (mCurrent == map && mGroundOf == map)
				return;
			mCurrent = map;
			mGroundOf = map;
			build(*map, map->mHills, mRises, false);
			build(*map, map->mRoofs, mDrops, true);
		}

		int getRise(int deck, float x)	{ return getHeightAt(mRises, deck, x); }
		int getDrop(int deck, float x)	{ return getHeightAt(mDrops, deck, x); }
		int getLift(float x)			{ return getHeightAt(mLiftedBy, 0, x); }
		int getMostLift()				{ return mMostLift; }

		int getMapIndex()				{ return (int)(mCurrent - MAPS); }
	}
}
