/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/mods/ModResources.h"
#include "sonic3air/menu/mods/ModsStartPage.h"
#if defined(PLATFORM_3DS)
	#include "sonic3air/menu/mods/N3DSArchivePicker.h"
#include "sonic3air/menu/mods/N3DSGameBananaBrowser.h"
#endif

class MenuBackground;
class Mod;
class ModMenuEntry;


class ModsMenu : public GameMenuBase
{
public:
	ModsMenu(MenuBackground& menuBackground);
	~ModsMenu();

	virtual BaseState getBaseState() const override;
	virtual void setBaseState(BaseState baseState) override;
	virtual void onFadeIn() override;
	virtual bool canBeRemoved() override;

	virtual void initialize() override;
	virtual void deinitialize() override;
	virtual void keyboard(const rmx::KeyboardEvent& ev) override;
	virtual void textinput(const rmx::TextInputEvent& ev) override;
	virtual void update(float timeElapsed) override;
	virtual void render() override;

private:
	enum class State
	{
		INACTIVE,
		APPEAR,
		SHOW,
		APPLYING_CHANGES,
		FADE_TO_MENU
	};

private:
	void refreshAllDependencies();
	void clearDependencies(ModMenuEntry& modMenuEntry);
	void refreshDependencies(ModMenuEntry& modMenuEntry, size_t modIndex);

	void refreshControlsDisplay();
	int getInfoOverlayHeight() const;

	void changeActiveMods(const std::vector<Mod*>& activeMods);
	bool applyModChanges(bool dryRun = false);
	void goBack();

#if defined(PLATFORM_3DS)
	// Installing mods over Wi-Fi (see N3DSModServer.h)
	void openWifi();
	void openArchives(bool afterWifi = false);
	void updateArchives(float timeElapsed);
	void startWifiServer();
	void updateWifi(float timeElapsed);
	void renderWifi(Drawer& drawer);
	void activateInstalledMod(const std::string& folder);
	void updateWifiModList();
	void openGameBanana();
	void updateGameBanana(float timeElapsed);
	void reloadAfterInstalls();
#endif
	GameMenuEntry* getSelectedGameMenuEntry();

private:
	MenuBackground* mMenuBackground = nullptr;
	ModsStartPage mModsStartPage;
	GameMenuControlsDisplay mGameMenuControlsDisplay;

	std::map<Mod*, ModResources> mModResources;

	struct ModEntry
	{
		Mod* mMod = nullptr;
		ModResources* mModResources = nullptr;
		bool mMakeActive = false;
	};
	std::vector<ModEntry> mModEntries;
	bool mHasAnyMods = false;

	struct Tab
	{
		GameMenuEntries mMenuEntries;
		GameMenuScrolling mScrolling;
	};
	Tab mTabs[2];
	size_t mActiveTab = 0;
	float mActiveTabAnimated = 0.0f;

	struct InfoOverlay
	{
		bool mShouldBeVisible = false;
		float mVisibility = 0.0f;
		Mod* mShownMod = nullptr;
		std::vector<std::wstring> mDescriptionLines;
	};
	InfoOverlay mInfoOverlay;

	State mState = State::INACTIVE;
	float mFadeInDelay = 0.0f;
	uint32 mApplyingChangesFrameCounter = 0;
	bool mInMovementMode = false;

#if defined(PLATFORM_3DS)
	ArchivePicker mArchives;			// Mods' archives that are on the SD card already
	bool mWifiOpen = false;
	float mWifiRetryTime = 0.0f;
	float mWifiTime = 0.0f;
	int mWifiInstalls = 0;
	std::string mWifiAddress;			// For which the QR code was made
	std::vector<bool> mWifiQrModules;
	int mWifiQrSize = 0;
	GameBananaBrowser mGameBanana;		// Browsing and installing mods from GameBanana
#endif
};
