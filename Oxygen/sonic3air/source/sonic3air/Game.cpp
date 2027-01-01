/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "sonic3air/Game.h"
#include "sonic3air/ConfigurationImpl.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/SharedDatabase.h"
#include "sonic3air/data/TimeAttackData.h"
#include "sonic3air/helper/GameUtils.h"
#include "sonic3air/helper/DiscordIntegration.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/scriptimpl/ScriptImplementations.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/Configuration.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/modding/ModManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/software/Blitter.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"
#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/platform/3ds/N3DSBenchmark.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
	#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSTeam.h"
	#include "oxygen/platform/3ds/N3DSJournal.h"
	#include "oxygen/platform/3ds/N3DSShop.h"
	#include "sonic3air/data/N3DSAmbush.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSNorbert.h"
#include "sonic3air/data/N3DSPaletteGuard.h"
#include "sonic3air/data/N3DSRushMode.h"
#include "sonic3air/data/N3DSSecretGoal.h"
#include "sonic3air/data/N3DSZoneHuntShow.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
	#include "sonic3air/data/N3DSEggRobos.h"
	#include "sonic3air/data/N3DSGiftDrop.h"
	#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSLiveRace.h"
#include "sonic3air/data/N3DSMadeBackdrop.h"
#include "sonic3air/data/N3DSMadeZone.h"
	#include "sonic3air/data/N3DSPartner.h"
	#include "sonic3air/data/N3DSPetFollower.h"
	#include "sonic3air/data/N3DSPranks.h"
	#include "sonic3air/data/N3DSBigRings.h"
	#include "sonic3air/data/N3DSRadio.h"
	#include "sonic3air/data/N3DSShadow.h"
	#include "sonic3air/menu/N3DSGear.h"

	namespace
	{
		// For Doctor Robotnik's daily move challenges: only moves the player has (unlocked and switched on)
		uint32_t getAvailableChallengeMoves()
		{
			using Move = n3ds::challenges::Move;
			const Game& game = Game::instance();
			uint32 moves = (1u << (int)Move::SPINDASH) | (1u << (int)Move::GLIDE);
			if (game.getSetting(SharedDatabase::Setting::SETTING_DROPDASH, true) != 0)
				moves |= (1u << (int)Move::DROP_DASH);
			if (game.getSetting(SharedDatabase::Setting::SETTING_SUPER_PEELOUT, true) != 0)
				moves |= (1u << (int)Move::PEEL_OUT);
			if (game.getSetting(SharedDatabase::Setting::SETTING_INSTA_SHIELD, true) != 0)
				moves |= (1u << (int)Move::INSTA_SHIELD);
			return moves;
		}
	}
#endif

#include <lemon/program/function/FunctionWrapper.h>
#include <lemon/program/Module.h>
#include <lemon/program/ModuleBindingsBuilder.h>


namespace
{
	const constexpr float CUTSCENE_SKIPPING_SPEED = 4.0f;	// Should be more or less "unique", not one of the debug game speeds (3.0f or 5.0f)

	void setDiscordDetails(lemon::StringRef text)
	{
		if (text.isValid())
			DiscordIntegration::setModdedDetails(text.getString());
	}

	void setDiscordState(lemon::StringRef text)
	{
		if (text.isValid())
			DiscordIntegration::setModdedState(text.getString());
	}

	void setDiscordLargeImage(lemon::StringRef imageName)
	{
		if (imageName.isValid())
			DiscordIntegration::setModdedLargeImage(imageName.getString());
	}

	void setDiscordSmallImage(lemon::StringRef imageName)
	{
		if (imageName.isValid())
			DiscordIntegration::setModdedSmallImage(imageName.getString());
	}

	void setUnderwaterAudioEffect(uint8 value)
	{
		AudioOut::instance().enableUnderwaterEffect((float)value / 255.0f);
	}
}


Game::Game()
{
}

void Game::startup(EmulatorInterface& emulatorInterface)
{
	mEmulatorInterface = &emulatorInterface;
	mPlayerRecorder.setEmulatorInterface(emulatorInterface);

	mPlayerProgress.load();
	mBlueSpheresRendering.startup();
	mGameClient.setupClient();
	checkActiveModsUsedFeatures();

	DiscordIntegration::startup();

#if defined(PLATFORM_3DS)
	n3ds::challenges::setAvailableMovesProvider(&getAvailableChallengeMoves);
#endif
}

void Game::shutdown()
{
	mPlayerProgress.save();

	DiscordIntegration::shutdown();
}

void Game::update(float timeElapsed)
{
	// Update game client
	mGameClient.updateClient(timeElapsed);
	mCrowdControlClient.updateConnection(timeElapsed);

	// Update sprite redirects (like input icons)
	mDynamicSprites.updateSpriteRedirects();

	// Discord rich presence update
	{
		mTimeoutUntilDiscordRefresh -= timeElapsed;
		if (mTimeoutUntilDiscordRefresh <= 0.0f)
		{
			DiscordIntegration::updateInfo(mMode, mSubMode, *mEmulatorInterface);
			mTimeoutUntilDiscordRefresh = 3.0f;
		}
		DiscordIntegration::update();
	}

	if (EngineMain::getDelegate().useDeveloperFeatures() && (FTX::keyState(SDLK_LALT) || FTX::keyState(SDLK_RALT)))
	{
		// Alt + X (and maybe Shift as well) for testing unlock windows
		static bool pressed = false;
		if (FTX::keyState('x') != pressed)
		{
			pressed = !pressed;
			if (pressed)
			{
				if (FTX::keyState(SDLK_LSHIFT))
					GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::SECRET, "Secret unlocked!", "Knuckles & Tails character combination can now be selected in Normal Game and Act Select.");
				else
					GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, "Achievement unlocked!", "Cheated an achievement. Well done!");
			}
		}
	}

	if (mReturnToMenuTriggered)
	{
		Application::instance().getSimulation().setSpeed(0.0f);
		GameApp::instance().returnToMenu();
		mReturnToMenuTriggered = false;
	}
	else if (mRestartTriggered)
	{
		startIntoLevel(mMode, mSubMode, mLastZoneAndAct, mLastCharacters);
		mRestartTriggered = false;
	}
}

