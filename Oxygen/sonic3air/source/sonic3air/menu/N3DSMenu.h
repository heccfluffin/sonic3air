/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the "3DS" menu, where Play Coins can be spent on bottom screen themes, secrets and a starting shield.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSCalendar.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/data/N3DSSaveEmeralds.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSShop.h"

class MenuBackground;
namespace n3ds  { namespace quiz { class Show; } namespace capsules { class Show; } namespace melon { class Show; } namespace boxing { class Show; } namespace spygame { class Show; } }


class N3DSMenu : public GameMenuBase
{
public:
	N3DSMenu(MenuBackground& menuBackground);
	~N3DSMenu();

	virtual BaseState getBaseState() const override;
	virtual void setBaseState(BaseState baseState) override;
	virtual void onFadeIn() override;
	virtual bool canBeRemoved() override;

	virtual void initialize() override;
	virtual void deinitialize() override;
	virtual void keyboard(const rmx::KeyboardEvent& ev) override;
	virtual void update(float timeElapsed) override;
	virtual void render() override;

	// Creates the icons (some come from the game data on the SD card) ahead of time, during startup: the SD card sometimes
	// takes seconds to respond, which froze the game when the menu got opened for the first time
	void preload();

	bool coversEverything() const  { return (mState == State::QUIZ || mState == State::SPYGAME || mState == State::CAPSULES || mState == State::MELON || mState == State::BOXING) && mQuizFade >= 1.0f; }		// Nothing of the menu's background can be seen
	inline bool isInQuiz() const  { return mState == State::QUIZ; }		// For the friends' lists
	const n3ds::spygame::Show* getSpyShow() const  { return (mState == State::SPYGAME) ? mSpyShow.get() : nullptr; }

private:
	enum class State
	{
		INACTIVE,
		APPEAR,
		SHOW,
		CONFIRM,		// Asking whether to buy the selected item
		POSTCARD,		// Looking at a postcard of the journal, big
		STATS,			// The journal's numbers, all on one page
		SWAP,			// Swapping postcards with a friend nearby, by local wireless
		TEAM,			// Meeting the partner for the Team Challenge, by local wireless
		WHATSNEW,		// What's New: what changed in each build
		CREDITS,		// Who made this
		CALENDAR,		// The challenge calendar
		QUIZ,			// Robotnik's Quiz
		SPYGAME,		// Eggspionage
		CAPSULES,		// Robotnik's capsule machine
		MELON,			// The Mean Melon Machine
		BOXING,			// Wawario's title match
		FADE_TO_MENU,
		FADE_TO_GAME	// Starting the Chaos Challenge
	};

	struct Tab
	{
		enum Id
		{
			THEMES	= 0,
			SECRETS	= 1,
			SHIELD	= 2,
			JOURNAL	= 3,
			CHALLENGE = 4,		// Doctor Robotnik's Daily Challenge
			MODES = 5,			// Eggspionage, the Act Machine and all the other ones
			FRIENDS = 6			// Who's nearby, and what they're playing
		};
		GameMenuEntries mMenuEntries;
	};

	static bool isChallengeTab(size_t tab)	{ return (tab == Tab::CHALLENGE || tab == Tab::MODES); }		// They share what's in them

	struct Item
	{
		std::string mName;
		int mPrice = 0;					// What it costs now, with a voucher if there's one
		bool mOwned = false;
		bool mVoucher = false;			// The price includes a voucher
	};

private:
	void rebuildTabs();
	void rebuildFriendsTab();
	void updateFriendsTab();
	void onAcceptFriend(size_t index);
	void askForNickname();
	void goBack();
	void onAccept();
	void buySelected();
	void updateThemePreview();
	bool getItem(size_t tabIndex, uint32 data, Item& outItem) const;
	void showMessage(const std::string& text, bool isError);
	void renderConfirmation(float alpha);
	void openPostcard();
	void renderPostcard(float alpha);
	void updateSwap(bool accept, bool back);
	void renderSwap(float alpha);
	void startTeamMeeting();
	void startChaosChallenge();
	void fadeToChallenge();
	const n3ds::saveemeralds::Save* getEmeraldSave(uint32 card);
	void giveEmeralds(uint32 card);
	void updateTeamMeeting(bool accept, bool back);
	void renderTeamMeeting(float alpha);
	void renderStats(float alpha);
	void openWhatsNew();
	void renderWhatsNew(float alpha);
	void startQuiz();
	void startMelon();
	void startBoxing();
	void startSpyGame(bool isHunt = false);
	void startCapsules();
	void updateCredits(float timeElapsed, bool accept, bool back);
	void renderCredits(float alpha);
	const DrawerTexture& getSparkTexture(int frame);
	void createRobotnik();
	void updateJournalAnimations(float timeElapsed);
	void createIcons();

