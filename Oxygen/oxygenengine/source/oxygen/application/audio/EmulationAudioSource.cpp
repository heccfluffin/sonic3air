/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/platform/3ds/N3DSProfiler.h"
#include "oxygen/application/audio/EmulationAudioSource.h"
#if defined(PLATFORM_3DS)
	#include "meeting_smps.h"
	#include "quiz_smps.h"
	#include "cornered_smps.h"
	#include "wawario_smps.h"
	#include "wawaboss_smps.h"
	#include "wawafinal_smps.h"
	#include "wawadoom_smps.h"
	#include "wawaland_smps.h"
	#include "wawatax_smps.h"
	#include "knockout_smps.h"
	#include "weighin_smps.h"
	#include "bigarms_smps.h"
	#include "deepsea_smps.h"
	#include "oxygen/platform/3ds/N3DSSongTake.h"
	#include "wawaspecial_smps.h"
#include "wawaraps_bin.h"
	#include "frostpine_smps.h"
	#include "icecave_smps.h"
	#include "chimewood_smps.h"
	#include "musicbox_smps.h"
	#include "pressworks_smps.h"
	#include "hauntville_smps.h"
	#include "ironkeep_smps.h"
	#include "luckygrove_smps.h"
	#include "skyline_smps.h"
	#include "nightlight_smps.h"
	#include "courtyard_smps.h"
	#include "clocktower_smps.h"
	#include "wawamini_smps.h"
	#include "oxygen/simulation/EmulatorInterface.h"
#endif
#include "oxygen/application/Configuration.h"

#if defined(PLATFORM_VITA) // For the emergency unloads
	#include "oxygen/application/audio/AudioOutBase.h"
	#include "oxygen/application/audio/AudioPlayer.h"
	#include "oxygen/application/EngineMain.h"
#endif


EmulationAudioSource::EmulationAudioSource(CachingType cachingType) :
	AudioSourceBase(cachingType)
{
	// Without caching, audio buffer content can be deleted as soon as it was played
	mAudioBuffer.setPersistent(!isDynamic());

	mMutex = SDL_CreateMutex();
}

EmulationAudioSource::~EmulationAudioSource()
{
	if (isJobRegistered())
	{
		FTX::JobManager->removeJob(*this);
	}
	SDL_DestroyMutex(mMutex);
}

bool EmulationAudioSource::initWithSfxId(uint8 soundId)
{
	mSoundId = soundId;
	return true;
}

bool EmulationAudioSource::initWithCustomAddress(uint8 soundId, uint32 sourceAddress)
{
	mSoundId = soundId;
	mSourceAddress = sourceAddress;
	mSoundDriver.setSourceAddress(sourceAddress);
	return true;
}

