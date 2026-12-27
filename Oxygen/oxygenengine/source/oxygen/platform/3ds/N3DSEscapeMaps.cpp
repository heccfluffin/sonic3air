/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the maps of the Escape Zone (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSEscapeMaps.h"

#include <algorithm>
#include <set>


namespace n3ds
{
	namespace escapemaps
	{
		namespace
		{
			const uint8_t AIR = 0x00;
			const uint8_t ____ = 0xff;		// Nothing to see there: the girders all around

			// Every room starts and ends the same way: with the floor (piece 0x02) in row 0, and the ceiling (0x03) in row -2. So they fit
			// together in any order. What's in them is relative to row 0, too; and all of it can be passed without a spring that isn't there
			const uint8_t START[] =
			{
				0x05, 0x05, 0x03, 0x4d, 0x4e, 0x4f, 0x03,
				 AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,
				0x02, 0x02, 0x02, 0xb1, 0xb3, 0xb2, 0x02,
			};
			const Ring START_RINGS[] = { { 420, 44 }, { 444, 44 }, { 468, 44 }, { 492, 44 }, { 516, 44 } };

			const uint8_t END[] =
			{
				0x06, 0x03, 0x0f,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,
				0x0f,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,
				 AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,
				0x24, 0x2f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04,
			};
			const Ring END_RINGS[] = { { 300, -20 }, { 324, -20 }, { 348, -20 }, { 372, -20 }, { 396, -20 }, { 420, -20 }, { 444, -20 }, { 468, -20 }, { 700, -20 }, { 724, -20 }, { 748, -20 }, { 772, -20 }, { 796, -20 }, { 820, -20 } };

			const uint8_t REACTOR[] =
			{
				____, ____, ____, ____, 0xa0, ____, ____, ____, ____,
				____, ____, ____, ____, 0xa0, ____, ____, ____, ____,
				____, ____, ____, ____, 0xa0, ____, ____, ____, ____,
				____, 0x06, 0xd2, 0xd2, 0xd4, 0xd2, 0xd2, 0x07, ____,
				0x03, 0x0f, 0xd0, 0xd0, 0xd5, 0xd0, 0xd0, 0x0e, 0x03,
				 AIR,  AIR, 0xd0, 0xd0, 0xdc, 0xd0, 0xd0,  AIR,  AIR,
				0x02, 0x02, 0xce, 0xce, 0xbb, 0xce, 0xce, 0x02, 0x02,
			};
			const Object REACTOR_OBJECTS[] = { { 420, 20, 0xa4, 0x20 }, { 700, 48, 0x08, 0x10 } };
			const Ring REACTOR_RINGS[] = { { 230, 44 }, { 254, 44 }, { 278, 44 }, { 302, 44 }, { 540, 44 }, { 564, 44 }, { 588, 44 }, { 612, 44 }, { 900, 44 }, { 924, 44 }, { 948, 44 }, { 972, 44 } };

			const uint8_t CORE[] =
			{
				____, ____, ____, 0xa0, ____, ____, ____, 0xa0, ____, ____, ____,
				____, ____, ____, 0xa0, ____, ____, ____, 0xa0, ____, ____, ____,
				____, 0x06, 0xd2, 0xd4, 0xd2, 0xd2, 0xd2, 0xd4, 0xd2, 0x07, ____,
				____, 0x09, 0xd0, 0xdc, 0xd7, 0xd0, 0xd7, 0xdc, 0xd0, 0x08, ____,
				0x03, 0x0f, 0xd0, 0xd5, 0x0a, 0x02, 0x0b, 0xd5, 0xd0, 0x0e, 0x03,
				 AIR,  AIR, 0xd0, 0xdc, 0x0e, 0x03, 0x0f, 0xdc, 0xd0,  AIR,  AIR,
				0x02, 0x02, 0xce, 0xbb, 0x02, 0x02, 0x02, 0xbb, 0xce, 0x02, 0x02,
			};
			const Object CORE_OBJECTS[] = { { 300, 56, 0x07, 0x00 }, { 704, 20, 0xa4, 0x20 }, { 596, -208, 0x01, 0x03 }, { 720, -208, 0x01, 0x06 } };
			const Ring CORE_RINGS[] = { { 560, 44 }, { 584, 44 }, { 620, -212 }, { 644, -212 }, { 668, -212 }, { 692, -212 }, { 1000, 44 }, { 1024, 44 }, { 1048, 44 }, { 1072, 44 }, { 1096, 44 }, { 1120, 44 }, { 1144, 44 }, { 1168, 44 } };

			const uint8_t BIGSTAIRS[] =
			{
				____, 0x06, 0xd2, 0xd2, 0xd2, 0x07, ____,
				____, 0x09, 0xd0, 0xd0, 0xd0, 0x0e, 0x03,
				____, 0x09, 0xd0, 0xd0, 0xd7,  AIR,  AIR,
				0x03, 0x0f, 0xd0, 0xd7,  AIR, 0x35, 0x02,
				 AIR,  AIR, 0x35, 0x36, 0x37, ____, ____,
				0x36, 0x37, ____, ____, ____, ____, ____,
			};
			const Ring BIGSTAIRS_RINGS[] = { { 200, -20 }, { 224, -20 }, { 390, -84 }, { 414, -84 }, { 438, -84 }, { 740, -212 }, { 764, -212 }, { 788, -212 }, { 812, -212 }, { 836, -212 } };

			const uint8_t MACHINES[] =
			{
				____, 0x06, 0xd2, 0xd2, 0xd2, 0x07, ____,
				0x03, 0x0f, 0xd0, 0xd0, 0xd0, 0x0e, 0x03,
				 AIR,  AIR, 0xd0, 0xd0, 0xd0,  AIR,  AIR,
				0x36, 0x37, 0x04, 0x04, 0x04, 0x30, 0x31,
			};
			const Object MACHINES_OBJECTS[] = { { 460, -16, 0x08, 0x10 } };
			const Ring MACHINES_RINGS[] = { { 280, -20 }, { 304, -20 }, { 328, -20 }, { 352, -20 }, { 376, -20 }, { 540, -20 }, { 564, -20 }, { 588, -20 }, { 612, -20 } };

			const uint8_t TURBINES[] =
			{
				____, 0x05, 0x05, 0x3e, ____, ____, ____, ____, ____, ____, ____, ____, ____,
				____, 0x79, 0xda, 0x73, 0x74, 0x75, ____, ____, ____, ____, ____, ____, ____,
				0x03, 0x79, 0xda, 0x7a, 0x7a, 0x73, 0x75, ____, ____, ____, ____, ____, ____,
				 AIR, 0x79, 0xda, 0x7a, 0x7a, 0x7a, 0x73, 0x75, ____, ____, ____, 0x06, 0x03,
				0x0b, 0x79, 0xda, 0x7a, 0x7a, 0x7a, 0x7a, 0x73, 0x76, 0x05, ____, 0x0f,  AIR,
				0x09, 0x79, 0xda, 0x7a, 0x7a, 0x7a, 0x7a, 0x7a, 0x7a, 0x72, 0x1e, 0x2d, 0x35,
				____, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x2a, ____, ____, ____,
			};
			const Object TURBINES_OBJECTS[] = { { 620, 212, 0xa4, 0x20 }, { 900, 240, 0x08, 0x10 } };
			const Ring TURBINES_RINGS[] = { { 170, -101 }, { 170, -45 }, { 170, 11 }, { 170, 67 }, { 170, 123 }, { 440, 236 }, { 464, 236 }, { 488, 236 }, { 512, 236 }, { 536, 236 }, { 700, 236 }, { 724, 236 }, { 748, 236 }, { 772, 236 }, { 796, 236 }, { 1180, 228 }, { 1204, 222 }, { 1228, 216 }, { 1252, 210 }, { 1276, 204 }, { 1300, 204 } };

			const uint8_t GALLERIES[] =
			{
				____, 0x06, 0x03, 0x05, 0x05, 0x03, 0x4d, 0x4e, 0x4f, 0x07, ____,
				____, 0x09,  AIR, 0xd0, 0xd0,  AIR,  AIR,  AIR,  AIR, 0x08, ____,
				____, 0x09,  AIR, 0xd7, 0xd7,  AIR,  AIR,  AIR,  AIR, 0x08, ____,
				0x03, 0x0f,  AIR, 0x0a, 0x1c, 0x2d, 0x2d, 0x23, 0x0b, 0x0e, 0x03,
				 AIR,  AIR,  AIR, 0x0e, 0x03, 0x03, 0x03, 0x03, 0x0f,  AIR,  AIR,
				0x02, 0x02, 0x02, 0xb1, 0xb3, 0xb3, 0xb3, 0xb2, 0x02, 0x02, 0x02,
			};
			const Object GALLERIES_OBJECTS[] = { { 330, 56, 0x07, 0x00 }, { 640, -204, 0xa4, 0x20 }, { 800, -176, 0x01, 0x03 }, { 640, 48, 0x08, 0x10 }, { 1130, 20, 0xa4, 0x20 } };
			const Ring GALLERIES_RINGS[] = { { 440, 44 }, { 460, 44 }, { 464, -212 }, { 488, -212 }, { 512, -212 }, { 532, 44 }, { 780, 44 }, { 804, 44 }, { 828, 44 }, { 852, 44 }, { 876, 44 }, { 900, -182 }, { 924, -188 }, { 948, -194 }, { 972, -200 }, { 996, -206 }, { 1230, 44 }, { 1254, 44 }, { 1278, 44 } };

			const uint8_t BELTS[] =
			{
				____, 0x06, 0xd2, 0xd2, 0x07, ____, ____, ____,
				0x03, 0x0f, 0xd0, 0xd7, 0x0e, 0x4d, 0x4e, 0x4f,
				 AIR,  AIR, 0xd7,  AIR,  AIR,  AIR,  AIR,  AIR,
				0x02, 0xb1, 0xb3, 0xb3, 0xb2, 0x02, 0x02, 0x02,
			};
			const Object BELTS_OBJECTS[] = { { 700, 20, 0xa4, 0x20 } };
			const Ring BELTS_RINGS[] = { { 200, 44 }, { 224, 44 }, { 248, 44 }, { 272, 44 }, { 860, 44 }, { 884, 44 }, { 908, 44 }, { 932, 44 } };

			const uint8_t CHAINS[] =
			{
				0x03, 0x05, 0x03, 0x05, 0x03, 0x05,
				 AIR,  AIR,  AIR,  AIR,  AIR,  AIR,
				0x02, 0xb1, 0xb2, 0x02, 0xb1, 0xb2,
			};
			const Object CHAINS_OBJECTS[] = { { 192, -20, 0xa5, 0x00 }, { 576, 48, 0x08, 0x10 } };
			const Ring CHAINS_RINGS[] = { { 300, 44 }, { 324, 44 }, { 348, 44 }, { 372, 44 }, { 396, 44 }, { 640, 44 }, { 664, 44 }, { 688, 44 }, { 712, 44 } };

			const uint8_t LIGHTS[] =
			{
				0x03, 0xaa, 0x54, 0xa4, 0x05, 0x03,
				 AIR,  AIR, 0x56,  AIR,  AIR,  AIR,
				0x36, 0x57, 0x51, 0x57, 0x31, 0x02,
			};
			const Object LIGHTS_OBJECTS[] = { { 448, 16, 0x08, 0x00 } };
			const Ring LIGHTS_RINGS[] = { { 160, 12 }, { 184, 12 }, { 208, 12 }, { 232, 12 }, { 500, 12 }, { 524, 12 }, { 548, 12 } };

			const uint8_t SHAFTDOWN[] =
			{
				0x03, 0x53, 0x54, 0x55, ____, ____,
				 AIR,  AIR, 0x56, 0x08, ____, ____,
				0x0b,  AIR, 0x56, 0x08, ____, ____,
				0x09,  AIR, 0x56, 0x08, ____, ____,
				0x09,  AIR, 0x56, 0x14, 0x05, 0x03,
				0x09,  AIR, 0x56,  AIR,  AIR,  AIR,
				0x50, 0x57, 0x51, 0x52, 0x30, 0x31,
			};
			const Ring SHAFTDOWN_RINGS[] = { { 150, -101 }, { 150, -45 }, { 150, 11 }, { 150, 67 }, { 150, 123 }, { 150, 179 }, { 180, 524 }, { 204, 524 }, { 228, 524 }, { 252, 524 }, { 276, 524 }, { 600, 524 }, { 624, 524 }, { 648, 524 }, { 672, 524 } };

			const uint8_t SHAFTUP[] =
			{
				____, 0x53, 0x54, 0x55, 0x03, 0x03,
				____, 0x09, 0x56,  AIR,  AIR,  AIR,
				____, 0x09, 0x56, 0x0a, 0x02, 0x02,
				0x03, 0x0f, 0x56, 0x08, ____, ____,
				 AIR,  AIR, 0x56, 0x08, ____, ____,
				0x02, 0x36, 0x51, 0x52, ____, ____,
			};
			const Object SHAFTUP_OBJECTS[] = { { 430, 24, 0x07, 0x00 } };
			const Ring SHAFTUP_RINGS[] = { { 410, -517 }, { 410, -461 }, { 410, -405 }, { 410, -349 }, { 410, -293 }, { 410, -237 }, { 410, -181 }, { 580, -340 }, { 604, -340 }, { 628, -340 }, { 652, -340 }, { 676, -340 } };

			const uint8_t PIT[] =
			{
				____, 0x06, 0x05, 0x03, 0x4d, 0x4e, 0x4f, 0x03, 0x05, 0x07, ____,
				____, 0x09, 0xd7,  AIR,  AIR,  AIR,  AIR,  AIR, 0xd7, 0x08, ____,
				____, 0x09,  AIR,  AIR, 0x34, 0x33,  AIR, 0x34, 0x33, 0x08, ____,
				0x03, 0x0f,  AIR,  AIR, 0x14, 0x15,  AIR, 0x14, 0x15, 0x0e, 0x03,
				 AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,
				0x0b, 0x0a, 0x0b, 0x0a, 0x02, 0x02, 0x0b, 0x0a, 0x02, 0x0b, 0x0a,
				0x09, 0x0e, 0x0f, 0x0e, 0x03, 0x03, 0x0f, 0x0e, 0x03, 0x0f, 0x08,
				0x09,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR,  AIR, 0x08,
				____, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, ____,
			};
			const Object PIT_OBJECTS[] = { { 128, 376, 0x07, 0x00 }, { 384, 376, 0x07, 0x00 }, { 896, 376, 0x07, 0x00 }, { 1326, 376, 0x07, 0x00 }, { 640, -304, 0x01, 0x03 }, { 700, 48, 0x08, 0x00 }, { 1024, -304, 0x01, 0x05 } };
			const Ring PIT_RINGS[] = { { 128, -101 }, { 128, -45 }, { 384, -101 }, { 384, -45 }, { 500, 44 }, { 524, 44 }, { 548, 44 }, { 572, 44 }, { 896, -101 }, { 896, -45 }, { 1050, 44 }, { 1074, 44 }, { 1098, 44 }, { 1122, 44 }, { 1316, -101 }, { 1316, -45 } };

			const uint8_t STAIRSUP[] =
			{
				____, 0x06, 0x03, 0x03,
				0x03, 0x0f,  AIR,  AIR,
				 AIR,  AIR, 0x35, 0x02,
				0x36, 0x37, ____, ____,
			};
			const Ring STAIRSUP_RINGS[] = { { 340, -84 }, { 364, -84 }, { 388, -84 }, { 412, -84 } };

			const uint8_t STAIRSDOWN[] =
			{
				0x03, 0x07, ____, ____,
				 AIR, 0x0e, 0x03, 0x03,
				0x32,  AIR,  AIR,  AIR,
				____, 0x30, 0x31, 0x02,
			};
			const Ring STAIRSDOWN_RINGS[] = { { 60, 44 }, { 84, 76 }, { 108, 76 }, { 380, 172 }, { 404, 172 }, { 428, 172 }, { 452, 172 }, { 476, 172 } };

			const uint8_t SLIDE[] =
			{
				0x03, 0x03, 0x03, 0x07, ____, ____, ____, ____,
				 AIR,  AIR,  AIR, 0x0e, 0x03, 0x03, 0x03, 0x07,
				0x1c, 0x1d,  AIR,  AIR,  AIR,  AIR,  AIR, 0x0e,
				____, ____, 0x1a, 0x1b, 0x1c, 0x1d,  AIR,  AIR,
				____, ____, ____, ____, ____, ____, 0x1a, 0x1b,
			};
			const Ring SLIDE_RINGS[] = { { 120, 74 }, { 144, 80 }, { 168, 86 }, { 192, 92 }, { 380, 139 }, { 404, 145 }, { 428, 151 }, { 452, 157 }, { 640, 204 }, { 664, 210 }, { 688, 216 }, { 712, 222 }, { 860, 259 }, { 884, 265 }, { 908, 271 }, { 932, 277 } };

			const uint8_t TUNNELS[] =
			{
				0x03, 0x07, ____, ____, ____, ____, ____, 0x06, 0x03,
				 AIR, 0x08, ____, 0x1f, 0x1f, ____, ____, 0x0f,  AIR,
				0x32, 0x2d, 0x1e, 0x27, 0x27, 0x1e, 0x1e, 0x2d, 0x35,
			};
			const Object TUNNELS_OBJECTS[] = { { 448, 52, 0xa4, 0x20 } };
			const Ring TUNNELS_RINGS[] = { { 270, 76 }, { 294, 76 }, { 318, 76 }, { 342, 76 }, { 660, 76 }, { 684, 76 }, { 708, 76 }, { 732, 76 }, { 756, 76 }, { 780, 76 }, { 804, 76 }, { 828, 76 } };

			const uint8_t TUNNELUP[] =
			{
				____, ____, ____, ____, ____, ____, 0x06, 0x03,
				0x03, 0x07, ____, 0xd2, ____, ____, 0x0f,  AIR,
				 AIR, 0x08, ____, 0xd0, 0x1e, 0x1e, 0x2d, 0x35,
				0x32, 0x2d, 0x1e, 0x27, ____, ____, ____, ____,
			};
			const Object TUNNELUP_OBJECTS[] = { { 494, 88, 0x07, 0x02 } };
			const Ring TUNNELUP_RINGS[] = { { 270, 76 }, { 294, 76 }, { 318, 76 }, { 342, 76 }, { 366, 76 }, { 540, -52 }, { 564, -52 }, { 588, -52 }, { 612, -52 }, { 636, -52 }, { 660, -52 }, { 684, -52 }, { 708, -52 }, { 810, -52 }, { 834, -52 }, { 858, -52 }, { 882, -52 } };

			const uint8_t TUNNELDOWN[] =
			{
				0x03, 0x07, ____, ____, ____, ____, ____, ____,
				 AIR, 0x08, ____, ____, ____, ____, 0x06, 0x03,
				0x32, 0x2d, 0x1e, 0x1e, 0x1f, ____, 0x0f,  AIR,
				____, ____, ____, ____, 0x27, 0x1e, 0x2d, 0x35,
			};
			const Ring TUNNELDOWN_RINGS[] = { { 270, 76 }, { 294, 76 }, { 318, 76 }, { 342, 76 }, { 366, 76 }, { 390, 76 }, { 414, 76 }, { 438, 76 }, { 650, 204 }, { 674, 204 }, { 698, 204 }, { 722, 204 }, { 746, 204 } };

			struct Room
			{
				const uint8_t* mPieces;
				int mColumns, mRows;
				int mTop;				// The first of its rows
				int mDown;				// How many rows lower it goes on after it
				int mSlow;				// Takes as long as that many columns more
				const Object* mObjects;
				int mNumObjects;
				const Ring* mRings;
				int mNumRings;
			};
			enum RoomIndex { ROOM_START, ROOM_END, ROOM_REACTOR, ROOM_CORE, ROOM_BIGSTAIRS, ROOM_MACHINES, ROOM_TURBINES, ROOM_GALLERIES, ROOM_BELTS, ROOM_CHAINS, ROOM_LIGHTS, ROOM_SHAFTDOWN, ROOM_SHAFTUP, ROOM_PIT, ROOM_STAIRSUP, ROOM_STAIRSDOWN, ROOM_SLIDE, ROOM_TUNNELS, ROOM_TUNNELUP, ROOM_TUNNELDOWN };
			const Room ROOMS[NUM_ROOMS] =
			{
				{ START, 7, 3, -2, 0, 0, nullptr, 0, START_RINGS, 5 },
				{ END, 12, 4, -3, 0, 0, nullptr, 0, END_RINGS, 14 },
				{ REACTOR, 9, 7, -6, 0, 0, REACTOR_OBJECTS, 2, REACTOR_RINGS, 12 },
				{ CORE, 11, 7, -6, 0, 1, CORE_OBJECTS, 4, CORE_RINGS, 14 },
				{ BIGSTAIRS, 7, 6, -5, -2, 1, nullptr, 0, BIGSTAIRS_RINGS, 10 },
				{ MACHINES, 7, 4, -3, 0, 0, MACHINES_OBJECTS, 1, MACHINES_RINGS, 9 },
				{ TURBINES, 13, 7, -4, 1, 0, TURBINES_OBJECTS, 2, TURBINES_RINGS, 21 },
				{ GALLERIES, 11, 6, -5, 0, 0, GALLERIES_OBJECTS, 5, GALLERIES_RINGS, 19 },
				{ BELTS, 8, 4, -3, 0, 0, BELTS_OBJECTS, 1, BELTS_RINGS, 8 },
				{ CHAINS, 6, 3, -2, 0, 0, CHAINS_OBJECTS, 2, CHAINS_RINGS, 9 },
				{ LIGHTS, 6, 3, -2, 0, 0, LIGHTS_OBJECTS, 1, LIGHTS_RINGS, 7 },
				{ SHAFTDOWN, 6, 7, -2, 4, 2, nullptr, 0, SHAFTDOWN_RINGS, 15 },
				{ SHAFTUP, 6, 6, -5, -3, 3, SHAFTUP_OBJECTS, 1, SHAFTUP_RINGS, 12 },
				{ PIT, 11, 9, -5, 0, 2, PIT_OBJECTS, 7, PIT_RINGS, 16 },
				{ STAIRSUP, 4, 4, -3, -1, 0, nullptr, 0, STAIRSUP_RINGS, 4 },
				{ STAIRSDOWN, 4, 4, -2, 1, 0, nullptr, 0, STAIRSDOWN_RINGS, 8 },
				{ SLIDE, 8, 5, -2, 2, 0, nullptr, 0, SLIDE_RINGS, 16 },
				{ TUNNELS, 9, 3, -2, 0, 0, TUNNELS_OBJECTS, 1, TUNNELS_RINGS, 12 },
				{ TUNNELUP, 8, 4, -3, -1, 1, TUNNELUP_OBJECTS, 1, TUNNELUP_RINGS, 17 },
				{ TUNNELDOWN, 8, 4, -2, 1, 0, nullptr, 0, TUNNELDOWN_RINGS, 13 },
			};

			struct Theme
			{
				const char* mName;
				std::vector<int> mRooms;		// All of these are in it
				std::vector<int> mMore;			// ... and some of these
			};
			const std::vector<Theme>& getThemes()
			{
				static const std::vector<Theme> THEMES =
				{
					{ "REACTOR CORE",	{ ROOM_REACTOR, ROOM_CORE, ROOM_MACHINES, ROOM_BIGSTAIRS },					{ ROOM_SHAFTDOWN, ROOM_LIGHTS, ROOM_BELTS, ROOM_REACTOR, ROOM_STAIRSDOWN, ROOM_CHAINS, ROOM_GALLERIES, ROOM_SLIDE } },
					{ "TURBINE DECK",	{ ROOM_TURBINES, ROOM_GALLERIES, ROOM_TURBINES, ROOM_STAIRSUP },			{ ROOM_BELTS, ROOM_CHAINS, ROOM_TUNNELS, ROOM_MACHINES, ROOM_LIGHTS, ROOM_STAIRSUP, ROOM_SHAFTUP } },
					{ "LIFT SHAFTS",	{ ROOM_SHAFTDOWN, ROOM_SHAFTUP, ROOM_SHAFTDOWN, ROOM_LIGHTS, ROOM_LIGHTS },	{ ROOM_PIT, ROOM_CHAINS, ROOM_BIGSTAIRS, ROOM_BELTS, ROOM_GALLERIES, ROOM_STAIRSUP, ROOM_SHAFTUP } },
					{ "TUNNELS",		{ ROOM_TUNNELS, ROOM_TUNNELDOWN, ROOM_TUNNELUP, ROOM_SLIDE },				{ ROOM_REACTOR, ROOM_BELTS, ROOM_TUNNELS, ROOM_CHAINS, ROOM_MACHINES, ROOM_STAIRSUP, ROOM_GALLERIES, ROOM_SHAFTUP } },
					{ "HANGAR",			{ ROOM_PIT, ROOM_GALLERIES, ROOM_SLIDE, ROOM_STAIRSUP },					{ ROOM_CORE, ROOM_MACHINES, ROOM_TURBINES, ROOM_BIGSTAIRS, ROOM_LIGHTS, ROOM_STAIRSUP, ROOM_BELTS, ROOM_SHAFTDOWN } },
				};
				return THEMES;
			}

			const int START_ROW = 19;			// Where the game puts the character in Death Egg 1
			const int HIGHEST_ROW = 8;
			const int LOWEST_ROW = 25;
			const int LENGTH = 122;				// Of all rooms between the first and the last one, in columns
			const int LONGEST = 128;
			const int GATE_COLUMN = 5;			// In the last room
			const int LAST_STRETCH = 1856;		// Pixels

			struct Random
			{
				uint32_t mState;
				inline explicit Random(uint32_t seed) : mState(seed * 2654435761u + 0x9e3779b9u) {}
				inline int get(int range)
				{
					mState ^= mState << 13;
					mState ^= mState >> 17;
					mState ^= mState << 5;
					return (int)((mState >> 8) % (uint32_t)range);
				}
				template<typename T> void shuffle(std::vector<T>& list)
				{
					for (int k = (int)list.size() - 1; k > 0; --k)
						std::swap(list[(size_t)k], list[(size_t)get(k + 1)]);
				}
			};

			inline int getLength(int room)  { return ROOMS[room].mColumns + ROOMS[room].mSlow; }

			inline int getHeadSize()  { return 8 + NUM_ROWS * 4 + BACKGROUND_ROWS * BACKGROUND_COLUMNS; }

			bool canBeInThisOrder(const std::vector<int>& rooms)
			{
				int row = START_ROW;
				int columns = ROOMS[ROOM_START].mColumns + ROOMS[ROOM_END].mColumns;
				int top = row + ROOMS[ROOM_START].mTop;
				int bottom = row;
				const auto extend = [&](const Room& room)
				{
					top = std::min(top, row + room.mTop);
					bottom = std::max(bottom, row + room.mTop + room.mRows - 1);
				};
				for (size_t k = 0; k < rooms.size(); ++k)
				{
					const Room& room = ROOMS[rooms[k]];
					extend(room);
					row += room.mDown;
					columns += room.mColumns;
					if (row < HIGHEST_ROW || row > LOWEST_ROW || (k > 0 && rooms[k] == rooms[k - 1]))
						return false;
				}
				extend(ROOMS[ROOM_END]);
				// All rows between those, and one each for everything above and below
				return getHeadSize() + (bottom - top + 3) * columns <= MAX_LAYOUT_SIZE;
			}

			std::vector<int> chooseRooms(const Theme& theme, Random& random)
			{
				for (int tries = 0; tries < 5000; ++tries)
				{
					// Once isn't enough for the whole way: what makes it this theme comes again in the second half
					std::vector<int> rooms = theme.mRooms;
					rooms.insert(rooms.end(), theme.mRooms.begin(), theme.mRooms.end());
					std::vector<int> more = theme.mMore;
					more.insert(more.end(), theme.mMore.begin(), theme.mMore.end());
					random.shuffle(more);
					int length = 0;
					for (const int room : rooms)
						length += getLength(room);
					for (const int room : more)
					{
						if (length >= LENGTH || length + getLength(room) > LONGEST)
							continue;
						rooms.push_back(room);
						length += getLength(room);
					}
					random.shuffle(rooms);
					if (length >= LENGTH && canBeInThisOrder(rooms))
						return rooms;
				}
				return { ROOM_REACTOR, ROOM_BELTS, ROOM_GALLERIES, ROOM_MACHINES, ROOM_CORE, ROOM_LIGHTS, ROOM_CHAINS, ROOM_GALLERIES, ROOM_BELTS, ROOM_REACTOR, ROOM_LIGHTS, ROOM_CORE, ROOM_MACHINES };		// Never happens, see the tests
			}
		}

		int getLayoutSize(const std::vector<uint8_t>& pieces, int columns)
		{
			std::set<std::vector<uint8_t>> rows;
			for (int row = 0; row < NUM_ROWS; ++row)
				rows.emplace(pieces.begin() + row * columns, pieces.begin() + (row + 1) * columns);
			return getHeadSize() + (int)rows.size() * columns;
		}

		Map build(int themeIndex, uint32_t seed)
		{
			const Theme& theme = getThemes()[(size_t)(std::max(themeIndex, 0) % NUM_THEMES)];
			Random random(seed);
			Map map;
			map.mName = theme.mName;
			map.mRooms = chooseRooms(theme, random);
			map.mRooms.insert(map.mRooms.begin(), (int)ROOM_START);
			map.mRooms.push_back((int)ROOM_END);
			for (const int room : map.mRooms)
				map.mColumns += ROOMS[room].mColumns;
			map.mPieces.resize((size_t)(map.mColumns * NUM_ROWS), ____);

			int column = 0;
			int row = START_ROW;
			for (const int index : map.mRooms)
			{
				const Room& room = ROOMS[index];
				for (int y = 0; y < room.mRows; ++y)
				{
					for (int x = 0; x < room.mColumns; ++x)
						map.mPieces[(size_t)((row + room.mTop + y) * map.mColumns + column + x)] = room.mPieces[y * room.mColumns + x];
				}
				for (int k = 0; k < room.mNumObjects; ++k)
				{
					Object object = room.mObjects[k];
					object.mX = (int16_t)(object.mX + column * 128);
					object.mY = (int16_t)(object.mY + row * 128);
					map.mObjects.push_back(object);
				}
				for (int k = 0; k < room.mNumRings; ++k)
					map.mRings.push_back(Ring { (int16_t)(room.mRings[k].mX + column * 128), (int16_t)(room.mRings[k].mY + row * 128) });
				if (index == ROOM_END)
				{
					map.mGateX = (column + GATE_COLUMN) * 128;
					map.mLastStretchX = map.mGateX - LAST_STRETCH;
					map.mMeltdownX = map.mGateX / 2;
					for (int y = 0; y < row + room.mTop; ++y)		// The open sky
					{
						for (int x = 2; x < room.mColumns; ++x)
							map.mPieces[(size_t)(y * map.mColumns + column + x)] = AIR;
					}
				}
				column += room.mColumns;
				row += room.mDown;
			}
			std::stable_sort(map.mObjects.begin(), map.mObjects.end(), [](const Object& a, const Object& b)  { return a.mX < b.mX; });
			std::stable_sort(map.mRings.begin(), map.mRings.end(), [](const Ring& a, const Ring& b)  { return a.mX < b.mX; });

			// The girders, with something else in between now and then
			//  -> Where there are no rooms, it's the same ones in all rows
			static const uint8_t OTHERS[] = { 0x38, 0x39, 0x1e, 0x8f, 0x8e };
			const auto getGirder = [&random]()  { return (random.get(100) < 88) ? (uint8_t)0x01 : OTHERS[random.get((int)sizeof(OTHERS))]; };
			std::vector<uint8_t> outside((size_t)map.mColumns);
			for (uint8_t& piece : outside)
				piece = getGirder();
			for (int y = 0; y < NUM_ROWS; ++y)
			{
				uint8_t* pieces = &map.mPieces[(size_t)(y * map.mColumns)];
				const bool isOutside = std::all_of(pieces, pieces + map.mColumns, [](uint8_t piece)  { return piece == ____ || piece == AIR; }) &&
									   std::all_of(pieces, pieces + map.mColumns - ROOMS[ROOM_END].mColumns, [](uint8_t piece)  { return piece == ____; });
				for (int x = 0; x < map.mColumns; ++x)
				{
					if (pieces[x] == ____)
						pieces[x] = isOutside ? outside[(size_t)x] : getGirder();
				}
			}
			return map;
		}

		int getThemeOfDay(uint32_t date)
		{
			return (int)((date / 10000 * 12 + date / 100 % 100) % NUM_THEMES);
		}
	}
}

#endif
