/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the wardrobe of "Eggspionage"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/pch.h"
#endif

#if defined(PLATFORM_3DS) || defined(N3DS_HOST_TEST)

#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSSpyHats.h"
	#include "oxygen/platform/3ds/N3DSSpyGame.h"
#else
	#include "N3DSSpyHats.h"
	#include "N3DSSpyGame.h"
#endif

#include <algorithm>
#include <cstring>


namespace n3ds
{
	namespace spygame
	{
		namespace hats
		{
			namespace
			{
				// Each one has its own colors. Row after row, and '.' is nothing
				struct Picture { const char* mPixels; const uint32_t* mColors; };
				const uint32_t COLORS_PARTY[] = { 0x480024, 0x902448, 0x904800, 0xd8486c, 0xd86c00, 0xfc6c90, 0xfc90b4, 0xfcb400, 0xfcd848, 0xfcd8d8, 0xfcfc6c, 0xfcfcb4 };
				const char* const PIC_PARTY =
					"........a........"
					".......aha......."
					"......allka......"
					".....ahlicha....."
					"......akcca......"
					"......ajhba......"
					"......ajjba......"
					"......ajlfa......"
					".....alljfca....."
					".....aljjgca....."
					"....ajjjjgeba...."
					"....ajjjjihba...."
					"...ajjjllifdba..."
					"...ajjlljgfdba..."
					"..aillljjgffcca.."
					"..ajjjjjjggheba.."
					".agjjjjjjiihdbba."
					"..ajjjjlliifdda.."
					"...aaaaaaaaaaa..."
					".................";
				const uint32_t COLORS_FLOWER[] = { 0x6c0024, 0x004800, 0x006c24, 0xb42448, 0x904800, 0x249024, 0xd86c00, 0xfc6c90, 0x48d848, 0xfc90b4, 0xfcb400, 0xfcd848, 0xb4fc90, 0xfcd8d8, 0xfcfcb4 };
				const char* const PIC_FLOWER =
					".......aaaa......"
					"....aaannnja....."
					"...annnnnnjnaa..."
					"..annnjnnjnnnja.."
					"..ajjjhjjhnnnjda."
					".annhhooolnjjhda."
					"annnjdooolkhhdda."
					"ajjjhhoolkgedjha."
					".ahhddklkgenjjhda"
					".annnjggeeenjhda."
					".ajjjhddehnnhda.."
					"aamhhddnjhjjhdiaa"
					"mmmmddjjhdhddiifb"
					"fiiffbhdddddffcbb"
					"aabbbbaaaaacbbbaa"
					"..aaaa.....aaaa.."
					".................";
				const uint32_t COLORS_CONE[] = { 0x480000, 0x902400, 0xd84800, 0x6c6c90, 0xfc6c00, 0x9090b4, 0xfc9024, 0xb4b4d8, 0xfcd890, 0xd8d8fc, 0xfcfcfc };
				const char* const PIC_CONE =
					"..................."
					"..................."
					"........aaa........"
					".......aiiba......."
					".......aiiea......."
					"......aiiieba......"
					"......akiieda......"
					"......akkkhda......"
					"......akkkjfa......"
					".....aiikkjcba....."
					".....aiiiigeba....."
					".....aiiiigeba....."
					"....ajkkiighdda...."
					"....akkkkkjhfda...."
					"....akkkkkjhfda...."
					"...aeiiiiigecbba..."
					"..aeeiiiiiggebeea.."
					".aeeecccccgceceeea."
					".accccccccccccccca."
					"..aaaaaaaaaaaaaaa..";
				const uint32_t COLORS_GAMER[] = { 0x000024, 0x000048, 0x00006c, 0x242490, 0x2448d8, 0x904800, 0x4890fc, 0xd89024, 0xfcb400, 0x90d8fc, 0xfcd848, 0xfcfcb4 };
				const char* const PIC_GAMER =
					"..............a.............."
					"...........aaajaaa..........."
					".........aallggckkaa........."
					".......aalllllhlkkkkaa......."
					"......alllllllhllkkkiia......"
					"....aallllllllhllkkkiibaa...."
					"...abbbbbbbbbbbbbbbbbbbbba..."
					"..abkkkkkkkkkkkkkkkkkkkkkba.."
					"..abccckccckckkkckccckcckba.."
					"..abckkkckckcckcckckkkckcba.."
					"..abckckccckckckckcckkcckba.."
					".akbckckckckckkkckckkkckcbfa."
					".akbccckckckckkkckccckckcbfa."
					"ajjjjbbbbbbbbbbbbbbbbbbbddcca"
					"ajjjjjjjjjgbbbbbbbeeddddddcca"
					"ajjjjjjjjjgggggeeeeeddddddcca"
					"addddjjjjjgggggeeeeedddddddda"
					".aaadddddddddddddddddddddaaa."
					"....aaaaaaadddddddaaaaaaa...."
					"...........aaaaaaa...........";
				const uint32_t COLORS_PROPELLER[] = { 0x00006c, 0x240024, 0x004800, 0x242490, 0x006c24, 0x2448d8, 0x904800, 0xd82424, 0x249024, 0xfc4848, 0xd86c00, 0x4890fc, 0x9090b4, 0x48d848, 0xfc9090, 0x90d8fc, 0xfcd848, 0xb4fc90, 0xfcfcb4 };
				const char* const PIC_PROPELLER =
					"....bbb.......bbb...."
					".bbbpplbbbbbbbpplbbb."
					"blpppplfdsskpppplfdab"
					"bflffffaaagglflffaaab"
					".bbbbbbbbbmbbbbbbbbb."
					".........bmb........."
					".......bbbmbbb......."
					"......booooojjb......"
					".....bsooooojjfb....."
					"....bssooooojjffb...."
					"...bsssooooojjffdb..."
					"..bqsssooooojjffdab.."
					"..bqsssoooojjjfddab.."
					"..bqsssoooojjjfddab.."
					".bnrrssooojjjhfdeccb."
					".bnrrrrrrrrnnniieccb."
					"..brrrrrrrrnnniiecb.."
					"...bbbbbbbbbbbbbbb...";
				const char* const PIC_PROPELLER2 =
					"........b...b........"
					".......bpbbblb......."
					"......bppssplfb......"
					"......blfaggfab......"
					".......bbbmbbb......."
					".........bmb........."
					".......bbbmbbb......."
					"......booooojjb......"
					".....bsooooojjfb....."
					"....bssooooojjffb...."
					"...bsssooooojjffdb..."
					"..bqsssooooojjffdab.."
					"..bqsssoooojjjfddab.."
					"..bqsssoooojjjfddab.."
					".bnrrssooojjjhfdeccb."
					".bnrrrrrrrrnnniieccb."
					"..brrrrrrrrnnniiecb.."
					"...bbbbbbbbbbbbbbb...";
				const uint32_t COLORS_CHEF[] = { 0x242448, 0x6c6c90, 0x9090b4, 0xb4b4d8, 0xd8d8fc, 0xfcfcfc };
				const char* const PIC_CHEF =
					".........aaa........."
					".......aaffeaa......."
					"...aaaaffffedcaaa...."
					"..affffffffedcfeea..."
					".affffefffeedcbfeda.."
					".affffeeeeedcbbfedba."
					".aeffeeddddcbbfedcba."
					".aeeeddcccbbbbeddcba."
					".acddccbbbbbcddcbbba."
					"..abbbbbcaaaccbbbba.."
					"...abfffcffeedcbba..."
					"....affffffeedcba...."
					"...aeffffffeedcbba..."
					"...aeffffffeedcbba..."
					"...acccffffeedccca..."
					"...afffffffcedcbba..."
					"...afffffffeedcbba..."
					"...afffffffeedccba..."
					"....aaaaaaaaaaaaa...."
					".....................";
				const uint32_t COLORS_STRAW[] = { 0x6c0000, 0x482400, 0xb40024, 0x904800, 0xd82424, 0xb46c24, 0xfc4848, 0xd86c00, 0xd89024, 0xfc9090, 0xfcb400, 0xfcd848, 0xfcfcb4 };
				const char* const PIC_STRAW =
					"............bbb............"
					"..........bbmilbb.........."
					".........bmmmmmllb........."
					"........bmmmmimllkb........"
					".......bmmmmmmmllkhb......."
					"......bmmmmmmimllkidb......"
					"......bmmmmmmmmllkhdb......"
					"...bbbgmimmmmilllkidabbb..."
					".bbmmmgjjjjjjjggeecaahhhbb."
					"bmmmmmjjjjjjjjggeecaahhhddb"
					"bmmmmmllllljkkkkkhhhhhhdddb"
					"bffmllllllkkkkkkhhhhhhddffb"
					".bbffffllkkkkkkhhhhhffffbb."
					"...bbbbfffffffffffffbbbb...";
				const uint32_t COLORS_EGGSHELL[] = { 0x482424, 0x48906c, 0x6cb46c, 0xb49090, 0xd8b490, 0xfcd8b4, 0xfcfcd8, 0xfcfcfc };
				const char* const PIC_EGGSHELL =
					".........aaa........."
					".......aahhhaa......."
					".....aahhhhhhgaa....."
					"....ahhhhhhhhcgfa...."
					"...ahhhhhhhhcccffa..."
					"...ahhhhhhhhcccffa..."
					"..ahhhhhhhhhhcgffea.."
					"..ahhhhhhhhhhggffea.."
					".ahhhhcchhhhgggffeda."
					".ahhhhcchhhhggccbeda."
					".ahhhhhhhhhhggccbeda."
					".ahhhhhhhhhgggccbeda."
					"aghhhhhhhhhgggffeedda"
					".agahahhahaggafaeadda"
					"..a.a.aa.a.aa.a.a.aa."
					".....................";
				const uint32_t COLORS_DETECTIVE[] = { 0x240000, 0x6c0000, 0x482400, 0x482424, 0x6c4824, 0xd82424, 0x904824, 0x906c48, 0xfc4848, 0xb46c48, 0xb49048, 0xb4906c, 0xfc9090, 0xd8b46c, 0xfcd890 };
				const char* const PIC_DETECTIVE =
					"........................"
					"..........aaaa.........."
					".........ammiba........."
					"........aalfbbaa........"
					".......aloolllnna......."
					"......alloolllnnea......"
					".....aolloolllnnhea....."
					"....alloollloohhnkda...."
					"....alloollloohhnkka...."
					"...allloollloohhnkkda..."
					"...aooolloollhnneeeea..."
					"...aooolloollhnneeeea..."
					"..aennnnlnonhhjngeccja.."
					".aeennnnnnnnnjjggeccjja."
					"..aaaaaannnnnjjgaaaaaa.."
					"........aaaaaaaa........";
				const uint32_t COLORS_HEADPHONES[] = { 0x000024, 0x6c0000, 0x242448, 0xb40024, 0x48486c, 0xd82424, 0x6c6c90, 0xfc4848, 0x9090b4, 0xfc9090, 0xd8d8fc, 0xfcfcfc };
				const char* const PIC_HEADPHONES =
					"......................"
					".......aaaaaaaa......."
					".....aakkkkkkigaa....."
					"....akkkkkkkkkigea...."
					"...akkkaaaaaaaaigea..."
					"...akka........agea..."
					"..akka..........agea.."
					".akka....aaaa....aeca."
					".akka...aiieeaa..aeca."
					".akka..aiijjecca.acca."
					".aka...aijjjhfca..aca."
					".aka..aeijjlhdcaa.aca."
					"..a...aehjlkgdbaa..a.."
					"......acfhhgdbaaa....."
					".......acdddbbaa......"
					".......accbbbaaa......"
					"........aaaaaaa......."
					".........aaaaa........";
				const uint32_t COLORS_CAPTAIN[] = { 0x000024, 0x00006c, 0x242448, 0x242490, 0x2448d8, 0x48486c, 0x904800, 0x6c6c90, 0xd86c00, 0x4890fc, 0x9090b4, 0xb4b4d8, 0xfcb400, 0xfcd848, 0xd8d8fc, 0xfcfcb4, 0xfcfcfc };
				const char* const PIC_CAPTAIN =
					"......................."
					".....aaaaaaaaaaaa......"
					"...aaqqqqqqqqqoolaa...."
					"..aqqqqqqqqqqqooolkaa.."
					".aqqqqqqqqqqqqoollkhha."
					"aoqqqqqqqqqqqooollkhha."
					"aooqqqqqqqoooollkkhhha."
					"alloooooooopppmkkhhhha."
					".akklllllllnpnghhhhha.."
					"..aajjjjjjjmmigddbba..."
					"...ajjjjjjjjggeddbba..."
					"...ajjjjjjjjjeeddbbaaa."
					"...appppppppnnmmigcccca"
					"....aaaaaffpccccccccca."
					".........aaacccccaaaa.."
					"............aaaaa......";
				const uint32_t COLORS_NEST[] = { 0x000000, 0x240000, 0x00006c, 0x482400, 0x242490, 0x2448d8, 0x6c4824, 0x904824, 0x6c6c90, 0xb46c48, 0x4890fc, 0x6c90b4, 0xfc9000, 0xb4b4d8, 0xd8b46c, 0x90d8d8, 0x90d8fc, 0xd8d8fc, 0xb4fcfc, 0xfcfcfc };
				const char* const PIC_NEST =
					".........b............."
					"........bfbb..........."
					".........bfkbb........."
					"........bqqqkfb........"
					".......bqqqqkfcb......."
					".....bbbqqqqaacbbb....."
					"....bttrkqqktemmmpb...."
					"...btttnkkkttrmsspb...."
					"...brtrneffrrnissplb..."
					"..booooooeonjjjsgjggb.."
					".bjoooojooojjohjhgggdb."
					"bhjjoojoojjojhjhhggdddb"
					"bghjjjjojjjhjhhgghddddb"
					".bhhhhhhjjhhhgghdddddb."
					"..bgggghghghgggdddddb.."
					"...bbgggggddgdddddbb..."
					".....bbbbbbbbbbbbb....."
					".......................";
				const uint32_t COLORS_TOPHAT[] = { 0x000000, 0x000024, 0x6c0000, 0x242448, 0xb40024, 0x48486c, 0xd82424, 0x6c6c90, 0xfc4848, 0x9090b4, 0xfc9090 };
				const char* const PIC_TOPHAT =
					"..........aaa.........."
					".....aaaaahhhaaaaa....."
					"....ahhhhhhhhhhhhha...."
					"...afjhhhhhhhhhhhbba..."
					"....ajjjjjjjffdddba...."
					"....ajjjjjjjffdddba...."
					"....ajjjjjjjffdddba...."
					"....ajjjjjjjffddbba...."
					"....ajjjjjjjffddbba...."
					"....ajjjjjjjffddbba...."
					"....afjjjjjjffddbba...."
					"....aijjjjjjffddbca...."
					"....aakkkkkkiigecaa...."
					"..aajjkkkkkkiigecddaa.."
					".ajjjjkkkkkkiigecdddda."
					"ajjjjffkkkkkiigdddddbba"
					"abbjfffffdddddddddbbbba"
					".aabbbbbdddddddbbbbbaa."
					"...aaaabbbbbbbbbaaaa...";
				const uint32_t COLORS_COWBOY[] = { 0x240000, 0x480000, 0x6c0000, 0x482400, 0x6c4824, 0xb42424, 0x904824, 0xd84848, 0xb46c48, 0xd8b46c, 0xfcd848, 0xfcfcb4 };
				const char* const PIC_COWBOY =
					"..........................."
					"..........................."
					"........aaaa...aaaa........"
					".......ajjjjaaaiigea......."
					"......ajjjjjjjjiigeda......"
					"......ajjjjjjjjiigeda......"
					".....aijjjjjjjjiigedda....."
					".aa..aijjjjjjjiiggedda..aa."
					"ajja.aijjjjjjjiiggedda.agga"
					".ajjaafhhhhhlkkffccbbaagga."
					"..aijjfhhhhhlkkffccbbggda.."
					"...aijfhhhhhlkkffccbbgda..."
					"....aaggjjjjjjiiiiieeaa...."
					"......aagggggeeeeeeaa......"
					"........aaaaaaaaaaa........"
					"...........................";
				const uint32_t COLORS_MUSHROOM[] = { 0x480000, 0x6c0000, 0xb40024, 0xd82424, 0xfc4848, 0xfc9090, 0xd8d8fc, 0xfcfcfc };
				const char* const PIC_MUSHROOM =
					"..........aaa.........."
					".......aaaeeeaaa......."
					".....aafffffeehdaa....."
					"....affffffffhhhdca...."
					"...afhhhhffffhhhddca..."
					"..affhhhhfffffheddcba.."
					".aeffhhhhffffeeeddccba."
					".aeffffffffffeeedggcba."
					".aehffffffhheeeehgggba."
					"aehhhfffffhhheeddggbbba"
					"aeeeffffffeheedddccbbba"
					".aaaeffeeeeeedddcccaaa."
					"....aaaaaaaaaaaaaaa...."
					".......................";
				const uint32_t COLORS_SANTA[] = { 0x480000, 0x6c0000, 0xb40024, 0xd82424, 0x6c6c90, 0xfc4848, 0x9090b4, 0xfc9090, 0xb4b4d8, 0xd8d8fc, 0xfcfcfc };
				const char* const PIC_SANTA =
					".......aaaaaa..........."
					".....aahhhhffaa........."
					"....ahhhhhhhffda........"
					"....ahhhhhhhfffda......."
					"...afhhhhhhhhffdda......"
					"..afffhhhhhhhfffda......"
					"..afdfhhhhhhhfffdca....."
					"..addfhhhhhhhhffddca...."
					".afdcfhhhhhhhhhffdca...."
					".adcbfhhhhhhhhhffdcca..."
					".akkjbhhhhhhhhhffddca..."
					".akkjihhhhhhhhhffddca..."
					"ajkjighhhhhhhhhffddcba.."
					"aiiigefhhhhhhhfffdccba.."
					".aeeekfhhhhhhfffddcceea."
					"..aaakkkkkkkkkjjjiigeea."
					"....akkkkkkkkkjjjiigeea."
					"....akkkkkkkkkjjjiigeea."
					".....aaaaaaaaaaaaaaaaa.."
					"........................";
				const uint32_t COLORS_PIRATE[] = { 0x000000, 0x000024, 0x242448, 0x48486c, 0x6c6c90, 0xd86c00, 0x9090b4, 0xfcb400, 0xb4b4d8, 0xfcd848, 0xd8d8fc, 0xfcfcb4, 0xfcfcfc };
				const char* const PIC_PIRATE =
					"........................."
					"..........aaaaa.........."
					"........aajjjjjaa........"
					".......alldddddjha......."
					"......algdddddcccha......"
					".....algddddddccccha....."
					"....algdddmmmkcccccha...."
					"...algddddkbkbecccccha..."
					"..alggddddiiieeccccccha.."
					".alggdddddckkkcccccccbfa."
					".algdddddcckkkccccccbbfa."
					".alldddddccccccccccbbhfa."
					"..aallldcccccccccchhhaa.."
					"....aalllljjjjjjhhhaa...."
					"......aaaaajjjaaaaa......"
					"...........aaa..........."
					".........................";
				const uint32_t COLORS_WIZARD[] = { 0x240024, 0x240048, 0x48246c, 0x6c24b4, 0x904800, 0x9048d8, 0xd86c00, 0xd890fc, 0xfcb400, 0xfcd848, 0xfcfc6c, 0xfcfcb4 };
				const char* const PIC_WIZARD =
					"........................"
					"........aa.............."
					".......ahha............."
					".......ahhfa............"
					".......ahhfda..........."
					".......ahhhfka.........."
					".......afhhfdba........."
					".......afhhhfdba........"
					".......afhhhfdkka......."
					".......afhhhffdba......."
					".......afhhhhfdcba......"
					".......ahkkhhfdcba......"
					"......afhhkhhfddbba....."
					"......afhhhhhfddcba....."
					"......ahhhhhhffdcbba...."
					"....aajlllllljjigeeaa..."
					"..aahhjlllllljjiggeccaa."
					".ahhhhjllllldjjiigecccba"
					".ahhhhfffffdddddcccccbba"
					".abbhfffffdddddccccbbbba"
					"..aabbbbbbbbbbbbbbbbbaa."
					"....aaaaaaabbbaaaaaaa...";
				const uint32_t COLORS_HALO[] = { 0xb46c00, 0xd86c00, 0xfcb400, 0xfcd848, 0xfcfcb4 };
				const char* const PIC_HALO =
					".......aaaaaaa......."
					"...aaaaeeeeeeeaaaa..."
					"..aeeeeeeeeeeddddda.."
					".aeeeeaaaaaaaaaddcca."
					".aeeaa.........aacca."
					".aeeedaaaaaaaaacccba."
					"..aedddddccccccbbba.."
					"...aaaaccccccbaaaa..."
					".......aaaaaaa.......";
				const uint32_t COLORS_CROWN[] = { 0x00006c, 0x6c0000, 0x004800, 0x6c2400, 0x904800, 0xfc4848, 0xd86c00, 0x4890fc, 0x48d848, 0xfc9090, 0xfcb400, 0x90d8fc, 0xfcd848, 0xb4fc90, 0xfcfcb4 };
				const char* const PIC_CROWN =
					"...................."
					"...................."
					".dd..............dd."
					"dlhd.dd..dd..dd.dlhd"
					"dhaddjfddniddjfddhad"
					".dd.dbbddicddbbd.dd."
					"..d.dod..dd..dkd.d.."
					".dmddooddooddkkdded."
					".dmddooddooddkkdded."
					".dodooodooomdkkgded."
					".dkkmmomookmkkggeed."
					".dooolhoojfmmlhgeed."
					".dkooaaoofbmmkageed."
					".dkkmmmmkkkkkgggeed."
					"..dddddddddddddddd.."
					"....................";
				const uint32_t COLORS_GOGGLES[] = { 0x240000, 0x002448, 0x482400, 0x904800, 0x246c90, 0xb46c48, 0xd86c00, 0x48b4d8, 0xfcb400, 0xd8b46c, 0xfcd848, 0x90fcfc, 0xfcfcb4, 0xfcfcfc };
				const char* const PIC_GOGGLES =
					"......................"
					"......aaaaa..aaaaa...."
					".....ammmkiaammmkia..."
					"....amlllhigmlllhida.."
					".aaakmnnlhbkmnnlhbdaa."
					"afjjkhllhebkhllhebdcca"
					"afjjjihhebbdihhebbdcca"
					".aaajggbbbddggbbbddaa."
					"....aadddddaaddddda..."
					"......aaaaa..aaaaa...."
					"......................";
				const uint32_t COLORS_GARLIC[] = { 0x482448, 0x906c48, 0x906c90, 0xb490b4, 0xb4b4d8, 0xd8d8d8, 0xd8d8fc, 0xfcfcd8, 0xfcfcfc };
				const char* const PIC_GARLIC =
					"...........a........."
					"..........aea........"
					".........agea........"
					".........agea........"
					".......aaiggeaa......"
					"....aaaiiigggeeaa...."
					"...aiiiiiidihhhfda..."
					"..aiiiiiiidihhffdca.."
					".ahiiiiiiidhhhffdcca."
					".ahiiiiiiidhhfffdcca."
					".ahhiiiiihdhhffddcca."
					".afhhhhhhhdfffddccca."
					".affhhhhhhdffddcccca."
					"..afffffffdfddcccca.."
					"...afffffddddcccca..."
					"....addddddccccca...."
					".....aacbcbcccaa....."
					".......aaaaaaa.......";
				const uint32_t COLORS_SPARK[] = { 0xb85408, 0xf88418, 0xe8bc80 };
				const char* const PIC_SPARK =
					".......aa......."
					".......bb......."
					".a.....bb.....a."
					"..bb...bb...bb.."
					"...bb..bb..bb..."
					"....bb.bb.bb...."
					".....bbbbbb....."
					"..bbbbccccbbbba."
					"abbbbbccccbbbb.."
					".....bbbbbb....."
					"....bb.bb.bb...."
					"...bb..bb..bb..."
					"..bb...bb...bb.."
					".a.....bb.....a."
					".......bb......."
					".......aa.......";
				const char* const PIC_SPARK2 =
					"................"
					".......aa......."
					"..a....bb....a.."
					"...b...bb...b..."
					"...bb..bb..bb..."
					"....bb.bb.bb...."
					".....bbbbbb....."
					"...bbbccccbbb..."
					".abbbbccccbbbba."
					".....bbbbbb....."
					"....bb.bb.bb...."
					"...bb..bb..bb..."
					"...b...bb...b..."
					"..a....bb....a.."
					".......aa......."
					"................";

