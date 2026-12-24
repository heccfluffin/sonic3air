/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSEmotes.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/SharedDatabase.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSTeam.h"

#include <3ds.h>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using friends::Activity;
			using friends::Friend;
			using friends::Mailbox;
			using friends::Message;
			using friends::Visibility;
			using gearsounds::Sound;

			const int WIDTH = 320;
			const int HEIGHT = 240;
			const int MAX_ROWS = 4;
			const int FACE_SIZE = 24;

			const Recti TITLE_RECT(0, 0, 320, 34);
			const Recti BACK_RECT(250, 5, 64, 24);
			const Recti RADAR_RECT(6, 39, 124, 124);
			const Recti LIST_RECT(136, 39, 178, 124);
			const Recti PAGE_RECT(278, 40, 34, 13);
			const Recti STATUS_RECT(6, 165, 308, 13);
			const Recti POWER_RECT(238, 180, 76, 55);

			inline Recti getRowRect(int row)		{ return Recti(LIST_RECT.x + 2, LIST_RECT.y + 2 + row * 30, LIST_RECT.width - 4, 30); }
			inline Recti getEmoteRect(int emote)	{ return Recti(6 + emote * 38, 180, 36, 28); }
			inline Recti getGiftRect(int gift)		{ return Recti(6 + gift * 114, 211, 112, 24); }

			// Colors in ABGR8888, like the canvas; written as RGB
			constexpr uint32 rgb(uint32 hex)  { return 0xff000000 | ((hex & 0xff) << 16) | (hex & 0xff00) | (hex >> 16); }

			uint32 mix(uint32 a, uint32 b, int share)		// Of 256, for b
			{
				const uint32 rb = (((a & 0xff00ff) * (uint32)(256 - share) + (b & 0xff00ff) * (uint32)share) >> 8) & 0xff00ff;
				const uint32 g = (((a & 0x00ff00) * (uint32)(256 - share) + (b & 0x00ff00) * (uint32)share) >> 8) & 0x00ff00;
				return 0xff000000 | rb | g;
			}

			enum class Pressed { NONE, BACK, ROW, PAGE, EMOTE, GIFT, POWER, RADAR };

			struct Popup
			{
				std::string mName;
				std::string mText;
				int mFace = -1;			// Index in "gFaces", or -1 without
			};

			const float POPUP_TIME = 4.0f;
			std::vector<Popup> gPopups;		// The first one is on the screen
			float gPopupTime = 0.0f;

			// The faces of all emotes, made when they're needed first
			struct FacePicture
			{
				std::vector<uint32> mPixels;
				DrawerTexture mTexture;
				bool mHasTexture = false;
			};
			FacePicture gFaces[3 * friends::NUM_EMOTES];

			FacePicture& getFacePicture(int index)
			{
				FacePicture& face = gFaces[index];
				if (face.mPixels.empty())
				{
					face.mPixels.resize(FACE_SIZE * FACE_SIZE);
					emotes::paint((uint32_t*)face.mPixels.data(), FACE_SIZE, (emotes::Face)(index / friends::NUM_EMOTES), (uint8)(index % friends::NUM_EMOTES));
				}
				return face;
			}

			inline int getFaceIndex(uint8 characters, uint8 emote)
			{
				return (int)emotes::getFace(characters) * friends::NUM_EMOTES + std::min<int>(emote, friends::NUM_EMOTES - 1);
			}

			void addPopup(const std::string& name, const std::string& text, int face)
			{
				if (gPopups.size() >= 4)
					gPopups.erase(gPopups.begin() + 1);
				Popup popup;
				popup.mName = name;
				popup.mText = text;
				popup.mFace = face;
				gPopups.push_back(popup);
				if (gPopups.size() == 1)
					gPopupTime = 0.0f;
			}

			std::string fitText(Font& font, std::string text, int width)
			{
				if (font.getWidth(text) <= width)
					return text;
				while (!text.empty() && font.getWidth(text + "...") > width)
				{
					// Whole UTF-8 characters only
					do
						text.pop_back();
					while (!text.empty() && ((uint8)text.back() & 0x80) != 0 && ((uint8)text.back() & 0xc0) != 0xc0);
					if (!text.empty() && ((uint8)text.back() & 0xc0) == 0xc0)
						text.pop_back();
				}
				return text + "...";
			}

			std::string describe(const friends::Note& note)
			{
				std::string text;
				switch (note.mActivity)
				{
					case Activity::PLAYING:
					case Activity::TIME_ATTACK:
						text = getZoneText(note.mZone, note.mAct);
						if (text.empty())
							text = "In a level";
						if (note.mActivity == Activity::TIME_ATTACK)
							text = "Time Attack: " + text;
						break;
					case Activity::SPECIAL_STAGE:	 text = "Special stage";  break;
					case Activity::BONUS_STAGE:		 text = "Bonus stage";  break;
					case Activity::FRIENDS_PAGE:	 text = "Friends page";  break;
					case Activity::SWAPPING_GHOSTS:	 text = "Wants to swap ghosts!";  break;
					case Activity::FINDING_TEAM:	 text = "Wants to team up!";  break;
					default:						 text = "In the menus";  break;
				}
				return note.mHasMods ? (text + " (mods)") : text;
			}


			class GearPage : public bottomscreen::Page
			{
			public:
				bool mWantsToClose = false;

			public:
				void reset()
				{
					mWantsToClose = false;
					mPressed = Pressed::NONE;
					mStatusTime = 0.0f;
				}

				void setStatus(const std::string& text, uint32 color, float seconds = 4.0f)
				{
					mStatus = text;
					mStatusColor = color;
					mStatusTime = seconds;
					mStatusChanged = true;
				}

				std::string getNameOf(uint64 id) const
				{
					for (const Friend& other : mFriends)
					{
						if (other.mNote.mId == id)
							return other.mNote.mName;
					}
					return "Your friend";
				}

				void updateFriends(float timeElapsed)
				{
					mTime += timeElapsed;
					if (mStatusTime > 0.0f)
					{
						mStatusTime -= timeElapsed;
						if (mStatusTime <= 0.0f)
							mStatusChanged = true;
					}
					mFriendsTime -= timeElapsed;
					if (mFriendsTime > 0.0f)
						return;
					mFriendsTime = 0.25f;
					std::vector<Friend> friends = friends::getFriends();
					mFriends.swap(friends);
					if (mSelected != 0 && nullptr == findFriend(mSelected))
						mSelected = 0;
					mPage = clamp(mPage, 0, getNumPages() - 1);
				}

				int countNearby() const
				{
					int count = 0;
					for (const Friend& other : mFriends)
						count += friends::List::isNearby(other, friends::getTime()) ? 1 : 0;
					return count;
				}

				virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
				{
					mCanvas = (uint32*)canvas;
					handleTouch(touch);
					if (mWantsToClose)
						return Area();

					// What each part shows, to draw only what changed
					const uint64 now = friends::getTime();
					Changes changes;
					const profile::LocalTime local = profile::getLocalTime();
					changes.mTitle = (uint64)local.mHour * 60 + local.mMinute + ((mPressed == Pressed::BACK) ? 10000 : 0);
					uint64 hash = rmx::getMurmur2_64(String(0, "%d %d %d", mPage, (int)friends::getVisibility(), (int)friends::isUnavailable() + (friends::isBlocked() ? 2 : 0)));
					for (const Friend& other : mFriends)
					{
						const friends::Note& note = other.mNote;
						const bool nearby = friends::List::isNearby(other, now);
						hash = hash * 31 + rmx::getMurmur2_64(note.mName) + note.mId * 7 + (uint64)note.mActivity * 1001 + note.mZone * 5003 + note.mAct * 70001 + note.mCharacters * 900001 +
							   (nearby ? 11 : 0) + (note.mHasMods ? 13 : 0) + (nearby ? 0 : ((now - other.mLastSeen) / 60000) * 17) + (note.mId == mSelected ? 19 : 0) + (note.mId == team::get().mPartnerId ? 23 : 0);
					}
					changes.mList = hash;
					changes.mEmotes = (mPressed == Pressed::EMOTE) ? (mPressedIndex + 1) : 0;
					changes.mEmotes += (uint64)emotes::getFace(mCharacters) * 100;
					const uint64 target = getGiftTarget();
					const uint64 wait = (target != 0) ? friends::getGiftWait(target) : 0;
					changes.mGifts = ((mPressed == Pressed::GIFT) ? (mPressedIndex + 1) : 0) + (target == 0 ? 10 : 0) + (wait / 1000) * 100;
					changes.mPower = (uint64)friends::getVisibility() + ((mPressed == Pressed::POWER) ? 10 : 0);

					Area area;
					if (everything)
					{
						drawCase(Recti(0, 0, WIDTH, HEIGHT));
						for (const Recti& rect : { RADAR_RECT, LIST_RECT, STATUS_RECT })
							drawBezel(rect);
						makeRadar();
						join(area, Recti(0, 0, WIDTH, HEIGHT));
					}
					if (everything || changes.mTitle != mShown.mTitle)
						drawTitle(area, local);
					if (everything || changes.mList != mShown.mList)
						drawList(area, now);
					if (everything || changes.mEmotes != mShown.mEmotes)
						drawEmotes(area);
					if (everything || changes.mGifts != mShown.mGifts)
						drawGifts(area, target, wait);
					if (everything || changes.mPower != mShown.mPower)
						drawPower(area);
					if (everything || mStatusChanged || changes.mList != mShown.mList)
						drawStatus(area);
					// The radar turns 15 times a second
					if (everything || mTime >= mRadarTime + 1.0f / 15.0f || mTime < mRadarTime)
					{
						mRadarTime = mTime;
						drawRadar(area, now);
					}
					mShown = changes;
					mStatusChanged = false;
					return area;
				}

			private:
				struct Changes
				{
					uint64 mTitle = 0;
					uint64 mList = 0;
					uint64 mEmotes = 0;
					uint64 mGifts = 0;
					uint64 mPower = 0;
				};

			private:
				const Friend* findFriend(uint64 id) const
				{
					for (const Friend& other : mFriends)
					{
						if (other.mNote.mId == id)
							return &other;
					}
					return nullptr;
				}

				inline int getNumPages() const  { return std::max(((int)mFriends.size() + MAX_ROWS - 1) / MAX_ROWS, 1); }

				// The chosen friend, or the only one there is; 0 if it isn't clear who
				uint64 getGiftTarget() const
				{
					const uint64 now = friends::getTime();
					if (mSelected != 0)
					{
						const Friend* other = findFriend(mSelected);
						return (nullptr != other && friends::List::isNearby(*other, now) && other->mNote.mTakesMessages) ? mSelected : 0;
					}
					uint64 only = 0;
					for (const Friend& other : mFriends)
					{
						if (!friends::List::isNearby(other, now) || !other.mNote.mTakesMessages)
							continue;
						if (only != 0)
							return 0;
						only = other.mNote.mId;
					}
					return only;
				}

				// ----- Touch -----

				Pressed getPressed(const Vec2i& position, int& outIndex) const
				{
					outIndex = 0;
					if (Recti(BACK_RECT.x - 6, 0, BACK_RECT.width + 12, 35).contains(position))
						return Pressed::BACK;
					if (POWER_RECT.contains(position))
						return Pressed::POWER;
					if (RADAR_RECT.contains(position))
						return Pressed::RADAR;
					if (getNumPages() > 1 && Recti(PAGE_RECT.x - 8, PAGE_RECT.y - 4, PAGE_RECT.width + 12, PAGE_RECT.height + 8).contains(position))
						return Pressed::PAGE;
					for (outIndex = 0; outIndex < MAX_ROWS; ++outIndex)
					{
						if (getRowRect(outIndex).contains(position))
							return Pressed::ROW;
					}
					for (outIndex = 0; outIndex < friends::NUM_EMOTES; ++outIndex)
					{
						if (getEmoteRect(outIndex).contains(position))
							return Pressed::EMOTE;
					}
					for (outIndex = 0; outIndex < friends::NUM_GIFTS; ++outIndex)
					{
						if (getGiftRect(outIndex).contains(position))
							return Pressed::GIFT;
					}
					return Pressed::NONE;
				}

				void handleTouch(const Touch& touch)
				{
					int index = 0;
					const Vec2i position(touch.mX, touch.mY);
					if (touch.mDown)
					{
						mPressed = mTouched = getPressed(position, index);
						mPressedIndex = mTouchedIndex = index;
					}
					else if (touch.mHeld)
					{
						// Sliding off cancels
						const bool same = (mTouched != Pressed::NONE && getPressed(position, index) == mTouched && index == mTouchedIndex);
						mPressed = same ? mTouched : Pressed::NONE;
					}
					else if (touch.mReleased)
					{
						const Pressed released = mPressed;
						mPressed = mTouched = Pressed::NONE;
						onTapped(released, mPressedIndex, position);
					}
					else
					{
						mPressed = mTouched = Pressed::NONE;
					}
				}

				void onTapped(Pressed what, int index, const Vec2i& position)
				{
					switch (what)
					{
						case Pressed::BACK:
							gearsounds::play(Sound::CLOSE);
							mWantsToClose = true;
							break;

						case Pressed::PAGE:
							mPage = (mPage + 1) % getNumPages();
							gearsounds::play(Sound::TAP);
							break;

						case Pressed::ROW:
						{
							const size_t k = (size_t)(mPage * MAX_ROWS + index);
							if (k < mFriends.size())
								select(mFriends[k].mNote.mId);
							break;
						}

						case Pressed::RADAR:
						{
							// The closest one to the finger
							uint64 closest = 0;
							int best = 18 * 18;
							for (const Friend& other : mFriends)
							{
								const Vec2i difference = getPlace(other.mNote.mId) + Vec2i(RADAR_RECT.x, RADAR_RECT.y) - position;
								const int distance = difference.x * difference.x + difference.y * difference.y;
								if (distance < best && friends::List::isNearby(other, friends::getTime()))
								{
									best = distance;
									closest = other.mNote.mId;
								}
							}
							if (closest != 0)
								select(closest);
							break;
						}

						case Pressed::POWER:
						{
							const Visibility visibility = friends::getVisibility();
							const Visibility next = (visibility == Visibility::OFF) ? Visibility::LIVE : (visibility == Visibility::LIVE) ? Visibility::SAVER : Visibility::OFF;
							friends::setVisibility(next);
							gearsounds::play((next == Visibility::OFF) ? Sound::POWER_OFF : (next == Visibility::LIVE) ? Sound::POWER_ON : Sound::TAP);
							setStatus((next == Visibility::LIVE) ? "LIVE: always looking for friends. Uses more battery." :
									  (next == Visibility::SAVER) ? "SAVER: looks for friends every 2 minutes only." : "Off: nobody sees you, and you see nobody.", rgb(0xffffff), 5.0f);
							break;
						}

						case Pressed::EMOTE:
						{
							if (!canSend())
								break;
							const Friend* other = findFriend(mSelected);
							if (!friends::sendEmote((uint8)index, (nullptr != other) ? mSelected : 0))
								break;		// Too fast
							gearsounds::play(Sound::SEND);
							setStatus(std::string(emotes::getText((uint8)index)) + "  to " + ((nullptr != other) ? other->mNote.mName : "everyone nearby"), rgb(0xffffff));
							break;
						}

						case Pressed::GIFT:
						{
							if (!canSend())
								break;
							const uint64 target = getGiftTarget();
							if (target == 0)
							{
								gearsounds::play(Sound::REFUSED);
								const Friend* other = findFriend(mSelected);
								setStatus((nullptr == other) ? std::string("Who is it for? Tap a friend first.") :
										  other->mNote.mTakesMessages ? (other->mNote.mName + " isn't nearby any more.") : (other->mNote.mName + " needs a newer build for gifts."), rgb(0xffb0a0));
								break;
							}
							const uint64 wait = friends::getGiftWait(target);
							if (wait > 0 || !friends::sendGift((uint8)index, target))
							{
								gearsounds::play(Sound::REFUSED);
								setStatus((wait > 0) ? String(0, "Tails is still on his way. Next gift in %d:%02d.", (int)(wait / 60000), (int)(wait / 1000 % 60)).toStdString() : std::string("Two gifts are on their way already."), rgb(0xffb0a0));
								break;
							}
							gearsounds::play(Sound::TAKE_OFF);
							setStatus("Tails takes off with your gift for " + getNameOf(target) + "!", rgb(0xffe060));
							break;
						}

						default:
							break;
					}
				}

				void select(uint64 id)
				{
					mSelected = (mSelected == id) ? 0 : id;
					gearsounds::play(Sound::TAP);
				}

				bool canSend()
				{
					if (friends::getVisibility() == Visibility::OFF)
						setStatus("Tap POWER first, down here on the right.", rgb(0xffb0a0));
					else if (countNearby() == 0)
						setStatus("Nobody's nearby right now.", rgb(0xffb0a0));
					else
						return true;
					gearsounds::play(Sound::REFUSED);
					return false;
				}

				// ----- Drawing -----

				static void join(Area& area, const Recti& rect)
				{
					if (area.mWidth == 0)
					{
						area.mX = rect.x;  area.mY = rect.y;  area.mWidth = rect.width;  area.mHeight = rect.height;
						return;
					}
					const int right = std::max(area.mX + area.mWidth, rect.x + rect.width);
					const int bottom = std::max(area.mY + area.mHeight, rect.y + rect.height);
					area.mX = std::min(area.mX, rect.x);
					area.mY = std::min(area.mY, rect.y);
					area.mWidth = right - area.mX;
					area.mHeight = bottom - area.mY;
				}

				void fill(const Recti& rect, uint32 color)
				{
					for (int y = std::max(rect.y, 0); y < std::min(rect.y + rect.height, HEIGHT); ++y)
					{
						for (int x = std::max(rect.x, 0); x < std::min(rect.x + rect.width, WIDTH); ++x)
							mCanvas[x + y * WIDTH] = color;
					}
				}

				// The case of the device: dark metal with a mesh of small holes, lighter at the top
				void drawCase(const Recti& rect)
				{
					for (int y = rect.y; y < rect.y + rect.height; ++y)
					{
						const uint32 metal = mix(rgb(0x3a4152), rgb(0x171b26), std::min(y * 256 / HEIGHT, 256));
						for (int x = rect.x; x < rect.x + rect.width; ++x)
						{
							const int hole = (y % 4 == 0 && (x + ((y / 4) & 1) * 2) % 4 == 0) ? 110 : (y % 4 == 1 && (x + ((y / 4) & 1) * 2) % 4 == 0) ? -20 : 0;
							mCanvas[x + y * WIDTH] = (hole > 0) ? mix(metal, rgb(0x080a10), hole) : (hole < 0) ? mix(metal, rgb(0xffffff), -hole) : metal;
						}
					}
				}

				// A small screen's frame, sunk into the case
				void drawBezel(const Recti& rect)
				{
					for (int k = 2; k >= 0; --k)
					{
						const Recti outer(rect.x - k, rect.y - k, rect.width + k * 2, rect.height + k * 2);
						for (int y = 0; y < outer.height; ++y)
						{
							const int cut = std::max(4 - std::min(y, outer.height - 1 - y), 0);
							const uint32 color = (k < 2) ? rgb(0x05070c) : mix(rgb(0x10131c), rgb(0x8490ac), y * 256 / outer.height);
							const int py = outer.y + y;
							for (int x = outer.x + cut; x < outer.x + outer.width - cut; ++x)
							{
								if (x >= 0 && x < WIDTH && py >= 0 && py < HEIGHT)
									mCanvas[x + py * WIDTH] = color;
							}
						}
					}
				}

				// Like a button of plastic: shiny in the upper half, with a dark rim
				void drawButton(const Recti& rect, uint32 color, uint32 rim, bool pressed, int corner = 5)
				{
					const uint32 light = mix(color, rgb(0xffffff), 90);
					const uint32 dark = mix(color, rgb(0x000000), 90);
					for (int y = 0; y < rect.height; ++y)
					{
						const int fromEdge = std::min(y, rect.height - 1 - y);
						const int cut = std::max(corner - fromEdge, 0);
						const int share = y * 256 / rect.height;
						const uint32 shade = pressed ? mix(dark, color, share) : (y < rect.height * 9 / 20) ? mix(light, color, share) : mix(color, dark, share * 3 / 4);
						uint32* line = &mCanvas[rect.x + (rect.y + y) * WIDTH];
						for (int x = cut; x < rect.width - cut; ++x)
						{
							const int side = std::min(x - cut, rect.width - 1 - cut - x);
							const bool edge = (fromEdge == 0) || (side == 0);
							const bool shine = !pressed && (fromEdge == 1 || side == 1) && y < rect.height / 2;
							line[x] = edge ? rim : shine ? mix(shade, rgb(0xffffff), 90) : shade;
						}
					}
				}

				// With cut corners, a frame and a soft gradient
				void drawBox(const Recti& rect, uint32 top, uint32 bottom, uint32 frame, int corner = 4)
				{
					for (int y = 0; y < rect.height; ++y)
					{
						const int fromEdge = std::min(y, rect.height - 1 - y);
						const int cut = std::max(corner - fromEdge, 0);
						const uint32 color = mix(top, bottom, y * 256 / rect.height);
						uint32* line = &mCanvas[rect.x + (rect.y + y) * WIDTH];
						for (int x = cut; x < rect.width - cut; ++x)
						{
							const bool edge = (fromEdge == 0) || (x <= cut) || (x >= rect.width - 1 - cut);
							line[x] = edge ? frame : color;
						}
					}
				}

				void blend(int x, int y, uint32 color, int alpha)		// Alpha from 0 to 255
				{
					if (alpha > 0 && x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT)
						mCanvas[x + y * WIDTH] = mix(mCanvas[x + y * WIDTH], color, alpha + (alpha >> 7));
				}

				void drawDisc(float centerX, float centerY, float radius, uint32 color, int strength = 255)
				{
					for (int y = (int)(centerY - radius) - 1; y <= (int)(centerY + radius) + 1; ++y)
					{
						for (int x = (int)(centerX - radius) - 1; x <= (int)(centerX + radius) + 1; ++x)
						{
							const float distance = std::sqrt(((float)x - centerX) * ((float)x - centerX) + ((float)y - centerY) * ((float)y - centerY));
							blend(x, y, color, (int)(saturate(radius + 0.5f - distance) * (float)strength));
						}
					}
				}

				void drawPicture(const uint32* pixels, int size, int x0, int y0, int strength = 256)
				{
					for (int y = 0; y < size; ++y)
					{
						for (int x = 0; x < size; ++x)
							blend(x0 + x, y0 + y, pixels[x + y * size], (int)(((pixels[x + y * size] >> 24) * (uint32)strength) >> 8));
					}
				}

				void drawText(Font& font, const Recti& rect, const std::string& text, int alignment, uint32 color)
				{
					Vec2i position;
					font.printBitmap(mTextBitmap, position, rect, text, alignment);
					for (int y = 0; y < mTextBitmap.getHeight(); ++y)
					{
						for (int x = 0; x < mTextBitmap.getWidth(); ++x)
						{
							const uint32 pixel = mTextBitmap.getPixel(x, y);
							const uint32 tinted = ((pixel & 0xff) * (color & 0xff) / 255) | (((pixel >> 8 & 0xff) * (color >> 8 & 0xff) / 255) << 8) | (((pixel >> 16 & 0xff) * (color >> 16 & 0xff) / 255) << 16);
							blend(position.x + x, position.y + y, tinted, (int)(pixel >> 24));
						}
					}
				}

				void drawTitle(Area& area, const profile::LocalTime& local)
				{
					// Glossy black, with A.I.R.'s slanted stripe
					for (int y = 0; y < TITLE_RECT.height; ++y)
					{
						for (int x = 0; x < WIDTH; ++x)
						{
							uint32 color = (y >= 32) ? rgb(0x05070c) : (y < 14) ? mix(rgb(0x4a5268), rgb(0x20242f), y * 18) : mix(rgb(0x0c0e14), rgb(0x1c202c), (y - 14) * 14);
							const int slanted = x + y / 2;
							if (y < 32 && slanted < 166)
								color = (slanted >= 162) ? rgb(0xffd020) : (y < 14) ? mix(rgb(0x70a0ff), rgb(0x2c58d8), y * 18) : mix(rgb(0x1840b8), rgb(0x2c58d8), (y - 14) * 14);
							mCanvas[x + y * WIDTH] = color;
						}
					}
					drawText(global::mSonicFontC, Recti(8, 0, 150, 32), "SONIC GEAR", 4, rgb(0xffffff));
					// The clock on a small display
					drawBox(Recti(178, 7, 62, 19), rgb(0x04110f), rgb(0x0a2420), rgb(0x59637a), 3);
					drawText(global::mOxyfontRegular, Recti(178, 7, 62, 19), bottomscreen::uses12Hours() ? String(0, "%d:%02d", (local.mHour % 12 == 0) ? 12 : (local.mHour % 12), local.mMinute).toStdString() : String(0, "%02d:%02d", local.mHour, local.mMinute).toStdString(), 5, rgb(0x70ffd0));
					drawButton(BACK_RECT, rgb(0x5a647c), rgb(0x05070c), mPressed == Pressed::BACK, 6);
					drawText(global::mOxyfontSmall, BACK_RECT, "BACK", 5, rgb(0xffffff));
					join(area, TITLE_RECT);
				}

				void drawList(Area& area, uint64 now)
				{
					drawBox(LIST_RECT, rgb(0x10245c), rgb(0x081030), rgb(0x3c6cd8));
					for (int y = LIST_RECT.y + 3; y < LIST_RECT.y + LIST_RECT.height - 2; y += 3)		// Like an old display
					{
						for (int x = LIST_RECT.x + 3; x < LIST_RECT.x + LIST_RECT.width - 3; ++x)
							mCanvas[x + y * WIDTH] = mix(mCanvas[x + y * WIDTH], rgb(0x000000), 40);
					}
					join(area, LIST_RECT);
					const Visibility visibility = friends::getVisibility();
					if (mFriends.empty())
					{
						// Why there's nobody
						const bool noWireless = (visibility != Visibility::OFF) && (friends::isUnavailable() || friends::isBlocked());
						std::vector<std::string> lines;
						if (visibility == Visibility::OFF)
							lines = { "Friends nearby with", "Sonic 3 A.I.R. show", "up here.", "", "Tap POWER to start!" };
						else if (friends::isBlocked())
							lines = { "The Internet is in use,", "and a 3DS can't do", "both at once." };
						else if (friends::isWirelessOff())
							lines = { "Wireless is off.", "Turn it on in the", "HOME Menu." };
						else if (noWireless)
							lines = { "No wireless right now.", "The Friends page says", "why: 3DS menu, Friends." };
						else
							lines = { "Looking for friends...", "", "They need the Gear, too,", "or the Friends page." };
						const int top = LIST_RECT.y + (LIST_RECT.height - (int)lines.size() * 13) / 2;
						for (size_t k = 0; k < lines.size(); ++k)
							drawText(global::mOxyfontSmall, Recti(LIST_RECT.x, top + (int)k * 13, LIST_RECT.width, 13), lines[k], 5, noWireless ? rgb(0xffb0a0) : (k == 4) ? rgb(0xffe060) : rgb(0xc8d8ff));
						return;
					}

					for (int row = 0; row < MAX_ROWS; ++row)
					{
						const size_t k = (size_t)(mPage * MAX_ROWS + row);
						if (k >= mFriends.size())
							break;
						const Friend& other = mFriends[k];
						const bool nearby = friends::List::isNearby(other, now);
						const Recti rect = getRowRect(row);
						if (other.mNote.mId == mSelected)
							drawBox(Recti(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2), rgb(0x3858c0), rgb(0x2840a0), rgb(0xffd020), 3);
						else if (row > 0)
							fill(Recti(rect.x + 6, rect.y, rect.width - 12, 1), rgb(0x283c88));
						// Everyone's face: the one with the smirk
						drawPicture(getFacePicture(getFaceIndex(other.mNote.mCharacters, 5)).mPixels.data(), FACE_SIZE, rect.x + 5, rect.y + 3, nearby ? 256 : 90);
						drawDisc((float)(rect.x + 28), (float)(rect.y + 24), 3.6f, rgb(0x081028));
						drawDisc((float)(rect.x + 28), (float)(rect.y + 24), 2.4f, nearby ? rgb(0x40f080) : rgb(0x606880));
						const bool partner = (other.mNote.mId == team::get().mPartnerId);
						const bool pageButton = (row == 0 && getNumPages() > 1);
						const int textX = rect.x + 35;
						const int textWidth = rect.width - 39;
						drawText(global::mOxyfontSmall, Recti(textX, rect.y + 3, textWidth, 12), fitText(global::mOxyfontSmall, other.mNote.mName, textWidth - (pageButton ? 38 : 0)), 1, !nearby ? rgb(0x8890b0) : partner ? rgb(0xffe060) : rgb(0xffffff));
						const std::string what = nearby ? describe(other.mNote) : String(0, "%d min ago", (int)((now - other.mLastSeen) / 60000)).toStdString();
						drawText(global::mOxyfontTiny, Recti(textX, rect.y + 16, textWidth, 10), fitText(global::mOxyfontTiny, what, textWidth), 1, nearby ? rgb(0xa8d8ff) : rgb(0x7078a0));
					}
					if (getNumPages() > 1)
					{
						drawBox(PAGE_RECT, rgb(0x5070d8), rgb(0x3048a8), rgb(0xa0b8ff), 3);
						drawText(global::mOxyfontTiny, PAGE_RECT, String(0, "%d/%d >", mPage + 1, getNumPages()).toStdString(), 5, rgb(0xffffff));
					}
				}

				void drawStatus(Area& area)
				{
					drawBox(STATUS_RECT, rgb(0x04110f), rgb(0x0a2420), rgb(0x1c3c38), 2);
					std::string text = mStatus;
					uint32 color = mStatusColor;
					if (mStatusTime <= 0.0f)
					{
						const int nearby = countNearby();
						const Friend* other = findFriend(mSelected);
						color = rgb(0x70d8b8);
						text = (friends::getVisibility() == Visibility::OFF) ? std::string("The Gear is off") :
							   (nullptr != other) ? ("Emotes and gifts go to " + other->mNote.mName) :
							   (nearby == 0) ? std::string("Nobody nearby yet") : (nearby == 1) ? std::string("1 friend nearby") : (std::to_string(nearby) + " friends nearby. Tap one to choose who gets it");
					}
					drawText(global::mOxyfontTiny, STATUS_RECT, fitText(global::mOxyfontTiny, text, STATUS_RECT.width), 5, color);
					join(area, STATUS_RECT);
				}

				void drawEmotes(Area& area)
				{
					for (int k = 0; k < friends::NUM_EMOTES; ++k)
					{
						const Recti rect = getEmoteRect(k);
						const bool pressed = (mPressed == Pressed::EMOTE && mPressedIndex == k);
						drawButton(rect, rgb(0xa8b8d8), pressed ? rgb(0xffd020) : rgb(0x05070c), pressed);
						drawPicture(getFacePicture(getFaceIndex(mCharacters, (uint8)k)).mPixels.data(), FACE_SIZE, rect.x + 6, rect.y + (pressed ? 3 : 2));
						join(area, rect);
					}
				}

				void drawGifts(Area& area, uint64 target, uint64 wait)
				{
					for (int k = 0; k < friends::NUM_GIFTS; ++k)
					{
						const Recti rect = getGiftRect(k);
						const bool pressed = (mPressed == Pressed::GIFT && mPressedIndex == k);
						const bool ready = (target != 0 && wait == 0);
						drawButton(rect, ready ? rgb(0xf0a818) : rgb(0x505a72), rgb(0x05070c), pressed);
						if (wait > 0)
						{
							// Filling up again
							const int filled = (int)((Mailbox::GIFT_PAUSE - std::min(wait, Mailbox::GIFT_PAUSE)) * (uint64)(rect.width - 12) / Mailbox::GIFT_PAUSE);
							fill(Recti(rect.x + 6, rect.y + rect.height - 5, rect.width - 12, 2), rgb(0x20243c));
							fill(Recti(rect.x + 6, rect.y + rect.height - 5, filled, 2), rgb(0xffd020));
						}
						const float y = (float)(rect.y + 11) + (pressed ? 1.0f : 0.0f);
						if (k == friends::GIFT_RINGS)
						{
							drawDisc((float)(rect.x + 16), y, 7.0f, rgb(0x503000));
							drawDisc((float)(rect.x + 16), y, 6.0f, ready ? rgb(0xffe840) : rgb(0xb0b0a0));
							drawDisc((float)(rect.x + 16), y, 3.6f, rgb(0x503000));
							drawDisc((float)(rect.x + 16), y, 2.8f, ready ? rgb(0xf0b030) : rgb(0x4c5270));
						}
						else
						{
							drawDisc((float)(rect.x + 16), y, 7.6f, rgb(0x102050));
							drawDisc((float)(rect.x + 16), y, 6.6f, ready ? rgb(0x50b8ff) : rgb(0x9098b0));
							drawDisc((float)(rect.x + 14), y - 2.0f, 2.2f, rgb(0xffffff), 200);
						}
						drawText(global::mOxyfontSmall, Recti(rect.x + 27, rect.y + (pressed ? 1 : 0), rect.width - 30, rect.height - ((wait > 0) ? 4 : 1)), (k == friends::GIFT_RINGS) ? "10 RINGS" : "SHIELD", 5, ready ? rgb(0xffffff) : rgb(0xb0b8d0));
						join(area, rect);
					}
				}

				void drawPower(Area& area)
				{
					const Visibility visibility = friends::getVisibility();
					const bool pressed = (mPressed == Pressed::POWER);
					const uint32 light = (visibility == Visibility::LIVE) ? rgb(0x40f080) : (visibility == Visibility::SAVER) ? rgb(0xffd020) : rgb(0x707890);
					drawButton(POWER_RECT, rgb(0x2a3040), pressed ? rgb(0xffd020) : light, pressed, 7);
					// The sign: a ring that's open at the top, and a line
					const float centerX = (float)POWER_RECT.x + 37.5f;
					const float centerY = (float)POWER_RECT.y + 21.0f;
					for (int y = POWER_RECT.y + 4; y < POWER_RECT.y + 36; ++y)
					{
						for (int x = POWER_RECT.x + 18; x < POWER_RECT.x + 58; ++x)
						{
							const float dx = (float)x - centerX;
							const float dy = (float)y - centerY;
							const float distance = std::sqrt(dx * dx + dy * dy);
							const bool open = (dy < 0.0f && std::fabs(dx) < 5.0f);
							const float ring = open ? 0.0f : saturate(2.4f - std::fabs(distance - 11.0f));
							const float bar = (dy > -14.0f && dy < 0.0f) ? saturate(2.0f - std::fabs(dx)) : 0.0f;
							blend(x, y, light, (int)(std::max(ring, bar) * 255.0f));
						}
					}
					drawText(global::mOxyfontSmall, Recti(POWER_RECT.x, POWER_RECT.y + 38, POWER_RECT.width, 14), (visibility == Visibility::LIVE) ? "LIVE" : (visibility == Visibility::SAVER) ? "SAVER" : "OFF", 5, light);
					join(area, POWER_RECT);
				}

				// ----- Radar -----

				// Where someone is on it, in its pixels. A 3DS doesn't know how far away or where others are, so it's just always the same place
				static Vec2i getPlace(uint64 id)
				{
					const uint64 hash = rmx::getMurmur2_64((const uint8*)&id, sizeof(id));
					const float angle = (float)(hash & 0xffff) / 65536.0f * 6.2831853f;
					const float radius = 18.0f + (float)((hash >> 16) & 0xff) / 256.0f * 24.0f;
					return Vec2i(RADAR_RECT.width / 2 + roundToInt(std::cos(angle) * radius), RADAR_RECT.height / 2 + roundToInt(std::sin(angle) * radius));
				}

				void makeRadar()
				{
					// Its picture without the beam, and the direction of each pixel
					const int size = RADAR_RECT.width;
					mRadar.resize(size * size);
					mAngles.resize(size * size);
					drawBox(RADAR_RECT, rgb(0x142060), rgb(0x0c1440), rgb(0x4868d0));
					for (int y = 0; y < size; ++y)
					{
						for (int x = 0; x < size; ++x)
						{
							const float dx = (float)x + 0.5f - (float)size * 0.5f;
							const float dy = (float)y + 0.5f - (float)size * 0.5f;
							const float distance = std::sqrt(dx * dx + dy * dy);
							uint32 color = mCanvas[RADAR_RECT.x + x + (RADAR_RECT.y + y) * WIDTH];
							if (distance < 58.5f)
							{
								const uint32 inside = mix(rgb(0x0a4838), rgb(0x04201c), (int)(distance * 4.0f));
								const float ring = std::max(std::max(saturate(1.0f - std::fabs(distance - 18.0f)), saturate(1.0f - std::fabs(distance - 36.0f))), std::max(saturate(1.0f - std::fabs(dx)), saturate(1.0f - std::fabs(dy))));
								color = mix(inside, rgb(0x30a070), (int)(ring * 130.0f));
								const float edge = saturate(distance - 55.0f);
								if (edge > 0.0f)
									color = mix(color, rgb((dy < -10.0f) ? 0xe8f0ff : (dy < 30.0f) ? 0xa8b4d0 : 0x707c98), (int)(edge * 256.0f));
							}
							mRadar[x + y * size] = color;
							mAngles[x + y * size] = (distance < 55.0f) ? (uint8)std::min((int)((std::atan2(dy, dx) + 3.1415927f) / 6.2831853f * 255.0f) + 1, 255) : 0;
						}
					}
				}

				void drawRadar(Area& area, uint64 now)
				{
					const int size = RADAR_RECT.width;
					const bool on = (friends::getVisibility() != Visibility::OFF) && !friends::isUnavailable() && !friends::isBlocked();
					const int beam = (int)(std::fmod(mTime / 3.0f, 1.0f) * 255.0f) + 1;
					for (int y = 0; y < size; ++y)
					{
						const uint32* src = &mRadar[y * size];
						const uint8* angles = &mAngles[y * size];
						uint32* dst = &mCanvas[RADAR_RECT.x + (RADAR_RECT.y + y) * WIDTH];
						for (int x = 0; x < size; ++x)
						{
							uint32 color = src[x];
							if (angles[x] != 0)
							{
								if (!on)
								{
									color = mix(color, rgb(0x081020), 130);
								}
								else
								{
									int behind = beam - (int)angles[x];
									if (behind < 0)
										behind += 255;
									if (behind < 64)
										color = mix(color, rgb(0x50ffa0), (behind == 0) ? 170 : (64 - behind) * 2);
								}
							}
							dst[x] = color;
						}
					}

					// This console in the middle, and the others: they light up as the beam gets to them
					const int middle = size / 2;
					drawDisc((float)(RADAR_RECT.x + middle), (float)(RADAR_RECT.y + middle), 2.6f, on ? rgb(0xffffff) : rgb(0x607080));
					for (const Friend& other : mFriends)
					{
						if (!on || !friends::List::isNearby(other, now))
							continue;
						const Vec2i place = getPlace(other.mNote.mId);
						const int angle = (int)((std::atan2((float)(place.y - middle), (float)(place.x - middle)) + 3.1415927f) / 6.2831853f * 255.0f) + 1;
						int behind = beam - angle;
						if (behind < 0)
							behind += 255;
						const float glow = saturate(1.0f - (float)behind / 90.0f);
						const float centerX = (float)(RADAR_RECT.x + place.x);
						const float centerY = (float)(RADAR_RECT.y + place.y);
						const emotes::Face face = emotes::getFace(other.mNote.mCharacters);
						if (other.mNote.mId == mSelected)
							drawDisc(centerX, centerY, 9.0f, rgb(0xffd020));
						drawDisc(centerX, centerY, 7.0f + glow * 4.0f, rgb(0xffffff), 40 + (int)(glow * 120.0f));
						drawDisc(centerX, centerY, 5.6f, rgb(0x081028));
						drawDisc(centerX, centerY, 4.6f, (face == emotes::Face::TAILS) ? rgb(0xffa820) : (face == emotes::Face::KNUCKLES) ? rgb(0xff3838) : rgb(0x4080ff));
						drawDisc(centerX - 1.4f, centerY - 1.6f, 1.2f, rgb(0xffffff), 190);
					}
					join(area, RADAR_RECT);
				}

			public:
				uint8 mCharacters = 0;			// This player's, for the emotes

			private:
				uint32* mCanvas = nullptr;
				Bitmap mTextBitmap;
				std::vector<uint32> mRadar;
				std::vector<uint8> mAngles;		// 0 outside of it
				std::vector<Friend> mFriends;
				uint64 mSelected = 0;			// 0 for everyone
				int mPage = 0;

				Pressed mPressed = Pressed::NONE;	// With the finger on it right now
				int mPressedIndex = 0;
				Pressed mTouched = Pressed::NONE;	// Where the touch started
				int mTouchedIndex = 0;

				Changes mShown;
				float mTime = 0.0f;
				float mRadarTime = 0.0f;
				float mFriendsTime = 0.0f;
				std::string mStatus;
				uint32 mStatusColor = 0;
				float mStatusTime = 0.0f;
				bool mStatusChanged = false;
			};

			GearPage gPage;
			bool gOpen = false;
			float gNewsTime = 0.0f;		// The light of the button
			int gNearby = 0;
		}


		std::string getZoneText(uint8 zoneIndex, uint8 act)
		{
			const SharedDatabase::Zone* zone = SharedDatabase::getZoneByInternalIndex(zoneIndex);
			if (nullptr == zone)
				return std::string();
			std::string name = zone->mDisplayName;
			if (name.length() > 5 && name.compare(name.length() - 5, 5, " Zone") == 0)
				name.resize(name.length() - 5);
			return name + ((zone->mActsNormal > 1 && act < 2) ? (" " + std::to_string(act + 1)) : std::string());
		}

		void showNotice(const std::string& name, const std::string& text)
		{
			addPopup(name, text, -1);
		}

		void setCharacters(uint8 characters)
		{
			gPage.mCharacters = characters;
		}

		void open()
		{
			if (gOpen)
				return;
			gPage.reset();
			if (!bottomscreen::showPage(&gPage))
			{
				RMX_LOG_INFO("Gear: not enough memory");
				return;
			}
			gOpen = true;
			friends::setGearOpen(true);
			gearsounds::play(Sound::OPEN);
		}

		void update(float timeElapsed)
		{
			gearsounds::update(timeElapsed);

			// Something else, like the preview of a theme, can close it as well
			if (gOpen && (gPage.mWantsToClose || !bottomscreen::isShowingPage()))
			{
				bottomscreen::showPage(nullptr);
				gOpen = false;
				friends::setGearOpen(false);
			}

			gPage.updateFriends(timeElapsed);

			// Someone came (the Friends page has its own sound for that)
			const int nearby = gPage.countNearby();
			if (nearby > gNearby && !friends::isPageOpen())
			{
				gearsounds::play(Sound::FRIEND);
				gNewsTime = std::max(gNewsTime, 2.0f);
			}
			gNearby = nearby;

			Mailbox::Received received;
			if (gPopups.size() < 3 && friends::takeReceived(received))
			{
				if (received.mMessage.mKind == Message::Kind::EMOTE)
				{
					const std::string text = emotes::getText(received.mMessage.mValue);
					RMX_LOG_INFO("Gear: " << received.mName << " says " << text);
					addPopup(received.mName, text, getFaceIndex(received.mCharacters, received.mMessage.mValue));
					gPage.setStatus(received.mName + ": " + text, rgb(0xffe060));
					gearsounds::play(Sound::MESSAGE);
				}
				else
				{
					RMX_LOG_INFO("Gear: a gift from " << received.mName);
					giftdrop::add(received.mMessage.mValue, received.mName);
					addPopup(received.mName, "has a gift for you!", getFaceIndex(received.mCharacters, 1));
					gPage.setStatus(received.mName + " has a gift for you! It comes while you play.", rgb(0xffe060));
					gearsounds::play(Sound::GIFT);
				}
				notificationlight::pulse(notificationlight::Color::PINK);
				gNewsTime = 5.0f;
			}

			Mailbox::Delivery delivery;
			if (friends::takeDelivery(delivery) && delivery.mMessage.mKind == Message::Kind::GIFT)
			{
				const std::string name = gPage.getNameOf(delivery.mBy);
				gPage.setStatus(delivery.mArrived ? (name + " got your gift!") : (name + " was gone, the gift is back."), delivery.mArrived ? rgb(0x80ffa0) : rgb(0xffb0a0));
				if (delivery.mArrived)
					gearsounds::play(Sound::ARRIVED);
			}

			gNewsTime = std::max(gNewsTime - timeElapsed, 0.0f);
			const bool blink = std::fmod(gNewsTime, 0.5f) > 0.25f;
			bottomscreen::setGearLight((gNewsTime > 0.0f && blink) ? bottomscreen::GearLight::NEWS : (friends::getVisibility() == Visibility::OFF) ? bottomscreen::GearLight::OFF :
									   (nearby > 0) ? bottomscreen::GearLight::FRIENDS : bottomscreen::GearLight::ON);

			if (!gPopups.empty())
			{
				gPopupTime += timeElapsed;
				// A bit shorter if there are more
				if (gPopupTime >= ((gPopups.size() > 1) ? POPUP_TIME * 0.6f : POPUP_TIME))
				{
					gPopups.erase(gPopups.begin());
					gPopupTime = 0.0f;
				}
			}
		}

		void render(Drawer& drawer, int width)
		{
			if (gPopups.empty())
				return;
			const Popup& popup = gPopups.front();
			const float length = (gPopups.size() > 1) ? POPUP_TIME * 0.6f : POPUP_TIME;
			const float in = saturate(gPopupTime / 0.18f);
			const float out = saturate((length - gPopupTime) / 0.18f);
			const float shown = in * out;
			const float alpha = shown;

			// A card at the top right, slanted like the menus'
			const int textX = (popup.mFace >= 0) ? 34 : 12;
			const int cardWidth = std::max(global::mOxyfontSmall.getWidth(popup.mName), global::mOxyfontSmall.getWidth(popup.mText)) + textX + 16;
			const int cardHeight = 30;
			const int x = width - cardWidth + roundToInt((1.0f - shown) * 40.0f);
			const int y = 8;
			for (int k = 0; k < cardHeight; ++k)
			{
				const int slant = (cardHeight - 1 - k) / 3;
				drawer.drawRect(Recti(x - 10 + slant, y + k, cardWidth + 60, 1), (k < 2) ? Color(1.0f, 0.82f, 0.13f, alpha) : Color(0.08f, 0.12f, 0.32f, alpha * 0.92f));
			}
			if (popup.mFace >= 0)
			{
				FacePicture& face = getFacePicture(popup.mFace);
				if (!face.mHasTexture)
				{
					face.mHasTexture = true;
					Bitmap& bitmap = face.mTexture.accessBitmap();
					bitmap.create(FACE_SIZE, FACE_SIZE, 0);
					memcpy(bitmap.getData(), face.mPixels.data(), face.mPixels.size() * 4);
					face.mTexture.bitmapUpdated();
				}
				// It hops in
				const float hop = std::fabs(std::sin(std::min(gPopupTime * 7.0f, 6.2831853f))) * 4.0f;
				drawer.drawRect(Recti(x + 5, y + 4 - roundToInt(hop), FACE_SIZE, FACE_SIZE), face.mTexture, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			drawer.printText(global::mOxyfontSmall, Recti(x + textX, y + 5, 0, 10), popup.mName, 1, Color(1.0f, 0.88f, 0.35f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(x + textX, y + 17, 0, 10), popup.mText, 1, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
