/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeRides.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSPineZone.h"
#include "oxygen/platform/3ds/N3DSSnowZone.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace maderides
	{
		namespace
		{
			using madeact::Act;
			using madeact::Cable;
			using pinezone::RidePart;

			const int NUM_PARTS = (int)RidePart::_NUM;
			const int STEP = 16;					// The cable is drawn in pieces of that width
			const int STEEPEST = 20;
			const int RETURN = 22;					// That far above the other one, the chairs come back
			const int CHAIR_DISTANCE = 150;
			const float CHAIR_SPEED = 1.6f;
			const int HANG = 20, STAND = 19, HOLD = 17;		// From the handle to the character, from its feet, and how far it's away from the pole
			const float SLOWEST = 3.0f, FASTEST = 11.0f;
			const uint8 SFX_GRAB = 0x4a, SFX_JUMP = 0x62, SFX_ROLL = 0x6f;

			// The grapple that rides along Launch Base's rails: the trolley, a link of its chain, and the hook
			const romsprites::RomSprite GRAPPLE = { { { romsprites::ArtLoad::Type::NEMESIS, 0x3959de, 0x7860 } }, 0x0a8f5c, { { 0x026930, 0x2433 } } };
			enum { TROLLEY = 0, LINK, HOOK, NUM_GRAPPLE };
			const uint8 GRAPPLE_FRAMES[NUM_GRAPPLE] = { 0, 1, 2 };
			const int TROLLEY_HEIGHT = 12;			// From its rollers, which are on the cable, to where the chain comes out
			const int LINK_DISTANCE = 8;
			const int GRIP = 13;					// Of the hook, that far below its top
			uint64 gGrapple[NUM_GRAPPLE] = {};

			uint64 gParts[NUM_PARTS] = {};
			uint64 gCables[STEEPEST * 2 + 1] = {};
			bool gIsReady = false;

			struct State
			{
				float mX = 0.0f;					// Of the handle
				float mSpeed = 0.0f;
				bool mIsBack = true;				// Waiting at its start
				float mChain = 0.0f;				// How much of it is out; it stays in the trolley as long as nobody hangs on to it
				float mSwing = 0.0f;				// Back from straight down
				float mSwingSpeed = 0.0f;
			};
			std::vector<State> gStates;				// One for each cable
			int gRide = -1;							// Which one the character is on
			int gChair = 0;							// Which chair of it
			int gWait = 0;							// Until it can get on again
			int gTicks = 0;
			int gLost = 0;							// Still holding on, but to nothing: a rewind or a save state has brought it back there

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			uint64 setPicture(const String& name, const snowzone::Picture& picture, const Vec2i& origin)
			{
				const uint64 key = rmx::getMurmur2_64(name);
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				bitmap.create(picture.mWidth, picture.mHeight);
				memcpy(bitmap.getData(), &picture.mPixels[0], picture.mPixels.size() * sizeof(uint32));
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
				return key;
			}

			// The chairs go up in the front, around the wheel and back behind it. 0 to 1 is the way up, 1 to 2 the way back
			int getNumChairs(const Cable& cable)  { return std::max((cable.mToX - cable.mFromX) * 2 / CHAIR_DISTANCE, 2); }
			float getChair(const Cable& cable, int index)
			{
				const float length = (float)(cable.mToX - cable.mFromX);
				const float place = (float)gTicks * CHAIR_SPEED / length + 2.0f * (float)index / (float)getNumChairs(cable);
				return std::fmod(place, 2.0f);
			}

			float getSlope(const Cable& cable, float x)  { return (cable.getY(x + 8.0f) - cable.getY(x - 8.0f)) / 16.0f; }

			// Where the chain comes out of the trolley, that turns with the cable
			Vec2f getChainStart(const Cable& cable, const State& state)
			{
				const float slope = getSlope(cable, state.mX);
				const float length = std::sqrt(1.0f + slope * slope);
				return Vec2f(state.mX - (float)(TROLLEY_HEIGHT - 1) * slope / length, cable.getY(state.mX) + (float)(TROLLEY_HEIGHT - 1) / length);
			}

			Vec2f getHook(const Cable& cable, const State& state)
			{
				const Vec2f start = getChainStart(cable, state);
				return Vec2f(start.x - std::sin(state.mSwing) * state.mChain, start.y + std::cos(state.mSwing) * state.mChain);
			}

			// The hook swings with its chain, so its grip isn't straight below it
			Vec2f getGrip(const Cable& cable, const State& state)
			{
				const Vec2f hook = getHook(cable, state);
				return Vec2f(hook.x - std::sin(state.mSwing) * (float)GRIP, hook.y + std::cos(state.mSwing) * (float)GRIP);
			}

			void moveSwing(State& state, float target)
			{
				state.mSwingSpeed = (state.mSwingSpeed + (target - state.mSwing) * 0.02f) * 0.95f;
				state.mSwing += state.mSwingSpeed;
			}

			void hold(float x, float y, uint8 pose)
			{
				emu().writeMemory32(0xffffb010, (uint32)(int64)(x * 65536.0f));
				emu().writeMemory32(0xffffb014, (uint32)(int64)(y * 65536.0f));
				emu().writeMemory8(0xffffb020, pose);
				emu().writeMemory8(0xffffb02e, 0x01);					// It can't do anything but hold on
				emu().writeMemory8(0xffffb02a, (uint8)((emu().readMemory8(0xffffb02a) | 0x02) & ~0x3d));		// In the air and looking to the right
				emu().writeMemory8(0xffffb026, 0);						// Upright
				emu().writeMemory8(0xffffb03d, 0);						// No spin dash, and not a jump any more
				emu().writeMemory8(0xffffb040, 0);
				emu().writeMemory8(0xffffb01e, emu().readMemory8(0xffffb044));		// As tall as usual
				emu().writeMemory8(0xffffb01f, emu().readMemory8(0xffffb045));
			}

			void letGo(int speedX, int speedY, bool isJump)
			{
				emu().writeMemory8(0xffffb02e, 0);
				emu().writeMemory16(0xffffb018, (uint16)(int16)speedX);
				emu().writeMemory16(0xffffb01a, (uint16)(int16)speedY);
				emu().writeMemory16(0xffffb01c, (uint16)(int16)speedX);
				emu().writeMemory8(0xffffb020, 0x02);
				emu().writeMemory8(0xffffb01e, 14);						// Rolled up
				emu().writeMemory8(0xffffb01f, 7);
				emu().writeMemory8(0xffffb02a, (uint8)(emu().readMemory8(0xffffb02a) | 0x06));
				emu().writeMemory8(0xffffb040, isJump ? 1 : 0);
				if (isJump)
					playSound(SFX_JUMP);
				gRide = -1;
				gWait = 40;
			}
		}

		void clear()
		{
			for (uint64& key : gCables)
				key = 0;
			gStates.clear();
			gIsReady = false;
			gRide = -1;
		}

		void restart(const Act& act)
		{
			gStates.assign(act.mCables.size(), State());
			for (size_t k = 0; k < gStates.size(); ++k)
			{
				gStates[k].mX = (float)(act.mCables[k].mFromX + act.mCables[k].mStart);
				gStates[k].mSwing = std::atan(getSlope(act.mCables[k], gStates[k].mX));
			}
			gRide = -1;
			gWait = 0;
		}

		void prepare(const Act& act)
		{
			clear();
			restart(act);
			if (act.mCables.empty())
				return;
			for (int k = 0; k < NUM_PARTS; ++k)
			{
				Vec2i origin;
				const snowzone::Picture picture = pinezone::paintRidePart((RidePart)k, origin.x, origin.y);
				gParts[k] = setPicture(String(0, "n3ds_maderides_part_%d", k), picture, origin);
			}
			for (int k = -STEEPEST; k <= STEEPEST; ++k)
				gCables[k + STEEPEST] = setPicture(String(0, "n3ds_maderides_cable_%d", k + STEEPEST), pinezone::paintCable(k), Vec2i(0, std::max(-k, 0)));
			romsprites::drawFrames(GRAPPLE, GRAPPLE_FRAMES, NUM_GRAPPLE, [](int frame, Bitmap& bitmap, const Vec2i& origin)
			{
				// Steel instead of Launch Base's green
				uint32* pixels = bitmap.getData();
				for (int k = 0; k < bitmap.getWidth() * bitmap.getHeight(); ++k)
				{
					const int red = pixels[k] & 0xff, green = (pixels[k] >> 8) & 0xff, blue = (pixels[k] >> 16) & 0xff;
					if ((pixels[k] >> 24) != 0 && green > red + 30 && green > blue + 30)
						pixels[k] = 0xff000000 | ((uint32)std::min(green * 7 / 8, 255) << 16) | ((uint32)(green * 6 / 8) << 8) | (uint32)(green * 5 / 8);
				}
				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_maderides_grapple_%d", frame));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				// The trolley turns around the place where its rollers touch the cable
				sprite.mOffset = Vec2i(-origin.x, -origin.y + ((frame == TROLLEY) ? TROLLEY_HEIGHT : 0));
				++item.mChangeCounter;
				gGrapple[frame] = key;
			});
			gIsReady = true;
			RMX_LOG_INFO("Act Machine: " << act.mCables.size() << " ziplines and ski lifts");
		}

		void update(const Act& act)
		{
			if ((int8)emu().readMemory8(0xfffff711) <= 0 || !gIsReady || gStates.size() != act.mCables.size())
				return;
			++gTicks;
			if (gWait > 0)
				--gWait;
			const uint8 base = emu().readMemory8(0xffffb005);
			const float x = (float)(int32)emu().readMemory32(0xffffb010) / 65536.0f;
			const float y = (float)(int32)emu().readMemory32(0xffffb014) / 65536.0f;
			// Hurt, or something else has got it now
			if (gRide >= 0 && (base != 0x02 || emu().readMemory8(0xffffb02e) != 0x01))
			{
				if (base != 0x02)
					emu().writeMemory8(0xffffb02e, 0);
				gRide = -1;
				gWait = 60;
			}
			const uint8 pose = emu().readMemory8(0xffffb020);
			const bool isLost = (gRide < 0 && base == 0x02 && emu().readMemory8(0xffffb02e) == 0x01 && (pose == 0x14 || pose == 0x05)
				&& std::any_of(act.mCables.begin(), act.mCables.end(), [&](const Cable& cable)
					{ return x > (float)cable.mFromX - 30.0f && x < (float)cable.mToX + 10.0f && y > cable.getY(x) + 22.0f && y < cable.getY(x) + 100.0f; }));
			gLost = isLost ? (gLost + 1) : 0;
			if (gLost >= 4)
			{
				gLost = 0;
				letGo(0, 0, false);
			}
			const uint8 pressed = emu().readMemory8(0xfffff605);
			const bool isInAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
			const int speedX = (int16)emu().readMemory16(0xffffb018), speedY = (int16)emu().readMemory16(0xffffb01a);
			const bool canGetOn = (gRide < 0 && gWait == 0 && base == 0x02 && emu().readMemory8(0xffffb02e) == 0);
			for (int k = 0; k < (int)act.mCables.size(); ++k)
			{
				const Cable& cable = act.mCables[(size_t)k];
				State& state = gStates[(size_t)k];
				if (cable.mKind == Cable::Kind::ZIPLINE)
				{
					const Vec2f grip = getGrip(cable, state);
					if (gRide == k)
					{
						// The steeper, the faster
						const float slope = getSlope(cable, state.mX);
						state.mSpeed = clamp(state.mSpeed + slope * 0.22f - 0.012f, SLOWEST, FASTEST);
						state.mX += state.mSpeed / std::sqrt(1.0f + slope * slope);
						// The chain comes out of the trolley as far as there's room for it, and it swings back with the speed
						const float room = (float)snowzone::getChainRoom(act, cable, (int)state.mX);
						state.mChain = (state.mChain < room) ? std::min(state.mChain + 1.0f, room) : std::max(state.mChain - 3.0f, room);
						moveSwing(state, std::min(state.mSpeed * 0.075f, 0.55f));
						const Vec2f now = getGrip(cable, state);
						const int alongX = (int)(state.mSpeed * 256.0f), alongY = (int)(state.mSpeed * slope * 256.0f);
						const bool isOver = (state.mX >= (float)cable.mToX - 24.0f);
						hold(now.x, now.y + (float)HANG, 0x14);
						emu().writeMemory16(0xffffb018, (uint16)alongX);		// The camera and the others look at this
						emu().writeMemory16(0xffffb01a, (uint16)alongY);
						if ((gTicks % 14) == 0)
							playSound(SFX_ROLL);
						if (isOver || (pressed & 0x70) != 0)
							letGo(alongX, isOver ? -0x280 : -0x580, !isOver);
						continue;
					}
					state.mChain = std::max(state.mChain - 1.0f, 0.0f);
					moveSwing(state, std::atan(getSlope(cable, state.mX)));		// Folded up, it leans the way the trolley does
					if (!state.mIsBack)
					{
						// Back to the start on its own, slowly first
						state.mSpeed = std::min(state.mSpeed + 0.1f, 6.0f);
						state.mX -= std::max(state.mSpeed, 0.0f);
						if (state.mX <= (float)(cable.mFromX + cable.mStart))
						{
							state.mX = (float)(cable.mFromX + cable.mStart);
							state.mIsBack = true;
							state.mSpeed = 0.0f;
						}
					}
					if (canGetOn && gRide < 0 && isInAir && std::fabs(x - grip.x) < 18.0f && y > grip.y + 8.0f && y < grip.y + 50.0f)
					{
						gRide = k;
						state.mIsBack = false;
						state.mSpeed = clamp((float)speedX / 256.0f, SLOWEST, 7.0f);
						playSound(SFX_GRAB);
						hold(grip.x, grip.y + (float)HANG, 0x14);
					}
					else if (!state.mIsBack && gRide != k && state.mSpeed > 2.9f && gWait == 40)
					{
						state.mSpeed = -1.0f;					// Somebody just let go
					}
				}
				else
				{
					const float length = (float)(cable.mToX - cable.mFromX);
					if (gRide == k)
					{
						const float place = getChair(cable, gChair);
						const float chairX = (float)cable.mFromX + place * length;
						const float seat = cable.getY(chairX) + (float)madeact::CABLE_SEAT;
						hold(chairX - (float)HOLD, seat - (float)STAND, 0x05);
						emu().writeMemory16(0xffffb018, (uint16)(int)(CHAIR_SPEED * 256.0f));
						emu().writeMemory16(0xffffb01a, 0);
						if (place > 1.0f - 8.0f / length || (pressed & 0x70) != 0)
						{
							const uint8 pad = emu().readMemory8(0xfffff604);
							letGo((pad & 0x04) ? -0x200 : 0x280, ((pressed & 0x70) != 0) ? -0x680 : -0x300, (pressed & 0x70) != 0);
						}
						continue;
					}
					if (!canGetOn || gRide >= 0 || x < (float)cable.mFromX - 40.0f || x > (float)cable.mToX + 20.0f)
						continue;
					for (int n = 0; n < getNumChairs(cable); ++n)
					{
						const float place = getChair(cable, n);
						if (place > 0.94f)
							continue;
						const float chairX = (float)cable.mFromX + place * length;
						const float seat = cable.getY(chairX) + (float)madeact::CABLE_SEAT;
						const float feet = y + (float)STAND;
						if (std::fabs(x - (chairX - (float)HOLD)) > 20.0f)
							continue;
						// Jump onto it; or stand in its way, and it takes you along. But not whoever runs past
						const bool isOnto = isInAir && speedY >= 0 && feet > seat - 8.0f && feet < seat + 14.0f;
						const bool isScooped = !isInAir && std::abs(speedX) < 0x180 && feet > seat && feet < seat + 26.0f && std::fabs(x - (chairX - (float)HOLD)) < 8.0f;
						if (isOnto || isScooped)
						{
							gRide = k;
							gChair = n;
							playSound(SFX_GRAB);
							hold(chairX - (float)HOLD, seat - (float)STAND, 0x05);
							break;
						}
					}
				}
			}
		}

		void draw(const Act& act, int cameraX, int cameraY)
		{
			if (!gIsReady || gStates.size() != act.mCables.size())
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const auto add = [&](uint64 key, int x, int y, uint16 queue, const Color& color = Color::WHITE, float turned = 0.0f)
			{
				if (y > cameraY - 80 && y < cameraY + 320)
					spriteManager.drawCustomSprite(key, Vec2i(x - cameraX, y - cameraY), 0, 0, queue, color, turned);
			};
			const auto part = [&](RidePart which)  { return gParts[(int)which]; };
			const uint16 BACK = 0x1c10, MIDDLE = 0x9b00;		// The posts are behind the land, what moves is right behind the character
			const Color FAR_AWAY(0.68f, 0.72f, 0.86f);
			for (size_t k = 0; k < act.mCables.size(); ++k)
			{
				const Cable& cable = act.mCables[k];
				if (cable.mToX < cameraX - 80 || cable.mFromX > cameraX + screenWidth + 80)
					continue;
				const bool isZipline = (cable.mKind == Cable::Kind::ZIPLINE);
				for (const Cable::Post& post : cable.mPosts)
				{
					if (post.mX < cameraX - 40 || post.mX > cameraX + screenWidth + 40)
						continue;
					for (int y = post.mFoot + 6 - pinezone::MAST_HEIGHT; y > post.mTop - 20; y -= pinezone::MAST_HEIGHT)
						add(part(isZipline ? RidePart::WOOD : RidePart::STEEL), post.mX, y, BACK);
					add(part(isZipline ? RidePart::WOOD_TOP : RidePart::STEEL_TOP), post.mX, post.mTop, BACK + 1);
				}
				const int first = std::max((cameraX - 16 - cable.mFromX) / STEP, 0);
				const int last = std::min((cameraX + screenWidth + 16 - cable.mFromX) / STEP, (cable.mToX - cable.mFromX) / STEP);
				for (int n = first; n < last; ++n)
				{
					const int x = cable.mFromX + n * STEP;
					const int y = roundToInt(cable.getY((float)x)), next = roundToInt(cable.getY((float)(x + STEP)));
					const uint64 key = gCables[clamp(next - y, -STEEPEST, STEEPEST) + STEEPEST];
					if (!isZipline)
						add(key, x, y - RETURN, BACK + 2, FAR_AWAY);
					add(key, x, y, MIDDLE);
				}
				if (isZipline)
				{
					const State& state = gStates[k];
					const int x = roundToInt(state.mX), y = roundToInt(cable.getY(state.mX));
					const float angle = std::atan(getSlope(cable, state.mX));
					if (y > cameraY - 80 && y < cameraY + 320)
					{
						spriteManager.drawCustomSprite(gGrapple[TROLLEY], Vec2i(x - cameraX, y - cameraY), 0, 0, MIDDLE + 2, Color::WHITE, angle);
						// Hanging down from it, all of it leaning the way it swings
						const Vec2f start = getChainStart(cable, state), hook = getHook(cable, state);
						for (int n = 0; n < madeact::CABLE_CHAIN / LINK_DISTANCE && state.mChain > 1.0f; ++n)
						{
							const float share = (float)n / (float)(madeact::CABLE_CHAIN / LINK_DISTANCE);
							add(gGrapple[LINK], roundToInt(start.x + (hook.x - start.x) * share), roundToInt(start.y + (hook.y - start.y) * share), MIDDLE + 1, Color::WHITE, state.mSwing);
						}
						add(gGrapple[HOOK], roundToInt(hook.x), roundToInt(hook.y), MIDDLE + 1, Color::WHITE, state.mSwing);
					}
					continue;
				}
				const bool isTurned = ((gTicks / 8) & 1) != 0;
				add(part(isTurned ? RidePart::WHEEL_TURNED : RidePart::WHEEL), cable.mFromX, cable.mFromY - RETURN / 2, BACK + 4);
				add(part(isTurned ? RidePart::WHEEL_TURNED : RidePart::WHEEL), cable.mToX, cable.mToY - RETURN / 2, BACK + 4);
				for (int n = 0; n < getNumChairs(cable); ++n)
				{
					const float place = getChair(cable, n);
					const bool isBack = (place > 1.0f);
					const float x = (float)cable.mFromX + (isBack ? (2.0f - place) : place) * (float)(cable.mToX - cable.mFromX);
					if (x < (float)cameraX - 50.0f || x > (float)(cameraX + screenWidth) + 50.0f)
						continue;
					add(part(RidePart::CHAIR), roundToInt(x), roundToInt(cable.getY(x)) - (isBack ? RETURN : 0), isBack ? (BACK + 3) : (MIDDLE + 1), isBack ? FAR_AWAY : Color::WHITE);
				}
			}
		}
	}
}

#endif
