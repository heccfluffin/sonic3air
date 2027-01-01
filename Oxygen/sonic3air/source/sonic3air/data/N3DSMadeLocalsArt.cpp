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
			const int NUM_KINDS = 22;
			const uint32 COLORS[NUM_KINDS][32] =
			{
				{ 0x000000, 0x002490, 0x004800, 0x006cd8, 0x009024, 0x24b4ff, 0x24d848, 0x48006c, 0x6c0000, 0x6c2490, 0x6c6cb4, 0x6cff6c, 0x6cffff, 0x904800, 0x904848, 0xb40000, 0xb448ff, 0xb4b4d8, 0xd86c6c, 0xd89000, 0xff2424, 0xff9090, 0xff90ff, 0xffb400, 0xffd8d8, 0xffff48, 0xffffff },
				{ 0x000000, 0x242448, 0x484890, 0x6c0000, 0x904800, 0x9090d8, 0xb40000, 0xb4b4d8, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x242448, 0x482400, 0x484890, 0x904800, 0xb40000, 0xb4b4ff, 0xd86c24, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x484890, 0x6c0000, 0x9090d8, 0xb40000, 0xb4b4ff, 0xd86c24, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffb448, 0xffff48, 0xffffb4, 0xffffff },
				{ 0x000000, 0x002490, 0x006cd8, 0x24b4ff, 0x482400, 0x6c6cb4, 0x6cffff, 0x904800, 0xb40000, 0xb4b4d8, 0xb4b4ff, 0xd89000, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x482400, 0x48246c, 0x6c4800, 0x904800, 0x9048b4, 0xb46c00, 0xb46cff, 0xb4b4ff, 0xff2424, 0xff9000, 0xff9090, 0xffb4ff, 0xffd848, 0xffffff },
				{ 0x000000, 0x000024, 0x482400, 0x484890, 0x6c6cb4, 0x904800, 0x9090d8, 0xb4b4ff, 0xd86c24, 0xd89000, 0xffb400, 0xffb448, 0xffffff },
				{ 0x000000, 0x240048, 0x48246c, 0x909090, 0xb40000, 0xb49024, 0xb4b4b4, 0xd89000, 0xd8d8d8, 0xffb400, 0xffb448, 0xffd890, 0xffff48, 0xffffd8, 0xffffff },
				{ 0x000000, 0x24b46c, 0x48d890, 0x6cb4ff, 0xb4d8ff, 0xffffff },
				{ 0x000000, 0x004824, 0x006c48, 0x24b46c, 0x482400, 0x4890ff, 0x48d890, 0x6cb4ff, 0x904800, 0xb4d8ff, 0xd86c24, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x004890, 0x006cd8, 0x2490d8, 0x24b46c, 0x48486c, 0x48b4ff, 0x48d8ff, 0x48ffb4, 0x90d8ff, 0xb424d8, 0xb4ffff, 0xd86cff, 0xffb4ff, 0xffffff },
				{ 0x000000, 0x002490, 0x246cd8, 0x48486c, 0x486cd8, 0x48b4ff, 0x6c6c90, 0x6cb4ff, 0x90d8ff, 0xb40000, 0xb4b4d8, 0xb4d8ff, 0xff2424, 0xff9090, 0xffffff },
				{ 0x000000, 0x242448, 0x48486c, 0x484890, 0x48b4ff, 0x6c6c90, 0x6c6cb4, 0x90d8ff, 0xb40000, 0xb4b4d8, 0xd89000, 0xff2424, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x6c0000, 0xb40000, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x482400, 0x48486c, 0x6c6c90, 0x904800, 0xb40000, 0xb4b4d8, 0xd86c24, 0xd89000, 0xff2424, 0xff9090, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x482400, 0x904800, 0xd86c24, 0xd89000, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x004900, 0x009200, 0x24db24, 0x490092, 0x6d2400, 0x6d6d92, 0xb649ff, 0xb6b6db, 0xdb4900, 0xdb9249, 0xff9200, 0xffdb92, 0xffff00, 0xffffff },
				{ 0x000000, 0x004900, 0x009200, 0x490092, 0x6d2400, 0x6d6d92, 0xb649ff, 0xb6b6db, 0xdb4900, 0xdb9249, 0xff9200, 0xffdb92, 0xffffff },
				{ 0x000000, 0x004900, 0x009200, 0x24db24, 0x490092, 0x6d2400, 0x6d6d92, 0xb649ff, 0xb6b6db, 0xdb4900, 0xdb9249, 0xff9200, 0xffdb92, 0xffffff },
				{ 0x000000, 0x242448, 0x24b4ff, 0x482400, 0x6c6c90, 0xb40000, 0xb448ff, 0xb4b4d8, 0xd86c24, 0xd89000, 0xff2424, 0xffb400, 0xffb448, 0xffff48, 0xffffff },
				{ 0x000000, 0x002490, 0x006cd8, 0x24b4ff, 0x48486c, 0x6c2400, 0x6c6c90, 0x904800, 0xb40000, 0xb4b4d8, 0xd89000, 0xff90ff, 0xffb400, 0xffff48, 0xffffff },
				{ 0x000000, 0x480090, 0x48486c, 0x6c24b4, 0x6c6c90, 0x904800, 0xb448ff, 0xb4b4d8, 0xd89000, 0xff2424, 0xff9090, 0xff90ff, 0xffb400, 0xffff48, 0xffffff },
			};
			const int FIRST[NUM_KINDS + 1] = { 0, 12, 15, 20, 23, 28, 33, 38, 44, 47, 50, 58, 68, 70, 72, 79, 81, 84, 89, 94, 98, 104, 106 };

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
				{ 4, 58, 36, 29, 22,
				  ".45a.47a.7a2da.45aga.5ad3a.44aga.2a.a2d4a.43ag2a3dad5ca.42ag2a2d2ad6ca6.36ag2ad4ad5bc6ba.31a12d6bc5ba.31ag4a2gdab2ad5bc6ba.9a.19a2ga6g2da3d5bc4bcba.8ala.17aga7g3d2cad4bc4b3a.a2.5al"
				  "2ha.5a3.a3.a9o3ag2d2ad5bc4bcba2d2a.4al2ha.4aj2iaj2iaj2ia3o6kad3ad4bc4b5ad3a.2al3ha3.2aji2aji2aji2a2oa3o3kad3ad4bc3b2cb4ad3a.al3heana3i3ai3ai3a2oa3o2k2ad2cad3bc4bcb6ada.2al3hean4a13"
				  "oa3o2k2ad2ad4bc3b2cb5a3.3al3hean4okfaokfaokfna5k3ad2cad3bc4bc2b4a4.3al3hean4okfnokfo2kfoa2k6adc2ad3bc3bc2b4ac4a.2al3heam9ao6aoak4afc3ad3c3b2c2b3ac6a.al2h2eam9an3m3ao2a4f2c2ad4c6b3a"
				  "2c7a2l2h2eam9al6aj4f4c2ad3c7b2acac6a.ah4eam9al6aj2f5c4ad2c6b2ac3ac3a2.2ah3e2am5a13f4c6a2c7bac4a4.4ah3e2al4ao10a.2ac8aojac5a2c5aca.5ah2e3al2a3n10a.2a9o2j2a5c7ac2a.4ae4a4.2al10a.2ao9"
				  "j4f3c7ac4a.4ae3a.6a10.3ajo6j5f4c7ac3a.5ae3a.19aj11f5c6ac2a2.7aea.21aj7f7c6a4.10a.23af7a2f3a2c4a.39a3f3amnacamnaca2.43a5nmacanma.49a10.48ao3a2o3a.48al3a2l3a.49a3.2a3.14" },
				{ 4, 58, 39, 29, 21,
				  ".35a.56aga.54aga.2a.51ag2a3da.49ag2a2d3a.48ag2ad4a3.43a13b2a.41ag4a2gdab5a.20a.12a.6a2ga6g2da2b2a.20ala.10aja.4aga7g3d2ca2.13a2.5al2ha.8aj2ia.3a6o3ag2d2ca.13ad2a.4al2ha.5a4i3a4ga2o"
				  "6kad3c2a.10a2d4a.2al3ha3.2aj2ia2ia2j2ia2oa3o3kad3c2a2.8ad7a.al3heana3j2iaoafaj2ia2oa3o2k2ad2c3aga4.3ad7a.2al3hean3ai3aokfai3a2oa3o2k2ad2c4ag2d2a3d6a2.3al3hean4a4okfa4na5k3ad2c5a2g2"
				  "d2cad4a4.3al3hean4okfnokfo2kfoa2k6adc4a2gda2d3ca4c4a.2al3heam9ao6aoak4afc4ag3d3a3c2ac7a.al2h2eam9an3m3ao2a4f2c3ag4d6ac2ac7a2l2h2eam9al6aj4f4c2ag4d7cacac6a.ah4eam9al6aj2f5c3ag4d6c3a"
				  "cac3a2.2ah3e2am5a13f4c6ag2d7c4a5.4ah3e2al4ao10a.2ac8a2g2d2bd3bc5aca.5ah2e3al2a3n10a.2a9oagd3bd3b2c4baca.4ae4a4.2al10a.2ao9agd3b2dc2bc4b2aca.4ae3a.6a10.3ajo6j2agd4bdc2b2c3b3a.5ae3a."
				  "19aj10ad4bdc3b2cb3a.7aea.21aj7f2ad5bc4bcb2a.9a.23af7a2d5bc4b3a.35a3f3amad4cb2c4ba.39a5nad3c2bc3b2a.43a3d2c3bc3b3a.42aoad2c4bc2b3a.42al2adc4bcb4a.43a4c5a3b3a.46ac4a.2a3.48ac2a.55aca"
				  ".56a.14" },
				{ 4, 58, 36, 29, 22,
				  ".45a.47a.7a2da.45aga.5ad3a.44aga.2a.a2d4a.43ag2a3dad5ca.42ag2a2d2ad6ca6.36ag2ad4ad5bc6ba.7a2.22a12d6bc5ba.7al2a.20ag4a2gdab2ad5bc6ba.7al2ha.17a2ga6g2da3d5bc4bcba.7al2ha.16aga7g3d2c"
				  "ad4bc4b3a.a2.4al3ha2.15a6o3ag2d2ad5bc4bcba2d2a.3al3hea3.6a3.3aga2o6kad3ad4bc4b5ad3a.2al3hean2a6j2ia4gaoa3o3kad3ad4bc3b2cb4ad3a.al3hean3aj2iaji2aj2ia2oa3o2k2ad2cad3bc4bcb6ada.2al3he"
				  "an3aj2iai3aj2ia2oa3o2k2ad2ad4bc3b2cb5a3.3al3hean3ai3a5i3a6k3ad2cad3bc4bc2b4a4.3al3hean4a3nokfoa3oa2k6adc2ad3bc3bc2b4ac4a.2al3heam9ao6aoak4afc3ad3c3b2c2b3ac6a.al2h2eam9an3m3ao2a4f2c"
				  "2ad4c6b3a2c7a2l2h2eam9al6aj4f4c2ad3c7b2acac6a.al2h2eam9al6aj2f5c4ad2c6b2ac3ac3a2.2ah3e2am5a13f4c6a2c7bac4a4.4ah3e2al4ao10a.2ac8aojac5a2c5aca.5ah3e2al4an10a.2a9o2j2a5c7ac2a.4ah3e2al"
				  "2a3l10a.2ao9j4f3c7ac4a.3ah2e3a3.3a10.3ajo6j5f4c7ac3a.4ae4a2.18aj11f5c6ac2a2.6ae3a.20aj7f7c6a4.8ae3a.21af7a2f3a2c4a.12ae3a.22a3f3amnacamnaca2.14aea.26a5nmacanma.17a.31a10.48ao3a2o3a"
				  ".48al3a2l3a.49a3.2a3.14" },
				{ 4, 15, 19, 7, 10,
				  ".9a.13aoa.11ao3a2.9ao5a.8ao6a.7ao6a.7ao5a.8ao2ao2a.8ao2a2oa.8ao2a.a.5a5o2a.6aj3i2aoa.5aj4i3a2.4aj5i3ea.4aij3i4ea.4ai7e2a.5ai4e3a.7ae5a.9a5.7" },
				{ 4, 15, 19, 7, 10,
				  ".9a.13aoa.11ao3a2.9ao5a.8ao6a.7ao6a.7ao5a.8ao2ao2a.8ao2a2oa.8ao2a.a.5a5o2a.6ao3n2aoa.5ao4n2ma2.4ao5n2mla.4ano3n2m2la.4an4m3l2a.5am4l3a.7al5a.9a5.7" },
				{ 5, 78, 61, 42, 61,
				  ".62a8.65a8e4da5.59aoa2e11d3ba2.57a2e12d5b2a.15a6.35a2e11d5b3a.14ao6a.34a2de6d7b5a.2a6.6ao6a.34a2d11b8a.ao6a.4aoa3o3ia.16a4.12ao2a2b15a3.ao6a.4aoa3o3ia.15al4a.2a4.5ao4a5b5a5da.aoa3o"
				  "3ia.3aoa3o2i2a.9a4.2al4a.al4a.4ao5n4a5g5da.aoa3o3ia.3aoa3oi3a.8al4a.aj4a.al4a.4ao8nk5g5da.aoa3o2i2a.4ao3i3a.9al4a.aj4a.aj4a.4ao12k2g5da.aoa3oi3a.4ai6a.9aj4a.a6.aj4a.5ao15g3da.2ao3i"
				  "3a.6a6.10aj4a.ao2ica8.4ao2ao16a.3ai6a.6aomfa.11a8o2icaoao2ica2.3ao5nkao11a.4a7.6aomfa.11ao2icaoao2icaoao2icaoa3o5nk2g4a2o6a.6ahm2fa.5aomfa.11ao2icaoao2icaoao2icao3a2o3n2kg4a.2a5oa."
				  "7am2ha.5aomfa.11ao2icao2a4n2ao2icao4nao2nk2g4a.7a.8am2hfa.4aomfa.10aoa4o2n8a4n2o3n2ank2g4a.18am2fa.4aomfa.9ao6n4k6n12akg4a.19am2ha.4aohfa.8ao5n3k12n10ag3a.20ahmhfa5ohfa.7ao5n2k3g2a"
				  "8k3n9aga.22am2ham2amohfa.6ao5n2k2g2a2o8a2k2n9a.22a2m2haomamohfa.5ao5n2k2ga2o12a2kn8ka.20aoaha2o3ma4fa.4ao4n2k2gao15nan8ka.19ao3ao5m3h2f2a.2ao4n2k2gao6n7o2n3an8ka.18ao9m3h2f2a.2ao4n"
				  "k2gao5n15an7ka.17amo9m2h3f3a2o4n2kgao5n2k7n7kan6k2a.16amo8m3h3f3a2o4nk2gao4nk3g4k3n6kan6k2a.16am2o6m3h3f4a2o3n2k2ao4nk2g2d2a2dgkn7kan5k2a.16am10h3f5ao4n2kgao3n2kgd2a6gkn6kao2n3k2ga"
				  ".15ama2m5ah2lf6ao4n2kao4nk2gdao3n2kakn6kgaon3k2ga.15ah2a3ha2h2l3f5ao4nk2ao3n2kgdao5nkgano2n3kgao2n3kga.16ah2a4h2fl3f4a2o3n2k2ao3n2kgdao3ljnkgano2n3kgao2n3kga.16af2h3f5lf5a2o3n2k2ao"
				  "3n2kgano2l2j2kg2ao3n2kgao2n3kga.17af14a3o3n3kao3n2k2akn2j3bg3ao3n2kgao2n2k2ga.18a2f10a2fa2o3n3kao3n2k2gak3b2g3ao4nk2gao2n2k2ga.20a2f6a2hf2a2o3n3kao3n3k2agkg6ao4nk2gao2n2k2ga.20aha6"
				  "mh2f3ao3n3kano2n5kag6ao4n2kgdao2n2kg2a.21am7h3f2ao3n4kan9a6o5nk2gao3n2kgda.21am7h3f2a2o2n5an9o2a2o6n2kgdao3nk2ga.22am8h2f3ao2n5kan7o10n2kg2ao3n2kg2a.22ahm7h2f3an8an7o9n2k2gdao3nk2g"
				  "da.22ahm7h3f2a2n8akn7o5n3k2gdao3n2kg2a.24am7h3f2a2n9ak2n11k2g2dao4nk2gda.24am8h2f3a2n9ak6n2k5g2dao4n2kg2a.25am5o3m3f2a2n10a2gk7g3da2o4n2k2gda.25ahm2o6m2h2a.an9o2a2g6d2a2o5n2k2gda.5"
				  "a4.18amo7m2h3a3n8o4a8o6n2k2gda.a5o4a.16a2o8m2h2f2ma2kn8o14n3k2gda3m10a.14am2o8m2h2f3m2ak2n7o11n3k2g2dam13a.13am4o6m2h2f4m3ak3n17k3g2dam15a.12ah2m8h3f5h4ak5n12k3g2d2ah17a.10ah4m5h4f"
				  "6h5a2k16g3da2h18a.10ah11f7h8a2g2k8g4d2a2h21a.10af27a3g8d2a3f23a.10af4hf10h4f6h4fa10f6h4f6h5f6a.9af2h5f6h6f2cfh6f5h6f2cfh6f2cfh6f3cf2a.11ach5f3c2fh4f3c3h5f3c2h5f3c3h4f3c3h5f3c3a.13a"
				  "2f5c3a2f5c4af5c4a2f5c4af5c4a2f5c3a2.16a8.2a9.a9.2a9.a9.2a8.6" },
				{ 5, 77, 61, 41, 61,
				  ".61a8.64a8e4da5.58aoa2e11d3ba2.56a2e12d5b2a.15a6.34a2e11d5b3a.14ao6a.33a2de6d7b5a.2a6.6ao6a.33a2d11b8a.ao6a.4aoa3o3ia.8a4.19ao2a2b15a3.ao6a.4aoa3o3ia.7al4a.2a4.12ao4a5b5a5da.aoa3o3"
				  "ia.3aoa3o2i2a.7al4a.al4a.2a4.5ao5n4a5g5da.aoa3o3ia.3aoa3oi3a.7aj4a.al4a.al4a.4ao8nk5g5da.aoa3o2i2a.4ao3i3a.8aj4a.aj4a.al4a.4ao12k2g5da.aoa3oi3a.4ai6a.8a6.aj4a.aj4a.5ao15g3da.2ao3i3"
				  "a.6a6.9ao2ica.a8j4a.4ao2ao16a.3ai6a.6aohfa.10ao2ica3o2icaoa7.3ao5nkao11a.4a7.5amohfa.10ao2icaoao2icaoao2icaoa3o5nk2g4a2o6a.6am2ha.5amohfa.10ao2icaoao2icaoao2icao3a2o3n2kg4a.2a5oa.6"
				  "am2hfa.4ao2ha.11ao2icao2a4n2ao2icao4nao2nk2g4a.7a.8am2fa.4ao2fa.10aoa4o2n8a4n2o3n2ank2g4a.17am2ha.4aomfa.9ao6n4k6n12akg4a.18am2hfa.3aomfa.8ao5n3k12n10ag3a.20am2fa5omfa.7ao5n2k3g2a8"
				  "k3n9aga.21am2ham3aohfa.6ao5n2k2g2a2o8a2k2n9a.21a2m2hfamamohfa.5ao5n2k2ga2o12a2kn8ka.19ao2a4o2ma4fa.4ao4n2k2gao15nan8ka.18ao9m3h2f2a.2ao4n2k2gao6n7o2n3an8ka.17ao9m3h2f2a.2ao4nk2gao5"
				  "n15an7ka.16amo9m2h3f3a2o4n2kgao5n2k7n7kan6k2a.15amo8m3h3f3a2o4nk2gao4nk3g4k3n6kan6k2a.15am2o6m3h3f4a2o3n2k2ao4nk2g2d2a2dgkn7kan5k2a.15am10h3f5ao4n2kgao3n2kgd2a6gkn6kao2n3k2ga.14ama"
				  "2m5ah2lf6ao4n2kao4nk2gdao3n2kakn6kgaon3k2ga.14ah2a3ha2h2l3f5ao4nk2ao3n2kgdao5nkgano2n3kgao2n3kga.15ah2a4h2fl3f4a2o3n2k2ao3n2kgdao3ljnkgano2n3kgao2n3kga.15af2h3f5lf5a2o3n2k2ao3n2kga"
				  "no2l2j2kg2ao3n2kgao2n3kga.16af14a3o3n3kao3n2k2akn2j3bg3ao3n2kgao2n2k2ga.17a2f10a2fa2o3n3kao3n2k2gak3b2g3ao4nk2gao2n2k2ga.19a2f6a2hf2a2o3n3kao3n3k2agkg6ao4nk2gao2n2k2ga.19aha6mh2f3a"
				  "o3n3kano2n5kag6ao4n2kgdao2n2kg2a.20am7h3f2ao3n4kan9a6o5nk2gao3n2kgda.20am7h3f2a2o2n5an9o2a2o6n2kgdao3nk2ga.21am8h2f3ao2n5kan7o10n2kg2ao3n2kg2a.21ahm7h2f3an8an7o9n2k2gdao3nk2gda.21a"
				  "hm7h3f2a2n8akn7o5n3k2gdao3n2kg2a.23am7h3f2a2n9ak2n11k2g2dao4nk2gda.23am8h2f3a2n9ak6n2k5g2dao4n2kg2a.24am5o3m3f2a2n10a2gk7g3da2o4n2k2gda.24ahm2o6m2h2a.an9o2a2g6d2a2o5n2k2gda.26amo7m"
				  "2h3a3n8o4a8o6n2k2gdaoa5.20a2o8m2h2f2m2akn8o14n3k2gdam7a4.15am2o8m2h2f3m2ak2n7o11n3k2g2dam12a.14am3o6m2h2f4m3ak3n17k3g2dam14a.12ah2m8h3f5h4ak5n12k3g2d2ah16a.10ah4m5h4f6h5a2k16g3da2h"
				  "17a.10ah11f7h8a2g2k8g4d2a2h20a.10af27a3g8d2a3f23a.9af18h4f6h2a10h3f6h4f6h5f3a.8af6hf7cfh6f2cfh6f3cfh6f2cfh6f5h6f2ca.9ac4h5f3c3h4f3c3h5f3c2fh4f3c3h5f3c2h5f3c2a.10a5f5c4af5c4a2f5c3a2"
				  "f5c4af5c4a2f5c4a.15a9.a9.2a8.2a9.a9.2a9.2" },
				{ 5, 78, 61, 42, 61,
				  ".62a8.65a8e4da5.59aoa2e11d3ba2.57a2e12d5b2a.16a5.35a2e11d5b3a.15ao5a.34a2de6d7b5a.3a5.6aoh5oa.33a2d11b8a.2ao5a.5ah7a.23a4.5ao2a2b15a3.aoh5oa.3ao7i2a.8a4.9al4a.4ao4a5b5a5da.2ah7a.3a"
				  "oa6i2a.7al4a.2a4.2al4a.4ao5n4a5g5da.ao7i2a.3ao5i2a.8al4a.al4a.aj4a.4ao8nk5g5da.aoa6i2a.3ao3i4a.8aj4a.al4a.aj4a.4ao12k2g5da.2ao5i2a.5ai5a.9aj4a.aj4a.a6.5ao15g3da.2ao3i4a.5a6.10a6.aj"
				  "4a3o2ica.4ao2ao16a.4ai5a.6amohfa.10ao2ica8oao2ica2.3ao5nkao11a.5a5fa.5amoha.11ao2icaoao2icaoao2icaoa3o5nk2g4a2o6a.7am2ha.5ao2ha.11ao2icaoao2icaoao2icao3a2o3n2kg4a.2a5oa.7am2ha.5aom"
				  "fa.11ao2icao2a4n2ao2icao4nao2nk2g4a.7a.8ahm2fa.4aomfa.10aoa4o2n8a4n2o3n2ank2g4a.18am2ha.4aomfa.9ao6n4k6n12akg4a.19am2ha.4aomfa.8ao5n3k12n10ag3a.20ahm2fa5ohfa.7ao5n2k3g2a8k3n9aga.22"
				  "am2ham3aohfa.6ao5n2k2g2a2o8a2k2n9a.22a2m2haomamohfa.5ao5n2k2ga2o12a2kn8ka.20aoaha2o3ma4fa.4ao4n2k2gao15nan8ka.19ao3ao5m3h2f2a.2ao4n2k2gao6n7o2n3an8ka.18ao9m3h2f2a.2ao4nk2gao5n15an7"
				  "ka.17amo9m2h3f3a2o4n2kgao5n2k7n7kan6k2a.16amo8m3h3f3a2o4nk2gao4nk3g4k3n6kan6k2a.16am2o6m3h3f4a2o3n2k2ao4nk2g2d2a2dgkn7kan5k2a.16am10h3f5ao4n2kgao3n2kgd2a6gkn6kao2n3k2ga.15ama2m5ah2"
				  "lf6ao4n2kao4nk2gdao3n2kakn6kgaon3k2ga.15ah2a3ha2h2l3f5ao4nk2ao3n2kgdao5nkgano2n3kgao2n3kga.16ah2a4h2fl3f4a2o3n2k2ao3n2kgdao3ljnkgano2n3kgao2n3kga.16af2h3f5lf5a2o3n2k2ao3n2kgano2l2j"
				  "2kg2ao3n2kgao2n3kga.17af14a3o3n3kao3n2k2akn2j3bg3ao3n2kgao2n2k2ga.18a2f10a2fa2o3n3kao3n2k2gak3b2g3ao4nk2gao2n2k2ga.20a2f6a2hf2a2o3n3kao3n3k2agkg6ao4nk2gao2n2k2ga.20aha6mh2f3ao3n3ka"
				  "no2n5kag6ao4n2kgdao2n2kg2a.21am7h3f2ao3n4kan9a6o5nk2gao3n2kgda.21am7h3f2a2o2n5an9o2a2o6n2kgdao3nk2ga.22am8h2f3ao2n5kan7o10n2kg2ao3n2kg2a.22ahm7h2f3an8an7o9n2k2gdao3nk2gda.22ahm7h3f"
				  "2a2n8akn7o5n3k2gdao3n2kg2a.24am7h3f2a2n9ak2n11k2g2dao4nk2gda.24am8h2f3a2n9ak6n2k5g2dao4n2kg2a.25am5o3m3f2a2n10a2gk7g3da2o4n2k2gda.25ahm2o6m2h2a.an9o2a2g6d2a2o5n2k2gda8.19a2mo7m2h3a"
				  ".an8o4a8o6n2k2gdao8a2.16amao8m2h2f2a3kn8o14n3k2gdam11a.15am2o8m2h2f3m2ak2n7o11n3k2g2dam13a.13am4o6m2h2f4m3ak3n17k3g2dam15a.12ah2m8h3f5h4ak5n12k3g2d2ah16a.11ah4m5h4f6h5a2k16g3da2h18"
				  "a.10ah11f7h8a2g2k8g4d2a2h20a.11af27a3g8d2a3f23a.10af16h5f5h4a10hf6h5f6h4f5a.9af4h3f7h6f3cfh6f2cfh6f5h6f2cfh6f2cfa.11ac3h4f3c3h5f3c2fh4f3c3h5f3c2h5f3c3h4f3c3a.12a3f5c4a2f5c3a2f5c4af"
				  "5c4a2f5c4af5c4a.16a9.2a8.2a9.a9.2a9.a9.4" },
				{ 5, 61, 78, 1, 42,
				  ".48a4.55a2o4a2.52aioa4o2a.34a6.11aioa4o2a.32a2hm5a2.8a2ioa4o2a.31afh2am2o4a.5a2hai2o6a.30af2ha2mo6a.a3m3ai3o5a.12a2.16afha2m2o5a3hm5ai4o4a.9a3h2a2.12a2f2ha2m2o4ahm5h2fa3i4a2.9af3h3"
				  "ma.6a5haf2hahm2o5am2h2f2a2.3a4.10acf3h3m2a.a4h2m3af4a2m2o5ah2fa3.19ah2f2h2m3a2hm8af4ham2o6a3.21afh2f2hm3o2m10af4h2am2o6ma.21afh3fhm2o4m9af5h2m3o4m2a.10a4.7afh2f2hm2o5m8af4l2h2m6a3."
				  "8a2o4a2.5afh2f2hm2o5m8af3l4h2m4am2a9ioa4o2a.4af5hm2o6m8af3l2fh4m2ao10aioa4o2a.4acf4h2mo6m5h3af7h5ah4m6aioa4o2a.4acf4h2mo6mh8af7h4af10ai2o6a.4ac2f4h2mo4mh7f2af12a11i3o5a.5acf4h2m6h3"
				  "f7af10a.10ai4o4a.5af6h2m5f8a5f6a2.12a2i4a2.5afh2f5h5f6a14.16a4.7afh2f6h4f2a5o10a3.27afh3f7ha5no15a2.25afh3f7a.a2n3o17a2.23af2h2fhf4ma2n14o10a.22acfh2fh3m2a2n19o7a.21acf4h3m2an14k3n"
				  "5o6a.20ac2f3h3makn10k11n3o5a.19ac3f2h3akn10ka8gk4n2o5a.19acf3h2ak2n8ka2no7a2g2k2n2o5a8.10afh2f2hak2n8a2n2o10a2gk2n2o3ao3aj2l2a.9afh2f2hak2n7an4o12agk2n2o2ao3aj2l2a.9afh3fak2n7akn11"
				  "o6agk2n2oai3aj2l2a.9afh3fak2n6akn14o5agk2noac3aj2l2a.9afh3agk2n3o2ak2n7k6n2o5agkn2oa8.10acfh2agkn4o2akn7k3g3k3no4agk2no4a.14acf3ak2n3o2agkn7kga2d2g2k2no4agkn2oa9.8acf2agk2n2o3ak2n6"
				  "ka2kna2d2gkn2o3agkn2ao4aj2l2a.7ac2fagk2n2o2agk2n2o2n2agkno3adgk2no4ak2nao4aj2l2a.8acfagk2n2o2agk2n2o3agk2no4adgkn2o3ak2nai4aj2l2a.8ahfagk2n2o2agkn2o4ag2kjlo3adgkn2o3ak2nac4aj2l2a.7"
				  "afh2agk2n2o2agkn2o3a2g2bjl2o2a2gkn2o3ak2n2a9.8afh2agk2n2o2agk2no3a2g2bj3ona2gkn2o3ak2n2o3a.13afh2agk2n2o2agk2no4ag3bjn3adk2n2o3ak2na9.9afh2ag2kn2o2adgkno4ag4k4agk2n2o3aknao4aj2l2a."
				  "8af2hadgkn2o2adgkn2o4ag6agk2n3o3aknao4aj2l2a.8acfhadgkn2o3agk2no5a2g2a2k2n4o3ak2nai4aj2l2a.8acf3agk2no3adgkn2o6a2n8o3akn2ac4aj2l2a.8ac2f2adgkn2o3ag2kn2o9n7oak2n3a9.9ac3fadgk2no3adg"
				  "k2n2o8n8akn4o3a.15acf3ag2kn2o3adgk2n3o4n9akn4o3a.15afh2f2adgk2no4adg2k2n13an6o3a.15afh2f2hadgkn2o4adg2k4n7k2an7o2a2.15afh3fhadg2kn2o4a2dg2k9a2n10aoa2.a5.7afh3fh2adgk2n2o5a2dg7a2n11"
				  "ao4ao5a5.2af2h2fh3adgk2n2o6a8on11ao11a4oa.acfh2fh3madgk2n3o13n10ano4ao5ad2e2a2.acf4h3m2adgk3n3o9n11ak2n2o8ade3a2.ac2f3h3m2a2dg2k3n20ag2k2n2o6abde4a.ac3f2h3m2a.adg3k3n15k2ag4k3no4na"
				  "bde4a.2acf3h3m3a.a2dg3k6n3k7a2.ag5k2o4nabde4a2.ah2f2h3m3a.3a2dg4k11a2.4ag5ao4nabde4a3fh2f2h3m3a.5a3dg9a3.7ag4o4n2abde4a3fh3fh3m3a.8a10.11ag3o4kab2d2e4a2fh3fh3m3a.30a2go4kab2d2e4a2f"
				  "h3fh3m3oa.31ao4kab2d2e4a2f2h2fh3m3oa.31ao3k2ab2d2e4a2cf2hfh3m3oa.30ao4k2ab3d2e2da2cf4h3m3oa.30ao4g3ab2d3ea.ac2f3h3m3a.31ao4g3ab2d4a.2ac2f2h3ma2.32ao3g4ab3d3a.2acf3h3a.34ao3g4ab3d3a"
				  ".3af3ha2.34ao4g4ab4dba.4afa2.37a4d5ab4a.6a.43a6b4a.55a5.3" },
				{ 5, 61, 78, 1, 42,
				  ".49a2.57a2o2a2.54ao2aohoa.35a6.11aio2aoh2oa.32a2hm5a2.9aio2aoh2oa.31afh2am2o4a.5a4i2oaoh2oa.30af2ha2mo6a.a3hm2ai2oaoh2oa.12a2.16afha2m2o5a3hm5ai3aoh2oa.9a3h2a2.12a2f2ha2m2o4ahm6h2f"
				  "ai4hoa.9af3h3ma2.5a5haf2hahm2o5am3h2fa3.a2i2a2.9acf3h3m3a5h2m3af4a2m2o5ah2fa3.6a2.11acf3h2m3a2hm8af4ham2o6a3.22acf3hm3o2m10af4h2am2o6ma.21afh2f2hm2o4m9af5h2m3o4m2a.11a2.8afh2f2hm2o"
				  "5m8af4l2h2m6ama.9a2o2a2.6afh2f2hm2o5m8af3l4h2m4ama11o2aohoa.5afhf3hm2o6m8af3l2fh4m2ao8m2aio2aoh2oa.4af5h2mo6m5h3af7h5ah3m4o3aio2aoh2oa.4acf4h2mo6mh8af7h4af7h3ai2oaoh2oa.4acf5h2mo4m"
				  "h7f2af12a9fai2oaoh2oa.4ac2f4h2m6h3f7af10a.9a2i3aoh2oa.4ac2f5h2m5f8a5f6a2.12ai4hoa.6acf6h5f6a14.15a2i2a2.7ah2f6h4f2a5o10a3.17a2.8afh2f8ha5no15a2.25afh3f7a.a2n3o17a2.23afh3fhf4a.an14"
				  "o10a.22afh3fh3m2a2n19o7a.21af2h2fh3m2an14k3n5o6a.20acf2hfh3makn10k11n3o5a.19acf4h3akn10ka8gk4n2o5a.18ac2f3h2ak2n8ka2no7a2g2k2n2o5a9.10ac2f2hak2n8a2n2o10a2gk2n2o3ao4aj2l2a.9af4hak2n"
				  "7an4o12agk2n2o2ao4aj2l2a.8afh2f2ak2n7akn11o6agk2n2oai4aj2l2a.8afh3fak2n6akn14o5agk2noac4aj2l2a.8afh3agk2n3o2ak2n7k6n2o5agkn2oa9.9afh3agkn4o2akn7k3g3k3no4agk2no4a.14af2h2ak2n3o2agkn"
				  "7kga2d2g2k2no4agkn2oa7.10acfhagk2n2o3ak2n6ka2kna2d2gkn2o3agkn2ao2aj2l2a.9acf2agk2n2o2agk2n2o2n2agkno3adgk2no4ak2nao2aj2l2a.9ac2fagk2n2o2agk2n2o3agk2no4adgkn2o3ak2nai2aj2l2a.9ac3agk"
				  "2n2o2agkn2o4ag2kjlo3adgkn2o3ak2nac2aj2l2a.10acfagk2n2o2agkn2o3a2g2bjl2o2a2gkn2o3ak2n2a7.10afh2agk2n2o2agk2no3a2g2bj3ona2gkn2o3ak2n2o3a.13afh2agk2n2o2agk2no4ag3bjn3adk2n2o3ak2na10.8"
				  "afh2ag2kn2o2adgkno4ag4k4agk2n2o3aknao5aj2l2a.7afh2adgkn2o2adgkn2o4ag6agk2n3o3aknao5aj2l2a.7afh2adgkn2o3agk2no5a2g2a2k2n4o3ak2nai5aj2l2a.7acfh2agk2no3adgkn2o6a2n8o3akn2ac5aj2l2a.7ac"
				  "f3adgkn2o3ag2kn2o9n7oak2n3a10.8acf3adgk2no3adgk2n2o8n8akn4o3a.14ac2f3ag2kn2o3adgk2n3o4n9akn4o3a.16acf3adgk2no4adg2k2n13an6o3a.16ahf3hadgkn2o4adg2k4n7k2an7o2a2.15afh2f2hadg2kn2o4a2d"
				  "g2k9a2n10aoa2.a5.7afh3fh2adgk2n2o5a2dg7a2n11ao4ao5a5.2afh3fh3adgk2n2o6a8on11ao11a4oa.afh3fh3madgk2n3o13n10ano4ao5ad2e2a2.af2h2fh3m2adgk3n3o9n11ak2n2o8ade3a2.acfh2fh3m3adg2k3n20ag2k"
				  "2n2o6abde4a.acf4h3m3oadg3k3n15k2ag4k3no4nabde4a.ac2f3h3m3oa3dg3k6n3k7a2.ag5k2o4nabde4a3c3f2h3m3oa.2a2dg4k11a2.4ag5ao4nabde4a2.acf3h3m3oa.4a3dg9a3.7ag4o4n2abde4a3fh2f2h3m3oa.7a10.11"
				  "ag3o4kab2d2e4a2fh2f2h3m3oa.29a2go4kab2d2e4a2fh3fh3m3oa.31ao4kab2d2e4a2fh3fh3m3oa.31ao3k2ab2d2e4a2f2h2fh3m3a.31ao4k2ab3d2e2da2cfh2fh3m3a.31ao4g3ab2d3ea.acf4h3m2a.32ao4g3ab2d4a.ac2f3"
				  "h3ma.33ao3g4ab3d3a.ac3f2h2a2.34ao3g4ab3d3a.2acf3a2.35ao4g4ab4dba.3a2fa.38a4d5ab4a.6a.43a6b4a.55a5.3" },
				{ 6, 26, 22, 13, 1,
				  ".a24.am24a2m24a2m24a2m24a2m24a2m24a2m24a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2h2g20e2a2h2g20e2a2h2g20e2a.a24." },
				{ 6, 26, 18, 13, -3,
				  ".a24.am24a2m24a2m24a2m24a2m24a2m24a2m24a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2m2h20e2a2h2g20e2a2h2g20e2a2h2g20e2a.a24." },
				{ 6, 16, 12, 8, 1,
				  ".a14.ag14a2g14a2d14a2d14a2d14a2d14a2b14a2b14a2b14a2b14a.a14." },
				{ 6, 18, 28, 17, 6,
				  ".8a3.14ai3a4.8a2i4f4a2.4a2i6f5ca.2al2i6f5ca.al3i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2l3a9f3ca2l2am9af2ca2l2am9af2ca2l2ak9af2ca2l2aj9af2ca2l3a9f3ca2l4i6f5ca2l4i6f5ca2l"
				  "4i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2i4f6c6a2i4f6c6a2i4f6c6a2i4f6c6a.a16." },
				{ 6, 18, 28, 1, 6,
				  ".7a3.11a4i3a.8a2l2i6a2.5al4i6f2a2.3al4i6f4a.2al4i6f5a.al4i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2l3a9f3ca2l2am9af2ca2l2am9af2ca2l2ak9af2ca2l2aj9af2ca2l3a9f3ca2l4i6f5ca2l4i6f5ca2"
				  "l4i6f5ca2l4i6f5ca2l4i6f5ca2l4i6f5ca2i4f6c6a2i4f6c6a2i4f6c6a2i4f6c6a.a16." },
				{ 7, 8, 70, 0, 0,
				  "a8n16l88c16l64c16l64c16l64c16l64c16l48k32f24a8" },
				{ 7, 8, 70, 0, 0,
				  "a8n16l88c16l3c2l6c2l6c2l6c2l6c2l6c2l6c2l6c2l3c16l3c2l6c2l6c2l6c2l6c2l6c2l6c2l6c2l3c16l3c2l6c2l6c2l6c2l6c2l6c2l6c2l6c2l3c16l3c2l6c2l6c2l6c2l6c2l6c2l6c2l6c2l3c16l48k32f24a8" },
				{ 7, 16, 84, 8, 43,
				  ".7a2.13akea.10a2k2e2a2.7aoak2e2aja.5ao2ae4aj2a.3ao4ae2aj2h2a.am2o4a2mj2h3a2jm6j3h4a.aj7h5a.2a2h10a2.2alah8afa.2alna8f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k"
				  "2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l"
				  "2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln"
				  "5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2a"
				  "ln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a.2aln5l2k2f2a."
				  "2aln5l2k2f2a.2aln5l2k2f2a.2alna8f2a.2alao4m3jafa.2a2o6m2j2a2.2ao7mj2h2a.am2o5m2j2h3a2jm6j3h4a.aj7h5a.3ah10a.5ah8a.7a8.4" },
				{ 7, 24, 58, 12, 30,
				  ".13b2.21b5.18b7.17b7.16b3.2b4.15b3.2b4.15b3.3b4.14b2.4b4.13b3.4b4.13b3.4b4.14b2.4b4.14b2.4b4.14b3.2b4.15b3.2b4.15b3.b5.15b3.b4.16b8.16b7.18b5.18b5.18b5.18b6.16b8.15b9.14b10.13b7.2b"
				  "2.13b6.3b2.12b6.4b2.11b6.5b5.8b5.4b9.6b5.3b12.3b5.3b14.2b5.3b4.b2.2b5.2b5.3b3.2b2.3b5.b4.4b3.2b2.4b4.b4.4b3.2b3.3b9.4b8.3b10.4b7.3b10.6b5.3b11.8b2.3b5.b5.8b2.2b5.2b6.7b2.2b5.3b7.5b"
				  "8.5b9.b9.6b17.8b15.11b11.16b7.22b2.22b3.21b3.21b3.13b4.4b3.12b5.4b2.13b5.3b3.13b6.b3.14b10.16b7.9" },
				{ 7, 34, 42, 13, 31,
				  ".22a.32aoa.31ao2a2.28a2o3ia.27a2o3i2a.26a2o3i3a2.24a2o3i3g2a.23a2o3i3g3a.22a2o3i3g4a.21a2o3i3g4a.21aoao2i3g4a.21ao2a2i3g4a.21ao2ida3g4a.21ao2ida.2ag3a.21ao2ida.3ag2da.20ao2ida.4agd"
				  "a.20ao2ida.4agda.20ao2ida.5ada.20ao2ida.6a.21ao2ida.16a10.2ao2ida.14a2o6i4a3o2ida.12a2o9i4ga2oida.11ao11i5g2aida.10ao12i5g3ada.9ao13i5g3da2.9ao13i5g3da2.8ao14i5g3d2a.8ao13i5g4d2a.8"
				  "aio12i4g5d2a.8aio11i4g5d3a.8ai4o5i6g5d4a.8ai14g6d4a.8ai12g7d5a.8agi9g7d7a.9ag2i4g9d7a.10ag13d9a.11ag10d10a.13ad2g4d12a.15a2d14a2.18a2d10a2.22a10.16" },
				{ 7, 37, 35, 16, 28,
				  ".25a.35aoa.34ao2a2.31a2o3ia2.29a2o3i3a.28a2o3i3ga2.26a2o3i3g3a.25a2o3i3g4a.24a2o3i3g4a.24aoa2oi3g4a.24ao2ia3ig4a.24ao2ida.a2g3a.24ao2ida.3ag2da.23ao2ida.4agda.23ao2ida.5ada.23ao2id"
				  "a.6a.24ao2ida.31ao2ida.31ao2ida.31ao2ida.31ao2ida.16a16o2ida.13a3o10i5ga3da.11a2o14i5g3a2.10ao16i6g3da.8ao17i5g4d2a.6aio16i5g5d3a.5ai2o13i6g5d4a.5ai7o3i9g6d5a.5agi15g7d7a.6ag2i8g10"
				  "d8a.8ag16d10a.10a2dg7d14a2.13a3d16a3.18a16.13" },
				{ 8, 60, 29, 30, 29,
				  ".27a6.9a3.39a3f6a3.4a2b3a.37af10e2a4b6a.34a2f12ea2cab6a.33af14ac3a2b4a.33af14ac4a2b2a2.34af13ac6a4.34af15ac5af3a3.29a2f16ac4ad2f3e2a.26a2f18a2ca2d3f4e2a.23a2f20ea3ed3f4e3a.21af22e5"
				  "d4f3e4a.19af22e6d4f3e4da.17af23e5d5f3e4d2a.16af22e6d5f2e5d2a.15af22e6d6f2e4d3a.14a2f8ef12e6d7fe5d4a.11a2f10ef10e7d8fe5d4a2.8a2f12e2f7e8d9e5d5e2a2.5af15e15d9e5d6e3da.3af16e14d10e4d7"
				  "e3d2a.2af6ef9de12d11e4d7e3d2a.af7e2f7e2de9d12e3d8e4d3a2f8e11d2e4d14e3d9e3d4a2f8e11d20e2d10e2d5a2ef7e11d19ed11e2d6a2e58a2e58a.a58." },
				{ 8, 12, 11, 6, 5,
				  ".3a6.5af5ea.3af6e2a.af7e2da2f7e2da2f6e2d2a2f4e3d3a2e6d4a.ae2d6a.3ad6a.5a6.3" },
				{ 8, 7, 7, 3, 3,
				  ".a5.af4ea2f4ea2f3eda2e3d2a2d5a.a5." },
				{ 9, 28, 66, 14, 66,
				  ".13a2.25an2a.24an2a.21a4n2a4.17ao3an2an2la.16ao4n5la.17a4n2a4.20aon3a.21ao2a2n2a.19ao3a2n3a.19aoaodana.21a2oda2.23aoda.23adodca.22aod2ca.22aod2ca.22aod2ca.21ao2d2c2a.20ao2d2c2a.19a"
				  "god3c3a.18ao2d3c3a.18aod4c3a.17ao2d4c3ba.16aogd4c3ba.15ag3d4c3b2a.14aga2d4c2a2ba.15a.ad2a2c2a.a.17aoada2caca.17ado2ad2ac3a.16ao2d4c4a.15ao3d4c5a.13ago2d5c5ba.12ao2d6c5ba.11aogad6c4"
				  "ab2a.11a3d4a2c4a3.15ad3a2c3a.17aoadad2acaca.15ao3ad3cac3a.13ao4d4c6a.11ago3d5c7a.10ao2d7c7a.9ao2gd7c7ba.7aogagd7c6ab2a.5aoa2.ad5a2c5a.a2ba.3aga.4ad3ad2ac3a.4aba.3a.4aoadad3cacaca.4"
				  "a.8ao3ad4c2ac3a.11ao4d5c7a.9ao3d7c8a.7ao3d8c9a.5ao2gd9c9ba.3aogagd9c7a2b2a.aga2.ad7a2c6a.2a2ba.a.4ad5amkac4a.5a.8ad3a6c2a.16a4m2kea3.20am2kea.22am2kea.22am2kea.19a12.14a2o8j3ha2.11"
				  "ao10j3h2fa.9ajo9j3h3f2a.8aj10h5f3a.9ah2j2h7f5a.11a16.6" },
				{ 9, 51, 50, 10, 50,
				  ".43a2.48an2a.47an2a.45a.an2a.a3.40aoa2n2a2n2la.38ao4n6a.40ao3n4a2.38a7n4a.30a9do2d2aonan3a.27a2g2o8d2cao2na2n2a.26ago9d2c2a2o2a.2ana.27agd8c3a.2a2.4a.27ad8c4a.30a8d6c5a.30ago5ad5c6"
				  "a.30ag2o6a3dc6a.32a2gd7ac6a.34ad7ac6a.34ad8ca4b2a.31a4d7c5aba.27a5go2ad6c5aba.27ago8a4c7a2.28ag2o7d3ac7a.30a3d9ac6a.33ad8ac7a.33ad8ca5cba.33ad7c6aba.31a4d7c6aba.28a3go3a5dc7aba.25a"
				  "3o10dac8a2.25ao9d5ac8a.27a4gd9ac8a.30agd9ac4a2cba.30ad10ca4ca2ba.31ad9c6a2ba.31ad8c8aba.31ad4a3dc8a2.33a4mkac9a.36a6c9a.35am2keac8ba.35am2keac4a4ba.35am2iea5.3ab2a.33akakiea.8aba.3"
				  "0a12.7a2.28a2o8j3ha2.5aba.26ao10j3h2fa.5a.26ajo9j3h3f2a.31aj10h5f3a.32ah2j2h7f5a.34a16.33" },
				{ 9, 31, 65, 16, 65,
				  ".4a2.28aona.27aon2a4.24an2an3a.20a4n5a.20ao4n4a.21ao4n4a.22a4n5a.23aon2an3a.22aonadan2a.22aonadca2.24a3oda.27aodca.26aodca.26aodc2a.25aod2c2a.24ao2dc2a.24ao2dc3a.23ao2dc4a.22aod3c4"
				  "a.21aod3c4a.20agod3c4ba.19ao2d3c5ba.18ao2d4c3a2ba.17aogd3ac3a.a.18aoad3a2c2a.21a3d2ada2ca.21aoadadc4a.20ao2ad2c5a.18ao3d3c6a.17ao2d4c6ba.16ao2d5c4a2ba.14ao2d6c4a.a.15aoad5ac4a.16ag"
				  "2a2d3adac2a2.16aga.a2d2adcacaca.16a.adoa2d3cac3a2.16ao3d4c7a.14ao3d5c7ba.13ao2d6c8ba.11ao3d6c6a2b2a.10ao2d7c6a.a2.10aog2d6a2c4a.13aoga3d4ad2ac3a2.12aga.2a2d3ad2cacac2a.12a.2adoadad"
				  "3c2ac4a.13ado3ad4c8a2.11ao3d6c9ba.9ao3d7c9b2a.7ao3d8c8a2b2a2.4ao3gd9c6a.2a2b2a.2agogagd7a2c5a.5a2.3aoa2.ad6akiac3a.10aga.4ad4a7ca.11a.6a2da2m2iea.a.21a.am2kea.25am2kea.25am2a3.22a1"
				  "2.17a2o8j3ha2.14ao10j3h2fa.12ajo9j3h3f2a.11aj10h5f3a.12ah2j2h7f5a.14a16.7" },
				{ 10, 44, 63, 22, 17,
				  ".21a2.4a.31a2.3aj2a.2aga.11a.6a.10ao2a.2aj2a.ag3a.9aja.4aoa.8ao3ja.aj2a2g5a.7aj2a.5aoa.6ao4j2aj5g6a.5aj2a.6aj2a.4ao5j8g7a.3aj3a.6aj3a.2ao6j8g7ca.ag4a.6aj4a.2a2o4j8g6a2.ag5a.6aj5a.a"
				  "oa3oj8g2a4fa2g6a.7aj5ao5a4j4a3j3f3ag5a.8aj5ao6a10j2f4ag5a.5a3g5ao5a2c8b2a2f5ag5a3.ag8ao4ac10b4af4ac8a2g7ajo3ac11b5af4ac7a.ag6ajo2ac3o3c6o3b3af3ac6a.3a2g4aj2ac3o4lc4o4lb3af2ac4a2.6a"
				  "c3aj2ac3o2a2lc3boa2olb3af2ac3a.9a2caj2ac3o2a2lc2b2oa2l2b3af2aca2.12a2j2ab2cl2a2lb4la2l2b3af2a2.15a2jab4l3b6l3b4afa2.11a7fjab18af2a8.4an7af2ab16af2an8a.4an6af3ab14af3an8a.4an6ja22n9"
				  "a.4amn5jao20amn8ma.4amn4jao20a2mn7ma.4am2n3han20a2mn6m2a.5am2nh2an20a2m2n4m2a.6am3h3a21m4n2m3a.6am3h3j4i3l5i3jh3a2m4nm4a.7am2h3j3hi3l5i3jh3a2m9a.7amh5jh3i3l4i3h4a2m8a.8amh9i4l2i5h3"
				  "am8a.10ah9i5li5h3am8a.9ah10ai10h3km6ka.10ah9a2i10h3km5ka.11ah9a.ai10h3m4ka.12ah8da.ai10h3m2k3a.12adh7a.3ai9h2dmk3a.12akdh6da.3ai9ehdk3a.13akd2h4d2a.3aei8ehd2ka.13ak2d2h4d2a.4aei7eh"
				  "d2ka.13ak2d3h2d3a.4ae2i5e2hd3a.12ak4d3hd3a.5ae2i4e2hd3a.12ak3ad7a.5ae3i3e2d4a.11afkfa2d7a.5ae3i2e3d5a.9afkfa.2ad6a.6ae3ie3d5a.9af2a.4ad5a.6ae7d6a.8afa.5ad6a.5ae7d6a.9a.7ad5a.5ae7ad"
				  "5a.18ad4ba.4ae7a2d4a.19abd2ba.4ae6a.abd3ba.19abd2a.4ae6a.2abd2ba.20abdba.3ae5ba.2abd2ba.21ab2a.3abe3ba.4ab2a.23ab2a.2abe3a.5ab2a.24aba.2ae3ba.5ab2a.25a.2abe2ba.7a2.29abeba.39ab2a.3"
				  "9ab2a.40aba.42a.22" },
				{ 10, 45, 63, 23, 17,
				  ".22a2.4a.32a2.3aj2a.2aga.11a.7a.10ao2a.2aj2a.ag3a.9aja.5aoa.8ao3ja.aj2a2g5a.7aj2a.6aoa.6ao4j2aj5g6a.5aj2a.7aj2a.4ao5j8g7a.3aj3a.7aj3a.2ao6j8g7ca.ag4a.7aj4a.2a2o4j8g6a2.ag5a.7aj5a.a"
				  "oa3oj8g2a4fa2g6a.8aj5ao5a4j4a3j3f3ag5a.9aj5ao6a10j2f4ag5a.6a3g5ao5a2c8b2a2f5ag5a3.2ag8ao4ac10b4af4ac8a.ag7ajo3ac11b5af4ac7a.2ag6ajo2ac3o3c6o3b3af3ac6a.4a2g4aj2ac3o4lc4o4lb3af2ac4a2"
				  ".7ac3aj2ac3o2a2lc3boa2olb3af2ac3a.10a2caj2ac3o2a2lc2b2oa2l2b3af2aca2.13a2j2ab2cl2a2lb4la2l2b3af2a2.16a2jab4l3b6l3b4afa2.14a5fjab18af2a6.9an3j2af2ab16af2an6a.8an3j2af3ab14af3an6a.8a"
				  "n3j3a22jn6a.8an3j3ao20ajn5a.8amn3j3ao20ajhn3ma.8am2n2hj2an20ajhn2ma.9am2n2h2jan20ah2nm2a.8am4nh3ja20jh2m3a.8am4nh4j3h4i3l5i3j3h3ma.9am6h3j3h4i3l5i3j2h4ma.8am7h4j2h4i4l3i4hjh4ma.8am"
				  "7h10i4l2i5h6ma.7am8ah9i5li4h8a.7akm6kah9i10h8a.7akm5ka.ah8i10h8a.6ak2m4k2a.ah8i10h8a.6ak3m2k2a.3ah6i10dh8ka.5ak3mk3a.3adh5i10dh7dka.5ak6a.5ad2h3i9eadh6dk2a.5ak5a.6ad2h2i8ea2d2h4d2k"
				  "2a.5ak5a.6ad3e2i6e2a2d2h3d2k4a.5ak4a.7ad2e2i5e2a.ad2h2d3k4a.5ak4fa.6ad2e2i4e2a.ad4hd3ak4a.5afk2fa.7ae3i3e3a.ad7a.ak3fa.5afk2a.7ae3i2e3a.2ad7a.2afkfa.6afkfa.6ae3ie4a.2ad6a.4afkfa.6a"
				  "fka.5ae8a.2ad6a.6akfa.7a2fa.4ae7da.2ad5a.7af2a.9a.5ae7da.2ad4ba.8a2.16ae6da.2abd3ba.26ae7ba.2ad3ba.27ae6dba.abd2ba.28ae5dba.2abdba.29abe4ba.2abdba.30abe3ba.3ab2a.31abe2b2a.2ab2a.32"
				  "abe2ba.4a2.34abeba.40abeba.40abeba.41ab2a.42a2.26" },
				{ 10, 45, 63, 22, 17,
				  ".21a2.4a.32a2.3aj2a.2aga.11a.7a.10ao2a.2aj2a.ag3a.9aja.5aoa.8ao3ja.aj2a2g5a.7aj2a.6aoa.6ao4j2aj5g6a.5aj2a.7aj2a.4ao5j8g7a.3aj3a.7aj3a.2ao6j8g7ca.ag4a.7aj4a.2a2o4j8g6a2.ag5a.7aj5a.a"
				  "oa3oj8g2a4fa2g6a.8aj5ao5a4j4a3j3f3ag5a.9aj5ao6a10j2f4ag5a.6a3g5ao5a2c8b2a2f5ag5a3.2ag8ao4ac10b4af4ac8a.ag7ajo3ac11b5af4ac7a.2ag6ajo2ac3o3c6o3b3af3ac6a.4a2g4aj2ac3o4lc4o4lb3af2ac4a2"
				  ".7ac3aj2ac3o2a2lc3boa2olb3af2ac3a.10a2caj2ac3o2a2lc2b2oa2l2b3af2aca2.13a2j2ab2cl2a2lb4la2l2b3af2a2.16a2jab4l3b6l3b4afa2.11a8fjab18af2a6.6an8af2ab16af2aj2n4a.5an8af3ab14af3aj2n4a.5a"
				  "n9a22j3n4a.4amn8mao20aj3n4a.4amn7ma2o20aj2hn3ma.4am2n5m2a2n20aj2hn3ma.4am3n4m2a2n20ajhn3m3a.3am4n2m3a22jh2mn2m3a.3am4nm4a.ah2i2l6i3h2j4h3m2nm4a.3am8a.ah2i3l4i3h3j3h4m7a.3am9a2hi4l3"
				  "i4h4jh4m8a.4am8a2hi4l2i5h9am8a.3am8a2hi5li4h9a2m8a.4akm6kahi10h9a.am7a.5akm5kahi10h8a.2ak2m4k2a.4ak2m4k2hi10h8a.3akm4k2a.5ak3m2k2hi10h7a.4ak2m2k3a.6ak3mk2di9h7da.4ak3mk3a.7ak5di9h6"
				  "da.5ak6a.9ak3d2ei7eh5d2a.5ak6a.10ak2d2ei7edh3d2a.6ak5a.11ak2d2e2i5e2dh2d3a.6ak5a.12ad3he2i4e2dhd3a.6afk3fa.13ad4e3i3e2d5a.6ak3fa.13ad5e3i2e4d3a.6afk2fa.14ad6e3ie4d3a.6afka2.14ad6ae"
				  "8d3a.5af2a.16ad6a2e7d3a.4af2a.17ad5a.2ae7d2a.5a2.17abd3ba.3ae7dba.24abd3a.5ae6dba.24abd2ba.6ae6ba.24abdba.8ae5ba.24ab2a.9abe4dba.23ab2a.10abe3b2a.23aba.12abe2b2a.24a.14abe2ba.40abe"
				  "ba.40abeba.41ab2a.42ab2a.42a2.16" },
				{ 10, 44, 57, 22, 17,
				  ".21a2.4a.31a2.3aj2a.2aga.11a.6a.10ao2a.2aj2a.ag3a.9aja.4aoa.8ao3ja.aj2a2g5a.7aj2a.5aoa.6ao4j2aj5g6a.5aj2a.6aj2a.4ao5j8g7a.3aj3a.6aj3a.2ao6j8g7ca.ag4a.6aj4a.2a2o4j8g6a2.ag5a.6aj5a.a"
				  "oa3oj8g2a4fa2g6a.7aj5ao5a4j4a3j3f3ag5a.8aj5ao6a10j2f4ag5a.5a3g5ao5a2c8b2a2f5ag5a3.ag8ao4ac6o2c2b4af4ac8a2g7ajo3aco14baf4ac7a.ag6ajo2ac2o14b2af3ac6a.3a2g4aj2ac3o14b3af2ac4a2.6ac3aj2"
				  "ac4o11lb4af2ac3a.9a2caj2ac3o11l3b3af2aca2.12a2j2ab2co10l4b3af2a2.15a2jab4o8l4b4afa2.13a5fjab3o7l5b3af2a8.6an4jaf2ab3lo2l7b3af2an8a.5an4jaf3ab3l8b3af3an8a.5an4j2a22n8a.7amnj3ao20an7"
				  "ma.7am2hj2ao20an6m2a.7am2hj2an20amn3m3a.8am2h2jan20amn2m3a.9amh4ja20hm6a.9amh4j2h4a2i3l4i4h3m5a.9am2h10a2i4l3i4h4m3a.10am2h10a2i5li5h4m2a.10akm2h10a.ai10h4mka.9ak2m3h9a.ai10h5a.10a"
				  "k2m2kh9a.ai10h5a.9ak6dh7da.2ai9h5da.7ak6a2dh6da.2ai9h5da.7ak5a.2ad2h4d2a.aei8h4d2a.7ak4a.3ad3h3d2a.aei7ed2h2d3a.6ak3a.5ad3hd3a.ae2i5e2d3hd3a.6ak2fa.6ad3hd3a2e2i4e2ad3hd3a.6afka.8ad"
				  "6a2e3i2e3a2d6a.7aka.9ad6ae3ie3a.ad6fa.7a.11ad5e8a.ad6a.21ad4e7a.2ad5a.23ad3e6a.3abd4a.24ade7a.3abd3a.25abe6a.4abd2ba.25ae6a.5abdba.26ae4ba.5abdba.26abe3ba.6ab2a.27abe2ba.8a2.28abeb"
				  "a.38abeba.39ab2a.40aba.42a.27" },
				{ 10, 42, 16, 22, 0,
				  ".4km2ndmdh2j3h2ei2l3i2ehe.d.k.mn3m.k.6kmdndh2j3h2d.ei2l3i2ehe.d.kmn3mk.8kmdh2j3h2d.e.ei2l3ijehd.dmn3mk.k.6k.dmh2j3h2.d.e.i2l3iejehdmdn2mk.k.8d.dh2j3h2d.e.i2l3i2jejh2dndmk.k.8k.dmdh"
				  "j3h2.e.ei2l3i.ej3h2dmd.k.10kmdnh2j3he.ei2l3i.eh2j3h2d.k.10km2ndmh2j2ehei2l3i.e.h2j3h2.d.10km2n2md.h2ejei2l3i2e.dh2j3h2d.10km2n2m2.d.ehei2l3i2e.d.hj3h2d.d.8km2n2m2.k.d.ehil3i2e.e.h2"
				  "j3hdnd.k.6k.mn3m.k.3eheil3i2.e.h2j3hdndnm.k.4k.kmn3mk.3d.ehi2l3i2.ehj3hd.dn3m.k.4k.mn3m.k.d.dhejil3i2ehej2hd.d.mn3m.k.4km2n2m2.d.dh2jejil3i2ejeh2.d.km2n2m2.k.4km2n2md.dh2j3ehil3i2e"
				  "jehd.3kmn3mk.k" },
				{ 10, 42, 16, 22, 0,
				  ".6d.dh2j3h2d.e.i2l3i2jejh2dndmk.k.8k.dmdhj3h2.e.ei2l3i.ej3h2dmd.k.10kmdnh2j3he.ei2l3i.eh2j3h2d.k.10km2ndmh2j2ehei2l3i.e.h2j3h2.d.10km2n2md.h2ejei2l3i2e.dh2j3h2d.10km2n2m2.d.ehei2l3"
				  "i2e.d.hj3h2d.d.8km2n2m2.k.d.ehil3i2e.e.h2j3hdnd.k.6k.mn3m.k.3eheil3i2.e.h2j3hdndnm.k.4k.kmn3mk.3d.ehi2l3i2.ehj3hd.dn3m.k.4k.mn3m.k.d.dhejil3i2ehej2hd.d.mn3m.k.4km2n2m2.d.dh2jejil3i"
				  "2ejeh2.d.km2n2m2.k.4km2n2md.dh2j3ehil3i2ejehd.3kmn3mk.k.4km2ndmdh2j3h2ei2l3i2ehe.d.k.mn3m.k.6kmdndh2j3h2d.ei2l3i2ehe.d.kmn3mk.8kmdh2j3h2d.e.ei2l3ijehd.dmn3mk.k.6k.dmh2j3h2.d.e.i2l3"
				  "iejehdmdn2mk.k.2" },
				{ 10, 42, 16, 22, 0,
				  ".4km2n2md.h2ejei2l3i2e.dh2j3h2d.10km2n2m2.d.ehei2l3i2e.d.hj3h2d.d.8km2n2m2.k.d.ehil3i2e.e.h2j3hdnd.k.6k.mn3m.k.3eheil3i2.e.h2j3hdndnm.k.4k.kmn3mk.3d.ehi2l3i2.ehj3hd.dn3m.k.4k.mn3m."
				  "k.d.dhejil3i2ehej2hd.d.mn3m.k.4km2n2m2.d.dh2jejil3i2ejeh2.d.km2n2m2.k.4km2n2md.dh2j3ehil3i2ejehd.3kmn3mk.k.4km2ndmdh2j3h2ei2l3i2ehe.d.k.mn3m.k.6kmdndh2j3h2d.ei2l3i2ehe.d.kmn3mk.8km"
				  "dh2j3h2d.e.ei2l3ijehd.dmn3mk.k.6k.dmh2j3h2.d.e.i2l3iejehdmdn2mk.k.8d.dh2j3h2d.e.i2l3i2jejh2dndmk.k.8k.dmdhj3h2.e.ei2l3i.ej3h2dmd.k.10kmdnh2j3he.ei2l3i.eh2j3h2d.k.10km2ndmh2j2ehei2l"
				  "3i.e.h2j3h2.d.6" },
				{ 10, 42, 16, 22, 0,
				  "k.kmn3mk.3d.ehi2l3i2.ehj3hd.dn3m.k.4k.mn3m.k.d.dhejil3i2ehej2hd.d.mn3m.k.4km2n2m2.d.dh2jejil3i2ejeh2.d.km2n2m2.k.4km2n2md.dh2j3ehil3i2ejehd.3kmn3mk.k.4km2ndmdh2j3h2ei2l3i2ehe.d.k.m"
				  "n3m.k.6kmdndh2j3h2d.ei2l3i2ehe.d.kmn3mk.8kmdh2j3h2d.e.ei2l3ijehd.dmn3mk.k.6k.dmh2j3h2.d.e.i2l3iejehdmdn2mk.k.8d.dh2j3h2d.e.i2l3i2jejh2dndmk.k.8k.dmdhj3h2.e.ei2l3i.ej3h2dmd.k.10kmdn"
				  "h2j3he.ei2l3i.eh2j3h2d.k.10km2ndmh2j2ehei2l3i.e.h2j3h2.d.10km2n2md.h2ejei2l3i2e.dh2j3h2d.10km2n2m2.d.ehei2l3i2e.d.hj3h2d.d.8km2n2m2.k.d.ehil3i2e.e.h2j3hdnd.k.6k.mn3m.k.3eheil3i2.e."
				  "h2j3hdndnm.k.4" },
				{ 11, 51, 51, 28, 51,
				  ".28a2.40a.7ai2a.8a.29aia.6ai2a.7afa.28ai2a.4ai3a.6afa.29ai3a.3ai4a.4af2a.24a.4ai3a.2ai5a.3af3a.23aia2.2ai4a3i5a4f4a.4a.18ai3a.ai5a2i6a2f5a.2a2ca.17ai4ai2f4ai2f3i2af6a3c2a.18ai5af5c"
				  "f5c2f5ca2c4a.18ai2f8c2f5c2f5c6a.20a3f4a7fc2a2f3c8a.20ac2a6h4a4c2ac8ba.21ac6a6c6af2c5b2a.21ac18afc4b4a.22a3c12a3fc4b4a.23a2na4c4a4n2a2c5b3a.23a2n2a2na7n3a2c4b4a.23ahana2n3ana3n3a2c3"
				  "b5a.23ahan6a2n5adac2b6a.23ae2an4ae2an3ad2acb6a.24ae3a4e4a3d3ab7a2.24ae3a2e2a2d6ab7acba.23a2da19bac2ba.22aia3n4an6m5j2a3cb2a.16a4.a2n5a2ian5m3j7ab2a.14a2o2k2a2mn3a2i4an3m4j8a4.12ao5"
				  "ka2m2a2i6am4j11am2a2.11ao5kafa2i9aj13am4ja.9ao6ka2i10faj10a3nm4j2a.8ao6a2i9f3ca10n4m4j2a.7a8i9f3c3alh3e2c3an3m4j3a.4a2o3k2gai8f2c4b3ah3e3c2an3m4j3a.3ao6k2gai5f2c4b4ah4e3c2an3m4j4a."
				  "2ao6k2gdai2f2c4b4a2h4e3c2b2an2m4j4a.ao7k2g2af2c4b4a2h5e4cb3an2m2a4j3a2o6k2g2dac3b5a2h6e5b4an2ma.4a3.ao6k2g2d2ab4a3h7e5b6ana2.8ak2o2k3g3d2ab2a2h8e7b7a2.9ak6g3d2aba2.ah6e8b8a.10agk3g"
				  "4d3a2.4ae12b8a.12ag6d4a.6abe8b9aga2.10adg2d6a.5a4b3e2b11akg2da.10a2d6a.4a2o4a2b12a2kg3da.12a6.4ao8a4b4a4k2g3d2a.22ao7k2g3a4k2g5d4a.22ak8g2d3a.ag4d5a2.23agk3g5d3a.3a3d3a3.26a2g3d6a."
				  "7a3.31a3d3a3.45a3.28" },
				{ 11, 51, 50, 28, 50,
				  ".28a2.40a.7ai2a.8a.29aia.6ai2a.7afa.28ai2a.4ai3a.6afa.29ai3a.3ai4a.4af2a.24a.4ai3a.2ai5a.3af3a.23aia2.2ai4a3i5a4f4a.4a.18ai3a.ai5a2i6a2f5a.2a2ca.17ai4ai2f4ai2f3i2af6a3c2a.18ai5af5c"
				  "f5c2f5ca2c4a.18ai2f8c2f5c2f5c6a.20a3f4a7fc2a2f3c8a.20ac2a6h4a4c2ac8ba.21ac6a6c6af2c5b2a.21ac18afc4b4a.22a3c12a3fc4b4a.23a2na4c4a4n2a2c5b3a.23a2n2a2na7n3a2c4b4a.23ahana2n3ana3n3a2c3"
				  "b5a.23ahan6a2n5adac2b6a.23ae2an4ae2an3ad2acb6a.24ae3a4e4a3d3ab7a2.24ae3a2e2a2d6ab7acba.23a2da19bac2ba.22aia3n4an6m5j2a3cb2a.16a4.a2n5a2ian5m3j7ab2a.14a2o2k2a2mn3a2i4an3m4j8a4.12ao5"
				  "ka2m2a2i6am4j11am2a2.11ao5kafa2i9aj13am4ja.9ao6ka2i10faj10a3nm4j2a.8ao6a2i9f3ca10n4m4j2a.7a8i9f3c3alh3e2c3an3m4j3a.4a2o3k2gai8f2c4b3ah3e3c2an3m4j3a.3ao6k2gai5f2c4b4ah4e3c2an3m4j4a."
				  "2ao6k2gdai2f2c4b4a2h4e3c2b2an2m4j4a.ao7k2g2af2c4b4a2h5e4cb3an2m2a4j3a2o6k2g2dac3b5a2h6e5b4an2ma.4a3.ao6k2g2d2ab4a3h7e5b6ana2.8ak2o2k3g3d2ab2a2h8e7b7a2.9ak6g3d2aba2.ah6e8b8a.10agk3g"
				  "4d3a2.4ae12b8a.12ag6d4a.5a2be8b9a.13adg2d6a.5akoab3e2b11a.15a2d6a.6ak3a2b12a2ga.16a6.8agk2ga4b4a4g3da.30ag4d3a4k3g2d3a.31a3d3a3kg5d3a.35a5g3d6a.41a3d3a3.45a3.17" },
				{ 11, 45, 56, 22, 56,
				  ".4a6.19a6.13ao4k2a.17ao4k2a.11ao5k2ga.15ao5k2ga.9ao6k3ga.13ao6k2g2a.7ao7k2g2da.8a2.ao7k2g2da.6ao6k2g3da.7ai2a2ko5kag3da.6ak7g3d2a2.6ai2a2k6afagd2a.6ak6g3d3aia.4ai3a2k5afagd3a.7ag6d"
				  "4ai3a.3ai4a2g3af2ad3a.9ag3d5abai2a.2ai5a.agaf3ad2a.11ad6ac2ai3a3i5a4f4ada2.a.10a6fc2ai4a2i6a2f5a2ba2ca.9af7cbaf3ai2f3i2af6a3c2a.10af7c2af3cf5c2f5ca2c4a.11af6c2bafc2f5c2f5c6a.12af7c"
				  "2a6fc2a2f3c8a.12acf6c2bah3a4c2ac8ba.14af7cba4c6af2c5b2a.14af7c2ac9afc4b4a.14acf7cbac5a3fc4b4a.16af7c2aca4n2a2c5b3a.16af7c2ba4n3a2c4b4a.17af7c2a4n3a2c3b5a.17af7c2ban4adac2b6a.17af8c"
				  "ban3ad2acb6a.18a2f7c2a4d3ab7a2.18af6a5d4ab7acba.17af4a17bac2ba.16aia4n10m5j2a3cb2a.15a2n5j2n7m3j7ab2a.14a2mn5j2n6m4j8a4.13a2m6j2m7j11am2a2.12afaj3m2j19am4ja.11af2a3j18a3nm4j2a.10af"
				  "2o3a18n4m4j2a.10af2o10l3h3e2c3an3m4j3a.9afl2o8l3h4e3c2an3m4j3a.9acl4o4l5h4e3c2an3m4j4a.9afl10h5e3c2b2an2m4j4a.9acl9h5e4cb3an2m2a4j3a.9ahl6h6e5b4an2ma.4a3.10ach11e5b6ana2.18ah9e7b7a"
				  "2.20ah6e8b8a.22ae12b8a.24abe8b9a.26ab3e2b11a.25a5b12a4.23ao5a4b4a4k3ga.21ao7k3a4o4k3gda.19ako6k3g2d2ao3k3g2d2a.18ak8g3d3ak4g3d3a.19agk3g4d4ak2g4d4a.21adg3d6adg3d6a.23a3d4a3.a3d4a3."
				  "27a4.7a4.15" },
				{ 11, 56, 50, 32, 50,
				  ".32a2.45a.7ai2a.8a.34aia.6ai2a.7afa.33ai2a.4ai3a.6afa.34ai3a.3ai4a.4af2a.29a.4ai3a.2ai5a.3af3a.28aia2.2ai4a3i5a4f4a.4a.23ai3a.ai5a2i6a2f5a.2a2ca.22ai4ai2f4ai2f3i2af6a3c2a.23ai5af5c"
				  "f5c2f5ca2c4a.23ai2f8c2f5c2f5c6a.25a3f4a7fc2a2f3c8a.25ac2a6h4a4c2ac8ba.26ac6a6c6af2c5b2a.26ac18afc4b4a.27a3c12a3fc4b4a.28a2na4c4a4n2a2c5b3a.28a2n2a2na7n3a2c4b4a.28ahana2n3ana3n3a2c3"
				  "b5a.28ahan6a2n5adac2b6a.28a9e2an3ad2acb6a.24a6i7a7d3ab7a2.14a9i13aj2a2d4ab7acba.12ao4k2ai15a15bac2ba.11ao5k2gai14an7m5j2a3cb2a.9ao6k2g2ai7f6an7m3j7ab2a.8ako6k2g2daf10c2an6m4j8a4.7a"
				  "ko5k2g2d2afc11am7j11am2a2.6ak7g3d2ac6b6aj17am4ja.5agk5g3d3ab13aj13a3nm4j2a2.4ag7d3ab3a25n4m4j2aka.4ag4d4a5.af2o10l3h3e2c3an3m4j3aga.4ad6a.6afl2o8l3h4e3c2an3m4j3agda.4a6.7acl4o4l5h4"
				  "e3c2an3m4j4ada.18afl10h5e3c2b2an2m4j4ada.18acl9h5e4cb3an2m2a4j3a2.19ahl6h6e5b4an2mak3ga3da.19ach11e5b6ana2g5d3a.20ah9e7b7a2g4d4a.22ah6e8b8a.ad6a.24ae12b8a.3a6.25a2be8b9a.34ao2ab3e2"
				  "b11aga.32ao4a2b12a2kgda.30ako6a4b4a4k2g2d2a.29ak8g3a4k4g3d3a.30agk3g4d4ak2g4d4a.32adg3d6adg3d6a.34a3d4a3.a3d4a3.38a4.7a4.16" },
				{ 11, 16, 16, 8, 8,
				  ".5a6.9ao5la.7ao6l2a.5ao8l2a.3ao3h2o3l3ha.ao4h2o3l3h2a2o9l2h3a2o8l2h4a2o7l3h4a2l2o2l5h5a2l4h2l2h6a.al3h9a.3ah10a.5ah8a.7ah6a.9a6.5" },
				{ 11, 16, 16, 8, 8,
				  ".5a6.9ao5la.7ao6l2a.5ao8l2a.3ao8l3ha.ao3h2o4h2lh2a2o3h2o4h5a2o8l3h3a2o7l3h4a2l2o2l5h5a2l8h6a.al5h7a.3ah10a.5ah8a.7ah6a.9a6.5" },
				{ 11, 24, 24, 12, 12,
				  ".9a6.15a3o5la3.11ao9l3a.9ao11l3a.7ao12l3ha.5ao5h2o6l4ha.3ao5h4o5l4h2a.2ao5h4o4l4h3a.2ao6h2o5l4h3a.ao13l5h4a2o13l3h6a2o12l3h7a2o11l4h7a2lo8l6h7a2l14h8a.al6h2l4h8a.2al5h4lh10a.2ahl4h"
				  "15a.3ah18a.5ah16a.7ah14a.9ah12a.11a3h6a3.15a6.9" },
				{ 11, 24, 24, 12, 12,
				  ".9a6.15a3o5la3.11ao9l3a.9ao11l3a.7ao12l3ha.5ao13l4ha.3ao14l4h2a.2ao4h2o7lh2lh3a.2ao3h4o6h7a.ao4h4o5lh8a2o5h2o6l2h7a2o12l5h5a2o11l5h6a2lo8l6h7a2l14h8a.al12h8a.2al9h11a.2ahl7h12a.3ah"
				  "18a.5ah16a.7ah14a.9ah12a.11a3h6a3.15a6.9" },
				{ 11, 32, 32, 16, 16,
				  ".12a8.21a3o7la3.17ao11l3a.14a2o13l3a2.11ao15l4ha.9ao16l5ha.7ao17l5h2a.6ao6h4o7l5h2a.5ao7h5o6l5h3a.3ao8h5o6l5h4a.2ao8h4o6l6h4a.2ao9h2o7l6h4a.ao18l6h6a2o18l4hlh6a2o17l4h9a2o16l4h10a2"
				  "lo14l5h10a2lo12l8h9a2l2o9l9h10a2l19h11a.al9h2l6h11a.2al8h4l4h12a.2ahl7h5lh14a.3ahl6h19a.5ah2l4h18a.6ah24a.7ah22a.9ah20a.11a2h16a2.14ah14a.17a3h8a3.21a8.12" },
				{ 11, 32, 32, 16, 16,
				  ".12a8.21a3o7la3.17ao11l3a.14a2o13l3a2.11ao15l4ha.9ao16l5ha.7ao17l5h2a.6ao17l5h2a.5ao18l5h3a.3ao19l5h4a.2ao5h4o9lh4lh4a.2ao5h5o8h5lh4a.ao6h5o7lh11a2o6h4o8l2h10a2o7h2o8l4h9a2o16l7h7a"
				  "2lo14l7h8a2lo12l8h9a2l2o9l9h10a2l19h11a.al17h11a.2al13h2lh12a.2ahl11h16a.3ahl9h16a.5ah2l4h18a.6ah24a.7ah22a.9ah20a.11a2h16a2.14ah14a.17a3h8a3.21a8.12" },
				{ 12, 56, 46, 29, 46,
				  ".39a2.53aj2a.51aj3la.49aljl2i2a.40a10i4a.40aj3l7a4ia.38aj4l7i6a.6a2.28aj5l7i7a.4ao2a.26aj6l7i8a.2ao3fa.26a21.3a2jfca.12a2.11a7o4a6he3a.2ajoa3.12ae2a2.8aoa5oao2aoa5e4ga.ajojca.11ae3"
				  "d2a.7aoaoa4ja2oa5he3g2a.ajojca.10ae4da.8aoao5ja2o5jae3g2a.ajojca.9ahe4da.7ahoaoa2o2jaoa3o2jae3g3a2jojca.8ah2e4a.8ah2aoa2o2jaoa3oj2ae2g4a2jojca.7ah3e4a.8ah2aoa2oj2a5j3ae2g4a2jojca.7"
				  "ah3e3a.10ahaja2j3a5j2ae2g4a.ajojca.7ah3e3a.10ah2aj4ah2aj3ae2g5a.ajojca.6aoh3e2a.9a3eh2a4h2e2a3e2g6a7.7aohohe2a.7a2j3ae13g7al5a.8aohohe2a.5a2j6a20l7a.6ao2hohe2a.4aj5l25a2lala2.5ao2h"
				  "ohe2a.3al26i5a2iaiaia.4ao2hohe2a.3al17i14a2iaiai2a.3ao2hohea.4al8i31a.2ao3hohea.4a41.2ao3hohe2a.2a4o2ao2n11m9k10i2a.2ao3hohe2a3o6ao2n11m9k10i2a.2ao3hohe2ao6j2ao2n11m9k10i2a.2ao3hoh"
				  "e2ao2j2f3cao2n11m9k10i2a.2ao3hohe2af3c3a37.3ao3hohe3aca4.aj2d4j3d2j3d2j3d2j3d2jd5a.4ao4hohe3a7j4a26d2b2a.3ao4hohe4ao5aj2a2o3ja6o3ja6o3ja2db3a.2ao2h3oe3d2ao5aja2o4jfa4o4jfa4o4jfa2b3"
				  "a.2ao2h3oe3d3af4a3o5jfca2o5jfca2o5jfca2b2a.2ao2h4e3d3ac4a3o4j2fca2o4j2fca2o4j2fca2b3a.a18da2j5afca2j2aj2f2ca2j5afca2d2ba6m4a4m4ad2a2j3fa3ca2ja3f2c2a2j3fa3ca2d2a.ama4m4a4m3ad3a2f3ca"
				  "ca4fafc3a4f3caca2bd2a.am2a4m4a4m2abd2ba2c4a6c4a6c4a2bd2ba.am3a4m4a4ma2d3ba26b4a.2am4a4m4a5.ad2b2d2b3d2b3d2b3d2b3d2b6a.4a16.3ab3d2b3d2b3d2b3d2b3d2b5a.25a30.5" },
				{ 12, 56, 46, 29, 46,
				  ".39a2.53aona.51ao2nma.49an3m2ka.40a10m2k2a.40aj3l7a4ia.38aj4l7i6a.6a2.28aj5l7i7a.4ao2a.26aj6l7i8a.2ao3fa.26a21.3a2jfca.12a2.11a7o4a6he3a.2ajoa3.12ae2a2.8aoa5oao2aoa5e4ga.ajojca.11a"
				  "e3d2a.7aoaoa4ja2oa5he3g2a.ajojca.10ae4da.8aoao5ja2o5jae3g2a.ajojca.9ahe4da.7ahoaoa2o2jaoa3o2jae3g3a2jojca.8ah2e4a.8ah2aoa2o2jaoa3oj2ae2g4a2jojca.7ah3e4a.8ah2aoa2oj2a5j3ae2g4a2jojca"
				  ".7ah3e3a.10ahaja2j3a5j2ae2g4a.ajojca.7ah3e3a.10ah2aj4ah2aj3ae2g5a.ajojca.6aoh3e2a.9a3eh2a4h2e2a3e2g6a7.7aohohe2a.7a2j3ae13g7al5a.8aohohe2a.5a2j6a20l7a.6ao2hohe2a.4aj5l25a2lala2.5ao"
				  "2hohe2a.3al26i5a2iaiaia.4ao2hohe2a.3al17i14a2iaiai2a.3ao2hohea.4al8i31a.2ao3hohea.4a41.2ao3hohe2a.2a4o2ao2n11m9k10i2a.2ao3hohe2a3o6ao2n11m9k10i2a.2ao3hohe2ao6j2ao2n11m9k10i2a.2ao3h"
				  "ohe2ao2j2f3cao2n11m9k10i2a.2ao3hohe2af3c3a37.3ao3hohe3aca4.ad2j5d2j3d2j3d2j3d2j3d4ba.4ao4hohe3a7d3ja26d2b2a.3ao4hohe4ao5adja2o3ja6o3ja6o3ja2d3ba.2ao2h3oe3d2ao5aja2oao2jfa4o4afa4oao"
				  "2jfa2bd2a.2ao2h3oe3d3af4a3oa3ojfca2o4a3ca2oa3ojfca2d2a.2ao2h4e3d3ac4a3o2aoj2fca2o4jafca2o2aoj2fca2d2ba.a18da2j5f2ca2j5f2ca2j5f2ca2b3a6m4a4m4ad2a2j3f3c2a2j3f3c2a2j3f3c2a2b2a.ama4m4a"
				  "4m3ad3a2f3c3a4f3c3a4f3c3a2b3a.am2a4m4a4m2ab4a2c4a6c4a6c4a2b4a.am3a4m4a4ma2b4a26b4a.2am4a4m4a5.ab2d3b2d2b3d2b3d2b3d2b3d5a.4a16.3abd3b2d2b3d2b3d2b3d2b3d3ba.25a30.5" },
				{ 13, 62, 25, 31, 25,
				  ".19a24.33a5f12ef11a5.25a3f16e2f12e4a3.19a3f19e2f7efe10a3.15af22e2f5efe15a.13af23a2f3efe18a.11af23ah2afe17cec3a.9af23ai2hgae15cec6a.8af22eah2gdae13cec8"
				  "a.7af21e4ad2ae12c13a.6af17efe7a2e9cec15a.6af15e11c2e7c19a.6af13e13c2e5c21a.6a4f8e15c2e3c20a4.5ai2hgaf5e17c2ec20bai2hga.3ai3hgdafe20c20b3ai3hgda.2ah3gd2"
				  "ag44ah3gd2a.2a5d2ag44ag2a5.2aigiga2d46a2igiga.2aigiga2e12c10b2c8b14a2igiga.2aigiga.a3e6c13b2c5b14a3.aigiga.agigia.5a3ec15b2c3b13a3.5agigia2gigia.8a5c11"
				  "b13a5.8agigia2gigia.13a24.13agigia.a4.52a4." },
				{ 13, 66, 14, 33, 14,
				  ".15a36.24a6f17e2f13e4a6.15a3f22a4f7e15a3.11af24ai2hgafe20c3a.9af22efeah2gdae11cecec10a.7a4f19e4ad4ae10c13a4.5ai2hgaf13e10a4e6c17ai2hga.3ai3hgdaf6e17c2"
				  "e2c20bai3hgda.2ahi2g2dag48ahi2g2da.2aghg2d2ag48aghg2d2a.3a4da3ed44ba3da4.3aigiga.3a7c15b2cb14a7.3aigiga.agigia.11a32.11agigia.a4.56a4." },
				{ 14, 52, 71, 26, 5,
				  ".24a4.47ao2nla.45ao3n2la.43ao4n2lia.42ano3nli2a.42an4l2i2a.42al4i4a.43ai6a.45ai4a.46a6.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46a"
				  "m2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46am2hea.46a"
				  "m2hea.24a.21am2hea.21a.aoa.20am2hea.20aca2o2a.14a16.14ac2a2o3a.12ad3a10c3a.12ac3a2o4a.10ad3ao2n2l2i3eac3a.10adc3a2o5a.8ad4ao2n2l2i3eac4a.8acdc3a2o6a8d5ao2n2l2i3eac5a8c2dc2a.2ao7g3d"
				  "8ao2n2l2i3ac16dc2a.2ao8g2d9aon2l2i3ac16dc2a.2ao8g2d9aon2l2i3ac15d2c2a.2ao8g2d9aon2l2i3ac15d2c2a.2ao9gd10a8c16d2c2a.2ao9d16c12d2c4d3c2a.3ao7d3cd10a4c10d3c4d3ca.5ao6d2c2d9ak3jac9d2c4"
				  "d4a.6ao7c2d9ak4jfac14d4a.7ao6g3d8ak3jf2ac8d3c2d4a.9ao5g5d6aj4fbac6d5cd4a.10ao5g6d5afjf2b2ac5d11a.11ao5g7d4afb3ac4d12a.13ao5g9d2a4c2d14a.15ao5g12d17a.17ao6g10d16a.19a2o6g8d14a2.22ao"
				  "5g8d5g2d6a.25a2o3g15d4a2.28ao2g15d3a.31a3g14a3.35a5g4a5.43a4.24" },
				{ 14, 52, 70, 18, 5,
				  ".16a4.47ao2nla.45ao3n2la.43ao4n2lia.42ano3nli2a.42an4l2i2a.42al4i4a.43ai6a.45ai4a2.45a5ea.46am2heba.45am2heba.45am2heba.45ahmh2ba.45ahm2hea.46am2hea.46am2heba.45am2heba.45ahmheba.4"
				  "5ahm2hea.46am2hea.46am2heba.45am2heba.45am2heba.45ahm2hea.46am2hea.46am2heba.45am2heba.45am2heba.45ahm2hea.46am2hea.46am2heba.45am2heba.45am2heba.45ahm2hea.45ahm2hea.46am2heba.21a."
				  "23am2heba.20aca.22am2heba.19ac2a.22ahm2hba.18adc2a.22ahm2hea.17ad2c2a.23am2heba5.12ad2c2a.23ama5cac2a2.9ac2dc2a.20a11eac3a2.3a4c3dc2a.19ad2a3nl2i2e2ac5a3c7dc2a.18ad2ao2n2l2i3eac15d"
				  "2c2a.a2.13ad3ao2n2l3i2eac15d2c2a2o2a2.10ad5aon3l2i2eac14d3c2a2o4a2.7ad6aon3l2i2eac14d3ca.2ao5a.a5d7ao2n2l2i2eac14d3ca.2ao6aog2d10aon2l2i2ac9d2c4d3a.3ao8g3d9aona5c10d2c3d4a.3ao9g2d1"
				  "0a2d3c17d4a.4ao8g2d13a4c10d3cd4a.5ao9gd12ak3jac8d4cd4a.5ao10d11ak4jfac6d9a.7ao8d12ak3j2fac5d10a.7ao8c3d9aj4fbac4d11a.8ao8g3d8afjf2b2ac3d11a.10ao8g4d7afb3ac2d12a.12ao7g7d5a4cd13a.14"
				  "ao6g15d14a.16ao6g14d7gd5a.18ao7g13d4g3d3a2.20ao9g10dg6d2a.23a3o8g15da.27a2o6g14a2.30a3o3g11a3.35a2o2g8a2.40a10.21" },
				{ 14, 51, 68, 10, 5,
				  ".8a4.46ao2nla.44ao3n2la.42ao4n2lia.41ano3nli2a.41an4l2i2a.41al4i4a.42ai6a2.43ai4aba.44a4hea.45am2heba.44am2h2ea.44ahm2heba.44am2heba.44ahm2hea.45am2heba.44am2h2ea.44ahm2heba.44am2h"
				  "eba.44ahm2hea.45am2heba.44am2h2ea.44ahm2heba.44am2heba.44ahm2hea.45am2heba.44am2h2ea.45am2heba.44am2heba.44ahm2hea.45am2heba.22a2.20am3hea.21ac2a.20am2heba.20ac2a.20am2heba.19adc2a"
				  ".20ahm2heba.18adc2a.21am2heba.17acdc3a.20am3hea.17acd2c2a.21am2heba.15ac2d2c2a.21am2heba.2a5.5a3c4d2c2a.20ahm2hea4c4a5c7d2c2a.21am2a5eac15d3ca.21a5i3eac15d3ca.19a5l3i2eac15d3ca.18a"
				  "daon3l2i3ac15d4a.17ad2ao2n2l3i2eac9dc4d3a.17ad3ao2n3l2i2eac8d3c3d3a.17ad4ao2n2l2i3ac8d2c4d3a.16ad5ao2n2l3iac12dcd4a.2a2.11ad7aon3la2c11d3cd4a.ao2a3.6a3d8aoa3dc11d4cd3a.3ao4a3.a2gd1"
				  "1ad3a4c8d8a.3ao7aog2d14ak2j2ac6d9a.4ao9g2d12ak3j2fac4d9a.5ao9g2d12ak3jf2ac4d8a.7ao9g2d10aj5fbac3d9a.7ao10d12aj2f2b2acd10a.9ao9d2cd9abfb3acd10a.10ao9c3gd9a2ba2d12a.11ao10g5d8ag2d6g2"
				  "d3a.13ao9g16d5g3d2a.15a2o7g17d2g5da.18ao7g23a.20a2o8g18a2.23ao12g12a.26a2o11g9a2.29a4o7g7a2.35a5o3a6.42a3.24" },
				{ 14, 52, 64, 5, 5,
				  ".3a4.47ao2nla.45ao3n2la.43ao4n2lia.42ano3nli2a.42an4l2i2a.42al4i4a.43ai6a2.44ai4aeba.44a4mheba.45am2h2ea.45ahm2heba.45am3heba.45am2h2ea.45ahm2heba.45am3heba.45am2he2a.45ahm2heba.45"
				  "am3heba.45am2he2a.45ahm2heba.45am2h2eba.45am2heba.26a.18ahm2heba.24aca.18am2h2eba.23aca.18ahm2heba.22ac3a.18am3heba.21adc2a.19am2h2ea.21adc3a.18ahm2heba.19acd2c2a.19am3heba.18ac2d2"
				  "c2a.19am2h2ea.18ac2d2c2a.19ahm2heba.16ac4d2c2a.19am3heba.13a2c5d3ca.20am2h2ea.4a7.ac7d3ca.20ahm2heba.2ac7ac8d4a.21am3heba3c17d3a.22am2hea3eac16d3a.22ahma3i3eac15d3a.23a4l2i2eac9d3c"
				  "3d3a.22adan2l2i3eac8d2c4d3a.20a2daon2l3i2eac11dc2d3a.19ad2ao2n3l2i3eac9d3cd3a.19ad3ao2n3l2i3ac8d8a.19ad4ao2n2l3a2c9d8a.18ad5ao2n3a2c11d7a.19ad6ao2nad2a4c6d8a.19ad7a3d2ak2jfac5d8a.1"
				  "8ad12ak4jfac3d8a.17a2d13ak3j2fac3d8a.7a6.3ag2d12ajk2j2fbac2d8a.7ao6a3og3d12aj3fb2acd9a.8ao10g2d12af3b3ad5gd3a.9ao11g2d12ab3a2d5g3d2a.10ao12d2cd10a3g2d5g3da.12ao11d2cd11g4d3g5a.14ao"
				  "10c3g4d2g10dg5a.16ao11g22a.17ao11g21a.19ao11g19a.21a3o11g3o3g9a.25a2o16g6a2.28a2o15g2a3.32a3o11a3.38a11.20" },
				{ 14, 59, 59, 5, 5,
				  ".3a4.54ao2nla.52ao3n2la.50ao4n2lia.49ano3nli2a.49an4l2i2a.49al4i4a2.49ai6aeba.49ai4ah2eba.49a4m2h2eba.51am3he2ba.51am3he2ba.51am3he2ba.51am3he2ba.51am3he2ba.30a.20am3he2a.29aca.20a"
				  "m3he2a.27ac2a.21am3he2a.26ac3a.21am3heba.25adc3a.21am3heba.24ad2c3a.21am3heba.23acd2c3a.21am3heba.22ac2d2c3a.21am3heba.21ac3d2c2a.22am3heba.20ac3d3c2a.21ahm3heba.18ac5d3ca.22ahm3he"
				  "ba.16ac6d4a.23ahm2h2eba.14ac7d4a.24ahm2h2eba.6a7c9d3a.25ahm2h2eba.4ac16d4a.25ahm2h2eba.2a2c12dc3d4a.26ahm2h2eba3eac10d3c3d3a.27ahm2h2ea2ieac10d2cdc2d3a.28ahm2ha2i3eac12d2cd3a.29ahm"
				  "a2l2i3eac10d8a.29a3nl3i3ac10d7a.30a2n2l4i3ac9d7a.28a3on3l3i3ac9d7a.27ad2ao2n3l3iac9d8a.27ad3ao2n3l2ac10d7a.28ad4ao2n3adca4c5d7a.28ad5ao2nad2ak2j2ac3d8a.28ad6a3d2ak3j2fac2d8a.27ad11"
				  "ajk3jf2acd9a.27ad11aj5fbacd4gd3a.28ad12aj2f2b2ad5g2d2a.27ad13abfb3ad5g4a.27agd14a2ba2gd4g5a.25a2g3d15adg3d3g4a.18a8o3g3d14g6dg4a.18ao13g2d11g13a.19ao14d2cd5g15a.21a2o12c3g19a.24ao1"
				  "3g19a.26ao13g9og6a2.28ao13g4o6g4a.31ao23ga2.33a2o20a2.37a5o10a5.44a10.22" },
				{ 14, 63, 53, 5, 5,
				  ".3a4.58ao2nla.56ao3n2la.54ao4n2lia.53ano3nli2a.53an4l2i2a2.39a.12al4i4aba2.36aca.12ai6ahe2ba.35ac2a.12ai4am2he2ba2.33ac3a.12a4hm3h2eb2a.32ac4a.15a2m4he2ba.31ad2c3a.16ahm3h2eba2.29a"
				  "cd2c3a2.15a2m3h2e2ba.28ac2d3c3a.16ahm3h2eba2.26ac3d3c2a.17ahm3h2e2ba.26ac3d4ca.17a2m4he2ba2.23ac5d4a.19ahm3h2eb2a.21ac6d5a.19a2m4he2ba.20ac7d4a.21ahm3h2eba2.17ac9d3a.22a2m3h2e2ba.1"
				  "4a2c10d4a.23ahm3h2eba2.8a4c8dc3d4a.24ahm3h2e2ba.6ac11d3c3d3a.25a2m4he2ba2.3ac12d2c4d4a.26ahm3h2eb2a.2a2c14d7a.27a2m4he2ba3eac12d8a.29ahm3h2ea2i2eac12d7a.30a2m3h2a2i3ea2c10d7a.32ahm"
				  "2a2l2i4eac9d7a.33aha2l4i4eac8d7a.34adan2l4i2ac9d7a.34a2n4l4iac9d7a.33a2o3n4l2ac2a3c4d8a.32ad2ao3n4ad2ak2jac3d8a.32ad3a2o3nad2ak3jfac2d4gd3a.32ad5a2o2adak4jfbad5g2da.33ad7a2d2ajk2jf"
				  "2bad4g4a.33ad11aj3f2b2ad4g4a.33ad12af3b2ad4g4a.34ad13ab3ag2d3g4a.34ad14a3g9a.35ad16g10a.34ad16g11a.33ag3d13g11a.34ag4d10g12a.31a4o4g2d6g14a.28a4o10d2c2g9og5a.28ao15c2g9o3g3a.29ao18"
				  "g5o7ga.31a2o17go9a2.34a2o23a2.38a2o18a3.42ao15a2.46a15.19" },
				{ 14, 92, 105, 46, 6,
				  ".36a20.71ao4g7d8ca.70ao4g4a4d7ca.69ao5g3ao2nlad6ca.69ao5g2ao3nliad5c2a.68ao5g2ao3nliad5c2a.68ao5g2an3li2ad5c2a.68ao5g2ail2i3ad5c2a.67ao6g3ai4ad6c2a.67ao6g4a4d7c3a.66ao6g7d8c3a.67a2"
				  "4.73am3hah5e2a.77am4hah6eba.76am4heah5e2a.76am3he2ah6ea.75am4hebah6eba.74am3h2eba2h5e2a.74am3he2ba2h6ea.73am4heb2a2eh5eba.72am3h2eba.2ah5e2a.71am4heb2a.2ah6eba.70am4heba.4ah5e2a.70"
				  "am3he2ba.4ah6ea.69am4heb2a.4ah6eba.68am3h2eba.6ah5e2a.67am4he2ba.6ah6eba.66am4heb2a.6ah6e2a.66am3h2eba.8ah5e2a.65am4heb2a.8ah6eba.64am4heb2a.8aeh5e2a.64am3he2ba.10ah6ea.63am4heb2a."
				  "10ah6eba.62am3h2eba.12ah5e2a.61am4he2ba.12ah6eba.60am4heb2a.12ah6e2a.60am3h2eba.14ah6ea.59am4heb2a.14ah6eba.58am3h2eb2a.14aeh5e2a.57am4he2ba.16ah6eba.56am4heb2a.16ah6e2a.56am3h2eba"
				  ".18ah5e2a.55am4he2ba.18ah6eba.54am4heb2a.18ah6e2a.54am3he2ba.20ah6ea.53am4heb2a.20ah6eba.52am3h2eb2a.20aeh5e2a.51am4he2ba.22ah6eba.50am4heb2a.22ah6e2a.50am3h2eba.24ah6ea.49am4he2ba"
				  ".24ah6eba.48am4heb2a.24ah6e2a.47am4he2ba.26ah6eba.46am4heb2a.26ah6e2a.46am3h2eb2a.26aeh5e2a.45am4he2ba.28ah6eba.44am4heb2a.28ah6e2a.43ahm3h2eba.30ah6eba.42am4he2ba.30ah6eba.42am4he"
				  "b2a.30ah6e2a.41am4he2ba.32ah6eba.40am4heb2a.32ah6e2a.40am3h2eb2a.32aeh5e2a.39am4he2ba.34ah6eba.38am4heb2a.34ah6e2a.37am4h2eba.36ah6eba.36am4he2ba.36ah6e2a.36am3h2eb2a.36ah6e2a.35am"
				  "4he2ba.38ah6eba.34am4heb2a.38ah6e2a.33am4h2eb2a.38aeh6eba.32am4he2ba.40ah6eba.32am4heb2a.40ah6e2a.31am4h2eb2a.40aeh6eba.30am4he2ba.42ah6e2a.30am3h2eb2a.42ah6e2a.29am4he2ba.44ah6eba"
				  ".28am4heb2a.44ah6e2a.27am4h2eb2a.44ah7eba.26am4he2ba.46ah6e2a.26am4heb2a.46ah6e2a.25am4h2eb2a.46aeh6eba.24am4he2ba.48ah6e2a.23am4h2eb2a.48ah7eba.22am4he2ba.50ah6eba.22am4heb2a.50ah"
				  "6e2a.21am4h2eb2a.50ah7eba.20am4he2ba.52ah6e2a.20am4heb2a.52ah6e2a.19am4h2eb2a.52aeh6eba.18am4he2ba.54ah6e2a.17am4h2eb2a.54ah7eba.16am4he2ba.56ah6e2a.16am4heb2a.56ah6e2a.15am4h2eb2a"
				  ".56ah7eba.14am4he2ba.58ah6e2a.9a16.56a16.3ao4g6d6a.54ao4g6d6a.2ao4g6d6a.54ao4g6d6a.2ao4g6d6a.54ao4g6d6a.ao5g6d6ca.52ao5g6d6ca2o5g6d6ca.52ao5g6d6ca2o5g6d6ca.52ao5g6d6ca2o5g6d6ca.52a"
				  "o5g6d6ca.a18.54a18." },
				{ 15, 42, 34, 21, 34,
				  ".8a26.15ag6d12c8a.13a2g6d12c9a.a.8a3eag5d12c8a3ea.6aihfeag5d12c7aihfea.6aihfeag5d12c7aihfea.5a2ihfeag5d12c7aihfea2.4a2ihfeag5d12c7aihfea2.4a2ihfeag5d12c7aihfea2.4a2ihfeag5d12c7aihf"
				  "ea2.3agaihfeag5d12c7aihfea2.3agaihfead7c12b5aihfeaba.2agaihfead7a9c3b5aihfeaba.2a15i2h3f2e2a16.ai7h7ai2h3f2e2af2e10c3a2i7h7ai2h3f2e2af2e10c3a2i7h7ai2h2a2fe2af2e10c3a.a15i2ha4e2a16."
				  "2agaihfeag3d3ai2ha4e2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2adaihfeac6ai2h2a2fe2ab7aihfeaba.2agaihfeag3d3ai2h3f2e2ac7aihfeaba.2agaihfeag"
				  "3d4aih3f2e2ac7aihfeaba.2agaihfeag3d5a2h2f2a2c8aihfeaba.2agaihfeag3d7a4dc9aihfeaba.2agaihfeag3d12c9aihfeaba.2adaihfeac13b11aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba"
				  ".2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.3a38.2" },
				{ 15, 42, 36, 21, 36,
				  ".5a32.9ad11c11b10a.8ad11c11b10a.7agd11c11b10a.7agd11c11b11a.6agd11c11b11a.6agd11c4a4c3b11a.6agd9a4cai2h2ac2b11a.5ag2d8ai2hfai4hfa6b7a.5ag2d7ai3hai4hfai3h2fab7a.4ag2d2a5i4ha4hfahi4h"
				  "fa4b4a.5a4i3hahi2hai2hfafa6fai2h2a4.7a2hi4afh2ai3h2fai3h2fai4hfa2.8a2hi3hfafai4hfahi4hfeai2hf2ea.9ah4fe2a2ha9ihfe2aihf2e2a.5a15i2h3f2e2a16.ai7h7ai2h3f2e2af2e10c3a2i7h7ai2h3f2e2af2e"
				  "10c3a2i7h7ai2h2a2fe2af2e10c3a.a15i2ha4e2a16.2agaihfeag3d3ai2ha4e2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2agaihfeag3d3ai2h2a2fe2ac7aihfeaba.2adaihfeac6ai2h2a2fe2ab7aihfeaba."
				  "2agaihfeag3d3ai2h3f2e2ac7aihfeaba.2agaihfeag3d4aih3f2e2ac7aihfeaba.2agaihfeag3d5a2h2f2a2c8aihfeaba.2agaihfeag3d7a4dc9aihfeaba.2agaihfeag3d12c9aihfeaba.2adaihfeac13b11aihfeaba.2agai"
				  "hfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.2agaihfeag3d12c9aihfeaba.3a38.2" },
				{ 16, 82, 52, 41, 52,
				  ".9a2.3a2.74aoa.3aoa.72aoa.5aoa.70aoia.5ao2a.68ao2ia.5ao3a.45a.4a.15ao2ia.7ao3a.43a2.4a2.13ao3ia.7ao4a.41aoa.4aoa.11ao3i2a.7ao4ia.39aoia.5aoa.10ao3i3a.5ao4i2a.38ao2a.6ao2a.9ai4o2ia."
				  "3ao3i3ga.36a2o2ia.6ao3a2.8ai4o2ia3o3i2g2a.36ao3iga.7ao4a.8ai4o7i2g2a.37ao3i2a.7ao3ia.9ai4o5i2g2a.18a4.16ao2i3a.6ao4ia.10ai2o5i2g2a.16a3lmnla3.13ai4oia.4ao3i2ga.11ai2oi4g2a.15a2mn2m"
				  "n2mdn2a2.11a2i3o2ia4o3i2g2a.12ai4g3a.15al2mn8lj2a.12ai3oio6i2g2a.14ag5a.15al4n3mn4j4a.12ai3o6i2ga2.16ak3a.15al5mn2lmn2mj5a.12ai2o4i3ga.18ak3fa.13al6mnml2m2j7a.12aio2i4ga.19ak4a.13a"
				  "l13j7a.13ai4g2a.21ak3a.13al12j7f2a.13ag4a2.21ak3a.12al11j8f3a.13ak2ga.23ak3a.12aj3l5j9f5a.13ak3a.23ak3a.12aj20f2ka.12ak3a.23ak3fa.10aj8lkm3lj8fk2a.11ak3a.23ak3fa.9ak2j2l5m5k2j3f4kg"
				  "aca2.9ak2fa.23ak4ja2.5a2dk2j5lm6k3f7gabc2a.7ak3fa.23ak3j4a5dc2k8m6k6f2ga3c4a2.a4jk3fa.23al2j10cba2k6m6k4f2a6gc4jlal6j2fa.23aj12c2a3cfak4m3k4f2aga4bc5lm2kj2l3j3a.24aj5fjmkj2c3a6k10f"
				  "2a6c4bcm2k2fj6fa.24af6kmk3c2dca4gak7f4a5c5bk5f8ka2.21akmkf4m2k3c2d2ca5fk3f6ga2f3c6k6f6k3a.20am3kgkfkmkfk2c5g2ka2i2f7gig2kfgc6kf2mk2f2k3f2k3a.19am2kf2k2m2kg2fc4do2iki4g9f2i2gc5fa2km"
				  "k2f2k3fak3a.17am3ka3km2kb2gc4doi2k13f2gi2gb6a2kmk2ga2k2a.ak2a.17akm2a.3amkfcb2c5i2g2k3mk8fg2i2gb7abkmka.2ama.2akma.15akm2ka.3amka2b2c5g3c2k2m2k7fbg3cb9k3a.2ak2a.akma.14amkm2a.4aka."
				  "2ab2c10k4fk3f2b15ak2a.2ak2a.2akma.13akm2ka.4aka.3a4b9f3gbg2b13a4.ama.3aka.3aka.12amkmka.4amka.7a5b19a5.5ama.3ak2a.2ak2a.11akm2ka.4ama.13a19.10amka.3aka.3ak2a.9amkmka.5aka.43aka.3ak"
				  "2a.3aka.9ak2mka.4amka.43aka.4aka.3ak2a.7akhefa.5ama.45aka.3aka.4aga.2a.4ah5a2.3aka.45aka.2ak3a.2ah3a4.3ah4e2a.2amka.44ah3a2hak2a.ah5ea5e4a3.3aka.44ah5ea.ak2a.aea4.ah4e2a.2a2.2afa.4"
				  "5a6.3afa.2a.6a2e3a2.3a3h2ea.52ah3a3.8a3.5ah4e2a.50ah5ea.17a6.52a6.6" },
				{ 16, 82, 53, 41, 53,
				  ".64a2.4a2.73aoa.4aoa.71aoia.4ao2a.17a2.3a2.45ao2a.6ao2a.15a2.5a2.43ao2ia.6ao3a.13aoa.5aoa.41ao3ia.6ao4a.11aoia.5ao2a.39ao3i2a.7ao4a.8a2o2a.7ao2a2.37ao3i2a.6ao4ia.7ao3ia.7ao4a.36aoi"
				  "5a.4ao4i2a.6ao4ia.7ao4ia.35ai4o2ia.2ao4i2ga.6ao3i3a.5ao4i2a.36ai3o2i2a2o4ig2a.7ai4oi2a.3ao4i2ga.16a4.17ai4o7ig2a.9ai3o2i2a3o4i2ga.14a3l4a3.15ai3o5i2g2a.11ai3o2io6i2ga2.12a2nmlnmlmn"
				  "dla2.14ai2o4i2g2a.13ai4o6i2ga.13almn2mn2mdnmj3a.14ai6g2a.15ai2o5i2g2a.13al2mn5dndlj4a.14ai3g3a.17aio4i2g2a.13al4n3mn4j6a.14ag4a.19ai5g2a.13al5mn2lmn2lj7a.13ak3a.21ag5a.14al5m3l2mnj"
				  "8a.13ak3a.22ag4a.13al13j8fa.12ak3a.22ak3fa.13aj3l8j9f2a.12ak2fa.22ak4a.12amj19f3a.12ak3a.23ak3a.12akj18f4a.12ak3a.23ak3a.11ak2jl7m3kj4f6ja.11ak2fa.23ak3fa.9agk3j4lm5k2j6f3kca2.8ak3"
				  "fa.23ak3fja2.5a4fk6m6k3j6f2kc3a.7ak3fa.23ak3j4a5d2ca2k2fk2m7k4f5k4c3a2.a4jk3fa.23al2j6mkj2c3a5gk2m6k4f4gf2a2c3jlal7j2a.23aj6fm2k2jc2dca5fk3m2k5f3a2gagabc3jl7j4a.23aj2f2jf2m2k3c2d2c"
				  "a4gk9f3a4ga2c4jm2j8fa.22amjf5kmk4c2d3cka3k8f3a7c4bkm2kf7a.23ak4f3kmkfk2c2d4k2g2ik4f6a5bc4bk5f7a.a.20amkgm2k3m2kbgfc5dmki2oif7ka3gagc6k5f5k3aka.19akfkmkfakmkfcbfc4do2k4g13i2gbc4k3mk"
				  "2gfk8a.17amkam2ka.amkfcb2c4doigk2m2k6g4fgi2gb5fafk8mk4a.16amka.akfa.amkab3c5i2g2km2k8f3gi2gb6a2k3fa4k5a.16amka2mka.2aka.ab2c5g3c2kmk7f3bg3cb6a2kmka.4amk4a.14amka.ak2a.amka.2ab2c9k3"
				  "fk5fb13abk3a.4amk4a.14aka.2aka.2ama.4a4b9gb2f3gb13a4mka.5amk4a.12amka.amka.2aka.8a6b17a6.4aka.5ak5a.12aka.2ama.2amka.14a17.10amka.5ak5a.10amka.2aka.2ama.43aka.5amk4a.10aka.2akfa.2a"
				  "ka.43ama.6amk4a.5a.3a2.3aka.2amka.43amka.5ak5a.5a4hea3mka.2aka.45aka.5ak2f2k2a.4ah5e2mkh2a2e2a.45aka.5ae3h3a.5a3ea2kmkah6a.44aka.4ah6ea.8a.2aka.a2e4a.45aka.3aehe4gka.2a.4a3he2a.2a4"
				  ".46aka.4a4e5a3.4ah5ea.51ae2a3.5ah5ea.5a7.49a2h5a.5a2e2a3.62a2he3a2.7a2.67a4.15" },
				{ 16, 82, 54, 41, 54,
				  ".11a.a.78aoa2.78aigoa.76aoigo2a.74ao2g2o2a.51a.22aoigaio2a.49aia2.19ao2ia.ao3a.47aogo2a.17ao3igao4ia.46aogioa.17ao3ig2io3ia.45aoigio2a.16ai4g2o2i2ga.44ao2igio2ia.15ai4g2o2i2ga.43ao"
				  "3igio4a.15ai4o3iga.44ao3igio4a.15ai2o4i2ga.43ao3i2gio3i2a.14aio5i2a.44ai5gio2i2ga.15ao3i4a.21a5.19ai4gioi2ga.16ai5g2a.18a3lmnlma3.16ai6oi2ga.17ag5a.17a2mn2mn2mdn2ja2.15ai2o4i2a.19a"
				  "k3a.17al2mn5dn2lj3a.14aio5iga.19ak4a.15al4n3mn4j5a.13ao4i3ga.19ak4a.14al5mn2lmn2mj6a.13ai5g2a.19ak4a.14al5mnml2m2j7a.13ag6a.21ak3a.13al13j8a.13ak2g2a.22ak3a.13al12j8fa.13ak3a.23ak3"
				  "a.13al10j9f2a.13ak3a.23ak3a.13aj5l2j11f4a.12ak3a.23ak3a.12aj17f6a.12ak2fa.23ak3fa.10amj5l3m4kj7f2k2a.11ak2fa.23ak3fa.9amkj2l5m5k2j7fk2ca2.8ak3fa.24ak3ja2.5a2bk4f2j2m6k3jf5k2fc3a.7a"
				  "k3fa.23ak2j5a5dca2fk5m7k5f5gabc3a2.a4jk3fa.23al2j10d2a3k2fk2m6k4f3g3agabc3jlal6kjfa.23aj12c3a6k3m3k5f2a4gabc4lm2kj2l2j4a.24aj5fjmkj2cd2ca5fk9f2aga4bc3bcm2k2fj6fa.24af6m2k3c2d2ca5k7"
				  "f4a6c4bk5f8ka2.21akmkf4m2k3c2d3cf2a2gk3f6a6c6k6f6k3a.20am3kgkfkmkfk2c5dik2fgf10af2g2c6kf2k3f2k3fk4a.19am2kf2k2m2kg2fc4do2kmf12k3i2gbc4fa2kmk2f2k3fak3a.17am3ka3km2kb2gc4doim2f12k3i2"
				  "gb6a2kmk2gak3a.ak2a.17akm2a.3amkfcb2c5i2m2f12k2fgigb7abkmka.akma.2akma.15akm2ka.3amka2b2c5g2m2k2f9k3fg2cb9k3a.2ak2a.akma.14amkm2a.4aka.2ab2c6k5f2a3f2k3f2gb11ak2a.2ak2a.2akma.13akm2"
				  "ka.4aka.3a4b4k13f4b8a4.ama.3aka.3aka.12amkmka.4amka.7a5k10f6b3a5.5ama.3ak2a.2ak2a.11akm2ka.4ama.13a3f10a6.10amka.3aka.3ak2a.9amkmka.5aka.16a3f4a3.17aka.3ak2a.3aka.9ak2mka.4amka.19a"
				  "4.20aka.4aka.3ak2a.7akhefa.5ama.45aka.3aka.4aga.2a.4ah5a2.3aka.45aka.2ak3a.2ah3a4.3ah4e2a.2amka.44ah3a2hak2a.ah5ea5e4a3.3aka.44ah5ea.ak2a.aea4.ah4e2a.2a2.2afa.45a6.3afa.2a.6a2e3a2."
				  "3a3h2ea.52ah3a3.8a3.5ah4e2a.50ah5ea.17a6.52a6.6" },
				{ 17, 68, 32, 35, 8,
				  ".31a8.58a2k8a2.54a2k10i2a.30a3.19ak12i3a2.27a10.12ak12i5a.12a3.2a4.4a3fa4fa8.7ak12i6a.5a3.2a7fa3.2a9fa5fa3.5ak12i8a.3a7fa4f2a5.2a13fa4.4ai2k10i6e2a.2a2fa17.2a18.3ai4k7i7e3a.2a18.5a"
				  "15fa4i6k4i8e4a3fa17.5a3.2a4.a6f2a2ei16e4a10.a5.2a4.5a2.3a4.a6f2a3i8kj2i5e3a2fa8.2a4.3a3.5a.4a3.2a11ei2k3l6ji6a11.2a4.4a2.10a3.2a9fa4eil6j3ie3afa10.3a3.4a.11a2.3a4.a10jl6j4a11.a3.4a"
				  "2.16a2.4a2.2a6f2a2jl6j3ef2a9.a3.4a2.22a2.2a4fa5j2l4j4ea10.3a2.5a.22a.3a9fj9e2a10.3a2.32a3.2a5j8e3a6.a3.4a.32a3.2a6ej3e5a6.3a2.37a2.3a8e5a8.3a2.42a3j2a4e3a4efa3.4a.42a3j2e2ae4a3ejf2"
				  "a2.50a2j2e8jfea3.52aj9e2a.55aj4ej3e2ba.50a2.3ace2fa3eb3a.3a.46aga3fba3.3abc2fa3ga.45ag6d3a.adg5dga.47ag5d3a.ag6d2a.48a8.3a2d3a3.62a3.27" },
				{ 17, 67, 33, 34, 6,
				  ".30a7.58a2k7a3.53a2k10i2a.51ak12i3a.49ak12i5a.48ak12i6a.46ak12i8a.45ak12i8a.44ak12i8ea.44ai4k5i10e3a.43ai17e5a.42aji9j2i6e4ja.42ajk7l5ji7eja.42aji5l6j3i3e4j2a.40aj7l6j4e5j2ea.41aj6"
				  "l6j4eje4j2a.41aj7l4j4e7ja.42ae4j10e3fafe3a.39a9ej7e3a5ea2.34a10f2a2fj5e4a2fa8.a3.23a3.a2fa3f2a3fa5fe5fa3fa4fa4fa3.21a7fa16e3a15fa9.10a6f2a20e4a21fa3.2a2.5a2fa23eje8ja17fa9.3a2fa23j"
				  "10afa21f2a3.2a21.a3.2aj8efba4ga21.2a21.a2da2c2e2fa2e2fb2a4ga9.a13.a10.a4.a3.2adg4d3a.2ad3g2da2da4.a4.2a12.2a3.2a3.2a4.a3.3ag5d3a.adg5d2a.a3.2a3.2a4.a5.4a2.3a3.3a2.2a2.5a3d3a2.3ad5a"
				  "2.3a2.2a3.3a3.2a4.4a2.3a2.4a2.2a2.8a3.6a5.6a.3a2.3a3.3a3.9a2.4a.37a2.4a2.4a2.9a.44a.5a.8" },
				{ 17, 68, 32, 35, 7,
				  ".31a8.58a2k8a2.54a2k10i2a.52ak12i3a2.49ak12i5a.49ak12i6a.27a3.3a2.12ak12i8a.25a10.a4.6aik11i7ea.5a.4a3.2a4.4a3fa4f2a4fa3.4ai3k8i8e2a.3a7fa5fa3.2a15fa4.3ai5k3i10e4a.a2fa5fa5fa5.2a21"
				  "i17e7a21.2a21ei7k2jki6e3a22.5a4.a11f2a3i2k4l6ji6eafa20.5a3.2a4.a12e3il6j3ie4a2fa8.2a4.2a4.5a2.3a4.a15jl6j4a4fa10.2a4.3a3.5a.4a3.2a11f2a2jl6j4afa13.3a3.4a2.10a2.3a4.a6fa3j2l4j4eafa9"
				  ".a3.3a3.16a2.3a3.2a10j9e2a10.2a3.4a2.16a.5a2.2a4.a4fj8e3a10.3a2.4a2.22a.3a3.2a6ej3e5a6.2a3.3a2.28a.3a3.2a8e5a8.2a3.3a2.32a2.3a3e2a4e3a4ea4.3a2.37a2.3a2ej2e2ae4a2e2jea3.3a2.42a2j2e1"
				  "2je2a2.49aj3e9j2e3a.49aj4e6aej2e2a.48a2j7e3j4e3a.a.46agdj12e4daga.45ag3fj6e6fgdga.47ag3de11g2d2a.48a13d2a4.62a2.28" },
				{ 17, 17, 20, 8, 20,
				  ".6a2.15a2.15ama.14ama.14ama.14amha.11a2m3ha2.7a2m8a2.4am9hm2a.3am9h4a.am10h4a.am9h6a2m9h2f2hfa2m3hm4h3f2hfa2m2h3m2h3f5a2h10f5a2h9f5a.2ah2f2h3f6a.2a2f10a2.5a10.4" },
				{ 17, 17, 20, 9, 20,
				  ".9a2.15a2.14ama.14ama.14ama.13amha.11a2m4a2.7a2m4hm3a2.4am6hm4ha.2am7hm4h2a.am7h2m3h2a2m8h2m2h3a2m7h3m2h2fa2m7h3mh3fa2h2m3h9fa2h9fh3f2a.ah7f2h2f3a.ah5f8a.3a2f10a.6a10.3" },
				{ 18, 98, 41, 47, 41,
				  ".13a7.89a2l7a3.84a2l10j2a.82al12j3a2.79al13j4a.78al14j5a.77al13j7a.75al14j7a.75al13j8fa.74ajl12j8fa.73aj7l5j9f2a.72alj20f3a.71al3m3k2j11f6a.69a2jm6k3jl2j6f3mkf2a.69a2km6k3l3j6f2jmk"
				  "fa2.69akm7k3f10jk3a.71akm7k3fk6gafk4fa8.64ak2m4k4f2k4ga3k4bc8a.63ak9f2ga3ga3fk4c10a2.4a7.50ak8f3a7f3k2fc2d5c4a.2a2l6ja2.49ak5f4ga6f2gafkbcd5c5ba2l8j3a.35a2.12af8a6f3gab2c2d5c5bfjl8"
				  "j3a.33a2d2a3.9agf5gi2g2kfk3fgb2c2d6c5bj2l7j5a.3a7.17a5d4c3a2.8ak3g4i2g2k4fgcbc2d2n2ic5b2j2l7j5fa.ad5c2a2.6a6.2ad9c5a2.6ak12f4b3c3dn2ic5b2j2l6j6f2ad6c4a.3a2l5ja2d10c7a.6ak8f6gb2c4di"
				  "2gc5b2j2l5j6f2bcd6c5a3l7j2cd6n3dc7a.6ak8fgfa3b3c5g2c5b2fj3l2j7f3c2d6c5l10j3cd5n2idc7ba.5a4k4fa3.3abc12b3fj11f3bdcd2n2dc6l9j4c5di3c7b2a.9a5.7abc9b5fj11f3d2cdn3ic6l9j4c6dg2c6b3a.22a2"
				  "b13f2j8f4bdc3n2igc6l8j6b3c7b6a.25ab12f3j6f5c5i3gc4bcj11f4b15a.25aea4c2a3ba3f12c11b4j10f5a3ck2cb6a2.26aha3gmk2a3.3af10b4c7b4f3j8f2eha3bkmk2gab2a2.28ah6e3a.5a2f3m2kfa4b10a3f5j3f4ehe2"
				  "h5ega3.31ah6e2a.7a3m2ka.3a2b7a7f2kjf6eh8ea.34a2e7a.5a.4am2a.5a2bk2fa3fa.3am2k2f5a2h6e2a.36a7.6a2.2akmka.2a2.2agmk2a2eha.3amk2f4a2.2a4e2a2.50aha2h4ea.aha2h3e3bah2a3h3ega3.8a2.52ah7e"
				  "2a2h7e2a.ah7ea.66a2e6a.2a2e7a.a2e2h2e3a.68a6.5a7.4a7.26" },
				{ 18, 98, 42, 47, 42,
				  ".13a7.89a2l7a3.84a2l10j2a.82al12j3a.80al13j4a.78al14j5a.77al13j7a.75al14j7a.75al13j8fa.74ajl12j8fa.73aj7l5j9f2a.72alj20f3a.71al3m3k2j11f6a.69a2jm6k3jl2j6f3k2f2a.69a2m7k3l3j6f2jmkfa"
				  "2.69akm7k3f10jk3a.71akm7k3fk6gafk4a.72ak2m4k4f2k4ga3k4a.72ak9f2ga3ga3fk3a.73ak8f3a7fgfk2a.a8.65ak5f4ga6f2g2akbac8a2.35a4.9a6.10af8a6fkf2a.ac4dc7a.32a2l4a2.3a4d4c2a2.8akf5gi2g2kfk2f"
				  "2g2abc3d4c5a.5a5.11a.7a3l6j2a3d8c4a2.7ak3g4i2g2k4fgcb2c2d5c6a.2a2l5a2.6a3da4.a2l9j3cd9c6a2.5ak12f4b3c2d6c5b2a2l7j2a.4ad5c3al10j4cd6n2dc7a.6ak9f5b3c3d6c5b2j2l7j3a4d6c3jl10j4cd5n2idc"
				  "7a.6ak8f2ga3b2c4d2n2ic6b2jl7j5cd8c3jl9j6d5ni2c8ba.5a4k4fa3.3ac6dni2c5b2fjl7j5d9c3bj5l3j7c5i2gc7b2a.9a5.6ac6di2gc5b2j2l6j6d2cd2n2dc5j14fc6gc6b3a.21ac7g2c5b3j2l6j4fjd2cdn3ic5bj11f3b4"
				  "c5b7a.22ac12b3fj3l3j6f2c4n2igc4b2f4j5f5ab14a.23a2c9b5fj12f2c4i3c4b4af12a4b3c2b2a4.26ac5b7aj12f3c10b2aha2f3k2f6a.4a2k2mk2a.30ab10a2fj10f4b2c7b2a2heae2kmk2f3a2.7akm2a.32ab5a6f3j6f6ab"
				  "10a2h8e2fa.10am2a.33a4kmkfa2.a2f13a2bkcb6a3h7e2a.7a2.3amka.31a2.a2km2ka.a.2af2kjf4hefa.2amk2b6a.a2e6a.8aea3h3a.31aha.aek2a.2a2.aehk2f4he2ha2k3fgab2a2.4a6.9ah7ea.30ah2ah5a2ehah5e2fa"
				  "eh7e2a4.21ah6e2a.31ah6e3ah7e2a.ah7e2a.25a4e3a2.32a2e5a2.a2e6a.3a2e6a.30a3.36a5.5a6.6a6.41" },
				{ 18, 98, 42, 47, 42,
				  ".13a7.89a2l7a3.84a2l10j2a.82al12j3a2.79al13j4a.78al14j5a.77al13j7a.75al14j7a.75al13j8fa.74ajl12j8fa.73aj7l5j9f2a.72alj20f3a.71al3m3k2j11f6a.69a2jm6k3jl2j6f3mkf2a.69a2km6k3l3j6f2jmk"
				  "fa2.69akm7k3f10jk3a.71akm7k3fk6gafk4a.72ak2m4k4f2k4ga3k4a.72ak9f2ga3ga3fk3a.31a6.9a4.23ak8f3a7f3k2a.29a2d4c2a2.5a2l4a2.22ak5f4ga6f2g2a3.17a5.5a2d6c4a.2a2l6j2a.22af8a6f4a.4a8.6a2l5a"
				  "2.a2d8c5a2l8j3a2.20agf5gi2g2kfk3f2a.3ac8a.4al7j2ad10c5l10j5a.4a5.11ak3g4i2g2k4fa.3ac3d2c5a4l8j2cd10c5l9j7a.a2d3c2a2.9ak12f4a.2ac2d5c5j2l8j3cd5n3ic6l8j7fbad5c4a2.8ak8f6a.a2c2d7c4j2l"
				  "8j4cd2c2n2igc6jl6j8bd7c6a.7ak8fgfa3.abc3d6c4bj3l6j4fc5i3gc4bcj15d5nidc7a.6a4k4fa3.3abc4d6c4bj3l6j4fbc5g2c4b3j11f3bd4n3dc7a.10a5.6ac5d2n2ic5bfj3l3j6f2b2c8b4f2j8f3bd5n2ic8ba.20ac6dn2"
				  "ic5bfj11f3ab4cb8f3j5f5c6i3c7b2a.20ac6di2gc5b2j11f4ab12a3f9bc7g2c6b2a.21ac7g2c5b2afj9f3ehfbabkmka2b2a2.3a2f2k3f2ab5c5b7a.21ab3c9b4af2j7f3aehe4hkfa2ba.7a2m2k2a.ab15a.23ab3c7b4a3fjf10"
				  "eh8e2a.10am2a.3a4b3c2bab2a2.25a2b10hea2bkmk2f8a2h6e2a.11am2a.7a2km2ka3.26a2.ab2cb5ahe4h2kfgf6a.2a2e5a2.7a2.3amka.8am2ka.28a2.ae2k2a2b2aeh7e2af2a3.5a5.9aha3h3a.3a2.3am2a.29ahah4e3ab"
				  "2eh7e2a3.22ah7ea.2aha3h4a.28ah7e2a7e4a2.25a2h5e2a.2ah8ea.28a3e5a.7a4.29a8.3ah6e2a.31a5.53a4ea3.94a.10" },
				{ 18, 98, 40, 47, 40,
				  ".13a7.89a2l7a3.84a2l10j2a.82al12j3a2.79al13j4a.78al14j5a.77al13j7a.75al14j7a.75al13j8fa.74ajl12j8fa.73aj7l5j9f2a.72alj20f3a.71al3m3k2j11f6a.69a2jm6k3jl2j6f3mkf2a.69a2km6k3l3j6f2jmk"
				  "fa2.69akm7k3f10jk3a.71akm7k3fk6gak5a.15a7.50ak2m4k4f2k3fga2gk4a.13a2l6ja2.6a6.36ak9f2a4ga3fk3a.2a6.5al8j3a.3a2d4c2a.35ak8f3a7f3k2fa2c6a2.a2l9j4a.ad6c3a2.34ak5f4a7f2gafkbc10al10j4fb"
				  "acd6c5a.34af8a6k2fg2b3c2d3c5jl10j4fcdcd6c6a.3a6.24akf5gi2g2kfk3fgcb2c2d5c4bl9j5fd2cd6c6a.a2l5ja2.23ak3g4i2g2k4f2b2c2d6c4bj3l5j5f2d2cdn3ic7bajl6j3a.5a7.10ak13f3b3c2d6c4bj13f2dc3n2ig"
				  "c6bj2l7j4a5d4c3a2.9ak4mk4f5b2c4d2n2ic5bfj11f3c4i3gc4b2cl8j6d8c5a2.7ak4mk3fg2a3b2c5dn2ic5b2fj10f3c5g2c4b3jl8j6d8c7a.6a4k4fa3.3ac6di2gc5b2fj8f5bc9b3fl8j6bd5n2dc7a.10a5.6ac7igc5b3af3j"
				  "2f7ab2c6b5j15d5n2idc7ba.20ab3c10b2a3f12a2b11fj15cdcd2ni2c8ba.21ab3c8b3a2hef4k2f4a.2a2b8afj11f4c5i2gc7b2a.22ab12a3hefe2hk2f3a.5a3ckmka3f4j6f4bc6gc4b5a.21a2.abkmcb7a3h8e2a.8a2m2ka.2a"
				  "2f12b7c2b8a.21ahah4egab7a2h7ea.11am2a.4a3f2k2f2af2a5bc2b8a.22ah7e2ab4a2.2a3e5a.7a.3am2a.7akm2kf3a.a2bkm2k2b4a3.24ah5e3a5.7a5.7a2.3akma.3a2.3am2f2aha.3am2k2f2ba2.28a4ea3.24aha3h4a.2"
				  "aha3h3ea.aha3h3eg2a2.34a.28ah7ea.ah7e2a2h7e2a.65a2e7a.2ae2h3e3a.ah5e3a.67a7.4a8.3a8.11" },
				{ 18, 98, 41, 47, 41,
				  ".13a7.89a2l7a3.84a2l10j2a.82al12j3a2.79al13j4a.78al14j5a.77al13j7a.75al14j7a.75al13j8fa.74ajl12j8fa.73aj7l5j9f2a.72alj20f3a.71al3m3k2j11f6a.69a2jm6k3jl2j6f3mkf2a.69a2km6k3l3j6f2jmk"
				  "fa2.69akm7k3f10jk3a.71akm7k3fk6gafk4fa8.64ak2m4k4f2k4ga3k4bc8a.63ak9f2ga3ga3fk4c10a2.4a7.50ak8f3a7f3k2fc2d5c4a.2a2l6ja2.49ak5f4ga6f2gaf2bcd5c5ba2l8j3a.35a2.12af8a6f3gab2c2d5c5bfjl8"
				  "j3a.33a2d2a3.9af9afkfk3fgb2c2d6c5bj2l7j5a.3a7.17a5d4c3a2.7af10k5f2gcbc2d2n2ic5b2j2l7j5fa.ad5c2a2.6a6.2ad9c5a2.5akf9k3fkf2b3c3dn2ic5b2j2l6j6f2ad6c4a.3a2l5ja2d10c7a.3ak2f9k3f4b3c3di2"
				  "gc5b2j2l5j6f2bcd6c5a3l7j2cd6n3dc7a.3ak3f8k5fgb3c4g2c5b2fj3l2j7f3c2d6c5l10j3cd5n2idc7ba.2ak4f6k6fab3c10b3fj11f3bdcd2n2dc6l9j4c5di3c7b2a.3ak4f4k6f3ab3c7b5fj11f3d2cdn3ic6l9j4c6dg2c6b3"
				  "a.3ak13f3a.a2b13f2j8f4bdc3n2igc6l8j6b3c7b6a.5ak10f4a.4ab12f3j6f5c5i3gc4bcj11f4b15a.6afk2f9a.5aea4c2a3ba3f12c11b4j10f5a3ck2cb6a2.8a3f3gf2ga2.6aha3gmk2a3.3af10b4c7b4f3j8f2eha3bkmk2ga"
				  "b2a2.13a7.8ah6e3a.5a2f3m2kfa4b10a3f5j3f4ehe2h5ega3.31ah6e2a.7a3m2ka.3a2b7a7f2kjf6eh8ea.34a2e7a.5a.4am2a.5a2bk2fa3fa.3am2k2f5a2h6e2a.36a7.6a2.2akmka.2a2.2agmk2a2eha.3amk2f4a2.2a4e2a"
				  "2.50aha2h4ea.aha2h3e3bah2a3h3ega3.8a2.52ah7e2a2h7e2a.ah7ea.66a2e6a.2a2e7a.a2e2h2e3a.68a6.5a7.4a7.26" },
				{ 19, 36, 115, 18, 115,
				  ".16a4.31am3ka.30am3ka.29am3k2fa.26a4k3fa4.23ao3af4anl2a.21ao5a4n3l2a.19ao9n4l2ja.17ao10n4l3ja.15ao11n3l4j2a.14ao11n3l3j3a.13ano11n2l4j4a.12an2o9n3l3j5a.12an3o7n3l4j5a.12an12l4j6a.1"
				  "1a26.9ao4n8l7j7a.8ao4n8l7j7a.7ao5n8l7j7da.6ao5n8l7j7da.7a28.13am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amk3mdb4dik3ia.18amk3mdb4di"
				  "k3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3md"
				  "b4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18am"
				  "c3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia."
				  "18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18amc3mdb4dic3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amg3mdb4dig3ia.18amg3mdb4dig3ia.18amg3mdb4dig"
				  "3ia.18amg3mdb4dig3ia.18amg3mdb4dig3ia.18amg3mdb4dig3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb"
				  "4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18aml3mdb4dil3ia.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18am5db4di5a.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18amk"
				  "3mdb4dik3ia.18amk3mdb4dik3ia.18amk3mdb4dik3ia.18am5db4di5a.13a28.7ao4n8l9j7a.5ao5n8l9j7a.5ao5n8l9j8a.4ao5n8l9j8a.3ao6n8l9j8a.3ao6n8l9j9a.2ao6n8l9j9a.ao7n8l9j9a.ao7n8l9j9da.a34." },
				{ 19, 14, 10, 7, 5,
				  ".a12.am3k4f4da2m3k4f4da2m3k4f4da2m3k4f4da.am2k4f4a.2am2k4f4a.2am2k4f4a.2am2k4f4a.3a10.2" },
				{ 19, 40, 14, 20, 14,
				  ".a38.af3o5f5o5f5o5f5o5a2f2o5f5o5f5o5f5o5fa2fo5f5o5f5o5f5o5f2a2o5f5o5f5o5f5o5f3a2o4f5o5f5o5f5o5f4a.a38.4ao7h12e11b2a.5ao8h12e11b3a.4ao8h12e11b3a.4ao8h12e11b3a.3ao9h12e11b4a.2ao9h12e"
				  "11b4a.3a36.2" },
				{ 19, 40, 10, 20, 10,
				  ".a38.ao4f5o5f5o5f5o5f4a2o3f5o5f5o5f5o5f5a2o2f5o5f5o5f5o5f5oa2of5o5f5o5f5o5f5o2a2f5o5f5o5f5o5f5o3a.a38.2ao9h12e11b4a.2ao9h12e11b4a.3a36.2" },
				{ 20, 39, 38, 19, 38,
				  ".18a2.35a2ona2.32ao3nmka.17a15no2m2ka15.2al9i5am3k3ai9f5a.al9i6a6i10f5a.al9i22f5a.al9i22f5a.al9i22f5a.2a36.3am3k2ad22anm2k2a.3ak5ac9d4cb8ak5a.4a2ka2c9d6b9a2ka2.5adadc9d3nmd3b10aba."
				  "5ad3c8d3n2m2d3b11a.5ad3c7d3n3m3d3b10a.5ad3c6d3n4m4d3b9a.5ad3c5d3n5m5d3b8a.5ad3c4d3on2a5m3kd3b7a.5ad3c3d3o2na2n2ma2m2k2d2cb6a.5ad3c2d3o3n5a2m3k3dc2b5a.5ad3cd3o4n4a2m4k4c3b4a3.3ad3cd"
				  "3o4n4a2m4k4c3b3ao3a.2ad3c2d3o3n5m5k3dc2b4ag3a.2ad3c3d3o2n4a2m4k2d2cb6a3.3ad3c4d3on5m5kd3b7a.5ad3c5d3n5m5d3b8a.5ad3c6d3n4m4d3b9a.5ad3c7d3n3m3d3b10a.5ad3c6b2d3n2m2d3b11a.5adadc6b3d3n"
				  "md3b10aba.5a2na2c4b5d6b9a2na2.4ao3nmac2b7d4b9ao3nka.3ao3nmab10d2b10ao3mka.3anonmk2ab20an4mka.3am3k2ab22am3k2a.3ak5a24k5a.4a5.24a5.3" },
				{ 20, 46, 41, 23, 41,
				  ".9a2.24a2.17al2a.22an2a.15al4a.20an4a.14al5a.18an5a.13al7a.16an7a.11al9a.14an9a.10al10a.12an10a.7a4l11a.10an11a4.3ao2nmal11a.8an11al3ia.ano2nmkal10a10n10al4i2a2no2mk2al8a2o8l2a2n8a"
				  "l3i3a2m3k3al7ao11l3an7ai6a.ak4al7ao3ao8al3an7ai4a.3a5l6ao2a2oa2o4a2oa2l2an5a6.9a2l3ao2ao5ao2ao5alhan3a.17alao2ao7a2o6jah2ana.19a2o2ao3a3ja2oa3o2jah2a2.20ao3ao3a3ja2oa3o2jah3a.20ao3"
				  "ao3a3ja2oa3oj2ah3a.20ao3ao3a10j3ah3a.16a3.ao4aj4al3iaj4ah4a.a2.12ah3a3o4aj2al4i2aj2alh3a3h2a.10ah7a3o2a2l5i3a2lha3h6a.9ah10a4l4i4a4h10a.7ah14ai8ah7f7a.6ah14ai8ah2f12a.7ah14a2i4a2f1"
				  "4a.9ah12f3a4f15a.11ah6f26a.13af12a6f12a.15a4f5a3h6a3f5a4.19a23.21a2o2n4ao10ak5a3.17ao4n5ao8ak7h2a.15ao5n6a8mk7h3a.15ao4n8m7k7h2a.17ao3n8m7k7ha.19ao2n8m7k7a.20ao2n8m7k7a.21aon5a10k6"
				  "a.23a6.10a6.12" },
				{ 20, 38, 32, 18, 32,
				  ".a5.24a5.3ao3nma24o3nka.2ao3nmad22ao3nka.2anonmk2ad20ano2nmka.2am3k2ad22anm2k2a.2ak5ac9d4cb8ak5a.3a2ka2c9d6b9a2ka2.4adadc9d3nmd3b10aba.4ad3c8d3n2m2d3b11a.4ad3c7d3n3m3d3b10a.4ad3c6d"
				  "3n4m4d3b9a.4ad3c5d3n5m5d3b8a.4ad3c4d3on2a5m3kd3b7a.4ad3c3d3o2na2n2ma2m2k2d2cb6a.4ad3c2d3o3n5a2m3k3dc2b5a.4ad3cd3o4n4a2m4k4c3b4a3.2ad3cd3o4n4a2m4k4c3b3ao3a.ad3c2d3o3n5m5k3dc2b4ag3a."
				  "ad3c3d3o2n4a2m4k2d2cb6a3.2ad3c4d3on5m5kd3b7a.4ad3c5d3n5m5d3b8a.4ad3c6d3n4m4d3b9a.4ad3c7d3n3m3d3b10a.4ad3c6b2d3n2m2d3b11a.4adadc6b3d3nmd3b10aba.4a2na2c4b5d6b9a2na2.3ao3nmac2b7d4b9ao"
				  "3nka.2ao3nmab10d2b10ao3mka.2anonmk2ab20an4mka.2am3k2ab22am3k2a.2ak5a24k5a.3a5.24a5.3" },
				{ 20, 16, 16, 8, 16,
				  ".11a4.8a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2ea4.aj2g3ea4o4a2gea4o7ja.a2o7j2g3a2o4j3g2ea4.aj2g3ea4o4a2gea4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.8a4.11" },
				{ 20, 16, 26, 8, 26,
				  ".11a4.8a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.2a4.2a4.2a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.2a4.2a4.2a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age"
				  "3a4.2a4.2a4.2a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4.3age3a4.8a4.11" },
				{ 20, 16, 38, 8, 38,
				  ".10a5.7a4o5a.2a4o7j2a.ao7j2g3ea2o4j2g3e3a2.aj2g2e3a5.3ae3a4.9a3.9a2.10a4o2a.4a5o6a.a3o8j2ga2o6j3g2e3a2o2j2g3e3a4.ag2e3a5.5aea4.11a.9a4.8a4o4a.3a4o7ja.a2o7j2g3a2o4j3g2e3a2.aj2g3e3a4"
				  ".3age3a4.8a4.9a.11a4oa.5a5o5a.a4o7j3a2o7j2g3e2a2o3j2g3e3a3.ajg2e3a5.4ae2a4.10a2.9a3.9a4o3a.3a5o7a.a2o8j2g2a2o5j3g2e3a.aoj2g3e3a4.2ag2e3a4.7a5.10" },
				{ 21, 54, 36, 28, 36,
				  ".24a4.6a4.38a2o3na2.2a2i3fa2.35ao5n3a2m2i3f3a.33ao4a2n3am3ia2f4a.32ao3a4n2am3a4f3a.31a4oa4n2am3a4f3a.29a2l2g2a2o2n3am3i3f4a.28al5g2daon2a4mi3f2a2.28al6g3da4oma7.29al4k4g2dba.aoma.3"
				  "5al3k5jd2ba6.35al3k5jd2bag5a4.31aglk5j3dbal2g6da2.23a2.4ag3k3j3db2al3g7da2.20a8g3j6b3al3g7d3a2.18a8d4j4b4al4g7d3ba.18a8d5b5al5g7d4ba.19ao4a2b8al5g7d5b2a.17ao5ha3b4a2l6g7d5b2a.17aoa"
				  "2o2hal2a4l8g6d6b3a.5a.10aoa2o2hal13g7d6b3a.3a2ka.3a.5aoa2oh2al12g7d6b4a.2ak2ja.a2ka2.2agah4al11g7d8b5a2k2j2a2k3j2a.ag2ah2al9g9d8b6akj2a2.ak3j2a.2ag2a2g17d9b6akj2a.3akj4a.2ag20d8b8a"
				  "ja2.4aj5a42.7a2ja2o4n2ao2h2an3m11i2ao2h2ai2f4a.9a2o6nao4hean2m11iao4heaif4a.10ao6ao5hecanm11ao5hecaf4a.11ao5ao4h2ecanm11ao4h2ecaf4a.12a6h5aeca14h5aeca5.18aeh2ea2c2a.12aeh2ea2c2a.23"
				  "ae3c3a.14ae3c3a.25ac4a.16ac4a.27a4.18a4.15" },
				{ 21, 54, 36, 28, 36,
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
