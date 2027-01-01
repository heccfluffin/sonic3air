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
#include "sonic3air/data/N3DSBossCrew.h"
#include "sonic3air/data/N3DSCircusBoss.h"
#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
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

			const int NUM_KINDS = (int)Kind::CIRCUS;		// Those whose pictures come from the game; the last one has a file of its own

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

			const uint8 DRILLER_FRAMES[] = { 0, 30, 3, 4, 32, 33, 34, 12, 13, 14, 15, 16, 17, 38, 39, 40, 22 };
			enum DrillerPart { DRILLER_BODY = 0, SHAFT_DOWN, SHAFT_DIAGONAL, SHAFT_UP, DRILL_DOWN, DRILL_DOWN_LEFT = 7, DRILL_UP = 10, DRILL_UP_RIGHT = 13, DRILL_LINK = 16 };
			const uint8 FREEZER_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 24 };
			enum FreezerPart { FREEZER_BODY = 0, POLE, PLATFORM, TANK, TANK_BROKEN, CLOUD, NOZZLE = 22 };
			const uint8 GEYSER_FRAMES[] = { 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 27, 28, 29, 30, 31, 13, 15, 17, 32, 33, 34, 36, 37, 38 };
			enum GeyserPart { GUN = 0, PROPELLER, CHARGE = 5, SPLASH = 7, SPLASH_THIN = 12, SURFACE = 17, FOAM = 20, WATER = 23 };
			const uint8 THUNDER_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
			enum ThunderPart { THUNDER_BODY = 0, BULB, ORB = 4, ORB_WHITE, LIGHTNING };
			const uint8 ARMS_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
			enum ArmsPart { ARMS_BODY = 0, ARMS_INSIDE, FOREARM, JOINT, FIST, FIST_HOLDS = 7, FIST_BACK, FIST_BACK_HOLDS = 11, EXHAUST };
			const uint8 FORTRESS_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
			enum FortressPart { FORTRESS_BODY = 0, ROTOR, MINE = 4, BURST };
			const uint8 LUMBERJACK_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28 };
			enum LumberjackPart { JET = 22, JET_SLANTED, LONELY_HEAD };
			const uint8 BALLS_FRAMES[] = { 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14 };
			enum BallsPart { BALLS_BODY = 0, SCREW, IRON_BALL = 4, SPARK = 6, SHARD = 9, SHARD_SMALL, FLAP };
			const uint8 HEAT_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7, 11, 8, 9 };
			enum HeatPart { HAND = 0, HEAT_HEAD = 6, HEAT_JOINT = 9, HEAT_BULLET };
			const uint8 RAFT_FRAMES[] = { 1 };
			const uint8 LOG_FRAMES[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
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
			const Art ARTS[NUM_KINDS + 3] =
			{
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x36b340, 0x67e0 } }, 0x06d97c, 0x362608, 0x233f, DRILLER_FRAMES, 17, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x70, 0 } }, 0x0723b0, 0x362cb4, 0xa2a6, FREEZER_FRAMES, 23, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6c, 0 } }, 0x06bf0a, 0x3634d4, 0xa320, GEYSER_FRAMES, 26, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6e, 0 } }, 0x06ee48, 0x3609aa, 0x2430, THUNDER_FRAMES, 8, 1 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x71, 0 }, { ArtLoad::Type::KOSINSKI_MODULED, 0x376874, 0x7b20 } }, 0x0751aa, 0x364a96, 0x23d9, ARMS_FRAMES, 13, 1 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x1715f2, 0x7980 } }, 0x07a1ee, 0x187382, 0x23cc, FORTRESS_FRAMES, 10, 1 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x1680ca, 0x75a0 } }, 0x075f28, 0x186168, 0xa3ad, LUMBERJACK_FRAMES, 29, 22 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x376542, 0x84a0 } }, 0x0741fe, 0x360896, 0xa425, BALLS_FRAMES, 12, 1 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x16fcda, 0x7f60 } }, 0x078e0a, 0x186ec8, 0xa3fb, HEAT_FRAMES, 11, 9 },
				{ { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6b, 0 } }, 0x069e80, 0x06820c, 0x052e, PILOT_FRAMES, 4, 1 },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x1bee58, 0 } }, 0x0a9d1c, 0x1874b4, 0x2001, RAFT_FRAMES, 1, 0 },		// The rocks in Lava Reef's lava
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x16908c, 0x93e0 } }, 0x0a947c, 0x186b18, 0x449f, LOG_FRAMES, 8, 0 }
			};
			const int PILOT = NUM_KINDS;
			const int RAFT = NUM_KINDS + 1;
			const int LOG = NUM_KINDS + 2;
			const int MOST_FRAMES = 30;

			// And some more that no zone has
			enum Own { ROCK = 0, CRACK, ICE_FLOOR, ICICLE, ICE_BLOCK, TOWER, NUM_OWN };

			uint64 gKeys[NUM_KINDS + 3][MOST_FRAMES] = {};
			uint64 gWhites[NUM_KINDS + 3] = {};				// Of the first frame, plus one for each of the next
			uint64 gOwn[NUM_OWN] = {};

			// The lava: a picture that repeats, cut into columns, so that its surface can go up and down
			const int LAVA_COLUMN = 16, LAVA_COLUMNS = 8, LAVA_FRAMES = 4, LAVA_DEPTH = 112;
			uint64 gLavaKeys[LAVA_COLUMNS * LAVA_FRAMES] = {};

			// ----- The fight -----

			enum class Move : uint8
			{
				START, REST,
				HIDES,
				SCOUTS, FOLLOWS,									// Driller
				FOG, SINKS,											// Freezer
				DIPS, LIFTS, TWISTER, PATROL,						// Geyser
				DROPS, OVER, CHARGES, BOLTS, COOLS, FETCHES,		// Thunder
				SWOOPS, ABOVE, FALLS, CRAWLS, LEAVES, HOLDS, SLAMS, LETS_GO,		// Arms
				PLUNGE, SUNK, RISES, SHOOTS, DRAINS, LEAPS,			// Fortress
				CUTS, LOWERS, WINDS, DIVES, BOUNCES, GOES_BACK, LOSES_HEAD, WAITS_FOR_HEAD, CLIMBS, SWEEPS,		// Hey Ho
				POURS,												// The iron balls
				ARMS_SHOOT, ARMS_SINK, HAND_RISES, HAND_FOLLOWS, HAND_STOPS, HAND_CLOSES, HAND_IS_SHUT, HAND_LEAVES		// The Heat Arms
			};

			struct Thing
			{
				enum class What : uint8 { CHIP, DRILL, LINK, CLOUD, PLATFORM, BOMB, SPLASH, FLAMES, MINE, BURST, DROP, EMBER, LOG, HEAD, IRON_BALL, SHARD, BULLET };
				What mWhat = What::CHIP;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mAngle = 0.0f;
				float mSize = 1.0f;
				int mAge = 0;
				int mWait = 0;			// Before it does anything
				int mState = 0;
				bool mGone = false;
			};

			struct Fist
			{
				Vec2f mPosition;
				Vec2f mArm;				// Where it belongs
				bool mFacingRight = false;
			};

			struct HeatArm
			{
				float mRise = 0.0f;
				int mHits = 4;
				int mFlash = 0;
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
				Vec2f mLineStart[2];	// Where the drills go, see DRILL_LINES
				int mLineType[2] = {};
				float mReach = 0.0f;	// How far the platform is out, or how high the arms are
				float mHeight = 0.0f;
				bool mIsBroken = false;
				uint32 mPlatform = 0;
				uint16 mPlatformX = 0;
				bool mIsCaught = false;	// In the whirlpool
				float mTurn = 0.0f;		// The bulbs, 256 is once around
				float mPull = 0.0f;
				Fist mFists[2];
				float mSlows = 0.0f;
				bool mIsHolding = false;
				int mOpens = 0;
				Vec2f mOrb;
				Vec2f mOrbSpeed;
				int mOrbState = 0;		// 1: he has dropped it
				float mFlow = 0.0f;		// Where the lava flows, and how fast
				float mTilt = 0.0f;		// It's lower on his side
				uint32 mLavaObject = 0;
				uint16 mLavaX = 0;
				bool mHitHimself = false;
				float mTree = 0.0f;		// So many pieces of it are there
				float mTower = 0.0f;	// How high it is
				uint32 mLinks[4] = {};
				uint16 mLinksX[4] = {};
				HeatArm mArms[2];
			};

			Kind gKind = Kind::DRILLER;
			Fight gFight;
			std::vector<Thing> gThings;
			std::vector<Raft> gRafts;
			float gLeft = 0.0f, gRight = 0.0f;
			int gFrozen = 0;
			float gFrozenFalls = 0.0f;
			uint16 gButtons = 0;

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
				gFrozenFalls = 0.0f;
				emu().writeMemory8(0xffffb02e, 0x81);
				emu().writeMemory8(0xffffb02a, (emu().readMemory8(0xffffb02a) | 0x02) & ~0x08);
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
				gFrozenFalls = std::min(gFrozenFalls + 0.22f, 9.0f);
				position.y = std::min(position.y + gFrozenFalls, ground);
				memory.writeMemory16(0xffffb014, (uint16)roundToInt(position.y));
				for (uint32 address = 0xffffb018; address <= 0xffffb01c; address += 2)
					memory.writeMemory16(address, 0);
				if (--gFrozen <= 0)
				{
					// Whoever doesn't get out in time is hurt, as in Ice Cap
					gFrozen = 1;
					thaw();
					memory.writeMemory8(0xffffb034, 0);
					madeboss::hurtBy(position.x + (((memory.readMemory8(0xffffb02a) & 0x01) != 0) ? -8.0f : 8.0f));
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
				removeObject(gFight.mPlatform);
				for (Raft& raft : gRafts)
					removeObject(raft.mObject);
				gRafts.clear();
				removeObject(gFight.mLavaObject);
			}

			void removeLinks()
			{
				for (uint32& link : gFight.mLinks)
					removeObject(link);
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

			const float PLATFORM_AT = 66.0f;		// The Freezer's, below him
			const int SPLASH_LASTS = 50;
			void spin(float x, float upSpeed);

			// Three kinds of clouds, each with its own pictures and times; -1 when it's gone
			int getCloudPicture(int kind, int age)
			{
				static const uint8 PICTURES[3][7] = { { 0, 0, 1, 2, 3, 4, 5 }, { 6, 6, 7, 8, 9, 10, 10 }, { 11, 11, 12, 13, 14, 15, 16 } };
				static const uint8 TIMES[3][7] = { { 2, 2, 2, 3, 4, 5, 6 }, { 3, 3, 4, 5, 6, 5, 2 }, { 2, 2, 2, 3, 3, 3, 3 } };
				for (int k = 0; k < 7; ++k)
				{
					if (age < (int)TIMES[kind][k] + 1)
						return PICTURES[kind][k];
					age -= TIMES[kind][k];
				}
				return -1;
			}

			void updateThings()
			{
				for (size_t index = 0; index < gThings.size(); ++index)
				{
					Thing thing = gThings[index];			// New ones can be added meanwhile
					if (thing.mWait > 0)
					{
						--thing.mWait;
						gThings[index].mWait = thing.mWait;
						continue;
					}
					++thing.mAge;
					const float ground = getGround(thing.mPosition.x);
					switch (thing.mWhat)
					{
						case Thing::What::CHIP:
						case Thing::What::DROP:
							thing.mSpeed.y += 0.2f;
							thing.mPosition += thing.mSpeed;
							thing.mAngle += thing.mSpeed.x * 0.1f;
							thing.mGone = (thing.mPosition.y > ground + 6.0f || thing.mAge > 90);
							break;

						case Thing::What::DRILL:
							thing.mPosition += thing.mSpeed;
							if (thing.mAge % 5 == 0)
							{
								if (Thing* link = add(Thing::What::LINK, thing.mPosition, Vec2f()))
									link->mState = thing.mState / 4;
							}
							if (isNear(thing.mPosition, 16.0f, 22.0f) && thing.mPosition.y < ground)
								madeboss::hurtBy(thing.mPosition.x);
							if (thing.mSpeed.y > 0.0f && thing.mPosition.y >= ground)
							{
								thing.mGone = true;
								playSound(0x59);
								addChips(Vec2f(thing.mPosition.x, ground), 6, 4.0f);
							}
							thing.mGone |= (thing.mSpeed.y < 0.0f && thing.mPosition.y < getTop() - 24.0f);
							break;

						case Thing::What::LINK:
							thing.mGone |= (thing.mAge > 900);
							break;

						case Thing::What::CLOUD:
						{
							// He takes them along; they're cold as soon as they're big
							thing.mPosition = gFight.mFrom + thing.mSpeed + Vec2f(0.0f, ((thing.mState & 4) != 0) ? (PLATFORM_AT + gFight.mReach) : 0.0f);
							if ((thing.mState & 8) != 0)
								thing.mPosition.x = gFight.mFrom.x + (24.0f + thing.mSpeed.x) * -gFight.mSide;
							const int from = ((thing.mState & 3) == 1) ? 15 : 9;
							if (thing.mAge >= from && thing.mAge < from + 11 && isNear(thing.mPosition, ((thing.mState & 3) == 2) ? 13.0f : 18.0f, 24.0f))
								freeze();
							thing.mGone = (getCloudPicture(thing.mState & 3, thing.mAge) < 0);
							break;
						}

						case Thing::What::PLATFORM:
							thing.mSpeed.y += 0.21875f;
							thing.mPosition += thing.mSpeed;
							if (thing.mPosition.y > ground - 8.0f)
							{
								thing.mGone = true;
								playSound(0x5f);
								shake();
								for (int k = -1; k <= 1; ++k)
									robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x) + k * 18, roundToInt(ground) - 8);
							}
							break;

						case Thing::What::BOMB:
							// It sinks to the ground, blinks faster and faster, and then there's a fountain
							thing.mSpeed.y = std::min(thing.mSpeed.y + 0.18f, 6.0f);
							thing.mPosition += thing.mSpeed;
							if (thing.mPosition.y > ground - 7.0f)
							{
								thing.mPosition.y = ground - 7.0f;
								if (thing.mSpeed.x != 0.0f)
								{
									thing.mSpeed.x = 0.0f;
									thing.mAge = 100;
									playSound(0x7b);
								}
								thing.mSpeed.y = 0.0f;
							}
							if (thing.mAge == 160)
							{
								thing.mGone = true;
								playSound(0x4e);
								robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x), roundToInt(thing.mPosition.y));
								if (isNear(thing.mPosition, 18.0f, 24.0f))
									madeboss::hurtBy(thing.mPosition.x);
								add(Thing::What::SPLASH, Vec2f(thing.mPosition.x, ground), Vec2f(), 6);
							}
							break;

						case Thing::What::SPLASH:
							// Up they go
							if (thing.mAge < SPLASH_LASTS && isFree() && isAlive() && std::fabs(getCharacter().x - thing.mPosition.x) < 15.0f && getCharacter().y > ground - 64.0f)
							{
								spin(getCharacter().x, 8.0f);
								playSound(0x39);
							}
							thing.mGone = (thing.mAge > SPLASH_LASTS + 14);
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

						case Thing::What::LOG:
							thing.mPosition += thing.mSpeed;
							if (thing.mState == 1)
							{
								thing.mSpeed.y += 0.125f;
								if (thing.mPosition.y > ground - 16.0f)
								{
									thing.mPosition.y = ground - 16.0f;
									thing.mSpeed.y = -std::fabs(thing.mSpeed.y);
									playSound(0x5f);
								}
							}
							if (isNear(thing.mPosition, 18.0f, 24.0f))
								madeboss::hurtBy(thing.mPosition.x);
							thing.mGone = (thing.mPosition.x < gLeft - 50.0f);
							break;

						case Thing::What::HEAD:
							// To the character, two hops, a moment to think, and back to where it belongs
							++thing.mState;
							if (thing.mAngle < 2.0f)
							{
								thing.mPosition += thing.mSpeed;
								thing.mSpeed.y += 0.125f;
								if (thing.mSpeed.y > 0.0f && thing.mPosition.y > ground - 10.0f)
								{
									thing.mPosition.y = ground - 10.0f;
									thing.mSpeed = Vec2f(thing.mSpeed.x * 0.5f, thing.mSpeed.y * -0.5f);
									thing.mAngle += 1.0f;
									thing.mState = 0;
									playSound(0x5f);
								}
							}
							else if (thing.mState < 64)
							{
								if (thing.mState > 32)
									thing.mPosition.y -= 2.0f;
							}
							else if (thing.mState >= 96)
							{
								if (thing.mState == 96)
									thing.mSpeed = Vec2f((gFight.mFrom.x - 6.0f - thing.mPosition.x) / 97.0f, -3.0f);
								// Wherever he is meanwhile
								const float left = (float)std::max(97 - (thing.mState - 96), 1);
								thing.mPosition.x += (gFight.mFrom.x - 6.0f - thing.mPosition.x) / left;
								thing.mPosition.y += (gFight.mFrom.y - 8.0f - thing.mPosition.y) / left - std::sin((left - 1.0f) / 96.0f * 3.1416f) * 0.9f * ((left > 48.0f) ? 1.0f : -1.0f);
								thing.mGone = (left <= 1.0f);
							}
							if (isNear(thing.mPosition, 15.0f, 21.0f))
								madeboss::hurtBy(thing.mPosition.x);
							break;

						case Thing::What::IRON_BALL:
						{
							const float wall = gFight.mAim.x + 10.0f;		// Back in the opening
							if (thing.mAge > 16 && thing.mState == 0)
								thing.mSpeed.y += 0.125f;
							thing.mPosition += thing.mSpeed;
							thing.mAngle += thing.mSpeed.x / 16.0f;
							if (thing.mState == 0 && thing.mPosition.y >= ground - 16.0f)
							{
								thing.mState = 1;
								thing.mPosition.y = ground - 16.0f;
								thing.mSpeed.y = 0.0f;
								shake();
								playSound(0x9b);
							}
							// It's a slope in Launch Base. Here, it just knows where it belongs
							if (thing.mState == 1)
								thing.mSpeed.x += 0.1f;
							if (isNear(thing.mPosition, 21.0f, 28.0f))
								madeboss::hurtBy(thing.mPosition.x);
							if (thing.mSpeed.x > 0.0f && thing.mPosition.x >= wall)
							{
								thing.mGone = true;
								playSound(0x6e);
								robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x), roundToInt(thing.mPosition.y));
								for (int k = 0; k < 8; ++k)
								{
									static const Vec2f WAYS[8] = { Vec2f(-3.0f, -3.0f), Vec2f(3.0f, -3.0f), Vec2f(-3.0f, -2.0f), Vec2f(3.0f, -2.0f), Vec2f(-4.0f, -4.0f), Vec2f(4.0f, -4.0f), Vec2f(-4.0f, -3.0f), Vec2f(4.0f, -3.0f) };
									if (Thing* shard = add(Thing::What::SHARD, thing.mPosition + Vec2f((k & 1) ? 8.0f : -8.0f, (k & 2) ? 8.0f : -8.0f), WAYS[k]))
										shard->mState = k;
								}
							}
							break;
						}

						case Thing::What::SHARD:
							thing.mPosition += thing.mSpeed;
							thing.mSpeed.y += 0.21875f;
							thing.mGone = (thing.mAge > 80);
							break;

						case Thing::What::BULLET:
							thing.mPosition += thing.mSpeed;
							if (isNear(thing.mPosition, 12.0f, 19.0f))
							{
								// Fire, water and lightning send it back
								if ((emu().readMemory8(0xffffb02b) & 0x70) != 0 && thing.mState == 0)
								{
									thing.mState = 1;
									thing.mSpeed *= -1.5f;
								}
								else if (thing.mState == 0)
								{
									madeboss::hurtBy(thing.mPosition.x);
								}
							}
							thing.mGone = (thing.mPosition.y > ground + 4.0f || thing.mAge > 200);
							break;

					}
					gThings[index] = thing;
				}
				gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mGone; }), gThings.end());
			}

			// ----- The Driller, as in Marble Garden (Knuckles' way): two drills show the way through the ground, he follows them -----

			// The lines: 0 to 3 from above (1 to the left, 3 to the right), 4 to 7 from below (5 to the left, 7 to the right)
			struct DrillLine
			{
				Vec2f mWay;
				Vec2f mBody;		// Where he is when the tip of the drill is at the line's start
				Vec2f mShaft;		// Seen from him, when he faces to the left
				Vec2f mDrill;		// Seen from its shaft
				bool mFacingRight;
			};
			const DrillLine DRILL_LINES[8] =
			{
				{ Vec2f(0.0f, 1.0f),   Vec2f(-12.0f, -44.0f), Vec2f(12.0f, 28.0f),   Vec2f(0.0f, 32.0f),   false },
				{ Vec2f(-1.0f, 1.0f),  Vec2f(26.0f, -40.0f),  Vec2f(-10.0f, 24.0f),  Vec2f(-17.0f, 22.0f), false },
				{ Vec2f(0.0f, 1.0f),   Vec2f(12.0f, -44.0f),  Vec2f(12.0f, 28.0f),   Vec2f(0.0f, 32.0f),   true },
				{ Vec2f(1.0f, 1.0f),   Vec2f(-26.0f, -40.0f), Vec2f(-10.0f, 24.0f),  Vec2f(-17.0f, 22.0f), true },
				{ Vec2f(0.0f, -1.0f),  Vec2f(20.0f, 36.0f),   Vec2f(20.0f, -20.0f),  Vec2f(0.0f, -32.0f),  true },
				{ Vec2f(-1.0f, -1.0f), Vec2f(48.0f, 28.0f),   Vec2f(32.0f, -12.0f),  Vec2f(16.0f, -16.0f), true },
				{ Vec2f(0.0f, -1.0f),  Vec2f(-20.0f, 36.0f),  Vec2f(20.0f, -20.0f),  Vec2f(0.0f, -32.0f),  false },
				{ Vec2f(1.0f, -1.0f),  Vec2f(-48.0f, 28.0f),  Vec2f(32.0f, -12.0f),  Vec2f(16.0f, -16.0f), false }
			};

			// Diagonal ones have to stay inside of the arena
			void chooseLine(int which, float x, float y, float height)
			{
				gFight.mLineStart[which] = Vec2f(clamp(x, gLeft + 36.0f, gRight - 36.0f), y);
				int type = (int)(roll() * 4.0f) & 3;
				const float end = gFight.mLineStart[which].x + ((type == 1) ? -height : (type == 3) ? height : 0.0f);
				if (end < gLeft + 10.0f || end > gRight - 10.0f)
					type = (type == 1) ? 0 : 2;
				gFight.mLineType[which] = type + which * 4;
			}

			void sendDrill(int which)
			{
				if (Thing* drill = add(Thing::What::DRILL, gFight.mLineStart[which], DRILL_LINES[gFight.mLineType[which]].mWay * 4.0f))
					drill->mState = gFight.mLineType[which];
				playSound(0x59);
				addChips(gFight.mLineStart[which], 5, 3.0f);
			}

			void updateDriller(Body& body)
			{
				Fight& fight = gFight;
				const float ground = getGround(getMiddle());
				const float top = std::min(getTop(), ground - 176.0f);
				const int WAIT = body.mIsAngry ? 40 : 64;
				switch (fight.mMove)
				{
					case Move::START:
						// Up and out of sight, first of all
						body.mSpeed = Vec2f(0.0f, std::max(body.mSpeed.y - 0.12f, -4.0f));
						body.mPosition += body.mSpeed;
						if (body.mPosition.y > top - 70.0f)
							break;
						begin(Move::SCOUTS);
						break;

					case Move::SCOUTS:
						if (fight.mTicks == 1)
						{
							const float height = ground - top;
							chooseLine(0, getMiddle() + 8.0f + (roll() - 0.5f) * 256.0f, top - 8.0f, height);
							const float side = ((fight.mLineType[0] == 0 || fight.mLineType[0] == 3) ? 1.0f : -1.0f);
							chooseLine(1, getMiddle() + side * roll() * 128.0f, ground + 8.0f, height);
							if (roll() < 0.3f)
								madeboss::comment((roll() < 0.5f) ? "Now, where will I come OUT? HOHOHO!" : "Watch the DRILLS, rodent! HOHOHO!", 100);
						}
						if (fight.mTicks == WAIT)
							sendDrill(0);
						if (fight.mTicks == WAIT + 55 + 32)
							sendDrill(1);
						if (fight.mTicks == WAIT + 55 + 32 + 48 + 32)
							begin(Move::FOLLOWS);
						break;

					case Move::FOLLOWS:
					{
						// mCount: 0 from above, 1 from below
						const int which = fight.mCount;
						const DrillLine& line = DRILL_LINES[fight.mLineType[which]];
						const Vec2f start = fight.mLineStart[which];
						if (fight.mTicks == 1)
						{
							body.mPosition = start + line.mBody;
							body.mFacingRight = line.mFacingRight;
							playSound(0x59);
							shake();
						}
						body.mSpeed = line.mWay * 2.0f;
						body.mPosition += body.mSpeed;

						// Out of the ceiling and into the ground, or the other way around
						const float side = body.mFacingRight ? -1.0f : 1.0f;
						const Vec2f tip = body.mPosition + Vec2f((line.mShaft.x + line.mDrill.x) * side, line.mShaft.y + line.mDrill.y + line.mWay.y * 8.0f);
						if (fight.mTicks <= 40 && fight.mTicks % 4 == 1 && which == 0)
							addChips(start, 1, 2.0f);
						if (std::fabs(tip.y - ground) <= 1.5f && fight.mAim.y != 1.0f)
						{
							fight.mAim = Vec2f(tip.x, 1.0f);
							fight.mFrom = Vec2f(tip.x, 44.0f);
							playSound(0x59);
							shake();
						}
						for (Thing& thing : gThings)
						{
							if (thing.mWhat == Thing::What::LINK && thing.mState == which && (thing.mPosition.y - body.mPosition.y) * line.mWay.y < 8.0f)
								thing.mGone = true;
						}
						if ((which == 0) ? (body.mPosition.y > ground + 40.0f) : (body.mPosition.y < top - 40.0f))
						{
							for (Thing& thing : gThings)
								thing.mGone |= (thing.mWhat == Thing::What::LINK && thing.mState == which);
							fight.mAim = Vec2f();
							rest(Move::HIDES, (which == 0) ? WAIT : (body.mIsAngry ? 76 : 120));
							fight.mCount = which;
						}
						break;
					}

					default:		// HIDES
						if (fight.mTicks < fight.mRest)
							break;
						if (fight.mCount == 0)
						{
							begin(Move::FOLLOWS);
							fight.mCount = 1;
						}
						else
						{
							begin(Move::SCOUTS);
						}
						break;
				}

				// The ground flies around where he went through it
				if (fight.mFrom.y > 0.0f)
				{
					fight.mFrom.y -= 1.0f;
					if ((int)fight.mFrom.y % 4 == 0)
						addChips(Vec2f(fight.mFrom.x, ground), 1, 4.5f);
				}
			}

			// ----- The Freezer, as in Ice Cap: he lowers a platform, that's the way up to him. And its spikes point down -----

			float getPlatformY(const Body& body)  { return body.mPosition.y + PLATFORM_AT + gFight.mReach; }

			void addPuffs(int kind)
			{
				struct Puff { int mX, mY, mWait, mPicture; };
				static const Puff MIDDLE[6] = { { 0, 60, 11, 1 }, { -16, 64, 14, 1 }, { 8, 64, 8, 1 }, { -8, 60, 5, 1 }, { -4, 52, 2, 0 }, { -4, 40, 0, 0 } };
				static const Puff SIDE[7] = { { -80, 20, 17, 1 }, { -64, 20, 14, 1 }, { -72, 4, 11, 1 }, { -64, 4, 8, 1 }, { -52, 12, 5, 0 }, { -36, 8, 2, 0 }, { -28, 4, 0, 0 } };
				static const Puff LEAK[4] = { { 24, -4, 8, 2 }, { 20, 0, 5, 2 }, { 16, -8, 2, 2 }, { 8, -4, 0, 2 } };
				const Puff* puffs = (kind == 2) ? MIDDLE : (kind == 6) ? LEAK : SIDE;
				const int count = (kind == 2) ? 6 : (kind == 6) ? 4 : 7;
				for (int k = 0; k < count; ++k)
				{
					const Puff& puff = puffs[k];
					const float side = (kind == 4) ? -1.0f : 1.0f;
					// Its speed is where it belongs: the clouds move along with him
					if (Thing* thing = add(Thing::What::CLOUD, Vec2f(), Vec2f((float)puff.mX * side, (float)puff.mY), puff.mWait))
						thing->mState = puff.mPicture + ((kind == 0 || kind == 4) ? 4 : (kind == 6) ? 8 : 0);
				}
			}

			void updateFreezer(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(getMiddle());
				const float HOVERS = ground - 128.0f, LOW = ground - 64.0f;
				fight.mFrom = body.mPosition;
				const bool isLast = (madeboss::getHitsLeft() <= 2);
				if (fight.mMove == Move::START)
				{
					flyTo(body, Vec2f(getMiddle(), HOVERS), 2.4f, 0.1f);
					if (fight.mTicks > 40 && std::fabs(body.mPosition.x - getMiddle()) < 6.0f && std::fabs(body.mPosition.y - HOVERS) < 3.0f)
					{
						begin(Move::FOG);
						fight.mSide = (character.x > body.mPosition.x) ? 1.0f : -1.0f;
						fight.mReach = -34.0f;
						fight.mRest = 191;
						playSound(0x63);
					}
					return;
				}

				if (isLast && !fight.mIsBroken)
				{
					// The tank has a leak now, and the platform falls off
					fight.mIsBroken = true;
					begin(Move::SINKS);
					robotnikraid::spawnExplosion(roundToInt(body.mPosition.x) + (body.mFacingRight ? -24 : 24), roundToInt(body.mPosition.y) + 6);
					playSound(0xb4);
					removeObject(fight.mPlatform);
					if (Thing* platform = add(Thing::What::PLATFORM, Vec2f(body.mPosition.x, getPlatformY(body)), Vec2f()))
						platform->mState = body.mFacingRight ? 1 : 0;
					madeboss::comment("My TANK! That was full of NITROGEN!", 110);
				}

				// From side to side, with a bit of bobbing
				const float speed = body.mIsAngry ? 0.7f : 0.5f;
				body.mPosition.x += fight.mSide * speed;
				body.mFacingRight = (fight.mSide > 0.0f);
				if (--fight.mRest <= 0 || (body.mPosition.x < gLeft + 70.0f && fight.mSide < 0.0f) || (body.mPosition.x > gRight - 70.0f && fight.mSide > 0.0f))
				{
					fight.mSide = -fight.mSide;
					fight.mRest = 383;
				}
				if (fight.mMove == Move::SINKS)
				{
					fight.mHeight = std::min(HOVERS + (float)fight.mTicks * 0.5f, LOW);
					if (fight.mTicks >= 128)
						begin(Move::FOG);
				}
				else
				{
					fight.mHeight = fight.mIsBroken ? LOW : HOVERS;
				}
				body.mPosition.y += (fight.mHeight + std::sin((float)fight.mAge * 0.083f) * 4.5f - body.mPosition.y) * 0.3f;

				if (!fight.mIsBroken)
				{
					// Down it goes. For Knuckles, who doesn't jump that high, it goes up and down
					const bool isKnuckles = (emu().readMemory8(0xffffb038) == 2);
					const float goal = (isKnuckles && (fight.mTicks / 128) % 2 == 1) ? 20.0f : 0.0f;
					fight.mReach += clamp(goal - fight.mReach, -0.5f, 0.5f);
					standOn(fight.mPlatform, fight.mPlatformX, body.mPosition.x, getPlatformY(body) - 5.0f, 24.0f);
				}

				// The clouds: always the same order
				if (fight.mTicks % 126 == 63 && fight.mMove == Move::FOG && gFrozen == 0)
				{
					static const uint8 ORDER[16] = { 0, 2, 4, 2, 0, 2, 4, 2, 0, 2, 0, 2, 4, 2, 2, 4 };
					addPuffs(fight.mIsBroken ? 2 : ORDER[fight.mRound++ & 15]);
					playSound(0x7f);
				}
				if (fight.mIsBroken && fight.mAge % 20 == 0)
					addPuffs(6);
			}

			// ----- The Geyser, as in Hydrocity: a whirlpool that pulls everybody in, then bombs that make fountains, and those lead up to him -----

			void spin(float x, float upSpeed)
			{
				EmulatorInterface& memory = emu();
				memory.writeMemory16(0xffffb010, (uint16)roundToInt(clamp(x, gLeft + 12.0f, gRight - 12.0f)));
				memory.writeMemory16(0xffffb018, 0);
				memory.writeMemory16(0xffffb01c, 0);
				memory.writeMemory16(0xffffb01a, (uint16)(int16)roundToInt((-upSpeed - 0.22f) * 256.0f));
				if (!isRolling())
				{
					memory.writeMemory8(0xffffb01e, 0x0e);
					memory.writeMemory8(0xffffb01f, 0x07);
					memory.writeMemory8(0xffffb020, 0x02);
				}
				memory.writeMemory8(0xffffb02a, (memory.readMemory8(0xffffb02a) | 0x06) & ~0x38);
				memory.writeMemory8(0xffffb040, 0);
			}

			void updateGeyser(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(getMiddle());
				const float HOVERS = ground - 156.0f, LOW = HOVERS + 80.0f;
				if (std::fabs(character.x - body.mPosition.x) > 12.0f && fight.mMove != Move::PATROL)
					body.mFacingRight = (character.x > body.mPosition.x);
				switch (fight.mMove)
				{
					case Move::START:
						flyTo(body, Vec2f(clamp(body.mPosition.x, gLeft + 80.0f, gRight - 80.0f), HOVERS), 2.4f, 0.1f);
						if (fight.mTicks > 63 && std::fabs(body.mPosition.y - HOVERS) < 2.0f)
							begin(Move::DIPS);
						break;

					case Move::DIPS:
						// The propeller starts, and goes down into the water
						body.mSpeed = Vec2f();
						body.mPosition.y = std::min(body.mPosition.y + 0.5f, LOW);
						if (fight.mTicks % 14 == 0)
							playSound(0xc0);
						if (fight.mTicks >= 160)
							begin(Move::LIFTS);
						break;

					case Move::LIFTS:
					case Move::TWISTER:
					{
						// And up again, with the water
						if (fight.mTicks % 14 == 0)
							playSound(0xc0);
						if (fight.mMove == Move::LIFTS)
						{
							body.mPosition.y = std::max(body.mPosition.y - 1.0f, HOVERS);
							if (fight.mTicks >= 80)
							{
								const bool isCaught = fight.mIsCaught;
								begin(Move::TWISTER);
								fight.mIsCaught = isCaught;
							}
						}
						else if (fight.mTicks > 255)
						{
							fight.mIsCaught = false;
							begin(Move::PATROL);
							fight.mSide = (body.mPosition.x < getMiddle()) ? 1.0f : -1.0f;
							playSound(0x57);
							break;
						}
						const float way = body.mPosition.x - character.x;
						const float propeller = body.mPosition.y + 40.0f;
						if (fight.mIsCaught)
						{
							// Round and round, up into the propeller
							if (!isFree() || !isAlive())
							{
								fight.mIsCaught = false;
							}
							else if (character.y < propeller + 18.0f)
							{
								fight.mIsCaught = false;
								madeboss::hurtBy(body.mPosition.x + ((way > 0.0f) ? 8.0f : -8.0f));
							}
							else
							{
								spin(body.mPosition.x + std::sin((float)fight.mAge * 0.3f) * 14.0f, 1.0f);
							}
						}
						else if (isFree() && character.y > propeller - 8.0f)
						{
							if (std::fabs(way) < 16.0f && character.y > propeller + 18.0f && !isUntouchable())
							{
								fight.mIsCaught = true;
								playSound(0x39);
							}
							else
							{
								const float pull = ((way > 0.0f) ? 1.0f : -1.0f) * ((std::fabs(way) < 120.0f) ? 2.0f : 1.2f);
								const int x = roundToInt(character.x + pull);
								if (!robotnikraid::isSolid(x + ((way > 0.0f) ? 10 : -10), roundToInt(character.y)))
									emu().writeMemory16(0xffffb010, (uint16)x);
							}
						}
						break;
					}

					default:		// PATROL: eight bombs
					{
						const int step = body.mIsAngry ? 76 : 96;
						body.mPosition.x += fight.mSide * (body.mIsAngry ? 1.25f : 1.0f);
						body.mPosition.y = HOVERS + std::sin((float)fight.mAge * 0.07f) * 3.0f;
						body.mFacingRight = (fight.mSide > 0.0f);
						if ((body.mPosition.x < gLeft + 50.0f && fight.mSide < 0.0f) || (body.mPosition.x > gRight - 50.0f && fight.mSide > 0.0f))
							fight.mSide = -fight.mSide;
						if (fight.mTicks % step == 0 && fight.mCount < 8)
						{
							++fight.mCount;
							add(Thing::What::BOMB, body.mPosition + Vec2f(fight.mSide * 32.0f, 12.0f), Vec2f(fight.mSide, 0.0f));
							playSound(0x51);
						}
						if (fight.mTicks > step * 8 + 150)
							begin(Move::START);
						break;
					}
				}
			}

			// ----- The Thunder, as in Carnival Night: he drops his ball, and then there's lightning between the two of them -----

			// The four bulbs around him: how far they are, and whether they're in front
			float getBulbAngle(int k)  { return (gFight.mTurn + (float)k * 64.0f) * (6.2832f / 256.0f); }
			Vec2f getBulb(const Body& body, int k)  { return body.mPosition + Vec2f(std::cos(getBulbAngle(k)) * 48.0f, 8.0f + std::sin(getBulbAngle(k)) * 10.0f); }

			void updateThunder(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(getMiddle());
				const float HOVERS = ground - 112.0f;
				const bool isInsulated = (emu().readMemory8(0xffffb02b) & 0x20) != 0;		// The lightning shield
				const float speed = body.mIsAngry ? 1.4f : 1.0f;
				const float bob = std::sin((float)fight.mAge * 0.083f) * 4.5f;
				const int STEP = body.mIsAngry ? 44 : 64;			// The bulbs get faster, one step at a time
				const auto turnBulbs = [&](int step)  { fight.mTurn = std::fmod(fight.mTurn + (float)step, 256.0f); };
				switch (fight.mMove)
				{
					case Move::START:
					{
						// After the character, if that's not right below him
						if (std::fabs(character.x - body.mPosition.x) >= 16.0f)
						{
							body.mFacingRight = (character.x > body.mPosition.x);
							body.mPosition.x = clamp(body.mPosition.x + (body.mFacingRight ? speed : -speed), gLeft + 40.0f, gRight - 40.0f);
						}
						body.mPosition.y += (HOVERS + bob - body.mPosition.y) * 0.1f;
						if (fight.mTicks >= (body.mIsAngry ? 130 : 180))
						{
							begin(Move::DROPS);
							fight.mOrbState = 1;
							fight.mOrb = body.mPosition + Vec2f(0.0f, 20.0f);
							fight.mOrbSpeed = Vec2f((character.x > body.mPosition.x) ? 1.0f : -1.0f, 0.0f);
						}
						break;
					}

					case Move::DROPS:
						body.mPosition.y += (HOVERS + bob - body.mPosition.y) * 0.1f;
						fight.mOrbSpeed.y += 0.21875f;
						fight.mOrb += fight.mOrbSpeed;
						if ((fight.mOrb.x < gLeft + 24.0f && fight.mOrbSpeed.x < 0.0f) || (fight.mOrb.x > gRight - 24.0f && fight.mOrbSpeed.x > 0.0f))
							fight.mOrbSpeed.x = -fight.mOrbSpeed.x;
						if (fight.mOrb.y > ground - 16.0f && fight.mOrbSpeed.y > 0.0f)
						{
							fight.mOrb.y = ground - 16.0f;
							playSound(0x5d);
							if (fight.mOrbSpeed.y >= 0.6f)
								fight.mOrbSpeed.y *= -0.5f;
							else
								begin(Move::OVER);
						}
						break;

					case Move::OVER:
					{
						const float way = fight.mOrb.x - body.mPosition.x;
						body.mPosition.y += (HOVERS + bob - body.mPosition.y) * 0.1f;
						if (std::fabs(way) > speed)
						{
							body.mPosition.x += (way > 0.0f) ? speed : -speed;
							body.mFacingRight = (way > 0.0f);
							break;
						}
						body.mPosition.x = fight.mOrb.x;
						begin(Move::CHARGES);
						break;
					}

					case Move::CHARGES:
						turnBulbs(1 + (fight.mTicks - 1) / STEP);
						if (fight.mTicks % 16 == 1)
							playSound(0x5b);
						if (fight.mTicks >= STEP * 3)
						{
							begin(Move::BOLTS);
							if (roll() < 0.4f)
								madeboss::comment("Come HERE! It's magnetic! HOHOHO!", 100);
						}
						break;

					case Move::BOLTS:
					{
						turnBulbs(4);
						if (fight.mTicks % 10 == 1)
							playSound(0x78);
						// Everybody is pulled over, the closer the faster
						static const float PULLS[8] = { 2.5f, 2.0f, 1.75f, 1.5f, 1.25f, 1.0f, 0.75f, 0.5f };
						const float way = body.mPosition.x - character.x;
						if (isFree() && std::fabs(way) > 3.0f)
						{
							fight.mPull += ((way > 0.0f) ? 1.0f : -1.0f) * PULLS[std::min((int)std::fabs(way) / 64, 7)];
							const int steps = (int)fight.mPull;
							fight.mPull -= (float)steps;
							const int x = roundToInt(character.x) + steps;
							if (!robotnikraid::isSolid(x + ((way > 0.0f) ? 10 : -10), roundToInt(character.y)))
								emu().writeMemory16(0xffffb010, (uint16)x);
						}
						if (!isInsulated)
						{
							for (int k = 0; k < 4; ++k)
							{
								if (std::fabs(character.x - getBulb(body, k).x) < 14.0f && character.y > body.mPosition.y + 30.0f)
									madeboss::hurtBy(body.mPosition.x);
							}
							if (std::fabs(way) < 28.0f && character.y > body.mPosition.y + 30.0f)
								madeboss::hurtBy(body.mPosition.x);
						}
						if (fight.mTicks >= (body.mIsAngry ? 210 : 256))
							begin(Move::COOLS);
						break;
					}

					case Move::COOLS:
						turnBulbs(std::max(4 - (fight.mTicks - 1) / STEP, 1));
						if (fight.mTicks >= STEP * 4)
						{
							// Back to where they were
							if (std::fmod(fight.mTurn, 64.0f) != 0.0f)
								fight.mTurn = std::floor(fight.mTurn);
							begin(Move::FETCHES);
						}
						break;

					case Move::FETCHES:
						if (std::fmod(fight.mTurn, 64.0f) != 0.0f)
							turnBulbs(1);
						body.mPosition.y += speed;
						if (body.mPosition.y >= fight.mOrb.y - 20.0f)
						{
							body.mPosition.y = fight.mOrb.y - 20.0f;
							fight.mOrbState = 0;
							begin(Move::RISES);
						}
						break;

					default:		// RISES
						if (std::fmod(fight.mTurn, 64.0f) != 0.0f)
							turnBulbs(1);
						body.mPosition.y -= speed;
						if (body.mPosition.y <= HOVERS)
							begin(Move::START);
						break;
				}

				// The ball is heavy, and it's under power
				if (fight.mOrbState != 0 && !isInsulated && isNear(fight.mOrb, 23.0f, 29.0f))
					madeboss::hurtBy(fight.mOrb.x);
			}

			// ----- The Big Arms, as in Launch Base: he swoops in from the sides and grabs, and there's a way to get past him -----

			const Vec2f FIST_AT(-42.0f, -2.0f);			// Seen from its arm

			Vec2f getArmHome(const Body& body, int which)
			{
				const float side = body.mFacingRight ? -1.0f : 1.0f;
				return body.mPosition + ((which == 0) ? Vec2f(-13.0f * side, 13.0f + gFight.mReach) : Vec2f(-26.0f * side, -3.0f + gFight.mReach * 0.8f));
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

			// Whoever he has in his hand
			void hold(bool begins)
			{
				EmulatorInterface& memory = emu();
				gFight.mIsHolding = begins;
				memory.writeMemory8(0xffffb02e, begins ? 0x81 : 0);
				memory.writeMemory8(0xffffee0a, begins ? 1 : 0);			// The camera doesn't go up with them
				if (!begins)
					return;
				for (uint32 address = 0xffffb018; address <= 0xffffb01c; address += 2)
					memory.writeMemory16(address, 0);
				memory.writeMemory8(0xffffb020, 0x02);
				memory.writeMemory8(0xffffb02a, (memory.readMemory8(0xffffb02a) | 0x02) & ~0x08);
				memory.writeMemory8(0xffffb03d, 0);
			}

			void letGo()
			{
				if (gFight.mIsHolding)
					hold(false);
			}

			bool isLow()  { return gFight.mMove == Move::FALLS || gFight.mMove == Move::CRAWLS; }

			void updateArms(Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(getMiddle());
				const float top = std::min(getTop(), ground - 176.0f);
				const float speed = body.mIsAngry ? 3.5f : 3.0f;
				const float way = (fight.mSide > 0.0f) ? 1.0f : -1.0f;
				switch (fight.mMove)
				{
					case Move::START:
						// Off he goes, for now
						body.mSpeed = Vec2f(0.0f, std::max(body.mSpeed.y - 0.12f, -4.0f));
						body.mPosition += body.mSpeed;
						if (body.mPosition.y < top - 80.0f)
							rest(Move::HIDES, 60);
						break;

					case Move::HIDES:
					{
						if (fight.mTicks < fight.mRest)
							break;
						fight.mSide = -fight.mSide;
						body.mFacingRight = (fight.mSide > 0.0f);
						fight.mReach = 0.0f;
						if ((fight.mRound++ & 2) == 0)
						{
							// Straight, down and up again, up and slowly down, or straight and lower
							begin(Move::SWOOPS);
							fight.mCount = (int)(roll() * 4.0f) & 3;
							static const float HEIGHTS[4] = { 96.0f, 176.0f, 32.0f, 64.0f };
							static const float SPEEDS[4] = { 0.0f, 2.0f, -2.0f, 0.0f };
							body.mPosition = Vec2f((fight.mSide > 0.0f) ? (gLeft - 104.0f) : (gRight + 104.0f), ground - HEIGHTS[fight.mCount]);
							body.mSpeed = Vec2f(fight.mSide * speed, SPEEDS[fight.mCount]);
							fight.mSlows = 0.03125f;
						}
						else
						{
							fight.mRound = 0;
							begin(Move::ABOVE);
							body.mPosition = Vec2f((fight.mSide > 0.0f) ? (gLeft + 60.0f) : (gRight - 60.0f), top - 70.0f);
							body.mSpeed = Vec2f(fight.mSide * speed, 0.0f);
							fight.mRest = 192 + (int)(roll() * 127.0f);
						}
						break;
					}

					case Move::SWOOPS:
						if (fight.mCount == 1)
						{
							body.mSpeed.y -= 0.015625f;
						}
						else if (fight.mCount == 2)
						{
							body.mSpeed.y += fight.mSlows;
							if (body.mSpeed.y >= 0.0f)
								fight.mSlows = 0.0078125f;
						}
						else if (fight.mCount == 8)
						{
							body.mPosition.y -= 4.0f;			// Hit: he gets away
						}
						body.mPosition += body.mSpeed;
						body.mPosition.y = std::min(body.mPosition.y, ground - 32.0f);
						if ((fight.mSide > 0.0f) ? (body.mPosition.x > gRight + 110.0f) : (body.mPosition.x < gLeft - 110.0f))
							rest(Move::HIDES, body.mIsAngry ? 84 : 127);
						break;

					case Move::ABOVE:
						// Up there, only the hands can be seen. That's the warning
						body.mPosition.x += body.mSpeed.x;
						body.mPosition.y += clamp(top + 2.0f - body.mPosition.y, -3.0f, 3.0f);
						if ((body.mPosition.x < gLeft + 80.0f && body.mSpeed.x < 0.0f) || (body.mPosition.x > gRight - 80.0f && body.mSpeed.x > 0.0f))
							body.mSpeed.x = -body.mSpeed.x;
						body.mFacingRight = (body.mSpeed.x > 0.0f);
						if (fight.mTicks >= fight.mRest)
						{
							begin(Move::FALLS);
							body.mSpeed = Vec2f();
						}
						break;

					case Move::FALLS:
						// Down behind the edge, up once more, and there he stays
						if (fight.mTicks < 32)
							break;
						if (fight.mCount == 0)
						{
							body.mSpeed.y += 0.125f;
							if (body.mPosition.y > ground)
							{
								fight.mCount = 1;
								playSound(0x5f);
								shake();
								addChips(Vec2f(body.mPosition.x, ground), 8, 5.0f);
							}
						}
						else if (fight.mCount == 1)
						{
							body.mSpeed.y -= 0.5f;
							if (body.mSpeed.y < 0.0f && body.mPosition.y <= ground + 40.0f)
								fight.mCount = 2;
						}
						else if (fight.mCount == 2)
						{
							body.mSpeed.y += 0.25f;
							if (body.mSpeed.y >= 0.0f && body.mPosition.y >= ground + 14.0f)
							{
								body.mPosition.y = ground + 14.0f;
								body.mSpeed.y = 0.0f;
								fight.mCount = 3;
								fight.mRest = fight.mTicks + 32;
							}
						}
						else if (fight.mTicks >= fight.mRest)
						{
							begin(Move::CRAWLS);
							body.mFacingRight = (character.x > body.mPosition.x);
							body.mSpeed.x = body.mFacingRight ? speed : -speed;
							fight.mRest = 192 + (int)(roll() * 127.0f);
						}
						body.mPosition.y += body.mSpeed.y;
						break;

					case Move::CRAWLS:
						if (fight.mTicks < fight.mRest)
						{
							body.mPosition.x += body.mSpeed.x;
							if ((body.mPosition.x < gLeft + 48.0f && body.mSpeed.x < 0.0f) || (body.mPosition.x > gRight - 48.0f && body.mSpeed.x > 0.0f))
								body.mSpeed.x = -body.mSpeed.x;
							body.mFacingRight = (body.mSpeed.x > 0.0f);
						}
						else if (fight.mTicks >= fight.mRest + 32)
						{
							begin(Move::LEAVES);
							fight.mSide = body.mFacingRight ? 1.0f : -1.0f;
							body.mSpeed.y = -4.0f;
						}
						break;

					case Move::LEAVES:
						body.mPosition += body.mSpeed;
						if (body.mPosition.y < top - 80.0f)
							rest(Move::HIDES, body.mIsAngry ? 84 : 127);
						break;

					case Move::HOLDS:
						if (!isAlive())
						{
							letGo();
							begin(Move::LEAVES);
							break;
						}
						if (fight.mTicks > 64)
							body.mPosition.y -= 4.0f;
						if (body.mPosition.y < top - 96.0f)
							begin(Move::SLAMS);
						break;

					case Move::SLAMS:
						if (fight.mTicks < 64)
							break;
						if (fight.mTicks == 64)
						{
							// Never next to the wall
							body.mFacingRight = (body.mPosition.x <= getMiddle());
							body.mPosition.x = body.mFacingRight ? (gLeft + 96.0f) : (gRight - 96.0f);
						}
						if (body.mPosition.y < ground - 40.0f)
						{
							body.mPosition.y = std::min(body.mPosition.y + 8.0f, ground - 40.0f);
							if (body.mPosition.y >= ground - 40.0f)
							{
								playSound(0x61);
								shake();
								addChips(Vec2f(body.mPosition.x + (body.mFacingRight ? 54.0f : -54.0f), ground), 8, 5.0f);
								fight.mRest = fight.mTicks + 8;
							}
							break;
						}
						if (fight.mTicks >= fight.mRest)
						{
							letGo();
							madeboss::hurtBy(body.mPosition.x);
							begin(Move::LETS_GO);
							body.mPosition.y -= 16.0f;
							body.mSpeed = Vec2f(body.mFacingRight ? -4.0f : 4.0f, -6.0f);
							fight.mRound ^= 2;
						}
						break;

					default:		// LETS_GO
						body.mSpeed.y += 0.21875f;
						body.mPosition += body.mSpeed;
						if (fight.mTicks >= 64)
						{
							body.mPosition.y = top - 100.0f;
							rest(Move::HIDES, body.mIsAngry ? 84 : 127);
						}
						break;
				}

				// The arms go after the character, but not that fast
				if (fight.mMove == Move::SWOOPS && !fight.mIsHolding)
				{
					const float goal = clamp(character.y - (body.mPosition.y + 6.0f), -40.0f, 2.0f);
					fight.mReach += clamp(goal - fight.mReach, -0.8f, 0.8f);
				}
				setArms(body);

				fight.mOpens = std::max(fight.mOpens - 1, 0);
				if (fight.mIsHolding)
				{
					const Vec2f fist = fight.mFists[0].mPosition;
					emu().writeMemory16(0xffffb010, (uint16)roundToInt(fist.x));
					emu().writeMemory16(0xffffb014, (uint16)roundToInt(fist.y));
					emu().writeMemory8(0xffffb02e, 0x81);
					fight.mOpens = 64;
				}
				else if (fight.mMove == Move::SWOOPS && fight.mCount != 8 && fight.mOpens == 0 && isFree() && isAlive() && !isUntouchable())
				{
					const Vec2f fist = fight.mFists[0].mPosition;
					if (isNear(fist, 24.0f, 26.0f))
					{
						begin(Move::HOLDS);
						body.mSpeed = Vec2f();
						hold(true);
						playSound(0x4a);
						madeboss::comment("GOTCHA! Going UP! HOHOHO!", 100);
					}
				}
				(void)way;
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

			// ----- Hey Ho, as in Mushroom Hill: he fells a tree piece by piece, and what he cuts off comes flying -----

			struct Step { uint8 mPart; uint8 mTicks; };
			const Step CUT[] = { { 4, 39 }, { 7, 2 }, { 9, 2 }, { 12, 2 }, { 13, 59 }, { 11, 2 }, { 9, 2 }, { 7, 2 }, { 4, 39 } };
			const Step WIND_UP[] = { { 4, 39 }, { 7, 2 }, { 9, 2 }, { 12, 2 }, { 13, 39 }, { 16, 3 }, { 17, 7 }, { 18, 7 }, { 17, 7 }, { 18, 7 }, { 17, 7 }, { 18, 7 }, { 17, 7 }, { 18, 49 } };
			const Step LEAP[] = { { 10, 3 }, { 8, 3 }, { 6, 255 } };
			const Step LOST_HEAD[] = { { 15, 98 }, { 19, 4 }, { 20, 4 }, { 21, 4 } };
			const Step HAND_OPENS[] = { { 5, 5 }, { 4, 3 }, { 3, 3 }, { 2, 3 }, { 1, 255 } };
			const float TREE_PIECE = 32.0f;
			const int TREE_PIECES = 5;
			const float TREE_HOME = 146.0f;
			const float SWAYS = 2.5f;

			// Which step it is, and since when. Past the end if it's over
			template<int COUNT>
			int getStep(const Step (&steps)[COUNT], int ticks, int* outTicks = nullptr)
			{
				int index = 0;
				while (index < COUNT && ticks >= steps[index].mTicks)
					ticks -= steps[index++].mTicks;
				if (nullptr != outTicks)
					*outTicks = ticks;
				return index;
			}

			template<int COUNT>
			int getStepPart(const Step (&steps)[COUNT], int ticks)  { return steps[std::min(getStep(steps, ticks), COUNT - 1)].mPart; }

			bool isBareHead()  { return gFight.mMove == Move::LOSES_HEAD || gFight.mMove == Move::WAITS_FOR_HEAD; }

			void updateLumberjack(Body& body)
			{
				Fight& fight = gFight;
				const float ground = getGround(getMiddle());
				const float treeX = gRight - 22.0f;
				const Vec2f home(treeX - 42.0f, ground - TREE_HOME);
				const float sway = std::sin((float)fight.mAge * 0.196f) * SWAYS;
				const auto hover = [&]()  { body.mPosition.y = fight.mHeight + sway; };
				const int ticks = fight.mTicks * (body.mIsAngry ? 4 : 3) / 3;			// Everything's a bit faster then
				body.mFacingRight = false;
				fight.mFrom = body.mPosition;
				if (fight.mTree < (float)TREE_PIECES && (fight.mMove == Move::GOES_BACK || fight.mMove == Move::START))
				{
					// There's always another one
					if (fight.mTree <= 0.0f)
						playSound(0x52);
					fight.mTree = std::min(fight.mTree + 0.1f, (float)TREE_PIECES);
					if (fight.mAge % 4 == 0 && fight.mTree < (float)TREE_PIECES)
						addChips(Vec2f(treeX, ground), 1, 3.0f);
				}

				switch (fight.mMove)
				{
					case Move::GOES_BACK:
					case Move::START:
						flyTo(body, home, body.mIsAngry ? 5.0f : 4.0f, 0.14f);
						if (std::fabs(body.mPosition.x - home.x) < 2.0f && std::fabs(body.mPosition.y - home.y) < 3.0f && fight.mTree >= (float)TREE_PIECES)
						{
							body.mPosition.x = home.x;
							fight.mHeight = home.y;
							begin(Move::CUTS);
						}
						break;

					case Move::CUTS:
						hover();
						if (fight.mCount == 0 && ticks >= 45)
						{
							fight.mCount = 1;
							fight.mTree = std::max(std::floor(fight.mTree) - 1.0f, 0.0f);
							playSound(0x8b);
							// Straight ahead, or hopping along the ground
							const float height = ground - (fight.mTree + 0.5f) * TREE_PIECE;
							const bool hops = (body.mIsAngry && fight.mTree > 0.0f && roll() < 0.5f);
							if (Thing* log = add(Thing::What::LOG, Vec2f(treeX, height), Vec2f(hops ? -2.0f : -4.0f, 0.0f)))
								log->mState = hops ? 1 : 0;
							if (fight.mTree <= 0.0f)
							{
								// That was too much for him
								begin(Move::LOSES_HEAD);
								add(Thing::What::HEAD, body.mPosition + Vec2f(0.0f, -8.0f), Vec2f(clamp((getCharacter().x - body.mPosition.x) / 56.0f, -5.0f, 5.0f), -3.0f));
								break;
							}
						}
						if (getStep(CUT, ticks) >= 9)
							begin(Move::LOWERS);
						break;

					case Move::LOWERS:
					{
						const int way = (fight.mTree <= 1.0f && !body.mIsAngry) ? 8 : 16;
						if (fight.mTicks > 14)
							fight.mHeight += 1.75f;			// The last one is right above the ground
						hover();
						if (fight.mTicks >= 14 + way)
							begin((way == 8) ? Move::WINDS : Move::CUTS);
						break;
					}

					case Move::WINDS:
					{
						int since = 0;
						const int step = getStep(WIND_UP, fight.mTicks, &since);
						if (step == 5 && since == 0)
							body.mPosition.x -= 32.0f;
						if (step < 14 && WIND_UP[step].mPart == 18 && since == 0)
							playSound(0x8c);
						if (step >= 14)
						{
							begin(Move::DIVES);
							body.mSpeed = Vec2f(-4.0f, -4.0f);
							playSound(0x8c);
						}
						break;
					}

					case Move::DIVES:
						body.mPosition += body.mSpeed;
						body.mSpeed.y += 0.21875f;
						if (body.mSpeed.y > 0.0f && body.mPosition.y > ground - 24.0f)
						{
							body.mPosition.y = ground - 24.0f;
							body.mSpeed = Vec2f(-2.0f, -3.0f);
							shake();
							playSound(0x5f);
							begin(Move::BOUNCES);
						}
						break;

					case Move::BOUNCES:
						body.mPosition += body.mSpeed;
						body.mSpeed.y += 0.21875f;
						if (body.mSpeed.y >= 1.0f)
						{
							body.mSpeed = Vec2f(1.0f, -4.0f);
							begin(Move::GOES_BACK);
						}
						break;

					case Move::LOSES_HEAD:
						hover();
						fight.mHeight = std::max(fight.mHeight - 0.75f, ground - 74.0f);		// Room for the axe
						if (getStep(LOST_HEAD, fight.mTicks) >= 4)
						{
							if (fight.mTicks >= 173)
								begin(Move::WAITS_FOR_HEAD);
						}
						break;

					case Move::WAITS_FOR_HEAD:
					{
						hover();
						bool isThere = true;
						for (const Thing& thing : gThings)
							isThere = isThere && thing.mWhat != Thing::What::HEAD;
						if (isThere)
							begin(Move::CLIMBS);
						break;
					}

					case Move::CLIMBS:
						fight.mHeight = std::max(fight.mHeight - 2.0f, ground - 144.0f);
						hover();
						if (++fight.mCount > 60)
						{
							begin(Move::SWEEPS);
							body.mSpeed = Vec2f(-4.0f, 7.0f);
							playSound(0x8c);
						}
						break;

					default:
						// Down to the ground, up again on the left, and he comes back from there
						body.mPosition += body.mSpeed;
						body.mSpeed.y = std::max(body.mSpeed.y - 0.28125f, -7.0f);
						if (body.mSpeed.y < 0.0f && body.mPosition.y < getTop() - 90.0f)
						{
							body.mPosition = Vec2f(gLeft + 30.0f, getTop() - 90.0f);
							body.mSpeed = Vec2f(4.0f, 4.0f);
							begin(Move::GOES_BACK);
						}
						break;
				}
			}

			// ----- The iron balls, as in Launch Base: the flap opens, one comes out, and it rolls back again -----

			const float TOWER_TOP = 66.0f;				// Below him
			const float TOWER_EDGE = 20.0f;
			const float TOWER_HIGH = 82.0f;
			const int FLAP_LINKS = 4;

			float getTowerX(const Body& body)  { return body.mPosition.x - TOWER_EDGE; }
			Vec2f getFlapLink(int k)
			{
				const float angle = gFight.mReach * 1.5708f;
				return gFight.mAim + Vec2f(-std::sin(angle), std::cos(angle)) * (float)(k * 16);
			}

			void updateTower()
			{
				// A wall is a wall
				EmulatorInterface& memory = emu();
				const float ground = getGround(getMiddle());
				const float top = ground - gFight.mTower;
				const float edge = gFight.mAim.x;
				const float wall = std::min(top, gFight.mFrom.y + 24.0f);		// The screws are in the way, too
				for (int k = 0; k < 2; ++k)
				{
					const uint32 character = 0xffffb000 + k * 0x4a;
					const float x = (float)memory.readMemory16(character + 0x10), y = (float)memory.readMemory16(character + 0x14);
					if (memory.readMemory32(character) == 0 || x <= edge - 11.0f || x > edge + 90.0f || y + 12.0f < wall || gFight.mTower < 8.0f)
						continue;
					memory.writeMemory16(character + 0x10, (uint16)roundToInt((y + 12.0f < top) ? std::max(edge - 11.0f, x - 7.0f) : (edge - 11.0f)));
					if ((int16)memory.readMemory16(character + 0x18) > 0)
						memory.writeMemory16(character + 0x18, 0);
					if ((int16)memory.readMemory16(character + 0x1c) > 0)
						memory.writeMemory16(character + 0x1c, 0);
				}
				const float half = (gRight + 12.0f - edge) * 0.5f;
				if (gFight.mTower > 8.0f)
					standOn(gFight.mPlatform, gFight.mPlatformX, edge + half, top, half);
			}

			void updateBalls(Body& body)
			{
				Fight& fight = gFight;
				const float ground = getGround(getMiddle());
				const float home = ground - TOWER_HIGH - TOWER_TOP;
				body.mFacingRight = false;
				body.mPosition.x = gRight - 44.0f;
				fight.mFrom = body.mPosition;
				fight.mAim = Vec2f(getTowerX(body), ground - TOWER_HIGH - 2.0f);
				if (fight.mMove == Move::START)
				{
					// Up on three screws
					if (fight.mTicks == 1)
						playSound(0xd0);
					body.mPosition.y = std::max(body.mPosition.y - 0.35f, home);
					fight.mReach = 0.0f;
					if (body.mPosition.y <= home)
						begin(Move::POURS);
				}
				else
				{
					const int WAITS = 8, OPENS = 64, STAYS = 128;
					const int t = fight.mTicks - WAITS;
					body.mPosition.y = home;
					fight.mReach = saturate((t < OPENS + STAYS) ? ((float)t / (float)OPENS) : (1.0f - (float)(t - OPENS - STAYS) / (float)OPENS));
					if (t == OPENS || (t == OPENS + 56 && body.mIsAngry))
					{
						static const uint8 ORDER[8] = { 0, 2, 1, 2, 0, 1, 2, 1 };
						static const Vec2f STARTS[3] = { Vec2f(-16.0f, 96.0f), Vec2f(-16.0f, 96.0f), Vec2f(-16.0f, 124.0f) };
						static const Vec2f SPEEDS[3] = { Vec2f(-6.0f, -2.0f), Vec2f(-4.0f, -1.0f), Vec2f(-4.0f, 0.0f) };
						const int kind = ORDER[fight.mRound++ & 7];
						playSound(0x81);
						add(Thing::What::IRON_BALL, body.mPosition + STARTS[kind], SPEEDS[kind]);
					}
					if (t >= OPENS * 2 + STAYS)
						begin(Move::POURS);
				}
				updateTower();
				for (int k = 0; k < FLAP_LINKS; ++k)
				{
					const Vec2f link = getFlapLink(k);
					standOn(fight.mLinks[k], fight.mLinksX[k], link.x, link.y - 7.0f, 18.0f);
				}
			}

			// ----- The Heat Arms, as in Lava Reef: two of them shoot, then the hand comes, looks for you and slams shut -----

			const float HAND_UP = 34.0f;				// Above the ground
			const float HAND_DEEP = 130.0f;				// Below it: nothing can be seen any more
			const float ARM_DEEP = 96.0f;
			const int ARM_JOINTS = 6;

			// Each joint hangs on the one below, and is a bit later than that one. The head is the last one
			Vec2f getArmJoint(int which, int joint)
			{
				const HeatArm& arm = gFight.mArms[which];
				Vec2f place((which == 0) ? (gLeft + 40.0f) : (gRight - 40.0f), getGround(getMiddle()) + 34.0f + (1.0f - arm.mRise) * ARM_DEEP);
				for (int k = 1; k <= joint; ++k)
				{
					const int time = (gFight.mAge + ((which == 0) ? 0 : 16) + 256 - k * 4) & 63;
					const float angle = (float)(((time < 32) ? time : (64 - time)) - 16) * 0.02454f;
					const float distance = (k == ARM_JOINTS) ? 24.0f : 16.0f;
					place += Vec2f(std::sin(angle) * distance, -std::cos(angle) * distance);
				}
				return place;
			}

			void updateHeatArms(bool isUp)
			{
				for (int which = 0; which < 2; ++which)
				{
					HeatArm& arm = gFight.mArms[which];
					arm.mFlash = std::max(arm.mFlash - 1, 0);
					if (arm.mHits <= 0)
						continue;
					arm.mRise = clamp(arm.mRise + (isUp ? 2.0f : -2.0f) / ARM_DEEP, 0.0f, 1.0f);
					if (arm.mRise <= 0.3f)
						continue;
					const Vec2f head = getArmJoint(which, ARM_JOINTS);
					const float ahead = (which == 0) ? 1.0f : -1.0f;
					const int since = gFight.mTicks - ((which == 0) ? 127 : 223);
					if (isUp && since >= 0 && since % 20 == 0 && since < 60)
					{
						// Three shots, each one a bit further
						playSound(0x98);
						add(Thing::What::BULLET, head + Vec2f(8.0f * ahead, 0.0f), Vec2f(2.0f * ahead, 3.0f - (float)(since / 20)));
					}
					if (arm.mFlash > 0 || !isAlive() || !isNear(head, 20.0f, 26.0f))
						continue;
					if (!madeboss::isCharacterAttacking())
					{
						madeboss::hurtBy(head.x);
						continue;
					}
					arm.mFlash = 32;
					playSound(0x6e);
					madeboss::bounceCharacter(head);
					if (--arm.mHits > 0)
						continue;
					playSound(0xb4);
					for (int k = 2; k <= ARM_JOINTS; ++k)
					{
						const Vec2f place = getArmJoint(which, k);
						robotnikraid::spawnExplosion(roundToInt(place.x), roundToInt(place.y));
					}
				}
			}

			bool hasArms()  { return gFight.mArms[0].mHits > 0 || gFight.mArms[1].mHits > 0; }

			void updateHeat(Body& body)
			{
				Fight& fight = gFight;
				const float ground = getGround(getMiddle());
				const float up = ground - HAND_UP;
				const float away = getCharacter().x - body.mPosition.x;
				const auto follow = [&](float speed)
				{
					if (fight.mTicks % 16 == 1)
						body.mSpeed.x = (std::fabs(away) <= 8.0f) ? 0.0f : (away > 0.0f) ? speed : -speed;
					body.mPosition.x = clamp(body.mPosition.x + body.mSpeed.x, gLeft + 44.0f, gRight - 44.0f);
				};
				body.mFacingRight = false;
				updateHeatArms(fight.mMove == Move::ARMS_SHOOT);
				switch (fight.mMove)
				{
					case Move::START:
						body.mPosition = Vec2f(getMiddle(), ground + HAND_DEEP);
						begin(Move::ARMS_SHOOT);
						break;

					case Move::ARMS_SHOOT:
						if (fight.mTicks == 1)
							playSound(0x95);
						if (fight.mTicks >= 351 || !hasArms())
							begin(Move::ARMS_SINK);
						break;

					case Move::ARMS_SINK:
						if (fight.mTicks < (hasArms() ? 79 : 31))
							break;
						playSound(0x95);
						begin(Move::HAND_RISES);
						break;

					case Move::HAND_RISES:
						follow(2.0f);
						body.mPosition.y -= 4.0f;
						if (fight.mAge % 3 == 0)
							addChips(Vec2f(body.mPosition.x, ground), 1, 4.0f);
						if (body.mPosition.y > up)
							break;
						body.mPosition.y = up;
						begin(Move::HAND_FOLLOWS);
						break;

					case Move::HAND_FOLLOWS:
						follow(body.mIsAngry ? 2.75f : 2.0f);
						body.mPosition.y = up + std::sin((float)fight.mAge * 0.196f) * SWAYS;
						if (fight.mTicks >= (body.mIsAngry ? 128 : 191))
							begin(Move::HAND_STOPS);
						break;

					case Move::HAND_STOPS:
						if (fight.mTicks >= 31)
							begin(Move::HAND_CLOSES);
						break;

					case Move::HAND_CLOSES:
						body.mPosition.y += 4.0f;
						if (fight.mTicks < 4)
							break;
						shake();
						playSound(0x9b);
						begin(Move::HAND_IS_SHUT);
						break;

					case Move::HAND_IS_SHUT:
						if (fight.mTicks < 95)
							break;
						playSound(0x95);
						begin(Move::HAND_LEAVES);
						break;

					default:
						body.mPosition.y = std::min(body.mPosition.y + 4.0f, ground + HAND_DEEP);
						if (fight.mTicks < 48)
							break;
						begin(hasArms() ? Move::ARMS_SHOOT : Move::ARMS_SINK);
						break;
				}
			}

			// The same noise each time
			float getNoise(int x, int y)
			{
				uint32 value = (uint32)x * 374761393u + (uint32)y * 668265263u;
				value = (value ^ (value >> 13)) * 1274126177u;
				return (float)((value ^ (value >> 16)) & 0xff) / 255.0f;
			}

			uint32 getTowerPixel(int x, int y)
			{
				static const uint32 BLACK = toPixel(0, 0, 0), NIGHT = toPixel(0, 0, 36), NAVY = toPixel(36, 36, 73), STEEL = toPixel(73, 73, 109), GRAY = toPixel(109, 109, 146);
				static const uint32 LIGHT = toPixel(146, 182, 219), WHITE = toPixel(219, 255, 255), RUST = toPixel(109, 36, 0), ORANGE = toPixel(219, 73, 0), YELLOW = toPixel(255, 182, 0);
				if (x == 75 || y == 0 || y == 13)
					return BLACK;
				if (y < 14)
				{
					// The edge at the top
					if (x == 0)
						return BLACK;
					if (y < 3)
						return (y == 1) ? WHITE : LIGHT;
					if (y < 9)
					{
						const int stripe = (x - 9 + y + 16) % 16;
						return (stripe < 7) ? YELLOW : (stripe == 7 || stripe == 15) ? BLACK : RUST;
					}
					return (y == 9) ? BLACK : (y == 10) ? GRAY : (y == 11) ? STEEL : NAVY;
				}
				if (x < 34)
				{
					if (x == 31 || (y == 16 && x < 31))
						return BLACK;
					if (x > 31 || y < 16)
						return (x == 32 || y == 14) ? ORANGE : RUST;
					return ((y / 6) & 1) ? NIGHT : NAVY;
				}
				// Plates with rivets, and a pipe at the end
				const int across = x - 34, down = (y - 14) % 24;
				if (across == 0 || across == 32 || down == 23)
					return BLACK;
				if (across > 32)
				{
					const uint32 PIPE[8] = { LIGHT, GRAY, STEEL, NAVY, NAVY, STEEL, NAVY, BLACK };
					return PIPE[std::min(across - 33, 7)];
				}
				for (int k = 0; k < 4; ++k)
				{
					const int dx = across - ((k & 1) ? 27 : 4), dy = down - ((k & 2) ? 18 : 4);
					if (dx * dx + dy * dy <= 1)
						return (dx <= 0 && dy <= 0) ? WHITE : LIGHT;
					if (dx * dx + dy * dy <= 4 && dx >= 0 && dy >= 0)
						return NAVY;
				}
				return (down == 0 || across < 3) ? LIGHT : (down == 22) ? NAVY : (across < 16) ? GRAY : (across < 26) ? STEEL : NAVY;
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

					case TOWER:
						// The balls come out on the left
						bitmap.create(76, 86, 0);
						for (int y = 0; y < 86; ++y)
						{
							for (int x = 0; x < 76; ++x)
								bitmap.setPixel(x, y, getTowerPixel(x, y));
						}
						origin = Vec2i(0, 0);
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
				if (set == LOG)
					romSprite.mPaletteLine2 = art.mPalette;		// It has the trees' colors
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

			// The small ones and the big one have the same drills
			void drawDrill(int line, float x, float y, int turn, uint16 queue)
			{
				static const uint8 PARTS[8] = { DRILL_DOWN, DRILL_DOWN_LEFT, DRILL_DOWN, DRILL_DOWN_LEFT, DRILL_UP, DRILL_UP_RIGHT, DRILL_UP, DRILL_UP_RIGHT };
				drawPart(PARTS[line] + turn, x, y, queue, line == 3 || line == 5);
			}

			void drawThings()
			{
				for (const Thing& thing : gThings)
				{
					const float x = thing.mPosition.x, y = thing.mPosition.y;
					switch (thing.mWhat)
					{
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

						case Thing::What::DRILL:
							drawDrill(thing.mState, x, y, ((thing.mAge / 2) % 3), QUEUE_FRONT);
							break;

						case Thing::What::LINK:
							drawPart(DRILL_LINK, x, y, QUEUE_FLOOR + 2);
							break;

						case Thing::What::CLOUD:
							if (thing.mWait == 0 && thing.mAge > 0)
								drawPart(CLOUD + std::max(getCloudPicture(thing.mState & 3, thing.mAge), 0), x, y, QUEUE_FRONT + 1, (thing.mSpeed.x > 0.0f) == ((thing.mState & 4) != 0));
							break;

						case Thing::What::PLATFORM:
							drawPart(PLATFORM, x, y, QUEUE_BACK, thing.mState != 0);
							break;

						case Thing::What::BOMB:
						{
							const int step = (thing.mAge < 130) ? 8 : 3;
							drawPart(CHARGE + ((thing.mAge >= 100) ? (thing.mAge / step) & 1 : 0), x, y, QUEUE_FRONT);
							break;
						}

						case Thing::What::SPLASH:
						{
							if (thing.mWait > 0)
								break;
							const int picture = (thing.mAge < 4) ? 0 : (thing.mAge < 8) ? 1 : (thing.mAge < SPLASH_LASTS) ? 2 : (thing.mAge < SPLASH_LASTS + 6) ? 3 : 4;
							drawPart(((thing.mAge & 1) ? SPLASH_THIN : SPLASH) + picture, x, y - 28.0f, QUEUE_FRONT, false, Color::WHITE, 0.0f, Vec2f(1.25f, 1.7f));
							break;
						}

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

						case Thing::What::LOG:
							drawKey(gKeys[LOG][(thing.mAge / 2) & 7], x, y, QUEUE_FRONT, false, Color::WHITE, 0.0f, Vec2f(1.0f, 1.0f));
							break;

						case Thing::What::HEAD:
							if (thing.mAge & 1)
								drawPart(JET, x, y + 14.0f, QUEUE_FRONT, false);
							drawPart(LONELY_HEAD + std::min((thing.mAge % 23) / 3, 4), x, y, QUEUE_FRONT + 1, false);
							break;

						case Thing::What::IRON_BALL:
							drawPart(IRON_BALL, x, y, QUEUE_FRONT + 1, false, Color::WHITE, thing.mAngle);
							break;

						case Thing::What::SHARD:
							if (thing.mAge < 60 || (thing.mAge & 2))
								drawPart((thing.mState < 4) ? SHARD : SHARD_SMALL, x, y, QUEUE_FRONT + 1, (thing.mState & 1) != 0, Color::WHITE, (float)thing.mAge * 0.2f);
							break;

						case Thing::What::BULLET:
							drawPart(HEAT_BULLET, x, y, QUEUE_OVER, false);
							break;

					}
				}
			}
		}


		bool isOfCrew(Kind kind)  { return kind == Kind::GUARDIAN || kind == Kind::ICEDUS; }
		void setVariant(int roll)  { bosscrew::setVariant(roll); }

		const char* getName(Kind kind)
		{
			if (isOfCrew(kind))
				return bosscrew::getName(kind);
			if (kind == Kind::CIRCUS)
				return "WAWARIO'S FLYING CIRCUS";
			static const char* const NAMES[NUM_KINDS] = { "EGG DRILLER", "EGG FREEZER", "EGG GEYSER", "EGG THUNDER", "BIG ARMS", "EGG FORTRESS", "HEY HO, THE LUMBERJACK", "THE DEATH BALL", "THE HEAT ARMS" };
			return NAMES[(int)kind];
		}

		bool hasPilot(Kind kind)  { return kind != Kind::LUMBERJACK && kind < Kind::HEAT; }

		int getMostHits(Kind kind, int level)
		{
			// As many as in their own zones, and the Heat Arms' heads take some, too
			switch (kind)
			{
				case Kind::LUMBERJACK:	return std::min(6 + level, 9);
				case Kind::HEAT:		return std::min(6 + level / 2, 8);
				case Kind::GUARDIAN:	return std::min(5 + level / 2, 7);
				case Kind::ICEDUS:		return std::min(6 + level, 9);
				default:				return std::min(8 + level, 12);
			}
		}

		const char* getGreeting(Kind kind)
		{
			if (isOfCrew(kind))
				return "";
			if (kind == Kind::CIRCUS)
				return "WELCOME TO MY CIRCUS! TICKETS COST ALL YOUR RINGS!";
			static const char* const LINES[NUM_KINDS] = { "The DRILL is back! Watch your head! And your feet!", "Did you bring a SCARF, rodent?", "Can't JUMP this high, can you? HOHOHO!", "You'll find me VERY attractive! HOHOHO!", "BIG ARMS! All the better to GRAB you!", "HOP ON something! The floor is LAVA!", "", "Mind the DOOR! My DEATH BALLS need to go for a ROLL!", "" };
			return LINES[(int)kind];
		}

		const char* getAngryLine(Kind kind)
		{
			if (isOfCrew(kind))
				return "";
			if (kind == Kind::CIRCUS)
				return "AND NOW WITHOUT A NET! THERE NEVER WAS ONE!";
			static const char* const LINES[NUM_KINDS] = { "I'll drill a hole right through YOU!", "ABSOLUTE ZERO! That's your SCORE!", "Turn up the PRESSURE!", "HIGH VOLTAGE! No more mister nice egg!", "Now I'm getting HANDS-ON!", "Turn up the HEAT!", "", "TWO of them! Let's see you jump THAT!", "" };
			return LINES[(int)kind];
		}

		const char* getOtherLine(Kind kind, int line)
		{
			static const char* const CIRCUS[9] = { "MY SUSPENSION!", "HEY! THAT'S NOT IN THE SHOW!", "NO TOUCHING THE ACROBAT!", "I JUST WAXED THAT!", "WAAA! THE BIKE BIT ME!", "BOOING COSTS EXTRA!",
												   "WAHAHA! AND THE CROWD GOES WILD!", "WAAA! WHO'S DRIVING?!", "THE SHOW MUST... GO... WAAAAAA!" };
			return (kind == Kind::CIRCUS && line >= 0 && line < 9) ? CIRCUS[line] : nullptr;
		}

		bool playSong(Kind kind)
		{
			if (kind != Kind::CIRCUS && kind != Kind::ARMS)
				return false;
			const uint64 key = (kind == Kind::ARMS) ? AudioOut::instance().prepareBigArmsMusic() : AudioOut::instance().prepareWawarioMiniBossMusic();
			if (key == 0)
				return false;
			AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
			musiclock::onStop(0);
			AudioOut::instance().playAudioDirect(key, AudioOut::SoundRegType::MUSIC, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
			musiclock::gLast = key;
			return true;
		}

		void prepare(Kind kind)
		{
			gKind = kind;
			if (kind == Kind::CIRCUS)
			{
				circusboss::prepare();
				return;
			}
			if (isOfCrew(kind))
			{
				bosscrew::prepare(kind);
				return;
			}
			prepareSet((int)kind);
			prepareSet(PILOT);
			if (kind == Kind::FORTRESS)
			{
				prepareSet(RAFT);
				prepareLava();
			}
			if (kind == Kind::LUMBERJACK)
				prepareSet(LOG);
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
			if (kind == Kind::CIRCUS)
				circusboss::begin(left, right);
			if (isOfCrew(kind))
				bosscrew::begin(kind, left, right);
			gFight.mSide = (roll() < 0.5f) ? 1.0f : -1.0f;
		}

		void clear()
		{
			if (gFrozen > 0)
			{
				gFrozen = 0;
				emu().writeMemory8(0xffffb02e, 0);
			}
			letGo();
			circusboss::clear();
			bosscrew::clear();
			gThings.clear();
			removeRafts();
			removeLinks();
			gFight = Fight();
		}

		void updateEntrance(Body& body)
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::updateEntrance(body);
				return;
			}
			if (isOfCrew(gKind))
			{
				bosscrew::updateEntrance(body);
				return;
			}
			++gFight.mAge;
			gFight.mArena = saturate((float)(gFight.mAge - 40) / 80.0f);
			if (gFight.mAge == 42)
				playSound((gKind == Kind::FREEZER) ? 0x7f : 0x52);
			setArms(body);
			const float ground = getGround(getMiddle());
			const float comes = saturate((float)gFight.mAge / 115.0f);
			const float eased = comes * (2.0f - comes);
			switch (gKind)
			{
				case Kind::LUMBERJACK:
					// A tree has to be there first
					gFight.mTree = gFight.mArena * (float)TREE_PIECES;
					if (gFight.mAge > 40 && gFight.mTree < (float)TREE_PIECES && gFight.mAge % 5 == 0)
						addChips(Vec2f(gRight - 22.0f, ground), 1, 3.0f);
					body.mFacingRight = false;
					body.mPosition = Vec2f(gRight - 64.0f, ground - TREE_HOME - (1.0f - eased) * 140.0f + std::sin((float)gFight.mAge * 0.196f) * SWAYS);
					break;

				case Kind::BALLS:
					// He lands on it
					gFight.mTower = std::max(gFight.mTower, gFight.mArena * TOWER_HIGH);
					body.mFacingRight = false;
					body.mPosition = Vec2f(gRight - 44.0f, ground - TOWER_HIGH - 10.0f - (1.0f - eased) * 170.0f);
					gFight.mAim = Vec2f(getTowerX(body), ground - TOWER_HIGH - 2.0f);
					gFight.mFrom = body.mPosition;
					updateTower();
					break;

				case Kind::HEAT:
					body.mPosition = Vec2f(getMiddle(), ground + HAND_DEEP);
					if (gFight.mAge % 6 == 0 && gFight.mAge > 30)
						addChips(Vec2f((gFight.mAge % 12 == 0) ? (gLeft + 40.0f) : (gRight - 40.0f), ground), 1, 2.5f);
					break;

				default:
					break;
			}
			if (gKind == Kind::FORTRESS)
			{
				gFight.mArena = saturate((float)(gFight.mAge - 30) / 110.0f);		// Slowly, there has to be time to get up on something
				updateLava(nullptr);
			}
			updateThings();
		}

		void update(Body& body)
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::update(body);
				return;
			}
			if (isOfCrew(gKind))
			{
				bosscrew::update(body);
				return;
			}
			++gFight.mAge;
			++gFight.mTicks;
			gFight.mArena = 1.0f;
			updateFrozen();
			switch (gKind)
			{
				case Kind::DRILLER:		updateDriller(body);	break;
				case Kind::FREEZER:		updateFreezer(body);	break;
				case Kind::GEYSER:		updateGeyser(body);		break;
				case Kind::THUNDER:		updateThunder(body);	break;
				case Kind::ARMS:		updateArms(body);		break;
				case Kind::LUMBERJACK:	updateLumberjack(body);	break;
				case Kind::BALLS:		updateBalls(body);		break;
				case Kind::HEAT:		updateHeat(body);		break;
				default:
					updateLava(&body);
					updateFortress(body);
					break;
			}
			updateThings();
		}

		void updateRest()
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::updateRest();
				return;
			}
			if (isOfCrew(gKind))
			{
				bosscrew::updateRest();
				return;
			}
			++gFight.mAge;
			gFight.mArena = std::max(gFight.mArena - 0.012f, 0.0f);
			gFight.mTree = std::max(gFight.mTree - 0.05f, 0.0f);
			gFight.mTower = std::max(gFight.mTower - 1.0f, 0.0f);
			for (HeatArm& arm : gFight.mArms)
				arm.mRise = std::max(arm.mRise - 2.0f / ARM_DEEP, 0.0f);
			if (gKind == Kind::FORTRESS)
			{
				gFight.mFlow = 0.0f;
				gFight.mTilt *= 0.95f;
				updateLava(nullptr);
			}
			updateThings();
		}

		Touch getTouch(const Body& body)
		{
			if (gKind == Kind::CIRCUS)
				return circusboss::getTouch(body);
			if (isOfCrew(gKind))
				return bosscrew::getTouch(body);
			const Vec2f character = getCharacter();
			const Vec2f way = character - body.mPosition;
			const Move move = gFight.mMove;
			const auto isIn = [&way](float x, float y, float width, float height)  { return std::fabs(way.x - x) < width + 8.0f && std::fabs(way.y - y) < height + 13.0f; };
			const float front = body.mFacingRight ? 1.0f : -1.0f;
			switch (gKind)
			{
				case Kind::DRILLER:
				{
					if (move == Move::HIDES || move == Move::SCOUTS || body.mPosition.y > getGround(body.mPosition.x) + 6.0f)
						return Touch::NONE;
					if (move != Move::FOLLOWS)
						break;
					const DrillLine& line = DRILL_LINES[gFight.mLineType[gFight.mCount]];
					if (isIn((line.mShaft.x + line.mDrill.x) * -front, line.mShaft.y + line.mDrill.y, 6.0f, 6.0f))
						return Touch::DANGER;
					break;
				}

				case Kind::FREEZER:
					if (!gFight.mIsBroken && move != Move::START && isIn(0.0f, PLATFORM_AT + gFight.mReach + 12.0f, 12.0f, 3.0f) && way.y > PLATFORM_AT + gFight.mReach + 8.0f)
						return Touch::DANGER;			// The spikes under the platform
					break;

				case Kind::GEYSER:
					if (gFight.mIsCaught)
						return Touch::NONE;
					if ((move == Move::DIPS || move == Move::LIFTS || move == Move::TWISTER) && isIn(0.0f, 38.0f, 16.0f, 4.0f) && way.y > 26.0f)
						return Touch::DANGER;			// The propeller, at full speed
					break;

				case Kind::THUNDER:
					for (int k = 0; k < 4; ++k)
					{
						// While they stand still, two are in front and behind
						const Vec2f bulb = getBulb(body, k);
						const bool turns = (move == Move::CHARGES || move == Move::BOLTS || move == Move::COOLS);
						if ((turns || std::fabs(bulb.x - body.mPosition.x) > 40.0f) && isNear(bulb, 14.0f, 19.0f))
							return Touch::DANGER;
					}
					break;

				case Kind::ARMS:
					if (gFight.mIsHolding || move == Move::HIDES || move == Move::SLAMS || move == Move::LETS_GO)
						return Touch::NONE;
					if (way.y < -48.0f && isIn(front * -4.0f, -54.0f, 24.0f, 4.0f))
						return Touch::DANGER;			// The spikes on the helmet
					return isIn(front * -10.0f, -14.0f, 26.0f, 26.0f) ? Touch::WEAK : Touch::NONE;

				case Kind::LUMBERJACK:
					return isIn(0.0f, 0.0f, 24.0f, 22.0f) ? Touch::WEAK : Touch::NONE;

				case Kind::BALLS:
					if (move == Move::START)
						return Touch::NONE;
					break;

				case Kind::HEAT:
					// Open, there's nothing to hit
					if (move == Move::HAND_CLOSES)
						return isIn(0.0f, 0.0f, 26.0f, 24.0f) ? Touch::DANGER : Touch::NONE;
					return (move == Move::HAND_IS_SHUT && isIn(0.0f, 0.0f, 22.0f, 18.0f)) ? Touch::WEAK : Touch::NONE;

				default:
					// All iron and spikes: only his own mines can hurt it
					return (move != Move::SUNK && isIn(0.0f, -4.0f, 32.0f, 30.0f)) ? Touch::DANGER : Touch::NONE;
			}
			return isIn(0.0f, 0.0f, 27.0f, 22.0f) ? Touch::WEAK : Touch::NONE;
		}

		void onHit(Body&)
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::onHit();
				return;
			}
			if (isOfCrew(gKind))
			{
				bosscrew::onHit();
				return;
			}
			// In the middle of an attack, he flies away
			if (gKind == Kind::ARMS && gFight.mMove == Move::SWOOPS)
				gFight.mCount = 8;
		}

		void onAngry()
		{
		}

		void onBeaten()
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::onBeaten();
				return;
			}
			if (isOfCrew(gKind))
			{
				bosscrew::onBeaten();
				return;
			}
			gFight.mIsOver = true;
			thaw();
			letGo();
			removeObject(gFight.mPlatform);
			removeLinks();
			gThings.clear();
			gFight.mOrbState = 0;
			gFight.mIsCaught = false;
			gFight.mMove = Move::REST;
		}

		void draw(const Body& body, int face, bool isWhite, float alpha)
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::draw(isWhite);
				return;
			}
			if (isOfCrew(gKind))
			{
				bosscrew::draw(isWhite);
				return;
			}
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
					if (move == Move::HIDES || move == Move::SCOUTS)
						break;
					const int turn = (fight.mAge / 3) % 3;
					const float ground = getGround(x);
					const auto layer = [&](float bottom, uint16 queue)  { return (y + bottom > ground + 2.0f) ? (uint16)(QUEUE_BURIED + (queue - QUEUE_FLOOR)) : queue; };
					const int which = (move == Move::FOLLOWS) ? fight.mLineType[fight.mCount] : 0;
					const DrillLine& line = DRILL_LINES[which];
					const Vec2f shaft(x + line.mShaft.x * side, y + line.mShaft.y);
					const bool isDiagonal = (line.mWay.x != 0.0f);
					drawDrill(which, shaft.x + line.mDrill.x * side, shaft.y + line.mDrill.y, turn, layer(line.mShaft.y + line.mDrill.y + 12.0f, QUEUE_BACK));
					drawPart(isDiagonal ? SHAFT_DIAGONAL : (line.mWay.y > 0.0f) ? SHAFT_DOWN : SHAFT_UP, shaft.x, shaft.y, layer(line.mShaft.y + 20.0f, QUEUE_BACK), flip, color);
					if (y + 26.0f < ground)
						drawPilot(-6.0f, 4.0f);
					drawPart(DRILLER_BODY, x, y, layer(26.0f, QUEUE_BODY), flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::FREEZER:
					if (!fight.mIsBroken && move != Move::START && !fight.mIsOver)
					{
						drawPart(PLATFORM, x, y + PLATFORM_AT + fight.mReach, QUEUE_FLOOR + 4, flip, color);
						drawPart(POLE, x, y + 24.0f + std::max(fight.mReach, 0.0f) * 0.5f, QUEUE_FLOOR + 5, flip, color);
					}
					drawPart(NOZZLE, x, y + 28.0f, QUEUE_BACK, flip, color);
					drawPilot(0.0f, 0.0f);
					drawPart(FREEZER_BODY, x, y, QUEUE_BODY, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					drawPart(fight.mIsBroken ? TANK_BROKEN : TANK, x + 24.0f * side, y + 7.0f, QUEUE_FRONT, flip, color);
					break;

				case Kind::GEYSER:
				{
					static const int TURNS[4] = { 0, 1, 2, 1 };
					const bool turns = (move == Move::DIPS || move == Move::LIFTS || move == Move::TWISTER);
					drawPart(PROPELLER + (turns ? TURNS[(fight.mAge / 2) % 4] : 0), x, y + 38.0f, QUEUE_BACK, flip, color);
					if ((move == Move::LIFTS || move == Move::TWISTER) && !fight.mIsOver)
					{
						const float ground = getGround(x);
						drawWater(x + std::sin((float)fight.mAge * 0.3f) * 3.0f, y + 46.0f, ground, 0.85f, 1.0f, QUEUE_FRONT);
						drawPart(FOAM + (fight.mAge / 4) % 3, x, ground - 8.0f, QUEUE_FRONT, false, Color(1.0f, 1.0f, 1.0f, 0.9f));
					}
					// The next bomb is already there
					if (move == Move::PATROL && fight.mCount < 8 && !fight.mIsOver)
						drawPart(CHARGE, x - 32.0f * side, y + 12.0f, QUEUE_BACK, flip, color);
					drawPilot(0.0f, 12.0f);
					drawPart(GUN, x, y, QUEUE_FRONT, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::THUNDER:
				{
					if (fight.mOrbState == 0)
						drawPart(ORB, x, y + 20.0f, QUEUE_HEAD - 1, flip, color);
					drawPilot(0.0f, -8.0f);
					drawPart(THUNDER_BODY, x, y, QUEUE_BODY, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					if (fight.mIsOver)
						break;
					const bool turns = (move == Move::CHARGES || move == Move::BOLTS || move == Move::COOLS);
					for (int k = 0; k < 4; ++k)
					{
						const Vec2f bulb = getBulb(body, k);
						const uint16 queue = (std::sin(getBulbAngle(k)) >= 0.0f) ? (QUEUE_FRONT + 1) : (QUEUE_BACK - 2);
						drawPart(BULB + (turns ? (fight.mAge / 3) % 3 : 0), bulb.x, bulb.y, queue, false, color);
						if (move == Move::BOLTS)
							drawPart(LIGHTNING + ((fight.mAge / 2 + k) & 1), bulb.x, bulb.y + 72.0f, queue, (fight.mAge & 4) != 0);
					}
					if (move == Move::BOLTS)
					{
						for (int k = 0; k < 2; ++k)
							drawPart(LIGHTNING + ((fight.mAge / 2 + k) & 1), x + ((k == 0) ? -12.0f : 12.0f), y + 72.0f, QUEUE_FRONT + 2, (fight.mAge & 2) != 0);
					}
					break;
				}

				case Kind::ARMS:
				{
					// Behind the edge of the ground, only the upper half can be seen
					const bool isBuried = (y + 26.0f > getGround(getMiddle()));
					const auto layer = [&](int queue)  { return (uint16)(isBuried ? (queue - QUEUE_FLOOR + QUEUE_BURIED + 16) : queue); };
					for (int k = 1; k >= 0; --k)
					{
						const Fist& fist = fight.mFists[k];
						const int queue = (k == 0) ? (QUEUE_FRONT + 1) : (QUEUE_BACK - 4);
						const float back = fist.mFacingRight ? -1.0f : 1.0f;
						const Vec2f shoulder(x + ((k == 0) ? 24.0f : 14.0f) * side, y - ((k == 0) ? 6.0f : 14.0f));
						const Vec2f elbow = fist.mArm + Vec2f(14.0f * back, -2.0f);
						const Vec2f joint = shoulder + (elbow - shoulder) * 0.5f;
						drawPart(JOINT, joint.x, joint.y, layer(queue), fist.mFacingRight, color);
						drawPart(FOREARM, fist.mArm.x, fist.mArm.y, layer(queue + 1), fist.mFacingRight, (k == 0) ? color : Color(0.62f, 0.62f, 0.72f, alpha));
						// It opens and closes
						static const uint8 HANDS[5] = { 0, 1, 2, 1, 0 };
						const int hand = HANDS[(fight.mAge / 8) % 5];
						drawPart((k == 0) ? (fight.mIsHolding ? (int)FIST_HOLDS : FIST + hand) : (fight.mIsHolding ? (int)FIST_BACK_HOLDS : FIST_BACK + hand), fist.mPosition.x, fist.mPosition.y, layer(queue + 2), fist.mFacingRight, color);
					}
					// As in Launch Base: he sits in the Egg Mobile, and the armor goes around it
					if ((fight.mAge & 1) != 0 && !fight.mIsOver)
						drawPart(EXHAUST, x + 56.0f * side, y - 20.0f, layer(QUEUE_BACK), flip, color);
					drawPart(ARMS_INSIDE, x, y - 24.0f, layer(QUEUE_BACK), flip, color);
					drawKey(gKeys[PILOT][1 + face], x, y - 28.0f, layer(QUEUE_HEAD - 1), flip, color, 0.0f, Vec2f(1.0f, 1.0f));
					drawKey(isWhite ? gWhites[PILOT] : gKeys[PILOT][0], x, y, layer(QUEUE_HEAD), flip, color, 0.0f, Vec2f(1.0f, 1.0f));
					drawPart(ARMS_BODY, x + 12.0f * side, y - 20.0f, layer(QUEUE_BODY), flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::LUMBERJACK:
				{
					static const Step BREATH[] = { { 0, 11 }, { 1, 5 }, { 2, 5 }, { 3, 11 }, { 2, 5 }, { 1, 5 } };
					// Where the two jets are, at each pose
					static const Vec2f JETS[22] = { Vec2f(11, 1), Vec2f(11, 1), Vec2f(11, 1), Vec2f(11, 1), Vec2f(-8, -1), Vec2f(-24, -17), Vec2f(-8, -1), Vec2f(-8, -1), Vec2f(-17, -10), Vec2f(-8, -1), Vec2f(-17, -10),
						Vec2f(-8, 11), Vec2f(-8, 11), Vec2f(-8, 11), Vec2f(-8, 11), Vec2f(-8, 11), Vec2f(-8, -1), Vec2f(-16, -9), Vec2f(-17, -10), Vec2f(-8, 11), Vec2f(12, 6), Vec2f(11, 1) };
					int pose = getStepPart(BREATH, fight.mAge % 42);
					switch (move)
					{
						case Move::CUTS:			pose = getStepPart(CUT, fight.mTicks * (body.mIsAngry ? 4 : 3) / 3);	break;
						case Move::LOWERS:			pose = 4;										break;
						case Move::WINDS:			pose = getStepPart(WIND_UP, fight.mTicks);		break;
						case Move::DIVES:			pose = getStepPart(LEAP, fight.mTicks);			break;
						case Move::BOUNCES:
						case Move::SWEEPS:			pose = 6;										break;
						case Move::LOSES_HEAD:		pose = getStepPart(LOST_HEAD, fight.mTicks);	break;
						case Move::WAITS_FOR_HEAD:	pose = 21;										break;
						case Move::REST:			pose = 4;										break;
						default:					break;
					}
					if ((fight.mAge & 1) != 0 && move != Move::DIVES && move != Move::BOUNCES && move != Move::REST)
					{
						const float down = (pose == 5) ? 18.0f : 28.0f;
						drawPart((pose == 5) ? JET_SLANTED : JET, x + JETS[pose].x, y + down, QUEUE_BACK, false, color);
						drawPart((pose == 5) ? JET_SLANTED : JET, x + JETS[pose].y, y + down, QUEUE_BACK, false, color);
					}
					drawPart(pose, x, y, QUEUE_BODY, flip, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::BALLS:
				{
					for (int k = 0; k < 3 && !fight.mIsOver; ++k)
					{
						static const float PLACES[3] = { -24.0f, 24.0f, 0.0f };
						drawPart(SCREW + k, x + PLACES[k], y + 56.0f, QUEUE_BURIED, false, color);
					}
					drawPilot(0.0f, -8.0f);
					drawPart(BALLS_BODY, x, y, QUEUE_BODY, false, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
					break;
				}

				case Kind::HEAT:
				{
					int hand = 0;
					switch (move)
					{
						case Move::HAND_RISES:		hand = getStepPart(HAND_OPENS, fight.mTicks);	break;
						case Move::HAND_FOLLOWS:
						case Move::HAND_STOPS:		hand = 1;										break;
						case Move::HAND_CLOSES:		hand = (fight.mTicks < 2) ? 3 : 4;				break;
						case Move::REST:
						case Move::HAND_IS_SHUT:	hand = 5;										break;
						case Move::HAND_LEAVES:		hand = getStepPart(HAND_OPENS, fight.mTicks);	break;
						default:					break;
					}
					if (hand > 0)
						drawPart(HAND + hand, x, y, QUEUE_BURIED + 8, false, color, 0.0f, Vec2f(1.0f, 1.0f), isWhite);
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

			if (gKind == Kind::THUNDER && fight.mOrbState != 0)
				drawPart(((move == Move::CHARGES || move == Move::BOLTS || move == Move::COOLS) && (fight.mAge & 4)) ? ORB_WHITE : ORB, fight.mOrb.x, fight.mOrb.y, QUEUE_FRONT - 1);
		}

		void drawArena()
		{
			if (gKind == Kind::CIRCUS)
			{
				circusboss::drawArena();
				return;
			}
			if (isOfCrew(gKind))
				return;
			const Fight& fight = gFight;
			const float there = fight.mArena;
			drawThings();
			if (gKind == Kind::LUMBERJACK)
			{
				// It's made of what he cuts off, and comes out of the ground
				const float ground = getGround(getMiddle());
				for (int k = 0; k < TREE_PIECES; ++k)
				{
					const float y = ground - fight.mTree * TREE_PIECE + 16.0f + (float)k * TREE_PIECE;
					if (y < ground + 16.0f)
						drawKey(gKeys[LOG][0], gRight - 22.0f, y, QUEUE_BURIED + k, false, Color::WHITE, 0.0f, Vec2f(1.0f, 1.0f));
				}
			}
			else if (gKind == Kind::BALLS && fight.mTower > 0.0f)
			{
				drawOwn(TOWER, fight.mAim.x, getGround(getMiddle()) - fight.mTower, QUEUE_BURIED + 4);
				if (!fight.mIsOver && fight.mMove != Move::START)
				{
					for (int k = FLAP_LINKS - 1; k >= 0; --k)
					{
						const Vec2f link = getFlapLink(k);
						drawPart(FLAP, link.x, link.y, QUEUE_BACK + 1);
					}
				}
			}
			else if (gKind == Kind::HEAT)
			{
				for (int which = 0; which < 2; ++which)
				{
					const HeatArm& arm = fight.mArms[which];
					if (arm.mRise <= 0.0f || arm.mHits <= 0)
						continue;
					for (int k = 0; k < ARM_JOINTS; ++k)
					{
						const Vec2f joint = getArmJoint(which, k);
						drawPart(HEAT_JOINT, joint.x, joint.y, QUEUE_BURIED + k);
					}
					const Vec2f head = getArmJoint(which, ARM_JOINTS);
					drawPart(HEAT_HEAD + (fight.mAge / 3) % 3, head.x, head.y, QUEUE_BURIED + ARM_JOINTS, which == 0, Color::WHITE, 0.0f, Vec2f(1.0f, 1.0f), arm.mFlash > 0 && (arm.mFlash & 2) != 0);
				}
			}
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
					if (fight.mFrom.y > 0.0f)
						drawOwn(CRACK, fight.mFrom.x, getGround(fight.mFrom.x) + 1.0f, QUEUE_FRONT);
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
				{
					// It's shallow, but there's enough of it for a whirlpool
					const int count = (int)std::ceil(width / 32.0f);
					for (int k = 0; k < count; ++k)
					{
						const float x = left + 16.0f + (float)k * 32.0f;
						drawPart(SURFACE + ((fight.mAge / 5) % 3), x, getGround(x) + 3.0f + (1.0f - there) * 14.0f, QUEUE_FRONT + 3, false, Color(1.0f, 1.0f, 1.0f, 0.62f * there));
					}
					break;
				}

				case Kind::THUNDER:
				case Kind::ARMS:
				case Kind::LUMBERJACK:
				case Kind::BALLS:
				case Kind::HEAT:
					break;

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
		}
	}
}

#endif
