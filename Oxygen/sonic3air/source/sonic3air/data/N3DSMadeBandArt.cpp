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
				{ 0x002400, 0x242424, 0x48486c, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x006cfc, 0x00d8fc, 0x2424d8, 0x48486c, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x48486c, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x006c00, 0x00d800, 0x48486c, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xb4fc00, 0xd80000, 0xd84800, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x48486c, 0x6c6c90, 0x900000, 0xb4006c, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xfc48b4, 0xfc6c00, 0xfc9000, 0xfcb4d8, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x006cfc, 0x00d8fc, 0x2424d8, 0x48486c, 0x6c6c90, 0xb44800, 0xb4b4d8, 0xd84800, 0xd89048, 0xfc9000, 0xfcd890, 0xfcfc00, 0xfcfcd8, 0xfcfcfc },
				{ 0x002400, 0x006c00, 0x00d800, 0x48486c, 0x6c6c90, 0xb4006c, 0xb4b4d8, 0xb4fc00, 0xd89048, 0xfc48b4, 0xfc9000, 0xfcb4d8, 0xfcd890, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x242424, 0x48486c, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x006cfc, 0x242424, 0x482490, 0x48486c, 0x6c6c90, 0x9048d8, 0xb4006c, 0xb44800, 0xb4b4d8, 0xd890fc, 0xfc48b4, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x482490, 0x48486c, 0x6c6c90, 0x9048d8, 0xb44800, 0xb4b4d8, 0xd84800, 0xd890fc, 0xfc48b4, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0xb44800, 0xd84800, 0xfc9000, 0xfcfc00, 0xfcfcfc },
			};
			const int FIRST[NUM_PEOPLE + 1] = { 0, 5, 8, 11, 14, 17, 20, 23, 26, 29, 32, 39 };

			struct Picture
			{
				uint8 mKind, mWidth, mHeight;
				int16 mOriginX, mOriginY;
				const char* mPixels;			// A letter for each color, a dot for nothing; and how often, if it's more than once
			};
			const Picture PICTURES[] =
			{
				{ 0, 37, 64, 19, 64,
				  ".11c3g7c9.18c19hj2h2.12a20jmjh2a.12c3g2m4g3.7hjh3a.12c3gk3m2g4c3b3h4ea.12c3lmlk2ag4c3b3ehe3a.12c2klh2k2fg4c3b3.e3aha.11c2k2h2k2fg4c3b3hj3h2e.11c2k5f2g3c4b2.h6e.11c3fk2f2ag3c4b2.2h3"
				  "e2a.11c3af3a2g3c4b2.je5a.11c3ga3m2g3c4b2hmja4.11k3l2m3l4k7hjh3a.12k3l2m3l4k7h4ea.12f20e3a.13c7a13.a2.12a12mga.23a10m3am3g3.18amamga2gam3akm2g3.18am3ga2gm4akm2g3.17jagm2ga2gm3gakm2g"
				  "3.16jma2g2a4g3a2km2g3.15kl2k2a3l2a5k2m2g3a.14kmlk2ak11m2g3a.14k5fa8k3m2g3a.14k4fa10k2m2g3a.14af4a10kim2g3.15da4mam2am2amai2m2g3.15g2.dg2m3g3d3i2m2g3.15md.dg8dadi2m2g3.14dgc.d12iam2"
				  "g.16md.5ak2ma9.17md.2lk2a13lk2.13g2.klmlk3j6h3klmlk3.11md.kl2k3faj6h2kl2k3fa.9dmc.k4hf2am4j3hk4f3a.8m2gahjmhmjham6j3haf3a2.8gm2g2jhjhejhem6j3he2a3.9gmg3ah3ehealm5j2ahe3a2.9g3d2ae3a"
				  "ea2lm4j3h2e3a2.9ad3a3.ah3j3m3j2h3e3a3.8dga2.4f3k2l2m4k3f5a2.8md.6af2k2l2m5k2f4a3.7lkd.6ah4j5g3h2e3a4.5lmlk.7h4j5hg3he3a2mga.4k3f.7h3mlj4h2g3e3a2mg2.5f2.8ae2l2e7g3ea3g3a.15ae11g3a2e"
				  "2d2a.13a18e3da.14a18e3a.12cmgcbg3a2e5a4e5.13cmgcbg2d.a9e7.12cmgcbd3.6dmgdc.e5.12l5d.8dmgdc.4e2.12cmgcb.9dmgdc.18cmgcb.8l7.17cmgcb.9gmg2c.17c3gcb.9gmg2c.15gm2gc3.10gmg2c.14cg4c3b.9g"
				  "mg2c.14c8b.7c5gc.15bc3b3.6g2m2gc4.17b3.7c2g4c4b.26a11.10" },
				{ 0, 41, 64, 23, 64,
				  ".15c3g7c9.22c19hj2h2.16a20jmjh2a.16c3g2m4g3.7hjh3a.16c3gk3m2g4c3b3h4ea.16c3lmlk2ag4c3b3ehe3a.16c2klh2k2fg4c3b3.e3aha.15c2k2h2k2fg4c3b3hj3h2e.15c2k5f2g3c4b2.h6e.15c3fk2f2ag3c4b2.2h3"
				  "e2a.15c3af3a2g3c4b2.je5a.15c3ga3m2g3c4b2hmja4.15k3l2m3l4k7hjh3a.16k3l2m3l4k7h4ea.16f20e3a.17c7a13.a2.16a12mga.27a10m3am3g3.22amamga2gam3akm2g3.22am3ga2gm4akm2g3.21jagm2ga2gm3gakm2g"
				  "3.20jma2g2a4g3a2km2g3.20hjha4l2a5k2m2g3a.19h3ek12m2g3a.19ae2a10k3m2g3a.18a15k2m2g3a.18a15kim2g3.22am2am2amkamai2m2g3.22dg2m3kl2k2di2m2g3.22dg5lmlk2ai2m2g3.22d6k5aiam2g.26dgmgk4fa5."
				  "25gm2gdcaf4a5lk2.15m2gadgmgdck2j2a4h3klmlk3.12gm2g2hd2lk3faj6h2kl2k3fa.10dgmg3ahmhahf2am4j3hk4f3a.6lkgm2g3d2ahjhejham6j3haf3a2.6lmlfdcad3ae2h2ejhem6j3he2a3.7k3f.4a5e2h2ealm5j2ahe3a"
				  "2.8f2.11a2ea2lm4j3h2e3a2.21ah3j3m3j2h3e3a3.20f3k2l2m4k3f5a2.20af2k2l2m5k2f4a3.20ah4j5g3h2e3a4.20h4j5hg3he3a2mga.19h3mlj4h2g3e3a2mg2.19ae2l2e7g3ea3g3a.19ae11g3a2e2d2a.17a18e3da.18a1"
				  "8e3a.22dma2e5a4e5.23dmga9e7.22dmgdc2bd3.4e5.22dmgdcl2d.9e2.22dmgdc2b.33l7b.34gmg2c2b.34gmg2c2b.33g2mg2c2.33cg2mg2c2b.32c5gc2b.30g2m2gc4b.30c2g4c4b.30a11.18" },
				{ 0, 36, 64, 18, 64,
				  ".10c3g7c9.17c19hj2h2.11a20jmjh2a.11c3g2m4g3.7hjh3a.2l2k2a.4c3gk3m2g4c3b3h4ea.klmlk2.4c3lmlk2ag4c3b3ehe3a.k6a.3c2klh2k2fg4c3b3.e3ahak5fa.3c2k2h2k2fg4c3b3hj3h2e.fkf2a2.3c2k5f2g3c4b2."
				  "h6e.2a4.4c3fk2f2ag3c4b2.2h3e2a.2dmc.5c3af3a2g3c4b2.je5a.3mc.5c3ga3m2g3c4b2hmja4.4md.4k3l2m3l4k7hjh3a.5md.4k3l2m3l4k7h4ea.5md.4f20e3a.6md.4c7a13.a2.7gd.2a12mga.17g2.3a10m3am3g3.11g2"
				  ".4amamga2gam3akm2g3.11m2ga.2am3ga2gm4akm2g3.10gm2g2.jagm2ga2gm3gakm2g3.10gmg3ama2g2a4g3a2km2g3.10g3d2ajha4l2a5k2m2g3a.9ad3ah3ek12m2g3a.11a2.ae2a10k3m2g3a.11mjmha13k2m2g3a.11mj2hea1"
				  "2kim2g3.12mh3eam2am2am2amai2m2g3.11klae2a13i2m2g3.12kf2a.a12i2m2g3.16jha11iam2g.17jmjham3g3d3a4.18h4ag6dada4lk2.15khe2ad9h2klmlk3.13ka3k2faj6h2kl2k3fa.12k4hf2am4j3hk4f3a.13afmjham6"
				  "j3haf3a2.15hj2hem6j3he2a3.17h2ealm5j2ahe3a2.17aea2lm4j3h2e3a2.16ah3j3m3j2h3e3a3.15f3k2l2m4k3f5a2.15af2k2l2m5k2f4a3.15ah4j5g3h2e3a4.15h4j5hg3he3a2mga.14h3mlj4h2g3e3a2mg2.14ae2l2e7g3"
				  "ea3g3a.14ae11g3a2e2d2a.12a18e3da.13a18e3a.17dma2e5a4e5.18dmga9e7.17dmgdc.3dmgdc.e5.17dmgdc.3dmgdc.4e2.17dmgdc.3dmgdc.22l7.l7.22gmg2c.3gmg2c.23gmg2c.3gmg2c.23gmg2c.3gmg2c.23gmg2c.3g"
				  "mg2c.21c5gc.c5gc.19g2m2gc4gm2gc4.18c2g4c4bg3c4b.17a19.10" },
				{ 0, 47, 64, 29, 64,
				  ".21c3g7c9.28c19hj2h2.22a20jmjh2a.22c3g2m4g3.7hjh3a.22c3gk3m2g4c3b3h4ea.22c3lmlk2ag4c3b3ehe3a.22c2klh2k2fg4c3b3.e3aha.21c2k2h2k2fg4c3b3hj3h2e.21c2k5f2g3c4b2.h6e.21c3fk2f2ag3c4b2.2h3"
				  "e2a.21c3af3a2g3c4b2.je5a.21c3ga3m2g3c4b2hmja4.21k3l2m3l4k7hjh3a.22k3l2m3l4k7h4ea.22f20e3a.23c7a13.a2.22a12mga.33a10m3am3g3.28amamga2gam3akm2g3.28am3ga2gm4akm2g3.27jagm2ga2gm3gakm2g"
				  "3.26jma2g2a4g3a2km2g3.26hjha4l2a5k2m2g3a.25h3ek12m2g3a.25ae2a10k3m2g3a.24a15k2m2g3a.24a15kim2g3.28am2am2am2amai2m2g3.28a12i2m2g3.28a12i2m2g3.28a12iam2g.30dg2m3g3d3a4.12k3.5m2ga.l.5"
				  "dg8dada4lk2.8lmlk2.3gm2g2jlk.2kld12h2klmlk3.6kl2k2am2gmg3ahj2hkl2k3faj6h2kl2k3fa.5k5ad2g3d2ahmjhmjhkhf2am4j3hk4f3a.5fk2f2a.2ad3ae2h3j2hmjham6j3haf3a2.6af3a2.4a2.a2e3h2ej2hem6j3he2a"
				  "3.9a2.12a3eah2ealm5j2ahe3a2.28aea2lm4j3h2e3a2.27ah3j3m3j2h3e3a3.26f3k2l2m4k3f5a2.26af2k2l2m5k2f4a3.26ah4j5g3h2e3a4.26h4j5hg3he3a2mga.25h3mlj4h2g3e3a2mg2.25ae2l2e7g3ea3g3a.25ae11g3a"
				  "2e2d2a.23a18e3da.24a18e3a.28dma2e5a4e5.29dmga9e7.28dmgdc.3dmgdc.e5.28dmgdc.3dmgdc.4e2.28dmgdc.3dmgdc.33l7.l7.33gmg2c.3gmg2c.34gmg2c.3gmg2c.34gmg2c.3gmg2c.34gmg2c.3gmg2c.32c5gc.c5gc"
				  ".30g2m2gc4gm2gc4.29c2g4c4bg3c4b.28a19.10" },
				{ 0, 34, 66, 16, 66,
				  ".8c3g7c9.15c19hj2h2.9a20jmjh2a.9c3g2m4g3.7hjh3a.9c3gk3m2g4c3b3h4ea.9c3lmlk2ag4c3b3ehe3a.9c2klh2k2fg4c3b3.e3aha.8c2k2h2k2fg4c3b3hj3h2e.8c2k5f2g3c4b2.h6e.8c3fk2f2ag3c4b2.2h3e2a.8c3af"
				  "3a2g3c4b2.je5a.8c3ga3m2g3c4b2hmja4.8k3l2m3l4k7hjh3a.9k3l2m3l4k7h4ea.9f20e3a.10c7a13.a2.9a12k2a.20a9k4am3g3.15a13km2g3.15am3ga2gm4akm2g3.14jagm2ga2gm3gakm2g3.13jma2g2a4g3a2km2g3.13h"
				  "jha4l2a5k2m2g3a.12h3ek12m2g3a.12ae2a10k3m2g3a.11a15k2m2g3a.11a15kim2g3.15am2am2am2amai2m2g3.15dg2m3g3d3i2m2g3.15dg8dadi2m2g3.15d12iam2g.20ak2ma9.18lk2a13lk2.13klmlk3j6h3klmlk3.11kl"
				  "2k3faj6h2kl2k3fa.10k4hf2am4j3hk4f3a.11afmjham6j3haf3a2.13hj2hem6j3he2a3.15h2ealm5j2ahe3a2.12lm2jha2lm4j3h2e3a2.12lhj2haj3m3j2h3e3a3.11fh3eakl2m4k3f5a2.11djhea2kl2m5k2f4a3.11jmh5j5g"
				  "3h2e3a4.10h3eah2j5hg3he3a2mga.8m2ga2h2mlj4h2g3e3a2mg2.7gm2g2ae2l2e7g3ea3g3a.6gmg3a2e11g3a2e2d2a.6g3d2a17e3da.7ad3a18e3a.9ma2.3dma2e5a4e5.10md.4dmga9e7.9mc.4dmgdc.3dmgdc.e5.8dgc.4dm"
				  "gdc.3dmgdc.4e2.8g2.5dmgdc.3dmgdc.14gd.4l7.l7.13md.5gmg2c.3gmg2c.14md.5gmg2c.3gmg2c.13dmc.5gmg2c.3gmg2c.13k2c.5gmg2c.3gmg2c.12lmk2a.2c5gc.c5gc.11kl2k2fg2m2gc4gm2gc4.11k5fag4c4bg3c4b"
				  ".10k4f2a18.11f4a.30a3.29" },
				{ 1, 47, 42, 27, 42,
				  ".29d.45d2.45dbd.43dcbd.43db2d.42db3d2.37b4d6.5oc6.24bc4b6ac2o2b5d.23bc7b13d2.23a4o2a5b5ab4d2.23a2i2a4ioia2b5ab2d2.24aio2ia2io3iab3d2abd2.8n.16aoaoia2iao3ab4dad2.9nm.6j.j.j.4aoaoia2"
				  "iao3ab4d2ao3.7nm2.5o.o.o.4ao3ia2io4ab3d2a2b3c7n3m.4o.o.o.4aio2ia2io3iadbd3a2b7d2.no3nm.2o.o.o.4a2i2a4i3a2d5ab4d4.3no6n4m5n2m3a8d5a2b2d4.5n5m5n7onm3a4hd7ad5.7nm3h.2m.7hmnm4a3hb2d4a3"
				  ".d2.9nh2.4mho2iah.m5k2ah2b3d3a3o2.11n.7io2i2.2ak5a5da6b3oc.17ioi3aocba4.2a10d3b2c2.15i3f2ac2ba.cb.3i4f3a2d7c2.13af3ab3dacob2.ibioi3fea2.4n2m.16a2.2d2a2b3daocbaoi2fe2a2.3nom2.20a.2d"
				  "bdabc2bdo2iae2a2.3mam2.24a3ib2daoi2fe2a3.2m3h.26f2ada2i2f2e3a2.2h3.27h2mno2nm2h4a2o2.30h2mno2nm2h4a2f2.30af2i4f3e2a3.2n2m.27af2i4f3e2a3.2nom2.25oie8ae2a2.3mam2.24o3ae3i3e3a3.3m3h.2"
				  "4i4ae2i3e2a3.4h3.22l3j2afa4ea5.28jlo2ljoj2.3a5ja.28j2l2j2ojga.3lo2ljoj.27j6og2a.2jl4jojg.27ag5a2.3a6oa2.29a4.26" },
				{ 1, 47, 42, 27, 42,
				  ".29d.45d2.45dbd.43dcbd.43db2d.42db3d2.37b4d6.5oc6.24bc4b6ac2o2b5d.23bc7b13d2.23a4o2a5b5ab4d2.23a2i2a4ioia2b5ab2d2.24aio2ia2io3iab3d2abd2.8n.16aoaoia2iao3ab4dad2.9nm.6j.j.j.4aoaoia2"
				  "iao3ab4d2ao3.7nm2.5o.o.o.4ao3ia2io4ab3d2a2b3c7n3m.4o.o.o.4aio2ia2io3iadbd3a2b7d2.no3nm.2o.o.o.4a2i2a4i3a2d5ab4d4.3no6n4m5n2m3a8d5a2b2d4.5n5m5n7onm3a4hd7ad5.7nm3h.2m.7hmnm4a3hb2d4a3"
				  ".d2.9nh2.4mho2iah.m5k2ah2b3d3a3o2.11n.7io2i2.2ak5a5da6b3oc.17ioi3aocba4.2a10d3b2c2.15i3f2ac2ba.cb.3i4f3a2d7c2.13af3ab3dacob2.ibioi3fea2.23a2.2d2a2b3daocbaoi2fe2a2.27a.2dbdabc2bdo2i"
				  "ae2a2.4nm.25a3ib2daoi2fe2a3.2nam2.26f2ada2i2f2e3a2.2m3h.26h2mno2nm2h4a2o2.h.28h2mno2nm2h4a2f2.n.28af2i4f3e2a3.2nam2.26af2i4f3e2a3.2mnmh.27e8ae2a2.4h2.28ae3i3e3a3.35ae2i3e2a3.36a4ea"
				  "5.35j4a6.36lo2ljojojga.35jl4jojg3a.35a6oa4.41a4.19" },
				{ 1, 47, 41, 27, 41,
				  ".29d.45d2.45dbd.43dcbd.43db2d.42db3d2.37b4d6.5oc6.3n.20bc4b6ac2o2b5d.4n.18bc7b13d2.5n.m.15a4o2a5b5ab4d2.6n3m.4j.8a2i2a4ioia2b5ab2d2.7no2nm.3o.j.6aio2ia2io3iab3d2abd2.8no3nm.2o.o.j."
				  "4aoaoia2iao3ab4dad2.9n3o2nm.o.o.o.4aoaoia2iao3ab4d2ao3.7nm2n3onm.o.o.4ao3ia2io4ab3d2a2b3c7nh5m2nonmo.4aio2ia2io3iadbd3a2b7d2.n.8hmno2nm.a2i2a4i3a2d5ab4d4.10m.o2iamn4m3a8d5a2b2d4.12"
				  "mio2i2ha2nonm3a4hd7ad5.15ioi3a.m2nm4a3hb2d4a3.d2.17i3f2aocbm3k2ah2b3d3a3o2.19af3abc2bak3a5da6b3oc.19a2.b3da2cb.2a10d3b2c2.21d2a2cob2.2i4f3a2d7c2.20a.2b3daibioi3fea2.31dbdaiocbaoi2f"
				  "e2a2.31a3bc2bdo2iae2a2.33aib2daoi2fe2a3.32f2ada2i2f2e3a2.2nom2.26h2mno2nm2h4a2o2n2m2.26h2mno2nm2h4a2f2nom2.26af2i4f3e2a3.2hmh2.26af2i4f3e2a3.33e8ae2a2.34ae3i3e3a3.35ae2i3e2a3.36a4e"
				  "a5.36j3a6ja.34lo2ljojlo2ljoj.32jl4jojgl3jojg.31a6oa6oa2.12" },
				{ 2, 34, 43, 14, 43,
				  ".7h.11h.21h2.9h2.21ih.9h2.21ih2.7hih.20hijh.7jih2.19hi2h2.5hi2h2.19hi3h.2i.2hi2h2j7.12hi12h2j10.9h2ij4i6aha9j2.8ij7i7a10j.7a4k2a5i5a10.7a2f2a4fkfa2i5a7.9afk2fa2fk3fai3h2akj2i3e2.7a"
				  "kakfa2fak3ai4hakj2i2e2.8akakfa2fak3ai4h2aji3e.9ak3fa2fk4ai3h2a2ji2e2.9afk2fa2fk3fahih3a2ji2e.10a2f2a4f3a2h5aji2e2.6fa2k2f3a8h5a2ji2e.7a3k3f3a4bh7aji2e.10f2kf4a3bi2h4a3ji2e.10f5c2ab"
				  "2i3h3a3j2ie.11ac5a5ha6kji2e.13a4.2a10kjie.21f4c3a2ji2.7kf.9i9fcba2.8k3f2.6i2kj6i3b2a2.3j3ifkf2c.5ik3j2g2j3kjia3.3jkjif3c2.4ijk2g2akfigij2iha3ji6c2.5ij2kikf2kfkji3haba2kji4h2.6ij2ia"
				  "kfikij2iaha2ea2jihih3.6ij3a.kfji4hai3ea2i2h2.9ij2ia.kjkjih2a2i3ea2h3.10ij2iaji4ha2fai2e2a2.13ej2ijki2h2a2kfae4aj2i2.10ek2fai2ha3f3ae4ajkji2.9fk2f2iha2b2f2ae4ai2jij3i2.6fkf3a8e5a.i3"
				  "jkji3.4gf3c2ae2a3e6a.2h2i6kf.3gac3ae11akg.4i4k3f2.g3a2e11agkgd.3hih2fkf2c.2ad3ae9a3ka2.7f3c2.4a11.15c2.2" },
				{ 2, 34, 43, 14, 43,
				  ".7h.11h.21h2.9h2.21ih.9h2.21ih2.7hih.20hijh.7jih2.19hi2h2.5hi2h2.19hi3h.2i.2hi2h2j7.12hi12h2j10.9h2ij4i6aha9j2.8ij7i7a10j.7a4k2a5i5a10.7a2f2a4fkfa2i5a7.9afk2fa2fk3fai3h2akj2i3e2.7a"
				  "kakfa2fak3ai4hakj2i2e2.8akakfa2fak3ai4h2aji3e.9ak3fa2fk4ai3h2a2ji2e2.9afk2fa2fk3fahih3a2ji2e.10a2f2a4f3a2h5aji2e2.6fa2k2f3a8h5a2ji2e.7a3k3f3a4bh7aji2e.10f2kf4a3bi2h4a3ji2e.10f5c2ab"
				  "2i3h3a3j2ie.11ac5a5ha6kji2e.13a4.2a10kjie.21f4c3a2ji2.18i9fcba2.19i2kj6i3b2a2.17ik3j2g2j3kjia3.16ijk2g2akfigij2iha3.14ij2kikf2kfkji3haba2.2j3ik3f.4ij2iakfikij2iaha2ea2kijkjik3fc.2i"
				  "j3a.kfji4hai3ea2ji5f4c.2ij2ia.kjkjih2a2i3ea2i6cfc2.3ij2iaji4ha2fai2e2a2kij3i2.6ej2ijki2h2a2kfae4aj2ijkjik3f.3ek2fai2ha3f3ae4ai7k3fc.2fk2f2iha2b2f2ae4a.hihi4f4c.2fkf3a8e5a.4hih2cfc2"
				  ".3f3c2ae2a3e6a.16ac3ae11a.19a2e11a.22ae9a.25a7.19" },
				{ 2, 34, 43, 14, 43,
				  ".7h.11h.21h2.9h2.21ih.9h2.21ih2.7hih.20hijh.7jih2.19hi2h2.5hi2h2.19hi3h.2i.2hi2h2j8.11hi12h2j11.8h2ij4i6aha10j2.7ij7i7a11j.6a4k2a5i5a11.6a2f2a4fkfa2i5a8.8afk2fa2fk3fai3h2akj3i3e2.6"
				  "akakfa2fak3ai4hakj2i3e2.7akakfa2fak3ai4h2aj2i2e2.8ak3fa2fk4ai3h2a2ji3e2.8afk2fa2fk3fahih3a2ji2e2.9a2f2a4f3a2h5aji3e.6fa2k2f3a8h5a2ji2e2.6a3k3f3a4bh7aj2i2e.9f2kf4a3bi2h4a3ji2e.10f5c"
				  "2ab2i3h3a3j2ie.11ac5a5ha6kji2e.13a4.2a10kjie.21f4c3a2ji2.18i9fcba2.19i2kj6i3b2a2.17ik3j2g2j3kjia3.8kf.6ijk2g2akfigij2iha3.2j3ik3f2.3ij2kikf2kfkji3haba2jijkjifkf2c.3ij2iakfikij2iaha"
				  "2ea2ki5f3c2.2ij3a.kfji4hai3ea2ji5hc2.4ij2ia.kjkjih2a2i3ea2i2hih3.6ij2iaji4ha2fai2e2a2ji2.10ej2ijki2h2a2kfae4ajkj4i2.6ek2fai2ha3f3ae4aijijkji2kf.4fk2f2iha2b2f2ae4a.i7k3f2.2fkf3a8e5a"
				  ".h3i4fkf2c.2f3c2ae2a3e6a.5hih2f3c2.2ac3ae11akg.9c2.6a2e11agkgd.18ae9a3ka2.20a7.19" },
				{ 3, 39, 37, 21, 37,
				  ".20j.34j9.29jl4j6a.25jl7j7.23a4o2a5j5a.21af4a2f5aj5a.20af4a2f5aj3f2a.20a13j4fa.20aoaoha2hao3aj4f2a.19ao3ha2ho4aj3f2a2.19aho2ha2ho3hafjf3a2.19a2h2a4h3a2f5aj.10ma.3ha2n2m3a8f5a2j2a.7"
				  "m3a.2a3nonm3a5f7alj2a.2ma.3n2ma.4m2nm4a4j2f4a3j3a.m3a.2n2ma2.3m5k2a3j3f3a3j2fl2jn2ma.2onma2.3ak5a5fa6j2ajlojn2ma2monmga.5a4.2a10j2aj4onma2mn2mgo2ha.7o11j2aj3monmgamnmoho2h2olj.l2j."
				  "ojo7a2l2j2fmn2mgam3lhoh3aljaoljaoljao3ed2a2oljamnmolam3jh3e2ajfaj4l2jfo2had2a2l2jfm3ljam4ae3af3af3aj2faoh2ed2a3jfam3jfam3g2a3.2a2.2a2eafa2h2e2d3a2fa2m4ga.m2ga2.9g2mno2nm2g4a4.m3g2a"
				  ".mg2a2.9g2mno2nm2g4a2.4m2ga2.g3a.10ae2h4e3d2a3.4mg2a2.g3a.10ae2h4e3d2a3.4g3a.3ga2.9ohd8ad2a2.5g3a.14o3ad3h3d3a3.6ga2.14h4ad2h3d2a3.21i3c2aea4da5.20cio2icoc2.3a5ca.20c2i2c2ocba.3io2"
				  "icoc.19c6ob2a.2ci4cocb.19ab5a2.3a6oa2.21a4.24" },
				{ 3, 39, 37, 21, 37,
				  ".20j.34j9.29jl4j6a.25jl7j7.23a4o2a5j5a.21af4a2f5aj5a.20af4a2f5aj3f2a.20a13j4fa.20aoaoha2hao3aj4f2a.19ao3ha2ho4aj3f2a2.19aho2ha2ho3hafjf3a2.19a2h2a4h3a2f5aj.10ma.3ha2n2m3a8f5a2j2a.7"
				  "m3a.2a3nonm3a5f7alj2a.2ma.3n2ma.4m2nm4a4j2f4a3j3a.m3a.2n2ma2.3m5k2a3j3f3a3j2fl2jn2ma.2onma2.3ak5a5fa6j2ajlojn2ma2monmga.5a4.2a10j2aj4onma2mn2mgo2ha.7o11j2aj3monmgamnmoho2h2olj.l2j."
				  "ojo7a2l2j2fmn2mgam3lhoh3aljaoljaoljao3ed2a2oljamnmolam3jh3e2ajfaj4l2jfo2had2a2l2jfm3ljam4ae3af3af3aj2faoh2ed2a3jfam3jfam3g2a3.2a2.2a2eafa2h2e2d3a2fa2m4ga.m2ga2.9g2mno2nm2g4a4.m3g2a"
				  ".mg2a2.9g2mno2nm2g4a2.4m2ga2.g3a.10ae2h4e3d2a3.4mg2a2.g3a.10ae2h4e3d2a3.4g3a.3ga2.11d8ad2a2.5g3a.17ad3h3d3a3.6ga2.18ad2h3d2a3.28a4da5.27c4a6.28io2icococba.27ci4cocb3a.27a6oa4.33a4."
				  "17" },
				{ 3, 33, 36, 18, 36,
				  ".17j.28j9.23jl4j6a.19jl7j7.17a4o2a5j5a.15af4a2f5aj5a.14af4a2f5aj3f2a.14a13j4fa.14aoaoha2hao3aj4f2a.13ao3ha2ho4aj3f2a2.13aho2ha2ho3hafjf3a2.13a2h2a4h3a2f5aj.9ha2n2m3a8f5a2j2a.7a3non"
				  "m3a5f7alj2a.9m2nm4a4j2f4a3j3a.5ma.2mam3k2a3j3f3a3j2fl2j2.2m3am3ak3a5fa6j2ajloj2a.n2man2ma4.2a10j2aj5f.n2ma2nma2.3o11j2aj4fa.onma2nma2.4o2jo6a2l2j2f2a2monmganmga.2jh2oljao2ed2a2oj2a"
				  "3.mn2mgano2haolj2l2jfohad2a2j3f.3mnmolaho2h2l2jfj2fah2ed2a3jfa.3m3ljahoh3ajfa2fa2he2d3a2fa2.3m3jfah3e2afa2no2nm2g4a4.4m4ga2e3a.g2mno2nm2g4a2.6m3g2amga2.2ae2h4e3d2a3.2nom2.m2ga2mga2"
				  ".2ae2h4e3d2a3o2n2m2.mg2a2g2a2.3d8ad2a2e3nom2.g3ag3a.4ad3h3d3a3.3gmg2.g3ag3a.5ad2h3d2a3.10ga2.ga2.5a4da5.22c3a6ca.20io2icocio2icoc.18ci4cocbi3cocb.17a6oa6oa2.7" },
				{ 4, 38, 41, 20, 41,
				  ".28e.36e2.35eje.25momj2kh.2ej2e.20m3j2m3j2ekhej3e.19jmomj7eokhje3.19j6eje3mkokhj2e.20eje3m7kokhj3.22a4o2a5okhj2a.20a2g2a4goga2okhj2ao.18ago2ga2go3gakohe2ajom4.13aoaoga2gao3ajokjeaj"
				  "4e.14aoaoga2gao3aj4e2aje2.15ao3ga2go4aj2ejea2e2.16ago2ga2go3gaje4a2e.17a2g2a4g3a2e5ae.13go2g2nl3a8e5a2.14o3g2anl3a5e7a.15g5al4a4j2e4a3o.14g4cal2i2a3j3e3a3j2m.13cgc3ani2a5ea6e4m2.7l"
				  "3aha4inol.2a10.11l7h5ilol.2g4c3a2.11no4l2ah5.ln2g3og3cba2.9lo6l2anh3a.io2g2o2g2cb2a2.3n2l.2o7l2anh4a.o2g2o3gab2a2.3nol3o8l2h5a2g4o2g2cb2a3.2lal3o3a2o3lfah4ac2gc2g3c2b3a2.2l3fo3akha"
				  "o2lfah3d2adhko2kh2d4a2.2f3.o3koh2o2lfah3d2adhko2kh2d4a2o2.4o3h3do2lfnh4dah3k2h5da3c2.4o3h3do2lfnh3d2ah3k2h5d2a2.2n2l.o3ahdao2f2ahdhd2ah3k2h5d3.3nol3o3a2o3f2adhd2a2h3k2h5d3.3lal3o6g"
				  "2f2d5ah4k2h5d4.2l3f.o5g2f2ad5ao17f3.2fo2g4f2ad4a2h2.3a5ha.11fg4f2ahnd3aohda.3ko2khoh.10f2l3f2h2nd2a2od2a.2hk4hohd.11f3ad5a2d2a2.3a6oa2.16a8.21" },
				{ 4, 38, 41, 20, 41,
				  ".28e.36e2.35eje.25momj2kh.2ej2e.20m3j2m3j2ekhej3e.19jmomj7eokhje3.19j6eje3mkokhj2e.20eje3m7kokhj3.22a4o2a5okhj2a.20a2g2a4goga2okhj2ao.18ago2ga2go3gakohe2ajom4.13aoaoga2gao3ajokjeaj"
				  "4e.14aoaoga2gao3aj4e2aje2.15ao3ga2go4aj2ejea2e2.16ago2ga2go3gaje4a2e.17a2g2a4g3a2e5ae.13go2g2nl3a8e5a2.14o3g2anl3a5e7a.15g5al4a4j2e4a3o.14g4cal2i2a3j3e3a3j2m.13cgc3ani2a5ea6e4m2.7l"
				  "3aha4inol.2a10.11l7h5ilol.2g4c3a2.11no4l2ah5.ln2g3og3cba2.9lo6l2anh3a.io2g2o2g2cb2a2.8o7l2anh4a.o2g2o3gab2a2.7lo8l2h5a2g4o2g2cb2a3.3nl.lo3a2o3lfah4ac2gc2g3c2b3a2.2nal2o3akhao2lfah3"
				  "d2adhko2kh2d4a2.2l3fo3koh2o2lfah3d2adhko2kh2d4a2o2.f.2o3h3do2lfnh4dah3k2h5da3c2.n.2o3h3do2lfnh3d2ah3k2h5d2a2.2nal2o3ahdao2f2ahdhd2ah3k2h5d3.3lnlflo3a2o3f2adhd2a2h3k2h5d3.4f2.lo6g2f"
				  "2d5ah4k2h5d4.7o5g2f2ad5ao17.5fo2g4f2ad4a2h4a6.13fg4f2ahnd3ako2khohohda.13f2l3f2h2nd2a2k4hohd3a.15f3ad5a8oa4.21a4.7a4.14" },
				{ 4, 38, 41, 20, 41,
				  ".28e.36e2.35eje.25momj2kh.2ej2e.20m3j2m3j2ekhej3e.19jmomj7eokhje3.19j6eje3mkokhj2e.20eje3m7kokhj3.22a4o2a5okhj2a.20a2g2a4goga2okhj2ao.18ago2ga2go3gakohe2ajom4.13aoaoga2gao3ajokjeaj"
				  "4e.14aoaoga2gao3aj4e2aje2.15ao3ga2go4aj2ejea2e2.16ago2ga2go3gaje4a2e.17a2g2a4g3a2e5ae.14ga2n2l3a8e5a2.15a3nonl3a5e7a.18l2nl4a4j2e4a3o.17l5i2a3j3e3a3j2m.16ai5a5ea6e4m2.7l3ah5a4.2a10"
				  ".11lgo2g2lh5.6g4c3a2.11no3g2a2h5.4g3og3cba2.9log5ao3n4l2o2g2o2g2cb2a2.8o2g4cail5n3o2g2o3gab2a2.7lo2cgc3al2h5a2g4o2g2cb2a3.6lo3a4olfah4ac2gc2g3c2b3a2.6o3akhao2lfah3d2adhko2kh2d4a2.2"
				  "nol2o3koh2o2lfah3d2adhko2kh2d4a2o2n2l2o3h3do2lfnh4dah3k2h5da3c2nol2o3h3do2lfnh3d2ah3k2h5d2a2.2flf2o3ahdao2f2ahdhd2ah3k2h5d3.7lo3a2o3f2adhd2a2h3k2h5d3.7lo6g2f2d5ah4k2h5d4.7o5g2f2ad5"
				  "ao17.5fo2g4f2ad4a2.h3a6ha.11fg4f2ahnd3ako2khohko2khoh.10f2l3f2h2nd2a2k4hohdk3hohd.11f3ad5a8oa6oa2.16a4.25" },
				{ 5, 42, 39, 26, 39,
				  ".22m2k3.36m2omk3.34k2m2k4i.34k5i2l2.32lni5l4a.j.26ln7l8j.24a4o2a5l5al.23a2h2a4hoha2l5al.22aho2ha2ho3hal3j2al2.21aoaoha2hao3al4janl2.20aoaoha2hao3al4j2anl2.19ao3ha2ho4al3j2a2n2lj.18"
				  "aho2ha2ho3hajlj3a2ok2.19a2h2a4h3a2j5aom2k2a.13ha2n2l3a8j5a2km2k3.13a3nonl3a4ij7a.kmomk2a.14l2nl4a3il2j4a3.km2k2ia.10fmhohl4j2ai2l3j3a3.2k6a.7fmoh3fej5a5ja6.3k6a.3fhmoh2o2h.4a4.2a10"
				  ".3k5iafhmo3haho2hf.10h4f3a2.3k4i2ah2fho2h2.h2fl.5bocb2ocbh3fea2.2ik2i3a.3hoh3a.fol2.3onlcb2clbdh2fe2a2.2im2ka.4h3f2a.l3ja.ln2lad2onlaohae2a2.2amok2.4af3a.2jlja.2l3jahln2ljh2fe2a3.2"
				  "kak2.6a2.4a3.3j2a2fhl2jahf2e3a2.2k3g.19a.i2kaja2k2i4a2.2g3.22i2kmo2mk2i4a2o2.25k10i2a3f2.25k10i3a2.2m2k.21k11i3a.3mok2.19ok11i4.3kak2.19k12i4.3k3g.16m21.g3.15kmo2mkok2.3a5ka.23k2m2"
				  "k2okia.3mo2mkok.22k6oi2a.2km4koki.22ai5a2.3a6oa2.24a4.22" },
				{ 5, 42, 39, 26, 39,
				  ".22m2k3.36m2omk3.34k2m2k4i.34k5i2l2.32lni5l4a.j.26ln7l8j.24a4o2a5l5al.23a2h2a4hoha2l5al.22aho2ha2ho3hal3j2al2.21aoaoha2hao3al4janl2.20aoaoha2hao3al4j2anl2.19ao3ha2ho4al3j2a2n2lj.18"
				  "aho2ha2ho3hajlj3a2onl.19a2h2a4h3a2j5ao2k2.15ha2n2l3a8j5a2nm2k2a.13a3nonl3a4ij7a.km2k3.15l2nl4a3il2j4a3.kmomk2a.10fmhohl4j2ai2l3j3a3.2km2k2ia.7fmoh3fej5a5ja6.3k6a.3fhmoh2o2h.4a4.2a1"
				  "0.3k6afhmo3haho2hf.10h4f3a2.3k5iah2fho2h2.h2fl.5bocb2ocbh3fea2.2k4i2a.3hoh3a.fol2.3onlcb2clbdh2fe2a2.ik2i3a.3h3f2a.l3ja.ln2lad2onlaohae2a2.2i4a.4af3a.2jlja.2l3jahln2ljh2fe2a3.aimka"
				  ".6a2.4a3.3j2a2fhl2jahf2e3a2.2mak2.19a.i2kaja2k2i4a2.2k3g.21i2kmo2mk2i4a2o2.g.23k10i2a3f2.m.23k10i3a2.2mak2.20k11i3a.3kmkg.20k11i4.4g2.20k12i4.25m19.26k4a6.31mo2mkokokia.30km4koki3a"
				  ".30a6oa4.36a4.15" },
				{ 5, 42, 38, 26, 38,
				  ".22m2k3.36m2omk3.34k2m2k4i.34k5i2l2.32lni5l4a.j.26ln7l8j.24a4o2a5l5al.23a2h2a4hoha2l5al.22aho2ha2ho3hal3j2al2.21aoaoha2hao3al4janl2.20aoaoha2hao3al4j2anl2.19ao3ha2ho4al3j2a2n2lj.18"
				  "aho2ha2ho3hajlj3a2ok2.19a2h2a4h3a2j5aom2k2a.13ha2n2l3a8j5a2km2k3.13a3nonl3a4ij7a.kmomk2af4o2hafo2hf3lnl4a3il2j4a3.km2k2iah2mho2h3o2hfh2l4j2ai2l3j3a3.2k6ae3hoh7fe2j5a5ja6.3k6a.3h3f2"
				  "af3l2.2a4.2a10.3k5ia.3af3a.2n2lja.8h4f3a2.3k4i2a.5a2.3jlj2a.nonlcb2ocbh3fea2.2ik2i3a.11a3.2lnl2ab2clbdh2fe2a2.2i4a.17l3jad2onlaohae2a2.2ai2a2.18a4hln2ljh2fe2a3.3a.23f2hl2jahf2e3a2."
				  "27i2kaja2k2i4a2.2mok2.21i2kmo2mk2i4a2o2m2k2.21k10i2a3f2mok2.21k10i3a2.2gkg2.20k11i3a.27k11i4.26k12i4.25m19.27k3a6ka.29mo2mkokmo2mkok.27km4kokim3koki.26a6oa6oa2.8" },
				{ 6, 39, 42, 24, 42,
				  ".16j3.34jlolj3.32jl3j2fa.31j7a.8j3.20j3n2jfa.6jlolj3.18fj3f3a.c.4jl3j2fa.18af3a2ch3c3j7a.19a4b5h2cj3n2jfa.19ob4h3c4fj3f3a.19ch2o3h3c4af3a2.19a4o2a5c4a4.19a2g2a4goga2c3b2a.20ago2ga2"
				  "go3gac4ba.20aoaoga2gao3ac4b2a.19aoaoga2gao3ac3b2a2o.18ao3ga2go4abcb3a2ch2.16ago2ga2go3gab5ac4h.14o2m3a4g3a2b4a2b5h.12mo3m3a7b5ab3.16a2om4a3ic2b4a3.18g2m4i2ai2c3b3a3co.16godi5a5ba6c"
				  "3o.14gng.2a4.2a10b2c2.13o2ga.9g4e3a2b4h.11go2ge.8g3og3eda2.b3h.10og2e.8g2oco2g2ed2a2.3n2k.6o2gae.hc.3ohcg2ohcaogad2a2.3nok2.4go2g2.hoc2.ch2cach2cbg2ed2a3.2kak2.4gog3ac3bac3bagc2bag"
				  "e2d3a2.2k3i.2g5e2abcba.2b2a2caba2c2b4a2.2i3.g2o2ae3a.2a3.3ao7g5ba2o2.5o2g2da2.10o7g6a2e2.6g2da.11o8g7a.2n2k.5d.12o8g7.3nok2.16o9g8.2kak2.16o9g8.2k3i.13hc21i3.12cho2hcoc2.3a5ca.20c2"
				  "h2c2ocba.3ho2hcoc.19c6ob2a.2ch4cocb.19ab5a2.3a6oa2.21a4.21" },
				{ 6, 39, 42, 24, 42,
				  ".16j3.34jlolj3.32jl3j2fa.31j7a.8j3.20j3n2jfa.6jlolj3.18fj3f3a.c.4jl3j2fa.18af3a2ch3c3j7a.19a4b5h2cj3n2jfa.19ob4h3c4fj3f3a.19ch2o3h3c4af3a2.19a4o2a5c4a4.19a2g2a4goga2c3b2a.20ago2ga2"
				  "go3gac4ba.20aoaoga2gao3ac4b2a.19aoaoga2gao3ac3b2a2o.18ao3ga2go4abcb3a2ch2.16ago2ga2go3gab5ac4h.14o2m3a4g3a2b4a2b5h.12mo3m3a7b5ab3.16a2om4a3ic2b4a3.18g2m4i2ai2c3b3a3co.16godi5a5ba6c"
				  "3o.14gng.2a4.2a10b2c2.13o2ga.9g4e3a2b4h.11go2ge.8g3og3eda2.b3h.10og2e.8g2oco2g2ed2a2.12o2gae.hc.3ohcg2ohcaogad2a2.11go2g2.hoc2.ch2cach2cbg2ed2a3.3nk.5gog3ac3bac3bagc2bage2d3a2.2nak"
				  "2.2g5e2abcba.2b2a2caba2c2b4a2.2k3ig2o2ae3a.2a3.3ao7g5ba2o2.i.3o2g2da2.10o7g6a2e2.n.4g2da.11o8g7a.2nak2.4d.12o8g7.3knki.16o9g8.3i2.17o9g8.20c21.22c4a6.28ho2hcococba.27ch4cocb3a.27a6"
				  "oa4.33a4.14" },
				{ 6, 38, 41, 23, 41,
				  ".15j3.33jlolj3.31jl3j2fa.30j7a.8j3.19j3n2jfa.6jlolj3.17fj3f3a.c.4jl3j2fa.17af3a2ch3c3j7a.18a4b5h2cj3n2jfa.18ob4h3c4fj3f3a.18ch2o3h3c4af3a2.18a4o2a5c4a4.18a2g2a4goga2c3b2a.19ago2ga2"
				  "go3gac4ba.19aoaoga2gao3ac4b2a.18aoaoga2gao3ac3b2a2o.17ao3ga2go4abcb3a2ch2.15ago2ga2go3gab5ac4h.13o2m3a4g3a2b4a2b5h.11mo3m3a7b5ab3.15a2om4a3ic2b4a3.15odogm4i2ai2c3b3a3co.10og2o2gdai"
				  "5a5ba6c3o.8go2g4e.2a4.2a10b2c2.5g4og2eah2ca.7g4e3a2b4h.5o2g4eahocb.2hc.2g3og3eda2.b3h.4g2ae3a.c3bahohcagoco2g2ed2a2.9da4.2ab2a.c4agohcaogad2a2.9da.6a2.3cb2ach2cbg2ed2a3.21a3egc2bag"
				  "e2d3a2.23b2caba2c2b4a2.2nok2.17o7g5ba2o2n2k2.17o7g6a2e2nok2.16o8g7a.2iki2.16o8g7.22o9g8.21o9g8.19c21.22c3a6ca.25ho2hcocho2hcoc.23ch4cocbh3cocb.22a6oa6oa2.7" },
				{ 7, 42, 42, 23, 42,
				  ".25b.40b2.40bhb.12g2.24b2hb.9g2h2.25bh2b.6mg2h3.25b2h2b2.3m2ch4b.21c4b6g3ch5b.21cg4c6ach6b.5l.14cg7c8h4b2.5l.13a4m2a5c5ach2cb.6l.lk.9ac4a2c5ac5ac2b.7l.l2k.8ac4a2c5ac3b2acb2.7l.m2lk"
				  ".7a13c4bagm3g6l2m3l2.6amamga2gam3ac4b2ac4h4.l5m2lk.4am3ga2gm4ac3b2a2h6b.2lk3l4mlk.2agm2ga2gm3gabcb3a2h5b.3lk5fk2l2mlkag2a4g3a2b5ac2h2b.5lf2.6gfkl2k3a8b5a2c2b2.15a3lmlk3a4eb7ab4.7lf"
				  "lm3l8k4a3ec2b4a3m2b.8lfk14i2ae2c3b3a3h4g2.6lf.9ai5a5ba6h9g.3lfm2ga.7a4.2a10b3.10lgm2g2l8.4m11.13lgmg3agmgck3.5m9a2.4l2k.6g3d2acgc2a.gmc2.g2cm5dc2a2.3lmk2.5ad3a.c3ba.g2cbagmgcam2gac"
				  "2a2.3kak2.7a2.3a3.2bcb2acg2cbmg2dc2a3.2k3f.18a3d2c2bag2d2c3a2.2f3.22e2aba2jh2e4a2m2.25e2hjm2jh2e4a2d2.25ad2g4d3c2a3.2l2k.22ad2g4d3c2a3.2lmk2.20mgc8ac2a2.3kak2.19m3ac3g3c3a3.3k3f.19"
				  "g4ac2g3c2a3.4f3.17m3g2ada4ca5.23gm4gmg2.3a5ga.23g2m2g2mgda.3m4gmg.22g6md2a.2gm4gmgd.22ad5a2.3a6ma2.24a4.25" },
				{ 7, 45, 42, 26, 42,
				  ".28b.43b2.43bhb.12g2.27b2hb.9g2h2.28bh2b.6mg2h3.28b2h2b2.3m2ch4b.24c4b6g3ch5b.24cg4c6ach6b.8l.14cg7c8h4b2.8l.13a4m2a5c5ach2cb.9l.lk.9ac4a2c5ac5ac2b.10l.l2k.8ac4a2c5ac3b2acb2.10l.m2"
				  "lk.7a13c4bagm3g6.3l2m3l2.6amamga2gam3ac4b2ac4h4.4l5m2lk.4am3ga2gm4ac3b2a2h6b.5lk3l4mlk.2agm2ga2gm3gabcb3a2h5b.6lk5fk2l2mlkag2a4g3a2b5ac2h2b.8lf2.6gfkl2k3a8b5a2c2b2.18a3lmlk3a4eb7ab"
				  "4.7lfl4m3l8k4a3ec2b4a3m2b.8lfk17i2ae2c3b3a3h4g2.6lf.12ai5a5ba6h9g.3lfm2ga.10a4.2a10b3.10lgm2g2m3l8.4m11.13lgmg3akgmgck5.5m9a2.13g3d2a.cgc2a.2gmc2.2g2cm5dc2a2.12ad3a.2c3ba.2g2cba.gm"
				  "gcam2gac2a2.4lk.8a2.4a3.3bcb2a2cg2cbmg2dc2a3.2lak2.20a3.d2c2bag2d2c3a2.2k3f.24e2aba2jh2e4a2m2.f.26e2hjm2jh2e4a2d2.l.26ad2g4d3c2a3.2lak2.24ad2g4d3c2a3.2klkf.25c8ac2a2.4f2.26ac3g3c3a"
				  "3.33ac2g3c2a3.34a4ca5.33g4a6.34m4gmgmgda.33gm4gmgd3a.33a6ma4.39a4.18" },
				{ 7, 46, 41, 27, 41,
				  ".29b.44b2.44bhb.12g2.28b2hb.9g2h2.29bh2b.6mg2h3.29b2h2b2.3m2ch4b.25c4b6g3ch5b.25cg4c6ach6b.9l.14cg7c8h4b2.9l.13a4m2a5c5ach2cb.10l.lk.9ac4a2c5ac5ac2b.11l.l2k.8ac4a2c5ac3b2acb2.11l.m"
				  "2lk.7a13c4bagm3g6.4l2m3l2.6amamga2gam3ac4b2ac4h4.5l5m2lk.4am3ga2gm4ac3b2a2h6b.6lk3l4mlk.2agm2ga2gm3gabcb3a2h5b.7lk5fk2l2mlkag2a4g3a2b5ac2h2b.9lf2.6gfkl2k3a8b5a2c2b2.19a3lmlk3a4eb7a"
				  "b4.7l7m3l8k4a3ec2b4a3m2b.8k20i2ae2c3b3a3h4g2.21ai5a5ba6h9g.3m2ga.13a4.2a10b3.10m2g2l3m3l8.4m11.13mg3ak2gmgck7.5m9a2.12g2d2a.2cgc2a.3gmc2.3g2cm5dc2a2.11d3a.3c3ba.3g2cba.2gmgcam2gac2"
				  "a2.12a2.5a3.4bcb2a.acg2cbmg2dc2a3.26a3.2d2c2bag2d2c3a2.2lmk2.25e2aba2jh2e4a2m2l2k2.25e2hjm2jh2e4a2d2lmk2.25ad2g4d3c2a3.2fkf2.25ad2g4d3c2a3.32c8ac2a2.33ac3g3c3a3.34ac2g3c2a3.35a4ca5"
				  ".35g3a6ga.33m4gmgm4gmg.31gm4gmgdm3gmgd.30a6ma6ma2.11" },
				{ 8, 47, 43, 27, 43,
				  ".19f.13f.32f2.11f2.32jf.11f2.32jf2.9fjf.31fj2f.9fjf2.30fljf2.7fj2f2.30flj2f.3j.3fjlf2.30fl2j10l2f2.30f3jo4j6af2.31jo7j7.31a4o2a5j5a.29ab4a2b5aj5a.28ab4a2b5aj3f2a.28a13j4fa.28aoaoja"
				  "2jao3aj4f2a.27ao3ja2jo4aj3f2a2.27ajo2ja2jo3jafjf3a2.27a2j2a4j3a2f5a.24ja2n2m3a8f5a2.10k.13a3nonm3a4hf7a.9k2.14o4jm4a3hj2f4a3.7k2gd.12n2mj4hmi2ah2j3f3a3.6k2g2d.13n2i.ai5a5fa6.6og4d."
				  "13n2i.3a4.2a10.4o2g4d.14oai.10j4e3a2.2k2g2d5.3n9.moni.9j3oj3eca2kd8.5a7i.mo3ja.3l.2j2olo2j2ec2a2n7.6n2o2nm2i.mjo2j2.2oklaj2oklaojac2a2k3o3k6.mno2nm2i.mjoj3alk2lhjlk2lhj2ec2a3g8d2.3"
				  "mnon2mi.nj3f2a.l2haejl2haje2c3a2g5d3.5mno2nm.2naf3a.2aha2hlaha2l2h4a2dg3d3.7mnonm4oma2.6h2lko2kl2h4a2d5.10nonmn2m3i.7ae2j4e3c2a3.d3.11mon3m3ia.7ae2j4e3c2a3.16m7ia.6ojc8ac2a2.17m5i3"
				  "a.5o3ac3j3c3a3.17ai6a.6j4ac2j3c2a3.20a5.4o3j2afa4ca5.28jo4joj2.3a5ja.28j2o2j2ojfa.3o4joj.27j6of2a.2jo4jojf.27af5a2.3a6oa2.29a4.26" },
				{ 8, 48, 43, 27, 43,
				  ".19f.13f.33f2.11f2.33jf.11f2.33jf2.9fjf.32fj2f.9fjf2.31fljf2.7fj2f2.31flj2f.3j.3fjlf2.31fl2j10l2f2.31f3jo4j6af2.32jo7j7.32a4o2a5j5a.30ab4a2b5aj5a.29ab4a2b5aj3f2a.29a13j4fa.29aoaoja"
				  "2jao3aj4f2a.28ao3ja2jo4aj3f2a2.28ajo2ja2jo3jafjf3a2.28a2j2a4j3a2f5a.25ja2n2m3a8f5a2.25a3nonm3a4hf7a.26o4jm4a3hj2f4a3.10k2.12n2mj4hmi2ah2j3f3a3.9k2d.13n2i.ai5a5fa6.8k2g2.14n2i.3a4.2"
				  "a10.5o2kg2d2.14oai.10j4e3a2.3kog3d3.4n9.moni.9j3oj3eca2k2d7.6a7i.mo3ja.3l.2j2olo2j2ec2a2n7.7n2o2nm2i.mjo2j2.2oklaj2oklaojac2a2.14mno2nm2i.mjoj3alk2lhjlk2lhj2ec2a3k2o3k7.2mnon2mi.nj"
				  "3f2a.l2haejl2haje2c3a2g8d2.4mno2nm.2naf3a.2aha2hlaha2l2h4a2dg3d4.7mnonm4oma2.6h2lko2kl2h4a2d6.10nonmn2m3i.7ae2j4e3c2a3.d3.12mon3m3ia.7ae2j4e3c2a3.17m7ia.8c8ac2a2.18m5i3a.8ac3j3c3a3"
				  ".18ai6a.10ac2j3c2a3.21a5.11a4ca5.36j4a6.37o4jojojfa.36jo4jojf3a.36a6oa4.42a4.20" },
				{ 8, 48, 42, 27, 42,
				  ".19f.13f.33f2.11f2.33jf.11f2.33jf2.9fjf.32fj2f.9fjf2.31fljf2.7fj2f2.31flj2f.3j.3fjlf2.31fl2j10l2f2.31f3jo4j6af2.32jo7j7.32a4o2a5j5a.30ab4a2b5aj5a.29ab4a2b5aj3f2a.29a13j4fa.29aoaoja"
				  "2jao3aj4f2a.28ao3ja2jo4aj3f2a2.28ajo2ja2jo3jafjf3a2.28a2j2a4j3a2f5a.25ja2n2m3a8f5a2.25a3nonm3a4hf7a.10k2.14o4jm4a3hj2f4a3.8k2g.13n2mj4hmi2ah2j3f3a3.7k2g2d.13n2i.ai5a5fa6.6okg3d.14n"
				  "2i.3a4.2a10.4o2g4d.15o3ja.8j4e3a2.2k2g2d5.4n9.mjo2j2.3l.3j3oj3eca2kd8.6a7i.mjoj3a.oklaj2olo2j2ec2a2n7.7n2o2nm2i.mj3f2alk2lhj2oklaojac2a2k3o3k7.mno2nm2i.maf3a.2l2hajlk2lhj2ec2a3g9d2"
				  ".3mnon2mi.nona2.3aha2ejl2haje2c3a2g6d3.5mno2nm.2noai.7h2laha2l2h4a2dg3d3.8mnonm4omi.7h2lko2kl2h4a2d6.10nonmn2m3i.7ae2j4e3c2a3.d3.12mon3m3ia.7ae2j4e3c2a3.17m7ia.8c8ac2a2.18m5i3a.8ac"
				  "3j3c3a3.18ai6a.10ac2j3c2a3.21a5.11a4ca5.37j3a6ja.35o4jojo4joj.33jo4jojfo3jojf.32a6oa6oa2.13" },
				{ 9, 45, 43, 25, 43,
				  ".17b.18b.25b2.16b2.24beb.15b3.24beb2.14beb.24be2b2.12be2b2.22bejeb2.e3b2e2b2.b2e2b2.22beje7b2e2b2e4jb2.22bejei6b2e2b2e4jb2.24a4i2a5e8a.24ae4a2e5ae8a.22eae4a2e5ae8ba.21ea13e7b2a.21a"
				  "2mamga2gam3ae7b2a.20a3m3ga2gm4ae7b3a.20a2gm2ga2gm3gae5beb2a2.17ga3g5a3g3a2e2bebeb3a2.17a4m3g4a5e2beb6a.19gm5g4da4eb8a2.10m2ga.4g11d2a2b9a2.10gm2g2.5g9d2a2be2b6a2.11gmg3a.4a9da2e4b4"
				  "a3.12g3d2a.mie.a2d5a3b7a5.12ad3a.ei2ea.2a16e4a.13a2.2e3ba.2ie2g6d3a2e7a.3l2k.6a.4b2a2.ime2l15e4a.2lmk2.4dmc.4a.3e3bak2ek11e2b2a.2kak2.4m2g.8bebam3ieagadc2a2e4b2a.2k3f.3g2dmd.8a3gei"
				  "2ebg2dc2a2e4b2a2.f3.4md.g2.8edg3e2bagdec2a2e4b3am.6g2.3md.7afk2laba2kmiea4e2b3a2d.6md.3g2.7afk2lm2lkei2eba3ebeb2a2.l2k.2g2.5md.6ad6ed2e2ba4b5a.2lmk2dmd.5g2c.6d3g2miea2ba4b6a.2kak2d"
				  "11g2d.3d3gei2ebadc2a2b5a2.2k3fg3mg7.dgmd.am2gae2bac3a3b4a2.3f3.c11.3cgmgm2g2aba2c3a2b4a2.24cgmg3ag3c2a3b3a2.24l2g3d2ac3a4b2a3.23klm2ad3a12.25k2l2k2a2ha.a.lm2lkmk.25k6mh2a.2kl4kmkh."
				  "25ah5a2.3a6ma2.27a4.25" },
				{ 9, 45, 43, 25, 43,
				  ".17b.18b.25b2.16b2.24beb.15b3.24beb2.14beb.24be2b2.12be2b2.22bejeb2.e3b2e2b2.b2e2b2.22beje7b2e2b2e4jb2.22bejei6b2e2b2e4jb2.24a4i2a5e8a.24ae4a2e5ae8a.22eae4a2e5ae8ba.21ea13e7b2a.21a"
				  "2mamga2gam3ae7b2a.20a3m3ga2gm4ae7b3a.20a2gm2ga2gm3gae5beb2a2.17ga3g5a3g3a2e2bebeb3a2.17a4m3g4a5e2beb6a.19gm5g4da4eb8a2.10m2ga.4g11d2a2b9a2.10gm2g2.5g9d2a2be2b6a2.11gmg3a.4a9da2e4b4"
				  "a3.12g3d2a.mie.a2d5a3b7a5.12ad3a.ei2ea.2a16e4a.13a2.2e3ba.2ie2g6d3a2e7a.12a.4b2a2.ime2l15e4a.10dmc.4a.3e3bak2ek11e2b2a.3lk.5m2g.8bebam3ieagadc2a2e4b2a.2lak2.3g2dmd.8a3gei2ebg2dc2a2"
				  "e4b2a2.k3f.3md.g2.8edg3e2bagdec2a2e4b3am.f.4g2.3md.7afk2laba2kmiea4e2b3a2d.l.4md.3g2.7afk2lm2lkei2eba3ebeb2a2.lak2.g2.5md.6ad6ed2e2ba4b5a.2klkfdmd.5g2c.6d3g2miea2ba4b6a.3f2.d11g2d."
				  "3d3gei2ebadc2a2b5a2.6g3mg7.dgmd.am2gae2bac3a3b4a2.7c11.3cgmgm2g2aba2c3a2b4a2.24cgmg3ag3c2a3b3a2.26g3d2ac3a4b2a3.27ad3a12.31a2mlkakmkha.33kl4kmkh3a.33a6ma4.39a4.18" },
				{ 9, 45, 42, 25, 42,
				  ".17b.18b.25b2.16b2.24beb.15b3.24beb2.14beb.24be2b2.12be2b2.22bejeb2.e3b2e2b2.b2e2b2.22beje7b2e2b2e4jb2.22bejei6b2e2b2e4jb2.24a4i2a5e8a.24ae4a2e5ae8a.22eae4a2e5ae8ba.21ea13e7b2a.21a"
				  "2mamga2gam3ae7b2a.20a3m3ga2gm4ae7b3a.20a2gm2ga2gm3gae5beb2a2.17ga3g5a3g3a2e2bebeb3a2.17a4m3g4a5e2beb6a.19gm5g4da4eb8a2.10m2ga.4g11d2a2b9a2.10gm2g2.5g9d2a2be2b6a2.11gmg3a.4a9da2e4b4"
				  "a3.12g3d2a.mie.a2d5a3b7a5.12ad3a.ei2ea.2a16e4a.13a2.2e3ba.2ie2g6d3a2e7a.12a.4b2a2.ime2l15e4a.10dmc.4a.3e3bak2ek11e2b2a.10m2g.8bebam3ieagadc2a2e4b2a.9g2dmd.8a3gei2ebg2dc2a2e4b2a2.lm"
				  "k2.3md.g2.8edg3e2bagdec2a2e4b3aml2k2.2g2.3md.7afk2laba2kmiea4e2b3a2dlmk2.2md.3g2.7afk2lm2lkei2eba3ebeb2a2.fkf2.g2.5mg2.5ad6ed2e2ba4b5a.6dmd.5g2dmd.4d3g2miea2ba4b6a.6d11cdmd.2d3gei2"
				  "ebadc2a2b5a2.6g3mg7.2cgmdam2gae2bac3a3b4a2.7c11.4cg2m2g2aba2c3a2b4a2.25gmg3ag3c2a3b3a2.26g3d2ac3a4b2a3.27ad3a12.31a2mlkaklm2lkmk.30kl4kmkhl3kmkh.29a6ma6ma2.11" },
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
