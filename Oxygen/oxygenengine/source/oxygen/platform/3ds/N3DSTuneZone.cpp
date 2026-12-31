/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's zone made of music (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSTuneZone.h"
#include "oxygen/platform/3ds/N3DSZonePainter.h"

#include <cmath>
#include <cstdlib>


namespace n3ds
{
	namespace tunezone
	{
		using snowzone::Canvas;
		using snowzone::Dice;
		using snowzone::Layer;
		using snowzone::Picture;
		using snowzone::rgb;

		namespace
		{
			// ----- The land -----

			// White, cream, the keys' shade, three greens, light wood, the outline, two woods, gold, red, blue, violet, dark wood
			const uint16_t GARDEN_COLORS[16] = { 0x000, 0xeee, 0xcee, 0xcaa, 0x4ea, 0x4c4, 0x480, 0x6ae, 0x202, 0x46a, 0x248, 0x2ce, 0x44e, 0xea4, 0xe6a, 0x226 };
			const uint16_t DARK_GARDEN_COLORS[16] = { 0x000, 0x6ae, 0x6ae, 0x46c, 0x480, 0x480, 0x240, 0x248, 0x202, 0x226, 0x224, 0x28a, 0x226, 0x422, 0x424, 0x202 };
			// White, pale gold, gold, brass, dark brass, two velvets, the outline, three indigos, almost black, what glows, two steels
			const uint16_t BOX_COLORS[16] = { 0x000, 0xeee, 0xaee, 0x4ce, 0x28c, 0x048, 0x62e, 0x408, 0x202, 0xc66, 0xa44, 0x622, 0x402, 0xce4, 0xcaa, 0x866 };
			const uint16_t DARK_BOX_COLORS[16] = { 0x000, 0xaee, 0x4ce, 0x28c, 0x048, 0x024, 0x408, 0x204, 0x202, 0x844, 0x622, 0x400, 0x200, 0xa44, 0x866, 0x422 };

			const int TEXTURE = 64;

			// Seven white keys in 64 pixels: the first one is a bit wider
			int getKeyStart(int key)  { return (key == 0) ? 0 : (key * 9 + 1); }

			const int CARPET = 6, PLATE = 11;

			// The ground is a glockenspiel: one bar for each note, in the colors of the rainbow
			const int BAR = 14;				// How high they are
			const int ROPE = 7;				// What they lie on
			uint8_t getBarColor(int x, int down)
			{
				static const uint8_t COLORS[7] = { 12, 7, 11, 4, 5, 13, 14 };
				static const uint8_t SHADES[7] = { 15, 9, 9, 5, 6, 14, 10 };
				const int key = getKey(x);
				const int across = (x & 63) - getKeyStart(key);
				const int width = ((key == 6) ? 64 : getKeyStart(key + 1)) - getKeyStart(key);
				if (across == width - 1 || down == 0 || down == BAR - 1)
					return 8;
				const bool isRight = (across == width - 2);
				if (down == 1)
					return (across > 0 && !isRight) ? 1 : COLORS[key];
				if (down == 2)
					return isRight ? COLORS[key] : 2;
				if (down >= BAR - 4)
					return (down == BAR - 2) ? 15 : SHADES[key];
				return (across == 0) ? 2 : isRight ? SHADES[key] : COLORS[key];
			}

			uint8_t getRopeColor(int x, int down)
			{
				const bool isRed = (((x + down * 2) >> 2) & 1) != 0;
				if (down == ROPE - 1)
					return 8;
				if (down == ROPE - 2)
					return isRed ? 15 : 9;
				if (down == 0)
					return isRed ? 7 : 2;
				return isRed ? 12 : (down < 3) ? 2 : 7;
			}

			// Below that, there are big carved blocks of wood, laid like bricks. Organ pipes and chimes are let into every other row of them, violin holes
			// into the rows between. Three pictures of 64x64 pixels: the first two take turns, and the third one is for deep down, where it's dark and quiet
			const char* const BLOCKS_OF_WOOD =
				"8777777777777777777777777777777777777777777777777777777777777a88"
				"7222222222222222222222222222222222222222222222222222222222777af8"
				"7777777777777777777777777777777777777777777777777777777777777af8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"77799998888888888888888888888888888888888888888888888888a999aaf8"
				"77799998ffffffffffffffffffffffffffffffffffffffffffffffff7999aaf8"
				"77799998fffffffffffffffffffff822bbb8ffffffffffffffffffff7999aaf8"
				"77799998ffffffffffffff822bbb89999998822bbb8fffffffffffff7999aaf8"
				"77799998ffffffffffffff9999998a2bb7989999998fffffffffffff7999aaf8"
				"77799998fffffff822bbb8a2bb798a2bb798a2bb798822bbb8ffffff7999aaf8"
				"77799998fffffff9999998a2bb798a2bb798a2bb7989999998ffffff7999aaf8"
				"77799998fffffffa2bb798a2bb798a2bb798a2bb798a2bb798ffffff7999aaf8"
				"77799998822bbb8a2bb798a2bb798a2bb798a2bb798a2bb798822bbb8999aaf8"
				"777999989999998a2bb798a2bb798a2bb798a2bb798a2bb7989999998999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"77799998aaaaa98aaaaa98aaaaa98aaaaa98aaaaa98aaaaa98aaaaa98999aaf8"
				"77799998a888898a888898a888898a888898a888898a888898a888898999aaf8"
				"77799998a22bb98a22bb98a22bb98a22bb98a22bb98a22bb98a22bb98999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"77799998a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798a2bb798999aaf8"
				"7779999889bb78889bb78889bb78889bb78889bb78889bb78889bb788999aaf8"
				"7779999a7777777777777777777777777777777777777777777777777999aaf8"
				"777aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"8fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff88"
				"8888888888888888888888888888888888888888888888888888888888888888"
				"77777777777777777777777777777a8887777777777777777777777777777777"
				"22222222222222222222222222777af872222222222222222222222222222222"
				"77777777777777777777777777777af877777777777777777777777777777777"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8777999aaaaaaaaaaaaaaaaaaaaaaaaaa"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999988899999999999999799aaf8777999a9999999999999988899999999"
				"9999999887889999999999999799aaf8777999a9999999999999887889999999"
				"9999999887887999999999999799aaf8777999a9999999999999887887999999"
				"8899999977887999999999999799aaf8777999a9999999999999887977999998"
				"bb89999998887999999999999799aaf8777999a9999999999999888999999982"
				"bb78999998877999999999999799aaf8777999a9999999999999988799999821"
				"b778999888888899999999999799aaf8777999a99999999999888888899998bb"
				"7798999978877779999999999799aaf8777999a99999999999977887779998bb"
				"7989999988879999999999999799aaf8777999a9999999999999988899999987"
				"8899999988779999999999999799aaf8777999a9999999999999998879999998"
				"9999999988799999999999999799aaf8777999a9999999999999998879999999"
				"9999999988798899999999999799aaf8777999a9999999999988998879999999"
				"9999999998898879999999999799aaf8777999a9999999999988788779999999"
				"9999999999888779999999999799aaf8777999a9999999999998887799999999"
				"9999999999977799999999999799aaf8777999a9999999999999777999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8777999aaaaaaaaaaaaaaaaaaaaaaaaaa"
				"7777777777777777777777777799aaf877799977777777777777777777777777"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8777aaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"ffffffffffffffffffffffffffffff888fffffffffffffffffffffffffffffff"
				"8888888888888888888888888888888888888888888888888888888888888888"
				"8777777777777777777777777777777777777777777777777777777777777a88"
				"7222222222222222222222222222222222222222222222222222222222777af8"
				"7777777777777777777777777777777777777777777777777777777777777af8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"77799998888888888888888888888888888888888888888888888888a999aaf8"
				"77799998ffffff8ffffff8ffffff8ffffff8ffffff8ffffff8ffffff8999aaf8"
				"777999981177778112222811222281122228114444811222281133338999aaf8"
				"7779999877cccf8227779822bbb982244458445556822ddde833eeea8999aaf8"
				"7779999877cccf8227779822bbb982244458445556822ddde833eeea8999aaf8"
				"7779999822bbbb822bbbb822bbbb822bbbb822bbbb822bbbb822bbbb8999aaf8"
				"777999989999998999999899999989999998999999899999989999998999aaf8"
				"7779999877cccf8227779822bbb982244458445556822ddde833eeea8999aaf8"
				"7779999877cccf8227779822bbb982244458445556822ddde8aaaaaa8999aaf8"
				"7779999877cccf8227779822bbb982244458445556822ddde88888888999aaf8"
				"7779999877cccf8227779822bbb9822444584455568eeeeee8ffffff7999aaf8"
				"7779999877cccf8227779822bbb98224445844555688888888ffffff7999aaf8"
				"7779999877cccf8227779822bbb9822444586666668fffffffffffff7999aaf8"
				"7779999877cccf8227779822bbb9822444588888888fffffffffffff7999aaf8"
				"7779999877cccf8227779822bbb985555558ffffffffffffffffffff7999aaf8"
				"7779999877cccf8227779822bbb988888888ffffffffffffffffffff7999aaf8"
				"7779999877cccf822777989999998fffffffffffffffffffffffffff7999aaf8"
				"7779999877cccf822777988888888fffffffffffffffffffffffffff7999aaf8"
				"7779999877cccf89999998ffffffffffffffffffffffffffffffffff7999aaf8"
				"77799998ffffff88888888ffffffffffffffffffffffffffffffffff7999aaf8"
				"777999988888888fffffffffffffffffffffffffffffffffffffffff7999aaf8"
				"7779999a7777777777777777777777777777777777777777777777777999aaf8"
				"777aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"8fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff88"
				"8888888888888888888888888888888888888888888888888888888888888888"
				"77777777777777777777777777777a8887777777777777777777777777777777"
				"22222222222222222222222222777af872222222222222222222222222222222"
				"77777777777777777777777777777af877777777777777777777777777777777"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8777999aaaaaaaaaaaaaaaaaaaaaaaaaa"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999988899999999999999799aaf8777999a9999999999999988899999999"
				"9999999887889999999999999799aaf8777999a9999999999999887889999999"
				"9999999887887999999999999799aaf8777999a9999999999999887887999999"
				"8899999977887999999999999799aaf8777999a9999999999999887977999998"
				"bb89999998887999999999999799aaf8777999a9999999999999888999999982"
				"bb78999998877999999999999799aaf8777999a9999999999999988799999821"
				"b778999888888899999999999799aaf8777999a99999999999888888899998bb"
				"7798999978877779999999999799aaf8777999a99999999999977887779998bb"
				"7989999988879999999999999799aaf8777999a9999999999999988899999987"
				"8899999988779999999999999799aaf8777999a9999999999999998879999998"
				"9999999988799999999999999799aaf8777999a9999999999999998879999999"
				"9999999988798899999999999799aaf8777999a9999999999988998879999999"
				"9999999998898879999999999799aaf8777999a9999999999988788779999999"
				"9999999999888779999999999799aaf8777999a9999999999998887799999999"
				"9999999999977799999999999799aaf8777999a9999999999999777999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8777999aaaaaaaaaaaaaaaaaaaaaaaaaa"
				"7777777777777777777777777799aaf877799977777777777777777777777777"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8777aaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"ffffffffffffffffffffffffffffff888fffffffffffffffffffffffffffffff"
				"8888888888888888888888888888888888888888888888888888888888888888"
				"8777777777777777777777777777777777777777777777777777777777777a88"
				"7222222222222222222222222222222222222222222222222222222222777af8"
				"7777777777777777777777777777777777777777777777777777777777777af8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"777999aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999aaaaaaaaaaaaaaaaaaaaaaaaaaaa99999999999799aaf8"
				"777999a99999999999777777777777777777777777777799999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999a99999999999999999999999999999999999999999999999999799aaf8"
				"777999aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8"
				"777999777777777777777777777777777777777777777777777777777799aaf8"
				"777999999999999999999999999999999999999999999999999999999999aaf8"
				"777aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8"
				"8fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff88"
				"8888888888888888888888888888888888888888888888888888888888888888"
				"77777777777777777777777777777a8887777777777777777777777777777777"
				"22222222222222222222222222777af872222222222222222222222222222222"
				"77777777777777777777777777777af877777777777777777777777777777777"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8777999aaaaaaaaaaaaaaaaaaaaaaaaaa"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"aaaaaaaaaaaaaa99999999999799aaf8777999a99999999999aaaaaaaaaaaaaa"
				"7777777777777799999999999799aaf8777999a9999999999977777777777777"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"9999999999999999999999999799aaf8777999a9999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaa99aaf8777999aaaaaaaaaaaaaaaaaaaaaaaaaa"
				"7777777777777777777777777799aaf877799977777777777777777777777777"
				"9999999999999999999999999999aaf877799999999999999999999999999999"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8777aaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf8aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
				"ffffffffffffffffffffffffffffff888fffffffffffffffffffffffffffffff"
				"8888888888888888888888888888888888888888888888888888888888888888";

