/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik's faces for the Sonic Gear, from the player's ROM: looking out of the glass dome of his ship on the
*	Flying Battery, or on foot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"


namespace n3ds
{
	namespace gear
	{
		enum class Mood : uint8 { SLY, HAPPY, SHOCKED, BURNT, STANDING, TALKING, MAD, FUMING, _NUM };		// The second half is him from head to toe

		// Made when it's needed first. Null if it can't be drawn from the ROM
		const SpriteFrame* getRobotnik(Mood mood);

		// Which face goes with what he says
		Mood getMoodOf(const std::string& words);

		// His face in 24 x 16 pixels, see-through around it. Empty if it's not there
		const Bitmap& getRobotnikIcon(Mood mood);
	}
}

#endif
