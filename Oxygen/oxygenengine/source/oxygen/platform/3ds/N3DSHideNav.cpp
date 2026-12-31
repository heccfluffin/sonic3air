/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: where somebody can walk, jump and drop to in a part of a level
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSHideNav.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>


namespace n3ds
{
	namespace hidenav
	{
		namespace
		{
			const int HEAD = 34;				// Room somebody needs
			const int FARTHEST_JUMP = 8;		// Columns
			const int FARTHEST_THROW = 13;		// By a spring
			const int STEEPEST = 18;			// Up or down from one column to the next, still walking
			const size_t MAX_NODES = 1600;
		}


		Arc getArc(int byX, int byY, Move move)
		{
			if (move >= Move::SPRING)
			{
				Arc arc;
				arc.mSpeedY = (move == Move::SPRING) ? -10.0f : -16.0f;
				const float height = arc.mSpeedY * arc.mSpeedY / (2.0f * GRAVITY);
				arc.mFrames = std::max((int)std::ceil(-arc.mSpeedY / GRAVITY + std::sqrt(2.0f * std::max(height + (float)byY, 0.0f) / GRAVITY)), 1);
				arc.mSpeedX = (float)byX / (float)arc.mFrames;
				return arc;
			}
			// Always a bit higher than where it goes to
			const float up = (float)std::max(-byY, 0);
			const float height = std::max(up + 14.0f, (byY > 40) ? 10.0f : 22.0f);
			Arc arc;
			arc.mSpeedY = -std::sqrt(2.0f * GRAVITY * height);
			const float time = -arc.mSpeedY / GRAVITY + std::sqrt(2.0f * (height + (float)byY) / GRAVITY);
			arc.mFrames = std::max((int)std::ceil(time), 1);
			arc.mSpeedX = (float)byX / (float)arc.mFrames;
			return arc;
		}

		void Map::clear()
		{
			mCells.clear();
			mNodes.clear();
			mWays.clear();
			mBuffer.clear();
			mCameFrom.clear();
		}

		bool Map::isCellSolid(int x, int y) const
		{
			if (x < mArea.mLeft || y < mArea.mTop || x >= mArea.mRight || y >= mArea.mBottom)
				return x < mArea.mLeft || x >= mArea.mRight;
			const int index = (x - mArea.mLeft) / CELL + (y - mArea.mTop) / CELL * mCellsX;
			return (mCells[(size_t)(index >> 3)] >> (index & 7)) & 1;
		}

		bool Map::isClear(int x, int y) const
		{
			for (int up = 12; up <= HEAD; up += CELL)
			{
				if (isCellSolid(x - 6, y - up) || isCellSolid(x + 6, y - up))
					return false;
			}
			return true;
		}

		bool Map::isArcClear(const Node& from, const Node& to, const Arc& arc) const
		{
			for (int frame = 3; frame < arc.mFrames - 1; frame += 3)
			{
				const float t = (float)frame;
				const int x = (int)((float)from.mX + arc.mSpeedX * t);
				const int y = (int)((float)from.mY + arc.mSpeedY * t + 0.5f * GRAVITY * t * t);
				// Near both ends, slopes may be in the way of the feet
				const int feet = (std::abs(x - to.mX) < 20 || std::abs(x - from.mX) < 20) ? 14 : 5;
				if (isCellSolid(x - 7, y - feet) || isCellSolid(x + 7, y - feet) || isCellSolid(x - 7, y - 26) || isCellSolid(x + 7, y - 26))
					return false;
			}
			return true;
		}