void Game::registerScriptBindings(lemon::Module& module)
{
	lemon::ModuleBindingsBuilder builder(module);

	const BitFlagSet<lemon::Function::Flag> defaultFlags(lemon::Function::Flag::ALLOW_INLINE_EXECUTION);
	const BitFlagSet<lemon::Function::Flag> noInlineExecution;

	// Game
	{
		builder.addNativeFunction("Game.getSetting", lemon::wrap(*this, &Game::useSetting), defaultFlags)
			.setParameters("settingId");

		builder.addNativeFunction("Game.isSecretUnlocked", lemon::wrap(*this, &Game::isSecretUnlocked), defaultFlags)
			.setParameters("secretId");

		builder.addNativeFunction("Game.setSecretUnlocked", lemon::wrap(*this, &Game::setSecretUnlocked), defaultFlags)
			.setParameters("secretId");

		builder.addNativeFunction("Game.triggerRestart", lemon::wrap(*this, &Game::triggerRestart), defaultFlags);

		builder.addNativeFunction("Game.onGamePause", lemon::wrap(*this, &Game::onGamePause), defaultFlags)
			.setParameters("canRestart");

		builder.addNativeFunction("Game.allowRestartInGamePause", lemon::wrap(*this, &Game::allowRestartInGamePause), defaultFlags)
			.setParameters("canRestart");

		builder.addNativeFunction("Game.onLevelStart", lemon::wrap(*this, &Game::onLevelStart), defaultFlags);

		builder.addNativeFunction("Game.onZoneActCompleted", lemon::wrap(*this, &Game::onZoneActCompleted), defaultFlags)
			.setParameters("zoneAndAct");

		builder.addNativeFunction("Game.onTriggerNextZone", lemon::wrap(*this, &Game::onTriggerNextZone), defaultFlags)
			.setParameters("zoneAndAct");

		builder.addNativeFunction("Game.onFadedOutLoadingZone", lemon::wrap(*this, &Game::onFadedOutLoadingZone), defaultFlags)
			.setParameters("zoneAndAct");

		builder.addNativeFunction("Game.onCharacterDied", lemon::wrap(*this, &Game::onCharacterDied), noInlineExecution)		// No inline execution as this function manipulated the call stack
			.setParameters("playerIndex");

		builder.addNativeFunction("Game.returnToMainMenu", lemon::wrap(*this, &Game::returnToMainMenu), defaultFlags);
		builder.addNativeFunction("Game.openOptionsMenu", lemon::wrap(*this, &Game::openOptionsMenu), defaultFlags);

		builder.addNativeFunction("Game.isNormalGame", lemon::wrap(*this, &Game::isNormalGame), defaultFlags);
		builder.addNativeFunction("Game.isTimeAttack", lemon::wrap(*this, &Game::isTimeAttack), defaultFlags);
		builder.addNativeFunction("Game.onTimeAttackFinish", lemon::wrap(*this, &Game::onTimeAttackFinish), defaultFlags);

		builder.addNativeFunction("Game.changePlanePatternRectAtex", lemon::wrap(*this, &Game::changePlanePatternRectAtex), defaultFlags)
			.setParameters("px", "py", "width", "height", "planeIndex", "atex");

		builder.addNativeFunction("Game.setupBlueSpheresGroundSprites", lemon::wrap(*this, &Game::setupBlueSpheresGroundSprites), defaultFlags);

		builder.addNativeFunction("Game.writeBlueSpheresData", lemon::wrap(*this, &Game::writeBlueSpheresData), defaultFlags)
			.setParameters("targetAddress", "sourceAddress", "px", "py", "rotation");

		builder.addNativeFunction("Game.getAchievementValue", lemon::wrap(*this, &Game::getAchievementValue), defaultFlags)
			.setParameters("achievementId");

		builder.addNativeFunction("Game.setAchievementValue", lemon::wrap(*this, &Game::setAchievementValue), defaultFlags)
			.setParameters("achievementId", "value");

		builder.addNativeFunction("Game.isAchievementComplete", lemon::wrap(*this, &Game::isAchievementComplete), defaultFlags)
			.setParameters("achievementId");

		builder.addNativeFunction("Game.setAchievementComplete", lemon::wrap(*this, &Game::setAchievementComplete), defaultFlags)
			.setParameters("achievementId");

		builder.addNativeFunction("Game.startSkippableCutscene", lemon::wrap(*this, &Game::startSkippableCutscene), defaultFlags);
		builder.addNativeFunction("Game.endSkippableCutscene", lemon::wrap(*this, &Game::endSkippableCutscene), defaultFlags);
		builder.addNativeFunction("Game.isInSkippableCutscene", lemon::wrap(*this, &Game::isInSkippableCutscene), defaultFlags);
	}

	// Discord
	{
		builder.addNativeFunction("Game.setDiscordDetails", lemon::wrap(&setDiscordDetails), defaultFlags)
			.setParameters("text");

		builder.addNativeFunction("Game.setDiscordState", lemon::wrap(&setDiscordState), defaultFlags)
			.setParameters("text");

		builder.addNativeFunction("Game.setDiscordLargeImage", lemon::wrap(&setDiscordLargeImage), defaultFlags)
			.setParameters("imageName");

		builder.addNativeFunction("Game.setDiscordSmallImage", lemon::wrap(&setDiscordSmallImage), defaultFlags)
			.setParameters("imageName");
	}

	// CrowdControl
	{
		builder.addNativeFunction("CrowdControl.sendResponse", lemon::wrap(mCrowdControlClient, &CrowdControlClient::sendResponse), defaultFlags)
			.setParameters("id", "status", "message");
	}

	// Audio
	{
		builder.addNativeFunction("Game.setUnderwaterAudioEffect", lemon::wrap(&setUnderwaterAudioEffect), defaultFlags)
			.setParameters("value");
	}

	ScriptImplementations::registerScriptBindings(module);
}

uint32 Game::getSetting(uint32 settingId, bool ignoreGameMode) const
{
	const SharedDatabase::Setting* setting = SharedDatabase::getSetting(settingId);

	if (!ignoreGameMode && isInTimeAttackMode())
	{
		// In Time Attack, non-visual settings are always using the default value
		if ((settingId & 0x80000000) == 0)
		{
			const bool explicitlyAllowInTimeAttack = (nullptr != setting && setting->mAllowInTimeAttack);
			if (!explicitlyAllowInTimeAttack)
			{
				// Only exception are the "max control" settings
				if (settingId == SharedDatabase::Setting::SETTING_DROPDASH || settingId == SharedDatabase::Setting::SETTING_SUPER_PEELOUT)
				{
					return (mSubMode == 0x11) ? 1 : 0;
				}
				else
				{
					return (settingId & 0xff);
				}
			}
		}
	}

#if defined(PLATFORM_3DS)
	// The Chaos Challenge, and races against friends: as many tries and as much time as it takes
	if ((settingId == SharedDatabase::Setting::SETTING_INFINITE_LIVES || settingId == SharedDatabase::Setting::SETTING_INFINITE_TIME) && !ignoreGameMode && (n3ds::chaosmode::isRunning() || n3ds::rushmode::isRunning() || n3ds::secretgoal::isRunning() || n3ds::zonehuntshow::isRunning() || n3ds::liverace::isInAct()))
		return 1;
#endif

	if (nullptr != setting)
	{
		const uint32 value = ConfigurationImpl::instance().mActiveGameSettings->getValue(settingId);

		// Special handling for Debug Mode setting in dev mode
		if (settingId == SharedDatabase::Setting::SETTING_DEBUG_MODE)
		{
			if (value == 0)
			{
				if (EngineMain::getDelegate().useDeveloperFeatures() && ConfigurationImpl::instance().mDevModeImpl.mEnforceDebugMode)
					return true;
			}
		}
		return value;
	}
	else
	{
		// Use default value
		return (settingId & 0xff);
	}
}

void Game::setSetting(uint32 settingId, uint32 value)
{
	RMX_CHECK(nullptr != SharedDatabase::getSetting(settingId), "Setting not found", return);
	ConfigurationImpl::instance().mActiveGameSettings->setValue(settingId, value);
}

void Game::checkForUnlockedSecrets()
{
	// Check for unlocked secrets
	uint32 achievementsCompleted = 0;
	for (const SharedDatabase::Achievement& achievement : SharedDatabase::getAchievements())
	{
		if (mPlayerProgress.mAchievements.getAchievementState(achievement.mType) > 0)
		{
			++achievementsCompleted;
		}
	}

	for (const SharedDatabase::Secret& secret : SharedDatabase::getSecrets())
	{
		if (secret.mUnlockedByAchievements && !mPlayerProgress.mUnlocks.isSecretUnlocked(secret.mType) && achievementsCompleted >= secret.mRequiredAchievements)
		{
			// Unlock secret now
			mPlayerProgress.mUnlocks.setSecretUnlocked(secret.mType);
			GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::SECRET, "Secret unlocked!", secret.mName);
		}
	}
}

void Game::startIntoTitleScreen()
{
	mMode = Mode::TITLE_SCREEN;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetState();

	startIntoGameInternal();
}

void Game::startIntoDataSelect()
{
	mMode = Mode::NORMAL_GAME;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.dataSelect");

	startIntoGameInternal();
}

#if defined(PLATFORM_3DS)
namespace
{
	bool gInActSelect = false;			// In the act select itself, not in the act started from there
	bool gActSelectReady = false;		// The A button has been let go since then
	uint8 gActSelectGameMode = 0;
}
#endif

void Game::startIntoActSelect()
{
	mMode = Mode::ACT_SELECT;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.actSelectMenu");

	startIntoGameInternal();
#if defined(PLATFORM_3DS)
	gInActSelect = true;
	gActSelectReady = false;
	gActSelectGameMode = EmulatorInterface::instance().readMemory8(0xfffff600);
#endif
}

void Game::startIntoLevel(Mode mode, uint32 submode, uint16 zoneAndAct, uint8 characters, bool chaosChallenge)
{
	mMode = mode;
	mSubMode = submode;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.actSelect");

	startIntoGameInternal();
#if defined(PLATFORM_3DS)
	if (chaosChallenge)
		n3ds::chaosmode::start(characters);
#endif
	mLastZoneAndAct = zoneAndAct;
	mLastCharacters = characters;
#if defined(PLATFORM_3DS)
	characters = n3ds::extrachars::select(characters);
#endif

	mEmulatorInterface->writeMemory16(0xfffffe10, zoneAndAct);
	mEmulatorInterface->writeMemory16(0xffffff0a, characters);

	if (mMode == Mode::TIME_ATTACK)
	{
		mPlayerRecorder.setMaxGhosts(getSetting(SharedDatabase::Setting::SETTING_TIME_ATTACK_GHOSTS, true));

		const uint8 category = submode;
		std::wstring recBaseFilename;
		const std::wstring recordingsDir = TimeAttackData::getSavePath(zoneAndAct, category, &recBaseFilename);

		if (!recordingsDir.empty())
		{
			mPlayerRecorder.initForDirectory(recordingsDir, recBaseFilename, zoneAndAct, category);
		}
	}

	GameApp::instance().enableStillImageBlur(false);
}

void Game::restartLevel()
{
	Simulation& simulation = Application::instance().getSimulation();
	simulation.getCodeExec().getLemonScriptRuntime().callFunctionByName("restartLevel");
	simulation.setSpeed(simulation.getDefaultSpeed());		// Because it could be paused
}

void Game::restartAtCheckpoint()
{
	Simulation& simulation = Application::instance().getSimulation();
	simulation.getCodeExec().getLemonScriptRuntime().callFunctionByName("restartAtCheckpoint");
	simulation.setSpeed(simulation.getDefaultSpeed());		// Because it could be paused
}

