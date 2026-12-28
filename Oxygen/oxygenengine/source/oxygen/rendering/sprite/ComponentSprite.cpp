/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/drawing/software/Blitter.h"
#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSPackedPicture.h"
	#include <condition_variable>
	#include <deque>
	#include <mutex>
	#include <3ds.h>
#endif


#if defined(PLATFORM_3DS)

namespace
{
	const size_t MAX_UNPACKED = 10 * 1024 * 1024;		// Bytes, if possible
	const uint32 KEPT_FRAMES = 3;						// At least: they can still be on the way to the screen

	// Two threads draw at the same time, and both can need the same sprite first
	std::mutex gUnpackMutex;
	std::vector<const ComponentSprite*> gUnpacked;
	size_t gUnpackedBytes = 0;
	std::atomic<uint32> gFrame(1);
}

ComponentSprite::~ComponentSprite()
{
	if (mIsUnpacked)
	{
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		gUnpackedBytes -= (size_t)mBitmap.getPixelCount() * 4;
		gUnpacked.erase(std::remove(gUnpacked.begin(), gUnpacked.end(), this), gUnpacked.end());
	}
}

void ComponentSprite::clear()
{
	accessBitmap().clear(0);
}

void ComponentSprite::pack()
{
	if (isStored() || mBitmap.empty())
		return;
	if (n3ds::packedpicture::pack((const uint32_t*)mBitmap.getData(), (size_t)mBitmap.getPixelCount(), mPacked))
	{
		mPackedSize = mBitmap.getSize();
		mBitmap.clear();
	}
}