			std::vector<uint8_t> paintFrames()
			{
				std::vector<uint8_t> textures((size_t)(TEXTURE * TEXTURE * 3));
				for (size_t k = 0; k < textures.size(); ++k)
					textures[k] = (uint8_t)((BLOCKS_OF_WOOD[k] <= '9') ? (BLOCKS_OF_WOOD[k] - '0') : (BLOCKS_OF_WOOD[k] - 'a' + 10));
				return textures;
			}

			// The drum of a music box: each of its pins plucks one of the teeth
			std::vector<uint8_t> paintDrum()
			{
				std::vector<uint8_t> texture((size_t)(TEXTURE * TEXTURE), 11);
				const auto at = [&](int x, int y) -> uint8_t&  { return texture[(size_t)((y & 63) * TEXTURE + (x & 63))]; };
				for (int y = 0; y < TEXTURE; ++y)
				{
					for (int x = 0; x < TEXTURE; ++x)
					{
						const int down = y % 32;
						at(x, y) = (down == 0) ? 9 : (down == 1) ? 10 : (down == 30) ? 12 : (down == 31) ? 8 : ((x & 7) == 0) ? 12 : (down < 7 && ((x + y) & 1) == 0) ? 10 : 11;
					}
				}
				static const int8_t PINS[][2] = { { 4, 6 }, { 12, 14 }, { 20, 9 }, { 28, 20 }, { 36, 6 }, { 44, 15 }, { 52, 22 }, { 60, 11 }, { 12, 24 }, { 36, 25 },
												 { 4, 45 }, { 12, 38 }, { 20, 53 }, { 28, 41 }, { 36, 48 }, { 44, 38 }, { 44, 56 }, { 52, 46 }, { 60, 39 }, { 60, 55 }, { 20, 41 } };
				for (const auto& pin : PINS)
				{
					for (int y = -1; y <= 2; ++y)
					{
						for (int x = -1; x <= 2; ++x)
						{
							const bool isEdge = (x == 2 || y == 2);
							if (isEdge && (x == -1 || y == -1))
								continue;
							at(pin[0] + x, pin[1] + y) = isEdge ? 8 : (x + y == -2) ? 2 : (x + y <= 0) ? 3 : 4;
						}
					}
				}
				return texture;
			}
		}

		int getKey(int x)
		{
			const int position = x & 63;
			return (position < 10) ? 0 : ((position - 1) / 9);
		}

		const uint16_t* getColors(bool isBox, bool isDark)  { return isDark ? (isBox ? DARK_BOX_COLORS : DARK_GARDEN_COLORS) : (isBox ? BOX_COLORS : GARDEN_COLORS); }
		std::vector<uint8_t> paintTexture(bool isBox)  { return isBox ? paintDrum() : paintFrames(); }

		uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isBox, uint8_t wood, int simple, const std::vector<uint8_t>& texture)
		{
			if (isBox)
			{
				if (fromTop < CARPET)
				{
					if (fromTop == CARPET - 1)
						return ((x & 3) == 0) ? 4 : 3;			// Fringes
					return (fromTop == 0) ? 6 : (fromTop == 1 && (x & 7) == 3) ? 3 : (fromTop <= 2) ? 6 : 7;
				}
				const int down = fromTop - CARPET;
				if (down < PLATE)
				{
					const int across = x & 15;
					if (down == 0 || down == PLATE - 1)
						return 8;
					if (down == 1)
						return 2;
					if (down == PLATE - 2)
						return 5;
					// Rivets
					const int side = across - 8, height = down - 5;
					if (side * side + height * height <= 5)
						return (side + height <= -2) ? 1 : (side + height >= 2) ? 5 : 2;
					if (side * side + height * height <= 9 && side + height > 0)
						return 5;
					return (across == 0) ? 5 : (across == 1) ? 2 : (down < 5) ? 3 : 4;
				}
				if (fromBottom == 0 || fromSide == 0)
					return 8;
				if (fromBottom <= 3)
					return (fromBottom == 3) ? 2 : (fromBottom == 2) ? 4 : 5;
				if (fromSide <= 2)
					return isLeftSide ? ((fromSide == 1) ? 3 : 4) : 5;
				if (down == PLATE)
					return 12;
				if (down <= PLATE + 3 && ((x + y) & 1))
					return 12;
				return texture[(size_t)((y & (TEXTURE - 1)) * TEXTURE + (x & (TEXTURE - 1)))];
			}

			if (fromSide == 0 || fromBottom == 0)
				return 8;
			if (fromTop < BAR)
				return getBarColor(x, fromTop);
			const int down = fromTop - BAR;
			if (down < ROPE)
				return getRopeColor(x, down);
			if (fromBottom <= 4)
				return (fromBottom == 4) ? 8 : (fromBottom == 3) ? 11 : (fromBottom == 2) ? 9 : 10;
			if (fromSide <= 6)
			{
				// A golden frame at the end of the land
				static const uint8_t FRAME[2][7] = { { 8, 10, 9, 11, 11, 7, 8 }, { 8, 9, 7, 11, 11, 9, 8 } };
				return FRAME[isLeftSide][fromSide];
			}
			if (down < ROPE + 2)
				return 8;
			if (wood & WOOD_BOARDS)		// Where no whole block has room; they're never cut off
			{
				if (down < ROPE + 6)
					return 15;
				if (((wood & WOOD_LEFT_OF_BLOCK) && (x & 31) == 31) || ((wood & WOOD_ON_BLOCK) && (y & 31) == 31))
					return 8;
				return ((y & 15) == 15) ? 10 : ((y & 15) == 0) ? 7 : 9;
			}
			const size_t other = (wood & WOOD_DEEP) ? (size_t)(TEXTURE * TEXTURE * 2) : isOtherFrame(x, y, simple) ? (size_t)(TEXTURE * TEXTURE) : 0;
			return texture[other + (size_t)((y & (TEXTURE - 1)) * TEXTURE + (x & (TEXTURE - 1)))];
		}

		bool isOtherFrame(int x, int y, int simple)  { return simple < 2 && (((x >> 6) + (y >> 6)) & 1) != 0; }

