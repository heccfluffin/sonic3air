/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the page of the Ring Bank in the Sonic Gear: a room on the Flying Battery with a capsule for the rings, Robotnik in front of the vault's hatch, and the prizes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSGearVaults.h"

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
			void open(int vault = -1);		// -1 for the player's current one						// The rings fall in again
			void release();
			bool prepare();						// Robotnik, from the ROM: a bit each time, so it doesn't stutter. True if something is new

			void step();						// 15 times a second
			bool kick();						// True if that was the last one it needed: there's a prize now
			void closePrize();

			// Now and then someone comes by, or a lucky ring comes through the pipe
			inline bool hasVisitor() const		{ return mVisitor != Visitor::NONE && mVisitTicks > 0; }
			void drawVisitor(Canvas& canvas) const;			// In front of everything else
			bool hasLuckyRing() const			{ return mLuckyRing > 0; }
			Recti getLuckyRect() const;						// Easy to hit
			void takeLuckyRing();
			inline bool hasSpark() const		{ return mVisitor == Visitor::SPARK && mVisitTicks > 5 && mVisitTicks < SPARK_LEAVES && mSparkCaught == 0; }		// It hides under the ceiling
			Recti getSparkRect() const;
			void catchSpark();

			// For the Vault Defense: the same capsule and hatch in a wider room, and so many rings in it. What he says comes from there, too
			void startDefense();
			inline bool isDefended() const		{ return mShift != 0; }
			inline int getVault() const			{ return mVault; }
			void setMotion(int sky, int belt, int liftY)  { mSkyMotion = sky;  mBeltMotion = belt;  mLiftY = liftY; }		// The last one in the room's coordinates
			inline int getShift() const			{ return mShift; }
			void setVault(int rings, int size)	{ mVaultRings = rings;  mVaultSize = size; }
			void say(const std::string& line)	{ mSaid = line; }
			void upset(int ticks)				{ mUpset = std::max(mUpset, ticks); }
			void shake(int ticks)				{ mShaking = std::max(mShaking, ticks); }
			const Bitmap& getExplosion(int frame) const		{ return mCapsule[EXPLOSION + frame]; }		// 0 to 5
			void drawRing(Canvas& canvas, int x, int y, int frame, const Recti& clip) const;

			inline bool hasPrize() const					{ return mHasPrize; }
			inline const ringbank::Prize& getLastPrize() const	{ return mPrize; }
			const std::string& getLine() const  { return mLine; }		// What Robotnik says to all of this
			std::string getSpokenLine() const	{ return mLine.substr(0, mSpoken); }		// What he got out so far

			uint64 getTankHash() const;			// Changes if it looks different
			void drawRoom(Canvas& canvas, const Recti& rect) const;		// Behind everything else, for any part of ROOM_RECT
			void drawScrolled(Canvas& canvas, const Recti& rect, int scroll) const;		// Again and again, every second time mirrored
			void drawTank(Canvas& canvas, const Recti& rect);
			void drawRobotnik(Canvas& canvas, const Recti& rect);
			void setAway(bool away)				{ mIsAway = away; }		// Robotnik isn't at his place
			void drawCase(Canvas& canvas, const Recti& rect, const ringbank::Prize& prize, uint32 neon);		// With the prize in it

			static std::string getName(const ringbank::Prize& prize);
			static std::string getDescription(const ringbank::Prize& prize);
			static void drawPicture(Canvas& canvas, const ringbank::Prize& prize, int centerX, int centerY);

		private:
			struct Spark		// A ring that flies out, or a piece of the capsule
			{
				int mPiece = -1;
				Vec2f mPosition;
				Vec2f mSpeed;
			};

			float getGoal() const;		// How many rings lie in the tank
			std::string chooseLine() const;
			void makeRoom();
			void loadRings();
			void makePile();
			int getDrop() const;		// 0 for none, or how far the next ring from the pipe has fallen
			int getGlint() const;		// 0 for none, or how far it is
			void drawBurst(Canvas& canvas, const Recti& clip) const;
			enum class Visitor { NONE, TAILS, KNUCKLES, EGG_ROBO, SPARK };
			static constexpr int SPARK_LEAVES = 130;
			void chooseVisitor();
			void stepVisitor();
			int getTier() const;		// Of the capsule: 0 for silver, 1 for gold, 2 for one like a Super Emerald, 3 for a vault's own
			void paintCapsule(Bitmap& bitmap) const;

		private:
			static constexpr int ROOM_Y = 26;
			static constexpr int ROOM_HEIGHT = 152;
			int mVault = 0;
			std::vector<uint32> mMoving;	// See "VaultPicture"
			int mSkyMotion = 0;
			int mBeltMotion = 0;
			int mLiftY = 0;
			std::vector<uint32> mRoom;
			Bitmap mTurned;					// The middle of the hatch
			float mTurn = 0.0f;
			bool mIsAway = false;

			std::string mLine;
			size_t mSpoken = 0;
			int mSpokenTicks = 0;		// Since he said all of it
			float mLevel = 0.0f;
			int mTick = 0;
			int mKicks = 0;
			int mShaking = 0;			// Ticks left
			int mSinceBurst = 1000;
			bool mHasPrize = false;
			ringbank::Prize mPrize;
			std::vector<Spark> mSparks;

			int mShift = 0;				// How far everything but the walls is moved to the right
			int mVaultRings = 0;
			int mVaultSize = 1;
			std::string mSaid;
			int mSaidTicks = 0;			// Left, 0 for until something else happens
			int mUpset = 0;				// Ticks left: just him, not the capsule

			Visitor mVisitor = Visitor::NONE;
			bool mVisitorReady = false;
			int mVisitIn = 0;			// Ticks until then
			int mVisitTicks = 0;		// Since then
			float mVisitorX = 0.0f;
			Actor mActor;
			BadnikPicture mEggRobo;
			Bitmap mSparkFrames[3];
			int mSparkCaught = 0;		// Ticks since then

			int mLuckyIn = 0;			// Ticks until then, 0 for not at all
			int mLuckyRing = 0;			// How far it is

			enum CapsuleFrame { CLOSED, OPENED, BUTTON, PIECE_1, PIECE_2, PIECE_3, EXPLOSION, NUM_CAPSULE_FRAMES = EXPLOSION + 6 };
			Bitmap mCapsule[NUM_CAPSULE_FRAMES];
			Bitmap mRings[16];			// Turning; the second half lies flat
			struct Resting				// Where a ring in the capsule ends up
			{
				int mX = 0;
				int mY = 0;
				int mFrame = 0;
			};
			std::vector<Resting> mPile;
			bool mHasCapsule = true;

			static const int NUM_FACES = 4;		// Two while he talks, two when he's mad
			Bitmap mRobotnik[NUM_FACES];
			Vec2i mOrigins[NUM_FACES];
			int mPrepared = 0;			// Of the capsule's frames
			int mPreparedFaces = 0;
			bool mHasRobotnik = true;
		};
	}
}

#endif
