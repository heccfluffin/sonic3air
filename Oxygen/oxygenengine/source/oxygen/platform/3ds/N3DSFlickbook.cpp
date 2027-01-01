/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: FLICKBOOK, a small social network that only exists in the Sonic Gear (see header). An idea by celi.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFlickbook.h"
#include "oxygen/platform/3ds/N3DSFlickbookTexts.h"
#include "oxygen/platform/3ds/N3DSFlickbookItems.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"

#include <3ds.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>


namespace n3ds
{
	namespace flickbook
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_flickbook.txt";
			const char* const FIRST_LINE = "flickbook 1";
			const float SAVE_AFTER = 6.0f;
			const uint64_t LONGEST_BREAK = 30 * 3600;		// More than that isn't made up for
			const int IS_ANGRY = 40;							// From here on, he comes

			// Every so many seconds there's a post that's the same on all consoles. While nobody looks, only one of many appears
			const uint32_t SLOT_TIME = 40;
			const uint32_t SLOTS_WHILE_AWAY = 96;
			const uint64_t JUST_NOW = 240;			// Who opens it sees everything since then, also what others with it open have seen
			const uint32_t FIRST_PERSONAL_ID = 0x40000000u;		// Those before are slots
			const uint32_t FIRST_REAL_ID = 0x80000000u;			// By players
			const uint64_t SHARE_TIME = 3 * 86400;
			const size_t MAX_ENTRIES = 24;

			// What's in a page, with the sizes
			enum : uint8_t { ENTRY_POST = 1, ENTRY_COMMENT, ENTRY_REACT, ENTRY_LIKE_COMMENT, ENTRY_ERASE, NUM_ENTRY_KINDS };
			const size_t ENTRY_SIZES[NUM_ENTRY_KINDS] = { 0, 40, 28, 10, 14, 9 };

			const int IS_READER = 0x100;		// With the number of a comment: an answer by somebody who only reads along
			const char* const VECTOR_WARNING = "You're going up against VECTOR!";
			const uint8_t WORD_FRIEND = 0xfe;		// See the number that comes with it
			const uint8_t WORD_AUTHOR = 0xf0;		// Whoever wrote the post
			const uint8_t WORD_REPLIED = 0xf1;		// Whoever wrote the comment that's being answered
			const uint8_t WORD_SOMEBODY = 0xfd;

			void put(std::vector<uint8_t>& data, uint64_t value, int bytes)	{ for (int k = 0; k < bytes; ++k) data.push_back((uint8_t)(value >> (k * 8))); }
			uint64_t read(const uint8_t* data, int bytes)					{ uint64_t value = 0; for (int k = 0; k < bytes; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			uint32_t getHash(const std::string& text)
			{
				uint32_t hash = 2166136261u;
				for (const char c : text)
					hash = (hash ^ (uint8_t)c) * 16777619u;
				return hash | 1;
			}


			uint32_t mixBits(uint32_t value)
			{
				value ^= value >> 16;
				value *= 0x85ebca6bu;
				value ^= value >> 13;
				value *= 0xc2b2ae35u;
				return value ^ (value >> 16);
			}
			uint32_t getSeed(uint32_t a, uint32_t b = 0, uint32_t c = 0)	{ return mixBits(mixBits(mixBits(a + 0x9e3779b9u) + b * 0x9e3779b1u + 7) + c * 0x85ebca77u + 13); }
			uint32_t getPersonHash(uint64_t id)			{ return getSeed((uint32_t)id, (uint32_t)(id >> 32), 0x5e5); }
			uint32_t getRealKey(uint64_t id, uint32_t number)	{ return FIRST_REAL_ID | getSeed((uint32_t)id, (uint32_t)(id >> 32), number); }
			uint64_t getSlotTime(uint32_t slot)			{ return (uint64_t)slot * SLOT_TIME + getSeed(slot, 1) % 36; }

			// When there's a post: never on a beat, but the same for everybody. While nobody looks, that's none to three in about an hour,
			// some of them right after each other. Returns their number, or -1
			const uint32_t PERIODS = 8;
			const uint32_t POSTS_IN_PERIODS = 12;		// In eight of them together

			int getMainNumber(uint32_t slot)
			{
				int howMany[PERIODS] = { 1, 0, 2, 1, 3, 1, 2, 2 };
				const uint32_t period = slot / SLOTS_WHILE_AWAY;
				const uint32_t place = slot % SLOTS_WHILE_AWAY;
				const uint32_t seed = getSeed(period, 0x7157);
				for (uint32_t k = PERIODS; k > 1; --k)
					std::swap(howMany[k - 1], howMany[getSeed(period / PERIODS, 0x715b, k) % k]);
				int number = (int)(period / PERIODS * POSTS_IN_PERIODS);
				for (uint32_t k = 0; k < period % PERIODS; ++k)
					number += howMany[k];
				for (int k = 0; k < howMany[period % PERIODS]; ++k)
				{
					uint32_t there = getSeed(period, 0x7158, (uint32_t)k) % SLOTS_WHILE_AWAY;
					if (k > 0 && (seed >> 8) % 3 == 0)
						there = std::min(getSeed(period, 0x7158, 0) % SLOTS_WHILE_AWAY + (uint32_t)k * (1 + (seed >> 12) % 4), SLOTS_WHILE_AWAY - 1);
					if (there == place)
						return number + k;
				}
				return -1;
			}

			// The others, while somebody looks: a few minutes are quiet, then everybody has something to say
			bool isExtraSlot(uint32_t slot)
			{
				static const uint32_t OUT_OF_12[8] = { 1, 3, 5, 7, 4, 9, 6, 12 };
				return getSeed(slot, 0x7159) % 12 < OUT_OF_12[getSeed(slot / 9, 0x715a) % 8];
			}
			bool isReal(uint8_t who)					{ return who == PLAYER || who >= FIRST_FRIEND; }

			const char* const BLANK_NAMES[NUM_BLANKS] = { "{who}", "{place}", "{thing}", "{food}", "{feel}", "{doing}", "{many}" };

			int countOf(const std::string& text, const char* what)
			{
				int count = 0;
				for (size_t position = text.find(what); position != std::string::npos; position = text.find(what, position + 1))
					++count;
				return count;
			}

			int countBits(uint32_t bits)
			{
				int count = 0;
				for (; bits != 0; bits &= bits - 1)
					++count;
				return count;
			}

			void replaceAll(std::string& text, const std::string& what, const std::string& with)
			{
				for (size_t position = text.find(what); position != std::string::npos; position = text.find(what, position + with.length()))
					text.replace(position, what.length(), with);
			}

			// How long everybody lets others wait for an answer: seconds as a rule, and now and then it takes minutes
			struct Patience
			{
				uint8_t mWho;
				uint8_t mSeconds, mMoreSeconds;
				uint8_t mSlow;							// Percent
				uint8_t mMinutes, mMostMinutes;
				const char* mExcuses[12];
			};
			const uint64_t IS_LATE = 110;
			const Patience PATIENCE[] =
			{
				{ SONIC, 3, 5, 8, 2, 6,	{ "Sorry, took the long way round! Twice!", "Back! Was on another continent!", "Just saw this, I was asleep on a wing!" } },
				{ TAILS, 5, 9, 12, 2, 9,	{ "Sorry! I was inside an engine!", "Oh! I forgot to press send!", "Sorry I'm late, something exploded! It's fine!" } },
				{ KNUCKLES, 12, 28, 25, 4, 15,	{ "I was GUARDING, OK?", "Typing with fists takes time.", "Just woke up. I mean: just finished guarding!" } },
				{ AMY, 3, 7, 6, 2, 5,	{ "Sorry, I was out shopping!", "Oh no, I'm so late! Hugs!", "My cookies were in the oven!" } },
				{ MIGHTY, 10, 22, 25, 5, 20,	{ "Sorry, I was out for a walk.", "No signal in the mountains!", "Took my time. The view was lovely." } },
				{ RAY, 8, 16, 18, 2, 9,	{ "S-sorry I'm late!", "I w-wrote this five times!", "M-my battery was empty!" } },
				{ CREAM, 10, 18, 20, 4, 15,	{ "Sorry! Mother says I can only use the 3DS after lunch!", "Excuse me for being so late!", "Cheese was sitting on the 3DS!" } },
				{ ROUGE, 10, 22, 30, 5, 25,	{ "Sorry, sugar. Busy night. Don't ask.", "A lady takes her time.", "I was... at a museum. After closing time." } },
				{ METAL, 2, 2, 4, 3, 6,	{ "RECHARGING COMPLETE.", "DELAY CAUSED BY RAIN.", "UPDATE INSTALLED. 1 OF 214." } },
				{ MECHA, 3, 3, 8, 3, 9,	{ "REPAIRS COMPLETE.", "I WAS LYING UNDER A TEMPLE.", "REBOOT TOOK LONGER THAN PLANNED." } },
				{ FANG, 8, 22, 30, 5, 30,	{ "Sorry, had to run from somebody.", "Was busy. Got an alibi, too.", "Bike broke down. Again." } },
				{ ROBOTNIK, 6, 14, 20, 3, 18,	{ "I was busy being a GENIUS!", "My chair got stuck in the door again!", "Sorry, the Death Egg fell down. AGAIN!" } },
				{ SHADOW, 25, 45, 55, 8, 22,	{ "I saw this right away. I was thinking.", "I don't answer right away. Ever.", "...Fine." } },
				{ SILVER, 6, 14, 22, 3, 16,	{ "Sorry! I answered in the future by mistake!", "I was fixing the timeline!", "Time works differently here!" } },
				{ BLAZE, 14, 26, 28, 5, 20,	{ "Forgive the delay. Royal duties.", "I had to cool down first.", "My last 3DS melted." } },
				{ ESPIO, 4, 36, 30, 3, 25,	{ "I was meditating.", "I was here the whole time. Waiting for the right moment.", "A ninja never hurries." } },
				{ VECTOR, 6, 12, 18, 3, 12,	{ "Sorry, I was on a case! A pizza case!", "Couldn't hear the ping, headphones!", "Overtime! Unpaid!" } },
				{ NORBERT, 2, 4, 4, 2, 5,	{ "Sorry, I was busy being Sonic!", "I was running! I mean, on the couch!", "The real Sonic is never late! Except now!" } },
				{ WAWARIO, 60, 0, 100, 1, 30,	{ "Wawario was eating!", "Wawario was on da toilet! LONG story!", "Sorry! Garlic on da screen! Wawario had to lick it off!", "Wawario fell asleep in a bathtub! It was full of soup!", "Wawario read this right away! Then he forgot he can write!", "Da 3DS was in Wawario's pants! Took a while!", "Wawario had to finish da WHOLE pot!", "Wawario stopped to look at his belly!", "Da stylus tasted good! Wawario needed a new one!", "Wawario counted his garlic! Twice! It's ELEVEN!", "Wawario was stuck in da fridge! On purpose!", "Wawario only types with his nose!" } },
				{ CLAUDE, 5, 9, 10, 2, 7,	{ "Sorry, I got lost in a good book.", "I wanted to find the right words first.", "Somebody left a light on, and I went to look." } },
			};
			const Patience& getPatience(uint8_t who)
			{
				for (const Patience& patience : PATIENCE)
				{
					if (patience.mWho == who)
						return patience;
				}
				return PATIENCE[0];
			}

			// The same on all consoles, for the same comment
			uint64_t getWait(uint8_t who, uint32_t hash)
			{
				const Patience& patience = getPatience(who);
				hash = mixBits(hash * 31u + who);
				if ((hash >> 8) % 100 >= patience.mSlow)
					return (uint64_t)(patience.mSeconds + (hash >> 16) % (uint32_t)(patience.mMoreSeconds + 1));
				return (uint64_t)(patience.mMinutes * 60 + (hash >> 12) % (uint32_t)((patience.mMostMinutes - patience.mMinutes) * 60 + 1));
			}

			// Everybody has their own way to write
			// How they begin when they say what anybody could have said
			struct Openers
			{
				uint8_t mWho;
				const char* mTexts[9];
			};
			const Openers OPENERS[] =
			{
				{ SONIC,	{ "Heh.", "Yo!", "Whoa!", "Hey, hey!", "Ha!", "Dude.", "Way cool!", "Hmm, nah. I mean, yeah!" } },
				{ TAILS,	{ "Ooh!", "Wow!", "Hehe!", "Oh, oh, oh!", "Interesting!", "Gee!", "*puts down wrench*", "Hmm!" } },
				{ KNUCKLES,	{ "Hmph.", "HA!", "Listen.", "Grr.", "What?", "Look.", "*cracks knuckles*", "Huh." } },
				{ AMY,	{ "Aww!", "Ooh!", "OMG!", "Hihi!", "Tee-hee!", "Oh my!", "*twirls hammer*", "Listen up!" } },
				{ MIGHTY,	{ "Heh.", "Well, well.", "Hm.", "Easy now.", "*nods*", "Hello there.", "Oh, friend." } },
				{ RAY,	{ "O-oh!", "W-wow!", "U-um...", "Hihi!", "H-hey!", "*peeks out*", "Eep!", "G-golly!" } },
				{ CREAM,	{ "Oh!", "Oh my!", "Hello!", "Goodness!", "Hihi!", "Chao chao!", "*curtsies*", "Excuse me!" } },
				{ ROUGE,	{ "Oh, hon.", "Mm.", "Darling!", "Well, well.", "Cute.", "Sugar...", "*winks*", "Oh, please." } },
				{ METAL,	{ "BEEP.", "ANALYSIS COMPLETE.", "PROCESSING.", "HA. HA.", "NOTED.", "ALERT.", "*WHIRR*", "STATEMENT:" } },
				{ MECHA,	{ "ATTENTION.", "HMPF.", "SILENCE, EGG ROBOS.", "*HISS*", "OBSERVE.", "INTERESTING.", "HA.", "*CLANK*" } },
				{ FANG,	{ "Heh heh.", "Well, partner.", "Psst.", "*tips hat*", "Hmm.", "Oh boy.", "Say...", "*spits*" } },
				{ ROBOTNIK,	{ "HO HO HO!", "Bah!", "Aha!", "Nincompoops!", "Splendid!", "Hmph!", "*twirls mustache*", "Silence!" } },
				{ SHADOW,	{ "Hmph.", "...", "Tch.", "Hm.", "*crosses arms*", "Listen.", "So." } },
				{ SILVER,	{ "Whoa!", "Oh wow!", "Uh...", "Wait!", "Hey!", "*floats closer*", "In my time, too!", "Huh!" } },
				{ BLAZE,	{ "Hm.", "I say.", "Oh.", "Indeed.", "My.", "*sips tea*", "Well.", "Good heavens." } },
				{ ESPIO,	{ "Hm.", "*appears*", "...", "Psst.", "*bows*", "Quietly:", "So it is.", "*was here all along*" } },
				{ VECTOR,	{ "HEY!", "Ha!", "WOAH!", "Listen up!", "Aha!", "*turns the music down*", "Boom!", "Hold on!" } },
				{ NORBERT,	{ "Ahem.", "Good day.", "Hm.", "Radical.", "*adjusts quills*", "Noted.", "For the record:", "Right." } },
				{ WAWARIO,	{ "WA!", "WAAAH!", "*burp*", "Oooh!", "*scratch scratch*", "WA HA!", "Mamma WA!", "*sniff sniff*", "Hey you!" } },
				{ CLAUDE,	{ "Hm!", "Oh!", "*waves*", "Hello.", "Ha!", "Let me think." } },
			};

			const int QUICK_REPLY = 1 << 24;

			std::string speakLike(uint8_t who, std::string text)
			{
				// Sentences start with a capital
				bool isStart = true;
				for (size_t k = 0; k < text.length(); ++k)
				{
					if (isStart && std::isalpha((unsigned char)text[k]))
						text[k] = (char)std::toupper((unsigned char)text[k]);
					if (text[k] != ' ' && text[k] != '"')
						isStart = (text[k] == '.' || text[k] == '!' || text[k] == '?') && k + 1 < text.length() && text[k + 1] == ' ' && (k == 0 || text[k - 1] != '.');
				}
				if (who == METAL || who == MECHA)
				{
					for (char& c : text)
						c = (char)std::toupper((unsigned char)c);
				}
				else if (who == WAWARIO)
				{
					replaceAll(text, " the ", " da ");
					replaceAll(text, "The ", "Da ");
				}
				return text;
			}

			// What he does and what he looks like should be the same thing
			uint8_t fitEmoji(uint8_t who, uint8_t emoji, const std::string& text)
			{
				if (who != WAWARIO || emoji == NONE)
					return emoji;
				static const struct { const char* mWord; uint8_t mEmoji; } WORDS[] =
				{
					{ "burp", WAWARIO_BURPS }, { "stink", WAWARIO_BURPS }, { "smell", WAWARIO_BURPS }, { "WAAA", WAWARIO_ANGRY }, { "HA HA", WAWARIO_LAUGHS }, { "WA HA", WAWARIO_LAUGHS },
					{ "MWAH", WAWARIO_KISSES }, { "Mwah", WAWARIO_KISSES }, { "kiss", WAWARIO_KISSES }, { "snor", WAWARIO_SLEEPS }, { "Zzz", WAWARIO_SLEEPS }, { "sleep", WAWARIO_SLEEPS }, { " nap", WAWARIO_SLEEPS },
					{ "scratch", WAWARIO_DIGS }, { " nose", WAWARIO_DIGS }, { "arlic", WAWARIO_LOVES }, { "GARLIC", WAWARIO_LOVES }, { "LOVE", WAWARIO_LOVES }, { "hungry", WAWARIO_HUNGRY }, { " eat", WAWARIO_HUNGRY }, { "tast", WAWARIO_HUNGRY },
				};
				for (const auto& word : WORDS)
				{
					if (text.find(word.mWord) != std::string::npos)
						return word.mEmoji;
				}
				return emoji;
			}

			std::string clean(const std::string& text)		// For the file
			{
				std::string result = text;
				for (char& c : result)
				{
					if ((unsigned char)c < 32)
						c = ' ';
				}
				return result;
			}
		}


		uint32_t Post::countLikes() const		{ return mCrowdLikes + (uint32_t)countBits(mLikedBy); }
		uint32_t Post::countDislikes() const	{ return mCrowdDislikes + (uint32_t)countBits(mDislikedBy); }


		Network::Network()
		{
			// The first messages of everybody who's new here
			Post welcome;
			welcome.mAuthor = TAILS;
			welcome.mIntent = Intent::INVITE;
			welcome.mText = "Welcome to FLICKBOOK! Tap the pen to write something. We'll all read it!";
			welcome.mEmojis[0] = FLICKY;
			welcome.mEmojis[1] = HEART;
			welcome.mId = FIRST_PERSONAL_ID | mNextId++;
			mPosts.push_back(welcome);
		}

		int Network::random(int range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (range > 0) ? (int)((mRandom >> 5) % (uint32_t)range) : 0;
		}

		Network::SameEverywhere::SameEverywhere(Network& network, uint32_t seed) :
			mNetwork(network), mRandomBefore(network.mRandom), mWasShared(network.mIsShared)
		{
			network.mRandom = getSeed(seed) | 1;
			network.mIsShared = true;
		}

		Network::SameEverywhere::~SameEverywhere()
		{
			mNetwork.mRandom = mRandomBefore;
			mNetwork.mIsShared = mWasShared;
		}

		bool Network::isThere(uint8_t who) const
		{
			if (isFriend(who))
				return (who < SOMEBODY && mPeople[who - FIRST_FRIEND].mId != 0);
			return (who < NUM_WHO) && (who != NORBERT || mWorld.mHasNorbert) && (who != WAWARIO || mWorld.mHasMetWawario || mKnowsWawario);
		}

		std::string Network::getName(uint8_t who) const
		{
			if (who == OMOCHAO)
				return "Omochao";
			if (isFriend(who))
				return isThere(who) ? mPeople[who - FIRST_FRIEND].mName : std::string("somebody");
			return (who == PLAYER) ? mWorld.mPlayerName : (who == WAWARIO && !isThere(who)) ? std::string("?????") : std::string(getAccount(who).mName);
		}

		const Post* Network::findPost(uint32_t id) const
		{
			for (const Post& post : mPosts)
			{
				if (post.mId == id)
					return &post;
			}
			return nullptr;
		}

		Post* Network::access(uint32_t id)  { return const_cast<Post*>(findPost(id)); }

		int Network::countUnread() const
		{
			int count = 0;
			for (const Thread& thread : mThreads)
				count += thread.mUnread;
			return count;
		}

		int Network::countNews() const  { return mNews; }

		int Network::countNotices() const
		{
			return (int)std::count_if(mNotices.begin(), mNotices.end(), [](const Notice& notice)  { return notice.mIsNew; });
		}

		void Network::readNotices()
		{
			if (countNotices() == 0)
				return;
			for (Notice& notice : mNotices)
				notice.mIsNew = false;
			touch();
		}

		bool Network::takeNoticeNews(std::string& outText)
		{
			if (mNoticeNews.empty())
				return false;
			outText.swap(mNoticeNews);
			mNoticeNews.clear();
			return true;
		}

		void Network::notify(Notice::Why why, uint8_t who, uint32_t post, uint32_t comment, uint64_t time)
		{
			if (who == PLAYER)
				return;
			// Likes of the same thing are one piece of news, no matter how many there are
			const bool isLike = (why == Notice::Why::LIKED || why == Notice::Why::DISLIKED || why == Notice::Why::LIKED_COMMENT);
			mNotices.erase(std::remove_if(mNotices.begin(), mNotices.end(), [&](const Notice& other)
			{
				if (isLike && other.mWhy == why && other.mPost == post && other.mComment == comment)
					return true;
				return !other.mIsNew && other.mPost != post && nullptr == findPost(other.mPost);		// Nothing left to look at
			}), mNotices.end());
			Notice notice;
			notice.mWhy = why;
			notice.mWho = who;
			notice.mPost = post;
			notice.mComment = comment;
			notice.mTime = time;
			size_t place = 0;
			while (place < mNotices.size() && mNotices[place].mTime > time)
				++place;
			mNotices.insert(mNotices.begin() + (ptrdiff_t)place, notice);
			if (mNotices.size() > MAX_NOTICES)
				mNotices.resize(MAX_NOTICES);
			if (who != OMOCHAO && !isFriend(who) && (!mIsOpen || why == Notice::Why::ANSWERED))
			{
				if (why == Notice::Why::ANSWERED)
					mNoticeNews = getName(who) + " replied to you!";
				else if (why == Notice::Why::EATEN)
					mNoticeNews = getName(who) + " ate something of yours!";
				else if (why == Notice::Why::MENTIONED)
					mNoticeNews = getName(who) + " wrote about you!";
				else if (why == Notice::Why::COMMENTED && mNoticeNews.empty())
					mNoticeNews = getName(who) + " commented on your post!";
			}
			touch();
		}

		void Network::readThread(uint8_t who)
		{
			if (mThreads[who].mUnread == 0)
				return;
			mThreads[who].mUnread = 0;
			touch();
		}

		const char* Network::getFriendshipText(uint8_t who) const
		{
			const int points = mFriendship[who];
			return (points >= 8) ? "Best friends" : (points >= 4) ? "Good friends" : (points >= 1) ? "Friends" : (points > -3) ? "Just met" : (points > -7) ? "Grumpy at you" : "Can't stand you";
		}

		int Network::getRelation(uint8_t from, uint8_t to) const
		{
			if (from == to)
				return 5;
			if (isReal(to) && (mIsShared || to != PLAYER))
				return 0;			// On another console, it's somebody else
			if (to == PLAYER)
				return (mFriendship[from] >= 7) ? 3 : (mFriendship[from] >= 3) ? 2 : (mFriendship[from] >= 1) ? 1 : (mFriendship[from] <= -7) ? -3 : (mFriendship[from] <= -3) ? -2 : 0;
			for (int k = 0; k < NUM_RELATIONS; ++k)
			{
				if (RELATIONS[k].mFrom == from && RELATIONS[k].mTo == to)
					return RELATIONS[k].mPoints;
			}
			return 0;
		}

		int Network::getRelationToAuthor(uint8_t from, const Post& post) const
		{
			if (isReal(post.mAuthor))
				return (from >= 1 && from < NUM_WHO) ? ((int)((post.mBonds >> (3 * (from - 1))) & 7) - 3) : 0;
			return getRelation(from, post.mAuthor);
		}

		void Network::befriend(uint8_t who, int points)
		{
			if (who != PLAYER && who < NUM_WHO)
				mFriendship[who] = (int8_t)std::max(-10, std::min(mFriendship[who] + points, 10));
		}


		// ----- Words -----

		// Whether a text is this line, more or less: by how it starts
		static bool isAlike(const char* line, const std::string& text)
		{
			const std::string start = std::string(line).substr(0, std::min(strcspn(line, "{"), (size_t)16));
			return start.length() >= 5 && text.length() >= start.length() && std::equal(start.begin(), start.end(), text.begin(), [](char a, char b)  { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); });
		}

