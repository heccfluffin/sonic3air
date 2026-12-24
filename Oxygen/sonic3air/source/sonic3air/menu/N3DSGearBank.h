/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the page of the Ring Bank in the Sonic Gear: Robotnik's machine with the tank, himself in front of the vault, and the prizes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearCanvas.h"

#include "oxygen/platform/3ds/N3DSRingBank.h"


namespace n3ds
{
	namespace gear
	{
		class BankMachine
		{
		public:
			static const int KICKS = 3;			// Until it gives up

		public:
			void open(uint32 neon);				// The rings fall in again
			void release();
			bool prepare();						// Robotnik, from the ROM: a bit each time, so it doesn't stutter. True if something is new

			void step();						// 15 times a second
			bool kick();						// True if that was the last one it needed: there's a prize now
			void closePrize();

			inline bool hasPrize() const					{ return mHasPrize; }
			inline const ringbank::Prize& getLastPrize() const	{ return mPrize; }
			const std::string& getLine() const  { return mLine; }		// What Robotnik says to all of this
			std::string getSpokenLine() const	{ return mLine.substr(0, mSpoken); }		// What he got out so far

			uint64 getTankHash() const;			// Changes if it looks different
			void drawRoom(Canvas& canvas, const Recti& rect) const;		// Behind everything else, for any part of ROOM_RECT
			void drawTank(Canvas& canvas, const Recti& rect, uint32 neon);
			void drawRobotnik(Canvas& canvas, const Recti& rect, uint32 neon);
			void drawCase(Canvas& canvas, const Recti& rect, const ringbank::Prize& prize, uint32 neon);		// With the prize in it

			static std::string getName(const ringbank::Prize& prize);
			static std::string getDescription(const ringbank::Prize& prize);
			static void drawPicture(Canvas& canvas, const ringbank::Prize& prize, int centerX, int centerY);

		private:
			struct Spark		// A ring that flies out
			{
				Vec2f mPosition;
				Vec2f mSpeed;
			};

			float getGoal() const;		// How many rings lie in the tank
			std::string chooseLine() const;
			void makeRoom(uint32 neon);

		private:
			static constexpr int ROOM_Y = 26;
			static constexpr int ROOM_HEIGHT = 152;
			std::vector<uint32> mRoom;

			std::string mLine;
			size_t mSpoken = 0;
			float mLevel = 0.0f;
			int mTick = 0;
			int mKicks = 0;
			int mShaking = 0;			// Ticks left
			int mSinceBurst = 1000;
			bool mHasPrize = false;
			ringbank::Prize mPrize;
			std::vector<Spark> mSparks;

			static const int NUM_FACES = 4;		// Two while he talks, two when he's mad
			Bitmap mRobotnik[NUM_FACES];
			Vec2i mOrigins[NUM_FACES];
			int mPrepared = 0;
			bool mHasRobotnik = true;
		};
	}
}

#endif
