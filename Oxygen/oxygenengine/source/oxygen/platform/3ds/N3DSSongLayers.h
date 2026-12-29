/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a song that gets fuller when things get tense. The sound driver always plays all of it, and this turns the
*	channels of the sound chips up and down, so nothing ever starts over. An idea by heccfluffin, for Eggspionage's meetings.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/simulation/sound/SoundChipWrite.h"
#include <vector>


namespace n3ds
{
	namespace songlayers
	{
		static const int NUM_LEVELS = 3;		// 0: arpeggios, plucks and the melody, 1: with bass and backing, 2: everything, with drums

		void setTension(int level);				// Can be called at any time, the sound is made by another thread
		int getTension();

		class Mixer
		{
		public:
			void reset();
			const std::vector<SoundChipWrite>& process(const std::vector<SoundChipWrite>& writes, int level);		// Once per frame of the driver

		private:
			enum Part { FM1 = 0, FM2, FM3, FM4, FM5, DRUMS, PSG1, PSG2, HATS, NUM_PARTS };

			void updateGains(int level);
			int getFMOffset(int channel, int slot) const;
			int getPSGVolume(int channel) const;
			static bool isCarrier(int algorithm, int slot);

		private:
			struct Slot
			{
				bool mKnown = false;
				uint8 mLevel = 0x7f;			// What the driver wants
				uint8 mSent = 0x7f;
			};
			struct Volume
			{
				bool mKnown = false;
				uint8 mLevel = 0x0f;
				uint8 mSent = 0x0f;
			};
			std::vector<SoundChipWrite> mWrites;
			Slot mSlots[6][4];
			uint8 mAlgorithm[6] = { 0 };
			Volume mVolumes[4];
			float mGain[NUM_PARTS] = { 0.0f };
			int mOffset[NUM_PARTS] = { 0 };		// In steps of 0.75 dB
			int mLevel = 0;
			uint32 mFrame = 0;
		};
	}
}
