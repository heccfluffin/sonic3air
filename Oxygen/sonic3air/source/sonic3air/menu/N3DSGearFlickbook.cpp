/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the FLICKBOOK page of the Sonic Gear (see header). An idea by celi.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearFlickbook.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSEmotes.h"
#include "sonic3air/menu/N3DSFlickbookArt.h"
#include "sonic3air/menu/N3DSGearFaces.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSNorbert.h"
#include "sonic3air/data/N3DSNorbertArt.h"

#include "oxygen/platform/3ds/N3DSFlickbookItems.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSGuests.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSPet.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSScreenshot.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"

#include <algorithm>
#include <cmath>
#include <dirent.h>


namespace n3ds
{
	namespace gear
	{
		using namespace flickbook;
		using gearsounds::Sound;

		namespace
		{
			const Recti VIEW_RECT(0, 25, 320, 178);
			const int CARD_LEFT = 4;
			const int CARD_WIDTH = 312;
			const int TEXT_LEFT = 44;
			const int TEXT_WIDTH = 262;
			const int LINE_HEIGHT = 13;
			const int AVATAR = 28;
			const int SMALL_AVATAR = 20;
			const int EMOJI = 14;
			const int LARGE_EMOJI = 24;
			const size_t MAX_CARDS = 12;
			const size_t MAX_PHOTOS = 12;
			const int PHOTO_WIDTH = 200;

			const uint32 WHITE = rgb(0xffffff);
			const uint32 GRAY = rgb(0xa0acc4);
			const uint32 BLUE = rgb(0x50b8ff);
			const uint32 RED = rgb(0xff6878);
			const uint32 DARK = rgb(0x080c18);
			const uint32 BLANK_COLORS[NUM_BLANKS] = { rgb(0xffc040), rgb(0x60e080), rgb(0x60c8ff), rgb(0xff9060), rgb(0xff88d0), rgb(0xc0a0ff), rgb(0xffff70) };
			const char* const BLANK_LABELS[NUM_BLANKS] = { "WHO", "WHERE", "WHAT", "FOOD", "HOW", "DOING", "NUMBER" };

			Recti getBarRect(int index)		{ return Recti(5 + index * 48, 203, 46, 32); }
			const Recti DICE_RECT(6, 204, 74, 30);
			const Recti SEND_RECT(84, 204, 158, 30);

			emotes::Face getFace(uint8 who)  { return (emotes::Face)std::max((int)who - 1, 0); }

			uint32 getColor(uint8 who)
			{
				static const uint32 FRIEND_COLORS[4] = { rgb(0x40d8a0), rgb(0xff90c0), rgb(0xffb040), rgb(0x90a0ff) };
				if (who == OMOCHAO)
					return rgb(0x48b8fc);
				if (Network::isFriend(who))
					return (who == SOMEBODY) ? GRAY : FRIEND_COLORS[(who - FIRST_FRIEND) % 4];
				return (who == PLAYER) ? BLUE : (who == WAWARIO) ? rgb(0xb060e0) : (who == CLAUDE) ? rgb(0xe88848) : (uint32)emotes::getMainColor(getFace(who));
			}

			std::string getAge(uint64 time, uint64 now)
			{
				const uint64 seconds = (now > time) ? (now - time) : 0;
				return (seconds < 60) ? std::string("now") : (seconds < 3600) ? (std::to_string(seconds / 60) + "m") : (seconds < 86400) ? (std::to_string(seconds / 3600) + "h") : (std::to_string(seconds / 86400) + "d");
			}

			std::string getCount(uint32 count)
			{
				return (count < 10000) ? std::to_string(count) : (std::to_string(count / 1000) + "k");
			}

			uint64 mixHash(uint64 hash, uint64 value)
			{
				// Not the same with both the other way round
				hash = hash * 1099511628211ull + value + 0x9e3779b97f4a7c15ull;
				return hash ^ (hash >> 29);
			}

			std::vector<std::string> wrap(Font& font, const std::string& text, int width)
			{
				// By hand: the whole words that fit
				std::vector<std::string> lines;
				std::string line;
				size_t position = 0;
				while (position < text.length())
				{
					const size_t space = text.find(' ', position);
					const std::string word = text.substr(position, (space == std::string::npos) ? std::string::npos : (space - position));
					position = (space == std::string::npos) ? text.length() : (space + 1);
					const std::string longer = line.empty() ? word : (line + " " + word);
					if (!line.empty() && font.getWidth(longer) > width)
					{
						lines.push_back(line);
						line = word;
					}
					else
						line = longer;
				}
				if (!line.empty() || lines.empty())
					lines.push_back(line);
				return lines;
			}

			std::string cut(Font& font, const std::string& text, int width)
			{
				if (font.getWidth(text) <= width)
					return text;
				std::string result = text;
				while (!result.empty() && font.getWidth(result + "...") > width)
					result.pop_back();
				return result + "...";
			}

			void write(Canvas& canvas, Font& font, int x, int y, const std::string& text, uint32 color, int alignment = 1, int width = 280)
			{
				canvas.drawText(font, Recti((alignment == 1) ? x : (alignment == 2) ? (x - width / 2) : (x - width), y + ((&font == &global::mOxyfontSmall) ? 3 : 0), width, 14), text, alignment, color);
			}

			// Wawario's are larger. Of course they are
			bool isBig(uint8 emoji)			{ return (emoji >= NUM_FOR_ALL && emoji < NUM_EMOJIS); }
			int getEmojiSize(uint8 emoji)	{ return (emoji == NONE) ? 0 : isBig(emoji) ? 24 : EMOJI; }

			const Comment* findReplied(const Post& post, const Comment& comment)
			{
				for (const Comment& other : post.mComments)
				{
					if (comment.mReplyTo != 0 && &other != &comment && getCommentKey(other) == comment.mReplyTo)
						return &other;
				}
				return nullptr;
			}

			// Answers come right after what they're for, everything else as it was written
			std::vector<int> getThreadOrder(const Post& post)
			{
				const int count = (int)post.mComments.size();
				std::vector<int> roots((size_t)count);
				for (int k = 0; k < count; ++k)
				{
					roots[(size_t)k] = k;
					const Comment* replied = findReplied(post, post.mComments[(size_t)k]);
					if (nullptr != replied && replied < &post.mComments[(size_t)k])
						roots[(size_t)k] = roots[(size_t)(replied - post.mComments.data())];
				}
				std::vector<int> order;
				for (int k = 0; k < count; ++k)
				{
					for (int n = k; n < count && roots[(size_t)k] == k; ++n)
					{
						if (roots[(size_t)n] == k)
							order.push_back(n);
					}
				}
				return order;
			}

			int getCommentRoom(const Post& post, const Comment& comment)
			{
				return ((nullptr != findReplied(post, comment)) ? 200 : 216) - ((comment.mEmoji != NONE) ? (getEmojiSize(comment.mEmoji) + 4) : 0);
			}

			Vec2i getPictureSize(const Picture& picture)
			{
				return (picture.mKind == Picture::Kind::PLACE) ? Vec2i(TEXT_WIDTH, 80) : (picture.mKind == Picture::Kind::PHOTO) ? Vec2i(PHOTO_WIDTH, 112) : Vec2i(0, 0);
			}

			struct PostSize
			{
				std::vector<std::string> mLines;
				int mEmojiX = 0;
				int mEmojiY = 0;
				int mPictureY = 0;
				int mButtonsY = 0;
				int mHeight = 0;
			};
			PostSize measure(const Post& post)
			{
				PostSize size;
				if (post.mIsEaten)
				{
					size.mHeight = 58;
					return size;
				}
				size.mLines = wrap(global::mOxyfontSmall, post.mText, TEXT_WIDTH);
				int y = 22 + (int)size.mLines.size() * LINE_HEIGHT;
				int emojis = 0;
				int tallest = 0;
				for (const uint8 emoji : post.mEmojis)
				{
					emojis += (emoji != NONE) ? (getEmojiSize(emoji) + 2) : 0;
					tallest = std::max(tallest, getEmojiSize(emoji));
				}
				if (emojis > 0)
				{
					const int width = global::mOxyfontSmall.getWidth(size.mLines.back()) + 5;
					const bool fits = (width + emojis <= TEXT_WIDTH);
					size.mEmojiX = fits ? width : 0;
					size.mEmojiY = fits ? (y - LINE_HEIGHT - 1) : (y + 1);
					y += fits ? (tallest - EMOJI) : (tallest + 3);
				}
				size.mPictureY = y + 3;
				if (post.mPicture.mKind != Picture::Kind::NONE)
					y += getPictureSize(post.mPicture).y + 6;
				size.mButtonsY = y + 3;
				size.mHeight = y + 25;
				return size;
			}

			int getStickerCode(Picture::Sticker sticker, int what, int mood)  { return ((int)sticker << 16) | (mood << 8) | what; }

			std::vector<int> getStickers()
			{
				// Nothing, everybody's face, Robotnik in all his moods, him, and the badniks
				std::vector<int> stickers(1, 0);
				static const uint8 MOODS[6] = { 1, 2, 5, 3, 4, 0 };
				for (int who = 0; who < NUM_WHO; ++who)
				{
					if (who != ROBOTNIK && who != WAWARIO && (who == PLAYER || get().isThere((uint8)who)))
						stickers.push_back(getStickerCode(Picture::Sticker::FACE, who, (who == PLAYER) ? 5 : MOODS[who % 6]));
				}
				for (int mood = 0; mood < (int)Mood::_NUM; ++mood)
					stickers.push_back(getStickerCode(Picture::Sticker::ROBOTNIK, ROBOTNIK, mood));
				for (int pose = 0; pose < 4 && get().isThere(WAWARIO); ++pose)
					stickers.push_back(getStickerCode(Picture::Sticker::WAWARIO, WAWARIO, pose));
				for (int kind = 0; kind < badniks::NUM_BADNIKS; ++kind)
					stickers.push_back(getStickerCode(Picture::Sticker::BADNIK, kind, 0));
				for (int item = 0; item < getNumItems(); ++item)
					stickers.push_back(getStickerCode(Picture::Sticker::ITEM, item, 0));
				return stickers;
			}

			std::string getPhotoPath(uint32 number)
			{
				return "sdmc:/3ds/sonic3air/savedata/flickbook/photo_" + std::to_string(number % 48) + ".bin";
			}
		}


		// ----- Coming and going -----

		void FlickbookApp::refreshWorld()
		{
			World world;
			world.mPlayerName = profile::getNickname().empty() ? std::string("Player") : profile::getNickname();
			world.mPlayerId = journal::getSwapId();
			world.mHasNorbert = norbert::get().mUnlocked;
			world.mHasMetWawario = (spygame::getRecord().mVisits > 0);
			world.mVaultRings = (uint32)std::min<uint64_t>(ringbank::getOwnRings(), 999999999);
			const int kind = pet::get().getCurrent();
			if (kind >= 0)
				world.mPet = badniks::getInfo(kind).mName;
			get().setWorld(world);
		}

		void FlickbookApp::updateFriends(float timeElapsed)
		{
			// Life goes on there while playing, and it's good to know when somebody has an answer
			static float nextLook = 12.0f;
			static float quiet = 0.0f;
			nextLook -= timeElapsed;
			quiet -= timeElapsed;
			if (nextLook <= 0.0f)
			{
				nextLook = 15.0f;
				if (!get().isOpen())
				{
					refreshWorld();
					get().update(getTime());
					std::string news;
					if (get().takeNoticeNews(news) && quiet <= 0.0f)
					{
						showNotice("FLICKBOOK", news);
						quiet = 90.0f;
					}
				}
			}

			static float wait = 3.0f;
			static uint32 sentChange = 0;
			static uint64 sentTime = 0;
			wait -= timeElapsed;
			if (wait > 0.0f)
				return;
			wait = 1.0f;
			if (friends::getVisibility() == friends::Visibility::OFF)
				return;
			friends::Page page;
			while (friends::takePage(page))
			{
				refreshWorld();
				Network& network = get();
				network.update(getTime());
				Person person;
				person.mId = page.mId;
				person.mName = page.mName;
				person.mCharacters = page.mCharacters;
				person.mLastSeen = getTime();
				network.onPage(person, page.mData, getTime());
				std::string news;
				if (!network.isOpen() && network.takeFriendNews(news) && news.find(" posted ") == std::string::npos)
					showNotice("FLICKBOOK", news);
			}
			const uint64 now = getTime();
			if (sentChange != get().getSharedChange() || now > sentTime + 600 || now < sentTime)
			{
				sentChange = get().getSharedChange();
				sentTime = now;
				friends::setPages(get().makePages(now));
			}
		}

		void FlickbookApp::open(uint8 characters, const Look& look)
		{
			mCharacters = characters;
			mLook = look;
			mPlaces.assign(1, Place());
			mIsOpen = true;
			mDraft = Draft();
			mMealTick = -1;
			mCrumbs.clear();
			mToastUntil = 0.0f;
			mPressed = Hit();
			mIsTouching = false;
			refreshWorld();
			get().update(getTime());
			get().setOpen(true, getTime());
			get().clearNews();
			mUnreadBefore = get().countUnread();
			mNeedsItems = true;
			mIsDirty = true;
		}

		void FlickbookApp::release()
		{
			if (!mIsOpen)
				return;
			mIsOpen = false;
			if (mShowsNotices)
				get().readNotices();
			mShowsNotices = false;
			get().setOpen(false, getTime());
			mCards = std::vector<Card>();
			mItems = std::vector<Item>();
			mPaperPixels = std::vector<uint32>();
			mArt = std::vector<Art>();
			for (std::vector<uint32>& face : mFaces)
				face = std::vector<uint32>();
			mPhotoFiles.clear();
			mPhotos.clear();
			mLoadedPhoto = std::make_pair(0u, Bitmap());
			mZonePicture = std::make_pair(-1, Bitmap());
			mEater = Bitmap();
			mEaterPose = spygame::props::NUM_PROPS;
		}

		void FlickbookApp::go(Screen screen, uint32 post, uint8 who)
		{
			Place place;
			place.mScreen = screen;
			place.mPost = post;
			place.mWho = who;
			if (screen == Screen::FEED)
				mPlaces.clear();
			if (mPlaces.size() > 12)
				mPlaces.erase(mPlaces.begin() + 1);
			mPlaces.push_back(place);
			mSpeed = 0.0f;
			mMealTick = -1;
			mNeedsItems = true;
			mIsDirty = true;
			if (screen == Screen::CHAT)
			{
				get().readThread(who);
				mUnreadBefore = get().countUnread();
			}
		}

		void FlickbookApp::back()
		{
			if (mPlaces.size() > 1)
				mPlaces.pop_back();
			mSpeed = 0.0f;
			mMealTick = -1;
			mNeedsItems = true;
			mIsDirty = true;
		}

		bool FlickbookApp::goBack()
		{
			if (mPlaces.size() <= 1)
				return false;
			back();
			return true;
		}


		// ----- Writing -----