				const Picture PICTURES[2][NUM_HATS] =
				{
					{ { "", nullptr }, { PIC_PARTY, COLORS_PARTY }, { PIC_FLOWER, COLORS_FLOWER }, { PIC_CONE, COLORS_CONE }, { PIC_GAMER, COLORS_GAMER }, { PIC_PROPELLER, COLORS_PROPELLER }, { PIC_CHEF, COLORS_CHEF }, { PIC_STRAW, COLORS_STRAW }, { PIC_EGGSHELL, COLORS_EGGSHELL }, { PIC_DETECTIVE, COLORS_DETECTIVE }, { PIC_HEADPHONES, COLORS_HEADPHONES }, { PIC_CAPTAIN, COLORS_CAPTAIN }, { PIC_NEST, COLORS_NEST }, { PIC_TOPHAT, COLORS_TOPHAT }, { PIC_COWBOY, COLORS_COWBOY }, { PIC_MUSHROOM, COLORS_MUSHROOM }, { PIC_SANTA, COLORS_SANTA }, { PIC_PIRATE, COLORS_PIRATE }, { PIC_WIZARD, COLORS_WIZARD }, { PIC_HALO, COLORS_HALO }, { PIC_CROWN, COLORS_CROWN }, { PIC_GOGGLES, COLORS_GOGGLES }, { PIC_GARLIC, COLORS_GARLIC }, { PIC_SPARK, COLORS_SPARK } },
					{ { "", nullptr }, { PIC_PARTY, COLORS_PARTY }, { PIC_FLOWER, COLORS_FLOWER }, { PIC_CONE, COLORS_CONE }, { PIC_GAMER, COLORS_GAMER }, { PIC_PROPELLER2, COLORS_PROPELLER }, { PIC_CHEF, COLORS_CHEF }, { PIC_STRAW, COLORS_STRAW }, { PIC_EGGSHELL, COLORS_EGGSHELL }, { PIC_DETECTIVE, COLORS_DETECTIVE }, { PIC_HEADPHONES, COLORS_HEADPHONES }, { PIC_CAPTAIN, COLORS_CAPTAIN }, { PIC_NEST, COLORS_NEST }, { PIC_TOPHAT, COLORS_TOPHAT }, { PIC_COWBOY, COLORS_COWBOY }, { PIC_MUSHROOM, COLORS_MUSHROOM }, { PIC_SANTA, COLORS_SANTA }, { PIC_PIRATE, COLORS_PIRATE }, { PIC_WIZARD, COLORS_WIZARD }, { PIC_HALO, COLORS_HALO }, { PIC_CROWN, COLORS_CROWN }, { PIC_GOGGLES, COLORS_GOGGLES }, { PIC_GARLIC, COLORS_GARLIC }, { PIC_SPARK2, COLORS_SPARK } }
				};

