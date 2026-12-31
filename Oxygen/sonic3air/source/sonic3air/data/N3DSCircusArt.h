/*
*	What Wawario's circus is made of. Painted by a script
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxmedia.h>


namespace n3ds
{
	namespace circusboss
	{
		enum class Piece : uint8 { BIKE, WHEEL, HOOP_BACK0, HOOP_BACK1, HOOP_FRONT0, HOOP_FRONT1, POST, CURB, FLAGS, RAMP, GARLIC0, GARLIC1, GARLIC2, BEAD0, BEAD1, _NUM };
		void paintPiece(Bitmap& bitmap, Piece piece);
	}
}

#endif
