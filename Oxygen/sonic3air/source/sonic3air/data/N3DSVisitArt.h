/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of what Robotnik and his stand-in bring along when they visit, see "N3DSVisitJobs"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace visitart
	{
		// In the order of the pictures in "N3DSVisitJobs". Returns false if there's none
		bool paint(int picture, Bitmap& outBitmap);
	}
}

#endif
