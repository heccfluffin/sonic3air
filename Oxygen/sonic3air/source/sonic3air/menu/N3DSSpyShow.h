/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage, an idea by celi: a party on an airship, and somebody there is a spy. The ship and the meetings are on the
*	top screen, a map on the bottom one. The rules are in N3DSSpyGame.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyArt.h"
#include "sonic3air/menu/N3DSSpySelect.h"
#include "sonic3air/menu/N3DSSpyWardrobe.h"
#include "sonic3air/menu/N3DSSpyBoard.h"
#include "sonic3air/menu/N3DSSpyStage.h"

#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSSpyNet.h"


namespace n3ds
{
	namespace spygame
	{
		class Show
		{
		public:
			Show();
			~Show();

			void start(int character, bool isHunt = false);
			void stop();
			bool update(float timeElapsed);			// False once the player wants to go
			bool startsZone() const		{ return mStartsZone; }		// ... into one of the zones, for Hide and Seek
			int getZoneChoice() const;
			int getCharacter() const	{ return mCharacter; }
			void describe(friends::Note& outNote) const;		// For the friends' lists: nothing that would help anybody in the round
			void render(float alpha);

		private:
			enum class State : uint8 { LOBBY, SHIPS, LOADING, ROLE, GAME, RESULT };

			void startLoading();
			void startGame();
			void setState(State state);
			void playMusic(uint8 music);
			void updateMusic();
			void updateLobby(bool accept);
			void openSelection();
			void closeSelection();
			void openWardrobe();
			void updateWardrobe(bool accept, bool back, float timeElapsed);
			void updateSelection(bool accept, bool back, float timeElapsed);
			bool canChange(int row) const;
			bool isZoneRound() const;
			int getGroupSize() const;
			int getNumSizes() const;
			void fitZone();
			bool isTogether() const;
			int getNumSpies(int humans) const;
			std::vector<uint32_t> getKnownGuests() const;
			std::string getGuestName(uint32 id) const;
			std::string getLookName(int character, const guests::Look& look) const;
			void updateGuests();
			void tellAboutGuests();
			void chooseLook(const guests::Look& look);
			void changeCharacter(int change);
			int getNumCharacters() const;				// To choose from. In a mixed group the badniks come second
			bool isBadnik(int character) const;
			const std::string& getCharacterName(int character) const;
			void updateShips(bool accept, bool back);
			void updateLink(float timeElapsed);
			void closeShip();
			void goOnAlone(const char* notice);
			spynet::Frame takeFrame();					// What the player does in the next step
			void send(uint8_t kind, Say say = Say::NONE, int who = -1, int place = -1);
			bool canSpeedUp() const;
			void updateGame(float timeElapsed);
			void updateMeeting();
			void updateEmotes(const Board::Pick& pick);
			void renderEmote(int player, float x, float y, float alpha);
			void showNotes();
			void updateBoard();
			int getOwnRoom() const;
			void showIntro();
			void takeEvents();
			Input readInput();
			void openJob(int station);
			void closeJob();
			void updateJob(float timeElapsed);
			void finish();

			bool isMeeting() const;
			struct Phrases
			{
				const char* mTitle = "";
				std::vector<Line> mList;				// Some of them are whole sentences, and the others need somebody or a place
			};
			inline bool isStepIn(const Line& line) const	{ return line.mWho >= 0 && line.mWho != mMe && line.mTo != mMe && isAccusation(line.mSay); }
			Phrases getShown(int group) const;				// Only what fits best at first, and everything else is behind "More..."
			Phrases getPhrases(int group) const;			// The first group has the answers, if there's something to answer
			Line getPhrase() const;
			Line getMessage() const;						// The one that's put together right now
			void nextStep();
			void sayIt();
			void sayIt(const Line& line);
			std::vector<Line> getQuickOnes() const;		// For the buttons at the bottom
			std::string getLineText(const Line& line) const;
			Color getNameColor(int player, float alpha) const;
			const std::string& getPlayerName(int player) const	{ return mNames[player]; }

