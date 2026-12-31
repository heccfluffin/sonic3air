/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of who lives in the zones that only exist here (see header). All of them have been painted for this port
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeLocalsArt.h"


namespace n3ds
{
	namespace madelocals
	{
		namespace
		{
			// In the same order as the kinds of visitors
			const int NUM_KINDS = 17;
			const uint32 COLORS[NUM_KINDS][32] =
			{
				{ 0x000000, 0x002490, 0x004800, 0x006cd8, 0x009024, 0x24b4ff, 0x24d848, 0x48006c, 0x6c0000, 0x6c2490, 0x6c6cb4, 0x6cff6c, 0x6cffff, 0x904800, 0x904848, 0xb40000, 0xb448ff, 0xb4b4d8, 0xd86c6c, 0xd89000, 0xff2424, 0xff9090, 0xff90ff, 0xffb400, 0xffd8d8, 0xffff48, 0xffffff },
				{ 0x000000, 0x242448, 0x484890, 0x6c0000, 0x904800, 0x9090d8, 0xb40000, 0xb4b4d8, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x242448, 0x482400, 0x484890, 0x904800, 0xb40000, 0xb4b4ff, 0xd86c24, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x484890, 0x6c0000, 0x9090d8, 0xb40000, 0xb4b4ff, 0xd86c24, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffb448, 0xffff48, 0xffffb4, 0xffffff },
				{ 0x000000, 0x002490, 0x006cd8, 0x24b4ff, 0x482400, 0x6cffff, 0x904800, 0xb4b4ff, 0xb4ffff, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x24b46c, 0x48d890, 0x6cb4ff, 0xb4d8ff, 0xffffff },
				{ 0x000000, 0x004824, 0x006c48, 0x24b46c, 0x482400, 0x4890ff, 0x48d890, 0x6cb4ff, 0x904800, 0xb4d8ff, 0xd86c24, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x242448, 0x24246c, 0x484890, 0x6c0000, 0x6c6cb4, 0x9090d8, 0xb40000, 0xb4b4d8, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x24246c, 0x48486c, 0x48b4ff, 0x6c0000, 0x6c6c90, 0x9090d8, 0x90d8ff, 0xb40000, 0xb4b4d8, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffffff },
				{ 0x000000, 0x6c0000, 0xb40000, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x482400, 0x48486c, 0x6c6c90, 0x904800, 0xb4b4d8, 0xd86c24, 0xd89000, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x482400, 0x904800, 0xd86c24, 0xd89000, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x24246c, 0x48486c, 0x484890, 0x6c24b4, 0x6c6c90, 0x6c6cb4, 0xb448ff, 0xb4b4d8, 0xd86c24, 0xff90ff, 0xffb400, 0xffb448, 0xffff00, 0xffffff },
				{ 0x000000, 0x480090, 0x6c24b4, 0x904800, 0xb448ff, 0xb4b46c, 0xb4b4ff, 0xd89000, 0xd8d890, 0xff2424, 0xff90ff, 0xffb400, 0xffff48, 0xffffb4, 0xffffff },
				{ 0x000000, 0x242448, 0x24b4ff, 0x482400, 0x6c6c90, 0xb40000, 0xb448ff, 0xb4b4d8, 0xd86c24, 0xd89000, 0xff2424, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x002490, 0x006cd8, 0x24b4ff, 0x48486c, 0x6c2400, 0x6c6c90, 0x904800, 0xb40000, 0xb4b4d8, 0xd89000, 0xff90ff, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x480090, 0x48486c, 0x6c24b4, 0x6c6c90, 0x904800, 0xb448ff, 0xb4b4d8, 0xd89000, 0xff2424, 0xff9090, 0xff90ff, 0xffb400, 0xffff48, 0xffffff },
			};
			const int FIRST[NUM_KINDS + 1] = { 0, 12, 15, 20, 23, 28, 31, 34, 37, 39, 41, 48, 50, 52, 56, 60, 66, 68 };

