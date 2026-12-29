/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the bottom screen - a controls overview with touch buttons for a quick save state,
*	or the profiler's statistics.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace bottomscreen
	{
		enum class Request
		{
			NONE,
			SAVE_STATE,
			LOAD_STATE,
			OPEN_GEAR		// The radar button in the title bar
		};

		enum class Result
		{
			SAVED,
			LOADED,
			NO_STATE,		// Loading: there's no saved state yet
			FAILED,
			SCREENSHOT_SAVED
		};

		// Call once per frame on the main thread. "saveStatesAllowed" tells whether save states can be used right now
		// (they get greyed out otherwise), "slot" which save file is being played (0 = "No Save", 1-8) and "slotHasState" whether
		// it has a save state. Returns what the player tapped; the caller performs it, then reports back with "showResult".
		Request update(bool saveStatesAllowed, int slot, bool slotHasState);
		void showResult(Result result);

		// Something else used the screen, like an error message: everything has to be drawn again
		void redraw();

		// A page the game draws itself, instead of the controls
		class Page
		{
		public:
			struct Touch
			{
				bool mDown = false;			// Just now
				bool mHeld = false;
				bool mReleased = false;		// Just now, the position is the last one
				int mX = 0;
				int mY = 0;
			};
			struct Area
			{
				int mX = 0;
				int mY = 0;
				int mWidth = 0;
				int mHeight = 0;
			};

		public:
			virtual ~Page() {}

			// Called each frame. "canvas" has 320 x 240 pixels in ABGR8888 (opaque) and keeps what's in it, "everything" means that it's
			// new. Returns the part that changed, for the screen.
			virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) = 0;

			// If there's something in it, only these parts of the area have changed
			std::vector<Area> mParts;
		};
		bool showPage(Page* page);		// nullptr for the controls. False if there's no memory for it
		bool isShowingPage();
		int getBattery(bool& outCharging);		// 0 to 5, or -1 if unknown
		bool uses12Hours();				// Like American consoles, for a clock

		// The light of the radar button
		enum class GearLight
		{
			OFF,
			ON,
			FRIENDS,		// Someone's nearby
			NEWS			// Something came in
		};
		void setGearLight(GearLight light);

		// Switches to another bottom screen theme (see n3ds::shop::Theme), also for previews in the "3DS" menu
		void setTheme(int theme);
		void setCustomTheme(const std::string& name);	// The player's own picture (file name in the themes folder), also for previews

		// Whether the bottom screen shows the profiler's statistics (otherwise the profiler only writes its log file)
		bool isShowingStats();
	}
}
