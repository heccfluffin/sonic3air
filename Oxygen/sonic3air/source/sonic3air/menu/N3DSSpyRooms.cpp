/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the maps of Eggspionage look like (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyRooms.h"
#include "sonic3air/menu/N3DSSpyDepths.h"


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			using romsprites::LevelPiece;
			typedef MapArt::Batch Batch;

			const int W = ROOM_WIDTH;
			const int H = DECK_HEIGHT;

			// The rooms are places from the acts, as they are: a level floor from one side to the other, and what's above it (a bit darker, so that
			// everybody stands out). Those of an act are below each other
			#define ROW(y) ((y) * H)
			#define PLACE(x, floorY, y, shade) { false, x, (floorY) - FLOOR_Y, Recti(0, y, W, FLOOR_Y), shade, 0 }, { false, x, floorY, Recti(0, (y) + FLOOR_Y, W, H - FLOOR_Y), 0, 0 }
			#define PLATFORM(x, y)		{ false, 0x3d80, 0x0200, Recti(x, y, 128, 32), 0, 0 }		// A whole one, with both of its ends
			// The airship: all of it from the Flying Battery
			const LevelPiece SHIP_1[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 10, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(0), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(0), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(0), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(0), 32, 48), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(0, ROW(0) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(128, ROW(0) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(256, ROW(0) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(384, ROW(0) + 133, 32, 19), 0, 0 },
				{ false, 0x0180, 0x0500, Recti(0, ROW(1), 128, 128), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(128, ROW(1), 128, 128), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(256, ROW(1), 128, 128), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(384, ROW(1), 32, 128), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(0, ROW(1) + 128, 128, 24), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(128, ROW(1) + 128, 128, 24), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(256, ROW(1) + 128, 128, 24), 20, 0 },
				{ false, 0x0180, 0x0500, Recti(384, ROW(1) + 128, 32, 24), 20, 0 },
				{ false, 0x2c60, 0x0630, Recti(84, ROW(1) + 58, 64, 64), 0, 0 },
				{ false, 0x2c60, 0x0630, Recti(268, ROW(1) + 58, 64, 64), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(0, ROW(1), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(128, ROW(1), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(256, ROW(1), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(384, ROW(1), 32, 48), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(0, ROW(1) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(128, ROW(1) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(256, ROW(1) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(384, ROW(1) + 135, 32, 17), 0, 0 },
				{ false, 0x2900, 0x0840, Recti(176, ROW(1) + 71, 64, 64), 0, 0 },
				{ false, 0x0000, 0x0000, Recti(0, ROW(2) + 7, 128, 128), 110, 0 },
				{ false, 0x0000, 0x0000, Recti(128, ROW(2) + 7, 128, 128), 110, 0 },
				{ false, 0x0000, 0x0000, Recti(256, ROW(2) + 7, 128, 128), 110, 0 },
				{ false, 0x0000, 0x0000, Recti(384, ROW(2) + 7, 32, 128), 110, 0 },
				{ false, 0x1080, 0x0580, Recti(0, ROW(2), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(128, ROW(2), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(256, ROW(2), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(384, ROW(2), 32, 32), 0, 0 },
				{ false, 0x3020, 0x01a8, Recti(184, ROW(2) + 48, 48, 64), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(186, ROW(2) + 40, 44, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(186, ROW(2) + 110, 44, 10), 0, 0 },
				{ false, 0x1400, 0x0010, Recti(176, ROW(2) + 50, 10, 60), 0, 0 },
				{ false, 0x1476, 0x0010, Recti(230, ROW(2) + 50, 10, 60), 0, 0 },
				{ false, 0x1400, 0x0000, Recti(176, ROW(2) + 40, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0000, Recti(230, ROW(2) + 40, 10, 10), 0, 0 },
				{ false, 0x1400, 0x0076, Recti(176, ROW(2) + 110, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0076, Recti(230, ROW(2) + 110, 10, 10), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(0, ROW(2) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(128, ROW(2) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(256, ROW(2) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(384, ROW(2) + 133, 32, 19), 0, 0 },
				{ false, 0x1200, 0x0700, Recti(0, ROW(3) + 7, 128, 128), 120, 0 },
				{ false, 0x1200, 0x0700, Recti(128, ROW(3) + 7, 128, 128), 120, 0 },
				{ false, 0x1200, 0x0700, Recti(256, ROW(3) + 7, 128, 128), 120, 0 },
				{ false, 0x1200, 0x0700, Recti(384, ROW(3) + 7, 32, 128), 120, 0 },
				{ false, 0x1080, 0x0300, Recti(0, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(128, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(256, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(384, ROW(3), 32, 48), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(0, ROW(3) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(128, ROW(3) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(256, ROW(3) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(384, ROW(3) + 133, 32, 19), 0, 0 },
				{ true,  0x0200, 0x0060, Recti(0, ROW(4), 416, 152), 0, 0 },
				{ false, 0x2900, 0x0840, Recti(130, ROW(4) + 71, 64, 64), 0, 0 },
				{ false, 0x3b00, 0x0200, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ false, 0x3200, 0x0300, Recti(0, ROW(5), 128, 128), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(128, ROW(5), 128, 128), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(256, ROW(5), 128, 128), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(384, ROW(5), 32, 128), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(0, ROW(5) + 128, 128, 24), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(128, ROW(5) + 128, 128, 24), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(256, ROW(5) + 128, 128, 24), 120, 0 },
				{ false, 0x3200, 0x0300, Recti(384, ROW(5) + 128, 32, 24), 120, 0 },
				{ true,  0x0200, 0x0074, Recti(28, ROW(5) + 52, 154, 64), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(30, ROW(5) + 44, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(30, ROW(5) + 114, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(126, ROW(5) + 44, 54, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(126, ROW(5) + 114, 54, 10), 0, 0 },
				{ false, 0x1400, 0x0010, Recti(20, ROW(5) + 54, 10, 60), 0, 0 },
				{ false, 0x1476, 0x0010, Recti(180, ROW(5) + 54, 10, 60), 0, 0 },
				{ false, 0x1400, 0x0000, Recti(20, ROW(5) + 44, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0000, Recti(180, ROW(5) + 44, 10, 10), 0, 0 },
				{ false, 0x1400, 0x0076, Recti(20, ROW(5) + 114, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0076, Recti(180, ROW(5) + 114, 10, 10), 0, 0 },
				{ true,  0x02aa, 0x0074, Recti(208, ROW(5) + 52, 154, 64), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(210, ROW(5) + 44, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(210, ROW(5) + 114, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(306, ROW(5) + 44, 54, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(306, ROW(5) + 114, 54, 10), 0, 0 },
				{ false, 0x1400, 0x0010, Recti(200, ROW(5) + 54, 10, 60), 0, 0 },
				{ false, 0x1476, 0x0010, Recti(360, ROW(5) + 54, 10, 60), 0, 0 },
				{ false, 0x1400, 0x0000, Recti(200, ROW(5) + 44, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0000, Recti(360, ROW(5) + 44, 10, 10), 0, 0 },
				{ false, 0x1400, 0x0076, Recti(200, ROW(5) + 114, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0076, Recti(360, ROW(5) + 114, 10, 10), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(5), 32, 48), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(0, ROW(5) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(128, ROW(5) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(256, ROW(5) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(384, ROW(5) + 133, 32, 19), 0, 0 }
			};
			const LevelPiece SHIP_2[] =
			{
				{ false, 0x3200, 0x0300, Recti(0, ROW(0), 128, 128), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(128, ROW(0), 128, 128), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(256, ROW(0), 128, 128), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(384, ROW(0), 32, 128), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(0, ROW(0) + 128, 128, 24), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(128, ROW(0) + 128, 128, 24), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(256, ROW(0) + 128, 128, 24), 110, 0 },
				{ false, 0x3200, 0x0300, Recti(384, ROW(0) + 128, 32, 24), 110, 0 },
				{ false, 0x1080, 0x0580, Recti(0, ROW(0), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(128, ROW(0), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(256, ROW(0), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(384, ROW(0), 32, 32), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(0, ROW(0) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(128, ROW(0) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(256, ROW(0) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(384, ROW(0) + 135, 32, 17), 0, 0 },
				{ false, 0x1f80, 0x0100, Recti(0, ROW(1) + 7, 128, 128), 90, 0 },
				{ false, 0x1f80, 0x0100, Recti(128, ROW(1) + 7, 128, 128), 90, 0 },
				{ false, 0x1f80, 0x0100, Recti(256, ROW(1) + 7, 128, 128), 90, 0 },
				{ false, 0x1f80, 0x0100, Recti(384, ROW(1) + 7, 32, 128), 90, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(1), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(1), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(1), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(1), 32, 48), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(0, ROW(1) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(128, ROW(1) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(256, ROW(1) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(384, ROW(1) + 133, 32, 19), 0, 0 },
				{ false, 0x1d80, 0x0580, Recti(0, ROW(2) + 7, 128, 128), 120, 0 },
				{ false, 0x1d80, 0x0580, Recti(128, ROW(2) + 7, 128, 128), 120, 0 },
				{ false, 0x1d80, 0x0580, Recti(256, ROW(2) + 7, 128, 128), 120, 0 },
				{ false, 0x1d80, 0x0580, Recti(384, ROW(2) + 7, 32, 128), 120, 0 },
				{ false, 0x1080, 0x0580, Recti(0, ROW(2), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(128, ROW(2), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(256, ROW(2), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(384, ROW(2), 32, 32), 0, 0 },
				{ false, 0x3020, 0x01a8, Recti(184, ROW(2) + 48, 48, 64), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(186, ROW(2) + 40, 44, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(186, ROW(2) + 110, 44, 10), 0, 0 },
				{ false, 0x1400, 0x0010, Recti(176, ROW(2) + 50, 10, 60), 0, 0 },
				{ false, 0x1476, 0x0010, Recti(230, ROW(2) + 50, 10, 60), 0, 0 },
				{ false, 0x1400, 0x0000, Recti(176, ROW(2) + 40, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0000, Recti(230, ROW(2) + 40, 10, 10), 0, 0 },
				{ false, 0x1400, 0x0076, Recti(176, ROW(2) + 110, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0076, Recti(230, ROW(2) + 110, 10, 10), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(0, ROW(2) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(128, ROW(2) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(256, ROW(2) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(384, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x1900, 0x0000, Recti(0, ROW(3) + 7, 128, 128), 110, 0 },
				{ false, 0x1900, 0x0000, Recti(128, ROW(3) + 7, 128, 128), 110, 0 },
				{ false, 0x1900, 0x0000, Recti(256, ROW(3) + 7, 128, 128), 110, 0 },
				{ false, 0x1900, 0x0000, Recti(384, ROW(3) + 7, 32, 128), 110, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(3), 32, 48), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(0, ROW(3) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(128, ROW(3) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(256, ROW(3) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(384, ROW(3) + 135, 32, 17), 0, 0 },
				{ false, 0x0180, 0x0500, Recti(0, ROW(4), 128, 128), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(128, ROW(4), 128, 128), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(256, ROW(4), 128, 128), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(384, ROW(4), 32, 128), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(0, ROW(4) + 128, 128, 24), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(128, ROW(4) + 128, 128, 24), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(256, ROW(4) + 128, 128, 24), 40, 0 },
				{ false, 0x0180, 0x0500, Recti(384, ROW(4) + 128, 32, 24), 40, 0 },
				{ true,  0x0228, 0x0074, Recti(68, ROW(4) + 56, 104, 54), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(70, ROW(4) + 48, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(70, ROW(4) + 108, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(166, ROW(4) + 48, 4, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(166, ROW(4) + 108, 4, 10), 0, 0 },
				{ false, 0x1400, 0x0010, Recti(60, ROW(4) + 58, 10, 50), 0, 0 },
				{ false, 0x1476, 0x0010, Recti(170, ROW(4) + 58, 10, 50), 0, 0 },
				{ false, 0x1400, 0x0000, Recti(60, ROW(4) + 48, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0000, Recti(170, ROW(4) + 48, 10, 10), 0, 0 },
				{ false, 0x1400, 0x0076, Recti(60, ROW(4) + 108, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0076, Recti(170, ROW(4) + 108, 10, 10), 0, 0 },
				{ true,  0x0296, 0x0074, Recti(264, ROW(4) + 56, 104, 54), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(266, ROW(4) + 48, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(266, ROW(4) + 108, 96, 10), 0, 0 },
				{ false, 0x1410, 0x0000, Recti(362, ROW(4) + 48, 4, 10), 0, 0 },
				{ false, 0x1410, 0x0076, Recti(362, ROW(4) + 108, 4, 10), 0, 0 },
				{ false, 0x1400, 0x0010, Recti(256, ROW(4) + 58, 10, 50), 0, 0 },
				{ false, 0x1476, 0x0010, Recti(366, ROW(4) + 58, 10, 50), 0, 0 },
				{ false, 0x1400, 0x0000, Recti(256, ROW(4) + 48, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0000, Recti(366, ROW(4) + 48, 10, 10), 0, 0 },
				{ false, 0x1400, 0x0076, Recti(256, ROW(4) + 108, 10, 10), 0, 0 },
				{ false, 0x1476, 0x0076, Recti(366, ROW(4) + 108, 10, 10), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(4), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(4), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(4), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(4), 32, 48), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(0, ROW(4) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(128, ROW(4) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(256, ROW(4) + 133, 128, 19), 0, 0 },
				{ false, 0x1180, 0x039e, Recti(384, ROW(4) + 133, 32, 19), 0, 0 },
				{ false, 0x3200, 0x0300, Recti(0, ROW(5), 128, 128), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(128, ROW(5), 128, 128), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(256, ROW(5), 128, 128), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(384, ROW(5), 32, 128), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(0, ROW(5) + 128, 128, 24), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(128, ROW(5) + 128, 128, 24), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(256, ROW(5) + 128, 128, 24), 90, 0 },
				{ false, 0x3200, 0x0300, Recti(384, ROW(5) + 128, 32, 24), 90, 0 },
				{ false, 0x1080, 0x0300, Recti(0, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(128, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(256, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(384, ROW(5), 32, 48), 0, 0 },
				{ false, 0x3b00, 0x0200, Recti(0, ROW(5) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece SHIP_3[] =
			{
				{ true,  0x0240, 0x0060, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x2900, 0x0840, Recti(300, ROW(0) + 71, 64, 64), 0, 0 },
				{ false, 0x3b00, 0x0200, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0220, 0x0060, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(0, ROW(1), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(128, ROW(1), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(256, ROW(1), 128, 32), 0, 0 },
				{ false, 0x1080, 0x0580, Recti(384, ROW(1), 32, 32), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(0, ROW(1) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(128, ROW(1) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(256, ROW(1) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(384, ROW(1) + 135, 32, 17), 0, 0 },
				{ false, 0x1100, 0x0480, Recti(0, ROW(2) + 7, 128, 128), 110, 0 },
				{ false, 0x1100, 0x0480, Recti(128, ROW(2) + 7, 128, 128), 110, 0 },
				{ false, 0x1100, 0x0480, Recti(256, ROW(2) + 7, 128, 128), 110, 0 },
				{ false, 0x1100, 0x0480, Recti(384, ROW(2) + 7, 32, 128), 110, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(2), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(2), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(2), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(2), 32, 48), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(0, ROW(2) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(128, ROW(2) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(256, ROW(2) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(384, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x0180, 0x0500, Recti(0, ROW(3), 128, 128), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(128, ROW(3), 128, 128), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(256, ROW(3), 128, 128), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(384, ROW(3), 32, 128), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(0, ROW(3) + 128, 128, 24), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(128, ROW(3) + 128, 128, 24), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(256, ROW(3) + 128, 128, 24), 50, 0 },
				{ false, 0x0180, 0x0500, Recti(384, ROW(3) + 128, 32, 24), 50, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(3), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(3), 32, 48), 0, 0 },
				{ false, 0x3b00, 0x0200, Recti(0, ROW(3) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x02b0, Recti(0, ROW(4), 416, 152), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(0, ROW(4), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(128, ROW(4), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(256, ROW(4), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(384, ROW(4), 32, 48), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(0, ROW(4) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(128, ROW(4) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(256, ROW(4) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(384, ROW(4) + 135, 32, 17), 0, 0 },
				{ false, 0x0980, 0x0500, Recti(0, ROW(5) + 7, 128, 128), 120, 0 },
				{ false, 0x0980, 0x0500, Recti(128, ROW(5) + 7, 128, 128), 120, 0 },
				{ false, 0x0980, 0x0500, Recti(256, ROW(5) + 7, 128, 128), 120, 0 },
				{ false, 0x0980, 0x0500, Recti(384, ROW(5) + 7, 32, 128), 120, 0 },
				{ false, 0x1180, 0x0600, Recti(0, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(128, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(256, ROW(5), 128, 48), 0, 0 },
				{ false, 0x1180, 0x0600, Recti(384, ROW(5), 32, 48), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(0, ROW(5) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(128, ROW(5) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(256, ROW(5) + 135, 128, 17), 0, 0 },
				{ false, 0x1180, 0x00e0, Recti(384, ROW(5) + 135, 32, 17), 0, 0 }
			};
			const LevelPiece SHIP_4[] =
			{
				{ false, 0x3008, 0x01a0, Recti(0, ROW(0), 112, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(112, ROW(0), 112, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(224, ROW(0), 112, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(336, ROW(0), 80, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(0, ROW(0) + 64, 112, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(112, ROW(0) + 64, 112, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(224, ROW(0) + 64, 112, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(336, ROW(0) + 64, 80, 64), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(0, ROW(0) + 128, 112, 7), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(112, ROW(0) + 128, 112, 7), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(224, ROW(0) + 128, 112, 7), 50, 0 },
				{ false, 0x3008, 0x01a0, Recti(336, ROW(0) + 128, 80, 7), 50, 0 },
				{ false, 0x1080, 0x0300, Recti(0, ROW(0), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(128, ROW(0), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(256, ROW(0), 128, 48), 0, 0 },
				{ false, 0x1080, 0x0300, Recti(384, ROW(0), 32, 48), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(0, ROW(0) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(128, ROW(0) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(256, ROW(0) + 135, 128, 17), 0, 0 },
				{ false, 0x1000, 0x0760, Recti(384, ROW(0) + 135, 32, 17), 0, 0 },
				{ false, 0x2900, 0x0840, Recti(66, ROW(0) + 71, 64, 64), 0, 0 }
			};
			const LevelPiece PYRAMID[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, 0, W, H), 40, 0 },
				PLACE(0x2980, 0x0180, 0, 40)
			};
			#define PIECES(list) list, sizeof(list) / sizeof(list[0])
			const Batch SHIP_BATCHES[] =
			{
				{ 4, 0, PIECES(SHIP_1), { 1, 2, 4, 5, 6, 8 }, 6 },
				{ 4, 0, PIECES(SHIP_2), { 9, 10, 11, 12, 13, 14 }, 6 },
				{ 4, 0, PIECES(SHIP_3), { 15, 17, 18, 19, 21, 22 }, 6 },
				{ 4, 0, PIECES(SHIP_4), { 23 }, 1 }
			};

			// Ice Cap Station: Ice Cap Zone, and what keeps it warm
			const LevelPiece ICE_1[] =
			{
				{ true,  0x0000, 0x0020, Recti(0, ROW(0), 416, 152), 10, 0 },
				{ false, 0x4420, 0x0639, Recti(0, ROW(0), 416, 135), 0, 0 },
				{ false, 0x4420, 0x06c0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0090, 0x0020, Recti(0, ROW(1), 416, 152), 10, 0 },
				{ false, 0x2ac0, 0x0579, Recti(0, ROW(1), 64, 135), 20, 0 },
				{ false, 0x1b88, 0x07f9, Recti(360, ROW(1), 56, 135), 20, 0 },
				{ false, 0x4430, 0x06b8, Recti(0, ROW(1) + 127, 384, 25), 0, 0 },
				{ false, 0x4430, 0x06b8, Recti(384, ROW(1) + 127, 32, 25), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 60, 0 },
				{ false, 0x1a80, 0x02e9, Recti(0, ROW(2), 416, 135), 70, 0 },
				{ false, 0x1a80, 0x0370, Recti(0, ROW(2) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece ICE_2[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x1ea8, 0x0005, Recti(20, ROW(0) + 33, 76, 102), 20, 0 },
				{ false, 0x1ea8, 0x0005, Recti(300, ROW(0) + 33, 76, 102), 20, 0 },
				{ false, 0x1f28, 0x0015, Recti(120, ROW(0) + 30, 76, 105), 20, 0 },
				{ false, 0x1f28, 0x0015, Recti(210, ROW(0) + 30, 76, 105), 20, 0 },
				{ false, 0x4d60, 0x0578, Recti(0, ROW(0) + 127, 384, 25), 0, 0 },
				{ false, 0x4d60, 0x0578, Recti(384, ROW(0) + 127, 32, 25), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 40, 0 },
				{ false, 0x3e80, 0x02f9, Recti(0, ROW(1), 416, 135), 40, 0 },
				{ false, 0x3e80, 0x0380, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ false, 0x3f00, 0x037e, Recti(0, ROW(1) + 133, 280, 19), 0, 0 },
				{ false, 0x3f00, 0x037e, Recti(280, ROW(1) + 133, 136, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 40, 0 },
				{ false, 0x69c0, 0x0579, Recti(0, ROW(2), 416, 135), 60, 0 },
				{ false, 0x69c0, 0x0600, Recti(0, ROW(2) + 135, 416, 17), 0, 0 },
				{ false, 0x69c0, 0x05fe, Recti(0, ROW(2) + 133, 384, 19), 0, 0 },
				{ false, 0x69c0, 0x05fe, Recti(384, ROW(2) + 133, 32, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 416, 152), 40, 0 },
				{ false, 0x4d60, 0x04f9, Recti(0, ROW(3), 416, 135), 20, 0 },
				{ false, 0x4d60, 0x0580, Recti(0, ROW(3) + 135, 416, 17), 0, 0 },
				{ false, 0x4d60, 0x0578, Recti(0, ROW(3) + 127, 384, 25), 0, 0 },
				{ false, 0x4d60, 0x0578, Recti(384, ROW(3) + 127, 32, 25), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 40, 0 },
				{ false, 0x3800, 0x0679, Recti(0, ROW(4), 416, 135), 60, 0 },
				{ false, 0x3800, 0x0700, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ true,  0x0040, 0x0000, Recti(0, ROW(5), 416, 152), 40, 0 },
				{ false, 0x5120, 0x01f9, Recti(0, ROW(5), 416, 135), 40, 0 },
				{ false, 0x4d60, 0x0578, Recti(0, ROW(5) + 127, 384, 25), 0, 0 },
				{ false, 0x4d60, 0x0578, Recti(384, ROW(5) + 127, 32, 25), 0, 0 }
			};
			const LevelPiece ICE_3[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x0880, 0x0079, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0f9e, 0x0739, Recti(190, ROW(0), 90, 135), 30, 0 },
				{ false, 0x190e, 0x057e, Recti(0, ROW(0) + 133, 250, 19), 0, 0 },
				{ false, 0x190e, 0x057e, Recti(250, ROW(0) + 133, 166, 19), 0, 0 }
			};
			const LevelPiece ICE_4[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x37a0, 0x07f9, Recti(0, ROW(0), 110, 135), 30, 0 },
				{ false, 0x37a0, 0x0880, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x01b8, Recti(0, ROW(1), 416, 152), 40, 0 },
				{ false, 0x1ba0, 0x0079, Recti(0, ROW(1), 96, 135), 50, 0 },
				{ false, 0x1c04, 0x0100, Recti(0, ROW(1) + 135, 256, 17), 0, 0 },
				{ false, 0x1c04, 0x0100, Recti(256, ROW(1) + 135, 160, 17), 0, 0 }
			};

			// Sandopolis Pyramid: Sandopolis Zone, and Lava Reef Zone below
			const LevelPiece PYRAMID_1[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 10, 0 },
				{ false, 0x3280, 0x0339, Recti(0, ROW(0), 416, 135), 70, 0 },
				{ false, 0x3280, 0x03c0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x00b0, Recti(0, ROW(1), 416, 152), 10, 0 },
				{ false, 0x33c0, 0x0ab9, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x33c0, 0x0b40, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ true,  0x0060, 0x00b0, Recti(0, ROW(2), 416, 152), 10, 0 },
				{ false, 0x1a40, 0x0539, Recti(0, ROW(2), 416, 135), 70, 0 },
				{ false, 0x1a40, 0x05c0, Recti(0, ROW(2) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece PYRAMID_2[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x4e80, 0x06b9, Recti(0, ROW(0), 416, 135), 40, 0 },
				{ false, 0x4e80, 0x0740, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 50, 0 },
				{ false, 0x2fa0, 0x0439, Recti(0, ROW(1), 416, 135), 40, 0 },
				{ false, 0x2fa0, 0x04c0, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 40, 0 },
				{ false, 0x5240, 0x06b9, Recti(0, ROW(2), 416, 135), 40, 0 },
				{ false, 0x5240, 0x0740, Recti(0, ROW(2) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 416, 152), 40, 0 },
				{ false, 0x5680, 0x0539, Recti(0, ROW(3), 416, 135), 40, 0 },
				{ false, 0x5680, 0x05c0, Recti(0, ROW(3) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 40, 0 },
				{ false, 0x5580, 0x02f9, Recti(0, ROW(4), 416, 135), 60, 0 },
				{ false, 0x5580, 0x0380, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(5), 416, 152), 40, 0 },
				{ false, 0x0c00, 0x0339, Recti(0, ROW(5), 416, 135), 40, 0 },
				{ false, 0x0c00, 0x03c0, Recti(0, ROW(5) + 135, 256, 17), 0, 0 },
				{ false, 0x0c00, 0x03c0, Recti(256, ROW(5) + 135, 160, 17), 0, 0 }
			};
			const LevelPiece PYRAMID_3[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x2900, 0x0309, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0ce4, 0x0740, Recti(0, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x0ce4, 0x0740, Recti(192, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x0ce4, 0x0740, Recti(384, ROW(0) + 135, 32, 17), 0, 0 },
				{ false, 0x0dac, 0x06b9, Recti(300, ROW(0), 0, 135), 20, 0 },
				{ true,  0x0000, 0x01c0, Recti(0, ROW(1), 416, 152), 30, 0 },
				{ false, 0x21a0, 0x07f9, Recti(0, ROW(1), 416, 135), 30, 0 },
				{ false, 0x225e, 0x0880, Recti(0, ROW(1) + 135, 192, 17), 0, 0 },
				{ false, 0x225e, 0x0880, Recti(192, ROW(1) + 135, 192, 17), 0, 0 },
				{ false, 0x225e, 0x0880, Recti(384, ROW(1) + 135, 32, 17), 0, 0 }
			};
			const LevelPiece PYRAMID_4[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 30, 0 },
				{ false, 0x0400, 0x07b9, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x0400, 0x0840, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(0, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(192, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(384, ROW(0) + 135, 32, 17), 0, 0 }
			};

			// Death Egg: Death Egg Zone, with some leftovers from Launch Base and the Flying Battery
			const LevelPiece DEATH_EGG_1[] =
			{
				{ true,  0x0154, 0x0000, Recti(0, ROW(0), 40, 152), 0, 0xff000000 },
				{ true,  0x0000, 0x0000, Recti(40, ROW(0), 336, 152), 10, 0 },
				{ true,  0x0154, 0x0000, Recti(376, ROW(0), 40, 152), 0, 0xff000000 },
				{ false, 0x2b00, 0x09f9, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x2b00, 0x0a80, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0154, 0x0000, Recti(0, ROW(1), 40, 152), 0, 0xff000000 },
				{ true,  0x0000, 0x0000, Recti(40, ROW(1), 336, 152), 10, 0 },
				{ true,  0x0154, 0x0000, Recti(376, ROW(1), 40, 152), 0, 0xff000000 },
				{ false, 0x1e40, 0x09d9, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x1e40, 0x0a60, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ true,  0x0154, 0x0000, Recti(0, ROW(2), 40, 152), 0, 0xff000000 },
				{ true,  0x0000, 0x0000, Recti(40, ROW(2), 336, 152), 10, 0 },
				{ true,  0x0154, 0x0000, Recti(376, ROW(2), 40, 152), 0, 0xff000000 },
				{ false, 0x2ec0, 0x0399, Recti(0, ROW(2), 416, 135), 10, 0 },
				{ false, 0x2ec0, 0x0420, Recti(0, ROW(2) + 135, 416, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(0, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(32, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(64, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(96, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(128, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(160, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(192, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(224, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(256, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(288, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(320, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(352, ROW(2) + 135, 32, 17), 0, 0 },
				{ false, 0x2ede, 0x0420, Recti(384, ROW(2) + 135, 32, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 416, 152), 60, 0 },
				{ false, 0x0000, 0x06b9, Recti(0, ROW(3), 416, 135), 60, 0 },
				{ false, 0x0000, 0x0740, Recti(0, ROW(3) + 135, 416, 17), 0, 0 },
				{ true,  0x0154, 0x0000, Recti(0, ROW(4), 40, 152), 0, 0xff000000 },
				{ true,  0x0000, 0x0000, Recti(40, ROW(4), 336, 152), 10, 0 },
				{ true,  0x0154, 0x0000, Recti(376, ROW(4), 40, 152), 0, 0xff000000 },
				{ false, 0x2760, 0x04f9, Recti(0, ROW(4), 416, 135), 10, 0 },
				{ false, 0x2760, 0x0580, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ false, 0x2828, 0x0580, Recti(0, ROW(4) + 135, 192, 17), 0, 0 },
				{ false, 0x2828, 0x0580, Recti(192, ROW(4) + 135, 192, 17), 0, 0 },
				{ false, 0x2828, 0x0580, Recti(384, ROW(4) + 135, 32, 17), 0, 0 }
			};
			const LevelPiece DEATH_EGG_2[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 60, 0 },
				{ false, 0x3640, 0x02b9, Recti(0, ROW(0), 416, 135), 60, 0 },
				{ false, 0x3640, 0x0340, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 320, 152), 20, 0 },
				{ true,  0x0000, 0x0000, Recti(320, ROW(1), 96, 152), 20, 0 },
				{ false, 0x0ec0, 0x0839, Recti(0, ROW(1), 416, 135), 30, 0 },
				{ false, 0x0ec0, 0x08c0, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ false, 0x0ec0, 0x08c0, Recti(0, ROW(1) + 135, 192, 17), 0, 0 },
				{ false, 0x0ec0, 0x08c0, Recti(192, ROW(1) + 135, 192, 17), 0, 0 },
				{ false, 0x0ec0, 0x08c0, Recti(384, ROW(1) + 135, 32, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 320, 152), 20, 0 },
				{ true,  0x0000, 0x0000, Recti(320, ROW(2), 96, 152), 20, 0 },
				{ false, 0x1740, 0x0339, Recti(0, ROW(2), 416, 135), 30, 0 },
				{ false, 0x1740, 0x03c0, Recti(0, ROW(2) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 320, 152), 20, 0 },
				{ true,  0x0000, 0x0000, Recti(320, ROW(3), 96, 152), 20, 0 },
				{ false, 0x1e40, 0x0719, Recti(0, ROW(3), 416, 135), 30, 0 },
				{ false, 0x1e40, 0x07a0, Recti(0, ROW(3) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece DEATH_EGG_3[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 30, 0 },
				{ false, 0x40a0, 0x0379, Recti(0, ROW(0), 416, 135), 50, 0 },
				{ false, 0x40a0, 0x0400, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 30, 0 },
				{ false, 0x3ac0, 0x0779, Recti(0, ROW(1), 416, 135), 60, 0 },
				{ false, 0x3ac0, 0x0800, Recti(0, ROW(1) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece DEATH_EGG_4[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x28c0, 0x05f9, Recti(0, ROW(0), 416, 135), 50, 0 },
				{ false, 0x28c0, 0x0680, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ false, 0x2924, 0x0680, Recti(0, ROW(0) + 135, 256, 17), 0, 0 },
				{ false, 0x2924, 0x0680, Recti(256, ROW(0) + 135, 160, 17), 0, 0 }
			};

			// The big ones. Some of their gaps are stone
			const LevelPiece LAUNCH_1[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x17a0, 0x0039, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x1800, 0x00c0, Recti(0, ROW(0) + 135, 320, 17), 0, 0 },
				{ false, 0x1800, 0x00c0, Recti(320, ROW(0) + 135, 96, 17), 0, 0 },
				{ true,  0x0060, 0x0000, Recti(0, ROW(1), 416, 152), 20, 0 },
				{ false, 0x3bc0, 0x0179, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x3c00, 0x0200, Recti(0, ROW(1) + 135, 320, 17), 0, 0 },
				{ false, 0x3c00, 0x0200, Recti(320, ROW(1) + 135, 96, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 20, 0 },
				{ false, 0x4260, 0x0079, Recti(0, ROW(2), 416, 135), 30, 0 },
				{ false, 0x4260, 0x0100, Recti(0, ROW(2) + 135, 416, 17), 0, 0 },
				{ false, 0x42c0, 0x0100, Recti(0, ROW(2) + 135, 288, 17), 0, 0 },
				{ false, 0x42c0, 0x0100, Recti(288, ROW(2) + 135, 128, 17), 0, 0 },
				{ true,  0x0080, 0x0000, Recti(0, ROW(3), 416, 152), 20, 0 },
				{ false, 0x2820, 0x03f9, Recti(0, ROW(3), 416, 135), 10, 0 },
				{ false, 0x2880, 0x0480, Recti(0, ROW(3) + 135, 256, 17), 0, 0 },
				{ false, 0x2880, 0x0480, Recti(256, ROW(3) + 135, 160, 17), 0, 0 },
				{ true,  0x0020, 0x0000, Recti(0, ROW(4), 416, 152), 20, 0 },
				{ false, 0x0d00, 0x0579, Recti(0, ROW(4), 416, 135), 10, 0 },
				{ false, 0x0d80, 0x0600, Recti(0, ROW(4) + 135, 256, 17), 0, 0 },
				{ false, 0x0d80, 0x0600, Recti(256, ROW(4) + 135, 160, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(5), 416, 152), 20, 0 },
				{ false, 0x3360, 0x0239, Recti(0, ROW(5), 416, 135), 40, 0 },
				{ false, 0x3360, 0x02c0, Recti(0, ROW(5) + 135, 416, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(0, ROW(5) + 135, 320, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(320, ROW(5) + 135, 96, 17), 0, 0 }
			};
			const LevelPiece LAUNCH_2[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x42e0, 0x04b9, Recti(0, ROW(0), 416, 135), 50, 0 },
				{ false, 0x42e0, 0x0540, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(0, ROW(0) + 135, 320, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(320, ROW(0) + 135, 96, 17), 0, 0 },
				{ true,  0x0040, 0x0000, Recti(0, ROW(1), 416, 152), 20, 0 },
				{ false, 0x1660, 0x0179, Recti(0, ROW(1), 416, 135), 20, 0 },
				{ false, 0x1700, 0x0200, Recti(0, ROW(1) + 135, 256, 17), 0, 0 },
				{ false, 0x1700, 0x0200, Recti(256, ROW(1) + 135, 160, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 20, 0 },
				{ false, 0x2540, 0x0939, Recti(0, ROW(2), 416, 135), 30, 0 },
				{ false, 0x25e0, 0x09c0, Recti(0, ROW(2) + 135, 192, 17), 0, 0 },
				{ false, 0x25e0, 0x09c0, Recti(192, ROW(2) + 135, 192, 17), 0, 0 },
				{ false, 0x25e0, 0x09c0, Recti(384, ROW(2) + 135, 32, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 416, 152), 20, 0 },
				{ false, 0x40e0, 0x05b9, Recti(0, ROW(3), 416, 135), 50, 0 },
				{ false, 0x40e0, 0x0640, Recti(0, ROW(3) + 135, 416, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(0, ROW(3) + 135, 320, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(320, ROW(3) + 135, 96, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 20, 0 },
				{ false, 0x3aa0, 0x0779, Recti(0, ROW(4), 416, 135), 40, 0 },
				{ false, 0x3aa0, 0x0800, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ false, 0x3ac0, 0x0800, Recti(0, ROW(4) + 135, 384, 17), 0, 0 },
				{ false, 0x3ac0, 0x0800, Recti(384, ROW(4) + 135, 32, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(5), 416, 152), 20, 0 },
				{ false, 0x3b80, 0x0a79, Recti(0, ROW(5), 416, 135), 60, 0 },
				{ false, 0x3b80, 0x0b00, Recti(0, ROW(5) + 135, 416, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(0, ROW(5) + 135, 320, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(320, ROW(5) + 135, 96, 17), 0, 0 }
			};
			const LevelPiece LAUNCH_3[] =
			{
				{ true,  0x0090, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x1120, 0x0839, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x11a0, 0x08c0, Recti(0, ROW(0) + 135, 256, 17), 0, 0 },
				{ false, 0x11a0, 0x08c0, Recti(256, ROW(0) + 135, 160, 17), 0, 0 }
			};
			const LevelPiece LAUNCH_4[] =
			{
				{ true,  0x0040, 0x0100, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x0600, 0x0579, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0600, 0x0600, Recti(0, ROW(0) + 135, 384, 17), 0, 0 },
				{ false, 0x0600, 0x0600, Recti(384, ROW(0) + 135, 32, 17), 0, 0 },
				{ true,  0x0000, 0x0100, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x3460, 0x03f9, Recti(0, ROW(1), 416, 135), 20, 0 },
				{ false, 0x3500, 0x0480, Recti(0, ROW(1) + 135, 256, 17), 0, 0 },
				{ false, 0x3500, 0x0480, Recti(256, ROW(1) + 135, 160, 17), 0, 0 },
				{ true,  0x0000, 0x0200, Recti(0, ROW(2), 416, 152), 0, 0 },
				{ false, 0x2580, 0x06f9, Recti(0, ROW(2), 416, 135), 20, 0 },
				{ false, 0x2580, 0x0780, Recti(0, ROW(2) + 135, 320, 17), 0, 0 },
				{ false, 0x2580, 0x0780, Recti(320, ROW(2) + 135, 96, 17), 0, 0 },
				{ true,  0x0090, 0x0208, Recti(0, ROW(3), 416, 152), 0, 0 },
				{ false, 0x2aa0, 0x0a39, Recti(0, ROW(3), 416, 135), 20, 0 },
				{ false, 0x2b00, 0x0ac0, Recti(0, ROW(3) + 135, 256, 17), 0, 0 },
				{ false, 0x2b00, 0x0ac0, Recti(256, ROW(3) + 135, 160, 17), 0, 0 }
			};
			const LevelPiece LAUNCH_5[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x37a0, 0x07f9, Recti(0, ROW(0), 110, 135), 30, 0 },
				{ false, 0x37a0, 0x0880, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x01b8, Recti(0, ROW(1), 416, 152), 40, 0 },
				{ false, 0x1ba0, 0x0079, Recti(0, ROW(1), 96, 135), 50, 0 },
				{ false, 0x1c04, 0x0100, Recti(0, ROW(1) + 135, 256, 17), 0, 0 },
				{ false, 0x1c04, 0x0100, Recti(256, ROW(1) + 135, 160, 17), 0, 0 }
			};
			const LevelPiece LAUNCH_6[] =
			{
				{ false, 0x1660, 0x0179, Recti(0, ROW(0), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(64, ROW(0), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(128, ROW(0), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(192, ROW(0), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(256, ROW(0), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(320, ROW(0), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(384, ROW(0), 32, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(0, ROW(0) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(64, ROW(0) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(128, ROW(0) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(192, ROW(0) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(256, ROW(0) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(320, ROW(0) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(384, ROW(0) + 128, 32, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(0, ROW(1), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(64, ROW(1), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(128, ROW(1), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(192, ROW(1), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(256, ROW(1), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(320, ROW(1), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(384, ROW(1), 32, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(0, ROW(1) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(64, ROW(1) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(128, ROW(1) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(192, ROW(1) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(256, ROW(1) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(320, ROW(1) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(384, ROW(1) + 128, 32, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(0, ROW(2), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(64, ROW(2), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(128, ROW(2), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(192, ROW(2), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(256, ROW(2), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(320, ROW(2), 64, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(384, ROW(2), 32, 128), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(0, ROW(2) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(64, ROW(2) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(128, ROW(2) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(192, ROW(2) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(256, ROW(2) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(320, ROW(2) + 128, 64, 24), 120, 0 },
				{ false, 0x1660, 0x0179, Recti(384, ROW(2) + 128, 32, 24), 120, 0 }
			};
			const LevelPiece GARDEN_1[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x2360, 0x0059, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0f80, 0x054c, Recti(0, ROW(0) + 131, 256, 21), 0, 0 },
				{ false, 0x0f80, 0x054c, Recti(256, ROW(0) + 131, 160, 21), 0, 0 },
				{ true,  0x0040, 0x0000, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x1b20, 0x0219, Recti(0, ROW(1), 416, 135), 0, 0 },
				{ false, 0x0f80, 0x054c, Recti(0, ROW(1) + 131, 256, 21), 0, 0 },
				{ false, 0x0f80, 0x054c, Recti(256, ROW(1) + 131, 160, 21), 0, 0 },
				{ true,  0x0090, 0x0000, Recti(0, ROW(2), 416, 152), 0, 0 },
				{ false, 0x2f60, 0x03d9, Recti(0, ROW(2), 416, 135), 0, 0 },
				{ false, 0x0f80, 0x054c, Recti(0, ROW(2) + 131, 256, 21), 0, 0 },
				{ false, 0x0f80, 0x054c, Recti(256, ROW(2) + 131, 160, 21), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 416, 152), 40, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(3), 416, 135), 50, 0 },
				{ false, 0x18c0, 0x0600, Recti(0, ROW(3) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 0, 0 },
				{ false, 0x15a0, 0x0649, Recti(0, ROW(4), 416, 135), 30, 0 },
				{ false, 0x15a0, 0x06d0, Recti(0, ROW(4) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece GARDEN_2[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x1b20, 0x0349, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x1b20, 0x03d0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0020, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x0e80, 0x0809, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x0f00, 0x088c, Recti(0, ROW(1) + 131, 256, 21), 0, 0 },
				{ false, 0x0f00, 0x088c, Recti(256, ROW(1) + 131, 160, 21), 0, 0 },
				{ true,  0x0040, 0x0020, Recti(0, ROW(2), 416, 152), 0, 0 },
				{ false, 0x0ae0, 0x0cc9, Recti(0, ROW(2), 416, 135), 10, 0 },
				{ false, 0x0b40, 0x0d4c, Recti(0, ROW(2) + 131, 320, 21), 0, 0 },
				{ false, 0x0b40, 0x0d4c, Recti(320, ROW(2) + 131, 96, 21), 0, 0 },
				{ true,  0x0020, 0x0020, Recti(0, ROW(3), 416, 152), 0, 0 },
				{ false, 0x2180, 0x0609, Recti(0, ROW(3), 416, 135), 10, 0 },
				{ false, 0x0b40, 0x0d4c, Recti(0, ROW(3) + 131, 320, 21), 0, 0 },
				{ false, 0x0b40, 0x0d4c, Recti(320, ROW(3) + 131, 96, 21), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 0, 0 },
				{ false, 0x1e60, 0x08e9, Recti(0, ROW(4), 416, 135), 40, 0 },
				{ false, 0x1e60, 0x0970, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ true,  0x0060, 0x0020, Recti(0, ROW(5), 416, 152), 0, 0 },
				{ false, 0x1120, 0x0a89, Recti(0, ROW(5), 416, 135), 10, 0 },
				{ false, 0x1140, 0x0b0c, Recti(0, ROW(5) + 131, 256, 21), 0, 0 },
				{ false, 0x1140, 0x0b0c, Recti(256, ROW(5) + 131, 160, 21), 0, 0 }
			};
			const LevelPiece GARDEN_3[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x2c00, 0x0e49, Recti(0, ROW(0), 416, 135), 40, 0 },
				{ false, 0x2c00, 0x0ed0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0010, 0x0020, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x1d80, 0x0649, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x1da0, 0x06cc, Recti(0, ROW(1) + 131, 384, 21), 0, 0 },
				{ false, 0x1da0, 0x06cc, Recti(384, ROW(1) + 131, 32, 21), 0, 0 }
			};
			const LevelPiece GARDEN_4[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x2900, 0x0309, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0ce4, 0x0740, Recti(0, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x0ce4, 0x0740, Recti(192, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x0ce4, 0x0740, Recti(384, ROW(0) + 135, 32, 17), 0, 0 },
				{ true,  0x0000, 0x01c0, Recti(0, ROW(1), 416, 152), 30, 0 },
				{ false, 0x21a0, 0x07f9, Recti(0, ROW(1), 416, 135), 30, 0 },
				{ false, 0x225e, 0x0880, Recti(0, ROW(1) + 135, 192, 17), 0, 0 },
				{ false, 0x225e, 0x0880, Recti(192, ROW(1) + 135, 192, 17), 0, 0 },
				{ false, 0x225e, 0x0880, Recti(384, ROW(1) + 135, 32, 17), 0, 0 }
			};
			const LevelPiece GARDEN_5[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 30, 0 },
				{ false, 0x0400, 0x07b9, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x0400, 0x0840, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(0, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(192, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(384, ROW(0) + 135, 32, 17), 0, 0 }
			};
			const LevelPiece GARDEN_6[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x3040, 0x0379, Recti(0, ROW(0), 300, 135), 20, 0 },
				{ false, 0x3090, 0x03fe, Recti(0, ROW(0) + 133, 240, 19), 0, 0 },
				{ false, 0x3090, 0x03fe, Recti(240, ROW(0) + 133, 176, 19), 0, 0 }
			};
			const LevelPiece GARDEN_7[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x42e0, 0x0739, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x42e0, 0x07c0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece GARDEN_8[] =
			{
				{ false, 0x18c0, 0x0579, Recti(0, ROW(0), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(0), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(0), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(0), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(0), 32, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(0) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(0) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(0) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(0) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(0) + 128, 32, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(1), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(1), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(1), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(1), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(1), 32, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(1) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(1) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(1) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(1) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(1) + 128, 32, 24), 120, 0 }
			};
			const LevelPiece HYDRO_1[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x1520, 0x00f9, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x190e, 0x057e, Recti(0, ROW(0) + 133, 250, 19), 0, 0 },
				{ false, 0x190e, 0x057e, Recti(250, ROW(0) + 133, 166, 19), 0, 0 },
				{ true,  0x0040, 0x0000, Recti(0, ROW(1), 416, 152), 20, 0 },
				{ false, 0x2520, 0x05f9, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x190e, 0x057e, Recti(0, ROW(1) + 133, 250, 19), 0, 0 },
				{ false, 0x190e, 0x057e, Recti(250, ROW(1) + 133, 166, 19), 0, 0 },
				{ true,  0x0080, 0x0000, Recti(0, ROW(2), 416, 152), 20, 0 },
				{ false, 0x3040, 0x0379, Recti(0, ROW(2), 416, 135), 10, 0 },
				{ false, 0x3090, 0x03fe, Recti(0, ROW(2) + 133, 240, 19), 0, 0 },
				{ false, 0x3090, 0x03fe, Recti(240, ROW(2) + 133, 176, 19), 0, 0 },
				{ true,  0x0020, 0x0000, Recti(0, ROW(3), 416, 152), 20, 0 },
				{ false, 0x1120, 0x03f9, Recti(0, ROW(3), 416, 135), 10, 0 },
				{ false, 0x118e, 0x047e, Recti(0, ROW(3) + 133, 300, 19), 0, 0 },
				{ false, 0x118e, 0x047e, Recti(300, ROW(3) + 133, 116, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 20, 0 },
				{ false, 0x1d80, 0x08f9, Recti(0, ROW(4), 416, 135), 40, 0 },
				{ false, 0x1e30, 0x097e, Recti(0, ROW(4) + 133, 208, 19), 0, 0 },
				{ false, 0x1e30, 0x097e, Recti(208, ROW(4) + 133, 208, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(5), 416, 152), 20, 0 },
				{ false, 0x1980, 0x0689, Recti(0, ROW(5), 416, 135), 30, 0 },
				{ false, 0x1980, 0x0710, Recti(0, ROW(5) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece HYDRO_2[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x2380, 0x07f9, Recti(64, ROW(0), 352, 135), 20, 0 },
				{ false, 0x190e, 0x057e, Recti(0, ROW(0) + 133, 250, 19), 0, 0 },
				{ false, 0x190e, 0x057e, Recti(250, ROW(0) + 133, 166, 19), 0, 0 },
				{ true,  0x0060, 0x0000, Recti(0, ROW(1), 416, 152), 20, 0 },
				{ false, 0x18a0, 0x04f9, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x190e, 0x057e, Recti(0, ROW(1) + 133, 250, 19), 0, 0 },
				{ false, 0x190e, 0x057e, Recti(250, ROW(1) + 133, 166, 19), 0, 0 }
			};
			const LevelPiece HYDRO_3[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x18e0, 0x0169, Recti(0, ROW(0), 416, 135), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(0) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(0) + 133, 176, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x21c0, 0x02f9, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(1) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(1) + 133, 176, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 0, 0 },
				{ false, 0x3620, 0x0279, Recti(0, ROW(2), 416, 135), 30, 0 },
				{ false, 0x3620, 0x0300, Recti(0, ROW(2) + 135, 416, 17), 0, 0 },
				{ false, 0x3684, 0x02fe, Recti(0, ROW(2) + 133, 224, 19), 0, 0 },
				{ false, 0x3684, 0x02fe, Recti(224, ROW(2) + 133, 192, 19), 0, 0 },
				{ true,  0x0040, 0x0000, Recti(0, ROW(3), 416, 152), 0, 0 },
				{ false, 0x1a80, 0x0179, Recti(0, ROW(3), 416, 135), 10, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(3) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(3) + 133, 176, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 0, 0 },
				{ false, 0x2680, 0x0369, Recti(0, ROW(4), 416, 135), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(4) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(4) + 133, 176, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(5), 416, 152), 0, 0 },
				{ false, 0x1580, 0x03f9, Recti(0, ROW(5), 416, 135), 10, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(5) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(5) + 133, 176, 19), 0, 0 }
			};
			const LevelPiece HYDRO_4[] =
			{
				{ true,  0x0020, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x3620, 0x07f9, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(0) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(0) + 133, 176, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x2fa0, 0x0579, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(1) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(1) + 133, 176, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 0, 0 },
				{ false, 0x1f80, 0x0879, Recti(0, ROW(2), 416, 135), 20, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(2) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(2) + 133, 176, 19), 0, 0 }
			};
			const LevelPiece HYDRO_5[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 60, 0 },
				{ false, 0x1a80, 0x02e9, Recti(0, ROW(0), 416, 135), 70, 0 },
				{ false, 0x1a80, 0x0370, Recti(0, ROW(0) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece HYDRO_6[] =
			{
				{ false, 0x21c0, 0x02f9, Recti(0, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(48, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(96, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(144, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(192, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(240, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(288, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(336, ROW(0), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(384, ROW(0), 32, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(0, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(48, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(96, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(144, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(192, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(240, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(288, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(336, ROW(0) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(384, ROW(0) + 128, 32, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(0, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(48, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(96, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(144, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(192, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(240, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(288, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(336, ROW(1), 48, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(384, ROW(1), 32, 128), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(0, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(48, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(96, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(144, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(192, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(240, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(288, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(336, ROW(1) + 128, 48, 24), 120, 0 },
				{ false, 0x21c0, 0x02f9, Recti(384, ROW(1) + 128, 32, 24), 120, 0 }
			};
			// The island: rooms of the others, sorted by their acts
			const LevelPiece ISLAND_1[] =
			{
				{ true,  0x0020, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x1120, 0x03f9, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x118e, 0x047e, Recti(0, ROW(0) + 133, 300, 19), 0, 0 },
				{ false, 0x118e, 0x047e, Recti(300, ROW(0) + 133, 116, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 20, 0 },
				{ false, 0x1d80, 0x08f9, Recti(0, ROW(1), 416, 135), 40, 0 },
				{ false, 0x1e30, 0x097e, Recti(0, ROW(1) + 133, 208, 19), 0, 0 },
				{ false, 0x1e30, 0x097e, Recti(208, ROW(1) + 133, 208, 19), 0, 0 },
				{ true,  0x0040, 0x0000, Recti(0, ROW(2), 416, 152), 20, 0 },
				{ false, 0x2520, 0x05f9, Recti(0, ROW(2), 416, 135), 10, 0 },
				{ false, 0x190e, 0x057e, Recti(0, ROW(2) + 133, 250, 19), 0, 0 },
				{ false, 0x190e, 0x057e, Recti(250, ROW(2) + 133, 166, 19), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(3), 416, 152), 20, 0 },
				{ false, 0x3040, 0x0379, Recti(0, ROW(3), 300, 135), 20, 0 },
				{ false, 0x3090, 0x03fe, Recti(0, ROW(3) + 133, 240, 19), 0, 0 },
				{ false, 0x3090, 0x03fe, Recti(240, ROW(3) + 133, 176, 19), 0, 0 }
			};
			const LevelPiece ISLAND_2[] =
			{
				{ true,  0x0020, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x3620, 0x07f9, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x300e, 0x05fe, Recti(0, ROW(0) + 133, 240, 19), 0, 0 },
				{ false, 0x300e, 0x05fe, Recti(240, ROW(0) + 133, 176, 19), 0, 0 }
			};
			const LevelPiece ISLAND_3[] =
			{
				{ true,  0x0000, 0x0020, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x0e80, 0x0809, Recti(0, ROW(0), 416, 135), 10, 0 },
				{ false, 0x0f00, 0x088c, Recti(0, ROW(0) + 131, 256, 21), 0, 0 },
				{ false, 0x0f00, 0x088c, Recti(256, ROW(0) + 131, 160, 21), 0, 0 },
				{ true,  0x0010, 0x0020, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x1d80, 0x0649, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x1da0, 0x06cc, Recti(0, ROW(1) + 131, 384, 21), 0, 0 },
				{ false, 0x1da0, 0x06cc, Recti(384, ROW(1) + 131, 32, 21), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(2), 416, 152), 0, 0 },
				{ false, 0x1e60, 0x08e9, Recti(0, ROW(2), 416, 135), 40, 0 },
				{ false, 0x1e60, 0x0970, Recti(0, ROW(2) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece ISLAND_4[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x2360, 0x0059, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0f80, 0x054c, Recti(0, ROW(0) + 131, 256, 21), 0, 0 },
				{ false, 0x0f80, 0x054c, Recti(256, ROW(0) + 131, 160, 21), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 40, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(1), 416, 135), 50, 0 },
				{ false, 0x18c0, 0x0600, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(2), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(2), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(2), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(2), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(2), 32, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(2) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(2) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(2) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(2) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(2) + 128, 32, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(3), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(3), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(3), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(3), 96, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(3), 32, 128), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(0, ROW(3) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(96, ROW(3) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(192, ROW(3) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(288, ROW(3) + 128, 96, 24), 120, 0 },
				{ false, 0x18c0, 0x0579, Recti(384, ROW(3) + 128, 32, 24), 120, 0 }
			};
			const LevelPiece ISLAND_5[] =
			{
				{ true,  0x0000, 0x01b8, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x37a0, 0x07f9, Recti(0, ROW(0), 110, 135), 30, 0 },
				{ false, 0x37a0, 0x0880, Recti(0, ROW(0) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece ISLAND_6[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x1ea8, 0x0005, Recti(20, ROW(0) + 33, 76, 102), 20, 0 },
				{ false, 0x1ea8, 0x0005, Recti(300, ROW(0) + 33, 76, 102), 20, 0 },
				{ false, 0x1f28, 0x0015, Recti(120, ROW(0) + 30, 76, 105), 20, 0 },
				{ false, 0x1f28, 0x0015, Recti(210, ROW(0) + 30, 76, 105), 20, 0 },
				{ false, 0x4d60, 0x0578, Recti(0, ROW(0) + 127, 384, 25), 0, 0 },
				{ false, 0x4d60, 0x0578, Recti(384, ROW(0) + 127, 32, 25), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 40, 0 },
				{ false, 0x69c0, 0x0579, Recti(0, ROW(1), 416, 135), 60, 0 },
				{ false, 0x69c0, 0x0600, Recti(0, ROW(1) + 135, 416, 17), 0, 0 },
				{ false, 0x69c0, 0x05fe, Recti(0, ROW(1) + 133, 384, 19), 0, 0 },
				{ false, 0x69c0, 0x05fe, Recti(384, ROW(1) + 133, 32, 19), 0, 0 }
			};
			const LevelPiece ISLAND_7[] =
			{
				{ true,  0x0000, 0x0020, Recti(0, ROW(0), 416, 152), 10, 0 },
				{ false, 0x4420, 0x0639, Recti(0, ROW(0), 416, 135), 0, 0 },
				{ false, 0x4420, 0x06c0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece ISLAND_8[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 20, 0 },
				{ false, 0x4260, 0x0079, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x4260, 0x0100, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ false, 0x42c0, 0x0100, Recti(0, ROW(0) + 135, 288, 17), 0, 0 },
				{ false, 0x42c0, 0x0100, Recti(288, ROW(0) + 135, 128, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 20, 0 },
				{ false, 0x17a0, 0x0039, Recti(0, ROW(1), 416, 135), 10, 0 },
				{ false, 0x1800, 0x00c0, Recti(0, ROW(1) + 135, 320, 17), 0, 0 },
				{ false, 0x1800, 0x00c0, Recti(320, ROW(1) + 135, 96, 17), 0, 0 },
				{ true,  0x0020, 0x0000, Recti(0, ROW(2), 416, 152), 20, 0 },
				{ false, 0x0d00, 0x0579, Recti(0, ROW(2), 416, 135), 10, 0 },
				{ false, 0x0d80, 0x0600, Recti(0, ROW(2) + 135, 256, 17), 0, 0 },
				{ false, 0x0d80, 0x0600, Recti(256, ROW(2) + 135, 160, 17), 0, 0 },
				{ true,  0x0090, 0x0000, Recti(0, ROW(3), 416, 152), 20, 0 },
				{ false, 0x1120, 0x0839, Recti(0, ROW(3), 416, 135), 30, 0 },
				{ false, 0x11a0, 0x08c0, Recti(0, ROW(3) + 135, 256, 17), 0, 0 },
				{ false, 0x11a0, 0x08c0, Recti(256, ROW(3) + 135, 160, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(4), 416, 152), 20, 0 },
				{ false, 0x40e0, 0x05b9, Recti(0, ROW(4), 416, 135), 50, 0 },
				{ false, 0x40e0, 0x0640, Recti(0, ROW(4) + 135, 416, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(0, ROW(4) + 135, 320, 17), 0, 0 },
				{ false, 0x33c0, 0x02c0, Recti(320, ROW(4) + 135, 96, 17), 0, 0 }
			};
			const LevelPiece ISLAND_9[] =
			{
				{ true,  0x0040, 0x0100, Recti(0, ROW(0), 416, 152), 0, 0 },
				{ false, 0x0600, 0x0579, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0600, 0x0600, Recti(0, ROW(0) + 135, 384, 17), 0, 0 },
				{ false, 0x0600, 0x0600, Recti(384, ROW(0) + 135, 32, 17), 0, 0 },
				{ true,  0x0090, 0x0208, Recti(0, ROW(1), 416, 152), 0, 0 },
				{ false, 0x2aa0, 0x0a39, Recti(0, ROW(1), 416, 135), 20, 0 },
				{ false, 0x2b00, 0x0ac0, Recti(0, ROW(1) + 135, 256, 17), 0, 0 },
				{ false, 0x2b00, 0x0ac0, Recti(256, ROW(1) + 135, 160, 17), 0, 0 }
			};
			const LevelPiece ISLAND_10[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 10, 0 },
				{ false, 0x3280, 0x0339, Recti(0, ROW(0), 416, 135), 70, 0 },
				{ false, 0x3280, 0x03c0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0060, 0x00b0, Recti(0, ROW(1), 416, 152), 10, 0 },
				{ false, 0x1a40, 0x0539, Recti(0, ROW(1), 416, 135), 70, 0 },
				{ false, 0x1a40, 0x05c0, Recti(0, ROW(1) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece ISLAND_11[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 50, 0 },
				{ false, 0x2fa0, 0x0439, Recti(0, ROW(0), 416, 135), 40, 0 },
				{ false, 0x2fa0, 0x04c0, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ true,  0x0000, 0x0000, Recti(0, ROW(1), 416, 152), 40, 0 },
				{ false, 0x5680, 0x0539, Recti(0, ROW(1), 416, 135), 40, 0 },
				{ false, 0x5680, 0x05c0, Recti(0, ROW(1) + 135, 416, 17), 0, 0 }
			};
			const LevelPiece ISLAND_12[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 30, 0 },
				{ false, 0x0400, 0x07b9, Recti(0, ROW(0), 416, 135), 30, 0 },
				{ false, 0x0400, 0x0840, Recti(0, ROW(0) + 135, 416, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(0, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(192, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x04c0, 0x0840, Recti(384, ROW(0) + 135, 32, 17), 0, 0 }
			};
			const LevelPiece ISLAND_13[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, ROW(0), 416, 152), 40, 0 },
				{ false, 0x2900, 0x0309, Recti(0, ROW(0), 416, 135), 20, 0 },
				{ false, 0x0ce4, 0x0740, Recti(0, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x0ce4, 0x0740, Recti(192, ROW(0) + 135, 192, 17), 0, 0 },
				{ false, 0x0ce4, 0x0740, Recti(384, ROW(0) + 135, 32, 17), 0, 0 }
			};

			const Batch ICE_BATCHES[] =
			{
				{ 5, 1, PIECES(ICE_1), { 0, 1, 6 }, 3 },
				{ 5, 0, PIECES(ICE_2), { 2, 3, 5, 4, 7, 8 }, 6 },
				{ 1, 0, PIECES(ICE_3), { 9 }, 1 },
				{ 4, 0, PIECES(ICE_4), { 10, 11 }, 2 }
			};
			const Batch PYRAMID_BATCHES[] =
			{
				{ 8, 0, PIECES(PYRAMID_1), { 0, 1, 2 }, 3 },
				{ 8, 1, PIECES(PYRAMID_2), { 3, 4, 5, 6, 7, 8 }, 6 },
				{ 9, 1, PIECES(PYRAMID_3), { 9, 11 }, 2 },
				{ 9, 0, PIECES(PYRAMID_4), { 10 }, 1 }
			};
			const Batch DEATH_EGG_BATCHES[] =
			{
				{ 11, 1, PIECES(DEATH_EGG_1), { 0, 1, 2, 7, 3 }, 5 },
				{ 11, 0, PIECES(DEATH_EGG_2), { 4, 5, 6, 8 }, 4 },
				{ 6, 0, PIECES(DEATH_EGG_3), { 9, 10 }, 2 },
				{ 4, 1, PIECES(DEATH_EGG_4), { 11 }, 1 }
			};
			const Batch LAUNCH_BATCHES[] =
			{
				{ 6, 0, PIECES(LAUNCH_1), { 1, 2, 3, 4, 6, 8 }, 6 },
				{ 6, 0, PIECES(LAUNCH_2), { 7, 9, 11, 13, 15, 19 }, 6 },
				{ 6, 0, PIECES(LAUNCH_3), { 16 }, 1 },
				{ 6, 1, PIECES(LAUNCH_4), { 10, 12, 20, 22 }, 4 },
				{ 4, 0, PIECES(LAUNCH_5), { 17, 21 }, 2 },
				{ 6, 0, PIECES(LAUNCH_6), { 14, 18, 23 }, 3 }
			};
			const Batch GARDEN_BATCHES[] =
			{
				{ 2, 1, PIECES(GARDEN_1), { 0, 3, 4, 8, 16 }, 5 },
				{ 2, 0, PIECES(GARDEN_2), { 6, 7, 9, 11, 12, 14 }, 6 },
				{ 2, 0, PIECES(GARDEN_3), { 15, 17 }, 2 },
				{ 9, 1, PIECES(GARDEN_4), { 18, 22 }, 2 },
				{ 9, 0, PIECES(GARDEN_5), { 19 }, 1 },
				{ 1, 0, PIECES(GARDEN_6), { 20 }, 1 },
				{ 7, 0, PIECES(GARDEN_7), { 23 }, 1 },
				{ 2, 1, PIECES(GARDEN_8), { 13, 21 }, 2 }
			};
			const Batch HYDRO_BATCHES[] =
			{
				{ 1, 0, PIECES(HYDRO_1), { 1, 3, 4, 5, 7, 8 }, 6 },
				{ 1, 0, PIECES(HYDRO_2), { 10, 17 }, 2 },
				{ 1, 1, PIECES(HYDRO_3), { 0, 6, 9, 11, 12, 14 }, 6 },
				{ 1, 1, PIECES(HYDRO_4), { 15, 16, 18 }, 3 },
				{ 5, 1, PIECES(HYDRO_5), { 19 }, 1 },
				{ 1, 1, PIECES(HYDRO_6), { 2, 13 }, 2 }
			};
			const Batch ISLAND_BATCHES[] =
			{
				{ 1, 0, PIECES(ISLAND_1), { 8, 16, 17, 25 }, 4 },
				{ 1, 1, PIECES(ISLAND_2), { 24 }, 1 },
				{ 2, 0, PIECES(ISLAND_3), { 9, 10, 19 }, 3 },
				{ 2, 1, PIECES(ISLAND_4), { 0, 11, 21, 26 }, 4 },
				{ 4, 0, PIECES(ISLAND_5), { 30 }, 1 },
				{ 5, 0, PIECES(ISLAND_6), { 3, 18 }, 2 },
				{ 5, 1, PIECES(ISLAND_7), { 2 }, 1 },
				{ 6, 0, PIECES(ISLAND_8), { 5, 6, 15, 22, 23 }, 5 },
				{ 6, 1, PIECES(ISLAND_9), { 14, 31 }, 2 },
				{ 8, 0, PIECES(ISLAND_10), { 12, 13 }, 2 },
				{ 8, 1, PIECES(ISLAND_11), { 20, 29 }, 2 },
				{ 9, 0, PIECES(ISLAND_12), { 28 }, 1 },
				{ 9, 1, PIECES(ISLAND_13), { 27 }, 1 }
			};

			// All of it has been painted for this port, see "N3DSSpyDepths"
			const Batch DEPTHS_BATCHES[] =
			{
				{ OWN_ART, 0, nullptr, 0, { 0, 1, 2, 3, 4, 5 }, 6 },
				{ OWN_ART, 0, nullptr, 0, { 6, 7, 8, 9, 10, 11 }, 6 },
				{ OWN_ART, 0, nullptr, 0, { 12, 13, 14, 15, 16, 17 }, 6 },
				{ OWN_ART, 0, nullptr, 0, { 18, 19, 20, 21, 22, 23 }, 6 },
				{ OWN_ART, 0, nullptr, 0, { 24, 25, 26, 27, 28, 29 }, 6 }
			};

			#define SKY_SIZE 512, 128
			const LevelPiece SHIP_SKY[] =		{ { true, 0x0200, 0x0060, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece ICE_SKY[] =		{ { true, 0x0000, 0x0018, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece PYRAMID_SKY[] =	{ { true, 0x0000, 0x0090, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece DEATH_EGG_SKY[] =	{ { true, 0x0000, 0x0010, Recti(88, 0, 336, 128), 0, 0 } };
			const LevelPiece LAUNCH_SKY[] =		{ { true, 0x0000, 0x0100, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece GARDEN_SKY[] =		{ { true, 0x0000, 0x0000, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece HYDRO_SKY[] =		{ { true, 0x0000, 0x0010, Recti(0, 0, SKY_SIZE), 0, 0 } };

			const MapArt MAPS[NUM_MAPS] =
			{
				{ SHIP_BATCHES,		 sizeof(SHIP_BATCHES) / sizeof(Batch),		4, 0, SHIP_SKY,		 0x6c6c90, false },
				{ ICE_BATCHES,		 sizeof(ICE_BATCHES) / sizeof(Batch),		5, 1, ICE_SKY,		 0x90b4e4, false },
				{ PYRAMID_BATCHES,	 sizeof(PYRAMID_BATCHES) / sizeof(Batch),	8, 0, PYRAMID_SKY,	 0xb47824, false },
				{ DEATH_EGG_BATCHES, sizeof(DEATH_EGG_BATCHES) / sizeof(Batch), 11, 1, DEATH_EGG_SKY, 0x585878, true },
				{ LAUNCH_BATCHES,	 sizeof(LAUNCH_BATCHES) / sizeof(Batch),	6, 1, LAUNCH_SKY,	 0x8058b8, false },
				{ GARDEN_BATCHES,	 sizeof(GARDEN_BATCHES) / sizeof(Batch),	2, 1, GARDEN_SKY,	 0x988868, false },
				{ HYDRO_BATCHES,	 sizeof(HYDRO_BATCHES) / sizeof(Batch),		1, 1, HYDRO_SKY,	 0xb08030, false },
				{ DEPTHS_BATCHES,	 sizeof(DEPTHS_BATCHES) / sizeof(Batch),	OWN_ART, 0, nullptr, 0x483088, false },
				{ ISLAND_BATCHES,	 sizeof(ISLAND_BATCHES) / sizeof(Batch),	2, 1, GARDEN_SKY,	 0x988868, false }
			};
		}

		const MapArt& getMapArt(int index)	{ return MAPS[(unsigned)index % NUM_MAPS]; }

		LevelPiece getBody(uint8 zone, uint8 act)
		{
			struct Body { uint8 mZone, mAct; int16 mX, mY; };
			static const Body BODIES[] =
			{
				{ 0, 0, 0x1700, 0 },	{ 1, 0, 0x1f00, 0 },		{ 1, 1, 0x0080, 0 },	{ 2, 0, 0x0400, 0 },	{ 2, 1, 0x0000, 0 },
				{ 3, 0, 0x1000, 0 },	{ 4, 0, 0x1400, 0 },		{ 4, 1, 0x0700, 0 },	{ 5, 0, 0x3b00, 0 },	{ 5, 1, 0x0000, 0 },
				{ 6, 0, 0x2180, 0x80 },	{ 6, 1, 0x4b00, 0x80 },		{ 7, 0, 0x0500, 0 },	{ 8, 0, 0x0400, 0 },	{ 8, 1, 0x0580, 0 },
				{ 9, 0, 0x0180, 0 },	{ 9, 1, 0x0500, 0 },		{ 11, 0, 0x0000, 0 },	{ 11, 1, 0x0000, 0 }
			};
			for (const Body& body : BODIES)
			{
				if (body.mZone == zone && body.mAct == act)
					return { false, body.mX, body.mY, Recti(), 0, 0 };
			}
			return { false, 0, 0, Recti(), 0, 0 };
		}
	}
}

#endif
