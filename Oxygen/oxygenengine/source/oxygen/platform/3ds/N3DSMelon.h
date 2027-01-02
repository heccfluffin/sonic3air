/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Dr. Robotnik's Mean Melon Machine, the rules and the physics.
*	Badniks in glass balls fall into a tank. Two of the same kind become the next larger one, and the largest is Robotnik himself.
*	The screen is "sonic3air/menu/N3DSMelonShow". No graphics, sound or system calls in "Game", so it can be tested on a PC
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace melon
	{
		static const int NUM_KINDS = 11;
		static const int NUM_DROPPED = 5;			// Only the smallest ones get dropped
		static const int ROBOTNIK = NUM_KINDS - 1;
		static const int TANK_WIDTH = 152;
		static const int TANK_HEIGHT = 172;			// Up to the line nothing may stay above
		static const int MAX_KICKS = 3;
		static const int WARNING_TICKS = 180;		// That long above the line, and it's over

		float getRadius(int kind);
		const char* getName(int kind);
		int getPoints(int kind);					// For making one of these. NUM_KINDS for two Robotniks

		struct Ball
		{
			float mX = 0.0f;						// The tank's left side is 0, its floor is TANK_HEIGHT
			float mY = 0.0f;
			float mSpeedX = 0.0f;
			float mSpeedY = 0.0f;
			int mKind = 0;
			int mAge = 0;							// In ticks
			int mAbove = 0;							// For how long it has been sticking out
			bool mHasLanded = false;

			float getSize() const;					// Its radius right now, it grows a bit at first
		};

		struct Event
		{
			enum class Type : uint8_t { LANDED, MERGED, BLOWN_UP, KICK, OVER };

			Type mType;
			float mX = 0.0f;
			float mY = 0.0f;
			int mKind = 0;							// What it has become
			int mPoints = 0;
			int mChain = 1;							// How many right after each other
		};

		class Game
		{
		public:
			void start(uint32_t seed);
			void step(std::vector<Event>& outEvents);		// 60 times a second

			bool drop();							// False if it's too soon
			bool kick();							// Against the machine, everything jumps a bit
			void setAim(float x);

			inline float getAim() const				{ return mAim; }
			inline int getHeld() const				{ return mHeld; }
			inline int getNext() const				{ return mNext; }
			inline bool canDrop() const				{ return !mIsOver && mWait == 0; }
			inline int getKicks() const				{ return mKicks; }
			inline int getPointsSoFar() const		{ return mPoints; }
			inline int getLargest() const			{ return mLargest; }
			inline int getRobotniks() const			{ return mRobotniks; }
			inline int getDrops() const				{ return mDrops; }
			inline bool isOver() const				{ return mIsOver; }
			inline const std::vector<Ball>& getBalls() const  { return mBalls; }
			int getDanger() const;					// Ticks of the one that's been above the line for the longest

			std::string toText() const;				// To go on later
			bool fromText(const std::string& text);

		private:
			uint32_t random(uint32_t range);
			int pick();
			void move(float seconds);
			void collide(std::vector<Event>& outEvents);
			void merge(size_t first, size_t second, std::vector<Event>& outEvents);

		private:
			std::vector<Ball> mBalls;
			uint32_t mRandom = 1;
			float mAim = TANK_WIDTH * 0.5f;
			int mHeld = 0;
			int mNext = 0;
			int mWait = 0;
			int mKicks = MAX_KICKS;
			int mPoints = 0;
			int mLargest = 0;
			int mRobotniks = 0;
			int mDrops = 0;
			int mChain = 0;
			int mChainTicks = 0;
			bool mIsOver = false;
		};

		struct Record
		{
			int mBest = 0;
			int mLargest = -1;						// Ever made, nobody at first
			int mRobotniks = 0;
			int mGames = 0;
			uint32_t mPaidOn = 0;					// YYYYMMDD of the last voucher: one a day, for a Robotnik
			std::string mGame;						// One that isn't over

			std::string toText() const;
			bool fromText(const std::string& text);
		};
		const Record& getRecord();
		bool onRobotnik();							// True if there's a voucher for it
		bool onOver(const Game& game);				// True if it's the best one
		void keepGame(const Game& game);			// Somebody wants to leave
		void setRunning(const Game* game);			// The one being played right now, or none
		void keepRunning();							// HOME, POWER or the end of the app: goes on with it next time
	}
}

#endif