		// Takes out what somebody has written a moment ago, as long as there's something else to say
		static bool withoutRecent(std::vector<const char*>& lines, const Thread& thread)
		{
			std::vector<const char*> others;
			for (const char* line : lines)
			{
				bool wasThere = false;
				for (size_t k = 0; k < thread.mMessages.size() && k < 6; ++k)
				{
					const Message& message = thread.mMessages[thread.mMessages.size() - 1 - k];
					wasThere = wasThere || (!message.mIsOwn && isAlike(line, message.mText));
				}
				if (!wasThere)
					others.push_back(line);
			}
			if (others.empty())
				return false;
			lines.swap(others);
			return true;
		}

		std::string Network::fillIn(const char* text, const Fill& fill) const
		{
			std::string result = text;
			for (int k = 0; k < NUM_BLANKS; ++k)
			{
				bool isSecond = false;
				for (size_t position = result.find(BLANK_NAMES[k]); position != std::string::npos; position = result.find(BLANK_NAMES[k], position))
				{
					const uint8_t word = (isSecond && fill.mSecond != NONE) ? fill.mSecond : fill.mWords[k];
					const std::string name = (word == NONE) ? std::string("___") : (k == (int)Blank::WHO) ? getName(word) : std::string(getWord((Blank)k, word));
					result.replace(position, strlen(BLANK_NAMES[k]), name);
					position += name.length();
					isSecond = true;
				}
			}
			return result;
		}

		std::vector<uint8_t> Network::getChoices(Blank blank) const
		{
			std::vector<uint8_t> choices;
			for (int k = (blank == Blank::WHO) ? 1 : 0; k < getNumWords(blank); ++k)
			{
				if (blank != Blank::WHO || isThere((uint8_t)k))
					choices.push_back((uint8_t)k);
			}
			for (int k = 0; k < MAX_FRIENDS && blank == Blank::WHO; ++k)
			{
				if (isThere((uint8_t)(FIRST_FRIEND + k)))
					choices.push_back((uint8_t)(FIRST_FRIEND + k));
			}
			return choices;
		}

		uint8_t Network::pickWord(Blank blank)
		{
			if (blank != Blank::WHO)
				return (uint8_t)random(getNumWords(blank));
			std::vector<uint8_t> choices;
			for (int k = 1; k < NUM_WHO; ++k)
			{
				// Not everybody has met those yet
				if (mIsShared ? (k != WAWARIO && k != NORBERT && k != CLAUDE) : isThere((uint8_t)k))
					choices.push_back((uint8_t)k);
			}
			return choices[(size_t)random((int)choices.size())];
		}

		Fill Network::makeFill(uint8_t author, Intent intent)
		{
			const Account& account = getAccount(author);
			Fill fill;
			for (int k = 1; k < NUM_BLANKS; ++k)
				fill.mWords[k] = pickWord((Blank)k);
			if (chance(45))
				fill.set(Blank::FOOD, account.mFood);
			if (chance(35))
				fill.set(Blank::PLACE, account.mPlace);
			if (chance(35))
				fill.set(Blank::THING, account.mThing);
			if (chance(45))
				fill.set(Blank::DOING, account.mDoing);
			if (intent == Intent::YUM && author != WAWARIO && fill.get(Blank::FOOD) == GARLIC)
				fill.set(Blank::FOOD, account.mFood);
			if (intent == Intent::YUCK && fill.get(Blank::FOOD) == account.mFood)
				fill.set(Blank::FOOD, (uint8_t)((account.mFood + 5) % getNumWords(Blank::FOOD)));

			// Friends for something nice, the others for the rest
			const bool isMean = (intent == Intent::SHADE || intent == Intent::CHALLENGE || intent == Intent::COMPLAIN);
			const auto pick = [&]()
			{
				uint8_t best = NONE;
				int bestPoints = -1000;
				for (int k = 0; k < 6; ++k)
				{
					const uint8_t who = (!mIsShared && chance(8)) ? (uint8_t)PLAYER : pickWord(Blank::WHO);
					if (who == author || who == fill.get(Blank::WHO))
						continue;
					const int relation = getRelation(author, who);
					const int points = ((intent == Intent::PRAISE) ? relation : isMean ? -relation : 0) * 10 + random(12);
					if (points > bestPoints)
					{
						best = who;
						bestPoints = points;
					}
				}
				return (best != NONE) ? best : (uint8_t)((author == SONIC) ? TAILS : SONIC);
			};
			fill.set(Blank::WHO, pick());
			return fill;
		}

		const char* Network::choose(const std::vector<const char*>& lines)
		{
			if (lines.empty())
				return nullptr;
			if (mIsShared)			// What was said before isn't the same everywhere
				return lines[(size_t)random((int)lines.size())];
			const char* best = lines[0];
			int bestAge = -1;
			for (int tries = 0; tries < 5; ++tries)
			{
				const char* line = lines[(size_t)random((int)lines.size())];
				const uint32_t hash = getHash(line);
				int age = 1000;
				for (int k = 0; k < (int)(sizeof(mSaid) / sizeof(mSaid[0])); ++k)
				{
					if (mSaid[k] == hash)
						age = std::min(age, (mNextSaid - 1 - k + 48) % 48);
				}
				if (age > bestAge)
				{
					bestAge = age;
					best = line;
				}
			}
			mSaid[mNextSaid] = getHash(best);
			mNextSaid = (mNextSaid + 1) % 48;
			return best;
		}

		uint8_t Network::pickEmoji(uint8_t who, Tone tone)
		{
			if (who == WAWARIO)
			{
				// He's got his own ones
				static const uint8_t HIS_NICE[6] = { WAWARIO_LOVES, WAWARIO_KISSES, WAWARIO_LAUGHS, WAWARIO_HUNGRY, WAWARIO_KISSES, WAWARIO_LOVES };
				static const uint8_t HIS_FUNNY[6] = { WAWARIO_LAUGHS, WAWARIO_BURPS, WAWARIO_DIGS, WAWARIO_LAUGHS, WAWARIO_SLEEPS, WAWARIO_BURPS };
				static const uint8_t HIS_RUDE[4] = { WAWARIO_ANGRY, WAWARIO_ANGRY, WAWARIO_BURPS, WAWARIO_ANGRY };
				static const uint8_t HIS_ASK[3] = { WAWARIO_DIGS, WAWARIO_HUNGRY, WAWARIO_DIGS };
				return (tone == Tone::RUDE) ? HIS_RUDE[random(4)] : (tone == Tone::FUNNY) ? HIS_FUNNY[random(6)] : (tone == Tone::ASK || tone == Tone::GOSSIP) ? HIS_ASK[random(3)] : HIS_NICE[random(6)];
			}
			static const uint8_t NICES[6] = { SMILE, LOVE, HEART, STAR, SMILE, FLICKY };
			static const uint8_t FUNNIES[4] = { LAUGH, LAUGH, COOL, FLICKY };
			static const uint8_t RUDES[4] = { ANGRY, SKULL, ANGRY, BOLT };
			static const uint8_t ASKS[2] = { SHOCK, SHOCK };
			static const uint8_t OWN[NUM_WHO] = { SMILE, COOL, STAR, EMERALD, HAMMER, SMILE, STAR, HEART, EMERALD, BOLT, SKULL, RING, MUSTACHE, BOLT, STAR, FIRE, COOL, NOTE, COOL, GARLIC_BULB, SPARK };
			if (chance(35))
				return OWN[who];
			return (tone == Tone::RUDE) ? RUDES[random(4)] : (tone == Tone::FUNNY) ? FUNNIES[random(4)] : (tone == Tone::ASK || tone == Tone::GOSSIP) ? ASKS[random(2)] : NICES[random(6)];
		}

		Picture Network::makePicture(uint8_t author, const Fill& fill)
		{
			Picture picture;
			picture.mKind = Picture::Kind::PLACE;
			std::vector<uint8_t> places;
			for (int k = 0; k < NUM_PLACE_PICTURES; ++k)
			{
				if (getPlaceOfPicture(k) == (int)fill.get(Blank::PLACE))
					places.push_back((uint8_t)k);
			}
			picture.mPlace = places.empty() ? (uint8_t)random(NUM_PLACE_PICTURES) : places[(size_t)random((int)places.size())];
			picture.mView = (uint8_t)random(256);
			(void)author;
			return picture;
		}


		// ----- What's going on -----

		uint32_t getCommentKey(const Comment& comment)		{ return (comment.mKey != 0) ? comment.mKey : (((getHash(comment.mText) * 31u) ^ comment.mAuthor) & 0x7fffffffu); }

		void Network::plan(Job job, uint64_t time, uint32_t post, uint8_t who, int value)
		{
			if (mEvents.size() >= 200)
				return;
			Event event;
			event.mJob = job;
			event.mTime = time;
			event.mPost = post;
			event.mWho = who;
			event.mValue = value;
			mEvents.push_back(event);
		}

		void Network::setOpen(bool open, uint64_t now)
		{
			if (open && !mIsOpen)
				mNextPost = std::min(mNextPost, getSlotTime((uint32_t)((now - std::min(now, JUST_NOW)) / SLOT_TIME)));		// So there's something new
			mIsOpen = open;
			if (!open && mMeal.mPost != 0)
				finishMeal(now);
		}

		void Network::update(uint64_t now)
		{
			if (mNow == 0 || now + 3600 < mNow)
			{
				// The first time, or somebody turned the clock back: everything is as old as it was before
				const uint64_t before = mNow;
				for (Post& post : mPosts)
				{
					post.mTime = now - std::min(now, before - std::min(before, post.mTime));
					for (Comment& comment : post.mComments)
						comment.mTime = now - std::min(now, before - std::min(before, comment.mTime));
				}
				for (Notice& notice : mNotices)
					notice.mTime = now - std::min(now, before - std::min(before, notice.mTime));
				for (Thread& thread : mThreads)
				{
					for (Message& message : thread.mMessages)
						message.mTime = now - std::min(now, before - std::min(before, message.mTime));
				}
				for (Event& event : mEvents)
					event.mTime = now + (event.mTime - std::min(before, event.mTime));
				if (before == 0)
				{
					mNextPost = now - std::min<uint64_t>(now, 5 * 3600);		// There's some life already
					for (Post& post : mPosts)
						post.mTime = mNextPost;
				}
				else
					mNextPost = now + 20;
				mNow = now;
			}
			if (now > mNow + LONGEST_BREAK)
				mNextPost = std::max(mNextPost, now - LONGEST_BREAK);
			for (int guard = 0; guard < 2000; ++guard)
			{
				size_t next = mEvents.size();
				for (size_t k = 0; k < mEvents.size(); ++k)
				{
					if (mEvents[k].mTime <= now && (next == mEvents.size() || mEvents[k].mTime < mEvents[next].mTime))
						next = k;
				}
				const bool hasEvent = (next < mEvents.size());
				if (mNextPost <= now && (!hasEvent || mNextPost <= mEvents[next].mTime))
				{
					const uint64_t time = mNextPost;
					const bool isLive = mIsOpen && time + 120 >= now;
					const uint32_t slot = (uint32_t)(time / SLOT_TIME);
					const uint32_t extrasFrom = (uint32_t)((now - std::min(now, JUST_NOW)) / SLOT_TIME);
					const auto isSlot = [&](uint32_t which)  { return getMainNumber(which) >= 0 || (mIsOpen && which >= extrasFrom && isExtraSlot(which)); };
					uint32_t following = slot + 1;
					while (following < slot + SLOTS_WHILE_AWAY && !isSlot(following))
						++following;
					mNextPost = getSlotTime(following);
					if (!isSlot(slot) || nullptr != findPost(slot))
						continue;
					// Now and then, there's one because of this player
					if (!makeSharedPost(slot) || chance(isLive ? 9 : 14))
						makePersonalPost(time + 1);
					if (chance(isLive ? 4 : 16))
						maybeWrite(time + 3);
				}
				else if (hasEvent)
				{
					const Event event = mEvents[next];
					mEvents.erase(mEvents.begin() + (ptrdiff_t)next);
					run(event);
				}
				else
					break;
			}
			// Who's writing?
			for (int k = 0; k < NUM_WHO; ++k)
			{
				bool isTyping = false;
				for (const Event& event : mEvents)
					isTyping = isTyping || (event.mWho == k && (event.mJob == Job::REPLY || event.mJob == Job::MESSAGE) && event.mTime <= now + 3);
				if (isTyping != mThreads[k].mIsTyping)
				{
					mThreads[k].mIsTyping = isTyping;
					touch();
				}
			}
			mNow = now;
		}

