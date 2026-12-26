/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "sonic3air/menu/MainMenu.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/MenuBackground.h"
#include "sonic3air/menu/N3DSPinnedChallenge.h"
#include "sonic3air/menu/N3DSUpdateScreen.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/SharedDatabase.h"
#include "sonic3air/ConfigurationImpl.h"
#include "sonic3air/Game.h"
#include "sonic3air/version.inc"

#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
	#include "oxygen/platform/3ds/N3DSFriends.h"
	#include "oxygen/platform/3ds/N3DSUpdater.h"
	#include "oxygen/platform/3ds/N3DSWhatsNew.h"
	#include "oxygen/platform/3ds/N3DSShop.h"
#endif
#include "oxygen/application/Application.h"
#include "oxygen/application/EngineMain.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/modding/ModManager.h"
#include "oxygen/helper/Utils.h"


namespace mainmenu
{
	enum Entry
	{
		NORMAL_GAME	= 0x01,
		ACT_SELECT	= 0x02,
		TIME_ATTACK	= 0x03,
		OPTIONS		= 0x10,
		EXTRAS		= 0x11,
		MODS		= 0x12,
		MENU_3DS	= 0x13,		// 3DS only: Play Coin shop
		EXIT		= 0xff
	};
}


MainMenu::MainMenu(MenuBackground& menuBackground) :
	mMenuBackground(&menuBackground)
{
	buildMenuEntries();
}

void MainMenu::buildMenuEntries()
{
	// Build up menu structure
	{
		mMenuEntries.clear();
		mMenuEntries.reserve(8);
		mMenuEntries.addEntry("NORMAL GAME", mainmenu::NORMAL_GAME);
		mMenuEntries.addEntry("ACT SELECT",  mainmenu::ACT_SELECT);
		mMenuEntries.addEntry("TIME ATTACK", mainmenu::TIME_ATTACK);
		mMenuEntries.addEntry("OPTIONS",	 mainmenu::OPTIONS);
		mMenuEntries.addEntry("EXTRAS",		 mainmenu::EXTRAS);
		mMenuEntries.addEntry("MODS",		 mainmenu::MODS);

	#if defined(PLATFORM_3DS)
		// Can be hidden in the options
		mShowing3DSMenu = n3ds::shop::get().mShowMenu && n3ds::features::isOn(n3ds::features::Feature::EXTRAS);
		if (mShowing3DSMenu)
			mMenuEntries.addEntry("3DS",	 mainmenu::MENU_3DS);
	#endif

	#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_IOS) && !defined(PLATFORM_WEB)
		mMenuEntries.addEntry("EXIT",		 mainmenu::EXIT);
	#endif
	}

	// Set defaults
	mMenuEntries.mSelectedEntryIndex = 0;
}

MainMenu::~MainMenu()
{
}

GameMenuBase::BaseState MainMenu::getBaseState() const
{
	switch (mState)
	{
		case State::APPEAR:				 return BaseState::FADE_IN;
		case State::SHOW:				 return BaseState::SHOW;
		case State::FADE_TO_TITLESCREEN: return BaseState::FADE_OUT;
		case State::FADE_TO_DATASELECT:	 return BaseState::FADE_OUT;
		case State::FADE_TO_SUBMENU:	 return BaseState::FADE_OUT;
		default:						 return BaseState::INACTIVE;
	}
}

void MainMenu::setBaseState(BaseState baseState)
{
	switch (baseState)
	{
		case BaseState::INACTIVE: mState = State::INACTIVE;  break;
		case BaseState::FADE_IN:  mState = State::APPEAR;  break;
		case BaseState::SHOW:	  mState = State::SHOW;  break;
		case BaseState::FADE_OUT: mState = State::FADE_TO_EXIT;  break;
	}
}

