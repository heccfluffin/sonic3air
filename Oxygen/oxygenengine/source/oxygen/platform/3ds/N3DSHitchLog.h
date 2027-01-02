/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: whenever the game stands still for a moment, the log says what it was busy with. Bug reports come with the log, and a
*	"small freeze" can't be found in any other way: it depends on the SD card, the mods and the connection of that one console.
*	Costs next to nothing: two looks at the clock for each step. Only for the main thread.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace hitchlog
	{
		struct Step
		{
			char mName[48] = { 0 };
			int mMilliseconds = 0;
			int mDepth = 0;
		};

		constexpr int MAX_STEPS = 24;
		inline Step gSteps[MAX_STEPS];
		inline int gNumSteps = 0;
		inline int gDepth = 0;

		uint64 getTime();			// In milliseconds
		void watchFiles();			// Once at the start, on the main thread: waiting for the SD card shows up as steps as well, with the file's name
		void onRoundDone();			// Once per picture
		void addStep(const char* name, int milliseconds);

		// Put one at the start of a block; the name has to stay valid until its end
		class Scope
		{
		public:
			explicit Scope(const char* name) : mName(name), mStart(getTime()) { ++gDepth; }

			~Scope()
			{
				--gDepth;
				addStep(mName, (int)(getTime() - mStart));
			}

		private:
			const char* mName;
			uint64 mStart;
		};
	}
}

	#define N3DS_HITCH_STEP(name)	n3ds::hitchlog::Scope n3dsHitchScope(name)
	#define N3DS_HITCH_STEP2(name)	n3ds::hitchlog::Scope n3dsHitchScope2(name)		// A second one in the same block
#else
	#define N3DS_HITCH_STEP(name)
	#define N3DS_HITCH_STEP2(name)
#endif
