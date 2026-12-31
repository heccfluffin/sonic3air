/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: where somebody can walk, jump and drop to in a part of a level, for the CPU players of Hide and Seek.
*	It's made from what's solid there. No 3DS code in here, see the host test.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <functional>
#include <vector>


namespace n3ds
{
	namespace hidenav
	{
		static const int COLUMN = 16;				// Pixels from one to the next
		static constexpr float GRAVITY = 0.21875f;	// As in the game
		static const int HIGHEST_JUMP = 84;
		static const int DEEPEST_DROP = 420;

		enum class Solid : uint8_t { NO = 0, FROM_ABOVE, ALL };
		typedef std::function<Solid(int, int)> Ask;

		struct Area
		{
			int mLeft = 0, mTop = 0, mRight = 0, mBottom = 0;
			inline bool contains(int x, int y) const  { return x >= mLeft && y >= mTop && x < mRight && y < mBottom; }
		};

		struct Node
		{
			int16_t mX = 0;
			int16_t mY = 0;				// Of the ground
			uint16_t mFirst = 0;		// Of its ways
			uint16_t mCount = 0;
			bool mIsLevel = false;		// Good to stand on: even ground, and not next to an edge
		};
		enum class Move : uint8_t { WALK = 0, JUMP, SPRING, STRONG_SPRING };
		struct Way
		{
			uint16_t mTo = 0;
			Move mMove = Move::WALK;
			uint8_t mCost = 0;
		};

		// How a jump goes, from its start to where it lands
		struct Arc
		{
			float mSpeedX = 0.0f;
			float mSpeedY = 0.0f;		// To begin with, upwards is negative
			int mFrames = 0;
		};
		Arc getArc(int byX, int byY, Move move = Move::JUMP);

		struct Spring						// Those that throw upwards
		{
			int mX = 0, mY = 0;
			bool mIsStrong = false;
		};

		class Map
		{
		public:
			// Only what's left where people get to from the start, and back from. Returns how many places that are
			int build(const Area& area, int startX, int startY, const Ask& ask, const std::vector<Spring>& springs = std::vector<Spring>());
			void clear();

			inline const Area& getArea() const					{ return mArea; }
			inline const std::vector<Node>& getNodes() const	{ return mNodes; }
			inline const Way& getWay(int index) const			{ return mWays[(size_t)index]; }

			int findNearest(float x, float y, float reach) const;		// -1 for none
			int findNear(float x, float y, float reach) const;			// The same, but with ground just below there
			// The way to go, without the place where it starts. Empty if there's none
			bool findPath(int from, int to, std::vector<uint16_t>& outPath) const;
			void getDistances(int from, std::vector<uint16_t>& outDistances) const;		// 0xffff for unknown
			const Way* findWay(int from, int to) const;
			bool canSee(float fromX, float fromY, float toX, float toY) const;		// Nothing solid in between

		private:
			bool isCellSolid(int x, int y) const;
			bool isClear(int x, int y) const;				// Room for somebody standing or jumping there, "y" is where the feet are
			bool isArcClear(const Node& from, const Node& to, const Arc& arc) const;

		private:
			static const int CELL = 8;
			Area mArea;
			int mCellsX = 0;
			int mCellsY = 0;
			std::vector<uint8_t> mCells;		// One bit each: solid from all sides
			std::vector<Node> mNodes;
			std::vector<Way> mWays;
			mutable std::vector<uint16_t> mBuffer;
			mutable std::vector<uint16_t> mCameFrom;
		};
	}
}

#endif