void MainMenu::onFadeIn()
{
	mState = State::APPEAR;

#if defined(PLATFORM_3DS)
	// The "3DS" entry may have been switched on or off in the options
	if (mShowing3DSMenu != (n3ds::shop::get().mShowMenu && n3ds::features::isOn(n3ds::features::Feature::EXTRAS)))
	{
		const uint32 selectedData = mMenuEntries.selected().mData;
		buildMenuEntries();
		mMenuEntries.mSelectedEntryIndex = 0;
		for (size_t i = 0; i < mMenuEntries.size(); ++i)
		{
			if (mMenuEntries[i].mData == selectedData)
				mMenuEntries.mSelectedEntryIndex = (int)i;
		}
	}
#endif

	mMenuBackground->showPreview(false);
	mMenuBackground->startTransition(MenuBackground::Target::SPLIT);

	AudioOut::instance().stopSoundContext(AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);

	// Play "Data Select" music inside this menu
	AudioOut::instance().setMenuMusic(0x2f);

	for (size_t i = 0; i < mMenuEntries.size(); ++i)
	{
		mMenuEntries[i].mAnimation.mVisibility = ((int)i == mMenuEntries.mSelectedEntryIndex) ? 1.0f : 0.0f;
	}

	// Check for unlocked secrets (needed when new game versions added secrets or reduced requirements)
	Game::instance().checkForUnlockedSecrets();
}

bool MainMenu::canBeRemoved()
{
	return (mState == State::INACTIVE && mVisibility <= 0.0f);
}

void MainMenu::initialize()
{
}

void MainMenu::deinitialize()
{
}

void MainMenu::keyboard(const rmx::KeyboardEvent& ev)
{
}

void MainMenu::update(float timeElapsed)
{
#if defined(PLATFORM_3DS)
	if (n3ds::updatescreen::isOpen())
	{
		n3ds::updatescreen::update(timeElapsed);
		return;
	}
	const bool hasUpdate = n3ds::updater::isAvailable() && n3ds::features::isOn(n3ds::features::Feature::UPDATE_CHECK);
	mUpdateCard += clamp((hasUpdate ? 1.0f : 0.0f) - mUpdateCard, -timeElapsed * 4.0f, timeElapsed * 4.0f);
#endif

	GameMenuBase::update(timeElapsed);

	// Don't react to input during transitions
	if (mState == State::SHOW)
	{
		// Update menu entries
		const GameMenuEntries::UpdateResult result = mMenuEntries.update();
		if (result != GameMenuEntries::UpdateResult::NONE)
		{
			playMenuSound(0x5b);
		}

		if (!FTX::keyState(SDLK_LALT) && !FTX::keyState(SDLK_RALT))
		{
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const uint32 selectedData = mMenuEntries.selected().mData;

			if (keys.Start.justPressed() || keys.A.justPressed() || keys.X.justPressed())
			{
				switch (selectedData)
				{
					case mainmenu::NORMAL_GAME:
						triggerStartNormalGame();
						break;

					case mainmenu::ACT_SELECT:
						triggerStartActSelect();
						break;

					case mainmenu::TIME_ATTACK:
						openTimeAttack();
						break;

					case mainmenu::OPTIONS:
						openOptions();
						break;

					case mainmenu::EXTRAS:
						openExtras();
						break;

					case mainmenu::MODS:
						openMods();
						break;

				#if defined(PLATFORM_3DS)
					case mainmenu::MENU_3DS:
						open3DSMenu();
						break;
				#endif

					case mainmenu::EXIT:
						exitGame();
						break;
				}
			}
			else if (keys.B.justPressed() || keys.Back.justPressed())
			{
				mState = State::FADE_TO_TITLESCREEN;
				GameApp::instance().getGameView().startFadingOut();
			}
		#if defined(PLATFORM_3DS)
			else if (hasUpdate && keys.Y.justPressed())
			{
				n3ds::updatescreen::open();
			}
		#endif
		}
	}

	// Update animation
	{
		const float maxStep = timeElapsed * 10.0f;
		for (size_t i = 0; i < mMenuEntries.size(); ++i)
		{
			const float target = ((int)i == mMenuEntries.mSelectedEntryIndex) ? 1.0f : 0.0f;
			mMenuEntries[i].mAnimation.mVisibility += clamp(target - mMenuEntries[i].mAnimation.mVisibility, -maxStep, maxStep);
		}
	}

	if (mState == State::APPEAR)
	{
		if (updateFadeIn(timeElapsed * 4.0f))
		{
			mState = State::SHOW;
		}
	}
	else if (mState > State::SHOW)
	{
		if (updateFadeOut(timeElapsed * 4.0f))
		{
			switch (mState)
			{
				case State::FADE_TO_TITLESCREEN:
					mMenuBackground->setGameStartedMenu();
					GameApp::instance().openTitleScreen();
					break;

				case State::FADE_TO_DATASELECT:
					startNormalGame();
					break;

				case State::FADE_TO_ACTSELECT:
					openActSelectMenu();
					break;

				case State::FADE_TO_EXIT:
					FTX::System->quit();
					break;

				default:
					break;
			}
			mState = State::INACTIVE;
		}
	}
}

