/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's bigger machines for the Act Machine's bosses. Each one has its own moves, its own weak spot, and it
*	turns the end of the act into its own arena. The parts are drawn from the player's ROM, put together in ways the game never did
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
	namespace bossmachines
	{
		enum class Kind : uint8 { DRILLER = 0, FREEZER, GEYSER, THUNDER, ARMS, FORTRESS, LUMBERJACK, BALLS, HEAT, _NUM };

		// Shared with N3DSMadeBoss, which knows about the hits, the way in and the way out
		struct Body
		{
			Vec2f mPosition;
			Vec2f mSpeed;
			bool mFacingRight = false;
			bool mIsAngry = false;
		};

		enum class Touch : uint8 { NONE, WEAK, DANGER };		// Danger: it hurts, no matter how fast the character spins

		const char* getName(Kind kind);
		bool hasPilot(Kind kind);						// Robotnik himself is in it, so he talks, and flies away in the end
		int getMostHits(Kind kind, int level);
		const char* getGreeting(Kind kind);
		const char* getAngryLine(Kind kind);
		void prepare(Kind kind);						// Its pictures; that takes a moment

		void begin(Kind kind, float left, float right);
		void clear();									// Everything is as it was before, right now
		void updateEntrance(Body& body);				// The arena is being built. Some have their own way in
		void update(Body& body);						// Fights
		void updateRest();								// Beaten: the arena goes away
		Touch getTouch(const Body& body);
		void onHit(Body& body);
		void onAngry();
		void onBeaten();
		void draw(const Body& body, int face, bool isWhite, float alpha);
		void drawArena();
		void render(Drawer& drawer, int width, int height);
	}
}

#endif
