/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the box over a menu while two consoles look for each other and exchange something (see N3DSNearby).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSNearby.h"

#include <rmxbase.h>

class Drawer;


namespace n3dsoverlay
{
	static const Recti BOX(40, 30, 320, 160);

	// Darkens the screen and draws the box with its title
	void drawBox(Drawer& drawer, const std::string& title, float alpha);

	// The two consoles calling each other, and once they're connected, two Sonics running over to the other one. "begin" when it
	// starts, then "update" each frame: true once the result can be shown (after a success, the Sonics get there first)
	void begin();
	bool update(const n3ds::nearby::Status& status);
	bool takeFoundNotice();		// Whether the friend was found since this was last asked (for a sound)

	// "hint" says how the other player gets here
	void drawSearching(Drawer& drawer, const n3ds::nearby::Status& status, const std::string& hint, float alpha);

	// A result: a headline and some text below, wrapped
	void drawResult(Drawer& drawer, const std::string& headline, const std::string& text, bool success, float alpha);
}

#endif