		void FlickbookApp::startWriting(flickbook::Kind kind)
		{
			mDraft = Draft();
			mDraft.mKind = kind;
			mDraft.mPost = here().mPost;
			mDraft.mWho = here().mWho;
			const Post* post = (kind == flickbook::Kind::COMMENT) ? get().findPost(mDraft.mPost) : nullptr;
			if (nullptr != post)
			{
				mDraft.mFitting = getFittingGroup(post->mIntent);
				mDraft.mGroup = mDraft.mFitting;
			}
			go(Screen::TEMPLATES, mDraft.mPost, mDraft.mWho);
		}

		void FlickbookApp::surprise()
		{
			Network& network = get();
			for (int k = 0; k < NUM_BLANKS; ++k)
				mDraft.mFill.mWords[k] = network.pickWord((Blank)k);
			if (nullptr != mDraft.mTemplate)
			{
				for (int k = 0; k < NUM_BLANKS; ++k)
				{
					std::vector<Run> runs;
					layout(mDraft.mTemplate->mText, nullptr, 290, runs);
					for (const Run& run : runs)
					{
						if (run.mBlank != k || !run.mIsSecond)
							continue;
						do
							mDraft.mFill.mSecond = network.pickWord((Blank)k);
						while (mDraft.mFill.mSecond == mDraft.mFill.mWords[k]);
					}
				}
			}
			mDraft.mEmojis[0] = (uint8)(rand() % NUM_FOR_ALL);
			mNeedsItems = true;
			mIsDirty = true;
		}

		void FlickbookApp::send()
		{
			Network& network = get();
			if (nullptr == mDraft.mTemplate)
				return;
			std::vector<Run> runs;
			layout(mDraft.mTemplate->mText, nullptr, 290, runs);
			for (const Run& run : runs)
			{
				if (run.mBlank >= 0 && (run.mIsSecond ? mDraft.mFill.mSecond : mDraft.mFill.mWords[run.mBlank]) == NONE)
				{
					gearsounds::play(Sound::REFUSED);
					say("Fill in the blanks first! Tap them.");
					return;
				}
			}
			const uint64 now = getTime();
			const Draft draft = mDraft;
			// Back to where it started
			while (mPlaces.size() > 1 && (here().mScreen == Screen::TEMPLATES || here().mScreen == Screen::EDIT))
				mPlaces.pop_back();
			switch (draft.mKind)
			{
				case flickbook::Kind::POST:
					network.post(*draft.mTemplate, draft.mFill, draft.mEmojis, draft.mPicture, now);
					mPlaces.assign(1, Place());
					say("It's out there! Let's see what they say.");
					break;
				case flickbook::Kind::COMMENT:
					if (!network.comment(draft.mPost, *draft.mTemplate, draft.mFill, draft.mEmojis[0], now, draft.mReplyTo))
						say("Nobody can comment on this any more.");
					if (draft.mReplyTo == 0)
						here().mScroll = 100000.0f;
					break;
				case flickbook::Kind::MESSAGE:
					network.write(draft.mWho, *draft.mTemplate, draft.mFill, draft.mEmojis[0], now);
					here().mScroll = 100000.0f;
					break;
			}
			gearsounds::play(Sound::SEND);
			mNeedsItems = true;
			mIsDirty = true;
		}


		// ----- The finger -----

		void FlickbookApp::handle(const bottomscreen::Page::Touch& touch, float time)
		{
			const float elapsed = clamp(time - mTime, 0.0f, 0.1f);
			mTime = time;
			Network& network = get();
			const uint64 now = getTime();
			network.update(now);

			// What's new
			if (network.getChange() != mSeenChange || now / 30 != mSeenMinute)
			{
				mSeenChange = network.getChange();
				mSeenMinute = now / 30;
				if (here().mScreen == Screen::CHAT && network.getThread(here().mWho).mUnread > 0)
				{
					network.readThread(here().mWho);
					mSeenChange = network.getChange();
					gearsounds::play(Sound::MESSAGE);
					here().mScroll = 100000.0f;
				}
				const int unread = network.countUnread();
				if (unread > mUnreadBefore)
				{
					for (int who = 1; who < NUM_WHO; ++who)
					{
						if (network.getThread((uint8)who).mUnread > 0)
							say("New message from " + network.getName((uint8)who) + "!");
					}
					gearsounds::play(Sound::MESSAGE);
				}
				if (here().mScreen == Screen::CHAT && network.getThread(here().mWho).mIsTyping && here().mScroll >= (float)getRoom() - 40.0f)
					here().mScroll = 100000.0f;
				mUnreadBefore = unread;
				network.clearNews();
				std::string news;
				if (network.takeFriendNews(news) || (network.takeNoticeNews(news) && here().mScreen != Screen::NOTICES && here().mScreen != Screen::POST))
				{
					say(news);
					gearsounds::play(Sound::PING);
				}
				mNeedsItems = true;
				mIsDirty = true;
			}
			if (mToastUntil > 0.0f && mTime > mToastUntil)
			{
				mToastUntil = 0.0f;
				mIsDirty = true;
			}
			if (mNeedsItems)
				makeItems();

			// He's hungry
			if (network.getMeal().mPost != 0)
			{
				if (mMealTick < 0)
				{
					mMealWait += elapsed;
					if (!mIsTouching && canShowMeal())
					{
						mMealTick = 0;
						mMealWait = 0.0f;
						mBites = 0;
						mEaterX = 360.0f;
						mCrumbs.clear();
						mStepTime = mTime;
					}
					else if (mMealWait > 25.0f)
					{
						mMealWait = 0.0f;
						network.eat(now);
						gearsounds::play(Sound::SQUEAK);
						say("WA HA HA! Somebody ate something in the feed!");
					}
				}
			}
			else if (mMealTick < 0)
				mMealWait = 0.0f;
			if (mMealTick >= 0)
			{
				while (mTime >= mStepTime + 1.0f / 15.0f)
				{
					mStepTime = std::max(mStepTime + 1.0f / 15.0f, mTime - 0.2f);
					stepMeal();
					mIsDirty = true;
					if (mMealTick < 0)
						break;
				}
				mPressed = Hit();
				mIsTouching = false;
				return;				// Everybody watches
			}

			const Vec2i position(touch.mX, touch.mY);
			const auto findHit = [&](const Vec2i& at)
			{
				for (const Hit& hit : mBottomHits)
				{
					if (hit.mRect.contains(at))
						return hit;
				}
				if (VIEW_RECT.contains(at))
				{
					const int y = at.y - VIEW_RECT.y + (int)here().mScroll;
					for (const Item& item : mItems)
					{
						if (y < item.mY || y >= item.mY + item.mHeight)
							continue;
						for (const Hit& hit : getCard(item).mHits)
						{
							if (hit.mRect.contains(Vec2i(at.x, y - item.mY)))
							{
								Hit found = hit;
								found.mRect.y += item.mY - (int)here().mScroll + VIEW_RECT.y;
								return found;
							}
						}
					}
				}
				return Hit();
			};
			if (touch.mDown)
			{
				mIsTouching = true;
				mIsScrolling = false;
				mFinger = mFirstFinger = position;
				mFirstScroll = here().mScroll;
				mSpeed = 0.0f;
				mPressed = findHit(position);
				mIsDirty = true;
			}
			else if (mIsTouching && touch.mHeld)
			{
				if (!mIsScrolling && VIEW_RECT.contains(mFirstFinger) && std::abs(position.y - mFirstFinger.y) > 6)
				{
					mIsScrolling = true;
					mPressed = Hit();
				}
				if (mIsScrolling)
				{
					here().mScroll = clamp(mFirstScroll - (float)(position.y - mFirstFinger.y), 0.0f, (float)getRoom());
					mSpeed = mSpeed * 0.5f - (float)(position.y - mFinger.y) / std::max(elapsed, 0.008f) * 0.5f;
					mIsDirty = true;
				}
				else if (mPressed.mAction != Action::NONE && !mPressed.mRect.contains(position))
				{
					mPressed = Hit();
					mIsDirty = true;
				}
				mFinger = position;
			}
			else if (mIsTouching)
			{
				mIsTouching = false;
				const Hit hit = mPressed;
				mPressed = Hit();
				mIsDirty = true;
				if (hit.mAction != Action::NONE && !mIsScrolling)
					onTap(hit);
			}
			else if (std::abs(mSpeed) > 8.0f)
			{
				// It rolls on for a bit
				const float before = here().mScroll;
				here().mScroll = clamp(before + mSpeed * elapsed, 0.0f, (float)getRoom());
				mSpeed *= std::pow(0.04f, elapsed);
				if (here().mScroll != before)
					mIsDirty = true;
				else if (here().mScroll <= 0.0f || here().mScroll >= (float)getRoom())
					mSpeed = 0.0f;
			}
		}

		void FlickbookApp::onTap(const Hit& hit)
		{
			Network& network = get();
			const uint64 now = getTime();
			switch (hit.mAction)
			{
				case Action::OPEN_POST:
					if (here().mScreen != Screen::POST)
					{
						gearsounds::play(Sound::TAP);
						go(Screen::POST, hit.mId);
					}
					return;
				case Action::PROFILE:
					if (hit.mIndex == (int)OMOCHAO)
					{
						static const char* const WORDS[4] = { "\"You're going up against VECTOR!\"", "\"Hello! I'm Omochao!\"", "\"You can't turn me off here!\"", "\"Did you know? You just tapped my face!\"" };
						gearsounds::play(Sound::TAP);
						say(WORDS[rand() % 4]);
						return;
					}
					if (hit.mIndex >= (int)SOMEBODY)
						return;
					gearsounds::play(Sound::TAP);
					if (here().mScreen != Screen::PROFILE || here().mWho != hit.mIndex)
						go(Screen::PROFILE, 0, (uint8)hit.mIndex);
					return;
				case Action::LIKE:
				case Action::DISLIKE:
				{
					const Post* post = network.findPost(hit.mId);
					if (nullptr != post && post->mAuthor == PLAYER)
					{
						gearsounds::play(Sound::REFUSED);
						say("Liking your own post? Robotnik does that!");
						return;
					}
					network.react(hit.mId, hit.mAction == Action::LIKE, now);
					gearsounds::play((hit.mAction == Action::LIKE) ? Sound::PING : Sound::BLIP);
					break;
				}
				case Action::REPLY:
				{
					const Post* post = network.findPost(hit.mId);
					if (nullptr == post || hit.mIndex >= (int)post->mComments.size() || post->mComments[(size_t)hit.mIndex].mIsEaten)
						return;
					if (post->mComments.size() >= (size_t)Network::MAX_ALL_COMMENTS)
					{
						say("Everything's been said here.");
						return;
					}
					gearsounds::play(Sound::TAP);
					const Comment& comment = post->mComments[(size_t)hit.mIndex];
					startWriting(flickbook::Kind::COMMENT);
					mDraft.mReplyTo = getCommentKey(comment);
					mDraft.mFitting = getAnswerGroup(comment.mTone);
					mDraft.mGroup = mDraft.mFitting;
					mDraft.mWho = comment.mAuthor;
					say("Answering " + network.getName(comment.mAuthor) + "!");
					return;
				}
				case Action::LIKE_COMMENT:
					network.likeComment(hit.mId, hit.mIndex);
					gearsounds::play(Sound::PING);
					break;
				case Action::ERASE:
					network.erase(hit.mId);
					gearsounds::play(Sound::CLOSE);
					back();
					say("Gone. Nobody saw anything!");
					break;
				case Action::CHAT:
				case Action::MESSAGE_THEM:
					gearsounds::play(Sound::TAP);
					go(Screen::CHAT, 0, (uint8)hit.mIndex);
					here().mScroll = 100000.0f;
					break;

				case Action::QUICK:
					network.writeQuickReply((uint8)hit.mIndex, (int)hit.mId, now);
					here().mScroll = 100000.0f;
					gearsounds::play(Sound::SEND);
					mNeedsItems = true;
					break;

				// The bar at the bottom
				case Action::FEED:
					gearsounds::play(Sound::PAGE);
					go(Screen::FEED);
					break;
				case Action::NOTICES:
					gearsounds::play(Sound::PAGE);
					mPlaces.assign(1, Place());
					go(Screen::NOTICES);
					break;
				case Action::OPEN_NOTICE:
					gearsounds::play(Sound::TAP);
					openNotice(hit.mIndex);
					break;
				case Action::INBOX:
					gearsounds::play(Sound::PAGE);
					mPlaces.assign(1, Place());
					go(Screen::INBOX);
					break;
				case Action::ME:
					gearsounds::play(Sound::PAGE);
					mPlaces.assign(1, Place());
					go(Screen::PROFILE, 0, PLAYER);
					break;
				case Action::WRITE:
					gearsounds::play(Sound::TAP);
					if (here().mScreen == Screen::POST)
					{
						const Post* post = network.findPost(here().mPost);
						if (nullptr == post || post->mIsEaten || post->mComments.size() >= (size_t)Network::MAX_ALL_COMMENTS)
						{
							say((nullptr != post && post->mIsEaten) ? "There's nothing left of it to comment on." : "Everything's been said here.");
							break;
						}
					}
					startWriting((here().mScreen == Screen::POST) ? flickbook::Kind::COMMENT : (here().mScreen == Screen::CHAT) ? flickbook::Kind::MESSAGE : flickbook::Kind::POST);
					break;

				// Writing
				case Action::GROUP:
					gearsounds::play(Sound::TAP);
					mDraft.mGroup = hit.mIndex;
					here().mScroll = 0.0f;
					break;
				case Action::TEMPLATE:
				{
					gearsounds::play(Sound::TAP);
					mDraft.mTemplate = getTemplates(mDraft.mKind, mDraft.mGroup)[(size_t)hit.mIndex];
					mDraft.mFill = Fill();
					// Who it's for is clear already
					const Post* post = network.findPost(mDraft.mPost);
					if (mDraft.mKind == flickbook::Kind::COMMENT && nullptr != post && (post->mAuthor != PLAYER || (mDraft.mReplyTo != 0 && mDraft.mWho != OMOCHAO)))
						mDraft.mFill.set(Blank::WHO, (mDraft.mReplyTo != 0 && mDraft.mWho != OMOCHAO) ? mDraft.mWho : post->mAuthor);
					go(Screen::EDIT, mDraft.mPost, mDraft.mWho);
					break;
				}
				case Action::BLANK:
					gearsounds::play(Sound::TAP);
					mDraft.mBlank = hit.mIndex & 15;
					mDraft.mIsSecond = (hit.mIndex & 16) != 0;
					go(Screen::WORDS);
					break;
				case Action::WORD:
					gearsounds::play(Sound::TAP);
					if (mDraft.mIsSecond)
						mDraft.mFill.mSecond = (uint8)hit.mIndex;
					else
						mDraft.mFill.mWords[mDraft.mBlank] = (uint8)hit.mIndex;
					back();
					break;
				case Action::EMOJI_SLOT:
					gearsounds::play(Sound::TAP);
					mDraft.mSlot = hit.mIndex;
					go(Screen::EMOJIS);
					break;
				case Action::EMOJI:
					gearsounds::play(Sound::TAP);
					mDraft.mEmojis[mDraft.mSlot] = (uint8)hit.mIndex;
					back();
					break;
				case Action::PICTURE_SLOT:
					gearsounds::play(Sound::TAP);
					go(Screen::PICTURES);
					findPhotos();
					break;
				case Action::STICKER_SLOT:
					gearsounds::play(Sound::TAP);
					go(Screen::STICKERS);
					break;
				case Action::PHOTO:
				{
					// The post gets a copy of its own
					uint32 number = 1;
					for (const Post& post : network.getPosts())
						number = std::max(number, (uint32)post.mPicture.mPhoto + 1);
					if (!savePhoto(hit.mIndex, number))
					{
						gearsounds::play(Sound::REFUSED);
						say("This photo can't be read.");
						return;
					}
					gearsounds::play(Sound::CAMERA);
					mDraft.mPicture.mKind = Picture::Kind::PHOTO;
					mDraft.mPicture.mPhoto = number;
					back();
					break;
				}
				case Action::PLACE:
					gearsounds::play(Sound::CAMERA);
					if (hit.mIndex < 0)
						mDraft.mPicture = Picture();
					else
					{
						mDraft.mPicture.mKind = Picture::Kind::PLACE;
						mDraft.mPicture.mPlace = (uint8)hit.mIndex;
						mDraft.mPicture.mView = (uint8)(rand() % 256);
					}
					back();
					break;
				case Action::STICKER:
					gearsounds::play(Sound::TAP);
					mDraft.mPicture.mSticker = (Picture::Sticker)(hit.mIndex >> 16);
					mDraft.mPicture.mWhat = (uint8)(hit.mIndex & 0xff);
					mDraft.mPicture.mMood = (uint8)((hit.mIndex >> 8) & 0xff);
					back();
					break;
				case Action::DICE:
					gearsounds::play(Sound::BLIP);
					surprise();
					break;
				case Action::SEND:
					send();
					break;
				default:
					return;
			}
			mNeedsItems = true;
			mIsDirty = true;
		}


