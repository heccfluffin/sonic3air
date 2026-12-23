/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "sonic3air/menu/TimeAttackMenu.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/MenuBackground.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/Game.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/SharedDatabase.h"
#include "sonic3air/data/TimeAttackData.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/EngineMain.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/simulation/Simulation.h"

#if defined(PLATFORM_3DS)
	#include "sonic3air/data/N3DSFriendGhosts.h"
	#include "sonic3air/menu/N3DSNearbyOverlay.h"
	#include "oxygen/platform/3ds/N3DSJournal.h"
	#include "oxygen/platform/3ds/N3DSNearby.h"
	#include "oxygen/platform/3ds/N3DSProfile.h"
#endif


namespace
{
	enum class CharacterOption
	{
		// Do not make changes here
		SONIC_CLASSIC	 = 0x10,
		SONIC_MAXCONTROL = 0x11,
		TAILS			 = 0x20,
		KNUCKLES		 = 0x30
	};
}


TimeAttackMenu::TimeAttackMenu(MenuBackground& menuBackground) :
	mMenuBackground(&menuBackground)
{
	// Build up menu structure
	{
		mMenuEntries.reserve(5);

		mZoneEntry = &mMenuEntries.addEntry();
		mActEntry = &mMenuEntries.addEntry();
		const auto& zones = SharedDatabase::getAllZones();
		for (size_t zoneIndex = 0; zoneIndex < zones.size(); ++zoneIndex)
		{
			const SharedDatabase::Zone& zone = zones[zoneIndex];
			const int acts = zone.mActsTimeAttack;
			if (acts > 0)
			{
				uint16 zoneId = zone.mInternalIndex << 8;
				mZoneEntry->addOption(zone.mDisplayName, zoneId);
				if (acts == 2)
				{
					mActEntry->addOption("Act 1", zoneId);
					mActEntry->addOption("Act 2", zoneId + 1);
				}
				else
				{
					mActEntry->addOption("Single Act", zoneId);
				}
			}
		}

		mCharacterEntry = &mMenuEntries.addEntry();
		mCharacterEntry->addOption("Sonic",    (uint32)CharacterOption::SONIC_CLASSIC);
		mCharacterEntry->addOption("Sonic - Max Control", (uint32)CharacterOption::SONIC_MAXCONTROL);
		mCharacterEntry->addOption("Tails",    (uint32)CharacterOption::TAILS);
		mCharacterEntry->addOption("Knuckles", (uint32)CharacterOption::KNUCKLES);

	#if defined(PLATFORM_3DS)
		mMenuEntries.addEntry("Swap Ghosts", 0x20);
	#endif
		mMenuEntries.addEntry("Back", 0x10);
	}

	// Set defaults
	mMenuEntries.mSelectedEntryIndex = 0;
	mZoneEntry->mSelectedIndex = 0;
	mCharacterEntry->mSelectedIndex = 0;
}

TimeAttackMenu::~TimeAttackMenu()
{
}

GameMenuBase::BaseState TimeAttackMenu::getBaseState() const
{
	switch (mState)
	{
		case State::APPEAR:		   return BaseState::FADE_IN;
		case State::SHOW:		   return BaseState::SHOW;
		case State::FADE_TO_MENU:  return BaseState::FADE_OUT;
		case State::FADE_TO_GAME:  return BaseState::FADE_OUT;
		default:				   return BaseState::INACTIVE;
	}
}

void TimeAttackMenu::setBaseState(BaseState baseState)
{
	switch (baseState)
	{
		case BaseState::INACTIVE: mState = State::INACTIVE;  break;
		case BaseState::FADE_IN:  mState = State::APPEAR;  break;
		case BaseState::SHOW:	  mState = State::SHOW;  break;
		case BaseState::FADE_OUT: mState = State::FADE_TO_MENU;  break;
	}
}

