/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Egg Radio (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSRadio.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSGear.h"

#include "oxygen/application/Application.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <ctime>


namespace n3ds
{
	namespace radio
	{
		namespace
		{
			const Station STATIONS[NUM_STATIONS] =
			{
				{ "Angel Island 1",		0x01, "Good morning, my dear future employees!" },
				{ "Angel Island 2",		0x02, "This one goes well with a small forest fire." },
				{ "Hydrocity 1",		0x03, "Traffic news: all water slides are blocked. By me." },
				{ "Hydrocity 2",		0x04, "Remember to breathe! Or don't. Hohoho!" },
				{ "Marble Garden 1",	0x05, "I drilled this one out of the ground myself." },
				{ "Marble Garden 2",	0x06, "The ground is shaking? You're welcome." },
				{ "Carnival Night 1",	0x07, "Up and down on the barrel, everybody!" },
				{ "Carnival Night 2",	0x08, "Lights out! Who turned the lights out?" },
				{ "Flying Battery 1",	0x09, "Live from my airship. Please don't break it." },
				{ "Flying Battery 2",	0x0a, "I said DON'T break it!" },
				{ "IceCap 1",			0x0b, "Everyone's favorite. I only came for the snow." },
				{ "IceCap 2",			0x0c, "The weather: cold. The host: very handsome." },
				{ "Launch Base 1",		0x0d, "Now hiring: badniks without fear of hedgehogs." },
				{ "Launch Base 2",		0x0e, "Ten, nine, eight... no, wait. Not yet." },
				{ "Mushroom Hill 1",	0x0f, "Do not eat the mushrooms. I tried it." },
				{ "Mushroom Hill 2",	0x10, "Autumn, sponsored by my weather machine." },
				{ "Sandopolis 1",		0x11, "There's sand in my microphone again." },
				{ "Sandopolis 2",		0x12, "Keep a light on. Trust me." },
				{ "Lava Reef 1",		0x13, "It's a hot one! 1,200 degrees in the shade." },
				{ "Lava Reef 2",		0x14, "A calm song, for looking at MY emerald." },
				{ "Sky Sanctuary",		0x15, "I'm not crying. It's the altitude." },
				{ "Death Egg 1",		0x16, "The song of my masterpiece. Turn it UP!" },
				{ "Death Egg 2",		0x17, "Gravity is just a suggestion." },
				{ "The Doomsday",		0x1a, "Whoever wants this one: I'm watching you." },
				{ "Azure Lake",			0x20, "A song from a race that I didn't win. Rigged!" },
				{ "Balloon Park",		0x21, "I am NOT one of the balloons. Next question." },
				{ "Desert Palace",		0x22, "Still sand in my microphone." },
				{ "Chrome Gadget",		0x23, "I built this place. It has too many belts." },
				{ "Endless Mine",		0x24, "The way out? What way out?" },
				{ "Special Stage",		0x1c, "Get blue spheres. Leave me the emerald." },
				{ "Data Select",		0x2f, "You've heard it. Longer than you'd admit." },
				{ "Big Arms",			0x20, "And now: ME!", madeact::BIG_ARMS_SONG },		// The long version if there is one
				{ "Frostpine 1",		0x20, "A forest without a single badnik in it. Outrageous!", 0 },
				{ "Frostpine 2",		0x20, "This cave has a wonderful echo. ROBOTNIK! ...Nik! ...Nik!", 1 },
				{ "Chimewood 1",		0x20, "A flower played this one. I've had it arrested.", 2 },
				{ "Chimewood 2",		0x20, "Wind me up and I'll dance. No, don't write that down.", 3 },
				{ "Pressworks",			0x20, "My favorite: factory noises! Oh, and some music.", 4 },
				{ "Hauntville",			0x20, "I am NOT scared. But what was that on 108.0 last night?", 5 },
				{ "Ironkeep",			0x20, "At last, a march that's worthy of me!", 6 },
				{ "Lucky Grove",		0x20, "The house always wins. I AM the house.", 7 },
				{ "Skyline",			0x20, "One day, every one of these lights will be mine.", 8 },
				{ "Deep Sea",			0x20, "Glub. Glub, glub! ...Who put my studio under water?!", 13 },
				{ "Sweet Mountain",		0x20, "Who put frosting on my antenna?! ...Mmh. Carry on.", 9 },
				{ "Nightlight",			0x20, "Who is THAT? This isn't one of my stations!", 10 }
			};

			const uint32 MUSIC_TABLE = 0x005f82;		// Which music each act has, see "PlayMusicAfterLevelResults"
			uint8 gApplied = 0;							// The radio's music that's the act's own right now
			int gOwnSong = -1;							// What plays instead of Azure Lake's song

			void setOwnSong(int number)
			{
				if (gOwnSong != number)
					AudioOut::instance().setOwnSong(number);
				gOwnSong = number;
			}
			bool gPlaying = false;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void chooseMusic()
			{
				// Between frames; the game's registers are put back afterwards
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction("chooseFittingMusic", false);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}
		}


		int getNumStations()
		{
			const time_t now = time(nullptr);
			const struct tm* local = localtime(&now);
			return (local != nullptr && (local->tm_hour >= 22 || local->tm_hour < 6)) ? NUM_STATIONS : (NUM_STATIONS - 1);
		}

		const Station& getStation(int index)
		{
			return STATIONS[clamp(index, 0, NUM_STATIONS - 1)];
		}

		void setStation(int index)
		{
			ringbank::setStation(index);
		}

		int getStation()
		{
			const int station = (ringbank::has(ringbank::Upgrade::RADIO) && features::isOn(features::Feature::SONIC_GEAR)) ? ringbank::get().getStation() : -1;
			return (station < getNumStations()) ? station : -1;
		}

		bool isPlaying()
		{
			return gPlaying;
		}

		void onPostFrame(bool allowed)
		{
			EmulatorInterface& emulatorInterface = emu();
			const uint8 zone = emulatorInterface.readMemory8(0xfffffe10);
			const int station = getStation();
			gPlaying = false;
			if (!allowed)
				gOwnSong = -1;			// The Act Machine takes care of that itself. It must not be taken away from it while it's loading an act
			else if (gOwnSong >= 0 && ((emulatorInterface.readMemory8(0xfffff600) & 0x7f) != 0x0c || zone > 0x0b))
				setOwnSong(-1);
			if ((station < 0 && gApplied == 0) || !allowed || emulatorInterface.readMemory8(0xfffff600) != 0x0c || zone > 0x0b)
				return;
			// Not before the act has really started, and not in a boss fight. Where there can be an intro, not before that's over
			const uint16 act = emulatorInterface.readMemory16(0xfffffe10);
			const bool withIntro = (act == 0x0000 || act == 0x0700);
			if (emulatorInterface.readMemory8(0xfffff711) == 0 || (withIntro && emulatorInterface.readMemory8(0xfffffe1e) == 0) || emulatorInterface.readMemory8(0xfffff7aa) != 0 || emulatorInterface.readMemory8(0xffffb005) >= 6)
				return;

			// Only instead of the act's own music (or another station): anything else is there for a reason. It becomes the act's own,
			// so it also comes back after invincibility, an extra life or drowning
			const uint8 own = emulatorInterface.readMemory8(MUSIC_TABLE + (uint32)emulatorInterface.readMemory8(0xffffee4e) * 2 + (emulatorInterface.readMemory8(0xffffee4f) & 1));
			const uint8 wanted = (station >= 0) ? STATIONS[station].mMusic : own;
			const uint8 current = emulatorInterface.readMemory8(0xffffff91);		// level.default_music
			const int wantedSong = (station >= 0) ? STATIONS[station].mOwnSong : -1;
			if ((current != wanted || gOwnSong != wantedSong) && current != 0 && (current == own || current == gApplied))
			{
				setOwnSong(wantedSong);
				emulatorInterface.writeMemory8(0xffffff91, wanted);
				chooseMusic();
				RMX_LOG_INFO("Egg Radio: music " << rmx::hexString(wanted, 2) << " (instead of " << rmx::hexString(current, 2) << ")");
				gApplied = (station >= 0) ? wanted : 0;
				if (station >= 0)
					gear::showNotice("Egg Radio", std::string("Now playing: ") + STATIONS[station].mName);		// So it doesn't look like a mistake
			}
			gPlaying = (station >= 0 && emulatorInterface.readMemory8(0xffffff91) == wanted);
			if (gPlaying)
				gApplied = wanted;		// Also after loading a save state with it
		}
	}
}

#endif
