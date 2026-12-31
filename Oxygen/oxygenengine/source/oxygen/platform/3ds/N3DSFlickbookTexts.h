/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: everything that's written on FLICKBOOK (see N3DSFlickbook.h). An idea by celi.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/platform/3ds/N3DSFlickbook.h"


namespace n3ds
{
	namespace flickbook
	{
		static const uint8_t ANYBODY = 254;

		enum class Look : uint8_t { NOTHING = 0, VIEW, SELFIE, BADNIK };		// The picture that goes with it
		struct OwnPost
		{
			uint8_t mWho;
			Intent mIntent;
			const char* mText;
			Look mLook;
		};
		extern const OwnPost OWN_POSTS[];
		extern const int NUM_OWN_POSTS;

		// When somebody says something. The first ones are numbered like the intents of the posts they're for
		enum Situation : uint8_t
		{
			ON_POST = 0,
			ON_PRAISED = (uint8_t)Intent::_NUM, ON_SHADED, ON_RUMORED, ON_CHALLENGED,		// By the one it's about
			ON_FRIEND_SHADED,
			ON_NICE, ON_FUNNY, ON_RUDE, ON_ASK,												// Comments on their own post or comment
			DM_HELLO, DM_NICE, DM_FUNNY, DM_RUDE, DM_GOSSIP, DM_YES, DM_NO, DM_SORRY, DM_FAVORITES, DM_TIP,
			DM_FIRST, DM_HURT, DM_FAN,														// Without being asked: just so, after something mean, after a nice post
			DM_BURP,																		// Only he does that
			NUM_SITUATIONS
		};
		struct Line
		{
			uint8_t mWho;
			uint8_t mSituation;
			Tone mTone;
			const char* mText;
		};
		extern const Line LINES[];
		extern const int NUM_LINES;

		extern const char* const REVIEWS[];		// How a post tasted
		extern const int NUM_REVIEWS;

		struct Relation
		{
			uint8_t mFrom, mTo;
			int8_t mPoints;
		};
		extern const Relation RELATIONS[];
		extern const int NUM_RELATIONS;
	}
}
