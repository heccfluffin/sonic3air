/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of the marching band in Chimewood (see header). All of them have been painted for this port
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeBandArt.h"


namespace n3ds
{
	namespace madeband
	{
		namespace
		{
			const uint32 COLORS[NUM_PEOPLE][16] =
			{
				{ 0x002400, 0x242424, 0x48486c, 0x6c6c90, 0x900000, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xd8d8fc, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x242424, 0x2424b4, 0x2448fc, 0x48486c, 0x6c6c90, 0x6cb4fc, 0x900000, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd8d8fc, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x242424, 0x48486c, 0x900000, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xd8d8fc, 0xfc6c00, 0xfc9000, 0xfcd848, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x006c00, 0x00d800, 0x242424, 0x900024, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd80000, 0xd80024, 0xd8d8fc, 0xfc6c6c, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x6c6c90, 0x900000, 0xb4246c, 0xb44800, 0xb4b4d8, 0xd80000, 0xd8d8fc, 0xfc6c00, 0xfc6cb4, 0xfc9000, 0xfcb46c, 0xfcb4d8, 0xfcd8b4, 0xfcfcfc },
				{ 0x002400, 0x2448fc, 0x6c6c90, 0x6cb4fc, 0x9090b4, 0xb4b4d8, 0xd84800, 0xd89048, 0xd8d8fc, 0xfc9000, 0xfcd848, 0xfcd890, 0xfcfc00, 0xfcfcd8, 0xfcfcfc },
				{ 0x002400, 0x006c24, 0x48b448, 0x900000, 0x9090b4, 0x90d86c, 0xb4b4d8, 0xb4fc6c, 0xd8d8fc, 0xfc2424, 0xfc9000, 0xfcb46c, 0xfcfc00, 0xfcfcd8, 0xfcfcfc },
				{ 0x002400, 0x242424, 0x484848, 0x6c0000, 0x6c6c90, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd80000, 0xd8d8fc, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x006cfc, 0x242424, 0x482490, 0x484848, 0x6c48d8, 0x6c6c90, 0xb44800, 0xb490fc, 0xb4b4d8, 0xd8d8fc, 0xfc48b4, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x242424, 0x482490, 0x48486c, 0x6c48d8, 0x6c6c90, 0x9090b4, 0xb44800, 0xb490fc, 0xb4b4d8, 0xd84800, 0xd8d8fc, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0xb44800, 0xd84800, 0xfc9000, 0xfcfc00, 0xfcfcfc },
			};
			const int FIRST[NUM_PEOPLE + 1] = { 0, 7, 12, 17, 22, 27, 32, 37, 42, 47, 52, 59 };