		// ----- What's on the screen -----

		void FlickbookApp::addItem(Kind kind, uint32 id, int index, int height, uint64 key, const std::string& text)
		{
			Item item;
			item.mKind = kind;
			item.mId = id;
			item.mIndex = index;
			item.mY = mItems.empty() ? 3 : (mItems.back().mY + mItems.back().mHeight);
			item.mHeight = height;
			item.mKey = mixHash(mixHash(mixHash(1469598103934665603ull, (uint64)kind), id), mixHash((uint64)index, key));
			item.mText = text;
			mItems.push_back(item);
		}

		int FlickbookApp::getRoom() const
		{
			return mItems.empty() ? 0 : std::max(mItems.back().mY + mItems.back().mHeight + 4 - VIEW_RECT.height, 0);
		}

		void FlickbookApp::makeItems()
		{
			mNeedsItems = false;
			Network& network = get();
			if (mShowsNotices && here().mScreen != Screen::NOTICES)
				network.readNotices();			// Only now, so the new ones stand out until then
			mShowsNotices = (here().mScreen == Screen::NOTICES);
			const uint64 now = getTime();
			mItems.clear();
			const Place place = here();
			const bool isDetail = (place.mScreen == Screen::POST);

			const auto addPost = [&](const Post& post)
			{
				uint64 key = mixHash(post.countLikes(), post.countDislikes());
				key = mixHash(key, (post.mLikedBy & 1) | ((post.mDislikedBy & 1) << 1) | (post.mIsEaten ? 4 : 0) | (isDetail ? 8 : 0));
				key = mixHash(key, post.mComments.size());
				key = mixHash(key, (uint64)rmx::getMurmur2_64(getAge(post.mTime, now)));
				addItem(Kind::POST, post.mId, 0, measure(post).mHeight + 3, key);
			};
			const auto addNote = [&](const std::string& text)  { addItem(Kind::NOTE, 0, 0, (int)wrap(global::mOxyfontTiny, text, 280).size() * 11 + 8, rmx::getMurmur2_64(text), text); };

			switch (place.mScreen)
			{
				case Screen::FEED:
					for (const Post& post : network.getPosts())
						addPost(post);
					break;

				case Screen::POST:
				{
					const Post* post = network.findPost(place.mPost);
					if (nullptr == post)
					{
						addNote("This post is gone.");
						break;
					}
					addPost(*post);
					if (post->mIsEaten)
						break;
					// Who likes it
					std::string likers;
					int count = 0;
					for (int k = 0; k < SOMEBODY; ++k)
					{
						// Real players first
						const int who = (k == 0) ? (int)PLAYER : (k <= MAX_FRIENDS) ? (FIRST_FRIEND + k - 1) : (k - MAX_FRIENDS);
						if ((post->mLikedBy >> who) & 1)
						{
							++count;
							if (count <= 3)
								likers += (likers.empty() ? "" : ", ") + ((who == PLAYER) ? std::string("you") : network.getName((uint8)who));
						}
					}
					if (count > 0)
					{
						const uint32 others = post->countLikes() - (uint32)std::min(count, 3);
						const std::string text = "Liked by " + likers + ((others > 0) ? (" and " + getCount(others) + " more") : std::string());
						addItem(Kind::LIKERS, post->mId, (post->mAuthor == PLAYER) ? 1 : 0, 16, rmx::getMurmur2_64(text), text);
					}
					else if (post->mAuthor == PLAYER)
						addItem(Kind::LIKERS, post->mId, 1, 16, 0);
					for (const int k : getThreadOrder(*post))
					{
						const Comment& comment = post->mComments[(size_t)k];
						const int lines = comment.mIsEaten ? 1 : (int)wrap(global::mOxyfontSmall, comment.mText, getCommentRoom(*post, comment)).size();
						uint64 key = mixHash(comment.mLikedBy, comment.mIsEaten ? 1 : 0);
						key = mixHash(key, rmx::getMurmur2_64(getAge(comment.mTime, now)));
						addItem(Kind::COMMENT, post->mId, k, 19 + lines * LINE_HEIGHT + 5 + ((!comment.mIsEaten && isBig(comment.mEmoji)) ? 6 : 0), key);
					}
					if (post->mComments.empty())
						addNote("Nobody has said anything yet. Tap WRITE to be the first!");
					break;
				}

				case Screen::NOTICES:
				{
					const std::vector<Notice>& notices = network.getNotices();
					if (notices.empty())
						addNote("Nothing yet! Here you'll see who answers you, likes your posts or writes about you.");
					for (size_t k = 0; k < notices.size(); ++k)
					{
						const Notice& notice = notices[k];
						const Post* post = network.findPost(notice.mPost);
						uint64 key = mixHash((uint64)notice.mWhy * 1000 + notice.mWho + (notice.mIsNew ? 500 : 0), mixHash(notice.mPost, notice.mComment));
						key = mixHash(key, rmx::getMurmur2_64(getAge(notice.mTime, now)));
						addItem(Kind::NOTICE, notice.mPost, (int)k, 40, mixHash(key, (nullptr != post) ? (uint64)(post->mLikedBy | 1) : 0));
					}
					break;
				}

				case Screen::INBOX:
				{
					// Whoever wrote last is at the top
					std::vector<uint8> order;
					for (int who = 1; who < NUM_WHO; ++who)
					{
						if (network.isThere((uint8)who))
							order.push_back((uint8)who);
					}
					std::stable_sort(order.begin(), order.end(), [&](uint8 a, uint8 b)
					{
						const std::vector<Message>& first = network.getThread(a).mMessages;
						const std::vector<Message>& second = network.getThread(b).mMessages;
						return (first.empty() ? 0 : first.back().mTime) > (second.empty() ? 0 : second.back().mTime);
					});
					for (const uint8 who : order)
					{
						const Thread& thread = network.getThread(who);
						uint64 key = mixHash((uint64)thread.mUnread, thread.mIsTyping ? 1 : 0);
						if (!thread.mMessages.empty())
							key = mixHash(key, rmx::getMurmur2_64(thread.mMessages.back().mText + getAge(thread.mMessages.back().mTime, now)));
						addItem(Kind::THREAD, 0, who, 37, mixHash(key, (uint64)(network.getFriendship(who) + 20)));
					}
					break;
				}

				case Screen::CHAT:
				{
					const Thread& thread = network.getThread(place.mWho);
					if (thread.mMessages.empty())
						addNote("This is the start of your chat with " + network.getName(place.mWho) + ". Say hi!");
					for (size_t k = 0; k < thread.mMessages.size(); ++k)
					{
						const Message& message = thread.mMessages[k];
						const int lines = (int)wrap(global::mOxyfontSmall, message.mText, 200).size();
						addItem(Kind::MESSAGE, (uint32)k, place.mWho, lines * LINE_HEIGHT + 13 + (isBig(message.mEmoji) ? 6 : 0), rmx::getMurmur2_64(message.mText) + message.mTime);
					}
					if (thread.mIsTyping)
						addItem(Kind::TYPING, 0, place.mWho, 24, 0);
					const std::vector<std::string> replies = network.getQuickReplies(place.mWho);
					for (size_t k = 0; k < replies.size(); ++k)
					{
						const int lines = (int)wrap(global::mOxyfontSmall, replies[k], 220).size();
						addItem(Kind::QUICK, (uint32)k, place.mWho, lines * LINE_HEIGHT + 14 + ((k == 0) ? 14 : 0), rmx::getMurmur2_64(replies[k]) + k);
					}
					break;
				}

				case Screen::PROFILE:
				{
					addItem(Kind::PROFILE, 0, place.mWho, 84, mixHash(mixHash((uint64)(network.getFriendship(place.mWho) + 20), network.getFollowers()), mixHash(network.getNumOwnPosts(), network.getNumEaten())));
					bool hasPosts = false;
					for (const Post& post : network.getPosts())
					{
						if (post.mAuthor == place.mWho)
						{
							addPost(post);
							hasPosts = true;
						}
					}
					if (!hasPosts)
						addNote((place.mWho == PLAYER) ? "You haven't posted anything yet. Tap WRITE!" : "No posts at the moment.");
					break;
				}

				case Screen::TEMPLATES:
				{
					const std::vector<const Template*>& templates = getTemplates(mDraft.mKind, mDraft.mGroup);
					addItem(Kind::EXTRAS, 0, 100 + mDraft.mGroup, 23, (uint64)mDraft.mKind);
					for (size_t k = 0; k < templates.size(); ++k)
					{
						std::vector<Run> runs;
						const int lines = layout(templates[k]->mText, nullptr, 292, runs);
						addItem(Kind::TEMPLATE, (uint32)mDraft.mKind, (int)k, lines * 17 + 11, (uint64)mDraft.mGroup);
					}
					break;
				}

				case Screen::EDIT:
				{
					std::vector<Run> runs;
					const int lines = (nullptr != mDraft.mTemplate) ? layout(mDraft.mTemplate->mText, &mDraft.mFill, 292, runs) : 1;
					uint64 key = rmx::getMurmur2_64((nullptr != mDraft.mTemplate) ? std::string(mDraft.mTemplate->mText) : std::string());
					for (const uint8 word : mDraft.mFill.mWords)
						key = mixHash(key, word);
					addItem(Kind::PREVIEW, 0, 0, lines * 17 + 30, mixHash(key, mDraft.mFill.mSecond));
					key = 0;
					for (const uint8 emoji : mDraft.mEmojis)
						key = mixHash(key, emoji);
					const Picture& picture = mDraft.mPicture;
					key = mixHash(mixHash(key, (uint64)picture.mKind * 1000 + picture.mPlace), (uint64)picture.mSticker * 100000 + picture.mWhat * 10 + picture.mMood + (uint64)picture.mLight * 10000000 + (uint64)picture.mFriend * 100000000);
					addItem(Kind::EXTRAS, 0, (int)mDraft.mKind, (mDraft.mKind == flickbook::Kind::POST) ? 74 : 44, mixHash(mixHash(key, picture.mPhoto), picture.mView));
					break;
				}

				case Screen::WORDS:
				{
					const int count = (int)network.getChoices((Blank)mDraft.mBlank).size();
					const int columns = (mDraft.mBlank == (int)Blank::WHO) ? 4 : (mDraft.mBlank == (int)Blank::THING || mDraft.mBlank == (int)Blank::PLACE || mDraft.mBlank == (int)Blank::DOING) ? 2 : 3;
					const int height = (mDraft.mBlank == (int)Blank::WHO) ? 48 : 25;
					for (int row = 0; row * columns < count; ++row)
						addItem(Kind::WORDS, (uint32)mDraft.mBlank * 16 + (uint32)columns, row, height, 0);
					break;
				}

				case Screen::EMOJIS:
					for (int row = 0; row < (NUM_FOR_ALL + 1 + 5) / 6; ++row)
						addItem(Kind::EMOJIS, 0, row, 38, 0);
					break;

				case Screen::PICTURES:
				{
					addNote("YOUR PHOTOS (press L + R anywhere in the game to take one)");
					for (int row = 0; row * 3 < (int)mPhotoFiles.size(); ++row)
						addItem(Kind::PHOTOS, 0, row, 62, mPhotoFiles.size());
					addNote("PLACES");
					for (int row = 0; row * 2 < NUM_PLACE_PICTURES + 1; ++row)
						addItem(Kind::PLACES, 0, row, 48, 0);
					break;
				}

				case Screen::STICKERS:
				{
					const int count = (int)getStickers().size();
					for (int row = 0; row * 5 < count; ++row)
						addItem(Kind::STICKERS, 0, row, 52, 0);
					break;
				}
			}
			here().mScroll = clamp(here().mScroll, 0.0f, (float)getRoom());
		}

		const FlickbookApp::Card& FlickbookApp::getCard(const Item& item)
		{
			++mFrame;
			for (Card& card : mCards)
			{
				if (card.mKey == item.mKey)
				{
					card.mUsed = mFrame;
					return card;
				}
			}
			Card* target = nullptr;
			if (mCards.size() < MAX_CARDS)
			{
				mCards.emplace_back();
				target = &mCards.back();
			}
			else
				target = &*std::min_element(mCards.begin(), mCards.end(), [](const Card& a, const Card& b)  { return a.mUsed < b.mUsed; });

			if (mPaperPixels.empty())
				mPaperPixels.resize(Canvas::WIDTH * Canvas::HEIGHT);
			std::fill(mPaperPixels.begin(), mPaperPixels.end(), 0u);		// See-through where nothing gets drawn
			mPaper.setPixels(mPaperPixels.data());
			mPaper.resetClip();
			target->mKey = item.mKey;
			target->mUsed = mFrame;
			target->mHeight = std::min(item.mHeight, (int)Canvas::HEIGHT);
			target->mHits.clear();
			mIsUnfinished = false;
			paint(item, mPaper, *target);
			if (mIsUnfinished)
			{
				target->mKey = 0;		// Once more in a moment
				mIsDirty = true;
			}
			target->mPixels.assign(mPaperPixels.begin(), mPaperPixels.begin() + target->mHeight * Canvas::WIDTH);
			return *target;
		}

