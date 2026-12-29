/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: badniks from Sonic 1 (see header). They act like they always did
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSClassicBadniks.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSGearActors.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace classicbadniks
	{
		namespace
		{
			using namespace pranktools;

			#include "sonic3air/data/N3DSClassicBadniksArt.h"

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2i getCamera()			{ return Vec2i(emu().readMemory16(0xffffee80), (int16)emu().readMemory16(0xffffee84)); }

			struct Badnik
			{
				int mKind = 0;
				Vec2f mPosition;			// Its feet
				Vec2f mSpeed;
				bool mToRight = false;		// They all look to the left in their pictures
				int mState = 0;
				int mTicks = 0;				// In this state
				int mAge = 0;
				bool mIsGone = false;
			};
			std::vector<Badnik> gBadniks;

			struct Ball
			{
				int mPicture = 0;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mGravity = 0.0f;
				int mTicks = 0;
			};
			std::vector<Ball> gBalls;

			uint64 gKeys[NUM_PICTURES] = { 0 };

			struct Size { int mWidth; int mHeight; };
			const Size SIZES[NUM_KINDS] = { { 38, 28 }, { 40, 30 }, { 40, 24 }, { 22, 36 }, { 28, 30 }, { 22, 38 }, { 26, 22 } };

			void setState(Badnik& badnik, int state)
			{
				badnik.mState = state;
				badnik.mTicks = 0;
			}

			void drawAt(int picture, int x, int y, bool flip, uint16 queue)
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], Vec2i(x, y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, Color::WHITE);
			}

			bool hasGroundAhead(const Badnik& badnik, float ahead)
			{
				float ground = 0.0f;
				return findGround(roundToInt(badnik.mPosition.x + ahead), roundToInt(badnik.mPosition.y) - 12, 28, ground);
			}

			bool hasWallAhead(const Badnik& badnik, float ahead)
			{
				return robotnikraid::isSolid(roundToInt(badnik.mPosition.x + ahead), roundToInt(badnik.mPosition.y) - 18);
			}

			// Along the ground, slopes included. False if it can't go on there
			bool walk(Badnik& badnik, float speed)
			{
				const float step = badnik.mToRight ? speed : -speed;
				if (hasWallAhead(badnik, step + (badnik.mToRight ? 14.0f : -14.0f)) || !hasGroundAhead(badnik, step + (badnik.mToRight ? 8.0f : -8.0f)))
					return false;
				badnik.mPosition.x += step;
				findGround(roundToInt(badnik.mPosition.x), roundToInt(badnik.mPosition.y) - 14, 30, badnik.mPosition.y);
				return true;
			}

			// Through the air. True once it lands
			bool fall(Badnik& badnik, float gravity)
			{
				badnik.mSpeed.y = std::min(badnik.mSpeed.y + gravity, 9.0f);
				if (!hasWallAhead(badnik, badnik.mSpeed.x + ((badnik.mSpeed.x > 0.0f) ? 12.0f : -12.0f)))
					badnik.mPosition.x += badnik.mSpeed.x;
				float ground = 0.0f;
				const float to = badnik.mPosition.y + badnik.mSpeed.y;
				if (badnik.mSpeed.y >= 0.0f && findGround(roundToInt(badnik.mPosition.x), roundToInt(badnik.mPosition.y) - 8, roundToInt(badnik.mSpeed.y) + 10, ground))
				{
					badnik.mPosition.y = ground;
					badnik.mSpeed.y = 0.0f;
					return true;
				}
				badnik.mPosition.y = to;
				return false;
			}

			void shoot(int picture, const Vec2f& position, const Vec2f& speed, float gravity)
			{
				if (gBalls.size() >= 12)
					return;
				Ball ball;
				ball.mPicture = picture;
				ball.mPosition = position;
				ball.mSpeed = speed;
				ball.mGravity = gravity;
				gBalls.push_back(ball);
			}

			void move(Badnik& badnik, const Vec2f& character)
			{
				const float distance = character.x - badnik.mPosition.x;
				const bool isRight = (distance > 0.0f);
				switch (badnik.mKind)
				{
					case MOTOBUG:
						// Drives, thinks for a second at each edge, turns around
						if (badnik.mState == 0)
						{
							if (!walk(badnik, 1.0f))
								setState(badnik, 1);
						}
						else if (badnik.mTicks > 59)
						{
							badnik.mToRight = !badnik.mToRight;
							setState(badnik, 0);
						}
						break;

					case CRABMEAT:
						// Two steps to the side, then a shot out of each claw
						if (badnik.mState == 0)
						{
							if (!walk(badnik, 0.5f) || badnik.mTicks > 127)
								setState(badnik, 1);
						}
						else
						{
							if (badnik.mTicks == 60)
							{
								shoot(CRAB_BALL, badnik.mPosition + Vec2f(-16.0f, -24.0f), Vec2f(-1.0f, -4.0f), 0.21875f);
								shoot(CRAB_BALL, badnik.mPosition + Vec2f(16.0f, -24.0f), Vec2f(1.0f, -4.0f), 0.21875f);
							}
							if (badnik.mTicks > 119)
							{
								badnik.mToRight = !badnik.mToRight;
								setState(badnik, 0);
							}
						}
						break;

					case BUZZ_BOMBER:
						// Passes by quickly, and stops to shoot when somebody is below it
						if (badnik.mState == 0)
						{
							badnik.mPosition.x += badnik.mToRight ? 3.0f : -3.0f;
							if (std::fabs(distance) < 96.0f && character.y > badnik.mPosition.y && badnik.mTicks > 30 && isRight == badnik.mToRight)
								setState(badnik, 1);
							else if (std::fabs(distance) > 260.0f && isRight != badnik.mToRight)
								badnik.mToRight = isRight;
						}
						else
						{
							if (badnik.mTicks == 45)
								shoot(BUZZ_SHOT, badnik.mPosition + Vec2f(badnik.mToRight ? 12.0f : -12.0f, 2.0f), Vec2f(badnik.mToRight ? 2.0f : -2.0f, 2.0f), 0.0f);
							if (badnik.mTicks > 90)
								setState(badnik, 0);
						}
						break;

					case SPLATS:
						// Never stops hopping
						if (badnik.mAge == 1)
							badnik.mSpeed = Vec2f(0.0f, -4.0f);
						badnik.mSpeed.x = badnik.mToRight ? 1.4f : -1.4f;
						if (fall(badnik, 0.21875f))
							badnik.mSpeed.y = -4.6f;
						if (std::fabs(distance) > 170.0f)
							badnik.mToRight = isRight;
						else if (hasWallAhead(badnik, badnik.mToRight ? 15.0f : -15.0f))
							badnik.mToRight = !badnik.mToRight;
						break;

					case ROLLER:
						if (badnik.mState == 0)
						{
							// Looks up. Then it's a ball
							badnik.mToRight = isRight;
							if (badnik.mTicks > 60 && std::fabs(distance) < 260.0f)
							{
								badnik.mSpeed = Vec2f(isRight ? 4.6f : -4.6f, 0.0f);
								setState(badnik, 1);
								playSound(0xab);
							}
						}
						else
						{
							fall(badnik, 0.3f);
							if (hasWallAhead(badnik, badnik.mToRight ? 18.0f : -18.0f) || (badnik.mTicks > 90 && std::fabs(distance) > 230.0f))
							{
								badnik.mSpeed = Vec2f(0.0f, 0.0f);
								setState(badnik, 0);
							}
						}
						break;

					case BURROBOT:
						if (badnik.mState == 0)
						{
							if (!walk(badnik, 0.8f) || badnik.mTicks > 200)
							{
								badnik.mToRight = !badnik.mToRight;
								badnik.mTicks = 0;
							}
							if (std::fabs(distance) < 90.0f && badnik.mTicks > 40)
							{
								// At them!
								badnik.mToRight = isRight;
								badnik.mSpeed = Vec2f(isRight ? 1.2f : -1.2f, -4.4f);
								setState(badnik, 1);
							}
						}
						else if (fall(badnik, 0.17f))
							setState(badnik, 0);
						break;

					case BATBRAIN:
						// Down to them, straight along, and up again
						badnik.mSpeed.x += clamp((isRight ? 1.9f : -1.9f) - badnik.mSpeed.x, -0.04f, 0.04f);
						badnik.mToRight = (badnik.mSpeed.x > 0.0f);
						badnik.mSpeed.y += clamp((character.y + 8.0f + std::sin((float)badnik.mAge * 0.05f) * 46.0f - 20.0f - badnik.mPosition.y) * 0.02f - badnik.mSpeed.y, -0.08f, 0.08f);
						badnik.mPosition += badnik.mSpeed;
						if (badnik.mAge % 40 == 1 && std::fabs(distance) < 160.0f)
							playSound(0x5a);
						break;
				}
			}

			int getPicture(const Badnik& badnik)
			{
				switch (badnik.mKind)
				{
					case MOTOBUG:		return (badnik.mState == 0) ? (MOTOBUG_1 + (badnik.mTicks / 6) % 4) : MOTOBUG_1;
					case CRABMEAT:		return (badnik.mState == 0) ? (((badnik.mTicks / 12) & 1) ? CRABMEAT_2 : CRABMEAT_1) : (badnik.mTicks > 50 && badnik.mTicks < 85) ? CRABMEAT_AIMS : CRABMEAT_1;
					case BUZZ_BOMBER:	return (badnik.mState == 0) ? BUZZ_1 : BUZZ_2;
					case SPLATS:		return (badnik.mSpeed.y < 0.0f) ? SPLATS_2 : SPLATS_1;
					case ROLLER:		return (badnik.mState == 0) ? ((badnik.mTicks < 40) ? ROLLER_2 : ROLLER_1) : (ROLLER_3 + (badnik.mTicks / 4) % 3);
					case BURROBOT:		return ((badnik.mTicks / 5) & 1) ? BURROBOT_2 : BURROBOT_1;
					default:			{ static const int WINGS[4] = { BATBRAIN_1, BATBRAIN_2, BATBRAIN_3, BATBRAIN_2 };  return WINGS[(badnik.mAge / 5) % 4]; }
				}
			}

			bool touches(const Vec2f& character, const Vec2f& middle, float reachX, float reachY)
			{
				return std::fabs(character.x - middle.x) < reachX + 9.0f && std::fabs(character.y - middle.y) < reachY + 15.0f;
			}
		}


		void prepare()
		{
			if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
				return;
			for (int k = 0; k < NUM_PICTURES; ++k)
			{
				gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_classic_badnik_%d", k));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				const Sprite& source = SPRITES[k];
				Bitmap& bitmap = sprite.accessBitmap();
				bitmap.create(source.mWidth, source.mHeight, 0);
				for (int i = 0; i < source.mWidth * source.mHeight; ++i)
				{
					if (source.mPixels[i] != '.')
						bitmap.setPixel(i % source.mWidth, i / source.mWidth, gear::rgb(COLORS[source.mPixels[i] - 'a']));
				}
				sprite.mOffset = Vec2i(-source.mOriginX, -source.mOriginY);
				++item.mChangeCounter;
			}
		}

		bool isFlying(int kind)  { return kind == BUZZ_BOMBER || kind == BATBRAIN; }

		int drawFalling(int kind, int x, int y, uint16 queue)
		{
			Badnik badnik;
			badnik.mKind = kind;
			drawAt(getPicture(badnik), x, y, false, queue);
			return SIZES[kind].mHeight;
		}

		void drop(int kind, float x, float y)
		{
			Badnik badnik;
			badnik.mKind = kind;
			badnik.mPosition = Vec2f(x, y);
			badnik.mToRight = (getCharacter().x > x);
			gBadniks.push_back(badnik);
		}

		void update()
		{
			const Vec2f character = getCharacter();
			const bool isAlive = (emu().readMemory8(0xffffb005) < 0x06);
			for (Badnik& badnik : gBadniks)
			{
				++badnik.mAge;
				++badnik.mTicks;
				move(badnik, character);
				if (std::fabs(badnik.mPosition.x - character.x) > 800.0f || std::fabs(badnik.mPosition.y - character.y) > 500.0f)
					badnik.mIsGone = true;
				if (badnik.mIsGone || !isAlive)
					continue;
				const Size& size = SIZES[badnik.mKind];
				const Vec2f middle = badnik.mPosition - Vec2f(0.0f, (float)size.mHeight * 0.5f);
				if (!touches(character, middle, (float)size.mWidth * 0.42f, (float)size.mHeight * 0.42f))
					continue;
				if (eggrobos::isCharacterAttacking())
				{
					if (badnik.mKind == ROLLER && badnik.mState == 1)
					{
						// Nobody gets into that one while it rolls
						robotnikraid::bounceCharacter();
						continue;
					}
					badnik.mIsGone = true;
					eggrobos::popBadnik(roundToInt(middle.x), roundToInt(middle.y));
				}
				else if (eggrobos::canCharacterBeHurt())
					robotnikraid::hurtCharacter(character.x < badnik.mPosition.x);
			}
			gBadniks.erase(std::remove_if(gBadniks.begin(), gBadniks.end(), [](const Badnik& badnik) { return badnik.mIsGone; }), gBadniks.end());

			for (Ball& ball : gBalls)
			{
				++ball.mTicks;
				ball.mSpeed.y += ball.mGravity;
				ball.mPosition += ball.mSpeed;
				if (isAlive && touches(character, ball.mPosition, 5.0f, 5.0f) && eggrobos::canCharacterBeHurt())
				{
					ball.mTicks = 1000;
					robotnikraid::hurtCharacter(character.x < ball.mPosition.x);
				}
			}
			gBalls.erase(std::remove_if(gBalls.begin(), gBalls.end(), [](const Ball& ball) { return ball.mTicks > 200; }), gBalls.end());
		}

		void draw()
		{
			const Vec2i camera = getCamera();
			for (const Badnik& badnik : gBadniks)
			{
				const int x = roundToInt(badnik.mPosition.x) - camera.x;
				const int y = roundToInt(badnik.mPosition.y) - camera.y;
				if (x < -60 || x > VideoOut::instance().getScreenWidth() + 60)
					continue;
				drawAt(getPicture(badnik), x, y, badnik.mToRight, 0x9e10);
				if (badnik.mKind == BUZZ_BOMBER && (badnik.mAge & 1))
					drawAt(BUZZ_WINGS, x, y - 18, badnik.mToRight, 0x9e11);
			}
			for (const Ball& ball : gBalls)
				drawAt(ball.mPicture, roundToInt(ball.mPosition.x) - camera.x, roundToInt(ball.mPosition.y) - camera.y + 8, false, 0x9e12);
		}

		void clear(bool withPuff)
		{
			for (const Badnik& badnik : gBadniks)
			{
				if (withPuff)
					robotnikraid::spawnExplosion(roundToInt(badnik.mPosition.x), roundToInt(badnik.mPosition.y) - 12);
			}
			gBadniks.clear();
			gBalls.clear();
		}
	}
}

#endif
