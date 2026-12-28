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
#include "sonic3air/menu/N3DSSpyIcons.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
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
			const uint8 MUSIC_SHIP = 0x0a;			// Flying Battery
			const uint8 MUSIC_ALARM = 0x31;
			const uint8 MUSIC_MEETING = 0x2e;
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
			const uint8 SFX_BUBBLE = 0x4b;
			const uint8 SFX_LINE = 0x5b;
			const uint8 SFX_VOTE = 0x45;
			const uint8 SFX_THROWN = 0x51;
			const uint8 SFX_PUMP = 0x3c;
			const uint8 SFX_NOTES[4] = { 0x33, 0x5b, 0x45, 0x4b };

			const int GROUP_SIZES[3] = { 6, 8, 10 };
			const int GROUP_SPIES[3] = { 1, 1, 2 };

			const int NUM_GROUPS = 7;

			enum LobbyRow { ROW_PLAY = 0, ROW_CAST, ROW_CHARACTER, ROW_SIZE, ROW_ROLE, NUM_ROWS };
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
		}


		// The ship on the bottom screen, with the player and what there is to do
		class MapPage : public bottomscreen::Page
		{
		public:
			const Game* mGame = nullptr;
			int mMe = 0;
			std::string mTitle;
			std::vector<std::string> mLines;		// In a meeting or the lobby
			bool mIsHidden = true;					// No map now
			bool mIsNotebook = false;

			virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
			{
				(void)touch;
				// Everything that's in the picture, so it only gets drawn if something has changed
				uint64 state = (uint64)mIsHidden | ((uint64)mLines.size() << 1);
				for (const std::string& line : mLines)
					state = state * 31 + rmx::getMurmur2_64(line);
				++mTicks;
				if (!mIsHidden && nullptr != mGame && mGame->getNumPlayers() > 0)
				{
					const Player& player = mGame->getPlayer(mMe);
					state = state * 31 + (uint64)((int)player.mX / 6 + ((int)player.mY / 8) * 1000);
					state = state * 31 + (uint64)player.getJobsDone() + ((uint64)mGame->getTricksDone() << 20) + ((uint64)mGame->getSabotage() << 8) + (uint64)(player.mIsOut ? 0x10000 : 0);
					state = state * 31 + (uint64)((mTicks / 20) & 1);
				}
				if (!everything && state == mLastState)
					return Area();
				mLastState = state;
				mCanvas.setPixels((uint32*)canvas);
				drawAll();
				Area area;
				area.mWidth = gear::Canvas::WIDTH;
				area.mHeight = gear::Canvas::HEIGHT;
				return area;
			}

		private:
			void drawAll()
			{
				mCanvas.fill(Recti(0, 0, 320, 240), rgb(0x080a1c));
				for (int k = 0; k < 40; ++k)
					mCanvas.fill(Recti((k * 83) % 320, (k * 47) % 240, 1, 1), rgb(0x484878));
				mCanvas.drawPanel(Recti(6, 6, 308, 22), rgb(0xffcc33), 90);
				mCanvas.drawLabel(Recti(6, 6, 308, 22), mTitle, rgb(0xffffff));
				if (mIsHidden || nullptr == mGame || mGame->getNumPlayers() == 0)
				{
					for (size_t k = 0; k < mLines.size(); ++k)
						mCanvas.drawText((mIsNotebook || mLines.size() > 9) ? global::mOxyfontSmall : global::mOxyfontRegular, Recti(16, 42 + (int)k * 20, 294, 16), mLines[k], 4, (mIsNotebook && mLines[k].find("not seen") != std::string::npos) ? rgb(0x7078a0) : rgb(0xd8e0ff));
					return;
				}

				const Player& player = mGame->getPlayer(mMe);
				const bool blink = ((mTicks / 20) & 1) != 0;
				const int here = player.getRoom();
				for (int room = 0; room < NUM_ROOMS; ++room)
				{
					const Recti rect = getRect(room);
					const bool broken = (mGame->getSabotage() != Sabotage::NONE && getRepairRoom(mGame->getSabotage()) == room);
					mCanvas.fill(rect, broken ? (blink ? rgb(0xb42424) : rgb(0x601018)) : (room == here) ? rgb(0x304888) : rgb(0x18204a));
					mCanvas.fill(Recti(rect.x, rect.y + rect.height - 2, rect.width, 2), rgb(0xb46c24));
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 2, rect.width, 10), getRoomName(room), 5, rgb(0xa8b8f0));
				}
				for (const Shaft& shaft : SHAFTS)
				{
					const int up = toMapX((float)shaft.mSpringX);
					const int down = toMapX((float)shaft.mTrapX);
					const int y = 34 + shaft.mDeck * 46 - 4;
					for (int k = 0; k < 4; ++k)
					{
						mCanvas.fill(Recti(up - k, y - 2 + k, k * 2 + 1, 1), rgb(0xffcc33));
						mCanvas.fill(Recti(down - k, y + 5 - k, k * 2 + 1, 1), rgb(0xffcc33));
					}
				}
				int row = 0;
				if (player.mIsSpy)
				{
					// The secret ones, for all spies together. The alibis are only on the map
					for (const Job& trick : mGame->getTricks())
					{
						const Station& station = STATIONS[trick.mStation];
						const int x = toMapX((float)station.mX);
						const int y = 34 + station.mRoom / ROOMS_PER_DECK * 46 + 30;
						if (!trick.mDone)
						{
							mCanvas.drawDisc((float)x, (float)y, 5.0f, rgb(0x080a1c));
							for (int k = -3; k <= 3; ++k)
							{
								mCanvas.fill(Recti(x + k - 1, y + k, 3, 1), blink ? rgb(0xffffff) : rgb(0xff5548));
								mCanvas.fill(Recti(x - k - 1, y + k, 3, 1), blink ? rgb(0xffffff) : rgb(0xff5548));
							}
						}
						const Recti line(14 + (row & 1) * 150, 178 + row / 2 * 19, 146, 18);
						mCanvas.fill(Recti(line.x, line.y + 1, 7, 7), rgb(0xb04848));
						mCanvas.fill(Recti(line.x + 1, line.y + 2, 5, 5), trick.mDone ? rgb(0xff5548) : rgb(0x080a1c));
						mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y, 134, 9), station.mName, 4, trick.mDone ? rgb(0x906060) : rgb(0xffc0b8));
						mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y + 9, 134, 9), getRoomName(station.mRoom), 4, rgb(0x9098c0));
						++row;
					}
				}
				for (const Job& job : player.mJobs)
				{
					const Station& station = STATIONS[job.mStation];
					const int x = toMapX((float)station.mX);
					const int y = 34 + station.mRoom / ROOMS_PER_DECK * 46 + 30;
					if (!job.mDone)
					{
						mCanvas.drawDisc((float)x, (float)y, 4.5f, rgb(0x080a1c));
						mCanvas.drawDisc((float)x, (float)y, 3.2f, (blink && !player.mIsSpy) ? rgb(0xffffff) : rgb(0xffcc33));
					}
					if (player.mIsSpy)
						continue;
					const std::string text = std::string(station.mName) + "  -  " + getRoomName(station.mRoom);
					mCanvas.drawText(global::mOxyfontSmall, Recti(26, 176 + row * 12, 280, 12), text, 4, job.mDone ? rgb(0x509060) : rgb(0xd8e0ff));
					mCanvas.fill(Recti(12, 179 + row * 12, 7, 7), rgb(0x6070b0));
					mCanvas.fill(Recti(13, 180 + row * 12, 5, 5), job.mDone ? rgb(0x60ff78) : rgb(0x080a1c));
					++row;
				}
				if (player.mIsSpy)
				{
					for (const Vent& vent : VENTS)
					{
						const int x = toMapX((float)vent.mX);
						const int y = 34 + vent.mRoom / ROOMS_PER_DECK * 46 + 30;
						for (int k = 0; k < 3; ++k)
							mCanvas.fill(Recti(x - 4, y - 3 + k * 3, 9, 2), rgb(0xff5548));
					}
				}
				const float x = (float)toMapX(player.mX);
				const float y = 34.0f + player.mY * 46.0f / (float)DECK_HEIGHT - 10.0f;
				mCanvas.drawDisc(x, y, 6.0f, rgb(0x000000));
				mCanvas.drawDisc(x, y, 4.6f, player.mIsOut ? rgb(0xc8d8ff) : player.mIsSpy ? rgb(0xff5548) : rgb(0x60ff78));
			}
			static Recti getRect(int room)		{ return Recti(8 + room % ROOMS_PER_DECK * 76, 34 + room / ROOMS_PER_DECK * 46, 75, 42); }
			static int toMapX(float x)			{ return 8 + roundToInt(x * 76.0f / (float)ROOM_WIDTH); }

		private:
			gear::Canvas mCanvas;
			uint64 mLastState = 0;
			uint32 mTicks = 0;
		};


		Show::Show()  {}
		Show::~Show() { stop(); }

		void Show::start(int character)
		{
			mCharacter = character;
			mArt.start();
			mMap.reset(new MapPage());
			showIntro();
			gear::lendScreen(mMap.get());
			setState(State::LOBBY);
			playMusic(MUSIC_LOBBY);
		}

		void Show::showIntro()
		{
			mMap->mIsHidden = true;
			mMap->mIsNotebook = false;
			mMap->mTitle = "EGGSPIONAGE";
			mMap->mLines = { "Robotnik's airship is on its way, and everybody", "has work to do. But somebody on board is a SPY!", "",
							 "Circle Pad: walk    A: jump    X: do something", "D-Pad: talk to those around you", "Up on a red spring, Down on a trapdoor",
							 "The hearts show how much they trust you.", "Locked in a capsule? Go on as a Flicky!", "An idea by celi" };
		}

		void Show::stop()
		{
			spynet::end();
			mLink = Link::NONE;
			if (mMap)
			{
				gear::lendScreen(nullptr);
				mMap.reset();
			}
			mArt.release();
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
			AudioOut::instance().setMenuMusic(music);
		}

		void Show::startGame()
		{
			Setup setup;
			setup.mCharacter = mCharacter;
			setup.mSeed = (uint32)svcGetSystemTick();
			mMe = 0;
			mNicknames.clear();
			if (mLink != Link::NONE)
			{
				// The same for everybody
				spynet::LockedSession session;
				const std::vector<spynet::Person>& people = session->getRoundPeople();
				const spynet::Settings& settings = session->getRoundSettings();
				mMe = std::max(session->getMyIndex(), 0);
				mCast = settings.mCast % NUM_CASTS;
				mSize = std::min((int)settings.mSize, 2);
				mRole = std::min((int)settings.mRole, 2);
				setup.mSeed = session->getSeed();
				setup.mHumans = (int)people.size();
				for (size_t k = 0; k < people.size(); ++k)
				{
					((k == 0) ? setup.mCharacter : setup.mOthers[k]) = people[k].mCharacter;
					mNicknames.push_back(people[k].mName);
				}
			}
			setup.mPlayers = GROUP_SIZES[mSize];
			setup.mSpies = GROUP_SPIES[mSize];
			setup.mRole = mRole;
			// Who's a badnik: in a mixed group that's up to each player, and to chance for the CPUs
			for (int k = 0; k < MAX_PLAYERS; ++k)
			{
				const int character = (k == 0) ? setup.mCharacter : setup.mOthers[k];
				mIsBadnik[k] = isBadnik(character);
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
				mNames[k] = Art::getName(mIsBadnik[k], mGame.getPlayer(k).mCharacter);
				mShown[k] = 0.0f;
				mWalked[k] = 0.0f;
			}
			for (float& light : mRoomLight)
				light = 0.0f;
			mCamera = Vec2f(mGame.getPlayer(mMe).mX - 200.0f, (float)DECK_HEIGHT - 26.0f);
			mStepTime = 0.0f;
			mPending = Input();
			mPuzzle = Puzzle();
			mDarkness = 0.0f;
			mShake = 0.0f;
			mCaught = -1.0f;
			mNotice.clear();
			mCorrectVotes = 0;
			mLastPhase = Phase::PLAYING;
			mMap->mGame = &mGame;
			mMap->mTitle = mGame.getPlayer(mMe).mIsSpy ? "THE SHIP  -  AND YOUR SECRET JOBS" : "THE SHIP  -  AND YOUR JOBS";
			mMap->mIsHidden = false;
			mMap->mIsNotebook = false;
			setState(State::ROLE);
			playMusic(MUSIC_SHIP);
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
					if (start && !mPuzzle.mActive && !isMeeting())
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
					case ROW_PLAY:	mPlay = (mPlay + change + 3) % 3;  mLinkProblem.clear();  break;
					case ROW_CAST:
						mCast = (mCast + change + NUM_CASTS) % NUM_CASTS;
						mCharacter %= getNumCharacters();
						break;
					case ROW_SIZE:  mSize = (mSize + change + 3) % 3;  break;
					case ROW_ROLE:	mRole = (mRole + change + 3) % 3;  break;
					default:
						if (mLink == Link::NONE)
							mCharacter = (mCharacter + change + getNumCharacters()) % getNumCharacters();
						else
						{
							// Everybody's somebody else
							spynet::LockedSession session;
							do
								mCharacter = (mCharacter + change + getNumCharacters()) % getNumCharacters();
							while (session->isTaken((uint8_t)mCharacter));
							session->setCharacter((uint8_t)mCharacter);
							mChosenAt = mClock;
						}
						break;
				}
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
						setState(State::LOADING);
				}
				else if (mLink == Link::GUEST)
					playSound(SFX_WRONG);				// That's up to the host
				else if (mPlay == PLAY_ALONE)
				{
					playSound(SFX_ACCEPT);
					setState(State::LOADING);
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
					}
					else
					{
						mLink = Link::GUEST;
						mShipCursor = 0;
						spynet::search(journal::getSwapId(), profile::getNickname(), (uint8_t)mCharacter);
						setState(State::SHIPS);
					}
				}
			}
		}

		int Show::getNumCharacters() const						{ return (mCast == CAST_MIXED) ? (2 * MAX_PLAYERS) : MAX_PLAYERS; }
		bool Show::isBadnik(int character) const				{ return mCast == CAST_BADNIKS || (mCast == CAST_MIXED && character >= MAX_PLAYERS); }
		const std::string& Show::getCharacterName(int character) const	{ return Art::getName(isBadnik(character), character % MAX_PLAYERS); }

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
					session->setSettings(settings);
				}
				else
				{
					if (mState == State::LOBBY)
					{
						mCast = session->getSettings().mCast % NUM_CASTS;
						mSize = std::min((int)session->getSettings().mSize, 2);
						mRole = std::min((int)session->getSettings().mRole, 2);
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
				}
			}
			if (starts)
			{
				playSound(SFX_ACCEPT);
				mLeaving = false;
				setState(State::LOADING);
			}
			if (mState == State::LOBBY)
			{
				// Who's here
				mMap->mIsHidden = true;
				mMap->mIsNotebook = false;
				mMap->mTitle = (mLink == Link::HOST) ? "YOUR SHIP" : (mHostName + "'s SHIP");
				mMap->mLines = { "On board:" };
				for (size_t k = 0; k < mPeople.size(); ++k)
					mMap->mLines.push_back("   " + mPeople[k].mName + ((k == 0) ? " (captain)" : "") + ":  " + getCharacterName(mPeople[k].mCharacter));
				if ((int)mPeople.size() < spynet::MAX_HUMANS)
					mMap->mLines.push_back("   ... and room for " + std::to_string(spynet::MAX_HUMANS - (int)mPeople.size()) + " more");
				mMap->mLines.push_back("CPUs play everybody else.");
			}
		}

		Input Show::readInput()
		{
			// The game's own mapping doesn't tell the Circle Pad from the D-Pad, and here it makes a difference
			const uint32 held = mLeaving ? 0 : hidKeysHeld();
			Input input;
			input.mMove = (held & KEY_CPAD_RIGHT) ? 1 : (held & KEY_CPAD_LEFT) ? -1 : 0;
			if (mGame.getPlayer(mMe).mVent >= 0)
				input.mMove = (held & (KEY_CPAD_RIGHT | KEY_DRIGHT)) ? 1 : (held & (KEY_CPAD_LEFT | KEY_DLEFT)) ? -1 : 0;		// Nobody to talk to in there
			input.mUp = (held & KEY_CPAD_UP) != 0;
			input.mDown = (held & KEY_CPAD_DOWN) != 0;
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
				if (mPuzzle.mActive)
				{
					updatePuzzle(timeElapsed);
				}
				else
				{
					mPending.mJump |= (pressed & (KEY_A | KEY_B)) != 0;
					mPending.mUse |= (pressed & KEY_X) != 0;
					mPending.mCapture |= (pressed & KEY_Y) != 0;
					if (pressed & KEY_DUP)
						mPending.mSay = Say::FOLLOW;
					else if (pressed & KEY_DDOWN)
						mPending.mSay = Say::HELP;
					else if (pressed & KEY_DLEFT)
						mPending.mSay = Say::WARN;
					else if (pressed & KEY_DRIGHT)
						mPending.mSay = Say::TRUST;
					if (me.mIsSpy && (pressed & KEY_L))
						mPending.mSabotage = Sabotage::LIGHTS;
					else if (me.mIsSpy && (pressed & KEY_R))
						mPending.mSabotage = Sabotage::ENGINE;
				}
			}
			else if (mPuzzle.mActive)
			{
				mPuzzle = Puzzle();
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
					mGroup = 1;
					mStep = Step::PHRASE;
					mQuestionTick = 0;
					mPlace = me.getRoom();
					mWho = (mMe == 0) ? 1 : 0;
					showNotes();
				}
				else if (mLastPhase == Phase::VOTING)
					mCursor = mGame.getNumPlayers();
				else if (mLastPhase == Phase::PLAYING)
				{
					mMap->mIsHidden = false;
					mMap->mIsNotebook = false;
					mMap->mTitle = me.mIsSpy ? "THE SHIP  -  AND YOUR SECRET JOBS" : "THE SHIP  -  AND YOUR JOBS";
					mCamera = Vec2f(me.mX - 200.0f, me.mY - 160.0f);
				}
			}
			if (isMeeting() && !mLeaving)
				updateMeeting();
			updateMusic();

			// Where to look, and what there is to see
			const float smooth = std::min(timeElapsed * 9.0f, 1.0f);
			const float goalX = clamp(me.mX + (me.mToRight ? 24.0f : -24.0f) - 200.0f, 0.0f, (float)(SHIP_WIDTH - 400));
			const float goalY = clamp(me.mY - 160.0f, -26.0f, (float)(SHIP_HEIGHT - 206));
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
				if (!me.mIsOut && k != room && k / ROOMS_PER_DECK == room / ROOMS_PER_DECK && std::abs(k - room) == 1)
				{
					const float wall = (float)(std::max(k, room) % ROOMS_PER_DECK * ROOM_WIDTH);
					goal = (std::fabs(me.mX - wall) < 76.0f) ? 0.9f : 0.0f;
				}
				mRoomLight[k] += clamp(goal - mRoomLight[k], -timeElapsed * 4.0f, timeElapsed * 4.0f);
			}
			const float dark = (mGame.getSabotage() == Sabotage::LIGHTS && !me.mIsSpy && !me.mIsOut) ? 1.0f : 0.0f;
			mDarkness += clamp(dark - mDarkness, -timeElapsed * 2.0f, timeElapsed * 3.0f);
		}

		spynet::Frame Show::takeFrame()
		{
			spynet::Frame frame;
			if (!mPuzzle.mActive && mGame.getPhase() == Phase::PLAYING)
			{
				frame.mInput = readInput();
				frame.mInput.mJump = mPending.mJump;
				frame.mInput.mUse = mPending.mUse;
				frame.mInput.mCapture = mPending.mCapture;
				frame.mInput.mSay = mPending.mSay;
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
				playMusic((mGame.getSabotage() == Sabotage::ENGINE && mGame.getSabotageTicks() < 13 * TICKS) ? MUSIC_ALARM : MUSIC_SHIP);
			else if (isMeeting())
				playMusic(MUSIC_MEETING);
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
							mPuzzle = Puzzle();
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
					case Event::BUSY:		if (isMine) openPuzzle(me.mStation);  break;
					case Event::ALARM:
						mPuzzle = Puzzle();
						mShake = 0.4f;
						playSound(SFX_ALARM);
						break;
					case Event::SABOTAGE:
						mNotice = (mGame.getSabotage() == Sabotage::LIGHTS) ? "SOMEBODY TURNED OFF THE LIGHTS!" : "THE ENGINE IS OVERHEATING!";
						mNoticeTime = 0.0f;
						playSound(SFX_ALARM);
						break;
					case Event::TRICK:
						mNotice = me.mIsSpy ? "ONE MORE SECRET JOB DONE!" : "SOMETHING IS BROKEN AGAIN!";
						mNoticeTime = 0.0f;
						playSound(SFX_CAPTURE);
						break;
					case Event::REPAIRED:
						mNotice = "FIXED! BACK TO WORK";
						mNoticeTime = 0.0f;
						playSound(SFX_ACCEPT);
						break;
					case Event::BUBBLE:		if (isMine || isVisible) playSound(SFX_BUBBLE);  break;
					case Event::LINE:		playSound(SFX_LINE);  break;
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
			mRings = onResult(isSpy, mWon, (uint32)mGame.getNumCaptures(mMe), (uint32)mCorrectVotes);
			mPuzzle = Puzzle();
			mMap->mIsHidden = true;
			mMap->mIsNotebook = false;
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
				if (player.mIsOut)
					text << (player.mWasThrown ? ",  thrown out" : ",  locked up");
				mMap->mLines.push_back(text.toStdString());
			}
			mMap->mTitle = mWon ? "WELL DONE!" : "NEXT TIME!";
			setState(State::RESULT);
			playMusic(mWon ? MUSIC_WON : MUSIC_LOST);
		}


		// ----- The work -----

		void Show::openPuzzle(int station)
		{
			if (station < 0)
				return;
			mPuzzle = Puzzle();
			mPuzzle.mActive = true;
			mPuzzle.mStation = station;
			mPuzzle.mWork = STATIONS[station].mWork;
			uint32 seed = (uint32)svcGetSystemTick() | 1;
			const auto random = [&](uint32 range)
			{
				seed ^= seed << 13;
				seed ^= seed >> 17;
				seed ^= seed << 5;
				return (int)((seed >> 4) % range);
			};
			mPuzzle.mLength = (mPuzzle.mWork == Work::SEQUENCE) ? 7 : (mPuzzle.mWork == Work::MEMORY) ? 4 : 3;
			for (int k = 0; k < 8; ++k)
				mPuzzle.mOrder[k] = random(4);
			mPuzzle.mTarget = 0.15f + (float)random(60) * 0.01f;
			playSound(SFX_MOVE);
		}

		void Show::updatePuzzle(float timeElapsed)
		{
			Puzzle& puzzle = mPuzzle;
			const uint32 pressed = hidKeysDown();
			puzzle.mTime += timeElapsed;
			puzzle.mPressed = std::max(puzzle.mPressed - timeElapsed, 0.0f);
			if (puzzle.mFlash >= 0.0f)
			{
				puzzle.mFlash += timeElapsed;
				if (puzzle.mFlash > 0.5f)
					puzzle.mFlash = -1.0f;
			}
			if (puzzle.mDone >= 0.0f)
			{
				puzzle.mDone += timeElapsed;
				if (puzzle.mDone > 0.5f)
				{
					puzzle = Puzzle();
					send(Command::FINISH);
				}
				return;
			}
			if (puzzle.mTime < 0.15f)
				return;
			if (pressed & (KEY_B | KEY_X))
			{
				playSound(SFX_BACK);
				puzzle = Puzzle();
				send(Command::CANCEL);
				return;
			}
			const int direction = (pressed & KEY_UP) ? 0 : (pressed & KEY_RIGHT) ? 1 : (pressed & KEY_DOWN) ? 2 : (pressed & KEY_LEFT) ? 3 : -1;
			bool done = false;
			const auto fail = [&]()
			{
				playSound(SFX_WRONG);
				puzzle.mFlash = 0.0f;
			};
			switch (puzzle.mWork)
			{
				case Work::PUMP:
					puzzle.mValue = std::max(puzzle.mValue - timeElapsed * 0.08f, 0.0f);
					if (pressed & KEY_A)
					{
						puzzle.mValue += 0.085f;
						puzzle.mPressed = 0.1f;
						playSound(SFX_PUMP);
					}
					done = (puzzle.mValue >= 1.0f);
					break;

				case Work::SEQUENCE:
					if (direction < 0)
						break;
					if (direction == puzzle.mOrder[puzzle.mStep])
					{
						++puzzle.mStep;
						playSound(SFX_MOVE);
					}
					else
					{
						puzzle.mStep = 0;
						fail();
					}
					done = (puzzle.mStep >= puzzle.mLength);
					break;

				case Work::TIMING:
				{
					const float speed = 0.75f + (float)puzzle.mStep * 0.2f;
					const float way = std::fmod(puzzle.mTime * speed, 2.0f);
					puzzle.mValue = (way < 1.0f) ? way : (2.0f - way);
					if ((pressed & KEY_A) == 0)
						break;
					if (puzzle.mValue >= puzzle.mTarget && puzzle.mValue <= puzzle.mTarget + 0.17f)
					{
						++puzzle.mStep;
						puzzle.mTarget = std::fmod(puzzle.mTarget + 0.37f, 0.8f);
						playSound(SFX_VOTE);
					}
					else
						fail();
					done = (puzzle.mStep >= puzzle.mLength);
					break;
				}

				default:
				{
					// First they light up one after another
					const float each = 0.55f;
					if (puzzle.mShowing < each * (float)puzzle.mLength + 0.3f)
					{
						const int before = (int)((puzzle.mShowing - 0.3f) / each);
						const bool wasOn = (puzzle.mShowing >= 0.3f);
						puzzle.mShowing += timeElapsed;
						const int now = (int)((puzzle.mShowing - 0.3f) / each);
						if (puzzle.mShowing >= 0.3f && (now != before || !wasOn) && now < puzzle.mLength)
							playSound(SFX_NOTES[puzzle.mOrder[now]]);
						break;
					}
					if (direction < 0)
						break;
					puzzle.mLast = direction;
					puzzle.mPressed = 0.2f;
					if (direction == puzzle.mOrder[puzzle.mStep])
					{
						playSound(SFX_NOTES[direction]);
						++puzzle.mStep;
					}
					else
					{
						fail();
						puzzle.mStep = 0;
						puzzle.mShowing = -0.4f;			// Once more
					}
					done = (puzzle.mStep >= puzzle.mLength);
					break;
				}
			}
			if (done)
				puzzle.mDone = 0.0f;
		}


		// ----- The meeting -----

		void Show::showNotes()
		{
			// Whom the player has seen, the latest ones first
			mMap->mIsHidden = true;
			mMap->mIsNotebook = true;
			mMap->mTitle = "YOUR NOTES";
			std::vector<std::pair<uint32, std::string>> notes;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (k == mMe || mGame.getPlayer(k).mIsOut)
					continue;
				const std::vector<Note>& list = mGame.getNotes(mMe, k);
				const uint32 now = mGame.getMeetingTick();
				if (list.empty() || list.back().mTick + 90 * TICKS < now)
				{
					notes.emplace_back(0, mNames[k] + ":  not seen");
					continue;
				}
				const Note& note = list.back();
				const uint32 ago = (now - std::min<uint32>(note.mTick, now)) / TICKS;
				std::string text = mNames[k] + ":  " + getRoomName(note.mRoom);
				if (note.mHeading >= 0 && note.mHeading != note.mRoom)
					text += std::string(" > ") + getRoomName(note.mHeading);
				text += (ago < 2) ? std::string(",  just now") : (",  " + std::to_string(ago) + " s before");
				notes.emplace_back(note.mTick, text);
			}
			std::stable_sort(notes.begin(), notes.end(), [](const std::pair<uint32, std::string>& a, const std::pair<uint32, std::string>& b) { return a.first > b.first; });
			mMap->mLines.clear();
			for (const auto& pair : notes)
				mMap->mLines.push_back(pair.second);
		}

		Show::Phrases Show::getPhrases(int group) const
		{
			Phrases phrases;
			switch (group)
			{
				case 0:
				{
					phrases.mTitle = "ANSWER";
					const Line* question = mGame.getQuestion(mMe);
					if (nullptr == question)
						break;
					switch (question->mSay)
					{
						case Say::ASK:			phrases.mList = { Say::WHERE, Say::WITH, Say::WORKING, Say::ALONE, Say::PASSING, Say::DUNNO };  break;
						case Say::ASK_WHO:		phrases.mList = { Say::WITH, Say::ALONE, Say::SAWNOBODY, Say::DUNNO };  break;
						case Say::ASK_SEEN:		phrases.mList = { Say::SAW, Say::HEADING, Say::SEENWORK, Say::SAWNOBODY, Say::DUNNO };  break;
						case Say::ASK_WHY:		phrases.mList = { Say::SAW, Say::HEADING, Say::NEAR, Say::WITNESS, Say::VENTED, Say::TAMPER, Say::CHANGED, Say::FEELING };  break;
						case Say::ASK_DOING:	phrases.mList = { Say::WORKING, Say::PASSING, Say::WITH, Say::DENY, Say::LIAR, Say::DUNNO };  break;
						case Say::SAW:
						case Say::HEADING:
						case Say::NEAR:			phrases.mList = { Say::ADMIT, Say::PASSING, Say::WORKING, Say::WITH, Say::LIAR, Say::DENY };  break;
						case Say::WITNESS:
						case Say::VENTED:
						case Say::TAMPER:		phrases.mList = { Say::DENY, Say::LIAR, Say::ASK_WHY, Say::WITH, Say::WORKING, Say::WITNESS };  break;
						case Say::LIAR:
						case Say::CHANGED:		phrases.mList = { Say::SORRY, Say::DENY, Say::LIAR, Say::WITH, Say::ASK_WHY };  break;
						case Say::VOUCH:
						case Say::BACK:
						case Say::SEENWORK:		phrases.mList = { Say::GRATEFUL, Say::VOUCH, Say::LIAR };  break;
						case Say::WITH:			phrases.mList = { Say::VOUCH, Say::LIAR, Say::DUNNO };  break;
						default:				phrases.mList = { Say::DENY, Say::ASK_WHY, Say::WHERE, Say::WITH, Say::LIAR, Say::SUSPECT };  break;
					}
					break;
				}
				case 1:   phrases.mTitle = "ABOUT ME";  phrases.mList = { Say::WHERE, Say::WITH, Say::ALONE, Say::WORKING, Say::PASSING, Say::SAWNOBODY, Say::SORRY };  break;
				case 2:   phrases.mTitle = "I SAW";		phrases.mList = { Say::SAW, Say::HEADING, Say::NEAR, Say::SEENWORK, Say::NOBODY, Say::TAMPER, Say::VENTED, Say::WITNESS };  break;
				case 3:   phrases.mTitle = "ACCUSE";	phrases.mList = { Say::SUSPECT, Say::LIAR, Say::CHANGED, Say::STALKS, Say::QUICK, Say::LAZY, Say::ALWAYS, Say::AGREE };  break;
				case 4:   phrases.mTitle = "DEFEND";	phrases.mList = { Say::VOUCH, Say::BACK, Say::DENY, Say::GRATEFUL };  break;
				case 5:   phrases.mTitle = "ASK";		phrases.mList = { Say::ASK, Say::ASK_WHO, Say::ASK_SEEN, Say::ASK_WHY, Say::ASK_DOING };  break;
				default:  phrases.mTitle = "VOTE";		phrases.mList = { Say::VOTEFOR, Say::SKIP };  break;
			}
			return phrases;
		}

		Say Show::getPhrase() const
		{
			const Phrases phrases = getPhrases(mGroup);
			return phrases.mList.empty() ? Say::NONE : phrases.mList[(size_t)mPhrase % phrases.mList.size()];
		}

		Line Show::getMessage() const
		{
			Line line;
			line.mSay = getPhrase();
			line.mFrom = (int8_t)mMe;
			line.mWho = (int8_t)((mStep == Step::PHRASE) ? -1 : mWho);
			line.mPlace = (int8_t)((mStep == Step::PLACE) ? mPlace : -1);
			return line;
		}

		void Show::nextStep()
		{
			const Say say = getPhrase();
			if (say == Say::NONE)
				return;
			if (mStep == Step::PHRASE && needsWho(say))
			{
				mStep = Step::WHO;
				// An answer to somebody who's just said something is about them, most of the time
				if (mGroup == 0 && mAsker >= 0)
					mWho = mAsker;
				for (int k = 0; k < mGame.getNumPlayers() && (mWho == mMe || mGame.getPlayer(mWho).mIsOut); ++k)
					mWho = (mWho + 1) % mGame.getNumPlayers();
				if (mGroup == 0 && (say == Say::LIAR || say == Say::ASK_WHY || say == Say::GRATEFUL || say == Say::VOUCH))
					sayIt();
				else
					playSound(SFX_MOVE);
			}
			else if (mStep != Step::PLACE && needsPlace(say))
			{
				mStep = Step::PLACE;
				playSound(SFX_MOVE);
			}
			else
				sayIt();
		}

		void Show::sayIt()
		{
			const Say say = getPhrase();
			if (!mGame.canSay(mMe) || mSayPause > 0.0f)
			{
				playSound(SFX_WRONG);				// Not so fast
				return;
			}
			send(Command::SAY, say, needsWho(say) ? mWho : -1, needsPlace(say) ? mPlace : -1);
			mSayPause = (mLink == Link::GUEST) ? 0.6f : 0.1f;
			mStep = Step::PHRASE;
			mPhrase = 0;
			if (mGroup == 0)
				mGroup = 1;
		}

		void Show::updateMeeting()
		{
			const uint32 pressed = hidKeysDown();
			const Player& me = mGame.getPlayer(mMe);
			const int count = mGame.getNumPlayers();
			if (me.mIsOut)
				return;
			if (mGame.getPhase() == Phase::VOTING)
			{
				if (mHasVoted || mGame.getVote(mMe) != Game::NO_VOTE)
					return;
				// Two columns, and the button for skipping below
				int cursor = mCursor;
				if (pressed & (KEY_LEFT | KEY_RIGHT))
					cursor = (cursor < count) ? (((cursor ^ 1) < count) ? (cursor ^ 1) : cursor) : cursor;
				if (pressed & KEY_UP)
					cursor = (cursor >= count) ? (count - 1) : (cursor >= 2) ? (cursor - 2) : count;
				if (pressed & KEY_DOWN)
					cursor = (cursor >= count) ? 0 : (cursor + 2 < count) ? (cursor + 2) : count;
				if (cursor != mCursor)
				{
					mCursor = cursor;
					playSound(SFX_MOVE);
				}
				if ((pressed & KEY_A) && mPhaseTime > 0.4f)
				{
					if (mCursor < count && (mGame.getPlayer(mCursor).mIsOut || mCursor == mMe))
						playSound(SFX_WRONG);
					else
					{
						send(Command::VOTE, Say::NONE, (mCursor >= count) ? Game::SKIP_VOTE : mCursor);
						mHasVoted = true;
					}
				}
				return;
			}

			// Somebody has asked something: the answers are right there, unless the player is busy with a sentence
			const Line* question = mGame.getQuestion(mMe);
			if (nullptr != question && question->mTick != mQuestionTick && mStep == Step::PHRASE)
			{
				mQuestionTick = question->mTick;
				mAsker = question->mFrom;
				mGroup = 0;
				mPhrase = 0;
				if (question->mPlace >= 0)
					mPlace = question->mPlace;
				playSound(SFX_BUBBLE);
			}
			if (nullptr == question && mGroup == 0)
			{
				mGroup = 1;
				mPhrase = 0;
				mStep = Step::PHRASE;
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
				mPlace = (mPlace + sideways + vertical * ROOMS_PER_DECK + NUM_ROOMS) % NUM_ROOMS;
				playSound(SFX_MOVE);
			}
			if ((pressed & KEY_B) && mStep != Step::PHRASE)
			{
				mStep = (mStep == Step::PLACE && needsWho(getPhrase())) ? Step::WHO : Step::PHRASE;
				playSound(SFX_BACK);
			}
			if ((pressed & KEY_A) && mPhaseTime > 0.4f)
				nextStep();
			if (pressed & KEY_START)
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
						if (mPuzzle.mActive)
							renderPuzzle(alpha);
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
				drawer.printText(global::mSonicFontB, Recti(200, box.y + 12, 0, 10), "LEAVE THE SHIP", 5, withAlpha(GOLD, alpha));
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
			for (int k = 0; k < numCharacters && place < size; ++k)
			{
				if (((group >> k) & 1) == 0)
					continue;
				const float x = 200.0f + ((float)place - (float)(size - 1) * 0.5f) * 37.0f;
				const bool isMe = (k == mCharacter);
				const bool isHuman = ((humans >> k) & 1) != 0;
				const bool runs = isHuman && mLoaded;
				mArt.drawCharacter(isBadnik(k), k % MAX_PLAYERS, runs ? Pose::WALK : Pose::STAND, mClock * 60.0f, x, 97.0f, true, isHuman ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.55f, 0.55f, 0.65f, alpha));
				for (const spynet::Person& person : mPeople)
				{
					if (person.mCharacter != k)
						continue;
					std::string name = person.mName;
					while (name.length() > 2 && global::mOxyfontTiny.getWidth(name) > 36)
						name.pop_back();
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 102, 0, 8), name, 5, withAlpha(isMe ? GREEN : BLUE, alpha));
				}
				if (isMe)
					drawArrow(drawer, roundToInt(x), 53 + roundToInt(std::sin(mClock * 6.0f) * 2.0f), 2, 5, withAlpha(GREEN, alpha));
				++place;
			}

			static const char* const ROLES[3] = { "Surprise me!", "One of the crew", "The spy" };
			static const char* const SPIES[3] = { "Could be anybody", "Only among the CPUs", "At least one of us" };
			static const char* const CASTS[NUM_CASTS] = { "Sonic and friends", "Robotnik's badniks", "Both, all mixed up" };
			static const char* const PLAYS[3] = { "Alone, with CPUs", "Open a ship", "Join a ship" };
			const bool isTogether = (mLink != Link::NONE || mPlay != PLAY_ALONE);
			const char* const LABELS[NUM_ROWS] = { "Playing", "Who's on board", "You are", "How many", isTogether ? (GROUP_SPIES[mSize] == 1 ? "The spy" : "The spies") : "Your part" };
			const std::string values[NUM_ROWS] = { (mLink != Link::NONE) ? "Together, over wireless" : PLAYS[mPlay], CASTS[mCast], getCharacterName(mCharacter),
											std::to_string(size) + ", with " + (GROUP_SPIES[mSize] == 1 ? "one spy" : "two spies"), isTogether ? SPIES[mRole] : ROLES[mRole] };
			drawBox(drawer, Recti(50, 113, 300, 86), withAlpha(GOLD, alpha), Color(0.05f, 0.07f, 0.24f, alpha * 0.92f));
			for (int k = 0; k < NUM_ROWS; ++k)
			{
				const int y = 116 + k * 16;
				const bool selected = (k == mRow);
				if (selected)
					drawer.drawRect(Recti(54, y, 292, 16), Color(0.25f, 0.35f, 0.75f, alpha * 0.8f));
				drawer.printText(global::mOxyfontRegular, Recti(64, y + 3, 100, 10), LABELS[k], 4, withAlpha(BLUE, alpha));
				drawer.printText(global::mOxyfontRegular, Recti(254, y + 3, 0, 10), values[k], 5, selected ? Color(1.0f, 1.0f, 0.5f, alpha) : canChange(k) ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.6f, 0.65f, 0.8f, alpha));
				if (selected && canChange(k))
				{
					drawArrow(drawer, 172, y + 8, 3, 4, withAlpha(GOLD, alpha));
					drawArrow(drawer, 336, y + 8, 1, 4, withAlpha(GOLD, alpha));
				}
			}
			const Record& record = getRecord();
			if (mArt.hasFailed())
				drawer.printText(global::mOxyfontSmall, Recti(200, 206, 0, 10), "The ship can't be built with this ROM", 5, withAlpha(RED, alpha));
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
			drawer.printText(global::mSonicFontB, Recti(200, 30, 0, 10), me.mIsSpy ? "YOU ARE THE SPY" : "YOU ARE ONE OF THE CREW", 5, withAlpha(color, alpha));
			std::string line;
			int spies = 0;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
				spies += mGame.getPlayer(k).mIsSpy ? 1 : 0;
			if (!me.mIsSpy)
				line = (spies == 1) ? "Do your jobs, and find the one spy among you!" : "Do your jobs, and find the two spies among you!";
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
			for (size_t k = 0; k < group.size(); ++k)
			{
				const float x = 200.0f + ((float)k - (float)(group.size() - 1) * 0.5f) * ((group.size() > 4) ? 38.0f : 90.0f);
				mArt.drawCharacter(mIsBadnik[group[k]], mGame.getPlayer(group[k]).mCharacter, Pose::STAND, mClock * 60.0f, x, 142.0f, x < 200.0f, Color(1.0f, 1.0f, 1.0f, alpha));
				if (group.size() <= 4 || group[k] == mMe)
					drawer.printText(global::mOxyfontTiny, Recti(clamp(roundToInt(x), 36, 364), 152, 0, 8), mNames[group[k]], 5, getNameColor(group[k], alpha));
			}
			if (me.mIsSpy)
				drawer.printText(global::mOxyfontSmall, Recti(200, 188, 0, 10), "Y: lock up    L: lights out    R: overheat the engine", 5, withAlpha(GOLD, alpha));
			else
				drawer.printText(global::mOxyfontSmall, Recti(200, 188, 0, 10), "Your jobs are on the map. Found a capsule? Report it with X!", 5, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 206, 0, 10), me.mIsSpy ? "Do the secret jobs on your map, but don't get seen!" : "Seen something odd? The red button in the Dining Hall!", 5, Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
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
				const int x = room % ROOMS_PER_DECK * ROOM_WIDTH - left;
				const int y = room / ROOMS_PER_DECK * DECK_HEIGHT - top;
				if (x >= 400 || x + ROOM_WIDTH <= 0 || y >= 240 || y + DECK_HEIGHT <= 0)
					continue;
				const float light = 0.22f + 0.78f * mRoomLight[room];
				mArt.drawRoom(room, x, y, alarm ? Color(light, light * 0.62f, light * 0.62f, alpha) : Color(light, light, light, alpha));
				// Now and then the monitors lose their picture for a moment
				for (int k = 0; k < NUM_STATIONS; ++k)
				{
					if (STATIONS[k].mRoom == room && std::fmod(mClock + (float)k * 1.7f, 3.1f) < 0.18f)
						mArt.drawPart(Part::STATIC, (int)(mClock * 30.0f) * 7 + k, Recti(STATIONS[k].mX - left - 8, y + FLOOR_Y - 29, 16, 16), Color(light, light, light, alpha));
				}
			}
			// The hull below
			if (SHIP_HEIGHT - top < 240)
			{
				drawer.drawRect(Recti(-left, SHIP_HEIGHT - top, SHIP_WIDTH, 5), withAlpha(0x9090b4, alpha));
				drawer.drawRect(Recti(-left, SHIP_HEIGHT - top + 5, SHIP_WIDTH, 9), withAlpha(0x484868, alpha));
			}

			// Arrows for the player's jobs
			if (!me.mIsSpy)
			{
				for (const Job& job : me.mJobs)
				{
					const Station& station = STATIONS[job.mStation];
					if (job.mDone || mRoomLight[station.mRoom] < 0.5f)
						continue;
					const int bounce = roundToInt(std::fabs(std::sin(mClock * 4.0f)) * 4.0f);
					drawArrow(drawer, station.mX - left, station.mRoom / ROOMS_PER_DECK * DECK_HEIGHT + 95 - bounce - top, 2, 6, withAlpha(GOLD, alpha));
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
					const float shown = mShown[k] * alpha;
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
							mArt.drawCharacter(mIsBadnik[k], player.mCharacter, pose, mWalked[k], x, y, player.mToRight, color);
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
					const int nameWidth = global::mOxyfontTiny.getWidth(mNames[k]);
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
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), nameY, 0, 8), mNames[k], 5, getNameColor(k, shown * (player.mIsOut ? 0.6f : 0.9f)));

					if (k != mMe && !player.mIsHuman && !player.mIsOut && !mGame.getPlayer(mMe).mIsOut)
						drawHeart(drawer, roundToInt(x) - 3, nameY + 9, mGame.getTrust(k, mMe), shown);

					// What they say
					const uint32 age = mGame.getTick() - player.mBubble.mTick;
					if (player.mBubble.mSay != Say::NONE && age < 130)
					{
						const std::string text = getLineText(player.mBubble);
						const int width = global::mOxyfontSmall.getWidth(text) + 12;
						const int boxX = clamp(roundToInt(x) - width / 2, 2, 398 - width);
						const int boxY = std::max(nameY - 22, 24);
						const float show = shown * std::min((float)(130 - age) / 12.0f, 1.0f);
						drawBox(drawer, Recti(boxX, boxY, width, 17), Color(0.1f, 0.1f, 0.3f, show), Color(1.0f, 1.0f, 1.0f, show));
						drawArrow(drawer, clamp(roundToInt(x), 8, 392), boxY + 18, 2, 4, Color(1.0f, 1.0f, 1.0f, show));
						drawer.printText(global::mOxyfontSmallNoOutline, Recti(boxX, boxY + 1, width, 15), text, 5, Color(0.08f, 0.08f, 0.3f, show));
					}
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
					text.format("ENGINE OVERHEATS! BOILER ROOM: %d", mGame.getSabotageTicks() / TICKS);
				else
					text = "NO LIGHT! THE SWITCH IS IN THE ENGINE ROOM";
				drawer.drawRect(Recti(0, 22, 400, 13), blink ? Color(0.75f, 0.1f, 0.1f, alpha * 0.85f) : Color(0.35f, 0.05f, 0.05f, alpha * 0.85f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 24, 0, 10), text, 5, Color(1.0f, 1.0f, 1.0f, alpha));
				if (mGame.getRepairPercent() > 0)
					drawer.drawRect(Recti(0, 35, 4 * mGame.getRepairPercent(), 2), withAlpha(GREEN, alpha));
			}
			else if (!mNotice.empty() && mNoticeTime < 2.5f)
				drawer.printText(global::mOxyfontRegular, Recti(200, 26, 0, 10), mNotice, 5, withAlpha(GOLD, alpha * std::min((2.5f - mNoticeTime) * 3.0f, 1.0f)));

			// What the buttons do right now
			if (mPuzzle.mActive || mGame.getPhase() != Phase::PLAYING)
				return;
			std::vector<std::pair<std::string, uint32>> hints;
			switch (mGame.getAction(mMe))
			{
				case Game::Action::REPORT:		hints.emplace_back("X: REPORT THE CAPSULE!", RED);  break;
				case Game::Action::REPAIR:		if (!me.mRepairs) hints.emplace_back("X: Repair it", GREEN);  else hints.emplace_back("Repairing...", GREEN);  break;
				case Game::Action::WORK:		hints.emplace_back(std::string((mGame.getTrick(mMe) >= 0) ? "X: SABOTAGE!  " : me.mIsSpy ? "X: Pretend:  " : "X: ") + STATIONS[mGame.getStation(mMe)].mName, (mGame.getTrick(mMe) >= 0) ? RED : GOLD);  break;
				case Game::Action::VENT:		hints.emplace_back("X: Into the vent", GOLD);  break;
				case Game::Action::LEAVE_VENT:	hints.emplace_back(std::string("< ") + getRoomName(me.getRoom()) + " >    X: Get out", GOLD);  break;
				case Game::Action::BUTTON:		hints.emplace_back("X: Call a meeting", GOLD);  break;
				default:						break;
			}
			const int victim = mGame.getVictim(mMe);
			if (victim >= 0)
				hints.emplace_back("Y: Lock up " + mNames[victim], RED);
			if (hints.empty() && me.mVent < 0 && !me.mIsOut && me.mOnGround)
			{
				for (const Shaft& shaft : SHAFTS)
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

			if (me.mIsSpy && !me.mIsOut)
			{
				const int cooldown = (me.mCooldown + TICKS - 1) / TICKS;
				drawer.printText(global::mOxyfontSmall, Recti(394, 20 + ((sabotage != Sabotage::NONE) ? 18 : 0), 0, 10), (cooldown > 0) ? String(0, "Next capsule: %d", cooldown) : String("Capsule ready!"), 6, withAlpha((cooldown > 0) ? 0xb0b0c8 : RED, alpha));
				if (sabotage == Sabotage::NONE)
				{
					const int pause = (mGame.getSabotagePause() + TICKS - 1) / TICKS;
					drawer.printText(global::mOxyfontSmall, Recti(394, 32, 0, 10), (pause > 0) ? String(0, "Sabotage: %d", pause) : String("L / R: sabotage"), 6, withAlpha((pause > 0) ? 0xb0b0c8 : RED, alpha));
				}
			}
			if (me.mIsOut)
			{
				if (mCaught >= 0.0f && mCaught < 5.0f)
				{
					drawBox(drawer, Recti(60, 60, 280, 44), withAlpha(RED, alpha), withAlpha(NAVY, alpha * 0.92f));
					drawer.printText(global::mSonicFontB, Recti(200, 68, 0, 10), "LOCKED UP", 5, withAlpha(RED, alpha));
					drawer.printText(global::mOxyfontSmall, Recti(200, 87, 0, 10), "But you go on as a Flicky, and your jobs still count!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				}
				if (hints.empty())
					drawer.printText(global::mOxyfontSmall, Recti(200, 208, 0, 10), canSpeedUp() ? "Hold R: faster        START: leave" : "START: leave", 5, Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
			}
			else if (hints.empty() && mGame.getPhaseTicks() < 14 * TICKS && mGame.getTick() < 20 * TICKS)
			{
				drawer.drawRect(Recti(0, 193, 400, 31), Color(0.0f, 0.0f, 0.05f, alpha * 0.6f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 196, 0, 10), "D-Pad   Up: Follow me!   Down: Come here!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 210, 0, 10), "Left: Look out for...!   Right: I trust you!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::renderPuzzle(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Puzzle& puzzle = mPuzzle;
			const bool wrong = (puzzle.mFlash >= 0.0f);
			const bool done = (puzzle.mDone >= 0.0f);
			const Recti box(80, 48, icons::SCREEN_WIDTH, icons::SCREEN_HEIGHT);
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			mArt.drawWindow(box.x - icons::SCREEN_X, box.y - icons::SCREEN_Y, white);
			if (done || wrong)
			{
				const Color color = withAlpha(done ? GREEN : RED, alpha);
				drawer.drawRect(Recti(box.x, box.y, box.width, 2), color);
				drawer.drawRect(Recti(box.x, box.y + box.height - 2, box.width, 2), color);
				drawer.drawRect(Recti(box.x, box.y, 2, box.height), color);
				drawer.drawRect(Recti(box.x + box.width - 2, box.y, 2, box.height), color);
			}
			const bool isTrick = mGame.getPlayer(mMe).mTampers;
			drawer.printText(global::mOxyfontRegular, Recti(200, box.y + 8, 0, 10), std::string(isTrick ? "SABOTAGE!  " : "") + STATIONS[puzzle.mStation].mName, 5, withAlpha(isTrick ? RED : GOLD, alpha));
			const auto drawRings = [&](int x, int y, int step, int count, int size)
			{
				for (int k = 0; k < count; ++k)
					mArt.drawPart(Part::RING, 0, Recti(x + k * step, y, size, size), (k < puzzle.mStep) ? white : Color(0.25f, 0.28f, 0.4f, alpha));
			};
			const char* hint = "";
			switch (puzzle.mWork)
			{
				case Work::PUMP:
				{
					// It grows with each push
					hint = "A, A, A! As fast as you can!";
					const float value = std::min(puzzle.mValue, 1.0f);
					const int size = 24 + roundToInt(value * 40.0f);
					const int squash = (puzzle.mPressed > 0.0f) ? 5 : 0;
					mArt.drawPart(Part::ICON, puzzle.mStation, Recti(152 - (size + squash) / 2, box.y + 96 - size + squash, size + squash, size - squash), white);
					for (int k = 0; k < 10; ++k)
					{
						const Recti rect(214 + k / 2, box.y + 90 - k * 7, 44 - k, 6);
						const bool isOn = (value * 10.0f > (float)k + 0.05f);
						const uint32 light = (k >= 8) ? 0x70ff80 : (k >= 5) ? 0xfcd800 : 0xfc9024;
						drawer.drawRect(rect, isOn ? withAlpha(light, alpha) : Color(0.18f, 0.2f, 0.33f, alpha));
						if (isOn)
							drawer.drawRect(Recti(rect.x, rect.y, rect.width, 2), Color(1.0f, 1.0f, 1.0f, alpha * 0.5f));
						drawer.drawRect(Recti(rect.x, rect.y + 5, rect.width, 1), Color(0.0f, 0.0f, 0.0f, alpha * 0.35f));
					}
					break;
				}
				case Work::SEQUENCE:
				{
					hint = "Press the arrows, one after another";
					for (int k = 0; k < puzzle.mLength; ++k)
					{
						const int x = 200 + (k * 2 - puzzle.mLength + 1) * 15;
						const bool isNext = (k == puzzle.mStep);
						const bool isGone = (k < puzzle.mStep);
						const int y = box.y + 60 - (isNext ? roundToInt(std::fabs(std::sin(puzzle.mTime * 6.0f)) * 3.0f) : 0);
						if (isGone)
						{
							mArt.drawPart(Part::RING, 0, Recti(x - 8, y - 8, 16, 16), white);
							continue;
						}
						mArt.drawPart(Part::BUTTON, 0, Recti(x - 13, y - 13, 26, 26), isNext ? white : Color(0.5f, 0.5f, 0.6f, alpha));
						drawArrow(drawer, x + 1, y + 1, puzzle.mOrder[k], 8, Color(0.0f, 0.0f, 0.15f, alpha));
						drawArrow(drawer, x, y, puzzle.mOrder[k], 8, isNext ? withAlpha(0xfcfc24, alpha) : Color(0.6f, 0.62f, 0.75f, alpha));
					}
					break;
				}
				case Work::TIMING:
				{
					// A ring rolls to and fro
					hint = "A when the ring is in the green part";
					const Recti bar(100, box.y + 52, 200, 14);
					drawer.drawRect(Recti(bar.x - 2, bar.y - 2, bar.width + 4, bar.height + 4), withAlpha(0xfcb400, alpha));
					const auto drawPart = [&](const Recti& rect, uint32 color)
					{
						drawer.drawRect(rect, withAlpha(color, alpha));
						drawer.drawRect(Recti(rect.x, rect.y, rect.width, 3), Color(1.0f, 1.0f, 1.0f, alpha * 0.4f));
						drawer.drawRect(Recti(rect.x, rect.y + rect.height - 4, rect.width, 4), Color(0.0f, 0.0f, 0.0f, alpha * 0.35f));
					};
					drawPart(bar, 0xb42424);
					drawPart(Recti(bar.x + roundToInt(puzzle.mTarget * 200.0f), bar.y, 34, bar.height), 0x24d824);
					const int x = bar.x + roundToInt(puzzle.mValue * 197.0f) + 1;
					drawer.drawRect(Recti(x - 1, bar.y - 4, 3, bar.height + 6), white);
					mArt.drawPart(Part::RING, 0, Recti(x - 8, bar.y - 21, 16, 16), white);
					drawRings(200 - puzzle.mLength * 10 + 2, box.y + 82, 20, puzzle.mLength, 16);
					break;
				}
				default:
				{
					const float each = 0.55f;
					const float time = puzzle.mShowing - 0.3f;
					const bool isShowing = (puzzle.mShowing < each * (float)puzzle.mLength + 0.3f);
					hint = isShowing ? "Watch closely..." : "And now you, with the D-Pad!";
					int lit = -1;
					if (isShowing && time >= 0.0f && std::fmod(time, each) < each * 0.75f)
						lit = puzzle.mOrder[std::min((int)(time / each), puzzle.mLength - 1)];
					else if (!isShowing && puzzle.mPressed > 0.0f)
						lit = puzzle.mLast;
					for (int k = 0; k < 4; ++k)
					{
						const int x = 200 + ((k == 1) ? 32 : (k == 3) ? -32 : 0);
						const int y = box.y + 66 + ((k == 0) ? -22 : (k == 2) ? 22 : 0);
						const int size = (k == lit) ? 34 : 28;
						if (k == lit)
							drawer.drawRect(Recti(x - 19, y - 1, 38, 2), Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
						mArt.drawPart(Part::SPHERE, k, Recti(x - size / 2, y - size / 2, size, size), (k == lit) ? white : Color(0.42f, 0.42f, 0.5f, alpha));
					}
					drawRings(box.x + 12, box.y + 90, 13, puzzle.mLength, 11);
					break;
				}
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 109, 0, 10), done ? "Done!" : wrong ? "Oops!" : hint, 5, done ? withAlpha(GREEN, alpha) : wrong ? withAlpha(RED, alpha) : white);
			drawer.printText(global::mOxyfontTiny, Recti(box.x + box.width - 8, box.y + 120, 0, 8), "B: stop", 6, withAlpha(BLUE, alpha * 0.8f));
			// The screen flickers when it goes on, and at a mistake
			const float flicker = (puzzle.mTime < 0.14f) ? 1.0f : (wrong && puzzle.mFlash < 0.12f) ? 0.4f : 0.0f;
			if (flicker > 0.0f)
			{
				for (int k = 0; k < 15 * 8; ++k)
					mArt.drawPart(Part::STATIC, (int)(puzzle.mTime * 60.0f) * 11 + k * 5, Recti(box.x + 2 + k % 15 * 16, box.y + 2 + k / 15 * 16, std::min(16, box.width - 4 - k % 15 * 16), 16), Color(1.0f, 1.0f, 1.0f, alpha * flicker));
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
				mArt.drawCharacter(mIsBadnik[caller], mGame.getPlayer(caller).mCharacter, Pose::HURT, mClock * 60.0f, 40.0f, 152.0f, true, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			else
			{
				drawer.printText(global::mOxyfontRegular, Recti(200, 106, 0, 10), mNames[caller] + " has pressed the button!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				mArt.drawCharacter(mIsBadnik[caller], mGame.getPlayer(caller).mCharacter, Pose::WALK, mClock * 60.0f, 40.0f, 152.0f, true, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::renderPlayerBox(int index, const Recti& rect, bool selected, float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& player = mGame.getPlayer(index);
			const std::vector<Line>& lines = mGame.getLines();
			const bool isTalking = (mGame.getPhase() == Phase::TALKING && !lines.empty() && lines.back().mFrom == index && mGame.getTick() - lines.back().mTick < 70);
			const float light = player.mIsOut ? 0.35f : 1.0f;
			drawBox(drawer, rect, selected ? withAlpha(GOLD, alpha) : isTalking ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.3f, 0.36f, 0.62f, alpha), player.mIsOut ? Color(0.05f, 0.05f, 0.09f, alpha) : selected ? Color(0.2f, 0.26f, 0.5f, alpha) : Color(0.09f, 0.12f, 0.3f, alpha));
			mArt.drawPortrait(mIsBadnik[index], player.mCharacter, Recti(rect.x + 3, rect.y + 3, 22, rect.height - 6), Color(light, light, light, alpha));
			Color color = getNameColor(index, alpha);
			color.r *= light;
			color.g *= light;
			color.b *= light;
			drawer.printText(global::mOxyfontTiny, Recti(rect.x + 26, rect.y + 5, 0, 8), mNames[index], 4, color);
			if (player.mIsOut)
				drawer.printText(global::mOxyfontTiny, Recti(rect.x + 26, rect.y + 17, 0, 8), "locked up", 4, Color(0.6f, 0.35f, 0.35f, alpha));
			else if (mGame.getPhase() == Phase::VOTING && mGame.getVote(index) != Game::NO_VOTE)
				drawer.printText(global::mOxyfontTiny, Recti(rect.x + 26, rect.y + 17, 0, 8), "voted", 4, withAlpha(GREEN, alpha));
			else if (isTalking)
				drawer.printText(global::mOxyfontTiny, Recti(rect.x + 26, rect.y + 17, 0, 8), "talks...", 4, withAlpha(GOLD, alpha));
			if (!player.mIsOut && index != mMe && !player.mIsHuman && !mGame.getPlayer(mMe).mIsOut)
				drawHeart(drawer, rect.x + rect.width - 11, rect.y + 19, mGame.getTrust(index, mMe), alpha);
		}

		void Show::renderMeeting(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isVoting = (mGame.getPhase() == Phase::VOTING);
			const Player& me = mGame.getPlayer(mMe);
			const int count = mGame.getNumPlayers();
			mArt.drawRoom(DINING_HALL, -8, 40, Color(0.3f, 0.3f, 0.4f, alpha));

			for (int k = 0; k < count; ++k)
				renderPlayerBox(k, Recti(3 + (k & 1) * 85, 20 + (k / 2) * 29, 83, 28), (isVoting && mCursor == k && !me.mIsOut) || (!isVoting && !me.mIsOut && mStep != Step::PHRASE && needsWho(getPhrase()) && mWho == k), alpha);
			const int seconds = (isVoting ? mGame.getVotingTicksLeft() : mGame.getTalkingTicksLeft()) / TICKS;
			drawer.printText(global::mOxyfontRegular, Recti(6, 6, 0, 10), isVoting ? "WHO IS THE SPY?" : "THE MEETING", 4, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(394, 6, 0, 10), std::to_string(seconds), 6, (seconds < 6) ? withAlpha(RED, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));

			const Line* question = (isVoting || me.mIsOut) ? nullptr : mGame.getQuestion(mMe);
			if (nullptr != question && std::fmod(mClock, 1.0f) < 0.75f)
				drawer.printText(global::mOxyfontSmall, Recti(240, 7, 0, 10), mNames[question->mFrom] + " is talking to you!", 5, withAlpha(RED, alpha));

			// What has been said, the newest at the bottom
			const Recti chat(175, 20, 222, 145);
			drawBox(drawer, chat, Color(0.3f, 0.36f, 0.62f, alpha), Color(0.04f, 0.05f, 0.16f, alpha * 0.92f));
			const std::vector<Line>& lines = mGame.getLines();
			const int visible = 6;
			const int first = std::max((int)lines.size() - visible, 0);
			for (int k = first; k < (int)lines.size(); ++k)
			{
				const Line& line = lines[k];
				const int y = chat.y + 2 + (k - first) * 24;
				const bool isNew = (k == (int)lines.size() - 1);
				if (isNew)
					drawer.drawRect(Recti(chat.x + 3, y, chat.width - 6, 23), Color(0.2f, 0.26f, 0.5f, alpha * 0.8f));
				mArt.drawPortrait(mIsBadnik[line.mFrom], mGame.getPlayer(line.mFrom).mCharacter, Recti(chat.x + 5, y + 1, 26, 22), Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(chat.x + 34, y + 2, 0, 8), mNames[line.mFrom], 4, getNameColor(line.mFrom, alpha * 0.85f));
				const bool strong = (line.mSay == Say::WITNESS || line.mSay == Say::FOUND || line.mSay == Say::VENTED || line.mSay == Say::TAMPER);
				const std::string text = getLineText(line);
				const bool fits = (global::mOxyfontSmall.getWidth(text) <= chat.width - 38);
				const Color textColor = strong ? withAlpha(0xffa098, alpha) : Color(1.0f, 1.0f, 1.0f, alpha);
				if (fits)
				{
					drawer.printText(global::mOxyfontSmall, Recti(chat.x + 34, y + 11, 0, 10), text, 4, textColor);
					continue;
				}
				// In small print then, and in two lines if there's no other way
				size_t split = text.length();
				while (split != std::string::npos && split > 0 && global::mOxyfontTiny.getWidth(text.substr(0, split)) > chat.width - 38)
					split = text.rfind(' ', split - 1);
				if (split == std::string::npos || split >= text.length())
					drawer.printText(global::mOxyfontTiny, Recti(chat.x + 34, y + 12, 0, 10), text, 4, textColor);
				else
				{
					drawer.printText(global::mOxyfontTiny, Recti(chat.x + 34, y + 9, 0, 10), text.substr(0, split), 4, textColor);
					drawer.printText(global::mOxyfontTiny, Recti(chat.x + 34, y + 16, 0, 10), text.substr(split + 1), 4, textColor);
				}
			}

			// What the player can say, or the vote
			const Recti box(4, 169, 392, 52);
			drawBox(drawer, box, withAlpha(me.mIsOut ? 0x606880 : GOLD, alpha), withAlpha(NAVY, alpha));
			if (me.mIsOut)
			{
				drawer.printText(global::mOxyfontRegular, Recti(200, 190, 0, 10), canSpeedUp() ? "Flickies can only listen. Hold R: faster" : "Flickies can only listen", 5, withAlpha(BLUE, alpha));
				return;
			}
			if (isVoting)
			{
				const bool hasVoted = (mHasVoted || mGame.getVote(mMe) != Game::NO_VOTE);
				const bool skips = (mCursor >= count);
				drawBox(drawer, Recti(12, 176, 120, 20), skips ? withAlpha(GOLD, alpha) : Color(0.3f, 0.36f, 0.62f, alpha), skips ? Color(0.2f, 0.26f, 0.5f, alpha) : Color(0.09f, 0.12f, 0.3f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(72, 181, 0, 10), "Skip the vote", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				const std::string choice = skips ? std::string("Nobody has to go") : (mCursor == mMe) ? std::string("That's you!") : mGame.getPlayer(mCursor).mIsOut ? std::string("Not on board anymore") : ("Throw " + mNames[mCursor] + " off the ship?");
				drawer.printText(global::mOxyfontRegular, Recti(144, 181, 0, 10), hasVoted ? std::string("Waiting for the others...") : choice, 4, hasVoted ? withAlpha(BLUE, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
				if (!hasVoted)
					drawer.printText(global::mOxyfontSmall, Recti(200, 204, 0, 10), "D-Pad: choose        A: vote", 5, withAlpha(BLUE, alpha));
				return;
			}
			if (mStep != Step::PHRASE)
			{
				// The sentence as it is so far
				const bool isWho = (mStep == Step::WHO);
				drawer.drawRect(Recti(24, 174, 352, 18), Color(0.95f, 0.96f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmallNoOutline, Recti(200, 178, 0, 10), getLineText(getMessage()), 5, Color(0.08f, 0.08f, 0.3f, alpha));
				drawArrow(drawer, 30, 183, 3, 4, Color(0.2f, 0.3f, 0.7f, alpha));
				drawArrow(drawer, 370, 183, 1, 4, Color(0.2f, 0.3f, 0.7f, alpha));
				const bool isLast = !isWho || !needsPlace(getPhrase());
				drawer.printText(global::mOxyfontRegular, Recti(200, 195, 0, 10), isWho ? ("Who?  " + mNames[mWho]) : (std::string("Where?  ") + getRoomName(mPlace)), 5, withAlpha(GOLD, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(200, 210, 0, 8), isLast ? "D-Pad: choose     A: say it     B: back" : "D-Pad: choose     A: next     B: back", 5, withAlpha(BLUE, alpha));
				return;
			}
			int x = 9;
			for (int group = 0; group < NUM_GROUPS; ++group)
			{
				const Phrases phrases = getPhrases(group);
				const bool isOpen = (group == mGroup);
				const bool isEmpty = phrases.mList.empty();
				if (isOpen)
					drawer.drawRect(Recti(x, 171, 53, 11), withAlpha(GOLD, alpha));
				drawer.printText(isOpen ? global::mOxyfontTinySimple : global::mOxyfontTiny, Recti(x, 171, 53, 11), phrases.mTitle, 5, isOpen ? Color(0.05f, 0.05f, 0.2f, alpha) : isEmpty ? Color(0.35f, 0.4f, 0.55f, alpha) : (group == 0) ? withAlpha(RED, alpha) : withAlpha(BLUE, alpha));
				x += 55;
			}
			const Phrases phrases = getPhrases(mGroup);
			const int numPhrases = (int)phrases.mList.size();
			const int first3 = clamp(mPhrase - 1, 0, std::max(numPhrases - 3, 0));
			for (int k = first3; k < std::min(first3 + 3, numPhrases); ++k)
			{
				const int y = 183 + (k - first3) * 12;
				const bool selected = (k == mPhrase);
				if (selected)
					drawer.drawRect(Recti(8, y, 384, 12), Color(0.95f, 0.96f, 1.0f, alpha));
				Line line;
				line.mSay = phrases.mList[k];
				drawer.printText(selected ? global::mOxyfontSmallNoOutline : global::mOxyfontSmall, Recti(26, y + 1, 0, 10), getLineText(line), 4, selected ? Color(0.08f, 0.08f, 0.3f, alpha) : Color(0.75f, 0.8f, 1.0f, alpha));
			}
			if (first3 > 0)
				drawArrow(drawer, 16, 187, 0, 4, withAlpha(GOLD, alpha));
			if (first3 + 3 < numPhrases)
				drawArrow(drawer, 16, 213, 2, 4, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(388, 210, 0, 8), "START: vote", 6, withAlpha(BLUE, alpha));
		}

		void Show::renderReveal(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			mArt.drawSky((int)(mClock * 160.0f), Recti(0, 0, 400, 240), Color(0.9f, 0.9f, 1.0f, alpha));
			const int thrown = mGame.getThrown();
			const int count = mGame.getNumPlayers();

			// Who has voted for whom
			drawer.drawRect(Recti(0, 0, 400, 62), Color(0.0f, 0.0f, 0.05f, alpha * 0.65f));
			int x = 10;
			for (int target = 0; target <= count; ++target)
			{
				int votes = 0;
				for (int k = 0; k < count; ++k)
					votes += (mGame.getVote(k) == ((target < count) ? target : Game::SKIP_VOTE)) ? 1 : 0;
				if (votes == 0)
					continue;
				const int width = std::max(votes * 13 + 6, 46);
				if (x + width > 396)
					break;
				drawer.printText(global::mOxyfontTiny, Recti(x, 5, 0, 8), (target < count) ? mNames[target] : std::string("skipped"), 4, (target == thrown) ? withAlpha(GOLD, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
				int slot = 0;
				for (int k = 0; k < count; ++k)
				{
					if (mGame.getVote(k) != ((target < count) ? target : Game::SKIP_VOTE))
						continue;
					if (mPhaseTime > 0.25f + (float)slot * 0.12f)
						mArt.drawPortrait(mIsBadnik[k], mGame.getPlayer(k).mCharacter, Recti(x + slot * 13, 16, 24, 24), Color(1.0f, 1.0f, 1.0f, alpha));
					++slot;
				}
				drawer.printText(global::mOxyfontTiny, Recti(x, 44, 0, 8), std::to_string(votes), 4, withAlpha(BLUE, alpha));
				x += width + 12;
			}

			const float time = mPhaseTime - 1.6f;
			if (thrown < 0)
			{
				if (time > 0.0f)
				{
					drawer.printText(global::mSonicFontB, Recti(200, 112, 0, 10), "NOBODY HAS TO GO", 5, Color(1.0f, 1.0f, 1.0f, alpha));
					drawer.printText(global::mOxyfontRegular, Recti(200, 134, 0, 10), "And the spy is still on board...", 5, withAlpha(BLUE, alpha));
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
				if (isRevealed && player.mIsSpy)
				{
					// There was somebody else inside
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
					mArt.drawCharacter(wasBadnik, player.mCharacter, wasBadnik ? Pose::STAND : Pose::HURT, mClock * 60.0f, fallX, fallY + 30.0f, false, white);
				drawer.printText(global::mOxyfontRegular, Recti(200, 178, 0, 10), mNames[thrown] + " has to leave the ship...", 5, white);
				if (isRevealed)
				{
					const char* const truth = !player.mIsSpy ? "AND WAS NOT A SPY" : "AND WAS A SPY";
					drawer.printText(global::mSonicFontB, Recti(200, 200, 0, 10), truth, 5, player.mIsSpy ? withAlpha(GREEN, alpha) : withAlpha(RED, alpha));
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
				case Ending::WORK_DONE:	 reason = "All the work is done, and the ship arrives in one piece!";  break;
				case Ending::SPIES_OUT:	 reason = "There's no spy left on board!";  break;
				case Ending::FEW_LEFT:	 reason = "There's nobody left who could stop them.";  break;
				case Ending::TRICKS:	 reason = "Everything's broken! The ship turns around, to the Death Egg...";  break;
				case Ending::ENGINE:	 reason = "The engine! Everyone out! EVERYONE OUT!";  break;
				default:				 break;
			}
			drawer.printText(global::mOxyfontSmall, Recti(200, 44, 0, 10), reason, 5, Color(1.0f, 1.0f, 1.0f, alpha));

			// Now it all comes out
			drawer.drawRect(Recti(0, 132, 400, 5), withAlpha(0xd86c24, alpha));
			drawer.drawRect(Recti(0, 137, 400, 9), withAlpha(0x6c3010, alpha));
			const int count = mGame.getNumPlayers();
			for (int k = 0; k < count; ++k)
			{
				const Player& player = mGame.getPlayer(k);
				const float x = 200.0f + ((float)k - (float)(count - 1) * 0.5f) * 38.0f;
				const float hop = (player.mIsSpy == spiesWon) ? std::fabs(std::sin(mClock * 5.0f + (float)k)) * 12.0f : 0.0f;
				const float light = (player.mIsSpy == spiesWon) ? 1.0f : 0.55f;
				mArt.drawCharacter(mIsBadnik[k], player.mCharacter, Pose::STAND, mClock * 60.0f, x, 132.0f - hop, x < 200.0f, Color(light, light, light, alpha));
				if (k < (int)mNicknames.size())
				{
					std::string name = mNicknames[k];
					while (name.length() > 2 && global::mOxyfontTiny.getWidth(name) > 37)
						name.pop_back();
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 138, 0, 8), name, 5, withAlpha((k == mMe) ? GREEN : BLUE, alpha));
				}
				if (player.mIsSpy)
				{
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 72, 0, 8), "SPY!", 5, withAlpha(RED, alpha));
					drawArrow(drawer, roundToInt(x), 82, 2, 4, withAlpha(RED, alpha));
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
