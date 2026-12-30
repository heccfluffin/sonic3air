#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Wawario's diss tracks for the meetings of Eggspionage: what he raps, and when. The songs and "N3DSWawaRaps.inc" are both written by build/_3ds/music/wawaraps.py
namespace n3ds
{
	namespace wawaraps
	{
		static const int NUM_TRACKS = 21;
		static const int NUM_LINES = 9;				// The first one is only shouted

		struct Syllable
		{
			uint16_t mTicks;						// Since the start of the song, sixty in a second
			const char* mText;						// With the space after it, if the word ends here. "%" is the victim
		};
		struct Line
		{
			uint8_t mFirst;
			uint8_t mCount;
			uint16_t mStart;
			uint16_t mEnd;
		};
		struct Track
		{
			const char* mTitle;
			uint16_t mTicks;
			uint8_t mBeat;							// Ticks of one
			const Syllable* mSyllables;
			Line mLines[NUM_LINES];
		};
		const Track& getTrack(int track);
		std::string getSyllable(const Syllable& syllable, const std::string& victim);
		int getLineAt(const Track& track, int ticks);		// The one that's rapped right now, or comes next, or -1 if there's none anymore

		// What the others have to say about it: the first ones are for the victims, one for each track
		static const int NUM_REVIEWS = 22;
		static const int NUM_OPINIONS = NUM_TRACKS + NUM_REVIEWS;
		const char* getOpinion(int opinion);

		// Which one is next: something that hasn't been heard yet, as long as there is one. One bit for each track
		int chooseTrack(uint32_t heard, uint32_t dice);
		int countTracks(uint32_t heard);
	}
}
