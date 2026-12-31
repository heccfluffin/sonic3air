/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSPineZone.h"
#include "oxygen/platform/3ds/N3DSZonePainter.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>


namespace n3ds
{
	namespace pinezone
	{
		using snowzone::Canvas;
		using snowzone::Dice;
		using snowzone::Layer;
		using snowzone::Picture;

		namespace
		{
			// A color like the Mega Drive can show it: eight steps each
			uint32_t md(int r, int g, int b)  { return snowzone::rgb(r * 255 / 7, g * 255 / 7, b * 255 / 7); }

			// ----- The land -----

			// 1 to 4 and 9: snow, from the light to the shade. 11 and 5 to 8: the rocks. The last four change all the time on their own: only for what twinkles
			const uint16_t FOREST_COLORS[16] = { 0x000, 0xeee, 0xece, 0xe8c, 0xc6a, 0xa6c, 0x84a, 0x628, 0x204, 0xc64, 0x426, 0xe2c, 0x0e8, 0x2ea, 0xe62, 0xe40 };
			const uint16_t CAVE_COLORS[16] =   { 0x000, 0xeee, 0xeec, 0xec8, 0xe84, 0xe86, 0xc42, 0x820, 0x400, 0xe6a, 0x620, 0xe4a, 0x0e8, 0x2ea, 0xe62, 0xe40 };

			// The same deep down in the ground: that's where the light doesn't get to
			const uint16_t DARK_FOREST_COLORS[16] = { 0x000, 0xecc, 0xe8a, 0xc68, 0xa48, 0xa46, 0x824, 0x602, 0x202, 0xa44, 0x402, 0xa0a, 0x446, 0x446, 0xa42, 0xa42 };
			const uint16_t DARK_CAVE_COLORS[16] =   { 0x000, 0xeca, 0xea6, 0xe84, 0xc62, 0xc62, 0xa20, 0x600, 0x200, 0xa26, 0x400, 0xa26, 0xa42, 0xa42, 0xa42, 0xa42 };

			const int TEXTURE = 64;

			// How much there's space for: less and less of the snow, and of the rocks
			const int SMALL = 3;

			// Rocks as in Sonic 3's own ice: cut like gems, the same on both sides, with the light on top and checkers in the deepest gaps
// The rocks are cut like glass: each face is a small ramp of colors along its edges, only a few of them are bright, and in the gaps it's nearly black, with a glowing rim
			// This is one round of it, with the numbers of the colors
			const char* const ROCKS =
				"2777777788aa78777778aa887777777117777777787777788777787777777772"
				"62277777788ab787778ba8877777711551177777778777788777878777777226"
				"6622287777788bb87bb887777771115555111777787867788777787777722266"
				"66662227777788bbbb8877777111555555551117778767788777878772226666"
				"5566662227777788887777711155553333555511187867788777787222666655"
				"5555666622277778877771115555333333335555111767788777822266665555"
				"5555556666222777777111555533332233333355551117788772226666555533"
				"8555555566662227711155553333222233333333555511188222666655553338"
				"8885555555666622115555333322223333333333335555112266665555333888"
				"8888855555556222111533332222333223333333333351112226555533388888"
				"8888888555522235211113222233322222233333333111233222253338888888"
				"8888888882225556222211123332222222222333311133353333222888888888"
				"8888888888855556322222133222221111222223313333355333388888888888"
				"888888888885555632222232222211111111222223333335533338888888888a"
				"a8a88888888655563222333222111111111111222555333553335888888888a8"
				"8a8a8888888666673233333211111111111111112555555653555888888a8a8a"
				"a8a8a8a888266667333333311111111111111111155555565555538888a8a8aa"
				"aaaa8a8a86266667533333322222222222222222255555566555536a8a8a8aaa"
				"aaaaa8a8a62666675333355666666666777777666555555665555368a8aaaaaa"
				"aaaaaaaa86276667533555566666666666666666666655566556636a8aaaaaaa"
				"aaaaaaaaa627777a555555566666662366666666666666676666636aaaaaaaaa"
				"aaaaaaaa7627777a655555566666622336555555566666677666636aaaaaaaaa"
				"aaaaa7a7a627777a6555655556662223333555555666666776667367a7aaaaaa"
				"aa7a7a7a7627777a656657755551111333355556677666677677636a7a7a7aaa"
				"a7a7a7a7662aa77a665577775551111333355666777776677766a366a7a7a7a7"
				"7a7a7a66622a8aaa7557877777555553333366777777877aa66a8336667a7a7a"
				"a7a7a66228a8aaa85aa87877777555333366677778787aa86aa8a8a33667a7a7"
				"7a76622a8a8aaa8888aa878777777553366777778787aa8888aa8a8aa3366a7a"
				"a6622aa8a8aa88788788aa78787777556677777878aa88788788aaa8a8a32667"
				"6222aa8a8aa8877887788aa787877777777777878aa8877887788aaa8a8a2226"
				"22a8a8aaa88777788777788aa87877777778787aa88777788777788aa8a8aa22"
				"aaaa8aaa8877777887777788aa878777777787aa8877777887777788aa8a8aaa"
				"aaa8aa88777777711777777788aa78777778aa81177777788777777118aaa8aa"
				"aa8ba8877777711551177777788ab787778ba8111177777887777711118aba8a"
				"abb88777777111555511187777788bb87bb88211331877788778713311288bb8"
				"bb8877777111555555551117777788bbbb8822216331177887711335122288bb"
				"8877777111555533335555111777778888732221653311788711335512223788"
				"8777711155553333333355551117777887333222653233188133235522233378"
				"7771115555333322333333555511177775333222653223355332235522233357"
				"7111555533332222333333335555111755333222653223355222235522233355"
				"1155553333222233333333333355551155333322653223355222235522333355"
				"1115333322223332233333333333511155533322653223355222235522333555"
				"2111132222333222222333333331112355533332653323355222335523333555"
				"2222111233322222222223333111333555553332655322355222355523335555"
				"3222221332222211112222233133333565553336655322555622355553335556"
				"3222223222221111111122222333333565555336655325555662355553355556"
				"3222333222111111111111222555333566555333665325555662355533355566"
				"3233333211111111111111112555555656551133665355255266355533115565"
				"3333333111111111111111111555555665553113665552255226655531135556"
				"5333333222222222222222222555555686655311665532266223665511355667"
				"5333355666666666777777666555555678665531155532266223666113556678"
				"5335555666666666666666666666555687866553115532266223561135566787"
				"5555555666666623666666666666666778786655331553266235513355667878"
				"6555555666666223365555555666666777878665533153266235133556678787"
				"6555655556662223333555555666666777787866553313266231335566787877"
				"6566577555511113333555566776666777778786655331266213355667878777"
				"6655777755511113333556667777766777777878665533166133556678787777"
				"7557877777555553333366777777877a77777787666553366335566687877777"
				"5aa87877777555333366677778787aa877777778666655366355666678777777"
				"88aa878777777553366777778787aa8877777777766665588556666787777777"
				"8788aa78787777556677777878aa887877777777776666588566667777777777"
				"87788aa787877777777777878aa8877877777777777666688666677777777777"
				"8777788aa87877777778787aa887777877777777777766688666777777777777"
				"87777788aa878777777787aa8877777877777777777776688667778777777777";

