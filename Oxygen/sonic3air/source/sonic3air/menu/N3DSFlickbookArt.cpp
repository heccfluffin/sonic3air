/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the emojis and small pictures of FLICKBOOK, painted in code
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSFlickbookArt.h"
#include "oxygen/platform/3ds/N3DSFlickbook.h"

#include <algorithm>
#include <cmath>


namespace n3ds
{
	namespace flickbookart
	{
		namespace
		{
			using namespace flickbook;

			const uint32_t NOTHING = 0xffffffff;
			const uint32_t OUTLINE = 0x100818;
			const float LINE = 0.15f;

			// Distances: below 0 is inside. All pictures go from -1 to 1, and y goes down
			float circle(float x, float y, float cx, float cy, float r)		{ return std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r; }
			float ellipse(float x, float y, float cx, float cy, float a, float b)
			{
				const float dx = (x - cx) / a;
				const float dy = (y - cy) / b;
				return (std::sqrt(dx * dx + dy * dy) - 1.0f) * std::min(a, b);
			}
			float box(float x, float y, float cx, float cy, float w, float h, float round = 0.0f)
			{
				const float dx = std::abs(x - cx) - w + round;
				const float dy = std::abs(y - cy) - h + round;
				return std::sqrt(std::max(dx, 0.0f) * std::max(dx, 0.0f) + std::max(dy, 0.0f) * std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - round;
			}
			float line(float x, float y, float ax, float ay, float bx, float by, float r)
			{
				const float vx = bx - ax;
				const float vy = by - ay;
				const float t = std::max(0.0f, std::min(((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy), 1.0f));
				return circle(x, y, ax + vx * t, ay + vy * t, r);
			}
			// Corners one after the other
			float polygon(float x, float y, const float (*points)[2], int count)
			{
				float distance = 100.0f;
				bool isInside = false;
				for (int k = 0, before = count - 1; k < count; before = k++)
				{
					const float* a = points[k];
					const float* b = points[before];
					distance = std::min(distance, line(x, y, a[0], a[1], b[0], b[1], 0.0f));
					if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0])
						isInside = !isInside;
				}
				return isInside ? -distance : distance;
			}
			float star(float x, float y, float cx, float cy, float outer, float inner, int spikes)
			{
				float points[16][2];
				for (int k = 0; k < spikes * 2; ++k)
				{
					const float angle = 3.14159265f * ((float)k / (float)spikes - 0.5f);
					const float r = (k & 1) ? inner : outer;
					points[k][0] = cx + std::cos(angle) * r;
					points[k][1] = cy + std::sin(angle) * r;
				}
				return polygon(x, y, points, spikes * 2);
			}

			// Light in hard steps, from the upper left
			uint32_t shade(float x, float y, uint32_t light, uint32_t middle, uint32_t dark, float bend = 0.0f)
			{
				const float value = x * 0.5f + y * 0.85f + bend;
				return (value < -0.42f) ? light : (value < 0.42f) ? middle : dark;
			}

			uint32_t shadeFace(int emoji, float x, float y)
			{
				const float d = circle(x, y, 0.0f, 0.0f, 0.92f);
				if (d > 0.0f)
					return NOTHING;
				if (d > -LINE)
					return OUTLINE;
				const uint32_t brown = 0x482008;
				const float side = std::abs(x);
				uint32_t skin = shade(x, y, 0xfcf080, 0xfccc20, 0xe88c00);
				switch (emoji)
				{
					case LAUGH:
						if (line(side, y, 0.24f, -0.18f, 0.38f, -0.32f, 0.075f) < 0.0f || line(side, y, 0.38f, -0.32f, 0.52f, -0.18f, 0.075f) < 0.0f)
							return brown;
						if (y > 0.08f && ellipse(x, y, 0.0f, 0.08f, 0.52f, 0.52f) < 0.0f)
							return (y < 0.2f) ? 0xfcfcfc : (circle(x, y, 0.0f, 0.62f, 0.26f) < 0.0f) ? 0xfc6070 : 0x782020;
						if (ellipse(side, y, 0.66f, 0.12f, 0.15f, 0.22f) < 0.0f)
							return 0x58b8fc;
						return skin;
					case SMILE:
						if (ellipse(side, y, 0.32f, -0.18f, 0.12f, 0.2f) < 0.0f)
							return (circle(side, y, 0.28f, -0.26f, 0.06f) < 0.0f) ? 0xfcfcfc : brown;
						if (y > 0.2f && std::abs(circle(x, y, 0.0f, 0.02f, 0.5f)) < 0.07f)
							return brown;
						if (circle(side, y, 0.58f, 0.18f, 0.13f) < 0.0f)
							return 0xfc8858;
						return skin;
					case LOVE:
					{
						const float hx = (side - 0.36f) / 0.27f;
						const float hy = (y + 0.18f) / 0.27f;
						if (hx * hx + (hy + 0.15f - std::sqrt(std::abs(hx)) * 0.72f) * (hy + 0.15f - std::sqrt(std::abs(hx)) * 0.72f) < 0.95f)
							return (hx < -0.2f && hy < -0.2f) ? 0xfc90a0 : 0xe81838;
						if (y > 0.26f && ellipse(x, y, 0.0f, 0.26f, 0.36f, 0.36f) < 0.0f)
							return 0x782020;
						return skin;
					}
					case COOL:
						if (box(x, y, 0.0f, -0.3f, 0.75f, 0.07f) < 0.0f)
							return 0x181828;
						if (box(side, y, 0.36f, -0.14f, 0.28f, 0.2f, 0.1f) < 0.0f)
							return (x - y > 0.36f * ((x < 0.0f) ? -1.0f : 1.0f) + 0.02f && x - y < 0.36f * ((x < 0.0f) ? -1.0f : 1.0f) + 0.2f) ? 0x7898c8 : 0x181828;
						if (line(x, y, -0.2f, 0.42f, 0.34f, 0.32f, 0.07f) < 0.0f)
							return brown;
						return skin;
					case CRY:
						if (line(side, y, 0.2f, -0.34f, 0.5f, -0.24f, 0.05f) < 0.0f)
							return brown;
						if (ellipse(side, y, 0.34f, -0.06f, 0.1f, 0.14f) < 0.0f)
							return brown;
						if (box(side, y, 0.4f, 0.4f, 0.12f, 0.42f, 0.1f) < 0.0f)
							return (side < 0.36f) ? 0xb8e8fc : 0x3898f0;
						if (y < 0.46f && std::abs(circle(x, y, 0.0f, 0.56f, 0.2f)) < 0.06f)
							return brown;
						return skin;
					case ANGRY:
						skin = shade(x, y, 0xfc9868, 0xf04820, 0xb01808);
						if (line(side, y, 0.12f, -0.16f, 0.52f, -0.4f, 0.075f) < 0.0f)
							return 0x300808;
						if (circle(side, y, 0.32f, -0.06f, 0.13f) < 0.0f)
							return 0x300808;
						if (box(x, y, 0.0f, 0.42f, 0.36f, 0.14f, 0.06f) < 0.0f)
							return (std::abs(std::fmod(x + 1.0f, 0.24f) - 0.12f) > 0.09f || std::abs(y - 0.42f) < 0.03f) ? 0x300808 : 0xfcfcfc;
						return skin;
					case SHOCK:
						if (circle(side, y, 0.34f, -0.2f, 0.22f) < 0.0f)
							return (circle(side, y, 0.34f, -0.2f, 0.08f) < 0.0f) ? brown : 0xfcfcfc;
						if (ellipse(x, y, 0.0f, 0.42f, 0.18f, 0.26f) < 0.0f)
							return 0x782020;
						return skin;
					case SLEEP:
						if (y > -0.1f && std::abs(circle(side, y, 0.34f, -0.12f, 0.17f)) < 0.055f)
							return brown;
						if (ellipse(x, y, -0.05f, 0.4f, 0.13f, 0.1f) < 0.0f)
							return 0x782020;
						return skin;
				}
				return skin;
			}