void MainMenu::render()
{
	GuiBase::render();

	Drawer& drawer = EngineMain::instance().getDrawer();

	const int positionYDefault[] = { 31, 58, 85,  125, 146, 167,  195 };
	const int positionYWith3DS[] = { 31, 58, 85,  125, 144, 163, 182,  206 };		// 3DS: one more entry
	const int* positionY = (mMenuEntries.size() > 7) ? positionYWith3DS : positionYDefault;
	for (size_t line = 0; line < mMenuEntries.size() && line < 8; ++line)
	{
		bool isMainEntry = (line < 3);

		const auto& entry = mMenuEntries[line];
		const std::string& text = entry.mOptions.empty() ? entry.mText : entry.mOptions[entry.mSelectedIndex].mText;

		const int lineOffset = (mState < State::SHOW) ? (int)(mMenuEntries.size() - 1 - line) : (int)line;
		const int px = (isMainEntry ? 218 : 232) + roundToInt(saturate(1.0f - mVisibility - lineOffset * 0.1f) * 200.0f - mMenuEntries[line].mAnimation.mVisibility * 10.0f);
		const int py = positionY[line];
		const bool isSelected = ((int)line == mMenuEntries.mSelectedEntryIndex);
		const bool isSelectable = entry.isFullyInteractable();
		const Color colorBG = isSelectable ? (isSelected ? Color(1.0f, 1.0f, 0.5f, mVisibility) : Color(0.5f, 0.75f, 1.0f, mVisibility)) : Color(0.4f, 0.4f, 0.4f, mVisibility * 0.25f);
		const Color color   = isSelectable ? (isSelected ? Color(1.0f, 1.0f, 0.0f, mVisibility) : Color(1.0f, 1.0f, 1.0f, mVisibility)) : Color(0.4f, 0.4f, 0.4f, mVisibility * 0.75f);

		const int underlineOffset = isMainEntry ? 15 : 9;
		drawer.drawRect(Recti(px-6, py+underlineOffset+1, 250, 3), Color(0.0f, 0.0f, 0.0f, colorBG.a * mVisibility));	// Squared alpha for the shadow is intentional
		drawer.drawRect(Recti(px-7, py+underlineOffset, 250, 3), colorBG);

		if (isMainEntry)
		{
			drawer.printText(global::mSonicFontC, Recti(px, py, 200, 18), text, 4, color);
		}
		else
		{
			DrawerPrintOptions printOptions;
			printOptions.mAlignment = 4;
			printOptions.mTintColor = color;
			printOptions.mSpacing = 1;
			drawer.printText(global::mOxyfontRegular, Recti(px, py, 200, 10), text, printOptions);
		}
	}

#if defined(PLATFORM_3DS)
	// The daily challenge pinned in the 3DS menu, if there is one
	const int pinnedCardHeight = n3ds::pinnedchallenge::getCardHeight();
	const bool pinnedCard = (pinnedCardHeight > 0);
	const int pinnedCardTop = (int)mRect.height - pinnedCardHeight;

	// Just updated: a little card in the water on the left (above the pinned challenge, if there is one), until What's New was opened.
	// Or there's a new build to get
	//  -> In the style of the 3DS menu's cards (A.I.R.'s achievement frames): a framed picture box on the left, and a dark band
	//     with a slanted end; the box says "NEW", with sparkles twinkling around it
	const bool hasUpdate = (mUpdateCard > 0.0f);
	if (hasUpdate || (n3ds::whatsnew::isUpdatedThisSession() && n3ds::features::isOn(n3ds::features::Feature::UPDATE_NOTICE)))
	{
		const float visibility = hasUpdate ? std::min(mVisibility, mUpdateCard) : mVisibility;
		const float alpha = visibility;
		const int height = 34;
		const int boxWidth = 34;
		String build(n3ds::whatsnew::getShortBuildName());
		build.upperCase();
		const std::string title = hasUpdate ? ("BUILD " + std::to_string(n3ds::updater::getInfo().mBuild) + " IS OUT!") : (build.length() <= 5) ? ("UPDATED TO " + build.toStdString() + "!") : std::string("UPDATED!");
		const char* hint = hasUpdate ? "Y: See what's new and get it" : "What's New: 3DS, Journal";

		// In the bottom left corner, flush with the screen's left and bottom edges (its frame's outer lines just off-screen, like a
		// tab coming out of the corner), or right above the pinned challenge; the band as wide as its texts need, plus the slant. All of it stays left of the zigzag line, which is
		// at about x = 165 down there.
		const int slantRows = 10;
		const int textWidth = std::max(global::mOxyfontSmall.getWidth(title), global::mOxyfontTiny.getWidth(hint));
		const int cardWidth = boxWidth + 5 + textWidth + slantRows;
		const int x = -2 - roundToInt((1.0f - visibility) * (float)(cardWidth + 10));
		const int y = pinnedCard ? (pinnedCardTop - height - 1) : ((int)mRect.height - height + 2);
		const Color frameColor(34.0f / 255.0f, 34.0f / 255.0f, 34.0f / 255.0f, alpha * 0.92f);

		// Picture box: a 2 pixel frame, blue inside
		drawer.drawRect(Recti(x, y, boxWidth, 2), frameColor);
		drawer.drawRect(Recti(x, y + height - 2, boxWidth, 2), frameColor);
		drawer.drawRect(Recti(x, y + 2, 2, height - 4), frameColor);
		drawer.drawRect(Recti(x + boxWidth - 2, y + 2, 2, height - 4), frameColor);
		drawer.drawRect(Recti(x + 2, y + 2, boxWidth - 4, height - 4), Color(0.05f, 0.08f, 0.2f, alpha * 0.92f));

		// Band: straight, then one pixel shorter per row for its last rows
		const int bandLeft = x + boxWidth;
		const int bandTop = y + 3;
		const int rows = height - 5;
		const int bandWidth = cardWidth - boxWidth;
		drawer.drawRect(Recti(bandLeft, bandTop, bandWidth, rows - slantRows), frameColor);
		for (int k = 0; k < slantRows; ++k)
			drawer.drawRect(Recti(bandLeft, bandTop + rows - slantRows + k, bandWidth - 1 - k, 1), frameColor);

		// "NEW" in the box, and sparkles taking turns to twinkle
		drawer.printText(global::mSonicFontB, Recti(x + boxWidth / 2, y + 12, 0, 10), "NEW", 5, Color(1.0f, 0.85f, 0.2f, alpha));
		const float time = (float)FTX::getTime();
		static const int SPARKLES[3][2] = { { 6, 7 }, { 28, 8 }, { 26, 27 } };
		for (int k = 0; k < 3; ++k)
		{
			const float twinkle = std::max(0.0f, std::sin(time * 3.0f + (float)k * 2.1f));
			if (twinkle <= 0.0f)
				continue;
			const int size = (twinkle > 0.6f) ? 2 : 1;
			const Color sparkleColor(1.0f, 1.0f, 1.0f, alpha * twinkle);
			const int sx = x + SPARKLES[k][0];
			const int sy = y + SPARKLES[k][1];
			drawer.drawRect(Recti(sx - size, sy, size * 2 + 1, 1), sparkleColor);
			drawer.drawRect(Recti(sx, sy - size, 1, size * 2 + 1), sparkleColor);
		}

		// Texts
		drawer.printText(global::mOxyfontSmall, Recti(bandLeft + 5, y + 6, 0, 10), title, 1, Color(1.0f, 0.85f, 0.2f, alpha));
		drawer.printText(global::mOxyfontTiny, Recti(bandLeft + 5, y + 19, 0, 10), hint, 1, Color(0.9f, 0.9f, 0.9f, alpha));
	}

	// The daily challenge pinned in the 3DS menu: the same kind of card in that corner, with Robotnik's face in the box
	if (pinnedCard)
		n3ds::pinnedchallenge::drawCard(drawer, -roundToInt((1.0f - mVisibility) * 200.0f), (int)mRect.height, mVisibility);
#endif

	// Version info
	{
		// Make place for FPS display if it's shown
		int px = (int)(mRect.width - ((Configuration::instance().mPerformanceDisplay != 0) ? 32 : 2) + (1.0f - mVisibility) * 100.0f);
	#if defined(PLATFORM_3DS) && defined(S3AIR_3DS_BUILD_ID)
		std::wstring text = L"\x02c5" BUILD_STRING L" " BUILD_VARIANT L" - 3DS " S3AIR_3DS_BUILD_ID;
	#else
		std::wstring text = L"\x02c5" BUILD_STRING L" " BUILD_VARIANT;
	#endif
		drawer.printText(global::mSmallfont, Vec2i(px, 1), text, 3, Color(0.2f, 0.2f, 0.2f, mVisibility * 0.3f));

		// Show whether dev mode is active, or one of the non-default glitch fix settings
		px -= 6 + global::mSmallfont.getWidth(text);
		if (EngineMain::getDelegate().useDeveloperFeatures())
		{
			drawer.printText(global::mSmallfont, Vec2i(px, 1), "DEV MODE", 3, Color(0.6f, 0.2f, 0.2f, mVisibility * 0.3f));
		}
		else
		{
			const uint32 value = ConfigurationImpl::instance().mActiveGameSettings->getValue((uint32)SharedDatabase::Setting::SETTING_FIX_GLITCHES);
			if (value < 2)
			{
				const char* txt = (value == 0) ? "NO GLITCH FIXES" : "ONLY BASIC FIXES";
				drawer.printText(global::mSmallfont, Vec2i(px, 1), txt, 3, Color(0.6f, 0.2f, 0.2f, mVisibility * 0.3f));
			}
		}
	}

#if defined(PLATFORM_3DS)
	n3ds::updatescreen::render((int)mRect.width, (int)mRect.height);
#endif
	drawer.performRendering();
}