			// Deep inside, there are rows of small diamonds instead, with the other colors
			const int DEEP = 32;
			const char* const DIAMONDS =
				"aaaaaaa88aaaaaaaaaaaaaa887777777"
				"aaaaaa8158aaaaaaaaaaaa8368777777"
				"aaaaa811558aaaaaaaaaa83366877777"
				"aaaa81135558aaaaaaaa833566687777"
				"aaa8213355558aaaaaa8335566668777"
				"aa811233555558aaaa83355566666877"
				"a81133235555558aa833555566666687"
				"81133332555555588335555566666668"
				"85555555277777788666666677777778"
				"78555555727777857866666677777787"
				"77855555777778557786666677777877"
				"77785555777785567778666677778777"
				"77778555777855667777866677787777"
				"77777855778556667777786677877777"
				"77777785785566667777778678777777"
				"77777778855666667777777887777777"
				"aaaaaaa887777777aaaaaaa88aaaaaaa"
				"aaaaaa8368777777aaaaaa8158aaaaaa"
				"aaaaa83366877777aaaaa811558aaaaa"
				"aaaa833566687777aaaa81135558aaaa"
				"aaa8335566668777aaa8213355558aaa"
				"aa83355566666877aa811233555558aa"
				"a833555566666687a81133235555558a"
				"83355555666666688113333255555558"
				"86666666777777788555555527777778"
				"78666666777777877855555572777785"
				"77866666777778777785555577777855"
				"77786666777787777778555577778556"
				"77778666777877777777855577785566"
				"77777866778777777777785577855666"
				"77777786787777777777778578556666"
				"77777778877777777777777885566666";

			uint8_t getDigit(char digit)  { return (uint8_t)((digit >= 'a') ? (digit - 'a' + 10) : (digit - '0')); }

			std::vector<uint8_t> paintRocks(int simple)
			{
				const int scale = (simple >= SMALL) ? 2 : 1;
				std::vector<uint8_t> texture((size_t)(TEXTURE * TEXTURE));
				for (int y = 0; y < TEXTURE; ++y)
				{
					for (int x = 0; x < TEXTURE; ++x)
						texture[(size_t)(y * TEXTURE + x)] = getDigit(ROCKS[((y * scale) & (TEXTURE - 1)) * TEXTURE + ((x * scale) & (TEXTURE - 1))]);
				}
				return texture;
			}

			// How deep the snow goes: it hangs over the rocks in round flaps, and the shade in it is all lines from the top down
			struct Flap { int mX, mHalf, mDepth; };
			int getFlaps(int x, bool isCave)
			{
				static const Flap FOREST[] = { { 7, 9, 22 }, { 23, 9, 17 } };
				static const Flap CAVE[] = { { 8, 9, 13 }, { 24, 9, 10 } };
				float deepest = isCave ? 7.0f : 12.0f;
				const float least = deepest;
				for (int k = 0; k < 2; ++k)
				{
					const Flap& flap = isCave ? CAVE[k] : FOREST[k];
					const int distance = std::abs(((x - flap.mX + 48) & 31) - 16);
					if (distance < flap.mHalf)
					{
						const float across = (float)distance / (float)flap.mHalf;
						deepest = std::max(deepest, least + ((float)flap.mDepth - least) * std::sqrt(1.0f - across * across));
					}
				}
				return (int)(deepest + 0.5f);
			}
			const int8_t STREAKS[32] = { 0, 2, 5, 3, 1, 0, 1, 4, 2, 0, 3, 6, 4, 1, 0, 2, 1, 5, 2, 0, 1, 3, 1, 0, 4, 6, 3, 1, 2, 0, 1, 3 };

			uint8_t getSnowColor(int x, int fromTop, int depth, bool isCave)
			{
				// Nearly all of it is plain white. Only its lower end is in the shade, in short strokes
				const int left = depth - fromTop;
				const int streak = STREAKS[x & 31] * (isCave ? 1 : 2) / 3;
				if (left <= 1 + streak / 3)
					return (left <= 1 && (x & 3) == 1) ? 5 : 3;
				if (left <= 3 + streak)
					return 2;
				if (fromTop == 0 && STREAKS[(x >> 1) & 31] >= 4)
					return 3;
				return 1;
			}
		}

		const uint16_t* getColors(bool isCave, bool isDark)
		{
			return isDark ? (isCave ? DARK_CAVE_COLORS : DARK_FOREST_COLORS) : (isCave ? CAVE_COLORS : FOREST_COLORS);
		}

		std::vector<uint8_t> paintTexture(bool isCave, int simple)
		{
			(void)isCave;
			return paintRocks(simple);
		}

		// One pixel of the land, by how far it is to the open air
		uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isDeep, bool isCave, int simple, const std::vector<uint8_t>& texture)
		{
			if (isDeep)
				return getDigit(DIAMONDS[(y & (DEEP - 1)) * DEEP + (x & (DEEP - 1))]);
			const int place = (simple == 2 || simple >= 4) ? (x & 15) : x;
			const int snow = getFlaps(place, isCave);
			if (fromTop < snow)
				return getSnowColor(place, fromTop, snow, isCave);
			if (fromSide == 0)
				return 8;
			// Its shadow
			const int deep = fromTop - snow;
			(void)fromBottom;
			if (fromSide <= 2)
				return isLeftSide ? 3 : 7;
			const uint8_t color = texture[(size_t)((y & (TEXTURE - 1)) * TEXTURE + (x & (TEXTURE - 1)))];
			// Under the snow, there's a fringe: small icicles with the dark between them
			if (simple < 4)
			{
				static const uint8_t FRINGE[16] = { 6, 2, 5, 1, 3, 6, 4, 2, 7, 3, 1, 5, 2, 6, 4, 1 };
				const int length = FRINGE[place & 15];
				if (deep < length)
					return (length - deep <= 1) ? 3 : (deep < 2) ? 2 : ((place & 1) != 0) ? 2 : 3;
				if (deep < 8)
					return (deep < 5) ? 7 : (color == 1) ? 3 : (color == 11 || color == 2 || color == 3 || color == 5) ? 6 : (color < 7) ? 7 : color;
			}
			return (deep <= 1) ? 7 : color;
		}