			// A shape with a line around it
			template<typename SHAPE>
			uint32_t outlined(float x, float y, SHAPE shape, uint32_t fill, float line = LINE)
			{
				const float d = shape(x, y);
				return (d > 0.0f) ? NOTHING : (d > -line) ? OUTLINE : fill;
			}

			// Wawario's own emotes: his model's face, 24 x 24 pixels with 32 colors each
			struct Emote { uint32_t mColors[32]; const char* mPixels; };
			const int EMOTE_SIZE = 24;
			const Emote EMOTES[8] =
			{
				{
					{ 0x100818, 0xfcf8c0, 0xf86800, 0x4090d0, 0xd0e800, 0x885838, 0xf0a868, 0x98e8fc, 0x801010, 0x286090, 0xfcfc40, 0xb88050, 0xb04808, 0x88a0a8, 0x403028, 0x58b8f8, 0xfcc880, 0xfc7810, 0x702808, 0xd85008, 0x600008, 0xf0fc10, 0xd0e848, 0xf0fc80, 0xa06840, 0x2870a8, 0xd8a068, 0xf0c078, 0x704028, 0x202018, 0xf09058, 0xf8e088 },
					"........................"
					"...........000.........."
					"........000AAA000......."
					".......0AAAAAA2220......"
					"......021:N2222GO20....."
					".....0A2OEOAO6NEFCC0...."
					".....0AAN::1EEO4KCCC0..."
					"....022A2OEEEE44NCC<0..."
					"....0AC22NEE@K4FCC<<0..."
					"...0@J2222KK<<;;<<<<<0.."
					"...0J>HCC22AN6NC<<BB<0.."
					"...0;00JKJH6K6NJA22C;0.."
					"..00=M0MM;N@1@N;HLL5L0.."
					".077IL0M0MNN6N;;HL>>00.."
					"077900L000;;;;H55>0M00.."
					"?7I0.0J650LHH555L0000?0."
					"0I90.0;JJL8BLLL50>M00330"
					".00..0;J;888DDDHH50.03?3"
					".....06@588888D5550.03?3"
					".....06OLD8888DHH0...039"
					".....06@;BDDDDDKH0....00"
					".....0JJJ;L00LK65H0....."
					".....0;;;;JK@@J550......"
					"......0H55555555H0......"
				},
				{
					{ 0x100818, 0xfcfcc8, 0xfc6808, 0xd0f808, 0xa80828, 0xfc68a8, 0x886038, 0xfc2058, 0xf8b070, 0xf0fc60, 0x504030, 0xc08850, 0x600008, 0xa03030, 0xf89048, 0xd85800, 0xd0e850, 0xf8fc08, 0xf8d888, 0xf84830, 0xd81038, 0x784830, 0x302820, 0x900820, 0xa87048, 0xd83808, 0xfc7808, 0xf82830, 0xb81820, 0xe0a068, 0x780818, 0xe83040 },
					"........................"
					"..........0000.........."
					"........00JJJJ00........"
					"......00JJJJJ22200......"
					".....0J>9B2J22B9J?0....."
					".....0J>A9JBB293>?0....."
					"....0JJJ9A1A3B3@???0...."
					"...0JKK2>CC33CK;IKD?0..."
					"...0K57GD5D=O57GD5DL0..."
					"...0OD4NDD4NLD4NDD4=0..."
					"...0M44GD4<HHN4GD4NH0..."
					"..0;:H44D<;8MHG4DN6:60.."
					"..0:0F;4G;B18;HGGE:FF0.."
					"...0FF00EM88;;HE:0:00..."
					"....000FF;;HH6660000...."
					"....0E0006666E6000:0...."
					".....08MFGEEEEN:HH0....."
					".....0MMENNN<<<H;60....."
					".....0MM6<<<<0<MH60....."
					".....0;;;;6EEHMH6H0....."
					"......0HHHH;;H6660......"
					".......0H666666H0......."
					"........00000000........"
					"........................"
				},
				{
					{ 0x100818, 0xfcf0b8, 0xe85800, 0x9098a0, 0xc0e800, 0x900828, 0xf8a060, 0x485050, 0xa87048, 0xf84070, 0xc8d8d8, 0xf8f870, 0xa04000, 0xc8c058, 0x403030, 0xf8fc08, 0xc01030, 0xfc7008, 0x785030, 0xd09058, 0xb88090, 0xf8d070, 0xc85008, 0x783020, 0xe0fc40, 0xf82858, 0xb02038, 0x886040, 0xd03050, 0x202020, 0x988070, 0xd8f808 },
					"........................"
					"..........000..........."
					".......000AAA000........"
					"......0AAAAAA2A20......."
					".....0A;EAAAAE;620......"
					"....0A6?EA;66OHA220....."
					"...0AA6?;;?;;OE22F0....."
					"...0AAA;????OH22FFF0...."
					"...0AAAE?;6O46FF<<<0...."
					"..02222A=FFC=FFF<GC0...."
					"..0C22AA666CAAA2FBC0...."
					"..0C22266E6C8BBKBM>80..."
					".0M>CCC6116C88B>70K80..."
					".00>MM8666C8KB>0MMK0...."
					"..00M>KC888KB>00080....."
					"...0000BKKBBK0MKK0......"
					"....0C7:KGGGD33KK00000.."
					"....0CNI9LII@KBB809@9I0."
					".....08J5LL5G8K000@5@@50"
					"......0C@LJ5BK0..05@@50."
					".......0000000....0@50.."
					"...................00..."
					"........................"
					"........................"
				},
				{
					{ 0x100818, 0xfcf8b0, 0xf86008, 0x50a0d0, 0xc8f000, 0xfc80a8, 0x805838, 0x90f0fc, 0xb0b060, 0x386880, 0x701008, 0xc04860, 0xf8b070, 0xf8fc38, 0xa84008, 0xc88050, 0x382820, 0xd8e858, 0x90a098, 0xb8f8fc, 0xa07048, 0x903848, 0x684828, 0xf86080, 0xd05008, 0xfc7808, 0xf09858, 0xf8fc08, 0xf8f870, 0xfcd098, 0x404850, 0x80d0e8 },
					"........................"
					"........00000000........"
					".......0IIIIII220......."
					"......0I1<III2<L20......"
					".....0IJKLIJJ2=4JH0....."
					"....0IIILKM==M4A2HH0...."
					"...0IIIIMK=KKK4<HH>0...."
					"...0IIIIJ=KLA44?H>>0...."
					"...022222LAHH88>>>:?0..."
					"...0HHH2222JJI22II>?0..."
					"..0<?IIIII<<JJ?>>6F@F0.."
					"..0D@?DDDJM1<??D6FN0F0.."
					"..0@006F?J<MJ?D6@0@@0..."
					"...0@@00@???DD660000...."
					"....00000DDD666@0@60...."
					".....0FF0@FFFFE@DD0....."
					".....0J<D::;;;;EDD0....."
					".....0J<6::GG;;;?D0....."
					".....0<<B::GGGG;DD0....."
					".....0J87DF;G5G;6D0....."
					"......0BC6D?G5GG6D0....."
					"......0OCNFFG55G;0......"
					"......07C9D6GGG;E0......"
					"......033900;;EEE0......"
				},
				{
					{ 0x100818, 0xfcfcfc, 0xfc7008, 0xf8fc08, 0x707878, 0xa81810, 0xb8b8c0, 0xfc9080, 0xb09848, 0xf8d080, 0x383838, 0xf04028, 0xb84808, 0x905850, 0x401810, 0xf8fc58, 0x98a0a0, 0xd0f008, 0xf88840, 0xe0b060, 0xd8d8e0, 0xfc5850, 0x983010, 0x987068, 0xe02018, 0xe05808, 0x781008, 0xc03818, 0x182028, 0x782818, 0xe0f058, 0xfce8c0 },
					"........................"
					"..........0000.........."
					"........00222200........"
					"......002222222200......"
					".....02B?922229NBI0....."
					".....02B3?2992?ABI0....."
					"0...0222?3O33OANII<0...0"
					"@000I22293333AACII<<000D"
					"1160<222B?399AAI<<FF0111"
					"D640<IIIICC<<88<FFMF06D6"
					"@440I22222;HHHI222<F0444"
					"000K>K<<<HH;HH5<FFF>J000"
					"..0>L>KK;HE7;55JMJ:L00.."
					"...0>LL0JHH;H55J:0:00..."
					"....000:>5555JJJ0000...."
					"....0M000MJJJJJ000>0...."
					".....0;D@1GMJM@4@F0....."
					".....05FFG=GG==MMF0....."
					"......0FK;;KK;KMF0......"
					".......00KFMFFM00......."
					".........000000........."
					"........................"
					"........................"
					"........................"
				},
				{
					{ 0x100818, 0xfcf8c0, 0xf86000, 0x80e020, 0xfcfc08, 0x805030, 0xd8a860, 0x800810, 0x509010, 0xf8f860, 0xb07848, 0xc05008, 0x90f828, 0x302828, 0xa8c840, 0xf88030, 0x680808, 0x703020, 0x80a830, 0x407810, 0xf0fc30, 0xfce888, 0xf09858, 0xb88858, 0x68b818, 0xe0fc00, 0xd85808, 0x986840, 0xfc7000, 0xfcb870, 0x983800, 0x604030 },
					"........................"
					"........000............."
					".....000LLL000.........."
					"....0FLLLLL2220........."
					"...0F9?LLLF91220........"
					"..0L94?EM?DIM2JJ0......."
					".0LL94149EIE22J;0......."
					".0LLM44D44D?2JJ;;0......"
					".0L2MI9MDIMJJ;;NN0......"
					".0JJJ6J;66J;;;N:K0......"
					"0F22?FMF?LLL2JNGG0......"
					"0J;?MMMF:555KO0K:0......"
					"=KGFM1EF:KGOO=0K:0......"
					"==OFFFF:K5===0OKK0......"
					"00=G:::K55=000K00......."
					"000=KK55OO0=OKK0........"
					".06OOA5AA7A6GKK000......"
					"..0G577777@6:KK<330....."
					"..0GK@@@@0AKK5<<<3H0...."
					"..06G:A@AK><<3<<<3H0...."
					"..0GGG66GB<<<3HHHH80...."
					"...0KK55OH333388CCC0...."
					"....00:KKBHHHHH3H80....."
					"......0000888C3<3H80...."
				},
				{
					{ 0x100818, 0xf8f8fc, 0xfc7008, 0xe0f808, 0x989090, 0x784830, 0xfcd088, 0x701818, 0xd89060, 0xd0d0d0, 0xb0d028, 0xc85008, 0xe8f858, 0x402818, 0xb07848, 0x506068, 0xf8f898, 0xd87030, 0xe0c060, 0x580000, 0x904008, 0x908070, 0xe85800, 0xf8a868, 0xf88040, 0xb0b0b8, 0xe8e8f0, 0xc8e800, 0x282028, 0x906038, 0x504030, 0xf8fc08 },
					"........................"
					".........00000.........."
					".......002222200........"
					".....00HG22222GH0......."
					"....0226O6222F<<F0......"
					"....022GO<H@<H3<F;0....."
					"...02222@O@O3@KBF;;0...."
					"...02222GOO3<KK8;;;0...."
					"...0FF222<3BA::;;DD0...."
					"..0GAF222H8;;>MDDDD0...."
					"..0GMAFF222GGG8222;>0..."
					"..080L88>M86688>DDMN0..."
					"..0800=N>8G@@8>>MNNL00.."
					"..0>500L0>888>M550L00..."
					"...00M000=>>>599=000...."
					"....0G>>0?EM5411900....."
					".....088577775J1190....."
					".....0>>>7CCC05J119000.."
					"......008G>M>>>IJ11J110."
					"........0>MM>M50IJJ11110"
					".........000000.09J111J9"
					"................01111J9I"
					"................019J9II4"
					"................0141I1IE"
				},
				{
					{ 0x100818, 0xfcfcf8, 0xfc7008, 0xf8fc08, 0x588048, 0x90e080, 0xb04000, 0xfcb070, 0xf8f870, 0x383838, 0xc07848, 0x701010, 0x80b868, 0xd0fcc0, 0x805030, 0xb8d048, 0xf88838, 0xe05808, 0xd0f008, 0xfcd090, 0x783028, 0xc89060, 0x382020, 0xf0fc40, 0xb0f898, 0x709858, 0x985828, 0xfcf8b0, 0xe0b070, 0x584030, 0xf09860, 0xa07048 },
					"........................"
					"........................"
					".......0000000.........."
					"......0222222200........"
					".....02K72222N870......."
					"....0273827@2GBNA0......"
					"...022@G8C38CB8AAA0....."
					"..0222283G33BBNA660....."
					"..02222C33CBB?666J:0...."
					"..02222@GL6E?EAAAJE0...."
					"..0AAAAAA@N@@2A6J9>0...."
					"..0AA22@77NN:>OOMFM0...."
					"..0@AA6N7KCE:OM090O0...."
					".0MMEEEN7CN:JDF00F0....."
					".009FFF::::>FIH54O0....."
					"..00909OOO>F<=1=5<0....."
					"...00000O>MMH11=5<0....."
					"....0OEMD;;DHHH5<I0....."
					".....0:OD;;D5<<<I40....."
					"......0OELEOIII4440....."
					".......00O>>044440......"
					".........000.0000......."
					"........................"
					"........................"
				},
			};

