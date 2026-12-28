/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: somebody who comes along for a while, controlled by the console
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSPartner.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSCharacterSwap.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSPetFollower.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/helper/GameUtils.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <deque>
#include <3ds.h>


namespace n3ds
{
	namespace partner
	{
		namespace
		{
			// Where the character went. That's the way to follow: whatever they got over or through, others will, too
			struct Step
			{
				Vec2f mFeet;
				uint8 mFlags = 0;			// As in the game: 0x01 facing left, 0x02 in the air, 0x04 rolling
				uint8 mRotation = 0;
				bool mInFront = false;
			};
			enum class Mode { FOLLOWS, JUMPS, LEAVES };

			const size_t MAX_WAY = 200;
			const int BEHIND = 16;					// Frames, as Tails
			const int BOP_EVERY = 150;
			const float BOP_REACH = 130.0f;
			const int CHEER_AFTER = 5 * 60;
			const uint8 SFX_JUMP = 0x62;

			bool gActive = false;
			bool gVisible = false;
			uint8 gCharacter = 0;
			int gLeft = 0;							// Frames
			Mode gMode = Mode::FOLLOWS;
			std::deque<Step> gWay;					// The latest first
			int gBehind = 0;						// Steps
			Vec2f gFeet;
			Vec2f gSpeed;
			uint8 gFlags = 0;
			uint8 gRotation = 0;
			bool gInFront = false;
			bool gCatchesUp = false;
			int gIdle = 0;
			int gAge = 0;
			float gSteps = 0.0f;					// For the feet
			uint16 gAct = 0xffff;
			uint32 gTarget = 0;						// A badnik's address
			uint32 gTargetCode = 0;
			Vec2f gJumpStart;
			int gJumpTicks = 0;
			int gJumpLength = 0;
			int gBopWait = 0;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint8 getOwnCharacter()
			{
				return std::min<uint8>(emu().readMemory8(0xffffb038), 2);
			}

			int getHeight(uint8 character, bool rolling)		// Of the middle above the feet
			{
				return rolling ? 14 : (character == 1) ? 15 : 19;
			}

			Vec2f getUp(uint8 rotation)
			{
				const float angle = (float)rotation / 128.0f * PI_FLOAT;
				return Vec2f(std::sin(angle), -std::cos(angle));
			}

			// Tails has the place right behind them already, when he's there
			float getDistance()		{ return (emu().readMemory32(0xffffb04a) != 0) ? 46.0f : 26.0f; }

			float getLength(const Vec2f& way)	{ return std::sqrt(way.x * way.x + way.y * way.y); }

			const gear::Moves& getMoves()
			{
				return gear::getMoves((gCharacter == 1) ? gear::Character::TAILS : (gCharacter == 2) ? gear::Character::KNUCKLES : gear::Character::SONIC);
			}

