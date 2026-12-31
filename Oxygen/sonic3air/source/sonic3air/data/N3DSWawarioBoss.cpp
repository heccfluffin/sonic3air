/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario as a boss (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSWawarioBoss.h"
#include "sonic3air/data/N3DSWawarioBossInside.h"
#include "sonic3air/data/N3DSBossLoot.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace wawarioboss
	{
		namespace inside
		{
			Fight gFight;
			std::vector<Thing> gThings;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2f getCamera()			{ return Vec2f((float)(int16)emu().readMemory16(0xffffee80), (float)(int16)emu().readMemory16(0xffffee84)); }
			float getScreenWidth()		{ return (float)VideoOut::instance().getScreenWidth(); }
			float getScreenHeight()		{ return (float)VideoOut::instance().getScreenHeight(); }
			int dice(int range)			{ return std::min((int)(roll() * (float)range), range - 1); }


			// ----- The boss that was there first -----

			const uint32 FIRST_SLOT = 0xffffb0de;		// After the characters
			const uint32 SLOT_SIZE = 0x4a;
			const int NUM_SLOTS = 90;
			const uint32 JUST_DRAWS = 0x01abc6;			// One of the game's functions: only shows the object
			const uint32 DOES_NOTHING = 0x083ca6;		// And one of the game's that really is empty

			struct Part
			{
				uint32 mSlot = 0;
				uint8 mBytes[SLOT_SIZE];		// As it was
				bool mIsShown = false;
			};
			std::vector<Part> gParts;			// The boss itself comes first
			bool gIsFrozen = false;

			bool isBossCode(uint32 address)		{ return (address >= 0x068000 && address < 0x083c00) || (address >= 0x0884d0 && address < 0x088b00) || (address >= 0x08cf80 && address < 0x08d0c0); }		// Marble Garden's driller and Launch Base's first are further back

			// The last ones are different: they don't count hits like the others, or it's somebody else who does it for them
			const uint32 ROBOT = 0x07fd68, GETAWAY = 0x080160, DOOMSDAY = 0x0817da, RED_EYE = 0x07e0a6, UPSIDE_DOWN = 0x07f0da, WALKING_CAPSULE = 0x06ee72, STONE_GOLEM = 0x07764e, LAVA_CRAWLER = 0x0797fa, HEAT_ARMS = 0x078538;
			const float RAMP_LEVEL = 238.0f;					// Death Egg's last bit of floor, on the run
			const float LAVA_LEVEL = 1556.0f;					// Lava Reef's last lake, with nobody pushing it down

			bool isOnScreen(uint32 slot)
			{
				const float x = (float)emu().readMemory16(slot + 0x10) - (float)(int16)emu().readMemory16(0xffffee80);
				const float y = (float)emu().readMemory16(slot + 0x14) - (float)(int16)emu().readMemory16(0xffffee84);
				return (x > 0.0f && x < getScreenWidth() && y > -10.0f && y < getScreenHeight());
			}

			uint32 findSpecialBoss(uint16 zoneAct)
			{
				for (int k = 0; k < NUM_SLOTS; ++k)
				{
					const uint32 slot = FIRST_SLOT + (uint32)k * SLOT_SIZE;
					const uint32 code = emu().readMemory32(slot);
					const uint8 state = emu().readMemory8(slot + 0x05);
					if (zoneAct == 0x1700 && ((code == ROBOT && state >= 0x0c && state <= 0x10) || (code == GETAWAY && state == 0x08)))
						return slot;
					if (code == DOOMSDAY && (state == 0x04 || state == 0x0e))
						return slot;
					if (code == RED_EYE && isOnScreen(slot))
						return slot;
					if (zoneAct == 0x1601 && code >= 0x063dd4 && code < 0x064700 && emu().readMemory8(slot + 0x29) - 1 < 8u && isOnScreen(slot))
						return slot;
				}
				return 0;
			}

			uint32 findBoss()
			{
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				if (zoneAct == 0x1700 || zoneAct == 0x1601 || (zoneAct >> 8) == 0x0c || zoneAct == 0x0b00)
					return findSpecialBoss(zoneAct);
				for (int k = 0; k < NUM_SLOTS; ++k)
				{
					const uint32 slot = FIRST_SLOT + (uint32)k * SLOT_SIZE;
					if (!isBossCode(emu().readMemory32(slot)))
						continue;
					const uint8 hits = emu().readMemory8(slot + 0x29);
					const uint8 collision = emu().readMemory8(slot + 0x28);
					// Death Egg's second machine can't be touched by anybody but its own ball, Sandopolis' only while it's open, and Flying Battery's capsule only hits itself
					const uint32 code = emu().readMemory32(slot);
					const uint8 state = emu().readMemory8(slot + 0x05);
					const bool isClosed = (zoneAct == 0x0b01 && code == UPSIDE_DOWN && state >= 0x04) || (zoneAct == 0x0801 && code == STONE_GOLEM && state >= 0x06) ||
										  (zoneAct == 0x0400 && code == WALKING_CAPSULE && state >= 0x08);
					const bool isSpiky = (zoneAct == 0x1600 && code == LAVA_CRAWLER && state == 0x04);		// Only what he throws hurts him. That's when the lava flows
					if (hits < 1 || hits > 14 || (collision == 0 && !isClosed) || ((collision & 0xc0) != 0 && !isSpiky))
						continue;
					const float x = (float)emu().readMemory16(slot + 0x10) - getCamera().x;
					const float y = (float)emu().readMemory16(slot + 0x14) - getCamera().y;
					if (zoneAct == 0x0401 && code == 0x06fd16 && state < 0x06)
						continue;			// The laser is still folding itself out, and nothing counts until it's done
					if (code == 0x06c31a && (state < 0x1a || x > getScreenWidth() - 50.0f))
						continue;			// Marble Garden's fight only begins once the ground is gone
					if (x > 0.0f && x < getScreenWidth() && y > -10.0f && y < getScreenHeight())
						return slot;
				}
				return 0;
			}


			// Lava Reef's last lake has platforms that drift by, and something that makes new ones. They're for whoever fights there
			bool isFloating(uint32 code)	{ return (code >= 0x079a54 && code <= 0x079a70) || (code >= 0x079c52 && code <= 0x079e7c); }

			void freeze(uint32 boss)
			{
				// Everything that belongs to it: made by it, or by something that was
				gParts.clear();
				std::vector<uint32> slots(1, boss);
				const bool takesAll = ((emu().readMemory16(0xfffffe10) >> 8) != 0x0c);		// Out there, some of it keeps the rings coming
				bool found = true;
				while (found)
				{
					found = false;
					for (int k = 0; k < NUM_SLOTS; ++k)
					{
						const uint32 slot = FIRST_SLOT + (uint32)k * SLOT_SIZE;
						const uint32 code = emu().readMemory32(slot);
						if (code == 0 || isFloating(code) || std::find(slots.begin(), slots.end(), slot) != slots.end())
							continue;
						const uint32 parent = 0xffff0000 | emu().readMemory16(slot + 0x46);
						if ((isBossCode(code) && takesAll) || std::find(slots.begin(), slots.end(), parent) != slots.end())
						{
							slots.push_back(slot);
							found = true;
						}
					}
				}
				for (const uint32 slot : slots)
				{
					Part part;
					part.mSlot = slot;
					for (uint32 k = 0; k < SLOT_SIZE; ++k)
						part.mBytes[k] = emu().readMemory8(slot + k);
					part.mIsShown = emu().readMemory32(slot + 0x0c) != 0 && (emu().readMemory8(slot + 0x04) & 0x80) != 0;
					gParts.push_back(part);
				}
				gIsFrozen = true;

				// Whoever stood on one of them falls down
				const uint32 stoodOn = 0xffff0000 | emu().readMemory16(0xffffb042);
				const uint8 flags = emu().readMemory8(0xffffb02a);
				if ((flags & 0x08) != 0 && std::find(slots.begin(), slots.end(), stoodOn) != slots.end())
					emu().writeMemory8(0xffffb02a, (flags & ~0x08) | 0x02);
				RMX_LOG_INFO("Wawario: takes over from " << rmx::hexString(emu().readMemory32(boss), 6) << " in " << rmx::hexString(emu().readMemory16(0xfffffe10), 4) << ", " << gParts.size() << " parts, " << (int)emu().readMemory8(boss + 0x29) << " hits left");
			}

			// The layer the last machines are drawn on: its tiles are kept while it's empty
			const uint16 LAYER_SIZE = 0x1000;
			std::vector<uint8> gLayer;
			const uint16 LAYER = 0xc000;

			void hideLayer(bool hidden)
			{
				uint8* layer = &emu().getVRam()[LAYER];
				if (hidden)
				{
					bool isEmpty = true;
					for (int k = 0; k < LAYER_SIZE && isEmpty; ++k)
						isEmpty = (layer[k] == 0);
					if (isEmpty)
						return;
					if (gLayer.empty())
						gLayer.assign(layer, layer + LAYER_SIZE);
					emu().fillVRam(LAYER, 0, LAYER_SIZE);
				}
				else if (!gLayer.empty())
				{
					memcpy(layer, &gLayer[0], LAYER_SIZE);
					for (int k = 0; k < LAYER_SIZE; k += 0x20)
						emu().getVRamChangeBits().setBit((LAYER + k) / 0x20);
					gLayer.clear();
				}
			}

			// Shown somewhere else than it was, or not at all
			void showBoss(bool shown, const Vec2f& offset = Vec2f())
			{
				if (!gIsFrozen)
					return;
				const int moveX = roundToInt(offset.x);
				const int moveY = roundToInt(offset.y);
				const uint16 zone = emu().readMemory16(0xfffffe10);
				if (zone == 0x1700 || (zone >> 8) == 0x0c)
				{
					// These are too big for sprites, they're a whole layer of the picture. One that starts over at its edges, so there's no
					// moving it out of sight: it gets emptied instead
					const uint8* bytes = gParts[0].mBytes;
					hideLayer(!shown);
					emu().writeMemory16(0xffffeed4, (uint16)(((bytes[0x10] << 8) | bytes[0x11]) + (shown ? moveX : 0)));
					emu().writeMemory16(0xffffeed6, (uint16)(((bytes[0x14] << 8) | bytes[0x15]) + (shown ? moveY : 0)));
				}
				for (const Part& part : gParts)
				{
					emu().writeMemory32(part.mSlot, (shown && part.mIsShown) ? JUST_DRAWS : DOES_NOTHING);
					emu().writeMemory8(part.mSlot + 0x28, 0);
					const auto move = [&](uint32 index, int difference) { emu().writeMemory16(part.mSlot + index, (uint16)(((part.mBytes[index] << 8) | part.mBytes[index + 1]) + difference)); };
					move(0x10, moveX);
					move(0x14, moveY);
					if ((part.mBytes[0x04] & 0x40) != 0)
					{
						// More pictures, with positions of their own
						const int number = std::min((part.mBytes[0x16] << 8) | part.mBytes[0x17], 8);
						for (int k = 0; k < number; ++k)
						{
							move(0x18 + k * 6, moveX);
							move(0x1a + k * 6, moveY);
						}
					}
				}
			}

			void bringBossBack()
			{
				if (!gIsFrozen)
					return;
				hideLayer(false);
				for (const Part& part : gParts)
				{
					for (uint32 k = 0; k < SLOT_SIZE; ++k)
						emu().writeMemory8(part.mSlot + k, part.mBytes[k]);
				}
				gIsFrozen = false;
			}

			// In the game's own words, with A0 set
			void callGameScript(const char* functionName, uint32 a0)
			{
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emu().getRegister(k);
				emu().getRegister(EmulatorInterface::Register::A0) = a0;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction(functionName, false);
				for (size_t k = 0; k < 16; ++k)
					emu().getRegister(k) = registers[k];
			}

			// The last hit, the way the characters do it. What comes after that is the game's own business
			void finishBoss()
			{
				if (gParts.empty())
					return;
				const uint32 slot = gParts[0].mSlot;
				std::vector<uint32> twins;			// Knuckles meets two at once in Launch Base, and both have to go
				for (size_t k = 1; k < gParts.size(); ++k)
					twins.push_back(gParts[k].mSlot);
				bringBossBack();
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				const uint32 code = emu().readMemory32(slot);
				if (zoneAct == 0x1700 && code == ROBOT)
				{
					// It falls through the floor, and somebody flees in what's left of it
					for (size_t k = 1; k < gParts.size(); ++k)
					{
						for (uint32 i = 0; i < SLOT_SIZE; ++i)
							emu().writeMemory8(gParts[k].mSlot + i, 0);
					}
					emu().writeMemory8(slot + 0x05, 0x16);
					emu().writeMemory8(slot + 0x2a, emu().readMemory8(slot + 0x2a) | 0x80);
					emu().writeMemory8(slot + 0x38, emu().readMemory8(slot + 0x38) | 0x10);
					emu().writeMemory8(0xffffee0a, 0xff);			// The camera belongs to it from now on
					gParts.clear();
					return;
				}
				if (code == DOOMSDAY)
				{
					emu().writeMemory32(slot, 0x081bbe);
					emu().writeMemory8(slot + 0x05, 0);
					emu().writeMemory8(slot + 0x20, 0);
					emu().writeMemory8(slot + 0x2a, emu().readMemory8(slot + 0x2a) | 0x80);
					emu().writeMemory8(0xfffff7ca, 0xff);
					emu().writeMemory16(0xfffff670, 0x7fff);
					// It only falls once the picture has caught up with it, and it's far ahead when it never got to the second half
					const uint16 besideThem = emu().readMemory16(0xffffee78) + 0x40;
					if ((int16)(emu().readMemory16(slot + 0x10) - besideThem) > 0)
						emu().writeMemory16(slot + 0x10, besideThem);
					const uint16 cameraY = emu().readMemory16(0xffffee84);
					emu().writeMemory16(0xffffee18, cameraY);
					emu().writeMemory16(0xffffee1a, cameraY);
					const uint16 other = emu().readMemory16(0xfffffa8e);
					if (other != 0)
					{
						const uint32 emerald = 0xffff0000 | other;
						emu().writeMemory8(emerald + 0x38, emu().readMemory8(emerald + 0x38) & ~0x04);
						emu().writeMemory16(emerald + 0x18, (uint16)-0x400);
						emu().writeMemory16(emerald + 0x1a, 0);
					}
					gParts.clear();
					return;
				}
				if (code == WALKING_CAPSULE)
				{
					// As if one of its own arms had hit it, for the last time
					emu().writeMemory8(slot + 0x20, 0);
					emu().writeMemory8(slot + 0x29, 1);
					emu().writeMemory8(slot + 0x3a, emu().readMemory8(slot + 0x3a) | 0x40);
					gParts.clear();
					return;
				}
				if (code == RED_EYE)
				{
					emu().writeMemory8(slot + 0x29, 8);				// This one counts the other way around, and notices it by itself
					gParts.clear();
					return;
				}
				if (zoneAct == 0x1601)
				{
					callGameScript("fn064310", slot);
					gParts.clear();
					return;
				}
				if (zoneAct == 0x0900)
				{
					// Lava Reef's first has two arms, and they belong to what's in the lava below
					uint32 owner = slot;
					if (code != HEAT_ARMS)
						owner = 0xffff0000 | emu().readMemory16(slot + 0x44);
					if (emu().readMemory32(owner) == HEAT_ARMS)
					{
						emu().writeMemory8(owner + 0x20, 0);
						emu().writeMemory8(owner + 0x28, 0);
						emu().writeMemory8(owner + 0x29, 0);
						callGameScript("fn078c60", owner);
						RMX_LOG_INFO("Wawario: crashed into 078538");
						gParts.clear();
						return;
					}
				}
				if (zoneAct == 0x0601 && code >= 0x072000 && code < 0x0738d0)
				{
					// It loses one part of itself after the other, and each of them waits for its own sign
					emu().writeMemory8(slot + 0x38, emu().readMemory8(slot + 0x38) | 0x07);
					for (const uint32 part : twins)
					{
						if (emu().readMemory32(part) == 0x0730c0)
							emu().writeMemory32(part, emu().readMemory32(part + 0x34));		// It's done waiting
					}
				}
				if (zoneAct == 0x0600)
				{
					for (const uint32 twin : twins)
					{
						if (emu().readMemory32(twin) != code)
							continue;
						emu().writeMemory8(twin + 0x20, 0);
						emu().writeMemory8(twin + 0x28, 0);
						emu().writeMemory8(twin + 0x29, 0);
					}
				}
				emu().writeMemory8(slot + 0x1c, 0);
				emu().writeMemory8(slot + 0x20, 0);					// Not blinking
				if (zoneAct == 0x0300)
				{
					// The one in the Carnival counts what its own ball does to it
					emu().writeMemory8(slot + 0x44, 1);
					emu().writeMemory8(slot + 0x45, 1);
				}
				if (code == UPSIDE_DOWN)
				{
					emu().writeMemory8(slot + 0x29, 1);
					emu().writeMemory8(slot + 0x42, 1);				// That's what its ball does to it
				}
				else if (zoneAct == 0x0901 || zoneAct == 0x1600)
				{
					// Lava Reef's last machine only counts what its own spikes do to it
					emu().writeMemory8(slot + 0x29, 1);
					emu().writeMemory8(slot + 0x2a, emu().readMemory8(slot + 0x2a) | 0x40);
				}
				else
				{
					if (zoneAct == 0x0701)
					{
						// It wouldn't give up before the end of the forest. If it never got to flee, the way there is still closed
						if ((emu().readMemory8(slot + 0x38) & 0x80) == 0)
							callGameScript("fn0760c4", slot);
						emu().writeMemory8(slot + 0x38, emu().readMemory8(slot + 0x38) | 0x80);

						// The dish that makes the weather goes down with it, and takes the storm's colors along
						bool hadDish = false;
						for (const uint32 part : twins)
						{
							const uint32 partCode = emu().readMemory32(part);
							if (partCode != 0x07654a && partCode != 0x07662a && partCode != 0x076652)
								continue;
							hadDish |= (partCode == 0x07654a);
							for (uint32 i = 0; i < SLOT_SIZE; ++i)
								emu().writeMemory8(part + i, 0);
						}
						if (hadDish)
						{
							emu().writeMemory8(slot + 0x38, emu().readMemory8(slot + 0x38) | 0x04);
							emu().writeMemory8(0xfffff7c1, 0);
							for (uint32 i = 0; i < 0x60; i += 2)
							{
								const uint16 color = emu().readMemory16((i < 0x20) ? (0x0769d4 + i) : (0x0a945c + i - 0x20));
								emu().writeMemory16(0xfffffc20 + i, color);
								emu().writeMemory16(0xfffffca0 + i, color);
							}
						}
					}
					emu().writeMemory8(slot + 0x25, emu().readMemory8(slot + 0x28));
					emu().writeMemory8(slot + 0x28, 0);
					emu().writeMemory8(slot + 0x29, (zoneAct == 0x0701) ? 1 : 0);
					if (zoneAct != 0x0300)
						emu().writeMemory8(slot + 0x2a, emu().readMemory8(slot + 0x2a) | 0x80);
					if (code == STONE_GOLEM)
						callGameScript("fn0781e4", slot);			// Closed, it wouldn't notice
				}
				RMX_LOG_INFO("Wawario: crashed into " << rmx::hexString(emu().readMemory32(slot), 6));
				gParts.clear();
			}

			Vec2f getBossPosition()
			{
				if (gParts.empty())
					return getCharacter();
				const uint32 code = ((uint32)gParts[0].mBytes[0] << 24) | ((uint32)gParts[0].mBytes[1] << 16) | ((uint32)gParts[0].mBytes[2] << 8) | gParts[0].mBytes[3];
				if (code == ROBOT)
					return getCamera() + Vec2f(getScreenWidth() * 0.62f, 96.0f);
				const uint8* bytes = gParts[0].mBytes;
				const Vec2f position((float)((bytes[0x10] << 8) | bytes[0x11]), (float)((bytes[0x14] << 8) | bytes[0x15]));
				return (code == DOOMSDAY) ? position + Vec2f(115.0f, 95.0f) : position;		// That one's corner. It's a big one
			}


			// ----- And the one who's there now -----

			const int CROWD_SIZE = 5;

			const Act* gAct = nullptr;
			const Form* gForm = nullptr;
			Vec2f gTwin;
			bool gHasTwin = false;
			Look gLook;
			std::vector<Prop> gProps;
			struct Bar
			{
				float mLeft, mTop, mWidth, mHeight;
				Color mColor;
				uint16 mQueue;
			};
			std::vector<Bar> gBars;

			void drawLight(const Vec2f& position, float size, const Color& color)
			{
				gBars.push_back({ position.x - size, position.y - size, size * 2.0f, size * 2.0f, color, 0x9e2d });
				if (size > 3.0f)
					gBars.push_back({ position.x - size * 0.4f, position.y - size * 0.4f, size * 0.8f, size * 0.8f, Color(1.0f, 1.0f, 1.0f, color.a), 0x9e2e });
			}
			void drawFrame(const Vec2f& position, const Vec2f& size)
			{
				gBars.push_back({ position.x - 3.0f, position.y - 3.0f, size.x + 6.0f, size.y + 6.0f, Color(0.0f, 0.0f, 0.0f), 0x9e20 });
				gBars.push_back({ position.x - 2.0f, position.y - 2.0f, size.x + 4.0f, size.y + 4.0f, Color(1.0f, 0.86f, 0.14f), 0x9e21 });
				gBars.push_back({ position.x, position.y, size.x, size.y, Color(0.14f, 0.0f, 0.28f), 0x9e22 });
				for (int k = 1; k < 3; ++k)
					gBars.push_back({ position.x + size.x * (float)k / 3.0f - 1.0f, position.y, 2.0f, size.y, Color(1.0f, 0.86f, 0.14f), 0x9e23 });
			}
			void drawGlow(const Vec2f& position, const Vec2f& size, const Color& color, int layer)
			{
				gBars.push_back({ position.x, position.y, size.x, size.y, color, (uint16)(0x9e2a + layer) });
			}
			void drawRain(const Vec2f& position)
			{
				gBars.push_back({ position.x, position.y, 1.0f, 6.0f, Color(0.57f, 0.86f, 1.0f, 0.8f), 0x9e25 });
			}
			void drawStrip(const Vec2f& position, float width, float height)
			{
				gBars.push_back({ position.x - 1.0f, position.y - 1.0f, width + 2.0f, height + 2.0f, Color(0.0f, 0.0f, 0.0f), 0x9e2a });
				gBars.push_back({ position.x, position.y, width, height, Color(1.0f, 1.0f, 1.0f), 0x9e2b });
				gBars.push_back({ position.x, position.y + height * 0.65f, width, height * 0.35f, Color(0.71f, 0.71f, 0.86f), 0x9e2c });
			}

			std::string gLine;
			int gLineTicks = 0;
			void shout(const char* text, int ticks)
			{
				gLine = text;
				gLineTicks = ticks;
			}
			// His song
			uint64 gSong = 0;
			void playSong(uint64 key)
			{
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
				musiclock::onStop(0);
				if (key != 0)
				{
					AudioOut::instance().playAudioDirect(key, AudioOut::SoundRegType::MUSIC, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
					musiclock::gLast = key;
				}
				gSong = key;
			}

			// Only by a mod: some of them open a menu of their own in the middle of a level
			bool isPaused()		{ return emu().readMemory16(0xfffff63a) != 0; }
			bool isAlive()		{ const uint8 state = emu().readMemory8(0xffffb005); return state == 0x02 || state == 0x04; }
			bool isSuper()		{ return emu().readMemory8(0xfffffe19) != 0 || emu().readMemory8(0xfffff667) != 0; }

			// In the Doomsday Zone, everybody is super. There, something hard sends even them spinning, and that costs time, so rings
			bool isInSpace()	{ return emu().readMemory8(0xfffffe10) == 0x0c; }
			void spinAway(uint8 frames)
			{
				emu().writeMemory8(0xffffb034, frames);
				const uint16 mover = emu().readMemory16(0xfffffa8e);
				if (mover != 0)
					emu().writeMemory16((0xffff0000 | mover) + 0x18, (uint16)-0x1000);
			}

			bool isAttacking()	{ return isInSpace() ? (emu().readMemory8(0xffffb034) == 0) : isRolling() || (emu().readMemory8(0xffffb02b) & 0x02) != 0 || isSuper(); }		// Invincible, or super
			bool isSmashing()	{ return isAttacking() && !isInSpace(); }
			int getMood()		{ return (gFight.mHits <= 2) ? 2 : (gFight.mHits <= 5) ? 1 : 0; }
			bool isGiant()		{ return gFight.mHasGrown && gForm == nullptr && gAct != nullptr && gAct->mIsFinal && gAct->mFinale == Act::Finale::MEGA; }
			int getTwist()		{ return (gAct != nullptr && gAct->mIsFinal) ? 4 : 2; }
			float getHaste()
			{
				const float finale = !gFight.mHasGrown ? 1.0f : (gForm != nullptr) ? ((gForm->mSize < 0.8f) ? 1.2f : 1.05f) : (gAct->mFinale == Act::Finale::MEGA) ? 1.0f : 1.2f;
				return finale + 0.13f * (float)getMood();
			}

			void enter(Move move)
			{
				gFight.mMove = move;
				gFight.mTicks = 0;
				gFight.mPart = 0;
				gFight.mPartTicks = 0;
				gFight.mIsMirrored = false;
				gLook = Look();
			}

			void add(Thing::Kind kind, const Vec2f& position, const Vec2f& speed)
			{
				if (gThings.size() >= 56)
					return;
				Thing thing;
				thing.mKind = kind;
				thing.mPosition = position;
				thing.mSpeed = speed;
				gThings.push_back(thing);
			}

			// With a picture, and they hurt
			void addDanger(Thing::Kind kind, uint8 picture, const Vec2f& position, const Vec2f& speed, float size)
			{
				add(kind, position, speed);
				if (gThings.empty() || gThings.back().mKind != kind)
					return;
				gThings.back().mPicture = picture;
				gThings.back().mSize = size;
			}

			void addPuffs(const Vec2f& position, int number)
			{
				for (int k = 0; k < number; ++k)
					add(Thing::Kind::PUFF, position + Vec2f((roll() - 0.5f) * 30.0f, (roll() - 0.5f) * 10.0f), Vec2f((roll() - 0.5f) * 5.0f, -roll() * 2.0f));
			}

			void addStars(const Vec2f& position, int number)
			{
				for (int k = 0; k < number; ++k)
				{
					const float angle = ((float)k + roll()) / (float)number * 6.2832f;
					add(Thing::Kind::STAR, position, Vec2f(std::cos(angle), std::sin(angle)) * (2.5f + roll() * 2.0f));
				}
			}

			// Where it ends on both sides: the camera is held for a boss, but the room can be wider than the picture
			void getArena(float& outLeft, float& outRight)
			{
				const Vec2f camera = getCamera();
				outLeft = std::max((float)emu().readMemory16(0xffffee14), camera.x - 6.0f) + 30.0f;
				outRight = std::min((float)emu().readMemory16(0xffffee16) + getScreenWidth(), camera.x + getScreenWidth() + 6.0f) - 30.0f;
				if (outRight - outLeft < 200.0f)
				{
					outLeft = camera.x + 30.0f;
					outRight = camera.x + getScreenWidth() - 30.0f;
				}
			}

			float getFloor(float x)
			{
				const Vec2f camera = getCamera();
				if (!gFight.mIsMidAir)
				{
					float ground = 0.0f;
					if (findGround(roundToInt(x), roundToInt(gFight.mStoodAt) - 60, 150, ground))
						return ground;
				}
				return clamp(gFight.mStoodAt, camera.y + 70.0f, camera.y + getScreenHeight() - 8.0f);
			}

			void faceThem()		{ gFight.mToRight = (getCharacter().x > gFight.mPosition.x); }

			void hurt(float fromX)
			{
				if (isInSpace())
				{
					if (!isAttacking() || emu().readMemory8(0xffffb005) != 0x02)
						return;
					spinAway(0x3b);
					playSound(0xb4);
				}
				else
				{
					if (isUntouchable() || emu().readMemory8(0xffffb005) != 0x02 || isAttacking())
						return;
					robotnikraid::hurtCharacter(fromX > getCharacter().x);
				}
				static const char* const LINES[6] = { "WAHAHA! RIGHT IN THE FACE!", "THAT'S WHAT YOU GET! FOR... STUFF!", "TOO SLOW! WAY TOO SLOW!", "DID THAT HURT? GOOD!", "ONE POINT FOR WAWA!", "SHOULD'VE EATEN GARLIC!" };
				if (gLineTicks < 20)
					shoutAny(LINES, 70);
			}

			void bounceOff(const Vec2f& from)
			{
				if (isInSpace())
				{
					spinAway(0x30);
					return;
				}
				const Vec2f character = getCharacter();
				const float speedX = std::max(std::fabs((float)(int16)emu().readMemory16(0xffffb018) / 256.0f), 2.5f) * ((character.x < from.x) ? -1.0f : 1.0f);
				const float speedY = std::fabs((float)(int16)emu().readMemory16(0xffffb01a) / 256.0f);
				const bool below = (character.y > from.y + 14.0f);
				emu().writeMemory16(0xffffb018, (uint16)(int16)(speedX * 256.0f));
				if (isOnGround())
					emu().writeMemory16(0xffffb01c, (uint16)(int16)(speedX * 256.0f));
				else
					emu().writeMemory16(0xffffb01a, (uint16)(int16)((below ? std::max(speedY, 1.0f) : -std::max(speedY, 4.0f)) * 256.0f));
			}

			Vec2f getMiddle()	{ return gFight.mPosition + Vec2f(0.0f, (gFight.mIsMirrored ? 32.0f : -32.0f) * gFight.mSize); }

			// He's always one of five, for a moment
			Vec2f getInCrowd(int index)
			{
				float left = 0.0f, right = 0.0f;
				getArena(left, right);
				const float width = right - left;
				const float pace = 3.4f + 0.7f * (float)getMood();
				float way = std::fmod((float)gFight.mTicks * pace * ((index & 1) ? 1.0f : 1.25f) + (float)index * width * 0.43f, width * 2.0f);
				const bool back = (way > width);
				way = back ? (width * 2.0f - way) : way;
				const float x = left + way;
				return Vec2f(x, getFloor(x) - std::fabs(std::sin((float)gFight.mTicks * 0.09f + (float)index * 1.3f)) * ((index % 3 == 1) ? 46.0f : 8.0f));
			}

			void takeHit()
			{
				Fight& fight = gFight;
				if (isInBubble())
				{
					fight.mFlash = 40;
					bounceOff(getMiddle());
					popBubble();
					return;
				}
				--fight.mHits;
				fight.mFlash = 1;
				bounceOff(getMiddle());
				playSound(0x6e);
				gearsounds::play(Sound::KICK);
				addStars(getMiddle(), 7);
				// Something always falls out of his pockets. More of it for those who have nothing left
				const int numCoins = (emu().readMemory16(0xfffffe20) == 0) ? 5 : 2;
				for (int k = 0; k < numCoins; ++k)
					add(Thing::Kind::COIN, getMiddle(), Vec2f((roll() - 0.5f) * 5.0f, -3.0f - roll() * 3.0f));

				if (fight.mHits <= 0)
				{
					shout("NOOOO! NOT THE MOUSTAAAACHE!!", 110);
					fight.mSpeed = Vec2f((getCharacter().x < fight.mPosition.x) ? 11.0f : -11.0f, -9.0f);
					fight.mRounds = 0;
					fight.mWasSafe = 1;
					playSound(0xb4);
					gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mKind != Thing::Kind::COIN && thing.mKind != Thing::Kind::STAR; }), gThings.end());
					enter(Move::PINBALL);
					return;
				}
				if (fight.mHits == getTwist() && !fight.mHasGrown)
				{
					shout("UGH... TELL MY GARLIC... I LOVED IT...", 130);
					gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mKind != Thing::Kind::COIN && thing.mKind != Thing::Kind::STAR; }), gThings.end());
					enter(Move::PLAYS_DEAD);
					return;
				}
				static const char* const LINES[9] = { "OW! MY EVERYTHING!", "THAT TICKLED! ...NO IT DIDN'T!", "HEY! MY MONEY!", "I MEANT TO DO THAT!", "YOU HIT LIKE A PICKLE!", "THAT WAS MY GOOD BELLY!", "OW! THAT'S ILLEGAL HERE!", "MAMA! THEY'RE HITTING BACK!", "I'M TELLING ROBOTNIK! OH, WAIT..." };
				shoutAny(LINES, 80);
				fight.mSpeed = Vec2f((getCharacter().x < fight.mPosition.x) ? 4.0f : -4.0f, -4.5f);
				enter(Move::STAGGERS);
			}

			bool isBlinkShown()		{ return (gFight.mTicks % 34) >= 9; }

			// Where the things around him are, on the way out and back in
			Vec2f getInOrbit(int index)
			{
				const Fight& fight = gFight;
				const float share = saturate((float)fight.mTicks / 40.0f) * saturate((float)(250 - fight.mTicks) / 30.0f);
				const float distance = share * (62.0f + 46.0f * std::sin((float)fight.mTicks * 0.035f));
				const float angle = (float)fight.mTicks * (0.075f + 0.012f * (float)getMood()) + (float)index * 1.2566f;
				return getMiddle() + Vec2f(std::cos(angle) * distance, std::sin(angle) * distance * 0.62f);
			}

			// What touches whom
			void updateTouch()
			{
				Fight& fight = gFight;
				if (!isAlive() || fight.mFlash > 0)
					return;
				const Vec2f character = getCharacter();
				const bool isThere = (fight.mMove >= Move::RESTS && fight.mMove < Move::PLAYS_DEAD && fight.mMove != Move::HOVERS);
				if (!isThere)
					return;
				if (fight.mMove == Move::CROWD)
				{
					// The others are only that: fast
					fight.mPosition = getInCrowd(0);
				}
				const Vec2f middle = getMiddle();
				const float wide = 14.0f * fight.mSize + 8.0f, high = 30.0f * fight.mSize + 8.0f;
				if (fight.mMove == Move::PUNCHES && !isAttacking())
				{
					// That fist arrives a good while before he does
					const float ahead = (character.x - middle.x) * (fight.mToRight ? 1.0f : -1.0f);
					if (ahead > 0.0f && ahead < 92.0f * fight.mSize && std::fabs(character.y - middle.y) < 24.0f * fight.mSize)
						hurt(fight.mPosition.x);
				}
				if (std::fabs(character.x - middle.x) > wide || std::fabs(character.y - middle.y) > high)
					return;
				if (fight.mMove == Move::TUNNELS || (fight.mMove == Move::BLINKS && !isBlinkShown()) || (fight.mMove == Move::ACTS && gLook.mIsSafe))
					return;
				const bool isDangerous = ((fight.mMove == Move::ACTS && gLook.mIsDangerous) || fight.mMove == Move::DASHES || fight.mMove == Move::SLAMS || fight.mMove == Move::TWIRLS || fight.mMove == Move::BLAZES || fight.mMove == Move::VORTEX || fight.mMove == Move::BURSTS || fight.mMove == Move::PINBALLS || fight.mMove == Move::LAPS || fight.mMove == Move::PUNCHES);
				if (isAttacking() && (!isDangerous || (!isInSpace() && character.y < middle.y - 8.0f * fight.mSize)))		// From above, there's always a way
					takeHit();
				else if (isDangerous || (fight.mMove != Move::BONKS && fight.mMove != Move::SITS && fight.mMove != Move::STAGGERS))
					hurt(fight.mPosition.x);
			}

			// Half as wide as it looks, more or less. The rest is only air
			float getRadius(const Thing& thing)
			{
				const Vec2i size = bossloot::getSize(thing.mPicture);
				// (With spikes, there's less of it that's only air)
				const bool isSpiky = (thing.mPicture == bossloot::SPIKE_BALL || thing.mPicture == bossloot::BIG_SPIKE_BALL || thing.mPicture == bossloot::SPINY_BALL);
				return ((size.x > 0) ? (float)std::min(size.x, size.y) * (isSpiky ? 0.47f : 0.42f) : 12.0f) * thing.mSize;
			}

			void updateFlight(Thing& thing)
			{
				const Vec2f character = getCharacter();
				const float radius = getRadius(thing);
				thing.mSpeed.y += thing.mGravity;
				if (thing.mHoming > 0.0f)
				{
					const float speed = std::sqrt(thing.mSpeed.x * thing.mSpeed.x + thing.mSpeed.y * thing.mSpeed.y);
					const Vec2f way = character - thing.mPosition;
					const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
					thing.mSpeed += way * (thing.mHoming / distance);
					const float now = std::max(std::sqrt(thing.mSpeed.x * thing.mSpeed.x + thing.mSpeed.y * thing.mSpeed.y), 0.1f);
					thing.mSpeed *= std::max(speed, 1.0f) / now;
					if (thing.mAge % 6 == 0)
						add(Thing::Kind::PUFF, thing.mPosition - thing.mSpeed * 3.0f, Vec2f());
				}
				if (thing.mTurnsBack && thing.mAge > 26)
				{
					// Into his hand again. Mostly
					const Vec2f way = getMiddle() - thing.mPosition;
					thing.mSpeed.x += clamp(way.x * 0.01f, -0.34f, 0.34f);
					thing.mSpeed.y += clamp(way.y * 0.01f, -0.18f, 0.18f);
					thing.mIsGone |= (thing.mAge > 50 && std::fabs(way.x) < 16.0f && std::fabs(way.y) < 34.0f);
				}
				if (thing.mGravity > 0.0f || thing.mBursts)
				{
					const float floor = getFloor(thing.mPosition.x);
					if (thing.mSpeed.y > 0.0f && thing.mPosition.y > floor - radius)
					{
						thing.mPosition.y = floor - radius;
						if (thing.mBounces > 0)
						{
							--thing.mBounces;
							thing.mSpeed.y *= -0.72f;
							playSound(0x5d);
						}
						else
						{
							thing.mIsGone = true;
							addPuffs(Vec2f(thing.mPosition.x, floor), 3);
							if (thing.mBursts)
							{
								addDanger(Thing::Kind::FIRE, bossloot::FIRE0, Vec2f(thing.mPosition.x, floor), Vec2f(), 0.8f);
								playSound(0x4e);
								gFight.mShake = std::max(gFight.mShake, 6);
							}
						}
					}
				}
				if (std::fabs(character.x - thing.mPosition.x) < radius + 7.0f && std::fabs(character.y - thing.mPosition.y) < radius + 13.0f)
				{
					if (isSmashing() && thing.mBreaks)
					{
						thing.mIsGone = true;
						bounceOff(thing.mPosition);
						playSound(0x5d);
						addPuffs(thing.mPosition, 4);
					}
					else
						hurt(thing.mPosition.x);
				}
				thing.mIsGone |= (thing.mAge > thing.mStays || thing.mPosition.y > getCamera().y + getScreenHeight() + 70.0f || thing.mPosition.y < getCamera().y - 400.0f);
			}

			const int STRIKE_COMES = 34, STRIKE_GOES = 56;

			void updateStrike(Thing& thing)
			{
				thing.mPosition.y = getFloor(thing.mPosition.x);
				if (thing.mAge == STRIKE_COMES)
				{
					playSound(0x79);
					gFight.mShake = std::max(gFight.mShake, 7);
					addPuffs(thing.mPosition, 3);
				}
				if (thing.mAge >= STRIKE_COMES && thing.mAge < STRIKE_GOES - 4 && std::fabs(getCharacter().x - thing.mPosition.x) < 15.0f)
					hurt(thing.mPosition.x);
				thing.mIsGone |= (thing.mAge > STRIKE_GOES);
			}

			void updateThings()
			{
				const Vec2f character = getCharacter();
				const Vec2f camera = getCamera();
				gThings.reserve(64);			// New ones may come while they're gone through
				const size_t numThings = gThings.size();
				for (size_t index = 0; index < numThings; ++index)
				{
					Thing& thing = gThings[index];
					++thing.mAge;
					thing.mPosition += thing.mSpeed;
					switch (thing.mKind)
					{
						case Thing::Kind::GARLIC:
						{
							thing.mSpeed.y += 0.17f;
							const float floor = getFloor(thing.mPosition.x);
							if (thing.mSpeed.y > 0.0f && thing.mPosition.y > floor - 5.0f)
							{
								// It bounces once. Fresh, that stuff
								if (thing.mAge > 1000)
									thing.mIsGone = true;
								thing.mPosition.y = floor - 5.0f;
								thing.mSpeed.y = -2.6f;
								thing.mAge = 2000;
							}
							if (std::fabs(character.x - thing.mPosition.x) < 13.0f && std::fabs(character.y - thing.mPosition.y) < 20.0f)
							{
								if (isSmashing())
									thing.mIsGone = true;
								else
									hurt(thing.mPosition.x);
							}
							break;
						}

						case Thing::Kind::WAVE:
							thing.mPosition.y = getFloor(thing.mPosition.x);
							if (std::fabs(character.x - thing.mPosition.x) < 14.0f && character.y > thing.mPosition.y - 32.0f && character.y < thing.mPosition.y + 6.0f)
								hurt(thing.mPosition.x);
							thing.mIsGone |= (thing.mAge > 100);
							break;

						case Thing::Kind::COIN:
						{
							thing.mSpeed.y += 0.2f;
							const float floor = getFloor(thing.mPosition.x);
							if (thing.mSpeed.y > 0.0f && thing.mPosition.y > floor - 6.0f)
							{
								thing.mPosition.y = floor - 6.0f;
								thing.mSpeed = Vec2f(thing.mSpeed.x * 0.7f, -thing.mSpeed.y * 0.6f);
							}
							if (thing.mAge > 18 && std::fabs(character.x - thing.mPosition.x) < 16.0f && std::fabs(character.y - thing.mPosition.y) < 24.0f)
							{
								changeRings(1);
								playSound(0x33);
								thing.mIsGone = true;
							}
							thing.mIsGone |= (thing.mAge > 330);
							break;
						}

						case Thing::Kind::FIRE:
							thing.mPosition.y = getFloor(thing.mPosition.x);
							if (thing.mAge > 8 && thing.mAge < 84 && std::fabs(character.x - thing.mPosition.x) < 12.0f && character.y > thing.mPosition.y - 34.0f && character.y < thing.mPosition.y + 4.0f && emu().readMemory8(0xffffb02b) != 0x10)
								hurt(thing.mPosition.x);
							thing.mIsGone |= (thing.mAge > 96);
							break;

						case Thing::Kind::FALLS:
						{
							// First there's only its shadow
							if (thing.mAge < 34)
							{
								thing.mPosition -= thing.mSpeed;
								break;
							}
							thing.mSpeed.y += 0.32f;
							if (std::fabs(character.x - thing.mPosition.x) < 9.0f + 9.0f * thing.mSize && std::fabs(character.y - thing.mPosition.y) < 30.0f)
								hurt(thing.mPosition.x);
							if (thing.mPosition.y > thing.mFloor - 10.0f)
							{
								addPuffs(Vec2f(thing.mPosition.x, thing.mFloor), 3);
								playSound(0x5d);
								gFight.mShake = std::max(gFight.mShake, 5);
								thing.mIsGone = true;
							}
							break;
						}

						case Thing::Kind::ROLLS:
						{
							const float radius = getRadius(thing);
							const float floor = getFloor(thing.mPosition.x) - radius;
							thing.mSpeed.y += 0.3f;
							thing.mSpeed.x += thing.mSpin;
							if (thing.mBursts && thing.mAge > 10)
							{
								float left = 0.0f, right = 0.0f;
								getArena(left, right);
								if (thing.mPosition.x < left - 14.0f || thing.mPosition.x > right + 14.0f)
								{
									thing.mIsGone = true;
									playSound(0x6e);
									addPuffs(thing.mPosition, 6);
									addStars(thing.mPosition, 5);
									gFight.mShake = std::max(gFight.mShake, 5);
								}
							}
							if (thing.mPosition.y > floor)
							{
								// They come rolling, and they aren't round enough
								if (thing.mSpeed.y > 2.0f)
									playSound(0x5d);
								thing.mPosition.y = floor;
								thing.mSpeed.y = (thing.mSpeed.y > 2.0f) ? -thing.mSpeed.y * 0.55f : 0.0f;
							}
							const Vec2f away = character - thing.mPosition;
							if (std::fabs(away.x) < radius + 7.0f && std::fabs(away.y) < radius + 13.0f)
							{
								if (isAttacking() && thing.mPicture == bossloot::LOG)
								{
									thing.mIsGone = true;
									bounceOff(thing.mPosition);
									playSound(0x5d);
									addPuffs(thing.mPosition, 4);
								}
								else
									hurt(thing.mPosition.x);
							}
							break;
						}

						case Thing::Kind::FLIES:
							updateFlight(thing);
							break;

						case Thing::Kind::STRIKES:
							updateStrike(thing);
							break;

						case Thing::Kind::PUFF:
							thing.mSpeed *= 0.92f;
							thing.mIsGone |= (thing.mAge > 24);
							break;

						case Thing::Kind::STAR:
							thing.mSpeed *= 0.95f;
							thing.mIsGone |= (thing.mAge > 28);
							break;
					}
					if (thing.mPosition.x < camera.x - 90.0f || thing.mPosition.x > camera.x + getScreenWidth() + 90.0f)
						thing.mIsGone = true;
				}
				gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mIsGone; }), gThings.end());
			}

			uint16 getZoneAct()
			{
				const uint16 zoneAct = emu().readMemory16(0xfffffe10);
				const uint16 shown = emu().readMemory16(0xffffee4e);
				const uint8 zone = (uint8)(zoneAct >> 8);
				return ((zone == 0x00 || zone == 0x05) && (shown >> 8) == zone && (shown & 0xff) <= 1) ? shown : zoneAct;
			}

			void chooseNext()
			{
				Fight& fight = gFight;
				faceThem();
				if (fight.mTakesOver && !fight.mHasThrown && fight.mHits <= 5)
				{
					fight.mHasThrown = true;
					enter(Move::LIFTS);
					fight.mLast = Move::LIFTS;
					return;
				}
				// What this boss was known for, over and over, and in between what he always does
				static const Move MOVES[6] = { Move::REVS, Move::LEAPS, Move::EATS, Move::CROWD, Move::TWIRLS, Move::WINDS_UP };
				int number = 0;
				while (number < Act::MOST_MOVES && gAct->mMoves[number].mMove != Move::GONE && gAct->mMoves[number].mMove != Move::BARGES_IN)
					++number;
				fight.mAct = fight.mTurn % std::max(number, 1);
				Move next = isGiant() ? Move::ACTS : gAct->mMoves[fight.mAct].mMove;
				if (fight.mTurn >= number && !gAct->mIsFinal && fight.mLast == Move::ACTS && roll() < 0.3f)
				{
					next = MOVES[dice(6)];
					if (fight.mHasGrown && next == Move::CROWD)
						next = Move::REVS;
				}
				else
					++fight.mTurn;
				if (FILE* f = fopen("sdmc:/3ds/sonic3air/savedata/wmove.txt", "r")) { int a = 0; fscanf(f, "%d", &a); fclose(f); fight.mAct = a; next = gAct->mMoves[a].mMove; fight.mHits = std::max(fight.mHits, 6); }	// WMOVE
				fight.mLast = next;
				const int mood = getMood();
				fight.mRounds = (next == Move::REVS) ? (1 + mood) : (next == Move::LEAPS) ? (1 + (mood + 1) / 2) : (next == Move::WINDS_UP) ? (2 + mood) : (next == Move::BLAZES) ? (2 + mood) : (next == Move::DIGS) ? (2 + mood) : 0;
				enter(next);
			}

			// Runs out of the picture at once if he has to; the floor carries him, or thin air does
			void moveOnFloor(float speed)
			{
				Fight& fight = gFight;
				fight.mPosition.x += speed;
				const float floor = getFloor(fight.mPosition.x);
				fight.mPosition.y += clamp(floor - fight.mPosition.y, -12.0f, 12.0f);
			}

			// The ones in the first acts have got a song of their own. In IceCap, that fight is in the second act's part of the zone
			bool isMiniBoss()
			{
				if (!gFight.mTakesOver || gAct->mIsFinal)
					return false;
				const uint16 zoneAct = getZoneAct();
				return ((zoneAct & 0xff) == 0 && (zoneAct >> 8) < 0x0a) || zoneAct == 0x0b00 || (zoneAct == 0x0501 && emu().readMemory16(0xffffb010) < 0x1000);
			}

			void updateIntro()
			{
				Fight& fight = gFight;
				const Vec2f camera = getCamera();
				const float width = getScreenWidth();
				if (fight.mMove == Move::BARGES_IN)
				{
					const Vec2f there = getBossPosition();
					Vec2f seen(clamp(there.x, camera.x + 60.0f, camera.x + width - 90.0f), clamp(there.y, camera.y + 50.0f, camera.y + getScreenHeight() - 50.0f));
					if (isInSpace())
						seen = camera + Vec2f(width * 0.62f, 118.0f);
					fight.mBossPull = (seen - there) * saturate((float)fight.mTicks / 50.0f);
				}
				const Vec2f boss = getBossPosition() + fight.mBossPull;
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				protect(90);

				// The clock waits, too. But a super form ends as soon as it's stopped, so then it's put back all the time instead
				if (!isSuper())
				{
					emu().writeMemory8(0xfffffe1e, 0);
				}
				else if (!fight.mHoldsClock)
				{
					fight.mHoldsClock = true;
					fight.mClock = emu().readMemory32(0xfffffe22);
					fight.mRingWait = emu().readMemory16(0xfffff670);
				}
				else
				{
					emu().writeMemory32(0xfffffe22, fight.mClock);
					emu().writeMemory16(0xfffff670, fight.mRingWait);
				}
				switch (fight.mMove)
				{
					case Move::BARGES_IN:
						// Right past it. He forgot to brake
						if (fight.mTicks == 1)
						{
							shout("HEEEEEY!! THAT'S MY PUNCHING BAG!!", 80);
							gearsounds::play(Sound::PRANK);
							fight.mToRight = true;
							fight.mPosition = Vec2f(camera.x - 200.0f, boss.y + 24.0f);
						}
						if (fight.mTicks < 24)
							fight.mPosition.x = camera.x - 200.0f;
						else if (fight.mTicks < 58)
							fight.mPosition.x += 24.0f;
						else
						{
							if (fight.mTicks == 58)
							{
								fight.mPosition.x = camera.x + width + 260.0f;
								fight.mToRight = false;
								shout("WHOOPS! MISSED!", 40);
							}
							fight.mPosition.x = std::max(fight.mPosition.x - ((fight.mTicks > 76) ? 26.0f : 0.0f), boss.x + 34.0f);
						}
						fight.mPosition.y = boss.y + 24.0f;
						if (fight.mTicks % 4 == 0)
							playSound(0x5f);
						if (fight.mTicks > 60 && fight.mPosition.x <= boss.x + 35.0f)
						{
							playSound(0x5d);
							enter(Move::BEATS_UP);
						}
						showBoss(true, fight.mBossPull);
						break;

					case Move::BEATS_UP:
					{
						// Every few frames, he's on another side of it
						const int step = fight.mTicks / 4;
						const float angle = (float)((step * 5) % 13) * 0.483f;
						fight.mPosition = boss + Vec2f(std::cos(angle) * 38.0f, std::sin(angle) * 26.0f + 24.0f);
						fight.mToRight = (fight.mPosition.x < boss.x);
						fight.mCombo = std::min(fight.mTicks * fight.mTicks / 9 + 1, 9999);
						if (fight.mTicks % 4 == 1)
						{
							playSound((step & 1) ? 0x5d : 0x6e);
							addStars(boss + Vec2f((roll() - 0.5f) * 40.0f, (roll() - 0.5f) * 30.0f), 3);
							addPuffs(boss + Vec2f((roll() - 0.5f) * 50.0f, (roll() - 0.5f) * 40.0f), 2);
						}
						static const char* const CRIES[8] = { "WA!", "WAWA!", "WAWAWA!", "WAWAWAWAWA!!", "AND THIS!", "AND THAT!", "AND ONE FOR MAMA!", "WAAAAWAWAWAWA!!" };
						if (fight.mTicks % 18 == 1)
							shout(CRIES[std::min(fight.mTicks / 18, 7)], 18);
						fight.mBossOffset = Vec2f((roll() - 0.5f) * 10.0f, (roll() - 0.5f) * 8.0f);
						showBoss(true, fight.mBossPull + fight.mBossOffset);
						if (fight.mTicks >= 144)
							enter(Move::THROWS_OUT);
						break;
					}

					case Move::THROWS_OUT:
						fight.mPosition = boss + Vec2f(-30.0f, 30.0f);
						fight.mToRight = true;
						if (fight.mTicks == 1)
							shout("WA... WA... WAAA...", 34);
						if (fight.mTicks < 36)
						{
							fight.mBossSpeed = Vec2f(1.5f, -6.0f);
							fight.mBossOffset = Vec2f();
						}
						else
						{
							if (fight.mTicks == 36)
							{
								shout("AND STAY OUT!!!", 60);
								playSound(0xb4);
								gearsounds::play(Sound::KICK);
								addStars(boss, 9);
								fight.mShake = 20;
							}
							fight.mBossSpeed.y -= 0.6f;
							fight.mBossOffset += fight.mBossSpeed;
							fight.mPosition.y -= std::sin(std::min((float)(fight.mTicks - 36) / 34.0f, 1.0f) * 3.1416f) * 26.0f;
						}
						showBoss(fight.mTicks < 80, fight.mBossPull + fight.mBossOffset);
						if (fight.mTicks >= 86)
							enter(Move::POSES);
						break;

					case Move::POSES:
					default:
						showBoss(false);
						if (fight.mTicks == 1)
						{
							faceThem();
							playSong(isMiniBoss() ? AudioOut::instance().prepareWawarioMiniBossMusic() : !gAct->mIsFinal ? AudioOut::instance().prepareWawarioBossMusic() : ((emu().readMemory16(0xfffffe10) >> 8) == 0x0c) ? AudioOut::instance().prepareWawarioDoomsdayMusic() : AudioOut::instance().prepareWawarioFinalMusic());
							shout(gAct->mBoast, 120);
						}
						moveOnFloor(0.0f);
						if (fight.mTicks >= 130)
						{
							emu().writeMemory8(0xfffffe1e, 1);
							enter(Move::RESTS);
						}
						break;
				}
			}

			void updateFight()
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const int mood = getMood();
				float left = 0.0f, right = 0.0f;
				getArena(left, right);
				const float haste = getHaste();
				switch (fight.mMove)
				{
					case Move::ACTS:
						// Only what he says about it is shown
						gLook = Look();
						fight.mIsMirrored = false;
						++fight.mPartTicks;
						if (isGiant())
							updateGiant();
						else
							gAct->mMoves[fight.mAct].mUpdate();
						if (fight.mMove == Move::ACTS && fight.mTicks > 1500)
							enter(Move::RESTS);
						break;

					case Move::RESTS:
						// Hops from one leg to the other, and never shuts up
						faceThem();
						moveOnFloor(clamp((character.x - fight.mPosition.x) * 0.01f, -0.7f, 0.7f));
						if (fight.mTicks > 56 - mood * 14)
							chooseNext();
						break;

					case Move::REVS:
						if (fight.mTicks == 1)
						{
							static const char* const LINES[4] = { "WAWA EXPRESS! ALL ABOARD!", "I HAVE NO BRAKES!!", "READY? I'M NOT!", "OUTTA THE WAY! OR DON'T!" };
							shoutAny(LINES, 50);
						}
						faceThem();
						moveOnFloor(0.0f);
						if (fight.mTicks % 5 == 0)
						{
							playSound(0x5f);
							addPuffs(fight.mPosition, 1);
						}
						if (fight.mTicks > 44 - mood * 6)
							enter(Move::DASHES);
						break;

					case Move::DASHES:
					{
						const float speed = std::min((float)fight.mTicks * 0.9f, 8.6f * haste);
						moveOnFloor(fight.mToRight ? speed : -speed);
						if (fight.mTicks % 6 == 0)
							addPuffs(fight.mPosition, 1);
						const bool atWall = fight.mToRight ? (fight.mPosition.x > right) : (fight.mPosition.x < left);
						if (!atWall)
							break;
						fight.mPosition.x = fight.mToRight ? right : left;
						playSound(0x5d);
						addStars(getMiddle(), 5);
						fight.mShake = 10;
						fight.mToRight = !fight.mToRight;
						if (--fight.mRounds > 0)
						{
							enter(Move::DASHES);
							break;
						}
						static const char* const LINES[4] = { "WHO PUT A WALL THERE?!", "OW! STUPID AIR!", "...ARE WE THERE YET?", "MY NOSE! IT'S EVEN BIGGER NOW!" };
						shoutAny(LINES, 70);
						enter(Move::BONKS);
						break;
					}

					case Move::BONKS:
						// Sees garlic flying around his head
						moveOnFloor(fight.mToRight ? std::max(3.0f - (float)fight.mTicks * 0.2f, 0.0f) : -std::max(3.0f - (float)fight.mTicks * 0.2f, 0.0f));
						if (fight.mTicks > 88 - mood * 16)
							enter(Move::RESTS);
						break;

					case Move::LEAPS:
						if (fight.mTicks == 1)
						{
							static const char* const LINES[4] = { "BUTT FROM ABOVE!!", "LOOK UP! NO, DON'T!", "WAWARIO AIRLINES!", "I BELIEVE I CAN FLY!" };
							shoutAny(LINES, 60);
							fight.mSpeed = Vec2f(0.0f, -5.0f);
						}
						if (fight.mTicks < 14)
						{
							moveOnFloor(0.0f);
							break;
						}
						if (fight.mTicks == 14)
							playSound(0x62);
						fight.mSpeed.y -= 1.1f;
						fight.mPosition.y += fight.mSpeed.y;
						if (fight.mPosition.y < getCamera().y - 60.0f)
							enter(Move::HOVERS);
						break;

					case Move::HOVERS:
						// Only his shadow is there, and it's after them
						fight.mPosition.y = getCamera().y - 80.0f;
						if (fight.mTicks < 58 - mood * 8)
							fight.mPosition.x += clamp((character.x - fight.mPosition.x) * 0.12f, -7.0f, 7.0f);
						fight.mPosition.x = clamp(fight.mPosition.x, left, right);
						if (fight.mTicks > 76 - mood * 8)
						{
							fight.mSpeed = Vec2f(0.0f, 12.0f);
							enter(Move::SLAMS);
						}
						break;

					case Move::SLAMS:
					{
						fight.mPosition.y += 13.0f;
						const float floor = getFloor(fight.mPosition.x);
						if (fight.mPosition.y < floor)
							break;
						fight.mPosition.y = floor;
						playSound(0xb4);
						playSound(0x5f);
						fight.mShake = 18;
						addPuffs(fight.mPosition, 6);
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(-3.2f * haste, 0.0f));
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(3.2f * haste, 0.0f));
						enter(Move::SITS);
						break;
					}

					case Move::SITS:
						moveOnFloor(0.0f);
						if (fight.mTicks == 12 && fight.mRounds <= 1)
						{
							static const char* const LINES[4] = { "COMFY! I LIVE HERE NOW!", "I THINK I BROKE IT! AND THE FLOOR!", "A LITTLE HELP HERE?", "NAP TIME! JUST A MINUTE..." };
							shoutAny(LINES, 60);
						}
						if (fight.mTicks > ((fight.mRounds > 1) ? 20 : 76 - mood * 10))
						{
							if (--fight.mRounds > 0)
								enter(Move::LEAPS);
							else
								enter(Move::RESTS);
						}
						break;

					case Move::EATS:
						faceThem();
						moveOnFloor(0.0f);
						if (fight.mTicks == 1)
						{
							static const char* const LINES[4] = { "SNACK TIME! 40 GARLICS!", "NOM NOM NOM NOM!", "OPEN WIDE! NO, ME!", "THIS ONE'S STILL ALIVE! NOM!" };
							shoutAny(LINES, 50);
						}
						if (fight.mTicks % 9 == 0)
							playSound(0x33);
						if (fight.mTicks > 52)
							enter(Move::SPITS);
						break;

					case Move::SPITS:
					{
						const int every = 13 - mood * 3;
						const int number = 4 + mood * 2;
						moveOnFloor(0.0f);
						if (fight.mTicks == 1)
							shout("PTOO! PTOO! PTOO!", 60);
						if (fight.mTicks % every == 1 && fight.mTicks / every < number)
						{
							playSound(0x4e);
							const float distance = character.x - fight.mPosition.x;
							const float time = 46.0f;
							const float aim = distance / time * (0.55f + 0.9f * roll());
							add(Thing::Kind::GARLIC, fight.mPosition + Vec2f(fight.mToRight ? 16.0f : -16.0f, -34.0f) * fight.mSize, Vec2f(clamp(aim, -6.0f, 6.0f), -3.6f - roll() * 1.2f));
						}
						if (fight.mTicks > every * number + 56)
							enter(Move::RESTS);
						break;
					}

					case Move::CROWD:
						if (fight.mTicks == 1)
						{
							shout("I'M SO FAST, THERE'S FIVE OF ME!", 100);
							gearsounds::play(Sound::PRANK);
						}
						if (fight.mTicks % 7 == 0)
							playSound(0x5f);
						{
							const Vec2f before = fight.mPosition;
							const Vec2f next = getInCrowd(0);
							fight.mPosition += Vec2f(clamp(next.x - before.x, -14.0f, 14.0f), clamp(next.y - before.y, -14.0f, 14.0f));
							fight.mToRight = (next.x > before.x);
						}
						if (fight.mTicks > 230)
						{
							shout("...OKAY, TOO MUCH CARDIO!", 70);
							enter(Move::BONKS);
						}
						break;

					case Move::TWIRLS:
					{
						if (fight.mTicks == 1)
						{
							static const char* const LINES[3] = { "I'M A BALLERINA! WAWAWA!", "SPINNING! ALWAYS SPINNING!", "ROUND AND ROUND THE WAWA GOES!" };
							shoutAny(LINES, 80);
						}
						const float wanted = clamp((character.x - fight.mPosition.x) * 0.08f, -4.6f, 4.6f) * haste;
						fight.mSpeed.x += clamp(wanted - fight.mSpeed.x, -0.17f, 0.17f);
						if (fight.mTicks < 20)
							fight.mSpeed.x = 0.0f;
						moveOnFloor(fight.mSpeed.x);
						fight.mPosition.x = clamp(fight.mPosition.x, left, right);
						if (fight.mTicks % 12 == 0)
							playSound(0x5f);
						if (fight.mTicks > 170 + mood * 30)
						{
							shout("BLEUGH... THE FLOOR IS SPINNING...", 80);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::BLAZES:
					{
						// So fast that the floor catches fire. It stays on for a while
						if (fight.mTicks == 1)
						{
							shout("HOT FEET! HOT FEET! HOT HOT HOT!", 60);
							faceThem();
						}
						if (fight.mTicks < 30)
						{
							moveOnFloor(0.0f);
							if (fight.mTicks % 4 == 0)
								addDanger(Thing::Kind::FIRE, bossloot::FIRE0, fight.mPosition + Vec2f((roll() - 0.5f) * 20.0f, 0.0f), Vec2f(), 0.5f);
							break;
						}
						const float speed = 9.5f * haste;
						const float before = fight.mPosition.x;
						moveOnFloor(fight.mToRight ? speed : -speed);
						// With a gap here and there, to stand in
						const int here = (int)(fight.mPosition.x / 26.0f), there = (int)(before / 26.0f);
						if (here != there && (here % 4) != (fight.mRounds & 3) && (here % 4) != ((fight.mRounds + 1) & 3))
						{
							addDanger(Thing::Kind::FIRE, bossloot::FIRE0, fight.mPosition, Vec2f(), 1.0f);
							playSound(0x4e);
						}
						if (fight.mToRight ? (fight.mPosition.x > right) : (fight.mPosition.x < left))
						{
							fight.mPosition.x = fight.mToRight ? right : left;
							fight.mToRight = !fight.mToRight;
							playSound(0x5d);
							fight.mShake = 6;
							if (--fight.mRounds > 0)
								fight.mTicks = 8;
							else
							{
								shout("WHO LEFT THE FLOOR ON?!", 70);
								enter(Move::BONKS);
							}
						}
						break;
					}

					case Move::BREATHES:
					{
						// Forty garlics and one chili
						moveOnFloor(0.0f);
						if (fight.mTicks == 1)
						{
							shout("GARLIC BREATH! WITH CHILI!!", 70);
							faceThem();
						}
						if (fight.mTicks < 46)
						{
							if (fight.mTicks % 11 == 0)
								playSound(0x33);
							break;
						}
						// Once, then he takes another breath, and blows wherever they are by then
						const int FIRST = 104 + mood * 16, PAUSE = 30, SECOND = 84;
						int blows = fight.mTicks - 46;
						if (blows >= FIRST && blows < FIRST + PAUSE)
						{
							if (blows == FIRST)
							{
								shout("AND NOW WITH EXTRA CHILI!", 50);
								faceThem();
							}
							if (blows % 9 == 0)
								playSound(0x33);
							break;
						}
						const bool isOver = (blows > FIRST + PAUSE + SECOND);
						if (blows >= FIRST)
							blows -= FIRST + PAUSE;
						if (blows % 6 == 0)
							playSound(0x4e);
						// From up high down to the floor, and up again, and he comes closer all the time
						const float way = fight.mToRight ? 1.0f : -1.0f;
						if (std::fabs(character.x - fight.mPosition.x) > 60.0f)
							moveOnFloor(way * (0.8f + 0.35f * (float)mood));
						const float angle = -0.95f + 1.27f * std::fabs(std::sin((float)blows * 0.030f));
						const Vec2f direction(std::cos(angle) * way, std::sin(angle));
						const Vec2f mouth = fight.mPosition + Vec2f(way * 22.0f, -34.0f) * fight.mSize;
						const float reach = std::min((float)blows * 7.0f, 155.0f + 12.0f * (float)mood);
						if (blows % 2 == 0)
							addDanger(Thing::Kind::PUFF, bossloot::FIRE0 + dice(3), mouth, direction * (11.0f + roll() * 2.5f), 0.9f + roll() * 0.5f);
						// Where it touches the floor, it goes on burning for a while
						if (direction.y > 0.12f && blows % 13 == 0)
						{
							const float far = 34.0f * fight.mSize / direction.y;
							const float x = mouth.x + direction.x * far;
							if (far < reach && x > left && x < right)
								addDanger(Thing::Kind::FIRE, bossloot::FIRE0, Vec2f(x, getFloor(x)), Vec2f(), 0.65f);
						}
						const Vec2f away = character - mouth;
						const float along = away.x * direction.x + away.y * direction.y;
						const float beside = std::fabs(away.x * direction.y - away.y * direction.x);
						if (along > 0.0f && along < reach && beside < 9.0f + along * 0.13f)
							hurt(fight.mPosition.x);
						if (isOver)
						{
							// What was left of the chili. Slow enough to jump over
							for (int k = 0; k <= std::min(mood, 2); ++k)
							{
								addDanger(Thing::Kind::FLIES, bossloot::FIREBALL, mouth, Vec2f(way * (3.4f + (float)k * 1.3f), 0.5f - (float)k * 0.9f), 1.3f);
								if (!gThings.empty() && gThings.back().mKind == Thing::Kind::FLIES)
									gThings.back().mPointsAhead = true;
							}
							shout("BUUUURP! 'SCUSE ME!", 60);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::VORTEX:
					{
						if (fight.mTicks == 1)
							shout("SPIN CYCLE! WAWAWAWAWAWA!!", 80);
						const float middle = (left + right) * 0.5f;
						moveOnFloor(clamp(middle - fight.mPosition.x, -5.0f, 5.0f));
						fight.mPosition.y -= std::min((float)fight.mTicks * 0.4f, 16.0f);
						if (fight.mTicks % 9 == 0)
						{
							playSound(0x5f);
							// The whole room comes along
							const float side = (roll() < 0.5f) ? left : right;
							add(Thing::Kind::PUFF, Vec2f(side, fight.mPosition.y - roll() * 70.0f), Vec2f((side < middle) ? 9.0f : -9.0f, 0.0f));
						}
						if (fight.mTicks > 30 && emu().readMemory8(0xffffb005) == 0x02)
						{
							// Whoever runs away from it, gets away from it. Just about
							const int pull = ((character.x < fight.mPosition.x) ? 1 : -1) * (8 + mood);
							const uint32 speed = isOnGround() ? 0xffffb01c : 0xffffb018;
							emu().writeMemory16(speed, (uint16)((int16)emu().readMemory16(speed) + pull));
						}
						if (fight.mTicks % (34 - mood * 6) == 0 && fight.mTicks > 40)
							addDanger(Thing::Kind::GARLIC, 0, getMiddle(), Vec2f((roll() - 0.5f) * 9.0f, -3.5f - roll() * 2.0f), 1.0f);
						if (fight.mTicks > 210 + mood * 20)
						{
							shout("I CAN SEE MY OWN BACK...", 80);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::DIGS:
						if (fight.mTicks == 1)
						{
							static const char* const LINES[3] = { "DOWN I GO! HEAD FIRST!", "WAWARIO THE MOLE!", "I DROPPED MY WALLET DOWN THERE!" };
							shoutAny(LINES, 50);
							fight.mTarget = fight.mPosition;
						}
						fight.mPosition.y = fight.mTarget.y - std::sin(std::min((float)fight.mTicks / 22.0f, 1.0f) * 3.1416f) * 40.0f;
						if (fight.mTicks > 22)
						{
							playSound(0x5d);
							addPuffs(fight.mPosition, 6);
							fight.mShake = 8;
							enter(Move::TUNNELS);
						}
						break;

					case Move::TUNNELS:
					{
						// A little heap of dirt runs after them, faster than most people run
						if (fight.mTicks < 48 - mood * 6)
							fight.mPosition.x += clamp((character.x - fight.mPosition.x) * 0.14f, -8.5f, 8.5f);
						fight.mPosition.x = clamp(fight.mPosition.x, left, right);
						fight.mPosition.y = getFloor(fight.mPosition.x);
						if (fight.mTicks % 5 == 0)
						{
							addPuffs(fight.mPosition, 1);
							playSound(0x5f);
						}
						if (fight.mTicks > 66 - mood * 6)
						{
							fight.mSpeed = Vec2f(0.0f, -11.5f);
							playSound(0xb4);
							fight.mShake = 14;
							addPuffs(fight.mPosition, 6);
							for (int k = 0; k < 2 + mood; ++k)
							{
								addDanger(Thing::Kind::FALLS, gAct->mFalling, Vec2f(clamp(fight.mPosition.x + (roll() - 0.5f) * 260.0f, left, right), getCamera().y - 20.0f), Vec2f(0.0f, 1.0f), 0.8f);
								gThings.back().mFloor = getFloor(gThings.back().mPosition.x);
							}
							enter(Move::BURSTS);
						}
						break;
					}

					case Move::BURSTS:
						fight.mSpeed.y += 0.42f;
						fight.mPosition += fight.mSpeed;
						if (fight.mSpeed.y > 0.0f && fight.mPosition.y >= getFloor(fight.mPosition.x))
						{
							fight.mPosition.y = getFloor(fight.mPosition.x);
							if (--fight.mRounds > 0)
							{
								addPuffs(fight.mPosition, 5);
								enter(Move::TUNNELS);
								break;
							}
							playSound(0x5d);
							shout("I HAVE DIRT IN MY EVERYTHING!", 70);
							enter(Move::BONKS);
						}
						break;

					case Move::PINBALLS:
					{
						if (fight.mTicks == 1)
						{
							shout("MULTIBALL!!! IT'S ME!!!", 70);
							fight.mSpeed = Vec2f(((character.x < fight.mPosition.x) ? -1.0f : 1.0f) * 5.6f * haste, -6.2f * haste);
						}
						if (fight.mTicks < 24)
						{
							moveOnFloor(0.0f);
							break;
						}
						fight.mPosition += fight.mSpeed;
						const float top = getCamera().y + 62.0f;
						const float floor = getFloor(fight.mPosition.x);
						bool bounced = false;
						if ((fight.mPosition.x < left && fight.mSpeed.x < 0.0f) || (fight.mPosition.x > right && fight.mSpeed.x > 0.0f))
						{
							fight.mSpeed.x = -fight.mSpeed.x;
							bounced = true;
						}
						if ((fight.mPosition.y < top && fight.mSpeed.y < 0.0f) || (fight.mPosition.y > floor && fight.mSpeed.y > 0.0f))
						{
							fight.mPosition.y = clamp(fight.mPosition.y, std::min(top, floor), floor);
							fight.mSpeed.y = -fight.mSpeed.y;
							bounced = true;
						}
						if (bounced)
						{
							playSound(0xaa);
							addStars(getMiddle(), 3);
							fight.mCombo += 1000;
						}
						if (fight.mTicks > 230 + mood * 30 && fight.mPosition.y > floor - 14.0f)
						{
							shout("NEW HIGHSCORE! ...I FEEL SICK...", 90);
							fight.mPosition.y = floor;
							enter(Move::BONKS);
						}
						break;
					}

					case Move::LAPS:
					{
						// Nobody told him that he can't
						if (fight.mTicks == 1)
						{
							shout("WALLS? FLOORS? ALL THE SAME TO ME!", 80);
							faceThem();
							fight.mSide = 0;
							fight.mRounds = 2 + mood;
						}
						if (fight.mTicks < 26)
						{
							moveOnFloor(0.0f);
							break;
						}
						const float speed = 8.2f * haste;
						const float way = fight.mToRight ? 1.0f : -1.0f;
						const float top = getCamera().y + 34.0f;
						const float far = fight.mToRight ? right : left, near = fight.mToRight ? left : right;
						switch (fight.mSide)
						{
							case 0:
								moveOnFloor(speed * way);
								if ((far - fight.mPosition.x) * way < 0.0f)
									fight.mSide = 1;
								break;
							case 1:
								fight.mPosition = Vec2f(far, fight.mPosition.y - speed);
								if (fight.mPosition.y < top)
									fight.mSide = 2;
								break;
							case 2:
								fight.mPosition = Vec2f(fight.mPosition.x - speed * way, top);
								if ((fight.mTicks % (13 - mood * 2)) == 0)
								{
									addDanger(Thing::Kind::FALLS, (roll() < 0.6f) ? gAct->mFalling : (uint8)props::THROWN_GARLIC, fight.mPosition, Vec2f(0.0f, 1.0f), 0.75f);
									gThings.back().mFloor = getFloor(fight.mPosition.x);
									gThings.back().mAge = 24;
								}
								if ((fight.mPosition.x - near) * way < 0.0f)
									fight.mSide = 3;
								break;
							default:
								fight.mPosition = Vec2f(near, fight.mPosition.y + speed);
								if (fight.mPosition.y > getFloor(near))
								{
									fight.mPosition.y = getFloor(near);
									fight.mSide = 0;
									playSound(0x5d);
									if (--fight.mRounds <= 0)
									{
										shout("...WHICH WAY IS DOWN?", 80);
										enter(Move::BONKS);
									}
								}
								break;
						}
						if (fight.mTicks % 8 == 0)
							playSound(0x5f);
						break;
					}

					case Move::QUAKES:
					{
						moveOnFloor(0.0f);
						const int beat = 26 - mood * 5;
						const int number = 5 + mood * 2;
						if (fight.mTicks == 1)
						{
							faceThem();
							shout("FLOOR! TAKE THIS! AND THIS! AND THIS!", 80);
						}
						if (fight.mTicks % beat == beat - 6 && fight.mTicks / beat < number)
						{
							playSound(0xb4);
							fight.mShake = 12;
							addPuffs(fight.mPosition + Vec2f(fight.mToRight ? 26.0f : -26.0f, 0.0f), 4);
							// Every other one is meant for them
							const bool aims = ((fight.mTicks / beat) & 1) != 0;
							const float x = aims ? character.x : (left + roll() * (right - left));
							addDanger(Thing::Kind::FALLS, gAct->mFalling, Vec2f(clamp(x, left, right), getCamera().y - 20.0f), Vec2f(0.0f, 2.0f), 1.0f);
							gThings.back().mFloor = getFloor(gThings.back().mPosition.x);
							if (fight.mTicks / beat == number - 1)
								add(Thing::Kind::WAVE, fight.mPosition, Vec2f((fight.mToRight ? 3.6f : -3.6f) * haste, 0.0f));
						}
						if (fight.mTicks > beat * number + 10)
						{
							shout("MY HANDS! THE FLOOR WON!", 70);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::WINDS_UP:
						faceThem();
						moveOnFloor(fight.mTicks < 12 ? (fight.mToRight ? -2.0f : 2.0f) : 0.0f);
						if (fight.mTicks == 1)
						{
							static const char* const LINES[5] = { "THIS IS MY SMALL FIST!", "SAY HELLO TO MY HAND!", "KNOCK KNOCK!", "WAWA...", "I CALL THIS ONE BRENDA!" };
							shoutAny(LINES, 40);
							gearsounds::play(Sound::AIM);
						}
						if (fight.mTicks > ((fight.mAge & 1) ? 34 : 30) - mood * 4)
						{
							playSound(0xb4);
							shout("PAAAAWNCH!!!", 30);
							enter(Move::PUNCHES);
						}
						break;

					case Move::PUNCHES:
					{
						// It pulls him along, right through the picture
						const float speed = std::max(15.0f - (float)fight.mTicks * 0.25f, 9.0f) * haste;
						moveOnFloor(fight.mToRight ? speed : -speed);
						addPuffs(fight.mPosition, (fight.mTicks & 1));
						if (fight.mToRight ? (fight.mPosition.x > right) : (fight.mPosition.x < left))
						{
							fight.mPosition.x = fight.mToRight ? right : left;
							playSound(0x5d);
							addStars(getMiddle(), 5);
							fight.mShake = 16;
							if (--fight.mRounds > 0)
							{
								fight.mToRight = !fight.mToRight;
								enter(Move::WINDS_UP);
								break;
							}
							shout("MY HAND'S STUCK IN THE AIR AGAIN!", 80);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::BOWLS:
					{
						// From the side of the picture, one after the other. The last ball is always himself
						const int beat = 44 - mood * 7;
						const int number = 3 + mood;
						const bool fromLeft = (fight.mTarget.x < 0.0f);
						if (fight.mTicks == 1)
						{
							fight.mTarget.x = (character.x > (left + right) * 0.5f) ? -1.0f : 1.0f;
							shout("STRIIIIKE! WAIT, I HAVEN'T THROWN YET!", 80);
						}
						moveOnFloor(clamp((fromLeft ? left : right) - fight.mPosition.x, -8.0f, 8.0f));
						fight.mToRight = fromLeft;
						if (fight.mTicks > 30 && fight.mTicks % beat == 0 && fight.mTicks / beat <= number)
						{
							playSound(0x5f);
							const bool isHigh = ((fight.mTicks / beat) & 1) == 0;		// Under this one, or over that one
							const float size = (gAct->mRolling == bossloot::SPIKE_BALL) ? 0.7f : (gAct->mRolling == bossloot::SNOW) ? 1.6f : 1.0f;
							addDanger(Thing::Kind::ROLLS, gAct->mRolling, fight.mPosition + Vec2f(fromLeft ? 24.0f : -24.0f, -44.0f), Vec2f((fromLeft ? 1.0f : -1.0f) * (4.2f + 0.5f * (float)mood + roll()), isHigh ? -5.4f : 0.0f), size);
						}
						if (fight.mTicks > beat * number + 40)
						{
							shout("AND NOW... THE BIG ONE!!", 50);
							fight.mRounds = 1;
							enter(Move::DASHES);
						}
						break;
					}

					case Move::BLINKS:
					{
						// Here! No, here! Behind you! Hello!
						const int number = 5 + mood * 2;
						const int step = fight.mTicks / 34;
						if (fight.mTicks % 34 == 1)
						{
							static const char* const LINES[5] = { "HERE!", "NO, HERE!", "BEHIND YOU!", "HELLO!", "PEEKABOO!" };
							shout(LINES[step % 5], 28);
							const float angle = (float)((step * 3) % 5) * 0.785f;		// Around them, in no order
							Vec2f next = character + Vec2f(-std::cos(angle) * 86.0f, 0.0f);
							if (next.x < left || next.x > right)
								next.x = character.x * 2.0f - next.x;
							next.x = clamp(next.x, left, right);
							next.y = getFloor(next.x) - ((step & 1) ? std::sin(angle) * 70.0f : 0.0f);
							addPuffs(fight.mPosition, 3);
							fight.mPosition = next;
							playSound(0x73);
						}
						faceThem();
						if (fight.mTicks % 34 == 26)
						{
							playSound(0x4e);
							Vec2f aim = character - getMiddle();
							const float distance = std::max(std::sqrt(aim.x * aim.x + aim.y * aim.y), 1.0f);
							add(Thing::Kind::GARLIC, getMiddle(), Vec2f(aim.x / distance * 4.6f * haste, aim.y / distance * 4.6f * haste - 1.4f));
						}
						if (step >= number)
						{
							fight.mPosition.y = getFloor(fight.mPosition.x);
							shout("...WHERE AM I?", 60);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::ORBITS:
					{
						if (fight.mTicks == 1)
							shout("JUGGLING! LOOK, NO HANDS!", 80);
						faceThem();
						moveOnFloor(clamp((character.x - fight.mPosition.x) * 0.03f, -1.9f, 1.9f) * haste);
						if (fight.mTicks > 24 && fight.mTicks < 236)
						{
							for (int k = 0; k < 5; ++k)
							{
								const Vec2f thing = getInOrbit(k);
								if (std::fabs(character.x - thing.x) < 15.0f && std::fabs(character.y - thing.y) < 22.0f)
									hurt(thing.x);
							}
						}
						if (fight.mTicks > 250)
						{
							shout("AND THEY ALL FELL ON MY FOOT.", 70);
							playSound(0x5d);
							enter(Move::BONKS);
						}
						break;
					}

					case Move::STAGGERS:
						fight.mSpeed.y += 0.35f;
						fight.mPosition += fight.mSpeed;
						fight.mPosition.x = clamp(fight.mPosition.x, left, right);
						if (fight.mSpeed.y > 0.0f && fight.mPosition.y >= getFloor(fight.mPosition.x))
						{
							fight.mPosition.y = getFloor(fight.mPosition.x);
							fight.mLast = Move::STAGGERS;
							enter(Move::RESTS);
							fight.mTicks = 20;
						}
						break;

					case Move::LIFTS:
					{
						// It was up there somewhere
						if (fight.mTicks == 1)
							shout("LOOK WHAT I FOUND! IT'S STILL WARM!", 90);
						moveOnFloor(clamp(((character.x > (left + right) * 0.5f) ? left + 40.0f : right - 40.0f) - fight.mPosition.x, -6.0f, 6.0f));
						faceThem();
						const Vec2f boss = getBossPosition();
						const Vec2f above = fight.mPosition + Vec2f(0.0f, -84.0f * fight.mSize) - boss;
						const float falls = saturate((float)(fight.mTicks - 20) / 34.0f);
						fight.mBossOffset = above + Vec2f(0.0f, -240.0f * (1.0f - falls * falls));
						if (fight.mTicks == 54)
						{
							playSound(0x5f);
							fight.mShake = 8;
						}
						showBoss(fight.mTicks > 20, fight.mBossOffset);
						if (fight.mTicks > 96)
						{
							shout("CATCH!!", 50);
							playSound(0x5d);
							const float distance = character.x - fight.mPosition.x;
							fight.mBossSpeed = Vec2f(clamp(distance / 40.0f, -6.5f, 6.5f), -4.0f);
							if (std::fabs(fight.mBossSpeed.x) < 3.0f)
								fight.mBossSpeed.x = (distance < 0.0f) ? -3.0f : 3.0f;
							enter(Move::THROWS);
						}
						break;
					}

					case Move::THROWS:
					{
						moveOnFloor(0.0f);
						fight.mBossSpeed.y += 0.22f;
						fight.mBossOffset += fight.mBossSpeed;
						const Vec2f machine = getBossPosition() + fight.mBossOffset;
						if (fight.mBossSpeed.y > 0.0f && machine.y > getFloor(machine.x) - 26.0f)
						{
							fight.mBossSpeed.y = -4.4f;
							playSound(0x5d);
							addPuffs(machine + Vec2f(0.0f, 24.0f), 3);
							fight.mShake = 8;
						}
						if (fight.mFlash == 0 && std::fabs(character.x - machine.x) < 30.0f && std::fabs(character.y - machine.y) < 34.0f)
							hurt(machine.x);
						const bool isGone = (machine.x < getCamera().x - 90.0f || machine.x > getCamera().x + getScreenWidth() + 90.0f);
						showBoss(!isGone, fight.mBossOffset);
						if (isGone && fight.mTicks > 70)
							enter(Move::RESTS);
						break;
					}

					case Move::PLAYS_DEAD:
						// Not a very good actor
						moveOnFloor(0.0f);
						if (fight.mTicks == 2)
							playSound(0x5f);
						if (fight.mTicks == 130)
							shout("...IS IT WORKING? DO I GET A MEDAL?", 70);
						if (fight.mTicks == 204)
						{
							shout((gForm != nullptr) ? "JUST KIDDING! AND NOW... DESSERT!!" : "JUST KIDDING! TIME FOR... BIG GARLIC!!", 90);
							gearsounds::play(Sound::ARRIVED);
							enter(Move::GROWS);
						}
						break;

					case Move::GROWS:
					{
						moveOnFloor(0.0f);
						fight.mHasGrown = true;
						if (gForm != nullptr)
						{
							updateGrowing();
							break;
						}
						static const float STEPS[8] = { 0.0f, 0.3f, 0.0f, 0.6f, 0.3f, 0.85f, 0.6f, 1.0f };
						const float wanted = (gAct->mFinale == Act::Finale::POCKET) ? 0.5f : (gAct->mFinale == Act::Finale::GOLDEN) ? 1.15f : gAct->mIsFinal ? 2.4f : 1.6f;
						fight.mSize = 1.0f + (wanted - 1.0f) * STEPS[std::min(fight.mTicks / 9, 7)];
						if (fight.mTicks % 9 == 0 && fight.mTicks <= 63)
							playSound(0xb9);
						if (fight.mTicks == 80)
						{
							shout((gAct->mFinale == Act::Finale::POCKET) ? "BIG? WHY AM I SMALL?! ...WHATEVER! SMALL IS FAST!" : (gAct->mFinale == Act::Finale::GOLDEN) ? "SUPER! WAWARIO! IT'S JUST PAINT!" : gAct->mIsFinal ? "GIGA! WAWARIO! CAN'T SEE MY FEET!!" : "MEGA! WAWARIO! TIIIIIME!!!", 80);
							playSound(0xb4);
							fight.mShake = 24;
						}
						if (fight.mTicks > 130)
							enter(Move::RESTS);
						break;
					}

					default:
						break;
				}
			}

			// He threw it up into the sky, so it was only a question of time. They meet halfway, and come down together
			const int CLANGS = 186, LANDS = 262, SLAPS = 338, EXPLODES = 386;
			void smokeFrom(const Vec2f& boss, int number)
			{
				for (int k = 0; k < number; ++k)
					add(Thing::Kind::PUFF, boss + Vec2f((roll() - 0.5f) * 56.0f, (roll() - 0.5f) * 30.0f), Vec2f((roll() - 0.5f) * 1.5f, -1.5f - roll() * 2.0f));
			}
			void updateLanding()
			{
				Fight& fight = gFight;
				const Vec2f camera = getCamera();
				const Vec2f there = getBossPosition();
				const float seat = isInSpace() ? 20.0f : 4.0f;			// How deep he sits on it
				if (fight.mTicks == CLANGS)
				{
					// Only the noise
					shout("CLANG!! ...WAIT. YOU'RE STILL UP HERE?!", 76);
					playSound(0xb4);
					playSound(0x5d);
					fight.mShake = 14;
					fight.mSpeed = Vec2f();
					for (int k = 0; k < 8; ++k)
						add(Thing::Kind::STAR, Vec2f(there.x + (roll() - 0.5f) * 90.0f, camera.y + 8.0f), Vec2f((roll() - 0.5f) * 7.0f, 1.0f + roll() * 3.0f));
				}
				const float high = std::min(there.y - camera.y + 90.0f, 230.0f);
				if (fight.mTicks < LANDS)
				{
					// First its shadow, then all of it
					const float way = saturate((float)(fight.mTicks - CLANGS - 34) / (float)(LANDS - CLANGS - 34));
					fight.mBossOffset = Vec2f(std::sin((float)fight.mTicks * 0.5f) * 3.0f * way, -high * (1.0f - way * way));
					showBoss(way > 0.0f, fight.mBossOffset);
					if (way == 0.0f && !isInSpace())
					{
						const float size = (float)(fight.mTicks - CLANGS) * 0.8f;
						drawGlow(Vec2f(there.x - size * 0.5f, getFloor(there.x) - 2.0f), Vec2f(size, 4.0f), Color(0.0f, 0.0f, 0.0f, 0.5f), 0);
					}
					if (way > 0.0f && fight.mTicks % 3 == 0)
						smokeFrom(there + fight.mBossOffset, 2);
					if (fight.mTicks == CLANGS + 40)
						gearsounds::play(Sound::AIM);
					fight.mPosition = there + fight.mBossOffset + Vec2f(0.0f, -seat);
				}
				else if (fight.mTicks < EXPLODES)
				{
					const int since = fight.mTicks - LANDS;
					if (since == 0)
					{
						playSound(0x5f);
						fight.mShake = 22;
						addPuffs(Vec2f(there.x, getFloor(there.x)), 10);
						addStars(there, 6);
						shout("...HA! NICE LANDING!", 44);
					}
					if (since == 46)
						shout("GOOD ROBOT! SEE? STILL WORKS!", 60);
					// It hops once, and he pats it. Harder and harder
					const float hop = (since < 24) ? std::sin((float)since / 24.0f * 3.1416f) * 12.0f : 0.0f;
					const bool pats = (since >= 46 && since < SLAPS - LANDS && since % 10 < 5);
					if (since >= 46 && since < SLAPS - LANDS && since % 10 == 0)
					{
						playSound(0x5d);
						addStars(there + Vec2f(0.0f, -14.0f), 2);
					}
					if (fight.mTicks == SLAPS)
					{
						playSound(0x6e);
						shout("...WHY IS IT BEEPING?", 48);
					}
					const bool beeps = (fight.mTicks >= SLAPS);
					if (beeps && (fight.mTicks - SLAPS) % std::max(12 - (fight.mTicks - SLAPS) / 5, 4) == 0)
					{
						gearsounds::play(Sound::BLIP);
						addStars(there + Vec2f((roll() - 0.5f) * 40.0f, (roll() - 0.5f) * 24.0f), 2);
					}
					const float shiver = beeps ? (float)((fight.mTicks / 2) & 1) * 4.0f - 2.0f : 0.0f;
					fight.mBossOffset = Vec2f(shiver, -hop + (pats ? 2.0f : 0.0f));
					showBoss(true, fight.mBossOffset);
					fight.mPosition = there + fight.mBossOffset + Vec2f(0.0f, -seat - (pats ? 0.0f : 2.0f));
					if (fight.mTicks % (beeps ? 3 : 9) == 0)
						smokeFrom(there, beeps ? 2 : 1);
				}
				else
				{
					fight.mSpeed = Vec2f(fight.mToRight ? 4.2f : -4.2f, -9.0f);
					playSound(0xb4);
					addStars(there, 14);
					addPuffs(there, 10);
					fight.mShake = 26;
					finishBoss();
					enter(Move::CRASHES);
				}
			}

			void updateEnding()
			{
				Fight& fight = gFight;
				const Vec2f camera = getCamera();
				const float width = getScreenWidth();
				protect(60);
				if (fight.mMove == Move::PINBALL)
				{
					// From one side of the picture to the other
					fight.mSize = std::max(fight.mSize - 0.05f, 1.0f);
					if (fight.mTicks < 150)
					{
						fight.mPosition += fight.mSpeed;
						const bool atSide = (fight.mPosition.x < camera.x + 16.0f && fight.mSpeed.x < 0.0f) || (fight.mPosition.x > camera.x + width - 16.0f && fight.mSpeed.x > 0.0f);
						const bool atTop = (fight.mPosition.y < camera.y + 50.0f && fight.mSpeed.y < 0.0f) || (fight.mPosition.y > camera.y + getScreenHeight() - 6.0f && fight.mSpeed.y > 0.0f);
						if (atSide)
							fight.mSpeed.x = -fight.mSpeed.x;
						if (atTop)
							fight.mSpeed.y = -fight.mSpeed.y;
						if (atSide || atTop)
						{
							static const char* const OUCHES[6] = { "OW!", "MY BACK!", "MY FRONT!", "MY HAT!", "MY OTHER BACK!", "WHO KEEPS PUTTING WALLS HERE?!" };
							shout(OUCHES[std::min(fight.mRounds, 5)], 40);
							++fight.mRounds;
							playSound(0xaa);
							addStars(getMiddle(), 5);
						}
						if (!fight.mTakesOver && fight.mTicks > 120)
							enter(Move::CRASHES);
					}
					else if (fight.mTicks < CLANGS)
					{
						// Through the roof. And who's still up there, since he threw it out?
						if (fight.mTicks == 150)
							fight.mSpeed = Vec2f((getBossPosition().x - fight.mPosition.x) / 20.0f, -13.0f);
						fight.mPosition += fight.mSpeed;
						fight.mSpeed.y = std::min(fight.mSpeed.y, -9.0f);
						if (fight.mPosition.y < camera.y - 60.0f)
							fight.mSpeed = Vec2f(0.0f, 0.0f);
					}
					else
						updateLanding();
				}
				else
				{
					// Up, up, and a little star where he was
					if (fight.mTicks == 1)
					{
						shout("I'LL BE BACK! WITH MORE GARLIIIIC!!", 110);
						fight.mSpeed = Vec2f((fight.mSpeed.x > 0.0f) ? 4.2f : -4.2f, -6.0f);
						fight.mWasSafe = 2;
					}
					fight.mSpeed.y -= 0.06f;
					fight.mPosition += fight.mSpeed;
					fight.mSize = std::max(fight.mSize - 0.012f, 0.15f);
					if (fight.mTicks == 74)
					{
						add(Thing::Kind::STAR, Vec2f(clamp(fight.mPosition.x, camera.x + 30.0f, camera.x + width - 30.0f), camera.y + 34.0f), Vec2f());
						gearsounds::play(Sound::SQUEAK);
					}
					if (fight.mTicks > 120)
						enter(Move::GONE);
				}
			}

			uint8 getPicture(int& outTurn)		// Some look the same from both sides
			{
				const Fight& fight = gFight;
				static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
				static const props::Prop SPIN[4] = { props::WAWARIO_SPIN0, props::WAWARIO_SPIN1, props::WAWARIO_SPIN2, props::WAWARIO_SPIN3 };
				outTurn = 1;
				const int ticks = fight.mTicks;
				switch (fight.mMove)
				{
					case Move::BARGES_IN:
					case Move::DASHES:
						return ((ticks / 2) & 1) ? props::WAWARIO_RAM0 : props::WAWARIO_RAM1;
					case Move::BLAZES:
						return (ticks < 30) ? STEPS[ticks & 3] : ((ticks / 2) & 1) ? props::WAWARIO_RAM0 : props::WAWARIO_RAM1;
					case Move::CROWD:
					case Move::LAPS:
						return STEPS[(ticks / 2) & 3];
					case Move::BREATHES:
						return (ticks < 46) ? (((ticks / 6) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_GRAB1) : props::WAWARIO_BREATH;
					case Move::VORTEX:
						outTurn = 0;
						return SPIN[ticks & 3];
					case Move::DIGS:
					case Move::BURSTS:
						return props::WAWARIO_ROCKET;
					case Move::PINBALLS:
						return props::WAWARIO_CURL;
					case Move::QUAKES:
					{
						const int beat = 26 - getMood() * 5;
						return (ticks % beat < beat - 8) ? props::WAWARIO_SLAM0 : props::WAWARIO_SLAM1;
					}
					case Move::WINDS_UP:
						return props::WAWARIO_HAY0;
					case Move::PUNCHES:
						return props::WAWARIO_HAY1;
					case Move::BOWLS:
						return ((ticks % (44 - getMood() * 7)) < 12) ? props::WAWARIO_SLAM1 : props::WAWARIO_CARRY0;
					case Move::BLINKS:
						return ((ticks % 34) < 24) ? props::WAWARIO_POINT : props::WAWARIO_BREATH;
					case Move::ORBITS:
						outTurn = 0;
						return ((ticks / 10) & 1) ? props::WAWARIO_FLEX : props::WAWARIO_LAUGH1;
					case Move::STAGGERS:
						return props::WAWARIO_OUCH;
					case Move::REVS:
						return STEPS[ticks & 3];
					case Move::BEATS_UP:
					{
						static const props::Prop FISTS[8] = { props::WAWARIO_PUNCH1, props::WAWARIO_BOOT1, props::WAWARIO_HAY1, props::WAWARIO_UPPER1, props::WAWARIO_SLAM1, props::WAWARIO_RAM1, props::WAWARIO_PUNCH1, props::WAWARIO_BREATH };
						return FISTS[(ticks / 4) % 8];
					}
					case Move::THROWS_OUT:
						return (ticks < 36) ? props::WAWARIO_HAY0 : (ticks < 60) ? props::WAWARIO_HAY1 : props::WAWARIO_FLEX;
					case Move::POSES:
						outTurn = 0;
						return (ticks < 40) ? props::WAWARIO_CROSS : (ticks < 84) ? props::WAWARIO_FLEX : ((ticks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					case Move::RESTS:
						if (fight.mIsMidAir)
							return ((ticks / 4) & 1) ? props::WAWARIO_FLAP0 : props::WAWARIO_FLAP1;		// That's how birds do it
						return ((ticks / 8) & 1) ? props::WAWARIO_DISCO0 : props::WAWARIO_DISCO1;
					case Move::LEAPS:
						return (ticks < 14) ? props::WAWARIO_CURL : props::WAWARIO_ROCKET;
					case Move::SLAMS:
						return props::WAWARIO_STOMP;
					case Move::SITS:
						outTurn = 0;
						return ((ticks / 9) & 1) ? props::WAWARIO_SIT0 : props::WAWARIO_SIT1;
					case Move::EATS:
						return ((ticks / 5) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_GRAB1;
					case Move::SPITS:
						return ((ticks / 5) % 3) ? props::WAWARIO_BREATH : props::WAWARIO_INHALE;
					case Move::TWIRLS:
						outTurn = 0;
						return SPIN[(ticks / 2) & 3];
					case Move::BONKS:
						outTurn = 0;
						return SPIN[(ticks / 11) & 3];
					case Move::LIFTS:
						return (ticks < 40) ? props::WAWARIO_POINT : props::WAWARIO_CARRY0;
					case Move::THROWS:
						return (ticks < 30) ? props::WAWARIO_SLAM1 : ((ticks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					case Move::PLAYS_DEAD:
						return props::WAWARIO_DROP;
					case Move::GROWS:
						return (gForm != nullptr) ? ((ticks < 62) ? props::WAWARIO_INHALE : (ticks < 104) ? (((ticks / 5) & 1) ? props::WAWARIO_BELLY0 : props::WAWARIO_OUCH) : props::WAWARIO_FLEX) : (ticks < 80) ? props::WAWARIO_INHALE : props::WAWARIO_FLEX;
					case Move::PINBALL:
						if (fight.mTakesOver && ticks >= CLANGS)
						{
							outTurn = 0;
							return (ticks < LANDS) ? (((ticks / 5) & 1) ? props::WAWARIO_FLAP0 : props::WAWARIO_FLAP1) : (ticks < LANDS + 46) ? props::WAWARIO_LAUGH1 : (ticks < SLAPS) ? (((ticks - LANDS) % 10 < 5) ? props::WAWARIO_SIT1 : props::WAWARIO_SIT0) : (ticks < SLAPS + 26) ? props::WAWARIO_SIT0 : props::WAWARIO_OUCH;
						}
						return ((ticks / 14) & 1) ? props::WAWARIO_OUCH : props::WAWARIO_CURL;
					case Move::CRASHES:
						return ((ticks / 14) & 1) ? props::WAWARIO_OUCH : props::WAWARIO_CURL;
					default:
						outTurn = 0;
						return SPIN[(ticks / 2) & 3];
				}
			}

			void drawHim(const Vec2f& position, uint8 picture, bool flip, float size, const Color& color, uint16 queue, float angle = 0.0f, bool upsideDown = false)
			{
				const Vec2f camera = getCamera();
				RenderParts::instance().getSpriteManager().drawCustomSprite(wawarioprank::getPicture(picture), Vec2i(roundToInt(position.x - camera.x), roundToInt(position.y - camera.y)), 0, 0x40 | (flip ? 0x01 : 0x00) | (upsideDown ? 0x02 : 0x00), queue, color, angle, Vec2f(size, size));
			}

			void drawPicture(uint8 picture, const Vec2f& position, float angle, float size, const Color& color, uint16 queue, bool flip = false)
			{
				if (picture < bossloot::FIRST)
				{
					drawHim(position, picture, flip, size, color, queue, angle);
					return;
				}
				const uint64 key = bossloot::getPicture(picture);
				if (key == 0)
					return;
				const Vec2f camera = getCamera();
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(roundToInt(position.x - camera.x), roundToInt(position.y - camera.y)), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, Vec2f(size, size));
			}

			// Something that stands on the floor, or falls down on it
			void drawColumn(uint8 picture, const Vec2f& bottom, float size, const Color& color, uint16 queue)
			{
				const float height = std::max((float)bossloot::getSize(picture).y, 8.0f) * size;
				const float top = getCamera().y - 8.0f;
				for (float y = bottom.y - height * 0.5f; y + height * 0.5f > top; y -= height)
					drawPicture(picture, Vec2f(bottom.x, y), 0.0f, size, color, queue);
			}

			void drawProps(bool inFront)
			{
				for (const Prop& prop : gProps)
				{
					if (prop.mIsInFront == inFront)
						drawPicture(prop.mPicture, prop.mPosition, prop.mAngle, prop.mSize, prop.mColor, inFront ? 0x9e28 : 0x9e25, prop.mIsFlipped);
				}
			}

			void drawThings()
			{
				for (const Thing& thing : gThings)
				{
					const float x = thing.mPosition.x, y = thing.mPosition.y;
					switch (thing.mKind)
					{
						case Thing::Kind::GARLIC:
							drawPicture(props::THROWN_GARLIC, thing.mPosition, (float)thing.mAge * 0.21f, 1.0f, Color::WHITE, 0x9e29);
							break;

						case Thing::Kind::FIRE:
						{
							const float size = thing.mSize * std::min((float)thing.mAge / 6.0f, 1.0f) * saturate((float)(96 - thing.mAge) / 12.0f);
							const uint8 picture = bossloot::FIRE0 + (thing.mAge / 4 + std::abs(roundToInt(x))) % 3;
							drawPicture(picture, Vec2f(x, y - (float)bossloot::getSize(picture).y * 0.5f * size), 0.0f, std::max(size, 0.1f), Color::WHITE, 0x9e27);
							break;
						}

						case Thing::Kind::FALLS:
						{
							const float size = 4.0f + std::min((float)thing.mAge * 0.3f, 12.0f) * thing.mSize;
							drawBar(x - size, thing.mFloor - 2.0f, size * 2.0f, 3.0f, Color(0.0f, 0.0f, 0.0f, 0.45f), 0x9e20);
							const bool turns = (thing.mPicture != bossloot::CRYSTAL && thing.mPicture != bossloot::FIRE0 && thing.mPicture != bossloot::BOMB);
							if (thing.mAge >= 34 || thing.mPosition.y > getCamera().y)
								drawPicture((thing.mPicture == props::THROWN_COIN0 && (thing.mAge / 5) % 2) ? (uint8)props::THROWN_COIN1 : thing.mPicture, thing.mPosition, turns ? (float)thing.mAge * 0.1f : 0.0f, thing.mSize, Color::WHITE, 0x9e29);
							break;
						}

						case Thing::Kind::ROLLS:
							drawPicture(thing.mPicture, thing.mPosition, x / std::max(getRadius(thing), 4.0f), thing.mSize, Color::WHITE, 0x9e29);
							break;

						case Thing::Kind::FLIES:
						{
							const float angle = thing.mPointsAhead ? std::atan2(thing.mSpeed.y, thing.mSpeed.x) : (float)thing.mAge * thing.mSpin;
							const uint8 picture = (thing.mPicture == props::THROWN_COIN0 && ((thing.mAge / 4) & 1)) ? (uint8)props::THROWN_COIN1 : thing.mPicture;
							drawPicture(picture, thing.mPosition, angle, thing.mSize, Color::WHITE, 0x9e29);
							break;
						}

						case Thing::Kind::STRIKES:
						{
							if (thing.mAge < 0)
								break;
							if (thing.mAge < STRIKE_COMES)
							{
								// Here, in a moment
								const float size = 4.0f + (float)thing.mAge * 0.35f;
								if ((thing.mAge / 3) & 1)
								{
									drawBar(x - size, y - 3.0f, size * 2.0f, 4.0f, Color(1.0f, 0.95f, 0.4f, 0.8f), 0x9e20);
									drawBar(x - 1.0f, getCamera().y, 2.0f, y - getCamera().y, Color(1.0f, 1.0f, 0.6f, 0.35f), 0x9e20);
								}
								break;
							}
							const uint8 picture = (thing.mPicture == bossloot::BOLT0) ? (uint8)(bossloot::BOLT0 + ((thing.mAge / 2) & 1)) : thing.mPicture;
							drawColumn(picture, thing.mPosition, 1.0f, Color::WHITE, 0x9e29);
							break;
						}

						case Thing::Kind::WAVE:
							for (int k = 0; k < 5; ++k)
							{
								const float high = (22.0f - std::fabs((float)k - 2.0f) * 7.0f) * (0.75f + 0.25f * std::sin((float)thing.mAge * 0.9f + (float)k));
								drawBar(x - 12.0f + (float)k * 5.0f, y - high, 5.0f, high, (k == 2) ? Color(1.0f, 0.97f, 0.75f) : Color(1.0f, 0.75f, 0.25f), 0x9e27);
							}
							break;

						case Thing::Kind::COIN:
						{
							if (thing.mAge > 260 && ((thing.mAge / 3) & 1))
								break;
							drawPicture(((thing.mAge / 5) & 1) ? props::THROWN_COIN1 : props::THROWN_COIN0, thing.mPosition, 0.0f, 1.0f, Color::WHITE, 0x9e29);
							break;
						}

						case Thing::Kind::PUFF:
						{
							const float share = (float)thing.mAge / 24.0f;
							if (thing.mPicture != 0)
							{
								// Not a puff, a flame. They get bigger on their way
								drawPicture(thing.mPicture, thing.mPosition, std::atan2(thing.mSpeed.y, thing.mSpeed.x) + 1.5708f, thing.mSize * (0.5f + share), Color(1.0f, 1.0f, 1.0f, 1.0f - share * share), 0x9e29);
								break;
							}
							const float size = 5.0f + share * 9.0f;
							const Color color(0.93f, 0.90f, 0.84f, 0.85f * (1.0f - share));
							drawBar(x - size * 0.5f, y - size * 0.36f, size, size * 0.72f, color, 0x9e31);
							drawBar(x - size * 0.36f, y - size * 0.5f, size * 0.72f, size, color, 0x9e31);
							break;
						}

						case Thing::Kind::STAR:
						{
							const float size = std::max(7.0f - (float)thing.mAge * 0.22f, 1.0f);
							drawBar(x - size, y, size * 2.0f + 1.0f, 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
							drawBar(x, y - size, 1.0f, size * 2.0f + 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
							drawBar(x - 1.0f, y - 1.0f, 3.0f, 3.0f, Color(1.0f, 1.0f, 0.9f), 0x9e32);
							break;
						}
					}
				}
			}
		}


		using namespace inside;


		uint16 getShownAct()  { return getZoneAct(); }

		uint32 getBossKind()
		{
			const uint32 boss = findBoss();
			return (boss == 0) ? 0 : (uint32)(1 + (((size_t)&findAct(getZoneAct(), emu().readMemory32(boss))) >> 3));
		}

		bool isBossThere()  { return emu().readMemory16(0xfffffe10) != 0x0800 && findBoss() != 0; }		// Sandopolis' guardian only sinks

		void start(bool takesOver)
		{
			stop();
			gFight = Fight();
			gThings.clear();
			gLineTicks = 0;
			gFight.mTakesOver = takesOver;
			const uint32 boss = takesOver ? findBoss() : 0;
			if (takesOver && boss == 0)
				return;
			gFight.mIsRunning = true;
			gAct = &findAct(takesOver ? getZoneAct() : 0xffff, takesOver ? emu().readMemory32(boss) : 0);
			gForm = findForm(takesOver ? getZoneAct() : 0xffff, takesOver ? emu().readMemory32(boss) : 0);
			if (!takesOver) if (FILE* f = fopen("sdmc:/3ds/sonic3air/savedata/wact.txt", "r")) { int z = 0, c = 0; fscanf(f, "%d %d", &z, &c); fclose(f); gAct = &findAct((uint16)z, (uint32)c); gForm = findForm((uint16)z, (uint32)c); }	// WACT
			gFight.mCamera = getCamera();
			gFight.mStoodAt = getCharacter().y + 19.0f;
			const uint16 zoneAct = emu().readMemory16(0xfffffe10);
			gFight.mIsMidAir = (zoneAct == 0x0201 && !isOnGround()) || (zoneAct >> 8) == 0x0c;
			if (takesOver)
			{
				freeze(boss);
				if (gAct->mZoneAct == 0x1700 && gAct->mLast == 0)
				{
					const uint16 cameraX = emu().readMemory16(0xffffee80);
					emu().writeMemory16(0xffffee14, cameraX);
					emu().writeMemory16(0xffffee16, cameraX);
				}
				playSong(AudioOut::instance().prepareWawarioMusic());
				enter(Move::BARGES_IN);
			}
			else
			{
				float left = 0.0f, right = 0.0f;
				getArena(left, right);
				gFight.mPosition = Vec2f((left + right) * 0.5f + 60.0f, 0.0f);
				gFight.mPosition.y = getFloor(gFight.mPosition.x);
				enter(Move::POSES);
			}
		}

		bool isRunning()  { return gFight.mIsRunning; }
		bool isBeaten()   { return gFight.mIsRunning && gFight.mMove >= Move::PINBALL; }
		bool isMoreToCome()  { return (gAct != nullptr && gAct->mZoneAct == 0x1700 && gAct->mLast == 0); }

		bool update()
		{
			Fight& fight = gFight;
			if (!fight.mIsRunning)
				return false;
			static bool gWasPaused = false;
			if (isPaused())
			{
				gWasPaused = true;
				return true;
			}
			if (gWasPaused)
			{
				// Whatever it was, it plays the act's own song when it's done
				gWasPaused = false;
				if (gSong != 0 && fight.mMove != Move::CRASHES)
					playSong(gSong);
			}
			if (!isAlive())
			{
				// He'd have liked to go on
				if (emu().readMemory8(0xffffb005) == 0x06 && fight.mWasSafe == 0)
				{
					fight.mWasSafe = -1;
					shout("WHAT? ALREADY? I WAS JUST WARMING UP!", 160);
				}
				gLineTicks = std::max(gLineTicks - 1, 0);
				showBoss(false);
				return true;
			}
			if (gSong != 0 && fight.mMove != Move::CRASHES)
			{
				musiclock::keepSong(gSong);

				// A mod's own screens can stop all sounds, or start the act's song again behind his back
				static int gSilent = 0;
				gSilent = AudioOut::instance().isPlayingSfxId(gSong) ? 0 : gSilent + 1;
				if (gSilent > 45)
				{
					gSilent = 0;
					RMX_LOG_INFO("Wawario: starts his song again");
					playSong(gSong);
				}
			}

			const uint16 zoneAct = emu().readMemory16(0xfffffe10);
			if (gIsFrozen && zoneAct == 0x1700 && gAct->mLast != 0 && fight.mMove > Move::POSES)
			{
				// The machine pulled the picture along. Somebody still has to, once he's done with it
				const uint32 speed = std::min<uint32>(emu().readMemory32(0xfffffa84) + 0x1000, 0x40000);
				emu().writeMemory32(0xfffffa84, speed);
				const uint32 position = emu().readMemory32(0xffffee78) + speed;
				emu().writeMemory32(0xffffee78, position);
				emu().writeMemory16(0xffffee80, (uint16)(position >> 16));
				emu().writeMemory16(0xffffee14, (uint16)(position >> 16));
				emu().writeMemory16(0xffffee16, (uint16)(position >> 16));
			}
			if (gIsFrozen && zoneAct == 0x1600)
			{
				// The lava calms down, and flows by slowly from now on. Not while everybody has to watch him, though
				emu().writeMemory8(0xffffeedb, 0);
				emu().writeMemory16(0xfffffa84, (fight.mMove > Move::POSES) ? 0xc0 : 0);
			}
			if (gIsFrozen && (zoneAct >> 8) == 0x0c)
			{
				// Once in a while, all of space jumps back a bit
				const uint16 back = emu().readMemory16(0xfffffaae);
				if (back != 0)
				{
					for (Part& part : gParts)
					{
						const uint16 x = (uint16)(((part.mBytes[0x10] << 8) | part.mBytes[0x11]) - back);
						part.mBytes[0x10] = (uint8)(x >> 8);
						part.mBytes[0x11] = (uint8)x;
					}
				}
			}

			// Where the picture keeps moving, he goes along
			const Vec2f camera = getCamera();
			if (zoneAct == 0x0701 || zoneAct == 0x1700 || fight.mIsMidAir)
			{
				const Vec2f difference = camera - fight.mCamera;
				if (std::fabs(difference.x) < 40.0f && std::fabs(difference.y) < 40.0f)
				{
					fight.mPosition += difference;
					for (Thing& thing : gThings)
						thing.mPosition += difference;
				}
				else if (std::fabs(difference.x) > 200.0f)
				{
					fight.mPosition.x += difference.x;		// It starts over
				}
			}
			fight.mCamera = camera;

			// What's below their feet
			const Vec2f character = getCharacter();
			if (fight.mIsMidAir)
			{
				if (fight.mTicks == 0 || fight.mMove == Move::REVS || fight.mMove == Move::RESTS)
					fight.mStoodAt += clamp(character.y + 19.0f - fight.mStoodAt, -2.5f, 2.5f);
				fight.mInAir = isOnGround() ? 0 : 200;
			}
			else if (zoneAct == 0x1600)
			{
				fight.mStoodAt = LAVA_LEVEL;
			}
			else if (zoneAct == 0x1700 && gAct->mLast != 0)
			{
				fight.mStoodAt = RAMP_LEVEL;
			}
			else if (isOnGround())
			{
				fight.mStoodAt = character.y + 19.0f;
				fight.mInAir = 0;
			}
			else if (++fight.mInAir > 420)
			{
				fight.mIsMidAir = true;			// Whatever it is they're doing, it isn't standing
			}
			if (fight.mIsMidAir && fight.mInAir == 0)
				fight.mIsMidAir = false;

			++fight.mAge;
			++fight.mTicks;
			fight.mFlash = (fight.mFlash > 0 && fight.mFlash < 64) ? fight.mFlash + 1 : 0;
			fight.mShake = std::max(fight.mShake - 1, 0);
			gLineTicks = std::max(gLineTicks - 1, 0);

			// Nobody takes a break here
			fight.mRefuses = std::max(fight.mRefuses - 1, 0);
			ControlsIn& controls = ControlsIn::instance();
			if (controls.getGamepad(0).isPressed(ControlsIn::Button::START) && fight.mMove < Move::CRASHES)
			{
				controls.removeInputFlags(0, (uint16)ControlsIn::Button::START);
				if (fight.mRefuses == 0)
				{
					static const char* const LINES[4] = { "NO PAUSE! BOSSES DON'T PAUSE!", "PAUSE? IN MY FIGHT?!", "I ATE THAT BUTTON!", "HEY! EYES ON ME!" };
					fight.mRefuses = 80;
					gearsounds::play(Sound::REFUSED);
					shoutAny(LINES, 80);
				}
			}

			gProps.clear();
			gBars.clear();
			gHasTwin = false;
			for (int k = 5; k > 0; --k)
				fight.mTrail[k] = fight.mTrail[k - 1];
			fight.mTrail[0] = fight.mPosition;
			if (fight.mMove <= Move::POSES)
				updateIntro();
			else if (fight.mMove < Move::PINBALL)
			{
				updateFight();
				updateForm();
			}
			else
				updateEnding();
			if (gIsFrozen && fight.mMove > Move::POSES && fight.mMove < Move::PINBALL && fight.mMove != Move::LIFTS && fight.mMove != Move::THROWS)
				showBoss(false);
			if (fight.mShake > 0 && emu().readMemory16(0xffffeecc) == 0)
				emu().writeMemory16(0xffffeecc, (uint16)std::min(fight.mShake, 0x14));
			updateTouch();
			updateThings();
			if (fight.mMove == Move::GONE)
			{
				fight.mIsRunning = false;
				gThings.clear();
				return false;
			}
			return true;
		}

		void draw()
		{
			const Fight& fight = gFight;
			if (!fight.mIsRunning || !isAlive() || isPaused())
				return;
			drawThings();
			for (const Bar& bar : gBars)
				drawBar(bar.mLeft, bar.mTop, bar.mWidth, bar.mHeight, bar.mColor, bar.mQueue);
			drawProps(false);
			drawProps(true);
			int canTurn = 1;
			uint8 picture = getPicture(canTurn);
			const bool acts = (fight.mMove == Move::ACTS);
			if (acts)
			{
				if (gLook.mIsHidden || gLook.mPicture == 0)
					return;
				picture = gLook.mPicture;
				canTurn = gLook.mTurns ? 1 : 0;
			}
			static props::Smoother gSmoother;
			picture = (uint8)gSmoother.update((props::Prop)picture);
			const bool flip = (canTurn != 0 && !fight.mToRight);
			Vec2f position = fight.mPosition;
			if (fight.mMove == Move::HOVERS)
			{
				// Bigger and bigger
				const float floor = getFloor(position.x);
				const float size = (8.0f + std::min((float)fight.mTicks * 0.45f, 26.0f)) * fight.mSize;
				drawBar(position.x - size, floor - 2.0f, size * 2.0f, 4.0f, Color(0.0f, 0.0f, 0.0f, 0.55f), 0x9e20);
				drawBar(position.x - size * 0.7f, floor - 4.0f, size * 1.4f, 8.0f, Color(0.0f, 0.0f, 0.0f, 0.35f), 0x9e20);
				return;
			}
			if (fight.mMove == Move::TUNNELS)
			{
				// Only the dirt above him
				const float floor = getFloor(position.x);
				for (int k = 0; k < 5; ++k)
				{
					const float high = (9.0f - std::fabs((float)k - 2.0f) * 3.0f) * (0.8f + 0.2f * std::sin((float)fight.mTicks * 0.9f + (float)k * 2.0f));
					drawBar(position.x - 15.0f + (float)k * 6.0f, floor - high, 6.0f, high + 2.0f, (k & 1) ? Color(0.42f, 0.27f, 0.14f) : Color(0.55f, 0.37f, 0.20f), 0x9e27);
				}
				return;
			}
			if (fight.mMove == Move::BLINKS && !isBlinkShown())
				return;
			if (fight.mMove == Move::ORBITS)
			{
				for (int k = 0; k < 5; ++k)
					drawPicture(gAct->mFalling, getInOrbit(k), (float)fight.mTicks * 0.1f, 0.8f, Color::WHITE, 0x9e29);
			}
			if (fight.mMove == Move::WINDS_UP || fight.mMove == Move::BREATHES)
				position.x += (float)((fight.mTicks / 2) & 1) * 2.0f;
			if (fight.mMove == Move::SITS)
				position.y += 4.0f;
			if (fight.mMove == Move::RESTS)
				position.y -= std::fabs(std::sin((float)fight.mAge * 0.16f)) * 5.0f * fight.mSize;
			if (fight.mMove == Move::POSES && fight.mTicks < 40)
				position.y += 0.0f;
			if (fight.mMove == Move::EATS || fight.mMove == Move::GROWS)
				position.x += (float)((fight.mTicks / 2) & 1) * 2.0f;

			const bool blinks = (fight.mFlash > 0 && (fight.mFlash / 3) % 2 == 0);
			float angle = acts ? gLook.mAngle : 0.0f;
			switch (fight.mMove)
			{
				case Move::PINBALL:		if (fight.mTakesOver && fight.mTicks >= CLANGS)  break;		// He sits. Mostly
				case Move::CRASHES:
				case Move::PINBALLS:	angle = (float)fight.mTicks * 0.4f * (fight.mSpeed.x < 0.0f ? -1.0f : 1.0f);  break;
				case Move::DIGS:		angle = saturate((float)(fight.mTicks - 6) / 8.0f) * 3.1416f;  break;
				case Move::BURSTS:		angle = saturate((fight.mSpeed.y + 1.0f) / 5.0f) * 3.1416f;  break;
				case Move::LAPS:		angle = (float)fight.mSide * -1.5708f * (fight.mToRight ? 1.0f : -1.0f);  break;
				default:  break;
			}
			// Around his middle, although he's held by his feet
			if (angle != 0.0f && fight.mMove != Move::LAPS)
			{
				const Vec2f arm(0.0f, 32.0f * fight.mSize);
				const Vec2f turned(-std::sin(angle) * arm.y, std::cos(angle) * arm.y);
				position += turned - arm;
			}
			const bool isFast = ((acts && gLook.mHasTrail) || fight.mMove == Move::BARGES_IN || fight.mMove == Move::DASHES || fight.mMove == Move::BEATS_UP || fight.mMove == Move::PINBALL || fight.mMove == Move::SLAMS || fight.mMove == Move::TWIRLS || (fight.mMove == Move::BLAZES && fight.mTicks >= 30) || fight.mMove == Move::PINBALLS || fight.mMove == Move::LAPS || fight.mMove == Move::PUNCHES || fight.mMove == Move::BURSTS || fight.mMove == Move::VORTEX);
			if (isFast)
			{
				for (int k = 5; k > 0; k -= 2)
				{
					if (fight.mAge > k)
						drawHim(fight.mTrail[k] + (position - fight.mPosition), picture, flip, fight.mSize, Color(1.0f, 0.9f, 0.5f, 0.44f - (float)k * 0.06f), 0x9e24, angle, fight.mIsMirrored);
				}
			}
			if (fight.mMove == Move::CROWD)
			{
				for (int k = 1; k < CROWD_SIZE; ++k)
				{
					const Vec2f other = getInCrowd(k);
					drawHim(other, picture, ((fight.mTicks / 40 + k) & 1) != 0, fight.mSize, Color(1.0f, 1.0f, 1.0f, std::min((float)fight.mTicks / 30.0f, 1.0f) * 0.62f), 0x9e24);
				}
			}
			const bool isGolden = (fight.mHasGrown && gForm == nullptr && gAct->mFinale == Act::Finale::GOLDEN);
			const Color color = blinks ? Color(1.0f, 0.45f, 0.4f) : acts && gLook.mColor != Color::WHITE ? gLook.mColor : (gForm != nullptr && fight.mHasGrown && (fight.mMove != Move::GROWS || fight.mTicks > 104)) ? gForm->getTint() : isGolden ? (((fight.mAge / 5) & 1) ? Color(1.0f, 0.95f, 0.35f) : Color(1.0f, 0.78f, 0.15f)) : (fight.mHasGrown && fight.mMove >= Move::RESTS && ((fight.mAge / 4) & 3) == 0) ? Color(1.0f, 0.85f, 0.35f) : Color::WHITE;
			if (fight.mTicks <= fight.mBlurUntil && picture >= props::WAWARIO_WHIRL0 && picture <= props::WAWARIO_WHIRL2)
			{
				for (int k = 0; k < 4; ++k)
				{
					const uint8 other = (uint8)(props::WAWARIO_WHIRL0 + (picture - props::WAWARIO_WHIRL0 + 1 + k / 2) % 3);
					drawHim(position, other, (k & 1) != 0, fight.mSize, Color(1.0f, 1.0f, 1.0f, 0.5f - (float)k * 0.07f), 0x9e24, angle);
				}
			}
			if (gHasTwin)
				drawHim(gTwin + (position - fight.mPosition), picture, !flip, fight.mSize, Color(color.r, color.g, color.b, 0.78f), 0x9e24, -angle, fight.mIsMirrored);
			drawHim(position, picture, flip, fight.mSize, color, 0x9e26, angle, fight.mIsMirrored);

			if (fight.mMove == Move::BONKS)
			{
				// Little garlics around his head
				for (int k = 0; k < 4; ++k)
				{
					const float turn = (float)fight.mTicks * 0.13f + (float)k * 1.5708f;
					const float x = position.x + std::cos(turn) * 20.0f * fight.mSize, y = position.y - 52.0f * fight.mSize + std::sin(turn) * 5.0f;
					drawBar(x - 2.0f, y - 2.0f, 5.0f, 5.0f, Color(0.95f, 0.92f, 0.86f), 0x9e30);
					drawBar(x, y - 4.0f, 1.0f, 2.0f, Color(0.48f, 0.68f, 0.24f), 0x9e30);
				}
			}
		}

		void render(Drawer& drawer, int width, int height)
		{
			const Fight& fight = gFight;
			if (!fight.mIsRunning || isPaused())
				return;
			const int top = (height - VideoOut::instance().getScreenHeight()) / 2;
			const auto printLoud = [&](const std::string& text, int x, int y, const Color& color, int alignment)
			{
				Font& font = global::mOxyfontRegular;
				const Recti rect(x - 150, y, 300, 14);
				for (int k = 0; k < 4; ++k)
					drawer.printText(font, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), text, alignment, Color(0.25f, 0.05f, 0.0f, color.a));
				drawer.printText(font, rect, text, alignment, color);
			};

			if (fight.mMove == Move::BEATS_UP)
			{
				const Vec2f camera = getCamera();
				const Vec2f boss = getBossPosition() + fight.mBossPull;
				const int x = clamp(roundToInt(boss.x - camera.x) + 76, 60, width - 60);
				printLoud(String(0, "%d HITS!", fight.mCombo).toStdString(), x, std::max(top + roundToInt(boss.y - camera.y) - 30 + ((fight.mTicks / 2) & 1) * 2, 50), Color(1.0f, 0.5f, 0.2f), 5);
			}
			if (fight.mMove == Move::POSES)
			{
				// Everybody gets one of these. His is bigger
				const float shown = saturate((float)fight.mTicks / 10.0f) * saturate((float)(130 - fight.mTicks) / 12.0f);
				const int y = height / 2 - 58;		// Over what he shouts
				drawer.drawRect(Recti(0, y - roundToInt(17.0f * shown) + 17, width, roundToInt(34.0f * shown)), Color(0.42f, 0.10f, 0.52f, 0.85f * shown));
				drawer.drawRect(Recti(0, y - roundToInt(17.0f * shown) + 17, width, 2), Color(1.0f, 0.85f, 0.2f, shown));
				drawer.drawRect(Recti(0, y + roundToInt(17.0f * shown) + 15, width, 2), Color(1.0f, 0.85f, 0.2f, shown));
				const int slide = roundToInt((1.0f - saturate((float)fight.mTicks / 14.0f)) * (float)width);
				printLoud("WAWARIO", width / 2 - slide, y + 4, Color(1.0f, 0.9f, 0.2f, shown), 5);
				drawer.printText(global::mOxyfontTiny, Recti(width / 2 - 150 + slide, y + 20, 300, 10), gAct->mTitle, 5, Color(1.0f, 1.0f, 1.0f, shown));
			}
			if (fight.mMove >= Move::POSES && fight.mMove < Move::CRASHES)
			{
				const int right = width - 8;
				const int y = top + 8;
				const int barWidth = MOST_HITS * 13 + 1;
				const char* name = !fight.mHasGrown ? "WAWARIO" : (gForm != nullptr) ? gForm->mName : (gAct->mFinale == Act::Finale::POCKET) ? "POCKET WAWARIO" : (gAct->mFinale == Act::Finale::GOLDEN) ? "SUPER WAWARIO" : gAct->mIsFinal ? "GIGA WAWARIO" : "MEGA WAWARIO";
				drawer.drawRect(Recti(right - barWidth - 10, y, barWidth + 10, 25), Color(0.0f, 0.0f, 0.0f, 0.55f));
				drawer.drawRect(Recti(right - barWidth - 10, y, barWidth + 10, 1), Color(0.8f, 0.4f, 1.0f, 0.9f));
				drawer.printText(global::mOxyfontTiny, Recti(right - 5, y + 2, 0, 10), name, 3, Color(1.0f, 0.9f, 0.3f));
				const bool pretends = (fight.mMove == Move::PLAYS_DEAD);		// The bar plays along
				for (int k = 0; k < MOST_HITS; ++k)
				{
					const Recti rect(right - 5 - barWidth + k * 13, y + 14, 14, 7);
					const bool left = (k < fight.mHits) && !pretends;
					const bool justLost = (k == fight.mHits && fight.mFlash > 0 && (fight.mFlash / 3) % 2 == 0);
					drawer.drawRect(rect, Color(0.1f, 0.05f, 0.08f));
					drawer.drawRect(Recti(rect.x + 1, rect.y + 1, 12, 5), justLost ? Color::WHITE : !left ? Color(0.25f, 0.2f, 0.25f) : fight.mHasGrown ? Color(1.0f, 0.35f, 0.2f) : Color(0.72f, 0.35f, 0.95f));
					if (left)
						drawer.drawRect(Recti(rect.x + 1, rect.y + 1, 12, 2), Color(1.0f, 1.0f, 1.0f, 0.35f));
				}
			}
			if (gLineTicks > 0)
			{
				const Vec2f camera = getCamera();
				const int side = global::mOxyfontRegular.getWidth(gLine) / 2 + 6;
				const int shake = ((gLineTicks / 2) & 1) ? 1 : -1;
				const float x = (fight.mMove == Move::BARGES_IN) ? (float)width * 0.5f : fight.mPosition.x - camera.x;
				const int y = (fight.mMove == Move::HOVERS || fight.mMove == Move::BARGES_IN) ? 60 : roundToInt(fight.mPosition.y - camera.y - 66.0f * fight.mSize) + top - 12;
				printLoud(gLine, clamp(roundToInt(x), side, std::max(width - side, side)) + shake, clamp(y, 44 + top, height - 40), Color(1.0f, 0.85f, 0.25f, saturate((float)gLineTicks / 8.0f)), 5);
			}
		}

		// ----- Angel Island burns. It was him, this time

		namespace
		{
			// The machine that sets the jungle on fire, and flies off once it burns
			const uint32 FIRE_STARTER = 0x0684ec, FIRE_STARTER_LEAVES = 0x068690;

			struct Arson
			{
				bool mIsThere = false;
				bool mBlows = false;
				Vec2f mPosition;
				uint8 mPicture = 0;
				const char* mLine = nullptr;
				int mLineTicks = 0;
				int mTicks = 0;
				int mLastPart = 0;
			};
			Arson gArson;

			void sayAsArsonist(const char* text, int ticks)
			{
				gArson.mLine = text;
				gArson.mLineTicks = ticks;
			}
		}

		// ----- Launch Base: Knuckles pushes the pod away. Somebody has seen that, and isn't impressed

		namespace
		{
			const uint32 POD_WAITS = 0x08d36a, POD_THEN = 0x08d450;		// The pod's code after the push, and what it does once it has waited
			const int POD_COUNT = 0x5f;

			struct Push
			{
				bool mIsRunning = false;
				bool mIsDone = false;
				uint32 mPod = 0, mKnuckles = 0;
				int mPart = 0, mTicks = 0;
				Vec2f mPodAt;					// Where it has to be again in the end
				Vec2f mPodNow, mPodSpeed;
				Vec2f mFrom, mTo;
				Vec2f mSpeed;
				bool mToRight = false;
				float mAngle = 0.0f;
				uint16 mLimit = 0;
				bool mHoldsCamera = false;
				bool mHasThrown = false;
			};
			Push gPush;

			Vec2f getObject(uint32 slot)		{ return Vec2f((float)emu().readMemory16(slot + 0x10), (float)emu().readMemory16(slot + 0x14)); }
			void moveObject(uint32 slot, const Vec2f& position)
			{
				emu().writeMemory16(slot + 0x10, (uint16)roundToInt(position.x));
				emu().writeMemory16(slot + 0x14, (uint16)roundToInt(position.y));
				emu().writeMemory16(slot + 0x18, 0);
				emu().writeMemory16(slot + 0x1a, 0);
			}
			void goPush(int part)
			{
				gPush.mPart = part;
				gPush.mTicks = 0;
			}
			void letCameraGo()
			{
				if (gPush.mHoldsCamera)
					emu().writeMemory16(0xffffee14, gPush.mLimit);
				gPush.mHoldsCamera = false;
			}
		}

		bool updatePush()
		{
			Arson& he = gArson;
			Push& push = gPush;
			if (!push.mIsRunning)
			{
				if (push.mIsDone)
					return false;
				for (int k = 0; k < NUM_SLOTS; ++k)
				{
					const uint32 slot = FIRST_SLOT + (uint32)k * SLOT_SIZE;
					if (emu().readMemory32(slot) != POD_WAITS || emu().readMemory32(slot + 0x34) != POD_THEN || emu().readMemory16(slot + 0x18) != 0)
						continue;
					const uint32 knuckles = 0xffff0000 | emu().readMemory16(0xfffffaa4);
					if (emu().readMemory8(knuckles + 0x05) != 0x06)
						break;
					push = Push();
					push.mIsRunning = true;
					push.mPod = slot;
					push.mKnuckles = knuckles;
					push.mPodAt = push.mPodNow = getObject(slot);
					const Vec2f there = getObject(knuckles);
					push.mTo = Vec2f(there.x - 46.0f, there.y + 19.0f);
					float ground = 0.0f;
					if (findGround((int)push.mTo.x, (int)there.y - 24, 90, ground))
						push.mTo.y = ground;
					push.mFrom = Vec2f(getCamera().x + getScreenWidth() + 50.0f, getCamera().y - 30.0f);
					goPush(1);
					break;
				}
				if (!push.mIsRunning)
					return false;
			}
			const uint32 code = emu().readMemory32(push.mPod);
			if ((push.mPart < 9 && code != POD_WAITS) || emu().readMemory8(0xfffff600) != 0x0c)
			{
				letCameraGo();
				push.mIsRunning = false;
				push.mIsDone = true;
				return false;
			}
			++push.mTicks;
			++he.mTicks;
			he.mIsThere = true;
			if (push.mPart < 9)
				emu().writeMemory16(push.mPod + 0x2e, POD_COUNT);			// Nothing else happens until he's finished
			const Vec2f knuckles = getObject(push.mKnuckles);
			push.mAngle = 0.0f;
			switch (push.mPart)
			{
				case 1:
				{
					// Out of nowhere, right between the two of them
					const float way = saturate((float)(push.mTicks - 20) / 34.0f);
					he.mPosition = push.mFrom + (push.mTo - push.mFrom) * way - Vec2f(0.0f, std::sin(way * 3.1416f) * 40.0f);
					he.mPicture = props::WAWARIO_JUMP;
					push.mToRight = false;
					if (way >= 1.0f)
					{
						playSound(0xb4);
						goPush(2);
					}
					break;
				}
				case 2:
					he.mPosition = push.mTo;
					push.mToRight = true;
					he.mPicture = (push.mTicks < 14) ? props::WAWARIO_STOMP : ((push.mTicks / 7) & 1) ? props::WAWARIO_POINT : props::WAWARIO_SHOUT0;
					if (push.mTicks == 10)
						sayAsArsonist("YOU CALL THAT A PUSH?!", 80);
					if (push.mTicks > 84)
						goPush(3);
					break;
				case 3:
				{
					// Up over his head, and nobody has asked Knuckles
					he.mPosition = push.mTo;
					const float up = saturate((float)(push.mTicks - 10) / 12.0f);
					he.mPicture = (push.mTicks < 10) ? props::WAWARIO_GRAB1 : (((push.mTicks / 5) & 1) ? props::WAWARIO_CARRY0 : props::WAWARIO_CARRY1);
					if (push.mTicks == 1)
						push.mFrom = knuckles;
					if (push.mTicks == 10)
					{
						playSound(0x49);
						sayAsArsonist("OUT OF THE WAY, REDHEAD!", 56);
					}
					const Vec2f held = push.mFrom + (push.mTo + Vec2f(0.0f, -84.0f) - push.mFrom) * up + Vec2f((push.mTicks > 22) ? std::sin((float)push.mTicks * 1.2f) * 2.0f : 0.0f, 0.0f);
					moveObject(push.mKnuckles, held);
					emu().writeMemory8(push.mKnuckles + 0x24, 0x7f);		// His laughter stops
					if (push.mTicks >= 10)
						emu().writeMemory8(push.mKnuckles + 0x22, 9);
					if (push.mTicks > 56)
						goPush(4);
					break;
				}
				case 4:
					he.mPosition = push.mTo;
					he.mPicture = props::WAWARIO_HAY1;
					if (push.mTicks == 1)
					{
						// The way he'd fall when the ground starts to shake, only earlier. And higher
						emu().writeMemory8(push.mKnuckles + 0x05, 0x08);
						emu().writeMemory8(push.mKnuckles + 0x38, emu().readMemory8(push.mKnuckles + 0x38) | 0x08);
						playSound(0x4d);
					}
					if (push.mTicks == 2)
					{
						emu().writeMemory16(push.mKnuckles + 0x18, 0x0520);
						emu().writeMemory16(push.mKnuckles + 0x1a, (uint16)-0x0580);
					}
					if (push.mTicks == 26)
						sayAsArsonist("BYE BYE! WRITE ME A POSTCARD!", 70);
					if (push.mTicks > 26)
						he.mPicture = ((push.mTicks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					if (push.mTicks > 92)
						goPush(5);
					break;
				case 5:
					// A real one takes its time
					he.mPosition = push.mTo + Vec2f((push.mTicks > 30) ? std::sin((float)push.mTicks * 1.7f) * std::min((float)push.mTicks * 0.03f, 2.4f) : 0.0f, 0.0f);
					push.mToRight = false;
					he.mPicture = props::WAWARIO_HAY0;
					if (push.mTicks == 1)
						sayAsArsonist("NOW WATCH THE MASTER...", 90);
					if (push.mTicks % 12 == 0)
						playSound(0x33);
					if (push.mTicks > 112)
					{
						push.mFrom = push.mTo;
						playSound(0x4d);
						goPush(6);
					}
					break;
				case 6:
				{
					// The pod's in the air, so he is, too, for as long as he doesn't think about it
					const Vec2f target = push.mPodAt + Vec2f(58.0f, 24.0f);
					const float way = saturate((float)push.mTicks / 12.0f);
					he.mPosition = push.mFrom + (target - push.mFrom) * way;
					he.mPicture = props::WAWARIO_HAY1;
					if (way >= 1.0f)
					{
						playSound(0xb4);
						playSound(0x82);
						sayAsArsonist("WAAAAAWAAAAAAAA!!!", 50);
						push.mSpeed = Vec2f(2.4f, -4.0f);
						push.mFrom = target;
						push.mPodSpeed = Vec2f(-13.0f, -4.6f);
						push.mPodNow = getObject(push.mPod);
						push.mLimit = emu().readMemory16(0xffffee14);
						push.mHoldsCamera = true;
						goPush(7);
					}
					break;
				}
				case 7:
				case 8:
				{
					// Back on his feet, with style
					if (push.mTicks > 8 || push.mPart == 8)
					{
						const Vec2f left = push.mTo - he.mPosition;
						if (left.y > 1.0f || std::fabs(left.x) > 2.0f)
						{
							push.mSpeed.y += 0.34f;
							he.mPosition += Vec2f(clamp(left.x, -4.0f, 4.0f), push.mSpeed.y);
							he.mPosition.y = (std::fabs(left.x) > 2.0f && he.mPosition.y > push.mTo.y) ? push.mTo.y : std::min(he.mPosition.y, push.mTo.y);
							he.mPicture = props::WAWARIO_JUMP;
						}
						else
						{
							push.mToRight = false;
							he.mPicture = (push.mTicks < 60 && push.mPart == 7) ? props::WAWARIO_FLEX : ((he.mTicks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
						}
					}
					if (push.mPart == 7)
					{
						if (push.mTicks > 5)			// It takes a moment until it notices
						{
							push.mPodSpeed.y += 0.09f;
							push.mPodNow += push.mPodSpeed;
						}
						moveObject(push.mPod, push.mPodNow + Vec2f((push.mTicks <= 5) ? (float)((push.mTicks & 1) * 4 - 2) : 0.0f, 0.0f));
						emu().writeMemory16(0xffffee14, (uint16)getCamera().x);
						if (push.mTicks == 34)
						{
							sayAsArsonist("THAT'S A PUSH!", 90);
							gearsounds::play(Sound::KICK);
						}
						if (push.mTicks < 34 && push.mTicks % 3 == 0)
							addPuffs(push.mPodNow + Vec2f(20.0f, 0.0f), 1);
						push.mPodNow.x = std::max(push.mPodNow.x, getCamera().x - 260.0f);
						push.mPodNow.y = clamp(push.mPodNow.y, getCamera().y + 30.0f, push.mPodAt.y + 20.0f);
						if (push.mTicks > 128)
						{
							push.mPodNow.y = push.mPodAt.y - 30.0f;
							goPush(8);
						}
						break;
					}
					// And there it comes again, a bit offended
					const Vec2f left = push.mPodAt - push.mPodNow;
					push.mPodNow += Vec2f(clamp(left.x * 0.06f, 0.4f, 5.0f), left.y * 0.03f);
					moveObject(push.mPod, push.mPodNow);
					if (push.mTicks == 30)
						sayAsArsonist("OH. IT CAME BACK. RUDE.", 90);
					if (left.x < 1.5f)
					{
						moveObject(push.mPod, push.mPodAt);
						letCameraGo();
						goPush(9);
					}
					break;
				}
				case 9:
					he.mPosition = push.mTo;
					push.mToRight = false;
					he.mPicture = ((push.mTicks / 9) & 1) ? props::WAWARIO_DISCO0 : props::WAWARIO_DISCO1;
					if (emu().readMemory8(0xffffeecc) != 0)
					{
						sayAsArsonist("WHO'S SHAKING THE FLOOR? IS THAT ME?", 100);
						goPush(10);
					}
					else if (push.mTicks > 400)
						goPush(10);
					break;
				case 10:
					he.mPosition = push.mTo + Vec2f(0.0f, (float)(int16)emu().readMemory16(0xffffeee6));
					push.mAngle = std::sin((float)push.mTicks * 0.22f) * 0.22f;
					he.mPicture = ((push.mTicks / 6) & 1) ? props::WAWARIO_FLAP0 : props::WAWARIO_FLAP1;
					if (push.mTicks > 104)
					{
						sayAsArsonist("NOT AGAAAAAAIN!", 70);
						playSound(0x5f);
						push.mSpeed = Vec2f(2.4f, -4.4f);
						goPush(11);
					}
					break;
				default:
				{
					push.mSpeed.y += 0.2f;
					he.mPosition += push.mSpeed;
					push.mAngle = (float)push.mTicks * 0.16f;
					he.mPicture = props::WAWARIO_OUCH;
					const float water = (float)emu().readMemory16(0xfffff646);
					if (he.mPosition.y - 20.0f > water || he.mPosition.y > getCamera().y + getScreenHeight() + 90.0f || push.mTicks > 200)
					{
						if (he.mPosition.y - 20.0f > water)
							playSound(0x39);
						push.mIsRunning = false;
						push.mIsDone = true;
						he.mIsThere = false;
					}
					break;
				}
			}
			return true;
		}

		void drawPush()
		{
			const Push& push = gPush;
			const Arson& he = gArson;
			const Vec2f camera = getCamera();
			drawHim(he.mPosition - Vec2f(0.0f, (push.mAngle != 0.0f && push.mPart > 10) ? 32.0f : 0.0f), he.mPicture, !push.mToRight, 1.0f, Color::WHITE, 0x9e29, push.mAngle);
			if (push.mPart == 5 && push.mTicks > 20)
			{
				// All of it goes into that one fist
				const Vec2f fist = he.mPosition + Vec2f(40.0f, -46.0f);
				const float grows = saturate((float)(push.mTicks - 20) / 90.0f);
				for (int k = 0; k < 7; ++k)
				{
					const int age = (push.mTicks + k * 5) % 24;
					const float angle = (float)k * 0.9f + (float)(push.mTicks / 24) * 0.7f;
					const Vec2f there = fist + Vec2f(std::cos(angle), std::sin(angle)) * (float)(24 - age) * 2.2f - camera;
					drawBar(camera.x + there.x - 2.0f, camera.y + there.y - 2.0f, 4.0f, 4.0f, Color(1.0f, 0.86f, 0.14f, (float)age / 24.0f), 0x9e2b);
				}
				drawPicture(props::GEAR_BIGFIST, fist, std::sin((float)push.mTicks * 1.3f) * 0.12f, 0.3f + 0.7f * grows, Color::WHITE, 0x9e2a, true);
			}
			if (push.mPart == 6 || (push.mPart == 7 && push.mTicks < 9))
				drawPicture(props::GEAR_BIGFIST, he.mPosition + Vec2f(-44.0f, -40.0f), 0.0f, 1.1f, Color::WHITE, 0x9e2a, true);
			for (const Thing& thing : gThings)
			{
				if (thing.mKind == Thing::Kind::PUFF)
					drawBar(thing.mPosition.x - 4.0f, thing.mPosition.y - 4.0f, 8.0f, 8.0f, Color(1.0f, 1.0f, 1.0f, 0.7f - (float)thing.mAge * 0.03f), 0x9e28);
			}
		}

		bool updateArson()
		{
			Arson& arson = gArson;
			arson.mIsThere = arson.mBlows = false;
			arson.mLineTicks = std::max(arson.mLineTicks - 1, 0);
			if (emu().readMemory16(0xfffffe10) == 0x0601)
			{
				if (updatePush())
				{
					for (Thing& thing : gThings)
					{
						++thing.mAge;
						thing.mPosition += thing.mSpeed;
					}
					gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mAge > 20; }), gThings.end());
					return true;
				}
				return (arson.mLineTicks > 0);
			}
			gPush = Push();
			if (emu().readMemory8(0xfffffe10) == 0x00)
			{
				for (int k = 0; k < NUM_SLOTS; ++k)
				{
					const uint32 slot = FIRST_SLOT + (uint32)k * SLOT_SIZE;
					const uint32 code = emu().readMemory32(slot);
					if (code != FIRE_STARTER && code != FIRE_STARTER_LEAVES)
						continue;
					// Everything's told by how far the machine is, so he's never out of step with it
					const uint8 state = emu().readMemory8(slot + 0x05);
					const int left = (int16)emu().readMemory16(slot + 0x2e);
					const bool leaves = (code == FIRE_STARTER_LEAVES);
					if (!leaves && state < 0x06)
						break;
					const bool arrives = (!leaves && state == 0x06);
					const int part = leaves ? 3 : arrives ? 1 : 2;
					// Down he comes, while it's still flying in
					const int LANDS = 78;
					if (arrives && left > LANDS + 34)
						break;
					const float fall = arrives ? std::max((float)(left - LANDS), 0.0f) : 0.0f;
					arson.mIsThere = true;
					arson.mPosition = Vec2f((float)emu().readMemory16(slot + 0x10) + 4.0f, (float)emu().readMemory16(slot + 0x14) - 18.0f - fall * (4.0f + fall * 0.16f));
					if (part != arson.mLastPart)
					{
						arson.mTicks = 0;
						arson.mLastPart = part;
						if (part == 2)
							sayAsArsonist("YOU CALL THAT A FIRE?", 60);
						else if (part == 3)
							sayAsArsonist("WAWAWA! WARM ENOUGH NOW?!", 90);
					}
					++arson.mTicks;
					if (arrives)
					{
						arson.mPicture = (fall > 0.0f) ? props::WAWARIO_JUMP : ((left / 8) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
						if (left == LANDS)
						{
							playSound(0x5d);
							sayAsArsonist("MOVE OVER, TOASTER! MY TURN!", 76);
						}
					}
					else if (part == 2 && arson.mTicks < 44)
					{
						arson.mPicture = ((arson.mTicks / 6) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_GRAB1;
						if (arson.mTicks % 11 == 0)
							playSound(0x33);
					}
					else
					{
						arson.mPicture = props::WAWARIO_BREATH;
						arson.mBlows = true;
						if (arson.mTicks % 7 == 0)
							playSound(0x4e);
					}
					return true;
				}
			}
			// Not to somebody who didn't make it out of there
			if (emu().readMemory8(0xffffb005) != 0x02)
				arson.mLastPart = 0;
			if (arson.mLastPart == 3 && arson.mLineTicks == 0)
				sayAsArsonist("OOPS. WAS THAT YOUR JUNGLE?", 130);
			arson.mLastPart = 0;
			arson.mTicks = 0;
			return (arson.mLineTicks > 0);
		}

		void drawArson()
		{
			const Arson& arson = gArson;
			if (!arson.mIsThere)
				return;
			if (gPush.mIsRunning)
			{
				drawPush();
				return;
			}
			drawHim(arson.mPosition, arson.mPicture, true, 1.0f, Color::WHITE, 0x9e29);
			if (!arson.mBlows)
				return;
			// Over all of the trees, up and down
			const int NUM_FLAMES = 26, TRAVELS = 34;
			const int blows = arson.mTicks + ((arson.mLastPart == 3) ? 200 : 0);
			const Vec2f mouth = arson.mPosition + Vec2f(-22.0f, -34.0f);
			for (int k = 0; k < NUM_FLAMES; ++k)
			{
				const int age = (blows + k * TRAVELS / NUM_FLAMES) % TRAVELS;
				if (arson.mLastPart == 2 && age > arson.mTicks - 44)
					continue;
				const float angle = 0.42f + 0.32f * std::sin((float)(blows - age) * 0.045f) + (float)((k * 7) % 5 - 2) * 0.035f;
				const float far = (float)age * (6.6f + (float)((k * 3) % 4) * 0.5f);
				const Vec2f position = mouth + Vec2f(-std::cos(angle), std::sin(angle)) * far;
				drawPicture(bossloot::FIRE0 + (age / 3 + k) % 3, position, std::atan2(std::sin(angle), -std::cos(angle)) + 1.5708f, 0.35f + (float)age * 0.03f, Color(1.0f, 1.0f, 1.0f, saturate((float)(TRAVELS - age) / 14.0f)), 0x9e2a);
			}
		}

		void renderArson(Drawer& drawer, int width, int height)
		{
			const Arson& arson = gArson;
			if (arson.mLineTicks <= 0 || nullptr == arson.mLine)
				return;
			Font& font = global::mOxyfontRegular;
			const int top = (height - VideoOut::instance().getScreenHeight()) / 2;
			const int side = font.getWidth(arson.mLine) / 2 + 6;
			const int shake = ((arson.mLineTicks / 2) & 1) ? 1 : -1;
			const Vec2f camera = getCamera();
			const int x = arson.mIsThere ? clamp(roundToInt(arson.mPosition.x - camera.x), side, std::max(width - side, side)) : width / 2;
			const int y = arson.mIsThere ? clamp(roundToInt(arson.mPosition.y - camera.y) - 78 + top, 44 + top, height - 40) : 70 + top;
			const float alpha = saturate((float)arson.mLineTicks / 12.0f);
			const Recti rect(x + shake - 150, y, 300, 14);
			for (int k = 0; k < 4; ++k)
				drawer.printText(font, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), arson.mLine, 5, Color(0.25f, 0.05f, 0.0f, alpha));
			drawer.printText(font, rect, arson.mLine, 5, Color(1.0f, 0.85f, 0.25f, alpha));
		}

		void stop()
		{
			if (!gFight.mIsRunning)
			{
				gParts.clear();
				gIsFrozen = false;
				return;
			}
			const bool inAct = (emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0);
			if (inAct && isAlive())
				bringBossBack();
			gParts.clear();
			gLayer.clear();
			gIsFrozen = false;
			gFight = Fight();
			gThings.clear();
			gProps.clear();
			gBars.clear();
			gLineTicks = 0;
			gSong = 0;
		}
	}
}

#endif