void MainMenu::triggerStartNormalGame()
{
	playMenuSound(0x63);
	mState = State::FADE_TO_DATASELECT;
	GameApp::instance().getGameView().startFadingOut();
}

void MainMenu::triggerStartActSelect()
{
	playMenuSound(0x63);
	mState = State::FADE_TO_ACTSELECT;
	GameApp::instance().getGameView().startFadingOut();
}

void MainMenu::startNormalGame()
{
	// Init simulation
	Game::instance().startIntoDataSelect();
	GameApp::instance().onStartGame();
	mMenuBackground->setGameStartedMenu();
}

void MainMenu::openActSelectMenu()
{
	// Init simulation
	Game::instance().startIntoActSelect();
	GameApp::instance().onStartGame();
	mMenuBackground->setGameStartedMenu();
}

void MainMenu::openTimeAttack()
{
	playMenuSound(0x63);
	mMenuBackground->openTimeAttackMenu();
	mState = State::FADE_TO_SUBMENU;
}

void MainMenu::openOptions()
{
	playMenuSound(0x63);
	mMenuBackground->openOptions();
	mState = State::FADE_TO_SUBMENU;
}

void MainMenu::openExtras()
{
	playMenuSound(0x63);
	mMenuBackground->openExtras();
	mState = State::FADE_TO_SUBMENU;
}

void MainMenu::openMods()
{
	playMenuSound(0x63);
	mMenuBackground->openMods();
	mState = State::FADE_TO_SUBMENU;
}

#if defined(PLATFORM_3DS)
void MainMenu::open3DSMenu()
{
	playMenuSound(0x63);
	mMenuBackground->open3DSMenu();
	mState = State::FADE_TO_SUBMENU;
}
#endif

void MainMenu::exitGame()
{
#if defined(PLATFORM_3DS)
	n3ds::friends::requestStop();		// While the picture fades out
#endif
	AudioOut::instance().fadeOutChannel(0, 0.25f);
	GameApp::instance().getGameView().startFadingOut(0.25f);
	mMenuBackground->startTransition(MenuBackground::Target::TITLE);
	mState = State::FADE_TO_EXIT;
}