			struct Picture
			{
				uint8 mKind, mWidth, mHeight;
				int16 mOriginX, mOriginY;
				const char* mPixels;			// A letter for each color, a dot for nothing; and how often, if it's more than once
			};
			const Picture PICTURES[] =
			{
				{ 0, 26, 44, 13, 44,
				  ".a24.av24a2v24a2v2u20p2a2v2u2A6u12p2a2v2u20p2a2v2u20p2a2v2u20p2a2v2p22a2v2p22a.a24.3a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5a"
				  "u3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6"
				  "au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3"
				  "x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 44, 13, 44,
				  ".a24.az24a2z24a2z2x20t2a2z2x2A6x12t2a2z2x20t2a2z2x20t2a2z2x20t2a2z2t22a2z2t22a.a24.3a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5a"
				  "x3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6"
				  "ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3"
				  "x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 44, 13, 44,
				  ".a24.al24a2l24a2l2g20e2a2l2g2A6g12e2a2l2g20e2a2l2g20e2a2l2g20e2a2l2e22a2l2e22a.a24.3a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5a"
				  "g3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6"
				  "ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3"
				  "x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 44, 13, 44,
				  ".a24.am24a2m24a2m2f20d2a2m2f2A6f12d2a2m2f20d2a2m2f20d2a2m2f20d2a2m2d22a2m2d22a.a24.3a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5a"
				  "f3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6"
				  "af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3"
				  "x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 44, 13, 44,
				  ".a24.aw24a2w24a2w2q20j2a2w2q2A6q12j2a2w2q20j2a2w2q20j2a2w2q20j2a2w2j22a2w2j22a.a24.3a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5a"
				  "q3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6"
				  "aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3"
				  "x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 44, 13, 44,
				  ".a24.ay24a2y24a2y2v20s2a2y2v2A6v12s2a2y2v20s2a2y2v20s2a2y2v20s2a2y2s22a2y2s22a.a24.3a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5a"
				  "v3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6"
				  "av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3"
				  "x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 41, 13, 41,
				  ".a24.av24a2v24a2v2u20p2a2v2u2A6u12p2a2v2u20p2a2v2u20p2a2v2u20p2a2v2p22a2v2p22a.a24.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u3"
				  "pr2k3a.6au3vA5u3pr2k3a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u3pr2k3a.6au3vA5u"
				  "3pr2k3a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.6ar2A2v5Ar3p3i2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 41, 13, 41,
				  ".a24.az24a2z24a2z2x20t2a2z2x2A6x12t2a2z2x20t2a2z2x20t2a2z2x20t2a2z2t22a2z2t22a.a24.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x3"
				  "tr2k3a.6ax3zA5x3tr2k3a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x3tr2k3a.6ax3zA5x"
				  "3tr2k3a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.6ar2A2z5Ar3t3n2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 41, 13, 41,
				  ".a24.al24a2l24a2l2g20e2a2l2g2A6g12e2a2l2g20e2a2l2g20e2a2l2g20e2a2l2e22a2l2e22a.a24.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g3"
				  "er2k3a.6ag3lA5g3er2k3a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g3er2k3a.6ag3lA5g"
				  "3er2k3a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.6ar2A2l5Ar3e3c2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 41, 13, 41,
				  ".a24.am24a2m24a2m2f20d2a2m2f2A6f12d2a2m2f20d2a2m2f20d2a2m2f20d2a2m2d22a2m2d22a.a24.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f3"
				  "dr2k3a.6af3mA5f3dr2k3a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f3dr2k3a.6af3mA5f"
				  "3dr2k3a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.6ar2A2m5Ar3d3b2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 41, 13, 41,
				  ".a24.aw24a2w24a2w2q20j2a2w2q2A6q12j2a2w2q20j2a2w2q20j2a2w2q20j2a2w2j22a2w2j22a.a24.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q3"
				  "jr2k3a.6aq3wA5q3jr2k3a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q3jr2k3a.6aq3wA5q"
				  "3jr2k3a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.6ar2A2w5Ar3j3h2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 0, 26, 41, 13, 41,
				  ".a24.ay24a2y24a2y2v20s2a2y2v2A6v12s2a2y2v20s2a2y2v20s2a2y2v20s2a2y2s22a2y2s22a.a24.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.5av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v3"
				  "sr2k3a.6av3yA5v3sr2k3a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v3sr2k3a.6av3yA5v"
				  "3sr2k3a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.6ar2A2y5Ar3s3o2a.5a22.3axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.2axz3A6z3x4t3n2a.3a22.6a18.4" },
				{ 1, 78, 56, 39, 56,
				  ".37a4.73ak2jda.72ak2jda.70a3k2jda3.66a2m2ak2jdalia2.62a2n2m2ak2jdali3a2.50a10n4m3a4l2i4ea10.31a9n14m5l4i4e2m9a9.17a5n19i18em12l6a5.9a3m5n8i3n12m5l4i4e2m7i3m2l11a3.4a2lm10i3m5n3i2n7"
				  "m5l4i4e2mli2l8i3l4i7a2.al3m8i3m7in11m5l4i4em2l5il7i3l2i9a2l3m8i3m7in11m5l4i3m4l5il7i3l2i9a.a2i17l5i2l7m5l4i10e8i3e11a2.4a3i16l12i18e4i3e13a3.9a5i9l10i22e15a5.17a9l14i18e6a9.31a38.5"
				  "6an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.72an2hfa.71a8.69af4c2b2a.68af4c2b2a.68af4c2b2a.68af4c2b2a.69a8.71an2hfa.72an2hfa.72an2hfa.7"
				  "2an2hfa.72an2hfa.72an2hfa.71a2n2hfa2.69afan2hfaca.67af2an2hfac2a.65af3an2hfaf2ca.62a2f3can2hfacf2ca2.59af3c2ban2hfac2f2c2a.57af3cb2a2n2hfa2c3fc2a.55af3cb2a.an2hfa.abc2f2ca.52a2f3cb"
				  "2a.2an2hfa.2abc2f2ca2.49af3c2ba2.3an2hfa.3a2c2f2c2a.47af3cb2a.5an2hfa.5ac3fc2a.45af3cb2a.7a4.7abc2f2ca.45afcb2a.20abc2fa.46acba2.22a2c2a.47a2.26a2.24" },
				{ 1, 76, 56, 38, 56,
				  ".38a3.38a9.25ak2ja.35a2lm7na9.16ak2jda.33al3m7n10a6.4a7k2gda.33al2m12n12a4n4m2ak2gda2.33aim9i11n12m2akjgal2a2.32a2i3m4i3m7n6i2n5m4a3l2i3a.33a2i5mi2m7ni3n8i2m4l4i4a.34a2i8m5in9i2nm4"
				  "il4i4ea2.34a2i9lmnin11m3il4i5em2a3.33a3i7l4in9m4l3ili4em5a4.32a3i2l4il4iln4m5l4i5em2im6a3.32a3l6il4il2m5l4i5eim4im6a3.32a4l6il3i2m2l5i4em2l2il3mim3l3a3.33a3l6i8l2im6l4il4i2l6a2.34a"
				  "4l2i15m2l5il5i2l6a2.36a4i20l8i2l3il2a2.38a5i11e6l6i3l2i5a2.37an2ha5i6e3i11l3i7a.36an2hfa.3a5ie15li9a.35an2hfa.8a6e15i5a.35an2hfa.14a9e9a2.36an2hfa.23a9.38an2hfa.70an2hfa.70an2hfa.7"
				  "0an2hfa.70an2hfa.70an2hfa.69a8.67af4c2b2a.66af4c2b2a.66af4c2b2a.66af4c2b2a.67a8.69an2hfa.70an2hfa.70an2hfa.70an2hfa.70an2hfa.70an2hfa.69a2n2hfa2.67afan2hfaca.65af2an2hfac2a.63af3an"
				  "2hfaf2ca.60a2f3can2hfacf2ca2.57af3c2ban2hfac2f2c2a.55af3cb2a2n2hfa2c3fc2a.53af3cb2a.an2hfa.abc2f2ca.50a2f3cb2a.2an2hfa.2abc2f2ca2.47af3c2ba2.3an2hfa.3a2c2f2c2a.45af3cb2a.5an2hfa.5a"
				  "c3fc2a.43af3cb2a.7a4.7abc2f2ca.43afcb2a.20abc2fa.44acba2.22a2c2a.45a2.26a2.23" },
				{ 1, 76, 56, 38, 56,
				  ".35a3.72ajgda.25a9.36ajkjda.16a9l6i3a2.34ajkjga7.4a6m4l7i9a.32a2jkjgal2i4a4m10l7i9a.30a2m2aj2gal2i4em7i11l3i6ea.30an2m3a3l3i4e2i2m4l9i3l2i2e3a2.30an3m5l4i5em2l2i3l8i2le5a2.30a2n4m5"
				  "il3i5em2l5il5i2e6a2.29a3n6i2m3lil3i4em2l4il2e2i2e6a2.27a4n6in3mim2l5i4m3l2ie4ie6a3.26a3n6in4in2m5l4i3m2i4e2ie6a3.26a3n6in4in5m5l4i10e5a3.26a3n6in4in9m4l3i11ea4.27a2n6i2m3nin9mnm2i1"
				  "4a3.29a2m2n2m2i2m5in7l2i2li12a4.30a2m6i2m7ni3l8i9a4.32a2m7i3m6l7i2l5i3a5.35alm9i11l9a5nhfa.35al2m8i9l7a5.3an2hfa.35al3m2i14la6.8an2hfa.36a2i9a9.14an2hfa.38a9.23an2hfa.70an2hfa.70an"
				  "2hfa.70an2hfa.70an2hfa.70an2hfa.70an2hfa.69a8.67af4c2b2a.66af4c2b2a.66af4c2b2a.66af4c2b2a.67a8.69an2hfa.70an2hfa.70an2hfa.70an2hfa.70an2hfa.70an2hfa.69a2n2hfa2.67afan2hfaca.65af2an"
				  "2hfac2a.63af3an2hfaf2ca.60a2f3can2hfacf2ca2.57af3c2ban2hfac2f2c2a.55af3cb2a2n2hfa2c3fc2a.53af3cb2a.an2hfa.abc2f2ca.50a2f3cb2a.2an2hfa.2abc2f2ca2.47af3c2ba2.3an2hfa.3a2c2f2c2a.45af3"
				  "cb2a.5an2hfa.5ac3fc2a.43af3cb2a.7a4.7abc2f2ca.43afcb2a.20abc2fa.44acba2.22a2c2a.45a2.26a2.23" },
				{ 2, 45, 41, 27, 41,
				  ".21a12.14a.17ao2n4l4i2a.12aga.3a3.10ao2n4l4i2a.12aoga.aj2fa.8ao3n4l4i3a.10ag2ogaj4fa2.6ao3n4l4i3a.11ag2aj7fa.5a16.12a2j9fa2.2ah8e8a.11aj12fa.ah8e8a.10afj13a.aj2hd8j2e3a.9af3j11a.am"
				  "j4d5j4e4a.9af3j9a.2amh2j4aj4a3e3a.10af3j7a.3amh2aoj2oj2ao4ae2a.11af2j6aga.2amhao5a2o5ae2a.11acf2j4agoga2m2ao6ao6gaeca.11acf2j2a2g2ogam2aoa2o3aoa2o3gaeca.12af3a.2ag2oam2aoa2o2gaoa2o"
				  "2g2aeca.13afa.4ag2am2aoa2o2gaoa2o2g2aeca.14a.6a2m3hao2g3a2o2g3ae2c2a.21am3hdag4adag4ae2c2a.21am3hd2a4d3a4be2c2a.20am4hd12b2e2c3a.19am4hd3od2o2d2odb2e2c3a.19am4hd3od2o2d2odb2e2c3a.1"
				  "9am4d4od2o2d2odb3ec3a.18am5d13b3ec4a.17am5d13b3ec4a.17am5h8e9c4a.15a32.12ao6n8l9i9a.11ao6n8l9i9a.11ao6n8l9i9a.10ao7n8l9i9ea.9an2l9i9e14a.9an2l9i9e14a.10a34.11al2n2l5i5a.2ano7nl3i2a"
				  ".12ail3i8a.3an3o3n2l2i4a.13a2i8a2.4al2n2l5i5a.15a8.7ail3i8a.32a2i8a2.35a8.5" },
				{ 2, 36, 47, 18, 47,
				  ".3a3.32agoga.31agoga.a3.28aoga2f2ca.27a3j3f2ca.24a2j6f3a.23aj9f2a12.12afj9ao2n4l4i2a.12aj9ao2n4l4i2a.12aj8ao3n4l4i3a.11afj7ao3n4l4i3a.12aj7a16.12aj6ah8e8a.11aj6ah8e8a.11afj4a2j2hd8"
				  "j2e3a.12aj2a3mj4d5j4e4a.12a2.2amh2j4aj4a3e3a.16amh2aoj2oj2ao4ae2a.16amhao5a2o5ae2a.15am2ao6ao6gaeca.14am2aoa2o3aoa2o3gaeca.14am2aoa2o2gaoa2o2g2aeca.14am2aoa2o2gaoa2o2g2aeca.13am3ha"
				  "o2g3a2o2g3ae2c2a.12am3hdag4adag4ae2c2a.12am3hd2a4d3a4be2c2a.11am4hd12b2e2c3a.10am4hd3od2o2d2odb2e2c3a.10am4hd3od2o2d2odb2e2c3a.10am4d4od2o2d2odb3ec3a.9am5d13b3ec4a.8am5d13b3ec4a.8a"
				  "m5h8e9c4a.6a32.3ao6n8l9i9a.2ao6n8l9i9a.2ao6n8l9i9a.ao7n8l9i9ea2n2l9i9e14a2n2l9i9e14a.a34.2al2n2l5i5a.2ano7nl3i2a.3ail3i8a.3an3o3n2l2i4a.4a2i8a2.4al2n2l5i5a.6a8.7ail3i8a.23a2i8a2.26"
				  "a8.5" },
				{ 2, 36, 50, 18, 50,
				  ".17a2.33aoga.32aoga.32aoga.29a10.25ajk4j2f2ca.24ak5j2f2ca.24ak5j2f2ca.23ajk5j2f2c2a.22a14.22ao2n4l4i2a.22ao2n4l4i2a.21ao3n4l4i3a.20ao3n4l4i3a.20a16.19ah8e8a.18ah8e8a.18aj2hd8j2e3a."
				  "17amj4d5j4e4a.16amh2j4aj4a3e3a.16amh2aoj2oj2ao4ae2a.16amhao5a2o5ae2a.15am2ao6ao6gaeca.14am2ao2a2o2ao2a2o2gaeca.14am2ao2a2ogao2a2og2aeca.14am2ao2a2ogao2a2og2aeca.13am3hao2g3a2o2g3ae"
				  "2c2a.12am3hdag4adag4ae2c2a.12am3hd2a4d3a4be2c2a.11am4hd12b2e2c3a.10am4hd3od2o2d2odb2e2c3a.10am4hd3od2o2d2odb2e2c3a.10am4d4od2o2d2odb3ec3a.9am5d13b3ec4a.8am5d13b3ec4a.8am5h8e9c4a.6a"
				  "32.3ao6n8l9i9a.2ao6n8l9i9a.2ao6n8l9i9a.ao7n8l9i9ea2n2l9i9e14a2n2l9i9e14a.a34.2ano7nl3i2a.2ano7nl3i2a.2an3o3n2l2i4a.2an3o3n2l2i4a.2al2n2l5i5a.2al2n2l5i5a.3ail3i8a.4ail3i8a.5a2i8a2.6"
				  "a2i8a2.8a8.10a8.5" },
				{ 2, 36, 47, 18, 47,
				  ".30a3.32ao2ga.27a3.aog2a.26ak3a2oga.26ak6a3.26ak6jf2a2.13a12k5j2f2c2a.11ao2n4l4i2ak4j2fc3a.11ao2n4l4i2ak3j2f2c2a.11ao3n4l4i3ak2j2f2c2a.11ao3n4l4i3akj2f2c3a.11a16kj2f2c2a.11ah8e8aj2"
				  "f2c2a.11ah8e8ajf2c3a.11aj2hd8j2e3a2f2c3a.10amj4d5j4e4a3c2a.11amh2j4aj4a3e3a.2a2.12amh2aoj2oj2ao4ae2a.16amhao5a2o5ae2a.15am2ao6ao6gaeca.14am2ao3a2oao3a2ogaeca.14am2ao3a2gao3a2g2aeca"
				  ".14am2ao3a2gao3a2g2aeca.13am3hao2g3a2o2g3ae2c2a.12am3hdag4adag4ae2c2a.12am3hd2a4d3a4be2c2a.11am4hd12b2e2c3a.10am4hd3od2o2d2odb2e2c3a.10am4hd3od2o2d2odb2e2c3a.10am4d4od2o2d2odb3ec3a"
				  ".9am5d13b3ec4a.8am5d13b3ec4a.8am5h8e9c4a.6a32.3ao6n8l9i9a.2ao6n8l9i9a.2ao6n8l9i9a.ao7n8l9i9ea2n2l9i9e14a2n2l9i9e14a.a34.2ano7nl3i2a.2al2n2l5i5a.2an3o3n2l2i4a.3ail3i8a.3al2n2l5i5a.4"
				  "a2i8a2.5ail3i8a.7a8.8a2i8a2.26a8.23" },
				{ 2, 45, 41, 18, 41,
				  ".12a12.32ao2n4l4i2a.17a.13ao2n4l4i2a.10a3.3aoa.11ao3n4l4i3a.8ak3a.ao2a.11ao3n4l4i3a.6a2k5ao2g2a.10a16.5ak8ag2a.10ah8e8a.2a2k8j2a2.11ah8e8a.ak9j3fa.11aj2hd8j2e3a.ak8j2f3ca.9amj4d5j4"
				  "e4a.ak6j2f3c3a.8amh2j4aj4a3e3a.2ak4j2f3c3a.9amh2aoj2oj2ao4ae2a.3ak2j2f3c3a.10amhao5a2o5ae2a.2aoaj2f3c3a.10am2ao6ao6gaeca2o2gaf3c4a.10am2ao3a2oao3a2ogaecao2g2a2fc4a.11am2ao3a2gao3a2"
				  "g2aecaog2a.2ac3a.12am2ao3a2gao3a2g2aecag2a.4aca.12am3hao2g3a2o2g3ae2c2a2.6a.13am3hdag4adag4ae2c2a.21am3hd2a4d3a4be2c2a.20am4hd12b2e2c3a.19am4hd3od2o2d2odb2e2c3a.19am4hd3od2o2d2odb2"
				  "e2c3a.19am4d4od2o2d2odb3ec3a.18am5d13b3ec4a.17am5d13b3ec4a.17am5h8e9c4a.15a32.12ao6n8l9i9a.11ao6n8l9i9a.11ao6n8l9i9a.10ao7n8l9i9ea.9an2l9i9e14a.9an2l9i9e14a.10a34.11ano7nl3i2a.2al2"
				  "n2l5i5a.11an3o3n2l2i4a.3ail3i8a.12al2n2l5i5a.4a2i8a2.14ail3i8a.7a8.17a2i8a2.35a8.32" },
				{ 3, 40, 41, 20, 41,
				  ".6a2.24a2.10a2n2a2.20a2n2a2.7an4lga.18an4lga.6an4lga.18an4lga.6alnl2g2a.18alnl2g2a.6al3g3a.18al3g3a.7a2g2a3.18a3g2a2.10a2glga.4a8.4al2ga2.14a24.13a6o18a6.8a3o28a3.5a2o32a2.3a2o34a2"
				  ".am2ao32ah2a2m3ao30ah3a.ak3a3o24a3h3a.2a2k5a6o12a6h5a2.2aia2h9a12h9a2ca.2ai3a4h3a4h8a4h3a4c3a.2ai6ja8h6a8ec6a.2ai6j2ao2ca12co2ae2c6a.2ai6jao5ca3i2a3co4faec6a.2ai2oi3jao7fai2ao7faec"
				  "3oc2a.2ai2oi3jao4a3fai2aoa3o3faec3oc2a.3aio2i2jao4a3fai2aoa3o2f2aec2o2ca.4aio2i2jao4a3fai2aoa3of3aec2o2ca.4ai2oi2jao4a3fai2aoa3f4aec2oc2a.4ai2o2ijoaf6aoi2oaf6aoeco2c2a.4ai3oijojaf4"
				  "ajoi2oiaf4aeoecoc3a.4ai3oijoj2a4j2oi2oi2a4e2oecoc3a.4ai3o4j8o4i3e5o4c3a.4ai4o2j9io2i4e6o2c4a.3a2i4o2j9io2i4e6o2c4a2.2a38.2akm16k8h11a.adak19h15a4d2a3h28a3b2a2d2ba7h18a7d2ba2dba2.2a"
				  "26.2abdba.a4.3a4.a14.aba2.3aba2.4a.6a.18a.6a.3" },
				{ 3, 46, 30, 23, 30,
				  ".3a2.14a8.14a2.4a2n2a2.5a22.5a2n2a2.an4lga7o18a7n4lga2n4la3o28a3n3lga2lnl2a2o32a2l2g2a2l3a2o34a2g3a.a3m2ao32ah2a3.4am3ao30ah3a.7ak3a3o24a3h3a.8a2k5a6o12a6h5a2.8aia2h9a12h9a2ca.8ai3"
				  "a4h3a4h8a4h3a4c3a.8ai6ja8h6a8ec6a.8ai6j2ao2ca12co2ae2c6a.8ai2oi3jao5ca3i2a3co4faec3oc2a.8ai2oi3jao7fai2ao7faec3oca.10aio2i2jao4a3fai2aoa3o3faec2o2ca.10ai2oi2jao4a3fai2aoa3o2f2aec2o"
				  "c2a.10ai2o2ijao4a3fai2aoa3of3aeco2c2a.10ai3oijao4a3fai2aoa3f4aecoc3a.10ai3o4af6ao4af6ao4c3a.10ai4o2j2af4ajio2i2af4ae2o2c4a.9a2i4o2j3a4j2io2i3a4e3o2c4a2.8a38.8akm16k8h11a.7adak19h15"
				  "aba.6ad2a3h28a3dba.6adba8h18a7bdba.7a4.3a24.3aba2.10a.6a.2a14.2a.6a.6" },
				{ 3, 40, 44, 20, 44,
				  ".9a2.18a2.16a2n2a2.14a2n2a2.13an4lga.12an4lga.12an4lga.12an4lga.12alnl2g2a.12alnl2g2a.12al3g3a.12al3g3a.13a2g2a2.14a2g2a2.16a2ga.14ala2.18ag3a.12al2ga.19alga.12alga.20alga.2a8.2alg"
				  "a.19a22.14a6o18a6.8a3o28a3.5a2o32a2.3a2o34a2.am2ao32ah2a2m3ao30ah3a.ak3a3o24a3h3a.2a2k5a6o12a6h5a2.2aia2h9a12h9a2ca.2ai3a4h3a4h8a4h3a4c3a.2ai6ja8h6a8ec6a.2ai6j2ao2ca12co2ae2c6a.2ai"
				  "2oi3jao5ca3i2a3co4faec3oc2a.2ai2oi3jao7fai2ao7faec3oc2a.3aio2i2jao4a3fai2aoa3o3faec2o2ca.4aio2i2jao4a3fai2aoa3o2f2aec2o2ca.4ai2oi2jao4a3fai2aoa3of3aec2oc2a.4ai2o2ijao4a3fai2aoa3f4a"
				  "eco2c2a.4ai3oijoaf6aoi2oaf6aoecoc3a.4ai3o4jaf4ajo4iaf4aeo4c3a.4ai4o2j3a4j2io2i3a4e3o2c4a.4ai4o2j9io2i4e6o2c4a.4a36.3akm16k8h11a.3ak19h15a.5a3h28a3.6ada6h18a6ba.6ad2ba26dba2.6ad2ba2"
				  ".ad2a14ba2.abdba2.6ad2ba2.ad2ba2.8ad2ba2.ad2ba2.6ad2ba2.ad2ba2.8ad2ba2.ad2ba2.7a4.3a4.10a4.3a4.4" },
				{ 4, 55, 33, 29, 22,
				  ".35a.53ada3.49ad5a2.47ad7a3.44ad7c3a4.39ad7c8a2.37ad7c7b3a.35ad7c8b2a.36ad7c7b2a.32a2.3ad6c8ba.32a9d4c7b2a.10a.21a5o4ad2c8b3a.8a3.21a7o2adc7b5a.7ag2a.12a2.5a3o2a5hac7b5a2.6ag3a2.9a"
				  "lka5lkao7hac6b5ao2a2.3ag4ea3.7alkal2kalao2a2o4h2ac5b3a2o3nma.2ag4ean2a3.4alkal2kalao2a2o3h3ac4b3a2o3nmj2a.ag4ean5a3.alkal2kalkaoa2o2h3ac5ba2.ao3mj3a2g5ean8a2lkal2kalkaoa2oh4a3c2bab"
				  "a2o3mj3a.ag5ean9a3oa3oa2fah6ad3a3cba3omj3a.2ag5e2am8ao6adf3ah4afd4c3b2aoaj3a.3ag5e2am8ao6adf4a4fd4c3b3aoaj2a.4ag4e3am8am6ad4f3d6c4b3ama3.5ag4e3am8aj6ad3i6fdc5b4aja.7ag3e3am9aj7adi6"
				  "f3dc3b4a3.8aeg2e3aj8a10ca14b3a.11ae5aj5a3.10ao14aba.12ae5aj2a3.13ao14a2.13ae5a3.16am14a.15ae3a2.18aj14a.15ae2a.21a14.16a3.53a.51" },
				{ 4, 55, 24, 29, 13,
				  ".26a2.52a9.24a.21a5o4a.22a3.21a7o2a.13a.7ag2a.12a2.5a3o2a5ha2.10aoa.6ag3a2.9alka5lkao7hada3.7ao2a2.3ag4ea3.7alkal2kalao2a2o4h2a5.5ao3nma.2ag4ean2a3.4alkal2kalao2a2o3h3ac4a.3ao3nmj2"
				  "a.ag4ean5a3.alkal2kalkaoa2o2h3ac5ba.2ao3mj3a2g5ean8a2lkal2kalkaoa2oh4ac4b3a2o3mj3a.ag5ean9a3oa3oa2fah6ac5b4a2omj3a.2ag5e2am8ao6adf3ah4ac5b7aj3a.3ag5e2am8ao6adf4a4c6b8aja.4ag4e3am8a"
				  "m6ad4f2ac7b10a.5ag4e3am8aj6ad3i3ac7b11a.4ag3e3am9aj7adi5ac5b8a4.5aeg2e3aj8a10ca7c4b9a.8ae5aj5a3.10ao6ac3b10a.8ae5aj2a3.13ao7ac2b4a2b4a.8ae5a3.16am7acb4a2.a2b3a.8ae3a2.18aj8ab3aja.3"
				  "ab2a.8ae2a.21a10ba3.5a2ba.7a3.32a.10a.9a.51" },
				{ 4, 55, 36, 29, 23,
				  ".41a6.43a6d2c4a.41ad7c4a.41ad8c4a.41ad7c5a.41ad7c4a3.39ad7c8a2.37ad7c7b3a.35ad7c8b2a.36ad7c7b2a.9a.22a2.3ad6c8ba.9a3.20a9d4c7b2a.9ag2a.19a5o4ad2c8b3a.8ag3a.19a7o2adc7b5a.6ag4a2.19a"
				  "o2a5hac7b5a2.5ag4ea3.17ao7hac6b5ao2a2.3ag4eao2a2.6a2.5a2o2a2o4h2ac5b3a2o3nma.2ag4ean4a2.3alka5lao2a2o3h3ac4b3a2o3nmj2a2g5ean6a2.alkal2kalkaoa2o2h3ac5ba2.ao3mj3a2g5ean8a2lkal2kalkao"
				  "a2oh4a3c2baba2o3mj3a.ag5e2an8a3oa3oa2fah6ad3a3cba3omj3a.2ag5e2am8ao6adf3ah4afd4c3b2aoaj3a.3ag5e2am8ao6adf4a4fd4c3b3aoaj2a.4ag4e3am8am6ad4f3d6c4b3ama3.5ag4e3am8aj6ad3i6fdc5b4aja.7ag"
				  "4e3am8aj7adi6f3dc3b4a3.8ag3e3aj8a10ca14b3a.10aege4aj6a2.10ao14aba.12ae5aj4a2.12ao14a2.13ae5aj2a2.14am14a.14ae5a3.16aj14a.14ae4a2.19a14.16ae3a.50ae2a.51a3.53a.51" },
				{ 4, 15, 19, 7, 10,
				  ".9a.13aoa.11ao3a2.9ao5a.8ao6a.7ao6a.7ao5a.8ao2ao2a.8ao2a2oa.8ao2a.a.5a5o2a.6al3k2aoa.5al4k3a2.4al5k3ea.4akl3k4ea.4ak7e2a.5ak4e3a.7ae5a.9a5.7" },
				{ 4, 15, 19, 7, 10,
				  ".9a.13aoa.11ao3a2.9ao5a.8ao6a.7ao6a.7ao5a.8ao2ao2a.8ao2a2oa.8ao2a.a.5a5o2a.6ao3n2aoa.5ao4n2ma2.4ao5n2mja.4ano3n2m2ja.4an4m3j2a.5am4j3a.7aj5a.9a5.7" },
				{ 5, 60, 29, 30, 29,
				  ".27a6.9a3.39a3f6a3.4a2b3a.37af10e2a4b6a.34a2f12ea2cab6a.33af14ac3a2b4a.33af14ac4a2b2a2.34af13ac6a4.34af15ac5af3a3.29a2f16ac4ad2f3e2a.26a2f18a2ca2d3f4e2a.23a2f20ea3ed3f4e3a.21af22e5"
				  "d4f3e4a.19af22e6d4f3e4da.17af23e5d5f3e4d2a.16af22e6d5f2e5d2a.15af22e6d6f2e4d3a.14a2f8ef12e6d7fe5d4a.11a2f10ef10e7d8fe5d4a2.8a2f12e2f7e8d9e5d5e2a2.5af15e15d9e5d6e3da.3af16e14d10e4d7"
				  "e3d2a.2af6ef9de12d11e4d7e3d2a.af7e2f7e2de9d12e3d8e4d3a2f8e11d2e4d14e3d9e3d4a2f8e11d20e2d10e2d5a2ef7e11d19ed11e2d6a2e58a2e58a.a58." },
				{ 5, 12, 11, 6, 5,
				  ".3a6.5af5ea.3af6e2a.af7e2da2f7e2da2f6e2d2a2f4e3d3a2e6d4a.ae2d6a.3ad6a.5a6.3" },
				{ 5, 7, 7, 3, 3,
				  ".a5.af4ea2f4ea2f3eda2e3d2a2d5a.a5." },
				{ 6, 28, 66, 14, 66,
				  ".13a2.25an2a.24an2a.21a4n2a4.17ao3an2an2la.16ao4n5la.17a4n2a4.20aon3a.21ao2a2n2a.19ao3a2n3a.19aoaodana.21a2oda2.23aoda.23adodca.22aod2ca.22aod2ca.22aod2ca.21ao2d2c2a.20ao2d2c2a.19a"
				  "god3c3a.18ao2d3c3a.18aod4c3a.17ao2d4c3ba.16aogd4c3ba.15ag3d4c3b2a.14aga2d4c2a2ba.15a.ad2a2c2a.a.17aoada2caca.17ado2ad2ac3a.16ao2d4c4a.15ao3d4c5a.13ago2d5c5ba.12ao2d6c5ba.11aogad6c4"
				  "ab2a.11a3d4a2c4a3.15ad3a2c3a.17aoadad2acaca.15ao3ad3cac3a.13ao4d4c6a.11ago3d5c7a.10ao2d7c7a.9ao2gd7c7ba.7aogagd7c6ab2a.5aoa2.ad5a2c5a.a2ba.3aga.4ad3ad2ac3a.4aba.3a.4aoadad3cacaca.4"
				  "a.8ao3ad4c2ac3a.11ao4d5c7a.9ao3d7c8a.7ao3d8c9a.5ao2gd9c9ba.3aogagd9c7a2b2a.aga2.ad7a2c6a.2a2ba.a.4ad5amkac4a.5a.8ad3a6c2a.16a4m2kea3.20am2kea.22am2kea.22am2kea.19a12.14a2o8j3ha2.11"
				  "ao10j3h2fa.9ajo9j3h3f2a.8aj10h5f3a.9ah2j2h7f5a.11a16.6" },
				{ 6, 51, 50, 10, 50,
				  ".43a2.48an2a.47an2a.45a.an2a.a3.40aoa2n2a2n2la.38ao4n6a.40ao3n4a2.38a7n4a.30a9do2d2aonan3a.27a2g2o8d2cao2na2n2a.26ago9d2c2a2o2a.2ana.27agd8c3a.2a2.4a.27ad8c4a.30a8d6c5a.30ago5ad5c6"
				  "a.30ag2o6a3dc6a.32a2gd7ac6a.34ad7ac6a.34ad8ca4b2a.31a4d7c5aba.27a5go2ad6c5aba.27ago8a4c7a2.28ag2o7d3ac7a.30a3d9ac6a.33ad8ac7a.33ad8ca5cba.33ad7c6aba.31a4d7c6aba.28a3go3a5dc7aba.25a"
				  "3o10dac8a2.25ao9d5ac8a.27a4gd9ac8a.30agd9ac4a2cba.30ad10ca4ca2ba.31ad9c6a2ba.31ad8c8aba.31ad4a3dc8a2.33a4mkac9a.36a6c9a.35am2keac8ba.35am2keac4a4ba.35am2iea5.3ab2a.33akakiea.8aba.3"
				  "0a12.7a2.28a2o8j3ha2.5aba.26ao10j3h2fa.5a.26ajo9j3h3f2a.31aj10h5f3a.32ah2j2h7f5a.34a16.33" },
				{ 6, 31, 65, 16, 65,
				  ".4a2.28aona.27aon2a4.24an2an3a.20a4n5a.20ao4n4a.21ao4n4a.22a4n5a.23aon2an3a.22aonadan2a.22aonadca2.24a3oda.27aodca.26aodca.26aodc2a.25aod2c2a.24ao2dc2a.24ao2dc3a.23ao2dc4a.22aod3c4"
				  "a.21aod3c4a.20agod3c4ba.19ao2d3c5ba.18ao2d4c3a2ba.17aogd3ac3a.a.18aoad3a2c2a.21a3d2ada2ca.21aoadadc4a.20ao2ad2c5a.18ao3d3c6a.17ao2d4c6ba.16ao2d5c4a2ba.14ao2d6c4a.a.15aoad5ac4a.16ag"
				  "2a2d3adac2a2.16aga.a2d2adcacaca.16a.adoa2d3cac3a2.16ao3d4c7a.14ao3d5c7ba.13ao2d6c8ba.11ao3d6c6a2b2a.10ao2d7c6a.a2.10aog2d6a2c4a.13aoga3d4ad2ac3a2.12aga.2a2d3ad2cacac2a.12a.2adoadad"
				  "3c2ac4a.13ado3ad4c8a2.11ao3d6c9ba.9ao3d7c9b2a.7ao3d8c8a2b2a2.4ao3gd9c6a.2a2b2a.2agogagd7a2c5a.5a2.3aoa2.ad6akiac3a.10aga.4ad4a7ca.11a.6a2da2m2iea.a.21a.am2kea.25am2kea.25am2a3.22a1"
				  "2.17a2o8j3ha2.14ao10j3h2fa.12ajo9j3h3f2a.11aj10h5f3a.12ah2j2h7f5a.14a16.7" },
				{ 7, 33, 44, 16, 44,
				  ".14a4.28aioida.25a3ioida2.22a2g3a4d2a2.17a3g8d4ca.15a4g8d4c2a.14a8g4d4c3a.14ag2a5g3d4c3a.13ag2ao5ag2d4c3ba.12ag2a4o2ag2d3c4ba.12agoa4oiaid4c3b2a.12ao2a4i2aifd2c4b2a.11aoaoa4i2aif2c"
				  "4b3a.11a2naoai3ai2f2c3b4a.9a2n3ao2a3i2f3c2b5a.8am5ai6f4cb5a2.7aj6ai4f5b7a2.8a26.9al21a3.8al18a3d2a.8al17agd4a2.7ak16ag2d4ca.7ah16ag2d4ca.7ae16a2gd4ca.7a19gd4c2a.6ado11i4a2gd4c2a.6a"
				  "do10i5fagd4c2a.6ado10i5fagd4c3a.5ado9i5f3ad4c3a.5ado8i6f3ad4c3a.5acio6i6f4ad4c4a.4aci12f5bad3c4a.5ai11f6ba2d2c4a.5ai10f7b2a2dc4ba.5ai8f7b5ac4a.4a3i7f8b4a.aca2.4ao3af13b5a.2a.5ano4a"
				  "f11b5a.9an3on2af9b4a2ja.8am6j2f7b4am2j2a.8a2j7a10mj4a.10a8.2am4j6a.22a2j6a2.25a6.10" },
				{ 7, 33, 44, 16, 44,
				  ".14a4.28aioida.25a3ioida2.22a2g3a4d2a2.17a3g8d4ca.15a4g8d4c2a.14a8g4d4c3a.14ag2a5g3d4c3a.13ag2ao5ag2d4c3ba.12ag2a4o2ag2d3c4ba.12agoa4oiaid4c3b2a.12ao2a4i2aifd2c4b2a.11aoaoa4i2aif2c"
				  "4b3a.11a2naoai3ai2f2c3b4a.9a2n3ao2a3i2f3c2b5a.8am5ai6f4cb5a2.7aj6ai4f5b7a2.8a26.9al21a3.8al18a3d2a.8al17agd4ca.7ak16ag2d4c2a.6ah16ag2d4c2a.6ae16a2gd4c3a.5a19gd4c4a.4ado11i4a2gd4c4b"
				  "a.3ado10i5fagd4c4a.4ado10i5fagd4c3a.5ado9i5f3ad4c2a.6ado8i6f3ad4ca.7acio6i6f4a7.7aci12f5bak3ha.8ai11f6baka3.9ai10f7b2ab2a.10ai8f7b5a.11ai7f8b4a.12a2f13b5a.10a2o2af11b5aja.8ao5af9b4"
				  "a2j2a.7ano5n2f7b4aj4a.7an5m3ja10j3a2.9am4j6a.2a8.12a2j6a2.25a6.22" },
				{ 7, 47, 28, 24, 28,
				  ".36a.45aga.42a2g3a.40ag6a.16a4.18ad8a.12a3g2d2a3.13a2d9a.4a.6ag6d3ca.a11d10a.3a2ca.4a4g5d3cak6h2a2d10a.2a2c3a.3ag3a4g2d3cahk6had10a2.ac5a.2adg3aoa3gd3c2ak6h2ac8ac2a2c5a.2ag3ao5ad2c"
				  "3ahk6hac7ac4bac4a.2ag2oa4oiad2c3bak6h2ac5adc5bac2a.3adaoa4oiadc3b2ahk6hac4ad2c5b2aca.3a2oa5i2ac4b2a2k6h2ac2ad2c6b2aca.3an2aoai3af2c2b3a2hk6habad2c6b4a2.2am3ao2a3f3cb4agak6h2adc7b5a"
				  "2.am4ai4f3cb5agahk6hac7b6a.3a3jai3f4b5ao3ak5a2i7f2b5a.6af7b5ao4ahk2a2i8f4b3a.8abf3b6ao6a3oi8f5b3a.9a3b4a3o7i10f7b2a.13a4i18f9ba.6a2.7ai17f11a2.6ak2a.7afi10f15a.8ak3a37.7ak3al35a.7a"
				  "2kak35a.9a37.6" },
				{ 8, 53, 44, 28, 44,
				  ".41a4.48am3la.47am3la.40a4.2am3l2ia.36a3h4a4l3ia.35a2o6h4ai4a.32a3o9h3a6.31a3o10a2h2a4.32a6o5a4h2d3a.19a2.11ao2a4o3a4h3d3fa.17adfa2.9aoao4aoao4ah2d3fa.16ad2f3a.7ahao5jao5jad4f2a.14"
				  "ad3f2a.8ahaoa2o2jaoa2o2jad4f2a.13ahd3f2a.8ahaoa2oj2aoa2oj2ad3f3a.13ahd3fa.9ahaoa2oj2aoa2oj2ad2f4a.12ah2d3a.9a7j2a5j2a10.10ah3d3a.5a4o5aj2an3aj2an4k6a2.7ah4d2a.5am3ao5na2n5a2n5k6aia"
				  ".6ah4d2a.5am3ao5n15k6aia.6ah4da.6am4a26i2a.6ah4da.5am9l12i13a.4aoh4da.5am9l12i13a.4aoh4da.5am4am4l12i13a.4aoh4da.5ama3oam3l12i13a.4aoh4da.3a4o4am3l12i13a.4aoh4da.a2o6j2ai13e15a.3ao"
				  "2h4da2o5j2f2cai13e16a.2ao2h4da2oj2f2c3a2li13e16a.2ao2h4da2f2c2a4l3i13e16a.2ao2h4da2ca40.2ao2h4d2a2.2ab3g3b3g3b3g3b3g3b3g3b3g3a.2ao2h4d2a.3aba5oja9oja9oja5ga.2ao2h4d3a.2aba.ao4jfa.3"
				  "ao4jfa.3ao4jfa.aga.2ah3d3f3a.2aba2o5j2fa.ao5j2fa.ao5j2fa2ga.ah4d3f4a.aba2o5jf2a.ao5jf2a.ao5jf2a2ga.ah4d3f4a.abajo4j2f2cajo4j2f2cajo4j2f2caga.a15baj6afc2aj3aj2f2c2aj6afc2aga5n4a4n3a"
				  "ba2j4a3ca.aja3f2c2a.aj4a3ca2ga6n4a4n2aba2f5ac2a.af2af2c3a.af5ac2a2ga2na4n4a4naba.ac6a.3ac6a.3ac6a.aga.a15ba5c2a9c2a9c2a5ga.15ab3g3b3g3b3g3b3g3b3g3b3g3a.15ab3g3b3g3b3g3b3g3b3g3b3g3a"
				  ".16a36." },
				{ 8, 53, 44, 28, 44,
				  ".41a4.48ao2n2a.47ao2n2a.40a4.2ano2n2ka.36a3h4a4n3ka.35a2o6h4ak4a.32a3o9h3a6.31a3o10a2h2a4.32a6o5a4h2d3a.19a2.11ao2a4o3a4h3d3fa.17adfa2.9aoao4aoao4ah2d3fa.16ad2f3a.7ahao5jao5jad4f2a"
				  ".14ad3f2a.8ahaoa2o2jaoa2o2jad4f2a.13ahd3f2a.8ahaoa2oj2aoa2oj2ad3f3a.13ahd3fa.9ahaoa2oj2aoa2oj2ad2f4a.12ah2d3a.9a7j2a5j2a10.10ah3d3a.5a4o5aj2an3aj2an4k6a2.7ah4d2a.5am3ao5na2n5a2n5k6"
				  "aia.6ah4d2a.5am3ao5n15k6aia.6ah4da.6am4a26i2a.6ah4da.5am9l12i13a.4aoh4da.5am9l12i13a.4aoh4da.5am4am4l12i13a.4aoh4da.5ama3oam3l12i13a.4aoh4da.3a4o4am3l12i13a.4aoh4da.a2o6j2ai13e15a."
				  "3ao2h4da2o5j2f2cai13e16a.2ao2h4da2oj2f2c3a2li13e16a.2ao2h4da2f2c2a4l3i13e16a.2ao2h4da2ca40.2ao2h4d2a2.2ag3b3g3b3g3b3g3b3g3b3g3b3a.2ao2h4d2a.3aga5oja9oja9oja5ba.2ao2h4d3a.2aga.ao4jf"
				  "a.3ao4jfa.3ao4jfa.aba.2ah3d3f3a.2aga2o2ao2j2fa.ao5ajfa.ao2ao2j2fa2ba.ah4d3f4a.aga2oa3ojf2a.ao4a3fa.aoa3ojf2a2ba.ah4d3f4a.agajo2aoj2f2cajo4jaf2cajo2aoj2f2caba.a15gaj6f2c2aj6f2c2aj6f"
				  "2c2aba5n4a4n3aga2j4f2c2a.aj4f2c2a.aj4f2c2a2ba6n4a4n2aga2f5c3a.af5c3a.af5c3a2ba2na4n4a4naga.ac6a.3ac6a.3ac6a.aba.a15ga5c2a9c2a9c2a5ba.15ag3b3g3b3g3b3g3b3g3b3g3b3a.15ag3b3g3b3g3b3g3b"
				  "3g3b3g3b3a.16a36." },
				{ 9, 62, 25, 31, 25,
				  ".19a24.33a5f12ef11a5.25a3f16e2f12e4a3.19a3f19e2f10e9a3.15af22e2f7e15a.13af23a2f5e18a.11af23ah2afe20c2a.9af23ai2hgae17c6a.8af23ah2gdae15c8a.7af22e3ad2ae13c12a.6af20e6a2e12c14a.6af17"
				  "e9c2e9c17a.6af14e12c2e6c20a.6a4f9e14c2e4c19a4.5ai2hgaf5e17c2ec20bai2hga.3ai3hgdafe20c20b3ai3hgda.2ah3gd2ag44ah3gd2a.2a5d2ag44ag2a5.2aigiga2d46a2igiga.2aigiga2e12c10b2c8b14a2igiga.2"
				  "aigiga.a3e6c13b2c5b14a3.aigiga.agigia.5a3ec15b2c3b13a3.5agigia2gigia.8a5c11b13a5.8agigia2gigia.13a24.13agigia.a4.52a4." },
				{ 9, 66, 14, 33, 14,
				  ".15a36.24a6f17e2f13e4a6.15a3f22a4f7e15a3.11af24ai2hgafe20c3a.9af25ah2gdae15c10a.7a4f19e4ad4ae10c13a4.5ai2hgaf13e10a4e6c17ai2hga.3ai3hgdaf7e16c2e2c20bai3hgda.2ahi2g2dag48ahi2g2da.2a"
				  "ghg2d2ag48aghg2d2a.3a4da3ed44ba3da4.3aigiga.3a7c15b2cb14a7.3aigiga.agigia.11a32.11agigia.a4.56a4." },
				{ 10, 62, 69, 38, 5,
				  ".3a4.57al2kia.55al3k2ia.53al4k2iha.52akl3kih2a.26a4.22ak4i2h2a.25aj2gea.21ai4h4a.25aj2gea.22ah6a.26aj2gea.23ah4a.27aj2gea.24a4.28aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea"
				  ".56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea"
				  ".56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.56aj2gea.52a14.46a2f3d11a2.30a2.11af5d13a.10a3.15al2a5.4a2f6d13ca2.3a5c3a.14al6fa4f8d13c3a3c7a.16al5f13d13c13a.3a6.7al5f13d13"
				  "c13a.2al3k2ia.6al5f13d13c12a.2al5kiha.6al4f13d13c11la.2al4k2iha.6al10f13d13c5la.2akl3kih2a.6al10f13d13c4la.3ak4i2h2a.7al9f13d13c4la.3ai5h3a.7al9f13d13c3l2a.3ahih6a.7al9f13d13c3la.5"
				  "ah6a.9al8f13d13c2l2a.6a6.11al7f13d13cl2a.25al6f13d13l2a.27al5f13d12l2a.29al4f13d11l2a.31al3f13d9l3a.33al4f11d7l4a.35al5f9d5l5a.37al9f4l9a.39a3l16a3.43a3l10a3.49a3l4a3.55a4.22" },
				{ 10, 69, 68, 38, 5,
				  ".3a4.64al2kia.62al3k2ia.60al4k2iha.59akl3kih2a.26a5.28ak4i2h2a.25aj2geba.27ai4h4a.25aj2geba.28ah6a.26aj2geba.29ah4a.27agjg2ba.30a4.28agj2gea.63aj2geba.62aj2geba.62aj2geba.62agjg2ba"
				  ".62agj2gea.63aj2gea.63aj2geba.62aj2geba.62agjgeba.62agj2gea.63aj2gea.63aj2geba.62aj2geba.62aj2geba.62agj2gea.63aj2gea.63aj2geba.62aj2geba.62aj2geba.62agj2gea.63aj2gea.63aj2geba.62a"
				  "j2geba.62aj2geba.62agj2gea.62agj2gea.63aj2geba.62aj2geba.62aj2geba.62agj2gba.19a.42agj2gea.a3.12a3ca.42aja5d3a3.7a2c4a.39a5d10ca3.a3c6a.38af2d13c4ac9a.37af3d14c12la.36af5d13c12a.36"
				  "af6d13c11la.34a2f7d13c5d2c4la.3a6.16a9f9d20c4la.2al3k2ia.14al5f13d20c4la.al5kiha.13al5f13d3f4d13c3l2a.al4k2iha.14al4f20d13c3l2a.akl3kih2a.14al5f5lf13d13c2l3a.ak4i2h2a.15al10f13d14c"
				  "l2a.2ai5h3a.15al10f14d13l2a.3ahih6a.16al10f13d12l2a.5ah6a.17al10f13d12la.7a6.19al9f13d11l2a.33al8f13d10l2a.34al8f14d7l3a.36a2l7f13d6l3a.39al6f13d4l5a.40a2l4f13d2l5a2.43a2l5f8l7a2.4"
				  "7al17a2.50a2l14a.54a8l4a2.63a4.18" },
				{ 10, 76, 65, 38, 5,
				  ".3a4.71al2kia.69al3k2ia.67al4k2iha.29a.36akl3kih2a.27a2ea.35ak4i2h2a.26ajgeba.34ai4h4a.25aj2g2ea.35ah6a.26agj2geba.35ah4a.28aj2geba.36a4.29agj2gea.70aj2geba.69aj2g2ea.69agj2geba.69"
				  "aj2geba.69agj2gea.70aj2geba.69aj2g2ea.69agj2geba.69aj2geba.69agj2gea.70aj2geba.69aj2g2ea.69agj2geba.69aj2geba.69agj2gea.70aj2geba.69aj2g2ea.70aj2geba.69aj2geba.69agj2gea.70aj2geba."
				  "69aj3gea.70aj2geba.69aj2geba.20a.48agj2geba.17a2ca.48aj2geba.16ac3a.48aj3gea.14a2c4a.49aj2geba.2a5.5ac7a.48aj2geba3d4ca5c7la.48agj2a2d7c13la.49a3d10c12la.47a2d13c12la.46af2d14c5dc5"
				  "la.45af3d14c3d4c4la.44af4d21c3l2a.43af6d20c3l2a.43af6d21c2l2a.42af8d5fd14c2la.3a6.30a4f9d2f5d14l2a.2al3k2ia.24a5f20d14la.2al5kiha.22al5f20d13l2a.2al4k2iha.21al6f21d12la.3akl3kih2a."
				  "22al6f4l2f14d11l2a.3ak4i2h2a.23al5f2l5f14d9l2a.4ai5h3a.24al11f14d8l3a.4ahih6a.25al10f15d7l2a.6ah6a.27al10f14d5l4a.7a6.28al10f14d4l4a.43al10f14d2l4a.45al9f14l4a2.47al9f11l5a.50a3l6f"
				  "7l8a.54a3l17a.58a3l12a2.62a12.15" },
				{ 10, 83, 62, 38, 5,
				  ".3a4.78al2kia.76al3k2ia.74al4k2iha.29a2.42akl3kih2a.27a2eba.41ak4i2h2a.26ajgeba.41ai4h4a.25agj2geba.41ah6a.27aj2g2ea.42ah4a.28agj2geba.42a4.30aj3geba.76aj2g2ea.76agj2geba.76aj3geba"
				  ".76aj2g2ea.76agj2geba.76aj3geba.76aj2ge2a.76agj2geba.76aj3geba.76aj2ge2a.76agj2geba.76aj2g2eba.76aj2geba.76agj2geba.76aj2g2eba.75agj2geba.76aj3geba.22a.53aj2g2ea.21aca.52agj2geba.1"
				  "9ac3a.52aj3geba.16a2c4a.53aj2g2ea.15ac6a.53agj2geba.13ac7a.54aj3geba.6a6c8la.54aj2g2ea.2a4dc13la.54agj2geba2d6c12la.55aj3ga2d7c7dc4l2a.55aj2ad10c5d2c4l2a.55a3d12c2d5c3l2a.55ad14cd7"
				  "c2l2a.53a2d23c2l2a.52af3d23cl2a.52af4d23la.52af5d23la.52af6d5f2d14l2a.51af8d3f4d13l2a.51af8df7d11l2a.51af17d11l2a.49a2f19d9l3a.4a6.36a3f22d8l2a.4al3k2ia.33a2l2f23d7l3a.3al5kiha.31a"
				  "l5f5l2f16d5l4a.3al4k2iha.30al7f3l4f16d4l3a.4akl3kih2a.31al6fl7f15d3l3a.5ak4i2h2a.32a2l12f16l4a.6ai5h3a.34al12f14l4a.7ahih6a.35al12f12l4a.9ah6a.37al11f10l5a.11a6.39a2l10f6l8a.58al20"
				  "a3.60a4l13a3.67a7l2a4.77a2.20" },
				{ 10, 89, 58, 38, 5,
				  ".3a4.84al2kia.82al3k2ia.80al4k2iha.29a2.48akl3kih2a.27a2eba.47ak4i2h2a.26ajg2eba.46ai4h4a.25agj2g2eba.46ah6a.27agj2g2eba.46ah4a.29aj3g2eba.46a4.31aj3g2eba.81aj3ge2ba.81aj3ge2ba.81a"
				  "j3ge2ba.81aj3ge2ba.81aj3ge2ba.81aj3ge2a.82aj3ge2a.82aj3ge2a.28a.53aj3geba.26aca.53aj3geba.24ac2a.54aj3geba.22ac4a.54aj3geba.21ac4a.55aj3geba.19ac5la.55aj3geba.17ac6la.55agj3geba.16"
				  "ac7la.55agj3geba.13a2c8la.56agj2g2eba.8a4c10la.57agj2g2eba.4a3dc13l2a.57agj2g2eba.2ad5c7dc5la.58agj2g2eba2d7c5d3c4l2a.58agj2g2ead9c3d5c3l2a.59agj2gad11cd7c2l2a.60agjad21cl2a.61a2d2"
				  "3la.62ad24la.61afd24la.60af2d24la.60af3d8fd13l2a.59af5d6f3d12l2a.59af6d3f6d11l2a.59af7df8d9l3a.59af17d8l3a.58af19d6l3a.59af20d5l3a.58af22d3l3a.57a2f24d2l2a.57af7l2f18l3a.55a2l2f5l4"
				  "f16l3a.7a6.42al5f3l6f14l4a.6al3k2ia.40al7fl8f12l4a.6al5kiha.40al16f9l5a.7al4k2iha.41a2l15f6l5a2.8akl3kih2a.43a2l14f3l6a.10ak4i2h2a.45al20a2.11ai5h3a.46a2l16a2.13ahih6a.48a2l3a11.16"
				  "ah6a.51a3.28a6.81" },
				{ 10, 94, 58, 38, 5,
				  ".3a4.89al2kia.87al3k2ia.30a.54al4k2iha.28aba.53akl3kih2a.27ageba2.51ak4i2h2a.27ag2e2ba.50ai4h4a.26aj3g2eba2.49ah6a.27agj3g2e2ba.49ah4a.29a2j4ge2ba2.48a4.32agj3g2eb2a.33a2.49a2j4ge2"
				  "ba.31ac2a.50agj3g2eba2.29ac3a.50a2j3g2e2ba.27ac4a.52agj3g2eba2.25ac4la.52agj3g2e2ba.24ac5la.52a2j4ge2ba2.21ac7la.53agj3g2eb2a.20ac7la.54a2j4ge2ba.18ac9la.55agj3g2eba2.15a2c9l2a.55a"
				  "2j3g2e2ba.11a3c6dc4l3a.56agj3g2eba2.7a2c8d3c4l2a.57agj3g2e2ba.5ad4c6d5c2l2a.58a2j4ge2ba2.2ad6c4d7cl2a.60agj3g2eb2a2d9cd9l2a.61a2j4ge2bad20la.63agj3g2ad21la.64a2j3ad22la.66agjad22la"
				  ".67a2d23l2a.66ad24l2a.66ad9f2d12l3a.65af2d8f3d11l3a.65af4d5f6d9l2a.66af5d3f8d8l2a.65af19d5l3a.65af20d4l2a.66af21d2l3a.66af23l3a.66af22l3a.67af22l3a.66af22l4a.65af6l2f14l4a.65af6l4f"
				  "12l4a.65al2f4l7f9l4a.65al4f2l9f7l3a2.65al18f3l4a.66al25a.68a2l22a.13a6.52a3l15a4.13al3k2ia.54a4l6a5.16al5kiha.57a6.21al4k2iha.84akl3kih2a.84ak4i2h2a.84ai5h3a.84ahih6a.85ah6a.87a6.8"
				  "6" },
				{ 10, 92, 105, 46, 6,
				  ".36a20.71al4f7d8ca.70al4f4a4d7ca.69al5f3al2kiad6ca.69al5f2al3kihad5c2a.68al5f2al3kihad5c2a.68al5f2ak3ih2ad5c2a.68al5f2ahi2h3ad5c2a.67al6f3ah4ad6c2a.67al6f4a4d7c3a.66al6f7d8c3a.67a2"
				  "4.73aj3gag5e2a.77aj4gag6eba.76aj4geag5e2a.76aj3ge2ag6ea.75aj4gebag6eba.74aj3g2eba2g5e2a.74aj3ge2ba2g6ea.73aj4geb2a2eg5eba.72aj3g2eba.2ag5e2a.71aj4geb2a.2ag6eba.70aj4geba.4ag5e2a.70"
				  "aj3ge2ba.4ag6ea.69aj4geb2a.4ag6eba.68aj3g2eba.6ag5e2a.67aj4ge2ba.6ag6eba.66aj4geb2a.6ag6e2a.66aj3g2eba.8ag5e2a.65aj4geb2a.8ag6eba.64aj4geb2a.8aeg5e2a.64aj3ge2ba.10ag6ea.63aj4geb2a."
				  "10ag6eba.62aj3g2eba.12ag5e2a.61aj4ge2ba.12ag6eba.60aj4geb2a.12ag6e2a.60aj3g2eba.14ag6ea.59aj4geb2a.14ag6eba.58aj3g2eb2a.14aeg5e2a.57aj4ge2ba.16ag6eba.56aj4geb2a.16ag6e2a.56aj3g2eba"
				  ".18ag5e2a.55aj4ge2ba.18ag6eba.54aj4geb2a.18ag6e2a.54aj3ge2ba.20ag6ea.53aj4geb2a.20ag6eba.52aj3g2eb2a.20aeg5e2a.51aj4ge2ba.22ag6eba.50aj4geb2a.22ag6e2a.50aj3g2eba.24ag6ea.49aj4ge2ba"
				  ".24ag6eba.48aj4geb2a.24ag6e2a.47aj4ge2ba.26ag6eba.46aj4geb2a.26ag6e2a.46aj3g2eb2a.26aeg5e2a.45aj4ge2ba.28ag6eba.44aj4geb2a.28ag6e2a.43agj3g2eba.30ag6eba.42aj4ge2ba.30ag6eba.42aj4ge"
				  "b2a.30ag6e2a.41aj4ge2ba.32ag6eba.40aj4geb2a.32ag6e2a.40aj3g2eb2a.32aeg5e2a.39aj4ge2ba.34ag6eba.38aj4geb2a.34ag6e2a.37aj4g2eba.36ag6eba.36aj4ge2ba.36ag6e2a.36aj3g2eb2a.36ag6e2a.35aj"
				  "4ge2ba.38ag6eba.34aj4geb2a.38ag6e2a.33aj4g2eb2a.38aeg6eba.32aj4ge2ba.40ag6eba.32aj4geb2a.40ag6e2a.31aj4g2eb2a.40aeg6eba.30aj4ge2ba.42ag6e2a.30aj3g2eb2a.42ag6e2a.29aj4ge2ba.44ag6eba"
				  ".28aj4geb2a.44ag6e2a.27aj4g2eb2a.44ag7eba.26aj4ge2ba.46ag6e2a.26aj4geb2a.46ag6e2a.25aj4g2eb2a.46aeg6eba.24aj4ge2ba.48ag6e2a.23aj4g2eb2a.48ag7eba.22aj4ge2ba.50ag6eba.22aj4geb2a.50ag"
				  "6e2a.21aj4g2eb2a.50ag7eba.20aj4ge2ba.52ag6e2a.20aj4geb2a.52ag6e2a.19aj4g2eb2a.52aeg6eba.18aj4ge2ba.54ag6e2a.17aj4g2eb2a.54ag7eba.16aj4ge2ba.56ag6e2a.16aj4geb2a.56ag6e2a.15aj4g2eb2a"
				  ".56ag7eba.14aj4ge2ba.58ag6e2a.9a16.56a16.3al4f6d6a.54al4f6d6a.2al4f6d6a.54al4f6d6a.2al4f6d6a.54al4f6d6a.al5f6d6ca.52al5f6d6ca2l5f6d6ca.52al5f6d6ca2l5f6d6ca.52al5f6d6ca2l5f6d6ca.52a"
				  "l5f6d6ca.a18.54a18." },
				{ 11, 42, 34, 21, 34,
				  ".8a26.15ag6d12c8a.13a2g6d12c9a.a.8a3eag5d12c8a3ea.6aihfeag5d12c7aihfea.6aihfeag5d12c7aihfea.5a2ihfeag5d12c7aihfea2.4a2ihfeag5d12c7aihfea2.4a2ihfeag5d12c7aihfea2.4a2ihfeag5d12c7aihf"
				  "ea2.3agaihfeag5d12c7aihfea2.3agaihfead7c12b5aihfeaba.2agaihfead7a9c3b5aihfeaba.2a15i2h3f2e2a16.ai7h7ai2h3f2e2af2e10c3a2i7h7ai2h3f2e2af2e10c3a2i7h7ai2h2a2fe2af2e10c3a.a15i2ha4e2a16."
				  "2agaihfeag3d3ai2ha4e2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2adaihfeac6ai2h2a2fe2ab7aihfeaba.2agaihfeag3d3ai2h3f2e2ac7aihfeaba.2agaihfeag"
				  "3d4aih3f2e2ac7aihfeaba.2agaihfeag3d5a2h2f2a2c8aihfeaba.2agaihfeag3d7a4dc9aihfeaba.2agaihfeag3d12c9aihfeaba.2adaihfeac13b11aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba"
				  ".2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.3a38.2" },
				{ 11, 42, 36, 21, 36,
				  ".5a32.9ad11c11b10a.8ad11c11b10a.7agd11c11b10a.7agd11c11b11a.6agd11c11b11a.6agd11c4a4c3b11a.6agd9a4cai2h2ac2b11a.5ag2d8ai2hfai4hfa6b7a.5ag2d7ai3hai4hfai3h2fab7a.4ag2d2a5i4ha4hfahi4h"
				  "fa4b4a.5a4i3hahi2hai2hfafa6fai2h2a4.7a2hi4afh2ai3h2fai3h2fai4hfa2.8a2hi3hfafai4hfahi4hfeai2hf2ea.9ah4fe2a2ha9ihfe2aihf2e2a.5a15i2h3f2e2a16.ai7h7ai2h3f2e2af2e10c3a2i7h7ai2h3f2e2af2e"
				  "10c3a2i7h7ai2h2a2fe2af2e10c3a.a15i2ha4e2a16.2agaihfeag3d3ai2ha4e2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2adaihfeac6ai2h2a2fe2ab7aihfeaba."
				  "2agaihfeag3d3ai2h3f2e2ac7aihfeaba.2agaihfeag3d4aih3f2e2ac7aihfeaba.2agaihfeag3d5a2h2f2a2c8aihfeaba.2agaihfeag3d7a4dc9aihfeaba.2agaihfeag3d12c9aihfeaba.2adaihfeac13b11aihfeaba.2agai"
				  "hfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.3a38.2" },
				{ 12, 46, 54, 25, 54,
				  ".26a9.36akh6e2a.34ak2h6e3a.32ak3h6e4a.30a2k3h6e5a.27a3k4h6e5ba.a2.21a2o3a2k2h6e5b2aoia.19ao7a3h5e2a6oia.18ao10ia7.5aoia.17ao11i4f2ca.4ao2ia.17ao11i4f3a.4ao2ia.16ao12i4f3ca.3ao2i2a."
				  "15ao11i4f3c2a.2ao3i2a.14a24.ao3i2a.14a5n3a3n3a10.ao3i2a.14a5n3a3n3a10.2a5ia.13a5n3a3n3a10.2amja3.14a24.2amja.13a2.2afi7f6c2a3ca.2am2ja.12ad2a6i2f6a5d3a.3am2ja.12ad8a8d8a.3amj2a.12a"
				  "b23a.4amja2.13ab22a2.3amja2.13ab22afa.2amja2.4a11l5b3a3b8a2fa2.2amja.4al16ba2o2a3b4a2f3afa2jmja.4al16ao7a4if4cafam2ja.4al2k2h6e3l3o9i4f3c2afamj2a.4al2k2h3ah2e3l3o9i3f4c2aiamja2.4al"
				  "2k2ha2ia2e3l3o8i4f4c2aiamja2.4al2k2ao4iae2l3io5i5f4c3aiamja2.4al2kao5igael3i10f4c4aiamja.5al2kao4i2gael3i8f6c4a2jmja.5al2kao4i2gael3i7f6c5a2m2ja.5al2kai5g2ael3i4f8c5aiam2ja.5al2kai"
				  "4g3ael3f10c7a3mja2.5al2k2ag5ae2l2a18.2amja2.5al2k2hag3ae3l3k2h7e6b2a.amja2.5al2k2h2a3he3l3k2h7e6b3a2mja.6al2k2h6e3l3k2h7e6b3a.a2.8alk2h6e3l3k2h7e6b4a.11ak2h6e3al2a19.13akh6e2a2l2oi"
				  "fc2a.4aio2if2a.15ah6ea2l3oifca.5aio2i2fca.15ah5a3l3aifca.5aio2i2fca.16ah3a2o2l3ia2ca.5ai2oi2fca.17ahao4l3if2a.6a6f2a.18aio5i3f2ca.3a2o4i2a3.18ai7f2c3a.2ao6i2f2a.19af6c4a.2aio5i3f2c"
				  "a.19a2c6a2.3ai7f2c3a.21a6.6af6c4a.35a2c6a2.38a6.13" },
				{ 12, 46, 54, 25, 54,
				  ".26a9.36akh6e2a.34ak2h6e3a.32ak3h6e4a.30a2k3h6e5a.27a3k4h6e5ba.a2.21a2o3a2k2h6e5b2aoia.19ao7a3h5e2a6oia.18ao10ia7.5aoia.17ao11i4f2ca.4ao2ia.17ao11i4f3a.4ao2ia.16ao12i4f3ca.3ao2i2a."
				  "15ao11i4f3c2a.2ao3i2a.14a24.ao3i2a.14a5n3a3n3a10.ao3i2a.14a5n3a3n3a10.2a5ia.13a5n3a3n3a10.2amja3.14a24.2amja.13a2.2afi7f6c2a3ca.2am2ja.12ad2a6i2f6a5d3a.3am2ja.12ad8a8d8a.3amj2a.12a"
				  "b23a.4amja2.13ab22a2.3amja2.13ab22afa.2amja2.4a11l5b3a3b8a2fa2.2amja.4al16ba2o2a3b4a2f3afa2jmja.4al16ao7a4if4cafam2ja.4al2k2h6e3l3o9i4f3c2afamj2a.4al2k2h3ah2e3l3o9i3f4c2aiamja2.4al"
				  "2k2ha2ia2e3l3o8i4f4c2aiamja2.4al2k2ao4iae2l3io5i5f4c3aiamja2.4al2kao5igael3i10f4c4aiamja.5al2kao4i2gael3i8f6c4a2jmja.5al2kao4i2gael3i7f6c5a2m2ja.5al2kai5g2ael3i4f8c5aiam2ja.5al2kai"
				  "4g3ael3f10c7a3mja2.5al2k2ag5ae2l2a18.2amja2.5al2k2hag3ae3l3k2h7e6b2a.amja2.5al2k2h2a3he3l3k2h7e6b3a2mja.6al2k2h6e3l3k2h7e6b3a.a2.8alk2h6e3l3k2h7e6b4a.11ak2h6e3a22.13akh6e2a.2ao3ifc"
				  "a.ao3if2ca.16ah6ea.3ao3ifca.ao3if2ca.17ah5a.4ao3ifca7f2ca.18ah3a.5ao3ifa2o4i2a3.20aha.5a7o6i2f2a.21a.4a2o4iaio5i3f2ca.24ao6iai7f2c3a.23aio5i3af6c4a.24ai7f2ca2c6a2.26af6c4a7.29a2c6a"
				  "2.38a6.25" },
				{ 13, 58, 45, 29, 25,
				  ".27a2.55aj2a.54aj3a.53aj4a.28a.a.21aj5a.20a.a.3akaba.19aj2lj4a.18acaea.3ac2ba2.17ajl3j4a.14a3c2ba.4akc2bka3.14ajl4j3a.12a2e2c2bea.4ak2c2bk3a3.11ajl5j3a.8a3e3c2be2a.5ak2c2bk5a.9aj2l"
				  "nl4j2a.7ae5c2be2a.6ak3c2k6a.8aj2ln2l3j2a.6ae6cbe3a.6ak4c2k6a.7aj2ln4l2ja.5ac7bc4a.7ak4c2k5a.7ajl2n4lja.6ac6bc4a.8ak5c2k5a.6a10.6ac6bc5a.7ak7c2k4a.4a2o4a2on3a2.4ac5bc7a.5ak8bc2k4a.2"
				  "ao6a2on3i2a.2ac5b2c8a.3ae10bc2e3a.2ao7n4i3a.2ac5bc10a.ae12bc2e3a.ao4n4i2o4a.ac5bc12a.ae12bc2e2a.ao4i6o4a.ac4bc11a2.3a3e10bc2e2a2o4a6o4a2c4bc9a3.8a2e9bc2ea2o6n4o4a2c3bc9a.12ae10bc2e"
				  "a3o4n4o2a3c3bc10a.12ae11bc2a6on4a5c2bc11a.12ae6ae5bcanoa4n2a4o2acbc5ac5a.14ae4a.ae6anao4a2o4aoac6a.ac4a.14ae2a2.3ae5a2o5gao5a2c5a.3a2c2a.14aea.5ae4a3oa3ogaoa2oga3b4a.5aba.15a.7ae2a"
				  ".a2oa3g2aoa2oga2.ab2a.7a.25a2.2a2oa3g2aoa2g2a2.2a2.38ana4ga2ga2gafa.42anoag2an2a2gaf2a.42ano2a2on4aif2a.42ano5n4i2f2a.42ano3a7if2a.42ano5nanoi2f2a.42ano5n3oi2f2a.42ano5n4i2f2a.39a2"
				  "2.35ao4m6l5h6da.35ao3m6l5h6a.36ao3m6l5h6a.36ao3m6l5h6a.37ao2m6l5h5a.38ao2m6l5h5a.39a18.20" },
				{ 13, 56, 45, 28, 25,
				  ".27a3.52aj3a.50aj4a.50aj4a.49aj5a.48aj4lja.47aj4l2j2a.46aj3l3j2a.45aj3l4j2a.45aj2l4nlj2a.44aj2l2n3lj2a.44ajl2n3l3ja.45ajln4l2ja.46a10.44a2o4a2on3a2.41ao6a2on3i2a.40ao7n4i3a.40ao4n4"
				  "i2o4a.40ao4i6o4a.40ao4a6o4a.40ao6n4o4a.40a3o4n4o2a3.39a7on4a6.37acanoa4n2a4o2aca.32a4c2anao4a2o4aoac2a4.25a3e2c2b2a2o5gao5a2bc5a3.21ae4c2be2a2oa3ogaoa2oga2b3c2b4a.19ae3c3be3a2oa3g2"
				  "aoa2oga2b4c3b3a.17ae3c2be4a3oa3g2aoa2g2a3b4c3b3a.15ae3c2be5a2na4ga2ga2gafa2b6c2b3a.12a2e2c2b2e6a2noag2an2a2gaf2a2b7c3b2a2.9ac5bc7a.ano2a2on4aif2a.ab8c2b3a.7ac5bc8a.ano5n4i2f2a.ab9c"
				  "2b3a.5ac4bc10a.ano3a7if2a.ab10c3b2a.3ac4bc11a.ano5nanoi2f2a.ab12c2b2a.ac3b2c12a.ano5n3oi2f2a.ab13c3ba.acba2c5a2c4a.2ano5n4i2f2a.2ab4ab6a2c2a.2aba.ac4a.2ac3a22b3a.ab5a.aba.3a.3ac2a."
				  "4acao4m6l5h6daba.3ab3a.3a.8aca.6acao3m6l5h6aba.5ab2a.13a.8a2o3m6l5h6a2.7aba.23ao3m6l5h6a.9a.25ao2m6l5h5a.36ao2m6l5h5a.37a18.19" },
				{ 13, 14, 19, 7, 11,
				  ".6a2.11aj2a.10aj2a.9aj4a.8aj4a.7aj6a.6aj6a.5aj3l2j3a.4aj2l4j2a.3aj3l4j3a.2aj2l6j2a.2aj2l6j2a.aj3l2n2l2j3a2j2l3n2l3j2a2j2l2n4l2j2a.ajl2n4l2ja.3ajln4lja.5ajn4ja.7a6.4" },
				{ 13, 10, 18, 5, 10,
				  ".4a2.7aj2a.6aj2a.5aj4a.4aj4a.4aj4a.3aj2l2j2a.2aj2l2j2a.2ajl4ja.aj2l4j2a2j2l4j2a2j2ln2lj2a2jl2n2l2ja2jl2n2l2ja2jln4lja.ajn4ja.3aln2la.5a4.3" },
				{ 14, 36, 115, 18, 115,
				  ".16a4.31am3ka.30am3ka.29am3k2fa.26a4k3fa4.23ao3af4anl2a.21ao5a4n3l2a.19ao9n4l2ja.17ao10n4l3ja.15ao11n3l4j2a.14ao11n3l3j3a.13ano11n2l4j4a.12an2o9n3l3j5a.12an3o7n3l4j5a.12an12l4j6a.1"
				  "1a26.9ao4n8l7j7a.8ao4n8l7j7a.7ao5n8l7j7da.6ao5n8l7j7da.7a28.13am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amk3mdb4dik3ia.18amk3mdb4di"
				  "k3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3md"
				  "b4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18am"
				  "c3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia."
				  "18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amg3mdb4dig3ia.18amg3mdb4dig3ia.18amg3mdb4dig"
				  "3ia.18amg3mdb4dig3ia.18amg3mdb4dig3ia.18amg3mdb4dig3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb"
				  "4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk"
				  "3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18am5db4di5a.13a28.7ao4n8l9j7a.5ao5n8l9j7a.5ao5n8l9j8a.4ao5n8l9j8a.3ao6n8l9j8a.3ao6n8l9j9a.2ao6n8l9j9a.ao7n8l9j9a.ao7n8l9j9da.a34." },
				{ 14, 14, 10, 7, 5,
				  ".a12.am3k4f4da2m3k4f4da2m3k4f4da2m3k4f4da.am2k4f4a.2am2k4f4a.2am2k4f4a.2am2k4f4a.3a10.2" },
				{ 14, 40, 14, 20, 14,
				  ".a38.af3o5f5o5f5o5f5o5a2f2o5f5o5f5o5f5o5fa2fo5f5o5f5o5f5o5f2a2o5f5o5f5o5f5o5f3a2o4f5o5f5o5f5o5f4a.a38.4ao7h12e11b2a.5ao8h12e11b3a.4ao8h12e11b3a.4ao8h12e11b3a.3ao9h12e11b4a.2ao9h12e"
				  "11b4a.3a36.2" },
				{ 14, 40, 10, 20, 10,
				  ".a38.ao4f5o5f5o5f5o5f4a2o3f5o5f5o5f5o5f5a2o2f5o5f5o5f5o5f5oa2of5o5f5o5f5o5f5o2a2f5o5f5o5f5o5f5o3a.a38.2ao9h12e11b4a.2ao9h12e11b4a.3a36.2" },
				{ 15, 39, 38, 19, 38,
				  ".18a2.35a2ona2.32ao3nmka.17a15no2m2ka15.2al9i5am3k3ai9f5a.al9i6a6i10f5a.al9i22f5a.al9i22f5a.al9i22f5a.2a36.3am3k2ac22anm2k2a.3ak5ac10d2c10ak5a.4a2ka2c10d4c9ba2ka2.5acac11d2nmd2c8b3"
				  "aba.5ac12d2n2m2d2c7b5a.5ac11d2n3m3d2c6b5a.5ac10d2n4m4d2c5b5a.5ac9d2n5m5d2c4b5a.5ac8d2on2a5m3kd2c3b5a.5ac7d2o2na2n2ma2m2k2d2c2b5a.5ac6d2o3n5a2m3k3d2cb5a.5ac5d2o4n4a2m4k4d2b5a3.3ac5d"
				  "2o4n4a2m4k4d2b4ao3a.2ac6d2o3n5m5k3d2cb4ag3a.2ac7d2o2n4a2m4k2d2c2b5a3.3ac8d2on5m5kd2c3b5a.5ac9d2n5m5d2c4b5a.5ac10d2n4m4d2c5b5a.5ac11d2n3m3d2c6b5a.5ac12d2n2m2d2c7b5a.5acac11d2nmd2c8b"
				  "3aba.5a2na2c10d4c9ba2na2.4ao3nmac10d2c10ao3nka.3ao3nmac22ao3mka.3anonmk2ac20an4mka.3am3k2ac22am3k2a.3ak5a24k5a.4a5.24a5.3" },
				{ 15, 46, 41, 23, 41,
				  ".9a2.24a2.17al2a.22an2a.15al4a.20an4a.14al5a.18an5a.13al7a.16an7a.11al9a.14an9a.10al10a.12an10a.7a4l11a.10an11a4.3ao2nmal11a.8an11al3ia.ano2nmkal10a10n10al4i2a2no2mk2al8a2o8l2a2n8a"
				  "l3i3a2m3k3al7ao11l3an7ai6a.ak4al7ao3ao8al3an7ai4a.3a5l6ao2a2oa2o4a2oa2l2an5a6.9a2l3ao2ao5ao2ao5alhan3a.17alao2ao7a2o6jah2ana.19a2o2ao3a3ja2oa3o2jah2a2.20ao3ao3a3ja2oa3o2jah3a.20ao3"
				  "ao3a3ja2oa3oj2ah3a.20ao3ao3a10j3ah3a.16a3.ao4aj4al3iaj4ah4a.a2.12ah3a3o4aj2al4i2aj2alh3a3h2a.10ah7a3o2a2l5i3a2lha3h6a.9ah10a4l4i4a4h10a.7ah14ai8ah7f7a.6ah14ai8ah2f12a.7ah14a2i4a2f1"
				  "4a.9ah12f3a4f15a.11ah6f26a.13af12a6f12a.15a4f5a3h6a3f5a4.19a23.21a2o2n4ao10ak5a3.17ao4n5ao8ak7h2a.15ao5n6a8mk7h3a.15ao4n8m7k7h2a.17ao3n8m7k7ha.19ao2n8m7k7a.20ao2n8m7k7a.21aon5a10k6"
				  "a.23a6.10a6.12" },
				{ 15, 38, 32, 18, 32,
				  ".a5.24a5.3ao3nma24o3nka.2ao3nmac22ao3nka.2anonmk2ac20ano2nmka.2am3k2ac22anm2k2a.2ak5ac10d2c10ak5a.3a2ka2c10d4c9ba2ka2.4acac11d2nmd2c8b3aba.4ac12d2n2m2d2c7b5a.4ac11d2n3m3d2c6b5a.4ac"
				  "10d2n4m4d2c5b5a.4ac9d2n5m5d2c4b5a.4ac8d2on2a5m3kd2c3b5a.4ac7d2o2na2n2ma2m2k2d2c2b5a.4ac6d2o3n5a2m3k3d2cb5a.4ac5d2o4n4a2m4k4d2b5a3.2ac5d2o4n4a2m4k4d2b4ao3a.ac6d2o3n5m5k3d2cb4ag3a.ac"
				  "7d2o2n4a2m4k2d2c2b5a3.2ac8d2on5m5kd2c3b5a.4ac9d2n5m5d2c4b5a.4ac10d2n4m4d2c5b5a.4ac11d2n3m3d2c6b5a.4ac12d2n2m2d2c7b5a.4acac11d2nmd2c8b3aba.4a2na2c10d4c9ba2na2.3ao3nmac10d2c10ao3nka."
				  "2ao3nmac22ao3mka.2anonmk2ac20an4mka.2am3k2ac22am3k2a.2ak5a24k5a.3a5.24a5.3" },
				{ 15, 16, 16, 8, 16,
				  ".11a4.8a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2ea4.aj2g3ea4o4a2gea4o7ja.a2o7j2g3a2o4j3g2ea4.aj2g3ea4o4a2gea4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.8a4.11" },
				{ 15, 16, 26, 8, 26,
				  ".11a4.8a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.2a4.2a4.2a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.2a4.2a4.2a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age"
				  "3a4.2a4.2a4.2a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.8a4.11" },
				{ 15, 16, 38, 8, 38,
				  ".10a5.7a4o5a.2a4o7j2a.ao7j2g3ea2o4j2g3e3a2.aj2g2e3a5.3ae3a4.9a3.9a2.10a4o2a.4a5o6a.a3o8j2ga2o6j3g2e3a2o2j2g3e3a4.ag2e3a5.5aea4.11a.9a4.8a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4"
				  ".3age3a4.8a4.9a.11a4oa.5a5o5a.a4o7j3a2o7j2g3e2a2o3j2g3e3a3.ajg2e3a5.4ae2a4.10a2.9a3.9a4o3a.3a5o7a.a2o8j2g2a2o5j3g2e3a.aoj2g3e3a4.2ag2e3a4.7a5.10" },
				{ 16, 54, 36, 28, 36,
				  ".24a4.6a4.38a2o3na2.2a2i3fa2.35ao5n3a2m2i3f3a.33ao4a2n3am3ia2f4a.32ao3a4n2am3a4f3a.31a4oa4n2am3a4f3a.29a2l2g2a2o2n3am3i3f4a.28al5g2daon2a4mi3f2a2.28al6g3da4oma7.29al4k4g2dba.aoma.3"
				  "5al3k5jd2ba6.35al3k5jd2bag5a4.31aglk5j3dbal2g6da2.23a2.4ag3k3j3db2al3g7da2.20a8g3j6b3al3g7d3a2.18a8d4j4b4al4g7d3ba.18a8d5b5al5g7d4ba.19ao4a2b8al5g7d5b2a.17ao5ha3b4a2l6g7d5b2a.17aoa"
				  "2o2hal2a4l8g6d6b3a.5a.10aoa2o2hal13g7d6b3a.3a2ka.3a.5aoa2oh2al12g7d6b4a.2ak2ja.a2ka2.2agah4al11g7d8b5a2k2j2a2k3j2a.ag2ah2al9g9d8b6akj2a2.ak3j2a.2ag2a2g17d9b6akj2a.3akj4a.2ag20d8b8a"
				  "ja2.4aj5a42.7a2ja2o4n2ao2h2an3m11i2ao2h2ai2f4a.9a2o6nao4hean2m11iao4heaif4a.10ao6ao5hecanm11ao5hecaf4a.11ao5ao4h2ecanm11ao4h2ecaf4a.12a6h5aeca14h5aeca5.18aeh2ea2c2a.12aeh2ea2c2a.23"
				  "ae3c3a.14ae3c3a.25ac4a.16ac4a.27a4.18a4.15" },
				{ 16, 54, 36, 28, 36,
				  ".28a2.2a2.47an2a2m2a.46an2am3a.45an2a2mamia.44ana3ma2ia.37a4.3ana3ma2ia.35a2l2g2a2.an3am3ia.34al5g2da.an2am3a.34al6g3da.a6.34al4k4g2dba.aoma.35al3k5jd2ba6.35al3k5jd2bag5a4.31aglk5j"
				  "3dbal2g6da2.23a2.4ag3k3j3db2al3g7da2.20a8g3j6b3al3g7d3a2.18a8d4j4b4al4g7d3ba.18a8d5b5al5g7d4ba.19ao4a2b8al5g7d5b2a.17ao5ha3b4a2l6g7d5b2a.17aoa2o2hal2a4l8g6d6b3a.16aoa2o2hal13g7d6b3"
				  "a.10a.5aoa2oh2al12g7d6b4a.8a2ka2.2agah4al11g7d8b5a.3a2.ak3j2a.ag2ah2al9g9d8b6a4k2a2k3j2a.2ag2a2g17d9b6a2k4ja2kj4a.2ag20d8b8ak2j3a.aj5a41j2a3.3a2ja2o4n2ao2h2an3m11i2ao2h2ai2f4a3.7a2"
				  "o6nao4hean2m11iao4heaif4a.10ao6ao2a2ohecanm11ao2a2ohecaf4a.11ao5ao2aoh2ecanm11ao2aoh2ecaf4a.12a6h5e2ca14h5e2ca5.18aeh2e3c2a.12aeh2e3c2a.23ae3c3a.14ae3c3a.25ac4a.16ac4a.27a4.18a4.15" },
			};
		}

