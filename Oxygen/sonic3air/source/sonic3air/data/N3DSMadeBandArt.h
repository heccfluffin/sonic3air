/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of the marching band in Chimewood, see "N3DSMadeBand.inc"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace madeband
	{
		// Number 0 is the one with the baton, then those who play something, and then what comes out of it
		static const int NUM_MUSICIANS = 9;
		static const int EXTRAS = NUM_MUSICIANS + 1;
		static const int NUM_PEOPLE = EXTRAS + 1;
		static const int MOST_FRAMES = 7;

		int getNumFrames(int who);
		void paint(int who, int frame, Bitmap& outBitmap, Vec2i& outOrigin);
	}
}

#endif
