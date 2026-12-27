/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik flies in with his Egg Mobile now and then, and throws the items from Competition mode at the
*	player: bombs, bananas, springs and slow shoes (and by mistake, speed shoes). One of the Chaos Challenge's modifiers.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace robotnikraid
	{
		void clear();					// Gone at once, items too
		void update(bool bossFight);	// Before each new frame of the game, while the character is alive (hits run the game's own scripts)
		void draw();					// After each frame of the game
		void updateItems();				// Instead of "update" when he doesn't fly in: only what was thrown with this
		void throwRandomItem(int x, int y);		// At the character, from a position on the screen

		// Shared with the Doom challenge
		void prepareRobotnik();										// Unpacks one of his sprites, if any is missing
		void drawRobotnik(int face, int x, int y, bool facingRight, float alpha = 1.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), const Color& tint = Color::WHITE);	// On the screen; faces: 0 and 1 talking, 2 hurt
		bool paintRobotnik(int face, bool facingRight, Bitmap& outBitmap, Vec2i& outOrigin);		// For drawing him somewhere else
		// He comes along, see-through, and looks. Nothing else
		struct Visitor
		{
			float mX = 0.0f, mY = 0.0f;
			float mAlpha = 0.0f;
			int mAge = 0;
			bool mFacingRight = true;
			int mLaughAfter = 420;			// Frames until he can't hold it any longer

			void update(float targetAlpha, const Vec2f* target = nullptr, float height = 34.0f);		// Before each frame of the game; he stays beside the character unless there's a target
			void draw() const;					// After it
			static void drawLaughing(int time, int x, int y, bool facingRight, float alpha, float scale = 1.0f);	// As in the 3DS menu: "time" in frames, a round of it takes 84 of them
			static const int LAUGH_FRAMES = 84;
		};
		bool isSolid(int x, int y);									// The level at a position, exact to the pixel
		bool isSolidForAnyone(int x, int y);						// The same for both of the level's layers (a loop's sides), not just the character's
		bool isBlockSolid(int x, int y);							// Anything solid in the block of 16 x 16 there
		bool isReachable(int fromX, int fromY, int toX, int toY);	// Is there a way through the air: not inside of thick ground, which is often hollow. For up to 500 pixels or so
		bool isHiddenByLevel(int x, int top, int bottom);			// Is something of the level drawn in front of most of it
		void hurtCharacter(bool fromRight);							// Between frames
		void spawnExplosion(int x, int y);							// The game's own
		void bounceCharacter();										// As from a spring
		void giveSpeedShoes(bool fast);								// Or slow ones
	}
}

#endif
