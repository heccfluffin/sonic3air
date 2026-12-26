/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/platform/3ds/N3DSProfiler.h"
#include "oxygen/rendering/software/SoftwareRenderer.h"
#include "oxygen/rendering/software/SoftwareBlur.h"
#if defined(PLATFORM_3DS)
	#include <3ds.h>
#endif
#include "oxygen/rendering/Geometry.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/application/Configuration.h"
#include "oxygen/application/EngineMain.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/drawing/software/BlitterHelper.h"

#if defined(PLATFORM_VITA)
	#include <psp2/kernel/clib.h>
#endif


// 3DS: the plane pixel writers as functions of their own, not inlined into "renderPlane": there, too many other values
// are in use, so the compiler reloaded the writers' constants from memory for every 4 pixels
#if defined(PLATFORM_3DS)
	#define PLANE_WRITER_INLINE __attribute__((noinline))
#else
	#define PLANE_WRITER_INLINE FORCE_INLINE
#endif

namespace detail
{
#if defined(PLATFORM_3DS)
	static volatile int gDarkSky = 0;		// See "setDarkSky"

	// The brightness decides more than the color, in dark reds
	static uint32 getDarkSkyColor(uint32 color, int strength)
	{
		const int r = (int)(color & 0xff);
		const int g = (int)((color >> 8) & 0xff);
		const int b = (int)((color >> 16) & 0xff);
		const int light = (r * 77 + g * 150 + b * 29) >> 8;
		const int newR = r + (((light * 130 + r * 40) / 256 + 6 - r) * strength) / 256;
		const int newG = g + (((light * 30 + g * 12) / 256 - g) * strength) / 256;
		const int newB = b + (((light * 34 + b * 20) / 256 + 4 - b) * strength) / 256;
		return (color & 0xff000000) | ((uint32)newB << 16) | ((uint32)newG << 8) | (uint32)newR;
	}
#endif

	class PixelBlockWriter
	{
	public:
		PixelBlockWriter(SoftwareRenderer::BufferedPlaneData& data, const PatternManager::CacheItem* patternCache) :
			mBufferedPlaneData(&data),
			mContent(&data.mContent[0]),
			mPatternCache(patternCache)
		{}

		void newLine(int lineNumber, int position, int paletteIndex)
		{
			finish();
			mLineNumber = lineNumber;
			mPosition = position;
			mPaletteIndex = paletteIndex;
			mLastPatternBits = 0xffff;
		}

		FORCE_INLINE void addPixels(int x, uint16 patternIndex, int pixels)
		{
			const PatternManager::CacheItem::Pattern& pattern = mPatternCache[patternIndex & 0x07ff].mFlipVariation[(patternIndex >> 11) & 3];
			uint8* dst = &mContent[mPosition + x];
			const uint8* srcPatternPixels = &pattern.mPixels[mPatternPixelOffset];
			memcpy(dst, srcPatternPixels, pixels);

			const uint16 patternBits = (patternIndex & 0xe000);		// Includes priority bit and atex
			if (mLastPatternBits != patternBits)
			{
				mLastPatternBits = patternBits;

				startBlock(x, patternIndex);
			}
			mCurrentNumPixels += pixels;
		}

		FORCE_INLINE void addPixels8(int x, uint16 patternIndex)
		{
			// Same as above, but with hardcoded "pixels == 8"
			const PatternManager::CacheItem::Pattern& pattern = mPatternCache[patternIndex & 0x07ff].mFlipVariation[(patternIndex >> 11) & 3];
			uint64* dst = (uint64*)&mContent[mPosition + x];
			const uint64* srcPatternPixels = (uint64*)&pattern.mPixels[mPatternPixelOffset];

		#if defined(PLATFORM_3DS)
			// Like on Vita: the destination is usually not aligned, and the 3DS faults on unaligned 64-bit loads / stores
			memcpy(dst, srcPatternPixels, sizeof(*dst));
		#elif !defined(PLATFORM_VITA)
			*dst = *srcPatternPixels;
		#else
			// This fixes a crash
			sceClibMemcpy(dst, srcPatternPixels, sizeof(*dst));
		#endif

			const uint16 patternBits = (patternIndex & 0xe000);		// Includes priority bit and atex
			if (mLastPatternBits != patternBits)
			{
				mLastPatternBits = patternBits;

				startBlock(x, patternIndex);
			}
			mCurrentNumPixels += 8;
		}

		// A run of full 8-pixel pattern lines, "count" patterns from "planeData": the same as "addPixels8" for each of them, but in
		// a function of its own (3DS: not inlined), where everything it needs stays in registers
		PLANE_WRITER_INLINE void addPixels8Run(int x, const uint16* planeData, int count)
		{
			static_assert(sizeof(PatternManager::CacheItem::Pattern) == 64, "Pattern size changed");
			const uint8* const cacheBase = (const uint8*)mPatternCache + mPatternPixelOffset;
			uint8* dst = &mContent[mPosition + x];
			uint16 lastPatternBits = mLastPatternBits;
			int numPixels = mCurrentNumPixels;
			for (int k = 0; k < count; ++k)
			{
				const uint16 patternIndex = planeData[k];
				const uint16 patternBits = (patternIndex & 0xe000);		// Includes priority bit and atex
				if (patternBits != lastPatternBits)
				{
					mCurrentNumPixels = numPixels;
					mLastPatternBits = patternBits;
					lastPatternBits = patternBits;
					startBlock(x + k * 8, patternIndex);
					numPixels = 0;
				}

				// The pattern's pixels for this line: cache item (256 bytes) of the pattern, its flip variation (64 bytes each)
				const uint8* src = cacheBase + ((size_t)(patternIndex & 0x07ff) << 8) + ((size_t)(patternIndex & 0x1800) >> 5);
				uint32 pixels0, pixels1;
				memcpy(&pixels0, src, 4);		// Single 32-bit loads and stores (the 3DS allows unaligned ones of these, not 64-bit)
				memcpy(&pixels1, src + 4, 4);
				memcpy(dst, &pixels0, 4);
				memcpy(dst + 4, &pixels1, 4);
				dst += 8;
				numPixels += 8;
			}
			mCurrentNumPixels = numPixels;
		}

		// Writes the pixel count of the current block (kept in "mCurrentNumPixels" while adding pixels, so it isn't written to
		// memory for every pattern); called at each new line, and needs to be called once at the end
		FORCE_INLINE void finish()
		{
			if (nullptr != mCurrentPixelBlock)
			{
				mCurrentPixelBlock->mNumPixels = mCurrentNumPixels;
				mCurrentPixelBlock = nullptr;
			}
		}

	private:
		FORCE_INLINE void startBlock(int x, uint16 patternIndex)
		{
			// Note: Done before adding the next block, which can move the blocks in memory
			finish();
			const uint16 patternBits = (patternIndex & 0xe000);
			mCurrentPixelBlock = &vectorAdd((patternBits & 0x8000) ? mBufferedPlaneData->mPrioBlocks : mBufferedPlaneData->mNonPrioBlocks);
			mCurrentPixelBlock->mStartCoords.set(x, mLineNumber);
			mCurrentPixelBlock->mLinearPosition = mPosition + x;
			mCurrentPixelBlock->mAtex = (patternIndex >> 9) & 0x30;
			mCurrentPixelBlock->mPaletteIndex = mPaletteIndex;
			mCurrentNumPixels = 0;
		}

	public:
		int mPatternPixelOffset = 0;

	private:
		SoftwareRenderer::BufferedPlaneData* mBufferedPlaneData = nullptr;
		uint8* mContent = nullptr;
		const PatternManager::CacheItem* mPatternCache = nullptr;

		int mLineNumber = 0;
		int mPosition = 0;
		int mDepthPosition = 0;
		int mPaletteIndex = 0;

		SoftwareRenderer::BufferedPlaneData::PixelBlock* mCurrentPixelBlock = nullptr;
		int mCurrentNumPixels = 0;
		uint16 mLastPatternBits = 0xffff;
	};

