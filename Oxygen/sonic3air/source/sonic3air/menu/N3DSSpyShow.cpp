/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage on the screens (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyShow.h"
#include "sonic3air/menu/N3DSSpyRooms.h"
#include "sonic3air/menu/N3DSSpyIcons.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Configuration.h"
#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/modding/ModManager.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSSongLayers.h"
#include "oxygen/platform/3ds/N3DSSpyNet.h"

#include <3ds.h>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			using gear::rgb;
			using gear::mix;

			const uint8 MUSIC_LOBBY = 0x1d;
			const uint8 MUSIC_MAPS[NUM_MAPS] = { 0x0a, 0x0b, 0x12, 0x16 };		// Their zone's one: Flying Battery, Ice Cap, Sandopolis, Death Egg
			const uint8 MUSIC_ALARM = 0x31;
			const uint8 MUSIC_MEETING = 0xff;		// The port's own song
			const uint8 MUSIC_WON = 0x29;
			const uint8 MUSIC_LOST = 0x27;
			const uint8 SFX_MOVE = 0x5b;
			const uint8 SFX_ACCEPT = 0x63;
			const uint8 SFX_BACK = 0xad;
			const uint8 SFX_WRONG = 0xb2;
			const uint8 SFX_JUMP = 0x62;
			const uint8 SFX_SPRING = 0xb1;
			const uint8 SFX_CAPTURE = 0x5f;
			const uint8 SFX_VENT = 0x6f;
			const uint8 SFX_ALARM = 0x9f;
			const uint8 SFX_CALLED = 0x4b;
			const uint8 SFX_LINE = 0x5b;
			const uint8 SFX_VOTE = 0x45;
			const uint8 SFX_THROWN = 0x51;

			const int NUM_SIZES = 4;
			const int GROUP_SIZES[NUM_SIZES] = { 6, 8, 10, 15 };
			const int GROUP_SPIES[NUM_SIZES] = { 1, 1, 2, 3 };
			const int ROLE_FRIENDS = 3;			// All of the humans are spies, for playing together only

			const int NUM_GROUPS = 8;
			const int CHAT_ROWS = 7;

			const char* getRoleHint(Role role)
			{
				switch (role)
				{
					case Role::NOISEMAKER:	 return "If they lock you up, everybody hears where that was!";
					case Role::ENGINEER:	 return "You can use the vents for a moment, and you repair twice as fast";
					case Role::TRACKER:		 return "Y next to somebody: your map shows where they are";
					case Role::SCIENTIST:	 return "Your scanner tells you at once if somebody gets locked up";
					case Role::GUARDIAN:	 return "Once you're a Flicky: Y next to somebody protects them";
					case Role::SHAPESHIFTER: return "SELECT: look like somebody else for a while";
					case Role::PHANTOM:		 return "SELECT: nobody can see you for a few seconds";
					default:				 return "";
				}
			}

			enum LobbyRow { ROW_PLAY = 0, ROW_MAP, ROW_CAST, ROW_CHARACTER, ROW_SIZE, ROW_ROLE, ROW_SPECIALS, NUM_ROWS };
			enum Cast { CAST_FRIENDS = 0, CAST_BADNIKS, CAST_MIXED, NUM_CASTS };
			enum Play { PLAY_ALONE = 0, PLAY_OPEN, PLAY_JOIN };

			void playSound(uint8 sfx)  { GameMenuBase::playMenuSound(sfx); }

			Color withAlpha(uint32 rgb, float alpha)
			{
				return Color((float)((rgb >> 16) & 0xff) / 255.0f, (float)((rgb >> 8) & 0xff) / 255.0f, (float)(rgb & 0xff) / 255.0f, alpha);
			}

			void drawBox(Drawer& drawer, const Recti& rect, const Color& border, const Color& inside)
			{
				drawer.drawRect(Recti(rect.x + 2, rect.y, rect.width - 4, rect.height), border);
				drawer.drawRect(Recti(rect.x, rect.y + 2, 2, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + rect.width - 2, rect.y + 2, 2, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4), inside);
			}

			void drawArrow(Drawer& drawer, int centerX, int centerY, int direction, int size, const Color& color)
			{
				// 0 up, 1 right, 2 down, 3 left
				for (int k = 0; k < size; ++k)
				{
					const int width = k * 2 + 1;
					const int offset = k - size / 2;
					switch (direction)
					{
						case 0:  drawer.drawRect(Recti(centerX - k, centerY + offset, width, 1), color);  break;
						case 1:  drawer.drawRect(Recti(centerX - offset, centerY - k, 1, width), color);  break;
						case 2:  drawer.drawRect(Recti(centerX - k, centerY - offset, width, 1), color);  break;
						default: drawer.drawRect(Recti(centerX + offset, centerY - k, 1, width), color);  break;
					}
				}
			}

			void drawHeart(Drawer& drawer, int x, int y, float trust, float alpha)
			{
				// Green for those who trust the player, then yellow, and gray and broken in the end
				static const char* const ROWS[6] = { ".##.##.", "#######", "#######", ".#####.", "..###..", "...#..." };
				static const char* const BROKEN[6] = { ".##..#.", "###.###", "##.####", ".##.##.", "..#.#..", "...#..." };
				const bool isBroken = (trust < 0.3f);
				const uint32 color = isBroken ? 0xa04050 : (trust < 0.50f) ? 0xffa030 : (trust < 0.66f) ? 0xffe060 : 0x60ff80;
				for (int row = 0; row < 6; ++row)
				{
					for (int k = 0; k < 7; ++k)
					{
						if ((isBroken ? BROKEN : ROWS)[row][k] == '#')
							drawer.drawRect(Recti(x + k, y + row, 1, 1), withAlpha(color, alpha));
					}
				}
			}

			const uint32 GOLD = 0xffcc33;
			const uint32 RED = 0xff5548;
			const uint32 BLUE = 0x9adcff;
			const uint32 GREEN = 0x70ff80;
			const uint32 NAVY = 0x0c1138;

			std::string upper(std::string text)
			{
				std::transform(text.begin(), text.end(), text.begin(), [](char ch) { return (char)toupper(ch); });
				return text;
			}
		}


		Show::Show()  {}
		Show::~Show() { stop(); }

		void Show::start(int character)
		{
			mCharacter = character;
			mArt.start();
			mLook = guests::Look();
			mGuests = guests::getAll();
			mGuestsBusy = true;
			guests::refresh(WString(ModManager::instance().getModsBasePath()).toStdString(), WString(Configuration::instance().mAppDataPath).toStdString() + "guests/");
			mMap.reset(new Board());
			showIntro();
			gear::lendScreen(mMap.get());
			setState(State::LOBBY);
			playMusic(MUSIC_LOBBY);
		}

		void Show::showIntro()
		{
			mMap->mMode = Board::Mode::TEXT;
			mMap->mTitle = "EGGSPIONAGE";
			mMap->mLines = { "A ship, a station, a pyramid... and everybody has", "work to do. But somebody among you is a SPY!", "",
							 "Circle Pad or D-Pad: walk    A: jump    X: work", "Your jobs: down here, by stylus or buttons", "Up on a red spring, Down on a trapdoor",
							 "The hearts show how much they trust you.", "Locked in a capsule? Go on as a Flicky!", "An idea by celi" };
		}

		void Show::stop()
		{
			spynet::end();
			mLink = Link::NONE;
			if (mMap)
			{
				gear::lendScreen(nullptr);
				LittleGame::release();
				mMap.reset();
			}
			mArt.release();
			guests::stop();
		}

		void Show::setState(State state)
		{
			mState = state;
			mTime = 0.0f;
		}

		void Show::playMusic(uint8 music)
		{
			if (mMusic == music)
				return;
			mMusic = music;
			AudioOut::instance().setMenuMusic((music == MUSIC_MEETING) ? AudioOut::instance().prepareMeetingMusic() : music);
		}

		void Show::startLoading()
		{
			// Now it's certain where they're going
			mSeed = (uint32)svcGetSystemTick();
			if (mLink != Link::NONE)
			{
				spynet::LockedSession session;
				mSeed = session->getSeed();
				mMapChoice = std::min((int)session->getRoundSettings().mMap, NUM_MAPS);
			}
			mArt.setMap((mMapChoice < NUM_MAPS) ? mMapChoice : (int)(((mSeed * 2654435761u) >> 13) % NUM_MAPS));
			mLoaded = false;
			setState(State::LOADING);
		}

		void Show::startGame()
		{
			Setup setup;
			setup.mCharacter = mCharacter;
			setup.mSeed = mSeed;
			setup.mMap = mArt.getMapIndex();
			mMe = 0;
			mNicknames.clear();
			mLooks = guests::cast({ mLook }, getKnownGuests(), mSeed);
			if (mLink != Link::NONE)
			{
				// The same for everybody
				spynet::LockedSession session;
				const std::vector<spynet::Person>& people = session->getRoundPeople();
				const spynet::Settings& settings = session->getRoundSettings();
				mMe = std::max(session->getMyIndex(), 0);
				mCast = settings.mCast % NUM_CASTS;
				mSize = std::min((int)settings.mSize, NUM_SIZES - 1);
				mRole = std::min((int)settings.mRole, ROLE_FRIENDS);
				mSpecials = (settings.mSpecials != 0);
				mLooks = session->getRoundLooks();
				setup.mSeed = session->getSeed();
				setup.mHumans = (int)people.size();
				for (size_t k = 0; k < people.size(); ++k)
				{
					((k == 0) ? setup.mCharacter : setup.mOthers[k]) = people[k].mCharacter;
					mNicknames.push_back(people[k].mName);
				}
			}
			setup.mPlayers = GROUP_SIZES[mSize];
			setup.mSpies = getNumSpies(setup.mHumans);
			setup.mRole = mRole;
			setup.mHasRoles = mSpecials;
			// Who's a badnik: in a mixed group that's up to each player, and to chance for the CPUs
			for (int k = 0; k < MAX_PLAYERS; ++k)
			{
				const int character = (k == 0) ? setup.mCharacter : setup.mOthers[k];
				mIsBadnik[k] = isBadnik(character);
				if (k < setup.mHumans && (size_t)k < mLooks.size() && mLooks[k].mGuest != 0)
					mIsBadnik[k] = false;
				if (mCast == CAST_MIXED && k >= setup.mHumans)
					mIsBadnik[k] = (((setup.mSeed * 2654435761u) >> ((k == setup.mHumans + 1) ? (k + 4) : (k + 5))) & 1) != (k == setup.mHumans + 1);		// The first two are different
				((k == 0) ? setup.mCharacter : setup.mOthers[k]) = character % MAX_PLAYERS;
			}
			mGame.start(setup);
			mCommands.clear();
			mHasVoted = false;
			mSayPause = 0.0f;
			mWaitTime = 0.0f;
			mIsReady = false;
			mLeaving = false;
			mStep = Step::PHRASE;
			mAsker = -1;
			mWho = (mMe == 0) ? 1 : 0;
			mMap->mMe = mMe;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				// Some of them come from a mod
				const guests::Look look = ((size_t)k < mLooks.size() && !mIsBadnik[k]) ? mLooks[k] : guests::Look();
				const int costume = mArt.getCostume(look);
				mFigure[k] = (costume >= 0) ? costume : mGame.getPlayer(k).mCharacter;
				mNames[k] = (costume >= 0) ? guests::getName(look, getGuestName(look.mGuest)) : Art::getName(mIsBadnik[k], mFigure[k]);
				mArt.getFace(mIsBadnik[k], mFigure[k], mMap->mFaces[k]);
				mShown[k] = 0.0f;
				mWalked[k] = 0.0f;
			}
			for (float& light : mRoomLight)
				light = 0.0f;
			mCamera = Vec2f(mGame.getPlayer(mMe).mX - 200.0f, (float)DECK_HEIGHT - 26.0f);
			mStepTime = 0.0f;
			mPending = Input();
			mMap->mJob.stop();
			mDarkness = 0.0f;
			mShake = 0.0f;
			mCaught = -1.0f;
			mNotice.clear();
			mCorrectVotes = 0;
			mLastPhase = Phase::PLAYING;
			mMap->mGame = &mGame;
			mMap->mNames = mNames;
			mMap->mTrail.clear();
			mMap->mCanTalk = false;
			mMap->mWho = mMap->mPlace = -1;
			mMap->mTitle = "THE " + upper(getMap().mPlace) + (mGame.getPlayer(mMe).mIsSpy ? "  -  AND YOUR SECRET JOBS" : "  -  AND YOUR JOBS");
			mMap->mMode = Board::Mode::MAP;
			setState(State::ROLE);
			playMusic(MUSIC_MAPS[mArt.getMapIndex()]);
			playSound(mGame.getPlayer(mMe).mIsSpy ? SFX_ALARM : SFX_ACCEPT);
		}

		bool Show::isMeeting() const
		{
			const Phase phase = mGame.getPhase();
			return phase == Phase::TALKING || phase == Phase::VOTING;
		}

		std::string Show::getLineText(const Line& line) const	{ return getText(line, mNames); }

		Color Show::getNameColor(int player, float alpha) const
		{
			// Spies know each other
			if (player == mMe)
				return withAlpha(GREEN, alpha);
			const bool known = mGame.getPlayer(mMe).mIsSpy && mGame.getPlayer(player).mIsSpy;
			return withAlpha(known ? RED : mGame.getPlayer(player).mIsHuman ? BLUE : 0xffffff, alpha);		// Friends on other consoles, too
		}


		bool Show::update(float timeElapsed)
		{
			timeElapsed = std::min(timeElapsed, 0.1f);
			mClock += timeElapsed;
			updateGuests();
			if (mState == State::LOBBY && mMapChoice < NUM_MAPS && mMapChoice != mArt.getMapIndex() && mClock > mMapChosenAt + 0.5f)
			{
				mArt.setMap(mMapChoice);
				mLoaded = false;
			}
			if (!mLoaded)
				mLoaded = !mArt.prepare();

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const uint32 pressed = hidKeysDown();
			const bool start = keys.Start.justPressed();
			const bool accept = (start || keys.A.justPressed());
			const bool back = (keys.Back.justPressed() || keys.B.justPressed());
			updateLink(timeElapsed);
			if (mLeaving)
			{
				if (accept)
				{
					playSound(SFX_BACK);
					mLeaving = false;
					closeShip();
					if (mState == State::LOBBY)
						return false;
					showIntro();
					setState(State::LOBBY);
					playMusic(MUSIC_LOBBY);
				}
				else if (back)
				{
					playSound(SFX_MOVE);
					mLeaving = false;
				}
				if (mLink != Link::NONE && mState == State::GAME)
					updateGame(timeElapsed);			// The others don't wait
				return true;
			}

			mTime += timeElapsed;
			switch (mState)
			{
				case State::LOBBY:
					if (back)
					{
						playSound(SFX_BACK);
						if (mLink == Link::NONE)
							return false;
						closeShip();
						break;
					}
					updateLobby(accept);
					break;

				case State::SHIPS:
					updateShips(accept, back);
					break;

				case State::LOADING:
					if (mLoaded)
						startGame();
					break;

				case State::ROLE:
					if (mTime > 5.0f || (accept && mTime > 0.8f))
					{
						if (mLink != Link::NONE)
							spynet::LockedSession()->setLoaded();
						setState(State::GAME);
					}
					break;

				case State::GAME:
					if (start && !mMap->mJob.isActive() && !isMeeting())
					{
						playSound(SFX_MOVE);
						mLeaving = true;
						break;
					}
					(void)pressed;
					updateGame(timeElapsed);
					break;

				case State::RESULT:
					if (mTime > 1.5f && (accept || back))
					{
						playSound(accept ? SFX_ACCEPT : SFX_BACK);
						showIntro();
						setState(State::LOBBY);
						playMusic(MUSIC_LOBBY);
					}
					break;
			}
			return true;
		}

		void Show::updateLobby(bool accept)
		{
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			if (keys.Up.justPressedOrRepeat())
			{
				mRow = (mRow + NUM_ROWS - 1) % NUM_ROWS;
				playSound(SFX_MOVE);
			}
			if (keys.Down.justPressedOrRepeat())
			{
				mRow = (mRow + 1) % NUM_ROWS;
				playSound(SFX_MOVE);
			}
			const int change = keys.Right.justPressedOrRepeat() ? 1 : keys.Left.justPressedOrRepeat() ? -1 : 0;
			if (change != 0 && !canChange(mRow))
				playSound(SFX_WRONG);
			else if (change != 0)
			{
				playSound(SFX_MOVE);
				switch (mRow)
				{
					case ROW_PLAY:
						mPlay = (mPlay + change + 3) % 3;
						mLinkProblem.clear();
						if (!isTogether())
							mRole = std::min(mRole, 2);
						break;
					case ROW_MAP:
						mMapChoice = (mMapChoice + change + NUM_MAPS + 1) % (NUM_MAPS + 1);
						mMapChosenAt = mClock;
						break;
					case ROW_CAST:
						mCast = (mCast + change + NUM_CASTS) % NUM_CASTS;
						mCharacter %= getNumCharacters();
						if (mCast == CAST_BADNIKS)
							chooseLook(guests::Look());
						break;
					case ROW_SIZE:
						mSize = (mSize + change + NUM_SIZES) % NUM_SIZES;
						if (mSize == 0 && isTogether() && mRole == ROLE_FRIENDS)
							mSize = (change > 0) ? 1 : (NUM_SIZES - 1);			// Two spies are too many for six
						break;
					case ROW_ROLE:
					{
						const int roles = isTogether() ? 4 : 3;
						mRole = (std::min(mRole, roles - 1) + change + roles) % roles;
						if (mRole == ROLE_FRIENDS)
							mSize = std::max(mSize, 1);
						break;
					}
					case ROW_SPECIALS:
						mSpecials = !mSpecials;
						break;
					default:
						changeCharacter(change);
						break;
				}
			}
			const int otherColor = (mRow != ROW_CHARACTER || mLook.mGuest == 0) ? 0 : keys.R.justPressedOrRepeat() ? 1 : keys.L.justPressedOrRepeat() ? -1 : 0;
			if (otherColor != 0)
			{
				playSound(SFX_MOVE);
				guests::Look look = mLook;
				for (int k = 0; k < guests::NUM_DYES; ++k)
				{
					look.mDye = (uint8_t)((look.mDye + otherColor + guests::NUM_DYES) % guests::NUM_DYES);
					if (mLink == Link::NONE || !spynet::LockedSession()->isTaken(look))
						break;
				}
				chooseLook(look);
			}
			if (accept && mTime > 0.3f && !mArt.hasFailed())
			{
				if (mLink == Link::HOST)
				{
					bool starts = false;
					if (spynet::getLinkState() == spynet::LinkState::CONNECTED)
					{
						spynet::LockedSession session;
						starts = (session->getPeople().size() >= 2);
						if (starts)
						{
							session->startRound((uint32)svcGetSystemTick());
							mRound = session->getRound();
						}
					}
					playSound(starts ? SFX_ACCEPT : SFX_WRONG);
					if (starts)
						startLoading();
				}
				else if (mLink == Link::GUEST)
					playSound(SFX_WRONG);				// That's up to the host
				else if (mPlay == PLAY_ALONE)
				{
					playSound(SFX_ACCEPT);
					startLoading();
				}
				else
				{
					playSound(SFX_ACCEPT);
					mLinkProblem.clear();
					mRound = 0;
					mPeople.clear();
					mChosenAt = mClock;
					if (mPlay == PLAY_OPEN)
					{
						mLink = Link::HOST;
						spynet::open(journal::getSwapId(), profile::getNickname(), (uint8_t)mCharacter);
						tellAboutGuests();
					}
					else
					{
						mLink = Link::GUEST;
						mShipCursor = 0;
						spynet::search(journal::getSwapId(), profile::getNickname(), (uint8_t)mCharacter);
						tellAboutGuests();
						setState(State::SHIPS);
					}
				}
			}
		}

		std::vector<uint32_t> Show::getKnownGuests() const
		{
			std::vector<uint32_t> ids;
			for (const guests::Info& info : mGuests)
				ids.push_back(info.mId);
			return ids;
		}

		std::string Show::getGuestName(uint32 id) const
		{
			for (const guests::Info& info : mGuests)
			{
				if (info.mId == id)
					return info.mName;
			}
			return "GUEST";
		}

		void Show::tellAboutGuests()
		{
			spynet::LockedSession session;
			session->setKnownGuests(getKnownGuests());
			session->setLook(mLook);
		}

		void Show::updateGuests()
		{
			// The mods folder gets read in the background
			const bool isBusy = guests::isBusy();
			if (mGuestsBusy || mGuests.empty())
			{
				mGuests = guests::getAll();
				if (mLink != Link::NONE)
					spynet::LockedSession()->setKnownGuests(getKnownGuests());
			}
			mGuestsBusy = isBusy;
		}

		void Show::chooseLook(const guests::Look& look)
		{
			mLook = look;
			mChosenAt = mClock;
			if (mLink != Link::NONE)
				spynet::LockedSession()->setLook(look);
		}

		void Show::changeCharacter(int change)
		{
			// First the crew, then the guests from the mods
			std::vector<uint32_t> guestIds;
			if (mCast != CAST_BADNIKS)
				guestIds = (mLink == Link::NONE) ? getKnownGuests() : std::vector<uint32_t>(spynet::LockedSession()->getCommonGuests());
			const int numCharacters = getNumCharacters();
			const int total = numCharacters + (int)guestIds.size();
			int place = mCharacter;
			for (size_t k = 0; k < guestIds.size() && mLook.mGuest != 0; ++k)
			{
				if (guestIds[k] == mLook.mGuest)
					place = numCharacters + (int)k;
			}
			for (int k = 0; k < total; ++k)
			{
				place = (place + change + total) % total;
				if (place >= numCharacters)
				{
					guests::Look look;
					look.mGuest = guestIds[place - numCharacters];
					for (int dye = 0; dye < guests::NUM_DYES && mLink != Link::NONE && spynet::LockedSession()->isTaken(look); ++dye)
						look.mDye = (uint8_t)((look.mDye + 1) % guests::NUM_DYES);
					chooseLook(look);
					return;
				}
				if (mLink != Link::NONE && spynet::LockedSession()->isTaken((uint8_t)place))
					continue;						// Everybody's somebody else
				mCharacter = place;
				if (mLink != Link::NONE)
					spynet::LockedSession()->setCharacter((uint8_t)place);
				chooseLook(guests::Look());
				return;
			}
		}

		std::string Show::getLookName(int character, const guests::Look& look) const
		{
			if (look.mGuest == 0)
				return getCharacterName(character);
			const std::string original = getGuestName(look.mGuest);
			return (look.mDye == 0) ? original : (guests::getName(look, original) + ", the " + guests::getColor(look.mDye) + " " + original);
		}

		int Show::getNumCharacters() const						{ return (mCast == CAST_MIXED) ? (2 * MAX_PLAYERS) : MAX_PLAYERS; }
		bool Show::isBadnik(int character) const				{ return mCast == CAST_BADNIKS || (mCast == CAST_MIXED && character >= MAX_PLAYERS); }
		const std::string& Show::getCharacterName(int character) const	{ return Art::getName(isBadnik(character), character % MAX_PLAYERS); }

		bool Show::isTogether() const	{ return (mLink != Link::NONE || mPlay != PLAY_ALONE); }

		int Show::getNumSpies(int humans) const
		{
			const int spies = GROUP_SPIES[mSize];
			return (isTogether() && mRole == ROLE_FRIENDS) ? std::max(spies, std::min(humans, (GROUP_SIZES[mSize] - 1) / 3)) : spies;
		}

		bool Show::canChange(int row) const
		{
			if (row == ROW_CHARACTER)
				return true;
			if (mLink != Link::NONE)
				return (mLink == Link::HOST && row != ROW_PLAY);
			return (row == ROW_PLAY || mPlay != PLAY_JOIN);
		}


		// ----- Together with others -----

		void Show::closeShip()
		{
			if (mLink == Link::NONE)
				return;
			spynet::end();
			mLink = Link::NONE;
			mPeople.clear();
			if (mState == State::LOBBY || mState == State::SHIPS)
			{
				showIntro();
				setState(State::LOBBY);
			}
		}

		void Show::goOnAlone(const char* notice)
		{
			// Everything's here, so it goes on from right there
			spynet::end();
			mLink = Link::NONE;
			mPeople.clear();
			Command leave;
			leave.mKind = Command::LEAVE;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (k != mMe)
					mGame.apply(k, leave);
			}
			mNotice = notice;
			mNoticeTime = -2.0f;				// That's important, so it stays longer
			playSound(SFX_ALARM);
		}

		void Show::updateShips(bool accept, bool back)
		{
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			if (back)
			{
				playSound(SFX_BACK);
				closeShip();
				return;
			}
			const spynet::LinkState link = spynet::getLinkState();
			if (link == spynet::LinkState::CONNECTED)
			{
				playSound(SFX_ACCEPT);
				mRow = ROW_CHARACTER;
				setState(State::LOBBY);
				return;
			}
			if (link != spynet::LinkState::SEARCHING)
				return;
			const uint32 selected = (mShipCursor < (int)mShips.size()) ? mShips[mShipCursor].mNumber : 0;
			mShips = spynet::getShips();
			for (int k = 0; k < (int)mShips.size(); ++k)
			{
				if (mShips[k].mNumber == selected)
					mShipCursor = k;				// Others come and go
			}
			const int count = (int)mShips.size();
			mShipCursor = clamp(mShipCursor, 0, std::max(count - 1, 0));
			if (count == 0)
				return;
			const int change = keys.Down.justPressedOrRepeat() ? 1 : keys.Up.justPressedOrRepeat() ? -1 : 0;
			if (change != 0 && count > 1)
			{
				mShipCursor = (mShipCursor + change + count) % count;
				playSound(SFX_MOVE);
			}
			if (accept)
			{
				const spynet::Ship& ship = mShips[mShipCursor];
				if (ship.mOtherBuild || ship.mPeople >= spynet::MAX_HUMANS)
					playSound(SFX_WRONG);
				else
				{
					playSound(SFX_ACCEPT);
					mHostName = ship.mName;
					spynet::join(ship.mNumber);
				}
			}
		}

		void Show::updateLink(float timeElapsed)
		{
			mSayPause = std::max(mSayPause - timeElapsed, 0.0f);
			if (mLink == Link::NONE)
				return;
			const spynet::LinkState link = spynet::getLinkState();
			if (link == spynet::LinkState::FAILED)
			{
				if (mState == State::GAME || mState == State::ROLE)
				{
					goOnAlone((mLink == Link::GUEST) ? "THE CAPTAIN IS GONE! CPUs TAKE OVER" : "CONNECTION LOST! CPUs TAKE OVER");
					return;
				}
				playSound(SFX_WRONG);
				mLink = Link::NONE;
				mPeople.clear();
				mLinkProblem = spynet::getProblem();
				if (mState != State::RESULT)
				{
					showIntro();
					setState(State::LOBBY);
				}
				return;
			}
			if (link != spynet::LinkState::CONNECTED)
				return;

			bool starts = false;
			{
				spynet::LockedSession session;
				if (mPeople.size() != session->getPeople().size() && mState == State::LOBBY)
					playSound((mPeople.size() < session->getPeople().size()) ? SFX_ACCEPT : SFX_BACK);
				mPeople = session->getPeople();
				mIsUnderWay = session->isPlaying();
				if (mLink == Link::HOST)
				{
					spynet::Settings settings;
					settings.mCast = (uint8_t)mCast;
					settings.mSize = (uint8_t)mSize;
					settings.mRole = (uint8_t)mRole;
					settings.mSpecials = mSpecials ? 1 : 0;
					settings.mMap = (uint8_t)mMapChoice;
					session->setSettings(settings);
				}
				else
				{
					if (mState == State::LOBBY)
					{
						mCast = session->getSettings().mCast % NUM_CASTS;
						mSize = std::min((int)session->getSettings().mSize, NUM_SIZES - 1);
						mRole = std::min((int)session->getSettings().mRole, ROLE_FRIENDS);
						mSpecials = (session->getSettings().mSpecials != 0);
						mMapChoice = std::min((int)session->getSettings().mMap, NUM_MAPS);
					}
					// Another round
					if (session->getRound() != mRound)
					{
						mRound = session->getRound();
						starts = session->isPlaying() && session->isInRound();
					}
				}
			}
			if (mState == State::LOBBY && (mLink == Link::HOST || mClock > mChosenAt + 1.0f))
			{
				for (const spynet::Person& person : mPeople)
				{
					// Somebody else could have been faster
					if (person.mId == journal::getSwapId() && person.mCharacter != mCharacter)
					{
						mCharacter = person.mCharacter;
						spynet::LockedSession()->setCharacter(person.mCharacter);
					}
					if (person.mId == journal::getSwapId() && !(person.mLook == mLook))
						chooseLook(person.mLook);
				}
			}
			if (starts)
			{
				playSound(SFX_ACCEPT);
				mLeaving = false;
				startLoading();
			}
			if (mState == State::LOBBY)
			{
				// Who's here
				mMap->mMode = Board::Mode::TEXT;
				mMap->mTitle = (mLink == Link::HOST) ? "YOUR SHIP" : (mHostName + "'s SHIP");
				mMap->mLines = { "On board:" };
				for (size_t k = 0; k < mPeople.size(); ++k)
					mMap->mLines.push_back("   " + mPeople[k].mName + ((k == 0) ? " (captain)" : "") + ":  " + getLookName(mPeople[k].mCharacter, mPeople[k].mLook));
				if ((int)mPeople.size() < spynet::MAX_HUMANS)
					mMap->mLines.push_back("   ... and room for " + std::to_string(spynet::MAX_HUMANS - (int)mPeople.size()) + " more");
				mMap->mLines.push_back("CPUs play everybody else.");
			}
		}

		Input Show::readInput()
		{
			const uint32 held = mLeaving ? 0 : hidKeysHeld();
			Input input;
			input.mMove = (held & KEY_RIGHT) ? 1 : (held & KEY_LEFT) ? -1 : 0;
			input.mUp = (held & KEY_UP) != 0;
			input.mDown = (held & KEY_DOWN) != 0;
			input.mJumpHeld = (held & (KEY_A | KEY_B)) != 0;
			return input;
		}

		void Show::updateGame(float timeElapsed)
		{
			const uint32 pressed = mLeaving ? 0 : hidKeysDown();
			const uint32 held = mLeaving ? 0 : hidKeysHeld();
			const Player& me = mGame.getPlayer(mMe);
			mPhaseTime += timeElapsed;
			mNoticeTime += timeElapsed;
			mShake = std::max(mShake - timeElapsed, 0.0f);
			if (mCaught >= 0.0f)
				mCaught += timeElapsed;

			if (mGame.getPhase() == Phase::PLAYING)
			{
				if (mMap->mJob.isActive())
				{
					updateJob(timeElapsed);
				}
				else
				{
					mPending.mJump |= (pressed & (KEY_A | KEY_B)) != 0;
					mPending.mUse |= (pressed & KEY_X) != 0;
					mPending.mCapture |= (pressed & KEY_Y) != 0;
					mPending.mSpecial |= (pressed & (me.mIsSpy ? KEY_SELECT : (KEY_SELECT | KEY_Y))) != 0;
					if (me.mIsSpy && (pressed & KEY_L))
						mPending.mSabotage = Sabotage::LIGHTS;
					else if (me.mIsSpy && (pressed & KEY_R))
						mPending.mSabotage = Sabotage::ENGINE;
				}
			}
			else if (mMap->mJob.isActive())
			{
				closeJob();
				send(Command::CANCEL);
			}

			// Always the same speed, and faster for those who only watch. A guest is as fast as the host, and always a tiny bit behind
			const bool isWatching = canSpeedUp() && (held & KEY_R) != 0;
			float speed = isWatching ? 4.0f : 1.0f;
			bool waits = false;
			if (mLink == Link::GUEST)
			{
				spynet::LockedSession session;
				if (session->getNumWaiting() == 0 && !session->isInRound())
					waits = true;
				session->setInput(takeFrame());
				speed = 1.0f + 0.2f * (float)std::max(session->getNumWaiting() - 4, 0);
			}
			if (waits)
			{
				goOnAlone("OUT OF STEP! CPUs TAKE OVER");
				return;
			}
			mStepTime = std::min(mStepTime + timeElapsed * speed, (speed > 1.0f) ? 0.3f : 0.1f);
			while (mStepTime >= 1.0f / 60.0f && mState == State::GAME)
			{
				std::vector<spynet::Frame> frames;
				if (mLink == Link::NONE)
				{
					frames.resize((size_t)mMe + 1);
					frames[mMe] = takeFrame();
				}
				else
				{
					spynet::LockedSession session;
					const uint64_t now = spynet::getTime();
					if (mLink == Link::HOST && (mGame.getTick() > 0 || session->isEverybodyLoaded(now)))
						frames = session->addStep(takeFrame(), now);
					else if (mLink == Link::GUEST)
						session->takeStep(frames);
				}
				if (frames.empty())
				{
					// Nothing yet
					mWaitTime += timeElapsed;
					mStepTime = 0.0f;
					break;
				}
				mWaitTime = 0.0f;
				mStepTime -= 1.0f / 60.0f;
				Input inputs[MAX_PLAYERS];
				for (size_t k = 0; k < frames.size() && (int)k < mGame.getNumPlayers(); ++k)
				{
					inputs[k] = frames[k].mInput;
					if (frames[k].mCommand.mKind == Command::LEAVE)
					{
						mNotice = mNames[k] + " IS A CPU FROM NOW ON";
						mNoticeTime = -2.0f;
						playSound(SFX_ALARM);
					}
					mGame.apply((int)k, frames[k].mCommand);
				}
				mGame.update(inputs);
				if (mLink != Link::NONE && (mGame.getTick() % spynet::Session::CHECK_EVERY) == 0)
					spynet::LockedSession()->addChecksum(mGame.getTick(), mGame.getChecksum());
				for (int k = 0; k < mGame.getNumPlayers(); ++k)
					mWalked[k] += (mGame.getPlayer(k).mSpeedX == 0.0f) ? 1.0f : (0.4f + std::fabs(mGame.getPlayer(k).mSpeedX) * 0.35f);
				takeEvents();
			}

			if (mGame.getPhase() != mLastPhase)
			{
				mLastPhase = mGame.getPhase();
				mPhaseTime = 0.0f;
				mHasVoted = false;
				mIsReady = false;
				if (mLastPhase == Phase::TALKING)
				{
					mPhrase = 0;
					mShowsPhrases = true;
					mChatBack = 0;
					mThinkPause = 0.0f;
					mGroup = 1;
					mStep = Step::PHRASE;
					mQuestionTick = 0;
					mQuestion = Line();
					mIdleTime = 60.0f;
					mMyRoom = getOwnRoom();
					mPlace = mMyRoom;
					mWho = (mMe == 0) ? 1 : 0;
					showNotes();
				}
				else if (mLastPhase == Phase::VOTING)
				{
					mCursor = mGame.getNumPlayers();
					mMap->takePick();				// The last one was still meant for the talking
					playSound(SFX_VOTE);
				}
				else if (mLastPhase == Phase::PLAYING)
				{
					if (me.mWasThrown && mCaught < 0.0f)
						mCaught = 0.0f;				// Told what there still is to do
					mMap->mMode = Board::Mode::MAP;
					mMap->mTitle = "THE " + upper(getMap().mPlace) + (me.mIsSpy ? "  -  AND YOUR SECRET JOBS" : "  -  AND YOUR JOBS");
					mMap->mTrail.clear();
					mCamera = Vec2f(me.mX - 200.0f, me.mY - 160.0f);
				}
			}
			if (mGame.getPhase() == Phase::PLAYING && !me.mIsOut)
				mMap->addToTrail(Vec2f(me.mX, me.mY));
			if (isMeeting() && !mLeaving)
				updateMeeting();
			if (isMeeting())
				updateBoard();
			updateMusic();

			// Where to look, and what there is to see
			const float smooth = std::min(timeElapsed * 9.0f, 1.0f);
			const float goalX = clamp(me.mX + (me.mToRight ? 24.0f : -24.0f) - 200.0f, 0.0f, (float)(getMap().getWidth() - 400));
			const float goalY = clamp(me.mY - 160.0f, -26.0f, (float)(getMap().getHeight() - 206));
			mCamera.x += (goalX - mCamera.x) * smooth;
			mCamera.y += (goalY - mCamera.y) * smooth;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				const float goal = mGame.canSee(mMe, k) ? 1.0f : 0.0f;
				mShown[k] += clamp(goal - mShown[k], -timeElapsed * 5.0f, timeElapsed * 8.0f);
			}
			const int room = me.getRoom();
			for (int k = 0; k < NUM_ROOMS; ++k)
			{
				float goal = me.mIsOut ? 0.85f : (k == room) ? 1.0f : 0.0f;
				if (!me.mIsOut && k != room && k / getMap().mPerDeck == room / getMap().mPerDeck && std::abs(k - room) == 1)
				{
					const float wall = (float)(std::max(k, room) % getMap().mPerDeck * ROOM_WIDTH);
					goal = (std::fabs(me.mX - wall) < 76.0f) ? 0.9f : 0.0f;
				}
				mRoomLight[k] += clamp(goal - mRoomLight[k], -timeElapsed * 4.0f, timeElapsed * 4.0f);
			}
			const float dark = (me.mIsSpy || me.mIsOut) ? 0.0f : (mGame.getSabotage() == Sabotage::LIGHTS) ? 1.0f : (1.0f - mGame.getLight(me.getDeck()));
			mDarkness += clamp(dark - mDarkness, -timeElapsed * 2.0f, timeElapsed * 3.0f);
		}

		spynet::Frame Show::takeFrame()
		{
			spynet::Frame frame;
			if (!mMap->mJob.isActive() && mGame.getPhase() == Phase::PLAYING)
			{
				frame.mInput = readInput();
				frame.mInput.mJump = mPending.mJump;
				frame.mInput.mUse = mPending.mUse;
				frame.mInput.mCapture = mPending.mCapture;
				frame.mInput.mSpecial = mPending.mSpecial;
				frame.mInput.mSabotage = mPending.mSabotage;
			}
			mPending = Input();
			if (!mCommands.empty())
			{
				frame.mCommand = mCommands.front();
				mCommands.erase(mCommands.begin());
			}
			return frame;
		}

		void Show::send(uint8_t kind, Say say, int who, int place)
		{
			Command command;
			command.mKind = kind;
			command.mSay = say;
			command.mWho = (int8_t)who;
			command.mPlace = (int8_t)place;
			mCommands.push_back(command);
		}

		bool Show::canSpeedUp() const
		{
			// Not while somebody else is still busy
			if (mLink == Link::GUEST)
				return false;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (mGame.getPlayer(k).mIsHuman && !mGame.getPlayer(k).mIsOut)
					return false;
			}
			return true;
		}

		void Show::updateMusic()
		{
			if (mState != State::GAME)
				return;
			if (mGame.getPhase() == Phase::PLAYING)
				playMusic((mGame.getSabotage() == Sabotage::ENGINE && mGame.getSabotageTicks() < 13 * TICKS) ? MUSIC_ALARM : MUSIC_MAPS[mArt.getMapIndex()]);
			else if (isMeeting())
				playMusic(MUSIC_MEETING);
			songlayers::setTension(mTension.update(mGame));			// Its layers
		}

		void Show::takeEvents()
		{
			const Player& me = mGame.getPlayer(mMe);
			EventInfo info;
			while (mGame.takeEvent(info))
			{
				const bool isMine = (info.mWho == mMe);
				const bool isVisible = (info.mWho >= 0 && mGame.canSee(mMe, info.mWho));
				switch (info.mEvent)
				{
					case Event::CAPTURE:
						if (isMine)
						{
							mCaught = 0.0f;
							mShake = 0.6f;
							closeJob();
							playSound(SFX_CAPTURE);
						}
						else if (me.mIsOut || (!mGame.getCapsules().empty() && mGame.canSeePlace(mMe, mGame.getCapsules().back().mX, mGame.getCapsules().back().mDeck)))
						{
							mShake = 0.3f;
							playSound(SFX_CAPTURE);
						}
						break;
					case Event::JUMP:		if (isMine) playSound(SFX_JUMP);  break;
					case Event::SPRING:		if (isMine || isVisible) playSound(SFX_SPRING);  break;
					case Event::JOB_DONE:	if (isMine) playSound(SFX_ACCEPT);  break;
					case Event::VENT:		if (isMine || isVisible) playSound(SFX_VENT);  break;
					case Event::BUSY:		if (isMine) openJob(me.mStation);  break;
					case Event::ALARM:
						closeJob();
						mShake = 0.4f;
						playSound(SFX_ALARM);
						break;
					case Event::SABOTAGE:
						mNotice = (mGame.getSabotage() == Sabotage::LIGHTS) ? std::string("SOMEBODY TURNED OFF THE LIGHTS!") : ("THE " + upper(getMap().mEngine) + " IS OVERHEATING!");
						mNoticeTime = 0.0f;
						playSound(SFX_ALARM);
						break;
					case Event::TRICK:
						mNotice = me.mIsSpy ? "ONE MORE SECRET JOB DONE!" : "SOMETHING IS BROKEN AGAIN!";
						mNoticeTime = 0.0f;
						playSound(SFX_CAPTURE);
						break;
					case Event::LEVER:
						if (isMine || me.getDeck() >= getMap().mBrightDecks)
							playSound(SFX_ACCEPT);
						break;
					case Event::REPAIRED:
						mNotice = "FIXED! BACK TO WORK";
						mNoticeTime = 0.0f;
						playSound(SFX_ACCEPT);
						break;
					case Event::NOISE:
						if (!isMine)
						{
							mNotice = mNames[info.mWho] + " MAKES A LOT OF NOISE!  " + getRoomName(getRoomAt(mGame.getNoise().mX, (float)getFloor(mGame.getNoise().mDeck)));
							mNoticeTime = -2.0f;
							mShake = std::max(mShake, 0.3f);
							playSound(SFX_ALARM);
						}
						break;
					case Event::SCAN:
						if (isMine)
						{
							mNotice = "YOUR SCANNER: SOMEBODY'S GONE!";
							mNoticeTime = -1.0f;
							playSound(SFX_CALLED);
						}
						break;
					case Event::SKILL:
						if (isMine)
							playSound(SFX_ACCEPT);
						break;
					case Event::SHIELD:
						if (me.mRole == Role::GUARDIAN && me.mIsOut)
						{
							mNotice = "YOU LOOK AFTER " + mNames[info.mWho];
							mNoticeTime = 0.0f;
							playSound(SFX_ACCEPT);
						}
						break;
					case Event::SHIELDED:
						if (isMine || isVisible)
						{
							mNotice = isMine ? std::string("SAVED BY A FLICKY!  THAT WAS A SPY!") : ("A FLICKY PROTECTS " + mNames[info.mWho] + "!");
							mNoticeTime = -1.0f;
							mShake = 0.3f;
							playSound(SFX_SPRING);
						}
						break;
					case Event::LINE:		playSound((!mGame.getLines().empty() && mGame.getLines().back().mWho == mMe) ? SFX_CALLED : SFX_LINE);  break;
					case Event::VOTED:		playSound(SFX_VOTE);  break;
					case Event::THROWN:
						if (info.mWho >= 0)
						{
							if (mGame.getVote(mMe) == info.mWho && mGame.getPlayer(info.mWho).mIsSpy)
								++mCorrectVotes;
							playSound(SFX_THROWN);
						}
						break;
					case Event::OVER:		finish();  return;
					default:				break;
				}
			}
		}

		void Show::finish()
		{
			const bool isSpy = mGame.getPlayer(mMe).mIsSpy;
			mWon = (mGame.haveSpiesWon() == isSpy);
			if (mLink == Link::HOST)
				spynet::LockedSession()->endRound();
			mLeaving = false;
			mRings = onResult(isSpy, mWon, (uint32)mGame.getNumCaptures(mMe), (uint32)mCorrectVotes, (!isSpy && mGame.isThrownOut(mGame.getRobotnik())) ? 40 : 0);
			mMap->mJob.stop();
			mMap->mMode = Board::Mode::TEXT;
			mMap->mLines.clear();
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				const Player& player = mGame.getPlayer(k);
				String text;
				const std::string name = mNames[k] + ((k < (int)mNicknames.size() && k != mMe) ? (" (" + mNicknames[k] + ")") : std::string());
				if (player.mIsSpy)
					text.format("%s:  SPY!  %d locked up", name.c_str(), mGame.getNumCaptures(k));
				else
					text.format("%s:  %d of %d jobs", name.c_str(), player.getJobsDone(), (int)player.mJobs.size());
				if (k == mGame.getRobotnik())
					text << ",  ROBOTNIK!";
				else if (player.mRole != Role::NONE)
					text << ",  " << getRoleName(player.mRole);
				if (player.mIsOut)
					text << (player.mWasThrown ? ",  thrown out" : ",  locked up");
				mMap->mLines.push_back(text.toStdString());
			}
			mMap->mTitle = mWon ? "WELL DONE!" : "NEXT TIME!";
			setState(State::RESULT);
			playMusic(mWon ? MUSIC_WON : MUSIC_LOST);
		}


		// ----- The work -----

		void Show::openJob(int station)
		{
			if (station < 0)
				return;
			mArt.setBackdrop(station);
			mMap->mJob.start(station, mGame.getPlayer(mMe).mTampers, (uint32)svcGetSystemTick());
			mMap->mMode = Board::Mode::JOB;
			mMap->takeControls();
			playSound(SFX_MOVE);
		}

		void Show::closeJob()
		{
			mMap->mJob.stop();
			if (mMap->mMode == Board::Mode::JOB)
				mMap->mMode = Board::Mode::MAP;
		}

		void Show::updateJob(float timeElapsed)
		{
			LittleGame& job = mMap->mJob;
			LittleGame::Controls controls = mMap->takeControls();
			controls.mPressed = mLeaving ? 0 : hidKeysDown();
			controls.mKeys = mLeaving ? 0 : hidKeysHeld();
			job.update(std::min(timeElapsed, 0.05f), controls);
			const uint8 sound = job.takeSound();
			if (sound != 0)
				playSound(sound);
			if (job.isOver())
			{
				closeJob();
				send(Command::FINISH);
			}
			else if (job.wantsToStop())
			{
				closeJob();
				send(Command::CANCEL);
				playSound(SFX_BACK);
			}
		}


		// ----- The meeting -----

		void Show::showNotes()
		{
			mMap->mMode = Board::Mode::NOTES;
			mMap->mTitle = "WHERE YOU SAW THEM LAST";
			mMap->mCanTalk = !mGame.getPlayer(mMe).mIsOut;
			mMap->takePick();
		}

		void Show::updateBoard()
		{
			// The bottom screen shows either the notes, or all the sentences to tap
			const bool isTalking = (mGame.getPhase() == Phase::TALKING) && !mGame.getPlayer(mMe).mIsOut;
			mMap->mCanTalk = isTalking;
			if (mGame.getPhase() == Phase::VOTING)
			{
				const bool hasVoted = (mGame.getVote(mMe) != Game::NO_VOTE);
				mMap->mMode = Board::Mode::VOTE;
				mMap->mHasVoted = (mHasVoted || hasVoted);
				mMap->mWho = hasVoted ? std::max(mGame.getVote(mMe), -1) : (mCursor < mGame.getNumPlayers()) ? mCursor : -1;
				mMap->mTitle = mMap->mHasVoted ? "THE VOTE" : "THE VOTE  -  TAP SOMEBODY";
				return;
			}
			mMap->mIsReady = mIsReady;
			mMap->mSentence = (isTalking && mStep != Step::PHRASE) ? getLineText(getMessage()) : std::string();
			mMap->mWho = (isTalking && mStep == Step::WHO) ? mWho : -1;
			mMap->mPlace = (isTalking && mStep == Step::PLACE) ? mPlace : -1;
			const bool showsPhrases = isTalking && mShowsPhrases && mStep == Step::PHRASE;
			mMap->mMode = showsPhrases ? Board::Mode::TALK : Board::Mode::NOTES;
			if (!showsPhrases)
			{
				mMap->mTitle = "WHERE YOU SAW THEM LAST";
				return;
			}
			mMap->mTitle = (mGroup == 0 && mQuestion.mFrom >= 0) ? ("ANSWER " + mNames[mQuestion.mFrom] + "!") : std::string("WHAT TO SAY?");
			mMap->mTabs.clear();
			for (int group = 0; group < NUM_GROUPS; ++group)
			{
				const Phrases phrases = getPhrases(group);
				mMap->mTabs.push_back(phrases.mList.empty() ? std::string() : std::string(phrases.mTitle));
			}
			mMap->mPhrases.clear();
			for (const Line& line : getPhrases(mGroup).mList)
				mMap->mPhrases.push_back(getLineText(line));
			mMap->mQuick.clear();
			for (const Line& line : getQuickOnes())
				mMap->mQuick.push_back((line.mSay == Say::ASK_VOTE) ? "VOTE FOR WHO?" : (line.mSay == Say::ASK_PROOF) ? "ANY PROOF?" : (line.mSay == Say::ASK_SKIP) ? "DO WE SKIP?" : (line.mSay == Say::ASK_LAST) ? "LAST SEEN?" : "WHERE WERE YOU?");
			mMap->mTab = mGroup;
			mMap->mPhrase = mPhrase;
		}

		int Show::getOwnRoom() const
		{
			// A spy who's just been at the wrong place would rather tell where they were before
			const Player& me = mGame.getPlayer(mMe);
			const int room = me.getRoom();
			if (me.mIsSpy && room == mGame.getMeetingPlace())
			{
				for (size_t k = mMap->mTrail.size(); k > 0; --k)
				{
					const int before = getRoomAt(mMap->mTrail[k - 1].x, mMap->mTrail[k - 1].y);
					if (before != room)
						return before;
				}
			}
			return room;
		}

		std::vector<Line> Show::getQuickOnes() const
		{
			std::vector<Line> lines(4);
			lines[0].mSay = Say::ASK_VOTE;
			lines[1].mSay = Say::ASK_PROOF;
			lines[2].mSay = Say::ASK_ALL;
			lines[3].mSay = Say::ASK_SKIP;
			if (!mGame.getCapsules().empty())
			{
				lines[2].mSay = Say::ASK_LAST;
				lines[2].mWho = (int8_t)mGame.getCapsules().back().mWho;
			}
			for (Line& line : lines)
				line.mFrom = (int8_t)mMe;
			return lines;
		}

		Show::Phrases Show::getPhrases(int group) const
		{
			Phrases phrases;
			const auto add = [&](Say say, int who = -1, int place = -1)
			{
				Line line;
				line.mSay = say;
				line.mFrom = (int8_t)mMe;
				line.mWho = (int8_t)(needsWho(say) ? who : -1);
				line.mPlace = (int8_t)(needsPlace(say) ? place : -1);
				line.mIsDirect = mGame.isDirect(mMe, line.mWho);
				phrases.mList.push_back(line);
			};
			const Player& me = mGame.getPlayer(mMe);
			const auto addRole = [&](Role role)
			{
				add(Say::MYROLE);
				phrases.mList.back().mExtra = (int8_t)role;
			};
			const auto addRoles = [&](int most)
			{
				if (!mGame.hasRoles())
					return;
				if (!me.mIsSpy && me.mRole != Role::NONE)
					addRole(me.mRole);
				for (int k = 0; me.mIsSpy && k < most; ++k)
					addRole((Role)(1 + (k + (int)Role::ENGINEER - 1) % NUM_CREW_ROLES));			// Whatever sounds good
				add(Say::NOROLE);
			};
			const auto addJobs = [&](int most)
			{
				// What's done, or what a spy could have done around there
				int count = 0;
				for (int k = 0; k < NUM_STATIONS && count < most; ++k)
				{
					bool fits = me.mIsSpy && (getMap().mStations[k].mRoom == mMyRoom || std::abs(getMap().mStations[k].mRoom - mMyRoom) == 1);
					for (const Job& job : me.mJobs)
						fits = fits || (!me.mIsSpy && job.mDone && job.mStation == k);
					if (!fits)
						continue;
					add(Say::MYJOB);
					phrases.mList.back().mPlace = (int8_t)getMap().mStations[k].mRoom;
					phrases.mList.back().mExtra = (int8_t)k;
					++count;
				}
			};
			const auto addVictims = [&](Say say)
			{
				for (const Capsule& capsule : mGame.getCapsules())
				{
					const std::vector<Note>& notes = mGame.getNotes(mMe, capsule.mWho);
					if (say != Say::LASTSEEN || !notes.empty())
						add(say, capsule.mWho, notes.empty() ? -1 : notes.back().mRoom);
				}
			};
			const auto addExcuses = [&](int from)
			{
				// First of all what the others can't deny
				if (mGame.isAboutCapsule() && mGame.getCaller() == mMe)
					add(Say::NOTSELF);
				if (mGame.wasDark())
					add(Say::DARK);
				if (mGame.wasBroken())
					add(Say::REPAIR);
				if (from >= 0)
				{
					add(Say::FRAMED, from);
					if (!mGame.getNotes(mMe, from).empty())
						add(Say::SPARED, from);
				}
				for (Say say : { Say::COINCIDENCE, Say::CHECKME, Say::FLED, Say::LOST })
					add(say);
			};
			const auto addAll = [&](std::initializer_list<Say> list)
			{
				for (Say say : list)
					add(say);
			};

			// Whole sentences about those who've really been seen, the latest ones first, with the place
			std::vector<int> seen;
			const uint32 now = mGame.getMeetingTick();
			const auto getAgo = [&](int who)  { const std::vector<Note>& notes = mGame.getNotes(mMe, who);  return notes.empty() ? 0xffffffu : (now - std::min<uint32>(notes.back().mTick, now)); };
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (k != mMe && !mGame.getPlayer(k).mIsOut && getAgo(k) < 60 * TICKS)
					seen.push_back(k);
			}
			std::stable_sort(seen.begin(), seen.end(), [&](int a, int b)  { return getAgo(a) < getAgo(b); });
			const auto addSeen = [&](int who)
			{
				const Note& note = mGame.getNotes(mMe, who).back();
				if (note.mHeading >= 0 && note.mHeading != note.mRoom)
					add(Say::HEADING, who, note.mHeading);
				else
					add(note.mWorked ? Say::SEENWORK : Say::SAW, who, note.mRoom);
			};
			const auto addCompany = [&](size_t most)
			{
				for (size_t k = 0; k < seen.size() && k < most && getAgo(seen[k]) < 14 * TICKS; ++k)
					add(Say::WITH, seen[k], mGame.getNotes(mMe, seen[k]).back().mRoom);
			};

			switch (group)
			{
				case 0:
				{
					phrases.mTitle = "ANSWER";
					const Line* question = &mQuestion;
					if (mQuestion.mFrom < 0)
						break;
					const int from = question->mFrom;
					const int place = (question->mPlace >= 0) ? question->mPlace : mMyRoom;
					switch (question->mSay)
					{
						case Say::ASK:
							add(Say::WHERE, -1, mMyRoom);
							add(Say::WORKING, -1, mMyRoom);
							addJobs(1);
							addCompany(3);
							add(Say::ALONE, -1, mMyRoom);
							add(Say::PASSING, -1, mMyRoom);
							add(Say::DUNNO);
							break;
						case Say::ASK_WHO:
							addCompany(5);
							add(Say::ALONE, -1, mMyRoom);
							add(Say::SAWNOBODY);
							add(Say::DUNNO);
							break;
						case Say::ASK_SEEN:
							for (size_t k = 0; k < seen.size() && k < 7; ++k)
								addSeen(seen[k]);
							add(Say::SAWNOBODY);
							add(Say::DUNNO);
							break;
						case Say::ASK_WHY:
						{
							// Whom has it been about? Maybe the one who's asking
							int who = -1;
							for (const Line& line : mGame.getLines())
							{
								if (line.mFrom == mMe && line.mWho >= 0 && line.mWho != mMe && !isQuestion(line.mSay) && !mGame.getPlayer(line.mWho).mIsOut)
									who = line.mWho;
							}
							if (who >= 0 && !mGame.getPlayer(who).mIsOut)
							{
								if (std::find(seen.begin(), seen.end(), who) != seen.end())
								{
									addSeen(who);
									add(Say::NEAR, who);
									add(Say::STALKS, who);
								}
								add(Say::WITNESS, who);
								add(Say::PROOF, who);
								add(Say::VENTED, who);
								add(Say::TAMPER, who);
								add(Say::CHANGED, who);
								add(Say::LAZY, who);
								add(Say::BET, who);
							}
							add(Say::FEELING);
							add(Say::DUNNO);
							break;
						}
						case Say::ASK_DOING:
							add(Say::WORKING, -1, place);
							add(Say::PASSING, -1, place);
							addJobs(2);
							addCompany(2);
							add(Say::DENY);
							addExcuses(from);
							add(Say::LIAR, from);
							add(Say::DUNNO);
							break;
						case Say::ASK_WAY:
						{
							const std::vector<Note>& own = mGame.getNotes(mMe, mMe);
							if (own.size() >= 2)
								add(Say::CAMEFROM, -1, own[own.size() - 2].mRoom);
							add(Say::GOINGTO);
							add(Say::CAMEFROM);
							addJobs(2);
							add(Say::DUNNO);
							break;
						}
						case Say::ASK_JOB:
							addJobs(6);
							add(Say::NOJOB);
							add(Say::WORKING, -1, mMyRoom);
							break;
						case Say::ASK_TRUST:
							add(Say::ITRUST, from);
							for (size_t k = 0; k < seen.size() && k < 3; ++k)
							{
								if (seen[k] != from)
									add(Say::ITRUST, seen[k]);
							}
							add(Say::ITRUST);
							add(Say::NOIDEA);
							break;
						case Say::ASK_THINK:
						case Say::ASK_VOTE:
						case Say::ASK_SKIP:
							add(Say::VOTEFOR);
							add(Say::BET);
							add(Say::SUSPECT);
							add(Say::SKIP);
							add(Say::NOIDEA);
							break;
						case Say::ASK_PROOF:
							add(Say::PROOF);
							add(Say::WITNESS);
							add(Say::VENTED);
							add(Say::TAMPER);
							for (size_t k = 0; k < seen.size() && k < 3; ++k)
								addSeen(seen[k]);
							add(Say::NOPROOF);
							break;
						case Say::ASK_ME:
							add(Say::YESYOU, from);
							add(Say::NOTYOU, from);
							add(Say::ASK_ME, from);
							add(Say::NOIDEA);
							break;
						case Say::ASK_ROLE:
						case Say::ASK_ROLES:
							addRoles(NUM_CREW_ROLES);
							add(Say::ASK_ROLE, from);
							break;
						case Say::LASTCHANCE:
							add(Say::DENY);
							add(Say::WHERE, -1, mMyRoom);
							addJobs(1);
							addCompany(2);
							addExcuses(from);
							add(Say::SORRY);
							break;
						case Say::QUIET:
							add(Say::WHERE, -1, mMyRoom);
							addJobs(1);
							addCompany(2);
							for (size_t k = 0; k < seen.size() && k < 2; ++k)
								addSeen(seen[k]);
							add(Say::SAWNOBODY);
							add(Say::NOIDEA);
							break;
						case Say::ASK_YOU:
							add(Say::DENY);
							add(Say::ASK_YOU, from);
							addExcuses(from);
							add(Say::TRUSTME);
							add(Say::ASK_WHY, from);
							add(Say::HOHO);
							break;
						case Say::ASK_SAWME:
						{
							const std::vector<Note>& notes = mGame.getNotes(mMe, from);
							if (!notes.empty())
								add(Say::SAWME, from, notes.back().mRoom);
							add(Say::NOTSEENYOU, from);
							add(Say::SAWME, from);
							break;
						}
						case Say::ASK_LAST:
							addVictims(Say::LASTSEEN);
							add(Say::NEVERSAW, question->mWho);
							add(Say::LASTSEEN, question->mWho);
							break;
						case Say::ASK_ALL:
							add(Say::WHERE, -1, mMyRoom);
							add(Say::WORKING, -1, mMyRoom);
							addJobs(1);
							addCompany(3);
							add(Say::ALONE, -1, mMyRoom);
							break;
						case Say::NOTWITHME:
						case Say::SAWYOU:
						case Say::BEFORE:
						case Say::METHERE:
						case Say::NOVENT:
							add(Say::SORRY);
							add(Say::PASSING, -1, place);
							add(Say::ADMIT);
							add(Say::DENY);
							addCompany(2);
							addExcuses(from);
							add(Say::LIAR, from);
							add(Say::TRUSTME);
							break;
						case Say::SAW:
						case Say::HEADING:
						case Say::NEAR:
							add(Say::ADMIT);
							add(Say::PASSING, -1, place);
							add(Say::WORKING, -1, place);
							addCompany(2);
							addExcuses(from);
							add(Say::LIAR, from);
							add(Say::DENY);
							break;
						case Say::WITNESS:
						case Say::VENTED:
						case Say::TAMPER:
							add(Say::DENY);
							add(Say::LIAR, from);
							add(Say::WITNESS, from);
							addCompany(2);
							addExcuses(from);
							add(Say::WORKING, -1, mMyRoom);
							add(Say::ASK_WHY, from);
							add(Say::TRUSTME);
							break;
						case Say::LIAR:
						case Say::CHANGED:
							add(Say::SORRY);
							add(Say::DENY);
							add(Say::LIAR, from);
							addCompany(2);
							addExcuses(from);
							add(Say::ASK_WHY, from);
							add(Say::TRUSTME);
							break;
						case Say::VOUCH:
						case Say::BACK:
						case Say::DOUBT:
						case Say::STAY:
						case Say::SEENWORK:
						case Say::WASWITHME:
						case Say::ITRUST:
						case Say::YESYOU:
						case Say::SAWME:
						case Say::TOOFAR:
						case Say::CONVINCED:
						case Say::HEAROUT:
							add(Say::GRATEFUL, from);
							add(Say::VOUCH, from);
							add(Say::WHERE, -1, mMyRoom);
							addExcuses(-1);
							add(Say::STAY, from);
							add(Say::LIAR, from);
							break;
						case Say::WITH:
							add(Say::VOUCH, from);
							add(Say::NOTWITHME, from);
							add(Say::DUNNO);
							break;
						default:
							add(Say::DENY);
							add(Say::ASK_WHY, from);
							add(Say::WHERE, -1, mMyRoom);
							addCompany(2);
							addExcuses(from);
							add(Say::LIAR, from);
							add(Say::SUSPECT, from);
							add(Say::TRUSTME);
							break;
					}
					break;
				}
				case 1:
					phrases.mTitle = "ABOUT ME";
					add(Say::WHERE, -1, mMyRoom);
					addCompany(1);
					addJobs(2);
					addRoles(1);
					addAll({ Say::WHERE, Say::WITH, Say::ALONE, Say::WORKING, Say::PASSING, Say::CAMEFROM, Say::GOINGTO, Say::SAWNOBODY, Say::TRUSTME });
					addExcuses(-1);
					addAll({ Say::FRAMED, Say::SPARED, Say::SORRY });
					break;
				case 2:
					phrases.mTitle = "I SAW";
					for (size_t k = 0; k < seen.size() && k < 3; ++k)
						addSeen(seen[k]);
					addVictims(Say::LASTSEEN);
					if (me.mTracks >= 0 && !mGame.getPlayer(me.mTracks).mIsOut && !mGame.getNotes(mMe, me.mTracks).empty())
						add(Say::TRACKED, me.mTracks, mGame.getNotes(mMe, me.mTracks).back().mRoom);
					if (me.mRole == Role::SCIENTIST)
						add(Say::SCAN);
					addAll({ Say::WITNESS, Say::VENTED, Say::TAMPER, Say::SAW, Say::JUSTBEFORE, Say::HEADING, Say::NEAR, Say::NOBODY });
					break;
				case 3:   phrases.mTitle = "ACCUSE";	if (mGame.isAboutCapsule() && mGame.getCaller() != mMe && !mGame.getPlayer(mGame.getCaller()).mIsOut) add(Say::SELFREPORT, mGame.getCaller());  if (mGame.getMisleader() >= 0 && mGame.getMisleader() != mMe) add(Say::MISLED, mGame.getMisleader());  addAll({ Say::SUSPECT, Say::LIAR, Say::PROOF, Say::BET, Say::SAWYOU, Say::NOTWITHME, Say::CHANGED, Say::STALKS, Say::QUICK, Say::LAZY, Say::ALWAYS, Say::NOTYOU, Say::AGREE, Say::QUIET, Say::COVERS, Say::ODD, Say::FRAMED });  break;
				case 4:   phrases.mTitle = "DEFEND";	if (mGame.isAboutCapsule()) { if (mGame.getCaller() == mMe) add(Say::NOTSELF); else if (!mGame.getPlayer(mGame.getCaller()).mIsOut) add(Say::FINDER, mGame.getCaller()); }  addAll({ Say::VOUCH, Say::WASWITHME, Say::DOUBT, Say::ITRUST, Say::SEENWORK, Say::BACK, Say::TOOFAR, Say::HEAROUT, Say::CONVINCED, Say::DENY, Say::GRATEFUL });  break;
				case 5:
					phrases.mTitle = "ASK ONE";
					addAll({ Say::ASK, Say::ASK_WHO, Say::ASK_SEEN, Say::ASK_JOB, Say::ASK_THINK, Say::ASK_WHY, Say::ASK_YOU, Say::ASK_SAWME, Say::ASK_WAY, Say::ASK_DOING, Say::ASK_TRUST, Say::ASK_ME, Say::LASTCHANCE });
					if (mGame.hasRoles())
						add(Say::ASK_ROLE);
					break;
				case 6:
					phrases.mTitle = "ASK ALL";
					addAll({ Say::ASK_VOTE, Say::ASK_PROOF });
					addVictims(Say::ASK_LAST);
					addAll({ Say::ASK_ALL, Say::ASK_PLACE, Say::ASK_SKIP });
					if (mGame.hasRoles())
						add(Say::ASK_ROLES);
					break;
				default:  phrases.mTitle = "PLANS";		addAll({ Say::VOTEFOR, Say::SKIP, Say::STAY, Say::PAIRS, Say::MEETAT, Say::JOBSFIRST, Say::WATCH, Say::CALM, Say::ROBOTNIK, Say::JOKE });  break;
			}
			return phrases;
		}

		Line Show::getPhrase() const
		{
			const Phrases phrases = getPhrases(mGroup);
			return phrases.mList.empty() ? Line() : phrases.mList[(size_t)mPhrase % phrases.mList.size()];
		}

		Line Show::getMessage() const
		{
			Line line = getPhrase();
			if (line.mWho < 0 && mStep != Step::PHRASE && needsWho(line.mSay))
				line.mWho = (int8_t)mWho;
			line.mIsDirect = mGame.isDirect(mMe, line.mWho);
			if (line.mPlace < 0 && mStep == Step::PLACE)
				line.mPlace = (int8_t)mPlace;
			return line;
		}

		void Show::nextStep()
		{
			const Line line = getPhrase();
			const Say say = line.mSay;
			if (say == Say::NONE)
				return;
			if (mStep == Step::PHRASE && needsWho(say) && line.mWho < 0)
			{
				mStep = Step::WHO;
				for (int k = 0; k < mGame.getNumPlayers() && (mWho == mMe || mGame.getPlayer(mWho).mIsOut); ++k)
					mWho = (mWho + 1) % mGame.getNumPlayers();
				playSound(SFX_MOVE);
			}
			else if (mStep != Step::PLACE && needsPlace(say) && line.mPlace < 0)
			{
				mStep = Step::PLACE;
				playSound(SFX_MOVE);
			}
			else
				sayIt();
		}

		void Show::sayIt()	{ sayIt(getMessage()); }

		void Show::sayIt(const Line& line)
		{
			if (!mGame.canSay(mMe) || mSayPause > 0.0f)
			{
				playSound(SFX_WRONG);				// Not so fast
				return;
			}
			send(Command::SAY, line.mSay, line.mWho, (line.mSay == Say::MYROLE) ? line.mExtra : line.mPlace);
			mShowsPhrases = false;
			mIdleTime = 60.0f;					// Ready for the next question
			mSayPause = (mLink == Link::GUEST) ? 0.6f : 0.1f;
			mStep = Step::PHRASE;
			mPhrase = 0;
			if (mGroup == 0)
				mGroup = 1;
		}

		// Two columns, and the button for skipping below. Only to those one can vote for
		void Show::moveCursor(int sideways, int vertical)
		{
			const int count = mGame.getNumPlayers();
			const auto isGood = [&](int who)  { return who >= 0 && who < count && who != mMe && !mGame.getPlayer(who).mIsOut; };
			if (sideways != 0)
			{
				if (mCursor < count && isGood(mCursor ^ 1))
					mCursor ^= 1;
				return;
			}
			const int rows = (count + 1) / 2;
			const int column = (mCursor < count) ? (mCursor & 1) : 0;
			int row = (mCursor < count) ? (mCursor / 2) : (vertical < 0) ? rows : -1;
			for (row += vertical; row >= 0 && row < rows; row += vertical)
			{
				if (isGood(row * 2 + column) || isGood(row * 2 + 1 - column))
				{
					mCursor = isGood(row * 2 + column) ? (row * 2 + column) : (row * 2 + 1 - column);
					return;
				}
			}
			mCursor = count;
		}

		void Show::updateMeeting()
		{
			const uint32 pressed = hidKeysDown();
			const Player& me = mGame.getPlayer(mMe);
			const int count = mGame.getNumPlayers();
			if (mGame.getPhase() == Phase::TALKING)
			{
				// Back to what's been said before. It stays there, even if somebody says something
				const size_t lines = mGame.getLines().size();
				if (mChatBack > 0 && lines > mChatLines)
					mChatBack += (int)(lines - mChatLines);
				mChatLines = lines;
				mChatBack = clamp(mChatBack + ((pressed & KEY_X) ? 3 : 0) - ((pressed & KEY_Y) ? 3 : 0), 0, std::max((int)lines - CHAT_ROWS, 0));
			}
			if (me.mIsOut)
				return;
			if (mGame.getPhase() == Phase::VOTING)
			{
				if (mHasVoted || mGame.getVote(mMe) != Game::NO_VOTE)
					return;
				const Board::Pick pick = mMap->takePick();
				if (mPhaseTime <= 0.5f)
					return;							// Those presses were still meant for the talking
				bool votes = (pressed & KEY_A) != 0;
				switch (pick.mKind)
				{
					case Board::Pick::WHO:
						if (pick.mIndex == mMe || mGame.getPlayer(pick.mIndex).mIsOut)
							playSound(SFX_WRONG);
						else
						{
							mCursor = pick.mIndex;
							playSound(SFX_MOVE);
						}
						break;
					case Board::Pick::SKIP:
						mCursor = count;
						playSound(SFX_MOVE);
						break;
					case Board::Pick::VOTE:
						votes = true;
						break;
					default:
						break;
				}
				const int cursor = mCursor;
				if (pressed & (KEY_LEFT | KEY_RIGHT))
					moveCursor(1, 0);
				else if (pressed & (KEY_UP | KEY_DOWN))
					moveCursor(0, (pressed & KEY_UP) ? -1 : 1);
				if (cursor != mCursor)
					playSound(SFX_MOVE);
				if (votes)
				{
					send(Command::VOTE, Say::NONE, (mCursor >= count) ? Game::SKIP_VOTE : mCursor);
					mHasVoted = true;
				}
				return;
			}

			// Whoever is looking for the right words gets some more time
			const Board::Pick pick = mMap->takePick();
			mThinkPause -= 1.0f / 60.0f;
			mIdleTime = (pressed != 0 || pick.mKind != Board::Pick::NONE) ? 0.0f : (mIdleTime + 1.0f / 60.0f);
			if (((hidKeysHeld() & 0xffff) != 0 || pick.mKind != Board::Pick::NONE || mStep != Step::PHRASE) && mThinkPause <= 0.0f && !mIsReady && mGame.canSay(mMe) && mPhaseTime > 1.0f)
			{
				send(Command::THINK);
				mThinkPause = 1.5f;
			}

			// Somebody has asked something: the answers are right there, unless the player is busy with a sentence
			const Line* question = mGame.getQuestion(mMe);
			const bool isBusy = (mStep != Step::PHRASE || mIdleTime < 5.0f);
			if (nullptr == question)
			{
				mQuestion = Line();
				if (mGroup == 0)
				{
					mGroup = 1;
					mPhrase = 0;
					mStep = Step::PHRASE;
				}
			}
			else if (question->mTick != mQuestion.mTick && !(isBusy && mGroup == 0 && mQuestion.mFrom >= 0))
			{
				mQuestion = *question;
				if (question->mPlace >= 0 && !isBusy)
					mPlace = question->mPlace;
			}
			if (mQuestion.mFrom >= 0 && mQuestion.mTick != mQuestionTick && !isBusy)
			{
				mQuestionTick = mQuestion.mTick;
				mAsker = mQuestion.mFrom;
				mGroup = 0;
				mPhrase = 0;
				mSayPause = std::max(mSayPause, 0.35f);		// Not something else by accident
				mShowsPhrases = true;				// Ready to be tapped
			}

			// What the stylus has tapped
			switch (pick.mKind)
			{
				case Board::Pick::SWITCH:
					if (mStep != Step::PHRASE)
						mStep = Step::PHRASE;
					else
						mShowsPhrases = !mShowsPhrases;
					playSound(SFX_MOVE);
					return;
				case Board::Pick::TAB:
					if (!getPhrases(pick.mIndex).mList.empty())
					{
						mGroup = pick.mIndex;
						mPhrase = 0;
						playSound(SFX_MOVE);
					}
					return;
				case Board::Pick::PHRASE:
					if (mStep == Step::PHRASE && pick.mIndex < (int)getPhrases(mGroup).mList.size())
					{
						mPhrase = pick.mIndex;
						nextStep();
					}
					return;
				case Board::Pick::BACK:
					mPhrase = pick.mIndex;
					playSound(SFX_MOVE);
					return;
				case Board::Pick::QUICK:
					sayIt(getQuickOnes()[pick.mIndex & 3]);
					return;
				case Board::Pick::WHO:
					if (mStep == Step::WHO && pick.mIndex != mMe && !mGame.getPlayer(pick.mIndex).mIsOut)
					{
						mWho = pick.mIndex;
						nextStep();
					}
					return;
				case Board::Pick::PLACE:
					if (mStep == Step::PLACE)
					{
						mPlace = pick.mIndex;
						sayIt();
					}
					return;
				default:
					break;
			}
			const bool wantsVote = (pressed & KEY_START) || pick.mKind == Board::Pick::READY;
			if ((pressed & KEY_SELECT) && mStep == Step::PHRASE)
			{
				mShowsPhrases = !mShowsPhrases;
				playSound(SFX_MOVE);
			}

			const int sideways = (pressed & KEY_RIGHT) ? 1 : (pressed & KEY_LEFT) ? -1 : 0;
			const int vertical = (pressed & KEY_DOWN) ? 1 : (pressed & KEY_UP) ? -1 : 0;
			if (mStep == Step::PHRASE)
			{
				const int change = (pressed & KEY_R) ? 1 : (pressed & KEY_L) ? -1 : sideways;
				if (change != 0)
				{
					do
						mGroup = (mGroup + change + NUM_GROUPS) % NUM_GROUPS;
					while (getPhrases(mGroup).mList.empty());
					mPhrase = 0;
					playSound(SFX_MOVE);
				}
				if (vertical != 0)
				{
					const int phrases = (int)getPhrases(mGroup).mList.size();
					mPhrase = (mPhrase + vertical + phrases) % phrases;
					playSound(SFX_MOVE);
				}
			}
			else if (mStep == Step::WHO)
			{
				if (sideways != 0 || vertical != 0)
				{
					// To the next one in that direction who's still there
					const int step = (sideways != 0) ? sideways : (vertical * 2);
					int who = mWho;
					for (int k = 0; k < count * 2; ++k)
					{
						who += step;
						if (who < 0 || who >= count)
							who = (vertical != 0) ? ((who < 0) ? (((who & 1) == ((count - 1) & 1)) ? (count - 1) : (count - 2)) : (who & 1)) : ((who + count) % count);
						if (who != mMe && !mGame.getPlayer(who).mIsOut)
							break;
					}
					if (who != mMe && !mGame.getPlayer(who).mIsOut)
						mWho = who;
					playSound(SFX_MOVE);
				}
			}
			else if (sideways != 0 || vertical != 0)
			{
				mPlace = (mPlace + sideways + vertical * getMap().mPerDeck + NUM_ROOMS) % NUM_ROOMS;
				playSound(SFX_MOVE);
			}
			if ((pressed & KEY_B) && mStep != Step::PHRASE)
			{
				mStep = (mStep == Step::PLACE && needsWho(getPhrase().mSay) && getPhrase().mWho < 0) ? Step::WHO : Step::PHRASE;
				playSound(SFX_BACK);
			}
			if ((pressed & KEY_A) && mPhaseTime > 0.4f)
				nextStep();
			if (wantsVote)
			{
				if (!mIsReady)
					send(Command::READY);
				mIsReady = true;
				playSound(SFX_ACCEPT);
			}
		}


		// ----- The pictures -----

		void Show::render(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.03f, 0.03f, 0.1f, alpha));
			switch (mState)
			{
				case State::LOBBY:
				case State::LOADING:	renderLobby(alpha);  break;
				case State::SHIPS:		renderShips(alpha);  break;
				case State::ROLE:		renderRole(alpha);  break;
				case State::RESULT:		renderResult(alpha);  break;
				case State::GAME:
				{
					if (isMeeting())
						renderMeeting(alpha);
					else if (mGame.getPhase() == Phase::REVEAL)
						renderReveal(alpha);
					else
					{
						renderShip(alpha);
						renderPeople(alpha);
						renderHud(alpha);
						if (mGame.getPhase() == Phase::ALARM)
							renderAlarm(alpha);
					}
					if (mWaitTime > 0.4f && mLink != Link::NONE)
					{
						const std::string text = (mGame.getTick() == 0) ? "Waiting until everybody's ready..." : "Waiting for the host's 3DS...";
						const int width = global::mOxyfontRegular.getWidth(text) + 24;
						drawBox(drawer, Recti(200 - width / 2, 44, width, 21), withAlpha(BLUE, alpha), withAlpha(NAVY, alpha));
						drawer.printText(global::mOxyfontRegular, Recti(200, 50, 0, 10), text, 5, withAlpha(BLUE, alpha));
					}
					break;
				}
			}
			if (mLeaving)
			{
				drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, alpha * 0.55f));
				const Recti box(80, 86, 240, 58);
				drawBox(drawer, box, withAlpha(GOLD, alpha), withAlpha(NAVY, alpha));
				drawer.printText(global::mSonicFontB, Recti(200, box.y + 12, 0, 10), "LEAVE THE " + upper(getMap().mPlace), 5, withAlpha(GOLD, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 36, 0, 10), "A: Leave        B: Stay", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				if (mLink != Link::NONE)
				{
					drawBox(drawer, Recti(80, 148, 240, 20), withAlpha(GOLD, alpha), withAlpha(NAVY, alpha));
					drawer.printText(global::mOxyfontSmall, Recti(200, 153, 0, 10), "The others go on, with a CPU for you", 5, withAlpha(BLUE, alpha));
				}
			}
		}

		void Show::renderLobby(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			mArt.drawSky((int)(mClock * 26.0f), Recti(0, 0, 400, 240), Color(0.9f, 0.9f, 1.0f, alpha));
			mArt.drawLogo(mClock * 60.0f, 200, 1, Color(1.0f, 1.0f, 1.0f, alpha));

			// The group, on a deck of the ship
			const int size = GROUP_SIZES[mSize];
			drawer.drawRect(Recti(0, 97, 400, 5), withAlpha(0xd86c24, alpha));
			drawer.drawRect(Recti(0, 102, 400, 8), withAlpha(0x6c3010, alpha));
			int place = 0;
			uint32 humans = (1u << mCharacter);
			for (const spynet::Person& person : mPeople)
				humans |= (1u << person.mCharacter);
			const int numCharacters = getNumCharacters();
			uint32 group = 0;
			int members = 0;
			for (int k = 0; k < numCharacters; ++k)
			{
				group |= humans & (1u << k);
				members += (humans >> k) & 1;
			}
			for (int k = 0; k < numCharacters && members < size; ++k)
			{
				// CPUs fill it up, with every second one a badnik in a mixed group
				const int other = (mCast == CAST_MIXED) ? ((k & 1) * MAX_PLAYERS + (k / 2 + (k & 1) * 5) % MAX_PLAYERS) : k;
				if (group & ((1u << other) | (1u << (other % MAX_PLAYERS)) | (1u << (other % MAX_PLAYERS + MAX_PLAYERS))))
					continue;
				group |= (1u << other);
				++members;
			}
			for (int row = 0; row < 2; ++row)
			for (int k = place = 0; k < numCharacters && place < size; ++k)
			{
				if (((group >> k) & 1) == 0)
					continue;
				const float x = 200.0f + ((float)place - (float)(size - 1) * 0.5f) * std::min(37.0f, 372.0f / (float)size);
				const float back = (size > 10 && (place & 1) != 0) ? 12.0f : 0.0f;		// In two rows
				const bool isMe = (k == mCharacter);
				if ((back > 0.0f) != (row == 0))
				{
					++place;
					continue;
				}
				const bool isHuman = ((humans >> k) & 1) != 0;
				const bool runs = isHuman && mLoaded;
				guests::Look look = isMe ? mLook : guests::Look();
				for (const spynet::Person& person : mPeople)
				{
					if (person.mCharacter == k && !isMe)
						look = person.mLook;
				}
				const int costume = mArt.getCostume(look);
				mArt.drawCharacter(costume < 0 && isBadnik(k), (costume >= 0) ? costume : (k % MAX_PLAYERS), runs ? Pose::WALK : Pose::STAND, mClock * 60.0f, x, 97.0f - back, true, isHuman ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.55f, 0.55f, 0.65f, alpha));
				for (const spynet::Person& person : mPeople)
				{
					if (person.mCharacter != k)
						continue;
					std::string name = person.mName;
					while (name.length() > 2 && global::mOxyfontTiny.getWidth(name) > 36)
						name.pop_back();
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), (back > 0.0f) ? 108 : 102, 0, 8), name, 5, withAlpha(isMe ? GREEN : BLUE, alpha));
				}
				if (isMe)
					drawArrow(drawer, roundToInt(x), 53 - roundToInt(back) + roundToInt(std::sin(mClock * 6.0f) * 2.0f), 2, 5, withAlpha(GREEN, alpha));
				++place;
			}

			static const char* const ROLES[3] = { "Surprise me!", "One of the crew", "The spy" };
			static const char* const SPIES[3] = { "Could be anybody", "Only among the CPUs", "At least one of us" };
			static const char* const NUMBERS[5] = { "no", "one", "two", "three", "four" };
			static const char* const CASTS[NUM_CASTS] = { "Sonic and friends", "Robotnik's badniks", "Both, all mixed up" };
			static const char* const PLAYS[3] = { "Alone, with CPUs", "Open a ship", "Join a ship" };
			const int friends = (mLink != Link::NONE) ? (int)mPeople.size() : 2;
			const int spies = getNumSpies(friends);
			const std::string allies = (friends == 2) ? std::string("Both of us!") : (friends <= spies) ? std::string("All of us!") : (std::string(NUMBERS[spies]) + " of us");
			const char* const LABELS[NUM_ROWS] = { "Playing", "Where", "Who's on board", "You are", "How many", isTogether() ? (spies == 1 ? "The spy" : "The spies") : "Your part", "Special roles" };
			const std::string values[NUM_ROWS] = { (mLink != Link::NONE) ? "Together, over wireless" : PLAYS[mPlay], (mMapChoice < NUM_MAPS) ? getMap(mMapChoice).mName : "Surprise me!", CASTS[mCast], getLookName(mCharacter, mLook),
											std::to_string(size) + ", with " + NUMBERS[spies] + (spies == 1 ? " spy" : " spies"), !isTogether() ? std::string(ROLES[std::min(mRole, 2)]) : (mRole == ROLE_FRIENDS) ? allies : std::string(SPIES[mRole]),
											mSpecials ? "Yes, for some of you" : "No, all the same" };
			drawBox(drawer, Recti(50, 113, 300, 86), withAlpha(GOLD, alpha), Color(0.05f, 0.07f, 0.24f, alpha * 0.92f));
			for (int k = 0; k < NUM_ROWS; ++k)
			{
				const int y = 114 + k * 12;
				const bool selected = (k == mRow);
				if (selected)
					drawer.drawRect(Recti(54, y, 292, 12), Color(0.25f, 0.35f, 0.75f, alpha * 0.8f));
				drawer.printText(global::mOxyfontRegular, Recti(64, y + 1, 100, 10), LABELS[k], 4, withAlpha(BLUE, alpha));
				drawer.printText(global::mOxyfontRegular, Recti(254, y + 1, 0, 10), values[k], 5, selected ? Color(1.0f, 1.0f, 0.5f, alpha) : canChange(k) ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.6f, 0.65f, 0.8f, alpha));
				if (selected && canChange(k))
				{
					drawArrow(drawer, 172, y + 6, 3, 4, withAlpha(GOLD, alpha));
					drawArrow(drawer, 336, y + 6, 1, 4, withAlpha(GOLD, alpha));
				}
			}
			const Record& record = getRecord();
			if (mArt.hasFailed())
				drawer.printText(global::mOxyfontSmall, Recti(200, 206, 0, 10), "The rooms can't be built with this ROM", 5, withAlpha(RED, alpha));
			else if (mLink != Link::NONE && mState == State::LOBBY)
			{
				const bool isOpen = (spynet::getLinkState() == spynet::LinkState::CONNECTED);
				const std::string line = !isOpen ? std::string("Starting local wireless...") : (mLink == Link::GUEST) ? (mIsUnderWay ? std::string("They're still on their way. You're in the next round!") : std::string("The captain decides when it starts")) :
											(mPeople.size() < 2) ? std::string("Waiting for friends:  Eggspionage > Join a ship") : std::string("A: All aboard!");
				drawer.printText(global::mOxyfontSmall, Recti(200, 203, 0, 10), line + "        B: Leave", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			else if (!mLinkProblem.empty())
				drawer.printText(global::mOxyfontSmall, Recti(200, 206, 0, 10), mLinkProblem, 5, withAlpha(RED, alpha));
			else if (mState == State::LOADING)
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, 201, 0, 10), "Everybody on board, please...", 5, withAlpha(GOLD, alpha));
				drawer.drawRect(Recti(100, 214, 200, 4), Color(0.0f, 0.0f, 0.0f, alpha));
				drawer.drawRect(Recti(100, 214, 2 * mArt.getPercent(), 4), withAlpha(GOLD, alpha));
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, 200, 0, 10), (mPlay == PLAY_OPEN) ? "A: Open the ship for friends nearby        B: Back" : (mPlay == PLAY_JOIN) ? "A: Look for ships nearby        B: Back" : "A: All aboard!        B: Back", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				if (mRow == ROW_MAP)
					drawer.printText(global::mOxyfontTiny, Recti(200, 213, 0, 8), (mMapChoice < NUM_MAPS) ? getMap(mMapChoice).mHint : "Another place each time", 5, withAlpha(GREEN, alpha));
				else if (mRow == ROW_CHARACTER && mLook.mGuest != 0)
					drawer.printText(global::mOxyfontTiny, Recti(200, 213, 0, 8), "L / R: other colors, and another name", 5, withAlpha(GREEN, alpha));
				else
					drawer.printText(global::mOxyfontTiny, Recti(200, 213, 0, 8), String(0, "Won %d times with the crew, %d times as the spy", record.mCrewWins, record.mSpyWins), 5, withAlpha(BLUE, alpha));
			}
		}

		void Show::renderShips(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			mArt.drawSky((int)(mClock * 26.0f), Recti(0, 0, 400, 240), Color(0.9f, 0.9f, 1.0f, alpha));
			mArt.drawLogo(mClock * 60.0f, 200, 1, Color(1.0f, 1.0f, 1.0f, alpha));
			drawBox(drawer, Recti(50, 78, 300, 118), withAlpha(GOLD, alpha), Color(0.05f, 0.07f, 0.24f, alpha * 0.92f));
			const spynet::LinkState link = spynet::getLinkState();
			std::string dots((size_t)(1 + (int)(mClock * 2.5f) % 3), '.');
			if (link != spynet::LinkState::SEARCHING || mShips.empty())
			{
				const std::string text = (link == spynet::LinkState::SEARCHING) ? "Looking for ships nearby" : (link == spynet::LinkState::JOINING) ? ("Going aboard " + mHostName + "'s ship") : "Starting local wireless";
				const int width = global::mOxyfontRegular.getWidth(text + "...");
				drawer.printText(global::mOxyfontRegular, Recti(200 - width / 2, 118, 0, 10), text + dots, 4, Color(1.0f, 1.0f, 1.0f, alpha));
				if (link == spynet::LinkState::SEARCHING)
				{
					drawer.printText(global::mOxyfontSmall, Recti(200, 144, 0, 10), "One of you chooses \"Open a ship\",", 5, withAlpha(BLUE, alpha));
					drawer.printText(global::mOxyfontSmall, Recti(200, 158, 0, 10), "and everybody else \"Join a ship\"", 5, withAlpha(BLUE, alpha));
				}
			}
			else
			{
				const int count = (int)mShips.size();
				const int first = clamp(mShipCursor - 2, 0, std::max(count - 5, 0));
				for (int k = first; k < std::min(first + 5, count); ++k)
				{
					const spynet::Ship& ship = mShips[k];
					const int y = 83 + (k - first) * 22;
					const bool isFull = (ship.mPeople >= spynet::MAX_HUMANS);
					if (k == mShipCursor)
						drawer.drawRect(Recti(54, y, 292, 21), Color(0.25f, 0.35f, 0.75f, alpha * 0.8f));
					drawer.printText(global::mOxyfontRegular, Recti(64, y + 6, 0, 10), ship.mName + "'s ship", 4, (k == mShipCursor) ? Color(1.0f, 1.0f, 0.5f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
					const std::string state = ship.mOtherBuild ? std::string("needs the same update!") : isFull ? std::string("full") : (std::to_string(ship.mPeople) + ((ship.mPeople == 1) ? " friend" : " friends") + (ship.mIsPlaying ? ", on its way" : ""));
					drawer.printText(global::mOxyfontSmall, Recti(336, y + 6, 0, 10), state, 6, withAlpha((ship.mOtherBuild || isFull) ? RED : BLUE, alpha));
				}
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, 204, 0, 10), (link == spynet::LinkState::SEARCHING && !mShips.empty()) ? "A: Go aboard        B: Back" : "B: Back", 5, Color(1.0f, 1.0f, 1.0f, alpha));
		}

		void Show::renderRole(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			const uint32 color = me.mIsSpy ? RED : BLUE;
			const float open = std::min(mTime * 2.5f, 1.0f);
			drawer.drawRect(Recti(0, 120 - roundToInt(52.0f * open), 400, roundToInt(104.0f * open)), me.mIsSpy ? Color(0.35f, 0.04f, 0.06f, alpha) : Color(0.05f, 0.14f, 0.36f, alpha));
			if (open < 1.0f)
				return;
			drawer.printText(global::mOxyfontTiny, Recti(200, 12, 0, 8), upper(getMap().mName) + ":  " + getMap().mHint, 5, withAlpha(GOLD, alpha));
			drawer.printText(global::mSonicFontB, Recti(200, 30, 0, 10), me.mIsSpy ? "YOU ARE THE SPY" : "YOU ARE ONE OF THE CREW", 5, withAlpha(color, alpha));
			std::string line;
			int spies = 0;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
				spies += mGame.getPlayer(k).mIsSpy ? 1 : 0;
			if (!me.mIsSpy)
				line = (spies == 1) ? "Do your jobs, and find the one spy among you!" : (spies == 2) ? "Do your jobs, and find the two spies among you!" : (spies == 3) ? "Do your jobs, and find the three spies among you!" : "Do your jobs, and find the four spies among you!";
			else if (mIsBadnik[mMe])
				line = "You're a friend of Sonic's in a badnik costume. Act natural!";
			else
				line = "You're a badnik in a costume. Lock them up, one by one!";
			drawer.printText(global::mOxyfontSmall, Recti(200, 50, 0, 10), line, 5, Color(1.0f, 1.0f, 1.0f, alpha));

			// Spies get to see each other
			std::vector<int> group;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (!me.mIsSpy || mGame.getPlayer(k).mIsSpy)
					group.push_back(k);
			}
			for (size_t n = 0; n < group.size(); ++n)
			{
				// Two rows, if there are that many. The one in the back first
				const size_t k = (group.size() <= 10) ? n : (n < group.size() / 2) ? (n * 2 + 1) : ((n - group.size() / 2) * 2);
				const float back = (group.size() > 10 && (k & 1) != 0) ? 14.0f : 0.0f;
				const float x = 200.0f + ((float)k - (float)(group.size() - 1) * 0.5f) * ((group.size() > 4) ? std::min(38.0f, 372.0f / (float)group.size()) : 90.0f);
				mArt.drawCharacter(mIsBadnik[group[k]], mFigure[group[k]], Pose::STAND, mClock * 60.0f, x, 142.0f - back, x < 200.0f, Color(1.0f, 1.0f, 1.0f, alpha));
				if (group.size() <= 4 || group[k] == mMe)
					drawer.printText(global::mOxyfontTiny, Recti(clamp(roundToInt(x), 36, 364), 152, 0, 8), mNames[group[k]], 5, getNameColor(group[k], alpha));
			}
			if (me.mRole != Role::NONE)
			{
				drawer.printText(global::mOxyfontRegular, Recti(200, 175, 0, 10), std::string("And you're the ") + getRoleName(me.mRole) + "!", 5, withAlpha(GREEN, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 187, 0, 10), getRoleHint(me.mRole), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			const int hintY = (me.mRole != Role::NONE) ? 202 : 188;
			if (me.mIsSpy)
				drawer.printText(global::mOxyfontSmall, Recti(200, hintY, 0, 10), std::string("Y: lock up    L: lights out    R: overheat the ") + getMap().mEngine, 5, withAlpha(GOLD, alpha));
			else
				drawer.printText(global::mOxyfontSmall, Recti(200, hintY, 0, 10), "Your jobs are on the map. Found a capsule? Report it with X!", 5, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, (hintY == 188) ? 206 : 215, 0, 10), me.mIsSpy ? std::string("Do the secret jobs on your map, but don't get seen!") : ("Seen something odd? The red button " + getPlaceText(getMap().mHall, true) + "!"), 5, Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
		}

		void Show::renderShip(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int shake = (mShake > 0.0f) ? (((int)(mShake * 30.0f) & 1) ? 2 : -2) : 0;
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y) + shake;
			mArt.drawSky((int)(mClock * 26.0f) + left / 4, Recti(0, 0, 400, 240), Color(0.8f, 0.8f, 0.9f, alpha));
			const Player& me = mGame.getPlayer(mMe);
			const bool alarm = (mGame.getSabotage() == Sabotage::ENGINE) && std::fmod(mClock, 1.0f) < 0.5f;
			for (int room = 0; room < NUM_ROOMS; ++room)
			{
				const int x = room % getMap().mPerDeck * ROOM_WIDTH - left;
				const int y = room / getMap().mPerDeck * DECK_HEIGHT - top;
				if (x >= 400 || x + ROOM_WIDTH <= 0 || y >= 240 || y + DECK_HEIGHT <= 0)
					continue;
				const float light = 0.22f + 0.78f * mRoomLight[room];
				mArt.drawRoom(room, x, y, alarm ? Color(light, light * 0.62f, light * 0.62f, alpha) : Color(light, light, light, alpha));
				// Now and then the monitors lose their picture for a moment
				for (int k = 0; k < NUM_STATIONS; ++k)
				{
					if (getMap().mStations[k].mRoom == room && std::fmod(mClock + (float)k * 1.7f, 3.1f) < 0.18f)
						mArt.drawPart(Part::STATIC, (int)(mClock * 30.0f) * 7 + k, Recti(getMap().mStations[k].mX - left - 8, y + getMap().mStations[k].mY - 29, 16, 16), Color(light, light, light, alpha));
				}
			}
			// Who has been here?
			for (const Game::Print& print : mGame.getPrints())
			{
				const int x = print.mX - left;
				const int floor = getFloor(print.mDeck) - top;
				if (x < -8 || x > 408 || floor < 0 || floor > 240 || !mGame.canSeePlace(mMe, (float)print.mX, print.mDeck))
					continue;
				const float age = (float)(mGame.getTick() - print.mTick) / (float)Game::PRINT_TICKS;
				const Color color = withAlpha(0x3858b0, alpha * clamp(1.1f - age, 0.0f, 0.75f));
				// Left and right foot: the sole with a round toe, and the heel
				const int y = floor + (((print.mX / Game::PRINT_STEP) & 1) ? 4 : 9);
				const int forward = print.mToRight ? 1 : -1;
				drawer.drawRect(Recti(print.mToRight ? (x - 1) : (x - 4), y, 6, 4), color);
				drawer.drawRect(Recti((forward > 0) ? (x + 5) : (x - 5), y + 1, 1, 2), color);
				drawer.drawRect(Recti((forward > 0) ? (x - 5) : (x + 3), y + 1, 3, 2), color);
			}
			if (mGame.getSabotage() != Sabotage::LIGHTS && mGame.getLight(getMap().mDecks - 1) < 0.75f && !me.mIsOut)
			{
				for (const Lever& lever : getMap().mLevers)
				{
					if (mRoomLight[lever.mRoom] >= 0.5f)
						drawArrow(drawer, lever.mX - left, getFloor(lever.mRoom / getMap().mPerDeck) - 25 + roundToInt(std::sin(mClock * 6.0f) * 3.0f) - top, 0, 5, withAlpha(GOLD, alpha));
				}
			}

			// The hull below
			if (getMap().getHeight() - top < 240)
			{
				drawer.drawRect(Recti(-left, getMap().getHeight() - top, getMap().getWidth(), 5), withAlpha(getMapArt(mArt.getMapIndex()).mWalls, alpha));
				drawer.drawRect(Recti(-left, getMap().getHeight() - top + 5, getMap().getWidth(), 9), withAlpha((getMapArt(mArt.getMapIndex()).mWalls >> 1) & 0x7f7f7f, alpha));
			}

			for (int k = 0; k < NUM_VENTS; ++k)
			{
				// A light on top of each vent, and somebody's eyes in the one the player is in
				const int x = getMap().mVents[k].mX - left;
				const int floor = getFloor(getMap().mVents[k].mRoom / getMap().mPerDeck) - top;
				if (x < -30 || x > 430 || mRoomLight[getMap().mVents[k].mRoom] < 0.3f)
					continue;
				const bool isOn = std::fmod(mClock + (float)k * 0.21f, 1.2f) < 0.6f;
				drawer.drawRect(Recti(x - 3, floor - 39, 6, 4), isOn ? withAlpha(0xffe860, alpha) : withAlpha(0x806010, alpha));
				if (isOn)
					drawer.drawRect(Recti(x - 6, floor - 42, 12, 8), withAlpha(0xffe860, alpha * 0.25f));
				if (me.mVent == k && std::fmod(mClock, 2.3f) > 0.15f)
				{
					drawer.drawRect(Recti(x - 7, floor - 17, 5, 6), Color(1.0f, 1.0f, 1.0f, alpha));
					drawer.drawRect(Recti(x + 2, floor - 17, 5, 6), Color(1.0f, 1.0f, 1.0f, alpha));
					drawer.drawRect(Recti(x - 5, floor - 15, 2, 3), Color(0.0f, 0.0f, 0.0f, alpha));
					drawer.drawRect(Recti(x + 4, floor - 15, 2, 3), Color(0.0f, 0.0f, 0.0f, alpha));
				}
			}

			// Arrows for the player's jobs
			if (!me.mIsSpy)
			{
				for (const Job& job : me.mJobs)
				{
					const Station& station = getMap().mStations[job.mStation];
					if (job.mDone || mRoomLight[station.mRoom] < 0.5f)
						continue;
					const int bounce = roundToInt(std::fabs(std::sin(mClock * 4.0f)) * 4.0f);
					drawArrow(drawer, station.mX - left, getStationY(station) - 40 - bounce - top, 2, 6, withAlpha(GOLD, alpha));
				}
			}
			for (const Capsule& capsule : mGame.getCapsules())
			{
				if (mGame.canSeePlace(mMe, capsule.mX, capsule.mDeck))
					mArt.drawCapsule(capsule.mX - (float)left, (float)(getFloor(capsule.mDeck) - top), Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::renderPeople(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y);
			std::vector<Recti> names;
			for (int pass = 0; pass < 2; ++pass)
			{
				for (int k = mGame.getNumPlayers() - 1; k >= 0; --k)
				{
					const Player& player = mGame.getPlayer(k);
					const bool seesThrough = (mGame.getPlayer(mMe).mIsSpy || mGame.getPlayer(mMe).mIsOut);
					const float shown = mShown[k] * alpha * ((mGame.isInvisible(k) && (k == mMe || seesThrough)) ? 0.4f : 1.0f);
					const int look = mGame.getLook(mMe, k);			// Everybody else sees who they want to be
					const int costume = (player.mLooksLike >= 0 && !mGame.getPlayer(mMe).mIsOut) ? player.mLooksLike : k;
					const float x = player.mX - (float)left;
					const float y = player.mY - (float)top;
					if (shown <= 0.0f || x < -40.0f || x > 440.0f || y < -10.0f || y > 290.0f || player.mVent >= 0 || (player.mWasThrown && k != mMe))
						continue;
					const Color color(1.0f, 1.0f, 1.0f, shown);
					if (pass == 0)
					{
						if (player.mIsOut)
							mArt.drawFlicky(mClock * 60.0f + (float)(k * 7), x, y - 8.0f + std::sin(mClock * 5.0f + (float)k) * 2.0f, player.mToRight, Color(1.0f, 1.0f, 1.0f, shown * 0.85f));
						else
						{
							Pose pose = Pose::STAND;
							if (!player.mOnGround && player.mRolling)
								pose = Pose::BALL;
							else if (std::fabs(player.mSpeedX) > 0.3f || !player.mOnGround)
								pose = Pose::WALK;
							else if (player.mStation >= 0 || player.mRepairs)
								pose = Pose::WORK;
							mArt.drawCharacter(mIsBadnik[costume], mFigure[costume], pose, mWalked[k], x, y, player.mToRight, color);
						}
						if (mGame.getPlayer(mMe).mTracks == k)
							drawArrow(drawer, roundToInt(x), roundToInt(y) - 66, 2, 4, withAlpha(BLUE, shown));
						if (player.mShieldTicks > 0 && mGame.getPlayer(mMe).mIsOut)
						{
							// Only the Flickies know
							for (int i = 0; i < 10; ++i)
							{
								const float angle = mClock * 2.5f + (float)i * 0.6283f;
								drawer.drawRect(Recti(roundToInt(x + std::cos(angle) * 22.0f) - 1, roundToInt(y - 20.0f + std::sin(angle) * 24.0f) - 1, 3, 3), withAlpha((i & 1) ? 0x80ffff : 0xffffff, shown));
							}
						}
						if (player.mTampers)
						{
							// Sparks, for everyone who looks
							for (int i = 0; i < 6; ++i)
							{
								const float age = std::fmod(mClock * 2.6f + (float)i * 0.17f, 1.0f);
								const float side = (float)((i * 7) % 5 - 2);
								const int size = (age < 0.6f) ? 2 : 1;
								drawer.drawRect(Recti(roundToInt(x + side * 9.0f * age), roundToInt(y - 26.0f - 24.0f * age + 34.0f * age * age), size, size), withAlpha((i & 1) ? 0xffffff : 0xffd030, shown));
							}
						}
						continue;
					}
					int nameY = roundToInt(y) - (player.mIsOut ? 24 : 54);
					const int nameWidth = global::mOxyfontTiny.getWidth(mNames[look]);
					for (bool isFree = false; !isFree && nameY > 30; )
					{
						// One above the other if they stand together
						isFree = true;
						for (const Recti& other : names)
						{
							if (std::abs(other.x - roundToInt(x)) < (other.width + nameWidth) / 2 + 3 && std::abs(other.y - nameY) < 17)
							{
								nameY = other.y - 17;
								isFree = false;
							}
						}
					}
					names.emplace_back(roundToInt(x), nameY, nameWidth, 8);
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), nameY, 0, 8), mNames[look], 5, (look == mMe && k != mMe) ? Color(1.0f, 1.0f, 1.0f, shown * 0.9f) : getNameColor(look, shown * (player.mIsOut ? 0.6f : 0.9f)));

					if (k != mMe && !player.mIsHuman && !player.mIsOut && !mGame.getPlayer(mMe).mIsOut)
						drawHeart(drawer, roundToInt(x) - 3, nameY + 9, mGame.getTrust((look == mMe) ? k : look, mMe), shown);
				}
			}
			if (mDarkness > 0.0f)
			{
				// Only what's right around the player
				const int centerX = roundToInt(mGame.getPlayer(mMe).mX) - left;
				for (int k = 0; k < 50; ++k)
				{
					const float distance = std::fabs((float)(k * 8 + 4 - centerX));
					const float dark = clamp((distance - 42.0f) / 46.0f, 0.0f, 1.0f) * 0.94f * mDarkness;
					if (dark > 0.0f)
						drawer.drawRect(Recti(k * 8, 0, 8, 240), Color(0.0f, 0.0f, 0.03f, dark * alpha));
				}
			}
		}

		void Show::renderHud(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);

			// How much work is done
			const int percent = mGame.getWorkPercent();
			drawBox(drawer, Recti(6, 5, 150, 13), Color(0.75f, 0.78f, 0.95f, alpha), Color(0.04f, 0.06f, 0.2f, alpha));
			drawer.drawRect(Recti(9, 8, percent * 144 / 100, 7), withAlpha(0x38d058, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(81, 8, 0, 8), "WORK DONE", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			if (!me.mIsSpy)
				drawer.printText(global::mOxyfontSmall, Recti(164, 6, 0, 10), String(0, "%d / %d", me.getJobsDone(), (int)me.mJobs.size()), 4, withAlpha(GOLD, alpha));
			else
				drawer.printText(global::mOxyfontSmall, Recti(164, 6, 0, 10), String(0, "Secret: %d / %d", mGame.getTricksDone(), (int)mGame.getTricks().size()), 4, withAlpha(RED, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(394, 6, 0, 10), getRoomName(me.getRoom()), 6, Color(1.0f, 1.0f, 1.0f, alpha));

			const Sabotage sabotage = mGame.getSabotage();
			if (sabotage != Sabotage::NONE)
			{
				const bool blink = std::fmod(mClock, 0.6f) < 0.3f;
				String text;
				if (sabotage == Sabotage::ENGINE)
					text.format("THE %s OVERHEATS!  %s: %d", upper(getMap().mEngine).c_str(), upper(getRoomName(getRepairRoom(sabotage))).c_str(), mGame.getSabotageTicks() / TICKS);
				else
					text = "NO LIGHT! THE SWITCH IS " + upper(getPlaceText(getRepairRoom(sabotage), true));
				drawer.drawRect(Recti(0, 22, 400, 13), blink ? Color(0.75f, 0.1f, 0.1f, alpha * 0.85f) : Color(0.35f, 0.05f, 0.05f, alpha * 0.85f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 24, 0, 10), text, 5, Color(1.0f, 1.0f, 1.0f, alpha));
				if (mGame.getRepairPercent() > 0)
					drawer.drawRect(Recti(0, 35, 4 * mGame.getRepairPercent(), 2), withAlpha(GREEN, alpha));
			}
			else if (!mNotice.empty() && mNoticeTime < 2.5f)
				drawer.printText(global::mOxyfontRegular, Recti(200, 26, 0, 10), mNotice, 5, withAlpha(GOLD, alpha * std::min((2.5f - mNoticeTime) * 3.0f, 1.0f)));

			// What the buttons do right now
			if (mGame.getPhase() != Phase::PLAYING)
				return;
			if (mMap->mJob.isActive())
			{
				// It's down there, and up here is who's coming
				drawBox(drawer, Recti(72, 200, 256, 19), withAlpha(BLUE, alpha), withAlpha(NAVY, alpha * 0.92f));
				drawArrow(drawer, 84, 210, 2, 5, withAlpha(GOLD, alpha));
				drawArrow(drawer, 316, 210, 2, 5, withAlpha(GOLD, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 205, 0, 10), "On the bottom screen!      B: stop", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				return;
			}
			std::vector<std::pair<std::string, uint32>> hints;
			switch (mGame.getAction(mMe))
			{
				case Game::Action::REPORT:		hints.emplace_back("X: REPORT THE CAPSULE!", RED);  break;
				case Game::Action::REPAIR:		if (!me.mRepairs) hints.emplace_back("X: Repair it", GREEN);  else hints.emplace_back("Repairing...", GREEN);  break;
				case Game::Action::WORK:		hints.emplace_back(std::string((mGame.getTrick(mMe) >= 0) ? "X: SABOTAGE!  " : me.mIsSpy ? "X: Pretend:  " : "X: ") + getMap().mStations[mGame.getStation(mMe)].mName, (mGame.getTrick(mMe) >= 0) ? RED : GOLD);  break;
				case Game::Action::VENT:
				{
					int vent = 0;
					for (int k = 0; k < NUM_VENTS; ++k)
						vent = (getMap().mVents[k].mRoom == me.getRoom()) ? k : vent;
					const int next = getMap().mVents[vent].mNext;
					hints.emplace_back(std::string("X: Vent to ") + getRoomName(getMap().mVents[next].mRoom) + " or " + getRoomName(getMap().mVents[getMap().mVents[next].mNext].mRoom), GOLD);
					break;
				}
				case Game::Action::LEAVE_VENT:
				{
					const int next = getMap().mVents[me.mVent].mNext;
					hints.emplace_back(std::string("<  ") + getRoomName(getMap().mVents[getMap().mVents[next].mNext].mRoom) + "      " + getRoomName(getMap().mVents[next].mRoom) + "  >", BLUE);
					hints.emplace_back("X: Get out " + getPlaceText(me.getRoom(), true), GOLD);
					break;
				}
				case Game::Action::LEVER:		hints.emplace_back("X: More light!", GOLD);  break;
				case Game::Action::BUTTON:		hints.emplace_back("X: Call a meeting", GOLD);  break;
				default:						break;
			}
			const int victim = mGame.getVictim(mMe);
			if (victim >= 0)
				hints.emplace_back("Y: Lock up " + mNames[victim], RED);
			if ((me.mRole == Role::TRACKER || me.mRole == Role::GUARDIAN) && mGame.canUseSkill(mMe))
				hints.emplace_back(((me.mRole == Role::TRACKER) ? "Y: Put a tracker on " : "Y: Look after ") + mNames[mGame.getLook(mMe, mGame.getSkillTarget(mMe))], GREEN);
			if (hints.empty() && me.mVent < 0 && !me.mIsOut && me.mOnGround)
			{
				for (const Shaft& shaft : getMap().mShafts)
				{
					if (shaft.mDeck == me.getDeck() && std::fabs(me.mX - (float)shaft.mSpringX) < 18.0f)
						hints.emplace_back("Up: to the next deck", BLUE);
					if (shaft.mDeck == me.getDeck() + 1 && std::fabs(me.mX - (float)shaft.mTrapX) < 20.0f)
						hints.emplace_back("Down: through the trapdoor", BLUE);
				}
			}
			for (size_t k = 0; k < hints.size(); ++k)
			{
				const int width = global::mOxyfontRegular.getWidth(hints[k].first) + 16;
				const int y = 200 - (int)(hints.size() - 1 - k) * 21;
				drawBox(drawer, Recti(200 - width / 2, y, width, 19), withAlpha(hints[k].second, alpha), withAlpha(NAVY, alpha * 0.92f));
				drawer.printText(global::mOxyfontRegular, Recti(200, y + 5, 0, 10), hints[k].first, 5, withAlpha(hints[k].second, alpha));
			}

			if (me.mIsSpy)
			{
				const int cooldown = (me.mCooldown + TICKS - 1) / TICKS;
				if (!me.mIsOut)
					drawer.printText(global::mOxyfontSmall, Recti(394, 20 + ((sabotage != Sabotage::NONE) ? 18 : 0), 0, 10), (cooldown > 0) ? String(0, "Next capsule: %d", cooldown) : String("Capsule ready!"), 6, withAlpha((cooldown > 0) ? 0xb0b0c8 : RED, alpha));
				if (sabotage == Sabotage::NONE)
				{
					const int pause = (mGame.getSabotagePause() + TICKS - 1) / TICKS;
					drawer.printText(global::mOxyfontSmall, Recti(394, 32, 0, 10), (pause > 0) ? String(0, "Sabotage: %d", pause) : String("L / R: sabotage"), 6, withAlpha((pause > 0) ? 0xb0b0c8 : RED, alpha));
				}
			}
			if (me.mRole != Role::NONE && (!me.mIsOut || me.mRole == Role::GUARDIAN) && !me.mWasThrown)
			{
				// What they are, and if it can be used
				const int y = (me.mIsSpy ? 44 : 20) + ((sabotage != Sabotage::NONE) ? 18 : 0);
				const int seconds = (me.mSkillTicks + TICKS - 1) / TICKS;
				const int left = (me.mActiveTicks + TICKS - 1) / TICKS;
				std::string text = getRoleName(me.mRole);
				uint32 color = BLUE;
				if (me.mActiveTicks > 0)
				{
					text = (me.mLooksLike >= 0) ? ("You look like " + mNames[me.mLooksLike] + ": " + std::to_string(left)) : (me.mRole == Role::PHANTOM) ? ("Invisible: " + std::to_string(left)) : ("Too hot in here: " + std::to_string(left));
					color = GREEN;
				}
				else if (me.mTracks >= 0)
					text += ": " + mNames[me.mTracks];
				else if (me.mIsSpy || me.mRole == Role::ENGINEER || (me.mRole == Role::GUARDIAN && me.mIsOut))
				{
					text += (seconds > 0) ? (": " + std::to_string(seconds)) : me.mIsSpy ? std::string(": SELECT") : std::string(": ready!");
					color = (seconds > 0) ? 0xb0b0c8 : me.mIsSpy ? RED : GREEN;
				}
				drawer.printText(global::mOxyfontSmall, Recti(394, y, 0, 10), text, 6, withAlpha(color, alpha));
			}
			if (me.mIsOut)
			{
				if (mCaught >= 0.0f && mCaught < 5.0f)
				{
					drawBox(drawer, Recti(60, 60, 280, 44), withAlpha(RED, alpha), withAlpha(NAVY, alpha * 0.92f));
					drawer.printText(global::mSonicFontB, Recti(200, 68, 0, 10), me.mWasThrown ? "THROWN OUT" : "LOCKED UP", 5, withAlpha(RED, alpha));
					drawer.printText(global::mOxyfontSmall, Recti(200, 87, 0, 10), me.mIsSpy ? "But even a Flicky can peck at wires: L / R to sabotage!" : "But you go on as a Flicky, and your jobs still count!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				}
				if (hints.empty())
					drawer.printText(global::mOxyfontSmall, Recti(200, 208, 0, 10), canSpeedUp() ? "Hold R: faster        START: leave" : "START: leave", 5, Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
			}
			else if (hints.empty() && mGame.getPhaseTicks() < 14 * TICKS && mGame.getTick() < 20 * TICKS)
			{
				drawer.drawRect(Recti(0, 193, 400, 31), Color(0.0f, 0.0f, 0.05f, alpha * 0.6f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 196, 0, 10), "Circle Pad or D-Pad: walk      A: jump, also up to the ledges", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 210, 0, 10), "The map remembers where you've been, and where you saw the others", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::renderAlarm(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool found = (mGame.getMeetingPlace() >= 0);
			const float open = std::min(mPhaseTime * 5.0f, 1.0f);
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, alpha * 0.5f * open));
			drawer.drawRect(Recti(0, 120 - roundToInt(50.0f * open), 400, roundToInt(100.0f * open)), found ? Color(0.55f, 0.05f, 0.08f, alpha) : Color(0.55f, 0.38f, 0.05f, alpha));
			if (open < 1.0f)
				return;
			drawer.printText(global::mSonicFontB, Recti(200, 84, 0, 10), found ? "A CAPSULE" : "EVERYBODY TO THE TABLE", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			const int caller = mGame.getCaller();
			if (found)
			{
				drawer.printText(global::mOxyfontRegular, Recti(200, 104, 0, 10), getPlaceText(mGame.getMeetingPlace(), true, true) + ", found by " + mNames[caller], 5, Color(1.0f, 1.0f, 1.0f, alpha));
				std::string locked;
				for (const Capsule& capsule : mGame.getCapsules())
					locked += (locked.empty() ? "" : ", ") + mNames[capsule.mWho];
				drawer.printText(global::mOxyfontRegular, Recti(200, 146, 0, 10), "Locked up: " + locked, 5, withAlpha(GOLD, alpha));
				mArt.drawCharacter(mIsBadnik[caller], mFigure[caller], Pose::HURT, mClock * 60.0f, 40.0f, 152.0f, true, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			else
			{
				drawer.printText(global::mOxyfontRegular, Recti(200, 106, 0, 10), mNames[caller] + " has pressed the button!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				mArt.drawCharacter(mIsBadnik[caller], mFigure[caller], Pose::WALK, mClock * 60.0f, 40.0f, 152.0f, true, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::printLine(Font& font, int x, int y, const std::string& text, const Color& color, float alpha)
		{
			// The player's own name stands out
			Drawer& drawer = EngineMain::instance().getDrawer();
			const std::string& name = mNames[mMe];
			const size_t from = text.find(name);
			if (from == std::string::npos)
			{
				drawer.printText(font, Recti(x, y, 0, 10), text, 4, color);
				return;
			}
			const std::string before = text.substr(0, from);
			const int nameX = x + (before.empty() ? 0 : font.getWidth(before));
			const int width = font.getWidth(name);
			if (!before.empty())
				drawer.printText(font, Recti(x, y, 0, 10), before, 4, color);
			drawer.drawRect(Recti(nameX - 1, y + 9, width + 2, 1), withAlpha(GREEN, alpha));
			drawer.printText(font, Recti(nameX, y, 0, 10), name, 4, withAlpha(GREEN, alpha));
			if (from + name.length() < text.length())
				drawer.printText(font, Recti(nameX + width, y, 0, 10), text.substr(from + name.length()), 4, color);
		}

		void Show::renderReporter(int x, int y, float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			for (int row = 0; row < Board::ICON_SIZE; ++row)
			{
				for (int from = 0; from < Board::ICON_SIZE; )
				{
					const uint32 color = Board::getIconPixel(mGame.isAboutCapsule(), from, row);
					int to = from + 1;
					while (to < Board::ICON_SIZE && Board::getIconPixel(mGame.isAboutCapsule(), to, row) == color)
						++to;
					if (color != 0)
						drawer.drawRect(Recti(x + from, y + row, to - from, 1), withAlpha(color, alpha));
					from = to;
				}
			}
		}

		void Show::renderChat(const Recti& rect, float alpha)
		{
			// Others on the left, the player on the right, and the newest at the bottom
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawBox(drawer, rect, Color(0.3f, 0.36f, 0.62f, alpha), Color(0.04f, 0.05f, 0.16f, alpha * 0.92f));
			const std::vector<Line>& lines = mGame.getLines();
			const int last = (int)lines.size() - mChatBack;
			const int first = std::max(last - CHAT_ROWS, 0);
			const int height = (rect.height - 3) / CHAT_ROWS;
			for (int k = first; k < last; ++k)
			{
				const Line& line = lines[k];
				const int y = rect.y + 2 + (k - first) * height;
				const bool isMine = (line.mFrom == mMe);
				const bool isAboutMe = (line.mWho == mMe);
				const bool isNew = (k == (int)lines.size() - 1);
				const bool isStrong = (line.mSay == Say::WITNESS || line.mSay == Say::FOUND || line.mSay == Say::PROOF || line.mSay == Say::VENTED || line.mSay == Say::TAMPER || line.mSay == Say::SELFREPORT);
				const Color textColor = isStrong ? withAlpha(0xffa098, alpha) : Color(1.0f, 1.0f, 1.0f, alpha);

				const int most = rect.width - 52;
				const std::string text = getLineText(line);
				Font* font = &global::mOxyfontSmall;
				std::string second;
				if (font->getWidth(text) > most)
				{
					font = &global::mOxyfontTiny;
					size_t split = text.length();
					while (split != std::string::npos && split > 0 && font->getWidth(text.substr(0, split)) > most)
						split = text.rfind(' ', split - 1);
					if (split != std::string::npos && split < text.length())
						second = text.substr(split + 1);
				}
				const std::string top = second.empty() ? text : text.substr(0, text.length() - second.length() - 1);
				const bool isReporter = (line.mFrom == mGame.getCaller());
				const int nameWidth = global::mOxyfontTiny.getWidth(mNames[line.mFrom]) + (isReporter ? (Board::ICON_SIZE + 4) : 0);
				const int width = std::max({ font->getWidth(top), second.empty() ? 0 : font->getWidth(second), nameWidth }) + 10;
				const Recti bubble(isMine ? (rect.x + rect.width - 32 - width) : (rect.x + 32), y, width, height - 1);

				// It pops up
				const float age = isNew ? (float)(mGame.getTick() - line.mTick) / 8.0f : 1.0f;
				const float light = alpha * clamp(age, 0.25f, 1.0f);
				Color fill = isMine ? Color(0.08f, 0.30f, 0.20f, light) : isNew ? Color(0.22f, 0.28f, 0.54f, light) : Color(0.12f, 0.15f, 0.33f, light);
				if (isAboutMe)
					fill = isNew ? Color(0.52f + 0.1f * std::sin(mClock * 7.0f), 0.40f, 0.08f, light) : Color(0.36f, 0.28f, 0.08f, light);
				drawer.drawRect(Recti(bubble.x + 1, bubble.y, bubble.width - 2, bubble.height), fill);
				drawer.drawRect(Recti(bubble.x, bubble.y + 1, bubble.width, bubble.height - 2), fill);
				for (int i = 0; i < 4; ++i)
					drawer.drawRect(Recti(isMine ? (bubble.x + bubble.width + i) : (bubble.x - 1 - i), bubble.y + 9 + i, 1, 7 - i * 2 + ((i == 3) ? 1 : 0)), fill);
				mArt.drawPortrait(mIsBadnik[line.mFrom], mFigure[line.mFrom], Recti(isMine ? (rect.x + rect.width - 28) : (rect.x + 3), y, 25, height - 1), Color(1.0f, 1.0f, 1.0f, light));

				const int x = bubble.x + 5;
				drawer.printText(global::mOxyfontTiny, Recti(x, y + (second.empty() ? 2 : 0), 0, 8), mNames[line.mFrom], 4, getNameColor(line.mFrom, light));
				if (isReporter)
					renderReporter(x + nameWidth - Board::ICON_SIZE, y + (second.empty() ? 1 : 0), light);
				if (second.empty())
					printLine(*font, x, y + ((font == &global::mOxyfontTiny) ? 13 : 11), top, textColor, light);
				else
				{
					printLine(*font, x, y + 8, top, textColor, light);
					printLine(*font, x, y + 15, second, textColor, light);
				}
			}
			if (first > 0)
				drawArrow(drawer, rect.x + rect.width / 2, rect.y + 4, 0, 4, withAlpha(GOLD, alpha));
			if (mChatBack > 0)
			{
				drawer.drawRect(Recti(rect.x + rect.width / 2 - 50, rect.y + rect.height - 12, 100, 11), withAlpha(NAVY, alpha * 0.9f));
				drawer.printText(global::mOxyfontTiny, Recti(rect.x + rect.width / 2, rect.y + rect.height - 11, 0, 8), std::to_string(mChatBack) + " NEW BELOW:  Y", 5, withAlpha(GOLD, alpha));
			}
		}

		void Show::renderEverybody(int y, float alpha)
		{
			// All the heads in a row
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int count = mGame.getNumPlayers();
			const int step = std::min(392 / count, 56);
			const std::vector<Line>& lines = mGame.getLines();
			const int asking = (mStep != Step::PHRASE && !mGame.getPlayer(mMe).mIsOut) ? getMessage().mWho : -1;
			for (int k = 0; k < count; ++k)
			{
				const Player& player = mGame.getPlayer(k);
				const Recti rect(200 - step * count / 2 + k * step, y, step - 1, 222 - y);
				const bool isTalking = (!lines.empty() && lines.back().mFrom == k && mGame.getTick() - lines.back().mTick < 70);
				const float light = player.mIsOut ? 0.3f : 1.0f;
				drawBox(drawer, rect, (asking == k) ? withAlpha(GOLD, alpha) : isTalking ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.24f, 0.28f, 0.5f, alpha), player.mIsOut ? Color(0.05f, 0.05f, 0.09f, alpha) : (asking == k) ? Color(0.2f, 0.26f, 0.5f, alpha) : Color(0.09f, 0.12f, 0.3f, alpha));
				const int size = std::min(step - 5, 24);
				mArt.drawPortrait(mIsBadnik[k], mFigure[k], Recti(rect.x + (rect.width - size) / 2, y + 2, size, 22), Color(light, light, light, alpha));
				std::string name = mNames[k];
				while (name.length() > 3 && global::mOxyfontTiny.getWidth(name) > step - 4)
					name.pop_back();
				Color color = getNameColor(k, alpha);
				color.r *= light;
				color.g *= light;
				color.b *= light;
				drawer.printText(global::mOxyfontTiny, Recti(rect.x, y + 26, rect.width, 8), name, 5, color);
				if (player.mIsOut)
				{
					for (int i = 0; i < 14; ++i)
					{
						drawer.drawRect(Recti(rect.x + rect.width / 2 - 7 + i, y + 7 + i, 2, 1), Color(0.8f, 0.3f, 0.3f, alpha));
						drawer.drawRect(Recti(rect.x + rect.width / 2 + 6 - i, y + 7 + i, 2, 1), Color(0.8f, 0.3f, 0.3f, alpha));
					}
				}
				else if (k != mMe && !player.mIsHuman && !mGame.getPlayer(mMe).mIsOut)
					drawHeart(drawer, rect.x + rect.width - 9, y + 2, mGame.getTrust(k, mMe), alpha);
				if (k == mGame.getCaller())
					renderReporter(rect.x + 1, y + 2, alpha);
			}
		}

		void Show::renderVoters(float alpha)
		{
			// Everybody lines up
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			const int count = mGame.getNumPlayers();
			const int rows = (count + 4) / 5;
			const int height = 168 / rows;
			for (int k = 0; k < count; ++k)
			{
				const Player& player = mGame.getPlayer(k);
				const int inRow = std::min(5, count - k / 5 * 5);
				const Recti rect(200 - inRow * 39 + (k % 5) * 78, 20 + k / 5 * height, 76, height - 2);
				const bool isChosen = (mCursor == k && !me.mIsOut);
				const bool hasVoted = (!player.mIsOut && mGame.getVote(k) != Game::NO_VOTE);
				const float light = player.mIsOut ? 0.3f : 1.0f;
				drawBox(drawer, rect, isChosen ? withAlpha(GOLD, alpha) : hasVoted ? withAlpha(GREEN, alpha) : Color(0.24f, 0.28f, 0.5f, alpha), player.mIsOut ? Color(0.05f, 0.05f, 0.09f, alpha) : isChosen ? Color(0.34f, 0.28f, 0.10f, alpha) : Color(0.09f, 0.12f, 0.3f, alpha));
				const Color white(light, light, light, alpha);
				if (height < 70 || player.mIsOut)
					mArt.drawPortrait(mIsBadnik[k], mFigure[k], Recti(rect.x + 6, rect.y + 14, rect.width - 12, rect.height - 18), white);
				else
				{
					drawer.drawRect(Recti(rect.x + 8, rect.y + rect.height - 8, rect.width - 16, 2), Color(0.3f, 0.36f, 0.62f, alpha));
					mArt.drawCharacter(mIsBadnik[k], mFigure[k], Pose::STAND, mClock * 60.0f, (float)(rect.x + rect.width / 2), (float)(rect.y + rect.height - 8), (k % 5) < 2 || ((k % 5) == 2 && (k & 1)), white);
				}
				Color color = getNameColor(k, alpha);
				color.r *= light;
				color.g *= light;
				color.b *= light;
				drawer.printText(global::mOxyfontTiny, Recti(rect.x, rect.y + 4, rect.width, 8), mNames[k], 5, color);
				if (k == mGame.getCaller())
					renderReporter(rect.x + 3, rect.y + 3, alpha);
				if (player.mIsOut)
					drawer.printText(global::mOxyfontTiny, Recti(rect.x, rect.y + rect.height - 11, rect.width, 8), "locked up", 5, Color(0.7f, 0.4f, 0.4f, alpha));
				else if (hasVoted)
				{
					// A little ballot
					drawer.drawRect(Recti(rect.x + rect.width - 18, rect.y + 14, 14, 11), Color(1.0f, 1.0f, 1.0f, alpha));
					for (int i = 0; i < 8; ++i)
						drawer.drawRect(Recti(rect.x + rect.width - 15 + i, rect.y + 17 + ((i < 3) ? i : (5 - i)) + 1, 1, 2), Color(0.1f, 0.6f, 0.2f, alpha));
				}
			}

			const Recti box(4, 190, 392, 32);
			drawBox(drawer, box, withAlpha(me.mIsOut ? 0x606880 : GOLD, alpha), withAlpha(NAVY, alpha));
			const bool hasVoted = (mHasVoted || mGame.getVote(mMe) != Game::NO_VOTE);
			std::string text = "Skip the vote? Then nobody has to go";
			if (me.mIsOut)
				text = canSpeedUp() ? "Flickies can't vote. Hold R: faster" : "Flickies can't vote";
			else if (hasVoted)
				text = "Waiting for the others...";
			else if (mCursor < count)
				text = (mCursor == mMe) ? std::string("That's you!") : ("Throw out " + mNames[mCursor] + "?");
			drawer.printText(global::mOxyfontRegular, Recti(200, 194, 0, 10), text, 5, (me.mIsOut || hasVoted) ? withAlpha(BLUE, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
			if (!me.mIsOut && !hasVoted)
				drawer.printText(global::mOxyfontTiny, Recti(200, 209, 0, 8), "TAP SOMEBODY BELOW, OR D-PAD AND A", 5, withAlpha(BLUE, alpha));
		}

		void Show::renderMeeting(float alpha)
		{
			// The chat is up here, and everything there is to say on the bottom screen
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isVoting = (mGame.getPhase() == Phase::VOTING);
			const Player& me = mGame.getPlayer(mMe);
			mArt.drawRoom(getMap().mHall, -8, 40, Color(0.3f, 0.3f, 0.4f, alpha));

			const int seconds = (isVoting ? mGame.getVotingTicksLeft() : mGame.getTalkingTicksLeft()) / TICKS;
			drawer.printText(global::mOxyfontRegular, Recti(6, 5, 0, 10), isVoting ? "WHO IS THE SPY?" : "THE MEETING", 4, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(394, 5, 0, 10), std::to_string(seconds), 6, (seconds < 6) ? withAlpha(RED, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));

			// Who has called it
			const int caller = mGame.getCaller();
			const auto drawCaller = [&]()
			{
				const std::string text = mNames[caller] + (mGame.isAboutCapsule() ? " found a capsule" : " pressed the button");
				const int width = global::mOxyfontSmall.getWidth(text);
				renderReporter(230 - width / 2 - 13, 5, alpha);
				drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), text, 5, withAlpha(BLUE, alpha));
			};
			if (isVoting)
			{
				drawCaller();
				renderVoters(alpha);
				if (mPhaseTime < 1.3f)
				{
					// Now it's serious
					const float in = clamp(mPhaseTime * 5.0f, 0.0f, 1.0f);
					const float out = clamp((mPhaseTime - 0.95f) * 4.0f, 0.0f, 1.0f);
					const int height = roundToInt(46.0f * in * (1.0f - out));
					drawer.drawRect(Recti(0, 112 - height / 2, 400, height), withAlpha(0xb01818, alpha * 0.95f));
					drawer.drawRect(Recti(0, 112 - height / 2, 400, 2), withAlpha(GOLD, alpha));
					drawer.drawRect(Recti(0, 110 + height / 2, 400, 2), withAlpha(GOLD, alpha));
					if (height > 20)
						drawer.printText(global::mSonicFontB, Recti(200 + roundToInt((1.0f - in) * 200.0f - out * 260.0f), 107, 0, 10), "TIME TO VOTE!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				}
				return;
			}

			const Line* question = me.mIsOut ? nullptr : mGame.getQuestion(mMe);
			const int thinking = mGame.getThinking();
			if (nullptr != question)
			{
				if (std::fmod(mClock, 1.0f) < 0.75f)
					drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), mNames[question->mFrom] + " is talking to you!", 5, withAlpha(RED, alpha));
			}
			else if (me.mIsOut && mPhaseTime < 6.0f)
				drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), canSpeedUp() ? "Flickies can only listen. Hold R: faster" : "Flickies can only listen", 5, withAlpha(BLUE, alpha));
			else if (thinking >= 0 && thinking != mMe)
				drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), mNames[thinking] + " is thinking" + std::string((size_t)(mClock * 3.0f) % 4, '.'), 5, withAlpha(BLUE, alpha));
			else
				drawCaller();
			renderChat(Recti(4, 18, 392, 166), alpha);
			renderEverybody(186, alpha);
		}

		void Show::renderReveal(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			mArt.drawSky((int)(mClock * 160.0f), Recti(0, 0, 400, 240), Color(0.9f, 0.9f, 1.0f, alpha));
			const int thrown = mGame.getThrown();
			const int count = mGame.getNumPlayers();

			// Who has voted for whom
			drawer.drawRect(Recti(0, 0, 400, 62), Color(0.0f, 0.0f, 0.05f, alpha * 0.65f));
			// Closer together if they've all got their own opinion
			int step = 13;
			int least = 46;
			for (; step > 5; --step)
			{
				int needed = 0;
				for (int target = 0; target <= count; ++target)
				{
					int votes = 0;
					for (int k = 0; k < count; ++k)
						votes += (mGame.getVote(k) == ((target < count) ? target : Game::SKIP_VOTE)) ? 1 : 0;
					needed += (votes == 0) ? 0 : (std::max(votes * step + 6, least) + 6);
				}
				if (needed <= 386)
					break;
				least = std::max(least - 3, 28);
			}
			int x = 10;
			for (int target = 0; target <= count; ++target)
			{
				int votes = 0;
				for (int k = 0; k < count; ++k)
					votes += (mGame.getVote(k) == ((target < count) ? target : Game::SKIP_VOTE)) ? 1 : 0;
				if (votes == 0)
					continue;
				const int width = std::max(votes * step + 6, least);
				if (x + width > 396)
					break;
				drawer.printText(global::mOxyfontTiny, Recti(x, 5, 0, 8), (target < count) ? mNames[target] : std::string("skipped"), 4, (target == thrown) ? withAlpha(GOLD, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
				int slot = 0;
				for (int k = 0; k < count; ++k)
				{
					if (mGame.getVote(k) != ((target < count) ? target : Game::SKIP_VOTE))
						continue;
					if (mPhaseTime > 0.25f + (float)slot * 0.12f)
						mArt.drawPortrait(mIsBadnik[k], mFigure[k], Recti(x + slot * step, 16, 24, 24), Color(1.0f, 1.0f, 1.0f, alpha));
					++slot;
				}
				drawer.printText(global::mOxyfontTiny, Recti(x, 44, 0, 8), std::to_string(votes), 4, withAlpha(BLUE, alpha));
				x += width + 6;
			}

			const float time = mPhaseTime - 1.6f;
			if (thrown < 0)
			{
				if (time > 0.0f)
				{
					drawer.printText(global::mSonicFontB, Recti(200, 112, 0, 10), mGame.isTie() ? "A TIE! NOBODY HAS TO GO" : "NOBODY HAS TO GO", 5, Color(1.0f, 1.0f, 1.0f, alpha));
					drawer.printText(global::mOxyfontRegular, Recti(200, 134, 0, 10), "And somebody here is still a spy...", 5, withAlpha(BLUE, alpha));
				}
				return;
			}
			// Off they go. And the costume, too
			const Player& player = mGame.getPlayer(thrown);
			const bool wasBadnik = mIsBadnik[thrown];
			if (time > 0.0f)
			{
				const float way = time * 110.0f;
				const float fallX = 420.0f - way;
				const float fallY = 110.0f + 26.0f * std::sin(time * 1.4f) + time * 9.0f;
				const bool isRevealed = (time > 1.7f);
				const Color white(1.0f, 1.0f, 1.0f, alpha);
				const bool isDoctor = (thrown == mGame.getRobotnik());
				if (isRevealed && player.mIsSpy)
				{
					// There was somebody else inside
					if (isDoctor)
						mArt.drawDoctor(mClock * 60.0f, fallX, fallY + std::sin(mClock * 3.0f) * 4.0f, white);		// Him!
					else
						mArt.drawCharacter(!wasBadnik, wasBadnik ? (player.mCharacter % 3) : player.mCharacter, wasBadnik ? Pose::HURT : Pose::WALK, mClock * 60.0f, fallX, fallY + 30.0f, false, white);
					const float since = time - 1.7f;
					for (int k = 0; k < 10 && since < 1.0f; ++k)
					{
						const float angle = (float)k * 0.628f;
						const int size = 4 - (int)(since * 4.0f);
						drawer.drawRect(Recti(roundToInt(fallX + std::cos(angle) * since * 70.0f), roundToInt(fallY + std::sin(angle) * since * 70.0f), size, size), withAlpha((k & 1) ? GOLD : 0xffffff, alpha * (1.0f - since)));
					}
				}
				else
					mArt.drawCharacter(wasBadnik, mFigure[thrown], wasBadnik ? Pose::STAND : Pose::HURT, mClock * 60.0f, fallX, fallY + 30.0f, false, white);
				drawer.printText(global::mOxyfontRegular, Recti(200, 178, 0, 10), mNames[thrown] + " has to leave the " + getMap().mPlace + "...", 5, white);
				if (isRevealed)
				{
					const char* const truth = isDoctor ? "IT WAS ROBOTNIK HIMSELF" : !player.mIsSpy ? "AND WAS NOT A SPY" : "AND WAS A SPY";
					drawer.printText(global::mSonicFontB, Recti(200, 196, 0, 10), truth, 5, player.mIsSpy ? withAlpha(GREEN, alpha) : withAlpha(RED, alpha));
					const int misleader = mGame.getMisleader();
					if (!player.mIsSpy && misleader >= 0 && time > 2.4f)
					{
						// And whose idea was that?
						const std::string text = (misleader == mMe) ? std::string("It was YOUR idea. Nobody trusts you as much anymore...") : ("It was " + mNames[misleader] + "'s idea. That costs a lot of trust!");
						const int width = global::mOxyfontSmall.getWidth(text);
						mArt.drawPortrait(mIsBadnik[misleader], mFigure[misleader], Recti(200 - width / 2 - 24, 212, 22, 22), Color(1.0f, 1.0f, 1.0f, alpha));
						drawer.printText(global::mOxyfontSmall, Recti(204, 219, 0, 10), text, 5, withAlpha(0xffa098, alpha));
					}
				}
			}
		}

		void Show::renderResult(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			mArt.drawSky((int)(mClock * 26.0f), Recti(0, 0, 400, 240), mWon ? Color(0.9f, 0.9f, 1.0f, alpha) : Color(0.6f, 0.35f, 0.45f, alpha));
			const Player& me = mGame.getPlayer(mMe);
			const bool spiesWon = mGame.haveSpiesWon();
			drawer.printText(global::mSonicFontB, Recti(200, 22, 0, 10), spiesWon ? "THE SPIES HAVE WON" : "THE CREW HAS WON", 5, mWon ? withAlpha(GREEN, alpha) : withAlpha(RED, alpha));
			const char* reason = "";
			switch (mGame.getEnding())
			{
				case Ending::WORK_DONE:	 reason = getMap().mArrived;  break;
				case Ending::SPIES_OUT:	 reason = "There's no spy left on board!";  break;
				case Ending::FEW_LEFT:	 reason = "There's nobody left who could stop them.";  break;
				case Ending::TRICKS:	 reason = getMap().mBroken;  break;
				case Ending::ENGINE:	 reason = getMap().mExploded;  break;
				default:				 break;
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, 44, 0, 10), reason, 5, Color(1.0f, 1.0f, 1.0f, alpha));

			// Now it all comes out
			drawer.drawRect(Recti(0, 132, 400, 5), withAlpha(0xd86c24, alpha));
			drawer.drawRect(Recti(0, 137, 400, 9), withAlpha(0x6c3010, alpha));
			const int count = mGame.getNumPlayers();
			for (int n = 0; n < count; ++n)
			{
				const int k = (count <= 10) ? n : (n < count / 2) ? (n * 2 + 1) : ((n - count / 2) * 2);
				const float back = (count > 10 && (k & 1) != 0) ? 14.0f : 0.0f;		// The second row
				const Player& player = mGame.getPlayer(k);
				const float x = 200.0f + ((float)k - (float)(count - 1) * 0.5f) * std::min(38.0f, 372.0f / (float)count);
				const float hop = (player.mIsSpy == spiesWon) ? std::fabs(std::sin(mClock * 5.0f + (float)k)) * 12.0f : 0.0f;
				const float light = (player.mIsSpy == spiesWon) ? 1.0f : 0.55f;
				const bool isDoctor = (k == mGame.getRobotnik());
				if (isDoctor)
					mArt.drawDoctor(mClock * 60.0f, x, 106.0f - hop * 0.5f - back + std::sin(mClock * 3.0f) * 3.0f, Color(light, light, light, alpha));
				else
					mArt.drawCharacter(mIsBadnik[k], mFigure[k], Pose::STAND, mClock * 60.0f, x, 132.0f - hop - back, x < 200.0f, Color(light, light, light, alpha));
				if (k < (int)mNicknames.size())
				{
					std::string name = mNicknames[k];
					while (name.length() > 2 && global::mOxyfontTiny.getWidth(name) > 37)
						name.pop_back();
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), (back > 0.0f) ? 145 : 138, 0, 8), name, 5, withAlpha((k == mMe) ? GREEN : BLUE, alpha));
				}
				if (player.mIsSpy)
				{
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 72 - roundToInt(back) - (isDoctor ? 8 : 0), 0, 8), isDoctor ? "ROBOTNIK!" : "SPY!", 5, withAlpha(RED, alpha));
					drawArrow(drawer, roundToInt(x), 82 - roundToInt(back) - (isDoctor ? 8 : 0), 2, 4, withAlpha(RED, alpha));
				}
			}
			std::string line;
			if (me.mIsSpy)
				line = "You locked up " + std::to_string(mGame.getNumCaptures(mMe)) + " of them";
			else
				line = "You did " + std::to_string(me.getJobsDone()) + " of " + std::to_string(me.mJobs.size()) + " jobs" + (mCorrectVotes > 0 ? ", and unmasked " + std::to_string(mCorrectVotes) + (mCorrectVotes == 1 ? " spy" : " spies") : std::string());
			drawBox(drawer, Recti(60, 152, 280, 44), withAlpha(GOLD, alpha), withAlpha(NAVY, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(200, 159, 0, 10), line, 5, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 178, 0, 10), (mRings > 0) ? String(0, "+%d rings for your Ring Bank!", mRings) : mWon ? String("The first three wins of each day bring rings") : String("No rings this time"), 5, withAlpha((mRings > 0) ? GOLD : BLUE, alpha));
			if (mTime > 1.5f)
				drawer.printText(global::mOxyfontSmall, Recti(200, 205, 0, 10), "A: Back to the harbor", 5, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
