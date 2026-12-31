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

		typedef OwnLook Look;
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
			DM_BURP,																		// Only he does these
			DM_GARLIC, DM_NAG,																// A present, and when there's no answer
			ON_SNACK,																		// He just ate somebody's comment
			ON_BACK, ON_ARGUE,																// They answered, and now it goes back once more
			ON_BUTT_IN, ON_FIGHT,															// Somebody else reads along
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

		// One line of a small scene in the comments; the first one is the post
		struct SceneLine
		{
			uint8_t mWho;
			bool mIsPost;
			Intent mIntent;
			const char* mText;
			Look mLook;
		};
		extern const SceneLine SCENES[];
		extern const int NUM_SCENE_LINES;

		// What fits as an answer to one of their messages, and what they say to that. See "N3DSFlickbookChats.cpp"
		struct Chat
		{
			struct Reply
			{
				const char* mText;
				const char* mReaction;
				int8_t mPoints;
			};
			uint8_t mWho;
			const char* mAsk;		// As in LINES, or somebody's reaction in here
			Reply mReplies[3];
		};
		extern const Chat CHATS[];
		extern const int NUM_CHATS;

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