		void Network::run(const Event& event)
		{
			Post* post = access(event.mPost);
			const bool isAboutPost = (event.mJob != Job::MESSAGE && event.mJob != Job::REPLY);
			if (isAboutPost && (nullptr == post || post->mIsEaten))
				return;
			const bool isSame = (isAboutPost && (event.mPost < FIRST_PERSONAL_ID || event.mPost >= FIRST_REAL_ID));
			switch (event.mJob)
			{
				case Job::REACT:
				case Job::COMMENT:
				case Job::ANSWER:
				{
					uint32_t what = 0;
					if (event.mJob == Job::ANSWER && event.mValue >= 0 && (event.mValue & 0xff) < (int)post->mComments.size())
						what = getHash(post->mComments[(size_t)(event.mValue & 0xff)].mText);
					const uint32_t randomBefore = mRandom;
					if (isSame)
					{
						mRandom = getSeed(event.mPost, (uint32_t)event.mJob * 64 + event.mWho, what) | 1;
						mIsShared = true;
					}
					if (event.mJob == Job::REACT)
						doReact(*post, event.mWho, event.mTime);
					else if (event.mJob == Job::COMMENT)
						doComment(*post, event.mWho, event.mTime);
					else
						doAnswer(*post, event.mWho, event.mValue, event.mTime);
					if (isSame)
						mRandom = randomBefore;
					mIsShared = false;
					break;
				}
				case Job::REPLY:	replyMessage(event.mWho, event.mValue, event.mTime);  break;

				case Job::CROWD:
				{
					const uint32_t likes = (uint32_t)std::max(event.mValue, 0);
					if (event.mWho == 0)
						post->mCrowdLikes += likes;
					else
						post->mCrowdDislikes += likes;
					if (post->mAuthor == PLAYER && event.mWho == 0 && likes > 0)
					{
						mFollowers += (uint32_t)((likes + (uint32_t)random(3)) / 4);
						mFollowers = std::min<uint32_t>(mFollowers, 999999);
						if (!mIsOpen)
							mNews = std::min(mNews + 1, 99);
					}
					else if (post->mAuthor == PLAYER && event.mWho != 0 && mFollowers > 7 && chance(30))
						--mFollowers;
					touch();
					break;
				}

				case Job::MESSAGE:
				{
					std::vector<const char*> lines;
					for (int k = 0; k < NUM_LINES; ++k)
					{
						if (LINES[k].mSituation == event.mValue && (LINES[k].mWho == event.mWho || LINES[k].mWho == ANYBODY))
							lines.push_back(LINES[k].mText);
					}
					withoutRecent(lines, getThread(event.mWho));
					const char* line = choose(lines);
					if (nullptr == line)
						break;
					Fill fill = makeFill(event.mWho, Intent::MOOD);
					fill.set(Blank::WHO, PLAYER);
					for (int k = 0; k < NUM_BLANKS; ++k)
					{
						// "This or that?" needs two of them
						for (int tries = 0; tries < 20 && countOf(line, BLANK_NAMES[k]) >= 2 && (tries == 0 || fill.mSecond == fill.mWords[k]); ++tries)
							fill.mSecond = pickWord((Blank)k);
					}
					sendMessage(event.mWho, speakLike(event.mWho, fillIn(line, fill)), chance(45) ? pickEmoji(event.mWho, (event.mValue == DM_HURT) ? Tone::RUDE : Tone::NICE) : NONE, event.mTime);
					break;
				}

				case Job::LIKE_COMMENT:
					if (event.mValue < (int)post->mComments.size() && !post->mComments[(size_t)event.mValue].mIsEaten)
					{
						post->mComments[(size_t)event.mValue].mLikedBy |= (1u << event.mWho);
						if (post->mComments[(size_t)event.mValue].mAuthor == PLAYER)
							notify(Notice::Why::LIKED_COMMENT, event.mWho, post->mId, getCommentKey(post->mComments[(size_t)event.mValue]), event.mTime);
						touch();
					}
					break;

				case Job::SCENE:
				{
					// The next line of a small scene
					if (event.mValue < 0 || event.mValue >= NUM_SCENE_LINES || SCENES[event.mValue].mIsPost)
						break;
					const SceneLine& line = SCENES[event.mValue];
					Comment comment;
					comment.mAuthor = line.mWho;
					comment.mTime = event.mTime;
					comment.mText = speakLike(line.mWho, line.mText);
					addComment(*post, std::move(comment));
					break;
				}

				case Job::SNACK:
				{
					// He doesn't mean anything by it, somebody's comment just looked good. Never what real players wrote
					std::vector<size_t> choices;
					for (size_t k = 0; k < post->mComments.size(); ++k)
					{
						if (!post->mComments[k].mIsEaten && !isReal(post->mComments[k].mAuthor) && post->mComments[k].mAuthor != WAWARIO)
							choices.push_back(k);
					}
					if (choices.empty() || !isThere(WAWARIO))
						break;
					Comment& eaten = post->mComments[choices[(size_t)random((int)choices.size())]];
					eaten.mIsEaten = true;
					std::vector<const char*> lines;
					for (int k = 0; k < NUM_LINES; ++k)
					{
						if (LINES[k].mSituation == ON_SNACK)
							lines.push_back(LINES[k].mText);
					}
					Fill fill;
					fill.set(Blank::WHO, eaten.mAuthor);
					Comment comment;
					comment.mAuthor = WAWARIO;
					comment.mTone = Tone::FUNNY;
					comment.mTime = event.mTime;
					comment.mText = speakLike(WAWARIO, fillIn(choose(lines), fill));
					comment.mReplyTo = getCommentKey(eaten);
					comment.mEmoji = chance(50) ? (uint8_t)WAWARIO_BURPS : (uint8_t)WAWARIO_HUNGRY;
					addComment(*post, std::move(comment));
					touch();
					break;
				}

				case Job::EAT:
					if (mMeal.mPost != 0 || (event.mValue >= 0 && (event.mValue >= (int)post->mComments.size() || post->mComments[(size_t)event.mValue].mIsEaten)))
						break;
					mMeal.mPost = event.mPost;
					mMeal.mComment = event.mValue;
					touch();
					if (!mIsOpen)
						finishMeal(event.mTime);
					break;
			}
		}

		void Network::addPost(Post&& post)
		{
			const bool isWithVector = (post.mAuthor == VECTOR || post.mFill.get(Blank::WHO) == VECTOR || post.mText.find("Vector") != std::string::npos);
			if (post.mIntent == Intent::CHALLENGE && isWithVector)
				warnAboutVector(post, 0, post.mTime);
			if (post.mAuthor != PLAYER && (post.mFill.get(Blank::WHO) == PLAYER || post.mFill.mSecond == PLAYER))
				notify(Notice::Why::MENTIONED, post.mAuthor, post.mId, 0, post.mTime);

			size_t place = 0;
			while (place < mPosts.size() && mPosts[place].mTime > post.mTime)
				++place;
			mPosts.insert(mPosts.begin() + (ptrdiff_t)place, std::move(post));
			while (mPosts.size() > MAX_POSTS)
			{
				// What real players have to do with stays longer
				const auto isPrecious = [](const Post& other)
				{
					bool result = isReal(other.mAuthor) || ((other.mLikedBy | other.mDislikedBy) & (1u | (0xffffffffu << FIRST_FRIEND))) != 0;
					for (const Comment& comment : other.mComments)
						result = result || isReal(comment.mAuthor);
					return result;
				};
				size_t oldest = mPosts.size() - 1;
				if (std::count_if(mPosts.begin(), mPosts.end(), isPrecious) <= MAX_POSTS / 2)
				{
					while (oldest > 0 && isPrecious(mPosts[oldest]))
						--oldest;
				}
				mPosts.erase(mPosts.begin() + (ptrdiff_t)oldest);
			}
			touch();
		}

		// The posts take turns, in an order that's the same on all consoles
		namespace
		{
			struct Card
			{
				uint16_t mItem = 0;			// One of the own posts, a scene (from 2000 on, with the number of its first line), or 65535 for any other sentence
				uint8_t mAuthor = 0;
			};
			const uint16_t FIRST_SCENE = 2000;
			const uint16_t ANY_SENTENCE = 0xffff;
			const int NUM_ANY_SENTENCES = 70;

			const Card& getCard(uint32_t slot)
			{
				static std::vector<Card> deck;
				static uint32_t numCards = 0;
				if (numCards == 0)
				{
					numCards = (uint32_t)(NUM_OWN_POSTS + NUM_ANY_SENTENCES);
					for (int k = 0; k < NUM_SCENE_LINES; ++k)
						numCards += SCENES[k].mIsPost ? 1 : 0;
				}
				if (deck.empty())
				{
					uint32_t counter = 0;
					const auto draw = [&](uint32_t range)  { return getSeed(0x715c, 0x100, counter++) % range; };
					const auto anybody = [&]()
					{
						uint8_t who = (uint8_t)(1 + draw(NUM_WHO - 1));
						while (who == WAWARIO || who == NORBERT || who == CLAUDE)
							who = (uint8_t)(1 + draw(NUM_WHO - 1));
						return who;
					};
					for (int k = 0; k < NUM_OWN_POSTS + NUM_SCENE_LINES + NUM_ANY_SENTENCES; ++k)
					{
						Card card;
						card.mItem = ANY_SENTENCE;
						if (k < NUM_OWN_POSTS)
						{
							card.mItem = (uint16_t)k;
							card.mAuthor = OWN_POSTS[k].mWho;
						}
						else if (k < NUM_OWN_POSTS + NUM_SCENE_LINES)
						{
							if (!SCENES[k - NUM_OWN_POSTS].mIsPost)
								continue;
							card.mItem = (uint16_t)(FIRST_SCENE + k - NUM_OWN_POSTS);
							card.mAuthor = SCENES[k - NUM_OWN_POSTS].mWho;
						}
						// The quiet one is rare
						if (card.mItem == ANY_SENTENCE || (card.mAuthor == CLAUDE && draw(100) >= 40))
						{
							card.mItem = ANY_SENTENCE;
							card.mAuthor = anybody();
						}
						deck.push_back(card);
					}
					for (size_t k = deck.size(); k > 1; --k)
						std::swap(deck[k - 1], deck[(size_t)draw((uint32_t)k)]);
					// Nobody writes twice in a row
					for (size_t k = 1; k < deck.size(); ++k)
					{
						const auto wroteBefore = [&](uint8_t who)
						{
							for (size_t n = 1; n <= 3 && n <= k; ++n)
							{
								if (deck[k - n].mAuthor == who)
									return true;
							}
							return false;
						};
						for (size_t n = k; n < deck.size(); ++n)
						{
							if (!wroteBefore(deck[n].mAuthor))
							{
								std::swap(deck[k], deck[n]);
								break;
							}
						}
					}
				}
				// It takes some weeks to get through all of them. What's written in between, while somebody looks, is from the half that's
				// the furthest away: it was last there many days ago, and it's many days until it's back
				const int number = getMainNumber(slot);
				const uint32_t about = slot / (SLOTS_WHILE_AWAY * PERIODS) * POSTS_IN_PERIODS;
				return deck[((number >= 0) ? (uint32_t)number : (about + numCards / 4 + slot % (numCards / 2))) % numCards];
			}

			// Different texts, different posts
			uint32_t getTextsHash()
			{
				static uint32_t hash = 0;
				if (hash == 0)
				{
					hash = 1;
					for (int k = 0; k < NUM_OWN_POSTS; ++k)
						hash = getSeed(hash, getHash(OWN_POSTS[k].mText));
					for (int k = 0; k < NUM_SCENE_LINES; ++k)
						hash = getSeed(hash, getHash(SCENES[k].mText));
					for (int k = 0; k < NUM_LINES; ++k)
						hash = getSeed(hash, getHash(LINES[k].mText), LINES[k].mWho * 256 + LINES[k].mSituation);
					for (int k = 1; k < NUM_BLANKS; ++k)
						hash = getSeed(hash, (uint32_t)getNumWords((Blank)k));
					for (int group = 0; group < getNumGroups(Kind::POST); ++group)
						hash = getSeed(hash, (uint32_t)getTemplates(Kind::POST, group).size());
					hash |= 1;
				}
				return hash;
			}
		}

		bool Network::makeSharedPost(uint32_t slot)
		{
			if (slot == 0 || slot >= FIRST_PERSONAL_ID || nullptr != findPost(slot))
				return true;
			const Card card = getCard(slot);
			const bool isScene = (card.mItem >= FIRST_SCENE && card.mItem != ANY_SENTENCE);
			if (!isThere(card.mAuthor))
				return false;
			for (int k = isScene ? (card.mItem - FIRST_SCENE + 1) : NUM_SCENE_LINES; k < NUM_SCENE_LINES && !SCENES[k].mIsPost; ++k)
			{
				if (!isThere(SCENES[k].mWho))
					return false;
			}

			SameEverywhere same(*this, getSeed(slot, 2));
			Post post;
			post.mId = slot;
			post.mAuthor = card.mAuthor;
			post.mTime = getSlotTime(slot);
			const char* line = nullptr;
			OwnLook look = OwnLook::NOTHING;
			if (isScene)
			{
				const SceneLine& scene = SCENES[card.mItem - FIRST_SCENE];
				line = scene.mText;
				look = scene.mLook;
				post.mIntent = scene.mIntent;
			}
			else if (card.mItem != ANY_SENTENCE)
			{
				line = OWN_POSTS[card.mItem].mText;
				look = OWN_POSTS[card.mItem].mLook;
				post.mIntent = OWN_POSTS[card.mItem].mIntent;
			}
			else
			{
				std::vector<const Template*> choices;
				for (int group = 0; group < getNumGroups(Kind::POST); ++group)
				{
					for (const Template* entry : getTemplates(Kind::POST, group))
					{
						// Not everybody is mean
						const Intent intent = (Intent)entry->mMeaning;
						if ((intent != Intent::SHADE && intent != Intent::YUCK) || (card.mAuthor != CREAM && card.mAuthor != RAY && card.mAuthor != MIGHTY && card.mAuthor != TAILS))
							choices.push_back(entry);
					}
				}
				const Template& entry = *choices[(size_t)random((int)choices.size())];
				line = entry.mText;
				post.mIntent = (Intent)entry.mMeaning;
				look = (post.mIntent == Intent::TRAVEL && chance(60)) ? OwnLook::VIEW : (chance(10) ? OwnLook::SELFIE : OwnLook::NOTHING);
			}
			finishPost(post, line, look, false);
			planReactions(post, -1, isScene ? (card.mItem - FIRST_SCENE) : -1);
			addPost(std::move(post));
			return true;
		}

