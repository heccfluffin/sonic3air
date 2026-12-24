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
#include "sonic3air/menu/N3DSGearBank.h"
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSEmotes.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSLiveRace.h"
#include "sonic3air/data/N3DSPranks.h"
#include "sonic3air/data/SharedDatabase.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSPassersby.h"
#include "oxygen/platform/3ds/N3DSPixelFont.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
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

			const Recti TITLE_RECT(0, 0, 320, 26);
			const Recti BACK_RECT(248, 204, 66, 30);
			// Main screen
			const Recti FIELD_RECT(0, 26, 320, 150);
			const Recti THEME_RECT(6, 204, 62, 30);
			const Recti BANK_RECT(224, 176, 90, 24);
			// Friends
			const Recti RADAR_RECT(6, 30, 118, 118);
			const Recti LIST_RECT(128, 30, 186, 118);
			const Recti PAGE_RECT(276, 33, 34, 13);
			const Recti RACE_THEM_RECT(238, 170, 76, 28);
			// Race
			const Recti ACT_RECT(6, 30, 308, 46);
			const Recti PREVIOUS_ACT_RECT(6, 30, 44, 46);
			const Recti NEXT_ACT_RECT(270, 30, 44, 46);
			const Recti RACE_STATUS_RECT(6, 178, 308, 15);
			const Recti INVITE_RECT(6, 204, 236, 30);
			const Recti ACCEPT_RECT(6, 204, 116, 30);
			const Recti DECLINE_RECT(126, 204, 116, 30);
			// Log
			const Recti PEOPLE_RECT(6, 30, 150, 170);
			const Recti CARD_RECT(162, 30, 152, 170);
			const Recti PREVIOUS_PEOPLE_RECT(6, 204, 46, 30);
			const Recti NEXT_PEOPLE_RECT(110, 204, 46, 30);

			// Ring Bank
			const Recti TANK_RECT(8, 30, 90, 146);
			const Recti ROBOTNIK_RECT(98, 30, 92, 146);
			const Recti PRIZE_RECT(192, 30, 122, 146);

			const uint32 WARNING_COLOR = rgb(0xffb0a0);
			const uint32 GOLD_COLOR = rgb(0xffc828);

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
					case Activity::RACING:			 text = "In a race";  break;
					default:						 text = "In the menus";  break;
				}
				return note.mHasMods ? (text + " (mods)") : text;
			}

			std::string formatNumber(uint64 number)		// With commas
			{
				std::string text = std::to_string(number);
				for (int k = (int)text.length() - 3; k > 0; k -= 3)
					text.insert((size_t)k, ",");
				return text;
			}

			const char* const CHARACTER_NAMES[3] = { "SONIC", "TAILS", "KNUCKLES" };


			class GearPage : public bottomscreen::Page
			{
			public:
				bool mWantsToClose = false;

			public:
				void reset()
				{
					mWantsToClose = false;
					mPressed = Button();
					mStatusTime = 0.0f;
					mView = View::HOME;
					mPrankRow = false;
					mEverything = true;
					mTheme = clamp(friends::getGearTheme(), 0, NUM_THEMES - 1);
					if (!ringbank::hasTheme(mTheme))
						mTheme = 0;
					mDraw.makeBackground(getTheme(mTheme));
				}

				void release()
				{
					mDraw.freeBackground();
					mRadar = std::vector<uint32>();
					mAngles = std::vector<uint8>();
					mBank.release();
				}

				void setStatus(const std::string& text, uint32 color, float seconds = 4.0f)
				{
					mStatus = text;
					mStatusColor = color;
					mStatusTime = seconds;
				}

				std::string getNameOf(uint64 id) const
				{
					const Friend* other = findFriend(id);
					return (nullptr != other) ? other->mNote.mName : std::string("Your friend");
				}

				void updateFriends(float timeElapsed)
				{
					mTime += timeElapsed;
					mStatusTime = std::max(mStatusTime - timeElapsed, 0.0f);
					mFriendsTime -= timeElapsed;
					if (mFriendsTime > 0.0f)
						return;
					mFriendsTime = 0.25f;
					std::vector<Friend> friends = friends::getFriends();
					mFriends.swap(friends);
					if (mSelected != 0 && nullptr == findFriend(mSelected))
						mSelected = 0;
					mPage = clamp(mPage, 0, getNumPages() - 1);

					// For the log
					const uint64 now = friends::getTime();
					for (const Friend& other : mFriends)
					{
						if (now > other.mLastSeen + 10000 || other.mNote.mId == 0)
							continue;
						const passersby::Meeting meeting = passersby::onSeen(other.mNote);
						const uint32 newRings = other.mNote.mHasBank ? ringbank::onFriend(other.mNote.mId, other.mNote.mRings) : 0;
						if (meeting == passersby::Meeting::FIRST)
							addPopup(other.mNote.mName, "Nice to meet you!", getFaceIndex(other.mNote.mCharacters, 0));
						else if (meeting == passersby::Meeting::AGAIN)
							addPopup(other.mNote.mName, String(0, "is here again! You met %d times.", (int)passersby::get().find(other.mNote.mId)->mMeetings).toStdString(), getFaceIndex(other.mNote.mCharacters, 0));
						if (newRings >= 50)
							addPopup(other.mNote.mName, "brought " + formatNumber(newRings) + " rings for the Ring Bank!", getFaceIndex(other.mNote.mCharacters, 1));
					}
				}

				bool isBankOpen() const  { return mView == View::BANK; }

				int countNearby() const
				{
					int count = 0;
					for (const Friend& other : mFriends)
						count += friends::List::isNearby(other, friends::getTime()) ? 1 : 0;
					return count;
				}

				virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
				{
					mDraw.setPixels((uint32*)canvas);
					mNow = friends::getTime();
					mRace = friends::getRace();
					makeButtons();
					handleTouch(touch);
					if (mWantsToClose)
						return Area();
					makeButtons();			// Something may have changed

					mArea = Area();
					if (everything || mEverything)
					{
						mEverything = false;
						for (uint64& shown : mShown)
							shown = 0;
						mRadar.clear();
						mAnimationTime = -1.0f;
						mDraw.drawBackground(Recti(0, 0, WIDTH, HEIGHT));
						join(mArea, Recti(0, 0, WIDTH, HEIGHT));
					}
					drawTitle();
					const bool animate = (mTime >= mAnimationTime + 1.0f / 15.0f || mTime < mAnimationTime || mAnimationTime < 0.0f);
					switch (mView)
					{
						case View::HOME:	 drawHome(animate);  break;
						case View::FRIENDS:	 drawFriends(animate);  break;
						case View::RACE:	 drawRace();  break;
						case View::LOG:		 drawLog();  break;
						case View::BANK:	 drawBank(animate);  break;
					}
					if (animate)
						mAnimationTime = mTime;
					return mArea;
				}

			private:
				enum class View { HOME, FRIENDS, RACE, LOG, BANK };

				enum class Action
				{
					NONE, BACK, VIEW, THEME, POWER,											// Home
					ROW, NEXT_PAGE, RADAR, EMOTE, GIFT, PRANKS, PRANK, RACE_THEM,			// Friends
					PREVIOUS_ACT, NEXT_ACT, CHARACTER, RIVAL, INVITE, ACCEPT, DECLINE, CANCEL, GIVE_UP,		// Race
					PERSON, PREVIOUS_PEOPLE, NEXT_PEOPLE,									// Log
					KICK, WEAR, PRIZE_OK													// Ring Bank
				};
				struct Button
				{
					Action mAction = Action::NONE;
					int mIndex = 0;
					Recti mRect;
				};

				enum class RaceStep { SETUP, INVITED, WAITING, RUNNING };

				// What's drawn on its own when it changes
				enum Part { TITLE = 0, FIELD, STATUS, BOTTOM, BACK, LIST, EMOTES, GIFTS, SIDE, UPPER, MIDDLE, LOWER, _NUM_PARTS };

				static const int FLOWER_STEP_X = 27;
				static const int FLOWER_STEP_Y = 31;
				static const int NUM_PEOPLE_ROWS = 6;
				static const int NUM_RIVALS = 3;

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

				inline bool isNearby(const Friend& other) const  { return friends::List::isNearby(other, mNow); }
				inline int getNumPages() const		 { return std::max(((int)mFriends.size() + MAX_ROWS - 1) / MAX_ROWS, 1); }
				inline int getNumPeoplePages() const { return std::max(((int)passersby::get().getPeople().size() + NUM_PEOPLE_ROWS - 1) / NUM_PEOPLE_ROWS, 1); }
				inline bool isPressed(Action action, int index = 0) const  { return mPressed.mAction == action && mPressed.mIndex == index; }
				inline const Theme& theme() const	 { return getTheme(mTheme); }
				inline uint32 getNeon(View view) const  { return (view == View::FRIENDS) ? theme().mFriends : (view == View::RACE) ? theme().mRace : (view == View::LOG) ? theme().mLog : (view == View::BANK) ? GOLD_COLOR : theme().mLine; }

				// The chosen friend, or the only one there is; 0 if it isn't clear who
				uint64 getGiftTarget() const
				{
					if (mSelected != 0)
					{
						const Friend* other = findFriend(mSelected);
						return (nullptr != other && isNearby(*other) && other->mNote.mTakesMessages) ? mSelected : 0;
					}
					uint64 only = 0;
					for (const Friend& other : mFriends)
					{
						if (!isNearby(other) || !other.mNote.mTakesMessages)
							continue;
						if (only != 0)
							return 0;
						only = other.mNote.mId;
					}
					return only;
				}

				std::vector<const Friend*> getRivals() const
				{
					std::vector<const Friend*> rivals;
					for (const Friend& other : mFriends)
					{
						if (isNearby(other) && other.mNote.mCanRace && rivals.size() < NUM_RIVALS)
							rivals.push_back(&other);
					}
					// The chosen one always has a place
					const Friend* chosen = findFriend(mSelected);
					if (nullptr != chosen && isNearby(*chosen) && chosen->mNote.mCanRace && std::find(rivals.begin(), rivals.end(), chosen) == rivals.end())
						rivals.back() = chosen;
					return rivals;
				}

				const Friend* getRival() const
				{
					const std::vector<const Friend*> rivals = getRivals();
					for (const Friend* rival : rivals)
					{
						if (rival->mNote.mId == mSelected)
							return rival;
					}
					return (rivals.size() == 1) ? rivals[0] : nullptr;
				}

				RaceStep getRaceStep() const
				{
					if (liverace::isInAct())
						return RaceStep::RUNNING;
					if (liverace::isActive())
						return RaceStep::WAITING;
					return (mRace.mState == racetalk::State::IDLE) ? RaceStep::SETUP : (mRace.mState == racetalk::State::INVITED) ? RaceStep::INVITED : RaceStep::WAITING;
				}

				std::string getActText(uint8 index) const
				{
					uint8 zone = 0;
					uint8 act = 0;
					chaos::getAct(index, zone, act);
					return getZoneText(zone, act);
				}

				static Vec2i getFlowerCenter(int flower)	{ return Vec2i(52 + flower * 108, 98); }
				static Vec2i getPetal(int flower, int petal)		// Clockwise, from the top
				{
					static const int STEPS[6][2] = { { 0, -2 }, { 1, -1 }, { 1, 1 }, { 0, 2 }, { -1, 1 }, { -1, -1 } };		// In columns and half rows
					return getFlowerCenter(flower) + Vec2i(STEPS[petal][0] * FLOWER_STEP_X, STEPS[petal][1] * FLOWER_STEP_Y / 2);
				}
				static Recti getLabelRect(int flower)		{ return Recti(4 + flower * 108, 150, 96, 20); }
				static Recti getPowerRect(int index)		{ return Recti(76 + index * 56, 204, 54, 30); }
				static Recti getRowRect(int row)			{ return Recti(LIST_RECT.x + 3, LIST_RECT.y + 1 + row * 29, LIST_RECT.width - 6, 29); }
				static Recti getEmoteRect(int emote)		{ return Recti(6 + emote * 38, 170, 36, 28); }
				static Recti getPrankRect(int prank)		{ return Recti(6 + prank * 76 / 3, 170, 24, 28); }
				static Recti getGiftRect(int gift)			{ return Recti(6 + gift * 76, 202, 74, 32); }
				static Recti getCharacterRect(int index, int y)		{ return Recti(6 + index * 104, y, 100, 36); }
				static Recti getRivalRect(int index)		{ return Recti(6 + index * 104, 124, 100, 44); }
				static Recti getPersonRect(int row)			{ return Recti(PEOPLE_RECT.x + 3, PEOPLE_RECT.y + 1 + row * 28, PEOPLE_RECT.width - 6, 28); }

				// ----- Touch -----

				void addButton(Action action, int index, const Recti& rect)
				{
					Button button;
					button.mAction = action;
					button.mIndex = index;
					button.mRect = rect;
					mButtons.push_back(button);
				}

				void makeButtons()
				{
					mButtons.clear();
					addButton(Action::BACK, 0, BACK_RECT);
					switch (mView)
					{
						case View::HOME:
						{
							for (int k = 0; k < 3; ++k)
								addButton(Action::VIEW, k, Recti(k * 108 - 2, 34, 108, 140));
							addButton(Action::VIEW, (int)View::BANK - 1, Recti(BANK_RECT.x, BANK_RECT.y - 1, WIDTH - BANK_RECT.x, BANK_RECT.height + 3));
							addButton(Action::THEME, 0, THEME_RECT);
							for (int k = 0; k < 3; ++k)
								addButton(Action::POWER, k, getPowerRect(k));
							break;
						}

						case View::FRIENDS:
						{
							addButton(Action::RADAR, 0, RADAR_RECT);
							if (getNumPages() > 1)
								addButton(Action::NEXT_PAGE, 0, Recti(PAGE_RECT.x - 8, PAGE_RECT.y - 4, PAGE_RECT.width + 12, PAGE_RECT.height + 8));
							for (int k = 0; k < MAX_ROWS && mPage * MAX_ROWS + k < (int)mFriends.size(); ++k)
								addButton(Action::ROW, k, getRowRect(k));
							for (int k = 0; k < (mPrankRow ? (int)friends::NUM_PRANKS : (int)friends::NUM_EMOTES); ++k)
								addButton(mPrankRow ? Action::PRANK : Action::EMOTE, k, mPrankRow ? getPrankRect(k) : getEmoteRect(k));
							for (int k = 0; k < friends::NUM_GIFTS; ++k)
								addButton(Action::GIFT, k, getGiftRect(k));
							addButton(Action::PRANKS, 0, getGiftRect(friends::NUM_GIFTS));
							addButton(Action::RACE_THEM, 0, RACE_THEM_RECT);
							break;
						}

						case View::RACE:
						{
							const RaceStep step = getRaceStep();
							if (step == RaceStep::SETUP)
							{
								addButton(Action::PREVIOUS_ACT, 0, PREVIOUS_ACT_RECT);
								addButton(Action::NEXT_ACT, 0, NEXT_ACT_RECT);
								for (int k = 0; k < (int)getRivals().size(); ++k)
									addButton(Action::RIVAL, k, getRivalRect(k));
								addButton(Action::INVITE, 0, INVITE_RECT);
							}
							if (step == RaceStep::SETUP || step == RaceStep::INVITED)
							{
								for (int k = 0; k < 3; ++k)
									addButton(Action::CHARACTER, k, getCharacterRect(k, (step == RaceStep::SETUP) ? 82 : 128));
							}
							if (step == RaceStep::INVITED)
							{
								addButton(Action::ACCEPT, 0, ACCEPT_RECT);
								addButton(Action::DECLINE, 0, DECLINE_RECT);
							}
							if (step == RaceStep::WAITING)
								addButton(Action::CANCEL, 0, INVITE_RECT);
							if (step == RaceStep::RUNNING)
								addButton(Action::GIVE_UP, 0, INVITE_RECT);
							break;
						}

						case View::LOG:
						{
							for (int k = 0; k < NUM_PEOPLE_ROWS && mPeoplePage * NUM_PEOPLE_ROWS + k < (int)passersby::get().getPeople().size(); ++k)
								addButton(Action::PERSON, k, getPersonRect(k));
							if (getNumPeoplePages() > 1)
							{
								addButton(Action::PREVIOUS_PEOPLE, 0, PREVIOUS_PEOPLE_RECT);
								addButton(Action::NEXT_PEOPLE, 0, NEXT_PEOPLE_RECT);
							}
							break;
						}

						case View::BANK:
						{
							const bool theme = (mBank.hasPrize() && mBank.getLastPrize().mKind == ringbank::Prize::Kind::THEME);
							if (theme)
								addButton(Action::WEAR, 0, ACCEPT_RECT);
							if (mBank.hasPrize())
							{
								addButton(Action::PRIZE_OK, 0, theme ? DECLINE_RECT : INVITE_RECT);
							}
							else
							{
								// The machine itself works as well, of course
								addButton(Action::KICK, 0, INVITE_RECT);
								addButton(Action::KICK, 1, TANK_RECT);
							}
							break;
						}
					}
				}

				Button findButton(const Vec2i& position) const
				{
					for (const Button& button : mButtons)
					{
						if (button.mRect.contains(position))
							return button;
					}
					return Button();
				}

				void handleTouch(const Touch& touch)
				{
					const Vec2i position(touch.mX, touch.mY);
					if (touch.mDown)
					{
						mPressed = mTouched = findButton(position);
					}
					else if (touch.mHeld)
					{
						// Sliding off cancels
						const Button button = findButton(position);
						mPressed = (button.mAction == mTouched.mAction && button.mIndex == mTouched.mIndex) ? mTouched : Button();
					}
					else
					{
						const Button released = mPressed;
						mPressed = mTouched = Button();
						if (touch.mReleased && released.mAction != Action::NONE)
							onTapped(released, position);
					}
				}

				void openView(View view)
				{
					mView = view;
					mEverything = true;
					mStatusTime = 0.0f;
					mPrankRow = false;
					mArmed = -1;
					if (view == View::BANK)
						mBank.open();
					gearsounds::play((view == View::HOME) ? Sound::CLOSE : Sound::PAGE);
				}

				void refuse(const std::string& why)
				{
					gearsounds::play(Sound::REFUSED);
					setStatus(why, WARNING_COLOR);
				}

				void onTapped(const Button& button, const Vec2i& position)
				{
					const int index = button.mIndex;
					const int armed = mArmed;
					mArmed = -1;
					switch (button.mAction)
					{
						case Action::BACK:
						{
							if (mView != View::HOME)
							{
								openView(View::HOME);
								break;
							}
							gearsounds::play(Sound::CLOSE);
							mWantsToClose = true;
							break;
						}

						case Action::VIEW:
							openView((View)(index + 1));
							break;

						case Action::THEME:
						{
							do
								mTheme = (mTheme + 1) % NUM_THEMES;
							while (!ringbank::hasTheme(mTheme));
							setTheme(mTheme);
							gearsounds::play(Sound::TAP);
							setStatus(std::string("Theme: ") + theme().mName, rgb(0xffffff));
							break;
						}

						case Action::POWER:
						{
							const Visibility next = (Visibility)index;
							const bool same = (next == friends::getVisibility());
							if (!same)
								friends::setVisibility(next);
							gearsounds::play(same ? Sound::TAP : (next == Visibility::OFF) ? Sound::POWER_OFF : (next == Visibility::LIVE) ? Sound::POWER_ON : Sound::TAP);
							setStatus((next == Visibility::LIVE) ? "LIVE: always looking for friends. Uses more battery." :
									  (next == Visibility::SAVER) ? "SAVER: looks for friends every 2 minutes only." : "OFF: nobody sees you, and you see nobody.", rgb(0xffffff), 5.0f);
							break;
						}

						case Action::NEXT_PAGE:
							mPage = (mPage + 1) % getNumPages();
							gearsounds::play(Sound::TAP);
							break;

						case Action::ROW:
						{
							const size_t k = (size_t)(mPage * MAX_ROWS + index);
							if (k < mFriends.size())
								select(mFriends[k].mNote.mId);
							break;
						}

						case Action::RADAR:
						{
							// The closest one to the finger
							uint64 closest = 0;
							int best = 18 * 18;
							for (const Friend& other : mFriends)
							{
								const Vec2i difference = getPlace(other.mNote.mId) + Vec2i(RADAR_RECT.x, RADAR_RECT.y) - position;
								const int distance = difference.x * difference.x + difference.y * difference.y;
								if (distance < best && isNearby(other))
								{
									best = distance;
									closest = other.mNote.mId;
								}
							}
							if (closest != 0)
								select(closest);
							break;
						}

						case Action::EMOTE:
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

						case Action::GIFT:
						{
							const uint64 target = findTarget();
							if (target == 0)
								break;
							const uint64 wait = friends::getGiftWait(target);
							if (wait > 0 || !friends::sendGift((uint8)index, target))
							{
								refuse((wait > 0) ? String(0, "Tails is still on his way. Next gift in %d:%02d.", (int)(wait / 60000), (int)(wait / 1000 % 60)).toStdString() : std::string("Too much is on its way already."));
								break;
							}
							gearsounds::play(Sound::TAKE_OFF);
							setStatus("Tails takes off with your gift for " + getNameOf(target) + "!", rgb(0xffe060));
							break;
						}

						case Action::PRANKS:
							mPrankRow = !mPrankRow;
							gearsounds::play(Sound::TAP);
							if (mPrankRow)
								setStatus("Pick a prank! They're harmless, promise.", rgb(0xffe060));
							else
								mStatusTime = 0.0f;
							break;

						case Action::PRANK:
						{
							if (!ringbank::hasPrank(index))
							{
								refuse("Locked: a prize of the Ring Bank, at " + formatNumber(ringbank::getPrize((uint32)ringbank::findPrize(ringbank::Prize::Kind::PRANK, index)).mRings) + " rings.");
								break;
							}
							if (armed != index)
							{
								// The first tap tells what it is
								mArmed = index;
								gearsounds::play(Sound::TAP);
								setStatus(std::string(pranks::getName((uint8)index)) + ": " + pranks::getDescription((uint8)index) + ". Tap again to send!", rgb(0xffffff), 8.0f);
								break;
							}
							const uint64 target = findTarget();
							if (target == 0)
								break;
							const Friend* other = findFriend(target);
							if (nullptr != other && !other->mNote.mTakesPranks)
							{
								refuse(other->mNote.mName + (other->mNote.mCanRace ? " doesn't want any pranks." : " needs a newer build for pranks."));
								break;
							}
							if (nullptr != other && ((index >= friends::PRANK_RAIN && !other->mNote.mHasBank) || (index == friends::PRANK_WARP && !other->mNote.mTakesWarps)))
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							const uint64 wait = friends::getPrankWait(target);
							if (wait > 0 || !friends::sendPrank((uint8)index, target))
							{
								refuse((wait > 0) ? String(0, "Let them calm down first. Next prank in %d:%02d.", (int)(wait / 60000), (int)(wait / 1000 % 60)).toStdString() : std::string("Too much is on its way already."));
								break;
							}
							gearsounds::play(Sound::SEND);
							setStatus("Hehe... that's on its way to " + getNameOf(target) + ".", rgb(0xffe060));
							break;
						}

						case Action::RACE_THEM:
							openView(View::RACE);
							break;

						case Action::PREVIOUS_ACT:
						case Action::NEXT_ACT:
						{
							const int count = chaos::getNumActs();
							mAct = (mAct + ((button.mAction == Action::NEXT_ACT) ? 1 : count - 1)) % count;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::CHARACTER:
							liverace::setCharacter((uint8)(index + 1));
							gearsounds::play(Sound::TAP);
							break;

						case Action::RIVAL:
						{
							const std::vector<const Friend*> rivals = getRivals();
							if (index < (int)rivals.size())
							{
								mSelected = rivals[index]->mNote.mId;
								gearsounds::play(Sound::TAP);
							}
							break;
						}

						case Action::INVITE:
						{
							if (!canSend())
								break;
							const Friend* rival = getRival();
							if (nullptr == rival)
							{
								refuse(getRivals().empty() ? "They need build b120 or newer to race." : "Against whom? Tap a friend first.");
								break;
							}
							if (rival->mNote.mActivity == Activity::RACING || !friends::inviteToRace(rival->mNote.mId, (uint8)mAct))
							{
								refuse("That doesn't work right now. Try again in a moment.");
								break;
							}
							gearsounds::play(Sound::SEND);
							break;
						}

						case Action::ACCEPT:
							gearsounds::play(Sound::ARRIVED);
							friends::answerRace(true);
							break;

						case Action::DECLINE:
							gearsounds::play(Sound::CLOSE);
							friends::answerRace(false);
							setStatus("Maybe later, then.", rgb(0xffffff));
							break;

						case Action::CANCEL:
							gearsounds::play(Sound::CLOSE);
							friends::cancelRace();
							liverace::cancel();
							break;

						case Action::GIVE_UP:
						{
							if (liverace::getView().mPhase == liverace::Phase::FINISHED)
							{
								liverace::leave();
								break;
							}
							if (armed != 100)
							{
								mArmed = 100;
								gearsounds::play(Sound::REFUSED);
								setStatus("Really? Tap again to give up.", WARNING_COLOR);
								break;
							}
							liverace::cancel();
							break;
						}

						case Action::PERSON:
						{
							const size_t k = (size_t)(mPeoplePage * NUM_PEOPLE_ROWS + index);
							const std::vector<passersby::Person>& people = passersby::get().getPeople();
							if (k < people.size())
								mPerson = (mPerson == people[k].mId) ? 0 : people[k].mId;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::PREVIOUS_PEOPLE:
						case Action::NEXT_PEOPLE:
							mPeoplePage = (mPeoplePage + ((button.mAction == Action::NEXT_PEOPLE) ? 1 : getNumPeoplePages() - 1)) % getNumPeoplePages();
							gearsounds::play(Sound::TAP);
							break;

						case Action::KICK:
						{
							if (!ringbank::isFull())
							{
								refuse("Robotnik: Hands off! It isn't even full yet!");
								break;
							}
							mStatusTime = 0.0f;
							if (mBank.kick())
							{
								RMX_LOG_INFO("Ring Bank: prize " << ringbank::get().getNumTaken() << ", " << BankMachine::getName(mBank.getLastPrize()));
								gearsounds::play(Sound::PRANK);
								gearsounds::play(Sound::WIN);
								notificationlight::pulse(notificationlight::Color::PINK);
							}
							else
							{
								gearsounds::play(Sound::KICK);
							}
							break;
						}

						case Action::WEAR:
							setTheme(mBank.getLastPrize().mValue);
							mBank.closePrize();
							gearsounds::play(Sound::ARRIVED);
							break;

						case Action::PRIZE_OK:
							mBank.closePrize();
							gearsounds::play(Sound::TAP);
							break;

						default:
							break;
					}
				}

				void setTheme(int newTheme)
				{
					mTheme = newTheme;
					friends::setGearTheme(mTheme);
					mDraw.makeBackground(theme());
					mEverything = true;
				}

				void select(uint64 id)
				{
					mSelected = (mSelected == id) ? 0 : id;
					gearsounds::play(Sound::TAP);
				}

				bool canSend()
				{
					if (friends::getVisibility() == Visibility::OFF)
						refuse("The Gear is off. Turn it on in its main screen.");
					else if (countNearby() == 0)
						refuse("Nobody's nearby right now.");
					else
						return true;
					return false;
				}

				uint64 findTarget()		// 0 if that's not possible, after saying why
				{
					if (!canSend())
						return 0;
					const uint64 target = getGiftTarget();
					if (target == 0)
					{
						const Friend* other = findFriend(mSelected);
						refuse((nullptr == other) ? std::string("Who is it for? Tap a friend first.") :
							   other->mNote.mTakesMessages ? (other->mNote.mName + " isn't nearby any more.") : (other->mNote.mName + " needs a newer build for that."));
					}
					return target;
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

				// True if this part has to be drawn again, on a fresh background
				bool begin(Part part, const Recti& rect, uint64 hash)
				{
					hash = hash * 31 + 1;
					if (mShown[part] == hash)
						return false;
					mShown[part] = hash;
					mDraw.drawBackground(rect);
					join(mArea, rect);
					return true;
				}

				uint64 getPressedHash(Action first, Action last) const
				{
					return (mPressed.mAction >= first && mPressed.mAction <= last) ? ((uint64)mPressed.mAction * 100 + (uint64)mPressed.mIndex + 1) * 1000003 : 0;
				}

				// A panel to press, with a text
				void drawTextButton(const Recti& rect, const std::string& text, uint32 neon, bool pressed, bool enabled = true, int corners = Canvas::SLANTED)
				{
					mDraw.drawPanel(rect, enabled ? neon : mix(neon, rgb(0x505868), 190), pressed ? 256 : enabled ? 110 : 40, 7, corners);
					mDraw.drawLabel(Recti(rect.x, rect.y + (pressed ? 1 : 0), rect.width, rect.height), text, enabled ? rgb(0xffffff) : rgb(0x9098a8));
				}

				void drawTitle()
				{
					const profile::LocalTime local = profile::getLocalTime();
					bool charging = false;
					const int battery = bottomscreen::getBattery(charging);
					const bool on = (friends::getVisibility() != Visibility::OFF);
					const bool broken = on && (friends::isUnavailable() || friends::isBlocked());
					const int bars = (!on || broken) ? 0 : std::min(countNearby() + 1, 4);
					if (!begin(TITLE, TITLE_RECT, (uint64)local.mHour * 60 + local.mMinute + (uint64)(battery + 1) * 10000 + (charging ? 100000 : 0) + (uint64)bars * 1000000 + (broken ? 10000000 : 0) + (on ? 20000000 : 0)))
						return;

					static const char* const NAMES[5] = { "SONIC GEAR", "FRIENDS", "RACE", "LOG", "RING BANK" };
					const uint32 neon = getNeon(mView);
					// The bar in the middle, with a line to each side
					mDraw.fill(Recti(0, 23, WIDTH, 1), mix(rgb(0x000000), neon, 150));
					mDraw.drawPanel(Recti(88, 2, 144, 21), neon, 70, 9, Canvas::ALL);
					for (int side = -1; side <= 1; side += 2)
						mDraw.drawHexagon(160.0f + (float)side * 60.0f, 12.0f, 5.0f, neon, 256, true);
					mDraw.drawLabel(Recti(88, 2, 144, 21), NAMES[(int)mView], rgb(0xffffff));

					const uint32 light = mix(neon, rgb(0xffffff), 120);
					const std::string time = bottomscreen::uses12Hours() ? String(0, "%d:%02d %s", (local.mHour % 12 == 0) ? 12 : (local.mHour % 12), local.mMinute, (local.mHour < 12) ? "AM" : "PM").toStdString() : String(0, "%02d:%02d", local.mHour, local.mMinute).toStdString();
					mDraw.drawLabel(Recti(8, 2, pixelfont::getWidth(time.c_str()), 21), time, light);

					if (battery >= 0)
					{
						const uint32 color = charging ? rgb(0xffc030) : (battery <= 1) ? rgb(0xff5040) : light;
						mDraw.fill(Recti(248, 7, 25, 11), color);
						mDraw.fill(Recti(249, 8, 23, 9), rgb(0x04060c));
						mDraw.fill(Recti(273, 10, 2, 5), color);
						for (int k = 0; k < std::min(battery, 5); ++k)
							mDraw.fill(Recti(251 + k * 4, 10, 3, 5), color);
					}
					// Bars like for a phone: more with more friends
					for (int k = 0; k < 4; ++k)
						mDraw.fill(Recti(287 + k * 6, 16 - k * 3, 4, 3 + k * 3), (k < bars) ? light : mix(rgb(0x000000), light, 60));
					if (broken || !on)
						mDraw.drawText(global::mOxyfontSmall, Recti(282, 3, 12, 10), "x", 5, rgb(0xff6050));
				}

				void drawStatus(const Recti& rect, const std::string& otherwise)
				{
					const std::string& text = (mStatusTime > 0.0f) ? mStatus : otherwise;
					const uint32 color = (mStatusTime > 0.0f) ? mStatusColor : mix(getNeon(mView), rgb(0xffffff), 150);
					if (!begin(STATUS, rect, rmx::getMurmur2_64(text) + color))
						return;
					mDraw.fill(rect, rgb(0x04060c));
					mDraw.fill(Recti(rect.x, rect.y, rect.width, 1), mix(rgb(0x000000), getNeon(mView), 110));
					mDraw.fill(Recti(rect.x, rect.y + rect.height - 1, rect.width, 1), mix(rgb(0x000000), getNeon(mView), 110));
					mDraw.drawText(global::mOxyfontTiny, rect, fitText(global::mOxyfontTiny, text, rect.width - 6), 5, color);
				}

				void drawBack()
				{
					const bool pressed = isPressed(Action::BACK);
					if (!begin(BACK, BACK_RECT, 1 + (pressed ? 1 : 0)))
						return;
					const uint32 neon = theme().mLine;
					mDraw.drawPanel(BACK_RECT, neon, pressed ? 256 : 60, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
					// An arrow that turns around
					const float x = (float)(BACK_RECT.x + 18);
					const float y = (float)(BACK_RECT.y + BACK_RECT.height / 2) + (pressed ? 1.0f : 0.0f);
					const uint32 white = rgb(0xffffff);
					mDraw.drawLine(Vec2f(x - 6.0f, y - 3.0f), Vec2f(x + 5.0f, y - 3.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x + 5.0f, y - 3.0f), Vec2f(x + 7.0f, y), 1.0f, white);
					mDraw.drawLine(Vec2f(x + 7.0f, y), Vec2f(x + 5.0f, y + 4.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x + 5.0f, y + 4.0f), Vec2f(x - 1.0f, y + 4.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x - 6.0f, y - 3.0f), Vec2f(x - 2.0f, y - 7.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x - 6.0f, y - 3.0f), Vec2f(x - 2.0f, y + 1.0f), 1.0f, white);
					mDraw.drawLabel(Recti(BACK_RECT.x + 28, BACK_RECT.y + (pressed ? 1 : 0), BACK_RECT.width - 32, BACK_RECT.height), (mView == View::HOME) ? "EXIT" : "BACK", white);
				}

				void drawFace(uint8 characters, int x, int y, int strength = 256, uint8 emote = 5)		// The one with the smirk
				{
					mDraw.drawPicture(getFacePicture(getFaceIndex(characters, emote)).mPixels.data(), FACE_SIZE, x, y, strength);
				}

				// ----- Main screen -----

				void drawHome(bool animate)
				{
					static const char* const NAMES[3] = { "FRIENDS", "RACE", "LOG" };
					static const Icon ICONS[3] = { Icon::FRIENDS, Icon::RACE, Icon::LOG };
					const uint32 neons[3] = { theme().mFriends, theme().mRace, theme().mLog };
					const std::vector<passersby::Person>& people = passersby::get().getPeople();

					// Whose faces are in the petals: who's nearby, and who was met last
					int faces[3][6];
					uint64 hash = getPressedHash(Action::VIEW, Action::VIEW);
					for (int flower = 0; flower < 3; ++flower)
					{
						for (int k = 0; k < 6; ++k)
							faces[flower][k] = -1;
					}
					int count = 0;
					for (const Friend& other : mFriends)
					{
						if (isNearby(other) && count < 6)
							faces[0][count++] = getFaceIndex(other.mNote.mCharacters, 5);
					}
					for (int k = 0; k < std::min((int)people.size(), 6); ++k)
						faces[2][k] = getFaceIndex(people[k].mCharacters, 5);
					for (int k = 0; k < 6; ++k)
						hash = hash * 31 + (uint64)(faces[0][k] + 1) * 101 + (uint64)(faces[2][k] + 1);
					const bool fresh = begin(FIELD, FIELD_RECT, hash);
					if (fresh)
					{
						// Empty cells all around
						for (int column = 0; column < 13; ++column)
						{
							for (int row = -1; row < 6; ++row)
							{
								const int x = 52 + (column - 2) * FLOWER_STEP_X;
								const int y = 98 + (row - 2) * FLOWER_STEP_Y + ((column & 1) ? FLOWER_STEP_Y / 2 : 0);
								if (y > FIELD_RECT.y + 4 && y < FIELD_RECT.y + FIELD_RECT.height - 26)
									mDraw.drawHexagon((float)x, (float)y, 17.0f, theme().mLine, 0, false);
							}
						}
						for (int flower = 0; flower < 3; ++flower)
						{
							const bool pressed = isPressed(Action::VIEW, flower);
							for (int k = 0; k < 6; ++k)
							{
								const Vec2i petal = getPetal(flower, k);
								const int face = faces[flower][k];
								mDraw.drawHexagon((float)petal.x, (float)petal.y, 17.0f, neons[flower], pressed ? 256 : (face >= 0) ? 60 : 190, true);
								if (face >= 0)
									mDraw.drawPicture(getFacePicture(face).mPixels.data(), FACE_SIZE, petal.x - 12, petal.y - 12);
							}
							mDraw.drawPanel(getLabelRect(flower), neons[flower], pressed ? 256 : 50, 6, Canvas::ALL);
							mDraw.drawLabel(getLabelRect(flower), NAMES[flower], rgb(0xffffff));
						}
					}

					if (animate || fresh)
					{
						// The middle of each breathes. An invitation runs around the race's
						const bool invited = (mRace.mState == racetalk::State::INVITED);
						for (int flower = 0; flower < 3; ++flower)
						{
							const Vec2i center = getFlowerCenter(flower);
							const float glow = 0.5f + 0.5f * std::sin(mTime * ((invited && flower == 1) ? 9.0f : 2.4f) - (float)flower * 1.1f);
							const int lit = isPressed(Action::VIEW, flower) ? 256 : (30 + (int)(glow * 70.0f));
							mDraw.drawHexagon((float)center.x, (float)center.y, 17.0f, mix(neons[flower], rgb(0xffffff), 60), lit, true);
							mDraw.drawIcon(ICONS[flower], center.x - 8, center.y - 8);
							join(mArea, Recti(center.x - 18, center.y - 16, 37, 33));
						}
						if (invited)
						{
							const int runner = (int)(mTime * 9.0f) % 6;
							for (int k = 0; k < 6; ++k)
							{
								const Vec2i petal = getPetal(1, k);
								mDraw.drawHexagon((float)petal.x, (float)petal.y, 17.0f, neons[1], ((k + 6 - runner) % 3 == 0) ? 256 : 50, true);
								join(mArea, Recti(petal.x - 18, petal.y - 16, 37, 33));
							}
							mShown[FIELD] = 0;		// Back to normal afterwards
						}
					}

					const int nearby = countNearby();
					drawStatus(Recti(6, 180, 212, 16), (mRace.mState == racetalk::State::INVITED) ? (mRace.mPartnerName + " wants to race! Tap RACE.") :
												  ((friends::getVisibility() == Visibility::OFF) ? std::string("The Gear is off") : (nearby == 0) ? std::string("Nobody nearby yet") : (nearby == 1) ? std::string("1 friend nearby") : (std::to_string(nearby) + " friends nearby")));
					drawBankButton();

					const Visibility visibility = friends::getVisibility();
					if (begin(BOTTOM, Recti(0, 200, BACK_RECT.x - 2, 40), (uint64)visibility + getPressedHash(Action::THEME, Action::POWER)))
					{
						const bool pressed = isPressed(Action::THEME);
						mDraw.drawPanel(THEME_RECT, theme().mLine, pressed ? 256 : 60, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						for (int k = 0; k < 3; ++k)
							mDraw.drawHexagon((float)(THEME_RECT.x + 18 + k * 12), (float)(THEME_RECT.y + ((k == 1) ? 19 : 12)), 7.0f, neons[k], 256, true);

						static const char* const POWER_NAMES[3] = { "OFF", "SAVER", "LIVE" };
						const uint32 colors[3] = { rgb(0x8890a8), rgb(0xffd020), rgb(0x40f080) };
						for (int k = 0; k < 3; ++k)
						{
							const Recti rect = getPowerRect(k);
							const bool chosen = ((int)visibility == k);
							mDraw.drawPanel(rect, chosen ? colors[k] : mix(theme().mLine, rgb(0x404858), 170), isPressed(Action::POWER, k) ? 256 : chosen ? 170 : 20, 7, (k == 0) ? (Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT) : (k == 2) ? (Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT) : 0);
							mDraw.drawLabel(rect, POWER_NAMES[k], chosen ? rgb(0xffffff) : rgb(0x98a0b4));
						}
					}
					drawBack();
				}

				void drawBankButton()
				{
					uint64_t rings = 0;
					uint64_t size = 1;
					ringbank::get().getLevel(ringbank::getOwnRings(), rings, size);
					const bool full = (rings >= size);
					const bool pressed = isPressed(Action::VIEW, (int)View::BANK - 1);
					const int width = BANK_RECT.width - 36;
					const int filled = (int)(rings * (uint64)width / size);
					const bool blink = full && std::fmod(mTime, 0.6f) < 0.3f;
					if (!begin(SIDE, BANK_RECT, (uint64)filled + (pressed ? 1000 : 0) + (blink ? 2000 : 0) + (full ? 4000 : 0)))
						return;
					mDraw.drawPanel(BANK_RECT, GOLD_COLOR, pressed ? 256 : blink ? 200 : 50, 6);
					mDraw.drawIcon(Icon::RINGS, BANK_RECT.x + 7, BANK_RECT.y + (pressed ? 5 : 4));
					mDraw.drawLabel(Recti(BANK_RECT.x + 26, BANK_RECT.y + (pressed ? 1 : 0), width, BANK_RECT.height - 5), full ? "FULL!" : "BANK", rgb(0xffffff));
					mDraw.fill(Recti(BANK_RECT.x + 26, BANK_RECT.y + BANK_RECT.height - 7, width, 3), rgb(0x04060c));
					mDraw.fill(Recti(BANK_RECT.x + 26, BANK_RECT.y + BANK_RECT.height - 7, filled, 3), GOLD_COLOR);
				}

				// ----- Friends -----

				void drawFriends(bool animate)
				{
					drawList();
					const uint64 target = getGiftTarget();
					drawEmotes();
					drawGifts(target);
					if (animate)
						drawRadar();
					const int nearby = countNearby();
					const Friend* other = findFriend(mSelected);
					drawStatus(Recti(6, 152, 308, 15), (friends::getVisibility() == Visibility::OFF) ? std::string("The Gear is off") : (nullptr != other) ? ("Everything goes to " + other->mNote.mName) :
													   (nearby == 0) ? std::string("Nobody nearby yet") : (nearby == 1) ? std::string("1 friend nearby") : (std::to_string(nearby) + " friends nearby. Tap one to choose who gets it"));
					if (begin(SIDE, RACE_THEM_RECT, getPressedHash(Action::RACE_THEM, Action::RACE_THEM)))
					{
						const bool pressed = isPressed(Action::RACE_THEM);
						mDraw.drawPanel(RACE_THEM_RECT, theme().mRace, pressed ? 256 : 90, 7);
						mDraw.drawIcon(Icon::RACE, RACE_THEM_RECT.x + 9, RACE_THEM_RECT.y + 6);
						mDraw.drawLabel(Recti(RACE_THEM_RECT.x + 25, RACE_THEM_RECT.y + (pressed ? 1 : 0), RACE_THEM_RECT.width - 30, RACE_THEM_RECT.height), "RACE", rgb(0xffffff));
					}
					drawBack();
				}

				void drawList()
				{
					const Visibility visibility = friends::getVisibility();
					uint64 hash = rmx::getMurmur2_64(String(0, "%d %d %d", mPage, (int)visibility, (int)friends::isUnavailable() + (friends::isBlocked() ? 2 : 0) + (friends::isWirelessOff() ? 4 : 0)));
					if (mFriends.empty())
						hash = hash * 31 + rmx::getMurmur2_64(friends::getRadioReport());
					for (const Friend& other : mFriends)
					{
						const friends::Note& note = other.mNote;
						const bool nearby = isNearby(other);
						hash = hash * 31 + rmx::getMurmur2_64(note.mName) + note.mId * 7 + (uint64)note.mActivity * 1001 + note.mZone * 5003 + note.mAct * 70001 + note.mCharacters * 900001 +
							   (nearby ? 11 : 0) + (note.mHasMods ? 13 : 0) + (nearby ? 0 : ((mNow - other.mLastSeen) / 60000) * 17) + (note.mId == mSelected ? 19 : 0) + (note.mId == team::get().mPartnerId ? 23 : 0);
					}
					if (!begin(LIST, LIST_RECT, hash))
						return;
					const uint32 neon = theme().mFriends;
					mDraw.drawPanel(LIST_RECT, neon, 14, 8);
					if (mFriends.empty())
					{
						// Why there's nobody
						const bool noWireless = (visibility != Visibility::OFF) && (friends::isUnavailable() || friends::isBlocked());
						std::vector<std::string> lines;
						if (visibility == Visibility::OFF)
							lines = { "Friends nearby with", "Sonic 3 A.I.R. show", "up here.", "", "Go BACK and tap LIVE!" };
						else if (friends::isBlocked())
							lines = { "The Internet is in use,", "and a 3DS can't do", "both at once." };
						else if (friends::isWirelessOff())
							lines = { "Wireless is off.", "Turn it on in the", "HOME Menu." };
						else if (noWireless)
							lines = { "No wireless right now.", "The Friends page says", "why: 3DS menu, Friends." };
						else
							lines = { "Looking for friends...", "", "They need the Gear, too,", "or the Friends page.", "", friends::getRadioReport() };
						const int top = LIST_RECT.y + (LIST_RECT.height - (int)lines.size() * 13) / 2;
						for (size_t k = 0; k < lines.size(); ++k)
							mDraw.drawText(global::mOxyfontSmall, Recti(LIST_RECT.x, top + (int)k * 13, LIST_RECT.width, 13), lines[k], 5, noWireless ? WARNING_COLOR : (k == 5) ? rgb(0x8090b8) : (k == 4) ? rgb(0xffe060) : rgb(0xd8e4ff));
						return;
					}

					for (int row = 0; row < MAX_ROWS; ++row)
					{
						const size_t k = (size_t)(mPage * MAX_ROWS + row);
						if (k >= mFriends.size())
							break;
						const Friend& other = mFriends[k];
						const bool nearby = isNearby(other);
						const Recti rect = getRowRect(row);
						if (other.mNote.mId == mSelected)
							mDraw.drawPanel(Recti(rect.x, rect.y + 1, rect.width, rect.height - 1), rgb(0xffd020), 70, 5);
						else if (row > 0)
							mDraw.fill(Recti(rect.x + 6, rect.y, rect.width - 12, 1), mix(rgb(0x000000), neon, 90));
						drawFace(other.mNote.mCharacters, rect.x + 5, rect.y + 3, nearby ? 256 : 90);
						mDraw.drawDisc((float)(rect.x + 28), (float)(rect.y + 24), 3.6f, rgb(0x04060c));
						mDraw.drawDisc((float)(rect.x + 28), (float)(rect.y + 24), 2.4f, nearby ? rgb(0x40f080) : rgb(0x606880));
						const bool partner = (other.mNote.mId == team::get().mPartnerId);
						const bool pageButton = (row == 0 && getNumPages() > 1);
						const int textX = rect.x + 36;
						const int textWidth = rect.width - 41;
						mDraw.drawText(global::mOxyfontSmall, Recti(textX, rect.y + 3, textWidth, 12), fitText(global::mOxyfontSmall, other.mNote.mName, textWidth - (pageButton ? 38 : 0)), 1, !nearby ? rgb(0x9098a8) : partner ? rgb(0xffe060) : rgb(0xffffff));
						const std::string what = nearby ? describe(other.mNote) : String(0, "%d min ago", (int)((mNow - other.mLastSeen) / 60000)).toStdString();
						mDraw.drawText(global::mOxyfontTiny, Recti(textX, rect.y + 16, textWidth, 10), fitText(global::mOxyfontTiny, what, textWidth), 1, nearby ? mix(neon, rgb(0xffffff), 160) : rgb(0x7880a0));
					}
					if (getNumPages() > 1)
					{
						mDraw.drawPanel(PAGE_RECT, neon, 160, 4);
						mDraw.drawText(global::mOxyfontTiny, PAGE_RECT, String(0, "%d/%d >", mPage + 1, getNumPages()).toStdString(), 5, rgb(0xffffff));
					}
				}

				void drawEmotes()
				{
					const Recti all(6, 170, 226, 28);
					if (!begin(EMOTES, all, getPressedHash(Action::EMOTE, Action::PRANK) + (mPrankRow ? 7 : 0) + (uint64)(mArmed + 1) * 11 + (uint64)emotes::getFace(mCharacters) * 1009))
						return;
					for (int k = 0; k < (mPrankRow ? (int)friends::NUM_PRANKS : (int)friends::NUM_EMOTES); ++k)
					{
						const Recti rect = mPrankRow ? getPrankRect(k) : getEmoteRect(k);
						const bool pressed = isPressed(mPrankRow ? Action::PRANK : Action::EMOTE, k);
						if (mPrankRow)
						{
							const bool locked = !ringbank::hasPrank(k);
							mDraw.drawPanel(rect, (mArmed == k) ? rgb(0xffd020) : locked ? rgb(0x707890) : rgb(0xf04838), pressed ? 256 : (mArmed == k) ? 150 : locked ? 20 : 50, 5);
							mDraw.drawIcon(locked ? Icon::LOCK : (Icon)((int)Icon::PRANK_BOX + k), rect.x + 4, rect.y + (pressed ? 7 : 6), locked ? 190 : 256);
						}
						else
						{
							mDraw.drawPanel(rect, theme().mFriends, pressed ? 256 : 60, 6);
							drawFace(mCharacters, rect.x + 6, rect.y + (pressed ? 3 : 2), 256, (uint8)k);
						}
					}
				}

				void drawGifts(uint64 target)
				{
					const uint64 giftWait = (target != 0) ? friends::getGiftWait(target) : 0;
					const uint64 prankWait = (target != 0) ? friends::getPrankWait(target) : 0;
					if (!begin(GIFTS, Recti(6, 202, 228, 32), getPressedHash(Action::GIFT, Action::PRANKS) + (target == 0 ? 10 : 0) + ((giftWait + 999) / 1000) * 100 + ((prankWait + 999) / 1000) * 100000 + (mPrankRow ? 7 : 0)))
						return;
					static const char* const NAMES[3] = { "RINGS", "SHIELD", "PRANK" };
					static const Icon ICONS[3] = { Icon::RINGS, Icon::SHIELD, Icon::PRANK };
					const uint32 neons[3] = { rgb(0xffc020), rgb(0x40a8ff), rgb(0xf04838) };
					for (int k = 0; k < 3; ++k)
					{
						const Recti rect = getGiftRect(k);
						const bool pressed = (k == 2) ? isPressed(Action::PRANKS) : isPressed(Action::GIFT, k);
						const uint64 wait = (k == 2) ? prankWait : giftWait;
						const uint64 pause = (k == 2) ? Mailbox::PRANK_PAUSE : Mailbox::GIFT_PAUSE;
						const bool ready = (target != 0 && wait == 0);
						mDraw.drawPanel(rect, ready ? neons[k] : mix(neons[k], rgb(0x505868), 180), (pressed || (k == 2 && mPrankRow)) ? 230 : ready ? 90 : 30, 7);
						mDraw.drawIcon(ICONS[k], rect.x + 8, rect.y + (wait > 0 ? 6 : 8), ready ? 256 : 130);
						mDraw.drawLabel(Recti(rect.x + 25, rect.y + (pressed ? 1 : 0), rect.width - 28, rect.height - (wait > 0 ? 5 : 0)), NAMES[k], ready ? rgb(0xffffff) : rgb(0xa0a8b8));
						if (wait > 0)
						{
							// Filling up again
							const int filled = (int)((pause - std::min(wait, pause)) * (uint64)(rect.width - 16) / pause);
							mDraw.fill(Recti(rect.x + 7, rect.y + rect.height - 7, rect.width - 16, 3), rgb(0x04060c));
							mDraw.fill(Recti(rect.x + 7, rect.y + rect.height - 7, filled, 3), neons[k]);
						}
					}
				}

				// Where someone is on it, in its pixels. A 3DS doesn't know how far away or where others are, so it's just always the same place
				static Vec2i getPlace(uint64 id)
				{
					const uint64 hash = rmx::getMurmur2_64((const uint8*)&id, sizeof(id));
					const float angle = (float)(hash & 0xffff) / 65536.0f * 6.2831853f;
					const float radius = 18.0f + (float)((hash >> 16) & 0xff) / 256.0f * 22.0f;
					return Vec2i(RADAR_RECT.width / 2 + roundToInt(std::cos(angle) * radius), RADAR_RECT.height / 2 + roundToInt(std::sin(angle) * radius));
				}

				void makeRadar()
				{
					// Its picture without the beam, and the direction of each pixel
					const int size = RADAR_RECT.width;
					const float middle = (float)size * 0.5f;
					const uint32 neon = theme().mFriends;
					mRadar.resize(size * size);
					mAngles.resize(size * size);
					mDraw.drawBackground(RADAR_RECT);
					mDraw.drawPanel(RADAR_RECT, neon, 14, 8, Canvas::ALL);
					for (int y = 0; y < size; ++y)
					{
						for (int x = 0; x < size; ++x)
						{
							const float dx = (float)x + 0.5f - middle;
							const float dy = (float)y + 0.5f - middle;
							const float distance = std::sqrt(dx * dx + dy * dy);
							uint32 color = mDraw.access(RADAR_RECT.x + x, RADAR_RECT.y + y);
							if (distance < middle - 4.0f)
							{
								const uint32 inside = mix(mix(rgb(0x000000), neon, 70), rgb(0x000000), (int)(distance * 3.4f));
								const float ring = std::max(std::max(saturate(1.0f - std::fabs(distance - 18.0f)), saturate(1.0f - std::fabs(distance - 36.0f))), std::max(saturate(1.0f - std::fabs(dx)), saturate(1.0f - std::fabs(dy))));
								color = mix(inside, neon, (int)(ring * 110.0f));
								const float edge = saturate(distance - (middle - 6.5f));
								if (edge > 0.0f)
									color = mix(color, mix(neon, rgb(0xffffff), 60), (int)(edge * 256.0f));
							}
							mRadar[x + y * size] = color;
							mAngles[x + y * size] = (distance < middle - 6.0f) ? (uint8)std::min((int)((std::atan2(dy, dx) + 3.1415927f) / 6.2831853f * 255.0f) + 1, 255) : 0;
						}
					}
				}

				void drawRadar()
				{
					if (mRadar.empty())
						makeRadar();
					const int size = RADAR_RECT.width;
					const uint32 bright = mix(theme().mFriends, rgb(0xffffff), 90);
					const bool on = (friends::getVisibility() != Visibility::OFF) && !friends::isUnavailable() && !friends::isBlocked();
					const int beam = (int)(std::fmod(mTime / 3.0f, 1.0f) * 255.0f) + 1;
					for (int y = 0; y < size; ++y)
					{
						const uint32* src = &mRadar[y * size];
						const uint8* angles = &mAngles[y * size];
						uint32* dst = &mDraw.access(RADAR_RECT.x, RADAR_RECT.y + y);
						for (int x = 0; x < size; ++x)
						{
							uint32 color = src[x];
							if (angles[x] != 0)
							{
								if (!on)
								{
									color = mix(color, rgb(0x04060c), 130);
								}
								else
								{
									int behind = beam - (int)angles[x];
									if (behind < 0)
										behind += 255;
									if (behind < 64)
										color = mix(color, bright, (behind == 0) ? 190 : (64 - behind) * 2);
								}
							}
							dst[x] = color;
						}
					}

					// This console in the middle, and the others: they light up as the beam gets to them
					const int middle = size / 2;
					mDraw.drawDisc((float)(RADAR_RECT.x + middle), (float)(RADAR_RECT.y + middle), 2.6f, on ? rgb(0xffffff) : rgb(0x607080));
					for (const Friend& other : mFriends)
					{
						if (!on || !isNearby(other))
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
							mDraw.drawDisc(centerX, centerY, 9.0f, rgb(0xffd020));
						mDraw.drawDisc(centerX, centerY, 7.0f + glow * 4.0f, rgb(0xffffff), 40 + (int)(glow * 120.0f));
						mDraw.drawDisc(centerX, centerY, 5.6f, rgb(0x081028));
						mDraw.drawDisc(centerX, centerY, 4.6f, (face == emotes::Face::TAILS) ? rgb(0xffa820) : (face == emotes::Face::KNUCKLES) ? rgb(0xff3838) : rgb(0x4080ff));
						mDraw.drawDisc(centerX - 1.4f, centerY - 1.6f, 1.2f, rgb(0xffffff), 190);
					}
					join(mArea, RADAR_RECT);
				}

				// ----- Race -----

				void drawRace()
				{
					const RaceStep step = getRaceStep();
					if (step != mLastStep)
					{
						// Other panels in other places
						mLastStep = step;
						mDraw.drawBackground(Recti(0, 26, WIDTH, HEIGHT - 26));
						join(mArea, Recti(0, 26, WIDTH, HEIGHT - 26));
						for (int k = TITLE + 1; k < _NUM_PARTS; ++k)
							mShown[k] = 0;
						if (step != RaceStep::SETUP)
							mStatusTime = 0.0f;
					}
					switch (step)
					{
						case RaceStep::SETUP:	 drawRaceSetup();  break;
						case RaceStep::INVITED:	 drawRaceInvitation();  break;
						case RaceStep::WAITING:	 drawRaceWaiting();  break;
						case RaceStep::RUNNING:	 drawRaceMap();  break;
					}
					drawBack();
				}

				void drawCharacters(int y)
				{
					if (!begin(MIDDLE, Recti(6, y, 308, 36), liverace::getCharacter() + getPressedHash(Action::CHARACTER, Action::CHARACTER)))
						return;
					const uint32 neons[3] = { rgb(0x3878ff), rgb(0xffa020), rgb(0xff3838) };
					for (int k = 0; k < 3; ++k)
					{
						const Recti rect = getCharacterRect(k, y);
						const bool chosen = (liverace::getCharacter() == k + 1);
						mDraw.drawPanel(rect, chosen ? neons[k] : mix(neons[k], rgb(0x404858), 170), isPressed(Action::CHARACTER, k) ? 256 : chosen ? 130 : 20, 7);
						drawFace((uint8)(k + 1), rect.x + 7, rect.y + 6, chosen ? 256 : 130);
						mDraw.drawLabel(Recti(rect.x + 31, rect.y, rect.width - 34, rect.height), CHARACTER_NAMES[k], chosen ? rgb(0xffffff) : rgb(0xa0a8b8));
					}
				}

				void drawRaceSetup()
				{
					const uint32 neon = theme().mRace;
					if (begin(UPPER, ACT_RECT, (uint64)mAct + getPressedHash(Action::PREVIOUS_ACT, Action::NEXT_ACT)))
					{
						mDraw.drawPanel(PREVIOUS_ACT_RECT, neon, isPressed(Action::PREVIOUS_ACT) ? 256 : 90, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_ACT_RECT, neon, isPressed(Action::NEXT_ACT) ? 256 : 90, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_ACT_RECT.x + 21, PREVIOUS_ACT_RECT.y + 23, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_ACT_RECT.x + 21, NEXT_ACT_RECT.y + 23, true, rgb(0xffffff));
						const Recti middle(ACT_RECT.x + 46, ACT_RECT.y, ACT_RECT.width - 92, ACT_RECT.height);
						mDraw.drawPanel(middle, neon, 30, 0, 0);
						mDraw.drawText(global::mOxyfontTiny, Recti(middle.x, middle.y + 5, middle.width, 10), String(0, "FIRST ONE THROUGH  -  %d / %d", mAct + 1, chaos::getNumActs()).toStdString(), 5, mix(neon, rgb(0xffffff), 130));
						mDraw.drawText(global::mOxyfontRegular, Recti(middle.x, middle.y + 16, middle.width, 24), getActText((uint8)mAct), 5, rgb(0xffffff));
					}
					drawCharacters(82);

					const std::vector<const Friend*> rivals = getRivals();
					const Friend* chosen = getRival();
					uint64 hash = getPressedHash(Action::RIVAL, Action::RIVAL) + ((nullptr != chosen) ? chosen->mNote.mId : 0) * 3;
					for (const Friend* rival : rivals)
						hash = hash * 31 + rmx::getMurmur2_64(rival->mNote.mName) + rival->mNote.mCharacters;
					const Recti rivalsRect(6, 124, 308, 44);
					if (begin(LOWER, rivalsRect, hash * 31 + rivals.size() + (friends::getVisibility() == Visibility::OFF ? 5 : 0)))
					{
						if (rivals.empty())
						{
							mDraw.drawPanel(rivalsRect, theme().mFriends, 14, 8);
							mDraw.drawText(global::mOxyfontSmall, Recti(rivalsRect.x, rivalsRect.y + 7, rivalsRect.width, 14), (friends::getVisibility() == Visibility::OFF) ? "The Gear is off: go BACK and tap LIVE." : "Nobody nearby to race yet.", 5, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rivalsRect.x, rivalsRect.y + 24, rivalsRect.width, 12), "Your friend needs build b120 or newer, too.", 5, mix(theme().mFriends, rgb(0xffffff), 150));
						}
						for (int k = 0; k < (int)rivals.size(); ++k)
						{
							const Recti rect = getRivalRect(k);
							const bool isChosen = (rivals[k] == chosen);
							mDraw.drawPanel(rect, isChosen ? theme().mFriends : mix(theme().mFriends, rgb(0x404858), 170), isPressed(Action::RIVAL, k) ? 256 : isChosen ? 120 : 20, 7);
							drawFace(rivals[k]->mNote.mCharacters, rect.x + 7, rect.y + 10, isChosen ? 256 : 130);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 32, rect.y + 7, rect.width - 36, 12), "AGAINST", 5, mix(theme().mFriends, rgb(0xffffff), 130));
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 32, rect.y + 19, rect.width - 36, 14), fitText(global::mOxyfontSmall, rivals[k]->mNote.mName, rect.width - 38), 5, isChosen ? rgb(0xffffff) : rgb(0xa0a8b8));
						}
					}
					drawStatus(RACE_STATUS_RECT, "A race ends the game you're in, so save first");
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::INVITE, Action::INVITE) + (nullptr != chosen ? 3 : 0)))
						drawTextButton(INVITE_RECT, "INVITE!", neon, isPressed(Action::INVITE), nullptr != chosen);
				}

				void drawRaceInvitation()
				{
					const uint32 neon = theme().mRace;
					const Recti rect(6, 30, 308, 90);
					if (begin(UPPER, rect, mRace.mNumber))
					{
						mDraw.drawPanel(rect, neon, 40, 10);
						const Friend* other = findFriend(mRace.mPartner);
						drawFace((nullptr != other) ? other->mNote.mCharacters : 0, rect.x + 142, rect.y + 6, 256, 1);
						mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 32, rect.width, 16), mRace.mPartnerName + " wants to race!", 5, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 52, rect.width, 16), getActText(mRace.mAct), 5, mix(neon, rgb(0xffffff), 110));
						const passersby::Person* person = passersby::get().find(mRace.mPartner);
						if (nullptr != person && person->mRacesWon + person->mRacesLost > 0)
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 72, rect.width, 10), String(0, "So far: %d won, %d lost", (int)person->mRacesWon, (int)person->mRacesLost).toStdString(), 5, rgb(0xd8e4ff));
					}
					drawCharacters(128);
					drawStatus(RACE_STATUS_RECT, "Pick who you play. The game you're in ends, so save first");
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::ACCEPT, Action::DECLINE)))
					{
						drawTextButton(ACCEPT_RECT, "LET'S GO!", rgb(0x40e070), isPressed(Action::ACCEPT));
						drawTextButton(DECLINE_RECT, "NOT NOW", rgb(0xf04848), isPressed(Action::DECLINE));
					}
				}

				void drawRaceWaiting()
				{
					const uint32 neon = theme().mRace;
					const bool connecting = liverace::isActive() || mRace.mState != racetalk::State::INVITING;
					const std::string& name = liverace::isActive() ? liverace::getView().mName : mRace.mPartnerName;
					const Recti rect(6, 30, 308, 138);
					const int step = (int)(mTime * 6.0f) % 6;
					if (begin(UPPER, rect, rmx::getMurmur2_64(name) + (uint64)mRace.mSecondsLeft * 10 + (uint64)step * 100003 + (connecting ? 7 : 0)))
					{
						mDraw.drawPanel(rect, neon, 30, 10);
						for (int k = 0; k < 6; ++k)
							mDraw.drawHexagon((float)(rect.x + 154 + (k * 2 - 5) * 17), (float)(rect.y + 36), 13.0f, neon, ((step - k + 6) % 6 < 2) ? 256 : 30, true);
						mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 64, rect.width, 18), connecting ? ("Connecting to " + name) : ("Waiting for " + name), 5, rgb(0xffffff));
						if (!connecting)
						{
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 86, rect.width, 14), getActText(mRace.mAct), 5, mix(neon, rgb(0xffffff), 110));
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 106, rect.width, 14), String(0, "%d:%02d", mRace.mSecondsLeft / 60, mRace.mSecondsLeft % 60).toStdString(), 5, rgb(0xd8e4ff));
						}
						else
						{
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 88, rect.width, 14), "Stay close to each other!", 5, mix(neon, rgb(0xffffff), 110));
						}
					}
					drawStatus(RACE_STATUS_RECT, connecting ? std::string("The race starts on its own in a moment") : ("You can keep playing until " + name + " says yes"));
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::CANCEL, Action::CANCEL)))
						drawTextButton(INVITE_RECT, "CANCEL", rgb(0xf04848), isPressed(Action::CANCEL));
				}

				void drawRaceMap()
				{
					// Where both went so far
					const liverace::View& race = liverace::getView();
					const uint32 mine = rgb(0xffe040);
					const uint32 others = mix(theme().mFriends, rgb(0xffffff), 60);
					const Recti rect(6, 30, 308, 138);
					if (begin(UPPER, rect, (uint64)(mTime * 2.0f) + (uint64)race.mPhase * 1000003))
					{
						mDraw.drawPanel(rect, theme().mRace, 10, 10);
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 6, 200, 10), "You", 1, mine);
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 17, 200, 10), race.mName, 1, others);
						Vec2i low(0x7fffffff, 0x7fffffff);
						Vec2i high(-0x7fffffff, -0x7fffffff);
						for (const std::vector<Vec2i>* way : { &race.mWay, &race.mOtherWay })
						{
							for (const Vec2i& position : *way)
							{
								low.x = std::min(low.x, position.x);
								low.y = std::min(low.y, position.y);
								high.x = std::max(high.x, position.x);
								high.y = std::max(high.y, position.y);
							}
						}
						if (high.x >= low.x)
						{
							const Recti inner(rect.x + 14, rect.y + 32, rect.width - 28, rect.height - 44);
							const float scale = std::min(std::min((float)inner.width / (float)std::max(high.x - low.x, 1), (float)inner.height / (float)std::max(high.y - low.y, 1)), 0.08f);
							const Vec2f origin((float)inner.x + ((float)inner.width - (float)(high.x - low.x) * scale) * 0.5f, (float)inner.y + ((float)inner.height - (float)(high.y - low.y) * scale) * 0.5f);
							for (int who = 0; who < 2; ++who)
							{
								const std::vector<Vec2i>& way = (who == 0) ? race.mOtherWay : race.mWay;
								const uint32 color = (who == 0) ? others : mine;
								Vec2f last;
								for (size_t k = 0; k < way.size(); ++k)
								{
									const Vec2f position = origin + Vec2f((float)(way[k].x - low.x), (float)(way[k].y - low.y)) * scale;
									if (k > 0)
										mDraw.drawLine(last, position, 0.6f, color, 170);
									last = position;
								}
								if (!way.empty())
								{
									mDraw.drawDisc(last.x, last.y, 4.2f, rgb(0x04060c));
									mDraw.drawDisc(last.x, last.y, 3.2f, color);
								}
							}
						}
					}
					drawStatus(RACE_STATUS_RECT, (race.mOtherFinish != 0) ? (race.mName + " is there after " + liverace::getTimeText(race.mOtherFinish)) : ("Racing " + race.mName + " in " + getZoneText((uint8)(race.mZoneAndAct >> 8), (uint8)(race.mZoneAndAct & 0xff))));
					const bool finished = (race.mPhase == liverace::Phase::FINISHED);
					const bool hasResult = (race.mOutcome != race::Outcome::NONE);
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::GIVE_UP, Action::GIVE_UP) + (finished ? 3 : 0) + (hasResult ? 5 : 0)))
						drawTextButton(INVITE_RECT, finished ? "BACK TO THE MENU" : "GIVE UP", finished ? theme().mLine : rgb(0xf04848), isPressed(Action::GIVE_UP), !finished || hasResult);
				}

				// ----- Log -----

				void drawLog()
				{
					const uint32 neon = theme().mLog;
					const std::vector<passersby::Person>& people = passersby::get().getPeople();
					mPeoplePage = clamp(mPeoplePage, 0, getNumPeoplePages() - 1);
					uint64 hash = (uint64)mPeoplePage + mPerson * 3 + getPressedHash(Action::PERSON, Action::PERSON);
					for (int row = 0; row < NUM_PEOPLE_ROWS && mPeoplePage * NUM_PEOPLE_ROWS + row < (int)people.size(); ++row)
					{
						const passersby::Person& person = people[mPeoplePage * NUM_PEOPLE_ROWS + row];
						hash = hash * 31 + person.mId + person.mMeetings * 7 + rmx::getMurmur2_64(person.mName) + person.mCharacters;
					}
					if (begin(LIST, PEOPLE_RECT, hash))
					{
						mDraw.drawPanel(PEOPLE_RECT, neon, 14, 8);
						if (people.empty())
						{
							static const char* const LINES[4] = { "Everyone you meet", "with the Gear on", "gets a page here.", "Go out and play!" };
							for (int k = 0; k < 4; ++k)
								mDraw.drawText(global::mOxyfontSmall, Recti(PEOPLE_RECT.x, PEOPLE_RECT.y + 52 + k * 15 + (k == 3 ? 8 : 0), PEOPLE_RECT.width, 14), LINES[k], 5, (k == 3) ? rgb(0xffe060) : rgb(0xd8e4ff));
						}
						for (int row = 0; row < NUM_PEOPLE_ROWS && mPeoplePage * NUM_PEOPLE_ROWS + row < (int)people.size(); ++row)
						{
							const passersby::Person& person = people[mPeoplePage * NUM_PEOPLE_ROWS + row];
							const Recti rect = getPersonRect(row);
							if (person.mId == mPerson)
								mDraw.drawPanel(Recti(rect.x, rect.y + 1, rect.width, rect.height - 1), rgb(0xffd020), 70, 5);
							else if (row > 0)
								mDraw.fill(Recti(rect.x + 6, rect.y, rect.width - 12, 1), mix(rgb(0x000000), neon, 90));
							drawFace(person.mCharacters, rect.x + 4, rect.y + 2);
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 32, rect.y + 3, rect.width - 36, 12), fitText(global::mOxyfontSmall, person.mName, rect.width - 36), 1, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 32, rect.y + 16, rect.width - 36, 10), (person.mMeetings <= 1) ? std::string("Met once") : String(0, "Met %d times", (int)person.mMeetings).toStdString(), 1, mix(neon, rgb(0xffffff), 160));
						}
					}

					const passersby::Person* person = passersby::get().find(mPerson);
					if (nullptr != person)
						drawPerson(*person);
					else
						drawTotals();

					if (begin(BOTTOM, Recti(6, 204, 150, 30), (uint64)mPeoplePage * 100 + getNumPeoplePages() + getPressedHash(Action::PREVIOUS_PEOPLE, Action::NEXT_PEOPLE)) && getNumPeoplePages() > 1)
					{
						mDraw.drawPanel(PREVIOUS_PEOPLE_RECT, neon, isPressed(Action::PREVIOUS_PEOPLE) ? 256 : 90, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_PEOPLE_RECT, neon, isPressed(Action::NEXT_PEOPLE) ? 256 : 90, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_PEOPLE_RECT.x + 22, PREVIOUS_PEOPLE_RECT.y + 14, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_PEOPLE_RECT.x + 22, NEXT_PEOPLE_RECT.y + 14, true, rgb(0xffffff));
						mDraw.drawLabel(Recti(56, 204, 50, 30), String(0, "%d/%d", mPeoplePage + 1, getNumPeoplePages()).toStdString(), rgb(0xffffff));
					}
					drawBack();
				}

				void drawCard(const std::vector<std::pair<std::string, std::string>>& lines, int y, int step)
				{
					const uint32 light = mix(theme().mLog, rgb(0xffffff), 140);
					for (const auto& line : lines)
					{
						mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 10, y, 80, 12), line.first, 4, light);
						mDraw.drawText(global::mOxyfontSmall, Recti(CARD_RECT.x + 50, y, CARD_RECT.width - 60, 12), line.second, 6, rgb(0xffffff));
						y += step;
					}
				}

				void drawPerson(const passersby::Person& person)
				{
					uint64 hash = person.mId + person.mMeetings;
					for (uint32 value : { (uint32)person.mMedalLevel, (uint32)person.mGiftsSent, (uint32)person.mGiftsGot, (uint32)person.mPranksSent, (uint32)person.mPranksGot, (uint32)person.mRacesWon, (uint32)person.mRacesLost, (uint32)person.mRacesDrawn, (uint32)person.mCharacters })
						hash = hash * 1009 + value;
					if (!begin(SIDE, CARD_RECT, hash))
						return;
					mDraw.drawPanel(CARD_RECT, theme().mLog, 30, 10);
					const int face = (int)emotes::getFace(person.mCharacters);
					if (mBigFaceOf != face)
					{
						mBigFace.resize(48 * 48);
						emotes::paint((uint32_t*)mBigFace.data(), 48, (emotes::Face)face, 0);
						mBigFaceOf = face;
					}
					mDraw.drawPicture(mBigFace.data(), 48, CARD_RECT.x + 8, CARD_RECT.y + 6);
					mDraw.drawText(global::mOxyfontRegular, Recti(CARD_RECT.x + 60, CARD_RECT.y + 12, CARD_RECT.width - 66, 16), fitText(global::mOxyfontRegular, person.mName, CARD_RECT.width - 66), 1, rgb(0xffffff));
					if (person.mMedalLevel != 0)
						mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 60, CARD_RECT.y + 32, CARD_RECT.width - 66, 12), String(0, "Medal level %d", (int)person.mMedalLevel).toStdString(), 1, rgb(0xffe060));
					std::vector<std::pair<std::string, std::string>> lines;
					lines.emplace_back("FIRST MET", passersby::describeDate(person.mFirstMet));
					lines.emplace_back("LAST MET", passersby::describeDate(person.mLastMet));
					lines.emplace_back("MEETINGS", std::to_string(person.mMeetings));
					lines.emplace_back("RACES", String(0, "%d won, %d lost", (int)person.mRacesWon, (int)person.mRacesLost).toStdString());
					lines.emplace_back("GIFTS", String(0, "%d out, %d in", (int)person.mGiftsSent, (int)person.mGiftsGot).toStdString());
					lines.emplace_back("PRANKS", String(0, "%d out, %d in", (int)person.mPranksSent, (int)person.mPranksGot).toStdString());
					drawCard(lines, CARD_RECT.y + 62, 17);
				}

				void drawTotals()
				{
					uint32 meetings = 0, won = 0, lost = 0, gifts = 0, pranks = 0;
					const std::vector<passersby::Person>& people = passersby::get().getPeople();
					for (const passersby::Person& person : people)
					{
						meetings += person.mMeetings;
						won += person.mRacesWon;
						lost += person.mRacesLost;
						gifts += person.mGiftsSent + person.mGiftsGot;
						pranks += person.mPranksSent + person.mPranksGot;
					}
					const uint64 rings = journal::get().mRings;
					uint64 hash = 77;
					for (uint64 value : { (uint64)people.size(), (uint64)meetings, (uint64)won, (uint64)lost, (uint64)gifts, (uint64)pranks, rings })
						hash = hash * 1009 + value;
					if (!begin(SIDE, CARD_RECT, hash))
						return;
					mDraw.drawPanel(CARD_RECT, theme().mLog, 30, 10);
					mDraw.drawIcon(Icon::RINGS, CARD_RECT.x + 14, CARD_RECT.y + 16);
					mDraw.drawText(global::mOxyfontRegular, Recti(CARD_RECT.x + 38, CARD_RECT.y + 10, CARD_RECT.width - 46, 16), formatNumber(rings), 1, rgb(0xffe060));
					mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 38, CARD_RECT.y + 27, CARD_RECT.width - 46, 10), "rings collected", 1, rgb(0xd8e4ff));
					std::vector<std::pair<std::string, std::string>> lines;
					lines.emplace_back("PEOPLE MET", std::to_string(people.size()));
					lines.emplace_back("MEETINGS", std::to_string(meetings));
					lines.emplace_back("RACES WON", std::to_string(won));
					lines.emplace_back("RACES LOST", std::to_string(lost));
					lines.emplace_back("GIFTS", std::to_string(gifts));
					lines.emplace_back("PRANKS", std::to_string(pranks));
					drawCard(lines, CARD_RECT.y + 50, 18);
				}

				// ----- Ring Bank -----

				void drawBank(bool animate)
				{
					if (mBank.prepare())
						mShown[FIELD] = 0;
					if (animate)
					{
						mBank.step();
						// He hovers all the time, the tank only needs a new picture when something moves
						mShown[MIDDLE] = 0;
					}
					if (begin(FIELD, TANK_RECT, mBank.getTankHash()))
						mBank.drawTank(mDraw, TANK_RECT, GOLD_COLOR);
					if (begin(MIDDLE, ROBOTNIK_RECT, 1))
						mBank.drawRobotnik(mDraw, ROBOTNIK_RECT, GOLD_COLOR);

					const ringbank::Bank& bank = ringbank::get();
					const uint64 own = ringbank::getOwnRings();
					const uint64 total = bank.getTotal(own);
					const bool won = mBank.hasPrize();
					const ringbank::Prize prize = won ? mBank.getLastPrize() : ringbank::getPrize(bank.getNumTaken());
					if (begin(UPPER, PRIZE_RECT, own * 1000003 + bank.getFromFriends() * 7919 + bank.getNumTaken() * 2 + (won ? 1 : 0)))
					{
						const Recti& rect = PRIZE_RECT;
						const uint32 light = mix(GOLD_COLOR, rgb(0xffffff), 150);
						mDraw.drawPanel(rect, GOLD_COLOR, won ? 110 : 24, 10);
						mDraw.drawLabel(Recti(rect.x, rect.y + 7, rect.width, 12), won ? "YOU GOT" : "NEXT PRIZE", won ? rgb(0xffffff) : light);
						BankMachine::drawPicture(mDraw, prize, rect.x + rect.width / 2, rect.y + 42);
						mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 62, rect.width, 14), BankMachine::getName(prize), 5, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 76, rect.width, 10), BankMachine::getDescription(prize), 5, light);
						mDraw.fill(Recti(rect.x + 10, rect.y + 91, rect.width - 20, 1), mix(rgb(0x000000), GOLD_COLOR, 110));
						const std::pair<const char*, std::string> lines[3] = { { "YOU", formatNumber(own) }, { "FRIENDS", formatNumber(bank.getFromFriends()) }, { "TOTAL", formatNumber(total) } };
						for (int k = 0; k < 3; ++k)
						{
							const int y = rect.y + 96 + k * 14;
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 10, y, 50, 12), lines[k].first, 4, light);
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 40, y, rect.width - 50, 12), lines[k].second, 6, (k == 2) ? rgb(0xffe060) : rgb(0xffffff));
						}
					}

					drawStatus(Recti(6, 180, 308, 16), "Robotnik: " + mBank.getLine());

					uint64_t rings = 0;
					uint64_t size = 1;
					bank.getLevel(own, rings, size);
					const bool full = (rings >= size);
					const bool blink = full && std::fmod(mTime, 0.6f) < 0.3f;
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::KICK, Action::PRIZE_OK) * 31 + rings * 1009 + size * 13 + (won ? 1 : 0) + (blink ? 2 : 0)))
					{
						if (won && prize.mKind == ringbank::Prize::Kind::THEME)
						{
							drawTextButton(ACCEPT_RECT, "USE IT NOW", rgb(0x40f080), isPressed(Action::WEAR));
							drawTextButton(DECLINE_RECT, "LATER", theme().mLine, isPressed(Action::PRIZE_OK));
						}
						else if (won)
						{
							drawTextButton(INVITE_RECT, "NICE!", rgb(0x40f080), isPressed(Action::PRIZE_OK));
						}
						else if (full)
						{
							const bool pressed = isPressed(Action::KICK, 0) || isPressed(Action::KICK, 1);
							mDraw.drawPanel(INVITE_RECT, rgb(0xff5030), pressed ? 256 : blink ? 190 : 110, 7);
							mDraw.drawLabel(Recti(INVITE_RECT.x, INVITE_RECT.y + (pressed ? 1 : 0), INVITE_RECT.width, INVITE_RECT.height), "KICK IT!", rgb(0xffffff));
						}
						else
						{
							const int width = (int)(rings * (uint64)(INVITE_RECT.width - 12) / size);
							mDraw.drawPanel(INVITE_RECT, GOLD_COLOR, 10, 7);
							for (int y = INVITE_RECT.y + 6; y < INVITE_RECT.y + INVITE_RECT.height - 6; ++y)
								mDraw.fill(Recti(INVITE_RECT.x + 6, y, width, 1), mix(rgb(0x100800), GOLD_COLOR, (y & 1) ? 120 : 150));
							mDraw.drawLabel(INVITE_RECT, formatNumber(rings) + " / " + formatNumber(size), rgb(0xffffff));
						}
					}
					drawBack();
				}

			public:
				uint8 mCharacters = 0;			// This player's, for the emotes

			private:
				Canvas mDraw;
				Area mArea;
				int mTheme = 0;
				View mView = View::HOME;
				bool mEverything = false;
				uint64 mShown[_NUM_PARTS] = { 0 };		// What each part showed last
				uint64 mNow = 0;
				float mTime = 0.0f;
				float mAnimationTime = -1.0f;

				std::vector<Button> mButtons;
				Button mPressed;				// With the finger on it right now
				Button mTouched;				// Where the touch started
				int mArmed = -1;				// The prank that was explained and goes out with the next tap; 100 for giving up

				std::vector<uint32> mRadar;
				std::vector<uint8> mAngles;		// 0 outside of it
				std::vector<Friend> mFriends;
				float mFriendsTime = 0.0f;
				uint64 mSelected = 0;			// 0 for everyone
				int mPage = 0;
				bool mPrankRow = false;

				friends::Race mRace;
				RaceStep mLastStep = RaceStep::SETUP;
				int mAct = 0;

				BankMachine mBank;

				uint64 mPerson = 0;				// In the log
				int mPeoplePage = 0;
				std::vector<uint32> mBigFace;
				int mBigFaceOf = -1;

				std::string mStatus;
				uint32 mStatusColor = 0;
				float mStatusTime = 0.0f;
			};

			GearPage gPage;
			bool gOpen = false;
			float gNewsTime = 0.0f;		// The light of the button
			int gNearby = 0;

			void updateRaceNews()
			{
				friends::Race race;
				const racetalk::News news = friends::takeRaceNews(race);
				switch (news)
				{
					case racetalk::News::INVITED:
					{
						if (liverace::isActive())		// One at a time
						{
							friends::answerRace(false);
							break;
						}
						RMX_LOG_INFO("Gear: " << race.mPartnerName << " wants to race");
						addPopup(race.mPartnerName, gOpen ? "wants to race!" : "wants to race! Open the Gear.", -1);
						gearsounds::play(Sound::MESSAGE);
						notificationlight::pulse(notificationlight::Color::PINK);
						break;
					}
					case racetalk::News::DECLINED:
					case racetalk::News::NO_ANSWER:
					case racetalk::News::CANCELLED:
					case racetalk::News::LOST:
					{
						const std::string text = (news == racetalk::News::DECLINED) ? "can't race right now." : (news == racetalk::News::NO_ANSWER) ? "didn't answer." : (news == racetalk::News::CANCELLED) ? "took it back." : "couldn't be reached.";
						addPopup(race.mPartnerName, text, -1);
						gPage.setStatus(race.mPartnerName + " " + text, WARNING_COLOR);
						gearsounds::play(Sound::REFUSED);
						break;
					}
					default:
						break;
				}
				if (friends::getRace().mState == racetalk::State::INVITED)
					gNewsTime = std::max(gNewsTime, 1.0f);		// The button blinks until there's an answer
			}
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

		void setStatus(const std::string& text)
		{
			gPage.setStatus(text, WARNING_COLOR, 8.0f);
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
				gPage.release();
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
				gPage.release();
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
				else if (received.mMessage.mKind == Message::Kind::PRANK && received.mMessage.mValue != friends::PRANK_BOX)
				{
					RMX_LOG_INFO("Gear: prank " << (int)received.mMessage.mValue << " from " << received.mName);
					passersby::onEvent(received.mFrom, passersby::Event::PRANK_GOT);
					if (friends::areWelcomePranks())
						pranks::add(received.mMessage.mValue, received.mName);
					gPage.setStatus(received.mName + " is up to something...", rgb(0xffe060));
				}
				else
				{
					// A prank that looks like a gift gives nothing away here
					const bool prank = (received.mMessage.mKind == Message::Kind::PRANK);
					RMX_LOG_INFO("Gear: a gift from " << received.mName);
					passersby::onEvent(received.mFrom, prank ? passersby::Event::PRANK_GOT : passersby::Event::GIFT_GOT);
					if (prank)
						pranks::add(received.mMessage.mValue, received.mName);
					else
						giftdrop::add(received.mMessage.mValue, received.mName);
					addPopup(received.mName, "has a gift for you!", getFaceIndex(received.mCharacters, 1));
					gPage.setStatus(received.mName + " has a gift for you! It comes while you play.", rgb(0xffe060));
					gearsounds::play(Sound::GIFT);
				}
				notificationlight::pulse(notificationlight::Color::PINK);
				gNewsTime = 5.0f;
			}

			Mailbox::Delivery delivery;
			if (friends::takeDelivery(delivery) && (delivery.mMessage.mKind == Message::Kind::GIFT || delivery.mMessage.mKind == Message::Kind::PRANK))
			{
				const bool prank = (delivery.mMessage.mKind == Message::Kind::PRANK);
				const std::string name = gPage.getNameOf(delivery.mBy);
				if (delivery.mArrived)
				{
					passersby::onEvent(delivery.mBy, prank ? passersby::Event::PRANK_SENT : passersby::Event::GIFT_SENT);
					gPage.setStatus(prank ? ("It got to " + name + ". Listen closely...") : (name + " got your gift!"), rgb(0x80ffa0));
					gearsounds::play(Sound::ARRIVED);
				}
				else
				{
					gPage.setStatus(prank ? (name + " was gone. Lucky!") : (name + " was gone, the gift is back."), WARNING_COLOR);
				}
			}

			updateRaceNews();

			{
				static int wasFull = -1;
				const bool full = ringbank::isFull();
				if (full && wasFull == 0)
				{
					RMX_LOG_INFO("Ring Bank: full with " << ringbank::get().getTotal(ringbank::getOwnRings()) << " rings");
					if (!gOpen || !gPage.isBankOpen())
						addPopup("Robotnik", "My Ring Bank is FULL! Nobody kick it!", -1);
					gearsounds::play(Sound::ARRIVED);
					gNewsTime = std::max(gNewsTime, 4.0f);
				}
				wasFull = full ? 1 : 0;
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
