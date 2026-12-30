#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSWawaRaps.h"


namespace n3ds
{
	namespace wawaraps
	{
		namespace
		{
			#include "oxygen/platform/3ds/N3DSWawaRaps.inc"
		}

		const Track& getTrack(int track)
		{
			return TRACKS[(track < 0) ? 0 : (track % NUM_TRACKS)];
		}

		std::string getSyllable(const Syllable& syllable, const std::string& victim)
		{
			std::string text;
			for (const char* ch = syllable.mText; *ch != 0; ++ch)
			{
				if (*ch == '%')
					text += victim;
				else
					text += *ch;
			}
			return text;
		}

		int getLineAt(const Track& track, int ticks)
		{
			for (int k = 0; k < NUM_LINES; ++k)
			{
				const int end = (k + 1 < NUM_LINES) ? std::min<int>(track.mLines[k].mEnd, track.mLines[k + 1].mStart) : track.mLines[k].mEnd;
				if (ticks < end)
					return k;
			}
			return -1;
		}

		const char* getOpinion(int opinion)
		{
			static const char* const OPINIONS[NUM_OPINIONS] =
			{
				// The victims
				"My socks do NOT smell! ...Not that much!", "It's a NICE ring! There are NO ants in it!", "My feet are TOTALLY normal feet!", "What's wrong with SOAP?!",
				"I DO have a butt! Look! ...No, DON'T look!", "I'm not a twerp! And there's no gravy in here!", "I never touched your lasagna! It was cold, anyway!", "It was a GOOD disguise! ...I mean, WHAT disguise?!",
				"Was that about me? I only heard WAWA!", "My eyes are exactly where they should be!", "A plunger?! Knights get a SWORD!", "I DO have knees! BOTH of them!",
				"It was ONE spelling mistake!", "My mom would NEVER! ...Would she?", "My IQ is fine! It has THREE digits! One of them's a 1!", "The darkness did NOT run away from me!",
				"But it IS my birthday today!", "My dancing isn't bad, it's MODERN!", "My parents are NOT hats!", "I'm nobody's doormat!",
				"That was DELUXE?! What's in the cheap one?!",
				// And everybody else
				"My ears want to go home!", "That was... art?", "Now it's stuck in my head. HELP!", "Ten out of ten! For being over!", "Can we vote for SILENCE?", "Is he ALLOWED to do that?!",
				"That rhymed! I think!", "We're trying to find a SPY here!", "Who gave him a microphone?!", "The bass was good. The rest was Wawario.", "I'd buy the album! And bury it!", "What did we talk about before that?",
				"That'll be number one. Oh no.", "The mic is all STICKY now!", "I laughed. I'm not proud of it.", "It was quieter INSIDE the capsule!", "Encore! No, wait! NO encore!", "I only understood CHEESE!",
				"He REHEARSED that! That's the worst part!", "Let's never talk about this again.", "So... does anybody have ANY evidence?", "I'd rather be thrown out than hear that again!"
			};
			return OPINIONS[(opinion < 0) ? 0 : (opinion % NUM_OPINIONS)];
		}

		int chooseTrack(uint32_t heard, uint32_t dice)
		{
			const int missing = NUM_TRACKS - countTracks(heard);
			if (missing <= 0)
				return (int)(dice % NUM_TRACKS);
			int left = (int)(dice % (uint32_t)missing);
			for (int k = 0; k < NUM_TRACKS; ++k)
			{
				if ((heard >> k & 1) == 0 && left-- == 0)
					return k;
			}
			return 0;
		}

		int countTracks(uint32_t heard)
		{
			int count = 0;
			for (int k = 0; k < NUM_TRACKS; ++k)
				count += (heard >> k & 1);
			return count;
		}
	}
}

#endif
