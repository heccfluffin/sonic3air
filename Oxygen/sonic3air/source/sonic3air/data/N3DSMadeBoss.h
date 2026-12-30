/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the bosses of the Act Machine. It builds them as well: Robotnik in his Egg Mobile, with two weapons nobody has seen together before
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
	namespace madeboss
	{
		enum class Who : uint8 { ANYONE, MECHA_SONIC, DUEL, ROBOTNIK };		// The duel is the whole fight against Mecha Sonic, and Robotnik always comes in his own machine
		void plan(uint32 seed, int level, Who who = Who::ANYONE);		// Which one it's going to be; each level makes it a bit tougher, from 0 on
		const std::string& getName();
		void begin(int arenaFrom, int arenaTo);	// The character is there
		void clear();
		bool isRunning();						// Until it's gone for good
		bool isBeaten();
		// In co-op, each console has its own one, but the hits count for both
		int getMostHits();
		int getHitsLeft();
		void setHitsLeft(int hits);				// Right after it has begun
		void hitFromAfar();
		void update();							// Before each frame of the game
		void draw();							// After it
		void render(Drawer& drawer, int width, int height, int pictureTop);		// What's left of it

		// For Robotnik's bigger machines, see N3DSBossMachines
		enum class Prop : uint8 { BOMB, FLAME, WAVE };
		void hurtBy(float fromX);
		bool isCharacterAttacking();
		void bounceCharacter(const Vec2f& from);		// It has hit something there
		void comment(const char* text, int frames);		// Unless he's already talking
		void drawProp(Prop prop, float x, float y, uint16 queue, const Color& color, float angle, const Vec2f& scale, bool flip, int age);
	}
}

#endif