		int Map::build(const Area& area, int startX, int startY, const Ask& ask, const std::vector<Spring>& springs)
		{
			clear();
			mArea = area;
			mCellsX = (area.mRight - area.mLeft + CELL - 1) / CELL;
			mCellsY = (area.mBottom - area.mTop + CELL - 1) / CELL;
			if (mCellsX <= 0 || mCellsY <= 0)
				return 0;
			mCells.assign((size_t)((mCellsX * mCellsY + 7) >> 3), 0);
			std::vector<uint8_t> kinds((size_t)(mCellsX * mCellsY), 0);
			for (int cy = 0; cy < mCellsY; ++cy)
			{
				for (int cx = 0; cx < mCellsX; ++cx)
				{
					const Solid solid = ask(area.mLeft + cx * CELL + CELL / 2, area.mTop + cy * CELL + CELL / 2);
					const int index = cx + cy * mCellsX;
					kinds[(size_t)index] = (uint8_t)solid;
					if (solid == Solid::ALL)
						mCells[(size_t)(index >> 3)] |= (uint8_t)(1 << (index & 7));
				}
			}

			// Everywhere to stand
			std::vector<Node> nodes;
			std::vector<uint16_t> columns;				// The first one of each
			const int numColumns = (area.mRight - area.mLeft) / COLUMN;
			for (int column = 0; column < numColumns; ++column)
			{
				columns.push_back((uint16_t)nodes.size());
				const int x = area.mLeft + column * COLUMN + COLUMN / 2;
				const int cx = (x - area.mLeft) / CELL;
				for (int cy = 1; cy < mCellsY; ++cy)
				{
					if (kinds[(size_t)(cx + cy * mCellsX)] == 0 || kinds[(size_t)(cx + (cy - 1) * mCellsX)] != 0)
						continue;
					int y = area.mTop + cy * CELL + CELL / 2;
					for (int k = 0; k < 2 * CELL && ask(x, y - 1) != Solid::NO; ++k)
						--y;
					if (nodes.size() >= MAX_NODES || y - HEAD < area.mTop || !isClear(x, y))
						continue;
					Node node;
					node.mX = (int16_t)x;
					node.mY = (int16_t)y;
					nodes.push_back(node);
				}
			}
			columns.push_back((uint16_t)nodes.size());

			// From each one to others near it
			std::vector<Way> ways;
			for (int column = 0; column < numColumns; ++column)
			{
				for (int k = columns[(size_t)column]; k < columns[(size_t)column + 1]; ++k)
				{
					Node& node = nodes[(size_t)k];
					node.mFirst = (uint16_t)std::min<size_t>(ways.size(), 0xffff);
					int walks = 0;
					bool isEven = true;
					for (int by = -FARTHEST_JUMP; by <= FARTHEST_JUMP; ++by)
					{
						const int other = column + by;
						if (by == 0 || other < 0 || other >= numColumns)
							continue;
						for (int j = columns[(size_t)other]; j < columns[(size_t)other + 1]; ++j)
						{
							const Node& to = nodes[(size_t)j];
							const int down = to.mY - node.mY;
							if (down < -HIGHEST_JUMP || down > DEEPEST_DROP || ways.size() >= 0xfff0)
								continue;
							Way way;
							way.mTo = (uint16_t)j;
							if (std::abs(by) == 1 && std::abs(down) <= STEEPEST)
							{
								way.mCost = COLUMN / 4;
								ways.push_back(way);
								++walks;
								isEven = isEven && std::abs(down) <= 5;
								continue;
							}
							const Arc arc = getArc(to.mX - node.mX, down);
							if (std::fabs(arc.mSpeedX) > 4.2f || (std::abs(by) < 3 && down > 0 && down < 60) || !isArcClear(node, to, arc))
								continue;
							way.mMove = Move::JUMP;
							way.mCost = (uint8_t)std::min(arc.mFrames / 3 + 10, 255);
							ways.push_back(way);
						}
					}
					for (const Spring& spring : springs)
					{
						if (std::abs(spring.mX - node.mX) > COLUMN / 2 || std::abs(spring.mY + 16 - node.mY) > 24)
							continue;
						const Move move = spring.mIsStrong ? Move::STRONG_SPRING : Move::SPRING;
						for (int other = std::max(column - FARTHEST_THROW, 0); other <= std::min(column + FARTHEST_THROW, numColumns - 1); ++other)
						{
							for (int j = columns[(size_t)other]; j < columns[(size_t)other + 1]; ++j)
							{
								const Node& to = nodes[(size_t)j];
								const int up = node.mY - to.mY;
								if (up < 48 || up > (spring.mIsStrong ? 540 : 200) || ways.size() >= 0xfff0)
									continue;
								const Arc arc = getArc(to.mX - node.mX, -up, move);
								if (std::fabs(arc.mSpeedX) > 4.2f || !isArcClear(node, to, arc))
									continue;
								Way way;
								way.mTo = (uint16_t)j;
								way.mMove = move;
								way.mCost = (uint8_t)std::min(arc.mFrames / 3 + 4, 255);
								ways.push_back(way);
							}
						}
						isEven = false;		// Not a place to stay
					}
					node.mIsLevel = (walks >= 2 && isEven);
					node.mCount = (uint16_t)(ways.size() - node.mFirst);
				}
			}

			// What can be reached, and from where it can
			int start = -1;
			int best = 0x7fffffff;
			for (size_t k = 0; k < nodes.size(); ++k)
			{
				const int distance = std::abs(nodes[k].mX - startX) + std::abs(nodes[k].mY - startY) * 2;
				if (distance < best)
				{
					best = distance;
					start = (int)k;
				}
			}
			if (start < 0 || best > 160)
				return 0;
			std::vector<uint8_t> reached(nodes.size(), 0);
			std::vector<uint16_t> open;
			open.push_back((uint16_t)start);
			reached[(size_t)start] = 1;
			while (!open.empty())
			{
				const Node& node = nodes[open.back()];
				open.pop_back();
				for (int k = 0; k < node.mCount; ++k)
				{
					const uint16_t to = ways[(size_t)(node.mFirst + k)].mTo;
					if (reached[to] == 0)
					{
						reached[to] = 1;
						open.push_back(to);
					}
				}
			}
			std::vector<uint16_t> counts(nodes.size() + 1, 0);
			for (const Way& way : ways)
				++counts[way.mTo];
			std::vector<uint16_t> firsts(nodes.size() + 1, 0);
			for (size_t k = 0; k < nodes.size(); ++k)
				firsts[k + 1] = (uint16_t)(firsts[k] + counts[k]);
			std::vector<uint16_t> froms(ways.size(), 0);
			std::vector<uint16_t> filled = firsts;
			for (size_t k = 0; k < nodes.size(); ++k)
			{
				for (int j = 0; j < nodes[k].mCount; ++j)
					froms[filled[ways[(size_t)(nodes[k].mFirst + j)].mTo]++] = (uint16_t)k;
			}
			open.push_back((uint16_t)start);
			reached[(size_t)start] = 2;
			while (!open.empty())
			{
				const uint16_t index = open.back();
				open.pop_back();
				for (int k = firsts[index]; k < firsts[(size_t)index + 1]; ++k)
				{
					const uint16_t from = froms[(size_t)k];
					if (reached[from] == 1)
					{
						reached[from] = 2;
						open.push_back(from);
					}
				}
			}

			// Only those stay
			std::vector<uint16_t> places(nodes.size(), 0xffff);
			for (size_t k = 0; k < nodes.size(); ++k)
			{
				if (reached[k] == 2)
				{
					places[k] = (uint16_t)mNodes.size();
					mNodes.push_back(nodes[k]);
				}
			}
			for (Node& node : mNodes)
			{
				const int first = node.mFirst;
				const int count = node.mCount;
				node.mFirst = (uint16_t)mWays.size();
				for (int k = first; k < first + count; ++k)
				{
					Way way = ways[(size_t)k];
					way.mTo = places[way.mTo];
					if (way.mTo != 0xffff)
						mWays.push_back(way);
				}
				node.mCount = (uint16_t)(mWays.size() - node.mFirst);
			}
			mWays.shrink_to_fit();
			return (int)mNodes.size();
		}