	// Reading from the SD card and system storage happens on the background thread (it can take a second at times)
	struct CustomThemeThumbnail
	{
		std::string mName;				// File name (UTF-8)
		long long mSize = 0;			// For telling whether the file changed since the last scan
		long long mModified = 0;
		std::vector<uint32> mPixels;	// 64 x 48, ABGR
	};
	void startBackgroundLoading();
	static void scanCustomThemesFolder(const std::vector<CustomThemeThumbnail>& previous, std::vector<CustomThemeThumbnail>& outThemes);
	void applyCustomThemes(std::vector<CustomThemeThumbnail>&& themes);

private:
	MenuBackground* mMenuBackground = nullptr;

	GameMenuEntries mTabMenuEntries;
	static const int NUM_TABS = 7;
	Tab mTabs[NUM_TABS];
	size_t mActiveTab = 0;
	float mActiveTabAnimated = 0.0f;
	GameMenuEntries* mActiveMenu = &mTabMenuEntries;

	State mState = State::INACTIVE;
	GameMenuScrolling mScrolling;

	std::vector<n3ds::friends::Friend> mFriends;	// As shown on the Friends tab, one card each

	uint8 mChaosCharacters = 1;		// Who plays the Chaos Challenge, as in the game: 0 Sonic & Tails, 1 Sonic, 2 Tails, 3 Knuckles
	std::vector<n3ds::saveemeralds::Save> mEmeraldSaves;	// The saves that could get the Chaos Emeralds won in the Chaos Challenge
	int mEmeraldSlot = -1;			// The one chosen
	std::vector<n3ds::saveemeralds::Save> mSuperEmeraldSaves;	// The same for the Super Emeralds from Doom challenges
	int mSuperEmeraldSlot = -1;
	bool mStartingRush = false;		// The act that gets started is the Ring Rush's
	bool mStartingGoalHunt = false;	// Or the Secret Goal's
	bool mStartingZoneHunt = false;	// Or Hide and Seek's, inside of a zone
	bool mZoneHuntTogether = false;
	int mZoneHuntChoice = -1;		// Which zone, or any
	uint32 mQuizChoice = 0;			// For the quiz: 0 is the show of the day, 1 the endless one
	std::unique_ptr<n3ds::quiz::Show> mQuizShow;	// While it's on
	std::unique_ptr<n3ds::spygame::Show> mSpyShow;
	float mQuizFade = 0.0f;			// Also for the capsule machine
	std::unique_ptr<n3ds::capsules::Show> mCapsuleShow;
	std::unique_ptr<n3ds::melon::Show> mMelonShow;
	std::unique_ptr<n3ds::boxing::Show> mBoxingShow;
	uint32 mBoxingChoice = 0;		// Who goes into the ring with Wawario
	uint32 mZoneChoice = 0;			// The same for a full zone from it
	uint32 mMachineChoice = 0;		// For the Act Machine: 0 is any zone, then the themes of the made-up acts
	uint32 mPracticeChoice = 0;		// For Doom practice: 0 is any act, 1 only the escape, then the acts
	int mSwapChallengeSlot = -1;	// The challenge chosen for "New Challenge" (bought after the confirmation)

	int mPlayCoins = -1;			// -1 if they could not be read
	bool mPlayCoinsLoading = false;	// Still being read in the background
	std::string mPreviewedTheme;	// Theme currently shown on the bottom screen as preview ("t<number>" or "c<file name>")

	// The player's own background pictures from the themes folder on the SD card
	static const int MAX_CUSTOM_THEMES = 12;
	std::vector<std::string> mCustomThemes;		// File names (UTF-8)
	DrawerTexture mCustomIcons[MAX_CUSTOM_THEMES];	// Thumbnails
	std::vector<CustomThemeThumbnail> mThumbnailCache;	// From the last scan, so unchanged pictures aren't decoded again
	bool mScanRunning = false;

	std::string mMessage;			// Short feedback at the bottom, like "Not enough Play Coins"
	bool mMessageIsError = false;
	float mMessageTimeout = 0.0f;

	// Pixel art icons of the themes (in each theme's two colors), and the game's monitors for the shields
	bool mIconsCreated = false;
	DrawerTexture mThemeIcons[n3ds::shop::_NUM_THEMES];		// Sized by the theme count (a fixed size here once overflowed when themes were added)
	DrawerTexture mShieldIcons[n3ds::shop::_NUM_SHIELDS];
	bool mHasShieldIcons = false;

	// Journal: the stamps (the game's monitors with an icon), an unopened one, and icons for the numbers
	static const int NUM_JOURNAL_ICONS = 7;
	DrawerTexture mStampIcons[7];
	DrawerTexture mStampEmpty;
	DrawerTexture mJournalIcons[NUM_JOURNAL_ICONS];
	bool mHasJournalIcons = false;

