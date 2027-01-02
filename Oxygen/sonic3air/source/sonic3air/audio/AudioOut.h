/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <rmxmedia.h>
#include "oxygen/application/audio/AudioCollection.h"
#include "oxygen/application/audio/AudioOutBase.h"


class CustomAudioMixer;

class AudioOut final : public AudioOutBase, public SingleInstance<AudioOut>
{
public:
	enum class SoundRegType
	{
		MUSIC   = 0,
		JINGLE  = 1,
		SOUND   = 2
	};

public:
	AudioOut();
	~AudioOut();

	void startup() override;
	void shutdown() override;
	void reset() override;
	void resetGame() override;

	void playAudioDirect(uint64 sfxId, SoundRegType type, int contextBase = CONTEXT_INGAME, AudioReference* outAudioReference = nullptr);

	void setMenuMusic(uint64 sfxId);
	void setModBrowserMusic();		// For browsing mods on GameBanana: the player's own song if there's one, else the same music
	void restartMenuMusic();
#if defined(PLATFORM_3DS)
	void keepMenuMusic();
#endif
	uint64 prepareMechaMusic();		// 3DS: the port's own song for the fight against Mecha Sonic, returns its key
	uint64 prepareMeetingMusic();		// For Eggspionage
	uint64 prepareCorneredMusic();		// The same, when everybody accuses the same one
	uint64 prepareWawarioMusic();		// Oh no
	uint64 prepareWawarioBossMusic();		// He's the boss now
	uint64 prepareBigArmsMusic();		// 0 if the player has another song in that place, from a mod or the remastered ones
	void setLongBigArms(bool enable);
	uint64 prepareWawarioFinalMusic();
	uint64 prepareWawarioMiniBossMusic();		// Even the last one
	uint64 prepareWawarioDoomsdayMusic();	// And up in space
	uint64 prepareWawarioLandMusic();
	uint64 prepareWawarioTaxMusic();
	uint64 prepareKnockoutMusic();			// His title match
	uint64 prepareWeighInMusic();			// And what comes before it
	uint64 prepareWawarioSpecialMusic();	// Special stages while he's in there
	uint64 prepareWawaRap(int track);
	void setOwnSong(int number);			// One of the songs made for the Act Machine takes the place of a song that only the Competition mode has. -1: not any more
	void setReplacement(uint64 sfxId, uint64 replacement);
	uint64 prepareQuizMusic();			// For Robotnik's Quiz
	void moveMenuMusicToIngame();
	void moveIngameMusicToMenu();

	void pauseSoundContext(int contextId);
	void resumeSoundContext(int contextId);
	void stopSoundContext(int contextId);

#if defined(PLATFORM_3DS)
	// Loading a save state: the next reset keeps the in-game music playing, and if the same music gets played again within half
	// a second after "finishKeepingMusicSoon" (the game asks for it a frame or so later), it simply continues instead of starting
	// over; otherwise it stops then.
	void keepMusicOnNextReset()  { mKeepMusicOnReset = true; }
	void finishKeepingMusicSoon();

	void realtimeUpdate(float secondsPassed) override;

	// Other music for a while, on top of a menu or a game that stands still; afterwards everything goes on where it was
	void beginInterlude(uint64 sfxId, bool pauseGame);
	void endInterlude();
#endif

	void onSoundtrackPreferencesChanged();
	void enableUnderwaterEffect(float value);

protected:
	void determineActiveSourceRegistrations() override;

private:
	struct SfxHandling
	{
		AudioCollection::SourceRegistration* mSoundReg = nullptr;
		SoundRegType mType = SoundRegType::MUSIC;
		bool mClearMusic = false;
	};

private:
	void playAudioInternal(const SfxHandling& handling, uint64 sfxId, int contextBase, AudioReference* outAudioReference);

private:
	uint64			  mMenuMusicId = -1;
	CustomAudioMixer* mIngameAudioMixer = nullptr;
#if defined(PLATFORM_3DS)
	bool mKeepMusicOnReset = false;
	float mKeepMusicTimeout = 0.0f;
	bool mInterlude = false;
	bool mInterludePausedGame = false;
	bool mInterludeInMenu = false;
	uint64 mInterludeBefore = 0;
#endif
};
