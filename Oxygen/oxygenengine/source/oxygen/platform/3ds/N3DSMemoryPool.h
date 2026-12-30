/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: more memory for the game than the 96 MB that fit into the 3DS's address range for the heap.
*
*	The New 3DS has a lot more, but the rest can only be "linear" memory (for the GPU and the sound), of which the game needs just a
*	little. So "new" takes large blocks from there, and everything else as well once the heap is full. Memory from "malloc" and
*	"memalign" (what the system's services share, stacks, C libraries) always stays in the heap.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstddef>
#include <cstdint>


namespace n3ds
{
	// Hands out parts of one piece of memory: free blocks are sorted by size (in a table with two levels, "TLSF"), so it's always quick
	class MemoryPool
	{
	public:
		constexpr MemoryPool() {}						// Constant, as "new" is used before any constructors run
		void setup(void* memory, size_t size);			// 8-byte aligned

		void* allocate(size_t size);					// 8-byte aligned. Null if there's no room for it
		void release(void* memory);
		inline bool contains(const void* memory) const	{ return ((const uint8_t*)memory - mBase) >= 0 && ((const uint8_t*)memory - mBase) < (ptrdiff_t)mSize; }

		inline size_t getSize() const		{ return mSize; }
		inline size_t getUsed() const		{ return mUsed; }
		size_t getLargestFree() const;					// The most that can be had in one piece
		bool isValid() const;							// For tests: goes through everything

	private:
		// All positions are offsets from the start; offset 0 is never a block's
		struct Block
		{
			uint32_t mPrevious;			// The one before it in memory, 0 for the first
			uint32_t mSize;				// With this header; the lowest bit is set if it's free
			uint32_t mNextFree;			// These two only if it's free, they're part of the memory given out otherwise
			uint32_t mPreviousFree;
		};
		static const uint32_t HEADER = 8;
		static const uint32_t SMALLEST = 16;
		static const uint32_t FREE = 1;
		static const int ROWS = 28;
		static const int COLUMNS = 8;

		inline Block& at(uint32_t offset) const		{ return *(Block*)(mBase + offset); }
		static void getPlace(uint32_t size, int& row, int& column);
		void addFree(uint32_t offset);
		void removeFree(uint32_t offset);
		uint32_t find(uint32_t size) const;

	private:
		uint8_t* mBase = nullptr;
		size_t mSize = 0;
		size_t mUsed = 0;
		uint32_t mRows = 0;						// Bits: which rows have anything
		uint8_t mColumns[ROWS] = { 0 };			// Bits: which columns in that row
		uint32_t mFirst[ROWS][COLUMNS] = { { 0 } };
	};

	namespace memorypool
	{
		// Before anything else runs. The second one is a part of the heap that "malloc" doesn't get: without it, large blocks end up between lots of
		// small ones there once the first is full, and what's free is only gaps too short for anything
		void startup(void* memory, size_t size, void* secondMemory, size_t secondSize);
		size_t getHeapSize();							// What's left for "malloc"
		size_t getSize();
		size_t getUsed();
		size_t getLargestFree();
		size_t getFailedSize();							// What the last "std::bad_alloc" was about

		void* allocate(size_t size);					// Behind "new" and "delete"
		void release(void* memory);

		// From libctru's linear memory, for whatever the GPU's DMA should read. Its functions aren't made for more than one thread, these are
		//  -> Bitmaps use them, too, see "Bitmap.cpp" of librmx
		void* allocateLinear(size_t size, size_t alignment, size_t keptFree = 0);
		bool releaseLinear(void* memory);				// False if it isn't from there
	}
}

#endif