bool EmulationAudioSource::initWithCustomContent(uint8 soundId, const std::wstring& filename, uint32 contentOffset)
{
	mSoundId = soundId;
	mFilename = filename;

	if (!mFilename.empty())
	{
	#if defined(PLATFORM_3DS)
		if (filename == L"n3ds:meeting")		// Built into the game (build/_3ds/music/meeting.smps)
		{
			mCompressedContent.assign(meeting_smps, meeting_smps + meeting_smps_size);
			mHasLayers = true;
		}
		else if (filename == L"n3ds:quiz" || filename == L"n3ds:weighin" || filename == L"n3ds:courtyard" || filename == L"n3ds:clocktower" || filename == L"n3ds:wawamini" || filename == L"n3ds:wawatax" || filename == L"n3ds:knockout" || filename == L"n3ds:cornered" || filename == L"n3ds:wawafinal" || filename == L"n3ds:bigarms" || filename == L"n3ds:wawadoom" || filename == L"n3ds:wawaland" || filename == L"n3ds:deepsea" || filename == L"n3ds:wawaspecial" || filename == L"n3ds:wawario" || filename == L"n3ds:wawaboss" || filename.compare(0, 8, L"n3ds:rap") == 0 || filename == L"n3ds:frostpine" || filename == L"n3ds:icecave" || filename == L"n3ds:chimewood" || filename == L"n3ds:musicbox" || filename == L"n3ds:pressworks" || filename == L"n3ds:hauntville" || filename == L"n3ds:ironkeep" || filename == L"n3ds:luckygrove" || filename == L"n3ds:skyline" || filename == L"n3ds:nightlight")		// The same, but they only have the addresses of their instruments, which are in the player's ROM
		{
			if (filename == L"n3ds:quiz")
				mCompressedContent.assign(quiz_smps, quiz_smps + quiz_smps_size);
			else if (filename == L"n3ds:wawario")
				mCompressedContent.assign(wawario_smps, wawario_smps + wawario_smps_size);
			else if (filename == L"n3ds:wawaboss")
				mCompressedContent.assign(wawaboss_smps, wawaboss_smps + wawaboss_smps_size);
			else if (filename == L"n3ds:bigarms")
				mCompressedContent.assign(bigarms_smps, bigarms_smps + bigarms_smps_size);
			else if (filename == L"n3ds:wawafinal")
				mCompressedContent.assign(wawafinal_smps, wawafinal_smps + wawafinal_smps_size);
			else if (filename == L"n3ds:wawadoom")
				mCompressedContent.assign(wawadoom_smps, wawadoom_smps + wawadoom_smps_size);
			else if (filename == L"n3ds:deepsea")
				mCompressedContent.assign(deepsea_smps, deepsea_smps + deepsea_smps_size);
			else if (filename == L"n3ds:wawaland")
				mCompressedContent.assign(wawaland_smps, wawaland_smps + wawaland_smps_size);
			else if (filename == L"n3ds:weighin")
				mCompressedContent.assign(weighin_smps, weighin_smps + weighin_smps_size);
			else if (filename == L"n3ds:knockout")
				mCompressedContent.assign(knockout_smps, knockout_smps + knockout_smps_size);
			else if (filename == L"n3ds:wawatax")
				mCompressedContent.assign(wawatax_smps, wawatax_smps + wawatax_smps_size);
			else if (filename == L"n3ds:wawaspecial")
				mCompressedContent.assign(wawaspecial_smps, wawaspecial_smps + wawaspecial_smps_size);
			else if (filename.compare(0, 8, L"n3ds:rap") == 0)
			{
				// Many songs in one file, which starts with where each of them does
				const size_t number = (size_t)std::stoi(filename.substr(8));
				const auto getStart = [](size_t index)  { return (size_t)wawaraps_bin[index * 4] | (size_t)wawaraps_bin[index * 4 + 1] << 8 | (size_t)wawaraps_bin[index * 4 + 2] << 16; };
				const size_t count = getStart(0) / 4;
				if (number < count)
					mCompressedContent.assign(wawaraps_bin + getStart(number), wawaraps_bin + ((number + 1 < count) ? getStart(number + 1) : wawaraps_bin_size));
			}
			else if (filename == L"n3ds:frostpine")
				mCompressedContent.assign(frostpine_smps, frostpine_smps + frostpine_smps_size);
			else if (filename == L"n3ds:icecave")
				mCompressedContent.assign(icecave_smps, icecave_smps + icecave_smps_size);
			else if (filename == L"n3ds:chimewood")
				mCompressedContent.assign(chimewood_smps, chimewood_smps + chimewood_smps_size);
			else if (filename == L"n3ds:musicbox")
				mCompressedContent.assign(musicbox_smps, musicbox_smps + musicbox_smps_size);
			else if (filename == L"n3ds:pressworks")
				mCompressedContent.assign(pressworks_smps, pressworks_smps + pressworks_smps_size);
			else if (filename == L"n3ds:hauntville")
				mCompressedContent.assign(hauntville_smps, hauntville_smps + hauntville_smps_size);
			else if (filename == L"n3ds:ironkeep")
				mCompressedContent.assign(ironkeep_smps, ironkeep_smps + ironkeep_smps_size);
			else if (filename == L"n3ds:luckygrove")
				mCompressedContent.assign(luckygrove_smps, luckygrove_smps + luckygrove_smps_size);
			else if (filename == L"n3ds:skyline")
				mCompressedContent.assign(skyline_smps, skyline_smps + skyline_smps_size);
			else if (filename == L"n3ds:courtyard")
				mCompressedContent.assign(courtyard_smps, courtyard_smps + courtyard_smps_size);
			else if (filename == L"n3ds:clocktower")
				mCompressedContent.assign(clocktower_smps, clocktower_smps + clocktower_smps_size);
			else if (filename == L"n3ds:wawamini")
				mCompressedContent.assign(wawamini_smps, wawamini_smps + wawamini_smps_size);
			else if (filename == L"n3ds:nightlight")
				mCompressedContent.assign(nightlight_smps, nightlight_smps + nightlight_smps_size);
			else
				mCompressedContent.assign(cornered_smps, cornered_smps + cornered_smps_size);
			const size_t VOICE_SIZE = 25;
			for (size_t k = 0; k + VOICE_SIZE <= mCompressedContent.size(); ++k)
			{
				uint8* voice = &mCompressedContent[k];
				if (memcmp(voice, "FROM", 4) != 0)
					continue;
				const uint32 address = (uint32)voice[4] << 16 | (uint32)voice[5] << 8 | voice[6];
				if (address + VOICE_SIZE <= 0x400000)
					memcpy(voice, EmulatorInterface::instance().getRom() + address, VOICE_SIZE);
				k += VOICE_SIZE - 1;
			}
			if (filename == L"n3ds:bigarms" || filename == L"n3ds:wawaspecial")
			{
				// These continue a song of the game: "JOIN", where that is in the ROM, where it belongs and its size, then the number of joins. Each of them: the place in there,
				// where it jumps to from there, and where what was there before goes, with the number of bytes
				static const char JOIN[] = { 'J', 'O', 'I', 'N' };
				const auto it = std::find_end(mCompressedContent.begin(), mCompressedContent.end(), JOIN, JOIN + 4);
				const size_t position = (size_t)(it - mCompressedContent.begin());
				if (position + 12 <= mCompressedContent.size())
				{
					const std::vector<uint8> join(it + 4, mCompressedContent.end());
					const uint32 address = (uint32)join[0] << 16 | (uint32)join[1] << 8 | join[2];
					const size_t target = (size_t)join[3] << 8 | join[4];
					const size_t size = (size_t)join[5] << 8 | join[6];
					if (position <= target && target + size <= 0x8000 && address + size <= 0x400000)
					{
						mCompressedContent.resize(position);
						mCompressedContent.resize(0x8000, 0);
						memcpy(&mCompressedContent[target], EmulatorInterface::instance().getRom() + address, size);
						// "TAKE": notes of that song that go on behind the new parts
						const size_t take = 8 + (size_t)join[7] * 7;
						if (take + 4 < join.size() && memcmp(&join[take], "TAKE", 4) == 0)
							n3ds::takeNotes(mCompressedContent, &join[take + 4], join.size() - take - 4, position);
						const auto getWord = [&join](size_t index)  { return (size_t)join[index] << 8 | join[index + 1]; };
						for (size_t k = 8; k + 7 <= join.size() && k < 8 + (size_t)join[7] * 7; k += 7)
						{
							const size_t jump = getWord(k);
							const size_t keepAt = getWord(k + 4);
							const size_t count = join[k + 6];
							if (jump + std::max<size_t>(count, 3) > mCompressedContent.size() || keepAt + count > position)
								continue;
							memmove(&mCompressedContent[keepAt], &mCompressedContent[jump], count);
							mCompressedContent[jump] = 0xf6;
							mCompressedContent[jump + 1] = join[k + 2];
							mCompressedContent[jump + 2] = join[k + 3];
						}
					}
				}
			}
		}
		else
	#endif
		if (!FTX::FileSystem->readFile(filename, mCompressedContent))
		{
			RMX_ERROR("Failed to load audio file '" << *WString(filename).toString() << "': File not found", );
			return false;
		}
		mSoundDriver.setFixedContent(&mCompressedContent[0], (uint32)mCompressedContent.size(), contentOffset);
	}
	return true;
}

