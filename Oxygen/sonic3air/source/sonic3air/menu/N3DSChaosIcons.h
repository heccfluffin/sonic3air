/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: little pictures for the Chaos Challenge's modifiers, made from A.I.R.'s own art.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChaos.h"

#include <rmxmedia.h>

class Drawer;


namespace n3ds
{
	namespace chaosicons
	{
		const int WIDTH = 32;
		const int HEIGHT = 24;

		// Makes the pictures for the day's modifiers now, so drawing them for the first time doesn't have to read files
		void preload(const chaos::Daily& daily);

		// The picture with a dark frame around it, 2 pixels wide on each side
		void draw(Drawer& drawer, chaos::Modifier modifier, int x, int y, float alpha, float brightness = 1.0f);

		// Robotnik's face from the monitors, 16 x 16 pixels (as a sprite, it only shows with the palettes of a running game)
		void drawRobotnik(Drawer& drawer, int x, int y, float alpha);

		// One color for each kind of modifier: movement, danger, madness, and Doom
		Color getColor(chaos::Modifier modifier, float alpha, float brightness = 1.0f);
	}
}

#endif
