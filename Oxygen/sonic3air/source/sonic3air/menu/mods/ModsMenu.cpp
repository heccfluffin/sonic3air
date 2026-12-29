/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "sonic3air/menu/mods/ModsMenu.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/MenuBackground.h"
#include "sonic3air/menu/entries/GeneralMenuEntries.h"
#include "sonic3air/menu/mods/ModsMenuEntries.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/helper/DrawingUtils.h"
#include "sonic3air/ConfigurationImpl.h"
#include "sonic3air/Game.h"

#include "oxygen/application/Configuration.h"
#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/modding/ModManager.h"
#include "oxygen/helper/DrawerHelper.h"
#include "oxygen/helper/FileHelper.h"
#if defined(PLATFORM_3DS)
	#include "oxygen/application/Configuration.h"
	#include "oxygen/network/EngineServerClient.h"
	#include "oxygen/platform/3ds/N3DSInternet.h"
	#include "oxygen/platform/3ds/N3DSModOrder.h"
	#include "oxygen/platform/3ds/N3DSMemory.h"
	#include "oxygen/platform/3ds/N3DSModProgress.h"
	#include "oxygen/platform/3ds/N3DSModServer.h"
	#include "oxygen/platform/3ds/N3DSQRCode.h"
	#include "oxygen/resources/RawDataCollection.h"
	#include "oxygen_netcore/network/Sockets.h"
	#include <new>
	#include <unistd.h>
#endif


namespace
{
	static constexpr int BACK = 0xffff;

	void moveFloatTowards(float& value, float target, float maxStep)
	{
		if (value != target)
		{
			if (value < target)
				value = std::min(value + maxStep, target);
			else
				value = std::max(value - maxStep, target);
		}
	}
}


ModsMenu::ModsMenu(MenuBackground& menuBackground) :
	mMenuBackground(&menuBackground)
{
}

ModsMenu::~ModsMenu()
{
}

GameMenuBase::BaseState ModsMenu::getBaseState() const
{
	switch (mState)
	{
		case State::APPEAR:			  return BaseState::FADE_IN;
		case State::SHOW:			  return BaseState::SHOW;
		case State::APPLYING_CHANGES: return BaseState::SHOW;
		case State::FADE_TO_MENU:	  return BaseState::FADE_OUT;
		default:					  return BaseState::INACTIVE;
	}
}

void ModsMenu::setBaseState(BaseState baseState)
{
	switch (baseState)
	{
		case BaseState::INACTIVE: mState = State::INACTIVE;  break;
		case BaseState::FADE_IN:  mState = State::APPEAR;  break;
		case BaseState::SHOW:	  mState = State::SHOW;  break;
		case BaseState::FADE_OUT: mState = State::FADE_TO_MENU;  break;
	}
}

void ModsMenu::onFadeIn()
{
	mState = State::APPEAR;
	mFadeInDelay = 0.2f;

	mMenuBackground->showPreview(false, false);
	mMenuBackground->startTransition(MenuBackground::Target::ALTER);

	AudioOut::instance().setMenuMusic(0x2f);
#if defined(PLATFORM_3DS)
	mInternetUsed = false;
	mOpening = Opening::NONE;
	mChecksDownloads = true;
	mReloadFrameCounter = 0;
	mUninstall = Uninstall::NONE;
	mModRemover.startLeftovers(WString(ModManager::instance().getModsBasePath()).toStdString());		// If the console was turned off while uninstalling
#endif

	refreshControlsDisplay();
}

bool ModsMenu::canBeRemoved()
{
	return (mState == State::INACTIVE && mVisibility <= 0.0f);
}

void ModsMenu::initialize()
{
	// Rescan for new / removed mods
	ModManager& modManager = ModManager::instance();
	const bool anyChange = modManager.rescanMods();

	std::vector<Mod*> allMods = modManager.getAllMods();
	std::sort(allMods.begin(), allMods.end(), [](const Mod* a, const Mod* b) { return (a->mDisplayName < b->mDisplayName); } );
	const std::vector<Mod*>& activeMods = modManager.getActiveMods();

	// Rebuild list of mods
	if (anyChange || (mModEntries.empty() && !allMods.empty()))
	{
		mModEntries.clear();
		mModEntries.reserve(allMods.size());

		// Pass 1: Add active mods, they should go first in our list
		//  -> But reverse the order, as highest priority are the last (not first!) mods in the active list
		for (auto it = activeMods.rbegin(); it != activeMods.rend(); ++it)
		{
			Mod* mod = *it;
			RMX_ASSERT(mod->mState == Mod::State::ACTIVE, "Active mod is not really active");

			ModEntry& entry = vectorAdd(mModEntries);
			entry.mMod = mod;
			entry.mMakeActive = true;
		}

		// Pass 2: Add inactive mods, incl. failed ones
		for (Mod* mod : allMods)
		{
			if (mod->mState != Mod::State::ACTIVE)
			{
				ModEntry& entry = vectorAdd(mModEntries);
				entry.mMod = mod;
				entry.mMakeActive = false;
			}
		}
	}

	for (int i = 0; i < 2; ++i)
	{
		mTabs[i].mMenuEntries.clear();
	}

	mHasAnyMods = !mModEntries.empty();
	if (mHasAnyMods)
	{
		// Build or re-use mod resources
		for (ModEntry& modEntry : mModEntries)
		{
			const auto it = mModResources.find(modEntry.mMod);
			if (it != mModResources.end())
			{
				modEntry.mModResources = &it->second;
			}
			else
			{
				ModResources& res = mModResources[modEntry.mMod];
				modEntry.mModResources = &res;

				// Load icons
				Bitmap icon16px;
				Bitmap icon64px;
				{
					FileHelper::loadBitmap(icon16px, modEntry.mMod->mFullPath + L"icon-16px.png", false);
					FileHelper::loadBitmap(icon64px, modEntry.mMod->mFullPath + L"icon-64px.png", false);
					if (icon64px.empty())
						FileHelper::loadBitmap(icon64px, modEntry.mMod->mFullPath + L"icon.png", false);
				}

				Bitmap* sourceLarge = !icon64px.empty() ? &icon64px : !icon16px.empty() ? &icon16px : nullptr;
				if (nullptr != sourceLarge)
				{
					res.mLargeIcon.accessBitmap().rescale(*sourceLarge, 64, 64);
					res.mLargeIcon.bitmapUpdated();
				}

				Bitmap* sourceSmall = !icon16px.empty() ? &icon16px : !icon64px.empty() ? &icon64px : nullptr;
				if (nullptr != sourceSmall)
				{
					res.mSmallIcon.accessBitmap().rescale(*sourceSmall, 16, 16);
					res.mSmallIcon.bitmapUpdated();

					{
						Bitmap& bitmap = res.mSmallIconGray.accessBitmap();
						bitmap = res.mSmallIcon.accessBitmap();
						uint32* data = bitmap.getData();

						// Convert to grayscale
						const int pixels = bitmap.getPixelCount();
						for (int i = 0; i < pixels; ++i)
						{
							data[i] = (data[i] & 0xff000000) + (roundToInt(Color::fromABGR32(data[i]).getGray() * 255.0f) * 0x10101);
						}
						res.mSmallIconGray.bitmapUpdated();
					}
				}
			}
		}

		// Build menu entries
		{
			GameMenuEntries& entries = mTabs[0].mMenuEntries;
			entries.clear();
			entries.reserve(activeMods.size());

			// Add active mods
			//  -> In reverse order, as highest priority are the last (not first!) mods in the active list
			for (auto it = activeMods.rbegin(); it != activeMods.rend(); ++it)
			{
				Mod* mod = *it;
				for (size_t index = 0; index < mModEntries.size(); ++index)
				{
					if (mModEntries[index].mMod == mod)
					{
						entries.addEntry<ModMenuEntry>().initEntry(*mod, *mModEntries[index].mModResources, (uint32)index);
						break;
					}
				}
			}
		}

		{
			GameMenuEntries& entries = mTabs[1].mMenuEntries;
			entries.clear();
			entries.reserve(allMods.size() - activeMods.size());

		#if 0
			// Filter
			entries.addEntry<InputFieldMenuEntry>().initEntry(Vec2i(200, 15), L"", L"Filter mods...");
			entries.mSelectedEntryIndex = 1;
		#endif

			// Add inactive mods (in no special order)
			for (size_t index = 0; index < mModEntries.size(); ++index)
			{
				const ModEntry& modEntry = mModEntries[index];
				if (!modEntry.mMakeActive)
				{
					entries.addEntry<ModMenuEntry>().initEntry(*modEntry.mMod, *mModEntries[index].mModResources, (uint32)index);
				}
			}
		}

		mActiveTab = (mTabs[0].mMenuEntries.size() != 0) ? 0 : 1;
	}
	else
	{
		mModsStartPage.initialize();
		mActiveTab = 0;
	}

	refreshAllDependencies();

	mInfoOverlay.mShouldBeVisible = false;
	mInfoOverlay.mVisibility = 0.0f;
	mInfoOverlay.mShownMod = nullptr;
}

void ModsMenu::deinitialize()
{
}

void ModsMenu::keyboard(const rmx::KeyboardEvent& ev)
{
	GameMenuEntry* entry = getSelectedGameMenuEntry();
	if (nullptr != entry)
		entry->keyboard(ev);
}

void ModsMenu::textinput(const rmx::TextInputEvent& ev)
{
	GameMenuEntry* entry = getSelectedGameMenuEntry();
	if (nullptr != entry)
		entry->textinput(ev);
}

