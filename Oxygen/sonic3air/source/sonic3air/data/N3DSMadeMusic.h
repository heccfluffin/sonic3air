/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's zone made of music can be played. Whoever lands on the ground hits one of its keys, and the
*	instruments that stand around there answer when somebody runs past them. Only to be seen and heard: it doesn't change the game
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace mademusic
	{
		struct Pose
		{
			float mAngle = 0.0f;			// It swings around its lower end
			Vec2f mScale = Vec2f(1.0f, 1.0f);
		};

		void prepare(const madeact::Act& act);
		void clear();
		void update(const madeact::Act& act);		// Each frame
		void playKey(int key, float volume, float x, float y);		// One of the ground's seven notes; there's one to see as well unless "x" is negative
		void playCrash(float x, float y);
		void playThump(float volume);
		void playToot();
		Pose getPose(size_t decor);					// By its index in the act
		void draw(int cameraX, int cameraY);		// The notes in the air
	}
}

#endif
