/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what happens on Sonic's way while an update is downloading. Badniks and monitors come along, Robotnik wants the
*	update for himself, Tails and Knuckles drop by, and giant rings lead to the next zone. None of it can go wrong: Sonic takes care of
*	everything by himself, but only as long as nobody plays: then there are spikes, too, and who doesn't jump gets hurt.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <memory>
#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace updatescreen
	{
		// Sonic, as far as the show cares about him
		struct Runner
		{
			float mHeight = 0.0f;		// Of his feet above the ground
			float mRise = 0.0f;			// Pixels per second
			float mRoll = 0.0f;			// Seconds left as a ball on the ground
			bool mIsJumping = false;	// Up and down again
			bool mIsOnArc = false;		// Along the rings: "mHeight" comes from there
			bool mIsPlayed = false;		// By somebody, so he doesn't do anything by himself
			float mHurt = 0.0f;			// Seconds left in which nothing else can hurt him

			inline bool isBall() const  { return mIsJumping || mIsOnArc || mRoll > 0.0f; }
			void jump(float rise);
			void update(float timeElapsed);
		};

		class Show
		{
		public:
			static const int NUM_PLACES = 4;

		public:
			Show(int groundY, int runnerX);
			~Show();

			void setPlace(int place);			// Angel Island, Hydrocity, Mushroom Hill, Carnival Night

			// "way" is how far Sonic ran since the last time. True if he went through a giant ring: then it's time for the next place
			bool update(float timeElapsed, float way, bool isDownloading, int percent, Runner& runner);
			void drawBehind(Drawer& drawer, const Runner& runner);
			void drawInFront(Drawer& drawer, const Runner& runner);
			void drawFlash(Drawer& drawer, const Recti& rect);

			bool isFast() const;				// With speed shoes
			int getScore() const;
			int takeHits();					// How often he's got hurt since the last time
			void startPlaying();			// The points are counted from here on

		private:
			struct Internal;
			std::unique_ptr<Internal> mInternal;
		};
	}
}

#endif
