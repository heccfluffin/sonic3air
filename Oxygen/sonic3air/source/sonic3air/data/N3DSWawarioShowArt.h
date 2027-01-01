/*
*	What Wawario brings along for his shows. Painted by a script
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxmedia.h>


namespace n3ds
{
	namespace wawarioprank
	{
		enum class Thing : uint8 { PARCEL, GIANT_DUCK, DUCKLING, CAMERA, TOPHAT, PIN, BOWLING_BALL, TROPHY, _NUM };
		void paintThing(Bitmap& bitmap, Thing thing);
	}
}

#endif