			const Emote FACE_28 =	// The same for his account
			{
				{ 0x100818, 0xfcf0a0, 0xf86000, 0x706050, 0xc0d800, 0xf8a868, 0x780808, 0xf8fc00, 0xa84008, 0xb87848, 0x483828, 0xd0d850, 0xf8c888, 0x600008, 0xd0f000, 0xd8b870, 0xf89040, 0x883800, 0x986840, 0xfcfc50, 0x805030, 0xa88050, 0xfc7808, 0xe05810, 0x282020, 0x703028, 0xd89058, 0x581810, 0xf0f078, 0xd8f830, 0xc85008, 0xfcb8a8 },
				"............................"
				"............................"
				"...........0000000.........."
				".........00FFFFFFF00........"
				"........0F@FFFFFF2@20......."
				".......0F@11@FFF25M<20......"
				"......0FF@C7<2<<2<>;GG0....."
				".....0FFFF17COC7<L>?GNN0...."
				".....0FFFF5C7C77>M>JNNN0...."
				"....0FFFFFF1777L>4MGNN8N0..."
				"....02222FF5M><G;4?NN8880..."
				"....05NNGGGG??888EB8AAA80..."
				"....0<NFFFFFFF@55@GGGN8B0..."
				"....0EH9B888G5555JJGGGNBE0.."
				"...05:0HJ?<?J5115J9BDDB:00.."
				"....0E00HH:BJ51<5J9BDH::00.."
				"....0E:0HH0:JJJJ99BD30H00..."
				".....00:00H09999BBDDH0000..."
				"......05:D003BBBDDD:0000...."
				"......0JJ?EKIIDDDDIH:B0....."
				".......0EEE666=====EDB0....."
				"........0BED=====0IEB0......"
				".........0EJBIKKIBJB0......."
				"..........0EEEEEEEB0........"
				"...........00000000........."
				"............................"
				"............................"
				"............................"
			};
			const Emote FACE_20 =	// The same for his account
			{
				{ 0x100818, 0xfcf8c0, 0xf86008, 0xb0d800, 0x705038, 0xf8a870, 0x700008, 0xf8fc38, 0xb08858, 0xb04000, 0x483020, 0xd8f800, 0xfcc090, 0xc86828, 0xd8a078, 0xfc7810, 0xe0c050, 0x580000, 0x803000, 0xf8e060, 0xd0f830, 0xe09050, 0x906840, 0x905030, 0xd05008, 0xf8fc10, 0xfcfc68, 0x681810, 0x201818, 0x404038, 0xb87040, 0xfc9040 },
				"...................."
				".........000........"
				".......00???00......"
				".....005???2?O0....."
				"....0??JJ2O2@D20...."
				"....0??CI<7CCDHH0..."
				"...0???O7II;;@HH0..."
				"...02222C;5@3E9990.."
				"...0E222?EH=N99BG0.."
				"..054==HHO55E?22=0.."
				"..05008>>51<EN44M00."
				"...040L0GE5ENF40L0.."
				"....0:00:NNNGGL000.."
				"....0584:GG44:L:0..."
				".....088666KAGF0...."
				"......08GA00K8F0...."
				".......08888800....."
				"........00000......."
				"...................."
				"...................."
			};

