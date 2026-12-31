/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the bosses had with them, drawn from the player's ROM. Somebody has taken it from them
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace bossloot
	{
		// Numbered after the pictures in N3DSSpyProps.h, so that both fit in the same place
		enum Loot : uint8
		{
			FIRST = 193,
			FIRE0 = FIRST, FIRE1, FIRE2,			// Upwards
			JET0, JET1, JET2,						// To the right
			BURST0, BURST1, BURST2, BURST3, BURST4, BURST5,
			CANNON,									// To the left
			WATER, SPLASH0, SPLASH1,				// The column is 64 wide and 128 high
			DRILL0, DRILL1, DRILL2,					// Tip up
			ROCK,
			BUMPER0, BUMPER1,
			BOLT0, BOLT1,							// 112 high
			GREEN_BALL,
			SPIKE_BALL, BIG_SPIKE_BALL, LINK, SPIKE_WHEEL,
			MISSILE,								// To the right
			ASTEROID, BIG_ASTEROID, SHARD,
			CLAW, CHAIN,							// The chain is 80 long
			AXE,									// The blade to the left
			LOG,									// Upright
			DISH,									// It listens to the upper left
			BLACK_BALL,
			FIREBALL,								// To the right
			RED_BALL0, RED_BALL1,
			EYE, ORB,
			SNOW, CRYSTAL, ICE,
			BOMB, PARACHUTE,
			SPINY_BALL,
			SHIELD_FIRE0, SHIELD_FIRE1, SHIELD_FIRE2, SHIELD_FIRE3,		// Not from a boss, but he takes what he gets
			SHIELD_BOLT0, SHIELD_BOLT1, SHIELD_BOLT2,
			SHIELD_BUBBLE0, SHIELD_BUBBLE1, SHIELD_BUBBLE2,			// The last one is flat
			CANNON_MOUTH,							// Its open side to the left
			IRON_BALL,								// What Launch Base's shooter fires
			END
		};

		uint64 getPicture(uint8 loot);				// For the sprite manager. All of them are held by their middle
		Vec2i getSize(uint8 loot);
	}
}

#endif