void ModsMenu::update(float timeElapsed)
{
	GameMenuBase::update(timeElapsed);

	mActiveTabAnimated += clamp((float)mActiveTab - mActiveTabAnimated, -timeElapsed * 6.0f, timeElapsed * 6.0f);
	bool preventScrolling = false;

	// Don't react to input during transitions
	if (mState == State::SHOW)
	{
		const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);

	#if defined(PLATFORM_3DS)
		if (mReloadFrameCounter > 0)
		{
			--mReloadFrameCounter;
			if (mReloadFrameCounter == 1)		// The box saying so is on the screen now
			{
				activateInstalledMods(mInstalledFolders);
				mInstalledFolders.clear();
				reloadAfterInstalls();
			}
			return;
		}
		if (!mMemoryMessage.empty())
		{
			if (keys.A.justPressed() || keys.B.justPressed())
			{
				playMenuSound(0xad);
				mMemoryMessage.clear();
				if (mRestartAfterMessage)
				{
					// The menu shows them all as inactive until then
					n3ds::memory::prepareRestart();
					FTX::System->quit();
				}
			}
			return;
		}
		if (mUninstall != Uninstall::NONE)
		{
			updateUninstall();
			return;
		}
		if (mModRemover.isRunning())
			mModRemover.update(2);
		if (mOpening != Opening::NONE)
		{
			mOpeningTime += timeElapsed;
			if (n3ds::friends::isGoodbyeSaid() || mOpeningTime > 7.0f)
			{
				const Opening opening = mOpening;
				mOpening = Opening::NONE;
				if (opening == Opening::WIFI)
					openWifi();
				else
					openGameBanana();
			}
			return;
		}
		if (mWifiOpen)
		{
			updateWifi(timeElapsed);
			return;
		}
		if (mArchives.isOpen())
		{
			updateArchives(timeElapsed);
			return;
		}
		if (mGameBanana.isOpen())
		{
			updateGameBanana(timeElapsed);
			return;
		}
		if (mChecksDownloads)
		{
			// They came in the background, and now there's time to unpack them
			mChecksDownloads = false;
			if (n3ds::gamebanana::getNumDownloaded() > 0)
			{
				openGameBanana();
				mGameBanana.showDownloads();
				return;
			}
		}
	#endif

		if (mHasAnyMods)
		{
		#if defined(PLATFORM_3DS)
			// SELECT: install more over Wi-Fi, START: browse GameBanana
			if (keys.Back.justPressed() && !mInMovementMode)
			{
				playMenuSound(0x63);
				openWithInternet(false);
				return;
			}
			if (keys.Start.justPressed() && !mInMovementMode)
			{
				playMenuSound(0x63);
				openWithInternet(true);
				return;
			}

			// X in a mod's details: uninstall it
			if (keys.X.justPressed() && !mInMovementMode && nullptr != getModInDetails())
			{
				playMenuSound(0x63);
				askToUninstall(*getModInDetails());
				return;
			}
		#endif

			GameMenuEntries& menuEntries = mTabs[mActiveTab].mMenuEntries;

			bool processInput = true;
			if (menuEntries.hasSelected() && menuEntries.selected().is<InputFieldMenuEntry>())
			{
				processInput = keys.Up.justPressed() || keys.Down.justPressed();
			}

			if (processInput)
			{
				enum class ButtonEffect
				{
					NONE,
					SWITCH_TAB,
					TOGGLE_INFO,
					BACK
				};
			#if defined(PLATFORM_3DS)
				const bool shoulderRight = keys.R.justPressed();		// L / R switch tabs too, like in the 3DS's own menus
				const bool shoulderLeft = keys.L.justPressed();
			#else
				const bool shoulderRight = false;
				const bool shoulderLeft = false;
			#endif
				const ButtonEffect buttonEffect = ((keys.Right.justPressed() || shoulderRight) && mActiveTab == 0) ? ButtonEffect::SWITCH_TAB :
												  ((keys.Left.justPressed() || shoulderLeft) && mActiveTab == 1) ? ButtonEffect::SWITCH_TAB :
												  (keys.Y.justPressed()) ? ButtonEffect::TOGGLE_INFO :
												  (keys.Start.justPressed() || keys.Back.justPressed() || keys.B.justPressed()) ? ButtonEffect::BACK : ButtonEffect::NONE;

				// Update menu entries
				const int previousSelectedEntryIndex = menuEntries.mSelectedEntryIndex;
				GameMenuEntries::UpdateResult result = GameMenuEntries::UpdateResult::NONE;

				if (keys.X.isPressed() && (keys.Up.justPressedOrRepeat() || keys.Down.justPressedOrRepeat()))
				{
					// Quick navigation while holding X (can be combined with mod movement)
					const int entryChange = menuEntries.getEntryChangeByInput();
					if (entryChange != 0)
					{
						const constexpr int NUM_QUICK_NAV_STEPS = 3;
						for (int k = 0; k < NUM_QUICK_NAV_STEPS; ++k)
						{
							if (!menuEntries.changeSelectedIndex(entryChange, false))
								break;
						}
						result = GameMenuEntries::UpdateResult::ENTRY_CHANGED;
					}
				}
				else
				{
					result = menuEntries.update();
				}

				if (result != GameMenuEntries::UpdateResult::NONE)
				{
					bool playSound = true;
					if (result == GameMenuEntries::UpdateResult::ENTRY_CHANGED)
					{
						if (keys.A.isPressed())
						{
							int diff = menuEntries.mSelectedEntryIndex - previousSelectedEntryIndex;
							if (!menuEntries.hasSelected() || !menuEntries.selected().is<ModMenuEntry>() || !menuEntries.isValidIndex(previousSelectedEntryIndex) || !menuEntries[previousSelectedEntryIndex].is<ModMenuEntry>())
								diff = 0;

							if (diff < 0 && keys.Up.isPressed())
							{
								const int indexA = previousSelectedEntryIndex;
								const int indexB = menuEntries.mSelectedEntryIndex;

								// Exchange entry with previous one, effectively moving that one
								for (int i = indexA; i > indexB; --i)
									menuEntries.swapEntries(i, i - 1);

								if (mActiveTab == 0)
								{
									for (int i = indexA; i >= indexB; --i)
										refreshDependencies(menuEntries[i].as<ModMenuEntry>(), i);
								}

								// For animation
								for (int i = indexA; i > indexB; --i)
									menuEntries[i].mAnimation.mOffset.y = -1.0f;
								menuEntries[indexB].mAnimation.mOffset.y = -(float)diff;
							}
							else if (diff > 0 && keys.Down.isPressed())
							{
								const int indexA = previousSelectedEntryIndex;
								const int indexB = menuEntries.mSelectedEntryIndex;

								// Exchange entry with previous one, effectively moving that one
								for (int i = indexA; i < indexB; ++i)
									menuEntries.swapEntries(i, i + 1);

								if (mActiveTab == 0)
								{
									for (int i = indexA; i <= indexB; ++i)
										refreshDependencies(menuEntries[i].as<ModMenuEntry>(), i);
								}

								// For animation
								for (int i = indexA; i < indexB; ++i)
									menuEntries[i].mAnimation.mOffset.y = 1.0f;
								menuEntries[indexB].mAnimation.mOffset.y = -(float)diff;
							}
							else
							{
								// Reset change
								menuEntries.mSelectedEntryIndex = previousSelectedEntryIndex;
								playSound = false;
							}
						}
					}

					if (playSound)
					{
						playMenuSound(0x5b);
					}
				}

				switch (buttonEffect)
				{
					case ButtonEffect::SWITCH_TAB:
					{
						if (keys.A.isPressed())
						{
							// Make entry active or inactive
							//  -> Note that mActiveTab is still the old tab here
							if (menuEntries.empty())
								break;

							const bool makeActive = (mActiveTab != 0);
							Tab& newTab = mTabs[1 - mActiveTab];

							GameMenuEntry& entry = menuEntries.selected();
							ModEntry& modEntry = mModEntries[entry.mData];

							if (makeActive && modEntry.mMod->mState == Mod::State::FAILED)
							{
								playMenuSound(0xb2);
								break;
							}

							modEntry.mMakeActive = makeActive;

							if (newTab.mMenuEntries.mSelectedEntryIndex >= (int)newTab.mMenuEntries.size())
								newTab.mMenuEntries.mSelectedEntryIndex = std::max<int>(1, (int)newTab.mMenuEntries.size()) - 1;
							newTab.mMenuEntries.insertByReference(entry, newTab.mMenuEntries.mSelectedEntryIndex);
							menuEntries.erase(menuEntries.mSelectedEntryIndex);

							if (!makeActive)
							{
								clearDependencies(entry.as<ModMenuEntry>());
							}

							// For animation
							entry.mAnimation.mOffset.x = makeActive ? 1.0f : -1.0f;
							for (size_t k = newTab.mMenuEntries.mSelectedEntryIndex + 1; k < newTab.mMenuEntries.size(); ++k)
								newTab.mMenuEntries[k].mAnimation.mOffset.y = -1.0f;
							for (size_t k = menuEntries.mSelectedEntryIndex; k < menuEntries.size(); ++k)
								menuEntries[k].mAnimation.mOffset.y = 1.0f;

							refreshAllDependencies();
						}

						playMenuSound(0x5b);

						mActiveTab = 1 - mActiveTab;
						preventScrolling = true;
						refreshControlsDisplay();
						break;
					}

					case ButtonEffect::TOGGLE_INFO:
					{
						mInfoOverlay.mShouldBeVisible = !mInfoOverlay.mShouldBeVisible;
						refreshControlsDisplay();
						break;
					}

					case ButtonEffect::BACK:
					{
						if (mInfoOverlay.mShouldBeVisible)
						{
							mInfoOverlay.mShouldBeVisible = false;
							refreshControlsDisplay();
						}
						else
						{
							goBack();
						}
						break;
					}

					default:
						break;
				}

				const bool inMovementMode = (keys.A.isPressed() && !mTabs[mActiveTab].mMenuEntries.empty());
				if (mInMovementMode != inMovementMode)
				{
					mInMovementMode = inMovementMode;
					refreshControlsDisplay();
				}
				else if (keys.X.hasChanged())
				{
					refreshControlsDisplay();
				}
			}
		}
		else
		{
			const bool result = mModsStartPage.update(timeElapsed);
			if (!result)
			{
				goBack();
			}
		#if defined(PLATFORM_3DS)
			else if (mModsStartPage.mWifiRequested)
			{
				mModsStartPage.mWifiRequested = false;
				openWithInternet(false);
			}
			else if (mModsStartPage.mArchivesRequested)
			{
				mModsStartPage.mArchivesRequested = false;
				openArchives();
			}
			else if (mModsStartPage.mGameBananaRequested)
			{
				mModsStartPage.mGameBananaRequested = false;
				openWithInternet(true);
			}
		#endif
		}
	}

	// Animation
	for (int tabIndex = 0; tabIndex < 2; ++tabIndex)
	{
		for (size_t i = 0; i < mTabs[tabIndex].mMenuEntries.size(); ++i)
		{
			GameMenuEntry& entry = mTabs[tabIndex].mMenuEntries[i];
			if (entry.mAnimation.mOffset.x != 0.0f || entry.mAnimation.mOffset.y != 0.0f)
			{
				moveFloatTowards(entry.mAnimation.mOffset.x, 0.0f, timeElapsed * 6.0f);
				moveFloatTowards(entry.mAnimation.mOffset.y, 0.0f, timeElapsed * ((std::abs(entry.mAnimation.mOffset.y) <= 1.0f) ? 12.0f : 30.0f));
			}
		}
	}

	// Info overlay animation
	moveFloatTowards(mInfoOverlay.mVisibility, mInfoOverlay.mShouldBeVisible ? 1.0f : 0.0f, timeElapsed * 8.0f);
	if (mInfoOverlay.mVisibility > 0.0f)
	{
		GameMenuEntries& menuEntries = mTabs[mActiveTab].mMenuEntries;
		if (!menuEntries.hasSelected())
		{
			if (menuEntries.empty())
			{
				mInfoOverlay.mShouldBeVisible = false;
			}
			else
			{
				menuEntries.mSelectedEntryIndex = (int)menuEntries.size() - 1;
			}
		}
		else
		{
			ModEntry& modEntry = mModEntries[menuEntries.selected().mData];
			if (mInfoOverlay.mShownMod != modEntry.mMod)
			{
				global::mOxyfontTinySimple.wordWrapText(mInfoOverlay.mDescriptionLines, 290, modEntry.mMod->mDescription);
				mInfoOverlay.mShownMod = modEntry.mMod;
			}
		}
	}

	// Scrolling
	if (!preventScrolling)
	{
		for (int i = 0; i < 2; ++i)
		{
			mTabs[i].mScrolling.setVisibleAreaHeight((float)(224 - std::max(15, getInfoOverlayHeight())));
			mTabs[i].mScrolling.update(timeElapsed);
		}
	}

	// Fading in/out
	if (mState == State::APPEAR)
	{
		if (mFadeInDelay > 0.0f)
		{
			mFadeInDelay = std::max(mFadeInDelay - timeElapsed, 0.0f);
		}
		else
		{
			if (updateFadeIn(timeElapsed * 3.0f))
			{
				mState = State::SHOW;
			}
		}
	}
	else if (mState == State::APPLYING_CHANGES)
	{
		if (mApplyingChangesFrameCounter > 0)
			--mApplyingChangesFrameCounter;

		if (mApplyingChangesFrameCounter == 2)
		{
			applyModChanges();
		#if defined(PLATFORM_3DS)
			if (!mMemoryMessage.empty())
			{
				// Something stays off, so the player should know what
				mApplyingChangesFrameCounter = 0;
				mState = State::SHOW;
				reloadAfterInstalls();
				return;
			}
		#endif
		}
		else if (mApplyingChangesFrameCounter == 0)
		{
			playMenuSound(0xad);
			mMenuBackground->openMainMenu();
			mState = State::FADE_TO_MENU;
		}
	}
	else if (mState > State::APPLYING_CHANGES)
	{
		if (updateFadeOut(timeElapsed * 3.0f))
		{
			mState = State::INACTIVE;
		}
	}
}

