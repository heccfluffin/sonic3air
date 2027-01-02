/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pranks from friends nearby (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSPranks.h"
#include "sonic3air/data/N3DSAmbush.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSRobotnikland.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSEmotes.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"

#include "sonic3air/ConfigurationImpl.h"
#include "sonic3air/Game.h"
#include "sonic3air/data/N3DSBossGuests.h"
#include "sonic3air/data/N3DSCharacterSwap.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSKnucklesShow.h"
#include "sonic3air/data/N3DSDropPranks.h"
#include "sonic3air/data/N3DSMischief.h"
#include "sonic3air/data/N3DSTitleCard.h"
#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/data/N3DSWawarioLand.h"
#include "sonic3air/data/N3DSWawarioRoad.h"
#include "sonic3air/data/N3DSTaxArt.h"
#include "sonic3air/data/N3DSWawarioTaxes.h"
#include "sonic3air/menu/N3DSBoxingShow.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSNorbert.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/ControlsIn.h"
#include "sonic3air/audio/AudioOut.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSMemory.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSUnlocks.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace pranks
	{
		namespace
		{
			using gearsounds::Sound;

			struct Info
			{
				const char* mName;
				const char* mDescription;
				const char* mNotice;		// "<name> ..."
				int mFrames;
			};
			void onHappened();
			bool isHunt(int prank);
			int getLength();
			bool tell(uint8 prank, friends::PrankResult result, uint64 to);

			const Info INFOS[friends::NUM_PRANKS] =
			{
				{ "SURPRISE BOX",	"looks like a gift. It isn't",			"",											0 },
				{ "CREAM PIE",		"splat, right onto the screen",			"threw a pie at you!",						420 },
				{ "TOPSY-TURVY",	"the world on its head, 5 seconds",		"turned your world on its head!",			360 },
				{ "SEASICK",		"everything sways for a while",			"sends you out to sea!",					540 },
				{ "SQUEAKY SHOES",	"every step squeaks, 25 seconds",		"swapped your shoes. Take a few steps!",	1500 },
				{ "CALL ROBOTNIK",	"and tell him where they are. Hehehe",	"told Robotnik where you are!",				1500 },
				{ "RAIN CLOUD",		"follows them, and only rains there. Then: ZAP!",	"sent you a little cloud!",			1500 },
				{ "FOOL'S GOLD",	"it rains rings! None are real",		"sends you a ring shower!",					660 },
				{ "SURPRISE TRIP",	"off to a special or bonus stage",		"booked you a trip! Dodge the ring!",		3600 },		// These two at most: usually it's over much sooner
				{ "BANISHMENT",		"nowhere, for a minute, if it hits",	"wants to BANISH you! Dodge the hole!",		3600 },
				{ "DISGUISE",		"nobody will know them, for a minute",	"brought you a perfect disguise!",			3600 },
				{ "FALSE ALARM",	"sirens, a warning... and nothing",		"",											420 },
				{ "STICKY VINES",	"they grab whoever stands around",		"planted something. Don't stand still!",	1500 },
				{ "BOUNCY EGGMAN",	"boing, boing, boing, for 25 seconds",	"sent Eggman. He's VERY happy today!",		1560 },
				{ "SPRING FEVER",	"springs pop out under their feet",		"hid a few springs. Mind your step!",		1200 },
				{ "1000 TONS",		"makes them flat. Very flat",			"dropped something. LOOK UP!",				900 },
				{ "SHRINK RAY",		"tiny for half a minute",				"thinks you're too tall!",					1860 },
				{ "TIMBER!",		"Hey Ho chops, and off they fly",		"hired a lumberjack. Here he comes!",		1500 },
				{ "STRIKE!",		"bowling. And guess who's the pin",		"goes bowling. You're the pin!",			1500 },
				{ "BIG HAND",		"grabs them from below, shakes, throws",	"lends you a hand. It's a BIG one!",	1500 },
				{ "SWITCHEROO",		"they're somebody else for a bit",		"",											2760 },
				{ "& KNUCKLES",		"many of him, then a fight",					"featured you with somebody: & Knuckles!",	knucklesshow::LONGEST },
				{ "BANANA PEELS",	"watch your step, it's slippery",		"had some bananas. Mind the peels!",		1260 },
				{ "BADNIK DROP",	"badniks with parachutes",				"sends you some badniks. By air mail!",		1700 },
				{ "MIXED BUTTONS",	"left is right, up is down. Sometimes",	"rewired your buttons!",					1380 },
				{ "FAKE CRASH",		"looks real, for four seconds",			"",											1500 },		// Usually over much sooner
				{ "HICCUPS",		"hic! Water helps",						"gave you the hiccups. HIC!",				1500 },
				{ "LIGHTS OUT",		"somebody's at the switch",				"turned the lights off. Find the switch!",	1500 },
				{ "BEE SWARM",		"they sting whoever stands around",		"kicked a beehive. RUN!",					1320 },
				{ "SCRIBBLES",		"a marker, all over the screen",		"found a marker. Hold still!",				1080 },
				{ "WAWARIO",		"nobody knows what he'll do. Nobody",	"sent you... wait. Who is THAT?!",			3300 },		// Usually over sooner
				{ "BOOT CAMP",		"a boot, a ring, and then it gets worse",	"sent him again. And he brought boots!",	3300 }
			};
			float gGameSpeed = 1.0f;			// Robotnik's remote control
			const int WARNING_FRAMES = 60;		// So the notice can be read before something happens to the picture

			struct Waiting
			{
				uint8 mPrank = 0;
				uint8 mJob = 0;
				std::string mFrom;
				uint64 mFromId = 0;
				int mFrames = 0;			// How long there was no chance for it
				bool mWasTold = false;		// ... and whoever sent it knows
				bool mIsBack = false;		// Something got in its way the first time
				bool mIsRobotniks = false;	// His own idea, nobody sent it
				int mTries = 0;				// How often something got in its way
			};
			const size_t MAX_WAITING = 16;
			const int MAX_TRIES = 6;
			std::vector<Waiting> gWaiting;

			// Wawario waits for a boss. That can take a while, and nothing else has to wait for it
			struct BossVisit
			{
				bool mActive = false;
				std::string mFrom;
				uint64 mFromId = 0;
				int mSeen = 0;			// How long the boss has been there
				uint32 mKind = 0;
				int mTries = 0;
				bool mWasTold = false;
				bool mIsRematch = false;	// Beaten in the first act, back for the second one's boss
				uint8 mZone = 0;
			};
			BossVisit gBossVisit;
			uint32 gBossDone = 0;		// In this act, the one he's done with
			uint16 gBossDoneIn = 0xffff;
			int gWait = 0;				// Frames until the next one may start
			int gCurrent = -1;			// The prank that's going on
			int gFrames = 0;
			bool gWasInAir = false;
			bool gPlaying = false;		// The act runs right now
			robotnikraid::Visitor gVisitor;
			std::string gFrom;
			uint64 gFromId = 0;
			bool gIsRobotniks = false;

			// Every 20 minutes in the acts, Robotnik has an idea of his own. What sends the player away isn't among them
			const int ROBOTNIK_FRAMES = 20 * 60 * 60;
			const int ROBOTNIK_SAVE_FRAMES = 60 * 60;
			const int ROBOTNIK_HEAD_START = 15 * 60 * 60;		// The first one doesn't take that long
			const char* const ROBOTNIK_FILE = "sdmc:/3ds/sonic3air/savedata/3ds_robotnik.txt";
			const char* const ROBOTNIK_NOTICES[friends::NUM_PRANKS] =
			{
				"A present! From ME! TOTALLY safe!",
				"I baked you a PIE! Hehehe!",
				"I turned your world UPSIDE DOWN!",
				"I rented a ship. YOU get seasick!",
				"I swapped your shoes. Take a few steps!",
				"I came to see you MYSELF!",
				"I made you a little cloud. It LIKES you!",
				"Rings from ME! Take them ALL! Hehehe!",
				nullptr,
				nullptr,
				"My own design: THE MUSTACHE!",
				"",
				"I did some gardening. DON'T stand still!",
				"BOING! It's ME! BOING! Hohoho!",
				"I hid a few springs. MIND YOUR STEP!",
				"I dropped something. LOOK UP!",
				"You were TOO TALL. I fixed it!",
				"I hired a lumberjack. HERE HE COMES!",
				"I'm going BOWLING. You're the PIN!",
				"Let ME lend you a hand. A BIG one!",
				"",
				"I told Knuckles you're after his EMERALD!",
				"I ate SEVEN bananas! Mind the peels!",
				"SPECIAL DELIVERY! No need to sign!",
				"I rewired your buttons. You're WELCOME!",
				"",
				"I scared you SO much, you got HICCUPS!",
				"I didn't pay the electricity bill! Hoho!",
				"BEES! Not even a badnik! Just BEES!",
				"I'm an ARTIST! Your screen is my CANVAS!",
				nullptr,			// Even Robotnik won't have anything to do with him
				nullptr
			};
			int gRobotnikFrames = -1;		// Not loaded yet
			int gRobotniksLast = -1;		// Never the same one twice in a row

			std::string getTipster()		// Who told him where the player is
			{
				return gIsRobotniks ? std::string("An Egg Robo") : gFrom;
			}

			// The cloud and its rain, or the rings; in the level
			struct Drop
			{
				float mX = 0.0f;
				float mY = 0.0f;
				float mSpeed = 0.0f;
				int mAge = 0;
				int mGone = 0;			// Frames since it hit something, 0 before that
			};
			std::vector<Drop> gDrops;
			int gStepWait = 0;

			// The ring or the hole that comes for the character: it drifts around, takes aim and dashes. Dodge that a few times, and it gives up
			enum class Hunt { DRIFT, AIM, DASH, CAUGHT };
			struct Hunter
			{
				Hunt mPhase = Hunt::DRIFT;
				int mTicks = 0;
				int mAge = 0;
				int mDashes = 0;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mAngle = 0.0f;
			};
			Hunter gHunter;
			const int FIRST_DRIFT = 230;
			const int NEXT_DRIFT = 90;
			const int AIM_FRAMES = 44;
			const int DASH_FRAMES = 40;
			const int CAUGHT_FRAMES = 46;
			const int MAX_DASHES = 4;

			// Somewhere else: the game as it was gets kept, and it goes on from there afterwards
			struct Away
			{
				bool mActive = false;
				bool mBanished = false;			// Otherwise in a special or bonus stage
				bool mLeft = false;				// Really there by now
				bool mComeBack = false;			// As soon as possible
				uint16 mZoneAct = 0;
				bool mWasInAir = false;
				Vec2i mSafePlace;
				int mFrames = 0;
				int mKind = 0;					// Where to: see BANISHMENTS
				bool mBonusStage = false;
				bool mFromExtra = false;		// Wawario got them in a bonus or special stage
				uint64 mSong = 0;				// The one that played there
				int mNoExitTicks = 0;			// Since START was pressed there
				float mGate = 0.0f;
				int mPlace = 0;					// ELSEWHERE: one of PLACES
				int mRefund = 0;				// For doing his taxes
				bool mWasWorking = false;		// And there
				std::vector<uint8> mState;
			};
			Away gAway;
			Vec2i gSafePlace;

			// Where Wawario kicks somebody when he's through with them
			struct Place { uint16 mZoneAct; const char* mName; };
			const Place PLACES[] = { { 0x0100, "HYDROCITY" }, { 0x0200, "MARBLE GARDEN" }, { 0x0300, "CARNIVAL NIGHT" }, { 0x0400, "FLYING BATTERY" }, { 0x0800, "SANDOPOLIS" }, { 0x0900, "LAVA REEF" },
										 { 0x0501, "ICE CAP" }, { 0x0600, "LAUNCH BASE" }, { 0x0701, "MUSHROOM HILL" }, { 0x0b00, "DEATH EGG" } };
			const int ELSEWHERE_FRAMES = 55 * 60;
			int gPlace = 0;
			void pickPlace();
			const int BANISH_FRAMES = 60 * 60;
			enum Banishment { HALLWAY = 0, CELL, COMPANY, ROBOTNIKLAND, NUM_BANISHMENTS, WAWARIO_LAND = NUM_BANISHMENTS, KICKED, TAXES, RING, ELSEWHERE };		// The last one isn't a banishment. It's an attraction
			std::unique_ptr<boxing::Show> gFight;			// RING

			// Somebody ran away from Wawario, into a bonus or special stage
			struct Extra
			{
				bool mActive = false;
				bool mStarted = false;
				bool mCaught = false;
				uint8 mPrank = friends::PRANK_WAWARIO;
				std::string mFrom;
				uint64 mFromId = 0;
				bool mIsRobotniks = false;
				int mTries = 0;
				int mTicks = 0;
				uint64 mSong = 0;
			};
			Extra gExtra;
			int gExtraTicks = 0;		// How long they've been in one
			int gSlow = 0;				// Coming back there, with some time to look around
			const int SLOW_TICKS = 130;
			const int CARNIVAL_NIGHT = 3;			// Of the Act Machine's themes
			float gCloudX = 0.0f;
			float gCloudY = 0.0f;
			int gSoundWait = 0;
			bool gGo = false;			// Caught: off it goes
			bool gHappened = false;		// It did what it's for. Until then, it starts again later if something gets in its way
			int gTries = 0;
			uint32 gRandom = 4711;
			const int RAIN_FRAMES = 60;			// The cloud leaves in the last second
			const int GOLD_FRAMES = 200;		// And no new rings in the last seconds

			enum Picture { CLOUD = 0, DROP, SPLASH, RING_1, RING_2, RING_3, RING_4, PUFF_1, PUFF_2, PUFF_3, NOTE, GLASSES, HOLE_1, HOLE_2, HOLE_3, HOLE_4, EXIT, GIANT_1, GIANT_LAST = GIANT_1 + 11, CLOUD_ANGRY, VINE, SPRING, SPRING_OUT, WEIGHT, CAMERA, POSTER, BOMB, BOMB_LIT, BANG, CAGE_FRONT, SIGHT, CLAW_OPEN, CLAW_OPEN_BACK, CLAW_SHUT, CLAW_SHUT_BACK, CHAIN, _NUM_PICTURES };
			uint64 gKeys[_NUM_PICTURES] = {};

			// The cloud's lightning
			struct Bolt
			{
				int mWait = 200;		// Until it gets ready
				int mCharge = 0;		// Frames until it strikes
				int mStrike = 0;		// Frames since that
				float mX = 0.0f, mTop = 0.0f, mBottom = 0.0f;
				float mShape[12] = {};
			};
			Bolt gBolt;
			const int CHARGE_FRAMES = 50;
			const int STRIKE_FRAMES = 16;
			int gShocked = 0;

			struct Vine
			{
				enum class Phase { AWAY, SPROUT, HOLD, SNAP };
				Phase mPhase = Phase::AWAY;
				int mTicks = 0;
				float mX = 0.0f, mY = 0.0f;			// Where it grows
				float mEndX = 0.0f, mEndY = 0.0f;
			};
			Vine gVine;

			struct Trap				// A spring or a weight
			{
				int mTicks = -1;	// -1: not there
				float mX = 0.0f, mY = 0.0f, mGround = 0.0f, mSpeed = 0.0f;
				int mUsed = 0;
			};
			Trap gTrap;
			int gTrapWait = 0;
			int gFlat = 0;			// Frames since the weight hit, 0 if it didn't
			bossguests::Guest gGuest;		// Hey Ho, the Death Ball machine or Heat Arms' hand
			uint32 gGuestSaid = 0;			// One bit for each kind of news
			const int FLAT_FRAMES = 110;
			int gSwapTo = -1;				// Who they are going to be
			int gSwapWait = 0;
			int gPoof = 0;					// Frames left of the smoke

			// Robotnik got a call, and does what the caller chose. Take pictures and put up signs with them, for example; or throw
			// bombs, which use the same as those signs
			Job gJob = Job::BOUNTY;
			// The golden Switcheroo: somebody paid for a certain character, from 0 to 2, or Norbert. -1 for the one that's a surprise
			int getGolden()
			{
				return (!gIsRobotniks && friends::isGolden((uint8)std::max(gCurrent, 0), (uint8)gJob)) ? ((int)gJob - (int)friends::GOLDEN_SONIC) : -1;
			}
			const int GOLDEN_FRAMES = 90 * 60;
			bool gNoAir = false;			// The false alarm is a countdown this time
			int getLength()		{ return (gCurrent == friends::PRANK_ALARM && gNoAir) ? 1200 : (getGolden() >= 0) ? GOLDEN_FRAMES : INFOS[gCurrent].mFrames; }

			struct Poster
			{
				enum class Phase { FLYING, STANDING, KNOCKED };
				Phase mPhase = Phase::FLYING;
				Vec2f mPosition;		// Its foot
				Vec2f mSpeed;
				float mAngle = 0.0f;
				int mTicks = 0;
			};
			std::vector<Poster> gPosters;
			const int NUM_SHOTS = 3;
			const int FIRST_SHOT = 340;
			const int SHOT_STEP = 290;
			const int AIM_CAMERA = 60;				// Before each
			const int LAST_WORDS = 1190;
			int gKnocked = 0;
			int gBlown = 0;
			struct Confetti
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mColor = 0;
				int mTicks = 0;
			};
			std::vector<Confetti> gConfetti;
			const int FUSE_FRAMES = 75;
			const int FIRST_BOMB = 330;
			const int BOMB_STEP = 105;
			const int NUM_BOMBS = 8;
			struct Cage
			{
				enum class Phase { AWAY, SHADOW, FALLING, CAUGHT, EMPTY, BROKEN };
				Phase mPhase = Phase::AWAY;
				int mTicks = 0;
				float mX = 0.0f, mY = 0.0f, mGround = 0.0f, mSpeed = 0.0f;
				int mShakes = 0;		// How often they rattled at the bars
				int mShake = 0;
				int mTries = 0;
			};
			Cage gCage;
			const int CAGE_SHAKES = 14;
			const int CAGE_FRAMES = 420;			// It opens on its own then
			const int MAX_CAGES = 4;
			bool gPressed = false;
			struct Claw
			{
				enum class Phase { AWAY, HOVERING, LOCKED, DROPPING, MISSED, CARRYING, LOST };
				Phase mPhase = Phase::AWAY;
				int mTicks = 0;
				float mLength = 0.0f;		// Of the chain
				float mSpeed = 0.0f;
				Vec2f mStart;				// Where the character was
				Vec2f mPosition;			// Where they are, up there
				int mTries = 0;
				int mShakes = 0;
				bool mBumped = false;
			};
			Claw gClaw;
			const int MAX_GRABS = 4;
			const int CLAW_SHAKES = 14;
			const float HANGING_BELOW = 25.0f;		// The character's center below the claw's
			struct Ray
			{
				enum class Phase { AWAY, AIMING, LOCKED, FIRING };
				Phase mPhase = Phase::AWAY;
				int mTicks = 0;
				Vec2f mAim;
				int mShots = 0;
				int mHits = 0;
			};
			Ray gRay;
			const int MAX_SHOTS = 5;
			struct Speech
			{
				std::string mText;
				int mFrames = 0;		// Left
				int mAge = 0;
			};
			Speech gSpeech;

			struct Bouncer
			{
				Vec2f mFrom, mTo, mPosition, mCenter;
				Vec2f mSize = Vec2f(1.0f, 1.0f);
				float mFromSize = 1.0f, mToSize = 1.0f;
				int mTicks = 0;
				int mSpot = 0;
			};
			Bouncer gBouncer;

			// Where the pie goes: around the middle, so there's always something to see
			struct Splat { float mX, mY; int mStart; int mSize; float mSpeed; int mPicture; };
			const Splat SPLATS[] =
			{
				{ 0.17f, 0.28f, 0,	120, 0.10f, 0 }, { 0.84f, 0.36f, 9, 112, 0.13f, 1 }, { 0.30f, 0.86f, 16, 76, 0.05f, 2 },
				{ 0.72f, 0.83f, 22, 88, 0.06f, 0 }, { 0.52f, 0.10f, 27, 62, 0.08f, 1 }, { 0.05f, 0.66f, 33, 70, 0.09f, 2 }
			};
			const int PIE_SIZE = 64;
			DrawerTexture gPie[3];
			bool gPieMade = false;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void makePie()
			{
				// Blobs that melt into each other, lit from the top left, and drips below
				if (gPieMade)
					return;
				gPieMade = true;
				uint32 random = 12345;
				const auto roll = [&random]() { random = random * 1103515245u + 12345u; return (float)((random >> 8) & 0xffff) / 65536.0f; };
				for (DrawerTexture& texture : gPie)
				{
					struct Blob { float mX, mY, mRadius; };
					std::vector<Blob> blobs = { { 32.0f, 28.0f, 13.0f } };
					for (int k = 0; k < 9; ++k)
					{
						const float angle = ((float)k + roll() * 0.6f) / 9.0f * 6.2831853f;
						const float distance = 13.0f + roll() * 7.0f;
						blobs.push_back({ 32.0f + std::cos(angle) * distance, 28.0f + std::sin(angle) * distance * 0.9f, 4.0f + roll() * 4.0f });
					}
					for (int k = 0; k < 3; ++k)
					{
						const float x = 19.0f + (float)k * 12.0f + roll() * 4.0f;
						const float length = 14.0f + roll() * 12.0f;
						for (float y = 0.0f; y < length; y += 2.5f)
							blobs.push_back({ x, 34.0f + y, 2.6f });
						blobs.push_back({ x, 34.0f + length, 3.8f });
					}
					const auto getHeight = [&blobs](float x, float y)
					{
						float sum = 0.0f;
						for (const Blob& blob : blobs)
						{
							const float share = 1.0f - ((x - blob.mX) * (x - blob.mX) + (y - blob.mY) * (y - blob.mY)) / (blob.mRadius * blob.mRadius * 2.2f);
							if (share > 0.0f)
								sum += share * share;
						}
						return std::min(sum, 1.4f);
					};
					Bitmap& bitmap = texture.accessBitmap();
					bitmap.create(PIE_SIZE, PIE_SIZE, 0);
					for (int y = 0; y < PIE_SIZE; ++y)
					{
						for (int x = 0; x < PIE_SIZE; ++x)
						{
							const float height = getHeight((float)x, (float)y);
							if (height < 0.22f)
								continue;
							const float light = (height - getHeight((float)x - 1.5f, (float)y - 1.5f)) * 1.6f;
							const float shade = clamp(0.93f + light, 0.66f, 1.0f);
							const bool edge = (height < 0.30f);
							const uint32 red = (uint32)(255.0f * (edge ? 0.80f : shade));
							const uint32 green = (uint32)(248.0f * (edge ? 0.68f : shade));
							const uint32 blue = (uint32)(226.0f * (edge ? 0.52f : (shade * shade)));
							bitmap.setPixel(x, y, 0xff000000 | (blue << 16) | (green << 8) | red);
						}
					}
					texture.bitmapUpdated();
				}
			}

			void playSound(uint8 sound)
			{
				AudioOut::instance().playAudioDirect(sound, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			float roll()		// From 0 to 1
			{
				gRandom = gRandom * 1103515245u + 12345u;
				return (float)((gRandom >> 8) & 0xffff) / 65536.0f;
			}

			void makePicture(int picture, Bitmap& bitmap, Vec2i& outOrigin)
			{
				const auto drawFromRom = [&](uint32 art, uint16 target, uint32 mapping, uint16 attributes, uint8 frame, uint32 palette, romsprites::ArtLoad::Type type = romsprites::ArtLoad::Type::NEMESIS)
				{
					romsprites::RomSprite sprite;
					sprite.mLoads[0].mType = type;
					sprite.mLoads[0].mAddress = art;
					sprite.mLoads[0].mTarget = target;
					sprite.mPaletteLine1 = palette;
					sprite.mParts[0].mMapping = mapping;
					sprite.mParts[0].mAttributes = attributes;
					sprite.mParts[0].mFrame = frame;
					if (!romsprites::draw(sprite, false, bitmap, &outOrigin))
						bitmap.create(1, 1, 0);
				};
				if (picture == VINE)
				{
					// Of Mushroom Hill's sticky vines, with that zone's colors
					drawFromRom(0x14e846, 0x68e0, 0x03ed10, 0x240a, 0, 0x0a945c);
				}
				else if (picture == SPRING || picture == SPRING_OUT)
				{
					drawFromRom(0x1927fe, 0x9280, 0x02375c, 0x04a4, (picture == SPRING) ? 0 : 2, 0x0a8b7c);
				}
				else if (picture >= CLAW_OPEN && picture <= CHAIN)
				{
					// What he takes the Master Emerald with, in Hidden Palace: a front and a back half each
					drawFromRom(0x1607d8, 0x94e0, 0x067116, 0x04a7, (uint8)(picture - CLAW_OPEN), 0x069e80, romsprites::ArtLoad::Type::KOSINSKI_MODULED);
				}
				else if (picture == CAMERA)
				{
					static const char* const SHAPE[11] =
					{
						"....KKKK......",
						"...KYYYYK.....",
						".KKKKKKKKKKKK.",
						"KRRRKKKKRRRRRK",
						"KRRKCCCCKRRWRK",
						"KDKCWCCCCKRRRK",
						"KDKCCCCCCKRRRK",
						"KDKCCCCBCKDDDK",
						"KDDKCCBCKDDDDK",
						"KDDDKKKKDDDDDK",
						".KKKKKKKKKKKK."
					};
					bitmap.create(14, 11, 0);
					for (int y = 0; y < 11; ++y)
					{
						for (int x = 0; x < 14; ++x)
						{
							const char pixel = SHAPE[y][x];
							if (pixel != '.')
								bitmap.setPixel(x, y, (pixel == 'K') ? 0xff181010 : (pixel == 'R') ? 0xff3838d8 : (pixel == 'D') ? 0xff202090 : (pixel == 'C') ? 0xffe0a040 : (pixel == 'B') ? 0xff904818 : (pixel == 'Y') ? 0xff50e8ff : 0xffffffff);
						}
					}
				}
				else if (picture == BOMB || picture == BOMB_LIT)
				{
					// The kind with a fuse. When it's nearly time, it glows
					const bool lit = (picture == BOMB_LIT);
					bitmap.create(20, 24, 0);
					for (int y = 0; y < 24; ++y)
					{
						for (int x = 0; x < 20; ++x)
						{
							const float dx = (float)x - 8.5f;
							const float dy = (float)y - 15.0f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							if (distance < 8.6f)
							{
								const float shine = std::sqrt((dx + 3.0f) * (dx + 3.0f) + (dy + 3.0f) * (dy + 3.0f));
								const uint32 body = lit ? 0xff3830d0 : (distance > 6.0f && dx + dy > 3.0f) ? 0xff281818 : 0xff483030;
								bitmap.setPixel(x, y, (distance > 7.6f) ? 0xff100808 : (shine < 1.6f) ? 0xffffffff : (shine < 3.0f) ? (lit ? 0xff80a0ff : 0xff987878) : body);
							}
						}
					}
					static const int FUSE[7][2] = { { 11, 6 }, { 12, 5 }, { 13, 4 }, { 14, 3 }, { 15, 3 }, { 16, 2 }, { 17, 2 } };
					for (const int* point : FUSE)
					{
						bitmap.setPixel(point[0], point[1], 0xff90c8e0);
						bitmap.setPixel(point[0], point[1] + 1, 0xff507890);
					}
					bitmap.setPixel(18, 1, lit ? 0xffffffff : 0xff30a0ff);
					bitmap.setPixel(19, 2, 0xff30e0ff);
					bitmap.setPixel(18, 3, 0xff3070ff);
					bitmap.setPixel(18, 2, 0xffa0ffff);
					outOrigin = Vec2i(9, 23);
				}
				else if (picture == CAGE_FRONT)
				{
					// Painted like everything he builds, with a ring on top
					bitmap.create(56, 66, 0);
					for (int y = 0; y < 66; ++y)
					{
						for (int x = 0; x < 56; ++x)
						{
							uint32 color = 0;
							if (y < 8)
							{
								const float distance = std::sqrt(((float)x - 27.5f) * ((float)x - 27.5f) + ((float)y - 4.5f) * ((float)y - 4.5f));
								if (distance < 4.8f && distance > 2.0f)
									color = (distance > 4.0f) ? 0xff181010 : 0xffa8a8b0;
							}
							else if (y < 20 || y >= 58)
							{
								const int from = (y < 20) ? 8 : 58;
								const int to = (y < 20) ? 19 : 65;
								const bool edge = (y == from || y == to || x == 0 || x == 55);
								const bool stripes = (y >= from + 4 && y <= to - 2);
								color = edge ? 0xff181010 : (y == from + 1) ? 0xff7888f8 : stripes ? ((((x + y) / 5) & 1) ? 0xff30c8f8 : 0xff202028) : (y > to - 2) ? 0xff101878 : 0xff2830c8;
							}
							else
							{
								const int bar = (x - 2) % 10;
								if (x >= 2 && bar < 4 && x < 56)
									color = (bar == 0 || bar == 3) ? 0xff282020 : (bar == 1) ? 0xfff0e8e0 : 0xff988888;
							}
							if (color != 0)
								bitmap.setPixel(x, y, color);
						}
					}
					outOrigin = Vec2i(28, 65);
				}
				else if (picture == SIGHT)
				{
					bitmap.create(41, 41, 0);
					for (int y = 0; y < 41; ++y)
					{
						for (int x = 0; x < 41; ++x)
						{
							const float dx = std::fabs((float)x - 20.0f);
							const float dy = std::fabs((float)y - 20.0f);
							const float distance = std::sqrt(dx * dx + dy * dy);
							const bool ring = (distance > 14.5f && distance < 17.0f) && std::min(dx, dy) > 3.0f;
							const bool cross = (std::min(dx, dy) < 1.0f && distance > 8.0f && distance < 20.5f);
							if (ring || cross || distance < 1.5f)
								bitmap.setPixel(x, y, 0xffffffff);
						}
					}
				}
				else if (picture == BANG)
				{
					// What comes out if they're too old
					static const char* const TEXT[7] =
					{
						"####...##..#...#..###..#",
						"#...#.#..#.##..#.#.....#",
						"#...#.#..#.#.#.#.#.....#",
						"####..####.#.#.#.#.##..#",
						"#...#.#..#.#..##.#..#..#",
						"#...#.#..#.#...#.#..#...",
						"####..#..#.#...#..###..#"
					};
					bitmap.create(36, 40, 0);
					for (int y = 0; y < 40; ++y)
					{
						for (int x = 0; x < 36; ++x)
						{
							const int wave = ((x / 6) & 1);
							if (x >= 3 && y >= wave && y < 16 + wave)
							{
								const bool edge = (x == 3 || x == 35 || y == wave || y == 15 + wave);
								bitmap.setPixel(x, y, edge ? 0xff181010 : (y > 12 + wave) ? 0xffc8d0e0 : 0xffffffff);
							}
							else if (x >= 1 && x < 3)
							{
								bitmap.setPixel(x, y, (x == 1) ? 0xff5088c0 : 0xff306090);
							}
						}
					}
					for (int y = 0; y < 7; ++y)
					{
						for (int x = 0; x < 24; ++x)
						{
							if (TEXT[y][x] == '#')
								bitmap.setPixel(8 + x, 5 + y, 0xff2020d8);
						}
					}
					outOrigin = Vec2i(2, 39);
				}
				else if (picture == POSTER)
				{
					// For whoever plays right now, with the colors of a mod's character as well
					static const char* const WANTED[5] =
					{
						"#...#..##..#..#.###.###.##..",
						"#...#.#..#.##.#..#..#...#.#.",
						"#.#.#.####.#.##..#..##..#.#.",
						"##.##.#..#.#..#..#..#...#.#.",
						"#...#.#..#.#..#..#..###.##.."
					};
					static const char* const REWARD[5] =
					{
						"###...##..#.#..#..##..##",
						"#.....#.#.#.##.#.#...#..",
						"##....##..#.#.##.#.#..#.",
						"..#...#.#.#.#..#.#.#...#",
						"##....#.#.#.#..#..##.##."
					};
					bitmap.create(36, 58, 0);
					for (int y = 0; y < 58; ++y)
					{
						for (int x = 0; x < 36; ++x)
						{
							if (y < 44)
							{
								const bool torn = (y == 43 && (x % 5 == 1 || x % 7 == 3)) || (x == 35 && y % 6 == 2) || (x + y == 0) || (x == 35 && y == 0);
								if (torn)
									continue;
								const bool edge = (x == 0 || y == 0 || x == 35 || y >= 42);
								const bool shade = (x >= 33 || y >= 40 || (x * 7 + y * 13) % 41 == 0);
								bitmap.setPixel(x, y, edge ? 0xff204878 : shade ? 0xff88c0e0 : 0xffb0e0f8);
							}
							else if (x >= 16 && x < 20)
							{
								bitmap.setPixel(x, y, (x == 16 || x == 19 || y == 57) ? 0xff102038 : (x == 17) ? 0xff5088c0 : 0xff306090);
							}
						}
					}
					bitmap.setPixel(17, 2, 0xff181818);			// The nail
					bitmap.setPixel(18, 2, 0xffc0c0c0);
					for (int y = 0; y < 5; ++y)
					{
						for (int x = 0; x < 28; ++x)
						{
							if (WANTED[y][x] == '#')
								bitmap.setPixel(4 + x, 4 + y, 0xff102050);
							if (x < 24 && REWARD[y][x] == '#')
								bitmap.setPixel(6 + x, 36 + y, 0xff1818b0);
						}
					}
					uint32 face[24 * 24] = {};
					extrachars::paintFace(face, 24, gear::getCharacters(), gear::getLook(), 3);
					for (int y = 0; y < 24; ++y)
					{
						for (int x = 0; x < 24; ++x)
						{
							const uint32 pixel = face[x + y * 24];
							if ((pixel >> 24) >= 0x80)
								bitmap.setPixel(6 + x, 11 + y, 0xff000000 | pixel);
						}
					}
					outOrigin = Vec2i(18, 57);
				}
				else if (picture == WEIGHT)
				{
					// As every cartoon has it
					static const char* const TEXT[7] =
					{
						".#...##...##...##......#..",
						"##..#..#.#..#.#..#....###.",
						".#..#..#.#..#.#..#.....#..",
						".#..#..#.#..#.#..#.....#..",
						".#..#..#.#..#.#..#.....#..",
						".#..#..#.#..#.#..#.....#..",
						"###..##...##...##......##."
					};
					bitmap.create(56, 44, 0);
					for (int y = 0; y < 44; ++y)
					{
						for (int x = 0; x < 56; ++x)
						{
							if (y < 11)
							{
								// The ring on top
								const float distance = std::sqrt(((float)x - 27.5f) * ((float)x - 27.5f) + ((float)y - 7.0f) * ((float)y - 7.0f));
								if (distance < 7.2f && distance > 2.6f)
									bitmap.setPixel(x, y, (distance > 6.0f || distance < 3.7f) ? 0xff181010 : (x < 27) ? 0xffb0a098 : 0xff706058);
								continue;
							}
							const int slope = (43 - y) / 3;
							const int left = slope, right = 55 - slope;
							if (x < left || x > right)
								continue;
							const bool edge = (x <= left + 1 || x >= right - 1 || y <= 12 || y >= 42);
							const bool shine = (x <= left + 4 || y <= 14);
							const bool shade = (x >= right - 5 || y >= 38);
							bitmap.setPixel(x, y, edge ? 0xff181010 : shine ? 0xffa89890 : shade ? 0xff403430 : 0xff645450);
						}
					}
					for (int y = 0; y < 14; ++y)
					{
						for (int x = 0; x < 26; ++x)
						{
							if (TEXT[y / 2][x] == '#')
								bitmap.setPixel(15 + x, 20 + y, (y < 6) ? 0xffffffff : 0xffd8e8f0);
						}
					}
					outOrigin = Vec2i(28, 44);
				}
				else if (picture == CLOUD || picture == CLOUD_ANGRY)
				{
					const bool angry = (picture == CLOUD_ANGRY);
					// Round on top, flat below, and in a bad mood
					bitmap.create(40, 24, 0);
					static const float BLOBS[5][3] = { { 9.0f, 14.0f, 7.5f }, { 17.0f, 9.0f, 8.5f }, { 26.0f, 9.5f, 8.0f }, { 32.0f, 14.5f, 6.8f }, { 20.0f, 15.0f, 7.5f } };
					for (int y = 0; y < 24; ++y)
					{
						for (int x = 0; x < 40; ++x)
						{
							float depth = -10.0f;
							for (const float* blob : BLOBS)
								depth = std::max(depth, blob[2] - std::sqrt(((float)x - blob[0]) * ((float)x - blob[0]) + ((float)y - blob[1]) * ((float)y - blob[1])));
							depth = std::min(depth, 21.5f - (float)y);
							if (depth < 0.0f)
								continue;
							const int light = (angry ? 130 : 214) - y * 5;
							bitmap.setPixel(x, y, (depth < 1.2f) ? 0xff402830 : (0xff000000 | (uint32)(std::min(light + 26, 255) << 16) | (uint32)(light << 8) | (uint32)(light - 8)));
						}
					}
					static const char* const FACE[6] = { "K.........K", "KKK.....KKK", "..KW...WK..", "..KW...WK..", "...........", "...KKKKK..." };
					for (int y = 0; y < 6; ++y)
					{
						for (int x = 0; x < 11; ++x)
						{
							if (FACE[y][x] != '.')
								bitmap.setPixel(15 + x, 10 + y, (FACE[y][x] == 'K') ? 0xff301820 : angry ? 0xff40d8ff : 0xffffffff);
						}
					}
				}
				else if (picture == DROP)
				{
					bitmap.create(2, 6, 0);
					for (int y = 0; y < 6; ++y)
					{
						for (int x = (y < 2) ? 1 : 0; x < 2; ++x)
							bitmap.setPixel(x, y, (y < 2) ? 0xffffe0b0 : (x == 0) ? 0xfffff0d8 : 0xffff9848);
					}
				}
				else if (picture == SPLASH)
				{
					bitmap.create(7, 4, 0);
					static const int POINTS[6][2] = { { 0, 1 }, { 1, 2 }, { 3, 0 }, { 3, 3 }, { 5, 2 }, { 6, 1 } };
					for (const int* point : POINTS)
						bitmap.setPixel(point[0], point[1], 0xffffe8c8);
				}
				else if (picture == NOTE)
				{
					static const char* const SHAPE[9] = { "...KKKK", "...KYYK", "...KKYK", "...K.KK", "...K...", ".KKK...", "KYYK...", "KYYK...", ".KK...." };
					bitmap.create(7, 9, 0);
					for (int y = 0; y < 9; ++y)
					{
						for (int x = 0; x < 7; ++x)
						{
							if (SHAPE[y][x] != '.')
								bitmap.setPixel(x, y, (SHAPE[y][x] == 'K') ? 0xff401800 : 0xff40e8ff);
						}
					}
				}
				else if (picture == GLASSES)
				{
					// The classic: glasses, a big nose, and a mustache that seems familiar
					static const char* const SHAPE[13] =
					{
						"..BBB......BBB..",
						"................",
						".KKKKK....KKKKK.",
						"KWWWWWKKKKWWWWWK",
						"KWWKKWK..KWWKKWK",
						"KWWKKWK..KWWKKWK",
						".KKKKKPPPPKKKKK.",
						"......PpPPp.....",
						".BB..KPPPPpK..BB",
						"BBBBBBBKKKBBBBBB",
						".BBBBBBBBBBBBBB.",
						"..BBBBBb.bBBBB..",
						"...bbb.....bb..."
					};
					bitmap.create(16, 13, 0);
					for (int y = 0; y < 13; ++y)
					{
						for (int x = 0; x < 16; ++x)
						{
							const char pixel = SHAPE[y][x];
							if (pixel != '.')
								bitmap.setPixel(x, y, (pixel == 'K') ? 0xff181010 : (pixel == 'W') ? 0xfffff8f0 : (pixel == 'P') ? 0xffa0b8ff : (pixel == 'p') ? 0xff6888e8 : (pixel == 'B') ? 0xff1c48a0 : 0xff102860);
						}
					}
				}
				else if (picture >= HOLE_1 && picture <= HOLE_4)
				{
					// A whirl into nothing: dark in the middle, with arms in purple around it
					const int SIZE = 72;
					bitmap.create(SIZE, SIZE, 0);
					for (int y = 0; y < SIZE; ++y)
					{
						for (int x = 0; x < SIZE; ++x)
						{
							const float dx = (float)x - 35.5f;
							const float dy = (float)y - 35.5f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							if (distance > 35.5f)
								continue;
							const float turn = std::atan2(dy, dx) * 4.0f / 6.2831853f + distance * 0.055f - (float)(picture - HOLE_1) * 0.25f;
							const float arm = turn - std::floor(turn);
							const float bright = (1.0f - std::fabs(arm * 2.0f - 1.0f)) * saturate((distance - 13.0f) / 9.0f);
							const float edge = saturate((35.5f - distance) / 9.0f);
							if (edge < 0.99f && bright * edge < 0.26f)
								continue;
							const int level = (distance < 14.0f) ? 0 : (int)(bright * 4.0f);		// Few colors, as in the game's own sprites
							static const uint32 COLORS[5] = { 0xff180008, 0xff480828, 0xff901858, 0xffe03898, 0xffffa8f0 };
							const bool rim = (distance >= 13.0f && distance < 14.5f);
							bitmap.setPixel(x, y, rim ? 0xffd848c0 : COLORS[level]);
						}
					}
				}
				else if (picture == EXIT)
				{
					static const char* const LETTERS[7] =
					{
						"GGGGG.G...G.GGG.GGGGG",
						"G.....G...G..G....G..",
						"G......G.G...G....G..",
						"GGGG....G....G....G..",
						"G......G.G...G....G..",
						"G.....G...G..G....G..",
						"GGGGG.G...G.GGG...G.."
					};
					bitmap.create(33, 17, 0);
					for (int y = 0; y < 17; ++y)
					{
						for (int x = 0; x < 33; ++x)
						{
							const bool edge = (x == 0 || y == 0 || x == 32 || y == 16);
							const bool light = (x >= 6 && x < 27 && y >= 5 && y < 12 && LETTERS[y - 5][x - 6] == 'G');
							bitmap.setPixel(x, y, edge ? 0xffe8f8e8 : light ? 0xfff0fff0 : 0xff309818);
						}
					}
				}
				else if (picture >= GIANT_1 && picture <= GIANT_LAST)
				{
					// The game's own giant ring
					romsprites::RomSprite sprite;
					sprite.mLoads[0].mType = romsprites::ArtLoad::Type::OBJECT_FRAME;
					sprite.mLoads[0].mAddress = 0x061abe;
					sprite.mLoads[0].mTarget = (uint16)(picture - GIANT_1);
					sprite.mLoads[0].mSource = 0x0d8766;
					sprite.mPaletteLine1 = 0x0a8b7c;
					sprite.mParts[0].mMapping = 0x0619e0;
					sprite.mParts[0].mAttributes = 0x2000;
					sprite.mParts[0].mFrame = (uint8)(picture - GIANT_1);
					if (!romsprites::draw(sprite, false, bitmap, &outOrigin))
						bitmap.create(1, 1, 0);
				}
				else if (picture >= RING_1 && picture <= RING_4)
				{
					// Turning; a bit too shiny to be true
					static const float WIDTHS[4] = { 1.0f, 0.68f, 0.22f, 0.68f };
					const float share = WIDTHS[picture - RING_1];
					bitmap.create(16, 16, 0);
					for (int y = 0; y < 16; ++y)
					{
						for (int x = 0; x < 16; ++x)
						{
							const float dx = ((float)x - 7.5f) / share;
							const float dy = (float)y - 7.5f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							if (distance > 7.8f || (distance < 3.8f && share > 0.3f))
								continue;
							const bool edge = (distance > 6.9f || distance < 4.6f);
							bitmap.setPixel(x, y, edge ? 0xff0878c0 : (dx + dy < -4.0f) ? 0xffe0ffff : (dx + dy < 3.0f) ? 0xff30e0ff : 0xff18b0f0);
						}
					}
				}
				else
				{
					const int size = 9 - (picture - PUFF_1) * 2;		// A star that gets smaller
					bitmap.create(size, size, 0);
					const int middle = size / 2;
					for (int k = 0; k < size; ++k)
					{
						bitmap.setPixel(middle, k, (k == middle) ? 0xffffffff : 0xffb0f0ff);
						bitmap.setPixel(k, middle, (k == middle) ? 0xffffffff : 0xffb0f0ff);
					}
				}
			}

			void preparePictures()
			{
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				for (int k = 0; k < _NUM_PICTURES; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_prank_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Vec2i origin(-1, -1);
					makePicture(k, sprite.accessBitmap(), origin);
					if (origin.x < 0)
						origin = Vec2i(sprite.getBitmap().getWidth() / 2, sprite.getBitmap().getHeight() / 2);
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				}
			}

			void renewPicture(int picture)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[picture]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Vec2i origin;
				makePicture(picture, sprite.accessBitmap(), origin);
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			// The ground below a position, or nothing in reach
			bool findGround(int x, int fromY, int reach, float& outY)
			{
				for (int y = fromY; y < fromY + reach; y += 2)
				{
					if (robotnikraid::isSolid(x, y))
					{
						outY = (float)y;
						return true;
					}
				}
				return false;
			}

			bool isUntouchable()
			{
				return emu().readMemory8(0xffffb034) != 0 || (emu().readMemory8(0xffffb02b) & 0x02) != 0 || emu().readMemory8(0xfffffe19) != 0;		// Blinking, invincible, super
			}

			bool isOnGround()	{ return (emu().readMemory8(0xffffb02a) & 0x02) == 0; }
			bool isFree()		{ return emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop(); }

			void changeRings(int difference)
			{
				const int rings = clamp((int)emu().readMemory16(0xfffffe20) + difference, 0, 999);
				emu().writeMemory16(0xfffffe20, (uint16)rings);
				emu().writeMemory8(0xfffffe1d, 1);
			}

			void updateBolt(int left, float characterX, float characterY)
			{
				if (gShocked > 0)
					--gShocked;
				if (gBolt.mStrike > 0)
				{
					if (++gBolt.mStrike > STRIKE_FRAMES)
					{
						gBolt = Bolt();
						gBolt.mWait = 170;
					}
					return;
				}
				if (gBolt.mCharge > 0)
				{
					if (gBolt.mCharge % 16 == 0)
						gearsounds::play(Sound::AIM);
					if (--gBolt.mCharge > 0)
						return;
					// Straight down
					gBolt.mStrike = 1;
					gBolt.mTop = gCloudY + 10.0f;
					gBolt.mBottom = gBolt.mTop + 200.0f;
					findGround(roundToInt(gBolt.mX), roundToInt(gBolt.mTop) + 20, 200, gBolt.mBottom);
					for (float& shape : gBolt.mShape)
						shape = (roll() - 0.5f) * 22.0f;
					playSound(0x45);
					if (std::fabs(characterX - gBolt.mX) > 17.0f || characterY < gBolt.mTop - 10.0f || characterY > gBolt.mBottom + 24.0f || !isFree())
						return;
					if ((emu().readMemory8(0xffffb02b) & 0x20) != 0)
					{
						changeRings(10);			// The lightning shield likes that
						playSound(0x33);
						gear::showNotice(gFrom, "charged your shield? +10 rings! Oops.");
					}
					else if (!isUntouchable())
					{
						gShocked = 70;
						const int rings = emu().readMemory16(0xfffffe20);
						if (rings > 0)
						{
							changeRings(-std::min(rings, 5));
							playSound(0xb9);
						}
						emu().writeMemory16(0xffffb01a, 0xfc00);
						emu().writeMemory8(0xffffb02a, (emu().readMemory8(0xffffb02a) | 0x02) & ~0x28);
						emu().writeMemory8(0xffffb040, 0);
					}
					return;
				}
				if (left > RAIN_FRAMES + 80 && --gBolt.mWait <= 0)
				{
					gBolt.mCharge = CHARGE_FRAMES;
					gBolt.mX = characterX + (float)(int16)emu().readMemory16(0xffffb018) / 256.0f * 14.0f;		// A bit ahead
				}
			}

			void updateVines(int left)
			{
				const float x = (float)emu().readMemory16(0xffffb010);
				const float y = (float)emu().readMemory16(0xffffb014);
				const int speed = (int16)emu().readMemory16(0xffffb01c);
				Vine& vine = gVine;
				++vine.mTicks;
				switch (vine.mPhase)
				{
					case Vine::Phase::AWAY:
						// Whoever comes down or stands around has one right below
						if (gFrames > WARNING_FRAMES && left > 100 && vine.mTicks > 45 && isOnGround() && isFree() && std::abs(speed) < 0x500 && (emu().readMemory8(0xffffb02a) & 0x08) == 0)
						{
							vine.mPhase = Vine::Phase::SPROUT;
							vine.mTicks = 0;
							vine.mX = x;
							vine.mY = y + 18.0f;
							gearsounds::play(Sound::AIM);
						}
						break;

					case Vine::Phase::SPROUT:
						if (vine.mTicks < 26)
							break;
						if (std::fabs(x - vine.mX) < 26.0f && std::fabs(y + 18.0f - vine.mY) < 40.0f && isFree())
						{
							vine.mPhase = Vine::Phase::HOLD;
							onHappened();
							playSound(0x4a);
						}
						else
						{
							vine.mPhase = Vine::Phase::SNAP;		// Got nothing
							vine.mEndX = vine.mX;
							vine.mEndY = vine.mY - 26.0f;
						}
						vine.mTicks = 0;
						break;

					case Vine::Phase::HOLD:
					{
						const float dx = x - vine.mX;
						const float dy = y + 10.0f - vine.mY;
						const float distance = std::sqrt(dx * dx + dy * dy);
						vine.mEndX = x;
						vine.mEndY = y + 8.0f;
						if (distance > 92.0f || !isFree() || left < 60)
						{
							// It lets go, and flies back
							vine.mPhase = Vine::Phase::SNAP;
							vine.mTicks = 0;
							playSound(0x7b);
							break;
						}
						if (distance > 20.0f)
						{
							const float pull = std::min((distance - 20.0f) * 0.035f, 2.4f);
							const uint32 position = emu().readMemory32(0xffffb010) - (uint32)(int)(dx / distance * pull * 65536.0f);
							emu().writeMemory32(0xffffb010, position);
						}
						else if (vine.mTicks > 90 && vine.mTicks % 24 == 0 && emu().readMemory16(0xfffffe20) > 0)
						{
							changeRings(-1);		// It feeds on rings
							gearsounds::play(Sound::SQUEAK_STEP);
						}
						break;
					}

					case Vine::Phase::SNAP:
						if (vine.mTicks > 18)
						{
							vine.mPhase = Vine::Phase::AWAY;
							vine.mTicks = 0;
						}
						break;
				}
			}

			float elastic(float time)		// Past the goal and back a few times
			{
				return (time <= 0.0f) ? 0.0f : (time >= 1.0f) ? 1.0f : (1.0f + std::pow(2.0f, -8.0f * time) * std::sin((time * 8.0f - 0.75f) * 2.0944f));
			}

			void updateBouncer(int left)
			{
				robotnikraid::prepareRobotnik();
				Bouncer& bouncer = gBouncer;
				const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
				const bool leaving = (left < 50);
				if (gFrames == 1)
				{
					bouncer = Bouncer();
					bouncer.mCenter = character;
					bouncer.mPosition = bouncer.mFrom = bouncer.mTo = Vec2f(0.0f, -260.0f);
					bouncer.mTicks = -20;
				}
				bouncer.mCenter.x += (character.x - bouncer.mCenter.x) * 0.35f;
				bouncer.mCenter.y += (character.y - bouncer.mCenter.y) * 0.35f;
				const int EVERY = 44;
				if (++bouncer.mTicks >= EVERY || bouncer.mTicks == 0 || left == 50)
				{
					// The next spot around them. Now and then right in the face
					bouncer.mTicks = 0;
					bouncer.mFrom = bouncer.mPosition;
					bouncer.mFromSize = bouncer.mToSize;
					++bouncer.mSpot;
					const float angle = (float)bouncer.mSpot * 2.4f + roll() * 0.8f;
					const bool close = (bouncer.mSpot % 6 == 0);
					bouncer.mTo = leaving ? Vec2f(roll() * 100.0f - 50.0f, -300.0f) : close ? Vec2f((emu().readMemory8(0xffffb02a) & 0x01) ? -44.0f : 44.0f, -14.0f) : Vec2f(std::cos(angle) * 104.0f, std::sin(angle) * 52.0f - 22.0f);
					bouncer.mToSize = close ? 1.6f : (0.75f + roll() * 0.5f);
					gearsounds::play(Sound::PRANK);
				}
				const float share = elastic((float)bouncer.mTicks / 40.0f);
				const Vec2f before = bouncer.mPosition;
				bouncer.mPosition.x = bouncer.mFrom.x + (bouncer.mTo.x - bouncer.mFrom.x) * share;
				bouncer.mPosition.y = bouncer.mFrom.y + (bouncer.mTo.y - bouncer.mFrom.y) * share;
				// Long in the direction he goes, and wobbling when he gets there
				const float size = bouncer.mFromSize + (bouncer.mToSize - bouncer.mFromSize) * share;
				const float vx = std::min(std::fabs(bouncer.mPosition.x - before.x) * 0.03f, 0.45f);
				const float vy = std::min(std::fabs(bouncer.mPosition.y - before.y) * 0.03f, 0.45f);
				const float wobble = 0.10f * std::sin((float)gFrames * 0.45f);
				bouncer.mSize = Vec2f(size * clamp(1.0f + vx - vy + wobble, 0.55f, 1.6f), size * clamp(1.0f + vy - vx - wobble, 0.55f, 1.6f));
			}

			void updateSprings(int left)
			{
				const float x = (float)emu().readMemory16(0xffffb010);
				const float y = (float)emu().readMemory16(0xffffb014);
				Trap& spring = gTrap;
				if (spring.mTicks < 0)
				{
					if (gFrames < WARNING_FRAMES + 20 || left < 90 || --gTrapWait > 0 || !isOnGround() || !isFree())
						return;
					const float ahead = x + (float)(int16)emu().readMemory16(0xffffb01c) / 256.0f * 26.0f;
					if (!findGround(roundToInt(ahead), roundToInt(y) - 20, 90, spring.mGround))
					{
						gTrapWait = 10;
						return;
					}
					spring.mTicks = 0;
					spring.mUsed = 0;
					spring.mX = ahead;
					return;
				}
				++spring.mTicks;
				if (spring.mTicks == 26)
					playSound(0x51);
				if (spring.mUsed > 0)
				{
					++spring.mUsed;
				}
				else if (spring.mTicks >= 26 && isFree() && isOnGround() && std::fabs(x - spring.mX) < 18.0f && std::fabs(y + 18.0f - spring.mGround) < 22.0f)
				{
					spring.mUsed = 1;
					onHappened();
					robotnikraid::bounceCharacter();
				}
				if (spring.mUsed > 50 || (spring.mUsed == 0 && spring.mTicks > 110))
				{
					spring.mTicks = -1;
					gTrapWait = 24 + (int)(roll() * 50.0f);
				}
			}

			// ----- Three bosses, but they only play -----

			inline bool isBossPrank(int prank)	{ return (prank >= friends::PRANK_TIMBER && prank <= friends::PRANK_HAND); }

			// False once it's over
			bool updateGuest(int left)
			{
				if (gFrames < WARNING_FRAMES)
					return true;
				if (gFrames == WARNING_FRAMES)
					gGuest.start((bossguests::Kind)(gCurrent - friends::PRANK_TIMBER), bossguests::Mode::PRANK);
				if (left < 240)
					gGuest.leave();
				gGuest.update();
				const bossguests::News news = gGuest.takeNews();
				if (news != bossguests::News::NONE && (gGuestSaid & (1u << (int)news)) == 0)
				{
					gGuestSaid |= (1u << (int)news);
					const int prank = gCurrent - friends::PRANK_TIMBER;
					static const char* const GOT[3] = { "TIIIMBEEER!", "STRIKE! All pins down!", "Gotcha! Shake it, shake it!" };
					static const char* const BEATEN[3] = { "Hey! He was paid by the HOUR!", "You broke my bowling machine?!", "OUCH! Not my good hand!" };
					if (news == bossguests::News::GOT_THEM)
						gear::showNotice(gFrom, GOT[prank]);
					else if (news == bossguests::News::BEATEN)
						gear::showNotice(gFrom, BEATEN[prank]);
					else if (news == bossguests::News::SENT_BACK)
						gear::showNotice(gFrom, "That's not how bowling works!");
				}
				return gGuest.isActive();
			}

			// ----- Somebody else for a while -----

			const int POOF_FRAMES = 24;
			void drawScaled(int picture, float x, float y, uint16 queue, const Vec2f& scale, const Color& color = Color::WHITE);

			void endSwap()
			{
				if (!norbert::isTakingOver())
					characterswap::swapBack();
				else if (characterswap::isSwapped())
					characterswap::swapTo(0);		// It was his turn before, and he stays for the rest of the act. He can only be Sonic
			}

			void updateSwap(int left)
			{
				gPoof = std::max(gPoof - 1, 0);
				static const char* const NAMES[4] = { "SONIC", "TAILS", "KNUCKLES", "NORBERT" };
				const int golden = getGolden();
				const bool isNorbert = (golden == friends::GOLDEN_NORBERT - friends::GOLDEN_SONIC);
				if (gFrames == 1 && golden >= 0)
				{
					gSwapTo = golden;
					gSwapWait = 0;
					if (isNorbert ? (!norbert::canTakeOver() || chaosmode::isRunning()) : !characterswap::canBecome((uint8)golden))
					{
						// Whoever paid for it gets another try
						gear::showNotice(gFrom, isNorbert ? std::string("sent NORBERT, but he can't stand in for you.") : (std::string("wanted you to be ") + NAMES[golden] + ". But you ARE!"));
						tell(friends::PRANK_SWAP, friends::PrankResult::LOST, gFromId);
						gHappened = true;
						gFrames = 100000;
						return;
					}
					gear::showNotice(gFrom, std::string("paid 20 Play Coins to see you as ") + NAMES[golden] + "!");
					gearsounds::play(Sound::BUY);
					if (isNorbert)
					{
						norbert::takeOver();
						onHappened();
						gFrames = 100000;
						return;
					}
				}
				else if (gFrames == 1)
				{
					// Somebody else might show up. That goes on by itself, until the act is over
					const bool unlocked = norbert::get().mUnlocked;
					if (norbert::canTakeOver() && !chaosmode::isRunning() && ((gIsRobotniks && !unlocked) || roll() < (unlocked ? 0.25f : 0.5f)))
					{
						norbert::takeOver();
						gear::showNotice(gFrom, gIsRobotniks ? "I hired you a REPLACEMENT! Meet NORBERT!" : "found a replacement for you: NORBERT!");
						onHappened();
						gFrames = 100000;
						return;
					}
					gSwapTo = characterswap::pick();
					gSwapWait = 0;
					gear::showNotice(gFrom, gIsRobotniks ? (std::string("I turned you into ") + NAMES[gSwapTo] + "! Hehehe!") : (std::string("swaps you for ") + NAMES[gSwapTo] + "!"));
				}
				if (gFrames < WARNING_FRAMES)
					return;
				if (left > 2)
				{
					if (characterswap::isNow((uint8)gSwapTo))
						return;
					if (characterswap::canSwapTo((uint8)gSwapTo))
					{
						characterswap::swapTo((uint8)gSwapTo);
						gPoof = POOF_FRAMES;
						playSound(0xaf);
					}
					else if (++gSwapWait < 1200)
					{
						--gFrames;				// Hanging on to something, for example
					}
				}
				else if (characterswap::isNow((uint8)gSwapTo))
				{
					if (!characterswap::canSwap() && ++gSwapWait < 1200)
					{
						--gFrames;
						return;
					}
					endSwap();
					gPoof = POOF_FRAMES;
					playSound(0xaf);
				}
				else if (gPoof > 0)
				{
					--gFrames;
				}
			}

			void drawPoof()
			{
				const bool golden = (getGolden() >= 0);
				if (golden && gSwapTo >= 0 && characterswap::isNow((uint8)gSwapTo))
				{
					// Worth its money: it glitters all the time
					for (int k = 0; k < 3; ++k)
					{
						const int time = gFrames + k * 13;
						const int age = time % 39;
						const uint32 random = (uint32)(time / 39 * 3 + k) * 2654435761u;
						const float size = 0.55f * std::sin((float)age / 39.0f * PI_FLOAT);
						if (size > 0.08f)
							drawScaled(PUFF_1, (float)emu().readMemory16(0xffffb010) + (float)((random >> 8) % 37) - 18.0f, (float)emu().readMemory16(0xffffb014) + (float)((random >> 16) % 41) - 22.0f - (float)age * 0.2f, 0xaf00, Vec2f(size, size), Color(1.0f, 0.85f, 0.25f));
					}
				}
				if (gPoof <= 0)
					return;
				const int age = POOF_FRAMES - gPoof;
				const float x = (float)emu().readMemory16(0xffffb010);
				const float y = (float)emu().readMemory16(0xffffb014);
				for (int k = 0; k < 9; ++k)
				{
					const float angle = (float)k * 0.7f + (float)age * 0.03f;
					const float distance = 5.0f + (float)age * (0.8f + (float)(k % 3) * 0.25f);
					drawScaled(PUFF_1 + std::min(age / 8, 2), x + std::cos(angle) * distance, y + std::sin(angle) * distance, 0xaf00, golden ? Vec2f(1.9f, 1.9f) : Vec2f(1.5f, 1.5f), golden ? Color(1.0f, 0.85f, 0.25f) : Color::WHITE);
				}
			}

			bool isMischief(int prank)  { return (prank >= friends::PRANK_BUTTONS && prank <= friends::PRANK_SCRIBBLES) || (prank == friends::PRANK_ALARM && gNoAir); }

			void clearGuest()
			{
				if (gCurrent == friends::PRANK_SWAP)
					endSwap();
				if (gCurrent == friends::PRANK_KNUCKLES)
					knucklesshow::clear();
				if (gCurrent == friends::PRANK_BANANA || gCurrent == friends::PRANK_BADNIKS)
					droppranks::stop();
				if (gCurrent == friends::PRANK_VISIT)
					visitjobs::stop();
				if (isMischief(gCurrent))
					mischief::stop();
				if (gCurrent == friends::PRANK_WAWARIO)
					wawarioprank::stop();
				if (gCurrent == friends::PRANK_KICK)
					wawarioprank::stop();
				gPoof = 0;
				if (gGuest.holdsCharacter() && emu().readMemory8(0xffffb020) == 0x0e)
					emu().writeMemory8(0xffffb020, 0x0f);		// Let go
				gGuest.clear();
				gGuestSaid = 0;
			}

			void updateWeight(int left)
			{
				const float x = (float)emu().readMemory16(0xffffb010);
				const float y = (float)emu().readMemory16(0xffffb014);
				Trap& weight = gTrap;
				if (gFlat > 0)
				{
					if (gFlat < 60 && isFree())
					{
						// Flat things don't run
						emu().writeMemory16(0xffffb018, 0);
						emu().writeMemory16(0xffffb01c, 0);
						ControlsIn::instance().removeInputFlags(0, 0x007f);
					}
					if (++gFlat == 62)
						gearsounds::play(Sound::PRANK);
					if (gFlat > FLAT_FRAMES)
						gFlat = 0;
				}
				if (weight.mTicks < 0)
				{
					if (gFrames < WARNING_FRAMES || left < 170 || --gTrapWait > 0 || gFlat > 0)
						return;
					weight.mTicks = 0;
					weight.mUsed = 0;
					weight.mX = x;
					weight.mGround = y + 18.0f;
				}
				++weight.mTicks;
				if (weight.mUsed == 0)
				{
					if (weight.mTicks < 78)
					{
						// The shadow is where they'll be if they go on like that: standing still doesn't help, and neither does running. But turning around does,
						// and so does stopping, at the last moment
						const float speed = (float)(int16)emu().readMemory16(0xffffb018) / 256.0f;
						const float ahead = clamp(speed * (float)std::min(84 - weight.mTicks + 26, 40), -190.0f, 190.0f);
						const float most = 5.0f + std::fabs(speed) * 1.6f;
						weight.mX += clamp(x + ahead - weight.mX, -most, most);
						float ground = y + 18.0f;
						findGround(roundToInt(weight.mX), roundToInt(y) - 24, 160, ground);
						weight.mGround = ground;
						weight.mY = weight.mGround - 330.0f;
						weight.mSpeed = 3.0f;
						if (weight.mTicks % 16 == 1)
							gearsounds::play(Sound::AIM);
						return;
					}
					if (weight.mTicks < 84)
						return;
					weight.mSpeed = std::min(weight.mSpeed + 0.9f, 15.0f);
					const float before = weight.mY;
					weight.mY += weight.mSpeed;
					const bool below = (y + 18.0f > before && y - 18.0f < weight.mY && std::fabs(x - weight.mX) < 28.0f && isFree() && !isUntouchable());
					if (below && !isOnGround())
						emu().writeMemory16(0xffffb01a, (uint16)(int16)(weight.mSpeed * 256.0f));		// Down they go, too
					if (weight.mY < weight.mGround)
						return;
					weight.mY = weight.mGround;
					weight.mUsed = 1;
					playSound(0x5f);
					if (below || (std::fabs(x - weight.mX) < 28.0f && std::fabs(y + 18.0f - weight.mGround) < 30.0f && isFree() && !isUntouchable()))
					{
						gFlat = 1;
						onHappened();
					}
					return;
				}
				if (++weight.mUsed > 44)
				{
					weight.mTicks = -1;
					gTrapWait = 80;
				}
			}

			// How the character looks. Their sprites were put there by the game just now, whichever character it is
			void moveCharacter(const Vec2i& place, uint16 queue)
			{
				const Vec2i position((int)emu().readMemory16(0xffffb010) - (int)emu().readMemory16(0xffffee80), (int)emu().readMemory16(0xffffb014) - (int)emu().readMemory16(0xffffee84));
				const uint16 atex = 0x40 + std::min<uint16>(emu().readMemory8(0xffffb038), 2) * 0x20;
				const SpriteManager& sprites = RenderParts::instance().getSpriteManager();
				const auto change = [&](RenderItem* item)
				{
					if (item->getType() != RenderItem::Type::PALETTE_SPRITE)
						return;
					renderitems::PaletteSpriteInfo& sprite = *static_cast<renderitems::PaletteSpriteInfo*>(item);
					if ((sprite.mAtex & 0x1e0) != atex || std::abs(sprite.mPosition.x - position.x) > 24 || std::abs(sprite.mPosition.y - position.y) > 24 || sprite.mRenderQueue >= 0xe000)
						return;
					sprite.mPosition += place - position;
					sprite.mRenderQueue = (uint16)(queue + (sprite.mRenderQueue & 0x03));
					sprite.mPriorityFlag = true;			// Nothing of the level in front of it
				};
				for (RenderItem* item : sprites.getAddedItems())
					change(item);
				for (int context = 0; context < RenderItem::NUM_LIFETIME_CONTEXTS; ++context)
				{
					for (RenderItem* item : sprites.getRenderItems((RenderItem::LifetimeContext)context))
						change(item);
				}
			}

			void changeCharacter(const Vec2f& scale, const Color* tint)
			{
				const Vec2i position((int)emu().readMemory16(0xffffb010) - (int)emu().readMemory16(0xffffee80), (int)emu().readMemory16(0xffffb014) - (int)emu().readMemory16(0xffffee84));
				const uint16 atex = 0x40 + std::min<uint16>(emu().readMemory8(0xffffb038), 2) * 0x20;
				const SpriteManager& sprites = RenderParts::instance().getSpriteManager();
				const auto change = [&](RenderItem* item)
				{
					if (item->getType() != RenderItem::Type::PALETTE_SPRITE)
						return;
					renderitems::PaletteSpriteInfo& sprite = *static_cast<renderitems::PaletteSpriteInfo*>(item);
					if ((sprite.mAtex & 0x1e0) != atex || std::abs(sprite.mPosition.x - position.x) > 12 || std::abs(sprite.mPosition.y - position.y) > 12)
						return;
					if (scale != Vec2f(1.0f, 1.0f))
					{
						// With the feet staying where they are
						const Transform2D& old = sprite.mTransformation;
						sprite.mTransformation.setByMatrix(old.mMatrix[0] * scale.x, old.mMatrix[1] * scale.x, old.mMatrix[2] * scale.y, old.mMatrix[3] * scale.y);
						sprite.mPosition.y += roundToInt((1.0f - scale.y) * 19.0f);
					}
					if (nullptr != tint)
						sprite.mTintColor = *tint;
				};
				for (RenderItem* item : sprites.getAddedItems())
					change(item);
				for (int context = 0; context < RenderItem::NUM_LIFETIME_CONTEXTS; ++context)
				{
					for (RenderItem* item : sprites.getRenderItems((RenderItem::LifetimeContext)context))
						change(item);
				}
			}

			void drawPicture(int picture, float x, float y, uint16 queue)
			{
				const Vec2i position(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], position, 0, 0, queue, Color::WHITE);
			}

			void drawScaled(int picture, float x, float y, uint16 queue, const Vec2f& scale, const Color& color)
			{
				const Vec2i position(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], position, 0, 0x40, queue, color, 0.0f, scale);
			}

			void drawBar(float left, float top, float width, float height, const Color& color, uint16 queue)
			{
				const Recti rect(roundToInt(left) - (int)emu().readMemory16(0xffffee80), roundToInt(top) - (int)emu().readMemory16(0xffffee84), std::max(roundToInt(width), 1), std::max(roundToInt(height), 1));
				RenderParts::instance().getSpriteManager().addRectangle(rect, color, queue, SpacesManager::Space::SCREEN, false);
			}

			void say(const std::string& text, int frames)
			{
				gSpeech.mText = text;
				gSpeech.mFrames = frames;
				gSpeech.mAge = 0;
			}

			// Until the next picture, or since the last one if that isn't long ago; anything else is a big number
			int getShotTime()
			{
				for (int k = 0; k < NUM_SHOTS; ++k)
				{
					const int time = gFrames - FIRST_SHOT - k * SHOT_STEP;
					if (time >= -AIM_CAMERA && time < 40)
						return time;
				}
				return 10000;
			}

			void throwPoster(float target = 100.0f)			// How far ahead of the character it lands
			{
				const bool facingLeft = (emu().readMemory8(0xffffb02a) & 0x01) != 0;
				const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
				Poster poster;
				poster.mPosition = Vec2f(gVisitor.mX, gVisitor.mY + 8.0f);
				if (std::fabs(poster.mPosition.x - character.x) > 200.0f || robotnikraid::isSolid(roundToInt(poster.mPosition.x), roundToInt(poster.mPosition.y)))
					poster.mPosition = Vec2f(character.x, character.y - 24.0f);			// He may be in the middle of a wall
				// So it comes down ahead of them, however fast they are
				const float ahead = character.x + (facingLeft ? -target : target) - poster.mPosition.x;
				poster.mSpeed = Vec2f((float)(int16)emu().readMemory16(0xffffb018) / 256.0f + ahead / 50.0f, -4.6f);
				gPosters.push_back(poster);
			}

			// Thrown up into the air, and covered in soot
			bool blowUp()
			{
				if (!isFree() || isUntouchable())
					return false;
				gShocked = 70;
				emu().writeMemory16(0xffffb01a, 0xfb00);
				emu().writeMemory8(0xffffb02a, (emu().readMemory8(0xffffb02a) | 0x02) & ~0x28);
				emu().writeMemory8(0xffffb040, 0);
				return true;
			}

			void popBomb(const Vec2f& position)
			{
				// Nobody loses anything. And some of them are a bit too old
				++gKnocked;
				if (gKnocked % 4 != 3)
				{
					robotnikraid::spawnExplosion(roundToInt(position.x), roundToInt(position.y) - 10);
					robotnikraid::spawnExplosion(roundToInt(position.x) - 14, roundToInt(position.y) - 18);
					robotnikraid::spawnExplosion(roundToInt(position.x) + 13, roundToInt(position.y) - 22);
					playSound(0xb4);
					const float x = (float)emu().readMemory16(0xffffb010);
					const float y = (float)emu().readMemory16(0xffffb014);
					if (std::fabs(x - position.x) < 42.0f && std::fabs(y + 4.0f - position.y) < 44.0f && blowUp())
					{
						++gBlown;
						if (gSpeech.mFrames < 30)
							say((gBlown == 1) ? "BULLSEYE! HOHOHO!" : "KABOOM! Again!", 90);
					}
					return;
				}
				say("...CONFETTI?! Who PACKED these?!", 120);
				gearsounds::play(Sound::PRANK);
				for (int k = 0; k < 26; ++k)
				{
					Confetti bit;
					bit.mPosition = Vec2f(position.x, position.y - 10.0f);
					const float angle = -3.1416f * (0.08f + 0.84f * roll());
					const float speed = 2.0f + roll() * 3.6f;
					bit.mSpeed = Vec2f(std::cos(angle) * speed, std::sin(angle) * speed);
					bit.mColor = k % 6;
					bit.mTicks = -(int)(roll() * 30.0f);
					gConfetti.push_back(bit);
				}
			}

			void updatePosters()
			{
				const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
				const float speed = (float)(int16)emu().readMemory16(0xffffb018) / 256.0f;
				for (Poster& poster : gPosters)
				{
					++poster.mTicks;
					if (poster.mPhase == Poster::Phase::STANDING && gJob == Job::BOMBS)
					{
						if (poster.mTicks == FUSE_FRAMES)
						{
							popBomb(poster.mPosition);
							if (gKnocked % 4 != 3)
								poster.mTicks = 100000;			// Nothing left of it
						}
						continue;
					}
					if (poster.mPhase == Poster::Phase::STANDING)
					{
						if (std::fabs(poster.mPosition.x - character.x) < 16.0f && character.y > poster.mPosition.y - 62.0f && character.y < poster.mPosition.y + 14.0f)
						{
							// Down with it!
							poster.mPhase = Poster::Phase::KNOCKED;
							poster.mTicks = 0;
							const float direction = (std::fabs(speed) > 0.1f) ? ((speed > 0.0f) ? 1.0f : -1.0f) : ((poster.mPosition.x > character.x) ? 1.0f : -1.0f);
							poster.mSpeed = Vec2f(speed * 1.15f + direction * 1.5f, -5.0f);
							++gKnocked;
							gearsounds::play(Sound::KICK);
							if (gFrames < LAST_WORDS && gSpeech.mFrames < 40)
								say((gKnocked == 1) ? "HEY! That was my best printer paper!" : (gKnocked == 2) ? "STOP that! Do you know what ink costs?!" : "NOT AGAIN!", 100);
						}
						continue;
					}
					poster.mSpeed.y = std::min(poster.mSpeed.y + 0.22f, 7.0f);
					if (poster.mPhase == Poster::Phase::KNOCKED)
					{
						poster.mPosition += poster.mSpeed;
						poster.mAngle += (poster.mSpeed.x > 0.0f) ? 0.19f : -0.19f;
						continue;
					}
					// It tumbles like paper does, and lands upright. He's a genius, after all
					poster.mAngle = std::sin((float)poster.mTicks * 0.16f) * 0.5f;
					const int headX = roundToInt(poster.mPosition.x + poster.mSpeed.x);
					if (!robotnikraid::isSolid(headX, roundToInt(poster.mPosition.y) - 12))
						poster.mPosition.x += poster.mSpeed.x;
					else
						poster.mSpeed.x = 0.0f;
					poster.mPosition.y += poster.mSpeed.y;
					if (poster.mSpeed.y > 0.0f && robotnikraid::isSolid(roundToInt(poster.mPosition.x), roundToInt(poster.mPosition.y)))
					{
						int y = roundToInt(poster.mPosition.y);
						for (int k = 0; k < 16 && robotnikraid::isSolid(roundToInt(poster.mPosition.x), y - 1); ++k)
							--y;
						poster.mPosition.y = (float)y;
						poster.mPhase = Poster::Phase::STANDING;
						poster.mAngle = 0.0f;
						poster.mTicks = 0;
						gearsounds::play(Sound::TAP);
					}
				}
				gPosters.erase(std::remove_if(gPosters.begin(), gPosters.end(), [&](const Poster& poster)
				{
					return (poster.mPhase != Poster::Phase::STANDING && poster.mTicks > 240) || (gJob == Job::BOMBS && poster.mTicks > FUSE_FRAMES + 130) || std::fabs(poster.mPosition.x - character.x) > 900.0f || std::fabs(poster.mPosition.y - character.y) > 700.0f;
				}), gPosters.end());
			}

			void updateBombs()
			{
				if (gFrames == 130)
					say(getTipster() + " told me EVERYTHING! You're DOOMED!", 130);
				else if (gFrames == FIRST_BOMB - 40)
					say("BOMBS AWAY!", 90);
				for (int k = 0; k < NUM_BOMBS; ++k)
				{
					if (gFrames == FIRST_BOMB + k * BOMB_STEP)
						throwPoster(20.0f + roll() * 60.0f);
				}
				if (gFrames == LAST_WORDS + 30)
					say((gBlown > 0) ? "HOHOHO! Boom! Did you see that?!" : "Out of bombs?! You were LUCKY!", 170);
				for (Confetti& bit : gConfetti)
				{
					++bit.mTicks;
					bit.mSpeed.x *= 0.96f;
					bit.mSpeed.y = std::min(bit.mSpeed.y * 0.98f + 0.10f, 0.9f);
					bit.mPosition += bit.mSpeed;
				}
				gConfetti.erase(std::remove_if(gConfetti.begin(), gConfetti.end(), [](const Confetti& bit) { return bit.mTicks > 110; }), gConfetti.end());
			}

			// He carries and locks them up, but nothing else gets to hurt them meanwhile. Seven frames of the time they can't be hurt
			// again are before the blinking starts
			void protect(int frames)
			{
				// The character blinks by this counter: without this bit, it isn't drawn, and it stays like that for as long as somebody holds it
				frames |= 0x04;
				if (emu().readMemory8(0xffffb034) < frames)
					emu().writeMemory8(0xffffb034, (uint8)frames);
			}

			void updateCage()
			{
				const float x = (float)emu().readMemory16(0xffffb010);
				const float y = (float)emu().readMemory16(0xffffb014);
				const int left = INFOS[friends::PRANK_VISIT].mFrames - gFrames;
				Cage& cage = gCage;
				++cage.mTicks;
				cage.mShake = std::max(cage.mShake - 1, 0);
				const bool pressed = (ControlsIn::instance().getGamepad(0).mCurrentInput & 0x0070) != 0;
				const bool justPressed = (pressed && !gPressed);
				gPressed = pressed;
				if (gFrames == 130 && gJob == Job::CAGE)
					say(getTipster() + " said you'd be here. Hold still!", 130);
				if (gFrames == LAST_WORDS + 60 && cage.mPhase == Cage::Phase::AWAY && gKnocked == 0 && gJob == Job::CAGE)
					say("Out of cages?! Bah! I'll get you yet!", 160);
				switch (cage.mPhase)
				{
					case Cage::Phase::AWAY:
						if (gJob == Job::CAGE && gFrames > 290 && left > 300 && cage.mTicks > 70 && cage.mTries < MAX_CAGES && gKnocked == 0)
						{
							cage.mPhase = Cage::Phase::SHADOW;
							cage.mTicks = 0;
							cage.mX = x;
							cage.mGround = y + 18.0f;
							++cage.mTries;
						}
						break;

					case Cage::Phase::SHADOW:
					{
						// As with the weight: the shadow is a bit too slow for whoever runs
						if (cage.mTicks < 58)
						{
							cage.mX += clamp(x + (float)(int16)emu().readMemory16(0xffffb018) / 256.0f * 10.0f - cage.mX, -5.4f, 5.4f);
							findGround(roundToInt(cage.mX), roundToInt(y) - 24, 160, cage.mGround);
							if (cage.mTicks % 16 == 1)
								gearsounds::play(Sound::AIM);
						}
						else if (cage.mTicks > 72)
						{
							cage.mPhase = Cage::Phase::FALLING;
							cage.mTicks = 0;
							cage.mY = cage.mGround - 300.0f;
							cage.mSpeed = 4.0f;
						}
						break;
					}

					case Cage::Phase::FALLING:
						if (gJob == Job::CLAW)
							protect(7);
						cage.mSpeed = std::min(cage.mSpeed + 0.8f, 14.0f);
						cage.mY += cage.mSpeed;
						if (cage.mY < cage.mGround)
							break;
						cage.mY = cage.mGround;
						cage.mTicks = 0;
						cage.mShakes = 0;
						cage.mShake = 12;
						gearsounds::play(Sound::KICK);
						playSound(0x5f);
						if (std::fabs(x - cage.mX) < 24.0f && std::fabs(y + 18.0f - cage.mGround) < 26.0f && isFree() && (gJob == Job::CLAW || !isUntouchable()) && (emu().readMemory8(0xffffb02a) & 0x08) == 0)
						{
							cage.mPhase = Cage::Phase::CAUGHT;
							cage.mX = x;
							++gKnocked;
							gVisitor.mLaughAfter = gVisitor.mAge + 20;
							say((gJob == Job::CLAW) ? "Welcome to MY JAIL! HOHOHO!" : "GOTCHA! HOHOHO! Finally!", 130);
							RMX_LOG_INFO("Pranks: caught in Robotnik's cage");
						}
						else
						{
							cage.mPhase = Cage::Phase::EMPTY;
							static const char* const LINES[MAX_CAGES] = { "MISSED?! Hold STILL!", "Stop MOVING! These are expensive!", "ARGH! Again!", "That was my LAST one!" };
							say((gJob == Job::CLAW) ? "Bah! My jail's FULL anyway!" : LINES[(cage.mTries - 1) & 3], 110);
						}
						break;

					case Cage::Phase::CAUGHT:
					{
						protect((left < 112 || cage.mTicks >= CAGE_FRAMES - 2 || cage.mShakes >= CAGE_SHAKES - 1) ? 90 : 7);
						if (!isFree() || std::fabs(y + 18.0f - cage.mGround) > 60.0f)
						{
							cage.mPhase = Cage::Phase::EMPTY;
							cage.mTicks = 0;
							break;
						}
						emu().writeMemory16(0xffffb010, (uint16)roundToInt(cage.mX));
						emu().writeMemory16(0xffffb018, 0);
						emu().writeMemory16(0xffffb01c, 0);
						if (justPressed)
						{
							++cage.mShakes;
							cage.mShake = 8;
							if (cage.mShakes % 3 == 1)
								gearsounds::play(Sound::KICK);
							if (cage.mShakes == CAGE_SHAKES / 2)
								say("Stop that! You're scratching the PAINT!", 110);
						}
						ControlsIn::instance().removeInputFlags(0, 0x007f);
						if (cage.mShakes >= CAGE_SHAKES || cage.mTicks >= CAGE_FRAMES || left < 110)
						{
							const bool broken = (cage.mShakes >= CAGE_SHAKES);
							cage.mPhase = Cage::Phase::BROKEN;
							cage.mTicks = 0;
							playSound(0x6e);
							if (broken)
								robotnikraid::spawnExplosion(roundToInt(cage.mX), roundToInt(cage.mGround) - 34);
							say(broken ? "MY CAGE! That was real EGGNIUM!" : "Who forgot to LOCK it?! ...Me?!", 160);
						}
						break;
					}

					case Cage::Phase::EMPTY:
					case Cage::Phase::BROKEN:
						if (cage.mTicks > 70)
						{
							cage.mPhase = Cage::Phase::AWAY;
							cage.mTicks = 0;
						}
						break;
				}
			}

			Vec2f getRayGun()
			{
				return Vec2f(gVisitor.mX + (gVisitor.mFacingRight ? 26.0f : -26.0f), gVisitor.mY + 8.0f + std::sin((float)gVisitor.mAge * 0.06f) * 4.0f);
			}

			void updateRay()
			{
				const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
				Ray& ray = gRay;
				++ray.mTicks;
				if (gFrames == 130)
					say("Thank you, " + (gIsRobotniks ? std::string("my radar") : gFrom) + "! TARGET FOUND!", 130);
				if (gFrames == LAST_WORDS + 60)
					say((ray.mHits == 0) ? "Not ONE hit?! I need glasses! ...I HAVE glasses!" : (ray.mHits < 3) ? "HOHOHO! Medium rare!" : "HOHOHO! Crispy! Just how I like it!", 170);
				switch (ray.mPhase)
				{
					case Ray::Phase::AWAY:
						if (gFrames > 270 && gFrames < LAST_WORDS - 150 && ray.mShots < MAX_SHOTS && ray.mTicks > 40)
						{
							ray.mPhase = Ray::Phase::AIMING;
							ray.mTicks = 0;
							ray.mAim = Vec2f(gVisitor.mX, gVisitor.mY);
						}
						break;

					case Ray::Phase::AIMING:
					{
						Vec2f step = character - ray.mAim;
						const float distance = std::sqrt(step.x * step.x + step.y * step.y);
						const float speed = 2.5f + (float)ray.mTicks * 0.09f;
						ray.mAim = (distance <= speed || distance > 500.0f) ? character : (ray.mAim + step * (speed / distance));
						if (ray.mTicks % 20 == 1)
							gearsounds::play(Sound::BLIP);
						if (ray.mTicks >= 80)
						{
							ray.mPhase = Ray::Phase::LOCKED;
							ray.mTicks = 0;
							gearsounds::play(Sound::AIM);
							if (ray.mShots == 0)
								say("Say goodbye!", 60);
						}
						break;
					}

					case Ray::Phase::LOCKED:
						if (ray.mTicks < 34)
							break;
						ray.mPhase = Ray::Phase::FIRING;
						ray.mTicks = 0;
						++ray.mShots;
						playSound(0x45);
						robotnikraid::spawnExplosion(roundToInt(ray.mAim.x), roundToInt(ray.mAim.y));
						if (std::fabs(character.x - ray.mAim.x) < 24.0f && std::fabs(character.y - ray.mAim.y) < 30.0f && blowUp())
						{
							++ray.mHits;
							say((ray.mHits == 1) ? "A HIT! I'm a GENIUS!" : "And ANOTHER one! Hohoho!", 90);
						}
						else if (ray.mShots < MAX_SHOTS)
						{
							say((ray.mShots & 1) ? "Missed! Do you KNOW my power bill?!" : "Hold STILL, you pest!", 90);
						}
						break;

					case Ray::Phase::FIRING:
						if (ray.mTicks > 18)
						{
							ray.mPhase = Ray::Phase::AWAY;
							ray.mTicks = 0;
						}
						break;
				}
			}

			// ----- The claw -----

			float smoothen(float share)
			{
				return share * share * (3.0f - 2.0f * share);
			}

			float getBob()
			{
				return std::sin((float)gVisitor.mAge * 0.06f) * 4.0f;
			}

			Vec2f getClawPosition()
			{
				return Vec2f(gVisitor.mX, gVisitor.mY + getBob() + 35.0f + gClaw.mLength);
			}

			Vec2f getClawTarget()
			{
				// Above the character, a bit ahead. Once he's decided, he stays there
				if (gClaw.mPhase != Claw::Phase::HOVERING)
					return Vec2f(gVisitor.mX, gVisitor.mY);
				return Vec2f((float)emu().readMemory16(0xffffb010) + (float)(int16)emu().readMemory16(0xffffb018) / 256.0f * 14.0f, (float)emu().readMemory16(0xffffb014) - 92.0f);
			}

			bool hasSpace(float x, float y)
			{
				static const int POINTS[8][2] = { { -10, -17 }, { 10, -17 }, { -10, 0 }, { 10, 0 }, { -10, 16 }, { 10, 16 }, { 0, -18 }, { 0, 17 } };
				for (const auto& point : POINTS)
				{
					if (robotnikraid::isSolid(roundToInt(x) + point[0], roundToInt(y) + point[1]))
						return false;
				}
				return true;
			}

			void updateClaw()
			{
				const float x = (float)emu().readMemory16(0xffffb010);
				const float y = (float)emu().readMemory16(0xffffb014);
				Claw& claw = gClaw;
				++claw.mTicks;
				const bool pressed = (ControlsIn::instance().getGamepad(0).mCurrentInput & 0x0070) != 0;
				const bool justPressed = (pressed && !gPressed);
				gPressed = pressed;
				if (gFrames == 130)
					say(getTipster() + " says there's a PRIZE here!", 130);
				switch (claw.mPhase)
				{
					case Claw::Phase::AWAY:
						claw.mLength = std::max(claw.mLength - 1.5f, 0.0f);
						if (gFrames > 270 && gFrames < LAST_WORDS - 330 && claw.mTicks > 60 && claw.mTries < MAX_GRABS && gKnocked == 0)
						{
							claw.mPhase = Claw::Phase::HOVERING;
							claw.mTicks = 0;
							++claw.mTries;
						}
						break;

					case Claw::Phase::HOVERING:
						if (claw.mTicks % 20 == 1)
							gearsounds::play(Sound::BLIP);
						if ((claw.mTicks > 70 && std::fabs(x - gVisitor.mX) < 14.0f) || claw.mTicks > 150)
						{
							claw.mPhase = Claw::Phase::LOCKED;
							claw.mTicks = 0;
							gearsounds::play(Sound::AIM);
						}
						break;

					case Claw::Phase::LOCKED:
						if (claw.mTicks > 20)
						{
							claw.mPhase = Claw::Phase::DROPPING;
							claw.mTicks = 0;
							claw.mSpeed = 1.0f;
						}
						break;

					case Claw::Phase::DROPPING:
					{
						const float before = getClawPosition().y;
						claw.mSpeed = std::min(claw.mSpeed + 0.45f, 7.0f);
						claw.mLength += claw.mSpeed;
						const Vec2f position = getClawPosition();
						const float goal = y - HANGING_BELOW;
						if (std::fabs(x - position.x) < 17.0f && goal > before - 14.0f && goal < position.y + 4.0f && isFree() && !isUntouchable())
						{
							claw.mPhase = Claw::Phase::CARRYING;
							claw.mTicks = 0;
							claw.mShakes = 0;
							claw.mBumped = false;
							claw.mStart = claw.mPosition = Vec2f(x, y);
							++gKnocked;
							// On their feet, if they had any use for them now
							const uint8 radiusY = emu().readMemory8(0xffffb044);
							const uint8 radiusX = emu().readMemory8(0xffffb045);
							if (radiusX != 0 && radiusY != 0)
							{
								emu().writeMemory8(0xffffb01e, radiusY);
								emu().writeMemory8(0xffffb01f, radiusX);
							}
							emu().writeMemory8(0xffffb03d, 0);
							gearsounds::play(Sound::KICK);
							playSound(0x5f);
							say("GOT IT! The MASTER EMERA... huh?", 120);
							RMX_LOG_INFO("Pranks: caught by Robotnik's claw");
							break;
						}
						float ground = 0.0f;
						if (claw.mLength > 110.0f || findGround(roundToInt(position.x), roundToInt(before) + 12, std::max(roundToInt(position.y - before), 2) + 2, ground))
						{
							claw.mPhase = Claw::Phase::MISSED;
							claw.mTicks = 0;
							gearsounds::play(Sound::KICK);
							static const char* const LINES[MAX_GRABS] = { "This thing is RIGGED!", "The prize MOVED! That's CHEATING!", "One more! I have COINS!", "I want my money BACK!" };
							say(LINES[(claw.mTries - 1) & 3], 110);
						}
						break;
					}

					case Claw::Phase::MISSED:
					case Claw::Phase::LOST:
						if (claw.mTicks > 16)
							claw.mLength = std::max(claw.mLength - 1.8f, 0.0f);
						if (claw.mTicks > 60)
						{
							claw.mPhase = Claw::Phase::AWAY;
							claw.mTicks = 0;
						}
						break;

					case Claw::Phase::CARRYING:
					{
						const auto letGo = [&]()
						{
							claw.mPhase = Claw::Phase::LOST;
							claw.mTicks = 0;
							if (emu().readMemory8(0xffffb005) == 0x02)
							{
								emu().writeMemory8(0xffffb020, 0x0f);		// Tumbling
								protect(120);								// Who knows what's below
							}
						};
						// Not "isFree": being grabbed is one of the things it's looking for
						if (emu().readMemory8(0xffffb005) != 0x02 || emu().readMemory8(0xffffb02e) != 0)
						{
							letGo();
							break;
						}
						if (justPressed)
						{
							++claw.mShakes;
							if (claw.mShakes % 3 == 1)
								gearsounds::play(Sound::SQUEAK_STEP);
						}
						ControlsIn::instance().removeInputFlags(0, 0x007f);
						if (claw.mTicks == 125)
							say("You're not an EMERALD!", 80);
						else if (claw.mTicks == 210)
							say("And HEAVY! How many chili dogs WAS that?!", 110);

						// Up, off to one side and the other, and back again. Walls and ceilings are in the way as usual
						const float up = smoothen(saturate((float)claw.mTicks / 60.0f)) * smoothen(saturate((float)(360 - claw.mTicks) / 40.0f));
						const float around = (claw.mTicks > 40 && claw.mTicks < 320) ? std::sin((float)(claw.mTicks - 40) / 280.0f * 6.2832f) : 0.0f;
						const Vec2f goal(claw.mStart.x + around * 96.0f * (gVisitor.mFacingRight ? -1.0f : 1.0f), claw.mStart.y - 8.0f - up * 28.0f);
						const float stepX = clamp(goal.x - claw.mPosition.x, -3.0f, 3.0f);
						const float stepY = clamp(goal.y - claw.mPosition.y, -2.5f, 2.5f);
						if (hasSpace(claw.mPosition.x, claw.mPosition.y + stepY) || (stepY < 0.0f && claw.mTicks < 6))
							claw.mPosition.y += stepY;
						if (hasSpace(claw.mPosition.x + stepX, claw.mPosition.y))
						{
							claw.mPosition.x += stepX;
						}
						else if (!claw.mBumped && std::fabs(stepX) > 1.0f)
						{
							claw.mBumped = true;
							gearsounds::play(Sound::KICK);
							say("Oops! Mind your head!", 80);
						}
						claw.mLength = std::max(claw.mLength - 1.0f, 10.0f);
						const float shaking = (claw.mTicks > 210 && claw.mTicks < 290) ? (((claw.mTicks / 3) & 1) ? 1.5f : -1.5f) : 0.0f;
						emu().writeMemory32(0xffffb010, (uint32)(int)((claw.mPosition.x + shaking) * 65536.0f));
						emu().writeMemory32(0xffffb014, (uint32)(int)(claw.mPosition.y * 65536.0f));
						emu().writeMemory16(0xffffb018, 0);
						emu().writeMemory16(0xffffb01a, 0);
						emu().writeMemory16(0xffffb01c, 0);
						emu().writeMemory8(0xffffb020, 0x0e);			// As when a badnik in Flying Battery grabs them
						emu().writeMemory8(0xffffb026, 0);
						emu().writeMemory8(0xffffb02a, (emu().readMemory8(0xffffb02a) | 0x02) & ~0x2c);
						emu().writeMemory8(0xffffb02f, 0);
						emu().writeMemory8(0xffffb040, 0);
						protect(7);
						gVisitor.mX += clamp(claw.mPosition.x - gVisitor.mX, -4.0f, 4.0f);
						gVisitor.mY = claw.mPosition.y - HANGING_BELOW - 35.0f - claw.mLength - getBob();

						float ground = 0.0f;
						if (claw.mShakes >= CLAW_SHAKES && findGround(roundToInt(claw.mPosition.x), roundToInt(claw.mPosition.y), 260, ground))
						{
							letGo();
							playSound(0x6e);
							say("My claw! You SLIPPERY little pest!", 130);
						}
						else if (claw.mTicks > 372)
						{
							// Right where they were. Not that they could go anywhere
							letGo();
							emu().writeMemory8(0xffffb034, 7);
							gCage = Cage();
							gCage.mPhase = Cage::Phase::FALLING;
							gCage.mX = claw.mPosition.x;
							gCage.mGround = claw.mPosition.y + 18.0f;
							findGround(roundToInt(claw.mPosition.x), roundToInt(claw.mPosition.y), 160, gCage.mGround);
							gCage.mY = gCage.mGround - 330.0f;
							gCage.mSpeed = 2.0f;
							say("Off to JAIL with you!", 80);
						}
						break;
					}
				}
			}

			void updatePhotos();

			void updateVisit()
			{
				const int left = INFOS[friends::PRANK_VISIT].mFrames - gFrames;
				if (gFrames == 1)
					gVisitor.mLaughAfter = LAST_WORDS + 20;
				if (gShocked > 0)
					--gShocked;
				const Vec2f above = getClawTarget();
				gVisitor.update((left > 60) ? 0.9f : 0.0f, (gClaw.mPhase == Claw::Phase::AWAY) ? nullptr : &above, (gJob == Job::STAND_IN) ? 14.0f : (gJob >= Job::VACUUM) ? 24.0f : 34.0f);		// With the face below what's being said
				if (gSpeech.mFrames > 0)
				{
					--gSpeech.mFrames;
					++gSpeech.mAge;
				}
				updatePosters();
				if (gJob >= Job::VACUUM)
					visitjobs::update(gFrames, left, gVisitor);
				else if (gJob == Job::BOMBS)
					updateBombs();
				else if (gJob == Job::CAGE)
					updateCage();
				else if (gJob == Job::RAY)
					updateRay();
				else if (gJob == Job::CLAW)
				{
					updateClaw();
					if (gCage.mPhase != Cage::Phase::AWAY)
						updateCage();
				}
				else
					updatePhotos();
			}

			void updatePhotos()
			{
				if (gFrames == 130)
					say("There you are! " + getTipster() + " called me!", 130);
				for (int k = 0; k < NUM_SHOTS; ++k)
				{
					const int time = gFrames - FIRST_SHOT - k * SHOT_STEP;
					static const char* const LINES[NUM_SHOTS] = { "Say \"MUSTACHE\"!", "Your other good side! If there is one!", "And one for my fridge!" };
					if (time == -AIM_CAMERA)
						say(LINES[k], AIM_CAMERA + 10);
					else if (time == 0)
						gearsounds::play(Sound::CAMERA);
					else if (time == 30)
						throwPoster(70.0f + (float)k * 45.0f);
				}
				if (gFrames == LAST_WORDS)
				{
					say((gKnocked == 0) ? "HOHOHO! You'll be famous!" : (gKnocked < NUM_SHOTS) ? "Hmpf! I still have the negatives!" : "My beautiful posters! I'm sending you the bill!", 170);
					RMX_LOG_INFO("Pranks: " << gKnocked << " of Robotnik's posters are down");
				}
			}

			void drawCage(float fade)
			{
				const Cage& cage = gCage;
				if (cage.mPhase == Cage::Phase::AWAY)
					return;
				if (cage.mPhase == Cage::Phase::SHADOW || cage.mPhase == Cage::Phase::FALLING)
				{
					const float near = (cage.mPhase == Cage::Phase::FALLING) ? 1.0f : (0.35f + 0.5f * (float)cage.mTicks / 72.0f);
					const bool blink = (cage.mTicks >= 58 || cage.mPhase == Cage::Phase::FALLING) && ((cage.mTicks / 4) & 1);
					for (int k = 0; k < 4; ++k)
					{
						static const float WIDTHS[4] = { 0.7f, 1.0f, 0.94f, 0.6f };
						drawBar(cage.mX - 58.0f * near * WIDTHS[k] * 0.5f, cage.mGround - 3.0f + (float)k * 2.0f, 58.0f * near * WIDTHS[k], 2.0f, blink ? Color(0.9f, 0.0f, 0.0f, 0.65f) : Color(0.0f, 0.0f, 0.0f, 0.45f), 0x9e10);
					}
				}
				if (cage.mPhase == Cage::Phase::SHADOW)
					return;
				const float shake = (cage.mShake > 0) ? (((cage.mShake / 2) & 1) ? 1.5f : -1.5f) : 0.0f;
				float alpha = fade;
				float up = 0.0f;
				if (cage.mPhase == Cage::Phase::EMPTY || cage.mPhase == Cage::Phase::BROKEN)
				{
					// Off it goes, the way it came
					up = std::max((float)(cage.mTicks - 24), 0.0f);
					up = up * up * 0.16f;
					if (cage.mPhase == Cage::Phase::BROKEN)
						alpha *= saturate((float)(44 - cage.mTicks) / 24.0f);
				}
				drawScaled(CAGE_FRONT, cage.mX + shake, cage.mY + 1.0f - up, 0xae12, Vec2f(1.0f, 1.0f), Color(1.0f, 1.0f, 1.0f, alpha));
			}

			void drawClaw()
			{
				const float alpha = saturate(gVisitor.mAlpha * 1.1f);
				if (alpha <= 0.0f)
					return;
				const Claw& claw = gClaw;
				Vec2f position = getClawPosition();
				if (claw.mPhase == Claw::Phase::LOCKED)
					position.x += ((claw.mTicks / 2) & 1) ? 1.0f : -1.0f;
				const bool shut = (claw.mPhase == Claw::Phase::CARRYING || claw.mPhase == Claw::Phase::MISSED);
				const Color color(1.0f, 1.0f, 1.0f, alpha);
				for (float bottom = position.y - 15.0f; bottom > gVisitor.mY + 6.0f; bottom -= 32.0f)
					drawScaled(CHAIN, position.x, bottom - 32.0f, 0x9a00, Vec2f(1.0f, 1.0f), color);
				// Whoever is in there is between the halves
				drawScaled(shut ? CLAW_SHUT_BACK : CLAW_OPEN_BACK, position.x, position.y, 0x9a01, Vec2f(1.0f, 1.0f), color);
				drawScaled(shut ? CLAW_SHUT : CLAW_OPEN, position.x, position.y, 0xae12, Vec2f(1.0f, 1.0f), color);
			}

			void drawRay()
			{
				const Ray& ray = gRay;
				if (ray.mPhase == Ray::Phase::AWAY)
					return;
				const Vec2f gun = getRayGun();
				if (ray.mPhase != Ray::Phase::FIRING)
				{
					const bool locked = (ray.mPhase == Ray::Phase::LOCKED);
					const float size = locked ? 1.0f : (1.0f + 1.2f * saturate(1.0f - (float)ray.mTicks / 60.0f));
					const Color color = locked ? (((ray.mTicks / 3) & 1) ? Color(1.0f, 1.0f, 1.0f) : Color(1.0f, 0.1f, 0.1f)) : Color(1.0f, 0.75f, 0.1f, 0.85f);
					drawScaled(SIGHT, ray.mAim.x, ray.mAim.y, 0xae15, Vec2f(size, size), color);
					// It charges
					const float charge = locked ? 1.0f : (float)ray.mTicks / 80.0f;
					const float glow = 3.0f + charge * 5.0f + (((ray.mTicks / 2) & 1) ? 1.0f : 0.0f);
					drawBar(gun.x - glow, gun.y - glow * 0.5f, glow * 2.0f, glow, Color(1.0f, 0.3f, 0.6f, 0.45f), 0xae15);
					drawBar(gun.x - glow * 0.5f, gun.y - glow, glow, glow * 2.0f, Color(1.0f, 0.3f, 0.6f, 0.45f), 0xae15);
					drawBar(gun.x - 2.0f, gun.y - 2.0f, 4.0f, 4.0f, Color(1.0f, 1.0f, 1.0f), 0xae16);
					return;
				}
				// The beam: a wide glow, then the white inside. Thinner and thinner
				const Vec2f way = ray.mAim - gun;
				const float strength = 1.0f - (float)ray.mTicks / 19.0f;
				const int steps = clamp((int)(std::max(std::fabs(way.x), std::fabs(way.y)) / 4.0f), 1, 70);
				for (int layer = 0; layer < 3; ++layer)
				{
					static const float WIDTHS[3] = { 15.0f, 9.0f, 4.0f };
					const Color colors[3] = { Color(1.0f, 0.1f, 0.4f, 0.35f * strength), Color(1.0f, 0.4f, 0.7f, 0.7f * strength), Color(1.0f, 1.0f, 1.0f, strength) };
					const float width = std::max(WIDTHS[layer] * strength, 1.0f);
					for (int k = 0; k <= steps; ++k)
					{
						const Vec2f point = gun + way * ((float)k / (float)steps);
						drawBar(point.x - width * 0.5f, point.y - width * 0.5f, width, width, colors[layer], (uint16)(0xae14 + layer));
					}
				}
			}

			void drawVisit()
			{
				const float fade = saturate((float)(INFOS[friends::PRANK_VISIT].mFrames - gFrames) / 50.0f);
				const Vec2i camera(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84));
				static const Color COLORS[6] = { Color(1.0f, 0.3f, 0.3f), Color(1.0f, 0.85f, 0.2f), Color(0.3f, 0.9f, 0.4f), Color(0.3f, 0.65f, 1.0f), Color(1.0f, 0.5f, 0.9f), Color(1.0f, 1.0f, 1.0f) };
				for (const Confetti& bit : gConfetti)
				{
					// Turning, so sometimes it's only a thin line
					const bool thin = (((bit.mTicks + bit.mColor * 3) / 5) & 1) != 0;
					Color color = COLORS[bit.mColor];
					color.a = fade * saturate((float)(110 - bit.mTicks) / 20.0f);
					drawBar(bit.mPosition.x, bit.mPosition.y, thin ? 1.0f : 3.0f, 2.0f, color, 0x9e12);
				}
				for (const Poster& poster : gPosters)
				{
					if (gJob == Job::BOMBS)
					{
						const bool standing = (poster.mPhase == Poster::Phase::STANDING);
						const bool popped = standing && poster.mTicks >= FUSE_FRAMES;
						const int flash = standing ? std::max((FUSE_FRAMES - poster.mTicks) / 8, 2) : 8;
						const int picture = popped ? BANG : ((poster.mTicks / flash) & 1) ? BOMB_LIT : BOMB;
						const int age = poster.mTicks - FUSE_FRAMES;
						const float grow = !popped ? 1.0f : (age < 8) ? ((float)(age + 1) / 7.0f) : 1.0f;
						const float alpha = fade * (popped ? saturate((float)(130 - age) / 20.0f) : 1.0f);
						drawScaled(picture, poster.mPosition.x, poster.mPosition.y, 0x9e11, Vec2f(1.0f, grow), Color(1.0f, 1.0f, 1.0f, alpha));
						continue;
					}
					const Vec2i position(roundToInt(poster.mPosition.x) - camera.x, roundToInt(poster.mPosition.y) - camera.y);
					const float alpha = fade * ((poster.mPhase == Poster::Phase::KNOCKED) ? saturate((float)(100 - poster.mTicks) / 30.0f) : 1.0f);
					// Behind the character while it stands
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[POSTER], position, 0, 0x40, (poster.mPhase == Poster::Phase::STANDING) ? 0x9a00 : 0x9e11, Color(1.0f, 1.0f, 1.0f, alpha), poster.mAngle);
				}
				if (gJob == Job::CLAW)
					drawClaw();
				if (gJob < Job::VACUUM || !visitjobs::drawVisitor(gVisitor))
					gVisitor.draw();
				if (gJob >= Job::VACUUM)
					visitjobs::draw(gFrames, fade, gVisitor);
				if (gJob == Job::CAGE || gJob == Job::CLAW)
					drawCage(fade);
				else if (gJob == Job::RAY)
					drawRay();
				if (gShocked > 0)
				{
					const Color flash = (gShocked > 40) ? (((gShocked / 4) & 1) ? Color(0.1f, 0.1f, 0.15f) : Color(1.8f, 1.8f, 0.9f)) : Color(0.35f, 0.32f, 0.32f);
					changeCharacter(Vec2f(1.0f, 1.0f), &flash);
				}
				if (gJob == Job::BOUNTY && getShotTime() < 28)
				{
					const int side = gVisitor.mFacingRight ? 1 : -1;
					const int bob = roundToInt(std::sin((float)gVisitor.mAge * 0.06f) * 4.0f);
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[CAMERA], Vec2i(roundToInt(gVisitor.mX) + side * 30 - camera.x, roundToInt(gVisitor.mY) - 20 + bob - camera.y), 0, gVisitor.mFacingRight ? 0x41 : 0x40, 0x9e14, Color::WHITE);
				}
			}

			void renderVisit(Drawer& drawer, int width, int height)
			{
				const int shot = (gJob == Job::BOUNTY) ? getShotTime() : 10000;
				// How to get out, and how far they are
				const auto drawEscape = [&](float centerX, float top, int ticks, int shakes, int needed)
				{
					const int x = roundToInt(centerX) - (int)emu().readMemory16(0xffffee80);
					const int y = std::min(roundToInt(top) - (int)emu().readMemory16(0xffffee84), height - 24);
					drawer.printText(global::mOxyfontSmall, Recti(x - 60, y, 120, 12), ((ticks / 8) & 1) ? "MASH JUMP!" : "", 5, Color(1.0f, 0.9f, 0.3f));
					drawer.drawRect(Recti(x - 26, y + 13, 52, 6), Color(0.05f, 0.05f, 0.1f));
					drawer.drawRect(Recti(x - 25, y + 14, 50 * std::min(shakes, needed) / needed, 4), Color(0.3f, 1.0f, 0.4f));
				};
				if (gJob == Job::CLAW && (gCage.mPhase == Cage::Phase::FALLING || gCage.mPhase == Cage::Phase::CAUGHT))
				{
					// The sign on his jail
					const int x = roundToInt(gCage.mX) - (int)emu().readMemory16(0xffffee80);
					const int y = roundToInt(gCage.mY) - (int)emu().readMemory16(0xffffee84) - 57;
					drawer.drawRect(Recti(x - 15, y, 30, 13), Color(0.07f, 0.06f, 0.1f));
					drawer.printText(global::mOxyfontTiny, Recti(x - 15, y, 30, 13), "JAIL", 5, Color(1.0f, 0.85f, 0.3f));
				}
				if (gCage.mPhase == Cage::Phase::CAUGHT && gCage.mTicks > 30)
					drawEscape(gCage.mX, gCage.mGround + 12.0f, gCage.mTicks, gCage.mShakes, CAGE_SHAKES);
				else if (gJob == Job::CLAW && gClaw.mPhase == Claw::Phase::CARRYING && gClaw.mTicks > 40)
					drawEscape(gClaw.mPosition.x, gClaw.mPosition.y + 30.0f, gClaw.mTicks, gClaw.mShakes, CLAW_SHAKES);
				if (shot >= 0 && shot < 18)
					drawer.drawRect(Recti(0, 0, width, height), Color(1.0f, 1.0f, 1.0f, 0.6f * (1.0f - (float)shot / 18.0f)));
				if (gJob >= Job::VACUUM)
					visitjobs::render(drawer, width, height, gFrames, gVisitor);
				if (gSpeech.mFrames <= 0 || gSpeech.mText.empty())
					return;
				// He's right at the top with his claw, so there's more space beside him
				const Vec2i mouth(roundToInt(gVisitor.mX) - (int)emu().readMemory16(0xffffee80), roundToInt(gVisitor.mY) - (int)emu().readMemory16(0xffffee84) - 40);
				pranktools::drawSpeech(drawer, width, height, gSpeech.mText, gSpeech.mAge, gSpeech.mFrames, mouth, gJob == Job::CLAW && mouth.y < 20);
			}

			void updateRain(int left)
			{
				const float characterX = (float)emu().readMemory16(0xffffb010);
				const float characterY = (float)emu().readMemory16(0xffffb014);
				const float goalX = (gBolt.mCharge > 0 || gBolt.mStrike > 0) ? gBolt.mX : (characterX + std::sin((float)gFrames * 0.05f) * 5.0f);
				const float goalY = (left < RAIN_FRAMES) ? (characterY - 300.0f) : (characterY - 58.0f);
				if (gFrames == 1 || std::fabs(gCloudX - goalX) > 420.0f || std::fabs(gCloudY - goalY) > 420.0f)
				{
					gCloudX = goalX + ((gFrames == 1) ? 260.0f : 0.0f);
					gCloudY = goalY - 20.0f;
				}
				gCloudX += (goalX - gCloudX) * 0.10f;
				gCloudY += (goalY - gCloudY) * ((left < RAIN_FRAMES) ? 0.03f : 0.14f);

				updateBolt(left, characterX, characterY);
				if (gFrames > WARNING_FRAMES && left >= RAIN_FRAMES && gFrames % 3 == 0)
				{
					Drop drop;
					drop.mX = gCloudX - 13.0f + roll() * 26.0f;
					drop.mY = gCloudY + 11.0f;
					drop.mSpeed = 2.5f;
					gDrops.push_back(drop);
				}
				for (Drop& drop : gDrops)
				{
					if (drop.mGone > 0)
					{
						++drop.mGone;
						continue;
					}
					drop.mSpeed = std::min(drop.mSpeed + 0.2f, 6.0f);
					drop.mY += drop.mSpeed;
					const bool onHead = (std::fabs(drop.mX - characterX) < 9.0f && drop.mY > characterY - 18.0f);
					if (onHead || drop.mY > characterY + 17.0f)
						drop.mGone = 1;
				}
				gDrops.erase(std::remove_if(gDrops.begin(), gDrops.end(), [](const Drop& drop) { return drop.mGone > 8; }), gDrops.end());
			}

			void updateGold(int left)
			{
				const float characterX = (float)emu().readMemory16(0xffffb010);
				const float characterY = (float)emu().readMemory16(0xffffb014);
				const float cameraX = (float)emu().readMemory16(0xffffee80);
				const float cameraY = (float)emu().readMemory16(0xffffee84);
				gSoundWait = std::max(gSoundWait - 1, 0);
				if (gFrames > WARNING_FRAMES && left > GOLD_FRAMES && gFrames % 9 == 0)
				{
					Drop drop;
					drop.mX = cameraX + 10.0f + roll() * (float)(VideoOut::instance().getScreenWidth() - 20);
					drop.mY = cameraY - 10.0f;
					drop.mSpeed = 1.2f + roll() * 0.9f;
					drop.mAge = (int)(roll() * 32.0f);
					gDrops.push_back(drop);
				}
				for (Drop& drop : gDrops)
				{
					++drop.mAge;
					if (drop.mGone > 0)
					{
						++drop.mGone;
						continue;
					}
					drop.mY += drop.mSpeed;
					if (std::fabs(drop.mX - characterX) < 16.0f && std::fabs(drop.mY - characterY) < 24.0f)
					{
						drop.mGone = 1;
						if (gSoundWait == 0)
						{
							gearsounds::play(Sound::SQUEAK);
							gSoundWait = 24;
						}
					}
				}
				gDrops.erase(std::remove_if(gDrops.begin(), gDrops.end(), [cameraX, cameraY](const Drop& drop)
				{
					return drop.mGone > 15 || drop.mY > cameraY + 240.0f || std::fabs(drop.mX - cameraX - 200.0f) > 500.0f || drop.mY < cameraY - 400.0f;
				}), gDrops.end());
			}

			void drawBolt()
			{
				if (gBolt.mStrike > 0 && (gBolt.mStrike & 3) != 3)
				{
					// Zigzag from the cloud to the ground: a wide glow, then the white inside
					for (int layer = 0; layer < 2; ++layer)
					{
						const float width = layer ? 2.0f : 6.0f;
						const Color color = layer ? Color(1.0f, 1.0f, 0.9f) : Color(1.0f, 0.85f, 0.2f, 0.85f);
						float last = gBolt.mX;
						for (int k = 0; k < 12; ++k)
						{
							const float height = (gBolt.mBottom - gBolt.mTop) / 12.0f;
							const float next = (k == 11) ? gBolt.mX : (gBolt.mX + gBolt.mShape[k]);
							const float top = gBolt.mTop + (float)k * height;
							const int STEPS = 5;
							for (int i = 0; i < STEPS; ++i)
								drawBar(last + (next - last) * (float)i / (float)STEPS - width * 0.5f, top + height * (float)i / (float)STEPS, width, height / (float)STEPS + 1.0f, color, 0x9e12 + layer);
							last = next;
						}
					}
				}
				if (gShocked > 0)
				{
					// As in cartoons: dark, bright, dark, bright. Then covered in soot
					const Color flash = (gShocked > 40) ? (((gShocked / 4) & 1) ? Color(0.1f, 0.1f, 0.15f) : Color(1.8f, 1.8f, 0.9f)) : Color(0.35f, 0.32f, 0.32f);
					changeCharacter(Vec2f(1.0f, 1.0f), &flash);
				}
			}

			void drawVine()
			{
				const Vine& vine = gVine;
				if (vine.mPhase == Vine::Phase::AWAY)
					return;
				const int SEGMENTS = 9;
				if (vine.mPhase == Vine::Phase::SPROUT)
				{
					// Looks around for something to hold on to
					const float grown = saturate((float)vine.mTicks / 22.0f);
					for (int k = 0; k < 4; ++k)
					{
						const float share = (float)k / 3.0f * grown;
						drawPicture(VINE, vine.mX + std::sin((float)vine.mTicks * 0.35f + share * 2.0f) * 9.0f * share, vine.mY + 2.0f - share * 30.0f, 0xae00);
					}
					return;
				}
				const float back = (vine.mPhase == Vine::Phase::SNAP) ? saturate(1.0f - (float)vine.mTicks / 18.0f) : 1.0f;
				const float whip = (vine.mPhase == Vine::Phase::SNAP) ? (std::sin((float)vine.mTicks * 0.9f) * 14.0f * back) : (std::sin((float)vine.mTicks * 0.2f) * 2.0f);
				for (int k = 0; k < SEGMENTS; ++k)
				{
					const float share = (float)k / (float)(SEGMENTS - 1);
					const float bend = std::sin(share * 3.1416f) * whip;
					drawPicture(VINE, vine.mX + (vine.mEndX - vine.mX) * share * back, vine.mY + (vine.mEndY - vine.mY) * share * back + bend, 0xae00);
				}
				if (vine.mPhase == Vine::Phase::HOLD)
				{
					// And twice around whoever it holds, tighter and tighter
					const float grown = saturate((float)vine.mTicks / 24.0f);
					const float width = 15.0f - 2.0f * saturate((float)vine.mTicks / 200.0f) + std::sin((float)vine.mTicks * 0.13f) * 1.0f;
					const int COILS = 17;
					for (int k = 0; k < COILS; ++k)
					{
						const float share = (float)k / (float)(COILS - 1);
						if (share > grown)
							break;
						const float angle = share * 2.0f * 6.2832f;
						drawPicture(VINE, vine.mEndX + std::cos(angle) * width, vine.mEndY + 6.0f - share * 20.0f + std::sin(angle) * 3.5f, (std::sin(angle) < -0.1f) ? 0x9e10 : 0xae00);
					}
				}
			}

			void drawTrap()
			{
				const Trap& trap = gTrap;
				if (gCurrent == friends::PRANK_WEIGHT && gFlat > 0)
				{
					// Flat as a pancake, and then back in shape with a wobble
					float height = 0.16f;
					if (gFlat >= 60)
						height = 0.16f + 0.84f * elastic((float)(gFlat - 60) / 44.0f);
					changeCharacter(Vec2f(clamp(1.0f + (1.0f - height) * 0.75f, 0.6f, 1.7f), std::max(height, 0.1f)), nullptr);
				}
				if (trap.mTicks < 0)
					return;
				if (gCurrent == friends::PRANK_SPRINGS)
				{
					if (trap.mTicks < 26)
					{
						// Something is moving down there
						for (int k = 0; k < 3; ++k)
						{
							const int age = (trap.mTicks + k * 5) % 15;
							drawPicture(PUFF_1 + age / 5, trap.mX + (float)((k - 1) * 9) + (float)(k - 1) * (float)age * 0.5f, trap.mGround - 2.0f - (float)age * 0.6f, 0xae00);
						}
						return;
					}
					const bool out = (trap.mUsed > 0 && trap.mUsed < 14);
					const float up = elastic((float)(trap.mTicks - 26) / 24.0f) * ((trap.mUsed > 40) ? (1.0f - (float)(trap.mUsed - 40) / 11.0f) : (trap.mTicks > 100 && trap.mUsed == 0) ? (float)(111 - trap.mTicks) / 11.0f : 1.0f);
					const float height = std::max(up, 0.05f);
					drawScaled(out ? SPRING_OUT : SPRING, trap.mX, trap.mGround - (out ? 8.0f : 8.0f * height), 0xae00, Vec2f(clamp(2.0f - height, 0.8f, 1.3f), height));
					return;
				}
				// The weight, and its shadow before that
				const float fall = saturate(1.0f - (trap.mGround - trap.mY) / 330.0f);
				if (trap.mUsed == 0)
				{
					const float near = (trap.mTicks < 84) ? (0.35f + 0.35f * (float)trap.mTicks / 84.0f) : (0.7f + 0.3f * fall);
					const float width = 60.0f * near;
					const bool blink = (trap.mTicks >= 64 && ((trap.mTicks / 4) & 1));
					for (int k = 0; k < 4; ++k)
					{
						static const float WIDTHS[4] = { 0.7f, 1.0f, 0.94f, 0.6f };
						drawBar(trap.mX - width * WIDTHS[k] * 0.5f, trap.mGround - 3.0f + (float)k * 2.0f, width * WIDTHS[k], 2.0f, blink ? Color(0.9f, 0.0f, 0.0f, 0.65f) : Color(0.0f, 0.0f, 0.0f, 0.45f), 0xae00);
					}
				}
				if (trap.mTicks >= 84)
				{
					const int landed = trap.mUsed;
					const float squash = (landed > 0 && landed < 14) ? (std::sin((float)landed * 0.75f) * 0.16f * (1.0f - (float)landed / 14.0f)) : 0.0f;
					const float alpha = (landed > 34) ? (1.0f - (float)(landed - 34) / 11.0f) : 1.0f;
					const float sink = (gFlat > 0 && landed > 0) ? -5.0f : 0.0f;		// There's someone below
					drawScaled(WEIGHT, trap.mX + ((landed > 0 && landed < 8) ? ((landed & 2) ? 1.0f : -1.0f) : 0.0f), trap.mY + 1.0f + sink, 0xaf00, Vec2f(1.0f + squash, 1.0f - squash), Color(1.0f, 1.0f, 1.0f, alpha));
					if (landed > 0 && landed < 18)
					{
						for (int k = -2; k <= 2; ++k)
						{
							if (k != 0)
								drawPicture(PUFF_1 + landed / 6, trap.mX + (float)k * (14.0f + (float)landed * 1.4f), trap.mGround - 4.0f - (float)landed * ((k & 1) ? 0.9f : 0.3f), 0xaf01);
						}
					}
				}
			}

			void drawShrunk()
			{
				// In steps with a flicker in between, the way it's done in video games
				const int since = gFrames - WARNING_FRAMES;
				const int left = getLength() - gFrames;
				if (since < 0)
					return;
				static const float STEPS[8] = { 1.0f, 0.8f, 1.0f, 0.62f, 0.8f, 0.48f, 0.62f, 0.45f };
				const float scale = (left < 48) ? STEPS[clamp(left / 6, 0, 7)] : STEPS[std::min(since / 6, 7)];
				changeCharacter(Vec2f(scale, scale), nullptr);
			}

			void onRobotniksPrank(int prank);

			void start()
			{
				gBolt = Bolt();
				gShocked = 0;
				gVine = Vine();
				gTrap = Trap();
				gTrapWait = 0;
				gFlat = 0;
				clearGuest();
				preparePictures();
				gDrops.clear();
				gSoundWait = 0;
				const Waiting next = gWaiting.front();
				gWaiting.erase(gWaiting.begin());
				gCurrent = next.mPrank;
				gNoAir = (gCurrent == friends::PRANK_ALARM && next.mJob == friends::NO_AIR_JOB);
				if (gCurrent == friends::PRANK_KNUCKLES)
					knucklesshow::start(next.mFrom);
				gFrames = 0;
				gHappened = false;
				gTries = next.mTries;
				gWasInAir = true;
				gVisitor = robotnikraid::Visitor();
				gHunter = Hunter();
				gStepWait = 0;
				gFrom = next.mFrom;
				gFromId = next.mFromId;
				gIsRobotniks = next.mIsRobotniks;
				if (gIsRobotniks && !next.mIsBack)
					onRobotniksPrank(gCurrent);
				gPosters.clear();
				gConfetti.clear();
				gJob = (Job)(next.mJob % (int)Job::_NUM);
				gCage = Cage();
				gClaw = Claw();
				gRay = Ray();
				gBlown = 0;
				gKnocked = 0;
				gSpeech = Speech();
				if (gCurrent == friends::PRANK_VISIT)
				{
					renewPicture(POSTER);
					if (gJob >= Job::VACUUM)
						visitjobs::start((visitjobs::Kind)((int)gJob - (int)Job::VACUUM), getTipster());
				}
				else if (gCurrent == friends::PRANK_BANANA || gCurrent == friends::PRANK_BADNIKS)
					droppranks::start((gCurrent == friends::PRANK_BANANA) ? droppranks::Kind::BANANAS : droppranks::Kind::BADNIKS);
				else if (isMischief(gCurrent))
					mischief::start(gNoAir ? mischief::Kind::DROWNING : (mischief::Kind)(gCurrent - friends::PRANK_BUTTONS + 1), next.mFrom);
				else if (gCurrent == friends::PRANK_WAWARIO)
				{
					pickPlace();
					if (next.mJob == friends::WAWARIO_TAXES_JOB)
						wawarioprank::startTaxes();
					else if (next.mJob == friends::WAWARIO_WINDOW_JOB)
						wawarioprank::startWindow(PLACES[gPlace].mName);
					else if (next.mJob == friends::WAWARIO_RING_JOB)
						wawarioprank::startRing();
					else if (next.mJob == friends::WAWARIO_PIN_JOB)
						wawarioprank::startPin();
					else
						wawarioprank::start(next.mJob);
				}
				else if (gCurrent == friends::PRANK_KICK)
					wawarioprank::startKick();
				if (next.mIsBack && isHunt(gCurrent))
					gear::showNotice(next.mFrom, (gCurrent == friends::PRANK_BANISH) ? "didn't forget: the hole is back!" : "still has that trip for you!");
				else if (gIsRobotniks)
				{
					if (ROBOTNIK_NOTICES[gCurrent][0] != 0)
						gear::showNotice(gFrom, ROBOTNIK_NOTICES[gCurrent]);
				}
				else if (INFOS[gCurrent].mNotice[0] != 0)
					gear::showNotice(next.mFrom, INFOS[gCurrent].mNotice);
				gearsounds::play(Sound::PRANK);
				RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " from " << next.mFrom);
			}

			// For whoever sent it
			bool tell(uint8 prank, friends::PrankResult result, uint64 to)
			{
				return to == 0 || friends::sendPrankNews(prank, result, to);
			}

			// From the end of the boss until the next act is all there: that's enough work for the console already
			bool isBetweenActs()
			{
				static uint16 lastZoneAct = 0xffff;
				static uint32 lastChange = 0;
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				const uint32 now = SDL_GetTicks();
				if (zoneAct != lastZoneAct)
				{
					lastZoneAct = zoneAct;
					lastChange = now;
				}
				return now - lastChange < 6000 || emu().readMemory8(0xfffffaa8) != 0 || emu().readMemory8(0xffffff60) != 0;		// level.wait_for_results, kosinski.waiting_modules
			}

			bool isHunt(int prank)  { return prank == friends::PRANK_WARP || prank == friends::PRANK_BANISH; }

			// Something got in the way of the hunt, like the end of the act: it isn't over, but starts again later
			void putBack()
			{
				Waiting waiting;
				waiting.mPrank = (uint8)gCurrent;
				waiting.mFrom = gFrom;
				waiting.mFromId = gFromId;
				waiting.mJob = (uint8)gJob;
				waiting.mIsRobotniks = gIsRobotniks;
				waiting.mIsBack = true;
				waiting.mWasTold = true;
				waiting.mTries = gTries + 1;
				if (waiting.mTries > MAX_TRIES)
				{
					RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " is lost, there was always something in the way");
					tell(waiting.mPrank, friends::PrankResult::LOST, waiting.mFromId);
					return;
				}
				gWaiting.insert(gWaiting.begin(), waiting);
				RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " has to wait");
			}

			void end();

			// Returns whether he's at it
			bool gIsArson = false;			// He sets Angel Island on fire. That's not his fight yet, just him
			bool updateBossVisit(bool inLevel)
			{
				if (wawarioboss::isRunning())
				{
					const uint8 state = emu().readMemory8(0xffffb005);
					if (!inLevel || (state != 0x02 && state != 0x04 && state != 0x06))
					{
						// Left, or lost. He's still there next time, for a while
						wawarioboss::stop();
						gBossVisit.mSeen = 0;
						if (gBossVisit.mActive && ++gBossVisit.mTries >= 4)
						{
							gear::showNotice("Wawario", "got bored of winning. He went home!");
							gBossVisit = BossVisit();
						}
						return false;
					}
					const bool wasBeaten = wawarioboss::isBeaten();
					const bool goesOn = wawarioboss::update();
					if (!wasBeaten && wawarioboss::isBeaten() && !wawarioboss::isMoreToCome() && unlocks::onWawarioBeaten(wawarioboss::getShownAct()))
						RMX_LOG_INFO("Wawario: beaten for the first time in zone " << (int)(wawarioboss::getShownAct() >> 8));
					if (!wasBeaten && wawarioboss::isBeaten() && gBossVisit.mActive && !gBossVisit.mIsRematch && !wawarioboss::isMoreToCome())
						tell(friends::PRANK_WAWARIO, friends::PrankResult::DODGED, gBossVisit.mFromId);
					if (!goesOn)
					{
						gBossDone = gBossVisit.mKind;
						gBossDoneIn = emu().readMemory16(0xfffffe10);
						gBossVisit.mSeen = 0;
						gBossVisit.mTries = 0;
						if (!wawarioboss::isMoreToCome())
						{
							// He comes back for the next one, until the zone is over
							const uint16 zoneAct = wawarioboss::getShownAct();
							if (gBossVisit.mActive && !gBossVisit.mIsRematch && (zoneAct >> 8) <= 0x0b)
							{
								gBossVisit.mIsRematch = true;
								gBossVisit.mZone = (uint8)(zoneAct >> 8);
							}
							else if (!gBossVisit.mIsRematch)
								gBossVisit = BossVisit();
						}
					}
					return goesOn;
				}
				if (!inLevel || emu().readMemory16(0xfffffe10) != gBossDoneIn)
					gBossDone = 0;
				gBossDoneIn = emu().readMemory16(0xfffffe10);
				// With his own mode on, nobody has to send him
				const bool isMode = features::isOn(features::Feature::WAWARIO_MODE);
				gIsArson = false;
				if (gBossVisit.mIsRematch && inLevel)
				{
					const uint8 zone = emu().readMemory8(0xfffffe10);
					if (zone != gBossVisit.mZone && !(gBossVisit.mZone == 0x09 && zone == 0x16) && !(gBossVisit.mZone == 0x0b && zone == 0x17))
						gBossVisit = BossVisit();		// Too late, that zone is over
				}
				const bool wasHere = (gBossDone != 0 && gBossDoneIn == 0x0601);		// Beaten in Launch Base, but he isn't gone yet
				if ((!gBossVisit.mActive && !isMode && !wasHere) || !inLevel)
					return false;
				gIsArson = wawarioboss::updateArson();
				if (!gBossVisit.mActive && !isMode)
					return false;
				// (In the Doomsday Zone, it's always the zone itself that does the flying, and at the end of Marble Garden, Tails does)
				const bool getsCarried = (emu().readMemory8(0xfffffe10) == 0x0c || emu().readMemory16(0xfffffe10) == 0x0201);
				const uint8 locks = emu().readMemory8(0xffffb02e) & (getsCarried ? 0x80 : 0xff);
				const bool free = (emu().readMemory8(0xffffb005) == 0x02 && locks == 0 && emu().readMemory16(0xfffff63a) == 0);
				gBossVisit.mSeen = (free && (isBossFight() || emu().readMemory16(0xfffffe10) == 0x1700) && wawarioboss::isBossThere()) ? gBossVisit.mSeen + 1 : 0;
				if (gBossVisit.mSeen < 60)
					return false;
				gBossVisit.mSeen = 0;
				const uint32 kind = wawarioboss::getBossKind();
				if (kind == gBossDone)
					return false;
				gBossVisit.mKind = kind;
				if (gCurrent >= 0)
				{
					if (!gHappened && gFrames < 100000)
						putBack();
					end();
				}
				wawarioboss::start(true);
				if (!wawarioboss::isRunning())
					return false;
				if (gBossVisit.mActive && gBossDone == 0)
					gear::showNotice(gBossVisit.mIsRematch ? std::string("Wawario") : gBossVisit.mFrom, gBossVisit.mIsRematch ? "is BACK! He wants a rematch. Wawa." : "sent you a NEW BOSS! Wawa.");
				if (gBossVisit.mActive && !gBossVisit.mWasTold)
					tell(friends::PRANK_WAWARIO, friends::PrankResult::WENT_OFF, gBossVisit.mFromId);
				gBossVisit.mWasTold = true;
				RMX_LOG_INFO("Pranks: Wawario takes over the boss, sent by " << (gBossVisit.mActive ? gBossVisit.mFrom : std::string("his own mode")));
				return true;
			}

			void onHappened()
			{
				if (gHappened)
					return;
				gHappened = true;
				if (!isHunt(gCurrent))		// Those have more to say
					tell((uint8)gCurrent, friends::PrankResult::WENT_OFF, gFromId);
			}

			bool hasToBeHit(int prank)  { return prank == friends::PRANK_VINES || prank == friends::PRANK_SPRINGS || prank == friends::PRANK_WEIGHT || prank == friends::PRANK_BANANA || prank == friends::PRANK_WAWARIO || prank == friends::PRANK_KICK || isHunt(prank); }

			uint8 gMusicBefore = 0;

			// ----- The surprise trip -----

			// A bonus stage always sends the character back to the last star post. That one is moved here for the trip, and then put back
			const uint32 CHECKPOINT_START = 0xfffffe2a;		// checkpoint.number and all that follows
			const size_t CHECKPOINT_SIZE = 0x1d;
			const uint32 CHECKPOINT_APPARENT = 0xffffff9a;
			struct MovedCheckpoint
			{
				bool mActive = false;
				uint8 mOriginal[CHECKPOINT_SIZE] = { 0 };
				uint16 mOriginalApparent = 0;
				uint32 mPlace = 0;				// Where it was moved to
				uint16 mZoneAct = 0;
			};
			MovedCheckpoint gMoved;

			void restoreCheckpoint()
			{
				if (!gMoved.mActive || emu().readMemory16(0xfffffe10) != gMoved.mZoneAct)
					return;
				gMoved.mActive = false;
				// Still the same one? Not after starting another game, for example
				if (emu().readMemory16(0xfffffe2c) != gMoved.mZoneAct || emu().readMemory32(0xfffffe2e) != gMoved.mPlace || emu().readMemory8(0xfffffe2b) != gMoved.mOriginal[0])
					return;
				for (size_t k = 0; k < CHECKPOINT_SIZE; ++k)
					emu().writeMemory8(CHECKPOINT_START + (uint32)k, gMoved.mOriginal[k]);
				emu().writeMemory16(CHECKPOINT_APPARENT, gMoved.mOriginalApparent);
				RMX_LOG_INFO("Pranks: back from the trip, the star post is where it was");
			}

			void runForCharacter(const char* function)
			{
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emu().getRegister(k);
				emu().getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction(function, false);
				for (size_t k = 0; k < 16; ++k)
					emu().getRegister(k) = registers[k];
			}

			// The clock starts a second earlier after coming back, and that goes wrong with zero seconds
			void fixSeconds(uint32 address)
			{
				if (emu().readMemory8(address) == 0)
					emu().writeMemory8(address, 1);
			}

			uint64 gLastBanishment = 0;

			bool canGoAnywhere()
			{
				if (gCurrent == friends::PRANK_BANISH)		// Not again and again, no matter from how many friends. One that got away doesn't count
					return gLastBanishment == 0 || friends::getTime() >= gLastBanishment + friends::Mailbox::BANISH_PAUSE;
				return true;
			}

			// ----- Away and back -----

			bool leave(bool banished)
			{
				gAway = Away();
				gAway.mActive = true;
				gAway.mBanished = banished;
				gAway.mZoneAct = emu().readMemory16(0xfffffe10);
				gAway.mWasInAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
				gAway.mSafePlace = gSafePlace;
				if (!Application::instance().getSimulation().saveStateToMemory(gAway.mState))
					gAway.mState.clear();
				RMX_LOG_INFO("Pranks: kept the game as it is, " << (int)(gAway.mState.size() / 1024) << " KB");
				return !gAway.mState.empty();
			}

			bool startBanishment()
			{
				const uint32 dice = (uint32)(friends::getTime() / 7);
				const int kind = (int)(dice % NUM_BANISHMENTS);
				if (gAway.mState.empty() || !madezone::installPrison((kind == CELL) ? 1 : 0, dice / NUM_BANISHMENTS, (kind == ROBOTNIKLAND) ? CARNIVAL_NIGHT : -1))
				{
					madezone::leavePrison();
					return false;
				}
				gAway.mKind = kind;
				const uint16 zoneAct = madezone::getZoneAct();
				emu().writeMemory32(0xffffe660, 0);				// global.active_saveslot: nothing of this gets saved
				emu().writeMemory16(0xfffffe10, zoneAct);
				emu().writeMemory16(0xffffee4e, zoneAct);
				emu().writeMemory8(0xfffffe2a, 0);
				emu().writeMemory16(0xfffffe20, 0);				// The rings wait outside
				emu().writeMemory16(0xfffffe02, 0x0100);		// level.restart
				gLastBanishment = friends::getTime();
				RMX_LOG_INFO("Pranks: banished, " << kind);
				return true;
			}

			// The game goes on from where it was, but what was won in the stage counts
			void comeBack()
			{
				struct Range { uint32 mAddress; uint32 mSize; };
				static const Range ALWAYS[] = { { 0xffffe600, 0x50 }, { 0xffffe6ac, 0x50 }, { 0x801100, 0x100 }, { 0xffffffa6, 4 } };		// The save data, as for a save state (see "GameApp")
				static const Range WON[] = { { 0xffffffb0, 11 }, { 0xfffffe12, 1 }, { 0xfffffe18, 1 }, { 0xfffffe26, 4 } };				// Emeralds, lives, continues, score
				std::vector<Range> ranges(std::begin(ALWAYS), std::end(ALWAYS));
				if (!gAway.mBanished)
					ranges.insert(ranges.end(), std::begin(WON), std::end(WON));
				if (gAway.mBonusStage)
					ranges.push_back(Range { 0xfffffe20, 2 });
				const uint8 shields = gAway.mBonusStage ? (emu().readMemory8(0xffffff96) & 0x71) : 0;
				std::vector<uint8> kept;
				for (const Range& range : ranges)
				{
					for (uint32 k = 0; k < range.mSize; ++k)
						kept.push_back(emu().readMemory8(range.mAddress + k));
				}

				const bool hasWonFight = (gAway.mKind == RING && nullptr != gFight && gFight->getMatch().getPhase() == boxing::Phase::WON);
				const int refund = (gAway.mKind == RING) ? ((nullptr == gFight) ? 0 : gFight->getPrize()) : (gAway.mKind == TAXES || gAway.mKind == ELSEWHERE) ? gAway.mRefund + wawariotaxes::closeOffice() : 0;		// And its pictures
				if (nullptr != gFight)
				{
					gFight->stop();
					gFight.reset();
				}
				if (gAway.mKind == WAWARIO_LAND || gAway.mKind == KICKED || gAway.mKind == TAXES || gAway.mKind == RING || gAway.mKind == ELSEWHERE)
				{
					// His song was kept until the last frame there. It would come back instead of the act's otherwise
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::nextFrame();
					musiclock::onStop(0);
				}

				const Away away = std::move(gAway);
				gAway = Away();
				madezone::leavePrison();
				if (!Application::instance().getSimulation().loadStateFromMemory(away.mState))
				{
					RMX_LOG_INFO("Pranks: coming back FAILED");		// Not much that could be done; the game is still where it was
					return;
				}
				size_t index = 0;
				for (const Range& range : ranges)
				{
					for (uint32 k = 0; k < range.mSize; ++k)
						emu().writeMemory8(range.mAddress + k, kept[index++]);
				}
				wawarioroad::close();
				if (away.mFromExtra)
				{
					// The stage goes on where it was, just a bit slower at first
					wawarioland::stopChase(false);
					if (away.mSong != 0)
						AudioOut::instance().playAudioDirect(away.mSong, AudioOut::SoundRegType::MUSIC, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
					musiclock::gLast = away.mSong;
					gSlow = SLOW_TICKS;
					gear::showNotice(gFrom, "hopes you liked Wawario Land! Careful, on you go...");
					gWait = 600;
					RMX_LOG_INFO("Pranks: back from Wawario Land");
					return;
				}
				if (away.mWasInAir && away.mSafePlace.x > 0)
				{
					// Where there was ground the last time, and down onto it from just above
					emu().writeMemory16(0xffffb010, (uint16)away.mSafePlace.x);
					emu().writeMemory16(0xffffb014, (uint16)(away.mSafePlace.y - 6));
				}
				emu().writeMemory16(0xffffb018, 0);
				emu().writeMemory16(0xffffb01a, 0);
				emu().writeMemory16(0xffffb01c, 0);
				emu().writeMemory8(0xffffb02e, 0);
				emu().writeMemory8(0xffffb034, 150);			// Nothing hurts for a moment
				emu().writeMemory8(0xfffffe1d, 1);
				if (shields != 0 && (emu().readMemory8(0xffffb02b) & 0x01) == 0)
					Game::instance().giveShield((shields & 0x10) ? 2 : (shields & 0x20) ? 3 : (shields & 0x40) ? 4 : 1);
				runForCharacter("chooseFittingMusic");
				if (refund > 0)
					changeRings(refund);
				if (away.mKind == ELSEWHERE)
					wawarioroad::startLanding();
				if (away.mKind == ELSEWHERE && !away.mWasWorking)
					gear::showNotice(gFrom, "hopes you liked the fresh air! Mind the glass.");
				else if (away.mKind == RING)
					gear::showNotice(gFrom, hasWonFight ? *String(0, "can't believe it: you BEAT the champ! %d rings!", refund) : (refund > 0) ? *String(0, "saw you last ninety seconds with the champ! %d rings.", refund) : "watched all of it. Twice. In slow motion.");
				else if (away.mKind == TAXES || away.mKind == ELSEWHERE)
					gear::showNotice(gFrom, (refund > 0) ? *String(0, "says thanks for the taxes! Your share: %d rings.", refund) : "got a letter: Wawario owes them even more now!");
				else
					gear::showNotice(gFrom, (away.mKind == KICKED || away.mKind == WAWARIO_LAND) ? "hopes you liked the trip! Watch out for boots." : away.mBanished ? "let you out. Until next time!" : "hopes you had a nice trip!");
				gWait = 600;
				RMX_LOG_INFO("Pranks: back at " << emu().readMemory16(0xffffb010) << "," << emu().readMemory16(0xffffb014) << (away.mWasInAir ? " (was in the air)" : ""));
			}

			// While Wawario is at it, there's no way to pause, and none out of here. The HOME button always works
			bool isPauseRefused()
			{
				static int ticks = 0;
				ticks = std::max(ticks - 1, 0);
				ControlsIn& controls = ControlsIn::instance();
				if (!controls.getGamepad(0).isPressed(ControlsIn::Button::START))
					return false;
				controls.removeInputFlags(0, (uint16)ControlsIn::Button::START);
				if (ticks > 0)
					return false;
				ticks = 80;
				gearsounds::play(Sound::REFUSED);
				return true;
			}

			// Not really a banishment: a real zone, from its start, and the way back opens after a while
			void goElsewhere()
			{
				if (gAway.mKind == TAXES)
				{
					gAway.mRefund = wawariotaxes::closeOffice();
					gAway.mWasWorking = true;
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::nextFrame();
					musiclock::onStop(0);
					madezone::leavePrison();
				}
				gAway.mKind = ELSEWHERE;
				gAway.mPlace = gPlace;
				gAway.mFrames = 0;
				gAway.mLeft = false;
				wawarioroad::open(PLACES[gPlace].mName);
				const uint16 zoneAct = PLACES[gPlace].mZoneAct;
				titlecard::setName("ELSEWHERE", (uint8)(zoneAct >> 8));
				emu().writeMemory32(0xffffe660, 0);				// As above
				emu().writeMemory16(0xfffffe10, zoneAct);
				emu().writeMemory16(0xffffee4e, zoneAct);
				emu().writeMemory8(0xfffffe2a, 0);
				emu().writeMemory8(0xfffffe12, std::max<uint8>(emu().readMemory8(0xfffffe12), 5));		// Lives. They don't count there
				emu().writeMemory16(0xfffffe20, 0);
				emu().writeMemory16(0xfffffe02, 0x0100);		// level.restart
				RMX_LOG_INFO("Pranks: kicked to " << PLACES[gPlace].mName);
			}

			void pickPlace()
			{
				// Not where they are already, and not where the Act Machine's zone is
				const uint8 here = emu().readMemory8(0xfffffe10), made = madezone::isInstalled() ? (uint8)(madezone::getZoneAct() >> 8) : 0xff;
				const int count = (int)(sizeof(PLACES) / sizeof(PLACES[0]));
				gPlace = (int)(roll() * (float)count) % count;
				for (int k = 0; k < count && ((PLACES[gPlace].mZoneAct >> 8) == here || (PLACES[gPlace].mZoneAct >> 8) == made); ++k)
					gPlace = (gPlace + 1) % count;
			}

			bool startElsewhere()
			{
				if (!leave(true))
				{
					gAway = Away();
					return false;
				}
				gAway.mWasInAir = false;
				goElsewhere();
				return true;
			}

			void updateElsewhere()
			{
				if (gAway.mFrames++ == 0)
				{
					playSound(0x5f);
					gearsounds::play(Sound::KICK);
				}
				if (!wawarioroad::update() || gAway.mFrames >= ELSEWHERE_FRAMES)
					gAway.mComeBack = true;
			}

			void updateBanishment()
			{
				if (gAway.mKind != ELSEWHERE)
				{
					madezone::update();
					madezone::holdInPrison();
				}
				if (gAway.mKind == WAWARIO_LAND && isPauseRefused())
					wawarioland::refusePause(true);
				if (gAway.mKind == TAXES && isPauseRefused())
					wawariotaxes::refusePause();
				if (gAway.mKind == RING && isPauseRefused() && nullptr != gFight)
					gFight->refusePause();
				ControlsIn& controls = ControlsIn::instance();
				if (controls.getGamepad(0).isPressed(ControlsIn::Button::START))
				{
					// No way out of the pause menu either
					controls.removeInputFlags(0, (uint16)ControlsIn::Button::START);
					if (gAway.mNoExitTicks == 0)
					{
						gAway.mNoExitTicks = 150;
						gearsounds::play(Sound::REFUSED);
					}
				}
				gAway.mNoExitTicks = std::max(gAway.mNoExitTicks - 1, 0);
				emu().writeMemory8(0xfffffe1e, 0);				// The clock doesn't run here

				if (gAway.mKind == ELSEWHERE)
				{
					updateElsewhere();
					return;
				}
				if (gAway.mKind == WAWARIO_LAND)
				{
					++gAway.mFrames;
					if (!wawarioland::updateLand())
						gAway.mComeBack = true;
					return;
				}
				if (gAway.mKind == RING)
				{
					++gAway.mFrames;
					ControlsIn::instance().removeInputFlags(0, 0x007f);
					emu().writeMemory8(0xffffb02e, 0x81);
					emu().writeMemory32(0xffffb018, 0);
					emu().writeMemory16(0xffffb01c, 0);
					if (nullptr == gFight || !gFight->updateFrame())
						gAway.mComeBack = true;
					return;
				}
				if (gAway.mKind == TAXES)
				{
					++gAway.mFrames;
					if (!wawariotaxes::updateOffice())
					{
						if (wawariotaxes::wasThrownOut())
							goElsewhere();
						else
							gAway.mComeBack = true;
					}
					return;
				}
				const int x = emu().readMemory16(0xffffb010);
				if (gAway.mKind == HALLWAY)
				{
					// An exit! It's right there... and it stays right there
					const float goal = (float)x + 150.0f + 70.0f * std::sin((float)gAway.mFrames * 0.012f);
					if (gAway.mFrames < 300)
						gAway.mGate = 0.0f;
					else if (gAway.mGate == 0.0f || std::fabs(goal - gAway.mGate) > 1000.0f)
						gAway.mGate = goal + 260.0f;
					else
						gAway.mGate += clamp(goal - gAway.mGate, -14.0f, 24.0f) * ((goal > gAway.mGate) ? 0.22f : 0.012f);
				}
				else if (gAway.mKind == COMPANY || gAway.mKind == ROBOTNIKLAND)
				{
					gVisitor.update((gAway.mFrames > 120) ? 0.9f : 0.0f);
					if (gAway.mKind == ROBOTNIKLAND)
						robotnikland::updatePark();
					if (gAway.mKind == ROBOTNIKLAND && gAway.mFrames == 0)
					{
						emu().writeMemory8(0xffffff91, 0x07);		// level.default_music: Carnival Night, what else
						runForCharacter("chooseFittingMusic");
					}
				}
				if (++gAway.mFrames >= BANISH_FRAMES)
					gAway.mComeBack = true;
			}

			// ----- Wawario Land -----

			bool startWawarioLand(bool wasKicked)
			{
				const uint32 dice = (uint32)(friends::getTime() / 7);
				if (gAway.mState.empty() || !madezone::installPrison(0, dice, 0, 78))
				{
					madezone::leavePrison();
					return false;
				}
				gAway.mKind = WAWARIO_LAND;
				titlecard::setName("WAWARIO LAND", (uint8)(madezone::getZoneAct() >> 8));
				gAway.mFromExtra = !wasKicked;
				gAway.mSong = gExtra.mSong;
				const uint16 zoneAct = madezone::getZoneAct();
				emu().writeMemory32(0xffffe660, 0);				// As above
				emu().writeMemory16(0xfffffe10, zoneAct);
				emu().writeMemory16(0xffffee4e, zoneAct);
				emu().writeMemory8(0xfffffe2a, 0);
				emu().writeMemory16(0xfffffe20, 0);
				emu().writeMemory8(0xfffffe48, 0);				// global.stage_type
				emu().writeMemory8(0xffffff96, 0);
				emu().writeMemory8(0xffffff97, 0);				// global.in_extra_stage
				emu().writeMemory16(0xfffffe02, 0x0100);		// level.restart. The Blue Spheres know what that means as well
				wawarioland::openLand();
				RMX_LOG_INFO("Pranks: off to Wawario Land");
				return true;
			}

			// Through the portal, and straight to work. The hallway behind it is never seen
			bool startTaxTrip()
			{
				if (!leave(true) || !madezone::installPrison(0, (uint32)(friends::getTime() / 7), 0, 78))
				{
					madezone::leavePrison();
					gAway = Away();
					return false;
				}
				gAway.mKind = TAXES;
				gAway.mWasInAir = false;
				const uint16 zoneAct = madezone::getZoneAct();
				titlecard::setName("PAPERWORK", (uint8)(zoneAct >> 8));
				emu().writeMemory32(0xffffe660, 0);				// As above
				emu().writeMemory16(0xfffffe10, zoneAct);
				emu().writeMemory16(0xffffee4e, zoneAct);
				emu().writeMemory8(0xfffffe2a, 0);
				emu().writeMemory16(0xfffffe20, 0);
				emu().writeMemory16(0xfffffe02, 0x0100);		// level.restart
				wawariotaxes::openOffice(PLACES[gPlace].mName);
				RMX_LOG_INFO("Pranks: off to Wawario's tax office");
				return true;
			}

			// The same portal, but this time there's a ring behind it
			bool startRingTrip()
			{
				if (!leave(true) || !madezone::installPrison(0, (uint32)(friends::getTime() / 7), 0, 78))
				{
					madezone::leavePrison();
					gAway = Away();
					return false;
				}
				gAway.mKind = RING;
				gAway.mWasInAir = false;
				const uint16 zoneAct = madezone::getZoneAct();
				titlecard::setName("TITLE MATCH", (uint8)(zoneAct >> 8));
				emu().writeMemory32(0xffffe660, 0);				// As above
				emu().writeMemory16(0xfffffe10, zoneAct);
				emu().writeMemory16(0xffffee4e, zoneAct);
				emu().writeMemory8(0xfffffe2a, 0);
				emu().writeMemory16(0xfffffe20, 0);
				emu().writeMemory16(0xfffffe02, 0x0100);		// level.restart
				const uint8 character = emu().readMemory8(0xffffb038);
				gFight.reset(new boxing::Show());
				gFight->startPrank((character < 3) ? character : 0, nullptr, gFrom);
				RMX_LOG_INFO("Pranks: off to Wawario's title match");
				return true;
			}

			void endExtra(bool withMusic)
			{
				if (gExtra.mStarted)
					wawarioland::stopChase(withMusic);
				gExtra = Extra();
			}

			// Wawario's boot leads to a special stage, no matter how many emeralds they've got. And nothing of what happens there counts
			bool startKickTrip()
			{
				if (!leave(true))
				{
					gAway = Away();
					return false;
				}
				gAway.mKind = KICKED;
				gAway.mWasInAir = false;
				runForCharacter("fn01bb7e");							// As for the surprise trip
				runForCharacter("fn02d1cc");
				fixSeconds(0xfffffe54);
				emu().writeMemory32(0xffffe660, 0);						// global.active_saveslot
				if (emu().readMemory8(0xffffffb0) >= 7)
				{
					for (uint32 k = 0; k < 9; ++k)
						emu().writeMemory8(0xffffffb0 + k, 0);			// global.chaos_emeralds, and which ones. All of that comes back later
				}
				emu().writeMemory8(0xffffffbb, 0);
				emu().writeMemory8(0xfffffe48, 1);
				emu().writeMemory8(0xffffff97, 1);
				emu().writeMemory8(0xfffff600, 0x34);
				gExtra = Extra();
				gExtra.mActive = true;
				gExtra.mPrank = friends::PRANK_KICK;
				gExtra.mFrom = gFrom;
				gExtra.mFromId = gFromId;
				RMX_LOG_INFO("Pranks: kicked into a special stage");
				return true;
			}

			// True if there's nothing else to do
			bool updateExtra(bool allowed)
			{
				const uint8 gameMode = emu().readMemory8(0xfffff600) & 0x7f;
				const bool inSpheres = (gameMode == 0x34);
				const bool inBonusStage = (gameMode == 0x0c && emu().readMemory8(0xfffffe10) >= 0x13);
				gExtraTicks = (inSpheres || inBonusStage) ? gExtraTicks + 1 : 0;
				const bool wasKicked = (gAway.mActive && gAway.mKind == KICKED);
				if (wasKicked && !gExtra.mCaught && !inSpheres)
				{
					// The stage is over, and he didn't do anything? It's never happened
					RMX_LOG_INFO("Pranks: the special stage ended without him");
					tell(friends::PRANK_KICK, friends::PrankResult::DODGED, gExtra.mFromId);
					endExtra(false);
					gAway.mComeBack = true;
					return true;
				}
				if ((!allowed && !wasKicked) || (gAway.mActive && !gExtra.mActive))
				{
					endExtra(false);
					return false;
				}
				if (!gExtra.mActive)
				{
					// Those that didn't get a chance yet aren't picky about the place either
					const auto it = (gExtraTicks == 100) ? std::find_if(gWaiting.begin(), gWaiting.end(), [inSpheres](const Waiting& waiting) { return waiting.mPrank == friends::PRANK_WAWARIO || (waiting.mPrank == friends::PRANK_KICK && inSpheres); }) : gWaiting.end();
					if (it == gWaiting.end())
						return false;
					gExtra.mActive = true;
					gExtra.mPrank = it->mPrank;
					gExtra.mFrom = it->mFrom;
					gExtra.mFromId = it->mFromId;
					gExtra.mIsRobotniks = it->mIsRobotniks;
					gWaiting.erase(it);
				}
				if (gExtra.mCaught)
				{
					if (wawarioland::updateCaught())
						return true;
					const std::string from = gExtra.mFrom;
					const uint64 fromId = gExtra.mFromId;
					gFrom = from;
					gFromId = fromId;
					if (!startWawarioLand(gAway.mKind == KICKED))
						gAway.mComeBack = !gAway.mState.empty();		// Closed today
					gExtra = Extra();
					return true;
				}
				if (!inSpheres && !inBonusStage)
				{
					if (gExtra.mStarted)
					{
						tell(gExtra.mPrank, friends::PrankResult::DODGED, gExtra.mFromId);
						endExtra(false);
					}
					else if (gameMode == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && ++gExtra.mTicks > 200)
					{
						// They didn't go there after all
						Waiting waiting;
						waiting.mPrank = gExtra.mPrank;
						waiting.mFrom = gExtra.mFrom;
						waiting.mFromId = gExtra.mFromId;
						waiting.mIsRobotniks = gExtra.mIsRobotniks;
						waiting.mIsBack = waiting.mWasTold = true;
						waiting.mTries = gExtra.mTries + 1;
						if (waiting.mTries <= MAX_TRIES)
							gWaiting.insert(gWaiting.begin(), waiting);
						else
							tell(gExtra.mPrank, friends::PrankResult::LOST, gExtra.mFromId);
						endExtra(false);
					}
					return false;
				}
				if ((inBonusStage && (int8)emu().readMemory8(0xfffff711) <= 0) || emu().readMemory16(0xfffff63a) != 0)
					return true;
				if (!gExtra.mStarted)
				{
					gExtra.mStarted = true;
					wawarioland::startChase(inSpheres, gExtra.mPrank == friends::PRANK_KICK);
					RMX_LOG_INFO("Pranks: Wawario follows into " << (inSpheres ? "the Blue Spheres" : "a bonus stage"));
				}
				if (isPauseRefused())
					wawarioland::refusePause(false);
				switch (wawarioland::updateChase())
				{
					case wawarioland::Chase::GOES_ON:
						break;
					case wawarioland::Chase::GAVE_UP:
						tell(gExtra.mPrank, friends::PrankResult::DODGED, gExtra.mFromId);
						endExtra(true);
						break;
					case wawarioland::Chase::CAUGHT:
						gExtra.mSong = wawarioland::getSongBefore();
						if (wasKicked || leave(true))		// Those who got kicked come back to where that was
						{
							gExtra.mCaught = true;
							tell(gExtra.mPrank, friends::PrankResult::CAUGHT, gExtra.mFromId);
						}
						else
						{
							gAway = Away();
							endExtra(true);
						}
						break;
				}
				return true;
			}

			// ----- The hunt -----

			bool isGoodForLeaving()		// Also in the air
			{
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				return emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop() && !ambush::isChasing() &&
					   gSafePlace.x > 0 && (zoneAct >> 8) <= 0x0a && emu().readMemory16(0xffffeeb2) == 0 && !(zoneAct == 0x0101 && emu().readMemory16(0xffffb010) < 0x1000);
			}

			void updateHunt()
			{
				const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
				const Vec2f speed((float)(int16)emu().readMemory16(0xffffb018) / 256.0f, (float)(int16)emu().readMemory16(0xffffb01a) / 256.0f);
				const float screen = (float)VideoOut::instance().getScreenWidth();
				Hunter& hunter = gHunter;
				if (hunter.mAge++ == 0)
				{
					hunter.mPosition = character + Vec2f(screen * 0.62f, -84.0f);
					playSound(0xb3);
				}
				if ((hunter.mPosition - character).sqrLen() > 640.0f * 640.0f)
					hunter.mPosition = character + Vec2f((speed.x < 0.0f) ? 300.0f : -300.0f, -60.0f);
				++hunter.mTicks;

				switch (hunter.mPhase)
				{
					case Hunt::DRIFT:
					{
						// As if it was only passing by
						hunter.mAngle += 0.021f;
						const Vec2f goal = character + Vec2f(std::cos(hunter.mAngle) * 118.0f, -58.0f + std::sin(hunter.mAngle * 1.7f) * 34.0f);
						hunter.mPosition += (goal - hunter.mPosition) * ((hunter.mDashes == 0) ? 0.028f : 0.06f) + speed * 0.72f;
						if (hunter.mTicks > ((hunter.mDashes == 0) ? FIRST_DRIFT : NEXT_DRIFT) && isGoodForLeaving())
						{
							hunter.mPhase = Hunt::AIM;
							hunter.mTicks = 0;
							gearsounds::play(Sound::AIM);
						}
						break;
					}

					case Hunt::AIM:
					{
						// It takes a run-up
						Vec2f away = hunter.mPosition - character;
						const float distance = std::max(away.length(), 1.0f);
						hunter.mPosition += speed + away * (((distance < 150.0f) ? 1.5f : 0.0f) / distance);
						if (hunter.mTicks >= AIM_FRAMES)
						{
							// To where the character will be. A little bit of steering later on
							const float SPEED = 10.5f + (float)hunter.mDashes * 0.8f;
							const Vec2f target = character + speed * clamp(distance / SPEED, 0.0f, 16.0f);
							const Vec2f way = target - hunter.mPosition;
							hunter.mSpeed = way * (SPEED / std::max(way.length(), 1.0f)) + Vec2f(speed.x * 0.35f, 0.0f);
							hunter.mPhase = Hunt::DASH;
							hunter.mTicks = 0;
							++hunter.mDashes;
							playSound(0xb6);
						}
						break;
					}

					case Hunt::DASH:
					{
						const Vec2f way = character - hunter.mPosition;
						const float distance = std::max(way.length(), 1.0f);
						hunter.mPosition += hunter.mSpeed;
						if (hunter.mTicks < 14)
							hunter.mSpeed += way * (0.28f / distance);
						if (distance < 27.0f && isGoodForLeaving())
						{
							hunter.mPhase = Hunt::CAUGHT;
							hunter.mTicks = 0;
							playSound((gCurrent == friends::PRANK_BANISH) ? 0xaf : 0xb3);
							if (!leave(gCurrent == friends::PRANK_BANISH) && gCurrent == friends::PRANK_BANISH)
							{
								hunter.mPhase = Hunt::DRIFT;		// No memory for that: better not
								gFrames = getLength();
								gAway = Away();
							}
							break;
						}
						if (hunter.mTicks >= DASH_FRAMES)
						{
							hunter.mPhase = Hunt::DRIFT;
							hunter.mTicks = 0;
							hunter.mAngle = std::atan2(hunter.mPosition.y - character.y + 58.0f, hunter.mPosition.x - character.x);
							if (hunter.mDashes >= MAX_DASHES)
							{
								gearsounds::play(Sound::ARRIVED);
								gear::showNotice(gFrom, (gCurrent == friends::PRANK_BANISH) ? "can't believe it. You're too fast for the hole!" : "has to cancel your trip. You're too fast!");
								tell((uint8)gCurrent, friends::PrankResult::DODGED, gFromId);
								gFrames = 100000;
							}
						}
						break;
					}

					case Hunt::CAUGHT:
					{
						// Around and around, and in
						emu().writeMemory8(0xffffb02e, 0x81);
						const float share = saturate((float)hunter.mTicks / (float)CAUGHT_FRAMES);
						hunter.mAngle += 0.18f + share * 0.3f;
						const float radius = 24.0f * (1.0f - share);
						emu().writeMemory16(0xffffb010, (uint16)roundToInt(hunter.mPosition.x + std::cos(hunter.mAngle) * radius));
						emu().writeMemory16(0xffffb014, (uint16)roundToInt(hunter.mPosition.y + std::sin(hunter.mAngle) * radius));
						emu().writeMemory32(0xffffb018, 0);
						if (hunter.mTicks >= CAUGHT_FRAMES)
							gGo = true;
						break;
					}
				}
			}

			void drawHunter()
			{
				const Hunter& hunter = gHunter;
				if (hunter.mAge == 0)
					return;
				static const uint8 TURNING[8] = { 6, 7, 8, 9, 10, 11, 10, 9 };
				const bool isRing = (gCurrent == friends::PRANK_WARP);
				const int appear = hunter.mAge / 5;
				const int frame = (hunter.mPhase == Hunt::DRIFT) ? (hunter.mAge / 6) : (hunter.mAge / 2);
				const int picture = isRing ? (GIANT_1 + ((appear < 6) ? appear : TURNING[frame & 7])) : (HOLE_1 + (frame & 3));
				Vec2f position = hunter.mPosition;
				if (hunter.mPhase == Hunt::AIM)
					position.x += (hunter.mTicks & 2) ? 2.0f : -2.0f;
				float scale = isRing ? 1.0f : saturate((float)hunter.mAge / 40.0f);
				if (hunter.mPhase == Hunt::CAUGHT)
					scale *= 1.0f + 0.4f * std::sin(saturate((float)hunter.mTicks / (float)CAUGHT_FRAMES) * 3.1416f);
				SpriteManager& sprites = RenderParts::instance().getSpriteManager();
				const Vec2i camera((int)emu().readMemory16(0xffffee80), (int)emu().readMemory16(0xffffee84));
				if (hunter.mPhase == Hunt::DASH)
				{
					// Afterimages
					for (int k = 3; k > 0; --k)
						sprites.drawCustomSprite(gKeys[picture], Vec2i(roundToInt(position.x - hunter.mSpeed.x * (float)k * 1.6f) - camera.x, roundToInt(position.y - hunter.mSpeed.y * (float)k * 1.6f) - camera.y), 0, 0x40, 0x9e0f, Color(1.0f, 1.0f, 1.0f, 0.5f - (float)k * 0.12f), 0.0f, scale);
				}
				sprites.drawCustomSprite(gKeys[picture], Vec2i(roundToInt(position.x) - camera.x, roundToInt(position.y) - camera.y), 0, 0x40, (hunter.mPhase == Hunt::CAUGHT) ? 0x2000 : 0x9e10, Color::WHITE, 0.0f, scale);
			}

			// False if there's nowhere to go
			bool startTrip()
			{
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				const bool specialStage = (emu().readMemory8(0xffffffb0) < 7);			// global.chaos_emeralds: one is left to get
				const bool bonusStage = (emu().readMemory8(0xfffffe2a) != 0);			// checkpoint.number: a star post to come back to
				// With all of the emeralds and no star post yet, it's a bonus stage as well: everything here will be as it was, that includes the star post
				if (!specialStage && !bonusStage && gAway.mState.empty())
					return false;

				const uint32 dice = (uint32)(friends::getTime() / 3);
				AudioOut::instance().playAudioDirect(0xaf, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				runForCharacter("fn01bb7e");											// Objects come back later
				const uint8 shields = emu().readMemory8(0xffffb02b) & 0x71;
				if (specialStage && (!bonusStage || (dice % 5) < 3))
				{
					// As a giant ring does it (giantring.lemon), with its one-time star post right here
					runForCharacter("fn02d1cc");
					fixSeconds(0xfffffe54);
					emu().writeMemory8(0xffffffbb, 0);			// global.sk_bluespheres: for a Chaos Emerald
					emu().writeMemory8(0xfffffe48, 1);			// global.stage_type
					emu().writeMemory8(0xffffff97, 1);			// global.in_extra_stage
					emu().writeMemory8(0xfffff600, 0x34);		// global.game_mode
					RMX_LOG_INFO("Pranks: off to a special stage");
					gAway.mBonusStage = false;
				}
				else
				{
					gAway.mBonusStage = true;
					// As the stars over a star post do it (checkpoint.lemon)
					gMoved.mActive = gAway.mState.empty();		// Otherwise all of it will be as it was
					for (size_t k = 0; k < CHECKPOINT_SIZE; ++k)
						gMoved.mOriginal[k] = emu().readMemory8(CHECKPOINT_START + (uint32)k);
					gMoved.mOriginalApparent = emu().readMemory16(CHECKPOINT_APPARENT);
					gMoved.mZoneAct = zoneAct;
					runForCharacter("Checkpoint.SaveCurrentState");
					fixSeconds(0xfffffe36);
					const bool facingLeft = (emu().readMemory8(0xffffb02a) & 0x01) != 0;
					emu().writeMemory16(0xfffffe2e, emu().readMemory16(0xffffb010));
					emu().writeMemory16(0xfffffe30, (emu().readMemory16(0xffffb014) & 0x7fff) | (facingLeft ? 0x8000 : 0));
					gMoved.mPlace = emu().readMemory32(0xfffffe2e);

					const uint16 stage = 0x1300 + (uint16)((dice / 5) % 3) * 0x100;		// Gumball machine, glowing spheres, slot machine
					emu().writeMemory8(0xfffffe48, 2);
					emu().writeMemory16(0xfffffe10, stage);
					emu().writeMemory16(0xffffee4e, stage);		// global.zone_act.apparent
					emu().writeMemory8(0xfffffe2a, 0);
					emu().writeMemory8(0xfffffe02, 1);			// level.restart
					emu().writeMemory8(0xfffffe47, shields);
					emu().writeMemory8(0xffffff96, shields);
					emu().writeMemory8(0xffffff97, 1);
					RMX_LOG_INFO("Pranks: off to bonus stage " << rmx::hexString(stage, 4));
				}
				return true;
			}

			void saveRobotnik()
			{
				char text[64];
				snprintf(text, sizeof(text), "frames=%d\nlast=%d\nstarted=1\n", gRobotnikFrames, gRobotniksLast);
				filewriter::writeFile(ROBOTNIK_FILE, std::vector<uint8_t>(text, text + strlen(text)), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Pranks: could not save " << ROBOTNIK_FILE);
				});
			}

			// Only now: if the game gets left before, it comes the next time
			void onRobotniksPrank(int prank)
			{
				gRobotniksLast = prank;
				gRobotnikFrames = 0;
				saveRobotnik();
			}

			// Each frame an act is being played, no matter how. But his ideas only come where there are pranks
			void countForRobotnik(bool allowed)
			{
				if (!features::isOn(features::Feature::ROBOTNIK_PRANKS) || !features::isOn(features::Feature::SONIC_GEAR))		// The Gear shows who it was
					return;
				if (gRobotnikFrames < 0)
				{
					gRobotnikFrames = 0;
					int started = 0;		// Before he had pulled off a single one, older versions wrote no such line
					if (FILE* file = fopen(ROBOTNIK_FILE, "r"))
					{
						if (fscanf(file, "frames=%d\nlast=%d\nstarted=%d", &gRobotnikFrames, &gRobotniksLast, &started) < 1)
							gRobotnikFrames = 0;
						fclose(file);
						gRobotnikFrames = clamp(gRobotnikFrames, 0, ROBOTNIK_FRAMES);
					}
					if (started == 0)
						gRobotnikFrames = std::max(gRobotnikFrames, ROBOTNIK_HEAD_START);
				}
				if (gRobotnikFrames < ROBOTNIK_FRAMES)
				{
					if (++gRobotnikFrames % ROBOTNIK_SAVE_FRAMES == 0)		// So it goes on from there next time
						saveRobotnik();
					return;
				}
				if (!allowed || !gWaiting.empty() || gCurrent >= 0 || giftdrop::isWaiting())		// Friends first
					return;

				uint32 random = (uint32)(svcGetSystemTick() >> 7);
				int prank = -1;
				for (int tries = 0; tries < 50 && (prank < 0 || prank == gRobotniksLast || nullptr == ROBOTNIK_NOTICES[prank]); ++tries)
				{
					random = random * 1103515245 + 12345;
					prank = (int)((random >> 16) % (uint32)friends::NUM_PRANKS);
				}
				if (nullptr == ROBOTNIK_NOTICES[prank])
					prank = friends::PRANK_PIE;
				if (random % 3 == 0 && gRobotniksLast != friends::PRANK_VISIT)
					prank = friends::PRANK_VISIT;		// Quite often, he comes himself
				if (!norbert::get().mUnlocked && norbert::canTakeOver() && (random >> 4) % 4 == 0)
					prank = friends::PRANK_SWAP;		// Without friends nearby, there's no other way to meet Norbert
				RMX_LOG_INFO("Pranks: Robotnik has an idea: " << INFOS[prank].mName);
				pranks::add((uint8)prank, "Robotnik", 0, (uint8)((random >> 8) % (uint32)Job::_NUM));
				if (prank == friends::PRANK_BOX)
				{
					onRobotniksPrank(prank);
					gear::showNotice("Robotnik", ROBOTNIK_NOTICES[prank]);
				}
				else
				{
					gWaiting.back().mIsRobotniks = true;
				}
			}

			void end()
			{
				// He wants everyone to know, unless there's been an answer already
				if (gIsRobotniks && gCurrent >= 0 && gCurrent != friends::PRANK_GOLD && gCurrent != friends::PRANK_ALARM && !isBossPrank(gCurrent))
				{
					static const char* const BOASTS[4] = { "Hohoho! That was ME!", "Hehe! ALL MY idea!", "Did you like it? It was ME! Hohoho!", "Signed: Dr. Robotnik, GENIUS!" };
					gear::showNotice("Robotnik", BOASTS[(svcGetSystemTick() >> 9) & 3]);
				}
				gIsRobotniks = false;
				clearGuest();
				gCurrent = -1;
				gGo = false;
				gWait = 600;		// Not one after the other
			}
		}


		const char* getName(uint8 prank)
		{
			if (prank == friends::SHOWN_WAWARIO_BOSS)
				return "Wawario, the boss";
			if (prank == friends::SHOWN_WAWARIO_TAXES)
				return "Tax day";
			if (prank == friends::SHOWN_WAWARIO_WINDOW)
				return "Fresh air";
			if (prank == friends::SHOWN_WAWARIO_PIN)
				return "Human pin";
			if (prank == friends::SHOWN_WAWARIO_RING)
				return "Title match";
			if (prank == friends::SHOWN_NO_AIR)
				return "Out of air";
			return INFOS[std::min<size_t>(prank, friends::NUM_PRANKS - 1)].mName;
		}

		const char* getDescription(uint8 prank)
		{
			if (prank == friends::SHOWN_WAWARIO_BOSS)
				return "He beats up their next boss. Then they have to fight HIM";
			if (prank == friends::SHOWN_WAWARIO_TAXES)
				return "A drop kick, a portal, and a minute of doing HIS taxes";
			if (prank == friends::SHOWN_WAWARIO_WINDOW)
				return "Through a window he's brought, then kicked to another zone";
			if (prank == friends::SHOWN_WAWARIO_PIN)
				return "He makes them a bowling pin with a head, and then he bowls";
			if (prank == friends::SHOWN_WAWARIO_RING)
				return "A drop kick, a portal, and 90 seconds of boxing with the champ";
			if (prank == friends::SHOWN_NO_AIR)
				return "The drowning countdown, music and all. Anywhere. Then: HONK!";
			return INFOS[std::min<size_t>(prank, friends::NUM_PRANKS - 1)].mDescription;
		}

		void add(uint8 prank, const std::string& from, uint64 fromId, uint8 job)
		{
			if (prank >= friends::NUM_PRANKS)
				return;
			if (prank == friends::PRANK_BOX)
			{
				giftdrop::add(giftdrop::SURPRISE, from);
				return;
			}
			if (prank == friends::PRANK_WAWARIO && job == friends::WAWARIO_BOSS_JOB)
			{
				if (gBossVisit.mActive)
					return;				// There's only one of him. Thankfully
				gBossVisit = BossVisit();
				gBossVisit.mActive = true;
				gBossVisit.mFrom = from;
				gBossVisit.mFromId = fromId;
				return;
			}
			if (gWaiting.size() >= MAX_WAITING)
				return;
			Waiting waiting;
			waiting.mPrank = prank;
			waiting.mJob = job;
			waiting.mFrom = from;
			waiting.mFromId = fromId;
			gWaiting.push_back(waiting);
			gWait = std::max(gWait, 90);
		}

		bool isAway()		{ return gAway.mActive; }
		bool isGone()		{ return gAway.mActive && gCurrent < 0; }
		bool isBanished()	{ return gAway.mActive && gAway.mBanished; }

		void update(bool inGame, bool inMainMenu)
		{
			if (gSlow > 0 && inGame)
			{
				--gSlow;
				pranktools::setGameSpeed((gSlow == 0) ? 1.0f : 1.0f - 0.7f * (float)gSlow / (float)SLOW_TICKS);
			}
			else if (gGameSpeed != 1.0f && (!inGame || !gPlaying || gCurrent != friends::PRANK_VISIT))
			{
				gSlow = 0;
				pranktools::setGameSpeed(1.0f);
			}
			if (!inGame)
			{
				gExtra = Extra();
				wawarioboss::stop();
				if (inMainMenu && gBossVisit.mIsRematch)
					gBossVisit = BossVisit();			// Nobody's there to have a rematch with
			}

			if (gAway.mActive && gAway.mComeBack && inGame)
			{
				gCurrent = -1;
				gGo = false;
				comeBack();
				return;
			}
			if (!inGame && gAway.mActive)
			{
				// The game was left from there
				if (gAway.mBanished)
					madezone::remove();
				gAway = Away();
				gGo = false;
			}

			// A trip out of the menu is a single stage: once that's over, it goes back to where it came from
			static bool menuTrip = false;
			if (menuTrip)
			{
				const uint8 gameMode = emu().readMemory8(0xfffff600) & 0x7c;
				const uint32 object = emu().readMemory32(0xffffb000);
				if (!inGame)
				{
					menuTrip = false;
				}
				else if ((gameMode == 0x2c || gameMode == 0x30) && object >= 0x04cc00 && object < 0x04e200)
				{
					// The Blue Sphere game's own menu or results are about to fade in
					menuTrip = false;
					RMX_LOG_INFO("Pranks: back from the trip, to the menu; " << (memory::getFree() / 1024) << " KB free");
					GameApp::instance().returnToMenu();
				}
				return;
			}

			// No pranks where they are: whoever sent one should know that it isn't lost
			for (Waiting& waiting : gWaiting)
			{
				waiting.mFrames = (inGame && gPlaying) ? 0 : (waiting.mFrames + 1);
				if (!waiting.mWasTold && waiting.mFrames >= 60 * 6)
					waiting.mWasTold = tell(waiting.mPrank, friends::PrankResult::WAITING, waiting.mFromId);
			}

			// It starts from the main menu's first page only, and not while something in the Sonic Gear is open: in the middle of
			// some settings, it'd just look like a mistake. Until then, it waits
			static int menuFrames = 0;
			if (inMainMenu && gear::isBusy())
			{
				menuFrames = 0;
				return;
			}
			const auto it = inMainMenu ? std::find_if(gWaiting.begin(), gWaiting.end(), [](const Waiting& waiting) { return waiting.mPrank == friends::PRANK_WARP; }) : gWaiting.end();
			if (it == gWaiting.end())
			{
				menuFrames = 0;
				return;
			}
			if (++menuFrames == 60)
			{
				gear::showNotice(it->mFrom, "booked you a surprise trip! Hold on tight...");
				gearsounds::play(Sound::PRANK);
			}
			else if (menuFrames >= 270)
			{
				menuFrames = 0;
				const std::string from = it->mFrom;
				tell(friends::PRANK_WARP, friends::PrankResult::CAUGHT, it->mFromId);
				gWaiting.erase(std::remove_if(gWaiting.begin(), gWaiting.end(), [](const Waiting& waiting) { return waiting.mPrank == friends::PRANK_WARP; }), gWaiting.end());		// One is enough
				RMX_LOG_INFO("Pranks: a trip from the menu; " << (memory::getFree() / 1024) << " KB free");
				GameApp::instance().startSurpriseTrip();
				menuTrip = true;
				gear::showNotice(from, "pranked you! Enjoy your trip to the Blue Spheres.");
			}
		}

		bool isFalseAlarm()
		{
			return gCurrent == friends::PRANK_ALARM && !gNoAir && emu().readMemory8(0xffffff91) == 0x2e && gMusicBefore != 0x2e;
		}

		void onControls(bool allowed, bool allowedInExtras, bool onlyBosses)
		{
			gPlaying = false;
			characterswap::onControls(gCurrent == friends::PRANK_SWAP || norbert::isTakingOver());
			if (updateExtra(allowedInExtras))
				return;
			if (emu().readMemory8(0xfffff600) == 0x0c && wawarioroad::updateLanding())
				return;
			if (gAway.mActive && (gCurrent < 0 || gGo))
			{
				const uint8 gameMode = emu().readMemory8(0xfffff600) & 0x7f;
				const uint16 where = emu().readMemory16(0xfffffe10);
				if (gAway.mBanished)
				{
					if (gameMode == 0x0c && where == ((gAway.mKind == ELSEWHERE) ? PLACES[gAway.mPlace].mZoneAct : madezone::getZoneAct()) && (int8)emu().readMemory8(0xfffff711) > 0)
					{
						gAway.mLeft = true;
						updateBanishment();
					}
				}
				else if (gameMode == 0x34 || (where >> 8) >= 0x13)
				{
					gAway.mLeft = true;
				}
				else if (gAway.mLeft && gameMode == 0x0c && where == gAway.mZoneAct)
				{
					gAway.mComeBack = true;
				}
				else if (gameMode == 0x0c && where != gAway.mZoneAct && (int8)emu().readMemory8(0xfffff711) > 0)
				{
					gAway = Away();			// It went on somewhere else
				}
				return;
			}
			if (emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && emu().readMemory16(0xfffff63a) == 0 && emu().readMemory8(0xffffb005) == 0x02)
				countForRobotnik(allowed);
			const bool isStarted = (emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0);		// global.level_started
			const bool inLevel = allowed && isStarted;
			if (updateBossVisit((allowed || onlyBosses) && isStarted))
			{
				gPlaying = true;
				return;
			}
			if (gWaiting.empty() && gCurrent < 0 && !gMoved.mActive)
				return;

			const uint8 state = emu().readMemory8(0xffffb005);
			if (!inLevel || (state != 0x02 && state != 0x04))		// Normal or hurt
			{
				if (gCurrent == friends::PRANK_WAWARIO && !gHappened && gFrames >= WARNING_FRAMES && gFrames < 100000 && state != 0x06 && allowedInExtras)
				{
					// Into a bonus stage, to get away from him? He'll have to have a look at that
					gExtra = Extra();
					gExtra.mActive = true;
					gExtra.mFrom = gFrom;
					gExtra.mFromId = gFromId;
					gExtra.mIsRobotniks = gIsRobotniks;
					gExtra.mTries = gTries;
				}
				else if (gCurrent >= 0 && !gHappened && gFrames < 100000)
				{
					putBack();
				}
				clearGuest();
				gCurrent = -1;
				gGo = false;
				gSafePlace = Vec2i();
				gAway = Away();
				gWait = std::max(gWait, 200);
				return;
			}
			if (emu().readMemory16(0xfffff63a) != 0)				// global.game.paused
				return;
			gPlaying = true;
			restoreCheckpoint();
			if ((emu().readMemory8(0xffffb02a) & 0x0a) == 0 && emu().readMemory8(0xffffb02e) == 0 && state == 0x02)
				gSafePlace = Vec2i(emu().readMemory16(0xffffb010), emu().readMemory16(0xffffb014));		// Solid ground, and not on top of something

			const bool bossFight = isBossFight();
			if (gCurrent < 0)
			{
				if (gWaiting.empty())		// Only came here to put the star post back
					return;
				const bool free = (state == 0x02) && emu().readMemory8(0xffffb02e) == 0;
				// Whoever stands still next to something might be about to use it. But not forever
				static int standsAround = 0;
				const bool sandRises = (emu().readMemory16(0xfffffe10) == 0x0801 && emu().readMemory16(0xffffeeb2) == 0x10);
				const bool standsStill = (emu().readMemory8(0xffffb02a) & 0x02) == 0 && emu().readMemory16(0xffffb01c) == 0;
				standsAround = (free && !sandRises && (standsStill || fairplay::isWaiting())) ? standsAround + 1 : 0;
				if (!free || isBetweenActs() || ((fairplay::isInLoop() || fairplay::isWaiting()) && standsAround < 60 * 6) || bossFight || giftdrop::isWaiting())
					gWait = std::max(gWait, 30);
				else if (--gWait <= 0)
					start();
				return;
			}

			if (!gHappened && bossFight && gHunter.mPhase != Hunt::CAUGHT && gFrames < getLength())
			{
				putBack();
				end();
				return;
			}
			if (gHunter.mAge > 0 && gHunter.mAge < 60 * 90 && gFrames < getLength() && !isGoodForLeaving())
				--gFrames;		// Patience, it can't do anything right now
			if ((++gFrames >= getLength() && !gGo && gHunter.mPhase != Hunt::CAUGHT) || (bossFight && gHunter.mPhase != Hunt::CAUGHT))
			{
				const bool gotAway = (gFrames >= 100000);
				if (!gotAway && !gHappened)
				{
					RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " didn't get them");
					tell((uint8)gCurrent, (isHunt(gCurrent) && gHunter.mDashes == 0) ? friends::PrankResult::LOST : friends::PrankResult::DODGED, gFromId);
				}
				if (gCurrent == friends::PRANK_ALARM && !gNoAir)
				{
					if (emu().readMemory8(0xffffff91) == 0x2e)			// Otherwise it's the next act's by now
						emu().writeMemory8(0xffffff91, gMusicBefore);
					runForCharacter("chooseFittingMusic");
				}
				if (gCurrent == friends::PRANK_GOLD && !bossFight)
					gear::showNotice(gFrom, "Hehe! None of those were real.");
				else if (gCurrent == friends::PRANK_ALARM && !bossFight && !gNoAir)
					gear::showNotice(gFrom, "HAHA! You should have seen your face!");
				else if ((gCurrent == friends::PRANK_WARP || gCurrent == friends::PRANK_BANISH) && !gotAway)
					gear::showNotice(gFrom, "Trip canceled! Lucky you.");
				end();
				return;
			}
			if (gFrames >= WARNING_FRAMES + 45 && !hasToBeHit(gCurrent))
				onHappened();
			if (gCurrent == friends::PRANK_VISIT)
			{
				updateVisit();
			}
			else if (gCurrent == friends::PRANK_RAIN)
			{
				updateRain(getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_GOLD)
			{
				updateGold(getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_VINES)
			{
				updateVines(getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_BOUNCE)
			{
				updateBouncer(getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_SPRINGS)
			{
				updateSprings(getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_WEIGHT)
			{
				updateWeight(getLength() - gFrames);
			}
			else if (isBossPrank(gCurrent))
			{
				if (!updateGuest(getLength() - gFrames))
					end();
			}
			else if (gCurrent == friends::PRANK_SWAP)
			{
				updateSwap(getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_KNUCKLES)
			{
				if (!knucklesshow::update())
					end();
			}
			else if (gCurrent == friends::PRANK_BANANA || gCurrent == friends::PRANK_BADNIKS)
			{
				if (droppranks::update(gFrames, getLength() - gFrames))
					onHappened();
			}
			else if (isMischief(gCurrent))
			{
				if (gFrames >= WARNING_FRAMES && !mischief::update(gFrames - WARNING_FRAMES, getLength() - gFrames))
					end();
			}
			else if (gCurrent == friends::PRANK_WAWARIO)
			{
				if (gFrames >= WARNING_FRAMES && isPauseRefused())
					wawarioprank::refusePause();
				if (gFrames >= WARNING_FRAMES && !wawarioprank::update(getLength() - gFrames))
					end();
				else if (wawarioprank::wantsTaxes())
				{
					if (startTaxTrip())
						onHappened();
					else
						tell(friends::PRANK_WAWARIO, friends::PrankResult::LOST, gFromId);
					end();
				}
				else if (wawarioprank::wantsRing())
				{
					if (startRingTrip())
						onHappened();
					else
						tell(friends::PRANK_WAWARIO, friends::PrankResult::LOST, gFromId);
					end();
				}
				else if (wawarioprank::wantsWindow())
				{
					if (startElsewhere())
						onHappened();
					else
						tell(friends::PRANK_WAWARIO, friends::PrankResult::LOST, gFromId);
					end();
				}
				else if (wawarioprank::hasHappened())
					onHappened();
			}
			else if (gCurrent == friends::PRANK_KICK)
			{
				if (gFrames >= WARNING_FRAMES && isPauseRefused())
					wawarioprank::refusePause();
				if (gFrames >= WARNING_FRAMES && !wawarioprank::update(getLength() - gFrames))
				{
					end();
				}
				else if (wawarioprank::wantsTrip())
				{
					if (startKickTrip())
						gHappened = true;
					else
						tell(friends::PRANK_KICK, friends::PrankResult::LOST, gFromId);
					end();
				}
			}
			else if (gCurrent == friends::PRANK_SHRINK)
			{
				if (gFrames == WARNING_FRAMES || gFrames == getLength() - 48)
					playSound(0xaf);
				const bool inAir = !isOnGround();
				if (inAir && !gWasInAir && gFrames > WARNING_FRAMES)
					gearsounds::play(Sound::SQUEAK_STEP);		// Small ones have small voices
				gWasInAir = inAir;
			}
			else if (gCurrent == friends::PRANK_WARP || gCurrent == friends::PRANK_BANISH)
			{
				if (gFrames < WARNING_FRAMES / 2)
					return;
				if (gHunter.mAge == 0 && !canGoAnywhere())
				{
					gFrames = getLength();
					return;
				}
				updateHunt();
				if (gGo)
				{
					if ((gCurrent == friends::PRANK_WARP) ? startTrip() : startBanishment())
					{
						gHappened = true;
						tell((uint8)gCurrent, friends::PrankResult::CAUGHT, gFromId);
						end();
					}
					else
					{
						// Nowhere to go after all
						tell((uint8)gCurrent, friends::PrankResult::LOST, gFromId);
						gAway.mComeBack = !gAway.mState.empty();
						gCurrent = -1;
						if (!gAway.mComeBack)
						{
							gAway = Away();
							emu().writeMemory8(0xffffb02e, 0);
						}
					}
				}
			}
			else if (gCurrent == friends::PRANK_ALARM)
			{
				if (gFrames == 1)
				{
					gMusicBefore = emu().readMemory8(0xffffff91);			// level.default_music
					emu().writeMemory8(0xffffff91, 0x2e);
					runForCharacter("chooseFittingMusic");
				}
				if (gFrames < 300 && gFrames % 60 == 1)
					playSound(0x86);
			}
			else if (gCurrent == friends::PRANK_SQUEAK)
			{
				const uint8 flags = emu().readMemory8(0xffffb02a);
				const bool inAir = (flags & 0x02) != 0;
				const int speed = std::abs((int)(int16)emu().readMemory16(0xffffb01c));		// Along the ground
				gStepWait = std::max(gStepWait - 1, 0);
				const bool jumped = (inAir && !gWasInAir && (int16)emu().readMemory16(0xffffb01a) < 0);
				const bool landed = (!inAir && gWasInAir);
				const bool step = (!inAir && (flags & 0x04) == 0 && speed > 0x60 && gStepWait == 0);		// Not while rolling
				if (gFrames > 10 && (jumped || landed || step))
				{
					gearsounds::play(jumped ? Sound::SQUEAK : Sound::SQUEAK_STEP);
					gStepWait = std::max(24 - speed / 0x90, 11);
					Drop note;
					note.mX = (float)emu().readMemory16(0xffffb010) - 6.0f + roll() * 12.0f;
					note.mY = (float)emu().readMemory16(0xffffb014) + 14.0f;
					note.mSpeed = (roll() - 0.5f) * 1.6f;
					gDrops.push_back(note);
				}
				gWasInAir = inAir;
				for (Drop& drop : gDrops)
				{
					++drop.mAge;
					drop.mX += drop.mSpeed;
					drop.mY -= 1.4f;
				}
				gDrops.erase(std::remove_if(gDrops.begin(), gDrops.end(), [](const Drop& drop) { return drop.mAge > 34; }), gDrops.end());
			}
		}

		void onPostFrame()
		{
			if (wawarioboss::isRunning())
			{
				wawarioboss::draw();
				return;
			}
			if (gIsArson)
				wawarioboss::drawArson();
			wawarioroad::drawLanding();
			if (gExtra.mActive)
			{
				if (gExtra.mStarted)
					wawarioland::drawChase();
				return;
			}
			if (gAway.mActive && gAway.mBanished && gAway.mLeft)
			{
				if ((emu().readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)
					return;
				if (gAway.mKind == WAWARIO_LAND)
				{
					wawarioland::drawLand();
					return;
				}
				if (gAway.mKind == RING)
					return;							// The picture covers all of it
				if (gAway.mKind == TAXES)
				{
					wawariotaxes::drawOffice();
					return;
				}
				if (gAway.mKind == ELSEWHERE)
				{
					wawarioroad::draw();
					return;
				}
				if (gAway.mKind == ROBOTNIKLAND)
					robotnikland::drawPark(gAway.mFrames, emu().readMemory16(0xffffee80), (int16)emu().readMemory16(0xffffee84));
				if (gAway.mKind == COMPANY || gAway.mKind == ROBOTNIKLAND)
					gVisitor.draw();
				if (gAway.mGate != 0.0f)
				{
					madezone::moveGate(roundToInt(gAway.mGate));
					madezone::draw();
					const int bob = roundToInt(std::sin((float)gAway.mFrames * 0.08f) * 3.0f);
					drawPicture(EXIT, gAway.mGate, (float)(emu().readMemory16(0xffffb014) - 62 + bob), 0x9e10);
				}
				return;
			}
			if (gPlaying && gCurrent == friends::PRANK_VISIT)
				drawVisit();
			if (!gPlaying || gFrames == 0)
				return;
			if (gCurrent == friends::PRANK_WARP || gCurrent == friends::PRANK_BANISH)
			{
				drawHunter();
			}
			else if (gCurrent == friends::PRANK_SQUEAK)
			{
				for (const Drop& drop : gDrops)
					drawPicture(NOTE, drop.mX, drop.mY, 0x9e10);
			}
			else if (gCurrent == friends::PRANK_DISGUISE)
			{
				// Not while rolled up. It comes down from above at first, and drops off at the end
				const uint8 flags = emu().readMemory8(0xffffb02a);
				const int left = getLength() - gFrames;
				if ((flags & 0x04) == 0 || left < 40)
				{
					const bool facingLeft = (flags & 0x01) != 0;
					const uint8 character = emu().readMemory8(0xffffb038);
					const bool isMoving = (flags & 0x02) != 0 || emu().readMemory16(0xffffb01c) != 0;
					const int forward = isMoving ? 5 : -2;			// Leaning into it, or turned a bit
					const int fall = (gFrames < 45) ? -((45 - gFrames) * 3) : (left < 40) ? ((40 - left) * (40 - left) / 8) : 0;
					const Vec2i position((int)emu().readMemory16(0xffffb010) + (facingLeft ? -forward : forward) - (int)emu().readMemory16(0xffffee80), (int)emu().readMemory16(0xffffb014) - ((character == 1) ? 2 : 6) - (isMoving ? 2 : 0) + fall - (int)emu().readMemory16(0xffffee84));
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[GLASSES], position, 0, facingLeft ? 0x41 : 0x40, 0xaf00, Color::WHITE);
				}
			}
			else if (gCurrent == friends::PRANK_RAIN)
			{
				for (const Drop& drop : gDrops)
					drawPicture((drop.mGone > 0) ? SPLASH : DROP, drop.mX, drop.mY, 0x9e10);
				const bool angry = (gBolt.mCharge > 0 || gBolt.mStrike > 0);
				drawPicture(angry ? CLOUD_ANGRY : CLOUD, gCloudX + ((angry && (gFrames & 2)) ? 1.5f : 0.0f), gCloudY, 0x9e14);
				drawBolt();
			}
			else if (gCurrent == friends::PRANK_VINES)
			{
				drawVine();
			}
			else if (gCurrent == friends::PRANK_BOUNCE)
			{
				const int x = roundToInt(gBouncer.mCenter.x + gBouncer.mPosition.x) - (int)emu().readMemory16(0xffffee80);
				const int y = roundToInt(gBouncer.mCenter.y + gBouncer.mPosition.y) - (int)emu().readMemory16(0xffffee84);
				robotnikraid::drawRobotnik((gFrames / 7) & 1, x, y, (gBouncer.mPosition.x < 0.0f), 1.0f, gBouncer.mSize);
			}
			else if (gCurrent == friends::PRANK_SPRINGS || gCurrent == friends::PRANK_WEIGHT)
			{
				drawTrap();
			}
			else if (isBossPrank(gCurrent))
			{
				gGuest.draw();
			}
			else if (gCurrent == friends::PRANK_SWAP)
			{
				drawPoof();
			}
			else if (gCurrent == friends::PRANK_KNUCKLES)
			{
				knucklesshow::draw();
			}
			else if (gCurrent == friends::PRANK_BANANA || gCurrent == friends::PRANK_BADNIKS)
			{
				droppranks::draw(getLength() - gFrames);
			}
			else if (isMischief(gCurrent))
			{
				if (gFrames >= WARNING_FRAMES)
					mischief::draw(gFrames - WARNING_FRAMES, getLength() - gFrames);
			}
			else if (gCurrent == friends::PRANK_WAWARIO)
			{
				if (gFrames >= WARNING_FRAMES)
					wawarioprank::draw();
			}
			else if (gCurrent == friends::PRANK_KICK)
			{
				if (gFrames < WARNING_FRAMES)
					return;
				Vec2f position;
				float scale = 1.0f;
				const int age = wawarioprank::getRing(position, scale);
				if (age > 0)
				{
					static const uint8 TURNING[8] = { 6, 7, 8, 9, 10, 11, 10, 9 };
					const int appear = age / 5;
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[GIANT_1 + ((appear < 6) ? appear : TURNING[(age / 6) & 7])], Vec2i(roundToInt(position.x) - (int)emu().readMemory16(0xffffee80), roundToInt(position.y) - (int)emu().readMemory16(0xffffee84)), 0, 0x40, 0x9e10, Color::WHITE, 0.0f, scale);
				}
				wawarioprank::draw();
			}
			else if (gCurrent == friends::PRANK_SHRINK)
			{
				drawShrunk();
			}
			else if (gCurrent == friends::PRANK_GOLD)
			{
				for (const Drop& drop : gDrops)
					drawPicture((drop.mGone > 0) ? (PUFF_1 + std::min(drop.mGone / 6, 2)) : (RING_1 + (drop.mAge / 6) % 4), drop.mX, drop.mY, 0x9e10);
			}
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			if (playing && wawarioboss::isRunning())
			{
				wawarioboss::render(drawer, width, height);
				return;
			}
			if (playing && gIsArson)
				wawarioboss::renderArson(drawer, width, height);
			if (playing && gExtra.mActive && gExtra.mStarted)
			{
				wawarioland::renderChase(drawer, width, height);
				return;
			}
			if (playing && gAway.mActive && gAway.mKind == WAWARIO_LAND)
			{
				if (gAway.mLeft && gAway.mFrames > 0)
					wawarioland::renderLand(drawer, width, height, gFrom);
				return;
			}
			if (playing && gAway.mActive && gAway.mKind == RING)
			{
				if (gAway.mLeft && gAway.mFrames > 0 && nullptr != gFight)
				{
					Application::instance().getGameView().fillWindow();
					drawer.drawRect(Recti(0, 0, width, height), Color(0.0f, 0.0f, 0.0f));
					gFight->render(drawer, Recti((width - boxing::Ring::WIDTH) / 2, (height - boxing::Ring::HEIGHT) / 2, boxing::Ring::WIDTH, boxing::Ring::HEIGHT), 1.0f);
				}
				return;
			}
			if (playing && gAway.mActive && gAway.mKind == TAXES)
			{
				if (gAway.mLeft && gAway.mFrames > 0)
					wawariotaxes::renderOffice(drawer, width, height, gFrom);
				return;
			}
			if (gAway.mActive && gAway.mKind == ELSEWHERE)
			{
				const uint8 gameMode = emu().readMemory8(0xfffff600);
				if (!gAway.mLeft && gameMode == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0)
				{
					drawer.drawRect(Recti(0, 0, width, height), Color(0.0f, 0.0f, 0.0f));		// They're already flying, it just hasn't arrived there yet
				}
				else if (playing && gAway.mLeft && gAway.mFrames > 0)
				{
					wawarioroad::render(drawer, width, height);
				}
				return;
			}
			if (playing && gAway.mActive && gAway.mBanished && gAway.mLeft && gAway.mFrames > 0)
			{
				// How much longer, for everyone who wants to know. (That's one person)
				const int left = std::max(BANISH_FRAMES - gAway.mFrames, 0) / 60 + 1;
				static const char* const TEXTS[NUM_BANISHMENTS] = { "The exit is just ahead. Keep running!", "Sit in there and think about it. Boing.", "At least you have company.", "" };
				static const char* const PARK_TEXTS[6] = { "Welcome to ROBOTNIKLAND! Fun for all of me!", "Guests today: 1. A new record!", "The souvenir shop sells mustaches. 9,999 rings.", "All rides are closed. For you.", "Please don't feed the Robotniks.", "Opening hours: until I say so." };
				const float in = saturate((float)gAway.mFrames / 20.0f);
				const int y = height - roundToInt(in * 30.0f);
				drawer.drawRect(Recti(0, y, width, 30), Color(0.05f, 0.0f, 0.10f, 0.78f));
				drawer.drawRect(Recti(0, y, width, 1), Color(0.85f, 0.3f, 0.9f));
				drawer.printText(global::mOxyfontRegular, Recti(10, y + 4, 0, 10), "BANISHED BY " + gFrom, 1, Color(1.0f, 0.75f, 1.0f));
				drawer.printText(global::mOxyfontTiny, Recti(10, y + 18, 0, 10), (gAway.mNoExitTicks > 0) ? std::string("There's no way out! (The HOME button still works, of course)") : (gAway.mKind == ROBOTNIKLAND) ? !robotnikland::getAnnouncement().empty() ? robotnikland::getAnnouncement() : PARK_TEXTS[(gAway.mFrames / 360) % 6] : std::string(TEXTS[gAway.mKind]), 1, (gAway.mNoExitTicks > 0) ? Color(1.0f, 0.5f, 0.4f) : Color::WHITE);
				drawer.printText(global::mSonicFontC, Recti(width - 10, y + 6, 0, 18), String(0, "%d:%02d", left / 60, left % 60).toStdString(), 3, Color(1.0f, 0.9f, 0.4f));
				return;
			}
			if (playing && gPlaying && gCurrent == friends::PRANK_ALARM && !gNoAir)
			{
				// It looks as serious as it can
				const float pulse = 0.5f - 0.5f * std::cos((float)gFrames * 0.105f);
				const float alpha = saturate((float)gFrames / 10.0f) * saturate((float)(320 - gFrames) / 20.0f);
				drawer.drawRect(Recti(0, 0, width, height), Color(1.0f, 0.0f, 0.0f, 0.20f * pulse * alpha));
				const int top = 58;
				drawer.drawRect(Recti(0, top, width, 40), Color(0.0f, 0.0f, 0.0f, 0.75f * alpha));
				for (int x = -40 + (gFrames & 31); x < width; x += 32)
				{
					for (int k = 0; k < 6; ++k)
					{
						drawer.drawRect(Recti(x + k, top + k - 6, 16, 1), Color(1.0f, 0.8f, 0.0f, alpha));
						drawer.drawRect(Recti(x + k, top + 40 + k, 16, 1), Color(1.0f, 0.8f, 0.0f, alpha));
					}
				}
				static const char* const DANGERS[4] = { "SOMETHING HUGE IS COMING", "THE DEATH EGG IS FALLING", "ALL RINGS WILL EXPLODE", "ROBOTNIK LOST HIS PANTS" };
				drawer.printText(global::mSonicFontC, Recti(0, top + 5, width, 18), "WARNING!", 5, Color(1.0f, 0.3f + 0.4f * pulse, 0.2f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(0, top + 25, width, 10), DANGERS[std::min(gFrames / 75, 3)], 5, Color(1.0f, 1.0f, 1.0f, alpha));
				return;
			}
			if (!playing || !gPlaying || gCurrent < 0 || gFrames < WARNING_FRAMES)
			{
				// The pie on its way
				if (playing && gPlaying && gCurrent == friends::PRANK_PIE && gFrames > WARNING_FRAMES - 34)
				{
					makePie();
					const float way = (float)(gFrames - WARNING_FRAMES + 34) / 34.0f;
					const float size = 10.0f + way * way * 170.0f;
					const float x = (float)width * (0.86f - 0.36f * way);
					const float y = (float)height * (0.62f - 0.7f * way + 0.62f * way * way);
					drawer.drawRect(Rectf(x - size * 0.5f, y - size * 0.5f, size, size), gPie[(gFrames / 5) % 3], Color::WHITE);
				}
				return;
			}
			const int frames = gFrames - WARNING_FRAMES;
			const int left = getLength() - gFrames;
			switch (gCurrent)
			{
				case friends::PRANK_VISIT:
					renderVisit(drawer, width, height);
					break;

				case friends::PRANK_FLIP:
					n3ds::gpu::setEffects(0xffffffff, false, true);
					break;

				case friends::PRANK_WOBBLE:
				{
					const float amount = saturate(std::min((float)frames, (float)left) / 60.0f);
					const float time = (float)frames * 0.035f;
					n3ds::gpu::setSway(amount * (0.07f * std::sin(time) + 0.02f * std::sin(time * 2.3f)), amount * 4.0f, time * 2.0f);
					break;
				}

				case friends::PRANK_PIE:
				{
					makePie();
					for (const Splat& splat : SPLATS)
					{
						const int age = frames - splat.mStart;
						if (age < 0)
							continue;
						// Hits the screen a bit too big, then slides down slowly
						const float hit = 1.0f + 0.35f * std::max(1.0f - (float)age / 7.0f, 0.0f);
						const float stretch = 1.0f + (float)age * 0.0007f;
						const float w = (float)splat.mSize * hit;
						const float h = (float)splat.mSize * hit * stretch;
						const float x = splat.mX * (float)width - w * 0.5f;
						const float y = splat.mY * (float)height - (float)splat.mSize * hit * 0.5f + (float)age * splat.mSpeed;
						drawer.drawRect(Rectf(x, y, w, h), gPie[splat.mPicture], Color(1.0f, 1.0f, 1.0f, saturate((float)left / 50.0f)));
					}
					break;
				}

				default:
					if (isMischief(gCurrent))
						mischief::render(drawer, width, height, frames, left);
					else if (gCurrent == friends::PRANK_WAWARIO || gCurrent == friends::PRANK_KICK)
						wawarioprank::render(drawer, width, height);
					break;
			}
		}
	}

	namespace pranktools
	{
		void playSound(uint8 sound)						{ pranks::playSound(sound); }
		float roll()									{ return pranks::roll(); }
		void say(const std::string& text, int frames)	{ pranks::say(text, frames); }
		int getSpeechLeft()								{ return pranks::gSpeech.mFrames; }
		bool findGround(int x, int fromY, int reach, float& outY)	{ return pranks::findGround(x, fromY, reach, outY); }
		bool isUntouchable()							{ return pranks::isUntouchable(); }
		bool isOnGround()								{ return pranks::isOnGround(); }
		bool isFree()									{ return pranks::isFree(); }
		void protect(int frames)						{ pranks::protect(frames); }
		void changeRings(int difference)				{ pranks::changeRings(difference); }
		void changeCharacter(const Vec2f& scale, const Color* tint)	{ pranks::changeCharacter(scale, tint); }
		void moveCharacter(const Vec2i& place, uint16 queue)		{ pranks::moveCharacter(place, queue); }
		void drawBar(float left, float top, float width, float height, const Color& color, uint16 queue)	{ pranks::drawBar(left, top, width, height, color, queue); }
		bool blowUp()									{ return pranks::blowUp(); }
		uint8 changeMusic(uint8 song)
		{
			const uint8 before = EmulatorInterface::instance().readMemory8(0xffffff91);			// level.default_music
			EmulatorInterface::instance().writeMemory8(0xffffff91, song);
			pranks::runForCharacter("chooseFittingMusic");
			return before;
		}

		void drawSpeech(Drawer& drawer, int width, int height, const std::string& text, int age, int left, const Vec2i& mouth, bool beside)
		{
			const float alpha = saturate((float)left / 10.0f) * saturate((float)age / 6.0f);
			Font& font = global::mOxyfontTiny;
			const int boxWidth = font.getWidth(text) + 14;
			const int mouthX = mouth.x;
			const int mouthY = mouth.y;
			const bool toTheRight = (mouthX + 40 + boxWidth < width - 4);
			Recti box(beside ? (toTheRight ? (mouthX + 40) : std::max(mouthX - 40 - boxWidth, 4)) : clamp(mouthX - boxWidth / 2, 4, std::max(width - boxWidth - 4, 4)),
							beside ? clamp(mouthY + 30, 44, height - 40) : clamp(mouthY - 20, 44, height - 40), boxWidth, 17);

			// When two are talking at once, the second one's words go below the first one's
			struct Said { std::string mText; Recti mBox; uint32 mFrame = 0; };
			static Said said[4];
			static int next = 0;
			const uint32 now = Application::instance().getSimulation().getFrameNumber();
			for (int tries = 0; tries < 3; ++tries)
			{
				for (const Said& other : said)
				{
					if (other.mFrame == now && other.mText != text && box.x < other.mBox.x + other.mBox.width + 2 && other.mBox.x < box.x + box.width + 2 && std::abs(box.y - other.mBox.y) < box.height + 5)
						box.y = (other.mBox.y + box.height + 5 <= height - 24) ? (other.mBox.y + box.height + 5) : (other.mBox.y - box.height - 5);
				}
			}
			Said* mine = nullptr;
			for (Said& other : said)
			{
				if (other.mText == text)
					mine = &other;
			}
			if (nullptr == mine)
			{
				mine = &said[next];
				next = (next + 1) % 4;
				mine->mText = text;
			}
			mine->mBox = box;
			mine->mFrame = now;

			const Color edge(1.0f, 0.82f, 0.2f, alpha);
			const Color inside(0.10f, 0.05f, 0.16f, alpha * 0.92f);
			drawer.drawRect(Recti(box.x + 1, box.y, box.width - 2, box.height), edge);
			drawer.drawRect(Recti(box.x, box.y + 1, box.width, box.height - 2), edge);
			drawer.drawRect(Recti(box.x + 1, box.y + 1, box.width - 2, box.height - 2), inside);
			const int tail = clamp(mouthX, box.x + 8, box.x + box.width - 8);
			for (int k = beside ? 5 : 0; k < 5; ++k)
			{
				drawer.drawRect(Recti(tail - 5 + k, box.y + box.height - 1 + k, 11 - k * 2, 1), edge);
				if (k < 4)
					drawer.drawRect(Recti(tail - 4 + k, box.y + box.height - 1 + k, 9 - k * 2, 1), inside);
			}
			drawer.printText(font, Recti(box.x, box.y + 1, box.width, box.height - 2), text.substr(0, (size_t)age + 1), 5, Color(1.0f, 0.95f, 0.85f, alpha));
		}

		void setGameSpeed(float speed)
		{
			if (pranks::gGameSpeed == speed)
				return;
			pranks::gGameSpeed = speed;
			Simulation& simulation = Application::instance().getSimulation();
			simulation.setSpeed(simulation.getDefaultSpeed() * speed);
		}

		bool isRolling()								{ return (EmulatorInterface::instance().readMemory8(0xffffb02a) & 0x04) != 0; }

		void push(float speedX, float speedY, bool tumbles)
		{
			EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
			emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)roundToInt(speedX * 256.0f));
			emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)roundToInt(speedY * 256.0f));
			emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)roundToInt(speedX * 256.0f));
			emulatorInterface.writeMemory8(0xffffb02a, (emulatorInterface.readMemory8(0xffffb02a) | 0x02) & ~0x38);
			emulatorInterface.writeMemory8(0xffffb040, 0);				// Not a jump
			if (tumbles && !isRolling())
			{
				emulatorInterface.writeMemory8(0xffffb027, (speedX < 0.0f) ? 0xff : 0x01);
				emulatorInterface.writeMemory8(0xffffb020, 0);
				emulatorInterface.writeMemory8(0xffffb030, 0);
				emulatorInterface.writeMemory8(0xffffb031, 0x08);
			}
		}
	}
}

#endif