void EmulationAudioSource::resetContent()
{
	if (isJobRegistered())
	{
		FTX::JobManager->removeJob(*this);
	}

	mState = State::INACTIVE;	// This will also lead to audio buffer getting cleared
}

void EmulationAudioSource::injectPlaySound(uint8 soundId)
{
	// Note: This should only be called for dynamic sounds
	SDL_LockMutex(mMutex);
	mSoundDriver.playSound(soundId);
	mState = State::STREAMING;
	SDL_UnlockMutex(mMutex);
}

void EmulationAudioSource::injectTempoSpeedup(uint8 tempoSpeedup)
{
	SDL_LockMutex(mMutex);
	mSoundDriver.setTempoSpeedup(tempoSpeedup);
	SDL_UnlockMutex(mMutex);
}

bool EmulationAudioSource::checkForUnload(float timestamp)
{
	bool mayUnload = false;

#if defined(PLATFORM_VITA)
	// PSVITA has limited RAM, so...
	if (((float)EngineMain::instance().getAudioOut().getAudioPlayer().getMemoryUsage() / 1048576.0f) >= 80.0f) // 80 MB
	{
		// Let's make an emergency forced unload since the buffer is getting too big
		mayUnload = (timestamp - mLastUsedTimestamp > 10.0f); // Everything not used in the past 10 seconds
	}
	if (EngineMain::instance().getAudioOut().getAudioPlayer().getNumPlayingSounds() == 0) // No sound playing
	{
		// Since it's silenced, lets take the chance to unload stuff
		mayUnload = (timestamp - mLastUsedTimestamp > 30.0f); // Everything not used in the past 30 seconds
	}
#endif

	if (isDynamic())
	{
		// Ignore tracks not loaded
		if (mAudioBuffer.getLengthInSec() > 0.2f)
		{
			// Unload after a few seconds already
			mayUnload = (timestamp - mLastUsedTimestamp > 10.0f);
		}
	}
	else
	{
		// Ignore short sounds, and tracks not loaded
		if (mAudioBuffer.getLengthInSec() > 5.0f)
		{
			// Unload after 3 minutes
		#if !defined(PLATFORM_VITA)
			mayUnload = (timestamp - mLastUsedTimestamp > 180.0f);
		#else
			// PSVITA has limited RAM, so...
			mayUnload = (timestamp - mLastUsedTimestamp > 60.0f); // 60 seconds and unload
		#endif
		}
	}

#if defined(PLATFORM_3DS)
	if (mUnloadSoon)
	{
		mUnloadSoon = false;
		mayUnload = (timestamp - mLastUsedTimestamp > 1.0f);
	}
#endif

	if (mayUnload)
	{
		if (isJobRegistered())
		{
			FTX::JobManager->removeJob(*this);
		}

		SDL_LockMutex(mMutex);
		mAudioBuffer.lock();
		mAudioBuffer.clear();
		mAudioBuffer.unlock();
		mState = State::INACTIVE;
		mReadTime = 0.0f;
		mSoundDriver.reset();

		SDL_UnlockMutex(mMutex);
		return true;
	}
	return false;
}