void TimeAttackMenu::onFadeIn()
{
	mState = State::APPEAR;

	mMenuBackground->showPreview(true);
	mMenuBackground->startTransition(MenuBackground::Target::LIGHT);

	// Reset this
	mBestTimesForCharacters = 0xff;
	mBestTimesForZoneAct = 0xffff;

	AudioOut::instance().stopSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);

	// Play "Data Select" music inside this menu
	AudioOut::instance().setMenuMusic(0x2f);
}

bool TimeAttackMenu::canBeRemoved()
{
	return (mState == State::INACTIVE && mVisibility <= 0.0f);
}

void TimeAttackMenu::initialize()
{
	// Update Max Control unlocking
	GameMenuEntry::Option* option = mCharacterEntry->getOptionByValue((uint32)CharacterOption::SONIC_MAXCONTROL);
	RMX_CHECK(nullptr != option, "Option for Max Control not found", );
	if (nullptr != option)
	{
		option->mVisible = PlayerProgress::instance().mUnlocks.isSecretUnlocked(SharedDatabase::Secret::SECRET_SUPER_PEELOUT);
	}
}

void TimeAttackMenu::deinitialize()
{
}

void TimeAttackMenu::keyboard(const rmx::KeyboardEvent& ev)
{
}

void TimeAttackMenu::update(float timeElapsed)
{
	GameMenuBase::update(timeElapsed);

#if defined(PLATFORM_3DS)
	if (mGhostSwapActive)
	{
		const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
		updateGhostSwap(keys.Start.justPressed() || keys.A.justPressed() || keys.X.justPressed(), keys.Back.justPressed() || keys.B.justPressed());
	}
	else
#endif
	// Don't react to input during transitions
	if (mState == State::SHOW)
	{
		// Update menu entries
		const GameMenuEntries::UpdateResult result = mMenuEntries.update();
		if (result != GameMenuEntries::UpdateResult::NONE)
		{
			playMenuSound(0x5b);

			if (result == GameMenuEntries::UpdateResult::OPTION_CHANGED)
			{
				if (mMenuEntries.mSelectedEntryIndex == 1)	// Act entry was changed
				{
					mPreferredAct = mActEntry->selected().mValue % 2;
					mZoneEntry->setSelectedIndexByValue(mActEntry->selected().mValue & 0xff00);
				}
				else	// Zone entry was changed
				{
					mActEntry->setSelectedIndexByValue(mZoneEntry->selected().mValue + mPreferredAct);
				}
			}
		}

		if (!FTX::keyState(SDLK_LALT) && !FTX::keyState(SDLK_RALT))
		{
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const uint32 selectedData = mMenuEntries.selected().mData;

			if (keys.Start.justPressed() || keys.A.justPressed() || keys.X.justPressed())
			{
				if (selectedData == 0x10)
				{
					backToMainMenu();
				}
			#if defined(PLATFORM_3DS)
				else if (selectedData == 0x20)
				{
					startGhostSwap();
				}
			#endif
				else
				{
					triggerStartGame();
				}
			}
			else if (keys.B.justPressed())
			{
				backToMainMenu();
			}
		}
	}

	const uint16 zoneAndAct = (uint16)mActEntry->selected().mValue;
	mMenuBackground->setPreviewZoneAndAct(zoneAndAct >> 8, zoneAndAct % 2);

	if (mBestTimesForZoneAct != mActEntry->selected().mValue || mBestTimesForCharacters != mCharacterEntry->selected().mValue)
	{
		mBestTimesForZoneAct = mActEntry->selected().mValue;
		mBestTimesForCharacters = mCharacterEntry->selected().mValue;

		// Get entries from the time attack table
		TimeAttackData::Table* timeAttackTable = TimeAttackData::getTable(mBestTimesForZoneAct, mBestTimesForCharacters);
		if (nullptr == timeAttackTable)
		{
			std::wstring recBaseFilename;
			const std::wstring recordingsDir = TimeAttackData::getSavePath(mBestTimesForZoneAct, mBestTimesForCharacters, &recBaseFilename);

			if (!recordingsDir.empty())
			{
				timeAttackTable = &TimeAttackData::loadTable(mBestTimesForZoneAct, mBestTimesForCharacters, recordingsDir + L"/records.json");
			}
		}

		mBestTimes.clear();
		if (nullptr != timeAttackTable)
		{
			mBestTimes.reserve(timeAttackTable->mEntries.size());
			for (auto& entry : timeAttackTable->mEntries)
			{
				mBestTimes.emplace_back(TimeAttackData::getTimeString(entry.mTime, 1));
			}
		}

	#if defined(PLATFORM_3DS)
		mFriendTimes.clear();
		const std::wstring directory = TimeAttackData::getSavePath(mBestTimesForZoneAct, mBestTimesForCharacters);
		if (!directory.empty())
		{
			for (const n3ds::friendghosts::Entry& entry : n3ds::friendghosts::getEntries(directory))
				mFriendTimes.emplace_back(entry.mName, TimeAttackData::getTimeString(entry.mTime, 1));
		}
	#endif
	}

	if (mState == State::APPEAR)
	{
		if (updateFadeIn(timeElapsed * 6.0f))
		{
			mState = State::SHOW;
		}
	}
	else if (mState > State::SHOW)
	{
		if (updateFadeOut(timeElapsed * 6.0f))
		{
			if (mState == State::FADE_TO_GAME)
			{
				startGame();
			}
			mState = State::INACTIVE;
		}
	}
}