	// One plane pixel, unless transparent (color index 0 of a palette line)
	template<bool WRITE_DEPTH>
	FORCE_INLINE void writePlanePixel(const uint8* RESTRICT src, uint32* RESTRICT dstRGBA, uint8* RESTRICT dstDepth, const uint32* RESTRICT palette, int i)
	{
		const uint8 colorIndex = src[i];
		if (colorIndex & 0x0f)
		{
			dstRGBA[i] = palette[colorIndex];
			if (WRITE_DEPTH)
				dstDepth[i] = 0x80;
		}
	}

	// Like "writePlanePixels" below (without depth), but skipping groups of 4 pixels that are all covered by opaque pixels of
	// an occluding plane, which gets drawn on top of them later anyway (see "SoftwareRenderer::findPlaneOccluder")
	//  -> The occluder's content has the same layout as "src", so the same 4-byte alignment
	//  -> Pointers that move along instead of indices: fewer instructions per group on the 3DS' ARM11
	PLANE_WRITER_INLINE void writePlanePixelsOccluded(const uint8* RESTRICT src, const uint8* RESTRICT occluder, uint32* RESTRICT dstRGBA, const uint32* RESTRICT palette, int numPixels)
	{
		const uint8* const end = src + numPixels;

		// Single pixels until the source is 4-byte aligned
		const uint8* headEnd = src + std::min(numPixels, (int)((4 - ((size_t)src & 3)) & 3));
		for (; src < headEnd; ++src, ++occluder, ++dstRGBA)
		{
			if ((*occluder & 0x0f) == 0)
				writePlanePixel<false>(src, dstRGBA, nullptr, palette, 0);
		}

		// Groups of 4 pixels
		const uint8* const groupsEnd = src + ((end - src) & ~3);
		for (; src < groupsEnd; src += 4, occluder += 4, dstRGBA += 4)
		{
			const uint32 covering = *(const uint32*)__builtin_assume_aligned(occluder, 4) & 0x0f0f0f0f;
			const bool anyUncovered = (((covering - 0x01010101) & ~covering & 0x80808080) != 0);	// Any of the 4 bytes zero
			if (!anyUncovered)
				continue;

			const uint32 indices = *(const uint32*)__builtin_assume_aligned(src, 4);
			const uint32 nibbles = indices & 0x0f0f0f0f;
			const bool anyTransparent = (((nibbles - 0x01010101) & ~nibbles & 0x80808080) != 0);
			if (!anyTransparent)
			{
				const uint32 color0 = palette[indices & 0xff];
				const uint32 color1 = palette[(indices >> 8) & 0xff];
				const uint32 color2 = palette[(indices >> 16) & 0xff];
				const uint32 color3 = palette[indices >> 24];
				dstRGBA[0] = color0;
				dstRGBA[1] = color1;
				dstRGBA[2] = color2;
				dstRGBA[3] = color3;
			}
			else if (nibbles != 0)
			{
				writePlanePixel<false>(src, dstRGBA, nullptr, palette, 0);
				writePlanePixel<false>(src, dstRGBA, nullptr, palette, 1);
				writePlanePixel<false>(src, dstRGBA, nullptr, palette, 2);
				writePlanePixel<false>(src, dstRGBA, nullptr, palette, 3);
			}
		}

		// Remaining single pixels
		for (; src < end; ++src, ++occluder, ++dstRGBA)
		{
			if ((*occluder & 0x0f) == 0)
				writePlanePixel<false>(src, dstRGBA, nullptr, palette, 0);
		}
	}

	// For the plane that fills the screen instead of it being cleared (see "SoftwareRenderer::findFillingPlane"): like
	// "writePlanePixelsOccluded", but transparent pixels get the backdrop color; "occluder" may be null
	PLANE_WRITER_INLINE void writePlanePixelsFilling(const uint8* RESTRICT src, const uint8* RESTRICT occluder, uint32* RESTRICT dstRGBA, const uint32* RESTRICT palette, uint32 backdrop, int numPixels)
	{
		static const uint8 NO_OCCLUDER[4] = { 0, 0, 0, 0 };
		const int occluderStep = (nullptr == occluder) ? 0 : 1;
		if (nullptr == occluder)
			occluder = NO_OCCLUDER;		// Aligned enough: only read byte-wise, or as 32 bits below where "occluderStep" is 0

		const auto writePixel = [&](int i)
		{
			const uint8 colorIndex = src[i];
			dstRGBA[i] = (colorIndex & 0x0f) ? palette[colorIndex] : backdrop;
		};

		const uint8* const end = src + numPixels;

		// Single pixels until the source is 4-byte aligned
		const uint8* headEnd = src + std::min(numPixels, (int)((4 - ((size_t)src & 3)) & 3));
		for (; src < headEnd; ++src, occluder += occluderStep, ++dstRGBA)
		{
			if ((*occluder & 0x0f) == 0)
				writePixel(0);
		}

		// Groups of 4 pixels
		const uint8* const groupsEnd = src + ((end - src) & ~3);
		for (; src < groupsEnd; src += 4, occluder += occluderStep * 4, dstRGBA += 4)
		{
			if (occluderStep != 0)
			{
				const uint32 covering = *(const uint32*)__builtin_assume_aligned(occluder, 4) & 0x0f0f0f0f;
				const bool anyUncovered = (((covering - 0x01010101) & ~covering & 0x80808080) != 0);
				if (!anyUncovered)
					continue;
			}

			const uint32 indices = *(const uint32*)__builtin_assume_aligned(src, 4);
			const uint32 nibbles = indices & 0x0f0f0f0f;
			const bool anyTransparent = (((nibbles - 0x01010101) & ~nibbles & 0x80808080) != 0);
			if (!anyTransparent)
			{
				const uint32 color0 = palette[indices & 0xff];
				const uint32 color1 = palette[(indices >> 8) & 0xff];
				const uint32 color2 = palette[(indices >> 16) & 0xff];
				const uint32 color3 = palette[indices >> 24];
				dstRGBA[0] = color0;
				dstRGBA[1] = color1;
				dstRGBA[2] = color2;
				dstRGBA[3] = color3;
			}
			else
			{
				writePixel(0);
				writePixel(1);
				writePixel(2);
				writePixel(3);
			}
		}

		// Remaining single pixels
		for (; src < end; ++src, occluder += occluderStep, ++dstRGBA)
		{
			if ((*occluder & 0x0f) == 0)
				writePixel(0);
		}
	}

	// Writes plane pixels to the game screen: palette lookup for each pixel, skipping transparent ones (color index 0 of a palette line).
	// Same result as a simple per-pixel loop, but processes 4 pixels at once where possible:
	//  - The color indices of 4 pixels are read with a single aligned 32-bit load
	//  - If all 4 are opaque (the common case for backgrounds), they get written without per-pixel checks,
	//    which lets an in-order CPU like the 3DS's ARM11 overlap the loads instead of waiting on each one
	template<bool WRITE_DEPTH>
	PLANE_WRITER_INLINE void writePlanePixels(const uint8* RESTRICT src, uint32* RESTRICT dstRGBA, uint8* RESTRICT dstDepth, const uint32* RESTRICT palette, int numPixels)
	{
		const uint8* const end = src + numPixels;

		// Single pixels until the source is 4-byte aligned
		const uint8* headEnd = src + std::min(numPixels, (int)((4 - ((size_t)src & 3)) & 3));
		for (; src < headEnd; ++src, ++dstRGBA)
		{
			writePlanePixel<WRITE_DEPTH>(src, dstRGBA, dstDepth, palette, 0);
			if (WRITE_DEPTH)
				++dstDepth;
		}

		// Groups of 4 pixels
		const uint8* const groupsEnd = src + ((end - src) & ~3);
		for (; src < groupsEnd; src += 4, dstRGBA += 4)
		{
			const uint32 indices = *(const uint32*)__builtin_assume_aligned(src, 4);
			const uint32 nibbles = indices & 0x0f0f0f0f;
			const bool anyTransparent = (((nibbles - 0x01010101) & ~nibbles & 0x80808080) != 0);	// Checks if any of the 4 bytes is zero
			if (!anyTransparent)
			{
				const uint32 color0 = palette[indices & 0xff];
				const uint32 color1 = palette[(indices >> 8) & 0xff];
				const uint32 color2 = palette[(indices >> 16) & 0xff];
				const uint32 color3 = palette[indices >> 24];
				dstRGBA[0] = color0;
				dstRGBA[1] = color1;
				dstRGBA[2] = color2;
				dstRGBA[3] = color3;
				if (WRITE_DEPTH)
				{
					dstDepth[0] = 0x80;
					dstDepth[1] = 0x80;
					dstDepth[2] = 0x80;
					dstDepth[3] = 0x80;
				}
			}
			else if (nibbles != 0)
			{
				// Mix of transparent and opaque pixels
				writePlanePixel<WRITE_DEPTH>(src, dstRGBA, dstDepth, palette, 0);
				writePlanePixel<WRITE_DEPTH>(src, dstRGBA, dstDepth, palette, 1);
				writePlanePixel<WRITE_DEPTH>(src, dstRGBA, dstDepth, palette, 2);
				writePlanePixel<WRITE_DEPTH>(src, dstRGBA, dstDepth, palette, 3);
			}
			// Otherwise all 4 are transparent, nothing to do
			if (WRITE_DEPTH)
				dstDepth += 4;
		}

		// Remaining single pixels
		for (; src < end; ++src, ++dstRGBA)
		{
			writePlanePixel<WRITE_DEPTH>(src, dstRGBA, dstDepth, palette, 0);
			if (WRITE_DEPTH)
				++dstDepth;
		}
	}
}