				const Info INFOS[NUM_HATS] =
				{
					{ "No hat", "Just as you are", 1, 0, 0, 0, 0, false, false },
					{ "Party hat", "Somebody has to have a birthday", 2, 17, 20, 4, 0, true, false },
					{ "Flower", "Smells better than the engine room", 3, 17, 17, 4, 0, true, false },
					{ "Traffic cone", "\"Borrowed\" from Launch Base", 4, 19, 20, 4, 0, true, false },
					{ "GAMER cap", "For gamers only. You know who you are", 5, 29, 20, 5, 0, false, false },
					{ "Propeller cap", "Tails approves. It doesn't fly, though", 6, 21, 18, 4, 0, true, true },
					{ "Chef's hat", "The dining hall needs you", 7, 21, 20, 4, 0, true, false },
					{ "Straw hat", "Angel Island is lovely this time of year", 8, 27, 14, 4, 0, true, false },
					{ "Eggshell", "Not quite hatched yet", 9, 21, 16, 6, 0, true, false },
					{ "Detective cap", "Elementary, my dear Tails", 10, 24, 16, 4, 0, true, false },
					{ "Headphones", "\"What? Who got captured?\"", 11, 22, 18, 11, -3, true, false },
					{ "Captain's cap", "Now everybody has to listen to you. Not", 12, 23, 16, 4, -1, true, false },
					{ "Nest", "Somebody moved in", 13, 23, 18, 4, 0, true, false },
					{ "Top hat", "For very fancy sabotage", 14, 23, 19, 4, 0, true, false },
					{ "Cowboy hat", "This ship ain't big enough for two spies", 15, 27, 16, 4, 0, true, false },
					{ "Mushroom", "Please don't bounce on it", 16, 23, 14, 4, 0, true, false },
					{ "Santa hat", "Ho ho ho! Free for everybody in December", 17, 24, 20, 4, 1, true, false },
					{ "Pirate hat", "The Tornado has been boarded", 18, 25, 17, 4, 0, true, false },
					{ "Wizard's hat", "\"I put on my robe and...\"", 20, 24, 22, 4, 0, true, false },
					{ "Halo", "\"Me? The spy? Never!\"", 22, 21, 9, -5, 0, true, false },
					{ "Crown", "King of the ship", 25, 20, 16, 4, 0, true, false },
					{ "Pilot's goggles", "A certain doctor misses them", 30, 22, 11, 5, -1, true, false },
					{ "Garlic", "A gift from a great admirer of himself", 0, 21, 18, 4, 0, true, false },
					{ "Little spark", "It just likes to be around", 0, 16, 16, -9, 0, true, true },
				};
			}


