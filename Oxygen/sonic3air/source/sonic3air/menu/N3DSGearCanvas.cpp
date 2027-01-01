/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the Sonic Gear is drawn with (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSGearFaces.h"

#include "oxygen/platform/3ds/N3DSPixelFont.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			const Theme THEMES[NUM_THEMES] =
			{
				{ "Blue Blur",		rgb(0x030a1e), rgb(0x3aa0ff), rgb(0x2878ff), rgb(0xffc818), rgb(0xf83850) },
				{ "Neon Night",		rgb(0x02100f), rgb(0x20d0a8), rgb(0xf028b0), rgb(0x58f010), rgb(0xe02048) },
				{ "Tornado",		rgb(0x140a02), rgb(0xffa030), rgb(0xff8810), rgb(0xffe050), rgb(0x48b0ff) },
				{ "Guardian",		rgb(0x140306), rgb(0xff4850), rgb(0xf02038), rgb(0x30e060), rgb(0xffd020) },
				{ "Rose",			rgb(0x160610), rgb(0xff78c0), rgb(0xff50a8), rgb(0xffa0c8), rgb(0xb070ff) },
				{ "Master Emerald",	rgb(0x02120a), rgb(0x40f090), rgb(0x18d870), rgb(0x40e8e8), rgb(0xb8f030) },
				{ "Eggman",			rgb(0x100806), rgb(0xff7038), rgb(0xe82818), rgb(0xf0b818), rgb(0x9098a8) },
				{ "Shadow",			rgb(0x060608), rgb(0xb8c0d0), rgb(0xe01828), rgb(0xe0e4f0), rgb(0x8858e0) },
				{ "Ring Rush",		rgb(0x140e02), rgb(0xffc828), rgb(0xffd838), rgb(0xff9018), rgb(0x40b8ff) },
				{ "Carnival Night",	rgb(0x0c0418), rgb(0xb060ff), rgb(0xff3890), rgb(0x30d8ff), rgb(0xffe030) },
				{ "Super Emerald",	rgb(0x0c0a14), rgb(0xf0f0ff), rgb(0xff5078), rgb(0x48ff90), rgb(0x58a0ff) }
			};

			// K outline, W white, G gray, D dark gray, R red, r dark red, Y yellow, O orange, B blue, b dark blue, S skin, P cream
			const char* const ICONS[(int)Icon::_NUM][Canvas::ICON_SIZE] =
			{
				{	// FRIENDS: two of them, one behind the other
					"................",
					".........KKKK...",
					"........KOOOOK..",
					"...KKKK.KOOOOOK.",
					"..KBBBBKKOOOOOK.",
					".KBBBBBBKOOOOK..",
					".KBBBBBBKKOOK...",
					".KBBBBBBKOKKOKK.",
					"..KBBBBKOOOOOOOK",
					"...KBBKKOOOOOOOK",
					"..KKBBKKKOOOOOOK",
					".KBBBBBBBKOOOOOK",
					"KBBBBBBBBBKOOOOK",
					"KBBBBBBBBBKKKKK.",
					"KBBBBBBBBBK.....",
					".KKKKKKKKK......"
				},
				{	// RACE: a checkered flag
					"KK..............",
					"KWKKKKKKKKKKKKK.",
					"KWWWWDDDWWWDDDK.",
					"KWWWWDDDWWWDDDK.",
					"KWWWWDDDWWWDDDK.",
					"KWDDDWWWDDDWWWK.",
					"KWDDDWWWDDDWWWK.",
					"KWDDDWWWDDDWWWK.",
					"KWWWWDDDWWWDDDK.",
					"KWWWWDDDWWWDDDK.",
					"KWWWWDDDWWWDDDK.",
					"KWKKKKKKKKKKKKK.",
					"KWK.............",
					"KWK.............",
					"KWK.............",
					"KKK............."
				},
				{	// LOG: a book
					".KKKKKKKKKKKKK..",
					"KRrRRRRRRRRRRRK.",
					"KRrRRRRRRRRRRRK.",
					"KRrRRKKKKKKRRRK.",
					"KRrRRKWWWWKRRRK.",
					"KRrRRKWWWWKRRRK.",
					"KRrRRKKKKKKRRRK.",
					"KRrRRRRRRRRRRRK.",
					"KRrRRRRRRRRRRRK.",
					"KRrRRRRRRRRRRRK.",
					"KRrRRRRRRRRRRRK.",
					"KRrRRRRRRRRRRRK.",
					"KRrKKKKKKKKKKKK.",
					"KRKWWWWWWWWWWWK.",
					"KRRKKKKKKKKKKKK.",
					".KKKKKKKKKKKKK.."
				},
				{	// RINGS
					"................",
					".....KKKKKK.....",
					"...KKYYYYYYKK...",
					"..KYYWWYYYYYOK..",
					"..KYWYKKKKYYOK..",
					".KYWYK....KYYOK.",
					".KYYK......KYOK.",
					".KYYK......KYOK.",
					".KYYK......KYOK.",
					".KYYK......KYOK.",
					".KYYYK....KYOOK.",
					"..KYYYKKKKYOOK..",
					"..KYYYYYYYOOOK..",
					"...KKOOOOOOKK...",
					".....KKKKKK.....",
					"................"
				},
				{	// SHIELD
					".....KKKKKK.....",
					"...KKBBBBBBKK...",
					"..KBBWWBBBBBBK..",
					".KBBWWBBBBBBBBK.",
					".KBWWBBBBBBBBbK.",
					"KBBWBBBBBBBBBBbK",
					"KBBBBBBBBBBBBBbK",
					"KBBBBBBBBBBBBBbK",
					"KBBBBBBBBBBBBBbK",
					"KBBBBBBBBBBBBBbK",
					"KBBBBBBBBBBBBbbK",
					".KBBBBBBBBBBBbK.",
					".KBBBBBBBBBBbbK.",
					"..KbBBBBBBBbbK..",
					"...KKbbbbbbKK...",
					".....KKKKKK....."
				},
				{	// PRANK: a grin
					".K............K.",
					"KRK..........KRK",
					"KRRKKKKKKKKKKRRK",
					".KRRRRRRRRRRRRK.",
					"KRRRRRRRRRRRRRrK",
					"KRKKRRRRRRRRKKrK",
					"KRRWKKRRRRKKWRrK",
					"KRRWWKRRRRKWWRrK",
					"KRRRRRRRRRRRRRrK",
					"KRKRRRRRRRRRRKrK",
					"KRKWKWKWKWKWKKrK",
					"KRRKWKWKWKWKWKrK",
					".KRRKKWKWKKKRrK.",
					"..KRRRKKKRRrrK..",
					"...KKrrrrrrKK...",
					".....KKKKKK....."
				},
				{	// PRANK_BOX
					"...KKK....KKK...",
					"..KYYYK..KYYYK..",
					"..KYKYYKKYYKYK..",
					"...KKYYYYYYKK...",
					"KKKKKKYYYYKKKKKK",
					"KRRRRRYYYYRRRRrK",
					"KRRRRRYYYYRRRRrK",
					"KKKKKKKKKKKKKKKK",
					".KRRRRKWWKRRRrK.",
					".KRRRKWKKWKRRrK.",
					".KRRRRKKKWKRRrK.",
					".KRRRRRKWKRRRrK.",
					".KRRRRRRKRRRRrK.",
					".KRRRRRKWKRRRrK.",
					".KrrrrrrKrrrrrK.",
					".KKKKKKKKKKKKKK."
				},
				{	// PRANK_PIE
					".......KK.......",
					"......KRRK......",
					".....KRWRRK.....",
					"...KKKRRRRKKK...",
					"..KWWWKKKKWWWK..",
					".KWWWWWWWWWWWPK.",
					"KWWWPWWWWWPWWWPK",
					"KWWWWWWPWWWWWPPK",
					"KPWWPPWWWPPWPPPK",
					"KKPPKKPPPKKPPKKK",
					"KOKKOOKKKOOKKOOK",
					".KOOOOOOOOOOOOK.",
					".KGGGGGGGGGGGDK.",
					"..KGGGGGGGGGDK..",
					"...KKKKKKKKKK...",
					"................"
				},
				{	// PRANK_FLIP
					"....K...........",
					"...KYK..........",
					"..KYYYK...KKKK..",
					".KYYYYYK..KBBK..",
					"KKKYYYKKK.KBBK..",
					"..KYYYK...KBBK..",
					"..KYYYK...KBBK..",
					"..KYYYK...KBBK..",
					"..KYYYK..KKBBKK.",
					"..KYYYK..KBBBBK.",
					"..KYYYK...KBBK..",
					"..KKKKK....KK...",
					"................",
					"................",
					"................",
					"................"
				},
				{	// PRANK_WOBBLE
					"................",
					"................",
					"..KKK.....KKK...",
					".KWWWK...KWWWK..",
					"KWBBBWK.KWBBBWK.",
					"KBBKBBBKBBBKBBBK",
					"KBK.KBBBBBK.KBBK",
					".K...KKKKK...KK.",
					"..KKK.....KKK...",
					".KWWWK...KWWWK..",
					"KWBBBWK.KWBBBWK.",
					"KBBKBBBKBBBKBBBK",
					"KBK.KBBBBBK.KBBK",
					".K...KKKKK...KK.",
					"................",
					"................"
				},
				{	// PRANK_SQUEAK: a shoe
					"................",
					"..KKKKKK........",
					".KWWWWWWK...K..K",
					".KWGWGWGK..K..K.",
					".KKKKKKKK.K..K..",
					".KRRRRRRK.......",
					".KRRRRRRRK...KK.",
					".KRRRRRWWRK.....",
					".KRRRRRWWRRKKK..",
					".KRRRRRWWRRRRRK.",
					".KRRRRRWWRRRRRRK",
					".KRRRRRWWRRRRRrK",
					".KYYYYYYYYYYYYYK",
					".KWWWWWWWWWWWWWK",
					"..KKKKKKKKKKKKK.",
					"................"
				},
				{	// PRANK_VISIT: a big mustache
					"....KKKKKKKK....",
					"...KSSSSSSSSK...",
					"..KSSSSSSSSSSK..",
					"..KSSSSSSSSSSK..",
					".KbbbbbKKbbbbbK.",
					".KbWWbbbbbWWbbK.",
					".KbWbbbKKbWbbbK.",
					"..KbbbKRRKbbbK..",
					"..KSSSKRRKSSSK..",
					"KKOOOOKRRKOOOOKK",
					"KOOOOOOKKOOOOOOK",
					"KOOOOOOOOOOOOOOK",
					".KOOOOKKKKOOOOK.",
					"..KKKKWWWWKKKK..",
					"...KSSSSSSSSK...",
					"....KKKKKKKK...."
				},
				{	// PRANK_RAIN: a cloud in a bad mood
					"................",
					".....KKKK.......",
					"...KKWWWWKKK....",
					"..KWWWWWWWWWKK..",
					".KWWWWWWWWWWWWK.",
					"KGWKKWWWWWKKWWGK",
					"KGWWWKWWWKWWWWGK",
					"KGGWWKWWWKWWWGGK",
					".KGGGGGKKKGGGGK.",
					"..KKKKKKKKKKKK..",
					"................",
					"...B...B....B...",
					"..KB..KB...KB...",
					"................",
					".....B....B.....",
					"....KB...KB....."
				},
				{	// PRANK_GOLD: a ring with a crack
					"................",
					".....KKKKKK.....",
					"...KKYYYYYYKK...",
					"..KYYWWYYYKYOK..",
					"..KYWYKKKKYKOK..",
					".KYWYK....KYKOK.",
					".KYYK......KYOK.",
					".KYYK.RR.R.KYOK.",
					".KYYK..RR..KYOK.",
					".KYYK..RR..KYOK.",
					".KYKYK.R.RKYOOK.",
					"..KYKYKKKKYOOK..",
					"..KYYKYYYYOOOK..",
					"...KKOOOOOOKK...",
					".....KKKKKK.....",
					"................"
				},
				{	// PRANK_WARP: a big ring with stars in it, and a blue sphere
					"................",
					".....KKKKKK.....",
					"...KKYYYYYYKK...",
					"..KYYWWYYYYYOK..",
					"..KYWYKKKKYYOK..",
					".KYWYKBBBBKYYOK.",
					".KYYKBWWBBBKYOK.",
					".KYYKBWBBBbKYOK.",
					".KYYKBBBBBbKYOK.",
					".KYYKBBBBbbKYOK.",
					".KYYYKBbbbKYOOK.",
					"..KYYYKKKKYOOK..",
					"..KYYYYYYYOOOK..",
					"...KKOOOOOOKK...",
					".....KKKKKK.....",
					"................"
				},
				{	// PRANK_BANISH: a door in the middle of nowhere
					"..KKKKKKKKKKKK..",
					".KbbbbbbbbbbbbK.",
					".KbKKKKKKKKKKbK.",
					".KbKDDDDDDDDKbK.",
					".KbKDDDWWDDDKbK.",
					".KbKDDWDDWDDKbK.",
					".KbKDDDDDWDDKbK.",
					".KbKDDDDWDDDKbK.",
					".KbKDDDDWDDDKbK.",
					".KbKDDDDDDDDKbK.",
					".KbKDDDDWDDDKbK.",
					".KbKDDDDDDDDKbK.",
					".KbKKKKKKKKKKbK.",
					".KBBBBBBBBBBBBK.",
					"KBBBBBBBBBBBBBBK",
					"KKKKKKKKKKKKKKKK"
				},
				{	// PRANK_DISGUISE: glasses, nose and mustache
					"................",
					"..OOO......OOO..",
					".O..............",
					".KKKKK....KKKKK.",
					"KWWWWWKKKKWWWWWK",
					"KWKKWWK..KWWKKWK",
					"KWKKWWK..KWWKKWK",
					".KKKKKSSSSKKKKK.",
					"......SSSS......",
					"..OO.KSSSSK.OO..",
					".OOOOOKKKKOOOOO.",
					"OOOOOOOOOOOOOOOO",
					"O.OOOOOOOOOOOO.O",
					"..OOOOO..OOOOO..",
					"...OO......OO...",
					"................"
				},
				{	// PRANK_ALARM: a siren
					"R......RR......R",
					".R...KKKKKK...R.",
					"....KRRRRRRK....",
					"...KRWWRRRRrK...",
					"...KRWRRRRRrK...",
					"R..KRWRRRRRrK..R",
					"...KRRRYYRRrK...",
					"...KRRRYYRRrK...",
					"R..KRRRYYRRrK..R",
					"...KRRRYYRRrK...",
					"...KRRRRRRRrK...",
					"..KKKKKKKKKKKK..",
					".KGGGGGGGGGGGGK.",
					".KGDDDDDDDDDDGK.",
					".KKKKKKKKKKKKKK.",
					"................"
				},
				{	// PRANK_VINES
					"......KKKK......",
					".....KEEEEK.....",
					"....KEeKKEEK....",
					"....KEK..KEK....",
					"....KEK.KEEK....",
					".....K..KEeK....",
					"...KK..KEEK.....",
					"..KEEKKEEK......",
					".KEeEEEEK.......",
					"KEEKKEEKKK......",
					".KK.KEeKEEK.KK..",
					".....KEEKEEKEEK.",
					"......KEEKKEEKK.",
					"...KKKKEEEEEKK..",
					".KKOOOOKKKKOOOK.",
					"KOOOOOOOOOOOOOOK"
				},
				{	// PRANK_BOUNCE: his face, on the way up
					"....KKKKKKK.....",
					"...KSSSSSSSK....",
					"..KSWWSSSSSSK...",
					"..KSSSSSSSSSK...",
					"..KKKKKKKKKKK...",
					"..KBBWKKBBWKK...",
					"..KSKKSSKKSSK...",
					".OO.KSRRSSK.OO..",
					"OOOOKKRRKKOOOOO.",
					".OOOOOKKOOOOOO..",
					"..KOOWWWWOOOK...",
					"...KKSSSSKKK....",
					".....KKKK.......",
					"..W...WW...W....",
					"..WW......WW....",
					"...WWW.WWWW....."
				},
				{	// PRANK_SPRINGS
					"..KKKKKKKKKKKK..",
					".KRRWWWWRRRRRRK.",
					".KrrrrrrrrrrrrK.",
					"..KKKKKKKKKKKK..",
					"....KGGK........",
					".....KGGGKK.....",
					".......KKGGGK...",
					"........KGGK....",
					".....KKGGGK.....",
					"...KGGGKK.......",
					"....KGGK........",
					".....KGGGKK.....",
					".......KKGGGK...",
					"..KKKKKKKKKKKK..",
					".KYYWWYYYYYYYYK.",
					".KKKKKKKKKKKKKK."
				},
				{	// PRANK_WEIGHT
					"......KKKK......",
					".....KGKKGK.....",
					".....KK..KK.....",
					"...KKKKKKKKKK...",
					"..KGGDDDDDDDDK..",
					"..KGDDDDDDDDDK..",
					".KGDWDDWWDDWWDK.",
					".KGWWDWDDWWDDWK.",
					".KGDWDWDDWWDDWK.",
					".KGDWDWDDWWDDWK.",
					"KGDWWWDWWDDWWDDK",
					"KGDDDDDDDDDDDDDK",
					"KKKKKKKKKKKKKKKK",
					"................",
					".KKKKKKKKKKKKKK.",
					"KBBBBBBSSBBBRRRK"
				},
				{	// PRANK_SHRINK: from big to small
					"...KKKK.........",
					"..KBBBBK........",
					".KBBBBBBK.......",
					"KBBWWWWBBK......",
					"KBBWKWKBBK..R...",
					"KBBWKWKBBK..RR..",
					".KBSSSSBK.RRRRR.",
					"..KSSSSK....RR..",
					".KBBSSBBK...R...",
					"KBKBSSBKBK......",
					"KWKBSSBKWK..KK..",
					".K.KBBK.K..KBBK.",
					"...KBBK....KWWK.",
					"..KKKKKK...KSSK.",
					".KRRKKRRK..KBBK.",
					".KWWKKWWK..KRRK."
				},
				{	// PRANK_TIMBER: the axe, right in a log
					"..........KKK...",
					"........KKWWGK..",
					".......KWWGGGDK.",
					"......KWWGGGGDK.",
					"......KWGGGGDDK.",
					"......KWGGGDDK..",
					".....KKKWGDKK...",
					"....KOOKKKK.....",
					"...KOOKK........",
					"..KOOK.KKKKKKK..",
					".KOOKKKooooooYK.",
					"KOOKKooooooooYOK",
					"KKKKoooKoooooYOK",
					"..KooooooooKoYOK",
					"..KKooooKoooooYK",
					"....KKKKKKKKKKK."
				},
				{	// PRANK_STRIKE: and all of them down
					"...KK......KK...",
					"..KWWK....KWWK..",
					"..KRRK.KK.KRRK..",
					"..KWWKKWWKKWWK..",
					".KWWWWKRRKWWWWK.",
					".KWWWWKWWKWWWWK.",
					".KWWWKWWWWKWWWK.",
					"..KWWKWWWWKWWK..",
					"...KKKKKKKKKK...",
					"....KDDDDDDK....",
					"...KDWWDDDDDK...",
					"...KDWDDDDDDK...",
					"...KDDDDDDDDK...",
					"...KDDDDDDDDK...",
					"....KDDDDDDK....",
					".....KKKKKK....."
				},
				{	// PRANK_HAND: out of the ground
					"......KK..KK....",
					"...KKKWWKKWWK...",
					"..KWWKGGKKGGKKK.",
					"..KGGKGGKKGGKWWK",
					"..KGGKGGKKGGKGGK",
					"..KGGKGGKKGGKGGK",
					"..KGGGGGGGGGGGGK",
					"KKKGWWGGGGGGGGDK",
					"KWGKGWGGGRRGGGDK",
					"KGGGGGGGRYYRGGDK",
					".KGGGGGGRYYRGDK.",
					"..KGGGGGGRRGGDK.",
					"...KKGGGGGGGDK..",
					"oo..KDGGGGDDK.oo",
					"oooooKDDDDDKoooo",
					"oooooooooooooooo"
				},
				{	// PRANK_SWAP: one for the other
					"................",
					".........KK.....",
					".........KBK....",
					".KKKKKKKKKBBK...",
					".KBWWBBBBBBBBK..",
					".KBBBBBBBBBBBBK.",
					".KKKKKKKKKBBBK..",
					"....KK...KBBK...",
					"...KRK...KBK....",
					"..KRRKKKKKKKKKK.",
					".KRRRRRRRRWWRRK.",
					"KRRRRRRRRRRRRRK.",
					".KRRRKKKKKKKKKK.",
					"..KRRK..........",
					"...KRK..........",
					"....KK.........."
				},
				{	// PRANK_KNUCKLES: his fist
					"................",
					"...K....K.......",
					"..KWK..KWK......",
					"..KWK..KWK......",
					".KWWWKKWWWKK....",
					".KWWWWWWWWWWK...",
					"KWWKWWKWWKWWWKK.",
					"KWWKWWKWWKWWGRRK",
					"KWWKWWKWWKWWGRRK",
					"KWWKWWKWWKWWGRRK",
					"KGWWWWWWWWWWGRrK",
					"KGGWWKKKKWWGGRrK",
					".KGGWWWWWWGGGKK.",
					"..KGGGGGGGGGK...",
					"...KKKKKKKKK....",
					"................"
				},
				{	// PRANK_BANANA: only the peel
					"................",
					".......KK.......",
					"......KooK......",
					"......KYYK......",
					".....KYYYYK.....",
					".....KYWYOK.....",
					"....KYYWYYOK....",
					"....KYWKKYOK....",
					"..KKYWYKKYYOKK..",
					".KYYYYK..KYYYOK.",
					"KYWYYOK..KYYYYOK",
					"KYYYOK....KYYYYK",
					"KYOOK......KKYOK",
					".KKK.........KK.",
					"................",
					"................"
				},
				{	// PRANK_BADNIKS: by air mail
					".....KKKKKK.....",
					"...KKRWWWWRKK...",
					"..KRRRWWWWRRRK..",
					".KRRRWWWWWWRRRK.",
					".KKKRKWWWWKRKKK.",
					".G..K.KKKK.K..G.",
					"..G..........G..",
					"...G........G...",
					"....G.KKKK.G....",
					".....KRRRRK.....",
					"....KRWRRRRK....",
					"...KRWWKWWKRK...",
					"...KRWWKWWKRK...",
					"...KKRRRRRRKK...",
					"....KDKKKKDK....",
					"....KKK..KKK...."
				},
				{	// PRANK_BUTTONS: the wrong way round
					"................",
					"......KKKK......",
					"......KWWK......",
					"......KRRK......",
					"......KRRK......",
					"..KKKKKRRKKKKK..",
					".KWBBBBGGYYYYYK.",
					".KBBBBGGGGYYYOK.",
					".KBBBBGGGGYYYOK.",
					".KDBBBBGGYYYOOK.",
					"..KKKKKDDKKKKK..",
					"......KDDK......",
					"......KDDK......",
					"......KDDK......",
					"......KKKK......",
					"................"
				},
				{	// PRANK_CRASH: broken. Or is it?
					".KKKKKKKKKKKKKK.",
					".KGGGGGGGGGGGGK.",
					".KGBBBBBKBBBBGK.",
					".KGBWBWBKBWBWGK.",
					".KGBBWBBKKBWBGK.",
					".KGBWBWBBKWBWGK.",
					".KGBBBBBKKBBBGK.",
					".KGBBWWWKWWBBGK.",
					".KGBWBBBBKBWBGK.",
					".KGBBBBBBKBBBGK.",
					".KGGGGGGGGGGGGK.",
					".KKKKKKKKKKKKKK.",
					"......KGGK......",
					"....KKKGGKKK....",
					"....KGGGGGGK....",
					"....KKKKKKKK...."
				},
				{	// PRANK_HICCUPS: hic!
					"................",
					"..KKKKKKKKKKKK..",
					".KWWWWWWWWWWWWK.",
					"KWWWWWWWWWWWWWWK",
					"KWRWRWRRRWWRRWWK",
					"KWRWRWWRWWRWWWWK",
					"KWRRRWWRWWRWWWWK",
					"KWRWRWWRWWRWWWWK",
					"KWRWRWRRRWWRRWWK",
					"KWWWWWWWWWWWWWWK",
					".KWWWWWWWWWWWWK.",
					"..KKKWWWKKKKKK..",
					"....KWWK........",
					"....KWK.........",
					"....KK..........",
					"................"
				},
				{	// PRANK_DARK: somebody's out there
					"KKKKKKKKKKKKKKKK",
					"KKKKKKKKKKKKKKKK",
					"KKKKKKKKKKKKKKKK",
					"KKKYYKKKKKYYKKKK",
					"KKYYYYKKKYYYYKKK",
					"KKYRRYKKKYRRYKKK",
					"KKYRRYKKKYRRYKKK",
					"KKKYYKKKKKYYKKKK",
					"KKKKKKKKKKKKKKKK",
					"KKKKKKKKKKKKKKKK",
					"KKKKKKKKKYYKKYYK",
					"KYYKYYKKKYYKKYYK",
					"KYYKYYKKKKKKKKKK",
					"KKKKKKKKKKKKKKKK",
					"KKKKKKKKKKKKKKKK",
					"KKKKKKKKKKKKKKKK"
				},
				{	// PRANK_BEES: bzzz
					"................",
					"....KKK.KKK.....",
					"...KWWWKWWWK....",
					"...KWWGKWWGK....",
					"....KWWKWGK.....",
					"...KKKKKKKKKK...",
					"..KYYKKYYKKYYK..",
					"KKYYYKKYYKKYYYK.",
					".KYYYKKYYKKYWKYK",
					"KKYYYKKYYKKYKKYK",
					"..KYYKKYYKKYYYK.",
					"...KKKKKKKKKKK..",
					"....K..K..K.....",
					"................",
					"................",
					"................"
				},
				{	// PRANK_SCRIBBLES: not on the wall!
					"............KK..",
					"...........KRRK.",
					"..........KRRRRK",
					".........KWWRRDK",
					"........KWWWWDK.",
					".......KWWWWGK..",
					"......KWWWWGK...",
					".....KGWWWGK....",
					".....KGGGGK.....",
					".....KRGKK......",
					"....KRKK........",
					"....KK...R......",
					".RR.....RR..RR..",
					"R..R...R.R.R..R.",
					"....RRR..RR....R",
					"................"
				},
				{	// PRANK_WAWARIO: who?!
					"................",
					"....KKKKKKK.....",
					"...KOOYOYOOK....",
					"..KOOOYYYOOOK...",
					"..KOOOYOYOOOK...",
					".KKKKKKKKKKKKK..",
					".KSKKKSSSKKKSK..",
					"..KSSSSSSSSSK...",
					".KKKKSSSSSKKKK..",
					"KKKKKKSSSKKKKKK.",
					".KKKSSKKKSSKKK..",
					"..KSRRRRRRRSK...",
					"..KSRWWWWWRSK...",
					"...KSRRRRRSK....",
					"....KKKKKKK.....",
					"................"
				},
				{	// PRANK_KICK: a boot, and where it leads to
					"................",
					"..........KKKK..",
					".........KYYYYK.",
					"........KYWKKYYK",
					"KKKK....KYK..KYK",
					"KBBK....KYK..KYK",
					"KBBK..R.KYK..KYK",
					"KBBK....KYK..KYK",
					"KBBK.RR.KYK..KYK",
					"KBBKK...KYYKKYYK",
					"KOOOOKK..KYYYYK.",
					"KOOOOOOK..KKKK..",
					"KOOOOOOK........",
					"KKKKKKKK........",
					"................",
					"................"
				},
				{	// PRANK_WAWARIO_BOSS: him, with a crown he's made himself
					"..Y...Y...Y.....",
					"..YY.YYY.YY.....",
					"..YYYYYYYYY.....",
					"..YRYYBYYRY.....",
					".KKKKKKKKKKK....",
					".KSKKKSKKKSK.KKK",
					"..KSSSSSSSK.KWWW",
					".KKKSSSSKKK.KWWW",
					"KKKKKSSKKKKKKWWW",
					".KKSSKKKSKKKSWWW",
					"..KSRRRRRSKSSKWW",
					"..KSRWWWRSKSK.KK",
					"...KSRRRSKKK....",
					"....KKKKK.......",
					"................",
					"................"
				},
				{	// PRANK_WAWARIO_TAXES: a form, and his stamp on it
					"................",
					"..KKKKKKKKKKK...",
					"..KWWWWWWWWWK...",
					"..KBBBBBBBBWK...",
					"..KWWWWWWWWWK...",
					"..KWBBBBWBBWK...",
					"..KWWWWWWWWWK...",
					"..KWBBWBBKKKK...",
					"..KWWWWWKOOOOK..",
					"..KWRWRWKKOOKK..",
					"..KRRRRRWKOOK...",
					"..KRRWRRKOOOOK..",
					"..KWWWWKRRRRRRK.",
					"..KKKKKKKKKKKKK.",
					"................",
					"................"
				},
				{	// PRANK_WAWARIO_WINDOW: it was closed
					"................",
					".YYYYYYYYYYYYY..",
					".YKKKKKKKKKKKY..",
					".YKWBBBKBBBWKY..",
					".YKBBBBBBBWWKY..",
					".YKBBKBBBBKBKY..",
					".YKBWKBBKBBBKY..",
					".YKKBBBBBBKKKY..",
					".YKBBKBBBBBBKY..",
					".YKBWWKBBKWBKY..",
					".YKWWBBKBBWWKY..",
					".YKKKKKKKKKKKY..",
					".YYYYYYYYYYYYY.K",
					"..WK...KW...KWK.",
					".KWWK..WWK...K..",
					"................"
				},
				{	// PRANK_WAWARIO_PIN: with the ball next to it
					"................",
					"....KKKK........",
					"...KRRRRK.......",
					"...KWRWWK.......",
					"...KRRRRK.......",
					"....KWWK........",
					"...KWWWWK.......",
					"..KWWWWWWK.KKK..",
					"..KWWWWWSKKPPPK.",
					"..KWWWWWSKPPKPPK",
					"..KWWWWWSKPKPPPK",
					"..KWWWWWSKPPPPPK",
					"...KWWWSKKPPPPPK",
					"...KWWWSK.KPPPK.",
					"....KKKK...KKK..",
					"................"
				},
				{	// PRANK_NO_AIR: five, and counting
					"................",
					"......KKKKK.....",
					"....KKRRRRRKK...",
					"...KRRWWWWWRRK..",
					"...KRWRRRRRWRK..",
					"..KRRWRRRRRRRRK.",
					"..KRRWWWWWRRRRK.",
					"..KRRRRRRRWRRRK.",
					"..KRRRRRRRWRRRK.",
					"...KRWRRRRWRRK..",
					"...KRRWWWWRRK...",
					"....KKRRRRKK....",
					"..KK..KKKK...KK.",
					".KBBK...KK..KBBK",
					".KBBK..KBBK..KK.",
					"..KK....KK......"
				},
				{	// PRANK_WAWARIO_RING: a glove
					"................",
					"....KKKKKK......",
					"..KKRRRRRRKK....",
					".KRRWWRRRRRRK...",
					".KRWWRRRRRRRRK..",
					"KRRWRRRRRRRRRK..",
					"KRRRRRRRRRRRRK..",
					"KRRRKKRRRRRRRK..",
					"KRRKRRKRRRRRRK..",
					".KRRRRKRRRRRK...",
					".KKRRRRRRRRRK...",
					"..KKKKKKKKKK....",
					"..KWWWWWWWWK....",
					"..KWWYYYYWWK....",
					"..KWWWWWWWWK....",
					"...KKKKKKKK....."
				},
				{	// PARTNER: two are more fun
					"................",
					"...KKKK.........",
					"..KBBBBK..KKK...",
					".KBBBBBBKKOOOK..",
					"KBBWWKWWKOOOOOK.",
					"KBBWKKWKKOWKWKK.",
					"KBBWKKWKKOWKWKK.",
					".KBSSSSSKOWWWWK.",
					"..KSKKSK.KWKKWK.",
					"...KKKK...KKKK..",
					"..KBSSBK..KOOK..",
					".KWKBBKWKKWOOWK.",
					"..KKBBKK..KOOK..",
					"...KRRK...KRRK..",
					"..KRRKRRKKRKKRK.",
					"..KKKKKKKKKKKKK."
				},
				{	// LOCK
					"................",
					".....KKKKKK.....",
					"....KGGGGGGK....",
					"...KGGKKKKGGK...",
					"...KGK....KDK...",
					"...KGK....KDK...",
					"...KGK....KDK...",
					"..KKKKKKKKKKKK..",
					"..KYYYYYYYYYOK..",
					"..KYYYYKKYYYOK..",
					"..KYYYYKKYYYOK..",
					"..KYYYYKKYYYOK..",
					"..KYYYYYYYYYOK..",
					"..KOOOOOOOOOOK..",
					"..KKKKKKKKKKKK..",
					"................"
				},
				{	// VOUCHER
					"................",
					"................",
					"................",
					"KKKKKKKKKKKKKKKK",
					"KPPPPPPKPPPPPPPK",
					"KPPPPPPPPPYYYPPK",
					".KPRRRRKPYKKKYPK",
					".KPPPPPPPYKKYYPK",
					".KPRRRPKPYKKKYPK",
					".KPPPPPPPYKYYYPK",
					"KPPRRRRKPPYYYPPK",
					"KPPPPPPPPPPPPPPK",
					"KKKKKKKKKKKKKKKK",
					"................",
					"................",
					"................"
				},
				{	// UPGRADE_RADAR: a dish with waves
					"................",
					"..........B.B...",
					".......B...B.B..",
					"........B.B.B.B.",
					"..KK.....B.B.B..",
					".KGGK...K.B.B...",
					".KWGGK.KYK......",
					".KWGGGKKYK......",
					".KGWGGGKK.......",
					"..KGWGGGK.......",
					"...KGGGGGK......",
					"....KKGGGGK.....",
					"....KDKKKKK.....",
					"...KDDDK........",
					"..KDDDDDK.......",
					"..KKKKKKK......."
				},
				{	// UPGRADE_RADIO: with an antenna and a mustache for a speaker
					"............KK..",
					"...........KRRK.",
					"..........KGKK..",
					".........KGK....",
					"..KKKKKKKKKKKKK.",
					".KRRRRRRRRRRRRRK",
					".KRKKKKKKKKKKKrK",
					".KRKYYYYRYYYYKrK",
					".KRKKKKKKKKKKKrK",
					".KRROOKRRKOORRrK",
					".KROOOOKKOOOORrK",
					".KOOKOOOOOOKOOrK",
					".KOKRRKOOKRRKOrK",
					".KRRRRRKKRRRRRrK",
					"..KKKKKKKKKKKKK.",
					"................"
				},
				{	// UPGRADE_SAVINGS: a piggy bank with a ring going in
					"......KKKK......",
					".....KYYYYK.....",
					".....KYKKYK.....",
					".....KYKKYK.....",
					"......KKKK...KK.",
					"...KKKKKKKKKKSK.",
					"..KSSSSKKSSSSSK.",
					".KSWSSSSSSSKSSK.",
					"KSWSSSSSSSSSSSSK",
					"KSSSSSSSSSSSSKSK",
					"KSSSSSSSSSSSSKSK",
					"KSSSSSSSSSSSSSSK",
					".KSSSSSSSSSSSKK.",
					"..KSSKKKKKSSK...",
					"..KSSK...KSSK...",
					"..KKKK...KKKK..."
				},
				{	// UPGRADE_DISH: two of them
					"................",
					"................",
					"..KK......KK....",
					".KGGK..K.KGGK..K",
					".KWGGKKYKKWGGKKY",
					".KWGGGKK.KWGGGKK",
					".KGWGGGK.KGWGGGK",
					"..KGWGGGK.KGWGGG",
					"...KKGGGK..KKGGG",
					"....KKKK....KKKK",
					"...KBK.....KBK..",
					"...KBK.....KBK..",
					"..KBBBK...KBBBK.",
					"..KBBBKKKKKBBBK.",
					"..KKKKKKKKKKKKK.",
					"................"
				},
				{	// UPGRADE_LURE: a magnet
					"..K..........K..",
					".K.K...KK...K.K.",
					"K...K.K..K.K...K",
					"................",
					"..KKKK....KKKK..",
					"..KWWK....KWWK..",
					"..KGGK....KGGK..",
					"..KRRK....KRRK..",
					"..KRRK....KRRK..",
					"..KRRK....KRRK..",
					"..KRWRK..KRRrK..",
					"..KRWRRKKRRRrK..",
					"...KRWWRRRRrK...",
					"....KRRRRrrK....",
					".....KKKKKK.....",
					"................"
				},
				{	// UPGRADE_GOLD: a small badnik of gold, shining
					"...W............",
					"..WWW....KK.....",
					"...W....KOOK....",
					".....KKKKKKKK...",
					"...KKYYYYYYOOKK.",
					"..KYWWYYYYYYYOOK",
					".KYWWYYYYYYYYYOK",
					".KYWKKKYYYKKKYOK",
					".KYYKWWKYKWWKYOK",
					".KYYKWKKYKWKKYOK",
					".KYYYKKYYYKKYYOK",
					".KYYYYYYYYYYYOOK",
					"..KOYYKKKKKYOOK.",
					"W..KKOOOOOOOKK..",
					"WW..KKKKKKKKK...",
					"W..............."
				},
				{	// GADGET_ZAPPER: an egg with a mustache and a cannon
					"......KKKK......",
					"....KKWWWGKK....",
					"...KWWWWWWGGK...",
					"..KWWWWWWWWGGK..",
					"..KRRRRRRRRRrK..",
					".KKRKKRRRKKRrKK.",
					".KGRKWRRRKWRrGK.",
					".KGRRROOORRRrGK.",
					"..KOOOOKOOOOOK..",
					".KOOKOOOOOKOOOK.",
					"..K.KKKKKKK.KK..",
					"....KDDDDDK.....",
					".....KGGGK......",
					".....KBWBK......",
					"......KBK.......",
					".......K........"
				},
				{	// GADGET_OIL: a barrel that leaks
					"................",
					"....KKKKKKKK....",
					"...KOOOOOOOOK...",
					"...KKKKKKKKKK...",
					"...KOWOOOOOOK...",
					"...KOWOODOOOK...",
					"...KDDDDDDDDK...",
					"...KOWODDDOOK...",
					"...KOWODWDOOK...",
					"...KOOODDDOOK...",
					"...KDDDDDDDDK...",
					"...KOWOOOKKOK...",
					"...KKKKKKDDKK...",
					"..KKKKKKDDDDKKK.",
					".KDDWWDDDDDDDDDK",
					"..KKKKKKKKKKKKK."
				},
				{	// GADGET_FLICKY: a bird with a ring
					"................",
					".....KKKKK......",
					"....KBBBBBK.....",
					"...KBWKBBBBK....",
					"..OOBKKBBBBBK...",
					".OOOBBBBbBBBBK..",
					"...KPPBBbbBBBBK.",
					"...KPPPBbbbBBbK.",
					"...KPPPPBbbbbK..",
					"....KPPPPKKKK...",
					".....KKKKK......",
					"....KYYYYK......",
					"...KYK..KYK.....",
					"...KYK..KYK.....",
					"....KYYYYK......",
					".....KKKK......."
				},
				{	// GADGET_SHIELD: a bubble
					".....BBBBBB.....",
					"...BB......BB...",
					"..B..........B..",
					".B..WW........B.",
					".B.WW.........B.",
					"B..W...........B",
					"B..............B",
					"B..............B",
					"B..............B",
					"B..............B",
					"B...........W..B",
					".B.........WW.B.",
					".B........WW..B.",
					"..B..........B..",
					"...BB......BB...",
					".....BBBBBB....."
				},
				{	// PERK_FIRE: a flame
					"................",
					".......RR.......",
					"......RRR.......",
					"......RORR......",
					"...R.RROORR.....",
					"...RRROOOORR....",
					"..RRROOYOORRR...",
					"..RROOYYYOOORR..",
					".RROOOYYYYOORR..",
					".RROOYYWYYYORR..",
					".RROOYWWWYYORR..",
					".RROOYYWWYOORR..",
					"..RROOYYYYORR...",
					"...RROOOOORR....",
					".....RRRRR......",
					"................"
				},
				{	// PERK_MAGNET: a horseshoe
					"................",
					"..KKKKK..KKKKK..",
					"..KWWWK..KWWWK..",
					"..KGGGK..KGGGK..",
					"..KKKKK..KKKKK..",
					"..KRRrK..KRRrK..",
					"..KRRrK..KRRrK..",
					"..KRRrK..KRRrK..",
					"..KRRrK..KRRrK..",
					"..KRRrKKKKRRrK..",
					"..KRRRrrrRRRrK..",
					"...KRRRRRRRrK...",
					"....KRRRRRrK....",
					".....KKKKKK.....",
					"................",
					"................"
				},
				{	// PERK_MEGA: a big ball, spinning
					".....KKKKKK.....",
					"...KKBBBBBBKK...",
					"..KBBBWWBBBBBK..",
					".KBBWWBBBBBBbbK.",
					".KBWWBBBBBBBBbK.",
					"KBBWBBBBKKBBBbbK",
					"KBWWBBBKBBKBBbbK",
					"KBWBBBKBBBBKBbbK",
					"KBBBBBKBBKBKBbbK",
					"KBBBBBBKKBBKBbbK",
					"KBBBBBBBBBKBbbbK",
					".KbBBBBBKKBBbbK.",
					".KbbBBBBBBBbbbK.",
					"..KbbbbbbbbbbK..",
					"...KKbbbbbbKK...",
					".....KKKKKK....."
				},
				{	// PERK_BIRD: a Flicky
					"................",
					"......KKKK......",
					"....KKBBBBKK....",
					"...KBBBBBBBBK...",
					"..KBBBWWKBBBK...",
					"..KBBBWKKBBBOOK.",
					"..KBBBBWWBBBOOK.",
					"K.KBBBBBBBBBKK..",
					"KKBBbbbbBBWWK...",
					"KBBbbbbbbBWWK...",
					".KBbbbbbBWWWK...",
					"..KBbbbBWWWK....",
					"...KKWWWWKK.....",
					".....KOKOK......",
					"....KOOKOOK.....",
					"................"
				},
				{	// PERK_SHOES: red ones with a strap
					"................",
					"................",
					".....KKKKKK.....",
					".....KWWWWK.....",
					".....KWWWWK.....",
					".....KRRRRK.....",
					"....KRRRRRK.....",
					"....KRRRWWKKK...",
					"....KRRWWWRRRKK.",
					"...KRRRWWRRRRRRK",
					"...KRRRWWRRRRRRK",
					"...KrRRWWRRRRRRK",
					"...KrrrWWrrrrrrK",
					"...KWWWWWWWWWWWK",
					"....KKKKKKKKKKK.",
					"................"
				},
				{	// PERK_GLASS: a thick pane with a lock
					".KKKKKKKKKKKKKK.",
					"KBBBBBBBBBBBBBbK",
					"KBWWBBBBWBBBBBbK",
					"KBWBBBBWBBBBBBbK",
					"KBBBBBKKKKBBBBbK",
					"KBBBBKGGGGKBBBbK",
					"KBBBBKGKKGKBBBbK",
					"KBBBKKKKKKKKBBbK",
					"KBBBKYYYYYOKBBbK",
					"KBBBKYYKKYOKBBbK",
					"KBBBKYYKKYOKBBbK",
					"KBBBKYYYYYOKBBbK",
					"KBWBKKKKKKKKBBbK",
					"KWBBBBBBBBBBBBbK",
					"KbbbbbbbbbbbbbbK",
					".KKKKKKKKKKKKKK."
				},
				{	// PERK_SPARE: a ring and a plus
					"................",
					"....KKKKKK......",
					"..KKYYYYYYKK....",
					".KYYWWYYYYYOK...",
					".KYWYYKKYYYOK...",
					"KYYWYK..KYYYOK..",
					"KYYYK....KYYOK..",
					"KYYYK....KKKKKK.",
					"KYYYK....KWWWWK.",
					"KYYYYK.KKKWWWWKK",
					".KYYYYKKWWWWWWWW",
					".KOYYYYKWWWWWWWW",
					"..KKOOOKKKWWWWKK",
					"....KKKKKKWWWWK.",
					".........KWWWWK.",
					".........KKKKKK."
				},
				{	// PERK_SLOW: a clock
					"......KKKK......",
					".....KKYYKK.....",
					"...KKYYYYYYKK...",
					"..KYYWWWWWWYYK..",
					".KYWWWWKWWWWWOK.",
					".KYWWWWKWWWWWOK.",
					"KYWWWWWKWWWWWWOK",
					"KYWWWWWKWWWWWWOK",
					"KYWWWWWKKKKWWWOK",
					"KYWWWWWWWWWWWWOK",
					".KYWWWWWWWWWWOK.",
					".KYWWWWWWWWWWOK.",
					"..KOOWWWWWWOOK..",
					"...KKOOOOOOKK...",
					".....KKKKKK.....",
					"................"
				},
				{	// PERK_BOOM: an explosion
					".......R........",
					"..R....RR...R...",
					"...RR.ROR..RR...",
					"...ROORORROOR...",
					"....ROOOYOOR....",
					".RRROOYYYYOORR..",
					"..ROOYYWWYYOOOR.",
					"...ROYWWWWYOOR..",
					"RRROOYWWWWYOORR.",
					"..ROOYYWWYYOOR..",
					"...ROOYYYYOORR..",
					"..ROOROYOOROOR..",
					"..RR.RROOR.RRR..",
					".R....ROR....R..",
					".......R........",
					"................"
				},
				{	// PERK_HOLES: a sack that's leaking
					"................",
					".....KKKKKK.....",
					".....KPPSSK.....",
					"......KRRK......",
					".....KSSSSK.....",
					"....KPPSSSSK....",
					"...KPPSSSSSSK...",
					"..KPPSSKKSSSSK..",
					"..KPSSKDDKSSSK..",
					"..KPSSSKKSSSSK..",
					"..KSSSSSSSKKSK..",
					"...KSSSSSKDDK...",
					"....KKKKKKKK....",
					".........YO.....",
					"....YO..........",
					"...........YO..."
				}
			};

			uint32 getIconColor(char letter)
			{
				switch (letter)
				{
					case 'K':  return rgb(0x10101c);
					case 'W':  return rgb(0xffffff);
					case 'G':  return rgb(0xb0b8c8);
					case 'D':  return rgb(0x343a4c);
					case 'R':  return rgb(0xf03838);
					case 'r':  return rgb(0xa81828);
					case 'Y':  return rgb(0xffe038);
					case 'O':  return rgb(0xf09820);
					case 'B':  return rgb(0x48a8ff);
					case 'b':  return rgb(0x2050b0);
					case 'S':  return rgb(0xffc898);
					case 'P':  return rgb(0xf0dcb0);
					case 'o':  return rgb(0x9a6434);
					case 'E':  return rgb(0x48c838);
					case 'e':  return rgb(0xa0f060);
					default:   return 0;
				}
			}

			// How far inside of a hexagon with flat sides at the top and bottom; 0 at the edge
			inline float getHexagonDepth(float dx, float dy, float size)
			{
				dx = std::fabs(dx);
				dy = std::fabs(dy);
				return size * 0.866f - std::max(dy, dx * 0.866f + dy * 0.5f);
			}
		}


		const Theme& getTheme(int index)
		{
			return THEMES[clamp(index, 0, NUM_THEMES - 1)];
		}

		void Canvas::makeBackground(const Theme& theme)
		{
			// A fine grid in the dark, a bit of light from above, and lines like on an old display
			mBackground.resize(WIDTH * HEIGHT);
			for (int y = 0; y < HEIGHT; ++y)
			{
				for (int x = 0; x < WIDTH; ++x)
				{
					uint32 color = mix(theme.mBack, theme.mLine, std::max(34 - y / 5, 6));
					if (x % 8 == 0 || y % 8 == 0)
						color = mix(color, theme.mLine, 14);
					if (y % 2 == 1)
						color = mix(color, rgb(0x000000), 60);
					mBackground[x + y * WIDTH] = color;
				}
			}
		}

		void Canvas::freeBackground()
		{
			mBackground = std::vector<uint32>();
		}

		void Canvas::drawBackground(const Recti& rect)
		{
			const int x = std::max(rect.x, 0);
			const int width = std::min(rect.x + rect.width, WIDTH) - x;
			if (width <= 0 || mBackground.empty())
				return;
			for (int y = std::max(rect.y, 0); y < std::min(rect.y + rect.height, HEIGHT); ++y)
				memcpy(&mPixels[x + y * WIDTH], &mBackground[x + y * WIDTH], (size_t)width * 4);
		}

		void Canvas::fill(const Recti& rect, uint32 color)
		{
			const int x0 = std::max(rect.x, mClip.x);
			const int x1 = std::min(rect.x + rect.width, mClip.x + mClip.width);
			const int y1 = std::min(rect.y + rect.height, mClip.y + mClip.height);
			for (int y = std::max(rect.y, mClip.y); y < y1 && x0 < x1; ++y)
				std::fill(mPixels + x0 + y * WIDTH, mPixels + x1 + y * WIDTH, color);
		}

		void Canvas::blend(int x, int y, uint32 color, int alpha)
		{
			if (alpha > 0 && x >= mClip.x && y >= mClip.y && x < mClip.x + mClip.width && y < mClip.y + mClip.height)
				mPixels[x + y * WIDTH] = mix(mPixels[x + y * WIDTH], color, alpha + (alpha >> 7));
		}

		void Canvas::drawDisc(float centerX, float centerY, float radius, uint32 color, int strength)
		{
			drawLine(Vec2f(centerX, centerY), Vec2f(centerX, centerY), radius, color, strength);
		}

		void Canvas::drawLine(const Vec2f& from, const Vec2f& to, float radius, uint32 color, int strength)
		{
			const Vec2f along = to - from;
			const float square = along.x * along.x + along.y * along.y;
			for (int y = (int)(std::min(from.y, to.y) - radius) - 1; y <= (int)(std::max(from.y, to.y) + radius) + 1; ++y)
			{
				for (int x = (int)(std::min(from.x, to.x) - radius) - 1; x <= (int)(std::max(from.x, to.x) + radius) + 1; ++x)
				{
					const Vec2f position((float)x - from.x, (float)y - from.y);
					const float share = (square <= 0.0f) ? 0.0f : saturate((position.x * along.x + position.y * along.y) / square);
					const Vec2f difference = position - along * share;
					const float distance = std::sqrt(difference.x * difference.x + difference.y * difference.y);
					blend(x, y, color, (int)(saturate(radius + 0.5f - distance) * (float)strength));
				}
			}
		}

		void Canvas::drawPanel(const Recti& rect, uint32 neon, int lit, int cut, int corners)
		{
			const uint32 dark = mix(rgb(0x000000), neon, 44);
			const uint32 bright = mix(neon, rgb(0xffffff), 60);
			const uint32 top = mix(dark, neon, 16 + lit * 7 / 10);
			const uint32 bottom = mix(dark, neon, lit * 9 / 20);
			for (int y = 0; y < rect.height; ++y)
			{
				const int py = rect.y + y;
				if (py < 0 || py >= HEIGHT)
					continue;
				uint32 inside = mix(top, bottom, y * 256 / rect.height);
				if (py % 2 == 1)
					inside = mix(inside, rgb(0x000000), 34);
				for (int x = 0; x < rect.width; ++x)
				{
					const int px = rect.x + x;
					if (px < 0 || px >= WIDTH)
						continue;
					// The distance to the closest edge, in thirds of a pixel
					const int fromRight = rect.width - 1 - x;
					const int fromBottom = rect.height - 1 - y;
					int depth = std::min(std::min(x, fromRight), std::min(y, fromBottom)) * 3;
					if ((corners & TOP_LEFT) != 0)
						depth = std::min(depth, (x + y - cut) * 2);
					if ((corners & TOP_RIGHT) != 0)
						depth = std::min(depth, (fromRight + y - cut) * 2);
					if ((corners & BOTTOM_LEFT) != 0)
						depth = std::min(depth, (x + fromBottom - cut) * 2);
					if ((corners & BOTTOM_RIGHT) != 0)
						depth = std::min(depth, (fromRight + fromBottom - cut) * 2);
					if (depth < 0)
						continue;
					uint32& pixel = mPixels[px + py * WIDTH];
					pixel = (depth < 3) ? mix(rgb(0x000000), neon, 120) : (depth < 6) ? bright : (depth < 9) ? mix(inside, rgb(0x000000), 110) : inside;
				}
			}
		}

		void Canvas::drawHexagon(float centerX, float centerY, float size, uint32 neon, int lit, bool glow)
		{
			const uint32 dark = mix(rgb(0x000000), neon, 90);
			const uint32 bright = mix(neon, rgb(0xffffff), 70);
			const uint32 inside = mix(rgb(0x000000), neon, 30 + lit * 7 / 8);
			const int height = (int)(size * 0.866f) + 1;
			for (int y = (int)centerY - height; y <= (int)centerY + height; ++y)
			{
				if (y < 0 || y >= HEIGHT)
					continue;
				for (int x = (int)(centerX - size) - 1; x <= (int)(centerX + size) + 1; ++x)
				{
					if (x < 0 || x >= WIDTH)
						continue;
					const float depth = getHexagonDepth((float)x - centerX, (float)y - centerY, size);
					if (depth < 0.0f)
						continue;
					uint32& pixel = mPixels[x + y * WIDTH];
					if (!glow)
					{
						// Just an outline
						if (depth < 2.5f)
							pixel = mix(pixel, neon, (depth < 1.0f || depth >= 2.0f) ? 34 : 80);
					}
					else if (depth < 1.0f)
						pixel = mix(pixel, dark, 200);
					else if (depth < 2.6f)
						pixel = mix(dark, bright, 60 + lit * 3 / 4);
					else if (depth < 4.0f)
						pixel = mix(rgb(0x000000), neon, 60);
					else
						pixel = mix(inside, rgb(0xffffff), std::max((int)((centerY - (float)y) * 2.0f) * lit / 256, 0));		// Lit from above
				}
			}
		}

		void Canvas::drawPicture(const uint32* pixels, int size, int x0, int y0, int strength)
		{
			for (int y = 0; y < size; ++y)
			{
				for (int x = 0; x < size; ++x)
					blend(x0 + x, y0 + y, pixels[x + y * size], (int)(((pixels[x + y * size] >> 24) * (uint32)strength) >> 8));
			}
		}

		void Canvas::drawIcon(Icon icon, int x0, int y0, int strength, int scale)
		{
			if (icon == Icon::PRANK_VISIT || icon == Icon::PRANK_BOUNCE)
			{
				// The real one, if he's there. With that mustache, he's a bit wider than the others
				const Bitmap& face = getRobotnikIcon((icon == Icon::PRANK_VISIT) ? Mood::HAPPY : Mood::SHOCKED);
				for (int y = 0; y < ICON_SIZE * scale && !face.empty(); ++y)
				{
					for (int x = 0; x < face.getWidth() * scale; ++x)
					{
						const uint32 color = face.getPixel(x / scale, y / scale);
						if ((color >> 24) != 0)
							blend(x0 + x - (face.getWidth() - ICON_SIZE) * scale / 2, y0 + y, color, std::min(strength, 255));
					}
				}
				if (!face.empty())
					return;
			}
			for (int y = 0; y < ICON_SIZE; ++y)
			{
				for (int x = 0; x < ICON_SIZE; ++x)
				{
					const uint32 color = getIconColor(ICONS[(int)icon][y][x]);
					for (int k = 0; k < scale * scale && color != 0; ++k)
						blend(x0 + x * scale + k % scale, y0 + y * scale + k / scale, color, std::min(strength, 255));
				}
			}
		}

		void Canvas::drawText(Font& font, const Recti& rect, const std::string& text, int alignment, uint32 color)
		{
			Vec2i position;
			font.printBitmap(mTextBitmap, position, rect, text, alignment);
			for (int y = 0; y < mTextBitmap.getHeight(); ++y)
			{
				for (int x = 0; x < mTextBitmap.getWidth(); ++x)
				{
					const uint32 pixel = mTextBitmap.getPixel(x, y);
					if ((pixel >> 24) == 0)
						continue;
					const uint32 tinted = ((pixel & 0xff) * (color & 0xff) / 255) | (((pixel >> 8 & 0xff) * (color >> 8 & 0xff) / 255) << 8) | (((pixel >> 16 & 0xff) * (color >> 16 & 0xff) / 255) << 16);
					blend(position.x + x, position.y + y, tinted, (int)(pixel >> 24));
				}
			}
		}

		void Canvas::drawLabel(const Recti& rect, const std::string& text, uint32 color)
		{
			const int x = rect.x + (rect.width - pixelfont::getWidth(text.c_str())) / 2;
			const int y = rect.y + (rect.height - pixelfont::LETTER_HEIGHT) / 2;
			pixelfont::draw((uint32_t*)mPixels, WIDTH, HEIGHT, x, y, text.c_str(), color, rgb(0x080c18));
		}

		void Canvas::drawArrow(int centerX, int centerY, bool right, uint32 color)
		{
			for (int x = -4; x <= 4; ++x)
			{
				const int half = right ? (4 - x) : (x + 4);
				for (int y = -half * 3 / 4; y <= half * 3 / 4; ++y)
					blend(centerX + x, centerY + y, color, 255);
			}
		}

		void Canvas::drawRows(const Bitmap& bitmap, int firstRow, int rows, int x0, int y0, const Recti* clip, bool flip)
		{
			const int width = bitmap.getWidth();
			int left = std::max(mClip.x, 0);
			int top = std::max(mClip.y, 0);
			int right = std::min(mClip.x + mClip.width, (int)WIDTH);
			int bottom = std::min(mClip.y + mClip.height, (int)HEIGHT);
			if (nullptr != clip)
			{
				left = std::max(left, clip->x);
				top = std::max(top, clip->y);
				right = std::min(right, clip->x + clip->width);
				bottom = std::min(bottom, clip->y + clip->height);
			}
			const int fromX = std::max(left - x0, 0);
			const int toX = std::min(right - x0, width);
			const int fromY = std::max(top - y0, 0);
			const int toY = std::min(std::min(bottom - y0, rows), bitmap.getHeight() - firstRow);
			for (int y = fromY; y < toY; ++y)
			{
				const uint32* source = bitmap.getPixelPointer(0, firstRow + y);
				uint32* target = &mPixels[x0 + (y0 + y) * WIDTH];
				for (int x = fromX; x < toX; ++x)
				{
					const uint32 pixel = source[flip ? (width - 1 - x) : x];
					const uint32 alpha = pixel >> 24;
					if (alpha == 0xff)
						target[x] = pixel;
					else if (alpha != 0)
						target[x] = mix(target[x], pixel, (int)(alpha + (alpha >> 7)));
				}
			}
		}

		void Canvas::drawBitmap(const Bitmap& bitmap, int x0, int y0, Look look, uint32 color)
		{
			if (look == Look::NORMAL)
			{
				drawRows(bitmap, 0, bitmap.getHeight(), x0, y0);
				return;
			}
			const int width = bitmap.getWidth();
			const int height = bitmap.getHeight();
			const auto isSolid = [&](int x, int y)  { return x >= 0 && y >= 0 && x < width && y < height && (bitmap.getPixel(x, y) >> 24) != 0; };
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					uint32 pixel = bitmap.getPixel(x, y);
					const int alpha = (int)(pixel >> 24);
					if (alpha == 0)
						continue;
					if (look == Look::GOLD)
					{
						const int light = std::min((int)((pixel & 0xff) * 5 + (pixel >> 8 & 0xff) * 8 + (pixel >> 16 & 0xff) * 3) / 16 + 12, 255);
						pixel = (light < 128) ? mix(rgb(0x301800), rgb(0xe89810), light * 2) : mix(rgb(0xe89810), rgb(0xfffce0), (light - 128) * 2);
					}
					else if (look == Look::SILHOUETTE)
					{
						const bool edge = !isSolid(x - 1, y) || !isSolid(x + 1, y) || !isSolid(x, y - 1) || !isSolid(x, y + 1);
						pixel = edge ? mix(rgb(0x000000), color, 130) : mix(rgb(0x000000), color, 40);
					}
					blend(x0 + x, y0 + y, pixel, alpha);
				}
			}
		}

		void Canvas::drawDigits(int right, int y0, const std::string& text, uint32 color, bool ghosts)
		{
			// Which of the segments are on: top, upper left, upper right, middle, lower left, lower right, bottom
			static const uint8 SEGMENTS[10] = { 0x77, 0x24, 0x5d, 0x6d, 0x2e, 0x6b, 0x7b, 0x25, 0x7f, 0x6f };
			static const Recti BARS[7] = { Recti(1, 0, 4, 1), Recti(0, 1, 1, 4), Recti(5, 1, 1, 4), Recti(1, 5, 4, 1), Recti(0, 6, 1, 4), Recti(5, 6, 1, 4), Recti(1, 10, 4, 1) };
			const uint32 off = mix(rgb(0x000000), color, 40);
			int x = right;
			for (int k = (int)text.length() - 1; k >= 0; --k)
			{
				if (text[k] == ',')
				{
					x -= 3;
					fill(Recti(x, y0 + 10, 1, 1), color);
					fill(Recti(x, y0 + 11, 1, 1), color);
					continue;
				}
				x -= 8;
				const int digit = (text[k] >= '0' && text[k] <= '9') ? (text[k] - '0') : -1;
				for (int bar = 0; bar < 7; ++bar)
				{
					const bool on = (digit >= 0) && ((SEGMENTS[digit] >> bar) & 1);
					if (!on && !ghosts)
						continue;
					const Recti& rect = BARS[bar];
					fill(Recti(x + rect.x, y0 + rect.y, rect.width, rect.height), on ? color : off);
					if (on)		// A bit of glow
					{
						const bool flat = (rect.width > 1);
						for (int side = -1; side <= 1; side += 2)
						{
							for (int i = 0; i < 4; ++i)
								blend(x + rect.x + (flat ? i : side), y0 + rect.y + (flat ? side : i), color, 60);
						}
					}
				}
			}
		}
	}
}

#endif