		int getNumFrames(madeact::VisitorKind kind)
		{
			const int index = (int)kind - madeact::NUM_FOREIGN_KINDS;
			return (index >= 0 && index < NUM_KINDS) ? (FIRST[index + 1] - FIRST[index]) : 0;
		}

		void paint(madeact::VisitorKind kind, int frame, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			const int index = (int)kind - madeact::NUM_FOREIGN_KINDS;
			const Picture& picture = PICTURES[FIRST[index] + frame];
			outOrigin = Vec2i(picture.mOriginX, picture.mOriginY);
			outBitmap.create(picture.mWidth, picture.mHeight, 0);
			const int size = (int)picture.mWidth * (int)picture.mHeight;
			int position = 0;
			for (const char* letter = picture.mPixels; *letter != 0; )
			{
				const char what = *letter++;
				int count = 0;
				while (*letter >= '0' && *letter <= '9')
					count = count * 10 + (*letter++ - '0');
				count = std::min(std::max(count, 1), size - position);
				if (what != '.')
				{
					const uint32 color = COLORS[index][(what >= 'a') ? (what - 'a') : (what - 'A' + 26)];
					const uint32 pixel = 0xff000000 | ((color & 0xff) << 16) | (color & 0xff00) | (color >> 16);
					for (int k = 0; k < count; ++k)
						outBitmap.setPixel((position + k) % picture.mWidth, (position + k) / picture.mWidth, pixel);
				}
				position += count;
			}
		}
	}
}

#endif
