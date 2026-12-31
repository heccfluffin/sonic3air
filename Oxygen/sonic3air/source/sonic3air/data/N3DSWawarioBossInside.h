/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario as a boss, what his fight (N3DSWawarioBoss) and the acts' own moves (N3DSWawarioActs) share
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSSpyProps.h"


namespace n3ds
{
	namespace wawarioboss
	{
		namespace inside
		{
			using namespace pranktools;
			using gearsounds::Sound;
			namespace props = spygame::props;

			enum class Move
			{
				BARGES_IN, BEATS_UP, THROWS_OUT, POSES,		// How it begins
				RESTS, REVS, DASHES, BONKS,					// Faster than he can think, and that's not saying much
				LEAPS, HOVERS, SLAMS, SITS,
				EATS, SPITS,
				CROWD,										// Five of him
				TWIRLS, STAGGERS,
				LIFTS, THROWS,								// Look what he's found
				ACTS,										// Something only this boss does (see N3DSWawarioActs.cpp)
				BLAZES, BREATHES,							// Angel Island's machines set things on fire. So does he, with his feet
				VORTEX,										// Hydrocity: who needs a fan?
				DIGS, TUNNELS, BURSTS,						// Marble Garden: his head is the drill
				PINBALLS,									// Carnival Night: and he's the ball
				LAPS,										// The Flying Battery: floor, wall, ceiling, wall
				QUAKES,										// Something's always falling down in the Ice Cap
				WINDS_UP, PUNCHES,							// Launch Base's big arms, but only one of them is big
				BOWLS,										// Mushroom Hill's logs, Lava Reef's boulders
				BLINKS,										// Sky Sanctuary: everywhere at once
				ORBITS,										// And with things going around him
				PLAYS_DEAD, GROWS,
				PINBALL, CRASHES, GONE						// How it ends
			};

			struct Thing
			{
				enum class Kind
				{
					GARLIC, WAVE, COIN, PUFF, STAR, FIRE, FALLS, ROLLS,
					FLIES,									// Any way it likes: with gravity, bounces, a tail of smoke, or after somebody
					STRIKES									// From the top to the bottom, after a warning: lightning, water, fire
				};
				Kind mKind = Kind::PUFF;
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
				bool mIsGone = false;
				uint8 mPicture = 0;
				float mSize = 1.0f;
				float mFloor = 0.0f;
				float mGravity = 0.0f;
				float mSpin = 0.0f;
				float mHoming = 0.0f;
				int mBounces = 0;
				int mStays = 300;
				bool mBreaks = false;				// When somebody jumps on it
				bool mTurnsBack = false;			// Like a boomerang
				bool mPointsAhead = false;
				bool mBursts = false;				// Into flames, on the floor
			};

			// Every boss could do something. He's seen it, once, and does it better. Or faster, at least
			struct Act
			{
				enum class Finale { MEGA, POCKET, GOLDEN };

				uint16 mZoneAct;
				uint32 mFirst, mLast;			// Where the boss' own code is, if there's more than one in that act
				const char* mTitle;
				const char* mBoast;
				Finale mFinale;
				bool mIsFinal;					// There's another song for those
				uint8 mFalling;
				uint8 mRolling;
				static const int MOST_MOVES = 6;
				struct Own						// One of these, or one that others have, too
				{
					void (*mUpdate)();
					Move mMove;
				};
				Own mMoves[MOST_MOVES];
			};
			uint16 getZoneAct();						// The act it says on the title card: a burnt Angel Island 1 already is act 2 inside
			const Act& findAct(uint16 zoneAct, uint32 code);		// Also for places that have none
			extern const Act* gAct;
			void updateGiant();										// Instead of an act's own moves, once he's as big as a robot

			// Once he should have been beaten, he turns into something else. Next to his moves, that does two things all by itself
			struct Habit
			{
				enum class Kind
				{
					NONE,
					RAIN, ROLL, STRIKE, SHOT,		// Every so many frames
					ORBIT,							// So many of them
					WIND,							// So long to one side, then to the other
					TRAIL,							// Every so many pixels
					BUBBLE, TWIN
				};
				Kind mKind;
				uint8 mPicture;
				int mEvery;
			};
			struct Form
			{
				using Habit = inside::Habit;
				uint16 mZoneAct;
				uint32 mFirst, mLast;
				const char* mName;
				const char* mLine;
				float mSize;
				uint32 mTint;
				Habit mHabits[2];

