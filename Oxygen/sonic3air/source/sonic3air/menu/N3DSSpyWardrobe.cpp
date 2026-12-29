/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the wardrobe of "Eggspionage"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"
#include "sonic3air/menu/N3DSSpyWardrobe.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"

#include <ctime>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const int GRID_X = 134;
			const int GRID_Y = 30;
			const int CELL_WIDTH = 43;
			const int CELL_HEIGHT = 42;
			const float FLOOR = 172.0f;
			const Color GOLD(1.0f, 0.8f, 0.2f);
			const Color BLUE(0.63f, 0.78f, 1.0f);

			Color withAlpha(const Color& color, float alpha)  { return Color(color.r, color.g, color.b, alpha); }

			void drawFrame(Drawer& drawer, const Recti& rect, int size, const Color& color)
			{
				drawer.drawRect(Recti(rect.x, rect.y, rect.width, size), color);
				drawer.drawRect(Recti(rect.x, rect.y + rect.height - size, rect.width, size), color);
				drawer.drawRect(Recti(rect.x, rect.y + size, size, rect.height - size * 2), color);
				drawer.drawRect(Recti(rect.x + rect.width - size, rect.y + size, size, rect.height - size * 2), color);
			}

			int getMonth()
			{
				const time_t now = time(nullptr);
				const tm* const date = gmtime(&now);
				return (nullptr != date) ? (date->tm_mon + 1) : 1;
			}
		}

		int getOwnHat()
		{
			const Record& record = getRecord();
			return hats::isUnlocked((int)record.mHat, record, getMonth()) ? (int)record.mHat : 0;
		}

		void drawLevel(Drawer& drawer, const Recti& rect, uint32 xp, float alpha)
		{
			const int level = hats::getLevel(xp);
			const uint32 from = hats::getXpFor(level);
			const uint32 to = hats::getXpFor(level + 1);
			const float share = clamp((float)(xp - from) / (float)std::max<uint32>(to - from, 1), 0.0f, 1.0f);
			drawer.drawRect(rect, Color(0.0f, 0.0f, 0.0f, alpha));
			const Recti inner(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2);
			drawer.drawRect(inner, Color(0.16f, 0.20f, 0.42f, alpha));
			const int width = roundToInt(share * (float)inner.width);
			drawer.drawRect(Recti(inner.x, inner.y, width, inner.height), Color(0.25f, 0.80f, 0.35f, alpha));
			drawer.drawRect(Recti(inner.x, inner.y, width, std::max(inner.height / 3, 1)), Color(0.65f, 1.0f, 0.65f, alpha));
		}

		void Wardrobe::open(Art& art, Board& board, bool isBadnik, int figure)
		{
			mArt = &art;
			mBoard = &board;
			mIsBadnik = isBadnik;
			mFigure = figure;
			mSince = 0.0f;
			mHop = mShake = 9.0f;
			const Record& record = getRecord();
			const int month = getMonth();
			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
				mIsOpen[hat] = hats::isUnlocked(hat, record, month);
			mCursor = mIsOpen[record.mHat % hats::NUM_HATS] ? (int)(record.mHat % hats::NUM_HATS) : 0;
			showCells();
			board.takePick();
		}

		void Wardrobe::close()
		{
			if (nullptr != mBoard)
				mBoard->mMixText = Board::ANOTHER_MIX;
			mArt = nullptr;
			mBoard = nullptr;
		}

		void Wardrobe::showCells()
		{
			mBoard->mCells.clear();
			mBoard->mCells.resize(hats::NUM_HATS);
			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
			{
				Board::Cell& cell = mBoard->mCells[hat];
				const hats::Info& info = hats::getInfo(hat);
				cell.mIsTaken = !mIsOpen[hat];
				cell.mIsSurprise = !mIsOpen[hat] && info.mLevel == 0;
				cell.mHasFigure = (info.mWidth > 0);
				if (!cell.mHasFigure)
					continue;
				std::vector<uint32_t> pixels(info.mWidth * info.mHeight);
				hats::paint(hat, 0, pixels.data());
				const int left = (Board::FIGURE_SIZE - info.mWidth) / 2;
				const int top = (Board::FIGURE_SIZE - info.mHeight) / 2;
				for (int y = 0; y < info.mHeight; ++y)
				{
					for (int x = 0; x < info.mWidth; ++x)
						cell.mFigure[left + x + (top + y) * Board::FIGURE_SIZE] = pixels[x + y * info.mWidth];
				}
			}
			mBoard->mMixText = "NO HAT";
			++mBoard->mMix;
		}

		void Wardrobe::update(float timeElapsed)
		{
			mClock += timeElapsed;
			mSince += timeElapsed;
			mHop += timeElapsed;
			mShake += timeElapsed;
			mBoard->mMode = Board::Mode::SELECT;
			mBoard->mTitle = "WARDROBE";
			mBoard->mWho = mCursor;
		}

		void Wardrobe::move(int x, int y)
		{
			moveTo((mCursor % COLUMNS + x + COLUMNS) % COLUMNS + (mCursor / COLUMNS + y + ROWS) % ROWS * COLUMNS);
		}

		void Wardrobe::moveTo(int hat)
		{
			if (hat < 0 || hat >= hats::NUM_HATS)
				return;
			mCursor = hat;
			mSince = 0.0f;
		}

		bool Wardrobe::choose()
		{
			if (!mIsOpen[mCursor])
			{
				mShake = 0.0f;
				return false;
			}
			mHop = 0.0f;
			setHat(mCursor);
			return true;
		}

		void Wardrobe::render(float alpha)
		{
			if (!isOpen())
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Record& record = getRecord();
			const hats::Info& info = hats::getInfo(mCursor);
			const bool isSecret = (!mIsOpen[mCursor] && info.mLevel == 0);

			// Wallpaper with stripes, and a floor of wood
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.17f, 0.08f, 0.20f, alpha));
			const int shift = (int)(mClock * 8.0f) % 32;
			for (int k = -1; k < 13; ++k)
				drawer.drawRect(Recti(k * 32 + shift, 0, 16, 240), Color(0.21f, 0.10f, 0.25f, alpha));
			drawer.drawRect(Recti(0, 0, 400, 24), Color(0.08f, 0.03f, 0.10f, alpha));
			drawer.drawRect(Recti(0, 24, 400, 2), withAlpha(GOLD, alpha));
			drawer.printText(global::mSonicFontB, Recti(200, 7, 0, 10), "WARDROBE", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(8, 8, 0, 10), "Level " + std::to_string(hats::getLevel(record.mXp)), 4, withAlpha(GOLD, alpha));
			drawLevel(drawer, Recti(286, 6, 108, 7), record.mXp, alpha);
			drawer.printText(global::mOxyfontTiny, Recti(340, 14, 0, 8), std::to_string(record.mXp - hats::getXpFor(hats::getLevel(record.mXp))) + " / " + std::to_string(hats::getXpFor(hats::getLevel(record.mXp) + 1) - hats::getXpFor(hats::getLevel(record.mXp))) + " XP", 5, withAlpha(BLUE, alpha));

			// A mirror
			const Recti mirror(6, GRID_Y, 122, 166);
			drawer.drawRect(mirror, Color(0.16f, 0.22f, 0.36f, alpha));
			drawer.pushScissor(Recti(mirror.x + 3, mirror.y + 3, mirror.width - 6, mirror.height - 6));
			for (int k = 0; k < 6; ++k)
				drawer.drawRect(Recti(mirror.x + 14 + k * 8, mirror.y + 118 - k * 20, 30, 20), Color(0.45f, 0.58f, 0.80f, alpha * 0.35f));
			drawer.drawRect(Recti(mirror.x, (int)FLOOR, mirror.width, 4), Color(0.55f, 0.32f, 0.16f, alpha));
			drawer.drawRect(Recti(mirror.x, (int)FLOOR + 4, mirror.width, 40), Color(0.35f, 0.18f, 0.10f, alpha));
			const int middle = mirror.x + mirror.width / 2;
			const Rectf bounds = mArt->getBounds(mIsBadnik, mFigure);
			const float scale = std::min(2.0f, std::min(108.0f / bounds.width, 104.0f / bounds.height));
			const float hop = (mHop < 0.5f) ? std::sin(mHop / 0.5f * PI_FLOAT) * 24.0f : 0.0f;
			const float turn = (mShake < 0.4f) ? std::sin(mShake * 50.0f) * 4.0f : 0.0f;
			const bool looksRight = ((int)(mClock / 3.0f) % 3) != 2;		// From all sides
			mArt->setHat(mIsBadnik, mFigure, isSecret ? 0 : mCursor);
			const float light = mIsOpen[mCursor] ? 1.0f : 0.5f;
			mArt->drawCharacter(mIsBadnik, mFigure, Pose::STAND, mClock * 60.0f, (float)middle + turn, FLOOR - hop, looksRight, Color(light, light, light, alpha), scale);
			drawer.popScissor();
			drawFrame(drawer, mirror, 3, Color(0.75f, 0.55f, 0.20f, alpha));
			drawFrame(drawer, Recti(mirror.x + 1, mirror.y + 1, mirror.width - 2, mirror.height - 2), 1, Color(1.0f, 0.85f, 0.45f, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(middle, 181, 0, 10), isSecret ? "???" : info.mName, 5, withAlpha(GOLD, alpha));

			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
			{
				const Recti rect(GRID_X + hat % COLUMNS * CELL_WIDTH, GRID_Y + hat / COLUMNS * CELL_HEIGHT, CELL_WIDTH - 2, CELL_HEIGHT - 2);
				const bool isHere = (hat == mCursor);
				const bool isOpen = mIsOpen[hat];
				const hats::Info& other = hats::getInfo(hat);
				drawer.drawRect(rect, isHere ? Color(0.52f, 0.30f, 0.60f, alpha) : isOpen ? Color(0.30f, 0.16f, 0.36f, alpha) : Color(0.20f, 0.12f, 0.27f, alpha));
				const int centerX = rect.x + rect.width / 2;
				if (hat == 0)
				{
					for (int k = 0; k < 14; ++k)
					{
						drawer.drawRect(Recti(centerX - 7 + k, rect.y + 14 + k, 2, 2), Color(1.0f, 0.4f, 0.4f, alpha));
						drawer.drawRect(Recti(centerX + 6 - k, rect.y + 14 + k, 2, 2), Color(1.0f, 0.4f, 0.4f, alpha));
					}
				}
				else if (!isOpen && other.mLevel == 0)
				{
					drawer.printText(global::mOxyfontRegular, Recti(centerX, rect.y + 15, 0, 10), "?", 5, withAlpha(GOLD, alpha));
				}
				else
				{
					const float shade = isOpen ? 1.0f : 0.0f;		// Only its shape, for now
					mArt->drawHat(hat, (int)(mClock * 10.0f), (float)centerX, (float)(rect.y + (isOpen ? 21 : 17) + other.mHeight / 2), false, Color(shade, shade, shade, isOpen ? alpha : (alpha * 0.75f)), 1.0f);
					if (!isOpen)
						drawer.printText(global::mOxyfontTiny, Recti(centerX, rect.y + rect.height - 10, 0, 8), "Level " + std::to_string(other.mLevel), 5, withAlpha(BLUE, alpha));
				}
				if (isOpen && (int)record.mHat == hat)
					drawer.printText(global::mOxyfontTiny, Recti(centerX, rect.y + rect.height - 9, 0, 8), "ON", 5, Color(0.5f, 1.0f, 0.5f, alpha));
				if (isHere)
				{
					const float pulse = 0.8f + 0.2f * std::sin(mClock * 8.0f);
					drawFrame(drawer, Recti(rect.x - 1, rect.y - 1, rect.width + 2, rect.height + 2), 2, Color(GOLD.r * pulse, GOLD.g * pulse, GOLD.b * pulse, alpha));
				}
				else
					drawFrame(drawer, rect, 1, Color(0.45f, 0.26f, 0.52f, alpha));
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, 200, 0, 10), mIsOpen[mCursor] ? std::string(info.mText) : hats::getHint(mCursor), 5, mIsOpen[mCursor] ? withAlpha(BLUE, alpha) : Color(1.0f, 0.6f, 0.4f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 213, 0, 10), "A: Put it on        Y: No hat        B: Back", 5, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
