/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: who can walk around on the pages of the Sonic Gear: Sonic, Tails and Knuckles, and the little animals out of the
*	badniks, frame by frame from the player's ROM
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearCanvas.h"


namespace n3ds
{
	namespace gear
	{
		enum class Character : uint8 { SONIC, TAILS, KNUCKLES };

		// The game's own frame numbers
		struct Moves
		{
			uint8 mStand;
			uint8 mDuck;
			uint8 mHurt;
			uint8 mWalk[8];
			uint8 mRun[4];
			uint8 mRoll[4];
			uint8 mCharge[10];	// The spin dash
			uint8 mCheer[4];
			uint8 mSpecial[2];		// Flying or gliding
		};
		const Moves& getMoves(Character character);

		struct SpriteFrame
		{
			uint16 mFrame = 0;
			Bitmap mBitmap;
			Vec2i mOrigin;
			Vec2i mTop;				// The top of the head, from there, too
			int mBottom = 0;		// The lowest row with something in it, from the origin
		};

		// All frames someone needs. They face to the right, as in the game
		class Actor
		{
		public:
			void set(Character character, bool withMoves, const std::string& extraCharacter = std::string());		// Without them, just walking, running, standing and cheering. The last one is for those of a mod, which move like Sonic (see "extrachars")
			void release();
			bool prepare();				// One frame each time. False if they're all there
			inline Character getCharacter() const  { return mCharacter; }
			void draw(Canvas& canvas, int x, int y, uint8 frame, bool flip, int size = 2, int flash = 0, uint32 tint = 0) const;
			const SpriteFrame* getFrame(uint8 frame) const;		// For drawing it somewhere else. Null if it isn't there
			const SpriteFrame* getTails(int tick, bool flying) const;
			int getBottom(uint8 frame) const;
			Vec2i getTop(uint8 frame) const;
			void drawTails(Canvas& canvas, int x, int y, int tick, bool flying, bool flip) const;		// Behind him. Nothing for the others

		private:
			Character mCharacter = Character::SONIC;
			std::string mExtraCharacter;
			size_t mPrepared = 0;
			std::vector<SpriteFrame> mFrames;
			std::vector<SpriteFrame> mTails;
		};

		bool drawCritter(bool isFlicky, uint8 frame, SpriteFrame& outFrame);		// 2 for falling out, then 0 and 1; they face to the left

		bool drawMonitor(uint8 frame, SpriteFrame& outFrame);						// As in the levels, with what's in it: 0 is static, 2 a 1-up, 3 Robotnik, 4 rings, 5 shoes, 6 to 8 shields, 9 stars, 10 an S

		// Flash is how much brighter it is, of 256
		// Size is in halves: 1 is half as large, 4 is twice as large. A tint other than 0 colors it
		void drawSprite(Canvas& canvas, const Bitmap& bitmap, int left, int top, bool flip = false, int flash = 0, int size = 2, uint32 tint = 0);
		void drawSprite(Canvas& canvas, const SpriteFrame& frame, int x, int y, bool flip = false, int flash = 0, int size = 2, uint32 tint = 0);
	}
}

#endif
