/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "sonic3air/menu/GameMenuBase.h"

class MenuBackground;


class TimeAttackMenu : public GameMenuBase
{
public:
	TimeAttackMenu(MenuBackground& menuBackground);
	~TimeAttackMenu();

	virtual BaseState getBaseState() const override;
	virtual void setBaseState(BaseState baseState) override;
	virtual void onFadeIn() override;
	virtual bool canBeRemoved() override;

	virtual void initialize() override;
	virtual void deinitialize() override;
	virtual void keyboard(const rmx::KeyboardEvent& ev) override;
	virtual void update(float timeElapsed) override;
	virtual void render() override;

private:
	enum class State
	{
		INACTIVE,
		APPEAR,
		SHOW,
		FADE_TO_MENU,
		FADE_TO_GAME
	};

private:
	void triggerStartGame();
	void startGame();
	void backToMainMenu();

#if defined(PLATFORM_3DS)
	// Swapping ghosts with a friend nearby, by local wireless
	void startGhostSwap();
	void updateGhostSwap(bool accept, bool back);
	void renderGhostSwap();
#endif

private:
	MenuBackground* mMenuBackground = nullptr;

	GameMenuEntries mMenuEntries;
	GameMenuEntry* mZoneEntry = nullptr;
	GameMenuEntry* mActEntry = nullptr;
	GameMenuEntry* mCharacterEntry = nullptr;

	State mState = State::INACTIVE;
	int mPreferredAct = 0;	// 0 or 1

	std::vector<std::string> mBestTimes;
	uint8 mBestTimesForCharacters = 0xff;
	uint16 mBestTimesForZoneAct = 0xffff;

#if defined(PLATFORM_3DS)
	std::vector<std::pair<std::string, std::string>> mFriendTimes;	// Names and times of the friends' ghosts for this act and character
	bool mGhostSwapActive = false;
	bool mGhostSwapHandled = false;		// The result was looked at, and the friend's ghost saved
	bool mGhostSwapSuccess = false;
	bool mGhostSwapSentOwn = false;		// There was a run to share
	std::string mGhostSwapHeadline;
	std::string mGhostSwapText;
#endif
};
