/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what Robotnik does on his visits (see N3DSPranks), all but the first five things
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSRobotnikRaid.h"

class Drawer;


namespace n3ds
{
	namespace visitjobs
	{
		// In the same order as those in "n3ds::pranks::Job", which has five more in front
		enum class Kind : uint8 { VACUUM = 0, TICKETS, PAINT, KARAOKE, BALLOONS, DISCO, SNOW, PIZZA, FISHING, STATUES, STAND_IN, COACH, ICE_CREAM, MAGICIAN, BUBBLES, REMOTE, CHICKS, _NUM };

		// Pictures that others can use, too
		enum Picture { BANANA = 0, PIZZA, HOOK, NOZZLE, BAG, BALLOON, PARACHUTE, BLOB, BALL, SIGN, MUSTACHE, BUG_1, BUG_2, TOASTER_1, TOASTER_2, TOAST, PLANE, CARTON, SPARK, SPARK_BLINKING, SPARK_TALKING, NOTE, RING, HAT, CONE, SCOOP, CHICK_1, CHICK_2, EGG, DUCK, KETTLE, PRINTER, FLOWER, MEGAPHONE, REMOTE, BEE_1, BEE_2, SOAP_BUBBLE, _NUM_PICTURES };
		void preparePictures();
		void drawPicture(Picture picture, float x, float y, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), bool flip = false);		// In the level
		void paint(Picture picture, Bitmap& outBitmap);

		void start(Kind kind, const std::string& tipster);
		void update(int frame, int left, const robotnikraid::Visitor& visitor);		// Before each frame of the game
		void draw(int frame, float fade, const robotnikraid::Visitor& visitor);		// After it; everyone but Robotnik
		bool drawVisitor(const robotnikraid::Visitor& visitor);						// True if he doesn't look the way he usually does
		void render(Drawer& drawer, int width, int height, int frame, const robotnikraid::Visitor& visitor);
		void stop();		// What he took is given back
	}
}

#endif