		void FlickbookApp::drawAvatar(Canvas& canvas, uint8 who, int x, int y, int mood, bool isSmall)
		{
			const int size = isSmall ? SMALL_AVATAR : AVATAR;
			std::vector<uint32> other;
			std::vector<uint32>& pixels = (mood == 1) ? mFaces[((who == OMOCHAO) ? (SOMEBODY + 1) : who) * 2 + (isSmall ? 1 : 0)] : other;
			if (pixels.empty())
			{
				pixels.resize((size_t)(size * size), 0);
				if (who != CLAUDE)
				{
					// A round picture of them, out of the game where it has one, in its own pixels
					std::vector<uint32> face((size_t)(size * size), 0);
					Bitmap sprite;
					const bool isReal = getSprite(who, sprite);
					if (isReal)
					{
						// The head is what's on top, and they all look to the right
						int left = sprite.getWidth(), right = 0, top = sprite.getHeight();
						for (int py = 0; py < sprite.getHeight() && py < top + 20; ++py)
						{
							for (int px = 0; px < sprite.getWidth(); ++px)
							{
								if ((sprite.getPixel(px, py) >> 24) < 0x80)
									continue;
								left = std::min(left, px);
								right = std::max(right, px + 1);
								top = std::min(top, py);
							}
						}
						const int fromX = (left + right) / 2 - size / 2 + (isSmall ? 2 : 1);
						const int fromY = top - (isSmall ? 0 : 3);
						for (int py = 0; py < size; ++py)
						{
							for (int px = 0; px < size; ++px)
							{
								if (fromX + px >= 0 && fromX + px < sprite.getWidth() && fromY + py >= 0 && fromY + py < sprite.getHeight())
									face[(size_t)(py * size + px)] = sprite.getPixel(fromX + px, fromY + py);
							}
						}
					}
					else
					{
						const int inner = size - 2;
						std::vector<uint32> painted((size_t)(inner * inner), 0);
						uint32_t* const target = reinterpret_cast<uint32_t*>(painted.data());
						if (who == PLAYER)
							extrachars::paintFace(painted.data(), inner, mCharacters, mLook, (uint8)mood);
						else if (who == OMOCHAO)
							flickbookart::paint(target, inner, flickbookart::OMOCHAO_FACE);
						else if (Network::isFriend(who))
							extrachars::paintFace(painted.data(), inner, get().getPerson(who).mCharacters, Look(), (uint8)mood);
						else if (who == WAWARIO)
							flickbookart::paint(target, inner, flickbookart::WAWARIO_FACE);
						else
							emotes::paint(target, inner, getFace(who), (uint8)mood);
						for (int py = 0; py < inner; ++py)
							memcpy(&face[(size_t)((py + 1) * size + 1)], &painted[(size_t)(py * inner)], (size_t)inner * sizeof(uint32));
					}
					const uint32 color = getColor(who);
					const float middle = (float)size * 0.5f;
					for (int py = 0; py < size; ++py)
					{
						for (int px = 0; px < size; ++px)
						{
							const float distance = std::sqrt(((float)px + 0.5f - middle) * ((float)px + 0.5f - middle) + ((float)py + 0.5f - middle) * ((float)py + 0.5f - middle));
							const float cover = clamp(middle - distance, 0.0f, 1.0f);
							if (cover <= 0.0f)
								continue;
							uint32 pixel = mix(color, WHITE, 110);
							if (distance <= middle - 1.5f)
							{
								// Hard bands behind them, like a sky in the game
								const int band = py * 4 / size;
								pixel = mix(color, DARK, 190 - band * 32);
								const uint32 point = face[(size_t)(py * size + px)];
								pixel = mix(pixel, point, (int)(point >> 24) + (int)(point >> 31));
							}
							pixels[(size_t)(py * size + px)] = (pixel & 0xffffff) | ((uint32)(cover * 255.0f) << 24);
						}
					}
				}
				else
				{
					// A small light in the dark
					std::vector<uint32> spark((size_t)(size * size));
					flickbookart::paint(reinterpret_cast<uint32_t*>(spark.data()), size, SPARK);
					const float middle = (float)size * 0.5f;
					for (int py = 0; py < size; ++py)
					{
						for (int px = 0; px < size; ++px)
						{
							const float distance = std::sqrt(((float)px + 0.5f - middle) * ((float)px + 0.5f - middle) + ((float)py + 0.5f - middle) * ((float)py + 0.5f - middle));
							const float cover = clamp(middle - distance, 0.0f, 1.0f);
							if (cover <= 0.0f)
								continue;
							uint32 pixel = (distance > middle - 1.6f) ? rgb(0x100818) : rgb(0x30204c);
							if (distance <= middle - 1.6f)
							{
								const uint32 point = spark[(size_t)(py * size + px)];
								pixel = mix(pixel, point, (int)(point >> 24));
							}
							pixels[(size_t)(py * size + px)] = (pixel & 0xffffff) | ((uint32)(cover * 255.0f) << 24);
						}
					}
				}
			}
			canvas.drawPicture(pixels.data(), size, x, y);
			// A sprite can't change its face, so how they feel goes next to it
			if (!isSmall && mood >= 2 && mood <= 4 && who != CLAUDE && who != WAWARIO)
				drawArt(canvas, (mood == 2) ? (int)LAUGH : (mood == 3) ? (int)CRY : (int)ANGRY, 13, x + size - 10, y + size - 10);
		}

		bool FlickbookApp::getSprite(uint8 who, Bitmap& outBitmap)
		{
			Vec2i origin;
			if (who == WAWARIO || who == OMOCHAO || who == CLAUDE)
				return false;
			if (who == NORBERT)
				return norbertart::drawFrame(getMoves(Character::SONIC).mStand, outBitmap, origin);
			if (who == ROBOTNIK)
			{
				const SpriteFrame* frame = getRobotnik(Mood::STANDING);
				if (nullptr != frame)
					outBitmap = frame->mBitmap;
				return (nullptr != frame && !outBitmap.empty());
			}
			if (who == MECHA)
			{
				BadnikPicture picture;
				picture.set(39);
				for (int guard = 0; guard < 8 && !picture.prepare(); ++guard) {}
				outBitmap = picture.mFrames[0];
				return !outBitmap.empty();
			}
			int body = (who == SONIC) ? 0 : (who == TAILS) ? 1 : (who == KNUCKLES) ? 2 : -1;
			std::string key;
			if (who == PLAYER || Network::isFriend(who))
			{
				const uint8 characters = (who == PLAYER) ? mCharacters : get().getPerson(who).mCharacters;
				if (who == SOMEBODY)
					return false;
				body = (characters == 2) ? 1 : (characters == 3 || characters == 4) ? 2 : 0;
				if (who == PLAYER && mLook.isSet())
				{
					const int extra = extrachars::find(mLook);
					if (extra < 0)
						return false;
					key = extrachars::getAll()[(size_t)extra].mKey;
				}
			}
			if (body >= 0)
			{
				Actor actor;
				actor.set((Character)body, false, key);
				const uint8 stand = getMoves((Character)body).mStand;
				for (int guard = 0; guard < 60; ++guard)
				{
					const bool isMore = actor.prepare();
					const SpriteFrame* frame = actor.getFrame(stand);
					if (nullptr != frame && !frame->mBitmap.empty())
					{
						outBitmap = frame->mBitmap;
						return true;
					}
					if (!isMore)
						break;
				}
				return false;
			}
			// The others come with mods, or are in the game with their artist's permission
			static const char* const NAMES[] = { "AMY", "MIGHTY", "RAY", "CREAM", "ROUGE", "METAL SONIC", nullptr, "FANG", nullptr, "SHADOW", "SILVER", "BLAZE", "ESPIO", "VECTOR" };
			if (who < AMY || who > VECTOR)
				return false;
			guests::prepare(WString(Configuration::instance().mAppDataPath).toStdString() + "guests/");
			for (const guests::Info& info : guests::getAll())
			{
				guests::Guest guest;
				if (nullptr == NAMES[who - AMY] || info.mName != NAMES[who - AMY] || !guests::load(info.mId, guest))
					continue;
				const guests::Frame& frame = guest.mFrames[guests::STAND];
				if (frame.mWidth == 0 || frame.mPixels.size() < (size_t)frame.mWidth * frame.mHeight)
					continue;
				outBitmap.create(frame.mWidth, frame.mHeight, 0);
				for (int k = 0; k < frame.mWidth * frame.mHeight; ++k)
				{
					const uint8 index = frame.mPixels[(size_t)k];
					if (index != 0 && index < guest.mPalette.size())
						outBitmap.setPixel(k % frame.mWidth, k / frame.mWidth, guest.mPalette[index] | 0xff000000);
				}
				return true;
			}
			return false;
		}

		void FlickbookApp::openNotice(int index)
		{
			if (index >= (int)get().getNotices().size())
				return;
			const Notice notice = get().getNotices()[(size_t)index];
			go(Screen::POST, notice.mPost);
			makeItems();
			const Post* post = get().findPost(notice.mPost);
			for (const Item& item : mItems)
			{
				// Right to what they said
				if (nullptr != post && item.mKind == Kind::COMMENT && item.mIndex < (int)post->mComments.size() && getCommentKey(post->mComments[(size_t)item.mIndex]) == notice.mComment)
					here().mScroll = clamp((float)item.mY - 50.0f, 0.0f, (float)getRoom());
			}
			mNeedsItems = true;
		}

		void FlickbookApp::drawArt(Canvas& canvas, int what, int size, int x, int y, uint32 color, int strength)
		{
			for (const Art& art : mArt)
			{
				if (art.mWhat == what && art.mSize == size && art.mColor == color)
				{
					canvas.drawPicture(art.mPixels.data(), size, x, y, strength);
					return;
				}
			}
			Art art;
			art.mWhat = what;
			art.mSize = size;
			art.mColor = color;
			art.mPixels.resize((size_t)(size * size));
			flickbookart::paint(reinterpret_cast<uint32_t*>(art.mPixels.data()), size, what, ((color & 0xff) << 16) | (color & 0xff00) | ((color >> 16) & 0xff));
			mArt.push_back(art);
			canvas.drawPicture(art.mPixels.data(), size, x, y, strength);
		}


		// ----- Sentences with blanks -----

		int FlickbookApp::layout(const char* text, const Fill* fill, int width, std::vector<Run>& outRuns)
		{
			static const char* const NAMES[NUM_BLANKS] = { "who", "place", "thing", "food", "feel", "doing", "many" };
			outRuns.clear();
			Font& font = global::mOxyfontSmall;
			const int space = font.getWidth("i i") - font.getWidth("ii");
			int x = 0;
			int line = 0;
			bool wasThere[NUM_BLANKS] = { false };
			const auto add = [&](Run& run, bool gap)
			{
				const int before = (gap && x > 0) ? space : 0;
				if (x > 0 && x + before + run.mWidth > width)
				{
					++line;
					x = 0;
				}
				else
					x += before;
				run.mX = x;
				run.mLine = line;
				x += run.mWidth;
				outRuns.push_back(run);
			};
			std::string word;
			bool gap = false;
			const auto flush = [&]()
			{
				if (word.empty())
					return;
				Run run;
				run.mText = word;
				run.mWidth = font.getWidth(word);
				add(run, gap);
				word.clear();
				gap = false;
			};
			for (const char* c = text; *c != 0; ++c)
			{
				if (*c == ' ')
				{
					flush();
					gap = true;
				}
				else if (*c == '{')
				{
					flush();
					const char* end = strchr(c, '}');
					const std::string name(c + 1, end);
					for (int k = 0; k < NUM_BLANKS; ++k)
					{
						if (name != NAMES[k])
							continue;
						Run run;
						run.mBlank = k;
						run.mIsSecond = wasThere[k];
						wasThere[k] = true;
						const uint8 filled = (nullptr == fill) ? NONE : run.mIsSecond ? fill->mSecond : fill->mWords[k];
						run.mText = (filled == NONE) ? std::string(BLANK_LABELS[k]) : (k == (int)Blank::WHO) ? get().getName(filled) : std::string(getWord((Blank)k, filled));
						run.mWidth = font.getWidth(run.mText) + 10;
						add(run, gap);
						gap = false;
					}
					c = end;
				}
				else
					word += *c;
			}
			flush();
			return line + 1;
		}

		void FlickbookApp::paintRuns(const std::vector<Run>& runs, Canvas& canvas, int x, int y, std::vector<Hit>* hits)
		{
			for (const Run& run : runs)
			{
				const int left = x + run.mX;
				const int top = y + run.mLine * 17;
				if (run.mBlank < 0)
				{
					write(canvas, global::mOxyfontSmall, left, top + 1, run.mText, WHITE);
					continue;
				}
				const bool isEmpty = (run.mText == BLANK_LABELS[run.mBlank]);
				const uint32 color = BLANK_COLORS[run.mBlank];
				canvas.fill(Recti(left + 1, top, run.mWidth - 2, 16), color);
				canvas.fill(Recti(left, top + 1, run.mWidth, 14), color);
				canvas.fill(Recti(left + 1, top + 1, run.mWidth - 2, 14), mix(DARK, color, isEmpty ? 70 : 130));
				write(canvas, global::mOxyfontSmall, left + 5, top + 1, run.mText, isEmpty ? color : WHITE);
				if (nullptr != hits)
				{
					Hit hit;
					hit.mAction = Action::BLANK;
					hit.mIndex = run.mBlank | (run.mIsSecond ? 16 : 0);
					hit.mRect = Recti(left - 2, top - 2, run.mWidth + 4, 20);
					hits->push_back(hit);
				}
			}
		}


		// ----- Painting -----