void ModsMenu::render()
{
	GuiBase::render();

	Drawer& drawer = EngineMain::instance().getDrawer();

	if (!mHasAnyMods)
	{
		mModsStartPage.render(drawer, mVisibility);
	#if defined(PLATFORM_3DS)
		renderWifi(drawer);
		mGameBanana.render(drawer);
		mArchives.render(drawer);
	#endif
		return;
	}

	ModsMenuRenderContext renderContext;
	renderContext.mDrawer = &drawer;

	const int globalOffsetX = -roundToInt(saturate(1.0f - mVisibility) * 300.0f);

	int infoOverlayPosition = 224;
	if (mInfoOverlay.mVisibility > 0.0f)
	{
		infoOverlayPosition -= getInfoOverlayHeight();
		drawer.pushScissor(Recti(0, 0, 400, infoOverlayPosition));
	}

	const int minTabIndex = 0;
	const int maxTabIndex = 1;
	const int rightTabStart = roundToInt(interpolate(260.0f, 140.0f, mActiveTabAnimated));

	for (size_t tabIndex = minTabIndex; tabIndex <= maxTabIndex; ++tabIndex)
	{
		Tab& tab = mTabs[tabIndex];
		GameMenuEntries& menuEntries = tab.mMenuEntries;
		const int startY = 10 - tab.mScrolling.getScrollOffsetYInt();

		Recti rect((tabIndex == 0) ? 0 : rightTabStart, startY, 300, 18);
		rect.x += globalOffsetX + 20;
		float alpha = mVisibility;
		if (tabIndex != mActiveTab)
			alpha *= 0.75f;

		if (tabIndex == 0)
		{
			drawer.pushScissor(Recti(0, 0, rightTabStart + globalOffsetX, 224));
		}
		else
		{
			drawer.pushScissor(Recti(rightTabStart + globalOffsetX, 0, 400, 224));
		}

		{
			Recti visualRect = rect;
			visualRect.x += 24;
			std::string text = (tabIndex == 0) ? "Active Mods" : "Inactive Mods";
			if (tabIndex == mActiveTab)
			{
				text = "* " + text + " *";
				visualRect.x -= 12;
			}
			drawer.printText(global::mSonicFontB, visualRect, text, 1, Color(0.6f, 0.8f, 1.0f, alpha));
			rect.y += rect.height + 7;
		}

		const bool showPriorityHints = (tabIndex == 0 && mActiveTab == 0 && mInMovementMode && menuEntries.size() >= 2);
		if (showPriorityHints)
		{
			drawer.printText(global::mSmallfont, rect + Vec2i(-12, -12), "HIGH PRIORITY", 1, Color(0.4f, 0.5f, 0.6f, alpha * 0.25f));
		}

		if (menuEntries.empty())
		{
			Recti visualRect = rect;
			visualRect.x -= roundToInt(saturate(1.0f - mVisibility) * 300.0f);
			Color color = (tabIndex == mActiveTab) ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.7f, 0.7f, 0.7f, alpha);
			drawer.printText(global::mOxyfontSmall, visualRect + Vec2i(24, 0), (tabIndex == 0) ? "- None -" : "- None -", 1, color);
		}

		for (size_t index = 0; index < menuEntries.size(); ++index)
		{
			GameMenuEntry& entry = menuEntries[index];
			const bool isSelected = ((int)index == menuEntries.mSelectedEntryIndex && tabIndex == mActiveTab);
			renderContext.mIsSelected = isSelected;

			const float lineOffset = (mState < State::SHOW) ? (224.0f - (float)rect.y - startY) : 0.0f;

			Recti visualRect = rect;
			visualRect.x -= roundToInt(saturate(1.0f - mVisibility - lineOffset / 500.0f) * 300.0f);
			visualRect.x += roundToInt(entry.mAnimation.mOffset.x * 200.0f);
			visualRect.y += roundToInt(entry.mAnimation.mOffset.y * rect.height);

			renderContext.mVisualRect = visualRect;
			renderContext.mCurrentPosition.set(visualRect.x, rect.y);

			if (entry.is<ModMenuEntry>())
			{
				const ModEntry* modEntry = (entry.mData < 0xfff0) ? &mModEntries[entry.mData] : nullptr;

				Color color = (tabIndex == mActiveTab) ? (isSelected ? (mInMovementMode ? Color(0.25f, 0.75f, 1.0f) : Color::YELLOW) : Color::WHITE) : Color(0.7f, 0.7f, 0.7f);
				color.a *= alpha;

				renderContext.mBaseColor = color;
				renderContext.mIsActiveModsTab = (tabIndex == 0);
				renderContext.mInMovementMode = mInMovementMode;
				renderContext.mNumModsInTab = menuEntries.size();

				if (nullptr != modEntry)
				{
					// Render this game menu entry
					entry.performRenderEntry(renderContext);
				}
				else
				{
					drawer.printText(global::mOxyfontSmall, visualRect + Vec2i(24, 0), entry.mText, 1, color);
				}

				if (mInMovementMode && tabIndex != mActiveTab && (int)index == menuEntries.mSelectedEntryIndex)
				{
					// Draw a line to show where the mod would be inserted
					drawer.drawRect(Recti(visualRect.x + 20, visualRect.y - 6, 100, 1), Color(0.25f, 0.75f, 1.0f));
					drawer.drawRect(Recti(visualRect.x + 21, visualRect.y - 5, 100, 1), Color(0.2f, 0.2f, 0.2f, 0.9f));
				}
			}
			else
			{
				entry.performRenderEntry(renderContext);
				rect.y = renderContext.mCurrentPosition.y;
			}

			const int currentAbsoluteY1 = (index == 0) ? 0 : (rect.y - startY);
			rect.y += rect.height;

			if (isSelected)
			{
				const int currentAbsoluteY2 = rect.y - startY;
				tab.mScrolling.setCurrentSelection(currentAbsoluteY1 - 20, currentAbsoluteY2 + 25);
			}
		}

		if (showPriorityHints)
		{
			drawer.printText(global::mSmallfont, rect + Vec2i(-12, -3), "LOW PRIORITY", 1, Color(0.4f, 0.5f, 0.6f, alpha * 0.25f));
		}

		drawer.popScissor();
	}

	// Draw separator line
	drawer.drawRect(Recti(rightTabStart + globalOffsetX, 8, 1, 208), Color(0.0f, 0.0f, 0.0f, 0.2f));

	if (mInfoOverlay.mVisibility > 0.0f)
	{
		drawer.popScissor();

		Recti rect(globalOffsetX, infoOverlayPosition, 400, 224 - infoOverlayPosition);
		drawer.drawRect(rect, Color(0.0f, 0.0f, 0.0f, mVisibility * 0.9f));
		drawer.drawRect(Recti(rect.x, rect.y - 1, rect.width, 1), Color(1.0f, 1.0f, 1.0f, mVisibility));

		if (mTabs[mActiveTab].mMenuEntries.hasSelected())
		{
			const auto& entry = mTabs[mActiveTab].mMenuEntries.selected();
			const ModEntry* modEntry = (entry.mData < 0xfff0) ? &mModEntries[entry.mData] : nullptr;
			if (nullptr != modEntry)
			{
				const Color colorW(1.0f, 1.0f, 1.0f, mVisibility);
				const Color colorY(1.0f, 1.0f, 0.75f, mVisibility);
				const Color colorY2(1.0f, 1.0f, 0.0f, mVisibility);
				const Color colorDark(0.4f, 0.4f, 0.4f, mVisibility * 0.75f);

				// Icon
				DrawerTexture& texture = modEntry->mModResources->mLargeIcon;
				if (texture.isValid())
				{
					const Recti iconRect(rect.x + 12, rect.y + 10, 64, 64);
					drawer.drawRect(iconRect, texture, colorW);
				}

				// Text
				rect.addPos(90, 14);
				rect.width -= 100;
				{
					WString path(L"mods/" + modEntry->mMod->mLocalDirectory);
					path.upperCase();
					drawer.printText(global::mSmallfont, rect + Vec2i(3, -10), path, 3, colorDark);
				}
				{
					drawer.printText(global::mOxyfontRegular, rect, modEntry->mMod->mDisplayName, 1, colorY2);
					rect.y += 19;
				}
				if (!modEntry->mMod->mAuthor.empty())
				{
					drawer.printText(global::mOxyfontSmallNoOutline, rect + Vec2i(8, 0), "by " + modEntry->mMod->mAuthor, 1, colorY);
					rect.y += 15;
				}
				if (!modEntry->mMod->mModVersion.empty())
				{
					drawer.printText(global::mOxyfontSmallNoOutline, rect + Vec2i(8, 0), "Version " + modEntry->mMod->mModVersion, 1, colorY);
					rect.y += 15;
				}
			#if defined(PLATFORM_3DS)
				if (modEntry->mMod->mState == Mod::State::ACTIVE)
				{
					// How much of the memory it takes, and how much there is
					const float usage = (float)n3ds::memory::getModUsage(modEntry->mMod->mLocalDirectoryHash) / 1048576.0f;
					drawer.printText(global::mOxyfontSmallNoOutline, rect + Vec2i(8, 0), String(0, "Memory: %.1f MB for this mod, room for %d MB more", usage, (int)((n3ds::memory::getFree() > n3ds::memory::KEPT_FOR_GAME) ? ((n3ds::memory::getFree() - n3ds::memory::KEPT_FOR_GAME) / 1048576) : 0)), 1, Color(0.6f, 0.9f, 1.0f, mVisibility));
					rect.y += 15;
				}
			#endif
				rect.y += 4;
				if (!mInfoOverlay.mDescriptionLines.empty())
				{
					for (const std::wstring& line : mInfoOverlay.mDescriptionLines)
					{
						drawer.printText(global::mOxyfontTinySimple, rect, line, 1, colorW);
						rect.y += 11;
					}
					rect.y += 6;
				}
				if (!modEntry->mMod->mURL.empty())
				{
					drawer.printText(global::mOxyfontTinySimple, rect, "More info:   " + modEntry->mMod->mURL, 1, colorW);
					rect.y += 16;
				}
			}
		}
	}

	if (!renderContext.mSpeechBalloon.mText.empty() && mVisibility == 1.0f)
	{
		const Recti attachmentRect(renderContext.mSpeechBalloon.mBasePosition.x, renderContext.mSpeechBalloon.mBasePosition.y, 0, 13);
		DrawingUtils::drawSpeechBalloon(drawer, global::mOxyfontTinySimple, renderContext.mSpeechBalloon.mText, attachmentRect, Recti(15, 10, 370, 204), Color(1.0f, 1.0f, 1.0f, 0.9f));
	}

	// "Applying changes" box
	if (mApplyingChangesFrameCounter > 0)
	{
		Recti rect(100, 94, 200, 35);
		DrawerHelper::drawBorderedRect(drawer, rect, 1, Color(1.0f, 1.0f, 1.0f, 0.95f), Color(0.2f, 0.2f, 0.2f, 0.9f));
		drawer.printText(global::mOxyfontRegular, rect, "Applying changes...", 5);
	}
