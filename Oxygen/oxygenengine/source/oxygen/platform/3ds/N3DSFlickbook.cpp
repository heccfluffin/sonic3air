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

			const char* const BLANK_NAMES[NUM_BLANKS] = { "{who}", "{place}", "{thing}", "{food}", "{feel}", "{doing}", "{many}" };

			uint32_t getHash(const std::string& text)
			{
				uint32_t hash = 2166136261u;
				for (const char c : text)
					hash = (hash ^ (uint8_t)c) * 16777619u;
				return hash | 1;
			}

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

			// Everybody has their own way to write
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
			welcome.mId = mNextId++;
			mPosts.push_back(welcome);
		}

		int Network::random(int range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (range > 0) ? (int)((mRandom >> 5) % (uint32_t)range) : 0;
		}

		bool Network::isThere(uint8_t who) const
		{
			return (who < NUM_WHO) && (who != NORBERT || mWorld.mHasNorbert) && (who != WAWARIO || mWorld.mHasMetWawario || mKnowsWawario);
		}

		std::string Network::getName(uint8_t who) const
		{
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
			if (to == PLAYER)
				return (mFriendship[from] >= 7) ? 3 : (mFriendship[from] >= 3) ? 2 : (mFriendship[from] >= 1) ? 1 : (mFriendship[from] <= -7) ? -3 : (mFriendship[from] <= -3) ? -2 : 0;
			for (int k = 0; k < NUM_RELATIONS; ++k)
			{
				if (RELATIONS[k].mFrom == from && RELATIONS[k].mTo == to)
					return RELATIONS[k].mPoints;
			}
			return 0;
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
			return choices;
		}

		uint8_t Network::pickWord(Blank blank)
		{
			const std::vector<uint8_t> choices = getChoices(blank);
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
					const uint8_t who = chance(8) ? (uint8_t)PLAYER : pickWord(Blank::WHO);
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
				mNextPost = std::min(mNextPost, now + 6 + (uint64_t)random(8));		// So there's something new soon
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
					mNextPost = time + (isLive ? (22 + (uint64_t)random(40)) : (1500 + (uint64_t)random(5400)));
					makePost(time);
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
			switch (event.mJob)
			{
				case Job::REACT:	doReact(*post, event.mWho);  break;
				case Job::COMMENT:	doComment(*post, event.mWho, event.mTime);  break;
				case Job::ANSWER:	doAnswer(*post, event.mWho, event.mValue, event.mTime);  break;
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
					sendMessage(event.mWho, speakLike(event.mWho, fillIn(line, fill)), chance(45) ? pickEmoji(event.mWho, (event.mValue == DM_HURT) ? Tone::RUDE : Tone::NICE) : NONE, event.mTime);
					break;
				}

				case Job::LIKE_COMMENT:
					if (event.mValue < (int)post->mComments.size() && !post->mComments[(size_t)event.mValue].mIsEaten)
					{
						post->mComments[(size_t)event.mValue].mLikedBy |= (1u << event.mWho);
						touch();
					}
					break;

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
			mPosts.insert(mPosts.begin(), std::move(post));
			while (mPosts.size() > MAX_POSTS)
				mPosts.pop_back();
			touch();
		}

		void Network::makePost(uint64_t time)
		{
			// Who wrote lately doesn't write again so soon
			uint8_t author = SONIC;
			int bestPoints = -1000;
			for (int k = 1; k < NUM_WHO; ++k)
			{
				if (!isThere((uint8_t)k))
					continue;
				int points = getAccount((uint8_t)k).mChatty + random(24);
				for (size_t n = 0; n < std::min<size_t>(mPosts.size(), 6); ++n)
					points -= (mPosts[n].mAuthor == k) ? (24 - (int)n * 3) : 0;
				if (k == CLAUDE && !chance(25))
					points -= 100;
				if (points > bestPoints)
				{
					bestPoints = points;
					author = (uint8_t)k;
				}
			}

			Post post;
			post.mId = mNextId++;
			post.mAuthor = author;
			post.mTime = time;
			Look look = Look::NOTHING;
			std::string text;
			if (chance(10) && mWorld.mVaultRings >= 50 && (author == ROBOTNIK || author == FANG || author == ROUGE))
			{
				// They know the vault next door
				post.mIntent = (author == ROBOTNIK) ? Intent::COMPLAIN : Intent::RUMOR;
				post.mFill.set(Blank::WHO, PLAYER);
				text = (author == ROBOTNIK) ? "Somebody keeps {rings} rings in MY bank. {who}, I'm looking at YOU." : "{who} has {rings} rings in the vault. Just saying.";
				replaceAll(text, "{rings}", std::to_string(mWorld.mVaultRings));
				text = fillIn(text.c_str(), post.mFill);
			}
			else if (chance(8) && !mWorld.mPet.empty() && (author == CREAM || author == TAILS || author == AMY || author == ROBOTNIK))
			{
				post.mIntent = (author == ROBOTNIK) ? Intent::COMPLAIN : Intent::PRAISE;
				post.mFill.set(Blank::WHO, PLAYER);
				text = (author == ROBOTNIK) ? "{who} keeps one of my {pet}s as a PET. It got a HAT. I built it to be SCARY!" : "I met {who}'s {pet} today. It waved at me!";
				replaceAll(text, "{pet}", mWorld.mPet);
				text = fillIn(text.c_str(), post.mFill);
			}
			else
			{
				struct Choice { Intent mIntent; Look mLook; };
				std::vector<const char*> lines;
				std::vector<Choice> choices;
				if (chance(72))
				{
					for (int k = 0; k < NUM_OWN_POSTS; ++k)
					{
						if (OWN_POSTS[k].mWho != author)
							continue;
						lines.push_back(OWN_POSTS[k].mText);
						choices.push_back({ OWN_POSTS[k].mIntent, OWN_POSTS[k].mLook });
					}
				}
				else
				{
					for (int group = 0; group < getNumGroups(Kind::POST); ++group)
					{
						for (const Template* entry : getTemplates(Kind::POST, group))
						{
							// Not everybody is mean
							const Intent intent = (Intent)entry->mMeaning;
							if ((intent == Intent::SHADE || intent == Intent::YUCK) && (author == CREAM || author == RAY || author == MIGHTY || author == TAILS || author == CLAUDE))
								continue;
							lines.push_back(entry->mText);
							choices.push_back({ intent, (intent == Intent::TRAVEL && chance(60)) ? Look::VIEW : (chance(10) ? Look::SELFIE : Look::NOTHING) });
						}
					}
				}
				const char* line = choose(lines);
				const size_t index = (size_t)(std::find(lines.begin(), lines.end(), line) - lines.begin());
				post.mIntent = choices[index].mIntent;
				look = choices[index].mLook;
				post.mFill = makeFill(author, post.mIntent);
				for (int k = 0; k < NUM_BLANKS; ++k)
				{
					const int count = countOf(line, BLANK_NAMES[k]);
					if (count == 0 && !(k == (int)Blank::PLACE && look != Look::NOTHING))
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
				while (look != Look::NOTHING && !hasPicture((int)post.mFill.get(Blank::PLACE)))
					post.mFill.mWords[(int)Blank::PLACE] = pickWord(Blank::PLACE);
				text = fillIn(line, post.mFill);
				if (nullptr == strstr(line, "{place}") && look != Look::NOTHING)
				{
					post.mPicture = makePicture(author, post.mFill);
					post.mFill.set(Blank::PLACE, NONE);
				}
				else if (look != Look::NOTHING)
					post.mPicture = makePicture(author, post.mFill);
			}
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

			if (look == Look::SELFIE)
			{
				post.mPicture.mSticker = (author == ROBOTNIK) ? Picture::Sticker::ROBOTNIK : (author == WAWARIO) ? Picture::Sticker::WAWARIO : Picture::Sticker::FACE;
				post.mPicture.mWhat = author;
				post.mPicture.mMood = (uint8_t)random(6);
			}
			else if (look == Look::BADNIK)
			{
				post.mPicture.mSticker = Picture::Sticker::BADNIK;
				post.mPicture.mWhat = (uint8_t)random(badniks::NUM_BADNIKS - 1);
			}
			if (chance(55))
			{
				const Tone tone = (post.mIntent == Intent::SHADE || post.mIntent == Intent::COMPLAIN || post.mIntent == Intent::YUCK) ? Tone::RUDE : (post.mIntent == Intent::QUESTION || post.mIntent == Intent::RUMOR) ? Tone::ASK : Tone::NICE;
				post.mEmojis[0] = pickEmoji(author, tone);
				if (chance(35))
					post.mEmojis[1] = pickEmoji(author, tone);
				if (post.mEmojis[1] == post.mEmojis[0])
					post.mEmojis[1] = NONE;
			}
			planReactions(post);
			addPost(std::move(post));
		}

		void Network::planReactions(const Post& post)
		{
			const bool isOwn = (post.mAuthor == PLAYER);
			const uint64_t time = post.mTime;

			// Everybody they talk about comes along for sure
			const uint8_t about[2] = { post.mFill.get(Blank::WHO), (post.mFill.get(Blank::WHO) != NONE && post.mFill.get(Blank::FOOD) != NONE) ? (uint8_t)NONE : post.mFill.mSecond };
			std::vector<uint8_t> guests;
			for (const uint8_t who : about)
			{
				if (who != NONE && who < NUM_WHO && who != PLAYER && who != post.mAuthor && isThere(who) && std::find(guests.begin(), guests.end(), who) == guests.end())
					guests.push_back(who);
			}
			const size_t numAbout = guests.size();
			std::vector<uint8_t> others;
			for (int k = 1; k < NUM_WHO; ++k)
			{
				if (k != post.mAuthor && isThere((uint8_t)k) && std::find(guests.begin(), guests.end(), (uint8_t)k) == guests.end() && (k != CLAUDE || chance(20)))
					others.push_back((uint8_t)k);
			}
			for (size_t k = others.size(); k > 1; --k)
				std::swap(others[k - 1], others[(size_t)random((int)k)]);
			// Friends read it first
			std::stable_sort(others.begin(), others.end(), [&](uint8_t a, uint8_t b)  { return getRelation(a, post.mAuthor) > getRelation(b, post.mAuthor) + 2; });
			guests.insert(guests.end(), others.begin(), others.end());

			const size_t numReacting = std::min(guests.size(), numAbout + (size_t)(isOwn ? (8 + random(5)) : (4 + random(5))));
			uint64_t when = time;
			for (size_t k = 0; k < numReacting; ++k)
			{
				when += (uint64_t)(isOwn ? (2 + random((k < 3) ? 4 : 14)) : (4 + random(26)));
				plan(Job::REACT, when, post.mId, guests[k]);
			}
			const size_t numComments = std::min(guests.size(), std::max(numAbout, (size_t)(isOwn ? (3 + random(3)) : (1 + random(3)))));
			when = time;
			for (size_t k = 0; k < numComments; ++k)
			{
				when += (uint64_t)(isOwn ? (6 + random((k == 0) ? 5 : 18)) : (12 + random(45)));
				plan(Job::COMMENT, when, post.mId, guests[k]);
			}

			// And the crowd of small birds
			int crowd = isOwn ? (4 + (int)(mFollowers / 6)) : (20 + getAccount(post.mAuthor).mChatty * 6 + random(120));
			crowd = crowd * (70 + random(80)) / 100;
			if (post.mPicture.mKind != Picture::Kind::NONE)
				crowd = crowd * 3 / 2;
			if (post.mEmojis[0] != NONE)
				crowd = crowd * 6 / 5;
			if (isOwn)
			{
				// The same again gets boring
				int same = 0;
				for (size_t k = 0; k < std::min<size_t>(mPosts.size(), 12); ++k)
					same += (mPosts[k].mAuthor == PLAYER && mPosts[k].mText == post.mText) ? 1 : 0;
				crowd /= (1 + same * 3);
			}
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
			if (post.mAuthor != WAWARIO)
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
				else if (post.mIntent == Intent::YUM && isThere(WAWARIO) && chance(7))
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
				plan(Job::MESSAGE, time + 5, 0, WAWARIO, DM_BURP);
			}
		}

		void Network::doReact(Post& post, uint8_t who)
		{
			const uint32_t bit = (1u << who);
			if ((post.mLikedBy | post.mDislikedBy) & bit)
				return;
			const Account& account = getAccount(who);
			const uint8_t about = post.mFill.get(Blank::WHO);
			int points = 1 + getRelation(who, post.mAuthor) + random(4) - 1;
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
			if (post.mAuthor == PLAYER && !mIsOpen)
				mNews = std::min(mNews + 1, 99);
			touch();
		}

		void Network::addComment(Post& post, Comment&& comment)
		{
			if (post.mComments.size() >= MAX_COMMENTS)
				return;
			if (post.mAuthor == PLAYER && comment.mAuthor != PLAYER && !mIsOpen)
				mNews = std::min(mNews + 1, 99);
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
			const int relation = getRelation(who, post.mAuthor);
			std::vector<const char*> lines;
			const bool wantsOwn = chance(65);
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
			for (int k = 0; k < NUM_LINES; ++k)
			{
				if (LINES[k].mText == text)
					comment.mTone = LINES[k].mTone;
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
			comment.mText = speakLike(who, fillIn(filled.c_str(), fill));
			for (const Comment& other : post.mComments)
			{
				if (other.mText == comment.mText)
					return;			// It's been said
			}
			comment.mEmoji = chance(45) ? pickEmoji(who, comment.mTone) : NONE;
			const Tone tone = comment.mTone;
			const int index = (int)post.mComments.size();
			addComment(post, std::move(comment));

			// The author says something, too
			if (post.mAuthor != PLAYER && post.mAuthor != who && chance((tone == Tone::RUDE) ? 55 : 30))
				plan(Job::ANSWER, time + 8 + (uint64_t)random(20), post.mId, post.mAuthor, index);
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
			if (index < 0 || index >= (int)post.mComments.size() || post.mComments[(size_t)index].mIsEaten)
				return;
			const Comment to = post.mComments[(size_t)index];
			const int situation = (to.mTone == Tone::RUDE) ? ON_RUDE : (to.mTone == Tone::FUNNY) ? ON_FUNNY : (to.mTone == Tone::ASK || to.mTone == Tone::INVITE) ? ON_ASK : ON_NICE;
			std::vector<const char*> own;
			std::vector<const char*> all;
			for (int k = 0; k < NUM_LINES; ++k)
			{
				if (LINES[k].mSituation == situation && (LINES[k].mWho == who || LINES[k].mWho == ANYBODY))
					((LINES[k].mWho == who) ? own : all).push_back(LINES[k].mText);
			}
			const char* text = choose((!own.empty() && chance(75)) ? own : all);
			if (nullptr == text)
				return;
			Fill fill = makeFill(who, post.mIntent);
			fill.set(Blank::WHO, to.mAuthor);
			Comment comment;
			comment.mAuthor = who;
			comment.mTime = time;
			comment.mTone = (situation == ON_RUDE) ? Tone::RUDE : Tone::NICE;
			comment.mText = speakLike(who, fillIn(text, fill));
			comment.mEmoji = chance(45) ? pickEmoji(who, comment.mTone) : NONE;
			addComment(post, std::move(comment));
		}


		// ----- The player -----

		uint32_t Network::post(const Template& text, const Fill& fill, const uint8_t emojis[3], const Picture& picture, uint64_t now)
		{
			Post post;
			post.mId = mNextId++;
			post.mAuthor = PLAYER;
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
			planReactions(post);

			const uint8_t about = post.mFill.get(Blank::WHO);
			if (about != NONE)
				befriend(about, (post.mIntent == Intent::PRAISE) ? 2 : (post.mIntent == Intent::SHADE) ? -3 : (post.mIntent == Intent::RUMOR) ? -1 : 0);
			const uint32_t id = post.mId;
			addPost(std::move(post));
			return id;
		}

		bool Network::comment(uint32_t postId, const Template& text, const Fill& fill, uint8_t emoji, uint64_t now)
		{
			Post* post = access(postId);
			if (nullptr == post || post->mIsEaten || post->mComments.size() >= MAX_COMMENTS)
				return false;
			Comment comment;
			comment.mAuthor = PLAYER;
			comment.mTone = (Tone)text.mMeaning;
			comment.mTime = now;
			comment.mEmoji = emoji;
			comment.mText = speakLike(PLAYER, fillIn(text.mText, fill));
			const Tone tone = comment.mTone;
			const int index = (int)post->mComments.size();
			addComment(*post, std::move(comment));

			// For whom is it? For the author, or on an own post for the last one who wrote
			uint8_t to = post->mAuthor;
			for (int k = index - 1; k >= 0 && to == PLAYER; --k)
				to = post->mComments[(size_t)k].mIsEaten ? (uint8_t)PLAYER : post->mComments[(size_t)k].mAuthor;
			if (to != PLAYER)
			{
				befriend(to, (tone == Tone::RUDE) ? -2 : 1);
				plan(Job::ANSWER, now + 5 + (uint64_t)random(7), postId, to, index);
				if (tone != Tone::RUDE || getRelation(to, PLAYER) > 0)
					plan(Job::LIKE_COMMENT, now + 3 + (uint64_t)random(5), postId, to, index);
			}
			for (int k = 0; k < 3; ++k)
			{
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
				touch();
				return true;
			}
			return false;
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
			plan(Job::REPLY, now + 2 + (uint64_t)random(4), 0, who, value);
			touch();
		}

		void Network::replyMessage(uint8_t who, int value, uint64_t time)
		{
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
			for (const Post& post : mPosts)
			{
				snprintf(buffer, sizeof(buffer), "post\t%u\t%d\t%d\t%d %d %d %d %d %d %d %d\t%d %d %d\t%d %d %d %d %d %d %u\t%d %d\t%u %u %u %u\t%llu\t", (unsigned)post.mId, post.mAuthor, (int)post.mIntent,
						 post.mFill.mWords[0], post.mFill.mWords[1], post.mFill.mWords[2], post.mFill.mWords[3], post.mFill.mWords[4], post.mFill.mWords[5], post.mFill.mWords[6], post.mFill.mSecond,
						 post.mEmojis[0], post.mEmojis[1], post.mEmojis[2],
						 (int)post.mPicture.mKind, post.mPicture.mPlace, post.mPicture.mView, (int)post.mPicture.mSticker, post.mPicture.mWhat, post.mPicture.mMood, (unsigned)post.mPicture.mPhoto,
						 post.mIsEaten ? 1 : 0, post.mReview, (unsigned)post.mLikedBy, (unsigned)post.mDislikedBy, (unsigned)post.mCrowdLikes, (unsigned)post.mCrowdDislikes, (unsigned long long)post.mTime);
				text += buffer + clean(post.mText) + "\n";
				for (const Comment& comment : post.mComments)
				{
					snprintf(buffer, sizeof(buffer), "comment\t%d %d %d %d\t%u\t%llu\t", comment.mAuthor, (int)comment.mTone, comment.mEmoji, comment.mIsEaten ? 1 : 0, (unsigned)comment.mLikedBy, (unsigned long long)comment.mTime);
					text += buffer + clean(comment.mText) + "\n";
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
				else if (parts[0] == "post" && parts.size() >= 11 && mPosts.size() < MAX_POSTS)
				{
					Post post;
					post.mId = (uint32_t)number(1);
					post.mAuthor = (uint8_t)clamp((int)number(2), 0, NUM_WHO - 1);
					post.mIntent = (Intent)clamp((int)number(3), 0, (int)Intent::_NUM - 1);
					int v[8] = { 0 };
					if (sscanf(parts[4].c_str(), "%d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) == 8)
					{
						for (int k = 0; k < NUM_BLANKS; ++k)
							post.mFill.mWords[k] = (v[k] >= 0 && v[k] < getNumWords((Blank)k)) ? (uint8_t)v[k] : NONE;
						post.mFill.mSecond = (v[7] >= 0 && v[7] < NUM_WHO) ? (uint8_t)v[7] : NONE;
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
						post.mPicture.mSticker = (Picture::Sticker)clamp(v[3], 0, 4);
						post.mPicture.mWhat = (uint8_t)clamp(v[4], 0, (post.mPicture.mSticker == Picture::Sticker::BADNIK) ? (badniks::NUM_BADNIKS - 1) : (NUM_WHO - 1));
						post.mPicture.mMood = (uint8_t)clamp(v[5], 0, 5);
						post.mPicture.mPhoto = photo;
					}
					if (sscanf(parts[7].c_str(), "%d %d", &v[0], &v[1]) == 2)
					{
						post.mIsEaten = (v[0] != 0);
						post.mReview = (uint8_t)clamp(v[1], 0, NUM_REVIEWS - 1);
					}
					unsigned counts[4] = { 0 };
					if (sscanf(parts[8].c_str(), "%u %u %u %u", &counts[0], &counts[1], &counts[2], &counts[3]) == 4)
					{
						post.mLikedBy = counts[0] & ((1u << NUM_WHO) - 1);
						post.mDislikedBy = counts[1] & ((1u << NUM_WHO) - 1) & ~post.mLikedBy;
						post.mCrowdLikes = std::min<unsigned>(counts[2], 9999999);
						post.mCrowdDislikes = std::min<unsigned>(counts[3], 9999999);
					}
					post.mTime = number(9);
					post.mText = parts[10].substr(0, 240);
					mNextId = std::max(mNextId, post.mId + 1);
					mPosts.push_back(post);
				}
				else if (parts[0] == "comment" && parts.size() >= 5 && !mPosts.empty() && mPosts.back().mComments.size() < MAX_COMMENTS)
				{
					Comment comment;
					int v[4] = { 0 };
					if (sscanf(parts[1].c_str(), "%d %d %d %d", &v[0], &v[1], &v[2], &v[3]) != 4)
						continue;
					comment.mAuthor = (uint8_t)clamp(v[0], 0, NUM_WHO - 1);
					comment.mTone = (Tone)clamp(v[1], 0, (int)Tone::_NUM - 1);
					comment.mEmoji = (v[2] >= 0 && v[2] < NUM_EMOJIS) ? (uint8_t)v[2] : NONE;
					comment.mIsEaten = (v[3] != 0);
					comment.mLikedBy = (uint32_t)number(2) & ((1u << NUM_WHO) - 1);
					comment.mTime = number(3);
					comment.mText = parts[4].substr(0, 240);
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
					if (sscanf(parts[1].c_str(), "%d %d %d", &v[0], &v[1], &v[2]) != 3 || v[0] < 0 || v[0] > (int)Job::LIKE_COMMENT || v[1] < 0 || v[1] >= NUM_WHO)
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
					std::string text(128 * 1024, 0);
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
