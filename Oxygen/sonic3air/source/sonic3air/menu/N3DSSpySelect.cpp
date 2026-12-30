/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage's character select screen.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpySelect.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/drawing/Drawer.h"


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const int GRID_X = 134;
			const int GRID_Y = 32;
			const int CELL_WIDTH = 43;
			const int CELL_HEIGHT = 44;
			const float FLOOR = 160.0f;
			const Color GOLD(1.0f, 0.8f, 0.2f);
			const Color BLUE(0.63f, 0.78f, 1.0f);

			Color withAlpha(const Color& color, float alpha)  { return Color(color.r, color.g, color.b, alpha); }

			void drawQuestionMark(Drawer& drawer, int x, int y, float size, const Color& color)
			{
				// Out of blocks. The position is the middle of its upper end
				static const int BLOCKS[7][2] = { { 0, 1 }, { 1, 0 }, { 2, 0 }, { 3, 1 }, { 2, 2 }, { 1, 3 }, { 1, 5 } };
				for (const int (&block)[2] : BLOCKS)
					drawer.drawRect(Recti(x + roundToInt((float)(block[0] - 2) * size), y + roundToInt((float)block[1] * size), roundToInt(size), roundToInt(size)), color);
			}

			void print(Drawer& drawer, Font& font, int x, int y, std::string text, int width, const Color& color)
			{
				if (font.getWidth(text) > width)
				{
					while (text.length() > 3 && font.getWidth(text + "...") > width)
						text.pop_back();
					text += "...";
				}
				drawer.printText(font, Recti(x, y, 0, 10), text, 5, color);
			}
		}

		namespace look
		{
			void drawFrame(Drawer& drawer, const Recti& rect, int size, const Color& color)
			{
				drawer.drawRect(Recti(rect.x, rect.y, rect.width, size), color);
				drawer.drawRect(Recti(rect.x, rect.y + rect.height - size, rect.width, size), color);
				drawer.drawRect(Recti(rect.x, rect.y + size, size, rect.height - size * 2), color);
				drawer.drawRect(Recti(rect.x + rect.width - size, rect.y + size, size, rect.height - size * 2), color);
			}

			void drawCurtain(Drawer& drawer, float clock, float alpha, bool isRed)
			{
				drawer.drawRect(Recti(0, 0, 400, 240), isRed ? Color(0.17f, 0.04f, 0.10f, alpha) : Color(0.05f, 0.07f, 0.22f, alpha));
				const int shift = (int)(clock * 14.0f) % 40;
				for (int y = -1; y < 7; ++y)
				{
					for (int x = -1; x < 11; ++x)
					{
						if (((x + y) & 1) == 0)
							drawer.drawRect(Recti(x * 40 + shift, y * 40 + shift, 40, 40), isRed ? Color(0.24f, 0.06f, 0.13f, alpha) : Color(0.08f, 0.11f, 0.30f, alpha));
					}
				}
			}

			void drawCell(Drawer& drawer, const Recti& rect, bool isHere, float clock, float alpha)
			{
				drawer.drawRect(rect, isHere ? Color(0.30f, 0.36f, 0.76f, alpha) : Color(0.10f, 0.14f, 0.36f, alpha));
				if (isHere)
				{
					const float pulse = 0.8f + 0.2f * std::sin(clock * 8.0f);
					drawFrame(drawer, Recti(rect.x - 1, rect.y - 1, rect.width + 2, rect.height + 2), 2, Color(GOLD.r * pulse, GOLD.g * pulse, GOLD.b * pulse, alpha));
				}
				else
					drawFrame(drawer, rect, 1, Color(0.25f, 0.32f, 0.65f, alpha));
			}

			void drawStage(Drawer& drawer, const Recti& stage, int floorY, float alpha)
			{
				drawer.drawRect(stage, Color(0.03f, 0.04f, 0.14f, alpha));
				const int middle = stage.x + stage.width / 2;
				const int step = std::max((floorY - stage.y) / 6 + 1, 1);
				for (int k = 0; k < 6; ++k)
				{
					// Light from above, wider at the bottom
					const int width = 36 + k * 13;
					const int y = stage.y + 2 + k * step;
					drawer.drawRect(Recti(middle - width / 2, y, width, std::min(step, floorY - y)), Color(0.35f, 0.45f, 0.85f, alpha * (0.10f + 0.03f * (float)k)));
				}
				drawer.drawRect(Recti(stage.x, floorY, stage.width, 5), Color(0.85f, 0.42f, 0.14f, alpha));
				drawer.drawRect(Recti(stage.x, floorY + 5, stage.width, stage.y + stage.height - floorY - 5), Color(0.20f, 0.10f, 0.12f, alpha));
			}

			void drawStageFrame(Drawer& drawer, const Recti& rect, float alpha)
			{
				drawFrame(drawer, rect, 2, Color(0.5f, 0.6f, 1.0f, alpha));
			}
		}
		using look::drawFrame;

		void Selection::open(Art& art, Board& board, const std::vector<Entry>& entries, int cursor)
		{
			mArt = &art;
			mBoard = &board;
			mEntries = entries;
			mEntries.resize(NUM_CELLS);
			mCursor = clamp(cursor, 0, NUM_CELLS - 1);
			mSince = 0.0f;
			mIsChosen = false;
			board.mMode = Board::Mode::SELECT;
			board.mTitle = "WHO DO YOU WANT TO BE?";
			board.mCells.clear();
			board.mCells.resize(NUM_CELLS);
			++board.mMix;
			board.mWho = mCursor;
			board.takePick();
		}

		void Selection::close()
		{
			mArt = nullptr;
			mBoard = nullptr;
			mEntries.clear();
		}

		int Selection::getFigure(const Entry& entry) const
		{
			const int costume = (entry.mLook.mGuest != 0) ? mArt->getCostume(entry.mLook) : -1;
			return (costume >= 0) ? costume : (std::max(entry.mCharacter, 0) % MAX_PLAYERS);
		}

		void Selection::update(float timeElapsed, bool isLoaded)
		{
			mClock += timeElapsed;
			mSince += timeElapsed;
			if (mIsChosen)
				mChosen += timeElapsed;
			// Pictures from the SD card: one character in each frame, so that nothing gets stuck
			bool hasLoaded = false;
			for (size_t k = 0; k < mEntries.size(); ++k)
			{
				Entry& entry = mEntries[k];
				Board::Cell& cell = mBoard->mCells[k];
				cell.mIsSurprise = isSurprise((int)k);
				cell.mIsTaken = !entry.mTakenBy.empty();
				if (entry.mCharacter < 0)
					continue;
				if (entry.mAge >= 0.0f)
					entry.mAge += timeElapsed;
				else if (!hasLoaded)
				{
					getFigure(entry);
					if (!entry.mOriginal.empty())
						entry.mText = std::string("The ") + guests::getColor(entry.mLook) + " " + entry.mOriginal;		// That's only certain with their pictures
					entry.mAge = 0.0f;
					hasLoaded = true;
				}
				if (entry.mAge >= 0.0f && !entry.mHasFigure && isLoaded && !hasLoaded)
				{
					// Also from the ROM, that's why they need to wait for it
					cell.mHasFigure = mArt->getFigure(entry.mIsBadnik, getFigure(entry), Board::FIGURE_SIZE, cell.mFigure);
					entry.mHasFigure = true;
					hasLoaded = true;
				}
			}
			mBoard->mMode = Board::Mode::SELECT;		// In a ship with others, the list of them would like to be there, too
			mBoard->mTitle = "WHO DO YOU WANT TO BE?";
			mBoard->mWho = mCursor;
		}

		void Selection::move(int x, int y)
		{
			// Past the end of a row, it goes on in the same one
			mCursor = (mCursor % COLUMNS + x + COLUMNS) % COLUMNS + (mCursor / COLUMNS + y + ROWS) % ROWS * COLUMNS;
			mSince = 0.0f;
		}

		void Selection::moveTo(int cell)
		{
			if (cell < 0 || cell >= NUM_CELLS)
				return;
			mCursor = cell;
			mSince = 0.0f;
		}

		void Selection::choose(float pause)
		{
			mIsChosen = true;
			mChosen = -pause;
		}

		void Selection::render(float alpha)
		{
			if (!isOpen())
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Entry& entry = mEntries[mCursor];
			const bool surprise = isSurprise(mCursor);

			look::drawCurtain(drawer, mClock, alpha);
			drawer.drawRect(Recti(0, 0, 400, 24), Color(0.02f, 0.03f, 0.10f, alpha));
			drawer.drawRect(Recti(0, 24, 400, 2), withAlpha(GOLD, alpha));
			drawer.printText(global::mSonicFontB, Recti(200, 7, 0, 10), "CHOOSE YOUR CHARACTER", 5, Color(1.0f, 1.0f, 1.0f, alpha));

			const Recti stage(6, GRID_Y, 122, 175);
			look::drawStage(drawer, stage, (int)FLOOR, alpha);
			drawer.pushScissor(Recti(stage.x + 2, stage.y + 2, stage.width - 4, stage.height - 4));
			const int middle = stage.x + stage.width / 2;

			// They drop in as a ball, land, and look around
			const float drop = clamp(mSince / 0.22f, 0.0f, 1.0f);
			if (surprise)
			{
				drawQuestionMark(drawer, middle, 74 + roundToInt(std::sin(mClock * 4.0f) * 5.0f), 13.0f, withAlpha(GOLD, alpha));
			}
			else if (entry.mAge >= 0.0f)
			{
				const bool lands = (drop < 1.0f);
				Pose pose = lands ? Pose::BALL : (mSince < 1.1f) ? Pose::STAND : Pose::WALK;
				float y = FLOOR - (1.0f - drop * drop) * 130.0f;
				if (mIsChosen && mChosen >= 0.0f)
				{
					// Off they go
					pose = Pose::BALL;
					const float way = std::min(mChosen / 0.5f, 1.0f);
					y = FLOOR - 190.0f * way * (2.0f - way) * 1.1f;
				}
				const Color color = entry.mTakenBy.empty() ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.4f, 0.4f, 0.5f, alpha);
				// Twice as big, or as big as there's room
				const int figure = getFigure(entry);
				const Rectf bounds = mArt->getBounds(entry.mIsBadnik, figure);
				const float scale = std::min(2.0f, std::min(108.0f / bounds.width, 118.0f / bounds.height));
				mArt->drawCharacter(entry.mIsBadnik, figure, pose, mClock * 60.0f, (float)middle, y, true, color, scale);
			}
			drawer.popScissor();
			look::drawStageFrame(drawer, stage, alpha);

			if (surprise)
			{
				print(drawer, global::mOxyfontRegular, middle, 170, "SURPRISE ME!", stage.width - 6, withAlpha(GOLD, alpha));
				print(drawer, global::mOxyfontTiny, middle, 184, "Could be anybody", stage.width - 6, withAlpha(BLUE, alpha));
			}
			else
			{
				print(drawer, global::mOxyfontRegular, middle, 168, entry.mName, stage.width - 6, withAlpha(GOLD, alpha));
				if (!entry.mTakenBy.empty())
					print(drawer, global::mOxyfontTiny, middle, 182, entry.mTakenBy + " is that already", stage.width - 6, Color(1.0f, 0.45f, 0.4f, alpha));
				else
					print(drawer, global::mOxyfontTiny, middle, 182, entry.mText, stage.width - 6, withAlpha(BLUE, alpha));
				if (!entry.mAuthor.empty())
					print(drawer, global::mOxyfontTiny, middle, 192, "by " + entry.mAuthor, stage.width - 6, Color(0.6f, 0.65f, 0.8f, alpha));
			}

			// Everybody in this mix
			for (int k = 0; k < NUM_CELLS; ++k)
			{
				const Entry& other = mEntries[k];
				const Recti rect(GRID_X + k % COLUMNS * CELL_WIDTH, GRID_Y + k / COLUMNS * CELL_HEIGHT, CELL_WIDTH - 2, CELL_HEIGHT - 2);
				const bool isHere = (k == mCursor);
				const bool isTaken = !other.mTakenBy.empty();
				drawer.drawRect(rect, isHere ? Color(0.36f, 0.42f, 0.85f, alpha) : isSurprise(k) ? Color(0.28f, 0.22f, 0.06f, alpha) : Color(0.10f, 0.14f, 0.36f, alpha));
				if (isSurprise(k))
					drawQuestionMark(drawer, rect.x + rect.width / 2, rect.y + 9, 4.0f, withAlpha(GOLD, alpha));
				else if (other.mAge >= 0.0f)
				{
					// They pop up from below
					const float in = clamp(other.mAge * 6.0f, 0.0f, 1.0f);
					const int down = roundToInt((1.0f - in * (2.0f - in)) * (float)rect.height);
					const float light = isTaken ? 0.35f : isHere ? 1.0f : 0.8f;
					const Recti inner(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2);
					drawer.pushScissor(inner);
					mArt->drawFigure(other.mIsBadnik, getFigure(other), Recti(inner.x + 1, inner.y + 1 + down, inner.width - 2, inner.height - 2), Color(light, light, light, alpha));
					drawer.popScissor();
				}
				if (isHere)
				{
					const bool flash = mIsChosen && std::fmod(mClock, 0.24f) < 0.12f;
					const float pulse = 0.8f + 0.2f * std::sin(mClock * 8.0f);
					drawFrame(drawer, Recti(rect.x - 1, rect.y - 1, rect.width + 2, rect.height + 2), 2, flash ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(GOLD.r * pulse, GOLD.g * pulse, GOLD.b * pulse, alpha));
				}
				else
					drawFrame(drawer, rect, 1, isTaken ? Color(0.6f, 0.25f, 0.25f, alpha) : Color(0.25f, 0.32f, 0.65f, alpha));
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, 211, 0, 10), "A: That's me!        Y: Another mix        B: Back", 5, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
