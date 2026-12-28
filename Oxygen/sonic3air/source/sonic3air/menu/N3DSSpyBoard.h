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
			enum class Mode : uint8 { TEXT, MAP, NOTES, TALK, JOB, VOTE };
			struct Pick
			{
				enum Kind : uint8 { NONE, SWITCH, TAB, PHRASE, WHO, PLACE, BACK, SKIP, VOTE };
				Kind mKind = NONE;
				int mIndex = 0;
			};
			static const int FACE_SIZE = 16;

		public:
			virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override;
			Pick takePick();							// What the stylus has chosen in a meeting
			LittleGame::Controls takeControls();		// For a job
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
			std::vector<std::string> mTabs;				// Empty ones have nothing in them
			std::vector<std::string> mPhrases;
			int mTab = 0;
			int mPhrase = 0;
			int mWho = -1;								// To be chosen right now, or -1
			int mPlace = -1;
			bool mHasVoted = false;						// For VOTE: "mWho" is the one that's been chosen, or -1 for nobody

		private:
			struct Face
			{
				int mWho = 0;
				int mX = 0, mY = 0;
				int mStrength = 256;
				int mArrow = 0;							// Where they went: -1 left, 1 right, 2 up or down
			};
			uint64 getState();
			void drawAll();
			void drawMap();
			void drawJobs();
			void drawNotes();
			void drawTalk();
			void drawVote();
			Recti getVoteRect(int index) const			{ return Recti(4 + (index & 1) * 157, 31 + (index >> 1) * 33, 155, 31); }
			void collectFaces();
			void choose(int x, int y);
			Recti getRoomRect(int room) const;
			int toMapX(float x) const					{ return 4 + roundToInt(x / 8.0f); }
			int toMapY(float y) const;
			Recti getNoteRect(int index) const			{ return Recti(4 + (index & 1) * 157, 158 + (index >> 1) * 16, 155, 15); }
			bool isMap() const							{ return mMode == Mode::MAP || mMode == Mode::NOTES; }

		private:
			gear::Canvas mCanvas;
			std::vector<Face> mShownFaces;
			std::vector<int> mNoteOrder;
			Pick mPick;
			LittleGame::Controls mControls;
			uint64 mLastState = 0;
			uint32 mTicks = 0;
		};
	}
}

#endif