			void renderLobby(float alpha);
			void renderShips(float alpha);
			void renderRole(float alpha);
			void renderShip(float alpha);
			void renderPeople(float alpha);
			void renderIllusions(int pass, std::vector<Recti>& names, float alpha);
			void renderCatch(float alpha);
			bool isCatching() const						{ return mHasCatch && mCaught >= 0.0f && mCaught < CATCH_TIME; }
			void renderVisitor(float alpha);
			void renderHud(float alpha);
			void renderHidingPlaces(float alpha);
			float getTremble(int thing) const;
			void renderEyesShut(float alpha);
			void renderHuntHud(float alpha);
			void takeHuntEvent(const EventInfo& info);
			void updateHunt(float timeElapsed);
			void finishHunt();
			void setNotice(const std::string& text, float hold = 0.0f)	{ mNotice = text;  mNoticeTime = -hold; }
			void renderHintBoxes(const std::vector<std::pair<std::string, uint32>>& hints, float alpha);
			void printLine(Font& font, int x, int y, const std::string& text, const Color& color, float alpha);
			void renderAlarm(float alpha);
			void renderThings(float alpha);
			void renderWatch(float alpha);
			void renderCover(float alpha);
			void renderShout(float alpha);
			void renderStatus(int y, float alpha);
			void renderStarts(float alpha);
			std::string getMapTitle() const;
			std::string getClueText() const;
			int getNumAgainst() const;
			std::vector<Line> getHardOnes() const;
			void renderMeeting(float alpha);
			void renderReveal(float alpha);
			void renderResult(float alpha);
			void renderChat(const Recti& rect, float alpha);
			std::vector<int> getChat() const;
			std::string getNonsense(int line) const;
			bool isWawarioTalking() const;
			void updateReturn();
			void updateStage(float timeElapsed);
			void openMixtape();
			void updateMixtape(bool back, float timeElapsed);
			void playTrack(int track);
			void renderReturn(float time, float alpha);
			void renderEverybody(int y, float alpha);
			void renderVoters(float alpha);
			void renderReporter(int x, int y, float alpha);

		private:
			Art mArt;
			Game mGame;
			Tension mTension;
			std::unique_ptr<Board> mMap;
			State mState = State::LOBBY;
			float mTime = 0.0f;					// In this state
			float mClock = 0.0f;
			bool mLoaded = false;
			bool mLeaving = false;
			bool mWantsToLeave = false;
			int mShowsAllOf = -1;				// The group that has been opened with "More..."
			float mNotYet = 0.0f;
			uint8 mMusic = 0;
			bool mMetWawario = false;		// In this round
			float mVisitTime = 99.0f;	// Since Wawario came
			int mReturnStep = 0;			// He comes back
			size_t mHolesMade = 0;
			int mSpark = -1;
			Stage mStage;					// Wawario raps
			bool mShowsMixtape = false;		// In the lobby
			bool mHasBooed = false;
			int mTomatoes = 0;				// One could be a mistake, eight of them aren't
			int mVerdict = 0;				// 1 for a cheer, -1 for a boo
			int mCorneredTicks = 0;
			int mLaunchWho = -1;		// Somebody on the way to space, thanks to Wawario
			float mLaunchTime = 0.0f;
			float mLaunchX = 0.0f;
			float mLaunchY = 0.0f;

			// The lobby
			int mRow = 0;
			int mCharacter = 0;
			guests::Look mLook;					// Somebody from a mod instead
			std::vector<guests::Info> mGuests;
			bool mGuestsBusy = false;
			std::vector<guests::Look> mLooks;	// Of everybody in this round
			int mCast = 0;						// Sonic and friends, badniks, or both
			int mSize = 2;						// Of the group
			int mRole = 0;
			Role mWanted = Role::NONE;			// When playing alone, one can choose exactly what to be
			bool mStartsZone = false;
			bool mSpecials = true;				// Noisemakers and all of them
			bool mIsHunt = false;				// Hide and seek instead of spies
			struct Puff { float mX = 0.0f, mY = 0.0f, mTime = 0.0f; };
			std::vector<Puff> mPuffs;			// Where somebody has turned into something
			float mBeatTime = 0.0f;				// Of the heart somebody can hear
			int mBeats = 0;
			float mBeatVolume = 0.0f;
			int mMapChoice = 0;					// NUM_MAPS: a surprise
			float mMapChosenAt = 0.0f;
			uint32 mSeed = 0;

			Selection mSelection;				// Another screen
			int mSelectionCast = 0;
			Wardrobe mWardrobe;					// And one more
			std::string mNewHats;				// After a round
			bool mHasNewLevel = false;