		// The ones to jump through from below: the bars of a vibraphone with their tubes, or the comb of the music box
		uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isBox)
		{
			if (isBox)
			{
				if (fromTop < 7)
					return (fromSide == 0 || fromTop == 6) ? 8 : (fromTop == 0) ? 2 : (fromTop <= 2) ? 3 : (fromTop <= 4) ? (((x & 15) == 8 && fromTop == 3) ? 1 : 4) : 5;
				static const int8_t TEETH[16] = { 19, 18, 17, 17, 16, 15, 14, 14, 13, 12, 11, 11, 12, 14, 16, 18 };
				const int tooth = (x >> 2) & 15, across = x & 3;
				const int left = TEETH[tooth] - (fromTop - 7);
				if (left <= 0 || across == 3)
					return 0;
				return (left == 1) ? 8 : (across == 0) ? 1 : (across == 1) ? 14 : 15;
			}
			static const uint8_t BARS[4] = { 12, 11, 5, 13 };
			static const int8_t TUBES[4] = { 15, 12, 18, 13 };
			const int bar = (x >> 4) & 3, across = x & 15;
			if (fromTop < 8)
			{
				if (across == 15 || across == 0)			// Between the bars, there's what they lie on
					return (fromTop < 4) ? ((fromTop == 0) ? 8 : 15) : (fromTop == 7) ? 8 : 10;
				if (fromTop == 7 || across == 1 || across == 14 || fromSide == 0)
					return (fromTop == 0) ? BARS[bar] : 8;
				if (fromTop == 0)
					return 1;
				if (fromTop == 1 && across > 2 && across < 9)
					return 2;
				if (across == 8 && fromTop == 4)
					return 8;
				return (fromTop >= 6) ? 15 : BARS[bar];
			}
			if (fromTop < 11)
				return (fromSide == 0 || fromTop == 10) ? 8 : (fromTop == 8) ? 9 : 10;
			const int left = TUBES[bar] - (fromTop - 11);
			if (left <= 0 || across < 4 || across > 11)
				return 0;
			return (left == 1 || across == 4 || across == 11) ? 8 : (left == 3) ? 11 : (across == 6) ? 1 : (across <= 7) ? 2 : (across == 10) ? 14 : 3;
		}

		// Little bells on vines, or tuning forks
		std::vector<uint8_t> paintDrumPatterns(bool isBox)
		{
			// The upper part twice next to each other, then the middle twice below each other, with the right half mirrored, and the lower part mirrored as well
			uint8_t pixels[48][32] = { { 0 } };
			const uint8_t skin = 1, skinShadow = isBox ? 2 : 3;
			const uint8_t rim[6] = { 8, 3, (uint8_t)(isBox ? 2 : 11), 3, 4, 8 };
			const uint8_t gardenRim[6] = { 8, 7, 11, 7, 9, 8 };
			const uint8_t body[4] = { (uint8_t)(isBox ? 6 : 12), (uint8_t)(isBox ? 7 : 15), 1, 2 };		// Two shades, and the cords
			for (int y = 0; y < 48; ++y)
			{
				for (int x = 0; x < 32; ++x)
				{
					uint8_t& pixel = pixels[y][x];
					const auto getRim = [&](int line)  { return isBox ? rim[line] : gardenRim[line]; };
					const int cord = (y < 16) ? 99 : std::abs(((y - 16) & 15) - x / 2);
					if (y < 5)
						pixel = (y == 0) ? 8 : (y == 4) ? skinShadow : skin;
					else if (y < 11)
						pixel = (uint8_t)getRim(y - 5);
					else if (y >= 41 && y < 47)
						pixel = (uint8_t)getRim(y - 41);
					else if (y == 47)
						pixel = 0;
					else if (y >= 16 && cord == 0)
						pixel = body[2];
					else if (y >= 16 && cord == 1 && ((y - 16) & 15) > x / 2)
						pixel = 8;
					else
						pixel = (y == 11 || y == 40) ? 8 : (y >= 16 && ((x & 7) == 0 || x < 3 || (x < 6 && ((x + y) & 1) != 0))) ? body[1] : body[0];
					if (y >= 16 && y < 47 && x == 0)
						pixel = 8;
				}
			}
			std::vector<uint8_t> result;
			for (int row = 0; row < 3; ++row)
			{
				// Patterns go down first, then to the right
				for (int column = 0; column < 4; ++column)
				{
					for (int half = 0; half < 2; ++half)
					{
						for (int y = 0; y < 8; ++y)
						{
							for (int x = 0; x < 8; x += 2)
							{
								const uint8_t* source = &pixels[row * 16 + half * 8 + y][column * 8 + x];
								result.push_back((uint8_t)(source[0] << 4 | source[1]));
							}
						}
					}
				}
			}
			return result;
		}

		uint8_t getHangingColor(int x, int down, bool isBox)
		{
			struct Hanging { int8_t mX, mLength; };
			static const Hanging VINES[] = { { 7, 7 }, { 20, 14 }, { 38, 4 }, { 52, 17 } };
			static const Hanging FORKS[] = { { 10, 6 }, { 31, 12 }, { 53, 3 } };
			const int position = x & 63;
			for (int k = 0; k < (isBox ? 3 : 4); ++k)
			{
				const Hanging& hanging = isBox ? FORKS[k] : VINES[k];
				const int side = position - hanging.mX;
				if (std::abs(side) > 5)
					continue;
				if (down < hanging.mLength)
				{
					if (side == 0)
						return isBox ? 4 : 6;
					if (!isBox && ((down % 5 == 2 && side == -1) || (down % 5 == 4 && side == 1)))
						return 5;
					return 0;
				}
				const int below = down - hanging.mLength;
				if (isBox)
				{
					if (below < 4)
						return (side == 0) ? 14 : (side == 1) ? 15 : 0;
					if (below > 14)
						return 0;
					if (below < 6)
						return (std::abs(side) <= 3) ? ((below == 4) ? 1 : 15) : 0;
					return (side == -3) ? 1 : (side == -2 || side == 2) ? 14 : (side == 3) ? 15 : 0;
				}
				static const int8_t HALVES[10] = { 1, 2, 3, 3, 3, 4, 4, 5, 5, 1 };
				if (below > 9 || std::abs(side) > HALVES[below])
					return 0;
				if (below == 9 || below == 0)
					return 10;
				if (std::abs(side) == HALVES[below])
					return 8;
				return (below == 7) ? 10 : (side <= -2 || (side == -1 && below < 4)) ? 1 : (side <= 1) ? 11 : 9;
			}
			return 0;
		}

		// ----- What stands around -----

		namespace
		{
			const uint32_t WHITE = rgb(255, 255, 255);
			struct Shades { uint32_t mLight, mBright, mMiddle, mDark, mDeep; };
			const Shades GOLD = { rgb(255, 252, 208), rgb(255, 224, 96), rgb(236, 172, 40), rgb(176, 108, 24), rgb(108, 56, 20) };
			const Shades WOOD = { rgb(248, 196, 128), rgb(216, 144, 80), rgb(168, 96, 52), rgb(120, 60, 40), rgb(76, 32, 32) };
			const Shades STEEL = { rgb(255, 255, 255), rgb(212, 216, 240), rgb(156, 160, 204), rgb(104, 104, 160), rgb(60, 56, 108) };
			const Shades LEAF = { rgb(200, 248, 128), rgb(116, 216, 88), rgb(52, 164, 84), rgb(20, 112, 88), rgb(12, 68, 72) };
			const Shades TEAL = { rgb(180, 252, 208), rgb(96, 220, 176), rgb(40, 168, 156), rgb(20, 116, 132), rgb(12, 68, 96) };
			const Shades CORAL = { rgb(255, 232, 216), rgb(255, 164, 140), rgb(244, 96, 104), rgb(188, 44, 88), rgb(116, 20, 72) };
			const Shades SKY = { rgb(232, 248, 255), rgb(148, 212, 255), rgb(84, 156, 244), rgb(52, 96, 204), rgb(32, 48, 136) };
			const Shades LILAC = { rgb(252, 236, 255), rgb(228, 180, 255), rgb(176, 116, 240), rgb(116, 68, 188), rgb(68, 32, 120) };
			const Shades PEARL = { rgb(255, 255, 255), rgb(244, 244, 255), rgb(212, 216, 244), rgb(160, 168, 216), rgb(108, 108, 172) };
			const Shades VELVET = { rgb(255, 168, 188), rgb(240, 72, 112), rgb(192, 28, 84), rgb(132, 12, 68), rgb(76, 4, 48) };

			uint32_t pick(const Shades& shades, float light)
			{
				return (light > 0.78f) ? shades.mLight : (light > 0.4f) ? shades.mBright : (light > -0.15f) ? shades.mMiddle : (light > -0.62f) ? shades.mDark : shades.mDeep;
			}

			void disc(Canvas& canvas, int middle, int center, float width, float height, const Shades& shades, bool isFlat = false)
			{
				for (int y = -(int)height - 1; y <= (int)height + 1; ++y)
				{
					for (int x = -(int)width - 1; x <= (int)width + 1; ++x)
					{
						const float across = (float)x / width, down = (float)y / height;
						const float distance = across * across + down * down;
						if (distance <= 1.0f)
							canvas.set(middle + x, center + y, isFlat ? shades.mMiddle : pick(shades, -across * 0.65f - down * 0.85f + 0.1f + ((((x + y) & 1) != 0) ? 0.05f : -0.05f)));
					}
				}
			}
			void box(Canvas& canvas, int x, int y, int width, int height, uint32_t color)
			{
				for (int k = 0; k < width * height; ++k)
					canvas.set(x + k % width, y + k / width, color);
			}
			// Round from the left to the right
			void column(Canvas& canvas, int middle, int top, int bottom, int half, const Shades& shades)
			{
				for (int y = top; y < bottom; ++y)
				{
					for (int x = -half; x <= half; ++x)
					{
						const float across = (float)x / ((float)half + 0.5f);
						canvas.set(middle + x, y, (across < -0.75f) ? shades.mDark : (across < -0.45f) ? shades.mBright : (across < -0.1f) ? shades.mLight : (across < 0.3f) ? shades.mBright : (across < 0.65f) ? shades.mMiddle : shades.mDark);
					}
				}
			}
			void line(Canvas& canvas, float x, float y, float toX, float toY, float width, const Shades& shades)
			{
				const float length = std::max(std::sqrt((toX - x) * (toX - x) + (toY - y) * (toY - y)), 0.1f);
				const float alongX = (toX - x) / length, alongY = (toY - y) / length;
				const int reach = (int)width + 2;
				for (int py = (int)std::min(y, toY) - reach; py <= (int)std::max(y, toY) + reach; ++py)
				{
					for (int px = (int)std::min(x, toX) - reach; px <= (int)std::max(x, toX) + reach; ++px)
					{
						const float dx = (float)px - x, dy = (float)py - y;
						const float along = std::min(std::max(dx * alongX + dy * alongY, 0.0f), length);
						const float awayX = dx - along * alongX, awayY = dy - along * alongY;
						if (awayX * awayX + awayY * awayY <= width * width)
							canvas.set(px, py, pick(shades, -(awayX * 0.7f + awayY * 0.7f) / std::max(width, 0.1f) + 0.1f));
					}
				}
			}
			// Along a curve through three points
			void bend(Canvas& canvas, const float (&points)[6], float from, float to, const Shades& shades)
			{
				float lastX = points[0], lastY = points[1];
				for (int k = 1; k <= 16; ++k)
				{
					const float t = (float)k / 16.0f, s = 1.0f - t;
					const float x = s * s * points[0] + 2.0f * s * t * points[2] + t * t * points[4], y = s * s * points[1] + 2.0f * s * t * points[3] + t * t * points[5];
					line(canvas, lastX, lastY, x, y, from + (to - from) * t, shades);
					lastX = x;
					lastY = y;
				}
			}

			// A horn that opens up like a flower
			void drawHorn(Canvas& canvas, float x, float y, float angle, float length, float radius, const Shades& shades, const Shades& inner)
			{
				const float alongX = std::cos(angle), alongY = std::sin(angle);
				const int reach = (int)(length + radius) + 4;
				const auto getHalf = [&](float share)  { return 2.0f + std::pow(share, 2.6f) * (radius - 2.0f); };
				for (int py = (int)y - reach; py <= (int)y + reach; ++py)
				{
					for (int px = (int)x - reach; px <= (int)x + reach; ++px)
					{
						const float dx = (float)px - x, dy = (float)py - y;
						const float along = dx * alongX + dy * alongY, across = dy * alongX - dx * alongY;
						// The opening
						const float depth = (along - length) / (radius * 0.36f), side = across / radius;
						const float turn = std::atan2(side, depth);
						const float petals = 1.0f + 0.09f * std::cos(turn * 8.0f);
						const float distance = std::sqrt(depth * depth + side * side) / petals;
						if (distance <= 1.0f)
						{
							const float ray = std::cos(turn * 8.0f);
							canvas.set(px, py, (distance > 0.88f) ? inner.mLight : (distance > 0.66f) ? ((ray < -0.6f) ? inner.mMiddle : inner.mBright) : (distance > 0.42f) ? ((ray < -0.2f) ? inner.mDark : inner.mMiddle) : (distance > 0.2f) ? inner.mDeep : rgb(48, 12, 48));
							continue;
						}
						if (along < 0.0f || along > length)
							continue;
						const float half = getHalf(along / length);
						if (std::fabs(across) > half)
							continue;
						const float share = across / half;
						const float rib = std::fabs(share * 3.0f - std::floor(share * 3.0f + 0.5f));
						canvas.set(px, py, (rib < 0.12f && half > 5.0f) ? shades.mDark : pick(shades, -share * 0.95f + 0.05f));
					}
				}
			}

			void drawBell(Canvas& canvas, int x, int y, int size, const Shades& shades)
			{
				for (int down = 0; down <= size; ++down)
				{
					const float share = (float)down / (float)size;
					const int half = (int)((float)size * (0.18f + 0.30f * std::sqrt(share) + 0.12f * share * share * share) + 0.5f);
					for (int k = -half; k <= half; ++k)
					{
						const float across = (float)k / ((float)half + 0.5f);
						canvas.set(x + k, y + down, (down == size - 1) ? shades.mDark : pick(shades, -across * 1.1f + 0.15f));
					}
				}
				disc(canvas, x, y + size + 1, std::max((float)size * 0.13f, 1.2f), std::max((float)size * 0.13f, 1.2f), GOLD);
			}

			void drawLeaves(Canvas& canvas, int middle, int center, int width, int height, const Shades& shades, uint32_t seed)
			{
				// Many round tufts, the ones in the front with more light
				Dice dice(seed);
				disc(canvas, middle, center, (float)width * 0.86f, (float)height * 0.86f, { shades.mDeep, shades.mDeep, shades.mDeep, shades.mDeep, shades.mDeep });
				const int count = width * height / 26 + 8;
				for (int k = 0; k < count; ++k)
				{
					const float turn = (float)dice.get(628) * 0.01f, far = std::sqrt((float)dice.get(100) * 0.01f) * 0.86f;
					const float x = std::cos(turn) * far, y = std::sin(turn) * far;
					const float size = (float)std::max(std::min(width, height) / 5, 3) + (float)dice.get(2);
					const float light = -x * 0.55f - y * 0.8f;
					const Shades tuft = (light > 0.25f) ? shades : (light > -0.3f) ? Shades { shades.mBright, shades.mMiddle, shades.mMiddle, shades.mDark, shades.mDeep } : Shades { shades.mMiddle, shades.mDark, shades.mDark, shades.mDeep, shades.mDeep };
					disc(canvas, middle + (int)(x * (float)width), center + (int)(y * (float)height), size, size * 0.85f, tuft);
				}
			}
			void drawLeaf(Canvas& canvas, float x, float y, float toX, float toY, float width, const Shades& shades)
			{
				const float length = std::sqrt((toX - x) * (toX - x) + (toY - y) * (toY - y));
				const float alongX = (toX - x) / length, alongY = (toY - y) / length;
				for (int py = (int)(std::min(y, toY) - width) - 1; py <= (int)(std::max(y, toY) + width) + 1; ++py)
				{
					for (int px = (int)(std::min(x, toX) - width) - 1; px <= (int)(std::max(x, toX) + width) + 1; ++px)
					{
						const float dx = (float)px - x, dy = (float)py - y;
						const float along = (dx * alongX + dy * alongY) / length, across = (dy * alongX - dx * alongY) / width;
						if (along < 0.0f || along > 1.0f || std::fabs(across) > std::sin(along * 3.1416f) * (1.2f - along * 0.4f))
							continue;
						canvas.set(px, py, (std::fabs(across) < 0.14f) ? shades.mLight : (across * alongX < 0.0f) ? shades.mBright : shades.mMiddle);
					}
				}
			}

			void drawPipe(Canvas& canvas, int middle, int top, int bottom, int half, const Shades& shades)
			{
				column(canvas, middle, top, bottom, half, shades);
				// Its open end, its mouth, and the foot that gets thinner
				for (int x = -half; x <= half; ++x)
				{
					canvas.set(middle + x, top, shades.mLight);
					canvas.set(middle + x, top + 1, shades.mDeep);
				}
				const int mouth = bottom - half * 3 - 8;
				for (int y = 0; y < half + 2; ++y)
				{
					for (int x = -half + 1 + y / 2; x <= half - 1 - y / 2; ++x)
						canvas.set(middle + x, mouth - y, (y <= 1) ? rgb(24, 12, 48) : shades.mDark);
				}
				for (int y = mouth + 3; y < bottom; ++y)
				{
					const int narrow = (y - mouth - 3) * half / (bottom - mouth);
					for (int k = 0; k < narrow; ++k)
					{
						canvas.set(middle - half + k, y, 0);
						canvas.set(middle + half - k, y, 0);
					}
				}
			}

			void drawGear(Canvas& canvas, int middle, int center, float radius, int teeth, float turn, const Shades& shades)
			{
				const int reach = (int)radius + 2;
				for (int y = -reach; y <= reach; ++y)
				{
					for (int x = -reach; x <= reach; ++x)
					{
						const float distance = std::sqrt((float)(x * x + y * y));
						const float angle = std::atan2((float)y, (float)x) + turn;
						const float tooth = std::cos(angle * (float)teeth);
						const float edge = (tooth > 0.1f) ? radius : (radius - 4.5f);
						if (distance > edge)
							continue;
						const float share = distance / radius;
						const float spoke = std::cos(angle * 5.0f);
						if (share > 0.30f && share < 0.66f && spoke < 0.55f)
							continue;			// Open there
						if (distance < radius * 0.11f)
						{
							canvas.set(middle + x, center + y, shades.mDeep);
							continue;
						}
						const float light = (-(float)x * 0.6f - (float)y * 0.8f) / std::max(distance, 1.0f);
						const bool isRim = (distance > edge - 1.5f || (share < 0.72f && share > 0.66f) || (share > 0.24f && share < 0.30f));
						canvas.set(middle + x, center + y, isRim ? ((light > 0.0f) ? shades.mLight : shades.mDark) : ((light > 0.55f) ? shades.mBright : (light > -0.4f) ? shades.mMiddle : shades.mDark));
					}
				}
			}

			void drawNote(Canvas& canvas, int x, int y, int size, uint32_t color, bool isPair)
			{
				for (int part = 0; part < (isPair ? 2 : 1); ++part)
				{
					const int left = x + part * size * 2;
					for (int dy = -size / 2; dy <= size / 2; ++dy)
					{
						for (int dx = -size; dx <= size; ++dx)
						{
							const float across = ((float)dx + (float)dy * 0.6f) / ((float)size * 0.72f), down = (float)dy / ((float)size * 0.55f);
							if (across * across + down * down <= 1.0f)
								canvas.set(left + dx, y + dy, color);
						}
					}
					box(canvas, left + size / 2, y - size * 3, std::max(size / 4, 1), size * 3, color);
				}
				if (isPair)
					box(canvas, x + size / 2, y - size * 3, size * 2 + std::max(size / 4, 1), std::max(size * 2 / 3, 2), color);
				else
				{
					for (int k = 0; k < size + 2; ++k)
						box(canvas, x + size / 2 + k * 2 / 3, y - size * 3 + k, std::max(size / 3, 1) + 1, 2, color);
				}
			}

			// Asleep. The others of its kind are awake, see "N3DSMadeLocals"
			const int SNAIL_WIDTH = 78, SNAIL_HEIGHT = 61;
			const uint32_t SNAIL_COLORS[15] = { rgb(0, 0, 0), rgb(72, 36, 0), rgb(72, 36, 108), rgb(108, 72, 0), rgb(144, 72, 0), rgb(144, 72, 180), rgb(180, 108, 0), rgb(180, 108, 255), rgb(180, 180, 255), rgb(255, 36, 36), rgb(255, 144, 0), rgb(255, 144, 144), rgb(255, 180, 255), rgb(255, 216, 72), rgb(255, 255, 255) };
			const char* const SNAIL =
				"........aaaaaaaa.............................................................."
				"...aaaaadeeeeaaaaaaaa........................................................."
				".aabdddeeeeeeeeeeeaaoa........................................................"
				"abbdddddeeeeeeeeeeeeaa........................................................"
				"abbbdddddeeeeeeeeeeeaa...................................aaaaa................"
				"abbbbbdddddddeeeeeedaa..................................aoooooa..............."
				"abbbbbbbbdddddddddddaa.................................aohhhhhoa......aaaaa..."
				"aaabbbbbbbbbbbbbbbaaooa.....aaaa.......................ahhhhhhha.....aoooooa.."
				".adaaaaabbbbbaaaaaooooa....alllla.........aaaa........aiioooooooa...aohhhhhoa."
				".adgggggaaaaannnnoooooa....alllla..aaaa..alllla.......aiiaaaaaaoa...ahhhhhhha."
				".adgggggkkkkknooooooooa....ajjjja.alllla.alllla........aiioooooa...aiioooooooa"
				".adgggggkkooooooooooooa....ajjjja.alllla.ajjjja........aiiiioooa...aiiaaaaaaoa"
				".adgggoooooooooooooooa.....aaaaaa.ajjjja.ajjjja.........aiiiiia.....aiioooooa."
				"..aooooooooooooooooaooa....aciooaaajjjja.aaaaaa..........aaaaaa.....aiiiioooa."
				"..aoooooooooooaknoooooa...aaciooaoaaaaaaaaciooa..........afhoma......aiiiiia.."
				"..aooooooaaggggkknoooooaaaoaciooaoaciooaoaciooa...........ahoma.....afaaaaa..."
				"..aoaaaaa..aggggknnoooaaoooaciooaoaciooaoaciooa...........ahooa.....ahmma....."
				"...a.......aggggkknooanooooaciooannaaaaooaciooa...........afmoa.....ahmma....."
				"............aggggkknannooonnaaaannnnnnnnooaaaaoa..........afmoa....afmmha....."
				".............aggggkannnnnnnnnnnnkkkkkknnnnooooooa.........afmoa....ahmma......"
				"..............agggannnnnnnnnnkkkkkkkkkkkknnnoooooa........afmoa....ahmma......"
				"...............agannnnnnnnnkkkaaaaaaaaggkkknnoooooa.......afhoaaaaafmmha......"
				"................annnnnnnnnkkaaooooooooaaggkknnoooooa......afhoammmahmma......."
				"...............aknnnnnnnnkaaooooooooooooaagkknnoooooa.....afhomamoahmmaa......"
				"...............aknnnnnnnnanoooooooooooooooagkknnooooa....afaaaamoooaahaoa....."
				"..............aknnnnnnnnannnoonnnnnnnooooooagkknnooooa..affhhmmmoooooaoooa...."
				"..............aknnnnnnnannnnnnnnnnnnnnnoooooagkknooooa..affhhmmmoooooooooa...."
				".............akknnnnnnaknnnnnnnkkkkkkknnoooooagknnooooaafffhhhmmoooooooooma..."
				".............akknnnnnnaknnnnnnkkkggggkkknooooagkknooooaafffhhhmmmooooooooma..."
				".............akknnnnnaknnnnnnnkgdaaddggkknooooakknnoooaaffffhhhmmmoooooomma..."
				"............agkknnnooaknnnnnnkgaaaaaaddgknnoooagknnooooafffffhhhmmmmmmmmmma..."
				"............agkknnnoagknnnnnnkaknnoooadgkknooooaknnooooafffffflhhammmmmaama..."
				"............agknnnooagknnnoonagknoooooadgknnoooakknooooaffffflllhhaahaaahha..."
				"............agknnnooagknnnoonagknjloooadgknnoooakknnoooaafffflllfhhaaaahha...."
				"............agknnnooagknnoooaggkjjlloonagknnoooakknnoooaaffffflfffffhhhffa...."
				"............agkknnooagknnoooagggbjjjnnkakknnoooaknnnoooaaaffffffffffffffa....."
				"............agkknnooagkknooooagggbbkkkagkknnoooaknnnoooaafaaffffffffffaa......"
				"............agkknnooagkknooooaggggggkgakknnnoooaknnnoooaaffhaaffffffaa........"
				"............aggknnooadgknnooooaggggggaknnnnnoonaknnnoooafffhhmaaaaaaha........"
				"............adgknnoooagkknoooooaaaaaannnnnnnnnaknnnnoooaffhhhmmmmmmma........."
				".............agkknoooadgknnooooooaaoonnnnnnnnnannnnnooaaffhhhmmmmmmma........."
				".............aggknnoooaggknnoooooooooonnnnnnnaknnnnnooafffhhmmmmmmmma........."
				".............adgkknoooadgkknnooooooooonnnnnnnannnnnnnnafffhhmmmmmmmha........."
				"..............aggknnoooadgkknnnooooonnnnnnnkannnnnnnnaaffhhhmmmmmmmha........."
				"..............adgkknooooadggkknnnnnnnnnnnkkannnnnnnnnaaffhhhmmmmmmma.........."
				"...............aggknnooooadggkkkkknnkkkkkkannnnnnnnnaafffhhmmmmmmmma.........."
				"...............adgkknnooooaadgggkkkkkkkgaannnnnnnnnnaaffmmmooommmmma.........."
				".........aaaaaaaadgkknnoooooaaddggggggaaoonnnnnnnnna.ahhmmoooooommha.........."
				".......aaooooooooadgkknnooooooaaaaaaaaoooonnnnnnnna.ahhhmmooooooomaa.........."
				"......ammmmmmmmmmmadgkknnnoooooooooooooonnnnnnnnkaaaffhhmmooooooooama........."
				".....ammmmmmmmmmmmmadggkknnnooooooooooonnnnnnnkkammfffhhmmoooooooomma........."
				"....ammmmmmmmmmmmmmmadggkkknnnnnnnnnnnnnnnnnkkkammmffffhhmmoooooommmma........"
				"....ahhhhhhhhhhhhhhhhaddggkkknnnnnnnnnnnnkkkkkahhhhfffffhhhmmmmmmmmhha........"
				"...ahhhhhhhhhhhhhhhhhhaadgggkkkkkkkkkkkkkkkkaahhhhhffffffhhhhmmmmmhhhha......."
				"...ahhhhhhhhhhhhhhhhhhhhaaddggggkkkkkkkkggaahhhhhhhhfffffffhhhhhhhhhhha......."
				"..afffffffffffffffffffffffaaaddggggggggaaafffffffffffffffffffffffffffa........"
				".afffffhhhhffffffhhhhhffffffhaaaaaaaaaahhhhfffffhhhhhffffffffffffffffa........"
				"..afcffhhhhhhfcffhhhhhhfffffhhhhhhfcffhhhhhhfcfffhhhhhhfffffffhhhffffa........"
				"..acccfffhhhhcccfffhhhhhccfffhhhhhcccfffhhhhfccfffhhhhhcccfffhhhhccca........."
				"...accccfffffaccccfffffaaccccfffffaccccfffffaacccfffffaaccccfffffaaa.........."
				"....aaaaaaaaa.aaaaaaaaa..aaaaaaaaa.aaaaaaaaa..aaaaaaaa..aaaaaaaaa.............";

			Picture paintGardenDecor(int kind)
			{
				Picture picture;
				Canvas canvas { picture, false };
				switch (kind)
				{
					case 0:			// A flower that's a gramophone's horn
						canvas.create(108, 148);
						bend(canvas, { 38.0f, 148.0f, 22.0f, 96.0f, 44.0f, 72.0f }, 4.0f, 2.6f, LEAF);
						drawLeaf(canvas, 36, 132, 4, 104, 8, LEAF);
						drawLeaf(canvas, 35, 122, 70, 98, 8, LEAF);
						drawHorn(canvas, 43, 74, -0.92f, 46, 32, CORAL, GOLD);
						break;
					case 1:			// A smaller one, two of them on a stem
						canvas.create(92, 104);
						bend(canvas, { 46.0f, 104.0f, 40.0f, 70.0f, 30.0f, 52.0f }, 3.2f, 2.0f, LEAF);
						bend(canvas, { 45.0f, 90.0f, 52.0f, 74.0f, 60.0f, 66.0f }, 2.4f, 1.8f, LEAF);
						drawLeaf(canvas, 46, 98, 16, 86, 6, LEAF);
						drawHorn(canvas, 31, 54, -2.05f, 30, 21, SKY, PEARL);
						drawHorn(canvas, 59, 68, -0.85f, 22, 15, LILAC, PEARL);
						break;
					case 2:			// A tree full of bells
					{
						canvas.create(108, 140);
						bend(canvas, { 52.0f, 140.0f, 46.0f, 104.0f, 54.0f, 70.0f }, 7.0f, 4.0f, WOOD);
						bend(canvas, { 52.0f, 100.0f, 68.0f, 86.0f, 78.0f, 70.0f }, 3.4f, 2.0f, WOOD);
						bend(canvas, { 50.0f, 104.0f, 34.0f, 90.0f, 26.0f, 74.0f }, 3.4f, 2.0f, WOOD);
						line(canvas, 45, 139, 37, 141, 3, WOOD);
						line(canvas, 58, 139, 67, 141, 3, WOOD);
						drawLeaves(canvas, 26, 60, 22, 18, TEAL, 5);
						drawLeaves(canvas, 82, 58, 23, 19, TEAL, 6);
						drawLeaves(canvas, 54, 38, 36, 30, TEAL, 7);
						static const int BELLS[6][3] = { { 18, 72, 11 }, { 35, 70, 9 }, { 72, 72, 9 }, { 90, 70, 12 }, { 55, 66, 10 }, { 62, 40, 8 } };
						for (const auto& bell : BELLS)
							drawBell(canvas, bell[0], bell[1], bell[2], GOLD);
						break;
					}
					case 3:			// Lilies of the valley, and they do ring
						canvas.create(76, 86);
						drawLeaf(canvas, 32, 86, 10, 26, 11, LEAF);
						drawLeaf(canvas, 36, 86, 26, 14, 9, LEAF);
						bend(canvas, { 36.0f, 86.0f, 34.0f, 6.0f, 66.0f, 22.0f }, 1.6f, 1.0f, LEAF);
						drawBell(canvas, 42, 36, 11, PEARL);
						drawBell(canvas, 50, 24, 12, PEARL);
						drawBell(canvas, 59, 25, 10, PEARL);
						drawBell(canvas, 67, 27, 8, PEARL);
						break;
					case 4:			// Somebody's a very musical gardener
						canvas.create(76, 118);
						column(canvas, 26, 100, 118, 3, WOOD);
						drawLeaves(canvas, 26, 90, 21, 15, LEAF, 9);
						column(canvas, 44, 20, 88, 2, LEAF);
						drawLeaves(canvas, 53, 24, 14, 9, LEAF, 10);
						drawLeaves(canvas, 62, 38, 9, 11, LEAF, 11);
						break;
					case 5:			// A harp, long forgotten
					{
						canvas.create(84, 112);
						for (int k = 0; k < 9; ++k)
						{
							const int x = 24 + k * 5;
							for (int y = 24 + k * k / 9; y < 104 - k * 8; ++y)
								canvas.set(x, y, (k % 3 == 0) ? CORAL.mBright : PEARL.mBright);
						}
						column(canvas, 15, 18, 106, 4, GOLD);
						bend(canvas, { 14.0f, 18.0f, 36.0f, 2.0f, 46.0f, 24.0f }, 5.0f, 4.0f, GOLD);
						bend(canvas, { 46.0f, 24.0f, 56.0f, 38.0f, 72.0f, 24.0f }, 4.0f, 5.0f, GOLD);
						line(canvas, 72, 26, 24, 104, 5, WOOD);
						disc(canvas, 15, 14, 7, 6, GOLD);
						box(canvas, 8, 104, 30, 7, GOLD.mDark);
						box(canvas, 9, 104, 28, 2, GOLD.mBright);
						for (int k = 0; k < 13; ++k)				// The vines came later
						{
							const int y = 104 - k * 6;
							disc(canvas, 15 + ((k & 1) ? 5 : -5), y, 3, 2, LEAF);
							canvas.set(15 + ((k & 1) ? 3 : -3), y + 3, LEAF.mDark);
						}
						break;
					}
					case 6:			// A mushroom to drum on
						canvas.create(60, 48);
						column(canvas, 30, 30, 48, 8, PEARL);
						disc(canvas, 30, 26, 27, 9, CORAL);
						box(canvas, 3, 12, 55, 14, CORAL.mMiddle);
						for (int x = 0; x < 55; ++x)
						{
							for (int y = 12; y < 26; ++y)
							{
								const float across = (float)(x - 27) / 27.0f;
								const int zigzag = std::abs((x % 14) - 7) * 2;
								canvas.set(3 + x, y, (std::abs(y - 12 - zigzag) < 2) ? GOLD.mBright : pick(CORAL, -across * 0.9f));
							}
						}
						disc(canvas, 30, 12, 27, 8, GOLD);
						disc(canvas, 30, 11, 24, 6, PEARL);
						break;
					case 7:			// A bush, with notes instead of flowers
						canvas.create(72, 40);
						drawLeaves(canvas, 24, 26, 22, 14, LEAF, 13);
						drawLeaves(canvas, 50, 29, 19, 11, LEAF, 14);
						drawNote(canvas, 14, 24, 4, CORAL.mBright, false);
						drawNote(canvas, 30, 22, 4, GOLD.mBright, true);
						drawNote(canvas, 53, 31, 4, LILAC.mBright, false);
						break;
					default:		// A snail that has found the best shell of them all
					{
						canvas.create(SNAIL_WIDTH, SNAIL_HEIGHT);
						for (int k = 0; k < SNAIL_WIDTH * SNAIL_HEIGHT; ++k)
						{
							if (SNAIL[k] != '.')
								canvas.set(k % SNAIL_WIDTH, k / SNAIL_WIDTH, SNAIL_COLORS[SNAIL[k] - 'a']);
						}
						return picture;		// With an outline of its own
					}
				}
				canvas.outline(rgb(24, 20, 56));
				return picture;
			}

			Picture paintBoxDecor(int kind)
			{
				Picture picture;
				Canvas canvas { picture, false };
				switch (kind)
				{
					case 0:			// Organ pipes
					{
						canvas.create(100, 156);
						static const int TOPS[7] = { 54, 34, 16, 2, 16, 34, 54 };
						for (int k = 0; k < 7; ++k)
							drawPipe(canvas, 14 + k * 12, TOPS[k], 140, 5, GOLD);
						box(canvas, 4, 138, 92, 18, WOOD.mMiddle);
						box(canvas, 4, 138, 92, 3, WOOD.mLight);
						box(canvas, 4, 146, 92, 2, WOOD.mDark);
						for (int k = 0; k < 7; ++k)
							disc(canvas, 14 + k * 12, 151, 3, 3, GOLD);
						break;
					}
					case 1:
					{
						canvas.create(64, 104);
						for (int k = 0; k < 5; ++k)
							drawPipe(canvas, 10 + k * 11, 6 + k * 15, 92, 4, STEEL);
						box(canvas, 3, 90, 58, 14, WOOD.mMiddle);
						box(canvas, 3, 90, 58, 2, WOOD.mLight);
						break;
					}
					case 2:			// Wheels that belong to something bigger
						canvas.create(104, 88);
						drawGear(canvas, 72, 58, 29, 14, 0.2f, STEEL);
						drawGear(canvas, 34, 50, 33, 16, 0.0f, GOLD);
						box(canvas, 30, 50, 8, 38, WOOD.mMiddle);
						box(canvas, 68, 58, 8, 30, WOOD.mDark);
						disc(canvas, 34, 50, 6, 6, STEEL);
						disc(canvas, 72, 58, 5, 5, GOLD);
						break;
					case 3:			// A stand, with somebody's song on it
						canvas.create(60, 88);
						column(canvas, 30, 36, 82, 2, STEEL);
						line(canvas, 30, 78, 14, 87, 2, STEEL);
						line(canvas, 30, 78, 46, 87, 2, STEEL);
						box(canvas, 5, 6, 50, 36, PEARL.mLight);
						box(canvas, 29, 6, 2, 36, PEARL.mDark);
						for (int k = 0; k < 6; ++k)
						{
							const int y = 10 + k * 5;
							box(canvas, 8, y, 18, 1, STEEL.mMiddle);
							box(canvas, 34, y, 18, 1, STEEL.mMiddle);
							disc(canvas, 10 + (k * 7) % 15, y - 1, 1.5f, 1.5f, { STEEL.mDeep, STEEL.mDeep, STEEL.mDeep, STEEL.mDeep, STEEL.mDeep });
							disc(canvas, 36 + (k * 11) % 15, y + 1, 1.5f, 1.5f, { STEEL.mDeep, STEEL.mDeep, STEEL.mDeep, STEEL.mDeep, STEEL.mDeep });
						}
						box(canvas, 3, 41, 54, 4, GOLD.mMiddle);
						box(canvas, 3, 41, 54, 1, GOLD.mLight);
						break;
					case 4:			// Candles
					{
						canvas.create(64, 112);
						column(canvas, 32, 34, 104, 3, GOLD);
						disc(canvas, 32, 106, 15, 5, GOLD);
						bend(canvas, { 32.0f, 58.0f, 12.0f, 66.0f, 10.0f, 40.0f }, 2.4f, 2.4f, GOLD);
						bend(canvas, { 32.0f, 58.0f, 52.0f, 66.0f, 54.0f, 40.0f }, 2.4f, 2.4f, GOLD);
						static const int CANDLES[3][2] = { { 10, 40 }, { 32, 32 }, { 54, 40 } };
						for (const auto& candle : CANDLES)
						{
							box(canvas, candle[0] - 5, candle[1], 11, 3, GOLD.mBright);
							column(canvas, candle[0], candle[1] - 14, candle[1], 2, PEARL);
							disc(canvas, candle[0], candle[1] - 19, 3, 5, { rgb(255, 255, 224), rgb(255, 240, 144), rgb(255, 208, 72), rgb(255, 152, 48), rgb(240, 96, 40) });
						}
						break;
					}
					case 5:			// Tick, tock
						canvas.create(60, 96);
						for (int y = 6; y < 90; ++y)
						{
							const int half = 9 + (y - 6) * 17 / 84;
							for (int x = -half; x <= half; ++x)
								canvas.set(30 + x, y, (x < -half + 3) ? WOOD.mLight : (x > half - 4) ? WOOD.mDark : (std::abs(x) < half - 6 && y > 14 && y < 70) ? WOOD.mDeep : WOOD.mMiddle);
						}
						for (int k = 0; k < 9; ++k)
							box(canvas, 27, 18 + k * 6, 7, 1, GOLD.mBright);
						line(canvas, 30, 70, 43, 10, 1.4f, STEEL);
						disc(canvas, 39, 30, 5, 4, GOLD);
						box(canvas, 2, 88, 57, 8, WOOD.mBright);
						box(canvas, 2, 94, 57, 2, WOOD.mDark);
						break;
					case 6:			// A cello that leans on nothing at all
					{
						canvas.create(64, 138);
						column(canvas, 32, 10, 74, 3, { STEEL.mMiddle, STEEL.mDark, STEEL.mDeep, STEEL.mDeep, rgb(24, 16, 48) });
						disc(canvas, 32, 7, 6, 6, WOOD);
						box(canvas, 24, 14, 17, 2, WOOD.mDark);
						box(canvas, 24, 19, 17, 2, WOOD.mDark);
						disc(canvas, 32, 72, 20, 18, WOOD);
						disc(canvas, 32, 106, 27, 25, WOOD);
						box(canvas, 17, 84, 31, 8, WOOD.mMiddle);
						for (int side = -1; side <= 1; side += 2)
						{
							bend(canvas, { 32.0f + (float)side * 13.0f, 84.0f, 32.0f + (float)side * 6.0f, 94.0f, 32.0f + (float)side * 14.0f, 104.0f }, 1.2f, 1.2f, { WOOD.mDeep, WOOD.mDeep, WOOD.mDeep, WOOD.mDeep, WOOD.mDeep });
							for (int y = 14; y < 118; ++y)
							{
								canvas.set(32 + side, y, PEARL.mBright);
								canvas.set(32 + side * 3, y, PEARL.mDark);
							}
						}
						box(canvas, 24, 99, 17, 3, WOOD.mLight);
						box(canvas, 27, 114, 11, 12, WOOD.mDeep);
						box(canvas, 31, 130, 3, 8, STEEL.mBright);
						break;
					}
					case 7:			// A kettledrum
						canvas.create(68, 56);
						line(canvas, 20, 40, 10, 55, 2, STEEL);
						line(canvas, 48, 40, 58, 55, 2, STEEL);
						disc(canvas, 34, 18, 30, 30, { rgb(255, 224, 188), rgb(244, 164, 108), rgb(204, 104, 68), rgb(144, 60, 56), rgb(84, 28, 44) });
						for (int y = 0; y < 14; ++y)
							box(canvas, 0, y, 68, 1, 0);
						disc(canvas, 34, 14, 32, 8, GOLD);
						disc(canvas, 34, 13, 28, 6, PEARL);
						break;
					default:		// The one that has heard every song
						canvas.create(84, 100);
						drawHorn(canvas, 44, 62, -2.05f, 34, 28, GOLD, VELVET);
						bend(canvas, { 44.0f, 62.0f, 56.0f, 76.0f, 62.0f, 62.0f }, 2.2f, 2.0f, GOLD);
						disc(canvas, 44, 76, 27, 5, { rgb(120, 116, 156), rgb(72, 68, 108), rgb(40, 36, 72), rgb(28, 24, 56), rgb(20, 16, 40) });
						disc(canvas, 44, 76, 7, 2, VELVET);
						box(canvas, 14, 80, 60, 18, WOOD.mMiddle);
						box(canvas, 14, 80, 60, 3, WOOD.mLight);
						box(canvas, 11, 95, 66, 5, WOOD.mBright);
						box(canvas, 11, 99, 66, 1, WOOD.mDark);
						disc(canvas, 44, 89, 5, 4, GOLD);
						break;
				}
				canvas.outline(rgb(20, 8, 40));
				return picture;
			}

			const int WIDTH = 512;
			float wave(int x, float times, float shift)  { return std::sin(6.2831853f * (float)x / (float)WIDTH * times + shift); }

			void drawCloud(Canvas& canvas, int x, int y, int size, uint32_t light, uint32_t middle, uint32_t shade)
			{
				static const float PUFFS[7][3] = { { -1.5f, 0.1f, 0.5f }, { -0.85f, -0.3f, 0.75f }, { 0.0f, -0.55f, 1.0f }, { 0.9f, -0.25f, 0.8f }, { 1.6f, 0.1f, 0.5f }, { -0.4f, 0.1f, 0.7f }, { 0.5f, 0.1f, 0.7f } };
				for (int pass = 0; pass < 3; ++pass)
				{
					for (const auto& puff : PUFFS)
					{
						const float radius = puff[2] * (float)size - (float)(pass * size) * 0.14f;
						const int centerX = x + (int)(puff[0] * (float)size) - pass * size / 9, centerY = y + (int)(puff[1] * (float)size) - pass * size / 7;
						for (int dy = -(int)radius; dy <= (int)radius; ++dy)
						{
							for (int dx = -(int)radius; dx <= (int)radius; ++dx)
							{
								if ((float)(dx * dx + dy * dy) <= radius * radius && centerY + dy < y + size / 3)
									canvas.set(centerX + dx, centerY + dy, (pass == 0) ? shade : (pass == 1) ? middle : light);
							}
						}
					}
				}
			}

			Layer paintGardenLayer(int index)
			{
				Layer layer;
				Canvas canvas { layer.mPicture, true };
				switch (index)
				{
					case 0:
					{
						// A morning, a bit too colorful
						static const uint32_t COLORS[] = { rgb(56, 124, 232), rgb(72, 152, 244), rgb(96, 184, 248), rgb(132, 212, 248), rgb(172, 232, 240), rgb(212, 244, 224), rgb(244, 248, 204), rgb(255, 236, 184), rgb(255, 216, 176) };
						canvas.create(WIDTH, 176);
						canvas.gradient(COLORS, 9, 176);
						for (int y = -26; y <= 26; ++y)
						{
							for (int x = -26; x <= 26; ++x)
							{
								const int distance = x * x + y * y;
								if (distance <= 17 * 17 || (distance <= 21 * 21 && ((x + y) & 1) == 0) || (distance <= 25 * 25 && (x & 1) == 0 && (y & 1) == 0))
									canvas.set(120 + x, 52 + y, (distance <= 17 * 17) ? rgb(255, 255, 232) : rgb(255, 248, 200));
							}
						}
						static const int CLOUDS[7][3] = { { 40, 92, 13 }, { 205, 40, 17 }, { 300, 82, 11 }, { 372, 34, 12 }, { 455, 66, 18 }, { 150, 112, 9 }, { 400, 116, 9 } };
						for (const auto& cloud : CLOUDS)
							drawCloud(canvas, cloud[0], cloud[1], cloud[2], rgb(255, 255, 255), rgb(236, 244, 255), rgb(188, 216, 248));
						layer.mSpeed = 6;
						break;
					}
					case 1:
					{
						// Five lines go over the sky like a rainbow, and somebody has written on them. Below, hills far away
						canvas.create(WIDTH, 150);
						const auto getLine = [](int x)  { return 42.0f + wave(x, 1.0f, 0.4f) * 20.0f + wave(x, 3.0f, 1.0f) * 5.0f; };
						static const uint32_t LINES[5] = { rgb(255, 132, 148), rgb(255, 188, 104), rgb(255, 240, 120), rgb(132, 232, 160), rgb(164, 156, 255) };
						for (int x = 0; x < WIDTH; ++x)
						{
							for (int k = 0; k < 5; ++k)
							{
								const int y = (int)getLine(x) + k * 6;
								canvas.set(x, y, LINES[k]);
								canvas.set(x, y + 1, LINES[k]);
							}
						}
						static const int NOTES[12][3] = { { 30, 1, 0 }, { 66, 3, 1 }, { 118, 2, 0 }, { 150, 4, 0 }, { 186, 1, 1 }, { 236, 3, 0 }, { 270, 2, 1 }, { 322, 4, 0 }, { 356, 1, 0 }, { 392, 2, 1 }, { 440, 3, 0 }, { 478, 1, 1 } };
						for (const auto& note : NOTES)
							drawNote(canvas, note[0], (int)getLine(note[0]) + note[1] * 6, 5, rgb(72, 64, 156), note[2] != 0);
						for (int x = 0; x < WIDTH; ++x)
						{
							const int top = 118 - (int)(wave(x, 2.0f, 0.0f) * 10.0f + wave(x, 5.0f, 2.0f) * 5.0f);
							for (int y = top; y < 150; ++y)
							{
								// Fields, each of them in another direction
								const int field = ((x + (y - top) * 3) / 46) % 3;
								const bool isLine = ((x + (y - top) * 3) % 46) < 2;
								canvas.set(x, y, (y - top < 2) ? rgb(184, 232, 220) : isLine ? rgb(104, 176, 200) : (field == 0) ? rgb(136, 204, 208) : (field == 1) ? rgb(120, 192, 204) : (((x + y) & 1) ? rgb(136, 204, 208) : rgb(120, 192, 204)));
							}
						}
						layer.mY = 52;
						layer.mSpeed = 18;
						break;
					}
					case 2:
					{
						// Hills with round trees, and stairs that are keys
						canvas.create(WIDTH, 110);
						Dice dice(21);
						for (int x = 0; x < WIDTH; ++x)
						{
							const int top = 52 - (int)(wave(x, 1.0f, 1.0f) * 14.0f + wave(x, 3.0f, 0.0f) * 9.0f + wave(x, 7.0f, 1.0f) * 3.0f);
							for (int y = top; y < 110; ++y)
							{
								const int down = y - top;
								const int key = ((x % 64) - 1) / 9;
								const bool isKeys = (down >= 16 && down < 28);
								const bool isBlack = isKeys && down < 23 && (x % 64) % 9 >= 6 && key != 2 && key != 6;
								canvas.set(x, y, (down < 3) ? rgb(148, 228, 160) : isKeys ? (isBlack ? rgb(56, 84, 140) : ((x % 64) % 9 == 1) ? rgb(136, 176, 208) : rgb(208, 236, 236)) : (down == 15 || down == 28) ? rgb(40, 116, 140) : (down < 15) ? rgb(88, 188, 152) : ((x + y) & 1) ? rgb(60, 152, 152) : rgb(68, 160, 152));
							}
						}
						for (int x = 12; x < WIDTH - 10; x += dice.between(18, 40))
						{
							const int top = 52 - (int)(wave(x, 1.0f, 1.0f) * 14.0f + wave(x, 3.0f, 0.0f) * 9.0f + wave(x, 7.0f, 1.0f) * 3.0f);
							const int size = dice.between(7, 13);
							box(canvas, x - 1, top - 5, 3, 9, rgb(88, 104, 140));
							disc(canvas, x, top - 4 - size, (float)size, (float)size * 1.05f, { rgb(176, 240, 176), rgb(120, 212, 156), rgb(76, 176, 148), rgb(48, 136, 144), rgb(36, 104, 132) });
						}
						layer.mY = 116;
						layer.mSpeed = 44;
						break;
					}
					default:
					{
						// A thicket of flowers, darker than what's in front of it
						canvas.create(WIDTH, 118);
						const Shades stem = { rgb(64, 156, 140), rgb(40, 128, 132), rgb(28, 104, 124), rgb(24, 80, 112), rgb(20, 56, 96) };
						const Shades rose = { rgb(236, 172, 204), rgb(204, 116, 176), rgb(160, 76, 156), rgb(112, 48, 136), rgb(72, 32, 112) };
						const Shades blue = { rgb(172, 200, 248), rgb(116, 148, 228), rgb(80, 104, 196), rgb(56, 68, 160), rgb(40, 40, 124) };
						const Shades amber = { rgb(248, 220, 160), rgb(220, 172, 116), rgb(180, 120, 104), rgb(128, 72, 104), rgb(84, 44, 96) };
						Dice dice(8);
						for (int k = 0; k < 15; ++k)
						{
							const int x = k * 34 + dice.get(12) + 4, height = dice.between(44, 88);
							const bool isRight = (k % 2 == 0);
							const float lean = isRight ? 8.0f : -8.0f;
							const float top = (float)(112 - height);
							for (int part = 0; part < 14; ++part)			// Sets on its own, so that it starts over at the edges
							{
								const float t = (float)part / 14.0f;
								disc(canvas, x + (int)(lean * t * t), 112 - (int)((float)height * t), 2, 5, stem);
							}
							drawLeaf(canvas, (float)x, 104, (float)x - lean * 2.6f, 84, 5, stem);
							const Shades& petals = (k % 3 == 0) ? rose : (k % 3 == 1) ? blue : amber;
							drawHorn(canvas, (float)x + lean, top + 4.0f, isRight ? -0.95f : -2.2f, 18.0f + (float)dice.get(6), 13.0f + (float)dice.get(5), petals, petals);
						}
						for (int x = 0; x < WIDTH; ++x)
						{
							const int up = 16 + (int)(wave(x, 4.0f, 0.0f) * 4.0f + wave(x, 9.0f, 1.0f) * 3.0f) + std::abs((x % 14) - 7) / 2;
							for (int y = 0; y < up; ++y)
								canvas.set(x, 117 - y, (up - y <= 2) ? stem.mLight : (up - y <= 5) ? stem.mBright : (((x + y) & 1) && up - y < 9) ? stem.mBright : stem.mMiddle);
						}
						layer.mY = 138;
						layer.mSpeed = 76;
						break;
					}
				}
				return layer;
			}

			Layer paintBoxLayer(int index)
			{
				Layer layer;
				Canvas canvas { layer.mPicture, true };
				switch (index)
				{
					case 0:
					{
						// The lid isn't all shut: windows, and what comes in through them
						static const uint32_t COLORS[] = { rgb(28, 8, 48), rgb(44, 12, 68), rgb(68, 20, 88), rgb(96, 32, 104), rgb(120, 44, 108), rgb(92, 28, 96), rgb(60, 16, 76), rgb(36, 8, 56) };
						canvas.create(WIDTH, 256);
						canvas.gradient(COLORS, 8, 256);
						for (int k = 0; k < 3; ++k)
						{
							const int x = k * 171 + 60, y = 84 + (k % 2) * 14;
							const int radius = (k == 1) ? 38 : 30;
							for (int dy = -radius; dy <= radius; ++dy)
							{
								for (int dx = -radius; dx <= radius; ++dx)
								{
									const float distance = std::sqrt((float)(dx * dx + dy * dy)) / (float)radius;
									if (distance > 1.0f)
										continue;
									const float turn = std::atan2((float)dy, (float)dx);
									const int petal = (int)((turn + 3.1416f) / 6.2832f * 12.0f) % 12;
									const float edge = std::fabs((turn + 3.1416f) / 6.2832f * 12.0f - std::floor((turn + 3.1416f) / 6.2832f * 12.0f + 0.5f)) * distance;
									static const uint32_t GLASS[4] = { rgb(255, 196, 112), rgb(244, 120, 128), rgb(168, 128, 240), rgb(112, 200, 224) };
									const bool isLead = (distance > 0.92f) || (distance > 0.60f && distance < 0.66f) || (distance > 0.24f && distance < 0.30f) || (distance > 0.3f && edge < 0.05f);
									canvas.set(x + dx, y + dy, isLead ? rgb(40, 12, 60) : (distance < 0.24f) ? rgb(255, 240, 176) : GLASS[(petal + ((distance > 0.63f) ? 1 : 0)) & 3]);
								}
							}
							// The light falls down from there
							for (int dy = radius; dy < 150; ++dy)
							{
								const int middle = x + (dy - radius) / 3, half = radius * 2 / 3 + (dy - radius) / 6;
								for (int dx = -half; dx <= half; ++dx)
								{
									if (((middle + dx + y + dy) & 1) == 0 && ((dy < 100) || ((y + dy) & 1) == 0))
										canvas.set(middle + dx, y + dy, rgb(164, 72, 124));
								}
							}
						}
						layer.mSpeed = 8;
						break;
					}
					case 1:
					{
						// Pipes as far as one can see, from above and from below
						canvas.create(WIDTH, 256);
						const Shades far = { rgb(168, 96, 148), rgb(132, 64, 132), rgb(100, 44, 112), rgb(72, 28, 92), rgb(48, 16, 72) };
						for (int k = 0; k < 32; ++k)
						{
							const int x = k * 16 + 8;
							const int group = k % 16;
							const int top = 168 - (int)(46.0f * std::sin((float)group / 15.0f * 3.1416f)) + ((k / 16) * 14);
							if (group != 0)
								drawPipe(canvas, x, top, 256, 6, far);
							if (group % 8 != 7)
							{
								const int down = 30 + std::abs(group % 8 - 3) * 9;
								column(canvas, x, 0, down, 6, far);
								box(canvas, x - 6, down - 2, 13, 2, far.mLight);
							}
						}
						layer.mSpeed = 24;
						break;
					}
					case 2:
					{
						// The works
						canvas.create(WIDTH, 256);
						const Shades iron = { rgb(148, 108, 188), rgb(108, 76, 160), rgb(76, 52, 132), rgb(52, 32, 104), rgb(32, 20, 76) };
						const Shades copper = { rgb(224, 156, 132), rgb(180, 104, 112), rgb(132, 68, 100), rgb(92, 40, 88), rgb(56, 20, 72) };
						static const int GEARS[8][4] = { { 40, 214, 44, 0 }, { 112, 238, 34, 1 }, { 190, 222, 38, 0 }, { 298, 230, 52, 1 }, { 386, 218, 36, 0 }, { 458, 236, 42, 1 }, { 240, 6, 34, 0 }, { 470, 0, 40, 1 } };
						for (const auto& gear : GEARS)
							drawGear(canvas, gear[0], gear[1], (float)gear[2], gear[2] / 2, (float)gear[0], gear[3] ? copper : iron);
						// A beam holds all of it
						for (int x = 0; x < WIDTH; ++x)
						{
							for (int y = 0; y < 9; ++y)
								canvas.set(x, 247 + y, (y == 0) ? iron.mLight : (y < 4) ? iron.mBright : ((x % 32) == 8) ? iron.mLight : iron.mDark);
						}
						layer.mSpeed = 52;
						break;
					}
					default:
					{
						// Boxes in a theater, with nobody in them, and candles
						canvas.create(WIDTH, 84);
						const Shades dim = { rgb(236, 176, 120), rgb(196, 124, 88), rgb(144, 80, 76), rgb(100, 48, 72), rgb(64, 24, 60) };
						const Shades cloth = { rgb(212, 72, 108), rgb(172, 40, 88), rgb(128, 24, 76), rgb(88, 12, 64), rgb(56, 4, 48) };
						for (int x = 0; x < WIDTH; ++x)
						{
							const int across = x % 128;
							const int arch = (int)std::sqrt(std::max(0.0f, 44.0f * 44.0f - (float)((across - 64) * (across - 64))));
							for (int y = 0; y < 84; ++y)
							{
								uint32_t color = 0;
								if (y >= 44)			// The balustrade, with a curtain hanging over it
								{
									const int down = y - 44;
									const int fold = 14 + (int)(std::sin((float)(across % 32) / 32.0f * 3.1416f) * 14.0f);
									color = (down < 2) ? dim.mLight : (down < 5) ? dim.mMiddle : (down < 5 + fold) ? ((down >= 3 + fold) ? dim.mBright : ((across % 8) < 3) ? cloth.mBright : ((across % 8) < 6) ? cloth.mMiddle : cloth.mDark) : ((across % 16) < 2) ? dim.mDark : dim.mDeep;
								}
								else if (across < 8 || across > 120)
									color = (across == 0 || across == 121) ? dim.mLight : (across < 4 || across > 124) ? dim.mBright : dim.mMiddle;
								else if (y < 40 && y < 46 - arch)
									color = (y > 43 - arch) ? dim.mBright : 0;
								if (color != 0)
									canvas.set(x, y, color);
							}
							if (across == 64)
							{
								column(canvas, x, 34, 44, 2, PEARL);
								disc(canvas, x, 29, 3, 5, { rgb(255, 255, 224), rgb(255, 240, 144), rgb(255, 208, 72), rgb(255, 152, 48), rgb(240, 96, 40) });
							}
						}
						layer.mY = 172;
						layer.mSpeed = 92;
						break;
					}
				}
				return layer;
			}
		}

		Picture paintDecor(int kind, bool isBox)  { return isBox ? paintBoxDecor(kind) : paintGardenDecor(kind); }
		Layer paintLayer(int index, bool isBox)  { return isBox ? paintBoxLayer(index) : paintGardenLayer(index); }
	}
}

#endif
