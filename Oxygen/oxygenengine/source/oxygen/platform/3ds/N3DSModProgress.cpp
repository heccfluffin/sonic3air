/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: progress of loading the mods (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSModProgress.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSSplash.h"
#include "oxygen/application/modding/ModManager.h"

#include <lemon/compiler/Compiler.h>

#include <3ds.h>
#include <algorithm>


namespace n3ds
{
	namespace modprogress
	{
		namespace
		{
			const uint64_t MILLISECOND = SYSCLOCK_ARM11 / 1000;
			const uint64_t DRAW_EACH = 200 * MILLISECOND;		// Drawing takes time as well
			// Where each part starts on the bar: pictures and scripts are what takes long
			const float STARTS[(int)Part::_NUM + 1] = { 0.0f, 0.5f, 0.54f, 0.58f, 1.0f };
			const char* const TEXTS[(int)Part::_NUM] = { "pictures", "data", "sounds", "scripts" };

			bool gActive = false;
			std::string gNote;
			std::string gName;
			Part gPart = Part::PICTURES;
			int gIndex = 0;
			uint32_t gPulses = 0;
			float gShown = 0.0f;			// Never goes back
			uint64_t gLastDrawn = 0;
			uint64_t gModStart = 0;
			uint64_t gRoundStart = 0;

			void draw()
			{
				const int count = std::max((int)ModManager::instance().getActiveMods().size(), 1);
				// Nobody knows how much there is in a mod, so its share fills up more and more slowly
				const float inside = 1.0f - 60.0f / (60.0f + (float)gPulses);
				const float part = std::min(((float)gIndex + inside) / (float)count, 1.0f);
				const float start = STARTS[(int)gPart];
				gShown = std::max(gShown, start + (STARTS[(int)gPart + 1] - start) * part);
				char line[64];
				snprintf(line, sizeof(line), "Mod %d of %d: %s", std::min(gIndex + 1, count), count, TEXTS[(int)gPart]);
				splash::showModProgress(gName.c_str(), line, gNote.c_str(), gShown, (int)((svcGetSystemTick() - gRoundStart) / (MILLISECOND * 1000)));
				gLastDrawn = svcGetSystemTick();
			}
		}

		void begin(const std::string& note)
		{
			gActive = true;
			gNote = note;
			gName.clear();
			gPart = Part::PICTURES;
			gIndex = 0;
			gPulses = 0;
			gShown = 0.0f;
			gRoundStart = svcGetSystemTick();
			lemon::Compiler::mProgressCallback = pulse;
			draw();
		}

		void end()
		{
			if (!gActive)
				return;
			gActive = false;
			lemon::Compiler::mProgressCallback = nullptr;
			RMX_LOG_INFO("Mods: this round took " << ((svcGetSystemTick() - gRoundStart) / MILLISECOND) << " ms");
			bottomscreen::redraw();
		}

		void onMod(Part part, uint64_t modHash)
		{
			gModStart = svcGetSystemTick();
			if (!gActive)
				return;
			const std::vector<Mod*>& mods = ModManager::instance().getActiveMods();
			for (size_t k = 0; k < mods.size(); ++k)
			{
				if (mods[k]->mLocalDirectoryHash != modHash)
					continue;
				gIndex = (int)k;
				gName = mods[k]->mDisplayName;
			}
			gPart = part;
			gPulses = 0;
			draw();
		}

		void onModDone(uint64_t modHash)
		{
			const uint64_t milliseconds = (svcGetSystemTick() - gModStart) / MILLISECOND;
			if (gActive && milliseconds >= 300)
				RMX_LOG_INFO("Mods: " << gName << ", " << TEXTS[(int)gPart] << ": " << milliseconds << " ms");
		}

		void pulse()
		{
			if (!gActive)
				return;
			++gPulses;
			if (svcGetSystemTick() - gLastDrawn >= DRAW_EACH)
				draw();
		}
	}
}

#endif
