/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage's bottom screen: the map with where the player has been and whom they've met, the jobs, and everything there
*	is to say in a meeting.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyJobs.h"

#include "oxygen/platform/3ds/N3DSBottomScreen.h"


namespace n3ds
{
	namespace spygame
	{
		class Board : public bottomscreen::Page
		{
		public:
			enum class Mode : uint8 { TEXT, MAP, NOTES, TALK, JOB, VOTE, SELECT, RAP, TRACKS };
			struct Pick
			{
				enum Kind : uint8 { NONE, SWITCH, TAB, PHRASE, WHO, PLACE, BACK, SKIP, VOTE, QUICK, READY, SABOTAGE, DOOR, OTHER, SWAP, WAWARIO, MIX, WRONG, BOO, CHEER, EMOTE, GUESS };		// SABOTAGE: which one, DOOR: the room, SWAP: two of them, the first one + 100 * the second one
				Kind mKind = NONE;
				int mIndex = 0;
			};
			static const int FACE_SIZE = 16;
			// Next to whoever has called the meeting: a little capsule, or the button
			static const int ICON_SIZE = 9;
			static uint32 getIconPixel(bool capsule, int x, int y);		// 0xrrggbb, or 0 for nothing

		public:
			virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override;
			Pick takePick();							// What the stylus has chosen in a meeting
			LittleGame::Controls takeControls();		// For a job
			std::vector<int> getChoices() const;
			int getChoiceColumns(int count) const;
			void addToTrail(const Vec2f& position);

		public:
			Mode mMode = Mode::TEXT;
			std::string mTitle;
			std::vector<std::string> mLines;			// For TEXT

			const Game* mGame = nullptr;
			int mMe = 0;
			const std::string* mNames = nullptr;
			uint32 mFaces[MAX_PLAYERS][FACE_SIZE * FACE_SIZE] = { { 0 } };
			std::vector<Vec2f> mTrail;					// Where the player has been since the last meeting, the oldest first
			LittleGame mJob;

			// In a meeting
			bool mCanTalk = false;
			bool mCanEmote = false;						// For a Flicky: there's a button for the faces, no matter what else is there
			bool mShowsEmotes = false;
			bool mIsReady = false;						// For the vote
			bool mCanVote = true;
			std::string mSentence;						// What's being put together, while choosing who or where
			std::vector<std::string> mTabs;				// Empty ones have nothing in them
			int getTabHeight() const	{ return (mTabs.size() > 8) ? 19 : 22; }
			std::vector<std::string> mPhrases;
			uint32 mHotTabs = 0;					// Those that fit best right now get a star
			std::vector<int8> mMarks;				// How good a lie each of them is, for spies: 0 is risky, 2 is good, -1 is no lie
			std::vector<int8> mRoomMarks;			// The same for the places to choose from
			std::vector<std::string> mQuick;			// Four short questions to everybody, always at the bottom
			int mTab = 0;
			int mPhrase = 0;
			int mWho = -1;								// To be chosen right now, or -1
			int mPlace = -1;
			std::string mOtherLabel;					// While playing: what the player can do besides their role, on a button of its own. Empty for nothing
			std::vector<std::string> mRole;				// Pairs: what it's called, and what it does. Empty for nothing special
			// For RAP: who has already had enough. For TRACKS: "mLines" are the titles, empty if they haven't been heard yet, and "mWho" is the one that's playing
			bool mHasBooed = false;
			int mTomatoesLeft = 0;						// Until it counts as a boo
			bool mIsVerdict = false;					// The song is over: cheer or boo
			bool mHasCheered = false;
			int mBoos = 0;
			int mBoosNeeded = 0;
			int mWawario = 0;							// For VOTE: 1 if he's there, too, 2 if he's been chosen
			bool mHasVoted = false;						// For VOTE: "mWho" is the one that's been chosen, or -1 for nobody

			// For SELECT: everybody to choose from, "mWho" is the one that's selected
			static const int FIGURE_SIZE = 40;
			struct Cell
			{
				bool mHasFigure = false;
				bool mIsSurprise = false;
				bool mIsTaken = false;
				uint32 mFigure[FIGURE_SIZE * FIGURE_SIZE] = { 0 };
			};
			static const int CELL_COLUMNS = 6;
			std::vector<Cell> mCells;
			int mMix = 0;								// Another number for each one
			static constexpr const char* ANOTHER_MIX = "ANOTHER MIX";
			std::string mMixText = ANOTHER_MIX;			// The other button

