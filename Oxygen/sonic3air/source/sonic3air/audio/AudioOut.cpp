/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "oxygen/platform/3ds/N3DSHitchLog.h"
#include "sonic3air/audio/AudioOut.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "sonic3air/audio/CustomAudioMixer.h"
#include "sonic3air/data/SharedDatabase.h"
#include "sonic3air/ConfigurationImpl.h"

#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/application/audio/AudioPlayer.h"
#include "oxygen/application/audio/EmulationAudioSource.h"
#include "oxygen/application/Application.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/helper/JsonHelper.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace
{
	static const constexpr float FASTMUSIC_SPEED_FACTOR = 1.25f;
}


AudioOut::AudioOut()
{
}

AudioOut::~AudioOut()
{
}

void AudioOut::startup()
{
	// Call base implementation
	AudioOutBase::startup();

	// Switch soundtrack selection if remastered soundtrack is not available
	if (!mLoadedRemasteredSoundtrack)
	{
		ConfigurationImpl::instance().mActiveSoundtrack = 0;
	}

	// Replace the ingame master audio mixer
	mIngameAudioMixer = &FTX::Audio->createAudioMixer<CustomAudioMixer>((int)AudioMixerId::INGAME_MASTER, (int)AudioMixerId::ROOT);
}

void AudioOut::shutdown()
{
	reset();

	// Call base implementation
	AudioOutBase::shutdown();
}

void AudioOut::reset()
{
#if defined(PLATFORM_3DS)
	if (mKeepMusicOnReset)
	{
		mKeepMusicOnReset = false;
		mAudioPlayer.beginKeepingSounds(CONTEXT_INGAME + CONTEXT_MUSIC);
		resetGame();
		return;
	}
	n3ds::musiclock::onStop(0);
#endif
	mAudioPlayer.stopAllSounds();
	resetGame();
}

#if defined(PLATFORM_3DS)
void AudioOut::finishKeepingMusicSoon()
{
	mKeepMusicOnReset = false;
	mKeepMusicTimeout = 0.5f;
}

void AudioOut::realtimeUpdate(float secondsPassed)
{
	AudioOutBase::realtimeUpdate(secondsPassed);
	if (mKeepMusicTimeout > 0.0f)
	{
		mKeepMusicTimeout -= secondsPassed;
		if (mKeepMusicTimeout <= 0.0f)
		{
			const int continued = mAudioPlayer.endKeepingSounds();
			RMX_LOG_INFO("Save state: " << ((continued > 0) ? "the music continued" : "the music started over"));
		}
	}
}

void AudioOut::beginInterlude(uint64 sfxId, bool pauseGame)
{
	if (mInterlude)
		return;
	mInterlude = true;
	AudioReference audioRef;
	mInterludeInMenu = mAudioPlayer.getAudioRefByContext(CONTEXT_MENU + CONTEXT_MUSIC, audioRef);
	mInterludeBefore = mMenuMusicId;
	mInterludePausedGame = pauseGame;
	if (pauseGame)
	{
		pauseSoundContext(CONTEXT_INGAME + CONTEXT_MUSIC);
		pauseSoundContext(CONTEXT_INGAME + CONTEXT_SOUND);
	}
	setMenuMusic(sfxId);
}

void AudioOut::endInterlude()
{
	if (!mInterlude)
		return;
	mInterlude = false;
	stopSoundContext(CONTEXT_MENU + CONTEXT_MUSIC);
	if (mInterludeInMenu)
		setMenuMusic(mInterludeBefore);
	else
		mMenuMusicId = mInterludeBefore;
	if (mInterludePausedGame)
	{
		resumeSoundContext(CONTEXT_INGAME + CONTEXT_MUSIC);
		resumeSoundContext(CONTEXT_INGAME + CONTEXT_SOUND);
	}
}
#endif

void AudioOut::resetGame()
{
	mAudioPlayer.resetChannelOverrides();
	mAudioPlayer.resetAudioModifiers();
}

void AudioOut::playAudioDirect(uint64 sfxId, SoundRegType type, int contextBase, AudioReference* outAudioReference)
{
	SfxHandling handling;
	handling.mSoundReg = mAudioCollection.getSourceRegistration(sfxId);
	handling.mType = type;
	handling.mClearMusic = false;
	if (nullptr != handling.mSoundReg)
	{
		playAudioInternal(handling, sfxId, contextBase, outAudioReference);
	}
}