#if defined(PLATFORM_3DS)
namespace
{
	// New 3DS: the thread on CPU core 2 that draws the lower half of the game screen (see "SoftwareRenderer::startBandRenderer")
	struct BandWorker
	{
		bool mTriedToStart = false;
		Thread mThread = nullptr;
		LightEvent mStart;
		LightEvent mDone;
		SoftwareRenderer* mRenderer = nullptr;
		const std::vector<Geometry*>* mGeometries = nullptr;
		int mMinY = 0;
		int mMaxY = 0;
	};
	BandWorker gBandWorker;

	void bandWorkerFunc(void*)
	{
		N3DS_PROFILE_IGNORE_THIS_THREAD();		// Its time is counted on the main thread, as the wait for it
		while (true)
		{
			LightEvent_Wait(&gBandWorker.mStart);
			gBandWorker.mRenderer->renderBand(*gBandWorker.mGeometries, gBandWorker.mMinY, gBandWorker.mMaxY);
			LightEvent_Signal(&gBandWorker.mDone);
		}
	}

	bool ensureBandWorker()
	{
		if (gBandWorker.mTriedToStart)
			return (nullptr != gBandWorker.mThread);
		gBandWorker.mTriedToStart = true;

		// Only on New 3DS, which has core 2 for the game (the old models are not supported anyway)
		bool isNew3DS = false;
		if (R_FAILED(APT_CheckNew3DS(&isNew3DS)) || !isNew3DS)
			return false;

		LightEvent_Init(&gBandWorker.mStart, RESET_ONESHOT);
		LightEvent_Init(&gBandWorker.mDone, RESET_ONESHOT);

		// Same priority as the main thread: above rmx's job workers on core 2 (like the sound synthesis), which have buffered audio
		// to spare and continue right after
		s32 priority = 0x30;
		svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
		gBandWorker.mThread = threadCreate(bandWorkerFunc, nullptr, 0x20000, priority, 2, true);
		RMX_LOG_INFO((nullptr != gBandWorker.mThread) ? "Software renderer: drawing half of the game screen on core 2" : "Software renderer: could not start a thread on core 2, drawing on one core");
		return (nullptr != gBandWorker.mThread);
	}
}
#endif


SoftwareRenderer::SoftwareRenderer(RenderParts& renderParts, DrawerTexture& outputTexture) :
	Renderer(RENDERER_TYPE_ID, renderParts, outputTexture)
{
}

SoftwareRenderer::~SoftwareRenderer()
{
#if defined(PLATFORM_3DS)
	delete mBandRenderer;	// The worker isn't running at this point: it only runs while "renderGameScreen" waits for it
#endif
}

void SoftwareRenderer::initialize()
{
	mGameResolution = Configuration::instance().mGameScreen;
	mGameScreenTexture.accessBitmap().create(mGameResolution.x, mGameResolution.y);
}

void SoftwareRenderer::reset()
{
	clearGameScreen();
}

void SoftwareRenderer::setGameResolution(const Vec2i& gameResolution)
{
	if (mGameResolution != gameResolution)
	{
		mGameResolution = gameResolution;
		mGameScreenTexture.accessBitmap().create(mGameResolution.x, mGameResolution.y);
	}
}

void SoftwareRenderer::clearGameScreen()
{
	mGameScreenTexture.accessBitmap().clear(0xff000000);
	mGameScreenTexture.bitmapUpdated();
}

void SoftwareRenderer::renderGameScreen(const std::vector<Geometry*>& geometries)
{
	startRendering();
	Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();

#if defined(PLATFORM_3DS)
	// New 3DS: the lower half gets drawn on core 2 at the same time
	if (startBandRenderer(geometries))
	{
		renderBand(geometries, 0, mGameResolution.y / 2);
		finishBandRenderer();
	}
	else
#endif
	{
		renderBand(geometries, 0, mGameResolution.y);
	}

	// Set alpha channel to 0xff to make sure nothing gets lost due to alpha test
	//  -> Not on the 3DS: nothing there uses the game screen's alpha (it's copied opaque, the GPU presenter has no alpha test
	//     and no blending, screenshots are RGB), so this would be a pass over every pixel for nothing
#if !defined(PLATFORM_3DS)
	{
		uint64* RESTRICT ptr = (uint64*)gameScreenBitmap.getData();
		uint64* RESTRICT end = ptr + gameScreenBitmap.getPixelCount() / 2;
		for (; ptr < end; ++ptr)
		{
			*ptr |= 0xff000000ff000000ull;
		}
	}
#endif

	mGameScreenTexture.bitmapUpdated();
}

#if defined(PLATFORM_3DS)
void SoftwareRenderer::setDarkSky(int strength)
{
	detail::gDarkSky = clamp(strength, 0, 256);
}
#endif

void SoftwareRenderer::renderBand(const std::vector<Geometry*>& geometries, int minY, int maxY)
{
#if defined(PLATFORM_3DS)
	// The second renderer's own render time limit starts now (see "progressRendering"; otherwise it would stop drawing)
	if (mIsBandRenderer)
		startRendering();
#endif
	Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();
	const Recti fullRect(0, 0, mGameResolution.x, mGameResolution.y);
	mBandRect.set(0, minY, mGameResolution.x, maxY - minY);
	mBandRect.intersect(fullRect);
	const bool fullBand = (mBandRect == fullRect);

	// Clear the screen
	//  -> 3DS: not needed when plane B gets drawn first over the whole screen, as it fills the screen itself then (with the
	//     backdrop color where it's transparent); clearing was a 358 KB memset every frame
	N3DS_PROFILE_BEGIN(SW_CLEAR);
	mBackdropColor = mRenderParts.getPaletteManager().getBackdropColor().getABGR32();	// Same as "Bitmap::clear" with a color
#if defined(PLATFORM_3DS)
	if (detail::gDarkSky > 0)
		mBackdropColor = detail::getDarkSkyColor(mBackdropColor, detail::gDarkSky);
	mCurrentViewport = mBandRect;
	mFillingPlane = findFillingPlane(geometries);
	if (nullptr == mFillingPlane)
	{
		if (fullBand)
		{
			gameScreenBitmap.clear(mBackdropColor);
		}
		else
		{
			for (int y = mBandRect.y; y < mBandRect.y + mBandRect.height; ++y)
				std::fill_n(gameScreenBitmap.getPixelPointer(0, y), mBandRect.width, mBackdropColor);
		}
	}

	// Only the part of the depth buffer that this band uses (it's 512 x 256), and only if anything was written to it
	//  -> Every frame draws the same band with this renderer, so nothing outside it was written either
	if (!mEmptyDepthBuffer)
	{
		const int width = std::min(mGameResolution.x, 0x200);
		const int endY = std::min(mBandRect.y + mBandRect.height, 0x100);
		for (int y = mBandRect.y; y < endY; ++y)
			memset(&mDepthBuffer[y * 0x200], 0, width);
	}
#else
	gameScreenBitmap.clear(mBackdropColor);
	memset(mDepthBuffer, 0, sizeof(mDepthBuffer));
#endif
	mEmptyDepthBuffer = true;
	N3DS_PROFILE_END(SW_CLEAR);

	mCurrentViewport = mBandRect;
	mFullViewport = fullBand;

	for (int i = 0; i < MAX_BUFFER_PLANE_DATA; ++i)
	{
		mBufferedPlaneData[i].mValid = false;
	}

	// Check if sprite masking needed
	//  -> Never in a split frame (see "startBandRenderer")
	const bool usingSpriteMask = isUsingSpriteMask(geometries);

	// Render geometries
	{
		uint16 lastRenderQueue = 0xffff;
		for (size_t i = 0; i < geometries.size(); ++i)
		{
			if (!progressRendering())
				break;

			const uint16 renderQueue = geometries[i]->mRenderQueue;
			if (usingSpriteMask && lastRenderQueue < 0x8000 && renderQueue >= 0x8000)
			{
				// Copy planes (needed for sprite masking)
				mGameScreenCopy = gameScreenBitmap;
			}

		#if defined(PLATFORM_3DS)
			renderGeometry(*geometries[i], findPlaneOccluder(geometries, i, usingSpriteMask));
		#else
			renderGeometry(*geometries[i]);
		#endif
			lastRenderQueue = renderQueue;
		}
	}
}