void TimeAttackMenu::render()
{
	GuiBase::render();

	Drawer& drawer = EngineMain::instance().getDrawer();

	int anchorX = 200;
	float alpha = 1.0f;
	if (mState != State::SHOW && mState != State::FADE_TO_GAME)
	{
		anchorX += roundToInt((1.0f - mVisibility) * 200.0f);
		alpha = mVisibility;
	}

	// Title text
	drawer.printText(global::mSonicFontC, Recti(anchorX, 4, 0, 18), "TIME ATTACK", 5, Color(1.0f, 1.0f, 1.0f, alpha));

	// Menu entries
#if defined(PLATFORM_3DS)
	const int positionY[] = { 116, 138, 160, 182, 208 };
#else
	const int positionY[] = { 116, 138, 160, 198 };
#endif
	for (size_t line = 0; line < mMenuEntries.size(); ++line)
	{
		const auto& entry = mMenuEntries[line];
		const std::string& text = entry.mOptions.empty() ? entry.mText : entry.mOptions[entry.mSelectedIndex].mText;
		const bool canGoLeft  = entry.mOptions.empty() ? false : (entry.mSelectedIndex > 0);
		const bool canGoRight = entry.mOptions.empty() ? false : (entry.mSelectedIndex < entry.mOptions.size() - 1);

		const int py = positionY[line];
		const bool isSelected = ((int)line == mMenuEntries.mSelectedEntryIndex);
		const Color color = (isSelected) ? Color(1.0f, 1.0f, 0.0f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha * 0.9f);

		int arrowAnimOffset = 0;
		if (isSelected)
		{
			arrowAnimOffset = (int)std::fmod(FTX::getTime() * 6.0f, 6.0f);
			arrowAnimOffset = (arrowAnimOffset > 3) ? (6 - arrowAnimOffset) : arrowAnimOffset;
		}

		int px = 200;
		if (mState != State::SHOW && mState != State::FADE_TO_GAME)
		{
			const int lineOffset = (mState < State::SHOW) ? (int)(mMenuEntries.size() - 1 - line) : (int)line;
			px = 200 + roundToInt(saturate(1.0f - alpha - lineOffset * 0.15f) * 200.0f);
		}

		if (canGoLeft)
			drawer.printText(global::mOxyfontRegular, Recti(px - 145 - arrowAnimOffset, py, 10, 10), "<", 5, color);
		if (canGoRight)
			drawer.printText(global::mOxyfontRegular, Recti(px + 15 + arrowAnimOffset, py, 10, 10), ">", 5, color);

		drawer.printText(global::mOxyfontRegular, Recti(px - 160, py, 200, 10), text, 5, color);
	}

#if defined(PLATFORM_3DS)
	const int timesY = 112, timesHeight = 14;		// Closer together, for the friends' times below
#else
	const int timesY = 118, timesHeight = 18;
#endif
	for (int i = 0; i < 5; ++i)
	{
		Recti rect(anchorX + 90, timesY + i * timesHeight, 80, 18);
		if (i < (int)mBestTimes.size())
			drawer.printText(global::mOxyfontRegular, rect, mBestTimes[i], 5, Color(1.0f, 1.0f, 1.0f, alpha));
		else
			drawer.printText(global::mOxyfontRegular, rect, "-' --\" --", 5, Color(0.9f, 0.9f, 0.9f, alpha));
	}

#if defined(PLATFORM_3DS)
	// Friends' ghosts for this act and character, to race against
	for (int i = 0; i < (int)mFriendTimes.size(); ++i)
	{
		const Color color(0.6f, 0.9f, 1.0f, alpha);
		drawer.printText(global::mOxyfontTiny, Recti(anchorX + 90, 188 + i * 11, 80, 10), mFriendTimes[i].first + "  " + mFriendTimes[i].second, 5, color);
	}
	if (mGhostSwapActive)
		renderGhostSwap();
#endif

	drawer.performRendering();
}