			Step readStep()
			{
				Step step;
				step.mFlags = emu().readMemory8(0xffffb02a) & 0x07;
				step.mRotation = emu().readMemory8(0xffffb026);
				step.mInFront = (emu().readMemory8(0xffffb00a) & 0x80) != 0;
				const Vec2f middle((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
				step.mFeet = middle - getUp(step.mRotation) * (float)emu().readMemory8(0xffffb01e);
				return step;
			}

			void restart(const Step& step)
			{
				gWay.clear();
				gWay.push_front(step);
				gBehind = 0;
				// To stand next to them, not inside of them
				if ((step.mFlags & 0x06) == 0 && std::abs((int)(int8)step.mRotation) <= 0x20)
				{
					for (int side = 0; side < 2 && gBehind == 0; ++side)
					{
						const float distance = (((step.mFlags & 0x01) != 0) == (side == 0)) ? (getDistance() + 2.0f) : -(getDistance() + 2.0f);
						const int x = roundToInt(step.mFeet.x + distance);
						const int highest = roundToInt(step.mFeet.y) - 28;
						for (int y = highest; y <= highest + 60; ++y)
						{
							if (robotnikraid::isSolid(x, y))
							{
								if (y > highest && !robotnikraid::isSolid(x, y - 24))
								{
									Step next = step;
									next.mFeet = Vec2f((float)x, (float)y);
									gWay.push_back(next);
									gBehind = 1;
								}
								break;
							}
						}
					}
				}
				gMode = Mode::FOLLOWS;
				gTarget = 0;
				gIdle = 0;
				gBopWait = 90;
				// Out of the sky, next to them
				gFeet = Vec2f(step.mFeet.x + ((step.mFlags & 0x01) ? 70.0f : -70.0f), (float)emu().readMemory16(0xffffee84) - 30.0f);
				gSpeed = Vec2f();
				gCatchesUp = true;
			}

			void updateWay(const Step& step)
			{
				const Vec2f moved = step.mFeet - gWay.front().mFeet;
				if (getLength(moved) >= 1.0f || ((step.mFlags ^ gWay.front().mFlags) & 0x06) != 0)
				{
					gWay.push_front(step);
					if (gWay.size() > MAX_WAY)
						gWay.pop_back();
					gBehind = std::min(gBehind + 1, (int)gWay.size() - 1);
					gIdle = 0;
				}
				else
				{
					++gIdle;
				}

				// Never right on top of them, except where they turn around
				for (int k = 0; k < 2 && gBehind > 0; ++k)
				{
					const bool tooFar = (gBehind > 90);
					const bool wants = (gBehind > BEHIND + k * 12) || (gIdle > 6 && k == 0);
					const bool hasSpace = getLength(gWay[gBehind - 1].mFeet - step.mFeet) > getDistance();
					const bool cannotStay = (gIdle > 6 && (gWay[gBehind].mFlags & 0x02) != 0);		// In the air
					if (tooFar || (wants && hasSpace) || cannotStay)
						--gBehind;
				}
			}

			void updateFollowing()
			{
				const Step& goal = gWay[gBehind];
				const Vec2f way = goal.mFeet - gFeet;
				const float distance = getLength(way);
				const float hurry = std::max(9.0f, std::fabs((float)(int16)emu().readMemory16(0xffffb018) / 256.0f) + 5.0f);
				if (gCatchesUp && distance > hurry)
				{
					gSpeed = way * (hurry / distance);
					gFeet += gSpeed;
					if (std::fabs(way.x) > 4.0f)
						gFlags = (way.x < 0.0f) ? 0x01 : 0x00;
					gFlags = (gFlags & 0x01) | 0x06;
					gRotation = 0;
					return;
				}
				gCatchesUp = (distance > 60.0f);
				gSpeed = way;
				gFeet = goal.mFeet;
				gFlags = goal.mFlags;
				gRotation = goal.mRotation;
				gInFront = goal.mInFront;
				if (distance < 0.5f && (goal.mFlags & 0x06) == 0 && gIdle > 20)		// Looks at their friend
					gFlags = (gWay.front().mFeet.x < gFeet.x) ? 0x01 : 0x00;
			}

			void updateJump()
			{
				++gJumpTicks;
				if (emu().readMemory32(gTarget) != gTargetCode || !petfollower::isBadnik(gTarget))
				{
					gMode = Mode::FOLLOWS;			// It got away, or somebody was faster
					gCatchesUp = true;
					gBopWait = 60;
					return;
				}
				const float share = std::min((float)gJumpTicks / (float)gJumpLength, 1.0f);
				const Vec2f goal((float)emu().readMemory16(gTarget + 0x10), (float)emu().readMemory16(gTarget + 0x14) + 4.0f);
				Vec2f feet = gJumpStart + (goal - gJumpStart) * share;
				if (gCharacter != 2)				// Knuckles just glides there
					feet.y -= std::sin(share * PI_FLOAT) * 34.0f;
				gSpeed = feet - gFeet;
				gFeet = feet;
				gFlags = ((goal.x < gJumpStart.x) ? 0x01 : 0x00) | ((gCharacter == 2) ? 0x02 : 0x06);
				gRotation = 0;
				if (share >= 1.0f)
				{
					petfollower::bop(gTarget);
					RMX_LOG_INFO("Partner: " << getName(gCharacter) << " got a badnik (" << rmx::hexString(gTargetCode, 6) << ")");
					gMode = Mode::FOLLOWS;
					gCatchesUp = true;
					gBopWait = BOP_EVERY;
				}
			}

			uint8 getSprite(bool& outRolling)
			{
				const gear::Moves& moves = getMoves();
				const float speed = getLength(gSpeed);
				outRolling = false;
				if ((gMode == Mode::JUMPS && gCharacter == 2) || (gMode == Mode::LEAVES && gCharacter != 0 && gCharacter < 3))
					return moves.mSpecial[(gCharacter == 1) ? ((gAge / 2) & 1) : 0];			// Glides, or flies
				if (gFlags & 0x04)
				{
					outRolling = true;
					return moves.mRoll[(gAge / 2) & 3];
				}
				if (speed < 0.3f && (gFlags & 0x02) == 0)
				{
					if (gIdle > CHEER_AFTER && (gIdle % CHEER_AFTER) < 90)
						return moves.mCheer[std::min((gIdle % CHEER_AFTER) / 6, 3)];
					gSteps = 0.0f;
					return moves.mStand;
				}
				gSteps += 1.0f / std::max(8.0f - speed, 1.0f);
				return (speed >= 6.0f) ? moves.mRun[(int)gSteps & 3] : moves.mWalk[(int)gSteps & 7];
			}
		}


		uint8 pickCharacter()
		{
			const uint8 own = getOwnCharacter();
			const int ownExtra = (own == 0) ? extrachars::getPlaying() : -1;
			const bool withTails = (emu().readMemory32(0xffffb04a) != 0);
			std::vector<uint8> all;
			for (uint8 k = 0; k < 3; ++k)
			{
				if ((k != own || ownExtra >= 0) && !(k == 1 && withTails))
					all.push_back(k);
			}
			for (int k = 0; k < (int)extrachars::getAll().size() && k < 32; ++k)
			{
				if (k != ownExtra)
					all.push_back((uint8)(3 + k));
			}
			return all.empty() ? 2 : all[(size_t)(svcGetSystemTick() >> 6) % all.size()];
		}

		std::string getName(uint8 character)
		{
			static const char* const NAMES[3] = { "Sonic", "Tails", "Knuckles" };
			if (character < 3)
				return NAMES[character];
			const std::vector<extrachars::ExtraCharacter>& all = extrachars::getAll();
			return ((size_t)(character - 3) < all.size()) ? all[character - 3].mName : std::string("A stranger");
		}

		void drawCharacter(uint8 character, const Vec2f& position, uint8 sprite, bool facingLeft, bool inFront, uint8 rotation, uint16 frameNumber, uint32 tag, float alpha, const Vec2f& velocity)
		{
			const int x = roundToInt(position.x) - (int)emu().readMemory16(0xffffee80);
			const int y = roundToInt(position.y) - (int)emu().readMemory16(0xffffee84);
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const bool isExtra = (character >= 3);
			if (isExtra || (character == 0 && (extrachars::getPlaying() >= 0 || characterswap::hidesModCharacter())))
			{
				static PaletteBase palettes[2];
				extrachars::updatePalettes(palettes, isExtra ? (character - 3) : -1, Look());
				spriteManager.setCustomSpritePaletteOverride(&palettes[0], &palettes[1]);
			}
			const Vec2i direction((velocity.x == 0.0f && velocity.y == 0.0f) ? (facingLeft ? -4 : 4) : roundToInt(velocity.x * 4.0f), roundToInt(velocity.y * 4.0f));
			s3air::drawPlayerSprite(emu(), character, Vec2i(x, y), direction, sprite, (facingLeft ? 0x01 : 0x00) | (inFront ? 0x40 : 0x00), rotation, Color(1.0f, 1.0f, 1.0f, alpha), &frameNumber, Color::TRANSPARENT, tag);
			spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
		}

		void start(uint8 character, int frames)
		{
			gActive = true;
			gVisible = false;
			gCharacter = character;
			gLeft = frames;
			gAct = 0xffff;
			gAge = 0;
			RMX_LOG_INFO("Partner: here comes " << getName(character));
		}

		void leave()
		{
			if (!gActive || gMode == Mode::LEAVES)
				return;
			if (!gVisible)
			{
				gActive = false;
				return;
			}
			gMode = Mode::LEAVES;
			gSpeed = Vec2f((gFlags & 0x01) ? -2.5f : 2.5f, (gCharacter == 1) ? -1.0f : -6.0f);
			gFlags = (gFlags & 0x01) | 0x02;
			gRotation = 0;
			AudioOut::instance().playAudioDirect(SFX_JUMP, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
		}

		bool isActive()
		{
			return gActive;
		}

		void onControls(bool allowed)
		{
			if (!gActive)
				return;
			gVisible = false;
			if (!allowed || (emu().readMemory8(0xfffff600) & 0x7f) != 0x0c)
			{
				// Not where they were invited to. In a special or bonus stage, they wait outside
				if (!allowed && (emu().readMemory8(0xfffff600) & 0x7f) == 0x0c)
					gActive = false;
				gAct = 0xffff;
				return;
			}
			if ((int8)emu().readMemory8(0xfffff711) <= 0)				// global.level_started
			{
				gAct = 0xffff;
				return;
			}
			const uint8 state = emu().readMemory8(0xffffb005);
			const Step step = readStep();
			const uint16 act = emu().readMemory16(0xfffffe10);
			if (act != gAct)
			{
				gAct = act;
				restart(step);
			}
			gVisible = true;
			if (emu().readMemory16(0xfffff63a) != 0)					// global.game.paused
				return;
			++gAge;
			if (gMode == Mode::LEAVES)
			{
				gSpeed.y += (gCharacter == 1) ? -0.08f : 0.28f;
				gFeet += gSpeed;
				const float y = gFeet.y - (float)emu().readMemory16(0xffffee84);
				if (y < -40.0f || y > 290.0f)
					gActive = false;
				return;
			}
			if (state != 0x02 && state != 0x04)							// Just stands there
				return;
			if (--gLeft <= 0)
			{
				leave();
				return;
			}
			if (getLength(step.mFeet - gWay.front().mFeet) > 160.0f)	// Taken somewhere else
				restart(step);
			updateWay(step);
			if (gMode == Mode::JUMPS)
			{
				updateJump();
				return;
			}
			updateFollowing();
			gBopWait = std::max(gBopWait - 1, 0);
			if (gBopWait == 0 && !gCatchesUp && state == 0x02 && gAge % 5 == 0 && !isBossFight() && !fairplay::isInLoop())
			{
				gTarget = petfollower::findBadnik(gFeet, BOP_REACH);
				if (gTarget != 0)
				{
					gTargetCode = emu().readMemory32(gTarget);
					gMode = Mode::JUMPS;
					gJumpStart = gFeet;
					gJumpTicks = 0;
					gJumpLength = clamp((int)(getLength(Vec2f((float)emu().readMemory16(gTarget + 0x10), (float)emu().readMemory16(gTarget + 0x14)) - gFeet) / 6.0f), 12, 24);
					AudioOut::instance().playAudioDirect(SFX_JUMP, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				}
			}
		}

		void onPostFrame()
		{
			if (!gActive || !gVisible || eggrobos::isScreenFading() || (emu().readMemory8(0xfffff600) & 0x7f) != 0x0c)
				return;
			bool rolling = false;
			const uint8 sprite = getSprite(rolling);
			const Vec2f middle = gFeet + getUp(gRotation) * (float)getHeight(gCharacter, rolling);
			drawCharacter(gCharacter, middle, sprite, (gFlags & 0x01) != 0, gInFront, rolling ? 0 : gRotation, (uint16)gAge, 0x99970000, 1.0f, gSpeed);
		}
	}
}

#endif
