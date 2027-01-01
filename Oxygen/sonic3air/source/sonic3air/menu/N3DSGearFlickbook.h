/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the FLICKBOOK page of the Sonic Gear (see oxygen/platform/3ds/N3DSFlickbook.h). An idea by celi.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSSpyProps.h"

#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSFlickbook.h"
#include "oxygen/platform/3ds/N3DSLook.h"


namespace n3ds
{
	namespace gear
	{
		class FlickbookApp
		{
		public:
			void open(uint8 characters, const Look& look);
			void release();
			inline bool isOpen() const	{ return mIsOpen; }
			bool goBack();				// False if that leaves it

			void handle(const bottomscreen::Page::Touch& touch, float time);		// Each frame, with the time in seconds
			bool draw(Canvas& canvas, bool everything, Recti& outArea);

			static void refreshWorld();	// What the others know about the player
			static void updateFriends(float timeElapsed);	// Always: their posts come and the player's go by wireless, or online

		private:
			enum class Screen : uint8 { FEED, POST, INBOX, CHAT, PROFILE, TEMPLATES, EDIT, WORDS, EMOJIS, PICTURES, STICKERS, NOTICES };
			enum class Kind : uint8 { POST, LIKERS, COMMENT, NOTE, THREAD, MESSAGE, QUICK, TYPING, PROFILE, TEMPLATE, PREVIEW, EXTRAS, WORDS, EMOJIS, PHOTOS, PLACES, STICKERS, NOTICE };
			enum class Action : uint8 { NONE, OPEN_POST, PROFILE, LIKE, DISLIKE, LIKE_COMMENT, REPLY, ERASE, CHAT, MESSAGE_THEM, TEMPLATE, BLANK, EMOJI_SLOT, PICTURE_SLOT, STICKER_SLOT, WORD, EMOJI, PHOTO, PLACE, STICKER,
										FEED, INBOX, ME, WRITE, GROUP, DICE, SEND, QUICK, NOTICES, OPEN_NOTICE };
			struct Hit
			{
				Action mAction = Action::NONE;
				uint32 mId = 0;
				int mIndex = 0;
				Recti mRect;
			};
			struct Place			// Where we are
			{
				Screen mScreen = Screen::FEED;
				uint32 mPost = 0;
				uint8 mWho = 0;
				float mScroll = 0.0f;
			};
			struct Item
			{
				Kind mKind = Kind::NOTE;
				uint32 mId = 0;
				int mIndex = 0;
				int mY = 0;
				int mHeight = 0;
				uint64 mKey = 0;
				std::string mText;
			};
			struct Card				// An item that's painted already
			{
				uint64 mKey = 0;
				int mHeight = 0;
				uint32 mUsed = 0;
				std::vector<uint32> mPixels;
				std::vector<Hit> mHits;
			};
			struct Run				// A piece of a sentence with blanks
			{
				std::string mText;
				int mBlank = -1;
				bool mIsSecond = false;
				int mX = 0;
				int mLine = 0;
				int mWidth = 0;
			};
			struct Draft
			{
				flickbook::Kind mKind = flickbook::Kind::POST;
				uint32 mPost = 0;
				uint8 mWho = 0;
				uint32 mReplyTo = 0;	// The comment it's an answer to
				int mGroup = 0;
				int mFitting = -1;		// The group with what fits here
				const flickbook::Template* mTemplate = nullptr;
				flickbook::Fill mFill;
				uint8 mEmojis[3] = { flickbook::NONE, flickbook::NONE, flickbook::NONE };
				flickbook::Picture mPicture;
				int mBlank = 0;			// That's being chosen
				bool mIsSecond = false;
				int mSlot = 0;
			};
			struct Crumb
			{
				float mX, mY, mSpeedX, mSpeedY;
				uint32 mColor;
			};

		private:
			inline Place& here()			{ return mPlaces.back(); }
			void go(Screen screen, uint32 post = 0, uint8 who = 0);
			void back();
			void startWriting(flickbook::Kind kind);
			void send();
			void surprise();
			void onTap(const Hit& hit);
			void say(const std::string& text)	{ mToast = text; mToastUntil = mTime + 2.6f; mIsDirty = true; }

