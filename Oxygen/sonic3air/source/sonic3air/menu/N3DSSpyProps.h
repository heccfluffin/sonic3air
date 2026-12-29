/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: things that stand around in Eggspionage, in the game's own style. And somebody who isn't
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace spygame
	{
		namespace props
		{
			enum Prop : uint8 { TABLE, CRATE, VENT, VITALS, RADIO, HANDLE, DOOR, BOMB, WAWARIO_RUN0, WAWARIO_RUN1, WAWARIO_RUN2, WAWARIO_LAUGH0, WAWARIO_LAUGH1, WAWARIO_STOMP, WAWARIO_SIT0, WAWARIO_SIT1, NUM_PROPS };

			void paint(Bitmap& target, int x, int y, Prop prop);		// The position is where it stands (for a crate or a handle, its upper left corner or its middle)
			Vec2i getSize(Prop prop);
			Vec2i getOrigin(Prop prop);
		}
	}
}

#endif