#if defined(PLATFORM_3DS)
	if (mReloadFrameCounter > 0 || mOpening != Opening::NONE)
	{
		Recti rect(80, 94, 240, 35);
		DrawerHelper::drawBorderedRect(drawer, rect, 1, Color(1.0f, 1.0f, 1.0f, 0.95f), Color(0.2f, 0.2f, 0.2f, 0.9f));
		drawer.printText(global::mOxyfontRegular, rect, (mOpening != Opening::NONE) ? "Telling your friends..." : "Turning on the new mods...", 5);
	}
	if (!mMemoryMessage.empty())
	{
		renderMessageBox(drawer, mMemoryTitle.c_str(), mMemoryMessage, "A: OK");
	}
	else if (mUninstall == Uninstall::ASKING)
	{
		renderMessageBox(drawer, "Uninstall this mod?", mUninstallText, "A: uninstall      B: keep it");
	}
	else if (mUninstall == Uninstall::FAILED)
	{
		renderMessageBox(drawer, "That didn't work", mUninstallText, "A: OK");
	}
	else if (mUninstall != Uninstall::NONE)
	{
		Recti rect(80, 90, 240, 43);
		DrawerHelper::drawBorderedRect(drawer, rect, 1, Color(1.0f, 1.0f, 1.0f, 0.95f), Color(0.2f, 0.2f, 0.2f, 0.9f));
		drawer.printText(global::mOxyfontRegular, Recti(rect.x, rect.y, rect.width, 30), "Uninstalling...", 5);
		const int width = (mUninstall == Uninstall::REMOVING) ? 210 * mModRemover.getDone() / std::max(mModRemover.getTotal(), 1) : 0;
		drawer.drawRect(Recti(rect.x + 15, rect.y + 30, 210, 4), Color(0.0f, 0.0f, 0.0f, 0.35f));
		drawer.drawRect(Recti(rect.x + 15, rect.y + 30, width, 4), Color(1.0f, 0.82f, 0.2f));
	}
#endif

	if (ConfigurationImpl::instance().mShowControlsDisplay)
	{
		mGameMenuControlsDisplay.render(drawer, mVisibility * 3.0f - 2.0f);
	}

#if defined(PLATFORM_3DS)
	renderWifi(drawer);
	mGameBanana.render(drawer);
		mArchives.render(drawer);
#endif
	drawer.performRendering();
}

void ModsMenu::refreshAllDependencies()
{
	for (size_t i = 0; i < mTabs[0].mMenuEntries.size(); ++i)
	{
		GameMenuEntry& gameMenuEntry = *mTabs[0].mMenuEntries.getEntries()[i];
		if (gameMenuEntry.is<ModMenuEntry>())
		{
			refreshDependencies(gameMenuEntry.as<ModMenuEntry>(), i);
		}
	}
}

void ModsMenu::clearDependencies(ModMenuEntry& modMenuEntry)
{
	modMenuEntry.mRemarks.clear();
	modMenuEntry.refreshAfterRemarksChange();
}