void Game::restartTimeAttack(bool skipFadeout)
{
	if (skipFadeout)
	{
		startIntoLevel(mMode, mSubMode, mLastZoneAndAct, mLastCharacters);
	}
	else
	{
		if (!mRestartingTimeAttack)
		{
			mRestartingTimeAttack = true;
			Simulation& simulation = Application::instance().getSimulation();
			simulation.getCodeExec().getLemonScriptRuntime().callFunctionByName("restartTimeAttack");
			simulation.setSpeed(simulation.getDefaultSpeed());		// Because it could be paused
		}
	}
}

void Game::startIntoCompetitionMode()
{
	mMode = Mode::COMPETITION;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.competitionMode");

	startIntoGameInternal();
}

void Game::startIntoBlueSphere()
{
	mMode = Mode::BLUE_SPHERE;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.blueSphereGame");

	startIntoGameInternal();
}

#if defined(PLATFORM_3DS)
void Game::startIntoBlueSphereStage(uint32 number)
{
	mMode = Mode::BLUE_SPHERE;

	// The game's main loop, from where it looks what's next
	Simulation& simulation = Application::instance().getSimulation();
	const std::vector<std::pair<std::string, std::string>> callStack = { { "GameModeControlLoop", "@EntryPoint" } };
	simulation.resetIntoGame(&callStack);

	startIntoGameInternal();

	// Like the Blue Sphere game's menu does it (see "fn04cef8" and "BlueSphere.setGeneratedStage" in its script)
	EmulatorInterface& emulatorInterface = *mEmulatorInterface;
	emulatorInterface.writeMemory8(0xffffffa2, (uint8)(number & 0x7f));
	emulatorInterface.writeMemory8(0xffffffa3, (uint8)((number * 3 + 1) % 0x7f));
	emulatorInterface.writeMemory8(0xffffffa4, (uint8)((number * 5 + 2) % 0x7e));
	emulatorInterface.writeMemory8(0xffffffa5, (uint8)((number * 7 + 3) % 0x7d));
	emulatorInterface.writeMemory16(0xffffff0a, 1);			// levelselect.characters: Sonic
	emulatorInterface.writeMemory16(0xffffff08, 1);			// global.characters
	emulatorInterface.writeMemory8(0xfffffe12, 3);			// lives_counter
	emulatorInterface.writeMemory8(0xffffffd4, 1);			// bluespheres.minigame_mode
	emulatorInterface.writeMemory8(0xfffff600, 0x34);		// global.game_mode: Special Stage

	GameApp::instance().enableStillImageBlur(false);
}
#endif

void Game::startIntoLevelSelect()
{
	mMode = Mode::ACT_SELECT;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.levelSelect");

	startIntoGameInternal();
}

void Game::startIntoMainMenuBG()
{
	mMode = Mode::MAIN_MENU_BG;

	Simulation& simulation = Application::instance().getSimulation();
	simulation.resetIntoGame("EntryFunctions.mainMenuBG");

	startIntoGameInternal();
}

void Game::onPreUpdateFrame()
{
#if defined(PLATFORM_3DS)
	n3ds::madebackdrop::beginFrame();
#endif
}

void Game::onPostUpdateFrame()
{
	EmulatorInterface& emulatorInterface = *mEmulatorInterface;

	// If code execution stopped, return to the main menu
	if (!Application::instance().getSimulation().getCodeExec().isCodeExecutionPossible())
	{
		if (mMode != Mode::UNDEFINED && mMode != Mode::MAIN_MENU_BG)
		{
			GameApp::instance().returnToMenu();
		}
	}

	// Check for invalid game mode inside simulation
	{
		const uint8 gameMode = emulatorInterface.readMemory8(0xfffff600) & 0x7f;
		bool isValidGameMode = true;
		if (isInTimeAttackMode())
		{
			// Only allowed is the main game
			isValidGameMode = (gameMode <= 0x0c);
		}

		if (!isValidGameMode)
		{
			resetCurrentMode();
			Application::instance().getSimulation().setSpeed(0.0f);
			GameApp::instance().returnToMenu();
			return;
		}
	}

	// Update skippable cutscene
	if (mSkippableCutsceneFrames > 0)
	{
		--mSkippableCutsceneFrames;
		if (mSkippableCutsceneFrames == 0)
		{
			endSkippableCutscene();
		}
		else
		{
			Simulation& simulation = Application::instance().getSimulation();
			if (mButtonYPressedDuringSkippableCutscene)
			{
				if (simulation.getSpeed() == 1.0f)
				{
					simulation.setSpeed(CUTSCENE_SKIPPING_SPEED);
					GameApp::instance().showSkippableCutsceneWindow(true);
				}
			}
			else
			{
				if (simulation.getSpeed() == CUTSCENE_SKIPPING_SPEED)
				{
					simulation.setSpeed(simulation.getDefaultSpeed());
				}
				GameApp::instance().showSkippableCutsceneWindow(false);
			}
		}
	}

	// Update player recorder
	mPlayerRecorder.onPostUpdateFrame();

	// Update ghost sync
	GameClient::instance().getGhostSync().onPostUpdateFrame();

#if defined(PLATFORM_3DS)
	// The shadow of a daily challenge, in its act (until he touched the character: that try is lost)
	{
		const uint16 zoneAct = emulatorInterface.readMemory16(0xfffffe10);
		bool deadly = false;
		const bool racing = n3ds::liverace::isInAct();
		const bool challengeShadow = isChallengeModeActive() && !racing && !mChallengeShadowTouched && n3ds::features::isOn(n3ds::features::Feature::CHALLENGES) && n3ds::challenges::isShadowAct((uint8)(zoneAct >> 8), (uint8)(zoneAct & 0xff), deadly);
		const bool ambushShadow = isChallengeModeActive() && !racing && (n3ds::ambush::isChasing() || n3ds::chaosmode::wantsShadow());		// He keeps coming after a touch
		const bool fading = n3ds::eggrobos::isScreenFading();		// On the way to a special stage, nobody stays behind on the white screen
		n3ds::shadow::onPostFrame((challengeShadow || ambushShadow) && !fading, challengeShadow && deadly);
		n3ds::eggrobos::onPostFrame();
		n3ds::chaosmode::onPostFrame();
		n3ds::rushmode::onPostFrame();
		n3ds::secretgoal::onPostFrame();
		n3ds::zonehuntshow::onPostFrame();
		n3ds::petfollower::onPostFrame();
		n3ds::bigrings::onPostFrame(isChallengeModeActive());
		n3ds::giftdrop::onPostFrame();
		n3ds::norbert::onPostFrame();		// Before the pranks: some of them change how the character looks
		n3ds::pranks::onPostFrame();
		n3ds::paletteguard::onPostFrame();
		n3ds::partner::onPostFrame();
		n3ds::liverace::onPostFrame();
		n3ds::radio::onPostFrame(!racing && !n3ds::chaosmode::isRunning() && !n3ds::rushmode::isRunning() && !n3ds::ambush::isChasing());
	}
#endif

	// Check for unlocked hidden secrets
	//  - SECRET_LEVELSELECT	unlocked when u8[0x02219e] changes from 0xb2 to 0x14
	//  - SECRET_TITLE_SK		unlocked when u8[0x065fde] changes from 0x08 to 0x93
	//  - SECRET_GAME_SPEED		unlocked when u64[0x003e32] changes from 0xd522427870e16100 to 0x0101020201010101 (= up, up, down, down, up, up, up, up)
	if (emulatorInterface.readMemory8(0x02219e) == 0x14)
	{
		setSecretUnlocked(SharedDatabase::Secret::SECRET_LEVELSELECT);
	}
	if (emulatorInterface.readMemory8(0x065fde) == 0x93)
	{
		setSecretUnlocked(SharedDatabase::Secret::SECRET_TITLE_SK);
	}
	if (emulatorInterface.readMemory64(0x003e32) == 0x0101020201010101ull)
	{
		setSecretUnlocked(SharedDatabase::Secret::SECRET_GAME_SPEED);
	}

	if (mReceivedTimeAttackFinished)
	{
		int hundreds = 0;
		std::vector<int> otherTimes;
		if (getPlayerRecorder().onTimeAttackFinish(hundreds, otherTimes))
		{
			GameApp::instance().showTimeAttackResults(hundreds, otherTimes);
		}
	}
}

