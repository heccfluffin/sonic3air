/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts that are partly under water (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeWater.h"
#include "sonic3air/data/N3DSZoneHuntShow.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace madewater
	{
		namespace
		{
			const int WAVE_WIDTH = 32;
			const int NUM_WAVES = 4;				// Pictures of the surface
			const char* const WAVES[NUM_WAVES][7] =
			{
				{
					"............1111................",
					"........1111222211..............",
					"1.....11222233332211......111111",
					"211111223334444333221111112222.2",
					"32222233444....44433222222333333",
					"4333334..........44433333344444.",
					"..4444..............4444........"
				},
				{
					"..................1111..........",
					"..............11112222111.......",
					"111111......112222333322211.....",
					"22222211111122333444433332211111",
					"333333222222334....444433322222.",
					".44443333333.........44443333333",
					"......44444.............44444..."
				},
				{
					"................................",
					"....................1111111.....",
					"1111111111......1111222222211111",
					"22222222221111112222333333222222",
					"33333333332222223334444443333333",
					"4..44444433333334.........44444.",
					"........44444..................."
				},
				{
					"1111............................",
					"222211......................1111",
					"33332211......111111......112222",
					"44443332211111222222111111223333",
					"...4443322222233333322222233444.",
					"......44333333444444333333444...",
					".........4444......44444........"
				}
			};
			// White, two kinds of light blue, and one that's only half there
			const uint32 COLORS[5] = { 0, 0xffffffff, 0xffffeec0, 0xffeec080, 0xa0e0a060 };		// ABGR

			uint64 gKeys[NUM_WAVES] = {};
			uint32 gFrames = 0;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }
			inline bool hasWater(const madeact::Act& act)	{ return act.mWaterLevel > 0 && !zonehuntshow::isRunning(); }		// Those who hide and seek don't have to dive

			void prepareWaves()
			{
				if (gKeys[0] != 0)
					return;
				for (int k = 0; k < NUM_WAVES; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_wave_%d", k));
					Bitmap bitmap;
					bitmap.create(WAVE_WIDTH, 7, 0);
					for (int y = 0; y < 7; ++y)
					{
						for (int x = 0; x < WAVE_WIDTH; ++x)
						{
							const char symbol = WAVES[k][y][x];
							if (symbol != '.')
								bitmap.setPixel(x, y, COLORS[symbol - '0']);
						}
					}
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					sprite.accessBitmap().swap(bitmap);
					sprite.mOffset = Vec2i(0, -3);
					++item.mChangeCounter;
				}
			}

			// The game only does this for acts that had water from the start. Mods with their own colors have some for this, too
			void loadCharacterColors()
			{
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				for (uint8 character = 0; character < 3; ++character)
				{
					for (const uint32 colors : { 0x802300u, 0x802480u })
					{
						emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
						CodeExec::FunctionExecData execData;
						execData.addParam(lemon::PredefinedDataTypes::UINT_8, character);
						execData.addParam(lemon::PredefinedDataTypes::UINT_32, colors + character * 0x40);
						execData.addParam(lemon::PredefinedDataTypes::UINT_8, 4);		// As in Carnival Night
						Application::instance().getSimulation().getCodeExec().executeScriptFunction("loadCharacterPalette", false, &execData);
					}
				}
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}

			inline uint16 getWetColor(uint16 color)
			{
				const int r = (color & 0x00e) >> 1;
				const int g = (color & 0x0e0) >> 5;
				const int b = (color & 0xe00) >> 9;
				const int wetR = (r * 7 + 6) / 16;
				const int wetG = (g * 11 + 7) / 16;
				const int wetB = std::min((b * 10 + g * 2 + 8) / 16 + 2, 7);
				return (uint16)((wetR << 1) | (wetG << 5) | (wetB << 9));
			}
		}

		void update(const madeact::Act& act)
		{
			if (!hasWater(act))
				return;
			EmulatorInterface& emulatorInterface = emu();
			++gFrames;
			const uint8 mode = emulatorInterface.readMemory8(0xfffff600);
			if ((mode & 0x7f) != 0x0c || emulatorInterface.readMemory16(0xfffffe02) != 0)
				return;

			// Ice Cap's second act has water anyway, including the characters' colors for it
			const bool isOwnWater = (act.mZone == 5 && act.mAct == 1);
			if (emulatorInterface.readMemory8(0xfffff730) == 0)			// level.water_present
			{
				emulatorInterface.writeMemory8(0xfffff730, 1);
				emulatorInterface.writeMemory8(0xfffff64c, 1);			// water.height.changerate
				emulatorInterface.writeMemory8(0xfffff64d, 0);			// water.transition_counter
				if (!isOwnWater)
					loadCharacterColors();
			}
			const uint16 level = (uint16)act.mWaterLevel;
			if (emulatorInterface.readMemory16(0xfffff64a) != level)	// water.height.target, .next and .current
			{
				emulatorInterface.writeMemory16(0xfffff64a, level);
				emulatorInterface.writeMemory16(0xfffff648, level);
				emulatorInterface.writeMemory16(0xfffff646, level);
			}
			emulatorInterface.writeMemory16(0xfffffff6, 0x4ef9);		// irq_table.lineupdate, for all 64 colors
			emulatorInterface.writeMemory32(0xfffffff8, 0x001024);
			for (uint32 k = 0; k < 0x80; k += 2)
				emulatorInterface.writeMemory16(0xfffff080 + k, getWetColor(emulatorInterface.readMemory16(0xfffffc00 + k)));
		}

		void beginDraw(const madeact::Act& act, int cameraY)
		{
			if (hasWater(act))
				RenderParts::instance().getSpriteManager().setCustomSpriteWaterLine(act.mWaterLevel - cameraY);
		}

		void endDraw(const madeact::Act& act, int cameraX, int cameraY)
		{
			if (!hasWater(act))
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			spriteManager.setCustomSpriteWaterLine();
			const int y = act.mWaterLevel - cameraY;
			if (y < -4 || y > VideoOut::instance().getScreenHeight() + 4)
				return;
			prepareWaves();
			const uint64 key = gKeys[(gFrames / 8) % NUM_WAVES];
			for (int x = -(cameraX & (WAVE_WIDTH - 1)); x < VideoOut::instance().getScreenWidth(); x += WAVE_WIDTH)
				spriteManager.drawCustomSprite(key, Vec2i(x, y), 0, 0x40, 0x9f80, Color::WHITE);
		}
	}
}

#endif
