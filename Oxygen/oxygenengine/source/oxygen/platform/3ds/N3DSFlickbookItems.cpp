/*
*	FLICKBOOK: things to show in a picture, painted by a script
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFlickbookItems.h"

#include <cctype>
#include <cstring>


namespace n3ds
{
	namespace flickbook
	{
		namespace
		{
			struct Item
			{
				const char* mWords;
				uint32_t mColors[15];
				const char* mRuns;		// A color, and how often from '0' on
			};

			const Item ITEMS[] =
			{
				{ "chili dog|corn dog|hot dog", { 0x000000, 0xff9090, 0xff2424, 0x6c0000, 0xffdb24, 0xb40000, 0xd86c24, 0xff9048, 0xb44800, 0xffb46c },
					".l.l.l.Aa3.Ka4b2c1a1.Ga3b7c1a1.Ba4b:c1d1a1.>a3b9e2b2c1f1d1a1.;a3b8e2b2e3c2f1d1a1.7a4b7e2b2e3c2e3f1d2a1.5a2b7e2b2e3c2e3f2e2d2g1a1.4a1b1c1b3e2b2e3c2e3f2"
					"e2f1d4a1g1a1.3a1b3c1b2e2b2c1e2c1f2e2f1d6a2g2a1.2a1b3e2d1b1e3c2e3f2d5a4h1g2i1a1.2a1b3e3c2e3f2e2d4a3j1h3g3i1a1.2a1c4e3f2e2d5a3h6g3i2a1.2a1c2f2d1e2d5a4h3"
					"g1h4g4i2a1.2a1j1f2d6a3h8g6i4a1.2a1j2d3a4g1i1h5g9i5a1.2a1j4a1h2g2i2h2g8i8a1.3a1h2j1h3g3i2g7i9a2.4a1h5g3i3g4i9a3.6a1h4g4i=a3.9a1g6i<a3.<a1g5i9a4.@a1i:a3"
					".Ea2i5a3.Ja5.l.l.X" },
				{ "garlic", { 0x000000, 0xffffff, 0xb4b4d8, 0x6c6cb4, 0x926d92, 0xb6926d },
					".l.ja5.La1b3c1d1a1.Ka1b3c1d1a1.Ja1b4c1d2a1.Ha1b4c2d2a1.Ga1b5c2d2a1.Ga1b5c2d2a1.Fa1b6c3d2a1.Ca2b5e2c3d2a2.Aa1b1e2b2e2b1c1e2c1d1e2c1a1.\?a1e2b2e2b4c2e2b"
					"2e2a1.=a1e1b5e1b5c1e1b4c1e1a1.;a1e1b5e1b6c2e1b3c2e1a1.9a1e1b5e1b7c2d1e1b2c2d1e1a1.8a1e1b5e1b7c2d1e1b2c3e1a1.7a1b1e1b5e1b6c3d1e1b2c3e1d1a1.6a1e1b6e1b6c"
					"3d1e1b1c3d2e1a1.6a1e1b6e1b6c3d1e1b1c3d2e1a1.6a1e1b6e1b5c3d2e1c4d2e1a1.6a1e1b6e1b5c3d2e1c3d3e1a1.6a1e1c1b3c2e1c1b2c5d2e1c3d3e1a1.7a1c6e1c7d3e1c2d4a1.8a"
					"1e1c5e1c6d4e1c1d4e1a1.9a1c5e1c6d4e1d5a1.:a1d1c2d2e1d1c3d6e1d5a1.;a1d5e1d8e1d5a1.=a1d5f8d5a1.\?a2d2e1f8e1d2a2.Ba6f2a6.Ja2.b" },
				{ "ice cream", { 0x000000, 0xdb0024, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0xffb4ff, 0xffd8b4, 0xffb490, 0xd8906c, 0xff6cb4, 0xd84890, 0xb4246c, 0x924900, 0xff9048 },
					".ba2.Ma3b2a3.Ia1c2b4d1e1a1.Ga1c3b4d1e2a1.Fa1c4b2d2e2a1.Ea1c7d2e2f1a1.Ca2d1c5d2e3f1a2.@a2g1a1d7e3f2a1h1a2.=a1g3a1d6e3f3a1h1i2a1.<a1g4a1e1d1e5f3a1h2i2a1"
					".;a1g5a1e5f5a1h2i2j1a1.:a1k1g5a1f8a1h2i3j1a1.:a1k7a3f2a3h2i3j2a1.:a1k6l3a3h4i3j3a1.;a1l7m2a1i7j3a1.<a1l5m4a1i5j5a1.=a2m6a4j6a2.@a6n1o2n1a6.Da1c1n2o1n2"
					"d1n2d1a1.Fa1c1n2o1n2d1n2d1a1.Fa1c1o1n1o1n2d1n1d2a1.Ga1o1n1o1n2d1n1d1a1.Ha1o1n6d1a1.Ia1n1o1n2d1n1a1.Ja1n6a1.Ka1o3d1a1.La1o3d1a1.La1o3d1a1.Ma1o2a1.Na1o2"
					"a1.Oa2.l.H" },
				{ "soup|noodles|stew|cereal|pudding|leftovers", { 0x000000, 0xffffff, 0x6cffff, 0xffb448, 0x49b624, 0xff6c00, 0x24b4ff, 0x002490, 0x006cd8 },
					".l.fa2.4a2.4a2.Ca1b2a1.2a1b2a1.2a1b2a1.Ba1b1a1.3a1b1a1.3a1b1a1.Ba1b2a1.2a1b2a1.2a1b2a1.Ba1b2a1.2a1b2a1.2a1b2a1.Ca1b2a1.2a1b2a1.2a1b2a1.Ca1b2a1.2a1b2a1"
					".2a1b2a1.Ba1b2a1.2a1b2a1.2a1b2a1.Aa1b2a1.2a1b2a1.2a1b2a1.Aa1b2a1.2a1b2a1.2a1b2a1.Ca2.1a6.3a2.@a7c6a7.;a3c1aBc1a3.7a1c2a2dBa2c2a1.5a1c2a1d6e2d5e2d5f2a1"
					"c2a1.4a1c2a1d6e2d5e2d2f5a1c2a1.4a2c2a2d9f9a2c2a2.4a1g1a3c1aBc1a3h1a1.5a1g3a7c6a7h3a1.6a1i1g9a6i3h7a1.6a1i2g6i:h8a1.7a1i\?h9a1.9a1i=h9a1.:a1h1i9h<a1.;a"
					"1h3i2h\?a1.=a2h2a<h2a2.@a2i<a2.Ba1i>a1.Ca>.l.B" },
				{ "grapes", { 0x000000, 0xffb448, 0x904800, 0x24d848, 0xd86c24, 0x482400, 0x906cff, 0x6c24b4, 0x240049, 0x48006c, 0x240048 },
					".l.Ia3.6a1.Ga1b2c1a1.2a3d1a1.Fa1b1e1f1a3d5a1.Ea1b1e1a1d8a1.Aa4b2a1d:a1.:a4.1a1g2h1a1b1e1f1a1d8a1.:a1g2h2a1g4a1b1e1f1a2d5a3.9a1g4i1g5i1a3g2a1d2a2g1h1j1"
					"a1.7a1g5i1g4h1i1g4h1i1a2g3h1j1k1a1.6a1g4h1i1h5i4h2i1g4h2j1k1a1.6a1h5i4j1i1g2h2i1j1i4h2j2k1a1.6a1j1h2j1i1g2h2i1g4h1j1i1g2h2i1j2k2a1.7a1j2i1g4i1g5h1i1g4"
					"h1j1i1k2a1.9a1i1g5i1g4h1i1g5h1j1k1i1a1.;a1g4h1i1h5i1g4h2j1k1a1.<a1h5i4j2i4h2j2k1a1.<a1j1h2j1i1g2h2i2g2h2i1j2k2a1.=a1j2i1g4h1i1g4h1j1i1k2a1.\?a1i1g5i1g"
					"5h1j1k1i1a1.Aa1g4h1i1g4h2j1k1a1.Ba1h5i4h2j2k1a1.Ba1j1h2j1i1g2h2i1j2k2a1.Ca1j2i1g4h1j1i1k2a1.Ea1i1g5h1j1k1i1a1.Ga1g4h2j1k1a1.Ha1h5j2k1a1.Ha1j1h2j3k2a1."
					"Ia1j3k3a1.Ka1k4a1.Ma4.l.G" },
				{ "pancake|waffle", { 0x000000, 0xffff6c, 0xffb46c, 0xff9048, 0xd86c24, 0xd84800, 0xffffff, 0xb4b4d8 },
					".l.l.l.l.aa2.Ma3b2a1.Ha4b6a4.Aa3c2a1b8a1d2a3.=a1c6a1b6a1c2d3e1a1.;a1c8a1b2a3c2d4e2a1.9a1c3f7a2f9e3a1.8a1c3fBe3a1.9a1d2c1f4d1f;e3a1.:a2e1d1f3d3f5e2f3e2"
					"a2.9a1c2a2f2e4f5e2f3a2e2a1.8a1c5a5f4a4f2e4a1.9a1d2c4d4f3d2e2f1e4a1.:a2e1d8f2e9a2.9a1c2a3e6f2e6a3e2a1.7a2c5a>e5a2.5a1g2a1d2c4d9e7a1h2a1.4a1g3a1e1d8e;a1"
					"h3a1.4a1g4a3e>a3h4a1.4a1g7a>h7a1.5a2g>h:a2.8a3hBa3.=a6h6a6.Fa6.l.F" },
				{ "fried egg|green egg", { 0x000000, 0xffffff, 0xb4b4d8, 0x6c6cb4, 0xdb9200, 0xffff6c, 0xffd800, 0xff9000, 0xb46c00 },
					".l.l.l.l.5a6.Ka1b5c1a1.Ia1b6c2a5.2a6.;a1b7c3b2c2a2b5c1a2.8a1b7c3d1e4b7c3a1.7a1b7c2e2f3g1e2b5c3d1a1.6a1c1b4c3e1f5g2h1e1b4c3d1a1.6a1c7e1f6g2h2e1b3c3d2a1"
					".4a1b2c5d1e1f6g2h2e1b2c4d2a1.4a1b3d4e1g1f5g2h2i2e1c4d3a1.4a1b4d3e1g7h3i2e1c3d4a1.4a1b8e1g5h3i2e1c2d5a1.5a1b8e1h6i4e1d7a1.5a1c2b6c1e1h3i5e1d7a1.6a1c:e2"
					"i4e2d6a2.7a1c<e4d8a1.9a1c<d:a1.;a1d1c6d=a1.=a1dBa1.\?a2d>a2.Ba3d8a3.Ga8.l.l.l.5" },
				{ "spaghetti|meatball", { 0x000000, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0x6c0000, 0xb40000, 0xb66d00, 0xffff6c, 0xff9000, 0xb46c00, 0xffd800, 0xffffff, 0xb4d8ff, 0xb4b4d8 },
					".l.l.l.9a2.Ia2.3a2b1c1a2.Ea2b1c1a3b4c1d1a1.Ca1b4c1d1a1b4c1d1a1.Ca1b4c1a1c1b3c2d1e1a1.Ba1b3c1d1a1c5d1e2a1.Ba1c3d2e1a1c2d2e2a2.Aa2d4e2a1e1d1e4a1f1a1.\?a"
					"2g1a1e4a1g1a2e2a2f2a2.=a1h1i1a1g1a4g4a2f3a1j2a1.;a1h1i2h1a1g6f6a1h2j1k1a1.9a1i1h1i1h1i2a2f8a2h3j1k2a1.8a1i1h1i1h1i3h1a8l2j2h1j1k2a1.8a1l1h3i1h4i3h2l3j"
					"3h2k2a1.8a1l1h2l1h2i1h1i1l4h1l1j5h2k2a1.8a1l1h4l2h1l1h2l2h2j4k1h2k2a1.8a1j1l1h3l2h3l1j3h1j3k1h3k2a1.9a1j2h3l1j1h2j3h2j1k2h4k1a1.8a2h2j2h3j2h2j1h3k2h4k"
					"1m2a2.5a1m5k1j6k;n1m2o2a1.4a1m7k>n3m1o3a1.4a1m6n4k8n4m1o5a1.4a1m;n6m3o8a1.5a2m>o:a2.8a3oBa3.=a6o6a6.Fa6.l.F" },
				{ "sandwich|peanut butter|picnic", { 0x000000, 0xb69249, 0xffffd8, 0xd86c24, 0x24d848, 0xff2424 },
					".l.l.l.6a2.Oa1b2a1.La2c1b2c1a1.Ja1c3b2c2a2.Ga1c4b2c4a1.Da2c5b2c5a2.Aa1c7b2c7a1.>a2c8b2c8a1.<a1c:b2c9a2.9a1cHa1.7a1cJa1.5a1d1a2cFa2d1a1.4a1d3a2cBa2d3a1"
					".4a1d5a2c>a2d5a1.5a1d6a2c:a2d6a1.6a3d6a2c6a2d6a3.6a1e1f1a2d6a2c2a2d6a2f1e1a1.5a1e3f2a2d6a2d6a2f2e3a1.5a1e3f3a2d:a2f3e3a1.6a1e6f2a2d6a2f2e6a1.6a2e8f1a2"
					"d2a2f1e8a2.6a1d1a2e9a2e9a2d1a1.7a7e<a7.;a3d1a4e4a4d1a3.Aa3d2a4d2a3.Ga3d2a3.Ma2.l.H" },
				{ "toast|bread", { 0x000000, 0xffb46c, 0xff9048, 0xd86c24, 0xffffd8, 0xffd8b4, 0xffb490, 0xb44800, 0xd8906c, 0xb69224, 0xffff6c },
					".l.ca6.4a6.@a2b4c2a4b4c2a2.=a1b6c3d1b6c3d1a1.;a1b8c2b8c3d1a1.9a1b5e4f2b2e4f2c3d2a1.8a1b4e5f2g1e5f2g1c1d3a1.7a1b4e6f2e6f2g2d2h2a1.6a1c1b2e7f1e7f2g2i1d1"
					"h2a1.6a1c3f1e5f3e5f2g3i1h3a1.6a1c3f7g1f2j5g3i2c1h2a1.7a1c2f6j4k5j1f2i2c1h1a1.8a1d1c2f4j1k9j1f2i1c2h1a1.9a1c2f4j1k9j1f2c3a1.:a1c2f4j1k9j1f2c3a1.:a1c2f4"
					"j1k:j1f1c3a1.:a1c2f5j1k9j1f1c3a1.:a1c2f5j1k9j1f1c3a1.:a1c2f5j1k7j2f2c3a1.:a1c2f5j1k2j5f4c3a1.:a1c2f6j2f9c3a1.:a1c2fAc3a1.:a1c2fAc3a1.:a1c2fAc3a1.:a1c2"
					"fAc3a1.:a1cFa1.:a1cFa1.:a1cFa1.;aF.l.`" },
				{ "cake", { 0x000000, 0xffff6c, 0xffd800, 0xb46c00, 0xff9000, 0xffffff, 0x90b4ff, 0xffb4ff, 0xff6db6, 0xffd8b4, 0xffffd8, 0xffb490, 0xd8906c, 0xdb2449, 0xb4b4d8 },
					".l.Ba2.4a2.4a2.Ca1b1c1a1.2a1b1c1a1.2a1b1c1a1.Ba1b1c1a1.2a1b1c1a1.2a1b1c1a1.Aa1c1b1c1d1a2c1b1c1d1a2c1b1c1d1a1.@a1e1c1e1d1a2e1c1e1d1a2e1c1e1d1a1.Aa1d2a1"
					".2a1d2a1.2a1d2a1.Ba1d2a1.2a1d2a1.2a1d2a1.Ba1f1g1a1.2a1f1g1a1.2a1f1g1a1.Ba1f1g1a1.2a1f1g1a1.2a1f1g1a1.Ba1f1g1a1.2a1f1g1a1.2a1f1g1a1.Ba1f1g1a4f1g1a4f1g1"
					"a1.@a3f1g1a1h2a1f1g1a1h2a1f1g1a3.=a1h2a1f1g1a1h2a1f1g1a1h2a1f1g1a1h2a1.;a1h4a2h4a2h4a2h4a1.:a1iFa1.:a1iFa1.:a1i4h1i4h1i3h2i3a2i2a1.:a1j1i2k1a2i2a2i3a2"
					"i3l1m1i2a1.:a1j1i2k3i2k2j1i1j3l1i1l2m2i1a1.:a1j1k9j5l4m3a1.:a1j1nDm1a1.8a3j1nDm1a3.5a1f2a1j1k9j5l4m3a1o2a1.4a1f2a1j1k9j5l4m3a1o2a1.4a1f3aFo3a1.4a1f;o6"
					"f3o8a1.5a2f>o:a2.8a3oBa3.=a6o6a6.Fa6.l.F" },
				{ "candy|bubble gum|jelly bean|gummy|mint", { 0x000000, 0xff6cb4, 0xffb4ff, 0xffffff, 0xd84890, 0xb4246c },
					".l.l.l.l.>a2.Ma3b2a3.\?a1.8a2c5b3a2.8a1.3a1b1a1.6a1c8b2d1e1a1.6a1e1a1.2a1b2a1.4a1c1d3c5b2d2e1a1.4a1e2a1.2a1b3a1.3a1d6c3b2d3a1.3a1e3a1.2a1b4a1.1a1c1d7c"
					"2b2d3f1a1.1a1e4a1.2a1b5a2d8c1b3d4a2e5a1.2a1b6a1d3c4d1c1b2d5a1e6a1.2a1b5a1b1d1c7b2d5f2a1e5a1.3a1b4a1b4c3d8f3a1e4a1.4a1b5a1b5d2b2e1d2e1f3a1e5a1.4a1b4a2b"
					"5d2b1e4f4a1e5a1.4a1b3a1.1a1e1b4d3e3f5a2e4a1.4a1b2a1.3a1e4d3e2f5a1.2a1e3a1.4a1b1a1.4a1f1e3d4f6a1.3a1e2a1.5a1.6a1f3d7f2a1.5a1e1a1.=a2f2d5f1a2.7a1.@a3f2a"
					"3.Ma2.l.l.l.l.>" },
				{ "coconut", { 0x000000, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0x492400, 0x240000 },
					".l.l.Ma8.Ha2b4c4a2.Da2b8c4a2.Aa1b:c5d1a1.\?a1b;c5d2a1.=a1b<c5d3a1.;a1b=c6d2e1a1.:a1b1f1b;g2c3d4a1.9a1b2f1b4g2b4g4c2d4e1a1.8a1b2f1b3g4b2f1g4c2d4e1a1.7a"
					"1c1b2f1b3g4b2f1b1g2c1f1d5e2a1.6a1c1b7g2b3f1c4f1d4f1e2a1.6a1c1b;g2c4f1d4f1e2a1.6a1c2b9g4c2d1f1d3e1f1e2a1.6a1c4b1f1b5g4c2d5e1f1e2a1.6a1c5f1c4f1c1g2c2d5e"
					"5a1.6a1c6f1c3f1c3d1f1d4e6a1.6a1d1c5f1c4f1c1d2f1d4f1e5a1.7a1d1c9f1d4f1d2e1f1e4a1.8a1d2c5d8f1e4f1e3a1.9a1d>e5f1e2a1.:a1d=e9a1.;a1d9e;a1.=a1e2d3e=a1.\?a1"
					"e@a1.Aa2e<a2.Da2e8a2.Ha8.l.E" },
				{ "hot chocolate|coffee|cocoa|espresso|tea|teacup", { 0x000000, 0xffffff, 0xff9090, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0xff2424, 0x6c0000, 0xb40000 },
					".\\a2.4a2.Ia1b2a1.2a1b2a1.Ia1b1a1.3a1b1a1.Ja1b1a1.3a1b1a1.Ha1b1a1.3a1b1a1.Ia8.Fa4c8a4.Aa1c3d6b2e1f1c3a1.\?a1c2d4b2d2b2e1f2g1c2a1.>a1c2e4b2e1f1b2f1g3c2"
					"a1.>a2c3g:c3a2.>a1h1a4c8a4i1a4.;a1h1c4a8j3i2a1c1h2a2.9a1h1c7h4j4i2a1c2h2j1a1.8a1h1c7h4j4i2a1c2h2j2a1.7a1h1c7h4j4i2a3h2j2a1.7a1h1c7h4j4i2a1.2a1h1j2i1a1"
					".6a1h1c7h4j3i3a1.3a1j2i1a1.6a1h1c7h4j3i3a1.3a1j1i2a1.6a1h2c6h4j3i3a1.2a1j1i3a1.6a1h2c6h4j3i3a3j1i3a1.7a1h2c6h4j3i3a1j2i4a1.8a1h1c6h4j3i2a1i6a1.9a1h1c6"
					"h4j3i2a1i4a2.:a1h1c6h4j3i2a5.<a1h1c6h4j3i2a1.@a1h1c6h4j3i2a1.@a1h1c6h4j3i2a1.Aa@.l.l.L" },
				{ "popcorn", { 0x000000, 0xffffdb, 0xffff6c, 0xffd800, 0xb66d00, 0xff9000, 0xff2424, 0xffffff, 0xb4b4d8 },
					".aa4.Ha4.1a1b2c2a5.Ba1b2c2a1b3c1d1e1b2c2a1.@a1b3c1e1c1b3c1e1b3c1d1f1a1.>a1c1b3c1e1d1c3e1c1b3c1d1f2a1.=a1d1c3d1f1e1d3e1d1c3d1f3a1.=a2d3f3e1f3e1d3f3a2.<"
					"a1b2e1f4e7f4e1c2a1.:a1b3e5d1e1d1c3d1e4b1c1d1f1a1.8a1c1b3c1e1d3f2e1d3f1e1c1b3c1d1f2a1.7a1d1c3d1f1e1f4a2f3e1d1c3d1f3a1.8a1d3f3a;d3f3a1.:a1f4e1g2h2g4i2g1"
					"e1f4e1a1.:a1e4g3h2g3i3g2e4i1a1.:a1h4g3h2g3i3g3i4a1.;a1h3g3h2g3i3g3i3a1.<a1h3g3h2g3i3g3i3a1.<a1h3g3h2g3i3g3i3a1.<a1h3g2h3g3i3g3i3a1.<a1h3g2h3g3i3g3i3a1"
					".<a1h3g2h3g3i3g3i3a1.=a1h2g2h3g3i3g2i3a1.>a1h2g2h3g3i3g2i3a1.>a1h2g2h3g3i3g2i3a1.>a1h2g2h3g3i3g2i3a1.>a1h2g2h3g3i3g2i3a1.>a1h2g2h3g3i3g2i3a1.\?a1h1g2h"
					"3g2i4g2i2a1.@a1h1g2h3g2i3g2i3a1.@a1h1g2h3g2i3g2i3a1.Aa@.l.A" },
				{ "pizza", { 0x000000, 0xff9048, 0xffff6c, 0x920000, 0xff9090, 0xff2424, 0xb40000, 0x6c0000, 0x246d00 },
					".l.ja2.Ma3b2a3.Ha2b8a2.Ca3b<a3.>a2bBa2.9a3bFa3.5a1b;a6b;a1.3a1b9a3c6d2a1b9a1.2a1b7a2d2c6d1e1f1d1a2b7a1.3a1b3a3c1d1e1f1d1c4d1e3f1d1c1a3b3a1.5a3c3d1e3f1"
					"d1c2d1e3f1g1h1d1c3a3.8a1c2d1e3f1g1h1d1c1d1f3g2h1d1c3a1.:a1c2d1f3g2h1d1c2d1g3h1d1c3a1.<a1c2d1g3h1d1i2c2d1h2d1c4a1.=a1c2d1h2d1c6d2c4a1.>a1c3d2c3d2i2c6a1"
					".\?a1c6d1e1f1d1c6a1.Aa1c4d1e3f1d1c4a1.Ba1c3d1e3f1g1h1d1c3a1.Ca1c2d1f3g2h1d1c2a1.Ea1c2d1g3h1d1c2a1.Fa1c3d1h2d1c3a1.Ga1c3d2c3a1.Ha1c7a1.Ja1c6a1.Ka1c4a1."
					"La1c4a1.Ma1c2a1.Oa2.l.H" },
				{ "carrot", { 0x000000, 0x009024, 0x24d848, 0x6cff6c, 0xff6c00, 0xffb448, 0xd84800, 0xb42400, 0xb64900 },
					".ea1.4a1.4a1.Fa1b1a4c1a2.1a1d1a1.Ea1b4a1c3a1d3a1.Ea1b2a1c3a1d4a1.Ea1b2e2c2a1d3a1.Ea1f5e2g1d2a1.Ea1f6e2g2a1.Fa1f6e2g2a1.Ea1f7e2g2h1a1.Ca1f1e1f5e2g3h1a1"
					".Ca1f1e7g3h2a1.Ba1f2e6g3h3a1.Aa1f4g1i1g5h3a1.Ba1f4g2i1g2h5a1.Aa1f5e1h2i1h5a1.Aa1f5e2g3h3a2.Ba1f3i1f1e1g3h3a1.Ca1f4i2g2h4a1.Da1f4e1i2h3a2.Da1f4e1g2i1h2"
					"a1.Ea1f4e1g2h2a2.Fa1f2i1e1g2h2a1.Ga1f3e1i1g1h2a1.Ga1f3e1g1h1i1a2.Ha1f2e1g1h2a1.Ia1f2e1g1h2a1.Ia1f2e1g1h1a2.Ja1f1e1g1h1a1.Ka1f1e1h1a2.Ma3.l.l.9" },
				{ "motor oil|oil", { 0x000000, 0xff2424, 0x9090b4, 0xd8d8ff, 0x48486c, 0x242448, 0x9090d8 },
					".l.l.Ja9.7a1.@a1b9a1.5a1c1a1.\?a1b9a1.4a1c3a2.=a1b9a1.3a1c6a1.<a1b3a3b3a1.3a1c7a1.;a1b3a1.1a1b3a1.2a1c7a1.9a4b3a3b3a3c8a1.8a1d3c1a3c3a3e2a1c7a1.9a1d3c"
					"9e4a1c6a1.9a1d3c9e5a1c4a1.:a1d3c9e6a1c3a1.:a1d3c6f2c1e7a1c1a1.;a1d3c5f4e8a2.;a1d3c4a1f4a1e7f2a1.:a1d3c3a1f6a1e6f2a1.:a1d3c2a1f8a1e5f2a1.:a1d3c2a1g5e2f"
					"1a1e5f2a1.:a1d3c1a1g6e1f2a2e4f2a1.:a1d3c1a1e1g4e2f2a2e4f2a1.:a1d3c1a1e6f2a3e4f2a1.:a1d3c1a1e5f3a3e4f2a1.:a1d3c2a1f1e1f4a3e5f2a1.:a1d3c2a1f4a5e5f2a1.:a"
					"1d3c3a8e6f2a1.:a1d3c4a6e7f2a1.:a1d3c6a2c1e8f2a1.:a1d3c9e8f2a1.;aF.l.>" },
				{ "taco", { 0x000000, 0x6cff6c, 0x24d848, 0xff9090, 0xff2424, 0xb40000, 0x6c0000, 0x009024, 0x004800, 0xffff6c, 0xffd800, 0xff9000, 0xdb6d00, 0xb46c00 },
					".l.Fa4.2a4.Ga1b2c2a2d2e2a1.Ea1b4c1a1d4e1f1a1.Aa3b5a1d5e1f1g1a1.\?a1d2a1b4c1a1d4e2f1a4.<a1d3a1c5a1e5f1a1b2c2a1.:a1d4a1h1c2h2a1f1e2f2a1b4c1h1a1.9a1d4e1a"
					"7f3a1b5c1h1i1a1.8a1e3a3j3k3a4b4c2h1i1a1.7a2f1e1a1j7k5a1c5a4.6a1b2a2j9k5a2c1h1a1d2e2a1.4a1b2a1j;k5l2a2d4e1a1.3a1b2a1j<k5l3a1d4e1a1.3a1b2a1j<k6l2a1d3e2a"
					"1.3a1c1a1j=k5l4a1e3f1a1.3a2k1j6m2j5k5l4n1a1f3a1.4a1j7m2j5k5l4n1a1f1g2a1.4a1j>k5l4n1a1g3a1.3a1k1j>m2k2l5n2a3.4a1k1j=k1m2k2l4n3a1n1a1.4a1k1j<k5l5n3a1n1a"
					"1.4a1k2j9m2k4l5n4a1n1a1.4a1k4j7m2k4l5n4a2.5a1k@l5n5a2.5a1k\?l6n5a1.6a1l1k<l7n6a1.7a1k;l7n6a1.9aH.l.l.F" },
				{ "cheese", { 0x000000, 0xffff6c, 0xffb448, 0xff6c00, 0xb42400, 0xd84800, 0xffd800 },
					".l.l.l.]a1.Oa2b1a1.La2b4a1.Ia2b7a1.Ea3b2a6b2a1.Ba2b4a1c3d2e1a1b2a1.\?a2b6a1d2f2e2a1b3a1.<a2b9a6b5a1.9a2bGa1.7aL.5a1gCa4g5a1.4a1gBa1c2d1f1a1g4a1.4a1g6a"
					"4g8a1c2d1e1a1g4a1.4a1g5a1c2d1f1a1g7a1f2e2a1g4a1.4a1g4a1c4d1e1a1g4a7g5a1.4a1g4a1c3d1f1e1a1g3a1c4d1f1a1g5a1.4a1g4a1d3f2e1a1g2a1c5d1f1e1a1g4a1.4a1g4a1f4e"
					"2a1g2a1c4d2f1e1a1g4a1.4a1g5a1e4a1g3a1d5f1e2a1g4a1.4a1g6a4g4a1f1d1f3e3a1g4a1.4a1g\?a1e1f1e4a1g5a1.4a1g@a6g6a1.4a1gLa1.5aL.l.l.C" },
				{ "pickle|cucumber", { 0x000000, 0xb4ff6c, 0x90d800, 0x48b400, 0x244900, 0x246c00 },
					".l.l.3a6.Ja2b4c2a2.Ga1b6c3d1a1.Ea1b5e2c3d1a1.Da1b6e2c3d1f1a1.Ba1b9c2d2f1a1.Aa1b9c2d3f1a1.@a1b4e2b2c4d2f2a1.\?a1b5e2c4e2d2f2a1.>a1b6d1c3d2e2d1f3a1.=a1b"
					"8d6f4a1.=a1b9f1d3f6a1.<a1b4e2b3c3f7a1.<a1b5e2b2c2e2d2f4a1.<a1b9c3e2d1f4a1.<a1b5c2b2c3d3f4a1.<a1b6c3d1c2d3f4a1.=a1b4e2c3d1c1d3f4a1.=a1b5e2c3e2d2f4a1.>a"
					"1b7c2d1e2d1f4a1.\?a1b6c2d3f5a1.@a1c2b2c4d2f5a1.Aa1c6d4f4a1.Ba1d1c3d5f4a1.Da1d6f5a1.Ea1f1d3f6a1.Ga2f6a2.Ja6.l.l.3" },
				{ "pie|pie.|pie!|pies", { 0x000000, 0xffffff, 0xffb46c, 0xff9048, 0xd86c24, 0x49006d, 0xb44800, 0x9090b4 },
					".l.ea2.6a2.Ga1b2a1.4a1b2a1.Ga1b2a1.4a1b2a1.Ga1b1a1.5a1b1a1.Ga1b1a1.5a1b1a1.Fa1b2a1.4a1b2a1.Ea1b2a1.4a1b2a1.Ga2.6a2.Ia:.Ea3c6d4a3.@a2c:d5e1a2.<a2c3f2c4"
					"f2c2d2f2d1e2a2.9a1c5f2c4f2c2d2f2d1e3g1a1.7a1c7f2c4f1c2d2f2d1e4g1a1.6a1c7f2c4f1c1d3f2e5g1a1.5a1d1c8f2c3f2d3f2e4g3a1.4a:f2a3f2a3f2a8.4a1d1c>d5e5g3a1.4a1"
					"d@e7g5a1.5a2e\?g9a2.7a5g@a5.9a1h3a@h3a1.:a1hFa1.;a1hDa1.<a1hDa1.<a1hDa1.=a1hBa1.\?aB.l.b" },
				{ "sushi|rice ball|dumpling", { 0x000000, 0xffffff, 0xb4b4d8, 0xff6d6d, 0x242448, 0x6c6cb4 },
					".l.l.Pa2.Oa1b2a1.Na1b2a1.Ma1b4a1.Ka1b6a1.Ja1b5c1a1.Ia1b6c2a1.Ha1b3d2c3a1.Ga1b3d4c3a1.Fa1b3d4c3a1.Ea1b5d2c5a1.Da1b5c7a1.Ca1b5c9a1.Aa1b5c;a1.@a1b2a<c2a1"
					".\?a1b2a1e<a1c2a1.>a1b2a1e<a1c2a1.=a1b3a1e<a1c3a1.<a1b3a1e<a1c3a1.:a2b4a1e<a1c3f1a2.7a1b3c1b2a1e<a1c2b3c1a1.5a1b4c3a1e<a1c1b4c2a1.4a1b4c1f1c1a1e<a1c1b"
					"4c1f1a1.4a1b2c3f1c1a1e<a1c1b2c3f1a1.4a1c4f2c1a1e<a1f1c4f2a1.5a1f4a3e<a3f4a1.7a4.3a<.3a4.l.^" },
				{ "honey", { 0x000000, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0xffd800, 0xffff6c, 0xff9000, 0xb46c00, 0xffffd8 },
					".l.baB.\?a1b4c6d7e1a1.>a1b4c6d7e1a1.>a1b4c6d7e1a1.>a1b4c6d7e1a1.>a1b4c6d7e1a1.\?aB.@a1f1g6f4h3i2a1.@a1f1g6f4h3i2a1.@aB.\?a1g;f4h3a1.=a1g<f4h3i1a1.<a1g"
					"3a>h2i1a1.<a1g2a1j>a1h1i1a1.;a1f1g2a1j4a6j4a1h1i2a1.:a1f1g2a1j3a1g1a2g1f1h1a1j3a1h1i2a1.:a1f2g1a1j2a1g2a2g1a2i1a1j2a1i3a1.:a1f3a1j2a1f1g1a2f1a2i1a1j2a"
					"1i3a1.:a1f3a1j2a1f2a2h1a2i1a1j2a1i3a1.:a1f3a1j3a1h1a2i3a1j3a1i3a1.;a1f2a1j4a6j4a1i2a1.<a1h1f1a1j>a1i2a1.<a1h3a>i3a1.=a1h:i8a1.\?a1h7i9a1.Aa1i>a1.Ca1i<"
					"a1.Ea3i6a3.Ia6.l.F" },
				{ "cookie|cookies", { 0x000000, 0xffb46c, 0xff9048, 0xd86c24, 0x492400, 0xffb448, 0x904800, 0x482400, 0xb44800 },
					".l.ga8.Ga3b4c4a3.Ca1b9c4d1a1.Aa1b9e2c4d1a1.\?a1b9e1f1d1e1c4d1a1.=a1b3e2b4e1f2d1g1e1c3d2a1.;a1b3e1f1d1e1b3e1d2g1h1e1c3d3a1.9a1b3e1f2d1g1e1b3e1h2e1c4d3i"
					"1a1.8a1b3e1d2g1h1e1b4e2c5d3i1a1.7a1b5e1h2e1b6c4e2d3i2a1.6a1b6e2b7c3e1f1d1e1d2i2a1.6a1b:e2b2c3e1f2d1g1e1d1i2a1.5a1c2b8e1f1d1e1c4e1d2g1h1e1i4a1.4a1c2b7e"
					"1f2d1g1e1c4e1h2e1d1i4a1.4a1c4b5e1d2g1h1e1c3d2e2d1i5a1.4a1c6e2c2e1h2e1c3d6i5a1.5a1c4e1f1d1e1c2e2c2d2e2d3i5a1.6a1c3e1f2d1g1e1c4d2e1f1d1e1d1i6a1.6a1d1c2e"
					"1d2g1h1e1c2d3e1f2d1g1e1i6a1.7a1d1c2e1h2e1d6e1d2g1h1e1i5a1.8a1d4e2d4e2d2e1h2e1i6a1.9a1d8e1f1d1e1d1i1e2i6a1.;a1d6e1f2d1g1e1i8a1.=a1i1d4e1d2g1h1e1i7a1.\?"
					"a1i5e1h2e1i7a1.Aa1i5e2i7a1.Ca3i8a3.Ga8.l.g" },
				{ "onion ring|onion", { 0x000000, 0xb4ff6c, 0x48b400, 0x90d800, 0x246c00, 0x6d246d, 0xdbb6ff, 0x6c24b4, 0x906cff, 0x48006c },
					".l.Ha2.Oa1b1c1a1.Ma1d1b1d1e1a1.La1b2d1c1a1.Ka1d1b2d1c1e1a1.Ja1b3d1c1e1a1.Ja1b3d1c2a1.Ia1d1b3d1c2e1a1.Ha1b4d2c1e1a1.Fa2d1f8e1a2.Ca1g2f4b1d1f4h2a1.Aa1g2"
					"f2b1f1b2d2f1c1f2h2a1.\?a1g2f2g6i4f2h1j1a1.=a1g2f2g2f1g5i1f1i1h1f2h1j1a1.;a1g3f2g2f1g5i1f1i1h1f2h1j2a1.9a1i1g3f1g3f1g4i2f1i1h2f1j4a1.8a1i1g3f1g3f1g4i2f"
					"1h3f1j4a1.8a1i2g1f2g7i3h4f2j3a1.8a1i3f2g6i3h5f2j3a1.8a1i3f2i8h5j1f2j3a1.8a1i3f2i6h6j2f2j3a1.8a1h2i2f1i3f1h6f1j3f1j4a1.8a1h4f1h3f1h5j1f1j3f1j4a1.9a1h3f"
					"2h2f1h2j4f1j2f2j3a1.;a1j1h1f2h2f1j6f1j2f2j2a1.=a1j2f2j:f2j2a1.\?a1j2f2j1f1j4f1j1f2j2a1.Aa1j2f4j2f4j2a1.Ca3f8a3.Ga8.l.E" },
				{ "lemonade|smoothie|juice", { 0x000000, 0xff9090, 0xb40000, 0xff2424, 0xffff6c, 0xffd800, 0xff9000, 0xffffd8, 0xffd8b4, 0xb46c00, 0xffb490, 0xb4d8ff, 0x90b4ff, 0xd8906c, 0xffffff },
					".ka2.Oa1b1c1a1.Ma1b1d1c1a1.;a6.<a1b1c1a1.;a1e4f2a1.:a1b2c1a1.:a1e5f2g1a1.9a1b1d1c1a1.9a1e3h3i1f1g1j1a1.8a1b1c1a1.:a1e2h4i1k1g1j1a>.9a1e2h3i1k2g1j1a1l6"
					"m7a1.8a1f2i4k1n1g1j1a1l6m7a1.8a1f2k1i1k2n2j2a1l6m7a1.8a1g3k1n3j3a1l6m7a1.9a1g4j4a1l7m6a1.;a1j6a1e1f7g5m1a1.<a6e2f7g5m1a1.>a1o1e4f7g5m1a1.>a1o1e4f3o3f1"
					"g5m1a1.>a1o1e4f1o5f1g5m1a1.>a1o1e4f1o5f1g5m1a1.\?a1e4f1o6g5a1.@a1e4f2o5g5a1.@a1o1e3f2o2f3g4m1a1.@a1o1e3f7g4m1a1.@a1o1e3f7g4m1a1.@a1o1e3f7g4m1a1.@a1o1e"
					"3f7g4m1a1.Aa1e3f7g4a1.Ba1e3f7g4a1.Ba1o3l7m4a1.Ba1o3l7m4a1.Ca>.l.B" },
				{ "broccoli", { 0x000000, 0x6cff6c, 0x24d848, 0x009024, 0x004924, 0x004800, 0x90d800, 0x48b400, 0xb4ff6c, 0x246c00 },
					"._a8.Ga3b5c2d1a3.Ba2b1e1b6c2d1f1e1c1a2.\?a1b3e1b6c2d1f1e1c2d1a1.=a1b4e1b5c2d2f1e1c2d1f1a1.<a1b4e1c6d2f2e1c2d1f1a1.<a1b4e1c5d3f2e1c1d2f1a1.:a2e1c4e1d6f"
					"4e1d2f2e1a2.7a1b2e1c4e2d3f5e2d2f2e1c1d1a1.5a1b3e1d4e1b1e2f4e2f1e1f4e1c1d1f1a1.4a1b4e1d3e1b3e4d2f1e1f3e1c2d1f1a1.4a1b5e2f1e1c6d2f2e1f1e2c2d2f1a1.4a1c6d"
					"1e2c5d3f2e2c3d2f2a1.4a1c5d3e1d6f4e1c3d3f2a1.4a1d6f3e1d3f5e1d5f4a1.5a1d3f5e3f4e3d3f5a1.7a2f4e2g2h1e4i3e2f4a2.:a3e1g5h1a2i3g1h1j1e1a3.\?a1h1g5a1i3g1h1j2"
					"a1.Ca1h1g3a1i3g1h1j2a1.Ea1h1g3a1i1g1h1j2a1.Fa2h1g2a2h1j2a2.Ga2h1a1i1g1a1j1a2.Ha1i1a1i2g2a1j1a1.Ha1i4g2h1j1a1.Ha1i4g2h1j1a1.Ha1i4g1h2j1a1.Ha1i4g1h2j1a1"
					".Ha1i4g1h2j1a1.Ha1g1i3g1h2j1a1.Ia8.l.E" },
				{ "fish", { 0x000000, 0x24b4ff, 0x6cffff, 0x006cd8, 0xffffff, 0xb4b4d8, 0x6c6cb4, 0x002492, 0x002490 },
					".l.la1.Pa1b1a1.Na1b3a1.Ka2b4a1.Ja1b6a1.Ha2b8a1.9a1.:a3c5b5a1.8a1b1a1.7a2c9b4d1a2.5a1b2a1.6a1c2a1c8b5d2a1.3a1b3a1.5a1c1a2e1a2c6b5d3a1.1a1b4a1.4a1c1a1e3"
					"f1g1a1c1h2c2h2b3d3i1a1b5a1.3a1c2a1e1a2f1g1a1c2h2c1b1h2b1d4i2b5a1.3a1c2a1f1a2f1g1a1c3h1b3h1b1d4i2b5a1.3a1b1c1a1f2g3a1c3h2b2h2d3i3b5a1.3a1b3a2g1a2c1b3h2"
					"b1d1h2d2i4b4a1.4a1b5a1b6h1d3h1d2i5b4a1.4a1d1b:h2d2h2d1i6b4a1.5a1d2b4d3h2d2h2i7a1b4a1.6a1d<i8a2b4a1.7a1i1d6i;a1.2a1b3a1.8a2i>a2.4a1b2a1.:a3i8a3.7a1b1a1"
					".=a8.;a1.l.l.l.l.S" },
				{ "chestnut", { 0x000000, 0xd86c24, 0xffb448, 0x904800, 0x482400, 0xffb46c, 0xff9048, 0xb44800 },
					".l.ja2.Oa1b2a1.La2b4a2.Ia1c2a4b2a1.Ga1c6b3d1a1.Ea1c8b3d1a1.Ca1c8b4d2a1.Aa1b1c8b3d3e1a1.@a1c9b3d2e2a1.@a1b1c7b3d3e2a1.@a1b3c3b4d3e3a1.\?a2b9d4e3a2.=a1c"
					"1a1d1b6d5e4a1b1a1.;a1c3a1d3f5g2b1e3a1b2d1a1.9a1c5a1d1g1f4g2b1h2e1a1c1b3d1a1.7a1c7a1e1b1g1b3h3e1a1c1b4d2a1.5a1b1c8a1e3h2e3a1c2b3d3e1a1.4a1c9b1a8c3b3d2e"
					"2a1.4a1b1c7b3a1b1c7b3d3e2a1.4a1b3c3b4d1a1b3c3b4d3e3a1.4a1b9d2a1b9d4e3a1.4a1d1b6d4a1d1b6d5e4a1.5a1d3f5g2b1a1d3f5g2b1e3a1.7a1d1g1f4g2b1h2a1d1g1f4g2b1h2e"
					"1a1.9a1e1b1g1b3h3e1a2e1b1g1b3h3e1a1.;a1e3h2e3a1.2a1e3h2e3a1.=a8.4a8.l.l.G" },
				{ "muffin", { 0x000000, 0xff9048, 0xffb46c, 0xd86c24, 0xdb4900, 0xb44800, 0xb4d8ff, 0x496db6 },
					".l.ia4.Ja4b4a4.Da2c8b3d1a2.Aa1c:b5d1a1.\?a1c:e2b4d2a1.=a1c;e2b4d3a1.;a1c5e2c6b5d3f1a1.:a1c5e2c6b4d4f1a1.9a1b1c<b4d4f3a1.8a1b1c2b1c8b4d1e2d1c1b1f2a1.8a"
					"1c4b1d1c3b6d2e2c3b1d1a1.7a1c5b1d1f1b2e2b3d3c5b1d1f1a1.6a1c4b2d1f1b2e2b1d5c4b2d1f1a1.6a1b5d1f2b1d8f1b5d1f2a1.6a1d1b2d2f3d7f3d1b2d2f3a1.7a1d2f4d6f6d2f4a"
					"1.9a2fDa2.<a1g1a2f<a2g1a1.>a1g2h1a4f4a4g3a1.>a1g2h1g3h1a4g2h1g4a1.>a1g2h1g3h1g2h1g3h1g4a1.\?a1g2h1g2h1g2h1g3h1g3a1.@a1g2h1g2h1g2h1g3h1g3a1.@a1g2h1g2h1"
					"g2h1g2h1g4a1.@a1g2h1g2h1g2h1g2h1g4a1.@a1g2h1g2h1g2h1g2h1g4a1.Aa1g1h2g1h1g2h1g2h1g3a1.Ba1g>a1.Ca>.l.B" },
				{ "cotton candy", { 0x000000, 0xff6cb4, 0xffb4ff, 0xdb4992, 0xd84890, 0xb4246c, 0xffffd8 },
					".^a2.6a2.Fa2b2a2.2a2b2a2.Ca1c4b2a2c4b2a1.Aa1c5b2d1c5b2e1a1.\?a1c6b1d1c6b2e2a1.>a1c6d6c2b2e2a1.=a1b1c5d1c3b3d1b2e2f2a1.<a1b5d1c5b3d1e3f2a1.;a1c1d1b3d1c"
					"6b3e1d1e1f2d1e1a1.9a1c2d1e1b1d1c7b3e2d1f2d1e2a1.8a1c3d2b1c7b3e2f1d2b1e2a1.7a1c5d1c8b2e3f1d1b2e2f1a1.6a1b1c4d1b1c6b3e2f2d1b1e3f1a1.6a1b3c1b1d1b3c2b4e3f"
					"2d1e3f2a1.6a1b5d1b8e3f3d1e2f3a1.7a1b3e1d1e1b5e4f4d1e1f3a1.8a1e5d1e8f4d1e1f4a1.9a1f5d1e5f5d1f5a1.;a2f4a1f8a1f4a2.>a4.1a1f6a1.1a4.Ea1d6a1.Ka1g4a1.La1g4a"
					"1.La1g4a1.La1g4a1.Ma1g2a1.Na1g2a1.Na1g2a1.Na1g2a1.Oa2.l.j" },
				{ "melon", { 0x000000, 0x24d848, 0xb4b4d8, 0xff2424, 0xff9090, 0xb40000, 0x6c0000, 0x6c6cb4, 0x004800, 0x9090d8, 0x48486c, 0x009024 },
					".l.l.l.l.l.9aL.5a1b2c1d3e6d5f5g3h1i2a1.4a1b2c1d=f5g4h1i2a1.4a1b2c1d<f5g5h1i2a1.4a1b2c1d3j1k1d4j1k1f4j1k1g5h1i2a1.4a1l1b2c1d2k1a1d4k1a1f4k1a1g4h1i3a1.5"
					"a1b2c1f1d6f7g6h1i2a1.6a1l1b1c1f=g7h1i2a1.6a1l2h1c1f;g7h2i2a1.7a1l2c1f4j1k1f4j1k1g6h1i2a1.8a1l3h1f3k1a1f2g2k1a1g5h1i3a1.9a1l2h2g>h2i2a1.:a1l3h2g<h2i3a1"
					".;a1i1l2h2g:h2i3a1.=a1i3h3g6h3i3a1.\?a1i4h8i4a1.Aa1i>a1.Ca1i<a1.Ea3i6a3.Ia6.l.l.l.4" },
				{ "hot sauce|ketchup", { 0x000000, 0x24d848, 0xff2424, 0xff9090, 0xb40000, 0x6c0000, 0xffff6c, 0xdb2400, 0xff6c00 },
					".l.Fa6.Ka1b6a1.Ja1b6a1.Ja1b6a1.Ja1b6a1.Ja1b6a1.Ja1b6a1.Ja8.Ia1c1d3c1e2f1a1.Ha1d4c2e1f1a1.Ga1c1d4c2e2f1a1.Ea1c1d5c2e2f2a1.Ca1c1d5c3e3f2a1.Ba@.Ba1c1d5c3"
					"e3f2a1.Ba@.Ba1g>a1.Ba1g6h2g6a1.Ba1g5h1i2h1g5a1.Ba1g4h1i4h1g4a1.Ba1g3h1i6h1g3a1.Ba1g3h1i6h1g3a1.Ba1g4h1i4h1g4a1.Ba1g5h1i2h1g5a1.Ba1g6h2g6a1.Ba@.Ba1c1d5"
					"c3e3f2a1.Ba1c1d5c3e3f2a1.Ba1c1d5c3e3f2a1.Ca>.l.B" },
				{ "pretzel", { 0x000000, 0xd86c24, 0xff9048, 0xffb46c, 0x6d2400, 0xffffff, 0xb44800 },
					".l.@a5.8a5.>a2b1c3b1a2.4a2b1c3b1a2.;a1b1c2d3c2b1a1.2a1b1c2d3c2b1a1.9a1c2d7c1e1a2e1c1d7c2a1.7a1c2d1c3b1e2f2b4e1f2e1b1c3d1c2a1.5a1b1c1d1c1b2a2b2f2c5f2b1"
					"a2b2c1d1c1b1a1.4a1c1d1f2a2b2c5d2c5b2a2b1c1d1c1a1.3a1b1c1d1f1a2b2c2d:c2b2a2f1d1c1b1a1.2a1b1d1c1b1a1b1c2d2c:d2c2b1a1f1c1d1b1a1.2a1b1d1c1a1b1c2d1c3b8c3d1"
					"c2b1a1c1d1b1a1.2a1c1d1e1b2c1d1c2b2a2e4a2b2c2d1c1b2e1d1c1a1.2a1c1d1e1b1c1d1c2b2a1.1a1c1d1c1e1a1.1a1b2c2d1c1b1e1d1c1a1.2a1b1e1b1c2d1c1b1g1a1.2a1b1d1c1e1"
					"a1.2a1g1b1c1d1c2b1e1b1a1.2a1b1e1b1c1d1c1b2a1.3a1b1c2b1a1.3a1b2c1d1c1b1e1b1a1.2a1e1g1b1c1d1c1b1a1.4a1b1c2b1a1.4a1b1c1d1c1b1g1e1a1.3a1b2c3b1a1.2a2b1e1b1"
					"c2b1a2.2a1b1c3b2a1.4a1b2c2b2a3g1b1c1e1b1c3b1g1a3b2c2b2a1.4a1b2c2b2e1b3c3e1b1c3b3e1b2c2b2a1.4a1g1b1c2b2e1c5b1a2b1c5e1b2c2b1g1a1.4a1g1b1c3b1e1c3b2a1.2a1"
					"b2c3e1b1c3b1g1a1.5a1b2c2b1g1e1b1g1a2.4a2g1b1e1g1b1c2b2a1.6a1g1b1c2b2g1a2.8a2g1b2c2b1g1a1.7a1b2c2b2g1a1.8a1g1b2c2b2a1.8a1g1b1c2f2b1g1a8g1f2c3b1g1a1.9a1"
					"g1b1c1f2b3g6b2f2c2b1g1a1.;a1g1b2c3b8c3b2g1a1.=a1g1b3c4f2c4b3g1a1.\?a1g2b4c1f2c1b4g2a1.Aa2g3b6g3a2.Da4g4a4.Ja4.a" },
				{ "giant ring|out of rings|ring bank|rings", { 0x000000, 0xd89000, 0x904800, 0xffb400, 0xffff48, 0xffffff },
					".`a6.Ia3b4c2a3.Da2b3d5b3c1a2.Aa1b2d2e6d3b2c1a1.\?a1b1d2e2f7e2d2b1c1a1.=a1b1d1e2f4e5f2e1f2b1c1a1.;a1b1d1e1f3e2d7e2f2d1b1c1a1.9a1b1d1e1f3e1d2b7f6b1c1a1."
					"7a1b1d1e1f2e2d1b1c1a6c1f6d1b1c1a1.6a1b1d1e1f2e1d1b1a2.6a2c1f2e2d1b1c1a1.5a1b1d1e1f2e1d1b1a1.:a1f2d1e2d1c2a1.4a1b1d1e1f1e1d1b1a1.<a1c1b1d1e1d1b1c1a1.4a"
					"1b1e1f2e1d1c1a1.<a1c1b1d1e1d1b1c1a1.3a1b1d1e1f2d1b1a1.>a1c1b1d1e1b1c2a1.2a1b1d1e1f1e1d1b1a1.>a1c1b1d1e1d1c2a1.2a1b1d1e1f1e1d1b1a1.>a1c1b1d1e1d1c2a1.2a"
					"1b1d1e1f1e1d1b1a1.>a1c1b1d1e1d1c2a1.2a1c1d1e1f1e1d1b1a1.>a1c1b1d1e1b1c2a1.2a1c1b1d1f1e1d1b1a1.>a1c1b1d2b1c2a1.3a1b1d1e1f1d1b1c1a1.<a1c2b1d2b1c1a1.4a1b"
					"1d1e1f1e1d1b1a1.<a1c1b1d1e1d1c2a1.4a1c1b1d1e2d1b1c1a1.:a1c2b1d2b1c2a1.5a1b1d1e1f1e1d1b1c1a2.6a2c2b1d1e1b1c2a1.6a1c1b1d1e1f1e1d1b1c2a6c3b1d1e1d1b1c2a1."
					"7a1c1b1d1e3d1b2c7b2d1e1d1b1c2a1.9a1c1b1d1e3d2b7d2e1d1b1c2a1.;a1c1b1d2e3d7e1d1b2c2a1.=a1c1b2d3e5d3b1c3a1.\?a1c3b3d3b3c4a1.Aa2c<a2.Da3c6a3.Ia6.`" },
				{ "emerald", { 0x000000, 0x6cff6c, 0x24d848, 0xffffff, 0x009024 },
					".l.l.Ja>.Ca1b>a1.Aa1b1a1b<a1c1a1.\?a1b3a1b1d5b4a1c3a1.=a1b4a1b1d4b5a1c4a1.;a1b5a1b1d4b5a1c4a1.;a1b5a1b2d3b5a1c5a1.9a1b6a1b:a1c6a1.7a1b8a1b8a1c8a1.5a1b"
					"9a1b8a1c9a1.4aN.5a1b8a1c8a1e8a1.7a1b8a1c6a1e8a1.9a1b7a1c6a1e7a1.;a1b6a1c6a1e6a1.=a1b6a1c4a1e6a1.>a1b6a1c4a1e6a1.\?a1b5a1c4a1e5a1.Aa1b4a1c3a1e5a1.Ca1b4"
					"a1c2a1e4a1.Ea1b3a1c2a1e3a1.Fa1b3a1c2a1e3a1.Ga1b3a2e3a1.Ia1b2a2e2a1.Ka1b1a2e1a1.Ma2e1a1.Oa2.l.j" },
				{ "bubble shield|shield", { 0x000000, 0xd8ffff, 0x6cffff, 0x48b4d8, 0xffffff, 0x246c90, 0xdbffff },
					".l.Ea8.Ha2b4c4a2.Da2b8c4a2.Aa1b:c5d1a1.\?a1b;c6d1a1.=a1b=c5d2a1.;a1b3e6b5c5d3a1.9a1b4e6b5c5d3f1a1.8a1b3e8b4c5d4a1.7a1b5e6b4c6d1g1d2f1a1.6a1b5e6b4c5d2g"
					"2d1f1a1.5a1c1b7e2b6c5d3g1f3a1.4a1c1b>c5d4g1f3a1.4a1c1b=c6d4g1f3a1.4a1c2b;c6d5g1f3a1.4a1c4b7c7d6g1f3a1.4a1cAd6f1g1f3a1.4a1c@d6f2g1f3a1.4a1d1c=d7f3g1f3a"
					"1.5a1c<d5g2f3g2f2a1.6a1d2c7d7g4f2g1f3a1.7a1d\?g4f1g1f3a1.8a1d\?f1g2f1g2f3a1.9a1d<f5g2f3a1.;a1d4g2d2f6g2f4a1.=a1f4g:f4a1.\?a1f@a1.Aa2f<a2.Da2f8a2.Ha8.l"
					".E" },
				{ "monitor", { 0x000000, 0xd8d8ff, 0x9090b4, 0x48486c, 0xffffff, 0xffff48, 0xffb400, 0x242448, 0xd89000 },
					".l.;aL.5a1b:c\?d3a1.4a1b9c\?d4a1.4a1b3aFd3a1.4a1b2aHd2a1.4a1b2aHd2a1.4a1b2a9e6a9d2a1.4a1b2a7e:a7d2a1.4a1b2a7f:a7d2a1.4a1b2a6f5a2f5a6d2a1.4a1b1c1a6f4a4"
					"f4a6d2a1.4a1c2a5f4a6f4a5d2a1.4a1c2a5g4a6g4a5d2a1.4a1c2a5g4a6g4a5d2a1.4a1c2a6g4a4g4a6d2a1.4a1c2a6g5a2g5a6d1h1a1.4a1c2a7i:a7h2a1.4a1c2a7i:a7h2a1.4a1c2a9"
					"i6a9h2a1.4a1c2aHh2a1.4a1c2aHh2a1.4a1c3aFh3a1.4a1c4d@h8a1.4a1c3d@h9a1.4a1c2d2aDh4a1.5a4dDa4.8a1dFa1.:a1dFa1.9a1dHa1.9aH.l.=" },
				{ "hammer", { 0x000000, 0xffff48, 0xffb400, 0xd89000, 0xb40000, 0xff2424, 0xffff6c, 0xffd800, 0xff9000, 0xb46c00 },
					"._a8.Ia1b3c4d1a1.Ga1b5c3a2.Fa1b7c1a1e2a1.Da1b8a1f2e2a1.Ba1b8a1f4e2a1.@a1c1b7a1f6e2a1.>a1c3b5a1f8e2a1.<a1c5b3a1f:e2a1.:a1d1c6b1a1f<e2a1.9a1d2c5a1f>e2a2"
					".8a1d2c3a1f@e1a1d1a1.8a1d2c1a1e1f@a1c2d1a1.8a1d1a1e3f>a1c4a1.9a2e4f<a1b2c3a1.;a1e4f:a1b4c2a1.<a1e4f8a1b6c1a1.=a1e4f6a1b8a1.>a1e4f4a1b8a1.@a1e4f2a1b8a1"
					".Aa2e4a1c2b6a1.Aa1g2a1e2a1c4b4a1.Aa1g3h1a2c6b2a1.Aa1g3h1i1a1d2c6a1.Aa1g3h1i1j2a1d2c4a1.Aa1g3h1i1j2a1.1a1d2c2a1.Aa1g3h1i1j2a1.3a1d2a1.Aa1g3h1i1j2a1.5a2"
					".Aa1g3h1i1j2a1.Ja1g1h1i1j2a1.La1i1j2a1.Na3.h" },
				{ "comb", { 0x000000, 0x6c24b4, 0xd84800 },
					".l.l.l.l.SaL.5a1bLa1.4a1bLa1.4a1bLa1.4a1bLa1.4a1bLa1.4a1bLa1.4a1bLa1.5a1b2a1b2a1b2a1b2a1b2a1b2a1b2a1b2a1b2a1.6a1b2a1b2a2b1a1b2a1b2a1b2a1b1a2b2a1b2a1.6"
					"a1b2a1b1a1c2a2b2a1b2a1b2a2c1a1b2a1b2a1.6a1b2a2c5a1b1a1b2a1b1a1c4a1b1a1b2a1.6a1b2a1c7a2b2a2c6a2b2a1.6a1b1a1c:a2c9a1b2a1.6a2cGa1b1a1.6a1cIa2.6a2c;a2c;a2"
					".6a1b1a3c6a2b2a1c7a3b1a1.7a2.1a4c2a2.1a2.1a2c2a4.1a2.\?a2.8a2.l.l.l.S" },
				{ "a spring|springs", { 0x000000, 0xff9090, 0xff2424, 0xb40000, 0xffff6c, 0xffd800, 0xff9000, 0xd8d8ff, 0x9090b4, 0x48486c },
					".l.]aL.5a1bLa1.4a1bLa1.4a1bLa1.4a1cLa1.4a1cLa1.4a1cLa1.4a1dLa1.5aL.<a2e:f2a2.Aa1e<f3g1a1.\?a1e;f4g3a1.\?a1f2a<g2a1.Aa2e:f2a2.Aa1e<f3g1a1.\?a1e;f4g3a1."
					"\?a1f2a<g2a1.Aa2e:f2a2.Aa1e<f3g1a1.\?a1e;f4g3a1.\?a1f;g5a1.=aH.9a1hHa1.7a1iIa1.7a1iJa1.6a1jJa1.5a1jKa1.5a1jLa1.5aL.l.;" },
				{ "shoe|boots|sneaker|laces", { 0x000000, 0xffffff, 0xff9090, 0xff2424, 0xb40000, 0xffff6c, 0x6c0000, 0x9090b4 },
					".l.l.Da=.Da1b=a1.Ca1b=a1.Ca1b=a1.Ca1b=a1.Ca1b=a1.Da=b1a7.=a1c6a1b6a1c3d3a3.:a1c6a1b6a1c5d3e1a1.9a1c6a1b7a1c4d3e2a1.8a1d7a1b2a5c4d4e2a1.7a1d7a1b1a1f4a1"
					"c4d3e3g1a1.6a1d7a1b1a1f4a1c3d4e3g1a1.6a1d7a1b1a1f5a1c2d3e4g1a1.6a1d7a1b2a1f2a3c1d3e4g3a1.5a1d8a1b2a2b2a1d3e4g4a1.5a1d8a1b7a1d1e5g3a1.6a1d8a1b7a1e4g5a1"
					".6a1d8a1b7a1e3g6a1.6a1d9a1b7a1g7a1.7aK.6a1hKa1.5a1hKa1.5a1hJa1.6a1hJa1.6a1hJa1.7aJ.l.^" },
				{ "skates", { 0x000000, 0xffffff, 0xff9090, 0xff2424, 0xb40000, 0xffff6c, 0x6c0000, 0x9090b4, 0xffd800, 0xff9000, 0xb46c00 },
					".l.l.Da=.Da1b=a1.Ca1b=a1.Ca1b=a1.Ca1b=a1.Ca1b=a1.Da=b1a7.=a1c6a1b6a1c3d3a3.:a1c6a1b6a1c5d3e1a1.9a1c6a1b7a1c4d3e2a1.8a1d7a1b2a5c4d4e2a1.7a1d7a1b1a1f4a1"
					"c4d3e3g1a1.6a1d7a1b1a1f4a1c3d4e3g1a1.6a1d7a1b1a1f5a1c2d3e4g1a1.6a1d7a1b2a1f2a3c1d3e4g3a1.5a1d8a1b2a2b2a1d3e4g4a1.5a1d8a1b7a1d1e5g3a1.6a1d8a1b7a1e4g5a1"
					".6a1d8a1b7a1e3g6a1.6a1d9a1b7a1g7a1.7aK.6a1h3a2h5a2h:a2h3a1.5a1h2a1f1i1a1h3a1f1i1a1h8a1f1i1a1h2a1.5a1h1a1f3i1a1h1a1f3i1a1h6a1f3i1a2.6a2f3i1j1k1a1f3i1j1"
					"k1a1h4a1f3i1j1k1a1.6a2i3j2k1a1i3j2k1a1h4a1i3j2k1a1.7a2j3k1a3j3k1a8j3k1a1.:a1k2a1.3a1k2a1.8a1k2a1.<a2.5a2.:a2.X" },
				{ "umbrella", { 0x000000, 0x906cff, 0x6c24b4, 0xffb4ff, 0x48006c, 0x240048, 0xffb448, 0x904800, 0xd86c24 },
					".l.ga8.Ga3b3a2c3a3.Ba2b5a1d2a1c4e1a2.\?a1b7a1d2a1c5e2a1.=a1b7a1d4a1c5e2a1.;a1b8a1d4a1c5e3a1.9a1b8a1d6a1c4e4a1.7a1b9a1d6a1c4e4f1a1.6a1b9a1d6a1c4e4f1a1."
					"5a1c1b8a1d8a1c3e4f2a1.4a1b9a1d8a1c2e5f2a1.4a1b8a1d:a1c1e5f2a1.4a1c1b7a1d:a1e5f3a1.4a1c2b5a1d<a1e4f3a1.5aL.Ba1g1h1a1.Na1g1h1a1.Na1g1h1a1.Na1g1h1a1.Na1g"
					"1h1a1.Na1g1h1a1.Na1g1h1a1.Na1g1h1a1.Na4.3a2.Ia1i2a1.2a1i2a1.Ha1i2a4i2a1.Ha1i8a1.Ia1i6a1.Ka2i2a2.Na2._" },
				{ "gramophone", { 0x000000, 0xffff48, 0xffffff, 0xffb400, 0xffb448, 0xd86c24, 0xd89000, 0x904800, 0x482400, 0x9090d8, 0x48486c, 0x242448 },
					".ha2.Ma3b2a3.Ha2c4b3d1a2.Ea1c4a5b1d2a1.Ca1c4a1e3f2a2d1g1a1.Aa1b1c3a1e5f2h1a1g2a1.@a1c3a1e6f2h1a1g2a1.@a1b1c1a1e6f2h2i1a1g1a1.\?a1b3a1f1e5f2h2i1a1g2a1."
					">a1d1b2a1f7h2i2a1g2a1.\?a1b2a1f5h3i3a1g1a1.@a1d3a1h6i3a1g2a1.@a1g1d3a1h3i5a1g2a1.Aa1g4a1i5a2g2a1.Ca1g4a5g3a1.Da3g8a2.Da1c2b1a3g2a3.Fa1c1b1g2a1.1a2.Aa;"
					"g1a2.Ba2j;a1k2a2.\?a1j<k4l2a1.>a1j9k4l5a2.=a3k6l8a2f2a1.<a1f2a>f4a1.;a1fFa1.:a1fFa1.:a1fFa1.:a1fFa1.9a1fHa1.8a1fHa1.9aH.l.\?" },
				{ "snowboard|surfboard", { 0x000000, 0x6cffff, 0x24b4ff, 0x006cd8, 0xffdb24, 0x002490, 0x9090d8, 0x242448 },
					".la2.Na2b1c1a2.Ka1b4c1d1a1.Ia1b5c2d1a1.Ga1b6c1d2a1.Fa1b1c1b3e2c1d2f1a1.Ca2b2c3e3d2f2a1.Ba1g1a1b3c1e3d2f2a1.Ba1g3a1b2e3d2f3a1.Aa1g5a1e3f5a1.Ba2g4e3d2f3"
					"a1.Ba1b2a1g2e3a1d1f3a1.Ba1b4a1e3h2a1f2a1.Ba1b5e3h3a3.Aa2b5e3a1h2a4.@a1g1a1b4e3d2a5.@a1g3a1b2e3d2f2a3.@a1g5a1e3d2f3a2.Aa2g4e3d2f3a1.Ba1b2a1g2e3a1d1f3a1"
					".Ba1b4a1e3h2a1f2a1.Ba1b2c1b2e3h3a3.Ba1b4c1e3a1h2a4.Aa1b5e3d2a5.Ba1b4e3d2f2a3.Ba1c1b3e3d2f3a2.Ca1c4e2d2f3a1.Fa1c4d2f3a1.Ga1d5f3a1.Ia1f6a1.Ka2f2a2.Na2.l" },
				{ "wrench|screws|screwdriver|toolbox", { 0x000000, 0x9090b4, 0xd8d8ff, 0x242448, 0x48486c },
					".l.Oa2.Ma3b2a1.Ka1c5b1a1.Ia1c6a1.Ia1c6a1.Ja1c5a1.5a1.Ea1c4a1.5a1d1a1.Ca1b1c5a1.3a1e1d2a1.Ba1b3c2b2a1.1a1e1d3a1.Ca1b6e1a1e2d2a1.Da1b5e4d3a1.Ca1c1e7d5a1"
					".Ba1c3e4d6a1.Ba1c3b1e1d8a1.Ba1c3b1e2d1a2d2a3.Ba1c3b1e2d1a1.2a2.Da1c3b1e2d1a1.Da5c3b1e2d1a1.Da1c4b2c1b1e2d1a1.Da1c5b2e3d1a1.Da1c6b2e1d2a1.Ea1c3a4b1e1d1"
					"a1.Fa1c3a1.2a1e2d1a1.Fa1b3a1.2a1e2d1a1.Fa1b3a4e1d2a1.Fa1e7d3a1.Ga1e4d4a1.Ia1d6a1.Ka6.l.l.4" },
				{ "spiked ball|spikes", { 0x000000, 0xffffff, 0x9090b4, 0xd8d8ff, 0x48486c, 0x242448, 0xb4d8ff, 0x90b4ff },
					".l.Ha2.Oa1b2a1.Na1b2a1.Ma1b4a1.Ea2.5a1b4a1.5a2.=a1b2a5b2a2b2a5b2a1.<a1b6a3c2a3b6a1.=a1b3a2d5c3a2b3a1.>a1b2a1d8c3e1a1b2a1.>a1b1a1d9c3e2a1b1a1.>a1b1a1d9"
					"c3e2a1b1a1.>a2d:c3e2f1a2.<a2g1a1d9c3e3f1a1g1a2.8a2g3a1d9c3e3f1a1g3a2.5a1g4a1c1d8c3e3f3a1g4a1.4a1g4a1c4d3c4e4f3a1g4a1.5a2g3a1c9e4f3a1g3a2.8a2g1a1c8e4f4"
					"a1g1a2.<a2e1c4e6f5a2.>a1h1a1e9f5a1h1a1.>a1h1a1f1e6f7a1h1a1.>a1h2a1f<a1h2a1.>a1h3a2f8a2h3a1.=a1h6a3f2a3h6a1.<a1h2a5h2a2h2a5h2a1.=a2.5a1h4a1.5a2.Ea1h4a1"
					".Ma1h2a1.Na1h2a1.Oa2.l.H" },
				{ "hat|top hat", { 0x000000, 0x9090d8, 0x48486c, 0x242448, 0x6cff6c, 0x24d848, 0x009024, 0x004800, 0xff9090, 0xff2424, 0xb40000, 0x6c0000 },
					".l.l.Ja>.Ba2b=c1a2.\?a1b>c4a1.>a1b;c7a1.>a3c>a3.>a1c1b1aA.>a1c1b7c4d4a3.>a1c1b7c4d4a3.>a1c1b7c4d4a3.>a1c1b7c4d4a3.>a1c1b7c4d4a3.>a1c1b7c4d3a4.>a1c1b7c"
					"4d3a4.>a1c2b6c4d3a4.>a1c2b6c4d3a4.=a4b6c4d3a4.<a1e3f1a@.<a1e3f1g1h1a1i4j4k3l2a1.<a1f3g2h1a1i4j4k3l2a1.=a1h4a1i5j4k3l2a3.:a6i6j4k3l2a1d2a2.7a1b4a1j1i6j"
					"4k3l2a1d3a2.5a1c1b4aBd2a4.4a1c6a@d1a6.5a1d1c9d9a8.7a2d;a=.:aF.@a>.l.B" },
				{ "a map|treasure map|map of|the map", { 0x000000, 0xffffd8, 0xffd8b4, 0x24d848, 0xdb0000, 0xb62400 },
					".l.da4.\?a2.:a3b2c2a3.9a3b2a1.6a3b5c5a3.3a3b5a1.5a1b8c8a3b8a1.4a1b9c9b:a1.4a1b9c9b:a1.4a1b5d3b1c9b1e2b3e2b2a1.4a1b3d5b1c9b1e3b1e3b2a1.4a1b3d4b2c9b2e5b"
					"3a1.4a1b3d4b2c9b3e3b4a1.4a1b3d4b2c9b2e5b3a1.4a1b9c9b1e3b1e3b2a1.4a1b9c9b1e2b3e2b2a1.4a1b9c4f2c1f2b:a1.4a1b9c4f2c1f2b:a1.4a1b9c9b:a1.4a1b9c1f2c6b:a1.4a"
					"1b6f2b1c1f2c6b:a1.4a1b6f2b1c9b:a1.4a1b9c9b:a1.4a1b3f2b4c9b:a1.4a1b3f2b4c9b:a1.4a1b9c9b:a1.4a1b9c9b:a1.4a1b7a4c7b8a2.5a1b4a3.4a3c4b5a3.7a1b1a3.:a3c1b2a"
					"3.;a1.@a3.l.e" },
				{ "postcard", { 0x000000, 0xffffff, 0x6cffff, 0xff2424, 0xffdb24, 0x24d848 },
					".l.l.l.KaL.5a1bLa1.4a1bDa6b2a1.4a1b2c;b6a1d6a1b1a1.4a1b2c7e2c2b6a1d6a1b1a1.4a1b2c6e4c1b6a1d6a1b1a1.4a1b2c6e4c1b6a1d6a1b1a1.4a1b2c7e2c2b6a1d6a1b1a1.4a1"
					"b2c;b6a1d6a1b1a1.4a1b2c4f2c5b6a1d6a1b1a1.4a1b2c3f4c4b7a6b2a1.4a1b2c2f6c3b\?a1.4a1b2c1f8c2b\?a1.4a1b2f:c1b\?a1.4a1b2f;b\?a1.4a1b2f;b\?a1.4a1b2f;b\?a1.4"
					"a1b2f;b\?a1.4a1b2f;b\?a1.4a1bLa1.4a1bLa1.5aL.l.l.l.K" },
				{ "letter|envelope", { 0x000000, 0xffd8b4, 0xffffd8, 0xff9090, 0xff2424, 0xb40000, 0x6c0000 },
					".l.l.l.l.1aL.5a2bJa2.4a1c1a1bHa1c1a1.4a1c2a1bFa1c2a1.4a1c3a1bDa1c3a1.4a1c4a1bBa1c4a1.4a1c5a1b@a1c5a1.4a1c6a2b<a2c6a1.4a1c8a1b3a4b3a1c8a1.4a1c9a1b1a1d3"
					"e1a1b1a1c9a1.4a1c:a1d4e1f1a1c:a1.4a1c:a1d3e1f2a1c:a1.4a1c:a1e4f1g1a1c:a1.4a1c:a1f1e1f2g2a1c:a1.4a1c;a1f1g3a1c;a1.4a1c<a4c<a1.4a1cLa1.4a1cLa1.4a1cLa1.4"
					"a1cLa1.5aL.l.l.l.K" },
				{ "rubber flicky|flicky|flickie|flickies", { 0x000000, 0x24b4ff, 0x6cffff, 0x006cd8, 0xffffff, 0xb4b4d8, 0x6c6cb4, 0x002490, 0xffb448 },
					".`a2.Oa1b2a1.La3b2a1.Ja2c1a1b4a2.Ga1c4a4b1d1a1.Ea1c2a3c3b3d1a1.Ca1c2a1e2f1a1c2b3d2a1.Aa1c2a1e3f1g1a1c1b3d2h1a1.@a1c2a1e3f1g1a1b3d3h1a1.@a2c1a1e1a2f1g1"
					"a1b3d3h1a1.\?a2i1a2f1a2g2a1b2d3h2a1.>a1i3a2f2g3a1b1d4h2a2.<a1i4a1b1a1g3a1b1d4h3b1d1a1.;a1i5a1b1a3d5a6d1a1.;a3i2a1b1d7a1c4b2a1d1a1.4a1.8a2d7h1a1c5b2d1a"
					"1h1a1.2a1d1a1.8a1d5h2a1c6b2d2a2.1a1d2a1.8a1b1h5a1c7b2d2h1a2d2a1.9a1b1c2h3a1b1c5b2d3h1a1d3a1.9a1b1c5a1b7d3h1a1d4a1.9a1b3c3a1b6d3h1a1d5a1.9a1b7a1d6h3a1d"
					"5a1.9a1d1b7a1d3h5a2d3a1.;a1b7d1a1h6a1h2a1d2a1.;a1d9a6h3a2d1a1.<a1d9h7a1.2a1.>a1d6h8a1.Ca1h<a1.Ea2h8a2.Ha1i2a3i2a1.Ja2.3a2.l.D" },
				{ "star post|lamp post", { 0x000000, 0xff2424, 0xff9090, 0xb40000, 0xffff6c, 0x6c0000, 0x6cffff, 0x002490, 0x24b4ff, 0x9090b4 },
					".ba2.Ma3b2a3.Ia1c5b3a1.Ga1c6b3d1a1.Ea1c7b3d2a1.Ca1c6e2b3d2f1a1.Ba1c6e2b3d2f1a1.Ba1c2e:d1f1a1.Aa1b1c3e8d2f2a1.@a1b3c3e4d3f3a1.Aa1b5e4d2f3a1.Ba1b4e6f4a1"
					".Ba1d4e1d4e1f4a1.Ca1d7f5a1.Ea1f1d2f7a1.Ga1f8a1.Ia3f2a3.Ka1g1a2h1a1.La1g2i1h1a1.La1g2i1h1a1.La1g2i1h1a1.La1g2i1h1a1.La1g2i1h1a1.La1g2i1h1a1.La1g2i1h1a1"
					".La1g2i1h1a1.La1g2i1h1a1.Ha>.Ca1j>a1.Aa1j@a1.\?a1jBa1.\?aB.Z" },
				{ "crate|cardboard box|box", { 0x000000, 0xffb448, 0xd86c24, 0x240000, 0x904800 },
					".l.l.CaL.5a1b9cCa1.4a1b1d2b5cAd2c1a1.4a1b1d2b4cBd2c1a1.4a1b4aDc4a1.4a1b3a1e>a1b5a1c3a1.4a1b3a1e=a1b6a1c2e1a1.4a1b3a1e<a1b7a1c1e2a1.4a1b2c1a1e;a1b8a1e3"
					"a1.4a1b1c2a1e:a1b8a2e3a1.4a1c3a1e9a1b8a1e1a1e3a1.4a1c3a1e7a2b8a1e2a1e3a1.4a1c3a1e6a1b9a1e3a1e3a1.4a1c3a1e5a1b9a1e4a1e3a1.4a1c3a1e4a1b9a1e5a1e3a1.4a1c3"
					"a1e3a1b9a1e6a1e3a1.4a1c3a1e2a1b8a2e7a1e3a1.4a1c3a1e1a1b8a1e9a1e3a1.4a1c3a2b8a1e:a1e3a1.4a1c3a1b8a1e;a1e3a1.4a1c3a1b7a1e<a1e3a1.4a1c3a1b6a1e=a1e3a1.4a1"
					"c3a1b5a1e>a1e3a1.4a1c4aDe4a1.4a1c1d2c6e@d2e1a1.4a1c1d2c5eAd2e1a1.4a1c7eEa1.5aL.l.;" },
				{ "fireflies|a jar|slime|marbles", { 0x000000, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0x6cffff, 0xd8ffff, 0x48b4d8, 0x246c90, 0xffdb24, 0xffffdb },
					".l.baB.\?a1b4c6d7e1a1.>a1b4c6d7e1a1.>a1b4c6d7e1a1.>a1b4c6d7e1a1.>a1b4c6d7e1a1.\?aB.@a1f1g6f4h3i2a1.@a1f1g6f4h3i2a1.@aB.\?a1g;f1j2f1h3a1.=a1g<j1k2j1h3i"
					"1a1.<a1g4j2g6j1k2j1h3i1a1.<a1g3j1k2j1g5f1j2f1h3i1a1.;a1f1g3j1k2j1g4f4h4i2a1.:a1f1g4j2g5f4h4i2a1.:a1f2g9f4h4i3a1.:a1f3g6f1j2f2h4i4a1.:a1f9j1k2j1h5i4a1."
					":a1f9j1k2j1h3j2i4a1.;a1f3j2f4j2h3j1k2j1i2a1.<a1h1f1j1k2j1f1h7j1k2j1i2a1.<a1h2j1k2j1h7i2j2i3a1.=a1h2j2h6i8a1.\?a1h7i9a1.Aa1i>a1.Ca1i<a1.Ea3i6a3.Ia6.l.F" },
				{ "mustache", { 0x000000, 0xff6c00, 0xffb448, 0xd84800, 0xb42400, 0x922400 },
					".l.l.l.l.l.8a1.5a6.6a6.5a1.3a1b1a1.2a2c4b2a2.2a2c4b2a2.2a1d1a1.2a1b1a1.1a1c6b3d1a2c6b3d1a1.1a1d1a1.2a1b1a2c7b3d2c7b3d2a1d2a1.2a1b2c8b3d1c8b3d2e1d2a1.2"
					"a1b2c4f1c3f1b2d1c5f1c2b1f1b1d2e1d2a1.3a1b2c3f1c2b1f1b1d1b1c5f1c1b2f1d5a1.4a1b4f1b3f1b1d2b4c1b2f1b2d1f1d4a1.4a1b3f1b3f1d4e1b7f1d3f1d3a1.4a1b3f1b1d2f1d3"
					"e2d1b3d3f1d3f1d3a1.4a1b5d4e5d7e1d6a1.4a1b6e7a2e6d7a1.5a4b3e4a2.2a2e3d4a4.:a7.6a7.l.l.l.l.l.l.E" },
				{ "fishing rod|fishing", { 0x000000, 0xffb448, 0xdbdbff, 0x904800, 0x482400, 0xd86c24, 0xd8d8ff, 0x9090b4, 0xff9090, 0xff2424, 0x48486c, 0xb40000, 0x6c0000, 0x242448 },
					".l.l.9a3.Na1b1c2a1.La1b2c2a1.Ka1b2d1c2a1.Ja1b2d1a1c2a1.Ja1b1d1a2c2a1.Ia1b1d1e1a2c2a1.Ha1b1f1e1a1.1a1c2a1.Ga1b1f1e1a1.2a1c2a1.Fa1b1f1e1a1.3a1c2a1.Ea1b1"
					"f1e1a1.4a1c2a1.Da1b2d1a1.5a1c2a1.Ca1b2d1a1.6a1c2a1.Ba1b2d1e1a1.6a1c2a1.Aa1b2d1e1a1.7a1c2a1.@a1b2f1e1a1.8a1c2a1.\?a1b2f1e1a1.9a1c2a1.<a4b1f1e1a1.:a4.;a"
					"1g3h1a1d1a1.;a1i1j1a1.:a1g4h1k1a2.:a1i2j2a1.9a1g3h1k2a1.:a1j1i2j1l1m1a1.8a1h4k1n1a1.:a1j3l1m2a1.8a1k1h1k2n2a1.;a1l2m2a1.8a1b1a1k1n3a1.=a1m2a1.8a1b2f1a"
					"4.\?a2.8a1b2f1d1a1.Ka1b2f1d1e1a1.Ka1b1f1d1e1a1.Ma2e1a1.Pa1.l.1" },
				{ "flower|rose|bouquet|tulip", { 0x000000, 0xffb4ff, 0xff6cb4, 0xd84890, 0xb6246d, 0xb4246c, 0xb66d00, 0xffff6c, 0xffd800, 0xff9000, 0xb46c00, 0x24d848, 0x6cff6c, 0x009024 },
					".^a4.2a4.Ga1b2c1d1a2b2c1d1a1.Ea1b4c1e1b4c1d1a1.Ca1b5e1b5c1d1f1a1.Ba1b4c1e1b4c2d1f1a1.Ba1c2b1c2e1c2b1c2d2f1a1.Aa2c4d1g4c1d2f2a2.\?a1b2e1d3g1h3i1g1f3e1c"
					"1d1a1.=a1b4e1f1g1h4i1j1g1f1e1b1c1d1f1a1.<a1b4c1e1g1h3i2j1g1e1b1c2d1f1a1.<a1c1b2c2g1i1h2i2j1k2g1c2d2f1a1.<a1c4d2g1i3j2k1g1e2d2f2a1.=a1d4f1g1j3k3g1c1d1e"
					"1f2a1.>a1f6g1k4g1b1c1d1e1f2a1.\?a2e4b1g4b2c1d1f1a2.Aa1c1b3c1d2f1e1b1c1d2f1a1.Ba1c4d2f2e1c1d2f2a1.Ba1d5f3e1d2f3a1.Ca1f1d1f4e1d1f4a1.Aa1.3a2f2a1e2a1f2a2"
					".Aa1l1a2.3a3m1n1a3.4a1.>a1l3a2.3a1m1n1a1.5a1l1a1.>a1l4a2.1a1m1n1a1.3a2l2a1.>a1l6a2m1n1a1.2a1l4a1.>a1l8a1n1a3l4a1.@a1l4a3m1n1a1l6a1.Aa4.2a1m1a1l7a1.Ga1"
					"m1n1a7.Ha1m1n1a1.Na1m1n1a1.Na1m1n1a1.Oa2.b" },
				{ "capsule", { 0x000000, 0xff2424, 0xff9090, 0xb40000, 0x6c0000, 0xffff48, 0xffffff, 0xffb400, 0x48486c, 0xd89000, 0x9090b4 },
					".l.ga8.Ia1b1c3b1d2e1a1.Ha1b1c3b1d2e1a1.Ha1b1c3b1d2e1a1.Fa3b1c3b1d2e1a3.Ca1f1g2a8f1h2a1.@a2g9f4h3a2.=a1f1g1i3g3i3f4i3h1j1a1.<a1g2i3g3i3g1f3i3h1j1a1.;a1"
					"g3i3g3i3g1f3i3h1j2a1.9a1f1g3i3g3i3g1f3i3h1j3a1.8a1g4i3g3i3f4i3h1j3a1.7a1f2g3i3g3i3f3h1i3j5a1.6a1f2g3i3g3i3f2h2i3j5a1.6a1f4g1i3g3i3f1h3i3j5a1.6a1f5i3f3"
					"i3h4i3j5a1.6a1h1f4i3f3i3h4i3j5a1.6a1h2f3i3f2h1i3h3j1i3j5a1.7a1h4i3h3i3h1j3i3j4a1.8a1h4i3h3i3j4i3j4a1.9a1h3i3h3i3j4i3j3a1.;a1j2i3j3i3j4i3j2a1.:a3j2i3j3"
					"i3j4i3j2a3.7a1k3a2j@a2k3a1.6a1k5a@k5a1.6a1kJa1.6a1kJa1.6a1kJa1.7aJ.l.<" },
				{ "snow globe", { 0x000000, 0x6cffff, 0xd8ffff, 0x48b4d8, 0xffffff, 0x246c90, 0x24d848, 0xb4b4d8, 0x6c6cb4, 0xd86c24 },
					".aa4.Ka3b4a3.Fa2c6b4a2.Ca1c9b4d1a1.Aa1c:b5d1a1.\?a1c4e2c5b5d2a1.=a1c5e2c5b2e2b1d3a1.;a1c:a2c1b2e2b1d3f1a1.:a1c9a1g2a1b5d3f1a1.9a1c:a1g2a1b5d3f2a1.8a1c"
					"3e2c5a1g2a1b4d4f2a1.8a1c3e2c4a1g4a1b3d4f2a1.7a1b1c9a1g4a1b2d2e2d1f3a1.6a1b2c7a1g5a1b1d3e2f4a1.6a1b4c5a1g6a1d5f4a1.6a1b9a1g6a1d4f5a1.7a1b4e2b1a1g8a1d2f"
					"5a1.8a1b4e2b1a1g8a1d1e2f4a1.8a1d1b6a1g8a1f1e2f4a1.9a1d2b3a1g:a1f5a1.:a1d6a:f6a1.;a1d3e:h4f3a1.=a1d1e9h5i2f1a1.\?a1h1e4h7i4a1.\?a3h7i7a3.=a1j3a2i:a2j3a"
					"1.;a1j6a3f4a3j6a1.:a1j9a4j9a1.:a1jFa1.9a1jHa1.9aH.l.=" },
				{ "sock", { 0x000000, 0xff2424, 0xb4d8ff, 0xdb2424, 0xffffff, 0xff9090, 0xb40000, 0x6c0000, 0x90b4ff, 0x6c90d8 },
					".l.Ba=.Da1b=a1.Ca1b=a1.Ca1b=a1.Ca1b=a1.Ca1b=a1.Da=.Ea1c;a1.Ea1c;a1.Ea1d;a1.Ea1d;a1.Ea1c;a1.Ea1c;a1.Ea1d;a1.Ea1d;a1.Da1e6c1f3b1c1a1.Ca1e6f5b2g1a1.Aa1e7"
					"f5b2g1a1.@a1e7f6b2g1h1a1.=a2f3b1e3c1f5b2g2h1a1.<a1f5b2g1c2b6g2h2a1.<a1f5b2g1c1i1b5g2h3a1.;a1f6b2g1h1i2g5h3a1.<a1f5b2g2h1j2h1g2h5a1.<a1b6g2h2j3a1h4a2.="
					"a1b5g2h3j2a1.1a4.@a1g5h3j1a2.Fa1h1g2h5a1.Ia2h4a2.La4.l.P" },
				{ "disco", { 0x000000, 0xd8d8ff, 0x48486c, 0xd8ffff, 0x494992, 0xffffff, 0x6cffff, 0x48b4d8 },
					".ba2.Oa1b1c1a1.Na1b1c1a1.Na1b1c1a1.Na1b1c1a1.Ma6.Ia3d1e4d1a3.Ea1f6d2e1d1g2a1.Ca1f4e1f2e1d4e1g1a1.Aa1f8e1d2e1d1g1e1g1a1.\?a1eBa1.=a1f6e1f3e1f1d2e1g2e1h"
					"1e1a1.;a1d1f2e1f7e1f1d2e1g3h3a1.:a1f3e1f7e1d3e1g3e1h1e1a1.:a1e5f2e\?a1.9a1d2f5e1f4e1d2g4h1e1h3a1.8a1d2f1e1f3e1f4e1d2g4h5a1.8a1d3e1f3e1f3d1e1d1g3e1h6a1"
					".8a1eHa1.8a1d3e1d3e1d4e1g4h7a1.8a1g1d6e1d2g2e1g3h4e1h3a1.9a1e1g1d4g5e1g1h2e1h3e1h2a1.:a1eFa1.:a1h1g2e1g3e1g2h1e1h3e1h6a1.;a1h1g5e1h3e1h3e1h2e1h1e1a1.="
					"a1e1h1e1h2e1h3e1h8a1.\?a1e@a1.Aa1h4e1h2e1h4e1h1a1.Ca1h8e1h3a1.Ea3h4e1h1a3.Ia6.l.F" },
				{ "potato", { 0x000000, 0xff9048, 0xd86c24, 0xb44800, 0x924900 },
					".l.l.l.:a6.Ja2b5c1a2.Ea3b7c3a1.@a4b6c2b3c3a1.=a2b;c3b1c3d1a1.:a2b=c7d1a1.9a1b\?c4d1c2d2a1.7a1b@c4d1c2d2a1.6a1b8e2b4e2c5d5a1.5a1b9e2b4e2c4d6a1.5a1b@c5d"
					"6a1.4a1b6e2b7c6e2d5a1.4a1b6e2c1b4c7d1e2d4a1.5a1b7c<d8a1.5a1c1b7c:d8a1.6a1c2b6c8d9a1.7a1c9d1c3d5e2d4a1.9a1c9d1e2d5e2d3a1.:a1c:e2d:a1.;a1c9d;a1.=a1d2c2d"
					">a1.\?a1d@a1.Aa2d<a2.Da2d8a2.Ha8.l.l.O" },
				{ "traffic cone|parking", { 0x000000, 0xff6c00, 0xd84800, 0xffffff, 0xffb448, 0xb42400 },
					".l.Ga4.Ma1b4a1.La1b4a1.Ka1b5c1a1.Ja1b5c1a1.Ja1b5c1a1.Ia1b6c2a1.Ha1b6c2a1.Ha1d8a1.Ha1d8a1.Ga1d:a1.Fa1d:a1.Fa1e1b6c3a1.Ea1e2b6c4a1.Da1e2b6c4a1.Da1e2b6c4"
					"a1.Ca1d>a1.Ba1d>a1.Ba1d>a1.Ba1d>a1.Aa1d@a1.@a1e4b6c6a1.@a1e4b6c6a1.\?a1e5b6c6f1a1.:a5e5b6c6f1a5.5a1b5aBb5a1.4a1bLa1.4a1bLa1.4a1bLa1.5aL.l.;" },
				{ "diary|book|novel|library", { 0x000000, 0xb40000, 0xff2424, 0x6d0000, 0xff9090, 0xffff6c, 0xffffd8 },
					".l.Ma5.Ca:b5a1.=a5c9b6a1.<a1d2e2c:b6a1.<a1d2e2c:b6a1.<a1d2e2c:b7a1.;a1d2e2c7a6b4a1.<a1d1e2c2a5f6a1b3a1.<a1d2e1c1a1f;a1b3a1.<a1d2e1c1a1f;a1b3a1.<a1d2e1"
					"c1a1f;a1b3a1.<a1d2e1c1a1f<a1b2a1.<a1d2e1c2a1f5a6b3a1.<a1d2e1c3a5c2b8a1.;a1d2e1c:b8a1.;a1d3c:b8a1.<a1d2c:b8a1.<a1d2c:b8a1.<a1d2c:b8a1.<a1d2c:b8a1.<a1d2"
					"c:b9a1.;a1d2c:b9a1.;a1d2c:b9a1.;a1e1d2c9b6a4.<a1d2c9b1a5g3a1.<a1d2c5a5g8a1.<a1d2a5g>a1.;a1d2g@a3.<a1g;a7.@a1g4a6.Ha4.f" },
				{ "violin|guitar|banjo", { 0x000000, 0x9090d8, 0x48486c, 0x242448, 0xffffdb, 0xffb448, 0xd86c24, 0x904800, 0x482400, 0xffb490, 0x904824, 0xd8906c, 0xb46c48 },
					".l.Ta2.Oa1b2a1.Ma1b2c1d1a1.Ka1b2e1d1a2.Ja1b2e1d1a2.Ja1b2e1d1a2.Ja1b2e1d1a2.Ea4.1a1b2e1d1a2.Da2f2g2a1b2e1d1a2.Da1f5g2h1e1d1a2.Da1f6g2e1h1a2.Ea1f6g1e1h2"
					"a1.4a2.<a4f7e1g1h2i1a1.2a1j1k1a1.9a2f3g2f5e1g1h3i1a1.2a1l1a1.9a1f6g3f1g1e1g1h3i2a1.1a1j1m1a1.8a1f7g4e1g1h3i3a1.1a1j1k1a1.7a1f9b2e1h4i3a1.2a1j1a1.8a1f8"
					"g1b1e1d1h3i4a1.1a1j1m1a1.7a1g1f8g1e1d1a1i6a1.2a1j1k1a1.7a1g1f8e1g2h1i4a2.3a1j1a1.8a1g1f7e1g2h3i2a1.5a1m1a1.8a1g3f3g4h3i3a1.4a1j1k1a1.8a1g9h4i3a1.4a1j1"
					"k1a1.8a1h1g6h5i4a1.4a1l1a1.:a1h1g3h6i4a1.4a1j1k1a1.:a1h8i6a1.4a1j1k1a1.;a1i1h4i7a1.5a1l1a1.=a1i:a1.5a1j1m1a1.>a2i6a2.7a2.Aa6.l.L" },
				{ "glove|high five", { 0x000000, 0xffffff, 0xb4b4d8, 0x6d6d92, 0x6c6cb4 },
					".l.\?a4.2a4.2a3.3a4.;a1b3c1a2b3c1a2b3a1.1a1b3c1a1.9a1b4c1d1b4c1d1b3c2a1b4c1e1a1.8a1b3c2d1b3c2d1b3c1e1a1b3c2e1a1.8a1c4e1d1c4e1d1c3e2a1c4e2a1.8a1d1e4d2e"
					"4d2e4a1d1e4a1.9a1c1d5b1d5b1d4b2d4a1.:a1b3c1d1b3c1d1b3c2d1b3c2e1a1.:a1b3c1d1b3c1d1b3c2d1b3c2e1a1.:a1b3c1d1b7c3d1b3c1e2a1.:a1b3c1b9c3b3c1e2a1.:a1b=c4b2c"
					"1e1a1.:a1e1d1b<c4e1c2e1a1.9a1c3d1b;c5e1c1e1a1.8a1b2c3d1b9c5e2a2.8a1c2b2c3d1b8c5e3a1.7a1e1c3b2c3d1b6c5e4a1.8a1e1c3b2c3d1b3c7e4a1.9a1e1c3b2c2d1c8e6a1.:a"
					"1e1c3b2d1c8e6a1.<a1c4d1c8e7a1.=a1c2d1c6e9a1.\?a3e>a1.Ba@.Aa1b8c5e3a1.@a1b8c5e3a1.@a1b8c5e3a1.\?a1c1b8c5e4a1.>a1b9c5e4a1.>a1b9c6e3a1.\?aB.Z" },
				{ "banana", { 0x000000, 0xff9000, 0x904800, 0xffd800, 0xb46c00, 0xffff6c, 0x6d4900 },
					".l.l.Ca6.Ka1b2c4a1.Ja1b2c4a1.Ja1b2c4a1.Ja1b2c4a1.Ja1b3d3a1.Ja1e1b3d3a1.Ia1e1b3d3f1a1.Ha1e1b4d3f1a1.Ga1e2b3d4f1a2.Fa1e2b3d4f2a2.>a1.5a1e2b4d4f3a1.;a2d1"
					"a1.5a1e2b4d5f2a4.3a4d2b1a1.5a1e3b4d7f3a3d5b2a1.6a1e3b5d>b4a1.7a1e3b6d:b2g3b1a1.8a1e4b@g3a1.:a1e4b@a2.<a1e6b:e2a1.\?a1e>a3.Aa4e7a3.Ha7.l.l.l.l.\\" },
				{ "alarm clock|clock|egg timer|midnight|a.m.|late again", { 0x000000, 0xff9090, 0xff2424, 0xb40000, 0x6c0000, 0xffffff, 0xdb0000, 0xd8d8ff, 0x9090b4, 0x48486c, 0x242448 },
					".l.>a6.:a6.;a1b4c2a1.8a1b4c2a1.9a1b5c2d1a1.6a1b5c2d1a1.7a1b6c2d1e1a6b6c2d1e1a1.6a1b5c2a3b3c3a3b2c2d2e1a1.6a1c6a1b7c4d1a1c2d2e2a1.6a1d1c3d1a1b4a6c3d1a1"
					"d2e3a1.7a1d3a1b3a2f6a2c2d1a1e3a1.9a1e1a1b3a1f:a1c1d2a1e1a1.;a1b3a1f5a2f5a1d3a1.;a1b3a1f6a2f6a1d2e1a1.:a1b2a1f7a2f7a1d1e1a1.:a1b2a1f7a2f7a1d1e1a1.9a1c1"
					"b1a1f8a2f8a1e2a1.8a1c1b1a1f8a2f8a1e2a1.8a1c2a1f8g2f8a1e2a1.8a1c2a1f8g2a3f5a1e2a1.8a1c2a1f:a5f3a1e2a1.8a1c2a1f=a2f3a1e2a1.9a1c2a1f@a1e2a1.:a1d1c1a1f@a1"
					"e2a1.:a1d3a1f>a1e3a1.;a1d3a1f<a1e3a1.<a2d3a1f:a1e3a2.<a1h1a1d3a2f6a2e3a1i1a1.;a1h2j1a1e4a6e4a1i2j1a1.9a1h2i1k1a2e<a2i3j1a1.8a1h2j1k1a1.1a3e6a3.1a1j1i3"
					"a1.8a1h1j1k1a1.5a6.5a1i3a1.9a1k1a1.Ba1i1a1.;a1.Da1.X" },
				{ "compass", { 0x000000, 0xffff48, 0xffffff, 0xffb400, 0xd89000, 0xff2424, 0x24b4ff },
					".ba2.Oa1b2a1.Ma1c2b1d1a1.Ka1c3b1d1e1a1.Ja1b3d1e2a1.Ia3d1e3a3.Fa2c3a1e2a1b2d1a2.Ca1c6a2b4d2a1.Aa1c4a8b1d3a1.\?a1c3a2c8a2d2e1a1.=a1c3a1c:a1c1a1d2e1a1.;a"
					"1c3a1c:a1f1a1c1a1d1e2a1.:a1c2a1c:a1f1a1c3a1e2a1.9a1b1c2a1c9a1f2a1c3a1e3a1.8a1b1c1a1c8a2f3a1c4a1e2a1.8a1b1c1a1c7a1f4a1c5a1e2a1.7a1b3a1c6a1g1a1f3a1c5a1e"
					"3a1.6a1b3a1c6a1g2a1f2a1c5a1e3a1.6a1d1b2a1c6a1g3a2c6a1e3a1.6a1d1b2a1c5a1g5a1c6a1e3a1.7a1d1b1a1c5a1g4a1c7a1e2a1.8a1d2a1c4a1g4a1c8a1e2a1.8a1d3a1c3a1g2a2c"
					"8a1e3a1.9a1d2a1c3a1g1a1c:a1e2a1.:a1e1d2a1c1a1g1a1c:a1e3a1.;a1e3a1c1a1c:a1e3a1.=a1e3a2c8a2e3a1.\?a1e4a8e4a1.Aa1e>a1.Ca2e:a2.Fa3e4a3.Ka4.a" },
				{ "stuffed chao|chao", { 0x000000, 0xffff6c, 0xffd800, 0xff9000, 0xb46c00, 0xd8ffff, 0x6cffff, 0x48b4d8, 0xffffff, 0xb4b4d8, 0x246c90, 0x6c6cb4, 0xff6cb4, 0x002449 },
					".aa4.Ma1b2c2a1.Ka1c1b2c1d1e1a1.Ja1c3d1e2a1.Ka1d2e2a1.Ka1f1a1e2a1f1a1.Ha2f3a2g2f1a2.Ea1f8g3h1a1.Ca1f9g3h2a1.Aa1f3a3f4a3g1h2a1.\?a1f3a1i2j1a1f2a1i2j1a1h"
					"2k1a1.>a1f3a1i2j1l1a2i3j1a1h2k1a1.>a1f2a1i3j1l1a2i3j1l1a1h1k1a1.=a1g2f1a1j1i1a2l1a2j1a2l2a1k3a1.8a1.3a1g4a1j1a2l1a2l1a2l1a1k4a1.3a1.3a1m1a2.2a1g3a1l3a"
					"1g2a1l3a1k3a1.2a2m1a1.3a1m2a3g4a3g1h3a3k4a3m2a1.4a1m4a1h2g3h2n4h1k6a1m4a1.4a1m5a1h6n4k6a1m5a1.5a1m3a1.1a1h6k8a1.1a1m3a1.6a1m2a1.2a1g1k=a1.1a1m3a1.6a1m"
					"2a1.2a1f4k6h3k1a1.2a1m2a1.7a2.3a1g1f6g3h2k2a1.3a2.=a1g3f2g4h3k2a1.Ba1g8h3k3a1.Ba1h1g5h4k4a1.Ca1h8k4a1.Ea1h5k5a1.Ga1k8a1.Ia1k6a1.Ka6.l.F" },
				{ "trumpet|tuba", { 0x000000, 0xffffff, 0xb4b4d8, 0xffff48, 0xd89000, 0xffb400, 0x924900 },
					".l.l.l.l.Za2.2a2.2a2.Ga1b1c1a2b1c1a2b1c1a1.9a1.<a1b1c1a2b1c1a2b1c1a1.8a1d1a1.;a1b1c1a2b1c1a2b1c1a1.6a2b2a1.;a1b1c1a2b1c1a2b1c1a1.4a2d1b3a1.:a2b1c1a2b1"
					"c1a2b1c1a1.3a1d1b5a1.5a3.1a1b1a1b1c1a2b1c1a2b1c1a1.1a2b7a1.4a1b1d1e1a1b2a1b1c1a2b1c1a2b1c1a2b9a1.4a1b2f1a1b2a1b1c1a2b1c1a2b1c1a1b1g1b8a1.3a1d1b1d1f1a1"
					"d3a2b2a2b1g1a2d2g1b2d6a1.3a1f1d1f1e1a1d2g1f8g1d4g1d7a1.4a1f1e2a1d2g1e8g1d4g1f7a1.4a1e3a1d2a:d4g1e3f4a1.5a3d3a1.8a1d4a1e6f1a1.7a1d4a1.6a1d4a1.1a1e6a1.7"
					"a1f5a6f5a1.2a2e4a1.8a1f>a1.5a2e2a1.9a1f<a1.8a1e1a1.:a1f:a1.:a1.<a4f2a4.La2.l.l.l.9" },
				{ "rubber duck|duck", { 0x000000, 0xffff6c, 0xffd800, 0xff9000, 0xb46c00, 0xff6c00, 0xb66d00 },
					".l.l.Ia6.Ja2b3c3a2.Ga1b6c3d1a1.Ea1b7c4d1a1.Ca1b9c3d1e1a1.Ba1b4a2b2c3d3a1.Aa1c1b3a4b1c3d3e1a1.@a1c1a1b2a4b1c3d2e2a1.@a2f1a1b2a2b1c3d3e2a1.:a1.4a1f3a1b3"
					"c4d3e3a1.9a1c1a1.2a1f4a1c6d4e3a4.6a1c1a1.2a1f4a1c4d5e4c4a2.3a1c1a1.4a1f3a1c2d6e4b1c5d1a2.1a1c1a1.5a2f1a1d6e5g6c1d3a1c2a1.7a1e1d4e5g2b4c2g2d3c2a1.7a1b1"
					"e8g1b6c2d2g1d1c3a1.7a1b3e5g1b7c2d2e1g1c3a1.6a1c1b8g1b6c2d3e1g1e1c2a1.6a1c2b7g1c7d3e2g1e1c1e1a1.6a1c5b4g1d1c4d3e4g1e1c1e1a1.6a1c:g1d5e5g1e4a1.7a1c:g2e6"
					"g2e4a1.8a1d2c6d4g6e6a1.9a1d=e9a1.;a1d9e;a1.=a2e@a2.@a2e<a2.Da<.l.B" },
				{ "trophy|medal|first place|won", { 0x000000, 0xffff48, 0xffffff, 0xffb400, 0xd89000, 0xffffd8, 0xd86c24 },
					".^a:.Ea3b:a3.@a2b1a>b1a2.<a2b1a2c=b1a2b1a2.9a1b2a1c\?b3a1b2a1.7a1b3a1c<b6a1b3a1.5a1b4a3b>a3b4a1.4a1b4a1d1b1a>e2a1b4a1.4a1b4a1d1b6d4e7a1b4a1.4a1b4a1d3b"
					"1d4f2d1e7a1b4a1.4a1b5a1d7f2e7a1b5a1.4a1b5a1d5f6e5a1b5a1.5a1b4a1e1d5f4e6a1b4a1.7a1b4a1e1d3e1f4e5a1b4a1.9a2b2a1e5f1e2f1e5a1b2a2.<a2b1a1e<a1b1a2.@a2e<a2."
					"Da1e:a1.Ga1e8a1.Ia2e4a2.Ka6.La1b1c1d1e1a1.La1b1c1d1e1a1.La1b1c1d1e1a1.La1b1c1d1e1a1.Ia4b1c1d1e1a4.Ea1g4a4g4a1.Ca1g>a1.Ba1g>a1.Aa1g@a1.Aa@.l.A" },
				{ "cactus", { 0x000000, 0x6cff6c, 0xff6db6, 0x009024, 0x24d848, 0x004800, 0xff6c00 },
					".l.ha6.Ka1b1c4d1a1.Ia1b3c2e2d1a1.Ha1b5e1d2a1.Ha1b4e2d1f1a1.3a4.Aa1e5d2f1a1.2a1b2e1d1a1.9a4.3a1e3d3f2a1.2a1b2e1d1a1.8a1b2e1d1a1.2a1d5f3a1.2a1b2e1d1a1.8"
					"a1b2e1d1a1.2a1b1f7a1.1a2b2e1d1a1.8a1b2e1d1a1.2a1b4e2d1f1a2b1a1b2e1d1a1.8a1b2e1d1a1.2a1b4e2d1f1a1b3a4.9a1b2e1d1a2.1a1b4e2d1f1b4e1d1f1a1.9a1b2e1d1a1e1a2"
					"b4e2d1f1b2e1d2f2a1.:a4b1e3b4e2d1f2e1d1f2a2.;a1d2e3b1e1b4e2d1f2d1f2a1.>a1d3e3b4e2d1f3a2.@a2d3e1b4e2d1f2a1.Da2d1e1b4e2d1f2a1.Fa1e1b4e2d1f2a1.Fa1e1b4e2d1"
					"f2a1.Ea2e1b4e2d1f2a2.Ca1g>a1.Ba1g>a1.Ca1g<a1.Da1g<a1.Da1g<a1.Da1g<a1.Ea1g:a1.Ga:.l.D" },
				{ "scarf|knit|knitting|knitted", { 0x000000, 0xff9090, 0xff2424, 0xb40000, 0x9090d8, 0x48486c, 0x242448, 0x6c0000, 0xffdb24 },
					".l.Ca:.Ea3b6c4a3.@a2b:c5d1a2.=a1b8e2f2c5d3a1.;a1b5e7f3g2c1d3h1a1.9a1b5e8f3g2a1d3h2a1.8a1b4f3e4f3g3a3d2h2a1.7a1c2b4f6g4a4d2h4a1.6a1c6b2g4a6d3h5a1.7a1c="
					"d6a4h1a1.8a1d1c9d5a4c4a2.9a1d=a1c8a1.;a1h1d9h2a1c8a1.<a2h:a1c8a1.>a3h7a1c9a1.@a8c1i8a1.Ga1c1i8a1.Ga1c9a1.Ga1c9a1.Ga1c9a1.Ha1c8a1.Ha1i8a1.Ha1i8a1.Ha1c9"
					"a1.Ga1c9a1.Ga1c9a1.Ga1c9a1.Ga1c4a5.Ia4.l.d" },
				{ "robot arm", { 0x000000, 0xffff6c, 0xffd800, 0xd8d8ff, 0x9090b4, 0xff9090, 0x48486c, 0x242448, 0xff2424, 0x6c0000, 0xb40000 },
					".ia1.Na3b1a1.La1b4a1.Ka1b5a1.Ka1b5a1.Ka1b5a1.Ka1b5a1.La1b4a1.1a3.Ha1b3a1.1a1c3a3.Ea1b2a1.1a1c7a1.Ba3b1a3c8a1.\?a3d3a1e1a2c7a1.>a2f1a1d4e1g1a1c8a1.=a1f"
					"2a1d4e1g1h2a4c4a1.<a1f2a1d4e1g1h2a1.4a4.=a1f2a1d3e1g1h2a1.Ea1i1f3a1e2g1h2a1.Fa1i4a1g2h1a3.Fa2i4a1h1a1j1a1.Fa1d1a1k5a1j2a1.Ea1d3a1j6a1.Fa1d3e1a2j2a2.Fa"
					"1d4e1g1h1a2.Ga1d4e1g1h2a1.Ga1d4e1g2h1a1.Ga1d4e2g1h2a1.Ga1d4e1g1h2a1.Ha1d3e1g2h1a1.Ja1d1e1g2h2a1.Ka2g1h2a1.Na1h1a1.Pa1.k" },
				{ "spoon|fork", { 0x000000, 0xffffff, 0xffff48, 0xffb400, 0xd89000, 0xffb448, 0x904800, 0xd86c24 },
					".l.La6.Ka1b3c2d1a1.Ia1b5c2d1a1.Ga1b4e2f1c1d1e1a1.Ea1b4e3f2d1e2a1.Da1b3e4f2g1e2a1.Da1b3e4f1h2e2a1.Da1c1b2e3f2h1g1e2a1.Da1c3f4h2g1e2a1.Da1c3f3h2g2e2a1.D"
					"a1d3h4g3e2a1.Da1e1d3h1g4e3a1.Ea1e4g3e3a1.Fa1b1e8a1.Fa1b2d1e6a1.Fa1b2d1e1a6.Fa1b2d1e1a1.Ka1b2d1e1a1.Ka1b2c1e2a1.Ja1b2c1e2a1.Ja1b2c1e2a1.Ja1b2c1d1e1a1.J"
					"a1b3d1e1a1.Ja1b3d1e1a1.Ja1b3d1e2a1.Ia1b3d1e2a1.Ia1b3c1e2a1.Ka1b1c1d1e1a1.Ma2e1a1.Pa1.l.Q" },
				{ "chemical|experiment|potion|explosion|exploded|explode", { 0x000000, 0xffffff, 0xb4d8ff, 0x90b4ff, 0x90d800, 0x48b400, 0xdbff6d, 0xb4ff6c, 0x246c00 },
					".l.Da:.Ga1b:a1.Fa1b:a1.Fa1b:a1.Ga:.Ia1c6a1.Ja1c6a1.Ja1c6a1.Ja1c6a1.Ja1c6a1.Ja1c6a1.Ja1c6a1.Ja1c6a1.Ia1c8a1.Ha1c8a1.Ga1c:a1.Ea1b1c:d1a1.Da1b1c:d1a1.Ca1"
					"b1e8f4d1a1.Ba1b1e7g2f3d1a1.Aa1b1h1e1g2e4g2f4d1a1.\?a1b2h1g4e4f5d2a1.>a1b1h2g4e4f6d1a1.=a1b1h3e1g2e5f1g2f4d1a1.<a1b1h3e8g4f3d1a1.;a1b1h4e8g4f4d1a1.9a1b"
					"2h4e8f1g2f5d2a1.8a1b1h5e8f8i1d1a1.7a1b8c:d8a1.7aJ.l.<" },
				{ "plush|teddy|pillow|blanket", { 0x000000, 0xffffff, 0xb4d8ff, 0x90b4ff, 0x6d92ff },
					".l.l.l.La2.Fa2.7a1b2a4.=a5c2a1.6a1b6a5.4a4c7a1.6a1b8c3a4c;a1.7a1b6cBa1.8a1b5cCa1.8a1b4cCd1a1.8a1b3c2e2c:e2c3d2a1.8a1b2c3e2c:e2c2d3a1.9a1cCd3a1.:a1c:e2"
					"c6d4a1.:a1c:e2c5d5a1.:a1c@d6a1.:a1c\?d7a1.:a1c>d8a1.9a1c5e2c7d3e2d5a1.8a1c5e2c6d4e2d5a1.8a1c<d<a1.8a1c;d=a1.8a1c:d>a1.7a1c:d1a4d;a1.6a1c6a5.4a4d7a1.6a"
					"1c2a4.=a5d2a1.7a2.Fa2.l.l.D" },
				{ "mushroom", { 0x000000, 0xff9090, 0xff2424, 0xb40000, 0xffffff, 0xb4b4d8, 0x6c6cb4, 0x6c0000, 0xffd8b4, 0xffffd8, 0xffb490, 0xd8906c },
					".l.ga8.Ga3b4c4a3.Ba2b9c4d1a2.\?a1b8e3f1c4d2a1.=a1b8e4f1g1c4d2a1.;a1b9e3f2g1c4d3a1.9a1b:f4g2c4d3h1a1.8a1b3e3f1b4g4c5d4a1.7a1b3e4f1g1b6c4e3f1d2h1a1.6a1b"
					"3f4g2b6c3e4f1g1h2a1.5a1c1b4f2g2b4e1f1c4f4g2h3a1.4a1c1b;e2f1g1c4f1g3d1h3a1.4a1c2b:f3g1c3d5h4a1.4a1c4b7c2g2c3d6h4a1.4a1cAd6h5a1.4a1c\?d7h6a1.5aL.>a1i1j4"
					"i2k2l1a1.Fa1i1j4i2k2l1a1.Fa1j5i2k2l1a1.Fa1j5i2k2l1a1.Fa1j5i2k2l1a1.Fa1j5i2k2l1a1.Ea1i1j5i2k2l2a1.Da1i1j5i2k2l2a1.Da1i1j5i2k2l2a1.Da1i1j5i2k2l2a1.Da1i1"
					"j5i2k2l2a1.Ea<.l.C" },
				{ "television|tv|telly", { 0x000000, 0x48486c, 0x9090b4, 0xd8d8ff, 0x242448, 0xd86c24, 0xd8ffff, 0xffdb24, 0x904800 },
					".[a3.:a3.Aa1b1c1b1a1.8a1d2e1a1.Aa1b1c1a1.8a1d1e1a1.Ca1c2a1.6a1d1e1a1.Ea1c2a1.4a1d1b1a1.Ga1c2a1.2a1d1b1a1.Ia1c2a2d1b1a1.@aL.5a1fLa1.4a1fLa1.4a1f3aBf7a1"
					".4a1f2a1gBa1f6a1.4a1f2a1gBa1f1h3f2a1.4a1f2a1gBa1f1h3f2a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f1h3f2a1.4a1f2a1gBa1f1h3f2a1.4a1f2"
					"a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f2a1gBa1f6a1.4a1f3aBf7a1.4a1fLa1.4a1fLa1.5a4i4a<i4a4.9a1i3a1.;a1i4a1.<a1"
					"i3a1.<a1i3a1.=a3.>a3.Y" },
				{ "window|door", { 0x000000, 0xd86c24, 0x904800, 0xffdb24 },
					".l.>aF.;a1bFa1.:a1bFa1.:a1b3a7b2a7b3a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2"
					"c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b3a7b2a7b3a1.:a1bCd1b2a1.:a1b3a7b2a6d3b1a1.:a1b2a1c7a2c6d3b1a1.:a1b2a1c7a2c7d1"
					"b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b2a1c7a2c7a1b2a1.:a1b3"
					"a7b2a7b3a1.:a1bFa1.:a1bFa1.:a1bFa1.;aF.l.>" },
				{ "bill|invoice|taxes|receipt|money", { 0x000000, 0xffffff, 0x6d6d92, 0xdb0000 },
					".l.\?aD.=a1bDa1.<a1bDa1.<a1bDa1.<a1bDa1.<a1b3c>b3a1.<a1b3c>b3a1.<a1bDa1.<a1bDa1.<a1b3c9b8a1.<a1b3c9b8a1.<a1bDa1.<a1bDa1.<a1b3c<b5a1.<a1b3c<b5a1.<a1bDa"
					"1.<a1bDa1.<a1bDa1.<a1bDa1.<a1b2d@b2a1.<a1b2d@b2a1.<a1bDa1.<a1bDa1.<a1bDa1.<a1bDa1.<a1bDa1.<a1b2a3b4a2b4a3b2a1.<a1b1a1.3a1b1a2.2a2b1a1.3a1b1a1.=a1.5a1."
					"6a1.5a1.l.a" },
			};
			const int NUM_ITEMS = (int)(sizeof(ITEMS) / sizeof(ITEMS[0]));

			// How long the longest one of the words is that's in there
			int getLongest(const std::string& text, const char* words)
			{
				int longest = 0;
				const auto isLetter = [&](size_t at)  { return at < text.size() && std::isalnum((unsigned char)text[at]); };
				while (*words != 0)
				{
					const char* end = std::strchr(words, '|');
					const std::string word = (nullptr != end) ? std::string(words, end) : std::string(words);
					for (size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1))
					{
						size_t after = at + word.size();
						if (after < text.size() && text[after] == 'e' && after + 1 < text.size() && text[after + 1] == 's')
							after += 2;
						else if (after < text.size() && text[after] == 's')
							++after;
						if ((at == 0 || !isLetter(at - 1)) && !isLetter(after) && (int)word.size() > longest)
							longest = (int)word.size();
					}
					if (nullptr == end)
						break;
					words = end + 1;
				}
				return longest;
			}

			std::string getLower(std::string text)
			{
				for (char& c : text)
					c = (char)std::tolower((unsigned char)c);
				return text;
			}
		}

		int getNumItems()
		{
			return NUM_ITEMS;
		}

		bool hasWord(const std::string& text, const char* words)
		{
			return getLongest(getLower(text), words) > 0;
		}

		int findItem(const std::string& text)
		{
			const std::string lower = getLower(text);
			int best = -1;
			int longest = 0;
			for (int k = 0; k < NUM_ITEMS; ++k)
			{
				const int length = getLongest(lower, ITEMS[k].mWords);
				if (length > longest)
				{
					longest = length;
					best = k;
				}
			}
			return best;
		}

		void paintItem(uint32_t* outPixels, int item)
		{
			int at = 0;
			for (const char* run = ITEMS[item].mRuns; run[0] != 0 && run[1] != 0; run += 2)
			{
				const uint32_t color = (run[0] == '.') ? 0 : ITEMS[item].mColors[run[0] - 'a'];
				for (int k = run[1] - '0'; k > 0 && at < ITEM_SIZE * ITEM_SIZE; --k, ++at)
					outPixels[at] = (run[0] == '.') ? 0 : (0xff000000 | ((color & 0xff) << 16) | (color & 0xff00) | (color >> 16));
			}
		}
	}
}

#endif