		// The ones to jump through from below: a log with snow on it, or a sheet of ice
		uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isCave)
		{
			const int snow = isCave ? 5 : (6 + (getFlaps(x, false) - 12) / 4);
			if (fromTop < snow)
				return getSnowColor(x, fromTop + (isCave ? 0 : 2), snow + (isCave ? 0 : 2), true);
			const int down = fromTop - snow;
			{
				const int thick = isCave ? 9 : (17 - snow);
				if (down < thick)
				{
					if (fromSide == 0 || down == thick - 1)
						return 8;
					// Faces, one leaning to the left and one to the right
					const int across = std::abs(((x & 31) << 1) - 31) / 2, slope = down * 3 / 2;
					return (across > 14) ? 8 : (across < slope - 5) ? 7 : (across < slope) ? 6 : (across == slope || down == 0) ? 1 : (across < slope + 3) ? 2 : (across < slope + 6) ? 3 : 5;
				}
				return isCave ? getHangingColor(x, down - thick, true) : 0;
			}		}

		// Icicles: in groups, not everywhere
		uint8_t getHangingColor(int x, int down, bool isCave)
		{
			struct Icicle { int mX, mHalf, mLength; };
			static const Icicle FOREST[] = { { 9, 3, 15 }, { 15, 2, 8 }, { 41, 2, 7 }, { 46, 3, 12 }, { 51, 2, 5 } };
			static const Icicle CAVE[] = { { 5, 2, 9 }, { 11, 4, 24 }, { 18, 2, 13 }, { 37, 3, 17 }, { 43, 2, 8 }, { 55, 2, 11 } };
			const int position = x & 63;
			{
				// The lower ends of the gems stick out
				const int across = std::abs((((x + 8) & 31) << 1) - 31) / 2;
				const int left = 8 - across * 9 / 16 - down;
				if (left >= 0)
					return (left == 0) ? 8 : (left == 1 && across < 5) ? 11 : (left <= 2) ? (((x + down) & 1) ? 8 : 7) : (down == 0) ? 5 : (left <= 4) ? 7 : 6;
			}
			for (int k = 0; k < (isCave ? 6 : 5); ++k)
			{
				const Icicle& icicle = isCave ? CAVE[k] : FOREST[k];
				const int distance = position - icicle.mX;
				if (std::abs(distance) > icicle.mHalf || down >= icicle.mLength)
					continue;
				const float wide = (float)icicle.mHalf * (1.0f - (float)down / (float)icicle.mLength) + 0.35f;
				if (std::abs((float)distance) > wide)
					continue;
				// Light from the left, and a dark edge on the right
				if ((float)distance + 1.0f > wide)
					return 9;
				if ((float)distance - 1.0f < -wide)
					return 1;
				return (distance < 0) ? 2 : (down < 3) ? 4 : 3;
			}
			return 0;
		}

		// ----- What stands around -----

		namespace
		{
			struct TreeColors
			{
				uint32_t mLine, mDark, mMiddle, mLight, mSnow, mSnowLight, mSnowShade, mSnowDark, mTrunk, mTrunkLight;
			};
			const TreeColors& getNearTree()
			{
				static const TreeColors COLORS = { md(0, 1, 1), md(0, 2, 1), md(0, 4, 1), md(1, 6, 1), md(7, 7, 7), md(6, 7, 7), md(4, 5, 7), md(3, 3, 6), md(3, 1, 0), md(6, 3, 1) };
				return COLORS;
			}

			// A pine tree: skirts of branches, one above the other, each of them made of tips that point down and outwards, with snow lying on it
			void drawPine(Canvas& canvas, int middle, int bottom, int height, int halfWidth, int tiers, const TreeColors& colors, uint32_t seed, bool isFar)
			{
				Dice dice(seed);
				const int trunk = std::max(height / 10, 3);
				const int trunkWidth = std::max(halfWidth / 7, 1);
				for (int y = bottom - trunk - 8; y < bottom; ++y)
				{
					for (int x = -trunkWidth; x <= trunkWidth; ++x)
						canvas.set(middle + x, y, (x == -trunkWidth || x == trunkWidth) ? colors.mLine : (x < 0) ? colors.mTrunkLight : colors.mTrunk);
				}
				const int top = bottom - height;
				const float foliage = (float)(height - trunk);
				for (int tier = tiers - 1; tier >= 0; --tier)
				{
					// The lower ones are behind the upper ones, and they get wider and higher
					const float from = std::pow((float)tier / (float)tiers, 1.15f), to = std::pow((float)(tier + 1) / (float)tiers, 1.15f);
					const float tierTop = (float)top + foliage * std::max(from - 0.13f, 0.0f);
					const float tierBottom = (float)top + foliage * to;
					const float wide = (float)halfWidth * (0.24f + 0.76f * to);
					const float tip = std::max(2.5f, std::min(wide / 2.9f, 9.5f));		// How wide a tip is
					const float shift = (float)dice.get(100) / 100.0f;
					const int reach = (int)(wide + 1.0f);
					// They come out of the trunk and fan out, so a tip further out leans further
					const auto getTip = [&](float place, int& outWhich)
					{
						const float number = std::abs(place + shift * tip * 0.6f) / tip;
						outWhich = (int)number + ((place < 0.0f) ? 50 : 0);
						return number - std::floor(number);
					};
					const auto getHeavy = [&](int which)  { return ((which * 13 + tier * 7 + (int)seed) % 5); };		// Not the same amount of snow on each of them
					for (int x = -reach; x <= reach; ++x)
					{
						const float side = (float)x / wide;
						const float across = std::abs(side);
						if (across > 1.0f)
							continue;
						int which = 0;
						const float inTip = getTip((float)x, which);
						const float tooth = (inTip < 0.6f) ? (inTip / 0.6f) : (1.0f - (inTip - 0.6f) / 0.4f);		// Longest a bit outwards
						const float sag = (1.0f - across * across) * 2.0f;
						const float lower = tierBottom - tip * 0.8f + tooth * tip * 1.05f + sag - across * tip * 0.3f + (float)((which * 7) % 3);
						const float upper = tierTop + std::pow(across, 1.15f) * (tierBottom - tierTop - tip * 0.95f);
						for (int y = (int)std::ceil(upper); y < (int)std::ceil(lower); ++y)
						{
							const float down = (float)y - upper, up = lower - (float)y;
							const float opened = 0.3f + 0.7f * std::min(std::max(((float)y - tierTop) / std::max(tierBottom - tierTop, 1.0f), 0.0f), 1.0f);
							int branch = 0;
							const float inBranch = getTip((float)x / opened, branch);
							const float round = 1.0f - (inBranch - 0.5f) * (inBranch - 0.5f) * 4.0f;
							const int heavy = getHeavy(branch);
							const float snowDepth = std::max(1.5f, (lower - upper) * (0.10f + 0.11f * (float)heavy) + round * tip * 0.45f - across * 1.5f - 1.0f);
							const bool isRight = (side > 0.16f);
							uint32_t color;
							if (down < snowDepth)
							{
								const float left = snowDepth - down;
								color = (left <= 1.0f) ? colors.mSnowDark : (left <= 2.2f + (isRight ? 1.6f : 0.0f)) ? colors.mSnowShade : isRight ? colors.mSnowLight : colors.mSnow;
								if (side > 0.62f && left > 1.0f)
									color = colors.mSnowShade;
							}
							else if (isFar)
								color = isRight ? colors.mDark : colors.mMiddle;
							else
							{
								// Needles: light on the upper side of each branch, dark where the next one begins
								const float under = down - snowDepth;
								const bool isNotch = (((y * 2 + x + branch * 3) & 3) == 0);
								if (inBranch < 0.13f || under < 1.0f)
									color = colors.mLine;
								else if (inBranch > (isNotch ? 0.62f : 0.76f))
									color = colors.mDark;
								else if (inBranch > (isNotch ? 0.42f : 0.28f) && inBranch < 0.56f && up > 2.0f && under > 2.0f)
									color = isRight ? colors.mMiddle : colors.mLight;
								else
									color = isRight ? colors.mDark : colors.mMiddle;
							}
							canvas.set(middle + x, y, color);
						}
						// A line around it, and the shadow on what's below
						if (!isFar)
						{
							const int end = (int)std::ceil(lower);
							canvas.set(middle + x, end, colors.mLine);
							for (int k = 1; k <= 2 && canvas.get(middle + x, end + k) != 0; ++k)
								canvas.set(middle + x, end + k, (tier < tiers - 1) ? colors.mDark : colors.mLine);
						}
					}
				}
			}

			// Snow that piled up: round lumps, one in front of the other
			struct Lump { int mX, mY, mRadius; };
			void drawLumps(Canvas& canvas, const Lump* lumps, int count, int bottom)
			{
				const uint32_t LINE = md(1, 2, 5);
				for (int k = 0; k < count; ++k)
				{
					const Lump& lump = lumps[k];
					for (int y = -lump.mRadius - 1; y <= lump.mRadius + 1; ++y)
					{
						for (int x = -lump.mRadius - 1; x <= lump.mRadius + 1; ++x)
						{
							const int distance = x * x + y * y;
							const int outer = (lump.mRadius + 1) * (lump.mRadius + 1);
							if (distance > outer || lump.mY + y >= bottom)
								continue;
							// The light comes from the upper left: what's outside of a circle that's moved there is in the shade
							const int away = (x + lump.mRadius / 4) * (x + lump.mRadius / 4) + (y + lump.mRadius / 3) * (y + lump.mRadius / 3);
							const int radius = lump.mRadius * lump.mRadius;
							const uint32_t color = (distance > radius + lump.mRadius / 2) ? ((x + y > 0) ? LINE : md(3, 5, 7)) : (away * 100 < radius * 62) ? md(7, 7, 7) : (away * 100 < radius * 98) ? md(5, 7, 7) : (away * 100 < radius * 145) ? md(4, 5, 7) : md(2, 4, 6);
							canvas.set(lump.mX + x, lump.mY + y, color);
						}
					}
				}
			}

			// Ice: a prism with a light, a middle and a dark face, and a tip cut into triangles
			struct IceColors { uint32_t mGlint, mLight, mMiddle, mDark, mLine; };
			void drawCrystal(Canvas& canvas, int middle, int bottom, float lean, int height, int halfWidth, const IceColors& colors)
			{
				const int tip = halfWidth * 5 / 2;
				for (int y = 0; y < height; ++y)
				{
					const int up = height - 1 - y;
					const float wide = (y < tip) ? ((float)y / (float)tip) : 1.0f;
					const float width = (float)halfWidth * wide;
					const int center = middle + (int)std::floor(lean * (float)up);
					for (int x = -(int)width - 1; x <= (int)width + 1; ++x)
					{
						const float across = (float)x / (float)halfWidth;
						if (std::abs((float)x) > width + 0.99f)
							continue;
						uint32_t color;
						if (std::abs((float)x) > width - 0.01f)
							color = colors.mLine;
						else if (y < tip)
						{
							// The edge in the tip goes from the point to the left, and the face behind it is the brightest one
							const float edge = -0.38f * wide;
							color = (across < edge) ? colors.mLight : (across < edge + 0.9f * wide * wide) ? colors.mMiddle : colors.mDark;
							if (across >= edge && across < edge + 0.22f * wide + 0.08f)
								color = colors.mGlint;
						}
						else
						{
							color = (across < -0.38f) ? colors.mLight : (across < 0.42f) ? colors.mMiddle : colors.mDark;
							// A cut across the middle one, and the light at the upper end of the left one
							const int slant = (y - tip) - (int)(across * (float)halfWidth);
							if (across >= -0.38f && across < 0.42f && ((slant > height / 5 && slant < height / 5 + halfWidth) || slant == height / 5 + halfWidth + 3))
								color = colors.mLight;
							if (across < -0.38f && slant < height / 4 + halfWidth)
								color = colors.mGlint;
							if (up < height / 6 && across > -0.38f)
								color = colors.mDark;
						}
						canvas.set(center + x, bottom - 1 - up, color);
					}
				}
			}

			void drawCluster(Canvas& canvas, int middle, int bottom, int size, const IceColors& colors, uint32_t seed)
			{
				Dice dice(seed);
				struct Part { float mLean; int mX, mHeight, mWidth; };
				const Part PARTS[] =
				{
					{ -0.62f, -size / 5, size * 60 / 100, size / 10 }, { 0.58f, size / 5, size * 56 / 100, size / 10 }, { 0.28f, size / 8, size * 80 / 100, size / 9 },
					{ -0.22f, -size / 8, size * 72 / 100, size / 9 }, { 0.04f, 0, size - 3, size / 8 }, { -0.42f, -size / 4, size * 32 / 100, size / 13 }, { 0.36f, size / 4, size * 28 / 100, size / 13 }
				};
				for (const Part& part : PARTS)
					drawCrystal(canvas, middle + part.mX, bottom, part.mLean, part.mHeight + dice.get(5), std::max(part.mWidth, 2), colors);
			}

			const IceColors& getIce(int which)
			{
				static const IceColors COLORS[3] =
				{
					{ md(7, 7, 7), md(4, 6, 7), md(2, 4, 7), md(1, 2, 5), md(0, 0, 3) },
					{ md(7, 7, 7), md(6, 5, 7), md(5, 3, 7), md(3, 1, 5), md(1, 0, 3) },
					{ md(7, 7, 7), md(4, 7, 6), md(1, 5, 5), md(0, 3, 4), md(0, 1, 2) }
				};
				return COLORS[which];
			}
		}

		Picture paintDecor(int kind, bool isCave)
		{
			Picture picture;
			Canvas canvas { picture, false };
			const uint32_t line = isCave ? md(0, 0, 2) : md(0, 0, 1);
			if (kind == snowzone::DRIFT)
			{
				// A bit of snow, blown against something. It ends where the land's own snow begins, so there's no line around it
				canvas.create(50, 16);
				for (int x = 0; x < 50; ++x)
				{
					static const int BUMPS[4][3] = { { 38, 11, 8 }, { 26, 12, 5 }, { 13, 12, 6 }, { 22, 9, 6 } };
					float high = 0.0f;
					for (const int (&bump)[3] : BUMPS)
					{
						const float across = (float)(x - bump[0]) / (float)bump[1];
						if (std::abs(across) < 1.0f)
							high = std::max(high, std::sqrt(1.0f - across * across) * (float)bump[2]);
					}
					const int top = 11 - (int)(high + 0.5f);
					for (int y = std::max(top, 0); y < 16 && high > 0.0f; ++y)
						canvas.set(x, y, (y == top) ? md(4, 5, 7) : (y >= 13) ? md(6, 7, 7) : md(7, 7, 7));
				}
				return picture;
			}
			if (!isCave)
			{
				const TreeColors& tree = getNearTree();
				switch (kind)
				{
					case 0:  canvas.create(104, 158);  drawPine(canvas, 52, 157, 152, 47, 6, tree, 3, false);  break;
					case 1:  canvas.create(82, 120);   drawPine(canvas, 41, 119, 114, 36, 5, tree, 8, false);  break;
					case 2:  canvas.create(60, 84);    drawPine(canvas, 30, 83, 78, 26, 4, tree, 5, false);  break;
					case 3:  canvas.create(42, 52);    drawPine(canvas, 21, 51, 47, 17, 3, tree, 4, false);  break;
					case 4:			// Slim and tall
						canvas.create(68, 152);
						drawPine(canvas, 34, 151, 146, 28, 7, tree, 12, false);
						break;
					case 5:			// Two of them, close together
						canvas.create(116, 126);
						drawPine(canvas, 74, 125, 119, 37, 5, tree, 21, false);
						drawPine(canvas, 30, 125, 74, 25, 4, tree, 22, false);
						break;
					case 6:			// A tree stump, with roots
					{
						canvas.create(44, 34);
						for (int y = 10; y < 33; ++y)
						{
							const int root = std::max(y - 24, 0);
							const int wide = 11 + root * root / 9;
							for (int x = -wide; x <= wide; ++x)
							{
								const float across = (float)x / (float)wide;
								uint32_t color = (across < -0.72f) ? md(3, 2, 2) : (across < -0.3f) ? md(5, 3, 2) : (across < 0.45f) ? md(3, 2, 2) : md(2, 1, 1);
								if (((x + 40) % 6) == (y / 7) % 3 && across > -0.8f)
									color = (across < -0.3f) ? md(3, 2, 2) : md(1, 0, 1);
								canvas.set(22 + x, y, color);
							}
						}
						for (int y = -4; y <= 4; ++y)			// The cut, with rings
						{
							for (int x = -11; x <= 11; ++x)
							{
								const int distance = x * x + y * y * 7;
								if (distance <= 125)
									canvas.set(22 + x, 11 + y, (distance > 98) ? md(3, 2, 2) : (distance > 62) ? md(6, 5, 4) : (distance > 42) ? md(5, 3, 2) : (distance > 10) ? md(6, 5, 4) : md(5, 3, 2));
							}
						}
						static const Lump LUMPS[] = { { 15, 8, 5 }, { 27, 9, 4 }, { 21, 7, 6 } };
						drawLumps(canvas, LUMPS, 3, 11);
						break;
					}
					case 7:
					{
						canvas.create(68, 26);
						static const Lump LUMPS[] = { { 12, 24, 9 }, { 55, 23, 10 }, { 24, 18, 13 }, { 43, 19, 12 }, { 33, 25, 9 }, { 17, 27, 7 }, { 50, 28, 7 } };
						drawLumps(canvas, LUMPS, 7, 25);
						break;
					}
					default:		// Somebody was here
					{
						canvas.create(48, 64);
						for (int k = 0; k < 10; ++k)			// Arms made of twigs
						{
							for (int thick = 0; thick < 2; ++thick)
							{
								canvas.set(13 - k, 28 - k / 2 + thick, thick ? md(2, 1, 1) : md(5, 3, 2));
								canvas.set(34 + k, 28 - k + thick, thick ? md(2, 1, 1) : md(5, 3, 2));
							}
							if (k > 6)
							{
								canvas.set(13 - k, 28 - k / 2 - (k - 6), md(5, 3, 2));
								canvas.set(34 + k, 28 - k + (k - 6) + 1, md(5, 3, 2));
							}
						}
						static const Lump LUMPS[] = { { 24, 49, 13 }, { 24, 30, 9 }, { 24, 15, 8 } };
						drawLumps(canvas, LUMPS, 3, 63);
						for (int x = -8; x <= 8; ++x)			// A red scarf
						{
							for (int y = 0; y < 4; ++y)
								canvas.set(24 + x, 21 + y + ((x * x > 30) ? -1 : 0), (y == 3) ? md(3, 0, 1) : (x < -3 && y < 2) ? md(7, 3, 2) : (x > 4) ? md(4, 0, 1) : md(6, 1, 1));
						}
						for (int y = 0; y < 11; ++y)
						{
							for (int x = 0; x < 4; ++x)
								canvas.set(28 + x + y / 4, 24 + y, (x == 3 || y == 10) ? md(3, 0, 1) : (y == 7) ? md(7, 6, 2) : md(6, 1, 1));
						}
						for (int side = -1; side <= 1; side += 2)
						{
							for (int k = 0; k < 6; ++k)
								canvas.set(24 + side * 3 + (k & 1), 11 + k / 2, (k == 0) ? md(5, 5, 6) : md(0, 0, 1));
							for (int k = 0; k < 4; ++k)
								canvas.set(24 + (k & 1), 30 + side * 4 + k / 2, md(0, 0, 1));
						}
						for (int k = 0; k < 7; ++k)				// The nose
						{
							canvas.set(24 + k, 15, (k < 5) ? md(7, 5, 1) : md(7, 3, 0));
							if (k < 5)
								canvas.set(24 + k, 16, md(7, 3, 0));
							if (k < 3)
								canvas.set(24 + k, 17, md(4, 1, 0));
						}
						break;
					}
				}
			}
			else
			{
				switch (kind)
				{
					case 0:  canvas.create(120, 108);  drawCluster(canvas, 60, 107, 98, getIce(0), 1);  break;
					case 1:  canvas.create(92, 80);    drawCluster(canvas, 46, 79, 70, getIce(1), 2);  break;
					case 2:  canvas.create(76, 62);    drawCluster(canvas, 38, 61, 52, getIce(2), 3);  break;
					case 3:  canvas.create(52, 42);    drawCluster(canvas, 26, 41, 33, getIce(0), 4);  break;
					case 4:  canvas.create(44, 36);    drawCluster(canvas, 22, 35, 27, getIce(1), 5);  break;
					case 5:			// One big one on its own
						canvas.create(58, 130);
						drawCrystal(canvas, 18, 129, 0.15f, 122, 13, getIce(0));
						drawCrystal(canvas, 38, 129, 0.12f, 44, 7, getIce(0));
						drawCrystal(canvas, 9, 129, -0.04f, 30, 5, getIce(0));
						break;
					case 6:			// A frozen waterfall that became a pillar, thin in the middle
						canvas.create(52, 114);
						for (int y = 1; y < 114; ++y)
						{
							const float down = (float)(y - 58) / 56.0f;
							const float wide = 7.0f + 14.0f * down * down;
							for (int x = -(int)wide; x <= (int)wide; ++x)
							{
								// Strands that run from the top to the bottom, each with its own light
								const float across = ((float)x / wide + 1.0f) * 2.5f;
								const float inStrand = across - std::floor(across);
								const int strand = std::min((int)across, 4);
								const IceColors& ice = getIce(0);
								uint32_t color = (inStrand < 0.25f) ? ice.mGlint : (inStrand < 0.6f) ? ice.mLight : (inStrand < 0.85f) ? ice.mMiddle : ice.mDark;
								if (strand >= 3)
									color = (inStrand < 0.3f) ? ice.mLight : (inStrand < 0.75f) ? ice.mMiddle : ice.mDark;
								if (((y + strand * 17) % 37) < 3 && inStrand > 0.25f)
									color = ice.mDark;
								canvas.set(26 + x, y, color);
							}
						}
						break;
					case 7:			// From the floor up
						canvas.create(62, 52);
						for (int k = 0; k < 4; ++k)
						{
							static const int PLACES[4][3] = { { 15, 34, 6 }, { 48, 28, 6 }, { 30, 48, 9 }, { 40, 18, 5 } };
							for (int y = 0; y < PLACES[k][1]; ++y)
							{
								const float wide = (float)PLACES[k][2] * (float)y / (float)PLACES[k][1] + 0.4f;
								for (int x = -(int)wide - 1; x <= (int)wide + 1; ++x)
								{
									const float across = (float)x / wide;
									const IceColors& ice = getIce(0);
									if (std::abs((float)x) <= wide + 1.0f)
										canvas.set(PLACES[k][0] + x, 52 - PLACES[k][1] + y, (std::abs(across) > 1.0f) ? ice.mLine : (across < -0.35f) ? ice.mGlint : (across < 0.1f) ? ice.mLight : (across < 0.55f) ? ice.mMiddle : ice.mDark);
								}
							}
						}
						break;
					default:		// A little pine tree, all of it ice
					{
						const IceColors& ice = getIce(0);
						const TreeColors iceTree = { ice.mLine, ice.mDark, ice.mMiddle, ice.mLight, md(7, 7, 7), md(6, 7, 7), md(4, 6, 7), md(2, 4, 7), ice.mDark, ice.mMiddle };
						canvas.create(60, 84);
						drawPine(canvas, 30, 83, 78, 26, 4, iceTree, 9, false);
						break;
					}
				}
			}
			canvas.outline(line);
			return picture;
		}

		// ----- The backgrounds -----

		namespace
		{
			const int WIDTH = 512;

			// From one color to the next one: a few single lines announce it, the way Sonic 3 does it
			void paintSky(Canvas& canvas, const uint32_t* colors, const int* heights, int count)
			{
				int y = 0;
				for (int k = 0; k < count; ++k)
				{
					for (int row = 0; row < heights[k]; ++row, ++y)
					{
						const int left = heights[k] - 1 - row;
						const bool isNext = (k + 1 < count && heights[k] >= 10 && (left == 1 || left == 2 || left == 5));
						for (int x = 0; x < WIDTH; ++x)
							canvas.set(x, y, colors[isNext ? (k + 1) : k]);
					}
				}
			}

			// Straight lines between points, as mountains need them. It starts over after the width
			struct Point { int mX, mY; };
			float getLine(const Point* points, int count, int x)
			{
				for (int k = 0; k < count; ++k)
				{
					const Point& from = points[k];
					Point to = points[(k + 1) % count];
					if (k + 1 == count)
						to.mX += WIDTH;
					const int here = (x < from.mX && k + 1 == count) ? (x + WIDTH) : x;
					if (here >= from.mX && here < to.mX)
						return (float)from.mY + (float)(to.mY - from.mY) * (float)(here - from.mX) / (float)(to.mX - from.mX);
				}
				return (float)points[0].mY;
			}

			void paintForestSky(Canvas& canvas)
			{
				// Right after the sun is gone
				const uint32_t SKY[] = { md(0, 0, 2), md(1, 0, 3), md(1, 0, 4), md(2, 1, 5), md(3, 1, 6), md(4, 2, 7), md(5, 3, 7) };
				static const int HEIGHTS[] = { 24, 26, 26, 26, 24, 24, 26 };
				canvas.create(WIDTH, 176);
				paintSky(canvas, SKY, HEIGHTS, 7);
				Dice dice(77);
				for (int k = 0; k < 70; ++k)
				{
					const int x = dice.get(WIDTH), y = dice.get(k < 50 ? 60 : 92);
					canvas.set(x, y, (k % 3 == 0) ? md(7, 7, 7) : md(4, 5, 7));
					for (int i = -1; i <= 1 && k % 12 == 0; i += 2)
					{
						canvas.set(x + i, y, md(3, 4, 7));
						canvas.set(x, y + i, md(3, 4, 7));
					}
				}
				// Northern lights: curtains, all made of upright strips
				for (int band = 0; band < 2; ++band)
				{
					for (int x = 0; x < WIDTH; ++x)
					{
						const float turn = 6.2831853f * (float)(x & ~1) / (float)WIDTH;
						const int y = 38 + band * 24 + (int)(std::sin(turn * 2.0f + (float)band * 2.0f) * 11.0f + std::sin(turn * 5.0f + (float)band) * 4.0f);
						const int strip = STREAKS[(x >> 1) & 31];
						const int length = 13 + strip * 2 + (int)(std::sin(turn * 3.0f + (float)band * 4.0f) * 7.0f);
						for (int k = 0; k < length; ++k)
						{
							const int up = length - k;			// From its lower end
							canvas.set(x, y - up, (up <= 2) ? md(4, 5, 7) : (up <= 5 + strip) ? md(2, 3, 7) : md(2, 2, 6));
						}
					}
				}
				// The moon
				const int RADIUS = 16;
				for (int y = -RADIUS; y <= RADIUS; ++y)
				{
					for (int x = -RADIUS; x <= RADIUS; ++x)
					{
						const int distance = x * x + y * y;
						if (distance > RADIUS * RADIUS + 8)
							continue;
						uint32_t color = ((x + 5) * (x + 5) + (y + 5) * (y + 5) < 260) ? md(7, 7, 7) : ((x + 3) * (x + 3) + (y + 3) * (y + 3) < 265) ? md(6, 6, 7) : md(4, 4, 7);
						static const int CRATERS[][3] = { { -4, -6, 4 }, { 5, 4, 5 }, { -7, 5, 3 }, { 7, -6, 2 } };
						for (const auto& crater : CRATERS)
						{
							const int inside = (x - crater[0]) * (x - crater[0]) + (y - crater[1]) * (y - crater[1]);
							if (inside <= crater[2] * crater[2])
								color = (x - crater[0] + y - crater[1] < -crater[2] / 2) ? md(4, 4, 7) : md(6, 5, 7);
						}
						canvas.set(392 + x, 36 + y, color);
					}
				}
			}

			void paintMountains(Canvas& canvas)
			{
				canvas.create(WIDTH, 104);
				struct Mountain { int mX, mTop, mLeft, mRight; };		// Where its top is, and where its foot begins and ends
				static const Mountain MOUNTAINS[] = { { 40, 34, -40, 118 }, { 214, 26, 126, 300 }, { 470, 38, 394, 552 }, { 132, 46, 74, 196 }, { 372, 14, 270, 462 }, { 292, 52, 238, 346 }, { 440, 58, 402, 486 }, { 10, 62, -28, 52 } };
				int number = 0;
				for (const Mountain& mountain : MOUNTAINS)
				{
					++number;
					for (int x = mountain.mLeft; x <= mountain.mRight; ++x)
					{
						// Both slopes are a bit crooked, and the edge in the middle runs down in a zigzag
						const bool isLeft = (x < mountain.mX);
						const float along = isLeft ? (float)(mountain.mX - x) / (float)(mountain.mX - mountain.mLeft) : (float)(x - mountain.mX) / (float)(mountain.mRight - mountain.mX);
						const float bend = along + ((along > 0.28f && along < 0.5f) ? (along - 0.28f) * 0.35f : (along >= 0.5f && along < 0.72f) ? (0.72f - along) * 0.35f : 0.0f);
						static const int8_t STEPS[8] = { 0, 3, 5, 1, 4, 7, 2, 5 };			// Not a pyramid, but cliffs
						const int top = mountain.mTop + (int)(bend * (float)(104 - mountain.mTop)) + (int)((float)STEPS[(std::abs(x - mountain.mX) / 5 + number) & 7] * std::min(along * 6.0f, 1.0f)) - 2;
						for (int y = top; y < 104; ++y)
						{
							// The light comes from the left, and everything's cut into upright faces, wider ones and narrow ones
							static const int8_t CUTS[32] = { 1, 1, 0, 2, 2, 2, 0, 1, 1, 1, 1, 3, 3, 0, 1, 2, 2, 0, 0, 1, 1, 1, 3, 2, 2, 1, 1, 0, 3, 3, 2, 1 };
							const int down = y - mountain.mTop;
							const int edge = mountain.mX + down / 6 + (((down / 9) & 1) ? 2 : -1);
							const bool isLit = (x < edge);
							const int cut = CUTS[((x + 600) / 2 + number * 11 + (((y + number * 5) / 27) & 1) * 3) & 31];
							const int snow = 5 + (104 - mountain.mTop) / 7 + cut * 10 + (((x + number * 7) / 14) & 1) * 9 - (int)(along * 20.0f);
							uint32_t color;
							if (y - top < snow && cut != (isLit ? 3 : 0))
								color = isLit ? ((cut == 0 && y - top > 3) ? md(6, 5, 7) : md(7, 7, 7)) : (cut == 1) ? md(5, 4, 7) : md(6, 5, 7);
							else
								color = isLit ? ((cut <= 1) ? md(5, 2, 7) : (cut == 2) ? md(4, 1, 6) : md(3, 0, 5)) : ((cut <= 1) ? md(3, 0, 5) : md(2, 0, 4));
							if (y > 92 && (((x + y) & 1) != 0 || y > 97))			// Haze
								color = md(4, 2, 6);
							canvas.set(x, y, color);
						}
					}
				}
			}

			void paintForestRow(Canvas& canvas, bool isNear)
			{
				const TreeColors FAR_TREE = { md(2, 0, 4), md(2, 1, 5), md(3, 1, 5), md(3, 2, 6), md(6, 5, 7), md(5, 4, 7), md(4, 3, 7), md(3, 2, 6), md(1, 0, 3), md(2, 1, 4) };
				const TreeColors NEAR_TREE = { md(0, 0, 2), md(1, 0, 3), md(1, 1, 4), md(1, 2, 5), md(5, 5, 7), md(4, 4, 7), md(3, 3, 6), md(2, 1, 5), md(0, 0, 2), md(1, 0, 3) };
				const TreeColors& colors = isNear ? NEAR_TREE : FAR_TREE;
				canvas.create(WIDTH, isNear ? 120 : 92);
				Dice dice(isNear ? 5 : 9);
				const int step = isNear ? 37 : 21, bottom = canvas.mPicture.mHeight;
				for (int row = 0; row < 2; ++row)
				{
					for (int x = (row == 0) ? 0 : step / 2; x < WIDTH - step / 2; x += step)
					{
						const int height = isNear ? dice.between(62, 102) : dice.between(38, 70);
						drawPine(canvas, x + dice.get(9) - 4, bottom - 8 + row * 4, height, height * 30 / 100, isNear ? 5 : 4, colors, (uint32_t)(x + row * 1000), !isNear);
					}
				}
				// Snow on the ground, in soft hills, one behind the other
				for (int hill = 0; hill < 2; ++hill)
				{
					for (int x = 0; x < WIDTH; ++x)
					{
						const float turn = 6.2831853f * (float)x / (float)WIDTH;
						const int up = (hill == 0 ? 13 : 7) + (int)std::lround(std::sin(turn * (hill == 0 ? 4.0f : 3.0f) + (isNear ? 1.0f : 3.0f) + (float)hill * 2.0f) * 4.0f + std::sin(turn * 9.0f + (float)hill) * 1.4f);
						for (int y = 0; y < up; ++y)
						{
							const int down = up - 1 - y;
							canvas.set(x, bottom - 1 - y, (down < 2) ? colors.mSnow : (down < 4 + STREAKS[(x / 3) & 31] / 2) ? colors.mSnowLight : colors.mSnowShade);
						}
					}
				}
			}

			void paintCaveBack(Canvas& canvas)
			{
				const uint32_t DEEP[] = { md(0, 0, 1), md(0, 0, 2), md(0, 1, 3), md(0, 2, 4), md(1, 3, 5), md(0, 2, 4), md(0, 1, 3), md(0, 0, 2) };
				static const int HEIGHTS[] = { 22, 30, 32, 28, 36, 28, 32, 48 };
				canvas.create(WIDTH, 256);
				paintSky(canvas, DEEP, HEIGHTS, 8);
				// Far away, there's a lake that never melts, and the light from outside lies on it
				struct Shine { int mX, mY, mHalf; };
				static const Shine SHINES[] = { { 60, 122, 40 }, { 86, 128, 26 }, { 44, 136, 22 }, { 180, 118, 30 }, { 200, 126, 18 }, { 268, 132, 48 }, { 300, 140, 28 }, { 252, 146, 20 }, { 372, 120, 34 }, { 396, 128, 22 }, { 460, 134, 32 }, { 440, 142, 18 } };
				for (const Shine& shine : SHINES)
				{
					for (int y = -3; y <= 3; ++y)
					{
						const int half = shine.mHalf * (4 - std::abs(y)) / 4 - ((y & 1) ? 4 : 0);
						for (int x = -half; x <= half; ++x)
							canvas.set(shine.mX + x + y * 3, shine.mY + y, (std::abs(y) < 2 && std::abs(x) < half / 2) ? md(4, 6, 7) : md(2, 5, 6));
					}
				}
			}

			// Walls of ice with holes to look through: a floor, a roof, and pillars that grew together
			void paintCaveWalls(Canvas& canvas, bool isNear)
			{
				canvas.create(WIDTH, 256);
				const uint32_t EDGE = isNear ? md(3, 4, 7) : md(1, 4, 5);
				const uint32_t FACES[4] = { isNear ? md(1, 1, 3) : md(0, 2, 4), isNear ? md(1, 0, 3) : md(0, 1, 4), isNear ? md(0, 0, 3) : md(0, 1, 3), isNear ? md(0, 0, 2) : md(0, 1, 3) };
				static const Point NEAR_ROOF[] = { { 0, 60 }, { 44, 78 }, { 74, 152 }, { 96, 256 }, { 128, 256 }, { 150, 140 }, { 178, 66 }, { 226, 44 }, { 274, 54 }, { 312, 84 }, { 338, 160 }, { 352, 256 }, { 380, 256 }, { 398, 150 }, { 424, 72 }, { 470, 48 } };
				static const Point NEAR_FLOOR[] = { { 0, 232 }, { 52, 226 }, { 78, 178 }, { 96, 100 }, { 128, 100 }, { 152, 190 }, { 190, 228 }, { 250, 236 }, { 306, 224 }, { 334, 182 }, { 352, 100 }, { 380, 100 }, { 402, 188 }, { 438, 230 } };
				static const Point FAR_ROOF[] = { { 0, 256 }, { 26, 256 }, { 44, 128 }, { 78, 82 }, { 124, 74 }, { 158, 94 }, { 182, 160 }, { 196, 256 }, { 214, 256 }, { 232, 130 }, { 262, 80 }, { 306, 68 }, { 348, 86 }, { 374, 142 }, { 388, 256 }, { 410, 256 }, { 430, 132 }, { 458, 84 }, { 488, 104 } };
				static const Point FAR_FLOOR[] = { { 0, 90 }, { 26, 90 }, { 50, 172 }, { 90, 196 }, { 140, 192 }, { 176, 168 }, { 196, 90 }, { 214, 90 }, { 240, 176 }, { 286, 200 }, { 338, 190 }, { 370, 164 }, { 388, 90 }, { 410, 90 }, { 436, 178 }, { 474, 194 } };
				for (int x = 0; x < WIDTH; ++x)
				{
					const float roof = isNear ? getLine(NEAR_ROOF, 16, x) : getLine(FAR_ROOF, 19, x), floor = isNear ? getLine(NEAR_FLOOR, 14, x) : getLine(FAR_FLOOR, 16, x);
					for (int y = 0; y < 256; ++y)
					{
						const float inside = std::max(roof - (float)y, (float)y - floor);
						if (inside < 0.0f)
							continue;
						// Long faces, as if it had been split with an axe: tall diamonds, and each has a side in the light and one in the dark
						const int first = x + y / 2, second = x - y / 2 + 2 * WIDTH;
						const bool isLit = ((first & 31) + (second & 31) < 32);
						const int kind = (((first >> 5) & 15) * 5 + ((second >> 5) & 15) * 3) % 7;
						uint32_t color = (kind >= 5) ? FACES[2] : FACES[(size_t)((isLit ? 0 : 2) + ((kind < 2) ? 1 : 0))];		// And some have none
						if (inside < 1.6f)
							color = EDGE;
						else if (inside < 5.0f)
							color = FACES[0];
						canvas.set(x, y, color);
					}
					// Icicles
					if (roof < 130.0f)
					{
						for (int k = 0; k < 40; ++k)
						{
							const uint8_t hanging = getHangingColor(x, k * 4 / (isNear ? 5 : 3), true);
							if (hanging == 0)
								break;
							canvas.set(x, (int)roof + k, (hanging <= 2) ? EDGE : FACES[(hanging == 9) ? 2 : 0]);
						}
					}
				}
			}

			void paintCaveCrystals(Canvas& canvas)
			{
				// They shine by themselves
				canvas.create(WIDTH, 92);
				Dice dice(31);
				const IceColors blue = { md(5, 7, 7), md(2, 4, 7), md(1, 3, 6), md(0, 1, 4), md(0, 0, 2) };
				const IceColors violet = { md(7, 6, 7), md(5, 3, 7), md(3, 2, 6), md(2, 1, 4), md(1, 0, 2) };
				for (int k = 0; k < 9; ++k)
					drawCluster(canvas, k * 57 + dice.get(20), 91, dice.between(34, 78), (k % 3 == 1) ? violet : blue, (uint32_t)k + 50);
				for (int x = 0; x < WIDTH; ++x)
				{
					const float turn = 6.2831853f * (float)x / (float)WIDTH;
					const int up = 8 + (int)std::lround(std::sin(turn * 3.0f) * 3.0f + std::sin(turn * 8.0f + 1.0f) * 2.0f);
					for (int y = 0; y < up; ++y)
					{
						const int down = up - 1 - y;
						canvas.set(x, 91 - y, (down < 1) ? md(5, 7, 7) : (down < 3) ? md(3, 5, 7) : (down < 4 + STREAKS[x & 31] / 2) ? md(1, 3, 6) : md(0, 1, 4));
					}
				}
			}
		}

		Layer paintLayer(int index, bool isCave)
		{
			static const int PLACES[2][4] = { { 0, 88, 116, 136 }, { 0, 0, 0, 164 } };
			static const int SPEEDS[2][4] = { { 6, 20, 44, 76 }, { 8, 26, 52, 92 } };
			Layer layer;
			Canvas canvas { layer.mPicture, true };
			if (index == 0)
				isCave ? paintCaveBack(canvas) : paintForestSky(canvas);
			else if (isCave)
				(index == 3) ? paintCaveCrystals(canvas) : paintCaveWalls(canvas, index == 2);
			else
				(index == 1) ? paintMountains(canvas) : paintForestRow(canvas, index == 3);
			layer.mY = PLACES[isCave ? 1 : 0][index];
			layer.mSpeed = SPEEDS[isCave ? 1 : 0][index];
			return layer;
		}

		// ----- Ziplines and ski lifts -----

		Picture paintCable(int down)
		{
			Picture picture;
			Canvas canvas { picture, false };
			const int height = std::abs(down);
			canvas.create(16, height + 3);
			for (int x = 0; x < 16; ++x)
			{
				const int from = (x * height + 8) / 16, to = std::max(((x + 1) * height + 8) / 16, from + 1);
				for (int k = from; k < to; ++k)
				{
					const int y = (down >= 0) ? k : (height - k);
					// Twisted steel, so there's a pattern in it
					canvas.set(x, y, ((x + y) & 3) == 0 ? md(7, 7, 7) : md(4, 5, 6));
					canvas.set(x, y + 1, md(1, 1, 3));
				}
			}
			return picture;
		}

		Picture paintRidePart(RidePart part, int& outX, int& outY)
		{
			Picture picture;
			Canvas canvas { picture, false };
			const uint32_t LINE = md(0, 0, 1);
			const uint32_t STEEL[4] = { md(6, 7, 7), md(4, 5, 6), md(3, 3, 5), md(1, 1, 3) };
			const uint32_t WOOD[4] = { md(6, 4, 3), md(5, 3, 2), md(3, 2, 2), md(2, 1, 1) };
			const uint32_t HOLLOW[4] = { md(3, 3, 5), md(1, 1, 3), md(1, 1, 3), md(1, 1, 3) };		// The hollow in the middle of the head
			const uint32_t RED[4] = { md(7, 4, 3), md(6, 1, 1), md(4, 0, 1), md(2, 0, 1) };
			const auto box = [&](int fromX, int fromY, int width, int height, const uint32_t (&colors)[4])
			{
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const bool isEdge = (x == 0 || y == 0 || x == width - 1 || y == height - 1);
						canvas.set(fromX + x, fromY + y, isEdge ? LINE : (y == 1 || x == 1) ? colors[0] : (y == height - 2 || x == width - 2) ? colors[2] : colors[1]);
					}
				}
			};
			const auto wheel = [&](int middleX, int middleY, int radius, bool isTurned)
			{
				for (int y = -radius; y <= radius; ++y)
				{
					for (int x = -radius; x <= radius; ++x)
					{
						const float distance = std::sqrt((float)(x * x + y * y));
						if (distance > (float)radius + 0.4f)
							continue;
						const float rim = (float)radius - distance;
						uint32_t color = 0;
						if (rim < 1.0f)
							color = LINE;
						else if (rim < 3.4f)
							color = (x + y < -radius / 2) ? RED[0] : (x + y > radius / 2) ? RED[2] : RED[1];
						else if (rim < 4.4f)
							color = LINE;
						else if (distance < 3.6f)
							color = (distance > 2.6f) ? LINE : (x + y < 0) ? STEEL[0] : STEEL[2];
						else
						{
							const bool isSpoke = isTurned ? (std::abs(x - y) <= 1 || std::abs(x + y) <= 1) : (std::abs(x) <= 1 || std::abs(y) <= 1);
							color = isSpoke ? STEEL[1] : 0;
						}
						if (color != 0)
							canvas.set(middleX + x, middleY + y, color);
					}
				}
			};
			switch (part)
			{
				case RidePart::WOOD:
				{
					canvas.create(12, MAST_HEIGHT);
					static const uint8_t ROUND[12] = { 9, 1, 0, 0, 1, 1, 1, 2, 2, 2, 3, 9 };
					for (int y = 0; y < MAST_HEIGHT; ++y)
					{
						for (int x = 0; x < 12; ++x)
						{
							int shade = ROUND[x];
							if (shade < 3 && ((y + x * 11) & 31) < 9 && (x % 3) == 0)		// Grain
								++shade;
							canvas.set(x, y, (shade > 3) ? LINE : WOOD[shade]);
						}
					}
					for (int y = 13; y < 21; ++y)					// Some rope around it
					{
						for (int x = 0; x < 12; ++x)
							canvas.set(x, y, (y == 13 || y == 20 || x == 0 || x == 11) ? LINE : ((x + y * 2) & 3) == 0 ? md(4, 3, 2) : (x < 5) ? md(7, 7, 5) : md(6, 5, 3));
					}
					outX = 6;
					outY = 0;
					break;
				}
				case RidePart::WOOD_TOP:
				{
					canvas.create(34, 30);
					box(11, 9, 12, 21, WOOD);
					box(3, 14, 28, 8, WOOD);					// A beam, and the pulley in the middle of it
					static const Lump SNOW[] = { { 9, 13, 5 }, { 25, 13, 5 }, { 17, 10, 7 }, { 13, 11, 5 }, { 21, 11, 5 } };
					drawLumps(canvas, SNOW, 5, 15);
					wheel(17, 21, 6, false);
					canvas.outline(LINE);
					outX = 17;
					outY = 21;
					break;
				}
				case RidePart::STEEL:
				{
					// Girders like the ones in Launch Base: two thick bars with rivets, and a brace across all of it, with another one behind
					canvas.create(32, MAST_HEIGHT);
					for (int y = 0; y < MAST_HEIGHT; ++y)
					{
						const int behind = 30 - y;
						for (int k = -2; k <= 2; ++k)
						{
							if (behind + k >= 6 && behind + k <= 25)
								canvas.set(behind + k, y, (std::abs(k) == 2) ? LINE : (k < 0) ? STEEL[2] : STEEL[3]);
						}
					}
					for (int x = 7; x < 25; ++x)
					{
						for (int y = 0; y < 4; ++y)
							canvas.set(x, y, (y == 0 || y == 3) ? LINE : (y == 1) ? STEEL[1] : STEEL[2]);
					}
					for (int y = 0; y < MAST_HEIGHT; ++y)
					{
						for (int side = 0; side < 2; ++side)
						{
							const uint32_t COLUMNS[8] = { LINE, STEEL[0], STEEL[1], STEEL[1], STEEL[1], STEEL[2], STEEL[3], LINE };
							for (int x = 0; x < 8; ++x)
								canvas.set(side * 24 + x, y, COLUMNS[x]);
						}
					}
					for (int k = 0; k < 6; ++k)						// Rivets
					{
						const int x = (k & 1) ? 27 : 3, y = 6 + (k / 2) * 10;
						canvas.set(x, y, STEEL[0]);
						canvas.set(x + 1, y, STEEL[3]);
						canvas.set(x, y + 1, STEEL[3]);
						canvas.set(x + 1, y + 1, LINE);
					}
					for (int y = 0; y < MAST_HEIGHT; ++y)
					{
						for (int k = -3; k <= 3; ++k)
						{
							const int x = (y + k + 32) % 32;		// It goes on in the next piece
							canvas.set(x, y, (std::abs(k) == 3) ? LINE : (k > 0) ? RED[0] : (k > -2) ? RED[1] : RED[2]);
						}
					}
					outX = 16;
					outY = 0;
					break;
				}
				case RidePart::STEEL_TOP:
				{
					canvas.create(46, 46);
					box(7, 8, 32, 38, STEEL);
					box(15, 20, 16, 13, HOLLOW);
					box(4, 11, 38, 9, RED);
					box(4, 33, 38, 9, RED);
					static const Lump SNOW[] = { { 8, 10, 4 }, { 38, 10, 4 }, { 15, 9, 6 }, { 31, 9, 6 }, { 23, 8, 7 } };
					drawLumps(canvas, SNOW, 5, 12);
					// The cable that comes back runs over the upper ones
					for (int k = 0; k < 4; ++k)
						wheel((k & 1) ? 37 : 9, (k < 2) ? 20 : 42 - 3, 4, false);
					canvas.outline(LINE);
					outX = 23;
					outY = 36;
					break;
				}
				case RidePart::WHEEL:
				case RidePart::WHEEL_TURNED:
					canvas.create(29, 29);
					wheel(14, 14, 13, part == RidePart::WHEEL_TURNED);
					outX = 14;
					outY = 14;
					break;
				default:		// A chair. The pole is at its front, so there's something to hold on to
				{
					canvas.create(50, 68);
					box(31, 0, 12, 8, RED);
					for (int y = 7; y < 58; ++y)
					{
						for (int x = 0; x < 6; ++x)
							canvas.set(34 + x, y, (x == 0 || x == 5) ? LINE : (x == 1) ? STEEL[0] : (x < 4) ? STEEL[1] : STEEL[3]);
					}
					// The back: planks between two tubes
					for (int y = 32; y < 56; ++y)
					{
						for (int x = 0; x < 5; ++x)
							canvas.set(3 + x, y, (x == 0 || x == 4 || y == 32) ? LINE : (x == 1) ? STEEL[0] : STEEL[2]);
					}
					box(5, 34, 31, 7, RED);
					box(5, 43, 31, 7, RED);
					box(1, 55, 43, 8, RED);						// The seat
					for (int x = 4; x < 42; x += 6)
						canvas.set(x, 58, RED[0]);
					for (int side = 0; side < 2; ++side)
					{
						for (int y = 62; y < 67; ++y)
						{
							for (int x = 0; x < 4; ++x)
								canvas.set((side ? 36 : 5) + x, y, (x == 0 || x == 3 || y == 66) ? LINE : STEEL[1]);
						}
					}
					static const Lump SNOW[] = { { 9, 35, 3 }, { 15, 35, 4 }, { 22, 35, 3 }, { 28, 35, 4 } };
					drawLumps(canvas, SNOW, 4, 36);
					outX = 37;
					outY = 3;
					break;
				}
			}
			return picture;
		}
	}
}

#endif
