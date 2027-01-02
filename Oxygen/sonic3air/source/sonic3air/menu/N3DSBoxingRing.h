/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, the picture. Puts together each frame by itself, pixel by pixel: a special stage rolls by far
*	below, the ring floats above it, and he fills most of what's left. No graphics calls in here, so it can be looked at on a PC
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBoxing.h"
#include "sonic3air/menu/N3DSBoxingArt.h"

#include <cstdint>
#include <vector>


namespace n3ds
{
	namespace boxing
	{
		class Ring
		{
		public:
			static const int WIDTH = 400;
			static const int HEIGHT = 240;

			typedef bool (*ReadRom)(uint32_t address, uint8_t* outData, size_t size);

			// Who's fighting: 0 Sonic, 1 Tails, 2 Knuckles. Their colors can be changed, 0xRRGGBB for each of the palette's 16, or null
			void start(ReadRom readRom, int character, const uint32_t* colors);
			bool prepare();										// A bit each time, false once everything's there
			inline float getProgress() const					{ return (float)mPrepared / (float)NUM_PICS; }

			void onEvent(const Event& event, const Match& match);
			void step(const Match& match);						// 60 times a second, after the match did
			void paint(const Match& match, uint32_t* pixels);	// WIDTH x HEIGHT, as 0xAABBGGRR

			bool wantsStop() const								{ return mStop > 0 || (mZoom > 0 && (mClock & 1) != 0); }	// A hard hit: everything stands still for a moment, or takes longer
			inline float getFlash() const						{ return mFlash; }

			static bool isIntro(const Match& match);			// The long way to the first bell
			static int getIntroSound(int ticks);				// What can be heard then, 0 for nothing
			static const int NUM_SPEECHES = 3;
			inline void askForPatience()						{ mPatience = 100; }		// Somebody wants to skip it, but can't yet
			inline void setSpeech(int speech)					{ mSpeech = speech % NUM_SPEECHES; }

			static bool paintPortrait(uint32_t* pixels, int width, int height, bool isDark);	// For the menu, half as large

		private:
			struct Picture
			{
				int mWidth = 0, mHeight = 0, mOriginX = 0, mOriginY = 0;
				std::vector<uint8_t> mPixels;
				std::vector<int16_t> mLeft, mRight;				// What there is in each line
			};
			struct Small										// Somebody from the ROM, or something painted here
			{
				int mWidth = 0, mHeight = 0, mOriginX = 0, mOriginY = 0;
				std::vector<uint32_t> mPixels;
			};
			enum class Spark : uint8_t { STAR, DUST, STEAM, SWEAT, RING, PUFF, GLINT, CONFETTI, SHOCK, BIRD, STARLET, STREAK, SPLASH };
			struct Particle
			{
				Spark mKind;
				float mX, mY, mSpeedX, mSpeedY, mFall;
				int mAge, mLife;
				float mSize;
				uint32_t mColor;
			};
			struct Look											// Of him, right now
			{
				int mPic = GUARD0;
				bool mFlip = false;
				float mX = 200.0f, mY = 204.0f, mScaleX = 1.0f, mScaleY = 1.0f;
				bool mIsShown = true;
				float mShadow = 1.0f;
				float mShadowX = 200.0f;
				float mLean = 0.0f;								// To the side, per line above his feet
			};

			void unpack(int index);
			void makeStage();
			void makePlayer();
			void removeHands(Small& frame, const std::vector<uint8_t>& glovePixels, int firstSide, int lastSide) const;
			void removeArm(Small& frame, const std::vector<uint8_t>& glovePixels, bool isLeft) const;
			void makeLook(const Match& match);
			void showWord(int pic, int ticks, int x, int y);

			void paintStage(uint32_t* pixels);
			void paintSky(uint32_t* pixels);
			void paintRing(uint32_t* pixels, int shakeX, int shakeY);
			void paintBoxer(const Match& match, uint32_t* pixels);
			void paintPlayer(const Match& match, uint32_t* pixels);
			void paintParticles(uint32_t* pixels);
			void paintSweat(uint32_t* pixels);
			void paintHud(const Match& match, uint32_t* pixels);
			void paintWords(const Match& match, uint32_t* pixels);
			void paintFlash(uint32_t* pixels);

			// See N3DSBoxingFlair.cpp
			void impact(float x, float y, int kind, int ticks, float punch);
			void stepFlair(const Match& match);
			void stepWin(const Match& match);
			void paintFocus(uint32_t* pixels, float x, float y, float inner, int count, float width, uint32_t color, int amount);
			void paintImpact(uint32_t* pixels);
			void paintInk(uint32_t* pixels);
			bool isInk() const  { return (mImpact > 0 && mImpactKind == 3 && mImpactAge < 9); }
			void makeBall();
			void drawBall(uint32_t* pixels, float x, float y, float radius, bool isRed, uint32_t tint, int amount);
			void paintPunch(uint32_t* pixels);
			void paintCracks(uint32_t* pixels, int shakeX, int shakeY);
			void paintBanner(uint32_t* pixels, int y, int half, int ticks, const uint32_t* rgb);
			void paintCutIn(uint32_t* pixels, int ticks);
			void paintCombo(uint32_t* pixels);
			void paintRays(uint32_t* pixels);
			void paintBelt(const Match& match, uint32_t* pixels);