		void FlickbookApp::paint(const Item& item, Canvas& canvas, Card& card)
		{
			Network& network = get();
			const uint64 now = getTime();
			Font& small = global::mOxyfontSmall;
			Font& tiny = global::mOxyfontTiny;
			const auto addHit = [&](Action action, uint32 id, int index, const Recti& rect)
			{
				Hit hit;
				hit.mAction = action;
				hit.mId = id;
				hit.mIndex = index;
				hit.mRect = rect;
				card.mHits.push_back(hit);
			};

			switch (item.mKind)
			{
				case Kind::POST:
				{
					const Post* post = network.findPost(item.mId);
					if (nullptr != post)
						paintPost(*post, canvas, card, item.mHeight - 3);
					break;
				}

				case Kind::LIKERS:
				{
					drawArt(canvas, HEART, 11, 12, 2);
					write(canvas, tiny, 28, 3, item.mText.empty() ? std::string("No likes so far") : cut(tiny, item.mText, (item.mIndex == 1) ? 220 : 280), GRAY);
					if (item.mIndex == 1)
					{
						write(canvas, tiny, 308, 3, "DELETE", RED, 3, 60);
						addHit(Action::ERASE, item.mId, 0, Recti(250, 0, 66, 16));
					}
					break;
				}

				case Kind::COMMENT:
				{
					const Post* post = network.findPost(item.mId);
					if (nullptr == post || item.mIndex >= (int)post->mComments.size())
						break;
					const Comment& comment = post->mComments[(size_t)item.mIndex];
					const uint32 color = getColor(comment.mAuthor);
					const Comment* replied = findReplied(*post, comment);
					const int indent = (nullptr != replied) ? 16 : 0;
					const int left = 48 + indent;
					if (indent != 0)
					{
						// A line down from what it's for
						canvas.fill(Recti(20, 0, 2, 13), rgb(0x506898));
						canvas.fill(Recti(20, 13, 10, 2), rgb(0x506898));
					}
					drawAvatar(canvas, comment.mAuthor, 16 + indent, 4, (comment.mTone == Tone::RUDE) ? 4 : (comment.mTone == Tone::FUNNY) ? 2 : 1, true);
					canvas.drawPanel(Recti(40 + indent, 1, 274 - indent, item.mHeight - 3), color, 10, 5, Canvas::ALL);
					int x = left;
					const auto writeOn = [&](const std::string& text, uint32 textColor)
					{
						write(canvas, tiny, x, 5, text, textColor);
						x += tiny.getWidth(text) + 4;
					};
					writeOn(network.getName(comment.mAuthor), mix(color, WHITE, 150));
					if (nullptr != replied)
					{
						writeOn("to", GRAY);
						writeOn(network.getName(replied->mAuthor), mix(getColor(replied->mAuthor), WHITE, 90));
					}
					writeOn(getAge(comment.mTime, now), GRAY);
					addHit(Action::PROFILE, 0, comment.mAuthor, Recti(8, 0, 34 + indent, item.mHeight));
					if (comment.mIsEaten)
					{
						write(canvas, small, left, 17, "(only a few crumbs are left)", GRAY);
						for (int k = 0; k < 9; ++k)
							canvas.fill(Recti(236 + (k * 37) % 62, item.mHeight - 9 - (k * 13) % 11, 2, 2), rgb((k & 1) ? 0xd8a860 : 0xf0d098));
						break;
					}
					if (comment.mAuthor != PLAYER && x < 226)
						write(canvas, tiny, x + 4, 5, "REPLY", rgb(0x58a0f0));
					const std::vector<std::string> lines = wrap(small, comment.mText, getCommentRoom(*post, comment));
					for (size_t k = 0; k < lines.size(); ++k)
						write(canvas, small, left, 17 + (int)k * LINE_HEIGHT, lines[k], WHITE);
					if (comment.mEmoji != NONE)
						drawArt(canvas, comment.mEmoji, getEmojiSize(comment.mEmoji), left + 4 + small.getWidth(lines.back()), (isBig(comment.mEmoji) ? 13 : 16) + ((int)lines.size() - 1) * LINE_HEIGHT);
					int likes = 0;
					for (uint32 bits = comment.mLikedBy; bits != 0; bits &= bits - 1)
						++likes;
					const bool isLiked = (comment.mLikedBy & 1) != 0;
					drawArt(canvas, flickbookart::THUMB_UP, 13, 279, 5, isLiked ? BLUE : GRAY);
					if (likes > 0)
						write(canvas, tiny, 296, 8, std::to_string(likes), isLiked ? BLUE : GRAY);
					if (comment.mAuthor != PLAYER)
					{
						addHit(Action::LIKE_COMMENT, item.mId, item.mIndex, Recti(268, 0, 48, 26));
						addHit(Action::REPLY, item.mId, item.mIndex, Recti(42 + indent, 0, 272 - indent, item.mHeight));
					}
					break;
				}

				case Kind::NOTE:
				{
					const std::vector<std::string> lines = wrap(tiny, item.mText, 280);
					for (size_t k = 0; k < lines.size(); ++k)
						write(canvas, tiny, 160, 4 + (int)k * 11, lines[k], GRAY, 2, 300);
					break;
				}

				case Kind::NOTICE:
				{
					if (item.mIndex >= (int)network.getNotices().size())
						break;
					const Notice& notice = network.getNotices()[(size_t)item.mIndex];
					const Post* post = network.findPost(notice.mPost);
					const Comment* comment = nullptr;
					for (size_t k = 0; nullptr != post && k < post->mComments.size() && notice.mComment != 0; ++k)
						comment = (getCommentKey(post->mComments[k]) == notice.mComment) ? &post->mComments[k] : comment;
					int others = 0;
					if (nullptr != post && (notice.mWhy == Notice::Why::LIKED || notice.mWhy == Notice::Why::DISLIKED))
					{
						for (uint32 rest = ((notice.mWhy == Notice::Why::LIKED) ? post->mLikedBy : post->mDislikedBy) & ~1u & ~(1u << std::min<int>(notice.mWho, 31)); rest != 0; rest &= rest - 1)
							++others;
					}
					static const char* const WHAT[2][(int)Notice::Why::_NUM] = { { "commented on your post", "replied to you", "likes your post", "doesn't like your post", "likes your comment", "wrote about you", "ate it!" },
																				 { "", "", "like your post", "don't like your post", "", "", "" } };
					const uint32 color = getColor(notice.mWho);
					canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, 37), color, notice.mIsNew ? 70 : 14, 7);
					drawAvatar(canvas, notice.mWho, 11, 4);
					const std::string name = network.getName(notice.mWho);
					write(canvas, small, TEXT_LEFT + 2, 4, name, mix(color, WHITE, 170));
					const std::string text = ((others > 0) ? ("and " + std::to_string(others) + ((others > 1) ? " others " : " other ")) : std::string()) + WHAT[(others > 0) ? 1 : 0][(int)notice.mWhy];
					write(canvas, tiny, TEXT_LEFT + small.getWidth(name) + 7, 7, text, WHITE);
					const std::string what = (nullptr == post) ? std::string("This post is gone.") : (nullptr != comment) ? comment->mText : post->mText;
					write(canvas, tiny, TEXT_LEFT + 2, 22, cut(tiny, "\"" + what + "\"", 246), GRAY);
					write(canvas, tiny, 308, 7, getAge(notice.mTime, now), GRAY, 3, 40);
					if (notice.mIsNew)
						canvas.drawDisc(303.0f, 26.0f, 4.0f, rgb(0xff3050));
					addHit(Action::OPEN_NOTICE, 0, item.mIndex, Recti(4, 0, 312, 37));
					break;
				}

