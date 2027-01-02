#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace crashnote
	{
		// The last crash of this game, if there was one in the last days, as some lines of text for a bug report: where it happened
		// and what was called before. Luma3DS leaves a file about each crash on the SD card. Empty if there's none
		//  -> Reads from the SD card, so better not on the main thread
		std::string getLatest();

		// Only addresses between the two given ones are taken from the stack. Empty if it's not a crash file, or another program's
		std::string describe(const std::vector<uint8_t>& dump, uint64_t titleId, uint32_t codeStart, uint32_t codeEnd);
	}
}

#endif