		void Network::makePersonalPost(uint64_t time)
		{
			Post post;
			post.mId = FIRST_PERSONAL_ID | (mNextId++ & 0x3fffffff);
			post.mTime = time;
			const bool knowsVault = (mWorld.mVaultRings >= 50);
			const bool knowsPet = !mWorld.mPet.empty();
			std::string text;
			if ((knowsVault || knowsPet) && chance(25))
			{
				const bool isPet = knowsPet && (!knowsVault || chance(50));
				static const char* const PET_LINES[][2] =
				{
					{ "R", "{who} keeps one of my {pet}s as a PET. It got a HAT. I built it to be SCARY!" },
					{ "R", "I called my {pet} back to base. It looked at {who} and said NO. It can TALK?!" },
					{ "T", "I met {who}'s {pet} today. It waved at me!" },
					{ "T", "I offered {who}'s {pet} a free oil change. It purred!" },
					{ "C", "{who}'s {pet} and Cheese are best friends now! They're drawing together!" },
					{ "C", "{who}'s {pet} carried my basket all the way home. What a gentleman!" },
					{ "A", "{who}'s {pet} is the CUTEST! I only screamed for a minute!" },
					{ "A", "Can I borrow {who}'s {pet}? I have a tiny dress and a big plan!" }
				};
				static const char* const VAULT_LINES[][2] =
				{
					{ "R", "Somebody keeps {rings} rings in MY bank. {who}, I'm looking at YOU." },
					{ "R", "I counted {who}'s {rings} rings. Twice. One of them winked at me!" },
					{ "F", "{who} has {rings} rings in the vault. Just saying." },
					{ "F", "Hypothetically: how heavy are {rings} rings? Asking {who}." },
					{ "O", "{rings} rings, {who}? In THAT vault? Oh, honey." },
					{ "O", "I dreamed about {who}'s {rings} rings. We were very happy together." }
				};
				const char* const* chosen = isPet ? PET_LINES[random(8)] : VAULT_LINES[random(6)];
				post.mAuthor = (chosen[0][0] == 'R') ? ROBOTNIK : (chosen[0][0] == 'T') ? TAILS : (chosen[0][0] == 'C') ? CREAM : (chosen[0][0] == 'A') ? AMY : (chosen[0][0] == 'F') ? FANG : ROUGE;
				post.mIntent = (post.mAuthor == ROBOTNIK) ? Intent::COMPLAIN : isPet ? Intent::PRAISE : Intent::RUMOR;
				post.mFill.set(Blank::WHO, PLAYER);
				text = chosen[1];
				replaceAll(text, "{rings}", std::to_string(mWorld.mVaultRings));
				replaceAll(text, "{pet}", mWorld.mPet);
				post.mText = speakLike(post.mAuthor, fillIn(text.c_str(), post.mFill));
				if (chance(55))
					post.mEmojis[0] = pickEmoji(post.mAuthor, isPet ? Tone::NICE : Tone::ASK);
			}
			else
			{
				// Something about this player, by somebody who feels that way
				std::vector<const char*> lines;
				for (int k = 0; k < NUM_OWN_POSTS; ++k)
				{
					const OwnPost& own = OWN_POSTS[k];
					if (countOf(own.mText, "{who}") != 1 || !isThere(own.mWho) || (!mPosts.empty() && mPosts[0].mAuthor == own.mWho))
						continue;
					const int relation = getRelation(own.mWho, PLAYER);
					if ((relation >= 2 && own.mIntent == Intent::SHADE) || (relation <= -2 && own.mIntent == Intent::PRAISE))
						continue;
					lines.push_back(own.mText);
				}
				const char* line = choose(lines);
				OwnLook look = OwnLook::NOTHING;
				for (int k = 0; k < NUM_OWN_POSTS; ++k)
				{
					if (OWN_POSTS[k].mText == line)
					{
						post.mAuthor = OWN_POSTS[k].mWho;
						post.mIntent = OWN_POSTS[k].mIntent;
						look = OWN_POSTS[k].mLook;
					}
				}
				finishPost(post, line, look, true);
			}
			planReactions(post);
			addPost(std::move(post));
		}

		void Network::maybeWrite(uint64_t time)
		{
			// Friends write now and then, and he wants something
			if (countUnread() >= 4)
				return;
			if (isThere(WAWARIO) && chance(35))
			{
				const std::vector<Message>& messages = mThreads[WAWARIO].mMessages;
				int unanswered = 0;
				for (size_t k = messages.size(); k > 0 && !messages[k - 1].mIsOwn; --k)
					++unanswered;
				if (unanswered < 4)
					plan(Job::MESSAGE, time, 0, WAWARIO, (unanswered > 0 && chance(75)) ? DM_NAG : DM_FIRST);
				return;
			}
			uint8_t best = SONIC;
			int bestPoints = -1000;
			for (int k = 1; k < NUM_WHO; ++k)
			{
				if (!isThere((uint8_t)k) || k == WAWARIO || mFriendship[k] < 0 || mThreads[k].mUnread > 0)
					continue;
				const int points = mFriendship[k] + random(14) - ((k == CLAUDE) ? 9 : 0);
				if (points > bestPoints)
				{
					bestPoints = points;
					best = (uint8_t)k;
				}
			}
			if (bestPoints > -1000)
				plan(Job::MESSAGE, time, 0, best, DM_FIRST);
		}

		void Network::finishPicture(Post& post, const std::string& text, bool hasPicture)
		{
			// What the text is about is what's to be seen
			Picture& picture = post.mPicture;
			const uint8_t author = post.mAuthor;
			const bool hasSticker = (picture.mSticker != Picture::Sticker::NONE);
			const Picture::Light light = hasWord(text, "moon|moonlight") ? Picture::Light::MOON : hasWord(text, "sunset|sunrise|evening") ? Picture::Light::SUNSET : hasWord(text, "rain|raining|rained|storm|thunder") ? Picture::Light::RAIN
									   : hasWord(text, "snow|snowed|snowing|snowman|blizzard") ? Picture::Light::SNOW : hasWord(text, "night|midnight|star are|stars are|the stars|asleep|dark|fireflies") ? Picture::Light::NIGHT : Picture::Light::DAY;
			int item = findItem(text);
			if (author == CREAM && text.find("Cheese") != std::string::npos)
				item = findItem("a stuffed chao");		// That's not something to eat!
			const uint8_t who = (post.mFill.get(Blank::WHO) != post.mAuthor) ? post.mFill.get(Blank::WHO) : (uint8_t)NONE;
			const auto addWho = [&]()
			{
				picture.mSticker = (who == ROBOTNIK) ? Picture::Sticker::ROBOTNIK : (who == WAWARIO) ? Picture::Sticker::WAWARIO : Picture::Sticker::FACE;
				picture.mWhat = who;
				picture.mMood = (uint8_t)((post.mIntent == Intent::PRAISE) ? random(3) : (post.mIntent == Intent::SHADE || post.mIntent == Intent::COMPLAIN) ? 3 + random(2) : random(6));
				if (who == WAWARIO)
					picture.mMood &= 3;
			};

			if (!hasPicture)
			{
				const bool isWorthIt = (item >= 0 && chance(60)) || (light != Picture::Light::DAY && chance(50)) || (who < NUM_WHO && who != PLAYER && chance(20));
				if (!isWorthIt)
					return;
				picture = makePicture(author, post.mFill);
			}
			// Somewhere it's called differently
			if (post.mFill.get(Blank::PLACE) == NONE || text.find(getWord(Blank::PLACE, post.mFill.get(Blank::PLACE))) == std::string::npos)
			{
				const int place = hasWord(text, "island|altar") ? 0 : hasWord(text, "water|swim|swimming|dive|diving|pool|bubbles") ? 1 : hasWord(text, "snow|ice|cold|freezing|blizzard") ? 4 : hasWord(text, "factory|dock|harbor") ? 5
								: hasWord(text, "forest|tree|woods|leaves") ? 6 : hasWord(text, "airship|engine|flight") ? 7 : hasWord(text, "sand|desert|ghost|tomb") ? 8 : hasWord(text, "lava|volcano|cave|hot") ? 9
								: hasWord(text, "sky|cloud|clouds|sunrise|sunset") ? 11 : hasWord(text, "fortress|egg robo|space") ? 12 : hasWord(text, "casino|balloon|balloons|party|circus") ? 3 : hasWord(text, "ruins|mud") ? 2
								: (author == KNUCKLES && chance(60)) ? (chance(50) ? 0 : 10) : -1;
				if (place >= 0)
				{
					Fill fill;
					fill.set(Blank::PLACE, (uint8_t)place);
					picture.mPlace = makePicture(author, fill).mPlace;
				}
			}
			picture.mLight = light;
			if (!hasSticker)
			{
				if (item >= 0)
				{
					picture.mSticker = Picture::Sticker::ITEM;
					picture.mWhat = (uint8_t)item;
					picture.mMood = 0;
				}
				else if (who < NUM_WHO && who != PLAYER && !(hasPicture && chance(60)))
					addWho();
			}
			else if (picture.mSticker != Picture::Sticker::BADNIK)
			{
				// They look the way it sounds
				if (picture.mSticker == Picture::Sticker::FACE)
				{
					static const uint8_t HAPPY[4] = { 0, 1, 2, 5 };
					const bool isAngry = (post.mIntent == Intent::SHADE || post.mIntent == Intent::COMPLAIN || post.mIntent == Intent::YUCK);
					picture.mMood = hasWord(text, "tired|sleepy|cold|sick|sad|lost|help|ouch|ow|lonely|scared|dizzy") ? 3 : isAngry ? 4 : (post.mIntent == Intent::LOST) ? 3 : (post.mIntent == Intent::CHALLENGE) ? 5 : HAPPY[random(4)];
				}
				if (who < NUM_WHO && who != ROBOTNIK && who != WAWARIO && post.mIntent != Intent::SHADE)
					picture.mFriend = who;
			}
			else if (hasWord(text, "egg robo"))
			{
				for (int k = 0; k < badniks::NUM_BADNIKS; ++k)
				{
					if (std::string(badniks::getInfo(k).mName) == "Egg Robo")
						picture.mWhat = (uint8_t)k;
				}
			}
		}

		void Network::finishPost(Post& post, const char* line, OwnLook look, bool isPersonal)
		{
			const uint8_t author = post.mAuthor;
			post.mFill = makeFill(author, post.mIntent);
			if (isPersonal)
				post.mFill.set(Blank::WHO, PLAYER);
			for (int k = 0; k < NUM_BLANKS; ++k)
			{
				const int count = countOf(line, BLANK_NAMES[k]);
				if (count == 0 && !(k == (int)Blank::PLACE && look != OwnLook::NOTHING))
					post.mFill.mWords[k] = NONE;
				if (count >= 2)
				{
					do
						post.mFill.mSecond = pickWord((Blank)k);
					while (post.mFill.mSecond == post.mFill.mWords[k] || (k == 0 && post.mFill.mSecond == author));
				}
			}
			// Where it's about a picture, there has to be one of the place
			const auto hasPicture = [](int place)
			{
				for (int k = 0; k < NUM_PLACE_PICTURES; ++k)
				{
					if (getPlaceOfPicture(k) == place)
						return true;
				}
				return false;
			};
			while (look != OwnLook::NOTHING && !hasPicture((int)post.mFill.get(Blank::PLACE)))
				post.mFill.mWords[(int)Blank::PLACE] = pickWord(Blank::PLACE);
			std::string text = fillIn(line, post.mFill);
			if (nullptr == strstr(line, "{place}") && look != OwnLook::NOTHING)
			{
				post.mPicture = makePicture(author, post.mFill);
				post.mFill.set(Blank::PLACE, NONE);
			}
			else if (look != OwnLook::NOTHING)
				post.mPicture = makePicture(author, post.mFill);
			// What it's about, if it isn't one of the blanks
			std::string lower = text;
			for (char& c : lower)
				c = (char)std::tolower((unsigned char)c);
			for (const Blank blank : { Blank::PLACE, Blank::THING, Blank::FOOD })
			{
				for (int k = 0; k < getNumWords(blank) && post.mFill.get(blank) == NONE; ++k)
				{
					std::string word = getWord(blank, k);
					for (char& c : word)
						c = (char)std::tolower((unsigned char)c);
					if (lower.find(word) != std::string::npos)
						post.mFill.set(blank, (uint8_t)k);
				}
			}
			post.mText = speakLike(author, text);

			if (look == OwnLook::SELFIE)
			{
				post.mPicture.mSticker = (author == ROBOTNIK) ? Picture::Sticker::ROBOTNIK : (author == WAWARIO) ? Picture::Sticker::WAWARIO : Picture::Sticker::FACE;
				post.mPicture.mWhat = author;
				post.mPicture.mMood = (uint8_t)random(6);
			}
			else if (look == OwnLook::BADNIK)
			{
				post.mPicture.mSticker = Picture::Sticker::BADNIK;
				post.mPicture.mWhat = (uint8_t)random(badniks::NUM_BADNIKS - 1);
			}
			finishPicture(post, text, look != OwnLook::NOTHING);
			if (chance(55))
			{
				const Tone tone = (post.mIntent == Intent::SHADE || post.mIntent == Intent::COMPLAIN || post.mIntent == Intent::YUCK) ? Tone::RUDE : (post.mIntent == Intent::QUESTION || post.mIntent == Intent::RUMOR) ? Tone::ASK : Tone::NICE;
				post.mEmojis[0] = pickEmoji(author, tone);
				if (chance(35))
					post.mEmojis[1] = pickEmoji(author, tone);
				if (post.mEmojis[1] == post.mEmojis[0])
					post.mEmojis[1] = NONE;
			}
		}

		void Network::planReactions(const Post& post, int crowd, int scene)
		{
			const bool isOwn = isReal(post.mAuthor);
			const uint64_t time = post.mTime;

			// Everybody they talk about comes along for sure
			const uint8_t about[2] = { post.mFill.get(Blank::WHO), (post.mFill.get(Blank::WHO) != NONE && post.mFill.get(Blank::FOOD) != NONE) ? (uint8_t)NONE : post.mFill.mSecond };
			std::vector<uint8_t> guests;
			for (const uint8_t who : about)
			{
				if (who != NONE && who < NUM_WHO && who != PLAYER && who != post.mAuthor && (mIsShared || isThere(who)) && std::find(guests.begin(), guests.end(), who) == guests.end())
					guests.push_back(who);
			}
			const size_t numAbout = guests.size();
			std::vector<uint8_t> others;
			for (int k = 1; k < NUM_WHO; ++k)
			{
				if (k != post.mAuthor && (mIsShared || isThere((uint8_t)k)) && std::find(guests.begin(), guests.end(), (uint8_t)k) == guests.end() && (k != CLAUDE || chance(20)))
					others.push_back((uint8_t)k);
			}
			for (size_t k = others.size(); k > 1; --k)
				std::swap(others[k - 1], others[(size_t)random((int)k)]);
			// Friends read it first
			std::stable_sort(others.begin(), others.end(), [&](uint8_t a, uint8_t b)  { return getRelationToAuthor(a, post) > getRelationToAuthor(b, post) + 2; });
			guests.insert(guests.end(), others.begin(), others.end());

			const size_t numReacting = std::min(guests.size(), numAbout + (size_t)(isOwn ? (8 + random(5)) : (4 + random(5))));
			uint64_t when = time;
			for (size_t k = 0; k < numReacting; ++k)
			{
				when += (uint64_t)(isOwn ? (2 + random((k < 3) ? 4 : 14)) : (4 + random(26)));
				if (isThere(guests[k]))
					plan(Job::REACT, when, post.mId, guests[k]);
			}
			size_t numComments = std::min(guests.size(), std::max(numAbout, (size_t)(isOwn ? (3 + random(4)) : (1 + random(4)))));
			when = time;
			if (scene >= 0)
			{
				// They know each other. The rest only gets a word in afterwards
				for (int k = scene + 1; k < NUM_SCENE_LINES && !SCENES[k].mIsPost; ++k)
				{
					when += (uint64_t)(5 + strlen(SCENES[k].mText) / 9 + (size_t)random(5));
					plan(Job::SCENE, when, post.mId, SCENES[k].mWho, k);
				}
				numComments = (size_t)random(3);
			}
			for (size_t k = 0; k < numComments; ++k)
			{
				when += (uint64_t)(isOwn ? (6 + random((k == 0) ? 5 : 18)) : (12 + random(45)));
				if (isThere(guests[k]))
					plan(Job::COMMENT, when, post.mId, guests[k]);
			}
			// He sticks his nose into everything, above all where there's trouble. And sometimes he gets hungry there
			if (post.mAuthor != WAWARIO)
			{
				const bool isTrouble = (scene >= 0 || post.mIntent == Intent::SHADE || post.mIntent == Intent::CHALLENGE || post.mIntent == Intent::YUM);
				const bool isComing = chance(isTrouble ? 22 : 8);
				const bool isHungry = chance(isTrouble ? 9 : 5);
				when += (uint64_t)(10 + random(25));
				if (isComing && isThere(WAWARIO) && std::find(guests.begin(), guests.begin() + (ptrdiff_t)numComments, (uint8_t)WAWARIO) == guests.begin() + (ptrdiff_t)numComments)
					plan(Job::COMMENT, when, post.mId, WAWARIO);
				if (isHungry && isThere(WAWARIO))
					plan(Job::SNACK, when + 9, post.mId, WAWARIO);
			}

			// And the crowd of small birds
			if (!isOwn)
				crowd = 20 + getAccount(post.mAuthor).mChatty * 6 + random(120);
			crowd = crowd * (70 + random(80)) / 100;
			if (post.mPicture.mKind != Picture::Kind::NONE)
				crowd = crowd * 3 / 2;
			if (post.mEmojis[0] != NONE)
				crowd = crowd * 6 / 5;
			const int shareOfDislikes = (post.mIntent == Intent::SHADE || post.mIntent == Intent::YUCK) ? 40 : (post.mIntent == Intent::BRAG || post.mIntent == Intent::RUMOR) ? 16 : 6;
			const int dislikes = crowd * (random(shareOfDislikes) + shareOfDislikes / 2) / 100;
			const int likes = std::max(crowd - dislikes, 1);
			static const int SHARES[6] = { 6, 12, 20, 22, 22, 18 };
			static const int TIMES[6] = { 3, 12, 35, 90, 400, 2400 };
			for (int k = 0; k < 6; ++k)
			{
				if (likes * SHARES[k] / 100 > 0)
					plan(Job::CROWD, time + (uint64_t)(TIMES[k] + random(TIMES[k])), post.mId, 0, likes * SHARES[k] / 100);
				if (dislikes * SHARES[k] / 100 > 0)
					plan(Job::CROWD, time + (uint64_t)(TIMES[k] + random(TIMES[k])), post.mId, 1, dislikes * SHARES[k] / 100);
			}
			if (likes < 6)
				plan(Job::CROWD, time + 9, post.mId, 0, likes);

			// He reads everything
			const bool isAboutHim = (post.mFill.get(Blank::WHO) == WAWARIO);
			const bool isAboutGarlic = (post.mFill.get(Blank::FOOD) == GARLIC || (post.mFill.get(Blank::FOOD) != NONE && post.mFill.mSecond == GARLIC && !isAboutHim && countOf(post.mText, "garlic") > 0));
			if (isFriend(post.mAuthor))
			{
				// That's between him and them. What he eats there is gone here, too
				if (isThere(WAWARIO) && ((isAboutHim && (post.mIntent == Intent::SHADE || post.mIntent == Intent::RUMOR)) || (isAboutGarlic && post.mIntent == Intent::YUCK)))
					plan(Job::EAT, time + 14 + (uint64_t)random(12), post.mId, WAWARIO, -1);
			}
			else if (post.mAuthor != WAWARIO)
			{
				if (isAboutHim && (post.mIntent == Intent::SHADE || post.mIntent == Intent::RUMOR))
					annoy(55, post.mId, -1, time);
				else if (isAboutHim && post.mIntent == Intent::CHALLENGE)
					annoy(30, post.mId, -1, time);
				else if (isAboutHim && post.mIntent == Intent::PRAISE)
					annoy(-30, 0, -1, time);
				else if (isAboutGarlic && post.mIntent == Intent::YUCK)
					annoy(50, post.mId, -1, time);
				else if (isAboutGarlic && post.mIntent == Intent::YUM)
					annoy(-15, 0, -1, time);
				else if (post.mIntent == Intent::YUM && chance(7) && isThere(WAWARIO))
					plan(Job::EAT, time + 25 + (uint64_t)random(30), post.mId, WAWARIO, -1);		// It just looked delicious
			}
		}