AudioSourceBase::State EmulationAudioSource::startupInternal()
{
	if (isJobRegistered())
	{
		FTX::JobManager->removeJob(*this);
	}

	SDL_LockMutex(mMutex);
	mAudioBuffer.lock();
	mAudioBuffer.clear(Configuration::instance().mAudio.mSampleRate, 2);
	mAudioBuffer.unlock();

	mSoundEmulation.init(Configuration::instance().mAudio.mSampleRate, 60.0);
	mSoundDriver.reset();
	mSoundDriver.playSound(mSoundId);
#if defined(PLATFORM_3DS)
	mLayers.reset();
#endif
	SDL_UnlockMutex(mMutex);

	return State::STREAMING;
}

void EmulationAudioSource::progressInternal(float precacheTime)
{
	mPrecacheTime = precacheTime;

	// Update job priority
	setJobPriority(mPrecacheTime - mAudioBuffer.getLengthInSec());

	if (Configuration::instance().mAudio.mUseAudioThreading)
	{
		// Add to job manager if not done yet
		if (!isJobRegistered())
		{
			FTX::JobManager->insertJob(*this);
		}
	}
	else
	{
		while (getJobPriority() > 0.001f)
		{
			if (callJobFuncOnCallingThread())
				break;
		}
	}
}

