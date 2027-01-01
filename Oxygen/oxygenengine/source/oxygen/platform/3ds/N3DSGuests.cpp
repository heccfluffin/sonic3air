/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: characters from mods as guests in this port's own modes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSGuests.h"

#include <3ds.h>
#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <memory>

#include <dirent.h>
#include <sys/stat.h>

#include "espio_guest.h"			// Embedded by the build (build/_3ds/guests/espio.guest)
#include "trip_guest.h"


namespace n3ds
{
	namespace guests
	{
		namespace
		{
			const char MAGIC[4] = { 'S', '3', 'G', '1' };
			const size_t MAX_JSON_SIZE = 2 * 1024 * 1024;
			const int MAX_SHEET_SIZE = 8192;
			const int MAX_PER_MOD = 3;
			const size_t MAX_NAME = 12;
			const size_t MAX_TEXT = 60;
			const char* const INDEX_FILE = "index.txt";
			const char* const INDEX_VERSION = "guests 3";

			// The game's own frame numbers for Sonic, Tails and Knuckles: mods with a new character have them as well, usually Sonic's
			const uint8_t NUMBERS[3][NUM_FRAMES] =
			{
				{ 0xba, 0x9c, 0x8d, 7, 8, 1, 2, 3, 4, 5, 6, 0x21, 0x22, 0x23, 0x24 },
				{ 0xad, 0x99, 0x8a, 7, 8, 1, 2, 3, 4, 5, 6, 0x21, 0x22, 0x23, 0x24 },
				{ 0x56, 0x9c, 0x8d, 7, 8, 1, 2, 3, 4, 5, 6, 0x21, 0x22, 0x23, 0x24 }
			};

			// Curled up. Not everyone does that, so the ones above are for a fast run instead
			const uint8_t BALLS[NUM_FRAMES - ROLL] = { 0x97, 0x98, 0x99, 0x9a };

			// What the mods' names are looked through for. The first match counts, so longer ones come first
			struct KnownName { const char* mPart; const char* mName; };
			const KnownName KNOWN[] =
			{
				{ "lanolin", "LANOLIN" }, { "metalsonic", "METAL SONIC" }, { "mechasonic", "MECHA SONIC" }, { "metalmadness", "METAL SONIC" }, { "metalknuckles", "METAL KNUX" }, { "eggman", "EGGMAN" }, { "robotnik", "ROBOTNIK" },
				{ "mephiles", "MEPHILES" }, { "infinite", "INFINITE" }, { "marine", "MARINE" }, { "vanilla", "VANILLA" }, { "charmy", "CHARMY" }, { "vector", "VECTOR" }, { "espio", "ESPIO" },
				{ "mighty", "MIGHTY" }, { "shadow", "SHADOW" }, { "silver", "SILVER" }, { "blaze", "BLAZE" }, { "cream", "CREAM" }, { "cosmo", "COSMO" }, { "rouge", "ROUGE" }, { "sticks", "STICKS" },
				{ "tangle", "TANGLE" }, { "whisper", "WHISPER" }, { "surge", "SURGE" }, { "scourge", "SCOURGE" }, { "honey", "HONEY" }, { "tikal", "TIKAL" }, { "chaos", "CHAOS" }, { "omega", "OMEGA" },
				{ "gamma", "GAMMA" }, { "storm", "STORM" }, { "sally", "SALLY" }, { "bunnie", "BUNNIE" }, { "emerl", "EMERL" }, { "chip", "CHIP" }, { "fang", "FANG" }, { "nack", "FANG" }, { "bean", "BEAN" },
				{ "bark", "BARK" }, { "trip", "TRIP" }, { "wave", "WAVE" }, { "mkii", "MECHA SONIC" }, { "amy", "AMY" }, { "rosy", "ROSY" }, { "ray", "RAY" }, { "jet", "JET" }, { "big", "BIG" }, { "kit", "KIT" }
			};
			// Other looks of the same character
			const char* const VARIANTS[] = { "super", "hyper", "burning", "partner", "superfly", "doomsday", "popgun", "_old", "_og", "mania", "prime", "intro", "ending", "beta", "alt", "dropdash" };

			std::string lowercase(std::string text)
			{
				std::transform(text.begin(), text.end(), text.begin(), [](char ch) { return (char)tolower((unsigned char)ch); });
				return text;
			}

			std::string onlyPlain(const std::string& text, size_t length)
			{
				std::string result;
				for (const char ch : text)
				{
					if (ch >= 0x20 && ch < 0x7f && result.length() < length)
						result += ch;
				}
				while (!result.empty() && result.back() == ' ')
					result.pop_back();
				return result;
			}

			bool readFile(const std::string& path, std::vector<uint8_t>& outData, size_t maxSize)
			{
				outData.clear();
				FILE* file = fopen(path.c_str(), "rb");
				if (nullptr == file)
					return false;
				fseek(file, 0, SEEK_END);
				const long size = ftell(file);
				bool good = (size > 0 && (size_t)size <= maxSize);
				if (good)
				{
					fseek(file, 0, SEEK_SET);
					outData.resize((size_t)size);
					good = (fread(outData.data(), 1, outData.size(), file) == outData.size());
				}
				fclose(file);
				return good;
			}

			bool writeFile(const std::string& path, const void* data, size_t size)
			{
				const std::string temp = path + ".tmp";
				FILE* file = fopen(temp.c_str(), "wb");
				if (nullptr == file)
					return false;
				const bool good = (fwrite(data, 1, size, file) == size);
				if (fclose(file) != 0 || !good)
				{
					remove(temp.c_str());
					return false;
				}
				remove(path.c_str());
				return rename(temp.c_str(), path.c_str()) == 0;
			}

			struct Rect { int x = 0, y = 0, width = 0, height = 0; };

			struct Entry
			{
				std::string mFile;			// With its path
				Rect mRect;
				int mCenterX = 0;
				int mCenterY = 0;
			};

			struct Set						// Everything that starts the same, like "character_JUWL-Amy_"
			{
				std::string mKey;
				size_t mCount = 0;
				std::map<int, Entry> mEntries;		// Only the ones needed for any of the three
			};

			bool isNeeded(int number)
			{
				if (std::find(BALLS, BALLS + NUM_FRAMES - ROLL, (uint8_t)number) != BALLS + NUM_FRAMES - ROLL)
					return true;
				for (const auto& numbers : NUMBERS)
				{
					if (std::find(numbers, numbers + NUM_FRAMES, number) != numbers + NUM_FRAMES)
						return true;
				}
				return false;
			}

			// ----- The sprite lists. That's not a strict JSON parser: mods have comments in there, or a comma too many, and most of it doesn't matter here -----

			struct Scanner
			{
				const char* mPos;
				const char* mEnd;

				bool skip()
				{
					while (mPos < mEnd)
					{
						if (*mPos == '/' && mPos + 1 < mEnd && mPos[1] == '/')
						{
							while (mPos < mEnd && *mPos != '\n')
								++mPos;
						}
						else if (*mPos == '/' && mPos + 1 < mEnd && mPos[1] == '*')
						{
							mPos += 2;
							while (mPos + 1 < mEnd && !(mPos[0] == '*' && mPos[1] == '/'))
								++mPos;
							mPos = std::min(mPos + 2, mEnd);
						}
						else if (*mPos == '"' || *mPos == '{' || *mPos == '}')
							return true;
						else
							++mPos;
					}
					return false;
				}

				std::string readText()
				{
					std::string text;
					++mPos;
					while (mPos < mEnd && *mPos != '"' && text.length() < 300)
					{
						if (*mPos == '\\' && mPos + 1 < mEnd)
							++mPos;
						text += *mPos++;
					}
					if (mPos < mEnd)
						++mPos;
					return text;
				}
			};

			bool normalize(std::string& path)
			{
				// Without "..", if that stays inside
				std::replace(path.begin(), path.end(), '\\', '/');
				std::vector<std::string> parts;
				size_t start = 0;
				while (start <= path.length())
				{
					const size_t end = std::min(path.find('/', start), path.length());
					const std::string part = path.substr(start, end - start);
					if (part == "..")
					{
						if (parts.empty())
							return false;
						parts.pop_back();
					}
					else if (!part.empty() && part != ".")
						parts.push_back(part);
					start = end + 1;
				}
				path.clear();
				for (const std::string& part : parts)
					path += (path.empty() ? "" : "/") + part;
				return !path.empty() && path.find(':') == std::string::npos;
			}

