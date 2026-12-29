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
#include "sonic3air/data/N3DSExtraCharacters.h"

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
			const uint8 SFX_SPLASH = 0x39;
			const uint8 SFX_MUSHROOM = 0x87;
			const uint8 SFX_BUMPER = 0xaa;
			const uint8 SFX_CRACK = 0x6c;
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
			const uint8 SFX_BLOW = 0x72;
			const uint8 SFX_FIRE = 0x3e;
			const uint8 SFX_THROW = 0x51;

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
			const int FALLEN_TICKS = 62;			// Someone like Knuckles, after a hit
			const int LOOT = 3;
			const int BOSS_LOOT = 6;
			const int BOSS_HITS = 3;
			const int SAFE_TICKS = 110;
			const int BANNER_TICKS = 80;
			const int LOADING_TICKS = 170;

			const int SPAWN_TICKS[3] = { 105, 88, 80 };
			const int WIND_CALM = 420;
			const int WIND_BLOWS = 210;
			const int BELT_TICKS = 420;
			const float RAIL_Y = 50.0f;
			const int TIDE_LOW = 540;
			const int TIDE_RISES = 150;
			const int TIDE_HIGH = 480;
			const float WATER_TOP = 82.0f;
			const int ICICLE_EVERY = 270;
			const int ICICLE_SHAKES = 60;
			const int BELT_STOPS = 40;

			// The special bosses
			const int FIRE_TICKS = 360;
			const int BOSS_VISITS = 3;

			// The ones that shoot
			const int SHOT_TICKS = 64;				// To the capsule
			const float SHOT_GRAVITY = 0.12f;
			const int NUM_SHOTS = 5;				// Then they've had enough
			const int SPARK_TICKS = 210;
			const int STAR_TICKS = 600;
			const int SUPER_TICKS = 480;
			const int MECHA_WAITS = 46;				// Before he dashes, so everyone can get out of the way
			const int MECHA_RESTS = 70;				// Afterwards
			const uint8 RHINOBOT = 1;
			const uint8 MECHA_SONIC = 39;

			struct PerkText
			{
				const char* mName;
				const char* mFirst;			// Two short lines
				const char* mSecond;
				uint32 mColor;
			};
			const PerkText PERKS[heists::NUM_PERKS] =
			{
				{ "FIRE",	"Burns robbers",	"you bump into",	rgb(0xff6020) },
				{ "MAGNET",	"Pulls rings out",	"of their sacks",	rgb(0xf04060) },
				{ "MEGA",	"Your spin is",		"twice as big",		rgb(0x48a8ff) },
				{ "FLICKY",	"A bird steals",	"rings back",		rgb(0x60b0ff) },
				{ "SHOES",	"Run a lot",		"faster",			rgb(0xff5050) },
				{ "GLASS",	"Takes longer",		"to break in",		rgb(0x90e0ff) },
				{ "SPARE",	"Eight rings go",	"back inside",		rgb(0xffc828) },
				{ "SLOW",	"All robbers",		"get slower",		rgb(0xb080ff) },
				{ "BOOM",	"Badniks blow",		"up others",		rgb(0xffa020) },
				{ "HOLES",	"Sacks hold",		"one ring less",	rgb(0xd8b46c) },
				{ "SPARK",	"Zaps robbers",		"close to you",		rgb(0x60c8ff) },
				{ "BUBBLE",	"Takes a hit, and",	"comes back later",	rgb(0x58a0ff) },
				{ "STARS",	"Invincible when",	"a wave starts",	rgb(0xfff080) },
				{ "SUPER",	"Pop two in one",	"jump: go super",	rgb(0xffd000) },
				{ "1 UP",	"All rings gone?",	"Ten come back",	rgb(0x58e070) },
				{ "EGGMAN",	"A nice one, just",	"once: score x 2",	rgb(0xff4038) }
			};
			// Which of the game's monitors it comes in. For 0, an icon of our own is on the screen
			const uint8 MONITORS[heists::NUM_PERKS] = { 6, 0, 0, 0, 5, 0, 4, 0, 0, 0, 7, 8, 9, 10, 0, 3 };

			struct TwistText
			{
				const char* mName;
				const char* mHint;
			};
			const TwistText TWISTS[heists::NUM_TWISTS] =
			{
				{ "",					"" },
				{ "LIGHTS OUT!",		"Someone cut the power. Watch for red eyes!" },
				{ "MOON GRAVITY!",		"One small jump for you..." },
				{ "TINY ROBBERS!",		"Small, quick, and hard to hit!" },
				{ "GOLDEN ROBBER!",		"Pop the golden one for a jackpot!" },
				{ "SLIPPERY FLOOR!",	"Robotnik mopped the floor. With ice." },
				{ "EVERYBODY HOPS!",	"They had springs for breakfast." },
				{ "DOUBLE TROUBLE!",	"They come in pairs, from both sides!" }
			};

			const uint32 GOLD = rgb(0xffc828);
			const uint32 WHITE = rgb(0xffffff);

			// For the merry robbers. Its bottom middle sits on the head, and the bobble hangs down at the back (they look to the left)
			const int HAT_WIDTH = 14;
			const int HAT_HEIGHT = 9;
			const char* const HAT[HAT_HEIGHT] =
			{
				".....RRRR.....",
				"...RHHRRRRR...",
				"..RHRRRRRRRR..",
				"..RHRRRRRrRRr.",
				"..RRRRRRrr.WWW",
				".WWWWWWWWWWWWW",
				"WWWWWWWWWWWwWw",
				"WWWWWWWWWWWWw.",
				".wwwwwwwwwww.."
			};

			void drawHat(Canvas& canvas, int x, int y, bool flip, int size = 2)
			{
				// As in "drawSprite", the size is in halves
				const int width = HAT_WIDTH * size / 2;
				const int height = HAT_HEIGHT * size / 2;
				const int left = flip ? (x + 6 * size / 2 - width + 1) : (x - 6 * size / 2);
				for (int row = 0; row < height; ++row)
				{
					for (int column = 0; column < width; ++column)
					{
						const char pixel = HAT[row * 2 / size][(flip ? (width - 1 - column) : column) * 2 / size];
						if (pixel != '.')
							canvas.blend(left + column, y - height + 2 * size / 2 + row, (pixel == 'R') ? rgb(0xfc2424) : (pixel == 'H') ? rgb(0xfc7868) : (pixel == 'r') ? rgb(0xa80010) : (pixel == 'W') ? rgb(0xfcfcfc) : rgb(0xa8a8d0), 255);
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

			// For the ones who learned from it. Sits like the hat does
			const char* const HELMET[8] =
			{
				"....KKKKK....",
				"..KKGWWGGKK..",
				".KGWWGGGGGDK.",
				".KGWGGGGGGDK.",
				"KGGGGGGGGGGDK",
				"KYYYYYYYYYYYK",
				"KOOOOOOOOOOOK",
				".KKKKKKKKKKK."
			};
			void drawHelmet(Canvas& canvas, int x, int y, bool flip)
			{
				for (int row = 0; row < 8; ++row)
				{
					for (int column = 0; column < 13; ++column)
					{
						const char pixel = HELMET[row][flip ? (12 - column) : column];
						if (pixel != '.')
							canvas.blend(x - 6 + column, y - 4 + row, (pixel == 'K') ? rgb(0x181828) : (pixel == 'G') ? rgb(0x9098b4) : (pixel == 'W') ? rgb(0xfcfcfc) : (pixel == 'D') ? rgb(0x484868) : (pixel == 'Y') ? rgb(0xfcd800) : rgb(0xb46c00), 255);
					}
				}
			}

			void drawSackAt(Canvas& canvas, int x0, int y0)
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

		int VaultDefense::getVaultLevel() const
		{
			// The heist of the day is the same for everyone
			return (mSetup.mKind == Kind::DAILY) ? 5 : (int)ringbank::get().getVault(mBank->getVault()).mLevel;
		}

		float VaultDefense::getSpeed() const
		{
			const float speed = std::min((1.0f + 0.12f * (float)std::min(mWave, 3)) * (1.0f + 0.04f * (float)(mHeist - 1)), 2.2f);		// Never faster than the player
			return has(heists::Perk::SLOW) ? (speed * 0.8f) : speed;
		}

		float VaultDefense::getTopSpeed() const
		{
			float slower = (mPlayer.mMist > 0) ? 0.5f : 1.0f;
			for (const Thief& thief : mThieves)
				slower *= (thief.mState < State::BEATEN && isBiting(thief)) ? 0.75f : 1.0f;
			return TOP_SPEED * slower * (mPlayer.mInWater ? 0.68f : 1.0f) * (has(heists::Perk::SHOES) ? 1.3f : 1.0f) * ((isStarry() && mIsSuper) ? 1.2f : 1.0f);
		}

		int VaultDefense::getGrabTicks() const
		{
			// A better vault is harder to open, and better robbers are quicker with it
			const int ticks = GRAB_TICKS + std::min((getVaultLevel() - 1) * 4, 60) - std::min(mHeist - 1, 16);
			return has(heists::Perk::GLASS) ? (ticks * 8 / 5) : ticks;
		}

		int VaultDefense::getLoot(const Thief& thief) const
		{
			int loot = (thief.mRole == Role::BOSS || thief.mRole == Role::SPECIAL) ? BOSS_LOOT : (LOOT + std::min((mHeist - 1) / 6, 3));
			if (has(heists::Perk::HOLES))
				--loot;
			if (isTwist(heists::Twist::PAIRS) && thief.mRole != Role::BOSS)
				--loot;
			return std::min(std::max(loot, 1), mRings);
		}

		VaultDefense::Body VaultDefense::getBody(const Thief& thief) const
		{
			static const Body BODIES[6] = { { 1.35f, 13, 11, 100 }, { 0.6f, 14, 12, 100 }, { 0.9f, 11, 12, 100 }, { 1.0f, 13, 11, 100 }, { 0.75f, 14, 13, 200 }, { 0.85f, 22, 24, 1000 } };
			if (thief.mRole == Role::SPECIAL)
			{
				if (mPlan.mBoss == heists::Boss::RHINOBOT)
					return Body { 0.8f, 27, 20, 5000 };
				if (isHero())
					return Body { 1.5f, 11, 18, 5000 };
				if (isMachine())
					return getMachineBody();
				return Body { 0.9f, 15, 20, 5000 };
			}
			Body body = (thief.mRole == Role::SHOOTER) ? Body { 0.9f, 14, 13, 150 } : BODIES[(int)thief.mRole];
			if (thief.mRole != Role::BOSS)
			{
				// Some are quite tall, or wide
				const Bitmap& bitmap = getPicture(thief).mFrames[0];
				body.mHalfWidth = clamp(bitmap.getWidth() / 2 - 6, body.mHalfWidth, 20);
				body.mHalfHeight = clamp(bitmap.getHeight() / 2 - 5, body.mHalfHeight, 24);
			}
			if (thief.mSize == 1)
			{
				body.mSpeed *= 1.25f;
				body.mHalfWidth = body.mHalfWidth * 2 / 3;
				body.mHalfHeight = body.mHalfHeight * 2 / 3;
				body.mPoints *= 2;
			}
			if (thief.mGolden)
			{
				body.mSpeed = 1.5f;
				body.mPoints = 2000;
			}
			return body;
		}

		bool VaultDefense::isFlying(const Thief& thief) const
		{
			return ((thief.mRole == Role::FLIER && getCostumeOf(thief).mWay != Way::FLOOR) || thief.mRole == Role::BOSS || getCostumeOf(thief).mFloats || getCostumeOf(thief).mWay == Way::WALL || (thief.mRole == Role::SPECIAL && (mPlan.mBoss == heists::Boss::MECHA_SONIC || isMachine())));
		}

		float VaultDefense::getHalf(const Thief& thief) const
		{
			if (thief.mRole == Role::SPECIAL && isHero())
				return 19.0f;
			if (thief.mRole == Role::SPECIAL && isMachine())
				return 24.0f;
			return (float)getPicture(thief).mFrames[0].getHeight() * 0.25f * (float)thief.mSize;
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
			if (theme.mGimmick == Gimmick::LIFT && !isRacing())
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
				case Gimmick::WATER:
				{
					const int tick = mGimmickTicks % (TIDE_LOW + TIDE_HIGH + TIDE_RISES * 2);
					const float part = (tick < TIDE_LOW) ? 0.0f : std::min(std::min((float)(tick - TIDE_LOW) / (float)TIDE_RISES, (float)(TIDE_LOW + TIDE_HIGH + TIDE_RISES * 2 - tick) / (float)TIDE_RISES), 1.0f);
					mWater = (part <= 0.0f) ? 0.0f : (180.0f + (WATER_TOP - 180.0f) * part + std::sin((float)mGimmickTicks * 0.05f) * 1.5f);
					if (tick == TIDE_LOW && mPhase == Phase::PLAYING)
					{
						mBank->say((random(2) == 0) ? "The tide! Take a deep breath! Rings don't need to." : "Water! Who left the tap on?!");
						playSound(SFX_SPLASH);
					}
					break;
				}
				case Gimmick::ICICLES:
					stepIcicle();
					break;
				default:
					break;
			}
		}

		bool VaultDefense::isIcy() const
		{
			return isTwist(heists::Twist::ICE) || getVaultTheme(mBank->getVault()).mGimmick == Gimmick::ICICLES;
		}

		void VaultDefense::stepIcicle()
		{
			if (mPhase != Phase::PLAYING)
			{
				mIcicle = Vec2f();
				mIcicleTicks = ICICLE_EVERY / 2;
				return;
			}
			if (mIcicle.x <= 0.0f)
			{
				if (--mIcicleTicks > 0)
					return;
				// Often right above someone
				mIcicle = Vec2f((float)(24 + random(272)), 42.0f);
				if (random(3) == 0)
					mIcicle.x = clamp(mPlayer.mX, 24.0f, 296.0f);
				else if (!mThieves.empty() && random(2) == 0)
					mIcicle.x = clamp(mThieves[(size_t)random((int)mThieves.size())].mX, 24.0f, 296.0f);
				mIcicleTicks = ICICLE_SHAKES;
				mIcicleSpeed = 0.0f;
				return;
			}
			if (mIcicleTicks > 0)
			{
				if (--mIcicleTicks == 0)
					playSound(SFX_CRACK);
				return;
			}
			mIcicleSpeed = std::min(mIcicleSpeed + 0.22f, 6.0f);
			mIcicle.y += mIcicleSpeed;
			bool shatters = (mIcicle.y > FLOOR - 14.0f);
			for (Thief& thief : mThieves)
			{
				const Body body = getBody(thief);
				if (!shatters && thief.mState < State::BEATEN && thief.mFlash == 0 && std::fabs(thief.mX - mIcicle.x) < (float)body.mHalfWidth + 6.0f && std::fabs(thief.mY - mIcicle.y) < (float)body.mHalfHeight + 12.0f)
				{
					addNote(thief.mX, thief.mY - 30.0f, "FROZEN!", rgb(0xb4d8fc));
					hit(thief, true);
					shatters = true;
				}
			}
			if (!shatters && mPlayer.mMode != Mode::HURT && std::fabs(mPlayer.mX - mIcicle.x) < 14.0f && std::fabs(mPlayer.mY - mIcicle.y) < getRadius() + 12.0f)
			{
				shatters = true;
				if (mPlayer.mSafe == 0 && !isStarry() && !shieldHolds(mIcicle.x))
					hurt(mIcicle.x);
			}
			if (shatters)
			{
				for (int k = 0; k < 4; ++k)
				{
					Blast blast;
					blast.mX = mIcicle.x + (float)(k * 9 - 13);
					blast.mY = mIcicle.y + 8.0f + (float)((k * 7) % 11 - 5);
					blast.mIsIce = true;
					blast.mSpeed = Vec2f((float)k * 1.2f - 1.8f, (k == 1 || k == 2) ? -2.8f : -1.9f);
					mBlasts.push_back(blast);
				}
				playSound(SFX_CRACK);
				mIcicle = Vec2f();
				mIcicleTicks = std::max(ICICLE_EVERY - mHeist * 4, 150) + random(90);
			}
		}

		void VaultDefense::stepGimmickOfPlayer()
		{
			Player& player = mPlayer;
			const int vault = mBank->getVault();
			const Gimmick gimmick = getVaultTheme(vault).mGimmick;
			for (int& ticks : mThingTicks)
				ticks = std::max(ticks - 1, 0);

			// In and out of the water
			const bool inWater = isUnderWater(player.mY);
			if (inWater != player.mInWater)
			{
				player.mInWater = inWater;
				if (!player.mOnGround)
				{
					player.mSpeedY = inWater ? (player.mSpeedY * 0.4f) : std::max(player.mSpeedY * 1.6f, -6.0f);
					playSound(SFX_SPLASH);
				}
			}
			if (gimmick != Gimmick::MUSHROOMS && gimmick != Gimmick::BUMPERS)
				return;
			const Vec2i* things = getVaultThings(vault);
			for (int k = 0; k < NUM_VAULT_THINGS; ++k)
			{
				if (things[k].x == 0)
					continue;
				const Vec2f thing((float)things[k].x, 26.0f + (float)things[k].y);
				if (gimmick == Gimmick::MUSHROOMS)
				{
					// Everyone who comes down on one. The robbers just walk into it, that's enough
					if (!player.mOnGround && player.mSpeedY > 0.0f && player.mMode != Mode::HURT && std::fabs(player.mX - thing.x) < 30.0f && player.mY + getRadius() > thing.y - 20.0f && player.mY < thing.y - 6.0f)
					{
						setMode(Mode::BALL);
						player.mSpeedY = isTwist(heists::Twist::MOON) ? -5.4f : -7.3f;
						player.mUsedMove = false;
						player.mBounced = true;
						player.mDrop = 0;
						mThingTicks[k] = 12;
						playSound(SFX_MUSHROOM);
					}
					for (Thief& thief : mThieves)
					{
						if (thief.mState >= State::BEATEN || thief.mState == State::GRABBING || thief.mState == State::SHOOTING || thief.mRole == Role::SPECIAL || isFlying(thief) || !thief.mOnFloor || thief.mSpeedY < 0.0f || std::fabs(thief.mX - thing.x) > 9.0f)
							continue;
						thief.mSpeedY = -4.4f;
						thief.mOnFloor = false;
						mThingTicks[k] = 12;
					}
					continue;
				}
				const Vec2f way(player.mX - thing.x, player.mY - thing.y);
				const float distance = std::sqrt(way.x * way.x + way.y * way.y);
				if (distance < 16.0f + std::min(getRadius(), 14.0f) && player.mMode != Mode::HURT && mThingTicks[k] < 8)
				{
					const Vec2f direction = (distance < 0.5f) ? Vec2f(0.0f, -1.0f) : (way * (1.0f / distance));
					setMode(Mode::BALL);
					player.mOnGround = false;
					player.mSpeedX = direction.x * 5.2f;
					player.mSpeedY = direction.y * 5.6f;
					player.mUsedMove = false;
					player.mBounced = true;
					player.mDrop = 0;
					mThingTicks[k] = 14;
					playSound(SFX_BUMPER);
					if (mThingPoints < 30 && mPhase == Phase::PLAYING)			// It's not a pinball table. Well, a bit
					{
						++mThingPoints;
						mScore += 10;
						addNote(thing.x, thing.y - 18.0f, "10", WHITE);
					}
				}
			}
		}

		void VaultDefense::drawThings(Canvas& canvas) const
		{
			const int vault = mBank->getVault();
			const Gimmick gimmick = getVaultTheme(vault).mGimmick;
			const Vec2i* things = getVaultThings(vault);
			for (int k = 0; k < NUM_VAULT_THINGS; ++k)
			{
				const int frame = (gimmick == Gimmick::ICICLES) ? 1 : (mThingTicks[k] > 6) ? 1 : 0;
				if (things[k].x != 0 && !mThings[frame].mBitmap.empty())
					drawSprite(canvas, mThings[frame], things[k].x, 26 + things[k].y - ((gimmick == Gimmick::MUSHROOMS) ? 1 : 0));
			}
			if (gimmick == Gimmick::ICICLES && mIcicle.x > 0.0f && !mThings[0].mBitmap.empty())
				drawSprite(canvas, mThings[0], roundToInt(mIcicle.x) + ((mIcicleTicks > 0) ? ((mTick / 2) % 2) : 0), roundToInt(mIcicle.y));
		}

		void VaultDefense::drawWater(Canvas& canvas, const Recti& room) const
		{
			if (mWater <= 0.0f)
				return;
			const int bottom = room.y + room.height;
			for (int y = std::max((int)mWater - 2, room.y + 1); y < bottom; ++y)
			{
				uint32* pixel = &canvas.access(0, y);
				if (y > (int)mWater + 3)
				{
					// Quick enough for the whole room: three quarters of the color, and blue
					const uint32 blue = rgb(0x000c34) & 0x00ffffff;
					for (int x = 0; x < Canvas::WIDTH; ++x)
						pixel[x] = 0xff000000 | (((pixel[x] >> 1 & 0x7f7f7f) + (pixel[x] >> 2 & 0x3f3f3f)) + blue);
					continue;
				}
				for (int x = 0; x < Canvas::WIDTH; ++x)
				{
					const int surface = roundToInt(mWater + std::sin((float)(x + mTick) * 0.11f) * 1.4f);
					if (y == surface)
						canvas.blend(x, y, rgb(0xd8fcfc), 230);
					else if (y > surface)
						canvas.blend(x, y, (y == surface + 1) ? rgb(0x48b4fc) : rgb(0x0030d0), (y == surface + 1) ? 190 : 64);
				}
			}
		}

		void VaultDefense::start(BankMachine& bank, uint8 characters, const Setup& setup)
		{
			mBank = &bank;
			mSetup = setup;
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
				mDate = (uint32)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
				mActor.set((characters == 2) ? Character::TAILS : (characters == 3 || characters == 4) ? Character::KNUCKLES : Character::SONIC, true, (characters >= 2 && characters <= 4) ? std::string() : extrachars::getLastKey());
				mPreparedCritters = 0;
				mRandom = mDate ^ (uint32)(svcGetSystemTick() >> 8);
			}
			restart();
		}

		void VaultDefense::again()
		{
			// Beaten robbers don't come back for a while, but there are always others
			if (mSetup.mKind != Kind::DAILY)
				mSetup = Setup();
			restart();
		}

		void VaultDefense::restart()
		{
			const uint32 seed = mRandom ^ (uint32)(svcGetSystemTick() >> 8);
			const int heist = (int)ringbank::get().getVault(mBank->getVault()).mHeist;
			mPlan = (mSetup.mKind == Kind::DAILY) ? heists::makeDailyPlan(mDate) : (mSetup.mKind == Kind::RAID && mSetup.mHasCrew) ? raids::makePlan(mSetup.mCrew, heist, seed) : (mSetup.mKind == Kind::RAID) ? heists::makeRaidPlan(mSetup.mSquad, heist, seed) : heists::makePlan(heist, seed, mLastTwist);
			if (mPlan.mTwist != heists::Twist::NONE && mSetup.mKind != Kind::DAILY)
				mLastTwist = mPlan.mTwist;
			mHeist = mPlan.mHeist;
			mSpawns = heists::Random(mPlan.mSeed + 1);
			mLastSides = 0;
			{
				// Someone else each time, from all zones. A raid brings those that were sent
				static const char KINDS[(int)Role::_NUM + 1] = "rwhfsBXt";
				for (int k = 0; k < (int)Role::_NUM; ++k)
				{
					int badniks[heists::NUM_VARIANTS];
					heists::getBadniks(KINDS[k], mPlan.mSeed, badniks);
					for (int variant = 0; variant < heists::NUM_VARIANTS; ++variant)
					{
						if (k == (int)Role::BOSS || k == (int)Role::SPECIAL)
							mPictures[k][variant].set((k == (int)Role::BOSS && variant == 0) ? badniks[0] : -1);
						else
						{
							int badnik = (mSetup.mKind == Kind::RAID && k < (int)Role::BOSS) ? heists::getBadnik(KINDS[k], mDate) : badniks[variant];
							if (mSetup.mKind == Kind::RAID && mSetup.mHasCrew)
							{
								if (raids::getKind(mSetup.mCrew.mBadniks[variant]) == KINDS[k])
									badnik = mSetup.mCrew.mBadniks[variant];
								else if (k != (int)Role::RUNNER || mPlan.mTwist != heists::Twist::GOLDEN)		// The golden one can be anybody
									badnik = -1;
							}
							mPictures[k][variant].set(badnik, getCostume(badnik).mOnlyBody);
						}
						mExtras[k][variant].clear();
					}
				}
			}
			mPictures[(int)Role::SPECIAL][0].set((mPlan.mBoss == heists::Boss::RHINOBOT) ? RHINOBOT : (mPlan.mBoss == heists::Boss::MECHA_SONIC) ? MECHA_SONIC : -1);
			if (isHero())
				mRival.set((mActor.getCharacter() == Character::KNUCKLES) ? Character::SONIC : Character::KNUCKLES, true);
			else
				mRival.release();

			mPhase = Phase::LOADING;
			mPhaseTicks = 0;
			mLoadingTicks = LOADING_TICKS + ((mPlan.mTwist != heists::Twist::NONE || mPlan.mBoss != heists::Boss::EGG_ROBO) ? LOADING_TICKS / 2 : 0);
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
			mShots.clear();
			mFreed.clear();
			mNotes.clear();
			mBlasts.clear();
			mRings = ringbank::HEIST_RINGS;
			for (int k = 0; k < ringbank::NUM_GADGETS; ++k)
				mGadgets[k] = (mSetup.mKind == Kind::DAILY) ? 0 : ringbank::get().getGadgetLevel((ringbank::Gadget)k);
			mZapperTicks = 300;
			mZapTicks = 0;
			for (int k = 0; k < 2; ++k)
			{
				mBirds[k] = Bird();
				mBirds[k].mPosition = Vec2f(CAPSULE_X, CAPSULE_TOP - 10.0f);
			}
			mShieldTicks = 0;
			mPerks = 0;
			mFireTicks = 0;
			mSparkTicks = SPARK_TICKS;
			mStarTicks = 0;
			mUsedLife = false;
			mSawShooter = false;
			mSawAttack = false;
			mJackpots = 0;
			mBossHits = 1;
			mPanicTicks = 0;
			mGimmickTicks = 0;
			mWind = 0.0f;
			mBelt = 0.0f;
			mWater = 0.0f;
			mIcicle = Vec2f();
			mIcicleTicks = ICICLE_EVERY / 2;
			mThingPoints = 0;
			mPreparedThings = false;
			for (int k = 0; k < 3; ++k)
			{
				mThings[k].mBitmap = Bitmap();
				mThingTicks[k] = 0;
			}
			mWave = 0;
			mSpawned = 0;
			mSpawnIn = BANNER_TICKS;
			mScore = 0;
			mPopped = 0;
			mSaved = 0;
			mChase = Chase();
			mDugFrom = 0.0f;
			startJob();
			mBank->setVault(mRings, ringbank::HEIST_RINGS);
			mBank->say((mSetup.mIsPractice) ? "A drill! Show me what your crew can do! Or better not." : (mSetup.mKind == Kind::RAID) ? "Those aren't mine! Well, they WERE mine. Stop them!" : (mSetup.mKind == Kind::DAILY) ? "Everyone gets robbed today! At least I'm not alone." : "ALARM! My own badniks are robbing me! Do something!");
			mBank->upset(12);
		}

		bool VaultDefense::takeRaidResult(int& outStolen)
		{
			if (mRaidStolen < 0)
				return false;
			outStolen = mRaidStolen;
			mRaidStolen = -1;
			return true;
		}

		void VaultDefense::stop()
		{
			if (mPhase == Phase::OFF)
				return;
			if (mSetup.mKind == Kind::RAID && !mSetup.mIsPractice && mPhase < Phase::OVER)		// Nobody was watching for the rest of it
				mRaidStolen = std::max((int)ringbank::HEIST_RINGS - mRings, 10);
			mPhase = Phase::OFF;
			InputManager::instance().releaseButtons();
			AudioOut::instance().endInterlude();
			Simulation& simulation = Application::instance().getSimulation();
			if (mGameHeld && simulation.getSpeed() <= 0.0f)		// Unless something else started it again
				simulation.setSpeed(mGameSpeed);
			mGameHeld = false;
			mActor.release();
			mRival.release();
			mRunner = std::vector<SpriteFrame>();
			for (auto& pictures : mPictures)
				for (BadnikPicture& picture : pictures)
					picture.set(-1);
			for (auto& extras : mExtras)
				for (std::vector<SpriteFrame>& frames : extras)
					frames = std::vector<SpriteFrame>();
			for (SpriteFrame& monitor : mMonitors)
				monitor.mBitmap = Bitmap();
			for (SpriteFrame& thing : mThings)
				thing.mBitmap = Bitmap();
			for (auto& frames : mCritters)
				for (SpriteFrame& frame : frames)
					frame.mBitmap = Bitmap();
			mThieves = std::vector<Thief>();
			mLooseRings = std::vector<LooseRing>();
			mShots = std::vector<Shot>();
			mFreed = std::vector<Critter>();
			mNotes = std::vector<Note>();
			mBlasts = std::vector<Blast>();
			releaseJobs();
		}

		bool VaultDefense::prepare()
		{
			// One thing each time. The player first, who is there already
			if (mActor.prepare() || mRival.prepare())
				return true;
			for (int index = 0; index < (int)Role::_NUM * heists::NUM_VARIANTS; ++index)
			{
				const int k = index / heists::NUM_VARIANTS;
				const int variant = index % heists::NUM_VARIANTS;
				BadnikPicture& picture = mPictures[k][variant];
				if (!picture.prepare())
					continue;
				const int frame = picture.mPrepared - 1;
				if (frame >= 0 && frame < 2)
				{
					const Bitmap& bitmap = picture.mFrames[frame];
					Vec2i& hat = mHats[k][variant][frame];
					hat = Vec2i(bitmap.getWidth() / 2, 0);
					Vec2i head;
					if (getBadnikHead(picture.mIndex, frame, head))
						hat = picture.mOrigins[frame] + head;
					// The sack sits a bit further back, on whatever is there
					Vec2i& back = mBacks[k][variant][frame];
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
			for (int index = 0; index < (int)Role::_NUM * heists::NUM_VARIANTS; ++index)
			{
				const int badnik = mPictures[index / heists::NUM_VARIANTS][index % heists::NUM_VARIANTS].mIndex;
				std::vector<SpriteFrame>& extras = mExtras[index / heists::NUM_VARIANTS][index % heists::NUM_VARIANTS];
				const Costume& costume = getCostume(badnik);
				if (badnik < 0 || !extras.empty() || costume.getNumFrames() == 0 || index / heists::NUM_VARIANTS == (int)Role::SPECIAL)
					continue;
				extras.resize((size_t)costume.getNumFrames());
				drawBadnikFrames(badnik, costume.mFrames, costume.getNumFrames(), costume.mFramesOfParts, [&extras](int k, Bitmap& bitmap, const Vec2i& origin)
				{
					extras[(size_t)k].mBitmap = std::move(bitmap);
					extras[(size_t)k].mOrigin = origin;
				});
				return true;
			}
			if (prepareMachine() || prepareJobs())
				return true;
			if (!mPreparedThings)
			{
				mPreparedThings = true;
				drawVaultThings(mBank->getVault(), [this](int k, Bitmap& bitmap, const Vec2i& origin)
				{
					mThings[k].mBitmap = std::move(bitmap);
					mThings[k].mOrigin = origin;
				});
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
				if (mPhaseTicks >= LOADING_TICKS)
					return (mPlan.mTwist != heists::Twist::NONE) ? TWISTS[(int)mPlan.mTwist].mHint : (mPlan.mBoss == heists::Boss::RHINOBOT) ? "Not from the front! From behind, or on its back." : isHero() ? "He's quick on his feet. Catch him with his hands full!" : (mPlan.mBoss == heists::Boss::HEY_HO) ? "Watch the axe! Get him from above, or right after a swing." : (mPlan.mBoss == heists::Boss::HEAT_ARMS) ? "Break both arms first! Then jump on the hand once it's closed." : (mPlan.mBoss == heists::Boss::DEATH_BALL) ? "Roll into the balls to send them back up. Strike!" : "He glows before he dashes. Jump, then hit him!";
				if (mSetup.mKind == Kind::DAILY)
					return (mPhaseTicks >= LOADING_TICKS / 2) ? "No gadgets, just you. The best score of the day counts!" : "The same robbers for everyone, everywhere, all day!";
				if (mSetup.mKind == Kind::RAID)
					return mSetup.mIsPractice ? std::string("Your own crew, in your own vault. Nothing gets lost!") : (mSetup.mHasCrew && mPhaseTicks < LOADING_TICKS) ? (mSetup.mFrom + ": \"" + raids::getTaunt(mSetup.mCrew.mTaunt) + "\"") : (mSetup.mFrom + " sent them! Each ring you save pays double.");
				if (mPhaseTicks < LOADING_TICKS / 2)
					return "Run and jump! In the air, A again: " + std::string((mActor.getCharacter() == Character::TAILS) ? "fly" : (mActor.getCharacter() == Character::KNUCKLES) ? "glide" : "hold it for a drop dash");
				return "Hold DOWN and tap A for a spin dash. START: pause";
			}
			if (mPhase == Phase::PLAYING && getJob() != heists::Job::NONE && mPhaseTicks < 210)
				return getJobHint();
			if (isRacing() && mChase.mStage == ChaseStage::RUN && mChase.mTicks > 110 && mChase.mTicks < 420)
				return (mChase.mTicks < 260) ? "Jump at the Egg Mobile! Spin into its bombs!" : "Hold DOWN to roll below the bars and through crates.";
			if (mPhase == Phase::CHOICE)
				return "Pick one! LEFT and RIGHT, then A. Or just tap it.";
			return std::string();
		}

		void VaultDefense::update(float seconds, uint32 heldKeys)
		{
			if (mPhase == Phase::OFF)
				return;
			mPressed |= heldKeys & ~mHeld;
			mHeld = heldKeys;
			const bool loading = prepare();
			if ((mPressed & KEY_START) != 0 && (mPhase == Phase::PLAYING || mPhase == Phase::CHASE || mPaused))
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
				if (mPhase == Phase::LOADING && loading && mPhaseTicks >= mLoadingTicks - 1)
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
					if (mPhaseTicks >= mLoadingTicks)
					{
						mPhase = Phase::PLAYING;
						mPhaseTicks = 0;
					}
					break;
				case Phase::PLAYING:
					stepJob();
					stepWaves();
					if (mPhase == Phase::PLAYING && !mBombs.empty())
						pressed = stepCarrying(pressed);
					break;
				case Phase::CHASE:
					stepChase(held, pressed);
					stepThings();
					mBank->setVault(mRings, ringbank::HEIST_RINGS);
					return;
				case Phase::CHOICE:
				{
					const int chosen = clamp(mChosen + ((pressed & KEY_RIGHT) ? 1 : 0) - ((pressed & KEY_LEFT) ? 1 : 0), 0, 2);
					if (chosen != mChosen)
						playSound(SFX_CLICK);
					mChosen = chosen;
					if (mPhaseTicks > 25 && (pressed & (KEY_A | KEY_START)) != 0)
						choosePerk(mChosen);
					held = pressed = 0;
					break;
				}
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
						again();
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
			stepGimmickOfPlayer();
			for (Thief& thief : mThieves)
			{
				if (thief.mState != State::BEATEN || stepBeaten(thief))
					stepThief(thief);
			}
			checkHits();
			checkHazards();
			stepShots();
			if (mPhase == Phase::PLAYING && mStarTicks > 0)
				--mStarTicks;
			if (has(heists::Perk::FIRE) && mFireTicks > 0 && mPhase == Phase::PLAYING && --mFireTicks == 0)
				playSound(SFX_FIRE);
			if (has(heists::Perk::MAGNET) && mTick % 16 == 0)
			{
				for (Thief& thief : mThieves)
				{
					const Vec2f way(thief.mX - mPlayer.mX, thief.mY - mPlayer.mY);
					if (thief.mLoot > 0 && thief.mState == State::FLEEING && way.x * way.x + way.y * way.y < 58.0f * 58.0f)
						spillRings(thief, 1, 0.0f, 3.0f);
				}
			}
			stepGadgets();
			stepThings();
			if (mPanicTicks > 0 && ++mPanicTicks > 200)
				mPanicTicks = 0;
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
			if (direction != 0 && direction != player.mLastWay)
			{
				player.mLastWay = direction;
				++player.mShakes;
				player.mShakeTicks = 45;
			}
			stepMist();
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
				player.mSpeedY = isTwist(heists::Twist::MOON) ? -4.7f : (player.mInWater || player.mMist > 0) ? -4.0f : -JUMP_SPEED;
				player.mBounced = false;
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
				player.mBounced = false;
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
							player.mSpeedX += (float)direction * (braking ? BRAKING : ACCELERATION) * (isIcy() ? (braking ? 0.22f : 0.6f) : has(heists::Perk::SHOES) ? 1.5f : 1.0f);
							player.mToRight = (direction > 0);
							if (!braking && std::fabs(player.mSpeedX) > getTopSpeed())
								player.mSpeedX = std::max(std::fabs(player.mSpeedX) - 0.2f, getTopSpeed()) * (float)direction;
						}
						else
						{
							const float slower = isIcy() ? 0.035f : 0.2f;
							player.mSpeedX = (player.mSpeedX > 0.0f) ? std::max(player.mSpeedX - slower, 0.0f) : std::min(player.mSpeedX + slower, 0.0f);
						}
						if (jumps)
							jump();
					}
				}
			}
			else
			{
				float gravity = getGravity(player.mInWater ? (GRAVITY * 0.45f) : GRAVITY);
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
						player.mSpeedX = clamp(player.mSpeedX + (float)direction * ACCELERATION * 2.0f, -std::max(getTopSpeed(), std::fabs(player.mSpeedX)), std::max(getTopSpeed(), std::fabs(player.mSpeedX)));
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
						if (!holdsJump && player.mSpeedY < -SHORT_JUMP && player.mCombo == 0 && !player.mBounced)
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
				if (player.mY < 26.0f + getRadius())			// The ceiling
					player.mSpeedY = std::max(player.mSpeedY, 0.0f);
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
			mBank->say(LINES[random(isHero() ? 2 : 3)]);		// He didn't build Knuckles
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
			const bool playing = (mPhase == Phase::PLAYING && !mPowerOff);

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
						if (thief.mState >= State::BEATEN || thief.mFlash > 0 || thief.mX < 14.0f || thief.mX > 306.0f)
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
						hit(*best, true);
					}
				}
			}

			if (mGadgets[(int)Gadget::FLICKY] > 0)
				stepBird(mBirds[0], mGadgets[(int)Gadget::FLICKY]);
			if (has(heists::Perk::BIRD))
				stepBird(mBirds[1], 2);

			if (has(heists::Perk::SPARK) && playing)
			{
				mSparkTicks = std::max(mSparkTicks - 1, 0);
				if (mSparkTicks == 0)
				{
					for (Thief& thief : mThieves)
					{
						if (thief.mState >= State::BEATEN || thief.mFlash > 0 || std::fabs(thief.mX - mPlayer.mX) > 74.0f || std::fabs(thief.mY - mPlayer.mY) > 74.0f || thief.mX < 6.0f || thief.mX > 314.0f)
							continue;
						mSparkTicks = SPARK_TICKS;
						mZapTicks = 14;
						mZapFrom = Vec2f(mPlayer.mX, mPlayer.mY);
						mZapTo = Vec2f(thief.mX, thief.mY);
						playSound(SFX_ZAP);
						hit(thief, true);
						break;
					}
				}
			}

			if (getShieldLevel() > 0 && mShieldTicks > 0 && playing && --mShieldTicks == 0)
				playSound(SFX_BUBBLE);
		}


		void VaultDefense::stepBird(Bird& bird, int level)
		{
			bird.mTicks = std::max(bird.mTicks - 1, 0);
			Thief* target = nullptr;
			if (mPhase == Phase::PLAYING && bird.mTicks == 0)
			{
				for (Thief& thief : mThieves)
				{
					if (thief.mState == State::FLEEING && thief.mLoot > 0 && thief.mX > 0.0f && thief.mX < 320.0f && (nullptr == target || std::fabs(thief.mX - bird.mPosition.x) < std::fabs(target->mX - bird.mPosition.x)))
						target = &thief;
				}
			}
			const float phase = (float)mTick * 0.017f + ((&bird == &mBirds[1]) ? 3.1415927f : 0.0f);		// Never both at the same place
			const Vec2f goal = (nullptr != target) ? Vec2f(target->mX, target->mY - 10.0f) : Vec2f(CAPSULE_X + std::sin(phase) * 70.0f, 50.0f + std::sin((float)mTick * 0.05f) * 5.0f);
			const Vec2f way = goal - bird.mPosition;
			const float distance = std::sqrt(way.x * way.x + way.y * way.y);
			const float speed = (nullptr != target) ? (2.6f + (float)level * 0.2f) : 1.6f;
			if (std::fabs(way.x) > 1.0f)
				bird.mToRight = (way.x > 0.0f);
			if (distance > speed)
				bird.mPosition += way * (speed / distance);
			else
				bird.mPosition = goal;
			if (nullptr != target && distance < 12.0f)
			{
				// Got them! The robber gets away with nothing
				bird.mTicks = 720 - level * 90;
				spillRings(*target, target->mLoot, 0.6f, 2.6f);
				addNote(target->mX, target->mY - 20.0f, "TWEET!", rgb(0x90d8ff));
				playSound(SFX_SPILL);
			}
		}

		void VaultDefense::spillRings(Thief& thief, int count, float spread, float up)
		{
			for (int k = 0; k < count; ++k)
			{
				LooseRing ring;
				ring.mPosition = Vec2f(thief.mX, thief.mY - 6.0f);
				ring.mSpeed = Vec2f((float)(k * 2 - count + 1) * spread, -up - (float)(k % 2) * 0.5f);
				ring.mTicks = -k * 4;
				mLooseRings.push_back(ring);
			}
			thief.mLoot -= count;
		}


		// ----- The robbers -----

		void VaultDefense::spawn(const heists::Robber& robber)
		{
			Thief thief;
			switch (robber.mKind)
			{
				case 'w':  thief.mRole = Role::WALKER;  break;
				case 'h':  thief.mRole = Role::HOPPER;  break;
				case 'f':  thief.mRole = Role::FLIER;  break;
				case 's':  thief.mRole = Role::SPIKY;  break;
				case 't':  thief.mRole = Role::SHOOTER;  break;
				case 'B':  thief.mRole = Role::BOSS;  break;
				case 'X':  thief.mRole = Role::SPECIAL;  break;
				case 'G':  thief.mGolden = true;  break;
				default:   break;
			}
			// Not three times in a row from the same side
			thief.mSide = (mSpawns.next(2) == 0) ? -1 : 1;
			if (robber.mTogether)
				thief.mSide = (mLastSides < 0) ? 1 : -1;
			else if (mLastSides * thief.mSide >= 2)
				thief.mSide = -thief.mSide;
			mLastSides = (mLastSides * thief.mSide > 0) ? (mLastSides + thief.mSide) : thief.mSide;
			thief.mToRight = (thief.mSide < 0);
			thief.mX = (thief.mSide < 0) ? -26.0f : 346.0f;
			thief.mGoal = CAPSULE_X + (float)(thief.mSide * (22 + mSpawns.next(10)));
			const int height = mSpawns.next(30);
			const bool highWay = (mSpawns.next(5) < 2);
			const int anyone = mSpawns.next(heists::NUM_VARIANTS);
			const int variant = (robber.mVariant >= 0) ? robber.mVariant : anyone;
			if (thief.mRole != Role::BOSS && thief.mRole != Role::SPECIAL)
				thief.mVariant = variant;
			thief.mHits = 1 + robber.mHelmet;
			thief.mShield = robber.mShield;
			if (thief.mRole == Role::BOSS)
			{
				thief.mHits = BOSS_HITS + std::min((mHeist - 1) / 5, 3);
			}
			else if (thief.mRole == Role::SPECIAL)
			{
				thief.mHits = 5 + std::min(mHeist / 10, 4);
				thief.mVisits = BOSS_VISITS;
				thief.mSize = (mPlan.mBoss == heists::Boss::RHINOBOT) ? 4 : 2;
				if (thief.mSize == 4)
				{
					thief.mX = (thief.mSide < 0) ? -44.0f : 364.0f;
					thief.mGoal = CAPSULE_X + (float)(thief.mSide * 44);
				}
				mBossHits = thief.mHits;
			}
			else if (isTwist(heists::Twist::TINY))
			{
				thief.mSize = 1;
			}

			thief.mAttackIn = 40 + random(80);
			if (thief.mRole != Role::BOSS && thief.mRole != Role::SPECIAL && isFlying(thief))
				thief.mY = (float)(74 + height);
			else if (thief.mRole == Role::BOSS)
				thief.mY = 104.0f;
			else if (thief.mRole == Role::SPECIAL && mPlan.mBoss != heists::Boss::RHINOBOT)
				thief.mY = 74.0f;			// They come through the air
			else
			{
				float ground = FLOOR;
				for (const Platform& platform : getVaultTheme(mBank->getVault()).mPlatforms)
				{
					// Where it goes on outside, some take that way
					const bool leadsHere = (platform.mWidth > 0 && ((thief.mSide < 0) ? (platform.mX <= 0) : (platform.mX + platform.mWidth >= Canvas::WIDTH)));
					if (leadsHere && highWay && thief.mSize < 4)
						ground = 26.0f + (float)platform.mY;
				}
				if (thief.mRole == Role::SHOOTER)
				{
					// They stay at the edge, next to each other
					int others = 0;
					for (const Thief& other : mThieves)
						others += (other.mRole == Role::SHOOTER && other.mSide == thief.mSide) ? 1 : 0;
					thief.mGoal = (thief.mSide < 0) ? (float)(24 + others * 26) : (float)(296 - others * 26);
				}
				thief.mY = ground - getHalf(thief);
			}
			if (getCostumeOf(thief).mWay == Way::WALL)
			{
				// Down from the ceiling, with its flat side to the wall
				const float reach = ((getPicture(thief).mIndex == 20) ? 12.0f : 8.0f) * (float)thief.mSize * 0.5f;
				thief.mX = 0.0f;
				thief.mX = ((thief.mSide < 0) ? reach : (320.0f - reach)) - getOrigin(thief).x;
				thief.mGoal = thief.mX;
				thief.mY = 26.0f - getHalf(thief);
			}
			if (mDugFrom > 0.0f && !isFlying(thief) && getCostumeOf(thief).mWay != Way::WALL)
			{
				// Out of the floor
				const float away = std::fabs(thief.mGoal - CAPSULE_X);
				thief.mSide = (mDugFrom < CAPSULE_X) ? -1 : 1;
				thief.mToRight = (thief.mSide < 0);
				thief.mGoal = CAPSULE_X + (float)thief.mSide * away;
				thief.mX = mDugFrom;
				thief.mY = FLOOR - getHalf(thief);
				thief.mSpeedY = -3.8f;
				thief.mOnFloor = false;
			}
			startTrail(thief);
			mThieves.push_back(thief);
			if (thief.mRole == Role::SPECIAL)
			{
				mPanicTicks = 1;
				mPanicFromLeft = (thief.mSide < 0);
				mBank->say((mPlan.mBoss == heists::Boss::RHINOBOT) ? "Did I feed that one too much? It's HUGE!" : (mPlan.mBoss == heists::Boss::HEY_HO) ? "Hey Ho?! Who let the lumberjack in? RUN!" :
						   (mPlan.mBoss == heists::Boss::HEAT_ARMS) ? "Heat Arms! In MY floor?! I just had it cleaned!" : (mPlan.mBoss == heists::Boss::DEATH_BALL) ? "My bowling machine! Not the vault! NOT THE VAULT!" : !isHero() ? "Mecha Sonic! Stop! I'm your FATHER! Sort of." :
						   (mRival.getCharacter() == Character::SONIC) ? "The hedgehog! I KNEW he was a thief!" : "Knuckles?! I thought we were friends! Again!");
				mBank->upset(30);
				playSound(SFX_CHARGE);
			}
			else if (thief.mRole == Role::BOSS)
			{
				mBank->say("Egg Robo?! Not you, too! You're FIRED!");
				mBank->upset(25);
			}
			else if (thief.mGolden)
			{
				mBank->say("A GOLDEN one! That's worth a fortune! GET IT!");
				playSound(SFX_RING);
			}
			else if (thief.mRole == Role::SHOOTER && !mSawShooter)
			{
				mSawShooter = true;
				mBank->say("That one won't come closer. It SHOOTS! Get it!");
			}
			else if (thief.mShield && random(3) == 0)
			{
				mBank->say("Shields? From behind, or from above! Or REALLY fast!");
			}
			else if (hasSpikesOnTop(thief) && mSpawned <= 2)
			{
				mBank->say("Careful, spikes on top! Roll or spin dash into it!");
			}
		}

		bool VaultDefense::stepBeaten(Thief& thief)
		{
			// Only the heroes: they don't explode, they run for it
			++thief.mTicks;
			if (thief.mTicks < 46)
			{
				thief.mX += (thief.mToRight ? -1.4f : 1.4f) * ((thief.mY < FLOOR - 19.0f || thief.mTicks < 10) ? 1.0f : 0.0f);
				thief.mX = clamp(thief.mX, LEFT_END, RIGHT_END);
				thief.mSpeedY += 0.2f;
				thief.mY = std::min(thief.mY + thief.mSpeedY, FLOOR - 19.0f);
				return false;
			}
			thief.mToRight = (thief.mX > CAPSULE_X);
			thief.mX += thief.mToRight ? 4.5f : -4.5f;
			if (thief.mX < -30.0f || thief.mX > 350.0f)
				thief.mState = State::GONE;
			return false;
		}

		void VaultDefense::stepMechaSonic(Thief& thief, float speed)
		{
			// Three dashes through the room, each with a warning, then he goes for the rings
			++thief.mMoveTicks;
			const auto next = [&thief]()
			{
				++thief.mMove;
				thief.mMoveTicks = 0;
			};
			const int part = thief.mMove % 3;
			if (part == 0)
			{
				// To the side where he is, at the player's height
				const float goalX = thief.mToRight ? 26.0f : 294.0f;
				const float goalY = clamp(mPlayer.mY, 90.0f, FLOOR - 22.0f);
				thief.mX += clamp(goalX - thief.mX, -2.2f, 2.2f);
				thief.mY += clamp(goalY - thief.mY, -1.6f, 1.6f);
				if (std::fabs(goalX - thief.mX) < 2.0f && thief.mMoveTicks >= 30)
				{
					next();
					playSound(SFX_CHARGE);
				}
			}
			else if (part == 1)
			{
				// Now everyone knows where he's going
				if (thief.mMoveTicks >= MECHA_WAITS)
				{
					next();
					playSound(SFX_RELEASE);
				}
			}
			else
			{
				const float goalX = thief.mToRight ? 294.0f : 26.0f;
				const float dash = std::min(4.2f * speed, 6.5f);
				if (std::fabs(goalX - thief.mX) > dash)
				{
					thief.mX += thief.mToRight ? dash : -dash;
					thief.mMoveTicks = 0;
				}
				else if (thief.mMoveTicks >= MECHA_RESTS)
				{
					thief.mToRight = !thief.mToRight;
					next();
				}
			}
		}

		void VaultDefense::stepThief(Thief& thief)
		{
			++thief.mTicks;
			thief.mFlash = std::max(thief.mFlash - 1, 0);
			thief.mClang = std::max(thief.mClang - 1, 0);
			if (thief.mKnock != 0.0f)
			{
				thief.mX = clamp(thief.mX + thief.mKnock, 12.0f, 308.0f);
				if (thief.mOnFloor && thief.mFlash < FALLEN_TICKS - 4)
				{
					thief.mKnock *= 0.8f;
					if (std::fabs(thief.mKnock) < 0.2f)
						thief.mKnock = 0.0f;
				}
			}
			if (thief.mRole == Role::SPECIAL && isMachine() && stepMachine(thief))
				return;
			const Body body = getBody(thief);
			const bool flies = isFlying(thief);
			const bool special = (thief.mRole == Role::SPECIAL);
			const float half = getHalf(thief);
			const bool onRail = (getCostumeOf(thief).mWay == Way::RAIL);
			float speed = body.mSpeed * getSpeed();
			if (!flies && thief.mOnFloor && std::fabs(thief.mX - CAPSULE_X) < getOilReach())
				speed *= 0.92f - 0.07f * (float)mGadgets[(int)ringbank::Gadget::OIL];
			if (isUnderWater(thief.mY))			// They get wet feet
				speed *= 0.7f;
			if (flies)
				thief.mX += (special || onRail) ? 0.0f : (mWind * 0.35f);
			else if (thief.mOnFloor)
				thief.mX += mBelt * 0.4f;
			if (isBiting(thief))
			{
				stepBite(thief);
				return;
			}
			const float factor = stepAttack(thief);
			if (thief.mState == State::GONE)
				return;
			if (factor > 1.0f)
				speed = std::max(std::min(speed * factor, 4.6f), speed);
			else if (factor >= 0.0f)
				speed *= factor;
			const float wave = (thief.mRole == Role::SPECIAL || getCostumeOf(thief).mBadnik < 0) ? 0.75f : getCostumeOf(thief).mWave;
			const float high = (thief.mRole == Role::BOSS) ? 92.0f : special ? 98.0f : 74.0f;
			switch (thief.mState)
			{
				case State::COMING:
				{
					if (special && mPlan.mBoss == heists::Boss::MECHA_SONIC && thief.mMove < 6)
					{
						if (thief.mFlash == 0 || thief.mMove % 3 == 2)
							stepMechaSonic(thief, getSpeed());
						break;
					}
					if (thief.mGolden)
					{
						// Just wants to be seen, and right through
						thief.mGoal = (thief.mSide < 0) ? 360.0f : -40.0f;
					}
					if (factor < 0.0f)			// Already somewhere else
						break;
					const float distance = thief.mGoal - thief.mX;
					if (thief.mFlash == 0)
						thief.mX += clamp(distance, -speed, speed);
					if (thief.mAttack == 0 || factor > 0.0f)
						thief.mToRight = (distance > 0.0f);
					if (thief.mGolden && std::fabs(distance) < 4.0f)
					{
						thief.mState = State::GONE;
						mBank->say("It got away! My beautiful golden badnik!");
						break;
					}
					if (flies)
					{
						// Down to the capsule in waves
						const float goalY = (thief.mRole == Role::BOSS || special) ? 98.0f : 80.0f;
						thief.mY += clamp(goalY - thief.mY, -0.4f, 0.4f) + std::sin((float)thief.mTicks * 0.09f) * wave;
					}
					if (thief.mRole == Role::SHOOTER)
					{
						if (std::fabs(distance) < 1.0f)
						{
							thief.mState = State::SHOOTING;
							thief.mTicks = 0;
						}
						break;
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

				case State::SHOOTING:
				{
					// At the capsule, then at the player, and so on
					const int pause = getShotPause();
					const int shot = thief.mTicks / pause;
					const bool atVault = (shot % 2 == 0);
					thief.mX += clamp(thief.mGoal - thief.mX, -0.6f, 0.6f);
					thief.mToRight = ((atVault ? CAPSULE_X : mPlayer.mX) > thief.mX);
					if (thief.mTicks % pause == pause - 1 && mPhase == Phase::PLAYING)
					{
						if (getCostumeOf(thief).mAttack == Attack::BLOW)
						{
							thief.mMoveTicks = 56;
							playSound(SFX_BLOW);
						}
						else
						{
							shoot(thief, atVault);
						}
					}
					stepGust(thief);
					if (shot >= NUM_SHOTS)
					{
						thief.mState = State::FLEEING;
						thief.mTicks = 0;
						thief.mToRight = (thief.mSide > 0);
					}
					break;
				}

				case State::FLEEING:
				{
					thief.mX += thief.mToRight ? speed : -speed;
					if (flies)
						thief.mY += clamp(high - thief.mY, -0.5f, 0.5f) + std::sin((float)thief.mTicks * 0.09f) * wave;
					const float outside = (thief.mSize == 4) ? 46.0f : (30.0f + (float)thief.mTrail.size());
					if (thief.mX < -outside || thief.mX > 320.0f + outside)
					{
						thief.mState = State::GONE;
						if (thief.mLoot > 0)
						{
							addNote((thief.mX < 0.0f) ? 16.0f : 304.0f, thief.mY - 8.0f, "-" + std::to_string(thief.mLoot), rgb(0xff6050));
							playSound(SFX_CLICK);
							static const char* const LINES[9] = { "He got away! With MY rings! OUR rings, I mean!", "After him! Oh, too late.", "Those were my favorites!", "Why did I make them so good at this?",
																  "No way! I can't believe this!", "NO! My beautiful rings!", "How DARE you!", "You'll pay for this! With interest!", "I'll get you next time! NEXT TIME!" };
							mBank->say(LINES[random(9)]);
							mBank->upset(15);
						}
						if (special && --thief.mVisits > 0 && mRings > 0)
						{
							// Not enough yet
							thief.mLoot = 0;
							thief.mState = State::COMING;
							thief.mTicks = 0;
							thief.mMove = 0;
							thief.mMoveTicks = 0;
							thief.mSide = (thief.mX < 0.0f) ? -1 : 1;
							thief.mToRight = (thief.mSide < 0);
							thief.mGoal = CAPSULE_X + (float)(thief.mSide * ((thief.mSize == 4) ? 44 : 26));
						}
					}
					break;
				}

				default:
					break;
			}

			if (getCostumeOf(thief).mWay == Way::WALL)
			{
				const bool leaves = (thief.mState == State::FLEEING);
				const float goalY = leaves ? -40.0f : (92.0f + std::sin((float)thief.mTicks * 0.025f + (float)thief.mVariant * 2.0f) * 22.0f);
				thief.mX = thief.mGoal;
				thief.mToRight = (thief.mSide < 0);
				if ((thief.mTicks / 8) % 2 == 0 || leaves)			// Bit by bit
					thief.mY += clamp(goalY - thief.mY, -1.3f, 1.3f);
				if (leaves && thief.mY < 26.0f - half)
					thief.mState = State::GONE;
			}
			if (onRail)
				thief.mY = RAIL_Y + 1.0f + half;
			if (!flies && !isClinging(thief))
			{
				const float feet = thief.mY + half;
				// The heroes glide in, and they see it coming when someone jumps at them
				const bool glides = (special && isHero() && thief.mSpeedY >= 0.0f && thief.mState == State::COMING && !thief.mOnFloor && thief.mMove == 0);
				thief.mSpeedY = glides ? 0.9f : std::min(thief.mSpeedY + getGravity(0.2f), 6.0f);
				if (thief.mY < 26.0f + half && thief.mX > 0.0f && thief.mX < 320.0f)		// The ceiling
					thief.mSpeedY = std::max(thief.mSpeedY, 0.0f);
				thief.mY += thief.mSpeedY;
				const float ground = (thief.mSpeedY >= 0.0f) ? findSurface(thief.mX, feet, feet + thief.mSpeedY) : -1.0f;
				thief.mOnFloor = (ground == FLOOR);
				if (ground >= 0.0f)
				{
					thief.mY = ground - half;
					thief.mSpeedY = 0.0f;
					const bool there = (thief.mState == State::GRABBING || (thief.mState == State::COMING && ground == FLOOR && std::fabs(thief.mGoal - thief.mX) < 14.0f));
					const float hop = isTwist(heists::Twist::MOON) ? 0.75f : 1.0f;
					if (special && isHero())
					{
						thief.mMove = 1;			// Landed
						thief.mMoveTicks = std::max(thief.mMoveTicks - 1, 0);
						const bool attacked = (mPlayer.mMode == Mode::BALL || mPlayer.mMode == Mode::GLIDING) && std::fabs(mPlayer.mX - thief.mX) < 58.0f && mPlayer.mY > 90.0f && (mPlayer.mX < thief.mX) == (mPlayer.mSpeedX > 0.0f);
						if (attacked && thief.mMoveTicks == 0 && thief.mState != State::GRABBING && thief.mLoot == 0)
						{
							thief.mSpeedY = -5.2f * hop;
							thief.mMoveTicks = 110;
							playSound(SFX_JUMP);
						}
					}
					else if (there)
					{
					}
					else if (thief.mRole == Role::HOPPER)
					{
						// A Mantis saves its strength for when it counts. The hat is heavy
						const Attack attack = getCostumeOf(thief).mAttack;
						if (thief.mAttack == 0 || attack == Attack::BITE || attack == Attack::NONE)
							thief.mSpeedY = ((attack == Attack::LEAP) ? -2.8f : (attack == Attack::HAT) ? (thief.mLaunched ? -5.4f : -3.0f) : (thief.mTicks & 1) ? -4.6f : -3.6f) * hop;
					}
					else if (thief.mGolden)
						thief.mSpeedY = -3.0f * hop;
					else if (isTwist(heists::Twist::BOUNCY) && !special)
						thief.mSpeedY = -4.2f * hop;
				}
			}
			followTrail(thief);
		}

		void VaultDefense::checkHits()
		{
			if (mPhase != Phase::PLAYING)
				return;
			using heists::Perk;
			Player& player = mPlayer;
			const bool mega = has(Perk::MEGA) && (player.mMode == Mode::BALL || player.mMode == Mode::CHARGE);
			for (Thief& thief : mThieves)
			{
				if (thief.mState >= State::BEATEN || thief.mFlash > 0 || isBiting(thief))
					continue;
				const Body body = getBody(thief);
				const bool special = (thief.mRole == Role::SPECIAL);
				const float reachX = mega ? 20.0f : 9.0f;
				const float reachY = mega ? 24.0f : (player.mMode == Mode::GLIDING) ? 9.0f : (player.mDucking || player.mMode == Mode::BALL || player.mMode == Mode::CHARGE) ? 12.0f : 17.0f;
				const float dx = thief.mX - player.mX;
				const float dy = thief.mY - (player.mDucking ? (player.mY + 7.0f) : mega ? (player.mY - 12.0f) : player.mY);
				if (std::fabs(dx) > (float)body.mHalfWidth + reachX || std::fabs(dy) > (float)body.mHalfHeight + reachY)
					continue;
				if (player.mMode == Mode::HURT)
					continue;
				const bool fromAbove = !player.mOnGround && dy > 6.0f;
				const bool attacks = (player.mMode == Mode::BALL || player.mMode == Mode::CHARGE || player.mMode == Mode::GLIDING || (player.mMode == Mode::FLYING && dy < -8.0f));		// His tails are above him
				const bool dashes = (special && mPlan.mBoss == heists::Boss::MECHA_SONIC && thief.mState == State::COMING && thief.mMove < 6 && thief.mMove % 3 == 2 && thief.mMoveTicks == 0);
				const bool horn = (special && mPlan.mBoss == heists::Boss::RHINOBOT && !fromAbove && (dx < 0.0f) == thief.mToRight && thief.mState != State::GRABBING);
				if (!isStarry() && (!attacks || (((hasSpikesOnTop(thief) && fromAbove && player.mSpeedY > 0.0f) || isPuffed(thief)) && !mega) || dashes || (horn && player.mMode != Mode::CHARGE)))
				{
					if (player.mSafe > 0)
						continue;
					if (has(Perk::FIRE) && mFireTicks == 0)
					{
						mFireTicks = FIRE_TICKS;
						player.mSafe = 50;
						addNote(player.mX, player.mY - 24.0f, "SIZZLE!", rgb(0xffa040));
						playSound(SFX_FIRE);
						hit(thief, true);
						return;
					}
					if (!shieldHolds(thief.mX) && !letsBite(thief))
						hurt(thief.mX);
					return;
				}

				if ((isRock(thief) && thief.mSize < 4) || (thief.mShield && !fromAbove && (dx < 0.0f) == thief.mToRight && thief.mState != State::GRABBING))
				{
					if (mega || isStarry() || (player.mOnGround && std::fabs(player.mSpeedX) >= 5.2f))
					{
						thief.mShield = false;			// Nothing holds that
						addNote(thief.mX, thief.mY - 22.0f, "CRASH!", rgb(0xffe060));
						playSound(SFX_BOSS_HIT);
					}
					else
					{
						if (thief.mClang == 0)
						{
							addNote(thief.mX, thief.mY - 22.0f, "CLANG!", rgb(0xb0b8d8));
							playSound(SFX_BOUNCE);
						}
						thief.mClang = 16;
						if (fromAbove)
							player.mSpeedY = std::min(player.mSpeedY, -4.2f);
						thief.mX += (dx < 0.0f) ? -6.0f : 6.0f;
						player.mSpeedX = (dx < 0.0f) ? 2.6f : -2.6f;
						if (!player.mOnGround)
							player.mSpeedY = std::min(player.mSpeedY, -2.0f);
						continue;
					}
				}

				// Bounces off, as in the game
				const bool heavy = (thief.mRole == Role::BOSS || special || thief.mHits > 1 || (getCostumeOf(thief).mAttack == Attack::HAT && !thief.mLaunched));		// Whoever is still there after it
				if (!player.mOnGround && player.mMode == Mode::BALL)
				{
					if (heavy)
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
				else if (heavy)
				{
					player.mSpeedX = -player.mSpeedX * 0.6f;
				}
				hit(thief, false);
			}
		}

		int VaultDefense::getShieldLevel() const
		{
			return mGadgets[(int)ringbank::Gadget::SHIELD] + (has(heists::Perk::BUBBLE) ? 3 : 0);
		}

		bool VaultDefense::shieldHolds(float fromX)
		{
			if (getShieldLevel() == 0 || mShieldTicks > 0)
				return false;
			mShieldTicks = std::max(1980 - getShieldLevel() * 240, 420);
			mPlayer.mSafe = 60;
			mPlayer.mSpeedX = (mPlayer.mX < fromX) ? -2.0f : 2.0f;
			playSound(SFX_BOUNCE);
			addNote(mPlayer.mX, mPlayer.mY - 24.0f, "PLOP!", rgb(0x90d8ff));
			return true;
		}

		void VaultDefense::shoot(const Thief& thief, bool atVault)
		{
			Shot shot;
			shot.mBadnik = getPicture(thief).mIndex;
			shot.mRole = (uint8)thief.mRole;
			shot.mVariant = (uint8)thief.mVariant;
			const Costume& costume = getCostume(shot.mBadnik);
			if (costume.getNumFrames() > 1)
			{
				shot.mFirst = 1;
				shot.mCount = (uint8)(costume.getNumFrames() - 1);
			}
			shot.mAtVault = atVault;
			shot.mPosition = Vec2f(thief.mX + (thief.mToRight ? 10.0f : -10.0f), (shot.mBadnik == 35) ? (getOrigin(thief).y + 4.0f) : (thief.mY - 6.0f));		// Toxomister's head is on a column
			if (atVault)
			{
				// In a nice arc, right to the glass
				const Vec2f way = Vec2f(CAPSULE_X, 100.0f) - shot.mPosition;
				shot.mSpeed = Vec2f(way.x / (float)SHOT_TICKS, way.y / (float)SHOT_TICKS - SHOT_GRAVITY * (float)SHOT_TICKS * 0.5f);
			}
			else
			{
				const Vec2f way = Vec2f(mPlayer.mX, mPlayer.mY) - shot.mPosition;
				const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
				shot.mSpeed = way * (std::min(1.9f + 0.03f * (float)mHeist, 2.8f) / distance);
			}
			mShots.push_back(shot);
			playSound(SFX_THROW);
		}

		void VaultDefense::stepShots()
		{
			if (mPhase != Phase::PLAYING)
			{
				mShots.clear();
				return;
			}
			const bool attacks = (mPlayer.mMode == Mode::BALL || mPlayer.mMode == Mode::CHARGE || mPlayer.mMode == Mode::GLIDING || isStarry());
			const float reach = (attacks && has(heists::Perk::MEGA)) ? 28.0f : 17.0f;
			for (Shot& shot : mShots)
			{
				++shot.mTicks;
				shot.mSpeed.y += (shot.mAtVault || shot.mKnockedAway) ? SHOT_GRAVITY : shot.mGravity;
				shot.mPosition += shot.mSpeed;
				if (shot.mRolls)
					stepRoll(shot);
				const Vec2f& position = shot.mPosition;
				if (shot.mKnockedAway)
				{
					// Back to where it came from
					for (Thief& thief : mThieves)
					{
						const Body body = getBody(thief);
						if (thief.mState < State::BEATEN && thief.mFlash == 0 && std::fabs(thief.mX - position.x) < (float)body.mHalfWidth + 6.0f && std::fabs(thief.mY - position.y) < (float)body.mHalfHeight + 6.0f)
						{
							addNote(thief.mX, std::max(thief.mY - 30.0f, 38.0f), shot.mRolls ? "STRIKE!" : "RETURNED!", rgb(0xffe060));
							hit(thief, true);
							shot.mTicks = 10000;
							break;
						}
					}
				}
				else if (std::fabs(position.x - mPlayer.mX) < reach + (shot.mRolls ? 6.0f : 0.0f) && std::fabs(position.y - mPlayer.mY) < reach + (shot.mRolls ? 5.0f : 0.0f) + ((getRadius() > 15.0f && !mPlayer.mDucking) ? 6.0f : 0.0f) && mPlayer.mMode != Mode::HURT)
				{
					if (attacks)
					{
						const float away = (shot.mSpeed.x > 0.0f) ? -1.0f : 1.0f;
						shot.mSpeed = shot.mRolls ? getReturn(shot) : Vec2f(away * 4.6f, -2.0f);
						shot.mKnockedAway = true;
						mScore += 50;
						addNote(position.x, position.y - 12.0f, "50", WHITE);
						playSound(SFX_BOUNCE);
					}
					else if (mPlayer.mSafe == 0)
					{
						if (!shieldHolds(position.x))
						{
							if (shot.mBadnik == 35)
							{
								// It doesn't hurt. It just doesn't go away
								if (mPlayer.mMist == 0)
									addNote(mPlayer.mX, mPlayer.mY - 26.0f, "SHAKE IT OFF!", rgb(0xf8d8fc));
								mPlayer.mMist = 330;
								if (random(3) == 0)
									mBank->say("Pfui! Toxomister's gas! Shake it off, or spin!");
							}
							else
							{
								hurt(position.x);
							}
						}
						shot.mTicks = shot.mRolls ? shot.mTicks : 10000;		// That one doesn't stop for anyone
					}
				}
				else if (shot.mAtVault && std::fabs(position.x - CAPSULE_X) < 16.0f && position.y > 60.0f)
				{
					// A ring falls out. Whoever is quick can still catch it
					shot.mTicks = 10000;
					Blast blast;
					blast.mX = position.x;
					blast.mY = position.y;
					mBlasts.push_back(blast);
					mBank->shake(8);
					mBank->upset(6);
					playSound(SFX_BOSS_HIT);
					for (int count = shot.mRolls ? 4 : 1; count > 0 && mRings > 0; --count)
					{
						--mRings;
						LooseRing ring;
						ring.mPosition = position;
						ring.mSpeed = Vec2f((shot.mSpeed.x > 0.0f) ? -1.6f : 1.6f, -2.6f) * (0.7f + 0.3f * (float)count);
						ring.mLost = true;
						mLooseRings.push_back(ring);
						if (random(4) == 0)
							mBank->say("My beautiful glass! Catch that ring!");
					}
				}
				if (position.x < -20.0f || position.x > 340.0f || position.y > FLOOR - 2.0f)
					shot.mTicks = 10000;
			}
			mShots.erase(std::remove_if(mShots.begin(), mShots.end(), [](const Shot& shot) { return shot.mTicks >= 1000; }), mShots.end());
		}

		void VaultDefense::hit(Thief& thief, bool byGadget)
		{
			if (thief.mRole == Role::SPECIAL && isMachine() && !takesHit(thief))
				return;
			if (getCostumeOf(thief).mAttack == Attack::HAT && !thief.mLaunched)
			{
				loseHat(thief);
				return;
			}
			if (--thief.mHits <= 0)
			{
				pop(thief, byGadget);
				return;
			}
			thief.mFlash = 34;
			playSound(SFX_BOSS_HIT);
			if (thief.mRole == Role::SPECIAL && isMachine())
				hitMachine(thief);
			if (thief.mRole == Role::SPECIAL && isHero())
			{
				// As in Hidden Palace: thrown back, flat on the floor, and up again
				thief.mFlash = FALLEN_TICKS;
				thief.mKnock = (mPlayer.mX < thief.mX) ? 2.3f : -2.3f;
				thief.mSpeedY = -3.8f;
				thief.mOnFloor = false;
			}
			if (thief.mRole == Role::SPECIAL)
			{
				if (thief.mLoot > 0)
				{
					// Whoops, there they go
					spillRings(thief, thief.mLoot, 0.9f, 3.2f);
					playSound(SFX_SPILL);
				}
				if (thief.mState == State::GRABBING)
				{
					thief.mState = State::FLEEING;
					thief.mTicks = 0;
				}
			}
			else if (thief.mRole != Role::BOSS)
			{
				addNote(thief.mX, thief.mY - 20.0f, "CLONK!", rgb(0xb0b8d8));
				thief.mX += (mPlayer.mX < thief.mX) ? 5.0f : -5.0f;
			}
		}

		void VaultDefense::pop(Thief& thief, bool byGadget)
		{
			const bool hero = (thief.mRole == Role::SPECIAL && isHero());
			const bool heavy = (thief.mRole == Role::BOSS || thief.mRole == Role::SPECIAL);
			thief.mState = hero ? State::BEATEN : State::GONE;
			thief.mTicks = 0;
			thief.mSpeedY = -3.0f;
			++mPopped;
			if (!byGadget)
				++mPlayer.mCombo;
			static const int COMBOS[4] = { 1, 2, 5, 10 };
			const int points = getBody(thief).mPoints * (has(heists::Perk::EGGMAN) ? 2 : 1) * (byGadget ? 1 : std::min(COMBOS[clamp(mPlayer.mCombo, 1, 4) - 1], (thief.mRole == Role::SPECIAL) ? 2 : 10)) / (byGadget ? 2 : 1);		// The player gets more for it
			mScore += points;
			addNote(thief.mX, thief.mY - 6.0f, thief.mGolden ? std::string("JACKPOT!") : std::to_string(points), (thief.mGolden || (!byGadget && mPlayer.mCombo > 1)) ? rgb(0xffe060) : WHITE);
			playSound(hero ? SFX_BOSS_HIT : SFX_POP);

			const int blasts = hero ? 0 : (thief.mSize == 4) ? 12 : heavy ? 7 : 1;
			for (int k = 0; k < blasts; ++k)
			{
				Blast blast;
				blast.mX = thief.mX + ((k == 0) ? 0.0f : (float)(random(25 * thief.mSize) - 25 * thief.mSize / 2));
				blast.mY = thief.mY + ((k == 0) ? 0.0f : (float)(random(44) - 22));
				blast.mTicks = -k * 5;
				mBlasts.push_back(blast);
			}
			for (int k = (hero ? 0 : (thief.mSize == 4) ? 4 : 1); k > 0; --k)
			{
				Critter critter;
				critter.mX = thief.mX + (float)((k - 1) * 11);
				critter.mY = thief.mY;
				critter.mSpeedY = -4.0f + (float)(k - 1) * 0.5f;
				critter.mIsFlicky = (random(2) == 0);
				mFreed.push_back(critter);
			}
			spillRings(thief, thief.mLoot, 0.9f, 3.2f);		// The loot flies back by itself

			if (thief.mGolden)
			{
				++mJackpots;
				gearsounds::play(gearsounds::Sound::GIFT);
				mBank->say("JACKPOT! That's coming out of... no, INTO my bank!");
			}
			else if (thief.mRole == Role::SPECIAL)
			{
				mBank->say(hero ? "And STAY out! Next time, bring your own rings!" : (mPlan.mBoss == heists::Boss::RHINOBOT) ? "It took me a WEEK to build that! Well done. Sniff." : isMachine() ? "And back to its zone with it! In pieces!" : "My masterpiece! I mean, good riddance!");
				mBank->upset(20);
			}
			else if (byGadget)
			{
				if (random(3) == 0 && mZapTicks > 0)
					mBank->say("ZAP! My invention! See? I AM a genius!");
			}
			else if (random(4) == 0 || mPlayer.mCombo == 3)
			{
				static const char* const LINES[8] = { "Ha! Take that, me!", "That one cost me 300 rings to build. Sniff.", "Yes! YES! I mean... that was adequate.", "Bad badnik! No oil for you tonight!",
													  "Get a load of THIS!", "Ho ho ho ho!", "What a pathetic waste of time! Theirs, I mean.", "Useless hunk of junk! I built it well, though." };
				mBank->say((mPlayer.mCombo >= 3) ? "Three at once?! So THAT'S how you always do it!" : LINES[random(8)]);
			}

			if (!byGadget && mPlayer.mCombo >= 2 && has(heists::Perk::SUPER) && mStarTicks < 60)
			{
				mStarTicks = SUPER_TICKS;
				mIsSuper = true;
				addNote(mPlayer.mX, mPlayer.mY - 28.0f, "SUPER!", rgb(0xffe060));
				playSound(SFX_RELEASE);
				mBank->say("You turned GOLD?! In MY vault?! How much are you worth?");
			}

			if (has(heists::Perk::BOOM) && !hero)
			{
				Blast blast;
				blast.mX = thief.mX + 14.0f;
				blast.mY = thief.mY - 8.0f;
				blast.mTicks = -3;
				mBlasts.push_back(blast);
				blast.mX -= 28.0f;
				blast.mTicks = -6;
				mBlasts.push_back(blast);
				for (Thief& other : mThieves)
				{
					if (&other != &thief && other.mState < State::BEATEN && other.mFlash == 0 && std::fabs(other.mX - thief.mX) < 46.0f && std::fabs(other.mY - thief.mY) < 46.0f)
						hit(other, true);
				}
			}
		}

		void VaultDefense::choosePerk(int index)
		{
			if (mPhase != Phase::CHOICE || index < 0 || index >= 3)
				return;
			mChosen = index;
			const heists::Perk perk = mOffer[index];
			RMX_LOG_INFO("Vault Defense: took " << PERKS[(int)perk].mName);
			applyPerk(perk);
			mPhase = Phase::PLAYING;
			mPhaseTicks = 0;
			++mWave;
			mSpawned = 0;
			mSpawnIn = BANNER_TICKS;
			startJob();
			if (has(heists::Perk::STARS))
			{
				mStarTicks = STAR_TICKS;
				mIsSuper = false;
			}
			gearsounds::play(gearsounds::Sound::COUNT);
			mBank->say((perk == heists::Perk::EGGMAN) ? "You took MINE?! Nobody ever takes mine! I'm so happy!" : (mWave == 1) ? "They can FLY?! Oh, right. I gave them wings." : (mWave + 1 == getNumWaves()) ? "The last ones! Hold on! I'd help, but... no." : (random(3) == 0) ? "You know what they say: the more, the merrier!" : "Still more of them? How many did I BUILD?!");
		}

		void VaultDefense::applyPerk(heists::Perk perk)
		{
			if (perk == heists::Perk::SPARE)
			{
				mRings = std::min(mRings + 8, (int)ringbank::HEIST_RINGS);		// Can come again
				playSound(SFX_RING);
				return;
			}
			mPerks |= 1u << (int)perk;
			if (perk == heists::Perk::BIRD)
				mBirds[1].mPosition = Vec2f(mPlayer.mX, 40.0f);
			playSound((perk == heists::Perk::FIRE) ? SFX_FIRE : SFX_RELEASE);
		}

		void VaultDefense::stepWaves()
		{
			const std::vector<heists::Robber>& wave = mPlan.mWaves[(size_t)mWave];
			if (mSpawned < (int)wave.size())
			{
				if (--mSpawnIn <= 0 || (mSpawned > 0 && mThieves.empty() && mMounds.empty() && mSpawnIn > 25))		// Nobody has to wait for them
				{
					if (mSpawnIn > 25)
					{
						mSpawnIn = 25;
						return;
					}
					do
					{
						if (!digIn(wave[(size_t)mSpawned]))
							spawn(wave[(size_t)mSpawned]);
						++mSpawned;
					}
					while (mSpawned < (int)wave.size() && wave[(size_t)mSpawned].mTogether);
					mSpawnIn = SPAWN_TICKS[std::min(mWave, 2)] * std::max(200 - (mHeist - 1) * 7, 90) / 200;
					if (isTwist(heists::Twist::PAIRS))
						mSpawnIn = mSpawnIn * 4 / 3;
					if (getJob() != heists::Job::NONE)			// There's enough to do
						mSpawnIn = mSpawnIn * 7 / 5;
				}
			}
			const bool carriesNone = std::none_of(mThieves.begin(), mThieves.end(), [](const Thief& thief) { return thief.mLoot > 0; });
			if (mRings == 0 && mLooseRings.empty() && carriesNone && mClaw.mLoot == 0)
			{
				if (has(heists::Perk::EXTRA_LIFE) && !mUsedLife)
				{
					mUsedLife = true;
					mRings = 10;
					addNote(CAPSULE_X, CAPSULE_TOP + 20.0f, "1 UP!", rgb(0x70f088));
					gearsounds::play(gearsounds::Sound::GIFT);
					mBank->say("A second chance! I always keep ten rings in my sock.");
					return;
				}
				finish();
				return;
			}
			if (mSpawned >= (int)wave.size() && mThieves.empty() && mLooseRings.empty() && !isJobBusy())
			{
				finishJob();
				if (mWave + 1 >= getNumWaves())
				{
					finish();
					return;
				}
				if (!startChase())
					offerPerks();
			}
		}

		void VaultDefense::offerPerks()
		{
			// A moment to breathe, and to choose
			heists::makeOffer(mPlan.mSeed, mWave, mPerks, mRings < ringbank::HEIST_RINGS, mOffer);
			for (int k = 0; k < 3; ++k)
			{
				if (!drawMonitor(MONITORS[(int)mOffer[k]], mMonitors[k]))
					mMonitors[k].mBitmap = Bitmap();
			}
			mPhase = Phase::CHOICE;
			mPhaseTicks = 0;
			mChosen = 1;
			gearsounds::play(gearsounds::Sound::PAGE);
			static const char* const LINES[3] = { "Take one! Just ONE! They're not cheap!", "My secret stash. You didn't see this.", "Quick, before the next ones come!" };
			mBank->say(LINES[random(isHero() ? 2 : 3)]);		// He didn't build Knuckles
		}

		void VaultDefense::finish()
		{
			mSaved = mRings;
			mScore += mSaved * 100 + ((mSaved >= ringbank::HEIST_RINGS) ? 5000 : 0);
			const int vault = mBank->getVault();
			if (mSetup.mKind == Kind::DAILY)
			{
				mWasPaid = !ringbank::isDailyOpen();
				mNewBest = ((uint32)mScore > ringbank::getDailyBest());
				mPaid = ringbank::payDaily(mSaved, (uint32)mScore);
			}
			else if (mSetup.mKind == Kind::RAID)
			{
				mWasPaid = false;
				mNewBest = false;
				mPaid = mSetup.mIsPractice ? 0 : ringbank::payRaid((uint32)mSaved * 2);
				if (!mSetup.mIsPractice)
					mRaidStolen = ringbank::HEIST_RINGS - mSaved;
			}
			else
			{
				const bool alarm = (mSetup.mKind == Kind::ALARM);
				mWasPaid = !alarm && !ringbank::isHeistOpen(vault);
				mNewBest = (mSaved > 0 && (uint32)mScore > ringbank::get().getVault(vault).mBestScore);
				mPaid = ringbank::payHeist(vault, mSaved, (uint32)mScore, alarm, mJackpots);
			}
			static const char* const KINDS[4] = { "", " (alarm)", " (of the day)", " (raid)" };
			RMX_LOG_INFO("Vault Defense: vault " << vault << ", heist " << mHeist << KINDS[(int)mSetup.mKind] << ", twist " << (int)mPlan.mTwist << ", boss " << (int)mPlan.mBoss << ", " << mSaved << " rings saved, " << mPopped << " popped, score " << mScore << ", " << mPaid << " rings paid");
			mPhase = Phase::OVER;
			mPhaseTicks = 0;
			mBank->say((mSaved == 0) ? "No way! I can't believe this! ALL of my beautiful rings!" : (mSaved >= ringbank::HEIST_RINGS) ? "Not ONE missing! But next time, they'll be better..." :
					   (mSaved * 2 >= ringbank::HEIST_RINGS) ? "Most are still here. They'll be back, and BETTER!" : "That's all that's left? My piggy bank did better!");
			gearsounds::play((mSaved == 0) ? gearsounds::Sound::LOSE : gearsounds::Sound::WIN);
		}

		void VaultDefense::stepThings()
		{
			for (LooseRing& ring : mLooseRings)
			{
				if (++ring.mTicks <= 0)
					continue;
				if (ring.mLost)
				{
					ring.mSpeed.y += 0.14f;
					ring.mPosition += ring.mSpeed;
					if (ring.mPosition.y > FLOOR - 8.0f)
					{
						ring.mPosition.y = FLOOR - 8.0f;
						ring.mSpeed.y *= -0.8f;
					}
					if (ring.mTicks > 14 && mPlayer.mMode != Mode::HURT && std::fabs(ring.mPosition.x - mPlayer.mX) < 18.0f && std::fabs(ring.mPosition.y - mPlayer.mY) < 24.0f)
					{
						ring.mLost = false;			// Caught! It goes back
						ring.mTicks = 24;
					}
					else if (ring.mTicks > 170 || ring.mPosition.x < -10.0f || ring.mPosition.x > 330.0f)
					{
						ring.mTicks = 10000;
						addNote(clamp(ring.mPosition.x, 16.0f, 304.0f), ring.mPosition.y - 8.0f, "-1", rgb(0xff6050));
					}
					continue;
				}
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
				critter.mSpeedY += (critter.mLanded && critter.mIsFlicky) ? 0.09375f : getGravity(GRAVITY);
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
			{
				++blast.mTicks;
				if (blast.mIsIce)
				{
					blast.mX += blast.mSpeed.x;
					blast.mY += blast.mSpeed.y;
					blast.mSpeed.y += 0.2f;
				}
			}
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
			if (isRacing())
				drawChase(canvas, room);
			else
				drawInside(canvas, room);
			for (const Blast& blast : mBlasts)
			{
				if (blast.mTicks < 0)
					continue;
				if (blast.mIsIce)
				{
					if (!mThings[2].mBitmap.empty())
						drawSprite(canvas, mThings[2], roundToInt(blast.mX), roundToInt(blast.mY), blast.mSpeed.x > 0.0f, 0, 1);
					continue;
				}
				const Bitmap& bitmap = mBank->getExplosion(std::min(blast.mTicks / 4, 5));
				drawSprite(canvas, bitmap, roundToInt(blast.mX) - bitmap.getWidth() / 2, roundToInt(blast.mY) - bitmap.getHeight() / 2);
			}
			if ((isTwist(heists::Twist::DARK) && (mPhase == Phase::PLAYING || mPhase == Phase::CHOICE)) || (mPowerOff && mPhase == Phase::PLAYING))
				drawDarkness(canvas, room);
			drawSwitches(canvas);
			drawWipe(canvas, room);
			for (const Note& note : mNotes)
				canvas.drawLabel(Recti(clamp(roundToInt(note.mX) - 24, 0, Canvas::WIDTH - 48), roundToInt(note.mY) - 5, 48, 10), note.mText, note.mColor);

			// What's going on, right in the middle
			std::string text;
			uint32 color = rgb(0xffe060);
			if (mPaused)
				text = "PAUSE";
			else if (mPhase == Phase::LOADING)
				text = (mPhaseTicks < LOADING_TICKS / 2) ? (((mPhaseTicks / 12) % 4 == 3) ? "" : (mSetup.mKind == Kind::DAILY) ? "HEIST OF THE DAY!" : (mSetup.mKind == Kind::RAID) ? "A RAID!" : "ALARM! ROBBERY!") :
					   (mPhaseTicks < LOADING_TICKS) ? (getVaultTheme(mBank->getVault()).mName + ((mSetup.mKind == Kind::DAILY) ? std::string((mBank->getVault() == 0) ? "" : " Vault") : (std::string(" - Heist ") + std::to_string(mHeist)))) :
					   (mPlan.mTwist != heists::Twist::NONE && (mPlan.mBoss == heists::Boss::EGG_ROBO || (mPhaseTicks / 40) % 2 == 0)) ? TWISTS[(int)mPlan.mTwist].mName : getBossName();
			else if (mPhase == Phase::PLAYING && getJob() != heists::Job::NONE && mPhaseTicks >= BANNER_TICKS - 40 && mPhaseTicks < BANNER_TICKS + 30)
				text = getJobName();
			else if (mPhase == Phase::CHASE)
			{
				if (mChase.mStage == ChaseStage::STEAL)
					text = (mChase.mTicks > 110 && (mChase.mTicks / 10) % 4 != 3) ? "GETAWAY!" : "";
				else if (mChase.mStage == ChaseStage::RUN)
					text = (mChase.mTicks < 80) ? "AFTER IT!" : "";
				else
					text = (mChase.mTicks < 30) ? "" : (mChase.mStage == ChaseStage::WON) ? "GOT IT ALL BACK!" : "IT GOT AWAY!";
			}
			else if (mPhase == Phase::PLAYING && mPhaseTicks < BANNER_TICKS - 8)
				text = (mWave + 1 == getNumWaves()) ? "LAST WAVE!" : ("WAVE " + std::to_string(mWave + 1));
			else if (mPhase == Phase::OVER && mPhaseTicks > 20)
				text = (mSaved == 0) ? "CLEANED OUT!" : (mSaved >= ringbank::HEIST_RINGS) ? "PERFECT!" : "VAULT SAFE!";
			if (mPhase == Phase::LOADING && !mPaused && (mPhaseTicks < LOADING_TICKS / 2 || mPhaseTicks >= LOADING_TICKS))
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
			drawBossBar(canvas, room);
			canvas.resetClip();
			if (mPhase == Phase::CHOICE)
				drawChoice(canvas, room);
			if (mPhase == Phase::RESULT)
				drawResult(canvas, room);
		}

		void VaultDefense::drawThief(Canvas& canvas, const Thief& thief) const
		{
			const int pause = getShotPause();
			const bool aims = (thief.mState == State::SHOOTING && thief.mTicks % pause > pause - 30);
			const int flash = (thief.mFlash > 0 && (thief.mFlash / 3) % 2 == 0) ? 180 : (aims && (mTick / 4) % 2 == 0) ? 110 : 0;
			if (thief.mState == State::COMING && (thief.mX < 6.0f || thief.mX > 314.0f) && ((mTick / 6) & 1) == 0)
				canvas.drawLabel(Recti((thief.mX < 160.0f) ? 4 : 308, clamp(roundToInt(thief.mY) - 6, 50, 150), 8, 12), "!", (thief.mRole == Role::SPECIAL || thief.mGolden) ? rgb(0xffe060) : rgb(0xff6050));

			if (thief.mRole == Role::SPECIAL && isHero())
			{
				const Moves& moves = getMoves(mRival.getCharacter());
				const int x = roundToInt(thief.mX);
				const int y = roundToInt(thief.mY);
				const int stride = thief.mTicks;
				const bool beaten = (thief.mState == State::BEATEN);
				const uint8 frame = (beaten && thief.mTicks < 46) || (thief.mFlash > 0 && !thief.mOnFloor) || thief.mFlash > 22 ? moves.mHurt : (thief.mFlash > 0) ? moves.mDuck : beaten ? moves.mRun[(stride / 3) % 4] : (thief.mState == State::GRABBING) ? moves.mStand :
									!thief.mOnFloor ? ((thief.mMove == 0 && mRival.getCharacter() == Character::KNUCKLES) ? moves.mSpecial[0] : moves.mRoll[(stride / 3) % 4]) : moves.mRun[(stride / 4) % 4];
				if (thief.mLoot > 0 || (thief.mState == State::GRABBING && mRings > 0))
					drawLoot(canvas, thief, Vec2i(x + (thief.mToRight ? -9 : 9), y - 1), Vec2i(x, y + 14));
				mRival.draw(canvas, x, y, frame, (thief.mFlash > 0 && thief.mKnock != 0.0f) ? (thief.mKnock > 0.0f) : !thief.mToRight, 2, 0);
				if (mIsChristmas && frame != moves.mHurt && thief.mOnFloor)
				{
					const Vec2i top = mRival.getTop(frame);		// They face to the right
					drawHat(canvas, x + (thief.mToRight ? top.x : -top.x), y + top.y + 2, thief.mToRight);
				}
				return;
			}

			if (thief.mRole == Role::SPECIAL && isMachine())
			{
				drawMachine(canvas, thief, flash);
				return;
			}

			const BadnikPicture& picture = getPicture(thief);
			const bool flies = isFlying(thief);
			const bool mecha = (thief.mRole == Role::SPECIAL && flies);
			const int frame = (thief.mRole == Role::HOPPER) ? ((thief.mSpeedY < 0.0f) ? 1 : 0) : ((mTick / (getCostumeOf(thief).mWay == Way::WALL ? 8 : flies ? 4 : (thief.mSize == 4) ? 12 : 8)) % 2);
			const Bitmap& first = picture.mFrames[0];
			const SpriteFrame* pose = getPose(thief);
			const Bitmap& bitmap = (nullptr != pose) ? pose->mBitmap : picture.mFrames[(frame < picture.mPrepared && !picture.mFrames[frame].empty()) ? frame : 0];
			if (first.empty())
				return;
			// They look to the left. Both frames are lined up by their origins
			const Vec2i offset = (&bitmap == &first) ? Vec2i(0, 0) : (picture.mOrigins[0] - ((nullptr != pose) ? pose->mOrigin : picture.mOrigins[1]));
			const auto scaled = [&thief](int value)  { return value * thief.mSize / 2; };
			int x = roundToInt(thief.mX) - scaled(first.getWidth()) / 2;
			int y = roundToInt(thief.mY) - scaled(first.getHeight()) / 2;
			const bool isInHatch = (getCostumeOf(thief).mWay == Way::HATCH);
			const int hatchY = y + scaled(first.getHeight()) - scaled(4);
			y += scaled(getSink(thief));
			if (thief.mState == State::GRABBING)
				x += ((thief.mTicks / 3) & 1) ? 1 : -1;
			else if (!flies && !isInHatch && thief.mRole != Role::HOPPER && thief.mState != State::SHOOTING)
				y -= (thief.mTicks / 6) & 1;
			const bool flip = thief.mToRight;
			const int index = (&bitmap == &first || nullptr != pose) ? 0 : 1;
			const Vec2i lined = (nullptr != pose) ? Vec2i(0, 0) : offset;		// For what's on top of the usual frames
			if (thief.mLoot > 0 || thief.mGolden || (thief.mState == State::GRABBING && mRings > 0))
			{
				const Vec2i back = mBacks[(int)thief.mRole][thief.mVariant][index] + lined;
				const int backX = x + scaled(flip ? (first.getWidth() - 1 - back.x) : back.x);
				drawLoot(canvas, thief, Vec2i(backX, y + scaled(back.y)), Vec2i((x + scaled(first.getWidth()) / 2 + backX) / 2, y + scaled(first.getHeight()) - 5));
			}

			const bool dashes = (mecha && thief.mState == State::COMING && thief.mMove < 6 && thief.mMove % 3 == 2 && thief.mMoveTicks == 0);
			const bool warns = (mecha && thief.mState == State::COMING && thief.mMove < 6 && thief.mMove % 3 == 1);
			const int left = x + scaled(flip ? (first.getWidth() - offset.x - bitmap.getWidth()) : offset.x);
			const int top = y + scaled(offset.y);
			if (isClinging(thief) && thief.mY < FLOOR * 0.5f)
			{
				// Upside down, up there
				Bitmap turned;
				turned.create(bitmap.getWidth(), bitmap.getHeight());
				for (int row = 0; row < bitmap.getHeight(); ++row)
					memcpy(turned.getPixelPointer(0, row), bitmap.getPixelPointer(0, bitmap.getHeight() - 1 - row), (size_t)bitmap.getWidth() * sizeof(uint32));
				drawAttack(canvas, thief, false);
				drawSprite(canvas, turned, left, roundToInt(thief.mY) * 2 - top - scaled(bitmap.getHeight()), flip, flash, thief.mSize, thief.mGolden ? rgb(0xe89810) : 0);
				return;
			}
			if (dashes)
			{
				// Where he just was
				for (int k = 2; k > 0; --k)
				{
					const int behind = flip ? (-k * 13) : (k * 13);
					for (int row = 0; row < bitmap.getHeight(); ++row)
					{
						for (int column = 0; column < bitmap.getWidth(); ++column)
						{
							if ((bitmap.getPixel(flip ? (bitmap.getWidth() - 1 - column) : column, row) >> 24) != 0)
								canvas.blend(left + behind + column, top + row, rgb(0x4890fc), 130 - k * 40);
						}
					}
				}
			}
			if (warns)
			{
				// This is where he'll be in a moment
				const int middle = roundToInt(thief.mY);
				for (int k = 0; k < Canvas::WIDTH; ++k)
				{
					if (((k + mTick * 4) & 15) < 9 && (flip ? (k > x + 20) : (k < x + 20)))
					{
						canvas.blend(k, middle - 1, rgb(0xff5040), 190);
						canvas.blend(k, middle, rgb(0xff5040), 190);
					}
				}
			}
			Bitmap cut;
			if (isInHatch)
			{
				drawExtra(canvas, thief, 1, Vec2f(getOrigin(thief).x, (float)hatchY), flip);
				const int rows = clamp((hatchY - top) * 2 / thief.mSize, 1, bitmap.getHeight());
				cut.create(bitmap.getWidth(), rows);
				memcpy(cut.getData(), bitmap.getData(), (size_t)bitmap.getWidth() * rows * sizeof(uint32));
			}
			drawAttack(canvas, thief, false);
			drawSprite(canvas, isInHatch ? cut : bitmap, left, top, flip, ((warns || (thief.mAttack == 1 && getCostumeOf(thief).mAttack != Attack::BOMB)) && (mTick / 3) % 2 == 0) ? 150 : flash, thief.mSize, thief.mGolden ? rgb(0xe89810) : 0);
			drawAttack(canvas, thief, true);

			const Vec2i head = mHats[(int)thief.mRole][thief.mVariant][index] + lined;
			const int headX = x + scaled(flip ? (first.getWidth() - 1 - head.x) : head.x);
			const int headY = y + scaled(head.y);
			if (thief.mHits > 1 && thief.mRole != Role::BOSS && thief.mRole != Role::SPECIAL)
				drawHelmet(canvas, headX, headY, flip);
			else if (mIsChristmas && !mecha)
				drawHat(canvas, headX, headY, flip, thief.mSize);
			if (thief.mShield)
				drawShieldOf(canvas, thief, x + (flip ? scaled(first.getWidth()) : 0), roundToInt(thief.mY));
			if (thief.mGolden && (mTick / 3) % 6 < 3)
				drawGlint(canvas, x + (mTick * 7) % first.getWidth(), y + (mTick * 5) % first.getHeight(), 1 + (mTick / 3) % 3);
		}

		void VaultDefense::drawShieldOf(Canvas& canvas, const Thief& thief, int frontX, int middleY) const
		{
			// Bent a bit, with a stripe. It rattles after a hit
			const int half = (thief.mSize == 1) ? 9 : 15;
			const int way = thief.mToRight ? 1 : -1;
			if (thief.mClang > 0)
				frontX += ((thief.mClang / 2) & 1) ? 1 : -1;
			for (int y = -half; y <= half; ++y)
			{
				const int bend = (y * y * 5) / (half * half);
				for (int k = 0; k < 6; ++k)
				{
					const bool edge = (k == 0 || k == 5 || y == -half || y == half);
					const uint32 color = edge ? rgb(0x181828) : (y >= -2 && y <= 2) ? rgb(0xfcb400) : (k == 4) ? rgb(0xfcfcfc) : (k == 3) ? rgb(0xb4b4d8) : rgb(0x6c6c90);
					canvas.blend(frontX + way * (k + 1 - bend), middleY + y, (thief.mClang > 8) ? mix(color, rgb(0xffffff), 150) : color, 255);
				}
			}
		}

		std::string VaultDefense::getBossName() const
		{
			switch (mPlan.mBoss)
			{
				case heists::Boss::RHINOBOT:		return "GIANT RHINOBOT!";
				case heists::Boss::MECHA_SONIC:		return "MECHA SONIC!";
				case heists::Boss::HEY_HO:			return "HEY HO!";
				case heists::Boss::HEAT_ARMS:		return "HEAT ARMS!";
				case heists::Boss::DEATH_BALL:		return "DEATH BALL!";
				case heists::Boss::KNUCKLES:		return (mActor.getCharacter() == Character::KNUCKLES) ? "SONIC?!" : "KNUCKLES?!";
				default:							return "EGG ROBO!";
			}
		}

		void VaultDefense::drawBossBar(Canvas& canvas, const Recti& room) const
		{
			if (mPhase != Phase::PLAYING)
				return;
			for (const Thief& thief : mThieves)
			{
				if (thief.mRole != Role::SPECIAL || thief.mState == State::BEATEN)
					continue;
				const int width = mBossHits * 9 + 3;
				const Recti rect(8, room.y + 6, width, 8);
				canvas.fill(rect, rgb(0x04060c));
				for (int k = 0; k < mBossHits; ++k)
				{
					const bool lit = (k < thief.mHits);
					canvas.fill(Recti(rect.x + 2 + k * 9, rect.y + 2, 8, 4), lit ? ((thief.mFlash > 0 && (mTick & 4) != 0) ? WHITE : rgb(0xff5030)) : rgb(0x401810));
				}
			}
		}

		void VaultDefense::drawShots(Canvas& canvas) const
		{
			for (const Shot& shot : mShots)
			{
				const float x = shot.mPosition.x;
				const float y = shot.mPosition.y;
				if (shot.mFirst >= 0)
				{
					const std::vector<SpriteFrame>& frames = mExtras[shot.mRole][shot.mVariant];
					const size_t index = (size_t)(shot.mFirst + (shot.mTicks / 4) % shot.mCount);
					if (index < frames.size() && !frames[index].mBitmap.empty())
					{
						drawSprite(canvas, frames[index], roundToInt(x), roundToInt(y), shot.mSpeed.x > 0.0f, 0, 2);
						continue;
					}
				}
				struct Style { uint32 mEdge, mColor, mLight; float mSize; };
				const Style style = (shot.mBadnik == 0) ? Style { rgb(0x902000), rgb(0xfc9000), rgb(0xfcfc90), 4.0f } :		// Bloominator's seeds
									(shot.mBadnik == 2) ? Style { rgb(0x381800), rgb(0x906024), rgb(0xd8a860), 4.5f } :		// Coconuts
									(shot.mBadnik == 13) ? Style { rgb(0x9048a0), rgb(0xf0b0e8), rgb(0xffffff), 4.0f } :		// Pearls
									(shot.mBadnik == 35) ? Style { rgb(0xc878d0), rgb(0xf8d8fc), rgb(0xffffff), 6.0f } :		// Gas
									(shot.mBadnik == 10) ? Style { rgb(0x303048), rgb(0xa8a8c8), rgb(0xffffff), 3.5f } :		// Spikes
														   Style { rgb(0x0048b0), rgb(0x40b8fc), rgb(0xe8fcfc), 4.0f };
				if (shot.mBadnik == 35)
				{
					for (int k = 3; k > 0; --k)
						canvas.drawDisc(x - shot.mSpeed.x * (float)k * 3.0f, y - shot.mSpeed.y * (float)k * 3.0f, 5.5f - (float)k, style.mColor, 150 - k * 30);
				}
				if (shot.mBadnik == 10)
				{
					// Points where it flies
					const float length = std::max(std::sqrt(shot.mSpeed.x * shot.mSpeed.x + shot.mSpeed.y * shot.mSpeed.y), 0.1f);
					const Vec2f way = shot.mSpeed * (8.0f / length);
					canvas.drawLine(shot.mPosition - way, shot.mPosition + way, 2.6f, style.mEdge);
					canvas.drawLine(shot.mPosition - way, shot.mPosition + way * 0.8f, 1.4f, style.mColor);
					continue;
				}
				canvas.drawDisc(x, y, style.mSize + 1.0f, style.mEdge);
				canvas.drawDisc(x, y, style.mSize, style.mColor);
				canvas.drawDisc(x - style.mSize * 0.35f, y - style.mSize * 0.35f, style.mSize * 0.4f, style.mLight);
			}
		}

		void VaultDefense::drawFireRing(Canvas& canvas) const
		{
			if (!has(heists::Perk::FIRE) || mFireTicks > 0 || mPlayer.mMode == Mode::HURT)
				return;
			// Little flames going around, larger at the bottom
			const float angle = (float)mTick * 0.09f;
			for (int k = 0; k < 10; ++k)
			{
				const float way = angle + (float)k * 0.6283f;
				const float x = mPlayer.mX + std::cos(way) * 21.0f;
				const float y = mPlayer.mY + std::sin(way) * 21.0f;
				const float size = 3.4f + std::sin((float)(mTick + k * 7) * 0.4f) * 1.1f;
				canvas.drawDisc(x, y, size + 1.4f, rgb(0xf04010), 170);
				canvas.drawDisc(x, y - 1.0f, size, rgb(0xffa020), 220);
				canvas.drawDisc(x, y - 0.5f, size * 0.5f, rgb(0xfff0a0));
			}
		}

		void VaultDefense::drawInside(Canvas& canvas, const Recti& room)
		{
			mBank->drawRoom(canvas, room);
			mBank->setAway(mPanicTicks > 0);		// There's only one of him
			mBank->drawRobotnik(canvas, Recti(205, room.y + 4, 115, room.height - 6));
			mBank->setAway(false);
			mBank->drawTank(canvas, Recti(115, room.y + 4, 90, room.height - 6));

			canvas.setClip(Recti(0, room.y + 1, Canvas::WIDTH, room.height - 1));
			if (isTwist(heists::Twist::ICE))
			{
				// Freshly mopped
				for (int y = (int)FLOOR - 1; y < room.y + room.height; ++y)
				{
					const int depth = y - (int)FLOOR + 1;
					for (int x = 0; x < Canvas::WIDTH; ++x)
					{
						const bool shines = ((x + depth * 3) % 61) < 7 || ((x + depth * 3) % 61 > 10 && (x + depth * 3) % 61 < 13);
						canvas.blend(x, y, (depth == 0) ? rgb(0xfcfcfc) : shines ? rgb(0xd8f4fc) : rgb(0x90c8f0), (depth == 0) ? 220 : shines ? 190 : std::max(170 - depth * 6, 70));
					}
				}
			}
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
			for (const BadnikPicture& picture : mPictures[(int)Role::FLIER])
			{
				if (getCostume(picture.mIndex).mWay != Way::RAIL)
					continue;
				// From wall to wall, for Corkey
				const int y = (int)RAIL_Y;
				canvas.fill(Recti(0, y - 2, Canvas::WIDTH, 1), rgb(0x181828));
				canvas.fill(Recti(0, y - 1, Canvas::WIDTH, 1), rgb(0xd8d8fc));
				canvas.fill(Recti(0, y, Canvas::WIDTH, 1), rgb(0x9090b4));
				canvas.fill(Recti(0, y + 1, Canvas::WIDTH, 1), rgb(0x484864));
				canvas.fill(Recti(0, y + 2, Canvas::WIDTH, 1), rgb(0x181828));
				for (int x = 8; x < Canvas::WIDTH; x += 24)
					canvas.fill(Recti(x, y - 1, 2, 3), rgb(0x484864));
				break;
			}
			drawThings(canvas);
			for (const Critter& critter : mFreed)
			{
				const SpriteFrame& frame = mCritters[critter.mIsFlicky ? 1 : 0][critter.mLanded ? ((mTick / 4) % 2) : 2];
				drawSprite(canvas, frame, roundToInt(critter.mX), roundToInt(critter.mY), critter.mSpeedX > 0.0f);
			}
			drawPanic(canvas);
			for (const Thief& thief : mThieves)
				drawThief(canvas, thief);
			drawShots(canvas);
			drawFireRing(canvas);
			drawJob(canvas);
			if (mPhase == Phase::CHASE)
				drawCar(canvas, roundToInt(mChase.mCar.x), roundToInt(mChase.mCar.y), false);
			drawPlayer(canvas);
			drawMist(canvas);
			drawWater(canvas, room);
			if (getShieldLevel() > 0 && mShieldTicks == 0 && mPlayer.mMode != Mode::HURT)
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
			}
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
			for (int k = 0; k < 2; ++k)
			{
				const Bird& bird = mBirds[k];
				if ((k == 0) ? (mGadgets[(int)ringbank::Gadget::FLICKY] > 0) : has(heists::Perk::BIRD))
					drawSprite(canvas, mCritters[1][(mTick / ((bird.mTicks > 0) ? 8 : 4) + k) % 2], roundToInt(bird.mPosition.x), roundToInt(bird.mPosition.y), bird.mToRight);
			}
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
				if (ring.mTicks > 0 && !(ring.mLost && ring.mTicks > 110 && (ring.mTicks & 4) != 0))
					mBank->drawRing(canvas, roundToInt(ring.mPosition.x) - 8, roundToInt(ring.mPosition.y) - 8, (mTick / 3) & 7, everywhere);
			}
		}


		void VaultDefense::drawDarkness(Canvas& canvas, const Recti& room) const
		{
			// Only the player has a light, and the rings shine a bit
			const int px = roundToInt(mPlayer.mX);
			const int py = roundToInt(mPlayer.mY);
			const int reach = 56 + roundToInt(std::sin((float)mTick * 0.13f) * 1.5f);
			for (int y = room.y + 1; y < room.y + room.height; ++y)
			{
				uint32* pixels = &canvas.access(0, y);
				const int dy = (y - py) * (y - py);
				const int cy = (y - 84) * (y - 84);
				for (int x = 0; x < Canvas::WIDTH; ++x)
				{
					const int distance = std::min((x - px) * (x - px) + dy, ((x - 160) * (x - 160) + cy) * 5);
					if (distance < (reach - 14) * (reach - 14))
						continue;
					const uint32 pixel = pixels[x];
					pixels[x] = 0xff000000 | ((distance < reach * reach) ? ((pixel >> 1) & 0x7f7f7f) : ((pixel >> 4) & 0x0f0f0f));
				}
			}
			for (const Thief& thief : mThieves)
			{
				// Someone is there...
				const int x = roundToInt(thief.mX) + (thief.mToRight ? 5 : -5);
				const int y = roundToInt(thief.mY) - 4;
				if ((x - px) * (x - px) + (y - py) * (y - py) < (reach - 10) * (reach - 10) || (thief.mTicks % 90) > 84)
					continue;
				const uint32 color = thief.mGolden ? rgb(0xffe040) : rgb(0xff3020);
				for (const int eye : { -3, 3 })
				{
					canvas.fill(Recti(x + eye - 1, y, 3, 2), color);
					canvas.blend(x + eye, y, rgb(0xffd0c0), 255);
				}
			}
			for (const Blast& blast : mBlasts)
			{
				if (blast.mTicks >= 0 && !blast.mIsIce)
				{
					const Bitmap& bitmap = mBank->getExplosion(std::min(blast.mTicks / 4, 5));
					drawSprite(canvas, bitmap, roundToInt(blast.mX) - bitmap.getWidth() / 2, roundToInt(blast.mY) - bitmap.getHeight() / 2);
				}
			}
		}

		void VaultDefense::drawChoice(Canvas& canvas, const Recti& room) const
		{
			for (int y = room.y + 1; y < room.y + room.height; ++y)
			{
				uint32* pixels = &canvas.access(0, y);
				for (int x = 0; x < Canvas::WIDTH; ++x)
					pixels[x] = 0xff000000 | ((pixels[x] >> 2) & 0x3f3f3f);
			}
			canvas.drawLabel(Recti(0, room.y + 5, Canvas::WIDTH, 14), "TAKE ONE!", rgb(0xffe060));
			for (int k = 0; k < 3; ++k)
			{
				// They drop in one after the other
				const Recti goal = getPerkRect(k);
				const float way = saturate((float)(mPhaseTicks - k * 5) / 12.0f);
				const bool chosen = (k == mChosen);
				const Recti rect(goal.x, goal.y - roundToInt((1.0f - way) * (1.0f - way) * 130.0f) - ((chosen && way >= 1.0f) ? 3 : 0), goal.width, goal.height);
				if (rect.y < room.y + 1 - rect.height)
					continue;
				const PerkText& perk = PERKS[(int)mOffer[k]];
				canvas.drawPanel(rect, perk.mColor, chosen ? (130 + roundToInt(std::sin((float)mTick * 0.12f) * 40.0f)) : 34, 9);
				{
					// It comes in one of the game's own monitors, twice as large
					const int middle = rect.x + rect.width / 2;
					drawSprite(canvas, mMonitors[k], middle, rect.y + 40, false, 0, 4);
					const bool ownIcon = (MONITORS[(int)mOffer[k]] == 0 && mOffer[k] != heists::Perk::EXTRA_LIFE);
					if (ownIcon || mOffer[k] == heists::Perk::EXTRA_LIFE)
					{
						const Recti screen(middle - 14, rect.y + 16, 28, 26);
						canvas.setClip(Recti::getIntersection(screen, Recti(0, room.y + 1, Canvas::WIDTH, room.height - 1)));
						canvas.fill(screen, rgb(0x101030));
						if (ownIcon)
						{
							canvas.drawIcon((Icon)((int)Icon::PERK_FIRE + (int)mOffer[k]), middle - 16, screen.y - 3, 256, 2);
						}
						else
						{
							// The face of who's playing
							const uint8 frame = getMoves(mActor.getCharacter()).mStand;
							const Vec2i top = mActor.getTop(frame);
							mActor.draw(canvas, middle - top.x * 2 - 4, screen.y + 1 - top.y * 2, frame, false, 4);
						}
						canvas.resetClip();
					}
				}
				canvas.drawLabel(Recti(rect.x, rect.y + 78, rect.width, 12), perk.mName, WHITE);
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 93, rect.width, 11), perk.mFirst, 5, chosen ? WHITE : rgb(0xc8d0e8));
				canvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 104, rect.width, 11), perk.mSecond, 5, chosen ? WHITE : rgb(0xc8d0e8));
			}
		}

		void VaultDefense::drawLoot(Canvas& canvas, const Thief& thief, const Vec2i& back, const Vec2i& bottom) const
		{
			// On the back, or on a rope below the ones that fly. It's heavy, so it always moves a bit later
			const bool flies = isFlying(thief);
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
			int inside = thief.mGolden ? 6 : thief.mLoot;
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

		void VaultDefense::drawSack(Canvas& canvas, int x, int y) const
		{
			drawSackAt(canvas, x, y);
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
				case Mode::CHARGE:		frame = moves.mCharge[(mTick / 2) % 10];  break;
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
					else if (isRacing() || std::fabs(player.mSpeedX) >= TOP_SPEED - 0.4f)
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
			if (player.mMode == Mode::CHARGE && player.mOnGround)
			{
				// Dust flies off behind him, the more the harder he spins
				for (int k = 0; k < 4 + (int)player.mCharge / 2; ++k)
				{
					const int age = (mTick + k * 7) % 20;
					const int away = 10 + age + (k * 5) % 7;
					const int size = (age < 5) ? 2 : (age < 13) ? 3 : 2;
					canvas.drawDisc((float)(x + (flip ? away : -away)), (float)(y + 17 - age * (2 + k % 3) / 5), (float)size, (k & 1) ? rgb(0xfcfcfc) : rgb(0xd8d8e8), 230 - age * 8);
				}
			}
			// The mega spin is twice as big, but it doesn't sink into the floor
			const bool mega = has(heists::Perk::MEGA) && (player.mMode == Mode::BALL || player.mMode == Mode::CHARGE);
			const bool ends = (mStarTicks < 90 && (mStarTicks / 6) % 2 == 0);		// Soon over
			const bool golden = (isStarry() && mIsSuper && !ends);
			mActor.draw(canvas, x, mega ? (y - mActor.getBottom(frame)) : y, frame, flip, mega ? 4 : 2, golden ? (30 + ((mTick / 4) % 4) * 14) : 0, golden ? rgb(0xf0b000) : 0);
			if (isStarry() && !ends)
			{
				for (int k = 0; k < 5; ++k)
				{
					const float angle = (float)mTick * 0.16f + (float)k * 1.2566f;
					const float distance = 17.0f + std::sin((float)(mTick + k * 11) * 0.23f) * 6.0f;
					drawGlint(canvas, x + roundToInt(std::cos(angle) * distance), y + roundToInt(std::sin(angle) * distance), 1 + (mTick / 3 + k) % 3);
				}
			}
		}

		void VaultDefense::drawResult(Canvas& canvas, const Recti& room) const
		{
			const Recti rect(66, room.y + 16, 188, 118);
			for (int y = 0; y < rect.height; ++y)
				canvas.fill(Recti(rect.x + 4, rect.y + y, rect.width - 8, 1), rgb(0x04060c));
			canvas.drawPanel(rect, GOLD, 24, 10);
			const bool perfect = (mSaved >= ringbank::HEIST_RINGS);
			canvas.drawLabel(Recti(rect.x, rect.y + 6, rect.width, 14), ((mSetup.mKind == Kind::DAILY) ? std::string("TODAY: ") : mSetup.mIsPractice ? std::string("THE DRILL: ") : (mSetup.mKind == Kind::RAID) ? std::string("THE RAID: ") : (std::string("HEIST ") + std::to_string(mHeist) + ": ")) + ((mSaved == 0) ? "CLEANED OUT!" : perfect ? "PERFECT!" : (mSaved * 2 >= ringbank::HEIST_RINGS) ? "BEATEN!" : "JUST ABOUT..."), (mSaved == 0) ? rgb(0xff6050) : rgb(0xffe060));
			std::pair<std::string, std::string> lines[4] =
			{
				{ "Rings saved", std::to_string(mSaved) + " / " + std::to_string((int)ringbank::HEIST_RINGS) },
				{ "Badniks popped", std::to_string(mPopped) },
				{ "Score", formatScore(mScore) },
				{ mNewBest ? "NEW RECORD!" : "Record", formatScore((int)ringbank::get().getVault(mBank->getVault()).mBestScore) }
			};
			if (mSetup.mKind == Kind::DAILY)
			{
				lines[3].second = formatScore((int)ringbank::getDailyBest());
				if (mSetup.mRivalScore > 0)
					lines[1] = std::make_pair(((uint32)mScore > mSetup.mRivalScore) ? ("You beat " + mSetup.mRival + "!") : mSetup.mRival, formatScore((int)mSetup.mRivalScore));
			}
			else if (mSetup.mKind == Kind::RAID)
			{
				lines[3] = std::make_pair(mSetup.mIsPractice ? std::string("Your crew got") : (mSetup.mFrom + " got"), std::to_string((int)ringbank::HEIST_RINGS - mSaved));
			}
			else if (mJackpots > 0)
			{
				lines[1] = std::make_pair("Jackpots", std::to_string(mJackpots) + " x " + std::to_string((int)ringbank::JACKPOT));
			}
			for (int k = 0; k < 4; ++k)
			{
				const uint32 color = (k == 3 && mNewBest) ? (((mPhaseTicks / 10) & 1) ? WHITE : rgb(0xffe060)) : rgb(0xd8e4ff);
				const Recti line(rect.x + 14, rect.y + 25 + k * 14, rect.width - 28, 14);
				canvas.drawText(global::mOxyfontSmall, line, lines[k].first, 4, color);
				canvas.drawText(global::mOxyfontSmall, line, lines[k].second, 6, (k == 3 && mNewBest) ? color : WHITE);
			}
			const Recti bonus(rect.x + 8, rect.y + 86, rect.width - 16, 24);
			canvas.fill(bonus, mix(rgb(0x000000), GOLD, (mPaid > 0) ? 90 : 30));
			const std::string text = (mPaid > 0 && mSetup.mKind == Kind::ALARM) ? ("Alarm bonus, double: +" + std::to_string(mPaid) + "!") : (mPaid > 0) ? ((mWasPaid ? "+" : "Bonus: +") + std::to_string(mPaid) + (mWasPaid ? " more rings!" : " rings!")) : mSetup.mIsPractice ? "Just a drill: all rings are back" : (mSaved == 0) ? "No bonus. Try again!" : (mSetup.mKind == Kind::RAID) ? "Enough raid bonuses for today!" : mWasPaid ? "Your best try of the day counts" : "Today's bonus is paid already";
			canvas.drawText(global::mOxyfontSmall, bonus, text, 5, (mPaid > 0) ? WHITE : rgb(0xc8b078));
		}
	}
}

#endif
