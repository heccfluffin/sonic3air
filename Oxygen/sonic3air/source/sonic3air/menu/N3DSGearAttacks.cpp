/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the badniks can do in the Vault Defense (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearDefense.h"
#include "sonic3air/menu/N3DSGearVaults.h"

#include "oxygen/application/audio/AudioOutBase.h"
#include "sonic3air/audio/AudioOut.h"

#include <cmath>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			const uint8 SFX_ROLL = 0x3c;
			const uint8 SFX_FIRE = 0x3e;
			const uint8 SFX_ZAP = 0x45;
			const uint8 SFX_SHOT = 0x4d;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_SAND = 0x6c;
			const uint8 SFX_BOSS_HIT = 0x6e;
			const uint8 SFX_CHAIN = 0x74;
			const uint8 SFX_BALL = 0x8a;

			const float FLOOR = 161.0f;
			const float CAPSULE_X = 160.0f;

			const int DASH_TICKS = 46;
			const int SWOOP_TICKS = 80;
			const int FLAME_TICKS = 44;
			const int PUFF_TICKS = 90;
			const int BEAM_TICKS = 30;
			const int BOLT_TICKS = 14;			// Sparkle goes up with the first one, and down with the second
			const int CLING_TICKS = 62;
			const float CEILING = 27.0f;
			const int TAIL_TICKS = 30;
			const int BALL_TICKS = 48;
			const int CHAIN_TICKS = 44;
			const int SPLASH_TICKS = 18;
			const int REST_TICKS = 12;
			const float CHAIN_LENGTH = 40.0f;
			const int SKORP_LINKS = 6;

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);
			}

			// The numbers are those of the badniks, see "badniks::getInfo". Without a line, they just do what they are good at
			const Costume COSTUMES[] =
			{
				{ 0,  Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 2, 4 } },							// Bloominator: pose, and what it shoots
				{ 1,  Attack::DASH,	  false, 0.0f,	false, 0, 0,  false, { 4, 5, 6, 7 } },						// Rhinobot: dust
				{ 2,  Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 0, 6 }, Way::WALL },				// Monkey Dude: on trees, usually
				{ 3,  Attack::FLAMES, true,	 1.1f,	true,  6, 11, false, { 1, 2, 3, 4, 5 } },					// Caterkiller Jr.: body, its end, flames
				{ 4,  Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 1, 2, 3 } },							// Blastoid
				{ 5,  Attack::SWOOP,  false, 0.75f, false, 1, 24, false, { 3, 4, 5 } },						// Buggernaut: its little one
				{ 7,  Attack::PUFF,	  true,	 0.6f,	false, 0, 0,  false, { 1, 2 } },							// Pointdexter: getting there, and there
				{ 8,  Attack::SHELL,  false, 0.0f,	true,  0, 0,  false, { 3, 4, 5, 6 } },						// Turbo Spiker: shell, fire
				{ 9,  Attack::DASH,	  false, 0.0f },															// Jawz: a torpedo, so straight on
				{ 10, Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 1, 5, 6 } },							// Spiker
				{ 11, Attack::PUFF,	  false, 0.75f, false, 0, 0,  false, { 3, 4 } },							// Bubbles
				{ 13, Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 7, 9 } },							// Clamer
				{ 14, Attack::BEAM,	  false, 0.0f,	false, 0, 0,  false, { 1, 3, 4, 5 }, Way::FLOOR },			// Sparkle: glowing, lightning
				{ 15, Attack::SWOOP },																			// Batbot
				{ 16, Attack::DASH },																			// Technosqueek
				{ 17, Attack::THROW,  false, 0.0f,	false, 0, 0,  false, { 3, 4, 7, 8, 9, 10 } },				// Blaster: flash, shot
				{ 18, Attack::DASH,	  false, 0.0f,	false, 0, 0,  false, { 3, 4 } },							// Penguinator: down on its belly
				{ 19, Attack::ORBIT,  true,	 0.6f,	true,  0, 0,  false, { 1 } },								// Star Pointer
				{ 20, Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 4, 9 }, Way::WALL },				// Snale Blaster: looking out, shot
				{ 21, Attack::ORBIT,  true,	 0.6f,	true,  0, 0,  false, { 1 } },								// Orbinaut
				{ 23, Attack::BEAM,	  false, 0.0f,	false, 0, 0,  false, { 3, 4, 5, 6 }, Way::RAIL },			// Corkey: glowing coil, laser
				{ 24, Attack::SWOOP },																			// Flybot767
				{ 25, Attack::THROW,  false, 0.0f,	true,  0, 0,  false, { 4, 13, 5, 6, 7, 8, 9, 10, 11, 12 }, Way::HATCH },	// Madmole: empty hands, its hatch, mushroom
				{ 27, Attack::SWOOP },																			// Butterdroid
				{ 28, Attack::NONE,	  false, 1.9f },															// Dragonfly: up and down, all day long
				{ 30, Attack::TAIL,	  false, 0.0f,	true,  0, 0,  false, { 3, 4 } },							// Skorp: chain, sting
				{ 31, Attack::DASH },																			// Rock'n
				{ 32, Attack::SPLASH, false, 0.0f,	true,  5, 9,  false, { 1, 5, 6, 7, 8 } },					// Sandworm: body, sand
				{ 33, Attack::FLAMES, false, 1.1f,	true,  4, 15, true,	 { 1, 2, 4, 5, 6 } },					// Fireworm
				{ 34, Attack::BOMB,	  false, 0.0f,	false, 0, 0,  false, { 4, 6, 7, 8, 9 } },					// Iwamodoki: nervous, what's left
				{ 35, Attack::NONE,	  false, 0.0f,	false, 0, 0,  false, { 1, 4, 5 } },							// Toxomister
				{ 36, Attack::SHOOT,  false, 0.75f,	false, 0, 0,  false, { 1, 1, 7 } },							// Egg Robo
				{ 37, Attack::BALL,	  true,	 0.5f,	true,  0, 0,  false, { 1, 2, 3 } },							// Spikebonker: ball
				{ 38, Attack::CHAINS, true,	 0.4f,	true,  0, 0,  false, { 2, 1 } }								// Chainspike: point, chain
			};
		}


		int Costume::getNumFrames() const
		{
			int count = 0;
			while (count < MAX_FRAMES && mFrames[count] != END && (count == 0 || mFrames[count] != 0))		// The rest of the list is empty
				++count;
			return (mBadnik < 0) ? 0 : count;
		}

		const Costume& getCostume(int badnik)
		{
			static const Costume EMPTY;
			for (const Costume& costume : COSTUMES)
			{
				if (costume.mBadnik == badnik)
					return costume;
			}
			return EMPTY;
		}


		// ----- Where everything is -----

		const Costume& VaultDefense::getCostumeOf(const Thief& thief) const
		{
			static const Costume EMPTY;
			return (thief.mRole == Role::SPECIAL || thief.mGolden) ? EMPTY : getCostume(getPicture(thief).mIndex);
		}

		const SpriteFrame* VaultDefense::getExtra(const Thief& thief, int index) const
		{
			const std::vector<SpriteFrame>& extras = mExtras[(int)thief.mRole][thief.mVariant];
			return (index >= 0 && index < (int)extras.size() && !extras[index].mBitmap.empty()) ? &extras[index] : nullptr;
		}

		const SpriteFrame* VaultDefense::getPose(const Thief& thief) const
		{
			const Costume& costume = getCostumeOf(thief);
			switch (costume.mAttack)
			{
				case Attack::NONE:
				{
					// The ones at the edge. Some look the same all the time
					const int pause = getShotPause();
					const bool aims = (thief.mState == State::SHOOTING && thief.mTicks % pause > pause - 22);
					return (aims && (costume.mBadnik == 0 || costume.mBadnik == 4 || costume.mBadnik == 10 || costume.mBadnik == 13 || costume.mBadnik == 20)) ? getExtra(thief, 0) : nullptr;
				}
				case Attack::DASH:
					return (costume.mBadnik == 18 && thief.mAttack > 0) ? getExtra(thief, thief.mAttack - 1) : nullptr;
				case Attack::PUFF:
					return (thief.mAttack > 0) ? getExtra(thief, thief.mAttack - 1) : nullptr;
				case Attack::BEAM:
					return (costume.mBadnik == 14 && thief.mAttack > 0 && (mTick / 3) % 2 == 0) ? getExtra(thief, 0) : nullptr;
				case Attack::THROW:
					return (costume.mBadnik == 25 && thief.mAttack == 2) ? getExtra(thief, 0) : nullptr;
				case Attack::BOMB:
					return (thief.mAttack == 1 && (thief.mAttackTicks / ((thief.mAttackTicks > 28) ? 3 : 6)) % 2 == 0) ? getExtra(thief, 0) : nullptr;
				default:
					return nullptr;
			}
		}

		Vec2f VaultDefense::getOrigin(const Thief& thief) const
		{
			const BadnikPicture& picture = getPicture(thief);
			if (picture.mFrames[0].empty())
				return Vec2f(thief.mX, thief.mY);
			const float scale = (float)thief.mSize * 0.5f;
			const float x = ((float)picture.mOrigins[0].x - (float)picture.mFrames[0].getWidth() * 0.5f) * scale;
			const float y = ((float)picture.mOrigins[0].y - (float)picture.mFrames[0].getHeight() * 0.5f) * scale;
			return Vec2f(thief.mX + (thief.mToRight ? -x : x), thief.mY + y);
		}

		int VaultDefense::getSegments(const Thief& thief) const
		{
			return thief.mTrail.empty() ? 0 : getCostumeOf(thief).mSegments;
		}

		Vec2f VaultDefense::getSegment(const Thief& thief, int index) const
		{
			const Costume& costume = getCostumeOf(thief);
			// The end of Caterkiller Jr. is thinner
			const int distance = (costume.mBadnik == 3 && index > 3) ? (costume.mGap * 4 - 2 + (index - 3) * 7) : (costume.mGap * (index + 1));
			return thief.mTrail[std::min((size_t)(distance * thief.mSize / 2), thief.mTrail.size() - 1)] + getOrigin(thief) - Vec2f(thief.mX, thief.mY);
		}

		Vec2f VaultDefense::getStar(const Thief& thief, int index) const
		{
			const float radius = ((getCostumeOf(thief).mBadnik == 19) ? 18.0f : 16.0f) * (float)thief.mSize * 0.5f;
			const float angle = (float)thief.mTicks * (thief.mToRight ? 0.05f : -0.05f) + (float)index * 1.5707963f;
			return getOrigin(thief) + Vec2f(std::cos(angle), std::sin(angle)) * radius;
		}

		Vec2f VaultDefense::getBall(const Thief& thief) const
		{
			const Costume& costume = getCostumeOf(thief);
			const float way = thief.mToRight ? 1.0f : -1.0f;
			const float scale = (float)thief.mSize * 0.5f;
			const Vec2f origin = getOrigin(thief);
			if (costume.mAttack == Attack::TAIL)
			{
				// Curled up over its back, and then all the way to the front
				const float part = (thief.mAttack == 2) ? std::sin(std::min((float)thief.mAttackTicks / (float)TAIL_TICKS, 1.0f) * 3.1415927f) : (thief.mAttack == 1) ? -0.12f : 0.0f;
				return origin + Vec2f(way * (-4.0f + part * 48.0f), -34.0f + part * part * 26.0f) * scale;
			}
			const float swing = (float)thief.mTicks * 0.06f;
			const float reach = (thief.mAttack == 2) ? (std::sin(std::min((float)thief.mAttackTicks / (float)BALL_TICKS, 1.0f) * 3.1415927f) * 48.0f) : 0.0f;
			return origin + Vec2f(way * reach + std::cos(swing) * ((thief.mAttack == 2) ? 0.0f : 7.0f), 20.0f - reach * 0.3f) * scale;
		}

		int VaultDefense::getSink(const Thief& thief) const
		{
			// Usually only its head looks out
			const int LOW = 15;
			const int HIGH = 5;
			if (getCostumeOf(thief).mWay != Way::HATCH)
				return 0;
			const int ticks = thief.mAttackTicks;
			if (thief.mAttack == 1)
				return std::max(LOW - ticks, HIGH);
			if (thief.mAttack == 2)
				return clamp(HIGH + (ticks - 2), HIGH, LOW);
			if (thief.mState == State::GRABBING)
				return std::max(LOW - thief.mTicks, HIGH);
			return (thief.mState == State::FLEEING) ? std::min(HIGH + thief.mTicks, LOW) : LOW;
		}

		bool VaultDefense::isClinging(const Thief& thief) const
		{
			return (thief.mAttack == 2 && getCostumeOf(thief).mBadnik == 14);
		}

		bool VaultDefense::isPuffed(const Thief& thief) const
		{
			return (thief.mAttack == 2 && getCostumeOf(thief).mAttack == Attack::PUFF);
		}

		bool VaultDefense::hasSpikesOnTop(const Thief& thief) const
		{
			if (thief.mRole != Role::SPIKY)
				return false;
			switch (getCostumeOf(thief).mAttack)
			{
				case Attack::SHELL:	 return !thief.mLaunched;
				case Attack::PUFF:
				case Attack::ORBIT:
				case Attack::BALL:	 return false;			// They have other ways to defend themselves
				default:			 return true;
			}
		}


		// ----- What they do -----

		void VaultDefense::startTrail(Thief& thief)
		{
			// As if it had come straight from outside
			const Costume& costume = getCostumeOf(thief);
			thief.mTrail.clear();
			if (costume.mSegments == 0)
				return;
			for (int k = 0; k <= costume.mSegments * std::max(costume.mGap, 1); ++k)
				thief.mTrail.push_back(Vec2f(thief.mX + (float)(thief.mSide * k), thief.mY));
		}

		void VaultDefense::followTrail(Thief& thief)
		{
			if (thief.mTrail.empty())
				return;
			const Vec2f head(thief.mX, thief.mY);
			const Vec2f way = head - thief.mTrail.front();
			const float distance = std::sqrt(way.x * way.x + way.y * way.y);
			const int steps = std::min((int)distance, (int)thief.mTrail.size());
			if (steps <= 0)
				return;
			std::vector<Vec2f>& trail = thief.mTrail;
			for (size_t k = trail.size(); k-- > (size_t)steps; )
				trail[k] = trail[k - (size_t)steps];
			for (int k = 0; k < steps; ++k)
				trail[(size_t)k] = head - way * ((float)k / (float)steps);
		}

		int VaultDefense::getWarning() const
		{
			return std::max(34 - mHeist / 4, 24);
		}

		bool VaultDefense::wantsToAttack(const Thief& thief) const
		{
			const Costume& costume = getCostumeOf(thief);
			const float dx = mPlayer.mX - thief.mX;
			const float dy = mPlayer.mY - thief.mY;
			const bool ahead = (dx > 0.0f) == thief.mToRight;
			const bool coming = (thief.mState == State::COMING);
			switch (costume.mAttack)
			{
				case Attack::DASH:		return coming && std::fabs(thief.mGoal - thief.mX) > 60.0f && (thief.mOnFloor || isFlying(thief));
				case Attack::SWOOP:		return coming && dy > 14.0f && std::fabs(dx) < 130.0f;
				case Attack::THROW:		return std::fabs(dx) > 34.0f;
				case Attack::SHOOT:		return ahead && std::fabs(dx) > 34.0f;
				case Attack::FLAMES:	return std::fabs(dx) < 120.0f;
				case Attack::ORBIT:		return costume.mBadnik == 19 && thief.mStars > 0 && std::fabs(dx) > 26.0f && std::fabs(dy) < 40.0f;
				case Attack::PUFF:		return true;
				case Attack::SHELL:		return !thief.mLaunched && std::fabs(dx) > 24.0f;
				case Attack::BEAM:		return std::fabs(dx) < 34.0f && ((costume.mBadnik == 14) ? (thief.mOnFloor && thief.mLoot == 0) : (dy > 0.0f));
				case Attack::TAIL:		return ahead && std::fabs(dx) < 72.0f && std::fabs(dy) < 50.0f;
				case Attack::BOMB:		return coming && std::fabs(dx) < 44.0f && std::fabs(dy) < 50.0f;
				case Attack::BALL:		return ahead && std::fabs(dx) < 86.0f && std::fabs(dy) < 60.0f;
				case Attack::CHAINS:	return std::fabs(dx) < 44.0f;
				default:				return false;
			}
		}

		void VaultDefense::stopAttack(Thief& thief)
		{
			// Better robbers do it more often
			if (getCostumeOf(thief).mAttack == Attack::SPLASH)
				return;
			thief.mAttack = 0;
			thief.mAttackTicks = 0;
			thief.mAttackIn = std::max(170 - mHeist * 4, 70) + random(60);
		}

		void VaultDefense::launch(const Thief& thief, const Vec2f& position, const Vec2f& speed, float gravity, int first, int count)
		{
			Shot shot;
			shot.mBadnik = getPicture(thief).mIndex;
			shot.mRole = (uint8)thief.mRole;
			shot.mVariant = (uint8)thief.mVariant;
			shot.mFirst = (int8)first;
			shot.mCount = (uint8)count;
			shot.mPosition = position;
			shot.mSpeed = speed;
			shot.mGravity = gravity;
			mShots.push_back(shot);
		}

		void VaultDefense::explode(Thief& thief)
		{
			// Nobody gets points for that one
			for (int k = 0; k < 4; ++k)
			{
				Blast blast;
				blast.mX = thief.mX + (float)((k * 13) % 29 - 14);
				blast.mY = thief.mY + (float)((k * 17) % 23 - 12);
				blast.mTicks = -k * 4;
				mBlasts.push_back(blast);
				launch(thief, Vec2f(thief.mX, thief.mY - 4.0f), Vec2f(((k & 1) ? 1.0f : -1.0f) * ((k < 2) ? 2.4f : 1.2f), (k < 2) ? -2.6f : -3.9f), 0.16f, 1 + k, 1);
			}
			spillRings(thief, thief.mLoot, 0.9f, 3.2f);
			thief.mState = State::GONE;
			playSound(SFX_BOSS_HIT);
			mBank->shake(10);
			if (random(2) == 0)
				mBank->say("KABOOM! That one did it all by itself!");
		}

		float VaultDefense::stepAttack(Thief& thief)
		{
			const Costume& costume = getCostumeOf(thief);
			if (costume.mAttack == Attack::NONE)
				return 1.0f;
			if (costume.mAttack == Attack::SPLASH)
			{
				// Sand flies wherever it comes out of the floor, or goes back in
				if (thief.mOnFloor && thief.mSpeedY < 0.0f && thief.mState != State::GRABBING && thief.mAttackTicks >= SPLASH_TICKS)
				{
					thief.mAttackTicks = 0;
					thief.mAim = Vec2f(thief.mX, FLOOR);
					if (thief.mX > 0.0f && thief.mX < 320.0f)
						playSound(SFX_SAND);
				}
				++thief.mAttackTicks;
				return 1.0f;
			}
			if (thief.mState != State::COMING && thief.mState != State::FLEEING)
			{
				if (thief.mAttack != 0)
					stopAttack(thief);
				return 1.0f;
			}

			const float way = thief.mToRight ? 1.0f : -1.0f;
			if (thief.mAttack == 0)
			{
				thief.mAttackIn = std::max(thief.mAttackIn - 1, 0);
				if (thief.mAttackIn > 0 || mPhase != Phase::PLAYING || thief.mFlash > 0 || mPlayer.mMode == Mode::HURT || thief.mX < 26.0f || thief.mX > 294.0f || !wantsToAttack(thief))
					return 1.0f;
				if (costume.mAttack != Attack::PUFF && costume.mAttack != Attack::BOMB)
				{
					// Not all of them at once
					int others = 0;
					for (const Thief& other : mThieves)
						others += (other.mAttack > 0 && getCostumeOf(other).mAttack != Attack::PUFF) ? 1 : 0;
					if (others >= 1 + std::min(mHeist / 5, 3))
						return 1.0f;
				}
				thief.mAttack = 1;
				thief.mAttackTicks = 0;
				if (!mSawAttack)
				{
					mSawAttack = true;
					mBank->say("They attack now?! Who taught them... oh. OH.");
				}
			}

			const int ticks = ++thief.mAttackTicks;
			const auto begin = [&thief](uint8 sfx)
			{
				thief.mAttack = 2;
				thief.mAttackTicks = 0;
				if (sfx != 0)
					playSound(sfx);
			};
			if (thief.mAttack == 1)
			{
				const int warning = (costume.mAttack == Attack::PUFF || costume.mAttack == Attack::FLAMES) ? 16 : (costume.mAttack == Attack::BOMB) ? 54 : getWarning();
				if (costume.mAttack == Attack::THROW || costume.mAttack == Attack::ORBIT)
					thief.mToRight = (mPlayer.mX > thief.mX);
				if (ticks < warning)
					return (costume.mAttack == Attack::PUFF || costume.mAttack == Attack::FLAMES) ? 1.0f : 0.0f;
				switch (costume.mAttack)
				{
					case Attack::DASH:
						begin(SFX_ROLL);
						break;
					case Attack::SWOOP:
						thief.mAim = Vec2f(clamp(mPlayer.mX, 20.0f, 300.0f), std::min(mPlayer.mY, FLOOR - 14.0f));
						begin(SFX_ROLL);
						break;
					case Attack::THROW:
					{
						// So that it comes down where the player is now
						const bool isMushroom = (costume.mBadnik == 25);
						const Vec2f from = getOrigin(thief) + (isMushroom ? Vec2f(0.0f, -16.0f) : Vec2f(way * 24.0f, -20.0f)) * ((float)thief.mSize * 0.5f);
						const float gravity = 0.1f;
						const float up = isMushroom ? -2.6f : -2.2f;
						const float height = std::max(mPlayer.mY - from.y, -20.0f);
						const float time = (-up + std::sqrt(std::max(up * up + 2.0f * gravity * height, 0.0f))) / gravity;
						launch(thief, from, Vec2f(clamp((mPlayer.mX - from.x) / std::max(time, 1.0f), -3.4f, 3.4f), up), gravity, 2, isMushroom ? 8 : 4);
						thief.mAim = from;
						begin(isMushroom ? SFX_THROW : SFX_SHOT);
						break;
					}
					case Attack::SHOOT:
					{
						const Vec2f origin = getOrigin(thief);
						launch(thief, origin + Vec2f(way * 40.0f, -4.0f), Vec2f(way * 3.2f, 0.0f), 0.0f, 2, 1);
						begin(SFX_SHOT);
						break;
					}
					case Attack::ORBIT:
						launch(thief, getStar(thief, thief.mStars - 1), Vec2f(way * 2.3f, clamp((mPlayer.mY - thief.mY) * 0.02f, -0.5f, 0.6f)), 0.0f, 0, 1);
						--thief.mStars;
						begin(SFX_THROW);
						break;
					case Attack::SHELL:
					{
						// Up it goes, and down again
						const float up = -4.6f;
						const float gravity = 0.13f;
						const float time = -2.0f * up / gravity;
						launch(thief, getOrigin(thief) + Vec2f(way * -4.0f, -4.0f), Vec2f(clamp((mPlayer.mX - thief.mX) / time, -2.4f, 2.4f), up), gravity, 0, 1);
						thief.mLaunched = true;
						begin(SFX_SHOT);
						break;
					}
					case Attack::BOMB:
						explode(thief);
						return 0.0f;
					case Attack::FLAMES:	begin(SFX_FIRE);  break;
					case Attack::BEAM:
						thief.mAim = Vec2f(thief.mX, thief.mY);
						begin(SFX_ZAP);
						break;
					case Attack::TAIL:		begin(SFX_THROW);  break;
					case Attack::BALL:		begin(SFX_BALL);  break;
					case Attack::CHAINS:	begin(SFX_CHAIN);  break;
					default:				begin(0);  break;
				}
				return (costume.mAttack == Attack::PUFF || costume.mAttack == Attack::FLAMES) ? 1.0f : 0.0f;
			}

			switch (costume.mAttack)
			{
				case Attack::DASH:
					if (ticks >= DASH_TICKS || std::fabs(thief.mGoal - thief.mX) < 14.0f)
						stopAttack(thief);
					return 2.7f;

				case Attack::SWOOP:
				{
					const Vec2f to = thief.mAim - Vec2f(thief.mX, thief.mY);
					const float distance = std::sqrt(to.x * to.x + to.y * to.y);
					const float speed = std::min(1.9f * getSpeed(), 3.2f);
					if (ticks >= SWOOP_TICKS || distance <= speed)
					{
						stopAttack(thief);
						return 1.0f;
					}
					thief.mX += to.x * speed / distance;
					thief.mY += to.y * speed / distance;
					if (std::fabs(to.x) > 2.0f)
						thief.mToRight = (to.x > 0.0f);
					return -1.0f;
				}

				case Attack::FLAMES:
					if (ticks >= FLAME_TICKS)
						stopAttack(thief);
					return 1.0f;
				case Attack::PUFF:
					if (ticks >= PUFF_TICKS)
						stopAttack(thief);
					return 1.0f;
				case Attack::BEAM:
					if (costume.mBadnik == 14)
					{
						// To the ceiling, faster than anyone can see, and back
						thief.mY = (ticks >= 4 && ticks < CLING_TICKS - 10) ? (CEILING + getHalf(thief)) : thief.mAim.y;
						if (ticks == CLING_TICKS - BOLT_TICKS)
							playSound(SFX_ZAP);
						if (ticks >= CLING_TICKS)
							stopAttack(thief);
						return 0.0f;
					}
					if (ticks >= BEAM_TICKS)
						stopAttack(thief);
					return 0.0f;
				case Attack::TAIL:
					if (ticks >= TAIL_TICKS)
						stopAttack(thief);
					return 0.0f;
				case Attack::BALL:
					if (ticks >= BALL_TICKS)
						stopAttack(thief);
					return 0.0f;
				case Attack::CHAINS:
					if (ticks >= CHAIN_TICKS)
						stopAttack(thief);
					return 0.3f;
				default:
					if (ticks >= REST_TICKS)
						stopAttack(thief);
					return 0.0f;
			}
		}


		// ----- What hurts -----

		int VaultDefense::getHazards(const Thief& thief, Hazard (&outHazards)[8]) const
		{
			if (thief.mRole == Role::SPECIAL && isMachine())
				return getMachineHazards(thief, outHazards);
			const Costume& costume = getCostumeOf(thief);
			const float scale = (float)thief.mSize * 0.5f;
			int count = 0;
			const auto add = [&](const Vec2f& position, float halfWidth, float halfHeight, bool harmlessToBalls = false)
			{
				if (count < 8)
					outHazards[count++] = Hazard { position, halfWidth * scale, halfHeight * scale, harmlessToBalls };
			};
			if (costume.mAttack == Attack::ORBIT)
			{
				for (int k = 0; k < thief.mStars; ++k)
					add(getStar(thief, k), 5.0f, 5.0f, true);
			}
			else if (costume.mAttack == Attack::BALL)
			{
				add(getBall(thief), 9.0f, 9.0f, thief.mAttack != 2);
			}
			if (thief.mAttack != 2)
				return count;
			switch (costume.mAttack)
			{
				case Attack::FLAMES:
				{
					const int segments = std::min(getSegments(thief), 3);
					for (int k = 0; k < segments; ++k)
						add(getSegment(thief, k) + Vec2f(0.0f, (costume.mBadnik == 33) ? -14.0f * scale : 0.0f), 9.0f, (costume.mBadnik == 33) ? 6.0f : 14.0f);
					break;
				}
				case Attack::BEAM:
				{
					if (costume.mBadnik == 14)
					{
						if (thief.mAttackTicks < BOLT_TICKS || thief.mAttackTicks > CLING_TICKS - BOLT_TICKS)
							add(Vec2f(thief.mX, (CEILING + FLOOR) * 0.5f), 5.0f, (FLOOR - CEILING) * 0.5f / scale);
						break;
					}
					const Vec2f from = getOrigin(thief) + Vec2f(0.0f, 14.0f * scale);
					if (thief.mAttackTicks > 3)
						add(Vec2f(from.x, (from.y + FLOOR) * 0.5f), 5.0f, (FLOOR - from.y) * 0.5f / scale);
					break;
				}
				case Attack::TAIL:
					add(getBall(thief), 7.0f, 7.0f);
					break;
				case Attack::CHAINS:
				{
					const float reach = getChain(thief);
					const Vec2f origin = getOrigin(thief);
					add(origin + Vec2f(0.0f, (18.0f + reach * 0.5f) * scale), 3.0f, 6.0f + reach * 0.5f);
					add(origin - Vec2f(0.0f, (18.0f + reach * 0.5f) * scale), 3.0f, 6.0f + reach * 0.5f);
					break;
				}
				default:
					break;
			}
			return count;
		}

		float VaultDefense::getChain(const Thief& thief) const
		{
			if (thief.mAttack != 2)
				return 0.0f;
			const float ticks = (float)thief.mAttackTicks;
			return saturate(std::min(ticks / 9.0f, ((float)CHAIN_TICKS - ticks) / 14.0f)) * CHAIN_LENGTH;
		}

		void VaultDefense::checkHazards()
		{
			if (mPhase != Phase::PLAYING || isStarry() || mPlayer.mMode == Mode::HURT || mPlayer.mSafe > 0)
				return;
			const bool isBall = (mPlayer.mMode == Mode::BALL || mPlayer.mMode == Mode::CHARGE);
			if (isBall && has(heists::Perk::MEGA))
				return;
			const float halfHeight = (isBall || mPlayer.mDucking || mPlayer.mMode == Mode::GLIDING) ? 9.0f : 15.0f;
			const float y = mPlayer.mDucking ? (mPlayer.mY + 7.0f) : mPlayer.mY;
			for (const Thief& thief : mThieves)
			{
				if (thief.mState >= State::BEATEN || thief.mFlash > 0)
					continue;
				Hazard hazards[8];
				const int count = getHazards(thief, hazards);
				for (int k = 0; k < count; ++k)
				{
					const Hazard& hazard = hazards[k];
					if (std::fabs(hazard.mPosition.x - mPlayer.mX) > hazard.mHalfWidth + 6.0f || std::fabs(hazard.mPosition.y - y) > hazard.mHalfHeight + halfHeight || (hazard.mHarmlessToBalls && isBall))
						continue;
					if (has(heists::Perk::FIRE) && getCostumeOf(thief).mAttack == Attack::FLAMES)
						continue;		// Fire doesn't mind fire
					if (!shieldHolds(hazard.mPosition.x))
						hurt(hazard.mPosition.x);
					return;
				}
			}
		}


		// ----- What it looks like -----

		void VaultDefense::drawExtra(Canvas& canvas, const Thief& thief, int index, const Vec2f& position, bool flip, int flash) const
		{
			const SpriteFrame* frame = getExtra(thief, index);
			if (nullptr != frame)
				drawSprite(canvas, *frame, roundToInt(position.x), roundToInt(position.y), flip, flash, thief.mSize);
		}

		void VaultDefense::drawAttack(Canvas& canvas, const Thief& thief, bool inFront) const
		{
			const Costume& costume = getCostumeOf(thief);
			if (costume.mBadnik < 0)
				return;
			const bool flip = thief.mToRight;
			const float way = flip ? 1.0f : -1.0f;
			const float scale = (float)thief.mSize * 0.5f;
			const Vec2f origin = getOrigin(thief);
			const int ticks = thief.mAttackTicks;
			const int flash = (thief.mFlash > 0 && (thief.mFlash / 3) % 2 == 0) ? 180 : 0;

			if (!inFront)
			{
				// The body, from its end to the head
				for (int k = getSegments(thief) - 1; k >= 0; --k)
				{
					const Vec2f position = getSegment(thief, k);
					const bool before = (k == 0) ? (origin.x > getSegment(thief, 0).x) : (getSegment(thief, k - 1).x > getSegment(thief, k).x);
					const int frame = (costume.mBadnik == 3) ? ((k >= 3) ? 1 : 0) : (costume.mBadnik == 33) ? ((mTick / 8 + k) % 2) : (costume.mBadnik == 5) ? ((mTick / 3) % 3) : 0;
					drawExtra(canvas, thief, frame, position, before, flash);
					if (costume.mAttack == Attack::FLAMES && thief.mAttack == 2 && k < 3)
					{
						const int part = (ticks < 5 || ticks > FLAME_TICKS - 5) ? 4 : ((ticks / 4 + k) % 2 == 0) ? 2 : 3;
						drawExtra(canvas, thief, part, position + Vec2f(0.0f, (costume.mBadnik == 33) ? -14.0f * scale : 0.0f), before);
					}
				}
			}

			switch (costume.mAttack)
			{
				case Attack::DASH:
					if (!inFront && costume.mBadnik == 1 && (thief.mAttack == 1 || (thief.mAttack == 2 && ticks < 20)))
						drawExtra(canvas, thief, (mTick / 4) % 4, origin + Vec2f(way * -14.0f, 8.0f) * scale, flip);
					break;

				case Attack::THROW:
					if (inFront && costume.mBadnik == 17 && thief.mAttack == 2)
						drawExtra(canvas, thief, (ticks < 6) ? 1 : 0, thief.mAim, flip);
					break;

				case Attack::ORBIT:
					if (inFront)
					{
						for (int k = 0; k < thief.mStars; ++k)
							drawExtra(canvas, thief, 0, getStar(thief, k), false, (thief.mAttack == 1 && k == thief.mStars - 1 && (mTick / 3) % 2 == 0) ? 160 : flash);
					}
					break;

				case Attack::SHELL:
					if (!inFront && !thief.mLaunched)
					{
						const float shake = (thief.mAttack == 1) ? (float)((mTick / 2) % 2) : 0.0f;
						drawExtra(canvas, thief, 0, origin + Vec2f(way * -4.0f + shake, 0.0f) * scale, flip, flash);
						if (thief.mAttack == 1)
							drawExtra(canvas, thief, 1 + (mTick / 3) % 3, origin + Vec2f(0.0f, 14.0f) * scale, flip);
					}
					break;

				case Attack::BEAM:
				{
					const bool isLaser = (costume.mBadnik == 23);
					if (isLaser && inFront && thief.mAttack > 0 && (mTick / 3) % 2 == 0)
						drawExtra(canvas, thief, 0, origin + Vec2f(0.0f, 12.0f) * scale, flip);
					if (inFront || thief.mAttack != 2 || (!isLaser && ticks >= BOLT_TICKS && ticks <= CLING_TICKS - BOLT_TICKS))
						break;
					// Down to the floor, however far that is
					const SpriteFrame* frame = getExtra(thief, isLaser ? ((ticks < 4 || ticks > BEAM_TICKS - 4) ? 3 : (1 + (mTick / 3) % 2)) : (1 + (mTick / 2) % 3));
					if (nullptr == frame)
						break;
					const Bitmap& bitmap = frame->mBitmap;
					const int top = isLaser ? roundToInt(origin.y + 16.0f * scale) : (int)CEILING;
					const int bottom = std::min((int)FLOOR, (isLaser && ticks < 5) ? (top + ticks * 24) : (int)FLOOR);
					const int left = roundToInt(origin.x) - frame->mOrigin.x;
					for (int y = top; y < bottom; ++y)
					{
						for (int x = 0; x < bitmap.getWidth(); ++x)
						{
							const uint32 pixel = bitmap.getPixel(x, (y - top) % bitmap.getHeight());
							if ((pixel >> 24) != 0)
								canvas.blend(left + x, y, pixel, 255);
						}
					}
					break;
				}

				case Attack::TAIL:
				{
					if (inFront)
						break;
					// From its back in a bow to the sting
					const Vec2f from = origin + Vec2f(way * -16.0f, -13.0f) * scale;
					const Vec2f to = getBall(thief);
					const float bow = (thief.mAttack == 2) ? 14.0f : 4.0f;
					for (int k = 0; k < SKORP_LINKS; ++k)
					{
						const float part = (float)k / (float)SKORP_LINKS;
						const float around = std::sin(part * 3.1415927f);
						drawExtra(canvas, thief, 0, from + (to - from) * part + Vec2f(way * -around * ((thief.mAttack == 2) ? 0.0f : 9.0f), -around * bow) * scale, flip, flash);
					}
					drawExtra(canvas, thief, 1, to, flip, (thief.mAttack == 1 && (mTick / 3) % 2 == 0) ? 160 : flash);
					break;
				}

				case Attack::BALL:
				{
					const Vec2f ball = getBall(thief);
					if (inFront != (std::sin((float)thief.mTicks * 0.06f) > 0.0f) && thief.mAttack != 2)
						break;			// Around its tip
					if (thief.mAttack == 2 && !inFront)
						break;
					drawExtra(canvas, thief, (thief.mAttack == 2) ? 0 : (std::sin((float)thief.mTicks * 0.06f) > 0.0f) ? 0 : 1, ball, flip, (thief.mAttack == 1 && (mTick / 3) % 2 == 0) ? 160 : flash);
					break;
				}

				case Attack::CHAINS:
				{
					if (inFront)
						break;
					const float reach = getChain(thief);
					const float shake = (thief.mAttack == 1) ? (float)((mTick / 2) % 2) : 0.0f;
					const SpriteFrame* point = getExtra(thief, 0);
					const SpriteFrame* chain = getExtra(thief, 1);
					if (nullptr == point || nullptr == chain)
						break;
					// The upper one is the same, upside down
					const auto drawUpright = [&](const SpriteFrame& frame, int x, int y, bool upsideDown, int first, int count)
					{
						const Bitmap& bitmap = frame.mBitmap;
						for (int row = 0; row < count; ++row)
						{
							for (int column = 0; column < bitmap.getWidth(); ++column)
							{
								const uint32 pixel = bitmap.getPixel(column, (first + row) % bitmap.getHeight());
								if ((pixel >> 24) != 0)
									canvas.blend(x - frame.mOrigin.x + column, upsideDown ? (y - row) : (y + row), pixel, 255);
							}
						}
					};
					const int x = roundToInt(origin.x + shake);
					const int from = roundToInt(14.0f * scale);
					const int length = roundToInt(reach * scale);
					for (const bool upsideDown : { false, true })
					{
						const int side = upsideDown ? -1 : 1;
						const int y = roundToInt(origin.y) + side * from;
						drawUpright(*chain, x, y, upsideDown, chain->mBitmap.getHeight() * 8 - length, length);
						drawUpright(*point, x, y + side * length, upsideDown, 0, point->mBitmap.getHeight());
					}
					break;
				}

				case Attack::SPLASH:
					if (inFront && ticks < SPLASH_TICKS && thief.mState != State::GRABBING)
						drawExtra(canvas, thief, 1 + std::min(ticks * 4 / SPLASH_TICKS, 3), thief.mAim + Vec2f(0.0f, -8.0f) * scale, false);
					break;

				default:
					break;
			}
		}
	}
}

#endif