#if defined(PLATFORM_3DS)
bool SoftwareRenderer::startBandRenderer(const std::vector<Geometry*>& geometries)
{
	// Only for frames where the two halves don't depend on each other: no blur (which reads neighboring pixels) and no sprite
	// masking (which copies the whole screen in between)
	if (mIsBandRenderer || mGameResolution.y < 64)
		return false;
	for (const Geometry* geometry : geometries)
	{
		if (geometry->getType() == Geometry::Type::EFFECT_BLUR)
			return false;
	}
	if (isUsingSpriteMask(geometries))
		return false;
	if (!ensureBandWorker())
		return false;

	if (nullptr == mBandRenderer)
	{
		mBandRenderer = new SoftwareRenderer(mRenderParts, mGameScreenTexture);
		mBandRenderer->mIsBandRenderer = true;
	}
	mBandRenderer->mGameResolution = mGameResolution;	// Not via "setGameResolution": the game screen bitmap is this renderer's business

	// Things that get created or resolved on first use, which the two renderers must not do at the same time: here, before splitting
	for (const Geometry* geometry : geometries)
	{
		if (geometry->getType() == Geometry::Type::SPRITE)
		{
			const renderitems::SpriteInfo& spriteInfo = static_cast<const SpriteGeometry*>(geometry)->mSpriteInfo;
			if (spriteInfo.getType() == RenderItem::Type::PALETTE_SPRITE)
			{
				const renderitems::PaletteSpriteInfo& paletteSpriteInfo = static_cast<const renderitems::PaletteSpriteInfo&>(spriteInfo);
				if (paletteSpriteInfo.mUseUpscaledSprite && nullptr != paletteSpriteInfo.mCacheItem)
					static_cast<PaletteSprite*>(paletteSpriteInfo.mCacheItem->mSprite)->getUpscaledBitmap();
			}
		}
		else if (geometry->getType() == Geometry::Type::TEXTURED_RECT)
		{
			static_cast<const TexturedRectGeometry*>(geometry)->mDrawerTexture.accessBitmap();
		}
	}

	gBandWorker.mRenderer = mBandRenderer;
	gBandWorker.mGeometries = &geometries;
	gBandWorker.mMinY = mGameResolution.y / 2;
	gBandWorker.mMaxY = mGameResolution.y;
	LightEvent_Signal(&gBandWorker.mStart);
	return true;
}

void SoftwareRenderer::finishBandRenderer()
{
	N3DS_PROFILE_SCOPE(SW_BAND_WAIT);
	LightEvent_Wait(&gBandWorker.mDone);
}
#endif

void SoftwareRenderer::renderDebugDraw(int debugDrawMode, const Recti& rect)
{
	// TODO: This whole function and how GameView interacts with it, could be improved on (it's a bit of a mess...)

	Drawer& drawer = EngineMain::instance().getDrawer();
	Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();
	const Vec2i oldSize = gameScreenBitmap.getSize();

	// First render to palette bitmap
	static PaletteBitmap paletteBitmap;
	const bool highlightPrioPatterns = (FTX::keyState(SDLK_LSHIFT) != 0);
	mRenderParts.getPlaneManager().dumpAsPaletteBitmap(paletteBitmap, debugDrawMode, highlightPrioPatterns);

	const Vec2i bitmapSize = paletteBitmap.getSize();
	mGameScreenTexture.setupAsRenderTarget(bitmapSize.x, bitmapSize.y);
	gameScreenBitmap.create(bitmapSize);

	// Convert from palette bitmap to RGBA
	{
		const uint32* palette = mRenderParts.getPaletteManager().getMainPalette(0).getRawColors();
		const uint8* src = paletteBitmap.getData();
		uint32* dst = gameScreenBitmap.getData();

		for (int k = 0; k < paletteBitmap.getPixelCount(); ++k)
		{
			uint8 index = *src;
			if (index & 0x80)
			{
				*dst = 0xff000000 | ((palette[index & 0x7f] & 0x00fcfcfc) >> 2);
			}
			else
			{
				*dst = 0xff000000 | palette[index];
			}
			++src;
			++dst;
		}
	}
	mGameScreenTexture.bitmapUpdated();

	mCurrentViewport.set(0, 0, bitmapSize.x, bitmapSize.y);
	mFullViewport = true;

	drawer.setWindowRenderTarget(FTX::screenRect());
	drawer.setBlendMode(BlendMode::OPAQUE);
	drawer.drawUpscaledRect(RenderUtils::getLetterBoxRect(rect, (float)bitmapSize.x / (float)bitmapSize.y), mGameScreenTexture);
	drawer.performRendering();

	mGameScreenTexture.setupAsRenderTarget(oldSize.x, oldSize.y);
	gameScreenBitmap.create(oldSize.x, oldSize.y);
}