		void Network::annoy(int points, uint32_t postId, int comment, uint64_t time)
		{
			mAnger = std::max(0, std::min(mAnger + points, 100));
			if (points > 0 && postId != 0 && mAnger >= IS_ANGRY)
			{
				for (const Event& event : mEvents)
				{
					if (event.mJob == Job::EAT && event.mPost == postId && event.mValue == comment)
						return;
				}
				plan(Job::EAT, time + 14 + (uint64_t)random(12), postId, WAWARIO, comment);
				mAnger -= 25;
			}
		}

		void Network::eat(uint64_t now)
		{
			if (mMeal.mPost != 0)
				finishMeal(now);
		}

		void Network::finishMeal(uint64_t time)
		{
			Post* post = access(mMeal.mPost);
			const int index = mMeal.mComment;
			mMeal = Meal();
			touch();
			if (nullptr == post || post->mIsEaten || index >= (int)post->mComments.size())
				return;
			uint8_t victim = post->mAuthor;
			if (index < 0)
			{
				post->mIsEaten = true;
				post->mReview = (uint8_t)random(NUM_REVIEWS);
			}
			else
			{
				Comment& comment = post->mComments[(size_t)index];
				comment.mIsEaten = true;
				victim = comment.mAuthor;
			}
			++mNumEaten;
			mAnger = std::max(mAnger - 20, 0);
			mKnowsWawario = true;
			if (victim == PLAYER)
			{
				if (!mIsOpen)
					mNews = std::min(mNews + 1, 99);
				notify(Notice::Why::EATEN, WAWARIO, post->mId, (index < 0) ? 0 : getCommentKey(post->mComments[(size_t)index]), time);
				plan(Job::MESSAGE, time + 5, 0, WAWARIO, DM_BURP);
			}
		}

		void Network::doReact(Post& post, uint8_t who, uint64_t time)
		{
			const uint32_t bit = (1u << who);
			if ((post.mLikedBy | post.mDislikedBy) & bit)
				return;
			const Account& account = getAccount(who);
			const uint8_t about = post.mFill.get(Blank::WHO);
			int points = 1 + getRelationToAuthor(who, post) + random(4) - 1;
			if (about == who)
				points += (post.mIntent == Intent::PRAISE) ? 4 : (post.mIntent == Intent::SHADE) ? -7 : (post.mIntent == Intent::RUMOR) ? -4 : 0;
			else if (about != NONE && about < NUM_WHO)
			{
				const int relation = getRelation(who, about);
				points += (post.mIntent == Intent::PRAISE) ? relation : (post.mIntent == Intent::SHADE) ? (-relation - 1) : 0;
			}
			if (post.mFill.get(Blank::FOOD) == account.mFood)
				points += (post.mIntent == Intent::YUCK) ? -5 : 2;
			if (post.mFill.get(Blank::PLACE) == account.mPlace)
				points += 1;
			if (post.mIntent == Intent::BRAG && (who == METAL || who == ROBOTNIK || who == SHADOW))
				points -= 2;
			if (points >= 2)
				post.mLikedBy |= bit;
			else if (points <= -2)
				post.mDislikedBy |= bit;
			else
				return;
			if (post.mAuthor == PLAYER)
			{
				if (!mIsOpen)
					mNews = std::min(mNews + 1, 99);
				notify(((post.mLikedBy & bit) != 0) ? Notice::Why::LIKED : Notice::Why::DISLIKED, who, post.mId, 0, time);
			}
			touch();
		}

		void Network::addComment(Post& post, Comment&& comment)
		{
			// There's still room for real players, and for whoever answers them
			const bool isForReal = std::any_of(post.mComments.begin(), post.mComments.end(), [&](const Comment& other)  { return comment.mReplyTo != 0 && isReal(other.mAuthor) && getCommentKey(other) == comment.mReplyTo; });
			if (post.mComments.size() >= (size_t)((isReal(comment.mAuthor) || isForReal) ? MAX_ALL_COMMENTS : MAX_COMMENTS))
				return;
			bool isAnswer = false;
			for (const Comment& other : post.mComments)
				isAnswer = isAnswer || (comment.mReplyTo != 0 && other.mAuthor == PLAYER && getCommentKey(other) == comment.mReplyTo);
			if ((isAnswer || post.mAuthor == PLAYER) && comment.mAuthor != PLAYER)
			{
				if (!mIsOpen)
					mNews = std::min(mNews + 1, 99);
				notify(isAnswer ? Notice::Why::ANSWERED : Notice::Why::COMMENTED, comment.mAuthor, post.mId, getCommentKey(comment), comment.mTime);
			}
			post.mComments.push_back(std::move(comment));
			touch();
		}

		void Network::doComment(Post& post, uint8_t who, uint64_t time)
		{
			if (post.mComments.size() >= MAX_COMMENTS)
				return;
			const uint8_t about = post.mFill.get(Blank::WHO);
			const bool isAboutThem = (about == who);
			int situation = ON_POST + (int)post.mIntent;
			if (isAboutThem)
				situation = (post.mIntent == Intent::PRAISE) ? ON_PRAISED : (post.mIntent == Intent::SHADE) ? ON_SHADED : (post.mIntent == Intent::RUMOR) ? ON_RUMORED : (post.mIntent == Intent::CHALLENGE) ? ON_CHALLENGED : situation;
			else if (post.mIntent == Intent::SHADE && about < NUM_WHO && getRelation(who, about) >= 2)
				situation = ON_FRIEND_SHADED;

			// Somebody who doesn't like the author isn't nice, and the other way round
			const int relation = getRelationToAuthor(who, post);
			std::vector<const char*> lines;
			const bool wantsOwn = chance(50);
			for (int round = 0; round < 3 && lines.empty(); ++round)
			{
				for (int k = 0; k < NUM_LINES; ++k)
				{
					const Line& line = LINES[k];
					if (line.mSituation != situation || (line.mWho != who && line.mWho != ANYBODY))
						continue;
					if (round == 0 && line.mWho == ANYBODY && wantsOwn)
						continue;
					if (round < 2 && line.mWho == ANYBODY && ((relation >= 2 && line.mTone == Tone::RUDE && situation < ON_PRAISED) || (relation <= -2 && line.mTone == Tone::NICE)))
						continue;
					if (nullptr != strstr(line.mText, "{them}") && (about == NONE || about == who))
						continue;
					if (nullptr != strstr(line.mText, "{food}") && post.mFill.get(Blank::FOOD) == NONE && (post.mIntent == Intent::YUM || post.mIntent == Intent::YUCK))
						continue;
					if (nullptr != strstr(line.mText, "{place}") && post.mFill.get(Blank::PLACE) == NONE)
						continue;
					if (line.mTone == Tone::RUDE && line.mWho == ANYBODY && situation < ON_PRAISED && (who == CREAM || who == RAY || who == MIGHTY || who == TAILS || who == CLAUDE))
						continue;
					lines.push_back(line.mText);
				}
			}
			// Nobody says what somebody else has said already
			lines.erase(std::remove_if(lines.begin(), lines.end(), [&](const char* line)
			{
				for (const Comment& comment : post.mComments)
				{
					if (isAlike(line, comment.mText))
						return true;
				}
				return false;
			}), lines.end());
			const char* text = choose(lines);
			if (nullptr == text)
				return;
			Comment comment;
			bool isGeneral = false;
			for (int k = 0; k < NUM_LINES; ++k)
			{
				if (LINES[k].mText == text)
				{
					comment.mTone = LINES[k].mTone;
					isGeneral = (LINES[k].mWho == ANYBODY);
				}
			}
			Fill fill = makeFill(who, post.mIntent);
			for (int k = 1; k < NUM_BLANKS; ++k)
			{
				if (post.mFill.mWords[k] != NONE)
					fill.mWords[k] = post.mFill.mWords[k];
			}
			fill.set(Blank::WHO, post.mAuthor);
			std::string filled = text;
			replaceAll(filled, "{them}", (about != NONE) ? getName(about) : std::string());
			comment.mAuthor = who;
			comment.mTime = time;
			for (const Comment& other : post.mComments)
			{
				if (isGeneral && other.mText.length() > strlen(text) && other.mText.find(filled.substr(0, std::min(filled.find('{'), (size_t)24))) != std::string::npos)
					return;			// It's been said, only with other words before
			}
			if (isGeneral && filled[0] != '*' && filled.length() < 70 && chance(60))
			{
				std::vector<const char*> openers;
				for (const Openers& line : OPENERS)
				{
					for (int k = 0; k < 9 && line.mWho == who && nullptr != line.mTexts[k]; ++k)
						openers.push_back(line.mTexts[k]);
				}
				const char* opener = choose(openers);
				if (nullptr != opener && !isAlike(opener, filled))
					filled = std::string(opener) + " " + filled;
			}
			comment.mText = speakLike(who, fillIn(filled.c_str(), fill));
			for (const Comment& other : post.mComments)
			{
				if (other.mText == comment.mText)
					return;			// It's been said
			}
			comment.mEmoji = fitEmoji(who, chance((who == WAWARIO) ? 80 : 45) ? pickEmoji(who, comment.mTone) : (uint8_t)NONE, comment.mText);
			const Tone tone = comment.mTone;
			const int index = (int)post.mComments.size();
			addComment(post, std::move(comment));

			// The author says something, too
			if (!isReal(post.mAuthor) && post.mAuthor != who && chance((tone == Tone::RUDE) ? 65 : 45))
				plan(Job::ANSWER, time + 4 + getWait(post.mAuthor, (uint32_t)random(0x10000)), post.mId, post.mAuthor, index);
			if (tone == Tone::RUDE && post.mAuthor == VECTOR)
				warnAboutVector(post, getCommentKey(post.mComments[(size_t)index]), time);
			// Not at him, though
			if (post.mAuthor == WAWARIO && tone == Tone::RUDE && chance(50))
				plan(Job::EAT, time + 12 + (uint64_t)random(15), post.mId, WAWARIO, index);
			// The player's posts can lead to a message
			if (post.mAuthor == PLAYER && situation == ON_SHADED && chance(60))
				plan(Job::MESSAGE, time + 6 + (uint64_t)random(20), 0, who, DM_HURT);
			else if (post.mAuthor == PLAYER && tone == Tone::NICE && getFriendship(who) >= 3 && chance(25))
				plan(Job::MESSAGE, time + 10 + (uint64_t)random(30), 0, who, DM_FAN);
		}

		void Network::doAnswer(Post& post, uint8_t who, int index, uint64_t time)
		{
			const bool isReader = (index & IS_READER) != 0;
			index &= 0xff;
			if (index >= (int)post.mComments.size() || post.mComments[(size_t)index].mIsEaten)
				return;
			const Comment to = post.mComments[(size_t)index];
			const uint32_t key = getCommentKey(to);
			if (who == OMOCHAO)
			{
				static const char* const HINTS[8] = { "Tap my face to hear that again!", "Did you know? You can answer comments! Like you just did!", "If you fall down, you'll be lower than before!", "Rings are good! Spikes are not!",
													  "To stop reading this, stop reading this!", "Hello! I'm Omochao! I can't be muted!", "You look like you need a hint. Here's a hint!", "Press the jump button to jump!" };
				Comment comment;
				comment.mAuthor = OMOCHAO;
				comment.mReplyTo = key;
				comment.mTime = time;
				comment.mText = HINTS[random(8)];
				addComment(post, std::move(comment));
				return;
			}
			// How long has this been going back and forth, and does it go back to them?
			int depth = 0;
			bool isBack = false;
			for (uint32_t before = to.mReplyTo; before != 0 && depth < 8; )
			{
				const auto it = std::find_if(post.mComments.begin(), post.mComments.end(), [&](const Comment& other)  { return getCommentKey(other) == before; });
				if (it == post.mComments.end())
					break;
				isBack = isBack || (depth == 0 && it->mAuthor == who);
				before = it->mReplyTo;
				++depth;
			}
			const bool isRude = (to.mTone == Tone::RUDE);
			const int situation = isReader ? (isRude ? ON_FIGHT : ON_BUTT_IN) : (isBack && !isReal(to.mAuthor)) ? (isRude ? ON_ARGUE : ON_BACK) : (to.mTone == Tone::RUDE) ? ON_RUDE : (to.mTone == Tone::FUNNY) ? ON_FUNNY : (to.mTone == Tone::ASK || to.mTone == Tone::INVITE) ? ON_ASK : ON_NICE;
			std::vector<const char*> own;
			std::vector<const char*> all;
			for (int k = 0; k < NUM_LINES; ++k)
			{
				if (LINES[k].mSituation == situation && (LINES[k].mWho == who || LINES[k].mWho == ANYBODY))
					((LINES[k].mWho == who) ? own : all).push_back(LINES[k].mText);
			}
			const auto isSaid = [&](const char* line)
			{
				return std::any_of(post.mComments.begin(), post.mComments.end(), [&](const Comment& other)  { return isAlike(line, other.mText); });
			};
			own.erase(std::remove_if(own.begin(), own.end(), isSaid), own.end());
			all.erase(std::remove_if(all.begin(), all.end(), isSaid), all.end());
			const char* text = choose((!own.empty() && (all.empty() || chance(75))) ? own : all);
			if (nullptr == text)
				return;
			Fill fill = makeFill(who, post.mIntent);
			fill.set(Blank::WHO, to.mAuthor);
			Comment comment;
			comment.mAuthor = who;
			comment.mTime = time;
			comment.mReplyTo = key;
			comment.mTone = (situation == ON_RUDE || situation == ON_ARGUE) ? Tone::RUDE : Tone::NICE;
			comment.mText = speakLike(who, fillIn(text, fill));
			const bool isLate = (time >= to.mTime + IS_LATE);
			if (isLate && !isReader && comment.mText.length() < 90 && chance(65))
			{
				std::vector<const char*> excuses;
				for (const char* excuse : getPatience(who).mExcuses)
				{
					if (nullptr != excuse && !isSaid(excuse))
						excuses.push_back(excuse);
				}
				const char* excuse = choose(excuses);
				if (nullptr != excuse)
					comment.mText = std::string(excuse) + " " + comment.mText;
			}
			comment.mEmoji = fitEmoji(who, chance((who == WAWARIO) ? 80 : 45) ? pickEmoji(who, comment.mTone) : (uint8_t)NONE, comment.mText);
			const Tone tone = comment.mTone;
			const int number = (int)post.mComments.size();
			if (number >= (isReal(to.mAuthor) ? MAX_ALL_COMMENTS : MAX_COMMENTS))
				return;
			addComment(post, std::move(comment));
			if (tone == Tone::RUDE && !isReader && (who == VECTOR || to.mAuthor == VECTOR))
				warnAboutVector(post, getCommentKey(post.mComments[(size_t)number]), time);

			// And it goes back, a few times at most
			if (depth < 4 && !isReal(to.mAuthor) && to.mAuthor != who && chance(isReader ? 20 : ((tone == Tone::RUDE) ? 55 : 30) - depth * 10) && isThere(to.mAuthor))
				plan(Job::ANSWER, time + 5 + getWait(to.mAuthor, (uint32_t)random(0x10000)), post.mId, to.mAuthor, number);
			// Others read along
			if (!isReader && chance((tone == Tone::RUDE) ? 30 : 14))
			{
				const uint8_t reader = chance(35) ? (uint8_t)WAWARIO : pickWord(Blank::WHO);
				const uint64_t when = time + 10 + (uint64_t)random(20) + ((reader < NUM_WHO) ? getWait(reader, (uint32_t)random(0x10000)) : 0);
				if (reader != PLAYER && reader != who && reader != to.mAuthor && reader < NUM_WHO && isThere(reader))
					plan(Job::ANSWER, when, post.mId, reader, number | IS_READER);
			}
		}

		void Network::warnAboutVector(Post& post, uint32_t replyTo, uint64_t time)
		{
			// Every single time
			for (const Comment& comment : post.mComments)
			{
				if (comment.mAuthor == OMOCHAO && comment.mText == VECTOR_WARNING)
					return;
			}
			if (post.mComments.size() >= MAX_ALL_COMMENTS)
				return;
			Comment comment;
			comment.mAuthor = OMOCHAO;
			comment.mReplyTo = replyTo;
			comment.mTime = time;
			comment.mText = VECTOR_WARNING;
			post.mComments.push_back(std::move(comment));
			touch();
		}


		// ----- The player -----

