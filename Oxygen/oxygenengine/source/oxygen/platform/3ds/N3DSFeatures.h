/*
*	Nintendo 3DS port: switches for everything this port adds to the game (Options -> System).
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace features
	{
		enum class Feature
		{
			EXTRAS,				// All of the ones up to UPDATE_NOTICE at once: without it, it's just the game
			SONIC_GEAR,			// The radar button on the bottom screen, and all that's behind it
			CHALLENGES,			// Robotnik's daily challenges, the Chaos Challenge and the medal
			BANK_ALARM,
			RAIDS,				// Friends may send their badniks
			ROBOTNIK_PRANKS,	// Every 20 minutes, one of his own
			MADE_ACT_PRANKS,	// Also in the Act Machine, his and those of friends. Without it, they wait for the main game
			WAWARIO_MODE,		// He beats up every boss, to be the one instead. The only one that's off at first
			UPDATE_NOTICE,		// The little card in the main menu
			SAVE_BUTTONS,		// SAVE and LOAD on the bottom screen
			SCREENSHOTS,		// L + R
			CLIPS,				// And the 10 seconds before, for a bug report
			UPDATE_CHECK,		// Looks for a newer build every few hours
			_NUM
		};

		// Whether it's there right now; needs EXTRAS as well, except for the two buttons that aren't extras
		bool isOn(Feature feature);

		// The switch itself, for the options
		bool& getSwitch(Feature feature);

		void save();		// Writes the file only if something changed
	}
}

#endif