			void scanSprites(const std::vector<uint8_t>& data, const std::string& folder, std::vector<Set>& sets)
			{
				Scanner scanner { (const char*)data.data(), (const char*)data.data() + data.size() };
				std::string key;
				int depth = 0;
				Entry entry;
				std::string part;			// "Rect" or so
				while (scanner.skip())
				{
					const char ch = *scanner.mPos;
					if (ch == '{')
					{
						++depth;
						++scanner.mPos;
						if (depth == 2)
							entry = Entry();
						continue;
					}
					if (ch == '}')
					{
						++scanner.mPos;
						if (depth == 2 && key.compare(0, 10, "character_") == 0 && !entry.mFile.empty())
						{
							// The number is at the end, like "0x01"
							const size_t last = key.rfind('_');
							const std::string text = key.substr(last + 1);
							char* end = nullptr;
							const long number = strtol(text.c_str(), &end, 0);
							if (last >= 10 && !text.empty() && isdigit((unsigned char)text[0]) && *end == 0 && number >= 0 && number < 0x200)
							{
								const std::string prefix = key.substr(0, last + 1);
								auto it = std::find_if(sets.begin(), sets.end(), [&prefix](const Set& set) { return set.mKey == prefix; });
								if (it == sets.end() && sets.size() < 64)
								{
									sets.push_back(Set());
									it = sets.end() - 1;
									it->mKey = prefix;
								}
								std::string path = folder + entry.mFile;
								if (it != sets.end() && normalize(path))
								{
									++it->mCount;
									entry.mFile = path;
									if (isNeeded((int)number))
										it->mEntries.emplace((int)number, entry);
								}
							}
						}
						--depth;
						if (depth < 2)
							key.clear();
						continue;
					}
					const std::string text = scanner.readText();
					// Is it a name, or what comes after one?
					const char* next = scanner.mPos;
					while (next < scanner.mEnd && isspace((unsigned char)*next))
						++next;
					const bool isName = (next < scanner.mEnd && *next == ':');
					if (isName)
						((depth <= 1) ? key : part) = text;
					else if (depth == 2)
					{
						if (part == "File")
							entry.mFile = text;
						else if (part == "Rect")
						{
							Rect rect;
							if (sscanf(text.c_str(), "%d,%d,%d,%d", &rect.x, &rect.y, &rect.width, &rect.height) == 4)
								entry.mRect = rect;
						}
						else if (part == "Center")
						{
							if (sscanf(text.c_str(), "%d,%d", &entry.mCenterX, &entry.mCenterY) != 2)
								entry.mCenterX = entry.mCenterY = 0;
						}
					}
				}
			}

			void collectSprites(const std::string& root, const std::string& folder, std::vector<Set>& sets, int depth)
			{
				DIR* directory = opendir((root + folder).c_str());
				if (nullptr == directory)
					return;
				std::vector<std::string> names;
				while (const dirent* entry = readdir(directory))
				{
					if (names.size() < 2000 && entry->d_name[0] != '.')
						names.push_back(entry->d_name);
				}
				closedir(directory);
				std::sort(names.begin(), names.end());		// Always the same, wherever it is
				for (const std::string& name : names)
				{
					const std::string path = folder + name;
					struct stat info;
					if (stat((root + path).c_str(), &info) != 0)
						continue;
					if (S_ISDIR(info.st_mode))
					{
						if (depth < 5)
							collectSprites(root, path + "/", sets, depth + 1);
						continue;
					}
					const std::string lower = lowercase(name);
					if (lower.length() < 6 || lower.compare(lower.length() - 5, 5, ".json") != 0)
						continue;
					std::vector<uint8_t> data;
					if (readFile(root + path, data, MAX_JSON_SIZE))
						scanSprites(data, folder, sets);
				}
			}

			// ----- The sprite sheets, row by row: some of them are a lot bigger than what the 3DS has memory for -----

			typedef std::function<void(int, const uint32_t*, int)> RowFunction;		// Row, its pixels, how many
			typedef std::function<bool(int)> NeedsRow;

			uint32_t read32(const uint8_t* data)	{ return (uint32_t)data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24); }
			uint32_t readBig32(const uint8_t* data)	{ return (uint32_t)data[3] | ((uint32_t)data[2] << 8) | ((uint32_t)data[1] << 16) | ((uint32_t)data[0] << 24); }

			bool readBmp(FILE* file, const NeedsRow& needsRow, const RowFunction& onRow)
			{
				uint8_t header[54];
				if (fseek(file, 0, SEEK_SET) != 0 || fread(header, 1, sizeof(header), file) != sizeof(header) || header[0] != 'B' || header[1] != 'M')
					return false;
				const uint32_t offset = read32(header + 10);
				const uint32_t infoSize = read32(header + 14);
				const int width = (int)read32(header + 18);
				int height = (int)read32(header + 22);
				const int bits = header[28] | (header[29] << 8);
				const uint32_t compression = read32(header + 30);
				uint32_t numColors = read32(header + 46);
				const bool isTopDown = (height < 0);
				height = isTopDown ? -height : height;
				if (width <= 0 || width > MAX_SHEET_SIZE || height <= 0 || height > MAX_SHEET_SIZE || infoSize < 40 || infoSize > 200)
					return false;
				if (!((bits == 4 || bits == 8 || bits == 24 || bits == 32) && (compression == 0 || (compression == 3 && bits == 32))))
					return false;
				uint32_t palette[256] = { 0 };
				if (bits <= 8)
				{
					const uint32_t most = 1u << bits;
					numColors = (numColors == 0 || numColors > most) ? most : numColors;
					uint8_t colors[256 * 4];
					if (fseek(file, (long)(14 + infoSize), SEEK_SET) != 0 || fread(colors, 4, numColors, file) != numColors)
						return false;
					for (uint32_t k = 1; k < numColors; ++k)			// The first one is transparent
						palette[k] = 0xff000000 | colors[k * 4 + 2] | ((uint32_t)colors[k * 4 + 1] << 8) | ((uint32_t)colors[k * 4] << 16);
				}
				const size_t rowBytes = ((size_t)width * bits + 31) / 32 * 4;
				std::vector<uint8_t> row(rowBytes);
				std::vector<uint32_t> pixels((size_t)width);
				for (int k = 0; k < height; ++k)
				{
					const int y = isTopDown ? k : (height - 1 - k);
					if (!needsRow(y))
						continue;
					if (fseek(file, (long)(offset + rowBytes * (size_t)k), SEEK_SET) != 0 || fread(row.data(), 1, rowBytes, file) != rowBytes)
						return false;
					for (int x = 0; x < width; ++x)
					{
						if (bits == 8)
							pixels[x] = palette[row[x]];
						else if (bits == 4)
							pixels[x] = palette[(row[x / 2] >> ((x & 1) ? 0 : 4)) & 15];
						else
						{
							const uint8_t* source = &row[(size_t)x * bits / 8];
							const uint32_t color = source[2] | ((uint32_t)source[1] << 8) | ((uint32_t)source[0] << 16);
							pixels[x] = (bits == 32) ? (color | ((uint32_t)source[3] << 24)) : (color == 0xff00ff) ? 0 : (color | 0xff000000);
						}
					}
					onRow(y, pixels.data(), width);
				}
				return true;
			}

