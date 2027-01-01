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
				{ 0x000000, 0x000048, 0x002400, 0x002490, 0x0048d8, 0x006c00, 0x0090fc, 0x00b400, 0x240048, 0x242448, 0x24fc24, 0x480000, 0x480090, 0x482400, 0x48486c, 0x48d8fc, 0x6c2400, 0x6c48d8, 0x6c6c90, 0x900000, 0x902400, 0x9090d8, 0xb46c00, 0xb490fc, 0xd80000, 0xd84800, 0xfc4800, 0xfc9000, 0xfcd800, 0xfcd8fc, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x480000, 0x48486c, 0x6c2400, 0x6c6c90, 0x900000, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x240000, 0x242448, 0x480000, 0x48486c, 0x6c2400, 0x6c6c90, 0x900000, 0x9090d8, 0xb44800, 0xb46c00, 0xb4b4d8, 0xd80000, 0xd86c00, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcd890, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x480000, 0x48486c, 0x6c2400, 0x6c6c90, 0x900000, 0x9090b4, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xd8d8fc, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x0048d8, 0x0090fc, 0x242448, 0x480000, 0x48486c, 0x48d8fc, 0x6c2400, 0x6c6c90, 0x900000, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x242448, 0x480000, 0x48486c, 0x6c2400, 0x6c6c90, 0x900000, 0x902400, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xd84800, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000024, 0x242448, 0x480000, 0x48486c, 0x484890, 0x6c2400, 0x6c6c90, 0x900000, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xd8d8fc, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x240048, 0x482490, 0x484848, 0x6c2400, 0x6c48d8, 0x6c6c6c, 0x900000, 0x904824, 0x909090, 0xb46c00, 0xb46c48, 0xb4b4b4, 0xd80000, 0xd8b46c, 0xd8d8d8, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcd890, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x004848, 0x244890, 0x24906c, 0x480000, 0x4890d8, 0x6cb4fc, 0x6cd8b4, 0x904800, 0xb4d8fc, 0xd8fcfc, 0xfcfcfc },
				{ 0x002424, 0x004848, 0x006c48, 0x242448, 0x24906c, 0x480000, 0x48486c, 0x6c6c90, 0x6cd8b4, 0x900000, 0x9090d8, 0xb4b4d8, 0xb4d8fc, 0xd80000, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x004890, 0x0048d8, 0x006c24, 0x0090fc, 0x00b46c, 0x480090, 0x4890d8, 0x48d8fc, 0x48fc90, 0x6c6c90, 0x6cb4fc, 0x900000, 0x9024d8, 0x9090d8, 0xb46c00, 0xb490fc, 0xb4b4d8, 0xb4d8fc, 0xb4fcfc, 0xd80000, 0xd848fc, 0xd8fcd8, 0xd8fcfc, 0xfc4800, 0xfc9000, 0xfcb4fc, 0xfcd800, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x0048d8, 0x0090fc, 0x242448, 0x244890, 0x48486c, 0x4890d8, 0x48d8fc, 0x6c2400, 0x6c6c90, 0x6cb4fc, 0x900000, 0x902400, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xb4d8fc, 0xd80000, 0xd84800, 0xd8fcfc, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x0048d8, 0x0090fc, 0x242448, 0x480000, 0x48486c, 0x48d8fc, 0x6c2400, 0x6c6c90, 0x900000, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x480000, 0x6c2400, 0x900000, 0xb46c00, 0xd80000, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8 },
				{ 0x000000, 0x240000, 0x242448, 0x480000, 0x482400, 0x48486c, 0x6c2400, 0x6c4800, 0x6c6c90, 0x900000, 0x9090d8, 0xb46c00, 0xb46c24, 0xb4b4d8, 0xd80000, 0xd8906c, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x0048d8, 0x0090fc, 0x240000, 0x480000, 0x482400, 0x48d8fc, 0x6c2400, 0x6c4800, 0x900000, 0xb46c00, 0xb46c24, 0xd80000, 0xd8906c, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcd8 },
				{ 0x000000, 0x002400, 0x004800, 0x004900, 0x006d00, 0x009200, 0x240000, 0x240048, 0x242448, 0x24db24, 0x48246d, 0x48486d, 0x490092, 0x6d2400, 0x6d4800, 0x6d4824, 0x6d6d6d, 0x6d6d92, 0xb649ff, 0xb6b6db, 0xdb4900, 0xdb9249, 0xff9200, 0xffdb92, 0xffff00, 0xffffff },
				{ 0x000000, 0x002400, 0x004800, 0x004900, 0x009200, 0x240000, 0x240048, 0x242448, 0x48246d, 0x48486d, 0x490092, 0x6d2400, 0x6d4800, 0x6d4824, 0x6d6d6d, 0x6d6d92, 0xb649ff, 0xb6b6db, 0xdb4900, 0xdb9249, 0xff9200, 0xffdb92, 0xffffff },
				{ 0x000000, 0x002400, 0x004800, 0x004900, 0x006d00, 0x009200, 0x240000, 0x240048, 0x24db24, 0x48246d, 0x490092, 0x6d2400, 0x6d4800, 0x6d4824, 0x6d6d92, 0xb649ff, 0xb6b6db, 0xdb4900, 0xdb9249, 0xff9200, 0xffdb92, 0xffffff },
				{ 0x000000, 0x002490, 0x0048d8, 0x006c00, 0x0090fc, 0x00b400, 0x242448, 0x24fc24, 0x480000, 0x48486c, 0x48d8fc, 0x6c2400, 0x6c6c90, 0x900000, 0x9090b4, 0x9090d8, 0x90fc90, 0xb46c00, 0xb4b4d8, 0xd80000, 0xd8d8fc, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x0048d8, 0x0090fc, 0x242448, 0x480000, 0x480090, 0x48486c, 0x48d8fc, 0x6c2400, 0x6c6c90, 0x900000, 0x904824, 0x9090d8, 0xb44800, 0xb46c00, 0xb46c48, 0xb490fc, 0xd80000, 0xd86c24, 0xd8906c, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcb46c, 0xfcb490, 0xfcd800, 0xfcd8d8, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
				{ 0x000000, 0x000048, 0x002490, 0x0048d8, 0x0090fc, 0x242448, 0x480000, 0x48486c, 0x48d8fc, 0x6c2400, 0x6c6c90, 0x900000, 0x9090d8, 0xb46c00, 0xb4b4d8, 0xd80000, 0xfc4800, 0xfc9000, 0xfcb400, 0xfcd800, 0xfcfcb4, 0xfcfcd8, 0xfcfcfc },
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
				{ 0, 28, 48, 14, 48,
				  ".2B4E4B5A8y3.3A5B4A5y8t4.A5F6A4y8t5A6B4A5y8t5A6B4A5y8t5A6B4A5y8t5y6A4y5t8l5.l26.11ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.1"
				  "4a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26.2a26.3t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A2l4y2t5l2.4t"
				  "2y3A2B2A2l5yt5l2.4t2y3A2B2A2ly2l2yt5l2.4t2y3A2B2A2ly3lyt5l2.4t2y3A2B2A2ly5t5l2.4t2y3A2B2l3y5t5l2.4t2y3A2BlBl2y5t5l2.4t2y3A2B2l2Ay5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2"
				  "A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 48, 14, 48,
				  ".2E4F4E5C8B3.3C5E4C5B8w4.C5F6C4B8w5C6E4C5B8w5C6E4C5B8w5C6E4C5B8w5B6C4B5w8n5.n26.11ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.1"
				  "4a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26.2a26.3w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C2n4B2w5n2.4w"
				  "2B3C2E2C2n5Bw5n2.4w2B3C2E2C2nB2n2Bw5n2.4w2B3C2E2C2nB3nBw5n2.4w2B3C2E2C2nB5w5n2.4w2B3C2E2n3B5w5n2.4w2B3C2EnEn2B5w5n2.4w2B3C2E2n2CB5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2"
				  "C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 48, 14, 48,
				  ".2p4E4p5k8h3.3k5p4k5h8f4.k5F6k4h8f5k6p4k5h8f5k6p4k5h8f5k6p4k5h8f5h6k4h5f8c5.c26.11ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.1"
				  "4a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26.2a26.3f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k2c4h2f5c2.4f"
				  "2h3k2p2k2c5hf5c2.4f2h3k2p2k2ch2c2hf5c2.4f2h3k2p2k2ch3chf5c2.4f2h3k2p2k2ch5f5c2.4f2h3k2p2c3h5f5c2.4f2h3k2pcpc2h5f5c2.4f2h3k2p2c2kh5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2"
				  "k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 48, 14, 48,
				  ".2p4F4p5g8e3.3g5p4g5e8d4.g5F6g4e8d5g6p4g5e8d5g6p4g5e8d5g6p4g5e8d5e6g4e5d8b5.b26.11ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.1"
				  "4a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26.2a26.3d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g2b4e2d5b2.4d"
				  "2e3g2p2g2b5ed5b2.4d2e3g2p2g2be2b2ed5b2.4d2e3g2p2g2be3bed5b2.4d2e3g2p2g2be5d5b2.4d2e3g2p2b3e5d5b2.4d2e3g2pbpb2e5d5b2.4d2e3g2p2b2ge5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2"
				  "g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 48, 14, 48,
				  ".2D4F4D5x8r3.3x5D4x5r8m4.x5F6x4r8m5x6D4x5r8m5x6D4x5r8m5x6D4x5r8m5r6x4r5m8i5.i26.11ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.1"
				  "4a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26.2a26.3m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x2i4r2m5i2.4m"
				  "2r3x2D2x2i5rm5i2.4m2r3x2D2x2ir2i2rm5i2.4m2r3x2D2x2ir3irm5i2.4m2r3x2D2x2ir5m5i2.4m2r3x2D2i3r5m5i2.4m2r3x2DiDi2r5m5i2.4m2r3x2D2i2xr5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2"
				  "x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 48, 14, 48,
				  ".2C4E4C5B8z3.3B5C4B5z8u4.B5F6B4z8u5B6C4B5z8u5B6C4B5z8u5B6C4B5z8u5z6B4z5u8l5.l26.11ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.1"
				  "4a3j8a3.17ovFxvsoj.17josxFxv3s2o2j.14a3j8a3.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26.2a26.3u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B2l4z2u5l2.4u"
				  "2z3B2C2B2l5zu5l2.4u2z3B2C2B2lz2l2zu5l2.4u2z3B2C2B2lz3lzu5l2.4u2z3B2C2B2lz5u5l2.4u2z3B2C2l3z5u5l2.4u2z3B2ClCl2z5u5l2.4u2z3B2C2l2Bz5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2"
				  "B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 38, 14, 38,
				  ".2B4E4B5A8y3.3A5B4A5y8t4.A5F6A4y8t5A6B4A5y8t5A6B4A5y8t5A6B4A5y8t5y6A4y5t8l5.l26.11ovFxvsoj.17josxFxv3s2o2j.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26."
				  "2a26.3t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A2l4y2t5l2.4t2y3A2B2A2l5yt5l2.4t2y3A2B2A2ly2l2yt5l2.4t2y3A2B2A2ly3lyt5l2.4t2y3A2B2A2ly5t5l2.4t2y3A2B2l3y5t5l2.4t2y3A2BlBl2y5t5l2.4"
				  "t2y3A2B2l2Ay5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.4t2y3A2B2A3y5t5l2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3"
				  ".2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 38, 14, 38,
				  ".2E4F4E5C8B3.3C5E4C5B8w4.C5F6C4B8w5C6E4C5B8w5C6E4C5B8w5C6E4C5B8w5B6C4B5w8n5.n26.11ovFxvsoj.17josxFxv3s2o2j.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26."
				  "2a26.3w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C2n4B2w5n2.4w2B3C2E2C2n5Bw5n2.4w2B3C2E2C2nB2n2Bw5n2.4w2B3C2E2C2nB3nBw5n2.4w2B3C2E2C2nB5w5n2.4w2B3C2E2n3B5w5n2.4w2B3C2EnEn2B5w5n2.4"
				  "w2B3C2E2n2CB5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.4w2B3C2E2C3B5w5n2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3"
				  ".2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 38, 14, 38,
				  ".2p4E4p5k8h3.3k5p4k5h8f4.k5F6k4h8f5k6p4k5h8f5k6p4k5h8f5k6p4k5h8f5h6k4h5f8c5.c26.11ovFxvsoj.17josxFxv3s2o2j.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26."
				  "2a26.3f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k2c4h2f5c2.4f2h3k2p2k2c5hf5c2.4f2h3k2p2k2ch2c2hf5c2.4f2h3k2p2k2ch3chf5c2.4f2h3k2p2k2ch5f5c2.4f2h3k2p2c3h5f5c2.4f2h3k2pcpc2h5f5c2.4"
				  "f2h3k2p2c2kh5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.4f2h3k2p2k3h5f5c2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3"
				  ".2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 38, 14, 38,
				  ".2p4F4p5g8e3.3g5p4g5e8d4.g5F6g4e8d5g6p4g5e8d5g6p4g5e8d5g6p4g5e8d5e6g4e5d8b5.b26.11ovFxvsoj.17josxFxv3s2o2j.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26."
				  "2a26.3d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g2b4e2d5b2.4d2e3g2p2g2b5ed5b2.4d2e3g2p2g2be2b2ed5b2.4d2e3g2p2g2be3bed5b2.4d2e3g2p2g2be5d5b2.4d2e3g2p2b3e5d5b2.4d2e3g2pbpb2e5d5b2.4"
				  "d2e3g2p2b2ge5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.4d2e3g2p2g3e5d5b2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3"
				  ".2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 38, 14, 38,
				  ".2D4F4D5x8r3.3x5D4x5r8m4.x5F6x4r8m5x6D4x5r8m5x6D4x5r8m5x6D4x5r8m5r6x4r5m8i5.i26.11ovFxvsoj.17josxFxv3s2o2j.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26."
				  "2a26.3m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x2i4r2m5i2.4m2r3x2D2x2i5rm5i2.4m2r3x2D2x2ir2i2rm5i2.4m2r3x2D2x2ir3irm5i2.4m2r3x2D2x2ir5m5i2.4m2r3x2D2i3r5m5i2.4m2r3x2DiDi2r5m5i2.4"
				  "m2r3x2D2i2xr5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.4m2r3x2D2x3r5m5i2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3"
				  ".2w3B3C2E2C3B5w5q3.2q26." },
				{ 0, 28, 38, 14, 38,
				  ".2C4E4C5B8z3.3B5C4B5z8u4.B5F6B4z8u5B6C4B5z8u5B6C4B5z8u5B6C4B5z8u5z6B4z5u8l5.l26.11ovFxvsoj.17josxFxv3s2o2j.8B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3.2q26."
				  "2a26.3u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B2l4z2u5l2.4u2z3B2C2B2l5zu5l2.4u2z3B2C2B2lz2l2zu5l2.4u2z3B2C2B2lz3lzu5l2.4u2z3B2C2B2lz5u5l2.4u2z3B2C2l3z5u5l2.4u2z3B2ClCl2z5u5l2.4"
				  "u2z3B2C2l2Bz5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.4u2z3B2C2B3z5u5l2.3a26.2B3C3E7C5B5w3.2w3B3C2E2C3B5w5q3.2w3B3C2E2C3B5w5q3"
				  ".2w3B3C2E2C3B5w5q3.2q26." },
				{ 1, 76, 55, 38, 55,
				  ".37mk2.72momkj.70km3kjb.69k5jb.67n2jk3jfblh.63n2p3j3f2l2h3.45p5n7l4n6b3l3h3dh14.23p7n3l2n8l4n6l5h3dl2h19.12p3n3p2n2p3n8l4nl11h4d2h25.5p3ln4ln2p7l3n8l9h5d3l6h22.p3l6n5p3n2pn11h10d5l"
				  "8h22d3l4hln6p2n2p3n11h4d7l12h17d3.d3l5hn7p2n3p2n13d3l14h3lh14d3.5d3l7n5p6nl3n9l4p3l2h4l8h10d3.12d4h2l4hlp7n13l4p2l10hdh3d7.23d5l2n7l3h10d2h2n2h8d5.46d14.67cgqgc.71cgqgc.71cgqgc.71c"
				  "gqgc.71cgqgc.71cgqgc.71cgqgc.71cgqgc.71cgqgc.71cgqgc.69g2iq2i2ge.67g2iq2i2ge.67g2iq2i2ge.67e2gi2g2ec.67a9.69cgqgc.69g2iq2i2ge.67g2iq2i2ge.67a9.69cgqgc.70q2gqgi.68q2g3qgei2.65q2gc2g"
				  "qgcei2.63q2gc.cgqgc2ei2.61q2gc.2cgqgc.cei2.59q2gc.3cgqgc.2cei2.57q2gc.4cgqgc.3cei2.55qg2c.5cgqgc.4ce2i.52q2gc2.6cgqgc.5c2ei2.50qgc.8cgqgc.7cei.48q2gc.9cgqgc.8cei2.45q2gc.10cgqgc.9c"
				  "ei2.41k.q2gc.11cgqgc.10cei2.2k.35o2mkjgc.12cgqgc.11ceio2mkj.32km2k2jf.13i3ge.12ckm2k2jf.31k4j2f.12i4ge2.12k4j2f.32j3f2.13g4e2c.13j3f2.35b.16e2c3.16b.18" },
				{ 1, 74, 55, 37, 55,
				  ".39k.71m2k2.34p5n4p10.16momk2j.32p3l3n4ln5ln7p3.9kmk2j2.32d2l6n4p5n7l2nl3p3n3k4jflh.31d2l4hn5p5n10l3n2p3j4fblh3.31d2l3hn5p2n3ln6l4n4pn3f2bl2h3d.32d2l2hn5pn2p2n9l2n6l5h3d2.34d2h3n4p"
				  "2np3n7l12h4d2h4.33dhl3n2p3np2n7l9h4d4lh7.32dl4np4n8h10d5lhlh9.32dl3np4nln5h5d7l6h11.32d2n2lp2n4ln5d5l11h12.33d2n2hn6ln2l3p2l11h14.34d2l2hn6lh2p2l11h15.36d2l3hn2l3p2lh3l6h17.38cd2l2"
				  "hdhp2l11h17.36cgqgc.d2hn2h2dhl7h17.35cgqgc.7d3h7d4h10d3.35cgqgc.14d12h2d5.36cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.67g2iq2i2ge.65g2iq2i2ge.65g2iq2i2ge.65e2gi2g2ec.65"
				  "a9.67cgqgc.67g2iq2i2ge.65g2iq2i2ge.65a9.67cgqgc.68q2gqgi.66q2g3qgei2.63q2gc2gqgcei2.61q2gc.cgqgc2ei2.59q2gc.2cgqgc.cei2.57q2gc.3cgqgc.2cei2.55q2gc.4cgqgc.3cei2.53qg2c.5cgqgc.4ce2i."
				  "50q2gc2.6cgqgc.5c2ei2.48qgc.8cgqgc.7cei.46q2gc.9cgqgc.8cei2.43q2gc.10cgqgc.9cei2.39k.q2gc.11cgqgc.10cei2.2k.33o2mkjgc.12cgqgc.11ceio2mkj.30km2k2jf.13i3ge.12ckm2k2jf.29k4j2f.12i4ge2"
				  ".12k4j2f.30j3f2.13g4e2c.13j3f2.33b.16e2c3.16b.17" },
				{ 1, 74, 55, 37, 55,
				  ".35k.72m2k2.69momk2j.15h19.34kmk2jf.8h27.31n2k3j2fl2hpl2h27d2.29n3pj4fbl3h2l4h23d2.29ln3p2bf2l4h3dh3l3h18d2.30pl2n6l5h3d2l7h14d2.28p2l2hl12h3d3l9h7d5.26p2n2ln3lhl9h4d3l8hl5hd4.26pn"
				  "3ln5ln2h11d4l6hl5h4d.26pn3ln5ln7h5d7l4hl5h4d.26p4n6ln13d5l2p2npl5dh2d2.26p4np6ln19lhl4p2lnhd2.28p2n2lp6n2p3n12l2n6ldh2d2.30p2n3ln4p3n4p4n2l3n8hl3d2.32p2l3nln8p11n4lhl3d2gc.34p2l5hl"
				  "n10p5nln4ld2.2cgqgc.34d3l7hl2h4l5n2d3.8cgqgc.35d5l2h6d6.15cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.69cgqgc.67g2iq2i2ge.65g2iq2i2ge.65g2iq2i2ge.65e2gi2g2ec.65a9.67cgqgc"
				  ".67g2iq2i2ge.65g2iq2i2ge.65a9.67cgqgc.68q2gqgi.66q2g3qgei2.63q2gc2gqgcei2.61q2gc.cgqgc2ei2.59q2gc.2cgqgc.cei2.57q2gc.3cgqgc.2cei2.55q2gc.4cgqgc.3cei2.53qg2c.5cgqgc.4ce2i.50q2gc2.6c"
				  "gqgc.5c2ei2.48qgc.8cgqgc.7cei.46q2gc.9cgqgc.8cei2.43q2gc.10cgqgc.9cei2.39k.q2gc.11cgqgc.10cei2.2k.33o2mkjgc.12cgqgc.11ceio2mkj.30km2k2jf.13i3ge.12ckm2k2jf.29k4j2f.12i4ge2.12k4j2f.3"
				  "0j3f2.13g4e2c.13j3f2.33b.16e2c3.16b.17" },
				{ 2, 34, 51, 17, 51,
				  ".rp2.30r2p2f.29p2q3o3.26kq2tq2o2m.26q2tq2o2m2.24oq4o3mh.24o7m2h.25o5m2h2.25m6h2d.26dm2h3de.i3v3i6.15d3.2p3r3u3r3p2k2.18p3r3u3r3p2k2.18k3p3r3p3k2f2.18a16.18fj2n2s2nj3f3b2.18fj2n2s2n"
				  "j3f4b.18fj2n2s2n2j3f3b.17f2a14b2.16fja3v3a3v3a2b2.16fja2v5av5ab2.15f2a2v13ab2.14f2a2va2v4a2v4ab2.14fja2va2v4a2v4ab2.13f2a3va2v4a2v4a2b2.12f2a3v13a2b2.12f2a4v5av5a3b2.12fja5l3a3l3a4"
				  "b2.11f2a20b2.10f2a20b2.10f2j3n3s2n3j4f5b2.9f2j3n4s2n3j4f5b3.8f2j3n4s2a5j2f5b3.8f2j3n4s7j3f5b2.7f3j3n3s3n3j5f5b3.6f2j4n3s3na3j4f5b3.6f2j4n3s3ns3j4f5b3.6f2j3n4s3n3j5f6b2.5f3j3n4s3a5j"
				  "3f6b3.4f2j4n4s8j3f6b3.2p6r6u6r7p6k3p6r6u6r7p6k3p3ap2r4aru5ar5arp5ak3p6r6u6r7p6k9p6r6p7k6f3a34.3l6i4g.6l6i4g.4l3v2l3i4g2c.2l3v2l3i4g2c.2il6i4g3e.2il6i4g3e.i12g3eci12g3ec.i2g5i2g4e2."
				  "2i2g5i2g4e2.2ca13c.2ca13c." },
				{ 2, 34, 56, 17, 56,
				  ".9p.31rurp.30r2p2f.29p2qo3.28kq3o3.27qt2qo3m.25oq4o3md.24o2q2o3m2h.24o6m2h2.24mo4m3hd.25m5h3.27dh4d.32le.33le.30i3v3i6.20p3r3u3r3p2k2.18p3r3u3r3p2k2.18k3p3r3p3k2f2.18a16.18fj2n2s2n"
				  "j3f3b2.18fj2n2s2nj3f4b.18fj2n2s2n2j3f3b.17f2a14b2.16fja3v3a3v3a2b2.16fja2v5av5ab2.15f2a2v13ab2.14f2a2va2v4a2v4ab2.14fja2va2v4a2v4ab2.13f2a3va2v4a2v4a2b2.12f2a3v13a2b2.12f2a4v5av5a3"
				  "b2.12fja5l3a3l3a4b2.11f2a20b2.10f2a20b2.10f2j3n3s2n3j4f5b2.9f2j3n4s2n3j4f5b3.8f2j3n4s2a5j2f5b3.8f2j3n4s7j3f5b2.7f3j3n3s3n3j5f5b3.6f2j4n3s3na3j4f5b3.6f2j4n3s3ns3j4f5b3.6f2j3n4s3n3j5"
				  "f6b2.5f3j3n4s3a5j3f6b3.4f2j4n4s8j3f6b3.2p6r6u6r7p6k3p6r6u6r7p6k3p3ap2r4aru5ar5arp5ak3p6r6u6r7p6k9p6r6p7k6f3a34.3l6i4g.6l6i4g.4l3v2l3i4g2c.2l3v2l3i4g2c.2il6i4g3e.2il6i4g3e.i12g3eci1"
				  "2g3ec.i2g5i2g4e2.2i2g5i2g4e2.2ca13c.2ca13c." },
				{ 2, 34, 57, 17, 57,
				  ".16rp2.30rurpk.29p3kf.29q2o3.28q4o2m.26q2tq2o2m2.25q5o2m2.25o2qo4mh.25o6m2h.25mo3m3h2.26m4h3.28dh3d.31le.32le.32le.26i3v3i6.20p3r3u3r3p2k2.18p3r3u3r3p2k2.18k3p3r3p3k2f2.18a16.18fj2"
				  "n2s2nj3f3b2.18fj2n2s2nj3f4b.18fj2n2s2n2j3f3b.17f2a14b2.16fja3v3a3v3a2b2.16fja2v5av5ab2.15f2a2v13ab2.14f2a2v2a2v4a2v3ab2.14fja2v2a2v4a2v3ab2.13f2a3v2a2v4a2v3a2b2.12f2a3v13a2b2.12f2a"
				  "4v5av5a3b2.12fja5l3a3l3a4b2.11f2a20b2.10f2a20b2.10f2j3n3s2n3j4f5b2.9f2j3n4s2n3j4f5b3.8f2j3n4s2a5j2f5b3.8f2j3n4s7j3f5b2.7f3j3n3s3n3j5f5b3.6f2j4n3s3na3j4f5b3.6f2j4n3s3ns3j4f5b3.6f2j3"
				  "n4s3n3j5f6b2.5f3j3n4s3a5j3f6b3.4f2j4n4s8j3f6b3.2p6r6u6r7p6k3p6r6u6r7p6k3p3ap2r4aru5ar5arp5ak3p6r6u6r7p6k9p6r6p7k6f3a34.3l6i4g.6l6i4g.4l3v2l3i4g2c.2l3v2l3i4g2c.2il6i4g3e.2il6i4g3e.i"
				  "12g3eci12g3ec.i2g5i2g4e2.2i2g5i2g4e2.2ca13c.2ca13c." },
				{ 2, 34, 56, 17, 56,
				  ".25p.32urpk.29pr2pk.28qo3kf.27q3o2mf.26qt2qo3m.25oq4o3md.24o2q2o3m2h.24o6m2h2.24mo4m3hd.25m5h2d.27dh4d.28le.31le.23i3v3i6.20p3r3u3r3p2k2.18p3r3u3r3p2k2.18k3p3r3p3k2f2.18a16.18fj2n2"
				  "s2nj3f3b2.18fj2n2s2nj3f4b.18fj2n2s2n2j3f3b.17f2a14b2.16fja3v3a3v3a2b2.16fja2v5av5ab2.15f2a2v13ab2.14f2a2v4a2v4a2vab2.14fja2v4a2v4a2vab2.13f2a3v4a2v4a2va2b2.12f2a3v13a2b2.12f2a4v5av"
				  "5a3b2.12fja5l3a3l3a4b2.11f2a20b2.10f2a20b2.10f2j3n3s2n3j4f5b2.9f2j3n4s2n3j4f5b3.8f2j3n4s2a5j2f5b3.8f2j3n4s7j3f5b2.7f3j3n3s3n3j5f5b3.6f2j4n3s3na3j4f5b3.6f2j4n3s3ns3j4f5b3.6f2j3n4s3n"
				  "3j5f6b2.5f3j3n4s3a5j3f6b3.4f2j4n4s8j3f6b3.2p6r6u6r7p6k3p6r6u6r7p6k3p3ap2r4aru5ar5arp5ak3p6r6u6r7p6k9p6r6p7k6f3a34.3l6i4g.6l6i4g.4l3v2l3i4g2c.2l3v2l3i4g2c.2il6i4g3e.2il6i4g3e.i12g3e"
				  "ci12g3ec.i2g5i2g4e2.2i2g5i2g4e2.2ca13c.2ca13c." },
				{ 2, 35, 51, 17, 51,
				  ".31r2p.31r3pk.27q2o3mkf.26qtq2o2m2f.25q2tq2o2m2.26oq3o3m2d.25o6m2hd.25o5m3h.26m6h2d.12i3v3i6.2ldm2h3d.11p3r3u3r3p2k2e.2d3.13p3r3u3r3p2k2.19k3p3r3p3k2f2.19a16.19fj2n2s2nj3f3b2.19fj2"
				  "n2s2nj3f4b.19fj2n2s2n2j3f3b.18f2a14b2.17fja3v3a3v3a2b2.17fja2v5av5ab2.16f2a2v13ab2.15f2a2v4a2v4a2vab2.15fja2v4a2v4a2vab2.14f2a3v4a2v4a2va2b2.13f2a3v13a2b2.13f2a4v5av5a3b2.13fja5l3a"
				  "3l3a4b2.12f2a20b2.11f2a20b2.11f2j3n3s2n3j4f5b2.10f2j3n4s2n3j4f5b3.9f2j3n4s2a5j2f5b3.9f2j3n4s7j3f5b2.8f3j3n3s3n3j5f5b3.7f2j4n3s3na3j4f5b3.7f2j4n3s3ns3j4f5b3.7f2j3n4s3n3j5f6b2.6f3j3n"
				  "4s3a5j3f6b3.5f2j4n4s8j3f6b3.3p6r6u6r7p6k3.p6r6u6r7p6k3.p3ap2r4aru5ar5arp5ak3.p6r6u6r7p6k3.k6p6r6p7k6f3.a34.4l6i4g.6l6i4g.5l3v2l3i4g2c.2l3v2l3i4g2c.3il6i4g3e.2il6i4g3e.2i12g3eci12g3"
				  "ec.2i2g5i2g4e2.2i2g5i2g4e2.3ca13c.2ca13c.2" },
				{ 3, 38, 42, 19, 42,
				  ".5pn2.23pn2.8pqpni.21pqpni.6np2n2id.19np2n2id.5n4i2d.19n4i2d.6i4d.21i4d.8d3c2.19j2d3.12jc2.17j2c.16jc.17jc.17jcp4i12j2c.13p6a3r10a3i6.8p4ar22ai4.4p4ar26ai4.p4ar26l2an8er16l12en4.n4"
				  "er6l14g6en4.3fn3pel9g13en4b.4f2knp5e3g10e3n6b3.3f3k6mq6p8n2f6b4.2f3k6mi16f6b4.2f3k3i4p12n4i4f2b4.2f3i3p4a16n4i3b3.2fi2n3a7r3a3r3a8n3i2b.2fn2a9r5ar5a10n2b.2fa10r13a11b.2fa10ra2r4a2r"
				  "4a11b.2fa10ra2r4a2r4a11b.2fa10ra2r4a2r4a11b.2fa10r13a11b.2fa11r5ar5a12b.2fi2a10j3a3j3a11i2b.2f3i3a24i3b3.2f3k3p4a16i4f2b4.2f3k6mp12i4f6b4.2f3k6m4o3m4k6f6b4.2n5k4m4o3m4k6f5ni4.2n6p7"
				  "q6p7n6i4.2n3an2p7q6p7n6iai2.2i5np3ap3q2aq3p2ap4nan3id4.2a5in7p6n7i5a5.6a29.8rh2c.3a4.9a4.3rh2c.7a4.23a4.3" },
				{ 3, 47, 30, 23, 30,
				  ".2pn2.37pn2.3pqpni.35pqpni.np2n2id.33np2n2idn4i2dc.6p5i13.7jn4i2d.i4djcp6a3r12a3i6j2ci4d.3d3p5ar24ai5.d3.5p4a2r28a2i4.6p4ar29l3an4.5n4er19l13en4.6n4e2r6l16g6e2n4.8fn3p2el9g15en5b.8"
				  "f3k2p6e3g12e3n6fb4.7f3ki3p4q7p8n7i3b4.7fi3n3a26n3i3b.7fn3a11r3a3r3a12n3b.7fa13r5ar5a14b.7fa12r2a2r4a2r3a13b.7fa12r2a2r4a2r3a13b.7fa12r2a2r4a2r3a13b.7fa13r5ar5a14b.7fa14j3a3j3a15b.7"
				  "fi3a32i3b.7n6ia26in2i4.7n7p7q8p7n7i4.7n3an3p7q8p7n7ai3.7i6np3ap3q2aq5pap5nan3i2d4.7a6in7p8n7i5a6.13a29.17rh2c.3a4.9a4.3rh2c.16a4.23a4.8" },
				{ 3, 36, 49, 18, 49,
				  ".8pn2.15pn2.14pqpni.13pqpni.12np2n2id.11np2n2id.11n4i2d.11n4i2d.12i4d.13i4d.14d3.15d3.16jc.15jc.18jc.13jc.19jc.13jc.19jc.13jc.19jc.13jc.19p4i12.15p6a2r10a2i6.7p4a2r20a2i4.3p3a2r24a"
				  "2i3.p3a2r24l2a2n6e2r15l11e2n3.n3e2r5l14g5e2n3.3n3pe2l8g12e2n4.4f2kp6e2g10e2n6b3.4f2k6pq5p7n3f4b4.3f2k7m3o3m4k6f5b4.2f2k7m3o3m4k6f5b4.2f2k7i16f5b4.2f2k4i3p12n4i3f2b4.2f2ki3p3a16n3i3"
				  "b3.2fi2n3a6r3a3r3a7n3i2b.2fn2a8r5ar5a9n2b.2fa9r13a10b.2fa9r2a2r4a2r3a10b.2fa9r2a2r4a2r3a10b.2fa9r2a2r4a2r3a10b.2fa9r13a10b.2fa10r5ar5a11b.2fi2a9j3a3j3a10i2b.2f2ki3a22i3b3.2f2k4p3a1"
				  "6i3f2b4.2f2k7p12i4f5b4.2f2k7m3o3m4k6f5b4.2f2k7m3o3m4k6f5b4.2f2k7m3o3m4k6f5b4.2n5k4m3o3m4k5f5n2i3.2n6p6q6p7n6i3.2n2an3p6q6p7n6ai2.2i5np2ap3q2aq3pap5an3i2d3.2a5in6p6n7i4a5.5a26.a2.6r"
				  "h2c.3a4.9a4.3rh2c.5a4.23a4.2" },
				{ 4, 60, 31, 30, 16,
				  ".42r2ta.56rta.56r2ta.8a2.46rtai2.6ae.33i4e.9rtai2.5ae2.31i6e2d.6rtai4.2a2e2.8t.22oae3ae3d2.5rtai4.a2e3.7t2.21ow3ew3e2d3.3r2tai4a2e4.7t3.11ql.ql.qlow9ed3.3rtai4a2e5.7tjt2.10sk.sk.sk"
				  "ow9mk2fier2tai3ae6.5i.2tjt3.9wk.wk.wkmwaw3aw3mk2hi2rtai3ae7.2i2a4tjvt3.8wk.wk.wkmwaw3aw3k3hi2rtai2ae8ia3d.3tjv3t4.5wk.wk.wkmwaw3aw3k2h2irtaia2e7a3d3i.3tjt2v3t15mw9k2h2irta3e5a3d4e2"
				  ".4tjt7v13m2o3mo3k2h2fr2ta2e2a4d6e3.4rjr7v13k3ak3ak2h3frtaea3d9a6.2rjr4n3t14k8h3firtad5b8e6.2rjr2n20fk3h5fi2rta16c4.2rjrn3.2a3rva10naf2h4f2i3e7d4cbc5ac.4rjn3.6rv.10n.3e15d4c2bc6.5rj"
				  "n2.7rv.10n.3e14d5c2bc3.8rtn.8rvt10n.3e13d5c3b.11rt.9rvn11.4ere8d6c2nc.12rt.26dr3te3d7r2n2b.41nr2at3v3t3r2anj.42an2rt3v2at3rn2ja.43a3r3t3r3na3.46ba10b.49b3c4b3.51wma.3wma.51t2n.3t2n"
				  ".17" },
				{ 4, 60, 33, 30, 12,
				  ".27i4e.53i6e2d.27t.22oae3ae3d2.25t2.21ow3ew3e2d3.24t3.11ql.ql.qlow9ed3.24tjt2.10sk.sk.skow9mk2fie6.14i.2tjt3.9wk.wk.wkmwaw3aw3mk2hi2e5d.10i4.2tjvt3.8wk.wk.wkmwaw3aw3k3hi2e6d2.6i5.3"
				  "tjv3t4.5wk.wk.wkmwaw3aw3k2h2i3e5d3.3i7.3tjt2v3t15mw9k2h2i3e5d3.e8.4tjt7v13m2o3mo3k2h2fi3e5d3be8.4rjr7v13k3ak3ak2h3fi3e5d3ce4a6.2rjr4n3t14k8h3fi3e5d4cba3e6.2rjr2n20fk3h5fi3e6d4cbc9."
				  "2rjrn3.2a3rva10naf2h4f2i3e3a16c.4rjn3.6rv.10n.3e9rtad5b8c3.5rjn2.7rv.10n.3e9rtaea3d9.8rtn.8rvt10n.3e9r2ta2e2a4d6.7rt.9rvn11.4ere7rta3e5a3d4.6rt.26dr3te3drtaia2e7a3d3.33nr2at3v2rtai"
				  "2ae8.a3d.32an2rt3v2rtai3ae7.4a3.31a3r3t2r2tai3ae6.7a.32ba6rtai4a2e5.40b3c3r2tai4a2e4.41wma.3rtai4.a2e3.41t2n.3rtai4.2a2e2.48rtai2.5ae2.47rtai2.6ae.47r2ta.8a.48rta.9a.47rta.58rta.14" },
				{ 4, 60, 31, 30, 16,
				  ".42r2ta.56rta.56r2ta.8a2.46rtai2.6ae.33i4e.9rtai2.5ae2.7t.23i6e2d.6rtai4.2a2e2.8t.22oae3ae3d2.5rtai4.a2e3.7t3.20ow3ew3e2d3.3r2tai4a2e4.7t3.14ql.3ow9ed3.3rtai4a2e5.7tjt2.10ql.sk.qlo"
				  "w9mk2fier2tai3ae6.5i.2tjvt2.9sk.wk.skmwaw3aw3mk2hi2rtai3ae7.2i2a4tjvt3.8wk.wk.wkmwaw3aw3k3hi2rtai2ae8ia3d.3tjv3t4.5wk.wk.wkmwaw3aw3k2h2irtaia2e7a3d3i.3tjt2v3t15mw9k2h2irta3e5a3d4e2"
				  ".4tjt7v13m2o3mo3k2h2fr2ta2e2a4d6e3.4rjr7v13k3ak3ak2h3frtaea3d9a6.2rjr4n3t14k8h3firtad5b8e6.2rjr2n20fk3h5fi2rta16c4.2rjrn3.2a3rva10naf2h4f2i3e7d4cbc5ac.4rjn3.6rv.10n.3e15d4c2bc6.5rj"
				  "n2.7rv.10n.3e14d5c2bc3.8rtn.8rvt10n.3e13d5c3b.11rtn.8rvn11.4ere8d6c2nc.12rt.26dr3te3d7r2n2b.13n.27nr2at3v3t3r2anj.42an2rt3v2at3rn2ja.43a3r3t3r3na3.46ba10b.49b3c4b3.51wma.3wma.51t2n"
				  ".3t2n.17" },
				{ 4, 14, 20, 6, 11,
				  ".8qp.12q2p.11wq2p.10wklqp.9wk.lqp.8wk.2qp.8wk.qp.9wk.12wk.12wk.12wk.12wk.7s2q2.mk.5sus2q3pk.4s2us2q3pg.4qs4q2p2l.4q6p2l2.4pq4p3lg.5p5l2g.8l4.7" },
				{ 4, 14, 20, 6, 11,
				  ".8ed.12e2d.11we2d.10wkced.9wk.ced.8wk.2ed.8wk.ed.9wk.12wk.12wk.12wk.12wk.7i2e2.mk.5iwi2e3dk.4i2wi2e3db.4ei4e2d2c.4e6d2c2.4de4d3cb.5d5c2b.8c4.7" },
				{ 5, 74, 57, 37, 57,
				  ".57q8o4.59q11o7.54q5e12o5.52q2e18o2.13a3.36qe20o.4a2.5at4a2.34q2e18o2.2at4a.2at6a2.33q5e12o5.at6a.t8a.17p3nl.11s2q3s5q3o7.2at8ata2t5a2.10p3nl.n3lg.p3nl.5s10q3o4je2.2ata2t5ata2t6a.1"
				  "0n3lg.l3gc.n3lg.5s4q4o5j4e4.t2a2t7a2t5ka.10l3gc.2tkfa.l3gc.5s4q4o4j4e5.t2a2t5kta2t4ka2.11tkfa.2tkfa.2tkfa.5s3q4o4j4e5.2ata2t4kat6k2a.12tkfa.2tkfa.2tkfa.6sq4o5j3e5.3at6k2a2t4k2a2.12"
				  "tkfa.2tkfas2tkfa.6q4o2qo3j2e6.4at4k2a.2atk3a2.13tkfas2tkfas2tkfas2.4q2o3q2o3je7.5atk3a.5a3.15tkfas2tkfaq2tkfaq3s.3o4q2o2j2e6.8a2g.7ng.13s2tkfaqotkfao2tkfaq6.o3jq2o2je6.10ng.7ng.12s"
				  "4qo4j7o6q4.oj2sqoj2e6.10ng.7ng.11s3q2o2j3e7j3o7q.js2qoje5.12ng.b4.2ng.10s3qo2je13j3o7s2q2oje4.13ngp2n2l3ng.9s3qo2je5a9ej3o6s2qoje2.14bpngp2n2l3ngb.8s2qo2je3a14j3o4s3qoje2.13bn8l4g2"
				  "b.6s2qo2je3a7s4a6jo4s2qoje2.13ba16b.4s3qoje3a4s11a4o4s2qoje2j.12k4t3k3i4f3b.4s2qoje3a4s4q9a4o3q2oje3j.11bik8i5f3b2.2s3qoje2a3s4q2o10a4o4je3oj2.10bik8i5f3db.2s2qoje2a4s2q2o2j4o7a3q2"
				  "oje3o2j2.10bi3dk3i6f3d2b.2s2qoje2a3s2q2oj2e3j3o5ja3q2o2jo3j2.10bi12f4d2b.2sqo2jea3s2q2oje6j2o5ja3q2o2jqo2j2.10bi11f4d3b.s2qoje2a3s2qoje3a3n2jo5jea2sq2o2qo2j2e.9ba2i8f4d3b2.s2qoje2a"
				  "2s2qoje3a2p3n2lqo3jea2s2qo2jqoj2e.10fa4if7d2f2b.2s2qoje2a2s2qoje2a3prpn2lq2oj2ea2s2qo2jqoj2e.10bf4af6d2f2b2.2sq2oje2a2sq2oje2a2np3n2lco2je2a2s2qoj2qoj2e.11bf8d3f2b2.3sq2oje2a2sqo2j"
				  "ea3n5lgcoje3a2s2qoj2qoj2e.12b3d5f3b3.4sq2oj2ea2sqo2jea4lnl3goje3a3s2qojeqoje2.12aib10da.4sq2o2jea2sqo2j2a4l3g2ca2ea5s2qojsqoje2.12ai4b4f2d2a.4sq2o2j2a2sqo2j3a5c2a9s2qojesqoje2.13af"
				  "7d3ab.5q2o2j2a2q2o3j2a15s3qojeqo2je.14a2bd6ba2f2.4q2o3j2aq2o6a14s2qojesqoje2.15ia8i2f2b.3q2o4ja2qo6qa11s3qo2jesqoje2.15i2k2a2i4f3b.3q2o6aqo6q2sa8s3q2ojesqoj2e2.15i9f3db.4qo7ao7q2s1"
				  "0qo2je2sqoje2.16fi6f4d2b.4qo8ao7q3s6q2o2je2sqoje3.16bf8d3b2f.4o8qo9q7o2j2e2sqo2je2.18b3d6b3if2b.3o7q2aj4o10j2e2s2qo2je2.20b10i2f2b.3o8q3j13e3s2qo2je3.20bi2kb2ki4f3db.3o8q3se12s3qo2"
				  "je3.21bi9f3d2b.4o8q3s4e4s5q2oj2e3.22bfi6f4d2b2.5j3o5q5s7q3o2je4.24bf8d3b2a7j4o6q9o3j2e4a9m3.12o2b2d8b2m3.o5mj6o11j3e4om4.o5m3h2.9o2q2b10om3o2q2o3m2ej14e5oqo2m3o2q2mo2m2h3.8o6mb4oqo"
				  "2m3o6m3o2e16o3qo2m3o4m5h3.8mo4m5o4m5o4m5o4me9m4o4m5o3m5h2c.8m8hm8hm8hm8hm8hm8hm4h7c.8m7h3m5h3m7h3m5h3m7h3m5h3m4h9.7c66.2" },
				{ 5, 74, 57, 37, 57,
				  ".57q8o4.59q11o7.54q5e12o5.52q2e18o2.13a3.36qe20o.4a2.5at4a2.34q2e18o2.2at4a.2at6a2.33q5e12o5.at6a.t8a.17p3nl.11s2q3s5q3o7.2at8ata2t5a2.10p3nl.n3lg.p3nl.5s10q3o4je2.2ata2t5ata2t6a.1"
				  "0n3lg.l3gc.n3lg.5s4q4o5j4e4.t2a2t7a2t5ka.10l3gc.2tkfa.l3gc.5s4q4o4j4e5.t2a2t5kta2t4ka2.11tkfa.2tkfa.2tkfa.5s3q4o4j4e5.2ata2t4kat6k2a.12tkfa.2tkfa.2tkfa.6sq4o5j3e5.3at6k2a2t4k2a2.12"
				  "tkfa.2tkfas2tkfa.6q4o2qo3j2e6.4at4k2a.2atk3a2.13tkfas2tkfas2tkfas2.4q2o3q2o3je7.5atk3a.5a3.15tkfas2tkfaq2tkfaq3s.3o4q2o2j2e6.8a2g.7ng.13s2tkfaqotkfao2tkfaq6.o3jq2o2je6.10ng.7ng.12s"
				  "4qo4j7o6q4.oj2sqoj2e6.10ng.7ng.11s3q2o2j3e7j3o7q.js2qoje5.12ng.b4.2ng.10s3qo2je13j3o7s2q2oje4.13ngp2n2l3ng.9s3qo2je5a9ej3o6s2qoje2.14bpngp2n2l3ngb.8s2qo2je3a14j3o4s3qoje2.13bn8l4g2"
				  "b.6s2qo2je3a7s4a6jo4s2qoje2.13ba16b.4s3qoje3a4s11a4o4s2qoje2j.12k4t3k3i4f3b.4s2qoje3a4s4q9a4o3q2oje3j.11bik8i5f3b2.2s3qoje2a3s4q2o10a4o4je3oj2.10bik8i5f3db.2s2qoje2a4s2q2o2j4o7a3q2"
				  "oje3o2j2.10bi3dk3i6f3d2b.2s2qoje2a3s2q2oj2e3j3o5ja3q2o2jo3j2.10bi12f4d2b.2sqo2jea3s2q2oje6j2o5ja3q2o2jqo2j2.10bi11f4d3b.s2qoje2a3s2qoje3a3n2jo5jea2sq2o2qo2j2e.9ba2i8f4d3b2.s2qoje2a"
				  "2s2qoje3a2p3n2lqo3jea2s2qo2jqoj2e.10fa4if7d2f2b.2s2qoje2a2s2qoje2a3prpn2lq2oj2ea2s2qo2jqoj2e.10bf4af6d2f2b2.2sq2oje2a2sq2oje2a2np3n2lco2je2a2s2qoj2qoj2e.11bf8d3f2b2.3sq2oje2a2sqo2j"
				  "ea3n5lgcoje3a2s2qoj2qoj2e.12b3d5f3b3.4sq2oj2ea2sqo2jea4lnl3goje3a3s2qojeqoje2.12aib10da.4sq2o2jea2sqo2j2a4l3g2ca2ea5s2qojsqoje2.12ai4b4f2d2a.4sq2o2j2a2sqo2j3a5c2a9s2qojesqoje2.13af"
				  "7d3ab.5q2o2j2a2q2o3j2a15s3qojeqo2je.14a2bd6ba2f2.4q2o3j2aq2o6a14s2qojesqoje2.15ia8i2f2b.3q2o4ja2qo6qa11s3qo2jesqoje2.15i2k2a2i4f3b.3q2o6aqo6q2sa8s3q2ojesqoj2e2.15i9f3db.4qo7ao7q2s1"
				  "0qo2je2sqoje2.16fi6f4d2b.4qo8ao7q3s6q2o2je2sqoje3.16bf8d3b2f.4o8qo9q7o2j2e2sqo2je2.18b3d6b3if2b.3o7q2aj4o10j2e2s2qo2je2.20b10i2f2b.3o8q3j13e3s2qo2je3.20bi2kb2ki4f3db.3o8q3se12s3qo2"
				  "je3.21bi9f3d2b.4o8q3s4e4s5q2oj2e3.22bfi6f4d2b2.5j3o5q5s7q3o2je4.24bf8d3b2a7j4o6q9o3j2e4a9.17b2d8b2o2m3ho2m2j6o11j3e4o4m3ho2m4.12o2qb10qo3mo2qo2m3ej14e5o2q2o3mo2qmom3h2.9o3qo2mb4o6m"
				  "o3qo2m3h2e16h2o6mo3qm5h3.8mo4m4h2mo4m3o4m4h2mo3e9m3h2mo4m3o3m5h2c.8m8h3m15h3m15h3m11h7c.8hm5h3c2m7hm5h3c2m7hm5h3c2m7hm3h9.8c64.3" },
				{ 5, 74, 57, 37, 57,
				  ".57q8o4.59q11o7.54q5e12o5.52q2e18o2.13a3.36qe20o.4a2.5at4a2.34q2e18o2.2at4a.2at6a2.33q5e12o5.at6a.k8a.17p3nl.11s2q3s5q3o7.2ak8ak8a2.10p3nl.n3lg.p3nl.5s10q3o4je2.2ak8ak9a.10n3lg.l3g"
				  "c.n3lg.5s4q4o5j4e4.k10a10.10l3gc.2tkfa.l3gc.5s4q4o4j4e5.ta9t7ka2.11tkfa.2tkfa.2tkfa.5s3q4o4j4e5.2at7kat6k2a.12tkfa.2tkfa.2tkfa.6sq4o5j3e5.3at6k2a2t4k2a2.12tkfa.2tkfas2tkfa.6q4o2qo3"
				  "j2e6.4at4k2a.2atk3a2.13tkfas2tkfas2tkfas2.4q2o3q2o3je7.5atk3a.5a3.15tkfas2tkfaq2tkfaq3s.3o4q2o2j2e6.8a2g.7ng.13s2tkfaqotkfao2tkfaq6.o3jq2o2je6.10ng.7ng.12s4qo4j7o6q4.oj2sqoj2e6.10n"
				  "g.7ng.11s3q2o2j3e7j3o7q.js2qoje5.12ng.b4.2ng.10s3qo2je13j3o7s2q2oje4.13ngp2n2l3ng.9s3qo2je5a9ej3o6s2qoje2.14bpngp2n2l3ngb.8s2qo2je3a14j3o4s3qoje2.13bn8l4g2b.6s2qo2je3a7s4a6jo4s2qoj"
				  "e2.13ba16b.4s3qoje3a4s11a4o4s2qoje2j.12k4t3k3i4f3b.4s2qoje3a4s4q9a4o3q2oje3j.11bik8i5f3b2.2s3qoje2a3s4q2o10a4o4je3oj2.10bik8i5f3db.2s2qoje2a4s2q2o2j4o7a3q2oje3o2j2.10bi3dk3i6f3d2b."
				  "2s2qoje2a3s2q2oj2e3j3o5ja3q2o2jo3j2.10bi12f4d2b.2sqo2jea3s2q2oje6j2o5ja3q2o2jqo2j2.10bi11f4d3b.s2qoje2a3s2qoje3a3n2jo5jea2sq2o2qo2j2e.9ba2i8f4d3b2.s2qoje2a2s2qoje3a2p3n2lqo3jea2s2q"
				  "o2jqoj2e.10fa4if7d2f2b.2s2qoje2a2s2qoje2a3prpn2lq2oj2ea2s2qo2jqoj2e.10bf4af6d2f2b2.2sq2oje2a2sq2oje2a2np3n2lco2je2a2s2qoj2qoj2e.11bf8d3f2b2.3sq2oje2a2sqo2jea3n5lgcoje3a2s2qoj2qoj2e"
				  ".12b3d5f3b3.4sq2oj2ea2sqo2jea4lnl3goje3a3s2qojeqoje2.12aib10da.4sq2o2jea2sqo2j2a4l3g2ca2ea5s2qojsqoje2.12ai4b4f2d2a.4sq2o2j2a2sqo2j3a5c2a9s2qojesqoje2.13af7d3ab.5q2o2j2a2q2o3j2a15s"
				  "3qojeqo2je.14a2bd6ba2f2.4q2o3j2aq2o6a14s2qojesqoje2.15ia8i2f2b.3q2o4ja2qo6qa11s3qo2jesqoje2.15i2k2a2i4f3b.3q2o6aqo6q2sa8s3q2ojesqoj2e2.15i9f3db.4qo7ao7q2s10qo2je2sqoje2.16fi6f4d2b."
				  "4qo8ao7q3s6q2o2je2sqoje3.16bf8d3b2f.4o8qo9q7o2j2e2sqo2je2.18b3d6b3if2b.3o7q2aj4o10j2e2s2qo2je2.20b10i2f2b.3o8q3j13e3s2qo2je3.20bi2kb2ki4f3db.3o8q3se12s3qo2je3.21bi9f3d2b.4o8q3s4e4s"
				  "5q2oj2e3.22bfi6f4d2b2.5j3o5q5s7q3o2je4.24bf8d3b2a7j4o6q9o3j2e4a9m3.12o2b2d8b2m3.o5mj6o11j3e4om4.o5m3h2.9o2q2b10om3o2q2o3m2ej14e5oqo2m3o2q2mo2m2h3.8o6mb4oqo2m3o6m3o2e16o3qo2m3o4m5h3"
				  ".8mo4m5o4m5o4m5o4me9m4o4m5o3m5h2c.8m8hm8hm8hm8hm8hm8hm4h7c.8m7h3m5h3m7h3m5h3m7h3m5h3m4h9.7c66.2" },
				{ 5, 57, 74, 3, 37,
				  ".26b6.11a2t2a2.32bkaki5b.8at6a.30bka2k2i4ab.6at2a4t2a.26a2bk2ak3i4anb.5t3a4t3.24a2k4tatk2di3anp.4akt9a.18bki3ak2bk2tatk3i3an6akt9a.5co2m2h.6bk3iakt2bk2at2k3i3ang6k2t8.6co2m3h.b5ktk"
				  "iak2tik7i4anp2.4ak2t6a.6cqom3hbk2ibkt2kiak2bi2k6i4anp2b.4ak2t4a.7cqom3bk3ibk2tka2ikbi3k3i5fan3b.5a2kta2.8co2m2bk2tkibk4a2i2bi11fan3b.5at6a.6com3bkt2kb2ik2i2ai2bi10f2al3b.4at2a4t2a."
				  "5cm4bk4b2i5afi11f3al3.5t3a4t3.5cm3b2k4ibi5af3bi7f4al3.4akt9a.4cm2hb2ik2i2bi4f2af2bfidf7daln6akt9a.4co2mb2i5bf6a2d2fi2f6d2ag7ak2t8a.4co2mb2i5b2f4d2ba2bfi2f4d3agb.6ak2t6a.5cqom2bi4f2"
				  "b2d4b.4b2fd7ab.7a2k2t4a2.5cqom2bf6db5.6b3d4b3.9a3kta3.6co2m2bf5d2b.12b6.13a4.8com3hb2f2d2b.44cm3h2cb2d2b2.7s8.29cm3h2cab3.5s16.25cm2h2c2a.6s6q13s.23co2m2h.a.5s4q2o11q5.22co2m3ha.3s"
				  "4q2o3j8o5q4.20cqom3ha.2s3q2o2j2e7j4o8.19cqom3ha.s3qo2j2e12j3o7.18co2m2h2as3qo2je4a10ej3o7.17com3h2s3qo2je3a14j2o8.16cm4h2s2qo2je3a2s9a5jo8.5lnp.8cm3h2s3qoje3as5q8a4jo6t6lnp.8cm2h3s"
				  "2qoje3as3q3o4q5a4o6k6lnp.8co2m2s2qoje3s4qo14a3qo4f6gln.8co2m2s2qoje2as2q2oj7o7a4q2o2a6cgl.8cqoms2qoje3s2q2oje6j3o6a3q2o3j2.14cqoms2qoje2s2q2oje4a3ej2o6ja2q3o2j2.4lnp.7co2ms2qoje2s2"
				  "qoje3a7o6j2a3q2ot7lnp.7com2sqo2jes2qoje3a9o5j2a3sqok7lnp.7cm2s2qoje2s2qoje2a6n2a3q2o2j2a3sq2f7gln.7cm2s2qoje2sqo2je2a4p3n2lasqo2j2ea2sq2a7cgl.7cm2s2qoje2sqoje2a5prpn2lasq2oje2a2s2q"
				  "oj2e.13co2sq2ojes2qoje2a4np3n2lcs2qoje2a2s2qoje2.2lnp.8co2sq2ojesq2oje2a4n5lgcs2qoje2a2s2qt6lnp.8cqosq2oj2sq2oje2a5lnl3gs2qoje2a3s2qk6lnp.8cqosq2oj2sq2oj2ea5l3g2cs2qoje2a3sqof6gln."
				  "8co2sq2o2j2q2oj2ea6sc2s3qoje3a2s2qoa6cgl.8comsq2o2j2q2o2j2a6s2q4oje3a3s2qoje2.14cm3q2o3jq2o2j2a5s2qo4je3a3s2qo2je2.14cm3q2o3jq2o4ja5qoj4e3a4s2qoje2.15cm2hq2o4jqo6a4oje6a4s2qo2je2.1"
				  "5co2m2q2o4qo6a5e5a5s3qoje2.16co2m2qo13qa12s3qoje3.4s5q5.2cqom2hqo12q2a9s4qoje3.2s8q2eq2.2cqom2ho13q3s10q2oje3.s9q2e3q2.co2m2hco13q3s7qs3qse2.s9q3e3q2.com3hco15q8s3q4s10q4e3q2.cm3h2"
				  "cao7q2j2o11s2qo2q4s7q2s2e5q2cm3h2ca.o7q3j11q2o5q3s5q3s2e5q2cm2h2c2a.2o8q4j4es2qo2j2o5q9s2e5q2co2m2h.a.3j4o5q8o3j5o6qo5s2e5q2co2m3ha.5j5o11j2e2j6o9s2e5q2cqom3ha.6j15e5.ej4ojo6q2e5q2"
				  "cqom3ha.8e16.5ejoj2ojo3jq2e5q2ch2m3ha.12e8.9q3o5j3q2e5q2ch2m2h2a.29q3o4j4o2e5o2ch2m2h2c.30qo4j5o2e5o2ch2mh2c2.31o3j3ejeo2e5o2ch2mh2c2.31oj4e4o2e5o2ch4c2.34j2e6o2e3o2.h3c4.35e7o2e3o"
				  "2.chc4.39e4o2e3o2.2h.44e2.2o2eo2.52o5.2" },
				{ 5, 57, 74, 3, 37,
				  ".26b6.11a2t2a2.32bkaki5b.8at6a.30bka2k2i4ab.6at8a.26a2bk2ak3i4anb.5t10.24a2k4tatk2di3anp.4akt9a.18bki3ak2bk2tatk3i3an6akt9a.5co2m2h.6bk3iakt2bk2at2k3i3ang6k2ta4t3.6co2m3h.b5ktkiak2"
				  "tik7i4anp2.4ak2a4t2a.6cqom3hbk2ibkt2kiak2bi2k6i4anp2b.4ak2t4a.7cqom3bk3ibk2tka2ikbi3k3i5fan3b.5a2kta2.8co2m2bk2tkibk4a2i2bi11fan3b.5at6a.6com3bkt2kb2ik2i2ai2bi10f2al3b.4at8a.5cm4bk"
				  "4b2i5afi11f3al3.5t10.5cm3b2k4ibi5af3bi7f4al3.4akt9a.4cm2hb2ik2i2bi4f2af2bfidf7daln6akt9a.4co2mb2i5bf6a2d2fi2f6d2ag7ak2ta4t3a.4co2mb2i5b2f4d2ba2bfi2f4d3agb.6ak2a4t2a.5cqom2bi4f2b2d4"
				  "b.4b2fd7ab.7a2k2t4a2.5cqom2bf6db5.6b3d4b3.9a3kta3.6co2m2bf5d2b.12b6.13a4.8com3hb2f2d2b.44cm3h2cb2d2b2.7s8.29cm3h2cab3.5s16.25cm2h2c2a.6s6q13s.23co2m2h.a.5s4q2o11q5.22co2m3ha.3s4q2o"
				  "3j8o5q4.20cqom3ha.2s3q2o2j2e7j4o8.19cqom3ha.s3qo2j2e12j3o7.18co2m2h2as3qo2je4a10ej3o7.17com3h2s3qo2je3a14j2o8.16cm4h2s2qo2je3a2s9a5jo8.5lnp.8cm3h2s3qoje3as5q8a4jo6t6lnp.8cm2h3s2qoj"
				  "e3as3q3o4q5a4o6k6lnp.8co2m2s2qoje3s4qo14a3qo4f6gln.8co2m2s2qoje2as2q2oj7o7a4q2o2a6cgl.8cqoms2qoje3s2q2oje6j3o6a3q2o3j2.14cqoms2qoje2s2q2oje4a3ej2o6ja2q3o2j2.4lnp.7co2ms2qoje2s2qoje"
				  "3a7o6j2a3q2ot7lnp.7com2sqo2jes2qoje3a9o5j2a3sqok7lnp.7cm2s2qoje2s2qoje2a6n2a3q2o2j2a3sq2f7gln.7cm2s2qoje2sqo2je2a4p3n2lasqo2j2ea2sq2a7cgl.7cm2s2qoje2sqoje2a5prpn2lasq2oje2a2s2qoj2e"
				  ".13co2sq2ojes2qoje2a4np3n2lcs2qoje2a2s2qoje2.2lnp.8co2sq2ojesq2oje2a4n5lgcs2qoje2a2s2qt6lnp.8cqosq2oj2sq2oje2a5lnl3gs2qoje2a3s2qk6lnp.8cqosq2oj2sq2oj2ea5l3g2cs2qoje2a3sqof6gln.8co2"
				  "sq2o2j2q2oj2ea6sc2s3qoje3a2s2qoa6cgl.8comsq2o2j2q2o2j2a6s2q4oje3a3s2qoje2.14cm3q2o3jq2o2j2a5s2qo4je3a3s2qo2je2.14cm3q2o3jq2o4ja5qoj4e3a4s2qoje2.15cm2hq2o4jqo6a4oje6a4s2qo2je2.15co2"
				  "m2q2o4qo6a5e5a5s3qoje2.16co2m2qo13qa12s3qoje3.4s5q5.2cqom2hqo12q2a9s4qoje3.2s8q2eq2.2cqom2ho13q3s10q2oje3.s9q2e3q2.co2m2hco13q3s7qs3qse2.s9q3e3q2.com3hco15q8s3q4s10q4e3q2.cm3h2cao7"
				  "q2j2o11s2qo2q4s7q2s2e5q2cm3h2ca.o7q3j11q2o5q3s5q3s2e5q2cm2h2c2a.2o8q4j4es2qo2j2o5q9s2e5q2co2m2h.a.3j4o5q8o3j5o6qo5s2e5q2co2m3ha.5j5o11j2e2j6o9s2e5q2cqom3ha.6j15e5.ej4ojo6q2e5q2cqom"
				  "3ha.8e16.5ejoj2ojo3jq2e5q2ch2m3ha.12e8.9q3o5j3q2e5q2ch2m2h2a.29q3o4j4o2e5o2ch2m2h2c.30qo4j5o2e5o2ch2mh2c2.31o3j3ejeo2e5o2ch2mh2c2.31oj4e4o2e5o2ch4c2.34j2e6o2e3o2.h3c4.35e7o2e3o2.ch"
				  "c4.39e4o2e3o2.2h.44e2.2o2eo2.52o5.2" },
				{ 6, 26, 22, 13, 1,
				  "u22l5u22j2elu22j2elu2n7u13j2elu2nu19j2elu2nu19j2elu2nu19j2elu2nu19j2elu22j2elu22j2elu22j2elu22j2elu22j2ej26l22h4l22h4l22h4j22e4j22e4j22e4j22e4c26" },
				{ 6, 26, 18, 13, -3,
				  "u22l5u22j2elu22j2elu2n7u13j2elu2nu19j2elu2nu19j2elu2nu19j2elu2nu19j2elu22j2elu22j2elu22j2ej26l22h4l22h4l22h4j22e4j22e4c26" },
				{ 6, 16, 12, 8, 1,
				  "j2n7j5c2j2f12b2j2f12b2j2f12b2j2f12b2j2f12b2a16b14a2b14a2b14a2b14a18" },
				{ 6, 18, 28, 17, 6,
				  ".3q5o6m.5sq5o6m2.3s2q5o6m3.s3q5o6m4s3q5o6m4s3q5o6m4q3o5m6i4q3o5m6i4q3o5m6i4q3o5m6i4q3t11gi3q3tr5p5gi3q3trgr3p3gpgi3q3trgr3p3gpgi3q3tr5p5gi3q3g12i3q3o5m6i4q3o5m6i4q3o5m6i4q3o5m6i4r7"
				  "p11k18a18q3o5m6i4q3o5m6i4m3i5d10m3i5d10m3i5d10" },
				{ 6, 18, 28, 1, 6,
				  ".3q5o6m.5sq5o6m2.3s2q5o6m3.s3q5o6m4s3q5o6m4s3q5o6m4q3o5m6i4q3o5m6i4q3o5m6i4q3o5m6i4q3t11gi3q3tr5p5gi3q3trgr3p3gpgi3q3trgr3p3gpgi3q3tr5p5gi3q3g12i3q3o5m6i4q3o5m6i4q3o5m6i4q3o5m6i4r7"
				  "p11k18a18q3o5m6i4q3o5m6i4m3i5d10m3i5d10m3i5d10" },
				{ 7, 8, 70, 0, 0,
				  "vx15v21uv36uv36ub8c2bc3bcv20uv11u25ou6b9c3bc3u14ou36ou12b8c2bc3bcu8ou36ou18b9c3bc3u2ou36ou24b8c2bc3bcuo2uo2uo41l32i32" },
				{ 7, 8, 70, 0, 0,
				  "vx15v21uv36uv36ub8c2b2c2bcv3b2v6b2v6b2v6b2v3u3bcu6b2u6b2u4oub2u3b9c2bc4u3b2u6b2uou4b2u6b2u6bcu6b2u6b2u6b2u3b8c2b2c2bcu3b2u3ou2b2u6b2u6b2u6bcu6b2ou5b2u6b2u3b9c2bc4u2ob2u6b2u6b2u6b2u"
				  "6bcu2ou3b2u6b2u6b2u3b8c2b2c2bcuo2uo2uo41l32i32" },
				{ 7, 14, 83, 7, 42,
				  ".5s2q2.9svsq2n.8s3q2n.8q4nh.8nqn3h.4r2t3n2h2tr3kr2t3w3t2r3kr2t3w3t2r3k3r3t3r2k3ea14.v3x2v2u2o2l.2o3u2o2l2i3.2o3u2o2l2i3.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u"
				  "2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v"
				  "2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x"
				  "2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v"
				  "3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2v3x2v2u2o2l.2o3u2o2l2i3.2o3u2o2l2i3.r2"
				  "t3w3t2r3kr2t3w3t2r3kr2t3w3t2r3k3r3t3r2k3ea4t3r3a4.3tw2tr3k.5rt4r2k2e.4r6k2e2.5kr2k3e2.7k3e3.4" },
				{ 7, 24, 58, 12, 30,
				  ".13f2.21f2b2f.18f2b5.17fb6.16f2b.2b4.15fb2.2fb3.15fb2.3b4.14fb.4fb3.13f2b.4fb3.13fb2.4fb3.14b2.4fb3.14fb.4fb3.14fb2.2f2b2.15fb2.2fb3.15fb2.f2b3.15fb2.fb3.16fb3fb3.16fb6.18b5.18f2b3"
				  ".18f2b3.18f2b4.16f3b5.15f2b7.14f2b8.13f2b5.2b2.13fb5.3fb.12f2b4.4fb.11f2b4.5fb2f2.8fb4.4f3b5f.6fb4.3f2b9f.3f2b3.3f2b12.2fb4.3fb3.b2.2b5.2fb4.3fb2.2fb.3b5.fb3.4fb2.2fb.4b4.fb3.4fb2."
				  "2fb2.3fb4fb3.4fb3f2b2.3fb4fb4.4b7.3fb4fb4.6b5.3fb4fb5.8b2.3fb4.b5.8fb.2f2b3.2fb5.7fb.2fb4.3b6f.5fb2f2b3.5b7f2.f2b7.6b9fb7.8b15.11b11.16b7.22b2.22fb2.21fb2.21fb2.13f3b.4fb2.12f2b3.4"
				  "fb.13fb4.3fb2.13fb5.f2b.14b7fb2.16b7.9" },
				{ 7, 30, 36, 13, 30,
				  ".20x2pmj.25x2p3m.24x2p4m.23xp5mj.22g2jp4mjg.20g4jp3mj.20xpjg3jp2m.20xpjg.2gjpm.20xpjg.3jpj.20xpjg.4mg.20xpjg.4jg.20xpjg.5g.20xpjg.26xpjg.14pm7.4xpjg.12p5m7.2xpjg.10p8m6j2xpjg.9p10m"
				  "5j3pjg.8p3x4p4m6j4g.7p4x4p4m6j3dg.7p4x4p4m6j3dg.6mp12m5j5d.6m2p10m6j4gd.6m2p9m7j4gd.6m4p5m8j5g2.6m16j5g3.6m16j5g2d.6m14j6g3d.6jm12j6g4d.7j2m7j8g2j2d.8j16g3jgd.9j13g4j2d.11j10g4j2gd"
				  ".13d2j2g6j4d2.16d2g5j2gd2.20d8.14" },
				{ 7, 38, 34, 14, 28,
				  ".28x2pmj.33x2p3m.32x2p4m.31xp5mj.30g2jp4mjg.28g4jp3mj.28xpjg3jp2m.28xpjg.2gjpm.28xpjg.3jpj.28xpjg.4mg.28xpjg.4jg.28xpjg.5g.28xpjg.34xpjg.34xpjg.34xpjg.34xpjg.34xpjg.34xpjg.34xpjg.1"
				  "6p3m9.6xpjg.12p10m8j2.2xpjg.10p4x3p6m7j4xpjg.8p5x5p5m7j5djg.7mp6x3p6m7j6dg.6m3p13m8j5gd2.6m5p8m10j6g2d.6m21j7g3d.6m19j7g4d2.7j2m13j8g3j2gd.9j20g4j2d2.12j15g4j3gd.16d2g10j5gd2.22d12"
				  ".16" },
				{ 8, 60, 30, 30, 30,
				  ".47gc.57gc2a.55c2a.58c3a.40k3.15a.37k8j.12hd.36k9j2.10hd.36k3j5i2j3.8hd.36k3j5i5j.7hd.36k2j5i8j.5hd.36k2j4i7fjij2.3hd.36k2jfkji8fjf2j2.hd.36k3fkji9fjf2j2hd.36k3fkj3i9fji2jdj2.35k3f"
				  "kj3i9fji4j3.33k2jfkj5i9fji4j3.31k2j2fkj4i8f3jf6j2.29k3jfkj4i6f6jf7j.28k5fkj3i5f9jf6j2.26k3fkfkj2i6f10jf4jf2j2.25k2fk4ji7f11jf3jf3j.24k2fk3j3i8f15jf2j3.21k3fkj6i8f14jf3j2.20k3fkj7i7"
				  "f16jf3j3.11j2i4k3fk2j7i6f17jf4j3.8j2kj2i3f2kfj3i3j3i3j3i5f5j5i3f5j5.4ij2kj2i3f2j2kj2i3f2i2j2k2j3i3f4j2k2j3i3f3j4i3f.2ij4i4fij5i3f2bj3k2j3i3f3ij6i3f3j2kj2i3f2.i8f2i8f3i2j5i5f2ei10f2"
				  "ij5i3f2be3fe6fe6fe6fe6fe6fe6fe6fe6f" },
				{ 8, 10, 9, 5, 4,
				  ".2j3i2f.3jk2ji3f.j2k2ji3fbij4i2f2ei7f2ei6f2e2fi3f3e2b.f5e3.3be4b.2" },
				{ 8, 7, 7, 3, 3,
				  ".2ji2.3k2jif.j4ifei5fei4f2e.f3e2.3e3.2" },
				{ 9, 34, 66, 17, 66,
				  ".17t.32t2r.28t5r3p.26t3r3p.28tr3p.28tr2.r2p.27rpcb.p2.29cb.31c2b2.30c2b2.29uc2b3.28uc2b3.27uec3b2a.26uec3b2a.26uec3b2a.25u2ec3b3a.24u2ec3b3a.24umec3b3a.23u2mec3b3a2.22u2me2c2b3a2.2"
				  "2i2ae2a2b2a3.22a2ma6ba2.22a2mcac2ab2a2.21u2mec4b4a2.20u2mec4b4a2.19u3mec5b4a2.18u2m2ec5b4a2.17u3m2e2c4b4a3.16u3m2e2c4b4a3.15u3m3e2ca2cb2a6.14a2ia4ea4ba7.15a3uma3c2a3b2a3.17aum2cac3"
				  "bab4a.17u3mec6b5a2.15u3m2ec6b5a3.14u3m2ec6b5a3.13u3m3e2c5b6a3.11u4m3e2c5b6a4.10u4m3e2c6b5a4.9u4m3e3c2a2c2b3a7.8ai4a3e2ca4cb2a8.8a5u2a5c2a5b2a5.9a3u2m2a3c4a3b3a4.12u3m2c7b7a.13u3m3c"
				  "7b7a2.11u4m2ec7b7a3.9u4m3ec8b6a4.7u5m3e2c7b7a4.5u5m4e2c7b7a5.4u5m3e3c7b7a5.3u5m4e3c3a2c2b5aba6.u6m4e4ca4c2b3a10.a2i2a3.a3e2a2d2a2cba3.a7.3a5.3a5ulk2a5.3a5.5a2.7a2d6a2.7a2.15gku2lk2"
				  "h2g2.25d7.25gku2lk2h2g2.25d7.25gku2lk2h2g2.16s13on6j4.10q8o6n6j4.10q8o6n6j4.10o14n6j4.10j14f10.10j14f10.5" },
				{ 9, 55, 44, 13, 44,
				  ".51t.53t2r.49t5r3.48t3r3p.49tr3p.42u2c5tr2.r2p.34u7c6brp.3p2.29au7me2c5b3.35a2iu2m3e2c5b4.31u5a3m3e2c6b4.28au10mae2c6b5.28a2u6m3eae2c5b5a.29a2im6e2a5c2b6.31a3m4e3c4ac2b5a.24u12me3c"
				  "5acb5a2.24au11ae3c6a4ba3.25aiu6m4ae2c6b3aba3.26ai2um7a3c6b3a5.27a3im5e2c2a3c3b4a4.29a3m3e3c5ac2b6a2.33a2e3c5a2b7a2.28u6ae3c6a2b5a3.23u12a2ec8a4ba4.22au9m3a3c7b4a5.23a2iu5m5ca5c3b4a"
				  "5.25a2ium6e2c5ac2b5a5.26a3m5e2c6acb6a4.28a4m2e3c6acb6a3.33ae4c6a2b6a2.34a2e2c7a5b2a3.35a2ec7b4aba4.35ga6c3b4a6.37d4ac3b4a5.36gku2lkac2b5a5.36gku2lk2acb6a4.36gkd5a2b6a4.38d6a6ba4.36"
				  "gku2lk2h2g2.2aba4.29s13on6a6.29q8o6n6ja5.29q8o6n6ja6.28o14n6j2a5.28j14f10.31j14f10.30" },
				{ 9, 33, 66, 17, 66,
				  ".6t.31t2r.27t5r3p.25t3r3p.27tr3p.27tr2.r2p.26rp.3p2.30b.31c2b.30c2b2.29c3b2.28c3b3.27ec3b2a.26uc3b3a.25uc3b3a.25uec3b3a.24umc3b3a2.23umec3b3a2.22umec3b3a2.22ume2c3ba4.21um2ecacba4."
				  "21u2me2a2baba2.21u2a2eaca2b2a2.20aiacac2b5a2.19uamc5b4a3.18u2mec4b5a3.17u2mec5b4a3.17u2me2c4b4a4.15u3me2c5b2aba3.15u3m2ec2ac2b2a5.15u3m2e2ca3bab2a3.15u2m3e2caca3b3a.15u2i2ama3c3b5a"
				  "2.15a4mca2c3b6a2.15a2umc6b6a3.14u2m2ec6b6a3.12u3m2ec6b6a4.11u3m2e2c6b5a5.9u4m2e2c6b4aba5.8u3m3e2c3ac2b3aba5.9u3m3e3c2a2c2ba2b2a4.8u4m3e3cac2a4b3a.11u3ia2ua5c2ba2b4a2.10a2ia2um2a3c4"
				  "b7a2.10a4um2c7b7a3.10u3m2ec7b7a4.9u3m2ec8b7a4.7u4m2e2c7b7a5.5u4m3e2c7b7a6.4u4m3e2c8b5aba6.2u4m4e3c3ac3b4a9.u5m4e3c2a3c3b2a2.a6.2u5m4e3c2ad2a6.3a4.2u3i3a2.a7k2ha4.11a6.3a5d5.15a4.5g"
				  "ku2lk2h2g2.24d7.24gku2lk2h2g2.24d7.25gku2lk2h2g2.15s13on6j4.9q8o6n6j4.9q8o6n6j4.9o14n6j4.9j14f10.9j14f10.4" },
				{ 10, 42, 62, 21, 19,
				  ".13u2.5Fu.5F2.26u2.4F2u2.4F2.26u2j2.2F2u2.2F4.25Fu2jD3E3D3BF3u.12z.11FB2D4E3D3B3ru.11u.z.10B3DB3D3B3rB2r2.10u.2z3.7kBr2Ba10r2ore.7u3.2z4.5k2ra3k6g4a3oe2.5u4.3z5.3k2aF4k5g6eae2.3u5."
				  "4z6.k4F5k4g6e5.u6.5z5k5F4kb6g4e5bu5.6z5k6b3a8b3e5bu5.6z5gk3b2a2F3a3F3a3b2e3bu5.7z3g3kb2a2F5aF5a3b2e2cbu3.7z4g3b2a2F13a3b2c2bn4.4z6g3ba3F2a2F4a2F3a4bc2bn6.z7g3ba3F2a2F4a2F3a4bc2bn7z"
				  "7g3ba3F2a2F4a2F3a4bc2bn7.2z5g3ba3F13a4bc2bn5.5z3j2g2b2a3F5aF5a4b2cbj5.8zj2eg2b2a3t3a3t3a4b2c2bj3.12je4b2a14b2e2cbj.16e5b3a8b3c2e2b.19e8b6ec4e2b.18q2e13c4e3b2m2.16q5te6cAc3e3q3m3.16"
				  "q5t4F2DEDAwt3q4m3.13C2xm2q3t4F2D2A2wt3q4m3k2v2.10C2a2m3qt3F2A3wot3qm4a2k2v2.10C2x2a4q3t2w3oaq3ma4gk3v2.10C2x3p3a14d2g3k3v2.10C2x3p3i2y2l3h4f3dg4k2v3.10i3p3x3Cy3l3h3f3dg3k3v2.12i2p3"
				  "x3C2y2l3h3f3dg3k3v2.12i2p4x2C2y2l3h4f3g3k2v2.13i2p3x3C2y3l2h4f3g2k3v2.13i2p3x3C2.y2l3h3f3g2k2v2.14i2p3x3C2.y2l3h3f3gk3v2.13i3p3x2C2.2y2l3h3f3gk2v2.14i2p3x3C2.2f3h3l3y2gk2v2.14i2p3x"
				  "2C2.3f3h3l3y2k3v2.13i3p2x3C2.4f2h3l3y2k2v2.14i2p3x2C2.5f2h3l3y2g2d2.13i3p2x2C2.6f2h3l3y2g2d2.13i2p3x2C.7f2h3l2y2g3d2.12i2p3x2C2.6f3h3l2y2g3d2.12i2p2x2C2.7f2h3l3ykg3d2.12ip3xC2.8f2h"
				  "3l2y2k2g2d2.11i2p2x2C.8f3h2l2y2v2kg3d.11i2p2xC2.8f2h3l2y.2vk2g2d2.10ip2x2C.9f2h2l2y2.3vk2g2d.10Cx2pi2.8f2h2l2y2.5vk2gd2.9Cx2pi2.8fh3l2y.7vk2gd2.9x5.7f2h2l2y.10k5.9x3.8fh2l2y.12k3.1"
				  "0p3.7f2h2ly.13g3.11p.8fh2ly2.14g.12p.8l5.15g.22l3.39h3.40h.41h.25" },
				{ 10, 42, 62, 21, 19,
				  ".13u2.5Fu.5F2.26u2.4F2u2.4F2.26u2j2.2F2u2.2F4.25Fu2jD3E3D3BF3u.12z.11FB2D4E3D3B3ru.11u.z.10B3DB3D3B3rB2r2.10u.2z3.7kBr2Ba10r2ore.7u3.2z4.5k2ra3k6g4a3oe2.5u4.3z5.3k2aF4k5g6eae2.3u5."
				  "4z6.k4F5k4g6e5.u6.5z5k5F4kb6g4e5bu5.6z5k6b3a8b3e5bu5.6z5gk3b2a2F3a3F3a3b2e3bu5.7z3g3kb2a2F5aF5a3b2e2cbu3.7z4g3b2a2F13a3b2c2bn4.4z6g3ba3F2a2F4a2F3a4bc2bn6.z7g3ba3F2a2F4a2F3a4bc2bn7z"
				  "7g3ba3F2a2F4a2F3a4bc2bn7.2z5g3ba3F13a4bc2bn5.5z3j2g2b2a3F5aF5a4b2cbj5.8zj2eg2b2a3t3a3t3a4b2c2bj3.12je4b2a14b2e2cbj.16e5b3a8b3c2e2b.19e8b6ec4e2b.18q2e13c4e3b2m2.16q5te6cAc3e3q3m3.16"
				  "q5t4F2DEDAwt3q4m3.13i2pm2q3t4F2D2A2wt3q4m3v3.9i3pa2m3qt3F2A3wot3qm4a2v2.10i3p3a4q3t2w3oaq3ma4gd3.10i3p3x3Ca14k2g3d3.10i2p4x2C3.f3h3l3y3k2g3d3.9i3p3x3C2.2f3h3l3y2k3g3d3.9i3p3x3C2.2f"
				  "2h4l3y2k3g3d3.9i3p3x2C2.2f3h4l3y2k3g3d3.9i2p3x3C2.2f3h3l3y3vk2g3d3.8i3p3x3C2.2f3h3l3y2v2k3g3d2.8i3p3x2C2.2f3h4l3y2v3k2g3d3.7C2x3p3i2.2f3h3l3y2.2v2k2g3d3.7C2x3p2i3.2f3h3l3y2.3v2k2g3"
				  "d2.7C2x3p2i3.2f2h3l3y2.4v2k3g2d3.6C2x3p2i3.f3h3l3y2.5v2k2g3d2.7C2x2p3i2.f3h3l2y2.7vk3g2d3.6C2x2p3i2.f2h3l3y2.7v2k2g3d2.7Cx3p2i2.f2h3l3y.9v2k2g2d2.7C2x2p3i2f2h3l2y2.10vk2g3d2.7C2x2p"
				  "2iy2l3h2f3.10v2k2g2d2.8C2xp3iyl3h2f3.11vk2g2d2.9Cx2p2iyl3h2f2.12d2g2k2v.10Cx2p2y2l2h2f2.12d2g2k2v.11Cx2py2l2h2f2.13dg2k2v.12Cx2pyl2h3f2.12dg2kv.14Cxpy2l2h2f2.11d2gk2v.15x3yl2h2f2.1"
				  "2k5.16x3yl2h2f.13k3.17p3.ylh2f2.12g3.18p.2y2lh2f.13g.19p.4l5.12g.25l3.39h3.40h.41h.20" },
				{ 10, 42, 62, 21, 19,
				  ".13u2.5Fu.5F2.26u2.4F2u2.4F2.26u2j2.2F2u2.2F4.25Fu2jD3E3D3BF3u.12z.11FB2D4E3D3B3ru.11u.z.10B3DB3D3B3rB2r2.10u.2z3.7kBr2Ba10r2ore.7u3.2z4.5k2ra3k6g4a3oe2.5u4.3z5.3k2aF4k5g6eae2.3u5."
				  "4z6.k4F5k4g6e5.u6.5z5k5F4kb6g4e5bu5.6z5k6b3a8b3e5bu5.6z5gk3b2a2F3a3F3a3b2e3bu5.7z3g3kb2a2F5aF5a3b2e2cbu3.7z4g3b2a2F13a3b2c2bn4.4z6g3ba3F2a2F4a2F3a4bc2bn6.z7g3ba3F2a2F4a2F3a4bc2bn7z"
				  "7g3ba3F2a2F4a2F3a4bc2bn7.2z5g3ba3F13a4bc2bn5.5z3j2g2b2a3F5aF5a4b2cbj5.8zj2eg2b2a3t3a3t3a4b2c2bj3.12je4b2a14b2e2cbj.16e5b3a8b3c2e2b.19e8b6ec4e2b.18q2e13c4e3b2m2.16q5te6cAc3e3q3m3.16"
				  "q5t4F2DEDAwt3q4m3.12C2x2m2q3t4F2D2A2wt3q4m3gd3.8C2x2a2m3qt3F2A3wot3qm4a2gd3.7C3x2p2a4q3t2w3oaq3ma4g4d2.8C2x2p4i2a14v2k3g3d3.7C2x3p3iy3l3h3f3.3v2k3g3d3.7C2x3p3iy3l3h3f3.3v2k3g3d3.7C"
				  "2x3p3iy3l3h3f3.4v2k2g4d2.8C2x2p4y3l3h3f3.4v2k3g3d2.8C2x3p3y3l3h3f3.4d3g3k3v2.8C2x2p3iy2l3h3f3.4d3g3k3v2.8C2x3p3y2l3h3f3.5d2g3k3v2.9C2x2p3y2l3h3f3.5d2g3k2v2.10C2x3p2y3l2h4f2.5d2g3k2"
				  "v2.11C2x2p3y2l3h3f3.3d3g3k2v2.11C2x3p2y2l3h3f3.3d3g2k3v.13C2x2p3y2l3h3f2.3d2g3k2v2.13C2x2p3y2l3h3f3.2d2g2k3v.15Cx3p2iy2l3h3f2.d2g3k2v2.15i2p2x2C2y2l2h3f2.d2g2k2v2.16i2p2x2C2y2l3h2f"
				  "3dg2k2v2.17i2p2x2C2.y2l2h3f2g3kv2.18i2p2x2C.3y2l2h2f3gk2v.19i2p2xC2.3y2l2h3f2k2v.20ip2x2C.5y2l2h2f2kv.20i2p2xC.7yl2h2f2v.21ip2xC.8yl2h3fv.21x5.8y2l2h2fk.22x3.10fh2l2y.23p3.10fh2l2y"
				  ".24p.11fh2l2y.24p.12l5.38l3.39h3.40h.41h.15" },
				{ 10, 42, 54, 21, 19,
				  ".13u2.5Fu.5F2.26u2.4F2u2.4F2.26u2j2.2F2u2.2F4.25Fu2jD3E3D3BF3u.12z.11FB2D4E3D3B3ru.11u.z.10B3DB3D3B3rB2r2.10u.2z3.7kBr2Ba10r2ore.7u3.2z4.5k2ra3k6g4a3oe2.5u4.3z5.3k2aF4k5g6eae2.3u5."
				  "4z6.k4F5k4g6e5.u6.5z5k5F4kb6g4e5bu5.6z5k6b3al6ab3e5bu5.6z5gk3b2al4y4l4ab2e3bu5.7z3g3kb2l3y10l3b2e2cbu3.7z4g3b2l2y3F8y3l2b2c2bn4.4z6g3baly3F10y3labc2bn6.z7g3bl2y2F12y2l2bc2bn7z7g3bl"
				  "2y2F12y2l2bc2bn7.2z5g3baly3F10y3labc2bn5.5z3j2g2b2l2y3F8y3l2b2cbj5.8zj2eg2b2l3y10l3b2c2bj3.12je4b2al4y4l4ab2e2cbj.16e5b3al6ab3c2e2b.19e8b6ec4e2b.18q2e13c4e3b2m2.16q5te6cAc3e3q3m3.1"
				  "6q5t4F2DEDAwt3q4m3.13C3m2q3t4F2D2A2wt3q4m3k2v2.10i2a2m3qt3F2A3wot3qm4a2kv3.10i3pa4q3t2w3oaq3ma4k3v2.11i3p3x2a14dg3k3v2.11i3p3x3C2y2l3h4f3g2k3v2.12i3p3x3C2y3l2h4f3g2k3v2.12i2p4x2C2."
				  "f3h4l3y2g2k2v2.13i2p3x3C2.2f3h3l3y2gk3v2.12i3p3x2C2.3f3h3l3y2gk2v2.13i2p3x2C2.4f3h3l3y2g2d3.12i2p3x3C2.4f2h4l2y2g3d3.12i2p3x2C2.5f2h3l3y2g3d3.11i2p3x2C2.5f3h3l2y2k2g2d3.11i2p2x2C2."
				  "6f2h3l2y2vk2g3d2.10i2p3x2C.6f3h2l3y2v2k2g2d2.10i2p2x2C.7f2h3l2y2.2v2k2g2d2.9Cx2p2i2.6f2h3l2y2.4v2k2g2d.9Cx2p2i2.5f2h3l2y.8vk2g2d.8C2xp2i2.5f2h2l2y.10vk2gd2.8Cx2pi2.4f2h2l2y.12vk2gd"
				  "2.9x5.3f2h2ly2.14k5.9x3.4fh2l2y.16k3.10p3.5l5.16g3.11p.7l3.18g.12p.7h3.18g.21h.41h.25" },
				{ 10, 40, 16, 20, 0,
				  "g.g.s5k2y5F8y5k3s4p.g.2g.gks6y5F8y5ks6.g.gh.g.k2s5y5F8y5s6kg.g.2h.gk4s3y5F8y5s4k3.g.h.2h.g.k3s3y4F8y4s4k2g.g.6h.gk5sy4F8y4s2k4.g.h.4h.h.k6y4F8y4sk5g.h.6h.hl2k4y4F8y4k5l.h.h.2g.g.l5"
				  "k2y5F8y5k3l4h.g.2g.gkl6y5F8y5kl6.g.gp.g.k2l5y5F8y5l6kg.g.2p.gk4l3y5F8y5l4k3.g.p.2p.g.k3l3y4F8y4l4k2g.g.6p.gk5ly4F8y4l2k4.g.p.4p.p.k6y4F8y4lk5g.p.6p.ps2k4y4F8y4k5s.p.p.2" },
				{ 10, 40, 16, 20, 0,
				  "h.h.k5s2y5F8y5s3k4g.h.2h.hlk6y5F8y5sk6.h.hg.h.l2k5y5F8y5k6lh.h.2g.hl4k3y5F8y5k4l3.h.g.2g.h.l3k3y4F8y4k4l2h.h.6g.hl5ky4F8y4k2l4.h.g.4g.g.l6y4F8y4kl5h.g.6g.gk2l4y4F8y4l5k.g.g.2p.p.k5"
				  "l2y5F8y5l3k4g.p.2p.psk6y5F8y5lk6.p.pg.p.s2k5y5F8y5k6sp.p.2g.ps4k3y5F8y5k4s3.p.g.2g.p.s3k3y4F8y4k4s2p.p.6g.ps5ky4F8y4k2s4.p.g.4g.g.s6y4F8y4ks5p.g.6g.gk2s4y4F8y4s5k.g.g.2" },
				{ 10, 40, 16, 20, 0,
				  "g.g.l5k2y5F8y5k3l4h.g.2g.gkl6y5F8y5kl6.g.gp.g.k2l5y5F8y5l6kg.g.2p.gk4l3y5F8y5l4k3.g.p.2p.g.k3l3y4F8y4l4k2g.g.6p.gk5ly4F8y4l2k4.g.p.4p.p.k6y4F8y4lk5g.p.6p.ps2k4y4F8y4k5s.p.p.2g.g.s5"
				  "k2y5F8y5k3s4p.g.2g.gks6y5F8y5ks6.g.gh.g.k2s5y5F8y5s6kg.g.2h.gk4s3y5F8y5s4k3.g.h.2h.g.k3s3y4F8y4s4k2g.g.6h.gk5sy4F8y4s2k4.g.h.4h.h.k6y4F8y4sk5g.h.6h.hl2k4y4F8y4k5l.h.h.2" },
				{ 10, 40, 16, 20, 0,
				  "p.p.k5l2y5F8y5l3k4g.p.2p.psk6y5F8y5lk6.p.pg.p.s2k5y5F8y5k6sp.p.2g.ps4k3y5F8y5k4s3.p.g.2g.p.s3k3y4F8y4k4s2p.p.6g.ps5ky4F8y4k2s4.p.g.4g.g.s6y4F8y4ks5p.g.6g.gk2s4y4F8y4s5k.g.g.2h.h.k5"
				  "s2y5F8y5s3k4g.h.2h.hlk6y5F8y5sk6.h.hg.h.l2k5y5F8y5k6lh.h.2g.hl4k3y5F8y5k4l3.h.g.2g.h.l3k3y4F8y4k4l2h.h.6g.hl5ky4F8y4k2l4.h.g.4g.g.l6y4F8y4kl5h.g.6g.gk2l4y4F8y4l5k.g.g.2" },
				{ 11, 50, 57, 26, 57,
				  ".25s.48Bs.48Bs2.40s.6Bs2.7B.32s2.4B2s2i.5B2.32s2i.3B2s2i.4B3.32s2i2.2B2s2i2.2B4.32s2i3B3s2i2.B5.32s2i3B3s2i2B6.32s2i3j2e6B5.32s2ij5e6B4.30j2sj7e7dB2.29j4B3j5e6d2Bd.28j3B3z2xj3e6d4."
				  "27j3z5ax5e5d4b.25ej2z2a9x2e4d4b2.24ez2aB4aB4a3x2e2d4cb.24eza2B4aB4a4xe2d4cb.24z2aB11a3x2d5cb.24za2Ba2B3a2B3a4xd4c3.24za2Ba2B3a2B3a4xd4c3.24za2Ba2B3a2B3a4xd3c3b.24za2B11a4xd3c3b.24x"
				  "2a2B4aB4a4x2d2c4b.24dxa2r4ar4a4xd2c2d2b2.25q2a13q2dc3d2b.27dq2z4x6qdc4d2b.28d2q2u8qdc3d3b2.29d4o6c5d3b2w3.26y2.bc8d5cb.w2t2w6.20w2y4bc5d2cb3t6w10.16t2w4y6w4t18.16n2t4w10t6n2t10.16a"
				  "2n4t12n4a2t2xz2Azxqt.6xz2Azxq.4ja4n12a4dn2rxz2Azxq.6rxz2Azxq.3j2bB3a12e2d4r2a7l.4r2a7l.j2bB7v4mbe5d3r2B2r3p3l2.2r2B2r3p3l2jbB9v4mbe4d3r2B2r2p4l2.2r2B2r2p4l2jB10v4m2e4d2pr6p3l3fpr6p"
				  "3l3fB10v4m2be3d2p2r4p4l2hfp2r4p4l2hfB10v4m2be2d3p9l3hfp9l3hfB9v4m4e2d3p2h2p4l3h2fp2h2p4l3h2fvB8v4m4ed5lp2h2pl3h3.2lp2h2pl3h3v3B6v5m3id6l8h3f.2l8h3fv5B3r4vm4id5c2l5h4f.4l5h4fx4z2vB2"
				  "r4m4i2d3x4qfh6f.6fh6fx5z3r6A2z6x5q3.20q2xaxz3l6A2z6x5ak2.20a2q3x2zl6Aaz5axq4ka2.22a5x4z5x6qa5.25dbm2a16d2cb.25r2dbm6i4bc4d3b2pl2.22r2B2b3i6b2c2d4cb2p3l2.20r7b7c3d3cb2rp4l2f.19p2r5p"
				  "2b4c4b4r2p4l3h.19p10l3h2.p10l3h2.19f15.f15.8" },
				{ 11, 50, 57, 26, 57,
				  ".25s.48Bs.48Bs2.40s.6Bs2.7B.32s2.4B2s2i.5B2.32s2i.3B2s2i.4B3.32s2i2.2B2s2i2.2B4.32s2i3B3s2i2.B5.32s2i3B3s2i2B6.32s2i3j2e6B5.32s2ij5e6B4.30j2sj7e7dB2.29j4B3j5e6d2Bd.28j3B3z2xj3e6d4."
				  "27j3z5ax5e5d4b.25ej2z2a9x2e4d4b2.24ez2aB4aB4a3x2e2d4cb.24eza2B4aB4a4xe2d4cb.24z2aB11a3x2d5cb.24za2Ba2B3a2B3a4xd4c3.24za2Ba2B3a2B3a4xd4c3.24za2Ba2B3a2B3a4xd3c3b.24za2B11a4xd3c3b.24x"
				  "2a2B4aB4a4x2d2c4b.24dxa2r4ar4a4xd2c2d2b2.25q2a13q2dc3d2b.27dq2z4x6qdc4d2b.28d2q2u8qdc3d3b2.29d4o6c5d3b2.29y2.bc8d5cb.w2t2.26w2y4bc5d2cb3t6w3.23t2w4y6w4t8w6.10xz2Azxq.3n2t4w10t6n2w9"
				  ".6rxz2Azxq.3a2n4t12n4a2t10.4r2a7l.3ja4n12a4dt11.3r2B2r3p3l2.j2bB3a12e2d4.2xz2Azxqn.3r2B2r2p4l2j2bB7v4mbe5d5rxz2Azxq.3pr6p3l3fbB9v4mbe4d4r2a7l.2p2r4p4l2hfB10v4m2e4d3r2B2r3p3l2.p9l3h"
				  "fB10v4m2be3d3r2B2r2p4l2.p2h2p4l3h2fB10v4m2be2d3pr6p3l3f.lp2h2pl3h3vB9v4m4e2d3p2r4p4l2hf.l8h3fv2B8v4m4ed4p9l3hf.2l5h4fev3B6v5m3id5p2h2p4l3h2f.3fh6fx2v5B3r4vm4id5clp2h2pl3h3.12x5z2vB"
				  "2r4m4i2d3x3l8h3f.12x5z3r6A2z6x5l5h4f.13q2xaxz3l6A2z6x5afh6f.14a2q3x2zl6Aaz5axq4ka2.22a5x4z5x6qa5.25dbm2a16d2cbl2.23r2dbm6i4bc4d3b2p2l2.21r2B2b3i6b2c2d4cb2p3l2f.19r7b7c3d3cb2p4l3h.1"
				  "9p2r5p2b4c4b4p5l3h2.19p10l3h2.f15.19f15.24" },
				{ 11, 46, 58, 22, 58,
				  ".4xz2Azxq.25xz2Azxq.6rxz2Azxq.10s.13rxz2Azxq.5r2a7l.8Bs.12r2a7l.3r2B2r3p3l2.7Bs2.10r2B2r3p3l2.2r2B2r2p4l2s.6Bs2.7B.2r2B2r2p4l2.pr6p3l3fs.4B2s2i.5B2.pr6p3l3fp2r4p4l2hfsi.3B2s2i.4B3."
				  "p2r4p4l2hfp9l3hfsi2.2B2s2i2.2B4.p9l3hfp2h2p4l3h2fsi3B3s2i2.B5.p2h2p4l3h2f.lp2h2pl3h3s2i3B3s2i2B6.2lp2h2pl3h3.2l8h3fs2i3j2e6B5.2l8h3f.3l5h4f.s2ij5e6B4.3l5h4f.5fh6fj2sj7e7dB2.4fh6f.1"
				  "3j4B3j5e6d2Bd.24j3B3z2xj3e6d4.23j3z5ax5e5d4b.21ej2z2a9x2e4d4b2.20ez2aB4aB4a3x2e2d4cb.20eza2B4aB4a4xe2d4cb.20z2aB11a3x2d5cb.20za2Ba2B3a2B3a4xd4c3.20za2Ba2B3a2B3a4xd4c3.20za2Ba2B3a2B"
				  "3a4xd3c3b.20za2B11a4xd3c3b.20x2a2B4aB4a4x2d2c4b.20dxa2r4ar4a4xd2c2d2b2.21q2a13q2dc3d2b.23dq2z4x6qdc4d2b.24d2q2u8qdc3d3b2.25d4o6c5d3b2w5.20y2.bc8d5cb.w2t2w10.12w2y4bc5d2cb3t6w10.12t"
				  "2w4y6w4t18.12n2t4w10t6n2t10.12a2n4t12n4a2t9.14ja4n12a4dn10.13j2bB3a12e2d4.5n4.12j2bB7v4mbe5d5.20jbB9v4mbe4d4b.19ejB10v4m2e4d5b.18ebB10v4m2be3d5b.17e2bB10v4m2be2d5c2b.16e2vB9v4m4e2d"
				  "5c2b.16e2v2B8v4m4ed6c2b.16e2v3B6v5m3id6c3b.16x2v5B3r4vm4id5c3q2.16x5z2vB2r4m4i2d3x4q3.16x5z3r6A2z6x5q3.16q2xaxz3l6A2z6x5ak2.16a2q3x2zl6Aaz5axq4ka2.18a5x4z5x6qa5.21dbm2a16d2cb.21r2d"
				  "bm6i4bc4d3b2pl2.18r2B2b3i6b2c2d4cb2p3l2.16r7b7c3d3cb2rp4l2f.15p2r5p2b4c4b4r2p4l3h.15p10l3h2.p10l3h2.15f15.f15.8" },
				{ 11, 55, 57, 31, 57,
				  ".30s.53Bs.53Bs2.45s.6Bs2.7B.37s2.4B2s2i.5B2.37s2i.3B2s2i.4B3.37s2i2.2B2s2i2.2B4.37s2i3B3s2i2.B5.37s2i3B3s2i2B6.37s2i3j2e6B5.37s2ij5e6B4.35j2sj7e7dB2.34j4B3j5e6d2Bd.33j3B3z2xj3e6d4."
				  "32j3z5ax5e5d4b.30ej2z2a9x2e4d4b2.29ez2aB4aB4a3x2e2d4cb.29eza2B4aB4a4xe2d4cb.29z2aB11a3x2d5cb.29za2Ba2B3a2B3a4xd4c3.16xz2Azxq.6za2Ba2B3a2B3a4xd4c3.15rxz2Azxq.6za2Ba2B3a2B3a4xd3c3b.1"
				  "4r2a7l.5za2B11a4xd3c3b.13r2B2r3p3l2.4x2a2B4aB4a4x2d2c4b.13r2B2r2p4l2.4dxa2r4ar4a4xd2c2d2b2.12pr6p3l3f.4q2a13q2dc3d2b.13p2r4p4l2hf.5dq2z4x6qdc4d2b.14p9l3hf.5d2q2u8qdc3d3b2.7w5.2p2h2"
				  "p4l3h2f.6d4o6c5d3b2w13.3lp2h2pl3h3.6y2.bc8d5cb.w2t2w10.3l8h3f.6w2y4bc5d2cb3t16.4l5h4f.7t2w4y6w4t17.6fh6f.8n2t4w10t6n2t9.22a2n4t12n4a2n9.23ja4n12a4dn3xz2Azxq.22j2bB3a12e2d4.rxz2Azxq"
				  ".21j2bB7v4mbe5d4r2a7l.20jbB9v4mbe4d3r2B2r3p3l2.18ejB10v4m2e4d3r2B2r2p4l2.18ebB10v4m2be3d2pr6p3l3f.16e2bB10v4m2be2d3p2r4p4l2hf.16e2vB9v4m4e2d3p9l3hf.16e2v2B8v4m4ed4p2h2p4l3h2f.16e2v"
				  "3B6v5m3id6lp2h2pl3h3.17x2v5B3r4vm4id5cl8h3f.17x5z2vB2r4m4i2d3x4l5h4f.18x5z3r6A2z6x5qfh6f.19q2xaxz3l6A2z6x5ak2.25a2q3x2zl6Aaz5axq4ka2.27a5x4z5x6qa5.30dbm2a16d2cb.30r2dbm6i4bc4d3b2pl"
				  "2.27r2B2b3i6b2c2d4cb2p3l2.25r7b7c3d3cb2rp4l2f.24p2r5p2b4c4b4r2p4l3h.24p10l3h2.p10l3h2.24f15.f15.8" },
				{ 11, 14, 14, 7, 7,
				  ".3v3s4m.5v5s4m.3v2B2v3s3m2.v3B2v3s3m2gv6m2is2m2gsv5is4m2is2v4s4m3is9m2i3s9im2i2ms6m4i2gm5im4i2mg.m2im5i2mg.3gm3i3m2g.5g2i3mg2.3" },
				{ 11, 14, 14, 7, 7,
				  ".3v3s4m.5v5s4m.3v2B2v3s3m2.v3m2iv2s3m2gv3iv3s4m2gsv6s4m2is2v4s3m2imis9im2i2s9m3i2ms5m2im2i2gm6im3i2mg.m8i2mg.3gm3i3m2g.5g2i3mg2.3" },
				{ 11, 22, 22, 11, 11,
				  ".7v2s6.12v5s6m.8v8s6m2.5v3B2v5s5m3.4v2B4v4s5m3.3v3B4v4s5m3g.2v4B3v4s5m4.sv9m2is4m4gsv9is6m3igs2v8s6m4igs4v5s7m4i2s7m2is4m2im2i3s7is6im4i2gs13m5i3gs12m6i3g.m2s7m9i2.2m7im7i2m2g.3m4i"
				  "m7i3m2g.4m10i4m2g2.5mgm5i4m3g2.8gi6m3ig.12g3i2g3.7" },
				{ 11, 22, 22, 11, 11,
				  ".7v2s6.12v5s6m.8v8s6m2.5v3B2v5s5m3.4v2B4v4s5m3.3v3Bm2iv4s5m3g.2v4iB2v4s5m4.sv9m2is4m4gsv9is6m3igs2v8s6m4igs4v5s5m2im3i2s14im4i3s14m5i2gs13m5i3gs10m2im5i3g.m2s7im6i2mi.2m7im7i2m2g.3"
				  "m4im7i3m2g.4m10i4m2g2.5mgm5i4m3g2.8gi6m3ig.12g3i2g3.7" },
				{ 11, 30, 30, 15, 15,
				  ".10v2s8.18v6s8.14v9s7m2.11v10s8m2.9v12s7m3.7v4B3v6s7m4.5v4B5v5s3m2ism5.4v4B5v5s3is3m5.3v5B5v5s7m5g.2v6B3v4m2is6m5g.s2v12ivs7m5igs2v13s8m5igs3v11s8m6igs4v9s9m5i2gs6v5s10m6i2gs20m2im"
				  "3i3gs9m2is8im5i3gs9is9m6i4gs18m7i4gs17m7i5g.ms13m3im6im2g.2m4s7m4im5i3m2ig.3m8im10i4m2g.4m6im11i4m2g2.5m15i5m2ig.7m12i5m3ig.9g2m6i6m4g2.11g2i9m4ig2.14g2i7mi2g2.18g10.10" },
				{ 11, 30, 30, 15, 15,
				  ".10v2s8.18v6s8.14v9s7m2.11v10s8m2.9v12s7m3.7v4B3v6s7m4.5v4B5v5s7m5.4v4B5v5s7m5.3v5Bm2iBv5s7m5g.2v6iB2v3m2is7m5g.s2v11iv2s7m5igs2v13s8m5igs3v11s8m6igs4v9s9m5i2gs6v5s9m2im4i2gs20im5i"
				  "3gs9m2is8m6i3gs9is9m6i4gs18m7i4gs17m7i5g.ms12m2im8im2g.2m4s7m2im7i3m2ig.3m8im10i4m2g.4m6im11i4m2g2.5m15i5m2ig.7m12i5m3ig.9g2m6i6m4g2.11g2i9m4ig2.14g2i7mi2g2.18g10.10" },
				{ 12, 60, 45, 32, 45,
				  ".32s2qp.55susq2p.54qs2qpl.54q4pl.51i3p4lge.48i5o3k3e2d.20owomkhf.18i8e6d2.20owomkhf.16i3w2i5e5d3.7rtvtrn.7owomkhf.14ia9ie5d4.6rtvtrn.8owomkhf.12iw3a3w3a2e5d4b.5nrtrnj.9owomkhf.11w5"
				  "aw5a2e4d4b.5a6.10owomkhf.9w13a2e3d4c.6kwmh.11owkakhf.8aw13a3e2d4cb.5kwmh.12ow2mkhf.7awa2w4a2w4a3ed5cb.5kwmh.12owomkhf.7awa2w4a2w4a3ed4c2b.5kwmh.13owomkhf.6awa2w4a2w4a3d5c2b.5kwmh.1"
				  "3owomkhf.6aw13a3d4c3b.5kwmh.14owomkhf.6aw5aw5a3d5c3b.5kwmh.14owomkhf.7ao3a3o3a3d5c4.6kwmh.15owomkha.6da11d5c2d2b.6kwmh.15owomkha.4r5t5v5t5r4n3q3kwmhp.14owomkha.4r5t5v5t5r4n3q3kwmhp"
				  "2.13owkakha.4a27q3p6.13owowkha.5p26aqpaqlaql.13owomkha.5p26aqpaqlaql2.13owomkha.4p26aqpaqlaql2.12owomkha.4p27aqpaqlaql2.12owomkha.4p27aspaslasl3.11owomkha.4l32g6.11owomkhaw4r5t8v8t"
				  "7r8n4.9owomkham4rar3t2at5av5avt4at2r3ar4nan2.9owomkhak4n5r8t8r7n8j4.8owkakhaf5a40.8owowkha.6a2o3m2ka6o3m2ka6o3m2ka3.11owomkhf.6a2o4m3ka4o4m3ka4o4m3ka3.10owomkhf.5a2o2w2om3kfa2o2w2o"
				  "m3kfa2o2w2om3kfa3.8owomkhf.6a2o5m3kha2o5m3kha2o5m3kha3.8owomkhf.6a2mo3m3k2ha2mo3m3k2ha2mo3m3k2ha3.7owomkhf.7a2m4a2mk2ha2m4a2mk2ha2m4a2mk2ha3.3a3t3a3t2.7a2m6k2h2a2m6k2h2a2m6k2h2a3.3"
				  "a2t3a3t3.7a2k7h2fa2k7h2fa2k7h2fa3.3ar3a3r3a.8a2k4h3fa4k4h3fa4k4h3fa3.4r3a3r3a2.9f3h4f8h4f8h4f4.5r2a3r3a3.8k.f2kf3kf3kf3kf3kf3kf3kf3kf2.k.3ora3r3a3r.8k2.fk2f2k2f2k2f2k2f2k2f2k2f2k2f"
				  "2k2.2k2.2" },
				{ 12, 60, 45, 32, 45,
				  ".32t2rn.55tvtr2n.54rt2rnj.54r4nj.51i3n4j2e.48i5o3k3e2d.20owomkhf.18i8e6d2.20owomkhf.16i3w2i5e5d3.7rtvtrn.7owomkhf.14ia9ie5d4.6rtvtrn.8owomkhf.12iw3a3w3a2e5d4b.5nrtrnj.9owomkhf.11w5"
				  "aw5a2e4d4b.5a6.10owomkhf.9w13a2e3d4c.6kwmh.11owkakhf.8aw13a3e2d4cb.5kwmh.12ow2mkhf.7awa2w4a2w4a3ed5cb.5kwmh.12owomkhf.7awa2w4a2w4a3ed4c2b.5kwmh.13owomkhf.6awa2w4a2w4a3d5c2b.5kwmh.1"
				  "3owomkhf.6aw13a3d4c3b.5kwmh.14owomkhf.6aw5aw5a3d5c3b.5kwmh.14owomkhf.7ao3a3o3a3d5c4.6kwmh.15owomkha.6da11d5c2d2b.6kwmh.15owomkha.4r5t5v5t5r4n3q3kwmhp.14owomkha.4r5t5v5t5r4n3q3kwmhp"
				  "2.13owkakha.4a27q3p6.13owowkha.5p26aqpaqlaql.13owomkha.5p26aqpaqlaql2.13owomkha.4p26aqpaqlaql2.12owomkha.4p27aqpaqlaql2.12owomkha.4p27aspaslasl3.11owomkha.4l32g6.11owomkhaw4r5t8v8t"
				  "7r8n4.9owomkham4rar3t2at5av5avt4at2r3ar4nan2.9owomkhak4n5r8t8r7n8j4.8owkakhaf5a40.8owowkha.6a2o3m2ka6o3m2ka6o3m2ka3.11owomkhf.6a2o4m3ka4o4m3ka4o4m3ka3.10owomkhf.5a2o2w2om3kfa2o2w2o"
				  "m3kfa2o2w2om3kfa3.8owomkhf.6a2o5m3kha2o5m3kha2o5m3kha3.8owomkhf.6a2mo3m3k2ha2mo3m3k2ha2mo3m3k2ha3.7owomkhf.7a2m4a2mk2ha2m4a2mk2ha2m4a2mk2ha3.3a3t3a3t2.7a2m6k2h2a2m6k2h2a2m6k2h2a3.3"
				  "a2t3a3t3.7a2k7h2fa2k7h2fa2k7h2fa3.3ar3a3r3a.8a2k4h3fa4k4h3fa4k4h3fa3.4r3a3r3a2.9f3h4f8h4f8h4f4.5r2a3r3a3.8k.kf3kf3kf3kf3kf3kf3kf3kf3k.5ora3r3a3r.8k4f2k2f2k2f2k2f2k2f2k2f2k2f2k2f2k2"
				  ".4" },
				{ 13, 65, 25, 32, 25,
				  ".20f15e9.36fh8f12e11c2.27f2h13f2e4f5e10c6.21f3h14fe5f6ce9c7.17f5h5j6h4fe4f5ec3e7c9.14f5h5j7h5e4f4e2c4e6c10.12f6h6j6h5e2i3gde3c4e6c10a.10f8h6j2h2f2h4fgi3gdbe2c2e8c10a2.9f9h7f9g5dbe1"
				  "2c9a3.8f11h6f5e4d5b2fe10c10a4.7ef14h4f9b3e2c8e3c10a4.7ig2f23e2f4c9e2c10a3ig2.5ikigdf19e4f2e6c6ec11a2ikigd.4i2g2dg2f15e5f3c3e6c2e2c10g2di2g2d.4g3d2gd2ig2df7e7f2e2c4e8c6ig2digdig3d2."
				  "4d4bdbig2di2g2dig2de4ce5c5e5ig2dig2dg2digdb2d4b.5b3e3b2db2g2dig2di2g2dig2dig2dig2dig2dg2dig2dibdb3a4b3.5gdkige7bdb3db2g2dig2dig2dig2dig2dibdb3db2c2a6gdkig.4gdkige15bdb3db3db3db3db2"
				  "c8a7.gdkig.4gdkig.2e26c14a6.3gdkig.4dkigd.4e20c16a6.5dkigd.3dkigd.9e11c20a3.10dkigd.gdkigdk.13c24.14gdkigdkd7.51d14.51d7" },
				{ 13, 69, 17, 34, 17,
				  ".18f2hf17e12.30f2h15fe5f6e11c6.19f4h7j5h5f2e3ig2f4c3e9c9.12f7h6j7h6ei2kigdbe3c5e6c10a2.8f9h9f6h2f2gi2g2dbe2ce10c11a3.6f13h5f6e5g4db2fe12c11a4.5ig2f26ed3b2ec9e3c11a3ig2.3ikigdef18e6"
				  "f3c3e6c4ec12a2gikigd.2i2g2dgdig2dig2digf5e11c5e7c4gdig2dig2digdi2g2d.2g3d3ig2dig2dig3dig2dig2dig2dig2dig2dig2dig2digdig2dig2dig2bg3d2.2d4b4db3db3d2ig2dig2dig2dig2dig2dig2dig2dig2b3"
				  "db3db3d.d4b.3b3.6e7b3db3db3db3db3db3db3db3dca6.7b3.3gdkig.12c30a2.13gdkig.2d5.57d5.2d5.57d5.2d5.57d5.d5.59d5" },
				{ 14, 54, 68, 27, 5,
				  ".24t3r2l.47t4r3l.45t2v2tr3lg.44t5r3lg.44rt3r3l2g.44r4g2rl2g.44r6l2g2.44l7g3.45l4g4.47g6.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48c6.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwn"
				  "if.48fkwnif.48fkwnif.48c6.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48c6.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.48c6."
				  "48fkwnif.24n4cn2.15g10.15i2ci4n4ckn2.14t2v2tr3l2.14i2fci4n4ck2n2.12t3v2tr3l3.12i2f2ci4n4c2k2n3.10t3v2q2r2l3.10i3f2c2i4wn3wck3n3.9t3s3q2ol3.9i3f3ci4kw5ck4n4.7t2s2usq2odl2.7i4f4ci4kw"
				  "6ck5n4.4t3s4q2ojl3.4i4f5ci5kw6ck7n4.2t3q6ojl3.2i4f7ci4k2.w6ck8n4t3q5o2jl3i4f8ci5k.2w4n2c2k10n2t2o6jdl2i2f10c2i4k2.3wn5c2k11t3do2j2dl3if10c2i5k.4w2n5ck11t3v2d2r2l3if10ci5k2.5w2n4wck"
				  "10t3v2tr3l3i2f8ci5k2.7wn3w3c2k9t2v2tr3l2i3f6c2i6k.9wnw5c2k8g10i4f4c2i6k.11w7c2k7i14f3c2i6k.12w6n3c2k5i15c2i7k2.14w3n6c3k2i12c3i8k.17w2n5w3c5i6c5k3i5k2.19w2n4w5k2c8k7i4k2.21w3nw6k4n"
				  "5k9iw2k.24w7k5n5k8w3.28w5k5n5k5w4.33w5k2n6w5.40w10.22" },
				{ 14, 54, 67, 19, 5,
				  ".16t3r2l.47t4r3l.45t2v2tr3lg.44t5r3lg.44rt3r3l2g.44r4g2rl2g.44r6l2g2.44l7g3.45l4g4.47g6f.48fkwnif.48fkwnif.49kwnif.49fkwnc2.48c5f.48fkwnif.48fkwnif.48fkwnif.49fkwnif.48fkwnif.48fkw"
				  "nif.48fkwnif.48fkwnc2.49c3nif.48fkwnif.48fkwnif.48fkwnif.48fkwnif.49fkwnif.48fkwnif.48fkwnif.48fkwc3.48c3nif.49fkwni.49fkwnif.48fkwnif.48fkwnif.48fkwnif.23i2.24fkwif.18i2ci4.24fkwn"
				  "if.16i2fci4.24fkc4.16i2fci4.24c2wnif.g.13i2f2ci4k.23fkg7.11i2f3ci4k.21g7r2l2.10i3f3ci4k.21g2v2t2r3l3.8i3f3ci5k.21t2v2t2qr2l3.7i3f4ci4k2.5n2.14t3vs3q2rl3.5i3f5ci4k.wn3cn3.13t3su2sq2"
				  "ol3.3i3f6ci5k.n4ck2n3.11t3s4q2odl3i4f7ci4k2.n4c2k2n4.9t2q2s2q2o2jl2i3f8c2i4k.2n5ck4n5.6t3q5ojdl2if10ci5k.3n3w2ck5n9t3oq2o3jrl2if9ci5k.4w5c2k8n6t3o3j2drl2i2f7c2i4k2.4w6c2k13t3vdjdr3"
				  "l2i3f5c2i5k.5w7c2k13t2v2t2r3l2i4f3c2i5k2.6w5n2c2k12t2v2t2g5i4f2c2i5k2.8w3n4c2k12g8i7c2i6k.10wn6c2k11g3i11c2i6k.12wn5w2c2k9i12c2k3i4k.14wn3w5c2k7i10c2k5i3w.16w8n2c3k4i7c3k8w2.18w6n5"
				  "wc11n2k8w2.20w5n5w5k5n5k5w3.23w3n5w5k5n5k3w3.27w3n3w5k5n5kw3.31w9k5n3w4.36w15.21" },
				{ 14, 53, 66, 11, 5,
				  ".8t3r2l.46t4r3l.44t2v2tr3lg.43t5r3lg.43rt3r3l2g.43r4g2rl2g.43r6l2g2.43l7g3.44l4g4f.45g6if.47fkwnif.47f2kwnif.47fkwnic.47fkwc3f.47c2wnif.47fkwnif.48fkwnif.47fkwnif.47fkwni2f.47fkwni"
				  "f.47fkwnif.48fkwc3.47fc2nif.47ckwn2if.47fkwnif.47fkwnif.48fkwnif.47fkwnif.47fkwn2if.47fkwnc2.47fkc3f.25i.22ckwnif.22i4.21fkwnif.19i2ci4.21fkw2nif.18ifci4k.21fkwnif.17i2fci4k.21fkwn"
				  "if.17i2fc2i4.22fkwnif.15i2f2c2i4k.21fkwnif.15i2f2c2i4k.21fkwc3f.13i2f3ci4k2.22c2wnig4.9i2f4ci4k2.22fkwg4l2.9i2f4ci4k.23g4r4l2.7i2f5ci4k.22g3vt2r3l3.5i2f6ci4k.22t2v2ts2q2l4.3i2f6ci5"
				  "k.22t2v2susq2ol3.i3f7ci4k2.22t3s2usq2o2l3i2f8ci4k.23t3qs3q2ojl3f9ci5k.23t3q5o2jl3if8ci4k2.7n3.13t3q4o2j2l3i2f6ci5k.5n2ckn5.11t3o4j2drl2i3f4c2i4k2.3wn3c2k2n14t3dj4dr2l2i4f3ci5k.5n4c"
				  "2k5n11t3v2t2r3g2i5fci5k2.5n5c2k16t2v3t2g4i5ci5k2.6wn3w2c2k15t3vg4i7ck2i4w.8wnw4c2k15tg4i8ck5iw.9w7c2k15gi9c2k6w2.10w6n2c2k13i9c2k6w2.12w4n4c3k12i5c3nk6w2.14w2n6w2c3k9i2c4n3k5w2.16w"
				  "2n5w5c12kn6k2w2.19w3n2w6n4w5k5n5kw2.22w8n5w5k5n4w2.26w6n5w5k5n2w3.29w4n5w5k3w4.35w15.45w2.28" },
				{ 14, 53, 63, 5, 5,
				  ".2t3r2l.46t4r3l.44t2v2tr3lg.43t5r3lg.43rt3r3l2g.43r4g2rl2g.43r6l2g2.43l7g3.44l4g4if.44g6nif.47fkw2nif.47fkwni2c.46f2kwc2f.47fc2wnif.47ckwnif2.46f2kwnif.47fkwn2if.47fkwnif2.46fk2wni"
				  "f.47fkwn2c2.47fkc2if2.46fckwnif.47fkwn2if.28i.18fkwnif.26i3.18fk2wnif.24ci4.18fkwni2f.21ifci4k.18fkwnic.20i2fci4k.18fkw2c2f.19i2fc2i4k.18fc2ni2f.18i2f2ci4k.18c2kwnif.18i2f2ci4k.19f"
				  "kw2nif.16i2f3ci4k.20fkwni2f.15i2f3ci4k.20f2kwnif.15i2f3ci4k2.20fkw2nif.13i2f4ci4k2.21fkwnic2.g.10i2f4ci4k2.21f2kc2ifg3.8i2f5ci4k.23fcwng3rl2.6i3f5ci4k.24fkg2r3l4.4i2f6ci4k.24g3tr4l"
				  "4.2i2f7ci4k.23g2v2t2sq3l4i2f7c2i4k.23gtv2ts3q2ol3if8ci4k2.23t3vsu2sq2odl2if8ci4k.25t2vs4q2ojl3if6c2i4k.25t3q5o2jl3i3f4ci4k2.25t3q4o2jdrl2i5fc2i4k.26t3o5j2r2l2gi5ci5k.27t3dj4r4g2i4c"
				  "k2i3w.28nt3v3t2rg3i4c2k4iw.12n4.8n6t3v3tg2i6ck5w.11ckn15k4t3vg3i6ck5w2.10n2ck6n4k10tg3i7ck6w.9wn4c2k19g2i6c2k6w.11n5c2k19i6c2n2k4w.12n5w2c2k17i4c2n5k2w2.13n3w4c3k16ic3n6kw2.15w7nc4"
				  "k11c4k3n5w.17w6n5c13wk6n2w2.19w5n5w5n5w5k5nw2.22w3n5w5n5w5k4w2.26w3n3w5n5w5kw3.30w9n5w7.35w15.45w.29" },
				{ 14, 58, 58, 5, 5,
				  ".2t3r2l.51t4r3l.49t2v2tr3lg.48t5r3lg.48rt3r3l2g.48r4g2rl2g.48r6l2g2.48l7g3f.48l4g4nif.48g6wn2if.51f2kwn2c2.51f2kwc2if.51f2c2n2if.51c2kwn2if.51fk2wn2if.32i2.17fk2wni2f.30i4.17fk2wni"
				  "2c.28ci4k.17fk2wncif.26ici5k.17fk2cni2f.24i2fci4k.18fckwni2f.23i2fci5k.18fk2wni2f.22i2fc2i4k.19fk2wni2f.21i2f2ci4k2.19fk2wni2f.20i2f2ci5k.20fk2wnicf.19if4ci4k.21fkw2ci2f.17i2f4ci4k"
				  ".22fkcwnif2.16i2f4ci4k.23ckw2nif2.15i2f4ci4k.24fkw2nif2.14i2f4ci4k2.24fkw2nif2.12i2f5ci4k2.25fkw2nic2.g2.8i2f5ci4k2.26fkw2c2fg2l3.5i2f6ci4k2.27fkc2ng2rl4.4i2f6ci4k2.28c2wg2r3l5.i2f"
				  "7ci4k.29cfg2tr4l5i2f7ci4k.30g2vt2s3q2l4f8ci4k.29g2v3su2sq2ol3i2f6ci4k.29gt2v2s4q2odl3i4f2ci5k.30t3q2s2q2o2dl3i6ci4w.31t3q6ojdrl2gi4c2k2i2w.32t3oq2o3jr3g2i4ck5w.32t3o4j2dr2g3i3c2k4w"
				  ".34t4dj2t3g2i5ck5w.35t4v3tg2i5c2k4w2.34n2t4v2g2i5c2k5w.33n4k2t3g2i6cnk4w.31n5k6g2i6cn3k2w2.22n11k10i6cn5kw.22n9k14i3c2n6w.22ck23i2c2k2n4w.22n2c2k21c2k5n2w2.21n5c2k17c3wk6w2.21n6w2c"
				  "3k11c4w3k5w.24n5w5c12nw6k2w2.26wn2w5n5w5n5w5kw2.28w7n5w5n5w6.31w6n5w5n5w4.35w4n5w5n3w4.40w15.22" },
				{ 14, 62, 53, 5, 5,
				  ".2t3r2l.55t4r3l.53t2v2tr3lg.52t5r3lg.52rt3r3l2g.52r4g2rl2gf.40i2.9r6l2g2if.38i4.8l7g3i2f2.36i5k.7l4g4wn2ifc.34ci6k.7g6k2wn2cif.32ifci5k2.12fk2wcn2if2.30i2fci5k.13f2c2wn2i2f.29i2fc2"
				  "i4k2.14ck2w2ni2f2.27i2f2ci5k.15f2kw2n2i2c.26i2f3ci4k2.16fk2w2nc2f2.24i2f3ci5k.17f2kw2cnif2.23i2f4ci4k.18f2kcwn2i2f.22i2f4ci4k2.19ck2w2n2if2.20i2f4c2i4k.20f2k2wn2i2f.19i2f5ci4k.22fk"
				  "2w2nicf2.17i2f5ci4k.23f2kw2cni2f.16i2f5ci4k2.24fkc2wni2f2.14i2f5ci4k2.25fckw2n2if2.13if6c2i4k.26f2k2wn2i2f.2g2l.6i2f7ci4k.28fk2w2n2c2fg2l4.3i2f7ci4k.29f2k2wncig2rl6.i2f7ci4k.31fk2c"
				  "wg2r4l5if7c2i4w.32fckwgtr2s2q2l4i3f4ci4w2.34fg2t2sus2qo2l3i6ck2i2w2.34g2v2s2us2qo2l4i5ck4w.35gv3qs3q2o2r2l2gi4ck4w.35gt2vq6ojr3g2i3c2k4w.36t3oq3o3jr3gi4ck4w2.37t3o4j2dr2g2i4ck4w.38"
				  "t4j4dt2g2i4ck5w.39t5v4tgi5ck4w2.40t6v2g2i4cn3k2w.41n2t5g2i4c2n4w2.40n3k3tg2i5cn5w.39n3k8i4ckn4w2.38n3k10i2ck3n3w.37n3k12ic2k4nw.35n5k13ck6w2.30n7k14c2w2k4w2.31n4k16c2w4k2w2.31ck17c"
				  "3nw8.31n2c3k11c4n3w7.32n5c12w2n5w5.32n6w4n5w5n5w3.34n5w5n5w5n4w3.37n3w5n5w6nw3.40w7n5w7.45w14.22" },
				{ 14, 91, 105, 46, 6,
				  ".36n3w7n4k4i2.70k3n3w2n3k5i3f2.70k3n3w2n3k5i3f2.70k3an2w2n3k5i2af2.70k3n3w2n3k5i4f.69k4n2w3n3k5i4f2.68k4n2w3n3k5i4f2.68k3n3w3n3k5i4f2.68k3nanw3n3k5i2aif2.68k3n3w3n3k5i4f2.67k4n3w3n"
				  "3k5i5f2.66c25.71mpm2h2ebmh2e2b2.75mpm2h2eb.hmh2e2b2.74mpm2h2eb.hmh2e2b2.74mpm2h2eb.hmh2e2b2.73mpm2h2eb.3hmh2e2b2.72mpm2h2eb.3hmh2e2b2.72mpmh3eb.3hmhe3b2.71mpm2h2eb.5hmh2e2b2.70mpm2"
				  "h2eb.5hmh2e2b2.70mpm2h2eb.6hmh2e2b2.68mpm2h2eb.7hmh2e2b2.68mpm2h2eb.7hmh2e2b2.67mpm2h2eb.9hmh2e2b2.66mpm2he2b.9hmh2eb3.66mpm2h2eb.9hmh2e2b2.65mpm2h2eb.11hmh2e2b2.64mpm2h2eb.11hmh2e"
				  "2b2.64mpm2h2eb.11hmh2e2b2.63mphmh2eb.13hmehe2b2.62mpm2h2eb.13hmh2e2b2.61k7f4.11k7f4.58fkwnk2i2f2c.11fkwnk2i2f2c.58fkwak2iaf2c.11fkwak2iaf2c.57fkwnk2i2f2c.13fkwnk2i2f2c.56c11.13c11."
				  "56mpm2eheb.17hmh2beb2.57mpm2h2eb.19hmh2e2b2.56mpm2h2eb.19hmh2e2b2.56mpm2h2eb.19hmh2e2b2.55mpm2h2eb.21hmh2e2b2.54mpm2h2eb.21hmh2e2b2.54mpm2h2eb.22hmh2e2b2.52mpm2h2eb.23hmh2e2b2.52mp"
				  "m2h2eb.23hmh2e2b2.51mpm2h2eb.25hmh2e2b2.50mpm2h2eb.25hmh2e2b2.50mpm2h2eb.25hmh2e2b2.49mpmh3eb.27hmhe3b2.48mpm2h2eb.27hmh2e2b2.48mpm2h2eb.27hmh2e2b2.47mpm2h2eb.29hmh2e2b2.46mpm2h2eb"
				  ".29hmh2e2b2.46mpm2h2eb.30hmh2e2b2.44mpm2h2eb.31hmh2e2b2.44mpm2he2b.31hmh2eb3.43mpm2h2eb.33hmh2e2b2.42mpm2h2eb.33hmh2e2b2.42mpm2h2eb.33hmh2e2b2.41mpmp47b.40mphm47b.40mpmh47b.39mpm2h"
				  "47b2.38mpm2e47b2.38mpm2b47eb2.36mpm2h2eb.39hmh2e2b2.36mpm2h2eb.39hmh2e2b2.34k7f4.38k7f4.31fkwnk2i2f2c.38fkwnk2i2f2c.31fkwak2iaf2c.38fkwak2iaf2c.30fkwnk2i2f2c.40fkwnk2i2f2c.29c11.40"
				  "c11.30mpm2h2eb.43hmh2e2b2.31mpm2h2eb.45hmh2e2b2.30mpm2h2eb.45hmh2e2b2.30mpm2h2eb.46hmh2e2b2.28mpm2h2eb.47hmh2e2b2.28mpm2h2eb.47hmh2e2b2.27mpm2h2eb.49hmh2e2b2.26mpmh3eb.49hmhe3b2.26"
				  "mpm2h2eb.49hmh2e2b2.25mpm2h2eb.51hmh2e2b2.24mpm2h2eb.51hmh2e2b2.24mpm2h2eb.51hmh2e2b2.23mpm2h2eb.53hmh2e2b2.22mpm2h2eb.53hmh2e2b2.22mpm2he2b.54hmh2eb3.20mpm2h2eb.55hmh2e2b2.20mpm2h"
				  "2eb.55hmh2e2b2.19mpm2h2eb.57hmh2e2b2.18mpm2h2eb.57hmh2e2b2.18mphmh2eb.57hmehe2b2.17mpm2h2eb.59hmh2e2b2.16mpm2h2eb.59hmh2e2b2.11nw6n3k3i.58nw6n3k3i.4k2n2w2n2k3i3f.57k2n2w2n2k3i3f.4k"
				  "2n2w2n2k3i3f.57k2n2w2n2k3i3f.4k2n2w2n2k3i3f.57k2n2w2n2k3i3f.3k2n2w3n2k3i4f.55k2n2w3n2k3i4f.2k2n2w2n3k3i4f.55k2n2w2n3k3i4f.2k2n2w2n3k4i3f.55k2n2w2n3k4i3f.k3n2w2n3k4i3f2.53k3n2w2n3k4"
				  "i3f2k2n3w2n3k4i4f.53k2n3w2n3k4i4fc19.53c19" },
				{ 15, 42, 34, 21, 34,
				  ".6u11t10r9.12m30.11utrmjp21utrmj.9utrmjn25utrmj.7utrmjn25utrmj.6utrmjn27utrmj.4utrmjf29utrmj.3utrmjk29utrmj.3utrmjk29utrmj.3utrmjk30utrmj.2utrmjk30utrmj.2utrmjf30utrmj.2utrmjh10m10"
				  "h10utrmj.2utrmjh10u3t3r4h10utrmj.u15tu3t3r4t31ru3t3r20j16u3ta2r4j16u3jmjn4k6u3ta2r4k2h8u3jmju2trmjn4k6u3t2ar4k2h8u2trmju2trmjn4k6u3t2ar4k2h8u2trmju2trmjf10u3t3r4f10u2trmju2trmjp4n7"
				  "u2t3r3n3k8u2trmju2trmjn4k8ut3r2k4h8u2trmju3jmjn4k9t3rk5h8u3jmju2trmjn4k10t2k6h8u2trmju2trmjn4k11hk6h8u2trmju2trmjf30u2trmju2trmjp4n18k8u2trmju2trmjn4k18h8u2trmju3jmjn4k7hk10h8u3jmj"
				  "u2trmjn4k7hk10h8u2trmju2trmjn4k7hk10h8u2trmjr21m21j42" },
				{ 15, 42, 38, 21, 38,
				  ".2n38.4k38.4k38.4f3a32f3.4f3a32f3.4f3a32f3.4f3a32f3.4f3a21e2a9f3.4f3a7q2ra4t2r2tri2eda8f3.4f3a5ts2qor2t3utrtei2edbra6f3.4f3a5qs2qogrmr4t2e4dbrmja4f3.9t2rq4ogrm2r2tr3d3cjrmtr2.11tr2"
				  "tutro3lm2j2mjtmr2mb2j2mjutrmj.7t2utrmjr2mg2j3r2mjr3j6mjr2tr2.7r5mjm2j2m2r2m2j2mr2m2j2m2j2t2utrmj.5mrtr2j4r2mj.j6mj3uj4.r5mj.5t2utrmjr2m2j2.m10r3mj.mr2m2j2.5r5mj.j3.3u3t3r5m2j2.3j3."
				  "5u15tu3t3r4t31ru3t3r20j16u3ta2r4j16u3jmjn4k6u3ta2r4k2h8u3jmju2trmjn4k6u3t2ar4k2h8u2trmju2trmjn4k6u3t2ar4k2h8u2trmju2trmjf10u3t3r4f10u2trmju2trmjp4n7u2t3r3n3k8u2trmju2trmjn4k8ut3r2k"
				  "4h8u2trmju3jmjn4k9t3rk5h8u3jmju2trmjn4k10t2k6h8u2trmju2trmjn4k11hk6h8u2trmju2trmjf30u2trmju2trmjp4n18k8u2trmju2trmjn4k18h8u2trmju3jmjn4k7hk10h8u3jmju2trmjn4k7hk10h8u2trmju2trmjn4k7"
				  "hk10h8u2trmjr21m21j42" },
				{ 16, 82, 52, 41, 52,
				  ".9q2.3q2.74lzl.3qzq.72lzl.5qzq.70lztl.5qz2q.68lz2tl.5qz3q.45q.4q.15lz2tl.7qz3l.43l2.4q2.13qz3tl.7qz4l.41lzl.4qzq.11lz3t2l.7lz4ti.39lztl.5qzq.10lz3t3l.5lz4t2i.38iz2i.6qz2q.9lt4z2tl."
				  "3lz3t3ri.36qlz2ti.6qz3l2.8lt4z2tl3z3t2r2i.36qz3tri.7qz4l.8lt4z7t2r2i.37lz3t2i.7lz3ti.9lt4z5t2r2i.18o2e2.16lz2t3i.6lz4ti.10lt2z5t2r2i.16o3wxywe3.13lt4ztl.4lz3t2ri.11lt2zt4r2i.15o2xy"
				  "2xy2xjy2n2.11l2t3z2tl2qlz3t2r2i.12it4r3i.15ow2xy8wu2n.12lt3ztz6t2r2i.14ir5g.15ow4y3xy4u4n.12lt3z6t2ri2.16iv3g.15ow5xy2wxy2xu5n.12lt2z4t3ri.18iv3ng.13ow6xyxw2x2u7g.12ltz2t4ri.19pv4g"
				  ".13ow13u7g.13it4r2i.21pv3g.13nw12u7n2g.13ir4i2.21pv3p.12nw11u8n3g.13iv2ri.23pv3g.12nu3w5u9n5g.13iv3i.23pv3g.12nu20n2vg.12pv3g.23pv3ng.10eu8wvx3wu8nv2b.11pv3g.23pv3ng.9cv2u2w5x5v2u3"
				  "n4vrafb2.9nv2ng.23ov4ugn.5b2jv2u5wx6v3n7radf2c.7nv3ng.23nv3u4n3cbjf2v8x6v6n2ra3f4c2.n4uv3ng.23nw2u10fda2v6x6v4n2a6rf4uwgw6u2ng.23gu12f2a3fnav4x3v4n2ara4df5wx2vu2w3u3g.24gu5nuxvu2f3"
				  "a6v10n2a6f4dfx2v2nu6ng.24gn6vxv3f2jfa4rav7n4a5f5dv5n8vgp.21gvxvn4x2v3f2j2fa5nv3n6ra2n3f6v6n6v3p.20px3vrvnvxvnv2f5r2va2t2n7rtr2vnrf6vn2xv2n2v3n2v3p.19px2vn2v2x2vr2nf4jz2tvt4r9n2t2rf"
				  "5na2vxv2n2v3ngv3p.17px3vg3vx2vd2rf4jzt2v13n2rt2rd6a2vxv2rg2v2g.gv2p.17pvx2g.3gxvnfd2f5t2r2v3xv8nr2t2rd7advxvg.2gxg.2pvxp.15pvx2vp.3pxvb2d2f5r3f2v2x2v7ndr3fd9v3i.2pv2p.pvxp.14pxvx2p"
				  ".4pvg.2bd2f10v4nv3n2d15bv2p.2pv2p.2pvxp.13pvx2vp.4pvp.3b4d9n3rdr2d13b4.bxp.3pvp.3pvp.12pxvxvp.4pxvp.7b5d19b5.5bxp.3pv2p.2pv2p.11pvx2vp.4pxp.13b19.10pxvp.3pvp.3pv2p.9hxvxvg.5pvp.43p"
				  "vp.3pv2p.3ivi.9hv2xvg.4pxvp.43pvp.4pvp.3iv2i.7pvsmng.5pxp.45pvp.3pvp.4irh.2h.4hs5gh.3pvp.45pvh.2hv3p.2hs3h3k.3hs4m2h.2gxvg.44ps3h2shv2g.gs5mhkh3m4h3.3gvg.44ks5mh.gv2g.hmh4.ks4m2h.2"
				  "h2.2gng.45k3h3.3gng.2h.6h2m3h2.3k2gs2mg.52gs3gh2.8h3.5ks4m2h.50ks5mh.17k2h4.52k3h3.6" },
				{ 16, 82, 53, 41, 53,
				  ".64l2.4q2.73lzl.4qzq.71lztl.4qz2q.17q2.3q2.45lz2l.6qz2q.15l2.5q2.43lz2tl.6qz3q.13lzl.5qzq.41qz3tl.6qz4l.11lztl.5qz2q.39lz3t2l.7qz4l.8qlz2l.7qz2l2.37lz3t2l.6qz4ti.7qz3tl.7qz4l.36lzt"
				  "5l.4qz4t2i.6lz4tl.7qz4ti.35lt4z2tl.2qz4t2ri.6lz3t3l.5qz4t2i.36lt3z2t2l2z4tr2i.7lt4zt2l.3qz4t2ri.16o3e.17lt4z7tr2i.9lt3z2t2l2qz4t2ri.14o3w4e3.15lt3z5t2r2i.11lt3z2tz6t2ri2.12o2yxwyxw"
				  "xyjwen.14lt2z4t2r2i.13lt4z6t2ri.13owxy2xy2xjyxu3n.14lt6r2i.15lt2z5t2r2i.13ow2xy5jyjwu4n.14it3r3i.17ltz4t2r2i.13ow4y3xy4u6n.14ir4i.19it5r2i.13ow5xy2wxy2wu7g.13iv3i.21ir5g.14nw5x3w2x"
				  "yu8g.13iv3g.22ir4g.13nw13u8ng.12pv3g.22iv3ng.13nu3w8u9n2g.12pv2ng.22iv4g.12nxu19n3g.12pv3g.23pv3g.12nvu18n4g.12pv3g.23pv3g.11gv2uw7x3vu4n6ug.11pv2ng.23pv3ng.9grv3u4wx5v2u6n3vfc2.8n"
				  "v3ng.23ov3nugn.5c2a2nv6x6v3u6n2vf3c.7nv3ng.23nv3u4g2nc2j2fa2v2nv2x7v4n5v4f3c2.o2n2uv3ng.23nw2u6xvu2f3a5rv2x6v4n4rn2a2f3uwnw7u2g.23gu6nx2v2uf2jfa5nv3x2v5n3a2raradf3uw7u4g.23gu2n2un2"
				  "x2v3f2j2fa4rv9n3a4ra2f4ux2u8ng.22nxun5vxv4f2j3fva3v8n3a7f4dvx2vn7g.23gv4n3vxvnv2f2j4v2r2tv4n6a5df4dv5n7g.g.20gxvrx2v3x2vdrnf5jxvt2ztn7va3rarf6v5n5v3gvp.19gvnvxvngvxvnfdnf4jz2v4r13t"
				  "2rdf4v3xv2rnv8p.17pxvgx2vg.gxvnfd2f4jztrv2x2v6r4nrt2rd5nanv8xv4p.16pxvg.gvng.gxvbd3f5t2r2vx2v8n3rt2rd6a2v3ng3pv5p.16pxvp2xvg.2pvb.bd2f5r3f2vxv7n3dr3fd6a2vxvg.4pxv4p.14pxvp.pv2g.gxv"
				  "b.2bd2f9v3nv5nd13adv3g.4pxv4p.14pvp.2pvp.2pxp.4b4d9rd2n3rd13b4xvp.5pxv4p.12pxvp.pxvp.2pvp.8b6d17b6.4bvp.5pv5p.12pvp.2gxg.2pxvp.14b17.10pxvp.5pv5p.10pxvp.2gvg.2pxp.43pvp.5pxv4p.10hv"
				  "h.2gvng.2pvp.43pxp.6pxv4g.5k.3h2.3gvg.2hxvh.43pxvp.5hv5g.5k2h2smh3xvg.2hvh.45pvp.5hv2n2v2h.4ks5m2xvs2h2m2h.45pvp.5hm3s3h.5kh2mh2vxvhs6h.44pvp.4hs6mh.8h.2hvh.h2m4h.45hvh.3hmsm4rvh.2"
				  "h.4h3sm2h.2h4.46hvh.4h4m5h3.4ks5mh.51hm2h3.5hs5mh.5kh6.49khs5h.5h2m2h3.62khsm3h2.7h2.67h4.15" },
				{ 16, 82, 54, 41, 54,
				  ".11i.i.78izi2.78itrzi.76iztrz2l.74lz2r2z2l.51i.22lztritz2l.49iti2.19qz2ti.iz3l.47izrz2l.17lz3triz4ti.46izrtzl.17lz3tr2tz3ti.45lztrtz2l.16lt4r2z2t2ri.44qz2trtz2tl.15lt4r2z2t2ri.43qz"
				  "3trtz4l.15lt4z3tri.44lz3trtz4i.15lt2z4t2ri.43lz3t2rtz3t2i.14ltz5t2i.44lt5rtz2t2ri.15iz3t4i.21o2e3.19lt4rtzt2ri.16it5r2i.18o3wxywxe2n.16lt6zt2ri.17ir5i.17o2xy2xy2xjy2un2.15lt2z4t2i."
				  "19iv3i.17ow2xy5jy2wu3n.14ltz5tri.19iv4i.15ow4y3xy4u5n.13iz4t3ri.19pv4p.14ow5xy2wxy2xu6n.13it5r2i.19pv4p.14ow5xyxw2x2u7g.13ir6i.21pv3p.13ow13u8g.13iv2r2i.22pv3p.13nw12u8ng.13iv3i.23"
				  "pv3p.13nw10u9n2g.13pv3g.23pv3g.13nu5w2u11n4g.12pv3g.23pv3g.12nu17n6g.12pv2ng.23pv3ng.10bxu5w3x4vu7n2v2g.11pv2ng.23pv3ng.9bxvu2w5x5v2u7nv2fb2.8nv3ng.24nv3ugn.5b2dv4n2u2x6v3un5v2nf3c"
				  ".7nv3ng.23nv2u5n3c2jfa2nv5x7v5n5radf3c2.n4uv3ng.23nw2u10j2a3v2nv2x6v4n3r3aradf3uwgw6vung.23gu12f3a6v3x3v5n2a4radf4wx2vu2w2u4g.24gu5nuxvu2fj2fa5nv9n2ara4df3dfx2v2nu6ng.24gn6x2v3f2j2"
				  "fa5v7n4a6f4dv5n8vgp.21gvxvn4x2v3f2j3fn2a2rv3n6a6f6v6n6v3p.20px3vrvnvxvnv2f5jtv2nrn10an2r2f6vn2v3n2v3nv4p.19px2vn2v2x2vr2nf4jz2vxn12v3t2rdf4na2vxv2n2v3ngv3p.17px3vg3vx2vd2rf4jztx2n1"
				  "2v3t2rd6a2vxv2rgv3g.gv2p.17pvx2g.3gxvnfd2f5t2x2n12v2nrtrd7advxvg.gvxg.2pvxp.15pvx2vp.3pxvb2d2f5r2x2v2n9v3nr2fd9v3i.2pv2p.pvxp.14pxvx2p.4pvg.2bd2f6v5n2a3n2v3n2rd11bv2p.2pv2p.2pvxp.1"
				  "3pvx2vp.4pvp.3b4d4v13n4d8b4.bxp.3pvp.3pvp.12pxvxvp.4pxvp.7b5v10n6d3b5.5bxp.3pv2p.2pv2p.11pvx2vp.4pxp.13bg2n10gb5.10pxvp.3pvp.3pv2p.9hxvxvg.5pvp.16g3n4g3.17pvp.3pv2p.3ivi.9hv2xvg.4p"
				  "xvp.19g4.20pvp.4pvp.3iv2i.7pvsmng.5pxp.45pvp.3pvp.4irh.2h.4hs5gh.3pvp.45pvh.2hv3p.2hs3h3k.3hs4m2h.2gxvg.44ps3h2shv2g.gs5mhkh3m4h3.3gvg.44ks5mh.gv2g.hmh4.ks4m2h.2h2.2gng.45k3h3.3gng"
				  ".2h.6h2m3h2.3k2gs2mg.52gs3gh2.8h3.5ks4m2h.50ks5mh.17k2h4.52k3h3.6" },
				{ 17, 68, 32, 35, 8,
				  ".31m6l2.58m2u8l2.54m2u10s2l.30h3.19mu12s3l2.27ha3h5a.12mu12s5l.12h3.2h4.4ahapa4pa3h5.7lu12s6f.5h3.2ha3h2apa3.2a9pa5pa3.5lu12s8f.3ha4hapa4p2a5.2ha12pa3h.4ls2u10s6l2f.2hapa17.2a17h.3"
				  "fs4u7s7l3f.2ha17.5a15pahf2s6u4s8l4afhpa17.5a3.2a4.a6p2a2ls16l4a10.a5.2a4.5a2.3a4.a6p2a3s8ut2s5l3a2pa8.2a4.3a3.5a.4a3.2a11ls2u3v6ts6a11.2a4.4a2.10a3.2a4ha4pa4lsv6t3sl3apa10.3a3.4a.1"
				  "1a2.3a4.a10tv6t4a11.a3.4a2.16a2.4a2.2a6p2a2tv6t3lp2a9.a3.4a2.22a2.2a4pa5t2v4t4la10.3a2.5a.22a.3a3h2a4pt9l2a10.3a2.32a2h.2ha4t8l3a6.a3.4a.32a3.2a6lt3l5a6.3a2.37a2.3a8l5a7h.3a2.42a3t"
				  "2a4l3a4lpa2h.4a.42an2t2l2al4a3ltp2ah.50f2t2l8tplbfh.52ft9l2b.55bt4lt3l2db.50i2.3bel2pf2bld3b.3g.46iqihbpda2f.3bde2pbg2qg.45iq6k3f.bkq5kqg.47iq5k3g.bq6k2g.48i3g5.3g2k3g3.62g3.27" },
				{ 17, 67, 33, 34, 6,
				  ".30m6l.58m2u7l3.53m2u10s2l.51mu12s3l.49mu12s5l.48mu12s6l.46mu12s8f.45lu12s8f.44lu12s8lf.44ls4u5s10l3f.43ls17l5f.42lts9t2s6l4tf.42ltu7v5ts7ltf.42lts5v6t3s3l4t2f.40nt7v6t4l5t2lf.41ft"
				  "6v6t4ltl4t2f.41ft7v4t4l7tf.42fl4t10l3papl3f.39h2fa6lt7l3a5laf.34h5a5p2a2pt5l4a2pa6fh.h3.23h3.hapa3p2a3pa5pl5pa3pa4pa3hpa3.21ha3ha2pa16l3a15pa3h5a.10h5ap2a20l4a21pa2h.2h2.5hapa23ltl"
				  "8ta17pa3h2a2ha.3hapa21f2t10apa21p2a3.2a21.gag.2ft8lpda4qa9ha11.2a21.gakc2e2l2pf2l2pd2a4qa9.a13.a10.a4.a3.2gkq4k3f.2fk3q2ka2kga3.a4.2a12.2a3.2a3.2a4.a3.3gq5k3f.fkq5k2g.ga2.2a3.2a4.a"
				  "5.4a2.3a3.3a2.2a2.5g3k3g2.3gk5g2.3a2.2a3.3a3.2a4.4a2.3a2.4a2.2a2.8g3.6g5.6a.3a2.3a3.3a3.9a2.4a.37a2.4a2.4a2.9a.44a.5a.8" },
				{ 17, 68, 32, 35, 7,
				  ".31m6l2.58m2u8l2.54m2u10s2l.52mu12s3l2.49mu12s5l.49lu12s6f.27h3.3h2.12lu12s8f.25ha3h3a2h.h4.6lsu11s7lf.5h.4h3.2h4.4ahapa4p2a2hapa3.4ls3u8s8l2f.3h2ahah2pa3hapa3.2a15pa4.3fs5u3s10l4f"
				  ".fapa5pa5pa5.2ha17hf2s17l7fa20.2a21ls7u2tus6l3a22.5a4.a11p2a3s2u4v6ts6lapa20.5a3.2a4.a12l3sv6t3sl4a2pa8.2a4.2a4.5a2.3a4.a15tv6t4a4pa10.2a4.3a3.5a.4a3.2a11p2a2tv6t4apa13.3a3.4a2.10a"
				  "2.3a4.a6pa3t2v4t4lapa9.a3.3a3.16a2.3a3.2a4ha5t9l2a10.2a3.4a2.16a.5a2.2a4.ha3pt8l3a10.3a2.4a2.22a.3a3.2a6lt3l5a6.2a3.3a2.28a.3a3.2fa7l5a8.2a3.3a2.32a2.3fa2l2a4l3a4la3f.3a2.37a2.3fal"
				  "t2l2al4a2l2tla2f.3a2.42f2t2l12tl2af.49ft3l9t2l3f.49ft4l6alt2l2f.48g2t7l3t4l3f.f.46gqkt12l4kfqg.45gq3pt6l6pqkqg.47gq3kl11q2k2g.48hgf11k2f2g2.62f2.28" },
				{ 17, 17, 20, 8, 20,
				  ".6o2.15o2.15owo.14jwj.14jwj.14jwrj.11o2w3rj2.7o2w8j2.4ow9rw2j.3ow9r4j.ow10r4h.ow9r6how9r2p2rphjw3rw4r3p2rphjw2r3w2r3p5hjr10p5hjr9p5h.2hr2p2r3p6h.2h2p10h2.5h10.4" },
				{ 17, 17, 20, 9, 20,
				  ".9o2.15o2.14owo.14jwj.14jwj.13jwrj.11o2w4j2.7o2w4rw3j2.4ow6rw4rj.2ow7rw4r2j.ow7r2w3r2how8r2w2r3hjw7r3w2r2phjw7r3wr3phjr2w3r9phjr9pr3p2h.jr7p2r2p3h.jr5p8h.3h2p10h.6h10.3" },
				{ 18, 98, 41, 47, 41,
				  ".13m6l.89m2t7l3.84m2t10r2l.82mt12r3l2.79mt13r4l.78mt14r5l.77mt13r7g.75lt14r7g.75lt13r8lg.74lrt12r8lg.73lr7t5r9l2g.72ltr20l3g.71lt3u3s2r11l6g.69l2ru6s3rt2r6l3usl2g.69lasu6s3t3r6l2ru"
				  "slg2.69lsu7s3l10rs3b.71nsu7s3ls6oals4lb2c6.64ns2u4s4l2s4oa3s4df8c.63ns9l2oa3oa3ls4f10b2.4m4l3.50ns8l3a7l3s2lf2i5f4b.2glt6rl2.49gs5l4oa6l2oalsdfi5f5db2t8r3l.35c2.12gl8a6l3oad2f2i5f5"
				  "dlrt8r3g.33e2i2c3.9gol5oq2o2sls3lod2f2i6f5dr2t7r5g.3e3c4.17e5i4f3c2.8gs3o4q2o2s4lofdf2i2v2qf5d2r2t7r5lb.bi5f2c2.6m3l2c.2ci9f5c2.6gs12l4d3f3iv2qf5d2r2t6r6l2bi6f4c.3m2t5rc2i10f7b.6ns"
				  "8l6od2f4iq2of5d2r2t5r6l2dfi6f5c2mt7r2fi6v3if7b.6ns8lolgb2d3f5o2f5d2lr3t2r7l3f2i6f5t10r3fi5v2qif7db.5n4s4lg3.3bdf12d3lr11l3difi2v2if6t9r4f5iq3f7d2b.9n2g3.7bdf9d5lr11l3i2fiv3qf6t9r4f"
				  "6io2f6d3b.22b2d13l2r8l4dif3v2qof6t8r6d3f7d6b.25bd12l3r6l5f5q3of4dfr11l4d15b.25bka4f2a3db3l12f11d4r10l5a3fs2fd6b2.26bpa3ous2a2b.3gl10d4f7d4l3r8l2kpa3dsus2oad2b2.28hp6k3b.5g2l3u2slb3"
				  "ad10a3l5r3l4kpk2p5kob3.31hp6k2h.7g3u2sb.3b2d7a4b2gl2srl6kp8kb.34h2k7h.5g.4gu2g.5bads2la3lb.3gu2s2l5g2p6k2h.36h7.6j2.2nsush.2hb.2bous2a2kpg.3gus2l4g2.2hjh2k2h2.50jph2p4kh.hphbp3k3db"
				  "p2gh2p3kog3.8h2.52jp7k2h2p7k2b.bp7kg.66h2k6h.2h2k7b.bhk2p2k3h.68h6.5h7.4h7.26" },
				{ 18, 98, 42, 47, 42,
				  ".13m6l.89m2t7l3.84m2t10r2l.82mt12r3l.80mt13r4l.78mt14r5l.77mt13r7g.75lt14r7g.75lt13r8lg.74lrt12r8lg.73lr7t5r9l2g.72ltr20l3g.71lt3u3s2r11l6g.69l2ru6s3rt2r6l3s2l2g.69lau7s3t3r6l2rusl"
				  "g2.69lsu7s3l10rs3g.71nsu7s3ls6oals4g.72ns2u4s4l2s4oa3s4n.72ns9l2oa3oa3ls3b.73ns8l3a7lols2b.bc7.65gs5l4oa6l2o2bsdbf8c2.35m2l2.9e2c4.10gl8a6lsl2b.bf4if7c.32m2t4lc.3ce3i4f2c2.8gsl5oq2"
				  "o2sls2l2o2bdf3i4f5b.5m3l2.11c.7m3t6r2c3i8f4c2.7gs3o4q2o2s4lofd2f2i5f6b.2l2t5l2.6e3ic4.clt9r3fi9f6c2.5gs12l4d3f2i6f5d2b2t7r2c.4ei5f3ct10r4fi6v2if7b.6ns9l5d3f3i6f5d2r2t7r3c4i6f3rt10r"
				  "4fi5v2qif7b.6ns8l2ogb2d2f4i2v2qf6d2rt7r5fi8f3rt9r6i5vq2f8db.5n4s4lg3.3bf6ivq2f5d2lrt7r5i9f3dr5t3r7f5q2of7d2b.9n2g3.6bf6iq2of5d2r2t6r6i2fi2v2if5r14lf6of6d3b.21cf7o2f5d3r2t6r4lri2fiv"
				  "3qf5dr11l3d4f5d7b.22cf12d3lr3t3r6l2f4v2qof4d2l4r5l5ad14b.23c2f9d5lr12l2f4q3f4d4al12b4d3f2d2ab3.26bf5d7ar12l3f10d2apa2l3s2l6b.4b2s2us2b.30bd10a2lr10l4d2f7d2a2pkak2sus2l3g2.7bsu2b.32"
				  "bd5a5bl3r6l6ad10a2p8k2lg.10nu2n.33b2a2suslab.g2l13b2dsfd6a2bp7k2g.7h2.3nush.31b2.basu2sg.g.2gl2srl4pklb.2bus2d6b.h2k6g.8hkh2jp3h.31jpj.hks2g.2hg.gkps2l4pk2pb2s3load2b2.4h6.9hp7kh.3"
				  "0jp2hp5h2kpgp5k2lgkp7k2ab3.21hp6k2h.31jp6k3hp7k2g.gp7k2b.25j2h2k3h2.32h2k5h2.h2k6g.3h2k6h.30h3.36h5.5h6.6h6.41" },
				{ 18, 98, 42, 47, 42,
				  ".13m6l.89m2t7l3.84m2t10r2l.82mt12r3l2.79mt13r4l.78mt14r5l.77mt13r7g.75lt14r7g.75lt13r8lg.74lrt12r8lg.73lr7t5r9l2g.72ltr20l3g.71lt3u3s2r11l6g.69l2ru6s3rt2r6l3usl2g.69lasu6s3t3r6l2ru"
				  "slg2.69lsu7s3l10rs3g.71nsu7s3ls6oals4g.72ns2u4s4l2s4oa3s4n.72ns9l2oa3oa3ls3n.31e2c4.9m2l2.23ns8l3a7l3s2n.29e2i4f2c2.5m2t4l2.22gs5l4oa6l2o2g2c.17m3l2.5e2i6f4c.2m2t6r2l.22gl8a6l4g.4c"
				  "8.6m2t5c2.c2i8f5c2t8r3l2.20gol5oq2o2sls3l2g.3cf8c.4lt7r2ci10f5t10r5b.4ec4.11gs3o4q2o2s4lg.3cf3i2f5c3lt8r2fi10f5t9r7b.bei3f2c2.9gs12l4b.2bf2i5f5r2t8r3fi5v3qf6t8r7ldbi5f4c2.8ns8l6b.b"
				  "2f2i7f4r2t8r4fi2f2v2qof6rt6r8di7f6c.7ns8lolg2b.bdf3i6f4dr3t6r4lf5q3of4dfr15i5vqif7b.6n4s4lg3.3bdf4i6f4dr3t6r4ldf5o2f4d3r11l3di4v3if7b.10n2g3.6bf5i2v2qf5dlr3t3r6l2d2f8d4l2r8l3di5v2q"
				  "f8db.20bf6iv2qf5dlr11l3ad4fd8l3r5l5f6q3f7d2b.20bf6iq2of5d2r11l4ad12b2gl9df7o2f6d2b.21bf7o2f5d2alr9l3kpldadsusa2d2b2.3g2l2s3l2bd5f5d7b.21bd3f9d4al2r7l3akpk4psla2db.7g2u2s2b.bd15b.23"
				  "bd3f7d4a3lrl10kp8k2b.10gu2g.3b4d3f2dad2b2.25b2d10pka2dsus2l8g2p6k2b.11nu2n.7b2su2sab2.26b2.bd2fd5apk4p2slol6g.2h2k5h2.7j2.3nush.8bu2sb.28jb.bk2s2a2d2akp7k2al2g3.5h5.9jpj3p3h.3j2.3n"
				  "u2h.29jpbp4k3ad2kp7k2g3.22jp7kh.2jpj3p4h.28jp7k2b5h2k4hg.25j2p5k2h.2jp8kh.28jh2k5b.7h4.29j3h5.3jp6k2h.31h5.53j2h2kh3.94h.10" },
				{ 18, 98, 40, 47, 40,
				  ".13m6l.89m2t7l3.84m2t10r2l.82mt12r3l2.79mt13r4l.78mt14r5l.77mt13r7g.75lt14r7g.75lt13r8lg.74lrt12r8lg.73lr7t5r9l2g.72ltr20l3g.71lt3u3s2r11l6g.69l2ru6s3rt2r6l3usl2g.69lasu6s3t3r6l2ru"
				  "slg2.69lsu7s3l10rs3g.71nsu7s3ls6oas5g.15m4l3.50ns2u4s4l2s3loa2os4g.13m2t6rl2.6e2c4.36ns9l2a4oa3ls3b.2c6.5mt8r3b.3c2i4f2c.35ns8l3a7l3s2lb2f6c2.clt9r4b.bi6f3c2.34gs5l4a7l2oalsdf10bt1"
				  "0r4ldbfi6f5c.34gl8a6s2lo2d3f2i3f5rt10r4lfifi6f6b.3lm2l3.24gsl5oq2o2sls3lofd2f2i5f4dt9r5li2fi6f6b.blt5rl2.23gs3o4q2o2s4l2d2f2i6f4dr3t5r5l2i2fiv3qf7dbrt6r3e.5e2c5.10gs13l3d3f2i6f4dr1"
				  "3l2if3v2qof6dr2t7r4e5i4f3c2.9ns4us4l5d2f4i2v2qf5dlr11l3f4q3of4d2ft8r6i8f5c2.7ns4us3lo2gb2d2f5iv2qf5d2lr10l3f5o2f4d3rt8r6i8f7b.6n4s4lg3.3bf6iq2of5d2lr8l5df9d3lt8r6di5v2if7b.10n2g3.6"
				  "bf7qof5d3al3r2l7ad2f6d5r15i5v2qif7db.20bd3f10d2a3l12b2d11lr15fifi2vq2f8db.21bd3f8d3a2pkl4s2l4b.2b2d8alr11l4f5q2of7d2b.22bd12a3pklk2ps2l3g.5b2afsusab2l4r6l4df6of4d5b.21b2.bdsufd7a3p"
				  "8k2g.8b2u2sb.2g2l12d7f2d8b.21jpbp4koad7b2p7kg.11cu2n.4g3l2s2l2al2ba4df2d8b.22jp7k2ad4b2.2jh2k5h.7j.3nu2n.7gsu2sl3b.b2dsu2s2d4b3.24jp5k3b5.7h5.7j2.3nsuh.3j2.3gu2l2gpg.3bu2s2l2db2.28"
				  "j2h2kh2b.24jph3p4h.2hph3p3kg.gpgb2p3ko2b2.34h.28hp7kh.hp7k2g2p7k2b.65h2k7h.2hk2p3k3h.jp5k3h.67h7.4h8.3j3h5.11" },
				{ 18, 98, 41, 47, 41,
				  ".13m6l.89m2t7l3.84m2t10r2l.82mt12r3l2.79mt13r4l.78mt14r5l.77mt13r7g.75lt14r7g.75lt13r8lg.74lrt12r8lg.73lr7t5r9l2g.72ltr20l3g.71lt3u3s2r11l6g.69l2ru6s3rt2r6l3usl2g.69lasu6s3t3r6l2ru"
				  "slg2.69lsu7s3l10rs3b.71nsu7s3ls6oals4lb2c6.64ns2u4s4l2s4oa3s4df8c.63ns9l2oa3oa3ls4f10b2.4m4l3.50ns8l3a7l3s2lf2i5f4b.2glt6rl2.49gs5l4oa6l2oal2dfi5f5db2t8r3l.35c2.12gl8a6l3oad2f2i5f5"
				  "dlrt8r3g.33e2i2c3.9gl9alsls3lod2f2i6f5dr2t7r5g.3e3c4.17e5i4f3c2.7gl10s5l2ofdf2i2v2qf5d2r2t7r5lb.bi5f2c2.6m3l2c.2ci9f5c2.5gsl9s3lsl2d3f3iv2qf5d2r2t6r6l2bi6f4c.3m2t5rc2i10f7b.3gs2l9s"
				  "3l4d3f3iq2of5d2r2t5r6l2dfi6f5c2mt7r2fi6v3if7b.3ns3l8s5lod3f4o2f5d2lr3t2r7l3f2i6f5t10r3fi5v2qif7db.2ns4l6s6lad3f10d3lr11l3difi2v2if6t9r4f5iq3f7d2b.3ns4l4s6l3bd3f7d5lr11l3i2fiv3qf6t9"
				  "r4f6io2f6d3b.3ns13l3b.b2d13l2r8l4dif3v2qof6t8r6d3f7d6b.5gs10l4g.4bd12l3r6l5f5q3of4dfr11l4d15b.6gls2l9g.5bka4f2a3db3l12f11d4r10l5a3fs2fd6b2.8g3l3ol2og2.6bpa3ous2a2b.3gl10d4f7d4l3r8l"
				  "2kpa3dsus2oad2b2.13g7.8hp6k3b.5g2l3u2slb3ad10a3l5r3l4kpk2p5kob3.31hp6k2h.7g3u2sb.3b2d7a4b2gl2srl6kp8kb.34h2k7h.5g.4gu2g.5bads2la3lb.3gu2s2l5g2p6k2h.36h7.6j2.2nsush.2hb.2bous2a2kpg."
				  "3gus2l4g2.2hjh2k2h2.50jph2p4kh.hphbp3k3dbp2gh2p3kog3.8h2.52jp7k2h2p7k2b.bp7kg.66h2k6h.2h2k7b.bhk2p2k3h.68h6.5h7.4h7.26" },
				{ 19, 35, 115, 18, 115,
				  ".16x2v2.30x3v2t.29v4tn.29v3t2n.27y3t2n2wr.25y3A2y2w2r2.23y3A2y3w3r2.20y5A2y3w4r3.17y5A3y3w4r4.15y5A3y4w5r4.13y6A3y4w6r4.12y5A4y4w6r4.11y6A4y4w6r5.10y6A4y4w7r4.9l27.6y7A5y6w7r6.4y7A"
				  "5y6w7r6.11vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.16w4y3A4y4w3r2.15w4y3A4y4w3r2.15r4w3y4w4r3l2.15a20.16vw2rlxa5gtw2rln.17vr2l2xa5gtr2l2n.17vx2zx2a5gtv"
				  "2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vk2ecxa5gtk2ecn.17vk2ecxa5gtk2ecn.17ve2cbxa5gte"
				  "2cbn.17vc2b2xa5gtc2b2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vq2hfxa5gtq"
				  "2hfn.17vq2hfxa5gtq2hfn.17vh2fdxa5gth2fdn.17vf2d2xa5gtf2d2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv"
				  "2t2n.17vx2zx2a5gtv2t2n.16w4y3A4y4w3r2.15w4y3A4y4w3r2.15r4w3y4w4r3l2.15a20.16vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2"
				  "n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vy2wrxa5gty2wrn.17vy2wrxa5gty2wrn.17vw2rlxa5gtw2rln.17vr2l2xa5gtr2l2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2"
				  "n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vk2ecxa5gtk2ecn.17vk2ecxa5gtk2ecn.17ve2cbxa5gte2cbn.17vc2b2xa5gtc2b2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2"
				  "n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.17vq2hfxa5gtq2hfn.17vq2hfxa5gtq2hfn.17vh2fdxa5gth2fdn.17vf2d2xa5gtf2d2"
				  "n.17vx2zx2a5gtv2t2n.17vx2zx2a5gtv2t2n.16w4y3A4y4w3r2.15w4y3A4y4w3r2.15r4w3y4w4r3l2.12s4B9s6p4m3.8p5s2B3s4p6m5j2.8p4s3B3s4p6m5j2.7p5s3B3s4p6m5j3.6p5s3B3s4p7m5j2.5p5s3B4s4p7m5j3.4p5s"
				  "asB4s3ap7mam3j3.4p5s3B4s4p7m6j2.3p6s3B3s5p7m6j3.2p5s4B3s5p8m5j3.g35" },
				{ 19, 14, 10, 7, 5,
				  "z7vt4n2x3v5t4n2x3v5t4n2x3v5t4n2y7r7y7r7x3v5t4n2x3v5t4n2x3v5t4n2i14" },
				{ 19, 40, 14, 20, 14,
				  "vB5v5B5v5B5v5B5v4B5v5B5v5B5v5B5v5u4t5u5t5u5t5u5t5u4t5u5t5u5t5u5t5u2o2n5o5n5o5n5o5n5o4n5o5n5o5n5o5n5o4.g38.2p5s5B3s6p9m10.2p5s5B3s6p9m10.2p5s5B3s6p9m10.2p5s5B3s6p9m10.2p5s5B3s6p9m10"
				  ".2p5s5B3s6p9m10.2g38." },
				{ 19, 40, 10, 20, 10,
				  "vB5v5B5v5B5v5B5v4B5v5B5v5B5v5B5v5u4t5u5t5u5t5u5t5u4t5u5t5u5t5u5t5u2o2n5o5n5o5n5o5n5o4n5o5n5o5n5o5n5o4.g38.2p5s5B3s6p9m10.2p5s5B3s6p9m10.2g38." },
				{ 20, 41, 39, 19, 39,
				  ".18x2.37BEBx2q.35B3x2q.19D16x4qkDy15.3w16q4k2t16.3w18k2t18.3w18t20.3m38.3g38.3BEBx2qj11e2d13BEBx2q.3B3x2qj9e4d13B3x2q.3x4qkj8e5d13x4qk.3qxq3kj7e6d13qxq3k.4q2k2j7e7qd13q2k2.5j10e7qx"
				  "qd15b.5j9e6q2Ex2q2d12cb.5j7e7qm4x2q2d10c2b.5j6e7qm2B2m2x3qd7c4b.5j5e7qE2B3m2x4qd5c5b.5j4e7qE2B3m2x6qd3c6b.5j3e7qEB4m2x8qdc7b.5j2e6q2EB5m2x9q2c6b.y2t.je6q2EB8x10q2c5b.y2t.je5qE2B7m2"
				  "x12qc4b.w2t.jd5qB9m2x12qc4b.tm2.jd6q2B9x10q2c5bs3.2jd7q2B8x9q2c6bi3.2jd9qB7x8qc8b.5jd10qB6x7qc9b.5jd11qB5x6qc10b.5jd12qB4x5qc11b.5jd13q2B2x3q2c12b.5jd13cq2Bx2q2c13b.5B2x2d9c4qxqc12"
				  "B2x2.4BEBx2qd7c6qc12BEBx2q.3B3x2qd6c20B3x2q.3x4qkd4c22x4qk.3qxq3kd3c23qxq3k.4q2k2b28q2k2.4" },
				{ 20, 46, 42, 23, 42,
				  ".10s.24B.20s2.22B2.18s5.20B5.16s5.20B5.9B2x2.s8.18B8.y2w2.BEBx2qs9.16EB8yDyw2tB3x2qs9a3C3A7a3EB8y3w2tx4qks9a6CA3a6EB8w4tmqxq3ks8C4a3C2Aa4A2v2B8twt3m.q2k2.h7C4aF3aCaF3aA2v3q7.t2m2.8"
				  "h5C3F7aF5aAv4q5.15h3C4F14Av5q3.16h2C5F14av4n2q2.17hC5aF2a2F4a2F3av5nq.19AC4aF2a2F4a2F3av5n.19A3C3aF2a2F4a2F3av5rn.18A4C3F5yw3F4v5r2n.18A5C2aF3y3w2tF2av5r2n.18A8asyD2yw2t2av5r3n.10p"
				  "u4z.2A9ay4w2t2v6r3n.2up4k.2pku3z12w7tmgz4u8p3gk.2kpkpu9z5w5t2mz5p9kgkg.2k3p3u12t6m2p12k3g3.4kgp5u4pu5t3m3p5kp4k5g2.7gkp3kp4kp3upug4pkpk3gk4gk3g2.9gk2p2kp4kp4kp2k2gk4gk4gk2g3.11gk3p"
				  "kp4kp4gkg2k4gk4gkg4.14k3gk4gk3pgkg2kg12.17k3gk4gk3r3vg12.20kgk4gk3a4g10.27r3CF2CF2CF2n2.32r7n7.32ax2a2j2e2a2x2a.23x2.2j2e2.B2x2j3e2dB2x2.j2e2.2x2.12B3x2jFje2BEBx2jFje2BEBx2jFje2B3x"
				  "2q.10BEBx2jFje2B3x2j3e2B3x2jFje2BEBx2q.9xB3xej3exB3xej3exB3xej3exB3x2qk.8x5e5x5e5x5e5x5qk2.9x3q2e3d2x3q2e3d2x3q2e3d2x3q2k.10q3k2d4cq4kd4cq4kd4cq3k3.12k2.2bc2b.q2k2d3c2bq2k2.bc2b.2k"
				  "2.24k2.2bc2b.2k2.17" },
				{ 20, 41, 31, 19, 31,
				  ".B2x2j28B2x2.4BEBx2qj11e2d13BEBx2q.3B3x2qj9e4d13B3x2q.3x4qkj8e5d13x4qk.3qxq3kj7e6d13qxq3k.4q2k2j7e7qd13q2k2.5j10e7qxqd15b.5j9e6q2Ex2q2d12cb.5j7e7qm4x2q2d10c2b.5j6e7qm2B2m2x3qd7c4b."
				  "5j5e7qE2B3m2x4qd5c5b.5j4e7qE2B3m2x6qd3c6b.5j3e7qEB4m2x8qdc7b.5j2e6q2EB5m2x9q2c6b.y2t.je6q2EB8x10q2c5b.y2t.je5qE2B7m2x12qc4b.w2t.jd5qB9m2x12qc4b.tm2.jd6q2B9x10q2c5bs3.2jd7q2B8x9q2c6"
				  "bi3.2jd9qB7x8qc8b.5jd10qB6x7qc9b.5jd11qB5x6qc10b.5jd12qB4x5qc11b.5jd13q2B2x3q2c12b.5jd13cq2Bx2q2c13b.5B2x2d9c4qxqc12B2x2.4BEBx2qd7c6qc12BEBx2q.3B3x2qd6c20B3x2q.3x4qkd4c22x4qk.3qxq3"
				  "kd3c23qxq3k.4q2k2b28q2k2.4" },
				{ 20, 16, 15, 8, 15,
				  ".11o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.5o2l3f.5F3o2i5.o2F3o3i2f5o6f5.5of5.10f.10o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.15" },
				{ 20, 16, 26, 8, 26,
				  ".11o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.26o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.42o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.42o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.15" },
				{ 20, 16, 39, 8, 39,
				  ".11o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.58o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.58o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.58o2l3.6F3o2i5.o2F3o3i2f5o6f5.5of5.10f.74o2l3.6F3o2i5.o2F3o3i2"
				  "f5o6f5.5of5.10f.15" },
				{ 21, 57, 36, 29, 36,
				  ".27t3r3.4t3r3.39t2vt3r2n2t2vt2r3n2.37t2vt2r3nrt2vt2r3n2.36r2t4ar2nrt4ar3n2j.35r6arn2r5ar2n2j2.36r5n3jnr5n3j2.32i2e4n6j3n6j4.31i4e3dj6.wk.j6.32iw2i2e4d.6wk.38i2w2iq2e3d2.5wk.37ei2ws"
				  "3q2ped2be5k.37ei2s2usq2pgd2be8.35e2is4q2pld2be9d.33e3q6pldcbie9d2.31e3q5p2lc2bie9d3.24a2.3a2e2p6lgc2bi2e8d4.22w4.w4d2gp2l2gc2bi3e8d5.20aw4aw4ad3g2c4i4e8d6.19w11bc6bi5e9d5.18awa2w3a"
				  "2w3ab6i6e9d4b2.17awa2w3a2w3aiw5i6e8d6b.17awa2w3a2w3ai2w3i7e8d6b2.17w11i13e8d6cb.7q2.8aw9ai12e9d6cb.6ql2.sq2.4wo4wo4i13e9d6cb2.4ql.2susqp.m4a2m3a2i13e9d7c2b.2q2l.3s2q2pm11e2i10e11d6"
				  "c3bq2l2.4q3plh10om3ei6e12d2om3dc3bl2.6p4lh6r3o3m3t5v6t8o3m3n4.9glg.7r2ow2om3kt4v6t7ow2om3kn3.19rmo4m3kft3vav4t2at3mo4m3kfn2.19nmo3m3k2hr3t6r6mo3m3k2hj2.19am5amk2ha15m5amk2ha2.20m4a"
				  "k3hf.15m4ak3hf.23k6h2.17k6h2.25k3h3.19k3h3.12" },
				{ 21, 57, 36, 29, 36,
				  ".31t2r.2trn.49vtrnt2r2.48tvtr2t2r2n.47rtar2t2anj.47r2ar4anj.47r3n2r2n2j.37i2e4.5n3jn3j.37i4e3d.4j3wkj3.36iw2i2e4d.6wk.38i2w2iq2e3d2.5wk.37ei2ws3q2ped2be5k.37ei2s2usq2pgd2be8.35e2is"
				  "4q2pld2be9d.33e3q6pldcbie9d2.31e3q5p2lc2bie9d3.24a2.3a2e2p6lgc2bi2e8d4.22w4.w4d2gp2l2gc2bi3e8d5.20aw4aw4ad3g2c4i4e8d6.19w11bc6bi5e9d5.18awa2w3a2w3ab6i6e9d4b2.17awa2w3a2w3aiw5i6e8d6"
				  "b.17awa2w3a2w3ai2w3i7e8d6b2.17w11i13e8d6cb.7q2.8aw9ai12e9d6cb.6ql2.sq2.4wo4wo4i13e9d6cb2.4ql.2susqp.m4a2m3a2i13e9d7c2b.2q2l.3s2q2pm11e2i10e11d6c3bq2l2.4q3plh10om3ei6e12d2om3dc3bl2."
				  "6p4lh6r3o3m3t5v6t8o3m3n4.9glg.7r2ow2om3kt4v6t7ow2om3kn3.19rmo4m3kft3vav4t2at3mo4m3kfn2.19nmo3m3k2hr3t6r6mo3m3k2hj2.19am4am2k2ha15m4am2k2ha2.20m5ak2hf.15m5ak2hf.23k6h2.17k6h2.25k3h3"
				  ".19k3h3.12" },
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
