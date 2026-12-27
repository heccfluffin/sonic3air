/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's capsule machine on the top screen. It's the gumball machine of the bonus stage, and like all the
*	figures it comes from the player's ROM. What's in the capsules is decided in "oxygen/platform/3ds/N3DSCapsules"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearActors.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSCapsules.h"

#include <map>
#include <memory>
#include <vector>


namespace n3ds
{
	namespace capsules
	{
		void drawCapsule(int x, int y, int size, uint32 rgb, float open, float alpha);		// Around its center; open from 0 to 1

		class Show
		{
		public:
			void start(uint8 character);			// 1 for Sonic (and any other number), 2 for Tails, 3 for Knuckles
			void stop();
			bool update(float timeElapsed);			// False once the player wants to go
			void render(float alpha);

		private:
			enum class Phase : uint8 { IDLE, PAYING, TURNING, FALLING, SHAKING, OPEN, SEVERAL, SHELVES };
			static const int SEVERAL_COUNT = 10;
			static const int NUM_MACHINE_FRAMES = 6;

			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mSize;
				Vec2i mOrigin;
			};

			void prepare();
			void setPhase(Phase phase);
			void buy(int count);
			void reveal();							// The sounds and what he says about it
			void say(const char* const* lines, int count);
			void say(const std::string& line);

			static bool drawFigure(int figure, Bitmap& outBitmap, Vec2i& outOrigin);
			Picture* getFigure(int figure, bool gold);		// Null while it isn't there yet
			Picture* getActorPicture(const gear::SpriteFrame* frame);
			void drawPicture(const Picture& picture, int x, int y, const Color& color);
			void drawFigureOn(int figure, bool gold, int centerX, int bottom, int maxWidth, int maxHeight, int maxSize, const Color& color);

			void renderMachine(float alpha);
			void renderHost(float alpha);
			void renderPlayer(float alpha);
			void renderInfo(float alpha);
			void renderReveal(float alpha);
			void renderSeveral(float alpha);
			void renderShelves(float alpha);

		private:
			Phase mPhase = Phase::IDLE;
			float mTime = 0.0f;				// In this phase
			float mClock = 0.0f;			// Of everything that moves
			std::vector<Capsule> mCapsules;	// The ones just bought
			int mSounds = 0;				// Played in this phase
			int mSelected = 0;				// Figure on the shelves
			int mShownKinds = 0;			// The numbers wait until the capsule is open
			int mShownGold = 0;

			std::string mLine;				// What Robotnik says
			float mLineTime = 0.0f;

			gear::Actor mPlayer;
			std::map<const gear::SpriteFrame*, std::unique_ptr<Picture>> mActorPictures;
			std::unique_ptr<Picture> mBackground;
			std::unique_ptr<Picture> mMachineFrames[NUM_MACHINE_FRAMES];
			std::unique_ptr<Picture> mHost[2];
			std::unique_ptr<Picture> mFigures[NUM_FIGURES][2];		// The second one is in gold
			bool mDidPrepare = false;		// One thing each frame
		};
	}
}

#endif