void SoftwareRenderer::renderGeometry(const Geometry& geometry, const PlaneGeometry* planeOccluder)
{
	switch (geometry.getType())
	{
		case Geometry::Type::UNDEFINED:
			break;	// This should never happen anyways

		case Geometry::Type::PLANE:
		{
			N3DS_PROFILE_SCOPE(SW_PLANES);
			renderPlane(static_cast<const PlaneGeometry&>(geometry), planeOccluder);
			break;
		}

		case Geometry::Type::SPRITE:
		{
			N3DS_PROFILE_SCOPE(SW_SPRITES);
		#if defined(PLATFORM_3DS) && defined(N3DS_PROFILER)
			// Time and count per sprite type, to see which kind of sprites the time goes to
			const SpriteGeometry& spriteGeometry = static_cast<const SpriteGeometry&>(geometry);
			const RenderItem::Type spriteType = spriteGeometry.mSpriteInfo.getType();
			const n3ds::profiler::Section typeSection = (spriteType == RenderItem::Type::VDP_SPRITE) ? n3ds::profiler::SW_SPR_VDP :
														(spriteType == RenderItem::Type::PALETTE_SPRITE) ? n3ds::profiler::SW_SPR_PALETTE :
														(spriteType == RenderItem::Type::COMPONENT_SPRITE) ? n3ds::profiler::SW_SPR_COMPONENT : n3ds::profiler::_NUM;
			if (typeSection != n3ds::profiler::_NUM)
			{
				n3ds::profiler::addCount((typeSection == n3ds::profiler::SW_SPR_VDP) ? n3ds::profiler::COUNT_SPR_VDP :
										 (typeSection == n3ds::profiler::SW_SPR_PALETTE) ? n3ds::profiler::COUNT_SPR_PALETTE : n3ds::profiler::COUNT_SPR_COMPONENT);
				n3ds::profiler::Scope typeScope(typeSection);
				renderSprite(spriteGeometry);
			}
			else
		#endif
			{
				renderSprite(static_cast<const SpriteGeometry&>(geometry));
			}
			break;
		}

		case Geometry::Type::RECT:
		{
			const RectGeometry& rg = static_cast<const RectGeometry&>(geometry);
			const Recti rect = Recti::getIntersection(rg.mRect, mCurrentViewport);
			N3DS_PROFILE_SCOPE(SW_RECTS);
			mBlitter.blitColor(Blitter::OutputWrapper(mGameScreenTexture.accessBitmap(), rect), rg.mColor, BlendMode::ALPHA);
			break;
		}

		case Geometry::Type::TEXTURED_RECT:
		{
			const TexturedRectGeometry& tg = static_cast<const TexturedRectGeometry&>(geometry);
			Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();

			Blitter::Options blitterOptions;
			blitterOptions.mBlendMode = BlendMode::ALPHA;
			blitterOptions.mTintColor = &tg.mTintColor;
			blitterOptions.mAddedColor = &tg.mAddedColor;

			N3DS_PROFILE_SCOPE(SW_TEXTURED);
			mBlitter.blitSprite(Blitter::OutputWrapper(mGameScreenTexture.accessBitmap(), mCurrentViewport), Blitter::SpriteWrapper(tg.mDrawerTexture.accessBitmap(), Vec2i()), tg.mRect.getPos(), blitterOptions);
			break;
		}

		case Geometry::Type::EFFECT_BLUR:
		{
			const EffectBlurGeometry& ebg = static_cast<const EffectBlurGeometry&>(geometry);
			Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();

			if (ebg.mBlurValue >= 1)
			{
				N3DS_PROFILE_SCOPE(SW_BLUR);
				SoftwareBlur::blurBitmap(gameScreenBitmap, ebg.mBlurValue);
			}
			break;
		}

		case Geometry::Type::VIEWPORT:
		{
			const ViewportGeometry& vg = static_cast<const ViewportGeometry&>(geometry);
			const Recti fullViewport(0, 0, mGameResolution.x, mGameResolution.y);
			mCurrentViewport = mBandRect;		// The whole game screen, or this renderer's half of it
			mCurrentViewport.intersect(vg.mRect);
			mFullViewport = (mCurrentViewport == fullViewport);
			break;
		}
	}
}

const PlaneGeometry* SoftwareRenderer::findPlaneOccluder(const std::vector<Geometry*>& geometries, size_t index, bool usingSpriteMask) const
{
	// For plane B without priority: plane A gets drawn on top of it later in this frame, both its parts (with and without
	// priority), so wherever plane A has an opaque pixel, plane B's pixel would only get overwritten. Plane B can skip those.
	//  -> Only if nothing in between could see plane B's pixels or change what plane A covers: no blur, no viewport change,
	//     no copy of the screen for sprite masking; and plane A's two parts are the same (same rect and scroll offsets),
	//     covering at least plane B's rect, and lay out every pixel there (no "no repeat" scrolling, which leaves gaps)
	const Geometry& geometry = *geometries[index];
	if (geometry.getType() != Geometry::Type::PLANE)
		return nullptr;
	const PlaneGeometry& planeB = static_cast<const PlaneGeometry&>(geometry);
	if (planeB.mPlaneIndex != PlaneManager::PLANE_B || planeB.mPriorityFlag)
		return nullptr;

	const PlaneGeometry* planeALow = nullptr;
	const PlaneGeometry* planeAHigh = nullptr;
	for (size_t k = index + 1; k < geometries.size(); ++k)
	{
		const Geometry& other = *geometries[k];
		if (other.getType() == Geometry::Type::EFFECT_BLUR || other.getType() == Geometry::Type::VIEWPORT)
			return nullptr;
		if (usingSpriteMask && planeB.mRenderQueue < 0x8000 && other.mRenderQueue >= 0x8000)
			return nullptr;
		if (other.getType() == Geometry::Type::PLANE)
		{
			const PlaneGeometry& plane = static_cast<const PlaneGeometry&>(other);
			if (plane.mPlaneIndex == PlaneManager::PLANE_A)
			{
				const PlaneGeometry*& slot = plane.mPriorityFlag ? planeAHigh : planeALow;
				if (nullptr == slot)
					slot = &plane;
				if (nullptr != planeALow && nullptr != planeAHigh)
					break;
			}
		}
	}
	if (nullptr == planeALow || nullptr == planeAHigh)
		return nullptr;
	if (planeALow->mScrollOffsets != planeAHigh->mScrollOffsets || planeALow->mActiveRect != planeAHigh->mActiveRect)
		return nullptr;

	const Recti& rectA = planeALow->mActiveRect;
	const Recti& rectB = planeB.mActiveRect;
	if (rectA.x > rectB.x || rectA.y > rectB.y || rectA.x + rectA.width < rectB.x + rectB.width || rectA.y + rectA.height < rectB.y + rectB.height)
		return nullptr;
	if (mRenderParts.getScrollOffsetsManager().getHorizontalScrollNoRepeat(planeALow->mScrollOffsets))
		return nullptr;
	return planeALow;
}

const PlaneGeometry* SoftwareRenderer::findFillingPlane(const std::vector<Geometry*>& geometries) const
{
	// Plane B without priority as the very first thing drawn, over the whole screen, laying out every pixel (no "no repeat"
	// scrolling): its pixels with priority are plane B with priority later, so here they get the backdrop color, like the
	// transparent ones
	if (geometries.empty() || geometries[0]->getType() != Geometry::Type::PLANE)
		return nullptr;
	const PlaneGeometry& plane = static_cast<const PlaneGeometry&>(*geometries[0]);
	if (plane.mPlaneIndex != PlaneManager::PLANE_B || plane.mPriorityFlag)
		return nullptr;
	const Recti& rect = plane.mActiveRect;
	if (rect.x > 0 || rect.y > 0 || rect.x + rect.width < mGameResolution.x || rect.y + rect.height < mGameResolution.y)
		return nullptr;
	if (mRenderParts.getScrollOffsetsManager().getHorizontalScrollNoRepeat(plane.mScrollOffsets))
		return nullptr;
	return &plane;
}

