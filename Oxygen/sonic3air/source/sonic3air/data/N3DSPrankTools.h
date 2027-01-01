/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what all of the pranks (see N3DSPranks) can use
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace pranktools
	{
		void playSound(uint8 sound);					// One of the game's
		float roll();									// From 0 to 1
		void say(const std::string& text, int frames);	// Robotnik, or whoever is there instead
		int getSpeechLeft();
		bool findGround(int x, int fromY, int reach, float& outY);
		bool isUntouchable();
		bool isOnGround();
		bool isFree();									// Nothing else is holding the character
		void protect(int frames);
		void changeRings(int difference);
		void changeCharacter(const Vec2f& scale, const Color* tint);		// After a frame of the game: only how it looks
		void moveCharacter(const Vec2i& place, uint16 queue);			// Only the picture, to somewhere else on the screen
		void drawBar(float left, float top, float width, float height, const Color& color, uint16 queue);		// In the level
		bool blowUp();									// Up into the air, and covered in soot
		void push(float speedX, float speedY, bool tumbles);				// Off the ground
		uint8 changeMusic(uint8 song);					// The act's song from now on; returns the one before
		void drawSpeech(Drawer& drawer, int width, int height, const std::string& text, int age, int left, const Vec2i& mouth, bool beside = false);	// Appears letter by letter; on the whole screen
		void setGameSpeed(float speed);					// 1 for normal. It goes back to that by itself when the game is left or paused
		bool isRolling();								// Or in a jump: whoever gets touched by that is done for
	}
}

#endif
