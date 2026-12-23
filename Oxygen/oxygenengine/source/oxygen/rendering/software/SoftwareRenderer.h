/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/rendering/Renderer.h"
#include "oxygen/drawing/software/Blitter.h"

class PlaneGeometry;
class SpriteGeometry;
namespace detail
{
	class PixelBlockWriter;
}


class SoftwareRenderer : public Renderer
{
friend class detail::PixelBlockWriter;

public:
	static constexpr int8 RENDERER_TYPE_ID = 0x10;

public:
	SoftwareRenderer(RenderParts& renderParts, DrawerTexture& outputTexture);
	~SoftwareRenderer();

	virtual void initialize() override;
	virtual void reset() override;
	virtual void setGameResolution(const Vec2i& gameResolution) override;
	virtual void clearGameScreen() override;
	virtual void renderGameScreen(const std::vector<Geometry*>& geometries) override;
	virtual void renderDebugDraw(int debugDrawMode, const Recti& rect) override;

#if defined(PLATFORM_3DS)
	// For the Doom challenge: the background (only plane B and what's behind it) goes dark red, 0 is off and 256 all the way
	static void setDarkSky(int strength);
#endif

	// Draws the game screen's lines minY to maxY - 1 only (all of them for the whole game screen); public for the core 2 worker
	void renderBand(const std::vector<Geometry*>& geometries, int minY, int maxY);

private:
#if defined(PLATFORM_3DS)
	// New 3DS: a second renderer draws the lower half of the game screen on CPU core 2, at the same time as this one draws the upper half
	bool startBandRenderer(const std::vector<Geometry*>& geometries);
	void finishBandRenderer();
#endif

	void renderGeometry(const Geometry& geometry, const PlaneGeometry* planeOccluder = nullptr);
	void renderPlane(const PlaneGeometry& geometry, const PlaneGeometry* occluder = nullptr);
	int prepareBufferedPlaneData(const PlaneGeometry& geometry);		// Index in "mBufferedPlaneData", -1 if none is free
	const PlaneGeometry* findPlaneOccluder(const std::vector<Geometry*>& geometries, size_t index, bool usingSpriteMask) const;
	const PlaneGeometry* findFillingPlane(const std::vector<Geometry*>& geometries) const;
	void renderSprite(const SpriteGeometry& geometry);

private:
	Vec2i mGameResolution;
	Bitmap mGameScreenCopy;

	uint8 mDepthBuffer[0x20000] = { 0 };	// 512x256 pixels
	bool mEmptyDepthBuffer = true;			// Stays true until first non-zero depth value was written

	Recti mCurrentViewport;
	Recti mBandRect;		// The game screen lines this renderer draws: all of them, or half for a split frame (see "renderBand")
#if defined(PLATFORM_3DS)
	SoftwareRenderer* mBandRenderer = nullptr;	// Draws the lower half on core 2 (with its own buffers, writing to the same game screen)
	bool mIsBandRenderer = false;
#endif
	const PlaneGeometry* mFillingPlane = nullptr;	// Plane B drawn first over the whole screen: it fills the screen, instead of clearing it first
	uint32 mBackdropColor = 0;
	bool mFullViewport = true;

	struct BufferedPlaneData
	{
		struct PixelBlock
		{
			Vec2i mStartCoords;
			int mLinearPosition = 0;	// Linear position on screen / in content
			int mNumPixels = 0;			// Pixels of horizontal line
			uint8 mAtex = 0;
			uint8 mPaletteIndex = 0;
		};

		bool mValid = false;
		int mPlaneIndex = 0;
		int mScrollOffsets = 0;
		Recti mActiveRect;

		std::vector<uint8> mContent;
		std::vector<PixelBlock> mPrioBlocks;
		std::vector<PixelBlock> mNonPrioBlocks;
	};
	static const constexpr int MAX_BUFFER_PLANE_DATA = 8;
	BufferedPlaneData mBufferedPlaneData[MAX_BUFFER_PLANE_DATA];

	Blitter mBlitter;
};
