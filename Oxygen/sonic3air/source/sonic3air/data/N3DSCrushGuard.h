/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: cork floors and rocks can't crush anybody. They never move, but coming to a stop on a slope right under one
*	counts as getting crushed, e.g. on the curved trunk in the lower part of Angel Island 2
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace crushguard
	{
		void update(bool isInGame);		// Once per frame
	}
}

#endif
