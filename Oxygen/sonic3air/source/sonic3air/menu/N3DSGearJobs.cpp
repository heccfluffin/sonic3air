/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what else there is to do in the Vault Defense. Bombs to kick or throw back, a claw that takes the rings from above, robbers
*	who dig their way in, a power cut, and the chase after Robotnik's own Egg Mobile
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearDefense.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/audio/AudioOut.h"

#include <3ds.h>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using heists::Job;
			using romsprites::ArtLoad;

			const uint8 SFX_RING = 0x33;
			const uint8 SFX_POP = 0x3d;
			const uint8 SFX_ROLL = 0x3c;
			const uint8 SFX_BOUNCE = 0x44;
			const uint8 SFX_ZAP = 0x45;
			const uint8 SFX_GRAB = 0x4a;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_CLICK = 0x5b;
			const uint8 SFX_JUMP = 0x62;
			const uint8 SFX_CRACK = 0x6c;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_RUMBLE = 0x95;
			const uint8 SFX_LANDS = 0x9b;
			const uint8 SFX_BUMPER = 0xaa;
			const uint8 SFX_AIMS = 0xab;
			const uint8 SFX_EXPLODES = 0xb4;
			const uint8 SFX_RELEASE = 0xb6;
			const uint8 SFX_SPILL = 0xb9;

			const uint32 KEYS_JUMP = KEY_A | KEY_B | KEY_X | KEY_Y;
			const uint32 WHITE = rgb(0xffffff);
			const uint32 YELLOW = rgb(0xffe060);
			const uint32 RED = rgb(0xff6050);

			const float FLOOR = 161.0f;
			const float CAPSULE_X = 160.0f;
			const float CAPSULE_TOP = 60.0f;
			const float CEILING = 27.0f;

			// Bombs
			const float BOMB_SIZE = 8.0f;
			const int BOMB_FUSE = 340;
			const int BOMB_EVERY = 230;
			const float BLAST_REACH = 46.0f;
			const int BOMB_SPILLS = 6;

			// The claw
			const float CLAW_AT_VAULT = 54.0f;
			const float CLAW_UP = 34.0f;
			const float CLAW_DOWN = 143.0f;
			const int CLAW_LOOT = 6;
			const int CLAW_VISITS = 3;
			const int CLAW_GRABS_EVERY = 34;

			const int MOUND_TICKS = 150;

			// The power
			const int OUTAGE_EVERY = 480;
			const float SWITCH_SIZE = 11.0f;

			// The chase
			const int STEAL_COMES = 60;
			const int STEAL_LEAVES = 112;
			const int STEAL_TICKS = 165;
			const int WIPE_TICKS = 16;
			const int CHASE_TICKS = 1350;
			const int CHASE_ENDS = 110;
			const int CAR_LOOT = 12;
			const int CAR_HITS = 4;
			const float RUNNER_LEFT = 24.0f;
			const float RUNNER_RIGHT = 216.0f;
			const float BAR_BOTTOM = FLOOR - 32.0f;
			const float BAR_TOP = BAR_BOTTOM - 26.0f;

			enum ClawFrame { CLAW_OPEN, CLAW_OPEN_BACK, CLAW_SHUT, CLAW_SHUT_BACK, CHAIN, NUM_CLAW_FRAMES };
			const uint8 CLAW_FRAMES[NUM_CLAW_FRAMES] = { 0, 1, 2, 3, 4 };
			const uint8 CAR_FRAMES[1] = { 10 };

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);
			}

			float approach(float value, float goal, float step)
			{
				return value + clamp(goal - value, -step, step);
			}

			void loadFrames(const ArtLoad& load, uint32 mapping, uint16 attributes, const uint8* numbers, int count, std::vector<SpriteFrame>& frames)
			{
				frames.resize((size_t)count);
				romsprites::RomSprite sprite;
				sprite.mLoads[0] = load;
				sprite.mPaletteLine1 = 0x069e80;
				sprite.mParts[0].mMapping = mapping;
				sprite.mParts[0].mAttributes = attributes;
				sprite.mParts[0].mPriority = 0x100;
				romsprites::drawFrames(sprite, numbers, count, [&frames](int k, Bitmap& bitmap, const Vec2i& origin)
				{
					frames[(size_t)k].mBitmap = std::move(bitmap);
					frames[(size_t)k].mOrigin = origin;
				});
			}

			void drawFrame(Canvas& canvas, const std::vector<SpriteFrame>& frames, int index, int x, int y, bool flip = false, int flash = 0)
			{
				if (index < (int)frames.size() && !frames[(size_t)index].mBitmap.empty())
					drawSprite(canvas, frames[(size_t)index], x, y, flip, flash);
			}

			void drawBomb(Canvas& canvas, float x, float y, float turn, int fuse, int tick)
			{
				// It gets nervous
				const bool red = (fuse < 60) ? ((tick / 3) % 2 == 0) : (fuse < 140) ? ((tick / 8) % 2 == 0) : false;
				const float size = BOMB_SIZE + ((fuse < 60 && (tick / 3) % 2 == 0) ? 1.0f : 0.0f);
				canvas.drawDisc(x, y, size + 1.0f, rgb(0x000008));
				canvas.drawDisc(x, y, size, red ? rgb(0xd82410) : rgb(0x303048));
				canvas.drawDisc(x - 1.5f, y - 1.5f, size * 0.62f, red ? rgb(0xfc6c48) : rgb(0x484868));
				canvas.drawDisc(x - 3.0f, y - 3.0f, 1.8f, rgb(0xd8d8fc));
				const Vec2f way(std::sin(turn), -std::cos(turn));
				const Vec2f top(x + way.x * size, y + way.y * size);
				canvas.drawDisc(top.x, top.y, 2.6f, rgb(0x181820));
				canvas.drawDisc(top.x, top.y, 1.6f, rgb(0x9090b4));
				const float length = 2.0f + 5.0f * saturate((float)fuse / (float)BOMB_FUSE);
				const Vec2f end = top + way * length;
				canvas.drawLine(top, end, 0.9f, rgb(0xd8b46c));
				canvas.drawDisc(end.x, end.y, 2.4f + (float)((tick / 2) % 2), rgb(0xfc7800), 220);
				canvas.drawDisc(end.x, end.y, 1.4f, rgb(0xfcfcb4));
				canvas.blend(roundToInt(end.x) + (tick * 5) % 7 - 3, roundToInt(end.y) + (tick * 3) % 7 - 4, rgb(0xfcd848), 255);
			}

			void drawCrate(Canvas& canvas, int x, int y)
			{
				// 24x24, the lower middle is at x and y
				const Recti rect(x - 12, y - 24, 24, 24);
				canvas.fill(rect, rgb(0x301400));
				canvas.fill(Recti(rect.x + 1, rect.y + 1, 22, 22), rgb(0xb46c24));
				canvas.fill(Recti(rect.x + 1, rect.y + 1, 22, 1), rgb(0xfcc86c));
				canvas.fill(Recti(rect.x + 1, rect.y + 1, 1, 22), rgb(0xfcb450));
				canvas.fill(Recti(rect.x + 4, rect.y + 4, 16, 16), rgb(0x482400));
				canvas.fill(Recti(rect.x + 5, rect.y + 5, 15, 15), rgb(0x904818));
				for (int k = 0; k < 15; ++k)
				{
					for (int side = 0; side < 2; ++side)
					{
						const int column = rect.x + 5 + (side ? (14 - k) : k);
						canvas.blend(column, rect.y + 5 + k, rgb(0xd89048), 255);
						canvas.blend(column, rect.y + 4 + k, rgb(0xfcb450), (k > 0) ? 255 : 0);
						canvas.blend(column, rect.y + 6 + k, rgb(0x301400), (k < 14) ? 255 : 0);
					}
				}
				for (int k = 0; k < 4; ++k)
					canvas.fill(Recti(rect.x + ((k & 1) ? 20 : 2), rect.y + ((k & 2) ? 20 : 2), 2, 2), rgb(0xd8d8fc));
			}

			void drawSpikes(Canvas& canvas, int x, int y)
			{
				for (int k = 0; k < 3; ++k)
				{
					const int middle = x - 10 + k * 10;
					for (int row = 0; row < 20; ++row)
					{
						const int half = row / 5 + 1;
						for (int column = -half; column <= half; ++column)
							canvas.blend(middle + column, y - 20 + row, (column == -half || column == half) ? rgb(0x181828) : (column < 0) ? rgb(0xfcfcfc) : (column == 0) ? rgb(0xb4b4d8) : rgb(0x6c6c90), 255);
					}
				}
				canvas.fill(Recti(x - 16, y - 3, 32, 3), rgb(0x181828));
				canvas.fill(Recti(x - 15, y - 2, 30, 1), rgb(0x9090b4));
			}

			void drawBar(Canvas& canvas, int x)
			{
				// Hangs on two chains, with stripes
				for (const int side : { -9, 9 })
				{
					for (int y = (int)CEILING; y < (int)BAR_TOP; ++y)
					{
						const int link = y % 6;
						canvas.fill(Recti(x + side - ((link < 4) ? 1 : 0), y, (link < 4) ? 3 : 1, 1), (link == 0 || link == 3) ? rgb(0x6c6c90) : rgb(0xb4b4d8));
						if (link == 1 || link == 2)
							canvas.blend(x + side, y, rgb(0x181828), 255);
					}
				}
				const Recti rect(x - 14, (int)BAR_TOP, 28, (int)(BAR_BOTTOM - BAR_TOP));
				canvas.fill(rect, rgb(0x101018));
				for (int y = 1; y < rect.height - 1; ++y)
				{
					for (int column = 1; column < rect.width - 1; ++column)
					{
						const bool frame = (y < 4 || y >= rect.height - 4);
						const bool stripe = ((column + y) % 14 < 7);
						canvas.blend(rect.x + column, rect.y + y, frame ? ((y == 1 || y == rect.height - 4) ? rgb(0xd8d8fc) : rgb(0x6c6c90)) : stripe ? rgb(0xfcc000) : rgb(0x242430), 255);
					}
				}
			}

			void drawBolt(Canvas& canvas, float x, float y, uint32 color)
			{
				canvas.drawLine(Vec2f(x + 2.0f, y - 6.0f), Vec2f(x - 2.5f, y + 0.5f), 1.3f, color);
				canvas.drawLine(Vec2f(x - 2.5f, y + 0.5f), Vec2f(x + 2.5f, y - 0.5f), 1.0f, color);
				canvas.drawLine(Vec2f(x + 2.5f, y - 0.5f), Vec2f(x - 2.0f, y + 6.0f), 1.3f, color);
			}
		}


		bool VaultDefense::prepareJobs()
		{
			if (mClawFrames.empty() && std::find(mPlan.mJobs.begin(), mPlan.mJobs.end(), Job::CLAW) != mPlan.mJobs.end())
			{
				loadFrames(ArtLoad { ArtLoad::Type::KOSINSKI_MODULED, 0x1607d8, 0x94e0 }, 0x067116, 0x04a7, CLAW_FRAMES, NUM_CLAW_FRAMES, mClawFrames);
				return true;
			}
			if (mCarFrames.empty() && mPlan.mGetaway >= 0)
			{
				loadFrames(ArtLoad { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6b, 0 }, 0x06820c, 0x052e, CAR_FRAMES, 1, mCarFrames);
				return true;
			}
			return false;
		}

		void VaultDefense::releaseJobs()
		{
			mClawFrames = std::vector<SpriteFrame>();
			mCarFrames = std::vector<SpriteFrame>();
			mBombs = std::vector<Bomb>();
			mMounds = std::vector<Mound>();
			mChase = Chase();
		}

		heists::Job VaultDefense::getJob() const
		{
			return (mWave < (int)mPlan.mJobs.size()) ? mPlan.mJobs[(size_t)mWave] : Job::NONE;
		}

		const char* VaultDefense::getJobName() const
		{
			static const char* const NAMES[heists::NUM_JOBS] = { "", "BOMBS!", "THE CLAW!", "MOLES!", "POWER CUT!" };
			return NAMES[(int)getJob()];
		}

		const char* VaultDefense::getJobHint() const
		{
			switch (getJob())
			{
				case Job::BOMBS:	return "Roll into a bomb, or pick it up and throw it with X!";
				case Job::CLAW:		return "Jump at the claw! When it's angry, get it once it's down.";
				case Job::MOLES:	return "The floor moves? Jump on it before they come out!";
				case Job::POWER:	return "Jump into the switches, one after the other!";
				default:			return "";
			}
		}

		void VaultDefense::startJob()
		{
			// At the start of each wave
			mBombs.clear();
			mMounds.clear();
			mClaw = Claw();
			mJobRandom = heists::Random(mPlan.mSeed + 31337u * (uint32)(mWave + 1));
			mJobTicks = 0;
			mJobNext = (getJob() == Job::POWER) ? 150 : (getJob() == Job::CLAW) ? 120 : 100;
			mJobDone = 0;
			mJobFailed = 0;
			mPowerOff = false;
			mPowerFlash = 0;
			mNextSwitch = 0;
		}

		bool VaultDefense::isJobBusy() const
		{
			return !mBombs.empty() || !mMounds.empty() || (mClaw.mState != ClawState::AWAY && mClaw.mState != ClawState::GONE);
		}

		void VaultDefense::stepJob()
		{
			++mJobTicks;
			mPowerFlash = std::max(mPowerFlash - 1, 0);
			switch (getJob())
			{
				case Job::BOMBS:	stepBombs();	break;
				case Job::CLAW:		stepClaw();		break;
				case Job::MOLES:	stepMounds();	break;
				case Job::POWER:	stepPower();	break;
				default:			break;
			}
		}

		void VaultDefense::finishJob()
		{
			// Right after the wave. Paid if it went well
			const Job job = getJob();
			const bool lightsOn = !mPowerOff;
			mPowerOff = false;
			mBombs.clear();
			mMounds.clear();
			if (job == Job::NONE || mJobDone <= 0 || mJobDone <= mJobFailed || !lightsOn)
				return;
			mScore += 1000;
			const int more = std::min(2, (int)ringbank::HEIST_RINGS - mRings);
			mRings += std::max(more, 0);
			addNote(CAPSULE_X, CAPSULE_TOP + 14.0f, "GOOD JOB! 1000", YELLOW);
			gearsounds::play(gearsounds::Sound::GIFT);
		}


		// ----- Bombs -----

		void VaultDefense::explode(const Vec2f& position)
		{
			for (int k = 0; k < 7; ++k)
			{
				Blast blast;
				blast.mX = position.x + ((k == 0) ? 0.0f : (std::cos((float)k * 1.05f) * 22.0f));
				blast.mY = position.y + ((k == 0) ? 0.0f : (std::sin((float)k * 1.05f) * 18.0f - 4.0f));
				blast.mTicks = -k * 2;
				mBlasts.push_back(blast);
			}
			playSound(SFX_EXPLODES);
		}

		void VaultDefense::explodeBomb(Bomb& bomb)
		{
			bomb.mFuse = -1000;
			const Vec2f place = bomb.mPosition;
			explode(place);
			int caught = 0;
			for (Thief& thief : mThieves)
			{
				if (thief.mState < State::BEATEN && thief.mFlash == 0 && std::fabs(thief.mX - place.x) < BLAST_REACH && std::fabs(thief.mY - place.y) < BLAST_REACH + 10.0f)
				{
					hit(thief, false);
					++caught;
				}
			}
			if (caught > 0)
			{
				++mJobDone;
				addNote(place.x, place.y - 34.0f, (caught >= 3) ? "KABOOM!!" : "BOOM!", YELLOW);
				static const char* const LINES[3] = { "Blown up by their own bomb! Classic!", "RETURN TO SENDER! Ho ho ho!", "That's how I lost my eyebrows, too." };
				mBank->say(LINES[random(3)]);
			}
			if (std::fabs(place.x - CAPSULE_X) < 52.0f)
			{
				// The glass holds. More or less
				++mJobFailed;
				mBank->shake(16);
				mBank->upset(16);
				mBank->say("NOT next to my vault! Quick, the rings!");
				playSound(SFX_SPILL);
				for (int k = 0; k < BOMB_SPILLS && mRings > 0; ++k)
				{
					--mRings;
					LooseRing ring;
					ring.mPosition = Vec2f(CAPSULE_X + (float)(k * 5 - 12), 100.0f);
					ring.mSpeed = Vec2f(((float)k - 2.5f) * 0.75f, -3.0f - (float)(k % 3) * 0.4f);
					ring.mLost = true;
					mLooseRings.push_back(ring);
				}
			}
			const Vec2f way(mPlayer.mX - place.x, mPlayer.mY - place.y);
			if (mPhase == Phase::PLAYING && mPlayer.mMode != Mode::HURT && mPlayer.mSafe == 0 && !isStarry() && std::fabs(way.x) < BLAST_REACH - 8.0f && std::fabs(way.y) < BLAST_REACH && !shieldHolds(place.x))
				hurt(place.x);
		}

		void VaultDefense::stepBombs()
		{
			// The next one, as long as there's something going on
			const bool goesOn = (mSpawned < (int)mPlan.mWaves[(size_t)mWave].size() || !mThieves.empty());
			if (goesOn && --mJobNext <= 0 && mBombs.size() < 3)
			{
				mJobNext = std::max(BOMB_EVERY - mHeist * 3, 140) + mJobRandom.next(50);
				Bomb bomb;
				const bool fromLeft = (mJobRandom.next(2) == 0);
				bomb.mPosition = Vec2f(fromLeft ? -8.0f : 328.0f, FLOOR - 40.0f);
				bomb.mSpeed = Vec2f(fromLeft ? 1.7f : -1.7f, -1.6f);
				bomb.mFuse = BOMB_FUSE;
				mBombs.push_back(bomb);
				playSound(SFX_THROW);
				if (mJobTicks < 200)
					mBank->say("A BOMB! Get it away from my vault! AWAY!");
			}

			const Player& player = mPlayer;
			const bool attacks = (player.mMode == Mode::BALL || player.mMode == Mode::CHARGE || player.mMode == Mode::GLIDING || isStarry());
			for (Bomb& bomb : mBombs)
			{
				--bomb.mFuse;
				bomb.mPause = std::max(bomb.mPause - 1, 0);
				if (bomb.mCarried)
				{
					bomb.mPosition = Vec2f(player.mX, player.mY - getRadius() - BOMB_SIZE - 1.0f);
					bomb.mTurn = 0.0f;
					if (player.mMode == Mode::HURT || player.mMode == Mode::CHARGE)
					{
						bomb.mCarried = false;
						bomb.mSpeed = Vec2f(0.0f, -2.0f);
						bomb.mPause = 20;
					}
				}
				else
				{
					bomb.mSpeed.y = std::min(bomb.mSpeed.y + 0.2f, 6.0f);
					if (!bomb.mKicked)
					{
						// Always to the capsule, slowly
						const float way = CAPSULE_X - bomb.mPosition.x;
						if (bomb.mPosition.y > FLOOR - BOMB_SIZE - 2.0f)
							bomb.mSpeed.x = approach(bomb.mSpeed.x, (std::fabs(way) < 30.0f) ? 0.0f : (way > 0.0f) ? 0.62f : -0.62f, 0.06f);
					}
					else
					{
						bomb.mSpeed.x *= 0.99f;
						if (std::fabs(bomb.mSpeed.x) < 0.3f && bomb.mPosition.y > FLOOR - BOMB_SIZE - 2.0f)
							bomb.mKicked = false;
					}
					bomb.mPosition += bomb.mSpeed;
					bomb.mTurn += bomb.mSpeed.x / BOMB_SIZE;
					if (bomb.mPosition.y >= FLOOR - BOMB_SIZE)
					{
						bomb.mPosition.y = FLOOR - BOMB_SIZE;
						if (bomb.mSpeed.y > 1.5f)
							playSound(SFX_CLICK);
						bomb.mSpeed.y = (bomb.mSpeed.y > 1.5f) ? (bomb.mSpeed.y * -0.45f) : 0.0f;
					}
					if (bomb.mPosition.y < CEILING + BOMB_SIZE)
						bomb.mSpeed.y = std::max(bomb.mSpeed.y, 0.0f);

					const Vec2f way = bomb.mPosition - Vec2f(player.mX, player.mY);
					if (attacks && bomb.mPause == 0 && player.mMode != Mode::HURT && std::fabs(way.x) < getRadius() + BOMB_SIZE && std::fabs(way.y) < getRadius() + BOMB_SIZE + 2.0f)
					{
						// Off with it. The faster, the further
						const float direction = (std::fabs(player.mSpeedX) > 0.8f) ? ((player.mSpeedX > 0.0f) ? 1.0f : -1.0f) : (way.x >= 0.0f) ? 1.0f : -1.0f;
						bomb.mSpeed = Vec2f(direction * (3.0f + std::fabs(player.mSpeedX) * 0.45f), -2.6f);
						bomb.mKicked = true;
						bomb.mPause = 22;
						mScore += 50;
						addNote(bomb.mPosition.x, bomb.mPosition.y - 16.0f, "50", WHITE);
						playSound(SFX_BOUNCE);
					}
					if (bomb.mKicked && bomb.mFuse > 0)
					{
						for (const Thief& thief : mThieves)
						{
							const Body body = getBody(thief);
							if (thief.mState < State::BEATEN && thief.mFlash == 0 && std::fabs(thief.mX - bomb.mPosition.x) < (float)body.mHalfWidth + BOMB_SIZE && std::fabs(thief.mY - bomb.mPosition.y) < (float)body.mHalfHeight + BOMB_SIZE)
							{
								explodeBomb(bomb);
								break;
							}
						}
					}
					if (bomb.mFuse > 0 && (bomb.mPosition.x < -14.0f || bomb.mPosition.x > 334.0f))
					{
						// Let it blow up out there
						bomb.mFuse = -1000;
						++mJobDone;
						mScore += 100;
						addNote((bomb.mPosition.x < 0.0f) ? 20.0f : 300.0f, bomb.mPosition.y - 16.0f, "OUT! 100", YELLOW);
						playSound(SFX_POP);
					}
				}
				if (bomb.mFuse <= 0 && bomb.mFuse > -900)
					explodeBomb(bomb);
			}
			mBombs.erase(std::remove_if(mBombs.begin(), mBombs.end(), [](const Bomb& bomb) { return bomb.mFuse <= -900; }), mBombs.end());
		}

		uint32 VaultDefense::stepCarrying(uint32 pressed)
		{
			// X and Y pick a bomb up and throw it. Without one, they jump like the others
			if ((pressed & (KEY_X | KEY_Y)) == 0 || mPlayer.mMode == Mode::HURT || mPlayer.mMode == Mode::CHARGE)
				return pressed;
			for (Bomb& bomb : mBombs)
			{
				if (!bomb.mCarried)
					continue;
				bomb.mCarried = false;
				bomb.mKicked = true;
				bomb.mPause = 30;
				bomb.mSpeed = Vec2f((mPlayer.mToRight ? 3.6f : -3.6f) + mPlayer.mSpeedX * 0.5f, -2.8f);
				playSound(SFX_THROW);
				return pressed & ~(KEY_X | KEY_Y);
			}
			for (Bomb& bomb : mBombs)
			{
				if (mPlayer.mMode == Mode::NORMAL && mPlayer.mOnGround && bomb.mFuse > 0 && std::fabs(bomb.mPosition.x - mPlayer.mX) < 26.0f && std::fabs(bomb.mPosition.y - mPlayer.mY) < 34.0f)
				{
					bomb.mCarried = true;
					bomb.mKicked = false;
					playSound(SFX_GRAB);
					return pressed & ~(KEY_X | KEY_Y);
				}
			}
			return pressed;
		}


		// ----- The claw -----

		void VaultDefense::stepClaw()
		{
			Claw& claw = mClaw;
			++claw.mTicks;
			claw.mFlash = std::max(claw.mFlash - 1, 0);
			const auto change = [&claw](ClawState state)
			{
				claw.mState = state;
				claw.mTicks = 0;
				claw.mSpeedY = 0.0f;
			};
			const bool goesOn = (mSpawned < (int)mPlan.mWaves[(size_t)mWave].size() || !mThieves.empty());
			switch (claw.mState)
			{
				case ClawState::AWAY:
				{
					if (claw.mHits == 0)
						claw.mHits = 4 + std::min(mHeist / 12, 3);
					if (!goesOn)
						break;
					if (--mJobNext <= 0)
					{
						claw.mX = CAPSULE_X;
						claw.mY = CEILING - 26.0f;
						change(ClawState::COMES);
						playSound(SFX_AIMS);
						mBank->say((claw.mVisits == 0) ? "The claw from Hidden Palace! Who's driving that?!" : "It's back! Shoo! SHOO!");
					}
					break;
				}
				case ClawState::COMES:
				{
					claw.mX = approach(claw.mX, CAPSULE_X, 2.0f);
					if (std::fabs(claw.mX - CAPSULE_X) < 2.0f)
						claw.mY = approach(claw.mY, CLAW_AT_VAULT, 1.1f);
					if (claw.mY == CLAW_AT_VAULT)
					{
						change(ClawState::GRABS);
						playSound(SFX_GRAB);
					}
					break;
				}
				case ClawState::GRABS:
				{
					if (claw.mTicks % CLAW_GRABS_EVERY != 0)
						break;
					if (claw.mLoot >= CLAW_LOOT || mRings == 0)
					{
						change(ClawState::LEAVES);
						break;
					}
					--mRings;
					++claw.mLoot;
					mBank->shake(4);
					playSound(SFX_SPILL);
					break;
				}
				case ClawState::LEAVES:
				{
					claw.mY -= 0.9f;
					if (claw.mY > CEILING - 26.0f)
						break;
					if (claw.mLoot > 0)
					{
						++mJobFailed;
						addNote(claw.mX, CEILING + 10.0f, "-" + std::to_string(claw.mLoot), RED);
						mBank->say("Up and away with MY rings! Jump HIGHER next time!");
						mBank->upset(15);
						playSound(SFX_CLICK);
					}
					claw.mLoot = 0;
					change((++claw.mVisits >= CLAW_VISITS) ? ClawState::GONE : ClawState::AWAY);
					mJobNext = 260;
					break;
				}
				case ClawState::FOLLOWS:
				{
					// Angry. It wants the player now
					claw.mY = approach(claw.mY, CLAW_UP, 2.4f);
					claw.mX = approach(claw.mX, clamp(mPlayer.mX, 24.0f, 296.0f), 1.5f + 0.02f * (float)std::min(mHeist, 30));
					if (claw.mTicks >= 105 || (claw.mTicks > 60 && std::fabs(claw.mX - mPlayer.mX) < 6.0f))
					{
						change(ClawState::SHAKES);
						playSound(SFX_AIMS);
					}
					break;
				}
				case ClawState::SHAKES:
				{
					if (claw.mTicks >= 32)
						change(ClawState::DROPS);
					break;
				}
				case ClawState::DROPS:
				{
					claw.mSpeedY = std::min(claw.mSpeedY + 0.5f, 8.0f);
					claw.mY += claw.mSpeedY;
					for (Thief& thief : mThieves)
					{
						if (thief.mState < State::BEATEN && thief.mFlash == 0 && std::fabs(thief.mX - claw.mX) < 24.0f && std::fabs(thief.mY - claw.mY) < 24.0f)
						{
							addNote(thief.mX, thief.mY - 28.0f, "SQUASHED!", YELLOW);
							hit(thief, true);
						}
					}
					if (mPlayer.mMode != Mode::HURT && mPlayer.mSafe == 0 && !isStarry() && std::fabs(mPlayer.mX - claw.mX) < 24.0f && std::fabs(mPlayer.mY - claw.mY) < getRadius() + 12.0f && !shieldHolds(claw.mX))
						hurt(claw.mX);
					if (claw.mY >= CLAW_DOWN)
					{
						claw.mY = CLAW_DOWN;
						change(ClawState::RESTS);
						mBank->shake(8);
						playSound(SFX_LANDS);
					}
					break;
				}
				case ClawState::RESTS:
				{
					if (claw.mTicks >= 78)
						change(ClawState::RISES);
					break;
				}
				case ClawState::RISES:
				{
					claw.mY = approach(claw.mY, CLAW_UP, 2.2f);
					if (claw.mY == CLAW_UP)
						change((++claw.mDrops % 2 == 0) ? ClawState::COMES : ClawState::FOLLOWS);
					break;
				}
				default:
					break;
			}

			// Now it's the player's turn
			const bool attacks = (mPlayer.mMode == Mode::BALL || mPlayer.mMode == Mode::CHARGE || mPlayer.mMode == Mode::GLIDING || (mPlayer.mMode == Mode::FLYING && claw.mY < mPlayer.mY - 8.0f) || isStarry());
			const bool vulnerable = (claw.mState == ClawState::COMES || claw.mState == ClawState::GRABS || claw.mState == ClawState::LEAVES || claw.mState == ClawState::RESTS || claw.mState == ClawState::RISES);
			if (!vulnerable || !attacks || claw.mFlash > 0 || claw.mY < CEILING - 8.0f)
				return;
			const float reach = has(heists::Perk::MEGA) ? 14.0f : 0.0f;
			if (std::fabs(mPlayer.mX - claw.mX) > 28.0f + reach || std::fabs(mPlayer.mY - claw.mY) > 27.0f + reach)
				return;
			--claw.mHits;
			claw.mFlash = 34;
			mScore += 200;
			addNote(claw.mX, claw.mY + 24.0f, "200", WHITE);
			playSound(SFX_HIT);
			if (!mPlayer.mOnGround)
			{
				mPlayer.mSpeedY = (mPlayer.mY > claw.mY) ? std::max(-mPlayer.mSpeedY, 1.0f) : -std::max(std::fabs(mPlayer.mSpeedY), 3.0f);
				mPlayer.mUsedMove = false;
			}
			else
			{
				mPlayer.mSpeedX *= -0.6f;
			}
			for (int k = 0; k < claw.mLoot; ++k)
			{
				LooseRing ring;
				ring.mPosition = Vec2f(claw.mX, claw.mY + 10.0f);
				ring.mSpeed = Vec2f((float)(k * 2 - claw.mLoot + 1) * 0.5f, -1.5f);
				ring.mTicks = -k * 3;
				mLooseRings.push_back(ring);
			}
			claw.mLoot = 0;
			if (claw.mHits <= 0)
			{
				explode(Vec2f(claw.mX, claw.mY));
				++mJobDone;
				mJobFailed = 0;
				mScore += 2000;
				addNote(claw.mX, claw.mY, "2000", YELLOW);
				mBank->say("Take THAT, claw! You never got me a plush toy, either!");
				claw.mState = ClawState::GONE;
				return;
			}
			if (claw.mState != ClawState::RESTS && claw.mState != ClawState::RISES)
			{
				change(ClawState::FOLLOWS);
				if (claw.mDrops == 0)
					mBank->say("Now it's ANGRY! At you! Not at me! Ho ho ho!");
			}
			else if (claw.mState == ClawState::RESTS)
			{
				change(ClawState::RISES);
			}
		}


		// ----- Moles -----

		bool VaultDefense::digIn(const heists::Robber& robber)
		{
			if (getJob() != Job::MOLES || robber.mTogether || (robber.mKind != 'r' && robber.mKind != 'w' && robber.mKind != 'h'))
				return false;
			Mound mound;
			mound.mRobber = robber;
			for (int tries = 0; tries < 6; ++tries)
			{
				const int place = mJobRandom.next(150);
				mound.mX = (place < 75) ? (float)(30 + place) : (float)(215 + place - 75);
				if (std::none_of(mMounds.begin(), mMounds.end(), [&](const Mound& other) { return std::fabs(other.mX - mound.mX) < 34.0f; }))
					break;
			}
			mMounds.push_back(mound);
			playSound(SFX_RUMBLE);
			if (mJobTicks < 260)
				mBank->say("Something is digging! Under MY floor! Jump on it!");
			return true;
		}

		void VaultDefense::stepMounds()
		{
			Player& player = mPlayer;
			for (Mound& mound : mMounds)
			{
				if (++mound.mTicks >= MOUND_TICKS)
				{
					mDugFrom = mound.mX;
					mound.mTicks = 10000;
					spawn(mound.mRobber);
					mDugFrom = 0.0f;
					++mJobFailed;
					playSound(SFX_CRACK);
					continue;
				}
				// BONK! From above, or right over it
				const bool attacks = (player.mMode == Mode::BALL || player.mMode == Mode::GLIDING || isStarry());
				if (!attacks || mound.mTicks < 22 || std::fabs(player.mX - mound.mX) > 20.0f || player.mY + getRadius() < FLOOR - 15.0f || (!player.mOnGround && player.mSpeedY < 0.0f))
					continue;
				if (!player.mOnGround)
				{
					player.mSpeedY = -4.4f;
					player.mUsedMove = false;
					player.mBounced = true;
					player.mDrop = 0;
				}
				if (mound.mRobber.mHelmet > 0)
				{
					mound.mRobber.mHelmet = 0;			// That's what it's for
					mound.mTicks = 24 - 12;
					addNote(mound.mX, FLOOR - 26.0f, "CLONK!", rgb(0xb0b8d8));
					playSound(SFX_HIT);
					continue;
				}
				++player.mCombo;
				const int points = 200 * std::min(player.mCombo, 5);
				mScore += points;
				++mPopped;
				++mJobDone;
				mound.mTicks = 10000;
				addNote(mound.mX, FLOOR - 28.0f, "BONK! " + std::to_string(points), YELLOW);
				playSound(SFX_POP);
				Blast blast;
				blast.mX = mound.mX;
				blast.mY = FLOOR - 8.0f;
				mBlasts.push_back(blast);
				Critter critter;
				critter.mX = mound.mX;
				critter.mY = FLOOR - 14.0f;
				critter.mSpeedY = -4.0f;
				critter.mIsFlicky = (random(2) == 0);
				mFreed.push_back(critter);
				if (random(3) == 0)
				{
					static const char* const LINES[3] = { "BONK! Do that again! That was FUN!", "Whack-a-badnik! I should charge for this!", "Stay DOWN there!" };
					mBank->say(LINES[random(3)]);
				}
			}
			mMounds.erase(std::remove_if(mMounds.begin(), mMounds.end(), [](const Mound& mound) { return mound.mTicks >= 10000; }), mMounds.end());
		}


		// ----- Power -----

		void VaultDefense::stepPower()
		{
			if (!mPowerOff)
			{
				if (--mJobNext > 0 || areOutagesOver())
					return;
				// Three places at different heights, never the same order twice in a row
				static const float LEFT[4] = { 34.0f, 62.0f, 90.0f, 48.0f };
				const bool leftFirst = (mJobRandom.next(2) == 0);
				static const float HEIGHTS[3][3] = { { 148.0f, 112.0f, 82.0f }, { 112.0f, 82.0f, 148.0f }, { 82.0f, 148.0f, 112.0f } };
				const float* heights = HEIGHTS[mJobRandom.next(3)];
				for (int k = 0; k < NUM_SWITCHES; ++k)
				{
					const float x = LEFT[(mJobRandom.next(2) + k * 2) & 3];
					const bool isLeft = ((k % 2 == 0) == leftFirst);
					mSwitches[k] = Vec2f(isLeft ? x : (320.0f - x), heights[k]);
				}
				mPowerOff = true;
				mNextSwitch = 0;
				mBank->upset(12);
				mBank->say((mJobDone == 0) ? "Who turned off the lights?! Find the SWITCHES!" : "Not again! I PAID that bill! I think.");
				playSound(SFX_ZAP);
				return;
			}
			const Vec2f& place = mSwitches[mNextSwitch];
			const float reach = getRadius() + SWITCH_SIZE + (has(heists::Perk::MEGA) ? 10.0f : 0.0f);
			if (mPlayer.mMode == Mode::HURT || std::fabs(mPlayer.mX - place.x) > SWITCH_SIZE + 12.0f || std::fabs(mPlayer.mY - place.y) > reach)
				return;
			addNote(place.x, place.y - 18.0f, std::to_string(mNextSwitch + 1) + "/" + std::to_string(NUM_SWITCHES), YELLOW);
			playSound(SFX_BUMPER);
			mScore += 100;
			if (++mNextSwitch < NUM_SWITCHES)
				return;

			// All three: and everybody in here gets a shock
			mPowerOff = false;
			mPowerFlash = 24;
			mJobNext = OUTAGE_EVERY;
			++mJobDone;
			mScore += 500;
			playSound(SFX_RELEASE);
			mBank->say("Let there be LIGHT! And electric shocks! HO HO HO!");
			for (Thief& thief : mThieves)
			{
				if (thief.mState < State::BEATEN && thief.mFlash == 0 && thief.mRole != Role::SPECIAL && thief.mX > 0.0f && thief.mX < 320.0f)
					hit(thief, true);
			}
		}

		bool VaultDefense::areOutagesOver() const
		{
			return (mSpawned >= (int)mPlan.mWaves[(size_t)mWave].size() || mJobDone >= 3);
		}


		// ----- The chase -----

		bool VaultDefense::startChase()
		{
			if (mPlan.mGetaway != mWave || mChase.mStage != ChaseStage::NONE || mRings < 4)
				return false;
			mPhase = Phase::CHASE;
			mPhaseTicks = 0;
			mChase = Chase();
			mChase.mStage = ChaseStage::STEAL;
			mChase.mHits = CAR_HITS;
			mChase.mCar = Vec2f(-50.0f, 50.0f);
			mChase.mNext = 100;
			mChase.mBombIn = 230;
			mChase.mLeakIn = 90;
			mJobRandom = heists::Random(mPlan.mSeed + 777u);
			mBank->say("What? That's MY Egg Mobile! WHO'S DRIVING THAT?!");
			mBank->upset(30);
			playSound(SFX_AIMS);
			return true;
		}

		float VaultDefense::getChaseX(float x) const
		{
			// The room again and again, every second time mirrored
			const float place = std::fmod(x + mChase.mScroll, 640.0f);
			return (place < 320.0f) ? place : (639.0f - place);
		}

		void VaultDefense::stumble(float fromX)
		{
			if (mPlayer.mSafe > 0 || mPlayer.mMode == Mode::HURT || isStarry())
				return;
			if (shieldHolds(fromX))
				return;
			hurt(fromX);
			mPlayer.mSpeedX = -1.1f;
		}

		void VaultDefense::hitCar()
		{
			Chase& chase = mChase;
			--chase.mHits;
			chase.mFlash = 40;
			mScore += 500;
			addNote(chase.mCar.x, chase.mCar.y - 34.0f, "500", YELLOW);
			playSound(SFX_HIT);
			const int count = (chase.mHits <= 0) ? 0 : std::min(chase.mLoot, 3);
			for (int k = 0; k < count; ++k)
			{
				LooseRing ring;
				ring.mPosition = chase.mCar + Vec2f(0.0f, 20.0f);
				ring.mSpeed = Vec2f(-0.6f - (float)k * 0.7f, -2.0f - (float)k * 0.4f);
				chase.mRings.push_back(ring);
				--chase.mLoot;
			}
			if (chase.mHits > 0)
			{
				static const char* const LINES[3] = { "Careful with the paint! It's a CLASSIC!", "Ow! That's going to be expensive!", "Hit the DRIVER, not the car!" };
				mBank->say(LINES[(CAR_HITS - 1 - chase.mHits) % 3]);
				return;
			}
			// All of it back, also what's lying around back there
			chase.mLoot += chase.mMissed;
			chase.mMissed = 0;
			chase.mStage = ChaseStage::WON;
			chase.mTicks = 0;
			mScore += 3000;
			explode(chase.mCar);
			mBank->say("My rings! My Egg Mobile! My INSURANCE! You're a hero!");
			for (int k = 0; k < chase.mLoot; ++k)
			{
				LooseRing ring;
				ring.mPosition = chase.mCar;
				ring.mSpeed = Vec2f((float)(k % 5) - 3.0f, -3.0f - (float)(k % 3) * 0.7f);
				ring.mTicks = -k * 2;
				chase.mRings.push_back(ring);
			}
			chase.mLoot = 0;
		}

		void VaultDefense::stepRunner(uint32 held, uint32 pressed)
		{
			// The room moves, not the player. So it's only about where on the screen
			Player& player = mPlayer;
			player.mToRight = true;
			player.mDucking = false;
			if (player.mSafe > 0 && player.mMode != Mode::HURT)
				--player.mSafe;
			const int direction = ((held & KEY_RIGHT) ? 1 : 0) - ((held & KEY_LEFT) ? 1 : 0);
			const bool down = (held & KEY_DOWN) != 0;
			const float mapped = getChaseX(player.mX);
			if (player.mMode != Mode::HURT)
				player.mSpeedX = approach(player.mSpeedX, (float)direction * (player.mOnGround ? 2.0f : 2.3f), 0.17f);
			if (player.mOnGround)
			{
				const float feet = player.mY + getRadius();
				const float ground = findSurface(mapped, feet, feet + 3.0f);
				if (ground < 0.0f)
				{
					player.mOnGround = false;
					player.mSpeedY = 0.0f;
				}
				else
				{
					if (down != (player.mMode == Mode::BALL))
					{
						setMode(down ? Mode::BALL : Mode::NORMAL);
						if (down)
							playSound(SFX_ROLL);
					}
					player.mY = ground - getRadius();
					if ((pressed & KEYS_JUMP) != 0)
					{
						setMode(Mode::BALL);
						player.mOnGround = false;
						player.mSpeedY = -6.0f;
						player.mBounced = false;
						playSound(SFX_JUMP);
					}
				}
			}
			player.mX += player.mSpeedX;
			player.mX = clamp(player.mX, RUNNER_LEFT, RUNNER_RIGHT);
			if (!player.mOnGround)
			{
				if (player.mMode == Mode::BALL && (held & KEYS_JUMP) == 0 && player.mSpeedY < -3.0f && !player.mBounced)
					player.mSpeedY = -3.0f;
				player.mSpeedY = std::min(player.mSpeedY + 0.21875f, 8.0f);
				const float feet = player.mY + getRadius();
				if (player.mY < 26.0f + getRadius())
					player.mSpeedY = std::max(player.mSpeedY, 0.0f);
				player.mY += player.mSpeedY;
				const float ground = (player.mSpeedY >= 0.0f) ? findSurface(getChaseX(player.mX), feet, feet + player.mSpeedY) : -1.0f;
				if (ground >= 0.0f)
				{
					player.mOnGround = true;
					player.mSpeedY = 0.0f;
					setMode(down ? Mode::BALL : Mode::NORMAL);
					player.mY = ground - getRadius();
				}
			}
			player.mStride += 0.36f;
		}

		void VaultDefense::stepCar()
		{
			Chase& chase = mChase;
			chase.mFlash = std::max(chase.mFlash - 1, 0);
			const float bob = std::sin((float)mTick * 0.07f) * 5.0f;
			if (chase.mFlash > 0)
			{
				chase.mCar.x = approach(chase.mCar.x, 262.0f, 2.0f);
				chase.mCar.y = approach(chase.mCar.y, 70.0f + bob, 1.6f);
				return;
			}
			// Comes down for a moment again and again, to look back and laugh
			const int round = chase.mTicks % 330;
			const bool low = (round > 205 && round < 300);
			chase.mCar.x = approach(chase.mCar.x, low ? 208.0f : (252.0f + std::sin((float)mTick * 0.023f) * 20.0f), 1.3f);
			chase.mCar.y = approach(chase.mCar.y, (low ? 112.0f : 72.0f) + bob, 1.3f);
			if (round == 206)
				playSound(SFX_AIMS);
		}

		void VaultDefense::stepChase(uint32 held, uint32 pressed)
		{
			Chase& chase = mChase;
			++chase.mTicks;
			mWind = mBelt = mWater = 0.0f;
			if (chase.mStage == ChaseStage::STEAL)
			{
				// In the room: down to the capsule, and off with the rings
				stepPlayer(held, pressed);
				const float bob = std::sin((float)mTick * 0.09f) * 2.0f;
				if (chase.mTicks < STEAL_COMES)
					chase.mCar.x = CAPSULE_X - 210.0f * (1.0f - (float)chase.mTicks / (float)STEAL_COMES) * (1.0f - (float)chase.mTicks / (float)STEAL_COMES);
				else if (chase.mTicks >= STEAL_LEAVES)
					chase.mCar.x += std::min((float)(chase.mTicks - STEAL_LEAVES) * 0.2f, 7.0f);
				else if ((chase.mTicks - STEAL_COMES) % 4 == 0 && chase.mLoot < CAR_LOOT && mRings > 2)
				{
					--mRings;
					++chase.mLoot;
					playSound(SFX_RING);
					mBank->shake(4);
				}
				chase.mCar.y = 50.0f + bob;
				if (chase.mTicks >= STEAL_TICKS)
				{
					chase.mStage = ChaseStage::RUN;
					chase.mTicks = 0;
					chase.mCar = Vec2f(300.0f, 72.0f);
					mPlayer = Player();
					mPlayer.mX = 40.0f;
					mPlayer.mY = FLOOR - 19.0f;
					mPhaseTicks = 0;			// For the banner
					mBank->say("AFTER IT! Don't you DARE come back without my rings!");
				}
				return;
			}

			const float speed = 2.7f + 0.025f * (float)std::min(mHeist, 30);
			chase.mScroll = std::fmod(chase.mScroll + speed, 640.0f * 4.0f);
			stepRunner(held, pressed);
			if (mStarTicks > 0)
				--mStarTicks;
			Player& player = mPlayer;
			const bool attacks = (player.mMode == Mode::BALL || isStarry());

			// The rings: whoever catches them has them
			for (LooseRing& ring : chase.mRings)
			{
				if (++ring.mTicks <= 0)
					continue;
				if (chase.mStage == ChaseStage::WON && ring.mTicks > 16)
				{
					const Vec2f way = Vec2f(player.mX, player.mY) - ring.mPosition;
					const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 0.1f);
					ring.mSpeed = way * (std::min(3.0f + (float)ring.mTicks * 0.2f, distance) / distance);
				}
				else
				{
					ring.mSpeed.y += 0.14f;
				}
				ring.mPosition += ring.mSpeed;
				if (ring.mPosition.y > FLOOR - 8.0f)
				{
					ring.mPosition.y = FLOOR - 8.0f;
					ring.mSpeed = Vec2f(-speed * 0.55f, ring.mSpeed.y * -0.7f);
				}
				if (player.mMode != Mode::HURT && std::fabs(ring.mPosition.x - player.mX) < 19.0f && std::fabs(ring.mPosition.y - player.mY) < getRadius() + 8.0f)
				{
					ring.mTicks = 10000;
					mRings = std::min(mRings + 1, (int)ringbank::HEIST_RINGS);
					mScore += 50;
					playSound(SFX_RING);
				}
				else if (ring.mPosition.x < -10.0f)
				{
					ring.mTicks = 10000;
					++chase.mMissed;
					addNote(16.0f, ring.mPosition.y - 8.0f, "-1", RED);
				}
			}
			chase.mRings.erase(std::remove_if(chase.mRings.begin(), chase.mRings.end(), [](const LooseRing& ring) { return ring.mTicks >= 10000; }), chase.mRings.end());

			// What stands around
			for (Obstacle& obstacle : chase.mObstacles)
			{
				obstacle.mX -= speed;
				if (obstacle.mGone || player.mMode == Mode::HURT)
					continue;
				const float dx = std::fabs(player.mX - obstacle.mX);
				const float top = player.mY - getRadius() + ((getRadius() > 15.0f) ? 4.0f : 2.0f);
				const float bottom = player.mY + getRadius() - 2.0f;
				if (obstacle.mKind == Obstacle::BAR)
				{
					if (dx < 20.0f && top < BAR_BOTTOM && bottom > BAR_TOP)
						stumble(obstacle.mX);
				}
				else if (obstacle.mKind == Obstacle::SPIKES)
				{
					if (dx < 19.0f && bottom > FLOOR - 15.0f)
						stumble(obstacle.mX);
				}
				else if (dx < 23.0f && bottom > FLOOR - 24.0f)
				{
					if (attacks)
					{
						if (!player.mOnGround)
						{
							player.mSpeedY = -std::max(std::fabs(player.mSpeedY), 3.4f);
							player.mBounced = true;
						}
						mScore += 100;
						addNote(obstacle.mX, FLOOR - 34.0f, "100", WHITE);
					}
					else
						stumble(obstacle.mX);
					obstacle.mGone = true;
					Blast blast;
					blast.mX = obstacle.mX;
					blast.mY = FLOOR - 12.0f;
					mBlasts.push_back(blast);
					playSound(SFX_CRACK);
				}
			}
			chase.mObstacles.erase(std::remove_if(chase.mObstacles.begin(), chase.mObstacles.end(), [](const Obstacle& obstacle) { return obstacle.mGone || obstacle.mX < -30.0f; }), chase.mObstacles.end());

			// The bombs it throws. Back to where they came from!
			for (Shot& bomb : chase.mBombs)
			{
				++bomb.mTicks;
				if (bomb.mKnockedAway)
				{
					const Vec2f way = chase.mCar - bomb.mPosition;
					const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 0.1f);
					bomb.mSpeed = way * (std::min(6.5f, distance) / distance);
					bomb.mPosition += bomb.mSpeed;
					if (distance < 20.0f)
					{
						bomb.mTicks = 10000;
						explode(bomb.mPosition);
						if (chase.mStage == ChaseStage::RUN)
							hitCar();
					}
					continue;
				}
				bomb.mSpeed.y += 0.16f;
				bomb.mPosition += bomb.mSpeed;
				if (bomb.mPosition.y > FLOOR - BOMB_SIZE)
				{
					bomb.mPosition.y = FLOOR - BOMB_SIZE;
					bomb.mSpeed = Vec2f(-1.9f, (bomb.mSpeed.y > 1.2f) ? (bomb.mSpeed.y * -0.5f) : 0.0f);
				}
				if (player.mMode != Mode::HURT && player.mSafe == 0 && std::fabs(bomb.mPosition.x - player.mX) < 21.0f && std::fabs(bomb.mPosition.y - player.mY) < getRadius() + BOMB_SIZE)
				{
					if (attacks)
					{
						bomb.mKnockedAway = true;
						playSound(SFX_BOUNCE);
						addNote(bomb.mPosition.x, bomb.mPosition.y - 16.0f, "RETURN!", YELLOW);
					}
					else
					{
						bomb.mTicks = 10000;
						explode(bomb.mPosition);
						stumble(bomb.mPosition.x + 1.0f);
					}
				}
				if (bomb.mPosition.x < -12.0f)
					bomb.mTicks = 10000;
			}
			chase.mBombs.erase(std::remove_if(chase.mBombs.begin(), chase.mBombs.end(), [](const Shot& bomb) { return bomb.mTicks >= 10000; }), chase.mBombs.end());

			if (chase.mStage == ChaseStage::RUN)
			{
				stepCar();
				const bool nearlyOver = (chase.mTicks > CHASE_TICKS - 130);
				if (--chase.mNext <= 0 && !nearlyOver)
				{
					Obstacle obstacle;
					obstacle.mX = 340.0f;
					const int kind = mJobRandom.next(10);
					obstacle.mKind = (kind < 4) ? Obstacle::CRATE : (kind < 7) ? Obstacle::SPIKES : Obstacle::BAR;
					if (obstacle.mKind == Obstacle::BAR && (findSurface(getChaseX(340.0f), 30.0f, FLOOR) != FLOOR || findSurface(getChaseX(290.0f), 30.0f, FLOOR) != FLOOR || findSurface(getChaseX(390.0f), 30.0f, FLOOR) != FLOOR))
						obstacle.mKind = Obstacle::CRATE;		// Nobody could roll under it up there
					chase.mObstacles.push_back(obstacle);
					chase.mNext = 84 + mJobRandom.next(44) - std::min(mHeist, 24);
				}
				if (--chase.mBombIn <= 0 && !nearlyOver && chase.mFlash == 0)
				{
					Shot bomb;
					bomb.mPosition = chase.mCar + Vec2f(-14.0f, 10.0f);
					bomb.mSpeed = Vec2f((player.mX + 30.0f - bomb.mPosition.x) / 56.0f, -1.6f);
					chase.mBombs.push_back(bomb);
					chase.mBombIn = std::max(200 - mHeist * 2, 140) + mJobRandom.next(40);
					playSound(SFX_THROW);
				}
				if (--chase.mLeakIn <= 0 && chase.mLoot > 0)
				{
					LooseRing ring;
					ring.mPosition = chase.mCar + Vec2f(-6.0f, 34.0f);
					ring.mSpeed = Vec2f(-1.4f, -1.6f);
					chase.mRings.push_back(ring);
					--chase.mLoot;
					chase.mLeakIn = 170 + mJobRandom.next(60);
				}
				const Vec2f way(chase.mCar.x - player.mX, chase.mCar.y - player.mY);
				if (player.mMode == Mode::BALL && !player.mOnGround && chase.mFlash == 0 && std::fabs(way.x) < 36.0f && std::fabs(way.y) < 32.0f)
				{
					hitCar();
					player.mSpeedX = -2.6f;
					player.mSpeedY = (way.y > 0.0f) ? -4.0f : 1.0f;
					player.mBounced = true;
				}
				if (chase.mStage == ChaseStage::RUN && chase.mTicks >= CHASE_TICKS)
				{
					chase.mStage = ChaseStage::LOST;
					chase.mTicks = 0;
					if (chase.mLoot > 0)
						addNote(280.0f, 60.0f, "-" + std::to_string(chase.mLoot), RED);
					mBank->say((chase.mLoot > 5) ? "It got away! With my rings! In MY car! Sniff." : "It got away. But that sack was nearly empty! Ho ho!");
					mBank->upset(20);
				}
				return;
			}
			if (chase.mStage == ChaseStage::LOST)
			{
				chase.mCar.x += std::min((float)chase.mTicks * 0.12f, 6.0f);
				chase.mCar.y -= 0.4f;
			}
			else
			{
				// Down it goes, with the driver
				chase.mCar.x -= 1.2f;
				chase.mCar.y += std::min((float)chase.mTicks * 0.09f - 1.6f, 5.0f);
				if (chase.mTicks % 9 == 0 && chase.mCar.y < 190.0f)
				{
					Blast blast;
					blast.mX = chase.mCar.x + (float)(random(40) - 20);
					blast.mY = chase.mCar.y + (float)(random(30) - 15);
					mBlasts.push_back(blast);
					playSound(SFX_POP);
				}
			}
			if (chase.mTicks >= CHASE_ENDS)
				endChase();
		}

		void VaultDefense::endChase()
		{
			// Those still on their way count
			for (const LooseRing& ring : mChase.mRings)
			{
				if (ring.mTicks < 10000 && mChase.mStage == ChaseStage::WON)
					mRings = std::min(mRings + 1, (int)ringbank::HEIST_RINGS);
			}
			mChase.mStage = ChaseStage::DONE;
			mChase.mRings.clear();
			mChase.mObstacles.clear();
			mChase.mBombs.clear();
			mBlasts.clear();
			mPlayer = Player();
			mPlayer.mX = 110.0f;
			mPlayer.mY = FLOOR - 19.0f;
			if (mRings == 0)
				finish();
			else
				offerPerks();
		}


		// ----- Pictures -----

		void VaultDefense::drawCar(Canvas& canvas, int x, int y, bool flip) const
		{
			// The one at the wheel first, so only the upper half looks out
			const int flash = (mChase.mFlash > 0 && (mChase.mFlash / 3) % 2 == 0) ? 180 : 0;
			const bool falls = (mChase.mStage == ChaseStage::WON);
			const BadnikPicture& driver = mPictures[(int)Role::BOSS][0];
			if (!driver.mFrames[0].empty())
			{
				const Bitmap& bitmap = driver.mFrames[0];
				const int rows = std::min(bitmap.getHeight(), 26);
				Bitmap cut;
				cut.create(bitmap.getWidth(), rows);
				memcpy(cut.getData(), bitmap.getData(), (size_t)(bitmap.getWidth() * rows) * sizeof(uint32));
				drawSprite(canvas, cut, x - bitmap.getWidth() / 2, y - 46 + (falls ? -roundToInt((float)mChase.mTicks * 1.5f) : 0), flip, flash);
			}
			if (mChase.mLoot > 0 || mChase.mStage == ChaseStage::STEAL)
			{
				const int swing = roundToInt(std::sin((float)mTick * 0.12f) * 3.0f);
				const Recti everywhere(0, 27, Canvas::WIDTH, 151);
				const int top = y + 36;
				for (const int side : { -7, 7 })
					canvas.drawLine(Vec2f((float)(x + side), (float)(y + 14)), Vec2f((float)(x + side + swing), (float)top), 1.3f, rgb(0xd8b46c));
				static const Vec2i SPOTS[6] = { Vec2i(-5, 0), Vec2i(5, -1), Vec2i(0, -3), Vec2i(-4, -8), Vec2i(4, -9), Vec2i(0, -13) };
				for (int k = std::min((mChase.mLoot + 1) / 2, 6) - 1; k >= 0; --k)
					mBank->drawRing(canvas, x + swing - 8 + SPOTS[k].x, top - 7 + SPOTS[k].y, 0, everywhere);
				drawSack(canvas, x + swing - 9, top);
			}
			drawFrame(canvas, mCarFrames, 0, x, y, flip, flash);
		}

		void VaultDefense::drawJob(Canvas& canvas) const
		{
			if (mPhase != Phase::PLAYING)
				return;
			for (const Mound& mound : mMounds)
			{
				// Bigger and bigger, with crumbs that jump
				const float size = saturate((float)mound.mTicks / 60.0f);
				const int shake = (mound.mTicks > 85) ? ((mTick & 2) ? 1 : -1) : 0;
				const int width = 6 + roundToInt(size * 13.0f);
				const int height = 2 + roundToInt(size * 9.0f);
				for (int column = -width; column <= width; ++column)
				{
					const float way = (float)column / (float)width;
					const int top = roundToInt((float)height * std::sqrt(1.0f - way * way * 0.96f)) + (((column + 40) * 7) % 3 == 0 ? 1 : 0);
					for (int row = 0; row <= top; ++row)
					{
						const uint32 color = (row == top) ? rgb(0x301400) : (row == top - 1) ? rgb(0xd89048) : (((column + 40) * 5 + row * 3) % 11 < 3) ? rgb(0x603010) : rgb(0x904818);
						canvas.blend(roundToInt(mound.mX) + column + shake, (int)FLOOR + 1 - row, color, 255);
					}
				}
				for (int k = 0; k < 4; ++k)
				{
					const int age = (mTick + k * 6) % 24;
					const int way = ((k & 1) ? 1 : -1) * (3 + k * 2);
					canvas.fill(Recti(roundToInt(mound.mX) + way * age / 10, (int)FLOOR - height - age + age * age / 16, 2, 2), rgb(0x904818));
				}
				if (mound.mRobber.mHelmet > 0 && mound.mTicks > 40)
					canvas.fill(Recti(roundToInt(mound.mX) - 4 + shake, (int)FLOOR - height - 2, 9, 3), rgb(0xfcd800));
				else if (mound.mTicks > 85 && (mTick / 5) % 2 == 0)
					canvas.drawLabel(Recti(roundToInt(mound.mX) - 6, (int)FLOOR - height - 20, 12, 12), "!", RED);
			}

			const Claw& claw = mClaw;
			if (claw.mState != ClawState::AWAY && claw.mState != ClawState::GONE && !mClawFrames.empty())
			{
				const int shake = (claw.mState == ClawState::SHAKES) ? ((mTick & 2) ? 2 : -2) : 0;
				const int x = roundToInt(claw.mX) + shake;
				const int y = roundToInt(claw.mY);
				const int flash = (claw.mFlash > 0 && (claw.mFlash / 3) % 2 == 0) ? 180 : (claw.mState == ClawState::SHAKES && (mTick / 3) % 2 == 0) ? 100 : 0;
				const bool shut = (claw.mState == ClawState::GRABS && (claw.mTicks % CLAW_GRABS_EVERY) < 18) || claw.mLoot > 0 || claw.mState == ClawState::RESTS;
				if (claw.mState == ClawState::FOLLOWS || claw.mState == ClawState::SHAKES)
				{
					// Where it's going to land
					const int width = (claw.mState == ClawState::SHAKES) ? 22 : 14;
					for (int column = -width; column <= width; ++column)
						canvas.fill(Recti(x + column, (int)FLOOR - 1, 1, 3), ((column + mTick / 2 + 64) & 7) < 4 ? rgb(0xfc3010) : rgb(0xfcd800));
				}
				const Bitmap& chain = mClawFrames[CHAIN].mBitmap;
				if (!chain.empty())
				{
					for (int bottom = y - 8; bottom > (int)CEILING; bottom -= chain.getHeight())
						drawSprite(canvas, chain, x - chain.getWidth() / 2, bottom - chain.getHeight());
				}
				drawFrame(canvas, mClawFrames, shut ? CLAW_SHUT_BACK : CLAW_OPEN_BACK, x, y, false, flash);
				const Recti everywhere(0, 27, Canvas::WIDTH, 151);
				for (int k = 0; k < claw.mLoot; ++k)
					mBank->drawRing(canvas, x - 8 + ((k * 7) % 17) - 8, y + 4 + ((k * 5) % 9), 0, everywhere);
				drawFrame(canvas, mClawFrames, shut ? CLAW_SHUT : CLAW_OPEN, x, y, false, flash);
			}

			for (const Bomb& bomb : mBombs)
			{
				drawBomb(canvas, bomb.mPosition.x, bomb.mPosition.y, bomb.mTurn, bomb.mFuse, mTick);
				if (!bomb.mCarried && mPlayer.mMode == Mode::NORMAL && mPlayer.mOnGround && std::fabs(bomb.mPosition.x - mPlayer.mX) < 26.0f)
					canvas.drawLabel(Recti(roundToInt(bomb.mPosition.x) - 6, roundToInt(bomb.mPosition.y) - 28, 12, 12), "X", YELLOW);
			}
		}

		void VaultDefense::drawSwitches(Canvas& canvas) const
		{
			// In front of the darkness
			if (mPhase == Phase::PLAYING && mPowerOff)
			{
				for (int k = 0; k < NUM_SWITCHES; ++k)
				{
					const Vec2f& place = mSwitches[k];
					const bool done = (k < mNextSwitch);
					const bool next = (k == mNextSwitch);
					const float pulse = 0.5f + 0.5f * std::sin((float)mTick * 0.14f);
					if (next)
						canvas.drawDisc(place.x, place.y, SWITCH_SIZE + 5.0f + pulse * 5.0f, rgb(0xfcc000), 90);
					canvas.drawDisc(place.x, place.y, SWITCH_SIZE, rgb(0x181828));
					canvas.drawDisc(place.x, place.y, SWITCH_SIZE - 1.5f, rgb(0x9090b4), (done || next) ? 255 : 130);
					canvas.drawDisc(place.x, place.y, SWITCH_SIZE - 3.5f, done ? rgb(0x20c040) : next ? mix(rgb(0xd03000), rgb(0xffb020), roundToInt(pulse * 255.0f)) : rgb(0x301818));
					drawBolt(canvas, place.x, place.y, done ? rgb(0xd8fcd8) : next ? rgb(0xffffff) : rgb(0x605050));
				}
				if (mNextSwitch < NUM_SWITCHES)
				{
					// The way there
					const Vec2f way = mSwitches[mNextSwitch] - Vec2f(mPlayer.mX, mPlayer.mY);
					const float distance = std::sqrt(way.x * way.x + way.y * way.y);
					if (distance > 60.0f)
					{
						const Vec2f point = Vec2f(mPlayer.mX, mPlayer.mY) + way * (34.0f / distance);
						const float size = 2.0f + (float)((mTick / 6) % 3);
						canvas.drawDisc(point.x, point.y, size, YELLOW, 220);
						const Vec2f further = Vec2f(mPlayer.mX, mPlayer.mY) + way * (42.0f / distance);
						canvas.drawDisc(further.x, further.y, 1.6f, YELLOW, 220);
					}
				}
				for (const Bomb& bomb : mBombs)
					canvas.drawDisc(bomb.mPosition.x, bomb.mPosition.y, 3.0f, RED);
			}
			if (mPowerFlash > 0)
			{
				for (int y = 27; y < 178; ++y)
				{
					for (int x = 0; x < Canvas::WIDTH; ++x)
						canvas.blend(x, y, rgb(0xfcfcd8), std::min(mPowerFlash * 9, 200));
				}
			}
		}

		void VaultDefense::drawChase(Canvas& canvas, const Recti& room) const
		{
			const Chase& chase = mChase;
			mBank->drawScrolled(canvas, room, (int)chase.mScroll);
			canvas.setClip(Recti(0, room.y + 1, Canvas::WIDTH, room.height - 1));
			for (int k = 0; k < 7; ++k)
			{
				// It's all going by
				const int length = 16 + (k * 9) % 22;
				const int x = Canvas::WIDTH + 30 - (mTick * (7 + k % 4) + k * 83) % (Canvas::WIDTH + 90);
				canvas.fill(Recti(x, room.y + 20 + (k * 41) % 108, length, 1), rgb(0xe8f0ff));
			}
			for (const Obstacle& obstacle : chase.mObstacles)
			{
				const int x = roundToInt(obstacle.mX);
				if (obstacle.mKind == Obstacle::CRATE)
					drawCrate(canvas, x, (int)FLOOR);
				else if (obstacle.mKind == Obstacle::SPIKES)
					drawSpikes(canvas, x, (int)FLOOR);
				else
				{
					drawBar(canvas, x);
					if ((mTick / 8) % 2 == 0 && obstacle.mX > mPlayer.mX)
					{
						// An arrow: down there
						for (int row = 0; row < 7; ++row)
							canvas.fill(Recti(x - 6 + row, (int)BAR_BOTTOM + 8 + row, 13 - row * 2, 1), YELLOW);
					}
				}
			}
			drawCar(canvas, roundToInt(chase.mCar.x), roundToInt(chase.mCar.y), false);
			for (const Shot& bomb : chase.mBombs)
				drawBomb(canvas, bomb.mPosition.x, bomb.mPosition.y, (float)bomb.mTicks * -0.15f, bomb.mKnockedAway ? 30 : 200, mTick);
			if (mPlayer.mOnGround && mPlayer.mMode != Mode::HURT)
			{
				for (int k = 0; k < 4; ++k)
				{
					const int age = (mTick + k * 5) % 20;
					canvas.drawDisc(mPlayer.mX - 10.0f - (float)age * 1.6f, mPlayer.mY + getRadius() - 2.0f - (float)age * 0.25f, (age < 6) ? 2.6f : 1.8f, rgb(0xe8e8f4), 200 - age * 9);
				}
			}
			drawPlayer(canvas);
			const Recti everywhere(0, room.y + 1, Canvas::WIDTH, room.height - 1);
			for (const LooseRing& ring : chase.mRings)
			{
				if (ring.mTicks > 0)
					mBank->drawRing(canvas, roundToInt(ring.mPosition.x) - 8, roundToInt(ring.mPosition.y) - 8, (mTick / 3) & 7, everywhere);
			}

			// How much it still takes, and how long there is
			if (chase.mStage == ChaseStage::RUN)
			{
				const Recti rect(8, room.y + 6, CAR_HITS * 9 + 3, 8);
				canvas.fill(rect, rgb(0x04060c));
				for (int k = 0; k < CAR_HITS; ++k)
					canvas.fill(Recti(rect.x + 2 + k * 9, rect.y + 2, 8, 4), (k < chase.mHits) ? ((chase.mFlash > 0 && (mTick & 4) != 0) ? WHITE : rgb(0xff5030)) : rgb(0x401810));
				const Recti way(212, room.y + 6, 100, 8);
				canvas.fill(way, rgb(0x04060c));
				const int done = 96 * chase.mTicks / CHASE_TICKS;
				canvas.fill(Recti(way.x + 2, way.y + 2, 96, 4), rgb(0x182840));
				canvas.fill(Recti(way.x + 2, way.y + 2, done, 4), (done > 74 && (mTick & 8) != 0) ? rgb(0xffffff) : rgb(0x40a0ff));
			}
		}

		void VaultDefense::drawWipe(Canvas& canvas, const Recti& room) const
		{
			// Between the room and the chase
			float share = 0.0f;
			if (mChase.mStage == ChaseStage::STEAL)
				share = (float)(mChase.mTicks - (STEAL_TICKS - WIPE_TICKS)) / (float)WIPE_TICKS;
			else if (mChase.mStage == ChaseStage::RUN)
				share = 1.0f - (float)mChase.mTicks / (float)WIPE_TICKS;
			else if (mChase.mStage == ChaseStage::WON || mChase.mStage == ChaseStage::LOST)
				share = (float)(mChase.mTicks - (CHASE_ENDS - WIPE_TICKS)) / (float)WIPE_TICKS;
			if (share <= 0.0f)
				return;
			const int width = roundToInt(saturate(share) * 20.0f);
			for (int x = 0; x < Canvas::WIDTH; x += 20)
				canvas.fill(Recti(x, room.y + 1, width, room.height - 1), rgb(0x04060c));
		}
	}
}

#endif
