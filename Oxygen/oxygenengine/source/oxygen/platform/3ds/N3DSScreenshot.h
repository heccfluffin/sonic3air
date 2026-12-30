/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: screenshots of the top screen (L + R).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <vector>

namespace n3ds
{
	namespace screenshot
	{
		static const char* const FOLDER = "sdmc:/3ds/sonic3air/screenshots/";
		static const char* const BOTH_SCREENS = "_both.png";		// Each one is there twice: the top screen as "....png", and both screens as "..._both.png"

		// The latest one since the game was started, for a preview
		struct Small
		{
			int mNumber = 0;					// Goes up with each; 0 before the first
			int mWidth = 0;
			int mHeight = 0;
			std::vector<uint32_t> mPixels;		// 0xRRGGBB
		};
		const Small& getLatest();

		// Main thread, every frame: takes a screenshot when L and R are pressed together
		void update();

		// Called by the GPU presenter for every frame it shows: if a screenshot was asked for, this frame gets saved.
		// "pixels" in ABGR8888 (bytes R, G, B, A), as the game drew it - before scaling, and without the night mode colors.
		void onPresent(const void* pixels, int width, int height, int pitchBytes);
	}
}

#endif
