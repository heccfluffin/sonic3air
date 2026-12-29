/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's bigger machines for the Act Machine's bosses (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBossMachines.h"
#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace bossmachines
	{
		namespace
		{
			using namespace pranktools;
			using romsprites::ArtLoad;
			using madeboss::Prop;

			const int NUM_KINDS = (int)Kind::_NUM;

			// Behind each other, from the back to the front. Robotnik in his Egg Mobile is at 0x9e12
			const uint16 QUEUE_BURIED = 0x1f00;			// Behind the ground, in front of the background
			const uint16 QUEUE_FLOOR = 0x9e08;
			const uint16 QUEUE_BACK = 0x9e0f;
			const uint16 QUEUE_HEAD = 0x9e12;
			const uint16 QUEUE_BODY = 0x9e13;
			const uint16 QUEUE_FRONT = 0x9e14;
			const uint16 QUEUE_OVER = 0xae14;
			const uint16 QUEUE_LAVA = 0xae10;			// In front of everything that's in it

			// ----- The parts, see the scripts of the bosses they come from -----

			const uint8 DRILLER_FRAMES[] = { 0, 30, 4, 5, 32, 33, 34, 15, 16, 17, 9, 10, 11 };
			enum DrillerPart { DRILLER_BODY = 0, SHAFT_DOWN, SHAFT_UP, SHAFT_SIDE, DRILL_DOWN, DRILL_UP = DRILL_DOWN + 3, DRILL_SIDE = DRILL_UP + 3 };
			const uint8 FREEZER_FRAMES[] = { 0, 3, 2, 24, 6, 7, 8, 11, 12, 13, 14, 15, 17, 18, 19, 20 };
			enum FreezerPart { FREEZER_BODY = 0, TANK, PLATFORM, NOZZLE, CLOUD };
			const uint8 GEYSER_FRAMES[] = { 0, 2, 3, 4, 5, 32, 33, 34, 36, 37, 38, 11, 12 };
			enum GeyserPart { GUN = 0, PROPELLER, FOAM = 5, WATER = 8, SPLASH = 11 };
			const uint8 THUNDER_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
			enum ThunderPart { THUNDER_BODY = 0, BULB, ORB = 4, ORB_WHITE, LIGHTNING };
			const uint8 ARMS_FRAMES[] = { 0, 1, 2, 3, 4, 8, 12 };
			enum ArmsPart { ARMS_BODY = 0, ARMS_INSIDE, FOREARM, JOINT, FIST, FIST_BACK, EXHAUST };
			const uint8 FORTRESS_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
			enum FortressPart { FORTRESS_BODY = 0, ROTOR, MINE = 4, BURST };
			const uint8 RAFT_FRAMES[] = { 1 };
			const uint8 PILOT_FRAMES[] = { 5, 0, 1, 2 };			// The Egg Mobile with its glass, and his head

			struct Art
			{
				ArtLoad mLoads[2];
				uint32 mPalette;
				uint32 mMapping;
				uint16 mAttributes;
				const uint8* mFrames;
				int mCount;
				int mWhites;			// So many of them can be hit, and flash
			};
			const Art ARTS[NUM_KINDS + 2] =
			{
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x36b340, 0x67e0 } }, 0x06d97c, 0x362608, 0x233f, DRILLER_FRAMES, 13, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x70, 0 } }, 0x0723b0, 0x362cb4, 0xa2a6, FREEZER_FRAMES, 16, 2 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6c, 0 } }, 0x06bf0a, 0x3634d4, 0xa320, GEYSER_FRAMES, 13, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6e, 0 } }, 0x06ee48, 0x3609aa, 0x2430, THUNDER_FRAMES, 8, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x71, 0 }, { ArtLoad::Type::KOSINSKI_MODULED, 0x376874, 0x7b20 } }, 0x0751aa, 0x364a96, 0x23d9, ARMS_FRAMES, 7, 1 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x1715f2, 0x7980 } }, 0x07a1ee, 0x187382, 0x23cc, FORTRESS_FRAMES, 10, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6b, 0 } }, 0x069e80, 0x06820c, 0x052e, PILOT_FRAMES, 4, 1 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x1bee58, 0 } }, 0x0a9d1c, 0x1874b4, 0x2001, RAFT_FRAMES, 1, 0 }		// The rocks in Lava Reef's lava
			};
			const int PILOT = NUM_KINDS;
			const int RAFT = NUM_KINDS + 1;
			const int MOST_FRAMES = 16;

			// And some more that no zone has
			enum Own { ROCK = 0, CRACK, ICE_FLOOR, ICICLE, ICE_BLOCK, VENT, PLATE, PLATE_LIT, POST, NUM_OWN };

			uint64 gKeys[NUM_KINDS + 2][MOST_FRAMES] = {};
			uint64 gWhites[NUM_KINDS + 2] = {};				// Of the first frame, plus one for each of the next
			uint64 gOwn[NUM_OWN] = {};

			// The lava: a picture that repeats, cut into columns, so that its surface can go up and down
			const int LAVA_COLUMN = 16, LAVA_COLUMNS = 8, LAVA_FRAMES = 4, LAVA_DEPTH = 112;
			uint64 gLavaKeys[LAVA_COLUMNS * LAVA_FRAMES] = {};

			// ----- The fight -----

			enum class Move : uint8
			{
				START, REST,
				DIVE, UNDERGROUND, BURST, STUCK, CHARGE, WALL,		// Driller
				FOG, SLAM, STANDS,									// Freezer
				PATROL, TWISTER, TIRED,								// Geyser
				FLOOR, BALL, BOLTS,									// Thunder
				PUNCHES, LEAP, CLAP,								// Arms
				PLUNGE, SUNK, RISES, SHOOTS, DRAINS, SINKS, LEAPS	// Fortress
			};

			struct Thing
			{
				enum class What : uint8 { ROCK, CHIP, CLOUD, ICICLE, BOMB, FLAMES, MINE, BURST, WAVE, DROP, EMBER };
				What mWhat = What::ROCK;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mAngle = 0.0f;
				float mSize = 1.0f;
				int mAge = 0;
				int mWait = 0;			// Before it does anything
				int mState = 0;
				bool mGone = false;
			};

			struct Jet
			{
				float mX = 0.0f;
				int mTicks = -1;		// -1 while it's quiet
				float mHeight = 0.0f;
				int mJumpedOff = 0;
			};

			struct Fist
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				Vec2f mArm;				// Where it belongs
				bool mFlies = false;
				bool mFacingRight = false;
			};

			// Something to stand on: an object of the game that does nothing by itself
			struct Raft
			{
				float mX = 0.0f;
				float mY = 0.0f;		// Its middle
				float mPhase = 0.0f;
				float mWeight = 0.0f;	// With somebody on it, it's a bit lower
				uint32 mObject = 0;
				uint16 mLastX = 0;
				bool mCrushed = false;
			};

			struct Fight
			{
				Move mMove = Move::START;
				int mTicks = 0;
				int mAge = 0;
				int mRound = 0;
				int mCount = 0;
				int mRest = 0;
				Vec2f mFrom;
				Vec2f mAim;
				float mSide = 1.0f;
				bool mIsOver = false;
				float mArena = 0.0f;	// How much of it is there
				Jet mJets[3];
				Fist mFists[2];
				bool mHot[5] = {};
				Vec2f mOrb;
				Vec2f mOrbSpeed;
				int mOrbState = 0;		// 1: on its way, 2: back to him, at full speed
				int mBell = 0;
				int mRoundNumber = 0;
				float mFlow = 0.0f;		// Where the lava flows, and how fast
				float mTilt = 0.0f;		// It's lower on his side
				uint32 mLavaObject = 0;
				uint16 mLavaX = 0;
				bool mHitHimself = false;
			};

			Kind gKind = Kind::DRILLER;
			Fight gFight;
			std::vector<Thing> gThings;
			std::vector<Raft> gRafts;
			float gLeft = 0.0f, gRight = 0.0f;
			int gFrozen = 0;
			uint16 gButtons = 0;
			uint16 gHandling[2] = {};		// Acceleration and deceleration, as they were before the ice
			bool gSlips = false;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }
			Vec2f getCharacter()  { return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			bool isAlive()  { const uint8 state = emu().readMemory8(0xffffb005); return state == 0x02 || state == 0x04; }
			float getGround(float x)  { return (float)madezone::getGround(roundToInt(clamp(x, gLeft, gRight))); }
			float getMiddle()  { return (gLeft + gRight) * 0.5f; }
			void shake()  { emu().writeMemory16(0xffffeecc, 0x0010); }
			bool isNear(const Vec2f& position, float width, float height)
			{
				const Vec2f character = getCharacter();
				return std::fabs(position.x - character.x) < width && std::fabs(position.y - character.y) < height;
			}

			void flyTo(Body& body, const Vec2f& goal, float fastest, float acceleration)
			{
				const Vec2f wanted(clamp((goal.x - body.mPosition.x) * 0.09f, -fastest, fastest), clamp((goal.y - body.mPosition.y) * 0.09f, -fastest, fastest));
				body.mSpeed.x += clamp(wanted.x - body.mSpeed.x, -acceleration, acceleration);
				body.mSpeed.y += clamp(wanted.y - body.mSpeed.y, -acceleration, acceleration);
				body.mPosition += body.mSpeed;
			}

			void begin(Move move)
			{
				gFight.mMove = move;
				gFight.mTicks = 0;
				gFight.mCount = 0;
			}

			// That's the time to hit him
			void rest(Move how, int frames)
			{
				begin(how);
				gFight.mRest = frames;
			}

			Thing* add(Thing::What what, const Vec2f& position, const Vec2f& speed, int wait = 0)
			{
				if (gThings.size() >= 48)
					return nullptr;
				Thing thing;
				thing.mWhat = what;
				thing.mPosition = position;
				thing.mSpeed = speed;
				thing.mWait = wait;
				gThings.push_back(thing);
				return &gThings.back();
			}

			void addChips(const Vec2f& position, int count, float strength)
			{
				for (int k = 0; k < count; ++k)
				{
					if (Thing* chip = add(Thing::What::CHIP, position + Vec2f((roll() - 0.5f) * 26.0f, 0.0f), Vec2f((roll() - 0.5f) * strength, -1.5f - roll() * strength)))
						chip->mSize = 0.25f + roll() * 0.35f;
				}
			}

			// From above, after a warning; at least one of them is where the character is
			void dropFromAbove(Thing::What what, int count, float top)
			{
				for (int k = 0; k < count; ++k)
				{
					const float x = (k == 0) ? getCharacter().x : (gLeft + 24.0f + (gRight - gLeft - 48.0f) * ((float)k - 0.7f + roll() * 0.4f) / (float)(count - 1));
					add(what, Vec2f(clamp(x, gLeft + 16.0f, gRight - 16.0f), top), Vec2f(0.0f, 0.0f), 34 + k * 9);
				}
			}

			float getTop()  { return (float)(int16)emu().readMemory16(0xffffee84); }

			// ----- Ice -----

			void thaw()
			{
				if (gFrozen <= 0)
					return;
				gFrozen = 0;
				emu().writeMemory8(0xffffb02e, 0);
				playSound(0x6f);
				addChips(getCharacter(), 8, 4.0f);
				protect(40);
			}

			void freeze()
			{
				if (gFrozen > 0 || isUntouchable() || !isFree() || (emu().readMemory8(0xffffb02b) & 0x10) != 0)		// Not with a fire shield
					return;
				gFrozen = 120;
				emu().writeMemory8(0xffffb02e, 0x81);
				playSound(0x7f);
				madeboss::comment("FREEZE! Hahaha, get it?", 90);
			}

			void updateFrozen()
			{
				if (gFrozen <= 0)
					return;
				const uint16 buttons = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const uint16 pressed = buttons & ~gButtons;
				gButtons = buttons;
				if (pressed != 0)
					gFrozen = std::max(gFrozen - 14, 1);		// It cracks
				EmulatorInterface& memory = emu();
				if (!isAlive() || memory.readMemory8(0xffffb005) != 0x02)
				{
					gFrozen = 0;
					memory.writeMemory8(0xffffb02e, 0);
					return;
				}
				Vec2f position = getCharacter();
				const float ground = getGround(position.x) - 19.0f;
				position.y = std::min(position.y + 5.0f, ground);
				memory.writeMemory16(0xffffb014, (uint16)roundToInt(position.y));
				for (uint32 address = 0xffffb018; address <= 0xffffb01c; address += 2)
					memory.writeMemory16(address, 0);
				if (--gFrozen <= 0)
				{
					gFrozen = 1;
					thaw();
				}
			}

			void updateSlipping(bool onIce)
			{
				EmulatorInterface& memory = emu();
				const uint16 now[2] = { memory.readMemory16(0xfffff762), memory.readMemory16(0xfffff764) };
				if (onIce)
				{
					if (!gSlips || now[0] != 5 || now[1] != 24)
					{
						gHandling[0] = now[0];
						gHandling[1] = now[1];
						gSlips = true;
						memory.writeMemory16(0xfffff762, 5);
						memory.writeMemory16(0xfffff764, 24);
					}
				}
				else if (gSlips)
				{
					gSlips = false;
					if (now[0] == 5 && now[1] == 24)
					{
						memory.writeMemory16(0xfffff762, gHandling[0]);
						memory.writeMemory16(0xfffff764, gHandling[1]);
					}
				}
			}

			// ----- What flies around -----

			// ----- Lava -----

			const uint32 IDLE_OBJECT = 0x079a52;		// It really does nothing
			const float LAVA_HEIGHT = 34.0f;
			const float RAFT_HALF = 24.0f;
			const float RAFT_TOP = 13.0f;				// Its middle is that far below its top

			float getLavaLevel(float x)
			{
				const float ground = getGround(getMiddle());
				const float level = ground + 58.0f - (58.0f + LAVA_HEIGHT) * gFight.mArena;
				return level + clamp((x - getMiddle()) / (gRight - gLeft), -0.6f, 0.6f) * gFight.mTilt * 26.0f;
			}

			float getLava(float x)  { return getLavaLevel(x) + std::sin((float)gFight.mAge * 0.05f + x * 0.045f) * 1.6f; }

			uint32 createObject()
			{
				EmulatorInterface& memory = emu();
				for (uint32 address = 0xffffb0de + 0x4a * 0x58; address > 0xffffb0de; address -= 0x4a)
				{
					if (memory.readMemory32(address) != 0)
						continue;
					for (uint32 k = 0; k < 0x4a; ++k)
						memory.writeMemory8(address + k, 0);
					memory.writeMemory32(address, IDLE_OBJECT);
					return address;
				}
				return 0;
			}

			void removeObject(uint32& address)
			{
				EmulatorInterface& memory = emu();
				if (address != 0 && memory.readMemory32(address) == IDLE_OBJECT)
				{
					// Nobody may stay on it
					for (int k = 0; k < 2; ++k)
					{
						const uint32 character = 0xffffb000 + k * 0x4a;
						if ((memory.readMemory8(address + 0x2a) & (0x08 << k)) != 0 && memory.readMemory16(character + 0x42) == (uint16)address)
							memory.writeMemory8(character + 0x2a, (memory.readMemory8(character + 0x2a) & ~0x08) | 0x02);
					}
					for (uint32 k = 0; k < 0x4a; ++k)
						memory.writeMemory8(address + k, 0);
				}
				address = 0;
			}

			// Both characters can stand on it, and move with it; true if the first one does
			bool standOn(uint32& address, uint16& lastX, float x, float top, float half)
			{
				EmulatorInterface& memory = emu();
				if (address == 0 || memory.readMemory32(address) != IDLE_OBJECT)
				{
					address = createObject();
					lastX = (uint16)roundToInt(x);
					if (address == 0)
						return false;
				}
				const uint16 nowX = (uint16)roundToInt(x);
				memory.writeMemory16(address + 0x10, nowX);
				memory.writeMemory16(address + 0x14, (uint16)roundToInt(top));
				const uint8 riders = memory.readMemory8(address + 0x2a) & 0x18;
				const float distance = std::min(std::fabs((float)memory.readMemory16(0xffffb010) - x), std::fabs((float)memory.readMemory16(0xffffb05a) - x));
				if (riders != 0 || distance < half + 12.0f)
				{
					uint32 registers[16];
					for (size_t k = 0; k < 16; ++k)
						registers[k] = memory.getRegister(k);
					memory.getRegister(EmulatorInterface::Register::A0) = address;
					memory.getRegister(EmulatorInterface::Register::D1) = (uint32)roundToInt(half);
					memory.getRegister(EmulatorInterface::Register::D2) = lastX;
					memory.getRegister(EmulatorInterface::Register::D3) = 0;
					memory.getRegister(EmulatorInterface::Register::D4) = lastX;
					Application::instance().getSimulation().getCodeExec().executeScriptFunction("PlatformCheckClimbOn", false);
					for (size_t k = 0; k < 16; ++k)
						memory.getRegister(k) = registers[k];
				}
				lastX = nowX;
				return (memory.readMemory8(address + 0x2a) & 0x08) != 0;
			}

			void removeRafts()
			{
				for (Raft& raft : gRafts)
					removeObject(raft.mObject);
				gRafts.clear();
				removeObject(gFight.mLavaObject);
			}

			void addRaft(float x)
			{
				if (gRafts.size() >= 7)
					return;
				Raft raft;
				raft.mX = x;
				raft.mY = getLavaLevel(x) + 30.0f;
				raft.mPhase = roll() * 6.28f;
				gRafts.push_back(raft);
			}

			void addSplash(float x, int count)
			{
				for (int k = 0; k < count; ++k)
					add(Thing::What::EMBER, Vec2f(x + (roll() - 0.5f) * 56.0f, getLavaLevel(x) - 2.0f), Vec2f((roll() - 0.5f) * 5.0f, -2.0f - roll() * 4.0f));
			}

			void updateLava(const Body* body)
			{
				Fight& fight = gFight;
				const float ground = getGround(getMiddle());
				const float distance = 104.0f;
				if (fight.mAge == 30 && !fight.mIsOver)
				{
					// The first ones come up out of the floor, one of them under the character
					const float x = clamp(getCharacter().x, gLeft + 16.0f, gRight - 16.0f);
					addRaft(x);
					for (int k = 1; k < 4; ++k)
					{
						if (x - distance * (float)k > gLeft + 10.0f)
							addRaft(x - distance * (float)k);
						if (x + distance * (float)k < gRight - 10.0f)
							addRaft(x + distance * (float)k);
					}
				}

				// New ones come in from the other side
				if (fight.mFlow != 0.0f && !fight.mIsOver)
				{
					const float start = (fight.mFlow > 0.0f) ? (gLeft - 40.0f) : (gRight + 40.0f);
					float nearest = 1000.0f;
					for (const Raft& raft : gRafts)
						nearest = std::min(nearest, std::fabs(raft.mX - start));
					if (nearest >= distance)
						addRaft(start);
				}

				for (Raft& raft : gRafts)
				{
					raft.mX += fight.mFlow;
					const float goal = getLavaLevel(raft.mX) + std::sin((float)fight.mAge * 0.045f + raft.mPhase) * 2.0f + raft.mWeight - 1.0f;
					raft.mY += clamp(goal - raft.mY, -2.2f, 2.2f);
					const float top = raft.mY - RAFT_TOP;
					bool hasRider = false;
					if (top < ground - 3.0f)
						hasRider = standOn(raft.mObject, raft.mLastX, raft.mX, top, RAFT_HALF);
					else
						removeObject(raft.mObject);			// Back in the floor
					raft.mWeight += ((hasRider ? 3.0f : 0.0f) - raft.mWeight) * 0.15f;
					if (body != nullptr && !fight.mIsOver && fight.mMove != Move::SUNK && fight.mMove != Move::START && std::fabs(raft.mX - body->mPosition.x) < 52.0f && std::fabs(raft.mY - body->mPosition.y) < 44.0f)
					{
						// He goes right through them
						raft.mCrushed = true;
						playSound(0x5f);
						addChips(Vec2f(raft.mX, raft.mY - 6.0f), 7, 4.5f);
					}
					if (raft.mX < gLeft - 60.0f || raft.mX > gRight + 60.0f || (fight.mIsOver && raft.mY - RAFT_TOP > ground + 8.0f))
						raft.mCrushed = true;
					if (raft.mCrushed)
						removeObject(raft.mObject);
				}
				gRafts.erase(std::remove_if(gRafts.begin(), gRafts.end(), [](const Raft& raft) { return raft.mCrushed; }), gRafts.end());

				// It carries whoever falls in, but it's hot
				const float x = getCharacter().x;
				const float lava = getLavaLevel(x);
				if (lava < ground - 9.0f && !fight.mIsOver)
				{
					if (standOn(fight.mLavaObject, fight.mLavaX, getMiddle(), lava + 7.0f, (gRight - gLeft) * 0.5f + 24.0f) && (emu().readMemory8(0xffffb02b) & 0x10) == 0)
					{
						if (!isUntouchable())
							addSplash(x, 6);
						madeboss::hurtBy(x + ((x < getMiddle()) ? -10.0f : 10.0f));
					}
				}
				else
				{
					removeObject(fight.mLavaObject);
				}
			}

			// Between two of the rocks, as far away from him as possible: so there's always a way over a mine
			float findGap()
			{
				const float far = (gFight.mAim.x > getMiddle()) ? gLeft : gRight;
				float best = far + ((gFight.mAim.x > getMiddle()) ? 30.0f : -30.0f);
				float shortest = 1000.0f;
				for (const Raft& raft : gRafts)
				{
					for (float side = -52.0f; side < 60.0f; side += 104.0f)
					{
						const float x = raft.mX + side;
						if (x < gLeft + 12.0f || x > gRight - 12.0f || std::fabs(x - far) >= shortest)
							continue;
						bool isFree = true;
						for (const Raft& other : gRafts)
							isFree &= (std::fabs(other.mX - x) > 40.0f);
						if (isFree)
						{
							shortest = std::fabs(x - far);
							best = x;
						}
					}
				}
				return best;
			}

			void updateThings()
			{
				for (size_t index = 0; index < gThings.size(); ++index)
				{
					Thing thing = gThings[index];			// New ones can be added meanwhile
					if (thing.mWait > 0)
					{
						--thing.mWait;
						if (thing.mWhat == Thing::What::ROCK && thing.mWait % 10 == 0)
							add(Thing::What::DROP, thing.mPosition + Vec2f((roll() - 0.5f) * 16.0f, 4.0f), Vec2f(0.0f, 1.0f));
						gThings[index].mWait = thing.mWait;
						continue;
					}
					++thing.mAge;
					const float ground = getGround(thing.mPosition.x);
					switch (thing.mWhat)
					{
						case Thing::What::ROCK:
						case Thing::What::ICICLE:
						{
							const bool isRock = (thing.mWhat == Thing::What::ROCK);
							thing.mSpeed.y = std::min(thing.mSpeed.y + (isRock ? 0.16f : 0.22f), 6.5f);
							thing.mPosition += thing.mSpeed;
							thing.mAngle += isRock ? 0.05f : 0.0f;
							if (isNear(thing.mPosition, isRock ? 19.0f : 13.0f, 26.0f))
								madeboss::hurtBy(thing.mPosition.x);
							if (thing.mPosition.y > ground - 10.0f)
							{
								thing.mGone = true;
								playSound(isRock ? 0x5f : 0x6f);
								addChips(Vec2f(thing.mPosition.x, ground - 4.0f), 5, 3.5f);
							}
							break;
						}

						case Thing::What::CHIP:
						case Thing::What::DROP:
							thing.mSpeed.y += 0.2f;
							thing.mPosition += thing.mSpeed;
							thing.mAngle += thing.mSpeed.x * 0.1f;
							thing.mGone = (thing.mPosition.y > ground + 6.0f || thing.mAge > 90);
							break;

						case Thing::What::CLOUD:
							thing.mPosition += thing.mSpeed;
							thing.mSpeed = thing.mSpeed * 0.97f;
							if (thing.mPosition.y > ground - 14.0f)
							{
								thing.mPosition.y = ground - 14.0f;
								if (std::fabs(thing.mSpeed.x) < 0.3f)
									thing.mSpeed.x = (roll() - 0.5f) * 2.0f;
							}
							if (thing.mAge > 6 && thing.mAge < 46 && isNear(thing.mPosition, 19.0f, 26.0f))
								freeze();
							thing.mGone = (thing.mAge >= 58);
							break;

						case Thing::What::BOMB:
							thing.mSpeed.y = std::min(thing.mSpeed.y + 0.18f, 6.0f);
							thing.mPosition += thing.mSpeed;
							thing.mAngle += 0.05f;
							if (thing.mPosition.y > ground - 8.0f)
							{
								thing.mPosition.y = ground - 8.0f;
								thing.mSpeed.y *= -0.35f;
							}
							if (thing.mAge > 88)
							{
								thing.mGone = true;
								playSound(0xb4);
								for (int k = 0; k < 3; ++k)
									robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x) + (k - 1) * 16, roundToInt(thing.mPosition.y) - ((k == 1) ? 14 : 0));
								if (isNear(thing.mPosition, 34.0f, 38.0f))
									madeboss::hurtBy(thing.mPosition.x);
							}
							break;

						case Thing::What::FLAMES:
							// First the floor glows
							if (thing.mAge == 34)
								playSound(0x43);
							if (thing.mAge > 40 && thing.mAge < 92 && (emu().readMemory8(0xffffb02b) & 0x10) == 0 && isNear(thing.mPosition + Vec2f(0.0f, -32.0f), 17.0f, 44.0f))
								madeboss::hurtBy(thing.mPosition.x);
							thing.mGone = (thing.mAge > 104);
							break;

						case Thing::What::EMBER:
							thing.mSpeed.y += 0.24f;
							thing.mPosition += thing.mSpeed;
							thing.mGone = (thing.mPosition.y > getLavaLevel(thing.mPosition.x) + 4.0f || thing.mAge > 90);
							break;

						case Thing::What::MINE:
						{
							const float lava = getLava(thing.mPosition.x) - 5.0f;
							if (thing.mState == 0)
							{
								// Up and out of sight, then down on the other side
								thing.mSpeed.y += 0.125f;
								thing.mPosition.y += thing.mSpeed.y;
								if (thing.mAge % 4 == 0)
									add(Thing::What::BURST, thing.mPosition + Vec2f(0.0f, 14.0f), Vec2f());
								if (thing.mSpeed.y >= 0.0f)
								{
									thing.mState = 1;
									thing.mPosition.x = findGap();
								}
							}
							else
							{
								thing.mPosition.x += gFight.mFlow;
								thing.mAngle += gFight.mFlow * 0.02f;
								if (thing.mState == 1)
								{
									thing.mSpeed.y = std::min(thing.mSpeed.y + 0.125f, 6.0f);
									thing.mPosition.y += thing.mSpeed.y;
									if (thing.mPosition.y >= lava)
									{
										thing.mState = 2;
										addSplash(thing.mPosition.x, 5);
										playSound(0x7b);
									}
								}
								else
								{
									thing.mPosition.y = lava;
								}
							}
							const bool hitsHim = (thing.mState == 2 && std::fabs(thing.mPosition.x - gFight.mAim.x) < 42.0f && gFight.mMove != Move::SUNK);
							if (hitsHim || thing.mAge > 900 || (thing.mAge > 20 && isNear(thing.mPosition, 20.0f, 28.0f)))
							{
								thing.mGone = true;
								add(Thing::What::BURST, Vec2f(thing.mPosition.x, thing.mPosition.y + 15.0f), Vec2f());
								playSound(0xb4);
								if (hitsHim)
									gFight.mHitHimself = true;
								else if (isNear(thing.mPosition, 32.0f, 38.0f))
									madeboss::hurtBy(thing.mPosition.x);
							}
							break;
						}

						case Thing::What::BURST:
							thing.mGone = (thing.mAge > 28);
							break;

						case Thing::What::WAVE:
							thing.mPosition.x += thing.mSpeed.x;
							thing.mPosition.y = ground;
							if (isOnGround() && isNear(thing.mPosition + Vec2f(0.0f, -14.0f), 14.0f, 20.0f))
								madeboss::hurtBy(thing.mPosition.x);
							thing.mGone = (thing.mPosition.x < gLeft - 20.0f || thing.mPosition.x > gRight + 20.0f);
							break;

					}
					gThings[index] = thing;
				}
				gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mGone; }), gThings.end());
			}

			// ----- The Driller: comes from below, and gets stuck a lot -----

			void updateDriller(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(body.mPosition.x);
				switch (fight.mMove)
				{
					case Move::START:
						fight.mSide = (character.x < getMiddle()) ? 1.0f : -1.0f;
						begin((fight.mRound++ % 2 == 0) ? Move::DIVE : Move::CHARGE);
						break;

					case Move::DIVE:
						if (fight.mTicks < 50)
						{
							flyTo(body, Vec2f(clamp(character.x + fight.mSide * 70.0f, gLeft + 50.0f, gRight - 50.0f), ground - 112.0f), 3.6f, 0.2f);
							body.mFacingRight = (character.x > body.mPosition.x);
						}
						else if (fight.mTicks < 72)
						{
							body.mSpeed = Vec2f();
							body.mPosition.x += ((fight.mTicks / 2) & 1) ? 1.5f : -1.5f;
							if (fight.mTicks % 8 == 0)
								playSound(0x60);
						}
						else
						{
							const float before = body.mPosition.y;
							body.mSpeed = Vec2f(0.0f, std::min(body.mSpeed.y + 0.6f, 8.0f));
							body.mPosition.y += body.mSpeed.y;
							if (before + 70.0f < ground && body.mPosition.y + 70.0f >= ground)
							{
								playSound(0x59);
								shake();
								addChips(Vec2f(body.mPosition.x, ground), 10, 6.0f);
							}
							if (body.mPosition.y > ground + 74.0f)
							{
								fight.mAim = Vec2f(body.mPosition.x, ground);
								body.mSpeed = Vec2f();
								begin(Move::UNDERGROUND);
							}
						}
						break;

					case Move::UNDERGROUND:
					{
						const int FOLLOWS = body.mIsAngry ? 78 : 104;
						const float fastest = body.mIsAngry ? 4.0f : 3.1f;
						if (fight.mTicks < FOLLOWS)
							fight.mAim.x = clamp(fight.mAim.x + clamp((character.x - fight.mAim.x) * 0.12f, -fastest, fastest), gLeft + 34.0f, gRight - 34.0f);
						if (fight.mTicks % 5 == 0)
							addChips(Vec2f(fight.mAim.x, ground), 1, (fight.mTicks < FOLLOWS) ? 2.0f : 4.5f);
						if (fight.mTicks % 12 == 0)
							playSound(0x60);
						if (fight.mTicks >= FOLLOWS + 30)
						{
							body.mPosition = Vec2f(fight.mAim.x, ground + 74.0f);
							body.mSpeed = Vec2f(0.0f, -10.2f);
							const int count = fight.mCount;
							begin(Move::BURST);
							fight.mCount = count;
							playSound(0x59);
							shake();
							addChips(fight.mAim, 14, 8.0f);
						}
						break;
					}

					case Move::BURST:
						body.mSpeed.y += 0.24f;
						body.mPosition.y += body.mSpeed.y;
						if (body.mSpeed.y > 0.0f && body.mPosition.y >= ground - 46.0f)
						{
							body.mPosition.y = ground - 46.0f;
							body.mSpeed = Vec2f();
							playSound(0x5f);
							shake();
							addChips(Vec2f(body.mPosition.x, ground), 8, 4.0f);
							rest(Move::STUCK, body.mIsAngry ? 78 : 104);
							if (roll() < 0.6f)
								madeboss::comment((roll() < 0.5f) ? "It's STUCK! Who built this thing?!" : "Pull! PULL! Oh, no...", 100);
						}
						break;

					case Move::STUCK:
						body.mPosition.x += (fight.mTicks % 24 < 10) ? (((fight.mTicks / 2) & 1) ? 1.0f : -1.0f) : 0.0f;
						if (fight.mTicks >= fight.mRest)
							begin(Move::START);
						break;

					case Move::CHARGE:
					{
						const float start = (fight.mSide > 0.0f) ? (gRight - 40.0f) : (gLeft + 40.0f);
						body.mFacingRight = (fight.mSide < 0.0f);
						if (fight.mCount == 0)
						{
							flyTo(body, Vec2f(start, ground - 32.0f), 4.0f, 0.22f);
							if (fight.mTicks > 60 && std::fabs(body.mPosition.x - start) < 5.0f)
							{
								fight.mCount = 1;
								fight.mTicks = 0;
								body.mSpeed = Vec2f();
							}
						}
						else if (fight.mTicks < 40)
						{
							body.mPosition.x += ((fight.mTicks / 2) & 1) ? 1.5f : -1.5f;
							if (fight.mTicks % 8 == 0)
								playSound(0xab);
						}
						else
						{
							if (fight.mTicks == 40)
								playSound(0xb6);
							body.mPosition.x -= fight.mSide * (body.mIsAngry ? 5.8f : 4.7f);
							body.mPosition.y = ground - 32.0f;
							if ((fight.mSide > 0.0f) ? (body.mPosition.x < gLeft + 62.0f) : (body.mPosition.x > gRight - 62.0f))
							{
								playSound(0x5f);
								shake();
								dropFromAbove(Thing::What::ROCK, body.mIsAngry ? 7 : 5, getTop() - 12.0f);
								rest(Move::WALL, body.mIsAngry ? 92 : 112);
							}
						}
						break;
					}

					default:		// WALL
						body.mPosition.x += (fight.mTicks % 30 < 8) ? (((fight.mTicks / 2) & 1) ? 1.0f : -1.0f) : 0.0f;
						if (fight.mTicks >= fight.mRest)
							begin(Move::START);
						break;
				}
			}

			// ----- The Freezer: the floor is ice, and so is everybody who gets into its fog -----

			void updateFreezer(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(body.mPosition.x);
				switch (fight.mMove)
				{
					case Move::START:
						fight.mSide = (body.mPosition.x < getMiddle()) ? 1.0f : -1.0f;
						begin((fight.mRound++ % 2 == 0) ? Move::FOG : Move::SLAM);
						break;

					case Move::FOG:
					{
						// Not all the time: there's a gap to get through
						const float start = (fight.mSide > 0.0f) ? (gLeft + 36.0f) : (gRight - 36.0f);
						body.mFacingRight = (fight.mSide > 0.0f);
						if (fight.mCount == 0)
						{
							flyTo(body, Vec2f(start, ground - 100.0f), 3.6f, 0.18f);
							if (fight.mTicks > 40 && std::fabs(body.mPosition.x - start) < 8.0f)
							{
								fight.mCount = 1;
								fight.mTicks = 0;
							}
							break;
						}
						body.mSpeed = Vec2f(fight.mSide * (body.mIsAngry ? 2.1f : 1.6f), 0.0f);
						body.mPosition.x += body.mSpeed.x;
						body.mPosition.y += (ground - 98.0f + std::sin((float)fight.mAge * 0.07f) * 4.0f - body.mPosition.y) * 0.1f;
						const int part = fight.mTicks % 92;
						if (part < 50 && fight.mTicks % 5 == 0)
							add(Thing::What::CLOUD, body.mPosition + Vec2f((roll() - 0.5f) * 8.0f, 36.0f), Vec2f((roll() - 0.5f) * 1.6f, 2.3f + roll() * 0.6f));
						if (part < 50 && fight.mTicks % 16 == 0)
							playSound(0x7f);
						if (gFrozen > 0 || ((fight.mSide > 0.0f) ? (body.mPosition.x > gRight - 36.0f) : (body.mPosition.x < gLeft + 36.0f)))
							begin(Move::SLAM);
						break;
					}

					case Move::SLAM:
					{
						const int FOLLOWS = (gFrozen > 0) ? 58 : body.mIsAngry ? 62 : 80;
						if (fight.mTicks < FOLLOWS)
						{
							flyTo(body, Vec2f(clamp(character.x, gLeft + 32.0f, gRight - 32.0f), ground - 112.0f), 4.0f, 0.24f);
							body.mFacingRight = (character.x > body.mPosition.x);
						}
						else if (fight.mTicks < FOLLOWS + 20)
						{
							body.mSpeed = Vec2f();
							body.mPosition.x += ((fight.mTicks / 2) & 1) ? 1.5f : -1.5f;
							if (fight.mTicks % 8 == 0)
								playSound(0x63);
						}
						else
						{
							body.mSpeed.y = std::min(body.mSpeed.y + 0.75f, 11.0f);
							body.mPosition.y += body.mSpeed.y;
							if (body.mPosition.y >= ground - 73.0f)
							{
								body.mPosition.y = ground - 73.0f;
								body.mSpeed = Vec2f();
								playSound(0x5f);
								shake();
								addChips(Vec2f(body.mPosition.x, ground), 12, 6.0f);
								thaw();
								dropFromAbove(Thing::What::ICICLE, body.mIsAngry ? 7 : 5, getTop() + 8.0f);
								rest(Move::STANDS, body.mIsAngry ? 88 : 112);
							}
						}
						break;
					}

					default:		// STANDS
						if (fight.mTicks >= fight.mRest)
							begin(Move::START);
						break;
				}
			}

			// ----- The Geyser: too high to reach, unless the water helps -----

			const float JET_HEIGHT = 92.0f;

			void updateJets(bool isAngry)
			{
				const uint16 buttons = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const bool jumps = ((buttons & ~gButtons & 0x70) != 0);
				gButtons = buttons;
				int running = 0;
				for (Jet& jet : gFight.mJets)
					running += (jet.mTicks >= 0 && jet.mTicks < 150);
				if (running == 0 && gFight.mArena >= 1.0f)
				{
					int next = (int)(roll() * 3.0f) % 3;
					if (gFight.mJets[next].mTicks >= 0)
						next = (next + 1) % 3;
					gFight.mJets[next].mTicks = 0;
				}
				EmulatorInterface& memory = emu();
				for (Jet& jet : gFight.mJets)
				{
					if (jet.mTicks < 0)
						continue;
					const int WARNS = 40;
					++jet.mTicks;
					jet.mJumpedOff = std::max(jet.mJumpedOff - 1, 0);
					const float ground = getGround(jet.mX);
					if (jet.mTicks < WARNS)
					{
						if (jet.mTicks % 5 == 0)
							add(Thing::What::DROP, Vec2f(jet.mX + (roll() - 0.5f) * 20.0f, ground - 3.0f), Vec2f((roll() - 0.5f) * 1.5f, -2.0f - roll() * 2.0f));
						jet.mHeight = 6.0f;
						continue;
					}
					if (jet.mTicks == WARNS)
						playSound(0x4e);
					const int stays = isAngry ? 120 : 150;
					jet.mHeight = JET_HEIGHT * saturate((float)(jet.mTicks - WARNS) / 16.0f) * saturate((float)(WARNS + 16 + stays + 24 - jet.mTicks) / 24.0f);
					if (jet.mTicks > WARNS + 16 + stays + 24)
					{
						jet.mTicks = -1;
						jet.mHeight = 0.0f;
						continue;
					}

					// It carries whoever is in it up to its top, spinning
					const Vec2f character = getCharacter();
					const float top = ground - jet.mHeight;
					if (jet.mHeight > 24.0f && std::fabs(character.x - jet.mX) < 20.0f && character.y > top - 16.0f && isFree() && isAlive())
					{
						const bool isUp = (std::fabs(character.y - top + 8.0f) < 18.0f);
						const float wanted = clamp((top - 8.0f - character.y) * 0.12f, -6.0f, 1.0f);
						if (isUp && jumps)
						{
							// Off the top, and that's high enough for him
							memory.writeMemory16(0xffffb01a, 0xfa80);
							memory.writeMemory8(0xffffb040, 1);
							playSound(0x62);
							jet.mJumpedOff = 30;
							continue;
						}
						if (jet.mJumpedOff > 0)
							continue;
						memory.writeMemory16(0xffffb01a, (uint16)(int16)roundToInt((wanted - 0.22f) * 256.0f));
						if (!isRolling())
						{
							memory.writeMemory8(0xffffb01e, 0x0e);
							memory.writeMemory8(0xffffb01f, 0x07);
							memory.writeMemory8(0xffffb020, 0x02);
							playSound(0x39);
						}
						memory.writeMemory8(0xffffb02a, (memory.readMemory8(0xffffb02a) | 0x06) & ~0x38);
						memory.writeMemory8(0xffffb040, 0);
					}
				}
			}

			void updateGeyser(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(body.mPosition.x);
				updateJets(body.mIsAngry);
				switch (fight.mMove)
				{
					case Move::START:
						begin((fight.mRound++ % 2 == 0) ? Move::PATROL : Move::TWISTER);
						break;

					case Move::PATROL:
					{
						flyTo(body, Vec2f(getMiddle() + std::sin((float)fight.mAge * 0.016f) * (gRight - gLeft) * 0.36f, ground - 144.0f + std::sin((float)fight.mAge * 0.07f) * 4.0f), 2.6f, 0.1f);
						body.mFacingRight = (character.x > body.mPosition.x);
						const int step = body.mIsAngry ? 48 : 70;
						if (fight.mTicks % step == step - 1)
						{
							add(Thing::What::BOMB, body.mPosition + Vec2f(body.mFacingRight ? 34.0f : -34.0f, 14.0f), Vec2f(clamp((character.x - body.mPosition.x) / 70.0f, -2.6f, 2.6f), -1.0f));
							playSound(0x51);
						}
						if (fight.mTicks > 330)
							begin(Move::START);
						break;
					}

					case Move::TWISTER:
					{
						const int LASTS = body.mIsAngry ? 210 : 250;
						if (fight.mTicks < 50)
						{
							flyTo(body, Vec2f(clamp(body.mPosition.x, gLeft + 60.0f, gRight - 60.0f), ground - 112.0f), 3.0f, 0.16f);
							if (fight.mTicks % 12 == 0)
								playSound(0x63);
							break;
						}
						flyTo(body, Vec2f(clamp(character.x, gLeft + 40.0f, gRight - 40.0f), ground - 108.0f), body.mIsAngry ? 1.25f : 0.9f, 0.05f);
						if (fight.mTicks % 14 == 0)
							playSound(0xc0);
						const float way = body.mPosition.x - character.x;
						if (isFree() && std::fabs(way) < 150.0f)
						{
							// It pulls, but whoever runs gets away
							const float pull = ((way > 0.0f) ? 1.0f : -1.0f) * (1.7f - std::fabs(way) / 150.0f);
							const int x = roundToInt(character.x + pull);
							if (!robotnikraid::isSolid(x + ((way > 0.0f) ? 10 : -10), roundToInt(character.y)))
								emu().writeMemory16(0xffffb010, (uint16)x);
						}
						if (fight.mTicks > 64 && std::fabs(way) < 19.0f && character.y > body.mPosition.y + 30.0f)
							madeboss::hurtBy(body.mPosition.x);
						if (fight.mTicks > 50 + LASTS)
						{
							rest(Move::TIRED, body.mIsAngry ? 96 : 124);
							madeboss::comment("The propeller! It's full of WATER!", 100);
							playSound(0x57);
						}
						break;
					}

					default:		// TIRED
						flyTo(body, Vec2f(clamp(body.mPosition.x, gLeft + 44.0f, gRight - 44.0f), ground - 52.0f + std::sin((float)fight.mAge * 0.2f) * 3.0f), 2.4f, 0.12f);
						if (fight.mTicks % 9 == 0)
							add(Thing::What::DROP, body.mPosition + Vec2f((roll() - 0.5f) * 40.0f, 24.0f), Vec2f(0.0f, 0.5f));
						if (fight.mTicks >= fight.mRest)
							begin(Move::START);
						break;
				}
			}

			// ----- The Thunder: the floor is electric, but not everywhere -----

			const int PLATES = 5;
			const int PLATE_WARNS = 70;
			const int PLATE_LASTS = 40;
			float getPlateWidth()  { return (gRight - gLeft) / (float)PLATES; }
			int getPlateAt(float x)  { return clamp((int)((x - gLeft) / getPlateWidth()), 0, PLATES - 1); }

			void updateThunder(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(body.mPosition.x);
				const bool isInsulated = (emu().readMemory8(0xffffb02b) & 0x20) != 0;		// The lightning shield
				body.mFacingRight = (character.x > body.mPosition.x);
				switch (fight.mMove)
				{
					case Move::START:
					{
						static const Move MOVES[3] = { Move::FLOOR, Move::BALL, Move::BOLTS };
						begin(MOVES[fight.mRound++ % 3]);
						break;
					}

					case Move::FLOOR:
					{
						const int ROUND = PLATE_WARNS + PLATE_LASTS + 16;
						const int part = fight.mTicks % ROUND;
						flyTo(body, Vec2f(getMiddle() + std::sin((float)fight.mAge * 0.013f) * 120.0f, ground - 92.0f + std::sin((float)fight.mAge * 0.06f) * 6.0f), 2.0f, 0.08f);
						if (part == 1)
						{
							// A safe one is never further than two plates away
							const int here = getPlateAt(character.x);
							const int safe = clamp(here + (int)(roll() * 5.0f) - 2, 0, PLATES - 1);
							const int alsoSafe = body.mIsAngry ? safe : (safe + 1 + (int)(roll() * (float)(PLATES - 1))) % PLATES;
							for (int k = 0; k < PLATES; ++k)
								fight.mHot[k] = (k != safe && k != alsoSafe);
						}
						if (part < PLATE_WARNS && part % 14 == 1)
							playSound(0x5b);
						if (part == PLATE_WARNS)
							playSound(0x78);
						if (part >= PLATE_WARNS && part < PLATE_WARNS + PLATE_LASTS && fight.mHot[getPlateAt(character.x)] && character.y > ground - 32.0f && !isInsulated)
							madeboss::hurtBy(body.mPosition.x);
						if (fight.mTicks >= ROUND * 3 - 2)
							rest(Move::REST, body.mIsAngry ? 72 : 96);
						break;
					}

					case Move::BALL:
						flyTo(body, Vec2f(getMiddle() + ((fight.mSide > 0.0f) ? 90.0f : -90.0f), ground - 112.0f), 2.6f, 0.12f);
						if (fight.mTicks == 1)
						{
							fight.mSide = -fight.mSide;
							fight.mOrbState = 0;
						}
						if (fight.mTicks == 60)
						{
							fight.mOrb = body.mPosition + Vec2f(0.0f, 20.0f);
							fight.mOrbSpeed = Vec2f((character.x > fight.mOrb.x) ? 1.9f : -1.9f, 0.0f);
							fight.mOrbState = 1;
							playSound(0x51);
							madeboss::comment("Don't you DARE to send that back!", 110);
						}
						if (fight.mOrbState == 1)
						{
							fight.mOrbSpeed.y += 0.2f;
							fight.mOrb += fight.mOrbSpeed;
							if (fight.mOrb.y > ground - 16.0f && fight.mOrbSpeed.y > 0.0f)
							{
								fight.mOrb.y = ground - 16.0f;
								fight.mOrbSpeed.y = body.mIsAngry ? -4.6f : -5.4f;
								fight.mOrbSpeed.x = clamp(fight.mOrbSpeed.x + ((character.x > fight.mOrb.x) ? 1.1f : -1.1f), -2.8f, 2.8f);
								playSound(0x7b);
								++fight.mCount;
							}
							if ((fight.mOrb.x < gLeft + 18.0f && fight.mOrbSpeed.x < 0.0f) || (fight.mOrb.x > gRight - 18.0f && fight.mOrbSpeed.x > 0.0f))
								fight.mOrbSpeed.x *= -1.0f;
							if (isNear(fight.mOrb, 24.0f, 28.0f))
							{
								if (isRolling() && !isUntouchable())
								{
									// Back to the sender
									fight.mOrbState = 2;
									playSound(0x44);
									emu().writeMemory16(0xffffb01a, 0xfd00);
								}
								else if (!isInsulated)
								{
									madeboss::hurtBy(fight.mOrb.x);
								}
							}
							if (fight.mCount >= 7)
							{
								robotnikraid::spawnExplosion(roundToInt(fight.mOrb.x), roundToInt(fight.mOrb.y));
								playSound(0xb4);
								fight.mOrbState = 0;
								begin(Move::START);
							}
						}
						else if (fight.mOrbState == 2)
						{
							Vec2f way = body.mPosition - fight.mOrb;
							const float distance = std::sqrt(way.x * way.x + way.y * way.y);
							if (distance < 24.0f)
							{
								fight.mOrbState = 0;
								robotnikraid::spawnExplosion(roundToInt(fight.mOrb.x), roundToInt(fight.mOrb.y));
								rest(Move::REST, body.mIsAngry ? 90 : 116);
								madeboss::hitFromAfar();
							}
							else
							{
								fight.mOrb += way * (7.0f / distance);
							}
						}
						break;

					case Move::BOLTS:
					{
						const int ROUND = body.mIsAngry ? 88 : 104;
						const int part = fight.mTicks % ROUND;
						const float fastest = (part < 40) ? (body.mIsAngry ? 3.0f : 2.4f) : 0.0f;
						if (fastest > 0.0f)
							flyTo(body, Vec2f(clamp(character.x, gLeft + 30.0f, gRight - 30.0f), ground - 112.0f), fastest, 0.2f);
						else
							body.mSpeed = Vec2f();
						if (part >= 40 && part < 58 && part % 6 == 0)
							playSound(0x63);
						if (part == 58)
							playSound(0x78);
						if (part >= 58 && part < 58 + 24 && std::fabs(character.x - body.mPosition.x) < 21.0f && character.y > body.mPosition.y && !isInsulated)
							madeboss::hurtBy(body.mPosition.x);
						if (part == 60)
						{
							// It runs along the floor, too
							add(Thing::What::WAVE, Vec2f(body.mPosition.x - 14.0f, ground), Vec2f(-3.2f, 0.0f));
							add(Thing::What::WAVE, Vec2f(body.mPosition.x + 14.0f, ground), Vec2f(3.2f, 0.0f));
						}
						if (fight.mTicks >= ROUND * (body.mIsAngry ? 4 : 3) - 2)
							rest(Move::REST, body.mIsAngry ? 78 : 100);
						break;
					}

					default:		// REST: it has to be charged again
						flyTo(body, Vec2f(clamp(body.mPosition.x, gLeft + 44.0f, gRight - 44.0f), ground - 58.0f + std::sin((float)fight.mAge * 0.08f) * 4.0f), 2.8f, 0.14f);
						if (fight.mTicks >= fight.mRest)
							begin(Move::START);
						break;
				}
			}

			// ----- The Big Arms: a boxing match -----

			const Vec2f FIST_AT(-42.0f, -2.0f);			// Seen from its arm

			Vec2f getArmHome(const Body& body, int which)
			{
				const float side = body.mFacingRight ? -1.0f : 1.0f;
				const float bob = std::sin((float)gFight.mAge * 0.09f + (float)which * 1.8f) * 2.0f;
				return body.mPosition + ((which == 0) ? Vec2f(-13.0f * side, 13.0f + bob) : Vec2f(-26.0f * side, -3.0f + bob));
			}

			Vec2f getFistAt(const Fist& fist)  { return fist.mArm + Vec2f(fist.mFacingRight ? -FIST_AT.x : FIST_AT.x, FIST_AT.y); }

			void setArms(const Body& body)
			{
				for (int k = 0; k < 2; ++k)
				{
					Fist& fist = gFight.mFists[k];
					fist.mFacingRight = body.mFacingRight;
					fist.mArm = getArmHome(body, k);
					fist.mPosition = getFistAt(fist);
				}
			}

			void updateFists(const Body& body)
			{
				for (int k = 0; k < 2; ++k)
				{
					Fist& fist = gFight.mFists[k];
					// Before a punch, the whole arm goes there
					const bool isAiming = (fist.mFlies && gFight.mMove == Move::PUNCHES && fist.mSpeed.x == 0.0f);
					const Vec2f goal = isAiming ? (fist.mPosition - Vec2f(fist.mFacingRight ? -FIST_AT.x : FIST_AT.x, FIST_AT.y)) : getArmHome(body, k);
					fist.mArm += (goal - fist.mArm) * (isAiming ? 0.6f : 0.3f);
					if (fist.mFlies)
					{
						fist.mPosition += fist.mSpeed;
						if (isNear(fist.mPosition, 25.0f, 27.0f) && std::fabs(fist.mSpeed.x) > 0.5f)
							madeboss::hurtBy(fist.mPosition.x);
						continue;
					}
					fist.mFacingRight = body.mFacingRight;
					const Vec2f way = getFistAt(fist) - fist.mPosition;
					fist.mPosition += (std::fabs(way.x) + std::fabs(way.y) < 14.0f) ? way : (way * 0.3f);
				}
			}

			void ringBell()
			{
				gFight.mBell = 110;
				++gFight.mRoundNumber;
				playSound(0xa9);
			}

			void updateRopes()
			{
				if (gFight.mArena < 1.0f || !isFree())
					return;
				const Vec2f character = getCharacter();
				const float speed = (float)(int16)emu().readMemory16(0xffffb018) / 256.0f;
				if ((character.x < gLeft + 20.0f && speed < -1.5f) || (character.x > gRight - 20.0f && speed > 1.5f))
				{
					// The ropes give everything back, and a bit more
					const float back = -clamp(speed * 1.15f, -8.0f, 8.0f);
					emu().writeMemory16(0xffffb018, (uint16)(int16)roundToInt(back * 256.0f));
					emu().writeMemory16(0xffffb01c, (uint16)(int16)roundToInt(back * 256.0f));
					emu().writeMemory8(0xffffb02a, emu().readMemory8(0xffffb02a) ^ 0x01);
					playSound(0xb1);
				}
			}

			void updateArms(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(body.mPosition.x);
				updateRopes();
				updateFists(body);
				switch (fight.mMove)
				{
					case Move::START:
					{
						fight.mSide = (character.x < getMiddle()) ? 1.0f : -1.0f;
						const int next = fight.mRound++ % (body.mIsAngry ? 3 : 2);
						begin((next == 0) ? Move::PUNCHES : (next == 1) ? Move::LEAP : Move::CLAP);
						break;
					}

					case Move::PUNCHES:
					{
						// Low: jump over it. High: stay down
						const int ROUND = body.mIsAngry ? 118 : 140;
						const int PULLS = body.mIsAngry ? 34 : 46;
						const float place = (fight.mSide > 0.0f) ? (gRight - 66.0f) : (gLeft + 66.0f);
						body.mFacingRight = (fight.mSide < 0.0f);
						flyTo(body, Vec2f(place, ground - 42.0f + std::sin((float)fight.mAge * 0.08f) * 3.0f), 3.4f, 0.16f);
						if (fight.mTicks < 50)
							break;
						const int part = (fight.mTicks - 50) % ROUND;
						const int punch = (fight.mTicks - 50) / ROUND;
						if (punch >= (body.mIsAngry ? 4 : 3))
						{
							rest(Move::REST, body.mIsAngry ? 72 : 96);
							break;
						}
						Fist& fist = fight.mFists[punch & 1];
						const float height = ((punch * 7 + fight.mRound) % 3 == 1) ? (ground - 62.0f) : (ground - 17.0f);
						const float way = -fight.mSide;
						if (part == 0)
						{
							fist.mFlies = true;
							fist.mSpeed = Vec2f();
							playSound(0x4a);
						}
						if (part < PULLS)
						{
							const Vec2f goal(body.mPosition.x + way * 58.0f + ((part > PULLS - 14) ? (-way * 14.0f + ((part & 2) ? 1.5f : -1.5f)) : 0.0f), height);
							fist.mPosition += (goal - fist.mPosition) * 0.18f;
						}
						else if (part == PULLS)
						{
							fist.mSpeed = Vec2f(way * (body.mIsAngry ? 8.0f : 6.6f), 0.0f);
							playSound(0x61);
						}
						else if (fist.mFlies)
						{
							if (fist.mSpeed.x * way > 0.0f)
							{
								if ((way < 0.0f) ? (fist.mPosition.x < gLeft + 22.0f) : (fist.mPosition.x > gRight - 22.0f))
								{
									fist.mSpeed.x = -way * 0.4f;
									playSound(0x5f);
									shake();
								}
							}
							else
							{
								fist.mSpeed.x = clamp(fist.mSpeed.x - way * 0.5f, -10.0f, 10.0f);
								if ((body.mPosition.x - fist.mPosition.x) * way > -62.0f)
								{
									fist.mFlies = false;
									fist.mSpeed = Vec2f();
								}
							}
						}
						if (part == ROUND - 1)
							fist.mFlies = false;
						break;
					}

					case Move::LEAP:
					{
						// Up, and down where the character is
						const int TIME = body.mIsAngry ? 50 : 62;
						if (fight.mTicks < 34)
						{
							flyTo(body, Vec2f(body.mPosition.x, ground - 33.0f), 2.0f, 0.14f);
							body.mFacingRight = (character.x > body.mPosition.x);
							fight.mFrom = body.mPosition;
							fight.mAim = Vec2f(clamp(character.x, gLeft + 44.0f, gRight - 44.0f), ground - 33.0f);
							break;
						}
						const float share = saturate((float)(fight.mTicks - 34) / (float)TIME);
						if (fight.mTicks == 34)
							playSound(0xb1);
						if (share < 0.45f)
							fight.mAim.x = clamp(character.x, gLeft + 44.0f, gRight - 44.0f);
						body.mPosition.x += (fight.mAim.x - body.mPosition.x) * ((share < 0.45f) ? 0.1f : 0.16f);
						body.mPosition.y = fight.mFrom.y + (fight.mAim.y - fight.mFrom.y) * share - std::sin(share * 3.1416f) * 112.0f;
						body.mSpeed = Vec2f(0.0f, (share > 0.5f) ? 4.0f : -4.0f);
						if (share >= 1.0f)
						{
							playSound(0x5f);
							shake();
							add(Thing::What::WAVE, Vec2f(body.mPosition.x - 24.0f, ground), Vec2f(-3.4f, 0.0f));
							add(Thing::What::WAVE, Vec2f(body.mPosition.x + 24.0f, ground), Vec2f(3.4f, 0.0f));
							body.mSpeed = Vec2f();
							const int jumps = fight.mCount + 1;
							if (jumps < (body.mIsAngry ? 3 : 2))
							{
								begin(Move::LEAP);
								fight.mCount = jumps;
							}
							else
							{
								rest(Move::REST, body.mIsAngry ? 76 : 100);
							}
						}
						break;
					}

					case Move::CLAP:
					{
						// From both sides at once
						flyTo(body, Vec2f(getMiddle(), ground - 108.0f), 3.0f, 0.14f);
						const int part = fight.mTicks % 150;
						for (int k = 0; k < 2; ++k)
						{
							Fist& fist = fight.mFists[k];
							const float side = (k == 0) ? -1.0f : 1.0f;
							fist.mFlies = true;
							fist.mFacingRight = (k == 0);
							if (part < 62)
							{
								fist.mSpeed = Vec2f();
								fist.mPosition += (Vec2f((k == 0) ? (gLeft + 24.0f) : (gRight - 24.0f), ground - 17.0f) - fist.mPosition) * 0.11f;
								if (part > 44)
									fist.mPosition.x += (part & 2) ? 1.5f : -1.5f;
							}
							else if (part == 62)
							{
								fist.mSpeed = Vec2f(-side * 5.4f, 0.0f);
								if (k == 0)
									playSound(0x61);
							}
							else if ((fist.mPosition.x - getMiddle()) * side < 20.0f)
							{
								if (fist.mSpeed.x != 0.0f && k == 0)
								{
									playSound(0x5f);
									shake();
								}
								fist.mSpeed = Vec2f();
							}
						}
						if (fight.mTicks >= 296)
						{
							fight.mFists[0].mFlies = fight.mFists[1].mFlies = false;
							rest(Move::REST, 76);
						}
						break;
					}

					default:		// REST: out of breath
						body.mSpeed.x *= 0.8f;
						flyTo(body, Vec2f(body.mPosition.x, ground - 33.0f + std::sin((float)fight.mAge * 0.16f) * 2.0f), 2.2f, 0.12f);
						if (fight.mTicks >= fight.mRest)
							begin(Move::START);
						break;
				}
			}

			// ----- The Fortress, as in Lava Reef: it stands in the lava, and its own mines come back to it -----

			void updateFortress(Body& body)
			{
				Fight& fight = gFight;
				const float DEEP = 74.0f;
				const float level = getLavaLevel(body.mPosition.x);
				const float FLOATS = 17.0f;
				const auto goTo = [&fight](float flow, float tilt)
				{
					fight.mFlow += clamp(flow - fight.mFlow, -0.02f, 0.02f);
					if (flow == 0.0f && std::fabs(fight.mFlow) < 0.02f)
						fight.mFlow = 0.0f;
					fight.mTilt += clamp(tilt - fight.mTilt, -0.016f, 0.016f);
				};
				const float side = (fight.mAim.x > getMiddle()) ? 1.0f : -1.0f;
				if (fight.mHitHimself)
				{
					fight.mHitHimself = false;
					if (fight.mRound == 1 || roll() < 0.4f)
						madeboss::comment((roll() < 0.5f) ? "OW! Who put MINES there?!" : "OW! That one was for YOU!", 90);
					madeboss::hitFromAfar();
					if (fight.mIsOver)
						return;
				}
				switch (fight.mMove)
				{
					case Move::START:
						fight.mAim = Vec2f((getCharacter().x < getMiddle()) ? (gRight - 38.0f) : (gLeft + 38.0f), level);
						body.mSpeed = Vec2f(0.0f, -2.0f);
						begin(Move::PLUNGE);
						break;

					case Move::PLUNGE:
					case Move::SINKS:
					{
						goTo(0.0f, 0.0f);
						const bool wasOut = (body.mPosition.y < level);
						if (fight.mMove == Move::PLUNGE)
						{
							body.mSpeed.y = std::min(body.mSpeed.y + 0.25f, 5.0f);
							body.mPosition.y += body.mSpeed.y;
						}
						else
						{
							body.mPosition.y += 1.1f;
						}
						if (wasOut && body.mPosition.y >= level)
						{
							playSound(0x7a);
							addSplash(body.mPosition.x, 14);
						}
						if (body.mPosition.y > level + DEEP)
						{
							if (fight.mMove == Move::SINKS)
								fight.mAim.x = gLeft + gRight - fight.mAim.x;
							begin(Move::SUNK);
						}
						break;
					}

					case Move::SUNK:
						// Bubbles show where he'll come up
						goTo(0.0f, 0.0f);
						body.mPosition = Vec2f(fight.mAim.x, getLavaLevel(fight.mAim.x) + DEEP);
						body.mFacingRight = (fight.mAim.x < getMiddle());
						if (fight.mTicks % 5 == 0)
							addSplash(fight.mAim.x, 2);
						if (fight.mTicks % 22 == 1)
							playSound(0x43);
						if (fight.mTicks > (body.mIsAngry ? 64 : 84))
						{
							++fight.mRound;
							begin(Move::RISES);
							body.mSpeed = Vec2f(0.0f, -5.4f);
							playSound(0x7a);
							shake();
							addSplash(fight.mAim.x, 14);
						}
						break;

					case Move::RISES:
						body.mSpeed.y += 0.125f;
						body.mPosition.y += body.mSpeed.y;
						if (body.mSpeed.y > 0.0f && body.mPosition.y >= level - FLOATS)
						{
							addSplash(body.mPosition.x, 8);
							begin(Move::SHOOTS);
						}
						break;

					case Move::SHOOTS:
					case Move::DRAINS:
					{
						goTo(side * (body.mIsAngry ? 1.3f : 0.95f), side);
						body.mPosition.x = fight.mAim.x;
						body.mPosition.y += (level - FLOATS + std::sin((float)fight.mAge * 0.07f) * 2.0f - body.mPosition.y) * 0.2f;
						if (fight.mMove == Move::SHOOTS)
						{
							const int step = body.mIsAngry ? 76 : 98;
							if (fight.mTicks >= 40 && (fight.mTicks - 40) % step == 0)
							{
								add(Thing::What::MINE, body.mPosition + Vec2f(0.0f, -30.0f), Vec2f(0.0f, -8.0f));
								add(Thing::What::BURST, body.mPosition + Vec2f(0.0f, -34.0f), Vec2f());
								playSound(0x51);
								if (++fight.mCount >= (body.mIsAngry ? 4 : 3))
								{
									begin(Move::DRAINS);
									break;
								}
							}
						}
						// It spits now and then, and more when he's angry
						if (fight.mTicks % (body.mIsAngry ? 90 : 170) == 60)
						{
							const float x = clamp(getCharacter().x + side * -30.0f + (roll() - 0.5f) * 40.0f, gLeft + 14.0f, gRight - 14.0f);
							add(Thing::What::FLAMES, Vec2f(x, getLavaLevel(x) + 2.0f), Vec2f());
						}
						if (fight.mMove == Move::DRAINS)
						{
							bool hasMines = false;
							for (const Thing& thing : gThings)
								hasMines |= (thing.mWhat == Thing::What::MINE);
							if ((!hasMines && fight.mTicks > 20) || fight.mTicks > 700)
							{
								if (body.mIsAngry)
								{
									begin(Move::LEAPS);
									fight.mFrom = body.mPosition;
									playSound(0x7a);
									addSplash(body.mPosition.x, 14);
								}
								else
								{
									begin(Move::SINKS);
								}
							}
						}
						break;
					}

					case Move::LEAPS:
					{
						// Over everybody's head to the other side
						goTo(0.0f, 0.0f);
						const float share = saturate((float)fight.mTicks / 92.0f);
						const float goal = gLeft + gRight - fight.mAim.x;
						body.mPosition.x = fight.mFrom.x + (goal - fight.mFrom.x) * share;
						body.mPosition.y = level - FLOATS + share * share * 40.0f - std::sin(share * 3.1416f) * 122.0f;
						if (share >= 1.0f)
						{
							fight.mAim.x = goal;
							body.mPosition.x = goal;
							shake();
							playSound(0x7a);
							addSplash(goal, 14);
							body.mFacingRight = (goal < getMiddle());
							++fight.mRound;
							begin(Move::SHOOTS);
						}
						break;
					}

					default:
						begin(Move::START);
						break;
				}
			}

			// ----- Pictures -----

			uint32 toPixel(int red, int green, int blue, int alpha = 255)  { return ((uint32)clamp(alpha, 0, 255) << 24) | ((uint32)clamp(blue, 0, 255) << 16) | ((uint32)clamp(green, 0, 255) << 8) | (uint32)clamp(red, 0, 255); }

			// The same noise each time
			float getNoise(int x, int y)
			{
				uint32 value = (uint32)x * 374761393u + (uint32)y * 668265263u;
				value = (value ^ (value >> 13)) * 1274126177u;
				return (float)((value ^ (value >> 16)) & 0xff) / 255.0f;
			}

			void paintOwn(int picture, Bitmap& bitmap, Vec2i& origin)
			{
				switch (picture)
				{
					case ROCK:
						bitmap.create(27, 25, 0);
						for (int y = 0; y < 25; ++y)
						{
							for (int x = 0; x < 27; ++x)
							{
								const float dx = ((float)x - 13.0f) / 13.0f, dy = ((float)y - 12.0f) / 12.0f;
								const float angle = std::atan2(dy, dx);
								const float edge = 0.86f + 0.1f * std::sin(angle * 5.0f + 0.7f) + 0.05f * std::sin(angle * 9.0f);
								const float distance = std::sqrt(dx * dx + dy * dy);
								if (distance > edge)
									continue;
								// Flat sides, the light comes from the upper left
								const float side = std::floor((angle + 3.1416f) / 1.05f) * 1.05f - 3.1416f + 0.5f;
								const float light = (distance > edge - 0.09f) ? 0.2f : (0.62f - 0.3f * std::cos(side - 0.8f) * ((distance > 0.45f) ? 1.0f : 0.25f) + getNoise(x / 2, y / 2) * 0.1f);
								bitmap.setPixel(x, y, toPixel((int)(214.0f * light), (int)(186.0f * light), (int)(168.0f * light)));
							}
						}
						origin = Vec2i(13, 12);
						break;

					case CRACK:
						// Broken ground, seen from the side: a low heap
						bitmap.create(56, 14, 0);
						for (int x = 0; x < 56; ++x)
						{
							const float height = 12.0f * std::sin(((float)x + 0.5f) / 56.0f * 3.1416f) * (0.65f + 0.35f * getNoise(x / 5, 3));
							for (int y = 0; y < 14; ++y)
							{
								const float up = 13.0f - (float)y;
								if (up > height)
									continue;
								const float light = (up > height - 1.5f) ? 0.95f : (0.42f + 0.3f * getNoise(x / 3, y / 3));
								bitmap.setPixel(x, y, toPixel((int)(190.0f * light), (int)(148.0f * light), (int)(112.0f * light)));
							}
						}
						origin = Vec2i(28, 12);
						break;

					case ICE_FLOOR:
						// Eight in a row; the left and right edges fit to each other
						bitmap.create(50, 13, 0);
						for (int y = 0; y < 13; ++y)
						{
							for (int x = 0; x < 50; ++x)
							{
								const float drip = 7.0f + 3.0f * std::sin((float)x / 50.0f * 6.2832f * 2.0f) + 2.0f * std::sin((float)x / 50.0f * 6.2832f * 5.0f);
								if ((float)y > drip)
									continue;
								const bool shine = ((x + y * 2) % 25) < 4 && y > 1 && y < 6;
								const uint32 color = (y == 0) ? toPixel(255, 255, 255) : (y == 1) ? toPixel(206, 238, 255) : ((float)y > drip - 1.2f) ? toPixel(70, 130, 214) : shine ? toPixel(238, 250, 255) : toPixel(136 - y * 4, 200 - y * 6, 246);
								bitmap.setPixel(x, y, color);
							}
						}
						origin = Vec2i(0, 2);
						break;

					case ICICLE:
						bitmap.create(13, 30, 0);
						for (int y = 0; y < 30; ++y)
						{
							const float half = 6.0f * (1.0f - (float)y / 30.0f) + ((y % 9 < 3) ? 0.6f : 0.0f);
							for (int x = 0; x < 13; ++x)
							{
								const float side = (float)x + 0.5f - 6.5f;
								if (std::fabs(side) > half)
									continue;
								bitmap.setPixel(x, y, (std::fabs(side) > half - 1.0f) ? toPixel(64, 116, 204) : (side < -half * 0.2f) ? toPixel(240, 252, 255) : (side < half * 0.4f) ? toPixel(172, 220, 250) : toPixel(116, 176, 238));
							}
						}
						origin = Vec2i(6, 15);
						break;

					case ICE_BLOCK:
						bitmap.create(38, 44, 0);
						for (int y = 0; y < 44; ++y)
						{
							for (int x = 0; x < 38; ++x)
							{
								const bool isCorner = (std::min(x, 37 - x) + std::min(y, 43 - y)) < 4;
								if (isCorner)
									continue;
								const bool isEdge = (x < 2 || y < 2 || x > 35 || y > 41);
								const bool shine = (std::abs(x + y - 26) < 3 || std::abs(x + y - 33) < 1) && x > 3 && y > 3;
								bitmap.setPixel(x, y, isEdge ? toPixel(226, 248, 255, 235) : shine ? toPixel(255, 255, 255, 210) : toPixel(130, 204, 250, 128));
							}
						}
						origin = Vec2i(19, 22);
						break;

					case VENT:
						bitmap.create(48, 9, 0);
						for (int y = 0; y < 9; ++y)
						{
							for (int x = 0; x < 48; ++x)
							{
								const int in = (y < 3) ? 0 : 4;
								if (x < in || x >= 48 - in)
									continue;
								const float light = (y == 0) ? 1.0f : (y < 3) ? 0.78f : (((x - 4) % 10) < 3) ? 0.62f : 0.24f;
								const float round = 0.6f + 0.4f * std::sin((float)x / 48.0f * 3.1416f);
								bitmap.setPixel(x, y, toPixel((int)(196.0f * light * round), (int)(204.0f * light * round), (int)(232.0f * light * round)));
							}
						}
						origin = Vec2i(24, 1);
						break;

					case PLATE:
					case PLATE_LIT:
					{
						const bool lit = (picture == PLATE_LIT);
						bitmap.create(76, 10, 0);
						for (int y = 0; y < 10; ++y)
						{
							for (int x = 0; x < 76; ++x)
							{
								const bool isEdge = (y == 0 || y == 9 || x == 0 || x == 75);
								const bool isLamp = (y > 2 && y < 7 && (x % 19) > 5 && (x % 19) < 14);
								const bool isBolt = !isLamp && y == 5 && (x % 19) == 1;
								uint32 color = isEdge ? toPixel(40, 44, 66) : (y == 1) ? toPixel(228, 234, 250) : (y < 3) ? toPixel(160, 166, 196) : toPixel(104, 108, 142);
								if (isLamp)
									color = lit ? ((y == 3) ? toPixel(255, 255, 220) : toPixel(255, 214, 40)) : ((y == 3) ? toPixel(80, 122, 96) : toPixel(36, 78, 58));
								else if (isBolt)
									color = toPixel(230, 230, 240);
								bitmap.setPixel(x, y, color);
							}
						}
						origin = Vec2i(38, 1);
						break;
					}

					case POST:
						bitmap.create(16, 66, 0);
						for (int y = 0; y < 66; ++y)
						{
							for (int x = 0; x < 16; ++x)
							{
								const float side = ((float)x + 0.5f - 8.0f);
								const bool isPad = (y % 18) < 13 && y > 6;
								const float half = (y < 6) ? 4.0f : isPad ? 7.5f : 3.5f;
								if (std::fabs(side) > half)
									continue;
								const float light = (std::fabs(side) > half - 1.0f) ? 0.35f : (side < -half * 0.2f) ? 1.0f : (side < half * 0.35f) ? 0.8f : 0.58f;
								if (isPad)
									bitmap.setPixel(x, y, (((y / 18) & 1) != 0) ? toPixel((int)(60.0f * light), (int)(96.0f * light), (int)(238.0f * light)) : toPixel((int)(238.0f * light), (int)(44.0f * light), (int)(44.0f * light)));
								else
									bitmap.setPixel(x, y, (y < 6) ? toPixel((int)(255.0f * light), (int)(210.0f * light), (int)(70.0f * light)) : toPixel((int)(190.0f * light), (int)(190.0f * light), (int)(206.0f * light)));
							}
						}
						origin = Vec2i(8, 65);
						break;

					default:
						bitmap.create(1, 1, 0);
						break;
				}
			}

			// Bright at the surface, darker below, with currents that drift along
			void paintLava(int frame, Bitmap& whole)
			{
				const int width = LAVA_COLUMN * LAVA_COLUMNS;
				whole.create(width, LAVA_DEPTH, 0);
				static const uint32 COLORS[6] = { toPixel(96, 8, 16), toPixel(150, 16, 12), toPixel(204, 40, 8), toPixel(240, 88, 8), toPixel(255, 156, 24), toPixel(255, 232, 104) };
				const float turn = (float)frame / (float)LAVA_FRAMES * 6.2832f;
				for (int y = 0; y < LAVA_DEPTH; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const float round = (float)x / (float)width * 6.2832f;
						const float down = (float)y;
						const float bend = 1.3f * std::sin(down * 0.13f + round) + 0.8f * std::sin(down * 0.071f - round * 2.0f + turn);
						const float current = std::sin(round * 2.0f + bend) * std::sin(down * 0.24f + bend + std::sin(round + turn)) * 1.5f + 0.6f * std::sin(round * 3.0f - down * 0.17f - turn + bend) + 0.35f * std::sin(round * 7.0f + down * 0.5f + turn);
						float level = 3.3f - down * 0.028f + current * 0.62f;
						if (y < 2)
							level = 5.0f;
						else if (y < 5)
							level = std::max(level, 4.0f);
						// Between two colors, the pixels take turns
						const bool more = (level - std::floor(level) > 0.5f) && ((x + y) & 1) != 0;
						whole.setPixel(x, y, COLORS[clamp((int)std::floor(level) + (more ? 1 : 0), 0, 5)]);
					}
				}
			}

			void store(uint64 key, const Bitmap& bitmap, const Vec2i& origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			void prepareLava()
			{
				if (gLavaKeys[0] != 0 && SpriteCollection::instance().hasSprite(gLavaKeys[0]))
					return;
				Bitmap whole, column;
				for (int frame = 0; frame < LAVA_FRAMES; ++frame)
				{
					paintLava(frame, whole);
					for (int k = 0; k < LAVA_COLUMNS; ++k)
					{
						column.create(LAVA_COLUMN, LAVA_DEPTH, 0);
						for (int y = 0; y < LAVA_DEPTH; ++y)
						{
							for (int x = 0; x < LAVA_COLUMN; ++x)
								column.setPixel(x, y, whole.getPixel(k * LAVA_COLUMN + x, y));
						}
						uint64& key = gLavaKeys[frame * LAVA_COLUMNS + k];
						key = rmx::getMurmur2_64(String(0, "n3ds_machine_lava_%d_%d", frame, k));
						store(key, column, Vec2i());
					}
				}
			}

			void prepareSet(int set)
			{
				if (gKeys[set][0] != 0 && SpriteCollection::instance().hasSprite(gKeys[set][0]))
					return;
				const Art& art = ARTS[set];
				romsprites::RomSprite romSprite;
				romSprite.mLoads[0] = art.mLoads[0];
				romSprite.mLoads[1] = art.mLoads[1];
				romSprite.mPaletteLine1 = art.mPalette;
				romSprite.mParts[0].mMapping = art.mMapping;
				romSprite.mParts[0].mAttributes = art.mAttributes;
				romsprites::drawFrames(romSprite, art.mFrames, art.mCount, [&](int k, Bitmap& bitmap, const Vec2i& origin)
				{
					gKeys[set][k] = rmx::getMurmur2_64(String(0, "n3ds_machine_%d_%d", set, k));
					store(gKeys[set][k], bitmap, origin);
					if (k >= art.mWhites)
						return;
					// Hit: what's dark is white
					gWhites[set] = rmx::getMurmur2_64(String(0, "n3ds_machine_white_%d", set));
					for (int p = 0; p < bitmap.getPixelCount(); ++p)
					{
						uint32& pixel = bitmap.getData()[p];
						if ((pixel >> 24) != 0 && (pixel & 0xff) < 0x60 && ((pixel >> 8) & 0xff) < 0x60 && ((pixel >> 16) & 0xff) < 0x70)
							pixel = 0xffffffff;
					}
					store(gWhites[set] + (uint64)k, bitmap, origin);
				});
			}

			Vec2i toScreen(float x, float y)  { return Vec2i(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)(int16)emu().readMemory16(0xffffee84)); }

			void drawKey(uint64 key, float x, float y, uint16 queue, bool flip, const Color& color, float angle, const Vec2f& scale)
			{
				if (key != 0 && SpriteCollection::instance().hasSprite(key))
					RenderParts::instance().getSpriteManager().drawCustomSprite(key, toScreen(x, y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}

			void drawPart(int part, float x, float y, uint16 queue, bool flip = false, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), bool isWhite = false)
			{
				const int set = (int)gKind;
				drawKey((isWhite && part < ARTS[set].mWhites) ? (gWhites[set] + (uint64)part) : gKeys[set][part], x, y, queue, flip, color, angle, scale);
			}

			void drawOwn(Own picture, float x, float y, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), bool flip = false)
			{
				drawKey(gOwn[picture], x, y, queue, flip, color, angle, scale);
			}

			// A column of moving water, from the top down to the ground
			void drawWater(float x, float top, float bottom, float alpha, float width, uint16 queue)
			{
				const Color color(1.0f, 1.0f, 1.0f, alpha);
				const int frame = (gFight.mAge / 4) % 3;
				for (float y = bottom - 16.0f; y > top - 16.0f; y -= 32.0f)
					drawPart(WATER + frame, x, std::max(y, top + 16.0f), queue, false, color, 0.0f, Vec2f(width, 1.0f));
			}

			// Up from the floor, a different way each time
			void drawSpark(float x, float ground, float height, int turn)
			{
				for (float up = 0.0f; up < height; up += 4.0f)
				{
					drawBar(x - 1.0f, ground - up - 4.0f, 3.0f, 4.0f, (((int)up / 4) & 1) ? Color(0.6f, 0.85f, 1.0f, 0.9f) : Color(1.0f, 1.0f, 1.0f, 0.95f), QUEUE_FRONT);
					x += (getNoise(turn + (int)up, 5) - 0.5f) * 9.0f;
				}
			}

			void drawThings()
			{
				for (const Thing& thing : gThings)
				{
					const float x = thing.mPosition.x, y = thing.mPosition.y;
					switch (thing.mWhat)
					{
						case Thing::What::ROCK:
							if (thing.mWait == 0)
								drawOwn(ROCK, x, y, QUEUE_FRONT, Color::WHITE, thing.mAngle);
							break;

						case Thing::What::CHIP:
							if (gKind == Kind::FREEZER)
								drawOwn(ICICLE, x, y, QUEUE_FRONT, Color::WHITE, thing.mAngle, Vec2f(thing.mSize * 1.4f, thing.mSize));
							else
								drawOwn(ROCK, x, y, QUEUE_FRONT, Color::WHITE, thing.mAngle, Vec2f(thing.mSize, thing.mSize));
							break;

						case Thing::What::DROP:
							if (gKind == Kind::GEYSER)
								drawBar(x - 1.0f, y - 1.0f, 2.0f, 3.0f, Color(0.85f, 0.85f, 1.0f, 0.9f), QUEUE_FRONT);
							else
								drawBar(x - 1.0f, y - 1.0f, 2.0f, 2.0f, Color(0.75f, 0.62f, 0.5f), QUEUE_FRONT);
							break;

						case Thing::What::CLOUD:
							drawPart(CLOUD + std::min(thing.mAge / 5, 11), x, y, QUEUE_FRONT, false, Color(1.0f, 1.0f, 1.0f, 0.85f));
							break;

						case Thing::What::ICICLE:
						{
							const float grown = (thing.mWait > 0) ? saturate((float)(44 - thing.mWait % 44) / 24.0f) : 1.0f;
							const float wobble = (thing.mWait > 0 && thing.mWait < 22) ? ((thing.mWait & 2) ? 1.0f : -1.0f) : 0.0f;
							drawOwn(ICICLE, x + wobble, y, QUEUE_FRONT, Color::WHITE, 0.0f, Vec2f(1.0f, grown));
							break;
						}

						case Thing::What::BOMB:
							madeboss::drawProp(Prop::BOMB, x, y, QUEUE_FRONT, (thing.mAge > 50 && (thing.mAge / 4) % 2 == 0) ? Color(1.0f, 0.4f, 0.35f) : Color::WHITE, thing.mAngle, Vec2f(1.0f, 1.0f), false, 0);
							break;

						case Thing::What::FLAMES:
						{
							if (thing.mAge < 40)
							{
								const float glow = saturate((float)thing.mAge / 30.0f) * (((thing.mAge / 3) & 1) ? 1.0f : 0.7f);
								drawBar(x - 14.0f, y - 2.0f, 28.0f, 5.0f, Color(1.0f, 0.55f, 0.1f, glow), QUEUE_FRONT);
								drawBar(x - 9.0f, y - 1.0f, 18.0f, 3.0f, Color(1.0f, 1.0f, 0.6f, glow), QUEUE_FRONT);
							}
							const float size = (thing.mAge < 34) ? 0.0f : saturate((float)(thing.mAge - 34) / 8.0f) * saturate((float)(104 - thing.mAge) / 12.0f);
							if (size > 0.05f)
								madeboss::drawProp(Prop::FLAME, x, y + 3.0f, QUEUE_FRONT, Color::WHITE, 0.0f, Vec2f(1.5f, 2.2f * size), false, thing.mAge);
							break;
						}

						case Thing::What::MINE:
							drawPart(MINE, x, y, QUEUE_FRONT, false, Color::WHITE, thing.mAngle);
							break;

						case Thing::What::EMBER:
						{
							const float size = (thing.mAge < 26) ? 4.0f : 2.0f;
							drawBar(x - size * 0.5f, y - size * 0.5f, size, size, (thing.mAge < 14) ? Color(1.0f, 0.92f, 0.45f) : (thing.mAge < 30) ? Color(1.0f, 0.62f, 0.1f) : Color(0.88f, 0.3f, 0.05f), QUEUE_LAVA - 1);
							break;
						}

						case Thing::What::BURST:
							drawPart(BURST + std::min(thing.mAge / 6, 4), x, y, QUEUE_FRONT);
							break;

						case Thing::What::WAVE:
							if (gKind == Kind::THUNDER)
							{
								for (int k = -1; k <= 1; ++k)
									drawSpark(x + (float)k * 7.0f, y, (k == 0) ? 24.0f : 14.0f, thing.mAge / 2 + k * 19);
								break;
							}
							madeboss::drawProp(Prop::WAVE, x, y + 1.0f, QUEUE_FRONT, Color(1.0f, 1.0f, 1.0f, 0.9f), 0.0f, Vec2f(1.0f, 1.0f), thing.mSpeed.x < 0.0f, 0);
							break;
					}
				}
			}
		}


		const char* getName(Kind kind)
		{
			static const char* const NAMES[NUM_KINDS] = { "EGG DRILLER", "EGG FREEZER", "EGG GEYSER", "EGG THUNDER", "EGG CHAMPION", "EGG FORTRESS" };
			return NAMES[(int)kind];
		}

		const char* getGreeting(Kind kind)
		{
			static const char* const LINES[NUM_KINDS] = { "The DRILLER! Watch your feet! HOHOHO!", "Did you bring a SCARF, rodent?", "Can't JUMP this high, can you? HOHOHO!", "This floor is REALLY exciting! HOHOHO!", "In THIS corner: ME! The CHAMPION!", "HOP ON something! The floor is LAVA!" };
			return LINES[(int)kind];
		}

		const char* getAngryLine(Kind kind)
		{
			static const char* const LINES[NUM_KINDS] = { "I'll drill a hole right through YOU!", "ABSOLUTE ZERO! That's your SCORE!", "Turn up the PRESSURE!", "HIGH VOLTAGE! No more mister nice egg!", "ROUND TWO! No more RULES!", "Turn up the HEAT!" };
			return LINES[(int)kind];
		}

		void prepare(Kind kind)
		{
			gKind = kind;
			prepareSet((int)kind);
			prepareSet(PILOT);
			if (kind == Kind::FORTRESS)
			{
				prepareSet(RAFT);
				prepareLava();
			}
			if (gOwn[0] != 0 && SpriteCollection::instance().hasSprite(gOwn[0]))
				return;
			for (int k = 0; k < NUM_OWN; ++k)
			{
				gOwn[k] = rmx::getMurmur2_64(String(0, "n3ds_machine_own_%d", k));
				Bitmap bitmap;
				Vec2i origin;
				paintOwn(k, bitmap, origin);
				store(gOwn[k], bitmap, origin);
			}
		}

		void begin(Kind kind, float left, float right)
		{
			clear();
			gKind = kind;
			gLeft = left;
			gRight = right;
			for (int k = 0; k < 3; ++k)
				gFight.mJets[k].mX = left + (right - left) * (0.2f + 0.3f * (float)k);
			gFight.mSide = (roll() < 0.5f) ? 1.0f : -1.0f;
		}

		void clear()
		{
			if (gFrozen > 0)
			{
				gFrozen = 0;
				emu().writeMemory8(0xffffb02e, 0);
			}
			updateSlipping(false);
			gThings.clear();
			removeRafts();
			gFight = Fight();
		}

		void updateEntrance(Body& body)
		{
			++gFight.mAge;
			gFight.mArena = saturate((float)(gFight.mAge - 40) / 80.0f);
			if (gFight.mAge == 42)
				playSound((gKind == Kind::FREEZER) ? 0x7f : 0x52);
			if (gKind == Kind::FREEZER)
				updateSlipping(gFight.mArena >= 1.0f && isOnGround());
			setArms(body);
			if (gKind == Kind::FORTRESS)
			{
				gFight.mArena = saturate((float)(gFight.mAge - 30) / 110.0f);		// Slowly, there has to be time to get up on something
				updateLava(nullptr);
			}
			gFight.mBell = std::max(gFight.mBell - 1, 0);
			if (gKind == Kind::ARMS && gFight.mAge == 100)
				ringBell();
			updateThings();
		}

		void update(Body& body)
		{
			++gFight.mAge;
			++gFight.mTicks;
			gFight.mArena = 1.0f;
			gFight.mBell = std::max(gFight.mBell - 1, 0);
			updateFrozen();
			if (gKind == Kind::FREEZER)
				updateSlipping(isOnGround());
			switch (gKind)
			{
				case Kind::DRILLER:		updateDriller(body);	break;
				case Kind::FREEZER:		updateFreezer(body);	break;
				case Kind::GEYSER:		updateGeyser(body);		break;
				case Kind::THUNDER:		updateThunder(body);	break;
				case Kind::ARMS:		updateArms(body);		break;
				default:
					updateLava(&body);
					updateFortress(body);
					break;
			}
			updateThings();
		}

		void updateRest()
		{
			++gFight.mAge;
			gFight.mArena = std::max(gFight.mArena - 0.012f, 0.0f);
			if (gKind == Kind::FORTRESS)
			{
				gFight.mFlow = 0.0f;
				gFight.mTilt *= 0.95f;
				updateLava(nullptr);
			}
			gFight.mBell = std::max(gFight.mBell - 1, 0);
			updateThings();
		}

		Touch getTouch(const Body& body)
		{
			const Vec2f character = getCharacter();
			const Vec2f way = character - body.mPosition;
			const Move move = gFight.mMove;
			const auto isIn = [&way](float x, float y, float width, float height)  { return std::fabs(way.x - x) < width + 8.0f && std::fabs(way.y - y) < height + 13.0f; };
			const float front = body.mFacingRight ? 1.0f : -1.0f;
			switch (gKind)
			{
				case Kind::DRILLER:
					if (move == Move::UNDERGROUND)
						return Touch::NONE;
					if (move == Move::CHARGE && isIn(front * 60.0f, 16.0f, 18.0f, 8.0f))
						return Touch::DANGER;
					if ((move == Move::DIVE || (move == Move::BURST && body.mSpeed.y > 0.0f)) && isIn(0.0f, 64.0f, 8.0f, 14.0f))
						return Touch::DANGER;
					if (move == Move::BURST && body.mSpeed.y <= 0.0f && way.y < 0.0f && isIn(0.0f, -56.0f, 16.0f, 30.0f))
						return Touch::DANGER;
					break;

				case Kind::FREEZER:
					if (move == Move::SLAM && body.mSpeed.y > 2.0f && isIn(0.0f, 62.0f, 22.0f, 14.0f))
						return Touch::DANGER;
					break;

				case Kind::GEYSER:
					if (move == Move::TWISTER && isIn(0.0f, 40.0f, 24.0f, 4.0f) && way.y > 24.0f)
						return Touch::DANGER;			// The propeller, at full speed
					break;

				case Kind::THUNDER:
					if (move == Move::BALL && isIn(0.0f, 0.0f, 26.0f, 24.0f))
						return Touch::DANGER;			// Under power
					break;

				case Kind::ARMS:
					if (way.y < -48.0f && isIn(front * -10.0f, -62.0f, 26.0f, 8.0f))
						return Touch::DANGER;			// The spikes on the helmet
					if (move == Move::LEAP && body.mSpeed.y > 0.0f && way.y > 20.0f && isIn(0.0f, 24.0f, 28.0f, 12.0f))
						return Touch::DANGER;
					return isIn(front * -10.0f, -10.0f, 34.0f, 30.0f) ? Touch::WEAK : Touch::NONE;

				default:
					// All iron and spikes: only his own mines can hurt it
					return (move != Move::SUNK && isIn(0.0f, -4.0f, 32.0f, 30.0f)) ? Touch::DANGER : Touch::NONE;
			}
			return isIn(0.0f, 0.0f, 27.0f, 22.0f) ? Touch::WEAK : Touch::NONE;
		}

		void onHit(Body& body)
		{
			// There's time for one more, if somebody is quick
			switch (gFight.mMove)
			{
				case Move::STUCK: case Move::WALL: case Move::STANDS: case Move::TIRED: case Move::REST:
					gFight.mRest = std::min(gFight.mRest, gFight.mTicks + 52);
					break;
				default:
					break;
			}
		}

		void onAngry()
		{
			if (gKind == Kind::ARMS)
				ringBell();
		}

		void onBeaten()
		{
			gFight.mIsOver = true;
			thaw();
			updateSlipping(false);
			gThings.clear();
			for (Jet& jet : gFight.mJets)
				jet.mHeight = 0.0f;
			gFight.mOrbState = 0;
			gFight.mFists[0].mFlies = gFight.mFists[1].mFlies = false;
			gFight.mMove = Move::REST;
		}

		void draw(const Body& body, int face, bool isWhite, float alpha)
		{
			const Fight& fight = gFight;
			const Move move = fight.mMove;
			const float x = body.mPosition.x, y = body.mPosition.y;
			const bool flip = body.mFacingRight;
			const float side = flip ? -1.0f : 1.0f;				// The parts are made for facing to the left
			const Color color(1.0f, 1.0f, 1.0f, alpha);
			const auto drawPilot = [&](float dx, float dy)
			{
				const Vec2i place = toScreen(x + dx * side, y + dy);
				robotnikraid::drawRobotnik(face, place.x, place.y, flip, alpha, Vec2f(1.0f, 1.0f), Color::WHITE);
			};
			const auto drawHead = [&](float dx, float dy)  { drawKey(gKeys[PILOT][1 + face], x + dx * side, y + dy, QUEUE_HEAD - 1, flip, color, 0.0f, Vec2f(1.0f, 1.0f)); };
			switch (gKind)
			{
				case Kind::DRILLER:
				{
					if (move == Move::UNDERGROUND)
						break;
					const int turn = (fight.mAge / 3) % 3;
					const float ground = getGround(x);
					const bool isBuried = (y + 26.0f > ground);
					const auto layer = [&](float bottom, uint16 queue)  { return (isBuried || y + bottom > ground + 4.0f) ? (uint16)(QUEUE_BURIED + (queue - QUEUE_FLOOR)) : queue; };
					if (move == Move::CHARGE || move == Move::WALL)
					{
						drawPart(SHAFT_SIDE, x - 40.0f * side, y + 16.0f, QUEUE_BACK, flip, color);
						if (move == Move::CHARGE)
							drawPart(DRILL_SIDE + turn, x - 62.0f * side, y + 16.0f, QUEUE_BACK, flip, color);
					}
					else if (move == Move::BURST && body.mSpeed.y <= 0.0f)
					{
						drawPart(SHAFT_UP, x, y - 44.0f, layer(-24.0f, QUEUE_BACK), flip, color);
						drawPart(DRILL_UP + turn, x, y - 72.0f, layer(-60.0f, QUEUE_BACK), flip, color);
					}
					else
					{
						drawPart(SHAFT_DOWN, x, y + 40.0f, layer(62.0f, QUEUE_BACK), flip, color);
						if (move != Move::STUCK)
							drawPart(DRILL_DOWN + turn, x, y + 68.0f, layer(84.0f, QUEUE_BACK), flip, color);
					}
					if (!isBuried)
						drawPilot(-6.0f, 4.0f);
					drawPart(DRILLER_BODY, x, y, layer(26.0f, QUEUE_BODY), flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::FREEZER:
					if (move == Move::SLAM || move == Move::STANDS)
						drawPart(PLATFORM, x, y + 45.0f, QUEUE_BACK, flip, color);
					else
						drawPart(NOZZLE, x, y + 28.0f, QUEUE_BACK, flip, color);
					drawPilot(0.0f, 0.0f);
					drawPart(FREEZER_BODY, x, y, QUEUE_BODY, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					drawPart(TANK, x + 24.0f * side, y + 7.0f, QUEUE_FRONT, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;

				case Kind::GEYSER:
				{
					static const int TURNS[4] = { 0, 1, 2, 1 };
					const bool turns = (move != Move::TIRED || (fight.mTicks % 40) < 6);
					drawPart(PROPELLER + (turns ? TURNS[(fight.mAge / 2) % 4] : 2), x, y + 38.0f, QUEUE_BACK, flip, color);
					if (move == Move::TWISTER && fight.mTicks > 50 && !fight.mIsOver)
					{
						const float ground = getGround(x);
						drawWater(x + std::sin((float)fight.mAge * 0.3f) * 3.0f, y + 50.0f, ground, 0.85f * saturate((float)(fight.mTicks - 50) / 14.0f), 1.0f, QUEUE_FRONT);
						drawPart(FOAM + (fight.mAge / 4) % 3, x, ground - 8.0f, QUEUE_FRONT, false, Color(1.0f, 1.0f, 1.0f, 0.9f));
					}
					drawPilot(0.0f, 12.0f);
					drawPart(GUN, x, y, QUEUE_FRONT, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::THUNDER:
				{
					const bool isCharged = (move == Move::BALL || move == Move::BOLTS || move == Move::FLOOR);
					if (!(move == Move::BALL && fight.mTicks >= 60))
						drawPart((isCharged && (fight.mAge & 4)) ? ORB_WHITE : ORB, x, y + 20.0f, QUEUE_HEAD - 1, flip, color);
					drawPilot(0.0f, -8.0f);
					drawPart(THUNDER_BODY, x, y, QUEUE_BODY, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					if (move == Move::BALL && !fight.mIsOver)
					{
						// Nobody touches it now
						for (int k = 0; k < 4; ++k)
						{
							const float angle = (float)fight.mAge * 0.14f + (float)k * 1.5708f;
							drawPart(BULB + (fight.mAge / 3) % 3, x + std::cos(angle) * 48.0f, y + std::sin(angle) * 20.0f, (std::sin(angle) > 0.0f) ? QUEUE_FRONT : QUEUE_BACK, false, color);
						}
					}
					if (move == Move::BOLTS && !fight.mIsOver)
					{
						const int part = fight.mTicks % (body.mIsAngry ? 88 : 104);
						const float ground = getGround(x);
						if (part >= 58 && part < 82)
							drawPart(LIGHTNING + ((fight.mAge / 2) & 1), x, ground - 60.0f, QUEUE_FRONT);
						else if (part >= 40 && part < 58 && (part & 2))
							drawBar(x - 1.0f, y + 34.0f, 2.0f, ground - y - 34.0f, Color(0.7f, 0.9f, 1.0f, 0.5f), QUEUE_FRONT);
					}
					break;
				}

				case Kind::ARMS:
				{
					for (int k = 1; k >= 0; --k)
					{
						const Fist& fist = fight.mFists[k];
						const uint16 queue = (k == 0) ? (QUEUE_FRONT + 1) : (QUEUE_BACK - 4);
						const float back = fist.mFacingRight ? -1.0f : 1.0f;
						const Vec2f shoulder(x + ((k == 0) ? 24.0f : 14.0f) * side, y - ((k == 0) ? 6.0f : 14.0f));
						const Vec2f elbow = fist.mArm + Vec2f(14.0f * back, -2.0f);
						const Vec2f joint = shoulder + (elbow - shoulder) * 0.5f;
						drawPart(JOINT, joint.x, joint.y, queue, fist.mFacingRight, color);
						drawPart(FOREARM, fist.mArm.x, fist.mArm.y, queue + 1, fist.mFacingRight, (k == 0) ? color : Color(0.62f, 0.62f, 0.72f, alpha));
						if (fist.mFlies && std::fabs(fist.mSpeed.x) > 3.0f)
							madeboss::drawProp(Prop::FLAME, fist.mPosition.x + 34.0f * back, fist.mPosition.y, queue + 2, color, (fist.mSpeed.x < 0.0f) ? 1.5708f : -1.5708f, Vec2f(1.0f, 1.1f), false, fight.mAge);
						drawPart((k == 0) ? FIST : FIST_BACK, fist.mPosition.x, fist.mPosition.y, queue + 2, fist.mFacingRight, color);
					}
					// As in Launch Base: he sits in the Egg Mobile, and the armor goes around it
					if ((fight.mAge & 1) != 0 && !fight.mIsOver)
						drawPart(EXHAUST, x + 56.0f * side, y - 20.0f, QUEUE_BACK, flip, color);
					drawPart(ARMS_INSIDE, x, y - 24.0f, QUEUE_BACK, flip, color);
					drawHead(0.0f, -28.0f);
					drawKey(isWhite ? gWhites[PILOT] : gKeys[PILOT][0], x, y, QUEUE_HEAD, flip, color, 0.0f, Vec2f(1.0f, 1.0f));
					drawPart(ARMS_BODY, x + 12.0f * side, y - 20.0f, QUEUE_BODY, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				default:
					if (move == Move::SUNK)
						break;
					drawPart(ROTOR + (fight.mAge / 2) % 3, x, y - 18.0f, QUEUE_BODY, flip, color);
					drawPart(FORTRESS_BODY, x, y, QUEUE_BACK, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					drawHead(-21.0f, 1.0f);
					break;
			}

			if (gKind == Kind::THUNDER && move == Move::BALL && fight.mOrbState != 0)
				drawPart((fight.mAge & 4) ? ORB : ORB_WHITE, fight.mOrb.x, fight.mOrb.y, QUEUE_FRONT + 1);
		}

		void drawArena()
		{
			const Fight& fight = gFight;
			const float there = fight.mArena;
			drawThings();
			if (gFrozen > 0)
			{
				const Vec2f character = getCharacter();
				const float wobble = (gFrozen < 40 && (gFrozen & 2)) ? 1.0f : 0.0f;
				drawOwn(ICE_BLOCK, character.x + wobble, character.y - 1.0f, QUEUE_OVER);
			}
			if (there <= 0.0f)
				return;
			const float width = gRight - gLeft + 16.0f;
			const float left = gLeft - 8.0f;
			switch (gKind)
			{
				case Kind::DRILLER:
					if (fight.mMove == Move::UNDERGROUND)
						drawOwn(CRACK, fight.mAim.x + ((fight.mAge & 2) ? 1.0f : -1.0f), getGround(fight.mAim.x) + 1.0f, QUEUE_FRONT, Color::WHITE, 0.0f, Vec2f(1.0f, 0.8f + 0.25f * std::sin((float)fight.mAge * 0.5f)));
					else if (fight.mMove == Move::STUCK)
						drawOwn(CRACK, fight.mAim.x, getGround(fight.mAim.x) + 1.0f, QUEUE_FRONT);
					break;

				case Kind::FREEZER:
				{
					// From the middle to both sides
					const int count = (int)std::ceil(width / 50.0f);
					for (int k = 0; k < count; ++k)
					{
						const float x = left + (float)k * 50.0f;
						if (std::fabs(x + 25.0f - getMiddle()) <= width * 0.5f * there + 5.0f)
							drawOwn(ICE_FLOOR, x, getGround(x + 25.0f), QUEUE_FLOOR);
					}
					const float top = getTop();
					for (int k = 0; k < 26; ++k)
					{
						// Snow
						const float speed = 0.5f + getNoise(k, 1) * 0.7f;
						const float x = left + std::fmod(getNoise(k, 2) * width + std::sin((float)fight.mAge * 0.02f + (float)k) * 14.0f + width, width);
						const float y = top + std::fmod(getNoise(k, 3) * 220.0f + (float)fight.mAge * speed, 220.0f);
						if (y < getGround(x))
							drawBar(x, y, (k % 3 == 0) ? 2.0f : 1.0f, (k % 3 == 0) ? 2.0f : 1.0f, Color(1.0f, 1.0f, 1.0f, 0.85f * there), (k & 1) ? QUEUE_FLOOR : QUEUE_FRONT);
					}
					break;
				}

				case Kind::GEYSER:
					for (const Jet& jet : fight.mJets)
					{
						const float ground = getGround(jet.mX);
						drawOwn(VENT, jet.mX, ground + (1.0f - there) * 10.0f, QUEUE_FLOOR + 1, Color(1.0f, 1.0f, 1.0f, there));
						if (jet.mHeight > 10.0f)
						{
							drawWater(jet.mX, ground - jet.mHeight, ground, 0.8f, 1.1f, QUEUE_FLOOR + 2);
							drawPart(FOAM + (fight.mAge / 4) % 3, jet.mX, ground - jet.mHeight - 2.0f, QUEUE_FRONT, false, Color(1.0f, 1.0f, 1.0f, 0.9f));
						}
					}
					break;

				case Kind::THUNDER:
				{
					const float plate = getPlateWidth();
					const int part = fight.mTicks % (PLATE_WARNS + PLATE_LASTS + 16);
					for (int k = 0; k < PLATES; ++k)
					{
						const float x = gLeft + ((float)k + 0.5f) * plate;
						const float ground = getGround(x);
						const bool isHot = (fight.mMove == Move::FLOOR && fight.mHot[k] && fight.mTicks > 0);
						const bool live = isHot && part >= PLATE_WARNS && part < PLATE_WARNS + PLATE_LASTS;
						const bool warns = isHot && part < PLATE_WARNS && ((part / ((part > 40) ? 4 : 8)) & 1) == 0;
						drawOwn((live || warns) ? PLATE_LIT : PLATE, x, ground + (1.0f - there) * 14.0f, QUEUE_FLOOR + 1, Color(1.0f, 1.0f, 1.0f, there));
						if (!live)
							continue;
						// Sparks jump from one place to another
						for (int s = 0; s < 6; ++s)
						{
							const int turn = fight.mAge / 3 + s * 17 + k * 31;
							drawSpark(x - plate * 0.5f + 6.0f + getNoise(turn, s) * (plate - 12.0f), ground, 26.0f, turn + s);
						}
					}
					break;
				}

				case Kind::ARMS:
				{
					// The ring: two posts and three ropes behind everybody
					const float ground = getGround(getMiddle());
					const float down = (1.0f - there) * 70.0f;
					static const float HEIGHTS[3] = { 18.0f, 36.0f, 54.0f };
					for (int rope = 0; rope < 3; ++rope)
					{
						const float y = ground - HEIGHTS[rope] + down;
						if (y > ground - 4.0f)
							continue;
						const Color color = (rope == 0) ? Color(0.3f, 0.45f, 1.0f) : (rope == 1) ? Color(1.0f, 1.0f, 1.0f) : Color(1.0f, 0.25f, 0.25f);
						drawBar(gLeft + 8.0f, y, gRight - gLeft - 16.0f, 2.0f, color, QUEUE_FLOOR);
						drawBar(gLeft + 8.0f, y + 2.0f, gRight - gLeft - 16.0f, 1.0f, Color(color.r * 0.5f, color.g * 0.5f, color.b * 0.5f), QUEUE_FLOOR);
					}
					if (down < 40.0f)
					{
						drawOwn(POST, gLeft + 8.0f, ground + 1.0f, QUEUE_FLOOR + 1, Color(1.0f, 1.0f, 1.0f, there), 0.0f, Vec2f(1.0f, there));
						drawOwn(POST, gRight - 8.0f, ground + 1.0f, QUEUE_FLOOR + 1, Color(1.0f, 1.0f, 1.0f, there), 0.0f, Vec2f(1.0f, there));
					}
					break;
				}

				default:
				{
					for (const Raft& raft : gRafts)
					{
						const Vec2i place = toScreen(raft.mX, raft.mY);
						RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[RAFT][0], place, 0, 0, QUEUE_BACK - 1, Color::WHITE);
					}
					const int frame = (fight.mAge / 9) % LAVA_FRAMES;
					const float bottom = getTop() + 240.0f;
					const int first = (int)std::floor(left / (float)LAVA_COLUMN);
					const int last = (int)std::floor((left + width) / (float)LAVA_COLUMN);
					for (int k = first; k <= last; ++k)
					{
						const float x = (float)(k * LAVA_COLUMN);
						const float y = std::round(getLava(x + (float)LAVA_COLUMN * 0.5f));
						if (y < bottom)
							RenderParts::instance().getSpriteManager().drawCustomSprite(gLavaKeys[frame * LAVA_COLUMNS + (k & (LAVA_COLUMNS - 1))], toScreen(x, y), 0, 0x40, QUEUE_LAVA, Color::WHITE);
					}
					break;
				}
			}
		}

		void render(Drawer& drawer, int width, int height)
		{
			if (gFrozen > 0 && (gFrozen / 6) % 2 == 0)
				drawer.printText(global::mSonicFontC, Recti(0, height / 2 - 40, width, 18), "MASH THE BUTTONS", 5, Color(0.75f, 0.95f, 1.0f));
			if (gKind == Kind::ARMS && gFight.mBell > 0)
			{
				const float alpha = saturate((float)gFight.mBell / 14.0f);
				const bool fights = (gFight.mBell < 46);
				const int shake = (gFight.mBell > 100) ? ((gFight.mBell & 1) ? 3 : -3) : 0;
				drawer.printText(global::mSonicFontC, Recti(shake, height / 2 - 34, width, 18), fights ? String("FIGHT") : String(0, "ROUND %d", gFight.mRoundNumber), 5, fights ? Color(1.0f, 0.35f, 0.25f, alpha) : Color(1.0f, 0.9f, 0.3f, alpha));
			}
		}
	}
}

#endif
