/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of what Robotnik and his stand-in bring along (see header). All of them have been painted for this port
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSVisitArt.h"


namespace n3ds
{
	namespace visitart
	{
		namespace
		{
			struct Picture
			{
				uint8 mWidth, mHeight;
				uint32 mColors[15];
				const char* mPixels;			// A letter for each color, a dot for nothing; and how often, if it's more than once
			};
			const int NUM_PICTURES = 38;
			const Picture PICTURES[NUM_PICTURES] =
			{
				{ 27, 16, { 0x000000, 0x6c2400, 0xb44824, 0xb46c00, 0xff906c, 0xffb400, 0xffd890, 0xffff48, 0xffffb4, 0xffffff },		// Banana
				  ".13a2.23a2gca.21ajaeba2.18a2j3a2fha2.14a2j2hj2hf2dh2a2.11aj4fhf2d2h5a.9aj6d4ah6a.7aj6iah2fagf6a.5ah5i3hahafg3f5a.3ah5i3hah2fafg3f5a.2ah4i3a2jh2f2a2g3f4a.ah4i2a2.ajh2f2a.ag3f3a.ah4a"
				  "2.3ajh2f2a.2a2f5a2h3a.5ajh2f2a.4ad4a2f2a.7ah2fa.6ad2a.2a2.9a3.8a2.2" },
				{ 31, 12, { 0x000000, 0xb40000, 0xb44824, 0xd8d8ff, 0xff906c, 0xffd890, 0xffffff },		// Pizza
				  ".a29.ag26d3a2g4b2g3bg2b3gb3g2bg4d3a2g4bgbg2bg4bg3bgbgbg3d3a2g4b2g3bg3bg3bg2b3g3d3a2g4bg4bg2bg3bg3bgbg3d3a2g4bg4bg2b3gb3gbgbg3d3a2g26d3a33f3e15c11a2f3e15c11a.a29." },
				{ 12, 16, { 0x000000, 0x48486c, 0x9090b4, 0xd89000, 0xd8d8ff, 0xffb400, 0xffff48, 0xffffff },		// Hook
				  ".7a4.7ah2gda.6ag2fda.6ad4a.7a4.8ahea.2a2.4ahea.ah2a.3ahea.ah2a.3a4.ah3a.2ac2ba6.2ac2ba2h2ea4c2ba2h2e4c3ba.ahe4c3a.3a2e3ca2.6a4.4" },
				{ 25, 15, { 0x000000, 0x242448, 0x48486c, 0x6c0000, 0x9090b4, 0xb40000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Nozzle
				  ".8a9.15ajg4e4a.13aj2g4e4a.13aj2g4e5a.12aj2g4e5a.11aj3g4e5ca.9a17.7ai2h7f7da.5ai3h7f7d2a.3ai4h7f7d2a.3ai4h7f7d3a.a26b23a2b23a.a23." },
				{ 30, 25, { 0x000000, 0x6c2400, 0xb44824, 0xd86c48, 0xd8d8ff, 0xff906c, 0xffd890, 0xffffb4, 0xffffff },		// Bag
				  ".12a6.20a4g2f4a4.14a2g9f4ca2.11ag11fb2f3ca.9ag2b2gh6g3f4c2a.7ag3b2h8g4f2c3a.5ag4h10g5fc4a.3ag4h2a5h4a5f2c3ba.2ag3h2c16f2c2ba.ag3h3c16f2dcb2a2fg2h2ai2a3iea2i3a2iead2b3a2fg2h2ai2a3e2"
				  "a2i3a2e2ad3b2a2f2g2h2aia3eag2ai2a2ead4b2a2f2g4ae5ag2ae5ad4b2a2f3g4a5g3fa5d4b3a2f4g9f6d6b3a2cf3bfg3f9d6b4a.ac2fbf5a8d6b3a.3ac3df7d8b5a.5ac4d14b4a.7ac5d10b5a.9ab18a.11a2b14a2.14a3b8a"
				  "3.19a8.11" },
				{ 17, 22, { 0x000000, 0x6c6c6c, 0xb4b4b4, 0xd8d8d8, 0xffffff },		// Balloon
				  ".6a5.10a2e3d2a2.7ae6d2ca.5ae7d3ca.3ae8d3c2a.2ae8d3c2a.ae9d3c2ba2e8d3c3ba2de7d3c2b2a2d2e5d3c3b2a2d9c3b3a2d8c4b3a2cd5c5b4a.ac8b5a.2ac7b6a.3abc2b8a.5ab9a.7a2b5a2.9a7.10ad5a.10ad5a.11a"
				  "5.6" },
				{ 38, 28, { 0x000000, 0x6c0000, 0x9090d8, 0xb40000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Parachute
				  ".17a4.29a5hf2ha5.21a3g3h2g4h2f3a3.16a2g4h4g4e4f3da2.13ag5h4g6e4f3d2a.11ag5h3e2g6e5f2d3a.9ag5e5g7fe5fd4a.7ag6e5g7fe5fd4ba.5ag6e6g7fe3c3d5ba.4ag6e6g7fc6d5ba.3ag6e7g6f2c7d3b3a.2ag6e7g"
				  "6f2c7d3b3a.2afg5e4c3g5f3c7d2b4a.af3g4ec6g3f5c7d2b5a2f6gc7gf7c7db6a.a36.7aea.3aea.8aea.3aea.13aea.3aea.6aea.3aea.15aea.2aea.6aea.2aea.17aea.2aea.4aea.2aea.19aea.aea.4aea.aea.21aea3e"
				  "a.2aea3ea.23ae2aea.2aeae2a.25ae2aea2eae2a.27a2e2a2e2a2.30ae4a.33ae2a.35a2.18" },
				{ 13, 13, { 0x000000, 0x6c6c6c, 0xb4b4b4, 0xd8d8d8, 0xffffff },		// Blob
				  ".3a7.5ae4d2ca.3ae5d3ca.ae6d3ca.ae6d2c2ba2e6d2c2ba2de4d2c2b2a2d6c3b2a2d4c4b3a2c6b4a.2abc2b6a.3a2b5a2.6a5.4" },
				{ 26, 26, { 0x000000, 0x48486c, 0x6cb4ff, 0x9090b4, 0x9090d8, 0xb4ffff, 0xd8d8ff, 0xffb4ff, 0xffffff },		// Ball
				  ".11a4.19a3g4a3.14a2i7hg2a2.11aihi2bf2i5cda.9aihbi2f3bi2bi2cda.7aib16da.5ai6bi3bf3bf2bfba.4abibi3bi3bf3bf5a.3ai3bi7bf3bf5ba.2aib21a.2ai3h3bi4bf4i3bg2a.agi2bh3bi4bf4i4g2ba2gi2bh3bi4b"
				  "f4i4g2ba2gb23a2gi2bi3bc4bf4g4i2ba.ai6bc4bf4g3bi2a.2agi5bc4bf4g3biba.2adb21a.3abibi3bg3bf3bc3i2a.4adi5bg3bf3bc2biba.5adibi2bg3bf3c3iba.7abcbg2i3bf2bi2eba.9abcg2bi2f3i2eba.11a2b10a2."
				  "14a3b4a3.19a4.11" },
				{ 24, 34, { 0x000000, 0x6c0000, 0x9090b4, 0xb40000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Sign
				  ".9a6.16a2fgf4a2.12a2g6f4a2.9ag9f4da.7ag7h2gf4d2a.5ag5h8f3d2a.3ag5ha8hf2d2ba.2ag4h2a8h2d3ba.ag4h3a8h2ed2b2a2g3h4a2h8e2db2a2g3h4a2h8e2db2a2fg2h4a6h4e2db2a2f2gh4a8he3b3a2f3h10a2e4b3a2"
				  "f3h10a2e4b3a2f3h10a2e4b3a2df3h3a8e3b4a.ad2feh2a6e5b3a.2ad4e12b4a.3ad5e8b5a.5ad6e4b6a.7ab14a.9ab12a.11a3b6a3.15a6.19ahca.20ahca.20ahca.20ahca.20ahca.20ahca.20ahca.20ahca.21a2.11" },
				{ 34, 10, { 0x000000, 0x6c0000, 0xb44800, 0xd86c24, 0xff9048 },		// Mustache
				  ".2a.6a15.7a.3aea2.2a2e8d7a3.a3da.ae4a2e10d10ad5a2d32a.ad14a2c14a.3ac13a2c13a.4ac13a2c13a.5ac11a.2ab11a.7a3b5a3.4a3b5a3.11a5.10a5.7" },
				{ 32, 25, { 0x000000, 0x004800, 0x009024, 0x24d848, 0x48006c, 0x48486c, 0x6c24b4, 0x6cffb4, 0xb40000, 0xb46cff, 0xd8b4ff, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Bug 1
				  ".18a3.6a2.20an2ma.4an2a.19an2ma.3an2mia.8a9.ami2a.4amia.7a2h3bh2d3a6.4a3.6a2h5b2hd4ca2lja.2aoja.5ah8bh2dkjdcal2a.2aoa.5ah4kjh3bh2k2jgc2alja2oja.5ah3k2jgh2bh2j2gec2a10.2ah4j2geh2bhd"
				  "2e2c2a12.ah5e2h3bhd4caka11.ah10b2d3c2a2o3a7la2d2h7db2d2c2akao3a2o3a2la2d6kd4bdck2ak2ao2a3o2a3.ad5k2gd3bc2kjajkal4al4a.acd4jgedc2bc2g2aj3a4ga5.2ac5ec4bc2b2agj4g4e3a.2ac10b6ag7e3a.4a"
				  "bc6b8aeg4e5a.5a2b13a2e8a.6aoa2b9a6e4a2.7a2o2a11o2a.a4.10al2a.6a2lal2a.15af2a.7afaf2a.16a2.9a4.12" },
				{ 32, 24, { 0x000000, 0x004800, 0x009024, 0x24d848, 0x48006c, 0x48486c, 0x6c24b4, 0x6cffb4, 0xb40000, 0xb46cff, 0xd8b4ff, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Bug 2
				  ".18a3.6a2.20an2ma.4an2a.9a9.anmia.3amnmia.6a2h3bh2d3a2i3a.4ai2a.5a2h5b2hd4ca4.3aoa2.5ah8bh2dkjdcal2a.2aofa.4ah4kjh3bh2k2jgc2alja2oja.5ah3k2jgh2bh2j2gec2a10.2ah4j2geh2bhd2e2c2a12.ah"
				  "5e2h3bhd4caka11.ah10b2d3c2a2o3a7la2d2h7db2d2c2akao3a2o3a2la2d6kd4bdck2ak2ao2a3o2a3.ad5k2gd3bc2kjajkal4al4a.acd4jgedc2bc2g2aj3a4ga5.2ac5ec4bc2b2agj4g4e3a.2ac10b6ag7e3a.4abc6b8aeg4e5"
				  "a.5a2b13a2e8a.8a2b9a2.a3e4a2.11a9.4ala4.14a4l2a.6a2l2a.15afaf2a.7af2a.16a4.9a2.7" },
				{ 34, 27, { 0x000000, 0x242448, 0x48486c, 0x484890, 0x6c0000, 0x9090b4, 0xb40000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Toaster 1
				  ".9a16.14a4b16a3.10ak2aba15baf2a.8ak3aba15b2af2a.6ak3ab19af2a.5ak5a19f2c2a.3ak7ha4h5fa4f5c3a2.ak6hak4ah3fak4af3c4aja2k5h2ak4ah2f2ak4af2c5aja2k5hak5hahfak5hafc5aia2k4h2ak2a2khaf2ak2a"
				  "2khac6aea2k3h3ak2a2khaf2ak2a2khac6a2.ak3h3ak2a2h2af2ak2a2h2ac6a.2ak2h5akh3af4akh3ac7a.2akh6ah4af4ah4ac7a.3ah7a4f6a4c7a.4ah9fa3f2a3fc9a.4ah8f3a6fc10a.4a30.4aj7i10g10ea.4aj7i10g10ea."
				  "4aj7i10g10ea.4aj7i10g10ea.5a28.8ad4a.12ad4a.10ab4a.12ab4a.11a4.14a4.7" },
				{ 34, 26, { 0x000000, 0x242448, 0x48486c, 0x484890, 0x6c0000, 0x9090b4, 0xb40000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffffff },		// Toaster 2
				  ".9a16.14a4b16a3.10ak2aba15baf2a.8ak3aba15b2af2a.6ak3ab19afca.5ak5a19f2c2a.3ak6h2a4h4f2a4f4c4a.2ak5h2a6h2f2a6f2c5a.2ak5h2a6h2f2a6f2c5a.2ak4h2ak3a4f2a4k2hac6a.2ak3h3ak2a2ka2f2a2ka2kh"
				  "ac6a.2ak3h3ak2a2khaf2ak2a2khac6a2.ak2h4ak2a2h2af2ak2a2h2ac6aja2kh6akh3af4akh3ac7aja2kh6ah4a8h2ac6a2ia.ah7a4k2ak2ak2a2c7a2ea.ah8fa2k2ak2ak2a2c7a.a.2a30.4aj7i10g10ea.4aj7i10g10ea.4aj"
				  "7i10g10ea.4aj7i10g10ea.5a28.8ad4a.12ad4a.10ab4a.12ab4a.11a4.14a4.7" },
				{ 15, 14, { 0x000000, 0xb44824, 0xff906c, 0xffd86c, 0xffd890, 0xffff48, 0xffff90 },		// Toast
				  ".2a11.3ae2c6b3a.ae3c6b4a2e2g5d4b2a2e2g4d5b2a2e2g3df3db3a.ae2gd2f3db2a.2ae2d3f3db2a.2ae2d3f3db2a.2ae2d7b2a.2ae2d7b2a.2ae2c6b3a.2ae2c6b3a.3a11.2" },
				{ 28, 14, { 0x000000, 0x6cffff, 0xd8d8ff, 0xffffff },		// Plane
				  ".a2.25aca4.23aca2da4.20ac2b3d2a3.17ac3a2b4da4.14ac4a2d2b4da3.11ac6ad5b4a4.8ac6a9bd3a3.6ac5ac8a8.5ac5a2c14a.6ac3a.ac11a3.7ac2a.3ac7a3.11a2.4ac4a3.21a4.10" },
				{ 49, 25, { 0x000000, 0x242448, 0x48486c, 0x484890, 0x6c2400, 0x9090b4, 0x9090d8, 0xb40000, 0xb44824, 0xd8d8ff, 0xff906c, 0xffd890, 0xffffff },		// Carton
				  ".2a45.3al15k17i13a.2al15k17i13a.al16k17i14a2l16k17i14a.a47.2al3am28j9ai3a.2al3am3h6m3h4m3h4m5jh2j2h2j2ai3a.2al2kam3h6m3h4m3h4m5jh2j2h2j2ai3a.2ak3am3h2m5h2m5h2m9jh2j2h2j2ai3a.2ak3am"
				  "3h2m5h2m5h2m9jh2j2h2j2aie2a.2ak3am3h4m3h2m2h2mh2m2h2mh4j3h2j4ae3a.3ak2am3h4m3h2m2h2mh2m2h2mh4j3h2j4ae2a.4ak2am3h2m5h2m2h2mh2m2h2m5jh2j2h2j2ae2a.4ak2am3a4m3h2m2h2mh2m2h2m5ja4h2j2ae2"
				  "a.4ak2am2ag3dahm3h4m3h4m5ag3dahj2ae2a.4ak2amag4d2am3h4m3h4m4ag4d2aj2ae2a.4ak2a2g5d2bam16ag5d2bajae2a.4ak3ag2m2jfdba18g2m2jfdba2e3a.4ak3ag2m2jcdbai13e3ag2m2jcdbae4a.5a4d2f3cb2a18d2f"
				  "3cb2a5.9ad5b3a.16ad5b3a.14ab6a.18ab6a.16ab4a.20ab4a.18a4.22a4.10" },
				{ 0, 0, { 0 }, "" },
				{ 0, 0, { 0 }, "" },
				{ 0, 0, { 0 }, "" },
				{ 12, 14, { 0x000000, 0xb46c00, 0xffb400, 0xffff48, 0xffffff },		// Note
				  ".6a2.9a2ea2.7a2e3a.6a2e4a.5aea2ea.6aedaea.6aeda2.4a4eda.4ae3aeda.3ae4aeda.3ae3dca2.4ad3cb2a.5acb3a.7a4.6" },
				{ 19, 19, { 0x000000, 0xb46c00, 0xffb400, 0xffff48, 0xffffff },		// Ring
				  ".6a7.11ae7a2.7a2e9da.5ae6d2e4da.4ae3d11a.2ae3dc2b2c2d5a.ae3d2ba5d5ca2e3dca.5ad4ca2e3dca.6aed2ca2e3dba.6aed2ca2e3dca.6aed2ca2e3d2a.5ae2dcba2e3d3a.3ae3dcba.ae2d3ea3e3dcba.2ad5e6dc2ba"
				  ".3ad10c2ba.5ac2d5c2b2a.7a2c5b2a2.10a7.6" },
				{ 26, 16, { 0x000000, 0x242448, 0x48486c, 0x6c0000, 0x6c6cb4, 0x9090d8, 0xb40000, 0xff2424, 0xff9090 },		// Hat
				  ".5a16.9ae3f2e4c3b4a.8ae3f2e4c3b4a.8ae3f2e4c3b4a.8ae3f2e4c3b4a.8ae3f2e4c3b4a.8ae3f2e4c3b4a.8a18.8ahi6h3g4d2a.8ahi6h3g4d2a.8ahi6h3g4d2a.5a3fai6h3g4daca3.aef4a14c3b2a2e13c6b5a.a3bc7b1"
				  "0a3.5a18.4" },
				{ 17, 19, { 0x000000, 0x6c2400, 0xb44824, 0xff906c, 0xffd890 },		// Cone
				  ".2a13.3ae13a.2ae13a.a2c13a2.a15.2ae2c2d2c6ba.3aec2d2c6a.4aed2c2dc4ba.5ad2c2dc4a.6adcd2c5a.7acd2c4a.8adc2dc3a.9ac2dc2a.10ad2c3a.11adc2a.12acdca.13adca.13aca.15a.8" },
				{ 22, 16, { 0x000000, 0x909090, 0xb4b4b4, 0xd8d8d8, 0xffffff },		// Scoop
				  ".7a8.12a2e5d3a2.9ae7d4ca.7ae8d3c3a.5ae10d3cb2a.4ae9d3c3ba.3ad2e8d3c2b3a.2ad2e6d4c3b3a.2ad10c4b4a.2a2cd6c5b4a2.ae3c9b5edca2e2dac5b7edcba2cdcae2b8acdcb2a.ab2adc2bab2adc2ab3a.3a4b2a6b"
				  "2a4.8a2.6a2.6" },
				{ 21, 21, { 0x000000, 0x902400, 0xb46c00, 0xd86c00, 0xffb400, 0xffb448, 0xffff48, 0xffffff },		// Chick 1
				  ".8a4.15a2hahga.13ahagaga.13ah3agaga3.9ah6g2eaga2.6ah6g3ecagea.5ah4ah5g4ea.4a2h2a2h5g3e3a.2a2faga2h5g2a4ca2d3agh5a4g4a2.a2dah5ag8a2.3aegh4ae7aca.3a2g6ae6aca.3ag7ac5ac2a.3ae8a5c3a.4a"
				  "e7c7a.6ae2c10a.8ac10a.9a4c4a3.10ab3a4ba.12a3.2a3.6" },
				{ 21, 21, { 0x000000, 0x902400, 0xb46c00, 0xd86c00, 0xffb400, 0xffb448, 0xffff48, 0xffffff },		// Chick 2
				  ".8a4.15a2hahga.13ahagaga.13ah3agaga3.9ah6g2eaga2.6ah6g3ecagea.5ah4ah5g4ea.4a2h2a2h5g2a3ha.2a2faga2h4a3g4a3d3agh5ag7a2.a2dah5ag7aca.3aegh4ae7aca.3a2g6ae6aca.3ag7ac5ac2a.3ae8a5c3a.4a"
				  "e7c7a.6ae2c10a.8ac10a.8afa3c4a3.9ab3a5b2a.10a3.4a3.5" },
				{ 15, 19, { 0x000000, 0x9090d8, 0xb4d8ff, 0xd8d8ff, 0xffffff },		// Egg
				  ".5a5.9ae4da.7ae6da.5ae7cba.4ae8ca.3ae9cba.a2e9cba4e8c2ba4e8c2ba4e7c3ba4e6c3b3a2de5c3b4a2dce2c4b5a2dc6b6a.adc4b6a.3ab9a.5ab7a.7a2b3a2.10a3.6" },
				{ 31, 28, { 0x000000, 0x902400, 0xb46c00, 0xd86c00, 0xffb400, 0xffb448, 0xffff48, 0xffffff },		// Duck
				  ".16a6.24ah3g3a.21a2h5g3a2.18ah7a2ge2a.17ah6ah2ae2a.16ah6ah4aeca.15ah6ah2a3eca.15ah6ah2a6.15agh5ah2a3f3a3.3a.8ag7ah2a2d6a.aha2.6ag7ea2ead5a.2ah3a7eg3h3g2eab6a.2ah5a2h3aeh6g2ea6.4ah1"
				  "0gh5g2e2ca.8ah8a4g4e3c2a.8ah3a5h4ae4c3a.8ahahag10ac5eca.7ahghag11ae3c3a.6ag3h2ae9ae3c5a.5ag5ae8ae4c5a.6ag5a2c4a2e3c6a.7aegeg4a4e4c7a.8ae12c8a.10ae2ce4c11a.12ace2c13a.14a2c12a2.17a4"
				  "c4a4.23a4.16" },
				{ 35, 26, { 0x000000, 0x242448, 0x48486c, 0x484890, 0x6c0000, 0x9090b4, 0x9090d8, 0xb40000, 0xd89000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },		// Kettle
				  ".6a17.17ag6a4g7a.15a4g3ao2niag4a4.13ag2dbad2ao2niad3adgdba.12ag2daba3m2i2a3b2agdba.6a.5ag2da2o3ai2aj2fa3g2da.4a2ja.4agdbao5a2j2f2ca2g2da.3a2j3a.2ag2da2j6f4c2a2g2dba4fj2a.3aga2l2af4"
				  "c6akha2dbal3aca2.4al5a10k3h2a2l4ha2.4al6a2l6a3k2h3al3khea.3al6a4l4a5kh3ealkhea.3akl5a6l2a7h3e2ahe2a.3al5ao3a4la4o2ah3e2ae2a.4akl4ao3a6o2a2jah2e3aea.5ak2l3ao3a2ja2o3a2jah2e3aea.5ak5"
				  "ao3a2jakao2a2jahe4a2.6ak6aoj3ak2ao2j3ae5a.7ahk6aj2akh3aj3ae6a.8ah2k5a2h6a3e6a.10a24.10ao6j7f7c4a.10ao5j7f7c3a.11ao5j7f7c3a.12a22.22a4.19" },
				{ 37, 31, { 0x000000, 0x009024, 0x242448, 0x24b4ff, 0x48486c, 0x6cff6c, 0x9090b4, 0xb40000, 0xd8d8ff, 0xd8ffd8, 0xffffff },		// Printer
				  ".10a18.18ak18a.17ak18a.17ak3d11k4a.17ak3d11k4a.17ak18a.16ak4d8k6a.17ak4d8k6a.17ak18a.13a28.8ak9i15g4a.6ak5a21g4a.4ak8a4i6a4ig5a2g2a.2ak7ia6i4a6g4ajfag2a.ak6iaka6i2a6iag2aj2fbag2a2k"
				  "4i3ak2a5i2a5kiag2af3bagea2k3i4ak2a2i2ai2ak2a2i2ag3ab2age2a2ki6ak2a2i2aigak2a2i2ag4a2e4a2i8ai4aig3ai4ag6e5a2i9a4g6a4g5e7a2i5a25e5a2i4ac25ae4a2i4ac2a21c2ae4a2i4acak21acae4a2i4acak21a"
				  "cae4a2i4ga2k3h15k3a2e5a.a7k3h15k3a7.7ak4h9k9a.13ak4h9k10a.12ak23a.13a23.7" },
				{ 18, 27, { 0x000000, 0x004800, 0x009024, 0x24d848, 0x6cffb4, 0x9090d8, 0xb46c00, 0xd8d8ff, 0xffb400, 0xffff48, 0xffffff },		// Flower
				  ".6a3.14ak2ha.a3.8ak3h2ak2ha.6ak4hak3h2a.4a2hk2a4k2h2a.3ak2ahak2j2ah2fa.2ak3a2k4jiaf2a.2ak3ak5jiga2ha.ahkhak4j2igakhfa2h3aj5i2gah2fa.af2aij2i3g2ahf2a.2a4i3g3a2f3a.2ak3ag4ahaf2a.3ah4"
				  "a4h2fa2.4ah2f3ah3f2a.6af3ah2f3a.8a5f3a.12aea3.7a2.4aeca.4a2.ae2a3.aeca.a3d2a.ad4a2eca2c4a.2ad5aecac5a.3ac5a2b5a.4ac5ab6a.5a12.10aeca.15a2.8" },
				{ 27, 21, { 0x000000, 0x242448, 0x484890, 0x6c0000, 0x9090d8, 0xb40000, 0xd89000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffb400, 0xffff48, 0xffffff },		// Megaphone
				  ".21a3.20a4j2ia.16a3j3aj2ia.13a3m2aj2aj3ifa.8a4m5aj2aj2ecia.4a4m9ai2aj2e2ida.a2m5a3m2a4iaij2e2fda2eam4a10iaj2e3bda2eah4a12j2em2gda2eah4ama7ha2ijem2gda2cah4ama2hama2ha2ijelkgda2cah4a"
				  "ha4ha3fai2ckg2da2bah5a3h2a4fai2c2gbda.a2h13afafic2b2da.3a3e10ad2aifb2d2a.3ae2a3e7ad2af2b2da.4ae2cba5e3ad2af2b2da.4ae2cba.4a4d2ad5a.4ae2cba.7a3dad3a.6a4.11a3da.25a.4" },
				{ 13, 20, { 0x000000, 0x48486c, 0x6c0000, 0x6cffff, 0x9090b4, 0xb40000, 0xd8d8ff, 0xff2424, 0xff9090, 0xffb400, 0xffffff },		// Remote
				  ".a11.ag2a2ge5ba2gaihae5ba3i2hcae4ba3h2fcae4ba2gac2ae5ba2g2a2ge5ba2g5e5ba2gk2gk2ek2eba2gk2gk2ek2eba2g5e5ba2gj2gj2ej2eba2gj2gj2ej2eba2g5e5ba2gd2gd2ed2eba2gd2gd2ed2eba2g5e5ba2g5e5ba2g"
				  "5e5ba.a11." },
				{ 22, 16, { 0x000000, 0x90d8ff, 0xb46c00, 0xb4ffff, 0xffb400, 0xffff48, 0xffffff },		// Bee 1
				  ".6a4.a4.12ag3dag3da.10ag4ag4dba.9ag3a4g2da2.9a5f3a4fa2.7a2ga3gfag2a5.5a3g2a2gag6a3.3aga2g2a2gag5a2ea.2ag2a2g2a3fg5a2eca3fga2g2a3f5ga2c2a.af2a2f2a2faf4e2c2a.3afa2f2a2eae5c3a.3aea2e2"
				  "a2ecac6a.5a3ca3c3a2c2a2.8a5c3a4.12a6.9" },
				{ 22, 15, { 0x000000, 0x90d8ff, 0xb46c00, 0xffb400, 0xffff48, 0xffffff },		// Bee 2
				  ".8a4.3a2.10a4e3a4ea2.7a2fa3feaf2a5.5a3f2a2faf6a3.3afa2f2a2faf5a2da.2af2a2f2a3ef5a2dca3efa2f2a3e5fa2c2a.ae2a2e2a2eae4d2c2a.3aea2e2a2dad5c3a.3ada2d2a2dcac6a.5a3ca3c3a2c2a2.7a6c3a4.10"
				  "aba6b2a.12ab2a.ab2a.14a2.3a2.8" },
				{ 0, 0, { 0 }, "" },
			};
		}

		bool paint(int index, Bitmap& outBitmap)
		{
			if (index < 0 || index >= NUM_PICTURES || PICTURES[index].mWidth == 0)
				return false;
			const Picture& picture = PICTURES[index];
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
					const uint32 color = picture.mColors[std::min(std::max((int)(what - 'a'), 0), 14)];
					const uint32 abgr = 0xff000000 | ((color & 0xff) << 16) | (color & 0xff00) | ((color >> 16) & 0xff);
					for (int k = 0; k < count; ++k)
						outBitmap.setPixel((position + k) % picture.mWidth, (position + k) / picture.mWidth, abgr);
				}
				position += count;
			}
			return true;
		}
	}
}

#endif
