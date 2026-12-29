/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: two of the pranks (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSDropPranks.h"
#include "sonic3air/data/N3DSClassicBadniks.h"
#include "sonic3air/data/N3DSMadeGuests.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/menu/N3DSGearSounds.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace droppranks
	{
		namespace
		{
			using namespace pranktools;
			using gearsounds::Sound;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			float getSpeed()			{ return (float)(int16)emu().readMemory16(0xffffb018) / 256.0f; }
			bool isFacingLeft()			{ return (emu().readMemory8(0xffffb02a) & 0x01) != 0; }

			struct Peel
			{
				enum class Phase { FALLING, LYING, FLYING_OFF };
				Phase mPhase = Phase::FALLING;
				Vec2f mPosition;		// Its lower edge
				Vec2f mSpeed;
				float mAngle = 0.0f;
				int mTicks = 0;
			};
			std::vector<Peel> gPeels;
			const int PEEL_STEP = 85;
			const size_t MOST_PEELS = 7;

			struct Parachute
			{
				int mKind = 0;			// From CLASSIC on, it's one from Sonic 1
				Vec2f mPosition;		// The feet of whoever hangs on it
				float mStartX = 0.0f;
				int mTicks = 0;
				int mLanded = 0;		// Ticks since then
				int mHeight = 0;
				bool mWasFree = false;	// Not in the middle of some wall any more
			};
			std::vector<Parachute> gParachutes;
			const int FIRST_BADNIK = 80;
			const int BADNIK_STEP = 190;
			const int NUM_BADNIKS = 6;
			const int CLASSIC = 1000;
			int gFirstClassic = 0;
			int gNumClassic = 0;
			const float HOVER = 44.0f;	// Those that fly let go up there

			Kind gKind = Kind::NONE;
			madeact::Act gOwnAct;		// Only for the kinds of badniks, in one of the game's own acts
			bool gIsOwnAct = false;
			int gLanded = 0;
			uint32 gRandom = 1;

			int roll(int count)
			{
				gRandom = gRandom * 1103515245 + 12345;
				return (int)((gRandom >> 16) % (uint32)count);
			}

			void prepareBadniks()
			{
				gIsOwnAct = !madezone::isInstalled();
				if (!gIsOwnAct)
					return;			// There are some already
				// Those that get along everywhere, whatever the ground looks like
				static const uint8 WALKERS[8] = { 1, 2, 12, 16, 17, 18, 22, 29 };
				static const uint8 FLIERS[6] = { 5, 15, 24, 27, 28, 21 };
				gOwnAct = madeact::Act();
				for (uint8_t& kind : gOwnAct.mGuestKinds)
					kind = 0xff;
				gOwnAct.mSeed = gRandom;
				gOwnAct.mGuestKinds[0] = WALKERS[roll(4)];
				gOwnAct.mGuestKinds[1] = FLIERS[roll(6)];
				gOwnAct.mGuestKinds[2] = WALKERS[4 + roll(4)];
				madeguests::prepare(gOwnAct);
			}

			void dropPeel()
			{
				const Vec2f character = getCharacter();
				Peel peel;
				// Where they're about to be; and sometimes just where it isn't expected
				const float ahead = std::max(std::fabs(getSpeed()) * 42.0f, 50.0f) + (float)roll(70);
				peel.mPosition = Vec2f(character.x + (isFacingLeft() ? -ahead : ahead), (float)(int16)emu().readMemory16(0xffffee84) - 12.0f);
				peel.mSpeed = Vec2f((float)(roll(11) - 5) * 0.1f, 1.5f);
				// Not into the ceiling
				float y = character.y - 24.0f;
				while (y > peel.mPosition.y && !robotnikraid::isSolid(roundToInt(peel.mPosition.x), roundToInt(y)))
					y -= 8.0f;
				peel.mPosition.y = std::max(peel.mPosition.y, y + 10.0f);
				if (robotnikraid::isSolid(roundToInt(peel.mPosition.x), roundToInt(peel.mPosition.y)))
					return;
				if (gPeels.size() >= MOST_PEELS)
					gPeels.erase(gPeels.begin());
				gPeels.push_back(peel);
				gearsounds::play(Sound::TAP);
			}

			bool updatePeels(int left)
			{
				bool slipped = false;
				const Vec2f character = getCharacter();
				for (Peel& peel : gPeels)
				{
					++peel.mTicks;
					if (peel.mPhase == Peel::Phase::LYING)
					{
						if (left < 30 || slipped || std::fabs(character.x - peel.mPosition.x) > 11.0f || std::fabs(character.y + 16.0f - peel.mPosition.y) > 14.0f)
							continue;
						if (!isOnGround() || isRolling() || !isFree() || isUntouchable() || (emu().readMemory8(0xffffb02a) & 0x08) != 0)
							continue;
						// Whoooops
						slipped = true;
						const float speed = getSpeed();
						const bool toLeft = (std::fabs(speed) > 0.3f) ? (speed < 0.0f) : isFacingLeft();
						const float power = clamp(std::fabs(speed) * 0.9f + 1.2f, 2.0f, 7.0f);
						push(toLeft ? -power : power, -5.2f, true);
						protect(100);
						peel.mPhase = Peel::Phase::FLYING_OFF;
						peel.mTicks = 0;
						peel.mSpeed = Vec2f(toLeft ? 2.6f : -2.6f, -4.5f);
						gearsounds::play(Sound::SQUEAK);
						playSound(0xb1);
						continue;
					}
					peel.mSpeed.y = std::min(peel.mSpeed.y + 0.13f, 4.5f);
					peel.mPosition += peel.mSpeed;
					peel.mAngle += peel.mSpeed.x * 0.09f + 0.05f;
					if (peel.mPhase == Peel::Phase::FALLING && robotnikraid::isSolid(roundToInt(peel.mPosition.x), roundToInt(peel.mPosition.y)))
					{
						float ground = peel.mPosition.y;
						if (findGround(roundToInt(peel.mPosition.x), roundToInt(peel.mPosition.y) - 10, 14, ground))
							peel.mPosition.y = ground;
						peel.mPhase = Peel::Phase::LYING;
						peel.mTicks = 0;
						peel.mAngle = 0.0f;
						gearsounds::play(Sound::SQUEAK_STEP);
					}
				}
				gPeels.erase(std::remove_if(gPeels.begin(), gPeels.end(), [&](const Peel& peel)
				{
					return (peel.mPhase != Peel::Phase::LYING && peel.mTicks > 260) || std::fabs(peel.mPosition.x - character.x) > 1400.0f;
				}), gPeels.end());
				return slipped;
			}

			void dropBadnik()
			{
				// Every other one is a guest from the first game
				const bool isClassic = ((gNumClassic + gFirstClassic) & 1) != 0;
				int kind = roll(madeact::Act::NUM_GUEST_KINDS);
				for (int tries = 0; tries < madeact::Act::NUM_GUEST_KINDS && !madeguests::isReadyToDrop(kind); ++tries)
					kind = (kind + 1) % madeact::Act::NUM_GUEST_KINDS;
				if (isClassic || !madeguests::isReadyToDrop(kind))
					kind = CLASSIC + (gFirstClassic + (gNumClassic / 2) * 3) % classicbadniks::NUM_KINDS;		// A different one each time
				++gNumClassic;
				Parachute parachute;
				parachute.mKind = kind;
				const float ahead = clamp(getSpeed() * 60.0f, -300.0f, 300.0f) + (isFacingLeft() ? -1.0f : 1.0f) * (float)(70 + roll(60));
				parachute.mStartX = getCharacter().x + ahead;
				parachute.mPosition = Vec2f(parachute.mStartX, (float)(int16)emu().readMemory16(0xffffee84) - 10.0f);
				gParachutes.push_back(parachute);
				gearsounds::play(Sound::SEND);
			}

			bool updateParachutes(int left)
			{
				bool landed = false;
				const Vec2f character = getCharacter();
				for (Parachute& parachute : gParachutes)
				{
					if (parachute.mLanded > 0)
					{
						++parachute.mLanded;
						continue;
					}
					++parachute.mTicks;
					parachute.mPosition.x = parachute.mStartX + std::sin((float)parachute.mTicks * 0.05f) * 9.0f;
					parachute.mPosition.y += 1.7f;
					const float below = ((parachute.mKind >= CLASSIC) ? classicbadniks::isFlying(parachute.mKind - CLASSIC) : madeguests::isFlying(parachute.mKind)) ? HOVER : 0.0f;
					const bool isSolid = robotnikraid::isSolid(roundToInt(parachute.mPosition.x), roundToInt(parachute.mPosition.y + below));
					parachute.mWasFree |= !isSolid;
					if (!isSolid || !parachute.mWasFree || parachute.mPosition.y < character.y - 150.0f || left < 60)
						continue;
					float ground = parachute.mPosition.y + below;
					findGround(roundToInt(parachute.mPosition.x), roundToInt(ground) - 10, 14, ground);
					if (parachute.mKind >= CLASSIC)
						classicbadniks::drop(parachute.mKind - CLASSIC, parachute.mPosition.x, ground - below);
					else
						madeguests::drop(parachute.mKind, roundToInt(parachute.mPosition.x), roundToInt(ground));
					parachute.mPosition.y = ground - below;
					parachute.mLanded = 1;
					gearsounds::play(Sound::TAP);
					landed = true;
				}
				gParachutes.erase(std::remove_if(gParachutes.begin(), gParachutes.end(), [&](const Parachute& parachute)
				{
					return parachute.mLanded > 40 || parachute.mPosition.y > character.y + 320.0f || std::fabs(parachute.mPosition.x - character.x) > 700.0f;
				}), gParachutes.end());
				return landed;
			}
		}

		void start(Kind kind)
		{
			stop();
			gKind = kind;
			gLanded = 0;
			gRandom = (uint32)(svcGetSystemTick() >> 6) | 1;
			visitjobs::preparePictures();
			if (kind == Kind::BADNIKS)
			{
				prepareBadniks();
				classicbadniks::prepare();
				gFirstClassic = roll(classicbadniks::NUM_KINDS);
				gNumClassic = 0;
			}
		}

		bool update(int frame, int left)
		{
			if (gKind == Kind::BANANAS)
			{
				if (frame >= 60 && left > 200 && (frame - 60) % PEEL_STEP == 0)
					dropPeel();
				return updatePeels(left);
			}
			if (gKind != Kind::BADNIKS)
				return false;
			if (frame >= FIRST_BADNIK && (frame - FIRST_BADNIK) % BADNIK_STEP == 0 && (frame - FIRST_BADNIK) / BADNIK_STEP < NUM_BADNIKS)
				dropBadnik();
			const bool landed = updateParachutes(left);
			if (gIsOwnAct)
				madeguests::update(gOwnAct);
			classicbadniks::update();
			if (left == 1)
			{
				madeguests::removeDropped();		// In a puff of smoke
				classicbadniks::clear(true);
			}
			return landed;
		}

		void draw(int left)
		{
			const Vec2i camera(emu().readMemory16(0xffffee80), (int16)emu().readMemory16(0xffffee84));
			if (gKind == Kind::BANANAS)
			{
				const Color color(1.0f, 1.0f, 1.0f, saturate((float)left / 30.0f));
				for (const Peel& peel : gPeels)
				{
					const bool isLying = (peel.mPhase == Peel::Phase::LYING);
					const float squash = isLying ? 0.3f * std::max(1.0f - (float)peel.mTicks / 12.0f, 0.0f) : 0.0f;
					visitjobs::drawPicture(visitjobs::BANANA, peel.mPosition.x, peel.mPosition.y + 1.0f, isLying ? 0x9b20 : 0x9e13, color, peel.mAngle, Vec2f(1.25f + squash, 1.25f - squash));
				}
			}
			else if (gKind == Kind::BADNIKS)
			{
				if (gIsOwnAct)
					madeguests::draw(gOwnAct, camera.x, camera.y);
				classicbadniks::draw();
				for (Parachute& parachute : gParachutes)
				{
					const Vec2f& p = parachute.mPosition;
					if (parachute.mLanded == 0)
						parachute.mHeight = (parachute.mKind >= CLASSIC) ? classicbadniks::drawFalling(parachute.mKind - CLASSIC, roundToInt(p.x) - camera.x, roundToInt(p.y) - camera.y, 0x9e10) : madeguests::drawFalling(parachute.mKind, roundToInt(p.x) - camera.x, roundToInt(p.y) - camera.y, 0x9e10);
					// It folds up and is gone
					const float share = (float)parachute.mLanded / 40.0f;
					visitjobs::drawPicture(visitjobs::PARACHUTE, p.x + share * 14.0f, p.y - (float)parachute.mHeight * (1.0f - share) + 4.0f, 0x9e0f, Color(1.0f, 1.0f, 1.0f, saturate((1.0f - share) * 2.0f)),
										   std::cos((float)parachute.mTicks * 0.05f) * -0.12f + share * 0.6f, Vec2f(1.3f + share * 0.4f, 1.3f * (1.0f - share * 0.7f)));
				}
			}
		}

		void stop()
		{
			if (gKind == Kind::BADNIKS)
			{
				// The Act Machine may have taken over meanwhile, with badniks of its own
				if (gIsOwnAct && !madezone::isInstalled())
					madeguests::clear();
				else
					madeguests::removeDropped();
				classicbadniks::clear(false);
			}
			gKind = Kind::NONE;
			gPeels.clear();
			gParachutes.clear();
		}
	}
}

#endif