			void makeItems();
			void addItem(Kind kind, uint32 id, int index, int height, uint64 key, const std::string& text = std::string());
			int getRoom() const;			// How far it scrolls
			const Card& getCard(const Item& item);
			void paint(const Item& item, Canvas& canvas, Card& card);
			void paintPost(const flickbook::Post& post, Canvas& canvas, Card& card, int height);
			void paintEaten(const flickbook::Post& post, Canvas& canvas, int height);
			void paintPicture(const flickbook::Picture& picture, Canvas& canvas, const Recti& rect);
			void paintLight(const flickbook::Picture& picture, Canvas& canvas, const Recti& rect);
			void paintSticker(flickbook::Picture::Sticker sticker, int what, int mood, Canvas& canvas, const Recti& rect);
			int layout(const char* text, const flickbook::Fill* fill, int width, std::vector<Run>& outRuns);		// Returns the number of lines
			void paintRuns(const std::vector<Run>& runs, Canvas& canvas, int x, int y, std::vector<Hit>* hits);

			void drawAvatar(Canvas& canvas, uint8 who, int x, int y, int mood = 1, bool isSmall = false);
			bool getSprite(uint8 who, Bitmap& outBitmap);			// From head to toe, out of the game or a mod. False if there's none
			void openNotice(int index);
			void drawArt(Canvas& canvas, int what, int size, int x, int y, uint32 color = 0, int strength = 256);
			void drawBottom(Canvas& canvas);
			void drawToast(Canvas& canvas);

			bool canShowMeal();				// Whether the post is on this screen; brings it into view
			void stepMeal();
			void drawMeal(Canvas& canvas);

			void findPhotos();
			const Bitmap* getPhoto(int index);						// A small copy, 200 pixels wide
			bool savePhoto(int index, uint32 number);
			const Bitmap* loadPhoto(uint32 number);
			const Bitmap* getZonePicture(int index);

		private:
			bool mIsOpen = false;
			float mTime = 0.0f;
			float mStepTime = 0.0f;
			std::vector<Place> mPlaces;
			std::vector<Item> mItems;
			std::vector<Card> mCards;
			uint32 mFrame = 0;
			uint32 mSeenChange = 0;
			uint64 mSeenMinute = 0;
			bool mIsDirty = true;
			bool mNeedsItems = true;
			bool mShowsNotices = false;
			Canvas mPaper;
			std::vector<uint32> mPaperPixels;

			uint8 mCharacters = 0;
			Look mLook;
			std::vector<uint32> mFaces[(flickbook::SOMEBODY + 2) * 2];		// Large and small, and the last one's Omochao
			struct Art
			{
				int mWhat = 0, mSize = 0;
				uint32 mColor = 0;
				std::vector<uint32> mPixels;
			};
			std::vector<Art> mArt;

			// The finger
			bool mIsTouching = false;
			bool mIsScrolling = false;
			Vec2i mFinger;
			Vec2i mFirstFinger;
			float mFirstScroll = 0.0f;
			float mSpeed = 0.0f;
			Hit mPressed;
			std::vector<Hit> mBottomHits;

			Draft mDraft;
			std::string mToast;
			float mToastUntil = 0.0f;
			int mUnreadBefore = 0;

			std::vector<std::string> mPhotoFiles;		// The newest first
			bool mHasLoaded = false;		// One in this frame already
			bool mIsUnfinished = false;
			std::vector<std::pair<int, Bitmap>> mPhotos;
			std::pair<uint32, Bitmap> mLoadedPhoto;
			std::pair<int, Bitmap> mZonePicture = { -1, Bitmap() };

			// Wawario's visit
			int mMealTick = -1;
			float mMealWait = 0.0f;
			int mBites = 0;
			float mEaterX = 0.0f;
			std::vector<Crumb> mCrumbs;
			Bitmap mEater;
			spygame::props::Smoother mSmoother;
			spygame::props::Prop mEaterPose = spygame::props::NUM_PROPS;
		};
	}
}

#endif
