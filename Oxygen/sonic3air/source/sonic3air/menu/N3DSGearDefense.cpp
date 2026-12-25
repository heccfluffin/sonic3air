/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Vault Defense (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearDefense.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/platform/3ds/N3DSPixelFont.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			const uint8 MUSIC = 0x18;				// Of the minibosses
			const uint8 SFX_RING = 0x33;
			const uint8 SFX_HURT = 0x37;
			const uint8 SFX_ROLL = 0x3c;
			const uint8 SFX_POP = 0x3d;
			const uint8 SFX_BUBBLE = 0x3f;
			const uint8 SFX_BOUNCE = 0x44;
			const uint8 SFX_ZAP = 0x45;
			const uint8 SFX_GRAB = 0x4a;
			const uint8 SFX_CLICK = 0x5b;
			const uint8 SFX_JUMP = 0x62;
			const uint8 SFX_BOSS_HIT = 0x6e;
			const uint8 SFX_CHARGE = 0xab;
			const uint8 SFX_RELEASE = 0xb6;
			const uint8 SFX_SPILL = 0xb9;

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);
			}

			const uint32 KEYS_JUMP = KEY_A | KEY_B | KEY_X | KEY_Y;

			// On the screen
			const float FLOOR = 161.0f;
			const float CAPSULE_X = 160.0f;
			const float CAPSULE_TOP = 60.0f;
			const Vec2f ZAPPER(104.0f, 50.0f);
			const float LEFT_END = 12.0f;
			const float RIGHT_END = 308.0f;

			// As in the game, but it's a small room: a bit slower, and quicker to get going and to stop
			const float ACCELERATION = 0.12f;
			const float BRAKING = 0.5f;
			const float TOP_SPEED = 3.5f;
			const float GRAVITY = 0.21875f;
			const float JUMP_SPEED = 6.0f;
			const float SHORT_JUMP = 3.0f;

			const int GRAB_TICKS = 44;
			const int LOOT = 3;
			const int BOSS_LOOT = 6;
			const int BOSS_HITS = 3;
			const int SAFE_TICKS = 110;
			const int BANNER_TICKS = 80;
			const int LOADING_TICKS = 170;

			// See "badniks::getInfo". One of each comes that day
			const uint8 RUNNERS[3] = { 1, 16, 18 };			// Rhinobot, Technosqueek, Penguinator
			const uint8 WALKERS[4] = { 17, 25, 3, 4 };		// Blaster, Madmole, Caterkiller Jr., Blastoid
			const uint8 HOPPERS[2] = { 26, 22 };			// Mushmeanie, Ribot
			const uint8 FLIERS[4] = { 5, 15, 24, 27 };		// Buggernaut, Batbot, Flybot767, Butterdroid
			const uint8 SPIKIES[2] = { 8, 30 };				// Turbo Spiker, Skorp
			const uint8 EGG_ROBO = 36;

			// Who comes in which wave: runner, walker, hopper, flier, spiky, boss
			const char* const WAVES[3] = { "rwrhwr", "fhrfwfhr", "srfhsfrw" };
			const int SPAWN_TICKS[3] = { 105, 88, 80 };
			const int WIND_CALM = 420;
			const int WIND_BLOWS = 210;
			const int BELT_TICKS = 420;
			const int BELT_STOPS = 40;

			struct Kind
			{
				float mSpeed;
				int mHalfWidth;			// To be hit
				int mHalfHeight;
				int mPoints;
			};
			const Kind KINDS[6] = { { 1.35f, 13, 11, 100 }, { 0.6f, 14, 12, 100 }, { 0.9f, 11, 12, 100 }, { 1.0f, 13, 11, 100 }, { 0.75f, 14, 13, 200 }, { 0.85f, 22, 24, 1000 } };

			const uint32 GOLD = rgb(0xffc828);
			const uint32 WHITE = rgb(0xffffff);

			// A small one for the merry robbers. Its bottom middle sits on the head
			const char* const HAT[8] =
			{
				".....RR....",
				"...RRRRR...",
				"..RRRRRRR..",
				".RRrRRRRRR.",
				".WWrrRRRRR.",
				".WWWWWWWWWW",
				"..WwWWWWWWw",
				"...wwwwwww."
			};

			void drawHat(Canvas& canvas, int x, int y, bool flip)
			{
				for (int row = 0; row < 8; ++row)
				{
					for (int column = 0; column < 11; ++column)
					{
						const char pixel = HAT[row][flip ? (10 - column) : column];
						if (pixel != '.')
							canvas.blend(x - 5 + column, y - 6 + row, (pixel == 'R') ? rgb(0xfc2424) : (pixel == 'r') ? rgb(0x900000) : (pixel == 'W') ? rgb(0xfcfcfc) : rgb(0xb4b4d8), 255);
					}
				}
			}

			// What a real robber needs. The rings look out at the top
			const int SACK_WIDTH = 19;
			const int SACK_HEIGHT = 15;
			const char* const SACK[SACK_HEIGHT] =
			{
				"...KKKKKKKKKKKKK...",
				"..KHHLKHHLLKLLMDK..",
				"...KLLLLLLLLMMDK...",
				"....KRrRRrRRrRK....",
				"...KDDMMMMMMDDDK...",
				"..KLLHHLLLLLMMMDK..",
				".KLHHHLLLLLLLMMMDK.",
				"KLHHHLLLYYYLLLMMMDK",
				"KLHHLLLYLLLYLLMMMDK",
				"KLHLLLLYLLLYLLMMMDK",
				"KLLLLLLYLLLYLMMMDDK",
				"KMLLLLLLYYYLLMMMDDK",
				".KMLLLLLLLLMMMMDDK.",
				"..KMMMMMMMMMMDDDK..",
				"...KKKKKKKKKKKKK..."
			};

			void drawSack(Canvas& canvas, int x0, int y0)
			{
				for (int y = 0; y < SACK_HEIGHT; ++y)
				{
					for (int x = 0; x < SACK_WIDTH; ++x)
					{
						const char pixel = SACK[y][x];
						if (pixel != '.')
							canvas.blend(x0 + x, y0 + y, (pixel == 'K') ? rgb(0x482400) : (pixel == 'D') ? rgb(0x6c4824) : (pixel == 'M') ? rgb(0x906c48) : (pixel == 'L') ? rgb(0xd8b46c) : (pixel == 'H') ? rgb(0xfcd8b4) : (pixel == 'R') ? rgb(0xfc2424) : (pixel == 'r') ? rgb(0x900000) : rgb(0x904800), 255);
					}
				}
			}

			void drawGlint(Canvas& canvas, int x, int y, int size)
			{
				for (int k = -size; k <= size; ++k)
				{
					canvas.blend(x + k, y, rgb(0xfcfcd8), 255);
					canvas.blend(x, y + k, rgb(0xfcfcd8), 255);
				}
			}

			std::string formatScore(int number)
			{
				std::string text = std::to_string(number);
				for (int k = (int)text.length() - 3; k > 0; k -= 3)
					text.insert((size_t)k, ",");
				return text;
			}
		}


		int VaultDefense::random(int range)
		{
			mRandom = mRandom * 1103515245u + 12345u;
			return (int)((mRandom >> 16) & 0x7fff) % range;
		}

		void VaultDefense::makeWaves()
		{
			// The first ones are always the same, but more and more others come along
			const int more = mHeist - 1;
			const int count = 3 + ((more >= 4) ? 1 : 0) + ((more >= 9) ? 1 : 0);
			mWaves.clear();
			for (int k = 0; k < count; ++k)
			{
				std::string wave = WAVES[std::min(k, 2)];
				for (int extra = std::min(more / 2, 8); extra > 0; --extra)
					wave.insert((size_t)random((int)wave.length() + 1), 1, "rhwfs"[random((k > 0) ? 5 : 3)]);
				if (k == count - 1)
				{
					wave += 'B';
					for (int extra = std::min(more / 5, 3); extra > 0; --extra)
						wave += "rfB"[random(3)];
				}
				mWaves.push_back(wave);
			}
		}

		float VaultDefense::getSpeed() const
		{
			return std::min((1.0f + 0.12f * (float)std::min(mWave, 3)) * (1.0f + 0.04f * (float)(mHeist - 1)), 2.2f);		// Never faster than the player
		}

		int VaultDefense::getGrabTicks() const
		{
			// A better vault is harder to open, and better robbers are quicker with it
			return GRAB_TICKS + std::min(((int)ringbank::get().getVault(mBank->getVault()).mLevel - 1) * 4, 60) - std::min(mHeist - 1, 16);
		}

		int VaultDefense::getLoot(const Thief& thief) const
		{
			return std::min((thief.mRole == Role::BOSS) ? BOSS_LOOT : (LOOT + std::min((mHeist - 1) / 6, 3)), mRings);
		}

		float VaultDefense::getLiftY() const
		{
			return 26.0f + 88.0f + std::sin((float)mGimmickTicks * 0.021f) * 24.0f;
		}

		float VaultDefense::findSurface(float x, float feet, float newFeet) const
		{
			float best = (newFeet >= FLOOR) ? FLOOR : -1.0f;
			const auto check = [&](float left, float width, float y)
			{
				if (x >= left - 6.0f && x <= left + width + 6.0f && feet <= y + 3.0f && newFeet >= y && (best < 0.0f || y < best))
					best = y;
			};
			const VaultTheme& theme = getVaultTheme(mBank->getVault());
			for (const Platform& platform : theme.mPlatforms)
			{
				if (platform.mWidth > 0)
					check((float)platform.mX, (float)platform.mWidth, 26.0f + (float)platform.mY);
			}
			if (theme.mGimmick == Gimmick::LIFT)
				check((float)LIFT_X, (float)LIFT_WIDTH, getLiftY());
			return best;
		}

		void VaultDefense::stepGimmick()
		{
			++mGimmickTicks;
			switch (getVaultTheme(mBank->getVault()).mGimmick)
			{
				case Gimmick::WIND:
				{
					// From one side, and then from the other
					const int tick = mGimmickTicks % (WIND_CALM + WIND_BLOWS);
					const int round = mGimmickTicks / (WIND_CALM + WIND_BLOWS);
					const float strength = (tick < WIND_CALM) ? 0.0f : std::min(std::min((float)(tick - WIND_CALM) / 40.0f, (float)(WIND_CALM + WIND_BLOWS - tick) / 40.0f), 1.0f);
					mWind = (round % 2 == 0) ? -strength : strength;
					if (tick == WIND_CALM && mPhase == Phase::PLAYING)
						mBank->say((round % 2 == 0) ? "A gust of wind! Hold on to your mustache!" : "More wind! Mine is glued on. I mean, REAL!");
					break;
				}
				case Gimmick::BELT:
				{
					const int tick = mGimmickTicks % (BELT_TICKS + BELT_STOPS);
					const int round = mGimmickTicks / (BELT_TICKS + BELT_STOPS);
					mBelt = (tick < BELT_TICKS) ? ((round % 2 == 0) ? 0.6f : -0.6f) : 0.0f;
					mBeltMotion += mBelt;
					break;
				}
				default:
					break;
			}
		}

		void VaultDefense::start(BankMachine& bank, uint8 characters, bool isAlarm)
		{
			mBank = &bank;
			mIsAlarm = isAlarm;
			mHeist = (int)ringbank::get().getVault(bank.getVault()).mHeist;
			if (mPhase == Phase::OFF)
			{
				// Nobody else gets the buttons now, and the act (if there is one) waits
				InputManager::instance().captureButtons();
				Simulation& simulation = Application::instance().getSimulation();
				mGameHeld = (simulation.getSpeed() > 0.0f);
				if (mGameHeld)
				{
					mGameSpeed = simulation.getSpeed();
					simulation.setSpeed(0.0f);
				}
				AudioOut::instance().beginInterlude(MUSIC, mGameHeld);

				const profile::LocalTime local = profile::getLocalTime();
				mIsChristmas = (local.mMonth == 12 && local.mDay >= 15 && local.mDay <= 27);
				mRandom = (uint32)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);		// The same ones all day
				for (int k = 0; k < 8; ++k)
					random(2);
				mPictures[(int)Role::RUNNER].set(RUNNERS[random(3)]);
				mPictures[(int)Role::WALKER].set(WALKERS[random(4)]);
				mPictures[(int)Role::HOPPER].set(HOPPERS[random(2)]);
				mPictures[(int)Role::FLIER].set(FLIERS[random(4)]);
				mPictures[(int)Role::SPIKY].set(SPIKIES[random(2)]);
				mPictures[(int)Role::BOSS].set(EGG_ROBO);
				mActor.set((characters == 2) ? Character::TAILS : (characters == 3 || characters == 4) ? Character::KNUCKLES : Character::SONIC, true);
				mPreparedCritters = 0;
				mRandom ^= (uint32)(svcGetSystemTick() >> 8);
			}
			mPhase = Phase::LOADING;
			mPhaseTicks = 0;
			mTime = 0.0f;
			mPressed = 0;
			mPaused = false;
			mChanged = true;
			mWantsToLeave = false;
			mPlayer = Player();
			mPlayer.mX = 110.0f;
			mPlayer.mY = FLOOR - 19.0f;
			mThieves.clear();
			mLooseRings.clear();
			mFreed.clear();
			mNotes.clear();
			mBlasts.clear();
			mRings = ringbank::HEIST_RINGS;
			for (int k = 0; k < ringbank::NUM_GADGETS; ++k)
				mGadgets[k] = ringbank::get().getGadgetLevel((ringbank::Gadget)k);
			mZapperTicks = 300;
			mZapTicks = 0;
			mBird = Vec2f(CAPSULE_X, CAPSULE_TOP - 10.0f);
			mBirdTicks = 0;
			mShieldTicks = 0;
			makeWaves();
			mGimmickTicks = 0;
			mWind = 0.0f;
			mBelt = 0.0f;
			mWave = 0;
			mSpawned = 0;
			mSpawnIn = BANNER_TICKS;
			mScore = 0;
			mPopped = 0;
			mBank->setVault(mRings, ringbank::HEIST_RINGS);
			mBank->say("ALARM! My own badniks are robbing me! Do something!");
			mBank->upset(12);
		}

		void VaultDefense::stop()
		{
			if (mPhase == Phase::OFF)
				return;
			mPhase = Phase::OFF;
			InputManager::instance().releaseButtons();
			AudioOut::instance().endInterlude();
			Simulation& simulation = Application::instance().getSimulation();
			if (mGameHeld && simulation.getSpeed() <= 0.0f)		// Unless something else started it again
				simulation.setSpeed(mGameSpeed);
			mGameHeld = false;
			mActor.release();
			for (BadnikPicture& picture : mPictures)
				picture.set(-1);
			for (auto& frames : mCritters)
				for (SpriteFrame& frame : frames)
					frame.mBitmap = Bitmap();
			mThieves = std::vector<Thief>();
			mLooseRings = std::vector<LooseRing>();
			mFreed = std::vector<Critter>();
			mNotes = std::vector<Note>();
			mBlasts = std::vector<Blast>();
		}

		bool VaultDefense::prepare()
		{
			// One thing each time. The player first, who is there already
			if (mActor.prepare())
				return true;
			for (int k = 0; k < (int)Role::_NUM; ++k)
			{
				if (!mPictures[k].prepare())
					continue;
				const int frame = mPictures[k].mPrepared - 1;
				if (frame >= 0 && frame < 2)
				{
					// The highest point, more or less in the middle. Wings don't count, every other pixel is empty there
					const Bitmap& bitmap = mPictures[k].mFrames[frame];
					const auto isSolid = [&bitmap](int x, int y)
					{
						if (x < 1 || x >= bitmap.getWidth() - 1 || y >= bitmap.getHeight() - 1)
							return false;
						return (bitmap.getPixel(x, y) >> 24) != 0 && (bitmap.getPixel(x - 1, y) >> 24) != 0 && (bitmap.getPixel(x + 1, y) >> 24) != 0 && (bitmap.getPixel(x, y + 1) >> 24) != 0;
					};
					Vec2i& hat = mHats[k][frame];
					hat = Vec2i(bitmap.getWidth() / 2, 0);
					bool found = false;
					for (int y = 0; y < bitmap.getHeight() && !found; ++y)
					{
						for (int offset = 0; offset < bitmap.getWidth() / 3 && !found; ++offset)
						{
							for (const int x : { bitmap.getWidth() / 2 - offset, bitmap.getWidth() / 2 + offset })
							{
								if (!found && isSolid(x, y))
								{
									hat = Vec2i(x, y);
									found = true;
								}
							}
						}
					}
					if (frame == 1 && k == (int)Role::FLIER)
					{
						// Some wings are solid: when they're up, they're higher than the head
						const Vec2i offset = mPictures[k].mOrigins[0] - mPictures[k].mOrigins[1];
						if (mHats[k][0].y < hat.y + offset.y)
							mHats[k][0] = hat + offset;
						else
							hat = mHats[k][0] - offset;
					}
					// The sack sits a bit further back, on whatever is there
					Vec2i& back = mBacks[k][frame];
					back = Vec2i(bitmap.getWidth() * 7 / 10, bitmap.getHeight() / 2);
					for (int y = bitmap.getHeight() / 2; y >= 0; --y)
					{
						for (int x = std::max(back.x - 3, 0); x <= std::min(back.x + 3, bitmap.getWidth() - 1); ++x)
						{
							if ((bitmap.getPixel(x, y) >> 24) != 0)
								back.y = y;
						}
					}
				}
				return true;
			}
			if (mPreparedCritters < 6)
			{
				drawCritter(mPreparedCritters >= 3, (uint8)(mPreparedCritters % 3), mCritters[mPreparedCritters / 3][mPreparedCritters % 3]);
				++mPreparedCritters;
				return true;
			}
			return mBank->prepare();
		}

		std::string VaultDefense::getHint() const
		{
			if (mPaused)
				return "Paused. START to go on.";
			if (mPhase == Phase::LOADING)
			{
				if (mPhaseTicks < LOADING_TICKS / 2)
					return "Run and jump! In the air, A again: " + std::string((mActor.getCharacter() == Character::TAILS) ? "fly" : (mActor.getCharacter() == Character::KNUCKLES) ? "glide" : "hold it for a drop dash");
				return "Hold DOWN and tap A for a spin dash. START: pause";
			}
			return std::string();
		}

		void VaultDefense::update(float seconds, uint32 heldKeys)
		{
			if (mPhase == Phase::OFF)
				return;
			mPressed |= heldKeys & ~mHeld;
			mHeld = heldKeys;
			const bool loading = prepare();
			if ((mPressed & KEY_START) != 0 && (mPhase == Phase::PLAYING || mPaused))
			{
				mPaused = !mPaused;
				mPressed = 0;
				mChanged = true;
				playSound(SFX_CLICK);
			}
			if (mPaused)
				return;

			mTime = std::min(mTime + seconds, 0.1f);		// It never has to catch up a lot
			while (mTime >= 1.0f / 60.0f)
			{
				mTime -= 1.0f / 60.0f;
				if (mPhase == Phase::LOADING && loading && mPhaseTicks >= LOADING_TICKS - 1)
					break;
				step(mHeld, mPressed);
				mPressed = 0;
				if (mTick % 2 == 0)
					mChanged = true;
			}
		}

		bool VaultDefense::takeChanged()
		{
			const bool changed = mChanged;
			mChanged = false;
			return changed;
		}

		void VaultDefense::step(uint32 held, uint32 pressed)
		{
			++mTick;
			++mPhaseTicks;
			if (mTick % 4 == 0)
				mBank->step();
			stepGimmick();
			switch (mPhase)
			{
				case Phase::LOADING:
					if (mPhaseTicks >= LOADING_TICKS)
					{
						mPhase = Phase::PLAYING;
						mPhaseTicks = 0;
					}
					break;
				case Phase::PLAYING:
					stepWaves();
					break;
				case Phase::OVER:
					held = pressed = 0;
					if (mPhaseTicks >= 130)
					{
						mPhase = Phase::RESULT;
						mPhaseTicks = 0;
					}
					break;
				case Phase::RESULT:
					if (mPhaseTicks > 40 && (pressed & (KEY_A | KEY_START)) != 0)
					{
						start(*mBank, 0, false);
						return;
					}
					if (mPhaseTicks > 40 && (pressed & KEY_B) != 0)
						mWantsToLeave = true;
					held = pressed = 0;
					break;
				default:
					break;
			}
			stepPlayer(held, pressed);
			for (Thief& thief : mThieves)
				stepThief(thief);
			checkHits();
			stepGadgets();
			stepThings();
			mThieves.erase(std::remove_if(mThieves.begin(), mThieves.end(), [](const Thief& thief) { return thief.mState == State::GONE; }), mThieves.end());
			mBank->setVault(mRings, ringbank::HEIST_RINGS);
		}


		// ----- The player -----

		float VaultDefense::getRadius() const
		{
			return (mPlayer.mMode == Mode::BALL || mPlayer.mMode == Mode::CHARGE) ? 14.0f : (mPlayer.mMode == Mode::GLIDING) ? 10.0f : 19.0f;
		}

		void VaultDefense::setMode(Mode mode)
		{
			// The feet stay where they are
			const float before = getRadius();
			mPlayer.mMode = mode;
			mPlayer.mY += before - getRadius();
		}

		void VaultDefense::stepPlayer(uint32 held, uint32 pressed)
		{
			Player& player = mPlayer;
			const bool jumps = (pressed & KEYS_JUMP) != 0;
			const bool holdsJump = (held & KEYS_JUMP) != 0;
			const bool down = (held & KEY_DOWN) != 0;
			const int direction = ((held & KEY_RIGHT) ? 1 : 0) - ((held & KEY_LEFT) ? 1 : 0);
			if (player.mOnGround)
			{
				// Maybe it's gone, or it moves
				const float feet = player.mY + getRadius();
				const float ground = findSurface(player.mX, feet, feet + 3.0f);
				if (ground >= 0.0f)
				{
					player.mY = ground - getRadius();
					if (ground == FLOOR)
						player.mX += mBelt;
					if ((held & KEY_DOWN) == 0)
						player.mX += mWind * 0.4f;
				}
				else
				{
					player.mOnGround = false;
					player.mSpeedY = 0.0f;
					player.mUsedMove = false;
					player.mDrop = 0;
					if (player.mMode == Mode::CHARGE)
						setMode(Mode::NORMAL);
				}
			}
			else
			{
				player.mX += mWind * 0.8f;
			}
			if (player.mSafe > 0 && player.mMode != Mode::HURT)
				--player.mSafe;
			player.mDucking = false;

			const auto jump = [&]()
			{
				setMode(Mode::BALL);
				player.mOnGround = false;
				player.mSpeedY = -JUMP_SPEED;
				player.mUsedMove = false;
				player.mDrop = 0;
				playSound(SFX_JUMP);
			};
			const auto dash = [&](float speed)
			{
				setMode(Mode::BALL);
				player.mSpeedX = player.mToRight ? speed : -speed;
				playSound(SFX_RELEASE);
			};

			if (player.mOnGround)
			{
				player.mCombo = 0;
				if (player.mMode == Mode::CHARGE)
				{
					player.mCharge -= player.mCharge / 48.0f;
					if (!down)
					{
						dash(4.5f + player.mCharge * 0.3f);
					}
					else if (jumps)
					{
						player.mCharge = std::min(player.mCharge + 2.0f, 8.0f);
						playSound(SFX_CHARGE);
					}
				}
				else if (player.mMode == Mode::BALL)
				{
					const float slower = (direction != 0 && (direction > 0) != (player.mSpeedX > 0.0f)) ? 0.18f : 0.045f;
					player.mSpeedX = (player.mSpeedX > 0.0f) ? std::max(player.mSpeedX - slower, 0.0f) : std::min(player.mSpeedX + slower, 0.0f);
					if (std::fabs(player.mSpeedX) < 0.5f)
						setMode(Mode::NORMAL);
					if (jumps)
						jump();
				}
				else
				{
					if (down && std::fabs(player.mSpeedX) > 0.9f)
					{
						setMode(Mode::BALL);
						playSound(SFX_ROLL);
					}
					else if (down)
					{
						player.mDucking = true;
						player.mSpeedX = 0.0f;
						if (jumps)
						{
							setMode(Mode::CHARGE);
							player.mCharge = 2.0f;
							playSound(SFX_CHARGE);
						}
					}
					else
					{
						if (direction != 0)
						{
							const bool braking = (player.mSpeedX * (float)direction < 0.0f);
							player.mSpeedX += (float)direction * (braking ? BRAKING : ACCELERATION);
							player.mToRight = (direction > 0);
							if (!braking && std::fabs(player.mSpeedX) > TOP_SPEED)
								player.mSpeedX = std::max(std::fabs(player.mSpeedX) - 0.2f, TOP_SPEED) * (float)direction;
						}
						else
						{
							player.mSpeedX = (player.mSpeedX > 0.0f) ? std::max(player.mSpeedX - 0.2f, 0.0f) : std::min(player.mSpeedX + 0.2f, 0.0f);
						}
						if (jumps)
							jump();
					}
				}
			}
			else
			{
				float gravity = GRAVITY;
				if (player.mMode == Mode::HURT)
				{
					gravity = 0.1875f;
				}
				else if (player.mMode == Mode::GLIDING)
				{
					const float wanted = player.mToRight ? 4.0f : -4.0f;
					if (direction != 0)
						player.mToRight = (direction > 0);
					player.mSpeedX += clamp(wanted - player.mSpeedX, -0.22f, 0.22f);
					player.mSpeedY += clamp(0.55f - player.mSpeedY, -0.25f, 0.125f);
					gravity = 0.0f;
					if (!holdsJump)
						setMode(Mode::NORMAL);			// Falls
				}
				else
				{
					if (direction != 0)
					{
						player.mSpeedX = clamp(player.mSpeedX + (float)direction * ACCELERATION * 2.0f, -std::max(TOP_SPEED, std::fabs(player.mSpeedX)), std::max(TOP_SPEED, std::fabs(player.mSpeedX)));
						player.mToRight = (direction > 0);
					}
					if (player.mMode == Mode::FLYING)
					{
						gravity = 0.045f;
						if (jumps && player.mFlight > 0)
							player.mUsedMove = true;		// Up for a moment
						if (player.mUsedMove)
						{
							gravity = -0.11f;
							if (player.mSpeedY < -1.4f || player.mFlight <= 0)
								player.mUsedMove = false;
						}
						--player.mFlight;
						if (down)
						{
							// Dives, and that hurts them
							setMode(Mode::BALL);
							player.mUsedMove = true;
							player.mSpeedY = std::max(player.mSpeedY, 3.0f);
							playSound(SFX_ROLL);
						}
						if (player.mY < 62.0f)
							player.mSpeedY = std::max(player.mSpeedY, 0.0f);
					}
					else if (player.mMode == Mode::BALL)
					{
						if (!holdsJump && player.mSpeedY < -SHORT_JUMP && player.mCombo == 0)
							player.mSpeedY = -SHORT_JUMP;
						if (jumps && !player.mUsedMove)
						{
							player.mUsedMove = true;
							if (mActor.getCharacter() == Character::TAILS)
							{
								setMode(Mode::FLYING);
								player.mFlight = 260;
								player.mSpeedY = std::max(player.mSpeedY, -1.0f);
							}
							else if (mActor.getCharacter() == Character::KNUCKLES)
							{
								setMode(Mode::GLIDING);
								player.mSpeedX = player.mToRight ? 3.6f : -3.6f;
								player.mSpeedY = std::max(player.mSpeedY, 0.0f);
							}
							else
							{
								player.mDrop = 1;
							}
						}
						if (player.mDrop > 0)
						{
							player.mDrop = holdsJump ? (player.mDrop + 1) : 0;
							if (player.mDrop == 14)
								playSound(SFX_CHARGE);
						}
					}
				}
				player.mSpeedY = std::min(player.mSpeedY + gravity, 8.0f);
			}

			player.mX += player.mSpeedX;
			if (player.mX < LEFT_END || player.mX > RIGHT_END)
			{
				player.mX = clamp(player.mX, LEFT_END, RIGHT_END);
				player.mSpeedX = 0.0f;
			}
			if (!player.mOnGround)
			{
				const float feet = player.mY + getRadius();
				player.mY += player.mSpeedY;
				const float ground = (player.mSpeedY >= 0.0f) ? findSurface(player.mX, feet, feet + player.mSpeedY) : -1.0f;
				if (ground >= 0.0f)
				{
					player.mOnGround = true;
					player.mSpeedY = 0.0f;
					if (player.mMode == Mode::HURT)
						player.mSpeedX = 0.0f;
					const bool drops = (player.mMode == Mode::BALL && player.mDrop >= 14);
					player.mDrop = 0;
					setMode(Mode::NORMAL);
					player.mY = ground - getRadius();
					if (drops)
						dash(5.5f);
				}
			}
			player.mStride += std::max(std::fabs(player.mSpeedX), 1.0f) * 0.09f;
			if (player.mOnGround && player.mSpeedX == 0.0f)
				player.mStride = 0.0f;
		}

		void VaultDefense::hurt(float fromX)
		{
			setMode(Mode::HURT);
			mPlayer.mOnGround = false;
			mPlayer.mSpeedX = (mPlayer.mX < fromX) ? -1.8f : 1.8f;
			mPlayer.mSpeedY = -3.6f;
			mPlayer.mSafe = SAFE_TICKS;
			mPlayer.mDrop = 0;
			playSound(SFX_HURT);
			static const char* const LINES[3] = { "Get up! I'm not paying you to lie around!", "Jump ON them! Do I have to explain everything?", "I built that one. Good, isn't it? I mean, oh no!" };
			mBank->say(LINES[random(3)]);
		}


		// ----- The gadgets -----

		float VaultDefense::getOilReach() const
		{
			const int level = mGadgets[(int)ringbank::Gadget::OIL];
			return (level > 0) ? (float)(34 + level * 4) : 0.0f;
		}

		void VaultDefense::stepGadgets()
		{
			using ringbank::Gadget;
			mZapTicks = std::max(mZapTicks - 1, 0);
			const bool playing = (mPhase == Phase::PLAYING);

			const int zapper = mGadgets[(int)Gadget::ZAPPER];
			if (zapper > 0 && playing)
			{
				mZapperTicks = std::max(mZapperTicks - 1, 0);
				if (mZapperTicks == 0)
				{
					// Whoever has rings, or else the one closest to them
					Thief* best = nullptr;
					float bestDistance = 0.0f;
					for (Thief& thief : mThieves)
					{
						if (thief.mState == State::GONE || thief.mFlash > 0 || thief.mX < 14.0f || thief.mX > 306.0f)
							continue;
						const float distance = std::fabs(thief.mX - CAPSULE_X) + ((thief.mLoot > 0) ? 0.0f : 200.0f);
						if (nullptr == best || distance < bestDistance)
						{
							best = &thief;
							bestDistance = distance;
						}
					}
					if (nullptr != best)
					{
						mZapperTicks = 780 - zapper * 100;
						mZapTicks = 14;
						mZapFrom = ZAPPER + Vec2f(0.0f, 7.0f);
						mZapTo = Vec2f(best->mX, best->mY);
						playSound(SFX_ZAP);
						if (--best->mHits > 0)
							best->mFlash = 34;
						else
							pop(*best, true);
					}
				}
			}

			const int bird = mGadgets[(int)Gadget::FLICKY];
			if (bird > 0)
			{
				mBirdTicks = std::max(mBirdTicks - 1, 0);
				Thief* target = nullptr;
				if (playing && mBirdTicks == 0)
				{
					for (Thief& thief : mThieves)
					{
						if (thief.mState == State::FLEEING && thief.mLoot > 0 && thief.mX > 0.0f && thief.mX < 320.0f && (nullptr == target || std::fabs(thief.mX - mBird.x) < std::fabs(target->mX - mBird.x)))
							target = &thief;
					}
				}
				const Vec2f goal = (nullptr != target) ? Vec2f(target->mX, target->mY - 10.0f) : Vec2f(CAPSULE_X + std::sin((float)mTick * 0.017f) * 70.0f, 50.0f + std::sin((float)mTick * 0.05f) * 5.0f);
				const Vec2f way = goal - mBird;
				const float distance = std::sqrt(way.x * way.x + way.y * way.y);
				const float speed = (nullptr != target) ? (2.6f + (float)bird * 0.2f) : 1.6f;
				if (std::fabs(way.x) > 1.0f)
					mBirdToRight = (way.x > 0.0f);
				if (distance > speed)
					mBird += way * (speed / distance);
				else
					mBird = goal;
				if (nullptr != target && distance < 12.0f)
				{
					// Got them! The robber gets away with nothing
					mBirdTicks = 720 - bird * 90;
					for (int k = 0; k < target->mLoot; ++k)
					{
						LooseRing ring;
						ring.mPosition = Vec2f(target->mX, target->mY - 10.0f);
						ring.mSpeed = Vec2f((float)(k * 2 - target->mLoot + 1) * 0.6f, -2.6f);
						ring.mTicks = -k * 4;
						mLooseRings.push_back(ring);
					}
					target->mLoot = 0;
					addNote(target->mX, target->mY - 20.0f, "TWEET!", rgb(0x90d8ff));
					playSound(SFX_SPILL);
				}
			}

			if (mGadgets[(int)Gadget::SHIELD] > 0 && mShieldTicks > 0 && playing && --mShieldTicks == 0)
				playSound(SFX_BUBBLE);
		}


		// ----- The robbers -----

		void VaultDefense::spawn(Role role)
		{
			Thief thief;
			thief.mRole = role;
			thief.mSide = (random(2) == 0) ? -1 : 1;
			// Not three times in a row from the same side
			if (mThieves.size() >= 2 && mThieves.back().mSide == thief.mSide && mThieves[mThieves.size() - 2].mSide == thief.mSide)
				thief.mSide = -thief.mSide;
			thief.mToRight = (thief.mSide < 0);
			thief.mX = (thief.mSide < 0) ? -26.0f : 346.0f;
			thief.mGoal = CAPSULE_X + (float)(thief.mSide * (22 + random(10)));
			if (role == Role::FLIER)
				thief.mY = (float)(74 + random(30));
			else if (role == Role::BOSS)
				thief.mY = 104.0f;
			else
			{
				float ground = FLOOR;
				for (const Platform& platform : getVaultTheme(mBank->getVault()).mPlatforms)
				{
					// Where it goes on outside, some take that way
					const bool leadsHere = (platform.mWidth > 0 && ((thief.mSide < 0) ? (platform.mX <= 0) : (platform.mX + platform.mWidth >= Canvas::WIDTH)));
					if (leadsHere && random(5) < 2)
						ground = 26.0f + (float)platform.mY;
				}
				thief.mY = ground - (float)getPicture(thief).mFrames[0].getHeight() * 0.5f;
			}
			thief.mHits = (role == Role::BOSS) ? (BOSS_HITS + std::min((mHeist - 1) / 5, 3)) : 1;
			mThieves.push_back(thief);
			if (role == Role::BOSS)
			{
				mBank->say("Egg Robo?! Not you, too! You're FIRED!");
				mBank->upset(25);
			}
			else if (role == Role::SPIKY && mSpawned <= 1)
			{
				mBank->say("Careful, spikes on top! Roll or spin dash into it!");
			}
		}

		void VaultDefense::stepThief(Thief& thief)
		{
			++thief.mTicks;
			thief.mFlash = std::max(thief.mFlash - 1, 0);
			const Kind& kind = KINDS[(int)thief.mRole];
			const bool flies = (thief.mRole == Role::FLIER || thief.mRole == Role::BOSS);
			const float half = (float)getPicture(thief).mFrames[0].getHeight() * 0.5f;
			float speed = kind.mSpeed * getSpeed();
			if (!flies && thief.mOnFloor && std::fabs(thief.mX - CAPSULE_X) < getOilReach())
				speed *= 0.92f - 0.07f * (float)mGadgets[(int)ringbank::Gadget::OIL];
			if (flies)
				thief.mX += mWind * 0.35f;
			else if (thief.mOnFloor)
				thief.mX += mBelt * 0.4f;
			switch (thief.mState)
			{
				case State::COMING:
				{
					const float distance = thief.mGoal - thief.mX;
					if (thief.mFlash == 0)
						thief.mX += clamp(distance, -speed, speed);
					thief.mToRight = (distance > 0.0f);
					if (flies)
					{
						// Down to the capsule in waves
						const float goalY = (thief.mRole == Role::BOSS) ? 98.0f : 80.0f;
						thief.mY += clamp(goalY - thief.mY, -0.4f, 0.4f) + std::sin((float)thief.mTicks * 0.09f) * 0.75f;
					}
					if (std::fabs(distance) < 1.0f && (flies || thief.mOnFloor))
					{
						thief.mState = State::GRABBING;
						thief.mTicks = 0;
						thief.mToRight = (thief.mX < CAPSULE_X);
						playSound(SFX_GRAB);
					}
					break;
				}

				case State::GRABBING:
				{
					if (thief.mTicks % 12 == 0)
						mBank->shake(2);
					if (thief.mTicks >= getGrabTicks())
					{
						const int loot = getLoot(thief);
						mRings -= loot;
						thief.mLoot = loot;
						thief.mState = State::FLEEING;
						thief.mTicks = 0;
						thief.mToRight = (thief.mSide > 0);
						if (random(3) == 0)			// Right through to the other side
							thief.mToRight = !thief.mToRight;
						if (loot > 0)
							playSound(SFX_SPILL);
						mBank->upset(10);
					}
					break;
				}

				case State::FLEEING:
				{
					thief.mX += thief.mToRight ? speed : -speed;
					if (flies)
						thief.mY += clamp(((thief.mRole == Role::BOSS) ? 92.0f : 74.0f) - thief.mY, -0.5f, 0.5f) + std::sin((float)thief.mTicks * 0.09f) * 0.75f;
					if (thief.mX < -30.0f || thief.mX > 350.0f)
					{
						thief.mState = State::GONE;
						if (thief.mLoot > 0)
						{
							addNote((thief.mX < 0.0f) ? 16.0f : 304.0f, thief.mY - 8.0f, "-" + std::to_string(thief.mLoot), rgb(0xff6050));
							playSound(SFX_CLICK);
							static const char* const LINES[4] = { "He got away! With MY rings! OUR rings, I mean!", "After him! Oh, too late.", "Those were my favorites!", "Why did I make them so good at this?" };
							mBank->say(LINES[random(4)]);
							mBank->upset(15);
						}
					}
					break;
				}

				default:
					break;
			}

			if (!flies)
			{
				const float feet = thief.mY + half;
				thief.mSpeedY = std::min(thief.mSpeedY + 0.2f, 6.0f);
				thief.mY += thief.mSpeedY;
				const float ground = (thief.mSpeedY >= 0.0f) ? findSurface(thief.mX, feet, feet + thief.mSpeedY) : -1.0f;
				thief.mOnFloor = (ground == FLOOR);
				if (ground >= 0.0f)
				{
					thief.mY = ground - half;
					thief.mSpeedY = (thief.mRole != Role::HOPPER) ? 0.0f : (thief.mState == State::GRABBING || (thief.mState == State::COMING && ground == FLOOR && std::fabs(thief.mGoal - thief.mX) < 14.0f)) ? 0.0f : ((thief.mTicks & 1) ? -4.6f : -3.6f);
				}
			}
		}

		void VaultDefense::checkHits()
		{
			if (mPhase != Phase::PLAYING)
				return;
			Player& player = mPlayer;
			for (Thief& thief : mThieves)
			{
				if (thief.mState == State::GONE || thief.mFlash > 0)
					continue;
				const Kind& kind = KINDS[(int)thief.mRole];
				const float reachY = (player.mMode == Mode::GLIDING) ? 9.0f : (player.mDucking || player.mMode == Mode::BALL || player.mMode == Mode::CHARGE) ? 12.0f : 17.0f;
				const float dx = thief.mX - player.mX;
				const float dy = thief.mY - (player.mDucking ? (player.mY + 7.0f) : player.mY);
				if (std::fabs(dx) > (float)kind.mHalfWidth + 9.0f || std::fabs(dy) > (float)kind.mHalfHeight + reachY)
					continue;
				if (player.mMode == Mode::HURT)
					continue;
				const bool fromAbove = !player.mOnGround && dy > 6.0f;
				const bool attacks = (player.mMode == Mode::BALL || player.mMode == Mode::CHARGE || player.mMode == Mode::GLIDING || (player.mMode == Mode::FLYING && dy < -8.0f));		// His tails are above him
				if (!attacks || (thief.mRole == Role::SPIKY && fromAbove && player.mSpeedY > 0.0f))
				{
					if (player.mSafe == 0 && mGadgets[(int)ringbank::Gadget::SHIELD] > 0 && mShieldTicks == 0)
					{
						// The bubble takes it
						mShieldTicks = 1980 - mGadgets[(int)ringbank::Gadget::SHIELD] * 240;
						player.mSafe = 60;
						player.mSpeedX = (player.mX < thief.mX) ? -2.0f : 2.0f;
						playSound(SFX_BOUNCE);
						addNote(player.mX, player.mY - 24.0f, "PLOP!", rgb(0x90d8ff));
						return;
					}
					if (player.mSafe == 0)
					{
						hurt(thief.mX);
						return;
					}
					continue;
				}

				// Bounces off, as in the game
				if (!player.mOnGround && player.mMode == Mode::BALL)
				{
					if (thief.mRole == Role::BOSS)
					{
						player.mSpeedX = -player.mSpeedX;
						player.mSpeedY = -player.mSpeedY;
					}
					else if (player.mSpeedY < 0.0f)
						player.mSpeedY += 1.0f;
					else if (fromAbove || dy > 0.0f)
						player.mSpeedY = -std::max(player.mSpeedY, 3.6f);
					else
						player.mSpeedY -= 1.0f;
					player.mUsedMove = false;
					player.mDrop = 0;
				}
				else if (thief.mRole == Role::BOSS)
				{
					player.mSpeedX = -player.mSpeedX * 0.6f;
				}

				if (--thief.mHits > 0)
				{
					thief.mFlash = 34;
					playSound(SFX_BOSS_HIT);
					continue;
				}
				pop(thief);
			}
		}

		void VaultDefense::pop(Thief& thief, bool byGadget)
		{
			thief.mState = State::GONE;
			++mPopped;
			if (!byGadget)
				++mPlayer.mCombo;
			static const int COMBOS[4] = { 1, 2, 5, 10 };
			const int points = KINDS[(int)thief.mRole].mPoints * (byGadget ? 1 : COMBOS[std::min(mPlayer.mCombo, 4) - 1]) / (byGadget ? 2 : 1);		// The player gets more for it
			mScore += points;
			addNote(thief.mX, thief.mY - 6.0f, std::to_string(points), (!byGadget && mPlayer.mCombo > 1) ? rgb(0xffe060) : WHITE);
			playSound(SFX_POP);

			const int blasts = (thief.mRole == Role::BOSS) ? 7 : 1;
			for (int k = 0; k < blasts; ++k)
			{
				Blast blast;
				blast.mX = thief.mX + ((k == 0) ? 0.0f : (float)(random(50) - 25));
				blast.mY = thief.mY + ((k == 0) ? 0.0f : (float)(random(44) - 22));
				blast.mTicks = -k * 5;
				mBlasts.push_back(blast);
			}
			Critter critter;
			critter.mX = thief.mX;
			critter.mY = thief.mY;
			critter.mSpeedY = -4.0f;
			critter.mIsFlicky = (random(2) == 0);
			mFreed.push_back(critter);

			// The loot flies back by itself
			for (int k = 0; k < thief.mLoot; ++k)
			{
				LooseRing ring;
				ring.mPosition = Vec2f(thief.mX, thief.mY);
				ring.mSpeed = Vec2f((float)(k * 2 - thief.mLoot + 1) * 0.9f, -3.2f - (float)(k % 2));
				ring.mTicks = -k * 4;
				mLooseRings.push_back(ring);
			}
			thief.mLoot = 0;
			if (byGadget)
			{
				if (random(3) == 0)
					mBank->say("ZAP! My invention! See? I AM a genius!");
			}
			else if (random(4) == 0 || mPlayer.mCombo == 3)
			{
				static const char* const LINES[4] = { "Ha! Take that, me!", "That one cost me 300 rings to build. Sniff.", "Yes! YES! I mean... that was adequate.", "Bad badnik! No oil for you tonight!" };
				mBank->say((mPlayer.mCombo >= 3) ? "Three at once?! So THAT'S how you always do it!" : LINES[random(4)]);
			}
		}

		void VaultDefense::stepWaves()
		{
			const std::string& wave = mWaves[(size_t)mWave];
			if (mSpawned < (int)wave.length())
			{
				if (--mSpawnIn <= 0 || (mSpawned > 0 && mThieves.empty() && mSpawnIn > 25))		// Nobody has to wait for them
				{
					if (mSpawnIn > 25)
					{
						mSpawnIn = 25;
						return;
					}
					const char who = wave[(size_t)mSpawned++];
					spawn((who == 'r') ? Role::RUNNER : (who == 'w') ? Role::WALKER : (who == 'h') ? Role::HOPPER : (who == 'f') ? Role::FLIER : (who == 's') ? Role::SPIKY : Role::BOSS);
					mSpawnIn = SPAWN_TICKS[std::min(mWave, 2)] * std::max(200 - (mHeist - 1) * 7, 90) / 200;
				}
			}
			const bool carriesNone = std::none_of(mThieves.begin(), mThieves.end(), [](const Thief& thief) { return thief.mLoot > 0; });
			if (mRings == 0 && mLooseRings.empty() && carriesNone)
			{
				finish();
				return;
			}
			if (mSpawned >= (int)wave.length() && mThieves.empty() && mLooseRings.empty())
			{
				if (mWave + 1 >= (int)mWaves.size())
				{
					finish();
					return;
				}
				++mWave;
				mSpawned = 0;
				mSpawnIn = BANNER_TICKS;
				mPhaseTicks = 0;
				gearsounds::play(gearsounds::Sound::COUNT);
				mBank->say((mWave == 1) ? "They can FLY?! Oh, right. I gave them wings." : (mWave + 1 == (int)mWaves.size()) ? "The last ones! Hold on! I'd help, but... no." : "Still more of them? How many did I BUILD?!");
			}
		}

		void VaultDefense::finish()
		{
			mSaved = mRings;
			mScore += mSaved * 100 + ((mSaved >= ringbank::HEIST_RINGS) ? 5000 : 0);
			const int vault = mBank->getVault();
			mWasPaid = !mIsAlarm && !ringbank::isHeistOpen(vault);
			mNewBest = (mSaved > 0 && (uint32)mScore > ringbank::get().getVault(vault).mBestScore);
			mPaid = ringbank::payHeist(vault, mSaved, (uint32)mScore, mIsAlarm);
			RMX_LOG_INFO("Vault Defense: vault " << vault << ", heist " << mHeist << (mIsAlarm ? " (alarm)" : "") << ", " << mSaved << " rings saved, " << mPopped << " popped, score " << mScore << ", " << mPaid << " rings paid");
			mPhase = Phase::OVER;
			mPhaseTicks = 0;
			mBank->say((mSaved == 0) ? "ALL GONE! ...Good thing that was only the top layer." : (mSaved >= ringbank::HEIST_RINGS) ? "Not ONE missing! But next time, they'll be better..." :
					   (mSaved * 2 >= ringbank::HEIST_RINGS) ? "Most are still here. They'll be back, and BETTER!" : "That's all that's left? My piggy bank did better!");
			gearsounds::play((mSaved == 0) ? gearsounds::Sound::LOSE : gearsounds::Sound::WIN);
		}

		void VaultDefense::stepThings()
		{
			for (LooseRing& ring : mLooseRings)
			{
				if (++ring.mTicks <= 0)
					continue;
				if (ring.mTicks < 24)
				{
					ring.mSpeed.y += 0.2f;
				}
				else
				{
					const Vec2f way = Vec2f(CAPSULE_X, CAPSULE_TOP) - ring.mPosition;
					const float distance = std::sqrt(way.x * way.x + way.y * way.y);
					const float speed = std::min(2.0f + (float)(ring.mTicks - 24) * 0.25f, 9.0f);
					if (distance <= speed + 2.0f)
					{
						ring.mTicks = 10000;
						if (mPhase == Phase::PLAYING)
							mRings = std::min(mRings + 1, (int)ringbank::HEIST_RINGS);
						playSound(SFX_RING);
						continue;
					}
					ring.mSpeed = way * (speed / distance);
				}
				ring.mPosition += ring.mSpeed;
				ring.mPosition.y = std::min(ring.mPosition.y, FLOOR - 8.0f);
			}
			mLooseRings.erase(std::remove_if(mLooseRings.begin(), mLooseRings.end(), [](const LooseRing& ring) { return ring.mTicks >= 10000; }), mLooseRings.end());

			for (Critter& critter : mFreed)
			{
				critter.mX += critter.mSpeedX;
				critter.mY += critter.mSpeedY;
				critter.mSpeedY += (critter.mLanded && critter.mIsFlicky) ? 0.09375f : GRAVITY;
				if (critter.mY >= FLOOR - 12.0f && critter.mSpeedY > 0.0f)
				{
					critter.mY = FLOOR - 12.0f;
					if (!critter.mLanded)
						critter.mSpeedX = ((critter.mX < CAPSULE_X) ? -1.0f : 1.0f) * (critter.mIsFlicky ? 2.4f : 2.0f);		// The shortest way out
					critter.mLanded = true;
					critter.mSpeedY = critter.mIsFlicky ? -3.0f : -3.5f;
				}
			}
			mFreed.erase(std::remove_if(mFreed.begin(), mFreed.end(), [](const Critter& critter) { return critter.mX < -16.0f || critter.mX > 336.0f; }), mFreed.end());

			for (Note& note : mNotes)
			{
				++note.mTicks;
				note.mY -= (note.mTicks < 24) ? 0.8f : 0.0f;
			}
			mNotes.erase(std::remove_if(mNotes.begin(), mNotes.end(), [](const Note& note) { return note.mTicks > 48; }), mNotes.end());
			for (Blast& blast : mBlasts)
				++blast.mTicks;
			mBlasts.erase(std::remove_if(mBlasts.begin(), mBlasts.end(), [](const Blast& blast) { return blast.mTicks >= 24; }), mBlasts.end());
		}

		void VaultDefense::addNote(float x, float y, const std::string& text, uint32 color)
		{
			Note note;
			note.mX = x;
			note.mY = std::max(y, 48.0f);
			note.mText = text;
			note.mColor = color;
			mNotes.push_back(note);
		}


		// ----- Pictures -----

		void VaultDefense::draw(Canvas& canvas, const Recti& room)
		{
			if (nullptr == mBank)
				return;
			mBank->setMotion(mTick / 3, (int)std::floor(mBeltMotion), roundToInt(getLiftY()) - 26);
			mBank->drawRoom(canvas, room);
			mBank->drawRobotnik(canvas, Recti(205, room.y + 4, 115, room.height - 6));
			mBank->drawTank(canvas, Recti(115, room.y + 4, 90, room.height - 6));

			canvas.setClip(Recti(0, room.y + 1, Canvas::WIDTH, room.height - 1));
			if (getOilReach() > 0.0f)
			{
				// A flat puddle with a bit of shine
				const int reach = roundToInt(getOilReach());
				for (int x = -reach; x <= reach; ++x)
				{
					// It drips over the edge here and there
					const float depth = std::sqrt(std::max(1.0f - (float)(x * x) / (float)(reach * reach), 0.0f));
					const int top = 1 - roundToInt(depth * 3.0f);
					const int bottom = 1 + roundToInt(depth * (5.0f + std::sin((float)x * 0.45f) * 2.0f + std::sin((float)x * 0.17f + (float)mTick * 0.02f) * 2.0f));
					for (int y = top; y <= bottom; ++y)
					{
						const bool shines = ((y == top + 1 && ((x + 400) % 23) < 9) || (y == top + 3 && ((x + 407) % 31) < 5));
						canvas.blend((int)CAPSULE_X + x, (int)FLOOR + y, shines ? rgb(0xc8a0fc) : (y == top || y == bottom) ? rgb(0x6c48b4) : rgb(0x241848), 255);
					}
				}
			}
			for (const Critter& critter : mFreed)
			{
				const SpriteFrame& frame = mCritters[critter.mIsFlicky ? 1 : 0][critter.mLanded ? ((mTick / 4) % 2) : 2];
				drawSprite(canvas, frame, roundToInt(critter.mX), roundToInt(critter.mY), critter.mSpeedX > 0.0f);
			}
			for (const Thief& thief : mThieves)
				drawThief(canvas, thief);
			drawPlayer(canvas);
			if (mGadgets[(int)ringbank::Gadget::SHIELD] > 0 && mShieldTicks == 0 && mPlayer.mMode != Mode::HURT)
			{
				const float radius = 23.0f + std::sin((float)mTick * 0.1f);
				for (int y = -25; y <= 25; ++y)
				{
					for (int x = -25; x <= 25; ++x)
					{
						const float distance = std::sqrt((float)(x * x + y * y));
						if (distance > radius)
							continue;
						const bool edge = (distance > radius - 1.5f);
						const bool shines = (!edge && distance > radius - 6.0f && distance < radius - 3.5f && x < -4 && y < -4);
						if (edge || shines || ((x + y + mTick / 4) & 7) == 0)
							canvas.blend(roundToInt(mPlayer.mX) + x, roundToInt(mPlayer.mY) + y, shines ? WHITE : rgb(0x78c8fc), edge ? 200 : shines ? 220 : 60);
					}
				}
			}
			if (mGadgets[(int)ringbank::Gadget::ZAPPER] > 0)
			{
				const int y = roundToInt(ZAPPER.y + std::sin((float)mTick * 0.05f) * 2.0f);
				canvas.drawIcon(Icon::GADGET_ZAPPER, (int)ZAPPER.x - 8, y - 8);
				if (mZapperTicks < 60 && ((mTick / 5) & 1) == 0)
					canvas.drawDisc(ZAPPER.x + 0.5f, (float)y + 7.0f, 2.5f, rgb(0xb4fcfc));
				if (mZapTicks > 0)
				{
					Vec2f from = mZapFrom;
					for (int k = 1; k <= 6; ++k)
					{
						Vec2f to = mZapFrom + (mZapTo - mZapFrom) * ((float)k / 6.0f);
						if (k < 6)
							to += Vec2f((float)((mTick * 7 + k * 5) % 11 - 5), (float)((mTick * 5 + k * 7) % 9 - 4));
						canvas.drawLine(from, to, 2.0f, rgb(0x2490fc), 170);
						canvas.drawLine(from, to, 0.8f, rgb(0xd8fcfc));
						from = to;
					}
				}
			}
			if (mGadgets[(int)ringbank::Gadget::FLICKY] > 0)
				drawSprite(canvas, mCritters[1][(mTick / ((mBirdTicks > 0) ? 8 : 4)) % 2], roundToInt(mBird.x), roundToInt(mBird.y), mBirdToRight);
			if (std::fabs(mWind) > 0.05f)
			{
				// Streaks of wind
				for (int k = 0; k < 9; ++k)
				{
					const int length = 14 + (k * 7) % 18;
					const int way = (mTick * (6 + k % 4) + k * 97) % (Canvas::WIDTH + 60) - 30;
					const int x = (mWind > 0.0f) ? way : (Canvas::WIDTH - way);
					canvas.fill(Recti(x, room.y + 26 + (k * 37) % 106, length, 1), rgb(0xd8e4fc));
				}
			}
			const Recti everywhere(0, room.y + 1, Canvas::WIDTH, room.height - 1);
			for (const LooseRing& ring : mLooseRings)
			{
				if (ring.mTicks > 0)
					mBank->drawRing(canvas, roundToInt(ring.mPosition.x) - 8, roundToInt(ring.mPosition.y) - 8, (mTick / 3) & 7, everywhere);
			}
			for (const Blast& blast : mBlasts)
			{
				if (blast.mTicks < 0)
					continue;
				const Bitmap& bitmap = mBank->getExplosion(std::min(blast.mTicks / 4, 5));
				drawSprite(canvas, bitmap, roundToInt(blast.mX) - bitmap.getWidth() / 2, roundToInt(blast.mY) - bitmap.getHeight() / 2);
			}
			for (const Note& note : mNotes)
				canvas.drawLabel(Recti(clamp(roundToInt(note.mX) - 24, 0, Canvas::WIDTH - 48), roundToInt(note.mY) - 5, 48, 10), note.mText, note.mColor);

			// What's going on, right in the middle
			std::string text;
			uint32 color = rgb(0xffe060);
			if (mPaused)
				text = "PAUSE";
			else if (mPhase == Phase::LOADING)
				text = (mPhaseTicks < LOADING_TICKS / 2) ? (((mPhaseTicks / 12) % 4 == 3) ? "" : "ALARM! ROBBERY!") : (getVaultTheme(mBank->getVault()).mName + std::string(" - Heist ") + std::to_string(mHeist));
			else if (mPhase == Phase::PLAYING && mPhaseTicks < BANNER_TICKS - 8)
				text = (mWave + 1 == (int)mWaves.size()) ? "LAST WAVE!" : ("WAVE " + std::to_string(mWave + 1));
			else if (mPhase == Phase::OVER && mPhaseTicks > 20)
				text = (mSaved == 0) ? "CLEANED OUT!" : (mSaved >= ringbank::HEIST_RINGS) ? "PERFECT!" : "VAULT SAFE!";
			if (mPhase == Phase::LOADING && !mPaused && mPhaseTicks < LOADING_TICKS / 2)
				color = rgb(0xff6050);
			if (!text.empty())
			{
				const int y = room.y + 62;
				for (int row = 0; row < 22; ++row)
				{
					const uint32 back = (row == 0 || row == 21) ? mix(rgb(0x000000), color, 170) : rgb(0x04060c);
					for (int x = 0; x < Canvas::WIDTH; ++x)
						canvas.blend(x, y + row, back, (row == 0 || row == 21) ? 255 : 170);
				}
				canvas.drawLabel(Recti(0, y, Canvas::WIDTH, 22), text, color);
			}
			canvas.resetClip();
			if (mPhase == Phase::RESULT)
				drawResult(canvas, room);
		}

		void VaultDefense::drawThief(Canvas& canvas, const Thief& thief) const
		{
			const BadnikPicture& picture = getPicture(thief);
			const bool flies = (thief.mRole == Role::FLIER || thief.mRole == Role::BOSS);
			const int frame = (thief.mRole == Role::HOPPER) ? ((thief.mSpeedY < 0.0f) ? 1 : 0) : ((mTick / (flies ? 4 : 8)) % 2);
			const Bitmap& first = picture.mFrames[0];
			const Bitmap& bitmap = picture.mFrames[(frame < picture.mPrepared && !picture.mFrames[frame].empty()) ? frame : 0];
			if (first.empty())
				return;
			// They look to the left. Both frames are lined up by their origins
			const Vec2i offset = (&bitmap == &first) ? Vec2i(0, 0) : (picture.mOrigins[0] - picture.mOrigins[1]);
			int x = roundToInt(thief.mX) - first.getWidth() / 2;
			int y = roundToInt(thief.mY) - first.getHeight() / 2;
			if (thief.mState == State::GRABBING)
				x += ((thief.mTicks / 3) & 1) ? 1 : -1;
			else if (!flies && thief.mRole != Role::HOPPER)
				y -= (thief.mTicks / 6) & 1;
			const bool flip = thief.mToRight;
			if (thief.mLoot > 0 || (thief.mState == State::GRABBING && mRings > 0))
			{
				const Vec2i back = mBacks[(int)thief.mRole][(&bitmap == &first) ? 0 : 1] + offset;
				const int backX = x + (flip ? (first.getWidth() - 1 - back.x) : back.x);
				drawLoot(canvas, thief, Vec2i(backX, y + back.y), Vec2i((x + first.getWidth() / 2 + backX) / 2, y + first.getHeight() - 5));
			}
			drawSprite(canvas, bitmap, x + (flip ? (first.getWidth() - offset.x - bitmap.getWidth()) : offset.x), y + offset.y, flip, (thief.mFlash > 0 && (thief.mFlash / 3) % 2 == 0) ? 180 : 0);
			if (mIsChristmas)
			{
				const Vec2i hat = mHats[(int)thief.mRole][(&bitmap == &first) ? 0 : 1] + offset;
				drawHat(canvas, x + (flip ? (first.getWidth() - 1 - hat.x) : hat.x), y + hat.y, flip);
			}

			if (thief.mState == State::COMING && (thief.mX < 6.0f || thief.mX > 314.0f) && ((mTick / 6) & 1) == 0)
				canvas.drawLabel(Recti((thief.mX < 160.0f) ? 4 : 308, clamp(roundToInt(thief.mY) - 6, 50, 150), 8, 12), "!", rgb(0xff6050));
		}

		void VaultDefense::drawLoot(Canvas& canvas, const Thief& thief, const Vec2i& back, const Vec2i& bottom) const
		{
			// On the back, or on a rope below the ones that fly. It's heavy, so it always moves a bit later
			const bool flies = (thief.mRole == Role::FLIER || thief.mRole == Role::BOSS);
			const bool runs = (thief.mState == State::FLEEING);
			Vec2i top;			// The middle of the sack's opening
			if (flies)
			{
				const float angle = std::sin((float)mTick * 0.11f + (float)thief.mSide) * 0.22f + (runs ? (thief.mToRight ? -0.35f : 0.35f) : 0.0f);
				const float length = 26.0f;			// With the rings that look out
				top = Vec2i(bottom.x + roundToInt(std::sin(angle) * length), bottom.y + roundToInt(std::cos(angle) * length));
				for (const int side : { -6, 6 })
					canvas.drawLine(Vec2f((float)bottom.x, (float)bottom.y), Vec2f((float)(top.x + side), (float)top.y + 1.0f), 1.3f, rgb(0xd8b46c));
			}
			else
			{
				const int sway = (thief.mRole == Role::HOPPER) ? roundToInt(clamp(thief.mSpeedY * -0.9f, -3.0f, 4.0f)) : runs ? ((thief.mTicks / 6 + 1) & 1) * 2 : 0;
				top = Vec2i(back.x, back.y - SACK_HEIGHT + 3 + sway);
			}

			// How many are in there already, and the next one on its way
			const Recti everywhere(0, 27, Canvas::WIDTH, 151);
			int inside = thief.mLoot;
			if (thief.mState == State::GRABBING)
			{
				const int loot = getLoot(thief);
				const float progress = saturate((float)thief.mTicks / (float)getGrabTicks()) * ((float)loot + 0.2f);
				inside = std::min((int)progress, loot);
				if (inside < loot)
				{
					const float way = progress - (float)inside;
					const Vec2f from(CAPSULE_X + ((thief.mX < CAPSULE_X) ? -18.0f : 18.0f), flies ? 74.0f : 112.0f);
					const Vec2f to((float)top.x, (float)top.y);
					const Vec2f position = from + (to - from) * way - Vec2f(0.0f, std::sin(way * 3.1415927f) * 16.0f);
					mBank->drawRing(canvas, roundToInt(position.x) - 8, roundToInt(position.y) - 8, (mTick / 3) & 7, everywhere);
				}
			}

			// A second row when there's a lot of them
			static const Vec2i SPOTS[6] = { Vec2i(-5, 0), Vec2i(5, -1), Vec2i(0, -3), Vec2i(-4, -8), Vec2i(4, -9), Vec2i(0, -13) };
			for (int k = std::min(inside, 6) - 1; k >= 0; --k)
				mBank->drawRing(canvas, top.x - 8 + SPOTS[k].x, top.y - 7 + SPOTS[k].y - (runs ? ((thief.mTicks / 6 + k) & 1) : 0), 0, everywhere);
			drawSack(canvas, top.x - SACK_WIDTH / 2, top.y);

			// All that gold...
			if (inside > 0)
			{
				const int glint = (mTick / 4) % 14;
				if (glint < 3)
				{
					const Vec2i& spot = SPOTS[(mTick / 56) % std::min(inside, 6)];
					drawGlint(canvas, top.x + spot.x + 3, top.y + spot.y - 4, (glint == 1) ? 3 : 1);
				}
			}
			if (runs)
			{
				for (int k = 0; k < 3; ++k)
				{
					const int age = (thief.mTicks + k * 9) % 27;
					const int behind = 8 + age;
					if (age < 22)
						drawGlint(canvas, top.x + (thief.mToRight ? -behind : behind), top.y - 3 + (k * 5) % 9 + age / 4, (age < 8) ? 1 : 0);
				}
			}
		}

		void VaultDefense::drawPlayer(Canvas& canvas) const
		{
			const Player& player = mPlayer;
			if (player.mMode != Mode::HURT && player.mSafe > 0 && (player.mSafe / 4) % 2 == 0)
				return;
			const Moves& moves = getMoves(mActor.getCharacter());
			const int x = roundToInt(player.mX);
			const int y = roundToInt(player.mY);
			const bool flip = !player.mToRight;
			const bool cheers = (mPhase == Phase::OVER || mPhase == Phase::RESULT) && mSaved > 0 && player.mOnGround && player.mMode == Mode::NORMAL;
			uint8 frame = moves.mStand;
			switch (player.mMode)
			{
				case Mode::BALL:		frame = moves.mRoll[(mTick / 3) % 4];  break;
				case Mode::CHARGE:		frame = moves.mCharge[(mTick / 2) % 4];  break;
				case Mode::HURT:		frame = moves.mHurt;  break;
				case Mode::GLIDING:		frame = moves.mSpecial[0];  break;
				case Mode::FLYING:		frame = moves.mSpecial[0];  break;
				default:
				{
					if (cheers)
						frame = moves.mCheer[(mTick / 9) % 4];
					else if (!player.mOnGround)
						frame = (mActor.getCharacter() == Character::KNUCKLES) ? moves.mSpecial[1] : moves.mWalk[2];
					else if (player.mDucking)
						frame = moves.mDuck;
					else if (std::fabs(player.mSpeedX) >= TOP_SPEED - 0.4f)
						frame = moves.mRun[(int)(player.mStride * 1.4f) % 4];
					else if (player.mSpeedX != 0.0f)
						frame = moves.mWalk[(int)player.mStride % 8];
					break;
				}
			}
			if (player.mMode == Mode::FLYING)
				mActor.drawTails(canvas, x, y, mTick, true, flip);
			else if (frame == moves.mStand && player.mMode == Mode::NORMAL)
				mActor.drawTails(canvas, x, y, mTick, false, flip);
			mActor.draw(canvas, x, y, frame, flip);
		}

		void VaultDefense::drawResult(Canvas& canvas, const Recti& room) const
		{
			const Recti rect(66, room.y + 16, 188, 118);
			for (int y = 0; y < rect.height; ++y)
				canvas.fill(Recti(rect.x + 4, rect.y + y, rect.width - 8, 1), rgb(0x04060c));
			canvas.drawPanel(rect, GOLD, 24, 10);
			const bool perfect = (mSaved >= ringbank::HEIST_RINGS);
			canvas.drawLabel(Recti(rect.x, rect.y + 6, rect.width, 14), std::string("HEIST ") + std::to_string(mHeist) + ": " + ((mSaved == 0) ? "CLEANED OUT!" : perfect ? "PERFECT!" : (mSaved * 2 >= ringbank::HEIST_RINGS) ? "BEATEN!" : "JUST ABOUT..."), (mSaved == 0) ? rgb(0xff6050) : rgb(0xffe060));
			const std::pair<std::string, std::string> lines[4] =
			{
				{ "Rings saved", std::to_string(mSaved) + " / " + std::to_string((int)ringbank::HEIST_RINGS) },
				{ "Badniks popped", std::to_string(mPopped) },
				{ "Score", formatScore(mScore) },
				{ mNewBest ? "NEW RECORD!" : "Record", formatScore((int)ringbank::get().getVault(mBank->getVault()).mBestScore) }
			};
			for (int k = 0; k < 4; ++k)
			{
				const uint32 color = (k == 3 && mNewBest) ? (((mPhaseTicks / 10) & 1) ? WHITE : rgb(0xffe060)) : rgb(0xd8e4ff);
				const Recti line(rect.x + 14, rect.y + 25 + k * 14, rect.width - 28, 14);
				canvas.drawText(global::mOxyfontSmall, line, lines[k].first, 4, color);
				canvas.drawText(global::mOxyfontSmall, line, lines[k].second, 6, (k == 3 && mNewBest) ? color : WHITE);
			}
			const Recti bonus(rect.x + 8, rect.y + 86, rect.width - 16, 24);
			canvas.fill(bonus, mix(rgb(0x000000), GOLD, (mPaid > 0) ? 90 : 30));
			const std::string text = (mPaid > 0 && mIsAlarm) ? ("Alarm bonus, double: +" + std::to_string(mPaid) + "!") : (mPaid > 0) ? ((mWasPaid ? "+" : "Bonus: +") + std::to_string(mPaid) + (mWasPaid ? " more rings!" : " rings!")) : (mSaved == 0) ? "No bonus. Try again!" : "Today's bonus is paid already";
			canvas.drawText(global::mOxyfontSmall, bonus, text, 5, (mPaid > 0) ? WHITE : rgb(0xc8b078));
		}
	}
}

#endif
