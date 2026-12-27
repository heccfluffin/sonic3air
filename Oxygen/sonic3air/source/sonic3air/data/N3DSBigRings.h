/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: when a hit spills lots of rings, most of them become a few big ones that are worth ten each. Dozens of small ones that
*	all bounce around are a lot of work, especially with mods
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace bigrings
	{
		void onPostFrame(bool allowed);		// After each frame of the game
	}
}

#endif
