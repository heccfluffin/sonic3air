/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the jobs in Eggspionage get done at. Each one looks like what there is to do
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		namespace machines
		{
			void paint(Bitmap& target, int centerX, int floorY, const Station& station);
			int getHeight(const Station& station);
			void paintSecurity(Bitmap& target, int centerX, int floorY);		// The desk with all the screens, 100 x 83. The first four have 22 x 15 pixels from (-40 + 29 * k, -61) on, the fourth one is below the first
		}
	}
}

#endif