void ModsMenu::refreshDependencies(ModMenuEntry& modMenuEntry, size_t modIndex)
{
	modMenuEntry.mRemarks.clear();

	ModManager& modManager = ModManager::instance();
	for (const Mod::OtherModInfo& otherModInfo : modMenuEntry.getMod().mOtherModInfos)
	{
		const Mod* otherMod = modManager.findModByIDHash(otherModInfo.mModIDHash);
		ModEntry* foundOtherMod = nullptr;
		size_t foundIndex = ~0;
		if (nullptr != otherMod)
		{
			// Search other mod entry
			for (size_t i = 0; i < mTabs[0].mMenuEntries.size(); ++i)
			{
				GameMenuEntry& gameMenuEntry = *mTabs[0].mMenuEntries.getEntries()[i];
				if (gameMenuEntry.is<ModMenuEntry>())
				{
					if (&gameMenuEntry.as<ModMenuEntry>().getMod() == otherMod)
					{
						foundIndex = i;
						break;
					}
				}
			}
		}

		const bool otherShouldBeHigherPrio = (otherModInfo.mRelativePriority > 0);
		if (foundIndex != ~0)
		{
			if (otherModInfo.mIsConflict)
			{
				// Show error
				ModMenuEntry::Remark& remark = vectorAdd(modMenuEntry.mRemarks);
				remark.mIsError = true;
				remark.mText = std::string("This mod does not work together with \"") + otherMod->mDisplayName + "\", please deactivate one of both";
			}
			else
			{
				// Check relative priority
				const bool otherIsHigherPrio = (foundIndex < modIndex);
				if (otherIsHigherPrio != otherShouldBeHigherPrio)
				{
					// Show warning
					ModMenuEntry::Remark& remark = vectorAdd(modMenuEntry.mRemarks);
					remark.mIsError = otherModInfo.mIsRequired;
					remark.mText = std::string("This mod needs to be placed ") + (otherShouldBeHigherPrio ? "below" : "above") + " \"" + otherMod->mDisplayName + "\"";
				}
			}
		}
		else
		{
			if (otherModInfo.mIsRequired)
			{
				// Show error
				ModMenuEntry::Remark& remark = vectorAdd(modMenuEntry.mRemarks);
				remark.mIsError = true;
				if (nullptr != otherMod)
				{
					remark.mText = std::string("This mod requires \"") + otherMod->mDisplayName + "\" to be activated as well, and placed " + (otherShouldBeHigherPrio ? "above" : "below") + " this one";
				}
				else
				{
					remark.mText = std::string("This mod requires \"") + otherModInfo.mDisplayName + "\" in order to work (you might need to search for that mod online)";
				}
			}
		}
	}

	modMenuEntry.refreshAfterRemarksChange();
}

void ModsMenu::refreshControlsDisplay()
{
	mGameMenuControlsDisplay.clear();

	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	if (mInMovementMode)
	{
		if (mActiveTab == 0)
		{
			mGameMenuControlsDisplay.addControl("Deactivate", false, "@input_icon_button_right");
			mGameMenuControlsDisplay.addControl("Change priority", false, "@input_icon_button_up", "@input_icon_button_down");
		}
		else
		{
			mGameMenuControlsDisplay.addControl("Activate", false, "@input_icon_button_left");
		}
	}
	else if (keys.X.isPressed())
	{
		mGameMenuControlsDisplay.addControl("Move quickly", false, "@input_icon_button_up", "@input_icon_button_down");
	}
	else if (!mTabs[mActiveTab].mMenuEntries.empty())
	{
	#if defined(PLATFORM_3DS)
		// There's not much room
		mGameMenuControlsDisplay.addControl("Hold: Move", false, "@input_icon_button_A");
		mGameMenuControlsDisplay.addControl("Info", false, "@input_icon_button_Y");
	#else
		mGameMenuControlsDisplay.addControl("Hold: Move mod", false, "@input_icon_button_A");
		mGameMenuControlsDisplay.addControl("Details", false, "@input_icon_button_Y");
	#endif
	#if defined(PLATFORM_3DS)
		if (mInfoOverlay.mShouldBeVisible)
			mGameMenuControlsDisplay.addControl("Uninstall", true, "@input_icon_button_X");
		else
			mGameMenuControlsDisplay.addControl("Jump", true, "@input_icon_button_X");
	#else
		mGameMenuControlsDisplay.addControl("Hold: Quick Nav", true, "@input_icon_button_X");
	#endif
	}
#if defined(PLATFORM_3DS)
	if (!mInMovementMode && !keys.X.isPressed())
	{
		mGameMenuControlsDisplay.addControl("GameBanana", true, "@input_icon_button_start");
		mGameMenuControlsDisplay.addControl("Wi-Fi, SD", true, "@input_icon_button_back");
	}
#endif

	mGameMenuControlsDisplay.addControl("Back", true, "@input_icon_button_B");
}

int ModsMenu::getInfoOverlayHeight() const
{
	return roundToInt(mInfoOverlay.mVisibility * 155.0f);
}

#if defined(PLATFORM_3DS)
namespace
{
	// Mods can say what they need, and whether it has to be loaded before them or after them. So nobody has to sort them by hand
	void arrangeMods(std::vector<Mod*>& mods, std::string& outMissing, const std::vector<Mod*>& turnedOff)
	{
		ModManager& modManager = ModManager::instance();
		bool anyTemplate = false;
		for (size_t k = 0; k < mods.size(); )
		{
			if (!n3ds::modorder::isTemplate(*mods[k]))
			{
				++k;
				continue;
			}
			anyTemplate = true;
			mods.erase(mods.begin() + k);
		}
		if (anyTemplate)
			outMissing += "The TEMPLATES of the Standalone Characters Framework are only for making your own characters, so they stay off. You don't need them to play!";

		// Without what they need, they only bring an error
		for (size_t k = 0; k < mods.size(); )
		{
			bool isComplete = true;
			for (const Mod::OtherModInfo& info : mods[k]->mOtherModInfos)
			{
				if (!info.mIsRequired || info.mIsConflict)
					continue;
				Mod* other = modManager.findModByIDHash(info.mModIDHash);
				if (nullptr == other || other->mState == Mod::State::FAILED || std::find(turnedOff.begin(), turnedOff.end(), other) != turnedOff.end())
				{
					isComplete = false;
					outMissing += (outMissing.empty() ? "\"" : " \"") + mods[k]->mDisplayName + "\" needs the mod \"" + ((nullptr != other) ? other->mDisplayName : info.mDisplayName.empty() ? info.mModID : info.mDisplayName) + "\", so it stays off" + ((nullptr == other) ? " until you've got that one." : ", too.");
					break;
				}
				if (std::find(mods.begin(), mods.end(), other) == mods.end())
				{
					RMX_LOG_INFO("Mods: " << mods[k]->mDisplayName << " needs " << other->mDisplayName << ", turned on, too");
					mods.push_back(other);
				}
			}
			if (isComplete)
			{
				++k;
			}
			else
			{
				RMX_LOG_INFO("Mods: something's missing for " << mods[k]->mDisplayName);
				mods.erase(mods.begin() + k);
				k = 0;
			}
		}
		n3ds::modorder::arrange(mods);
	}
}
#endif

