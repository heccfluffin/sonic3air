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
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 2, 251, 78, Way::STANDS, false, 0 },
				{ 3, 123, 64, Way::STANDS, false, 0 }, { 4, 0, 0, Way::ABOVE, false, 0 }, { 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 },
				{ 5, 256, 0, Way::CEILING, false, 0 }, { 5, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 },
				{ 6, 64, 119, Way::GROUND, false, 0 }, { 6, 128, 119, Way::GROUND, false, 0 }, { 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 },
				{ 6, 320, 119, Way::GROUND, false, 0 }, { 6, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_1[] =
			{
				{ 9, -27, 33, Way::FIXED, false, 60 }, { 10, 50, 41, Way::FIXED, true, 0 }, { 11, 127, 66, Way::FIXED, true, 60 }, { 12, 199, 44, Way::FIXED, true, 0 },
				{ 9, 264, 38, Way::FIXED, true, 60 }, { 10, 350, 33, Way::FIXED, true, 0 }, { 13, 103, 16, Way::HANGS, false, 0 }, { 14, 308, 16, Way::HANGS, false, 0 },
				{ 15, -10, 123, Way::GROUND, false, 0 }, { 15, 29, 123, Way::GROUND, true, 0 }, { 16, 56, 112, Way::GROUND, false, 0 }, { 16, 115, 112, Way::GROUND, true, 0 },
				{ 17, 177, 118, Way::GROUND, true, 0 }, { 16, 222, 112, Way::GROUND, false, 0 }, { 18, 293, 127, Way::GROUND, true, 0 }, { 16, 311, 112, Way::GROUND, false, 0 },
				{ 18, 372, 127, Way::GROUND, false, 0 }, { 15, 390, 123, Way::GROUND, true, 0 }, { 19, 173, 44, Way::STANDS, false, 30 }, { 20, 40, 90, Way::STANDS, true, 30 },
				{ 20, 218, 91, Way::STANDS, false, 0 }, { 21, 341, 117, Way::STANDS, false, 0 }, { 21, 77, 117, Way::STANDS, false, 0 }, { 14, 341, 18, Way::HANGS, false, 0 },
				{ 22, 0, 0, Way::ABOVE, false, 0 }, { 23, -40, 0, Way::CEILING, false, 0 }, { 23, 88, 0, Way::CEILING, false, 0 }, { 24, 216, 0, Way::CEILING, false, 0 },
				{ 23, 344, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 }, { 25, -32, 119, Way::GROUND, false, 0 }, { 26, 96, 119, Way::GROUND, false, 0 },
				{ 25, 224, 119, Way::GROUND, false, 0 }, { 26, 352, 119, Way::GROUND, false, 0 }, { 25, 480, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 },
				{ 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_2[] =
			{
				{ 10, -32, 56, Way::FIXED, true, 60 }, { 11, 52, 35, Way::FIXED, false, 0 }, { 12, 116, 33, Way::FIXED, false, 60 }, { 9, 206, 74, Way::FIXED, true, 0 },
				{ 10, 279, 28, Way::FIXED, false, 60 }, { 11, 332, 40, Way::FIXED, false, 0 }, { 14, 88, 16, Way::HANGS, false, 0 }, { 27, 293, 16, Way::HANGS, false, 20 },
				{ 16, -10, 112, Way::GROUND, true, 0 }, { 17, 61, 118, Way::GROUND, true, 0 }, { 16, 117, 112, Way::GROUND, true, 0 }, { 16, 176, 112, Way::GROUND, true, 0 },
				{ 15, 258, 123, Way::GROUND, false, 0 }, { 18, 290, 127, Way::GROUND, true, 0 }, { 15, 306, 123, Way::GROUND, true, 0 }, { 16, 334, 112, Way::GROUND, true, 0 },
				{ 16, 410, 112, Way::GROUND, false, 0 }, { 20, 185, 90, Way::STANDS, false, 30 }, { 20, 261, 91, Way::STANDS, false, 0 }, { 14, 209, 18, Way::HANGS, false, 0 },
				{ 22, 0, 0, Way::ABOVE, false, 0 }, { 23, -80, 0, Way::CEILING, false, 0 }, { 24, 48, 0, Way::CEILING, false, 0 }, { 23, 176, 0, Way::CEILING, false, 0 },
				{ 23, 304, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 }, { 26, -64, 119, Way::GROUND, false, 0 }, { 25, 64, 119, Way::GROUND, false, 0 },
				{ 26, 192, 119, Way::GROUND, false, 0 }, { 25, 320, 119, Way::GROUND, false, 0 }, { 26, 448, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 },
				{ 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_3[] =
			{
				{ 11, -19, 59, Way::FIXED, false, 60 }, { 12, 43, 37, Way::FIXED, true, 0 }, { 9, 121, 27, Way::FIXED, true, 60 }, { 10, 202, 26, Way::FIXED, true, 0 },
				{ 11, 280, 58, Way::FIXED, false, 60 }, { 12, 337, 70, Way::FIXED, false, 0 }, { 27, 97, 16, Way::HANGS, false, 20 }, { 13, 285, 16, Way::HANGS, false, 0 },
				{ 16, -10, 112, Way::GROUND, true, 0 }, { 16, 52, 112, Way::GROUND, false, 0 }, { 17, 108, 118, Way::GROUND, false, 0 }, { 16, 150, 112, Way::GROUND, true, 0 },
				{ 16, 222, 112, Way::GROUND, true, 0 }, { 16, 286, 112, Way::GROUND, true, 0 }, { 15, 345, 123, Way::GROUND, true, 0 }, { 17, 373, 118, Way::GROUND, true, 0 },
				{ 28, 211, 66, Way::STANDS, false, 30 }, { 19, 33, 44, Way::STANDS, false, 30 }, { 20, 294, 91, Way::STANDS, false, 0 }, { 29, 229, 18, Way::HANGS, false, 0 },
				{ 22, 0, 0, Way::ABOVE, false, 0 }, { 24, -24, 0, Way::CEILING, false, 0 }, { 23, 104, 0, Way::CEILING, false, 0 }, { 23, 232, 0, Way::CEILING, false, 0 },
				{ 24, 360, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 }, { 25, -96, 119, Way::GROUND, false, 0 }, { 26, 32, 119, Way::GROUND, false, 0 },
				{ 25, 160, 119, Way::GROUND, false, 0 }, { 26, 288, 119, Way::GROUND, false, 0 }, { 25, 416, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 },
				{ 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_4[] =
			{
				{ 12, -31, 49, Way::FIXED, false, 60 }, { 9, 40, 40, Way::FIXED, false, 0 }, { 10, 127, 44, Way::FIXED, false, 60 }, { 11, 197, 66, Way::FIXED, false, 0 },
				{ 12, 268, 27, Way::FIXED, false, 60 }, { 9, 333, 59, Way::FIXED, false, 0 }, { 13, 83, 16, Way::HANGS, false, 0 }, { 14, 284, 16, Way::HANGS, false, 0 },
				{ 16, -10, 112, Way::GROUND, false, 0 }, { 18, 62, 127, Way::GROUND, false, 0 }, { 18, 84, 127, Way::GROUND, true, 0 }, { 16, 102, 112, Way::GROUND, false, 0 },
				{ 18, 159, 127, Way::GROUND, false, 0 }, { 15, 180, 123, Way::GROUND, false, 0 }, { 18, 210, 127, Way::GROUND, false, 0 }, { 16, 229, 112, Way::GROUND, true, 0 },
				{ 16, 288, 112, Way::GROUND, true, 0 }, { 17, 354, 118, Way::GROUND, false, 0 }, { 16, 391, 112, Way::GROUND, true, 0 }, { 19, 335, 44, Way::STANDS, false, 30 },
				{ 20, 61, 90, Way::STANDS, false, 30 }, { 20, 145, 91, Way::STANDS, true, 0 }, { 30, 252, 105, Way::STANDS, true, 0 }, { 21, 376, 117, Way::STANDS, true, 0 },
				{ 29, 228, 18, Way::HANGS, false, 0 }, { 22, 0, 0, Way::ABOVE, false, 0 }, { 23, -64, 0, Way::CEILING, false, 0 }, { 23, 64, 0, Way::CEILING, false, 0 },
				{ 24, 192, 0, Way::CEILING, false, 0 }, { 23, 320, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 }, { 26, 0, 119, Way::GROUND, false, 0 },
				{ 25, 128, 119, Way::GROUND, false, 0 }, { 26, 256, 119, Way::GROUND, false, 0 }, { 25, 384, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 },
				{ 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_5[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 3, 153, 64, Way::STANDS, false, 0 },
				{ 4, 0, 0, Way::ABOVE, false, 0 }, { 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 }, { 5, 256, 0, Way::CEILING, false, 0 },
				{ 5, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 }, { 6, 64, 119, Way::GROUND, false, 0 },
				{ 6, 128, 119, Way::GROUND, false, 0 }, { 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 }, { 6, 320, 119, Way::GROUND, false, 0 },
				{ 6, 384, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_6[] =
			{
				{ 22, 0, 0, Way::ALL, false, 0 }, { 31, 300, 20, Way::STANDS, true, 70 }, { 32, 40, 110, Way::STANDS, false, 70 }
			};
			const Piece ROOM_7[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 33, 147, 52, Way::STANDS, true, 0 },
				{ 34, 286, 52, Way::STANDS, false, 0 }, { 4, 0, 0, Way::ABOVE, false, 0 }, { 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 },
				{ 5, 256, 0, Way::CEILING, false, 0 }, { 5, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 },
				{ 6, 64, 119, Way::GROUND, false, 0 }, { 6, 128, 119, Way::GROUND, false, 0 }, { 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 },
				{ 6, 320, 119, Way::GROUND, false, 0 }, { 6, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_8[] =
			{
				{ 22, 0, 0, Way::ALL, false, 0 }, { 35, 60, 60, Way::FIXED, true, 70 }, { 31, 300, 96, Way::STANDS, true, 70 }
			};
			const Piece ROOM_9[] =
			{
				{ 12, 150, 20, Way::FIXED, false, 40 }, { 9, 260, 84, Way::FIXED, true, 40 }, { 10, 90, 100, Way::FIXED, false, 40 }, { 11, 200, 60, Way::FIXED, true, 40 },
				{ 9, 30, 20, Way::FIXED, false, 40 }, { 12, 300, 10, Way::FIXED, true, 40 }, { 22, 48, 0, Way::LEFT, false, 0 }, { 22, 368, 0, Way::RIGHT, false, 0 },
				{ 36, 46, 0, Way::FIXED, false, 0 }, { 36, 344, 0, Way::FIXED, true, 0 }, { 37, 100, 0, Way::FIXED, false, 0 }, { 38, 316, 14, Way::FIXED, false, 0 },
				{ 38, 316, 90, Way::FIXED, false, 0 }, { 13, 140, 0, Way::HANGS, false, 0 }, { 14, 230, 0, Way::HANGS, false, 0 }, { 29, 330, 0, Way::HANGS, false, 0 }
			};
			const Piece ROOM_10[] =
			{
				{ 10, -11, 49, Way::FIXED, false, 60 }, { 11, 58, 43, Way::FIXED, true, 0 }, { 12, 134, 33, Way::FIXED, true, 60 }, { 9, 184, 63, Way::FIXED, false, 0 },
				{ 10, 267, 66, Way::FIXED, true, 60 }, { 11, 339, 45, Way::FIXED, true, 0 }, { 13, 113, 16, Way::HANGS, false, 0 }, { 14, 314, 16, Way::HANGS, false, 0 },
				{ 16, -10, 112, Way::GROUND, false, 0 }, { 15, 50, 123, Way::GROUND, true, 0 }, { 18, 79, 127, Way::GROUND, false, 0 }, { 16, 96, 112, Way::GROUND, false, 0 },
				{ 16, 159, 112, Way::GROUND, true, 0 }, { 17, 236, 118, Way::GROUND, true, 0 }, { 16, 288, 112, Way::GROUND, false, 0 }, { 16, 342, 112, Way::GROUND, false, 0 },
				{ 19, 262, 44, Way::STANDS, true, 30 }, { 20, 111, 90, Way::STANDS, true, 30 }, { 20, 304, 91, Way::STANDS, false, 0 }, { 30, 152, 105, Way::STANDS, true, 0 },
				{ 21, 374, 117, Way::STANDS, true, 0 }, { 14, 208, 18, Way::HANGS, false, 0 }, { 22, 0, 0, Way::ABOVE, false, 0 }, { 23, -16, 0, Way::CEILING, false, 0 },
				{ 23, 112, 0, Way::CEILING, false, 0 }, { 24, 240, 0, Way::CEILING, false, 0 }, { 23, 368, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 },
				{ 26, -64, 119, Way::GROUND, false, 0 }, { 25, 64, 119, Way::GROUND, false, 0 }, { 26, 192, 119, Way::GROUND, false, 0 }, { 25, 320, 119, Way::GROUND, false, 0 },
				{ 26, 448, 119, Way::GROUND, false, 0 }, { 36, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_11[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 39, 334, 52, Way::STANDS, true, 0 },
				{ 3, 93, 64, Way::STANDS, false, 0 }, { 4, 0, 0, Way::ABOVE, false, 0 }, { 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 },
				{ 5, 256, 0, Way::CEILING, false, 0 }, { 5, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 },
				{ 6, 64, 119, Way::GROUND, false, 0 }, { 6, 128, 119, Way::GROUND, false, 0 }, { 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 },
				{ 6, 320, 119, Way::GROUND, false, 0 }, { 6, 384, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_12[] =
			{
				{ 40, -28, 30, Way::FIXED, true, 0 }, { 41, 71, 78, Way::FIXED, true, 0 }, { 42, 204, 24, Way::FIXED, false, 0 }, { 40, 294, 18, Way::FIXED, true, 0 },
				{ 41, 380, 70, Way::FIXED, false, 0 }, { 43, 36, 55, Way::FIXED, true, 0 }, { 44, 250, 35, Way::FIXED, true, 30 }, { 45, 150, 12, Way::FIXED, false, 20 },
				{ 46, 225, 91, Way::STANDS, true, 0 }, { 47, 32, 111, Way::STANDS, false, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 }, { 49, -50, 0, Way::CEILING, false, 0 },
				{ 50, 78, 0, Way::CEILING, false, 0 }, { 49, 206, 0, Way::CEILING, false, 0 }, { 50, 334, 0, Way::CEILING, false, 0 }, { 48, 0, 0, Way::BELOW, false, 0 },
				{ 51, 0, 119, Way::GROUND, false, 0 }, { 52, 128, 119, Way::GROUND, false, 0 }, { 51, 256, 119, Way::GROUND, false, 0 }, { 52, 384, 119, Way::GROUND, false, 0 },
				{ 53, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_13[] =
			{
				{ 42, -19, 78, Way::FIXED, true, 0 }, { 40, 66, 24, Way::FIXED, true, 0 }, { 41, 178, 18, Way::FIXED, true, 0 }, { 42, 283, 70, Way::FIXED, true, 0 },
				{ 40, 379, 30, Way::FIXED, true, 0 }, { 54, 170, 51, Way::FIXED, false, 0 }, { 43, 40, 36, Way::FIXED, false, 30 }, { 31, 241, 99, Way::STANDS, false, 0 },
				{ 32, 99, 115, Way::STANDS, false, 0 }, { 47, 372, 111, Way::STANDS, false, 0 }, { 32, 22, 115, Way::STANDS, false, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 },
				{ 50, -100, 0, Way::CEILING, false, 0 }, { 49, 28, 0, Way::CEILING, false, 0 }, { 50, 156, 0, Way::CEILING, false, 0 }, { 49, 284, 0, Way::CEILING, false, 0 },
				{ 48, 0, 0, Way::BELOW, false, 0 }, { 52, -32, 119, Way::GROUND, false, 0 }, { 51, 96, 119, Way::GROUND, false, 0 }, { 52, 224, 119, Way::GROUND, false, 0 },
				{ 51, 352, 119, Way::GROUND, false, 0 }, { 52, 480, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_14[] =
			{
				{ 10, -21, 56, Way::FIXED, false, 60 }, { 11, 44, 63, Way::FIXED, false, 0 }, { 12, 130, 61, Way::FIXED, true, 60 }, { 9, 207, 71, Way::FIXED, false, 0 },
				{ 10, 280, 36, Way::FIXED, false, 60 }, { 11, 339, 40, Way::FIXED, false, 0 }, { 14, 75, 16, Way::HANGS, false, 0 }, { 27, 276, 16, Way::HANGS, false, 20 },
				{ 55, 162, 47, Way::STANDS, false, 20 }, { 18, -10, 127, Way::GROUND, false, 0 }, { 16, 12, 112, Way::GROUND, false, 0 }, { 16, 66, 112, Way::GROUND, false, 0 },
				{ 16, 135, 112, Way::GROUND, true, 0 }, { 16, 193, 112, Way::GROUND, false, 0 }, { 15, 265, 123, Way::GROUND, true, 0 }, { 16, 299, 112, Way::GROUND, true, 0 },
				{ 18, 380, 127, Way::GROUND, false, 0 }, { 17, 402, 118, Way::GROUND, true, 0 }, { 20, 40, 90, Way::STANDS, true, 30 }, { 28, 282, 66, Way::STANDS, true, 30 },
				{ 21, 77, 117, Way::STANDS, true, 0 }, { 14, 123, 18, Way::HANGS, false, 0 }, { 22, 0, 0, Way::ABOVE, false, 0 }, { 23, -80, 0, Way::CEILING, false, 0 },
				{ 24, 48, 0, Way::CEILING, false, 0 }, { 23, 176, 0, Way::CEILING, false, 0 }, { 23, 304, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 },
				{ 26, -64, 119, Way::GROUND, false, 0 }, { 25, 64, 119, Way::GROUND, false, 0 }, { 26, 192, 119, Way::GROUND, false, 0 }, { 25, 320, 119, Way::GROUND, false, 0 },
				{ 26, 448, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_15[] =
			{
				{ 11, -31, 39, Way::FIXED, false, 60 }, { 12, 40, 35, Way::FIXED, false, 0 }, { 9, 120, 26, Way::FIXED, false, 60 }, { 10, 206, 36, Way::FIXED, false, 0 },
				{ 11, 270, 43, Way::FIXED, true, 60 }, { 12, 335, 38, Way::FIXED, false, 0 }, { 27, 67, 16, Way::HANGS, false, 20 }, { 13, 279, 16, Way::HANGS, false, 0 },
				{ 16, -10, 112, Way::GROUND, true, 0 }, { 16, 45, 112, Way::GROUND, true, 0 }, { 16, 127, 112, Way::GROUND, false, 0 }, { 15, 183, 123, Way::GROUND, false, 0 },
				{ 15, 215, 123, Way::GROUND, false, 0 }, { 17, 246, 118, Way::GROUND, false, 0 }, { 16, 294, 112, Way::GROUND, false, 0 }, { 18, 351, 127, Way::GROUND, false, 0 },
				{ 17, 373, 118, Way::GROUND, false, 0 }, { 19, 145, 44, Way::STANDS, false, 30 }, { 30, 330, 105, Way::STANDS, false, 0 }, { 21, 62, 117, Way::STANDS, true, 0 },
				{ 21, 256, 117, Way::STANDS, false, 0 }, { 29, 184, 18, Way::HANGS, false, 0 }, { 22, 0, 0, Way::ABOVE, false, 0 }, { 24, -24, 0, Way::CEILING, false, 0 },
				{ 23, 104, 0, Way::CEILING, false, 0 }, { 23, 232, 0, Way::CEILING, false, 0 }, { 24, 360, 0, Way::CEILING, false, 0 }, { 22, 0, 0, Way::BELOW, false, 0 },
				{ 25, -96, 119, Way::GROUND, false, 0 }, { 26, 32, 119, Way::GROUND, false, 0 }, { 25, 160, 119, Way::GROUND, false, 0 }, { 26, 288, 119, Way::GROUND, false, 0 },
				{ 25, 416, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 36, 390, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_16[] =
			{
				{ 22, 0, 0, Way::ALL, false, 0 }, { 28, 170, 74, Way::STANDS, true, 70 }
			};
			const Piece ROOM_17[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 4, 0, 0, Way::ABOVE, false, 0 },
				{ 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 }, { 5, 256, 0, Way::CEILING, false, 0 }, { 5, 384, 0, Way::CEILING, false, 0 },
				{ 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 }, { 6, 64, 119, Way::GROUND, false, 0 }, { 6, 128, 119, Way::GROUND, false, 0 },
				{ 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 }, { 6, 320, 119, Way::GROUND, false, 0 }, { 6, 384, 119, Way::GROUND, false, 0 },
				{ 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_18[] =
			{
				{ 40, -41, 78, Way::FIXED, true, 0 }, { 41, 88, 24, Way::FIXED, true, 0 }, { 42, 179, 18, Way::FIXED, true, 0 }, { 40, 287, 70, Way::FIXED, true, 0 },
				{ 41, 383, 30, Way::FIXED, false, 0 }, { 43, 60, 48, Way::FIXED, true, 0 }, { 44, 300, 58, Way::FIXED, true, 30 }, { 45, 196, 12, Way::FIXED, false, 20 },
				{ 46, 342, 91, Way::STANDS, false, 0 }, { 31, 241, 99, Way::STANDS, true, 0 }, { 47, 83, 111, Way::STANDS, false, 0 }, { 32, 171, 115, Way::STANDS, true, 0 },
				{ 47, 26, 111, Way::STANDS, true, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 }, { 49, -20, 0, Way::CEILING, false, 0 }, { 50, 108, 0, Way::CEILING, false, 0 },
				{ 49, 236, 0, Way::CEILING, false, 0 }, { 50, 364, 0, Way::CEILING, false, 0 }, { 48, 0, 0, Way::BELOW, false, 0 }, { 51, -64, 119, Way::GROUND, false, 0 },
				{ 52, 64, 119, Way::GROUND, false, 0 }, { 51, 192, 119, Way::GROUND, false, 0 }, { 52, 320, 119, Way::GROUND, false, 0 }, { 51, 448, 119, Way::GROUND, false, 0 },
				{ 53, 0, 0, Way::FIXED, false, 0 }, { 53, 390, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_19[] =
			{
				{ 48, 0, 0, Way::ALL, false, 0 }, { 35, 110, 30, Way::FIXED, false, 70 }, { 31, 40, 100, Way::STANDS, true, 70 }, { 32, 360, 24, Way::STANDS, false, 70 }
			};
			const Piece ROOM_20[] =
			{
				{ 56, 0, 0, Way::FIXED, false, 96 }, { 56, 64, 0, Way::FIXED, false, 96 }, { 56, 128, 0, Way::FIXED, false, 96 }, { 56, 192, 0, Way::FIXED, false, 96 },
				{ 56, 256, 0, Way::FIXED, false, 96 }, { 56, 320, 0, Way::FIXED, false, 96 }, { 56, 384, 0, Way::FIXED, false, 96 }, { 56, 0, 64, Way::FIXED, false, 96 },
				{ 56, 64, 64, Way::FIXED, false, 96 }, { 56, 128, 64, Way::FIXED, false, 96 }, { 56, 192, 64, Way::FIXED, false, 96 }, { 56, 256, 64, Way::FIXED, false, 96 },
				{ 56, 320, 64, Way::FIXED, false, 96 }, { 56, 384, 64, Way::FIXED, false, 96 }, { 56, 0, 128, Way::FIXED, false, 96 }, { 56, 64, 128, Way::FIXED, false, 96 },
				{ 56, 128, 128, Way::FIXED, false, 96 }, { 56, 192, 128, Way::FIXED, false, 96 }, { 56, 256, 128, Way::FIXED, false, 96 }, { 56, 320, 128, Way::FIXED, false, 96 },
				{ 56, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 34, 334, 52, Way::STANDS, false, 0 },
				{ 4, 0, 0, Way::ABOVE, false, 0 }, { 57, 0, 0, Way::CEILING, false, 0 }, { 57, 128, 0, Way::CEILING, false, 0 }, { 57, 256, 0, Way::CEILING, false, 0 },
				{ 57, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 58, 0, 119, Way::GROUND, false, 0 }, { 58, 64, 119, Way::GROUND, false, 0 },
				{ 58, 128, 119, Way::GROUND, false, 0 }, { 58, 192, 119, Way::GROUND, false, 0 }, { 58, 256, 119, Way::GROUND, false, 0 }, { 58, 320, 119, Way::GROUND, false, 0 },
				{ 58, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 7, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_21[] =
			{
				{ 12, 150, 20, Way::FIXED, false, 40 }, { 9, 260, 84, Way::FIXED, true, 40 }, { 10, 90, 100, Way::FIXED, false, 40 }, { 11, 200, 60, Way::FIXED, true, 40 },
				{ 9, 30, 20, Way::FIXED, false, 40 }, { 12, 300, 10, Way::FIXED, true, 40 }, { 48, 48, 0, Way::LEFT, false, 0 }, { 48, 368, 0, Way::RIGHT, false, 0 },
				{ 53, 46, 0, Way::FIXED, false, 0 }, { 53, 344, 0, Way::FIXED, true, 0 }, { 37, 290, 0, Way::FIXED, false, 0 }, { 38, 80, 14, Way::FIXED, false, 0 },
				{ 38, 80, 90, Way::FIXED, false, 0 }, { 14, 150, 0, Way::HANGS, false, 0 }, { 29, 90, 0, Way::HANGS, false, 0 }
			};
			const Piece ROOM_22[] =
			{
				{ 56, 0, 0, Way::FIXED, false, 96 }, { 56, 64, 0, Way::FIXED, false, 96 }, { 56, 128, 0, Way::FIXED, false, 96 }, { 56, 192, 0, Way::FIXED, false, 96 },
				{ 56, 256, 0, Way::FIXED, false, 96 }, { 56, 320, 0, Way::FIXED, false, 96 }, { 56, 384, 0, Way::FIXED, false, 96 }, { 56, 0, 64, Way::FIXED, false, 96 },
				{ 56, 64, 64, Way::FIXED, false, 96 }, { 56, 128, 64, Way::FIXED, false, 96 }, { 56, 192, 64, Way::FIXED, false, 96 }, { 56, 256, 64, Way::FIXED, false, 96 },
				{ 56, 320, 64, Way::FIXED, false, 96 }, { 56, 384, 64, Way::FIXED, false, 96 }, { 56, 0, 128, Way::FIXED, false, 96 }, { 56, 64, 128, Way::FIXED, false, 96 },
				{ 56, 128, 128, Way::FIXED, false, 96 }, { 56, 192, 128, Way::FIXED, false, 96 }, { 56, 256, 128, Way::FIXED, false, 96 }, { 56, 320, 128, Way::FIXED, false, 96 },
				{ 56, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 33, 148, 52, Way::STANDS, false, 0 },
				{ 39, 293, 52, Way::STANDS, false, 0 }, { 3, 41, 64, Way::STANDS, false, 0 }, { 4, 0, 0, Way::ABOVE, false, 0 }, { 57, 0, 0, Way::CEILING, false, 0 },
				{ 57, 128, 0, Way::CEILING, false, 0 }, { 57, 256, 0, Way::CEILING, false, 0 }, { 57, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 },
				{ 58, 0, 119, Way::GROUND, false, 0 }, { 58, 64, 119, Way::GROUND, false, 0 }, { 58, 128, 119, Way::GROUND, false, 0 }, { 58, 192, 119, Way::GROUND, false, 0 },
				{ 58, 256, 119, Way::GROUND, false, 0 }, { 58, 320, 119, Way::GROUND, false, 0 }, { 58, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 },
				{ 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_23[] =
			{
				{ 41, -40, 78, Way::FIXED, true, 0 }, { 42, 82, 24, Way::FIXED, false, 0 }, { 40, 190, 18, Way::FIXED, true, 0 }, { 41, 301, 70, Way::FIXED, false, 0 },
				{ 42, 365, 30, Way::FIXED, true, 0 }, { 54, 210, 47, Way::FIXED, false, 0 }, { 44, 36, 35, Way::FIXED, true, 30 }, { 46, 342, 91, Way::STANDS, true, 0 },
				{ 31, 241, 99, Way::STANDS, false, 0 }, { 47, 83, 111, Way::STANDS, true, 0 }, { 32, 171, 115, Way::STANDS, true, 0 }, { 47, 26, 111, Way::STANDS, false, 0 },
				{ 48, 0, 0, Way::ABOVE, false, 0 }, { 50, -50, 0, Way::CEILING, false, 0 }, { 49, 78, 0, Way::CEILING, false, 0 }, { 50, 206, 0, Way::CEILING, false, 0 },
				{ 49, 334, 0, Way::CEILING, false, 0 }, { 48, 0, 0, Way::BELOW, false, 0 }, { 52, -96, 119, Way::GROUND, false, 0 }, { 51, 32, 119, Way::GROUND, false, 0 },
				{ 52, 160, 119, Way::GROUND, false, 0 }, { 51, 288, 119, Way::GROUND, false, 0 }, { 52, 416, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 },
				{ 53, 390, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_24[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 3, 268, 64, Way::STANDS, true, 0 },
				{ 2, 75, 78, Way::STANDS, false, 0 }, { 4, 0, 0, Way::ABOVE, false, 0 }, { 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 },
				{ 5, 256, 0, Way::CEILING, false, 0 }, { 5, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 },
				{ 6, 64, 119, Way::GROUND, false, 0 }, { 6, 128, 119, Way::GROUND, false, 0 }, { 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 },
				{ 6, 320, 119, Way::GROUND, false, 0 }, { 6, 384, 119, Way::GROUND, false, 0 }, { 7, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_25[] =
			{
				{ 42, -25, 18, Way::FIXED, true, 0 }, { 40, 67, 70, Way::FIXED, true, 0 }, { 41, 176, 30, Way::FIXED, true, 0 }, { 42, 292, 78, Way::FIXED, true, 0 },
				{ 40, 384, 24, Way::FIXED, false, 0 }, { 54, 170, 58, Way::FIXED, false, 0 }, { 43, 40, 37, Way::FIXED, true, 30 }, { 46, 220, 91, Way::STANDS, false, 0 },
				{ 31, 75, 99, Way::STANDS, true, 0 }, { 47, 352, 111, Way::STANDS, false, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 }, { 50, -40, 0, Way::CEILING, false, 0 },
				{ 49, 88, 0, Way::CEILING, false, 0 }, { 50, 216, 0, Way::CEILING, false, 0 }, { 49, 344, 0, Way::CEILING, false, 0 }, { 48, 0, 0, Way::BELOW, false, 0 },
				{ 52, -32, 119, Way::GROUND, false, 0 }, { 51, 96, 119, Way::GROUND, false, 0 }, { 52, 224, 119, Way::GROUND, false, 0 }, { 51, 352, 119, Way::GROUND, false, 0 },
				{ 52, 480, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_26[] =
			{
				{ 0, 0, 0, Way::FIXED, false, 96 }, { 0, 64, 0, Way::FIXED, false, 96 }, { 0, 128, 0, Way::FIXED, false, 96 }, { 0, 192, 0, Way::FIXED, false, 96 },
				{ 0, 256, 0, Way::FIXED, false, 96 }, { 0, 320, 0, Way::FIXED, false, 96 }, { 0, 384, 0, Way::FIXED, false, 96 }, { 0, 0, 64, Way::FIXED, false, 96 },
				{ 0, 64, 64, Way::FIXED, false, 96 }, { 0, 128, 64, Way::FIXED, false, 96 }, { 0, 192, 64, Way::FIXED, false, 96 }, { 0, 256, 64, Way::FIXED, false, 96 },
				{ 0, 320, 64, Way::FIXED, false, 96 }, { 0, 384, 64, Way::FIXED, false, 96 }, { 0, 0, 128, Way::FIXED, false, 96 }, { 0, 64, 128, Way::FIXED, false, 96 },
				{ 0, 128, 128, Way::FIXED, false, 96 }, { 0, 192, 128, Way::FIXED, false, 96 }, { 0, 256, 128, Way::FIXED, false, 96 }, { 0, 320, 128, Way::FIXED, false, 96 },
				{ 0, 384, 128, Way::FIXED, false, 96 }, { 1, 36, 20, Way::FIXED, false, 50 }, { 1, 352, 20, Way::FIXED, false, 50 }, { 59, 238, 36, Way::STANDS, true, 0 },
				{ 3, 101, 64, Way::STANDS, false, 0 }, { 4, 0, 0, Way::ABOVE, false, 0 }, { 5, 0, 0, Way::CEILING, false, 0 }, { 5, 128, 0, Way::CEILING, false, 0 },
				{ 5, 256, 0, Way::CEILING, false, 0 }, { 5, 384, 0, Way::CEILING, false, 0 }, { 4, 0, 0, Way::BELOW, false, 0 }, { 6, 0, 119, Way::GROUND, false, 0 },
				{ 6, 64, 119, Way::GROUND, false, 0 }, { 6, 128, 119, Way::GROUND, false, 0 }, { 6, 192, 119, Way::GROUND, false, 0 }, { 6, 256, 119, Way::GROUND, false, 0 },
				{ 6, 320, 119, Way::GROUND, false, 0 }, { 6, 384, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_27[] =
			{
				{ 40, -24, 30, Way::FIXED, true, 0 }, { 41, 93, 78, Way::FIXED, true, 0 }, { 42, 189, 24, Way::FIXED, false, 0 }, { 40, 292, 18, Way::FIXED, false, 0 },
				{ 41, 362, 70, Way::FIXED, false, 0 }, { 54, 210, 53, Way::FIXED, true, 0 }, { 44, 36, 54, Way::FIXED, true, 30 }, { 46, 157, 91, Way::STANDS, true, 0 },
				{ 31, 340, 99, Way::STANDS, true, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 }, { 50, -30, 0, Way::CEILING, false, 0 }, { 49, 98, 0, Way::CEILING, false, 0 },
				{ 50, 226, 0, Way::CEILING, false, 0 }, { 49, 354, 0, Way::CEILING, false, 0 }, { 48, 0, 0, Way::BELOW, false, 0 }, { 52, -96, 119, Way::GROUND, false, 0 },
				{ 51, 32, 119, Way::GROUND, false, 0 }, { 52, 160, 119, Way::GROUND, false, 0 }, { 51, 288, 119, Way::GROUND, false, 0 }, { 52, 416, 119, Way::GROUND, false, 0 },
				{ 8, 0, 0, Way::FIXED, false, 0 }, { 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_28[] =
			{
				{ 42, -20, 78, Way::FIXED, true, 0 }, { 40, 90, 24, Way::FIXED, false, 0 }, { 41, 198, 18, Way::FIXED, true, 0 }, { 42, 277, 70, Way::FIXED, true, 0 },
				{ 40, 362, 30, Way::FIXED, false, 0 }, { 43, 36, 44, Way::FIXED, false, 0 }, { 43, 250, 51, Way::FIXED, true, 30 }, { 45, 150, 12, Way::FIXED, false, 20 },
				{ 46, 120, 91, Way::STANDS, true, 0 }, { 31, 270, 99, Way::STANDS, true, 0 }, { 47, 26, 111, Way::STANDS, true, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 },
				{ 49, -80, 0, Way::CEILING, false, 0 }, { 50, 48, 0, Way::CEILING, false, 0 }, { 49, 176, 0, Way::CEILING, false, 0 }, { 50, 304, 0, Way::CEILING, false, 0 },
				{ 48, 0, 0, Way::BELOW, false, 0 }, { 51, 0, 119, Way::GROUND, false, 0 }, { 52, 128, 119, Way::GROUND, false, 0 }, { 51, 256, 119, Way::GROUND, false, 0 },
				{ 52, 384, 119, Way::GROUND, false, 0 }, { 60, 24, 135, Way::GROUND, false, 0 }, { 60, 144, 135, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 },
				{ 8, 402, 0, Way::FIXED, true, 0 }
			};
			const Piece ROOM_29[] =
			{
				{ 41, -43, 24, Way::FIXED, true, 0 }, { 42, 76, 18, Way::FIXED, true, 0 }, { 40, 200, 70, Way::FIXED, true, 0 }, { 41, 294, 30, Way::FIXED, false, 0 },
				{ 42, 371, 78, Way::FIXED, false, 0 }, { 54, 170, 58, Way::FIXED, true, 0 }, { 44, 40, 44, Way::FIXED, true, 30 }, { 46, 274, 91, Way::STANDS, false, 0 },
				{ 31, 105, 99, Way::STANDS, true, 0 }, { 47, 374, 111, Way::STANDS, true, 0 }, { 48, 0, 0, Way::ABOVE, false, 0 }, { 50, -20, 0, Way::CEILING, false, 0 },
				{ 49, 108, 0, Way::CEILING, false, 0 }, { 50, 236, 0, Way::CEILING, false, 0 }, { 49, 364, 0, Way::CEILING, false, 0 }, { 48, 0, 0, Way::BELOW, false, 0 },
				{ 52, -32, 119, Way::GROUND, false, 0 }, { 51, 96, 119, Way::GROUND, false, 0 }, { 52, 224, 119, Way::GROUND, false, 0 }, { 51, 352, 119, Way::GROUND, false, 0 },
				{ 52, 480, 119, Way::GROUND, false, 0 }, { 8, 0, 0, Way::FIXED, false, 0 }, { 53, 390, 0, Way::FIXED, true, 0 }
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