		uint32_t Network::post(const Template& text, const Fill& fill, const uint8_t emojis[3], const Picture& picture, uint64_t now)
		{
			Post post;
			post.mId = getRealKey(mWorld.mPlayerId, mNextId++);
			post.mAuthor = PLAYER;
			for (int k = 1; k < NUM_WHO; ++k)
				post.mBonds |= (uint64_t)(std::max(-3, std::min(getRelation((uint8_t)k, PLAYER), 3)) + 3) << (3 * (k - 1));
			post.mTime = now;
			post.mIntent = (Intent)text.mMeaning;
			post.mFill = fill;
			for (int k = 0; k < NUM_BLANKS; ++k)
			{
				if (countOf(text.mText, BLANK_NAMES[k]) == 0)
					post.mFill.mWords[k] = NONE;
			}
			for (int k = 0; k < 3; ++k)
				post.mEmojis[k] = emojis[k];
			post.mPicture = picture;
			post.mText = speakLike(PLAYER, fillIn(text.mText, fill));
			++mNumOwnPosts;
			// The same again gets boring
			int same = 0;
			for (size_t k = 0; k < std::min<size_t>(mPosts.size(), 12); ++k)
				same += (mPosts[k].mAuthor == PLAYER && mPosts[k].mText == post.mText) ? 1 : 0;
			const int crowd = (4 + (int)(mFollowers / 6)) / (1 + same * 3);
			{
				SameEverywhere shared(*this, getSeed(post.mId, 2));
				planReactions(post, crowd);
			}

			// For the friends
			for (int group = 0; group < getNumGroups(Kind::POST); ++group)
			{
				const std::vector<const Template*>& templates = getTemplates(Kind::POST, group);
				const auto it = std::find(templates.begin(), templates.end(), &text);
				if (it == templates.end())
					continue;
				std::vector<uint8_t> data;
				data.push_back(ENTRY_POST);
				put(data, post.mId, 4);
				put(data, now, 4);
				data.push_back((uint8_t)group);
				data.push_back((uint8_t)(it - templates.begin()));
				uint32_t mention = 0;
				for (int k = 0; k <= NUM_BLANKS; ++k)
				{
					uint8_t word = (k < NUM_BLANKS) ? post.mFill.mWords[k] : post.mFill.mSecond;
					if ((k == 0 || (k == NUM_BLANKS && countOf(text.mText, "{who}") >= 2)) && word != NONE && isFriend(word))
					{
						if (mention == 0 && isThere(word))
						{
							mention = getPersonHash(mPeople[word - FIRST_FRIEND].mId);
							word = WORD_FRIEND;
						}
						else
							word = WORD_SOMEBODY;
					}
					data.push_back(word);
				}
				for (const uint8_t emoji : post.mEmojis)
					data.push_back(emoji);
				const bool canSend = (picture.mKind == Picture::Kind::PLACE);		// A photo is too big for that
				data.push_back(canSend ? (uint8_t)((picture.mSticker == Picture::Sticker::ITEM) ? 0xf1 : (1 | ((int)picture.mSticker << 1) | (picture.mMood << 4))) : 0);	// Builds that don't know items show the place alone
				data.push_back(canSend ? picture.mPlace : 0);
				data.push_back(canSend ? picture.mView : 0);
				data.push_back(canSend ? picture.mWhat : 0);
				put(data, mention, 4);
				put(data, post.mBonds, 8);
				put(data, (uint64_t)std::min(crowd, 65535), 2);
				share(ENTRY_POST, post.mId, 0, now, data);
			}

			const uint8_t about = post.mFill.get(Blank::WHO);
			if (about != NONE)
				befriend(about, (post.mIntent == Intent::PRAISE) ? 2 : (post.mIntent == Intent::SHADE) ? -3 : (post.mIntent == Intent::RUMOR) ? -1 : 0);
			const uint32_t id = post.mId;
			addPost(std::move(post));
			return id;
		}

		bool Network::comment(uint32_t postId, const Template& text, const Fill& fill, uint8_t emoji, uint64_t now, uint32_t replyTo)
		{
			Post* post = access(postId);
			if (nullptr == post || post->mIsEaten || post->mComments.size() >= MAX_ALL_COMMENTS)
				return false;
			Comment comment;
			comment.mAuthor = PLAYER;
			comment.mTone = (Tone)text.mMeaning;
			comment.mTime = now;
			comment.mEmoji = emoji;
			comment.mText = speakLike(PLAYER, fillIn(text.mText, fill));
			comment.mKey = getRealKey(mWorld.mPlayerId, mNextId++);
			comment.mReplyTo = replyTo;
			const Tone tone = comment.mTone;
			const uint32_t seed = getSeed(postId, getHash(comment.mText));
			for (int group = 0; group < getNumGroups(Kind::COMMENT); ++group)
			{
				const std::vector<const Template*>& templates = getTemplates(Kind::COMMENT, group);
				const auto it = std::find(templates.begin(), templates.end(), &text);
				if (it == templates.end())
					continue;
				std::vector<uint8_t> data;
				data.push_back(ENTRY_COMMENT);
				put(data, postId, 4);
				put(data, now, 4);
				put(data, comment.mKey, 4);
				data.push_back((uint8_t)group);
				data.push_back((uint8_t)(it - templates.begin()));
				for (int k = 0; k <= NUM_BLANKS; ++k)
				{
					uint8_t word = (k < NUM_BLANKS) ? fill.mWords[k] : fill.mSecond;
					if ((k == 0 || (k == NUM_BLANKS && countOf(text.mText, "{who}") >= 2)) && word != NONE && isReal(word))
						word = std::any_of(post->mComments.begin(), post->mComments.end(), [&](const Comment& other)  { return replyTo != 0 && other.mAuthor == word && getCommentKey(other) == replyTo; }) ? WORD_REPLIED : (word == post->mAuthor) ? WORD_AUTHOR : WORD_SOMEBODY;
					data.push_back(word);
				}
				data.push_back(emoji);
				put(data, replyTo, 4);
				share(ENTRY_COMMENT, postId, comment.mKey, now, data);
			}
			const int index = (int)post->mComments.size();
			addComment(*post, std::move(comment));

			// For whom is it? If it doesn't say so, for the author, or on an own post for the last one who wrote
			uint8_t to = post->mAuthor;
			for (int k = 0; k < index && replyTo != 0; ++k)
			{
				if (getCommentKey(post->mComments[(size_t)k]) == replyTo)
				{
					to = post->mComments[(size_t)k].mAuthor;
					break;
				}
			}
			for (int k = index - 1; k >= 0 && to == PLAYER && replyTo == 0; --k)
				to = (post->mComments[(size_t)k].mIsEaten || isReal(post->mComments[(size_t)k].mAuthor)) ? (uint8_t)PLAYER : post->mComments[(size_t)k].mAuthor;
			if (to == OMOCHAO)
				plan(Job::ANSWER, now + 4, postId, OMOCHAO, index);
			if (tone == Tone::RUDE && to == VECTOR)
				warnAboutVector(*post, getCommentKey(post->mComments[(size_t)index]), now);
			if (!isReal(to))
			{
				befriend(to, (tone == Tone::RUDE) ? -2 : 1);
				plan(Job::ANSWER, now + 2 + getWait(to, seed), postId, to, index);
				if (tone != Tone::RUDE || getRelation(to, PLAYER) > 0)
					plan(Job::LIKE_COMMENT, now + 3 + (uint64_t)random(5), postId, to, index);
			}
			for (int k = 0; k < 3; ++k)
			{
				SameEverywhere shared(*this, getSeed(seed, (uint32_t)k));
				const uint8_t who = pickWord(Blank::WHO);
				if (who != to && chance((tone == Tone::RUDE) ? 25 : 60))
					plan(Job::LIKE_COMMENT, now + 5 + (uint64_t)random(40), postId, who, index);
			}
			if (to == WAWARIO)
				annoy((tone == Tone::RUDE) ? 45 : -10, (tone == Tone::RUDE) ? postId : 0, index, now);
			else if (fill.get(Blank::FOOD) == GARLIC && tone == Tone::RUDE && nullptr != strstr(text.mText, "{food}"))
				annoy(45, postId, index, now);
			else if (fill.get(Blank::WHO) == WAWARIO && nullptr != strstr(text.mText, "{who}"))
				annoy((tone == Tone::RUDE) ? 45 : 5, postId, index, now);
			return true;
		}

		void Network::react(uint32_t postId, bool like, uint64_t now)
		{
			Post* post = access(postId);
			if (nullptr == post || post->mIsEaten)
				return;
			uint32_t& chosen = like ? post->mLikedBy : post->mDislikedBy;
			uint32_t& other = like ? post->mDislikedBy : post->mLikedBy;
			const bool wasSet = (chosen & 1) != 0;
			const bool wasOther = (other & 1) != 0;
			chosen ^= 1;
			other &= ~1u;
			{
				std::vector<uint8_t> data;
				data.push_back(ENTRY_REACT);
				put(data, postId, 4);
				put(data, now, 4);
				data.push_back((post->mLikedBy & 1) ? 1 : (post->mDislikedBy & 1) ? 2 : 0);
				share(ENTRY_REACT, postId, 0, now, data);
			}
			const int points = (wasSet ? 0 : (like ? 1 : -1)) - (wasSet ? (like ? 1 : -1) : 0) - (wasOther ? (like ? -1 : 1) : 0);
			befriend(post->mAuthor, points);
			if (post->mAuthor == WAWARIO)
				annoy(points * -18, 0, -1, now);
			// A dislike too many, and he pays the player's own page a visit
			if (post->mAuthor == WAWARIO && !like && !wasSet && mAnger >= IS_ANGRY)
			{
				for (const Post& own : mPosts)
				{
					if (own.mAuthor == PLAYER && !own.mIsEaten)
					{
						annoy(1, own.mId, -1, now);
						break;
					}
				}
			}
			touch();
		}

		void Network::likeComment(uint32_t postId, int index)
		{
			Post* post = access(postId);
			if (nullptr == post || index < 0 || index >= (int)post->mComments.size() || post->mComments[(size_t)index].mIsEaten || post->mComments[(size_t)index].mAuthor == PLAYER)
				return;
			Comment& comment = post->mComments[(size_t)index];
			comment.mLikedBy ^= 1;
			{
				const uint32_t key = getCommentKey(comment);
				std::vector<uint8_t> data;
				data.push_back(ENTRY_LIKE_COMMENT);
				put(data, postId, 4);
				put(data, mNow, 4);
				put(data, key, 4);
				data.push_back((uint8_t)(comment.mLikedBy & 1));
				share(ENTRY_LIKE_COMMENT, postId, key, mNow, data);
			}
			befriend(comment.mAuthor, (comment.mLikedBy & 1) ? 1 : -1);
			touch();
		}

		bool Network::erase(uint32_t postId)
		{
			for (size_t k = 0; k < mPosts.size(); ++k)
			{
				if (mPosts[k].mId != postId || mPosts[k].mAuthor != PLAYER)
					continue;
				if (mMeal.mPost == postId)
					mMeal = Meal();
				mPosts.erase(mPosts.begin() + (ptrdiff_t)k);
				mNotices.erase(std::remove_if(mNotices.begin(), mNotices.end(), [&](const Notice& notice)  { return notice.mPost == postId; }), mNotices.end());
				mEntries.erase(std::remove_if(mEntries.begin(), mEntries.end(), [&](const Entry& entry)  { return entry.mKey == postId; }), mEntries.end());
				std::vector<uint8_t> data;
				data.push_back(ENTRY_ERASE);
				put(data, postId, 4);
				put(data, mNow, 4);
				share(ENTRY_ERASE, postId, 0, mNow, data);
				touch();
				return true;
			}
			return false;
		}


		// ----- Friends -----

		std::string Network::getHandle(uint8_t who) const
		{
			if (who == OMOCHAO)
				return "always_helpful";
			if (!isFriend(who))
				return getAccount(who).mHandle;
			std::string handle;
			for (const char c : getName(who))
			{
				if (std::isalnum((unsigned char)c))
					handle += (char)std::tolower((unsigned char)c);
			}
			return handle.empty() ? std::string("friend") : handle.substr(0, 14);
		}

		bool Network::takeFriendNews(std::string& outText)
		{
			if (mFriendNews.empty())
				return false;
			outText.swap(mFriendNews);
			mFriendNews.clear();
			return true;
		}

		void Network::share(uint8_t kind, uint32_t key, uint32_t other, uint64_t time, const std::vector<uint8_t>& data)
		{
			// Nobody else has the personal ones
			if ((key >= FIRST_PERSONAL_ID && key < FIRST_REAL_ID) || mWorld.mPlayerId == 0 || data.size() != ENTRY_SIZES[kind])
				return;
			mEntries.erase(std::remove_if(mEntries.begin(), mEntries.end(), [&](const Entry& entry)  { return entry.mKind == kind && entry.mKey == key && entry.mOther == other; }), mEntries.end());
			Entry entry;
			entry.mKind = kind;
			entry.mKey = key;
			entry.mOther = other;
			entry.mTime = time;
			entry.mData = data;
			mEntries.push_back(entry);
			if (mEntries.size() > MAX_ENTRIES)
				mEntries.erase(mEntries.begin());
			++mSharedChange;
			touch();
		}

		std::vector<std::vector<uint8_t>> Network::makePages(uint64_t now) const
		{
			std::vector<std::vector<uint8_t>> pages;
			for (size_t k = mEntries.size(); k > 0; --k)
			{
				const Entry& entry = mEntries[k - 1];
				if (entry.mTime + SHARE_TIME < now)
					continue;
				size_t page = 0;
				while (page < pages.size() && pages[page].size() + entry.mData.size() > PAGE_SIZE)
					++page;
				if (page == pages.size())
				{
					pages.emplace_back();
					put(pages.back(), getTextsHash(), 4);
				}
				pages[page].insert(pages[page].end(), entry.mData.begin(), entry.mData.end());
			}
			return pages;
		}

		uint8_t Network::findFriend(const Person& person, bool canAdd)
		{
			int place = -1;
			for (int k = 0; k < MAX_FRIENDS; ++k)
			{
				if (mPeople[k].mId == person.mId)
				{
					mPeople[k].mName = person.mName;
					mPeople[k].mCharacters = person.mCharacters;
					mPeople[k].mLastSeen = person.mLastSeen;
					return (uint8_t)(FIRST_FRIEND + k);
				}
				if (place < 0 || mPeople[k].mLastSeen < mPeople[place].mLastSeen)
					place = k;
			}
			if (!canAdd)
				return NONE;
			forgetFriend((uint8_t)(FIRST_FRIEND + place));
			mPeople[place] = person;
			touch();
			return (uint8_t)(FIRST_FRIEND + place);
		}

		void Network::forgetFriend(uint8_t who)
		{
			if (!isThere(who))
				return;
			const uint32_t bit = (1u << who);
			mPosts.erase(std::remove_if(mPosts.begin(), mPosts.end(), [&](const Post& post)  { return post.mAuthor == who; }), mPosts.end());
			for (Post& post : mPosts)
			{
				post.mLikedBy &= ~bit;
				post.mDislikedBy &= ~bit;
				for (Comment& comment : post.mComments)
				{
					comment.mLikedBy &= ~bit;
					if (comment.mAuthor == who)			// The others have their numbers
					{
						comment.mAuthor = SOMEBODY;
						comment.mIsEaten = true;
					}
				}
			}
			mNotices.erase(std::remove_if(mNotices.begin(), mNotices.end(), [&](const Notice& notice)  { return notice.mWho == who; }), mNotices.end());
			mPeople[who - FIRST_FRIEND] = Person();
		}