void ModsMenu::changeActiveMods(const std::vector<Mod*>& activeMods)
{
	ModManager& modManager = ModManager::instance();
#if defined(PLATFORM_3DS)
	// Mods can need more memory than there is. So whatever doesn't fit gets turned off again, but only if that really makes a difference
	const size_t ONE_MB = 1048576;
	const std::vector<Mod*> before = modManager.getActiveMods();
	std::vector<Mod*> mods = activeMods;
	std::string missing;
	std::vector<Mod*> turnedOff;		// If the player doesn't want one any more, it doesn't come back because of the others
	for (Mod* mod : before)
	{
		if (std::find(mods.begin(), mods.end(), mod) == mods.end())
			turnedOff.push_back(mod);
	}
	arrangeMods(mods, missing, turnedOff);
	std::string leftOut;
	std::string unreadable;
	int numLeftOut = 0;
	bool isFresh = false;
	bool needsCleaning = false;
	std::string note;		// For the player: why it takes even longer
	mRestartAfterMessage = false;
	modManager.clearBrokenMods();
	while (true)
	{
		if (needsCleaning)
		{
			// After a "std::bad_alloc", parts of the mods are still there, and what's free is in small pieces. So everything has to go first
			RawDataCollection::instance().clear();
			modManager.setActiveMods({});
			needsCleaning = false;
			RMX_LOG_INFO("Mods: everything's gone for now, " << n3ds::memory::getSummary());
		}
		n3ds::memory::resetModUsage();
		n3ds::memory::setCareful(true);
		n3ds::modprogress::begin(note);
		bool loaded = false;
		try
		{
			modManager.setActiveMods(mods);
			loaded = true;
		}
		catch (const std::bad_alloc&)
		{
			RMX_LOG_INFO("Mods: not enough memory for " << mods.size() << " mods" << (isFresh ? "" : ", once more from the start") << "; " << (n3ds::memory::getFailedSize() / 1024) << " KB at once for \""
						<< ((nullptr == modManager.findModByLocalHash(n3ds::memory::getFailedMod())) ? std::string("?") : modManager.findModByLocalHash(n3ds::memory::getFailedMod())->mDisplayName) << "\"; " << n3ds::memory::getSummary());
		}
		n3ds::memory::setCareful(false);
		n3ds::modprogress::end();
		if (loaded)
		{
			mods = modManager.getActiveMods();		// Without those whose scripts don't work, and maybe in another order
			for (Mod* mod : modManager.getBrokenMods())
			{
				if (std::find(turnedOff.begin(), turnedOff.end(), mod) == turnedOff.end())
					turnedOff.push_back(mod);
			}
		}
		if (!loaded)
		{
			needsCleaning = true;
			if (!isFresh)
			{
				// Now without what's left from before
				isFresh = true;
				note = "The memory got full, so it's tidying up and trying once more.";
				continue;
			}
		}
		const size_t available = n3ds::memory::getFree() + AudioOut::instance().getAudioPlayer().getMemoryUsage();		// Decoded sounds can go any time
		RMX_LOG_INFO("Mods: " << (available / ONE_MB) << " MB of " << (n3ds::memory::getTotal() / ONE_MB) << " MB still free, " << n3ds::memory::getSummary());
		const size_t missingBytes = (available < n3ds::memory::KEPT_FOR_GAME) ? (n3ds::memory::KEPT_FOR_GAME - available) : 0;

		// It's up to the new ones: the others did fit before, so none of them ever goes because of a new one
		Mod* largestNew = nullptr;
		const auto getUsage = [](const Mod* mod)  { return (nullptr == mod) ? (size_t)0 : n3ds::memory::getModUsage(mod->mLocalDirectoryHash); };
		for (Mod* mod : mods)
		{
			const bool isNew = (std::find(before.begin(), before.end(), mod) == before.end());
			RMX_LOG_INFO("Mods: " << mod->mDisplayName << (isNew ? " (new)" : "") << " takes " << (getUsage(mod) / 1024) << " KB");
			if (isNew && (nullptr == largestNew || getUsage(mod) > getUsage(largestNew)))
				largestNew = mod;
		}
		Mod* turnOff = nullptr;
		if (!loaded)
		{
			// The one that didn't get through, if it's new. How much it takes isn't known then
			Mod* failed = modManager.findModByLocalHash(n3ds::memory::getFailedMod());
			if (std::find(mods.begin(), mods.end(), failed) == mods.end())
				failed = nullptr;
			const bool isFailedNew = (nullptr != failed && std::find(before.begin(), before.end(), failed) == before.end());
			turnOff = isFailedNew ? failed : largestNew;
			if (nullptr == turnOff && !mods.empty())
			{
				// All of the others were on before, so they do fit. There's just no piece left that's long enough, but there is after a restart
				mRestartAfterMessage = true;
				break;
			}
			if (nullptr != turnOff && turnOff == failed && n3ds::memory::getFailedSize() >= 32 * ONE_MB)
			{
				unreadable += (unreadable.empty() ? "\"" : " \"") + turnOff->mDisplayName + "\" has something in it that's too large for a 3DS, so it stays off.";
				RMX_LOG_INFO("Mods: " << turnOff->mDisplayName << " can't be loaded at all");
				note = turnOff->mDisplayName + " is too large for a 3DS, so now without it.";
				mods.erase(std::remove(mods.begin(), mods.end(), turnOff), mods.end());
				turnedOff.push_back(turnOff);
				arrangeMods(mods, missing, turnedOff);
				continue;
			}
		}
		else if (missingBytes > 0 && getUsage(largestNew) >= std::max(2 * ONE_MB, missingBytes / 4))
			turnOff = largestNew;
		if (nullptr == turnOff)
			break;

		leftOut += (leftOut.empty() ? "\"" : ", \"") + turnOff->mDisplayName + "\"";
		if (getUsage(turnOff) >= ONE_MB / 10)
		{
			char text[32];
			snprintf(text, sizeof(text), " (%.1f MB)", (float)getUsage(turnOff) / (float)ONE_MB);
			leftOut += text;
		}
		++numLeftOut;
		note = "No memory left for " + turnOff->mDisplayName + ", so once more without it.";
		mods.erase(std::remove(mods.begin(), mods.end(), turnOff), mods.end());
		turnedOff.push_back(turnOff);
		arrangeMods(mods, missing, turnedOff);
	}
	if (mRestartAfterMessage)
	{
		RMX_LOG_INFO("Mods: needs a restart for " << mods.size() << " mods");
		RawDataCollection::instance().clear();
		modManager.setActiveMods({});
	}
	const bool areOthersOn = std::all_of(before.begin(), before.end(), [&](Mod* mod)
	{
		return std::find(activeMods.begin(), activeMods.end(), mod) == activeMods.end() || std::find(mods.begin(), mods.end(), mod) != mods.end();
	});
	mMemoryMessage.clear();
	mMemoryTitle = "The memory is full!";
	if (numLeftOut > 0)
	{
		mMemoryMessage = "There isn't enough left for " + leftOut + (numLeftOut > 1 ? ", so they stay off." : ", so it stays off.") +
						 (areOthersOn ? " All the others are still on." : "") + " With Y, you see how much each mod takes. For Eggspionage, characters don't have to be on: it finds their pictures anyway.";
		RMX_LOG_INFO("Mods: turned off again: " << leftOut);
	}
	else if (!unreadable.empty())
	{
		mMemoryTitle = "That one's too much!";
	}
	else if (!missing.empty())
	{
		mMemoryTitle = "Something's missing!";
	}
	if (!unreadable.empty())
		mMemoryMessage += (mMemoryMessage.empty() ? "" : " ") + unreadable;
	if (!missing.empty())
		mMemoryMessage += (mMemoryMessage.empty() ? "" : " ") + missing;
	if (mRestartAfterMessage)
	{
		mMemoryTitle = "Quick restart!";
		mMemoryMessage += (mMemoryMessage.empty() ? "" : " ") + std::string("The game has to start again to get your mods in, they're all still on then. If it only closes, just open it yourself.");
	}
	for (const Mod* mod : modManager.getBrokenMods())
	{
		if (mMemoryMessage.empty())
			mMemoryTitle = "That one doesn't work!";
		mMemoryMessage += (mMemoryMessage.empty() ? "\"" : " \"") + mod->mDisplayName + "\" has errors in its scripts, or doesn't fit to your other mods, so it stays off.";
	}
	modManager.saveActiveMods(mRestartAfterMessage ? mods : modManager.getActiveMods());
#else
	modManager.setActiveMods(activeMods);
	modManager.saveActiveMods();
#endif
	Game::instance().resetCurrentMode();		// Only used to signal MenuBackground that it needs to reload the animated background

#if defined(PLATFORM_3DS)
	// All sounds got stopped, as mods can bring new ones. The menu's music goes on, though: this menu can stay open after installing a mod
	AudioOut::instance().restartMenuMusic();
#endif
}

std::vector<Mod*> ModsMenu::getChosenMods() const
{
	const std::vector<GameMenuEntry*>& menuEntries = mTabs[0].mMenuEntries.getEntries();

	// Build new active mods list
	//  -> Here again, reverse order
	std::vector<Mod*> activeMods;
	activeMods.reserve(menuEntries.size());

	for (int index = (int)menuEntries.size()-1; index >= 0; --index)
	{
		const GameMenuEntry& entry = *menuEntries[index];
		if (entry.is<ModMenuEntry>())
		{
			const ModEntry& modEntry = mModEntries[entry.mData];
			if (modEntry.mMakeActive)
			{
				activeMods.push_back(modEntry.mMod);
			}
		}
	}
	return activeMods;
}

bool ModsMenu::applyModChanges(bool dryRun)
{
	if (!mHasAnyMods)
		return false;

	// Any change?
	ModManager& modManager = ModManager::instance();
	const std::vector<Mod*> activeMods = getChosenMods();
	const bool anyChange = (activeMods != modManager.getActiveMods());
	if (anyChange && !dryRun)
	{
		changeActiveMods(activeMods);
	}
	return anyChange;
}

void ModsMenu::goBack()
{
	mInfoOverlay.mShouldBeVisible = false;

	if (applyModChanges(true))	// Dry run only to see if there's any change at all
	{
		mApplyingChangesFrameCounter = 4;
		mState = State::APPLYING_CHANGES;
	}
	else
	{
		playMenuSound(0xad);
		mMenuBackground->openMainMenu();
		mState = State::FADE_TO_MENU;
	}
}

GameMenuEntry* ModsMenu::getSelectedGameMenuEntry()
{
	GameMenuEntries& menuEntries = mTabs[mActiveTab].mMenuEntries;
	if (menuEntries.mSelectedEntryIndex >= 0 && menuEntries.mSelectedEntryIndex < (int)menuEntries.size())
	{
		return &menuEntries[menuEntries.mSelectedEntryIndex];
	}
	return nullptr;
}

#if defined(PLATFORM_3DS)
n3ds::friends::Place ModsMenu::getPlace() const
{
	using n3ds::friends::Place;
	if (mGameBanana.isOpen() && mGameBanana.isDownloading())
		return Place::MOD_DOWNLOAD;
	return (mGameBanana.isOpen() || mWifiOpen || mOpening != Opening::NONE) ? Place::MOD_BROWSER : Place::MODS;
}

void ModsMenu::openWithInternet(bool gameBanana)
{
	// Local wireless ends with that, so friends nearby get to know first why this console goes quiet
	if (!mInternetUsed && n3ds::friends::shouldSayGoodbye())
	{
		mOpening = gameBanana ? Opening::GAMEBANANA : Opening::WIFI;
		mOpeningTime = 0.0f;
	}
	else if (gameBanana)
	{
		openGameBanana();
	}
	else
	{
		openWifi();
	}
}

void ModsMenu::openWifi()
{
	// Changes made in the list so far count first, so the list can be rebuilt with the new mods
	applyModChanges();

	mInternetUsed = true;
	mWifiOpen = true;
	mWifiTime = 0.0f;
	mWifiInstalls = 0;
	mWifiAddress.clear();
	mWifiQrSize = 0;
	updateWifiModList();

	mWifiRetryTime = 0.0f;
	startWifiServer();
}

