/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what Robotnik does on his visits (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikland.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace visitjobs
	{
		namespace
		{
			using namespace pranktools;
			using gearsounds::Sound;
			using robotnikraid::Visitor;

			// ----- Pictures -----

			// All of it drawn for this. One letter for each color, see "getColor"
			const char* const BANANA_ART[] =
			{
				".......kk.......",
				"......kbbk......",
				"......kyyk......",
				".....kyYyyk.....",
				"..kkkyYyoyykkk..",
				".kyyYYykkoyyyyk.",
				"kyYyyok..koyyYyk",
				"kyyokk....kkoyyk",
				"kkkk........kkkk"
			};
			const char* const PIZZA_ART[] =
			{
				"kkkkkkkkkkkkkkkkkkkkkkkk",
				"kwwwwwwwwwwwwwwwwwwwwwwk",
				"kwrrwrrrwrrrwrrrwwrwwwwk",
				"kwrwrwrwwwrwwwrwwrwrwwwk",
				"kwrrwwrwwrwwwrwwwrrrwwwk",
				"kwrwwrrrwrrrwrrrwrwrwwwk",
				"kwwwwwwwwwwwwwwwwwwwwwwk",
				"kttttttttttttttttttttttk",
				"kkkkkkkkkkkkkkkkkkkkkkkk"
			};
			const char* const HOOK_ART[] =
			{
				"..kk....",
				".kssk...",
				"..ksk...",
				"..ksk...",
				"..ksk..k",
				"..ksk.kk",
				"..kskksk",
				"..ksssk.",
				"...kkk.."
			};
			const char* const NOZZLE_ART[] =
			{
				"....kkkkkkkk....",
				"...kssssssddk...",
				"...kswsssssdk...",
				"..kssssssssddk..",
				"..krrrrrrrrrrk..",
				".kswsssssssssdk.",
				".kssssssssssddk.",
				"kkkkkkkkkkkkkkkk",
				"kd.d..d..d..d.dk"
			};
			const char* const BAG_ART[] =
			{
				".........kkkkkk.........",
				"......kkkbbbbbbkkk......",
				"....kkbbbbbtttbbbbkk....",
				"...kbbbbbttttttbbbbbk...",
				"..kbbbbbtttttttttbbbbk..",
				".kbbbbbttttwttttttbbbbk.",
				".kbbbbbttttttttttttbbbk.",
				"kbbbbbkkkttttkkkttttbbbk",
				"kbbbbkwwwkttkwwwkttttbbk",
				"kbbbbkwkwkttkwkwkttttbbk",
				"kbbbbtkkkttttkkktttttbbk",
				".kbbbbttttttttttttttbbk.",
				".kbbbbtttkkkkkttttttbbk.",
				"..kbbbbtttttttttttbbbk..",
				"...kbbbbbtttttttbbbbk...",
				"....kkbbbbbbbbbbbbkk....",
				"......kkkbbbbbbkkk......",
				".........kkkkkk........."
			};
			const char* const BALLOON_ART[] =
			{
				"....kkkkk....",
				"..kkssssskk..",
				".ksswwsssssk.",
				".kswwsssssdk.",
				"kssswsssssddk",
				"ksssssssssddk",
				"ksssssssssddk",
				"ksssssssssddk",
				".kssssssssdk.",
				".kssssssdddk.",
				"..kssssdddk..",
				"...kksddkk...",
				".....kdk.....",
				"....kdddk....",
				"....kkkkk...."
			};
			const char* const PARACHUTE_ART[] =
			{
				"...........kkkkkkkk...........",
				".......kkkkrrrwwrrrkkkk.......",
				".....kkrrrwwrrwwrrwwrrrkk.....",
				"...kkrrrrwwwrrwwrrwwwrrrrkk...",
				"..krrrrrwwwrrrwwrrrwwwrrrrrk..",
				".krrrrrrwwwrrrwwrrrwwwrrrrrrk.",
				".krrrrrwwwwrrrwwrrrwwwwrrrrrk.",
				"krrrrrrwwwrrrrwwrrrrwwwrrrrrrk",
				"krrrkkkwwwkkkrwwrkkkwwwkkkrrrk",
				"kkkk...kkk...kwwk...kkk...kkkk",
				".s.......s....kk....s.......s.",
				"..s.......s........s.......s..",
				"...ss......s......s......ss...",
				".....ss....s......s....ss.....",
				".......ss...s....s...ss.......",
				".........ss.s....s.ss.........",
				"...........ss....ss...........",
				".............s..s.............",
				"..............ss.............."
			};
			const char* const BLOB_ART[] =
			{
				"...kkkk...",
				".kksssskk.",
				".kswwsssk.",
				"kswwssssdk",
				"ksssssssdk",
				"ksssssssdk",
				"kssssssddk",
				".kssssddk.",
				".kkddddkk.",
				"...kkkk..."
			};
			const char* const BALL_ART[] =
			{
				"......kkkkkk......",
				"....kkaswaswkk....",
				"...kaskkaskaskk...",
				"..kwwaskwwaskwdk..",
				".kkkkkkkkkkkkkkkk.",
				".kaskwwaskaaskwdk.",
				"kwwakwwwakwwakaadk",
				"kkkkkkkkkkkkkkkkkk",
				"kwaskaaskwwaskaadk",
				"kaaskwwwkaaaskwddk",
				"kkkkkkkkkkkkkkkkkk",
				"kwwakaaakwwwakaddk",
				".kaskwwskaaaskddk.",
				".kkkkkkkkkkkkkkkk.",
				"..kaskwwwkaaskdk..",
				"...kkskaaskwdkk...",
				"....kkkssdddkk....",
				"......kkkkkk......"
			};
			const char* const SIGN_ART[] =
			{
				".....kkkkkkkk.....",
				"...kkrrrrrrrrkk...",
				"..krrrrrrrrrrrrk..",
				".krrrwwwwwwwwrrrk.",
				".krrwwwwwwwwwwrrk.",
				"krrwwkkkkkkkwwwrrk",
				"krrwwkkwwwwwwwwrrk",
				"krrwwkkkkkkkwwwrrk",
				"krrwwwwwwwkkkwwrrk",
				"krrwwwwwwwwkkwwrrk",
				"krrwwkkwwwkkkwwrrk",
				"krrwwwkkkkkkwwwrrk",
				".krrwwwwwwwwwwrrk.",
				".krrrwwwwwwwwrrrk.",
				"..krrrrrrrrrrrrk..",
				"...kkrrrrrrrrkk...",
				".....kkkkkkkk.....",
				"........ks........",
				"........ks........",
				"........ks........",
				"........ks........",
				"........ks........",
				"........ks........",
				"........ks........"
			};
			const char* const MUSTACHE_ART[] =
			{
				"k.....................k",
				"kkk.....kkk.kkk.....kkk",
				"kookk.kkoookoookk.kkook",
				".koookkooooooooookooook",
				".kkooooooookooooooookk.",
				"..kkooooookkkoooooook..",
				"....kkkkkk...kkkkkkk..."
			};
			// A beetle, or "a bug, and it's meant to be there"
			const char* const BUG_1_ART[] =
			{
				".......k....k...",
				"........k..k....",
				"...kkkkkkkkk....",
				"..kccgcckwwwk...",
				".kcgccccckwkwk..",
				"kccccgccckwkwk..",
				"kcgccccccckkkkk.",
				"kccccgcccckuuuk.",
				".kccccccckuuuk..",
				"..kkkkkkkkkkk...",
				"..k..k...k..k...",
				".kk.kk..kk.kk..."
			};
			const char* const BUG_2_ART[] =
			{
				"......k....k....",
				".......k..k.....",
				"...kkkkkkkkk....",
				"..kccgcckwwwk...",
				".kcgccccckwkwk..",
				"kccccgccckwkwk..",
				"kcgccccccckkkkk.",
				"kccccgcccckuuuk.",
				".kccccccckuuuk..",
				"..kkkkkkkkkkk...",
				"...k..k.k...k...",
				"...kk.kkkk..kk.."
			};
			const char* const TOASTER_1_ART[] =
			{
				"....kkkkkkkkkk....",
				"..kkssssssssdkk...",
				".kskkkkkkkkkkssk..",
				".ksssssssssssddkkk",
				"ksssswwssswwssdksk",
				"kssswkkwswkkwsdksk",
				"kssswkkwswkkwsdkkk",
				"kssssswssswssddk..",
				"ksssrrssssrrssdk..",
				"kssssskkkksssddk..",
				"kdssssssssssdddk..",
				".kkkkkkkkkkkkkk...",
				"..kbk......kbk....",
				"..kkk......kkk...."
			};
			const char* const TOASTER_2_ART[] =
			{
				"....kkkkkkkkkk....",
				"..kkssssssssdkk...",
				".kskkkkkkkkkkssk..",
				".ksssssssssssddk..",
				"ksssswwssswwssdk..",
				"ksskkkwwswwkkkdkkk",
				"kssswkkwswkkwsdksk",
				"kssssswssswssddkkk",
				"ksssrrskkksrrssdk.",
				"kssssskwwwksssddk.",
				"kdssssskkkssdddk..",
				".kkkkkkkkkkkkkk...",
				"..kbk......kbk....",
				"..kkk......kkk...."
			};
			const char* const TOAST_ART[] =
			{
				".kkkkkkkk.",
				"kbbbbbbbbk",
				"kbttttttbk",
				".kttytttk.",
				".kttttytk.",
				".ktyttttk.",
				".kttttttk.",
				".kbbbbbbk.",
				"..kkkkkk.."
			};
			const char* const PLANE_ART[] =
			{
				"kk....................",
				"kwkkk.................",
				".kwwwkkk..............",
				".kswwwwwkkk...........",
				"..kswwwwwwwkkk........",
				"..kssswwkkwwwwkkk.....",
				"...kssssskwkwwwwwkkk..",
				"...kddsssssswwwwwwwwkk",
				"....kddddsssssskkkkk..",
				"....kkkkkddddkk.......",
				"........kkkk.........."
			};
			// His very own Egg Mobile. It says so
			const char* const CARTON_ART[] =
			{
				"kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk",
				"kttttttttttttttttttttttttttttttttttttttk",
				"kbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbk",
				".kttttttttttttttttttttttttttttttttttttk.",
				".kttrrrrttrrrttrrrttttttttrttttttrttttk.",
				".kttrttttrttttrttttttttttttrttttrtttttk.",
				".kttrrrttrtrrtrtrrttrrrrttttrttrttttttk.",
				".kttrttttrttrtrttrtttttttttttrrtttttttk.",
				".kttrrrrttrrrttrrrtttttttttrrttrrtttttk.",
				".kttttttttttttttttttttttttttttttttttttk.",
				".ktttttkkkkttttttttttttttttttkkkkttttbk.",
				".kttttkddddkttttttttttttttttkddddktttbk.",
				".ktttkddkkddkttttttttttttttkddkkddkttbk.",
				".kbbbkddkkddkbbbbbbbbbbbbbbkddkkddkbbbk.",
				".kkkkkkddddkkkkkkkkkkkkkkkkkkddddkkkkkk.",
				"........kkkk..................kkkk......"
			};
			const char* const RING_ART[] =
			{
				".....oooooo.....",
				"...ooYYYYYyoo...",
				"..ooYYYYYyyyoo..",
				".ooYYYYYyyyyyoo.",
				".oYYYYooooyyyyo.",
				"oYYYYo....oyyyyo",
				"oYYYo......oyyoo",
				"oYYYo......oyooo",
				"oYYyo......ooooo",
				"oYyyo......ooooo",
				"oyyyyo....oooooo",
				".oyyyyooooooooo.",
				".ooyyyyyooooooo.",
				"..ooyyyooooooo..",
				"...ooyooooooo...",
				".....oooooo....."
			};
			const char* const NOTE_ART[] = { "...kkkk", "...kyyk", "...kkyk", "...k.kk", "...k...", ".kkk...", "kyyk...", "kyyk...", ".kk...." };

			const char* const HAT_ART[] =
			{
				"...kkkkkkkkkkkk...",
				"...kuukkkkkkkkk...",
				"...kuuukkkkkkkk...",
				"...kuuukkkkkkkk...",
				"...kuuukkkkkkkk...",
				"...kuuukkkkkkkk...",
				"...krrrrrrrrrrk...",
				"...krrrrrrrrrrk...",
				"kkkuuuukkkkkkkkkkk",
				"kuuuuuukkkkkkkkkkk",
				".kkkkkkkkkkkkkkkk."
			};
			const char* const CONE_ART[] =
			{
				"kkkkkkkkkkkkk",
				"kttbttbttbttk",
				".kbttbttbttk.",
				".kttbttbttbk.",
				"..kttbttbtk..",
				"..ktbttbttk..",
				"...kttbttk...",
				"...kbttbtk...",
				"....kttbk....",
				"....ktbtk....",
				".....ktk.....",
				".....ktk.....",
				"......k......"
			};
			const char* const SCOOP_ART[] =
			{
				"....kkkkkkk....",
				"..kkwwwwwsskk..",
				".kwwwwwwwwsssk.",
				".kwwwwwwwwsssk.",
				"kwwwwwwwwwssssk",
				"kwwwwwwwwsssssk",
				"kwwwwwwwssssddk",
				"kswwwwssssssddk",
				".ksskssskssskk.",
				"..kk.kkk.kkk..."
			};
			const char* const CHICK_1_ART[] =
			{
				"....kkkkk....",
				"...kyYYyyk...",
				"..kyYYyyyyk..",
				"..kyyykyykk..",
				"..kyyyyyyook.",
				".kkyyyyyykkk.",
				"kyykyyyyyyk..",
				"kyyykyyyyyk..",
				".kyyyyyyyok..",
				"..kkyyyookk..",
				"....koko.....",
				"....oo.oo...."
			};
			const char* const CHICK_2_ART[] =
			{
				"....kkkkk....",
				"...kyYYyyk...",
				"..kyYYyyyyk..",
				"..kyyykyykk..",
				".kkyyyyyyook.",
				"kyykyyyyykkk.",
				"kyyykyyyyyk..",
				".kyyyyyyyyk..",
				".kyyyyyyyok..",
				"..kkyyyookk..",
				"...ko..ok....",
				"..oo....oo..."
			};
			const char* const EGG_ART[] =
			{
				"....kkk....",
				"...kwwwk...",
				"..kwwwssk..",
				".kwwwwssk..",
				".kwwwwwssk.",
				"kwwwwwwsssk",
				"kwwwwwwsssk",
				"kwwwwwssssk",
				"kswwwwsssdk",
				".kssssssdk.",
				".kkssssdkk.",
				"...kkkkk..."
			};
			const char* const DUCK_ART[] =
			{
				".....kkkkk.......",
				"....kyYYyyk......",
				"...kyYYyyyyk.....",
				"...kyyykwyyk.....",
				"...kyyykkyykkk...",
				"...kyyyyyyoooook.",
				"....kyyyyykkoook.",
				".kk..kyyyyk.kkk..",
				"kyyk.kyyyyyk.....",
				"kyyykyyyyyyyk....",
				"kyyyyyyyyyyyyk...",
				"kyyyyYYyyyyyyk...",
				".kyyyyYYYyyyok...",
				".kyyyyyyyyyook...",
				"..kkyyyyyoookk...",
				"....kkkkkkkk....."
			};
			const char* const KETTLE_ART[] =
			{
				"......kkkk..........",
				".....kddddk.........",
				"....kkkkkkkk........",
				"...kddkkkkddk.......",
				"..kdk..kk..kdk......",
				"..kk.kkrrkk.kk..kk..",
				"...kkrwrrrrkk..krrk.",
				"..krwwrrrrrrrkkrrk..",
				".krwwrrrrrrrrrkrrk..",
				".krwrrrrrrrrrrrrk...",
				"krrwrwwrrwwrrrrk....",
				"krrrrwkrrwkrrrk.....",
				"krrrrwkrrwkrrrk.....",
				"krrrrrrkkrrrrrk.....",
				".krrrrrrrrrrrk......",
				".krrrrrrrrrrrk......",
				"..kkkkkkkkkkk......."
			};
			const char* const PRINTER_ART[] =
			{
				".....kkkkkkkkkkkk.....",
				".....kwwwwwwwwwwk.....",
				".....kwaaaaawwwwk.....",
				".....kwwwwwwwwwwk.....",
				".....kwaaaaaaaawk.....",
				".kkkkkwwwwwwwwwwkkkkk.",
				"kssssskkkkkkkkkksssssk",
				"kswwwwwwwwwwwwwwwwwssk",
				"kswwkkwwwwwwkkwwwcwssk",
				"kswwkkwwwwwwkkwwwwwsdk",
				"kssssssssssssssssssddk",
				"ksskkkkkkkkkkkkkkssddk",
				"kssk............kssddk",
				"ksskwwwwwwwwwwwwkssddk",
				".kkkwwwwwwwwwwwwkkkkk.",
				"...kwwwwwwwwwwwwk.....",
				"...kkkkkkkkkkkkkk....."
			};
			const char* const FLOWER_ART[] =
			{
				"...kkk.kkk...",
				"..kwwskwwsk..",
				"..kwwskwwsk..",
				".kkkkyyykkkk.",
				"kwwskyyykwwsk",
				"kwwskyyykwwsk",
				".kkkkkkkkkkk.",
				"...kwwkwwsk..",
				"...kwskwssk..",
				"....kkkkkk...",
				".....kck.....",
				"..kk.kck.....",
				".kgckkck.kk..",
				"..kcckckkgck.",
				"...kkccccck..",
				".....kckkk...",
				".....kck....."
			};
			const char* const MEGAPHONE_ART[] =
			{
				"..............kkk.",
				"...........kkkrrk.",
				"........kkkwwkrrk.",
				".....kkkwwwwwkrrk.",
				"kkkkkwwwwwwwwkrrk.",
				"kddkwwwwwwwwwkrrkk",
				"kddkwwwwwwwwwkrrkk",
				"kddksssssssswkrrk.",
				"kkkkkssssssswkrrk.",
				"...kdkkksssskkrrk.",
				"...kddk.kkkkwkrrk.",
				"...kddk....kkkrrk.",
				"...kkkk.......kkk."
			};
			const char* const REMOTE_ART[] =
			{
				".kkkkkkk.",
				"kddddddsk",
				"kdrrdddsk",
				"kdrrdddsk",
				"kddddddsk",
				"kdwdwdwsk",
				"kddddddsk",
				"kdydydysk",
				"kddddddsk",
				"kdwdwdwsk",
				"kddddddsk",
				"kdcdadrsk",
				"kddddddsk",
				"kddddddsk",
				".kkkkkkk."
			};
			const char* const BEE_1_ART[] =
			{
				"...kkkk......",
				"..kwwaak.....",
				"..kwaaak.....",
				"...kaak.kk...",
				"..kkkkkkyyk..",
				".kykykykykyk.",
				"kkykykykyyyk.",
				".kykykykykk..",
				"..kkkkkkkk..."
			};
			const char* const BEE_2_ART[] =
			{
				".............",
				".............",
				".............",
				"........kk...",
				"..kkkkkkyyk..",
				".kykykykykyk.",
				"kkykkwwkyyyk.",
				".kykwaakykk..",
				"..kkkkkkkk..."
			};

			struct Art { const char* const* mRows; int mHeight; };
			#define ART(name)  { name, (int)(sizeof(name) / sizeof(name[0])) }
			namespace arts
			{
				const Art ALL[_NUM_PICTURES] =
				{
					ART(BANANA_ART),
					ART(PIZZA_ART),
					ART(HOOK_ART),
					ART(NOZZLE_ART),
					ART(BAG_ART),
					ART(BALLOON_ART),
					ART(PARACHUTE_ART),
					ART(BLOB_ART),
					ART(BALL_ART),
					ART(SIGN_ART),
					ART(MUSTACHE_ART),
					ART(BUG_1_ART),
					ART(BUG_2_ART),
					ART(TOASTER_1_ART),
					ART(TOASTER_2_ART),
					ART(TOAST_ART),
					ART(PLANE_ART),
					ART(CARTON_ART),
					{ nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 },		// The spark
					ART(NOTE_ART),
					ART(RING_ART),
					ART(HAT_ART),
					ART(CONE_ART),
					ART(SCOOP_ART),
					ART(CHICK_1_ART),
					ART(CHICK_2_ART),
					ART(EGG_ART),
					ART(DUCK_ART),
					ART(KETTLE_ART),
					ART(PRINTER_ART),
					ART(FLOWER_ART),
					ART(MEGAPHONE_ART),
					ART(REMOTE_ART),
					ART(BEE_1_ART),
					ART(BEE_2_ART),
					{ nullptr, 0 }			// The bubble
				};
			}
			#undef ART
			uint64 gKeys[_NUM_PICTURES] = {};

			uint32 getColor(char letter)		// ABGR
			{
				switch (letter)
				{
					case 'k':	return 0xff201018;
					case 'b':	return 0xff3070b0;
					case 't':	return 0xff60a8e0;
					case 'y':	return 0xff28d8ff;
					case 'Y':	return 0xff88f0ff;
					case 'o':	return 0xff1878d0;
					case 'r':	return 0xff2830e0;
					case 'w':	return 0xffffffff;
					case 's':	return 0xffd8c8c0;
					case 'd':	return 0xff988078;
					case 'c':	return 0xff60b030;
					case 'g':	return 0xff80e888;
					case 'u':	return 0xffb04878;
					case 'a':	return 0xffffc878;
					default:	return 0;
				}
			}

			// The stand-in: a spark with eyes. Eleven rays, none of them the same
			void paintSpark(int face, Bitmap& bitmap)
			{
				const int SIZE = 39, MIDDLE = 19;
				static const float RAYS[11] = { 18.2f, 16.2f, 17.6f, 15.6f, 18.2f, 16.6f, 17.2f, 15.8f, 18.4f, 16.0f, 17.4f };
				bitmap.create(SIZE, SIZE, 0);
				const auto isInside = [&](int x, int y)
				{
					const float dx = (float)(x - MIDDLE), dy = (float)(y - MIDDLE);
					const float distance = std::sqrt(dx * dx + dy * dy);
					if (distance < 9.6f)
						return true;
					float turn = std::atan2(dy, dx) / 6.2832f * 11.0f;
					if (turn < 0.0f)
						turn += 11.0f;
					const int ray = std::min((int)turn, 10);
					const float aside = std::sin(std::fabs(turn - (float)ray - 0.5f) * 6.2832f / 11.0f) * distance;
					return distance < RAYS[ray] && aside < 2.55f - (distance - 9.6f) * 0.11f;
				};
				for (int y = 0; y < SIZE; ++y)
				{
					for (int x = 0; x < SIZE; ++x)
					{
						const int light = x + y - MIDDLE * 2;
						if (isInside(x, y))
							bitmap.setPixel(x, y, (light < -9) ? 0xff6e92ec : (light > 13) ? 0xff4262c6 : 0xff5777d9);
						else if (isInside(x + 1, y) || isInside(x - 1, y) || isInside(x, y + 1) || isInside(x, y - 1))
							bitmap.setPixel(x, y, 0xff181c48);
					}
				}
				for (int eye = -4; eye <= 4; eye += 8)
				{
					for (int y = -5; y < 2; ++y)
					{
						for (int x = -1; x < 2; ++x)
						{
							if ((face == 1) ? (y == -1) : (x == 0 || (y > -5 && y < 1)))
								bitmap.setPixel(MIDDLE + eye + x, MIDDLE + y, 0xff181428);
						}
					}
					if (face != 1)
						bitmap.setPixel(MIDDLE + eye, MIDDLE - 4, 0xffffffff);
				}
				for (int x = -2; x <= 2 && face == 2; ++x)
				{
					bitmap.setPixel(MIDDLE + x, MIDDLE + 5, 0xff181428);
					if (std::abs(x) < 2)
						bitmap.setPixel(MIDDLE + x, MIDDLE + 6, 0xff5050e0);
				}
			}

			// Thin, and in all colors at once
			void paintBubble(Bitmap& bitmap)
			{
				const int SIZE = 49, MIDDLE = 24;
				bitmap.create(SIZE, SIZE, 0);
				for (int y = 0; y < SIZE; ++y)
				{
					for (int x = 0; x < SIZE; ++x)
					{
						const float dx = (float)(x - MIDDLE), dy = (float)(y - MIDDLE);
						const float distance = std::sqrt(dx * dx + dy * dy);
						if (distance > 23.6f)
							continue;
						const float angle = std::atan2(dy, dx);
						const float edge = saturate((distance - 17.0f) / 6.0f);
						const Color color(0.80f + 0.20f * std::sin(angle * 2.0f), 0.86f + 0.14f * std::sin(angle * 2.0f + 2.1f), 0.94f + 0.06f * std::sin(angle * 2.0f + 4.2f), (distance > 22.2f) ? 0.95f : (0.10f + edge * edge * 0.42f));
						const bool isLight = (std::fabs(distance - 17.0f) < 1.6f && angle < -1.9f && angle > -2.9f) || (std::fabs(dx - 11.0f) < 1.6f && std::fabs(dy - 12.0f) < 1.6f);
						bitmap.setPixel(x, y, isLight ? 0xf0ffffff : color.getABGR32());
					}
				}
			}

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2f getCharacterSpeed()	{ return Vec2f((float)(int16)emu().readMemory16(0xffffb018) / 256.0f, (float)(int16)emu().readMemory16(0xffffb01a) / 256.0f); }
			int getGroundSpeed()		{ return (int16)emu().readMemory16(0xffffb01c); }
			Vec2i getCamera()			{ return Vec2i(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84)); }
			bool isFacingLeft()			{ return (emu().readMemory8(0xffffb02a) & 0x01) != 0; }
			inline Vec2f getMobile(const Visitor& visitor)  { return Vec2f(visitor.mX, visitor.mY + std::sin((float)visitor.mAge * 0.06f) * 4.0f); }
			inline float getLength(const Vec2f& v)  { return std::sqrt(v.x * v.x + v.y * v.y); }

			// ----- What flies around and lies on the ground -----

			enum class What : uint8 { RING_TO_HIM, RING_TO_THEM, SPLASH, PAINT, SNOWBALL, PIZZA, NOTE, TOMATO, POPPED, BUG, TOASTER, TOAST, PLANE, STATUE, WRECK, HEAVY_BALL, SCOOP, BUBBLE, EGG, CHICK, DUCK, KETTLE, PRINTER, FLOWER, STEAM };
			struct Thing
			{
				What mWhat = What::SPLASH;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mGravity = 0.0f;
				float mAngle = 0.0f;
				float mTurn = 0.0f;
				float mGround = 0.0f;
				int mTicks = 0;
				int mWait = 0;
				bool mLies = false;			// Or stands
				bool mTouched = false;
				bool mGone = false;
				Color mColor = Color::WHITE;
			};
			std::vector<Thing> gThings;
			const size_t MOST_THINGS = 140;

			Kind gKind = Kind::VACUUM;
			std::string gTipster;
			int gTaken = 0;					// Rings that he still has to give back
			int gCount = 0;					// What it counts depends on what he does
			int gWait = 0;
			int gHurtFace = 0;
			int gTint = 0;					// Ticks left
			Color gTintColor;
			float gFat = 0.0f;
			int gStill = 0, gFast = 0, gHigh = 0;
			int gLastSpeed = 0;
			float gLastX = 0.0f;
			std::string gSignText;
			struct Balloon { float mPop = 0.0f; bool mGone = false; Vec2f mPlace; };
			Balloon gBalloons[4];
			Vec2f gBait;

			// The newer ones
			std::vector<Color> gScoops;			// On their head, from the bottom up
			int gHeld = 0;						// Ticks in a bubble
			int gVariant = 0;					// What the stand-in came up with
			int gCommand = -1;					// The coach's
			int gLastCommand = -1;
			int gCommandTicks = 0;
			int gDoing = 0;						// How long they've been doing as told
			int gResult = 0, gResultTicks = 0;	// Of the last one: 1 for done, -1 for not
			int gNumAsked = 0;
			struct Step { uint16 mX = 0; uint16 mY = 0; uint16 mLayer = 0; uint8 mFlags = 0; uint8 mAnimation = 0; };
			std::vector<Step> gPath;			// Where they've been, the newest at the end
			const size_t LONGEST_PATH = 190;
			bool gIsHolding = false;			// The character, for a pause or to rewind
			bool gIsMuted = false;
			uint16 gSpeedBefore[3] = { 0 };
			bool gWasInAir = false;
			float gLastFlowerX = 0.0f;

			const Color COLORS[7] = { Color(1.0f, 0.25f, 0.25f), Color(1.0f, 0.85f, 0.2f), Color(0.3f, 0.9f, 0.4f), Color(0.3f, 0.65f, 1.0f), Color(1.0f, 0.5f, 0.9f), Color(1.0f, 0.55f, 0.15f), Color(0.7f, 0.4f, 1.0f) };
			const int LAST_WORDS = 1190;

			Thing& add(What what, const Vec2f& position, const Vec2f& speed = Vec2f(0.0f, 0.0f), float gravity = 0.0f)
			{
				static Thing tooMany;
				tooMany = Thing();
				Thing& thing = (gThings.size() >= MOST_THINGS) ? tooMany : vectorAdd(gThings);
				thing.mWhat = what;
				thing.mPosition = position;
				thing.mSpeed = speed;
				thing.mGravity = gravity;
				return thing;
			}

			// So it comes down on them, however fast they are
			Thing& lob(What what, const Vec2f& from, float ahead)
			{
				const float FRAMES = 52.0f, GRAVITY = 0.16f;
				const Vec2f character = getCharacter();
				const Vec2f way = character + Vec2f(getCharacterSpeed().x * FRAMES * 0.8f + (isFacingLeft() ? -ahead : ahead), 0.0f) - from;
				return add(what, from, Vec2f(way.x / FRAMES, way.y / FRAMES - 0.5f * GRAVITY * FRAMES), GRAVITY);
			}

			void splash(const Vec2f& position, const Color& color, int count, float power)
			{
				for (int k = 0; k < count; ++k)
				{
					const float angle = -3.1416f * (0.05f + 0.9f * roll());
					const float speed = power * (0.4f + roll());
					Thing& bit = add(What::SPLASH, position, Vec2f(std::cos(angle) * speed, std::sin(angle) * speed), 0.15f);
					bit.mColor = color;
					bit.mTicks = (int)(roll() * 12.0f);
				}
			}

			void giveBack(const Vec2f& from, int extra)
			{
				// All of them, and a few more for the trouble
				const int count = gTaken + extra;
				gTaken = 0;
				changeRings(count);
				for (int k = 0; k < std::min(count, 24); ++k)
				{
					Thing& ring = add(What::RING_TO_THEM, from + Vec2f(roll() * 24.0f - 12.0f, roll() * 12.0f - 6.0f), Vec2f(roll() * 5.0f - 2.5f, -1.5f - roll() * 2.5f));
					ring.mWait = k * 2;
				}
			}

			void takeRings(int count, const Vec2f& to)
			{
				const int has = emu().readMemory16(0xfffffe20);
				count = std::min(count, has);
				if (count <= 0)
					return;
				changeRings(-count);
				gTaken += count;
				for (int k = 0; k < std::min(count, 6); ++k)
				{
					Thing& ring = add(What::RING_TO_HIM, getCharacter(), Vec2f(roll() * 3.0f - 1.5f, -1.0f - roll() * 2.0f));
					ring.mWait = k * 3;
				}
			}

			bool isTouching(const Vec2f& position, float reachX, float reachY)
			{
				const Vec2f character = getCharacter();
				return std::fabs(character.x - position.x) < reachX && std::fabs(character.y - position.y) < reachY;
			}

			// A little knock, nothing's lost
			bool bump(const Vec2f& from, float speed)
			{
				if (!isFree() || isUntouchable())
					return false;
				push((getCharacter().x >= from.x) ? speed : -speed, -2.8f, false);
				protect(60);
				gearsounds::play(Sound::KICK);
				return true;
			}

			bool fall(Thing& thing)			// True when it just landed
			{
				thing.mSpeed.y = std::min(thing.mSpeed.y + thing.mGravity, 7.0f);
				const float x = thing.mPosition.x + thing.mSpeed.x;
				if (!robotnikraid::isSolid(roundToInt(x), roundToInt(thing.mPosition.y) - 14))
					thing.mPosition.x = x;
				const float before = thing.mPosition.y;
				thing.mPosition.y += thing.mSpeed.y;
				if (thing.mSpeed.y <= 0.0f || !robotnikraid::isSolid(roundToInt(thing.mPosition.x), roundToInt(thing.mPosition.y)))
					return false;
				if (!findGround(roundToInt(thing.mPosition.x), roundToInt(before) - 4, 24, thing.mPosition.y))
					thing.mPosition.y = before;
				thing.mSpeed = Vec2f(0.0f, 0.0f);
				return true;
			}

			// ----- Each of them -----

			void updateThing(Thing& thing, const Visitor& visitor, int left)
			{
				++thing.mTicks;
				const Vec2f mobile = getMobile(visitor);
				const Vec2f character = getCharacter();
				switch (thing.mWhat)
				{
					case What::RING_TO_HIM:
					case What::RING_TO_THEM:
					{
						if (thing.mTicks < thing.mWait)
							break;
						const bool toHim = (thing.mWhat == What::RING_TO_HIM);
						const Vec2f way = (toHim ? (mobile + Vec2f(0.0f, 22.0f)) : character) - thing.mPosition;
						const float distance = std::max(getLength(way), 0.1f);
						thing.mSpeed = thing.mSpeed * 0.92f + way * (0.75f / distance);
						thing.mPosition += thing.mSpeed;
						if (distance < 16.0f || thing.mTicks > 160 + thing.mWait)
						{
							thing.mGone = true;
							if (!toHim)
								playSound((thing.mWait & 2) ? 0x33 : 0x34);
						}
						break;
					}

					case What::SPLASH:
						thing.mSpeed.y += thing.mGravity;
						thing.mPosition += thing.mSpeed;
						thing.mGone = (thing.mTicks > 46);
						break;

					case What::PAINT:
					case What::SNOWBALL:
					{
						if (thing.mLies)
						{
							thing.mGone = (thing.mTicks > 500);
							break;
						}
						const bool isPaint = (thing.mWhat == What::PAINT);
						if (thing.mTicks > 8 && isTouching(thing.mPosition, 18.0f, 26.0f))
						{
							thing.mGone = true;
							gTintColor = isPaint ? (thing.mColor * 1.25f) : Color(0.65f, 0.95f, 1.5f);
							gTint = isPaint ? 2000 : 80;
							++gCount;
							splash(thing.mPosition, thing.mColor, 14, 2.6f);
							gearsounds::play(Sound::KICK);
							if (!isPaint && isFree())
							{
								// Brrr
								emu().writeMemory16(0xffffb018, (uint16)(int16)((int16)emu().readMemory16(0xffffb018) / 3));
								emu().writeMemory16(0xffffb01c, (uint16)(int16)(getGroundSpeed() / 3));
							}
							static const char* const PAINT_LINES[4] = { "GORGEOUS! That's SO you!", "Hmm. No. More paint!", "It brings out your EYES!", "ART! You wouldn't understand." };
							static const char* const SNOW_LINES[4] = { "BULLSEYE! Freeze, hedgehog!", "Brrr-ILLIANT! Hohoho!", "You look COOL! Get it? COOL!", "Snow fight! And I'm WINNING!" };
							if (getSpeechLeft() < 40)
								say((isPaint ? PAINT_LINES : SNOW_LINES)[gCount & 3], 100);
							break;
						}
						if (fall(thing) || thing.mTicks > 200)
						{
							splash(thing.mPosition - Vec2f(0.0f, 4.0f), thing.mColor, 7, 1.8f);
							gearsounds::play(Sound::TAP);
							thing.mLies = true;
							thing.mGone = !isPaint;
						}
						break;
					}

					case What::PIZZA:
						if (!thing.mLies)
						{
							thing.mAngle = std::sin((float)thing.mTicks * 0.2f) * 0.35f;
							if (fall(thing))
							{
								thing.mLies = true;
								thing.mAngle = 0.0f;
								gearsounds::play(Sound::TAP);
							}
							thing.mGone = thing.mGone || (thing.mTicks > 300 && !thing.mLies);
							if (thing.mTicks < 14)
								break;
						}
						if (isTouching(thing.mPosition - Vec2f(0.0f, 10.0f), 18.0f, 26.0f))
						{
							// Free pizza!
							thing.mGone = true;
							++gCount;
							changeRings(1);
							gearsounds::play(Sound::CATCH);
							splash(thing.mPosition - Vec2f(0.0f, 8.0f), (gCount & 1) ? COLORS[1] : COLORS[0], 8, 1.6f);
							static const char* const LINES[6] = { "HEY! That's 14.99!", "And ANOTHER 14.99!", "Don't eat the BOX!", "Leave ONE for me!", "Where do you PUT all that?!", "You're getting ROUND! Like ME! Beautiful!" };
							say(LINES[std::min(gCount - 1, 5)], 100);
						}
						break;

					case What::NOTE:
						thing.mPosition += thing.mSpeed;
						thing.mAngle = std::sin((float)thing.mTicks * 0.15f) * 0.4f;
						thing.mGone = (thing.mTicks > 150);
						if (!thing.mTouched && isTouching(thing.mPosition, 16.0f, 24.0f))
						{
							thing.mTouched = true;
							if (bump(thing.mPosition - thing.mSpeed * 10.0f, 1.8f))
							{
								thing.mGone = true;
								++gCount;
							}
						}
						break;

					case What::TOMATO:
						thing.mSpeed.y += thing.mGravity;
						thing.mPosition += thing.mSpeed;
						if (thing.mTicks > 20 && getLength(thing.mPosition - mobile) < 30.0f)
						{
							thing.mGone = true;
							gHurtFace = 45;
							splash(thing.mPosition, COLORS[0], 10, 2.2f);
							gearsounds::play(Sound::KICK);
							static const char* const LINES[3] = { "OW! Who throws TOMATOES at an ARTIST?!", "STOP that! I'm not DONE!", "My MUSTACHE! You BARBARIANS!" };
							say(LINES[gWait++ % 3], 100);
						}
						thing.mGone = thing.mGone || (thing.mTicks > 120);
						break;

					case What::POPPED:
						thing.mGone = (thing.mTicks > 14);
						break;

					case What::TOAST:
						if (thing.mTicks > 10 && isTouching(thing.mPosition, 14.0f, 24.0f))
						{
							// It's just toast. And there's a ring in it, for some reason
							thing.mGone = true;
							changeRings(1);
							gearsounds::play(Sound::CATCH);
							if (getSpeechLeft() < 30)
								say("You EAT my ammunition?! ...Is it any good?", 110);
						}
						thing.mAngle += 0.12f;
						if (fall(thing) || thing.mTicks > 160)
							thing.mGone = true;
						break;

					case What::BUG:
					case What::TOASTER:
					case What::PLANE:
					case What::DUCK:
					case What::KETTLE:
					case What::PRINTER:
					{
						if (thing.mWhat == What::PLANE && thing.mTouched && thing.mTicks > 420)
							thing.mGone = true;			// Fresh from the printer, they don't last that long
						if (thing.mWhat == What::PLANE)
						{
							// Loops around them, more or less
							const float time = (float)thing.mTicks * 0.030f + thing.mTurn;
							const Vec2f goal = character + Vec2f(std::sin(time) * 120.0f, -46.0f + std::cos(time * 2.0f) * 44.0f);
							const Vec2f step = goal - thing.mPosition;
							thing.mSpeed = Vec2f(clamp(step.x * 0.05f, -4.5f, 4.5f), clamp(step.y * 0.05f, -3.5f, 3.5f));
							thing.mPosition += thing.mSpeed;
							thing.mAngle = std::sin((float)thing.mTicks * 0.09f) * 0.2f;
						}
						else if (!thing.mLies)
						{
							if (fall(thing))
							{
								thing.mLies = true;
								thing.mWait = 40;
							}
						}
						else if (thing.mWhat == What::BUG)
						{
							// Back and forth, and now and then it forgets where it was going
							if (thing.mWait > 0)
								--thing.mWait;
							else
							{
								if (thing.mTurn == 0.0f)
									thing.mTurn = (character.x > thing.mPosition.x) ? 0.8f : -0.8f;
								float ground = 0.0f;
								const float x = thing.mPosition.x + thing.mTurn;
								if (robotnikraid::isSolid(roundToInt(x) + ((thing.mTurn > 0.0f) ? 8 : -8), roundToInt(thing.mPosition.y) - 12) || !findGround(roundToInt(x), roundToInt(thing.mPosition.y) - 8, 18, ground))
								{
									thing.mTurn = -thing.mTurn;
								}
								else
								{
									thing.mPosition = Vec2f(x, ground);
									if (thing.mTicks % 140 == 0)
									{
										thing.mWait = 50;
										thing.mTurn = 0.0f;
									}
								}
							}
						}
						else if (thing.mWhat == What::DUCK)
						{
							// Right behind them, wherever they go. Squeak, squeak
							const float x = thing.mPosition.x + ((character.x > thing.mPosition.x) ? 0.75f : -0.75f);
							float ground = 0.0f;
							if (std::fabs(character.x - thing.mPosition.x) > 4.0f && !robotnikraid::isSolid(roundToInt(x), roundToInt(thing.mPosition.y) - 12) && findGround(roundToInt(x), roundToInt(thing.mPosition.y) - 8, 18, ground))
								thing.mPosition = Vec2f(x, ground);
							if (thing.mTicks % 66 == 0)
								gearsounds::play(Sound::SQUEAK_STEP);
						}
						else if (thing.mWhat == What::KETTLE)
						{
							// Boils, whistles, and blows off steam. Whoever is above it gets a free ride
							thing.mWait = (thing.mWait + 1) % 170;
							if (thing.mWait == 100)
								gearsounds::play(Sound::AIM);
							if (thing.mWait >= 130)
							{
								const Vec2f spout = thing.mPosition - Vec2f(0.0f, 20.0f);
								if (thing.mWait % 2 == 0)
									add(What::STEAM, spout + Vec2f(roll() * 8.0f - 4.0f, 0.0f), Vec2f(roll() * 1.2f - 0.6f, -2.6f - roll() * 1.6f));
								if (isFree() && std::fabs(character.x - spout.x) < 20.0f && character.y < spout.y && character.y > spout.y - 100.0f)
								{
									push(getCharacterSpeed().x, -6.6f, true);
									if (getSpeechLeft() < 40 && left > 540)
										say("Whee! ...I mean: BURN! No, not BURN! Sorry!", 120);
								}
								if (left < 60)
									thing.mWait = 0;
							}
						}
						else if (thing.mWhat == What::PRINTER)
						{
							if (++thing.mWait % 85 == 0 && thing.mTurn < 4.0f)
							{
								thing.mTurn += 1.0f;
								Thing& plane = add(What::PLANE, thing.mPosition - Vec2f(0.0f, 16.0f), Vec2f(0.0f, -2.0f));
								plane.mTouched = true;
								plane.mTurn = thing.mTurn * 1.4f;
								gearsounds::play(Sound::SEND);
								return;
							}
							if (thing.mTurn >= 4.0f && thing.mWait % 85 == 60 && thing.mWait < 500)
							{
								thing.mWait = 500;
								say("PAPER JAM?! It's always a PAPER JAM!", 120);
							}
						}
						else if (--thing.mWait <= 0)
						{
							// Toasters hop. Everyone knows that
							thing.mLies = false;
							thing.mWait = 40;
							thing.mGravity = 0.2f;
							thing.mSpeed = Vec2f((character.x > thing.mPosition.x) ? 0.9f : -0.9f, -3.0f);
							Thing& toast = lob(What::TOAST, thing.mPosition - Vec2f(0.0f, 14.0f), 0.0f);
							gearsounds::play(Sound::SQUEAK);
							(void)toast;
							return;				// "thing" may have moved
						}

						if (thing.mPosition.y > character.y + 500.0f || std::fabs(thing.mPosition.x - character.x) > 900.0f)
						{
							thing.mGone = true;
						}
						else if (isTouching(thing.mPosition - Vec2f(0.0f, (thing.mWhat == What::PLANE) ? 0.0f : 7.0f), 20.0f, 26.0f))
						{
							if (isRolling())
							{
								thing.mGone = true;
								++gCount;
								robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x), roundToInt(thing.mPosition.y) - 8);
								playSound(0xb4);
								splash(thing.mPosition - Vec2f(0.0f, 8.0f), COLORS[gCount % 7], 12, 2.6f);
								if ((int16)emu().readMemory16(0xffffb01a) > 0)
									emu().writeMemory16(0xffffb01a, (uint16)(int16)-(int16)emu().readMemory16(0xffffb01a));
								const char* text = (thing.mWhat == What::BUG) ? "Buggy, NO! ...You found a bug! Good job!" : (thing.mWhat == What::TOASTER) ? "My toaster! It was still under WARRANTY!" : (thing.mWhat == What::DUCK) ? "NOT THE DUCK! He helps me find bugs!" : (thing.mWhat == What::KETTLE) ? "There goes tea time. How RUDE! ...Nice hit!" : (thing.mWhat == What::PRINTER) ? "Honestly? Thank you. I hated that printer." : "My paper plane! I folded that by hand!";
								if (left > 540 || getSpeechLeft() < 30)
									say(text, 130);
							}
							else if (left > 400 && bump(thing.mPosition, 2.4f))
							{
								static const char* const LINES[4] = { "Oh no, SORRY! I mean: TAKE THAT!", "Are you OK?! ...I mean: HOHOHO!", "It wasn't supposed to do that. HOHO!", "Sorry! It has a mind of its own!" };
								if (left > 540)			// He has something to say after that
									say(LINES[(gWait++) & 3], 110);
							}
						}
						break;
					}

					case What::STATUE:
						if (!thing.mLies)
						{
							if (thing.mTicks < 70)
							{
								thing.mPosition.y = getCharacter().y - 330.0f;
								if (thing.mTicks % 16 == 1)
									gearsounds::play(Sound::AIM);
								break;
							}
							thing.mSpeed.y = std::min(thing.mSpeed.y + 0.7f, 13.0f);
							thing.mPosition.y += thing.mSpeed.y;
							if (thing.mPosition.y < thing.mGround)
								break;
							thing.mPosition.y = thing.mGround;
							thing.mLies = true;
							thing.mTicks = 0;
							playSound(0x5f);
							gearsounds::play(Sound::KICK);
							for (int k = -2; k <= 2; ++k)
								splash(thing.mPosition + Vec2f((float)k * 12.0f, -2.0f), Color(0.9f, 0.85f, 0.7f), 2, 1.5f);
							if (isTouching(thing.mPosition - Vec2f(0.0f, 20.0f), 30.0f, 40.0f))
								bump(thing.mPosition, 3.0f);
							static const char* const LINES[3] = { "LOOK at it! Isn't it BEAUTIFUL?!", "And one more for the garden!", "You can NEVER have too much ME!" };
							say(LINES[gWait++ % 3], 120);
							break;
						}
						if (!isTouching(thing.mPosition - Vec2f(0.0f, 30.0f), 28.0f, 44.0f))
							break;
						if (isRolling() && thing.mTicks > 20)
						{
							thing.mGone = true;
							++gCount;
							gHurtFace = 60;
							for (int k = 0; k < 3; ++k)
								robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x) + (k - 1) * 16, roundToInt(thing.mPosition.y) - 14 - k * 18);
							playSound(0x6e);
							splash(thing.mPosition - Vec2f(0.0f, 30.0f), Color(1.0f, 0.8f, 0.2f), 26, 3.4f);
							giveBack(thing.mPosition - Vec2f(0.0f, 30.0f), 5);
							static const char* const LINES[3] = { "MY NOSE! That was GOLD-PLATED!", "NOT THE MUSTACHE!! It took WEEKS!", "VANDAL! You'll hear from my LAWYER!" };
							say(LINES[(gCount - 1) % 3], 130);
						}
						else if (!thing.mTouched)
						{
							thing.mTouched = true;
							if (getSpeechLeft() < 50)
								say("HANDS OFF! Fingerprints!", 90);
						}
						break;

					case What::HEAVY_BALL:
						thing.mAngle += 0.12f;
						if (!thing.mTouched && isTouching(thing.mPosition - Vec2f(0.0f, 8.0f), 18.0f, 26.0f) && bump(thing.mPosition, 2.8f))
							thing.mTouched = true;
						if (fall(thing))
						{
							playSound(0x5f);
							if (++thing.mWait >= 3)
							{
								thing.mGone = true;
								splash(thing.mPosition, Color(0.6f, 0.4f, 0.25f), 6, 1.6f);
								break;
							}
							thing.mSpeed = Vec2f((roll() - 0.5f) * 2.0f, -3.4f + (float)thing.mWait);
						}
						break;

					case What::SCOOP:
						if (isTouching(thing.mPosition + Vec2f(0.0f, 24.0f + (float)gScoops.size() * 7.0f), 17.0f, 14.0f) && !isRolling() && gScoops.size() < 9 && thing.mSpeed.y > 0.0f)
						{
							thing.mGone = true;
							gScoops.push_back(thing.mColor);
							++gCount;
							gWait = 16;
							gearsounds::play(Sound::BLIP);
							static const char* const LINES[4] = { "Hold STILL! I'm not done with your HAIRCUT!", "Another scoop! For the LITTLE hedgehog!", "It LEANS! Like all great architecture!", "I'm an ARTIST! With SPRINKLES!" };
							if (gCount % 2 == 0 && getSpeechLeft() < 20)
								say(LINES[(gCount / 2 - 1) & 3], 110);
						}
						else if (fall(thing) || thing.mPosition.y > character.y + 400.0f)
						{
							thing.mGone = true;
							splash(thing.mPosition, thing.mColor, 9, 1.8f);
						}
						break;

					case What::BUBBLE:
					{
						// It drifts to wherever they are, a bit slower than they are
						const Vec2f way = character - thing.mPosition;
						thing.mSpeed.x = clamp(thing.mSpeed.x + ((way.x > 0.0f) ? 0.03f : -0.03f), -1.7f, 1.7f);
						thing.mSpeed.y = clamp(thing.mSpeed.y + ((way.y > 0.0f) ? 0.025f : -0.05f), -1.0f, 1.1f);
						thing.mPosition += thing.mSpeed + Vec2f(0.0f, std::sin((float)thing.mTicks * 0.08f) * 0.35f);
						if (thing.mTicks > 480 || left < 90 || std::fabs(way.x) > 700.0f)
						{
							thing.mGone = true;
							splash(thing.mPosition, Color(0.8f, 0.95f, 1.0f), 6, 1.2f);
						}
						else if (std::fabs(way.x) < 21.0f && std::fabs(way.y) < 25.0f && thing.mTicks > 20)
						{
							if (isRolling())
							{
								thing.mGone = true;
								playSound(0x3d);
								splash(thing.mPosition, Color(0.8f, 0.95f, 1.0f), 10, 2.0f);
								giveBack(thing.mPosition, 1);
							}
							else if (gHeld == 0 && isFree() && gWait == 0)
							{
								thing.mGone = true;
								gHeld = 1;
								++gCount;
								push(0.0f, -1.0f, true);
								gearsounds::play(Sound::CATCH);
								static const char* const LINES[4] = { "It FLOATS! I'm a GENIUS! Bye bye!", "Up, up and AWAY from my factory!", "Hedgehog in a BALL! That's MY idea now!", "Smile! You're a SNOW GLOBE!" };
								say(LINES[(gCount - 1) & 3], 110);
							}
						}
						break;
					}

					case What::EGG:
						if (!thing.mLies)
						{
							if (fall(thing))
							{
								thing.mLies = true;
								thing.mTicks = 0;
								playSound(0x5b);
							}
							else if (thing.mPosition.y > character.y + 400.0f)
							{
								// Not everybody lands on their feet
								thing.mPosition = character;
								thing.mLies = true;
								thing.mTicks = 0;
							}
							break;
						}
						if (thing.mTicks < 70)
							break;
						// Hatched. The first thing it sees is them
						splash(thing.mPosition - Vec2f(0.0f, 8.0f), Color(1.0f, 1.0f, 0.95f), 9, 1.8f);
						gearsounds::play(Sound::SQUEAK);
						thing.mWhat = What::CHICK;
						thing.mTicks = 0;
						thing.mWait = gCount++;
						if (gCount == 1)
							say("It HATCHED! Now PECK them! ...Peck!", 120);
						else if (gCount == 3)
							say("Why are they FOLLOWING you?! I'm your MOM!", 130);
						else if (gCount == 6)
							say("SIX traitors! I sat on those MYSELF!", 130);
						break;

					case What::CHICK:
					{
						if (gPath.empty())
							break;
						const size_t back = (size_t)(4 + thing.mWait * 4);
						const Step& step = gPath[gPath.size() - 1 - std::min(back, gPath.size() - 1)];
						const Vec2f goal((float)step.mX + (float)(thing.mWait % 2) * 3.0f, (float)step.mY + 19.0f);
						const Vec2f way = goal - thing.mPosition;
						if (std::fabs(way.x) > 500.0f || std::fabs(way.y) > 400.0f)
							thing.mPosition = goal;			// The camera went somewhere else
						const Vec2f move(clamp(way.x * 0.3f, -13.0f, 13.0f), clamp(way.y * 0.35f, -13.0f, 13.0f));
						thing.mPosition += move;
						thing.mLies = (std::fabs(move.x) < 0.3f && std::fabs(move.y) < 0.4f);
						if (std::fabs(move.x) > 0.3f)
							thing.mTurn = move.x;
						else if (std::fabs(way.x) < 2.0f)
							thing.mTurn = character.x - thing.mPosition.x;
						if (thing.mTicks % (260 + thing.mWait * 37) == 200)
							gearsounds::play(Sound::SQUEAK_STEP);
						break;
					}

					case What::FLOWER:
						break;

					case What::STEAM:
						thing.mPosition += thing.mSpeed;
						thing.mGone = (thing.mTicks > 40);
						break;

					default:
						break;
				}
				if (left < 30)
					thing.mTicks = std::max(thing.mTicks, 1);
			}

			void updateVacuum(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("Meet the EGG-VAC! It eats RINGS!", 130);
				const Vec2f mobile = getMobile(visitor);
				const bool isSucking = (frame >= 300 && frame < 900 && (frame - 300) % 200 < 130);
				if (isSucking)
				{
					if (frame % 200 == 100)
						say(((int16)emu().readMemory16(0xfffffe20) <= 0) ? "No rings?! You're BROKE! HOHOHO!" : (frame == 300) ? "VROOOOM! Give me EVERYTHING!" : "Come to PAPA!", 100);
					if (frame % 16 == 0)
						playSound(0xc1);
					const float dx = mobile.x - getCharacter().x;
					if (isFree() && std::fabs(dx) > 14.0f && std::fabs(dx) < 260.0f)
					{
						const uint32 address = isOnGround() ? 0xffffb01c : 0xffffb018;
						const int speed = (int16)emu().readMemory16(address);
						const int more = (dx > 0.0f) ? 0x12 : -0x12;
						if (std::abs(speed + more) < 0x300 || (speed > 0) != (more > 0))
							emu().writeMemory16(address, (uint16)(int16)(speed + more));
					}
					if (frame % 8 == 0 && gTaken < 40)
						takeRings(1, mobile);
				}
				if (frame == 905)
					say((gTaken > 0) ? "Uh-oh. The bag... it's FULL!" : "What's it MAKING that noise for?!", 80);
				if (frame == 985)
				{
					const Vec2f bag = mobile + Vec2f(0.0f, 30.0f);
					for (int k = -1; k <= 1; ++k)
						robotnikraid::spawnExplosion(roundToInt(bag.x) + k * 18, roundToInt(bag.y) - 6 * (k & 1));
					playSound(0xb4);
					splash(bag, Color(0.75f, 0.7f, 0.65f), 26, 3.2f);
					gHurtFace = 90;
					say((gTaken > 0) ? "MY RINGS! ...I mean, YOUR rings!" : "DUST?! It was full of DUST?!", 140);
					giveBack(bag, 5);
				}
				if (frame == LAST_WORDS)
					say("Never buy anything from an EGG ROBO!", 170);
			}

			void updateTickets(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("SPEED TRAP! The limit here is FIVE!", 130);
				if (frame == 270)
					playSound(0x86);
				const int speed = isOnGround() ? std::abs(getGroundSpeed()) : (int)(getLength(getCharacterSpeed()) * 256.0f);
				gStill = (speed < 0x20 && isOnGround()) ? (gStill + 1) : 0;
				gFast = (speed > 0x500 && isOnGround()) ? (gFast + 1) : 0;
				gHigh = !isOnGround() ? (gHigh + 1) : 0;
				gWait = std::max(gWait - 1, 0);
				const char* text = nullptr;
				if (gStill > 150)
					text = (gCount & 1) ? "PARKING ticket! There's a bench tax, too!" : "NO PARKING here! 3 rings!";
				else if (gFast > 12)
					text = (gCount & 1) ? "TOO FAST again! Do you even have a LICENSE?!" : "TOO FAST! That's 3 rings!";
				else if (gHigh > 45)
					text = "NO FLYING without a permit! 3 rings!";
				if (nullptr != text && frame > 290 && frame < LAST_WORDS - 90 && gWait == 0 && isFree())
				{
					say(text, 120);
					takeRings(3, getMobile(visitor));
					gearsounds::play(Sound::CAMERA);
					playSound(0x86);
					++gCount;
					gStill = 0;
					gWait = 150;
				}
				if (frame == LAST_WORDS - 40)
					say((gCount == 0) ? "A law-abiding hedgehog?! DISGUSTING!" : "What do you MEAN, I'm not a policeman?!", 130);
				if (frame == LAST_WORDS + 100)
				{
					if (gTaken > 0)
						say("Fine! Take your rings back! BAH!", 130);
					giveBack(getMobile(visitor), 0);
				}
			}

			void updatePaint(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("That BLUE is so last year! Hold still!", 130);
				for (int k = 0; k < 7; ++k)
				{
					if (frame == 300 + k * 118)
					{
						lob(What::PAINT, getMobile(visitor), roll() * 24.0f).mColor = COLORS[(k * 3 + (int)gTipster.length()) % 7];
						gearsounds::play(Sound::SEND);
					}
				}
				if (frame == LAST_WORDS)
					say((gCount == 0) ? "You dodged ART! How RUDE!" : "My MASTERPIECE! Don't you dare SHOWER!", 170);
			}

			void updateKaraoke(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("And now: MY new song! You're WELCOME!", 130);
				if (frame == 262)
					say("*ahem* A one, a two, a SEVEN...", 40);
				static const char* const SONG[5] = { "Oh, my mustache is LONG and my plans are GRAND!", "I'll build a park on EVERY piece of LAND!", "La la LAAA! Look at my BELLY! It's ROUND!", "And that hedgehog keeps running AROUND, AROUND!", "RO! BOT! NIK! That's what they'll SIIIING!" };
				if (frame >= 305 && frame < LAST_WORDS - 140)
				{
					const int time = frame - 305;
					if (time % 148 == 0 && gHurtFace == 0)
						say(SONG[(time / 148) % 5], 140);
					if (time % 74 == 0)
					{
						// Each of them as wrong as the last one
						static const Sound VOICES[4] = { Sound::SQUEAK, Sound::REFUSED, Sound::LOSE, Sound::PRANK };
						gearsounds::play(VOICES[(time / 74) & 3]);
						const Vec2f mouth = getMobile(visitor) + Vec2f(visitor.mFacingRight ? 16.0f : -16.0f, -8.0f);
						const Vec2f way = getCharacter() - mouth;
						const float angle = std::atan2(way.y, way.x);
						for (int k = -1; k <= 1; ++k)
							add(What::NOTE, mouth, Vec2f(std::cos(angle + (float)k * 0.4f) * 1.7f, std::sin(angle + (float)k * 0.4f) * 1.7f)).mColor = COLORS[(time / 74 + k + 7) % 7];
					}
				}
				// The audience has had enough
				if (frame >= 720 && frame < LAST_WORDS - 60 && (frame - 720) % 110 == 0)
				{
					const Vec2i camera = getCamera();
					const Vec2f from((float)camera.x + ((frame / 110) & 1 ? 30.0f : 370.0f), (float)camera.y + 250.0f);
					const Vec2f way = getMobile(visitor) - from;
					add(What::TOMATO, from, Vec2f(way.x / 50.0f, way.y / 50.0f - 0.12f * 25.0f), 0.12f);
				}
				if (frame == LAST_WORDS)
					say("You people have NO TASTE! NO ENCORE for you!", 170);
			}

			int countBalloons()  { return (int)std::count_if(std::begin(gBalloons), std::end(gBalloons), [](const Balloon& balloon) { return !balloon.mGone; }); }

			void updateBalloons(int frame)
			{
				const int FROM = 300;
				if (frame == 130)
					say("HAPPY BIRTHDAY! ...It's not? It is NOW!", 130);
				if (frame == FROM)
				{
					say("Balloons! TIED to you! HOHOHO!", 100);
					gearsounds::play(Sound::GIFT);
				}
				if (frame < FROM)
					return;
				const Vec2f character = getCharacter();
				for (int k = 0; k < 4; ++k)
				{
					Balloon& balloon = gBalloons[k];
					if (balloon.mGone)
						continue;
					const Vec2f place = character + Vec2f(((float)k - 1.5f) * 15.0f + std::sin((float)frame * 0.05f + (float)k) * 4.0f, -58.0f - (float)((k * 7) % 4) * 6.0f + std::sin((float)frame * 0.07f + (float)k * 2.0f) * 3.0f);
					if (frame == FROM)
						balloon.mPlace = place;
					balloon.mPlace += (place - balloon.mPlace) * 0.25f;
					const bool isHit = (frame > FROM + 60 && gWait == 0 && robotnikraid::isSolid(roundToInt(balloon.mPlace.x), roundToInt(balloon.mPlace.y) - 10));
					if (!isHit && frame < FROM + 260 + k * 160)
						continue;
					balloon.mGone = true;
					gWait = 40;
					Thing& pop = add(What::POPPED, balloon.mPlace);
					pop.mColor = COLORS[k];
					splash(balloon.mPlace, COLORS[k], 8, 2.0f);
					playSound(0x6e);
					const int still = countBalloons();
					say((still == 0) ? "All gone?! That was the LAST of my helium!" : isHit ? "Mind the CEILING! Those are RENTED!" : "POP! Don't cry!", 100);
				}
				gWait = std::max(gWait - 1, 0);
				const int count = countBalloons();
				if (count > 0 && !isOnGround() && isFree())
				{
					// Not much of the gravity is left
					const int speed = (int16)emu().readMemory16(0xffffb01a);
					if (speed > -0x380)
						emu().writeMemory16(0xffffb01a, (uint16)(int16)std::min(speed - 8 * count - 8, 0x380 - 0x70 * count));
				}
				if (frame == LAST_WORDS)
					say("Same time NEXT YEAR! Bring CAKE!", 170);
			}

			const int BEAT = 30;
			void updateDisco(int frame)
			{
				if (frame == 130)
					say("It's DISCO TIME! Dance, hedgehog! DANCE!", 130);
				if (frame < 290 || frame >= LAST_WORDS)
				{
					if (frame == LAST_WORDS)
						say((gCount < 8) ? "You dance like a BADNIK!" : "My feet HURT. And I didn't even get up!", 170);
					return;
				}
				if (frame % BEAT != 0)
					return;
				const int beat = frame / BEAT;
				gearsounds::play((beat & 1) ? Sound::TAP : Sound::KICK);
				static const char* const LINES[4] = { "Left! Right! And SPIN!", "Now do the EGG SHUFFLE!", "Everybody CLAP! ...Just me? Fine!", "I was the KING of the dance floor!" };
				if (beat % 7 == 3)
					say(LINES[(beat / 7) & 3], 120);
				// Their feet do it on their own, as long as they have nothing better to do
				if (isOnGround() && isFree() && !isRolling() && std::abs(getGroundSpeed()) < 0x100)
				{
					push((beat & 1) ? 0.5f : -0.5f, -2.1f, (beat % 4) == 3);
					++gCount;
				}
			}

			void updateSnow(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("My WEATHER MACHINE! Dress WARM! Hohoho!", 130);
				for (int k = 0; k < 7; ++k)
				{
					if (frame == 330 + k * 112)
					{
						lob(What::SNOWBALL, getMobile(visitor), roll() * 20.0f);
						gearsounds::play(Sound::SEND);
					}
				}
				if (frame == LAST_WORDS)
					say("It's STUCK on winter?! ...Achoo! Going HOME!", 170);
				// Ice everywhere
				const float x = getCharacter().x;
				int speed = getGroundSpeed();
				if (frame > 270 && frame < LAST_WORDS + 60 && isOnGround() && isFree() && !isRolling() && std::fabs(x - gLastX) > 0.5f && std::abs(gLastSpeed) > 0x60)
				{
					const bool isSlower = (std::abs(speed) < std::abs(gLastSpeed) || (speed > 0) != (gLastSpeed > 0));
					if (isSlower && std::abs(speed - gLastSpeed) < 0x100)
					{
						speed = gLastSpeed + (speed - gLastSpeed) / 4;
						emu().writeMemory16(0xffffb01c, (uint16)(int16)speed);
					}
				}
				gLastSpeed = isOnGround() ? speed : 0;
				gLastX = x;
			}

			void updatePizza(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("Somebody ordered FORTY pizzas to this address!", 130);
				if (frame >= 300 && frame < LAST_WORDS - 90 && (frame - 300) % 66 == 0)
				{
					lob(What::PIZZA, getMobile(visitor), 30.0f + roll() * 60.0f);
					gearsounds::play(Sound::SEND);
				}
				if (frame == LAST_WORDS)
					say((gCount == 0) ? "You don't want them?! MORE for ME!" : "That makes 599.60! ...Cash? Card? HELLO?!", 170);
				gFat += clamp((float)std::min(gCount, 8) * 0.075f - gFat, -0.02f, 0.02f);
			}

			void updateFishing(int frame, const Visitor& visitor)
			{
				if (frame == 130)
					say("Shhh! The BIG ones bite at this hour!", 130);
				const Vec2f character = getCharacter();
				const Vec2f mobile = getMobile(visitor);
				const Vec2f place = (frame < 290 || frame > LAST_WORDS) ? (mobile + Vec2f(0.0f, 24.0f)) : (character + Vec2f(std::sin((float)frame * 0.033f) * 74.0f, -4.0f + std::sin((float)frame * 0.05f) * 6.0f));
				if (frame == 1 || getLength(place - gBait) > 500.0f)
					gBait = place;
				const Vec2f step = place - gBait;
				gBait += Vec2f(clamp(step.x * 0.07f, -3.6f, 3.6f), clamp(step.y * 0.07f, -3.2f, 3.2f));
				if (gWait > 0)
				{
					--gWait;
					return;
				}
				if (frame > 300 && frame < LAST_WORDS - 60 && isTouching(gBait, 11.0f, 20.0f) && isFree() && !isUntouchable())
				{
					// Got one!
					static const char* const LINES[4] = { "A BIG one! ...Too small. Back you go!", "Another BLUE one. I wanted a TUNA!", "You AGAIN?! You're scaring the FISH!", "It FIGHTS! Hohoho! What a CATCH!" };
					say(LINES[gCount & 3], 120);
					++gCount;
					push((mobile.x > character.x) ? 1.2f : -1.2f, -8.5f, true);
					protect(120);
					playSound(0x5f);
					gearsounds::play(Sound::CATCH);
					gWait = 170;
				}
				if (frame == LAST_WORDS)
					say((gCount == 0) ? "Not ONE bite?! That was a REAL ring!" : "Nothing but HEDGEHOGS in this lake!", 170);
			}

			void updateStatues(int frame)
			{
				if (frame == 130)
					say("You know what this place needs? More ME!", 130);
				if (frame == 280 || frame == 540 || frame == 800)
				{
					const Vec2f character = getCharacter();
					const float ahead = clamp(getCharacterSpeed().x * 60.0f, -260.0f, 260.0f) + (isFacingLeft() ? -1.0f : 1.0f) * (72.0f + (float)(frame - 280) * 0.25f);
					float ground = 0.0f;
					// Closer and closer, until there's room for it
					for (int k = 0; k < 4; ++k)
					{
						const float x = character.x + ahead * (1.0f - (float)k * 0.25f);
						if (!findGround(roundToInt(x), roundToInt(character.y) - 60, 160, ground) || ground < character.y - 56.0f)
							continue;
						Thing& statue = add(What::STATUE, Vec2f(x, character.y - 330.0f));
						statue.mGround = ground;
						break;
					}
				}
				if (frame == LAST_WORDS)
					say((gCount == 0) ? "You LIKE them! I knew you had TASTE!" : "I'm sending you the BILL for those!", 170);
			}

			// ----- Later ideas -----

			void letGo()
			{
				if (!gIsHolding)
					return;
				gIsHolding = false;
				emu().writeMemory8(0xffffb02e, 0);
			}

			void mute(bool on)
			{
				if (gIsMuted == on)
					return;
				gIsMuted = on;
				if (on)
					AudioOut::instance().pauseSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
				else
					AudioOut::instance().resumeSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
			}

			void rememberStep()
			{
				if (gIsHolding)
					return;
				Step step;
				step.mX = emu().readMemory16(0xffffb010);
				step.mY = emu().readMemory16(0xffffb014);
				step.mLayer = emu().readMemory16(0xffffb046);
				step.mFlags = emu().readMemory8(0xffffb02a);
				step.mAnimation = emu().readMemory8(0xffffb020);
				// The chicks only care about the way, not about when: they don't all stand in the same place then
				if (gKind == Kind::CHICKS && !gPath.empty() && std::abs((int)gPath.back().mX - (int)step.mX) + std::abs((int)gPath.back().mY - (int)step.mY) < 3)
					return;
				if (gPath.size() >= LONGEST_PATH)
					gPath.erase(gPath.begin());
				// Somewhere else all of a sudden: what was before doesn't count
				if (!gPath.empty() && (std::abs((int)gPath.back().mX - (int)step.mX) > 60 || std::abs((int)gPath.back().mY - (int)step.mY) > 60))
					gPath.clear();
				gPath.push_back(step);
			}

			void say3(bool first, const char* text, int frames)
			{
				if (first)
					say(text, frames);
			}

			const char* const COMMANDS[5] = { "JUMP", "DUCK", "RUN", "FREEZE", "ROLL" };
			const int COMMAND_FRAMES = 105;

			void updateCoach(int frame, const Visitor& visitor)
			{
				say3(frame == 130, "I'm your new COACH! Your legs belong to ME now!", 140);
				gResultTicks = std::max(gResultTicks - 1, 0);
				if (frame >= 300 && frame <= 1040 && (frame - 300) % 185 == 0)
				{
					do
						gCommand = std::min((int)(roll() * 5.0f), 4);
					while (gCommand == gLastCommand);
					gLastCommand = gCommand;
					gCommandTicks = gDoing = 0;
					gWasInAir = true;
					++gNumAsked;
					gearsounds::play(Sound::COUNT);
				}
				if (gCommand >= 0)
				{
					const uint8 pad = emu().readMemory8(0xfffff604);
					const bool inAir = !isOnGround();
					const float speed = std::fabs(getCharacterSpeed().x);
					bool done = false;
					switch (gCommand)
					{
						case 0:		done = (inAir && !gWasInAir && getCharacterSpeed().y < 0.0f);  break;
						case 1:		gDoing = ((pad & 0x02) && !inAir && speed < 0.3f) ? (gDoing + 1) : 0;  done = (gDoing > 14);  break;
						case 2:		done = (speed > 4.6f);  break;
						case 3:		gDoing = (!inAir && speed < 0.1f && (pad & 0x0c) == 0) ? (gDoing + 1) : 0;  done = (gDoing > 26);  break;
						default:	done = (isRolling() && !inAir);  break;
					}
					gWasInAir = inAir;
					if (done || ++gCommandTicks > COMMAND_FRAMES)
					{
						gResult = done ? 1 : -1;
						gResultTicks = 50;
						gCommand = -1;
						if (done)
						{
							static const char* const PRAISE[4] = { "GOOD! Now do it 500 more times!", "Not BAD! For a RODENT!", "YES! Feel the BURN!", "Faster than my GRANDMOTHER! Barely!" };
							say(PRAISE[gCount++ & 3], 90);
							giveBack(getMobile(visitor), 3);
							gearsounds::play(Sound::BUY);
						}
						else
						{
							static const char* const SCOLDING[4] = { "WRONG! CATCH!", "LAZY! Think FAST!", "My BADNIKS listen better! TAKE THIS!", "PATHETIC! HEADS UP!" };
							say(SCOLDING[(gNumAsked - 1) & 3], 90);
							lob(What::HEAVY_BALL, getMobile(visitor), 0.0f);
							gearsounds::play(Sound::SEND);
						}
					}
				}
				say3(frame == LAST_WORDS, (gCount == 0) ? "You did NOTHING! Worst student EVER! ...I'm so PROUD!" : (gCount >= gNumAsked) ? "PERFECT?! Wait. Why am I making you FASTER?!" : "Same time tomorrow! Bring a TOWEL!", 170);
			}

			void renderCoach(Drawer& drawer, int width, int height)
			{
				const int y = height - 72;			// Below what he says
				if (gCommand >= 0)
				{
					const int shake = (gCommandTicks < 20) ? (((gCommandTicks / 2) & 1) ? 3 : -3) : 0;
					drawer.printText(global::mSonicFontC, Recti(shake, y, width, 18), COMMANDS[gCommand], 5, ((gCommandTicks / 8) & 1) ? Color(1.0f, 0.95f, 0.4f) : Color(1.0f, 0.6f, 0.2f));
					const int left = 90 * std::max(COMMAND_FRAMES - gCommandTicks, 0) / COMMAND_FRAMES;
					drawer.drawRect(Recti(width / 2 - 46, y + 22, 92, 6), Color(0.05f, 0.05f, 0.1f));
					drawer.drawRect(Recti(width / 2 - 45, y + 23, left, 4), (left > 30) ? Color(0.3f, 1.0f, 0.4f) : Color(1.0f, 0.3f, 0.2f));
				}
				else if (gResultTicks > 0)
				{
					drawer.printText(global::mSonicFontC, Recti(0, y - (50 - gResultTicks) / 4, width, 18), (gResult > 0) ? "GOOD" : "TOO SLOW", 5, (gResult > 0) ? Color(0.4f, 1.0f, 0.5f, saturate((float)gResultTicks / 14.0f)) : Color(1.0f, 0.35f, 0.3f, saturate((float)gResultTicks / 14.0f)));
				}
			}

			void updateIceCream(int frame, const Visitor& visitor)
			{
				say3(frame == 130, "ICE CREAM! You look like you need a HAT!", 130);
				gWait = std::max(gWait - 1, 0);
				static const Color FLAVORS[6] = { Color(1.0f, 0.62f, 0.75f), Color(1.0f, 0.95f, 0.78f), Color(0.62f, 0.42f, 0.30f), Color(0.65f, 1.0f, 0.80f), Color(0.55f, 0.75f, 1.0f), Color(1.0f, 0.85f, 0.35f) };
				if (frame >= 290 && frame < LAST_WORDS - 80 && (frame - 290) % 72 == 0)
				{
					Thing& scoop = lob(What::SCOOP, getMobile(visitor) + Vec2f(visitor.mFacingRight ? 26.0f : -26.0f, -8.0f), 0.0f);
					scoop.mColor = FLAVORS[((frame - 290) / 72) % 6];
					gearsounds::play(Sound::TAP);
				}
				const Vec2f character = getCharacter();
				if (isRolling() && !gScoops.empty())
				{
					// It doesn't survive that
					for (size_t k = 0; k < gScoops.size(); ++k)
						splash(character - Vec2f(0.0f, 20.0f + (float)k * 7.0f), gScoops[k], 5, 2.4f);
					if (gScoops.size() >= 3 && getSpeechLeft() < 60 && frame < LAST_WORDS - 60)
						say("NOOO! That was my MASTERPIECE!", 110);
					gScoops.clear();
					gearsounds::play(Sound::KICK);
				}
				if (frame == LAST_WORDS)
				{
					say(gScoops.empty() ? "It's all on the FLOOR! ...Five-second rule!" : "And RINGS on top! ...Is that FUR in there? EWW!", 170);
					if (!gScoops.empty())
						giveBack(character - Vec2f(0.0f, 30.0f), (int)gScoops.size() * 2);
				}
			}

			const int VANISH = 330;
			const int REAPPEAR = 1000;

			void updateMagician(int frame, const Visitor& visitor)
			{
				switch (frame)
				{
					case 130:	say("Behold: ROBOTNIK the MAGNIFICENT! Nothing up my sleeves!", 150);  break;
					case VANISH:	say("I make YOU... DISAPPEAR! TA-DAA!", 120);  break;
					case 520:	say("Where ARE you? Ha! Not even I know!", 110);  break;
					case 660:	say("OK. And now... BACK! Abracadabra!", 100);  break;
					case 780:	say("ABRACADABRA! ...Hmm. HOCUS POCUS?", 100);  break;
					case 895:	say("Where did I put that BOOK? Page 1... 'Do NOT try this'...", 100);  break;
					case REAPPEAR:	say("THERE you are! Um. Close enough!", 120);  break;
					case LAST_WORDS:	say("THANK you! I'm here all week! Tip your BADNIKS!", 170);  break;
					default:	break;
				}
				const Vec2f character = getCharacter();
				if (frame == VANISH || frame == REAPPEAR || frame == REAPPEAR + 170)
				{
					playSound(0x3d);
					gearsounds::play(Sound::POWER_ON);
					for (int k = 0; k < 4; ++k)
						splash(character + Vec2f(0.0f, -10.0f + (float)k * 7.0f), COLORS[k], 7, 2.6f);
				}
				if (frame == 660 || frame == 780)
				{
					// Something else comes out of there instead
					for (int k = 0; k < 5; ++k)
						splash(getMobile(visitor) - Vec2f(0.0f, 36.0f), COLORS[k], 5, 3.0f);
					gearsounds::play(Sound::SQUEAK);
				}
				// Only a glitter gives them away
				if (frame > VANISH && frame < REAPPEAR && frame % 16 == 0)
				{
					Thing& bit = add(What::SPLASH, character + Vec2f(roll() * 22.0f - 11.0f, roll() * 30.0f - 15.0f), Vec2f(0.0f, 0.2f), 0.02f);
					bit.mColor = Color(1.0f, 0.95f, 0.6f);
				}
			}

			void updateBubbles(int frame, const Visitor& visitor)
			{
				say3(frame == 130, "BUBBLES! Who doesn't love BUBBLES? Hohoho!", 130);
				gWait = std::max(gWait - 1, 0);
				if (frame >= 290 && frame < LAST_WORDS - 160 && (frame - 290) % 95 == 0)
				{
					add(What::BUBBLE, getMobile(visitor) + Vec2f(visitor.mFacingRight ? 34.0f : -34.0f, 0.0f), Vec2f(visitor.mFacingRight ? 0.9f : -0.9f, 0.4f));
					gearsounds::play(Sound::BLIP);
				}
				if (gHeld > 0)
				{
					// Up they go, until it pops. Jumping helps
					const Vec2f character = getCharacter();
					const bool wantsOut = (gHeld > 12 && (emu().readMemory8(0xfffff605) & 0x70) != 0);
					const bool blocked = robotnikraid::isSolid(roundToInt(character.x), roundToInt(character.y) - 26) || (int)character.y < (int)emu().readMemory16(0xffffee84) + 24;
					if (++gHeld > 170 || wantsOut || blocked || !isFree() || frame >= LAST_WORDS)
					{
						gHeld = 0;
						gWait = 70;
						playSound(0x3d);
						splash(character, Color(0.8f, 0.95f, 1.0f), 16, 2.4f);
						if (isFree())
							push(getCharacterSpeed().x, wantsOut ? -5.0f : -1.0f, true);
						protect(50);
					}
					else
					{
						const float sway = std::sin((float)gHeld * 0.06f) * 0.5f;
						emu().writeMemory16(0xffffb018, (uint16)(int16)roundToInt(sway * 256.0f));
						emu().writeMemory16(0xffffb01a, (uint16)(int16)-(0x38 + 0x100));		// The rest is what gravity takes away
					}
				}
				say3(frame == LAST_WORDS, (gCount == 0) ? "You popped them ALL! You MONSTER! I'm out of soap!" : "And you're CLEAN now! You're WELCOME!", 170);
			}

			// What his remote control can do, and when
			struct Button { int mFrom; int mTo; const char* mName; };
			enum { BUTTON_PAUSE = 0, BUTTON_MUTE, BUTTON_SLOW, BUTTON_CHANNEL, BUTTON_FAST, BUTTON_REWIND };
			const Button BUTTONS[6] = { { 330, 395, "PAUSE" }, { 480, 620, "MUTE" }, { 670, 760, "SLOW MOTION" }, { 800, 840, "EGG TV" }, { 870, 990, "FAST FORWARD" }, { 1040, 1130, "REWIND" } };

			void hold()
			{
				if (gIsHolding)
					return;
				gIsHolding = true;
				for (int k = 0; k < 3; ++k)
					gSpeedBefore[k] = emu().readMemory16(0xffffb018 + k * 2);
				emu().writeMemory8(0xffffb02e, 0x81);
			}

			void updateRemote(int frame)
			{
				switch (frame)
				{
					case 130:	say("Look what I found: the REMOTE CONTROL for your GAME!", 140);  break;
					case 400:	say("It WORKS! Hohoho! What does THIS one do?", 78);  break;
					case 545:	say("(You can't HEAR me, but I'm LAUGHING!)", 75);  break;
					case 765:	say("Ugh, SO slow! Anything good on TV?", 34);  break;
					case 845:	say("Nothing. BORING! Skip to the ENDING!", 60);  break;
					case 995:	say("WAIT! I missed something! Go BACK!", 45);  break;
					case LAST_WORDS:	say("The BATTERIES! Not NOW! ...Do YOU have any?", 170);  break;
					default:	break;
				}
				++gCommandTicks;
				for (int k = 0; k < 6; ++k)
				{
					if (frame == BUTTONS[k].mFrom)
					{
						// Holding the character only works while nothing else does
						if ((k == BUTTON_PAUSE || k == BUTTON_REWIND) && (!isFree() || (k == BUTTON_REWIND && gPath.size() < 100)))
							break;
						gCommand = k;
						gCommandTicks = 0;
						gearsounds::play(Sound::TAP);
						if (k == BUTTON_PAUSE || k == BUTTON_REWIND)
							hold();
						if (k == BUTTON_MUTE)
							mute(true);
						if (k == BUTTON_REWIND)
							gearsounds::play(Sound::AIM);
					}
				}
				if (gCommand < 0)
					return;
				const bool isOver = (frame >= BUTTONS[gCommand].mTo);
				switch (gCommand)
				{
					case BUTTON_PAUSE:
						protect(20);
						ControlsIn::instance().getGamepad(0).mCurrentInput = 0;
						for (int k = 0; k < 3; ++k)
							emu().writeMemory16(0xffffb018 + k * 2, isOver ? gSpeedBefore[k] : 0);
						if (isOver)
							letGo();
						break;

					case BUTTON_MUTE:
						if (isOver)
							mute(false);
						break;

					case BUTTON_SLOW:	setGameSpeed(isOver ? 1.0f : 0.5f);  break;
					case BUTTON_FAST:	setGameSpeed(isOver ? 1.0f : 1.6f);  break;

					case BUTTON_REWIND:
					{
						protect(30);
						ControlsIn::instance().getGamepad(0).mCurrentInput = 0;
						if (gPath.size() > 2 && !isOver)
						{
							const Step step = gPath.back();
							gPath.pop_back();
							gPath.pop_back();
							emu().writeMemory16(0xffffb010, step.mX);
							emu().writeMemory16(0xffffb014, step.mY);
							emu().writeMemory16(0xffffb046, step.mLayer);
							emu().writeMemory8(0xffffb02a, (step.mFlags & ~0x28) | 0x02);
							emu().writeMemory8(0xffffb020, step.mAnimation);
							for (int k = 0; k < 3; ++k)
								emu().writeMemory16(0xffffb018 + k * 2, 0);
							break;
						}
						letGo();
						gCommand = -1;
						return;
					}

					default:
						break;
				}
				if (isOver)
					gCommand = -1;
			}

			void renderRemote(Drawer& drawer, int width, int height, int frame)
			{
				if (gCommand < 0)
					return;
				const Color green(0.45f, 1.0f, 0.5f);
				if (gCommandTicks < 5 || (gCommand == BUTTON_CHANNEL && (gCommandTicks < 12 || gCommandTicks > 30)))
				{
					// Snow
					uint32 random = (uint32)frame * 2654435761u + 7u;
					for (int y = 0; y < height; y += 12)
					{
						for (int x = 0; x < width; x += 20)
						{
							random = random * 1103515245 + 12345;
							const float gray = (float)((random >> 16) & 0xff) / 255.0f;
							drawer.drawRect(Recti(x, y, 20, 12), Color(gray, gray, gray, 0.75f));
						}
					}
				}
				else if (gCommand == BUTTON_CHANNEL)
				{
					// Test card. It's the only thing on
					for (int k = 0; k < 7; ++k)
						drawer.drawRect(Recti(k * width / 7, 0, width / 7 + 1, height), COLORS[k]);
					drawer.drawRect(Recti(width / 2 - 100, height / 2 - 22, 200, 44), Color(0.05f, 0.05f, 0.08f));
					drawer.printText(global::mSonicFontC, Recti(0, height / 2 - 18, width, 18), "EGG TV", 5, Color(1.0f, 0.85f, 0.25f));
					drawer.printText(global::mOxyfontTiny, Recti(0, height / 2 + 5, width, 10), "All Robotnik. All day.", 5, Color::WHITE);
				}
				else if (gCommand == BUTTON_REWIND || gCommand == BUTTON_FAST)
				{
					// Tapes looked like that
					for (int k = 0; k < 5; ++k)
					{
						const int y = ((k * 53 + frame * ((gCommand == BUTTON_REWIND) ? 7 : -9)) % height + height) % height;
						drawer.drawRect(Recti(0, y, width, 2 + (k & 1) * 2), Color(1.0f, 1.0f, 1.0f, 0.28f));
					}
				}
				drawer.drawRect(Recti(8, height - 70, global::mSonicFontC.getWidth(BUTTONS[gCommand].mName) + 42, 26), Color(0.0f, 0.03f, 0.0f, 0.6f));
				drawer.printText(global::mSonicFontC, Recti(40, height - 66, 0, 18), BUTTONS[gCommand].mName, 1, green);
				const int x = 16, y = height - 64;
				const auto drawTriangle = [&](int left, bool toTheRight)
				{
					for (int k = 0; k < 7; ++k)
						drawer.drawRect(Recti(toTheRight ? (left + k) : (left + 6 - k), y + k, 1, 14 - k * 2), green);
				};
				switch (gCommand)
				{
					case BUTTON_PAUSE:
						drawer.drawRect(Recti(x + 2, y, 5, 14), green);
						drawer.drawRect(Recti(x + 11, y, 5, 14), green);
						break;
					case BUTTON_MUTE:
						drawer.drawRect(Recti(x + 2, y + 4, 5, 6), green);
						for (int k = 0; k < 6; ++k)
							drawer.drawRect(Recti(x + 6 + k, y + 5 - k, 1, 4 + k * 2), green);
						for (int k = 0; k < 7; ++k)
						{
							drawer.drawRect(Recti(x + 13 + k, y + 4 + k, 2, 1), Color(1.0f, 0.3f, 0.3f));
							drawer.drawRect(Recti(x + 13 + k, y + 10 - k, 2, 1), Color(1.0f, 0.3f, 0.3f));
						}
						break;
					case BUTTON_REWIND:		drawTriangle(x, false);  drawTriangle(x + 8, false);  break;
					case BUTTON_FAST:		drawTriangle(x, true);  drawTriangle(x + 8, true);  break;
					case BUTTON_SLOW:		drawer.drawRect(Recti(x, y, 3, 14), green);  drawTriangle(x + 6, true);  break;
					default:				drawTriangle(x + 4, true);  break;
				}
			}

			void updateChicks(int frame, const Visitor& visitor)
			{
				say3(frame == 130, "EGGS! From my own CHICKENS! Fear them!", 130);
				if (frame == 250)
				{
					// Room for all of them, even if nobody has moved so far
					const Vec2f character = getCharacter();
					const Step now = gPath.empty() ? Step() : gPath.back();
					float ground = character.y + 19.0f;
					std::vector<Step> path;
					for (int k = 1; k <= 30; ++k)
					{
						const float x = character.x + (float)(isFacingLeft() ? k : -k) * 3.5f;
						if (robotnikraid::isSolid(roundToInt(x), roundToInt(ground) - 14) || !findGround(roundToInt(x), roundToInt(ground) - 10, 24, ground))
							break;
						Step step = now;
						step.mX = (uint16)roundToInt(x);
						step.mY = (uint16)(roundToInt(ground) - 19);
						path.insert(path.begin(), step);
					}
					if (gPath.size() < 28 && !path.empty())
						gPath.insert(gPath.begin(), path.begin(), path.end());
				}
				if (frame >= 290 && frame < 290 + 6 * 105 && (frame - 290) % 105 == 0)
				{
					lob(What::EGG, getMobile(visitor) + Vec2f(0.0f, 20.0f), 40.0f);
					gearsounds::play(Sound::SEND);
				}
				if (frame == LAST_WORDS)
					say("They like you BETTER?! FINE! I'm keeping the OMELETTE!", 170);
				if (frame == 1400)
				{
					// They leave something for their mom
					if (gCount > 0)
						giveBack(getCharacter() + Vec2f(0.0f, 10.0f), gCount * 2);
				}
			}

			// ----- Somebody else picked up the phone -----

			const What OWN_BADNIKS[6] = { What::BUG, What::TOASTER, What::PLANE, What::DUCK, What::KETTLE, What::PRINTER };
			struct Question { const char* mText; bool mIsYes; const char* mRight; const char* mWrong; };
			const Question QUESTIONS[9] =
			{
				{ "Is a hedgehog FASTER than a printer?",		true,	"YES! Everything is!",				"Have you ever MET a printer?" },
				{ "Do I have a REAL mustache?",					false,	"Right! I mean... HEY!",			"Aww, thank you! It's cardboard." },
				{ "Is 1 + 1 = 11?",								false,	"Correct! I checked. Twice.",		"In JavaScript, maybe!" },
				{ "Would YOU share a chili dog with me?",		true,	"You're so KIND! *sniff*",			"...I don't have a mouth anyway." },
				{ "Is Tails' real name MILES PER HOUR?",		false,	"It's Miles PROWER! Good one!",		"So close! It's Prower!" },
				{ "Is this the most evil quiz EVER?",			true,	"MUAHAHA! ...Ha. Was that OK?",		"I'll try to be more evil. Sorry!" },
				{ "Should you drink water sometimes?",			true,	"YES! Go get some, I'll wait!",		"Drink water! That's an ORDER! Please!" },
				{ "Can Knuckles share POWER in the end?",		false,	"He'd rather FLEX his muscles!",	"His muscles say: nope!" },
				{ "Are my badniks at least a LITTLE scary?",	true,	"Yay! I'll tell the duck!",			"The duck heard that, you know." }
			};
			const int QUIZ_FRAMES = 125;
			int gAsked[3] = { 0, 1, 2 };

			void updateQuiz(int frame, const Visitor& visitor)
			{
				if (frame == 1)
				{
					for (int k = 0; k < 3; ++k)
						gAsked[k] = (k * 3 + std::min((int)(roll() * 3.0f), 2));
				}
				for (int k = 0; k < 3; ++k)
				{
					const Question& question = QUESTIONS[gAsked[k]];
					const int time = frame - (400 + k * 192);
					if (time == 0)
					{
						say(question.mText, QUIZ_FRAMES + 5);
						gCommand = k;
						gCommandTicks = gDoing = 0;
						gWasInAir = true;
						gearsounds::play(Sound::COUNT);
					}
					if (time < 0 || time > QUIZ_FRAMES || gCommand != k)
						continue;
					++gCommandTicks;
					const bool inAir = !isOnGround();
					if (inAir && !gWasInAir && time > 12)
					{
						gDoing = 1;
						gearsounds::play(Sound::BLIP);
					}
					gWasInAir = inAir;
					if (time < QUIZ_FRAMES)
						continue;
					const bool isRight = ((gDoing != 0) == question.mIsYes);
					say(isRight ? question.mRight : question.mWrong, 62);
					gearsounds::play(isRight ? Sound::BUY : Sound::REFUSED);
					if (isRight)
						++gCount;
					giveBack(getMobile(visitor), isRight ? 5 : 1);			// There are no losers in this quiz
					gCommand = -1;
				}
			}

			void renderQuiz(Drawer& drawer, int width, int height)
			{
				const Recti box(width / 2 - 66, height - 48, 132, 24);
				drawer.drawRect(box, Color(0.08f, 0.05f, 0.14f, 0.88f));
				for (int side = 0; side < 2; ++side)
				{
					const bool isChosen = ((gDoing != 0) == (side == 0));
					const Recti rect(box.x + 3 + side * 64, box.y + 3, 62, 13);
					drawer.drawRect(rect, !isChosen ? Color(0.2f, 0.18f, 0.26f) : (side == 0) ? Color(0.15f, 0.6f, 0.25f) : Color(0.75f, 0.2f, 0.2f));
					drawer.printText(global::mOxyfontTiny, rect, (side == 0) ? "YES (jump!)" : "NO", 5, isChosen ? Color::WHITE : Color(0.6f, 0.6f, 0.65f));
				}
				drawer.drawRect(Recti(box.x + 3, box.y + 18, 126 * std::max(QUIZ_FRAMES - gCommandTicks, 0) / QUIZ_FRAMES, 3), Color(0.92f, 0.5f, 0.35f));
			}

			void updateGarden(int frame)
			{
				const Vec2f character = getCharacter();
				if (frame > 370 && frame < 1280 && isOnGround() && std::fabs(character.x - gLastFlowerX) > 27.0f && gCount < 45)
				{
					float ground = 0.0f;
					if (findGround(roundToInt(character.x), roundToInt(character.y) + 4, 34, ground))
					{
						gLastFlowerX = character.x;
						Thing& flower = add(What::FLOWER, Vec2f(character.x, ground));
						const Color& color = COLORS[gCount % 7];
						flower.mColor = Color(0.45f + color.r * 0.55f, 0.45f + color.g * 0.55f, 0.45f + color.b * 0.55f);
						if (++gCount % 3 == 0)
							gearsounds::play(Sound::BLIP);
					}
				}
			}

			void updateStandIn(int frame, const Visitor& visitor)
			{
				static const char* const PLANS[3] = { "Go, my BADNIKS! I built them MYSELF!", "", "I planted BOMBS! They go off when you WALK!" };
				switch (frame)
				{
					case 100:	say("HOHO... HO? I am the EGG MAN! Grrr!", 130);  break;
					case 245:	say((gVariant == 1) ? "Answer my EVIL QUIZ! JUMP if it's YES!" : "(Was that evil enough? I practiced.)", (gVariant == 1) ? 145 : 110);  break;
					case 370:
						if (gVariant != 1)
							say(PLANS[gVariant], 120);
						break;
					case 560:
						if (gVariant == 2)
							say("Wait. These bombs have PETALS.", 120);
						break;
					case 700:
						if (gVariant == 0)
							say("Behold my, uh, EVIL... household items!", 110);
						break;
					case 790:
						if (gVariant == 2)
							say("I think I ordered the wrong SEEDS. Keep walking?", 130);
						break;
					case 980:	say("Ah! My MUSTACHE! Don't look!", 110);  gearsounds::play(Sound::SQUEAK);  break;
					case 1100:	say("OK, OK. It's me, Claude. Robotnik was in the bathtub.", 170);  break;
					case 1290:
						say((gVariant == 2) ? "Look at this GARDEN! One ring per flower, and 10 more!" : (gVariant == 1 && gCount == 3) ? "ALL THREE right! You're a genius! Here, 10 rings!" : "You're doing GREAT, by the way! Here, 10 rings!", 170);
						giveBack(getMobile(visitor), (gVariant == 2) ? (10 + std::min(gCount, 45)) : 10);
						break;
					default:	break;
				}
				if (gVariant == 1)
					updateQuiz(frame, visitor);
				else if (gVariant == 2)
					updateGarden(frame);
				if (gVariant != 0)
					return;
				static const int TIMES[5] = { 390, 500, 640, 760, 880 };
				if (frame == 1)
					gNumAsked = (int)(roll() * 720.0f);			// Which ones it brought
				for (int k = 0; k < 5; ++k)
				{
					if (frame != TIMES[k])
						continue;
					// Each time others, and no two the same in a row
					const What what = OWN_BADNIKS[(gNumAsked + k * ((gNumAsked & 64) ? 5 : 1)) % 6];
					static const float AHEAD[5] = { 64.0f, -58.0f, 104.0f, -96.0f, 30.0f };
					Thing& badnik = lob(what, getMobile(visitor), AHEAD[k]);
					badnik.mTicks = 0;
					badnik.mTurn = (what == What::PLANE) ? 1.0f : 0.0f;
					gearsounds::play(Sound::SEND);
				}
			}
		}

		void preparePictures()
		{
			if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
				return;
			for (int k = 0; k < _NUM_PICTURES; ++k)
			{
				gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_visitjobs_%d", k));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				paint((Picture)k, sprite.accessBitmap());
				const int width = sprite.getBitmap().getWidth(), height = sprite.getBitmap().getHeight();
				// What stands on the ground is measured from its feet, a balloon from its knot
				const bool stands = (k == BANANA || k == PIZZA || k == BALLOON || k == PARACHUTE || k == SIGN || (k >= BUG_1 && k <= TOASTER_2) || (k >= CHICK_1 && k <= FLOWER));
				sprite.mOffset = Vec2i(-width / 2, stands ? -height : (k == NOZZLE || k == HOOK) ? 0 : (-height / 2));
				++item.mChangeCounter;
			}
		}

		void paint(Picture picture, Bitmap& outBitmap)
		{
			if (picture >= SPARK && picture <= SPARK_TALKING)
			{
				paintSpark(picture - SPARK, outBitmap);
				return;
			}
			if (picture == SOAP_BUBBLE)
			{
				paintBubble(outBitmap);
				return;
			}
			const Art& art = arts::ALL[picture];
			const int width = (int)strlen(art.mRows[0]);
			outBitmap.create(width, art.mHeight, 0);
			for (int y = 0; y < art.mHeight; ++y)
			{
				for (int x = 0; x < width && art.mRows[y][x] != 0; ++x)
				{
					const uint32 color = getColor(art.mRows[y][x]);
					if (color != 0)
						outBitmap.setPixel(x, y, color);
				}
			}
		}

		void drawPicture(Picture picture, float x, float y, uint16 queue, const Color& color, float angle, const Vec2f& scale, bool flip)
		{
			const Vec2i camera = getCamera();
			RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], Vec2i(roundToInt(x) - camera.x, roundToInt(y) - camera.y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
		}

		void start(Kind kind, const std::string& tipster)
		{
			gKind = kind;
			gTipster = tipster;
			gThings.clear();
			gThings.reserve(MOST_THINGS);
			gTaken = gCount = gWait = gHurtFace = gTint = 0;
			gFat = 0.0f;
			gStill = gFast = gHigh = gLastSpeed = 0;
			gLastX = 0.0f;
			for (Balloon& balloon : gBalloons)
				balloon = Balloon();
			gScoops.clear();
			gPath.clear();
			gHeld = gCommandTicks = gDoing = gResult = gResultTicks = gNumAsked = 0;
			gCommand = gLastCommand = -1;
			gLastFlowerX = -1000.0f;
			gVariant = std::min((int)(roll() * 3.0f), 2);
			preparePictures();
			if (kind == Kind::REMOTE || kind == Kind::CHICKS)
				gPath.reserve(LONGEST_PATH + 1);
			if (kind == Kind::STATUES)
				robotnikland::prepareStatue();
		}

		void update(int frame, int left, const Visitor& visitor)
		{
			gHurtFace = std::max(gHurtFace - 1, 0);
			gTint = std::max(gTint - 1, 0);
			if (gKind == Kind::REMOTE || gKind == Kind::CHICKS)
				rememberStep();
			for (size_t k = 0; k < gThings.size(); ++k)
			{
				// By value: some of them make more
				Thing thing = gThings[k];
				updateThing(thing, visitor, left);
				gThings[k] = thing;
			}
			gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mGone; }), gThings.end());
			switch (gKind)
			{
				case Kind::VACUUM:		updateVacuum(frame, visitor);	break;
				case Kind::TICKETS:		updateTickets(frame, visitor);	break;
				case Kind::PAINT:		updatePaint(frame, visitor);	break;
				case Kind::KARAOKE:		updateKaraoke(frame, visitor);	break;
				case Kind::BALLOONS:	updateBalloons(frame);			break;
				case Kind::DISCO:		updateDisco(frame);				break;
				case Kind::SNOW:		updateSnow(frame, visitor);		break;
				case Kind::PIZZA:		updatePizza(frame, visitor);	break;
				case Kind::FISHING:		updateFishing(frame, visitor);	break;
				case Kind::STATUES:		updateStatues(frame);			break;
				case Kind::STAND_IN:	updateStandIn(frame, visitor);	break;
				case Kind::COACH:		updateCoach(frame, visitor);	break;
				case Kind::ICE_CREAM:	updateIceCream(frame, visitor);	break;
				case Kind::MAGICIAN:	updateMagician(frame, visitor);	break;
				case Kind::BUBBLES:		updateBubbles(frame, visitor);	break;
				case Kind::REMOTE:		updateRemote(frame);			break;
				case Kind::CHICKS:		updateChicks(frame, visitor);	break;
				default:				break;
			}
		}

		void stop()
		{
			if (gTaken > 0)
				changeRings(gTaken);
			gTaken = 0;
			letGo();
			mute(false);
			setGameSpeed(1.0f);
			gThings.clear();
		}

		bool drawVisitor(const Visitor& visitor)
		{
			if (visitor.mAlpha <= 0.0f)
				return true;
			const Vec2f mobile = getMobile(visitor);
			if (gKind == Kind::STAND_IN)
			{
				const Color color(1.0f, 1.0f, 1.0f, visitor.mAlpha);
				const bool isTalking = (getSpeechLeft() > 25 && (visitor.mAge / 7) & 1);
				const bool isBlinking = (visitor.mAge % 170 > 162);
				const float wiggle = std::sin((float)visitor.mAge * 0.08f) * 0.06f;
				drawPicture(isBlinking ? SPARK_BLINKING : isTalking ? SPARK_TALKING : SPARK, mobile.x, mobile.y - 14.0f, 0x9e12, color, wiggle);
				drawPicture(CARTON, mobile.x, mobile.y + 6.0f, 0x9e14, color, 0.0f, Vec2f(1.0f, 1.0f), false);
				return true;
			}
			if (gHurtFace <= 0)
				return false;
			const Vec2i camera = getCamera();
			robotnikraid::drawRobotnik(2, roundToInt(mobile.x) - camera.x + ((gHurtFace & 2) ? 1 : -1), roundToInt(mobile.y) - camera.y, visitor.mFacingRight, visitor.mAlpha);
			return true;
		}

		namespace
		{
			void drawBubble(const Vec2f& center, float scale, float grown, float fade)
			{
				const float size = std::max(scale * grown, 0.05f);
				drawPicture(SOAP_BUBBLE, center.x, center.y, 0x9e16, Color(1.0f, 1.0f, 1.0f, fade), 0.0f, Vec2f(size, size));
			}
		}

		void draw(int frame, float fade, const Visitor& visitor)
		{
			const Vec2f mobile = getMobile(visitor);
			const Vec2f character = getCharacter();
			const Vec2i camera = getCamera();
			const Color faded(1.0f, 1.0f, 1.0f, visitor.mAlpha);
			for (const Thing& thing : gThings)
			{
				Color color = thing.mColor;
				color.a = fade;
				const Vec2f& p = thing.mPosition;
				switch (thing.mWhat)
				{
					case What::RING_TO_HIM:
					case What::RING_TO_THEM:
						if (thing.mTicks >= thing.mWait)
						{
							// Turning, as rings do
							drawPicture(RING, p.x, p.y, 0x9e15, color, 0.0f, Vec2f(std::fabs(std::cos((float)thing.mTicks * 0.2f)) * 0.85f + 0.15f, 1.0f));
						}
						break;

					case What::SPLASH:
						color.a *= saturate((float)(46 - thing.mTicks) / 14.0f);
						drawBar(p.x, p.y, (thing.mTicks & 4) ? 2.0f : 3.0f, 3.0f, color, 0x9e13);
						break;

					case What::PAINT:
						if (thing.mLies)
						{
							for (int k = 0; k < 3; ++k)
								drawBar(p.x - 12.0f + (float)(k * 3), p.y - 2.0f + (float)k, 24.0f - (float)(k * 6), 2.0f, Color(color.r, color.g, color.b, fade * saturate((float)(500 - thing.mTicks) / 60.0f)), 0x9e10);
							break;
						}
						drawPicture(BLOB, p.x, p.y, 0x9e13, color, 0.0f, Vec2f(1.0f, 1.15f));
						break;

					case What::SNOWBALL:	drawPicture(BLOB, p.x, p.y, 0x9e13, Color(1.35f, 1.4f, 1.5f, fade), (float)thing.mTicks * 0.1f, Vec2f(1.5f, 1.5f));  break;
					case What::TOMATO:		drawPicture(BLOB, p.x, p.y, 0x9e15, Color(1.3f, 0.25f, 0.2f, fade), (float)thing.mTicks * 0.1f);  break;
					case What::PIZZA:		drawPicture(visitjobs::PIZZA, p.x, p.y + 1.0f, 0x9b20, color, thing.mAngle);  break;
					case What::NOTE:		drawPicture(visitjobs::NOTE, p.x, p.y, 0x9e13, Color(color.r * 1.2f, color.g * 1.2f, color.b * 1.2f, fade * saturate((float)(150 - thing.mTicks) / 20.0f)), thing.mAngle, Vec2f(1.6f, 1.6f));  break;
					case What::TOAST:		drawPicture(visitjobs::TOAST, p.x, p.y, 0x9e13, color, thing.mAngle);  break;
					case What::BUG:			drawPicture((thing.mWait == 0 && ((thing.mTicks / 6) & 1)) ? BUG_2 : BUG_1, p.x, p.y + 1.0f, 0x9e10, color, 0.0f, Vec2f(1.35f, 1.35f), thing.mTurn < 0.0f);  break;
					case What::PLANE:		drawPicture(visitjobs::PLANE, p.x, p.y, 0x9e13, color, thing.mAngle, Vec2f(1.2f, 1.2f), thing.mSpeed.x < 0.0f);  break;
					case What::TOASTER:
					{
						const float squash = (thing.mLies && thing.mWait < 12) ? 0.16f : 0.0f;
						drawPicture((thing.mLies && thing.mWait >= 12) ? TOASTER_1 : TOASTER_2, p.x, p.y + 1.0f, 0x9e10, color, 0.0f, Vec2f(1.3f + squash, 1.3f - squash), thing.mPosition.x > character.x);
						break;
					}

					case What::HEAVY_BALL:
						drawPicture(BLOB, p.x, p.y - 9.0f, 0x9e15, Color(0.75f, 0.42f, 0.2f, fade), thing.mAngle, Vec2f(1.9f, 1.9f));
						break;

					case What::SCOOP:		drawPicture(visitjobs::SCOOP, p.x, p.y, 0x9e13, color);  break;
					case What::BUBBLE:		drawBubble(p, 1.0f + std::sin((float)thing.mTicks * 0.1f) * 0.05f, saturate((float)thing.mTicks / 20.0f), fade);  break;
					case What::EGG:			drawPicture(visitjobs::EGG, p.x + ((thing.mLies && thing.mTicks > 35) ? (((thing.mTicks / 3) & 1) ? 1.0f : -1.0f) : 0.0f), p.y + 1.0f, 0x9e10, color, thing.mLies ? 0.0f : (float)thing.mTicks * 0.1f);  break;
					case What::CHICK:
					{
						const float hop = thing.mLies ? 0.0f : std::fabs(std::sin((float)(thing.mTicks + thing.mWait * 5) * 0.28f)) * 5.0f;
						drawPicture((!thing.mLies && ((thing.mTicks / 4) & 1)) ? CHICK_2 : CHICK_1, p.x, p.y + 1.0f - hop, 0x9e10, color, 0.0f, Vec2f(1.0f, 1.0f), thing.mTurn < 0.0f);
						break;
					}
					case What::DUCK:		drawPicture(visitjobs::DUCK, p.x, p.y + 1.0f, 0x9e10, color, thing.mLies ? (std::sin((float)thing.mTicks * 0.2f) * 0.14f) : 0.0f, Vec2f(1.2f, 1.2f), thing.mPosition.x > character.x);  break;
					case What::KETTLE:
					{
						const float shake = (thing.mWait > 90 && thing.mWait < 130) ? (((thing.mTicks / 2) & 1) ? 1.0f : -1.0f) : 0.0f;
						drawPicture(visitjobs::KETTLE, p.x + shake, p.y + 1.0f, 0x9e10, color, 0.0f, Vec2f(1.2f, 1.2f));
						break;
					}
					case What::PRINTER:		drawPicture(visitjobs::PRINTER, p.x + ((thing.mWait >= 500 || (thing.mLies && thing.mWait % 85 > 60)) ? (((thing.mTicks / 2) & 1) ? 1.0f : 0.0f) : 0.0f), p.y + 1.0f, 0x9e10, color, 0.0f, Vec2f(1.25f, 1.25f));  break;
					case What::STEAM:		drawPicture(BLOB, p.x, p.y, 0x9e13, Color(1.4f, 1.4f, 1.5f, fade * 0.6f * (1.0f - (float)thing.mTicks / 41.0f)), 0.0f, Vec2f(0.8f + (float)thing.mTicks * 0.05f, 0.8f + (float)thing.mTicks * 0.05f));  break;
					case What::FLOWER:
					{
						// Up it grows, a bit too far, and back
						const float age = (float)thing.mTicks;
						const float grown = 1.35f * ((age < 14.0f) ? (age / 14.0f * 1.2f) : std::max(1.2f - (age - 14.0f) * 0.03f, 1.0f));
						drawPicture(visitjobs::FLOWER, p.x, p.y + 1.0f, 0x9e10, color, std::sin(age * 0.05f + p.x) * 0.08f, Vec2f(grown, grown));
						break;
					}

					case What::POPPED:
					{
						const float size = 0.7f + (float)thing.mTicks * 0.09f;
						color.a *= 1.0f - (float)thing.mTicks / 15.0f;
						drawPicture(BLOB, p.x, p.y - 8.0f, 0x9e16, color, 0.0f, Vec2f(size * 2.0f, size * 2.0f));
						break;
					}

					case What::STATUE:
						if (!thing.mLies)
						{
							const float near = saturate(0.3f + (float)thing.mTicks / 100.0f);
							const bool isRed = (thing.mTicks > 40 && ((thing.mTicks / 4) & 1));
							for (int k = 0; k < 3; ++k)
								drawBar(p.x - 28.0f * near + (float)(k * 3), thing.mGround - 2.0f + (float)k * 2.0f, 56.0f * near - (float)(k * 6), 2.0f, isRed ? Color(0.9f, 0.0f, 0.0f, 0.6f) : Color(0.0f, 0.0f, 0.0f, 0.45f), 0x9e10);
							if (thing.mTicks < 70)
								break;
						}
						if (fade > 0.5f)
							robotnikland::drawStatueAt(roundToInt(p.x), roundToInt(p.y), camera.x, camera.y);
						break;

					default:
						break;
				}
			}

			Color tint = gTintColor;
			bool isTinted = (gTint > 0);
			Vec2f scale(1.0f, 1.0f);
			switch (gKind)
			{
				case Kind::VACUUM:
				{
					if (frame >= 985)
						break;
					// It gets fuller and fuller
					const float full = saturate((float)(frame - 300) / 600.0f);
					const float shake = (frame > 905) ? (((frame / 2) & 1) ? 0.12f : -0.12f) : 0.0f;
					const bool isSucking = (frame >= 300 && frame < 900 && (frame - 300) % 200 < 130);
					const float pulse = isSucking ? std::sin((float)frame * 0.7f) * 0.04f : 0.0f;
					const float size = 0.55f + full * 0.95f;
					drawPicture(BAG, mobile.x - (visitor.mFacingRight ? 30.0f : -30.0f), mobile.y + 12.0f, 0x9e11, faded, 0.0f, Vec2f(size + pulse + shake, size - pulse - shake));
					const Vec2f nozzle = mobile + Vec2f(visitor.mFacingRight ? 26.0f : -26.0f, 18.0f);
					for (int k = 0; k < 5; ++k)
						drawBar(nozzle.x - 2.0f - (visitor.mFacingRight ? 1.0f : -1.0f) * (float)(k * k) * 0.8f, nozzle.y - 3.0f - (float)k * 3.0f, 5.0f, 4.0f, Color(0.35f, 0.35f, 0.45f, visitor.mAlpha), 0x9e13);
					drawPicture(NOZZLE, nozzle.x, nozzle.y, 0x9e14, faded, visitor.mFacingRight ? -0.35f : 0.35f);
					for (int k = 0; k < 9 && isSucking; ++k)
					{
						const float share = 1.0f - (float)((frame * 3 + k * 37) % 100) / 100.0f;
						const Vec2f from = character + Vec2f((float)((k * 23) % 60) - 30.0f, (float)((k * 31) % 44) - 22.0f);
						const Vec2f point = nozzle + Vec2f(0.0f, 9.0f) + (from - nozzle) * share;
						drawBar(point.x, point.y, 4.0f, 1.0f, Color(1.0f, 1.0f, 1.0f, 0.6f * (1.0f - share * 0.6f)), 0x9e13);
					}
					break;
				}

				case Kind::TICKETS:
				{
					drawPicture(SIGN, mobile.x + (visitor.mFacingRight ? 34.0f : -34.0f), mobile.y + 26.0f, 0x9e11, faded);
					const bool isOn = ((visitor.mAge / 12) & 1) != 0;
					drawBar(mobile.x - 8.0f, mobile.y - 40.0f, 8.0f, 5.0f, Color(isOn ? 1.0f : 0.4f, 0.1f, 0.1f, visitor.mAlpha), 0x9e14);
					drawBar(mobile.x, mobile.y - 40.0f, 8.0f, 5.0f, Color(0.1f, 0.3f, isOn ? 0.5f : 1.0f, visitor.mAlpha), 0x9e14);
					break;
				}

				case Kind::KARAOKE:
				{
					const float side = visitor.mFacingRight ? 1.0f : -1.0f;
					const float x = mobile.x + side * 25.0f, y = mobile.y - 6.0f;
					drawBar(x - 1.0f, y, 2.0f, 16.0f, Color(0.2f, 0.2f, 0.25f, visitor.mAlpha), 0x9e14);
					drawPicture(BLOB, x, y - 2.0f, 0x9e15, Color(0.8f, 0.8f, 0.9f, visitor.mAlpha), 0.0f, Vec2f(0.8f, 0.8f));
					break;
				}

				case Kind::BALLOONS:
					for (int k = 0; k < 4 && frame > 300; ++k)
					{
						const Balloon& balloon = gBalloons[k];
						if (balloon.mGone)
							continue;
						const Vec2f way = character + Vec2f(0.0f, -10.0f) - balloon.mPlace;
						const int steps = 14;
						for (int i = 0; i < steps; ++i)
						{
							const float share = (float)i / (float)steps;
							drawBar(balloon.mPlace.x + way.x * share, balloon.mPlace.y + way.y * share, 1.0f, std::fabs(way.y) / (float)steps + 1.0f, Color(0.95f, 0.95f, 0.95f, 0.8f), 0x9b20);
						}
						drawPicture(BALLOON, balloon.mPlace.x, balloon.mPlace.y, 0x9e13, Color(COLORS[k].r * 1.3f, COLORS[k].g * 1.3f, COLORS[k].b * 1.3f), std::sin((float)frame * 0.06f + (float)k) * 0.12f);
					}
					break;

				case Kind::DISCO:
				{
					const bool isOn = (frame > 270 && frame < LAST_WORDS);
					const Vec2f ball = mobile + Vec2f(0.0f, 46.0f);
					drawBar(ball.x, mobile.y + 20.0f, 1.0f, 18.0f, Color(0.7f, 0.7f, 0.8f, visitor.mAlpha), 0x9e11);
					drawPicture(BALL, ball.x, ball.y, 0x9e13, Color(1.1f, 1.1f, 1.1f, visitor.mAlpha), 0.0f, Vec2f(1.1f, 1.1f), ((frame / 8) & 1) != 0);
					if (!isOn)
						break;
					// Its lights, all over the place
					for (int k = 0; k < 16; ++k)
					{
						const float angle = (float)frame * 0.018f * ((k & 1) ? 1.0f : -1.0f) + (float)k * 0.785f;
						const float reach = 56.0f + (float)((k * 37) % 90);
						const Color& color = COLORS[k % 7];
						drawBar(ball.x + std::cos(angle) * reach * 1.5f - 5.0f, ball.y + std::sin(angle) * reach * 0.7f - 3.0f, 10.0f, 6.0f, Color(color.r, color.g, color.b, 0.42f), 0x9e10);
					}
					tint = COLORS[(frame / BEAT) % 7];
					tint = Color(0.5f + tint.r * 0.7f, 0.5f + tint.g * 0.7f, 0.5f + tint.b * 0.7f);
					isTinted = true;
					break;
				}

				case Kind::PIZZA:
				{
					const float back = saturate((float)(1500 - frame) / 60.0f);
					scale = Vec2f(1.0f + gFat * back, 1.0f + gFat * back * 0.12f);
					break;
				}

				case Kind::FISHING:
				{
					const Vec2f rod = mobile + Vec2f(visitor.mFacingRight ? 34.0f : -34.0f, -14.0f);
					for (int k = 0; k < 9; ++k)
						drawBar(mobile.x + (rod.x - mobile.x) * (float)(k + 2) / 10.0f - 1.0f, mobile.y + 6.0f + (rod.y - mobile.y - 6.0f) * (float)(k + 2) / 10.0f, 4.0f, 2.0f, Color(0.6f, 0.35f, 0.15f, visitor.mAlpha), 0x9e13);
					const Vec2f way = gBait - rod;
					const int steps = clamp((int)(getLength(way) / 4.0f), 1, 60);
					for (int k = 0; k < steps; ++k)
						drawBar(rod.x + way.x * (float)k / (float)steps, rod.y + way.y * (float)k / (float)steps - 6.0f * (float)k / (float)steps, 1.0f, std::max(std::fabs(way.y) / (float)steps, 1.0f), Color(0.95f, 0.95f, 1.0f, 0.75f * visitor.mAlpha), 0x9e13);
					drawPicture(HOOK, gBait.x, gBait.y - 6.0f, 0x9e14, faded);
					if (gWait < 60)
					{
						drawPicture(RING, gBait.x, gBait.y + 8.0f, 0x9e15, faded, 0.0f, Vec2f(std::fabs(std::cos((float)frame * 0.1f)) * 0.85f + 0.15f, 1.0f));
					}
					break;
				}

				case Kind::COACH:
				{
					const float side = visitor.mFacingRight ? 1.0f : -1.0f;
					const float shout = (gCommand >= 0 && gCommandTicks < 24) ? std::sin((float)gCommandTicks * 0.9f) * 0.12f : 0.0f;
					drawPicture(visitjobs::MEGAPHONE, mobile.x + side * 27.0f, mobile.y - 4.0f, 0x9e14, faded, 0.0f, Vec2f(1.1f + shout, 1.1f + shout), side < 0.0f);
					drawBar(mobile.x - 14.0f, mobile.y - 25.0f, 28.0f, 3.0f, Color(0.9f, 0.1f, 0.1f, visitor.mAlpha), 0x9e13);		// A headband
					break;
				}

				case Kind::ICE_CREAM:
				{
					drawPicture(visitjobs::CONE, mobile.x + (visitor.mFacingRight ? 28.0f : -28.0f), mobile.y + 6.0f, 0x9e14, faded, 0.0f, Vec2f(1.2f, 1.2f));
					drawPicture(visitjobs::SCOOP, mobile.x + (visitor.mFacingRight ? 28.0f : -28.0f), mobile.y - 5.0f, 0x9e13, Color(1.0f, 0.65f, 0.8f, visitor.mAlpha));
					// The higher, the wobblier
					const float lean = clamp(getCharacterSpeed().x * -0.55f, -4.0f, 4.0f);
					for (size_t k = 0; k < gScoops.size(); ++k)
					{
						const float share = (float)(k + 1);
						const float x = character.x + lean * share * share * 0.12f + std::sin((float)frame * 0.09f + share * 0.5f) * share * 0.45f;
						const float squash = (gWait > 0) ? std::sin((float)gWait * 0.4f) * 0.12f : 0.0f;
						Color color = gScoops[k];
						color.a = fade;
						drawPicture(visitjobs::SCOOP, x, character.y - 21.0f - (float)k * 7.5f, 0x9e10 + (uint16)k, color, 0.0f, Vec2f(1.05f + squash, 1.05f - squash));
					}
					break;
				}

				case Kind::MAGICIAN:
				{
					drawPicture(visitjobs::HAT, mobile.x, mobile.y - 31.0f, 0x9e14, faded, visitor.mFacingRight ? 0.12f : -0.12f, Vec2f(1.25f, 1.25f));
					const float side = visitor.mFacingRight ? 1.0f : -1.0f;
					const float wave = std::sin((float)frame * 0.12f) * 6.0f;
					for (int k = 0; k < 8; ++k)
						drawBar(mobile.x + side * (20.0f + (float)k * 2.0f), mobile.y + 6.0f - (float)k * (1.2f + wave * 0.12f), 3.0f, 2.0f, (k > 5) ? Color(1.0f, 1.0f, 1.0f, visitor.mAlpha) : Color(0.1f, 0.08f, 0.12f, visitor.mAlpha), 0x9e14);
					if (frame >= VANISH && frame < REAPPEAR)
					{
						// Now you see them, now you don't
						const float gone = saturate((float)(frame - VANISH) / 14.0f);
						const float glimpse = (frame % 130 > 118) ? 0.35f : 0.0f;
						tint = Color(1.0f, 1.0f, 1.0f, std::max(1.0f - gone, glimpse));
						changeCharacter(Vec2f(1.0f, 1.0f), &tint);
					}
					else if (frame >= REAPPEAR && frame < REAPPEAR + 190)
					{
						// Close enough
						const bool isWrong = (frame < REAPPEAR + 170);
						const float pop = std::max(1.0f - (float)(frame - REAPPEAR) / 14.0f, 0.0f);
						tint = Color(0.55f, 1.35f, 0.6f);
						changeCharacter(isWrong ? Vec2f(1.35f + pop, 0.72f + pop) : Vec2f(1.0f, 1.0f), isWrong ? &tint : nullptr);
					}
					break;
				}

				case Kind::BUBBLES:
				{
					const Vec2f ring = mobile + Vec2f(visitor.mFacingRight ? 34.0f : -34.0f, 0.0f);
					for (int k = 0; k < 14; ++k)
					{
						const float angle = (float)k / 14.0f * 6.2832f;
						drawBar(ring.x + std::cos(angle) * 8.0f - 1.0f, ring.y + std::sin(angle) * 9.0f - 1.0f, 2.0f, 2.0f, Color(1.0f, 0.4f, 0.75f, visitor.mAlpha), 0x9e14);
					}
					drawBar(ring.x, ring.y + 9.0f, 2.0f, 13.0f, Color(1.0f, 0.4f, 0.75f, visitor.mAlpha), 0x9e14);
					if (gHeld > 0)
						drawBubble(character, 1.25f + std::sin((float)gHeld * 0.25f) * 0.05f, 1.0f, 1.0f);
					break;
				}

				case Kind::REMOTE:
				{
					const float side = visitor.mFacingRight ? 1.0f : -1.0f;
					const bool isPressing = (gCommand >= 0 && gCommandTicks < 16);
					drawPicture(visitjobs::REMOTE, mobile.x + side * 26.0f, mobile.y + (isPressing ? 4.0f : 7.0f), 0x9e14, faded, side * 0.5f, Vec2f(1.15f, 1.15f));
					if (isPressing && (frame & 2))
						drawBar(mobile.x + side * 30.0f - 1.0f, mobile.y - 6.0f, 4.0f, 4.0f, Color(1.0f, 0.2f, 0.2f), 0x9e15);
					break;
				}

				case Kind::STAND_IN:
				{
					// It was only glued on
					const float since = (float)std::max(frame - 980, 0);
					if (since < 90.0f)
					{
						const Color color(1.0f, 1.0f, 1.0f, visitor.mAlpha * saturate((90.0f - since) / 20.0f));
						const float bounce = (frame > 900 && frame < 980) ? std::sin((float)frame * 0.8f) * 1.0f : 0.0f;
						drawPicture(visitjobs::MUSTACHE, mobile.x + since * 0.3f, mobile.y - 9.0f + bounce - since * 1.2f + since * since * 0.045f, 0x9e13, color, since * 0.09f + ((frame > 900 && frame < 980) ? 0.2f : 0.0f));
					}
					break;
				}

				default:
					break;
			}
			if (isTinted || scale != Vec2f(1.0f, 1.0f))
			{
				if (isTinted)
				{
					// Back to normal in the end
					const float share = saturate((float)(1500 - frame) / 60.0f) * ((gKind == Kind::SNOW) ? saturate((float)gTint / 20.0f) : 1.0f);
					tint = Color(1.0f + (tint.r - 1.0f) * share, 1.0f + (tint.g - 1.0f) * share, 1.0f + (tint.b - 1.0f) * share);
				}
				changeCharacter(scale, isTinted ? &tint : nullptr);
			}
		}

		void render(Drawer& drawer, int width, int height, int frame, const Visitor& visitor)
		{
			const Vec2i camera = getCamera();
			const Vec2f mobile = getMobile(visitor);
			if (gKind == Kind::COACH)
				renderCoach(drawer, width, height);
			else if (gKind == Kind::REMOTE)
				renderRemote(drawer, width, height, frame);
			else if (gKind == Kind::STAND_IN && gVariant == 1 && gCommand >= 0)
				renderQuiz(drawer, width, height);
			else if (gKind == Kind::SNOW)
			{
				const float amount = saturate((float)(frame - 250) / 80.0f) * saturate((float)(1430 - frame) / 80.0f);
				for (int k = 0; k < 130 && amount > 0.0f; ++k)
				{
					const int size = 1 + (k % 4);
					const int x = ((k * 97 - camera.x * (2 + size) / 4 + roundToInt(std::sin((float)frame * 0.02f + (float)k) * 14.0f) - frame * size / 3) % (width + 8) + width + 8) % (width + 8) - 4;
					const int y = ((k * 53 + frame * (1 + size) * 2 / 3 - camera.y * (2 + size) / 4) % (height + 8) + height + 8) % (height + 8) - 4;
					drawer.drawRect(Recti(x, y, size, size), Color(1.0f, 1.0f, 1.0f, amount * (0.4f + 0.2f * (float)size)));
				}
			}
			else if (gKind == Kind::DISCO && frame > 270 && frame < LAST_WORDS)
			{
				const Color& color = COLORS[(frame / BEAT) % 7];
				drawer.drawRect(Recti(0, 0, width, height), Color(color.r * 0.5f, color.g * 0.5f, color.b * 0.5f, 0.16f));
			}
			else if (gKind == Kind::TICKETS && frame > 250 && visitor.mAlpha > 0.5f)
			{
				// What his radar says, right below him
				const int speed = (std::abs(isOnGround() ? getGroundSpeed() : roundToInt(getLength(getCharacterSpeed()) * 256.0f)) * 10) / 256;
				const Recti box(roundToInt(mobile.x) - camera.x - 19, roundToInt(mobile.y) - camera.y + 30, 38, 11);
				drawer.drawRect(box, Color(0.05f, 0.05f, 0.08f, 0.9f));
				drawer.printText(global::mOxyfontTiny, box, std::to_string(speed) + " KM/H", 5, (speed > 50) ? Color(1.0f, 0.3f, 0.2f) : Color(0.4f, 1.0f, 0.5f));
			}
		}
	}
}

#endif