	// What's New: its text in lines as they're shown (laid out when the page opens), and how far it's scrolled down
	struct WhatsNewLine
	{
		std::string mText;
		std::string mRightText;		// The date, next to a build
		enum class Kind { BUILD, TOPIC, HEADLINE, POINT, POINT_CONTINUED, SMALL_GAP, GAP } mKind = Kind::POINT;
		int mIndent = 0;
	};
	std::vector<WhatsNewLine> mWhatsNewLines;
	int mWhatsNewScroll = 0;
	int getWhatsNewHeight(size_t line) const;
	int getWhatsNewMaxScroll() const;

	DrawerTexture mSparkTextures[3];
	bool mHasSparkTextures = false;
	float mCreditsTime = 0.0f;
	n3ds::ChallengeCalendar mCalendar;
	float mSparkJump = 0.0f;		// Seconds left of it
	int mSparkJumps = 0;
	int mSparkHint = 0;				// Which one the spark tells on the last page, 0 = it only says that it has some
	float mSparkHintTime = 0.0f;
	int mCreditsPage = 0;

	// Sonic's move sprites for the Drop Dash and Super Peel-Out secrets (animated)
	DrawerTexture mDropDashFrames[2];
	DrawerTexture mPeelOutFrames[4];
	bool mHasMoveSprites = false;

	// The postcard being looked at: its view of the zone picture, doubled in size when drawn
	bool mSwapResultHandled = false;		// The swap's result went into the journal
	bool mTeamResultHandled = false;		// The same for the Team Challenge
	bool mTeamMeetingSuccess = false;
	std::string mTeamHeadline;
	std::string mTeamText;
	int mSelectSwappedPostcard = -1;		// After a swap: show the new one in the album
	DrawerTexture mPostcardPicture;
	bool mHasPostcardPicture = false;
	DrawerTexture mAlbumFunnyPicture;		// The funny postcard shown in the album, if any
	std::string mAlbumFunnyName;			// Which one is loaded into it
	bool mHasAlbumFunnyPicture = false;

	// Little animations in the journal, played when its tab is first shown after the menu opened: the day's new stamp
	// pops open, and a new postcard drops into the album (also the welcome postcard, the first time the journal is opened)
	bool mPendingStampAnimation = false;
	bool mPendingPostcardAnimation = false;
	float mJournalAnimationTime = -1.0f;	// Seconds since the animations started, -1 when none plays
	float mStampAnimationStart = -1.0f;		// When each one starts in that time, -1 if it's not part of it
	float mPostcardAnimationStart = -1.0f;
	bool mStampSoundPlayed = false;
	bool mPostcardSoundPlayed = false;

	// Doctor Robotnik in his Egg Mobile, drawn from the player's ROM when the challenge tab is first shown: head talking (2 frames),
	// hurt and defeated; and the game's monitors for the challenges (with his face, and broken once beaten)
	enum RobotnikSprite { ROBOTNIK_EGG_MOBILE_TALK1 = 0, ROBOTNIK_EGG_MOBILE_TALK2, ROBOTNIK_EGG_MOBILE_HURT, ROBOTNIK_EGG_MOBILE_DEFEATED,
						  ROBOTNIK_MAD, ROBOTNIK_EGG_MOBILE_EMPTY, NUM_ROBOTNIK_SPRITES };
	bool mRobotnikOnFoot = false;		// Out of his Egg Mobile, to stomp
	float mRobotnikSwitchTime = -10.0f;	// When he last jumped out of it or back in
	DrawerTexture mRobotnik[NUM_ROBOTNIK_SPRITES];
	DrawerTexture mDust[8];				// The game's spin dash dust, 4 frames, then mirrored
	DrawerTexture mRobotnikMad[3];		// On foot, his mad animation (mustache flaring), lined up by their origins
	Vec2i mRobotnikMadOrigin[3];
	bool mHasRobotnikMad = false;
	DrawerTexture mShadowIcon[4];		// The shadow ambush's icon: gray Sonic running (4 frames), lined up by their origins
	Vec2i mShadowIconOrigin[4];
	bool mHasShadowIcon = false;
	bool mHasDust = false;
	bool mRobotnikCreated = false;
	bool mHasRobotnik = false;
	DrawerTexture mMedals[(int)n3ds::challenges::Metal::_NUM];		// The Robotnik medal in each metal, as it levels up
	bool mHasMedals = false;
	DrawerTexture mEggmanMonitor;
	DrawerTexture mBrokenMonitor;
	std::string mRobotnikLine;			// What he says right now, to notice when it changes
	float mRobotnikTalkStart = 0.0f;	// He moves his mouth for a moment after that
};

#endif