			// See N3DSBoxingIntro.cpp
			void makeSky();
			void makePortraits();
			void stepIntro(const Match& match);
			void paintIntro(const Match& match, uint32_t* pixels);
			void paintIntroBars(const Match& match, uint32_t* pixels);
			void drawCaption(uint32_t* pixels, int x, int y, const char* text, uint32_t color, int letters);

			void drawPic(uint32_t* pixels, int index, float x, float y, float scaleX, float scaleY, bool flip, uint32_t tint = 0, int amount = 0, bool half = false);
			void drawSmall(uint32_t* pixels, const Small& small, float x, float y, float scaleX, float scaleY, float angle, bool flip, uint32_t tint = 0, int amount = 0);
			void drawShade(uint32_t* pixels, float x, float y, float radiusX, float radiusY);
			void paintCloud(uint32_t* pixels, Spark kind, const uint32_t* colors);
			void drawDisc(uint32_t* pixels, float x, float y, float radius, const uint32_t* colors, int count);
			void drawDrop(uint32_t* pixels, float x, float y, float tailX, float tailY, float radius, const uint32_t* colors, bool isShiny);
			void drawTurningRing(uint32_t* pixels, float x, float y, float radius, float angle);
			void drawBurst(uint32_t* pixels, float x, float y, float radius, int spikes, float angle);
			void drawLine(uint32_t* pixels, float x0, float y0, float x1, float y1, int width, uint32_t color, uint32_t edge);
			void fill(uint32_t* pixels, int x, int y, int width, int height, uint32_t color);
			void addSpark(Spark kind, float x, float y, float speedX, float speedY, float fall, int life, float size, uint32_t color = 0);
			void addDust(float x, float y, float width, int count, float size);
			void shake(float strength);
			uint32_t random(uint32_t range);

		private:
			ReadRom mReadRom = nullptr;
			int mCharacter = 0;
			uint32_t mPlayerColors[16] = { 0 };
			bool mHasColors = false;
			int mPrepared = 0;
			bool mIsReady = false;
			uint32_t mRandom = 12345;

			std::vector<Picture> mPics;
			static const int NUM_TAILS = 14;
			Small mTails[NUM_TAILS];
			int mStomp = 100;						// Since his foot came down, and which one it was
			int mStomps = 0;
			float mPan = 0.0f;						// How far up the camera went with him, in pixels
			float mPanBefore = 0.0f;
			float mSkyFrom = 0.0f;
			float mSky = 0.0f;						// 1: high up there
			float mAside = 0.0f;									// How far he went out of the way, in pixels
			float mLean = 0.0f;									// For the next picture
			bool mIsBehindHorizon = false;						// For the next sphere or ring: only what looks over the edge of the ball
			bool mOnlyGlove = false;							// WIND: only the glove that's up
			Small mFrames[15];									// The player, from behind; 0 and 12 are 1 and 2 without hands, 13 and 14 are 5 and 8 with all of them
			// The sky
			struct Star { uint16_t mX, mY; uint32_t mColor; };
			std::vector<Star> mStars;
			uint32_t mSkyBands[128];
			std::vector<uint8_t> mDeathEgg;
			uint32_t mEggColors[16];

			Small mPortraits[6];								// From the front, for the intro
			int mSpeech = 0;
			int mPatience = 0;
			std::vector<uint16_t> mStage;
			std::vector<uint16_t> mGas;							// How thick the clouds are
			uint32_t mColors[2][256];

			int mClock = 0;
			float mRoll = 0.0f;									// The special stage
			int mStageRound = -1;
			float mShake = 0.0f;
			float mFlash = 0.0f;
			int mStop = 0;
			int mZoom = 0;
			int mImpact = 0;								// Nothing but lines around it, for that many ticks
			int mImpactKind = 0;
			int mImpactAge = 0;
			float mImpactX = 200.0f, mImpactY = 120.0f;
			float mPunch = 0.0f;							// How much closer the camera is
			int mFocus = 0;
			std::vector<uint32_t> mCopy;
			std::vector<uint8_t> mBallSkin, mBallAround, mBallLight;
			float mBallTurn = 0.0f;							// Once around is 1
			float mBallBefore = 0.0f;
			int mCracks = 999;								// Ticks since the floor broke
			float mCracksX = 200.0f, mCracksY = 206.0f, mCracksSize = 100.0f;
			int mCombo = 0, mComboTicks = 0;
			int mEggHit = 0;								// Ticks since somebody flew into the Death Egg
			int mClipTop = 0, mClipBottom = HEIGHT;			// For a picture in a strip
			Look mLook;
			float mSway = 0.0f;
			float mPlayerX = 200.0f, mPlayerY = 234.0f;
			float mShownHealth = 100.0f, mShownHis = 100.0f;
			int mHitClock = 0;									// Since he got one
			int mGreen = 0;
			int mWord = -1;										// Shown in the middle for a while
			int mWordTicks = 0;
			int mWordX = 200, mWordY = 100;
			float mBallX = 0.0f, mBallY = 0.0f, mBallSize = 0.0f;
			std::vector<Particle> mParticles;
		};
	}
}

#endif