void TimeAttackMenu::triggerStartGame()
{
	playMenuSound(0xaf);
	GameApp::instance().getGameView().startFadingOut();
	mState = State::FADE_TO_GAME;
}

void TimeAttackMenu::startGame()
{
	// Init simulation
	const uint8 characters = clamp(mCharacterEntry->selected().mValue >> 4, 1, 3);
	Game::instance().startIntoLevel(Game::Mode::TIME_ATTACK, mCharacterEntry->selected().mValue, mActEntry->selected().mValue, characters);
	GameApp::instance().onStartGame();
	mMenuBackground->setGameStartedMenu();

	mMenuEntries.mSelectedEntryIndex = 0;
}

void TimeAttackMenu::backToMainMenu()
{
	playMenuSound(0xad);
	mMenuBackground->openMainMenu();
	mState = State::FADE_TO_MENU;
}

#if defined(PLATFORM_3DS)
void TimeAttackMenu::startGhostSwap()
{
	// The best run in the act and with the character selected goes to the friend; what comes back may be from any act
	const n3ds::ghostswap::Ghost ghost = n3ds::friendghosts::getOwnGhost((uint16)mActEntry->selected().mValue, (uint8)mCharacterEntry->selected().mValue, n3ds::profile::getNickname());
	mGhostSwapSentOwn = !ghost.mRecording.empty();

	n3ds::nearby::Request request;
	request.mKind = n3ds::nearby::Kind::GHOST;
	request.mMyId = n3ds::journal::getSwapId();
	request.mMyName = n3ds::profile::getNickname();
	request.mBlob = n3ds::ghostswap::encode(ghost);
	n3ds::nearby::start(request);

	playMenuSound(0x63);
	mGhostSwapActive = true;
	mGhostSwapHandled = false;
	n3dsoverlay::begin();
}