void ModsMenu::startWifiServer()
{
	Sockets::startupSockets();
	if (n3ds::internet::needsNewSockets())
		EngineServerClient::instance().renewNetwork();
	const uint32 ip = (uint32)gethostid();		// The 3DS's own address in the Wi-Fi (0 without a connection)
	if (!n3ds::internet::isConnected())
		n3ds::internet::request();
	const std::string appData = WString(Configuration::instance().mAppDataPath).toStdString();
	n3ds::modserver::start(WString(ModManager::instance().getModsBasePath()).toStdString(), appData, (ip == 0xffffffff) ? 0 : ip);
}

void ModsMenu::updateWifiModList()
{
	// For the web page's list: in the order of the Mods menu, active ones (highest priority first) and then the others
	ModManager& modManager = ModManager::instance();
	std::string json = "[";
	const std::vector<Mod*>& activeMods = modManager.getActiveMods();
	std::vector<Mod*> ordered(activeMods.rbegin(), activeMods.rend());
	std::vector<Mod*> others;
	for (Mod* mod : modManager.getAllMods())
	{
		if (std::find(activeMods.begin(), activeMods.end(), mod) == activeMods.end())
			others.push_back(mod);
	}
	std::sort(others.begin(), others.end(), [](const Mod* a, const Mod* b) { return (a->mDisplayName < b->mDisplayName); } );
	ordered.insert(ordered.end(), others.begin(), others.end());
	for (const Mod* mod : ordered)
	{
		const bool active = (std::find(activeMods.begin(), activeMods.end(), mod) != activeMods.end());
		json += std::string((json.size() > 1) ? "," : "") + "{\"name\":\"" + n3ds::modserver::escapeJson(mod->mDisplayName) + "\",\"folder\":\"" +
				n3ds::modserver::escapeJson(WString(mod->mLocalDirectory).toStdString()) + "\",\"active\":" + (active ? "true" : "false") + "}";
	}
	json += "]";
	n3ds::modserver::setInstalledModsJson(json);
}

void ModsMenu::activateInstalledMods(const std::vector<std::string>& folders)
{
	// Like the PC mod patcher: new mods get turned on, with the highest priority
	ModManager& modManager = ModManager::instance();
	modManager.rescanMods();
	std::vector<Mod*> activeMods = modManager.getActiveMods();
	bool anyChange = false;
	for (const std::string& folder : folders)
	{
		const std::wstring localDirectory = WString(folder).toStdWString();		// Empty after several mods at once: those are for the player to turn on
		for (Mod* mod : modManager.getAllMods())
		{
			if (mod->mLocalDirectory != localDirectory)
				continue;
			if (mod->mState == Mod::State::FAILED)
			{
				RMX_LOG_INFO("Mods: '" << folder << "' can't be turned on: " << mod->mFailedMessage);
				break;
			}
			if (n3ds::modorder::isTemplate(*mod))
			{
				RMX_LOG_INFO("Mods: '" << folder << "' is only for making characters, so it stays off");
				break;
			}
			activeMods.erase(std::remove(activeMods.begin(), activeMods.end(), mod), activeMods.end());
			activeMods.push_back(mod);
			anyChange = true;
			break;
		}
		++mWifiInstalls;
	}
	if (anyChange)
		changeActiveMods(activeMods);
	updateWifiModList();
}

void ModsMenu::updateWifi(float timeElapsed)
{
	mWifiTime += timeElapsed;
	std::string folder;
	while (n3ds::modserver::takeInstalledMod(folder))
	{
		playMenuSound(0x63);
		activateInstalledMods(std::vector<std::string>(1, folder));
	}

	// After local wireless was used, it takes the 3DS some seconds to get back into the Wi-Fi, and it has to be asked for it
	mWifiRetryTime += timeElapsed;
	if (mWifiRetryTime >= 1.0f)
	{
		mWifiRetryTime = 0.0f;
		if (n3ds::modserver::getStatus().mState == n3ds::modserver::Status::State::NO_WIFI)
			startWifiServer();
	}

	const n3ds::modserver::Status status = n3ds::modserver::getStatus();
	if (status.mAddress != mWifiAddress)
	{
		mWifiAddress = status.mAddress;
		const n3ds::qrcode::Code code = n3ds::qrcode::encode(mWifiAddress);
		mWifiQrSize = code.mSize;
		mWifiQrModules = code.mModules;
	}

	// X: the SD card may have archives already
	const bool isUnpacking = (status.mState == n3ds::modserver::Status::State::UNPACKING || status.mState == n3ds::modserver::Status::State::RECEIVING);
	if (mWifiTime > 0.2f && InputManager::instance().getController(0).X.justPressed() && !isUnpacking)
	{
		n3ds::modserver::stop();
		mWifiOpen = false;
		playMenuSound(0x63);
		openArchives(true);
		return;
	}

	// B: done (not while a mod is being unpacked, that has to finish first)
	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	if (mWifiTime > 0.2f && (keys.B.justPressed() || keys.Back.justPressed() || keys.Start.justPressed()) && status.mState != n3ds::modserver::Status::State::UNPACKING)
	{
		n3ds::modserver::stop();
		mWifiOpen = false;
		playMenuSound(0xad);
		if (mWifiInstalls > 0)
			reloadAfterInstalls();
	}
}

void ModsMenu::openArchives(bool afterWifi)
{
	if (!afterWifi)
	{
		applyModChanges();
		mWifiInstalls = 0;
	}
	mArchives.open(WString(ModManager::instance().getModsBasePath()).toStdString(), WString(Configuration::instance().mAppDataPath).toStdString());
}

void ModsMenu::updateArchives(float timeElapsed)
{
	mArchives.update(timeElapsed);
	std::string folder;
	while (mArchives.takeInstalledMod(folder))
		mInstalledFolders.push_back(folder);
	if (!mArchives.isOpen())
		startReloadAfterInstalls();
}

void ModsMenu::startReloadAfterInstalls()
{
	if (!mInstalledFolders.empty())
		mReloadFrameCounter = 4;
	else if (mWifiInstalls > 0)
		reloadAfterInstalls();
}

void ModsMenu::reloadAfterInstalls()
{
	// The new mods into the lists
	mModEntries.clear();
	initialize();
	refreshControlsDisplay();
}

Mod* ModsMenu::getModInDetails()
{
	GameMenuEntries& menuEntries = mTabs[mActiveTab].mMenuEntries;
	if (!mInfoOverlay.mShouldBeVisible || !menuEntries.hasSelected() || !menuEntries.selected().is<ModMenuEntry>())
		return nullptr;
	return mModEntries[menuEntries.selected().mData].mMod;
}

void ModsMenu::askToUninstall(Mod& mod)
{
	mUninstall = Uninstall::ASKING;
	mUninstallMod = &mod;
	mUninstallText = "\"" + mod.mDisplayName + "\" gets deleted from the SD card.";

	// Whatever goes along with it, or doesn't work without it
	const std::string modsDirectory = WString(ModManager::instance().getModsBasePath()).toStdString();
	const std::string path = n3ds::ModRemover::getPathToRemove(modsDirectory, WString(mod.mLocalDirectory).toStdString());
	const uint64 idHash = rmx::getMurmur2_64(mod.mUniqueID);
	std::string alsoGone;
	std::string needIt;
	for (const Mod* other : ModManager::instance().getAllMods())
	{
		if (other == &mod)
			continue;
		if (!path.empty() && String(WString(other->mLocalDirectory).toStdString() + "/").startsWith(path + "/"))
			alsoGone += (alsoGone.empty() ? "\"" : ", \"") + other->mDisplayName + "\"";
		else if (std::any_of(other->mOtherModInfos.begin(), other->mOtherModInfos.end(), [&](const Mod::OtherModInfo& info) { return info.mIsRequired && info.mModIDHash == idHash; }))
			needIt += (needIt.empty() ? "\"" : ", \"") + other->mDisplayName + "\"";
	}
	if (!alsoGone.empty())
		mUninstallText += " So does " + alsoGone + ", it's in the same file.";
	if (!needIt.empty())
		mUninstallText += " Careful, it's needed for " + needIt + "!";
}

void ModsMenu::updateUninstall()
{
	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	switch (mUninstall)
	{
		case Uninstall::ASKING:
		{
			if (keys.A.justPressed())
			{
				playMenuSound(0x63);
				mUninstall = Uninstall::STARTING;
				mUninstallFrameCounter = 4;
			}
			else if (keys.B.justPressed())
			{
				playMenuSound(0xad);
				mUninstall = Uninstall::NONE;
			}
			break;
		}

		case Uninstall::STARTING:
		{
			if (--mUninstallFrameCounter > 1)		// The box saying so has to be on the screen first
				break;

			// Turn it off, so nothing of it is in use any more
			std::vector<Mod*> activeMods = getChosenMods();
			activeMods.erase(std::remove(activeMods.begin(), activeMods.end(), mUninstallMod), activeMods.end());
			if (activeMods != ModManager::instance().getActiveMods())
				changeActiveMods(activeMods);

			const std::string modsDirectory = WString(ModManager::instance().getModsBasePath()).toStdString();
			const std::string path = n3ds::ModRemover::getPathToRemove(modsDirectory, WString(mUninstallMod->mLocalDirectory).toStdString());
			ModManager::instance().tryRemoveZipFileProvider(String(path).toStdWString());
			if (mModRemover.start(modsDirectory, path))
			{
				RMX_LOG_INFO("Mods: uninstalling '" << path << "', " << mModRemover.getTotal() << " files and folders");
				mUninstall = Uninstall::REMOVING;
			}
			else
			{
				RMX_LOG_INFO("Mods: '" << WString(mUninstallMod->mLocalDirectory).toStdString() << "' can't be uninstalled");
				mUninstallText = "\"" + mUninstallMod->mDisplayName + "\" can't be deleted. Is the SD card's write protection on?";
				finishUninstall();
				mUninstall = Uninstall::FAILED;
			}
			break;
		}

		case Uninstall::REMOVING:
		{
			if (!mModRemover.update(12))
			{
				playMenuSound(0x4b);
				finishUninstall();
				mUninstall = Uninstall::NONE;
			}
			break;
		}

		default:
		{
			if (keys.A.justPressed() || keys.B.justPressed())
			{
				playMenuSound(0xad);
				mUninstall = Uninstall::NONE;
			}
			break;
		}
	}
}

