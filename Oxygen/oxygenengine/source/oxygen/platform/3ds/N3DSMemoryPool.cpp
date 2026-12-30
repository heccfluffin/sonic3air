/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: more memory for the game (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMemoryPool.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <malloc.h>
#include <new>

#if !defined(N3DS_HOST_TEST)
	#include <3ds.h>

	extern "C" u32 __ctru_heap_size;		// From libctru
	extern "C" u32 __ctru_linear_heap;
	extern "C" u32 __ctru_linear_heap_size;
#endif


namespace n3ds
{
	void MemoryPool::setup(void* memory, size_t size)
	{
		// The first 8 bytes stay unused, so 0 means "none". A tiny block that's never free marks the end
		*this = MemoryPool();
		size &= ~(size_t)7;
		if (nullptr == memory || size < 1024 || size > 0x7fffffff)
			return;
		mBase = (uint8_t*)memory;
		mSize = size;
		const uint32_t end = (uint32_t)size - HEADER;
		at(8).mPrevious = 0;
		at(8).mSize = end - 8;
		at(end).mPrevious = 8;
		at(end).mSize = HEADER;
		addFree(8);
	}

	void MemoryPool::getPlace(uint32_t size, int& row, int& column)
	{
		// Rows are powers of 2 from 16 on, and each has 8 columns
		const int bits = 31 - __builtin_clz(size);
		row = bits - 4;
		column = (int)(size >> (bits - 3)) & 7;
	}

	void MemoryPool::addFree(uint32_t offset)
	{
		Block& block = at(offset);
		int row, column;
		getPlace(block.mSize, row, column);
		block.mSize |= FREE;
		block.mPreviousFree = 0;
		block.mNextFree = mFirst[row][column];
		if (block.mNextFree != 0)
			at(block.mNextFree).mPreviousFree = offset;
		mFirst[row][column] = offset;
		mRows |= (1u << row);
		mColumns[row] |= (uint8_t)(1 << column);
	}

	void MemoryPool::removeFree(uint32_t offset)
	{
		Block& block = at(offset);
		block.mSize &= ~FREE;
		if (block.mNextFree != 0)
			at(block.mNextFree).mPreviousFree = block.mPreviousFree;
		if (block.mPreviousFree != 0)
		{
			at(block.mPreviousFree).mNextFree = block.mNextFree;
			return;
		}
		int row, column;
		getPlace(block.mSize, row, column);
		mFirst[row][column] = block.mNextFree;
		if (block.mNextFree == 0)
		{
			mColumns[row] &= (uint8_t)~(1 << column);
			if (mColumns[row] == 0)
				mRows &= ~(1u << row);
		}
	}

	uint32_t MemoryPool::find(uint32_t size) const
	{
		// Everything in the places after its own is large enough
		int row, column;
		getPlace(size, row, column);
		const int ownRow = row;
		const int ownColumn = column;
		uint32_t columns = mColumns[row] & (0xfeu << column);
		if (columns == 0)
		{
			const uint32_t rows = mRows & (0xfffffffeu << row);
			if (rows != 0)
			{
				row = __builtin_ctz(rows);
				columns = mColumns[row];
			}
		}
		if (columns != 0)
			return mFirst[row][__builtin_ctz(columns)];

		// Else, some in its own place may be
		for (uint32_t offset = mFirst[ownRow][ownColumn]; offset != 0; offset = at(offset).mNextFree)
		{
			if (at(offset).mSize >= size)
				return offset;
		}
		return 0;
	}

	void* MemoryPool::allocate(size_t size)
	{
		if (size >= mSize)
			return nullptr;
		uint32_t needed = ((uint32_t)size + HEADER + 7) & ~7u;
		if (needed < SMALLEST)
			needed = SMALLEST;
		const uint32_t offset = find(needed);
		if (offset == 0)
			return nullptr;

		removeFree(offset);
		Block& block = at(offset);
		const uint32_t rest = block.mSize - needed;
		if (rest >= SMALLEST)
		{
			block.mSize = needed;
			const uint32_t restOffset = offset + needed;
			at(restOffset).mPrevious = offset;
			at(restOffset).mSize = rest;
			at(restOffset + rest).mPrevious = restOffset;
			addFree(restOffset);
		}
		mUsed += block.mSize;
		return mBase + offset + HEADER;
	}

	void MemoryPool::release(void* memory)
	{
		uint32_t offset = (uint32_t)((uint8_t*)memory - mBase) - HEADER;
		uint32_t size = at(offset).mSize;
		mUsed -= size;

		// Together with free neighbors
		const uint32_t next = offset + size;
		if (at(next).mSize & FREE)
		{
			removeFree(next);
			size += at(next).mSize;
		}
		const uint32_t previous = at(offset).mPrevious;
		if (previous != 0 && (at(previous).mSize & FREE))
		{
			removeFree(previous);
			size += at(previous).mSize;
			offset = previous;
		}
		at(offset).mSize = size;
		at(offset + size).mPrevious = offset;
		addFree(offset);
	}

	size_t MemoryPool::getLargestFree() const
	{
		if (mRows == 0)
			return 0;
		const int row = 31 - __builtin_clz(mRows);
		const int column = 31 - __builtin_clz((uint32_t)mColumns[row]);
		uint32_t largest = 0;
		for (uint32_t offset = mFirst[row][column]; offset != 0; offset = at(offset).mNextFree)
			largest = (at(offset).mSize & ~FREE) > largest ? (at(offset).mSize & ~FREE) : largest;
		return (largest > HEADER) ? (size_t)(largest - HEADER) : 0;
	}

	bool MemoryPool::isValid() const
	{
		if (nullptr == mBase)
			return true;
		size_t used = 0;
		size_t numFree = 0;
		uint32_t previous = 0;
		bool previousFree = false;
		uint32_t offset = 8;
		const uint32_t end = (uint32_t)mSize - HEADER;
		while (offset < end)
		{
			const Block& block = at(offset);
			const bool isFree = (block.mSize & FREE) != 0;
			const uint32_t size = block.mSize & ~FREE;
			if (block.mPrevious != previous || size < SMALLEST || (size & 7) != 0 || (isFree && previousFree))
				return false;
			if (isFree)
				++numFree;
			else
				used += size;
			previous = offset;
			previousFree = isFree;
			offset += size;
		}
		if (offset != end || at(end).mPrevious != previous || at(end).mSize != HEADER || used != mUsed)
			return false;
		for (int row = 0; row < ROWS; ++row)
		{
			if (((mRows >> row) & 1) != (mColumns[row] != 0 ? 1u : 0u))
				return false;
			for (int column = 0; column < COLUMNS; ++column)
			{
				if (((mColumns[row] >> column) & 1) != (mFirst[row][column] != 0 ? 1 : 0))
					return false;
				uint32_t before = 0;
				for (uint32_t k = mFirst[row][column]; k != 0; k = at(k).mNextFree)
				{
					int ownRow, ownColumn;
					getPlace(at(k).mSize & ~FREE, ownRow, ownColumn);
					if ((at(k).mSize & FREE) == 0 || ownRow != row || ownColumn != column || at(k).mPreviousFree != before || numFree-- == 0)
						return false;
					before = k;
				}
			}
		}
		return (numFree == 0);
	}


#if !defined(N3DS_HOST_TEST)

	namespace memorypool
	{
		namespace
		{
			// From this size on. Smaller blocks are quicker to get from the heap, and are most of them, but not most of the memory
			const size_t LARGE = 2 * 1024;

			// Pictures while they're being unpacked and the like. They come and go, so they have the second pool to themselves as long as that works
			const size_t VERY_LARGE = 64 * 1024;

			// What stays free in the heap, for sockets, threads, encryption and so on
			const size_t KEPT_HEAP = 10 * 1024 * 1024;
			// Something large, like a picture being unpacked, may not find a piece that's long enough, even if there's enough free in total. Then
			// the linear memory helps out, but some of it has to stay for the GPU and the sound
			const size_t LARGE_FOR_LINEAR = 64 * 1024;
			const size_t KEPT_LINEAR = 5 * 1024 * 1024;

			const uint32_t CHECK_INTERVAL = 8192;		// In small blocks, so not even a MB

			// Set up by "startup" before any constructors run, so nothing here may have one that needs to
			MemoryPool gPool;
			MemoryPool gSecondPool;
			LightLock gLock = 1;			// As after "LightLock_Init"
			LightLock gLinearLock = 1;
			std::atomic<uint32_t> gNumSmall(0);
			std::atomic<bool> gHeapNearlyFull(false);
			std::atomic<size_t> gFailedSize(0);

			void checkHeap()
			{
				const struct mallinfo info = mallinfo();
				gHeapNearlyFull = ((size_t)info.uordblks + KEPT_HEAP > getHeapSize());
			}

			void* allocateFromPool(size_t size)
			{
				LightLock_Lock(&gLock);
				MemoryPool& first = (size >= VERY_LARGE) ? gSecondPool : gPool;
				MemoryPool& second = (size >= VERY_LARGE) ? gPool : gSecondPool;
				void* result = first.allocate(size);
				if (nullptr == result)
					result = second.allocate(size);
				LightLock_Unlock(&gLock);
				return result;
			}
		}

		void startup(void* memory, size_t size, void* secondMemory, size_t secondSize)
		{
			LightLock_Init(&gLock);
			gPool.setup(memory, size);
			gSecondPool.setup(secondMemory, secondSize);
		}

		size_t getHeapSize()
		{
			return (size_t)__ctru_heap_size - gSecondPool.getSize();
		}

		size_t getSize()
		{
			return gPool.getSize() + gSecondPool.getSize();
		}

		size_t getUsed()
		{
			return gPool.getUsed() + gSecondPool.getUsed();
		}

		size_t getLargestFree()
		{
			LightLock_Lock(&gLock);
			const size_t result = std::max(gPool.getLargestFree(), gSecondPool.getLargestFree());
			LightLock_Unlock(&gLock);
			return result;
		}

		size_t getFailedSize()
		{
			return gFailedSize;
		}

		void* allocateLinear(size_t size, size_t alignment, size_t keptFree)
		{
			void* result = nullptr;
			LightLock_Lock(&gLinearLock);
			if (keptFree == 0 || linearSpaceFree() > size + keptFree)
				result = linearMemAlign(size, alignment);
			LightLock_Unlock(&gLinearLock);
			return result;
		}

		bool releaseLinear(void* memory)
		{
			// The pool can be in linear memory, too, but after the end of that heap. "linearFree" doesn't know what comes from there, and would
			// just do nothing
			if ((u32)memory - __ctru_linear_heap >= __ctru_linear_heap_size)
				return false;
			LightLock_Lock(&gLinearLock);
			linearFree(memory);
			LightLock_Unlock(&gLinearLock);
			return true;
		}

		void* allocate(size_t size)
		{
			if (size < LARGE && (++gNumSmall % CHECK_INTERVAL) == 0)
				checkHeap();
			const bool poolFirst = (size >= LARGE || gHeapNearlyFull);
			void* result = nullptr;
			if (poolFirst)
				result = allocateFromPool(size);
			if (nullptr == result)
				result = malloc((size > 0) ? size : 1);
			if (nullptr == result && !poolFirst)
				result = allocateFromPool(size);
			if (nullptr == result && size >= LARGE_FOR_LINEAR)
				result = allocateLinear(size, 16, KEPT_LINEAR);
			if (nullptr == result)
				gFailedSize = size;
			return result;
		}

		void release(void* memory)
		{
			if (gPool.contains(memory))
			{
				LightLock_Lock(&gLock);
				gPool.release(memory);
				LightLock_Unlock(&gLock);
			}
			else if (gSecondPool.contains(memory))
			{
				LightLock_Lock(&gLock);
				gSecondPool.release(memory);
				LightLock_Unlock(&gLock);
			}
			else if (!releaseLinear(memory))
			{
				free(memory);
			}
		}
	}

#endif
}


#if !defined(N3DS_HOST_TEST)

// All of the others (for arrays, "nothrow", with a size) use these two. Those for more than 8-byte alignment have the heap to themselves
void* operator new(std::size_t size)
{
	while (true)
	{
		void* result = n3ds::memorypool::allocate(size);
		if (nullptr != result)
			return result;
		const std::new_handler handler = std::get_new_handler();
		if (nullptr == handler)
			throw std::bad_alloc();
		handler();
	}
}

void operator delete(void* memory) noexcept
{
	if (nullptr != memory)
		n3ds::memorypool::release(memory);
}

#endif

#endif
