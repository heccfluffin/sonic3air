/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the shadow of Doctor Robotnik's "Outrun your shadow" daily challenge.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSShadow.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/helper/GameUtils.h"

#include "oxygen/application/Application.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/SpriteManager.h"
#include "oxygen/rendering/parts/palette/PaletteManager.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace shadow
	{
		namespace
		{
			const int BUFFER_SIZE = 1024;		// Recorded frames, more than the longest delay
			const int FADE_FRAMES = 30;			// To appear (and to vanish when a boss comes)
			const int REWIND_SPEED = 6;			// While knocked back, he flies back along the way five times as fast as it was run
			const int CATCH_UP_DELAY = 90;		// Then he catches up again (and from the start), running a third faster, until this close
			const int HURT_FRAMES = 40;			// Shown hurt after a knock-back, like the character losing rings
			const int TRAIL_LENGTH = 3;			// Red afterimages...
			const int TRAIL_SPACING = 3;		// ...at the places he was this many frames ago, and twice and three times that
			const int HISTORY = TRAIL_LENGTH * TRAIL_SPACING + 1;

			// The touch box: a bit smaller than the character's own hitbox, so a touch is a real touch
			const int TOUCH_X = 14;
			const int TOUCH_Y = 20;

			// The reach of an attack: like the insta-shield making Sonic's hitbox bigger against badniks - he's mostly on the
			// ground, and the moves are done in the air
			const int ATTACK_X = 36;
			const int ATTACK_Y = 48;

			// In the chaos challenge, being a ball is enough. A bit further than his touch, so the ball always comes first
			const int BALL_X = 24;
			const int BALL_Y = 30;

			const uint8 SFX_KNOCK_BACK = 0x3d;	// The pop of a badnik
			const int STUN_FRAMES = 120;		// The Doom challenge: a hit also leaves them standing there for two seconds
			const int TWIN_DISTANCE = 70;		// The Doom challenge: a second one, this many frames behind the first

			struct Frame
			{
				uint16 mX = 0;
				uint16 mY = 0;
				uint16 mSprite = 0;			// Like the Time Attack ghosts: the animation sprite, with the drop dash and peel-out ones
				uint8  mRotation = 0;
				uint8  mFlags = 0;			// 0x01 flip x, 0x02 flip y, 0x40 drawn in front (priority)
				uint8  mCharacter = 0;		// 0 Sonic, 1 Tails, 2 Knuckles, 3 and more for those of a mod
			};

			enum class Pending
			{
				NONE,
				HURT,
				DIE
			};

			Frame gFrames[BUFFER_SIZE];
			uint32 gRecorded = 0;			// Frames recorded since the last reset
			int gDelay = START_DELAY;		// How far behind he is
			int gTargetDelay = START_DELAY;	// Where a knock-back is taking him
			int gHurt = 0;					// Frames left to show him hurt
			int gBossFrames = 0;			// Of a boss fight in this act: after one, he's done
			bool gStarted = false;			// The delay was set for this run
			bool gWaitingForMove = true;	// He only starts following once the character set off (not while they stand at the start)
			uint16 gStartX = 0;
			uint16 gStartY = 0;
			int gFade = 0;					// 0 (invisible) to FADE_FRAMES
			int gCooldown = 0;				// No touches for a little while after one
			int gStun = 0;					// Frames left of the two seconds in the Doom challenge
			bool gStunned = false;			// Knocked while as far behind as he can be: flickers during the cooldown
			bool gHasFrameNumber = false;
			uint16 gFrameNumber = 0;
			uint16 gZoneAct = 0xffff;
			uint32 gHistory[HISTORY];		// The frames he was drawn at, newest first
			int gHistoryCount = 0;
			Pending gPending = Pending::NONE;
			bool gPendingFromRight = false;
			bool gTouchedNotice = false;

			PaletteBase gGrayPalettes[2];	// For above and below the water line

			inline bool isVisible()
			{
				return (gRecorded > (uint32)gDelay);
			}

			inline const Frame& getShadowFrame()
			{
				return gFrames[(gRecorded - 1 - (uint32)gDelay) % BUFFER_SIZE];
			}

			inline bool isTwinVisible()
			{
				return n3ds::chaosmode::wantsTwins() && gRecorded > (uint32)(gDelay + TWIN_DISTANCE + 1);
			}

			void record(EmulatorInterface& emulatorInterface)
			{
				Frame& frame = gFrames[gRecorded % BUFFER_SIZE];
				frame.mX = emulatorInterface.readMemory16(0xffffb010);			// char.position.x
				frame.mY = emulatorInterface.readMemory16(0xffffb014);			// char.position.y
				frame.mSprite = emulatorInterface.readMemory16(0x801002);		// timeattack.animSpriteEx, written for the first player every frame
				frame.mRotation = emulatorInterface.readMemory8(0xffffb026);	// char.rotation
				frame.mFlags = emulatorInterface.readMemory8(0xffffb004) & 0x03;	// char.render_flags: flip x / y
				if (emulatorInterface.readMemory16(0xffffb00a) & 0x8000)		// char.sprite_attributes: priority
					frame.mFlags |= 0x40;
				frame.mCharacter = std::min<uint8>(emulatorInterface.readMemory8(0xffffb038), 2);	// char.character
				if (frame.mCharacter == 0 && extrachars::getPlaying() >= 0)
					frame.mCharacter = (uint8)(3 + extrachars::getPlaying());
				++gRecorded;
			}

			// A gray copy of the character's colors: the brightness only, lifted a bit so he stays visible on dark backgrounds
			void updateGrayPalettes(uint8 character)
			{
				const size_t atex = 0x40 + (size_t)character * 0x20;
				const size_t size = atex + 0x20;
				static uint32 colors[0x40 + 3 * 0x20];
				for (int index = 0; index < 2; ++index)
				{
					const PaletteBase& source = RenderParts::instance().getPaletteManager().getMainPalette(index);
					PaletteBase& gray = gGrayPalettes[index];
					if (gray.getSize() != size)
						gray.initPalette(0x5ad0e5a1u + index, size, BitFlagSet<PaletteBase::Properties>(), "n3ds_shadow");

					for (size_t k = atex; k < size; ++k)
					{
						const uint32 color = source.getEntry((int)k);
						const uint32 r = color & 0xff;
						const uint32 g = (color >> 8) & 0xff;
						const uint32 b = (color >> 16) & 0xff;
						const uint32 luma = (r * 77 + g * 150 + b * 29) >> 8;
						const uint32 value = 48 + luma * 176 / 255;
						colors[k] = (color & 0xff000000) | (value << 16) | (value << 8) | value;
					}
					gray.writeRawColors(colors, size);
				}
			}

			void drawAt(EmulatorInterface& emulatorInterface, uint32 frameIndex, const Color& color, uint16 renderQueue, uint64 spriteTag, bool hurt = false)
			{
				Frame frame = gFrames[frameIndex % BUFFER_SIZE];
				if (hurt)
				{
					// The hurt pose from the characters' animation tables in the ROM (Sonic 0x8d, Tails 0x8a, Knuckles 0x8d)
					frame.mSprite = (frame.mCharacter == 1) ? 0x8a : 0x8d;
					frame.mRotation = 0;
				}
				const Frame& before = gFrames[(frameIndex + BUFFER_SIZE - 1) % BUFFER_SIZE];
				const int px = (int)frame.mX + ((gStun > 0) ? ((gStun / 3) & 1) * 2 - 1 : 0) - (int)emulatorInterface.readMemory16(0xffffee80);		// camera.position.x
				const int py = (int)frame.mY - (int)emulatorInterface.readMemory16(0xffffee84);		// camera.position.y
				const Vec2i velocity((int)frame.mX - (int)before.mX, (int)frame.mY - (int)before.mY);
				const uint16 frameNumber = (uint16)frameIndex;
				s3air::drawPlayerSprite(emulatorInterface, frame.mCharacter, Vec2i(px, py), velocity, frame.mSprite, frame.mFlags, frame.mRotation, color, &frameNumber, Color::TRANSPARENT, spriteTag);
			}

			void draw(EmulatorInterface& emulatorInterface)
			{
				if (!isVisible() || gFade <= 0 || gHistoryCount == 0)
					return;
				if (gStunned && (gCooldown & 4) != 0)
					return;

				const Frame& shadow = getShadowFrame();
				updateGrayPalettes((shadow.mCharacter >= 3) ? 0 : shadow.mCharacter);
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				spriteManager.setCustomSpritePaletteOverride(&gGrayPalettes[0], &gGrayPalettes[1]);

				// Out cold: see-through and shaking, and solid again right before they're back
				const bool stunned = (gStun > 0);
				const float visibility = (float)gFade / (float)FADE_FRAMES * ((gStun > 30 || (gStun & 4) != 0) ? 0.6f : 1.0f);

				// The red trail behind him, oldest first, where he was a few frames ago; only where he actually moved
				for (int k = TRAIL_LENGTH; k >= 1; --k)
				{
					const int index = k * TRAIL_SPACING;
					if (index >= gHistoryCount)
						continue;
					const Frame& old = gFrames[gHistory[index] % BUFFER_SIZE];
					if (std::abs((int)old.mX - (int)shadow.mX) + std::abs((int)old.mY - (int)shadow.mY) < 4)
						continue;
					const float alpha = (0.6f - 0.15f * (float)k) * visibility;
					drawAt(emulatorInterface, gHistory[index], Color(1.8f, 0.3f, 0.3f, alpha), (uint16)(0x9ef0 + TRAIL_LENGTH - k), 0x5ad0000000ull + (uint64)k * 0x10);
				}

				// His twin, with a violet trail
				if (isTwinVisible())
				{
					const uint32 index = gRecorded - 1 - (uint32)(gDelay + TWIN_DISTANCE);
					const float twinVisibility = visibility * std::min((float)(gRecorded - (uint32)(gDelay + TWIN_DISTANCE)) / 30.0f, 1.0f);
					const Frame& twin = gFrames[index % BUFFER_SIZE];
					for (int k = stunned ? 0 : 2; k >= 1; --k)
					{
						if (index < (uint32)(k * TRAIL_SPACING))
							continue;
						const uint32 oldIndex = index - (uint32)(k * TRAIL_SPACING);
						const Frame& old = gFrames[oldIndex % BUFFER_SIZE];
						if (std::abs((int)old.mX - (int)twin.mX) + std::abs((int)old.mY - (int)twin.mY) >= 4)
							drawAt(emulatorInterface, oldIndex, Color(1.1f, 0.3f, 1.8f, (0.6f - 0.18f * (float)k) * twinVisibility), (uint16)(0x9eec + 2 - k), 0x5ad1000000ull + (uint64)k * 0x10);
					}
					drawAt(emulatorInterface, index, Color(0.8f, 0.65f, 1.0f, twinVisibility), 0x9eef, 0x5ad1000000ull, gHurt > 0 || stunned);
				}

				// Himself
				drawAt(emulatorInterface, gHistory[0], Color(1.0f, 1.0f, 1.0f, visibility), 0x9efc, 0x5ad0000000ull, gHurt > 0 || stunned);
				spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
			}

			void knockBack()
			{
				// Further behind; or, already as far behind as he can be, stunned for a moment instead (flickering, harmless)
				gTargetDelay = std::min(gDelay + KNOCK_BACK_FRAMES, MAX_DELAY);
				if (n3ds::chaosmode::wantsTwins())
				{
					// Not further than the way recorded so far, so both can be seen lying there
					gTargetDelay = std::max(std::min(gTargetDelay, (int)gRecorded - TWIN_DISTANCE - 40), gDelay);
				}
				gCooldown = (gTargetDelay > gDelay) ? 20 : KNOCK_BACK_FRAMES;
				gStunned = (gTargetDelay <= gDelay);
				gHurt = HURT_FRAMES;
				gStun = n3ds::chaosmode::wantsTwins() ? STUN_FRAMES : 0;
				RMX_LOG_INFO("Shadow: knocked back, now " << gTargetDelay << " frames behind");
				AudioOut::instance().playAudioDirect(SFX_KNOCK_BACK, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			void checkTouch(EmulatorInterface& emulatorInterface, bool deadly, const Frame& shadow)
			{
				if (gFade < FADE_FRAMES || gDelay < gTargetDelay || gCooldown > 0 || gStun > 0 || gPending != Pending::NONE)
					return;

				const int dx = (int16)(shadow.mX - emulatorInterface.readMemory16(0xffffb010));
				int dy = (int16)(shadow.mY - emulatorInterface.readMemory16(0xffffb014));
				if (emulatorInterface.readMemory16(0xffffee18) != 0)		// Level wraps vertically
				{
					const int mask = emulatorInterface.readMemory16(0xffffeeaa);
					dy &= mask;
					if (dy > mask / 2)
						dy -= mask + 1;
				}
				if (std::abs(dx) >= ATTACK_X || std::abs(dy) >= ATTACK_Y)
					return;

				// Only while the character is in their normal state and not held by an object (like a tube or a cannon)
				if (emulatorInterface.readMemory8(0xffffb005) != 0x02 || emulatorInterface.readMemory8(0xffffb02e) != 0)	// char.base_state, char.control_flags
					return;
				if (n3ds::fairplay::isInLoop())
					return;

				// Attacking him knocks him back: invincible or super, or Sonic's insta-shield or shield move, or Knuckles' glide
				// (each of these sets "char.double_jump_state" to 1 while it's going on; Tails' flight too, but that can't hit)
				const uint8 bonus = emulatorInterface.readMemory8(0xffffb02b);			// char.bonus_effect
				const uint8 character = emulatorInterface.readMemory8(0xffffb038);
				const bool inAir = (emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0;
				const bool superForm = (emulatorInterface.readMemory8(0xfffffe19) != 0);	// super.active
				const bool shieldMove = inAir && character != 1 && emulatorInterface.readMemory8(0xffffb02f) == 1;		// char.double_jump_state
				const uint8 animation = emulatorInterface.readMemory8(0xffffb020);		// char.state: 0x02 or 0x03 rolling (and jumping)
				const bool isBall = (animation == 0x02 || animation == 0x03 || emulatorInterface.readMemory8(0xffffb03d) != 0);		// Or spindashing
				const bool ballHit = isBall && n3ds::chaosmode::wantsShadow() && std::abs(dx) < BALL_X && std::abs(dy) < BALL_Y;
				if (superForm || (bonus & 0x02) != 0 || shieldMove || ballHit)
				{
					knockBack();
					return;
				}
				if (std::abs(dx) >= TOUCH_X || std::abs(dy) >= TOUCH_Y)
					return;

				// Still blinking from a hit: nothing happens
				if (emulatorInterface.readMemory8(0xffffb034) != 0)		// char.invuln.countdown
					return;

				gPending = deadly ? Pending::DIE : Pending::HURT;
				gPendingFromRight = (dx > 0);
				gTouchedNotice = true;
				gCooldown = 60;
				RMX_LOG_INFO("Shadow: touched the character" << (deadly ? " (the end)" : "") << " - dx " << dx << ", dy " << dy << ", in air " << inAir << ", double jump " << (int)emulatorInterface.readMemory8(0xffffb02f) << ", character " << (int)character << ", bonus " << (int)bonus);
			}
		}

		void reset()
		{
			gRecorded = 0;
			gDelay = START_DELAY;
			gTargetDelay = START_DELAY;
			gStarted = false;
			gWaitingForMove = true;
			gStartX = 0;
			gStartY = 0;
			gFade = 0;
			gCooldown = 0;
			gStunned = false;
			gHurt = 0;
			gStun = 0;
			gBossFrames = 0;
			gHasFrameNumber = false;
			gHistoryCount = 0;
			gPending = Pending::NONE;
		}

		void onPostFrame(bool active, bool deadly)
		{
			EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
			const bool inLevel = (emulatorInterface.readMemory8(0xfffff600) == 0x0c) && ((int8)emulatorInterface.readMemory8(0xfffff711) > 0);	// global.level_started
			if (!active || !inLevel)
			{
				if (gRecorded > 0 || gHasFrameNumber)
					reset();
				gZoneAct = 0xffff;
				return;
			}

			const uint16 zoneAct = emulatorInterface.readMemory16(0xfffffe10);
			if (zoneAct != gZoneAct)
			{
				reset();
				gZoneAct = zoneAct;
			}
			if (!gStarted)
			{
				gStarted = true;
				gDelay = gTargetDelay = deadly ? DEADLY_DELAY : START_DELAY;
			}

			// A new frame of the game, or the same one again (paused)? A jump means a save state got loaded: start over.
			const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);		// level.framecounter
			const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
			if (gHasFrameNumber && newFrame && (uint16)(frameNumber - gFrameNumber) > 8)
			{
				reset();
				gStarted = true;
				gDelay = gTargetDelay = deadly ? DEADLY_DELAY : START_DELAY;
			}
			gHasFrameNumber = true;
			gFrameNumber = frameNumber;

			// In a cutscene the character can't be controlled: he waits too
			const bool cutscene = ((int8)emulatorInterface.readMemory8(0xfffff7ca) != 0);		// player1.control_override

			// A boss (or miniboss) fight: he fades away, and once it's beaten he's gone for the rest of the act (a fight is two
			// seconds of boss music with the character in control, not a cutscene with Knuckles' theme)
			const bool bossFight = n3ds::isBossFight();
			if (bossFight && newFrame && !cutscene && gBossFrames < 120)
				++gBossFrames;
			const bool dying = (emulatorInterface.readMemory8(0xffffb005) >= 0x06);		// char.base_state: nobody left to follow
			if (bossFight || gBossFrames >= 120 || dying)
			{
				if (newFrame && gFade > 0)
					gFade = std::max(gFade - 2, 0);
				if (gFade > 0)
					draw(emulatorInterface);
				else if (!bossFight && !dying && gRecorded > 0)
					RMX_LOG_INFO("Shadow: gone, the boss is beaten");
				if (gFade == 0)
					gRecorded = 0;
				return;
			}
			if (newFrame && !cutscene && gWaitingForMove)
			{
				// Where the character stands when the act (or the life) starts: following begins once they got away from there
				const uint16 x = emulatorInterface.readMemory16(0xffffb010);
				const uint16 y = emulatorInterface.readMemory16(0xffffb014);
				if (gRecorded == 0 && gStartX == 0 && gStartY == 0)
				{
					gStartX = x;
					gStartY = y;
				}
				if (std::abs((int)(int16)(x - gStartX)) + std::abs((int)(int16)(y - gStartY)) < 32)
				{
					draw(emulatorInterface);
					return;
				}
				gWaitingForMove = false;
				RMX_LOG_INFO("Shadow: follows from " << gStartX << "," << gStartY << " (frame " << frameNumber << ")");
			}
			// The twins in the Doom challenge wait as well where the act makes the character wait
			const bool waiting = n3ds::chaosmode::wantsTwins() && n3ds::fairplay::isWaiting();
			if (newFrame && !cutscene && !waiting)
			{
				record(emulatorInterface);
				if (gDelay < gTargetDelay)
				{
					gDelay = std::min(gDelay + REWIND_SPEED, gTargetDelay);
				}
				else if (gStun > 0)
				{
					// They stay where they are, so the character gets away from them
					--gStun;
					if (gDelay < MAX_DELAY + STUN_FRAMES)
						++gDelay;
					gTargetDelay = gDelay;
				}
				else if (gCooldown == 0 && gHurt == 0 && gDelay > CATCH_UP_DELAY && isVisible() && (gRecorded % 3) == 0)
				{
					// Catching up: skipping a recorded frame every third one
					--gDelay;
					gTargetDelay = gDelay;
				}
				if (gHurt > 0)
					--gHurt;
				if (gCooldown > 0)
					--gCooldown;
				if (gCooldown == 0)
					gStunned = false;

				if (isVisible())
				{
					if (gFade == 0)
						RMX_LOG_INFO("Shadow: appears (frame " << frameNumber << ", " << gRecorded << " recorded, " << gDelay << " behind)");
					if (gFade < FADE_FRAMES)
						++gFade;
					for (int k = std::min(gHistoryCount, HISTORY - 1); k > 0; --k)
						gHistory[k] = gHistory[k - 1];
					gHistory[0] = gRecorded - 1 - (uint32)gDelay;
					gHistoryCount = std::min(gHistoryCount + 1, HISTORY);
					checkTouch(emulatorInterface, deadly, getShadowFrame());
					if (isTwinVisible())
						checkTouch(emulatorInterface, deadly, gFrames[(gRecorded - 1 - (uint32)(gDelay + TWIN_DISTANCE)) % BUFFER_SIZE]);
				}
				else
				{
					// Knocked back further than the way recorded so far: out of sight until he's caught up
					gFade = 0;
					gHistoryCount = 0;
				}
			}
			draw(emulatorInterface);
		}

		void onControls()
		{
			if (gPending == Pending::NONE)
				return;
			const Pending pending = gPending;
			gPending = Pending::NONE;

			// Still in a state to get hit?
			EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
			if (emulatorInterface.readMemory8(0xffffb005) != 0x02 || emulatorInterface.readMemory8(0xfffff600) != 0x0c)
				return;
			if (pending == Pending::HURT && emulatorInterface.readMemory8(0xffffb034) != 0)
				return;

			// The game's own routines, like a badnik does it (with rings they fly, without them it's a life); the registers are
			// the game's, so they're put back afterwards
			uint32 registers[16];
			for (size_t k = 0; k < 16; ++k)
				registers[k] = emulatorInterface.getRegister(k);
			emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
			emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;		// "What hit": only its position counts, fixed below
			Application::instance().getSimulation().getCodeExec().executeScriptFunction((pending == Pending::DIE) ? "Character.Die" : "Character.GettingHurt", false);
			for (size_t k = 0; k < 16; ++k)
				emulatorInterface.getRegister(k) = registers[k];

			// Thrown away from him
			if (pending == Pending::HURT && emulatorInterface.readMemory8(0xffffb005) == 0x04)	// base_state.HURT
			{
				const int speed = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb018));		// char.velocity.x
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(gPendingFromRight ? -speed : speed));

				// Two of them right behind each other: they step back after a hit, so there's a chance to get the rings back
				if (n3ds::chaosmode::wantsTwins())
					gTargetDelay = std::min(gDelay + KNOCK_BACK_FRAMES, MAX_DELAY);
			}
		}

		bool takeTouchedNotice()
		{
			const bool notice = gTouchedNotice;
			gTouchedNotice = false;
			return notice;
		}
	}
}

#endif