void AudioOut::setMenuMusic(uint64 sfxId)
{
	if (!isPlayingSfxId(sfxId))
	{
		N3DS_HITCH_STEP("menu music");
		playAudioDirect(sfxId, SoundRegType::MUSIC, CONTEXT_MENU + CONTEXT_MUSIC);
		mMenuMusicId = sfxId;
	}
}

void AudioOut::setModBrowserMusic()
{
#if defined(PLATFORM_3DS)
	// Players can put their own song there
	static const wchar_t* const SONG_FILE = L"sdmc:/3ds/sonic3air/music/menu.ogg";
	static const std::string SONG_KEY = "n3ds_extra_menu_music";
	static bool hasSong = false;
	if (!hasSong)
	{
		hasSong = FTX::FileSystem->exists(SONG_FILE);		// It can also come over Wi-Fi at any time
		if (hasSong)
		{
			RMX_LOG_INFO("Menu music: using the song in music/menu.ogg");
			mAudioCollection.addMusicFile(SONG_KEY, SONG_FILE, 0.7f, AudioCollection::Package::ORIGINAL);
			determineActiveSourceRegistrations();
		}
	}
	if (hasSong)
	{
		setMenuMusic(rmx::getMurmur2_64(SONG_KEY));
		return;
	}

	// The port's own one, by celi. Its loop starts after a short intro
	static const std::string OWN_SONG_KEY = "n3ds_modbrowser_music";
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addMusicFile(OWN_SONG_KEY, L"n3ds:modbrowser", 0.7f, AudioCollection::Package::ORIGINAL, 189000);
		determineActiveSourceRegistrations();
	}
	setMenuMusic(rmx::getMurmur2_64(OWN_SONG_KEY));
#else
	setMenuMusic(0x2d);		// The one of Competition mode's menu
#endif
}

