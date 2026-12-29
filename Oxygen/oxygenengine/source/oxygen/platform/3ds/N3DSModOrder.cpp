/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: order of mods (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSModOrder.h"
#include "oxygen/platform/3ds/N3DSExtraSlots.h"
#include "oxygen/application/modding/Mod.h"
#include "oxygen/application/modding/ModManager.h"


namespace n3ds
{
	namespace modorder
	{
		namespace
		{
			// Unique IDs or display names. These mods check it only once an act starts, and then stay on an error screen; or they don't notice
			// that somebody else's character doesn't get animated
			struct Rule
			{
				const char* mAbove;
				const char* mBelow;
			};
			const Rule RULES[] =
			{
				{ "MetalMadnessMISC", "AmyGalorePlus" },
				{ "MetalMadnessMISC", "Amy Galore" },
				{ "MetalMadnessMISC", "Controls Unchained S3" },
				{ "MetalMadnessMISC", "Origins AIZ Intros" },
				{ "MetalMadnessMISC", "Characters Go Super Then Hyper" },
				{ "Characters Go Super Then Hyper", "AmyGalorePlus" },
				{ "Custom Zone Select + Useott's Extra Zones", "AmyGalorePlus" },
				{ "Cold Peaks Zone (CZS & UEZ)", "AmyGalorePlus" },
				{ "AmyGalorePlus", "Sonic 3 & Tenna" },
				{ "all-3d2d-shadow", "AmyGalorePlus" },
				{ "all-3d2d-shadow", "MetalMadnessMISC" },
				{ "all-3d2d-shadow", "Eggman-MISC" },
				{ "all-3d2d-shadow", "MISC-Ultimatemechasonic" },
				{ "all-3d2d-shadow", "FabChaotix Fang - MISCfit" },
				{ "all-3d2d-shadow", "Misc-cream" },

				// Above the Extra Character Framework, these two use parts of an older version of it that don't exist any more, and don't compile. Below it
				// everything runs, only that Act Select shows just the framework's characters then
				{ "extra-character-framework", "MISC-Ultimatemechasonic" },
				{ "extra-character-framework", "Misc-cream" },
			};

			bool isMod(const Mod& mod, const char* name)
			{
				return mod.mUniqueID == name || mod.mDisplayName == name;
			}

			// +1 if "other" has to be above "mod", -1 if below, 0 if that doesn't matter
			int getRelation(const Mod& mod, const Mod& other)
			{
				for (const Mod::OtherModInfo& info : mod.mOtherModInfos)
				{
					if (info.mIsConflict || (info.mRelativePriority == 0 && !info.mIsRequired))
						continue;
					if (ModManager::instance().findModByIDHash(info.mModIDHash) == &other)
						return (info.mRelativePriority > 0) ? 1 : -1;
				}
				for (const Rule& rule : RULES)
				{
					if (isMod(mod, rule.mAbove) && isMod(other, rule.mBelow))
						return -1;
				}

				// Character mods of other kinds only leave room for the ones of "Extra Slots Unlimited" if it's already there when they get compiled.
				// So it goes below everything that doesn't say something else itself
				if (mod.mUniqueID == extraslots::FRAMEWORK_ID)
				{
					for (const Mod::OtherModInfo& info : other.mOtherModInfos)
					{
						if (!info.mIsConflict && info.mRelativePriority > 0 && ModManager::instance().findModByIDHash(info.mModIDHash) == &mod)
							return 0;
					}
					return 1;
				}
				return 0;
			}
		}


		bool arrange(std::vector<Mod*>& mods)
		{
			// They could contradict each other, so it stops at some point
			bool anyChange = false;
			bool isDone = false;
			for (size_t tries = 0; tries < mods.size() * mods.size() && !isDone; ++tries)
			{
				isDone = true;
				for (size_t k = 0; k < mods.size() && isDone; ++k)
				{
					for (size_t index = 0; index < mods.size(); ++index)
					{
						const int relation = (index == k) ? 0 : getRelation(*mods[k], *mods[index]);
						if ((relation > 0 && index < k) || (relation < 0 && index > k))
						{
							// Directly before this one, or behind it, as it's one further to the front then
							Mod* other = mods[index];
							mods.erase(mods.begin() + index);
							mods.insert(mods.begin() + k, other);
							isDone = false;
							anyChange = true;
							break;
						}
					}
				}
			}
			return anyChange;
		}

		bool needsOthersFirst(const Mod& mod, const std::vector<const Mod*>& others)
		{
			for (const Mod::OtherModInfo& info : mod.mOtherModInfos)
			{
				if (!info.mIsRequired || info.mIsConflict || info.mRelativePriority > 0)
					continue;
				const Mod* needed = ModManager::instance().findModByIDHash(info.mModIDHash);
				if (nullptr != needed && std::find(others.begin(), others.end(), needed) != others.end())
					return true;
			}
			return false;
		}

		bool isTemplate(const Mod& mod)
		{
			// Those of the Standalone Characters Framework come in the same archive. A character made from one of them has an ID of its own
			static const char* const TEMPLATES[] = { "Standalone-Characters-Framework-Sonic-Template", "Standalone-Characters-Framework-Tails-Template", "Standalone-Characters-Framework-Knuckles-Template" };
			for (const char* name : TEMPLATES)
			{
				if (mod.mUniqueID == name)
					return true;
			}
			return false;
		}
	}
}

#endif