		int Map::findNearest(float x, float y, float reach) const
		{
			int result = -1;
			float best = reach;
			for (size_t k = 0; k < mNodes.size(); ++k)
			{
				const float distance = std::max(std::fabs((float)mNodes[k].mX - x), std::fabs((float)mNodes[k].mY - y));
				if (distance < best)
				{
					best = distance;
					result = (int)k;
				}
			}
			return result;
		}

		int Map::findNear(float x, float y, float reach) const
		{
			int result = -1;
			float best = reach;
			for (size_t k = 0; k < mNodes.size(); ++k)
			{
				const float down = (float)mNodes[k].mY - y;
				if (down < -20.0f)
					continue;
				const float distance = std::fabs((float)mNodes[k].mX - x) * 2.0f + std::fabs(down);
				if (distance < best)
				{
					best = distance;
					result = (int)k;
				}
			}
			return result;
		}

		void Map::getDistances(int from, std::vector<uint16_t>& outDistances) const
		{
			// The costs are small numbers, so each distance has its own list
			outDistances.assign(mNodes.size(), 0xffff);
			mCameFrom.assign(mNodes.size(), 0xffff);
			if (from < 0 || from >= (int)mNodes.size())
				return;
			static const int NUM_LISTS = 256;
			static std::vector<uint16_t> lists[NUM_LISTS];
			for (std::vector<uint16_t>& list : lists)
				list.clear();
			outDistances[(size_t)from] = 0;
			lists[0].push_back((uint16_t)from);
			int waiting = 1;
			for (uint32_t now = 0; waiting > 0 && now < 0xff00; ++now)
			{
				std::vector<uint16_t>& list = lists[now % NUM_LISTS];
				for (size_t k = 0; k < list.size(); ++k)
				{
					--waiting;
					const uint16_t index = list[k];
					if (outDistances[index] != now)
						continue;
					const Node& node = mNodes[index];
					for (int j = 0; j < node.mCount; ++j)
					{
						const Way& way = mWays[(size_t)(node.mFirst + j)];
						const uint32_t distance = now + std::max<uint32_t>(way.mCost, 1);
						if (distance < outDistances[way.mTo])
						{
							outDistances[way.mTo] = (uint16_t)distance;
							mCameFrom[way.mTo] = index;
							lists[distance % NUM_LISTS].push_back(way.mTo);
							++waiting;
						}
					}
				}
				list.clear();
			}
		}

