/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, everything around the fight itself. The rules are in "N3DSBoxing.h", the picture in "N3DSBoxingRing.h"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSBoxingRing.h"
#include "oxygen/drawing/DrawerTexture.h"

#include <map>
#include <memory>


namespace n3ds
{
	namespace boxing
	{
		class Show
		{
		public:
			static const int NUM_CHARACTERS = 3;

			void startMenu(int character);							// 0 Sonic, 1 Tails, 2 Knuckles
			void startPrank(int character, const uint32_t* colors, const std::string& from);	// He only stays until the bell, and there's no way out
			void stop();
			bool update(float timeElapsed);			// False once it's over, or the player wants to go
			bool updateFrame();						// The same, for the game's own frames
			void render(Drawer& drawer, const Recti& rect, float alpha);

			inline const Match& getMatch() const	{ return mMatch; }
			inline bool isReady() const				{ return mIsReady; }
			int getPrize() const;					// In rings, for a prank
			void refusePause();

		private:
			void startMatch(int round);
			void startAny(int character, const uint32_t* colors);
			void step();							// 1/60 second
			Buttons readButtons();
			void onEvent(const Event& event);
			void say(const char* const* lines, int count, int ticks);
			void playSound(uint8 sfx);
			void setMusic(bool isOn);
			void drawText(int x, int y, const char* text, uint32_t color, int align);		// -1 from the left, 0 in the middle, 1 from the right
			void drawPanel(int x, int y, int width, int height);
			void drawControls(bool isLarge);
			void drawTexts();

		private:
			Match mMatch;
			std::unique_ptr<Ring> mRing;
			DrawerTexture mTexture;
			std::vector<Event> mEvents;
			std::string mFrom;
			int mCharacter = 0;
			bool mIsPrank = false;
			bool mIsReady = false;
			bool mIsPaused = false;
			bool mIsOver = false;
			bool mIsDirty = false;
			bool mWasPaid = false;
			bool mIsBest = false;
			bool mIsFirstWin = false;
			bool mIsSongOn = false;
			uint64 mSong = 0;
			float mTicksLeft = 0.0f;
			int mOverTicks = 0;
			int mPauseTicks = 0;
			uint32_t mClock = 0;
			uint16_t mHeld = 0xffff;				// Whatever's held down since before doesn't count
			uint16_t mPressed = 0;
			std::string mLine;
			int mLineTicks = 0;
			const char* mHint = nullptr;
			int mHintTicks = 0;
			int mKnown[9] = { 0 };					// How often they got out of the way of each kind of punch
		};
	}
}

#endif
