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
			const LevelPiece BATTERY[] =
			{
				// Sky Deck, outside
				{ true,  0x0200, 0x0060, Recti(0, ROW(0), W, H), 0, 0 },
				PLACE(0x3d00, 0x0280, ROW(0), 30),
				PLATFORM(236, ROW(0) + 78),
				// Cargo Hold
				{ true,  0x0000, 0x01b8, Recti(0, ROW(1), W, H), 60, 0 },
				PLACE(0x0500, 0x0a80, ROW(1), 40),
				PLATFORM(104, ROW(1) + 88),
				// Engine Room
				{ true,  0x0000, 0x01b8, Recti(0, ROW(2), W, H), 60, 0 },
				PLACE(0x1f00, 0x0600, ROW(2), 60),
				{ false, 0x1f00, 0x0600, Recti(384, ROW(2) + FLOOR_Y, 32, H - FLOOR_Y), 0, 0 },
				PLATFORM(240, ROW(2) + 82)
			};
			const LevelPiece BRIDGE[] =
			{
				// Below the ship's belly, with a view
				{ true,  0x0200, 0x0060, Recti(0, 0, W, H), 0, 0 },
				PLACE(0x3070, 0x0580, 0, 20)
			};
			const LevelPiece CASINO[] =
			{
				{ true,  0x0000, 0x0100, Recti(0, 0, W, H), 30, 0xff000000 },
				PLACE(0x0a80, 0x0140, 0, 60)
			};
			const LevelPiece GARDEN[] =
			{
				{ true,  0x0000, 0x0100, Recti(0, 0, W, H), 20, 0 },
				PLACE(0x2940, 0x0470, 0, 50),
				{ false, 0x2940, 0x0466, Recti(0, 125, 176, 27), 0, 0 },
				{ false, 0x2940, 0x0466, Recti(176, 125, 176, 27), 0, 0 },
				{ false, 0x2940, 0x0466, Recti(352, 125, 64, 27), 0, 0 }
			};
			const LevelPiece ICE[] =
			{
				{ true,  0x0000, 0x0100, Recti(0, 0, W, H), 50, 0xff000000 },
				PLACE(0x3610, 0x0680, 0, 60),
				{ false, 0x3610, 0x067b, Recti(0, 130, 96, 22), 0, 0 },
				{ false, 0x3610, 0x067b, Recti(96, 130, 96, 22), 0, 0 },
				{ false, 0x3610, 0x067b, Recti(192, 130, 96, 22), 0, 0 },
				{ false, 0x3610, 0x067b, Recti(288, 130, 96, 22), 0, 0 },
				{ false, 0x3610, 0x067b, Recti(384, 130, 32, 22), 0, 0 }
			};
			const LevelPiece CELLAR[] =
			{
				{ true,  0x0000, 0x0138, Recti(0, 0, W, H), 70, 0 },
				PLACE(0x3720, 0x0780, 0, 60),
				{ false, 0x3752, 0x0753, Recti(176, 90, 48, 45), 0, 0 },
				{ false, 0x3752, 0x0753, Recti(360, 90, 48, 45), 0, 0 },
				{ false, 0x0380, 0x067a, Recti(0, 129, W, 23), 0, 0 }
			};
			const LevelPiece HALL[] =
			{
				// Two more of the golden columns, so that they're on both sides of the table
				{ true,  0x0000, 0x0000, Recti(0, 0, W, H), 60, 0 },
				PLACE(0x4070, 0x0400, 0, 50),
				{ false, 0x4150, 0x0379, Recti(160, 0, 64, FLOOR_Y), 50, 0 },
				{ false, 0x4150, 0x0400, Recti(160, FLOOR_Y, 64, H - FLOOR_Y), 0, 0 },
				{ false, 0x4110, 0x0379, Recti(96, 0, 64, H), 20, 0 },
				{ false, 0x4110, 0x0379, Recti(288, 0, 64, H), 20, 0 }
			};
			const LevelPiece POOL[] =
			{
				{ true,  0x0000, 0x0060, Recti(0, 0, W, H), 30, 0 },
				PLACE(0x2a80, 0x0840, 0, 60)
			};
			const LevelPiece PYRAMID[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, 0, W, H), 40, 0 },
				PLACE(0x2980, 0x0180, 0, 40)
			};
			const LevelPiece BOILERS[] =
			{
				{ true,  0x0000, 0x0000, Recti(0, 0, W, H), 40, 0 },
				PLACE(0x1ae0, 0x05c0, 0, 50)
			};

			#define PIECES(list) list, sizeof(list) / sizeof(list[0])
			const Batch SHIP_BATCHES[] =
			{
				{ 4, 0, PIECES(BATTERY), { 3, 8, 7 }, 3 },
				{ 4, 1, PIECES(BRIDGE),	 { 5 }, 1 },
				{ 3, 0, PIECES(CASINO),	 { 1 }, 1 },
				{ 0, 0, PIECES(GARDEN),	 { 0 }, 1 },
				{ 5, 0, PIECES(ICE),	 { 9 }, 1 },
				{ 7, 0, PIECES(CELLAR),	 { 10 }, 1 },
				{ 6, 0, PIECES(HALL),	 { 2 }, 1 },
				{ 1, 0, PIECES(POOL),	 { 4 }, 1 },
				{ 8, 1, PIECES(PYRAMID), { 11 }, 1 },
				{ 9, 1, PIECES(BOILERS), { 6 }, 1 }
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

			#define SKY_SIZE 512, 128
			const LevelPiece SHIP_SKY[] =		{ { true, 0x0200, 0x0060, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece ICE_SKY[] =		{ { true, 0x0000, 0x0018, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece PYRAMID_SKY[] =	{ { true, 0x0000, 0x0090, Recti(0, 0, SKY_SIZE), 0, 0 } };
			const LevelPiece DEATH_EGG_SKY[] =	{ { true, 0x0000, 0x0010, Recti(88, 0, 336, 128), 0, 0 } };

			const MapArt MAPS[NUM_MAPS] =
			{
				{ SHIP_BATCHES,		 sizeof(SHIP_BATCHES) / sizeof(Batch),		4, 0, SHIP_SKY,		 0x6c6c90, false },
				{ ICE_BATCHES,		 sizeof(ICE_BATCHES) / sizeof(Batch),		5, 1, ICE_SKY,		 0x90b4e4, false },
				{ PYRAMID_BATCHES,	 sizeof(PYRAMID_BATCHES) / sizeof(Batch),	8, 0, PYRAMID_SKY,	 0xb47824, false },
				{ DEATH_EGG_BATCHES, sizeof(DEATH_EGG_BATCHES) / sizeof(Batch), 11, 1, DEATH_EGG_SKY, 0x585878, true }
			};
		}

		const MapArt& getMapArt(int index)	{ return MAPS[(unsigned)index % NUM_MAPS]; }
	}
}

#endif