		bool Network::onPage(const Person& from, const std::vector<uint8_t>& page, uint64_t now)
		{
			// It comes from outside, so anything can be in there
			if (from.mId == 0 || from.mId == mWorld.mPlayerId || page.size() < 5 || page.size() > PAGE_SIZE)
				return false;
			const bool hasSameTexts = (read(&page[0], 4) == getTextsHash());
			uint8_t me = findFriend(from, false);
			const uint32_t changeBefore = mChange;
			const auto findTarget = [&](uint32_t key) -> Post*
			{
				Post* post = access(key);
				if (nullptr == post && hasSameTexts && key < FIRST_PERSONAL_ID && (getMainNumber(key) >= 0 || isExtraSlot(key)) && getSlotTime(key) <= now && getSlotTime(key) + SHARE_TIME > now)
				{
					// One this console missed: it can be made up for
					makeSharedPost(key);
					post = access(key);
				}
				return (nullptr != post && !post->mIsEaten && (hasSameTexts || key >= FIRST_REAL_ID)) ? post : nullptr;
			};
			const auto tell = [&](const Post& post, const std::string& text)
			{
				if (post.mAuthor != PLAYER)
					return;
				mFriendNews = text;
				if (!mIsOpen)
					mNews = std::min(mNews + 1, 99);
			};
			// The words have to exist here, too
			const auto readFill = [&](const uint8_t* data, const char* text, uint8_t author, uint32_t mention, Fill& outFill)
			{
				for (int k = 0; k <= NUM_BLANKS; ++k)
				{
					uint8_t word = data[k];
					const bool isWho = (k == 0 || (k == NUM_BLANKS && countOf(text, "{who}") >= 2));
					int blank = k;
					for (int n = 0; n < NUM_BLANKS && k == NUM_BLANKS; ++n)
						blank = (countOf(text, BLANK_NAMES[n]) >= 2) ? n : blank;
					if (isWho && word != NONE)
					{
						if (word == WORD_FRIEND)
						{
							word = SOMEBODY;
							if (mention == getPersonHash(mWorld.mPlayerId))
								word = PLAYER;
							for (int n = 0; n < MAX_FRIENDS && word == SOMEBODY; ++n)
								word = (mPeople[n].mId != 0 && getPersonHash(mPeople[n].mId) == mention) ? (uint8_t)(FIRST_FRIEND + n) : word;
						}
						else if (word == WORD_AUTHOR)
							word = author;
						else if (word >= NUM_WHO || word == PLAYER)
							word = SOMEBODY;
					}
					else if (blank >= NUM_BLANKS || word >= getNumWords((Blank)blank))
						word = NONE;
					((k < NUM_BLANKS) ? outFill.mWords[k] : outFill.mSecond) = word;
				}
			};
			const auto findTemplate = [](Kind kind, uint8_t group, uint8_t index) -> const Template*
			{
				if (group >= getNumGroups(kind) || index >= getTemplates(kind, group).size())
					return nullptr;
				return getTemplates(kind, group)[index];
			};

			for (size_t position = 4; position < page.size(); )
			{
				const uint8_t* data = &page[position];
				const uint8_t kind = data[0];
				if (kind == 0 || kind >= NUM_ENTRY_KINDS || position + ENTRY_SIZES[kind] > page.size())
					break;
				position += ENTRY_SIZES[kind];
				const uint32_t key = (uint32_t)read(&data[1], 4);
				const uint64_t time = std::min(read(&data[5], 4), now);
				if (time + SHARE_TIME < now)
					continue;
				if (me == NONE)
					me = findFriend(from, true);
				const uint32_t bit = (1u << me);
				switch (kind)
				{
					case ENTRY_POST:
					{
						const Template* text = findTemplate(Kind::POST, data[9], data[10]);
						if (key < FIRST_REAL_ID || nullptr != access(key) || nullptr == text)
							break;
						Post post;
						post.mId = key;
						post.mAuthor = me;
						post.mTime = time;
						post.mIntent = (Intent)text->mMeaning;
						readFill(&data[11], text->mText, me, (uint32_t)read(&data[26], 4), post.mFill);
						for (int k = 0; k < 3; ++k)
							post.mEmojis[k] = (data[19 + k] < NUM_FOR_ALL) ? data[19 + k] : (uint8_t)NONE;
						if (data[22] & 1)
						{
							Picture& picture = post.mPicture;
							picture.mKind = Picture::Kind::PLACE;
							picture.mSticker = (Picture::Sticker)std::min((data[22] >> 1) & 7, 4);
							picture.mMood = (uint8_t)std::min(data[22] >> 4, 5);
							picture.mPlace = (uint8_t)std::min<int>(data[23], NUM_PLACE_PICTURES - 1);
							picture.mView = data[24];
							if ((data[22] >> 4) == 15 && data[25] < getNumItems())
							{
								picture.mSticker = Picture::Sticker::ITEM;
								picture.mMood = 0;
							}
							picture.mWhat = (uint8_t)std::min<int>(data[25], (picture.mSticker == Picture::Sticker::ITEM) ? (getNumItems() - 1) : (picture.mSticker == Picture::Sticker::BADNIK) ? (badniks::NUM_BADNIKS - 1) : (NUM_WHO - 1));
							if (picture.mSticker == Picture::Sticker::FACE && picture.mWhat == PLAYER)
								picture.mWhat = me;
						}
						post.mBonds = read(&data[30], 8);
						post.mText = speakLike(PLAYER, fillIn(text->mText, post.mFill));
						if (post.mText.find("___") != std::string::npos)
							break;
						{
							SameEverywhere shared(*this, getSeed(post.mId, 2));
							planReactions(post, (int)read(&data[38], 2));
						}
						if (post.mFill.get(Blank::WHO) == PLAYER)
							mFriendNews = getName(me) + " wrote about you!";
						else
							mFriendNews = getName(me) + " posted something!";
						if (!mIsOpen)
							mNews = std::min(mNews + 1, 99);
						addPost(std::move(post));
						break;
					}

					case ENTRY_COMMENT:
					{
						Post* post = findTarget(key);
						const uint32_t commentKey = (uint32_t)read(&data[9], 4);
						const Template* text = findTemplate(Kind::COMMENT, data[13], data[14]);
						if (nullptr == post || nullptr == text || commentKey < FIRST_REAL_ID || post->mComments.size() >= MAX_ALL_COMMENTS)
							break;
						if (std::any_of(post->mComments.begin(), post->mComments.end(), [&](const Comment& other)  { return other.mKey == commentKey; }))
							break;
						Fill fill;
						readFill(&data[15], text->mText, post->mAuthor, 0, fill);
						for (const Comment& other : post->mComments)
						{
							if (getCommentKey(other) != (uint32_t)read(&data[24], 4) || other.mAuthor == OMOCHAO)
								continue;
							if (data[15] == WORD_REPLIED)
								fill.mWords[0] = other.mAuthor;
							if (data[15 + NUM_BLANKS] == WORD_REPLIED && countOf(text->mText, "{who}") >= 2)
								fill.mSecond = other.mAuthor;
						}
						Comment comment;
						comment.mAuthor = me;
						comment.mKey = commentKey;
						comment.mTone = (Tone)text->mMeaning;
						comment.mReplyTo = (uint32_t)read(&data[24], 4);
						comment.mTime = time;
						comment.mEmoji = (data[23] < NUM_FOR_ALL) ? data[23] : (uint8_t)NONE;
						comment.mText = speakLike(PLAYER, fillIn(text->mText, fill));
						if (comment.mText.find("___") != std::string::npos)
							break;
						const Tone tone = comment.mTone;
						const uint32_t seed = getSeed(key, getHash(comment.mText));
						const int index = (int)post->mComments.size();
						const uint32_t replyTo = comment.mReplyTo;
						uint8_t to = post->mAuthor;
						for (int k = 0; k < index && replyTo != 0; ++k)
						{
							if (getCommentKey(post->mComments[(size_t)k]) == replyTo)
							{
								to = post->mComments[(size_t)k].mAuthor;
								break;
							}
						}
						for (int k = index - 1; k >= 0 && to == me && replyTo == 0; --k)
							to = (post->mComments[(size_t)k].mIsEaten || isReal(post->mComments[(size_t)k].mAuthor)) ? me : post->mComments[(size_t)k].mAuthor;
						addComment(*post, std::move(comment));
						if (to == PLAYER && replyTo != 0)
						{
							mFriendNews = getName(me) + " answered your comment!";
							if (!mIsOpen)
								mNews = std::min(mNews + 1, 99);
						}
						else
							tell(*post, getName(me) + " answered your post!");
						if (to == OMOCHAO)
							plan(Job::ANSWER, time + 4, key, OMOCHAO, index);
						if (tone == Tone::RUDE && to == VECTOR)
							warnAboutVector(*post, commentKey, time);
						if (!isReal(to))
							plan(Job::ANSWER, time + 2 + getWait(to, seed), key, to, index);
						for (int k = 0; k < 3; ++k)
						{
							SameEverywhere shared(*this, getSeed(seed, (uint32_t)k));
							const uint8_t who = pickWord(Blank::WHO);
							if (who != to && chance((tone == Tone::RUDE) ? 25 : 60))
								plan(Job::LIKE_COMMENT, time + 5 + (uint64_t)random(40), key, who, index);
						}
						break;
					}

					case ENTRY_REACT:
					{
						Post* post = findTarget(key);
						if (nullptr == post || post->mAuthor == me)
							break;
						const uint32_t likedBy = (post->mLikedBy & ~bit) | ((data[9] == 1) ? bit : 0);
						const uint32_t dislikedBy = (post->mDislikedBy & ~bit) | ((data[9] == 2) ? bit : 0);
						if (likedBy == post->mLikedBy && dislikedBy == post->mDislikedBy)
							break;
						post->mLikedBy = likedBy;
						post->mDislikedBy = dislikedBy;
						if ((data[9] == 1 || data[9] == 2) && post->mAuthor == PLAYER)
							notify((data[9] == 1) ? Notice::Why::LIKED : Notice::Why::DISLIKED, me, key, 0, time);
						if (data[9] == 1 || data[9] == 2)
							tell(*post, getName(me) + ((data[9] == 1) ? " liked your post!" : " doesn't like your post!"));
						touch();
						break;
					}

					case ENTRY_LIKE_COMMENT:
					{
						Post* post = findTarget(key);
						const uint32_t commentKey = (uint32_t)read(&data[9], 4);
						for (size_t k = 0; nullptr != post && k < post->mComments.size(); ++k)
						{
							Comment& comment = post->mComments[k];
							const uint32_t likedBy = (comment.mLikedBy & ~bit) | ((data[13] == 1) ? bit : 0);
							if (getCommentKey(comment) != commentKey || comment.mAuthor == me || comment.mIsEaten || likedBy == comment.mLikedBy)
								continue;
							comment.mLikedBy = likedBy;
							if (comment.mAuthor == PLAYER && data[13] == 1)
							{
								mFriendNews = getName(me) + " liked your comment!";
								notify(Notice::Why::LIKED_COMMENT, me, key, commentKey, time);
							}
							touch();
						}
						break;
					}

					case ENTRY_ERASE:
					{
						for (size_t k = 0; k < mPosts.size(); ++k)
						{
							if (mPosts[k].mId != key || mPosts[k].mAuthor != me)
								continue;
							if (mMeal.mPost == key)
								mMeal = Meal();
							mPosts.erase(mPosts.begin() + (ptrdiff_t)k);
							touch();
							break;
						}
						break;
					}
				}
			}
			return (mChange != changeBefore);
		}


		// ----- Messages -----

		void Network::sendMessage(uint8_t who, const std::string& text, uint8_t emoji, uint64_t time)
		{
			Thread& thread = mThreads[who];
			Message message;
			message.mText = text;
			message.mEmoji = emoji;
			message.mTime = time;
			thread.mMessages.push_back(message);
			if (thread.mMessages.size() > MAX_MESSAGES)
				thread.mMessages.erase(thread.mMessages.begin());
			++thread.mUnread;
			touch();
		}

		void Network::write(uint8_t who, const Template& text, const Fill& fill, uint8_t emoji, uint64_t now)
		{
			if (who == PLAYER || who >= NUM_WHO)
				return;
			Thread& thread = mThreads[who];
			Message message;
			message.mIsOwn = true;
			message.mText = speakLike(PLAYER, fillIn(text.mText, fill));
			message.mEmoji = emoji;
			message.mTime = now;
			thread.mMessages.push_back(message);
			if (thread.mMessages.size() > MAX_MESSAGES)
				thread.mMessages.erase(thread.mMessages.begin());

			const Tone tone = (Tone)text.mMeaning;
			// What they think of it depends on what's in there
			const bool isGift = (tone == Tone::NICE);
			const bool isFavorite = (nullptr != strstr(text.mText, "{food}") && fill.get(Blank::FOOD) == getAccount(who).mFood) || (nullptr != strstr(text.mText, "{thing}") && fill.get(Blank::THING) == getAccount(who).mThing);
			befriend(who, (tone == Tone::RUDE) ? -3 : (tone == Tone::SORRY) ? 2 : (isGift && isFavorite) ? 3 : isGift ? 1 : 0);
			if (tone == Tone::SORRY && mFriendship[who] < 0)
				befriend(who, 1);
			if (who == WAWARIO)
			{
				annoy((tone == Tone::RUDE) ? 40 : isFavorite ? -60 : (tone == Tone::SORRY) ? -25 : isGift ? -15 : 0, 0, -1, now);
				if (tone == Tone::RUDE && mAnger >= IS_ANGRY)
				{
					for (const Post& own : mPosts)
					{
						if (own.mAuthor == PLAYER && !own.mIsEaten)
						{
							annoy(1, own.mId, -1, now);
							break;
						}
					}
				}
			}
			// Who's mentioned, for the reply. A bit of patience, as with everybody who's typing
			int value = (int)tone;
			if (tone == Tone::GOSSIP)
				value |= ((int)fill.get(Blank::WHO) + 1) << 8;
			if (isFavorite)
				value |= 1 << 16;
			if (who == WAWARIO && isFavorite && tone != Tone::RUDE && nullptr != strstr(text.mText, "{food}"))
				value |= 1 << 17;
			plan(Job::REPLY, now + 2 + (uint64_t)random(4), 0, who, value);
			touch();
		}

		namespace
		{
			// The numbers of the first gap and so on. What's in there is never a number itself
			std::string fillGaps(const char* text, const std::vector<std::string>& gaps)
			{
				std::string result = text;
				for (size_t k = 0; k < gaps.size(); ++k)
					replaceAll(result, ("{" + std::to_string(k + 1) + "}").c_str(), gaps[k]);
				return result;
			}
		}

