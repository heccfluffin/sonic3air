/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the badniks can do in the Vault Defense. Each has the moves it has in its own zone.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace gear
	{
		enum class Attack : uint8
		{
			NONE,
			DASH,			// Stops for a moment, and rushes ahead
			SWOOP,			// Down at the player
			THROW,			// Something in an arc
			SHOOT,			// Straight ahead
			FLAMES,			// Out of its body
			ORBIT,			// Throws what's flying around it, one after the other
			PUFF,			// Spikes all around for a while
			SHELL,			// Launches its shell
			BEAM,			// Straight down
			TAIL,			// Reaches far over its head
			BOMB,			// Blows itself up when someone's close
			BALL,			// A spiky ball on a chain
			CHAINS,			// Spikes up and down
			SPLASH,			// Nothing but sand flying around
			BITE,			// Holds on to the player, and eats rings
			LEAP,			// Straight up, as soon as someone's close
			WEIGHTS,		// Swings what it carries to both sides
			HAT,			// Loses it with the first hit, and bounces away without
			BLOW,			// Blows the player away, and rings out of the capsule
			ROCK			// Looks like one until it runs
		};

		// How they get around, if not like everyone else with that job
		enum class Way : uint8
		{
			USUAL,
			FLOOR,			// Feet on the ground
			RAIL,			// Hangs from one below the ceiling
			WALL,			// Climbs up and down at the edge
			HATCH			// Never comes all the way out of it
		};

		struct Costume
		{
			static const int MAX_FRAMES = 12;
			static const uint8 END = 0xff;

			int mBadnik = -1;
			Attack mAttack = Attack::NONE;
			bool mFloats = false;		// Even if it's someone who'd walk
			float mWave = 0.75f;		// How much it goes up and down in the air
			bool mOnlyBody = false;		// The parts are drawn one by one
			int mSegments = 0;			// They follow the head
			int mGap = 11;				// Between two of them
			bool mFramesOfParts = false;
			uint8 mFrames[MAX_FRAMES] = { END, END, END, END, END, END, END, END, END, END, END, END };		// Mapping frames, what they are for depends on the attack
			Way mWay = Way::USUAL;

			int getNumFrames() const;
		};

		// For those without a special one, it's empty
		const Costume& getCostume(int badnik);
	}
}

#endif
