/*
*	Nintendo 3DS port: switches for everything this port adds to the game (Options -> System).
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"

#include <stdio.h>
#include <string.h>


namespace n3ds
{
	namespace features
	{
		namespace
		{
			const char* FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_features.txt";
			const int NUM = (int)Feature::_NUM;
			const char* const KEYS[NUM] = { "extras", "sonic_gear", "challenges", "bank_alarm", "raids", "robotnik_pranks", "made_act_pranks", "wawario_mode", "update_notice", "save_buttons", "screenshots", "clips", "update_check" };
			bool gSwitches[NUM];
			bool gSaved[NUM];			// As last loaded / saved
			bool gLoaded = false;

			void load()
			{
				gLoaded = true;
				for (bool& on : gSwitches)
					on = true;
				gSwitches[(int)Feature::WAWARIO_MODE] = false;
				FILE* file = fopen(FILE_PATH, "r");
				if (nullptr != file)
				{
					char line[128];
					while (nullptr != fgets(line, sizeof(line), file))
					{
						char* value = strchr(line, '=');
						if (nullptr == value)
							continue;
						*value++ = 0;
						for (int k = 0; k < NUM; ++k)
						{
							if (strcmp(line, KEYS[k]) == 0)
								gSwitches[k] = (*value != '0');
						}
					}
					fclose(file);
				}
				memcpy(gSaved, gSwitches, sizeof(gSaved));
			}
		}

		bool& getSwitch(Feature feature)
		{
			if (!gLoaded)
				load();
			return gSwitches[(int)feature];
		}

		bool isOn(Feature feature)
		{
			return getSwitch(feature) && (feature >= Feature::SAVE_BUTTONS || getSwitch(Feature::EXTRAS));
		}

		void save()
		{
			if (!gLoaded || memcmp(gSaved, gSwitches, sizeof(gSaved)) == 0)
				return;
			std::string content;
			for (int k = 0; k < NUM; ++k)
				content += std::string(KEYS[k]) + (gSwitches[k] ? "=1\n" : "=0\n");
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(content.begin(), content.end()), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("3DS features: could not save " << FILE_PATH);
			});
			memcpy(gSaved, gSwitches, sizeof(gSaved));
		}
	}
}

#endif