			bool readPng(FILE* file, const NeedsRow& needsRow, const RowFunction& onRow)
			{
				static const uint8_t SIGNATURE[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
				uint8_t start[8 + 8 + 13];
				if (fseek(file, 0, SEEK_SET) != 0 || fread(start, 1, sizeof(start), file) != sizeof(start) || memcmp(start, SIGNATURE, 8) != 0 || memcmp(start + 12, "IHDR", 4) != 0)
					return false;
				const int width = (int)readBig32(start + 16);
				const int height = (int)readBig32(start + 20);
				const int depth = start[24];
				const int type = start[25];
				if (width <= 0 || width > MAX_SHEET_SIZE || height <= 0 || height > MAX_SHEET_SIZE || start[28] != 0)		// Not interlaced
					return false;
				const int channels = (type == 0 || type == 3) ? 1 : (type == 2) ? 3 : (type == 4) ? 2 : (type == 6) ? 4 : 0;
				const bool isPacked = (depth == 1 || depth == 2 || depth == 4);
				if (channels == 0 || !(depth == 8 || (depth == 16 && type != 3) || (isPacked && channels == 1)))
					return false;
				uint32_t palette[256];
				for (int k = 0; k < 256; ++k)
					palette[k] = 0xff000000;

				z_stream stream;
				memset(&stream, 0, sizeof(stream));
				if (inflateInit(&stream) != Z_OK)
					return false;
				const size_t rowBytes = ((size_t)width * channels * depth + 7) / 8;
				const size_t step = std::max<size_t>((size_t)channels * depth / 8, 1);
				std::vector<uint8_t> row(rowBytes + 1), last(rowBytes + 1, 0);
				std::vector<uint32_t> pixels((size_t)width);
				std::vector<uint8_t> input(16 * 1024);
				stream.next_out = row.data();
				stream.avail_out = (uInt)row.size();
				int y = 0;
				bool good = true;
				bool hasEnded = false;
				if (fseek(file, 8, SEEK_SET) != 0)
					good = false;
				while (good && !hasEnded && y < height)
				{
					uint8_t chunk[8];
					if (fread(chunk, 1, 8, file) != 8)
						break;
					uint32_t length = readBig32(chunk);
					if (length > 0x4000000)
						break;
					const long after = ftell(file) + (long)length + 4;
					if (memcmp(chunk + 4, "PLTE", 4) == 0 && length <= 768)
					{
						uint8_t colors[768];
						good = (fread(colors, 1, length, file) == length);
						for (uint32_t k = 0; good && k < length / 3; ++k)
							palette[k] = (palette[k] & 0xff000000) | colors[k * 3] | ((uint32_t)colors[k * 3 + 1] << 8) | ((uint32_t)colors[k * 3 + 2] << 16);
					}
					else if (memcmp(chunk + 4, "tRNS", 4) == 0 && type == 3 && length <= 256)
					{
						uint8_t alphas[256];
						good = (fread(alphas, 1, length, file) == length);
						for (uint32_t k = 0; good && k < length; ++k)
							palette[k] = (palette[k] & 0xffffff) | ((uint32_t)alphas[k] << 24);
					}
					else if (memcmp(chunk + 4, "IDAT", 4) == 0)
					{
						while (good && length > 0 && y < height && !hasEnded)
						{
							const size_t bytes = std::min<size_t>(length, input.size());
							if (fread(input.data(), 1, bytes, file) != bytes)
							{
								good = false;
								break;
							}
							length -= (uint32_t)bytes;
							stream.next_in = input.data();
							stream.avail_in = (uInt)bytes;
							while (good && y < height)
							{
								const int status = inflate(&stream, Z_NO_FLUSH);
								hasEnded = (status == Z_STREAM_END);
								if (status != Z_OK && status != Z_STREAM_END && status != Z_BUF_ERROR)
									good = false;
								if (stream.avail_out != 0 || !good)
									break;					// Needs more
								// A whole row
								uint8_t* current = &row[1];
								const uint8_t* above = &last[1];
								const uint8_t filter = row[0];
								for (size_t k = 0; k < rowBytes && filter != 0; ++k)
								{
									const int left = (k >= step) ? current[k - step] : 0;
									const int up = above[k];
									const int corner = (k >= step) ? above[k - step] : 0;
									int value = 0;
									if (filter == 1)
										value = left;
									else if (filter == 2)
										value = up;
									else if (filter == 3)
										value = (left + up) / 2;
									else if (filter == 4)
									{
										const int a = std::abs(up - corner);
										const int b = std::abs(left - corner);
										const int c = std::abs(left + up - 2 * corner);
										value = (a <= b && a <= c) ? left : (b <= c) ? up : corner;
									}
									current[k] = (uint8_t)(current[k] + value);
								}
								if (needsRow(y))
								{
									for (int x = 0; x < width; ++x)
									{
										if (isPacked)
										{
											const int perByte = 8 / depth;
											const int value = (current[x / perByte] >> ((perByte - 1 - x % perByte) * depth)) & ((1 << depth) - 1);
											const uint32_t gray = (uint32_t)(value * 255 / ((1 << depth) - 1));
											pixels[x] = (type == 3) ? palette[value] : (0xff000000 | gray * 0x010101);
											continue;
										}
										const uint8_t* source = &current[(size_t)x * step];
										const int size = depth / 8;
										if (type == 3)
											pixels[x] = palette[source[0]];
										else if (type == 0 || type == 4)
											pixels[x] = (source[0] * 0x010101u) | ((type == 4) ? ((uint32_t)source[size] << 24) : 0xff000000);
										else
											pixels[x] = source[0] | ((uint32_t)source[size] << 8) | ((uint32_t)source[size * 2] << 16) | ((type == 6) ? ((uint32_t)source[size * 3] << 24) : 0xff000000);
									}
									onRow(y, pixels.data(), width);
								}
								row.swap(last);
								++y;
								stream.next_out = row.data();
								stream.avail_out = (uInt)row.size();
								if (hasEnded)
									break;
							}
						}
					}
					else if (memcmp(chunk + 4, "IEND", 4) == 0)
						break;
					if (fseek(file, after, SEEK_SET) != 0)
						break;
				}
				inflateEnd(&stream);
				return good && y == height;
			}

			struct Cut
			{
				Entry mEntry;
				std::vector<uint32_t> mPixels;
			};

			bool cutOut(const std::string& root, std::vector<Cut>& cuts)
			{
				// Each sheet only once
				for (Cut& cut : cuts)
				{
					Rect& rect = cut.mEntry.mRect;
					if (rect.width <= 0 || rect.height <= 0 || rect.width > MAX_SIZE * 2 || rect.height > MAX_SIZE * 2 || rect.x < 0 || rect.y < 0 || rect.x > MAX_SHEET_SIZE || rect.y > MAX_SHEET_SIZE)
						rect = Rect();
					cut.mPixels.assign((size_t)(rect.width * rect.height), 0);
				}
				std::vector<std::string> done;
				for (const Cut& first : cuts)
				{
					const std::string path = first.mEntry.mFile;
					if (first.mEntry.mFile.empty() || std::find(done.begin(), done.end(), path) != done.end())
						continue;
					done.push_back(path);
					FILE* file = fopen((root + path).c_str(), "rb");
					if (nullptr == file)
						return false;
					const NeedsRow needsRow = [&](int y)
					{
						return std::any_of(cuts.begin(), cuts.end(), [&](const Cut& cut) { return cut.mEntry.mFile == path && y >= cut.mEntry.mRect.y && y < cut.mEntry.mRect.y + cut.mEntry.mRect.height; });
					};
					const RowFunction onRow = [&](int y, const uint32_t* pixels, int width)
					{
						for (Cut& cut : cuts)
						{
							const Rect& rect = cut.mEntry.mRect;
							if (cut.mEntry.mFile != path || y < rect.y || y >= rect.y + rect.height || rect.x >= width)
								continue;
							memcpy(&cut.mPixels[(size_t)((y - rect.y) * rect.width)], pixels + rect.x, (size_t)std::min(rect.width, width - rect.x) * 4);
						}
					};
					const bool good = readBmp(file, needsRow, onRow) || readPng(file, needsRow, onRow);
					fclose(file);
					if (!good)
						return false;
				}
				return true;
			}

			bool isRound(const Cut& cut)
			{
				const Rect& rect = cut.mEntry.mRect;
				int left = rect.width, right = -1, top = rect.height, bottom = -1, count = 0;
				for (int y = 0; y < rect.height; ++y)
				{
					for (int x = 0; x < rect.width; ++x)
					{
						if ((cut.mPixels[(size_t)(y * rect.width + x)] >> 24) < 0x80)
							continue;
						left = std::min(left, x);
						right = std::max(right, x);
						top = std::min(top, y);
						bottom = std::max(bottom, y);
						++count;
					}
				}
				const int width = right - left + 1;
				const int height = bottom - top + 1;
				return right >= 0 && width >= 16 && height >= 16 && width * 3 <= height * 4 && height * 3 <= width * 4 && count * 100 >= width * height * 62;
			}

			bool finish(std::vector<Cut>& cuts, Guest& outGuest)
			{
				outGuest.mPalette.assign(1, 0);
				int walking = 0;
				for (int k = 0; k < NUM_FRAMES; ++k)
				{
					const Cut& cut = cuts[k];
					const Rect& rect = cut.mEntry.mRect;
					// Only the part with something in it
					int left = rect.width, right = -1, top = rect.height, bottom = -1;
					for (int y = 0; y < rect.height; ++y)
					{
						for (int x = 0; x < rect.width; ++x)
						{
							if ((cut.mPixels[(size_t)(y * rect.width + x)] >> 24) < 0x80)
								continue;
							left = std::min(left, x);
							right = std::max(right, x);
							top = std::min(top, y);
							bottom = std::max(bottom, y);
						}
					}
					Frame& frame = outGuest.mFrames[k];
					frame = Frame();
					if (right < 0 || right - left >= MAX_SIZE || bottom - top >= MAX_SIZE)
						continue;
					frame.mWidth = (uint8_t)(right - left + 1);
					frame.mHeight = (uint8_t)(bottom - top + 1);
					frame.mOriginX = (int16_t)std::max(-MAX_SIZE, std::min(cut.mEntry.mCenterX - left, 2 * MAX_SIZE));
					frame.mOriginY = (int16_t)std::max(-MAX_SIZE, std::min(cut.mEntry.mCenterY - top, 2 * MAX_SIZE));
					frame.mPixels.resize((size_t)frame.mWidth * frame.mHeight);
					for (int y = 0; y < frame.mHeight; ++y)
					{
						for (int x = 0; x < frame.mWidth; ++x)
						{
							const uint32_t color = cut.mPixels[(size_t)((y + top) * rect.width + x + left)];
							if ((color >> 24) < 0x80)
								continue;
							const uint32_t solid = color | 0xff000000;
							auto it = std::find(outGuest.mPalette.begin() + 1, outGuest.mPalette.end(), solid);
							if (it == outGuest.mPalette.end())
							{
								if (outGuest.mPalette.size() < 256)
								{
									outGuest.mPalette.push_back(solid);
									it = outGuest.mPalette.end() - 1;
								}
								else
								{
									// The most similar one
									int best = 0x7fffffff;
									for (auto other = outGuest.mPalette.begin() + 1; other != outGuest.mPalette.end(); ++other)
									{
										int difference = 0;
										for (int i = 0; i < 24; i += 8)
										{
											const int change = (int)((*other >> i) & 0xff) - (int)((solid >> i) & 0xff);
											difference += change * change;
										}
										if (difference < best)
										{
											best = difference;
											it = other;
										}
									}
								}
							}
							frame.mPixels[(size_t)(y * frame.mWidth + x)] = (uint8_t)(it - outGuest.mPalette.begin());
						}
					}
					walking += (k >= WALK && k < ROLL) ? 1 : 0;
				}
				const Frame stand = outGuest.mFrames[STAND];
				if (stand.mPixels.empty() || stand.mWidth < 12 || stand.mHeight < 16 || walking < 4)
					return false;
				// Some have another picture at the place of Sonic's standing one, like flying. The first step looks a lot more like standing then
				const Frame& step = outGuest.mFrames[WALK];
				if (!step.mPixels.empty())
				{
					const int below = (stand.mHeight - stand.mOriginY) - (step.mHeight - step.mOriginY);
					if (std::abs(below) > 4 || stand.mWidth > stand.mHeight)
						outGuest.mFrames[STAND] = step;
				}
				// Some never curl up, so there's nothing for that: a leap looks better than standing in the air
				if (outGuest.mFrames[ROLL].mPixels.empty())
				{
					for (int k = ROLL; k < NUM_FRAMES; ++k)
						outGuest.mFrames[k] = outGuest.mFrames[WALK + 2];
				}
				// And with others, one of these pictures is only a big flash from their jets
				const auto getSolid = [&](int number)
				{
					const std::vector<uint8_t>& pixels = outGuest.mFrames[number].mPixels;
					return pixels.size() - (size_t)std::count(pixels.begin(), pixels.end(), (uint8_t)0);
				};
				int plain = ROLL;
				for (int k = ROLL + 1; k < NUM_FRAMES; ++k)
				{
					if (getSolid(k) > 0 && getSolid(k) < getSolid(plain))
						plain = k;
				}
				for (int k = ROLL; k < NUM_FRAMES; ++k)
				{
					if (getSolid(k) * 5 > getSolid(plain) * 6)
						outGuest.mFrames[k] = outGuest.mFrames[plain];
				}
				for (int k = 0; k < NUM_FRAMES; ++k)
				{
					// What's missing: another step, or just standing there
					if (outGuest.mFrames[k].mPixels.empty())
						outGuest.mFrames[k] = (k > WALK && k < ROLL) ? outGuest.mFrames[k - 1] : outGuest.mFrames[STAND];
				}
				return true;
			}

			std::string findValue(const std::vector<uint8_t>& data, const char* name)
			{
				// The first one of that name in "mod.json"
				Scanner scanner { (const char*)data.data(), (const char*)data.data() + data.size() };
				bool isNext = false;
				while (scanner.skip())
				{
					if (*scanner.mPos != '"')
					{
						++scanner.mPos;
						continue;
					}
					const std::string text = scanner.readText();
					if (isNext)
						return text;
					isNext = (text == name);
				}
				return std::string();
			}


			// ----- What's there -----

			struct Mod
			{
				std::string mFolder;			// Empty for pictures without the mod
				std::string mStamp;
				std::vector<Info> mGuests;
			};
			struct Shared
			{
				LightLock mLock;
				std::vector<Mod> mMods;
				std::string mStore;
				std::string mModsDirectory;
				bool mIsLoaded = false;
			};
			Shared gShared;
			bool gLockReady = false;
			Thread gThread = nullptr;
			volatile bool gIsRunning = false;
			volatile bool gStops = false;
			volatile bool gIsTaking = false;

			struct Locked
			{
				Locked()
				{
					if (!gLockReady)
					{
						LightLock_Init(&gShared.mLock);
						gLockReady = true;
					}
					LightLock_Lock(&gShared.mLock);
				}
				~Locked()  { LightLock_Unlock(&gShared.mLock); }
			};

			std::string getSource(uint32_t source)	{ return "pictures-" + std::to_string(source); }

			std::string getPath(const std::string& store, uint32_t id)
			{
				char name[24];
				snprintf(name, sizeof(name), "%08lx.guest", (unsigned long)id);
				return store + name;
			}

			std::vector<Mod> loadIndex(const std::string& store)
			{
				// A line for each mod: stamp and folder, then one for each of its guests, with a tab at the beginning
				std::vector<Mod> mods;
				std::vector<uint8_t> data;
				if (!readFile(store + INDEX_FILE, data, 256 * 1024))
					return mods;
				const std::string text(data.begin(), data.end());
				size_t start = 0;
				bool isFirst = true;
				while (start < text.length())
				{
					const size_t end = std::min(text.find('\n', start), text.length());
					const std::string line = text.substr(start, end - start);
					start = end + 1;
					if (isFirst)
					{
						if (line != INDEX_VERSION)
							return mods;
						isFirst = false;
						continue;
					}
					if (line.empty())
						continue;
					std::vector<std::string> parts;
					size_t from = (line[0] == '\t') ? 1 : 0;
					while (from <= line.length())
					{
						const size_t to = std::min(line.find('\t', from), line.length());
						parts.push_back(line.substr(from, to - from));
						from = to + 1;
					}
					if (line[0] == '\t')
					{
						if (mods.empty() || parts.size() < 3 || parts[0].empty())
							continue;
						Info info;
						info.mName = onlyPlain(parts[0], MAX_NAME);
						info.mMod = onlyPlain(parts[1], MAX_TEXT);
						info.mAuthor = onlyPlain(parts[2], MAX_TEXT);
						info.mId = getId(info.mName);
						info.mWithoutMod = mods.back().mFolder.empty();
						mods.back().mGuests.push_back(info);
					}
					else
					{
						Mod mod;
						mod.mStamp = parts[0];
						mod.mFolder = (parts.size() >= 2) ? parts[1] : std::string();
						mods.push_back(mod);
					}
				}
				return mods;
			}

			void saveIndex(const std::string& store, const std::vector<Mod>& mods)
			{
				std::string text = std::string(INDEX_VERSION) + "\n";
				for (const Mod& mod : mods)
				{
					text += mod.mStamp + "\t" + mod.mFolder + "\n";
					for (const Info& info : mod.mGuests)
						text += "\t" + info.mName + "\t" + info.mMod + "\t" + info.mAuthor + "\n";
				}
				writeFile(store + INDEX_FILE, text.data(), text.size());
			}

			std::string getStamp(const std::string& modDirectory)
			{
				struct stat info;
				if (stat((modDirectory + "mod.json").c_str(), &info) != 0)
					return std::string();
				char text[48];
				snprintf(text, sizeof(text), "%llx-%lx", (unsigned long long)info.st_mtime, (unsigned long)info.st_size);
				return text;
			}

			bool isInUse(const std::vector<Mod>& mods, uint32_t id)
			{
				for (const Mod& mod : mods)
				{
					for (const Info& info : mod.mGuests)
					{
						if (info.mId == id)
							return true;
					}
				}
				return false;
			}

			void storeGuests(std::vector<Guest>& guests, const std::string& store, std::vector<Mod>& mods, Mod& mod)
			{
				for (const Guest& guest : guests)
				{
					// The first mod with that character stays
					if (isInUse(mods, guest.mInfo.mId) || guest.mInfo.mId == getId("ESPIO") || guest.mInfo.mId == getId("TRIP"))
						continue;
					const std::vector<uint8_t> data = pack(guest);
					if (writeFile(getPath(store, guest.mInfo.mId), data.data(), data.size()))
						mod.mGuests.push_back(guest.mInfo);
				}
			}

			void loadOnce(const std::string& store)
			{
				Locked lock;
				if (gShared.mIsLoaded && gShared.mStore == store)
					return;
				gShared.mStore = store;
				gShared.mMods = loadIndex(store);
				gShared.mIsLoaded = true;
			}

			void look()
			{
				std::string store, directory;
				std::vector<Mod> mods;
				{
					Locked lock;
					store = gShared.mStore;
					directory = gShared.mModsDirectory;
					mods = gShared.mMods;
				}
				std::vector<std::string> folders;
				DIR* list = opendir(directory.c_str());
				if (nullptr == list)
					return;
				while (const dirent* entry = readdir(list))
				{
					const std::string name = entry->d_name;
					if (!name.empty() && name[0] != '.' && name.find('\t') == std::string::npos && folders.size() < 200)
						folders.push_back(name);
				}
				closedir(list);
				std::sort(folders.begin(), folders.end());

				bool hasChanged = false;
				const auto publish = [&]()
				{
					saveIndex(store, mods);
					Locked lock;
					gShared.mMods = mods;
				};
				// Those that are gone, or not the same anymore
				std::vector<uint32_t> gone;
				for (size_t k = 0; k < mods.size(); )
				{
					const Mod& mod = mods[k];
					if (mod.mFolder.empty() || (std::find(folders.begin(), folders.end(), mod.mFolder) != folders.end() && getStamp(directory + mod.mFolder + "/") == mod.mStamp))
					{
						++k;
						continue;
					}
					for (const Info& info : mod.mGuests)
						gone.push_back(info.mId);
					mods.erase(mods.begin() + k);
					hasChanged = true;
				}
				for (const std::string& folder : folders)
				{
					if (gStops)
						break;
					const std::string stamp = getStamp(directory + folder + "/");
					if (stamp.empty() || std::any_of(mods.begin(), mods.end(), [&folder](const Mod& mod) { return mod.mFolder == folder; }))
						continue;
					Mod mod;
					mod.mFolder = folder;
					mod.mStamp = stamp;
					try
					{
						std::vector<Guest> found = readMod(directory + folder + "/");
						storeGuests(found, store, mods, mod);
					}
					catch (const std::bad_alloc&)
					{
						// The mods that are on have it all. Next time, maybe
						RMX_LOG_INFO("Guests: not enough memory for the pictures of \"" << folder << "\"");
						continue;
					}
					for (const Info& info : mod.mGuests)
						RMX_LOG_INFO("Guests: " << info.mName << " from the mod \"" << folder << "\"");
					mods.push_back(mod);
					hasChanged = true;
					publish();
				}
				for (const uint32_t id : gone)
				{
					if (!isInUse(mods, id))
						remove(getPath(store, id).c_str());
				}
				if (hasChanged)
					publish();
			}

			void threadFunc(void*)
			{
				look();
				gIsRunning = false;
			}
		}