void ModsMenu::finishUninstall()
{
	// Everything that knows the mod goes before the mod itself does, and the list stays where it was
	const size_t activeTab = mActiveTab;
	const int selected = mTabs[activeTab].mMenuEntries.mSelectedEntryIndex;
	for (Tab& tab : mTabs)
		tab.mMenuEntries.clear();
	mModEntries.clear();
	mModResources.clear();
	mUninstallMod = nullptr;
	reloadAfterInstalls();
	if (mHasAnyMods && !mTabs[activeTab].mMenuEntries.empty())
	{
		mActiveTab = activeTab;
		mTabs[activeTab].mMenuEntries.mSelectedEntryIndex = std::min(std::max(selected, 0), (int)mTabs[activeTab].mMenuEntries.size() - 1);
	}
	refreshControlsDisplay();
}

void ModsMenu::renderMessageBox(Drawer& drawer, const std::string& title, const std::string& text, const std::string& buttons)
{
	const Color yellow(1.0f, 0.85f, 0.3f);
	std::vector<std::wstring> lines;
	global::mOxyfontSmall.wordWrapText(lines, 292, String(text));
	const int height = 66 + (int)lines.size() * 13;
	const Recti rect(40, 108 - height / 2, 320, height);
	DrawerHelper::drawBorderedRect(drawer, rect, 1, Color(1.0f, 0.82f, 0.2f, 0.95f), Color(0.07f, 0.1f, 0.22f, 0.97f));
	drawer.printText(global::mOxyfontRegular, Recti(rect.x, rect.y + 10, rect.width, 12), title, 5, yellow);
	for (size_t k = 0; k < lines.size(); ++k)
		drawer.printText(global::mOxyfontSmall, Recti(rect.x + 14, rect.y + 32 + (int)k * 13, 0, 10), WString(lines[k]), 1);
	drawer.printText(global::mOxyfontSmall, Recti(rect.x, rect.y + rect.height - 20, rect.width, 10), buttons, 5, yellow);
}

void ModsMenu::openGameBanana()
{
	// Changes made in the list so far count first, so the list can be rebuilt with the new mods
	applyModChanges();
	mWifiInstalls = 0;
	mInternetUsed = true;
	const std::string appData = WString(Configuration::instance().mAppDataPath).toStdString();
	mGameBanana.open(WString(ModManager::instance().getModsBasePath()).toStdString(), appData);
	AudioOut::instance().setModBrowserMusic();
}

void ModsMenu::updateGameBanana(float timeElapsed)
{
	mGameBanana.update(timeElapsed);
	AudioOut::instance().keepMenuMusic();

	// Mods installed from there get turned on (like the PC mod patcher does)
	std::string folder;
	while (mGameBanana.takeInstalledMod(folder))
		mInstalledFolders.push_back(folder);

	if (!mGameBanana.isOpen())
	{
		AudioOut::instance().setMenuMusic(0x2f);
		startReloadAfterInstalls();
	}
}

void ModsMenu::renderWifi(Drawer& drawer)
{
	if (!mWifiOpen)
		return;

	const n3ds::modserver::Status status = n3ds::modserver::getStatus();
	const float alpha = std::min(mWifiTime / 0.15f, 1.0f);
	drawer.drawRect(Rectf(0.0f, 0.0f, 400.0f, 240.0f), Color(0.0f, 0.0f, 0.0f, 0.6f * alpha));
	const Recti panel(12, 20, 376, 184);
	drawer.drawRect(Rectf(panel), Color(0.07f, 0.10f, 0.22f, alpha));
	drawer.drawRect(Rectf((float)panel.x, (float)panel.y, (float)panel.width, 2.0f), Color(0.4f, 0.6f, 1.0f, alpha));
	drawer.drawRect(Rectf((float)panel.x, (float)(panel.y + panel.height - 2), (float)panel.width, 2.0f), Color(0.4f, 0.6f, 1.0f, alpha));
	drawer.printText(global::mSonicFontB, Recti(panel.x + 12, panel.y + 9, 0, 10), "INSTALL MODS OVER WI-FI", 1, Color(0.6f, 0.8f, 1.0f, alpha));

	const Color white(1.0f, 1.0f, 1.0f, alpha);
	const Color gray(0.7f, 0.75f, 0.85f, alpha);
	const Color yellow(1.0f, 0.85f, 0.3f, alpha);
	int textX = panel.x + 14;
	int y = panel.y + 34;

	if (status.mState == n3ds::modserver::Status::State::NO_WIFI || status.mState == n3ds::modserver::Status::State::STOPPED)
	{
		drawer.printText(global::mOxyfontRegular, Recti(textX, y, 0, 10), "The 3DS isn't connected to Wi-Fi.", 1, white);
		drawer.printText(global::mOxyfontSmall, Recti(textX, y + 24, 0, 10), "Turn on wireless (the switch or the HOME Menu), make sure", 1, gray);
		drawer.printText(global::mOxyfontSmall, Recti(textX, y + 38, 0, 10), "the 3DS has an Internet connection set up in System", 1, gray);
		drawer.printText(global::mOxyfontSmall, Recti(textX, y + 52, 0, 10), "Settings, then come back here and try again.", 1, gray);
	}
	else
	{
		// The QR code with the address, on white
		if (mWifiQrSize > 0)
		{
			const int module = 3;
			const int quiet = 2 * module;
			const int size = mWifiQrSize * module + quiet * 2;
			const int qx = panel.x + 12;
			const int qy = panel.y + 30;
			drawer.drawRect(Rectf((float)qx, (float)qy, (float)size, (float)size), Color(1.0f, 1.0f, 1.0f, alpha));
			for (int row = 0; row < mWifiQrSize; ++row)
			{
				for (int column = 0; column < mWifiQrSize; )
				{
					if (!mWifiQrModules[(size_t)(row * mWifiQrSize + column)])
					{
						++column;
						continue;
					}
					const int start = column;
					while (column < mWifiQrSize && mWifiQrModules[(size_t)(row * mWifiQrSize + column)])
						++column;
					drawer.drawRect(Rectf((float)(qx + quiet + start * module), (float)(qy + quiet + row * module), (float)((column - start) * module), (float)module), Color(0.0f, 0.0f, 0.0f, alpha));
				}
			}
			textX = qx + size + 12;
		}

		drawer.printText(global::mOxyfontSmall, Recti(textX, y, 0, 10), "On your phone or PC, in the same", 1, white);
		drawer.printText(global::mOxyfontSmall, Recti(textX, y + 13, 0, 10), "Wi-Fi, scan the code or open:", 1, white);
		drawer.printText(global::mOxyfontRegular, Recti(textX, y + 32, 0, 10), String(status.mAddress), 1, yellow);
		drawer.printText(global::mOxyfontSmall, Recti(textX, y + 52, 0, 10), "Then pick a mod's .zip/.rar/.7z. It's", 1, gray);
		drawer.printText(global::mOxyfontSmall, Recti(textX, y + 65, 0, 10), "unpacked and turned on right away.", 1, gray);

		// What's going on
		std::string line;
		Color lineColor = white;
		if (status.mState == n3ds::modserver::Status::State::RECEIVING)
		{
			const int percent = (status.mTotalBytes > 0) ? (int)(status.mBytes * 100 / status.mTotalBytes) : 0;
			line = "Receiving " + status.mFileName + "... " + std::to_string(percent) + "%";
		}
		else if (status.mState == n3ds::modserver::Status::State::UNPACKING)
		{
			line = "Unpacking... " + std::to_string(status.mFilesDone) + " of " + std::to_string(status.mFilesTotal) + " files";
		}
		else if (!status.mLastMessage.empty())
		{
			line = status.mLastMessage;
			lineColor = status.mLastSuccess ? Color(0.55f, 0.9f, 0.55f, alpha) : Color(1.0f, 0.55f, 0.55f, alpha);
			if (status.mLastSuccess && !status.mLastWarnings.empty())
				line += " - see the warning in the browser";
		}
		if (!line.empty())
		{
			// In two lines if it's long
			const size_t maxChars = 58;
			const int lineY = panel.y + panel.height - 46;
			if (line.size() > maxChars)
			{
				size_t cut = line.rfind(' ', maxChars);
				if (cut == std::string::npos)
					cut = maxChars;
				drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, lineY, 0, 10), String(line.substr(0, cut)), 1, lineColor);
				drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, lineY + 13, 0, 10), String(line.substr(std::min(cut + 1, line.size()), maxChars)), 1, lineColor);
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, lineY + 6, 0, 10), String(line), 1, lineColor);
			}
		}
	}

	const bool busy = (status.mState == n3ds::modserver::Status::State::UNPACKING);
	drawer.printText(global::mOxyfontTiny, Recti(panel.x + panel.width - 12, panel.y + panel.height - 14, 0, 10), busy ? "Please wait..." : "X: from the SD card instead    B: done", 3, gray);
	drawer.performRendering();
}
#endif
