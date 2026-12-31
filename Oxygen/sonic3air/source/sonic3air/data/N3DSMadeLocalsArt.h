/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of who lives in the zones that only exist here, see "N3DSMadeLocals"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace madelocals
	{
		int getNumFrames(madeact::VisitorKind kind);
		void paint(madeact::VisitorKind kind, int frame, Bitmap& outBitmap, Vec2i& outOrigin);
	}
}

#endif