bool EmulationAudioSource::jobFunc()
{
	N3DS_PROFILE_WORKER_SCOPE();
	// This method is executed by a worker thread
	SDL_LockMutex(mMutex);

	// Update in increments of around 2 ms per "jobFunc" call, but at least 25 ms for the first update
	//  -> The worker threads should update all audio sources in parallel (using relatively small increments), instead of updating one completely, then the next, etc.
	//  -> On the other hand, the very first update should at least cover one complete sample buffer size (usually 1024 samples, which is around 23 ms, at 44.1 kHz)
	const float targetTime = clamp(mPrecacheTime, 0.025f, mAudioBuffer.getLengthInSec() + 0.002f);
	while (mAudioBuffer.getLengthInSec() < targetTime && shouldJobBeRunning())
	{
		const SoundDriver::UpdateResult updateResult = mSoundDriver.update();
	#if defined(PLATFORM_3DS)
		const std::vector<SoundChipWrite>& writes = mHasLayers ? mLayers.process(mSoundDriver.getSoundChipWrites(), n3ds::songlayers::getTension()) : mSoundDriver.getSoundChipWrites();
	#else
		const std::vector<SoundChipWrite>& writes = mSoundDriver.getSoundChipWrites();
	#endif
		bool isPlaying = (updateResult == SoundDriver::UpdateResult::CONTINUE);

		static int16 soundBuffer[0x10000];
		const uint32 length = mSoundEmulation.update(soundBuffer, writes);	// Returns length in samples

		if (updateResult == SoundDriver::UpdateResult::FINISHED)
		{
			// Check if sound chips still produce output
			for (uint32 i = 0; i < length * 2; ++i)
			{
				if (soundBuffer[i] < -2 || soundBuffer[i] > 0)	// Sometimes we get -2 indefinitely (e.g. sound ID "CC" does this)
				{
					isPlaying = true;
					break;
				}
			}
		}

		if (isPlaying)
		{
			static int16 pcm[2][0x10000];
			int16* pcmPtr[2] = { pcm[0], pcm[1] };

			for (uint32 i = 0; i < length; ++i)
			{
				pcm[0][i] = soundBuffer[i*2];
				pcm[1][i] = soundBuffer[i*2+1];
			}
			mAudioBuffer.lock();
			mAudioBuffer.addData(pcmPtr, length);
			mAudioBuffer.unlock();
		}
		else
		{
			mAudioBuffer.setCompleted();
			mState = State::COMPLETED;
			SDL_UnlockMutex(mMutex);

			// Job completed
			return true;
		}
	}

	// Update job priority
	setJobPriority(mPrecacheTime - mAudioBuffer.getLengthInSec());
	SDL_UnlockMutex(mMutex);

	// Keep going with this job, i.e. this method will get called again
	return false;
}