void Game::onUpdateControls()
{
	if (mSkippableCutsceneFrames > 0 || mButtonYPressedDuringSkippableCutscene)	// Last check makes sure we'll ignore the press until it gets released
	{
		// Block input to the game
		mButtonYPressedDuringSkippableCutscene = ControlsIn::instance().getGamepad(0).isPressed(ControlsIn::Button::Y);
		if (mButtonYPressedDuringSkippableCutscene)
		{
			ControlsIn::instance().injectEmptyInputs();
		}
	}

#if defined(PLATFORM_3DS)
	updateStartingShield();
	updateBonusGift();

	updateLevelTracking();

	// The shadow ambush: a roll of the dice for each new act in a normal game or Act Select (not in bonus stages, Doomsday or the
	// act of a shadow challenge)
	{
		EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
		const uint16 zoneAct = emulatorInterface.readMemory16(0xfffffe10);
		const bool levelRunning = (emulatorInterface.readMemory8(0xfffff600) == 0x0c) && ((int8)emulatorInterface.readMemory8(0xfffff711) > 0);	// global.level_started
		bool deadly = false;
		const bool racing = n3ds::liverace::isInAct();		// Just the two of them then
		const bool rushing = n3ds::rushmode::isRunning() || n3ds::secretgoal::isRunning() || n3ds::zonehuntshow::isRunning();
		const bool banished = n3ds::pranks::isBanished();		// Nobody else gets in there
		const bool allowedHere = ((zoneAct >> 8) <= 0x0b) && !racing && !rushing && !banished && !n3ds::chaosmode::isRunning() && !n3ds::challenges::isShadowAct((uint8)(zoneAct >> 8), (uint8)(zoneAct & 0xff), deadly);
		n3ds::ambush::onControls(isChallengeModeActive(), levelRunning, zoneAct, allowedHere);

		// The Chaos Challenge: only as long as the game is in the mode it was started in (a loaded save state, for one, isn't)
		n3ds::musiclock::nextFrame();
		n3ds::chaosmode::onControls(mMode == Mode::ACT_SELECT);
		n3ds::rushmode::onControls(mMode == Mode::ACT_SELECT);
		n3ds::secretgoal::onControls(mMode == Mode::ACT_SELECT);
		n3ds::zonehuntshow::onControls(mMode == Mode::ACT_SELECT);
		n3ds::liverace::onControls();

		// Gifts and pranks from friends nearby: not in Time Attack, a race or a Chaos Challenge, that would be too easy (or not)
		const bool visitorsAllowed = isChallengeModeActive() && (zoneAct >> 8) <= 0x0b && !n3ds::chaosmode::isRunning() && !racing && !rushing;
		n3ds::giftdrop::onControls(visitorsAllowed && !banished);
		// The Act Machine isn't as serious as the other challenges: pranks are fine there, unless the player doesn't want that
		const bool pranksAllowed = visitorsAllowed || (isChallengeModeActive() && n3ds::chaosmode::allowsPranks() && !racing && !rushing && (banished || n3ds::features::isOn(n3ds::features::Feature::MADE_ACT_PRANKS)));
		const bool pranksInExtras = isChallengeModeActive() && !racing && !rushing && (!n3ds::chaosmode::isRunning() || (n3ds::chaosmode::allowsPranks() && n3ds::features::isOn(n3ds::features::Feature::MADE_ACT_PRANKS)));
		// Wawario takes the last bosses' places as well: Hidden Palace, Lava Reef's boss act, Death Egg's finale and the Doomsday Zone
		const uint8 zone = (uint8)(zoneAct >> 8);
		const bool bossesInLastZones = isChallengeModeActive() && (zone == 0x0c || zone == 0x16 || zone == 0x17) && !n3ds::chaosmode::isRunning() && !racing && !rushing;
		n3ds::pranks::onControls(pranksAllowed, pranksInExtras, bossesInLastZones);
		n3ds::norbert::onControls(isChallengeModeActive() && (zoneAct >> 8) <= 0x0b && !racing && !rushing && !banished, isChallengeModeActive() && !racing && !rushing, banished);
		n3ds::partner::onControls(visitorsAllowed && !banished);
		n3ds::petfollower::onControls(isChallengeModeActive() && (zoneAct >> 8) <= 0x0b && !racing && !banished && !n3ds::zonehuntshow::isRunning(), visitorsAllowed);		// It comes along in challenges, but doesn't help

		// Egg Robo patrols, in the zones up to the Death Egg
		n3ds::eggrobos::onControls(isChallengeModeActive() && (zoneAct >> 8) <= 0x0b && !racing && !rushing && !banished);
	}

	// The shadow's touch happens here, between frames
	n3ds::shadow::onControls();
	if (n3ds::shadow::takeTouchedNotice())
		mChallengeShadowTouched = true;

	// 3DS: on the SEGA logo, intro and title screen (game mode 0x04), A works like Start, as Start is small and out of the way.
	// Only while the title is actually running (not behind the A.I.R. menus), so A keeps its usual meaning everywhere else.
	if (GameApp::hasInstance() && GameApp::instance().isOnTitleScreen() && EmulatorInterface::instance().readMemory8(0xfffff600) == 0x04)
	{
		ControlsIn& controlsIn = ControlsIn::instance();
		if (controlsIn.getGamepad(0).isPressed(ControlsIn::Button::A))
			controlsIn.addInputFlags(0, (uint16)ControlsIn::Button::START);
	}

	// The same for the act select, that's a part of the game's scripts as well. Not with the press that has just opened it, and only until
	// a level starts (the game mode in there can still be the one of the last level, so its change is what counts)
	if (gInActSelect && mMode == Mode::ACT_SELECT)
	{
		const uint8 gameMode = EmulatorInterface::instance().readMemory8(0xfffff600);
		if (gameMode != gActSelectGameMode && (gameMode & 0x7f) == 0x0c)
			gInActSelect = false;
		gActSelectGameMode = gameMode;

		ControlsIn& controlsIn = ControlsIn::instance();
		if (!controlsIn.getGamepad(0).isPressed(ControlsIn::Button::A))
			gActSelectReady = true;
		else if (gActSelectReady && gInActSelect)
			controlsIn.addInputFlags(0, (uint16)ControlsIn::Button::START);
	}
#endif
}

void Game::updateSpecialInput(float timeElapsed)
{
	// In time attack mode: Restart if holding Y button for a while
	bool isCharging = false;
	if (isInTimeAttackMode())
	{
		if (Application::instance().getSimulation().getSpeed() > 0.0f)	// Not in pause
		{
			const InputManager::Control& buttonY = InputManager::instance().getController(0).Y;
			if (buttonY.isPressed())
			{
				if (buttonY.justPressed())
				{
					// Start charging
					isCharging = true;
					mTimeAttackRestartCharge = 0.0f;
				}
				else
				{
					// Keep charging if already start, otherwise ignore the button
					isCharging = mTimeAttackRestartCharging;
				}
			}
		}
	}

	if (isCharging)
	{
		if (ConfigurationImpl::instance().mInstantTimeAttackRestart)
		{
			// Restart now
			mTimeAttackRestartCharge = 0.0f;
			restartTimeAttack(false);
			isCharging = false;
		}
		else
		{
			mTimeAttackRestartCharge += timeElapsed / 0.5f;
			if (mTimeAttackRestartCharge >= 1.0f)
			{
				// Restart now
				mTimeAttackRestartCharge = 1.0f;
				restartTimeAttack(true);
				isCharging = false;
			}
		}
	}
	else if (mTimeAttackRestartCharge > 0.0f)
	{
		mTimeAttackRestartCharge = std::max(0.0f, mTimeAttackRestartCharge - timeElapsed / 0.2f);
	}
	mTimeAttackRestartCharging = isCharging;

	// Update white overlay
	Application::instance().getGameView().setWhiteOverlayAlpha(mTimeAttackRestartCharge);
}

void Game::onActiveModsChanged()
{
	checkActiveModsUsedFeatures();
	mDynamicSprites.updateSpriteRedirects();
}

bool Game::shouldPauseOnFocusLoss() const
{
	return (GameApp::hasInstance() && Application::instance().getSimulation().isRunning() && Application::instance().getSimulation().getSpeed() > 0.0f && !isInMainMenuMode());
}

