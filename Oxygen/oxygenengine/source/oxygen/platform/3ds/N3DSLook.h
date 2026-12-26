/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how a character from a mod looks, in a few bytes: its name and its main colors. That goes along to friends nearby,
*	so even without the mod they see the right name, and a Sonic in the right colors. No 3DS code in here (see the host test).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstddef>
#include <cstdint>
#include <string>


namespace n3ds
{
	struct Look
	{
		enum Part : uint8_t { FUR = 0, SKIN, SHOES, NUM_PARTS };
		static const size_t NAME_LENGTH = 12;
		static const size_t PACKED_NAME_SIZE = 3 + NAME_LENGTH;
		static const size_t PACKED_COLORS_SIZE = NUM_PARTS * 2;

		uint32_t mHash = 0;						// Which character it is, for those with the same mod: 24 bits of its name there. 0 for unknown
		std::string mName;						// Like "MIGHTY"
		uint16_t mColors[NUM_PARTS] = { 0 };	// RGB565; never 0 for a look that's set

		bool isSet() const						{ return mColors[FUR] != 0; }
		bool operator==(const Look& other) const;
		bool operator!=(const Look& other) const  { return !(*this == other); }
		uint64_t getColorsKey() const			{ return (uint64_t)mColors[0] | ((uint64_t)mColors[1] << 16) | ((uint64_t)mColors[2] << 32); }

		void setName(const std::string& name);	// Cut to what fits, and only plain characters
		uint32_t getColor(Part part) const;		// ABGR8888
		void setColor(Part part, uint32_t abgr);

		// Finds the colors in two pictures of the character (ABGR8888): rolled up, which is almost nothing but the fur, and standing
		void findColors(const uint32_t* ball, int ballWidth, int ballHeight, const uint32_t* standing, int width, int height);

		// One of Sonic's own colors, turned into this character's
		uint32_t recolor(uint32_t abgr) const;

		// For notes and packets. Reading is fine with whatever comes in
		void packName(uint8_t* out) const;
		void packColors(uint8_t* out) const;
		static Look unpack(const uint8_t* name, const uint8_t* colors);

		static uint32_t makeHash(uint64_t key);
	};
}

#endif
