/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear's little electronic bells and chirps, made right here from a few notes each
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace gearsounds
	{
		enum class Sound
		{
			OPEN = 0,
			CLOSE,
			TAP,
			POWER_ON,
			POWER_OFF,
			REFUSED,
			SEND,			// An emote goes out
			TAKE_OFF,		// A gift goes out
			MESSAGE,		// An emote came in
			GIFT,			// A gift came in
			ARRIVED,		// A friend got the gift
			FRIEND,			// Someone new nearby
			PAGE,			// Another page of the Gear
			COUNT,			// 3, 2, 1 before a race
			GO,
			WIN,
			LOSE,
			SQUEAK,			// Of a prank's shoes
			SQUEAK_STEP,
			AIM,			// A prank's ring gets ready to dash
			PRANK,			// Boing!
			KICK,			// Against the Ring Bank
			PING,			// The Badnik Radar's beam
			BLIP,			// Close to the signal
			CATCH,			// Got one!
			BUY,			// Rings change hands
			RINGING,		// Robotnik's phone
			PHONE,			// Picked up or put down
			CAMERA,			// Click!
			BUZZ,			// Bees
			HONK,			// A clown's horn. Twice, of course
			DIALING,		// Robotnik's number. Not made here: it's by celi
			_NUM
		};

		void update(float timeElapsed);		// Call it each frame; the first time, it starts making the sounds in the background
		void play(Sound sound);		// With the volume of the menus' sounds; the music steps back for a moment
	}
}

#endif