void Game::fillDebugVisualization(Bitmap& bitmap, int& mode)
{
	mode = mode % 2;
	static Bitmap textBitmap;

	const Vec2i cameraPosition = VideoOut::instance().getInterpolatedWorldSpaceOffset();
	const int32 cameraX = cameraPosition.x;
	const int32 cameraY = cameraPosition.y;
	const int32 cameraTileX = cameraX / 16;
	const int32 cameraTileY = cameraY / 16;

	const int32 minX = cameraTileX;
	const int32 maxX = cameraTileX + bitmap.getWidth() / 16;
	const int32 minY = cameraTileY;
	const int32 maxY = cameraTileY + bitmap.getHeight() / 16;

	const uint16 filterByCharacterPath = (3 << mEmulatorInterface->readMemory8(0xffffb046));

	for (int32 y = minY; y <= maxY; ++y)
	{
		for (int32 x = minX; x <= maxX; ++x)
		{
			const int32 screenX = x*16 - cameraX;
			const int32 screenY = y*16 - cameraY;

			// Access the right chunk
			const uint16 chunkX = (x / 8);
			const uint16 chunkY = (y / 8) & 0x1f;
			uint32 address = mEmulatorInterface->readMemory16(0xffff8008 + chunkY * 4) + chunkX;
			const uint16 chunkType = mEmulatorInterface->readMemory8(0xffff0000 + address);

			// Access tile info
			address = mEmulatorInterface->readMemory16(0x00f02a + chunkType * 2);
			address += ((x % 8) + (y % 8) * 8) * 2;
			const uint16 tile = mEmulatorInterface->readMemory16(0xffff0000 + address);
			const uint8 tileForm = mEmulatorInterface->readMemory8(mEmulatorInterface->readMemory32(0xfffff796) + (tile & 0x03ff) * 2);

			if ((tile & 0xf000) != 0 && tileForm != 0)
			{
				Color baseColor;
				uint8 angle;
				if (mode == 1)	// Angle is only relevant in mode 1
				{
					angle = mEmulatorInterface->readMemory8(0x096000 + tileForm);
					if (tile & 0x0400)	// Flip horizontally
						angle = 0x100 - angle;
					if (tile & 0x0800)	// Flip vertically
						angle = 0x80 - angle;

					baseColor.setFromHSL(Vec3f((float)angle / 256.0f * 360.0f, 1.0f, 0.5f));
					baseColor.a = 0.7f;
				}

				for (int32 iy = 0; iy < 16; ++iy)
				{
					const int32 py = (screenY + iy);
					if (py < 0 || py >= bitmap.getHeight())
						continue;

					for (int32 ix = 0; ix < 16; ++ix)
					{
						const int32 px = (screenX + ix);
						if (px < 0 || px >= bitmap.getWidth())
							continue;

						bool pixelVisible = false;

					#if 1
						// Vertical
						const uint16 offset = (tile & 0x0400) ? (15 - ix) : ix;
						int8 indent = (int8)mEmulatorInterface->readMemory8(0x096100 + (tileForm * 0x10) + offset);
						if (indent != 0)
						{
							if (tile & 0x0800)
								indent = -indent;

							if (indent > 0)
							{
								pixelVisible = ((signed)(15 - iy) < indent);
							}
							else
							{
								pixelVisible = ((signed)iy < -indent);
							}
						}
					#else
						// Horizontal
						const uint16 offset = (tile & 0x0800) ? (15 - iy) : iy;
						int8 indent = (int8)mEmulatorInterface->readMemory8(0x097100 + (tileForm * 0x10) + offset);
						if (indent != 0)
						{
							if (tile & 0x0400)
								indent = -indent;

							if (indent > 0)
							{
								pixelVisible = ((signed)(15 - ix) < indent);
							}
							else
							{
								pixelVisible = ((signed)ix < -indent);
							}
						}
					#endif

						uint32& dst = *bitmap.getPixelPointer(px, py);
						switch (mode)
						{
							case 0:
							{
								if (pixelVisible)
								{
									const bool isSolidAbove = (tile & 0x5000) != 0;		// Solid from above
									const bool isSolidOther = (tile & 0xa000) != 0;		// Solid from left/right/below
									const bool isPath1 = (tile & 0x3000) != 0;
									const bool isPath2 = (tile & 0xc000) != 0;

									dst = ((tile & filterByCharacterPath) != 0) ? 0xc0000000 : 0x50000000;

									if (!isPath1 && (ix + iy) & 0x04)	dst = 0x40000000;
									if (!isPath2 && (ix - iy) & 0x04)	dst = 0x40000000;
									if (isSolidAbove)	dst += 0xff00ff;
									if (isSolidOther)	dst += 0x00ff00;
								}
								break;
							}

							case 1:
							{
								dst = baseColor.getABGR32();
								if (pixelVisible)
								{
									if (ix == 0x0f || iy == 0x0f)
										dst -= (dst & 0xf8f8f8) >> 3;
								}
								else
								{
									dst = ((dst & 0xfc000000) >> 2) | (dst & 0xffffff);
								}
								break;
							}
						}
					}
				}

				if (mode == 1)
				{
					Vec2i dummy;
					global::mSmallfont.printBitmap(textBitmap, dummy, Recti(0, 0, 16, 16), rmx::hexString(angle, 2, ""));

					Blitter::Options blitterOptions;
					blitterOptions.mBlendMode = BlendMode::ALPHA;

					static Blitter blitter;
					blitter.blitSprite(Blitter::OutputWrapper(bitmap), Blitter::SpriteWrapper(textBitmap, Vec2i()), Vec2i(screenX+4, screenY+5), blitterOptions);
				}
			}
		}
	}
}

void Game::onGameRecordingHeaderLoaded(const std::string& buildString, const std::vector<uint8>& buffer)
{
	// Switch to using the alternative set of settings
	ConfigurationImpl::instance().mActiveGameSettings = &ConfigurationImpl::instance().mAlternativeGameSettings;

	const std::unordered_map<uint32, SharedDatabase::Setting>& settings = SharedDatabase::getSettings();
	VectorBinarySerializer serializer(true, buffer);
	const size_t numSettings = serializer.read<uint32>();
	for (size_t i = 0; i < numSettings; ++i)
	{
		const uint32 settingId = serializer.read<uint32>();
		const uint32 value = serializer.read<uint32>();
		ConfigurationImpl::instance().mActiveGameSettings->setValue(settingId, value);
	}
}

void Game::onGameRecordingHeaderSave(std::vector<uint8>& buffer)
{
	std::vector<const SharedDatabase::Setting*> relevantSettings;
	{
		relevantSettings.reserve(32);
		const std::unordered_map<uint32, SharedDatabase::Setting>& settings = SharedDatabase::getSettings();
		for (const auto& pair : settings)
		{
			const SharedDatabase::Setting& setting = pair.second;
			if (!setting.mPurelyVisual)
				relevantSettings.push_back(&setting);
		}
	}

	VectorBinarySerializer serializer(false, buffer);
	serializer.writeAs<uint32>(relevantSettings.size());
	for (const SharedDatabase::Setting* setting : relevantSettings)
	{
		const uint32 value = ConfigurationImpl::instance().mLocalGameSettings.getValue(setting->mSettingId);
		serializer.writeAs<uint32>(setting->mSettingId);
		serializer.write(value);
	}
}

void Game::checkActiveModsUsedFeatures()
{
	// Update number of players depending on the three / four player mod feature
	const bool usesThreePlayers = ModManager::instance().anyActiveModUsesFeature(rmx::constMurmur2_64("ThreePlayers"));
	const bool usesFourPlayers = ModManager::instance().anyActiveModUsesFeature(rmx::constMurmur2_64("FourPlayers"));
	Configuration::instance().mNumPlayers = usesFourPlayers ? 4 : usesThreePlayers ? 3 : 2;

	// Check mods for usage of Crowd Control
	const bool usesCrowdControl = ModManager::instance().anyActiveModUsesFeature(rmx::constMurmur2_64("CrowdControl"));
	if (usesCrowdControl)
		mCrowdControlClient.startConnection();
	else
		mCrowdControlClient.stopConnection();
}

void Game::startIntoGameInternal()
{
	// Setup defaults -- these should not get used outside of Time Attack anyway
	mLastZoneAndAct = 0;
	mLastCharacters = 0;
	mReceivedTimeAttackFinished = false;
	mSkippableCutsceneFrames = 0;
#if defined(PLATFORM_3DS)
	gInActSelect = false;
	n3ds::norbert::reset();
#endif

	Simulation& simulation = Application::instance().getSimulation();
	simulation.setRunning(true);
	simulation.setSpeed(simulation.getDefaultSpeed());

	// Enforce fixed simulation frequency in Time Attack and for the Main Menu background
	if (isInTimeAttackMode() || isInMainMenuMode())
		simulation.setSimulationFrequencyOverride(60.0f);
	else
		simulation.disableSimulationFrequencyOverride();

#if defined(PLATFORM_3DS)
	n3ds::extrachars::forgetChoice();
	n3ds::liverace::onGameStarts();
	n3ds::chaosmode::stop();	// Anything new that starts isn't the Chaos Challenge anymore (or it's started right after this)
	n3ds::rushmode::onGameStarts();
	n3ds::secretgoal::onGameStarts();
	n3ds::zonehuntshow::onGameStarts();

	// The sound effects that come from files: opening one takes a few frames, so do that now instead of in the middle of the game
	{
		AudioPlayer& audioPlayer = EngineMain::instance().getAudioOut().getAudioPlayer();
		audioPlayer.preloadAudio(0x5b);			// A click, like from breaking bars and trapdoors
		audioPlayer.preloadAudio(rmx::getMurmur2_64(String("dropdash_charge")));
		audioPlayer.preloadAudio(rmx::getMurmur2_64(String("dropdash_release")));
	}
#endif

	setSetting(SharedDatabase::Setting::SETTING_KNUCKLES_AND_TAILS, false);		// Not queried by scripts at all, but it can't hurt to set it to false nevertheless

	SharedDatabase::resetAchievementValues();

	if (!isInMainMenuMode())
	{
		AudioOut::instance().moveMenuMusicToIngame();	// Needed only for the data select music to continue from main menu to data select
		AudioOut::instance().resumeSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
		AudioOut::instance().resumeSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
	}

	mPlayerRecorder.reset();
	GameApp::instance().enableStillImageBlur(false);

	mTimeoutUntilDiscordRefresh = 0.0f;
}

