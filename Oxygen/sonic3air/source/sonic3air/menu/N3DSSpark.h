/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a little spark in red sneakers. It lives on the page that says who made this
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <rmxbase.h>


namespace n3dsspark
{
	static const int WIDTH = 21;
	static const int HEIGHT = 24;
	enum Frame { STANDING = 0, RUNNING_1, RUNNING_2, NUM_FRAMES };

	inline uint32 getPixel(int frame, int x, int y)		// 0xAABBGGRR
	{
		static const char* const PIXELS[NUM_FRAMES][HEIGHT] =
		{
			{
				".........ooo.........",
				".........ooo.........",
				".........ooo.........",
				"....oo...ooo...oo....",
				"....oooo.llo.oooo....",
				".....oollloooooo.....",
				".....ollwwoowwoo.....",
				"......llwkoowko......",
				".oooollowkoowkoooooo.",
				".ooooloowkoowkoooooo.",
				".ooooooowwoowwodoooo.",
				"......oooooookd......",
				".....oooookkkddo.....",
				".....oooooooddoo.....",
				"....oooo.ood.oooo....",
				"....oo..gooog..oo....",
				"........g...g........",
				"........g...g........",
				"........g...g........",
				"........g...g........",
				".......rrr.rrr.......",
				".......rrwrrrwrr.....",
				".......wwwwwwwww.....",
				"....................."
			},
			{
				".........ooo.........",
				".........ooo.........",
				".........ooo.........",
				"....oo...ooo...oo....",
				"....oooo.llo.oooo....",
				".....oollloooooo.....",
				".....ollwwoowwoo.....",
				"......llwkoowko......",
				".oooollowkoowkoooooo.",
				".ooooloowkoowkoooooo.",
				".ooooooowwoowwodoooo.",
				"......oooooookd......",
				".....oooookkkddo.....",
				".....oooooooddoo.....",
				"....oooo.ood.oooo....",
				"....oog..ooo.g.oo....",
				"......g......g.......",
				"......g......g.......",
				"......g.....rrr......",
				".....rrr....rrwrr....",
				".....rrwrr..wwwww....",
				".....wwwww...........",
				".....................",
				"....................."
			},
			{
				".........ooo.........",
				".........ooo.........",
				".........ooo.........",
				"....oo...ooo...oo....",
				"....oooo.llo.oooo....",
				".....oollloooooo.....",
				".....ollwwoowwoo.....",
				"......llwkoowko......",
				".oooollowkoowkoooooo.",
				".ooooloowkoowkoooooo.",
				".ooooooowwoowwodoooo.",
				"......oooooookd......",
				".....oooookkkddo.....",
				".....oooooooddoo.....",
				"....oooo.ood.oooo....",
				"....oo...ooo...oo....",
				".........g.g.........",
				".........g.g.........",
				"........rrrg.........",
				"........rrrrr........",
				"........wwrrwrr......",
				"..........wwwww......",
				".....................",
				"....................."
			}
		};
		switch (PIXELS[frame][y][x])
		{
			case 'o':	return 0xff4678e8;		// The body, with a light and a dark side
			case 'l':	return 0xff78aaff;
			case 'd':	return 0xff3058c4;
			case 'w':	return 0xffffffff;
			case 'k':	return 0xff281828;
			case 'r':	return 0xff2020e0;
			case 'g':	return 0xff283c96;		// The legs
		}
		return 0;
	}
}