uint64 AudioOut::prepareMechaMusic()
{
	static const std::string SONG_KEY = "n3ds_mechasonic_music";
#if defined(PLATFORM_3DS)
	// By celi, like the one of the mod browser. Eight seconds of intro, and then the loop
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addMusicFile(SONG_KEY, L"n3ds:mechasonic", 0.7f, AudioCollection::Package::ORIGINAL, 353241);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareMeetingMusic()
{
	static const std::string SONG_KEY = "n3ds_meeting_music";
#if defined(PLATFORM_3DS)
	// Eggspionage's meetings: the port's own song, for the game's sound driver. See build/_3ds/music/meeting.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:meeting", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareQuizMusic()
{
	static const std::string SONG_KEY = "n3ds_quiz_music";
#if defined(PLATFORM_3DS)
	// "Final Answer", also for the game's sound driver. See build/_3ds/music/quiz.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:quiz", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareCorneredMusic()
{
	static const std::string SONG_KEY = "n3ds_cornered_music";
#if defined(PLATFORM_3DS)
	// "Cornered!", when everybody accuses the same one, also for the game's sound driver. See build/_3ds/music/cornered.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:cornered", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioMusic()
{
	static const std::string SONG_KEY = "n3ds_wawario_music";
#if defined(PLATFORM_3DS)
	// When Wawario comes for a visit, also for the game's sound driver. See build/_3ds/music/wawario.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawario", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioBossMusic()
{
	static const std::string SONG_KEY = "n3ds_wawaboss_music";
#if defined(PLATFORM_3DS)
	// And when he's the boss. See build/_3ds/music/wawaboss.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawaboss", 0x19, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioMiniBossMusic()
{
	static const std::string SONG_KEY = "n3ds_wawamini_music";
#if defined(PLATFORM_3DS)
	// And when he's the one at the end of a first act. See build/_3ds/music/wawamini.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawamini", 0x18, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareBigArmsMusic()
{
	static const std::string SONG_KEY = "n3ds_bigarms_music";
#if defined(PLATFORM_3DS)
	// The final boss theme from the ROM, which goes on with more parts where it would start over. See build/_3ds/music/bigarms.py
	const AudioCollection::SourceRegistration* source = mAudioCollection.getSourceRegistration(0x30);
	if (source != nullptr && source->mPackage != AudioCollection::Package::ORIGINAL)
		return 0;
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:bigarms", 0x30, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

void AudioOut::setLongBigArms(bool enable)
{
#if defined(PLATFORM_3DS)
	const uint64 key = enable ? prepareBigArmsMusic() : 0;
	mAudioPlayer.setLongerVersion((key != 0) ? 0x30 : 0, key);
#endif
}

uint64 AudioOut::prepareWawarioFinalMusic()
{
	static const std::string SONG_KEY = "n3ds_wawafinal_music";
#if defined(PLATFORM_3DS)
	// And when he's the very last boss. See build/_3ds/music/wawafinal.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawafinal", 0x30, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioLandMusic()
{
	static const std::string SONG_KEY = "n3ds_wawaland_music";
#if defined(PLATFORM_3DS)
	// Where he takes those he catches. See build/_3ds/music/wawaland.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawaland", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioTaxMusic()
{
	static const std::string SONG_KEY = "n3ds_wawatax_music";
#if defined(PLATFORM_3DS)
	// Somebody has to do his taxes. See build/_3ds/music/wawatax.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawatax", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareKnockoutMusic()
{
	static const std::string SONG_KEY = "n3ds_knockout_music";
#if defined(PLATFORM_3DS)
	// Seconds out! See build/_3ds/music/knockout.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:knockout", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWeighInMusic()
{
	static const std::string SONG_KEY = "n3ds_weighin_music";
#if defined(PLATFORM_3DS)
	// Before the bell, see build/_3ds/music/weighin.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:weighin", 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioSpecialMusic()
{
	static const std::string SONG_KEY = "n3ds_wawaspecial_music";
#if defined(PLATFORM_3DS)
	// The special stage's own theme, with his band. See build/_3ds/music/wawaspecial.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawaspecial", 0x1c, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawarioDoomsdayMusic()
{
	static const std::string SONG_KEY = "n3ds_wawadoom_music";
#if defined(PLATFORM_3DS)
	// And up in space. See build/_3ds/music/wawadoom.py
	static bool isAdded = false;
	if (!isAdded)
	{
		isAdded = true;
		mAudioCollection.addEmulatedMusicFile(SONG_KEY, L"n3ds:wawadoom", 0x31, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(SONG_KEY);
}

uint64 AudioOut::prepareWawaRap(int track)
{
	// His diss tracks, see build/_3ds/music/wawaraps.py
	const std::string name = *String(0, "n3ds_wawa_rap_%d", track);
#if defined(PLATFORM_3DS)
	static uint32 added = 0;
	if (((added >> track) & 1) == 0)
	{
		added |= 1u << track;
		mAudioCollection.addEmulatedMusicFile(name, L"n3ds:rap" + std::to_wstring(track), 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
#endif
	return rmx::getMurmur2_64(name);
}

void AudioOut::setOwnSong(int number)
{
#if defined(PLATFORM_3DS)
	// The first four belong to the zones Frostpine and Chimewood, two acts each, two to the castle, and the last one to the acts under water; the others can come up in any act. See build/_3ds/music
	static const int NUM_SONGS = 14;
	static const wchar_t* const FILES[NUM_SONGS] = { L"n3ds:frostpine", L"n3ds:icecave", L"n3ds:chimewood", L"n3ds:musicbox", L"n3ds:pressworks", L"n3ds:hauntville", L"n3ds:ironkeep", L"n3ds:luckygrove", L"n3ds:skyline", L"n3ds:sweetmountain", L"n3ds:nightlight", L"n3ds:courtyard", L"n3ds:clocktower", L"n3ds:deepsea" };
	static_assert(n3ds::madeact::NUM_OWN_SONGS == NUM_SONGS, "A song is missing here");
	static uint64 keys[NUM_SONGS] = {};
	if (number == n3ds::madeact::BIG_ARMS_SONG)
	{
		const uint64 key = prepareBigArmsMusic();
		setReplacement(n3ds::madeact::SNOW_MUSIC, (key != 0) ? key : 0x30);
		return;
	}
	if (number < 0 || number >= NUM_SONGS)
	{
		setReplacement(0, 0);
		return;
	}
	if (keys[number] == 0)
	{
		const std::string name = *String(0, "n3ds_own_song_%d", number);
		keys[number] = rmx::getMurmur2_64(name);
		if (number == 9)		// This one is a recording: "Sweet Mountain" from Sonic Colors, arranged by celi. The loop starts after not quite eight seconds
			mAudioCollection.addMusicFile(name, FILES[number], 0.7f, AudioCollection::Package::ORIGINAL, 343636);
		else
			mAudioCollection.addEmulatedMusicFile(name, FILES[number], 0x2d, 1.0f, AudioCollection::Package::ORIGINAL);
		determineActiveSourceRegistrations();
	}
	setReplacement(n3ds::madeact::SNOW_MUSIC, keys[number]);
#endif
}

void AudioOut::setReplacement(uint64 sfxId, uint64 replacement)
{
#if defined(PLATFORM_3DS)
	mAudioPlayer.setReplacement(sfxId, replacement);
#endif
}

void AudioOut::restartMenuMusic()
{
	stopSoundContext(CONTEXT_MENU + CONTEXT_MUSIC);
	playAudioDirect(mMenuMusicId, SoundRegType::MUSIC, CONTEXT_MENU + CONTEXT_MUSIC);
}

#if defined(PLATFORM_3DS)
void AudioOut::keepMenuMusic()
{
	// In case it has stopped, for whatever reason
	if (mMenuMusicId != 0 && !mAudioPlayer.isPlayingSfxIdQuietly(mMenuMusicId))
	{
		RMX_LOG_INFO("Menu music: it had stopped, so it starts again");
		restartMenuMusic();
	}
}
#endif

void AudioOut::moveMenuMusicToIngame()
{
	AudioReference audioRef;
	if (mAudioPlayer.getAudioRefByContext(CONTEXT_MENU + CONTEXT_MUSIC, audioRef))
	{
		mAudioPlayer.changeSoundContext(audioRef, CONTEXT_INGAME + CONTEXT_MUSIC);
	}
}

void AudioOut::moveIngameMusicToMenu()
{
	AudioReference audioRef;
	if (mAudioPlayer.getAudioRefByContext(CONTEXT_INGAME + CONTEXT_MUSIC, audioRef))
	{
		mAudioPlayer.changeSoundContext(audioRef, CONTEXT_MENU + CONTEXT_MUSIC);
	}
}

void AudioOut::pauseSoundContext(int contextId)
{
	mAudioPlayer.pauseAllSoundsByContext(contextId);
}

void AudioOut::resumeSoundContext(int contextId)
{
	mAudioPlayer.resumeAllSoundsByContext(contextId);
}

void AudioOut::stopSoundContext(int contextId)
{
	mAudioPlayer.stopAllSoundsByContext(contextId);
}

void AudioOut::onSoundtrackPreferencesChanged()
{
	determineActiveSourceRegistrations();
}

void AudioOut::enableUnderwaterEffect(float value)
{
	if (nullptr != mIngameAudioMixer)
	{
		if (value > 0.0f)
		{
			const int effect = roundToInt(value * 32.0f);
			const float volume = interpolate(1.0f, 2.0f, value);
			mIngameAudioMixer->setUnderwaterEffect(effect, volume);
		}
		else
		{
			mIngameAudioMixer->setUnderwaterEffect(0, 1.0f);
		}
	}
}

void AudioOut::determineActiveSourceRegistrations()
{
	const bool preferOriginal = (ConfigurationImpl::instance().mActiveSoundtrack != 1);
	mAudioCollection.determineActiveSourceRegistrations(preferOriginal);
}

void AudioOut::playAudioInternal(const SfxHandling& handling, uint64 sfxId, int contextBase, AudioReference* outAudioReference)
{
	int contextId = contextBase & 0xf0;
	if (handling.mType == SoundRegType::MUSIC || handling.mType == SoundRegType::JINGLE)
	{
		contextId |= CONTEXT_MUSIC;
	}
	else
	{
		contextId |= CONTEXT_SOUND;
	}
	mAudioPlayer.playAudio(sfxId, contextId);
}