uint32 Game::useSetting(uint32 settingId)
{
	return getSetting(settingId, false);
}

int32 Game::getAchievementValue(uint32 achievementId)
{
	SharedDatabase::Achievement* achievement = SharedDatabase::getAchievement(achievementId);
	return (nullptr == achievement) ? 0 : achievement->mValue;
}

void Game::setAchievementValue(uint32 achievementId, int32 value)
{
	SharedDatabase::Achievement* achievement = SharedDatabase::getAchievement(achievementId);
	if (nullptr != achievement)
	{
		achievement->mValue = value;
	}
}

bool Game::isAchievementComplete(uint32 achievementId)
{
	return (mPlayerProgress.mAchievements.getAchievementState(achievementId) != 0);
}

void Game::setAchievementComplete(uint32 achievementId)
{
	// Can't affect achievements in debug mode (except if dev mode is active)
	const bool hasDebugModeActive = getSetting(SharedDatabase::Setting::SETTING_DEBUG_MODE, true) != 0;
	if (hasDebugModeActive && !EngineMain::getDelegate().useDeveloperFeatures())
		return;

#if defined(PLATFORM_3DS)
	// Hundreds of rings are nothing special in there
	if (n3ds::rushmode::isRunning())
		return;
#endif

	if (mPlayerProgress.mAchievements.getAchievementState(achievementId) == 0)
	{
		mPlayerProgress.mAchievements.mAchievementStates[achievementId] = 1;
		SharedDatabase::Achievement* achievement = SharedDatabase::getAchievement(achievementId);
		if (nullptr != achievement)
		{
			GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, "Achievement complete", achievement->mName);
		}
		else
		{
			RMX_ERROR("Achievement not found", );
		}

		checkForUnlockedSecrets();
		mPlayerProgress.save();
	}
}

bool Game::isSecretUnlocked(uint32 secretId)
{
	return mPlayerProgress.mUnlocks.isSecretUnlocked(secretId);
}

void Game::setSecretUnlocked(uint32 secretId)
{
	SharedDatabase::Secret* secret = SharedDatabase::getSecret(secretId);
	RMX_CHECK(nullptr != secret, "Secret with ID " << secretId << " not found", return);

	if (!mPlayerProgress.mUnlocks.isSecretUnlocked(secretId))
	{
		mPlayerProgress.mUnlocks.setSecretUnlocked(secretId);
		const char* text = (secret->mType == SharedDatabase::Secret::SECRET_DOOMSDAY_ZONE) ? "Unlocked in Act Select" : "Found hidden secret!";
		GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::SECRET, text, secret->mName);
		mPlayerProgress.save();
	}
}

void Game::triggerRestart()
{
	mRestartTriggered = true;
}

void Game::onGamePause(uint8 canRestart)
{
	GameApp::instance().onGamePaused(canRestart != 0);
}

void Game::allowRestartInGamePause(uint8 canRestart)
{
	mAllowRestartInGamePause = (canRestart != 0);
}

void Game::onLevelStart()
{
	mRestartingTimeAttack = false;

#if defined(PLATFORM_3DS)
	if (isStartingShieldAllowed())
		mStartingShieldState = StartingShieldState::PENDING;

	// A fresh try at the act for the daily challenges; the zones reached so far choose the next challenges
	mChallengeHit = false;
	mChallengeLowOnAir = false;
	mChallengeShadowTouched = false;
	mChallengeGhostsWoken = false;
	n3ds::shadow::reset();
	n3ds::challenges::get(mPlayerProgress.mUnlocks.mFinishedZoneAct);
#endif
}

void Game::onZoneActCompleted(uint16 zoneAndAct)
{
	const uint8 bitNumber = (zoneAndAct >> 7) + (zoneAndAct & 1);
	const uint32 bitValue = (1 << bitNumber);
	const uint8 character = (mLastCharacters > 4) ? 0 : (clamp(mLastCharacters, 1, 3) - 1);		// Mods' characters count as Sonic

	mPlayerProgress.mUnlocks.mFinishedZoneAct |= bitValue;
	mPlayerProgress.mUnlocks.mFinishedZoneActByCharacter[character] |= bitValue;
	mPlayerProgress.save();

#if defined(PLATFORM_3DS)
	if (n3ds::rushmode::onActCompleted() || n3ds::secretgoal::onActCompleted() || n3ds::zonehuntshow::onActCompleted())
		return;

	// Doctor Robotnik's daily challenges: the act's time (the timer stops at the end), the rings, and whether there was a hit
	n3ds::liverace::onActCompleted((uint8)(zoneAndAct >> 8), (uint8)(zoneAndAct & 0xff));
	n3ds::challenges::get(mPlayerProgress.mUnlocks.mFinishedZoneAct);
	if (isChallengeModeActive())
	{
		EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
		n3ds::challenges::ActResult result;
		result.mZone = (uint8)(zoneAndAct >> 8);
		result.mAct = (uint8)(zoneAndAct & 0xff);
		result.mSeconds = emulatorInterface.readMemory8(0xfffffe23) * 60 + emulatorInterface.readMemory8(0xfffffe24);		// timer.minutes, timer.seconds
		result.mRings = emulatorInterface.readMemory16(0xfffffe20);		// ring_counter
		result.mWasHit = mChallengeHit;
		result.mLowOnAir = mChallengeLowOnAir;
		result.mCharacters = (uint8)emulatorInterface.readMemory16(0xffffff08);		// global.characters
		result.mShadowTouched = mChallengeShadowTouched;
		result.mGhostsWoken = mChallengeGhostsWoken;
		const bool chaosBeaten = n3ds::chaosmode::onActCompleted(result.mZone, result.mAct);
		const bool challenges = n3ds::features::isOn(n3ds::features::Feature::CHALLENGES);
		const bool goalReached = challenges && n3ds::team::onActCompleted(result);
		if (challenges && (n3ds::challenges::onActCompleted(result) || goalReached) && !chaosBeaten)		// That one's window brings its own sound
			AudioOut::instance().playAudioDirect(0x68, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
	}

	if (!isInTimeAttackMode())
	{
		n3ds::gear::onActCompleted();
		n3ds::norbert::onActCompleted();
	}

	// Outran the shadow of an ambush: a Robotnik voucher
	if (n3ds::ambush::onActCompleted())
	{
		n3ds::journal::addVouchers(1);
		n3ds::challenges::addAmbushSurvived();
	}
	mChallengeHit = false;
	mChallengeLowOnAir = false;
	mChallengeShadowTouched = false;
	mChallengeGhostsWoken = false;
#endif
}

uint16 Game::onTriggerNextZone(uint16 zoneAndAct)
{
	return zoneAndAct;
}

uint16 Game::onFadedOutLoadingZone(uint16 zoneAndAct)
{
#if defined(PLATFORM_3DS)
	n3ds::extrachars::onLoading();
	n3ds::madezone::onLoading(zoneAndAct);
	n3ds::zonehuntshow::onLoading(zoneAndAct);
#endif
	return zoneAndAct;
}

bool Game::onCharacterDied(uint8 playerIndex)
{
#if defined(PLATFORM_3DS)
	if (playerIndex == 0 && isStartingShieldAllowed())
		mStartingShieldState = StartingShieldState::WAIT_FOR_RESTART;

	// A new life is a new try against the shadow
	if (playerIndex == 0)
		mChallengeShadowTouched = false;
#endif

	// Death in time attack means level restart
	if (isInTimeAttackMode())
	{
		if (mReceivedTimeAttackFinished)
		{
			// No death allowed!
			return false;
		}

		Application::instance().getSimulation().getCodeExec().getLemonScriptRuntime().callFunctionByName("restartTimeAttack");
	}
	return true;
}

#if defined(PLATFORM_3DS)
bool Game::isStartingShieldAllowed() const
{
	// Only in a normal game or Act Select (mode is "undefined" after loading a save state), not in Time Attack, Competition, Blue Sphere
	if (mMode != Mode::NORMAL_GAME && mMode != Mode::ACT_SELECT && mMode != Mode::UNDEFINED)
		return false;
	if (n3ds::liverace::isInAct() || !n3ds::features::isOn(n3ds::features::Feature::EXTRAS))		// Not everyone has one
		return false;
	return n3ds::shop::hasStartingShield();
}

void Game::updateStartingShield()
{
	if (mStartingShieldState == StartingShieldState::NONE)
		return;
	if (!isStartingShieldAllowed())
	{
		mStartingShieldState = StartingShieldState::NONE;
		return;
	}

	EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
	const uint8 gameMode = emulatorInterface.readMemory8(0xfffff600);
	const bool levelRunning = (gameMode == 0x0c) && ((int8)emulatorInterface.readMemory8(0xfffff711) != 0);		// global.level_started
	if (mStartingShieldState == StartingShieldState::WAIT_FOR_RESTART)
	{
		// Wait until the level gets reloaded after the death
		if (!levelRunning)
			mStartingShieldState = StartingShieldState::PENDING;
		return;
	}

	// Wait until the level runs and the character is in its normal state (base state 0x02)
	if (!levelRunning || emulatorInterface.readMemory8(0xffffb000 + 0x05) != 0x02)
		return;
	mStartingShieldState = StartingShieldState::NONE;

	if (!canGiveGiftNow())
		return;

	// Only if the character doesn't have a shield already (e.g. one kept from a checkpoint)
	if (emulatorInterface.readMemory8(0xffffb000 + 0x2b) & 0x71)		// char.bonus.ALL_SHIELDS
		return;
	n3ds::shop::Data& shop = n3ds::shop::get();
	if (!giveShield(shop.mSelectedShield))
		return;

	// Only those that were really given count
	shop.mShieldUses = std::max(shop.mShieldUses - 1, 0);
	n3ds::shop::save();
	if (shop.mShieldUses == 0)
		GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::SECRET, "Your last starting shield!", "There are more of them in the 3DS menu, on the SHIELD tab.");
}

