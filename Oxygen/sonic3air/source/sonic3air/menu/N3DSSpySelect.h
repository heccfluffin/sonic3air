/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage's character select screen: a different mix of characters and recolors each time.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyArt.h"
#include "sonic3air/menu/N3DSSpyBoard.h"


namespace n3ds
{
	namespace spygame
	{
		// What all of this mode's screens look like: a checkered curtain on the move, framed cells, and a stage with light from above
		namespace look
		{
			void drawCurtain(Drawer& drawer, float clock, float alpha, bool isRed = false);
			void drawFrame(Drawer& drawer, const Recti& rect, int size, const Color& color);
			void drawCell(Drawer& drawer, const Recti& rect, bool isHere, float clock, float alpha);
			void drawStage(Drawer& drawer, const Recti& rect, int floorY, float alpha);		// Without its frame, that comes last
			void drawStageFrame(Drawer& drawer, const Recti& rect, float alpha);
		}

		class Selection
		{
		public:
			static const int COLUMNS = 6;
			static const int ROWS = 4;
			static const int NUM_CELLS = COLUMNS * ROWS;

			struct Entry
			{
				int mCharacter = -1;			// Like in the lobby, -1 for a surprise
				bool mIsBadnik = false;
				guests::Look mLook;				// Somebody from a mod instead
				std::string mName;
				std::string mText;				// Who that's supposed to be
				std::string mOriginal;			// For a guest in other colors
				std::string mAuthor;			// Of the pictures
				std::string mTakenBy;			// By a friend
				float mAge = -1.0f;				// Since the pictures are there
				bool mHasFigure = false;		// On the bottom screen
			};

		public:
			void open(Art& art, Board& board, const std::vector<Entry>& entries, int cursor);
			void close();
			inline bool isOpen() const				{ return nullptr != mArt; }
			void update(float timeElapsed, bool isLoaded);
			void move(int x, int y);
			void moveTo(int cell);
			int getCursor() const					{ return mCursor; }
			std::vector<Entry>& getEntries()		{ return mEntries; }
			bool isSurprise(int cell) const			{ return mEntries[cell].mCharacter < 0; }
			void choose(float pause);				// There they go, maybe a bit later. After that, "isDone" at some point
			bool isChosen() const					{ return mIsChosen; }
			bool isDone() const						{ return mIsChosen && mChosen > 0.65f; }
			void render(float alpha);

		private:
			int getFigure(const Entry& entry) const;

		private:
			Art* mArt = nullptr;
			Board* mBoard = nullptr;
			std::vector<Entry> mEntries;
			int mCursor = 0;
			float mClock = 0.0f;
			float mSince = 0.0f;					// Since the cursor is there
			bool mIsChosen = false;
			float mChosen = 0.0f;					// Since they left, less than zero while there's still a pause
		};
	}
}

#endif
