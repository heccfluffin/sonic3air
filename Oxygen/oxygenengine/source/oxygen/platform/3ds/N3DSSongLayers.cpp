/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a song that gets fuller when things get tense
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#include "oxygen/platform/3ds/N3DSSongLayers.h"

#include <algorithm>
#include <atomic>
#include <cmath>


namespace n3ds
{
	namespace songlayers
	{
		namespace
		{
			std::atomic<int> gTension { 0 };

			const uint32 HALF_BAR = 64;				// Frames. New layers come in there, and not just anywhere
			const int SILENT = 127;
			// How loud each channel is, see build/_3ds/music/meeting.py for what they play
			//							 Bass   Melody Plucks Middle Stabs  Drums  Bells  Echo   Hats
			const float GAINS[NUM_LEVELS][9] =
			{
				{ 0.0f,  1.0f, 1.0f, 0.42f, 0.0f,  0.0f, 1.0f, 1.0f, 0.25f },
				{ 0.75f, 1.0f, 1.0f, 0.80f, 0.65f, 0.0f, 1.0f, 1.0f, 0.65f },
				{ 1.0f,  1.0f, 1.0f, 1.0f,  1.0f,  1.0f, 1.0f, 1.0f, 1.0f }
			};
			const float FADE_IN = 1.0f / 12.0f;		// Per frame
			const float FADE_OUT = 1.0f / 150.0f;
		}

		void setTension(int level)	{ gTension = std::max(0, std::min(level, NUM_LEVELS - 1)); }
		int getTension()			{ return gTension; }

		void Mixer::reset()
		{
			for (auto& channel : mSlots)
				for (Slot& slot : channel)
					slot = Slot();
			for (Volume& volume : mVolumes)
				volume = Volume();
			std::fill(std::begin(mAlgorithm), std::end(mAlgorithm), (uint8)0);
			mLevel = 0;
			mFrame = 0;
			std::copy(std::begin(GAINS[0]), std::end(GAINS[0]), mGain);
			updateGains(0);
		}

		bool Mixer::isCarrier(int algorithm, int slot)
		{
			// The slots are in the order of the registers: operator 1, 3, 2, 4. Only carriers can be heard, the others change their sound
			static const uint8 CARRIERS[8] = { 0x8, 0x8, 0x8, 0x8, 0xc, 0xe, 0xe, 0xf };
			return ((CARRIERS[algorithm & 7] >> slot) & 1) != 0;
		}

		void Mixer::updateGains(int level)
		{
			if (level < mLevel || (level > mLevel && mFrame % HALF_BAR == 0))
				mLevel = level;
			for (int part = 0; part < NUM_PARTS; ++part)
			{
				const float target = GAINS[mLevel][part];
				if (mGain[part] < target)
					mGain[part] = std::min(target, mGain[part] + FADE_IN);
				else
					mGain[part] = std::max(target, mGain[part] - FADE_OUT);
				mOffset[part] = (mGain[part] < 0.01f) ? SILENT : (int)std::lround(-20.0f * std::log10(mGain[part]) / 0.75f);
			}
		}

		int Mixer::getFMOffset(int channel, int slot) const
		{
			return (channel < 5 && isCarrier(mAlgorithm[channel], slot)) ? mOffset[FM1 + channel] : 0;
		}

		int Mixer::getPSGVolume(int channel) const
		{
			const int offset = mOffset[std::min(PSG1 + channel, (int)HATS)];		// The noise belongs to the third one. Steps of 2 dB
			return (offset >= SILENT) ? 0x0f : std::min((int)mVolumes[channel].mLevel + (offset * 3 + 4) / 8, 0x0f);
		}

		const std::vector<SoundChipWrite>& Mixer::process(const std::vector<SoundChipWrite>& writes, int level)
		{
			updateGains(level);
			++mFrame;
			mWrites = writes;
			uint32 cycles = 0;
			for (SoundChipWrite& write : mWrites)
			{
				if (write.mTarget == SoundChipWrite::Target::NONE)
					continue;
				cycles = std::max(cycles, write.mCycles);
				if (write.mTarget == SoundChipWrite::Target::SN76489)
				{
					if ((write.mData & 0x90) == 0x90)
					{
						const int channel = (write.mData >> 5) & 3;
						Volume& volume = mVolumes[channel];
						volume.mKnown = true;
						volume.mLevel = write.mData & 0x0f;
						volume.mSent = (uint8)getPSGVolume(channel);
						write.mData = (write.mData & 0xf0) | volume.mSent;
					}
					continue;
				}

				const bool isSecond = (write.mTarget == SoundChipWrite::Target::YAMAHA_FMII);
				const int channel = (write.mAddress & 3) + (isSecond ? 3 : 0);
				if (!isSecond && write.mAddress == 0x2a)
				{
					write.mData = (uint8)(0x80 + (int)std::lround((float)((int)write.mData - 0x80) * mGain[DRUMS]));
				}
				else if ((write.mAddress & 3) != 3 && write.mAddress >= 0x40 && write.mAddress < 0x50)
				{
					const int index = (write.mAddress >> 2) & 3;
					Slot& slot = mSlots[channel][index];
					slot.mKnown = true;
					slot.mLevel = write.mData & 0x7f;
					slot.mSent = (uint8)std::min((int)slot.mLevel + getFMOffset(channel, index), 0x7f);
					write.mData = slot.mSent;
				}
				else if (write.mAddress >= 0xb0 && write.mAddress < 0xb3)
				{
					mAlgorithm[channel] = write.mData & 7;
				}
			}

			// And everything that has become louder or quieter by itself
			SoundChipWrite write;
			write.mCycles = cycles;
			for (int channel = 0; channel < 6; ++channel)
			{
				for (int index = 0; index < 4; ++index)
				{
					Slot& slot = mSlots[channel][index];
					const uint8 value = (uint8)std::min((int)slot.mLevel + getFMOffset(channel, index), 0x7f);
					if (!slot.mKnown || value == slot.mSent)
						continue;
					slot.mSent = value;
					write.mTarget = (channel < 3) ? SoundChipWrite::Target::YAMAHA_FMI : SoundChipWrite::Target::YAMAHA_FMII;
					write.mAddress = (uint8)(0x40 + index * 4 + channel % 3);
					write.mData = value;
					mWrites.push_back(write);
				}
			}
			for (int channel = 0; channel < 4; ++channel)
			{
				Volume& volume = mVolumes[channel];
				const uint8 value = (uint8)getPSGVolume(channel);
				if (!volume.mKnown || value == volume.mSent)
					continue;
				volume.mSent = value;
				write.mTarget = SoundChipWrite::Target::SN76489;
				write.mAddress = 0;
				write.mData = (uint8)(0x90 | (channel << 5) | value);
				mWrites.push_back(write);
			}
			return mWrites;
		}
	}
}