void TimeAttackMenu::updateGhostSwap(bool accept, bool back)
{
	const n3ds::nearby::Status status = n3ds::nearby::getStatus();
	if (status.mPhase != n3ds::nearby::Phase::DONE && back)
	{
		n3ds::nearby::stop();
		playMenuSound(0xad);
		mGhostSwapActive = false;
		return;
	}
	if (!mGhostSwapHandled)
	{
		const bool showResult = n3dsoverlay::update(status) || (status.mPhase == n3ds::nearby::Phase::DONE && (accept || back));		// A or B skips the rest of the animation
		if (n3dsoverlay::takeFoundNotice())
			playMenuSound(0x33);		// Ring
		if (!showResult)
			return;
		accept = back = false;

		mGhostSwapHandled = true;
		mGhostSwapSuccess = false;
		mGhostSwapHeadline.clear();
		mGhostSwapText = status.mMessage;
		if (status.mSuccess)
		{
			n3ds::ghostswap::Ghost ghost;
			if (!n3ds::ghostswap::decode(n3ds::nearby::getReceived(), ghost))
			{
				mGhostSwapText = "What came in isn't a ghost this version understands. Do you both have the same version of the game?";
			}
			else if (ghost.mRecording.empty())
			{
				mGhostSwapHeadline = "Swapped with " + ghost.mPlayerName + "!";
				mGhostSwapText = ghost.mPlayerName + " has no time to share for the act and character chosen there" + (mGhostSwapSentOwn ? ", but got your ghost." : ", and neither do you here. Set one first!");
			}
			else
			{
				const n3ds::friendghosts::AddResult result = n3ds::friendghosts::addGhost(status.mPartnerId, ghost);
				if (result == n3ds::friendghosts::AddResult::FAILED)
				{
					mGhostSwapText = ghost.mPlayerName + "'s ghost couldn't be saved.";
				}
				else
				{
					// Show it in the menu: its act and character get selected
					mGhostSwapSuccess = true;
					mActEntry->setSelectedIndexByValue(ghost.mZoneAndAct);
					mZoneEntry->setSelectedIndexByValue(ghost.mZoneAndAct & 0xff00);
					mPreferredAct = ghost.mZoneAndAct % 2;
					const GameMenuEntry::Option* option = mCharacterEntry->getOptionByValue(ghost.mCategory);
					const bool selectable = (nullptr != option && option->mVisible);
					if (selectable)
						mCharacterEntry->setSelectedIndexByValue(ghost.mCategory);
					mBestTimesForZoneAct = 0xffff;		// Read again

					const SharedDatabase::Zone* zone = SharedDatabase::getZoneByInternalIndex(ghost.mZoneAndAct >> 8);
					std::string act = zone->mDisplayName;
					if (zone->mActsTimeAttack > 1)
						act += (ghost.mZoneAndAct & 1) ? " Act 2" : " Act 1";
					const std::string character = (ghost.mCategory == 0x10) ? "Sonic" : (ghost.mCategory == 0x11) ? "Sonic - Max Control" : (ghost.mCategory == 0x20) ? "Tails" : "Knuckles";
					mGhostSwapHeadline = "You got " + ghost.mPlayerName + "'s ghost!";
					mGhostSwapText = act + " with " + character + ", in " + TimeAttackData::getTimeString(ghost.mFrames, 1) + ". ";
					if (result == n3ds::friendghosts::AddResult::FASTER_ONE_KEPT)
						mGhostSwapText = act + " with " + character + " - but the one you have from " + ghost.mPlayerName + " is at least as fast, so that one stays. ";
					else if (!selectable)
						mGhostSwapText += "You need to unlock Max Control to race it. ";
					else
						mGhostSwapText += "Race it whenever you play this act in Time Attack. ";
					if (!mGhostSwapSentOwn)
						mGhostSwapText += "You had no time to share this time.";
				}
			}
		}
		playMenuSound(mGhostSwapSuccess ? 0xb8 : 0xad);
	}
	if (accept || back)
	{
		playMenuSound(0xad);
		mGhostSwapActive = false;
	}
}

void TimeAttackMenu::renderGhostSwap()
{
	Drawer& drawer = EngineMain::instance().getDrawer();
	const n3ds::nearby::Status status = n3ds::nearby::getStatus();
	n3dsoverlay::drawBox(drawer, "SWAP GHOSTS", 1.0f);
	if (!mGhostSwapHandled)
		n3dsoverlay::drawSearching(drawer, status, mGhostSwapSentOwn ? "Both of you: Time Attack, Swap Ghosts, A." : "You have no time here to share, but can still get one.", 1.0f);
	else
		n3dsoverlay::drawResult(drawer, mGhostSwapHeadline, mGhostSwapText, mGhostSwapSuccess, 1.0f);
}
#endif
