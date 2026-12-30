#pragma once

#include "sonic3air/menu/N3DSSpyArt.h"

// Wawario has grabbed the microphone, and now everybody has to listen: the top screen while he's rapping, with the words, and the page with all the tracks that have been heard
namespace n3ds
{
	namespace spygame
	{
		class Stage
		{
		public:
			struct Victim
			{
				std::string mName;
				bool mIsBadnik = false;
				int mFigure = 0;
				bool mIsMe = false;
			};
			void start(int track, const Victim& victim);
			void stop()								{ mTrack = -1; }
			bool isOpen() const						{ return mTrack >= 0; }
			void update(float timeElapsed);			// Real time, since the song doesn't wait for anybody
			void startSong();
			void boo();								// They've had enough
			void judge(int cheers, int boos, bool isDecided);		// After the song, each time it changes
			void throwTomato();
			void render(Art& art, float alpha);

			inline int getTrack() const				{ return mTrack; }
			inline float getTime() const			{ return mTime; }
			bool isPlaying() const;					// The song, and nothing else
			inline bool isBooed() const				{ return mBooedTime >= 0.0f; }
			int getBeats() const;					// So far, for everybody who nods along

		private:
			void renderWords(float alpha);
			void renderWawario(Art& art, float alpha);

		private:
			struct Tomato { float mTime = 0.0f; float mFromX = 0.0f, mX = 0.0f, mY = 0.0f; };
			int mTrack = -1;
			Victim mVictim;
			float mTime = 0.0f;						// Since he has come up
			float mSong = -1.0f;					// Since the song has started, -1 for not yet
			float mBooedTime = -1.0f;
			float mVerdictTime = -1.0f;
			float mDecidedTime = -1.0f;
			int mCheers = 0;
			int mBoos = 0;
			std::vector<Tomato> mTomatoes;
			uint32 mDice = 1;
		};
	}
}