			uint32_t shadeWawario(int what, float x, float y, int size)
			{
				const int width = (what != WAWARIO_FACE) ? EMOTE_SIZE : (size > 24) ? 28 : 20;
				const Emote& emote = (what != WAWARIO_FACE) ? EMOTES[what - WAWARIO_LAUGHS] : (size > 24) ? FACE_28 : FACE_20;
				const int px = std::max(0, std::min((int)((x + 1.0f) * 0.5f * (float)width), width - 1));
				const int py = std::max(0, std::min((int)((y + 1.0f) * 0.5f * (float)width), width - 1));
				const char pixel = emote.mPixels[py * width + px];
				return (pixel == '.') ? NOTHING : emote.mColors[pixel - '0'];
			}

			// A small robot who explains things. Always
			uint32_t shadeOmochao(float x, float y)
			{
				const float side = std::abs(x);
				const float blades = std::min(line(x, y, 0.06f, -0.8f, 0.86f, -0.84f, 0.075f), line(x, y, -0.06f, -0.78f, -0.86f, -0.74f, 0.05f));
				const float knob = ellipse(x, y, 0.0f, -0.86f, 0.13f, 0.1f);
				// Like an onion: round, and pointed at the top
				static const float TIP[6][2] = { { 0.0f, -0.8f }, { 0.12f, -0.74f }, { 0.24f, -0.58f }, { 0.56f, -0.32f }, { 0.4f, 0.1f }, { 0.0f, 0.1f } };
				const float head = std::min(ellipse(x, y, 0.0f, 0.2f, 0.82f, 0.68f), polygon(side, y, TIP, 6));
				const float d = std::min(head, std::min(knob, blades));
				if (d > 0.07f)
					return NOTHING;
				if (d > 0.0f)
					return OUTLINE;
				if (knob < 0.0f)
					return 0x2080d8;
				if (blades < 0.0f)
					return (y < -0.82f) ? 0xfca040 : 0xf07010;

				const float eye = ellipse(side, y, 0.41f, 0.22f, 0.21f, 0.31f);
				if (eye < 0.05f)
				{
					if (eye > 0.0f)
						return 0x1858a0;
					const float dx = (side - 0.41f) / 0.21f;
					const float dy = (y - 0.22f) / 0.31f;
					const float ring = std::sqrt(dx * dx + dy * dy);
					return ((ring > 0.5f && ring < 0.78f) || ring < 0.2f) ? 0xf08808 : 0xfcf038;
				}
				// The grin, with all of its teeth
				const float mouth = std::max(ellipse(x, y, 0.0f, 0.54f, 0.3f, 0.24f), 0.56f - y);
				if (mouth < 0.04f)
					return (mouth > 0.0f || std::abs(std::fmod(side + 0.05f, 0.14f) - 0.07f) > 0.058f) ? 0x402820 : 0xfca020;
				// Three panels, riveted together
				const float seam = 0.42f + 0.1f * (1.0f - (y - 0.1f) * (y - 0.1f));
				if (std::abs(side - seam) < 0.03f && y > -0.42f)
					return 0x1860b0;
				return (side < seam && y > -0.7f) ? shade(x, y - 0.1f, 0x60d0fc, 0x30a8f8, 0x1870d0) : shade(x, y - 0.1f, 0xc0fcfc, 0x78f0fc, 0x40b8e0);
			}