		bool Map::findPath(int from, int to, std::vector<uint16_t>& outPath) const
		{
			outPath.clear();
			if (from < 0 || to < 0 || from >= (int)mNodes.size() || to >= (int)mNodes.size())
				return false;
			getDistances(from, mBuffer);
			if (mBuffer[(size_t)to] == 0xffff)
				return false;
			for (int at = to; at != from; at = mCameFrom[(size_t)at])
				outPath.push_back((uint16_t)at);
			std::reverse(outPath.begin(), outPath.end());
			return true;
		}

		const Way* Map::findWay(int from, int to) const
		{
			if (from < 0 || from >= (int)mNodes.size())
				return nullptr;
			const Node& node = mNodes[(size_t)from];
			for (int k = 0; k < node.mCount; ++k)
			{
				const Way& way = mWays[(size_t)(node.mFirst + k)];
				if (way.mTo == to)
					return &way;
			}
			return nullptr;
		}

		bool Map::canSee(float fromX, float fromY, float toX, float toY) const
		{
			const int steps = std::max((int)(std::max(std::fabs(toX - fromX), std::fabs(toY - fromY)) / (float)CELL), 1);
			for (int k = 1; k < steps; ++k)
			{
				const float share = (float)k / (float)steps;
				if (isCellSolid((int)(fromX + (toX - fromX) * share), (int)(fromY + (toY - fromY) * share)))
					return false;
			}
			return true;
		}
	}
}

#endif