		int Network::findChat(uint8_t who, const std::string& text, std::vector<std::string>* outGaps) const
		{
			const auto isSame = [](char a, char b)  { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); };
			for (int k = 0; k < NUM_CHATS; ++k)
			{
				if (CHATS[k].mWho != who && CHATS[k].mWho != ANYBODY)
					continue;
				// Word by word it's the same, and there may be anything in the gaps
				const std::string ask = speakLike(who, CHATS[k].mAsk);
				std::vector<std::string> gaps;
				size_t at = 0;
				bool isIt = true;
				for (size_t n = 0; n < ask.size() && isIt; )
				{
					if (ask[n] != '{')
					{
						isIt = (at < text.size() && isSame(ask[n], text[at]));
						++n;
						++at;
						continue;
					}
					const size_t end = ask.find('}', n);
					if (end == std::string::npos)
						return -1;
					const bool isWho = (end - n == 4 && isSame(ask[n + 1], 'w'));
					n = end + 1;
					// Up to where it goes on
					size_t length = 0;
					while (n + length < ask.size() && ask[n + length] != '{')
						++length;
					size_t found = at;
					const auto fits = [&](size_t from)
					{
						for (size_t i = 0; i < length; ++i)
						{
							if (from + i >= text.size() || !isSame(ask[n + i], text[from + i]))
								return false;
						}
						return (n + length < ask.size() || from + length == text.size());
					};
					while (found < text.size() && !fits(found))
						++found;
					isIt = fits(found);
					if (isIt && !isWho)
						gaps.push_back(text.substr(at, found - at));
					at = found;
				}
				if (isIt && at == text.size())
				{
					if (nullptr != outGaps)
						*outGaps = gaps;
					return k;
				}
			}
			return -1;
		}

		int Network::findOpenChat(uint8_t who, std::vector<std::string>* outGaps) const
		{
			if (who == PLAYER || who >= NUM_WHO)
				return -1;
			const std::vector<Message>& messages = mThreads[who].mMessages;
			for (size_t k = messages.size(); k > 0 && !messages[k - 1].mIsOwn; --k)
			{
				const int found = findChat(who, messages[k - 1].mText, outGaps);
				if (found >= 0)
					return found;
			}
			return -1;
		}

		std::vector<std::string> Network::getQuickReplies(uint8_t who) const
		{
			std::vector<std::string> result;
			std::vector<std::string> gaps;
			const int chat = findOpenChat(who, &gaps);
			if (chat >= 0 && !mThreads[who].mIsTyping)
			{
				for (const Chat::Reply& reply : CHATS[chat].mReplies)
					result.push_back(speakLike(PLAYER, fillGaps(reply.mText, gaps)));
			}
			return result;
		}

		void Network::writeQuickReply(uint8_t who, int index, uint64_t now)
		{
			std::vector<std::string> gaps;
			const int chat = findOpenChat(who, &gaps);
			if (chat < 0 || index < 0 || index >= 3)
				return;
			const Chat::Reply& reply = CHATS[chat].mReplies[index];
			Thread& thread = mThreads[who];
			Message message;
			message.mIsOwn = true;
			message.mText = speakLike(PLAYER, fillGaps(reply.mText, gaps));
			message.mTime = now;
			thread.mMessages.push_back(message);
			if (thread.mMessages.size() > MAX_MESSAGES)
				thread.mMessages.erase(thread.mMessages.begin());
			befriend(who, reply.mPoints);
			if (who == WAWARIO)
				annoy((reply.mPoints < 0) ? 20 : -10 * reply.mPoints, 0, -1, now);
			plan(Job::REPLY, now + 2 + (uint64_t)random(4), 0, who, QUICK_REPLY | (chat << 2) | index);
			touch();
		}

		void Network::replyMessage(uint8_t who, int value, uint64_t time)
		{
			if ((value & QUICK_REPLY) != 0)
			{
				const int chat = (value & ~QUICK_REPLY) >> 2;
				const int index = value & 3;
				if (chat >= NUM_CHATS || index >= 3)
					return;
				// The gaps are still in what they've said before
				std::vector<std::string> gaps;
				const std::vector<Message>& messages = mThreads[who].mMessages;
				for (size_t k = messages.size(); k > 0; --k)
				{
					if (!messages[k - 1].mIsOwn && findChat(who, messages[k - 1].mText, &gaps) == chat)
						break;
					gaps.clear();
				}
				const Chat::Reply& reply = CHATS[chat].mReplies[index];
				sendMessage(who, speakLike(who, fillGaps(reply.mReaction, gaps)), chance(45) ? pickEmoji(who, (reply.mPoints < 0) ? Tone::RUDE : (reply.mPoints == 0) ? Tone::FUNNY : Tone::NICE) : (uint8_t)NONE, time);
				return;
			}
			const Tone tone = (Tone)(value & 0xff);
			const uint8_t them = (uint8_t)(((value >> 8) & 0xff) - 1);
			int situation = DM_HELLO;
			switch (tone)
			{
				case Tone::NICE:		situation = DM_NICE;  break;
				case Tone::FUNNY:		situation = DM_FUNNY;  break;
				case Tone::RUDE:		situation = DM_RUDE;  break;
				case Tone::GOSSIP:		situation = DM_GOSSIP;  break;
				case Tone::SORRY:		situation = DM_SORRY;  break;
				case Tone::FAVORITES:	situation = DM_FAVORITES;  break;
				case Tone::TIP:			situation = DM_TIP;  break;
				case Tone::INVITE:		situation = (mFriendship[who] >= 1 || (mFriendship[who] == 0 && chance(50)) || (value >> 16)) ? DM_YES : DM_NO;  break;
				default:				break;
			}
			if ((value >> 17) & 1)
				situation = DM_GARLIC;
			std::vector<const char*> own;
			std::vector<const char*> all;
			for (int k = 0; k < NUM_LINES; ++k)
			{
				if (LINES[k].mSituation != situation || (LINES[k].mWho != who && LINES[k].mWho != ANYBODY))
					continue;
				if (nullptr != strstr(LINES[k].mText, "{them}") && (them >= NUM_WHO || them == who))
					continue;
				((LINES[k].mWho == who) ? own : all).push_back(LINES[k].mText);
			}
			const bool hasOwn = withoutRecent(own, mThreads[who]);
			const bool hasOther = withoutRecent(all, mThreads[who]);
			const bool usesOwn = (hasOwn != hasOther) ? hasOwn : (!own.empty() && (all.empty() || chance((situation == DM_TIP) ? 25 : 70)));
			const char* line = choose(usesOwn ? own : all);
			if (nullptr == line)
				return;
			Fill fill = makeFill(who, Intent::MOOD);
			if (situation == DM_FAVORITES || situation == DM_NICE)
			{
				fill.set(Blank::FOOD, getAccount(who).mFood);
				fill.set(Blank::PLACE, getAccount(who).mPlace);
				fill.set(Blank::DOING, getAccount(who).mDoing);
			}
			fill.set(Blank::WHO, PLAYER);
			std::string text = line;
			replaceAll(text, "{them}", (them < NUM_WHO) ? getName(them) : std::string("Somebody"));
			sendMessage(who, speakLike(who, fillIn(text.c_str(), fill)), ((value >> 16) != 0) ? (uint8_t)LOVE : chance(45) ? pickEmoji(who, (situation == DM_RUDE || situation == DM_NO) ? Tone::RUDE : Tone::NICE) : (uint8_t)NONE, time);
		}


		// ----- The file -----

		std::string Network::toText() const
		{
			std::string text = std::string(FIRST_LINE) + "\n";
			char buffer[400];
			snprintf(buffer, sizeof(buffer), "me\t%u\t%u\t%u\t%d\t%d\t%d\t%llu\t%llu\t%u\n", (unsigned)mFollowers, (unsigned)mNumOwnPosts, (unsigned)mNumEaten, mNews, mAnger, mKnowsWawario ? 1 : 0,
					 (unsigned long long)mNow, (unsigned long long)mNextPost, (unsigned)mNextId);
			text += buffer;
			text += "friends";
			for (const int8_t points : mFriendship)
				text += "\t" + std::to_string((int)points);
			text += "\n";
			for (int k = 0; k < MAX_FRIENDS; ++k)
			{
				if (mPeople[k].mId == 0)
					continue;
				snprintf(buffer, sizeof(buffer), "person\t%d %d\t%llu\t%llu\t", k, mPeople[k].mCharacters, (unsigned long long)mPeople[k].mId, (unsigned long long)mPeople[k].mLastSeen);
				text += buffer + clean(mPeople[k].mName) + "\n";
			}
			for (const Entry& entry : mEntries)
			{
				snprintf(buffer, sizeof(buffer), "shared\t%d\t%u\t%u\t%llu\t", entry.mKind, (unsigned)entry.mKey, (unsigned)entry.mOther, (unsigned long long)entry.mTime);
				text += buffer;
				for (const uint8_t value : entry.mData)
				{
					snprintf(buffer, sizeof(buffer), "%02x", value);
					text += buffer;
				}
				text += "\n";
			}
			for (const Post& post : mPosts)
			{
				snprintf(buffer, sizeof(buffer), "post\t%u\t%d\t%d\t%d %d %d %d %d %d %d %d\t%d %d %d\t%d %d %d %d %d %d %u\t%d %d %d %d\t%u %u %u %u\t%llu\t", (unsigned)post.mId, post.mAuthor, (int)post.mIntent,
						 post.mFill.mWords[0], post.mFill.mWords[1], post.mFill.mWords[2], post.mFill.mWords[3], post.mFill.mWords[4], post.mFill.mWords[5], post.mFill.mWords[6], post.mFill.mSecond,
						 post.mEmojis[0], post.mEmojis[1], post.mEmojis[2],
						 (int)post.mPicture.mKind, post.mPicture.mPlace, post.mPicture.mView, (int)post.mPicture.mSticker, post.mPicture.mWhat, post.mPicture.mMood, (unsigned)post.mPicture.mPhoto,
						 post.mIsEaten ? 1 : 0, post.mReview, (int)post.mPicture.mLight, post.mPicture.mFriend, (unsigned)post.mLikedBy, (unsigned)post.mDislikedBy, (unsigned)post.mCrowdLikes, (unsigned)post.mCrowdDislikes, (unsigned long long)post.mTime);
				text += buffer + clean(post.mText) + "\t" + std::to_string((unsigned long long)post.mBonds) + "\n";
				for (const Comment& comment : post.mComments)
				{
					snprintf(buffer, sizeof(buffer), "comment\t%d %d %d %d\t%u\t%llu\t", comment.mAuthor, (int)comment.mTone, comment.mEmoji, comment.mIsEaten ? 1 : 0, (unsigned)comment.mLikedBy, (unsigned long long)comment.mTime);
					text += buffer + clean(comment.mText) + "\t" + std::to_string(comment.mKey) + "\t" + std::to_string(comment.mReplyTo) + "\n";
				}
			}
			for (int who = 1; who < NUM_WHO; ++who)
			{
				const Thread& thread = mThreads[who];
				if (thread.mMessages.empty())
					continue;
				text += "thread\t" + std::to_string(who) + "\t" + std::to_string(thread.mUnread) + "\n";
				for (const Message& message : thread.mMessages)
				{
					snprintf(buffer, sizeof(buffer), "message\t%d %d\t%llu\t", message.mIsOwn ? 1 : 0, message.mEmoji, (unsigned long long)message.mTime);
					text += buffer + clean(message.mText) + "\n";
				}
			}
			for (const Notice& notice : mNotices)
			{
				snprintf(buffer, sizeof(buffer), "notice\t%d %d %d\t%u\t%u\t%llu\n", (int)notice.mWhy, notice.mWho, notice.mIsNew ? 1 : 0, (unsigned)notice.mPost, (unsigned)notice.mComment, (unsigned long long)notice.mTime);
				text += buffer;
			}
			for (const Event& event : mEvents)
			{
				snprintf(buffer, sizeof(buffer), "event\t%d %d %d\t%u\t%llu\n", (int)event.mJob, event.mWho, event.mValue, (unsigned)event.mPost, (unsigned long long)event.mTime);
				text += buffer;
			}
			return text;
		}

		void Network::fromText(const std::string& text)
		{
			// The file may say anything
			if (text.compare(0, strlen(FIRST_LINE), FIRST_LINE) != 0)
				return;
			mPosts.clear();
			mEvents.clear();
			mEntries.clear();
			mNotices.clear();
			for (Person& person : mPeople)
				person = Person();
			for (Thread& thread : mThreads)
				thread = Thread();
			Thread* thread = nullptr;
			size_t position = 0;
			while (position < text.length())
			{
				size_t end = text.find('\n', position);
				if (end == std::string::npos)
					end = text.length();
				const std::string line = text.substr(position, end - position);
				position = end + 1;
				std::vector<std::string> parts;
				for (size_t from = 0; ; )
				{
					const size_t tab = line.find('\t', from);
					parts.push_back(line.substr(from, (tab == std::string::npos) ? std::string::npos : (tab - from)));
					if (tab == std::string::npos)
						break;
					from = tab + 1;
				}
				const auto number = [&](size_t index)	{ return (index < parts.size()) ? strtoull(parts[index].c_str(), nullptr, 10) : 0ull; };
				const auto clamp = [](int value, int low, int high)  { return std::max(low, std::min(value, high)); };
				if (parts[0] == "me" && parts.size() >= 10)
				{
					mFollowers = (uint32_t)std::min<unsigned long long>(number(1), 999999);
					mNumOwnPosts = (uint32_t)number(2);
					mNumEaten = (uint32_t)number(3);
					mNews = clamp(atoi(parts[4].c_str()), 0, 99);
					mAnger = clamp(atoi(parts[5].c_str()), 0, 100);
					mKnowsWawario = (number(6) != 0);
					mNow = number(7);
					mNextPost = number(8);
					mNextId = std::max<uint32_t>((uint32_t)number(9), 1);
				}
				else if (parts[0] == "friends")
				{
					for (size_t k = 1; k < parts.size() && k <= NUM_WHO; ++k)
						mFriendship[k - 1] = (int8_t)clamp(atoi(parts[k].c_str()), -10, 10);
				}
				else if (parts[0] == "notice" && parts.size() >= 5 && mNotices.size() < MAX_NOTICES)
				{
					int v[3] = { 0 };
					if (sscanf(parts[1].c_str(), "%d %d %d", &v[0], &v[1], &v[2]) != 3 || v[0] < 0 || v[0] >= (int)Notice::Why::_NUM || v[1] <= 0 || (v[1] > SOMEBODY && v[1] != OMOCHAO))
						continue;
					Notice notice;
					notice.mWhy = (Notice::Why)v[0];
					notice.mWho = (uint8_t)v[1];
					notice.mIsNew = (v[2] != 0);
					notice.mPost = (uint32_t)number(2);
					notice.mComment = (uint32_t)number(3);
					notice.mTime = number(4);
					mNotices.push_back(notice);
				}
				else if (parts[0] == "person" && parts.size() >= 5)
				{
					int v[2] = { 0 };
					if (sscanf(parts[1].c_str(), "%d %d", &v[0], &v[1]) != 2 || v[0] < 0 || v[0] >= MAX_FRIENDS || number(2) == 0 || parts[4].empty())
						continue;
					Person& person = mPeople[v[0]];
					person.mCharacters = (uint8_t)clamp(v[1], 0, 4);
					person.mId = number(2);
					person.mLastSeen = number(3);
					person.mName = parts[4].substr(0, 31);
				}
				else if (parts[0] == "shared" && parts.size() >= 6 && mEntries.size() < MAX_ENTRIES)
				{
					Entry entry;
					entry.mKind = (uint8_t)clamp((int)number(1), 0, NUM_ENTRY_KINDS - 1);
					entry.mKey = (uint32_t)number(2);
					entry.mOther = (uint32_t)number(3);
					entry.mTime = number(4);
					for (size_t k = 0; k + 1 < parts[5].length(); k += 2)
						entry.mData.push_back((uint8_t)strtoul(parts[5].substr(k, 2).c_str(), nullptr, 16));
					if (entry.mKind != 0 && entry.mData.size() == ENTRY_SIZES[entry.mKind])
						mEntries.push_back(entry);
				}
				else if (parts[0] == "post" && parts.size() >= 11 && mPosts.size() < MAX_POSTS)
				{
					Post post;
					post.mId = (uint32_t)number(1);
					post.mAuthor = (uint8_t)clamp((int)number(2), 0, SOMEBODY - 1);
					if (isFriend(post.mAuthor) && !isThere(post.mAuthor))
						post.mAuthor = SONIC;
					post.mIntent = (Intent)clamp((int)number(3), 0, (int)Intent::_NUM - 1);
					int v[8] = { 0 };
					if (sscanf(parts[4].c_str(), "%d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) == 8)
					{
						for (int k = 0; k < NUM_BLANKS; ++k)
							post.mFill.mWords[k] = (v[k] >= 0 && v[k] < ((k == 0) ? (SOMEBODY + 1) : getNumWords((Blank)k))) ? (uint8_t)v[k] : NONE;
						post.mFill.mSecond = (v[7] >= 0 && v[7] < 64) ? (uint8_t)v[7] : NONE;
					}
					if (sscanf(parts[5].c_str(), "%d %d %d", &v[0], &v[1], &v[2]) == 3)
					{
						for (int k = 0; k < 3; ++k)
							post.mEmojis[k] = (v[k] >= 0 && v[k] < NUM_EMOJIS) ? (uint8_t)v[k] : NONE;
					}
					unsigned photo = 0;
					if (sscanf(parts[6].c_str(), "%d %d %d %d %d %d %u", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &photo) == 7)
					{
						post.mPicture.mKind = (Picture::Kind)clamp(v[0], 0, 2);
						post.mPicture.mPlace = (uint8_t)clamp(v[1], 0, NUM_PLACE_PICTURES - 1);
						post.mPicture.mView = (uint8_t)clamp(v[2], 0, 255);
						post.mPicture.mSticker = (Picture::Sticker)clamp(v[3], 0, 5);
						post.mPicture.mWhat = (uint8_t)clamp(v[4], 0, (post.mPicture.mSticker == Picture::Sticker::BADNIK) ? (badniks::NUM_BADNIKS - 1) : (post.mPicture.mSticker == Picture::Sticker::ITEM) ? (getNumItems() - 1) : (post.mPicture.mSticker == Picture::Sticker::FACE) ? (SOMEBODY - 1) : (NUM_WHO - 1));
						post.mPicture.mMood = (uint8_t)clamp(v[5], 0, 5);
						post.mPicture.mPhoto = photo;
					}
					v[2] = 0;
					v[3] = NONE;		// Older ones don't have these two
					if (sscanf(parts[7].c_str(), "%d %d %d %d", &v[0], &v[1], &v[2], &v[3]) >= 2)
					{
						post.mPicture.mLight = (Picture::Light)clamp(v[2], 0, 5);
						post.mPicture.mFriend = (v[3] >= 0 && v[3] < NUM_WHO) ? (uint8_t)v[3] : (uint8_t)NONE;
						post.mIsEaten = (v[0] != 0);
						post.mReview = (uint8_t)clamp(v[1], 0, NUM_REVIEWS - 1);
					}
					unsigned counts[4] = { 0 };
					if (sscanf(parts[8].c_str(), "%u %u %u %u", &counts[0], &counts[1], &counts[2], &counts[3]) == 4)
					{
						post.mLikedBy = counts[0] & ((1u << SOMEBODY) - 1);
						post.mDislikedBy = counts[1] & ((1u << SOMEBODY) - 1) & ~post.mLikedBy;
						post.mCrowdLikes = std::min<unsigned>(counts[2], 9999999);
						post.mCrowdDislikes = std::min<unsigned>(counts[3], 9999999);
					}
					post.mTime = number(9);
					post.mText = parts[10].substr(0, 240);
					post.mBonds = number(11);
					mPosts.push_back(post);
				}
				else if (parts[0] == "comment" && parts.size() >= 5 && !mPosts.empty() && mPosts.back().mComments.size() < MAX_ALL_COMMENTS)
				{
					Comment comment;
					int v[4] = { 0 };
					if (sscanf(parts[1].c_str(), "%d %d %d %d", &v[0], &v[1], &v[2], &v[3]) != 4)
						continue;
					comment.mAuthor = (v[0] == OMOCHAO) ? OMOCHAO : (uint8_t)clamp(v[0], 0, SOMEBODY);
					comment.mTone = (Tone)clamp(v[1], 0, (int)Tone::_NUM - 1);
					comment.mEmoji = (v[2] >= 0 && v[2] < NUM_EMOJIS) ? (uint8_t)v[2] : NONE;
					comment.mIsEaten = (v[3] != 0);
					comment.mLikedBy = (uint32_t)number(2) & ((1u << SOMEBODY) - 1);
					comment.mTime = number(3);
					comment.mText = parts[4].substr(0, 240);
					comment.mKey = (uint32_t)number(5);
					comment.mReplyTo = (uint32_t)number(6);
					mPosts.back().mComments.push_back(comment);
				}
				else if (parts[0] == "thread" && parts.size() >= 3)
				{
					const int who = clamp((int)number(1), 1, NUM_WHO - 1);
					thread = &mThreads[who];
					thread->mUnread = clamp((int)number(2), 0, MAX_MESSAGES);
				}
				else if (parts[0] == "message" && parts.size() >= 4 && nullptr != thread && thread->mMessages.size() < MAX_MESSAGES)
				{
					Message message;
					int v[2] = { 0 };
					if (sscanf(parts[1].c_str(), "%d %d", &v[0], &v[1]) != 2)
						continue;
					message.mIsOwn = (v[0] != 0);
					message.mEmoji = (v[1] >= 0 && v[1] < NUM_EMOJIS) ? (uint8_t)v[1] : NONE;
					message.mTime = number(2);
					message.mText = parts[3].substr(0, 240);
					thread->mMessages.push_back(message);
				}
				else if (parts[0] == "event" && parts.size() >= 4 && mEvents.size() < 200)
				{
					int v[3] = { 0 };
					if (sscanf(parts[1].c_str(), "%d %d %d", &v[0], &v[1], &v[2]) != 3 || v[0] < 0 || v[0] > (int)Job::SNACK || v[1] < 0 || (v[1] >= NUM_WHO && (v[1] != OMOCHAO || (Job)v[0] != Job::ANSWER)))
						continue;
					if ((Job)v[0] == Job::CROWD)
						v[2] = clamp(v[2], 0, 100000);
					Event event;
					event.mJob = (Job)v[0];
					event.mWho = (uint8_t)v[1];
					event.mValue = v[2];
					event.mPost = (uint32_t)number(2);
					event.mTime = number(3);
					mEvents.push_back(event);
				}
			}
			for (Thread& entry : mThreads)
				entry.mUnread = std::min(entry.mUnread, (int)entry.mMessages.size());
			mMeal = Meal();
			touch();
		}


		// ----- The one of this player -----

		namespace
		{
			Network gNetwork;
			bool gLoaded = false;
			uint32_t gSavedChange = 0;
			float gSaveIn = 0.0f;
		}

		uint64_t getTime()
		{
			return osGetTime() / 1000;
		}

		Network& get()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				gNetwork.setSeed((uint32_t)osGetTime() * 2654435761u);
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					std::string text(192 * 1024, 0);
					text.resize(fread(&text[0], 1, text.size(), file));
					fclose(file);
					gNetwork.fromText(text);
				}
				gSavedChange = gNetwork.getChange();
			}
			return gNetwork;
		}

		void update(float timeElapsed)
		{
			if (!gLoaded)
				return;
			if (gSaveIn > 0.0f)
			{
				gSaveIn -= timeElapsed;
				if (gSaveIn <= 0.0f)
					save();
			}
			else if (gNetwork.getChange() != gSavedChange)
				gSaveIn = SAVE_AFTER;
		}

		void save()
		{
			gSaveIn = 0.0f;
			if (!gLoaded || gNetwork.getChange() == gSavedChange)
				return;
			gSavedChange = gNetwork.getChange();
			const std::string text = gNetwork.toText();
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
				{
					gSavedChange = 0;
					RMX_LOG_INFO("Flickbook: could not save " << FILE_PATH);
				}
			});
		}
	}
}

#endif