void SoftwareRenderer::renderPlane(const PlaneGeometry& geometry, const PlaneGeometry* occluder)
{
	const int bufferedPlaneDataIndex = prepareBufferedPlaneData(geometry);
	if (bufferedPlaneDataIndex < 0)
	{
		if (&geometry == mFillingPlane)
			mGameScreenTexture.accessBitmap().clear(mBackdropColor);	// The screen wasn't cleared, as this plane was meant to fill it
		return;
	}

	// Plane A's laid out tiles, if it covers this plane (see "findPlaneOccluder"); built now, plane A uses them later anyway
	const BufferedPlaneData* occluderData = nullptr;
	if (nullptr != occluder && !geometry.mPriorityFlag)
	{
		const int occluderIndex = prepareBufferedPlaneData(*occluder);
		if (occluderIndex >= 0 && occluderIndex != bufferedPlaneDataIndex)
			occluderData = &mBufferedPlaneData[occluderIndex];
	}

	Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();
	const PaletteManager& paletteManager = mRenderParts.getPaletteManager();

	// Write plane data to output
	{
		N3DS_PROFILE_SCOPE(SW_PLANE_WRITE);
		BufferedPlaneData& bufferedPlaneData = mBufferedPlaneData[bufferedPlaneDataIndex];

		const uint32* palettes[2] = { paletteManager.getMainPalette(0).getRawColors(), paletteManager.getMainPalette(1).getRawColors() };
	#if defined(PLATFORM_3DS)
		uint32 darkPalettes[2][0x40];
		// Also what belongs to the background, but is drawn with plane A, like the trees at the top in Mushroom Hill 2's boss fight
		// (the game puts these behind the queue 0x1800, so its own background blur works there)
		const bool isBackground = (geometry.mPlaneIndex == PlaneManager::PLANE_B) || (geometry.mPlaneIndex == PlaneManager::PLANE_A && !geometry.mPriorityFlag && geometry.mRenderQueue < 0x1800);
		const int darkSky = isBackground ? detail::gDarkSky : 0;
		if (darkSky > 0)
		{
			for (int index = 0; index < 2; ++index)
			{
				for (int k = 0; k < 0x40; ++k)
					darkPalettes[index][k] = detail::getDarkSkyColor(palettes[index][k], darkSky);
				palettes[index] = darkPalettes[index];
			}
		}
	#endif

		if (&geometry == mFillingPlane)
		{
			// This plane fills the screen (it wasn't cleared): every pixel, the ones with priority get the backdrop color for now
			for (const BufferedPlaneData::PixelBlock& block : bufferedPlaneData.mNonPrioBlocks)
			{
				const uint8* occluderContent = (nullptr == occluderData) ? nullptr : &occluderData->mContent[block.mLinearPosition];
				detail::writePlanePixelsFilling(&bufferedPlaneData.mContent[block.mLinearPosition], occluderContent, &gameScreenBitmap.getData()[block.mLinearPosition],
												&palettes[block.mPaletteIndex][block.mAtex], mBackdropColor, block.mNumPixels);
			}
			for (const BufferedPlaneData::PixelBlock& block : bufferedPlaneData.mPrioBlocks)
			{
				std::fill_n(&gameScreenBitmap.getData()[block.mLinearPosition], block.mNumPixels, mBackdropColor);
			}
			return;
		}

		const std::vector<BufferedPlaneData::PixelBlock>& blocks = geometry.mPriorityFlag ? bufferedPlaneData.mPrioBlocks : bufferedPlaneData.mNonPrioBlocks;
		for (const BufferedPlaneData::PixelBlock& block : blocks)
		{
			const uint8* RESTRICT src = &bufferedPlaneData.mContent[block.mLinearPosition];
			uint32* RESTRICT dstRGBA = &gameScreenBitmap.getData()[block.mLinearPosition];
			const uint32* RESTRICT paletteWithAtex = &palettes[block.mPaletteIndex][block.mAtex];

			// Note: The pixel count is copied into a local variable, as the compiler would otherwise reload it after every written pixel
			const int numPixels = block.mNumPixels;
			if (geometry.mPriorityFlag)
			{
				uint8* RESTRICT dstDepth = &mDepthBuffer[block.mStartCoords.x + block.mStartCoords.y * 0x200];
				detail::writePlanePixels<true>(src, dstRGBA, dstDepth, paletteWithAtex, numPixels);
			}
			else if (nullptr != occluderData)
			{
				detail::writePlanePixelsOccluded(src, &occluderData->mContent[block.mLinearPosition], dstRGBA, paletteWithAtex, numPixels);
			}
			else
			{
				detail::writePlanePixels<false>(src, dstRGBA, nullptr, paletteWithAtex, numPixels);
			}
		}

		if (!blocks.empty() && geometry.mPriorityFlag)
			mEmptyDepthBuffer = false;
	}
}

int SoftwareRenderer::prepareBufferedPlaneData(const PlaneGeometry& geometry)
{
	Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();

	Recti rect(0, 0, mGameResolution.x, mGameResolution.y);
	rect.intersect(geometry.mActiveRect);
	rect.intersect(mCurrentViewport);
	const int minX = rect.x;
	const int maxX = rect.x + rect.width;
	const int minY = rect.y;
	const int maxY = rect.y + rect.height;

	const PlaneManager& planeManager = mRenderParts.getPlaneManager();
	const ScrollOffsetsManager& scrollOffsetsManager = mRenderParts.getScrollOffsetsManager();
	const PaletteManager& paletteManager = mRenderParts.getPaletteManager();

	// Search for already setup buffered plane data fitting this geometry
	int foundFittingBufferedPlaneDataIndex = -1;
	for (int i = 0; i < MAX_BUFFER_PLANE_DATA; ++i)
	{
		const BufferedPlaneData& bufferedPlaneData = mBufferedPlaneData[i];
		if (bufferedPlaneData.mValid &&
			bufferedPlaneData.mPlaneIndex == geometry.mPlaneIndex &&
			bufferedPlaneData.mScrollOffsets == geometry.mScrollOffsets &&
			bufferedPlaneData.mActiveRect == geometry.mActiveRect)
		{
			foundFittingBufferedPlaneDataIndex = i;
			break;
		}
	}

	if (foundFittingBufferedPlaneDataIndex == -1)
	{
		// Find a free index
		for (int i = 0; i < MAX_BUFFER_PLANE_DATA; ++i)
		{
			if (!mBufferedPlaneData[i].mValid)
			{
				foundFittingBufferedPlaneDataIndex = i;
				break;
			}
		}
		RMX_CHECK(foundFittingBufferedPlaneDataIndex != -1, "No free buffered plane data structure found", return -1);

		BufferedPlaneData& bufferedPlaneData = mBufferedPlaneData[foundFittingBufferedPlaneDataIndex];
		bufferedPlaneData.mPlaneIndex = geometry.mPlaneIndex;
		bufferedPlaneData.mScrollOffsets = geometry.mScrollOffsets;
		bufferedPlaneData.mActiveRect = geometry.mActiveRect;
		bufferedPlaneData.mContent.resize(gameScreenBitmap.getPixelCount());
		bufferedPlaneData.mPrioBlocks.clear();
		bufferedPlaneData.mPrioBlocks.reserve(0x800);
		bufferedPlaneData.mNonPrioBlocks.clear();
		bufferedPlaneData.mNonPrioBlocks.reserve(0x800);

		const uint16* planeData = planeManager.getPlaneDataInVRAM(geometry.mPlaneIndex);
		const uint16 numPatternsPerLine = (geometry.mPlaneIndex <= PlaneManager::PLANE_A) ? planeManager.getPlayfieldSizeInPatterns().x : 64;
		const uint16* scrollOffsetsH = nullptr;
		const uint16* scrollOffsetsV = nullptr;
		uint16 scrollMaskH = 0xff;
		uint16 scrollMaskV = 0;
		bool scrollNoRepeat = false;

		if (geometry.mPlaneIndex == PlaneManager::PLANE_W)
		{
			thread_local uint16 wScrollOffsetX;		// Not shared between the two renderers of a split frame
			wScrollOffsetX = (uint16)scrollOffsetsManager.getPlaneWScrollOffset().x;
			scrollOffsetsH = &wScrollOffsetX;
			scrollMaskH = 0;
		}
		else
		{
			scrollOffsetsH = scrollOffsetsManager.getScrollOffsetsH(geometry.mScrollOffsets);
			scrollOffsetsV = scrollOffsetsManager.getScrollOffsetsV(geometry.mScrollOffsets);
			scrollMaskV = scrollOffsetsManager.getVerticalScrolling() ? 0x1f : 0;
			scrollNoRepeat = scrollOffsetsManager.getHorizontalScrollNoRepeat(geometry.mScrollOffsets);
		}
		const uint16 positionMaskH = planeManager.getPlayfieldSizeInPixels().x - 1;
		const uint16 positionMaskV = planeManager.getPlayfieldSizeInPixels().y - 1;
		const int16 verticalScrollOffsetBias = scrollOffsetsManager.getVerticalScrollOffsetBias();

		N3DS_PROFILE_SCOPE(SW_PLANE_BUILD);
		detail::PixelBlockWriter pixelBlockWriter(bufferedPlaneData, mRenderParts.getPatternManager().getPatternCache());

		for (int y = minY; y < maxY; ++y)
		{
			const int position = y * gameScreenBitmap.getWidth();
			pixelBlockWriter.newLine(y, position, (y < paletteManager.mSplitPositionY) ? 0 : 1);

			int vx = minX;
			if (nullptr != scrollOffsetsH)
				vx += (int16)scrollOffsetsH[y & scrollMaskH];

			int startX = minX;
			int endX = maxX;
			if (scrollNoRepeat)
			{
				if (vx > 0x0800)
				{
					startX += 0x1000 - vx;
					vx = 0;
				}
				else if (endX > startX + (positionMaskH - vx))
				{
					endX = startX + (positionMaskH - vx) + 1;
				}
				if (startX >= endX)
					continue;
			}

			if (scrollMaskV == 0)
			{
				// Optimized version of the code below in the else-block
				const int vy = ((nullptr == scrollOffsetsV) ? y : (y + scrollOffsetsV[0])) & positionMaskV;
				const uint16* planeDataForThisLine = &planeData[(vy / 8) * numPatternsPerLine];
				const int patternPixelBaseOffset = (vy & 0x07) * 8;

				// First few pixels until vx gets divisible by 8
				int x = startX;
				{
					vx &= positionMaskH;
					const uint16 patternIndex = planeDataForThisLine[vx / 8];
					const int vxMod8 = vx & 0x07;
					const int pixels = std::min(8 - vxMod8, endX - x);
					pixelBlockWriter.mPatternPixelOffset = patternPixelBaseOffset + vxMod8;
					pixelBlockWriter.addPixels(x, patternIndex, pixels);
					x += pixels;
					vx += pixels;
				}

				// Full blocks of 8 pixels
				pixelBlockWriter.mPatternPixelOffset = patternPixelBaseOffset;
				while (true)
				{
					vx &= positionMaskH;
					const int remainingVx = (positionMaskH - vx + 1);
					const int numPixels = std::min(remainingVx, endX - x) / 8 * 8;
					if (numPixels < 8)
						break;

					pixelBlockWriter.addPixels8Run(x, &planeDataForThisLine[vx / 8], numPixels / 8);
					x += numPixels;
					vx += numPixels;
				}

				// Remaining pixels on the right
				if (x < endX)
				{
					vx &= positionMaskH;
					const uint16 patternIndex = planeDataForThisLine[vx / 8];
					const int pixels = endX - x;
					pixelBlockWriter.addPixels(x, patternIndex, pixels);
				}
			}
			else
			{
				for (int x = startX; x < endX; )
				{
					vx &= positionMaskH;

					int vy;
					if (nullptr == scrollOffsetsV)
					{
						vy = y;
					}
					else
					{
						const int verticalScrollOffset = (scrollMaskV == 0) ? scrollOffsetsV[0] : scrollOffsetsV[((x - verticalScrollOffsetBias) >> 4) & scrollMaskV];
						vy = (y + verticalScrollOffset) & positionMaskV;
					}

					const uint16 patternIndex = planeData[(vx / 8) + (vy / 8) * numPatternsPerLine];
					const int vxMod8 = vx & 0x07;
					const int pixels = std::min(8 - vxMod8, endX - x);

					pixelBlockWriter.mPatternPixelOffset = vxMod8 + (vy & 0x07) * 8;
					pixelBlockWriter.addPixels(x, patternIndex, pixels);
					x += pixels;
					vx += pixels;
				}
			}
		}

		pixelBlockWriter.finish();
		bufferedPlaneData.mValid = true;
	}

	return foundFittingBufferedPlaneDataIndex;
}

