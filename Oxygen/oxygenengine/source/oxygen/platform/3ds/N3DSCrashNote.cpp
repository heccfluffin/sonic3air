#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSCrashNote.h"

#include <3ds.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <algorithm>


namespace n3ds
{
	namespace crashnote
	{
		namespace
		{
			// Luma3DS writes its crash files here: magic numbers, sizes, registers, code, stack, and the process' name + title id
			const char* const FOLDER = "sdmc:/luma/dumps/arm11/";
			const uint32_t MAGIC[2] = { 0xdeadc0de, 0xdeadcafe };
			const size_t HEADER = 40;
			const size_t MAX_SIZE = 0x10000;
			const size_t MAX_ADDRESSES = 90;
			const int MAX_DAYS = 10;

			uint32_t readU32(const std::vector<uint8_t>& data, size_t position)
			{
				uint32_t value = 0;
				memcpy(&value, &data[position], 4);
				return value;
			}

			void appendHex(std::string& text, const char* format, uint32_t value)
			{
				char buffer[32];
				snprintf(buffer, sizeof(buffer), format, (unsigned int)value);
				text += buffer;
			}
		}


		std::string describe(const std::vector<uint8_t>& dump, uint64_t titleId, uint32_t codeStart, uint32_t codeEnd)
		{
			if (dump.size() < HEADER || dump.size() > MAX_SIZE || readU32(dump, 0) != MAGIC[0] || readU32(dump, 4) != MAGIC[1])
				return std::string();
			const size_t type = readU32(dump, 16);
			const size_t registers = readU32(dump, 24);
			const size_t code = readU32(dump, 28);
			const size_t stack = readU32(dump, 32);
			const size_t extra = readU32(dump, 36);
			if (registers > MAX_SIZE || code > MAX_SIZE || stack > MAX_SIZE || extra > MAX_SIZE || registers < 17 * 4 || extra < 16)
				return std::string();
			if (HEADER + registers + code + stack + extra > dump.size())
				return std::string();

			// Another program's crash is none of our business
			uint64_t crashed = 0;
			memcpy(&crashed, &dump[HEADER + registers + code + stack + 8], 8);
			if (crashed != titleId)
				return std::string();

			static const char* const TYPES[] = { "FIQ", "undefined instruction", "prefetch abort", "data abort" };
			static const char* const NAMES[] = { "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "sp", "lr", "pc", "cpsr", "dfsr", "ifsr", "far" };
			std::string text = (type < 4) ? TYPES[type] : "unknown";
			text += "\n";
			for (size_t k = 0; k < std::min<size_t>(registers / 4, 20); ++k)
			{
				text += NAMES[k];
				appendHex(text, (k % 7 == 6) ? "=%08x\n" : "=%08x ", readU32(dump, HEADER + k * 4));
			}

			// What was called before: everything on the stack that points into the program
			text += "\nstack:";
			size_t found = 0;
			for (size_t position = 0; position + 4 <= stack && found < MAX_ADDRESSES; position += 4)
			{
				const uint32_t value = readU32(dump, HEADER + registers + code + position);
				if (value < codeStart || value >= codeEnd)
					continue;
				appendHex(text, " %x", value);
				++found;
			}
			text += "\n";
			return text;
		}

		std::string getLatest()
		{
			DIR* const folder = opendir(FOLDER);
			if (nullptr == folder)
				return std::string();
			std::string latest;
			while (const dirent* entry = readdir(folder))
			{
				const std::string name = entry->d_name;
				if (name.compare(0, 11, "crash_dump_") == 0 && name.size() > 15 && name.compare(name.size() - 4, 4, ".dmp") == 0)
					latest = std::max(latest, name);
			}
			closedir(folder);
			if (latest.empty())
				return std::string();

			const std::string path = FOLDER + latest;
			struct stat info;
			if (stat(path.c_str(), &info) != 0 || info.st_size <= 0 || (size_t)info.st_size > MAX_SIZE)
				return std::string();
			const double days = difftime(time(nullptr), info.st_mtime) / (24.0 * 60.0 * 60.0);
			if (days > (double)MAX_DAYS)
				return std::string();

			std::vector<uint8_t> dump((size_t)info.st_size);
			FILE* const file = fopen(path.c_str(), "rb");
			if (nullptr == file)
				return std::string();
			dump.resize(fread(&dump[0], 1, dump.size(), file));
			fclose(file);

			u64 titleId = 0;
			APT_GetProgramID(&titleId);
			MemInfo memory;
			PageInfo page;
			if (R_FAILED(svcQueryMemory(&memory, &page, (u32)(uintptr_t)&readU32)))
				return std::string();
			const std::string text = describe(dump, titleId, memory.base_addr, memory.base_addr + memory.size);
			if (text.empty())
				return std::string();
			char header[96];
			snprintf(header, sizeof(header), "--- LAST CRASH: %s, %d hours ago ---\n", latest.c_str(), (int)(days * 24.0));
			return header + text;
		}
	}
}

#endif
