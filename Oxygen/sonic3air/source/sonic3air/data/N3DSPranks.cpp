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
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/simulation/EmulatorInterface.h"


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
				{ "VISITOR",		"Robotnik drops by. Just to look",		"told Robotnik where you are!",				1080 }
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

			void start()
			{
				const Waiting next = gWaiting.front();
				gWaiting.erase(gWaiting.begin());
				gCurrent = next.mPrank;
				gFrames = 0;
				gWasInAir = true;
				gVisitor = robotnikraid::Visitor();
				gear::showNotice(next.mFrom, INFOS[gCurrent].mNotice);
				gearsounds::play(Sound::PRANK);
				RMX_LOG_INFO("Pranks: " << INFOS[gCurrent].mName << " from " << next.mFrom);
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
			if (gWaiting.empty() && gCurrent < 0)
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

			const bool bossFight = isBossFight();
			if (gCurrent < 0)
			{
				const bool free = (state == 0x02) && emu().readMemory8(0xffffb02e) == 0;
				if (!free || fairplay::isInLoop() || fairplay::isWaiting() || bossFight || giftdrop::isWaiting())
					gWait = std::max(gWait, 30);
				else if (--gWait <= 0)
					start();
				return;
			}

			if (++gFrames >= INFOS[gCurrent].mFrames || bossFight)
			{
				end();
				return;
			}
			if (gCurrent == friends::PRANK_VISIT)
			{
				gVisitor.update((gFrames < INFOS[gCurrent].mFrames - 60) ? 0.8f : 0.0f);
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