void SoftwareRenderer::renderSprite(const SpriteGeometry& geometry)
{
	Bitmap& gameScreenBitmap = mGameScreenTexture.accessBitmap();

	switch (geometry.mSpriteInfo.getType())
	{
		case RenderItem::Type::VDP_SPRITE:
		{
			const renderitems::VdpSpriteInfo& sprite = static_cast<const renderitems::VdpSpriteInfo&>(geometry.mSpriteInfo);

			const PaletteManager& paletteManager = mRenderParts.getPaletteManager();
			const uint32* palettes[2] = { paletteManager.getMainPalette(0).getRawColors(), paletteManager.getMainPalette(1).getRawColors() };
			const PatternManager::CacheItem* patternCache = mRenderParts.getPatternManager().getPatternCache();

			const uint8 depthValue = (sprite.mPriorityFlag) ? 0x80 : 0;
			const bool useTintColor = (sprite.mTintColor != Color::WHITE || sprite.mAddedColor != Color::TRANSPARENT);

			Recti rect(sprite.mInterpolatedPosition.x, sprite.mInterpolatedPosition.y, sprite.mSize.x * 8, sprite.mSize.y * 8);
			rect = Recti::getIntersection(rect, mCurrentViewport);

			const int minX = rect.x;
			const int maxX = rect.x + rect.width;
			const int minY = rect.y;
			const int maxY = rect.y + rect.height;
			if (rect.width > 0 && rect.height > 0)
			{
				N3DS_PROFILE_COUNT_N(COUNT_SPR_VDP_PIXELS, rect.width * rect.height);
				if (useTintColor)
					N3DS_PROFILE_COUNT(COUNT_SPR_VDP_TINTED);
			}

			// Per row, the sprite is processed in segments of up to 8 pixels that lie in the same pattern (tile): the pattern lookup,
			// flipping and palette offset are the same for all pixels of a segment, so they're done once per segment instead of per pixel.
			//  -> Exactly the same result as doing everything per pixel (pixel positions inside the sprite are never negative, as the
			//     rect starts at the sprite position at the earliest, so "/ 8" and "% 8" are the same as ">> 3" and "& 7").
			const int spriteX = sprite.mInterpolatedPosition.x;
			const int spriteY = sprite.mInterpolatedPosition.y;
			const uint16 firstPattern = sprite.mFirstPattern;
			const bool flipX = (firstPattern & 0x0800) != 0;
			const bool flipY = (firstPattern & 0x1000) != 0;
			const int sizeX = sprite.mSize.x;
			const int sizeY = sprite.mSize.y;

			// Tinted sprites: the tint is the same for the whole sprite, and a pixel's color index can only be 0x00..0x3f (pattern pixels
			// are 0..15, plus the palette offset of up to 0x30), so the tinted colors of both palettes get calculated once per sprite here,
			// with exactly the same calculation as before, instead of again for every single pixel
			uint32 tintedColors[2][0x40];
			if (useTintColor)
			{
				for (int paletteIndex = 0; paletteIndex < 2; ++paletteIndex)
				{
					for (int colorIndex = 0; colorIndex < 0x40; ++colorIndex)
					{
						Color color = Color::fromABGR32(palettes[paletteIndex][colorIndex]);
						color.r = saturate(sprite.mAddedColor.r + color.r * sprite.mTintColor.r);
						color.g = saturate(sprite.mAddedColor.g + color.g * sprite.mTintColor.g);
						color.b = saturate(sprite.mAddedColor.b + color.b * sprite.mTintColor.b);
						color.a = saturate(sprite.mAddedColor.a + color.a * sprite.mTintColor.a);
						tintedColors[paletteIndex][colorIndex] = color.getABGR32();
					}
				}
			}

			for (int y = minY; y < maxY; ++y)
			{
				const int paletteIndex = (y < paletteManager.mSplitPositionY) ? 0 : 1;
				const uint32* palette = palettes[paletteIndex];
				const uint32* tintedPalette = tintedColors[paletteIndex];
				const uint8* depthRow = &mDepthBuffer[y * 0x200];
				uint32* dstRow = gameScreenBitmap.getPixelPointer(0, y);

				const int vy = y - spriteY;
				int patternY = vy >> 3;
				if (flipY)
					patternY = sizeY - patternY - 1;
				const int pixelRowOffset = (vy & 7) * 8;

				int x = minX;
				while (x < maxX)
				{
					const int segmentStart = x;
					const int vx = x - spriteX;
					const int pixelColumn = vx & 7;
					const int segmentEnd = std::min(x + (8 - pixelColumn), maxX);

					int patternX = vx >> 3;
					if (flipX)
						patternX = sizeX - patternX - 1;

					const uint16 patternIndex = firstPattern + patternY + patternX * sizeY;
					const PatternManager::CacheItem::Pattern& pattern = patternCache[patternIndex & 0x07ff].mFlipVariation[(patternIndex >> 11) & 3];
					const uint8* patternPixels = &pattern.mPixels[pixelRowOffset + pixelColumn];
					const uint8 atex = (uint8)((patternIndex >> 9) & 0x30);

					for (; x < segmentEnd; ++x)
					{
						// Depth test
						if (depthValue < depthRow[x])
							continue;

						const uint8 colorIndex = (uint8)(patternPixels[x - segmentStart] + atex);
						if (colorIndex & 0x0f)
						{
							uint32& dst = dstRow[x];
							if (useTintColor)
							{
								const uint32 src = tintedPalette[colorIndex];
								BlitterHelper::blendPixelAlpha((uint8*)&dst, (const uint8*)&src);
							}
							else
							{
								dst = palette[colorIndex];
							}
						}
					}
				}
			}
			break;
		}

		case RenderItem::Type::PALETTE_SPRITE:
		case RenderItem::Type::COMPONENT_SPRITE:
		{
			// Shared code for palette & component sprite rendering
			const renderitems::CustomSpriteInfoBase& spriteBase = static_cast<const renderitems::CustomSpriteInfoBase&>(geometry.mSpriteInfo);
			if (nullptr == spriteBase.mCacheItem)
				break;

			const bool isPaletteSprite = (geometry.mSpriteInfo.getType() == RenderItem::Type::PALETTE_SPRITE);

			const PaletteManager& paletteManager = mRenderParts.getPaletteManager();
			BitmapViewMutable<uint8> depthBufferView(mDepthBuffer, Vec2i(0x200, 0x100));	// Depth buffer uses a fixed size...

			// Build blitter options
			Blitter::Options blitterOptions;
			Vec4f tintColor = spriteBase.mTintColor;		// Using Vec4f instead of Color to prevent clamp into [0.0f, 1.0f]
			Vec4f addedColor = spriteBase.mAddedColor;
			{
				if (spriteBase.mUseGlobalComponentTint)
				{
					paletteManager.applyGlobalComponentTint(tintColor, addedColor);
				}

				const bool hasTransform = !spriteBase.mTransformation.isIdentity();
				if (hasTransform && isPaletteSprite)
					N3DS_PROFILE_COUNT(COUNT_SPR_PALETTE_TRANSFORMED);
				blitterOptions.mTransform = hasTransform ? *spriteBase.mTransformation.mMatrix : nullptr;
				blitterOptions.mInvTransform = hasTransform ? *spriteBase.mTransformation.mInverse : nullptr;
				blitterOptions.mSamplingMode = SamplingMode::POINT;
				blitterOptions.mBlendMode = spriteBase.mBlendMode;
				blitterOptions.mTintColor = (tintColor != Color::WHITE) ? &tintColor : nullptr;
				blitterOptions.mAddedColor = (addedColor != Color::TRANSPARENT) ? &addedColor : nullptr;
				blitterOptions.mDepthBuffer = (mEmptyDepthBuffer && !spriteBase.mPriorityFlag) ? nullptr : &depthBufferView;
				blitterOptions.mDepthTestValue = (spriteBase.mPriorityFlag) ? 0x80 : 0;
			}

			if (isPaletteSprite)
			{
				// Palette sprite specific code
				const renderitems::PaletteSpriteInfo& spriteInfo = static_cast<const renderitems::PaletteSpriteInfo&>(spriteBase);

				const PaletteSprite& paletteSprite = *static_cast<PaletteSprite*>(spriteInfo.mCacheItem->mSprite);
				const PaletteBitmap& paletteBitmap = spriteInfo.mUseUpscaledSprite ? paletteSprite.getUpscaledBitmap() : paletteSprite.getBitmap();
				const Blitter::IndexedSpriteWrapper spriteWrapper(paletteBitmap.getData(), paletteBitmap.getSize(), -paletteSprite.mOffset);

				const PaletteBase& primaryPalette = (nullptr == spriteInfo.mPrimaryPalette) ? paletteManager.getMainPalette(0) : *spriteInfo.mPrimaryPalette;
				const Blitter::PaletteWrapper paletteWrapper(primaryPalette.getRawColors() + spriteInfo.mAtex, primaryPalette.getSize() - spriteInfo.mAtex);

				// Handle screen palette split
				const int splitY = paletteManager.mSplitPositionY;
				if (splitY < mGameResolution.y)
				{
					const PaletteBase& secondaryPalette = (nullptr == spriteInfo.mSecondaryPalette) ? paletteManager.getMainPalette(1) : *spriteInfo.mSecondaryPalette;
					const Blitter::PaletteWrapper paletteWrapper2(secondaryPalette.getRawColors() + spriteInfo.mAtex, secondaryPalette.getSize() - spriteInfo.mAtex);

					Recti targetRect = Recti::getIntersection(mCurrentViewport, Recti(0, 0, mGameResolution.x, splitY));
					mBlitter.blitIndexed(Blitter::OutputWrapper(gameScreenBitmap, targetRect), spriteWrapper, paletteWrapper, spriteInfo.mInterpolatedPosition, blitterOptions);

					targetRect = Recti::getIntersection(mCurrentViewport, Recti(0, splitY, mGameResolution.x, mGameResolution.y - splitY));
					mBlitter.blitIndexed(Blitter::OutputWrapper(gameScreenBitmap, targetRect), spriteWrapper, paletteWrapper2, spriteInfo.mInterpolatedPosition, blitterOptions);
				}
				else
				{
					mBlitter.blitIndexed(Blitter::OutputWrapper(gameScreenBitmap, mCurrentViewport), spriteWrapper, paletteWrapper, spriteInfo.mInterpolatedPosition, blitterOptions);
				}
			}
			else
			{
				// Component sprite specific code
				const renderitems::ComponentSpriteInfo& spriteInfo = static_cast<const renderitems::ComponentSpriteInfo&>(spriteBase);

				const ComponentSprite& componentSprite = *static_cast<ComponentSprite*>(spriteInfo.mCacheItem->mSprite);
				const Blitter::SpriteWrapper spriteWrapper(componentSprite.getBitmap(), -componentSprite.mOffset);

			#if defined(PLATFORM_3DS)
				if (spriteInfo.mClipBottom < mGameResolution.y)
				{
					const Recti targetRect = Recti::getIntersection(mCurrentViewport, Recti(0, 0, mGameResolution.x, std::max(spriteInfo.mClipBottom, 0)));
					if (targetRect.width > 0 && targetRect.height > 0)
						mBlitter.blitSprite(Blitter::OutputWrapper(gameScreenBitmap, targetRect), spriteWrapper, spriteInfo.mInterpolatedPosition, blitterOptions);
				}
				else
			#endif
				mBlitter.blitSprite(Blitter::OutputWrapper(gameScreenBitmap, mCurrentViewport), spriteWrapper, spriteInfo.mInterpolatedPosition, blitterOptions);
			}

			if (spriteBase.mPriorityFlag)
				mEmptyDepthBuffer = false;
			break;
		}

		case RenderItem::Type::SPRITE_MASK:
		{
			// Overwrite sprites with plane rendering results in given rect
			const renderitems::SpriteMaskInfo& mask = static_cast<const renderitems::SpriteMaskInfo&>(geometry.mSpriteInfo);
			if (mask.mSize.x > 0 && mask.mSize.y > 0)
			{
				const int minX = clamp(mask.mInterpolatedPosition.x, 0, gameScreenBitmap.getWidth());
				const int maxX = clamp(mask.mInterpolatedPosition.x + mask.mSize.x, 0, gameScreenBitmap.getWidth());
				const int bytes = (maxX - minX) * 4;
				if (bytes > 0)
				{
					const int minY = clamp(mask.mInterpolatedPosition.y, 0, gameScreenBitmap.getHeight());
					const int maxY = clamp(mask.mInterpolatedPosition.y + mask.mSize.y, 0, gameScreenBitmap.getHeight());

					for (int line = minY; line < maxY; ++line)
					{
						const uint32 offset = minX + line * gameScreenBitmap.getWidth();
						memcpy(&gameScreenBitmap[offset], &mGameScreenCopy[offset], bytes);
					}
				}
			}
			break;
		}

		case RenderItem::Type::RECTANGLE:
		case RenderItem::Type::TEXT:
		case RenderItem::Type::VIEWPORT:
		case RenderItem::Type::INVALID:
			break;
	}
}