				case Kind::THREAD:
				{
					const uint8 who = (uint8)item.mIndex;
					const Thread& thread = network.getThread(who);
					canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, 34), getColor(who), (thread.mUnread > 0) ? 60 : 14, 7);
					drawAvatar(canvas, who, 11, 3);
					write(canvas, small, TEXT_LEFT + 2, 4, network.getName(who), mix(getColor(who), WHITE, 170));
					const std::string last = thread.mIsTyping ? std::string("is typing...") : thread.mMessages.empty() ? std::string(getAccount(who).mBio) : ((thread.mMessages.back().mIsOwn ? "You: " : "") + thread.mMessages.back().mText);
					write(canvas, tiny, TEXT_LEFT + 2, 20, cut(tiny, last, 234), thread.mIsTyping ? rgb(0x80f0a0) : thread.mMessages.empty() ? rgb(0x7080a0) : GRAY);
					if (!thread.mMessages.empty())
						write(canvas, tiny, 308, 6, getAge(thread.mMessages.back().mTime, now), GRAY, 3, 40);
					if (thread.mUnread > 0)
					{
						canvas.drawDisc(299.0f, 24.0f, 7.0f, rgb(0xff3050));
						canvas.drawLabel(Recti(292, 18, 15, 13), std::to_string(thread.mUnread), WHITE);
					}
					addHit(Action::PROFILE, 0, who, Recti(4, 0, 38, 34));
					addHit(Action::CHAT, 0, who, Recti(42, 0, 274, 34));
					break;
				}

				case Kind::MESSAGE:
				{
					const Thread& thread = network.getThread((uint8)item.mIndex);
					if (item.mId >= thread.mMessages.size())
						break;
					const Message& message = thread.mMessages[item.mId];
					const std::vector<std::string> lines = wrap(small, message.mText, 200);
					int width = 0;
					for (const std::string& line : lines)
						width = std::max(width, small.getWidth(line));
					const int emojiWidth = (message.mEmoji != NONE) ? (getEmojiSize(message.mEmoji) + 5) : 0;
					width += 16 + emojiWidth;
					const int left = message.mIsOwn ? (314 - width) : 36;
					canvas.drawPanel(Recti(left, 0, width, item.mHeight - 4), message.mIsOwn ? BLUE : getColor((uint8)item.mIndex), message.mIsOwn ? 110 : 30, 6, message.mIsOwn ? (Canvas::TOP_LEFT | Canvas::TOP_RIGHT | Canvas::BOTTOM_LEFT) : (Canvas::TOP_LEFT | Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT));
					for (size_t k = 0; k < lines.size(); ++k)
						write(canvas, small, left + 8, 4 + (int)k * LINE_HEIGHT, lines[k], WHITE);
					if (message.mEmoji != NONE)
						drawArt(canvas, message.mEmoji, getEmojiSize(message.mEmoji), left + width - getEmojiSize(message.mEmoji) - 6, item.mHeight - 4 - getEmojiSize(message.mEmoji) - 3);
					if (!message.mIsOwn && (item.mId + 1 >= thread.mMessages.size() || thread.mMessages[item.mId + 1].mIsOwn))
					{
						drawAvatar(canvas, (uint8)item.mIndex, 10, item.mHeight - 4 - SMALL_AVATAR, 1, true);
						addHit(Action::PROFILE, 0, item.mIndex, Recti(4, 0, 30, item.mHeight));
					}
					break;
				}

				case Kind::QUICK:
				{
					// Something that fits. Or WRITE, for anything else
					const std::vector<std::string> replies = network.getQuickReplies((uint8)item.mIndex);
					if (item.mId >= replies.size())
						break;
					int top = 0;
					if (item.mId == 0)
					{
						write(canvas, tiny, 60, 2, "TAP AN ANSWER, or WRITE something else:", rgb(0xa0b0d0));
						top = 14;
					}
					const std::vector<std::string> lines = wrap(small, replies[item.mId], 220);
					canvas.drawPanel(Recti(60, top, 254, item.mHeight - top - 4), BLUE, 30, 6, Canvas::ALL);
					canvas.drawPanel(Recti(62, top + 2, 250, item.mHeight - top - 8), DARK, 40, 5, Canvas::ALL);
					canvas.drawDisc(74.0f, (float)(top + item.mHeight - 4) * 0.5f, 3.0f, mix(BLUE, WHITE, 120));
					for (size_t k = 0; k < lines.size(); ++k)
						write(canvas, small, 84, top + 5 + (int)k * LINE_HEIGHT, lines[k], WHITE);
					addHit(Action::QUICK, item.mId, (uint8)item.mIndex, Recti(60, top, 254, item.mHeight - top));
					break;
				}

				case Kind::TYPING:
					drawAvatar(canvas, (uint8)item.mIndex, 10, 0, 1, true);
					canvas.drawPanel(Recti(36, 0, 44, 20), getColor((uint8)item.mIndex), 30, 6, Canvas::ALL);
					for (int k = 0; k < 3; ++k)
						canvas.drawDisc(49.0f + (float)k * 9.0f, 10.0f, 2.6f, WHITE);
					break;

				case Kind::PROFILE:
				{
					const uint8 who = (uint8)item.mIndex;
					const Account& account = getAccount(who);
					const uint32 color = getColor(who);
					canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, 79), color, 40, 9);
					canvas.drawDisc(37.0f, 27.0f, 21.0f, mix(color, WHITE, 90));
					canvas.drawDisc(37.0f, 27.0f, 18.5f, DARK);
					drawAvatar(canvas, who, 23, 13);
					write(canvas, small, 66, 7, network.getName(who), WHITE);
					write(canvas, tiny, 66, 22, "@" + network.getHandle(who), mix(color, WHITE, 130));
					const std::vector<std::string> bio = wrap(tiny, (who == PLAYER) ? std::string("That's you! A real person. Probably.") : Network::isFriend(who) ? std::string("A real friend, writing from their own 3DS!") : std::string(account.mBio), 158);
					for (size_t k = 0; k < bio.size() && k < 3; ++k)
						write(canvas, tiny, 66, 35 + (int)k * 11, bio[k], rgb(0xd0d8e8));
					if (who == PLAYER)
					{
						const std::string values[3] = { getCount(network.getNumOwnPosts()), getCount(network.getFollowers()), getCount(network.getNumEaten()) };
						static const char* const NAMES[3] = { "POSTS", "FOLLOWERS", "EATEN" };
						for (int k = 0; k < 3; ++k)
						{
							canvas.drawLabel(Recti(232, 6 + k * 24, 80, 10), values[k], WHITE);
							write(canvas, tiny, 272, 16 + k * 24, NAMES[k], GRAY, 2, 80);
						}
						break;
					}
					if (Network::isFriend(who))
					{
						drawArt(canvas, (int)HEART, 24, 260, 26);
						break;
					}
					// How they like the player
					const int points = network.getFriendship(who);
					const int hearts = (points >= 8) ? 5 : (points >= 6) ? 4 : (points >= 4) ? 3 : (points >= 2) ? 2 : (points >= 1) ? 1 : 0;
					for (int k = 0; k < 5; ++k)
						drawArt(canvas, (points <= -3 && k == 0) ? (int)ANGRY : (int)HEART, 13, 238 + k * 15, 8, 0, (k < hearts || (points <= -3 && k == 0)) ? 256 : 50);
					write(canvas, tiny, 274, 24, network.getFriendshipText(who), GRAY, 2, 90);
					canvas.drawPanel(Recti(230, 40, 81, 30), BLUE, 90, 7);
					drawArt(canvas, flickbookart::ENVELOPE, 16, 236, 47, BLUE);
					canvas.drawLabel(Recti(254, 40, 52, 30), "MESSAGE", WHITE);
					addHit(Action::MESSAGE_THEM, 0, who, Recti(234, 36, 80, 40));
					break;
				}

				case Kind::TEMPLATE:
				{
					const std::vector<const Template*>& templates = getTemplates((flickbook::Kind)item.mId, mDraft.mGroup);
					if (item.mIndex >= (int)templates.size())
						break;
					std::vector<Run> runs;
					layout(templates[(size_t)item.mIndex]->mText, nullptr, 292, runs);
					canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, item.mHeight - 3), BLUE, 18, 6);
					paintRuns(runs, canvas, 14, 4, nullptr);
					addHit(Action::TEMPLATE, 0, item.mIndex, Recti(CARD_LEFT, 0, CARD_WIDTH, item.mHeight - 1));
					break;
				}

				case Kind::PREVIEW:
				{
					if (nullptr == mDraft.mTemplate)
						break;
					std::vector<Run> runs;
					const int lines = layout(mDraft.mTemplate->mText, &mDraft.mFill, 292, runs);
					canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, item.mHeight - 4), BLUE, 34, 8);
					paintRuns(runs, canvas, 14, 6, &card.mHits);
					bool hasBlanks = false;
					for (const Run& run : runs)
						hasBlanks = hasBlanks || (run.mBlank >= 0);
					write(canvas, tiny, 14, 9 + lines * 17, hasBlanks ? "Tap the colored words to change them" : "Nothing to fill in here", GRAY);
					break;
				}

				case Kind::EXTRAS:
				{
					if (item.mIndex >= 100)
					{
						// What kinds of sentences there are
						const int first = (mDraft.mFitting >= 0) ? 1 : 0;
						const int count = getNumShownGroups(mDraft.mKind) + first;
						const int width = CARD_WIDTH / count;
						for (int place = 0; place < count; ++place)
						{
							const int k = (place < first) ? mDraft.mFitting : (place - first);
							const Recti rect(CARD_LEFT + place * width, 0, width - 2, 20);
							canvas.drawPanel(rect, BLUE, (k == mDraft.mGroup) ? 200 : 20, 5);
							canvas.drawLabel(rect, getGroupName(mDraft.mKind, k), (k == mDraft.mGroup) ? WHITE : GRAY);
							addHit(Action::GROUP, 0, k, Recti(rect.x, 0, rect.width + 2, 22));
						}
						break;
					}
					const bool isPost = (item.mIndex == (int)flickbook::Kind::POST);
					const int slots = isPost ? 3 : 1;
					write(canvas, tiny, 8, 2, isPost ? "EMOJIS" : "EMOJI", GRAY);
					for (int k = 0; k < slots; ++k)
					{
						const Recti rect(8 + k * 32, 13, 30, 28);
						canvas.drawPanel(rect, rgb(0xffd040), 26, 5, Canvas::ALL);
						if (mDraft.mEmojis[k] != NONE)
							drawArt(canvas, mDraft.mEmojis[k], 20, rect.x + 5, rect.y + 4);
						else
							canvas.drawLabel(rect, "+", GRAY);
						addHit(Action::EMOJI_SLOT, 0, k, rect);
					}
					if (!isPost)
						break;
					write(canvas, tiny, 112, 2, "PICTURE", GRAY);
					const Recti pictureRect(112, 13, 106, 54);
					canvas.drawPanel(pictureRect, rgb(0x60e080), 26, 5, Canvas::ALL);
					if (mDraft.mPicture.mKind == Picture::Kind::NONE)
						drawArt(canvas, flickbookart::FRAME, 26, 152, 27, GRAY, 170);
					else
						paintPicture(mDraft.mPicture, canvas, (mDraft.mPicture.mKind == Picture::Kind::PLACE) ? Recti(pictureRect.x + 3, pictureRect.y + 7, 100, 40) : Recti(pictureRect.x + 10, pictureRect.y + 3, 86, 48));
					addHit(Action::PICTURE_SLOT, 0, 0, pictureRect);
					if (mDraft.mPicture.mKind != Picture::Kind::NONE)
					{
						write(canvas, tiny, 226, 2, "STICKER", GRAY);
						const Recti stickerRect(226, 13, 60, 54);
						canvas.drawPanel(stickerRect, rgb(0xff88d0), 26, 5, Canvas::ALL);
						if (mDraft.mPicture.mSticker == Picture::Sticker::NONE)
							canvas.drawLabel(stickerRect, "+", GRAY);
						else
							paintSticker(mDraft.mPicture.mSticker, mDraft.mPicture.mWhat, mDraft.mPicture.mMood, canvas, Recti(stickerRect.x + 5, stickerRect.y + 3, 50, 48));
						addHit(Action::STICKER_SLOT, 0, 0, stickerRect);
					}
					break;
				}

				case Kind::WORDS:
				{
					const Blank blank = (Blank)(item.mId / 16);
					const int columns = (int)(item.mId % 16);
					const std::vector<uint8_t> choices = network.getChoices(blank);
					const int width = CARD_WIDTH / columns;
					for (int k = 0; k < columns && item.mIndex * columns + k < (int)choices.size(); ++k)
					{
						const uint8 word = choices[(size_t)(item.mIndex * columns + k)];
						const Recti rect(CARD_LEFT + k * width, 0, width - 3, item.mHeight - 3);
						if (blank == Blank::WHO)
						{
							canvas.drawPanel(rect, getColor(word), 40, 6);
							drawAvatar(canvas, word, rect.x + (rect.width - AVATAR) / 2, 2);
							write(canvas, tiny, rect.x + rect.width / 2, 32, network.getName(word), WHITE, 2, rect.width);
						}
						else
						{
							canvas.drawPanel(rect, BLANK_COLORS[(int)blank], 36, 6);
							write(canvas, global::mOxyfontSmall, rect.x + rect.width / 2, 5, getWord(blank, word), WHITE, 2, rect.width);
						}
						addHit(Action::WORD, 0, word, Recti(rect.x, 0, width, item.mHeight));
					}
					break;
				}

				case Kind::EMOJIS:
					for (int k = 0; k < 6; ++k)
					{
						const int index = item.mIndex * 6 + k - 1;		// The first one is for none
						if (index >= NUM_FOR_ALL)
							break;
						const Recti rect(CARD_LEFT + 2 + k * 52, 0, 49, 35);
						canvas.drawPanel(rect, rgb(0xffd040), 26, 6);
						if (index < 0)
							canvas.drawLabel(rect, "NONE", GRAY);
						else
							drawArt(canvas, index, LARGE_EMOJI, rect.x + 12, 5);
						addHit(Action::EMOJI, 0, (index < 0) ? (int)NONE : index, Recti(rect.x, 0, 52, 38));
					}
					break;

				case Kind::PHOTOS:
					for (int k = 0; k < 3; ++k)
					{
						const int index = item.mIndex * 3 + k;
						if (index >= (int)mPhotoFiles.size())
							break;
						const Recti rect(CARD_LEFT + 2 + k * 104, 0, 100, 58);
						canvas.fill(rect, WHITE);
						// One at a time, reading them takes a moment
						bool isKnown = false;
						for (const std::pair<int, Bitmap>& other : mPhotos)
							isKnown = isKnown || (other.first == index);
						const bool isLater = (!isKnown && mHasLoaded);
						if (!isKnown)
							mHasLoaded = true;
						if (isLater)
							mIsUnfinished = true;
						const Bitmap* photo = isLater ? nullptr : getPhoto(index);
						const Recti inner(rect.x + 2, 2, 96, 54);
						if (nullptr == photo)
						{
							canvas.fill(inner, DARK);
							canvas.drawLabel(inner, isLater ? "..." : "?", GRAY);
						}
						else
						{
							for (int y = 0; y < inner.height; ++y)
							{
								for (int x = 0; x < inner.width; ++x)
									canvas.fill(Recti(inner.x + x, inner.y + y, 1, 1), photo->getPixel(x * photo->getWidth() / inner.width, y * photo->getHeight() / inner.height) | 0xff000000);
							}
						}
						addHit(Action::PHOTO, 0, index, rect);
					}
					break;

				case Kind::PLACES:
					for (int k = 0; k < 2; ++k)
					{
						const int index = item.mIndex * 2 + k - 1;
						if (index >= NUM_PLACE_PICTURES)
							break;
						const Recti rect(CARD_LEFT + 2 + k * 156, 0, 152, 44);
						canvas.fill(rect, WHITE);
						canvas.fill(Recti(rect.x + 2, 2, 148, 40), DARK);
						if (index < 0)
							canvas.drawLabel(rect, "NO PICTURE", GRAY);
						else if (const Bitmap* picture = getZonePicture(index))
						{
							for (int y = 0; y < 40; ++y)
							{
								for (int x = 0; x < 148; ++x)
									canvas.fill(Recti(rect.x + 2 + x, 2 + y, 1, 1), picture->getPixel(x * 2, y * 2) | 0xff000000);
							}
						}
						addHit(Action::PLACE, 0, index, rect);
					}
					break;

				case Kind::STICKERS:
				{
					const std::vector<int> stickers = getStickers();
					for (int k = 0; k < 5 && item.mIndex * 5 + k < (int)stickers.size(); ++k)
					{
						const int code = stickers[(size_t)(item.mIndex * 5 + k)];
						const Recti rect(CARD_LEFT + 1 + k * 62, 0, 59, 49);
						const Picture::Sticker sticker = (Picture::Sticker)(code >> 16);
						canvas.drawPanel(rect, rgb(0xff88d0), 26, 6);
						if (sticker == Picture::Sticker::NONE)
							canvas.drawLabel(rect, "NONE", GRAY);
						else
							paintSticker(sticker, code & 0xff, (code >> 8) & 0xff, canvas, Recti(rect.x + 4, 3, 51, 43));
						addHit(Action::STICKER, 0, code, Recti(rect.x, 0, 62, 52));
					}
					break;
				}
			}
		}

		void FlickbookApp::paintPost(const Post& post, Canvas& canvas, Card& card, int height)
		{
			const auto addHit = [&](Action action, uint32 id, int index, const Recti& rect)
			{
				Hit hit;
				hit.mAction = action;
				hit.mId = id;
				hit.mIndex = index;
				hit.mRect = rect;
				card.mHits.push_back(hit);
			};
			if (post.mIsEaten)
			{
				paintEaten(post, canvas, height);
				addHit(Action::OPEN_POST, post.mId, 0, Recti(CARD_LEFT, 0, CARD_WIDTH, height));
				return;
			}
			Network& network = get();
			Font& small = global::mOxyfontSmall;
			Font& tiny = global::mOxyfontTiny;
			const PostSize size = measure(post);
			const uint32 color = getColor(post.mAuthor);
			canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, height), color, (post.mAuthor == PLAYER) ? 46 : Network::isFriend(post.mAuthor) ? 40 : 16, 8);
			const int mood = (post.mIntent == Intent::SHADE || post.mIntent == Intent::YUCK) ? 4 : (post.mIntent == Intent::COMPLAIN || post.mIntent == Intent::LOST) ? 3 : (post.mIntent == Intent::CHALLENGE || post.mIntent == Intent::INVITE) ? 5 : 1;
			drawAvatar(canvas, post.mAuthor, 11, 6, mood);
			const std::string name = network.getName(post.mAuthor);
			write(canvas, small, TEXT_LEFT, 5, name, mix(color, WHITE, 170));
			write(canvas, tiny, TEXT_LEFT + small.getWidth(name) + 6, 8, "@" + network.getHandle(post.mAuthor), Network::isFriend(post.mAuthor) ? mix(color, WHITE, 60) : rgb(0x8090b0));
			write(canvas, tiny, 308, 8, getAge(post.mTime, getTime()), GRAY, 3, 40);

			for (size_t k = 0; k < size.mLines.size(); ++k)
				write(canvas, small, TEXT_LEFT, 20 + (int)k * LINE_HEIGHT, size.mLines[k], WHITE);
			int x = TEXT_LEFT + size.mEmojiX;
			for (const uint8 emoji : post.mEmojis)
			{
				if (emoji == NONE)
					continue;
				drawArt(canvas, emoji, getEmojiSize(emoji), x, size.mEmojiY - 1);
				x += getEmojiSize(emoji) + 2;
			}
			if (post.mPicture.mKind != Picture::Kind::NONE)
			{
				const Vec2i pictureSize = getPictureSize(post.mPicture);
				const Recti rect(TEXT_LEFT, size.mPictureY, pictureSize.x, pictureSize.y);
				canvas.fill(Recti(rect.x - 1, rect.y - 1, rect.width + 2, rect.height + 2), mix(DARK, color, 150));
				paintPicture(post.mPicture, canvas, rect);
			}

			const int y = size.mButtonsY;
			const bool isLiked = (post.mLikedBy & 1) != 0;
			const bool isDisliked = (post.mDislikedBy & 1) != 0;
			drawArt(canvas, flickbookart::THUMB_UP, 15, TEXT_LEFT, y, isLiked ? BLUE : GRAY);
			write(canvas, tiny, TEXT_LEFT + 19, y + 4, getCount(post.countLikes()), isLiked ? BLUE : GRAY);
			drawArt(canvas, flickbookart::THUMB_DOWN, 15, TEXT_LEFT + 76, y + 1, isDisliked ? RED : GRAY);
			write(canvas, tiny, TEXT_LEFT + 95, y + 4, getCount(post.countDislikes()), isDisliked ? RED : GRAY);
			drawArt(canvas, flickbookart::BUBBLE, 15, TEXT_LEFT + 152, y + 1, GRAY);
			write(canvas, tiny, TEXT_LEFT + 171, y + 4, std::to_string(post.mComments.size()), GRAY);
			addHit(Action::LIKE, post.mId, 0, Recti(TEXT_LEFT - 8, y - 4, 76, 25));
			addHit(Action::DISLIKE, post.mId, 0, Recti(TEXT_LEFT + 68, y - 4, 76, 25));
			addHit(Action::PROFILE, 0, post.mAuthor, Recti(CARD_LEFT, 0, TEXT_LEFT - CARD_LEFT - 2, 40));
			addHit(Action::OPEN_POST, post.mId, 0, Recti(CARD_LEFT, 0, CARD_WIDTH, height));
		}

		void FlickbookApp::paintEaten(const Post& post, Canvas& canvas, int height)
		{
			// What he left of it
			canvas.drawPanel(Recti(CARD_LEFT, 0, CARD_WIDTH, height), rgb(0x9058b8), 14, 8);
			const auto bite = [&](int cx, int cy, int radius)
			{
				for (int y = std::max(cy - radius, 0); y <= std::min(cy + radius, height); ++y)
				{
					for (int x = std::max(cx - radius, 0); x <= std::min(cx + radius, (int)Canvas::WIDTH - 1); ++x)
					{
						// With the marks of his teeth
						const float dx = (float)(x - cx);
						const float dy = (float)(y - cy);
						const float edge = (float)radius - 2.0f + 2.0f * std::abs(std::sin(std::atan2(dy, dx) * 5.0f));
						const float distance = std::sqrt(dx * dx + dy * dy);
						if (distance < edge)
							canvas.access(x, y) = 0;
						else if (distance < edge + 1.3f && canvas.access(x, y) != 0)
							canvas.access(x, y) = rgb(0xc890e8);
					}
				}
			};
			bite(316, 14, 22);
			bite(300, 48, 24);
			bite(262, 0, 17);
			bite(8, 58, 18);
			bite(250, 60, 14);
			for (int k = 0; k < 12; ++k)
				canvas.fill(Recti(256 + (k * 29) % 56, 12 + (k * 17) % 42, 2, 2), rgb((k & 1) ? 0xd8a860 : 0xf0d098));
			drawAvatar(canvas, WAWARIO, 14, 8, 1);
			write(canvas, global::mOxyfontSmall, 48, 9, get().getName(post.mAuthor) + "'s post was eaten.", WHITE);
			write(canvas, global::mOxyfontTiny, 48, 26, "\"" + std::string(getReview(post.mReview)) + "\"", rgb(0xe0b8ff));
		}

		void FlickbookApp::paintPicture(const Picture& picture, Canvas& canvas, const Recti& rect)
		{
			canvas.fill(rect, DARK);
			if (picture.mKind == Picture::Kind::PLACE)
			{
				const Bitmap* source = getZonePicture(picture.mPlace);
				if (nullptr != source)
				{
					// In its own size, or half of it for a small preview
					const int step = (rect.height >= 80) ? 1 : 2;
					const int room = std::max(source->getWidth() - rect.width * step, 0);
					const int left = room * picture.mView / 255;
					for (int y = 0; y < rect.height && y * step < source->getHeight(); ++y)
					{
						for (int x = 0; x < rect.width && left + x * step < source->getWidth(); ++x)
							canvas.access(rect.x + x, rect.y + y) = source->getPixel(left + x * step, y * step) | 0xff000000;
					}
				}
			}
			else if (picture.mKind == Picture::Kind::PHOTO)
			{
				const Bitmap* source = loadPhoto(picture.mPhoto);
				if (nullptr != source)
				{
					for (int y = 0; y < rect.height; ++y)
					{
						for (int x = 0; x < rect.width; ++x)
							canvas.access(rect.x + x, rect.y + y) = source->getPixel(x * source->getWidth() / rect.width, y * source->getHeight() / rect.height) | 0xff000000;
					}
				}
			}
			if (picture.mKind == Picture::Kind::PLACE && picture.mLight != Picture::Light::DAY)
				paintLight(picture, canvas, rect);
			if (picture.mSticker != Picture::Sticker::NONE)
			{
				const int size = std::min(rect.height - 4, 64);
				canvas.setClip(rect);
				paintSticker(picture.mSticker, picture.mWhat, picture.mMood, canvas, Recti((picture.mView & 1) ? (rect.x + 8) : (rect.x + rect.width - size - 8), rect.y + rect.height - size - 1, size, size));
				if (picture.mFriend < NUM_WHO)
					paintSticker(Picture::Sticker::FACE, picture.mFriend, 1 + picture.mView % 2, canvas, Recti((picture.mView & 1) ? (rect.x + 16 + size) : (rect.x + rect.width - size * 2 - 16), rect.y + rect.height - size - 1, size, size));
				canvas.resetClip();
			}
		}

		void FlickbookApp::paintLight(const Picture& picture, Canvas& canvas, const Recti& rect)
		{
			// By night, in the evening or in bad weather
			const Picture::Light light = picture.mLight;
			const bool isNight = (light == Picture::Light::NIGHT || light == Picture::Light::MOON);
			for (int y = 0; y < rect.height; ++y)
			{
				// Out of 256: red, green and blue, and what's added
				const int down = y * 256 / rect.height;
				int factors[3] = { 90, 105, 190 };
				int added[3] = { 0, 4, 24 };
				if (light == Picture::Light::SUNSET)
				{
					factors[0] = 235;  factors[1] = 130 + down / 5;  factors[2] = 110;
					added[0] = 20 + down / 7;  added[1] = down / 6;  added[2] = 40 - down / 8;
				}
				else if (light == Picture::Light::RAIN)
				{
					factors[0] = 130;  factors[1] = 145;  factors[2] = 175;
					added[0] = 10;  added[1] = 14;  added[2] = 24;
				}
				else if (light == Picture::Light::SNOW)
				{
					factors[0] = 185;  factors[1] = 200;  factors[2] = 215;
					added[0] = 36;  added[1] = 40;  added[2] = 48;
				}
				for (int x = 0; x < rect.width; ++x)
				{
					uint32& pixel = canvas.access(rect.x + x, rect.y + y);
					uint32 result = 0xff000000;
					for (int k = 0; k < 3; ++k)
						result |= (uint32)std::min((int)((pixel >> (k * 8)) & 0xff) * factors[k] / 256 + added[k], 255) << (k * 8);
					pixel = result;
				}
			}

			uint32 random = 0x1234567 + (uint32)picture.mView * 977 + picture.mPlace;
			const auto next = [&](int limit)
			{
				random = random * 1664525 + 1013904223;
				return (int)((random >> 12) % (uint32)limit);
			};
			const int size = std::max(rect.height / 40, 1);
			canvas.setClip(rect);
			if (light == Picture::Light::MOON)
			{
				const float x = (float)(rect.x + ((picture.mView & 1) ? rect.width * 4 / 5 : rect.width / 5));
				const float y = (float)(rect.y + rect.height / 4);
				const float radius = (float)rect.height * 0.14f;
				canvas.drawDisc(x, y, radius + 3.0f, rgb(0x40508c));
				canvas.drawDisc(x, y, radius, rgb(0xfff4c8));
				canvas.drawDisc(x - radius * 0.3f, y - radius * 0.2f, radius * 0.22f, rgb(0xe0d0a0));
				canvas.drawDisc(x + radius * 0.35f, y + radius * 0.3f, radius * 0.16f, rgb(0xe0d0a0));
			}
			const int area = rect.width * rect.height;
			if (isNight)
			{
				for (int k = area / 500; k > 0; --k)
					canvas.fill(Recti(rect.x + next(rect.width), rect.y + next(rect.height / 2), 1 + (next(5) == 0 ? 1 : 0), 1), (next(3) == 0) ? rgb(0xffffb0) : rgb(0xc0d0ff));
			}
			else if (light == Picture::Light::RAIN)
			{
				for (int k = area / 160; k > 0; --k)
				{
					const int x = rect.x + next(rect.width);
					const int y = rect.y + next(rect.height);
					for (int n = 0; n < 4 * size; ++n)
						canvas.fill(Recti(x - n / 2, y + n, 1, 1), rgb(0xa8c4ec));
				}
			}
			else if (light == Picture::Light::SNOW)
			{
				for (int k = area / 130; k > 0; --k)
				{
					const int flake = 1 + ((next(3) == 0) ? size : 0);
					canvas.fill(Recti(rect.x + next(rect.width), rect.y + next(rect.height), flake, flake), WHITE);
				}
			}
			canvas.resetClip();
		}

		void FlickbookApp::paintSticker(Picture::Sticker sticker, int what, int mood, Canvas& canvas, const Recti& rect)
		{
			const int centerX = rect.x + rect.width / 2;
			const int bottom = rect.y + rect.height;
			switch (sticker)
			{
				case Picture::Sticker::FACE:
				{
					Bitmap sprite;
					if (getSprite((uint8)what, sprite))
					{
						const int scale = (sprite.getHeight() * 3 / 2 <= rect.height) ? 3 : (sprite.getHeight() <= rect.height + 2) ? 2 : 1;
						const int width = sprite.getWidth() * scale / 2;
						const int height = sprite.getHeight() * scale / 2;
						drawSprite(canvas, sprite, centerX - width / 2, bottom - height, false, 0, scale);
						if (mood != 1)
						{
							static const int MOODS[6] = { SMILE, SMILE, LAUGH, CRY, ANGRY, COOL };
							drawArt(canvas, MOODS[clamp(mood, 0, 5)], 16, std::min(centerX + width / 2 - 6, rect.x + rect.width - 10), std::max(bottom - height - 4, rect.y - 2));
						}
						break;
					}
					const int size = std::min(rect.width, rect.height);
					std::vector<uint32> pixels((size_t)(size * size), 0);
					if (what == PLAYER)
						extrachars::paintFace(pixels.data(), size, mCharacters, mLook, (uint8)mood);
					else if (Network::isFriend((uint8)what))
						extrachars::paintFace(pixels.data(), size, get().getPerson((uint8)what).mCharacters, Look(), (uint8)mood);
					else if (what == CLAUDE)
						flickbookart::paint(reinterpret_cast<uint32_t*>(pixels.data()), size, SPARK);
					else
						emotes::paint(reinterpret_cast<uint32_t*>(pixels.data()), size, getFace((uint8)what), (uint8)mood);
					canvas.drawPicture(pixels.data(), size, centerX - size / 2, bottom - size);
					break;
				}
				case Picture::Sticker::ITEM:
				{
					Bitmap bitmap;
					bitmap.create(ITEM_SIZE, ITEM_SIZE, 0);
					paintItem(reinterpret_cast<uint32_t*>(bitmap.getData()), std::min(what, getNumItems() - 1));
					const int size = (rect.height >= 60) ? 4 : (rect.height >= ITEM_SIZE + 12) ? 3 : 2;
					drawSprite(canvas, bitmap, centerX - ITEM_SIZE * size / 4, std::max(bottom - ITEM_SIZE * size / 2, rect.y - 2), false, 0, size);
					break;
				}
				case Picture::Sticker::BADNIK:
				{
					BadnikPicture badnik;
					badnik.set(what);
					badnik.prepare();
					badnik.draw(canvas, centerX, rect.y + rect.height / 2, rect.width, rect.height, 0);
					break;
				}
				case Picture::Sticker::ROBOTNIK:
				{
					const SpriteFrame* frame = getRobotnik((Mood)std::min(mood, (int)Mood::_NUM - 1));
					if (nullptr != frame && !frame->mBitmap.empty())
					{
						const int size = (frame->mBitmap.getHeight() > rect.height || frame->mBitmap.getWidth() > rect.width + 10) ? 1 : 2;
						drawSprite(canvas, frame->mBitmap, centerX - frame->mBitmap.getWidth() * size / 4, bottom - frame->mBitmap.getHeight() * size / 2, false, 0, size);
					}
					break;
				}
				case Picture::Sticker::WAWARIO:
				{
					static const spygame::props::Prop POSES[4] = { spygame::props::WAWARIO_LAUGH0, spygame::props::WAWARIO_FLEX, spygame::props::WAWARIO_BUTT0, spygame::props::WAWARIO_POINT };
					const spygame::props::Prop pose = POSES[mood & 3];
					const Vec2i size = spygame::props::getSize(pose);
					Bitmap bitmap;
					bitmap.create(size.x, size.y);
					bitmap.clear(0);
					const Vec2i origin = spygame::props::getOrigin(pose);
					spygame::props::paint(bitmap, origin.x, origin.y, pose);
					drawSprite(canvas, bitmap, centerX - size.x / 2, std::max(bottom - size.y, rect.y), false, 0, 2);
					break;
				}
				default:
					break;
			}
		}


		// ----- Pictures -----

		const Bitmap* FlickbookApp::getZonePicture(int index)
		{
			if (mZonePicture.first != index)
			{
				// In the order of the files: two acts with two views each. Hidden Palace, Sky Sanctuary and the Doomsday Zone have just one act
				const int zone = getPlaceOfPicture(index);
				static const int FIRST[14] = { 0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 42, 44, 48 };
				const int part = index - FIRST[zone];
				const String name(0, "data/sprites/zone_preview/zone%02d_act%d%c.bmp", zone + 1, part / 2 + 1, (part & 1) ? 'b' : 'a');
				mZonePicture.first = index;
				if (!FileHelper::loadBitmap(mZonePicture.second, *name.toWString(), false))
					mZonePicture.second = Bitmap();
			}
			return mZonePicture.second.empty() ? nullptr : &mZonePicture.second;
		}

		void FlickbookApp::findPhotos()
		{
			mPhotoFiles.clear();
			mPhotos.clear();
			DIR* directory = opendir(screenshot::FOLDER);
			if (nullptr != directory)
			{
				const std::string both = screenshot::BOTH_SCREENS;
				while (const dirent* entry = readdir(directory))
				{
					const std::string name = entry->d_name;
					if (name.length() > 4 && name.compare(name.length() - 4, 4, ".png") == 0 && (name.length() < both.length() || name.compare(name.length() - both.length(), both.length(), both) != 0))
						mPhotoFiles.push_back(name);
				}
				closedir(directory);
			}
			// The date is in the name, so the newest are at the end. Of one minute, the ones with a number come later
			std::sort(mPhotoFiles.begin(), mPhotoFiles.end(), [](const std::string& a, const std::string& b)
			{
				const std::string first = a.substr(0, a.length() - 4);
				const std::string second = b.substr(0, b.length() - 4);
				return first > second;
			});
			if (mPhotoFiles.size() > MAX_PHOTOS)
				mPhotoFiles.resize(MAX_PHOTOS);
			mNeedsItems = true;
		}

		const Bitmap* FlickbookApp::getPhoto(int index)
		{
			for (const std::pair<int, Bitmap>& photo : mPhotos)
			{
				if (photo.first == index)
					return photo.second.empty() ? nullptr : &photo.second;
			}
			mPhotos.emplace_back(index, Bitmap());
			Bitmap& small = mPhotos.back().second;
			Bitmap large;
			const std::string path = screenshot::FOLDER + mPhotoFiles[(size_t)index];
			if (!FileHelper::loadBitmap(large, std::wstring(path.begin(), path.end()), false) || large.getWidth() < 64 || large.getHeight() < 64)
				return nullptr;
			// Without the black bars at the sides, if there are some
			const int width = std::min(large.getWidth(), large.getHeight() * 25 / 14);
			const int left = (large.getWidth() - width) / 2;
			small.create(PHOTO_WIDTH, 112);
			for (int y = 0; y < 112; ++y)
			{
				for (int x = 0; x < PHOTO_WIDTH; ++x)
				{
					// The average of four, that's good for half the size
					uint32 sums[3] = { 0, 0, 0 };
					for (int k = 0; k < 4; ++k)
					{
						const uint32 pixel = large.getPixel(left + (x * 2 + (k & 1)) * width / (PHOTO_WIDTH * 2), (y * 2 + (k >> 1)) * large.getHeight() / 224);
						for (int c = 0; c < 3; ++c)
							sums[c] += (pixel >> (c * 8)) & 0xff;
					}
					small.setPixel(x, y, 0xff000000 | ((sums[2] / 4) << 16) | ((sums[1] / 4) << 8) | (sums[0] / 4));
				}
			}
			return &small;
		}

		bool FlickbookApp::savePhoto(int index, uint32 number)
		{
			const Bitmap* photo = getPhoto(index);
			if (nullptr == photo)
				return false;
			std::vector<uint8_t> data;
			data.reserve((size_t)(4 + photo->getWidth() * photo->getHeight() * 2));
			data.push_back((uint8_t)photo->getWidth());
			data.push_back((uint8_t)photo->getHeight());
			data.push_back((uint8_t)number);
			data.push_back((uint8_t)(number >> 8));
			for (int y = 0; y < photo->getHeight(); ++y)
			{
				for (int x = 0; x < photo->getWidth(); ++x)
				{
					const uint32 pixel = photo->getPixel(x, y);
					const uint32 packed = ((pixel & 0xf8) << 8) | ((pixel >> 5) & 0x7e0) | ((pixel >> 19) & 0x1f);
					data.push_back((uint8_t)packed);
					data.push_back((uint8_t)(packed >> 8));
				}
			}
			filewriter::writeFile(getPhotoPath(number), std::move(data));
			mLoadedPhoto.first = number;
			mLoadedPhoto.second = *photo;
			return true;
		}

		const Bitmap* FlickbookApp::loadPhoto(uint32 number)
		{
			if (mLoadedPhoto.first != number || mLoadedPhoto.second.empty())
			{
				mLoadedPhoto = std::make_pair(number, Bitmap());
				std::vector<uint8> data;
				FILE* file = fopen(getPhotoPath(number).c_str(), "rb");
				if (nullptr != file)
				{
					data.resize(4 + PHOTO_WIDTH * 112 * 2);
					data.resize(fread(data.data(), 1, data.size(), file));
					fclose(file);
				}
				if (data.size() == (size_t)(4 + PHOTO_WIDTH * 112 * 2) && data[0] == PHOTO_WIDTH && data[1] == 112 && data[2] == (uint8)number && data[3] == (uint8)(number >> 8))
				{
					mLoadedPhoto.second.create(PHOTO_WIDTH, 112);
					for (int k = 0; k < PHOTO_WIDTH * 112; ++k)
					{
						const uint32 packed = (uint32)data[(size_t)(4 + k * 2)] | ((uint32)data[(size_t)(5 + k * 2)] << 8);
						const uint32 r = packed >> 11;
						const uint32 g = (packed >> 5) & 63;
						const uint32 b = packed & 31;
						mLoadedPhoto.second.setPixel(k % PHOTO_WIDTH, k / PHOTO_WIDTH, 0xff000000 | (((b << 3) | (b >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((r << 3) | (r >> 2)));
					}
				}
			}
			return mLoadedPhoto.second.empty() ? nullptr : &mLoadedPhoto.second;
		}


		// ----- Wawario -----

		bool FlickbookApp::canShowMeal()
		{
			const Meal& meal = get().getMeal();
			const Screen screen = here().mScreen;
			if (screen != Screen::FEED && screen != Screen::POST && screen != Screen::PROFILE)
				return false;
			for (const Item& item : mItems)
			{
				if (item.mId != meal.mPost || !((meal.mComment < 0) ? (item.mKind == Kind::POST) : (item.mKind == Kind::COMMENT && item.mIndex == meal.mComment)))
					continue;
				// Into the middle, if it's not there already
				const float top = (float)item.mY - here().mScroll;
				if (top < 10.0f || top + (float)item.mHeight > (float)VIEW_RECT.height - 10.0f)
					here().mScroll = clamp((float)(item.mY + item.mHeight / 2 - VIEW_RECT.height / 2), 0.0f, (float)getRoom());
				mSpeed = 0.0f;
				mIsDirty = true;
				return true;
			}
			// A comment is only on its own page
			if (meal.mComment >= 0 && screen == Screen::FEED && nullptr != get().findPost(meal.mPost))
			{
				go(Screen::POST, meal.mPost);
				makeItems();
			}
			return false;
		}

		void FlickbookApp::stepMeal()
		{
			using namespace spygame::props;
			const int BITES = 6;
			const int BITE_TICKS = 7;
			const int tick = mMealTick++;
			Prop pose = WAWARIO_LAUGH0;
			const int arrived = 13;
			const int full = arrived + BITES * BITE_TICKS;
			if (tick == 0)
				gearsounds::play(Sound::BUZZ);
			if (tick < arrived)
			{
				static const Prop RUN[4] = { WAWARIO_RUN0, WAWARIO_RUN1, WAWARIO_RUN2, WAWARIO_RUN1 };
				pose = RUN[(tick / 2) % 4];
				mEaterX = 360.0f - (float)tick * 7.0f;
			}
			else if (tick < full)
			{
				const int phase = (tick - arrived) % BITE_TICKS;
				mEaterX -= (phase < 3) ? 11.0f : 0.0f;
				pose = (phase < 3) ? WAWARIO_INHALE : (phase < 5) ? WAWARIO_GRAB1 : WAWARIO_GRAB0;
				if (phase == 3)
				{
					++mBites;
					gearsounds::play((mBites & 1) ? Sound::KICK : Sound::SQUEAK);
					for (int k = 0; k < 10; ++k)
					{
						Crumb crumb;
						crumb.mX = mEaterX - 20.0f + (float)(rand() % 24);
						crumb.mY = (float)(rand() % 30) - 34.0f;
						crumb.mSpeedX = (float)(rand() % 100) * 0.08f - 4.0f;
						crumb.mSpeedY = -(float)(rand() % 100) * 0.05f - 1.5f;
						crumb.mColor = (k % 3 == 0) ? WHITE : (k % 3 == 1) ? rgb(0xf0d098) : rgb(0xd8a860);
						mCrumbs.push_back(crumb);
					}
				}
			}
			else if (tick < full + 16)
			{
				if (tick == full + 5)
					gearsounds::play(Sound::PRANK);
				pose = (tick < full + 5) ? WAWARIO_BURP0 : WAWARIO_BURP1;
			}
			else if (tick < full + 34)
				pose = ((tick / 2) & 1) ? WAWARIO_LAUGH1 : WAWARIO_LAUGH0;
			else
			{
				if (tick == full + 34)
				{
					get().eat(getTime());
					mSeenChange = get().getChange() - 1;
					mNeedsItems = true;
				}
				static const Prop RUN[4] = { WAWARIO_RUN0, WAWARIO_RUN1, WAWARIO_RUN2, WAWARIO_RUN1 };
				pose = RUN[(tick / 2) % 4];
				mEaterX -= 12.0f;
				if (mEaterX < -50.0f)
				{
					mMealTick = -1;
					mCrumbs.clear();
				}
			}
			for (Crumb& crumb : mCrumbs)
			{
				crumb.mX += crumb.mSpeedX;
				crumb.mY += crumb.mSpeedY;
				crumb.mSpeedY += 0.7f;
			}
			mCrumbs.erase(std::remove_if(mCrumbs.begin(), mCrumbs.end(), [](const Crumb& crumb)  { return crumb.mY > 90.0f; }), mCrumbs.end());
			pose = mSmoother.update(pose);
			if (pose != mEaterPose)
			{
				mEaterPose = pose;
				const Vec2i size = getSize(pose);
				const Vec2i origin = getOrigin(pose);
				mEater.create(size.x, size.y);
				mEater.clear(0);
				spygame::props::paint(mEater, origin.x, origin.y, pose);
			}
		}

		void FlickbookApp::drawMeal(Canvas& canvas)
		{
			const Meal meal = get().getMeal();
			// Where it is, or was
			Recti target(0, VIEW_RECT.y + 60, 320, 60);
			for (const Item& item : mItems)
			{
				if (item.mId == meal.mPost && ((meal.mComment < 0) ? (item.mKind == Kind::POST) : (item.mKind == Kind::COMMENT && item.mIndex == meal.mComment)))
					target = Recti(0, VIEW_RECT.y + item.mY - (int)here().mScroll, 320, item.mHeight);
			}
			static Recti lastTarget;
			if (meal.mPost != 0)
				lastTarget = target;
			else
				target = lastTarget;

			// What's gone already: from the right on, up to his mouth
			if (meal.mPost != 0 && mBites > 0)
			{
				for (int row = 0; row < target.height; ++row)
				{
					const int y = target.y + row;
					if (y < VIEW_RECT.y || y >= VIEW_RECT.y + VIEW_RECT.height)
						continue;
					const float wave = std::abs(std::sin((float)(row + mBites * 5) * 0.16f)) * 13.0f + std::abs(std::sin((float)(row + mBites) * 0.75f)) * 3.0f;
					const int left = (mBites >= 6) ? 0 : std::max((int)(280.0f - (float)mBites * 33.0f + wave), 0);
					canvas.drawBackground(Recti(left, y, 320 - left, 1));
				}
			}
			const int ground = clamp(target.y + target.height / 2 + 50, VIEW_RECT.y + 106, VIEW_RECT.y + VIEW_RECT.height - 2);
			canvas.setClip(VIEW_RECT);
			for (const Crumb& crumb : mCrumbs)
				canvas.fill(Recti((int)crumb.mX, ground + (int)crumb.mY, 3, 3), crumb.mColor);
			if (!mEater.empty())
			{
				const Vec2i origin = spygame::props::getOrigin(mEaterPose);
				// He looks to the right in his pictures
				drawSprite(canvas, mEater, (int)mEaterX - (mEater.getWidth() - origin.x), ground - origin.y, true, 0, 2);
			}
			canvas.resetClip();
			const int full = 13 + 6 * 7;
			const char* words = (mMealTick < 13) ? "WA!" : (mMealTick < full) ? ((mBites & 1) ? "CHOMP!" : "CRUNCH!") : (mMealTick < full + 6) ? "..." : (mMealTick < full + 17) ? "BUUURP!" : (mMealTick < full + 36) ? "WA HA HA!" : "";
			if (words[0] != 0 && mEaterX < 270.0f + 16.0f)
			{
				const int width = global::mOxyfontSmall.getWidth(words) + 14;
				const Recti rect(clamp((int)mEaterX + 34, 4, 316 - width), std::max(ground - 92, VIEW_RECT.y + 1), width, 18);
				canvas.drawPanel(rect, rgb(0xffd838), 120, 5, Canvas::ALL);
				write(canvas, global::mOxyfontSmall, rect.x + 7, rect.y + 3, words, WHITE);
			}
		}


		// ----- All of it -----

		void FlickbookApp::drawBottom(Canvas& canvas)
		{
			mBottomHits.clear();
			canvas.drawBackground(Recti(0, VIEW_RECT.y + VIEW_RECT.height, 246, 240 - VIEW_RECT.y - VIEW_RECT.height));
			const auto addHit = [&](Action action, const Recti& rect)
			{
				Hit hit;
				hit.mAction = action;
				hit.mRect = rect;
				mBottomHits.push_back(hit);
				return (mPressed.mAction == action);
			};
			const Screen screen = here().mScreen;
			if (screen == Screen::EDIT)
			{
				const bool dice = addHit(Action::DICE, DICE_RECT);
				canvas.drawPanel(DICE_RECT, rgb(0xffc040), dice ? 256 : 60, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
				drawArt(canvas, flickbookart::DICE, 18, DICE_RECT.x + 6, DICE_RECT.y + 6);
				canvas.drawLabel(Recti(DICE_RECT.x + 27, DICE_RECT.y, 44, 30), "RANDOM", WHITE);
				const bool sends = addHit(Action::SEND, SEND_RECT);
				canvas.drawPanel(SEND_RECT, rgb(0x40e080), sends ? 256 : 110, 9, Canvas::ALL);
				canvas.drawLabel(SEND_RECT, (mDraft.mKind == flickbook::Kind::POST) ? "POST IT!" : (mDraft.mReplyTo != 0) ? "REPLY!" : (mDraft.mKind == flickbook::Kind::COMMENT) ? "COMMENT!" : "SEND!", WHITE);
				return;
			}
			static const char* const NAMES[5] = { "FEED", "NEWS", "CHAT", "ME", "WRITE" };
			static const int SIGNS[5] = { flickbookart::FEED, flickbookart::BELL, flickbookart::ENVELOPE, flickbookart::PERSON, flickbookart::PEN };
			const uint32 colors[5] = { BLUE, rgb(0xff7078), rgb(0x60e080), rgb(0xffc040), rgb(0xff88d0) };
			const Action actions[5] = { Action::FEED, Action::NOTICES, Action::INBOX, Action::ME, Action::WRITE };
			const int numbers[5] = { 0, (screen == Screen::NOTICES) ? 0 : get().countNotices(), get().countUnread(), 0, 0 };
			for (int k = 0; k < 5; ++k)
			{
				const Recti rect = getBarRect(k);
				const bool isPressed = addHit(actions[k], Recti(rect.x - 1, rect.y - 1, 48, 35));
				const bool isHere = (k == 0 && screen == Screen::FEED) || (k == 1 && screen == Screen::NOTICES) || (k == 2 && (screen == Screen::INBOX || screen == Screen::CHAT)) ||
									(k == 3 && screen == Screen::PROFILE && here().mWho == PLAYER) || (k == 4 && screen == Screen::TEMPLATES);
				canvas.drawPanel(rect, colors[k], isPressed ? 256 : isHere ? 130 : 30, 7);
				drawArt(canvas, SIGNS[k], 16, rect.x + 15, rect.y + 2, colors[k]);
				canvas.drawLabel(Recti(rect.x, rect.y + 18, rect.width, 13), NAMES[k], WHITE);
				if (numbers[k] > 0)
				{
					canvas.drawDisc((float)(rect.x + 33), (float)rect.y + 7.0f, 7.0f, rgb(0xff3050));
					canvas.drawLabel(Recti(rect.x + 26, rect.y + 1, 15, 13), std::to_string(std::min(numbers[k], 9)), WHITE);
				}
			}
		}

		void FlickbookApp::drawToast(Canvas& canvas)
		{
			if (mToastUntil <= 0.0f || mToast.empty())
				return;
			const int width = std::min(global::mOxyfontSmall.getWidth(mToast) + 20, 316);
			const Recti rect(160 - width / 2, VIEW_RECT.y + VIEW_RECT.height - 25, width, 21);
			canvas.drawPanel(rect, rgb(0x40e080), 120, 6, Canvas::ALL);
			write(canvas, global::mOxyfontSmall, 160, rect.y + 4, mToast, WHITE, 2, 316);
		}

		bool FlickbookApp::draw(Canvas& canvas, bool everything, Recti& outArea)
		{
			if (!everything && !mIsDirty)
				return false;
			mIsDirty = false;
			mHasLoaded = false;
			if (mNeedsItems)
				makeItems();
			canvas.drawBackground(VIEW_RECT);
			const int scroll = (int)here().mScroll;
			for (const Item& item : mItems)
			{
				const int top = VIEW_RECT.y + item.mY - scroll;
				if (top >= VIEW_RECT.y + VIEW_RECT.height)
					break;
				if (top + item.mHeight <= VIEW_RECT.y)
					continue;
				const Card& card = getCard(item);
				for (int row = std::max(VIEW_RECT.y - top, 0); row < card.mHeight && top + row < VIEW_RECT.y + VIEW_RECT.height; ++row)
				{
					const uint32* source = &card.mPixels[(size_t)(row * Canvas::WIDTH)];
					uint32* target = &canvas.access(0, top + row);
					for (int x = 0; x < Canvas::WIDTH; ++x)
					{
						const uint32 alpha = source[x] >> 24;
						if (alpha == 0xff)
							target[x] = source[x];
						else if (alpha != 0)
							target[x] = mix(target[x], source[x], (int)alpha);
					}
				}
			}
			if (mPressed.mAction != Action::NONE && mPressed.mAction != Action::OPEN_POST && VIEW_RECT.contains(mFinger))
			{
				const Recti& rect = mPressed.mRect;
				for (int y = std::max(rect.y, VIEW_RECT.y); y < std::min(rect.y + rect.height, VIEW_RECT.y + VIEW_RECT.height); ++y)
				{
					for (int x = std::max(rect.x, 0); x < std::min(rect.x + rect.width, 320); ++x)
						canvas.access(x, y) = mix(canvas.access(x, y), WHITE, 60);
				}
			}
			// How far down
			const int room = getRoom();
			if (room > 0)
			{
				const int length = std::max(VIEW_RECT.height * VIEW_RECT.height / (room + VIEW_RECT.height), 14);
				canvas.fill(Recti(317, VIEW_RECT.y + scroll * (VIEW_RECT.height - length) / room, 2, length), mix(BLUE, DARK, 60));
			}
			if (mMealTick >= 0)
				drawMeal(canvas);
			drawBottom(canvas);
			drawToast(canvas);
			outArea = Recti(0, VIEW_RECT.y, 320, 240 - VIEW_RECT.y);
			return true;
		}
	}
}

#endif
