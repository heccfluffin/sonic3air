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
				{ 0x002400, 0x006cfc, 0x00d8fc, 0x2424d8, 0x48486c, 0x6c6c90, 0xb44800, 0xb4b4d8, 0xd80000, 0xd86c24, 0xd8d8fc, 0xfc9000, 0xfcb46c, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x48486c, 0x6c6c90, 0x900000, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd80000, 0xd84800, 0xd8d8fc, 0xfc6c00, 0xfc9000, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x00d800, 0x48486c, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xd80000, 0xd86c24, 0xd8d8fc, 0xfc6c00, 0xfc9000, 0xfcb46c, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x6c6c90, 0x900000, 0xb4006c, 0xb44800, 0xb4b4d8, 0xd80000, 0xd86c24, 0xd8d8fc, 0xfc48b4, 0xfc6c00, 0xfc9000, 0xfcb46c, 0xfcb4d8, 0xfcfcfc },
				{ 0x002400, 0x006cfc, 0x2424d8, 0x48486c, 0x6c6c90, 0xb44800, 0xb4b4d8, 0xd84800, 0xd89048, 0xd8d8fc, 0xfc9000, 0xfcd890, 0xfcfc00, 0xfcfcd8, 0xfcfcfc },
				{ 0x002400, 0x006c00, 0x00d800, 0x48486c, 0x6c6c90, 0x900000, 0x9090b4, 0xb4b4d8, 0xb4fc00, 0xd80000, 0xd86c24, 0xd8d8fc, 0xfc6c00, 0xfcb46c, 0xfcfcfc },
				{ 0x002400, 0x242424, 0x48486c, 0x6c6c90, 0x900000, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd80000, 0xd86c24, 0xd8d8fc, 0xfc9000, 0xfcb46c, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x00d8fc, 0x242424, 0x482490, 0x48486c, 0x6c6c90, 0x9048d8, 0xb44800, 0xb4b4d8, 0xd890fc, 0xfc48b4, 0xfc9000, 0xfcb46c, 0xfcfc00, 0xfcfcfc },
				{ 0x002400, 0x482490, 0x48486c, 0x6c6c90, 0x9048d8, 0x9090b4, 0xb44800, 0xb4b4d8, 0xd84800, 0xd890fc, 0xd8d8fc, 0xfc9000, 0xfcfc00, 0xfcfcfc },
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
				{ 0, 37, 66, 19, 66,
				  ".11c3g7c9.18c19hj2h2.12a20jmjh2a.12c3g2m4g3.7hjh3a.12c3gk3m2g4c3b3h4ea.12c3lmlk2ag4c3b3ehe3a.12c2klh2k2fg4c3b3.e3aha.11c2k2h2k2fg4c3b3hj3h2e.11c2k5f2g3c4b2.h6e.11c3fk2f2ag3c4b2.2h3"
				  "e2a.11c3af3a2g3c4b2.je5a.11c3ga3m2g3c4b2hmja4.11k3l2m3l4k7hjh3a.12k3l2m3l4k7h4ea.12f20e3a.13c7a13.a2.12a12mga.23a10m3am3g3.18amamga2gam3akm2g3.18am3ga2gm4akm2g3.17jagm2ga2gm3gakm2g"
				  "3.16jma2g2a4g3a2km2g3.16hjha4l2a5k2m2g3a.14kl2k14m2g3a.14kmlk2a9k3m2g3a.14k5fa9k2m2g3a.14k4fa10kim2g3.15af4a2m2am2amai2m2g3.15da4gm3g3d3i2m2g3.15g2.dg8dadi2m2g3.15md.d12iam2g.16dgc"
				  ".4ak2ma9.17md.2lk2a13lk2.14mdklmlk3j6h3klmlk3.11g2.kl2k3faj6h2kl2k3fa.10md.k4hf2am4j3hk4f3a.9dmc.2jhmjham6j3haf3a2.9m2gajhmh2jhem6j3he2a3.9gm2g2jh3ehealm5j2ahe3a2.9gmg3aeheaea2lm4j"
				  "3h2e3a2.9g3d2a5h2j3m3j2h3e3a3.8ad3a2.2f3k2l2m4k3f5a2.8dga2.4af2k2l2m5k2f4a3.8md.6ah4j5g3h2e3a4.6lkd.7h4j5hg3he3a2mga.4lmlk.3m2g2h3mlj4h2g3e3a2mg2.4k3f.2gm2g2ae2l2e7g3ea3g3a.4f2.3g5"
				  "dae11g3a2e2d2a.9g4a18e3da.9l5a18e3a.11cmgcbadgda2e5a4e5.12cmgcb.a13e7.11cmgcb.3a.4g5.3e5.11cmgcb.8g5.6e2.11cmgcb.8g5.18c3gcb.7l7.14cgm2gc4.8gmgc2.15cg4c3ba.7gmgc2.15c8ba.7gmgc2.15b"
				  "2c3b4a.7gmg2c.15a3b3a3.6c5ac.17a6.5g2m2gc4a.26c2g4c4ba.25a12.26a10.28a8.13" },
				{ 0, 40, 66, 22, 66,
				  ".14c3g7c9.21c19hj2h2.15a20jmjh2a.15c3g2m4g3.7hjh3a.15c3gk3m2g4c3b3h4ea.15c3lmlk2ag4c3b3ehe3a.15c2klh2k2fg4c3b3.e3aha.14c2k2h2k2fg4c3b3hj3h2e.14c2k5f2g3c4b2.h6e.14c3fk2f2ag3c4b2.2h3"
				  "e2a.14c3af3a2g3c4b2.je5a.14c3ga3m2g3c4b2hmja4.14k3l2m3l4k7hjh3a.15k3l2m3l4k7h4ea.15f20e3a.16c7a13.a2.15a12mga.26a10m3am3g3.21amamga2gam3akm2g3.21am3ga2gm4akm2g3.20jagm2ga2gm3gakm2g"
				  "3.19jma2g2a4g3a2km2g3.19hjhaklk2la5k2m2g3a.18h3elmlk9m2g3a.18ae2kl2k2fa4k3m2g3a.17a4k5fa5k2m2g3a.17a4gk2f3a5kim2g3.21g2af2a2m2amai2m2g3.20g2dgmamg3d3i2m2g3.19g2dg8dadi2m2g3.18g2d13"
				  "iam2g.19g2d.4ak2ma9.19g2d.2lk2a13lk2.13m2gad.klmlk3j6h3klmlk3.10gm2g2jhkl2k3faj6h2kl2k3fa.9gmg3ahmjhkhf2am4j3hk4f3a.9g3d2ahj2hmjham6j3haf3a2.9gad3ae2h2ej2hem6j3he2a3.9g2d.a2.a2e3h2"
				  "ealm5j2ahe3a2.7lmkd.8a3ea2lm4j3h2e3a2.7l2k.10ah3j3m3j2h3e3a3.6fkf.10f3k2l2m4k3f5a2.19af2k2l2m5k2f4a3.19ah4j5g3h2e3a4.19h4j5hg3he3a2mga.18h3mlj4h2g3e3a2mg2.18ae2l2e7g3ea3g3a.18ae11g"
				  "3a2e2d2a.16a18e3da.17a18e3a.22ga2e5a4e5.22g3a9e7.21g5.3g5.e5.20g5d.3dg4d.3e2.18c.g5.5g5c.22l7.5l7.20cgmg2cg.6g2m2gc2.19cgm2gc2d.7cgm2gcb.18gm2g2c.10gm2gc2.17cgm2gcb.10cgm2gcb.13c5a"
				  "gc2.12c5a.11g2m2gc4ab.10g2m2gc4a.8c2g4c4ba.9c2g4c4ba.7a12.9a12.8a10.11a10.10a8.13a8.5" },
				{ 0, 35, 66, 17, 66,
				  ".9c3g7c9.16c19hj2h2.10a20jmjh2a.10c3g2m4g3.7hjh3a.10c3gk3m2g4c3b3h4ea.10c3lmlk2ag4c3b3ehe3a.10c2klh2k2fg4c3b3.e3aha.9c2k2h2k2fg4c3b3hj3h2e.9c2k5f2g3c4b2.h6e.9c3fk2f2ag3c4b2.2h3e2a."
				  "9c3af3a2g3c4b2.je5a.9c3ga3m2g3c4b2hmja4.9k3l2m3l4k7hjh3a.10k3l2m3l4k7h4ea.4l2k2.2f20e3a.4kmlk2f.c7a13.a2.5k5fa11mga.15k4f2a10m3am3g3.9af4a.amamga2gam3akm2g3.10a4.2am3ga2gm4akm2g3.1"
				  "0dgc.2jagm2ga2gm3gakm2g3.10dg.2jma2g2a4g3a2km2g3.10g2.2hjha4l2a5k2m2g3a.9g2.2h3ek12m2g3a.9g2.2ae2a10k3m2g3a.9gd.a15k2m2g3a.9md.a15kim2g3.10md.4am2am2am2amai2m2g3.10md.4dg2m3g3d3i2m"
				  "2g3.9m2ga.3dg8dadi2m2g3.8gm2g2.3d12iam2g.10gmg3a.5ak2ma9.11g3d2ah.lk2a13lk2.8ad3ah2amlk3j6h3klmlk3.7ga2h2emh2k2faj6h2kl2k3fa.6g2.a2j2hehf2am4j3hk4f3a.6gd.3ehe2jham6j3haf3a2.6lml.4a"
				  "hj2hem6j3he2a3.7l2kf.5h2ealm5j2ahe3a2.7fkf.6aea2lm4j3h2e3a2.15ah3j3m3j2h3e3a3.14f3k2l2m4k3f5a2.14af2k2l2m5k2f4a3.14ah4j5g3h2e3a4.14h4j5hg3he3a2mga.13h3mlj4h2g3e3a2mg2.12gae2l2e7g3e"
				  "a3g3a.11g2ae11g3a2e2d2a.11a18e3da.11la18e3a.13cmgcba2e5a4e5.14cmgcbga9e7.13cmgcbg5.7e5.13cmgcbg5.10e2.13cmgcbg5.24c3gcl7.20cgm2gc4gmgc2.21cg4c3bgmgc2.21c8bgmgc2.21b2c3b4gmg2c.21a3b"
				  "3ac5ac.23a3g2m2gc4a.24c2g4c4ba.23a12.24a10.26a8.17" },
				{ 0, 40, 66, 22, 66,
				  ".14c3g7c9.21c19hj2h2.15a20jmjh2a.15c3g2m4g3.7hjh3a.15c3gk3m2g4c3b3h4ea.15c3lmlk2ag4c3b3ehe3a.15c2klh2k2fg4c3b3.e3aha.14c2k2h2k2fg4c3b3hj3h2e.14c2k5f2g3c4b2.h6e.14c3fk2f2ag3c4b2.2h3"
				  "e2a.14c3af3a2g3c4b2.je5a.14c3ga3m2g3c4b2hmja4.14k3l2m3l4k7hjh3a.15k3l2m3l4k7h4ea.15f20e3a.16c7a13.a2.15a12mga.26a10m3am3g3.21amamga2gam3akm2g3.9l3k2.7am3ga2gm4akm2g3.9lmlk2a.5jagm2"
				  "ga2gm3gakm2g3.8k6a.4jma2g2a4g3a2km2g3.9k4fa.4hjha4l2a5k2m2g3a.8fkf2a2.4h3ek12m2g3a.9a4.5ae2a10k3m2g3a.11md.4a15k2m2g3a.11g2.4a15kim2g3.12dmc.6am2am2am2amai2m2g3.13md.6dg2m3g3d3i2m2"
				  "g3.13g2.6dg8dadi2m2g3.14md.5d12iam2g.16md.8ak2ma9.17dgc.4lk2a13lk2.15m2gaklmlk3j6h3klmlk3.12gm2g2hl2k3faj6h2kl2k3fa.11gmg3ahjh2f2am4j3hk4f3a.11g3d2aejhjham6j3haf3a2.12ad3aeh2ejhem6"
				  "j3he2a3.15a4e2h2ealm5j2ahe3a2.16md.2a2ea2lm4j3h2e3a2.16glk.ah3j3m3j2h3e3a3.15lmlf4k2l2m4k3f5a2.15k3faf2k2l2m5k2f4a3.16f2.ah4j5g3h2e3a4.19h4j5hg3he3a2mga.18h3mlj4h2g3e3a2mg2.18ae2l2"
				  "e7g3ea3g3a.18ae11g3a2e2d2a.16a18e3da.17a18e3a.23a2e5a4e5.25a9e7.25g5.5e5.24gdg4d.7e2.22c.g7c.30l11.28cgmg4m2gc2.27cgm2gc3gm2gcb.26gm2g2c.2gm2gc2.25cgm2gcb.2cgm2gcb.21c5agc2.4c5a.19"
				  "g2m2gc4ab.2g2m2gc4a.16c2g4c4ba.c2g4c4ba.15a12.a12.16a10.3a10.18a8.5a8.9" },
				{ 0, 36, 66, 18, 66,
				  ".10c3g7c9.17c19hj2h2.11a20jmjh2a.11c3g2m4g3.7hjh3a.2l2k2a.4c3gk3m2g4c3b3h4ea.klmlk2.4c3lmlk2ag4c3b3ehe3a.k6a.3c2klh2k2fg4c3b3.e3ahak5fa.3c2k2h2k2fg4c3b3hj3h2e.fkf2a2.3c2k5f2g3c4b2."
				  "h6e.2a4.4c3fk2f2ag3c4b2.2h3e2a.2dmc.5c3af3a2g3c4b2.je5a.3mc.5c3ga3m2g3c4b2hmja4.4md.4k3l2m3l4k7hjh3a.5md.4k3l2m3l4k7h4ea.5md.4f20e3a.6md.4c7a13.a2.7gd.2a12mga.17g2.3a10m3am3g3.11g2"
				  ".4amamga2gam3akm2g3.11m2ga.2am3ga2gm4akm2g3.10gm2g2.jagm2ga2gm3gakm2g3.10gmg3ama2g2a4g3a2km2g3.10g3d2ajha4l2a5k2m2g3a.9ad3ah3ek12m2g3a.11a2.ae2a10k3m2g3a.11mjmha13k2m2g3a.11mj2hea1"
				  "2kim2g3.12mh3eam2am2am2amai2m2g3.11klae2a13i2m2g3.12kf2a.a12i2m2g3.16jha11iam2g.17jmjham3g3d3a4.18h4ag6dada4lk2.15khe2ad9h2klmlk3.13ka3k2faj6h2kl2k3fa.12k4hf2am4j3hk4f3a.13afmjham6"
				  "j3haf3a2.15hj2hem6j3he2a3.17h2ealm5j2ahe3a2.17aea2lm4j3h2e3a2.16ah3j3m3j2h3e3a3.15f3k2l2m4k3f5a2.15af2k2l2m5k2f4a3.15ah4j5g3h2e3a4.15h4j5hg3he3a2mga.14h3mlj4h2g3e3a2mg2.14ae2l2e7g3"
				  "ea3g3a.14ae11g3a2e2d2a.12a18e3da.13a18e3a.17g2a2e5a4e5.18g3a9e7.17g5.3g5.e5.17g5.3g5.4e2.17g5.3g5.22l7.l7.22gmgc2.3gmgc2.23gmgc2.3gmgc2.23gmgc2.3gmgc2.23gmg2c.3gmg2c.21c5ac.c5ac.19"
				  "g2m2gc4am2gc4a.17c2g4c4bag2c4ba.16a20.17a18.19a16.11" },
				{ 0, 47, 66, 29, 66,
				  ".21c3g7c9.28c19hj2h2.22a20jmjh2a.22c3g2m4g3.7hjh3a.22c3gk3m2g4c3b3h4ea.22c3lmlk2ag4c3b3ehe3a.22c2klh2k2fg4c3b3.e3aha.21c2k2h2k2fg4c3b3hj3h2e.21c2k5f2g3c4b2.h6e.21c3fk2f2ag3c4b2.2h3"
				  "e2a.21c3af3a2g3c4b2.je5a.21c3ga3m2g3c4b2hmja4.21k3l2m3l4k7hjh3a.22k3l2m3l4k7h4ea.22f20e3a.23c7a13.a2.22a12mga.33a10m3am3g3.28amamga2gam3akm2g3.28am3ga2gm4akm2g3.27jagm2ga2gm3gakm2g"
				  "3.26jma2g2a4g3a2km2g3.26hjha4l2a5k2m2g3a.25h3ek12m2g3a.25ae2a10k3m2g3a.24a15k2m2g3a.24a15kim2g3.28am2am2am2amai2m2g3.28a12i2m2g3.28a12i2m2g3.28a12iam2g.30dg2m3g3d3a4.12k3.5m2ga.l.5"
				  "dg8dada4lk2.8lmlk2.3gm2g2jlk.2kld12h2klmlk3.6kl2k2am2gmg3ahj2hkl2k3faj6h2kl2k3fa.5k5ad2g3d2ahmjhmjhkhf2am4j3hk4f3a.5fk2f2a.2ad3ae2h3j2hmjham6j3haf3a2.6af3a2.4a2.a2e3h2ej2hem6j3he2a"
				  "3.9a2.12a3eah2ealm5j2ahe3a2.28aea2lm4j3h2e3a2.27ah3j3m3j2h3e3a3.26f3k2l2m4k3f5a2.26af2k2l2m5k2f4a3.26ah4j5g3h2e3a4.26h4j5hg3he3a2mga.25h3mlj4h2g3e3a2mg2.25ae2l2e7g3ea3g3a.25ae11g3a"
				  "2e2d2a.23a18e3da.24a18e3a.28g2a2e5a4e5.29g3a9e7.28g5.3g5.e5.28g5.3g5.4e2.28g5.3g5.33l7.l7.33gmgc2.3gmgc2.34gmgc2.3gmgc2.34gmgc2.3gmgc2.34gmg2c.3gmg2c.32c5ac.c5ac.30g2m2gc4am2gc4a.2"
				  "8c2g4c4bag2c4ba.27a20.28a18.30a16.11" },
				{ 0, 34, 66, 16, 66,
				  ".8c3g7c9.15c19hj2h2.9a20jmjh2a.9c3g2m4g3.7hjh3a.9c3gk3m2g4c3b3h4ea.9c3lmlk2ag4c3b3ehe3a.9c2klh2k2fg4c3b3.e3aha.8c2k2h2k2fg4c3b3hj3h2e.8c2k5f2g3c4b2.h6e.8c3fk2f2ag3c4b2.2h3e2a.8c3af"
				  "3a2g3c4b2.je5a.8c3ga3m2g3c4b2hmja4.8k3l2m3l4k7hjh3a.9k3l2m3l4k7h4ea.9f20e3a.10c7a13.a2.9a12k2a.20a9k4am3g3.15a13km2g3.15am3ga2gm4akm2g3.14jagm2ga2gm3gakm2g3.13jma2g2a4g3a2km2g3.13h"
				  "jha4l2a5k2m2g3a.12h3ek12m2g3a.12ae2a10k3m2g3a.11a15k2m2g3a.11a15kim2g3.15am2am2am2amai2m2g3.15dg2m3g3d3i2m2g3.15dg8dadi2m2g3.15d12iam2g.20ak2ma9.18lk2a13lk2.13klmlk3j6h3klmlk3.11kl"
				  "2k3faj6h2kl2k3fa.10k4hf2am4j3hk4f3a.11afmjham6j3haf3a2.13hj2hem6j3he2a3.15h2ealm5j2ahe3a2.12lm2jha2lm4j3h2e3a2.12lhj2haj3m3j2h3e3a3.11fh3eakl2m4k3f5a2.11djhea2kl2m5k2f4a3.11jmh5j5g"
				  "3h2e3a4.10h3eah2j5hg3he3a2mga.8m2ga2h2mlj4h2g3e3a2mg2.7gm2g2ae2l2e7g3ea3g3a.6gmg3a2e11g3a2e2d2a.6g3d2a17e3da.7ad3a18e3a.9ma2.3g2a2e5a4e5.10md.4g3a9e7.9mc.4g5.3g5.e5.8dgc.4g5.3g5.4e"
				  "2.8g2.5g5.3g5.14gd.4l7.l7.13md.5gmgc2.3gmgc2.14md.5gmgc2.3gmgc2.13dmc.5gmgc2.3gmgc2.13k2c.5gmg2c.3gmg2c.12lmk2a.2c5ac.c5ac.11kl2k2fg2m2gc4am2gc4a.10k5fag4c4bag2c4ba.9k4f2a19.10f4a1"
				  "9.12a3.2a16.11" },
				{ 1, 52, 49, 29, 49,
				  ".32d.50d2a.48cbda.47c2mda.43cbc3m2dac4o2a.33b5dbm3dab4o2abc2.28b2c3b2d2m3dab4h2ab4c.23a9cba6b4h2ab4dbd.20a2o7ac2b4db5f2abdbdbd3.19ao8hacb4dcbab2f2adbd4a3.18ao4ho3hacb4dbadabf2ad3a4"
				  ".20aoa2oha2ohab5dbd2adf2ada3.23aoa2oha2ohab5dbd2ada5.25ha3oha2ohab5db2d2a2.13n.7i.i.i.3a4oho3hab5dbd2a2b2o2.10n.7o.o.o.3a4h6m3b2d5a2b2o2ac.8nl2.5o.o.o.4m10labd3cd2ab3h2ab2c.6n3l2.3"
				  "o.o.o.4m9ol3d4a3b2h2ab5.5no3n2l10.aj2m3j3l3gd5a2b2f2ab6c.3n16.2a2j6glgad4a2b3f2abdbdbdbd.2n3l3glgo2hag3.3oa6fa3d3a2bdbdf2ad9.nl2g2.2lo3h2a.5ah3e5ad2a3d5f2ada9ng2.5h5ab.6ahe2a19.8n."
				  "7a3hfabc2a.6a6h2ab2o.24af3a2docbcb.4a9b2o2a.23a4db3docdc.3bc2b4dbahoab.28d2b3dobac6b2db2a2b3.28a2d2bcbdcbaf3cbdb3ab4nl2a.25a2dbdc2bahf3bdbcba2dblonl2.28a2b2dahf3bdb2adad2lnalga.28f"
				  "a4hf4db2d2a3l4ga.28fh5f4db3da3l3g2a.28f2h3f5dbd3ao3l2ga.26ohal2nonl5dg4af3l3a.26h3aln3l5dg3a4lonl2.26h2fah3ae4d5a2.2ln2lga.24h3fah3aoh2ad3ca2.3l2alga.24k2afaf3ah3ad3a2.4l3g2a.22k5f"
				  "a.a3fhfada3.5ag3a.22ijo2i2a.5a7.7a4.21j2o3i4.6oh2a.32i2j2o2i4a.4akaha.32i5o2i3a.3k5a.32ai4o2i2a2.2jo2i2fa.34ai2o2a2.2ijo4i3.43ij3o2i4.42i4o2i4a.41a10.43a4o2a2.19" },
				{ 1, 52, 48, 29, 48,
				  ".32d.50d2a.48cbda.47c2mda.43cbc3m2dac4o2a.33b5dbm3dab4o2abc2.28b2c3b2d2m3dab4h2ab4c.23a9cba6b4h2ab4dbd.20a2o7ac2b4db5f2abdbdbd3.19ao8hacb4dcbab2f2adbd4a3.18ao4ho3hacb4dbadabf2ad3a4"
				  ".20aoa2oha2ohab5dbd2adf2ada3.23aoa2oha2ohab5dbd2ada5.9n.15ha3oha2ohab5db2d2a2.13nl.6i.i.i.3a4oho3hab5dbd2a2b2o2.10nl2.5o.o.o.3a4h6m3b2d5a2b2o2ac.8n3l.4o.o.o.4m10labd3cd2ab3h2ab2c.6"
				  "no3nl.2o.o.o.4m9ol3d4a3b2h2ab5.5no6n4l5.aj2m3j3l3gd5a2b2f2ab6c.3n5l5n6.2a2j6glgad4a2b3f2abdbdbdbd.2nl3g.2l.o2ha.2g.3oa6fa3d3a2bdbdf2ad9.ng2.4lo3h2a.5ah3e5ad2a3d5f2ada9n.7h5ab.6ahe2"
				  "a19.16a3hfabc2a.6a6h2ab2o.24af3a2docbcb.4a9b2o2a.23a4db3docdc.3bc2b4dbahoab.28d2b3dobac6b2db2a2b3.28a2d2bcbdcbaf3cbdb3ab4c.28a2dbdc2bahf3bdbcba2dbdn2la.28a2b2dahf3bdb2adad2loal2.29"
				  "fa4hf4db2d2a3lnl2ga.28fh5f4db3da3l3g2a.28f2h3f5dbd3ao2al2ga.29l2nonl5dg4af3l3a.29fln3l5dg3a4lonl2.30f4e4d5a2.2lnl2ga.29f3e5d3ca2.3l2ag2a.30e6bd3a2.4ag3a.32had5a3.7a2.31oh3a7ha.35k2"
				  "ah4fa2.2fh3aka.32k4fhf2a2.4fhk5a.29jo2i2fafa2.5ajo2i2fa.27ijo3i4a.6ijo4i3.26i2j3o2i4.6ij3o2i4.25i5o2i4.6i4o2i4a.25a10.6a10.27a4oa3.8a4o2a2.12" },
				{ 1, 52, 49, 29, 49,
				  ".32d.50d2a.48cbda.47c2mda.43cbc3m2dac4o2a.33b5dbm3dab4o2abc2.28b2c3b2d2m3dab4h2ab4c.23a9cba6b4h2ab4dbd.20a2o7ac2b4db5f2abdbdbd3.19ao8hacb4dcbab2f2adbd4a3.18ao4ho3hacb4dbadabf2ad3a4"
				  ".20aoa2oha2ohab5dbd2adf2ada3.23aoa2oha2ohab5dbd2ada5.25ha3oha2ohab5db2d2a2.13n.7i.i.i.3a4oho3hab5dbd2a2b2o2.10n.7o.o.o.3a4h6m3b2d5a2b2o2ac.8nl2.5o.o.o.4m10labd3cd2ab3h2ab2c.6n3l2.3"
				  "o.o.o.4m9ol3d4a3b2h2ab5.5no3n2l10.aj2m3j3l3gd5a2b2f2ab6c.3n16.2a2j6glgad4a2b3f2abdbdbdbd.2n3l3glgo2hag3.3oa6fa3d3a2bdbdf2ad9.nl2g2.2lo3h2a.5ah3e5ad2a3d5f2ada9ng2.5h5ab.6ahe2a19.8n."
				  "7a3hfabc2a.6a6h2ab2o.24af3a2docbcb.4a9b2o2a.23a4db3docdc.3bc2b4dbahoab.28d2b3dobac6b2db2a2b3.28a2d2bcbdcbaf3cbdb3ab4c.28a2dbdc2bahf3bdbcba2dbdbd.30a2b2dahf3bdb2adad6.30fa4hf4db2d2a"
				  "4n2la.29fh5f4db3da3lonlga.28f2h3f5dbd3ao2l3g2a.27ol2nonl5dg4af2l5.28hfln3l5dg3a4lnl2ga.27h2f4e4d5a2.2ag3a2.26h3f3e5d3ca2.5a2.28k2afe6bd3a2.34k5fa.ad5a3.34ijo2i2a.3a7.34j2o3i4.2oh2a"
				  ".36i2j2o2i4a2kaha.36i5o2i3k5a.36ai4o2i2jo2i2fa.38ai2o2ijo4i3.43ij3o2i4.42i4o2i4a.41a10.43a4o2a2.21" },
				{ 1, 52, 48, 29, 48,
				  ".32d.50d2a.48cbda.47c2mda.43cbc3m2dac4o2a.33b5dbm3dab4o2abc2.28b2c3b2d2m3dab4h2ab4c.23a9cba6b4h2ab4dbd.20a2o7ac2b4db5f2abdbdbd3.19ao8hacb4dcbab2f2adbd4a3.18ao4ho3hacb4dbadabf2ad3a4"
				  ".20aoa2oha2ohab5dbd2adf2ada3.23aoa2oha2ohab5dbd2ada5.9n.15ha3oha2ohab5db2d2a2.13nl.6i.i.i.3a4oho3hab5dbd2a2b2o2.10nl2.5o.o.o.3a4h6m3b2d5a2b2o2ac.8n3l.4o.o.o.4m10labd3cd2ab3h2ab2c.6"
				  "no3nl.2o.o.o.4m9ol3d4a3b2h2ab5.5no6n4l5.aj2m3j3l3gd5a2b2f2ab6c.3n5l5n6.2a2j6glgad4a2b3f2abdbdbdbd.2nl3g.2l.o2ha.2g.3oa6fa3d3a2bdbdf2ad9.ng2.4lo3h2a.5ah3e5ad2a3d5f2ada9n.7h5ab.6ahe2"
				  "a19.16a3hfabc2a.6a6h2ab2o.24af3a2docbcb.4a9b2o2a.23a4db3docdc.3bc2b4dbahoab.28d2b3dobac6b2db2a2b3.28a2d2bcbdcbaf3cbdb3ab4c.28a2dbdc2bahf3bdbcba2dbdn2la.28a2b2dahf3bdb2adad2loal2.29"
				  "fa4hf4db2d2a3lnl2ga.28fh5f4db3da3l3g2a.28f2h3f5dbd3ao2al2ga.29l2nonl5dg4af3l3a.29fln3l5dg3a4lonl2.30f4e4d5a2.2lnl2ga.29f3e5d3ca2.3l2ag2a.30e6bd3a2.4ag3a.33ad5a3.7a2.33oha7.39k2ah4f"
				  "2h3aka.36k4fhf2a2fhk5a.33jo2i2fafa2.ajo2i2fa.31ijo3i4a.2ijo4i3.30i2j3o2i4.2ij3o2i4.29i5o2i4.2i4o2i4a.29a10.2a10.31a4oa3.4a4o2a2.14" },
				{ 1, 53, 48, 30, 48,
				  ".33d.51d2a.49cbda.48c2mda.44cbc3m2dac4o2a.34b5dbm3dab4o2abc2.29b2c3b2d2m3dab4h2ab4c.24a9cba6b4h2ab4dbd.21a2o7ac2b4db5f2abdbdbd3.4n.15ao8hacb4dcbab2f2adbd4a3.3n.15ao4ho3hacb4dbadabf"
				  "2ad3a4.5n.l.13aoa2oha2ohab5dbd2adf2ada3.8n3l.4i.7aoa2oha2ohab5dbd2ada5.10no2nl.3o.i.5ha3oha2ohab5db2d2a2.14no3nl.2o.o.i.3a4oho3hab5dbd2a2b2o2.11n3o2nl.o.o.o.3a4h6m3b2d5a2b2o2ac.9nl"
				  "2n3onl.o.o.4m10labd3cd2ab3h2ab2c.6lng5l2nonlo.4m9ol3d4a3b2h2ab5.5gn.8o2haonl.aj2m3j3l3gd5a2b2f2ab6c.11lo3h2an2.2a2j6glgad4a2b3f2abdbdbdbd.10lh5a.5oa6fa3d3a2bdbdf2ad9.10a3hfaba.3ah3"
				  "e5ad2a3d5f2ada9.9af3a2bocb.3ahe2a19.18a4d2c2bcb.4a6h2ab2o.30ab3docb.3a9b2o2a.30d2bcbdcb.2bc2b4dbahoab.31dbdcobdc6b2db2a2b3.31a2b3dcbaf3cbdb3ab4nl2a.28ad2c2bahf3bdbcba2dblonl2.30ab2"
				  "dahf3bdb2adad2lnalga.29fa4hf4db2d2a3l4ga.29fh5f4db3da3l3g2a.29f2h3f5dbd3ao3l2ga.30l2nonl5dg4af3l3a.30fln3l5dg3a4lonl2.31f4e4d5a2.2ln2lga.30f3e5d3ca2.3l2alga.31e6bd3a2.4l3g2a.32had5"
				  "a3.5ag3a.33oha8.6a4.32akaha.akaha.41k5ak5a.40jo2i2fao2i2fa.38ijo4i3o3i3.38ij3o2i4o2i4.37i4o2i4aoi4a.36a16.38a4o2a4o2a2.17" },
				{ 2, 56, 50, 29, 50,
				  ".16m.17i.37mlm.14lia.36nl2m.4m.7mi2a.36mnlmi.3m2.5m2la2.36mn2lmi.2m2i.3m2la3.36m6i.m2i.2m2la4.23m7.6mnmi2m2im2i2m2a6.21m11.4iln2l2m5ima7.20m2a10m.3ia9mi2a5ia.20ma12.3a2n7am2a2ia3ia"
				  ".21ma10f.3an8gaml3a3ia.20l2m8lf2.3an4gn3gaml4ila3.20l2mn3m2l2f.4ana2nga2ngal5ili2a.20l2m2n2m2l2f.4ana2nga2ngal5ili2a.21l2mn3ml2f.4ga3nga2ngal5il2i2a.21lm2n2ml2f.4a4ngn3galnl3ili2a2"
				  ".22lmn2ml2f.4a4g6j4n4i2a2.22lm2nm2lf.5j10laj5eje2.23lmnm2lf.5j9nl3j3eje2a2.23lmnmlf.5ae2j3e3l3fj3e3a2.24lmnml2.6a2e6flfaj4a3.25lmnm2lf.5mna6ca3ejeje.28mn2mlf.5nag3b5ae7.27ln2mlf.5n"
				  "f.agb2a12.26lmnmlf.5ml.4a6g2a.17n2g2.9lmnmlf.5l2.2n2a9.13an3g3a2.8lmnml2.6m.3n5g2l2ila.7mn3a2ng2a3.10mn2mlfl5ml3n5m2l2il2a.3m4n3gag2a2.12ln2ml3nm6l2ngn2cnmlal3am3l3ig4a3.13lmnmln3m"
				  "2h2m4lngncm2lalmla2l2ili2g2a3.15lmnlmn2h2anglh2m2lnmnl2ial2aiali5a3.17lmlm2nlng.ng.ngm2lfm2lia2l2i2ai3a4.19lmlm2lang.ng.ngl2mnmliacil3ia5.23lm3afng.ng.ngal2ml2a2cili3a2.26lm2lafng."
				  "ng2nganmli2acbi5am3.24lm2lafng.ng2n3gala2b3i4a2ml3m2ng.19fm2lalng.2g2n3g2a3b2i5a2l6n2an.17fm2la.4g8afb3i3ma2l7g2n3a.16l4a.3j2a4gca2b2li3a2l8g2ngnan.15fl4aj5ac3a3i4a3l9c2g2an4.14l4f"
				  "2a3f2a12.il7c5an5.13alf12a.3ng2a.3il6c4an5g2.13af11a.3ajaga.4ai2l3c3a2n3g3a2.13af9a.3j5a.6ai3c3an2g3a3.14ada9.2kn2h2ea.8a2c2ag4a3.18ad2n2a2.2hkn4h3.11a7.29hk3n2h3d.46h4n2h2d2a.45a1"
				  "0.47a4n2a2.23" },
				{ 2, 56, 49, 29, 49,
				  ".16m.17i.37mlm.14lia.36nl2m.4m.7mi2a.36mnlmi.3m2.5m2la2.36mn2lmi.2m2i.3m2la3.36m6i.m2i.2m2la4.23m7.6mnmi2m2im2i2m2a6.21m11.4iln2l2m5ima7.20m2a10m.3ia9mi2a5ia.20ma12.3a2n7am2a2ia3ia"
				  ".21ma10f.3an8gaml3a3ia.20l2m8lf2.3an4gn3gaml4ila3.20l2mn3m2l2f.4ana2nga2ngal5ili2a.20l2m2n2m2l2f.4ana2nga2ngal5ili2a.21l2mn3ml2f.4ga3nga2ngal5il2i2a.21lm2n2ml2f.4a4ngn3galnl3ili2a2"
				  ".22lmn2ml2f.4a4g6j4n4i2a2.22lm2nm2lf.5j10laj5eje2.23lmnm2lf.5j9nl3j3eje2a2.23lmnmlf.5ae2j3e3l3fj3e3a2.24lmnml2.6a2e6flfaj4a3.25lmnm2lf.5mna6ca3ejeje.28mn2mlf.5nag3b5ae7.15ng2.9ln2m"
				  "lf.5nf.agb2a12.10n3g3a2.8lmnmlf.5ml.4a6g2a.11na2n2g2a3.9lmnmlf.5l2.2n2a9.8m2n3ag3a2.11lmnml2.6m.3n5g2l2ila.4m3lng3a4.13mn2mlfl5ml3n5m2l2il2a.m3l2ilg3a2.15ln2ml3nm6l2ngn2cnmlal3amli"
				  "li3ca3.16lmnmln3m2h2m4lngncm2lalmla2ili3a3.18lmnlmn2h2anglh2m2lnmnl2ial2aiai3a3.20lmlm2nlng.ng.ngm2lfm2lia2l2i2aia3.22lmlm2lang.ng.ngl2mnmliacil3ia3.25lm3afng.ng.ngal2ml2a2cili3a.2"
				  "7lm2lafng.ng.nganmli2acbi5a.27lm2lafng.ng.n3gala2b3i4a2m2.25fm2lalng.4n3g2a3b2i5a2l3m3.21fm2la.7g5afb3i3ma2l8n.20l4a.6a3gca2b2li3a2l8ngn2.18fl4a.5ac3a3i4a3l9g2an2a.17l4f2a3f2a12gl9"
				  "g4nan2.15alf12aca2.2cg3al7c3g2an4.15af11aca2.4cgj3il5c4an6.15af9aca2.5akn2h2il4c3an6g2.16a7h2a.6hkn4h2ai2lc2a2n4g3a2.14h2k3n2h3d.6hk3n2h3dac3aing4a3.15h5n2h2d2.6h4n2h2d2a.a3g3a4.18"
				  "a10.6a10.6a3.22a4na3.8a4n2a2.16" },
				{ 2, 56, 50, 29, 50,
				  ".16m.17i.37mlm.14lia.36nl2m.4m.7mi2a.36mnlmi.3m2.5m2la2.36mn2lmi.2m2i.3m2la3.36m6i.m2i.2m2la4.23m7.6mnmi2m2im2i2m2a6.21m11.4iln2l2m5ima7.20m2a10m.3ia9mi2a5ia.20ma12.3a2n7am2a2ia3ia"
				  ".21ma10f.3an8gaml3a3ia.20l2m8lf2.3an4gn3gaml4ila3.20l2mn3m2l2f.4ana2nga2ngal5ili2a.20l2m2n2m2l2f.4ana2nga2ngal5ili2a.21l2mn3ml2f.4ga3nga2ngal5il2i2a.21lm2n2ml2f.4a4ngn3galnl3ili2a2"
				  ".22lmn2ml2f.4a4g6j4n4i2a2.22lm2nm2lf.5j10laj5eje2.23lmnm2lf.5j9nl3j3eje2a2.23lmnmlf.5ae2j3e3l3fj3e3a2.24lmnml2.6a2e6flfaj4a3.25lmnm2lf.5mna6ca3ejeje.28mn2mlf.5nag3b5ae7.27ln2mlf.5n"
				  "f.agb2a12.26lmnmlf.5ml.4a6g2a.17n2g2.9lmnmlf.5l2.2n2a9.13an3g3a2.8lmnml2.6m.3n5g2l2ila.7mn3a2ng2a3.10mn2mlfl5ml3n5m2l2il2a.3m4n3gag2a2.12ln2ml3nm6l2ngn2cnmlal3am3l3ig4a3.13lmnmln3m"
				  "2h2m4lngncm2lalmla2l2ili2g2a3.15lmnlmn2h2anglh2m2lnmnl2ial2aiali5a3.17lmlm2nlng.ng.ngm2lfm2lia2l2i2ai3a4.19lmlm2lang.ng.ngl2mnmliacil3ia5.23lm3afng.ng.ngal2ml2a2cili3a2.26lm2lafng."
				  "ng.nganmli2acbi5am3.24lm2lafng.ng.n3gala2b3i4a2ml3m2ng.19fm2lalng.4n3g2a3b2i5a2l6n2an.17fm2la.6g6afb3i3ma2l7g2n3a.16l4a.5ja3gca2b2li3a2l8g2ngnan.15fl4a.2j3ac3a3i4a3l9c2g2an4.14l4f2"
				  "a3f2a12.il7c5an5.13alf12a.ng2a.5il6c4an5g2.13af11a3jaga.6ai2l3c3a2n3g3a2.13af9adj5a.8ai3c3an2g3a3.16a7d2kn2h2ea.10a2c2ag4a3.20ad2n2hkn4h3.13a7.27hk3n2h3d.46h4n2h2d2a.45a10.47a4n2a2"
				  ".25" },
				{ 2, 56, 49, 29, 49,
				  ".16m.17i.37mlm.14lia.36nl2m.4m.7mi2a.36mnlmi.3m2.5m2la2.36mn2lmi.2m2i.3m2la3.36m6i.m2i.2m2la4.23m7.6mnmi2m2im2i2m2a6.21m11.4iln2l2m5ima7.20m2a10m.3ia9mi2a5ia.20ma12.3a2n7am2a2ia3ia"
				  ".21ma10f.3an8gaml3a3ia.20l2m8lf2.3an4gn3gaml4ila3.20l2mn3m2l2f.4ana2nga2ngal5ili2a.20l2m2n2m2l2f.4ana2nga2ngal5ili2a.21l2mn3ml2f.4ga3nga2ngal5il2i2a.21lm2n2ml2f.4a4ngn3galnl3ili2a2"
				  ".22lmn2ml2f.4a4g6j4n4i2a2.22lm2nm2lf.5j10laj5eje2.23lmnm2lf.5j9nl3j3eje2a2.23lmnmlf.5ae2j3e3l3fj3e3a2.24lmnml2.6a2e6flfaj4a3.25lmnm2lf.5mna6ca3ejeje.28mn2mlf.5nag3b5ae7.27ln2mlf.5n"
				  "f.agb2a12.26lmnmlf.5ml.4a6g2a.30lmnmlf.5l2.2n2a9.30lmnml2.6m.3n5g2l2ila.15n2g2.10mn2mlfl5ml3n5m2l2il2a.8n3an2g3a2.9ln2ml3nm6l2ngn2cnmlal3a.2m4n4ag3a3.10lmnmln3m2h2m4lngncm2lalmla2m"
				  "2l3ng4a4.12lmnlmn2h2anglh2m2lnmnl2ial2aial3ilig3a3.14lmlm2nlng.ng.ngm2lfm2lia2l2i2aili4ca3.16lmlm2lang.ng.ngl2mnmliacil3iai4a4.19lm3afng.ng.ngal2ml2a2cili3a6m.21lm2lafng.ng.nganmli"
				  "2acbi5am2l4n3.18lm2lafng.ng.n3gala2b3i4a2l6ngn3a.15fm2lalng.4n3g2a3b2i5a2l6g2an2an.14fm2la.7g5afb3i3ma2l7g4an4.13l4a.6a3gca2b2li3a2l7c2gcgan5.12fl4a.5ac3a3i4a3l8c5an4g2.12l4f2a3f2a"
				  "12.ilil5c4an3g3a2.11alf12ag2c2g3aja2i2lilic4ang3a3.13af11agc2a2cgj5a3i3c3ag3a3.16af9aeaca2.akn2h2ea.3a10.20a7h4a.2hkn4h3.34h2k3n2h3d.2hk3n2h3d.33h5n2h2d2.2h4n2h2d2a.33a10.2a10.35a4"
				  "na3.4a4n2a2.18" },
				{ 2, 57, 49, 30, 49,
				  ".17m.17i.38mlm.14lia.37nl2m.4m.7mi2a.37mnlmi.3m2.5m2la2.37mn2lmi.2m2i.3m2la3.24m7.6m6i.m2i.2m2la4.21m13.3mnmi2m2im2i2m2a6.20m2a12m.2iln2l2m5ima7.20ma14.2ia9mi2a5ia.21ma12f.2a2n7am2"
				  "a2ia3ia.20l2m9l2f.3an8gaml3a3ia.21l2m2n3m2l3f.3an4gn3gaml4ila3.21lm2n3m2l2f2.3ana2nga2ngal5ili2a.21l2m2n2m2l2f2.3ana2nga2ngal5ili2a.22l2mn3ml2f.4ga3nga2ngal5il2i2a.22lm2n2ml2f.4a4n"
				  "gn3galnl3ili2a2.23lmn2m2lf.4a4g6j4n4i2a2.23lm2nm2lf.5j10laj5eje2.24lmnm2lf.5j9nl3j3eje2a2.24lmnmlf.5ae2j3e3l3fj3e3a2.25lmnml2.6a2e6flfaj4a3.26lmnm2lf.5mna6ca3ejeje.29mn2mlf.5nag3b5"
				  "ae7.28ln2mlf.5nf.agb2a12.13n2g2.10lmnmlf.5ml.4a6g2a.14n3g3a2.9lmnmlf.5l2.2n2a9.10n3an2g2a3.10lmnml2.6m.3n5g2l2ila.5m3n4ag2a2.13mn2mlfl5ml3n5m2l2il2a.2m3lilg3a4.14ln2ml3nm6l2ngn2cnm"
				  "lal3am2l2ilig2a3.16lmnmln3m2h2m4lngncm2lalmla2ili4a3.18lmnlmn2h2anglh2m2lnmnl2ial2aiali3a3.20lmlm2nlng.ng.ngm2lfm2lia2l2i2ai2a3.22lmlm2lang.ng.ngl2mnmliacil3ia4.25lm3afng.ng.ngal2m"
				  "l2a2cili3a.28lm2lafng.ng.nganmli2acbi5a.28lm2lafng.ng.n3gala2b3i4a2m5.23fm2lalng.4n3g2a3b2i5a2l6n2.20fm2la.7g5afb3i3ma2l7n4.19l4a.6a3gca2b2li3a2l8g2n3a.17fl4a.5ac3a3i4a3l9g4nan.17l"
				  "4f2a3f2a13l9c2g2an4.15alf12a2ga.ajaga.il6c4a2n5.15af11aj3aj5a.2il5c4an5g2.15af9anh2ean2h2ea.3ai2l2c3an4g3a2.16a7n4h3n3h3.5ai2c2an3g3a3.22hk3n2h3dn2h3d.6a2caig3a3.24h4n2h2d2anh2d2a."
				  "8a6.26a16.42a4n2a4n2a2.21" },
				{ 3, 41, 46, 26, 46,
				  ".22k5o2a.31k3h4o2aheh.26ehkh6g2ae4.24h2ae2hehehg2ae2a3.20a9e4d2a4.21ah9a7h2.22a2h6a3kh4ekha.21aoa2h2a2ogakh4ehaea.20aoa6ogah5ehe2a.20aoa2oga2ogah5ehe2a.20ga3oga2ogah5eh2e2a.19a4ogo"
				  "3gah5ehe2a2.19a4g6m3h2e5a2.20m10lahe3ke2ah2.19m9ol3e4a3h2e.18ai2m3i3l3fe5a2h3o.18a2i6flfae4a2h3goa.4la.12oa6da3e3a2h3dga2.3l3a.11ag3c5ae2a3hehd3aea.2n2la.13agc2a8h3ad2ah2e.2n2la2.1"
				  "3k2a6g2ah2godah2e2a.onlo2.o2.10oha9d2goaeh3ealonlo2.o2.11oh4d2gad3a4ehe2aln2lfaoga.11o2ehd3aeada2e2loae2alnlokaog2ahk2hk2h.k.ho2ad2ahea2h3ean2la2l3khag3ahokhokhokhokhaoahe2ah3e2anl"
				  "okal3hea2gdaeh2eh3k2hk2hagdae2ahe2heal2khal4fad2a3e9h2eagd3a2h2ae2al2heal3f2a4.3a2.a2.a6gd4eh3ea2l3fa.l2fa2.13d2g3d5ehe3al3f2a.lf2a2.10ogal2nonl5ef4a.l2fa2.f3a.11g3aln3l5ef3a2.lf2a"
				  "2.f3a.11g2dag3ac4e5a2.f3a.3fa2.10g3dag3aog2ae3ka2.2f3a.16j2adad3ag3ae3a2.4fa2.14j5da.a3dgdaea3.21hnb4a.5a7.21h2on2b4.6og2a.21h3n2b4a2.4ajaga.21h3b6a2.3j5a.21ah2b2a6.2hnb3da.23a7.2h"
				  "3on2b3.32h3n2b4a.31h3b5a3.30a10.32a8.11" },
				{ 3, 39, 45, 23, 45,
				  ".19k5o2a.29k3h4o2aheh.24ehkh6g2ae4.22h2ae2hehehg2ae2a3.18a9e4d2a4.19ah9a7h2.20a2h6a3kh4ekha.19aoa2h2a2ogakh4ehaea.18aoa6ogah5ehe2a.18aoa2oga2ogah5ehe2a.18ga3oga2ogah5eh2e2a.17a4ogo"
				  "3gah5ehe2a2.17a4g6m3h2e5a2.18m10lahe3ke2ah2.17m9ol3e4a3h2e.16ai2m3i3l3fe5a2h3o.16a2i6flfae4a2h3goa.5la.9oa6da3e3a2h3dga2.4l3a.8ag3c5ae2a3hehd3aea.3n2la.10agc2a8h3ad2ah2ea.2n2la2.10"
				  "k2a6g2ah2godah2e2a.2onlo2.o2.7oha9d2goaeh3ea2lonlo2.o2.8oh4d2gad3a4ehe2a2ln2lfaoga.8o2ehd3aeada2e2.lae2a2lnlokaog2ahk2h.k.ho2ad2ahea2h3ealn2a3l3khag3ahokhokhokhaoahe2ah3e2alnlokal3"
				  "hea2gdaeh3kh2k2hagdae2ahe2heal3khal4fad2a3e6h2eagd3a2h2ae2al3heal3f2a4.3a2.a6gd4eh3ea2l4fa.l2fa2.10d2g3d5ehe3a.l3f2a.lf2a2.10l2nonl5ef4a.2l2fa2.f3a.11dln3l5ef3a2.2lf2a2.f3a.12d4c4e"
				  "5a2.2f3a.3fa2.12d3c5e3ka2.3f3a.19c6he3a2.5fa2.20gae5a3.27og3a7ga.22j2ag4da2.2dg3aja.19j4dgd2a2.4dgj5a.16hnb3dada2.5ahnb3da.14h3onb4a.6h3on2b3.13h4n2b4a.6h3n2b4a.12h4b5a2.6h3b5a3.12"
				  "a10.6a10.14a8.8a8.5" },
				{ 3, 41, 46, 26, 46,
				  ".22k5o2a.31k3h4o2aheh.26ehkh6g2ae4.24h2ae2hehehg2ae2a3.20a9e4d2a4.21ah9a7h2.22a2h6a3kh4ekha.21aoa2h2a2ogakh4ehaea.20aoa6ogah5ehe2a.20aoa2oga2ogah5ehe2a.20ga3oga2ogah5eh2e2a.19a4ogo"
				  "3gah5ehe2a2.19a4g6m3h2e5a2.20m10lahe3ke2ah2.19m9ol3e4a3h2e.18ai2m3i3l3fe5a2h3o.18a2i6flfae4a2h3goa.4la.12oa6da3e3a2h3dga2.3l3a.11ag3c5ae2a3hehd3aea.2n2la.13agc2a8h3ad2ah2e.2n2la2.1"
				  "3k2a6g2ah2godah2e2a.onlo2.o2.10oha9d2goaeh3ealonlo2.o2.11oh4d2gad3a4ehe2aln2lfaoga.11o2ehd3aeada2e2loae2alnlokaog2ahk2hk2h.k.ho2ad2ahea2h3ean2la2l3khag3ahokhokhokhokhaoahe2ah3e2anl"
				  "okal3hea2gdaeh2eh3k2hk2hagdae2ahe2heal2khal4fad2a3e9h2eagd3a2h2ae2al2heal3f2a4.3a2.a2.a6gd4eh3ea2l3fa.l2fa2.13d2g3d5ehe3al3f2a.lf2a2.12ol2nonl5ef4a.l2fa2.f3a.13gdln3l5ef3a2.lf2a2.f"
				  "3a.13g2d4c4e5a2.f3a.3fa2.12g3d3c5e3ka2.2f3a.18j2adc6he3a2.4fa2.16j5da.ae5a3.23hnb4a.3a7.23h2on2b4.2og2a.25h3n2b4a3jaga.25h3b6aj5a.25ah2b2a4hnb3da.27a5h3on2b3.32h3n2b4a.31h3b5a3.30a"
				  "10.32a8.13" },
				{ 3, 39, 45, 23, 45,
				  ".19k5o2a.29k3h4o2aheh.24ehkh6g2ae4.22h2ae2hehehg2ae2a3.18a9e4d2a4.19ah9a7h2.20a2h6a3kh4ekha.19aoa2h2a2ogakh4ehaea.18aoa6ogah5ehe2a.18aoa2oga2ogah5ehe2a.18ga3oga2ogah5eh2e2a.17a4ogo"
				  "3gah5ehe2a2.17a4g6m3h2e5a2.18m10lahe3ke2ah2.17m9ol3e4a3h2e.16ai2m3i3l3fe5a2h3o.16a2i6flfae4a2h3goa.5la.9oa6da3e3a2h3dga2.4l3a.8ag3c5ae2a3hehd3aea.3n2la.10agc2a8h3ad2ah2ea.2n2la2.10"
				  "k2a6g2ah2godah2e2a.2onlo2.o2.7oha9d2goaeh3ea2lonlo2.o2.8oh4d2gad3a4ehe2a2ln2lfaoga.8o2ehd3aeada2e2.lae2a2lnlokaog2ahk2h.k.ho2ad2ahea2h3ealn2a3l3khag3ahokhokhokhaoahe2ah3e2alnlokal3"
				  "hea2gdaeh3kh2k2hagdae2ahe2heal3khal4fad2a3e6h2eagd3a2h2ae2al3heal3f2a4.3a2.a6gd4eh3ea2l4fa.l2fa2.10d2g3d5ehe3a.l3f2a.lf2a2.10l2nonl5ef4a.2l2fa2.f3a.11dln3l5ef3a2.2lf2a2.f3a.12d4c4e"
				  "5a2.2f3a.3fa2.12d3c5e3ka2.3f3a.19c6he3a2.5fa2.21ae5a3.29oga7.26j2ag4d2g3aja.23j4dgd2a2dgj5a.20hnb3dada2.ahnb3da.18h3onb4a.2h3on2b3.17h4n2b4a.2h3n2b4a.16h4b5a2.2h3b5a3.16a10.2a10.18"
				  "a8.4a8.7" },
				{ 3, 36, 45, 21, 45,
				  ".17k5o2a.26k3h4o2aheh.21ehkh6g2ae4.19h2ae2hehehg2ae2a3.15a9e4d2a4.16ah9a7h2.17a2h6a3kh4ekha.16aoa2h2a2ogakh4ehaea.15aoa6ogah5ehe2a.15aoa2oga2ogah5ehe2a.15ga3oga2ogah5eh2e2a.14a4ogo"
				  "3gah5ehe2a2.14a4g6m3h2e5a2.15m10lahe3ke2ah2.14m9ol3e4a3h2e.13ai2m3i3l3fe5a2h3o.13a2i6flfae4a2h3goa.13oa6da3e3a2h3dga2.13ag3c5ae2a3hehd3aea.3la.2la.5agc2a8h3ad2ah2e.2l3al3a.5k2a6g2a"
				  "h2godah2e2a.n2lan2la.5oha9d2goaeh3ea.n2la2nla2.5oh4d2gad3a4ehe2a.onla2nla2.5o2ehd3aeada2e2.2ae2alonlfanlfa.5ho2ad2ahea2h3ea.3a2ln2lfanlo2gahokhkhaoahe2ah3e2a.5lnlokalo3g2ahkhkhagda"
				  "e2ahe2hea.5l3khalg5aeheheagd3a2h2ae2a.5l3heala3gdae2a4gd4eh3ea2.5l4falad3a4dg3d5ehe3a.6l3f2alfa4.2l2nonl5ef4a.7l2fa2lfa2.4dln3l5ef3a2.7lf2a2f2a2.5d4c4e5a2.7f3af3a.6d3c5e3ka2.8f3af3"
				  "a.7c6he3a2.10fa2.fa2.8gae5a3.26oga8.25ajaga.ajaga.24j5aj5a.23hnb3danb3da.21h3on2b3on2b3.21h3n2b4anb4a.20h3b5a3b3a3.19a16.21a14.9" },
				{ 4, 41, 48, 24, 48,
				  ".32d.22j3.g4.9d2a.20nonj2n2jg4.5njda.17n2j2n2jnonj2ao2g.3n2dma.16nonj6nj3ag4.n2m3a.16jnj2djd2j4dajg4m4da.16j4dada2d3a2j2g4m3da.16ad3a2o3a4nj3g4m2dan2.15a4o6fanj4g3md2aj4.14ao4fo3fa"
				  "nj4g4a3j4d.13aoa2ofa2ofaj5dg3aj6da.12aoa2ofa2ofaj5dg4jdjdjdjd.12fa3ofa2ofaj5djg3ad7a.11a4ofo3faj5djc3an2a6.11a4f6m3j2d5a2j2o2.13f.2m10lajd3nd2aj3o2a.10o3f2m9ol3d4a3j2f3ad.9o3f2ah2m"
				  "3h3l3ed5a2j2bfaj2d.7f6ba2h6elead4a2d2jb2ajd2a.7f4ba.oa6ba3d3a2na3b2ad3a.7bfb3amaf3b5ad2a3j3.3a6.8aba2mn2.afb2a8j5.21hnom.2a6f2acj5.ml2a.6l3ag5.hmom.a9gcj3dloml2.4l7g5.2mn2.2ko2g4c2"
				  "aj3lmalea.3mo4l2ag5.2o2famonmag3c2djdl4ea.2lo6l2amg3ao3f2ahnmag2c3a3l3e2a.2o7l2amg4f5ahmhag3c2ao3l2ea.2lo8l2g5a3fba5b5ab3l3a.2lo3a2o3leag4ab3a2f2b7a3loml2.2o3akgao2leag3c2a4k2g7ca."
				  "2lm2lea.o3kog2o2leag3c2a.k4g5cg2c.2l2alea.o3g3co2lemg4ca.kgkg6cg2ca.l3e2a.o3g3co2e2mg3c2ak4g2kg2kcgkgc.ae3a.2o3agcao2leag2c3acak2agcacgac2aca.a4.2lo3a2o3e2agc3a2o7i6b3.7lo6f2e2gc4a"
				  "o8i6b4.7o5f2e2ac5a20.6eo2f4e2ac4a2.5a4fa.15ef4e2agmc3ag2.6of2a.15e2l3e2g2mc2a2gca.4aiafa.17e3ac5a2g2ca.3i5a.21a5o2c2a2.2ko2g2ba.23ac2o2a2.2gko4g3.32gk3o2g3c.31g4o2g2c2a.30a10.32a4o"
				  "2a2.13" },
				{ 4, 41, 47, 24, 47,
				  ".32d.22j3.g4.9d2a.20nonj2n2jg4.5njda.17n2j2n2jnonj2ao2g.3n2dma.16nonj6nj3ag4.n2m3a.16jnj2djd2j4dajg4m4da.16j4dada2d3a2j2g4m3da.16ad3a2o3a4nj3g4m2dan2.15a4o6fanj4g3md2aj4.14ao4fo3fa"
				  "nj4g4a3j4d.13aoa2ofa2ofaj5dg3aj6da.12aoa2ofa2ofaj5dg4jdjdjdjd.12fa3ofa2ofaj5djg3ad7a.11a4ofo3faj5djc3an2a6.11a4f6m3j2d5a2j2o2.16m10lajd3nd2aj3o2a.15m9ol3d4a3j2f3ad.14ah2m3h3l3ed5a2"
				  "j2bfaj2d.14a2h6elead4a2d2jb2ajd2a.7f.6oa6ba3d3a2na3b2ad3a.5o3f2.4af3b5ad2a3j3.3a6.5o3f2a.5afb2a8j5.12f6b.8a6f2acj5.11lf4baom.6a9gcj3d2m2la.4l3bfb3amnonm.5ko2g4c2aj3loal2.4mo3aba2g3"
				  "hmno3famonmag3c2djdlml2ea.2lo6l2amg3ao3f2ahnmag2c3a3l3e2a.2o7l2amg4f5ahmhag3c2ao2al2ea.2lo8l2g5a3fba5b5ab3l3a.2lo3a2o3leag4ab3a2f2b7a3loml2.2o3akgao2leag3c2a4k2g7ca.2lml2ea.o3kog2o"
				  "2leag3c2a.k4g5cg2c.2l2ae2a.o3g3co2lemg4ca.kgkg6cgc2a.ae3a.2o3g3co2e2mg3c2ak4g2kg2kcgkc2.3a2.3o3agcao2leag2c3acak2agcacgac2aca.7lo3a2o3e2agc3a2o7i6b2a.7lo6f2e2gc4ao8i6b3.8o5f2e2ac5a"
				  "19.7eo2f4e2ac4a2.of3ba3fof2a.12ef4e2agmc3a2f4ba2.2bf3aia.10e2l3e2g2mc2a2ibfb2a2.4bfi5a.10e3ac5a2g2baba2.5ako2g2ba.15a4o2g4a.6gko4g3.15g2k3o2g3c.6gk3o2g3c.14g5o2g2c2.6g4o2g2c2a.14a1"
				  "0.6a10.16a4oa3.8a4o2a2.6" },
				{ 4, 41, 48, 24, 48,
				  ".32d.22j3.g4.9d2a.20nonj2n2jg4.5njda.17n2j2n2jnonj2ao2g.3n2dma.16nonj6nj3ag4.n2m3a.16jnj2djd2j4dajg4m4da.16j4dada2d3a2j2g4m3da.16ad3a2o3a4nj3g4m2dan2.15a4o6fanj4g3md2aj4.14ao4fo3fa"
				  "nj4g4a3j4d.13aoa2ofa2ofaj5dg3aj6da.12aoa2ofa2ofaj5dg4jdjdjdjd.12fa3ofa2ofaj5djg3ad7a.11a4ofo3faj5djc3an2a6.11a4f6m3j2d5a2j2o2.13f.2m10lajd3nd2aj3o2a.10o3f2m9ol3d4a3j2f3ad.9o3f2ah2m"
				  "3h3l3ed5a2j2bfaj2d.7f6ba2h6elead4a2d2jb2ajd2a.7f4ba.oa6ba3d3a2na3b2ad3a.7bfb3amaf3b5ad2a3j3.3a6.8aba2mn2.afb2a8j5.21hnom.2a6f2acj5.11l3ag5.hmom.a9gcj3d2.8l7g5.2mn2.2ko2g4c2aj3da.7m"
				  "o4l2ag5.2o2famonmag3c2djd2m2la.3lo6l2amg3ao3f2ahnmag2c3a3lomlea.2o7l2amg4f5ahmhag3c2ao2l3e2a.lo8l2g5a3fba5b5ab2l5.2lo3a2o3leag4ab3a2f2b7a3lml2ea.o3akgao2leag3c2a4k2g7ca.2ae3a2.o3ko"
				  "g2o2leag3c2a.k4g5cg2c.4a2.3o3g3co2lemg4ca2kgkg6cg2ca.8o3g3co2e2mg3c2ak4g2kg2kcgkgc.8o3agcao2leag2c3acak2agcacgac2aca.7lo3a2o3e2agc3a2o7i6b3.7lo6f2e2gc4ao8i6b4.7o5f2e2ac5a20.6eo2f4e"
				  "2ac4a2ga.3f3a3.15ef4e2agmc3ag4.2of2a.17e2l3e2g2mc2a2g3ca2iafa.19e3ac5a2o2g2ci5a.24a4g2o2c2ko2g2ba.27ac2o2gko4g3.32gk3o2g3c.31g4o2g2c2a.30a10.32a4o2a2.15" },
				{ 4, 41, 47, 24, 47,
				  ".32d.22j3.g4.9d2a.20nonj2n2jg4.5njda.17n2j2n2jnonj2ao2g.3n2dma.16nonj6nj3ag4.n2m3a.16jnj2djd2j4dajg4m4da.16j4dada2d3a2j2g4m3da.16ad3a2o3a4nj3g4m2dan2.15a4o6fanj4g3md2aj4.14ao4fo3fa"
				  "nj4g4a3j4d.13aoa2ofa2ofaj5dg3aj6da.12aoa2ofa2ofaj5dg4jdjdjdjd.12fa3ofa2ofaj5djg3ad7a.11a4ofo3faj5djc3an2a6.11a4f6m3j2d5a2j2o2.16m10lajd3nd2aj3o2a.15m9ol3d4a3j2f3ad.14ah2m3h3l3ed5a2"
				  "j2bfaj2d.14a2h6elead4a2d2jb2ajd2a.7f.6oa6ba3d3a2na3b2ad3a.5o3f2.4af3b5ad2a3j3.3a6.5o3f2a.5afb2a8j5.12f6b.8a6f2acj5.11lf4baom.6a9gcj3d2m2la.4l3bfb3amnonm.5ko2g4c2aj3loal2.4mo3aba2g3"
				  "hmno3famonmag3c2djdlml2ea.2lo6l2amg3ao3f2ahnmag2c3a3l3e2a.2o7l2amg4f5ahmhag3c2ao2al2ea.2lo8l2g5a3fba5b5ab3l3a.2lo3a2o3leag4ab3a2f2b7a3loml2.2o3akgao2leag3c2a4k2g7ca.2lml2ea.o3kog2o"
				  "2leag3c2a.k4g5cg2c.2l2ae2a.o3g3co2lemg4ca.kgkg6cg3a.ae3a.2o3g3co2e2mg3c2ak4g2kg2kcgkgc.3a2.3o3agcao2leag2c3acak2agcacgac2ac2.7lo3a2o3e2agc3a2o7i6b3a.6lo6f2e2gc4ao8i6b4.7o5f2e2ac5a."
				  "a18.6eo2f4e2ac4a2.3ofaf2of2a.14ef4e2agmc3ai2af4b2f3aia.12e2l3e2g2mc2a2i3bfb2a2bfi5a.12e3ac5a2o2g2baba2.ako2g2ba.17a4ko3g4a.2gko4g3.19g2k3o2g3c.2gk3o2g3c.18g5o2g2c2.2g4o2g2c2a.18a10"
				  ".2a10.20a4oa3.4a4o2a2.8" },
				{ 4, 41, 47, 24, 47,
				  ".32d.22j3.g4.9d2a.20nonj2n2jg4.5njda.17n2j2n2jnonj2ao2g.3n2dma.16nonj6nj3ag4.n2m3a.16jnj2djd2j4dajg4m4da.16j4dada2d3a2j2g4m3da.16ad3a2o3a4nj3g4m2dan2.15a4o6fanj4g3md2aj4.14ao4fo3fa"
				  "nj4g4a3j4d.13aoa2ofa2ofaj5dg3aj6da.12aoa2ofa2ofaj5dg4jdjdjdjd.12fa3ofa2ofaj5djg3ad7a.11a4ofo3faj5djc3an2a6.11a4f6m3j2d5a2j2o2.16m10lajd3nd2aj3o2a.15m9ol3d4a3j2f3ad.14ah2m3h3l3ed5a2"
				  "j2bfaj2d.14a2h6elead4a2d2jb2ajd2a.14oa6ba3d3a2na3b2ad3a.14af3b5ad2a3j3.3a6.16afb2a8j5.27a6f2acj5.ml2a.6lflag5.6a9gcj3dloml2.4lo3f2lg5.7ko2g4c2aj3lmalea.3mo3f2a2g5.2o2famonmag3c2djd"
				  "l4ea.2lf6bo4n3o3f2ahnmag2c3a3l3e2a.2o2f4bahm6f5ahmhag3c2ao3l2ea.2lo2bfb3al2g5a3fba5b5ab3l3a.2lo3aba2oleag4ab3a2f2b7a3loml2.2o3akgao2leag3c2a4k2g7ca.2lm2lea.o3kog2o2leag3c2a.k4g5cg2"
				  "c.2l2alea.o3g3co2lemg4ca.kgkg6cg2ca.l3e2a.o3g3co2e2mg3c2ak4g2kg2kcgkgc.ae3a.2o3agcao2leag2c3acak2agcacgac2aca.a4.2lo3a2o3e2agc3a2o7i6b3.7lo6f2e2gc4ao8i6b4.7o5f2e2ac5a20.6eo2f4e2ac4"
				  "a2.3of2a.2of2a.13ef4e2agmc3a.3aiafa.aiafa.13e2l3e2g2mc2a2.2i5ai5a.15e3ac5a2.2ko2g2bao2g2ba.20a4.2gko4g3o3g3.26gk3o2g3co2g3c.25g4o2g2c2aog2c2a.24a16.26a4o2a4o2a2.11" },
				{ 5, 45, 45, 29, 45,
				  ".20k3.3n.35kmo2mk4.ln6.28km4k3hl9n.26k8hl2nl8.24k11l11.23a2o7an2l10i.22ao8ganl2nl8a.21ao4go3ganl11i.21aoa2oga2ogal4nl8i.20aoa2oga2ogal4nl8oa.19ga3oga2ogal4nl6eg2o.19a4ogo3gal10e3a3"
				  ".18a4g6l4ilnl2e4a2la.19l10kailinle3a2l2i2.19l9ok3i3e3a2l4ia.15e.2ai2l3i3k3fi3e2hl2hl2hia.10e2gmo2g.2a2i6fkfai3kak2lk2lh2a.5e2mgomgjge2d.3oa6ea3i2a2k8ha.eg2mog3e2o2ja.5ag3d5a5.k8h2."
				  "g3e2o2gajo2je.7agd2a8o.k7h2a.d.2o3g2aj2ea.10ago2g4ao.k7h2a.4g5a2ea2.10b4ab3ahak7h2a.4a3gealn2lonlan.5bobc2ob2ch2.k6h2a.4ae3a2il2in2lonlonl.b3c2b3ch2a.k5h2a.5a7ial2il3n2lonlackc3h3a"
				  ".k5h2a.14a3i3l2in2lage4d3a.2k4h2a.18a3ial2iage4d3a.3ak2h2a.23a4k7ha.5ah2a.23m4k5hkh2.7a2.19oga.mkmk6hk2ha.27g3m4k2mk2mhkmkh.27g2ekam2ahkakhahkaka.25g3m8k6f3.25j2m9k6f4.22j5a19.20km"
				  "k4a.5a4ga.26m2om2k4.6og2a.25k2m3k4ha.4ajaga.25k9ha.3j5a.25ahk3h4a2.2m2k3ea.27ah4a2.2kmo2m2k3.36km4k4h.35k8h2a.34a10.36a8.12" },
				{ 5, 46, 44, 29, 44,
				  ".20k3.3n.36kmo2mk4.ln6.29km4k3hl9n.27k8hl2nl8.25k11l11.24a2o7an2l11.23ao8ganl2nl8i.22ao4go3ganl12a.21aoa2oga2ogal4nl8i.21aoa2oga2ogal4nl8o2.20ga3oga2ogal12egoa.19a4ogo3gal5nl4e3ga2"
				  ".19a4g6l4ilnl3e3a2li.20l10kaili2l2e3a2l2ia.19l9ok3i3e4al4ia.16e2.ai2l3i3k3fi3e2halhl2hli.8e3mgomo2g.2a2i6fkfai3a2k2lk2lkhia.eg2mo2mog2o2je2d.3oa6ea3i2a2k8h2a.g4eo2gajo2je.5ag3d5a5."
				  "2k8ha.d2.2o3g2j4ea.6agd2a8o.k8h2.5g5ae3a.10ago2g4ao.2k7h2a.4a3geala2ln2l.7b4ab3aha.k7h2a.4ae3a2il3onlonl.4bobc2ob2ch2.2k6h2a.5a6i3l3n2lonl.b3c2b3ch2a.2k5h2a.12a2i3l2in2lonlackc3h3a"
				  ".2k5h2a.15a3ial2in2lage4d3a.3k4h2a.20aial2iage4d3a.4hk2h2a.23a4k7ha.5a2h2a.23m4k5hkh2.8a2.23mkmk6hk2ha.31m4k2mk2mhkmh2.30hkam2ahkakhahkaha.28m9k6f2a.28m9k6f3.29a18.30og3ea3gog2a.29"
				  "j2ag4ea2.2eg3aja.26j4ege2a2.4egj5a.23m2k3eaea2.5am2k3ea.21kmo2mk4a.6kmo2m2k3.20k2m4k4h.6km4k4h.19k9h2.6k8h2a.19a10.6a10.21a8.8a8.6" },
				{ 5, 45, 45, 29, 45,
				  ".20k3.3n.35kmo2mk4.ln6.28km4k3hl9n.26k8hl2nl8.24k11l11.23a2o7an2l10i.22ao8ganl2nl8a.21ao4go3ganl11i.21aoa2oga2ogal4nl8i.20aoa2oga2ogal4nl8oa.19ga3oga2ogal4nl6eg2o.19a4ogo3gal10e3a3"
				  ".18a4g6l4ilnl2e4a2la.19l10kailinle3a2l2i2.19l9ok3i3e3a2l4ia.15e.2ai2l3i3k3fi3e2hl2hl2hia.10e2gmo2g.2a2i6fkfai3kak2lk2lh2a.5e2mgomgjge2d.3oa6ea3i2a2k8ha.eg2mog3e2o2ja.5ag3d5a5.k8h2."
				  "g3e2o2gajo2je.7agd2a8o.k7h2a.d.2o3g2aj2ea.10ago2g4ao.k7h2a.4g5a2ea2.10b4ab3ahak7h2a.4a3gealn2lonlan.5bobc2ob2ch2.k6h2a.4ae3a2il2in2lonlonl.b3c2b3ch2a.k5h2a.5a7ial2il3n2lonlackc3h3a"
				  ".k5h2a.14a3i3l2in2lage4d3a.2k4h2a.18a3ial2iage4d3a.3ak2h2a.23a4k7ha.5ah2a.23m4k5hkh2.7a2.21ogmkmk6hk2ha.29gm4k2mk2mhkmkh.29gkam2ahkakhahkaka.27gm8k6f3.27m9k6f4.24j3a19.22kmk4a.3g3a"
				  "3.28m2om2k4.2og2a.29k2m3k4ha2jaga.29k9hj5a.29ahk3h4m2k3ea.31ah4kmo2m2k3.36km4k4h.35k8h2a.34a10.36a8.14" },
				{ 5, 44, 44, 29, 44,
				  ".20k3.3n.34kmo2mk4.ln6.27km4k3hl9n.25k8hl2nl8.23k11l11.22a2o7an2l10i.21ao8ganl2nl7ia.20ao4go3ganl11i.20aoa2oga2ogal4nl8a.19aoa2oga2ogal4nl7go.19ga3oga2ogal4nl6egoa.18a4ogo3gal9e4a2"
				  ".18a4g6l4ilnl2e4ai2.19l10kailinle3a2l2ia.18l9ok3i2e4al4ia.15e2.ai2l3i3k3fi3eahl2hl2ha.7e3mgomo2g.2a2i6fkfai3klk2lk2lh2.eg2mo2mog2o2je2d.3oa6ea3i2ak8h2ag4eo2gajo2je.5ag3d5a5.k7h2ad2"
				  ".2o3g2j4ea.6agd2a8ok7h2a.4g5ae3a.10ago2g4aok7h2a.4a3geala2ln2l.7b4ab3ahak6h2a.4ae3a2il3onlonl.4bobc2ob2ch2k6h2a.5a6i3l3n2lonl.b3c2b3ch2ak5h2a.12a2i3l2in2lonlackc3h3a.k4h2a.15a3ial2"
				  "in2lage4d3a.2k3h2a.20aial2iage4d3a.3k2h2a.23a4k7ha.4ah2a.23m4k5hk2h.6a2.23mkmk6hk2ha.29m4k2mk2mhkmkh.29kam2ahkakhahkakh.27m8k6f3a.26m8k6f4.27a18.29ogag2og2a.31j2ag4e2g3aja.28j4ege2"
				  "a2egj5a.25m2k3eaea2.am2k3ea.23kmo2mk4a.2kmo2m2k3.22k2m4k4h.2km4k4h.21k9h2.2k8h2a.21a10.2a10.23a8.4a8.6" },
				{ 5, 45, 44, 29, 44,
				  ".20k3.3n.35kmo2mk4.ln6.28km4k3hl9n.26k8hl2nl8.24k11l11.23a2o7an2l10i.22ao8ganl2nl8a.21ao4go3ganl11i.21aoa2oga2ogal4nl8i.20aoa2oga2ogal4nl8oa.19ga3oga2ogal4nl6eg2o.19a4ogo3gal10e3a3"
				  ".18a4g6l4ilnl2e4a2la.2e2.15l10kailinle3a2l2i2.2go2mo3gae.7l9ok3i3e3a2l4ia.de3o3g2ao2jg2e.ai2l3i3k3fi3e2hl2hl2hia.5g5jo2jeg2.2a2i6fkfai3kak2lk2lh2a.5a3gej4ead.3oa6ea3i2a2k8ha.5ae3a2"
				  "e3al.4ag3d5a5.k8h2.6a4ila2onl.5agd2a8o.k7h2a.10i3nl2ola.5ago2g4ao.k7h2a.11a2li2nlinl.3b4ab3ahak7h2a.13a2l2ionlnl.bobc2ob2ch2.k6h2a.16ial2ionlb3c2b3ch2a.k5h2a.18i2lnlinlackc3h3a.k5h"
				  "2a.19a2lin2lage4d3a.2k4h2a.21a2l2iage4d3a.3ak2h2a.23a4k7ha.5ah2a.23m4k5hkh2.7a2.23mkmk6hk2ha.30m4k2mk2mhkmkh.30kam2ahkakhahkaka.28m8k6f3.27m9k6f4.27a19.30og2a.2og2a.34ajaga.ajaga.3"
				  "3j5aj5a.32m2k3eamk3ea.30kmo2m2k3om2k3.30km4k4hmk4h.29k8h2ak3h2a.28a16.30a14.10" },
				{ 6, 39, 50, 28, 50,
				  ".17j5.33jmomj3.32jm3j2fa.31j5fja.31j4fjfa.31fjfjf3ab2.28b2f5ab2a2c3.2j5.17icba4b2a2c4bjmomj3.15icbcbcb3a2ic5jm3j2fa.14cb7a2c3ic3j5fja.13cb3a6oai3c3j4fjfa.12cb3a2o6hai2cbcfjfjf3a.13"
				  "b2a2o3ho3hacic2b2f5ab.14a2oa2oha2ohacicb2aba4.17aoa2oha2ohacic2bac2b2a.17aoa2oha2ohai2cb2acb2a2.17ah9nic3bab3a2.18n10ic2b2aib2a.19n9oic3baba4.18ak2n3k3mic2b2ab2a3.19a2k7icbcbaba2co"
				  ".20oa6eibcb2a3e2oa.14oh.3ah3d4bcb2a3e3ha.13hod.5ahd2a2cb2a3e3a3.12lod.9a3b2a2haea2cba.11o2la.9a9gc2b2a.10lo2lg.10omjl5gac2ba.9hil2ga.9om2jal3g3cb2a.8hohaga2.9oj2fal4g2ab2a.7o2hal.2"
				  "ln.l2aolnolna2l4g3a.a2.6o3h2anlolkolnl2nl2naic4b3a.8dh5ankn2kn2kn2kn2kaic4b3a.6h2ia3heakak2ak2a2ka5l7ga.4h2o2hae3a7.a.4o4l5gl2g.5o2h2da4.8oca.ololil4gilga.5h2d2.12c3o4liol2ogiolg.7"
				  "d.13c2icao2i2calgi2calg.19c3ici5c4i2cb3a.18l2i2c2i4c3i3c2b3.16l5ic2ai3c2ai3c2a4.14cic4a.5a4ca.20i2oi2c4.6oc2a.19c2i3c4ba.4alaca.19c9ba.3l5a.19abc3b4a2.2i2c3ga.21ab4a2.2cio2i2c3.30c"
				  "i4c4b.29c8b2a.28a10.30a8.7" },
				{ 6, 41, 49, 28, 49,
				  ".17j5.35jmomj3.34jm3j2fa.33j5fja.33j4fjfa.33fjfjf3ab2.30b2f5ab2a2c3.2j5.19icba4b2a2c4bjmomj3.17icbcbcb3a2ic5jm3j2fa.16cb7a2c3ic3j5fja.15cb3a6oai3c3j4fjfa.14cb3a2o6hai2cbcfjfjf3a.15"
				  "b2a2o3ho3hacic2b2f5ab.16a2oa2oha2ohacicb2aba4.19aoa2oha2ohacic2bac2b2a.19aoa2oha2ohai2cb2acb2a2.19ah9nic3bab3a2.20n10ic2b2aib2a.21n9oic3baba4.20ak2n3k3mic2b2ab2a3.21a2k7icbcbaba2co"
				  ".22oa6eibcb2a3e2oa.16oh.3ah3d4bcb2a3e3ha.15ohd.5ahd2a2cb2a3e3a3.13o2ld.9a3b2a2haea2cba.12lo2lg.9a9gc2b2a.12l4g.10omjl5gac2ba.11ohlg2a.9om2jal3g3cb2a.9oh2da4.9oj2fal4g2ab2a.8o3h2anl"
				  "onaolnolnolna2l4g3a.a2.8hoh3anklnkln2l2nl2naic4b3a.8h2ih4eakn2k2n2kn2kn2kaic4b3a.6h2o2ha3e2a3ka12l7ga.7o2h2daea2.12o4l5glg2.8h2d2.16olol6gl2ga.8hd.16o4icol2oicolg.9d.15clao2iclalgi"
				  "claga.23ici5cic2i2c2b3.22i2c2i4c4i2c2b3a.22ic2ai3c2ai3c2a4.25oc4a3coc2a.24l2ac5a2.2c4ala.21l4gc3a2.4c2l5a.18i2c3gaca2.5ai2c3ga.16cio2ic4a.6cio2i2c3.15c2i4c4b.6ci4c4b.14c9b2.6c8b2a."
				  "14a10.6a10.16a8.8a8.2" },
				{ 6, 39, 50, 28, 50,
				  ".17j5.33jmomj3.32jm3j2fa.31j5fja.31j4fjfa.31fjfjf3ab2.28b2f5ab2a2c3.2j5.17icba4b2a2c4bjmomj3.15icbcbcb3a2ic5jm3j2fa.14cb7a2c3ic3j5fja.13cb3a6oai3c3j4fjfa.12cb3a2o6hai2cbcfjfjf3a.13"
				  "b2a2o3ho3hacic2b2f5ab.14a2oa2oha2ohacicb2aba4.17aoa2oha2ohacic2bac2b2a.17aoa2oha2ohai2cb2acb2a2.17ah9nic3bab3a2.18n10ic2b2aib2a.19n9oic3baba4.18ak2n3k3mic2b2ab2a3.19a2k7icbcbaba2co"
				  ".20oa6eibcb2a3e2oa.14oh.3ah3d4bcb2a3e3ha.13hod.5ahd2a2cb2a3e3a3.12lod.9a3b2a2haea2cba.11o2la.9a9gc2b2a.10lo2lg.10omjl5gac2ba.9hil2ga.9om2jal3g3cb2a.8hohaga2.9oj2fal4g2ab2a.7o2hal.2"
				  "ln.l2aolnolna2l4g3a.a2.6o3h2anlolkolnl2nl2naic4b3a.8dh5ankn2kn2kn2kn2kaic4b3a.6h2ia3heakak2ak2a2ka5l7ga.4h2o2hae3a7.a.4o4l5gl2g.5o2h2da4.10ocololil4gilga.5h2d2.14co4liol2ogiolg.7d."
				  "15icao2i2calgi2calg.21cici5c4i2cb3a.20i2c2i4c3i3c2b3.18l3ic2ai3c2ai3c2a4.16cic4a.3c3a3.22i2oi2c4.2oc2a.23c2i3c4ba2laca.23c9bl5a.23abc3b4i2c3ga.25ab4cio2i2c3.30ci4c4b.29c8b2a.28a10."
				  "30a8.9" },
				{ 6, 40, 49, 28, 49,
				  ".17j5.34jmomj3.33jm3j2fa.32j5fja.32j4fjfa.32fjfjf3ab2.29b2f5ab2a2c3.2j5.18icba4b2a2c4bjmomj3.16icbcbcb3a2ic5jm3j2fa.15cb7a2c3ic3j5fja.14cb3a6oai3c3j4fjfa.13cb3a2o6hai2cbcfjfjf3a.14"
				  "b2a2o3ho3hacic2b2f5ab.15a2oa2oha2ohacicb2aba4.18aoa2oha2ohacic2bac2b2a.18aoa2oha2ohai2cb2acb2a2.18ah9nic3bab3a2.19n10ic2b2aib2a.20n9oic3baba4.19ak2n3k3mic2b2ab2a3.20a2k7icbcbaba2co"
				  ".21oa6eibcb2a3e2oa.15oh.3ah3d4bcb2a3e3ha.14ohd.5ahd2a2cb2a3e3a3.12o2ld.9a3b2a2haea2cba.11lo2lg.9a9gc2b2a.11l4g.10omjl5gac2ba.10ohlg2a.9om2jal3g3cb2a.8oh2da4.9oj2fal4g2ab2a.7o3h2anl"
				  "onaolnolnolna2l4g3a.a2.7hoh3anklnkln2l2nl2naic4b3a.7h2ih4eakn2k2n2kn2kn2kaic4b3a.5h2o2ha3e2a3ka12l7ga.6o2h2daea2.12o4l5gl2g.7h2d2.16olol6gl3a.7hd.16io3li2l2ogi2l2.8d.16iao2ai2algai"
				  "2alg.23i2ci5c4i2cb3.22i2ci5c3i3cb4.22ic2ai3c2ai3c2a4.24ocac2oc2a.27l2ac9ala.24l4gc3a2c2l5a.21i2c3gaca2.ai2c3ga.19cio2ic4a.2cio2i2c3.18c2i4c4b.2ci4c4b.17c9b2.2c8b2a.17a10.2a10.19a8."
				  "4a8.3" },
				{ 6, 38, 49, 27, 49,
				  ".16j5.32jmomj3.31jm3j2fa.30j5fja.30j4fjfa.30fjfjf3ab2.27b2f5ab2a2c3.2j5.16icba4b2a2c4bjmomj3.14icbcbcb3a2ic5jm3j2fa.13cb7a2c3ic3j5fja.12cb3a6oai3c3j4fjfa.11cb3a2o6hai2cbcfjfjf3a.12"
				  "b2a2o3ho3hacic2b2f5ab.13a2oa2oha2ohacicb2aba4.16aoa2oha2ohacic2bac2b2a.16aoa2oha2ohai2cb2acb2a2.16ah9nic3bab3a2.17n10ic2b2aib2a.18n9oic3baba4.17ak2n3k3mic2b2ab2a3.18a2k7icbcbaba2co"
				  ".19oa6eibcb2a3e2oa.11odoh.3ah3d4bcb2a3e3ha.10o2la2.5ahd2a2cb2a3e3a3.6o2hlo2lg.9a3b2a2haea2cba.5o3h2l2ga.9a9gc2b2a.h3ihoh3a4n.9omjl5gac2ba.2o2h5eankolnl2a.4om2jal3g3cb2a.2h2da3e2akn"
				  "3kolnoln.oj2fal4g2ab2a.3d2.a7k2n3kl2nolna2l4g3a.a2.3da.8a3k2an2kl2naic4b3a.20a.akan2kaic4b3a.25a4l7ga.25o4l5gl2g.25ololil4gilga.23o4liol2ogiolg.22icao2i2calgi2calg.21ici5c4i2cb3a.1"
				  "9i2c2i4c3i3c2b3.20ic2ai3c2ai3c2a4.23oc2a.2oc2a.27alaca.alaca.26l5al5a.25i2c3gaic3ga.23cio2i2c3oi2c3.23ci4c4bic4b.22c8b2ac3b2a.21a16.23a14.5" },
				{ 7, 48, 50, 25, 50,
				  ".43b.32b.12cb.a.30b2a.9hciba.30hcba.6h3ciba2.29h2bia.3o2ahc2ib2a.26hc.h2ci2ah3o2ac2i2ba2.23c5bci3bac3h3ai2ba2.22c2h3c2b2i3bac4hi3b2a.20a9hca6c4i3aba2.7n.11ai9h2c4bc4i3da3.8n.11a2i6"
				  "a3hc4bhcai3d2a2.9n.nl.8aoa2i2a2ohaic4bcabab2a3.10n.n2l.7aoa6ohai2c3bcb2aba2.12n.o2nl.6aoa2oha2ohai4cbcb2a3.10b2.n2o3n2.5ha3oha2ohai5bc2b2a.6hbcbiba2n5o2nl.3a4oho3hac5bcb2a2ho2ah2bc"
				  "i2ba2.nl3n4onl.a4h6m3c2b5a2c2o2abi3a3.2nl5gl2n2onlm9lacb3hb2ac3hi4ba2.4ng2.7gln2m8ol3b4a3i6ba3.18aj2m3j3l3gb5a2i4da3.7ngno3n8a2j6glgab4a2b4a4.8ngl12.oa6da3b3a2b2a4.11ng.13ah3c5ab2a"
				  "7.14ngo2ha.11ahc2a8co2a.15no3h2aln6.6a6h2ai2oach2.12nh5al2hcl3.4o2a9i5c2bc.11a3hdal2hcohchc.3o5h2c2bcai6b3.9ad3a2g2cbhc2oc2oco5h2c2bc2a2b4a4.9a6b2c2b2c2bhcbhcaod2hcbc3a5nl2a.16a.a2"
				  "b3c3h2caod3cbchca2.2lonl2.21a3b2c2bahd3cbc2aba.2lnalga.24a5hd4bc2b2a.2l4ga.24dh5d4bc3ba3l3g2a.24d2h3d5bcb3ao3l2ga.22ocai2joji5be4ad3l3a.22c3aij3i5be3a4lonl2.22c2bac3ac4b5a2.2ln2lga"
				  ".20c3bac3aoc2ab3ha2.3l2alga.20k2abab3ac3ab3a2.4l3g2a.18k5fa.a3bcbaba3.5ag3a.18iok4a.5a7.7a4.17i2o3k4.6oc2a.28i3o2k4fa.4akaca.28i3k6fa.3k5a.28ai2k2f4a2.2iok3fa.30af4a2.2i3o3k3.39i3o"
				  "2k4f.38i3k5f2a.37a10.39a8.19" },
				{ 7, 51, 49, 28, 49,
				  ".46b.35b.12cb.a.33b2a.9hciba.33hcba.6h3ciba2.32h2bia.3o2ahc2ib2a.29hc.h2ci2ah3o2ac2i2ba2.26c5bci3bac3h3ai2ba2.25c2h3c2b2i3bac4hi3b2a.23a9hca6c4i3aba2.10n.11ai9h2c4bc4i3da3.11n.11a2"
				  "i6a3hc4bhcai3d2a2.12n.nl.8aoa2i2a2ohaic4bcabab2a3.13n.n2l.7aoa6ohai2c3bcb2aba2.15n.o2nl.6aoa2oha2ohai4cbcb2a3.10b2.4n2o3n2.5ha3oha2ohai5bc2b2a.6hbcbiba2.3n5o2nl.3a4oho3hac5bcb2a2ho"
				  "2ah2bci2ba2.4nl3n4onl.a4h6m3c2b5a2c2o2abi3a3.5nl5gl2n2onlm9lacb3hb2ac3hi4ba2.7ng2.7gln2m8ol3b4a3i6ba3.21aj2m3j3l3gb5a2i4da3.7ngn4o3n8a2j6glgab4a2b4a4.8ngl15.oa6da3b3a2b2a4.11ng.16a"
				  "h3c5ab2a7.14ngo2h2.14ahc2a8co2a.15nho2h2al2n8.6a6h2ai2oach2.12nh5dal2ch2l4.4o2a9i5c2bc.11ha3da2lgcohcohah.4o5h2c2bcai6b3.9ad4alg2bhc2h2cohchco5h2c2bc2a2b4a4.9a7bacb2c2bhcbocbhcaod2"
				  "hcbc3a6.21a3b3cbc3h2caod3cbchca2.3n2la.24a3b2c2bahd3cbc2aba.2loal2.27a6hd4bc2b2a.2lnl2ga.27dh5d4bc3ba3l3g2a.27d2h3d5bcb3ao2al2ga.28i2joji5be4ad3l3a.28dij3i5be3a4lonl2.29d4c4b5a2.2l"
				  "nl2ga.28d3c5b3ha2.3l2ag2a.29c7b3a2.4ag3a.31cab5a3.7a2.30oc3a7ca.34k2ac4ba2.2bc3aka.31k4fcb2a2.4bck5a.28iok3faba2.5aiok3fa.26i3o2k4a.6i3o3k3.25i4o2k4f.6i3o2k4f.24i4k5f2.6i3k5f2a.24a"
				  "10.6a10.26a8.8a8.12" },
				{ 7, 48, 50, 25, 50,
				  ".43b.32b.12cb.a.30b2a.9hciba.30hcba.6h3ciba2.29h2bia.3o2ahc2ib2a.26hc.h2ci2ah3o2ac2i2ba2.23c5bci3bac3h3ai2ba2.22c2h3c2b2i3bac4hi3b2a.20a9hca6c4i3aba2.7n.11ai9h2c4bc4i3da3.8n.11a2i6"
				  "a3hc4bhcai3d2a2.9n.nl.8aoa2i2a2ohaic4bcabab2a3.10n.n2l.7aoa6ohai2c3bcb2aba2.12n.o2nl.6aoa2oha2ohai4cbcb2a3.10b2.n2o3n2.5ha3oha2ohai5bc2b2a.6hbcbiba2n5o2nl.3a4oho3hac5bcb2a2ho2ah2bc"
				  "i2ba2.nl3n4onl.a4h6m3c2b5a2c2o2abi3a3.2nl5gl2n2onlm9lacb3hb2ac3hi4ba2.4ng2.7gln2m8ol3b4a3i6ba3.18aj2m3j3l3gb5a2i4da3.7ngno3n8a2j6glgab4a2b4a4.8ngl12.oa6da3b3a2b2a4.11ng.13ah3c5ab2a"
				  "7.14ngo2ha.11ahc2a8co2a.15no3h2aln6.6a6h2ai2oach2.12nh5al2hcl3.4o2a9i5c2bc.11a3hdal2hcohchc.3o5h2c2bcai6b3.9ad3a2g2cbhc2oc2oco5h2c2bc2a2b4a4.9a6b2c2b2c2bhcbhcaod2hcbc3a6.19a.a2b3c3"
				  "h2caod3cbchca2.28a3b2c2bahd3cbc2aba.32a5hd4bc2b2a.3n2la.25dh5d4bc3ba3lonlga.24d2h3d5bcb3ao2l3g2a.23oi2joji5be4ad2l5.24cdij3i5be3a4lnl2ga.23c2d4c4b5a2.2ag3a2.22c3d3c5b3ha2.5a2.24k2a"
				  "bc7b3a2.30k5fa.ab5a3.30iok4a.3a7.30i2o3k4.2oc2a.32i3o2k4fa2kaca.32i3k6fk5a.32ai2k2f4iok3fa.34af4i3o3k3.39i3o2k4f.38i3k5f2a.37a10.39a8.21" },
				{ 7, 51, 49, 28, 49,
				  ".46b.35b.12cb.a.33b2a.9hciba.33hcba.6h3ciba2.32h2bia.3o2ahc2ib2a.29hc.h2ci2ah3o2ac2i2ba2.26c5bci3bac3h3ai2ba2.25c2h3c2b2i3bac4hi3b2a.23a9hca6c4i3aba2.10n.11ai9h2c4bc4i3da3.11n.11a2"
				  "i6a3hc4bhcai3d2a2.12n.nl.8aoa2i2a2ohaic4bcabab2a3.13n.n2l.7aoa6ohai2c3bcb2aba2.15n.o2nl.6aoa2oha2ohai4cbcb2a3.10b2.4n2o3n2.5ha3oha2ohai5bc2b2a.6hbcbiba2.3n5o2nl.3a4oho3hac5bcb2a2ho"
				  "2ah2bci2ba2.4nl3n4onl.a4h6m3c2b5a2c2o2abi3a3.5nl5gl2n2onlm9lacb3hb2ac3hi4ba2.7ng2.7gln2m8ol3b4a3i6ba3.21aj2m3j3l3gb5a2i4da3.7ngn4o3n8a2j6glgab4a2b4a4.8ngl15.oa6da3b3a2b2a4.11ng.16a"
				  "h3c5ab2a7.14ngo2h2.14ahc2a8co2a.15nho2h2al2n8.6a6h2ai2oach2.12nh5dal2ch2l4.4o2a9i5c2bc.11ha3da2lgcohcohah.4o5h2c2bcai6b3.9ad4alg2bhc2h2cohchco5h2c2bc2a2b4a4.9a7bacb2c2bhcbocbhcaod2"
				  "hcbc3a6.21a3b3cbc3h2caod3cbchca2.3n2la.24a3b2c2bahd3cbc2aba.2loal2.27a6hd4bc2b2a.2lnl2ga.27dh5d4bc3ba3l3g2a.27d2h3d5bcb3ao2al2ga.28i2joji5be4ad3l3a.28dij3i5be3a4lonl2.29d4c4b5a2.2l"
				  "nl2ga.28d3c5b3ha2.3l2ag2a.29c7b3a2.4ag3a.32ab5a3.7a2.32oca7.38k2ac4b2c3aka.35k4fcb2a2bck5a.32iok3faba2.aiok3fa.30i3o2k4a.2i3o3k3.29i4o2k4f.2i3o2k4f.28i4k5f2.2i3k5f2a.28a10.2a10.30a"
				  "8.4a8.14" },
				{ 7, 53, 49, 30, 49,
				  ".48b.37b.12cb.a.35b2a.9hciba.35hcba.6h3ciba2.34h2bia.3o2ahc2ib2a.31hc.h2ci2ah3o2ac2i2ba2.28c5bci3bac3h3ai2ba2.27c2h3c2b2i3bac4hi3b2a.25a9hca6c4i3aba2.12n.11ai9h2c4bc4i3da3.13n.11a2"
				  "i6a3hc4bhcai3d2a2.14n.nl.8aoa2i2a2ohaic4bcabab2a3.15n.n2l.7aoa6ohai2c3bcb2aba2.17n.o2nl.6aoa2oha2ohai4cbcb2a3.10b2.6n2o3n2.5ha3oha2ohai5bc2b2a.6hbcbiba2.5n5o2nl.3a4oho3hac5bcb2a2ho"
				  "2ah2bci2ba2.6nl3n4onl.a4h6m3c2b5a2c2o2abi3a3.7nl5gl2n2onlm9lacb3hb2ac3hi4ba2.9ng2.7gln2m8ol3b4a3i6ba3.23aj2m3j3l3gb5a2i4da3.7n8o3n8a2j6glgab4a2b4a4.8l19.oa6da3b3a2b2a4.31ah3c5ab2a7"
				  ".14o2h2a.17ahc2a8co2a.15o3h2al2o3n8.6a6h2ai2oach2.12h5al3chcl7.4o2a9i5c2bc.10a3d2al3cohbocahc.6o5h2c2bcai6b3.8d4a2lg2bc2bhcbocboch2co5h2c2bc2a2b4a4.8a9b3cbc3bhcbocohcaod2hcbc3a5nl2"
				  "a.18a.a3b3cbc3h2caod3cbchca2.2lonl2.23a2.a2b3c2bahd3cbc2aba.2lnalga.28a6hd4bc2b2a.2l4ga.29dh5d4bc3ba3l3g2a.29d2h3d5bcb3ao3l2ga.30i2joji5be4ad3l3a.30dij3i5be3a4lonl2.31d4c4b5a2.2ln2"
				  "lga.30d3c5b3ha2.3l2alga.31c7b3a2.4l3g2a.32cab5a3.5ag3a.33oca8.6a4.32akaca.akaca.41k5ak5a.40iok3faok3fa.38i3o3k3o3k3.38i3o2k4fok4f.37i3k5f2ak3f2a.36a16.38a14.17" },
				{ 8, 54, 51, 29, 51,
				  ".14o.54i.22f.30oi.19fifa.28koi2.17oif2a.29ki3.14o3fk2a.29k3i2.2o.9o2ik3a.29o7fo7.o3k5a.29o7fo9k6fa.29o7fo8k7a2.28o4mo3fo8fk5fa.29o3ma9o4iak4fa.29om2ab9o4i2fakf2a.29m3ab9aoioi2fia4."
				  "29m3a11i5fif2a.30m3aoa2oia2oiai5fif2a.30m3ia3oia2oiai5fi2f2a.3g12.14m3a4oia2oiai5fif2a2.3j8g4a.14m2a4i6m3i2f5a2.2d2j3g7a.15h2m11laof3of2a.2gd3g9a.16h2m9ol3io2fa3.gd2gdg8a.18hah2m3h"
				  "3l3hi2fifiagjd2g2dg6a2.17k4ah7lhai2f6gdg3dg7.16o4i.oa6fa3i2fa6dg4dg6a.13n2li4.ai3e5afi3fg5dg4d2g5a.13n2h.7aie2a3f3ifiag3d2g5dg5a.13n2h.10a8f3g3d2g5a3g3a.13oah.8k2a12g2dg6a.a5.2n9.l"
				  "onh.8o2k4ok2eceag3dg6a.4a2.3a7h.lo3ia.5k11ce2ag2a2g4a2.9n2o2nl2h.lo3i2aeoieoeoieak5ce3a3.a2g2a.10lno2nl2h.li5aeie2iecieak4eceiea2.3a4.11lnon2lh.na3ifacec2ece2cak3fece2aca.5a2.11lno"
				  "2nl.2naf3a12k2f3ce2c2a.19lnonl4oa4.6fik4f4ce3ca.20nonln2l3h.8f2ik3f4cec3a.20lon3l3ha.5oiaf4kf4ec5a.21l7ha.5i3af6e3c4a2.21l5h3a.5i2fai3ae4c5a2.21ah6a.5i3fai3aoi2ac3ia2.24a5.6o2afaf3"
				  "ai3ac3a2.34o5fa.a3fifaca3.34ioi4a.5a7.34o5i4.6oi2a.34i2o3i4fa.4aoaia.34i9fa.3o5a.34afi3f4a2.2o2i3fa.36af4a2.2io5i3.45io4i4f.44i8f2a.43a10.45a8.21" },
				{ 8, 54, 50, 29, 50,
				  ".14o.54i.22f.30oi.19fifa.28koi2.17oif2a.29ki3.14o3fk2a.29k3i2.2o.9o2ik3a.29o7fo7.o3k5a.29o7fo9k6fa.29o7fo8k7a2.28o4mo3fo8fk5fa.29o3ma9o4iak4fa.29om2ab9o4i2fakf2a.29m3ab9aoioi2fia4."
				  "29m3a11i5fif2a.30m3aoa2oia2oiai5fif2a.30m3ia3oia2oiai5fi2f2a.29m3a4oia2oiai5fif2a2.30m2a4i6m3i2f5a2.3g12.15h2m11laof3of2a.3gj8g4a.15h2m9ol3io2fa3.2gd2j3g7a.17hah2m3h3l3hi2fifia.gjd"
				  "3g9a.16k4ah7lhai2f6jd2gd2g7a.15o4i.oa6fa3i2fa6dg3dg6a2.13n2li4.ai3e5afi3f.gj2gdg4dg6.14n2h.7aie2a3f3ifiajg3dg4d2g5a.13n2h.10a8f3g3d2g11a.13oah.8k2a12g2dg6a3g3a.2n9.lonh.8o2k4ok2ece"
				  "ag3dg6a.a5.3a7h.lo3ia.5k11ce2ag2a2g4a2.4a2.3n2o2nl2h.lo3i2aeoieoeoieak5ce3a3.a2g2a2.9lno2nl2h.li5aeie2iecieak4eceiea2.3a4.11lnon2lh.na3ifacec2ece2cak3fece2aca.5a2.11lno2nl.2naf3a12"
				  "k2f3ce2c2a.19lnonl4oa4.6fik4f4ce3ca.20nonln2l3h.8f2ik3f4cec3a.20lon3l3ha.8f4kf4ec5a.21l7ha.8f7e3c4a2.21l5h3a.9f4e4c5a2.21ah6a.10f3e5c3ia2.24a5.12e7c3a2.43iac5a3.42oi3a7ia.37o2ai4fa"
				  "2.2fi3aoa.34o4fif2a2.4fio5a.31o2i3fafa2.5ao2i3fa.29io4i4a.6io5i3.28i2o4i4f.6io4i4f.27i9f2.6i8f2a.27a10.6a10.29a8.8a8.14" },
				{ 8, 54, 51, 29, 51,
				  ".14o.54i.22f.30oi.19fifa.28koi2.17oif2a.29ki3.14o3fk2a.29k3i2.2o.9o2ik3a.29o7fo7.o3k5a.29o7fo9k6fa.29o7fo8k7a2.28o4mo3fo8fk5fa.29o3ma9o4iak4fa.29om2ab9o4i2fakf2a.29m3ab9aoioi2fia4."
				  "29m3a11i5fif2a.30m3aoa2oia2oiai5fif2a.30m3ia3oia2oiai5fi2f2a.3g12.14m3a4oia2oiai5fif2a2.3j8g4a.14m2a4i6m3i2f5a2.2d2j3g7a.15h2m11laof3of2a.2gd3g9a.16h2m9ol3io2fa3.gd2gdg8a.18hah2m3h"
				  "3l3hi2fifiagjd2g2dg6a2.17k4ah7lhai2f6gdg3dg7.16o4i.oa6fa3i2fa6dg4dg6a.13n2li4.ai3e5afi3fg5dg4d2g5a.13n2h.7aie2a3f3ifiag3d2g5dg5a.13n2h.10a8f3g3d2g5a3g3a.13oah.8k2a12g2dg6a.a5.2n9.l"
				  "onh.8o2k4ok2eceag3dg6a.4a2.3a7h.lo3ia.5k11ce2ag2a2g4a2.9n2o2nl2h.lo3i2aeoieoeoieak5ce3a3.a2g2a.10lno2nl2h.li5aeie2iecieak4eceiea2.3a4.11lnon2lh.na3ifacec2ece2cak3fece2aca.5a2.11lno"
				  "2nl.2naf3a12k2f3ce2c2a.19lnonl4oa4.6fik4f4ce3ca.20nonln2l3h.8f2ik3f4cec3a.20lon3l3ha.7of4kf4ec5a.21l7ha.7if7e3c4a2.21l5h3a.7i2f4e4c5a2.21ah6a.7i3f3e5c3ia2.24a5.8o2afe7c3a2.36o5fa.a"
				  "c5a3.36ioi4a.3a7.36o5i4.2oi2a.38i2o3i4fa2oaia.38i9fo5a.38afi3f4o2i3fa.40af4io5i3.45io4i4f.44i8f2a.43a10.45a8.23" },
				{ 8, 54, 50, 29, 50,
				  ".14o.54i.22f.30oi.19fifa.28koi2.17oif2a.29ki3.14o3fk2a.29k3i2.2o.9o2ik3a.29o7fo7.o3k5a.29o7fo9k6fa.29o7fo8k7a2.28o4mo3fo8fk5fa.29o3ma9o4iak4fa.29om2ab9o4i2fakf2a.29m3ab9aoioi2fia4."
				  "29m3a11i5fif2a.4g12.14m3aoa2oia2oiai5fif2a.4j8g4a.13m3ia3oia2oiai5fi2f2a.2d2j3g7a.14m3a4oia2oiai5fif2a2.gd3g9a.15m2a4i6m3i2f5a2gjdgdg8a.16h2m11laof3of2a.gd2gd2g6a2.17h2m9ol3io2fa3g"
				  "jdg3dg7.19hah2m3h3l3hi2fifiajgdg3d2g6a.17k4ah7lhai2f6gdg4dg6a.15o4i.oa6fa3i2fa6dg4d2g5a.13n2li4.ai3e5afi3fgjg3dg5dg5a.13n2h.7aie2a3f3ifiag3d2g5a2g4a.13n2h.10a8f3g3dg6a7.13oah.8k2a1"
				  "2g2dg6a.3a3.2n9.lonh.8o2k4ok2eceag3dg5a2.9a7h.lo3ia.5k11ce2ag2a2g4a2.9n2o2nl2h.lo3i2aeoieoeoieak5ce3a3.a2g2a.10lno2nl2h.li5aeie2iecieak4eceiea2.3a4.11lnon2lh.na3ifacec2ece2cak3fece"
				  "2aca.5a2.11lno2nl.2naf3a12k2f3ce2c2a.19lnonl4oa4.6fik4f4ce3ca.20nonln2l3h.8f2ik3f4cec3a.20lon3l3ha.8f4kf4ec5a.21l7ha.8f7e3c4a2.21l5h3a.9f4e4c5a2.21ah6a.10f3e5c3ia2.24a5.12e7c3a2.44"
				  "ac5a3.44oia7.41o2ai4f2i3aoa.38o4fif2a2fio5a.35o2i3fafa2.ao2i3fa.33io4i4a.2io5i3.32i2o4i4f.2io4i4f.31i9f2.2i8f2a.31a10.2a10.33a8.4a8.16" },
				{ 8, 54, 50, 29, 50,
				  ".14o.54i.22f.30oi.19fifa.28koi2.17oif2a.29ki3.14o3fk2a.29k3i2.2o.9o2ik3a.29o7fo7.o3k5a.29o7fo9k6fa.29o7fo8k7a2.28o4mo3fo8fk5fa.29o3ma9o4iak4fa.29om2ab9o4i2fakf2a.29m3ab9aoioi2fia4."
				  "29m3a11i5fif2a.30m3aoa2oia2oiai5fif2a.30m3ia3oia2oiai5fi2f2a.29m3a4oia2oiai5fif2a2.3g12.15m2a4i6m3i2f5a2.2gj8g4a.14h2m11laof3of2a.2gd2j3g7a.16h2m9ol3io2fa3.g2d3g9a.17hah2m3h3l3hi2f"
				  "ifiag2d2gdg8a.17k4ah7lhai2f6jdg3dg6a2.15o4i.oa6fa3i2fa6dg3d2g6.14n2li4.ai3e5afi3fg2jg2dg4dg6a.13n2h.7aie2a3f3ifiajg3dg5dg5a.13n2h.10a8f3g3d2g5ag5a.13o3ia.6k2a12g2dg6a5ga.2n9.lo3i2a"
				  "2.4o2k4ok2eceag3dg6a.2a4.3a7h.li5aeoieiek9ce2ag2a2g4a2.5a.3n2o2nl2h.la3ifacie2oecieak5ce3a3.a2g2a2.9lno2nl2h.laf3a2e2c2e2cieak4eceiea2.3a4.11lnon2lh.noa9c2e2cak3fece2aca.5a2.11lno2"
				  "nl.2noah.7a6k2f3ce2c2a.19lnonl4olh.8fik4f4ce3ca.20nonln2l3h.8f2ik3f4cec3a.20lon3l3ha.8f4kf4ec5a.21l7ha.8f7e3c4a2.21l5h3a.9f4e4c5a2.21ah6a.10f3e5c3ia2.24a5.12e7c3a2.43iac5a3.44oia8."
				  "43aoaia.aoaia.42o5ao5a.41o2i3faoi3fa.39io5i3o3i3.39io4i4foi4f.38i8f2ai3f2a.37a16.39a14.19" },
				{ 9, 50, 52, 28, 52,
				  ".16j.50e.24b.24je.22eba.22mje2.19j2b2a.23me3.17j2bm2a.23m3e2.15j2m4a.23jm3e2.b3.b3.b3j2m5a2.23jm5b.b2e2b2e2b2m7a.21aj6aj7abe2b2e2m4ba.21ae6ae7ae3be4am2ba.21ae6ae7aje2be2be2ab2a.21a"
				  "16je5be3a3.21ama2m2lama2m3laj2e4be4a.22ama2m2lama2m3laje5bejeb2a.21am2am2lam2am3lae6be2ab2a.20a17e6be3b2a.20a5k5e13be3b2a.20a5n3k6e9ba4ba.20kn8k6le2a4ebeb4a.19k3n6k6nl2ae2beb7a.19a"
				  "14l4gabeb4jb2a2.11n2ha.4n10h5l2ga2b7a3.11n3h2a.3h15aga6b4a3.11h5ae.3d15a2e2b5a5.11a3hdaenje.2d11ae5b5a2e2a2.10ad3a2bj2eje.3d5a2b9a4e4a.11a4be3bnjbje.e2k2nka10e7a2.11a.4b2e3bne2jkm2"
				  "n3k6e9b2a.10dnc.4a.b2e3bnealm2n2k6e8b2a2.9n2h.7ab3j2ebjeam2k6e8b2a2.8h2dnd.8a2bebj2eal2m2k4e8b2a2.8nd.h2.10ka2e2bal4m2k3e7b2a2.2j.4h2.3nd.9k2na4n2l4mk2e4beb3a2.jnj.3nd.3h2.9k3n5knj"
				  "ealm2e3beb4a2jnj2e.h2.5nd.8k5nknjejeal3m2b7a2nj2e.dnd.5h2c.7k5jej2e2bafl4mb5a3j2e.2d11.8k2j2njbeba3f2bl4b4a2j2e2.2h3nh7.hnd.3n2hae3b2a2f4b3l2b3a3je2.3c11.2cdhn4h2ab2af7b7a3je2.20ch"
				  "5a3f7eb6a3je2.22a3hda2f7e2b5a3je2.23ad3a2f6b7a4.e2.23lma5.3a4ba7.27m2nm2l4.5a5.30l2m3l4ia.4akaea.30l9ia.3k5a.30ail3i4a2.2m2l3fa.32ai4a2.2lmn2m2l3.41lm4l4i.40l8i2a.39a10.41a8.16" },
				{ 9, 51, 51, 28, 51,
				  ".16j.51e.24b.25je.22eba.23mje2.19j2b2a.24me3.17j2bm2a.24m3e2.15j2m4a.24jm3e2.b3.b3.b3j2m5a2.24jm5b.b2e2b2e2b2m7a.22aj6aj7abe2b2e2m4ba.22ae6ae7ae3be4am2ba.22ae6ae7aje2be2be2ab2a.22a"
				  "16je5be3a3.22ama2m2lama2m3laj2e4be4a.23ama2m2lama2m3laje5bejeb2a.22am2am2lam2am3lae6be2ab2a.21a17e6be3b2a.21a5k5e13be3b2a.21a5n3k6e9ba4ba.21kn8k6le2a4ebeb4a.20k3n6k6nl2ae2beb7a.20a"
				  "14l4gabeb4jb2a2.12n2ha.4n10h5l2ga2b7a3.12n3h2a.3h15aga6b4a3.12h5ae.3d15a2e2b5a5.12a3hdaenje.2d11ae5b5a2e2a2.11ad3a2bj2eje.3d5a2b9a4e4a.12a4be3bnjbje.e2k2nka10e7a2.12a.4b2e3bne2jkm2"
				  "n3k6e9b2a.11dnc.4a.b2e3bnealm2n2k6e8b2a2.10n2h.7ab3j2ebjeam2k6e8b2a2.9h2dnd.8a2bebj2eal2m2k4e8b2a2.9nd.h2.10ka2e2bal4m2k3e7b2a2.4j.3h2.3nd.9k2na4n2l4mk2e4beb3a2.2ejnj.2nd.3h2.9k3n5"
				  "knjealm2e3beb4a2.ejnje.h2.5nd.8k5nknjejeal3m2b7a2en2jebdnd.5h2c.7k5jej2e2bafl4mb5a3n2jeb.d10hnd.6k2j2njbeba3f2bl4b4a2nj2eb.2h3nh7chnh.3n2hae3b2a2f4b3l2b3a3je2b.3c11.3dhn4h2ab2af7b7"
				  "a3je2b.20ch5a3f7eb6a3jeb.23a3hda2f7e2b5a3jeb.24ad3a2f6b7a4.eb.26a4.2nea4ba7.33k2ae4ba6e2aka.31k4feb2a2.4bek5a.28m2l3faba2.5am2l3fa.26lmn2ml4a.6lmn2m2l3.25l2m4l4i.6lm4l4i.24l9i2.6l8"
				  "i2a.24a10.6a10.26a8.8a8.10" },
				{ 9, 50, 52, 28, 52,
				  ".16j.50e.24b.24je.22eba.22mje2.19j2b2a.23me3.17j2bm2a.23m3e2.15j2m4a.23jm3e2.b3.b3.b3j2m5a2.23jm5b.b2e2b2e2b2m7a.21aj6aj7abe2b2e2m4ba.21ae6ae7ae3be4am2ba.21ae6ae7aje2be2be2ab2a.21a"
				  "16je5be3a3.21ama2m2lama2m3laj2e4be4a.22ama2m2lama2m3laje5bejeb2a.21am2am2lam2am3lae6be2ab2a.20a17e6be3b2a.20a5k5e13be3b2a.20a5n3k6e9ba4ba.20kn8k6le2a4ebeb4a.19k3n6k6nl2ae2beb7a.19a"
				  "14l4gabeb4jb2a2.11n2ha.4n10h5l2ga2b7a3.11n3h2a.3h15aga6b4a3.11h5ae.3d15a2e2b5a5.11a3hdaenje.2d11ae5b5a2e2a2.10ad3a2bj2eje.3d5a2b9a4e4a.11a4be3bnjbje.e2k2nka10e7a2.11a.4b2e3bne2jkm2"
				  "n3k6e9b2a.10dnc.4a.b2e3bnealm2n2k6e8b2a2.9n2h.7ab3j2ebjeam2k6e8b2a2.8h2dnd.8a2bebj2eal2m2k4e8b2a2.8nd.h2.10ka2e2bal4m2k3e7b2a2.2j.4h2.3nd.9k2na4n2l4mk2e4beb3a2.jnj.3nd.3h2.9k3n5knj"
				  "ealm2e3beb4a2jnj2e.h2.5nd.8k5nknjejeal3m2b7a2nj2e.dnd.5h2c.7k5jej2e2bafl4mb5a3j2e.2d11.8k2j2njbeba3f2bl4b4a2j2e2.2h3nh7.hnd.3n2hae3b2a2f4b3l2b3a3je2.3c11.2cdhn4h2ab2af7b7a3je2.20ch"
				  "5a3f7eb6a3je2.22a3hda2f7e2b5a3je2.23ad3a2f6b7a4.e2.25a4l2a.a4ba7.29m2nm2l4.2na5.32l2m3l4ia2kaea.34l9ik5a.34ail3i4m2l3fa.36ai4lmn2m2l3.41lm4l4i.40l8i2a.39a10.41a8.18" },
				{ 9, 48, 51, 28, 51,
				  ".16j.48e.24b.22je.22eba.20mje2.19j2b2a.21me3.17j2bm2a.21m3e2.15j2m4a.21jm3e2.b3.b3.b3j2m5a2.21jm5b.b2e2b2e2b2m7a.19aj6aj7abe2b2e2m4ba.19ae6ae7ae3be4am2ba.19ae6ae7aje2be2be2ab2a.19a"
				  "16je5be3a3.19ama2m2lama2m3laj2e4be4a.20ama2m2lama2m3laje5bejeb2a.19am2am2lam2am3lae6be2ab2a.18a17e6be3b2a.18a5k5e13be3b2a.18a5n3k6e9ba4ba.18kn8k6le2a4ebeb4a.17k3n6k6nl2ae2beb7a.17a"
				  "14l4gabeb4jb2a2.9n2ha.4n10h5l2ga2b7a3.9n3h2a.3h15aga6b4a3.9h5ae.3d15a2e2b5a5.9a3hdaenje.2d11ae5b5a2e2a2.8ad3a2bj2eje.3d5a2b9a4e4a.9a4be3bnjbje.e2k2nka10e7a2.9a.4b2e3bne2jkm2n3k6e9b"
				  "2a.8dnc.4a.b2e3bnealm2n2k6e8b2a2.7n2h.7ab3j2ebjeam2k6e8b2a2.6h2dnd.8a2bebj2eal2m2k4e8b2a2.6nd.h2.10ka2e2bal4m2k3e7b2a2.5h2.3nd.9k2na4n2l4mk2e4beb3a2nj.3nd.3h2.9k3n5knjealm2e3beb4a2"
				  "nje.h2.5nd.8k5nknjejeal3m2b7a2jebdnd.5h2c.7k5jej2e2bafl4mb5a3e2.d10hnd.6k2j2njbeba3f2bl4b4a2je.2h3nh7chnh.3n2hae3b2a2f4b3l2b3a3e.3c11.3dhn4h2ab2af7b7a3e2.19ch5a3f7eb6a3je.21a3hda2f"
				  "7e2b5a3je.22ad3a2f6b7a4.2b.23a4.4a4ba7.32k2ae4a6ka.32k4feb2a2bek5a.29m2l3faba2.am2l3fa.27lmn2ml4a.2lmn2m2l3.26l2m4l4i.2lm4l4i.25l9i2.2l8i2a.25a10.2a10.27a8.4a8.9" },
				{ 9, 50, 51, 28, 51,
				  ".16j.50e.24b.24je.22eba.22mje2.19j2b2a.23me3.17j2bm2a.23m3e2.15j2m4a.23jm3e2.b3.b3.b3j2m5a2.23jm5b.b2e2b2e2b2m7a.21aj6aj7abe2b2e2m4ba.21ae6ae7ae3be4am2ba.21ae6ae7aje2be2be2ab2a.21a"
				  "16je5be3a3.21ama2m2lama2m3laj2e4be4a.22ama2m2lama2m3laje5bejeb2a.21am2am2lam2am3lae6be2ab2a.20a17e6be3b2a.20a5k5e13be3b2a.20a5n3k6e9ba4ba.20kn8k6le2a4ebeb4a.19k3n6k6nl2ae2beb7a.19a"
				  "14l4gabeb4jb2a2.11n2ha.4n10h5l2ga2b7a3.11n3h2a.3h15aga6b4a3.11h5ae.3d15a2e2b5a5.11a3hdaenje.2d11ae5b5a2e2a2.10ad3a2bj2eje.3d5a2b9a4e4a.11a4be3bnjbje.e2k2nka10e7a2.11a.4b2e3bne2jkm2"
				  "n3k6e9b2a.10dnc.4a.b2e3bnealm2n2k6e8b2a2.9n2h.7ab3j2ebjeam2k6e8b2a2.8h2dnd.8a2bebj2eal2m2k4e8b2a2.8nd.h2.10ka2e2bal4m2k3e7b2a2.2j.4h2.3nd.9k2na4n2l4mk2e4beb3a2.jnj.3nd.3h2.9k3n5knj"
				  "ealm2e3beb4a2jnj2e.h2.4h2d.8k5nknjejeal3m2b7a2nj2e.dnd.5dhnd.6k5jej2e2bafl4mb5a3j2e.2d10chnd.5k2j2njbeba3f2bl4b4a2j2e2.2h3nh7.chnd.2n2hae3b2a2f4b3l2b3a3je2.3c11.3cdn4h2ab2af7b7a3je"
				  "2.21h5a3f7eb6a3je2.22a3hda2f7e2b5a3je2.23ad3a2f6b7a4.e2.25a4.4a4ba7.37akaea5ea.38k5ak5a.37m2l3faml3fa.35lmn2m2l3nm2l3.35lm4l4iml4i.34l8i2al3i2a.33a16.35a14.14" },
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
