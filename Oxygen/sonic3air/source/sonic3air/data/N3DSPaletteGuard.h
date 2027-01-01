/*
*	Part of the Nintendo 3DS port of Sonic 3 A.I.R.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace paletteguard
	{
		void onPostFrame();		// Hydrocity: brings the act's own colors back if something has spoiled them
	}
}

#endif
