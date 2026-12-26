/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the bosses out of the levels that come for the vault: Hey Ho from Mushroom Hill, Heat Arms from Lava Reef, and the
*	machine with the big black balls from Launch Base. Drawn from the player's ROM
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearDefense.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/audio/AudioOut.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using heists::Boss;
			using romsprites::ArtLoad;

			const uint8 SFX_AXE = 0x51;
			const uint8 SFX_LANDS = 0x9b;
			const uint8 SFX_RUMBLE = 0x95;
			const uint8 SFX_GRAB = 0x4a;
			const uint8 SFX_SPILL = 0xb9;
			const uint8 SFX_AIMS = 0xab;
			const uint8 SFX_SHOT = 0x98;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_BREAKS = 0xb4;

			const float FLOOR = 161.0f;
			const float CAPSULE_X = 160.0f;

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);
			}

			float approach(float value, float goal, float step)
			{
				return value + clamp(goal - value, -step, step);
			}

			// What each of them needs, in this order. See boss_mhz1.lemon, boss_lrz1.lemon and boss_lbz2_1.lemon
			enum HeyHoFrame { AXE_OUT, AXE_UP, AXE_BACK, TURNED, WOUND_UP, SWINGS, FLAME, NUM_HEY_HO };
			const uint8 HEY_HO_FRAMES[NUM_HEY_HO] = { 4, 7, 9, 12, 13, 11, 22 };
			enum HeatFrame { REACHING, CLOSED = 4, HEAD, JOINT = 8, BULLET, NUM_HEAT };		// The hand closes in between, and the head spins
			const uint8 HEAT_FRAMES[NUM_HEAT] = { 1, 2, 3, 4, 5, 6, 7, 11, 8, 9 };
			enum BowlerFrame { LAUNCHER, BALL, NUM_BOWLER };
			const uint8 BOWLER_FRAMES[NUM_BOWLER] = { 0, 5 };
			const uint8 RUNNING_FRAMES[7] = { 0, 1, 2, 3, 4, 5, 6 };

			struct BossArt
			{
				ArtLoad mLoad;
				uint32 mPalette;
				uint32 mMapping;
				uint16 mAttributes;
				const uint8* mFrames;
				int mCount;
			};
			const BossArt HEY_HO_ART = { { ArtLoad::Type::KOSINSKI_MODULED, 0x1680ca, 0x75a0 }, 0x075f28, 0x186168, 0xa3ad, HEY_HO_FRAMES, NUM_HEY_HO };
			const BossArt HEAT_ART   = { { ArtLoad::Type::KOSINSKI_MODULED, 0x16fcda, 0x7f60 }, 0x078e0a, 0x186ec8, 0xa3fb, HEAT_FRAMES, NUM_HEAT };
			const BossArt BOWLER_ART = { { ArtLoad::Type::KOSINSKI_MODULED, 0x376542, 0x84a0 }, 0x0741fe, 0x360896, 0xa425, BOWLER_FRAMES, NUM_BOWLER };
			const BossArt RUNNER_ART = { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x77, 0 }, 0x069e80, 0x06837e, 0x84a9, RUNNING_FRAMES, 7 };

			void drawArt(const BossArt& art, std::vector<SpriteFrame>& frames)
			{
				frames.resize((size_t)art.mCount);
				romsprites::RomSprite sprite;
				sprite.mLoads[0] = art.mLoad;
				sprite.mPaletteLine1 = art.mPalette;
				sprite.mParts[0].mMapping = art.mMapping;
				sprite.mParts[0].mAttributes = art.mAttributes;
				sprite.mParts[0].mPriority = 0x100;
				romsprites::drawFrames(sprite, art.mFrames, art.mCount, [&frames](int k, Bitmap& bitmap, const Vec2i& origin)
				{
					frames[(size_t)k].mBitmap = std::move(bitmap);
					frames[(size_t)k].mOrigin = origin;
				});
			}

			// Hey Ho: to the player, then he winds up, and swings
			const int SWINGS_BEFORE_RINGS = 2;
			const int WINDS_UP = 36;
			const int SWING_TICKS = 18;
			const int SWING_RESTS = 84;

			// Heat Arms: one at each end first, and once those are gone, the big hand reaches out of the floor. Like in Lava Reef
			enum HeatMove { ARMS, RUMBLES, REACHES, CLOSES, FIST, SINKS };
			const int ARM_HITS = 2;
			const int NUM_JOINTS = 9;			// The last one is the head
			const float ARM_HEIGHT = 72.0f;
			const int ARM_RISES = 40;
			const int ARM_PAUSE = 120;
			const int ARM_AIMS = 26;
			const int ARM_LEAVES = 1500;		// If nobody can hit them, it goes on anyway
			const int RUMBLE_TICKS = 30;
			const int REACH_TICKS = 96;
			const int REACH_WARNS = 24;
			const int CLOSE_TICKS = 10;
			const int FIST_TICKS = 95;
			const float HAND_Y = 146.0f;
			const float HAND_DEPTH = 116.0f;	// That far below it's out of sight
			const float NOWHERE = 1000.0f;

			// The balls
			const int BALLS_BEFORE_RINGS = 3;
			const int BALL_WAITS = 48;
			const int BALL_RESTS = 105;
			const float BOWLER_Y = 60.0f;
		}


		bool VaultDefense::isMachine() const
		{
			return (mPlan.mBoss >= Boss::HEY_HO);
		}

		bool VaultDefense::prepareMachine()
		{
			if (mRunner.empty() && mPlan.mBoss != Boss::EGG_ROBO)
			{
				drawArt(RUNNER_ART, mRunner);
				return true;
			}
			std::vector<SpriteFrame>& frames = mExtras[(int)Role::SPECIAL][0];
			if (!isMachine() || !frames.empty())
				return false;
			drawArt((mPlan.mBoss == Boss::HEY_HO) ? HEY_HO_ART : (mPlan.mBoss == Boss::HEAT_ARMS) ? HEAT_ART : BOWLER_ART, frames);
			return true;
		}

		VaultDefense::Body VaultDefense::getMachineBody() const
		{
			return (mPlan.mBoss == Boss::HEY_HO) ? Body { 1.0f, 17, 19, 5000 } : (mPlan.mBoss == Boss::HEAT_ARMS) ? Body { 0.0f, 38, 18, 5000 } : Body { 0.85f, 25, 15, 5000 };
		}


		// ----- What they do -----

		bool VaultDefense::stepMachine(Thief& thief)
		{
			// True if there's nothing else to do in this tick
			if (mPlan.mBoss == Boss::HEAT_ARMS)
			{
				stepHeatArms(thief);
				return true;
			}
			if (thief.mState != State::COMING)
				return false;
			const float speed = getSpeed();
			++thief.mMoveTicks;
			const auto next = [&thief]()
			{
				++thief.mMove;
				thief.mMoveTicks = 0;
			};

			if (mPlan.mBoss == Boss::HEY_HO)
			{
				if (thief.mMove >= SWINGS_BEFORE_RINGS * 3)
					return false;
				const int part = thief.mMove % 3;
				if (part == 0)
				{
					const float side = (thief.mX < mPlayer.mX) ? -1.0f : 1.0f;
					const float goalX = clamp(mPlayer.mX + side * 54.0f, 34.0f, 286.0f);
					thief.mToRight = (thief.mX < mPlayer.mX);
					thief.mX = approach(thief.mX, goalX, std::min(1.5f * speed, 2.6f));
					thief.mY = approach(thief.mY, FLOOR - 27.0f + std::sin((float)thief.mTicks * 0.1f) * 2.0f, 1.7f);
					if (thief.mMoveTicks >= 34 && std::fabs(goalX - thief.mX) < 8.0f && thief.mY > FLOOR - 36.0f)
					{
						next();
						playSound(SFX_AIMS);
					}
				}
				else if (part == 1)
				{
					if (thief.mMoveTicks >= WINDS_UP)
					{
						next();
						playSound(SFX_AXE);
					}
				}
				else
				{
					if (thief.mMoveTicks <= SWING_TICKS)
						thief.mX = clamp(thief.mX + (thief.mToRight ? 2.7f : -2.7f), 20.0f, 300.0f);
					else if (thief.mMoveTicks == SWING_TICKS + 1)
						playSound(SFX_LANDS);
					else if (thief.mMoveTicks >= SWING_RESTS)
						next();
				}
				return true;
			}

			// The balls: from one side to the other, high up
			if (thief.mMove >= BALLS_BEFORE_RINGS * 2)
				return false;
			thief.mY = approach(thief.mY, BOWLER_Y + std::sin((float)thief.mTicks * 0.07f) * 3.0f, 1.2f);
			if (thief.mMove % 2 == 0)
			{
				const float goalX = thief.mToRight ? 252.0f : 68.0f;
				thief.mX = approach(thief.mX, goalX, std::min(1.5f * speed, 3.0f));
				if (std::fabs(goalX - thief.mX) < 1.0f)
				{
					next();
					playSound(SFX_AIMS);
				}
			}
			else if (thief.mMoveTicks == BALL_WAITS)
			{
				Shot ball;
				ball.mBadnik = -1;
				ball.mRole = (uint8)Role::SPECIAL;
				ball.mFirst = BALL;
				ball.mRolls = true;
				ball.mAtVault = true;
				ball.mPosition = Vec2f(thief.mX, thief.mY + 38.0f);
				ball.mSpeed = Vec2f((thief.mX < CAPSULE_X) ? 1.0f : -1.0f, 0.5f);
				mShots.push_back(ball);
				playSound(SFX_AXE);
			}
			else if (thief.mMoveTicks >= BALL_RESTS)
			{
				thief.mToRight = !thief.mToRight;
				next();
			}
			return true;
		}

		void VaultDefense::stepHeatArms(Thief& thief)
		{
			// "mAim.y" is where the hand's origin is
			const auto next = [&thief](int move)
			{
				thief.mMove = move;
				thief.mMoveTicks = 0;
			};
			const float speed = getSpeed();
			const int ticks = ++thief.mMoveTicks;
			switch (thief.mMove)
			{
				case ARMS:
				{
					if (ticks == 1)
					{
						for (int k = 0; k < 2; ++k)
						{
							mArms[k] = HeatArm();
							mArms[k].mHits = ARM_HITS;
							mArms[k].mPause = ARM_RISES + 20 + k * ARM_PAUSE / 2;
						}
						thief.mHits += 2;
						mBossHits = thief.mHits;
						playSound(SFX_RUMBLE);
					}
					thief.mX = CAPSULE_X;
					thief.mY = NOWHERE;
					stepArms(thief);
					const bool leaves = (ticks > ARM_LEAVES);
					if ((mArms[0].mHits <= 0 && mArms[1].mHits <= 0) || (leaves && mArms[0].mRise <= 0.0f && mArms[1].mRise <= 0.0f))
					{
						mArms[0].mHits = mArms[1].mHits = 0;
						next(RUMBLES);
						thief.mMoveTicks = -30;
						mBank->say("That was the EASY part! Now it's ANGRY!");
					}
					return;
				}

				case RUMBLES:
				{
					// First for the player, then for the rings, and so on
					thief.mY = NOWHERE;
					thief.mAim.y = FLOOR + HAND_DEPTH;
					if (ticks == 1)
					{
						thief.mStars ^= 1;
						thief.mX = ((thief.mStars & 1) != 0) ? clamp(mPlayer.mX, 48.0f, 272.0f) : CAPSULE_X;
						playSound(SFX_RUMBLE);
					}
					if (ticks > 0 && ticks % 6 == 0)
						mBank->shake(3);
					if (ticks >= RUMBLE_TICKS)
						next(REACHES);
					return;
				}

				case REACHES:
				{
					thief.mAim.y = approach(thief.mAim.y, HAND_Y, 9.0f);
					if ((thief.mStars & 1) != 0 && ticks > 12 && ticks < REACH_TICKS - REACH_WARNS)
						thief.mX = approach(thief.mX, clamp(mPlayer.mX, 48.0f, 272.0f), std::min(0.9f * speed, 1.6f));
					if (ticks == REACH_TICKS - REACH_WARNS)
						playSound(SFX_AIMS);
					if (ticks >= REACH_TICKS)
					{
						next(CLOSES);
						playSound(SFX_GRAB);
					}
					return;
				}

				case CLOSES:
				{
					if (ticks < CLOSE_TICKS)
						return;
					next(FIST);
					playSound(SFX_LANDS);
					mBank->shake(8);
					if (std::fabs(thief.mX - CAPSULE_X) < 30.0f)
					{
						const int loot = getLoot(thief);
						mRings -= loot;
						thief.mLoot = loot;
						mBank->upset(10);
						if (loot > 0)
							playSound(SFX_SPILL);
					}
					break;
				}

				case FIST:
				{
					if (ticks >= FIST_TICKS)
						next(SINKS);
					break;
				}

				default:
				{
					thief.mY = NOWHERE;
					thief.mAim.y += thief.mLaunched ? 6.0f : 1.5f + (float)ticks * 0.1f;
					if (thief.mAim.y < FLOOR + 40.0f)
						return;
					if (thief.mLoot > 0)
					{
						addNote(thief.mX, FLOOR - 20.0f, "-" + std::to_string(thief.mLoot), rgb(0xff6050));
						mBank->say("My rings! Into the FLOOR! Get a shovel!");
						mBank->upset(15);
						thief.mLoot = 0;
						--thief.mVisits;
					}
					thief.mLaunched = false;
					if (thief.mVisits < 0 || mRings <= 0)
						thief.mState = State::GONE;
					else
						next(RUMBLES);
					return;
				}
			}
			// Closed: that's when it can be hit
			thief.mY = thief.mAim.y - 4.0f;
		}

		void VaultDefense::stepArms(Thief& thief)
		{
			const bool attacks = (mPlayer.mMode == Mode::BALL || mPlayer.mMode == Mode::CHARGE || mPlayer.mMode == Mode::GLIDING || isStarry());
			for (int k = 0; k < 2; ++k)
			{
				HeatArm& arm = mArms[k];
				if (arm.mHits <= 0)
					continue;
				arm.mRise = saturate(arm.mRise + ((thief.mMoveTicks > ARM_LEAVES) ? -1.0f : 1.0f) / (float)ARM_RISES);
				arm.mFlash = std::max(arm.mFlash - 1, 0);
				const Vec2f head = getJoint(k, NUM_JOINTS);

				// Three in a row, at whoever stands there
				--arm.mPause;
				if (arm.mPause == ARM_AIMS)
					playSound(SFX_AIMS);
				if (arm.mPause <= 0)
				{
					if (arm.mPause % 9 == 0 && arm.mFlash == 0)
					{
						Shot shot;
						shot.mBadnik = -1;
						shot.mRole = (uint8)Role::SPECIAL;
						shot.mFirst = BULLET;
						shot.mPosition = head;
						const Vec2f way = Vec2f(mPlayer.mX, mPlayer.mY) - head;
						const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
						shot.mSpeed = way * (std::min(1.6f + 0.5f * getSpeed(), 3.0f) / distance);
						mShots.push_back(shot);
						playSound(SFX_SHOT);
					}
					if (arm.mPause <= -18)
						arm.mPause = roundToInt((float)ARM_PAUSE / std::min(getSpeed(), 1.8f));
				}

				if (arm.mFlash > 0 || arm.mRise < 0.5f)
					continue;
				bool isHit = false;
				for (Shot& shot : mShots)
				{
					if (shot.mKnockedAway && std::fabs(shot.mPosition.x - head.x) < 20.0f && std::fabs(shot.mPosition.y - head.y) < 20.0f)
					{
						shot.mTicks = 10000;
						addNote(head.x, head.y - 24.0f, "RETURNED!", rgb(0xffe060));
						isHit = true;
						break;
					}
				}
				if (!isHit && attacks && mPlayer.mMode != Mode::HURT && std::fabs(mPlayer.mX - head.x) < 25.0f && std::fabs(mPlayer.mY - head.y) < 26.0f)
				{
					mPlayer.mSpeedX = -mPlayer.mSpeedX;
					if (!mPlayer.mOnGround)
						mPlayer.mSpeedY = -mPlayer.mSpeedY;
					mPlayer.mUsedMove = false;
					mPlayer.mDrop = 0;
					isHit = true;
				}
				if (isHit)
					hitArm(thief, k);
			}
		}

		void VaultDefense::hitArm(Thief& thief, int index)
		{
			HeatArm& arm = mArms[index];
			--thief.mHits;
			arm.mFlash = 34;
			playSound(SFX_HIT);
			if (--arm.mHits > 0)
				return;
			// All of it blows up, from the head down
			playSound(SFX_BREAKS);
			for (int k = NUM_JOINTS; k > 0; --k)
			{
				const Vec2f place = getJoint(index, k);
				Blast blast;
				blast.mX = place.x;
				blast.mY = place.y;
				blast.mTicks = -(NUM_JOINTS - k) * 3;
				mBlasts.push_back(blast);
			}
			const Vec2f head = getJoint(index, NUM_JOINTS);
			mScore += 1000;
			addNote(head.x, head.y - 10.0f, "1000", rgb(0xfcfcfc));
			mBank->shake(8);
		}

		bool VaultDefense::takesHit(Thief& thief)
		{
			// Not while there's nothing of it above the floor. What hits it before the hand comes goes to one of the arms
			if (mPlan.mBoss != Boss::HEAT_ARMS)
				return true;
			if (thief.mMove == ARMS)
			{
				for (int k = 0; k < 2; ++k)
				{
					if (mArms[k].mHits > 0 && mArms[k].mFlash == 0 && mArms[k].mRise >= 0.5f)
					{
						hitArm(thief, k);
						break;
					}
				}
				return false;
			}
			return (thief.mMove == FIST);
		}

		void VaultDefense::hitMachine(Thief& thief)
		{
			if (mPlan.mBoss == Boss::HEAT_ARMS)
			{
				// Down it goes, and up again somewhere else
				thief.mMove = SINKS;
				thief.mMoveTicks = 0;
				thief.mLaunched = true;
			}
			else if (thief.mState == State::COMING && thief.mMove % 3 != 0 && mPlan.mBoss == Boss::HEY_HO)
			{
				// He has to begin again
				thief.mMove += 3 - thief.mMove % 3;
				thief.mMoveTicks = -20;
			}
		}

		void VaultDefense::stepRoll(Shot& ball)
		{
			const float ground = FLOOR - 16.0f;
			if (ball.mKnockedAway || ball.mPosition.y < ground)
				return;
			ball.mPosition.y = ground;
			if (ball.mSpeed.y > 1.2f)
			{
				mBank->shake(3);
				playSound(SFX_LANDS);
				ball.mSpeed.y *= -0.38f;
			}
			else
			{
				ball.mSpeed.y = 0.0f;
			}
			ball.mSpeed.x = (ball.mSpeed.x > 0.0f) ? std::min(1.6f * getSpeed(), 2.9f) : -std::min(1.6f * getSpeed(), 2.9f);
		}

		Vec2f VaultDefense::getReturn(const Shot& ball) const
		{
			// Straight back up to where it fell from
			for (const Thief& thief : mThieves)
			{
				if (thief.mRole != Role::SPECIAL || thief.mState >= State::BEATEN)
					continue;
				const float ticks = 26.0f;
				return Vec2f((thief.mX - ball.mPosition.x) / ticks, (thief.mY - ball.mPosition.y) / ticks - 0.06f * ticks);
			}
			return Vec2f((ball.mSpeed.x > 0.0f) ? -4.6f : 4.6f, -2.0f);
		}

		Vec2f VaultDefense::getJoint(int arm, int joint) const
		{
			// Each one hangs on the one below, so it all winds back and forth
			const float inwards = (arm == 0) ? 1.0f : -1.0f;
			const float time = (float)mTick * 0.07f + (float)arm * 1.7f;
			const float along = (float)joint / (float)NUM_JOINTS;
			const float rise = mArms[arm].mRise * (2.0f - mArms[arm].mRise);
			const float x = ((arm == 0) ? 32.0f : 288.0f) + (std::sin(time - along * 4.2f) * 11.0f + inwards * 8.0f * along) * along;
			return Vec2f(x, FLOOR + 6.0f - ARM_HEIGHT * along * 1.08f + (1.0f - rise) * (ARM_HEIGHT + 24.0f) + std::sin(time * 1.6f) * 3.0f * along);
		}

		int VaultDefense::getMachineHazards(const Thief& thief, Hazard (&outHazards)[8]) const
		{
			if (mPlan.mBoss == Boss::HEY_HO)
			{
				if (thief.mState != State::COMING || thief.mMove >= SWINGS_BEFORE_RINGS * 3 || thief.mMove % 3 != 2 || thief.mMoveTicks > SWING_TICKS)
					return 0;
				outHazards[0] = Hazard { Vec2f(thief.mX + (thief.mToRight ? 42.0f : -42.0f), thief.mY - 2.0f), 24.0f, 18.0f, false };
				return 1;
			}
			if (mPlan.mBoss == Boss::HEAT_ARMS && thief.mMove == ARMS)
			{
				int count = 0;
				for (int k = 0; k < 2; ++k)
				{
					if (mArms[k].mHits > 0 && mArms[k].mFlash == 0)
						outHazards[count++] = Hazard { getJoint(k, NUM_JOINTS), 11.0f, 11.0f, true };
				}
				return count;
			}
			if (mPlan.mBoss == Boss::HEAT_ARMS && thief.mMove == CLOSES)
			{
				outHazards[0] = Hazard { Vec2f(thief.mX, thief.mAim.y - 32.0f), 31.0f, 40.0f, false };
				return 1;
			}
			return 0;
		}


		// ----- What they look like -----

		void VaultDefense::drawMachine(Canvas& canvas, const Thief& thief, int flash) const
		{
			const std::vector<SpriteFrame>& frames = mExtras[(int)Role::SPECIAL][0];
			const int x = roundToInt(thief.mX) + ((thief.mState == State::GRABBING && mPlan.mBoss != Boss::HEAT_ARMS) ? (((thief.mTicks / 3) & 1) ? 1 : -1) : 0);
			const int y = roundToInt(thief.mY);
			const bool flip = thief.mToRight;
			const auto draw = [&](int index, int atX, int atY, bool flipped, int light)
			{
				if (index < (int)frames.size() && !frames[(size_t)index].mBitmap.empty())
					drawSprite(canvas, frames[(size_t)index], atX, atY, flipped, light);
			};
			if (mPlan.mBoss == Boss::HEAT_ARMS)
			{
				canvas.setClip(Recti(0, 27, Canvas::WIDTH, (int)FLOOR - 26));
				int dirtX = -1000;
				if (thief.mMove == ARMS)
				{
					for (int arm = 0; arm < 2; ++arm)
					{
						const HeatArm& heatArm = mArms[arm];
						if (heatArm.mHits <= 0)
							continue;
						const int light = ((heatArm.mFlash / 2) & 1) ? 200 : (heatArm.mPause < ARM_AIMS && (mTick / 4) % 2 == 0) ? 110 : 0;
						for (int k = 1; k <= NUM_JOINTS; ++k)
						{
							const Vec2f place = getJoint(arm, k);
							draw((k == NUM_JOINTS) ? (HEAD + (mTick / 3) % 3) : JOINT, roundToInt(place.x), roundToInt(place.y), arm == 1, light);
						}
					}
				}
				else if (thief.mMove != RUMBLES)
				{
					const int handY = roundToInt(thief.mAim.y);
					const bool warns = (thief.mMove == REACHES && thief.mMoveTicks > REACH_TICKS - REACH_WARNS);
					const int pose = (thief.mMove == REACHES) ? REACHING : (thief.mMove == CLOSES) ? std::min(REACHING + 1 + thief.mMoveTicks / 3, (int)CLOSED) : CLOSED;
					if (thief.mLoot > 0)
					{
						// In its fist, so they look out behind the fingers
						static const Vec2i RINGS[5] = { Vec2i(0, -31), Vec2i(-20, -29), Vec2i(20, -29), Vec2i(-10, -34), Vec2i(10, -35) };
						for (int k = 0; k < std::min(thief.mLoot, 5); ++k)
							mBank->drawRing(canvas, x + RINGS[k].x - 8, handY + RINGS[k].y, 0, Recti(0, 27, Canvas::WIDTH, (int)FLOOR - 26));
						canvas.setClip(Recti(0, 27, Canvas::WIDTH, (int)FLOOR - 26));
					}
					draw(pose, x + (warns ? ((mTick & 1) * 2 - 1) : 0), handY, false, (warns && (mTick / 3) % 2 == 0) ? 110 : flash);
				}
				if ((thief.mMove == RUMBLES && thief.mMoveTicks > 0) || (thief.mMove == REACHES && thief.mMoveTicks < 16) || thief.mMove == SINKS)
					dirtX = x;
				canvas.setClip(Recti(0, 27, Canvas::WIDTH, 151));
				const auto dirt = [&](int middle, int width)
				{
					// Where it breaks through
					for (int k = 0; k < 10; ++k)
					{
						const int age = (mTick * 2 + k * 11) % 36;
						const int dirtAt = middle - width / 2 + k * width / 10 + (k * 7) % 5;
						canvas.fill(Recti(dirtAt, (int)FLOOR - (age * (36 - age)) / (18 + k % 4 * 6), 2 + k % 2, 2), (k % 3 == 0) ? rgb(0xd8a860) : rgb(0x6c4830));
					}
				};
				if (dirtX > 0)
					dirt(dirtX, 80);
				for (int arm = 0; arm < 2 && thief.mMove == ARMS; ++arm)
				{
					if (mArms[arm].mRise > 0.0f && mArms[arm].mRise < 1.0f)
						dirt((arm == 0) ? 32 : 288, 34);
				}
				return;
			}

			const bool grabs = (thief.mState == State::GRABBING && mRings > 0);
			if (mPlan.mBoss == Boss::HEY_HO)
			{
				if (thief.mLoot > 0 || grabs)
					drawLoot(canvas, thief, Vec2i(x, y), Vec2i(x + (flip ? -6 : 6), y + 18));
				const bool fights = (thief.mState == State::COMING && thief.mMove < SWINGS_BEFORE_RINGS * 3);
				const int part = fights ? (thief.mMove % 3) : 0;
				const int ticks = thief.mMoveTicks;
				const int pose = (part == 1) ? ((ticks < 6) ? AXE_UP : (ticks < 12) ? AXE_BACK : (ticks < 18) ? TURNED : WOUND_UP) :
								 (part == 2) ? ((ticks < 3) ? SWINGS : (ticks < 6) ? AXE_BACK : (ticks < 9) ? AXE_UP : AXE_OUT) :
								 (thief.mState == State::GRABBING) ? ((thief.mTicks / 8) % 2 ? AXE_UP : AXE_OUT) : AXE_OUT;
				if (((mTick / 2) & 1) == 0)
				{
					draw(FLAME, x + (flip ? -5 : 5), y + 25, flip, 0);
					draw(FLAME, x + (flip ? -16 : 16), y + 23, flip, 0);
				}
				draw(pose, x, y, flip, (part == 1 && (mTick / 3) % 2 == 0) ? 130 : flash);
				if (part == 2 && ticks <= SWING_TICKS)
				{
					// The way of the axe
					const float way = flip ? 1.0f : -1.0f;
					for (int k = 0; k < 26; ++k)
					{
						const float angle = -1.35f + (float)k * 0.1f;
						const Vec2f place((float)x + way * std::cos(angle) * 58.0f, (float)y + std::sin(angle) * 30.0f);
						canvas.drawDisc(place.x, place.y, 1.0f + (float)k * 0.09f, rgb(0xfcf8d8), std::max((k * 8) - ticks * 6, 0));
					}
				}
				return;
			}

			if (thief.mLoot > 0 || grabs)
				drawLoot(canvas, thief, Vec2i(x, y), Vec2i(x, y + 20));
			const bool holds = (thief.mState == State::COMING && thief.mMove < BALLS_BEFORE_RINGS * 2 && thief.mMove % 2 == 1 && thief.mMoveTicks < BALL_WAITS);
			if (holds)
				draw(BALL, x, y + 22 + std::min(thief.mMoveTicks / 3, 16), false, (thief.mMoveTicks > BALL_WAITS - 20 && (mTick / 3) % 2 == 0) ? 90 : 0);
			draw(LAUNCHER, x, y - 12, flip, flash);
		}

		void VaultDefense::drawPanic(Canvas& canvas) const
		{
			// He's not going to stay for that
			if (mPanicTicks <= 0 || mRunner.empty())
				return;
			const int x = mPanicFromLeft ? (mPanicTicks * 2 - 40) : (Canvas::WIDTH + 40 - mPanicTicks * 2);
			const SpriteFrame& frame = mRunner[(size_t)((mPanicTicks / 3) % 7)];
			if (!frame.mBitmap.empty())
				drawSprite(canvas, frame, x, (int)FLOOR - 31, !mPanicFromLeft);
		}
	}
}

#endif
