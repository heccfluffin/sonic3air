/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Glowmoss Depths of Eggspionage, with art of its own
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyDepths.h"
#include "sonic3air/data/N3DSDepthsArt.h"

#include <map>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const int W = ROOM_WIDTH;
			const int H = DECK_HEIGHT;

			enum class Way : uint8
			{
				FIXED,
				GROUND,		// Goes up and down with it, column by column
				CEILING,
				STANDS,		// On the ground, in one piece
				HANGS,
				ALL,		// The rock itself: everywhere, or up to (or from) a position, or below the ground, or above the ceiling
				LEFT,
				RIGHT,
				BELOW,
				ABOVE
			};
			struct Piece
			{
				uint8 mPicture;
				int16 mX, mY;
				Way mWay;
				bool mFlip;
				uint8 mShade;		// How far it's gone into the dark
			};

			const Piece ROOM_0[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 2, 310, 64, Way::STANDS, false, 0 },
				{ 1, 217, 20, Way::FIXED, false, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 },
				{ 4, 256, 0, Way::CEILING, false, 0 }, { 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 },
				{ 5, 64, 119, Way::GROUND, false, 0 }, { 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 },
				{ 5, 320, 119, Way::GROUND, false, 0 }, { 5, 384, 119, Way::GROUND, false, 0 }, { 6, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_1[] =
			{
				{ 8, -27, 33, Way::FIXED, false, 60 }, { 9, 50, 41, Way::FIXED, true, 0 }, { 10, 127, 66, Way::FIXED, true, 60 }, { 11, 199, 44, Way::FIXED, true, 0 },
				{ 8, 264, 38, Way::FIXED, true, 60 }, { 9, 350, 33, Way::FIXED, true, 0 }, { 12, 103, 16, Way::HANGS, false, 0 }, { 13, 308, 16, Way::HANGS, false, 0 },
				{ 14, -10, 123, Way::GROUND, false, 0 }, { 14, 29, 123, Way::GROUND, true, 0 }, { 15, 56, 112, Way::GROUND, false, 0 }, { 15, 115, 112, Way::GROUND, true, 0 },
				{ 16, 177, 118, Way::GROUND, true, 0 }, { 15, 222, 112, Way::GROUND, false, 0 }, { 17, 293, 127, Way::GROUND, true, 0 }, { 15, 311, 112, Way::GROUND, false, 0 },
				{ 17, 372, 127, Way::GROUND, false, 0 }, { 14, 390, 123, Way::GROUND, true, 0 }, { 18, 42, 44, Way::STANDS, false, 30 }, { 19, 136, 90, Way::STANDS, true, 30 },
				{ 19, 348, 91, Way::STANDS, false, 0 }, { 20, 84, 117, Way::STANDS, false, 0 }, { 20, 173, 117, Way::STANDS, false, 0 }, { 13, 341, 18, Way::HANGS, false, 0 },
				{ 21, 0, 0, Way::ABOVE, false, 0 }, { 22, -40, 0, Way::CEILING, false, 0 }, { 22, 88, 0, Way::CEILING, false, 0 }, { 23, 216, 0, Way::CEILING, false, 0 },
				{ 22, 344, 0, Way::CEILING, false, 0 }, { 21, 0, 0, Way::BELOW, false, 0 }, { 24, -32, 119, Way::GROUND, false, 0 }, { 25, 96, 119, Way::GROUND, false, 0 },
				{ 24, 224, 119, Way::GROUND, false, 0 }, { 25, 352, 119, Way::GROUND, false, 0 }, { 24, 480, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 },
				{ 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_2[] =
			{
				{ 9, -32, 56, Way::FIXED, true, 60 }, { 10, 52, 35, Way::FIXED, false, 0 }, { 11, 116, 33, Way::FIXED, false, 60 }, { 8, 206, 74, Way::FIXED, true, 0 },
				{ 9, 279, 28, Way::FIXED, false, 60 }, { 10, 332, 40, Way::FIXED, false, 0 }, { 13, 88, 16, Way::HANGS, false, 0 }, { 26, 293, 16, Way::HANGS, false, 20 },
				{ 15, -10, 112, Way::GROUND, true, 0 }, { 16, 61, 118, Way::GROUND, true, 0 }, { 15, 117, 112, Way::GROUND, true, 0 }, { 15, 176, 112, Way::GROUND, true, 0 },
				{ 14, 258, 123, Way::GROUND, false, 0 }, { 17, 290, 127, Way::GROUND, true, 0 }, { 14, 306, 123, Way::GROUND, true, 0 }, { 15, 334, 112, Way::GROUND, true, 0 },
				{ 15, 410, 112, Way::GROUND, false, 0 }, { 19, 83, 90, Way::STANDS, false, 30 }, { 27, 283, 66, Way::STANDS, false, 30 }, { 19, 132, 91, Way::STANDS, true, 0 },
				{ 28, 358, 105, Way::STANDS, false, 0 }, { 13, 286, 18, Way::HANGS, false, 0 }, { 21, 0, 0, Way::ABOVE, false, 0 }, { 22, -80, 0, Way::CEILING, false, 0 },
				{ 23, 48, 0, Way::CEILING, false, 0 }, { 22, 176, 0, Way::CEILING, false, 0 }, { 22, 304, 0, Way::CEILING, false, 0 }, { 21, 0, 0, Way::BELOW, false, 0 },
				{ 25, -64, 119, Way::GROUND, false, 0 }, { 24, 64, 119, Way::GROUND, false, 0 }, { 25, 192, 119, Way::GROUND, false, 0 }, { 24, 320, 119, Way::GROUND, false, 0 },
				{ 25, 448, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_3[] =
			{
				{ 10, -19, 59, Way::FIXED, false, 60 }, { 11, 43, 37, Way::FIXED, true, 0 }, { 8, 121, 27, Way::FIXED, true, 60 }, { 9, 202, 26, Way::FIXED, true, 0 },
				{ 10, 280, 58, Way::FIXED, false, 60 }, { 11, 337, 70, Way::FIXED, false, 0 }, { 26, 97, 16, Way::HANGS, false, 20 }, { 12, 285, 16, Way::HANGS, false, 0 },
				{ 15, -10, 112, Way::GROUND, true, 0 }, { 15, 52, 112, Way::GROUND, false, 0 }, { 16, 108, 118, Way::GROUND, false, 0 }, { 15, 150, 112, Way::GROUND, true, 0 },
				{ 15, 222, 112, Way::GROUND, true, 0 }, { 15, 286, 112, Way::GROUND, true, 0 }, { 14, 345, 123, Way::GROUND, true, 0 }, { 16, 373, 118, Way::GROUND, true, 0 },
				{ 27, 290, 66, Way::STANDS, false, 30 }, { 18, 33, 44, Way::STANDS, false, 30 }, { 19, 147, 91, Way::STANDS, false, 0 }, { 28, 362, 105, Way::STANDS, false, 0 },
				{ 29, 229, 18, Way::HANGS, false, 0 }, { 21, 0, 0, Way::ABOVE, false, 0 }, { 23, -24, 0, Way::CEILING, false, 0 }, { 22, 104, 0, Way::CEILING, false, 0 },
				{ 22, 232, 0, Way::CEILING, false, 0 }, { 23, 360, 0, Way::CEILING, false, 0 }, { 21, 0, 0, Way::BELOW, false, 0 }, { 24, -96, 119, Way::GROUND, false, 0 },
				{ 25, 32, 119, Way::GROUND, false, 0 }, { 24, 160, 119, Way::GROUND, false, 0 }, { 25, 288, 119, Way::GROUND, false, 0 }, { 24, 416, 119, Way::GROUND, false, 0 },
				{ 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_4[] =
			{
				{ 11, -31, 49, Way::FIXED, false, 60 }, { 8, 40, 40, Way::FIXED, false, 0 }, { 9, 127, 44, Way::FIXED, false, 60 }, { 10, 197, 66, Way::FIXED, false, 0 },
				{ 11, 268, 27, Way::FIXED, false, 60 }, { 8, 333, 59, Way::FIXED, false, 0 }, { 12, 83, 16, Way::HANGS, false, 0 }, { 13, 284, 16, Way::HANGS, false, 0 },
				{ 15, -10, 112, Way::GROUND, false, 0 }, { 17, 62, 127, Way::GROUND, false, 0 }, { 17, 84, 127, Way::GROUND, true, 0 }, { 15, 102, 112, Way::GROUND, false, 0 },
				{ 17, 159, 127, Way::GROUND, false, 0 }, { 14, 180, 123, Way::GROUND, false, 0 }, { 17, 210, 127, Way::GROUND, false, 0 }, { 15, 229, 112, Way::GROUND, true, 0 },
				{ 15, 288, 112, Way::GROUND, true, 0 }, { 16, 354, 118, Way::GROUND, false, 0 }, { 15, 391, 112, Way::GROUND, true, 0 }, { 18, 331, 44, Way::STANDS, false, 30 },
				{ 19, 239, 90, Way::STANDS, false, 30 }, { 19, 134, 91, Way::STANDS, true, 0 }, { 20, 374, 117, Way::STANDS, true, 0 }, { 20, 275, 117, Way::STANDS, true, 0 },
				{ 29, 228, 18, Way::HANGS, false, 0 }, { 21, 0, 0, Way::ABOVE, false, 0 }, { 22, -64, 0, Way::CEILING, false, 0 }, { 22, 64, 0, Way::CEILING, false, 0 },
				{ 23, 192, 0, Way::CEILING, false, 0 }, { 22, 320, 0, Way::CEILING, false, 0 }, { 21, 0, 0, Way::BELOW, false, 0 }, { 25, 0, 119, Way::GROUND, false, 0 },
				{ 24, 128, 119, Way::GROUND, false, 0 }, { 25, 256, 119, Way::GROUND, false, 0 }, { 24, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 },
				{ 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_5[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 2, 45, 64, Way::STANDS, false, 0 },
				{ 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 }, { 4, 256, 0, Way::CEILING, false, 0 },
				{ 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 }, { 5, 64, 119, Way::GROUND, false, 0 },
				{ 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 }, { 5, 320, 119, Way::GROUND, false, 0 },
				{ 5, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 6, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_6[] =
			{
				{ 21, 0, 0, Way::ALL, false, 0 }, { 30, 300, 20, Way::STANDS, true, 70 }, { 31, 40, 110, Way::STANDS, false, 70 }
			};
			const Piece ROOM_7[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 32, 133, 52, Way::STANDS, true, 0 },
				{ 33, 255, 52, Way::STANDS, false, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 },
				{ 4, 256, 0, Way::CEILING, false, 0 }, { 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 },
				{ 5, 64, 119, Way::GROUND, false, 0 }, { 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 },
				{ 5, 320, 119, Way::GROUND, false, 0 }, { 5, 384, 119, Way::GROUND, false, 0 }, { 6, 0, 0, Way::FIXED, false, 0 }, { 6, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_8[] =
			{
				{ 21, 0, 0, Way::ALL, false, 0 }, { 34, 60, 60, Way::FIXED, true, 70 }, { 30, 300, 96, Way::STANDS, true, 70 }
			};
			const Piece ROOM_9[] =
			{
				{ 11, 150, 20, Way::FIXED, false, 40 }, { 8, 260, 84, Way::FIXED, true, 40 }, { 9, 90, 100, Way::FIXED, false, 40 }, { 10, 200, 60, Way::FIXED, true, 40 },
				{ 8, 30, 20, Way::FIXED, false, 40 }, { 11, 300, 10, Way::FIXED, true, 40 }, { 21, 48, 0, Way::LEFT, false, 0 }, { 21, 368, 0, Way::RIGHT, false, 0 },
				{ 35, 46, 0, Way::FIXED, false, 0 }, { 35, 344, 0, Way::FIXED, true, 0 }, { 36, 100, 0, Way::FIXED, false, 0 }, { 37, 316, 14, Way::FIXED, false, 0 },
				{ 37, 316, 90, Way::FIXED, false, 0 }, { 12, 140, 0, Way::HANGS, false, 0 }, { 13, 230, 0, Way::HANGS, false, 0 }, { 29, 330, 0, Way::HANGS, false, 0 }
			};
			const Piece ROOM_10[] =
			{
				{ 9, -11, 49, Way::FIXED, false, 60 }, { 10, 58, 43, Way::FIXED, true, 0 }, { 11, 134, 33, Way::FIXED, true, 60 }, { 8, 184, 63, Way::FIXED, false, 0 },
				{ 9, 267, 66, Way::FIXED, true, 60 }, { 10, 339, 45, Way::FIXED, true, 0 }, { 12, 113, 16, Way::HANGS, false, 0 }, { 13, 314, 16, Way::HANGS, false, 0 },
				{ 15, -10, 112, Way::GROUND, false, 0 }, { 14, 50, 123, Way::GROUND, true, 0 }, { 17, 79, 127, Way::GROUND, false, 0 }, { 15, 96, 112, Way::GROUND, false, 0 },
				{ 15, 159, 112, Way::GROUND, true, 0 }, { 16, 236, 118, Way::GROUND, true, 0 }, { 15, 288, 112, Way::GROUND, false, 0 }, { 15, 342, 112, Way::GROUND, false, 0 },
				{ 18, 267, 44, Way::STANDS, true, 30 }, { 19, 143, 90, Way::STANDS, true, 30 }, { 19, 31, 91, Way::STANDS, false, 0 }, { 28, 311, 105, Way::STANDS, true, 0 },
				{ 20, 375, 117, Way::STANDS, true, 0 }, { 13, 208, 18, Way::HANGS, false, 0 }, { 21, 0, 0, Way::ABOVE, false, 0 }, { 22, -16, 0, Way::CEILING, false, 0 },
				{ 22, 112, 0, Way::CEILING, false, 0 }, { 23, 240, 0, Way::CEILING, false, 0 }, { 22, 368, 0, Way::CEILING, false, 0 }, { 21, 0, 0, Way::BELOW, false, 0 },
				{ 25, -64, 119, Way::GROUND, false, 0 }, { 24, 64, 119, Way::GROUND, false, 0 }, { 25, 192, 119, Way::GROUND, false, 0 }, { 24, 320, 119, Way::GROUND, false, 0 },
				{ 25, 448, 119, Way::GROUND, false, 0 }, { 35, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_11[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 38, 330, 52, Way::STANDS, true, 0 },
				{ 2, 85, 64, Way::STANDS, false, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 },
				{ 4, 256, 0, Way::CEILING, false, 0 }, { 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 },
				{ 5, 64, 119, Way::GROUND, false, 0 }, { 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 },
				{ 5, 320, 119, Way::GROUND, false, 0 }, { 5, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 6, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_12[] =
			{
				{ 39, -28, 30, Way::FIXED, true, 0 }, { 40, 71, 78, Way::FIXED, true, 0 }, { 41, 204, 24, Way::FIXED, false, 0 }, { 39, 294, 18, Way::FIXED, true, 0 },
				{ 40, 380, 70, Way::FIXED, false, 0 }, { 42, 36, 55, Way::FIXED, true, 0 }, { 43, 250, 35, Way::FIXED, true, 30 }, { 44, 150, 12, Way::FIXED, false, 20 },
				{ 45, 243, 91, Way::STANDS, true, 0 }, { 46, 32, 111, Way::STANDS, false, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 }, { 48, -50, 0, Way::CEILING, false, 0 },
				{ 49, 78, 0, Way::CEILING, false, 0 }, { 48, 206, 0, Way::CEILING, false, 0 }, { 49, 334, 0, Way::CEILING, false, 0 }, { 47, 0, 0, Way::BELOW, false, 0 },
				{ 50, 0, 119, Way::GROUND, false, 0 }, { 51, 128, 119, Way::GROUND, false, 0 }, { 50, 256, 119, Way::GROUND, false, 0 }, { 51, 384, 119, Way::GROUND, false, 0 },
				{ 52, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_13[] =
			{
				{ 41, -19, 78, Way::FIXED, true, 0 }, { 39, 66, 24, Way::FIXED, true, 0 }, { 40, 178, 18, Way::FIXED, true, 0 }, { 41, 283, 70, Way::FIXED, true, 0 },
				{ 39, 379, 30, Way::FIXED, true, 0 }, { 53, 170, 51, Way::FIXED, false, 0 }, { 42, 40, 36, Way::FIXED, false, 30 }, { 30, 106, 99, Way::STANDS, false, 0 },
				{ 31, 261, 115, Way::STANDS, false, 0 }, { 46, 372, 111, Way::STANDS, false, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 }, { 49, -100, 0, Way::CEILING, false, 0 },
				{ 48, 28, 0, Way::CEILING, false, 0 }, { 49, 156, 0, Way::CEILING, false, 0 }, { 48, 284, 0, Way::CEILING, false, 0 }, { 47, 0, 0, Way::BELOW, false, 0 },
				{ 51, -32, 119, Way::GROUND, false, 0 }, { 50, 96, 119, Way::GROUND, false, 0 }, { 51, 224, 119, Way::GROUND, false, 0 }, { 50, 352, 119, Way::GROUND, false, 0 },
				{ 51, 480, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_14[] =
			{
				{ 9, -21, 56, Way::FIXED, false, 60 }, { 10, 44, 63, Way::FIXED, false, 0 }, { 11, 130, 61, Way::FIXED, true, 60 }, { 8, 207, 71, Way::FIXED, false, 0 },
				{ 9, 280, 36, Way::FIXED, false, 60 }, { 10, 339, 40, Way::FIXED, false, 0 }, { 13, 75, 16, Way::HANGS, false, 0 }, { 26, 276, 16, Way::HANGS, false, 20 },
				{ 54, 162, 47, Way::STANDS, false, 20 }, { 17, -10, 127, Way::GROUND, false, 0 }, { 15, 12, 112, Way::GROUND, false, 0 }, { 15, 66, 112, Way::GROUND, false, 0 },
				{ 15, 135, 112, Way::GROUND, true, 0 }, { 15, 193, 112, Way::GROUND, false, 0 }, { 14, 265, 123, Way::GROUND, true, 0 }, { 15, 299, 112, Way::GROUND, true, 0 },
				{ 17, 380, 127, Way::GROUND, false, 0 }, { 16, 402, 118, Way::GROUND, true, 0 }, { 19, 44, 90, Way::STANDS, true, 30 }, { 28, 294, 104, Way::STANDS, true, 30 },
				{ 20, 83, 117, Way::STANDS, true, 0 }, { 20, 120, 117, Way::STANDS, true, 0 }, { 29, 226, 18, Way::HANGS, false, 0 }, { 21, 0, 0, Way::ABOVE, false, 0 },
				{ 22, -80, 0, Way::CEILING, false, 0 }, { 23, 48, 0, Way::CEILING, false, 0 }, { 22, 176, 0, Way::CEILING, false, 0 }, { 22, 304, 0, Way::CEILING, false, 0 },
				{ 21, 0, 0, Way::BELOW, false, 0 }, { 25, -64, 119, Way::GROUND, false, 0 }, { 24, 64, 119, Way::GROUND, false, 0 }, { 25, 192, 119, Way::GROUND, false, 0 },
				{ 24, 320, 119, Way::GROUND, false, 0 }, { 25, 448, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_15[] =
			{
				{ 10, -31, 39, Way::FIXED, false, 60 }, { 11, 40, 35, Way::FIXED, false, 0 }, { 8, 120, 26, Way::FIXED, false, 60 }, { 9, 206, 36, Way::FIXED, false, 0 },
				{ 10, 270, 43, Way::FIXED, true, 60 }, { 11, 335, 38, Way::FIXED, false, 0 }, { 26, 67, 16, Way::HANGS, false, 20 }, { 12, 279, 16, Way::HANGS, false, 0 },
				{ 15, -10, 112, Way::GROUND, true, 0 }, { 15, 45, 112, Way::GROUND, true, 0 }, { 15, 127, 112, Way::GROUND, false, 0 }, { 14, 183, 123, Way::GROUND, false, 0 },
				{ 14, 215, 123, Way::GROUND, false, 0 }, { 16, 246, 118, Way::GROUND, false, 0 }, { 15, 294, 112, Way::GROUND, false, 0 }, { 17, 351, 127, Way::GROUND, false, 0 },
				{ 16, 373, 118, Way::GROUND, false, 0 }, { 18, 232, 44, Way::STANDS, false, 30 }, { 19, 137, 90, Way::STANDS, false, 30 }, { 28, 330, 105, Way::STANDS, true, 0 },
				{ 20, 61, 117, Way::STANDS, false, 0 }, { 29, 184, 18, Way::HANGS, false, 0 }, { 21, 0, 0, Way::ABOVE, false, 0 }, { 23, -24, 0, Way::CEILING, false, 0 },
				{ 22, 104, 0, Way::CEILING, false, 0 }, { 22, 232, 0, Way::CEILING, false, 0 }, { 23, 360, 0, Way::CEILING, false, 0 }, { 21, 0, 0, Way::BELOW, false, 0 },
				{ 24, -96, 119, Way::GROUND, false, 0 }, { 25, 32, 119, Way::GROUND, false, 0 }, { 24, 160, 119, Way::GROUND, false, 0 }, { 25, 288, 119, Way::GROUND, false, 0 },
				{ 24, 416, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 35, 390, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_16[] =
			{
				{ 21, 0, 0, Way::ALL, false, 0 }, { 27, 170, 74, Way::STANDS, true, 70 }
			};
			const Piece ROOM_17[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 2, 67, 64, Way::STANDS, true, 0 },
				{ 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 }, { 4, 256, 0, Way::CEILING, false, 0 },
				{ 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 }, { 5, 64, 119, Way::GROUND, false, 0 },
				{ 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 }, { 5, 320, 119, Way::GROUND, false, 0 },
				{ 5, 384, 119, Way::GROUND, false, 0 }, { 6, 0, 0, Way::FIXED, false, 0 }, { 6, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_18[] =
			{
				{ 39, -41, 78, Way::FIXED, true, 0 }, { 40, 88, 24, Way::FIXED, true, 0 }, { 41, 179, 18, Way::FIXED, true, 0 }, { 39, 287, 70, Way::FIXED, true, 0 },
				{ 40, 383, 30, Way::FIXED, false, 0 }, { 42, 60, 48, Way::FIXED, true, 0 }, { 43, 300, 58, Way::FIXED, true, 30 }, { 44, 196, 12, Way::FIXED, false, 20 },
				{ 45, 114, 91, Way::STANDS, false, 0 }, { 30, 331, 99, Way::STANDS, true, 0 }, { 46, 249, 111, Way::STANDS, false, 0 }, { 46, 25, 111, Way::STANDS, true, 0 },
				{ 47, 0, 0, Way::ABOVE, false, 0 }, { 48, -20, 0, Way::CEILING, false, 0 }, { 49, 108, 0, Way::CEILING, false, 0 }, { 48, 236, 0, Way::CEILING, false, 0 },
				{ 49, 364, 0, Way::CEILING, false, 0 }, { 47, 0, 0, Way::BELOW, false, 0 }, { 50, -64, 119, Way::GROUND, false, 0 }, { 51, 64, 119, Way::GROUND, false, 0 },
				{ 50, 192, 119, Way::GROUND, false, 0 }, { 51, 320, 119, Way::GROUND, false, 0 }, { 50, 448, 119, Way::GROUND, false, 0 }, { 52, 0, 0, Way::FIXED, false, 0 },
				{ 52, 390, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_19[] =
			{
				{ 47, 0, 0, Way::ALL, false, 0 }, { 34, 110, 30, Way::FIXED, false, 70 }, { 30, 40, 100, Way::STANDS, true, 70 }, { 31, 360, 24, Way::STANDS, false, 70 }
			};
			const Piece ROOM_20[] =
			{
				{ 55, 0, 0, Way::FIXED, false, 96 }, { 55, 64, 0, Way::FIXED, false, 96 }, { 55, 128, 0, Way::FIXED, false, 96 }, { 55, 192, 0, Way::FIXED, false, 96 },
				{ 55, 256, 0, Way::FIXED, false, 96 }, { 55, 320, 0, Way::FIXED, false, 96 }, { 55, 384, 0, Way::FIXED, false, 96 }, { 55, 0, 64, Way::FIXED, false, 96 },
				{ 55, 64, 64, Way::FIXED, false, 96 }, { 55, 128, 64, Way::FIXED, false, 96 }, { 55, 192, 64, Way::FIXED, false, 96 }, { 55, 256, 64, Way::FIXED, false, 96 },
				{ 55, 320, 64, Way::FIXED, false, 96 }, { 55, 384, 64, Way::FIXED, false, 96 }, { 55, 0, 128, Way::FIXED, false, 96 }, { 55, 64, 128, Way::FIXED, false, 96 },
				{ 55, 128, 128, Way::FIXED, false, 96 }, { 55, 192, 128, Way::FIXED, false, 96 }, { 55, 256, 128, Way::FIXED, false, 96 }, { 55, 320, 128, Way::FIXED, false, 96 },
				{ 55, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 33, 247, 52, Way::STANDS, false, 0 },
				{ 2, 310, 64, Way::STANDS, true, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 }, { 56, 0, 0, Way::CEILING, false, 0 }, { 56, 128, 0, Way::CEILING, false, 0 },
				{ 56, 256, 0, Way::CEILING, false, 0 }, { 56, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 57, 0, 119, Way::GROUND, false, 0 },
				{ 57, 64, 119, Way::GROUND, false, 0 }, { 57, 128, 119, Way::GROUND, false, 0 }, { 57, 192, 119, Way::GROUND, false, 0 }, { 57, 256, 119, Way::GROUND, false, 0 },
				{ 57, 320, 119, Way::GROUND, false, 0 }, { 57, 384, 119, Way::GROUND, false, 0 }, { 6, 0, 0, Way::FIXED, false, 0 }, { 6, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_21[] =
			{
				{ 11, 150, 20, Way::FIXED, false, 40 }, { 8, 260, 84, Way::FIXED, true, 40 }, { 9, 90, 100, Way::FIXED, false, 40 }, { 10, 200, 60, Way::FIXED, true, 40 },
				{ 8, 30, 20, Way::FIXED, false, 40 }, { 11, 300, 10, Way::FIXED, true, 40 }, { 47, 48, 0, Way::LEFT, false, 0 }, { 47, 368, 0, Way::RIGHT, false, 0 },
				{ 52, 46, 0, Way::FIXED, false, 0 }, { 52, 344, 0, Way::FIXED, true, 0 }, { 36, 290, 0, Way::FIXED, false, 0 }, { 37, 80, 14, Way::FIXED, false, 0 },
				{ 37, 80, 90, Way::FIXED, false, 0 }, { 13, 150, 0, Way::HANGS, false, 0 }, { 29, 90, 0, Way::HANGS, false, 0 }
			};
			const Piece ROOM_22[] =
			{
				{ 55, 0, 0, Way::FIXED, false, 96 }, { 55, 64, 0, Way::FIXED, false, 96 }, { 55, 128, 0, Way::FIXED, false, 96 }, { 55, 192, 0, Way::FIXED, false, 96 },
				{ 55, 256, 0, Way::FIXED, false, 96 }, { 55, 320, 0, Way::FIXED, false, 96 }, { 55, 384, 0, Way::FIXED, false, 96 }, { 55, 0, 64, Way::FIXED, false, 96 },
				{ 55, 64, 64, Way::FIXED, false, 96 }, { 55, 128, 64, Way::FIXED, false, 96 }, { 55, 192, 64, Way::FIXED, false, 96 }, { 55, 256, 64, Way::FIXED, false, 96 },
				{ 55, 320, 64, Way::FIXED, false, 96 }, { 55, 384, 64, Way::FIXED, false, 96 }, { 55, 0, 128, Way::FIXED, false, 96 }, { 55, 64, 128, Way::FIXED, false, 96 },
				{ 55, 128, 128, Way::FIXED, false, 96 }, { 55, 192, 128, Way::FIXED, false, 96 }, { 55, 256, 128, Way::FIXED, false, 96 }, { 55, 320, 128, Way::FIXED, false, 96 },
				{ 55, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 32, 339, 52, Way::STANDS, false, 0 },
				{ 38, 124, 52, Way::STANDS, false, 0 }, { 2, 61, 64, Way::STANDS, false, 0 }, { 2, 232, 64, Way::STANDS, false, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 },
				{ 56, 0, 0, Way::CEILING, false, 0 }, { 56, 128, 0, Way::CEILING, false, 0 }, { 56, 256, 0, Way::CEILING, false, 0 }, { 56, 384, 0, Way::CEILING, false, 0 },
				{ 3, 0, 0, Way::BELOW, false, 0 }, { 57, 0, 119, Way::GROUND, false, 0 }, { 57, 64, 119, Way::GROUND, false, 0 }, { 57, 128, 119, Way::GROUND, false, 0 },
				{ 57, 192, 119, Way::GROUND, false, 0 }, { 57, 256, 119, Way::GROUND, false, 0 }, { 57, 320, 119, Way::GROUND, false, 0 }, { 57, 384, 119, Way::GROUND, false, 0 },
				{ 6, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_23[] =
			{
				{ 40, -40, 78, Way::FIXED, true, 0 }, { 41, 82, 24, Way::FIXED, false, 0 }, { 39, 190, 18, Way::FIXED, true, 0 }, { 40, 301, 70, Way::FIXED, false, 0 },
				{ 41, 365, 30, Way::FIXED, true, 0 }, { 53, 210, 47, Way::FIXED, false, 0 }, { 43, 36, 35, Way::FIXED, true, 30 }, { 45, 114, 91, Way::STANDS, true, 0 },
				{ 30, 243, 99, Way::STANDS, false, 0 }, { 46, 325, 111, Way::STANDS, true, 0 }, { 46, 25, 111, Way::STANDS, true, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 },
				{ 49, -50, 0, Way::CEILING, false, 0 }, { 48, 78, 0, Way::CEILING, false, 0 }, { 49, 206, 0, Way::CEILING, false, 0 }, { 48, 334, 0, Way::CEILING, false, 0 },
				{ 47, 0, 0, Way::BELOW, false, 0 }, { 51, -96, 119, Way::GROUND, false, 0 }, { 50, 32, 119, Way::GROUND, false, 0 }, { 51, 160, 119, Way::GROUND, false, 0 },
				{ 50, 288, 119, Way::GROUND, false, 0 }, { 51, 416, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 52, 390, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_24[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 2, 271, 64, Way::STANDS, true, 0 },
				{ 2, 136, 64, Way::STANDS, false, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 },
				{ 4, 256, 0, Way::CEILING, false, 0 }, { 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 },
				{ 5, 64, 119, Way::GROUND, false, 0 }, { 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 },
				{ 5, 320, 119, Way::GROUND, false, 0 }, { 5, 384, 119, Way::GROUND, false, 0 }, { 6, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_25[] =
			{
				{ 41, -25, 18, Way::FIXED, true, 0 }, { 39, 67, 70, Way::FIXED, true, 0 }, { 40, 176, 30, Way::FIXED, true, 0 }, { 41, 292, 78, Way::FIXED, true, 0 },
				{ 39, 384, 24, Way::FIXED, false, 0 }, { 53, 170, 58, Way::FIXED, false, 0 }, { 42, 40, 37, Way::FIXED, true, 30 }, { 45, 129, 91, Way::STANDS, false, 0 },
				{ 30, 340, 99, Way::STANDS, true, 0 }, { 46, 240, 111, Way::STANDS, false, 0 }, { 31, 24, 115, Way::STANDS, false, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 },
				{ 49, -40, 0, Way::CEILING, false, 0 }, { 48, 88, 0, Way::CEILING, false, 0 }, { 49, 216, 0, Way::CEILING, false, 0 }, { 48, 344, 0, Way::CEILING, false, 0 },
				{ 47, 0, 0, Way::BELOW, false, 0 }, { 51, -32, 119, Way::GROUND, false, 0 }, { 50, 96, 119, Way::GROUND, false, 0 }, { 51, 224, 119, Way::GROUND, false, 0 },
				{ 50, 352, 119, Way::GROUND, false, 0 }, { 51, 480, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_26[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 58, 262, 36, Way::STANDS, false, 0 },
				{ 2, 83, 64, Way::STANDS, true, 0 }, { 3, 0, 0, Way::ABOVE, false, 0 }, { 4, 0, 0, Way::CEILING, false, 0 }, { 4, 128, 0, Way::CEILING, false, 0 },
				{ 4, 256, 0, Way::CEILING, false, 0 }, { 4, 384, 0, Way::CEILING, false, 0 }, { 3, 0, 0, Way::BELOW, false, 0 }, { 5, 0, 119, Way::GROUND, false, 0 },
				{ 5, 64, 119, Way::GROUND, false, 0 }, { 5, 128, 119, Way::GROUND, false, 0 }, { 5, 192, 119, Way::GROUND, false, 0 }, { 5, 256, 119, Way::GROUND, false, 0 },
				{ 5, 320, 119, Way::GROUND, false, 0 }, { 5, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_27[] =
			{
				{ 39, -24, 30, Way::FIXED, true, 0 }, { 40, 93, 78, Way::FIXED, true, 0 }, { 41, 189, 24, Way::FIXED, false, 0 }, { 39, 292, 18, Way::FIXED, false, 0 },
				{ 40, 362, 70, Way::FIXED, false, 0 }, { 53, 210, 53, Way::FIXED, true, 0 }, { 43, 36, 54, Way::FIXED, true, 30 }, { 45, 76, 91, Way::STANDS, true, 0 },
				{ 30, 340, 99, Way::STANDS, true, 0 }, { 46, 235, 111, Way::STANDS, true, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 }, { 49, -30, 0, Way::CEILING, false, 0 },
				{ 48, 98, 0, Way::CEILING, false, 0 }, { 49, 226, 0, Way::CEILING, false, 0 }, { 48, 354, 0, Way::CEILING, false, 0 }, { 47, 0, 0, Way::BELOW, false, 0 },
				{ 51, -96, 119, Way::GROUND, false, 0 }, { 50, 32, 119, Way::GROUND, false, 0 }, { 51, 160, 119, Way::GROUND, false, 0 }, { 50, 288, 119, Way::GROUND, false, 0 },
				{ 51, 416, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_28[] =
			{
				{ 41, -20, 78, Way::FIXED, true, 0 }, { 39, 90, 24, Way::FIXED, false, 0 }, { 40, 198, 18, Way::FIXED, true, 0 }, { 41, 277, 70, Way::FIXED, true, 0 },
				{ 39, 362, 30, Way::FIXED, false, 0 }, { 42, 36, 44, Way::FIXED, false, 0 }, { 42, 250, 51, Way::FIXED, true, 30 }, { 44, 150, 12, Way::FIXED, false, 20 },
				{ 45, 298, 91, Way::STANDS, true, 0 }, { 30, 110, 99, Way::STANDS, true, 0 }, { 46, 25, 111, Way::STANDS, true, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 },
				{ 48, -80, 0, Way::CEILING, false, 0 }, { 49, 48, 0, Way::CEILING, false, 0 }, { 48, 176, 0, Way::CEILING, false, 0 }, { 49, 304, 0, Way::CEILING, false, 0 },
				{ 47, 0, 0, Way::BELOW, false, 0 }, { 50, 0, 119, Way::GROUND, false, 0 }, { 51, 128, 119, Way::GROUND, false, 0 }, { 50, 256, 119, Way::GROUND, false, 0 },
				{ 51, 384, 119, Way::GROUND, false, 0 }, { 59, 24, 135, Way::GROUND, false, 0 }, { 59, 144, 135, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 },
				{ 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_29[] =
			{
				{ 40, -43, 24, Way::FIXED, true, 0 }, { 41, 76, 18, Way::FIXED, true, 0 }, { 39, 200, 70, Way::FIXED, true, 0 }, { 40, 294, 30, Way::FIXED, false, 0 },
				{ 41, 371, 78, Way::FIXED, false, 0 }, { 53, 170, 58, Way::FIXED, true, 0 }, { 43, 40, 44, Way::FIXED, true, 30 }, { 45, 88, 91, Way::STANDS, false, 0 },
				{ 30, 268, 99, Way::STANDS, true, 0 }, { 46, 375, 111, Way::STANDS, true, 0 }, { 47, 0, 0, Way::ABOVE, false, 0 }, { 49, -20, 0, Way::CEILING, false, 0 },
				{ 48, 108, 0, Way::CEILING, false, 0 }, { 49, 236, 0, Way::CEILING, false, 0 }, { 48, 364, 0, Way::CEILING, false, 0 }, { 47, 0, 0, Way::BELOW, false, 0 },
				{ 51, -32, 119, Way::GROUND, false, 0 }, { 50, 96, 119, Way::GROUND, false, 0 }, { 51, 224, 119, Way::GROUND, false, 0 }, { 50, 352, 119, Way::GROUND, false, 0 },
				{ 51, 480, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 52, 390, 0, Way::FIXED, true, 0 }
			};

			struct Scene { uint32 mBack; const Piece* mPieces; size_t mCount; };
			#define PIECES(list) list, sizeof(list) / sizeof(Piece)
			const Scene ROOMS[] =
			{
				{ 0x120c1e, PIECES(ROOM_0) },
				{ 0x000a0e, PIECES(ROOM_1) },
				{ 0x000a0e, PIECES(ROOM_2) },
				{ 0x000a0e, PIECES(ROOM_3) },
				{ 0x000a0e, PIECES(ROOM_4) },
				{ 0x120c1e, PIECES(ROOM_5) },
				{ 0x000000, PIECES(ROOM_6) },
				{ 0x120c1e, PIECES(ROOM_7) },
				{ 0x000000, PIECES(ROOM_8) },
				{ 0x04020c, PIECES(ROOM_9) },
				{ 0x000a0e, PIECES(ROOM_10) },
				{ 0x120c1e, PIECES(ROOM_11) },
				{ 0x0c040a, PIECES(ROOM_12) },
				{ 0x0c040a, PIECES(ROOM_13) },
				{ 0x000a0e, PIECES(ROOM_14) },
				{ 0x000a0e, PIECES(ROOM_15) },
				{ 0x000000, PIECES(ROOM_16) },
				{ 0x120c1e, PIECES(ROOM_17) },
				{ 0x0c040a, PIECES(ROOM_18) },
				{ 0x000000, PIECES(ROOM_19) },
				{ 0x120c1e, PIECES(ROOM_20) },
				{ 0x04020c, PIECES(ROOM_21) },
				{ 0x120c1e, PIECES(ROOM_22) },
				{ 0x0c040a, PIECES(ROOM_23) },
				{ 0x120c1e, PIECES(ROOM_24) },
				{ 0x0c040a, PIECES(ROOM_25) },
				{ 0x120c1e, PIECES(ROOM_26) },
				{ 0x0c040a, PIECES(ROOM_27) },
				{ 0x0c040a, PIECES(ROOM_28) },
				{ 0x0c040a, PIECES(ROOM_29) }
			};

			uint32 getColor(uint32 rgb)  { return 0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16); }

			uint32 shade(uint32 pixel, uint32 back, int amount)
			{
				uint32 result = 0xff000000;
				for (int shift = 0; shift < 24; shift += 8)
					result |= ((((pixel >> shift) & 0xff) * (256 - amount) + ((back >> shift) & 0xff) * amount) >> 8) << shift;
				return result;
			}
		}

		void paintDepths(int numRooms, const int* rooms, const int8* rises, const int8* drops, Bitmap& outBitmap)
		{
			if (rooms == nullptr)
			{
				depthsart::paint(depthsart::SKY, outBitmap);
				return;
			}
			outBitmap.create(W, H * numRooms, 0xff000000);
			std::map<int, Bitmap> pictures;
			for (int row = 0; row < numRooms; ++row)
			{
				const Scene& room = ROOMS[rooms[row]];
				const int left = rooms[row] % 6 * W;
				const int deckY = rooms[row] / 6 * H;
				const int8* const rise = rises + row * W;
				const int8* const drop = drops + row * W;
				const uint32 back = getColor(room.mBack);
				uint32* const target = outBitmap.getData() + row * H * W;
				for (int k = 0; k < W * H; ++k)
					target[k] = back;
				for (size_t k = 0; k < room.mCount; ++k)
				{
					const Piece& piece = room.mPieces[k];
					Bitmap& picture = pictures[piece.mPicture];
					if (picture.empty())
						depthsart::paint(piece.mPicture, picture);
					if (piece.mWay >= Way::ALL)
					{
						for (int y = 0; y < H; ++y)
						{
							const uint32* const from = picture.getData() + ((deckY + y) & 127) * 128;
							for (int x = 0; x < W; ++x)
							{
								const bool isRock = (piece.mWay == Way::ALL) || (piece.mWay == Way::LEFT && x < piece.mX) || (piece.mWay == Way::RIGHT && x >= piece.mX) ||
													(piece.mWay == Way::BELOW && y >= H - rise[x]) || (piece.mWay == Way::ABOVE && y < drop[x]);
								if (isRock)
									target[y * W + x] = from[(left + x) & 127];
							}
						}
						continue;
					}
					const int width = picture.getWidth();
					const int height = picture.getHeight();
					int moved = 0;
					if (piece.mWay == Way::STANDS || piece.mWay == Way::HANGS)
					{
						// Where the ground is lowest below it, so that nothing floats
						const int edge = (piece.mWay == Way::STANDS) ? (width / 5) : 0;
						moved = 1000;
						for (int i = edge; i < width - edge; ++i)
						{
							const int x = std::max(0, std::min(piece.mX + i, W - 1));
							moved = std::min<int>(moved, (piece.mWay == Way::STANDS) ? rise[x] : drop[x]);
						}
						if (piece.mWay == Way::STANDS)
							moved = -moved;
					}
					for (int i = 0; i < width; ++i)
					{
						const int x = piece.mX + i;
						if (x < 0 || x >= W)
							continue;
						const uint32* from = picture.getData() + (piece.mFlip ? (width - 1 - i) : i);
						const int top = piece.mY + ((piece.mWay == Way::GROUND) ? -rise[x] : (piece.mWay == Way::CEILING) ? drop[x] : moved);
						for (int j = 0; j < height; ++j, from += width)
						{
							if ((*from >> 24) != 0 && top + j >= 0 && top + j < H)
								target[(top + j) * W + x] = (piece.mShade == 0) ? *from : shade(*from, back, piece.mShade);
						}
					}
				}
			}
		}
	}
}

#endif
