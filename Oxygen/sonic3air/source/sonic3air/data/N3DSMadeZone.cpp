/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts while they're being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeZone.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/resources/RawDataCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace madezone
	{
		namespace
		{
			madeact::Act gAct;
			int gFrames = 0;
			int gGateX = 0;
			int gGateFrames = 0;		// Since the character went through

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void add16(std::vector<uint8>& data, int value)
			{
				data.push_back((uint8)(value >> 8));
				data.push_back((uint8)value);
			}

			const char* getInitials(uint8 zone)
			{
				static const char* const INITIALS[12] = { "aiz", "hcz", "mgz", "cnz", "fbz", "icz", "lbz", "mhz", "soz", "lrz", "ssz", "dez" };
				return INITIALS[(zone < 12) ? zone : 0];
			}

			void addPieces()
			{
				// The zone's own pieces have just been unpacked to the start of the RAM: the new ones take the place of some that aren't needed
				for (size_t k = 0; k < gAct.mPieceNumbers.size(); ++k)
				{
					const uint32 address = 0xffff0000 + (uint32)gAct.mPieceNumbers[k] * 128;
					for (uint32 i = 0; i < 128; ++i)
						emu().writeMemory8(address + i, gAct.mPieces[k * 128 + i]);
				}
			}
		}

		void setUp()
		{
			std::vector<uint8> objects;
			for (const madeact::Object& object : gAct.mObjects)
			{
				add16(objects, object.mX);
				add16(objects, object.mY | (object.mFlipped ? 0x2000 : 0));
				objects.push_back(object.mType);
				objects.push_back(object.mSubtype);
			}
			add16(objects, 0xffff);
			std::vector<uint8> rings;
			add16(rings, 0);
			add16(rings, 0);
			for (const madeact::Ring& ring : gAct.mRings)
			{
				add16(rings, ring.mX);
				add16(rings, ring.mY);
			}
			add16(rings, 0xffff);
			add16(rings, 0xffff);

			const std::string prefix = getInitials(gAct.mZone) + std::to_string((int)gAct.mAct + 1);
			RawDataCollection& rawDataCollection = RawDataCollection::instance();
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_layout"), gAct.mLayout, &addPieces);
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_objects"), objects);
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_rings"), rings);
			gFrames = 0;
			gGateFrames = 0;
			gGateX = gAct.mGateX;
			RMX_LOG_INFO("Act Machine: \"" << gAct.mName << "\" from " << gAct.mSeed << " for " << prefix << ", " << gAct.mColumns << " columns, " << gAct.mRooms.size() << " rooms, "
						 << gAct.mPieceNumbers.size() << " new pieces, " << gAct.mObjects.size() << " objects, " << gAct.mRings.size() << " rings, gate at " << gAct.mGateX);
		}

		bool install(int theme, uint32 seed)
		{
			remove();
			gAct = madeact::build(theme, seed, emu().getRom(), emu().getRomSize());
			if (!gAct.isValid())
			{
				RMX_LOG_INFO("Act Machine: couldn't build an act");
				return false;
			}
			setUp();
			return true;
		}

		bool installPrison(int prison, uint32 seed, int theme)
		{
			remove();
			for (uint32 k = 0; k < 8 && !gAct.isValid(); ++k)
				gAct = madeact::buildPrison((madeact::Prison)prison, (theme >= 0 && k < 4) ? theme : (int)((seed + k) % (uint32)madeact::getNumThemes()), seed + k, emu().getRom(), emu().getRomSize());
			if (!gAct.isValid())
				return false;
			setUp();
			return true;
		}

		bool holdInPrison()
		{
			if (gAct.mLoopWidth == 0)
				return false;
			const int x = emu().readMemory16(0xffffb010);
			int move = 0;
			if (x < gAct.mLoopFrom)
				move = gAct.mLoopWidth;
			else if (x >= gAct.mLoopFrom + gAct.mLoopWidth)
				move = -gAct.mLoopWidth;
			if (move == 0)
				return false;
			if (gAct.mLoopWidth < 2048)
			{
				// Out of the cell? Back into it, from above
				emu().writeMemory16(0xffffb010, (uint16)(gAct.mLoopFrom + gAct.mLoopWidth / 2));
				emu().writeMemory16(0xffffb018, 0);
				return true;
			}
			for (uint32 character : { 0xffffb000u, 0xffffb04au })
				emu().writeMemory16(character + 0x10, (uint16)(emu().readMemory16(character + 0x10) + move));
			emu().writeMemory16(0xffffee80, (uint16)(emu().readMemory16(0xffffee80) + move));
			emu().writeMemory16(0xffffee78, (uint16)(emu().readMemory16(0xffffee78) + move));
			return true;
		}

		int getGround(int x)
		{
			return (x >= 0 && x < (int)gAct.mGround.size()) ? gAct.mGround[(size_t)x] : gAct.mStartY;
		}

		void moveGate(int x)
		{
			gGateX = x;
			gAct.mGateY = (x >= 0 && x < (int)gAct.mGround.size()) ? gAct.mGround[(size_t)x] : gAct.mStartY;
		}

		void remove()
		{
			if (!gAct.isValid())
				return;
			RawDataCollection::instance().clearOverrides();
			gAct = madeact::Act();
		}

		bool isInstalled()				{ return gAct.isValid(); }
		uint16 getZoneAct()				{ return (uint16)((gAct.mZone << 8) | gAct.mAct); }
		const std::string& getName()	{ return gAct.mName; }

		void onLoading(uint16 zoneAndAct)
		{
			if (!gAct.isValid() || zoneAndAct != getZoneAct())
				return;
			gGateFrames = 0;
			EmulatorInterface& emulatorInterface = emu();
			if (emulatorInterface.readMemory8(0xfffffe2a) != 0)		// checkpoint.number
				return;

			// From the start: as if there was a star post, as the act's own starting position is part of the ROM
			const int halfWidth = VideoOut::instance().getScreenWidth() / 2;
			emulatorInterface.writeMemory8(0xfffffe2a, 1);
			emulatorInterface.writeMemory8(0xfffffe2b, 1);						// checkpoint.number.backup
			emulatorInterface.writeMemory16(0xfffffe2c, zoneAndAct);			// checkpoint.zone_act
			emulatorInterface.writeMemory16(0xffffff9a, zoneAndAct);			// checkpoint.zone_act.apparent
			emulatorInterface.writeMemory16(0xfffffe2e, (uint16)gAct.mStartX);	// checkpoint.x, .y
			emulatorInterface.writeMemory16(0xfffffe30, (uint16)(gAct.mStartY - 20));
			emulatorInterface.writeMemory16(0xfffffe32, 0);						// checkpoint.rings
			emulatorInterface.writeMemory32(0xfffffe34, 0);						// checkpoint.time
			emulatorInterface.writeMemory16(0xfffffe38, 0x0680);				// checkpoint.sprite_attr
			emulatorInterface.writeMemory16(0xfffffe3a, 0x0c0d);				// checkpoint.layer_flags
			emulatorInterface.writeMemory16(0xfffffe3c, (uint16)std::max(gAct.mStartX - halfWidth, 1));		// checkpoint.camera.x, .y
			emulatorInterface.writeMemory16(0xfffffe3e, (uint16)(gAct.mStartY - 116));
			emulatorInterface.writeMemory16(0xfffffe40, 0x1000);				// checkpoint.water.height: nowhere
			emulatorInterface.writeMemory8(0xfffffe42, 0);
			emulatorInterface.writeMemory8(0xfffffe43, 0);						// checkpoint.lives_granted
			emulatorInterface.writeMemory16(0xfffffe44, (uint16)(gAct.mBottom - 240));		// checkpoint.move_area.bottom
			emulatorInterface.writeMemory8(0xfffffe46, 0);						// checkpoint.camera_routine
			emulatorInterface.writeMemory8(0xfffffe48, 0);						// global.stage_type
		}

		void update()
		{
			if (!gAct.isValid())
				return;
			++gFrames;
			if (gGateFrames > 0)
				++gGateFrames;
			EmulatorInterface& emulatorInterface = emu();
			const uint16 right = (uint16)(gAct.getWidth() - VideoOut::instance().getScreenWidth());
			emulatorInterface.writeMemory16(0xffffee0c, 0);			// move_area.left, target and current
			emulatorInterface.writeMemory16(0xffffee14, 0);
			emulatorInterface.writeMemory16(0xffffee0e, right);		// move_area.right
			emulatorInterface.writeMemory16(0xffffee16, right);
			const uint16 bottom = (uint16)(gAct.mBottom - 240);
			emulatorInterface.writeMemory16(0xffffee12, bottom);	// move_area.bottom
			emulatorInterface.writeMemory16(0xffffee1a, bottom);
			if (gAct.mZone == 2)
				emulatorInterface.writeMemory16(0xffffeed6, 0x14);	// The floor that breaks away in Marble Garden, for the same reason as the next one
			if (gAct.mZone == 7)
				emulatorInterface.writeMemory8(0xffffeed2, 0xff);	// Mushroom Hill's own events, like the boss: they're at places that are something else here
		}

		bool isAtGate(int x)	{ return gAct.isValid() && x >= gAct.mGateX; }
		void onGate()			{ gGateFrames = 1; }

		void draw()
		{
			if (!gAct.isValid())
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			const int x = gGateX - cameraX;
			const int y = gAct.mGateY - 40 - cameraY;
			if (x < -160 || x > VideoOut::instance().getScreenWidth() + 160 || y < -120 || y > 340)
				return;
			static uint64 keys[8] = {};
			if (keys[0] == 0)
			{
				for (int k = 0; k < 8; ++k)
					keys[k] = rmx::getMurmur2_64(String(0, "ring_0%d", k));
			}
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			// Rings circling around the star post, some behind it
			for (int k = 0; k < 12; ++k)
			{
				const float angle = (float)gFrames * 0.045f + (float)k * 0.5236f;
				const float spread = 34.0f + (float)std::min(gGateFrames, 60) * 1.5f;
				const float alpha = saturate((float)(120 - gGateFrames) / 40.0f);
				if (alpha > 0.0f)
					spriteManager.drawCustomSprite(keys[(gFrames / 4 + k) & 7], Vec2i(x + roundToInt(std::cos(angle) * spread), y + roundToInt(std::sin(angle * 2.0f) * 14.0f + (float)(k % 3 - 1) * 22.0f)),
												   0, 0, (std::sin(angle) > 0.0f) ? 0xa000 : 0x2000, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}
	}
}

#endif
