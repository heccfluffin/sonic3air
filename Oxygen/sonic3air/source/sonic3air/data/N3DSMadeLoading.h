/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: What there is to see while the Act Machine builds an act.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace madeloading
	{
		// The same as "madeact::build", but on another core of the console. Meanwhile, the screen shows how the machine works, and this doesn't
		// return before it's done. With two consoles, each of them builds the same act by itself
		madeact::Act build(int theme, uint32 seed, const madeact::Wishes& wishes, bool isTogether);
	}
}

#endif
