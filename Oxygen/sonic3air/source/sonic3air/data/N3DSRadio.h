/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Egg Radio of the Sonic Gear: any of the game's music, in any act
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace radio
	{
		struct Station
		{
			const char* mName;
			uint8 mMusic;			// The game's own number for it
			const char* mLine;		// What Robotnik, its only host, says about it
			int8 mOwnSong = -1;		// One of those made for this port
		};
		static const int NUM_STATIONS = 42;
		int getNumStations();			// One of them can only be received at night
		const Station& getStation(int index);

		void setStation(int index);		// -1 turns it off: the act gets its own music back
		int getStation();
		bool isPlaying();				// Right now, in an act

		// After each frame of the game; "allowed" while nothing else has plans for the music
		void onPostFrame(bool allowed);
	}
}

#endif