			const Info& getInfo(int hat)
			{
				return INFOS[(hat >= 0 && hat < NUM_HATS) ? hat : 0];
			}

			void paint(int hat, int frame, uint32_t* outPixels)
			{
				const Info& info = getInfo(hat);
				if (info.mWidth == 0)
					return;
				const Picture& picture = PICTURES[frame & 1][hat];
				for (int k = 0; k < info.mWidth * info.mHeight; ++k)
				{
					const char letter = picture.mPixels[k];
					const uint32_t rgb = (letter == '.') ? 0 : picture.mColors[(letter >= 'a') ? (letter - 'a') : (letter - 'A' + 26)];
					outPixels[k] = (letter == '.') ? 0 : (0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16));
				}
			}

			bool isUnlocked(int hat, const Record& record, int month)
			{
				if (hat < 0 || hat >= NUM_HATS)
					return false;
				switch (hat)
				{
					case GARLIC:	return record.mVisits >= 3;
					case SPARK:		return record.mCrewWins > 0 && record.mSpyWins > 0 && record.mOtherWins > 0;
					case SANTA:		if (month == 12)  return true;  break;
					default:		break;
				}
				return getLevel(record.mXp) >= INFOS[hat].mLevel;
			}

			std::string getHint(int hat)
			{
				if (hat == GARLIC)
					return "It smells like somebody you'll meet";
				if (hat == SPARK)
					return "Win with everybody: the crew, the spies, and neither";
				return "Level " + std::to_string(getInfo(hat).mLevel);
			}

			uint8_t getForCpu(uint32_t seed, int seat)
			{
				uint32_t value = seed ^ ((uint32_t)(seat + 1) * 0x9e3779b9);
				value ^= value >> 15;
				value *= 0x85ebca6b;
				value ^= value >> 13;
				return ((value & 0xff) < 80) ? (uint8_t)(1 + (value >> 8) % (GOGGLES)) : (uint8_t)NONE;		// Nearly every third one, but not the secret ones
			}

			// Each level takes a little longer than the one before
			static uint32_t getStep(int level)
			{
				return std::min<uint32_t>(50 + (uint32_t)(level - 1) * 15, 350);
			}

			uint32_t getXpFor(int level)
			{
				uint32_t sum = 0;
				for (int k = 1; k < level; ++k)
					sum += getStep(k);
				return sum;
			}

			int getLevel(uint32_t xp)
			{
				int level = 1;
				while (level < MAX_LEVEL && xp >= getStep(level))
				{
					xp -= getStep(level);
					++level;
				}
				return level;
			}
		}
	}
}

#endif