			uint32_t shadeThing(int emoji, float x, float y)
			{
				switch (emoji)
				{
					case HEART:
						return outlined(x, y, [](float px, float py)
						{
							const float side = std::abs(px);
							static const float TIP[4][2] = { { -0.02f, -0.45f }, { 0.86f, -0.12f }, { 0.0f, 0.9f }, { -0.2f, 0.0f } };
							return std::min(circle(side, py, 0.43f, -0.32f, 0.49f), polygon(side, py, TIP, 4));
						}, (circle(x, y, -0.44f, -0.42f, 0.16f) < 0.0f) ? 0xfcfcfc : shade(x, y, 0xfc7088, 0xec1c38, 0xa00828));

					case STAR:
						return outlined(x, y, [](float px, float py)  { return star(px, py, 0.0f, 0.08f, 1.04f, 0.54f, 5); }, shade(x, y, 0xfcf8a0, 0xfcd010, 0xe07800), 0.08f);

					case FIRE:
					{
						const auto flame = [](float px, float py)
						{
							static const float P[11][2] = { { 0.02f, -0.96f }, { 0.34f, -0.5f }, { 0.42f, -0.2f }, { 0.6f, -0.42f }, { 0.74f, 0.2f }, { 0.52f, 0.76f }, { 0.0f, 0.94f }, { -0.52f, 0.76f }, { -0.74f, 0.2f }, { -0.5f, -0.3f }, { -0.3f, -0.12f } };
							return polygon(px, py, P, 11);
						};
						static const float INNER[6][2] = { { 0.0f, -0.22f }, { 0.34f, 0.3f }, { 0.24f, 0.7f }, { 0.0f, 0.78f }, { -0.24f, 0.7f }, { -0.34f, 0.3f } };
						const float inner = polygon(x, y, INNER, 6);
						return outlined(x, y, flame, (inner < -0.14f) ? 0xfcfcb0 : (inner < 0.0f) ? 0xfcd020 : (x > 0.36f || y > 0.72f) ? 0xc82800 : 0xfc6010);
					}

					case SNOW:
					{
						const float r = std::sqrt(x * x + y * y);
						const float angle = std::atan2(y, x);
						const float part = 3.14159265f / 3.0f;
						const float bent = std::abs(angle - part * std::floor(angle / part + 0.5f));
						const float ax = r * std::cos(bent);
						const float ay = r * std::sin(bent);
						const float d = std::min(line(ax, ay, 0.0f, 0.0f, 0.82f, 0.0f, 0.1f), line(ax, ay, 0.44f, 0.0f, 0.68f, 0.24f, 0.085f));
						return (d < 0.0f) ? ((r < 0.34f) ? 0xfcfcfc : 0xa0e0fc) : (d < 0.09f) ? 0x1848a8 : NOTHING;
					}

					case RING:
					{
						const float r = std::sqrt(x * x + y * y);
						if (r > 0.92f || r < 0.36f)
							return NOTHING;
						if (r > 0.92f - LINE || r < 0.36f + 0.1f)
							return 0x502800;
						return (x * 0.6f + y < -0.5f) ? 0xfcfcfc : (r > 0.64f) ? shade(x, y, 0xfcf870, 0xfcc800, 0xd07800) : shade(-x, -y, 0xfcf870, 0xfcc800, 0xc06000);
					}

					case EMERALD:
					{
						const auto gem = [](float px, float py)
						{
							static const float P[6][2] = { { -0.48f, -0.7f }, { 0.48f, -0.7f }, { 0.94f, -0.2f }, { 0.0f, 0.88f }, { -0.94f, -0.2f }, { -0.94f, -0.2f } };
							return polygon(px, py, P, 6);
						};
						uint32_t color = 0;
						if (y < -0.2f)
							color = (std::abs(x) < 0.3f + (y + 0.7f) * 0.3f) ? 0x98fcb0 : (x < 0.0f) ? 0x48e878 : 0x18b050;
						else
							color = (std::abs(x) < 0.44f * (0.88f - y) / 1.08f) ? 0x40e070 : (x < 0.0f) ? 0x20b858 : 0x087838;
						if (std::abs(y + 0.2f) < 0.045f)
							color = 0xd0fcd8;
						return outlined(x, y, gem, color);
					}

					case CHILI_DOG:
					{
						// Along the diagonal
						const float u = (x - y) * 0.7071f;
						const float v = (x + y) * 0.7071f;
						const float bun = box(u, v, 0.0f, 0.06f, 0.82f, 0.5f, 0.42f);
						const float sausage = box(u, v, 0.0f, -0.04f, 1.0f, 0.24f, 0.24f);
						const float d = std::min(bun, sausage);
						if (d > 0.0f)
							return NOTHING;
						if (d > -0.12f)
							return OUTLINE;
						const float wave = std::sin(u * 11.0f) * 0.09f - 0.04f;
						if (std::abs(v - wave) < 0.055f && std::abs(u) < 0.72f)
							return 0xfce030;
						if (sausage < 0.0f)
							return (v < -0.12f) ? 0xf07848 : 0xb83018;
						return (v < -0.1f) ? 0xfcd890 : (v < 0.34f) ? 0xe8a048 : 0xb86820;
					}

					case GARLIC_BULB:
					{
						const auto bulb = [](float px, float py)  { return std::min(ellipse(px, py, 0.0f, 0.32f, 0.78f, 0.6f), std::min(line(px, py, 0.0f, 0.0f, 0.0f, -0.55f, 0.24f), line(px, py, 0.0f, -0.55f, 0.16f, -0.8f, 0.17f))); };
						const bool isLine = (std::abs(ellipse(x, y, 0.0f, 0.3f, 0.36f, 0.62f)) < 0.045f && y > -0.2f);
						return outlined(x, y, bulb, isLine ? 0xb090b8 : (y < -0.45f) ? 0x88c050 : shade(x, y - 0.25f, 0xfcfcfc, 0xf0e4ec, 0xc0a0c8));
					}

					case HAMMER:
					{
						const float u = (x + y) * 0.7071f;
						const float v = (y - x) * 0.7071f;		// Along the handle
						const float handle = box(u, v, 0.0f, 0.3f, 0.15f, 0.76f, 0.08f);
						const float head = box(u, v, 0.0f, -0.42f, 0.8f, 0.42f, 0.1f);
						if (head < 0.0f)
							return (head > -0.13f) ? OUTLINE : (std::abs(u) > 0.42f) ? 0xfcd020 : (v < -0.5f) ? 0xfc8078 : (v < -0.26f) ? 0xe82828 : 0xa01020;
						return (handle > 0.0f) ? NOTHING : (handle > -0.09f) ? OUTLINE : 0xfcd890;
					}

					case EGG:
					{
						const float white = std::min(ellipse(x, y, -0.06f, 0.1f, 0.88f, 0.66f), std::min(circle(x, y, 0.42f, -0.22f, 0.46f), circle(x, y, -0.4f, -0.2f, 0.42f)));
						if (white > 0.0f)
							return NOTHING;
						if (white > -LINE * 0.9f)
							return OUTLINE;
						const float yolk = circle(x, y, 0.0f, 0.0f, 0.36f);
						if (yolk < 0.0f)
							return (circle(x, y, -0.12f, -0.12f, 0.1f) < 0.0f) ? 0xfcfcc0 : (y > 0.14f) ? 0xe88000 : 0xfcb818;
						return (y > 0.42f) ? 0xc8d4e8 : 0xfcfcfc;
					}

					case MUSTACHE:
					{
						// His
						const float side = std::abs(x);
						static const float P[9][2] = { { -0.05f, -0.42f }, { 0.34f, -0.5f }, { 0.7f, -0.28f }, { 0.98f, -0.4f }, { 0.94f, 0.08f }, { 0.72f, 0.42f }, { 0.44f, 0.5f }, { 0.16f, 0.2f }, { -0.05f, 0.14f } };
						const float d = polygon(side, y, P, 9);
						if (d > 0.0f && !(side < 0.1f && y > -0.42f && y < 0.14f))
							return NOTHING;
						if (d > -0.11f && side > 0.1f)
							return OUTLINE;
						return (y < -0.2f + side * 0.2f) ? 0xfc9850 : (y < 0.12f + side * 0.1f) ? 0xe05c18 : 0xa03808;
					}

					case SKULL:
					{
						const auto skull = [](float px, float py)  { return std::min(ellipse(px, py, 0.0f, -0.16f, 0.82f, 0.74f), box(px, py, 0.0f, 0.55f, 0.42f, 0.36f, 0.08f)); };
						const float side = std::abs(x);
						if (ellipse(side, y, 0.34f, -0.08f, 0.22f, 0.25f) < 0.0f)
							return OUTLINE;
						if (y > 0.14f && y < 0.34f && side < (y - 0.14f) * 0.6f)
							return OUTLINE;
						if (y > 0.5f && y < 0.8f && (side < 0.04f || std::abs(side - 0.2f) < 0.04f))
							return OUTLINE;
						return outlined(x, y, skull, shade(x, y, 0xfcfcfc, 0xe4e8f4, 0xa8b0cc));
					}

					case SPARK:
					{
						// Eight thin rays, and a warm middle
						const float r = std::sqrt(x * x + y * y);
						const float angle = std::atan2(y, x);
						const float part = 3.14159265f / 4.0f;
						const float sector = std::floor(angle / part + 0.5f);
						const float bent = angle - part * sector;
						const float ax = r * std::cos(bent);
						const float ay = r * std::abs(std::sin(bent));
						const bool isLong = (((int)sector % 2) == 0);
						const float length = isLong ? 0.96f : 0.66f;
						const float d = ay - 0.17f * (1.0f - ax / length);
						if (ax > length || d > 0.06f)
							return NOTHING;
						return (r < 0.22f) ? 0xfffff0 : (d > 0.0f) ? 0x903808 : (r < 0.45f) ? 0xfcc878 : 0xe88848;
					}

					case FLICKY:
					{
						// A small blue bird, from the side
						const auto body = [](float px, float py)
						{
							static const float TAIL[3][2] = { { -0.3f, 0.2f }, { -0.98f, -0.06f }, { -0.8f, 0.5f } };
							return std::min(std::min(circle(px, py, 0.22f, -0.3f, 0.48f), ellipse(px, py, -0.02f, 0.28f, 0.64f, 0.5f)), polygon(px, py, TAIL, 3));
						};
						static const float BEAK[3][2] = { { 0.58f, -0.42f }, { 1.0f, -0.18f }, { 0.56f, -0.06f } };
						const float beak = polygon(x, y, BEAK, 3);
						if (beak < 0.0f)
							return (beak > -0.06f) ? OUTLINE : 0xfcb020;
						if (circle(x, y, 0.36f, -0.36f, 0.16f) < 0.0f)
							return (circle(x, y, 0.42f, -0.36f, 0.08f) < 0.0f) ? OUTLINE : 0xfcfcfc;
						if (y > 0.74f && y < 0.98f && (std::abs(x + 0.1f) < 0.05f || std::abs(x - 0.18f) < 0.05f))
							return 0xe07800;
						const float wing = ellipse(x, y, -0.16f, 0.24f, 0.32f, 0.2f);
						return outlined(x, y, body, (wing < 0.0f && wing > -0.06f) ? 0x0838a0 : (wing < 0.0f) ? 0x2078e8 : (ellipse(x, y, 0.2f, 0.42f, 0.36f, 0.3f) < 0.0f) ? 0xf0f4fc : shade(x, y, 0x90d0fc, 0x3898fc, 0x1858c8));
					}

					case BOLT:
						return outlined(x, y, [](float px, float py)
						{
							static const float P[7][2] = { { 0.08f, -1.0f }, { -0.72f, 0.2f }, { -0.16f, 0.2f }, { -0.42f, 1.0f }, { 0.74f, -0.26f }, { 0.18f, -0.26f }, { 0.62f, -1.0f } };
							return polygon(px, py, P, 7);
						}, shade(x, y, 0xfcfcb8, 0xfce020, 0xf0a000), 0.07f);

					case NOTE:
						return outlined(x, y, [](float px, float py)
						{
							const float heads = std::min(ellipse(px, py, -0.52f, 0.6f, 0.44f, 0.36f), ellipse(px, py, 0.48f, 0.44f, 0.44f, 0.36f));
							const float stems = std::min(box(px, py, -0.24f, 0.0f, 0.16f, 0.66f), box(px, py, 0.76f, -0.16f, 0.16f, 0.66f));
							static const float BAR[4][2] = { { -0.4f, -0.76f }, { 0.92f, -0.98f }, { 0.92f, -0.42f }, { -0.4f, -0.2f } };
							return std::min(heads, std::min(stems, polygon(px, py, BAR, 4)));
						}, shade(x, y, 0xfca8f0, 0xe850d0, 0xb830b8), 0.08f);
				}
				return NOTHING;
			}