		uint32_t getId(const std::string& name)
		{
			uint32_t hash = 0x811c9dc5;
			for (const char ch : name)
				hash = (hash ^ (uint8_t)ch) * 0x01000193;
			return (hash == 0) ? 1 : hash;
		}

		std::string findName(const std::string& key, const std::string& modName)
		{
			const auto simplify = [](const std::string& text)
			{
				std::string result;
				for (const char ch : lowercase(text))
				{
					if (isalnum((unsigned char)ch))
						result += ch;
				}
				return result;
			};
			std::string own = lowercase(key);
			if (own.compare(0, 10, "character_") == 0)
				own.erase(0, 10);
			const bool isReplaced = (own == "sonic_" || own == "tails_" || own == "knuckles_");
			// The short ones have to be a word of their own, "Ray" is also in "array"
			const auto contains = [&](const std::string& text, const char* part)
			{
				if (strlen(part) > 4)
					return simplify(text).find(part) != std::string::npos;
				const std::string lower = lowercase(text);
				for (size_t at = lower.find(part); at != std::string::npos; at = lower.find(part, at + 1))
				{
					const size_t end = at + strlen(part);
					const bool starts = (at == 0 || !isalpha((unsigned char)lower[at - 1]) || (isupper((unsigned char)text[at]) && islower((unsigned char)text[at - 1])));
					const bool ends = (end >= lower.length() || !isalpha((unsigned char)lower[end]) || (isupper((unsigned char)text[end])));
					if (starts && ends)
						return true;
				}
				return false;
			};
			for (int round = isReplaced ? 1 : 0; round < 2; ++round)
			{
				for (const KnownName& known : KNOWN)
				{
					if (contains((round == 0) ? key : modName, known.mPart))
						return known.mName;
				}
			}
			// The mod's name without what doesn't belong to it
			static const char* const OTHERS[] = { "extra", "slot", "standalone", "character", "misc", "miscfit", "mod", "the", "a", "in", "for", "sonic", "3", "air", "s3air", "s3", "over", "modgen", "replaces", "playable", "sprites", "sprite", "refreshed", "ultimate" };
			std::string result;
			size_t start = 0;
			while (start < modName.length())
			{
				size_t end = start;
				while (end < modName.length() && isalnum((unsigned char)modName[end]))
					++end;
				const std::string word = modName.substr(start, end - start);
				const std::string lower = lowercase(word);
				if (!word.empty() && std::none_of(std::begin(OTHERS), std::end(OTHERS), [&lower](const char* other) { return lower == other; }) && (result.empty() || result.length() + 1 + word.length() <= MAX_NAME))
					result += (result.empty() ? "" : " ") + word;
				start = end + 1;
			}
			std::transform(result.begin(), result.end(), result.begin(), [](char ch) { return (char)toupper((unsigned char)ch); });
			result = onlyPlain(result, MAX_NAME);
			return (result.length() < 2) ? std::string() : result;
		}

