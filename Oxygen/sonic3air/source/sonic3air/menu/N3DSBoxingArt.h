/*
*	The title match: what Wawario looks like in the ring, the ring itself, and everything else around it. Made by a script, out of his own model
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>


namespace n3ds
{
	namespace boxing
	{
		enum Pic : uint8_t { GUARD0, GUARD1, LOW0, LOW1, WIND, PUNCH0, PUNCH1, HOOK0, HOOK1, HOOK2, PUFF, BUMP, CROUCH, AIR, SIT, FACE0, FACE1, BELLY0, DIZZY0, DIZZY1, LAUGH0, LAUGH1, TAUNT, CHAMP, EAT, CHEW, BREATH0, BREATH1, THROW0, THROW1, SPIN0, SPIN1, SPIN2, SPIN3, SPIN4, FALL, DOWN, RISE, MEGA, KO, STOMP0, STOMP1, TALK0, TALK1, TALK2, STARE, GLOVE, RING, W_ROUND, W_FINAL, W_FIGHT, W_KO, W_WIN, W_LOSE, W_BELL, W_COUNTER, W_MASH, W_UP, W_MATCH, W_BACK, W_BURP, W_ULTIMATE, W_PARRY, W_VS, W_SONIC, W_TAILS, W_KNUCKLES, W_WAWARIO, D0, D1, D2, D3, D4, D5, D6, D7, D8, D9, BELT, NUM_PICS };

		struct PackedPic
		{
			int16_t mWidth, mHeight;
			int16_t mOriginX, mOriginY;			// His feet, or the middle
			uint8_t mColors;					// Which set of them
			const char* mData;					// zlib, as base64
		};
		extern const PackedPic PICS[NUM_PICS];
		extern const uint32_t* const PIC_COLORS[2];		// 0xRRGGBB, from 1 on. 0 is see-through
		extern const int NUM_PIC_COLORS[2];
	}
}

#endif