			// With several consoles
			enum class Link : uint8_t { NONE, HOST, GUEST };
			Link mLink = Link::NONE;
			int mPlay = 0;						// Alone, open a ship, or join one
			std::string mLinkProblem;
			std::vector<spynet::Ship> mShips;
			int mShipCursor = 0;
			std::string mHostName;
			std::vector<spynet::Person> mPeople;
			bool mIsUnderWay = false;
			uint8_t mRound = 0;
			float mChosenAt = 0.0f;
			std::vector<std::string> mNicknames;		// Of the humans in this round, who come first
			int mMe = 0;						// Which player that is
			std::vector<Command> mCommands;		// To be sent, one with each step
			float mSayPause = 0.0f;
			float mWaitTime = 0.0f;
			bool mHasVoted = false;
			bool mIsReady = false;

			float mStepTime = 0.0f;
			Input mPending;						// Presses that haven't been used by a step yet
			std::string mNames[MAX_PLAYERS];
			bool mIsBadnik[MAX_PLAYERS] = { false };
			int mFigure[MAX_PLAYERS] = { 0 };	// For the pictures
			Vec2f mCamera;
			struct Slice { int mFrom, mWidth, mLift; };
			std::vector<Slice> mSlices;				// Of what's on the screen
			float mShown[MAX_PLAYERS] = { 0.0f };		// How visible they are
			float mWalked[MAX_PLAYERS] = { 0.0f };
			float mRoomLight[MAX_ROOMS] = { 0.0f };
			float mDarkness = 0.0f;
			float mShake = 0.0f;
			float mCaught = -1.0f;				// Since the player got locked up
			static constexpr float CATCH_TIME = 2.6f;
			bool mHasCatch = false;				// It gets shown how that happened, but only to them
			int mCaptor = -1;					// -1 for a bomb, or if it was their own fault
			std::string mCatchText;
			static constexpr float CATCH_SLAM = 1.0f;		// When the capsule hits the ground
			struct Climb						// Into a vent or out of it
			{
				float mTime = -1.0f;			// -1 for not at all
				bool mIn = false;
				float mX = 0.0f;				// Of the vent
				float mFromX = 0.0f;
				bool mIsVisible = false;
			};
			static constexpr float CLIMB_TIME = 0.5f;
			Climb mClimbs[MAX_PLAYERS];
			void renderClimb(const Climb& climb, bool toRight, int figure, float x, float floor, float size, float alpha);
			float mTrickShown[MAX_PLAYERS] = { 0.0f };	// Illusions, for whoever has made them
			float mTrickWalked[MAX_PLAYERS] = { 0.0f };
			float mCover = 0.0f;				// How much of the surroundings is hidden behind the work
			int mStartSeen = -1;				// Room that's shown while choosing where to start
			int mWatched = -1;					// Room of the camera, 100 for the binoculars, -1 for neither
			float mCamNoise = 0.0f;
			uint32 mStageLook = 0;				// Who's on the lobby's stage
			float mStageSince = 0.0f;			// ... and when they came
			int mCoverStation = -1;				// -1 for the vitals
			float mShout = 0.0f;				// Time left of a big one in a meeting
			int mShoutWho = -1;
			Say mShoutSay = Say::NONE;
			int mLastCornered = -1;
			std::string mNotice;
			float mNoticeTime = 0.0f;

			// The meeting
			enum class Step : uint8_t { PHRASE, WHO, PLACE };
			Step mStep = Step::PHRASE;
			int mGroup = 1;
			int mPhrase = 0;
			uint32 mQuestionTick = 0;			// Of the one that's been noticed
			Line mQuestion;						// The one the answers are for. Another one doesn't push it aside while the player is choosing
			float mIdleTime = 0.0f;				// Since the last press in the meeting
			int mAsker = -1;
			bool mShowsPhrases = false;			// On the bottom screen
			float mThinkPause = 0.0f;
			int mChatBack = 0;					// How many lines the chat has been scrolled back
			size_t mChatLines = 0;
			int mNonsenseLines = 0;
			int mMyRoom = 0;					// Where the player says they've been
			int mWho = 0;
			int mPlace = 0;
			void moveCursor(int sideways, int vertical);
			int mCursor = 0;					// For the vote; the number of players is for skipping
			float mPhaseTime = 0.0f;
			Phase mLastPhase = Phase::PLAYING;
			int mCorrectVotes = 0;
			uint32 mRings = 0;
			bool mWon = false;
		};
	}
}

#endif