		std::vector<Guest> readMod(const std::string& modDirectory)
		{
			std::vector<Guest> guests;
			std::vector<uint8_t> data;
			if (!readFile(modDirectory + "mod.json", data, MAX_JSON_SIZE))
				return guests;
			const std::string modName = findValue(data, "Name");
			const std::string author = findValue(data, "Author");
			data.clear();
			std::vector<Set> sets;
			collectSprites(modDirectory, "sprites/", sets, 0);

			// The complete ones, the best ones first: the usual look, and more pictures
			struct Candidate { const Set* mSet; int mBody; int mScore; std::string mName; };
			std::vector<Candidate> candidates;
			for (const Set& set : sets)
			{
				const std::string own = lowercase(set.mKey.substr(10));
				Candidate candidate { &set, (own == "tails_") ? 1 : (own == "knuckles_") ? 2 : 0, 0, std::string() };
				int count = 0;
				for (const uint8_t number : NUMBERS[candidate.mBody])
					count += (int)set.mEntries.count(number);
				if (count < NUM_FRAMES - 3 || set.mEntries.count(NUMBERS[candidate.mBody][STAND]) == 0)
					continue;
				candidate.mName = findName(set.mKey, modName);
				if (candidate.mName.empty())
					continue;
				candidate.mScore = (int)std::min<size_t>(set.mCount, 260) - (int)own.length();
				for (const char* variant : VARIANTS)
					candidate.mScore -= (own.find(variant) != std::string::npos) ? 400 : 0;
				// Like "character_amgal_galore_" in "Amy Galore"
				size_t start = 0;
				while (start < own.length())
				{
					const size_t end = std::min(own.find_first_of("_-", start), own.length());
					if (end - start >= 4 && lowercase(modName).find(own.substr(start, end - start)) != std::string::npos)
						candidate.mScore += 150;
					start = end + 1;
				}
				candidates.push_back(candidate);
			}
			std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) { return a.mScore > b.mScore; });
			for (const Candidate& candidate : candidates)
			{
				if ((int)guests.size() >= MAX_PER_MOD || gStops)
					break;
				if (std::any_of(guests.begin(), guests.end(), [&](const Guest& guest) { return guest.mInfo.mName == candidate.mName; }))
					continue;
				std::vector<Cut> cuts(NUM_FRAMES);
				for (int k = 0; k < NUM_FRAMES; ++k)
				{
					const auto it = candidate.mSet->mEntries.find(NUMBERS[candidate.mBody][k]);
					if (it != candidate.mSet->mEntries.end())
						cuts[k].mEntry = it->second;
				}
				std::vector<Cut> balls(NUM_FRAMES - ROLL);
				for (int k = 0; k < NUM_FRAMES - ROLL; ++k)
				{
					const auto it = candidate.mSet->mEntries.find(BALLS[k]);
					if (it != candidate.mSet->mEntries.end())
						balls[k].mEntry = it->second;
				}
				cuts.insert(cuts.end(), balls.begin(), balls.end());
				if (!cutOut(modDirectory, cuts))
					continue;
				// Some have a plain orb in between, for a flash
				const auto isPlain = [](const Cut& cut)
				{
					std::set<uint32_t> colors;
					for (const uint32_t pixel : cut.mPixels)
					{
						if ((pixel >> 24) >= 0x80)
							colors.insert(pixel);
					}
					return colors.size() <= 6;
				};
				for (int k = 0; k < NUM_FRAMES - ROLL; ++k)
				{
					const Cut& other = cuts[NUM_FRAMES + ((k == 0) ? 2 : 0)];
					if (isPlain(cuts[NUM_FRAMES + k]) && !isPlain(other))
						cuts[NUM_FRAMES + k] = other;
				}
				if (std::all_of(cuts.begin() + NUM_FRAMES, cuts.end(), isRound))
					std::copy(cuts.begin() + NUM_FRAMES, cuts.end(), cuts.begin() + ROLL);
				cuts.resize(NUM_FRAMES);
				Guest guest;
				if (!finish(cuts, guest))
					continue;
				guest.mInfo.mName = candidate.mName;
				if (candidate.mName == "SHADOW")
				{
					// Often still blue in the sheet, and only painted black by the mod's scripts
					for (uint32_t& color : guest.mPalette)
					{
						const int r = color & 0xff, g = (color >> 8) & 0xff, b = (color >> 16) & 0xff;
						if (b > r + 40 && b > g + 20)
							color = 0xff000000 | (uint32_t)(b * 2 / 7) * 0x010101;
					}
				}
				guest.mInfo.mId = getId(candidate.mName);
				guest.mInfo.mMod = onlyPlain(modName, MAX_TEXT);
				guest.mInfo.mAuthor = onlyPlain(author, MAX_TEXT);
				guests.push_back(guest);
			}
			return guests;
		}

		std::vector<uint8_t> pack(const Guest& guest)
		{
			// Magic, three texts, the colors, the pictures
			std::vector<uint8_t> data(MAGIC, MAGIC + 4);
			for (const std::string& text : { onlyPlain(guest.mInfo.mName, MAX_NAME), onlyPlain(guest.mInfo.mMod, MAX_TEXT), onlyPlain(guest.mInfo.mAuthor, MAX_TEXT) })
			{
				data.push_back((uint8_t)text.length());
				data.insert(data.end(), text.begin(), text.end());
			}
			data.push_back((uint8_t)(guest.mPalette.size() - 1));
			for (const uint32_t color : guest.mPalette)
			{
				for (int k = 0; k < 24; k += 8)
					data.push_back((uint8_t)(color >> k));
			}
			for (const Frame& frame : guest.mFrames)
			{
				data.push_back(frame.mWidth);
				data.push_back(frame.mHeight);
				for (const int16_t value : { frame.mOriginX, frame.mOriginY })
				{
					data.push_back((uint8_t)value);
					data.push_back((uint8_t)((uint16_t)value >> 8));
				}
				data.insert(data.end(), frame.mPixels.begin(), frame.mPixels.end());
			}
			return data;
		}

		bool unpack(const uint8_t* data, size_t size, Guest& outGuest)
		{
			size_t at = 4;
			const auto has = [&](size_t bytes)  { return at + bytes <= size; };
			if (size < 8 || memcmp(data, MAGIC, 4) != 0)
				return false;
			std::string texts[3];
			for (std::string& text : texts)
			{
				if (!has(1) || !has(1 + (size_t)data[at]))
					return false;
				text = onlyPlain(std::string((const char*)&data[at + 1], data[at]), MAX_TEXT);
				at += 1 + (size_t)data[at];
			}
			if (!has(1))
				return false;
			const size_t numColors = (size_t)data[at++] + 1;
			if (!has(numColors * 3))
				return false;
			Guest guest;
			guest.mInfo.mName = texts[0].substr(0, MAX_NAME);
			guest.mInfo.mMod = texts[1];
			guest.mInfo.mAuthor = texts[2];
			guest.mInfo.mId = getId(guest.mInfo.mName);
			for (size_t k = 0; k < numColors; ++k, at += 3)
				guest.mPalette.push_back((k == 0) ? 0 : (0xff000000 | data[at] | ((uint32_t)data[at + 1] << 8) | ((uint32_t)data[at + 2] << 16)));
			for (Frame& frame : guest.mFrames)
			{
				if (!has(6))
					return false;
				frame.mWidth = data[at];
				frame.mHeight = data[at + 1];
				frame.mOriginX = (int16_t)(data[at + 2] | (data[at + 3] << 8));
				frame.mOriginY = (int16_t)(data[at + 4] | (data[at + 5] << 8));
				at += 6;
				const size_t pixels = (size_t)frame.mWidth * frame.mHeight;
				if (frame.mWidth == 0 || frame.mHeight == 0 || frame.mWidth > MAX_SIZE || frame.mHeight > MAX_SIZE || std::abs(frame.mOriginX) > 2 * MAX_SIZE || std::abs(frame.mOriginY) > 2 * MAX_SIZE || !has(pixels))
					return false;
				frame.mPixels.assign(data + at, data + at + pixels);
				at += pixels;
				for (uint8_t& pixel : frame.mPixels)
					pixel = (pixel < numColors) ? pixel : 0;
			}
			if (guest.mInfo.mName.empty())
				return false;
			outGuest = guest;
			return true;
		}

		void refresh(const std::string& modsDirectory, const std::string& storeDirectory)
		{
			if (gIsRunning || gIsTaking)
				return;
			stop();
			mkdir(storeDirectory.substr(0, storeDirectory.length() - 1).c_str(), 0777);
			loadOnce(storeDirectory);
			{
				Locked lock;
				gShared.mModsDirectory = modsDirectory;
			}
			gStops = false;
			gIsRunning = true;
			s32 priority = 0x30;
			svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
			priority = std::min<s32>(priority + 1, 0x3f);
			gThread = threadCreate(threadFunc, nullptr, 0x10000, priority, 1, false);
			if (nullptr == gThread)
				gThread = threadCreate(threadFunc, nullptr, 0x10000, priority, -2, false);
			if (nullptr == gThread)
				gIsRunning = false;
		}

		void stop()
		{
			if (nullptr == gThread)
				return;
			gStops = true;
			threadJoin(gThread, U64_MAX);
			threadFree(gThread);
			gThread = nullptr;
			gStops = false;
		}

		bool isBusy()	{ return gIsRunning; }

		namespace
		{
			// Those who are always there
			const int NUM_BUILT_IN = 2;
			bool unpackBuiltIn(int index, Guest& outGuest)
			{
				outGuest = Guest();
				const bool success = (index == 0) ? unpack(espio_guest, (size_t)espio_guest_size, outGuest) : unpack(trip_guest, (size_t)trip_guest_size, outGuest);
				outGuest.mInfo.mIsBuiltIn = success;
				return success;
			}
		}

		std::vector<Info> getAll()
		{
			std::vector<Info> all;
			for (int k = 0; k < NUM_BUILT_IN; ++k)
			{
				Guest guest;
				if (unpackBuiltIn(k, guest))
					all.push_back(guest.mInfo);
			}
			{
				Locked lock;
				for (const Mod& mod : gShared.mMods)
					all.insert(all.end(), mod.mGuests.begin(), mod.mGuests.end());
			}
			std::sort(all.begin(), all.end(), [](const Info& a, const Info& b) { return a.mName < b.mName; });
			if (all.size() > MAX_GUESTS)
				all.resize(MAX_GUESTS);
			return all;
		}

		bool load(uint32_t id, Guest& outGuest)
		{
			for (int k = 0; k < NUM_BUILT_IN; ++k)
			{
				if (unpackBuiltIn(k, outGuest) && outGuest.mInfo.mId == id)
					return true;
			}
			outGuest = Guest();
			std::string path;
			{
				Locked lock;
				path = getPath(gShared.mStore, id);
			}
			std::vector<uint8_t> data;
			return readFile(path, data, 512 * 1024) && unpack(data.data(), data.size(), outGuest) && outGuest.mInfo.mId == id;
		}

		void prepare(const std::string& storeDirectory)
		{
			mkdir(storeDirectory.substr(0, storeDirectory.length() - 1).c_str(), 0777);
			loadOnce(storeDirectory);
		}

		bool hasPictures(uint32_t source)
		{
			Locked lock;
			return std::any_of(gShared.mMods.begin(), gShared.mMods.end(), [source](const Mod& mod)  { return mod.mFolder.empty() && mod.mStamp == getSource(source); });
		}

		void removePicturesFrom(uint32_t source)
		{
			std::vector<uint32_t> ids;
			{
				Locked lock;
				for (const Mod& mod : gShared.mMods)
				{
					if (mod.mFolder.empty() && mod.mStamp == getSource(source) && mod.mGuests.size() == 1)
						ids.push_back(mod.mGuests[0].mId);
				}
			}
			for (const uint32_t id : ids)
				removePictures(id);
		}

		int takePictures(const std::string& modDirectory, const std::string& storeDirectory, uint32_t source, const std::string& author, std::vector<std::string>* outStored)
		{
			std::vector<Guest> found = readMod(modDirectory);
			if (found.empty())
				return 0;
			// The look at the mods folder writes down all of them in the end, so not both at once
			while (gIsRunning)
				svcSleepThread(20 * 1000 * 1000LL);
			struct Taking
			{
				Taking()   { gIsTaking = true; }
				~Taking()  { gIsTaking = false; }
			};
			const Taking taking;
			prepare(storeDirectory);
			std::vector<Mod> mods;
			{
				Locked lock;
				mods = gShared.mMods;
			}
			// A newer version, maybe
			std::vector<Guest> added;
			for (Guest& guest : found)
			{
				for (size_t k = 0; k < mods.size(); )
				{
					const bool isOld = mods[k].mFolder.empty() && mods[k].mGuests.size() == 1 && mods[k].mGuests[0].mId == guest.mInfo.mId;
					if (isOld)
						mods.erase(mods.begin() + k);
					else
						++k;
				}
				Mod mod;
				mod.mStamp = getSource(source);
				guest.mInfo.mWithoutMod = true;
				if (guest.mInfo.mAuthor.empty())
					guest.mInfo.mAuthor = onlyPlain(author, MAX_TEXT);
				std::vector<Guest> one(1, guest);
				storeGuests(one, storeDirectory, mods, mod);
				if (!mod.mGuests.empty())
				{
					mods.push_back(mod);
					if (nullptr != outStored)
						outStored->push_back(guest.mInfo.mName);
				}
			}
			saveIndex(storeDirectory, mods);
			Locked lock;
			gShared.mMods = mods;
			return (int)found.size();
		}

		void removePictures(uint32_t id)
		{
			std::vector<Mod> mods;
			std::string store;
			bool isGone = false;
			{
				Locked lock;
				store = gShared.mStore;
				for (size_t k = 0; k < gShared.mMods.size(); ++k)
				{
					const Mod& mod = gShared.mMods[k];
					if (!mod.mFolder.empty() || mod.mGuests.size() != 1 || mod.mGuests[0].mId != id)
						continue;
					gShared.mMods.erase(gShared.mMods.begin() + k);
					isGone = true;
					break;
				}
				mods = gShared.mMods;
			}
			if (!isGone)
				return;
			saveIndex(store, mods);
			remove(getPath(store, id).c_str());
		}


		// ----- Looks -----

		namespace
		{
			struct Dye { const char* mName; uint8_t mColor[3]; };
			const Dye DYES[NUM_DYES] =
			{
				{ "", { 0, 0, 0 } },
				{ "red", { 208, 40, 48 } }, { "orange", { 240, 128, 32 } }, { "yellow", { 232, 200, 40 } }, { "green", { 48, 168, 56 } }, { "teal", { 24, 160, 168 } },
				{ "blue", { 56, 88, 224 } }, { "purple", { 136, 72, 208 } }, { "pink", { 240, 120, 184 } }, { "silver", { 160, 168, 184 } }, { "brown", { 144, 88, 48 } }
			};
			const char* const SILLY_NAMES[] =
			{
				"FREDERICK", "BARNABY", "GERTRUDE", "CLARENCE", "WINIFRED", "BARTHOLOMEW", "DORIS", "REGINALD", "GLADYS", "HUMPHREY",
				"PRUDENCE", "NIGEL", "ETHEL", "CORNELIUS", "BEATRICE", "ALOYSIUS", "MILDRED", "PERCIVAL", "EUNICE", "THADDEUS",
				"HORTENSE", "MORTIMER", "BLANCHE", "ARCHIBALD", "PHYLLIS", "CUTHBERT", "MURIEL", "ALGERNON", "IRMGARD", "ZEBEDEE",
				"KEVIN", "BRENDA", "GARY", "DEBORAH", "STEVE", "PAMELA", "DENNIS", "SHEILA", "TREVOR", "LINDA"
			};
			const int NUM_NAMES = (int)(sizeof(SILLY_NAMES) / sizeof(SILLY_NAMES[0]));

			struct OwnDyes { int mFirst = 0, mSecond = 0; bool mIsDark = false; };		// The ones that would look nearly like the original
			std::map<uint32_t, OwnDyes> gOwnDyes;
			struct Hsl { int mHue; int mRange; int mLuma; bool mIsPale; };		// Hue in degrees
			Hsl getHsl(uint32_t color)
			{
				const int r = color & 0xff;
				const int g = color >> 8 & 0xff;
				const int b = color >> 16 & 0xff;
				const int high = std::max(r, std::max(g, b));
				const int range = high - std::min(r, std::min(g, b));
				int hue = 0;
				if (range > 0)
					hue = (high == r) ? (g - b) * 60 / range : (high == g) ? (120 + (b - r) * 60 / range) : (240 + (r - g) * 60 / range);
				return { (hue + 360) % 360, range, (r * 5 + g * 8 + b * 3) / 16, range * 5 <= high * 4 };
			}
			int getHueDistance(int a, int b)
			{
				const int distance = std::abs(a - b) % 360;
				return std::min(distance, 360 - distance);
			}
			uint32_t roll(uint32_t& random)
			{
				random = random * 1103515245u + 12345u;
				return random >> 12;
			}
		}

		const char* getColor(const Look& look)
		{
			const auto it = gOwnDyes.find(look.mGuest);
			if (look.mDye != 0 && it != gOwnDyes.end())
			{
				if (it->second.mFirst == look.mDye)
					return it->second.mIsDark ? "white" : "black";
				if (it->second.mSecond == look.mDye)
					return it->second.mIsDark ? "black" : "white";
			}
			return DYES[std::max(0, std::min((int)look.mDye, NUM_DYES - 1))].mName;
		}

		std::string getName(const Look& look, const std::string& original)
		{
			if (look.mDye == 0 || look.mDye >= NUM_DYES)
				return original;
			static const uint32_t VECTOR = getId("VECTOR");
			// Neighboring colors never share a name, and there's one that everybody has to know: Frederick, the orange Vector
			const uint32_t first = (look.mGuest == VECTOR) ? (uint32_t)(NUM_NAMES * 7 - 14) : (look.mGuest % NUM_NAMES);
			return SILLY_NAMES[(first + look.mDye * 7) % NUM_NAMES];
		}

		void dye(Guest& guest, int dye)
		{
			if (dye <= 0 || dye >= NUM_DYES)
				return;
			static const uint32_t SHARE = 14;		// Percent
			std::vector<uint32_t> counts(guest.mPalette.size(), 0);
			std::vector<uint32_t> balls(guest.mPalette.size(), 0);
			uint32_t total = 0;
			for (const int number : { (int)STAND, (int)WALK, (int)ROLL })
			{
				for (const uint8_t pixel : guest.mFrames[number].mPixels)
				{
					if (pixel != 0 && pixel < counts.size())
					{
						++counts[pixel];
						++total;
					}
				}
			}
			// Rolled up, there's mostly fur to see, and no hat
			for (int number = ROLL; number < NUM_FRAMES; ++number)
			{
				for (const uint8_t pixel : guest.mFrames[number].mPixels)
				{
					if (pixel != 0 && pixel < balls.size())
						++balls[pixel];
				}
			}
			// The color with the most pixels, unless they're nearly black, white or gray
			uint32_t hues[36] = { 0 };
			uint32_t colorful = 0;
			for (size_t k = 1; k < counts.size(); ++k)
			{
				const Hsl color = getHsl(guest.mPalette[k]);
				if (color.mRange < 56)
					continue;
				// Dark brown is more often a hat, gloves or boots than their fur
				const bool isLeather = (color.mHue >= 15 && color.mHue <= 45 && color.mIsPale == false && color.mLuma < 115);
				hues[color.mHue / 10] += isLeather ? (balls[k] * 2) : (balls[k] * 3);
				colorful += counts[k];
			}
			int hue = -1;							// Gray ones
			if (colorful * 6 > total)
			{
				uint32_t best = 0;
				for (int k = 0; k < 36; ++k)
				{
					const uint32_t sum = hues[(k + 35) % 36] + hues[k] * 2 + hues[(k + 1) % 36];
					if (sum > best)
					{
						best = sum;
						hue = k * 10 + 5;
					}
				}
			}
			// Some of them are nearly all black or white, with a little bit of color: then that's not what makes them
			uint32_t mains = 0, darks = 0, lights = 0;
			for (size_t k = 1; k < counts.size(); ++k)
			{
				const Hsl color = getHsl(guest.mPalette[k]);
				if (hue >= 0 && color.mRange >= 32 && getHueDistance(color.mHue, hue) <= 24)
					mains += counts[k];
				else if (color.mRange < 56 && color.mLuma > 12)
					((color.mLuma < 100) ? darks : lights) += counts[k];
			}
			enum { COLOR, DARK, LIGHT } part = (hue >= 0) ? COLOR : DARK;
			if (hue >= 0 && mains * 100 < total * SHARE)
				part = (darks * 5 > lights * 4) ? DARK : LIGHT;
			// Chaos goes from cyan to violet where he's in the shadow: what's darker, just as cool, and there as much when rolled up is the same skin
			uint32_t ballTotal = 0;
			for (const uint32_t number : balls)
				ballTotal += number;
			uint64_t mainLumas = 0;
			uint32_t mainCounts = 0;
			for (size_t k = 1; k < counts.size(); ++k)
			{
				const Hsl color = getHsl(guest.mPalette[k]);
				if (hue >= 0 && color.mRange >= 32 && getHueDistance(color.mHue, hue) <= 24)
				{
					mainLumas += (uint64_t)color.mLuma * counts[k];
					mainCounts += counts[k];
				}
			}
			std::vector<bool> shades(counts.size(), false);
			for (size_t k = 1; k < counts.size() && part == COLOR && hue >= 170 && hue < 230 && mainCounts > 0; ++k)
			{
				const Hsl color = getHsl(guest.mPalette[k]);
				shades[k] = (color.mRange >= 32 && color.mHue > hue + 24 && color.mHue < 275 && color.mLuma <= (int)(mainLumas / mainCounts)
							 && balls[k] * 50 >= ballTotal && (uint64_t)balls[k] * total * 2 >= (uint64_t)counts[k] * ballTotal);
			}
			const auto isMain = [&](size_t number)
			{
				if (shades[number])
					return true;
				const Hsl color = getHsl(guest.mPalette[number]);
				if (part == LIGHT)
					return (color.mRange < 56 && color.mLuma >= 100);
				if (part == DARK)
					return (color.mRange < 56 && color.mLuma > 12 && color.mLuma < 150);
				if (color.mHue >= 10 && color.mHue <= 45 && getHueDistance(color.mHue, hue) > 8 && color.mRange < 150 && (color.mLuma > 125 || color.mIsPale))
					return false;					// That's the face of a red one, also where it's in the shadow
				return (color.mRange >= 32 && getHueDistance(color.mHue, hue) <= ((hue >= 220 && hue < 300) ? 32 : 24));		// From blue to purple, highlights often have another hue
			};
			uint64_t lumas = 0;
			uint64_t sums[3] = { 0, 0, 0 };
			uint32_t pixels = 0;
			for (size_t k = 1; k < counts.size(); ++k)
			{
				const Hsl color = getHsl(guest.mPalette[k]);
				if (isMain(k))
				{
					lumas += (uint64_t)color.mLuma * counts[k];
					for (int i = 0; i < 3; ++i)
						sums[i] += (uint64_t)(guest.mPalette[k] >> (i * 8) & 0xff) * counts[k];
					pixels += counts[k];
				}
			}
			const int middle = std::max((pixels > 0) ? (int)(lumas / pixels) : 1, 24);

			// The closest one to the original gets replaced
			int own = 0, second = 0;
			int closest = 0, next = 0;
			for (int k = 1; k < NUM_DYES && pixels > 0; ++k)
			{
				const Hsl color = getHsl(DYES[k].mColor[0] | (uint32_t)DYES[k].mColor[1] << 8 | (uint32_t)DYES[k].mColor[2] << 16);
				int distance = 0;
				for (int i = 0; i < 3; ++i)
					distance += std::abs((int)DYES[k].mColor[i] * std::max(middle, 60) / std::max(color.mLuma, 1) - (int)(sums[i] / pixels) * std::max(middle, 60) / middle);
				if (own == 0 || distance < closest)
				{
					second = own;
					next = closest;
					own = k;
					closest = distance;
				}
				else if (second == 0 || distance < next)
				{
					second = k;
					next = distance;
				}
			}
			if (next > 150)
				second = 0;							// That's different enough
			static const uint8_t BLACK[3] = { 62, 62, 84 };
			static const uint8_t WHITE[3] = { 232, 232, 240 };
			const bool isDark = (part == DARK && middle < 80);
			gOwnDyes[guest.mInfo.mId] = { own, second, isDark };
			const uint8_t* const paint = (dye == own) ? (isDark ? WHITE : BLACK) : (dye == second) ? (isDark ? BLACK : WHITE) : DYES[dye].mColor;
			for (size_t k = 1; k < counts.size(); ++k)
			{
				const Hsl color = getHsl(guest.mPalette[k]);
				if (!isMain(k))
					continue;
				// Darker towards black, brighter towards white
				uint32_t result = guest.mPalette[k] & 0xff000000;
				const int light = color.mLuma * (shades[k] ? 190 : 256) / middle;		// Another hue alone doesn't make it look darker any more
				for (int i = 0; i < 3; ++i)
				{
					const int target = paint[i];
					const int value = (light <= 256) ? (target * light / 256) : (target + (255 - target) * std::min(light - 256, 220) / 320);
					result |= (uint32_t)std::max(0, std::min(value, 255)) << (i * 8);
				}
				guest.mPalette[k] = result;
			}
		}

		std::vector<Look> cast(const std::vector<Look>& humans, const std::vector<uint32_t>& known, uint32_t seed)
		{
			std::vector<Look> looks(MAX_SEATS);
			std::vector<uint32_t> ids;
			for (const uint32_t id : known)
			{
				if (id != 0 && std::find(ids.begin(), ids.end(), id) == ids.end())
					ids.push_back(id);
			}
			std::sort(ids.begin(), ids.end());			// The order doesn't matter
			std::vector<std::string> names;
			const auto isTaken = [&](const Look& look)
			{
				int same = 0;
				for (const Look& other : looks)
				{
					if (other == look)
						return true;
					same += (other.mGuest == look.mGuest) ? 1 : 0;
				}
				return same >= 2 || (look.mDye != 0 && std::find(names.begin(), names.end(), getName(look, "")) != names.end());
			};
			const size_t numHumans = std::min(humans.size(), looks.size());
			for (size_t k = 0; k < numHumans; ++k)
			{
				if (std::find(ids.begin(), ids.end(), humans[k].mGuest) == ids.end())
					continue;
				looks[k] = humans[k];
				if (looks[k].mDye != 0)
					names.push_back(getName(looks[k], ""));
			}
			if (ids.empty())
				return looks;
			uint32_t random = seed * 2654435761u + 99;
			const uint32_t chance = (uint32_t)std::min(18 + (int)ids.size() * 6, 60);			// In percent. The crew wants to go, too
			for (size_t k = numHumans; k < looks.size(); ++k)
			{
				const bool comes = (roll(random) % 100 < chance);
				Look look;
				look.mGuest = ids[roll(random) % ids.size()];
				look.mDye = (roll(random) % 5 < 2) ? 0 : (uint8_t)(1 + roll(random) % (NUM_DYES - 1));
				if (!comes || isTaken(look))
					continue;
				looks[k] = look;
				if (look.mDye != 0)
					names.push_back(getName(look, ""));
			}
			return looks;
		}
	}
}

#endif
