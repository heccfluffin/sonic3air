/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Dr. Robotnik's Mean Melon Machine on the top screen. He drops the badniks himself, and everybody in the glass balls comes from the player's ROM.
*	The rules and physics are in "oxygen/platform/3ds/N3DSMelon"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSMelon.h"

#include <memory>


namespace n3ds
{
	namespace melon
	{
		class Show
		{
		public:
			void start();
			void stop();
			~Show()  { stop(); }
			bool update(float timeElapsed);			// False once the player wants to go
			void render(float alpha);

		private:
			enum class Phase : uint8 { READY, PLAYING, PAUSED, OVER };

			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mSize;
				Vec2i mOrigin;
			};
			struct Spark
			{
				float mX, mY, mSpeedX, mSpeedY, mLeft;
				uint32 mColor;
			};
			struct Label
			{
				float mX, mY, mTime;
				std::string mText;
				bool mIsLarge;
			};

			bool prepare();							// One picture each time. False once all of them are there
			bool paintBall(int kind, Bitmap& outBitmap);
			void say(const char* const* lines, int count);
			void onEvent(const Event& event);
			void playStep(float timeElapsed);

			void drawPicture(const Picture& picture, int x, int y, const Color& color);
			void drawBall(int kind, float x, float y, float radius, const Color& color);
			void renderTank(float alpha);
			void renderLeft(float alpha);
			void renderRight(float alpha);
			void renderBox(float alpha);

		private:
			Game mGame;
			Phase mPhase = Phase::READY;
			float mTime = 0.0f;						// In this phase
			float mClock = 0.0f;
			float mTicksLeft = 0.0f;
			float mAim = 0.0f;
			float mAimSpeed = 0.0f;
			float mShake = 0.0f;
			float mFlash = 0.0f;
			int mShownPoints = 0;
			int mAlarm = 0;
			bool mIsBest = false;
			bool mWasPaid = false;
			bool mIsReady = false;
			std::string mLine;
			float mLineTime = 0.0f;
			std::vector<Spark> mSparks;
			std::vector<Label> mLabels;
			std::vector<Event> mEvents;

			std::unique_ptr<Picture> mBackground;
			std::unique_ptr<Picture> mHost[2];
			std::unique_ptr<Picture> mBalls[NUM_KINDS];
		};
	}
}

#endif