			uint32_t shadeSign(int sign, float x, float y, uint32_t color)
			{
				const uint32_t white = 0xfcfcfc;
				switch (sign)
				{
					case THUMB_DOWN:
						y = -y;
						// Fall through
					case THUMB_UP:
					{
						const float thumb = line(x, y, 0.1f, -0.02f, 0.02f, -0.66f, 0.21f);
						const float hand = box(x, y, 0.24f, 0.3f, 0.56f, 0.44f, 0.18f);
						const float cuff = box(x, y, -0.66f, 0.3f, 0.2f, 0.46f, 0.04f);
						const float d = std::min(std::min(thumb, hand), cuff);
						const bool gap = std::abs(x + 0.4f) < 0.05f || (x > 0.34f && x < 0.8f && (std::abs(y - 0.15f) < 0.04f || std::abs(y - 0.44f) < 0.04f));
						return (d > 0.13f) ? NOTHING : (d > 0.0f || gap) ? OUTLINE : color;
					}
					case BUBBLE:
					{
						static const float TIP[3][2] = { { -0.5f, 0.3f }, { -0.62f, 0.86f }, { 0.0f, 0.4f } };
						const float d = std::min(box(x, y, 0.0f, -0.12f, 0.84f, 0.56f, 0.3f), polygon(x, y, TIP, 3));
						if (std::abs(y + 0.12f) < 0.12f && (std::abs(x) < 0.12f || std::abs(std::abs(x) - 0.42f) < 0.12f))
							return OUTLINE;
						return (d > 0.12f) ? NOTHING : (d > 0.0f) ? OUTLINE : color;
					}
					case ENVELOPE:
					{
						const float d = box(x, y, 0.0f, 0.04f, 0.88f, 0.6f, 0.08f);
						const float flap = std::abs(y - 0.18f + std::abs(x) * 0.78f);
						return (d > 0.12f) ? NOTHING : (d > 0.0f || (flap < 0.08f && y < 0.2f)) ? OUTLINE : (y < 0.14f - std::abs(x) * 0.78f) ? white : color;
					}
					case PEN:
					{
						const float u = (x - y) * 0.7071f;
						const float v = (x + y) * 0.7071f;
						const float shaft = box(u, v, 0.22f, 0.0f, 0.72f, 0.24f, 0.04f);
						static const float TIP[3][2] = { { -0.46f, -0.25f }, { -1.02f, 0.0f }, { -0.46f, 0.25f } };
						const float tip = polygon(u, v, TIP, 3);
						const float d = std::min(shaft, tip);
						return (d > 0.12f) ? NOTHING : (d > 0.0f) ? OUTLINE : (tip < 0.0f) ? ((u < -0.78f) ? OUTLINE : 0xfcd8a0) : (u > 0.66f) ? 0xfc8098 : (v < -0.06f) ? white : color;
					}
					case FEED:
					{
						for (int k = 0; k < 3; ++k)
						{
							const float cy = -0.6f + (float)k * 0.6f;
							const float d = std::min(circle(x, y, -0.66f, cy, 0.19f), box(x, y, 0.28f, cy, 0.62f, 0.15f, 0.08f));
							if (d < 0.1f)
								return (d > 0.0f) ? OUTLINE : (x < -0.4f) ? white : color;
						}
						return NOTHING;
					}
					case PERSON:
					{
						const float d = std::min(circle(x, y, 0.0f, -0.42f, 0.42f), (y > 0.12f) ? std::max(ellipse(x, y, 0.0f, 0.9f, 0.8f, 0.76f), y - 0.88f) : 1.0f);
						return (d > 0.1f) ? NOTHING : (d > 0.0f) ? OUTLINE : (y < 0.02f) ? white : color;
					}
					case BELL:
					{
						// The dome gets wider towards the rim
						const float half = (y < -0.2f) ? 0.5f : (0.5f + (y + 0.2f) * (y + 0.2f) * 0.55f);
						const float dome = std::max(std::min(circle(x, y, 0.0f, -0.3f, 0.5f), std::max(std::abs(x) - half, -0.3f - y)), y - 0.42f);
						const float rim = box(x, y, 0.0f, 0.45f, 0.82f, 0.13f, 0.1f);
						const float clapper = circle(x, y, 0.0f, 0.72f, 0.2f);
						const float knob = circle(x, y, 0.0f, -0.84f, 0.12f);
						const float d = std::min(std::min(dome, rim), std::min(clapper, knob));
						return (d > 0.12f) ? NOTHING : (d > 0.0f) ? OUTLINE : (clapper <= 0.0f && y > 0.58f) ? 0xe8a020 : (x < -0.12f && x > -0.36f && y < 0.3f) ? white : color;
					}
					case DICE:
					{
						const float d = box(x, y, 0.0f, 0.0f, 0.8f, 0.8f, 0.22f);
						const float side = std::abs(x);
						const float height = std::abs(y);
						const bool isDot = (circle(side, height, 0.42f, 0.42f, 0.16f) < 0.0f || circle(x, y, 0.0f, 0.0f, 0.16f) < 0.0f);
						return (d > 0.12f) ? NOTHING : (d > 0.0f || isDot) ? OUTLINE : (y > 0.55f) ? 0xb8c0d8 : white;
					}
					case FRAME:
					{
						// A photo
						const float d = box(x, y, 0.0f, 0.0f, 0.88f, 0.72f, 0.06f);
						if (d > 0.12f)
							return NOTHING;
						if (d > 0.0f)
							return OUTLINE;
						if (d > -0.14f)
							return white;
						if (circle(x, y, 0.38f, -0.26f, 0.16f) < 0.0f)
							return 0xfce040;
						return (y > 0.5f - std::max(0.0f, 0.62f - std::abs(x + 0.24f) * 1.3f) || y > 0.44f - std::max(0.0f, 0.3f - std::abs(x - 0.4f))) ? 0x30a050 : 0x68c0fc;
					}
				}
				return NOTHING;
			}
		}