				bool has(Habit::Kind kind) const	{ return mHabits[0].mKind == kind || mHabits[1].mKind == kind; }
				Color getTint() const				{ return Color((float)((mTint >> 16) & 0xff) / 255.0f, (float)((mTint >> 8) & 0xff) / 255.0f, (float)(mTint & 0xff) / 255.0f); }
			};
			const Form* findForm(uint16 zoneAct, uint32 code);		// Not everywhere: the very last bosses just get bigger
			extern const Form* gForm;
			extern Vec2f gTwin;
			extern bool gHasTwin;									// In this frame
			void beginForm();
			void updateForm();
			void updateGrowing();
			bool isInBubble();										// It takes the first hit
			void popBubble();

			const int MOST_HITS = 8;

			struct Fight
			{
				bool mIsRunning = false;
				bool mTakesOver = false;
				bool mHoldsClock = false;
				uint32 mClock = 0;				// The time and the wait for a super form's next ring, while they stand still
				uint16 mRingWait = 0;
				Move mMove = Move::GONE;
				int mTicks = 0;					// In this move
				int mAge = 0;
				Vec2f mPosition;				// His feet
				Vec2f mSpeed;
				bool mToRight = true;
				int mHits = MOST_HITS;
				int mFlash = 0;					// Since he was hit
				float mSize = 1.0f;
				bool mHasGrown = false;
				bool mHasThrown = false;
				int mRounds = 0;				// How often he still does it
				Move mLast = Move::RESTS;
				float mStoodAt = 0.0f;			// Where the character had ground below the feet
				int mInAir = 0;
				bool mIsMidAir = false;			// There isn't any ground. He hasn't noticed
				Vec2f mCamera;
				Vec2f mBossOffset;
				Vec2f mBossPull;				// Into the picture, or nobody would see how it begins
				Vec2f mBossSpeed;
				int mCombo = 0;
				int mWasSafe = 0;
				Vec2f mTrail[6];
				int mShake = 0;
				int mRefuses = 0;
				int mTurn = 0;					// Which one of the zone's specialties is next
				int mSide = 0;					// While he runs around the picture: floor, right, ceiling, left
				Vec2f mTarget;
				int mPart = 0;					// Of an act's own move, and for how long
				int mPartTicks = 0;
				float mWay = 0.0f;
				int mAct = 0;					// Which one of the act's own moves
				bool mIsMirrored = false;		// For him, down is up
				int mBlurUntil = -1;				// His arms go around: they're seen in more than one place until then
			};
			extern Fight gFight;
			extern std::vector<Thing> gThings;

			// An act's own move says each frame how he looks, and what else is there
			struct Look
			{
				uint8 mPicture = 0;
				float mAngle = 0.0f;
				bool mTurns = true;				// To where he's going. Some pictures look the same from both sides
				bool mIsHidden = false;
				bool mHasTrail = false;
				bool mIsSafe = false;			// Nothing can touch him, and he can't either
				bool mIsDangerous = false;		// Only from above
				Color mColor = Color::WHITE;
			};
			struct Prop
			{
				uint8 mPicture;
				Vec2f mPosition;
				float mAngle, mSize;
				bool mIsFlipped, mIsInFront;
				Color mColor;
			};
			extern Look gLook;
			extern std::vector<Prop> gProps;

			Vec2f getCharacter();
			Vec2f getCamera();
			float getScreenWidth();
			float getScreenHeight();
			int dice(int range);
			bool isAttacking();
			int getMood();								// 0 to 2. It doesn't get better
			float getHaste();
			int getTwist();							// How many hits he has left when he pretends that it's over
			Vec2f getMiddle();
			void getArena(float& outLeft, float& outRight);
			float getFloor(float x);
			void faceThem();
			void moveOnFloor(float speed);
			void hurt(float fromX);
			void enter(Move move);
			void add(Thing::Kind kind, const Vec2f& position, const Vec2f& speed);
			void addDanger(Thing::Kind kind, uint8 picture, const Vec2f& position, const Vec2f& speed, float size);
			void addPuffs(const Vec2f& position, int number);
			void addStars(const Vec2f& position, int number);
			void shout(const char* text, int ticks);

			// Without a picture, for this frame
			void drawLight(const Vec2f& position, float size, const Color& color);
			void drawFrame(const Vec2f& position, const Vec2f& size);
			void drawRain(const Vec2f& position);
			void drawGlow(const Vec2f& position, const Vec2f& size, const Color& color, int layer);
			void drawStrip(const Vec2f& position, float width, float height);

			template<size_t NUM> void shoutAny(const char* const (&texts)[NUM], int ticks)
			{
				static size_t last = 0;
				size_t next = (size_t)dice((int)NUM);
				if (next == last)
					next = (next + 1) % NUM;
				last = next;
				shout(texts[next], ticks);
			}
		}
	}
}

#endif