bool ComponentSprite::loadLater(const std::wstring& filename)
{
	const int MIN_PIXELS = 320 * 200;		// Everything smaller could be needed in the middle of a level

	// Only what's really a file: those inside of a zip can't be read on any thread
	const std::string path = WString(filename).toStdString();
	FILE* file = fopen(path.c_str(), "rb");
	if (nullptr == file)
		return false;
	uint8 header[24];
	const bool success = (fread(header, 1, sizeof(header), file) == sizeof(header));
	fclose(file);
	static const uint8 SIGNATURE[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
	if (!success || memcmp(header, SIGNATURE, 8) != 0 || memcmp(&header[12], "IHDR", 4) != 0)
		return false;
	const uint32 width = ((uint32)header[16] << 24) | ((uint32)header[17] << 16) | ((uint32)header[18] << 8) | header[19];
	const uint32 height = ((uint32)header[20] << 24) | ((uint32)header[21] << 16) | ((uint32)header[22] << 8) | header[23];
	if (width == 0 || height == 0 || width > 4096 || height > 4096 || width * height < (uint32)MIN_PIXELS)
		return false;
	accessBitmap().clear();
	mPackedSize.set((int)width, (int)height);
	mFilename = path;
	return true;
}

void ComponentSprite::unpackBitmap() const
{
	if (mFilename.empty())
	{
		mBitmap.create(mPackedSize);
		if (!n3ds::packedpicture::unpack(mPacked, (uint32_t*)mBitmap.getData(), (size_t)mBitmap.getPixelCount()))
			mBitmap.clear(0);
		return;
	}

	bool success = false;
	try
	{
		std::vector<uint8> content;
		if (FILE* file = fopen(mFilename.c_str(), "rb"))
		{
			fseek(file, 0, SEEK_END);
			const long size = ftell(file);
			fseek(file, 0, SEEK_SET);
			if (size > 0)
			{
				content.resize((size_t)size);
				if (fread(&content[0], 1, content.size(), file) != content.size())
					content.clear();
			}
			fclose(file);
		}
		if (!content.empty())
		{
			MemInputStream stream(&content[0], (int)content.size());
			Bitmap::LoadResult loadResult;
			success = mBitmap.decode(stream, loadResult, "png") && !mBitmap.empty();
		}
	}
	catch (const std::bad_alloc&)
	{
		RMX_LOG_INFO("Sprites: no memory left for " << mFilename);
	}
	if (!success)
		mBitmap.create(1, 1, 0);		// Nothing to see then
}

const Bitmap& ComponentSprite::getBitmap() const
{
	if (!isStored())
		return mBitmap;

	mLastUse = gFrame.load();
	if (!mIsUnpacked)
	{
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		if (!mIsUnpacked)
		{
			unpackBitmap();
			gUnpacked.push_back(this);
			gUnpackedBytes += (size_t)mBitmap.getPixelCount() * 4;
			mIsUnpacked = true;
		}
	}
	return mBitmap;
}

Bitmap& ComponentSprite::accessBitmap()
{
	if (isStored())
	{
		getBitmap();
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		gUnpackedBytes -= (size_t)mBitmap.getPixelCount() * 4;
		gUnpacked.erase(std::remove(gUnpacked.begin(), gUnpacked.end(), this), gUnpacked.end());
		mIsUnpacked = false;
		std::vector<uint8>().swap(mPacked);
		mFilename.clear();
	}
	return mBitmap;
}

struct ComponentSprite::Packer::Internal
{
	static constexpr size_t MAX_WAITING = 4 * 1024 * 1024;		// Bytes

	std::mutex mMutex;
	// Only one thread may ever wait for each of them: libctru's can lose a signal if another thread starts waiting right then
	std::condition_variable mAdded;
	std::condition_variable mDone;
	std::deque<ComponentSprite*> mWaiting;		// The first one is the one in progress
	size_t mWaitingBytes = 0;
	bool mStop = false;
	Thread mThread = nullptr;

	static size_t getBytes(const ComponentSprite& sprite)  { return (size_t)sprite.mBitmap.getPixelCount() * 4; }

	static void packSafely(ComponentSprite& sprite)
	{
		try
		{
			sprite.pack();
		}
		catch (const std::bad_alloc&)
		{
			// Then it stays as it is
			std::vector<uint8>().swap(sprite.mPacked);
		}
	}

	static void run(void* parameter)
	{
		Internal& internal = *(Internal*)parameter;
		std::unique_lock<std::mutex> lock(internal.mMutex);
		while (true)
		{
			internal.mAdded.wait(lock, [&]() { return internal.mStop || !internal.mWaiting.empty(); });
			if (internal.mWaiting.empty())
				return;
			ComponentSprite& sprite = *internal.mWaiting.front();
			const size_t bytes = getBytes(sprite);
			lock.unlock();
			packSafely(sprite);
			lock.lock();
			internal.mWaiting.pop_front();
			internal.mWaitingBytes -= bytes;
			internal.mDone.notify_all();
		}
	}
};

ComponentSprite::Packer::~Packer()
{
	if (nullptr == mInternal)
		return;
	if (nullptr != mInternal->mThread)
	{
		{
			std::lock_guard<std::mutex> lock(mInternal->mMutex);
			mInternal->mStop = true;
			mInternal->mAdded.notify_all();
		}
		threadJoin(mInternal->mThread, U64_MAX);		// It does the rest first
		threadFree(mInternal->mThread);
	}
	delete mInternal;
}

void ComponentSprite::Packer::add(ComponentSprite& sprite)
{
	if (nullptr == mInternal)
	{
		// Only mods with such sprites need the thread
		mInternal = new Internal();
		s32 priority = 0x30;
		svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
		mInternal->mThread = threadCreate(Internal::run, mInternal, 0x8000, priority + 1, 2, false);
	}
	if (nullptr == mInternal->mThread)
	{
		Internal::packSafely(sprite);
		return;
	}

	const size_t bytes = Internal::getBytes(sprite);
	std::unique_lock<std::mutex> lock(mInternal->mMutex);
	mInternal->mDone.wait(lock, [&]() { return mInternal->mWaiting.empty() || mInternal->mWaitingBytes + bytes <= Internal::MAX_WAITING; });
	mInternal->mWaiting.push_back(&sprite);
	mInternal->mWaitingBytes += bytes;
	mInternal->mAdded.notify_all();
}

void ComponentSprite::Packer::wait()
{
	if (nullptr == mInternal || nullptr == mInternal->mThread)
		return;
	std::unique_lock<std::mutex> lock(mInternal->mMutex);
	mInternal->mDone.wait(lock, [&]() { return mInternal->mWaiting.empty(); });
}

size_t ComponentSprite::getMemoryUsage() const
{
	return mPacked.size() + (size_t)mBitmap.getPixelCount() * 4;
}

void ComponentSprite::updatePacked(bool memoryIsShort)
{
	const uint32 frame = ++gFrame;
	const size_t limit = memoryIsShort ? 0 : MAX_UNPACKED;
	if (gUnpackedBytes <= limit)
		return;

	std::lock_guard<std::mutex> lock(gUnpackMutex);
	// The ones that weren't used for the longest time go first
	std::sort(gUnpacked.begin(), gUnpacked.end(), [](const ComponentSprite* first, const ComponentSprite* second) { return first->mLastUse < second->mLastUse; });
	size_t count = 0;
	while (count < gUnpacked.size() && gUnpackedBytes > limit * 3 / 4)
	{
		const ComponentSprite& sprite = *gUnpacked[count];
		if (frame - sprite.mLastUse <= KEPT_FRAMES)
			break;
		gUnpackedBytes -= (size_t)sprite.mBitmap.getPixelCount() * 4;
		sprite.mBitmap.clear();
		sprite.mIsUnpacked = false;
		++count;
	}
	gUnpacked.erase(gUnpacked.begin(), gUnpacked.begin() + count);
}

size_t ComponentSprite::getUnpackedBytes()
{
	return gUnpackedBytes;
}

#else

void ComponentSprite::clear()
{
	mBitmap.clear(0);
}

#endif