		void paint(uint32_t* outPixels, int size, int what, uint32_t color)
		{
			const int SAMPLES = 5;
			for (int py = 0; py < size; ++py)
			{
				for (int px = 0; px < size; ++px)
				{
					uint32_t sums[3] = { 0, 0, 0 };
					uint32_t count = 0;
					for (int k = 0; k < SAMPLES * SAMPLES; ++k)
					{
						const float x = (((float)px + ((float)(k % SAMPLES) + 0.5f) / (float)SAMPLES) / (float)size) * 2.0f - 1.0f;
						const float y = (((float)py + ((float)(k / SAMPLES) + 0.5f) / (float)SAMPLES) / (float)size) * 2.0f - 1.0f;
						const uint32_t point = (what == OMOCHAO_FACE) ? shadeOmochao(x, y) : (what == WAWARIO_FACE || (what >= WAWARIO_LAUGHS && what < NUM_EMOJIS)) ? shadeWawario(what, x, y, size) : (what >= THUMB_UP) ? shadeSign(what, x, y, color) : (what <= SLEEP) ? shadeFace(what, x, y) : shadeThing(what, x, y);
						if (point == NOTHING)
							continue;
						sums[0] += (point >> 16) & 0xff;
						sums[1] += (point >> 8) & 0xff;
						sums[2] += point & 0xff;
						++count;
					}
					uint32_t pixel = 0;
					if (count > 0)
						pixel = ((count * 255 / (SAMPLES * SAMPLES)) << 24) | ((sums[2] / count) << 16) | ((sums[1] / count) << 8) | (sums[0] / count);
					outPixels[py * size + px] = pixel;
				}
			}
		}
	}
}

#endif