		private:
			struct Face
			{
				int mWho = 0;
				int mX = 0, mY = 0;
				int mStrength = 256;
				int mRoom = -1;							// If they get a place there with everybody else
				bool mIsGuess = false;						// Not there anymore, and probably here now
				int mArrow = 0;							// Where they went: -1 left, 1 right, 2 up or down
			};
			uint64 getState();
			uint64 getBaseState() const;
			Area updateMap(uint32* canvas, bool everything);
			bool isMoving() const						{ return mMode == Mode::MAP && !mShowsRole && !isEmoting() && nullptr != mGame && mGame->getNumPlayers() > 0 && !mGame->getPlayer(mMe).mChecks && !isWithoutRadio(); }
			void drawAll();
			void drawMap();
			void drawVents();
			void drawMovingParts();
			void drawJobs();
			void drawHunt();
			void drawCalls();
			void drawNotes();
			void drawTalk();
			Recti getChoiceRect(int index, int count) const;
			int getNumPages() const						{ return ((int)mPhrases.size() <= 9) ? 1 : (((int)mPhrases.size() + 7) / 8); }
			void drawVote();
			void drawEmotes();
			bool canEmote() const						{ return mCanEmote && (mMode == Mode::MAP || mMode == Mode::NOTES || mMode == Mode::VOTE); }
			bool isEmoting() const						{ return mShowsEmotes && canEmote(); }
			Recti getEmoteRect(int index) const			{ return Recti(6 + (index % 4) * 78, 36 + (index / 4) * 100, 74, 94); }
			void drawRap();
			void drawVerdict();
			void drawTracks();
			Recti getTrackRect(int index) const			{ return Recti(4 + (index % 2) * 157, 31 + (index / 2) * 17, 155, 16); }
			void drawSelection();
			Recti getCellRect(int index) const			{ return Recti(4 + index % CELL_COLUMNS * 52, 29 + index / CELL_COLUMNS * 43, 51, 42); }
			void drawSabotages();
			void drawRole();
			void drawVitals();
			void drawNoSignal();
			void chooseOnMap(int x, int y);
			bool isWithoutRadio() const;
			bool canSabotage(Sabotage sabotage) const;
			bool hasSabotage() const					{ return nullptr != mGame && mMode == Mode::MAP && mGame->getNumPlayers() > 0 && mGame->getPlayer(mMe).mIsSpy; }
			Recti getSabotageRect(int index) const		{ return Recti(4 + index * 78, 174, 76, 62); }
			void drawReporter(int x, int y);
			void drawMark(int x, int y, int mark);
			bool isCrowded() const						{ return nullptr != mGame && mGame->getNumPlayers() > 10; }		// Everything's a bit smaller then
			bool isPacked() const						{ return nullptr != mGame && mGame->getNumPlayers() > 15; }
			int getDeckHeight() const					{ return (((mMode != Mode::NOTES) ? 138 : isCrowded() ? 96 : 124) - getShift()) / getMap().mDecks; }
			int getShift() const						{ return (mMode == Mode::NOTES) ? 6 : 16; }		// Between the highest and the lowest part of the map
			int getShiftAt(int x) const;
			Vec2i getShape(int room, int x) const;			// Ceiling and ground
			Recti getVoteRect(int index) const			{ return isPacked() ? Recti(4 + (index & 1) * 157, 31 + (index >> 1) * 17, 155, 16) : isCrowded() ? Recti(4 + (index & 1) * 157, 31 + (index >> 1) * 21, 155, 20) : Recti(4 + (index & 1) * 157, 31 + (index >> 1) * 33, 155, 31); }
			void collectFaces();
			void choose(int x, int y);
			Recti getRoomRect(int room) const;
			int toMapX(float x) const					{ return 4 + roundToInt(x * 312.0f / (float)getMap().getWidth()); }
			bool hasLongRooms() const					{ return getMap().mPerDeck < 6; }
			int toMapY(float x, float y) const;
			Recti getNoteRect(int index) const			{ return isPacked() ? Recti(4 + (index % 3) * 104, 129 + (index / 3) * 16, 103, 15) : Recti(4 + (index & 1) * 157, (isCrowded() ? 129 : 158) + (index >> 1) * 16, 155, 15); }
			bool isMap() const							{ return mMode == Mode::MAP || mMode == Mode::NOTES; }

		private:
			gear::Canvas mCanvas;
			std::vector<Face> mShownFaces;
			std::vector<int> mNoteOrder;
			Pick mPick;
			bool mShowsRole = false;
			bool mChoosesSabotage = false;
			bool mChoosesDoor = false;
			bool mChoosesSwap = false;
			int mGuess = 0;					// A "Game::Guess" that a vigilante is about to make
			int getNumGuesses() const;
			int mSwapWho = -1;
			LittleGame::Controls mControls;
			uint64 mLastState = 0;
			// While playing: everything that stays the same for a while, what's on the way to the screen, and when to look again
			std::vector<uint32> mBase;
			std::vector<uint32> mWork;
			uint64 mLastBase = 0;
			bool mHasBase = false;
			int mPause = 0;
			uint32 mTicks = 0;
		};
	}
}

#endif
