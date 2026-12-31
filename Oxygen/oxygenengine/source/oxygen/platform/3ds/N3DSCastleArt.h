/*
*	Pictures for Wawario's Castle, painted by a script from his own model
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSnowZone.h"


namespace n3ds
{
	namespace castlezone
	{
		enum class Painting : uint8_t { HEDGE, PORTRAIT, JAR, TANK, _NUM };
		snowzone::Picture getPainting(Painting what);
	}
}

#endif
