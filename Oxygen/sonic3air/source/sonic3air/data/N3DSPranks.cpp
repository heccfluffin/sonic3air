/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pranks from friends nearby (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSPranks.h"
#include "sonic3air/data/N3DSAmbush.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"

#include "sonic3air/ConfigurationImpl.h"
#include "sonic3air/Game.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/ControlsIn.h"
#include "sonic3air/audio/AudioOut.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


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
			const Info INFOS[friends::NUM_PRANKS] =
			{
				{ "SURPRISE BOX",	"looks like a gift. It isn't",			"",											0 },
				{ "CREAM PIE",		"splat, right onto the screen",			"threw a pie at you!",						420 },
				{ "TOPSY-TURVY",	"the world on its head, 5 seconds",		"turned your world on its head!",			360 },
				{ "SEASICK",		"everything sways for a while",			"sends you out to sea!",					540 },
				{ "SQUEAKY SHOES",	"every step squeaks, 25 seconds",		"swapped your shoes. Take a few steps!",	1500 },
				{ "VISITOR",		"Robotnik drops by. Just to look",		"told Robotnik where you are!",				1080 },
				{ "RAIN CLOUD",		"follows them, and only rains there. Then: ZAP!",	"sent you a little cloud!",			1500 },
				{ "FOOL'S GOLD",	"it rains rings! None are real",		"sends you a ring shower!",					660 },
				{ "SURPRISE TRIP",	"off to a special or bonus stage",		"booked you a trip! Dodge the ring!",		3600 },		// These two at most: usually it's over much sooner
				{ "BANISHMENT",		"nowhere, for 2 minutes, if it hits",	"wants to BANISH you! Dodge the hole!",		3600 },
				{ "DISGUISE",		"nobody will know them, for a minute",	"brought you a perfect disguise!",			3600 },
				{ "FALSE ALARM",	"sirens, a warning... and nothing",		"",											420 },
				{ "STICKY VINES",	"they grab whoever stands around",		"planted something. Don't stand still!",	1500 },
				{ "BOUNCY EGGMAN",	"boing, boing, boing, for 25 seconds",	"sent Eggman. He's VERY happy today!",		1560 },
				{ "SPRING FEVER",	"springs pop out under their feet",		"hid a few springs. Mind your step!",		1200 },
				{ "1000 TONS",		"makes them flat. Very flat",			"dropped something. LOOK UP!",				900 },
				{ "SHRINK RAY",		"tiny for half a minute",				"thinks you're too tall!",					1860 }
			};
			const int WARNING_FRAMES = 60;		// So the notice can be read before something happens to the picture

			struct Waiting
			{
				uint8 mPrank = 0;
				std::string mFrom;
			};
			const size_t MAX_WAITING = 6;
			std::vector<Waiting> gWaiting;
			int gWait = 0;				// Frames until the next one may start
			int gCurrent = -1;			// The prank that's going on
			int gFrames = 0;
			bool gWasInAir = false;
			bool gPlaying = false;		// The act runs right now
			robotnikraid::Visitor gVisitor;
			std::string gFrom;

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
				int mNoExitTicks = 0;			// Since START was pressed there
				float mGate = 0.0f;
				std::vector<uint8> mState;
			};
			Away gAway;
			Vec2i gSafePlace;
			const int BANISH_FRAMES = 120 * 60;
			enum Banishment { HALLWAY = 0, CELL, COMPANY, ROBOTNIKLAND, NUM_BANISHMENTS };
			const int CARNIVAL_NIGHT = 3;			// Of the Act Machine's themes
			float gCloudX = 0.0f;
			float gCloudY = 0.0f;
			int gSoundWait = 0;
			bool gGo = false;			// Caught: off it goes
			uint32 gRandom = 4711;
			const int RAIN_FRAMES = 60;			// The cloud leaves in the last second
			const int GOLD_FRAMES = 200;		// And no new rings in the last seconds

			enum Picture { CLOUD = 0, DROP, SPLASH, RING_1, RING_2, RING_3, RING_4, PUFF_1, PUFF_2, PUFF_3, NOTE, GLASSES, HOLE_1, HOLE_2, HOLE_3, HOLE_4, EXIT, GIANT_1, GIANT_LAST = GIANT_1 + 11, SIGN_1, SIGN_2, BULB_1, BULB_2, CLOUD_ANGRY, VINE, SPRING, SPRING_OUT, WEIGHT, _NUM_PICTURES };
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
			const int FLAT_FRAMES = 110;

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
				const auto drawFromRom = [&](uint32 art, uint16 target, uint32 mapping, uint16 attributes, uint8 frame, uint32 palette)
				{
					romsprites::RomSprite sprite;
					sprite.mLoads[0].mType = romsprites::ArtLoad::Type::NEMESIS;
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
					drawFromRom(0x37fb50, 0x9040, 0x02375c, 0x04a4, (picture == SPRING) ? 0 : 2, 0x0a8b7c);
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
				else if (picture == BULB_1 || picture == BULB_2)
				{
					static const char* const SHAPE[5] = { ".KKK.", "KWCCK", "KCCCK", "KCCDK", ".KKK." };
					bitmap.create(5, 5, 0);
					for (int y = 0; y < 5; ++y)
					{
						for (int x = 0; x < 5; ++x)
						{
							const char pixel = SHAPE[y][x];
							const bool red = (picture == BULB_2);
							if (pixel != '.')
								bitmap.setPixel(x, y, (pixel == 'K') ? 0xff201018 : (pixel == 'W') ? 0xffffffff : (pixel == 'C') ? (red ? 0xff4048f8 : 0xff40e8ff) : (red ? 0xff2020a8 : 0xff1898d8));
						}
					}
				}
				else if (picture == SIGN_1 || picture == SIGN_2)
				{
					// The gate of the best place on earth (says one person)
					static const char* const LETTERS[8][7] =
					{
						{ "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#" },		// R
						{ ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." },		// O
						{ "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####." },		// B
						{ "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.." },		// T
						{ "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#" },		// N
						{ "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####" },		// I
						{ "#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#" },		// K
						{ "#....", "#....", "#....", "#....", "#....", "#....", "#####" }		// L
					};
					static const char* const LETTER_A[7] = { ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" };
					static const char* const LETTER_D[7] = { "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." };
					static const int WORD[12] = { 0, 1, 2, 1, 3, 4, 5, 6, 7, 8, 4, 9 };		// ROBOTNIKLAND
					const int WIDTH = 164;
					const int HEIGHT = 124;
					const int BOARD = 30;
					bitmap.create(WIDTH, HEIGHT, 0);
					for (int y = 0; y < HEIGHT; ++y)
					{
						for (int x = 0; x < WIDTH; ++x)
						{
							if (y < BOARD)
							{
								const bool edge = (y < 1 || y >= BOARD - 1 || x < 1 || x >= WIDTH - 1);
								const bool rim = (y < 6 || y >= BOARD - 6 || x < 6 || x >= WIDTH - 6);
								bitmap.setPixel(x, y, edge ? 0xff180810 : rim ? 0xff20a0f0 : 0xff2818b0);
							}
							else if ((x >= 8 && x < 18) || (x >= WIDTH - 18 && x < WIDTH - 8))
							{
								// Striped posts
								const int inside = (x < 20) ? (x - 8) : (x - (WIDTH - 18));
								const bool edge = (inside == 0 || inside == 9);
								bitmap.setPixel(x, y, edge ? 0xff180810 : (((inside + y) / 7) & 1) ? 0xfff0f0f8 : 0xff2828d0);
							}
						}
					}
					for (int k = 0; k < 12; ++k)
					{
						for (int y = 0; y < 14; ++y)
						{
							for (int x = 0; x < 10; ++x)
							{
								const char* row = (WORD[k] == 8) ? LETTER_A[y / 2] : (WORD[k] == 9) ? LETTER_D[y / 2] : LETTERS[WORD[k]][y / 2];
								if (row[x / 2] != '#')
									continue;
								const int left = 11 + k * 12;
								bitmap.setPixel(left + x + 1, 8 + y + 1, 0xff180810);
								bitmap.setPixel(left + x, 8 + y, (y < 6) ? 0xffa0ffff : 0xff20d0ff);
							}
						}
					}
					for (int k = 0; k < 40; ++k)
					{
						// Light bulbs around it take turns
						const int x = (k < 32) ? (3 + (k / 2) * 10) : ((k & 1) ? (WIDTH - 5) : 3);
						const int y = (k < 32) ? ((k & 1) ? (BOARD - 5) : 2) : (6 + ((k - 32) / 2) * 5);
						const bool on = (((k / 2 + (k & 1)) & 1) == (picture - SIGN_1));
						for (int i = 0; i < 9; ++i)
						{
							if (x + i % 3 < WIDTH && y + i / 3 < BOARD)
								bitmap.setPixel(x + i % 3, y + i / 3, on ? 0xfff0ffff : 0xff2060a0);
						}
					}
					outOrigin = Vec2i(WIDTH / 2, HEIGHT);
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
					robotnikraid::bounceCharacter();
				}
				if (spring.mUsed > 50 || (spring.mUsed == 0 && spring.mTicks > 110))
				{
					spring.mTicks = -1;
					gTrapWait = 24 + (int)(roll() * 50.0f);
				}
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
					if (weight.mTicks < 64)
					{
						// The shadow follows them, but not quite fast enough
						weight.mX += clamp(x + (float)(int16)emu().readMemory16(0xffffb018) / 256.0f * 8.0f - weight.mX, -5.0f, 5.0f);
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
						gFlat = 1;
					return;
				}
				if (++weight.mUsed > 44)
				{
					weight.mTicks = -1;
					gTrapWait = 80;
				}
			}

			// How the character looks. Their sprites were put there by the game just now, whichever character it is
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

			void drawPicture(int picture, float x, float y, uint16 queue)
			{
				const Vec2i position(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], position, 0, 0, queue, Color::WHITE);
			}

			void drawScaled(int picture, float x, float y, uint16 queue, const Vec2f& scale, const Color& color = Color::WHITE)
			{
				const Vec2i position(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], position, 0, 0x40, queue, color, 0.0f, scale);
			}

			void drawBar(float left, float top, float width, float height, const Color& color, uint16 queue)
			{
				const Recti rect(roundToInt(left) - (int)emu().readMemory16(0xffffee80), roundToInt(top) - (int)emu().readMemory16(0xffffee84), std::max(roundToInt(width), 1), std::max(roundToInt(height), 1));
				RenderParts::instance().getSpriteManager().addRectangle(rect, color, queue, SpacesManager::Space::SCREEN, false);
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
				const int left = INFOS[gCurrent].mFrames - gFrames;
				if (since < 0)
					return;
				static const float STEPS[8] = { 1.0f, 0.8f, 1.0f, 0.62f, 0.8f, 0.48f, 0.62f, 0.45f };
				const float scale = (left < 48) ? STEPS[clamp(left / 6, 0, 7)] : STEPS[std::min(since / 6, 7)];
				changeCharacter(Vec2f(scale, scale), nullptr);
			}

			void start()
			{
				gBolt = Bolt();
				gShocked = 0;
				gVine = Vine();
				gTrap = Trap();
				gTrapWait = 0;
				gFlat = 0;
				preparePictures();
				gDrops.clear();
				gSoundWait = 0;
				const Waiting next = gWaiting.front();
				gWaiting.erase(gWaiting.begin());
				gCurrent = next.mPrank;
				gFrames = 0;
				gWasInAir = true;
				gVisitor = robotnikraid::Visitor();
				gHunter = Hunter();
				gStepWait = 0;
				gFrom = next.mFrom;
				if (INFOS[gCurrent].mNotice[0] != 0)
					gear::showNotice(next.mFrom, INFOS[gCurrent].mNotice);
				gearsounds::play(Sound::PRANK);
				RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " from " << next.mFrom);
			}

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

			bool canGoAnywhere()
			{
				if (gCurrent == friends::PRANK_BANISH)
				{
					// Not again and again, no matter from how many friends
					static uint64 last = 0;
					const uint64 now = friends::getTime();
					if (last != 0 && now < last + friends::Mailbox::BANISH_PAUSE)
						return false;
					last = now;
					return true;
				}
				return emu().readMemory8(0xffffffb0) < 7 || emu().readMemory8(0xfffffe2a) != 0;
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
					madezone::remove();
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

				const Away away = std::move(gAway);
				gAway = Away();
				madezone::remove();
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
				gear::showNotice(gFrom, away.mBanished ? "let you out. Until next time!" : "hopes you had a nice trip!");
				gWait = 600;
				RMX_LOG_INFO("Pranks: back at " << emu().readMemory16(0xffffb010) << "," << emu().readMemory16(0xffffb014) << (away.mWasInAir ? " (was in the air)" : ""));
			}

			void updateBanishment()
			{
				madezone::update();
				madezone::holdInPrison();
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
					if (gAway.mKind == ROBOTNIKLAND && gAway.mFrames == 0)
					{
						emu().writeMemory8(0xffffff91, 0x07);		// level.default_music: Carnival Night, what else
						runForCharacter("chooseFittingMusic");
					}
				}
				if (++gAway.mFrames >= BANISH_FRAMES)
					gAway.mComeBack = true;
			}

			// Attractions along the way. It's always the same few, as the way starts over after a while
			void drawRobotnikland()
			{
				const int cameraX = emu().readMemory16(0xffffee80);
				const int cameraY = (int16)emu().readMemory16(0xffffee84);
				const int width = VideoOut::instance().getScreenWidth();
				const int time = gAway.mFrames;
				SpriteManager& sprites = RenderParts::instance().getSpriteManager();
				const auto getX = [&](int place)		// Of the one that's closest to the screen's middle
				{
					const int middle = cameraX + width / 2;
					return middle + (((place - middle) % 2048) + 2048 + 1024) % 2048 - 1024;
				};
				const auto isVisible = [&](int x, int size)  { return x > cameraX - size && x < cameraX + width + size; };

				const int gate = getX(560);
				if (isVisible(gate, 90))
					sprites.drawCustomSprite(gKeys[((time / 16) & 1) ? SIGN_2 : SIGN_1], Vec2i(gate - cameraX, madezone::getGround(gate) - cameraY), 0, 0, 0x1000, Color::WHITE);

				// The big wheel, with him in every seat
				const int wheel = getX(1040);
				if (isVisible(wheel, 130))
				{
					const float turn = (float)time * 0.010f;
					const int x = wheel - cameraX;
					const int y = madezone::getGround(wheel) - 70 - cameraY;
					for (int k = 0; k < 24; ++k)
					{
						const float angle = turn + (float)k * 0.2618f;
						const uint64 key = gKeys[(((k + time / 10) & 1) != 0) ? BULB_1 : BULB_2];
						sprites.drawCustomSprite(key, Vec2i(x + roundToInt(std::cos(angle) * 50.0f), y + roundToInt(std::sin(angle) * 50.0f)), 0, 0, 0x1000, Color::WHITE);
						if (k % 4 == 0)
						{
							for (int step = 0; step < 4; ++step)
								sprites.drawCustomSprite(key, Vec2i(x + roundToInt(std::cos(angle) * (float)(7 + step * 11)), y + roundToInt(std::sin(angle) * (float)(7 + step * 11))), 0, 0, 0x1000, Color(0.8f, 0.8f, 0.9f));
						}
					}
					for (int k = 0; k < 6; ++k)
					{
						const float angle = turn + (float)k * 1.0472f;
						const int seatX = x + roundToInt(std::cos(angle) * 50.0f);
						const int seatY = y + roundToInt(std::sin(angle) * 50.0f) + 12;
						const int laugh = (time + k * 45) % 270;
						if (laugh < robotnikraid::Visitor::LAUGH_FRAMES)
							robotnikraid::Visitor::drawLaughing(laugh, seatX, seatY, (k & 1) != 0, 1.0f, 0.46f);
						else
							robotnikraid::drawRobotnik(0, seatX, seatY, (k & 1) != 0, 1.0f, Vec2f(0.46f, 0.46f));
					}
				}

				// Solid gold, twice as large as life
				const int statue = getX(1520);
				if (isVisible(statue, 90))
				{
					const int y = madezone::getGround(statue) - 40 - cameraY;
					robotnikraid::drawRobotnik(0, statue - cameraX, y, false, 1.0f, Vec2f(2.0f, 2.0f), Color(1.0f, 0.80f, 0.15f));
					for (int k = 0; k < 9; ++k)
						sprites.drawCustomSprite(gKeys[(((k + time / 10) & 1) != 0) ? BULB_1 : BULB_2], Vec2i(statue - cameraX - 56 + k * 14, madezone::getGround(statue) - 3 - cameraY), 0, 0, 0x9e12, Color::WHITE);
				}

				// And a parade that never ends
				const int parade = getX(2000);
				if (isVisible(parade, 200))
				{
					for (int k = 0; k < 5; ++k)
					{
						const int x = parade - 128 + k * 64;
						const int y = madezone::getGround(x) - 34 - std::abs(roundToInt(std::sin((float)time * 0.07f + (float)k * 0.8f) * 26.0f));
						robotnikraid::drawRobotnik((time / 12 + k) & 1, x - cameraX, y - cameraY, ((time / 90) & 1) != 0, 1.0f, Vec2f(0.8f, 0.8f), (k == 2) ? Color::WHITE : (k & 1) ? Color(0.75f, 1.0f, 0.75f) : Color(0.75f, 0.85f, 1.0f));
					}
				}
			}

			// ----- The hunt -----

			bool isGoodForLeaving()		// Also in the air
			{
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				return emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop() && !fairplay::isWaiting() && !ambush::isChasing() &&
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
								gFrames = INFOS[gCurrent].mFrames;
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
				if (!specialStage && !bonusStage)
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

			void end()
			{
				gCurrent = -1;
				gGo = false;
				gWait = 600;		// Not one after the other
			}
		}


		const char* getName(uint8 prank)
		{
			return INFOS[std::min<size_t>(prank, friends::NUM_PRANKS - 1)].mName;
		}

		const char* getDescription(uint8 prank)
		{
			return INFOS[std::min<size_t>(prank, friends::NUM_PRANKS - 1)].mDescription;
		}

		void add(uint8 prank, const std::string& from)
		{
			if (prank >= friends::NUM_PRANKS)
				return;
			if (prank == friends::PRANK_BOX)
			{
				giftdrop::add(giftdrop::SURPRISE, from);
				return;
			}
			if (gWaiting.size() >= MAX_WAITING)
				return;
			Waiting waiting;
			waiting.mPrank = prank;
			waiting.mFrom = from;
			gWaiting.push_back(waiting);
			gWait = std::max(gWait, 90);
		}

		bool isAway()		{ return gAway.mActive; }
		bool isBanished()	{ return gAway.mActive && gAway.mBanished; }

		void update(bool inGame, bool inMainMenu)
		{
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

			// A trip also works from the main menu
			static int menuFrames = 0;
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
				gWaiting.erase(it);
				RMX_LOG_INFO("Pranks: a trip from the menu");
				GameApp::instance().startSurpriseTrip();
			}
		}

		void onControls(bool allowed)
		{
			gPlaying = false;
			if (gAway.mActive && (gCurrent < 0 || gGo))
			{
				const uint8 gameMode = emu().readMemory8(0xfffff600) & 0x7f;
				const uint16 where = emu().readMemory16(0xfffffe10);
				if (gAway.mBanished)
				{
					if (gameMode == 0x0c && where == madezone::getZoneAct() && (int8)emu().readMemory8(0xfffff711) > 0)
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
			if (gWaiting.empty() && gCurrent < 0 && !gMoved.mActive)
				return;

			const bool inLevel = allowed && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0;		// global.level_started
			const uint8 state = emu().readMemory8(0xffffb005);
			if (!inLevel || (state != 0x02 && state != 0x04))		// Normal or hurt
			{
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
				if (!free || fairplay::isInLoop() || fairplay::isWaiting() || bossFight || giftdrop::isWaiting())
					gWait = std::max(gWait, 30);
				else if (--gWait <= 0)
					start();
				return;
			}

			if ((++gFrames >= INFOS[gCurrent].mFrames && !gGo && gHunter.mPhase != Hunt::CAUGHT) || (bossFight && gHunter.mPhase != Hunt::CAUGHT))
			{
				const bool gotAway = (gFrames >= 100000);
				if (gCurrent == friends::PRANK_ALARM)
				{
					if (emu().readMemory8(0xffffff91) == 0x2e)			// Otherwise it's the next act's by now
						emu().writeMemory8(0xffffff91, gMusicBefore);
					runForCharacter("chooseFittingMusic");
				}
				if (gCurrent == friends::PRANK_GOLD && !bossFight)
					gear::showNotice(gFrom, "Hehe! None of those were real.");
				else if (gCurrent == friends::PRANK_ALARM && !bossFight)
					gear::showNotice(gFrom, "HAHA! You should have seen your face!");
				else if ((gCurrent == friends::PRANK_WARP || gCurrent == friends::PRANK_BANISH) && !gotAway)
					gear::showNotice(gFrom, "Trip canceled! Lucky you.");
				end();
				return;
			}
			if (gCurrent == friends::PRANK_VISIT)
			{
				gVisitor.update((gFrames < INFOS[gCurrent].mFrames - 60) ? 0.8f : 0.0f);
			}
			else if (gCurrent == friends::PRANK_RAIN)
			{
				updateRain(INFOS[gCurrent].mFrames - gFrames);
			}
			else if (gCurrent == friends::PRANK_GOLD)
			{
				updateGold(INFOS[gCurrent].mFrames - gFrames);
			}
			else if (gCurrent == friends::PRANK_VINES)
			{
				updateVines(INFOS[gCurrent].mFrames - gFrames);
			}
			else if (gCurrent == friends::PRANK_BOUNCE)
			{
				updateBouncer(INFOS[gCurrent].mFrames - gFrames);
			}
			else if (gCurrent == friends::PRANK_SPRINGS)
			{
				updateSprings(INFOS[gCurrent].mFrames - gFrames);
			}
			else if (gCurrent == friends::PRANK_WEIGHT)
			{
				updateWeight(INFOS[gCurrent].mFrames - gFrames);
			}
			else if (gCurrent == friends::PRANK_SHRINK)
			{
				if (gFrames == WARNING_FRAMES || gFrames == INFOS[gCurrent].mFrames - 48)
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
					gFrames = INFOS[gCurrent].mFrames;
					return;
				}
				updateHunt();
				if (gGo)
				{
					if ((gCurrent == friends::PRANK_WARP) ? startTrip() : startBanishment())
						end();
					else
					{
						// Nowhere to go after all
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
			if (gAway.mActive && gAway.mBanished && gAway.mLeft)
			{
				if ((emu().readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)
					return;
				if (gAway.mKind == ROBOTNIKLAND)
					drawRobotnikland();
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
				gVisitor.draw();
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
				const int left = INFOS[gCurrent].mFrames - gFrames;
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
				drawer.printText(global::mOxyfontTiny, Recti(10, y + 18, 0, 10), (gAway.mNoExitTicks > 0) ? "There's no way out! (The HOME button still works, of course)" : (gAway.mKind == ROBOTNIKLAND) ? PARK_TEXTS[(gAway.mFrames / 360) % 6] : TEXTS[gAway.mKind], 1, (gAway.mNoExitTicks > 0) ? Color(1.0f, 0.5f, 0.4f) : Color::WHITE);
				drawer.printText(global::mSonicFontC, Recti(width - 10, y + 6, 0, 18), String(0, "%d:%02d", left / 60, left % 60).toStdString(), 3, Color(1.0f, 0.9f, 0.4f));
				return;
			}
			if (playing && gPlaying && gCurrent == friends::PRANK_ALARM)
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
			const int left = INFOS[gCurrent].mFrames - gFrames;
			switch (gCurrent)
			{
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
					break;
			}
		}
	}
}

#endif