			struct Picture
			{
				uint8 mKind, mWidth, mHeight;
				int16 mOriginX, mOriginY;
				const char* mPixels;			// A letter for each color, a dot for nothing; and how often, if it's more than once
			};
			const Picture PICTURES[] =
			{
				{ 0, 42, 66, 19, 66,
				  ".11c3h7c9.23c19il2i2.17a20loli2a.17c3h2o4h3.7ili3a.17c3hm3o2h4c3b3i4ea.17c3nonm2ah4c3b3eie3a.17c2mni2m2gh4c3b3.e3aia.16c2m2i2m2gh4c3b3il3i2e.16c2m5g2h3c4b2.i6e.16c3gm2g2ah3c4b2.2i3"
				  "e2a.16c3ag3a2h3c4b2.le5a.16c3ha3o2h3c4b2iola4.16m3n2o3n4m7ili3a.17m3n2o3n4m7i4ea.17g20e3a.18c7a13.a2.17a12oha.28a10o3ao3h3.23aoaoha2hao3amo2h3.23ao3ha2ho4amo2h3.22laho2ha2ho3hamo2h"
				  "3.21loa2h2a4h3a2mo2h3.21ilia4n2a5m2o2h3a.19mn2m14o2h3a.19monm2a9m3o2h3a.19m5ga9m2o2h3a.19m4ga10mjo2h3.20ag4a2o2ao2aoaj2o2h3.20da4ho3h3d3j2o2h3.20h2.dh8dadj2o2h3.20od.d12jao2h.21dhc"
				  ".4am2oa9.22od.2nm2a13nm2.6ama2.9odmnonm3l6i3mnonm3.3n2m3a.7h2.mn2m3gal6i2mn2m3ga.n2onm3a.6od.m4g3ao4l3im4g3a.mna3mga.3k5.iag3a2o6l3iag3a2.2m2a3m2a2.ko3k3lia3lo7l3ie2a3.3m2a3m2a2.ko"
				  "3k2faiail2ono5l2aie3a2.3m3amg2a.2k7a4iln2o4l3i2e3a5g2mg4a.2k6fa3i3l3o3l2i3e3a3o3n3ma2.3fk3f3a2g3m2n2o4m3g5a2d3m4a2.4f5a2.ag2m2n2o5m2g4a5mn3m3a.3oa5.2ai4l5h3i2e3a3.2n2oam3a.2nmd.7i4"
				  "l5ih3ie3a2.3mna3m2a.nonm.3o2h2i3onl4i2h3e3a3.2m2a3m2a2m3g.2ho2h2ae2n2e7h3ea3ea.m2a3mga2.g2.3h5dae11h3a2e2a.m4g3a.7h4a18e3.2ag5a2.6n5a18e3k4aga3.8cohcbadhda2e5a4e5o2k3a3.9cohcb.a13e"
				  "7ok2fa.11cohcb.3a.4h5.3e5k4a2.10cohcb.8h5.5ke2k3fa2.10cohcb.8h5.5fk3f3a.10c3hcb.7n7.5f5a2.7cho2hc4.8hohc2.7a5.8ch4c3ba.7hohc2.20c8ba.7hohc2.20b2c3b4a.7hoh2c.20a3b3a3.6c5ac.22a6.5h2"
				  "o2hc4a.31c2h4c4ba.30a12.31a10.33a8.18" },
				{ 0, 45, 66, 22, 66,
				  ".14c3h7c9.26c19il2i2.20a20loli2a.20c3h2o4h3.7ili3a.20c3hm3o2h4c3b3i4ea.20c3nonm2ah4c3b3eie3a.20c2mni2m2gh4c3b3.e3aia.19c2m2i2m2gh4c3b3il3i2e.19c2m5g2h3c4b2.i6e.19c3gm2g2ah3c4b2.2i3"
				  "e2a.19c3ag3a2h3c4b2.le5a.19c3ha3o2h3c4b2iola4.19m3n2o3n4m7ili3a.20m3n2o3n4m7i4ea.20g20e3a.21c7a13.a2.20a12oha.31a10o3ao3h3.26aoaoha2hao3amo2h3.26ao3ha2ho4amo2h3.25laho2ha2ho3hamo2h"
				  "3.24loa2h2a4h3a2mo2h3.24iliamnm2na5m2o2h3a.23i3enonm9o2h3a.23ae2mn2m2ga4m3o2h3a.22a4m5ga5m2o2h3a.22a4hm2g3a5mjo2h3.26h2ag2a2o2aoaj2o2h3.25h2dhoaoh3d3j2o2h3.24h2dh8dadj2o2h3.23h2d13"
				  "jao2h.24h2d.4am2oa9.20k5hd.2nm2a13nm2.16ko3k3.mnonm3l6i3mnonm3.14ko3k2famn2m3gal6i2mn2m3ga.2am3a2.5k7a2im2g3ao4l3im4g3a.mn3m3a.4k6fa2eag2a2o6l3iag3a2.2mna3m2a.4fk3f3ae2a3lo7l3ie2a3"
				  ".3m2a3m2a2.2h2f5a2ea2il2ono5l2aie3a2.3m2a3mga2nomd.a5.a2.i2ln2o4l3i2e3a5gm3g3a.n2m.10ai3l3o3l2i3e3a3o2an3mga2.gmg.10g3m2n2o4m3g5a2d3m5a.15ag2m2n2o5m2g4a5mnonm3a.14ai4l5h3i2e3a3.2mn"
				  "a3m2a.15i4l5ih3ie3a2.3m2a3m2a2.14i3onl4i2h3e3a3.2m2a3mga2.14ae2n2e7h3ea3ea.gm2g4a.16ae11h3a2e2a.2ag3a3.14a18e3.4a4.16a18e3k5.23ha2e5a4e5o3k3.21h3a9e7o2k2fa.20h5.3h5.e5k5a2.18h5d.3d"
				  "h4d.3e2k4fa2.16c.h5.5h5c.2fk3f3a.17n7.5n7.2f5a2.16choh2ch.6h2o2hc2.3a5.16cho2hc2d.7cho2hcb.23ho2h2c.10ho2hc2.22cho2hcb.10cho2hcb.18c5ahc2.12c5a.16h2o2hc4ab.10h2o2hc4a.13c2h4c4ba.9c"
				  "2h4c4ba.12a12.9a12.13a10.11a10.15a8.13a8.10" },
				{ 0, 41, 66, 18, 66,
				  ".10c3h7c9.22c19il2i2.16a20loli2a.16c3h2o4h3.7ili3a.16c3hm3o2h4c3b3i4ea.16c3nonm2ah4c3b3eie3a.16c2mni2m2gh4c3b3.e3aia.15c2m2i2m2gh4c3b3il3i2e.15c2m5g2h3c4b2.i6e.15c3gm2g2ah3c4b2.2i3"
				  "e2a.15c3ag3a2h3c4b2.le5a.15c3ha3o2h3c4b2iola4.15m3n2o3n4m7ili3a.16m3n2o3n4m7i4ea.10n2m2.2g20e3a.10monm2g.c7a13.a2.11m5ga11oha.21m4g2a10o3ao3h3.15ag4a.aoaoha2hao3amo2h3.16a4.2ao3ha2"
				  "ho4amo2h3.16dhc.2laho2ha2ho3hamo2h3.16dh.2loa2h2a4h3a2mo2h3.16h2.2ilia4n2a5m2o2h3a.15h2.2i3em12o2h3a.15h2.2ae2a10m3o2h3a.15hd.a15m2o2h3a.15od.a15mjo2h3.16od.4ao2ao2ao2aoaj2o2h3.14k"
				  "5.3dh2o3h3d3j2o2h3.13ko3k3.2dh8dadj2o2h3.13ko3k2fa.d12jao2h.15k7a2.3am2oa9.16k6fa2nm2a13nm2.13fk3f3aionm3l6i3mnonm3.12f5a2iam3gal6i2mn2m3ga.12a5iea2g3ao4l3im4g3a.12hd.2e2a2g2a2o6l3"
				  "iag3a2.12non.3a5lo7l3ie2a3.5a4.4n2mg.5il2ono5l2aie3a2.3n2onm3a.2gmg.6i2ln2o4l3i2e3a5mn2m4a2.9ai3l3o3l2i3e3a3o2an3mga2.10g3m2n2o4m3g5a2d3m5a2.10ag2m2n2o5m2g4a5mn3m3a.10ai4l5h3i2e3a3"
				  ".2m5g2a2.10i4l5ih3ie3a2.3a8.11i3onl4i2h3e3a3.5a3.12hae2n2e7h3ea3ea.19h2ae11h3a2e2a.19a18e3.19na18e3k4.16cohcba2e5a4e5o2k3.15cohcbha9e7ok2fa.14cohcbh5.7e5k4a2.13cohcbh5.9ke2k3fa2.13"
				  "cohcbh5.9fk3f3a.13c3hcn7.9f5a2.10cho2hc4hohc2.11a5.11ch4c3bhohc2.27c8bhohc2.27b2c3b4hoh2c.27a3b3ac5ac.29a3h2o2hc4a.30c2h4c4ba.29a12.30a10.32a8.22" },
				{ 0, 45, 66, 22, 66,
				  ".14c3h7c9.26c19il2i2.20a20loli2a.20c3h2o4h3.7ili3a.20c3hm3o2h4c3b3i4ea.20c3nonm2ah4c3b3eie3a.20c2mni2m2gh4c3b3.e3aia.19c2m2i2m2gh4c3b3il3i2e.19c2m5g2h3c4b2.i6e.19c3gm2g2ah3c4b2.2i3"
				  "e2a.19c3ag3a2h3c4b2.le5a.19c3ha3o2h3c4b2iola4.19m3n2o3n4m7ili3a.20m3n2o3n4m7i4ea.20g20e3a.21c7a13.a2.20a12oha.31a10o3ao3h3.26aoaoha2hao3amo2h3.14n3m2.7ao3ha2ho4amo2h3.14nonm2a.5lah"
				  "o2ha2ho3hamo2h3.13m6a.4loa2h2a4h3a2mo2h3.14m4ga.4ilia4n2a5m2o2h3a.13gmg2a2.4i3em12o2h3a.14a4.5ae2a10m3o2h3a.16od.4a15m2o2h3a.16h2.4a15mjo2h3.17doc.6ao2ao2ao2aoaj2o2h3.18od.6dh2o3h3"
				  "d3j2o2h3.18h2.6dh8dadj2o2h3.19od.5d12jao2h.21od.8am2oa9.22k5.2nm2a13nm2.18ko3k3nonm3l6i3mnonm3.16ko3k2fanm3gal6i2mn2m3ga.2am3a2.7k7a2mg3ao4l3im4g3a.mn3m3a.6k6fa3ga2o6l3iag3a2.2mna3"
				  "m2a.6fk3f3aea2lo7l3ie2a3.3m2a3m2a2.6f5a4l2ono5l2aie3a2.3m2a3mga2.7a7i2ln2o4l3i2e3a5gm3g3a.10hnm.ai3l3o3l2i3e3a3o2an3mga2.10nong4m2n2o4m3g5a2d3m5a.11m3gag2m2n2o5m2g4a5mnonm3a.11g2.a"
				  "i4l5h3i2e3a3.2mna3m2a.15i4l5ih3ie3a2.3m2a3m2a2.14i3onl4i2h3e3a3.2m2a3mga2.14ae2n2e7h3ea3ea.gm2g4a.16ae11h3a2e2a.2ag3a3.14a18e3.4a4.16a18e3k4.25a2e5a4e5o2k3.25a9e7ok2fa.25h5.5e5k4a2"
				  ".23hdh4d.6ke2k3fa2.21c.h7c.5fk3f3a.22n11.5f5a2.21choh4o2hc2.6a5.21cho2hc3ho2hcb.31ho2h2c.2ho2hc2.30cho2hcb.2cho2hcb.26c5ahc2.4c5a.24h2o2hc4ab.2h2o2hc4a.21c2h4c4ba.c2h4c4ba.20a12.a1"
				  "2.21a10.3a10.23a8.5a8.14" },
				{ 0, 41, 66, 18, 66,
				  ".10c3h7c9.22c19il2i2.16a20loli2a.16c3h2o4h3.7ili3a.7n2m2a.4c3hm3o2h4c3b3i4ea.6mnonm2.4c3nonm2ah4c3b3eie3a.6m6a.3c2mni2m2gh4c3b3.e3aia.5m5ga.3c2m2i2m2gh4c3b3il3i2e.6gmg2a2.3c2m5g2h3"
				  "c4b2.i6e.7a4.4c3gm2g2ah3c4b2.2i3e2a.7doc.5c3ag3a2h3c4b2.le5a.8oc.5c3ha3o2h3c4b2iola4.9od.4m3n2o3n4m7ili3a.10od.4m3n2o3n4m7i4ea.10od.4g20e3a.11od.4c7a13.a2.12hd.2a12oha.22h2.3a10o3a"
				  "o3h3.15k5.2aoaoha2hao3amo2h3.14ko3k3.ao3ha2ho4amo2h3.14ko3k2fa2ho2ha2ho3hamo2h3.14k7a3h2a4h3a2mo2h3.14k6fa6n2a5m2o2h3a.13fk3f3aiem12o2h3a.14f5a2ea10m3o2h3a.15a18m2o2h3a.16oda15mjo2"
				  "h3.17onm.2ao2ao2ao2aoaj2o2h3.16mnm2lia12j2o2h3.17mgloi2a11j2o2h3.19iliea11jao2h.21eiea2ho3h3d3a4.23a4h7dada4nm2.6ama2.10mnd12i2mnonm3.3n2m3a.9mn2m3gal6i2mn2m3ga.n2onm3a.8m4g3ao4l3i"
				  "m4g3a.mna3mga.9ag3a2o6l3iag3a2.2m2a3m2a2.10a2lo7l3ie2a3.3m2a3m2a2.10il2ono5l2aie3a2.3m3amg2a.11i2ln2o4l3i2e3a5g2mg4a.10ai3l3o3l2i3e3a3o3n3ma2.11g3m2n2o4m3g5a2d3m4a2.11ag2m2n2o5m2g4"
				  "a5mn3m3a.10ai4l5h3i2e3a3.2n2oam3a.11i4l5ih3ie3a2.3mna3m2a.11i3onl4i2h3e3a3.2m2a3m2a2.10ae2n2e7h3ea3ea.m2a3mga2.11ae11h3a2e2a.m4g3a.10a18e3.2ag5a2.10a18e3k4aga3.14h2a2e5a4e5o2k3a3.1"
				  "5h3a9e7ok2fa.17h5.3h5.e5k4a2.16h5.3h5.3ke2k3fa2.16h5.3h5.3fk3f3a.16n7.n7.3f5a2.17hohc2.3hohc2.5a5.18hohc2.3hohc2.28hohc2.3hohc2.28hoh2c.3hoh2c.26c5ac.c5ac.24h2o2hc4ao2hc4a.22c2h4c4"
				  "bah2c4ba.21a20.22a18.24a16.16" },
				{ 0, 52, 66, 29, 66,
				  ".21c3h7c9.33c19il2i2.27a20loli2a.27c3h2o4h3.7ili3a.27c3hm3o2h4c3b3i4ea.27c3nonm2ah4c3b3eie3a.27c2mni2m2gh4c3b3.e3aia.26c2m2i2m2gh4c3b3il3i2e.26c2m5g2h3c4b2.i6e.26c3gm2g2ah3c4b2.2i3"
				  "e2a.26c3ag3a2h3c4b2.le5a.26c3ha3o2h3c4b2iola4.26m3n2o3n4m7ili3a.27m3n2o3n4m7i4ea.27g20e3a.28c7a13.a2.27a12oha.38a10o3ao3h3.33aoaoha2hao3amo2h3.33ao3ha2ho4amo2h3.32laho2ha2ho3hamo2h"
				  "3.31loa2h2a4h3a2mo2h3.31ilia4n2a5m2o2h3a.30i3em12o2h3a.30ae2a10m3o2h3a.29a15m2o2h3a.29a15mjo2h3.33ao2ao2ao2aoaj2o2h3.33a12j2o2h3.33a12j2o2h3.33a12jao2h.23k5.7dh2o3h3d3a4.17m3.3ko3k"
				  "3n.5dh8dada4nm2.6ama2.3nonm2.2ko3k2fam.2mnd12i2mnonm3.3n2m3a.2mn2m2aok7a2limn2m3gal6i2mn2m3ga.n2onm3a.m5adk6fa2liam3g3ao4l3im4g3a.mna3mga.gm2g2a.fk3f3ai3eag3a2o6l3iag3a2.2m2a3m2a3g"
				  "3a2.2f5a2e3a2.a2lo7l3ie2a3.3m2a3m2a2.2a2.5a5.2a3.2il2ono5l2aie3a2.3m3amg2a.22i2ln2o4l3i2e3a5g2mg4a.21ai3l3o3l2i3e3a3o3n3ma2.22g3m2n2o4m3g5a2d3m4a2.22ag2m2n2o5m2g4a5mn3m3a.21ai4l5h3"
				  "i2e3a3.2n2oam3a.22i4l5ih3ie3a2.3mna3m2a.22i3onl4i2h3e3a3.2m2a3m2a2.21ae2n2e7h3ea3ea.m2a3mga2.22ae11h3a2e2a.m4g3a.21a18e3.2ag5a2.21a18e3k5ga3.25h2a2e5a4e5o3k3a2.26h3a9e7o2k2fa.27h5."
				  "3h5.e5k5a2.26h5.3h5.4e2k4fa2.26h5.3h5.4fk3f3a.26n7.n7.4f5a2.27hohc2.3hohc2.6a5.28hohc2.3hohc2.39hohc2.3hohc2.39hoh2c.3hoh2c.37c5ac.c5ac.35h2o2hc4ao2hc4a.33c2h4c4bah2c4ba.32a20.33a1"
				  "8.35a16.16" },
				{ 0, 39, 66, 16, 66,
				  ".8c3h7c9.20c19il2i2.14a20loli2a.14c3h2o4h3.7ili3a.14c3hm3o2h4c3b3i4ea.14c3nonm2ah4c3b3eie3a.14c2mni2m2gh4c3b3.e3aia.13c2m2i2m2gh4c3b3il3i2e.13c2m5g2h3c4b2.i6e.13c3gm2g2ah3c4b2.2i3e"
				  "2a.13c3ag3a2h3c4b2.le5a.13c3ha3o2h3c4b2iola4.13m3n2o3n4m7ili3a.14m3n2o3n4m7i4ea.14g20e3a.15c7a13.a2.14a12m2a.25a9m4ao3h3.20a13mo2h3.20ao3ha2ho4amo2h3.19laho2ha2ho3hamo2h3.18loa2h2a"
				  "4h3a2mo2h3.18ilia4n2a5m2o2h3a.17i3em12o2h3a.17ae2a10m3o2h3a.16a15m2o2h3a.16a15mjo2h3.20ao2ao2ao2aoaj2o2h3.20dh2o3h3d3j2o2h3.20dh8dadj2o2h3.20d12jao2h.25am2oa9.23nm2a13nm2.6ama2.8mn"
				  "onm3l6i3mnonm3.3n2m3a.7mn2m3gal6i2mn2m3ga.n2onm3a.6m4g3ao4l3im4g3a.mna3mga.7ag3a2o6l3iag3a2.2m2a3m2a2.8a2lo7l3ie2a3.3m2a3m2a2.8il2ono5l2aie3a2.3m3amg2a.6nomi2ln2o4l3i2e3a5g2mg4a.6n"
				  "l2ai2l3o3l2i3e3a3o3n3ma2.7loliam2n2o4m3g5a2d3m4a2.7i3eam2n2o5m2g4a5mn3m3a.6he2a2i2l5h3i2e3a3.2n2oam3a.4k5a2i2l5ih3ie3a2.3mna3m2a.3ko3k3i2onl4i2h3e3a3.2m2a3m2a2.2ko3k2faen2e7h3ea3ea"
				  ".m2a3mga2.2k7a2e10h3a2e2a.m4g3a.3k6fa16e3.2ag5a2.3fk3f3a16e3k4aga3.5f5a2h2a2e5a4e5o2k3a3.7a5.h3a9e7ok2fa.9oc.4h5.3h5.e5k4a2.7dhc.4h5.3h5.3ke2k3fa2.7h2.5h5.3h5.3fk3f3a.8hd.4n7.n7.3f"
				  "5a2.8od.5hohc2.3hohc2.5a5.9od.5hohc2.3hohc2.18doc.5hohc2.3hohc2.18m2c.5hoh2c.3hoh2c.17nom2a.2c5ac.c5ac.16mn2m2gh2o2hc4ao2hc4a.15m5gah4c4bah2c4ba.14m4g2a19.15g4a19.17a3.2a16.16" },
				{ 1, 54, 50, 27, 50,
				  ".33g14.36g5d14c3.25d7gd15cdc3a2.22d24cdc3a2.21d2g5d18cdc2a3.21dg8d16c4a2.22dge2b5g2d12cdc3a3.23be2b8d8ad2cdc3a2.24de2b11d7ac4a3.25eo2kb4o3kb3d4c2ac2a3.26deo3kb2o5kb2d4c3a3.28doa2ok"
				  "b2oa2o2kb3d4c2ag4.26doa2o2kboa2o2kb3d4c2ad5g2.23doa2o2kboa2o2kb3d3c3ad8g2.20dka2okb2oa2o2kb3cdc4ad11g.4n.7h.h.h.2bo3kb2ko4kb3dc4a2d10cdcd.2n.7o.o.o.2dk4b3k4b3c6a2d7cdcdc4.nm2.5o.o."
				  "o.2ab14c5a2d3cdcdc6a4n3m2.3o.o.o.3cb12c6a2cdc7a5.3no3n2m10.cb9c7a2c5a6.7n16.2cb6d3c5a11.10n3m3jmj8.3ac3d5c3a3dg.4m5a.8nm2j2.2lo2l3j.6a2c7a3d5g.mn3m3a.7nj2.4o4l2a.8a8c3dcdcdcdna3m2a"
				  ".7n.5l2o2l3ia.6dg3d5a3c8a3m2a2.12l7iada.gd2gf2g2d5.3a10m2a2.13l4i2a2dagogdaof2g2d4a.7m2a3j2a2.13i6ac2adgd2ao2f2gd5a.6jm3j3a.15a9d2c2ao2f3d4ca8j5a2.17a2.6c2a2of4d4cao7n3ma2.27a2f6d4"
				  "caf7m5a.27f8d3c2a7n2onm3a.26f6e2d2c3a.6mna3mja.26f4e4dc4aoda.3m2a3m2a2.25f2e5c5a2gda.3m2a3m2a2.26e6c5acdca2.2m3amj2a.25d.2e2d4c3a2.a3l2.j2mj4a.24gd2a.gd2ac2a3.3o3l3aj3a2.24d4cad3ca"
				  "5.3o3l3a5.25gd2a3d2ca2dca2.2l7ia.23a7dca.aca3da2.4l5ia2.22ahomo3haca.5gd2a.4il2i3a.22ahm3o3h2a.5d4ca.4ai2a3.21ah5o3h3a.2a5da2.5a4.22ah5o3h3a3h2o3a3.31a14momo3ha2.43ah2m2o3h2a.42ah5"
				  "o3h3a.41ah5o3h3a.41a13.22" },
				{ 1, 54, 49, 27, 49,
				  ".33g14.36g5d14c3.25d7gd15cdc3a2.22d24cdc3a2.21d2g5d18cdc2a3.21dg8d16c4a2.22dge2b5g2d12cdc3a3.23be2b8d8ad2cdc3a2.24de2b11d7ac4a3.25eo2kb4o3kb3d4c2ac2a3.26deo3kb2o5kb2d4c3a3.28doa2ok"
				  "b2oa2o2kb3d4c2ag4.26doa2o2kboa2o2kb3d4c2ad5g2.23doa2o2kboa2o2kb3d3c3ad8g2.6n.13dka2okb2oa2o2kb3cdc4ad11g.4nm.6h.h.h.2bo3kb2ko4kb3dc4a2d10cdcd.2nm2.5o.o.o.2dk4b3k4b3c6a2d7cdcdc4.n3m"
				  ".4o.o.o.2ab14c5a2d3cdcdc6a4no3nm.2o.o.o.3cb12c6a2cdc7a5.3no6n4m5.cb9c7a2c5a6.7n5m5n6.2cb6d3c5a9.12nm3j.2mol3.3j.3ac3d5c3a3dg.18nj2.4o4l2a.6a2c7a3d5g.3a4.9n.5l2o2l3ia.7a8c3dcdcdcdn3"
				  "m2a.14l7ia.6dg3d5a3c8oam3a.14l5ia2da.gd2gf2g2d5.3a10m2a2.13il2i3a2cagogdaof2g2d4a.7m2a3m2a2.14ai2a3ca2dgd2ao2f2gd5a.6m3amj2a.16a4.a2.d2c2ao2f3d4ca8j5a2.25c2a2of4d4cao7n3ma2.27a2f6d"
				  "4caf7m5a2.26f8d3c2a7n2a3m2a.26f6e2d2c3a.6m2a3m2a2.25f4e4dc4aoda.3m2a3mja2.25f2e5c5a2gda.3m4j3a.27e6c5acdca2.2aj5a2.28e3d3c3a2.a3.2l2a6.29dac2dc2a3.5o3l3.34da8.5o3l3a.29d.3aca3ca2.d"
				  ".3l7ia.27gd2a.9gd2a.2l5ia2.26d4ca.7d5a.il2i3a.23a5d2a3.8a6.ai2a3.21a2h2o3a2ca.7a2h2o3a2.a4.21a2momo3ha3.6a2momo3ha2.25ah2m2o3h2a.7ah2m2o3h2a.24ah5o3h3a.5ah5o3h3a.23ah5o3h3a.5ah5o3h"
				  "3a.23a13.5a13.15" },
				{ 1, 54, 50, 27, 50,
				  ".33g14.36g5d14c3.25d7gd15cdc3a2.22d24cdc3a2.21d2g5d18cdc2a3.21dg8d16c4a2.22dge2b5g2d12cdc3a3.23be2b8d8ad2cdc3a2.24de2b11d7ac4a3.25eo2kb4o3kb3d4c2ac2a3.26deo3kb2o5kb2d4c3a3.28doa2ok"
				  "b2oa2o2kb3d4c2ag4.26doa2o2kboa2o2kb3d4c2ad5g2.23doa2o2kboa2o2kb3d3c3ad8g2.20dka2okb2oa2o2kb3cdc4ad11g.4n.7h.h.h.2bo3kb2ko4kb3dc4a2d10cdcd.2n.7o.o.o.2dk4b3k4b3c6a2d7cdcdc4.nm2.5o.o."
				  "o.2ab14c5a2d3cdcdc6a4n3m2.3o.o.o.3cb12c6a2cdc7a5.3no3n2m10.cb9c7a2c5a6.7n16.2cb6d3c5a9.12n3m3jmj8.3ac3d5c3a3dg.18nm2j2.2lo2l3j.6a2c7a3d5g.16nj2.4o4l2a.8a8c3dcdcdcd.14n.5l2o2l3ia.6d"
				  "g3d5a3c8.19l7iada.gd2gf2g2d5.3a8.19l4i2a2dagogdaof2g2d4a.8nonm2a2.14i6ac2adgd2ao2f2gd5a.6mn3m3a.15a9d2c2ao2f3d4ca7m4j3a2.16a2.6c2a2of4d4cao6an3ma3.26a2f6d4caf6nm6a.26f8d3c2a7m2nm3j"
				  "a2.25f6e2d2c3a.6aj5a2.26f4e4dc4aoda.4a6.27f2e5c5a2gda.38e6c5acdca2.38e3d3c3a2.a3.2o2l2a.32gac2dc2a3.6o4l2a.30d3a8.6lo2l3a.30gd3ca2dca2.6l6a2.24a8da3ca2.7l4i2a2.23ahomo3hgd2a.11ai4a"
				  "2.23ahm3o3d4ca.11a5.23ah5oa5da2.39ah4a2h2o3a3.39a6momo3ha2.43ah2m2o3h2a.42ah5o3h3a.41ah5o3h3a.41a13.26" },
				{ 1, 54, 49, 27, 49,
				  ".33g14.36g5d14c3.25d7gd15cdc3a2.22d24cdc3a2.21d2g5d18cdc2a3.21dg8d16c4a2.22dge2b5g2d12cdc3a3.23be2b8d8ad2cdc3a2.24de2b11d7ac4a3.25eo2kb4o3kb3d4c2ac2a3.26deo3kb2o5kb2d4c3a3.28doa2ok"
				  "b2oa2o2kb3d4c2ag4.26doa2o2kboa2o2kb3d4c2ad5g2.23doa2o2kboa2o2kb3d3c3ad8g2.6n.13dka2okb2oa2o2kb3cdc4ad11g.4nm.6h.h.h.2bo3kb2ko4kb3dc4a2d10cdcd.2nm2.5o.o.o.2dk4b3k4b3c6a2d7cdcdc4.n3m"
				  ".4o.o.o.2ab14c5a2d3cdcdc6a4no3nm.2o.o.o.3cb12c6a2cdc7a5.3no6n4m5.cb9c7a2c5a6.7n5m5n6.2cb6d3c5a9.12nm3j.2mol3.3j.3ac3d5c3a3dg.18nj2.4o4l2a.6a2c7a3d5g.3a4.9n.5l2o2l3ia.7a8c3dcdcdcdn3"
				  "m2a.14l7ia.6dg3d5a3c8oam3a.14l5ia2da.gd2gf2g2d5.3a10m2a2.13il2i3a2cagogdaof2g2d4a.7m2a3m2a2.14ai2a3ca2dgd2ao2f2gd5a.6m3amj2a.16a4.a2.d2c2ao2f3d4ca8j5a2.25c2a2of4d4cao7n3ma2.27a2f6d"
				  "4caf7m5a2.26f8d3c2a7n2a3m2a.26f6e2d2c3a.6m2a3m2a2.25f4e4dc4aoda.3m2a3mja2.25f2e5c5a2gda.3m4j3a.27e6c5acdca2.2aj5a2.28e3d3c3a2.a3.4a6.29dac2dc2a3.5o2l2a.35da8.4o4l2a.34aca3da2.5lo2l"
				  "3a.33gd2a.gd2a.5l6a2.31d4cd5a.4l4i2a2.27a5d2a9.3ai4a2.26a2h2o3a2ca2h2o3a2.3a5.26a2momo3ha3momo3ha2.33ah2m2o3h2ah2m2o3h2a.32ah5o3hah5o3h3a.31ah5o3hah5o3h3a.31a23.19" },
				{ 1, 55, 49, 28, 49,
				  ".34g14.37g5d14c3.26d7gd15cdc3a2.23d24cdc3a2.22d2g5d18cdc2a3.22dg8d16c4a2.23dge2b5g2d12cdc3a3.24be2b8d8ad2cdc3a2.25de2b11d7ac4a3.26eo2kb4o3kb3d4c2ac2a3.13n.13deo3kb2o5kb2d4c3a3.15n."
				  "13doa2okb2oa2o2kb3d4c2ag4.13n.m.11doa2o2kboa2o2kb3d4c2ad5g2.10n3m.4h.5doa2o2kboa2o2kb3d3c3ad8g2.7no2nm.3o.h.3dka2okb2oa2o2kb3cdc4ad11g.5no3nm.2o.o.h.2bo3kb2ko4kb3dc4a2d10cdcd.3n3o2"
				  "nm.o.o.o.2dk4b3k4b3c6a2d7cdcdc4.2nm2n3onm.o.o.2ab14c5a2d3cdcdc6a4mnj5m2l4o.3cb12c6a2cdc7a5.3jn.6o3l3anm.cb9c7a2c5a6.14lo3l3in2.2cb6d3c5a11.17l7ia.4ac3d5c3a3dg.4m5a.15l6i2a.5a2c7a3d"
				  "5g.mn3m3a.15il2i3a2d.6a8c3dcdcdcdna3m2a.15ai4a2gda.4dg3d5a3c8a3m2a2.15a5cdca.gd2gf2g2d5.3a10m2a2.21a3gogdaof2g2d4a.7m2a3j2a2.24dgd2ao2f2gd5a.6jm3j3a.25d2c2ao2f3d4ca8j5a2.26c2a2of4d"
				  "4cao7n3ma2.28a2f6d4caf7m5a.28f8d3c2a7n2onm3a.27f6e2d2c3a.6mna3mja.27f4e4dc4aoda.3m2a3m2a2.26f2e5c5a2gda.3m2a3m2a2.27e6c5acdca2.2m3amj2a.28ge3d3c3a2.a3.3j2mj4a.27d3ac2dc2a3ca.3o2l2a"
				  "j3a2.29d2ca7ca2.2o4l2a4.30ada2.4ada2.3lo2l3a.33gd2a.4gd2a.3l6a2.31d4ca.2d4ca.2l4i2a2.29a5da7da2.2ai4a2.28a2h2o3a3h2o3a3.3a5.28a2momo3ha2omo3ha2.36ah2m2o3h2am2o3h2a.35ah5o3h3aho3h3a"
				  ".34ah5o3h3aho3h3a.34a21.20" },
				{ 2, 56, 54, 27, 54,
				  ".36i.34m2.6m.11lia.32amlm.5ml.9mi2a.33al2m2.3ml.8m2la2.33a2l3m.2m2l.5m3a4.33a3l2mlm3l.4m2la5.33ma4lmlm2l4m2a7.33ma4l11a5ia.33ma2l2m5l8a3ia.21n6.6lilm8l8a2ia.19n10.4ilmc2b5m2l8aia.1"
				  "8n2a9n.4bc2b8l8aia.18na10n.3lc2b11l7a2.18lna9f.3co2gb4o3gb3l4i2a2.18l2n7lf.3lco3gb2o5gb2l4i3a.19ln2o2n2l2f.3loa2ogb2oa2o2gb3l4i2a.19l2no2n2l2f.3loa2o2gboa2o2gb3l4i2a.20lno2n2l2f.3l"
				  "oa2o2gboa2o2gb3o2li3a.20lno2n2l2f.3lga2ogb2oa2o2gb3j3oeia.20l2no2nl2f.4bo3gb2go4gb3j3eje2.21lno2nlf.5lg4b3g4b3j3eje2a2.20lno2nlf.5ab14j4e2a2.22no2nlf.6ib12j5ea2.23lnon2l.7ib9j7ea.2"
				  "ala2.19no2nlf.7ib6ej9e.n2l3a.18lo2nlf.8ai3l3ejejejeje2anonl3a.17lnonlf.9a2i5ae8ana3lfa.17lnonl2.11a15la3l2a2.16lnon2lf.9lm3l5.6l2a3l2a2.3o4g2.8no2nlf.8lmj2m2l5.5l3alf2am2o5g2a2.7ln"
				  "onlf.8jo2j2m2l4a5f2lf4amo4g3a2.8lnonlf.7lo4j2mlml3ao4n3la2l3iog2a3.9lnonl2.l9o2j3momla2c4l4a2ilig3a2.12no2nl3on6l2j4lml2a5ln3l3aig2a3.13lo2nlo3n2h2n4lj3l2i2a2ml2n2oal3aia3.15lnolno"
				  "2h2aoglh2n2lmolaia3lil2na3l2a3.17lnln2olog.ogjogn2lm2la3iai3l2a3l2a2.18lnln2laog.ogjogj4lia2i2a.a2l2a3lfa2.19ln3afog.ogjo4j3a2i2a2.3l4f3a.20ln2lafog.og.jo3j3ei3a.m3af5a2lo2.17ln2la"
				  "fog.og.j7eaia2.ml3a2fa3l4o2.15fn2lalog.ml2j6e2a3.2ml5a3l4o4.14fn2la.3l4iej2e3a4.2ml11o7.13l4a.2ml2a3e4a2ia2.3l13o6.12fl4a4liafa5la2.5l11o8.12l4f2a3f6aml2a.6il8o8g2.10a2lf12al4ia.6i"
				  "l9o5g2a2.8ah2af11a5la2.7ai2lil3o4g3a2.9ad3af9ah3o2a3.9ai4og5a3.10a14kok2o2ha2.11a4ia5.24ah2k2ho2hda.16a.27ad6o2d3a.43ad6o2d3a.43a13.24" },
				{ 2, 56, 53, 27, 53,
				  ".36i.34m2.6m.11lia.32amlm.5ml.9mi2a.33al2m2.3ml.8m2la2.33a2l3m.2m2l.5m3a4.33a3l2mlm3l.4m2la5.33ma4lmlm2l4m2a7.33ma4l11a5ia.33ma2l2m5l8a3ia.21n6.6lilm8l8a2ia.19n10.4ilmc2b5m2l8aia.1"
				  "8n2a9n.4bc2b8l8aia.18na10n.3lc2b11l7a2.18lna9f.3co2gb4o3gb3l4i2a2.18l2n7lf.3lco3gb2o5gb2l4i3a.19ln2o2n2l2f.3loa2ogb2oa2o2gb3l4i2a.19l2no2n2l2f.3loa2o2gboa2o2gb3l4i2a.20lno2n2l2f.3l"
				  "oa2o2gboa2o2gb3o2li3a.20lno2n2l2f.3lga2ogb2oa2o2gb3j3oeia.20l2no2nl2f.4bo3gb2go4gb3j3eje2.21lno2nlf.5lg4b3g4b3j3eje2a2.20lno2nlf.5ab14j4e2a2.22no2nlf.6ib12j5ea2.23lnon2l.7ib9j7ea.2"
				  "5no2nlf.7ib6ej9e.25lo2nlf.8ai3l3ejejejeje2a2l3a2.18lnonlf.9a2i5ae8an3l3a.5o3g2.7lnonl2.11a15na3l2a.o6g2a2.6lnon2lf.9lm3l5.6l2a3l2a2mlo2g3a2.8no2nlf.8lmj2m2l5.5l2a3lfa2lo2g2a3.9lnon"
				  "lf.8jo2j2m2l4a5fl3f3alog3a2.11lnonlf.7lo4j2mlml3ao3an3lfa2i3a3.12lnonl2.l9o2j3momla2c4l5ai3a2.15no2nl3on6l2j4lml2a5lnonl3a4.16lo2nlo3n2h2n4lj3l2i2a2mlilna3l2a2.18lnolno2h2aoglh2n2l"
				  "molaia3lil3a3l2a2.18lnln2olog.ogjogn2lm2la3iai3l2a3lfa2.18lnln2laog.ogjogj4lia2i2a.a2fl2f4a.20ln3afog.ogjo4j3a2i2a2.4af3a3.20ln2lafog.og.jo3j3ei3a.m5a4.22ln2lafog.og.j7eaia2.ml9m2."
				  "19fn2lalog.4j6e2a3.2ml12o.17fn2la.8ej2e3a4.2ml11o4.16l4a.4l.2ae4a4.l.2l13o3.15fl4a.2ml2afa5.3ml2a.l11o6.14l4f2a3f6a.3l5a.l9o8.13alf12a.5a6.l10o7.12a2f11a.4a2h3o2a2.il7o7g2.10a2kaf9"
				  "a.4a2kok2o2ha2.il5o7g2a2.9ah2k2a7.6ah2k2ho2hda.2ai2lilio2g4a2.9ad6o2d3a.5ad6o2d3a.3ai3g4a4.10ad6o2d3a.5ad6o2d3a.5a7.13a13.5a13.17" },
				{ 2, 56, 54, 27, 54,
				  ".36i.34m2.6m.11lia.32amlm.5ml.9mi2a.33al2m2.3ml.8m2la2.33a2l3m.2m2l.5m3a4.33a3l2mlm3l.4m2la5.33ma4lmlm2l4m2a7.33ma4l11a5ia.33ma2l2m5l8a3ia.21n6.6lilm8l8a2ia.19n10.4ilmc2b5m2l8aia.1"
				  "8n2a9n.4bc2b8l8aia.18na10n.3lc2b11l7a2.18lna9f.3co2gb4o3gb3l4i2a2.18l2n7lf.3lco3gb2o5gb2l4i3a.19ln2o2n2l2f.3loa2ogb2oa2o2gb3l4i2a.19l2no2n2l2f.3loa2o2gboa2o2gb3l4i2a.20lno2n2l2f.3l"
				  "oa2o2gboa2o2gb3o2li3a.20lno2n2l2f.3lga2ogb2oa2o2gb3j3oeia.20l2no2nl2f.4bo3gb2go4gb3j3eje2.21lno2nlf.5lg4b3g4b3j3eje2a2.20lno2nlf.5ab14j4e2a2.22no2nlf.6ib12j5ea2.23lnon2l.7ib9j7ea.2"
				  "5no2nlf.7ib6ej9e.25lo2nlf.8ai3l3ejejejeje2a.24lnonlf.9a2i5ae8a.24lnonl2.11a15.24lnon2lf.9lm3l5.8a4.6o4g2.8no2nlf.8lmj2m2l5.5n2onl3am2o5g2a2.7lnonlf.8jo2j2m2l4a5ln2l4a2o4g3a2.8lnonl"
				  "f.7lo4j2mlml3ao3an3lfa2l2iog2a3.9lnonl2.l9o2j3momla2c4l5a2lig3a2.12no2nl3on6l2j4lml2a5ln3l3aig2a3.13lo2nlo3n2h2n4lj3l2i2a2ml7f2a5.15lnolno2h2aoglh2n2lmolaia3lila10.17lnln2olog.ogjo"
				  "gn2lm2la3iai6a4.20lnln2laog.ogjogj4lia2i2a.a6.24ln3afog.ogjo4j3a2i2a2.3m8.20ln2lafog.og.jo3j3ei3a.m4l8o2.17ln2lafog.og.j7eaia2.ml13o2.15fn2lalog.4j6e2a3.2ml12o4.14fn2la.7lej2e3a4.2"
				  "ml11o7.13l4a.6mae4a2ia2.3l13o6.12fl4a7fa5ia2.5l11o8.12l4f2a3f6a.10il8o8g2.11alf12aia.10il9o5g2a2.11af11ala2.11ai2lil3o4g3a2.13af9aoa3.13ai4og5a3.14a9ko2ha2.15a4ia5.20ah2k2ho2hda.20"
				  "a.23ad6o2d3a.43ad6o2d3a.43a13.28" },
				{ 2, 56, 53, 27, 53,
				  ".36i.34m2.6m.11lia.32amlm.5ml.9mi2a.33al2m2.3ml.8m2la2.33a2l3m.2m2l.5m3a4.33a3l2mlm3l.4m2la5.33ma4lmlm2l4m2a7.33ma4l11a5ia.33ma2l2m5l8a3ia.21n6.6lilm8l8a2ia.19n10.4ilmc2b5m2l8aia.1"
				  "8n2a9n.4bc2b8l8aia.18na10n.3lc2b11l7a2.18lna9f.3co2gb4o3gb3l4i2a2.18l2n7lf.3lco3gb2o5gb2l4i3a.19ln2o2n2l2f.3loa2ogb2oa2o2gb3l4i2a.19l2no2n2l2f.3loa2o2gboa2o2gb3l4i2a.20lno2n2l2f.3l"
				  "oa2o2gboa2o2gb3o2li3a.20lno2n2l2f.3lga2ogb2oa2o2gb3j3oeia.20l2no2nl2f.4bo3gb2go4gb3j3eje2.21lno2nlf.5lg4b3g4b3j3eje2a2.20lno2nlf.5ab14j4e2a2.22no2nlf.6ib12j5ea2.23lnon2l.7ib9j7ea.2"
				  "5no2nlf.7ib6ej9e.25lo2nlf.8ai3l3ejejejeje2a2l3a2.18lnonlf.9a2i5ae8an3l3a.17lnonl2.11a15na3l2a.17lnon2lf.9lm3l5.6l2a3l2a2.17no2nlf.8lmj2m2l5.5l2a3lfa2.17lnonlf.8jo2j2m2l4a5fl3f3a.3o"
				  "5g2.8lnonlf.7lo4j2mlml3ao3an3lfa2m3o4g2a2.7lnonl2.l9o2j3momla2c4l5al3o3g3a2.9no2nl3on6l2j4lml2a5lnonl3aio2g3a3.10lo2nlo3n2h2n4lj3l2i2a2ml3na3l2ali2ga3.12lnolno2h2aoglh2n2lmolaia3ml"
				  "4a3l2a2ia3.14lnln2olog.ogjogn2lm2la3iailil2a3lfa4.16lnln2laog.ogjogj4lia2i2a.i2fl2f4am2.18ln3afog.ogjo4j3a2i2a2.2a3f3a3l2o2.16ln2lafog.og.jo3j3ei3a.m3l2a4l3o5.14ln2lafog.og.j7eaia2"
				  ".ml13o5.12fn2lalog.4j6e2a3.2ml12o7.11fn2la.8ej2e3a4.2ml11o9.11l4a.7ae4a4.4il12o6g2.10fl4a.5afa5l2a.5il10o6g2a2.10l4f2a3f6al4a.5ai2l6o5g3a2.11alf12a8.6ai3lililg4a3.13af11a3h3o2a2.7a"
				  "2i4g2a4.16af9a3kok2o2ha2.9a6.20a8hdah2k2ho2hda.34ad6o2dad6o2d3a.33ad6o2dad6o2d3a.33a23.21" },
				{ 2, 57, 53, 28, 53,
				  ".37i.35m2.6m.11lia.33amlm.5ml.9mi2a.34al2m2.3ml.8m2la2.34a2l3m.2m2l.5m3a4.34a3l2mlm3l.4m2la5.34ma4lmlm2l4m2a7.34ma4l11a5ia.22n6.6ma2l2m5l8a3ia.19n12.3lilm8l8a2ia.18n2a10n2.2ilmc2b5"
				  "m2l8aia.18na12n.3bc2b8l8aia.18lna10n.3lc2b11l7a2.19ln8l2f.3co2gb4o3gb3l4i2a2.19l2no3n2l2f2.2lco3gb2o5gb2l4i3a.19l2n2o2n2l2f2.2loa2ogb2oa2o2gb3l4i2a.20ln2o2n2l2f2.2loa2o2gboa2o2gb3l"
				  "4i2a.20l2no2n2l2f.3loa2o2gboa2o2gb3o2li3a.21lno3nl2f.3lga2ogb2oa2o2gb3j3oeia.21ln2o2nl2f.4bo3gb2go4gb3j3eje2.22lno2nl2f.4lg4b3g4b3j3eje2a2.21lno2nlf.5ab14j4e2a2.22lno2nlf.6ib12j5ea"
				  "2.24lnon2l.7ib9j7ea.2ala2.20no2nlf.7ib6ej9e.n2l3a.19lo2nlf.8ai3l3ejejejeje2anonl3a.18lnonlf.9a2i5ae8ana3lfa.18lnonl2.11a15la3l2a2.4o3g2.8lnon2lf.9lm3l5.6l2a3l2a2m2o4g2a2.8no2nlf.8l"
				  "mj2m2l5.5l3alf2am2o3g3a2.9lnonlf.8jo2j2m2l4a5f2lf4alo3g2a3.10lnonlf.7lo4j2mlml3ao4n3la2lilig2a2.12lnonl2.l9o2j3momla2c4l4a2i3ga3.14no2nl3on6l2j4lml2a5ln3l3aia3.16lo2nlo3n2h2n4lj3l2"
				  "i2a2ml2n2oal3a3.18lnolno2h2aoglh2n2lmolaia3lil2na3l2a.20lnln2olog.ogjogn2lm2la3iai3l2a3l2a2.19lnln2laog.ogjogj4lia2i2a.a2l2a3lfa2.20ln3afog.ogjo4j3a2i2a2.3l4f3a.21ln2lafog.og.jo3j3"
				  "ei3a.m3af5a2m.20ln2lafog.og.j7eaia2.ml3a2fa3l3m.18fn2lalog.3lj6e2a3iaml5a3l4o3.16fn2la.7lej2e3a3ia2ml11o5.16l4a.6a2e4a3la2.2l13o5.14fl4a.5afa5.ml2a.3l11o7.14l4f2a3f6a.l4ia.3l9o9.13"
				  "alf12a6la2.4il9o6g2.13af11a2h3o2a3.5il7o6g2a2.13af9a3ok2o2ha2.6ai2lilo5g3a2.16a7ohdak2ho2hda.8ai5g4a3.16ad6o2d3ad2o2d3a.9a9.18ad6o2d3ad2o2d3a.36a21.22" },
				{ 3, 44, 49, 24, 49,
				  ".26l2.35j2l6j2l3.29j2el2j11.26j2l3ej11ej.24jl6ae2jejejeje4.22jld7lae9a3.21d11ja9.22jd13j7a.22dj3d4j4d3j4e2a.21jdaj3d2j4ahd2j4e3a.20joa3jd2j2a2ohd3j4e2a.20joa2oajdja2o2hd3j4e2aj.19j"
				  "oa2o2ada3o2hd3j3e3aj2.18jha2ohd2oa2o2hd3eje4aj2e.18do3hd2ho4hd3je4a2j2ea.17jh4d3h4d3e6a2j3e.17ad14e5a2j4ea.17ed12e6a2j4ea.18ed9e7a2j6e.19ed6j3e5a2eaj4e2a.5ma.12ae3j5e3a3j2aj5ea.4m3"
				  "a.12a2e7a3j3e2j4e2a.4n2ma.14a9j5eaj4ea2.3n2maoa.aoa.5o4lj5eaj4e2a2j2e2a2.3onmaoa.aoa.4ljo4j4e2aj5eamaejeama.monma3ka3.3loljao2lj4eaj4e2ama2e2ama.mn2mgao2k2aoj.jlj2ao3j3e2aj5eam2ana"
				  "2ma.mnmomao2k2fajaj2e2ao4j3eaeaj2e2agmgnonma.m4iak4faea.e2a2lo3j2e2aeaoejean2kn2m2a2m3ieak3f2a3.2a2j7e2aeadoe2ao3k2aoiam4gakf3a2.4j10a2eal2ja2o3k2fmiam3g2af3a2.5j10e3a.jeak6faea.m2"
				  "ga6.6j7eje4a.a3k5f2a3.mg2a2.11ej4e6a2.4mfkf3a4.g3a.12e2j2e7a.5ma2fa3ga.2g3a.10j.2e2j4e3a2.5m3a3g2a.3ga2.9lj2a.lj2ae2a3.6ag4mg2a.14j4eaj3ea5.7a2gag2a2.14lj2a3j2ea2jea2.9a2g2a.10a7je"
				  "a.aea3ja2.24ai3c4aea.5lj2a.23aci3nc4a.5j4ea.21ac2i3c4b2a.2a5ja2.21ab2i3b6a3i2c3a3.21a14i3nc3a2.33aci3c4ba.32ab2i3b6a.31ab2i3b6a.31a13.15" },
				{ 3, 42, 48, 21, 48,
				  ".23l2.33j2l6j2l3.27j2el2j11.24j2l3ej11ej.22jl6ae2jejejeje4.20jld7lae9a3.19d11ja9.20jd13j7a.20dj3d4j4d3j4e2a.19jdaj3d2j4ahd2j4e3a.18joa3jd2j2a2ohd3j4e2a.18joa2oajdja2o2hd3j4e2aj.17j"
				  "oa2o2ada3o2hd3j3e3aj2.16jha2ohd2oa2o2hd3eje4aj2e.16do3hd2ho4hd3je4a2j2ea.15jh4d3h4d3e6a2j3e.15ad14e5a2j4ea.15ed12e6a2j4ea.16ed9e7a2j6e.17ed6j3e5a2eaj4e2a.6ma.9ae3j5e3a3j2aj5ea.5m3a"
				  ".9a2e7a3j3e2j4e2a.5n2ma.11a9j5eaj4eama.3n2maoa.aoa.2o4lj5eaj4e2a2j2e2ama.3onmaoa.aoa.ljo4j4e2aj5eanaejeam2a.monma3ka3loljao2lj4eaj4e2ama2e2anma.mn2mgao2k2ajlj2ao3j3e2aj5eama5nma.mn"
				  "momao2k2faje2ao4j3eaeaj2e2am3gnonma.m4iak4fae2a2lo3j2e2aeaoejean3kn2m2a2m3ieak3f2a.a2j7e2aeadoe2amo3k2aoiam4gakf3a2.j10a2eal2ja2ko3k2fmiam3g2af3a2.2j10e3a.jea2k6faea.m2ga6.3j7eje4a"
				  ".a3mk5f2a3.mg2a2.8ej4e6a2.4m2fkf3a4.g3a.9e2j2e7a.5gma2fa3ga.2g3a.10e2j4e3a2.6ag2a3g2a.3ga2.10jae2je2a3.8a4mg2a.17ja8.12g2a2.13j.3aea3ea2.j.11g2a.13lj2a.9lj2a.24j4ea.7j5a.19a5j2a3.8"
				  "a6.16a2i2c3a2ea.7a2i2c3a2.14a2i3nc3a3.6a2i3nc3a2.13aci3c4ba.7aci3c4ba.12ab2i3b6a.5ab2i3b6a.11ab2i3b6a.5ab2i3b6a.11a13.5a13.9" },
				{ 3, 44, 49, 24, 49,
				  ".26l2.35j2l6j2l3.29j2el2j11.26j2l3ej11ej.24jl6ae2jejejeje4.22jld7lae9a3.21d11ja9.22jd13j7a.22dj3d4j4d3j4e2a.21jdaj3d2j4ahd2j4e3a.20joa3jd2j2a2ohd3j4e2a.20joa2oajdja2o2hd3j4e2aj.19j"
				  "oa2o2ada3o2hd3j3e3aj2.18jha2ohd2oa2o2hd3eje4aj2e.18do3hd2ho4hd3je4a2j2ea.17jh4d3h4d3e6a2j3e.17ad14e5a2j4ea.17ed12e6a2j4ea.18ed9e7a2j6e.19ed6j3e5a2eaj4e2a.5ma.12ae3j5e3a3j2aj5ea.4m3"
				  "a.12a2e7a3j3e2j4e2a.4n2ma.14a9j5eaj4ea2.3n2maoa.aoa.5o4lj5eaj4e2a2j2e2a2.3onmaoa.aoa.4ljo4j4e2aj5ea.2ejeama.monma3ka3.3loljao2lj4eaj4e2a.a2e2ama.mn2mgao2k2aoj.jlj2ao3j3e2aj5eanon2a"
				  "2ma.mnmomao2k2fajaj2e2ao4j3eaeaj2e2an2mnonma.m4iak4faea.e2a2lo3j2e2aeaoejean2kn2m2a2m3ieak3f2a3.2a2j7e2aeadoe2ao3k2aoiam4gakf3a2.4j10a2eal2ja2o3k2fmiam3g2af3a2.5j10e3a.jeak6faea.m2"
				  "ga6.6j7eje4a.a3k5f2a3.mg2a2.11ej4e6a2.5fkf3a4.g3a.12e2j2e7a.6a2fa3ga.2g3a.13e2j4e3a2.8a3g2a.3ga2.13lae2je2a3.11mg2a.18j3a8.11g2a2.18lj3ea2jea2.11g2a.14a8ja3ea2.28ai3c4lj2a.31aci3nc"
				  "2j4ea.29ac2i3ca5ja2.29ab2i2a2i2c3a3.29a6i3nc3a2.33aci3c4ba.32ab2i3b6a.31ab2i3b6a.31a13.19" },
				{ 3, 42, 48, 21, 48,
				  ".23l2.33j2l6j2l3.27j2el2j11.24j2l3ej11ej.22jl6ae2jejejeje4.20jld7lae9a3.19d11ja9.20jd13j7a.20dj3d4j4d3j4e2a.19jdaj3d2j4ahd2j4e3a.18joa3jd2j2a2ohd3j4e2a.18joa2oajdja2o2hd3j4e2aj.17j"
				  "oa2o2ada3o2hd3j3e3aj2.16jha2ohd2oa2o2hd3eje4aj2e.16do3hd2ho4hd3je4a2j2ea.15jh4d3h4d3e6a2j3e.15ad14e5a2j4ea.15ed12e6a2j4ea.16ed9e7a2j6e.17ed6j3e5a2eaj4e2a.6ma.9ae3j5e3a3j2aj5ea.5m3a"
				  ".9a2e7a3j3e2j4e2a.5n2ma.11a9j5eaj4eama.3n2maoa.aoa.2o4lj5eaj4e2a2j2e2ama.3onmaoa.aoa.ljo4j4e2aj5eanaejeam2a.monma3ka3loljao2lj4eaj4e2ama2e2anma.mn2mgao2k2ajlj2ao3j3e2aj5eama5nma.mn"
				  "momao2k2faje2ao4j3eaeaj2e2am3gnonma.m4iak4fae2a2lo3j2e2aeaoejean3kn2m2a2m3ieak3f2a.a2j7e2aeadoe2amo3k2aoiam4gakf3a2.j10a2eal2ja2ko3k2fmiam3g2af3a2.2j10e3a.jea2k6faea.m2ga6.3j7eje4a"
				  ".a3mk5f2a3.mg2a2.8ej4e6a2.4m2fkf3a4.g3a.9e2j2e7a.5gma2fa3ga.2g3a.10e2j4e3a2.6ag2a3g2a.3ga2.10jae2je2a3.8a4mg2a.17ja8.12g2a2.17aea3ja2.13g2a.17lj2a.lj2a.32j4ej5a.27a5j2a9.24a2i2c3a2"
				  "ea2i2c3a2.22a2i3nc3a3i3nc3a2.21aci3c4baci3c4ba.20ab2i3b4ab2i3b6a.19ab2i3b4ab2i3b6a.19a23.13" },
				{ 3, 38, 48, 19, 48,
				  ".21l2.29j2l6j2l3.23j2el2j11.20j2l3ej11ej.18jl6ae2jejejeje4.16jld7lae9a3.15d11ja9.16jd13j7a.16dj3d4j4d3j4e2a.15jdaj3d2j4ahd2j4e3a.14joa3jd2j2a2ohd3j4e2a.14joa2oajdja2o2hd3j4e2aj.13j"
				  "oa2o2ada3o2hd3j3e3aj2.12jha2ohd2oa2o2hd3eje4aj2e.12do3hd2ho4hd3je4a2j2ea.11jh4d3h4d3e6a2j3e.11ad14e5a2j4ea.11ed12e6a2j4ea.12ed9e7a2j6e.13ed6j3e5a2eaj4e2a.13ae3j5e3a3j2aj5ea.14a2e7a"
				  "3j3e2j4e2a.4ma.2ma.6a9j5eaj4ea2.2m3amaoa.aoao2lj5eaj4e2a2j2e2a2.2n2manaoa.aoao3j4e2aj5eamaejea3.n2ma9o3lj4eaj4e2ama2e2a3.onma2nma2loljao2j3e2aj5eam2ama3.monmganmgajlj2ao3j3eaeaj2e2"
				  "agmg4a.mn2mganko2k3eao3j2e2aeaoejean3ma2.2mnmomamo4k2a2j5e2aead2e2am4a2.2m4iak2o2k3faj6a2ea6n3m3a.m3ieak7faj6e3a.4n2oam3a.m4gamk4f2a2j3eje4a.4mna3m2a.m3g2amf6aj3e6a2.4m2a3m2a2.m2ga"
				  "2mga6j2e7a.5m2a3mga2.mg2a2g2a4le2j4e3a2.5m4g3a.2g3ag3a.2j3ae2je2a3ea.4ag5a2.2g3ag3a.3j2ea7ea2.5a2ga3.4ga2.ga2.3aja2.4aja2.8a3.15lj2a.4lj2a.25j4ea.2j4ea.22a5ja7ja2.20a2i2c3a3i2c3a3."
				  "19a2i3nc3a2i2nc3a2.19aci3c4bai2c4ba.18ab2i3b6aib6a.17ab2i3b6aib6a.17a21.12" },
				{ 4, 43, 50, 22, 50,
				  ".15j2.39jmoj2aj2.32m2j2m2j2momj2c.28momj6m2j2dacj.26jmj5dj5dacj3.24j4da4djd2a2gcj3m7.16ad3a2na8gcj11m.15a5n5a2j2igcj3aj8d.11a.ja4n3a4n2igcj4aj8d.11a2o2fa2nao3fa2igcj2d2aj9a.10a2o3f"
				  "a2o5faigcj2d3aj5djd2.10aoa2ofa2oa2o2faig2cj2d2adjdjd5a.9aoa2o2faoa2o2faig2cj2d2ad6a4.9aoa2o2faoa2o2faig2cjd3ajm2a4.12afa2ofa2oa2o2fan2djd4aj4.16ao3fa2fo4fan2jd4a2j6.14af4anaf4an2d6"
				  "a2j6d.10o2f2a4l3a5l2d5a2j7da.8fo2f3l12d6a2j8d.8f5bal9d7a2djdjdjdjd2a.7f4b2adl6j3d5a3d10a.8bfb2an.ad3j5d3a3j2.a10.8a5nolahd7a3j5.3aka2.17lo3h2a6djdjdjd2.l2k3a.16ho3h3ag4ad7alolk3a.1"
				  "5h2oh3bag5.a7la3kea.6k3ag5h6baig4a.6k2a3k2a2.3k7g4h4b3aig5a.5k2a3k2a2.3lo4k2ag4b5a3g4ca.5k3ake2a.3ko6k2alg2a6iag4ca6e2ke4a.3o7k2alg4a2lia2g4cao6l3ka2.3ko8k2g5aga4g3c2ab6k4a2.3ko3a2"
				  "o3keag4ag7c3a6kl3k3a.2o3aigao2keag3c2ag3cgc4a.5l2oak3a.2o3iog2o2keag3c2ao6f2a2.5kla3k2a.2o3g3co2kelg4cao6f2a.6k2a3k2a2.o3g3co2kelg3c2af7a2.6k2a3kea2.o3agcao2e2agcgc2af5a3.7k4e3a.2k"
				  "o3a2o3e2acgc2a10.7ae5a2.2ko6f2e2c5al2ia2lia2.8a2ea3.4o5f2e2ac5a2ia3la2.11a3.5eo2f4e2ac4a2.4nl2a.20ef4e2aglc3a.4l4ia.19e2k3e2g2lc2a2.2a5la2.20ae3ac5a5g2o3a3.20a14ioio3ga2.32ag2i2o3g"
				  "ca.31ac5o3c3a.30ac5o3c3a.30a13.16" },
				{ 4, 43, 49, 22, 49,
				  ".15j2.39jmoj2aj2.32m2j2m2j2momj2c.28momj6m2j2dacj.26jmj5dj5dacj3.24j4da4djd2a2gcj3m7.16ad3a2na8gcj11m.15a5n5a2j2igcj3aj8d.11a.ja4n3a4n2igcj4aj8d.11a2o2fa2nao3fa2igcj2d2aj9a.10a2o3f"
				  "a2o5faigcj2d3aj5djd2.10aoa2ofa2oa2o2faig2cj2d2adjdjd5a.9aoa2o2faoa2o2faig2cj2d2ad6a4.9aoa2o2faoa2o2faig2cjd3ajm2a4.12afa2ofa2oa2o2fan2djd4aj4.16ao3fa2fo4fan2jd4a2j6.14af4anaf4an2d6"
				  "a2j6d.13a5l3a5l2d5a2j7da.13dl12d6a2j8d.14dl9d7a2djdjdjdjd2a.14dl6j3d5a3d10a.7of2.5ad3j5d3a3j2.a10.6o3f2a.4ahd7a3j5.16fo2f2a.3o3h2a6djdjdjd2.15f5aonho3h3ag4ad7a2k3a2.8bf2b2al2h2oh3b"
				  "ag5.a7l3k3a.6kab3a2g2h6baig4a.6kla3k2a.4k5a2g4h4b3aig5a.5k2a3k2a2.3lo4k2ag4b5a3g4ca.5k2a3kea2.2ko6k2alg2a6iag4ca6ek3e3a.3o7k2alg4a2lia2g4cao5al3kea2.2ko8k2g5aga4g3c2ab6k5a.3ko3a2o3"
				  "keag4ag7c3a6klolk3a.2o3aigao2keag3c2ag3cgc4a.5kla3k2a.2o3iog2o2keag3c2ao6f2a2.5k2a3k2a2.o3g3co2kelg4cao6f2a.6k2a3kea2.o3g3co2kelg3c2af7a2.6ek2e4a.2o3agcao2e2agcgc2af5a3.8ae3a3.2ko3"
				  "a2o3e2acgc2a10.9a4.4ko6f2e2c5a2ia3ia2.l.17o5f2e2ac5a.8nl2a.15eo2f4e2ac4a2.7l5a.15ef4e2aglc3a2.8a6.14e2k3e2g2lc2a2.7a2g2o3a2.15e3ac5a3.6a2ioio3ga2.14ag2i2a4ca.7ag2i2o3gca.13ac5o3c3a"
				  ".5ac5o3c3a.12ac5o3c3a.5ac5o3c3a.12a13.5a13.9" },
				{ 4, 43, 50, 22, 50,
				  ".15j2.39jmoj2aj2.32m2j2m2j2momj2c.28momj6m2j2dacj.26jmj5dj5dacj3.24j4da4djd2a2gcj3m7.16ad3a2na8gcj11m.15a5n5a2j2igcj3aj8d.11a.ja4n3a4n2igcj4aj8d.11a2o2fa2nao3fa2igcj2d2aj9a.10a2o3f"
				  "a2o5faigcj2d3aj5djd2.10aoa2ofa2oa2o2faig2cj2d2adjdjd5a.9aoa2o2faoa2o2faig2cj2d2ad6a4.9aoa2o2faoa2o2faig2cjd3ajm2a4.12afa2ofa2oa2o2fan2djd4aj4.16ao3fa2fo4fan2jd4a2j6.14af4anaf4an2d6"
				  "a2j6d.10o2f2a4l3a5l2d5a2j7da.8fo2f3l12d6a2j8d.8f5bal9d7a2djdjdjdjd2a.7f4b2adl6j3d5a3d10a.8bfb2an.ad3j5d3a3j2.a10.8a5nolahd7a3j5.24lo3h2a6djdjdjd2.23ho3h3ag4ad7a.22h2oh3bag5.a7.13k3"
				  "ag5h6baig4a.18k7g4h4b3aig5a.7a4.6lo4k2ag4b5a3g4ca.5l2olk3a.3ko6k2alg2a6iag4ca6kl2k4a2.2o7k2alg4a2lia2g4cao5al3kea2.2ko8k2g5aga4g3c2ab6k5a2.2ko3a2o3keag4ag7c3a6kl3k3a.2o3aigao2keag3"
				  "c2ag3cgc4a.5k5e2a2.o3iog2o2keag3c2ao6f2a2.5a8.2o3g3co2kelg4cao6f2a.9a3.4o3g3co2kelg3c2af7a2.16o3agcao2e2agcgc2af5a3.17ko3a2o3e2acgc2a10.17ko6f2e2c5al2ia2lia2.18o5f2e2ac5a2la3ia2.19"
				  "eo2f4e2ac4a2nl2a.24ef4e2aglc3al4ia.23e2k3e2g2lc2a5la2.25e3ac5a2go3a3.28a6ioio3ga2.32ag2i2o3gca.31ac5o3c3a.30ac5o3c3a.30a13.20" },
				{ 4, 43, 49, 22, 49,
				  ".15j2.39jmoj2aj2.32m2j2m2j2momj2c.28momj6m2j2dacj.26jmj5dj5dacj3.24j4da4djd2a2gcj3m7.16ad3a2na8gcj11m.15a5n5a2j2igcj3aj8d.11a.ja4n3a4n2igcj4aj8d.11a2o2fa2nao3fa2igcj2d2aj9a.10a2o3f"
				  "a2o5faigcj2d3aj5djd2.10aoa2ofa2oa2o2faig2cj2d2adjdjd5a.9aoa2o2faoa2o2faig2cj2d2ad6a4.9aoa2o2faoa2o2faig2cjd3ajm2a4.12afa2ofa2oa2o2fan2djd4aj4.16ao3fa2fo4fan2jd4a2j6.14af4anaf4an2d6"
				  "a2j6d.13a5l3a5l2d5a2j7da.13dl12d6a2j8d.14dl9d7a2djdjdjdjd2a.14dl6j3d5a3d10a.7of2.5ad3j5d3a3j2.a10.6o3f2a.4ahd7a3j5.16fo2f2a.3o3h2a6djdjdjd2.15f5aonho3h3ag4ad7a2k3a2.8bf2b2al2h2oh3b"
				  "ag5.a7l3k3a.6kab3a2g2h6baig4a.6kla3k2a.4k5a2g4h4b3aig5a.5k2a3k2a2.3lo4k2ag4b5a3g4ca.5k2a3kea2.2ko6k2alg2a6iag4ca6ek3e3a.3o7k2alg4a2lia2g4cao5al3kea2.2ko8k2g5aga4g3c2ab6k5a.3ko3a2o3"
				  "keag4ag7c3a6klolk3a.2o3aigao2keag3c2ag3cgc4a.5kla3k2a.2o3iog2o2keag3c2ao6f2a2.5k2a3k2a2.o3g3co2kelg4cao6f2a.6k2a3kea2.o3g3co2kelg3c2af7a2.6ek2e4a.2o3agcao2e2agcgc2af5a3.8ae3a3.2ko3"
				  "a2o3e2acgc2a10.9a4.4ko6f2e2c5a2ia3la2.19o5f2e2ac5al2a.nl2a.19eo2f4e2ac4a2l2il5a.19ef4e2aglc3al2a9.18e2k3e2g2lc2a4ia2g2o3a2.19e3ac5a2oga3ioio3ga2.22a5o3gcag2i2o3gca.21ac5o3cac5o3c3a"
				  ".20ac5o3cac5o3c3a.20a23.13" },
				{ 4, 43, 49, 22, 49,
				  ".15j2.39jmoj2aj2.32m2j2m2j2momj2c.28momj6m2j2dacj.26jmj5dj5dacj3.24j4da4djd2a2gcj3m7.16ad3a2na8gcj11m.15a5n5a2j2igcj3aj8d.11a.ja4n3a4n2igcj4aj8d.11a2o2fa2nao3fa2igcj2d2aj9a.10a2o3f"
				  "a2o5faigcj2d3aj5djd2.10aoa2ofa2oa2o2faig2cj2d2adjdjd5a.9aoa2o2faoa2o2faig2cj2d2ad6a4.9aoa2o2faoa2o2faig2cjd3ajm2a4.12afa2ofa2oa2o2fan2djd4aj4.16ao3fa2fo4fan2jd4a2j6.14af4anaf4an2d6"
				  "a2j6d.13a5l3a5l2d5a2j7da.13dl12d6a2j8d.14dl9d7a2djdjdjdjd2a.14dl6j3d5a3d10a.15ad3j5d3a3j2.a10.16ahd7a3j5.3aka2.18o3h2a6djdjdjd2.l2k3a.16ho3h3ag4ad7alolk3a.7f.7h2oh3bag5.a7la3kea.5o"
				  "3f2g4lh6baig4a.6k2a3k2a2.3ko3f2ao3nh4b3aig5a.5k2a3k2a2.3f6bli2g2b5a3g4ca.5k3ake2a.3kof4bakalg2a6iag4ca6e2ke4a.3o2bfb3akalg4a2lia2g4cao6l3ka2.3ko3aba2ok2g5aga4g3c2ab6k4a2.3ko3a2o3ke"
				  "ag4ag7c3a6kl3k3a.2o3aigao2keag3c2ag3cgc4a.5l2oak3a.2o3iog2o2keag3c2ao6f2a2.5kla3k2a.2o3g3co2kelg4cao6f2a.6k2a3k2a2.o3g3co2kelg3c2af7a2.6k2a3kea2.o3agcao2e2agcgc2af5a3ia.5k4e3a.2ko3"
				  "a2o3e2acgc2a9ia2.5ae5a2.2ko6f2e2c5a3.4ala2.7a2ea3.4o5f2e2ac5ala.4nl2a.9a3.5eo2f4e2ac4a2lia.2l4ia.17ef4e2aglc3a2la7la2.17e2k3e2g2lc2a2oa3g2o3a3.19e3ac5a2o2ga2oio3ga2.24a4io3gcai2o3g"
				  "ca.23ac5o3c3aco3c3a.22ac5o3c3aco3c3a.22a21.14" },
				{ 5, 46, 49, 27, 49,
				  ".26n6.36l4nl6n2.31l16.28l2n5l2nl9.26lj2n3j4l11h.23lj11nl10a.22j13l11.19a.ja4j3a4j2nl10h.19a2o2fa2jao3fa2nl10ha.18a2o3fa2o5fajl11h.18aoa2ofa2oa2o2fajnl10ha.17aoa2o2faoa2o2fajnl10ha."
				  "17aoa2o2faoa2o2fan2l11h.17afa2ofa2oa2o2fan3l10ha.17ao3fa2fo4fan3l10ha.17af4anaf4an2hnl11h.17a5l3a5l2h2l10h2a.17hl12h3nl10ha.18hl9h5nl10ha.12cmo2f.2hl9h5l10ha.8cfmo2fc3.3ah3l5h3a2nl"
				  "gl2gl2gl2g.4c2fmof2c3.7a2h7a3.2lj2lj2lj2hgacfomf2c3o2i3.6db2a2d2ba2.4j9g2af2c3.3o4i2a.3bdodb2dodb2a.5j8g2a.7i2o2i3ea.2b2db4ab3aj.4j8g2a.7i7ea.3b6ab3aja.4j7g2a.8i4e2a2la.a11j2a4j7g2"
				  "a.8e6a2hanol2ak3a2j3gao4j6g2a.9ae2a3ha2n2l2ak2j6gac4j6g2a.10a3.2a3l3haj8ga4jm2j4g2a.18ah2a2j7g2a.3m2oa2g4a.19a4j6g3a.3jma3ja4.19j7gjg4a.3j2a3j2a2.21gj4g6a2.3j2a3jga2.21g2j2g7a.4j4g"
				  "3a.20l.2g2j4g3a2.4ag5a2.19nl2a.ag2jg2a3.6a2ga3.19l4hala8.8a3.20nl2a3l2ha2lha2.26a7lha.aha3la2.26ajokj3maha.5nl2a.25ajk4j2m2a.5l4ha.23aj8m3a.2a5la2.23ag8m3a3j5a3.23a14kok2j2ma2.35aj"
				  "2k2j3m2a.34ag8m3a.33ag8m3a.33a13.14" },
				{ 5, 47, 48, 27, 48,
				  ".26n6.37l4nl6n2.32l16.29l2n5l2nl9h.26lj2n3j4l11h.24lj11nl10a.23j13l11.20a.ja4j3a4j2nl10h.20a2o2fa2jao3fa2nl10ha.19a2o3fa2o5fajl11h.19aoa2ofa2oa2o2fajnl11a.18aoa2o2faoa2o2fajnl11h.1"
				  "8aoa2o2faoa2o2fan2l11ha.17afa2ofa2oa2o2fan3l11h.18ao3fa2fo4fan3l10h2a.17af4anaf4an2h2l11ha.17a5l3a5l2h2nl11a.18hl12h3nl10h2.16c.2hl9h6l11ha.10c2fmo2f.2hl9h5nl10ha.5c2mfomf3c3.3ah3l"
				  "5h3a3lgl2gl2gl2ga.cf2mof3ci4.7a2h7a3.2nj2lj2lj2lg2.f3c4.o4i2a.5db2a2d2ba2.5j9g2a.c.6o4i2ea.2bdodb2dodb2a.5j9g2a.7i7ea.2b2db4ab3aj.5j8g2a.8i5e2al.2b6ab3aja.4j8g2a.8ei2e3a2la.a11j2a4"
				  "gj7g2a.9e4a2lhanol2ak3a2j3gao3amj6g2a.10a4.a3n2l2ak2j6gac4j7g2a.16a.l3haj8ga4jmomj4g2a.18ah2a2j7g2a.3jma4g4a.19a4j6g3a.3j2a3j2a4.19j7gjg4a.3j2a3jga2.22gj4g6a2.3gj2g4a.23g2j2g7a.5ag"
				  "3a3.24g2j4g3a2.6a4.26lag2jg2a3.38la8.34l.3aha3ha2.l.32nl2a.9nl2a.29l4ha.7l5a.24a5l2a3.8a6.21a2j5a2ha.7a2j5a2.19a2kok2j2ma3.6a2kok2j2ma2.18aj2k2j3m2a.7aj2k2j3m2a.17ag8m3a.5ag8m3a.16"
				  "ag8m3a.5ag8m3a.16a13.5a13.8" },
				{ 5, 46, 49, 27, 49,
				  ".26n6.36l4nl6n2.31l16.28l2n5l2nl9.26lj2n3j4l11h.23lj11nl10a.22j13l11.19a.ja4j3a4j2nl10h.19a2o2fa2jao3fa2nl10ha.18a2o3fa2o5fajl11h.18aoa2ofa2oa2o2fajnl10ha.17aoa2o2faoa2o2fajnl10ha."
				  "17aoa2o2faoa2o2fan2l11h.17afa2ofa2oa2o2fan3l10ha.17ao3fa2fo4fan3l10ha.17af4anaf4an2hnl11h.17a5l3a5l2h2l10h2a.17hl12h3nl10ha.18hl9h5nl10ha.12cmo2f.2hl9h5l10ha.8cfmo2fc3.3ah3l5h3a2nl"
				  "gl2gl2gl2g.4c2fmof2c3.7a2h7a3.2lj2lj2lj2hgacfomf2c3o2i3.6db2a2d2ba2.4j9g2af2c3.3o4i2a.3bdodb2dodb2a.5j8g2a.7i2o2i3ea.2b2db4ab3aj.4j8g2a.7i7ea.3b6ab3aja.4j7g2a.8i4e2a2la.a11j2a4j7g2"
				  "a.8e6a2hanol2ak3a2j3gao3aj6g2a.9ae2a3ha2n2l2ak2j6gac4j6g2a.10a3.2a3l3haj8ga4jm2j4g2a.18ah2a2j7g2a.3j4ag4a.19a4j6g3a.3a10.19j7gjg4a.6a3.24gj4g6a2.33g2j2g7a.35g2j4g3a2.35nag2jg2a3.35"
				  "l3a8.35nl3ha2lha2.30a8la3ha2.30ajokj3mnl2a.33ajk4j2l4ha.31aj6a5la2.31ag4a2j5a3.31a6kok2j2ma2.35aj2k2j3m2a.34ag8m3a.33ag8m3a.33a13.18" },
				{ 5, 45, 48, 27, 48,
				  ".26n6.35l4nl6n2.30l16.27l2n5l2nl9.25lj2n3j4l11.23lj11nl10.22j13l10h.18a.ja4j3a4j2nl9ha.18a2o2fa2jao3fa2nl10h.18a2o3fa2o5fajl11a.17aoa2ofa2oa2o2fajnl9h2.17aoa2o2faoa2o2fajnl10ha.16a"
				  "oa2o2faoa2o2fan2l11a.16afa2ofa2oa2o2fan2l10h2.17ao3fa2fo4fan3l10ha.16af4anaf4an2hnl9h2a.16a5l3a5l2hnl10ha.17hl12h3l11a.15c.2hl9h5nl9h2.10c2fmo2f.2hl9h4nl10ha.4c2mfomf3c3.3ah3l5h3a2"
				  "l2gl2gl2gh2acf2mof3ci4.7a2h7a3.jlj2lj2ljghaf3c4.o4i2a.5db2a2d2ba2.3j9g2a.c.6o4i2ea.2bdodb2dodb2a.4j8g2a.7i7ea.2b2db4ab3aj.3j8g2a.8i5e2al.2b6ab3aja.3j7g2a.8ei2e3a2la.a11j2a4j6g2a.9e"
				  "4a2lhanol2ak3a2j3gao3j6g2a.10a4.a3n2l2ak2j6gac4j5g2a.16a.l3haj8ga4jmj4g2a.18ah2a2j7g2a.3jma2g4a.19a4j6g3a.3j2a7.19j7gjg4a.3j2a3jga2.20gj4g6a2.3gj2g4a.21g2j2g7a.5ag3a3.22g2j4g3a2.6a"
				  "4.24lag2jg2a3.36la8.36aha3la2.36nl2a.nl2a.35l4hl5a.30a5l2a9.27a2j5a2ha2j5a2.25a2kok2j2ma3kok2j2ma2.24aj2k2j3m2aj2k2j3m2a.23ag8mag8m3a.22ag8mag8m3a.22a23.10" },
				{ 5, 46, 48, 27, 48,
				  ".26n6.36l4nl6n2.31l16.28l2n5l2nl9.26lj2n3j4l11h.23lj11nl10a.22j13l11.19a.ja4j3a4j2nl10h.19a2o2fa2jao3fa2nl10ha.18a2o3fa2o5fajl11h.18aoa2ofa2oa2o2fajnl10ha.17aoa2o2faoa2o2fajnl10ha."
				  "17aoa2o2faoa2o2fan2l11h.17afa2ofa2oa2o2fan3l10ha.17ao3fa2fo4fan3l10ha.17af4anaf4an2hnl11h.17a5l3a5l2h2l10h2a.c4.12hl12h3nl10ha.fo2mo2mo2mf2mc3.hl9h5nl10ha.c9o2i3f2.2hl9h5l10ha.9o4i"
				  "2ac.3ah3l5h3a2nlgl2gl2gl2g.8i2o2i3ea.4a2h7a3.2lj2lj2lj2hga.7i7ea.4db2a2d2ba2.4j9g2a.8i4e2a2.2bdodb2dodb2a.5j8g2a.8e6a2l.b2db4ab3aj.4j8g2a.9ae2a3nla.b6ab3aja.4j7g2a.10a3.hlha.a11j2a"
				  "4j7g2a.15a3nol2ak3a2j3gao4j6g2a.18n2l2ak2j6gac4j6g2a.18l3haj8ga4jm2j4g2a.18ah2a2j7g2a.3m2oa2g4a.19a4j6g3a.3jma3ja4.19j7gjg4a.3j2a3j2a2.21gj4g6a2.3j2a3jga2.21g2j2g7a.4j4g3a.22ng2j4g"
				  "3a2.4ag5a2.21l3ag2jg2a3ha.4a2ga3.23l2ha7ha2.6a3.24ala2.4ala2.34nl2a.4nl2a.33l4ha.2l4ha.30a5la7la2.28a2j5a3j5a3.27a2kok2j2ma2ok2j2ma2.27aj2k2j3m2ak2j3m2a.26ag8m3ag4m3a.25ag8m3ag4m3a"
				  ".25a21.12" },
				{ 6, 47, 54, 27, 54,
				  ".13j4.42l3j3a.17j3.19l2ol2j3a.14jl3j3.16jl2ol2j3a.13jlo2lj4.15c3lj3b3a.12jlo2lj4a.14c3j4b3a.12j2l2j5a.14chc4b3a2.h5bh.4c2j5b2a.15c5b3ah3c4bhch.2chc4b3a.15c5b2h3c7hc3hc6b3a.16ac3bh2"
				  "c9hc10b2a2.17a3hbhc9hc10ba2.21b3c9hc6ba5.21b2a3bc4b3hc6ba.23a.ba3n2aba7c5ba.24a3ogan2a2o2ga2c6b2a.23a2o3ga3o4gac7ba.23aoa2oga2oa2o2ganchc4ba.23aoa2o2gaoa2o2gan2c5ba.23aoa2o2gaoa2o2"
				  "gan2bhc3ba.23aga2oga2oa2o2gan2chc3ba.24ao3ga2go4gan2bhc3ba.24agog2anago2ga2nb2hc2b2.26aga2l2a2g2a2lb3hcb2a.27a2l5a2l2b7a.29b2l6c2b5a2.5aka2.16oe.4ab3c5b3a3.5m2k3a.14eob.5a2b7a3.6m2"
				  "omk3a.12mob.8a8.8kma3kja.11eoe.7j4an5.8k2a3k2a2.9eoe.7jloj3on5.7k2a3k2a2.8ei3.7jl2j3aon4a.6k3akj2a.8io3i3.5j6aon5a6j2kj4a.7mio3i2ea.4j6an5fao6m3ka2.7boi6eahc.hcj5an5fae6k4a2.6boei6"
				  "eahcaohcaj2an6fa6km3k3a.3e2mebei3e3ab2ahc2a3n6f2a.5m2oak3a.e2o2eb.2ae3a6cb2an7f3a.5kma3k2a.2o2e2b.3a5.4b2a2n4fnf4aoca.2k2a3k2a2.2e2b2.13a2n4f6a2hca.2k2a3kja2.4b.15f2n2f7abcba2.k4j3"
				  "a.19c.2f2n4f3a2.a3i2aj5a2.18hc2a.af2nf2a3.3o3i3aja3.18c4baca8.3o3i3a4.19hc2a3c2ba2cba2.2i7ea.16a7cba.aba3ca2.4i5ea2.15acohc4aba.5hc2a.4ei2e3a.15ach4c4a.5c4ba.4ae2a3.14ac9b2a.2a5ca2"
				  ".5a4.15ab11a3c5a3.24a14hoh2c3a2.36ac2h2c4ba.35ab11a.34ab11a.34a13.15" },
				{ 6, 47, 53, 27, 53,
				  ".13j4.42l3j3a.17j3.19l2ol2j3a.14jl3j3.16jl2ol2j3a.13jlo2lj4.15c3lj3b3a.12jlo2lj4a.14c3j4b3a.12j2l2j5a.14chc4b3a2.h5bh.4c2j5b2a.15c5b3ah3c4bhch.2chc4b3a.15c5b2h3c7hc3hc6b3a.16ac3bh2"
				  "c9hc10b2a2.17a3hbhc9hc10ba2.21b3c9hc6ba5.21b2a3bc4b3hc6ba.23a.ba3n2aba7c5ba.24a3ogan2a2o2ga2c6b2a.23a2o3ga3o4gac7ba.23aoa2oga2oa2o2ganchc4ba.23aoa2o2gaoa2o2gan2c5ba.23aoa2o2gaoa2o2"
				  "gan2bhc3ba.23aga2oga2oa2o2gan2chc3ba.24ao3ga2go4gan2bhc3ba.24agog2anago2ga2nb2hc2b2.26aga2l2a2g2a2lb3hcb2a.27a2l5a2l2b7a.29b2l6c2b5a2.25oe.4ab3c5b3a3.25oeb.5a2b7a3.7ak3a2.13meb.8a8"
				  ".8km3k3a.11oeb.7j4an5.8kma3k2a.10mib.7jloj3on5.7k2a3k2a2.8o3i2.6jl2j3aon4a.6k2a3kja2.7io3i3a.4j6aon5a6jk3j3a.7mi2oi3ea.4j6an5fao5am3kja2.6oei6eahc.hcj5an5fae6k5a.4e2mebi5e2ahcaohca"
				  "j2an6fa6kmomk3a.e2o2e2.2eie3a2b2ahc2a3n6f2a.5kma3k2a.2o2e2b.2a2ea7cb2an7f3a.5k2a3k2a2.2e2b2.4a3.5b2a2n4fnf4aoca.2k2a3kja2.3eb.14a2n4f6a2hca.2jk2j4a.5b.15f2n2f7abcba2.2aj3a3.22f2n4f"
				  "3a2.a3.2i2a4.24caf2nf2a3.5o3i3.27ca8.5o3i3a.22c.3aba3ba2.c.3i7ea.20hc2a.9hc2a.2i5ea2.19c4ba.7c5a.ei2e3a.16a5c2a3.8a6.ae2a3.14a2c5a2ba.7a2c5a2.a4.14a2hoh2c3a3.6a2hoh2c3a2.18ac2h2c4b"
				  "a.7ac2h2c4ba.17ab11a.5ab11a.16ab11a.5ab11a.16a13.5a13.8" },
				{ 6, 47, 54, 27, 54,
				  ".13d4.42j3d3a.17d3.19j2kj2d3a.14dj3d3.16dj2kj2d3a.13djk2jd4.15c3jd3b3a.12djk2jd4a.14c3d4b3a.12d2j2d5a.14chc4b3a2.h5bh.4c2d5b2a.15c5b3ah3c4bhch.2chc4b3a.15c5b2h3c7hc3hc6b3a.16ac3bh2"
				  "c9hc10b2a2.17a3hbhc9hc10ba2.21b3c9hc6ba5.21b2a3bc4b3hc6ba.23a.ba3n2aba7c5ba.24a3ogan2a2o2ga2c6b2a.23a2o3ga3o4gac7ba.23aoa2oga2oa2o2ganchc4ba.23aoa2o2gaoa2o2gan2c5ba.23aoa2o2gaoa2o2"
				  "gan2bhc3ba.23aga2oga2oa2o2gan2chc3ba.24ao3ga2go4gan2bhc3ba.24agog2anago2ga2nb2hc2b2.26aga2l2a2g2a2lb3hcb2a.27a2l5a2l2b7a.29b2l6c2b5a2.25oe.4ab3c5b3a3.25eob.5a2b7a3.26mob.8a8.27eoe."
				  "7d4an5.26eoe.7djkd3on5.9a4.11ei3.7dj2d3aon4a.6m2omk3a.8io3i3.5d6aon5a6km2k4a2.6mio3i2ea.4d6an5fao5am3kja2.6boi6eahc.hcd5an5fae6k5a2.5boei6eahcaohcad2an6fa6km3k3a.3e2mebei3e3ab2ahc2"
				  "a3n6f2a.5k5j2a2e2o2eb.2ae3a6cb2an7f3a.5a8.2o2e2b.3a5.4b2a2n4fnf4aoca.5a3.5e2b2.13a2n4f6a2hca.15b.15f2n2f7abcba2.31f2n4f3a2.a3.2o2i2a.25haf2nf2a3.6o4i2a.23c3a8.6io2i3a.23hc3ba2cba2."
				  "6i6a2.17a8ca3ba2.7i4e2a2.16acohc4hc2a.11ae4a2.16ach4c6ba.11a5.16ac6a5ca2.32ab4a2c5a3.32a6hoh2c3a2.36ac2h2c4ba.35ab11a.34ab11a.34a13.19" },
				{ 6, 47, 53, 27, 53,
				  ".13d4.42j3d3a.17d3.19j2kj2d3a.14dj3d3.16dj2kj2d3a.13djk2jd4.15c3jd3b3a.12djk2jd4a.14c3d4b3a.12d2j2d5a.14chc4b3a2.h5bh.4c2d5b2a.15c5b3ah3c4bhch.2chc4b3a.15c5b2h3c7hc3hc6b3a.16ac3bh2"
				  "c9hc10b2a2.17a3hbhc9hc10ba2.21b3c9hc6ba5.21b2a3bc4b3hc6ba.23a.ba3n2aba7c5ba.24a3ogan2a2o2ga2c6b2a.23a2o3ga3o4gac7ba.23aoa2oga2oa2o2ganchc4ba.23aoa2o2gaoa2o2gan2c5ba.23aoa2o2gaoa2o2"
				  "gan2bhc3ba.23aga2oga2oa2o2gan2chc3ba.24ao3ga2go4gan2bhc3ba.24agog2anago2ga2nb2hc2b2.26aga2l2a2g2a2lb3hcb2a.27a2l5a2l2b7a.29b2l6c2b5a2.25oe.4ab3c5b3a3.25oeb.5a2b7a3.7ak3a2.13meb.8a8"
				  ".8km3k3a.11oeb.7d4an5.8kma3k2a.10mib.7djkd3on5.7k2a3k2a2.8o3i2.6dj2d3aon4a.6k2a3kja2.7io3i3a.4d6aon5a6jk3j3a.7mi2oi3ea.4d6an5fao5am3kja2.6oei6eahc.hcd5an5fae6k5a.4e2mebi5e2ahcaohca"
				  "d2an6fa6kmomk3a.e2o2e2.2eie3a2b2ahc2a3n6f2a.5kma3k2a.2o2e2b.2a2ea7cb2an7f3a.5k2a3k2a2.2e2b2.4a3.5b2a2n4fnf4aoca.2k2a3kja2.3eb.14a2n4f6a2hca.2jk2j4a.5b.15f2n2f7abcba2.2aj3a3.22f2n4f"
				  "3a2.a3.4a4.24caf2nf2a3.5o2i2a.28ca8.4o4i2a.27aba3ca2.5io2i3a.26hc2a.hc2a.5i6a2.24c4bc5a.4i4e2a2.20a5c2a9.3ae4a2.19a2c5a2ba2c5a2.3a5.19a2hoh2c3a3hoh2c3a2.26ac2h2c4bac2h2c4ba.25ab9ab"
				  "11a.24ab9ab11a.24a23.12" },
				{ 6, 46, 53, 26, 53,
				  ".12j4.41l3j3a.17j3.18l2ol2j3a.14jl3j3.15jl2ol2j3a.13jlo2lj4.14c3lj3b3a.12jlo2lj4a.13c3j4b3a.12j2l2j5a.13chc4b3a2.h5bh.4c2j5b2a.14c5b3ah3c4bhch.2chc4b3a.14c5b2h3c7hc3hc6b3a.15ac3bh2"
				  "c9hc10b2a2.16a3hbhc9hc10ba2.20b3c9hc6ba5.20b2a3bc4b3hc6ba.22a.ba3n2aba7c5ba.23a3ogan2a2o2ga2c6b2a.22a2o3ga3o4gac7ba.22aoa2oga2oa2o2ganchc4ba.22aoa2o2gaoa2o2gan2c5ba.22aoa2o2gaoa2o2"
				  "gan2bhc3ba.22aga2oga2oa2o2gan2chc3ba.23ao3ga2go4gan2bhc3ba.23agog2anago2ga2nb2hc2b2.25aga2l2a2g2a2lb3hcb2a.26a2l5a2l2b7a.28b2l6c2b5a2.5aka2.14boe.4ab3c5b3a3.5m2k3a.11imeba.5a2b7a3."
				  "6m2omk3a.8o3i2.9a8.8kma3kja.6mio3i3a.5j4an5.8k2a3k2a2e3moei2oi3ea.4jloj3on5.7k2a3k2a2.o2e2ai6ea.4jl2j3aon4a.6k3akj2a.2e2ba.i5e2ac.3j6aon5a6j2kj4a.3ba.3eie3a2ca.2j6an5fao6m3ka2.4b.4"
				  "a2ea3cba2hcj5an5fae6k4a2.11a3.a3hohcaj2an6fa6km3k3a.15a.chc2a3n6f2a.5m2oak3a.17c2b2an7f3a.5kma3k2a.18b2a2n4fnf4aoca.2k2a3k2a2.18a2n4f6a2hca.2k2a3kja2.19f2n2f7abcba2.k4j3a.20hf2n4f3"
				  "a2.a3.2aj5a2.19c3af2nf2a3ba.3o2i2aja3.21c2ba7ba2.2o4i2a3.22aca2.4aca2.3io2i3a.24hc2a.4hc2a.3i6a2.22c4ba.2c4ba.2i4e2a2.20a5ca7ca2.2ae4a2.19a2c5a3c5a3.3a5.19a2hoh2c3a2oh2c3a2.27ac2h2"
				  "c4bah2c4ba.26ab11ab7a.25ab11ab7a.25a21.13" },
				{ 7, 50, 56, 23, 56,
				  ".42b.48b2a.45fcba2.44fcb2a.43f3ib2a.41f3cicba2.38f4c3ib2a.37f3c5ib2a2.26c7f5c6ib3a.25c4k2c13ib3a2.23c2f4ki2kc10i2b2a2.23ci11k2c5i3cba2.23cid7i7kc2i3cb2a.24d11i7kaicb2a2.23cd13ici4c"
				  "ab2a2.13m.10dc3d4c4d3ic2i2baba2.9cb3.m.9cdac3d2c4ahd2i2c2b3a2f9cbiba2m.ml.6cna3cd2c2a2nhd3ic3b2ac10i2ba2.m.m2l.5cna2nacdca2n2hd3ic3b2ac7i3b2a2.2m.n2ml.4cna2n2ada3n2hd3ic2b3ac2i6b3a"
				  "2.3m2n3m2.3cha2nhd2na2n2hd3icb4ai6cb2a3.4m5n2ml.2dn3hd2hn4hd3ib4a2i2bcb4a2.6ml3m4nmlch4d3h4d3i2b4a2cb5a3.7ml5gl2m2nmld12ib4a2cb3a4.9mg2.7glm2d11ib5a2b2a3.25bd9i2b5a6.14mgmn3m8bd6i3"
				  "b5a2.19mgl12.abi4c3b3a3icf2.4a2.10mgn2j3.9a2b7a3c2i3c2fl5a.8mn4j2a.10a8bcbcbci3cbcml3a.7j2n2j3fam5n8c4ab7i3b2al2a.7j7fancal2fcn4h2c5.a12l2a2.7j4f2a2fca.fnfcan3f2c4a.7l2a3l2a2.7f6a2"
				  "b2a.cfc2an3f2c5a.6l2a3g2a2.8af2a3.a3.c2b2anf3c5ba.6gl3g3a.10a3.8b2a2f3c6ba8g5a2.22a2c10ban7m3la2.23c11b2ae7l5a.23c10b3a7m2nml3a.22c7bcb4anca.3lma3lga.23bc4b6a2fca.3l2a3l2a2.22b2c2b"
				  "7abcba2.2l2a3l2a2.20c.2b2c4b3a2.a3j2.l3alg2a.20fc2a.fc2ab2a3.3n3j3glg4a.19c4bac3ba5.3n3j3ag3a2.20fc2a3c2ba2cba2.2j7fa4.16a7cba.aba3ca2.4j5fa2.18aji2j4aba.5fc2a.4fj2f3a.18ajni2nj4a."
				  "5c4ba.4af2a3.17aj3i2j4f2a.2a5ca2.5a4.18af3i2f6a3i2j3a3.27a14ni2nj3a2.39aj2i2j4fa.38af3i2f6a.37af3i2f6a.37a13.22" },
				{ 7, 53, 55, 26, 55,
				  ".45b.51b2a.48fcba2.47fcb2a.46f3ib2a.44f3cicba2.41f4c3ib2a.40f3c5ib2a2.29c7f5c6ib3a.28c4k2c13ib3a2.26c2f4ki2kc10i2b2a2.26ci11k2c5i3cba2.26cid7i7kc2i3cb2a.27d11i7kaicb2a2.26cd13ici4c"
				  "ab2a2.16m.10dc3d4c4d3ic2i2baba2.9cb3.4m.9cdac3d2c4ahd2i2c2b3a2f9cbiba2.3m.ml.6cna3cd2c2a2nhd3ic3b2ac10i2ba2.4m.m2l.5cna2nacdca2n2hd3ic3b2ac7i3b2a2.5m.n2ml.4cna2n2ada3n2hd3ic2b3ac2i"
				  "6b3a2.6m2n3m2.3cha2nhd2na2n2hd3icb4ai6cb2a3.7m5n2ml.2dn3hd2hn4hd3ib4a2i2bcb4a2.9ml3m4nmlch4d3h4d3i2b4a2cb5a3.10ml5gl2m2nmld12ib4a2cb3a4.12mg2.7glm2d11ib5a2b2a3.28bd9i2b5a6.14mgm4n3"
				  "m8bd6i3b5a2.19mgl15.abi4c3b3a3icf2.16mgjn2j2a.11a2b7a3c2i3c2f.14mjn3j3a.12a8bcbcbci3cbca3.9mj2n2j3am8n8c4ab7i3b2l2a.8mj7a2nfcal3fcn4h2c5.a12l2a.8j5f2a2f2ca.2fnfcan3f2c4a.7lma3l2a2."
				  "8fjf3a2.b3a.2cfc2an3f2c5a.6l2a3l2a2.8a2f2a3.2a3.2c2b2anf3c5ba.6l3alg2a.11a3.10b2a2f3c6ba8g5a2.25a2c10ban7m3la2.26c11b2ae7l5a2.25c10b3a7m2a3l2a.25c7bcb4anca.3l2a3l2a2.25bc4b6a2fca.3"
				  "l2a3lga2.25b2c2b7abcba2.2l4g3a.27b2c4b3a2.a3.2j2g5a2.27cab2cb2a3.5n3j3a4.29ca8.5n3j3a.28c.3aba3ba2.c.3j7fa.26fc2a.9fc2a.2j5fa2.25c4ba.7c5a.fj2f3a.22a5c2a3.8a6.af2a3.20a2i2j3a2ba.7a"
				  "2i2j3a2.a4.20a2ni2nj3a3.6a2ni2nj3a2.24aj2i2j4fa.7aj2i2j4fa.23af3i2f6a.5af3i2f6a.22af3i2f6a.5af3i2f6a.22a13.5a13.15" },
				{ 7, 50, 56, 23, 56,
				  ".42b.48b2a.45fcba2.44fcb2a.43f3ib2a.41f3cicba2.38f4c3ib2a.37f3c5ib2a2.26c7f5c6ib3a.25c4k2c13ib3a2.23c2f4ki2kc10i2b2a2.23ci11k2c5i3cba2.23cid7i7kc2i3cb2a.24d11i7kaicb2a2.23cd13ici4c"
				  "ab2a2.13m.10dc3d4c4d3ic2i2baba2.9cb3.m.9cdac3d2c4ahd2i2c2b3a2f9cbiba2m.ml.6cna3cd2c2a2nhd3ic3b2ac10i2ba2.m.m2l.5cna2nacdca2n2hd3ic3b2ac7i3b2a2.2m.n2ml.4cna2n2ada3n2hd3ic2b3ac2i6b3a"
				  "2.3m2n3m2.3cha2nhd2na2n2hd3icb4ai6cb2a3.4m5n2ml.2dn3hd2hn4hd3ib4a2i2bcb4a2.6ml3m4nmlch4d3h4d3i2b4a2cb5a3.7ml5gl2m2nmld12ib4a2cb3a4.9mg2.7glm2d11ib5a2b2a3.25bd9i2b5a6.14mgmn3m8bd6i3"
				  "b5a2.19mgl12.abi4c3b3a3icf2.16mgn2j3.9a2b7a3c2i3c2f.14mn4j2a.10a8bcbcbci3cbc.12j2n2j3fam5n8c4ab7i3b2.11j7fancal2fcn4h2c5.a12.11j4f2a2fca.fnfcan3f2c4a.23f6a2b2a.cfc2an3f2c5a.7mnml2a"
				  "2.9af2a3.a3.c2b2anf3c5ba.6lm3l3a.10a3.8b2a2f3c6ba7l4g3a2.21a2c10ban6am3la3.22c11b2ae6ml6a.22c10b3a7l2ml3ga2.21c7bcb4anca.3ag5a2.23bc4b6a2fca.4a6.24b2c2b7abcba2.34b2c4b3a2.a3.2n2j2a"
				  ".28fab2cb2a3.6n4j2a.26c3a8.6jn2j3a.26fc3ba2cba2.6j6a2.20a8ca3ba2.7j4f2a2.19aji2j4fc2a.11af4a2.19ajni2nj2c4ba.11a5.19aj3i2ja5ca2.35af3ia2i2j3a3.35a6ni2nj3a2.39aj2i2j4fa.38af3i2f6a.3"
				  "7af3i2f6a.37a13.26" },
				{ 7, 53, 55, 26, 55,
				  ".45b.51b2a.48fcba2.47fcb2a.46f3ib2a.44f3cicba2.41f4c3ib2a.40f3c5ib2a2.29c7f5c6ib3a.28c4k2c13ib3a2.26c2f4ki2kc10i2b2a2.26ci11k2c5i3cba2.26cid7i7kc2i3cb2a.27d11i7kaicb2a2.26cd13ici4c"
				  "ab2a2.16m.10dc3d4c4d3ic2i2baba2.9cb3.4m.9cdac3d2c4ahd2i2c2b3a2f9cbiba2.3m.ml.6cna3cd2c2a2nhd3ic3b2ac10i2ba2.4m.m2l.5cna2nacdca2n2hd3ic3b2ac7i3b2a2.5m.n2ml.4cna2n2ada3n2hd3ic2b3ac2i"
				  "6b3a2.6m2n3m2.3cha2nhd2na2n2hd3icb4ai6cb2a3.7m5n2ml.2dn3hd2hn4hd3ib4a2i2bcb4a2.9ml3m4nmlch4d3h4d3i2b4a2cb5a3.10ml5gl2m2nmld12ib4a2cb3a4.12mg2.7glm2d11ib5a2b2a3.28bd9i2b5a6.14mgm4n3"
				  "m8bd6i3b5a2.19mgl15.abi4c3b3a3icf2.16mgjn2j2a.11a2b7a3c2i3c2f.14mjn3j3a.12a8bcbcbci3cbca3.9mj2n2j3am8n8c4ab7i3b2l2a.8mj7a2nfcal3fcn4h2c5.a12l2a.8j5f2a2f2ca.2fnfcan3f2c4a.7lma3l2a2."
				  "8fjf3a2.b3a.2cfc2an3f2c5a.6l2a3l2a2.8a2f2a3.2a3.2c2b2anf3c5ba.6l3alg2a.11a3.10b2a2f3c6ba8g5a2.25a2c10ban7m3la2.26c11b2ae7l5a2.25c10b3a7m2a3l2a.25c7bcb4anca.3l2a3l2a2.25bc4b6a2fca.3"
				  "l2a3lga2.25b2c2b7abcba2.2l4g3a.27b2c4b3a2.a3.3ag5a2.27cab2cb2a3.5n2j2a6.29ca8.4n4j2a.33aba3ca2.5jn2j3a.32fc2a.fc2a.5j6a2.30c4bc5a.4j4f2a2.26a5c2a9.3af4a2.25a2i2j3a2ba2i2j3a2.3a5.25"
				  "a2ni2nj3a3ni2nj3a2.32aj2i2j4faj2i2j4fa.31af3i2f4af3i2f6a.30af3i2f4af3i2f6a.30a23.19" },
				{ 7, 55, 55, 28, 55,
				  ".47b.53b2a.50fcba2.49fcb2a.48f3ib2a.46f3cicba2.43f4c3ib2a.42f3c5ib2a2.31c7f5c6ib3a.30c4k2c13ib3a2.28c2f4ki2kc10i2b2a2.28ci11k2c5i3cba2.28cid7i7kc2i3cb2a.29d11i7kaicb2a2.28cd13ici4c"
				  "ab2a2.18m.10dc3d4c4d3ic2i2baba2.9cb3.6m.9cdac3d2c4ahd2i2c2b3a2f9cbiba2.5m.ml.6cna3cd2c2a2nhd3ic3b2ac10i2ba2.6m.m2l.5cna2nacdca2n2hd3ic3b2ac7i3b2a2.7m.n2ml.4cna2n2ada3n2hd3ic2b3ac2i"
				  "6b3a2.8m2n3m2.3cha2nhd2na2n2hd3icb4ai6cb2a3.9m5n2ml.2dn3hd2hn4hd3ib4a2i2bcb4a2.11ml3m4nmlch4d3h4d3i2b4a2cb5a3.12ml5gl2m2nmld12ib4a2cb3a4.14mg2.7glm2d11ib5a2b2a3.30bd9i2b5a6.14m8n3m"
				  "8bd6i3b5a2.19l19.abi4c3b3a3icf2.4a2.11n2j3.15a2b7a3c2i3c2fl5a.8jn3j3a.15a8bcbcbci3cbcml3a.7jn2j3fan3m8n8c4ab7i3b2al2a.7j6fal2fncal5fcn4h2c5.a12l2a2.6j5f2a.2cfca2.3fnfcan3f2c4a.7l2a"
				  "3l2a2.7fjf3a2.2ab2a2.3cfc2an3f2c5a.6l2a3g2a2.7a2fa3.4a3.4c2b2anf3c5ba.6gl3g3a.10a3.13b2a2f3c6ba8g5a2.27a2c10ban7m3la2.28c11b2ae7l5a.28c10b3a7m2nml3a.27c7bcb4anca.3lma3lga.28bc4b6a2"
				  "fca.3l2a3l2a2.27b2c2b7abcba2.2l2a3l2a2.27fb2c4b3a2.a3.3l3alg2a.27c3ab2cb2a3ba.3n2j2alg4a.28c2ba7ba2.2n4j2ag2a2.29aca2.4aca2.3jn2j3a4.30fc2a.4fc2a.3j6a2.31c4ba.2c4ba.2j4f2a2.29a5ca7"
				  "ca2.2af4a2.28a2i2j3a3i2j3a3.3a5.28a2ni2nj3a2i2nj3a2.36aj2i2j4fai2j4fa.35af3i2f6aif6a.34af3i2f6aif6a.34a21.20" },
				{ 8, 55, 56, 27, 56,
				  ".12o.55k.24g.29ok.22g2a.27lok2.19ogkga.28lk3.17o2kl2a.28l2k3.14o3l4a.28ol3k2.12o2l5a.30l4k2.9o2l7a.30l6k.k7l8ga.30ol5k11l6ga.30kl3k2o5k8l3ga2.30gl2ko8k8l2ga.31g2koe2c5o2k8lga.32ace"
				  "2c8k8aga.32ke2c11k7a2.32eb3c4b4c3k4g2a.32keb4c2b6c2k4g3a.31koa4c2a6c3k4g2a.31koa2o2jcoa2o2jc3k4g2a.3f13.15koa2o2jcoa2o2jc3k3g3a.3i10f3a.14kja2ojc2oa2o2jc3gkg4a.2fi7f5a2.15co3jc2jo4"
				  "jc3kg4a2.fd2i3f8a.16kj4c3j4c3g6a2fid3f9a2.16ac14g5a2.fidfdf9a.18gc12g6a2fid2fd2f7a2.19gc9g7a2fi2df3df8.16o4jgc6k3g5a2f2ifdf3d2f7a.13n2mj4.ag3k5g3a3.fif2df4df7a.13n2h.6a2g7a3.2fif3d"
				  "f4d2f6a.13n2h.8a8.3f5dama2f2df6a.13oah.5l3g3l2e3.2f6n2m3afa3f4a.2n9.monh.4lo2l2gl4e3f6n2onm3a2.a6.3a7h.monh.4geal7de2af5mna3mha2.4a3.3n2o2nm2h.moaok2agoe2al6dae2af4m2a3m2a2.10mno2n"
				  "m2h.mo4k2ae2cal5d2aecaf3am2a3m2a2.11mnon2mh.nko3k2gaca2l4d2a2ecafa3m3amh2a.12mno2nm.2nk6ga4l3d2a2e2ca5h2mh4a.13mnonm4ok3g2a2e2l3d2a2e2c2ao5n3ma3.14nonmn2m2ag3a3e3l2da2e2c3ag5m4a2.1"
				  "5mon3m3ha5.e3ld2acec4a5mn3m3a.15m7ha.6ce2da2c5a2.4n2oam3a.15m5h3a.6c2e2ac6a.5mna3m2a.15ah6a.5e.2c2e4c3a2.5m2a3m2a2.16a5.5ge2a.ge2ac2a3.6m2a3mha2.25e4cae3ca5.6m4h3a.26ge2a3e2ca2eca2"
				  ".6ah5a2.21a7eca.aca3ea2.8a2ha3.21al2ok4aca.5ge2a.10a3.21akl2o2k4a.5e4ca.32ak2l2k5g2a.2a5ea2.32ag2l2g7a3lk4a3.32a14l2o2k3a2.44akl2ok4ga.43ag2l2g7a.42ag2l2g7a.42a13.23" },
				{ 8, 55, 55, 27, 55,
				  ".12o.55k.24g.29ok.22g2a.27lok2.19ogkga.28lk3.17o2kl2a.28l2k3.14o3l4a.28ol3k2.12o2l5a.30l4k2.9o2l7a.30l6k.k7l8ga.30ol5k11l6ga.30kl3k2o5k8l3ga2.30gl2ko8k8l2ga.31g2koe2c5o2k8lga.32ace"
				  "2c8k8aga.32ke2c11k7a2.32eb3c4b4c3k4g2a.32keb4c2b6c2k4g3a.31koa4c2a6c3k4g2a.31koa2o2jcoa2o2jc3k4g2a.31koa2o2jcoa2o2jc3k3g3a.31kja2ojc2oa2o2jc3gkg4a.3f13.16co3jc2jo4jc3kg4a2.3i10f3a."
				  "15kj4c3j4c3g6a2.2fi7f5a2.15ac14g5a2.2fd2i3f8a.17gc12g6a2.fid3f9a2.18gc9g7a2.fid2fdf9a.15o4jgc6k3g5a2.fi2df3df7a2.13n2mj4.ag3k5g3a3.f2ifdf3d2f7.14n2h.6a2g7a3.2f2if2df4df7a.13n2h.8a8"
				  ".3f2if3df4d2f6a.13oah.5l3g3l2e3.2f2if3d2f12a.2n9.monh.4lo2l2gl4e3f2if4am3a2fa3f4a.3a7h.monh.4geal7de2af5mn3m3a2.a6.3n2o2nm2h.moaok2agoe2al6dae2af4mna3m2a2.4a3.3mno2nm2h.mo4k2ae2cal"
				  "5d2aecaf3am2a3m2a2.11mnon2mh.nko3k2gaca2l4d2a2ecafa3m2a3mha2.11mno2nm.2nk6ga4l3d2a2e2ca5hm3h3a.13mnonm4ok3g2a2e2l3d2a2e2c2ao4an3mha2.14nonmn2m2ag3a3e3l2da2e2c3ag5m5a.15mon3m3ha5.e3"
				  "ld2acec4a5mnonm3a.15m7ha.6ce2da2c5a2.4mna3m2a.15m5h3a.6c2e2ac6a.5m2a3m2a2.14ah6a.8c2e4c3a2.5m2a3mha2.16a5.9eac2ec2a3.6hm2h4a.32ea8.7ah3a3.28e.3aca3ca2.e.7a4.29ge2a.9ge2a.37e4ca.7e5"
				  "a.32a5e2a3.8a6.29a2lk4a2ca.7a2lk4a2.27a2l2o2k3a3.6a2l2o2k3a2.26akl2ok4ga.7akl2ok4ga.25ag2l2g7a.5ag2l2g7a.24ag2l2g7a.5ag2l2g7a.24a13.5a13.16" },
				{ 8, 55, 56, 27, 56,
				  ".12o.55k.24g.29ok.22g2a.27lok2.19ogkga.28lk3.17o2kl2a.28l2k3.14o3l4a.28ol3k2.12o2l5a.30l4k2.9o2l7a.30l6k.k7l8ga.30ol5k11l6ga.30kl3k2o5k8l3ga2.30gl2ko8k8l2ga.31g2koe2c5o2k8lga.32ace"
				  "2c8k8aga.32ke2c11k7a2.32eb3c4b4c3k4g2a.32keb4c2b6c2k4g3a.31koa4c2a6c3k4g2a.31koa2o2jcoa2o2jc3k4g2a.3f13.15koa2o2jcoa2o2jc3k3g3a.3i10f3a.14kja2ojc2oa2o2jc3gkg4a.2fi7f5a2.15co3jc2jo4"
				  "jc3kg4a2.fd2i3f8a.16kj4c3j4c3g6a2fid3f9a2.16ac14g5a2.fidfdf9a.18gc12g6a2fid2fd2f7a2.19gc9g7a2fi2df3df8.16o4jgc6k3g5a2f2ifdf3d2f7a.13n2mj4.ag3k5g3a3.fif2df4df7a.13n2h.6a2g7a3.2fif3d"
				  "f4d2f6a.13n2h.8a8.3f5d2f5df6a.13oah.5l3g3l2e3.2f6df6a3f4a.2n9.monh.4lo2l2gl4e3f7df6a.a6.3a7h.monh.4geal7de2af6df6a.4a3.3n2o2nm2h.moaok2agoe2al6dae2af5af5a2.10mno2nm2h.mo4k2ae2cal5d"
				  "2aecaf3a7fa2.11mnon2mh.nko3k2gaca2l4d2a2ecafa3n2onm3a.12mno2nm.2nk6ga4l3d2a2e2ca5mn2m4a2.12mnonm4ok3g2a2e2l3d2a2e2c2ao4an3mha2.14nonmn2m2ag3a3e3l2da2e2c3ag5m5a2.14mon3m3ha5.e3ld2ac"
				  "ec4a5mn3m3a.15m7ha.6ce2da2c5a2.4m5h2a2.14m5h3a.6c2e2ac6a.5a8.15ah6a.8c2e4c3a2.8a3.19a5.9gac2ec2a3.44e3a8.44ge3ca2eca2.39a8ea3ca2.39al2ok4ge2a.42akl2o2k2e4ca.40ak2l2k2a5ea2.40ag2l2a"
				  "2lk4a3.40a6l2o2k3a2.44akl2ok4ga.43ag2l2g7a.42ag2l2g7a.42a13.27" },
				{ 8, 55, 55, 27, 55,
				  ".12o.55k.24g.29ok.22g2a.27lok2.19ogkga.28lk3.17o2kl2a.28l2k3.14o3l4a.28ol3k2.12o2l5a.30l4k2.9o2l7a.30l6k.k7l8ga.30ol5k11l6ga.30kl3k2o5k8l3ga2.30gl2ko8k8l2ga.31g2koe2c5o2k8lga.32ace"
				  "2c8k8aga.32ke2c11k7a2.32eb3c4b4c3k4g2a.32keb4c2b6c2k4g3a.3f13.15koa4c2a6c3k4g2a.3i10f3a.14koa2o2jcoa2o2jc3k4g2a.2fi7f5a2.14koa2o2jcoa2o2jc3k3g3a.fd2i3f8a.15kja2ojc2oa2o2jc3gkg4a.fd"
				  "3f9a2.16co3jc2jo4jc3kg4a2fidfdf9a.17kj4c3j4c3g6a2id2fdf8a2.17ac14g5a2fidf3df8.19gc12g6a2ifdf3df8a.19gc9g7a2fifdf3d2f7a.15o4jgc6k3g5a2fif2df4df7a.13n2mj4.ag3k5g3a3fif3df4d2f6a.13n2h"
				  ".6a2g7a3.f6df5df6a.13n2h.8a8.3fif3d2f5a2f5a.13oah.5l3g3l2e3.2f6df6a8.2n9.monh.4lo2l2gl4e3f7am3a2fa.4a3.3a7h.monh.4geal7de2af5mn3m3a2.10n2o2nm2h.moaok2agoe2al6dae2af4mna3m2a2.10mno2"
				  "nm2h.mo4k2ae2cal5d2aecaf3am2a3m2a2.11mnon2mh.nko3k2gaca2l4d2a2ecafa3m2a3mha2.11mno2nm.2nk6ga4l3d2a2e2ca5hm3h3a.13mnonm4ok3g2a2e2l3d2a2e2c2ao4an3mha2.14nonmn2m2ag3a3e3l2da2e2c3ag5m5"
				  "a.15mon3m3ha5.e3ld2acec4a5mnonm3a.15m7ha.6ce2da2c5a2.4mna3m2a.15m5h3a.6c2e2ac6a.5m2a3m2a2.14ah6a.8c2e4c3a2.5m2a3mha2.16a5.9eac2ec2a3.6hm2h4a.32ea8.7ah3a3.32aca3ea2.9a4.33ge2a.ge2a."
				  "45e4ce5a.40a5e2a9.37a2lk4a2ca2lk4a2.35a2l2o2k3a3l2o2k3a2.34akl2ok4gakl2ok4ga.33ag2l2g5ag2l2g7a.32ag2l2g5ag2l2g7a.32a23.20" },
				{ 8, 55, 55, 27, 55,
				  ".12o.55k.24g.29ok.22g2a.27lok2.19ogkga.28lk3.17o2kl2a.28l2k3.14o3l4a.28ol3k2.12o2l5a.30l4k2.9o2l7a.30l6k.k7l8ga.30ol5k11l6ga.30kl3k2o5k8l3ga2.30gl2ko8k8l2ga.31g2koe2c5o2k8lga.32ace"
				  "2c8k8aga.32ke2c11k7a2.32eb3c4b4c3k4g2a.32keb4c2b6c2k4g3a.31koa4c2a6c3k4g2a.31koa2o2jcoa2o2jc3k4g2a.31koa2o2jcoa2o2jc3k3g3a.3f13.15kja2ojc2oa2o2jc3gkg4a.3i10f3a.15co3jc2jo4jc3kg4a2."
				  "2fi7f5a2.15kj4c3j4c3g6a2.fd2i3f8a.16ac14g5a2.fid3f9a2.17gc12g6a2fid2fdf9a.19gc9g7a2f2id2fd2f7a2.15o4jgc6k3g5a2.fifdf3df8.14n2mj4.ag3k5g3a3.fif2df4df7a.13n2h.6a2g7a3.2fif3df4df7a.13"
				  "n2h.8a8.3f5dama2f2df6a.13oah.5l3g3l2e3.2f6n2m3afaf6a.2n9.monok2a.lo2l2gl4e3f6n2onm3a6f2a.3a7h.mo4k2ageal7de2af5mna3mha2.3a4.3n2o2nm2h.mko3k2gae2al6dae2af4m2a3m2a2.6a.3mno2nm2h.mk6g"
				  "aecal5d2aecaf3am2a3m2a2.11mnon2mh.nok3g2a2ca2l4d2a2ecafa3m3amh2a.12mno2nm.2noag3a6l3d2a2e2ca5h2mh4a.13mnonm4oma5.e2l3d2a2e2c2ao5n3ma3.14nonmn2m3h.5e3l2da2e2c3ag5m4a2.15mon3m3ha.5e3"
				  "ld2acec4a5mn3m3a.15m7ha.6ce2da2c5a2.4n2oam3a.15m5h3a.6c2e2ac6a.5mna3m2a.15ah6a.7gc2e4c3a2.5m2a3m2a2.16a5.7e3ac2ec2a3ca.4m2a3mha2.29e2ca7ca2.4m4h3a.30aea2.4aea2.5ah5a2.30ge2a.4ge2a."
				  "6a2ha3.30e4ca.2e4ca.7a3.29a5ea7ea2.37a2lk4a3lk4a3.36a2l2o2k3a2lo2k3a2.36akl2ok4galok4ga.35ag2l2g7ag7a.34ag2l2g7ag7a.34a21.21" },
				{ 9, 54, 56, 28, 56,
				  ".15i.54e.26c.26ie.23ic2a.24mie2i.19i3eca.25m2e3.17i2e2m2a.25im3e2i.13i3m5a.26m5ce.2c3ec3.c3m6a2.26im5ce3c2e2c2e2c2m6a.27em4e2i3c2e2c2e2c2e2m3ca.27c2mei6ci3ce3ce5mca.28aei3b7ice3ce6"
				  "ca.28e2db12e10a.28d2b2i2b5i2b4e8a.27edb2e4b3e5b4e4c3a.26db3e4b2e6b4e4c3a.26b3na4mba6b5e4c2a.25eb3na2n2mbna2n3mb4e4c3a.25b3ma2n2mbna2n2mb6a7.25b4a2nmb2ma2n2mb5cec4a2.25eb3mn2mb3mn2m"
				  "2b5c6a.27b4m2b5m2b6c2a6.27eb18c6a2.28cb15c7a2.15l3.12cb12c8a2.14lo3l3.11acb7e3c6a3.15lo3l2ga.11a2c4e5c4a3.7ama2.6l6ga.13a4c5a5.8n2m3a.5l6ga.ie.9e2i2a8e5.5n2onm3a.4gl3g3aioic.7ei4li"
				  "4e9.4mna3mha.5ag3a3e3ca.3e.ei2l7i2e9a.2m2a3m2a2.5a5.2c2a2.2oiealo3l7ie9.2m2a3m2a2.5a.7a2.2ei2ecao4l7e9a.m3amh2a.5fod.11e2ca2o5l7e6c3ah2mh4a.5o2j.11aca2o6l7e6c3aon3ma2.5j2fof.11a2lo"
				  "5l8e7c2afm4a2.5of.j2.11l4o3l10e6c2amn3m3a.3j2.3of.10l16ge4cec2an2oam3a.3of.3j2.10l14g3e3cec3amna3m2a.2j2.5of.9el11g4ecec6am2a3m2a2fof.5j2d.9l9g6cec6a2m2a3mha2f11.2jof.2o3l7g7c8a.m4"
				  "h3a.j3oj7.3dfjlo3l3alg8c8a2.ah5a2.d11.6l2ol3gag8c8a2.3a2ha3.19l6gag6e3c6a2.6a3.20l5g2ac2ge6c4a3.31glg3a4c9a3.32a3ga3eca11.32a2mona3ma3.5ie2a.32a2mn6m2a2.4e4ca.31am5n3mk2a.2a5ea2.31"
				  "ak5n3k3a3m2n3a3.31a13mnon4m2a.42am3n5mk2a.41ak5n3k3a.41k6n3k4.41a13.16" },
				{ 9, 54, 55, 28, 55,
				  ".15i.54e.26c.26ie.23ic2a.24mie2i.19i3eca.25m2e3.17i2e2m2a.25im3e2i.13i3m5a.26m5ce.2c3ec3.c3m6a2.26im5ce3c2e2c2e2c2m6a.27em4e2i3c2e2c2e2c2e2m3ca.27c2mei6ci3ce3ce5mca.28aei3b7ice3ce6"
				  "ca.28e2db12e10a.28d2b2i2b5i2b4e8a.27edb2e4b3e5b4e4c3a.26db3e4b2e6b4e4c3a.26b3na4mba6b5e4c2a.25eb3na2n2mbna2n3mb4e4c3a.25b3ma2n2mbna2n2mb6a7.25b4a2nmb2ma2n2mb5cec4a2.25eb3mn2mb3mn2m"
				  "2b5c6a.27b4m2b5m2b6c2a6.27eb18c6a2.28cb15c7a2.15l3.12cb12c8a2.14lo3l3.11acb7e3c6a3.15lo3l2ga.11a2c4e5c4a3.17l6ga.13a4c5a5.19l6ga.ie.9e2i2a8e5.6am3a2.5gl3g3aioic.7ei4li4e9.4mn3m3a.5"
				  "ag3a3e3ca.3e.ei2l7i2e9a.2mna3m2a.6a5.2c2a2.2oiealo3l7ie9.2m2a3m2a2.5a.7a2.2ei2ecao4l7e9a.m2a3mha2.4fod.11e2ca2o5l7e6c3ahm3h3a.5o2j.11aca2o6l7e6c3a2n3mha2.4j2fof.11a2lo5l8e7c2afm5a."
				  "5of.j2.11l4o3l10e6c2amnonm3a.3j2.3of.10l16ge4cec2amna3m2a.3of.3j2.10l14g3e3cec3am2a3m2a2.j2.5of.9el11g4ecec6am2a3mha2fof.5j2djof.6l9g6cec6a2hm2h4a.f11.djoj.2o3l7g7c8a.2ah3a3.j3oj7."
				  "4fjlo3l3alg8c8a2.3a4.3d11.6l2ol3gag8c8a2.28l6gag6e3c6a2.29l5g2ac2ge6c4a3.31glg3a4c9a3.33a2ga3e2a11e2a.34a3e3ca.7e5a.31a5e2a3.8a6.28a2m2n3a2ca.7a2m2n3a2.26amnon4m2a2.6amnon4m2a.24am"
				  "3n5mk2a.5am3n5mk2a.23ak5n3k3a.5ak5n3k3a.23k6n3k4.5k6n3k4.23a13.5a13.9" },
				{ 9, 54, 56, 28, 56,
				  ".15i.54e.26c.26ie.23ic2a.24mie2i.19i3eca.25m2e3.17i2e2m2a.25im3e2i.13i3m5a.26m5ce.2c3ec3.c3m6a2.26im5ce3c2e2c2e2c2m6a.27em4e2i3c2e2c2e2c2e2m3ca.27c2mei6ci3ce3ce5mca.28aei3b7ice3ce6"
				  "ca.28e2db12e10a.28d2b2i2b5i2b4e8a.27edb2e4b3e5b4e4c3a.26db3e4b2e6b4e4c3a.26b3na4mba6b5e4c2a.25eb3na2n2mbna2n3mb4e4c3a.25b3ma2n2mbna2n2mb6a7.25b4a2nmb2ma2n2mb5cec4a2.25eb3mn2mb3mn2m"
				  "2b5c6a.27b4m2b5m2b6c2a6.27eb18c6a2.28cb15c7a2.15l3.12cb12c8a2.14lo3l3.11acb7e3c6a3.15lo3l2ga.11a2c4e5c4a3.17l6ga.13a4c5a5.19l6ga.ie.9e2i2a8e5.17gl3g3aioic.7ei4li4e9.17ag3a3e3ca.3e."
				  "ei2l7i2e9a.16a5.2c2a2.2oiealo3l7ie9.4a4.8a.7a2.2ei2ecao4l7e9a.n2onm3a.5fod.11e2ca2o5l7e6c3amn2m4a2.4o2j.11aca2o6l7e6c3a2n3mha2.4j2fof.11a2lo5l8e7c2afm5a2.4of.j2.11l4o3l10e6c2amn3m3"
				  "a.3j2.3of.10l16ge4cec2am5h2a2.2of.3j2.10l14g3e3cec3a9.2j2.5of.9el11g4ecec6a.3a3.3fof.5j2d.9l9g6cec6a2.9f11.2jof.2o3l7g7c8a.10j3oj7.3dfjlo3l3alg8c8a2.10d11.6l2ol3gag8c8a2.28l6gag6e3"
				  "c6a2.29l5g2ac2ge6c4a3.31glg3a4c9a3.33a2ga16.36a4n4mie2a.40a2mn6e4ca.39am5na5ea2.39ak4a2m2n3a3.39a5mnon4m2a.42am3n5mk2a.41ak5n3k3a.41k6n3k4.41a13.20" },
				{ 9, 54, 55, 28, 55,
				  ".15i.54e.26c.26ie.23ic2a.24mie2i.19i3eca.25m2e3.17i2e2m2a.25im3e2i.13i3m5a.26m5ce.2c3ec3.c3m6a2.26im5ce3c2e2c2e2c2m6a.27em4e2i3c2e2c2e2c2e2m3ca.27c2mei6ci3ce3ce5mca.28aei3b7ice3ce6"
				  "ca.28e2db12e10a.28d2b2i2b5i2b4e8a.27edb2e4b3e5b4e4c3a.26db3e4b2e6b4e4c3a.26b3na4mba6b5e4c2a.25eb3na2n2mbna2n3mb4e4c3a.25b3ma2n2mbna2n2mb6a7.25b4a2nmb2ma2n2mb5cec4a2.25eb3mn2mb3mn2m"
				  "2b5c6a.27b4m2b5m2b6c2a6.27eb18c6a2.28cb15c7a2.15l3.12cb12c8a2.14lo3l3.11acb7e3c6a3.15lo3l2ga.11a2c4e5c4a3.17l6ga.13a4c5a5.19l6ga.ie.9e2i2a8e5.6am3a2.5gl3g3aioic.7ei4li4e9.4mn3m3a.5"
				  "ag3a3e3ca.3e.ei2l7i2e9a.2mna3m2a.6a5.2c2a2.2oiealo3l7ie9.2m2a3m2a2.5a.7a2.2ei2ecao4l7e9a.m2a3mha2.4fod.11e2ca2o5l7e6c3ahm3h3a.5o2j.11aca2o6l7e6c3a2n3mha2.4j2fof.11a2lo5l8e7c2afm5a."
				  "5of.j2.11l4o3l10e6c2amnonm3a.3j2.3of.10l16ge4cec2amna3m2a.3of.3j2.10l14g3e3cec3am2a3m2a2.j2.5of.9el11g4ecec6am2a3mha2fof.5j2djof.6l9g6cec6a2hm2h4a.f11.djoj.2o3l7g7c8a.2ah3a3.j3oj7."
				  "4fjlo3l3alg8c8a2.3a4.3d11.6l2ol3gag8c8a2.28l6gag6e3c6a2.29l5g2ac2ge6c4a3.31glg3a4c9a3.33a2ga3.3a10.37a3.3e4ce5a.39a5e2a9.36a2m2n3a2ca2m2n3a2.34amnon4m2amnon4m2a.32am3n5mam3n5mk2a.3"
				  "1ak5n3kak5n3k3a.31k6n3k7n3k4.31a23.13" },
				{ 9, 54, 55, 28, 55,
				  ".15i.54e.26c.26ie.23ic2a.24mie2i.19i3eca.25m2e3.17i2e2m2a.25im3e2i.13i3m5a.26m5ce.2c3ec3.c3m6a2.26im5ce3c2e2c2e2c2m6a.27em4e2i3c2e2c2e2c2e2m3ca.27c2mei6ci3ce3ce5mca.28aei3b7ice3ce6"
				  "ca.28e2db12e10a.28d2b2i2b5i2b4e8a.27edb2e4b3e5b4e4c3a.26db3e4b2e6b4e4c3a.26b3na4mba6b5e4c2a.25eb3na2n2mbna2n3mb4e4c3a.25b3ma2n2mbna2n2mb6a7.25b4a2nmb2ma2n2mb5cec4a2.25eb3mn2mb3mn2m"
				  "2b5c6a.27b4m2b5m2b6c2a6.27eb18c6a2.28cb15c7a2.15l3.12cb12c8a2.14lo3l3.11acb7e3c6a3.15lo3l2ga.11a2c4e5c4a3.7ama2.6l6ga.13a4c5a5.8n2m3a.5l6ga.ie.9e2i2a8e5.5n2onm3a.4gl3g3aioic.7ei4li"
				  "4e9.4mna3mha.5ag3a3e3ca.3e.ei2l7i2e9a.2m2a3m2a2.5a5.2c2a2.2oiealo3l7ie9.2m2a3m2a2.5a.7a2.2ei2ecao4l7e9a.m3amh2a.5fod.11e2ca2o5l7e6c3ah2mh4a.5o2j.11aca2o6l7e6c3aon3ma2.5j2fof.11a2lo"
				  "5l8e7c2afm4a2.5of.j2.11l4o3l10e6c2amn3m3a.3j2.3of.10l16ge4cec2an2oam3a.3of.3j3.9l14g3e3cec3amna3m2a.2j2.5ofjof.6el11g4ecec6am2a3m2a2fof.5j2d2jof.5l9g6cec6a2m2a3mha2f11.2djof.o3l7g7"
				  "c8a.m4h3a.j3oj7.4dflo3l3alg8c8a2.ah5a2.d11.6l2ol3gag8c8a2.3a2ha3.19l6gag6e3c6a2.6a3.20l5g2ac2ge6c4a3.31glg3a4c9a3.33a2ga3.2ia11.36a3.2e4ca.2e4ca.38a5ea7ea2.36a2m2n3a3m2n3a3.35amnon"
				  "4m2aon4m2a.34am3n5mk2an4mk2a.33ak5n3k3akn3k3a.33k6n3k5n3k4.33a21.14" },
				{ 10, 12, 14, 6, 7,
				  ".7e2.10e2a.9e2f.9e2df.8e2b2f.7e2a.9e2a.9e2a.4e3d2aea.3defed3a2.2d8ba.3d5b2a.4abdb3a2.5a6.4" },
				{ 10, 19, 16, 9, 8,
				  ".14e4a.10e8a.6e3f3e6a.6e12a.6e6b6a.6b8.2e2a.6b4.6e2a.6e2a.7e2a.6e2a.2e3d2aea.6e2a.defed3a2.e3d2aea.d7a.defed3a2.d5b2a.d7a.2abdb3a2.d5b2a.3a6.2abdb3a2.12a6.12" },
				{ 10, 22, 25, 11, 12,
				  ".13fe2.19fe3.18fe2df.17fe2bdf.16fe2bd2.16fe2ad2f.15fe2ad3e.14fe2ab3de.13fe2ab5.13fe2a.18fe2a.18fe2a.9d7a.fe2a.7e6d5ae2a.6de2f2e3d5aea.5d2e2f2e3d5ba2.5d3e4d7ba2.5d14ba.6d12bdba.6d9b"
				  "db4a.7dbd3bdb6a2.7ab2d3bdb4a2.9a2bd4b2a3.12a9.15a4.12" },
				{ 10, 23, 11, 11, 11,
				  ".11f.20f5.16f2e5f2.13efe3de3fe.12e3d5e3.11e2d9e2.9e2d5cd5e2.7e3d3c5d3e3.5e3d2c9d2e3.3e3d2c11d2e3.a23" },
				{ 10, 23, 7, 11, 7,
				  ".11f.19f7.14efe2d3e2fe.11e2d9e2.8e3d3c5d3e3.5e2d3c9d3e2.2a23" },
				{ 10, 11, 11, 5, 5,
				  ".5d.10e.9ded.8dfd.6d2efed2.2de2f5e2d.2d2efed2.6dfd.8ded.9e.10d.5" },
				{ 10, 7, 7, 3, 3,
				  ".3d.6e.5dfd.2def3ed.2dfd.5e.6d.3" },
			};
		}

		int getNumFrames(int who)
		{
			return (who >= 0 && who < NUM_PEOPLE) ? (FIRST[who + 1] - FIRST[who]) : 0;
		}

		void paint(int who, int frame, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			const Picture& picture = PICTURES[FIRST[who] + frame];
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
					const uint32 color = COLORS[who][(what >= 'a') ? (what - 'a') : (what - 'A' + 26)];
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
