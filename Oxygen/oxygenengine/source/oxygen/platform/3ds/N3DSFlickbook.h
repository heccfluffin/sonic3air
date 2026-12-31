/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: FLICKBOOK, a small social network that only exists in the Sonic Gear. An idea by celi.
*	Everybody else on it is played by the game: they post, like, dislike, comment and write messages. What anyone can write is
*	made of sentences with blanks. Nothing of it ever leaves the 3DS.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace flickbook
	{
		enum Who : uint8_t { PLAYER = 0, SONIC, TAILS, KNUCKLES, AMY, MIGHTY, RAY, CREAM, ROUGE, METAL, MECHA, FANG, ROBOTNIK, SHADOW, SILVER, BLAZE, ESPIO, VECTOR, NORBERT, WAWARIO, CLAUDE, NUM_WHO };
		static const uint8_t NONE = 255;

		struct Account
		{
			const char* mName;
			const char* mHandle;
			const char* mBio;
			uint8_t mFood, mPlace, mThing, mDoing;		// The favorites, in the lists below
			int mChatty;								// How often they post
		};
		const Account& getAccount(uint8_t who);

		// The blanks, as they're written in the sentences: {who} {place} {thing} {food} {feel} {doing} {many}
		enum class Blank : uint8_t { WHO = 0, PLACE, THING, FOOD, FEEL, DOING, MANY, _NUM };
		static const int NUM_BLANKS = (int)Blank::_NUM;
		int getNumWords(Blank blank);
		const char* getWord(Blank blank, int index);	// Not for WHO
		static const uint8_t GARLIC = 1;				// In the list of food

		struct Fill
		{
			uint8_t mWords[NUM_BLANKS] = { NONE, NONE, NONE, NONE, NONE, NONE, NONE };
			uint8_t mSecond = NONE;		// For the blank that's in the sentence twice, if there's one
			inline uint8_t get(Blank blank) const			{ return mWords[(int)blank]; }
			inline void set(Blank blank, uint8_t word)		{ mWords[(int)blank] = word; }
		};

		// What a post, a comment or a message is about, so the others know what to say
		enum class Intent : uint8_t { BRAG = 0, QUESTION, MOOD, PRAISE, SHADE, RUMOR, YUM, YUCK, TRAVEL, COMPLAIN, INVITE, LOST, CHALLENGE, WISDOM, _NUM };
		enum class Tone : uint8_t { NICE = 0, FUNNY, RUDE, ASK, HELLO, GOSSIP, INVITE, SORRY, FAVORITES, TIP, _NUM };

		struct Template
		{
			uint8_t mGroup;				// Of the pages below
			uint8_t mMeaning;			// Intent for posts, Tone for the others
			const char* mText;
		};
		enum class Kind : uint8_t { POST = 0, COMMENT, MESSAGE };
		int getNumGroups(Kind kind);
		const char* getGroupName(Kind kind, int group);
		const std::vector<const Template*>& getTemplates(Kind kind, int group);

		// Small pictures in the text's line
		enum Emoji : uint8_t { LAUGH = 0, SMILE, LOVE, COOL, CRY, ANGRY, SHOCK, SLEEP, HEART, STAR, FIRE, SNOW, RING, EMERALD, CHILI_DOG, GARLIC_BULB, HAMMER, EGG, MUSTACHE, SKULL, SPARK, FLICKY, BOLT, NOTE, NUM_EMOJIS };

		struct Picture
		{
			enum class Kind : uint8_t { NONE = 0, PLACE, PHOTO };
			enum class Sticker : uint8_t { NONE = 0, FACE, BADNIK, ROBOTNIK, WAWARIO };
			Kind mKind = Kind::NONE;
			uint8_t mPlace = 0;			// One of the zone pictures
			uint8_t mView = 0;			// How far to the right, of 255
			Sticker mSticker = Sticker::NONE;
			uint8_t mWhat = 0;			// Who, or which badnik
			uint8_t mMood = 0;
			uint32_t mPhoto = 0;		// A screenshot: the number of its small copy
		};
		static const int NUM_PLACE_PICTURES = 50;
		const char* getReview(int index);		// How a post tasted
		int getPlaceOfPicture(int picture);		// In the list of places

		struct Comment
		{
			uint8_t mAuthor = 0;
			Tone mTone = Tone::NICE;
			uint8_t mEmoji = NONE;
			bool mIsEaten = false;
			uint32_t mLikedBy = 0;		// A bit for each
			uint64_t mTime = 0;
			std::string mText;
		};

		struct Post
		{
			uint32_t mId = 0;
			uint8_t mAuthor = 0;
			Intent mIntent = Intent::MOOD;
			Fill mFill;
			uint8_t mEmojis[3] = { NONE, NONE, NONE };
			Picture mPicture;
			bool mIsEaten = false;
			uint8_t mReview = 0;		// What he thought of the taste
			uint32_t mLikedBy = 0;
			uint32_t mDislikedBy = 0;
			uint32_t mCrowdLikes = 0;	// Of all the Flickies out there
			uint32_t mCrowdDislikes = 0;
			uint64_t mTime = 0;			// Seconds
			std::string mText;
			std::vector<Comment> mComments;

			uint32_t countLikes() const;
			uint32_t countDislikes() const;
		};

		struct Message
		{
			bool mIsOwn = false;
			uint8_t mEmoji = NONE;
			uint64_t mTime = 0;
			std::string mText;
		};
		struct Thread
		{
			std::vector<Message> mMessages;
			int mUnread = 0;
			bool mIsTyping = false;		// Right now
		};

		// What the network knows about the player and the rest of the game
		struct World
		{
			std::string mPlayerName = "Player";
			bool mHasNorbert = false;
			bool mHasMetWawario = false;
			uint32_t mVaultRings = 0;
			std::string mPet;			// Empty without one
		};

		// He's on his way to a post, or to a comment of it
		struct Meal
		{
			uint32_t mPost = 0;			// 0 for none
			int mComment = -1;
		};

		class Network
		{
		public:
			static const int MAX_POSTS = 40;
			static const int MAX_COMMENTS = 12;
			static const int MAX_MESSAGES = 14;

		public:
			Network();
			void setSeed(uint32_t seed)				{ mRandom = seed | 1; }
			void setWorld(const World& world)		{ mWorld = world; }
			inline const World& getWorld() const	{ return mWorld; }

			void update(uint64_t now);				// Seconds
			void setOpen(bool open, uint64_t now);	// There's more going on while somebody's looking

			bool isThere(uint8_t who) const;		// Some have to be met first
			std::string getName(uint8_t who) const;
			std::string fillIn(const char* text, const Fill& fill) const;
			std::vector<uint8_t> getChoices(Blank blank) const;		// For the player
			uint8_t pickWord(Blank blank);							// Any of them

			// The newest is first
			inline const std::vector<Post>& getPosts() const	{ return mPosts; }
			const Post* findPost(uint32_t id) const;
			inline const Thread& getThread(uint8_t who) const	{ return mThreads[who]; }
			int countUnread() const;
			int countNews() const;					// What happened to the player's posts since they looked
			void clearNews()						{ if (mNews != 0) { mNews = 0; touch(); } }
			void readThread(uint8_t who);
			inline uint32_t getFollowers() const	{ return mFollowers; }
			inline int getFriendship(uint8_t who) const	{ return mFriendship[who]; }		// -10 to 10
			const char* getFriendshipText(uint8_t who) const;
			inline uint32_t getNumOwnPosts() const	{ return mNumOwnPosts; }
			inline uint32_t getNumEaten() const		{ return mNumEaten; }
			inline int getAnger() const				{ return mAnger; }
			inline uint32_t getChange() const		{ return mChange; }		// Another number whenever anything is different

			uint32_t post(const Template& text, const Fill& fill, const uint8_t emojis[3], const Picture& picture, uint64_t now);
			bool comment(uint32_t postId, const Template& text, const Fill& fill, uint8_t emoji, uint64_t now);
			void write(uint8_t who, const Template& text, const Fill& fill, uint8_t emoji, uint64_t now);
			void react(uint32_t postId, bool like, uint64_t now);		// Again to take it back
			void likeComment(uint32_t postId, int index);
			bool erase(uint32_t postId);			// Only an own one

			inline const Meal& getMeal() const		{ return mMeal; }		// While somebody's looking, he waits until they see it
			void eat(uint64_t now);

			std::string toText() const;
			void fromText(const std::string& text);

		private:
			enum class Job : uint8_t { REACT = 0, COMMENT, ANSWER, CROWD, MESSAGE, REPLY, EAT, LIKE_COMMENT };
			struct Event
			{
				Job mJob = Job::REACT;
				uint64_t mTime = 0;
				uint32_t mPost = 0;
				uint8_t mWho = 0;
				int mValue = 0;
			};

		private:
			int random(int range);
			inline bool chance(int percent)  { return random(100) < percent; }
			void touch()  { ++mChange; }
			Post* access(uint32_t id);
			int getRelation(uint8_t from, uint8_t to) const;
			void befriend(uint8_t who, int points);
			void plan(Job job, uint64_t time, uint32_t post, uint8_t who, int value = 0);
			void run(const Event& event);
			void addPost(Post&& post);
			void makePost(uint64_t time);
			void planReactions(const Post& post);
			void doReact(Post& post, uint8_t who);
			void doComment(Post& post, uint8_t who, uint64_t time);
			void doAnswer(Post& post, uint8_t who, int index, uint64_t time);
			void addComment(Post& post, Comment&& comment);
			void annoy(int points, uint32_t postId, int comment, uint64_t time);
			void finishMeal(uint64_t time);
			void sendMessage(uint8_t who, const std::string& text, uint8_t emoji, uint64_t time);
			void replyMessage(uint8_t who, int value, uint64_t time);		// The tone, and who it's about, see "write"
			Fill makeFill(uint8_t author, Intent intent);
			uint8_t pickEmoji(uint8_t who, Tone tone);
			const char* choose(const std::vector<const char*>& lines);		// Something that wasn't said lately
			Picture makePicture(uint8_t author, const Fill& fill);

		private:
			World mWorld;
			uint32_t mRandom = 1;
			uint32_t mChange = 1;
			uint64_t mNow = 0;
			bool mIsOpen = false;
			uint64_t mNextPost = 0;
			uint32_t mNextId = 1;
			std::vector<Post> mPosts;
			std::vector<Event> mEvents;
			Thread mThreads[NUM_WHO];
			int8_t mFriendship[NUM_WHO] = { 0 };
			uint32_t mFollowers = 7;
			uint32_t mNumOwnPosts = 0;
			uint32_t mNumEaten = 0;
			int mNews = 0;
			int mAnger = 0;
			bool mKnowsWawario = false;		// He came to eat something, that counts as having met him
			Meal mMeal;
			uint32_t mSaid[48] = { 0 };		// Hashes of what was said lately
			int mNextSaid = 0;
		};

		// The one of this player; main thread only
		Network& get();
		uint64_t getTime();					// Seconds since 2000 on the 3DS' own clock
		void update(float timeElapsed);		// Saves, too
		void save();						// Also at exit
	}
}
