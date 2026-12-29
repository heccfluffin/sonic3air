/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the wardrobe of "Eggspionage", with all the hats and what's still missing for the others.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "sonic3air/menu/N3DSSpyArt.h"
#include "sonic3air/menu/N3DSSpyBoard.h"

#include "oxygen/platform/3ds/N3DSSpyHats.h"

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace spygame
	{
		class Wardrobe
		{
		public:
			static const int COLUMNS = 6;
			static const int ROWS = 4;
			static_assert(COLUMNS * ROWS == hats::NUM_HATS, "One place for each hat");

		public:
			void open(Art& art, Board& board, bool isBadnik, int figure);
			void close();
			inline bool isOpen() const	{ return nullptr != mArt; }
			void update(float timeElapsed);
			void move(int x, int y);
			void moveTo(int hat);
			int getCursor() const		{ return mCursor; }
			bool choose();				// False if it's still locked. It's saved right away
			void render(float alpha);

		private:
			void showCells();

		private:
			Art* mArt = nullptr;
			Board* mBoard = nullptr;
			bool mIsBadnik = false;
			int mFigure = 0;
			int mCursor = 0;
			bool mIsOpen[hats::NUM_HATS] = { false };
			float mClock = 0.0f;
			float mSince = 0.0f;		// Since the cursor is there
			float mHop = 9.0f;			// Since the last choice
			float mShake = 9.0f;
		};

		int getOwnHat();				// 0 if it isn't allowed anymore
		void drawLevel(Drawer& drawer, const Recti& rect, uint32 xp, float alpha);		// The bar with the way to the next one
	}
}

#endif