void Game::updateBonusGift()
{
	const int gift = n3ds::journal::get().mBonusReady;
	if (gift == n3ds::journal::BONUS_NONE || n3ds::rushmode::isRunning() || n3ds::secretgoal::isRunning() || n3ds::zonehuntshow::isRunning() || n3ds::pranks::isBanished() || !n3ds::features::isOn(n3ds::features::Feature::EXTRAS))		// It waits
		return;

	// Only in a normal game or Act Select, and after the starting shield (so a shield gift on top of it turns into rings)
	if (mMode != Mode::NORMAL_GAME && mMode != Mode::ACT_SELECT)
		return;
	if (mStartingShieldState != StartingShieldState::NONE)
		return;

	// Wait until the character is in a level, in its normal state (base state 0x02); not in special stages and the like
	EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
	const uint8 gameMode = emulatorInterface.readMemory8(0xfffff600);
	const bool levelRunning = (gameMode == 0x0c) && ((int8)emulatorInterface.readMemory8(0xfffff711) != 0);		// global.level_started
	if (!levelRunning || emulatorInterface.readMemory8(0xffffb000 + 0x05) != 0x02 || !canGiveGiftNow())
		return;

	// A shield, if the character doesn't have one yet - otherwise rings, so the gift is never wasted
	bool given = false;
	if (gift >= n3ds::journal::BONUS_CLASSIC_SHIELD && gift <= n3ds::journal::BONUS_BUBBLE_SHIELD && (emulatorInterface.readMemory8(0xffffb000 + 0x2b) & 0x71) == 0)
	{
		given = giveShield(gift);
		if (given)
		{
			static const uint8 SHIELD_SOUNDS[4] = { 0x3a, 0x3e, 0x41, 0x3f };		// Classic, fire, lightning, bubble
			AudioOut::instance().playAudioDirect(SHIELD_SOUNDS[gift - n3ds::journal::BONUS_CLASSIC_SHIELD], AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
		}
	}
	if (!given)
	{
		// Like the game's own "AddRings", without the extra life check (a level starts with no rings)
		const uint16 rings = emulatorInterface.readMemory16(0xfffffe20);		// ring_counter
		const uint16 totalRings = emulatorInterface.readMemory16(0xfffffec8);	// player.total_rings
		emulatorInterface.writeMemory16(0xfffffe20, (uint16)std::min(rings + n3ds::journal::BONUS_RING_COUNT, 999));
		emulatorInterface.writeMemory16(0xfffffec8, (uint16)std::min(totalRings + n3ds::journal::BONUS_RING_COUNT, 999));
		emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x01);		// hud.dirty.rings
		AudioOut::instance().playAudioDirect(0x33, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
	}
	n3ds::journal::bonusGiven();
	RMX_LOG_INFO("Bonus box: " << (given ? "a shield" : "rings") << " given at the start of the act");
}

bool Game::isChallengeModeActive() const
{
	// Not in a benchmark run: no challenge progress, and no random surprises that would make the runs differ
	if (n3ds::benchmark::isBenchmarkRun())
		return false;

	// "Undefined" after loading a save state
	return (mMode == Mode::NORMAL_GAME || mMode == Mode::ACT_SELECT || mMode == Mode::UNDEFINED);
}

void Game::updateLevelTracking()
{
	// Only while a level runs (game mode 0x0c, not the attract demo); the bonus stages count from their very start
	EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
	const uint16 zoneAct = emulatorInterface.readMemory16(0xfffffe10);
	const bool bonusStage = ((zoneAct >> 8) >= 0x13 && (zoneAct >> 8) <= 0x15);
	if (n3ds::benchmark::isBenchmarkRun())
		return;		// Sonic's steps and the challenges' tracking: not for a benchmark run
	{
		// Every ring collected, also those in special stages. A monitor has 10; more at once is something else, like a loaded save state
		const uint8 gameMode = emulatorInterface.readMemory8(0xfffff600);
		const uint16 rings = (gameMode == 0x0c) ? emulatorInterface.readMemory16(0xfffffe20) : (gameMode == 0x34) ? emulatorInterface.readMemory16(0xffffe43a) : 0;
		const bool rushing = n3ds::rushmode::isRunning();		// That brings its rings to the bank by itself, and there are no challenges in it
		if (rings > mLastRings && rings - mLastRings <= 10 && !rushing)
			n3ds::journal::addRings(rings - mLastRings);
		mLastRings = rings;
		if (rushing || n3ds::pranks::isBanished())		// What happens in there doesn't count
			return;
	}
	if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || ((int8)emulatorInterface.readMemory8(0xfffff711) == 0 && !bonusStage))		// global.level_started
	{
		mLastLightState = 0;		// A reloaded level (after losing a life) starts bright again: that's no light switch
		return;
	}

	// Running on the ground (not rolling or in the air)
	uint32 groundSubpixels = 0;
	if ((emulatorInterface.readMemory8(0xffffb000 + 0x2a) & 0x06) == 0)		// char.flags: IN_AIR, ROLLING
	{
		groundSubpixels = (uint32)std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb000 + 0x1c));		// char.groundspeed
		if (groundSubpixels != 0)
			n3ds::journal::addGameDistance(groundSubpixels);
	}

	// Hurt or died in this act, or low on air (a new act starts clean)
	const uint8 baseState = emulatorInterface.readMemory8(0xffffb000 + 0x05);		// char.base_state: 0x04 hurt, 0x06 died
	if (zoneAct != mChallengeZoneAct)
	{
		mChallengeZoneAct = zoneAct;
		mChallengeHit = false;
		mChallengeLowOnAir = false;
		mChallengeShadowTouched = false;
		mChallengeGhostsWoken = false;
	}
	// A shield may take the hit: only rings that fly away count
	const uint16 ringsNow = emulatorInterface.readMemory16(0xfffffe20);
	if (baseState == 0x06 || (baseState == 0x04 && ringsNow < mRingsBeforeHit))
		mChallengeHit = true;
	else if (baseState != 0x04)
		mRingsBeforeHit = ringsNow;
	if ((emulatorInterface.readMemory8(0xffffb000 + 0x2a) & 0x40) != 0 && emulatorInterface.readMemory8(0xffffb000 + 0x2c) < 12)		// Underwater, and char.drown_countdown below 12: the countdown music
		mChallengeLowOnAir = true;

	// Badniks destroyed: each one adds 2 to the game's chain counter, together with its points (bosses don't use it)
	const uint16 bonusCounter = emulatorInterface.readMemory16(0xfffff7d0);		// score.bonus_counter
	const uint32 score = emulatorInterface.readMemory32(0xfffffe26) * 10;		// player.score
	uint8 badniks = 0;
	if (bonusCounter > mLastBonusCounter && score > mLastScore)
		badniks = (uint8)std::min((bonusCounter - mLastBonusCounter) / 2, 10);
	mLastBonusCounter = bonusCounter;
	mLastScore = score;

	// Sandopolis 2: the game counts the ghosts it lets out as the lights go down; the light state goes from 0 (bright) to 5 (dark),
	// a step every 15 seconds, and back to 0 with a light switch
	uint8 lightsTurnedOn = 0;
	if (zoneAct == 0x0801)
	{
		if (emulatorInterface.readMemory8(0xfffffaad) != 0)
			mChallengeGhostsWoken = true;
		const uint8 lightState = emulatorInterface.readMemory8(0xfffff7c3);
		if (mLastLightState > 0 && mLastLightState <= 5 && lightState == 0)
			lightsTurnedOn = 1;
		mLastLightState = lightState;
	}
	else
	{
		mLastLightState = 0;
	}

	// Moves, from how the character's state changes
	uint8 movesUsed[(int)n3ds::challenges::Move::_NUM] = { 0 };
	{
		using Move = n3ds::challenges::Move;
		const uint8 character = emulatorInterface.readMemory8(0xffffb000 + 0x38);		// char.character: 0 Sonic, 1 Tails, 2 Knuckles
		const uint8 spindash = emulatorInterface.readMemory8(0xffffb000 + 0x3d);		// char.spindash: 0x01 charging, 0x80 Super Peel-Out
		const uint8 doubleJump = emulatorInterface.readMemory8(0xffffb000 + 0x2f);	// char.double_jump_state: 1 while the move goes on
		const uint8 dropDash = (character == 0) ? emulatorInterface.readMemory8(0xffffb000 + 0x25) : 0;	// sonic.dropdash_counter: 0x15 charged
		const bool onGround = (emulatorInterface.readMemory8(0xffffb000 + 0x2a) & 0x02) == 0;
		const int groundSpeed = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb000 + 0x1c));
		if (mLastMoveCharacter == character)
		{
			if (mLastSpindash == 0x01 && spindash == 0)
				movesUsed[(int)Move::SPINDASH] = 1;
			if (mLastSpindash == 0x80 && spindash == 0 && character == 0 && groundSpeed >= 0x600)
				movesUsed[(int)Move::PEEL_OUT] = 1;
			if (mLastDropDash == 0x15 && dropDash == 0 && onGround && groundSpeed >= 0x600)
				movesUsed[(int)Move::DROP_DASH] = 1;
			if (mLastDoubleJump == 0 && doubleJump == 1)
			{
				// Without a shield, Sonic's double jump is the insta-shield
				if (character == 0 && (emulatorInterface.readMemory8(0xffffb000 + 0x2b) & 0x71) == 0 && emulatorInterface.readMemory8(0xfffffe19) == 0)
					movesUsed[(int)Move::INSTA_SHIELD] = 1;
				else if (character == 2)
					movesUsed[(int)Move::GLIDE] = 1;
			}
		}
		mLastMoveCharacter = character;
		mLastSpindash = spindash;
		mLastDropDash = dropDash;
		mLastDoubleJump = doubleJump;
	}

	// Monitors and balloons, from the object slots: a monitor's item icon appearing, a balloon getting popped
	uint8 monitorsBroken = 0;
	uint8 balloonsPopped = 0;
	{
		const bool carnivalNight = ((zoneAct >> 8) == 0x03);
		for (int slot = 0; slot < NUM_TRACKED_OBJECT_SLOTS; ++slot)
		{
			const uint32 address = 0xffffb000 + slot * 0x4a;
			const uint32 updateAddress = emulatorInterface.readMemory32(address);
			uint8 flags = 0;
			if (updateAddress == 0x01d7ba)				// ItemEffect.BaseUpdate
				flags |= 0x01;
			else if (carnivalNight && updateAddress == 0x031754 && emulatorInterface.readMemory8(address + 0x34) != 0)		// A CNZ balloon, popped
				flags |= 0x02;
			const uint8 newFlags = flags & ~mObjectSlotFlags[slot];
			if (newFlags & 0x01)
				++monitorsBroken;
			if (newFlags & 0x02)
				++balloonsPopped;
			mObjectSlotFlags[slot] = flags;
		}
	}

	if (!isChallengeModeActive() || !n3ds::features::isOn(n3ds::features::Feature::CHALLENGES))
		return;
	n3ds::challenges::Frame frame;
	frame.mZone = (uint8)(zoneAct >> 8);
	frame.mAct = (uint8)(zoneAct & 0xff);
	frame.mRings = emulatorInterface.readMemory16(0xfffffe20);		// ring_counter
	frame.mGroundSubpixels = groundSubpixels;
	frame.mLives = emulatorInterface.readMemory8(0xfffffe12);		// lives_counter
	frame.mScore = score;
	frame.mShields = emulatorInterface.readMemory8(0xffffb000 + 0x2b) & 0x70;		// char.bonus: fire, lightning, bubble
	frame.mBadniksDestroyed = badniks;
	frame.mMonitorsBroken = monitorsBroken;
	frame.mBalloonsPopped = balloonsPopped;
	frame.mLightsTurnedOn = lightsTurnedOn;
	for (int k = 0; k < (int)n3ds::challenges::Move::_NUM; ++k)
		frame.mMovesUsed[k] = movesUsed[k];
	frame.mSuper = (emulatorInterface.readMemory8(0xfffffe19) != 0 || emulatorInterface.readMemory8(0xfffff667) != 0);		// super.active, super.active.tails
	frame.mEmeralds = std::max(emulatorInterface.readMemory8(0xffffffb0), emulatorInterface.readMemory8(0xffffffb1));	// global.chaos_emeralds, global.super_emeralds
	const bool goalReached = n3ds::team::onFrame(frame);
	if (n3ds::challenges::onFrame(frame) || goalReached)
		AudioOut::instance().playAudioDirect(0x68, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
}

