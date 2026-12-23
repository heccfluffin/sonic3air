/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: presenting frames with the PICA200 GPU (citro3d).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once


#include <stdint.h>


namespace n3ds
{
	namespace gpu
	{
		// Presents a finished frame on the top screen using the GPU, instead of SDL's CPU-side rotated copy.
		//  - "pixels" are in ABGR8888 (the software drawer's native format), "pitchBytes" is the size of one line in bytes
		//  - The frame gets scaled from width x height into the screen rect at targetX, targetY with size targetWidth x targetHeight,
		//    picking exactly the same source pixel for each target pixel as the software blitter's nearest-neighbor scaling;
		//    the rest of the screen is black
		//  - Returns false if the GPU path is not available (e.g. initialization failed, or unsupported sizes);
		//    the caller should then present via SDL
		bool present(const void* pixels, int width, int height, int pitchBytes, int targetX, int targetY, int targetWidth, int targetHeight);

		// Color the top screen gets multiplied with, e.g. warmer colors for the night mode; 255, 255, 255 for none
		void setTint(uint8_t red, uint8_t green, uint8_t blue);

		// For the Chaos Challenge: another color on top of that (like disco lights), and the picture mirrored or on its head
		void setEffects(uint32_t tint, bool flipX, bool flipY);		// Color as 0xAABBGGRR, white for none

		// Also for the Chaos Challenge, drawn by the GPU over the finished frame: anything the CPU draws over the game's picture costs
		// a lot more, as the frame then has to be put together by the CPU as well. Positions in pixels of the (unflipped) frame.
		void setLight(bool enabled, float centerX = 0.0f, float centerY = 0.0f, float radius = 0.0f);		// Everything dark outside of a circle
		void clearStreaks();
		void addStreak(float x, float y, float length);		// A thin white line, half transparent

		void setShake(float x, float y);		// The game's picture moved by some pixels
		void setSway(float angle, float wave = 0.0f, float phase = 0.0f);		// The game's picture turned by an angle, and wavy by some pixels; all 0 for none

		void setZoom(float zoom, float centerX = 0.0f, float centerY = 0.0f, float border = 0.0f);		// The game's picture enlarged around a position on the screen (from the top left); 1 for the usual size. The border is how much is black above and below it

		// A picture prepared once, up to 512 x 256 pixels in ABGR8888 with the colors already multiplied with their alpha. Parts of it get
		// drawn over the finished frame for as long as they are in the list. Pixels with an alpha of 0 add their color as light.
		static const int IMAGE_WIDTH = 512;
		static const int IMAGE_HEIGHT = 256;
		void setImage(const uint32_t* pixels, int width, int height);
		void clearImageParts();
		void addImagePart(int sourceX, int sourceY, int width, int height, float x, float y);

		struct ImagePart
		{
			float mSourceX = 0.0f, mSourceY = 0.0f, mSourceWidth = 0.0f, mSourceHeight = 0.0f;
			float mX = 0.0f, mY = 0.0f, mWidth = 0.0f, mHeight = 0.0f;		// Stretched to this size
			float mAlpha = 1.0f;
			bool mInWorld = false;			// At a place in the game's picture: goes along when that's mirrored or shaking
		};
		void addImagePart(const ImagePart& part);

		// Releases all GPU resources and shuts down citro3d; call before the graphics system (gfx) gets shut down on exit.
		// Presenting is not available anymore afterwards.
		void shutdown();
	}
}
