/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: lightweight frame profiler.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

// Enabled only in 3DS builds configured with S3AIR_3DS_PROFILER (see build/_3ds/CMakeLists.txt).
// In all other builds, the macros below expand to nothing, so this header can be included anywhere.
//
// Every 2 seconds, average and worst-case time per frame of each section gets printed to the 3DS bottom screen
// and written to logfile.txt. Timing uses the hardware tick counter, so the overhead is a few cycles per section.

#if defined(__3DS__) && defined(N3DS_PROFILER)

#include <stdint.h>

namespace n3ds
{
	namespace profiler
	{
		enum Section
		{
			SIMULATION,		// Simulation::update: all game logic steps of this frame
			SCRIPTS,		//  - Script execution (lemonscript) inside the game logic steps
			UI_UPDATE,		// Menus / game delegate / GUI update
			AUDIO_MAIN,		// Audio update on the main thread
			RENDER,			// Application::render: everything drawn this frame, before presenting
			REFRESH,		//  - RenderParts refresh: emulated VDP state (planes, sprites, palettes) prepared for drawing
			GEOMETRY,		//  - Collecting & sorting geometries
			SW_RENDER,		//  - Software renderer: game screen
			SW_CLEAR,		//    - Clearing the game screen and depth buffer, and the final alpha fix-up
			SW_BAND_WAIT,	//    - Waiting for core 2 to finish drawing its half of the game screen (New 3DS)
			SW_PLANES,		//    - Planes (background layers)
			SW_PLANE_BUILD,	//      - Laying out the plane's tiles (8-bit color indices, once per plane and frame)
			SW_PLANE_WRITE,	//      - Writing its pixels to the game screen (palette lookup, per priority)
			SW_SPRITES,		//    - Sprites
			SW_SPR_VDP,		//      - Classic (VDP) sprites
			SW_SPR_PALETTE,	//      - Palette sprites (A.I.R.'s own indexed-color sprites)
			SW_SPR_COMPONENT,	//      - Component sprites (A.I.R.'s own true-color sprites)
			SW_BLUR,		//    - Blur effect
			SW_RECTS,		//    - Color rects (alpha-blended)
			SW_TEXTURED,	//    - Textured rects
			DRAWER,			//  - Software drawer: compositing, UI, text, scaling to the window
			DRAW_TEXT,		//    - Text
			DRAW_SPRITE,	//    - Sprites (UI graphics)
			DRAW_RECT,		//    - Rects: color fills and texture copies
			DRAW_UPSCALE,	//    - Upscaled game screen
			DRAW_OTHER,		//    - Other drawing (meshes)
			STILL_BLUR,		//  - Blurring the game screen behind menus
			PRESENT_REV,	// Presenting: byte order conversion of the window surface (twice)
			PRESENT_SDL,	// Presenting: SDL_UpdateWindowSurface (rotated copy to the 3DS framebuffer), or the GPU presenter:
			PRESENT_COPY,	//  - CPU: copying the frame into GPU-readable memory, and flushing the CPU cache
			PRESENT_UPLOAD,	//  - GPU upload: DMA transfer of the frame into the texture (waits until done)
			PRESENT_GPU_WAIT,	//  - Waiting for the GPU to finish drawing the previous frame
			PRESENT_SWAP_WAIT,	//  - Waiting for the previous frame's buffer swap (applied at the next screen refresh)
			WAIT,			// Frame cap wait
			PROFILER,		// The profiler's own reporting (bottom screen output, log file)
			_NUM
		};

		void beginSection(Section section);
		void endSection(Section section);
		void addSimulationStep();

		enum Counter
		{
			COUNT_SPR_VDP,
			COUNT_SPR_PALETTE,
			COUNT_SPR_COMPONENT,
			COUNT_SPR_VDP_PIXELS,			// Pixels covered by VDP sprites (after clipping)
			COUNT_SPR_VDP_TINTED,			// VDP sprites drawn with tint / added color (slow per-pixel color math)
			COUNT_SPR_PALETTE_TRANSFORMED,	// Palette sprites with a transformation (scaled / rotated)
			_NUM_COUNTERS
		};
		void addCount(Counter counter, uint32_t amount = 1);
		void setTargetStepRate(float stepsPerSecond);	// Simulation frequency, for the "game speed" display
		void addWorkerTicks(uint32_t ticks);	// Thread-safe, for audio job worker threads
		uint64_t getTicks();
		void endFrame();						// Call once per frame, right after presenting
		void showStartupInfo();					// Shows the build on the bottom screen while the game loads
		void showOnScreen();					// The bottom screen switched to the statistics: show them again from scratch
		void finish();							// On exit: writes the summary of the current area to the log (in the background)
		void ignoreThisThread();				// For other threads doing work timed on the main thread (the profiler isn't thread-safe)
		void waitForWriter(unsigned int maxMilliseconds);	// At the very end of the exit: waits until everything is written

		struct Scope
		{
			inline explicit Scope(Section section) : mSection(section)	{ beginSection(section); }
			inline ~Scope()												{ endSection(mSection); }
			Section mSection;
		};

		struct WorkerScope
		{
			inline WorkerScope() : mStart(getTicks())	{}
			inline ~WorkerScope()						{ addWorkerTicks((uint32_t)(getTicks() - mStart)); }
			uint64_t mStart;
		};
	}
}

#define N3DS_PROFILE_BEGIN(section)		n3ds::profiler::beginSection(n3ds::profiler::section)
#define N3DS_PROFILE_END(section)		n3ds::profiler::endSection(n3ds::profiler::section)
#define N3DS_PROFILE_SCOPE(section)		n3ds::profiler::Scope n3dsProfilerScope(n3ds::profiler::section)
#define N3DS_PROFILE_WORKER_SCOPE()		n3ds::profiler::WorkerScope n3dsProfilerWorkerScope
#define N3DS_PROFILE_SIMULATION_STEP()	n3ds::profiler::addSimulationStep()
#define N3DS_PROFILE_COUNT(counter)		n3ds::profiler::addCount(n3ds::profiler::counter)
#define N3DS_PROFILE_COUNT_N(counter, n)	n3ds::profiler::addCount(n3ds::profiler::counter, (uint32_t)(n))
#define N3DS_PROFILE_TARGET_STEP_RATE(x)	n3ds::profiler::setTargetStepRate(x)
#define N3DS_PROFILE_END_FRAME()		n3ds::profiler::endFrame()
#define N3DS_PROFILE_STARTUP_INFO()		n3ds::profiler::showStartupInfo()
#define N3DS_PROFILE_FINISH()			n3ds::profiler::finish()
#define N3DS_PROFILE_IGNORE_THIS_THREAD()	n3ds::profiler::ignoreThisThread()
#define N3DS_PROFILE_WAIT_FOR_WRITER()	n3ds::profiler::waitForWriter(3000)

#else

#define N3DS_PROFILE_BEGIN(section)
#define N3DS_PROFILE_END(section)
#define N3DS_PROFILE_SCOPE(section)
#define N3DS_PROFILE_WORKER_SCOPE()
#define N3DS_PROFILE_SIMULATION_STEP()
#define N3DS_PROFILE_COUNT(counter)
#define N3DS_PROFILE_COUNT_N(counter, n)
#define N3DS_PROFILE_TARGET_STEP_RATE(x)
#define N3DS_PROFILE_END_FRAME()
#define N3DS_PROFILE_STARTUP_INFO()
#define N3DS_PROFILE_FINISH()
#define N3DS_PROFILE_WAIT_FOR_WRITER()
#define N3DS_PROFILE_IGNORE_THIS_THREAD()

#endif