bool Game::canGiveGiftNow() const
{
	// Same rules as the game's own "RestoreShield": no shields in the outro, in special / bonus stages or in Competition Mode
	EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
	const uint16 zoneAct = emulatorInterface.readMemory16(0xfffffe10);
	return !(zoneAct == 0x0d01 || (zoneAct >> 8) >= 0x0e || emulatorInterface.readMemory8(0xfffffe48) != 0 || emulatorInterface.readMemory16(0xffffffe8) != 0);
}

bool Game::giveShield(int shield)
{
	EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
	uint32 updateRoutine = 0;
	switch (shield)
	{
		case n3ds::shop::SHIELD_FIRE:		updateRoutine = 0x0195a6;  break;	// FireShield.Init
		case n3ds::shop::SHIELD_LIGHTNING:	updateRoutine = 0x0196c2;  break;	// LightningShield.Init
		case n3ds::shop::SHIELD_BUBBLE:		updateRoutine = 0x0198be;  break;	// BubbleShield.Init
		case n3ds::shop::SHIELD_CLASSIC:
			// The classic shield needs the "Shield Types" setting to include it (like in the game's "RestoreShield")
			if (getSetting(SharedDatabase::Setting::SETTING_SHIELD_TYPES, false) == 1)
				return false;
			updateRoutine = 0x0194ce;	// InstaShield.Init, which also serves as the classic shield
			break;
		default:
			return false;
	}

	// Like the game's own "RestoreShield": set the flags and start the shield object in the shield slot
	const uint32 bonusAddress = 0xffffb000 + 0x2b;
	const uint8 bonus = emulatorInterface.readMemory8(bonusAddress);
	emulatorInterface.writeMemory8(bonusAddress, (uint8)((bonus & ~0x71) | 0x01 | n3ds::shop::getShieldFlags(shield)));
	emulatorInterface.writeMemory32(0xffffcce8, updateRoutine);
	emulatorInterface.writeMemory16(0xffffcce8 + 0x42, 0xb000);
	return true;
}
#endif

void Game::returnToMainMenu()
{
	mReturnToMenuTriggered = true;

	// Do not restart data select music
	if (AudioOut::instance().isPlayingSfxId(0x2f))
	{
		AudioOut::instance().moveIngameMusicToMenu();
	}
	else
	{
		// Do a quick fade-out of the music (especially for transition from Blue Sphere mode and Competition Mode)
		AudioOut::instance().fadeOutChannel(0, 0.15f);
	}

	mTimeoutUntilDiscordRefresh = 0.0f;
}

void Game::openOptionsMenu()
{
	GameApp::instance().openOptionsMenuInGame();
}

bool Game::onTimeAttackFinish()
{
	if (!isInTimeAttackMode() || mReceivedTimeAttackFinished)
		return false;

	mReceivedTimeAttackFinished = true;
	return true;
}

void Game::changePlanePatternRectAtex(uint16 px, uint16 py, uint16 width, uint16 height, uint8 planeIndex, uint8 atex)
{
	s3air::changePlanePatternRectAtex(*mEmulatorInterface, px, py, width, height, planeIndex, atex);
}

void Game::setupBlueSpheresGroundSprites()
{
	mBlueSpheresRendering.createSprites(VideoOut::instance().getScreenSize());
}

void Game::writeBlueSpheresData(uint32 targetAddress, uint32 sourceAddress, uint16 px, uint16 py, uint8 rotation)
{
	mBlueSpheresRendering.writeVisibleSpheresData(targetAddress, sourceAddress, px, py, rotation, *mEmulatorInterface);
}

void Game::startSkippableCutscene()
{
	mSkippableCutsceneFrames = 5 * 60 * 60;		// Limit cutscene length to five minutes
}

void Game::endSkippableCutscene()
{
	mSkippableCutsceneFrames = 0;
	mButtonYPressedDuringSkippableCutscene = false;

	// Back to normal
	Simulation& simulation = Application::instance().getSimulation();
	if (simulation.getSpeed() == CUTSCENE_SKIPPING_SPEED)
		simulation.setSpeed(simulation.getDefaultSpeed());

	GameApp::instance().showSkippableCutsceneWindow(false);
}

bool Game::isInSkippableCutscene()
{
	return mSkippableCutsceneFrames > 0;
}
