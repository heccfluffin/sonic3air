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

#include "oxygen/application/Application.h"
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
				{ "SQUEAKY SHOES",	"each jump squeaks, 20 seconds",		"swapped your shoes. Try jumping!",			1200 },
				{ "VISITOR",		"Robotnik drops by. Just to look",		"told Robotnik where you are!",				1080 },
				{ "RAIN CLOUD",		"follows them, and only rains there",	"sent you a little cloud!",					1080 },
				{ "FOOL'S GOLD",	"it rains rings! None are real",		"sends you a ring shower!",					660 },
				{ "SURPRISE TRIP",	"off to a special or bonus stage",		"booked you a surprise trip!",				900 }		// At most: usually he's gone much sooner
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
			float gCloudX = 0.0f;
			float gCloudY = 0.0f;
			int gSoundWait = 0;
			uint32 gRandom = 4711;
			const int RAIN_FRAMES = 60;			// The cloud leaves in the last second
			const int GOLD_FRAMES = 200;		// And no new rings in the last seconds

			enum Picture { CLOUD = 0, DROP, SPLASH, RING_1, RING_2, RING_3, RING_4, PUFF_1, PUFF_2, PUFF_3, _NUM_PICTURES };
			uint64 gKeys[_NUM_PICTURES] = {};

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

			float roll()		// From 0 to 1
			{
				gRandom = gRandom * 1103515245u + 12345u;
				return (float)((gRandom >> 8) & 0xffff) / 65536.0f;
			}

			void makePicture(int picture, Bitmap& bitmap)
			{
				if (picture == CLOUD)
				{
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
							const int light = 214 - y * 5;
							bitmap.setPixel(x, y, (depth < 1.2f) ? 0xff402830 : (0xff000000 | (uint32)(std::min(light + 26, 255) << 16) | (uint32)(light << 8) | (uint32)(light - 8)));
						}
					}
					static const char* const FACE[6] = { "K.........K", "KKK.....KKK", "..KW...WK..", "..KW...WK..", "...........", "...KKKKK..." };
					for (int y = 0; y < 6; ++y)
					{
						for (int x = 0; x < 11; ++x)
						{
							if (FACE[y][x] != '.')
								bitmap.setPixel(15 + x, 10 + y, (FACE[y][x] == 'K') ? 0xff301820 : 0xffffffff);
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
					makePicture(k, sprite.accessBitmap());
					sprite.mOffset = Vec2i(-sprite.getBitmap().getWidth() / 2, -sprite.getBitmap().getHeight() / 2);
					++item.mChangeCounter;
				}
			}

			void updateRain(int left)
			{
				const float characterX = (float)emu().readMemory16(0xffffb010);
				const float characterY = (float)emu().readMemory16(0xffffb014);
				const float goalX = characterX + std::sin((float)gFrames * 0.05f) * 5.0f;
				const float goalY = (left < RAIN_FRAMES) ? (characterY - 300.0f) : (characterY - 58.0f);
				if (gFrames == 1 || std::fabs(gCloudX - goalX) > 420.0f || std::fabs(gCloudY - goalY) > 420.0f)
				{
					gCloudX = goalX + ((gFrames == 1) ? 260.0f : 0.0f);
					gCloudY = goalY - 20.0f;
				}
				gCloudX += (goalX - gCloudX) * 0.10f;
				gCloudY += (goalY - gCloudY) * ((left < RAIN_FRAMES) ? 0.03f : 0.14f);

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

			void start()
			{
				preparePictures();
				gDrops.clear();
				gSoundWait = 0;
				const Waiting next = gWaiting.front();
				gWaiting.erase(gWaiting.begin());
				gCurrent = next.mPrank;
				gFrames = 0;
				gWasInAir = true;
				gVisitor = robotnikraid::Visitor();
				gFrom = next.mFrom;
				gear::showNotice(next.mFrom, INFOS[gCurrent].mNotice);
				gearsounds::play(Sound::PRANK);
				RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " from " << next.mFrom);
			}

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

			bool isGoodForTrip()
			{
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				return emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && (emu().readMemory8(0xffffb02a) & 0x0a) == 0 &&		// Standing on the ground, not on an object
					   !fairplay::isInLoop() && !fairplay::isWaiting() && !ambush::isChasing() &&
					   (zoneAct >> 8) <= 0x0a && emu().readMemory16(0xffffeeb2) == 0 &&							// Nothing that moves the level (level.special_scrolling)
					   !(zoneAct == 0x0101 && emu().readMemory16(0xffffb010) < 0x1000);							// Nor the wall in Hydrocity 2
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
				}
				else
				{
					// As the stars over a star post do it (checkpoint.lemon)
					gMoved.mActive = true;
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

		void onControls(bool allowed)
		{
			gPlaying = false;
			if (gWaiting.empty() && gCurrent < 0 && !gMoved.mActive)
				return;

			const bool inLevel = allowed && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0;		// global.level_started
			const uint8 state = emu().readMemory8(0xffffb005);
			if (!inLevel || (state != 0x02 && state != 0x04))		// Normal or hurt
			{
				gCurrent = -1;
				gWait = std::max(gWait, 200);
				return;
			}
			if (emu().readMemory16(0xfffff63a) != 0)				// global.game.paused
				return;
			gPlaying = true;
			restoreCheckpoint();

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

			if (++gFrames >= INFOS[gCurrent].mFrames || bossFight)
			{
				if (gCurrent == friends::PRANK_GOLD && !bossFight)
					gear::showNotice(gFrom, "Hehe! None of those were real.");
				else if (gCurrent == friends::PRANK_WARP)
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
			else if (gCurrent == friends::PRANK_WARP)
			{
				if (gFrames >= WARNING_FRAMES + 40 && isGoodForTrip())
				{
					if (startTrip())
						end();
					else
						gFrames = INFOS[gCurrent].mFrames;
				}
			}
			else if (gCurrent == friends::PRANK_SQUEAK)
			{
				const bool inAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
				if (inAir && !gWasInAir && (int16)emu().readMemory16(0xffffb01a) < 0)
					gearsounds::play(Sound::SQUEAK);
				gWasInAir = inAir;
			}
		}

		void onPostFrame()
		{
			if (gPlaying && gCurrent == friends::PRANK_VISIT)
				gVisitor.draw();
			if (!gPlaying || gFrames == 0)
				return;
			if (gCurrent == friends::PRANK_RAIN)
			{
				for (const Drop& drop : gDrops)
					drawPicture((drop.mGone > 0) ? SPLASH : DROP, drop.mX, drop.mY, 0x9e10);
				drawPicture(CLOUD, gCloudX, gCloudY, 0x9e11);
			}
			else if (gCurrent == friends::PRANK_GOLD)
			{
				for (const Drop& drop : gDrops)
					drawPicture((drop.mGone > 0) ? (PUFF_1 + std::min(drop.mGone / 6, 2)) : (RING_1 + (drop.mAge / 6) % 4), drop.mX, drop.mY, 0x9e10);
			}
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			if (!playing || !gPlaying || gCurrent < 0 || gFrames < WARNING_FRAMES)
				return;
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
