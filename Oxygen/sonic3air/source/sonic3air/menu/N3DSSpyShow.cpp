/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage on the screens (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyEmotes.h"
#include "sonic3air/menu/N3DSSpyShow.h"
#include "sonic3air/menu/N3DSSpyNames.h"
#include "sonic3air/data/N3DSZoneHuntShow.h"
#include "oxygen/platform/3ds/N3DSZoneHunt.h"
#include "sonic3air/menu/N3DSSpyMachines.h"
#include "sonic3air/menu/N3DSSpyRides.h"
#include "sonic3air/menu/N3DSSpySelect.h"
#include "sonic3air/menu/N3DSSpyRooms.h"
#include "sonic3air/menu/N3DSSpyDepths.h"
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
#include "oxygen/platform/3ds/N3DSWawaRaps.h"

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
			const uint8 MUSIC_MAPS[NUM_MAPS] = { 0x0a, 0x0b, 0x12, 0x16, 0x0d, 0x05, 0x03, 0x14, 0x01 };		// Their zone's one: Flying Battery, Ice Cap, Sandopolis, Death Egg, Launch Base, Marble Garden, Hydrocity, Lava Reef 2 for the depths, Angel Island
			const uint8 MUSIC_ALARM = 0x31;
			const uint8 MUSIC_MEETING = 0xff;		// The port's own songs
			const uint8 MUSIC_CORNERED = 0xfe;
			const uint8 MUSIC_WAWARIO = 0xfd;
			const uint8 MUSIC_SILENCE = 0xfc;		// Somebody's taking the microphone
			const uint8 MUSIC_RAPS = 0xe0;			// The first of his tracks
			const uint8 MUSIC_WON = 0x29;
			const uint8 MUSIC_LOST = 0x27;
			const uint8 SFX_MOVE = 0x5b;
			const uint8 SFX_ACCEPT = 0x63;
			const uint8 SFX_BACK = 0xad;
			const uint8 SFX_WRONG = 0xb2;
			const uint8 SFX_JUMP = 0x62;
			const uint8 SFX_SPRING = 0xb1;
			const uint8 SFX_CAPTURE = 0x5f;
			const uint8 SFX_ROLL = 0x3c;
			const uint8 SFX_GRAB = 0x4a;
			const uint8 SFX_LOAD = 0x81;
			const uint8 SFX_AIR = 0x6b;
			const uint8 SFX_SLIDE = 0x36;
			const uint8 SFX_FIRE = 0xb4;
			const uint8 SFX_VENT = 0x6f;
			const uint8 SFX_ALARM = 0x9f;
			const uint8 SFX_CALLED = 0x4b;
			const uint8 SFX_LINE = 0x5b;
			const uint8 SFX_VOTE = 0x45;
			const uint8 SFX_THROWN = 0x51;
			const uint8 SFX_DOORS = 0x8f;
			const uint8 SFX_BOOM = 0xb4;
			const uint8 SFX_SHOUT = 0x9f;
			const uint8 SFX_HEART = 0x5d;

			const int NUM_SIZES = 5;
			const int GROUP_SIZES[NUM_SIZES] = { 6, 8, 10, 15, 20 };
			const int GROUP_SPIES[NUM_SIZES] = { 1, 1, 2, 3, 4 };
			const int GROUP_SEEKERS[NUM_SIZES] = { 1, 1, 1, 2, 3 };
			const char* const THING_NAMES[hunt::NUM_KINDS] = { "crate", "barrel", "monitor", "plant", "lamp", "vase", "chest", "golden bird" };
			const int ROLE_FRIENDS = 3;			// All of the humans are spies, for playing together only

			const int NUM_GROUPS = 9;
			const int WAWARIO_GROUP = 8;			// Only while he's there
			const int CHAT_ROWS = 7;

			const char* getRoleHint(Role role)
			{
				switch (role)
				{
					case Role::NOISEMAKER:	 return "If they lock you up, everybody hears where that was!";
					case Role::ENGINEER:	 return "You can use the vents, and once, Y repairs it from anywhere";
					case Role::TRACKER:		 return "Y next to somebody: your map shows where they are";
					case Role::SCIENTIST:	 return "Y: see who's all right, from anywhere";
					case Role::GUARDIAN:	 return "Once you're a Flicky: Y next to somebody protects them";
					case Role::MEDIC:		 return "Y next to somebody: a shield for the whole round. Only one!";
					case Role::SHERIFF:		 return "Y next to a spy: arrested! But if they're innocent, YOU go";
					case Role::VETERAN:		 return "Y: on alert. Whoever tries something then is locked up";
					case Role::SWAPPER:		 return "In a vote, you can swap the votes of two of them";
					case Role::DETECTIVE:	 return "Y at a capsule, then next to somebody: was it them?";
					case Role::HUNTSMAN:	 return "Y next to somebody: if they do anything evil, arrest them!";
					case Role::VIGILANTE:	 return "In a vote, guess who's a spy. Right: they go. Wrong: YOU go";
					case Role::JESTER:		 return "You win if they throw you out. So act suspicious!";
					case Role::GLITCH:		 return "Y: lock up    SELECT: hack somebody    L: a disguise";
					case Role::MORPHLING:	 return "SELECT next to somebody, and later on you look like them";
					case Role::SWOOPER:		 return "SELECT: gone for a moment, and you can still strike";
					case Role::BOMBER:		 return "SELECT: a bomb that locks up everybody around it";
					case Role::ESCAPIST:	 return "SELECT: mark a place. Once more, and you're back there";
					case Role::HYPNOTIST:	 return "SELECT next to somebody. Later on, they mix everybody up";
					case Role::JANITOR:		 return "SELECT at a capsule, and nobody will ever find it";
					case Role::VIPER:		 return "Your capsules melt away after a while";
					case Role::ILLUSIONER:	 return "SELECT: an illusion    L: which one (chaser, alibi, runaway)";
					case Role::SHAPESHIFTER: return "SELECT: look like somebody else for a while";
					case Role::PHANTOM:		 return "SELECT: nobody can see you for a few seconds";
					default:				 return "";
				}
			}

			const char* getModifierHint(Modifier modifier)
			{
				switch (modifier)
				{
					case Modifier::BARRY:		return "L: call a meeting from anywhere, once";
					case Modifier::BAIT:		return "whoever locks you up has to report it";
					case Modifier::SHY:			return "hard to see if you stand still";
					case Modifier::SIXTH_SENSE:	return "you feel it if somebody does something to you";
					case Modifier::TIEBREAKER:	return "if it's a tie, your vote decides";
					case Modifier::GIANT:		return "big and slow";
					case Modifier::MINI:		return "small and fast";
					default:					return "";
				}
			}

			float getSize(Modifier modifier)	{ return (modifier == Modifier::GIANT) ? 1.35f : (modifier == Modifier::MINI) ? 0.7f : 1.0f; }

			enum LobbyRow { ROW_PLAY = 0, ROW_MAP, ROW_CAST, ROW_CHARACTER, ROW_SIZE, ROW_ROLE, ROW_SPECIALS, NUM_ROWS };
			enum Cast { CAST_FRIENDS = 0, CAST_BADNIKS, CAST_MIXED, NUM_CASTS };
			enum Play { PLAY_ALONE = 0, PLAY_OPEN, PLAY_JOIN };

			void playSound(uint8 sfx)  { GameMenuBase::playMenuSound(sfx); }

			void playSoundAt(uint8 sfx, float volume)
			{
				AudioReference ref;
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND, &ref);
				ref.setVolume(volume);
			}

			Color withAlpha(uint32 rgb, float alpha)
			{
				return Color((float)((rgb >> 16) & 0xff) / 255.0f, (float)((rgb >> 8) & 0xff) / 255.0f, (float)(rgb & 0xff) / 255.0f, alpha);
			}

			void drawBox(Drawer& drawer, const Recti& rect, const Color& border, const Color& inside)
			{
				// Framed like the cells on the character screen, with a bit of light on top
				look::drawFrame(drawer, rect, 2, border);
				const Recti inner(rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4);
				Color color = inside;
				if (border.a >= 1.0f && rect.width > 4 && rect.height > 4)
				{
					// The border's color also shines through the inside a bit, so nothing that's behind the box can be seen: no blending necessary
					const float a = saturate(inside.a);
					color = Color(border.r + (inside.r - border.r) * a, border.g + (inside.g - border.g) * a, border.b + (inside.b - border.b) * a);
				}
				drawer.drawRect(inner, color);
				if (rect.height >= 14)
					drawer.drawRect(Recti(inner.x, inner.y, inner.width, 1), Color(color.r + (1.0f - color.r) * 0.22f, color.g + (1.0f - color.g) * 0.22f, color.b + (1.0f - color.b) * 0.30f, color.a));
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
			const uint32 PURPLE = 0xd8a0ff;			// Nobody's side

			std::string upper(std::string text)
			{
				std::transform(text.begin(), text.end(), text.begin(), [](char ch) { return (char)toupper(ch); });
				return text;
			}
		}


		Show::Show()  {}
		Show::~Show() { stop(); }

		void Show::start(int character, bool isHunt)
		{
			mIsHunt = isHunt;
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
			if (mIsHunt)
			{
				mMap->mTitle = "HIDE AND SEEK";
				mMap->mLines = { "Seekers shut their eyes for 25 seconds while the", "others hide. They win by finding half of you!", "Found? Then you seek, too: find 2 others, and win!",
								 "X: hide behind something, or look behind it", "Y: turn into something. You can even creep around!", "L: \"You'll never find me!\" Brave, and brings XP",
								 "Seekers: do you hear a heart? They're very close!", "And now and then, everybody has to breathe:", "look at the map!" };
				return;
			}
			mMap->mTitle = "EGGSPIONAGE";
			mMap->mLines = { "A ship, a station, a pyramid... and everybody has", "work to do. But somebody among you is a SPY!", "",
							 "Circle Pad or D-Pad: walk    A: jump    X: work", "Your jobs: down here, by stylus or buttons", "Up on a red spring, Down on a trapdoor",
							 "The hearts show how much they trust you.", "Locked in a capsule? Go on as a Flicky!", "An idea by celi" };
		}

		void Show::stop()
		{
			if (!mStartsZone)			// Else it goes along into the zone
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
			if (music == MUSIC_SILENCE)
			{
				AudioOut::instance().stopSoundContext(AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_MUSIC);
				return;
			}
			if (music >= MUSIC_RAPS && music < MUSIC_RAPS + wawaraps::NUM_TRACKS)
			{
				AudioOut::instance().setMenuMusic(AudioOut::instance().prepareWawaRap(music - MUSIC_RAPS));
				return;
			}
			AudioOut::instance().setMenuMusic((music == MUSIC_MEETING) ? AudioOut::instance().prepareMeetingMusic() : (music == MUSIC_CORNERED) ? AudioOut::instance().prepareCorneredMusic() : (music == MUSIC_WAWARIO) ? AudioOut::instance().prepareWawarioMusic() : music);
		}

		bool Show::isZoneRound() const	{ return (mIsHunt && mMapChoice > OPEN_MAPS); }
		int Show::getGroupSize() const	{ return isZoneRound() ? zonehuntshow::getGroupSize(mSize) : GROUP_SIZES[mSize]; }
		int Show::getZoneChoice() const	{ return isZoneRound() ? zonehuntshow::getChoiceZone(mMapChoice - OPEN_MAPS - 1) : zonehuntshow::ANYWHERE; }

		void Show::startLoading()
		{
			if (mLink != Link::NONE)
			{
				spynet::LockedSession session;
				mIsHunt = ((session->getRoundSettings().mSpecials & 4) != 0);
				mMapChoice = session->getRoundSettings().mMap;
			}
			if (isZoneRound())
			{
				mStartsZone = true;			// The menu does the rest, and the session goes along
				if (mLink != Link::NONE)
					zonehuntshow::prepareTogether(OPEN_MAPS + 1);
				return;
			}
			// Now it's certain where they're going
			mSeed = (uint32)svcGetSystemTick();
			int size = mSize;
			if (mLink != Link::NONE)
			{
				spynet::LockedSession session;
				mSeed = session->getSeed();
				size = std::min((int)session->getRoundSettings().mSize, NUM_SIZES - 1);
				mMapChoice = std::min((int)session->getRoundSettings().mMap, OPEN_MAPS);
			}
			// A surprise fits the number of players: nobody gets lost, and nobody's crowded
			const int firstMap = (GROUP_SIZES[size] >= 15) ? FIRST_BIG_MAP : 0;
			const int numMaps = ((GROUP_SIZES[size] >= 10) ? OPEN_MAPS : HUGE_MAP) - firstMap;
			mArt.setMap((mMapChoice < OPEN_MAPS) ? mMapChoice : (firstMap + (int)(((mSeed * 2654435761u) >> 13) % numMaps)));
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
			emotes::forget();
			mArt.clearCostumes();
			mLooks = guests::cast({ mLook }, getKnownGuests(), mSeed);
			std::vector<int> roundHats = { getOwnHat() };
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
				mSpecials = ((settings.mSpecials & 1) != 0);
				setup.mIsVisitDue = ((settings.mSpecials & 2) != 0);
				setup.mFirstRap = settings.mSpecials >> 3;
				mIsHunt = ((settings.mSpecials & 4) != 0);
				mLooks = session->getRoundLooks();
				setup.mSeed = session->getSeed();
				setup.mHumans = (int)people.size();
				roundHats.clear();
				for (size_t k = 0; k < people.size(); ++k)
				{
					roundHats.push_back(people[k].mHat % hats::NUM_HATS);
					((k == 0) ? setup.mCharacter : setup.mOthers[k]) = people[k].mCharacter;
					mNicknames.push_back(people[k].mName);
				}
			}
			setup.mPlayers = GROUP_SIZES[mSize];
			setup.mSpies = getNumSpies(setup.mHumans);
			setup.mRole = mRole;
			setup.mHasRoles = mSpecials && !mIsHunt;
			setup.mIsHunt = mIsHunt;
			setup.mChoosesStart = true;
			if (mLink == Link::NONE)
			{
				setup.mIsVisitDue = isVisitDue();
				setup.mFirstRap = getNextRap(mSeed >> 5);
			}
			setup.mWanted = (mLink == Link::NONE && setup.mHasRoles) ? mWanted : Role::NONE;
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
			mPuffs.clear();
			mBeatTime = 0.0f;
			mBeats = 0;
			mBeatVolume = 0.0f;
			mMetWawario = false;
			mStage.stop();
			mReturnStep = 0;
			mHolesMade = 0;
			mArt.repairHoles();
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
			// Now and then, somebody sits down with them who just wanted to see how it turned out
			mSpark = -1;
			const uint32 draw = (setup.mSeed ^ 0x5eed5eedu) * 2654435761u;
			for (int step = 0; step < mGame.getNumPlayers() && (draw >> 8) % 14 == 0 && mSpark < 0; ++step)
			{
				const int k = (int)((draw >> 16) + step) % mGame.getNumPlayers();
				if (k >= setup.mHumans && (size_t)k < mLooks.size() && !mIsBadnik[k] && mLooks[k].mDye != 0 && mArt.getCostume(mLooks[k]) >= 0)
					mSpark = k;
			}
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				// Some of them come from a mod
				const guests::Look look = ((size_t)k < mLooks.size() && !mIsBadnik[k]) ? mLooks[k] : guests::Look();
				const int costume = mArt.getCostume(look);
				mFigure[k] = (costume >= 0) ? costume : mGame.getPlayer(k).mCharacter;
				mArt.setHat(mIsBadnik[k], mFigure[k], ((size_t)k < roundHats.size()) ? roundHats[k] : (k == mSpark) ? hats::SPARK : hats::getForCpu(setup.mSeed, k));
				mNames[k] = (costume >= 0) ? guests::getName(look, getGuestName(look.mGuest)) : Art::getName(mIsBadnik[k], mFigure[k]);
				if (k == mSpark)
					mNames[k] = "CLAUDE";
				mArt.getFace(mIsBadnik[k], mFigure[k], mMap->mFaces[k]);
				mShown[k] = 0.0f;
				mWalked[k] = 0.0f;
			}
			{
				// Nobody meets the same colleagues every time. Whoever is the only one of their kind keeps their name, and so do all players
				std::vector<std::string> names(mNames, mNames + mGame.getNumPlayers());
				std::vector<bool> canChange(names.size(), false);
				for (int k = setup.mHumans; k < (int)names.size(); ++k)
				{
					const bool isGuest = ((size_t)k < mLooks.size() && mFigure[k] != mGame.getPlayer(k).mCharacter);
					canChange[k] = (k != mSpark && !mIsBadnik[k] && names[k] != "FREDERICK" && (isGuest ? (mLooks[k].mDye != 0) : (mFigure[k] > 3)));
				}
				drawNames(setup.mSeed, canChange, names);
				std::copy(names.begin(), names.end(), mNames);
			}
			for (float& light : mRoomLight)
				light = 0.0f;
			mCamera = Vec2f(mGame.getPlayer(mMe).mX - 200.0f, (float)DECK_HEIGHT - 26.0f - (float)getLift(mGame.getPlayer(mMe).mX));
			mStepTime = 0.0f;
			mPending = Input();
			mMap->mJob.stop();
			mDarkness = 0.0f;
			mShake = 0.0f;
			mCaught = -1.0f;
			mHasCatch = false;
			for (Climb& climb : mClimbs)
				climb.mTime = -1.0f;
			mCover = 0.0f;
			mShout = 0.0f;
			mShoutWho = -1;
			mLastCornered = -1;
			mCorneredTicks = 0;
			mLaunchWho = -1;
			mNotice.clear();
			mVisitTime = 99.0f;
			mCorrectVotes = 0;
			mLastPhase = Phase::PLAYING;
			mMap->mGame = &mGame;
			mMap->mNames = mNames;
			mMap->mTrail.clear();
			mMap->mCanTalk = false;
			mMap->mWho = mMap->mPlace = -1;
			mMap->mTitle = getMapTitle();
			mMap->mOtherLabel.clear();
			mMap->mMode = Board::Mode::MAP;
			setState(State::ROLE);
			playMusic(MUSIC_MAPS[mArt.getMapIndex()]);
			playSound((mGame.isHunter(mMe) || mGame.getPlayer(mMe).mSeeks) ? SFX_ALARM : SFX_ACCEPT);
		}

		std::string Show::getMapTitle() const
		{
			// Short, if there's a button next to it
			if (mGame.isHunt())
				return mGame.getPlayer(mMe).mSeeks ? "FIND THEM ALL" : "HIDE!";
			if (mGame.getPlayer(mMe).mIsSpy)
				return (mGame.getPlayer(mMe).mRole == Role::ILLUSIONER) ? "YOUR JOBS" : "YOUR SECRET JOBS";
			return (mGame.getPlayer(mMe).mModifier == Modifier::BARRY || mGame.getPlayer(mMe).mRole == Role::GLITCH) ? std::string("YOUR JOBS") : ("THE " + upper(getMap().mPlace) + "  -  AND YOUR JOBS");
		}

		bool Show::isMeeting() const
		{
			const Phase phase = mGame.getPhase();
			return phase == Phase::TALKING || phase == Phase::VOTING;
		}

		std::string Show::getLineText(const Line& line) const
		{
			std::string text = getText(line, mNames);
			if (mSpark >= 0 && line.mFrom == mSpark && line.mSay != Say::NONE && text.length() <= 34)
			{
				static const char* const MANNERS[8] = { "  I double-checked!", "", "  ...I think?", "", "  Sorry!", "  I made a list.", "", "  Happy to help!" };
				text += MANNERS[(line.mTick / 7 + line.mVariant) % 8];
			}
			return text;
		}

		Color Show::getNameColor(int player, float alpha) const
		{
			// Spies know each other
			if (player == mMe)
				return withAlpha(GREEN, alpha);
			const bool known = mGame.getPlayer(mMe).mIsSpy && mGame.getPlayer(player).mIsSpy;
			if (mGame.isHunt())
				return withAlpha(mGame.getPlayer(player).mSeeks ? RED : mGame.getPlayer(player).mIsHuman ? BLUE : 0xffffff, alpha);
			return withAlpha(known ? RED : mGame.getPlayer(player).mIsHuman ? BLUE : 0xffffff, alpha);		// Friends on other consoles, too
		}


		bool Show::update(float timeElapsed)
		{
			timeElapsed = std::min(timeElapsed, 0.1f);
			mClock += timeElapsed;
			updateGuests();
			if (mState == State::LOBBY && mMapChoice < OPEN_MAPS && mMapChoice != mArt.getMapIndex() && mClock > mMapChosenAt + 0.5f)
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
			const bool opensMixtape = (mState == State::LOBBY && !mShowsMixtape && getRecord().mRaps != 0);		// With SELECT, which usually means "back", too
			const bool back = ((keys.Back.justPressed() && !opensMixtape) || keys.B.justPressed());
			updateLink(timeElapsed);
			if (mStartsZone)
				return false;
			if (mSelection.isOpen() && mState != State::LOBBY)
				closeSelection();				// The captain has started, or is gone
			if (mWardrobe.isOpen() && mState != State::LOBBY)
				mWardrobe.close();
			if (mShowsMixtape && mState != State::LOBBY)
			{
				mShowsMixtape = false;
				mStage.stop();
				playMusic(MUSIC_LOBBY);
			}
			if (mLeaving)
			{
				// It takes a choice, not just the same button once more
				const bool wants = (hidKeysDown() & (KEY_LEFT | KEY_RIGHT)) ? ((hidKeysDown() & KEY_LEFT) == 0) : mWantsToLeave;
				if (wants != mWantsToLeave)
				{
					mWantsToLeave = wants;
					playSound(SFX_MOVE);
				}
				if (keys.A.justPressed() && mWantsToLeave)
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
				else if (back || accept)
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
					if (mSelection.isOpen())
					{
						updateSelection(accept, back, timeElapsed);
						break;
					}
					if (mShowsMixtape)
					{
						updateMixtape(back, timeElapsed);
						break;
					}
					if (mWardrobe.isOpen())
					{
						updateWardrobe(accept, back, timeElapsed);
						break;
					}
					if (back)
					{
						playSound(SFX_BACK);
						if (mLink == Link::NONE)
							return false;
						closeShip();
						break;
					}
					updateLobby(accept);
					if (mStartsZone)
						return false;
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
						mWantsToLeave = false;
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
						mWanted = Role::NONE;
						break;
					case ROW_MAP:
					{
						// Hide and Seek also goes to the real zones
						const int total = OPEN_MAPS + 1 + (mIsHunt ? zonehuntshow::getNumChoices() : 0);
						do
						{
							mMapChoice = (mMapChoice + change + total) % total;
						}
						while (mMapChoice > OPEN_MAPS && !zonehuntshow::isChoiceOpen(mMapChoice - OPEN_MAPS - 1));
						mMapChosenAt = mClock;
						fitZone();
					}
						break;
					case ROW_CAST:
						mCast = (mCast + change + NUM_CASTS) % NUM_CASTS;
						mCharacter %= getNumCharacters();
						if (mCast == CAST_BADNIKS)
							chooseLook(guests::Look());
						break;
					case ROW_SIZE:
						mSize = (mSize + change + getNumSizes()) % getNumSizes();
						if (mSize == 0 && isTogether() && mRole == ROLE_FRIENDS)
							mSize = (change > 0) ? 1 : (getNumSizes() - 1);			// Two spies are too many for six
						break;
					case ROW_ROLE:
					{
						if (!isTogether() && mSpecials && !mIsHunt)
						{
							// After the three sides, everything one can be
							const int all = 2 + (int)Role::_NUM;
							const int choice = (((mWanted != Role::NONE) ? (2 + (int)mWanted) : std::min(mRole, 2)) + change + all) % all;
							mWanted = (choice > 2) ? (Role)(choice - 2) : Role::NONE;
							mRole = (choice > 2) ? 0 : choice;
							break;
						}
						const int roles = isTogether() ? 4 : 3;
						mRole = (std::min(mRole, roles - 1) + change + roles) % roles;
						if (mRole == ROLE_FRIENDS)
							mSize = std::max(mSize, 1);
						break;
					}
					case ROW_SPECIALS:
					{
						// Everybody has something special, nobody has, or it's another game altogether
						const int kind = ((mIsHunt ? 2 : mSpecials ? 0 : 1) + change + 3) % 3;
						mIsHunt = (kind == 2);
						if (!mIsHunt)
						{
							mSpecials = (kind == 0);
							mMapChoice = std::min(mMapChoice, OPEN_MAPS);
						}
						mWanted = Role::NONE;
						showIntro();
						break;
					}
						break;
					default:
						changeCharacter(change);
						break;
				}
			}
			if (((hidKeysDown() & KEY_X) || (accept && mRow == ROW_CHARACTER)) && mTime > 0.3f)
			{
				playSound(SFX_ACCEPT);
				openSelection();
				return;
			}
			if ((hidKeysDown() & KEY_SELECT) && mTime > 0.3f && mLoaded && getRecord().mRaps != 0)
			{
				openMixtape();
				return;
			}
			if ((hidKeysDown() & KEY_Y) && mTime > 0.3f && mLoaded)
			{
				playSound(SFX_ACCEPT);
				openWardrobe();
				return;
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
							if (isZoneRound())
							{
								spynet::Settings settings = session->getSettings();
								settings.mSpot = zonehuntshow::chooseSpot(mMapChoice - OPEN_MAPS - 1);
								session->setSettings(settings);
							}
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

		void Show::openSelection()
		{
			// Another mix each time, of everybody there is: the crew, the guests, and all the colors the guests can have
			uint32 state = (uint32)svcGetSystemTick() | 1;
			const auto random = [&](int count)
			{
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (int)((state >> 4) % (uint32)count);
			};
			const auto shuffle = [&](std::vector<Selection::Entry>& list)
			{
				for (int k = (int)list.size() - 1; k > 0; --k)
					std::swap(list[k], list[random(k + 1)]);
			};
			const auto isMe = [&](const Selection::Entry& entry)
			{
				return (mLook.mGuest != 0) ? (entry.mLook == mLook) : (entry.mLook.mGuest == 0 && entry.mCharacter == mCharacter);
			};

			std::vector<Selection::Entry> crew;
			const int numCharacters = getNumCharacters();
			for (int k = 0; k < numCharacters; ++k)
			{
				Selection::Entry entry;
				entry.mCharacter = k;
				entry.mIsBadnik = isBadnik(k);
				entry.mName = getCharacterName(k);
				entry.mText = Art::getKind(entry.mIsBadnik, k % MAX_PLAYERS);
				crew.push_back(entry);
			}
			std::vector<uint32_t> guestIds;
			if (mCast != CAST_BADNIKS)
				guestIds = (mLink == Link::NONE) ? getKnownGuests() : std::vector<uint32_t>(spynet::LockedSession()->getCommonGuests());
			std::vector<Selection::Entry> others;
			for (const guests::Info& info : mGuests)
			{
				if (std::find(guestIds.begin(), guestIds.end(), info.mId) == guestIds.end())
					continue;
				for (int dye = 0; dye < guests::NUM_DYES; ++dye)
				{
					Selection::Entry entry;
					entry.mCharacter = 0;
					entry.mLook = guests::Look(info.mId, (uint8_t)dye);
					entry.mName = guests::getName(entry.mLook, info.mName);
					entry.mText = "A guest on board";
					entry.mOriginal = (dye == 0) ? std::string() : info.mName;
					entry.mAuthor = info.mAuthor;
					others.push_back(entry);
				}
			}
			shuffle(crew);
			shuffle(others);

			// The player's own choice is always there. Of the guests, there are about as many as of the crew, and nobody more than three times
			const size_t count = Selection::NUM_CELLS - 1;
			std::vector<Selection::Entry> mix;
			for (const std::vector<Selection::Entry>* list : { &crew, &others })
			{
				for (const Selection::Entry& entry : *list)
				{
					if (isMe(entry))
						mix.push_back(entry);
				}
			}
			std::map<uint32, int> numbers;
			const auto addOthers = [&](size_t upTo, int most)
			{
				for (const Selection::Entry& entry : others)
				{
					if (mix.size() < upTo && !isMe(entry) && numbers[entry.mLook.mGuest] < most)
					{
						mix.push_back(entry);
						++numbers[entry.mLook.mGuest];
					}
				}
				others.erase(std::remove_if(others.begin(), others.end(), [&](const Selection::Entry& entry)
				{
					for (const Selection::Entry& other : mix)
					{
						if (other.mLook == entry.mLook)
							return true;
					}
					return false;
				}), others.end());
			};
			addOthers(std::min<size_t>(count / 2 + 1, 1 + guestIds.size() * 2), 1);
			addOthers(std::min<size_t>(count / 2 + 1, 1 + guestIds.size() * 2), 2);
			for (const Selection::Entry& entry : crew)
			{
				if (mix.size() < count && !isMe(entry))
					mix.push_back(entry);
			}
			addOthers(count, 3);
			shuffle(mix);
			int cursor = 0;
			for (size_t k = 0; k < mix.size(); ++k)
			{
				if (isMe(mix[k]))
					cursor = (int)k;
			}
			mArt.clearCostumes();				// Those of the last mix
			mSelection.open(mArt, *mMap, mix, cursor);
			mSelectionCast = mCast;
		}

		void Show::closeSelection()
		{
			mSelection.close();
			mArt.clearCostumes();
			showIntro();
		}

		void Show::openWardrobe()
		{
			const int costume = mArt.getCostume(mLook);
			mWardrobe.open(mArt, *mMap, costume < 0 && isBadnik(mCharacter), (costume >= 0) ? costume : (mCharacter % MAX_PLAYERS));
		}

		void Show::updateWardrobe(bool accept, bool back, float timeElapsed)
		{
			mWardrobe.update(timeElapsed);
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const Board::Pick pick = mMap->takePick();
			if (back || pick.mKind == Board::Pick::BACK)
			{
				playSound(SFX_BACK);
				mWardrobe.close();
				showIntro();
				return;
			}
			const int moveX = keys.Right.justPressedOrRepeat() ? 1 : keys.Left.justPressedOrRepeat() ? -1 : 0;
			const int moveY = keys.Down.justPressedOrRepeat() ? 1 : keys.Up.justPressedOrRepeat() ? -1 : 0;
			if (moveX != 0 || moveY != 0)
			{
				playSound(SFX_MOVE);
				mWardrobe.move(moveX, moveY);
			}
			if (pick.mKind == Board::Pick::WHO)
			{
				if (pick.mIndex == mWardrobe.getCursor())
					accept = true;
				else
				{
					playSound(SFX_MOVE);
					mWardrobe.moveTo(pick.mIndex);
				}
			}
			if ((hidKeysDown() & KEY_Y) || pick.mKind == Board::Pick::MIX)
			{
				mWardrobe.moveTo(0);
				accept = true;
			}
			if (accept)
				playSound(mWardrobe.choose() ? SFX_ACCEPT : SFX_WRONG);
		}

		void Show::updateSelection(bool accept, bool back, float timeElapsed)
		{
			if (mSelectionCast != mCast)
				openSelection();				// The captain wants others on board
			mSelection.update(timeElapsed, mLoaded);
			if (mSelection.isChosen())
			{
				if (mSelection.isDone())
				{
					closeSelection();
					if (mRow == ROW_CHARACTER && mLink != Link::GUEST)
						mRow = ROW_PLAY;		// So that they can go right away
				}
				return;
			}

			// Friends are somebody else
			std::vector<Selection::Entry>& entries = mSelection.getEntries();
			if (mLink != Link::NONE)
			{
				for (Selection::Entry& entry : entries)
				{
					entry.mTakenBy.clear();
					for (const spynet::Person& person : mPeople)
					{
						if (person.mId != journal::getSwapId() && entry.mCharacter >= 0 && ((entry.mLook.mGuest != 0) ? (person.mLook == entry.mLook) : (person.mCharacter == entry.mCharacter)))
							entry.mTakenBy = person.mName;
					}
				}
			}

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const Board::Pick pick = mMap->takePick();
			if (back || pick.mKind == Board::Pick::BACK)
			{
				playSound(SFX_BACK);
				closeSelection();
				return;
			}
			if ((hidKeysDown() & KEY_Y) || pick.mKind == Board::Pick::MIX)
			{
				playSound(SFX_SPRING);
				openSelection();
				return;
			}
			const int moveX = keys.Right.justPressedOrRepeat() ? 1 : keys.Left.justPressedOrRepeat() ? -1 : 0;
			const int moveY = keys.Down.justPressedOrRepeat() ? 1 : keys.Up.justPressedOrRepeat() ? -1 : 0;
			if (moveX != 0 || moveY != 0)
			{
				playSound(SFX_MOVE);
				mSelection.move(moveX, moveY);
			}
			if (pick.mKind == Board::Pick::WHO)
			{
				// The first tap shows them, the second one is a yes
				if (pick.mIndex == mSelection.getCursor())
					accept = true;
				else
				{
					playSound(SFX_MOVE);
					mSelection.moveTo(pick.mIndex);
				}
			}
			if (!accept)
				return;

			int cell = mSelection.getCursor();
			const bool isSurprise = mSelection.isSurprise(cell);
			if (isSurprise)
			{
				const int first = (int)(svcGetSystemTick() >> 6 & 0xffff);
				for (int k = 0; k < Selection::NUM_CELLS && mSelection.isSurprise(cell); ++k)
				{
					const int other = (first + k) % Selection::NUM_CELLS;
					if (!mSelection.isSurprise(other) && entries[other].mTakenBy.empty())
						cell = other;
				}
			}
			const Selection::Entry entry = entries[cell];
			bool isFree = (entry.mCharacter >= 0);
			if (isFree && mLink != Link::NONE)
			{
				spynet::LockedSession session;
				isFree = (entry.mLook.mGuest != 0) ? !session->isTaken(entry.mLook) : !session->isTaken((uint8_t)entry.mCharacter);
			}
			if (!isFree)
			{
				playSound(SFX_WRONG);
				return;
			}
			if (entry.mLook.mGuest == 0)
			{
				mCharacter = entry.mCharacter;
				if (mLink != Link::NONE)
					spynet::LockedSession()->setCharacter((uint8_t)mCharacter);
			}
			chooseLook(entry.mLook);
			mSelection.moveTo(cell);
			mSelection.choose(isSurprise ? 0.8f : 0.25f);
			playSound(SFX_ACCEPT);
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
			if (look.mDye == 0)
				return original;
			const std::string name = guests::getName(look, original);
			const std::string text = name + ", the " + guests::getColor(look) + " " + original;
			return (text.length() <= 23) ? text : (name + " (" + original + ")");		// Not too long for its place
		}

		int Show::getNumCharacters() const						{ return (mCast == CAST_MIXED) ? (2 * MAX_PLAYERS) : MAX_PLAYERS; }
		bool Show::isBadnik(int character) const				{ return mCast == CAST_BADNIKS || (mCast == CAST_MIXED && character >= MAX_PLAYERS); }
		const std::string& Show::getCharacterName(int character) const	{ return Art::getName(isBadnik(character), character % MAX_PLAYERS); }

		bool Show::isTogether() const	{ return (mLink != Link::NONE || mPlay != PLAY_ALONE); }

		int Show::getNumSizes() const	{ return isZoneRound() ? 4 : NUM_SIZES; }

		void Show::fitZone()
		{
			if (!isZoneRound())
				return;
			// There, it's always the crew
			mCast = 0;
			mSize = std::min(mSize, getNumSizes() - 1);
			mCharacter %= getNumCharacters();
			if (mLook.mGuest != 0)
				chooseLook(guests::Look());
		}

		int Show::getNumSpies(int humans) const
		{
			if (isZoneRound())
			{
				const int seekers = zonehunt::getNumSeekers(getGroupSize());
				return (isTogether() && mRole == ROLE_FRIENDS) ? std::max(seekers, std::min(humans, getGroupSize() / 2)) : seekers;
			}
			const int spies = mIsHunt ? GROUP_SEEKERS[mSize] : GROUP_SPIES[mSize];
			return (isTogether() && mRole == ROLE_FRIENDS) ? std::max(spies, std::min(humans, (GROUP_SIZES[mSize] - 1) / 3)) : spies;
		}

		bool Show::canChange(int row) const
		{
			if (row == ROW_CHARACTER)
				return true;
			if (row == ROW_CAST && isZoneRound())
				return false;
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
					tellAboutGuests();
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
				for (const spynet::Person& person : mPeople)
				{
					const uint8_t level = (uint8_t)hats::getLevel(getRecord().mXp);
					if (person.mId == journal::getSwapId() && (person.mHat != getOwnHat() || person.mLevel != level))
						session->setHat((uint8_t)getOwnHat(), level);
				}
				if (mLink == Link::HOST)
				{
					spynet::Settings settings;
					settings.mCast = (uint8_t)mCast;
					settings.mSize = (uint8_t)mSize;
					settings.mRole = (uint8_t)mRole;
					settings.mSpecials = (mSpecials ? 1 : 0) | (isVisitDue() ? 2 : 0) | (mIsHunt ? 4 : 0) | (getNextRap(getRecord().mPlayed * 7919u) << 3);		// If the host has waited long enough for Wawario, he comes to everybody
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
						mSpecials = ((session->getSettings().mSpecials & 1) != 0);
						if (mIsHunt != ((session->getSettings().mSpecials & 4) != 0))
						{
							mIsHunt = !mIsHunt;
							showIntro();
						}
						mMapChoice = mIsHunt ? (int)session->getSettings().mMap : std::min((int)session->getSettings().mMap, OPEN_MAPS);
						if (isZoneRound() && mLook.mGuest != 0)
							mLook = guests::Look();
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
					mMap->mLines.push_back("   " + mPeople[k].mName + ((k == 0) ? " (captain)" : "") + ":  " + getLookName(mPeople[k].mCharacter, mPeople[k].mLook) + ", level " + std::to_string(mPeople[k].mLevel));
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
			mVisitTime += timeElapsed;
			mLaunchTime += timeElapsed;
			mShake = std::max(mShake - timeElapsed, 0.0f);
			mNotYet = std::max(mNotYet - timeElapsed, 0.0f);
			if (mCaught >= 0.0f)
			{
				const float before = mCaught;
				mCaught += timeElapsed;
				if (isCatching() && mGame.getPhase() == Phase::PLAYING && before < CATCH_SLAM && mCaught >= CATCH_SLAM)
					playSound(SFX_CAPTURE);
			}
			for (Climb& climb : mClimbs)
			{
				if (climb.mTime >= 0.0f)
					climb.mTime += timeElapsed;
				if (climb.mTime >= CLIMB_TIME || mGame.getPhase() != Phase::PLAYING)
					climb.mTime = -1.0f;
			}

			if (mGame.getPhase() == Phase::PLAYING)
			{
				if (mMap->mJob.isActive())
				{
					updateJob(timeElapsed);
				}
				else
				{
					mPending.mJump |= (pressed & (KEY_A | KEY_B)) != 0;
					if (mGame.isHunt())
					{
						mPending.mUse |= (pressed & (me.mSeeks ? (KEY_X | KEY_Y) : KEY_X)) != 0;
						mPending.mSpecial |= !me.mSeeks && (pressed & KEY_Y) != 0;
						mPending.mOther |= !me.mSeeks && (pressed & (KEY_L | KEY_R | KEY_SELECT)) != 0;
					}
					else
					{
					mPending.mUse |= (pressed & KEY_X) != 0;
					mPending.mCapture |= (pressed & KEY_Y) != 0;
					mPending.mSpecial |= (pressed & (me.mIsOut ? KEY_Y : mGame.isHunter(mMe) ? KEY_SELECT : (KEY_SELECT | KEY_Y))) != 0;
					mPending.mOther |= (!me.mIsSpy || me.mRole == Role::ILLUSIONER) && (pressed & KEY_L) != 0;
					if (me.mIsSpy && (pressed & KEY_L) && (me.mRole != Role::ILLUSIONER || me.mIsOut))
						mPending.mSabotage = Sabotage::LIGHTS;
					else if (me.mIsSpy && (pressed & KEY_R))
						mPending.mSabotage = Sabotage::ENGINE;
					}

					// And the buttons down there
					mMap->mOtherLabel = mGame.isHunt() ? (me.mSeeks ? "" : "TEASE THEM!") : (!me.mIsOut && me.mRole == Role::ILLUSIONER) ? "NEXT TRICK" : (me.mIsOut || me.mIsSpy) ? "" : (me.mRole == Role::GLITCH) ? "DISGUISE" : (me.mModifier == Modifier::BARRY && me.mCalls > 0) ? "MEETING!" : "";
					mMap->mRole.clear();
					if (mGame.isHunt())
					{
						mMap->mRole.emplace_back(me.mSeeks ? "SEEKER" : "HIDER");
						mMap->mRole.emplace_back(me.mSeeks ? "X in front of something: is somebody there? Listen closely, and look at the map when they make a noise. Whoever runs around only has to be touched!" : "X: hide behind something. Y: turn into something, and stand where it fits in. L: tease them, for more XP. Whoever gets found seeks, too!");
					}
					else if (me.mRole != Role::NONE)
					{
						mMap->mRole.emplace_back(upper(getRoleName(me.mRole)));
						mMap->mRole.emplace_back(getRoleHint(me.mRole));
					}
					else if (me.mIsSpy)
					{
						mMap->mRole.emplace_back("SPY");
						mMap->mRole.emplace_back("Y next to somebody: lock them up. Don't get seen! The vents and the sabotages are yours, too");
					}
					else
					{
						mMap->mRole.emplace_back("CREW");
						mMap->mRole.emplace_back("Do your jobs, keep your eyes open, and find out who the spies are!");
					}
					if (me.mModifier != Modifier::NONE)
					{
						mMap->mRole.emplace_back(upper(getModifierName(me.mModifier)));
						mMap->mRole.emplace_back((me.mModifier == Modifier::LOVER && me.mLover >= 0) ? ("You're in love with " + mNames[me.mLover] + ". Stay together until the end!") : std::string(getModifierHint(me.mModifier)));
						mMap->mRole.back()[0] = (char)std::toupper(mMap->mRole.back()[0]);
					}
					const Board::Pick pick = mLeaving ? Board::Pick() : mMap->takePick();
					if (me.mIsOut && !mGame.isHunt())
						updateEmotes(pick);
					switch (pick.mKind)
					{
						case Board::Pick::SABOTAGE:	mPending.mSabotage = (Sabotage)pick.mIndex;  break;
						case Board::Pick::DOOR:		mPending.mSabotage = Sabotage::DOORS;  mPending.mRoom = (int8_t)pick.mIndex;  break;
						case Board::Pick::OTHER:
							if (mGame.canUseOther(mMe))
								mPending.mOther = true;
							else
								playSound(SFX_WRONG);
							break;
						case Board::Pick::SWITCH:	if (!me.mIsOut || mGame.isHunt()) playSound(SFX_MOVE);  break;
						case Board::Pick::WRONG:	playSound(SFX_WRONG);  break;
						default:					break;
					}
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
				for (const Illusion& illusion : mGame.getIllusions())
					mTrickWalked[illusion.mBy] += (illusion.mBody.mSpeedX == 0.0f) ? 1.0f : (0.4f + std::fabs(illusion.mBody.mSpeedX) * 0.35f);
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
					mNonsenseLines = 0;
					mThinkPause = 0.0f;
					mGroup = 0;			// Their ideas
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
					mMap->mTitle = getMapTitle();
					mMap->mTrail.clear();
					mCamera = Vec2f(me.mX - 200.0f, me.mY - 160.0f - (float)getLift(me.mX));
				}
			}
			if (mGame.getPhase() == Phase::PLAYING && !me.mIsOut)
				mMap->addToTrail(Vec2f(me.mX, me.mY));
			updateStage(timeElapsed);
			if (isMeeting() && !mLeaving)
				updateMeeting();
			if (isMeeting())
				updateBoard();
			mMap->mCanEmote = me.mIsOut && !mGame.isHunt() && !mLeaving;
			if (!mMap->mCanEmote)
				mMap->mShowsEmotes = false;
			updateMusic();
			if (mGame.isHunt())
				updateHunt(timeElapsed);

			// Whoever works has eyes for nothing else
			const bool isCovered = mGame.getPhase() == Phase::PLAYING && (mGame.isAbsorbed(mMe) || me.mChecks);
			if (isCovered && me.mStation >= 0)
				mCoverStation = me.mStation;
			else if (isCovered)
				mCoverStation = -1;
			mCover = (mGame.getPhase() != Phase::PLAYING) ? 0.0f : clamp(mCover + (isCovered ? timeElapsed : -timeElapsed) * 5.0f, 0.0f, 1.0f);
			mShout = std::max(mShout - timeElapsed, 0.0f);

			// Where to look, and what there is to see
			const float smooth = std::min(timeElapsed * 9.0f, 1.0f);
			const float goalX = clamp(me.mX + (me.mToRight ? 24.0f : -24.0f) - 200.0f, 0.0f, (float)(getMap().getWidth() - 400));
			const float goalY = clamp(me.mY - 160.0f, -26.0f, (float)(getMap().getHeight() - 206)) - (float)getLift(me.mX);
			const int watched = (me.mWatch == 1) ? getLookout().mCams[me.mCam] : (me.mWatch == 2) ? 100 : -1;
			mCamNoise = std::max(mCamNoise - timeElapsed, 0.0f);
			const int startSeen = (mGame.getStartTicks() > 0 && !me.mIsOut) ? me.mStarts[me.mStart] : -1;
			if (startSeen != mStartSeen && startSeen >= 0)
			{
				if (mStartSeen >= 0)
					playSound(SFX_MOVE);
				mCamera.set(goalX, goalY);
			}
			mStartSeen = startSeen;
			if (watched >= 0 && watched < 100)
			{
				// Right there, from one picture to the next. It looks around a bit
				const float middle = (float)(watched % getMap().mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2);
				mCamera.x = clamp(middle - 200.0f + std::sin(mClock * 0.7f) * 8.0f, 0.0f, (float)(getMap().getWidth() - 400));
				mCamera.y = clamp((float)getFloor(watched / getMap().mPerDeck) - 170.0f, -26.0f, (float)(getMap().getHeight() - 206)) - (float)getLift(middle);
			}
			else if (watched == 100)
			{
				mCamera.x += (clamp(me.mLookX - 200.0f, 0.0f, (float)(getMap().getWidth() - 400)) - mCamera.x) * smooth;
				mCamera.y += (me.mLookY - 112.0f - (float)getLift(me.mLookX) - mCamera.y) * smooth;
			}
			else if (mWatched >= 0)
			{
				mCamera.set(goalX, goalY);
			}
			else
			{
				mCamera.x += (goalX - mCamera.x) * smooth;
				mCamera.y += (goalY - mCamera.y) * smooth;
			}
			if (watched != mWatched)
			{
				// Another picture: what's there is there at once
				if (watched >= 0 && watched < 100)
				{
					mCamNoise = 0.22f;
					playSound(SFX_MOVE);
				}
				for (int k = 0; k < mGame.getNumPlayers(); ++k)
					mShown[k] = mGame.canSee(mMe, k) ? 1.0f : 0.0f;
				mWatched = watched;
			}
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				const float goal = (mGame.canSee(mMe, k) && (k == mMe || mGame.getStartTicks() <= 0)) ? 1.0f : 0.0f;		// Where the others start is their own business
				mShown[k] += clamp(goal - mShown[k], -timeElapsed * 5.0f, timeElapsed * 8.0f);
			}
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				float goal = 0.0f;
				bool isGone = true;
				for (const Illusion& illusion : mGame.getIllusions())
				{
					if (illusion.mBy != k)
						continue;
					isGone = (illusion.mWaits > 0);
					goal = (mGame.canSeeIllusion(mMe, illusion) || (illusion.mGone > 0 && mTrickShown[k] > 0.0f)) ? 1.0f : 0.0f;
				}
				mTrickShown[k] = isGone ? 0.0f : (mTrickShown[k] + clamp(goal - mTrickShown[k], -timeElapsed * 5.0f, timeElapsed * 8.0f));
			}
			const int room = me.getRoom();
			for (int k = 0; k < getMap().getNumRooms(); ++k)
			{
				if (!getMap().hasRoom(k))
				{
					// Solid stone, or whoever rides through it takes a light along
					const bool isThere = (me.mRide >= 0 && (int)(me.mY - 1.0f) / DECK_HEIGHT * getMap().mPerDeck + (int)me.mX / ROOM_WIDTH == k);
					mRoomLight[k] += clamp((isThere ? 1.0f : 0.3f) - mRoomLight[k], -timeElapsed * 4.0f, timeElapsed * 4.0f);
					continue;
				}
				float goal = me.mIsOut ? 0.85f : (k == room) ? 1.0f : 0.0f;
				if (!me.mIsOut && k != room && k / getMap().mPerDeck == room / getMap().mPerDeck && std::abs(k - room) == 1 && !getMap().isWall(room / getMap().mPerDeck, std::max(k, room) % getMap().mPerDeck) && !mGame.isShut(room / getMap().mPerDeck, std::max(k, room) % getMap().mPerDeck))
				{
					const float wall = (float)(std::max(k, room) % getMap().mPerDeck * ROOM_WIDTH);
					goal = (std::fabs(me.mX - wall) < 76.0f) ? 0.9f : 0.0f;
				}
				if (watched == 100)
					goal = 1.0f;
				else if (watched >= 0)
					goal = (k == watched) ? 1.0f : 0.0f;
				mRoomLight[k] += clamp(goal - mRoomLight[k], -timeElapsed * ((watched >= 0) ? 30.0f : 4.0f), timeElapsed * ((watched >= 0) ? 30.0f : 4.0f));
			}
			const float dark = (mGame.isHunter(mMe) || me.mIsOut || watched >= 0) ? 0.0f : (mGame.getSabotage() == Sabotage::LIGHTS) ? 1.0f : (1.0f - mGame.getLight(me.getDeck()));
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
				frame.mInput.mOther = mPending.mOther;
				frame.mInput.mRoom = mPending.mRoom;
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

		// When the ones who thought they were rid of him find out that they aren't
		static const float RETURN_TIMES[4] = { 2.8f, 3.8f, 4.8f, 5.7f };		// He stops, winds up, jumps, and is back

		void Show::updateReturn()
		{
			int step = 0;
			if (mGame.getPhase() == Phase::REVEAL && mGame.hasWawarioReturned())
			{
				while (step < 4 && mPhaseTime - 1.6f >= RETURN_TIMES[step])
					++step;
			}
			if (step > mReturnStep)
			{
				playSound((step == 1) ? SFX_WRONG : (step == 2) ? SFX_VENT : (step == 3) ? SFX_SPRING : SFX_BOOM);
				if (step == 4)
					mShake = 0.8f;
			}
			mReturnStep = step;
			while (mHolesMade < mGame.getHoles().size() && (step == 4 || mGame.getPhase() != Phase::REVEAL))
			{
				const Game::Hole& hole = mGame.getHoles()[mHolesMade++];
				mArt.makeHole(hole.mRoom, hole.mX);
			}
		}

		void Show::updateMusic()
		{
			if (mState != State::GAME)
				return;
			updateReturn();
			if (!isMeeting())
				mCorneredTicks = 0;				// Next time it starts all over
			// Everything stops for him
			const Visitor& visitor = mGame.getVisitor();
			if (mGame.getPhase() == Phase::PLAYING && visitor.mStage != Visitor::AWAY)
			{
				playMusic(MUSIC_WAWARIO);
				if (!mMetWawario)
				{
					mMetWawario = true;
					onVisit();
				}
			}
			else if (mGame.getPhase() == Phase::REVEAL && mReturnStep > 0)
				playMusic(MUSIC_WAWARIO);
			else if (mGame.isHunt() && mGame.getPhase() == Phase::PLAYING)
				playMusic((mGame.getHuntTicksLeft() < 13 * TICKS) ? MUSIC_ALARM : MUSIC_MAPS[mArt.getMapIndex()]);
			else if (mGame.getPhase() == Phase::PLAYING)
				playMusic((mGame.getSabotage() == Sabotage::ENGINE && mGame.getSabotageTicks() < 13 * TICKS) ? MUSIC_ALARM : MUSIC_MAPS[mArt.getMapIndex()]);
			else if (mGame.isRapping())
				playMusic(mStage.isPlaying() ? (uint8)(MUSIC_RAPS + mStage.getTrack()) : MUSIC_SILENCE);
			else if (isMeeting())
			{
				// Nearly everybody against one: that's a song of its own, until they've been cleared or voted out
				if (mGame.getCornered() >= 0)
					mCorneredTicks = 8 * TICKS;
				else if (mCorneredTicks > 0)
					--mCorneredTicks;
				playMusic((mCorneredTicks > 0) ? MUSIC_CORNERED : MUSIC_MEETING);
			}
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
							mHasCatch = false;
							mCaptor = -1;
							for (const Capsule& capsule : mGame.getCapsules())
							{
								if (capsule.mWho != mMe)
									continue;
								mHasCatch = true;
								const Role by = (capsule.mBy >= 0) ? mGame.getPlayer(capsule.mBy).mRole : Role::NONE;
								if (capsule.mBy < 0 || capsule.mBy == mMe)
									mCatchText = (me.mRole == Role::SHERIFF) ? "That was the wrong one, Sheriff!" : (me.mModifier == Modifier::LOVER) ? "Not without my love!" : "Nobody saw that coming!";
								else if (by == Role::BOMBER && std::fabs(mGame.getPlayer(capsule.mBy).mX - capsule.mX) > 40.0f)
									mCatchText = "There was a bomb!";
								else
								{
									mCaptor = capsule.mBy;
									mCatchText = mNames[mCaptor] + " got you!";
								}
							}
							playSound(mHasCatch ? SFX_DOORS : SFX_CAPTURE);
						}
						else if (me.mIsOut || (!mGame.getCapsules().empty() && mGame.canSeePlace(mMe, mGame.getCapsules().back().mX, mGame.getCapsules().back().mDeck)))
						{
							mShake = 0.3f;
							playSound(SFX_CAPTURE);
						}
						break;
					case Event::RIDE:
						if (isMine || isVisible)
						{
							const RideKind kind = getMap().mRides[std::max((int)mGame.getPlayer(info.mWho).mRide, 0)].mKind;
							playSound((kind == RideKind::TUBE) ? SFX_ROLL : (kind == RideKind::LIFT) ? SFX_VENT : (kind == RideKind::CANNON) ? SFX_LOAD : (kind == RideKind::DRAFT) ? SFX_AIR : (kind == RideKind::SLIDE) ? SFX_SLIDE : SFX_GRAB);
						}
						break;
					case Event::RIDE_ENDS:	break;
					case Event::JUMP:		if (isMine) playSound(SFX_JUMP);  break;
					case Event::SPRING:		if (isMine || isVisible) playSound(SFX_SPRING);  break;
					case Event::JOB_DONE:	if (isMine) playSound(SFX_ACCEPT);  break;
					case Event::JOB_HALF:
						if (isMine)
						{
							// Now to the other end of the place
							for (const Job& job : me.mJobs)
							{
								if (job.mIsLoaded && !job.mDone)
									mNotice = "GOT IT! UPLOAD IT:  " + upper(getRoomName(getMap().mStations[job.mStation].mRoom));
							}
							mNoticeTime = -1.0f;
							playSound(SFX_ACCEPT);
						}
						break;
					case Event::VENT:
					{
						// Whoever is close enough sees them climb
						const Player& player = mGame.getPlayer(info.mWho);
						Climb& climb = mClimbs[info.mWho];
						climb.mIn = (player.mVent >= 0);
						int vent = std::max((int)player.mVent, 0);
						for (int k = 0; k < getMap().mVents.mCount && !climb.mIn; ++k)
						{
							const bool isHere = (getMap().mVents[k].mRoom == player.getRoom());
							const bool wasHere = (getMap().mVents[vent].mRoom == player.getRoom());
							if (isHere && (!wasHere || std::fabs((float)getMap().mVents[k].mX - player.mX) < std::fabs((float)getMap().mVents[vent].mX - player.mX)))
								vent = k;
						}
						climb.mTime = 0.0f;
						climb.mX = (float)getMap().mVents[vent].mX;
						climb.mFromX = player.mX;
						const bool isHidden = mGame.isInvisible(info.mWho) && !me.mIsSpy && !me.mIsOut;
						climb.mIsVisible = isMine || (me.mVent < 0 && !isHidden && mGame.canSeePlace(mMe, climb.mX, getMap().mVents[vent].mRoom / getMap().mPerDeck));
						if (climb.mIsVisible)
							playSound(SFX_VENT);
						break;
					}
					case Event::BUSY:		if (isMine) openJob(me.mStation);  break;
					case Event::ALARM:
						closeJob();
						mShake = 0.4f;
						playSound(SFX_ALARM);
						break;
					case Event::SABOTAGE:
						mNotice = (mGame.getSabotage() == Sabotage::LIGHTS) ? std::string("SOMEBODY TURNED OFF THE LIGHTS!") : (mGame.getSabotage() == Sabotage::COMMS) ? std::string("THE RADIO IS DEAD!") : ("THE " + upper(getMap().mEngine) + " IS OVERHEATING!");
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
							mNotice = mNames[info.mWho] + " MAKES A LOT OF NOISE!  " + getRoomName(getRoomAt(mGame.getNoise().mX, (float)getFloor(mGame.getNoise().mDeck, mGame.getNoise().mX)));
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
						if (me.mRole == Role::MEDIC && !me.mIsOut && mGame.getPlayer(info.mWho).mMedic == mMe)
						{
							mNotice = "YOUR SHIELD PROTECTS " + mNames[mGame.getLook(mMe, info.mWho)];
							mNoticeTime = 0.0f;
							playSound(SFX_ACCEPT);
						}
						else if (me.mRole == Role::GUARDIAN && me.mIsOut)
						{
							mNotice = "YOU LOOK AFTER " + mNames[info.mWho];
							mNoticeTime = 0.0f;
							playSound(SFX_ACCEPT);
						}
						break;
					case Event::SHIELDED:
						if (isMine || isVisible)
						{
							const bool byMedic = (mGame.getPlayer(info.mWho).mMedic >= 0 && mGame.getPlayer(info.mWho).mShieldTicks == 0);
							mNotice = isMine ? std::string(byMedic ? "SAVED BY A SHIELD!  THAT WAS CLOSE!" : "SAVED BY A FLICKY!  THAT WAS CLOSE!") : ((byMedic ? "A SHIELD PROTECTS " : "A FLICKY PROTECTS ") + mNames[info.mWho] + "!");
							mNoticeTime = -1.0f;
							mShake = 0.3f;
							playSound(SFX_SPRING);
						}
						break;
					case Event::DOORS:
						if (me.mIsSpy || info.mWho == me.getRoom() || (mGame.getDoorTicks(info.mWho) > 0 && std::abs(info.mWho - me.getRoom()) == 1))
						{
							playSound(SFX_DOORS);
							if (info.mWho == me.getRoom())
							{
								mNotice = "THE DOORS ARE SHUT!";
								mNoticeTime = 0.0f;
							}
						}
						break;
					case Event::ARREST:
						mNotice = isMine ? (me.mRole == Role::SHERIFF ? std::string("THAT WAS NOT A SPY. SO IT'S YOU WHO HAS TO GO!") : std::string("THE SHERIFF GOT YOU!")) :
								  (me.mRole == Role::SHERIFF && !me.mIsOut) ? ("ARRESTED! " + mNames[info.mWho] + " WAS NOT ONE OF YOU!") : isVisible ? (mNames[info.mWho] + " IS ARRESTED!") : mNotice;
						if (isMine || isVisible || me.mRole == Role::SHERIFF)
						{
							mNoticeTime = -1.5f;
							playSound(SFX_CAPTURE);
						}
						break;
					case Event::ALERT:
						if (isMine || isVisible)
						{
							mNotice = isMine ? std::string("SOMEBODY TRIED SOMETHING. NOT WITH YOU!") : (mNames[info.mWho] + " WAS ON ALERT!");
							mNoticeTime = -1.5f;
							mShake = 0.3f;
							playSound(SFX_ALARM);
						}
						break;
					case Event::HEARTBREAK:
						if (isMine || isVisible || me.mIsOut)
						{
							mNotice = isMine ? std::string("WITHOUT ") + mNames[std::max((int)me.mLover, 0)] + ", YOU CAN'T GO ON..." : (mNames[info.mWho] + " HAS A BROKEN HEART...");
							mNoticeTime = -1.5f;
							playSound(SFX_THROWN);
						}
						break;
					case Event::BOMB:		if (isMine) playSound(SFX_ACCEPT);  break;
					case Event::BOOM:
						mShake = 0.5f;
						playSound(SFX_BOOM);
						break;
					case Event::TELEPORT:	if (isMine || isVisible) playSound(SFX_VENT);  break;
					case Event::HYPNOTIZED:
						if (me.mRole == Role::HYPNOTIST)
						{
							mNotice = mNames[info.mWho] + " IS UNDER YOUR SPELL";
							mNoticeTime = 0.0f;
						}
						break;
					case Event::HYSTERIA:
						if (me.mHypnoTicks > 0)
						{
							mNotice = "EVERYTHING SPINS! WHO IS WHO?";
							mNoticeTime = -1.5f;
							mShake = 0.4f;
							playSound(SFX_ALARM);
						}
						break;
					case Event::CLEANED:
						if (isMine)
						{
							mNotice = "WHAT CAPSULE?";
							mNoticeTime = 0.0f;
							playSound(SFX_VENT);
						}
						break;
					case Event::HACKED:
						if (isMine)
						{
							closeJob();
							mNotice = "YOU'VE BEEN HACKED! NOTHING WORKS!";
							mNoticeTime = -1.5f;
							mShake = 0.3f;
							playSound(SFX_ALARM);
						}
						break;
					case Event::BUMPED:
						if (isMine)
						{
							closeJob();
							mNotice = "HEY!  SOMEBODY RAN RIGHT INTO YOU!";
							mNoticeTime = 0.0f;
							mShake = 0.3f;
							playSound(SFX_ALARM);
						}
						break;
					case Event::BURST:
						for (const Illusion& illusion : mGame.getIllusions())
						{
							if (illusion.mGone == 0 || illusion.mAs != info.mWho)
								continue;
							if (illusion.mBy == mMe)
								mNotice = "SOMEBODY SAW THROUGH YOUR ILLUSION!";
							else if (mTrickShown[illusion.mBy] > 0.0f)
								mNotice = (info.mWho == mMe) ? std::string("THAT WASN'T YOU!  AN ILLUSION!") : ("THAT " + mNames[info.mWho] + " WAS ONLY AN ILLUSION!");
							else
								continue;
							mNoticeTime = -1.0f;
							playSound((illusion.mBy == mMe) ? SFX_ALARM : SFX_ACCEPT);
						}
						break;
					case Event::TRICK_CHOSEN:
						if (isMine)
							playSound(SFX_MOVE);
						break;
					case Event::SENSE:
						if (isMine)
						{
							mNotice = "YOU FEEL IT: SOMEBODY DID SOMETHING TO YOU...";
							mNoticeTime = -2.0f;
							playSound(SFX_CALLED);
						}
						break;
					case Event::EXAMINED:
						if (isMine && me.mFindingWho >= 0)
						{
							mNotice = (me.mFinding == 2) ? ("IT WAS " + mNames[me.mFindingWho] + "!") : ("IT WASN'T " + mNames[me.mFindingWho]);
							mNoticeTime = -2.0f;
							playSound((me.mFinding == 2) ? SFX_ALARM : SFX_ACCEPT);
						}
						break;
					case Event::VISIT:
						if (mGame.getVisitor().mWasHere && !isMine)
							break;						// They know that he's around
						mVisitTime = 0.0f;				// Everybody gets the banner, no matter where they are
						mShake = 0.4f;
						playSound(SFX_BOOM);
						break;
					case Event::VISITED:
						if (isMine)
							closeJob();
						if (isMine || isVisible || mGame.getVisitor().mGag == Gag::SHOUT)
						{
							static const char* const MINE[(int)Gag::_NUM] = { "WAWARIO BONKED YOU!", "WAWARIO SITS ON YOU!", "WAWARIO TAKES YOU FOR A WALK!", "PHEW! YOU SMELL LIKE GARLIC NOW!", "SPUN AROUND! LEFT IS RIGHT!", "WAWARIO DID A JOB FOR YOU?!", "\"WAAA! LOOK WHO IS HERE!\"", "UH-OH. HE'S WINDING UP..." };
							static const char* const OTHERS[(int)Gag::_NUM] = { " GOT BONKED!", " IS FLAT NOW!", " IS BEING CARRIED AWAY!", " SMELLS LIKE GARLIC!", " IS VERY DIZZY!", " GOT SOME HELP?!", "! WAWARIO TELLS EVERYBODY: ", " IS IN BIG TROUBLE!" };
							const int gag = (int)mGame.getVisitor().mGag;
							mNotice = isMine ? std::string(MINE[gag]) : (mNames[mGame.getLook(mMe, info.mWho)] + OTHERS[gag]);
							if (!isMine && mGame.getVisitor().mGag == Gag::SHOUT)
								mNotice += upper(getPlaceText(mGame.getPlayer(info.mWho).getRoom(), true)) + "!";
							mNoticeTime = -2.0f;
							mShake = 0.5f;
							playSound((mGame.getVisitor().mGag == Gag::HELP) ? SFX_ACCEPT : (mGame.getVisitor().mGag == Gag::BONK) ? SFX_SPRING : (mGame.getVisitor().mGag == Gag::STINK) ? SFX_VENT : SFX_BOOM);
						}
						break;
					case Event::RAP:
					{
						Stage::Victim victim;
						victim.mName = mNames[info.mWho];
						victim.mIsBadnik = mIsBadnik[info.mWho];
						victim.mFigure = mFigure[info.mWho];
						victim.mIsMe = isMine;
						mStage.start(mGame.getRap().mTrack, victim);
						mHasBooed = false;
						mTomatoes = 0;
						mVerdict = 0;
						mShake = 0.5f;
						playSound(SFX_SHOUT);
						break;
					}
					case Event::BOOED:
						mStage.boo();
						for (int k = 0; k < 6; ++k)
							mStage.throwTomato();
						mShake = 0.4f;
						playSound(SFX_WRONG);
						break;
					case Event::VERDICT:
						onRap(mStage.getTrack());
						mShake = 0.3f;
						playSound(SFX_THROWN);
						break;
					case Event::RAP_ENDS:
						mStage.stop();
						playSound(SFX_VOTE);
						break;
					case Event::LAUNCHED:
					{
						const Player& gone = mGame.getPlayer(info.mWho);
						mLaunchWho = info.mWho;
						mLaunchTime = 0.0f;
						mLaunchX = gone.mX;
						mLaunchY = gone.mY;
						mNotice = isMine ? "WAWARIO PUNCHED YOU INTO SPACE!" : (mNames[mGame.getLook(mMe, info.mWho)] + " GOT PUNCHED INTO SPACE!");
						mNoticeTime = -3.0f;
						mShake = 0.8f;
						playSound(SFX_BOOM);
						playSound(SFX_SPRING);
						break;
					}
					case Event::VISITOR_LEAVES:	break;
					case Event::GUESSED:	break;
					case Event::STARTED:
						playSound(SFX_ACCEPT);
						break;
					case Event::PREY:
						if (isMine)
						{
							mNotice = "CAUGHT RED-HANDED! " + mNames[std::max((int)me.mPrey, 0)] + " IS NO FRIEND. ARREST THEM!";
							mNoticeTime = -1.5f;
							playSound(SFX_CALLED);
						}
						break;
					case Event::SWAPPED:	break;				// It comes to light with the votes
					case Event::LINE:
						if (!mGame.getLines().empty() && (mGame.getLines().back().mSay == Say::ALLWRONG || isHard(mGame.getLines().back().mSay)))
						{
							const Line& line = mGame.getLines().back();
							mShoutWho = line.mFrom;
							mShoutSay = line.mSay;
							mShout = (line.mSay == Say::ALLWRONG) ? 1.7f : 1.1f;
							mShake = std::max(mShake, 0.4f);
							playSound((line.mSay == Say::ALLWRONG) ? SFX_BOOM : SFX_SHOUT);
							break;
						}
						playSound((!mGame.getLines().empty() && mGame.getLines().back().mWho == mMe) ? SFX_CALLED : SFX_LINE);
						break;
					case Event::VOTED:		playSound(SFX_VOTE);  break;
					case Event::THROWN:
						if (mGame.isWawarioThrown())
							playSound(SFX_THROWN);
						if (info.mWho >= 0)
						{
							if (mGame.getVote(mMe) == info.mWho && mGame.getPlayer(info.mWho).mIsSpy)
								++mCorrectVotes;
							playSound(SFX_THROWN);
						}
						break;
					case Event::OVER:		finish();  return;
					default:				if (mGame.isHunt()) takeHuntEvent(info);  break;
				}
			}
		}

		void Show::takeHuntEvent(const EventInfo& info)
		{
			const Player& me = mGame.getPlayer(mMe);
			const bool isMine = (info.mWho == mMe);
			const bool isVisible = (info.mWho >= 0 && mGame.canSee(mMe, info.mWho));
			const auto getVolume = [&](int who)
			{
				// The farther away, the quieter
				const Player& player = mGame.getPlayer(who);
				const float distance = std::fabs(player.mX - me.mX) + (float)std::abs(player.getDeck() - me.getDeck()) * 420.0f;
				return clamp(1.0f - distance / 1400.0f, 0.12f, 1.0f);
			};
			switch (info.mEvent)
			{
				case Event::SEEK:
					setNotice(me.mSeeks ? "READY OR NOT, HERE YOU COME!" : "THEY'RE COMING!", 1.0f);
					playSound(SFX_ALARM);
					break;
				case Event::HIDES:
					if (isMine || (isVisible && !me.mSeeks))
						playSound(SFX_MOVE);
					break;
				case Event::OCCUPIED:
					if (isMine)
					{
						setNotice("SOMEBODY'S ALREADY THERE!");
						playSound(SFX_WRONG);
					}
					break;
				case Event::DISGUISED:
					if (isMine || isVisible)
					{
						Puff puff;
						puff.mX = mGame.getPlayer(info.mWho).mX;
						puff.mY = mGame.getPlayer(info.mWho).mY;
						mPuffs.push_back(puff);
						playSound(SFX_VENT);
					}
					break;
				case Event::WHISTLE:
					playSoundAt(SFX_CALLED, isMine ? 1.0f : getVolume(info.mWho));
					setNotice(isMine ? std::string("\"YOU'LL NEVER FIND ME!\"   +5 XP") : me.mSeeks ? std::string("\"YOU'LL NEVER FIND ME!\"   LOOK AT THE MAP!") : ("\"YOU'LL NEVER FIND ME!\", SAYS " + upper(mNames[info.mWho])));
					break;
				case Event::SEARCHES:
				{
					// Whoever is right behind it had better not breathe
					const int target = mGame.getPlayer(info.mWho).mSearches;
					const bool isAtMe = !me.mSeeks && (target == hunt::PLAYER + mMe || (me.mBehind >= 0 && target == me.mBehind));
					if (isMine || isVisible || isAtMe)
						playSound(SFX_GRAB);
					break;
				}
				case Event::EMPTY:
				{
					const Player& player = mGame.getPlayer(info.mWho);
					if (isMine)
					{
						static const char* const NOTHING[4] = { "JUST A ", "NOBODY HERE. A ", "HMM, REALLY ONLY A ", "THAT WAS A VERY REAL " };
						const bool isThing = (player.mSearches >= 0 && player.mSearches < (int)mGame.getThings().size());
						setNotice(isThing ? (NOTHING[mGame.getTick() / 7 % 4] + upper(THING_NAMES[mGame.getThings()[player.mSearches].mKind % hunt::NUM_KINDS])) : std::string("IT'S GONE?!"));
						playSound(SFX_WRONG);
					}
					break;
				}
				case Event::FOUND:
				{
					const int by = mGame.getPlayer(info.mWho).mFoundBy;
					setNotice(isMine ? (upper(mNames[by]) + " FOUND YOU! FIND 2 OTHERS TO WIN ANYWAY") : (by == mMe) ? ("YOU FOUND " + upper(mNames[info.mWho]) + "!") : (upper(mNames[by]) + " FOUND " + upper(mNames[info.mWho])), 0.8f);
					if (me.mSoughtFirst && mGame.countFound() == mGame.getHuntGoal() && mGame.countHidden() > 1)
						setNotice("HALF OF THEM! THAT'S A WIN. NOW THE OTHERS!", 0.8f);
					else if (by == mMe && !me.mSoughtFirst && me.mFinds == hunt::SECOND_CHANCE)
						setNotice("THAT'S TWO! YOU'VE MADE UP FOR IT!", 0.8f);
					if (isMine || by == mMe)
					{
						mShake = 0.3f;
						playSound(isMine ? SFX_CAPTURE : SFX_ACCEPT);
						mMap->mTitle = getMapTitle();
					}
					else
						playSoundAt(SFX_CAPTURE, getVolume(info.mWho));
					break;
				}
				case Event::LAST_ONE:
					setNotice(!me.mSeeks ? "YOU'RE THE LAST ONE! HOLD ON!" : "ONLY ONE IS LEFT!", 1.6f);
					break;
				case Event::CALLS:
					playSound(SFX_AIR);
					if (mNoticeTime > 1.0f)
						setNotice(me.mSeeks ? "THEY HAD TO BREATHE! LOOK AT THE MAP" : "PHEW! THEY HEARD ALL OF YOU BREATHE", 0.5f);
					break;
				default:	break;
			}
		}

		void Show::updateHunt(float timeElapsed)
		{
			for (Puff& puff : mPuffs)
				puff.mTime += timeElapsed;
			mPuffs.erase(std::remove_if(mPuffs.begin(), mPuffs.end(), [](const Puff& puff) { return puff.mTime > 0.5f; }), mPuffs.end());

			// A heart nearby, louder and faster the closer it is. Those who hide hear their own one if a seeker comes along
			float volume = 0.0f;
			if (mGame.getPhase() == Phase::PLAYING && mGame.getHidingTicksLeft() == 0)
			{
				int who = -1;
				if (mGame.getPlayer(mMe).mSeeks)
					volume = mGame.getHeartbeat(mMe, who);
				else
				{
					for (int k = 0; k < mGame.getNumPlayers(); ++k)
					{
						const Player& other = mGame.getPlayer(k);
						if (other.mSeeks && other.getDeck() == mGame.getPlayer(mMe).getDeck())
							volume = std::max(volume, (1.0f - std::fabs(other.mX - mGame.getPlayer(mMe).mX) / hunt::HEARING) * 0.8f);
					}
				}
			}
			mBeatVolume += clamp(volume - mBeatVolume, -timeElapsed * 1.5f, timeElapsed * 3.0f);
			mBeatTime -= timeElapsed;
			if (mBeatTime <= 0.0f && volume > 0.0f)
			{
				// Lub-dub
				playSoundAt(SFX_HEART, (0.08f + 0.8f * volume * volume) * ((mBeats & 1) ? 0.7f : 1.0f));
				const float pause = 1.05f - 0.5f * volume;
				mBeatTime = (mBeats & 1) ? (pause - 0.2f) : 0.2f;
				++mBeats;
			}
		}

		void Show::finishHunt()
		{
			const Player& me = mGame.getPlayer(mMe);
			mWon = mGame.hasWon(mMe);
			bool wasUnlocked[hats::NUM_HATS];
			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
				wasUnlocked[hat] = hats::isUnlocked(hat, getRecord(), 0);
			const int level = hats::getLevel(getRecord().mXp);
			Record::Result result;
			result.mIsHunt = true;
			result.mWon = mWon;
			// For every ten seconds in hiding, for everybody found, and for being cheeky
			const uint32 hidden = me.mSoughtFirst ? 0 : ((me.mSeeks ? me.mOutTick : mGame.getTick()) - std::min<uint32>(hunt::HIDE_TICKS, me.mSeeks ? me.mOutTick : mGame.getTick()));
			result.mHuntXp = hidden / (10 * TICKS) * 2 + (uint32)me.mFinds * 6 + (uint32)std::min(me.mUses, 6) * 5;
			mRings = onResult(result, 0);
			mHasNewLevel = hats::getLevel(getRecord().mXp) > level;
			mNewHats.clear();
			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
			{
				if (!wasUnlocked[hat] && hats::isUnlocked(hat, getRecord(), 0))
					mNewHats += (mNewHats.empty() ? "" : ", ") + std::string(hats::getInfo(hat).mName);
			}
			mMap->mMode = Board::Mode::TEXT;
			mMap->mLines.clear();
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				const Player& player = mGame.getPlayer(k);
				const std::string name = mNames[k] + ((k < (int)mNicknames.size() && k != mMe) ? (" (" + mNicknames[k] + ")") : std::string());
				const int seconds = (int)(player.mOutTick / TICKS) - hunt::HIDE_TICKS / TICKS;
				String text;
				if (player.mSoughtFirst)
					text.format("%s:  sought from the start,  found %d", name.c_str(), player.mFinds);
				else if (!player.mSeeks)
					text.format("%s:  NEVER FOUND!", name.c_str());
				else
					text.format("%s:  found after %d s,  then found %d", name.c_str(), std::max(seconds, 0), player.mFinds);
				mMap->mLines.push_back(text.toStdString());
			}
			mMap->mTitle = mWon ? "WELL DONE!" : "NEXT TIME!";
			setState(State::RESULT);
			playMusic(mWon ? MUSIC_WON : MUSIC_LOST);
		}

		void Show::finish()
		{
			if (mGame.isHunt())
			{
				if (mLink == Link::HOST)
					spynet::LockedSession()->endRound();
				mLeaving = false;
				finishHunt();
				return;
			}
			const bool isSpy = mGame.getPlayer(mMe).mIsSpy;
			mWon = mGame.hasWon(mMe);
			if (mLink == Link::HOST)
				spynet::LockedSession()->endRound();
			mLeaving = false;
			bool wasUnlocked[hats::NUM_HATS];
			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
				wasUnlocked[hat] = hats::isUnlocked(hat, getRecord(), 0);
			const int level = hats::getLevel(getRecord().mXp);
			Record::Result result;
			result.mWasSpy = isSpy;
			result.mWasOther = mGame.isNeutral(mMe);
			result.mWon = mWon;
			result.mCaptures = (uint32)mGame.getNumCaptures(mMe);
			result.mCorrectVotes = (uint32)mCorrectVotes;
			result.mLies = mGame.isHunter(mMe) ? (uint32)mGame.countBelievedLies(mMe) : 0;
			result.mJobs = mGame.isHunter(mMe) ? 0 : (uint32)mGame.getPlayer(mMe).getJobsDone();
			mRings = onResult(result, (!isSpy && mGame.isThrownOut(mGame.getRobotnik())) ? 40 : 0);
			mHasNewLevel = hats::getLevel(getRecord().mXp) > level;
			mNewHats.clear();
			for (int hat = 0; hat < hats::NUM_HATS; ++hat)
			{
				if (!wasUnlocked[hat] && hats::isUnlocked(hat, getRecord(), 0))
					mNewHats += (mNewHats.empty() ? "" : ", ") + std::string(hats::getInfo(hat).mName);
			}
			mMap->mJob.stop();
			mMap->mMode = Board::Mode::TEXT;
			mMap->mLines.clear();
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				const Player& player = mGame.getPlayer(k);
				String text;
				const std::string name = mNames[k] + ((k < (int)mNicknames.size() && k != mMe) ? (" (" + mNicknames[k] + ")") : std::string());
				if (mGame.isHunter(k))
					text.format(player.mIsSpy ? "%s:  SPY!  %d locked up" : "%s:  %d locked up", name.c_str(), mGame.getNumCaptures(k));
				else if (player.mRole == Role::JESTER)
					text.format("%s:  just for fun", name.c_str());
				else
					text.format("%s:  %d of %d jobs", name.c_str(), player.getJobsDone(), (int)player.mJobs.size());
				if (k == mGame.getRobotnik())
					text << ",  ROBOTNIK!";
				else if (player.mRole != Role::NONE)
					text << ",  " << getRoleName(player.mRole);
				if (player.mModifier != Modifier::NONE)
					text << ",  " << getModifierName(player.mModifier);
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
			bool isUpload = false;
			for (const Job& job : mGame.getPlayer(mMe).mJobs)
				isUpload = isUpload || (job.mStation == station && !job.mDone && job.mIsLoaded);
			mMap->mJob.start(station, mGame.getPlayer(mMe).mTampers, (uint32)svcGetSystemTick(), mGame.getWorkName(mMe, station), isUpload);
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
			mMap->mTitle = "SEEN LAST  /  THEY SAID";
			mMap->mCanTalk = !mGame.getPlayer(mMe).mIsOut;
			mMap->takePick();
		}

		void Show::updateBoard()
		{
			// The bottom screen shows either the notes, or all the sentences to tap
			const bool isTalking = (mGame.getPhase() == Phase::TALKING) && !mGame.getPlayer(mMe).mIsOut;
			mMap->mCanTalk = isTalking && !mGame.isRapping();
			if (mGame.isRapping())
			{
				// Who counts: everybody who's still there, or all the flickies if nobody is
				int humans = 0, boos = 0, flickies = 0, flickyBoos = 0;
				for (int k = 0; k < mGame.getNumPlayers(); ++k)
				{
					if (!mGame.getPlayer(k).mIsHuman)
						continue;
					const int booed = (mGame.getRap().mBoos >> k) & 1;
					(mGame.getPlayer(k).mIsOut ? flickies : humans) += 1;
					(mGame.getPlayer(k).mIsOut ? flickyBoos : boos) += booed;
				}
				const bool isWatching = mGame.getPlayer(mMe).mIsOut && humans > 0;
				mMap->mMode = Board::Mode::RAP;
				mMap->mTitle = "WAWARIO'S ON STAGE!";
				mMap->mSentence = (mGame.getRap().mVictim == mMe) ? std::string("And this one's about YOU!") : ("This one's about " + mNames[std::max((int)mGame.getRap().mVictim, 0)] + "!");
				mMap->mIsVerdict = mGame.isJudging() || mGame.getRap().mIsDecided;
				mMap->mHasCheered = (mVerdict == 1);
				if (mMap->mIsVerdict)
				{
					mMap->mTitle = "WAS THAT MUSIC?";
					mMap->mSentence = std::string("\"") + wawaraps::getTrack(mGame.getRap().mTrack).mTitle + "\"";
					mMap->mHasBooed = (mVerdict == -1);
					return;
				}
				mMap->mHasBooed = mHasBooed && !isWatching;
				mMap->mTomatoesLeft = std::max(8 - mTomatoes, 0);
				mMap->mBoos = (humans > 0) ? boos : flickyBoos;
				mMap->mBoosNeeded = isWatching ? 0 : (humans > 0) ? humans : flickies;
				return;
			}
			if (mGame.getPhase() == Phase::VOTING)
			{
				const bool hasVoted = (mGame.getVote(mMe) != Game::NO_VOTE);
				mMap->mMode = Board::Mode::VOTE;
				mMap->mHasVoted = (mHasVoted || hasVoted);
				mMap->mWho = hasVoted ? std::max(mGame.getVote(mMe), -1) : (mCursor < mGame.getNumPlayers()) ? mCursor : -1;
				mMap->mWawario = !mGame.isWawarioAround() ? 0 : (hasVoted ? (mGame.getVote(mMe) == Game::WAWARIO_VOTE) : (mCursor > mGame.getNumPlayers())) ? 2 : 1;
				mMap->mTitle = mMap->mHasVoted ? "THE VOTE" : "THE VOTE  -  TAP SOMEBODY";
				return;
			}
			mMap->mIsReady = mIsReady;
			mMap->mCanVote = mGame.areOthersDone(mMe);
			mMap->mSentence = (isTalking && mStep != Step::PHRASE) ? getLineText(getMessage()) : std::string();
			mMap->mWho = (isTalking && mStep == Step::WHO) ? mWho : -1;
			mMap->mPlace = (isTalking && mStep == Step::PLACE) ? mPlace : -1;
			const bool showsPhrases = isTalking && mShowsPhrases;
			mMap->mMode = showsPhrases ? Board::Mode::TALK : Board::Mode::NOTES;
			if (!showsPhrases)
			{
				mMap->mTitle = (mGame.getPhase() == Phase::ALARM && mGame.isAboutCapsule()) ? ("FOUND HERE:  " + upper(getRoomName(mGame.getMeetingPlace()))) : std::string("SEEN LAST  /  THEY SAID");
				return;
			}
			mMap->mTitle = (mGroup == 0 && mQuestion.mFrom >= 0 && isStepIn(mQuestion)) ? (mNames[mQuestion.mFrom] + " VS " + mNames[mQuestion.mWho]) : (mGroup == 0 && mQuestion.mFrom >= 0) ? (isClosing(mQuestion.mSay) ? ("REPLY TO " + mNames[mQuestion.mFrom] + "?") : ("ANSWER " + mNames[mQuestion.mFrom] + "!")) : (mGroup == WAWARIO_GROUP) ? std::string("TELL HIM SOMETHING!") : std::string("WHAT TO SAY?");
			mMap->mTabs.clear();
			for (int group = 0; group < NUM_GROUPS; ++group)
			{
				const Phrases phrases = getPhrases(group);
				if (group == WAWARIO_GROUP && phrases.mList.empty())
					break;
				mMap->mTabs.push_back(phrases.mList.empty() ? std::string() : std::string(phrases.mTitle));
			}
			mMap->mPhrases.clear();

			// Which of them has got something that fits what's going on?
			mMap->mHotTabs = 0;
			if (mGame.getPhase() == Phase::TALKING && !mGame.getPlayer(mMe).mIsOut)
			{
				if (mQuestion.mFrom >= 0 || mGame.getCornered() == mMe)
					mMap->mHotTabs |= 1;
				if (mGame.getCornered() == mMe)
					mMap->mHotTabs |= 2;
				const std::vector<Line>& lines = mGame.getLines();
				int count = 0;
				for (const Line& idea : getPhrases(-1).mList)
				{
					if (count >= 2)
						break;
					if (std::any_of(lines.begin(), lines.end(), [&](const Line& line) { return line.mFrom == mMe && line.mSay == idea.mSay && line.mWho == idea.mWho; }))
						continue;
					int tab = 3;
					switch (idea.mSay)
					{
						case Say::WHERE: case Say::WITH: case Say::WITHALL: case Say::LOGGED:
							tab = 1;  break;
						case Say::CLUEAGE: case Say::CLUEWAY: case Say::CLUEVENT: case Say::CULPRIT: case Say::CLEARED: case Say::ARRESTED: case Say::CAMKILL: case Say::ONCAMS: case Say::SAW: case Say::HEADING: case Say::SEENWORK: case Say::EXHIBIT:
							tab = 2;  break;
						case Say::LEAVEALONE: case Say::TWOPLACES: case Say::ILLUSION:
							tab = 4;  break;
						case Say::SKIP: case Say::AGREE:
							tab = 7;  break;
						default:
							tab = isQuestion(idea.mSay) ? 5 : 3;  break;
					}
					if (((mMap->mHotTabs >> tab) & 1) == 0)
					{
						mMap->mHotTabs |= (1u << tab);
						++count;
					}
				}
			}
			mMap->mMarks.clear();
			mMap->mRoomMarks.clear();
			if (mStep == Step::PLACE)
			{
				Line line = getPhrase();
				if (line.mWho < 0 && needsWho(line.mSay))
					line.mWho = (int8_t)mWho;
				for (int room = 0; room < getMap().getNumRooms(); ++room)
				{
					line.mPlace = (int8_t)room;
					mMap->mRoomMarks.push_back((int8)mGame.rateLie(mMe, line));
				}
			}
			for (const Line& line : getShown(mGroup).mList)
				mMap->mMarks.push_back((line.mSay == Say::NONE || (needsPlace(line.mSay) && line.mPlace < 0)) ? (int8)-1 : (int8)mGame.rateLie(mMe, line));
			for (const Line& line : getShown(mGroup).mList)
				mMap->mPhrases.push_back((line.mSay == Say::NONE) ? ("More...   (" + std::to_string((int)line.mExtra) + ")") : getLineText(line));
			mMap->mQuick.clear();
			for (const Line& line : getQuickOnes())
				mMap->mQuick.push_back((line.mSay == Say::ASK_VOTE) ? "VOTE FOR WHO?" : (line.mSay == Say::ASK_PROOF) ? "ANY PROOF?" : (line.mSay == Say::ASK_SKIP) ? "DO WE SKIP?" : (line.mSay == Say::ASK_LAST) ? "LAST SEEN?" : (line.mSay == Say::JESTERTRAP) ? "A JESTER?" : (line.mSay == Say::VOTEDARE) ? "GO ON, VOTE!" : (line.mSay == Say::ALLWRONG) ? "ALL WRONG!" : (line.mSay == Say::HARDSAW) ? "HARD EVIDENCE!" : isHard(line.mSay) ? "HARD DEFENSE!" : "YOUR ALIBI?");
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
			if (!mGame.getCapsules().empty() && !mGame.getCapsules().back().mIsOld)
			{
				lines[2].mSay = Say::ASK_LAST;
				lines[2].mWho = (int8_t)mGame.getCapsules().back().mWho;
			}
			// In a showdown there's only one thing that matters
			if (mGame.getCornered() == mMe && !mGame.isShowdown())
				lines[0].mSay = Say::ALLWRONG;
			else if (mGame.isShowdown())
			{
				const std::vector<Line> hard = getHardOnes();
				if (!hard.empty())
					lines[0] = hard.front();
			}
			const int cornered = mGame.getCornered();
			if (mGame.hasRoles() && cornered >= 0 && !mGame.getPlayer(cornered).mIsOut)
			{
				// Is it really a spy? Or somebody who's happy about all this?
				lines[3] = Line();
				lines[3].mSay = (cornered == mMe) ? Say::VOTEDARE : Say::JESTERTRAP;
				lines[3].mWho = (int8_t)((cornered == mMe) ? -1 : cornered);
			}
			for (Line& line : lines)
				line.mFrom = (int8_t)mMe;
			return lines;
		}

		int Show::getNumAgainst() const
		{
			int count = 0;
			for (uint32 bits = mGame.getAgainst(); bits != 0; bits &= bits - 1)
				++count;
			return count;
		}

		std::vector<Line> Show::getHardOnes() const
		{
			// What can be put on the table once somebody has shouted
			std::vector<Line> lines;
			const int cornered = mGame.getCornered();
			if (cornered < 0 || !mGame.isShowdown())
				return lines;
			const auto add = [&](Say say, int who, int place, int extra = -1)
			{
				Line line;
				line.mSay = say;
				line.mFrom = (int8_t)mMe;
				line.mWho = (int8_t)who;
				line.mPlace = (int8_t)place;
				line.mExtra = (int8_t)extra;
				lines.push_back(line);
			};
			if (cornered != mMe)
			{
				int other = -1;
				if (mGame.canDeny(mMe, cornered, other) || ((mGame.isHunter(mMe) || mGame.getPlayer(mMe).mRole == Role::JESTER) && mGame.getClaim(cornered) >= 0))
					add(Say::HARDROOM, cornered, mGame.getClaim(cornered), other);
				add(Say::HARDSAW, cornered, -1);
				const std::vector<Note>& notes = mGame.getNotes(mMe, cornered);
				for (size_t k = notes.size(), count = 0; k > 0 && count < 2; --k)
				{
					if (hasVent(notes[k - 1].mRoom))
					{
						add(Say::HARDVENT, cornered, notes[k - 1].mRoom);
						++count;
					}
				}
				add(Say::HARDVENT, cornered, -1);
				return lines;
			}
			// With somebody who was there: the latest ones first
			std::vector<int> others;
			const auto getTick = [&](int who)  { const std::vector<Note>& notes = mGame.getNotes(mMe, who);  return notes.empty() ? 0u : (uint32)notes.back().mTick; };
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (k != mMe && !mGame.getPlayer(k).mIsOut && getTick(k) > 0)
					others.push_back(k);
			}
			std::stable_sort(others.begin(), others.end(), [&](int a, int b)  { return getTick(a) > getTick(b); });
			for (size_t k = 0; k < others.size() && k < 3; ++k)
				add(Say::HARDALIBI, others[k], mGame.getNotes(mMe, others[k]).back().mRoom);
			const Player& me = mGame.getPlayer(mMe);
			const bool lies = mGame.isHunter(mMe) || me.mRole == Role::JESTER;
			for (int k = 0, count = 0; k < getMap().mStations.mCount && count < 3; ++k)
			{
				bool fits = lies && getMap().mStations[k].mRoom == mMyRoom;
				for (const Job& job : me.mJobs)
					fits = fits || (job.mDone && job.mStation == k);
				if (!fits)
					continue;
				add(Say::HARDJOB, -1, getMap().mStations[k].mRoom, k);
				++count;
			}
			return lines;
		}

		Show::Phrases Show::getShown(int group) const
		{
			Phrases phrases = getPhrases(group);
			const size_t most = (group == 0) ? 6 : 5;
			if (group == mShowsAllOf || phrases.mList.size() <= most + 2)
				return phrases;
			Line more;
			more.mExtra = (int8_t)std::min<size_t>(phrases.mList.size() - most, 120);
			phrases.mList.resize(most);
			phrases.mList.push_back(more);
			return phrases;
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
			const bool lies = me.mIsSpy || mGame.isNeutral(mMe);
			const auto addHard = [&]()
			{
				if (mGame.getCornered() == mMe && !mGame.isShowdown())
					add(Say::ALLWRONG);
				// First of all if it looks like it, and otherwise after what there is against them
				const int cornered = mGame.getCornered();
				const bool isMaybeJester = (mGame.hasRoles() && cornered >= 0 && cornered != mMe);
				const bool looksLikeIt = (isMaybeJester && mGame.getOddness(cornered) > 0);
				if (looksLikeIt)
				{
					add(Say::JESTERTRAP, cornered);
					add(Say::JESTERISH, cornered);
				}
				for (const Line& line : getHardOnes())
					phrases.mList.push_back(line);
				if (isMaybeJester && !looksLikeIt)
					add(Say::JESTERTRAP, cornered);
				else if (cornered == mMe && mGame.hasRoles())
					add(Say::VOTEDARE);
			};
			const auto addRole = [&](Role role)
			{
				add(Say::MYROLE);
				phrases.mList.back().mExtra = (int8_t)role;
			};
			const auto addClaim = [&](Role role)
			{
				// "Can anyone disprove this?" The same roles, but it's a question
				add(Say::CLAIM);
				phrases.mList.back().mExtra = (int8_t)role;
				phrases.mList.back().mFrom = (int8_t)mMe;
			};
			const auto addRoles = [&](int most)
			{
				if (!mGame.hasRoles())
					return;
				if (!lies && me.mRole != Role::NONE)
				{
					addClaim(me.mRole);
					addRole(me.mRole);
				}
				if (most <= 1)
					add(Say::NOROLE);
				for (int k = 0; k < NUM_CREW_ROLES && (lies || most > 1); ++k)
				{
					// Whatever sounds good. The others don't have to tell the truth, either
					const Role role = (Role)(1 + (k + (int)Role::ENGINEER - 1) % NUM_CREW_ROLES);
					if (role != me.mRole || lies)
					{
						addClaim(role);
						addRole(role);
					}
					if (k + 1 >= most)
						break;
				}
				if (most > 1)
					add(Say::NOROLE);
			};
			const auto addJobs = [&](int most)
			{
				// What they were busy with, what's done, or what a spy could have done around there
				int count = 0;
				int station = (me.mInterrupted >= 0 && getMap().mStations[me.mInterrupted].mRoom == mMyRoom) ? me.mInterrupted : -1;
				for (int k = 0; k < getMap().mStations.mCount && lies && station < 0; ++k)
					station = (getMap().mStations[k].mRoom == mMyRoom) ? k : station;
				if (station >= 0)
				{
					add(Say::MIDJOB, -1, mMyRoom);
					phrases.mList.back().mExtra = (int8_t)station;
				}
				for (int k = 0; k < getMap().mStations.mCount && count < most; ++k)
				{
					bool fits = lies && (getMap().mStations[k].mRoom == mMyRoom || std::abs(getMap().mStations[k].mRoom - mMyRoom) == 1);
					for (const Job& job : me.mJobs)
						fits = fits || (!lies && job.mDone && job.mStation == k);
					if (!fits)
						continue;
					add(Say::MYJOB);
					phrases.mList.back().mPlace = (int8_t)getMap().mStations[k].mRoom;
					phrases.mList.back().mExtra = (int8_t)k;
					++count;
				}
			};
			const auto addLocked = [&]()
			{
				// Only if it's true, or if they're lying anyway
				if (mGame.wasLockedIn(mMe))
					add(Say::LOCKEDIN, -1, me.mLockedRoom);
				else if (lies)
					add(Say::LOCKEDIN, -1, mMyRoom);
			};
			const auto addVictims = [&](Say say)
			{
				for (const Capsule& capsule : mGame.getCapsules())
				{
					if (capsule.mIsOld)
						continue;
					const std::vector<Note>& notes = mGame.getNotes(mMe, capsule.mWho);
					if (say != Say::LASTSEEN || !notes.empty())
						add(say, capsule.mWho, notes.empty() ? -1 : notes.back().mRoom);
				}
			};
			const auto getMostAccused = [&]()
			{
				// Whom are they talking about?
				int counts[MAX_PLAYERS] = { 0 };
				int best = -1;
				for (const Line& line : mGame.getLines())
				{
					if (line.mWho < 0 || line.mWho == mMe || line.mFrom == mMe || !isAccusation(line.mSay) || mGame.getPlayer(line.mWho).mIsOut)
						continue;
					if (++counts[line.mWho] > ((best >= 0) ? counts[best] : 0))
						best = line.mWho;
				}
				return best;
			};
			const auto addChaser = [&]()
			{
				const int chaser = mGame.getChaser(mMe);
				if (chaser >= 0)
					add(Say::CHASED, chaser, mGame.getChaseRoom(mMe, chaser));
				for (int k = 0; k < mGame.getNumPlayers(); ++k)
				{
					// Stood up for a spy
					if (k == mMe || mGame.getPlayer(k).mIsOut || mGame.getDefended(k) < 0 || mGame.getDefended(k) == mMe)
						continue;
					add(Say::DEFENDED, k, -1);
					phrases.mList.back().mExtra = (int8)mGame.getDefended(k);
				}
			};
			const auto addOld = [&]()
			{
				const Capsule* const reported = mGame.getReported();
				if (nullptr != reported && reported->mIsOld)
					add(Say::OLDONE, reported->mWho);
			};
			const auto addSheriff = [&]()
			{
				// Maybe it was their own fault
				const Capsule* const reported = mGame.getReported();
				if (mGame.hasRoles() && nullptr != reported && !reported->mIsOld)
					add(Say::BADSHERIFF, reported->mWho);
			};
			const auto addArrest = [&]()
			{
				// The one in the capsule was a spy. Or that's what they say
				const Capsule* const reported = mGame.getReported();
				if (me.mArrested >= 0)
					add(Say::ARRESTED, me.mArrested);
				else if (lies && mGame.hasRoles() && nullptr != reported && !reported->mIsOld)
					add(Say::ARRESTED, reported->mWho);
			};
			const auto addMixUps = [&]()
			{
				// Whoever has blamed somebody can take that back at any time
				int who = -1;
				for (const Line& line : mGame.getLines())
				{
					if (line.mFrom == mMe && line.mWho >= 0 && line.mWho != mMe && isAccusation(line.mSay) && !mGame.getPlayer(line.mWho).mIsOut)
						who = line.mWho;
				}
				if (who < 0)
					return;
				add(Say::MIXEDUP, who);
				if (mGame.hasRoles())
					add(Say::WASMORPH, who);
				add(Say::BOLD);
			};
			const auto addElsewhere = [&]()
			{
				// Nothing has happened where they've been
				if (mGame.isAboutCapsule() && mMyRoom >= 0 && mMyRoom != mGame.getMeetingPlace())
					add(Say::NOBODYTHERE, -1, mMyRoom);
			};
			const auto wasByCapsule = [&](int who)
			{
				if (!mGame.isAboutCapsule() || who < 0 || who == mMe || who == mGame.getCaller() || mGame.getPlayer(who).mIsOut)
					return false;
				for (const Note& note : mGame.getNotes(mMe, who))
				{
					if (note.mRoom == mGame.getMeetingPlace() && note.mTick + 25 * TICKS > mGame.getMeetingTick())
						return true;
				}
				return false;
			};
			const auto addPresses = [&](int who, size_t most)
			{
				// They were there! What they haven't been told yet comes first
				size_t count = 0;
				for (const Say say : { Say::INROOM, Say::STOODBY, Say::NOREPORT, Say::ONLYYOU, Say::WALKEDOFF, Say::FRESH, Say::WHATDOING })
				{
					bool isSaid = false;
					for (const Line& line : mGame.getLines())
						isSaid = isSaid || (line.mFrom == mMe && line.mSay == say && line.mWho == who);
					if (!isSaid && count++ < most)
						add(say, who);
				}
			};
			const auto addConclusions = [&](int who, size_t most)
			{
				// Two and two together
				size_t count = 0;
				for (const Say say : mGame.getConclusions(mMe, who))
				{
					bool isSaid = false;
					for (const Line& line : mGame.getLines())
						isSaid = isSaid || (line.mFrom == mMe && line.mSay == say && line.mWho == who);
					if (isSaid || count++ >= most)
						continue;
					add(say, who);
					if (say == Say::LASTWITH)
						phrases.mList.back().mExtra = (int8)mGame.getVictimOf();
				}
			};
			const auto addOnCams = [&](int who)
			{
				// Seen from far away. And if it was THAT, it comes first
				if (mGame.getCamSight(mMe, who) >= 0)
					add(Say::CAMKILL, who, mGame.getCamSight(mMe, who));
				const std::vector<Note>& notes = mGame.getNotes(mMe, who);
				if (!notes.empty() && notes.back().mByCam)
					add(Say::ONCAMS, who, notes.back().mRoom);
			};
			const auto addLog = [&](bool withLies)
			{
				// The machines are witnesses, too. Spies can only hope that nobody checks
				int seconds = 0;
				const int room = mGame.getLogged(mMe, seconds);
				const bool isThere = std::any_of(phrases.mList.begin(), phrases.mList.end(), [](const Line& line) { return line.mSay == Say::LOGGED; });
				if (!isThere && (room >= 0 || (withLies && lies && mMyRoom >= 0)))
				{
					add(Say::LOGGED, -1, (room >= 0) ? room : mMyRoom);
					phrases.mList.back().mExtra = (int8_t)((room >= 0) ? seconds : 8);
				}
			};
			const auto addAlibi = [&]()
			{
				// Better not tell where they've really been? Then somewhere that nobody can say anything against
				if (!lies || mMyRoom < 0 || mGame.getClaim(mMe) >= 0)
					return;
				if (!mGame.isAboutCapsule() || (mMyRoom != mGame.getMeetingPlace() && !mGame.isCloseToIt(mMyRoom)))
					return;
				const int room = mGame.getGoodAlibi(mMe, mMyRoom);
				if (room >= 0)
					add(Say::WHERE, -1, room);
			};
			const auto addExcuses = [&](int from)
			{
				addLog(true);
				// First of all what the others can't deny
				if (mGame.isAboutCapsule() && mGame.getCaller() == mMe)
					add(Say::NOTSELF);
				addOld();
				if (mGame.isAboutCapsule() && mGame.getCaller() != mMe)
				{
					add(Say::DIDNTSEE);
					add(Say::ABOUTTO);
					addSheriff();
					if (hasVent(mGame.getMeetingPlace()))
						add(Say::THROUGHVENT);
					add(Say::FORHELP);
				}
				if (mGame.hasWatched(mMe) || lies)
					add(Say::WATCHING, -1, (mMyRoom == getLookout().mScopeRoom) ? mMyRoom : getLookout().mCamsRoom);
				if (mGame.wasDark())
					add(Say::DARK);
				if (mGame.wasBroken())
				{
					add(Say::REPAIR);
					add(Say::TOOLATE);
				}
				if (from >= 0)
				{
					add(Say::FRAMED, from);
					if (!mGame.getNotes(mMe, from).empty())
						add(Say::SPARED, from);
				}
				for (Say say : { Say::COINCIDENCE, Say::CHECKME, Say::FLED, Say::LOST })
					add(say);
			};
			const auto addDetective = [&](int from)
			{
				if (mGame.hasRoles() && (lies || me.mRole == Role::DETECTIVE))
					add(Say::REALDET, from);
			};
			const auto addSlip = [&](Say say)
			{
				// Somewhere else than they've said. Here, or wherever they want
				const int claim = mGame.getClaim(mMe);
				if (claim < 0)
					return;
				if (claim != mMyRoom)
				{
					add(say, -1, mMyRoom);
					phrases.mList.back().mExtra = (int8_t)claim;
				}
				if (say == Say::CORRECT)
					add(say);
			};
			const auto addFindings = [&]()
			{
				int way = -1;
				const Say trace = mGame.getTrace(mMe, way);
				if (trace != Say::NONE)
				{
					add(trace, -1, way);
					if (trace != Say::CLUEAGE)
						add(Say::CLUEAGE);
				}
				else if (lies && mGame.hasRoles() && mGame.isAboutCapsule())
				{
					add(Say::CLUEWAY, -1, mMyRoom);
					add(Say::CLUEVENT);
				}
				if (me.mRole == Role::HUNTSMAN && me.mHasProof && !mGame.getPlayer(me.mPrey).mIsOut)
					add(Say::PROOF, me.mPrey);
				for (int k = 0; k < mGame.getNumPlayers(); ++k)
				{
					int room = -1;
					if (k != mMe && !mGame.getPlayer(k).mIsOut && mGame.knowsFake(mMe, k, room) && getMap().hasRoom(room))
						add(Say::ILLUSION, k, room);
				}
				if (me.mRole == Role::DETECTIVE && me.mFindingWho >= 0 && !mGame.getPlayer(me.mFindingWho).mIsOut)
					add((me.mFinding == 2) ? Say::CULPRIT : Say::CLEARED, me.mFindingWho);
				else if (lies && mGame.hasRoles())
				{
					add(Say::CULPRIT);
					add(Say::CLEARED);
					add(Say::ILLUSION, -1, mMyRoom);
				}
			};
			const auto addVentTrips = [&](int about, size_t most)
			{
				// First here, and then there, with a vent between the two
				size_t count = 0;
				for (int pass = 0; pass < 2; ++pass)
				{
					for (int k = 0; k < mGame.getNumPlayers() && count < most; ++k)
					{
						int before = -1;
						int after = -1;
						bool isFast = false;
						if (k == mMe || (about >= 0 && k != about) || mGame.getPlayer(k).mIsOut || !mGame.findVentTrip(mMe, k, before, after, isFast) || isFast != (pass == 0))
							continue;
						add(Say::VENTJUMP, k, after);
						phrases.mList.back().mExtra = (int8_t)before;
						++count;
					}
				}
			};
			const auto addNotInThere = [&](int about, size_t most)
			{
				// "We were in there, and we didn't see you!" Only for those who've really been there, or lie anyway
				size_t count = 0;
				for (int k = 0; k < mGame.getNumPlayers() && count < most; ++k)
				{
					int other = -1;
					if (k == mMe || (about >= 0 && k != about) || mGame.getPlayer(k).mIsOut || mGame.getClaim(k) < 0)
						continue;
					if (!mGame.canDeny(mMe, k, other) && !(lies && about >= 0))
						continue;
					add(Say::NOTINTHERE, k, mGame.getClaim(k));
					phrases.mList.back().mExtra = (int8_t)other;
					++count;
				}
			};
			const auto addExhibits = [&](size_t most, bool withBlank = true)
			{
				// Whose story doesn't fit what's in the notes
				size_t count = 0;
				for (int k = 0; k < mGame.getNumPlayers() && count < most; ++k)
				{
					const int room = (k != mMe && !mGame.getPlayer(k).mIsOut) ? mGame.getContradiction(mMe, k) : -1;
					if (room < 0)
						continue;
					add(Say::EXHIBIT, k, room);
					phrases.mList.back().mExtra = (int8_t)mGame.getClaim(k);
					++count;
				}
				if (count == 0 && lies && withBlank)
					add(Say::EXHIBIT);
			};
			const auto addAll = [&](std::initializer_list<Say> list)
			{
				for (Say say : list)
					add(say);
			};

			const auto addOpinions = [&]()
			{
				// After he has rapped. Once is enough
				const std::vector<Line>& lines = mGame.getLines();
				if (!mGame.hasRapped() || std::any_of(lines.begin(), lines.end(), [&](const Line& line) { return line.mSay == Say::OPINION && line.mFrom == mMe; }))
					return;
				for (int k = (mGame.getRap().mVictim == mMe) ? 0 : 1; k < 4; ++k)
				{
					add(Say::OPINION);
					phrases.mList.back().mExtra = (int8_t)((k == 0) ? (int)mGame.getRap().mTrack : (wawaraps::NUM_TRACKS + (int)((lines[0].mTick + (uint32)k * 5) % wawaraps::NUM_REVIEWS)));
				}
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
				addOnCams(who);
				if (note.mHeading >= 0 && note.mHeading != note.mRoom)
					add(Say::HEADING, who, note.mHeading);
				else
					add(note.mWorked ? Say::SEENWORK : Say::SAW, who, note.mRoom);
			};
			const auto addCompany = [&](size_t most)
			{
				// All of them at once, if there's more than one
				const uint32 company = mGame.getCompany(mMe, mMyRoom);
				if ((company & (company - 1)) != 0)
				{
					add(Say::WITHALL, -1, mMyRoom);
					phrases.mList.back().mCompany = company;
				}
				for (size_t k = 0; k < seen.size() && k < most && getAgo(seen[k]) < 14 * TICKS; ++k)
					add(Say::WITH, seen[k], mGame.getNotes(mMe, seen[k]).back().mRoom);
			};

			switch (group)
			{
				case -1:			// Only the ideas, whether somebody's asked something or not
				case 0:
				{
					phrases.mTitle = "ANSWER";
					const Line* question = &mQuestion;
					if (mQuestion.mFrom < 0 || group < 0)
					{
						// Nobody's waiting for an answer: then what they know that would help everybody right now, the best of it first
						phrases.mTitle = "IDEAS";
						if (me.mIsOut || mGame.getPhase() != Phase::TALKING)
							break;
						if (me.mRole == Role::DETECTIVE)
							addFindings();
						if (me.mArrested >= 0)
							addArrest();
						const int topic = getMostAccused();
						for (size_t k = 0; k < seen.size(); ++k)
						{
							if (mGame.getCamSight(mMe, seen[k]) >= 0)
								add(Say::CAMKILL, seen[k], mGame.getCamSight(mMe, seen[k]));
						}
						if (topic >= 0 && topic != mMe && !mGame.getPlayer(topic).mIsOut)
						{
							// Do they know something about the one it's all about?
							if (mGame.hasRoles() && mGame.findSplit(topic).mStrength > 0)
								add(Say::TWOPLACES, topic, mMyRoom);
							addExhibits(1, false);
							addConclusions(topic, 1);
							const bool isSeen = (std::find(seen.begin(), seen.end(), topic) != seen.end() && getAgo(topic) < 40 * TICKS);
							if (wasByCapsule(topic))
								add(Say::NEAR, topic);
							else if (isSeen)
							{
								addSeen(topic);
								if (mGame.isAboutCapsule() && getAgo(topic) < 25 * TICKS)
									add(Say::LEAVEALONE, topic);
							}
							else
								add(Say::ASK_DOING, topic, mGame.getMeetingPlace());
						}
						else
							addExhibits(1, false);
						for (size_t k = 0, count = 0; k < seen.size() && count < 2; ++k)
						{
							if (seen[k] == topic)
								continue;
							const size_t before = phrases.mList.size();
							addConclusions(seen[k], 1);
							if (wasByCapsule(seen[k]))
								add(Say::NEAR, seen[k]);
							count += (phrases.mList.size() > before) ? 1 : 0;
						}
						// Has somebody told two different stories?
						const std::vector<Line>& lines = mGame.getLines();
						for (size_t k = 0, count = 0; k < lines.size() && count < 2; ++k)
						{
							const auto isStory = [](const Line& line) { return line.mFrom >= 0 && line.mPlace >= 0 && (line.mSay == Say::WHERE || line.mSay == Say::ALONE || line.mSay == Say::WORKING || line.mSay == Say::WITH || line.mSay == Say::HARDALIBI); };
							if (!isStory(lines[k]) || lines[k].mFrom == mMe || mGame.getPlayer(lines[k].mFrom).mIsOut)
								continue;
							for (size_t n = 0; n < k; ++n)
							{
								if (isStory(lines[n]) && lines[n].mFrom == lines[k].mFrom && !mGame.canHaveWalked(lines[n].mPlace, lines[k].mPlace, 5 * TICKS))
								{
									add(Say::CHANGED, lines[k].mFrom);
									++count;
									break;
								}
							}
						}
						// Where they've been, if they haven't told yet. And who's kept quiet so far?
						if (mGame.getClaim(mMe) < 0)
						{
							addAlibi();
							addCompany(1);
							add(Say::WHERE, -1, mMyRoom);
						}
						for (int k = 0, count = 0; k < mGame.getNumPlayers() && count < 2 && mGame.isAboutCapsule(); ++k)
						{
							const int who = (k + mGame.getCaller() + 1) % mGame.getNumPlayers();
							if (who == mMe || mGame.getPlayer(who).mIsOut || std::any_of(lines.begin(), lines.end(), [&](const Line& line) { return line.mFrom == who || (line.mWho == who && line.mSay == Say::ASK); }))
								continue;
							add(Say::ASK, who);
							++count;
						}
						for (size_t k = 0; k < seen.size() && k < 2; ++k)
						{
							if (seen[k] != topic)
								addSeen(seen[k]);
						}
						if (topic >= 0 && topic != mMe)
							add(Say::AGREE, topic);
						else if (topic < 0)
							add(Say::SKIP);
						break;
					}
					if (mGame.getCornered() == mMe && !mGame.isShowdown())
						addHard();
					const int from = question->mFrom;
					const int place = (question->mPlace >= 0) ? question->mPlace : mMyRoom;
					if (isStepIn(*question))
					{
						// It's between two others: for one of them, for the other one, or neither
						const int who = question->mWho;
						phrases.mTitle = "STEP IN";
						const auto addBetween = [&](Say say, int about, int other)
						{
							add(say, about);
							phrases.mList.back().mExtra = (int8_t)other;
						};
						if (mGame.hasRoles() && mGame.getCornered() == who)
							add(Say::JESTERTRAP, who);
						add(Say::LEAVEALONE, who);
						addOnCams(who);
						addConclusions(who, 2);
						if (wasByCapsule(who))
							addPresses(who, 1);
						add(Say::SUSPECT, who);			// Two against one!
						add(Say::SUSPECT, from);			// Or the one who's so loud
						addSheriff();
						if (const int room = mGame.getContradiction(mMe, who); room >= 0)
						{
							add(Say::EXHIBIT, who, room);
							phrases.mList.back().mExtra = (int8_t)mGame.getClaim(who);
						}
						addBetween(Say::ONEOFTWO, who, from);
						addBetween(Say::BOTHSPIES, who, from);
						addBetween(Say::REVENGE, from, who);
						if (wasByCapsule(who))
							addPresses(who, 6);
						add(Say::STIRUP);
						add(Say::BET, who);
						add(Say::LIAR, who);
						add(Say::ASK_DOING, who, mGame.getMeetingPlace());
						add(Say::VOTEFOR, who);
						add(Say::WRONGONE, who);
						add(Say::HEAROUT, who);
						add(Say::VOUCH, who);
						add(Say::ALLONONE, who);
						add(Say::VOTEME, who);
						if (mGame.hasRoles() && mGame.getCornered() != who)
							add(Say::JESTERTRAP, who);
						add(Say::DOUBT, who);
						if (std::find(seen.begin(), seen.end(), who) != seen.end())
							addSeen(who);
						add(Say::AGREE, who);
						add(Say::BACK, from);
						add(Say::WATCH, who);
						add(Say::ASK_EVIDENCE, from);
						addDetective(from);
						add(Say::PROVEIT, from);
						add(Say::LIAR, from);
						add(Say::ENOUGH);
						add(Say::STAYOUT);
						break;
					}
					const size_t numFirst = phrases.mList.size();
					// Whatever there is against them, ready to be said. And if there's nothing, it looks just the same
					for (const Line& piece : mGame.getEvidence(mMe, from))
					{
						bool isKnown = false;
						for (const Line& line : mGame.getLines())
							isKnown = isKnown || (line.mFrom == mMe && line.mSay == piece.mSay && line.mPlace == piece.mPlace);
						if (!isKnown)
							phrases.mList.push_back(piece);
					}
					if (!isPressing(question->mSay))
					{
						addConclusions(from, 2);
						if (wasByCapsule(from))
							addPresses(from, 2);
					}
					const auto getMyReplies = [&](Line line)
					{
						const bool isLong = (line.mDepth >= 5);
						line.mDepth = 0;
						std::vector<Say> replies = mGame.getReplies(mMe, line);
						// Only what's true and makes sense, and all the rest for those who have to lie
						const auto first = std::stable_partition(replies.begin(), replies.end(), [&](Say say) { return mGame.doesFit(mMe, line, say); });
						if (first != replies.begin() && !lies)
							replies.erase(first, replies.end());
						std::stable_sort(replies.begin(), replies.end(), [&](Say a, Say b) { return mGame.rateReply(mMe, line, a) > mGame.rateReply(mMe, line, b); });
						if (isLong)
						{
							// It's been going on for a while
							for (const Say say : { Say::WHATEVER, Say::FAIRPOINT })
							{
								if (std::find(replies.begin(), replies.end(), say) == replies.end())
									replies.push_back(say);
							}
						}
						return replies;
					};
					// Not if somebody's nice
					const bool isNice = (question->mWho == mMe && n3ds::spygame::isNice(question->mSay));
					const std::vector<Say> comebacks = isNice ? std::vector<Say>() : getMyReplies(*question);
					if (me.mArrested >= 0)
						addArrest();
					if (from >= 0 && question->mPlace >= 0 && question->mPlace == mGame.getClaim(from))
						addNotInThere(from, 1);
					const size_t numBefore = phrases.mList.size();
					if (question->mWho == mMe && (isAccusation(question->mSay) || question->mSay == Say::PROVEIT || question->mSay == Say::NOBODYSAW || question->mSay == Say::NOTREALME || question->mSay == Say::CONVENIENT || question->mSay == Say::TOOEASY))
						addLog(false);
					if (isBetweenTwo(question->mSay) && question->mWho >= 0)
					{
						// Me or somebody else? Then it's about them
						const int other = (question->mWho == mMe) ? (int)question->mExtra : question->mWho;
						if (other >= 0 && other != mMe && other != from && other < mGame.getNumPlayers() && !mGame.getPlayer(other).mIsOut)
						{
							addOnCams(other);
							addConclusions(other, 1);
							if (wasByCapsule(other))
								addPresses(other, 1);
							add(Say::SUSPECT, other);
							if (std::find(seen.begin(), seen.end(), other) != seen.end())
								addSeen(other);
						}
					}
					// "Yes!" is hardly ever a good idea when it's an accusation
					const bool isYesLater = (question->mWho == mMe && isAccusation(question->mSay));
					const auto addYesOrNo = [&]()
					{
						if (canBeYesOrNo(*question))
						{
							add(isYesLater ? Say::NO : Say::YES, from);
							add(isYesLater ? Say::YES : Say::NO, from);
						}
					};
					if (!isYesLater)
						addYesOrNo();
					for (const Say say : comebacks)
					{
						if (say == Say::CORRECT || say == Say::EARLIER)
							addSlip(say);
						else if (say == Say::REALDET)
							addDetective(from);
						else if (say == Say::NOCLUES)
						{
							if (!mGame.isAnyoneLocked())
								add(say, from);
						}
						else if (say == Say::MYJOB)
							addJobs(4);
						else if (say == Say::THROUGHVENT || say == Say::NOTSELF || say == Say::ABOUTTO || say == Say::FORHELP || say == Say::DIDNTSEE)
						{
							if (mGame.isAboutCapsule() && (say == Say::NOTSELF) == (mGame.getCaller() == mMe) && (say != Say::THROUGHVENT || hasVent(mGame.getMeetingPlace())))
								add(say);
						}
						else if (say == Say::LOCKEDIN)
							addLocked();
						else if (say != Say::MIDJOB)
						{
							add(say, from, place);
							if (say == Say::JOBSDONE)
								phrases.mList.back().mExtra = (int8_t)mGame.getJobsToTell(mMe);
						}
					}
					if (isYesLater)
						addYesOrNo();
					// What answers it comes first, and then whatever else there is against them
					std::rotate(phrases.mList.begin() + (std::ptrdiff_t)numFirst, phrases.mList.begin() + (std::ptrdiff_t)numBefore, phrases.mList.end());
					if (me.mRole == Role::DETECTIVE)
					{
						// What they've found out is the best answer there is, if it's about that. Otherwise it's still close by
						const size_t numAll = phrases.mList.size();
						addFindings();
						const bool isAboutIt = (me.mFindingWho >= 0 && (question->mWho == me.mFindingWho || from == me.mFindingWho)) || question->mSay == Say::ASK_EVIDENCE || question->mSay == Say::ASK_PROOF || question->mSay == Say::ASK_THINK || question->mSay == Say::ASK_WHY || question->mSay == Say::ASK_LAST || question->mSay == Say::ASK_WHO || question->mSay == Say::ASK_ROLE;
						const size_t position = std::min(numAll, isAboutIt ? numFirst : (numFirst + 3));
						std::rotate(phrases.mList.begin() + (std::ptrdiff_t)position, phrases.mList.begin() + (std::ptrdiff_t)numAll, phrases.mList.end());
					}
					if (!comebacks.empty() && (question->mWho != mMe || isComeback(question->mSay)))
						break;				// (Those to everybody don't have a name in them)
					switch (question->mSay)
					{
						case Say::ASK:
							addAlibi();
							add(Say::WHERE, -1, mMyRoom);
							addLog(false);
							add(Say::WORKING, -1, mMyRoom);
							addLocked();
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
						case Say::ASK_EVIDENCE:
							addFindings();
							addChaser();
							addVentTrips(-1, 2);
							addNotInThere(-1, 2);
							addExhibits(2);
							for (size_t k = 0; k < seen.size() && k < 2; ++k)
								addSeen(seen[k]);
							add(Say::WITNESS);
							add(Say::VENTED);
							add(Say::TAMPER);
							add(Say::NOPROOF);
							add(Say::FEELING);
							add(Say::TAKEBACK, from);
							break;
						case Say::CULPRIT:
							add(Say::DENY);
							addCompany(2);
							add(Say::LIAR, from);
							addExcuses(from);
							add(Say::TRUSTME);
							break;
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
						case Say::ASK_TWICE:
							for (size_t k = 0; k < seen.size() && k < 3; ++k)
								add(Say::TWICE, seen[k]);
							add(Say::TWICE);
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
						case Say::EXHIBIT:
						case Say::BEFORE:
						case Say::METHERE:
						case Say::NOVENT:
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
							if (question->mSay == Say::LIAR)
							{
								addSlip(Say::CORRECT);
								addSlip(Say::EARLIER);
								add(Say::HONEST, from);
								add(Say::SORRY);
							}
							add(Say::DENY);
							add(Say::LIAR, from);
							addCompany(2);
							addExcuses(from);
							add(Say::ASK_WHY, from);
							add(Say::TRUSTME);
							break;
						case Say::ALWAYS:
							add(Say::HABITJOB, -1, place);
							add(Say::HABITWAY, -1, place);
							add(Say::HABITLIKE, -1, place);
							add(Say::HABITYOU, from);
							addJobs(2);
							addCompany(2);
							addExcuses(from);
							add(Say::LIAR, from);
							add(Say::DENY);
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
						case Say::CLEARED:
						case Say::WRONGONE:
						case Say::ALLONONE:
						case Say::VOTEME:
						case Say::FINDER:
						case Say::HEAROUT:
						case Say::LEAVEALONE:
						case Say::JESTERTRAP:
						case Say::FAIRPOINT:
						case Say::TAKEBACK:
						case Say::MIXEDUP:
						case Say::WASMORPH:
						case Say::MAYBEMORPH:
						case Say::TWICE:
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
					addMixUps();			// Always possible
					break;
				}
				case 1:
					phrases.mTitle = "ABOUT ME";
					if (mGame.getCornered() == mMe)
						addHard();
					addArrest();
					addAlibi();
					add(Say::WHERE, -1, mMyRoom);
					addLocked();
					addCompany(1);
					addLog(false);
					addJobs(2);
					addMixUps();
					addRoles(1);
					addElsewhere();
					addAll({ Say::WHERE, Say::WITH, Say::ALONE, Say::WORKING, Say::PASSING, Say::CAMEFROM, Say::GOINGTO, Say::SAWNOBODY, Say::TRUSTME });
					addSlip(Say::EARLIER);
					addSlip(Say::CORRECT);
					addExcuses(-1);
					if (mGame.getJobsToTell(mMe) > 0)
					{
						add(Say::JOBSDONE);
						phrases.mList.back().mExtra = (int8_t)mGame.getJobsToTell(mMe);
						add(Say::BARMOVED);
					}
					if (lies)
						add(Say::CONFESS);
					addAll({ Say::FRAMED, Say::SPARED, Say::HONEST, Say::SORRY, Say::WASNTME, Say::REGRET, Say::SHOWYOU, Say::MIXEDUP, Say::BOLD });
					if (mGame.hasRoles())
					{
						if (mGame.findSplit(mMe, mMyRoom).mStrength > 0)
							add(Say::NOTBOTH, -1, mMyRoom);
						addAll({ Say::NOTREALME, Say::WASMORPH, Say::TWICE });
					}
					addRoles(NUM_CREW_ROLES);			// Or somebody else entirely
					break;
				case 2:
					phrases.mTitle = "I SAW";
					if (mGame.getCornered() != mMe)
						addHard();
					addFindings();
					addChaser();
					addVentTrips(-1, 2);
					addNotInThere(-1, 2);
					addExhibits(3);
					for (size_t k = 0; k < seen.size() && k < 3; ++k)
						addSeen(seen[k]);
					addVictims(Say::LASTSEEN);
					if (me.mTracks >= 0 && !mGame.getPlayer(me.mTracks).mIsOut && !mGame.getNotes(mMe, me.mTracks).empty())
						add(Say::TRACKED, me.mTracks, mGame.getNotes(mMe, me.mTracks).back().mRoom);
					if (me.mRole == Role::SCIENTIST)
						add(Say::SCAN);
					if (mGame.hasWatched(mMe) || lies)
						add(Say::WATCHING, -1, (mMyRoom == getLookout().mScopeRoom) ? mMyRoom : getLookout().mCamsRoom);
					addAll({ Say::WITNESS, Say::CAMKILL, Say::VENTED, Say::TAMPER, Say::ONCAMS, Say::CHASED, Say::SAW, Say::JUSTBEFORE, Say::HEADING, Say::NEAR, Say::NOBODY });
					break;
				case 3:
				{
					// What there is against somebody comes first, and then what always works
					phrases.mTitle = "ACCUSE";
					if (mGame.getCornered() != mMe)
						addHard();
					addChaser();
					addExhibits(2, false);
					for (size_t k = 0; k < seen.size(); ++k)
					{
						if (mGame.getCamSight(mMe, seen[k]) >= 0)
							add(Say::CAMKILL, seen[k], mGame.getCamSight(mMe, seen[k]));
					}
					for (size_t k = 0, count = 0; k < seen.size() && count < 2; ++k)
					{
						const size_t before = phrases.mList.size();
						addConclusions(seen[k], 2);
						count += (phrases.mList.size() > before) ? 1 : 0;
					}
					const int caller = mGame.getCaller();
					const bool isCallerThere = (caller != mMe && !mGame.getPlayer(caller).mIsOut);
					for (size_t k = 0, count = 0; k < seen.size() && count < 2 && mGame.isAboutCapsule(); ++k)
					{
						if (seen[k] == caller || getAgo(seen[k]) > 25 * TICKS || mGame.getNotes(mMe, seen[k]).back().mRoom != mGame.getMeetingPlace())
							continue;
						bool isSaid = false;
						for (const Line& line : mGame.getLines())
							isSaid = isSaid || (line.mFrom == mMe && line.mWho == seen[k] && (line.mSay == Say::NEAR || isPressing(line.mSay)));
						if (!isSaid)
							add(Say::NEAR, seen[k]);
						addPresses(seen[k], isSaid ? 4 : 1);			// And don't let go
						++count;
					}
					const int most = getMostAccused();
					if (most >= 0)
						add(Say::AGREE, most);
					if (mGame.getMisleader() >= 0 && mGame.getMisleader() != mMe)
						add(Say::MISLED, mGame.getMisleader());
					addAll({ Say::SUSPECT, Say::LIAR });
					if (mGame.isAboutCapsule() && isCallerThere)
						add(Say::SELFREPORT, caller);
					if (mGame.isAboutCapsule())
						addAll({ Say::INROOM, Say::STOODBY, Say::NOREPORT, Say::WALKEDOFF, Say::WHATDOING, Say::ONLYYOU, Say::FRESH, Say::YOUTOO });
					if (mGame.wasFast())
						add(Say::FASTONE);
					if (mGame.wasDark())
						add(Say::INTHEDARK);
					if (mGame.wasBroken())
						add(Say::NOHELP);
					if (mGame.getVictimOf() >= 0)
					{
						add(Say::LASTWITH);
						phrases.mList.back().mExtra = (int8)mGame.getVictimOf();
						addAll({ Say::LEFTUS, Say::ONLYLEFT });
					}
					addAll({ Say::PROOF, Say::BET, Say::SAWYOU, Say::EXHIBIT, Say::NOTWITHME, Say::CHANGED, Say::CHASED, Say::STALKS, Say::QUICK, Say::LAZY, Say::ALWAYS, Say::NOTYOU, Say::AGREE, Say::QUIET, Say::FAKEWORK, Say::MARINATE, Say::NERVOUS, Say::THIRDSPY, Say::COVERS, Say::ODD, Say::FRAMED });
					if (mGame.hasRoles())
						addAll({ Say::JESTERISH, Say::CONVENIENT });
					break;
				}
				case 4:
				{
					phrases.mTitle = "DEFEND";
					if (mGame.hasRoles() && mGame.getCornered() >= 0 && mGame.getCornered() != mMe)
						add(Say::JESTERTRAP, mGame.getCornered());
					const int most = getMostAccused();
					if (most >= 0)
					{
						if (!mGame.getNotes(mMe, most).empty())
							add(Say::WASWITHME, most);
						add(Say::WRONGONE, most);
					}
					if (mGame.isAboutCapsule())
					{
						if (mGame.getCaller() == mMe)
							add(Say::NOTSELF);
						else if (!mGame.getPlayer(mGame.getCaller()).mIsOut)
							add(Say::FINDER, mGame.getCaller());
					}
					addArrest();
					addOld();
					addSheriff();
					if (mGame.isAboutCapsule())
						add(Say::NOBODYTHERE);
					addAll({ Say::VOUCH, Say::HARDCLEAR, Say::WASWITHME, Say::DENY, Say::DOUBT, Say::WRONGONE, Say::ALLONONE, Say::VOTEME, Say::ITRUST, Say::SEENWORK, Say::BACK, Say::TOOFAR, Say::HEAROUT, Say::CONVINCED, Say::GRATEFUL });
					if (mGame.hasRoles())
					{
						for (int k = 0; k < mGame.getNumPlayers(); ++k)
						{
							if (k != mMe && !mGame.getPlayer(k).mIsOut && mGame.findSplit(k).mStrength > 0)
								add(Say::TWOPLACES, k, mMyRoom);
						}
						addAll({ Say::NOTREALME, Say::TWICE, Say::MAYBEMORPH, Say::JESTERTRAP, Say::VOTEDARE });
					}
					break;
				}
				case 5:
					phrases.mTitle = "ASK ONE";
					{
						// Who has been so sure?
						int sure = -1;
						for (const Line& line : mGame.getLines())
							sure = (line.mFrom != mMe && line.mFrom >= 0 && !mGame.getPlayer(line.mFrom).mIsOut && (line.mSay == Say::PROOF || line.mSay == Say::CULPRIT || line.mSay == Say::CLEARED || line.mSay == Say::WITNESS || line.mSay == Say::BET)) ? line.mFrom : sure;
						if (sure >= 0)
							add(Say::ASK_EVIDENCE, sure);
					}
					addAll({ Say::ASK, Say::ASK_WHO, Say::ASK_SEEN, Say::ASK_JOB, Say::ASK_THINK, Say::ASK_WHY, Say::ASK_EVIDENCE, Say::WHICHONE, Say::ASK_YOU, Say::ASK_SAWME, Say::ASK_WAY, Say::ASK_DOING, Say::ASK_TRUST, Say::ASK_ME, Say::LASTCHANCE });
					if (mGame.hasRoles())
						add(Say::ASK_ROLE);
					break;
				case 6:
					phrases.mTitle = "ASK ALL";
					addAll({ Say::ASK_VOTE, Say::ASK_PROOF, Say::ASK_CAMS });
					addVictims(Say::ASK_LAST);
					addAll({ Say::ASK_ALL, Say::ASK_PLACE, Say::ASK_SKIP });
					if (mGame.hasRoles())
						addAll({ Say::ASK_TWICE, Say::ASK_ROLES });
					break;
				case WAWARIO_GROUP:
				{
					// What to tell him, no matter what the others are talking about
					phrases.mTitle = "WAWARIO";
					if (!isWawarioTalking())
						break;
					addOpinions();
					for (const int k : mGame.getWawarioTalks())
					{
						add(Say::WAWARIO);
						phrases.mList.back().mExtra = (int8_t)k;
					}
					break;
				}
				default:  phrases.mTitle = "PLANS";		addAll({ Say::VOTEFOR, Say::SKIP, Say::DONTSKIP, Say::BIGBRAIN, Say::STAY, Say::PAIRS, Say::MEETAT, Say::JOBSFIRST, Say::WATCH, Say::CALM, Say::ROBOTNIK, Say::JOKE });  break;
			}
			if (group == 0 && mQuestion.mFrom >= 0 && mGame.getCornered() == mMe && mGame.isShowdown())
			{
				// After what fits: what can be proven
				addHard();
			}
			if (group <= 1)
			{
				// Nobody wants to hear the same thing again
				std::stable_partition(phrases.mList.begin(), phrases.mList.end(), [&](const Line& phrase)
				{
					const std::vector<Line>& lines = mGame.getLines();
					return std::none_of(lines.begin(), lines.end(), [&](const Line& line) { return line.mFrom == mMe && line.mSay == phrase.mSay && line.mPlace == phrase.mPlace && line.mWho == phrase.mWho; });
				});
			}
			return phrases;
		}

		Line Show::getPhrase() const
		{
			const Phrases phrases = getShown(mGroup);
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
			if (line.mSay == Say::EXHIBIT && line.mWho >= 0)
				line.mExtra = (int8_t)mGame.getClaim(line.mWho);
			return line;
		}

		void Show::nextStep()
		{
			const Line line = getPhrase();
			const Say say = line.mSay;
			if (say == Say::NONE)
			{
				if (line.mExtra > 0)
				{
					mShowsAllOf = mGroup;			// "More..."
					playSound(SFX_MOVE);
				}
				return;
			}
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
			if (mSayPause > 0.0f)
				return;								// Tapped twice
			if (!mGame.canSay(mMe))
			{
				playSound(SFX_WRONG);				// Not so fast
				return;
			}
			send(Command::SAY, line.mSay, line.mWho, (line.mSay == Say::MYROLE || line.mSay == Say::CLAIM || line.mSay == Say::WAWARIO || line.mSay == Say::OPINION) ? line.mExtra : line.mPlace);
			mShowsPhrases = true;				// The map only comes when it's asked for
			mIdleTime = 60.0f;					// Ready for the next question
			mSayPause = 0.6f;
			mStep = Step::PHRASE;
			mPhrase = 0;
			mShowsAllOf = -1;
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
			if (mGame.isWawarioAround() && ((mCursor == count && vertical < 0) || (mCursor > count && vertical > 0)))
			{
				mCursor = (mCursor == count) ? (count + 1) : count;		// He's between the others and nobody
				return;
			}
			for (row += vertical; row >= 0 && row < rows; row += vertical)
			{
				if (isGood(row * 2 + column) || isGood(row * 2 + 1 - column))
				{
					mCursor = isGood(row * 2 + column) ? (row * 2 + column) : (row * 2 + 1 - column);
					return;
				}
			}
			mCursor = (mGame.isWawarioAround() && vertical > 0) ? (count + 1) : count;
		}

		void Show::updateEmotes(const Board::Pick& pick)
		{
			// Only a Flicky has those
			if (hidKeysDown() & KEY_SELECT)
			{
				mMap->mShowsEmotes = !mMap->mShowsEmotes;
				playSound(SFX_MOVE);
			}
			else if (pick.mKind == Board::Pick::SWITCH)
				playSound(SFX_MOVE);
			else if (pick.mKind == Board::Pick::EMOTE)
			{
				send(Command::EMOTE, Say::NONE, -1, pick.mIndex);
				playSound(SFX_ACCEPT);
			}
		}

		void Show::renderEmote(int player, float x, float y, float alpha)
		{
			int age = 0;
			const Emote emote = mGame.getPlayer(mMe).mIsOut ? mGame.getEmote(player, age) : Emote::NONE;
			if (emote == Emote::NONE)
				return;
			const float in = std::min((float)age / 9.0f, 1.0f);
			const float scale = 0.3f + 0.7f * in + 0.35f * std::sin(in * 3.14159f);
			const float out = clamp((float)(EMOTE_TICKS - age) / 20.0f, 0.0f, 1.0f);
			const float shake = (emote == Emote::LAUGH || emote == Emote::ANGRY) ? std::sin((float)age * 0.9f) * 1.2f : 0.0f;
			emotes::draw(EngineMain::instance().getDrawer(), (int)emote, x + shake, y - (1.0f - out) * 8.0f + std::sin((float)age * 0.12f) * 1.5f, scale, alpha * out);
		}

		void Show::updateMeeting()
		{
			const uint32 pressed = hidKeysDown();
			const Player& me = mGame.getPlayer(mMe);
			const int count = mGame.getNumPlayers();
			if (mGame.isRapping())
			{
				const Board::Pick pick = mMap->takePick();
				if (mGame.isJudging() || mGame.getRap().mIsDecided)
				{
					// Those presses could still have been meant for the tomatoes, but that's the same opinion. A cheer never is
					const bool boos = (pressed & KEY_A) || pick.mKind == Board::Pick::BOO;
					const bool cheers = (pressed & KEY_X) || pick.mKind == Board::Pick::CHEER;
					if (mGame.isJudging() && mVerdict == 0 && (boos || cheers))
					{
						mVerdict = cheers ? 1 : -1;
						send(cheers ? Command::CHEER : Command::BOO, Say::NONE, -1, -1);
						playSound(cheers ? SFX_ACCEPT : SFX_WRONG);
					}
					return;
				}
				if ((pressed & KEY_A) || pick.mKind == Board::Pick::BOO)
				{
					mStage.throwTomato();
					playSound(SFX_THROWN);
					if (!mHasBooed && mGame.getRap().mTicks > Rap::GRAB_TICKS && ++mTomatoes >= 8)
					{
						mHasBooed = true;
						send(Command::BOO, Say::NONE, -1, -1);
					}
				}
				return;
			}
			if (mGame.getPhase() == Phase::TALKING)
			{
				// Back to what's been said before. It stays there, even if somebody says something
				const std::vector<int> chat = getChat();
				const size_t lines = chat.size();
				const int nonsense = (int)std::count_if(chat.begin(), chat.end(), [](int line) { return line < 0; });
				if (nonsense > mNonsenseLines)
				{
					playSound(SFX_CAPTURE);			// Bonk! Here he is again
					mShake = std::max(mShake, 0.25f);
				}
				mNonsenseLines = nonsense;
				if (mChatBack > 0 && lines > mChatLines)
					mChatBack += (int)(lines - mChatLines);
				mChatLines = lines;
				mChatBack = clamp(mChatBack + ((pressed & KEY_X) ? 3 : 0) - ((pressed & KEY_Y) ? 3 : 0), 0, std::max((int)lines - CHAT_ROWS, 0));
			}
			if (me.mIsOut)
			{
				updateEmotes(mMap->takePick());
				return;
			}
			if (mGame.getPhase() == Phase::VOTING)
			{
				const Board::Pick pick = mMap->takePick();
				if (pick.mKind == Board::Pick::SWAP)
				{
					send(Command::SWAP, Say::NONE, pick.mIndex % 100, pick.mIndex / 100);
					playSound(SFX_ACCEPT);
					return;
				}
				if (pick.mKind == Board::Pick::GUESS)
				{
					send(Command::GUESS, Say::NONE, pick.mIndex % 100, pick.mIndex / 100);
					playSound(SFX_ACCEPT);
					return;
				}
				if (mHasVoted || mGame.getVote(mMe) != Game::NO_VOTE)
				{
					if (pick.mKind == Board::Pick::SWITCH)
						playSound(SFX_MOVE);
					return;
				}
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
					case Board::Pick::WAWARIO:
						mCursor = count + 1;
						playSound(SFX_MOVE);
						break;
					case Board::Pick::SKIP:
						mCursor = count;
						playSound(SFX_MOVE);
						break;
					case Board::Pick::VOTE:
						votes = true;
						break;
					case Board::Pick::SWITCH:	playSound(SFX_MOVE);  break;
					case Board::Pick::WRONG:	playSound(SFX_WRONG);  break;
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
					send(Command::VOTE, Say::NONE, (mCursor >= count) ? Game::SKIP_VOTE : mCursor, (mCursor > count) ? 1 : -1);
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
			if (mGame.getCornered() != mLastCornered)
			{
				mLastCornered = mGame.getCornered();
				if (mLastCornered == mMe && mStep == Step::PHRASE)
				{
					mGroup = 1;
					mPhrase = 0;
					mShowsPhrases = true;
					playSound(SFX_ALARM);
				}
			}
			const Line* personal = mGame.getQuestion(mMe);
			Line open;
			if (nullptr == personal && mGame.isShowdown() && mGame.getCornered() == mMe)
			{
				// Everything they've said counts until there's an answer to it
				const std::vector<Line> accusations = mGame.getOpenAccusations(mMe);
				if (!accusations.empty())
				{
					open = accusations.front();
					personal = &open;
				}
			}
			const Line* question = (nullptr != personal) ? personal : mGame.getPlayer(mMe).mIsOut ? nullptr : mGame.getDispute(mMe);
			const bool isBusy = (mStep != Step::PHRASE || mIdleTime < 1.0f);
			if (nullptr == personal && (nullptr == question || nullptr != mGame.getRemark(mMe)) && !mGame.getPlayer(mMe).mIsOut)
			{
				// They've had the last word. There can be an answer to that, but nobody's waiting for it
				if (const Line* const remark = mGame.getRemark(mMe))
					question = remark;
			}
			if (nullptr == question)
			{
				if (mGroup == 0 && mQuestion.mFrom >= 0)
				{
					mPhrase = 0;
					mStep = Step::PHRASE;
					mSayPause = std::max(mSayPause, 0.35f);		// Now there's something else there
				}
				mQuestion = Line();
				if (mGroup == 0 && getPhrases(0).mList.empty())
					mGroup = 1;
			}
			else if (question->mTick != mQuestion.mTick && !(isBusy && mGroup == 0 && mQuestion.mFrom >= 0))		// Always what's been said last
			{
				mQuestion = *question;
				if (question->mPlace >= 0 && !isBusy)
					mPlace = question->mPlace;
			}
			if (mQuestion.mFrom >= 0 && nullptr != personal && mQuestion.mTick != mQuestionTick && !isBusy && !isStepIn(mQuestion))
			{
				mQuestionTick = mQuestion.mTick;
				mAsker = mQuestion.mFrom;
				mGroup = 0;
				mShowsAllOf = -1;
				mPhrase = 0;
				mSayPause = std::max(mSayPause, 0.35f);		// Not something else by accident
				mShowsPhrases = true;				// Ready to be tapped
			}

			if (mGroup == WAWARIO_GROUP && getPhrases(WAWARIO_GROUP).mList.empty())
			{
				mGroup = 1;
				mPhrase = 0;
				mStep = Step::PHRASE;
			}

			// What the stylus has tapped
			switch (pick.mKind)
			{
				case Board::Pick::SWITCH:
					mShowsPhrases = !mShowsPhrases;
					playSound(SFX_MOVE);
					return;
				case Board::Pick::TAB:
					if (!getPhrases(pick.mIndex).mList.empty())
					{
						mGroup = pick.mIndex;
						mPhrase = 0;
						mStep = Step::PHRASE;
						playSound(SFX_MOVE);
					}
					return;
				case Board::Pick::PHRASE:
					if (mStep == Step::PHRASE && pick.mIndex < (int)getShown(mGroup).mList.size())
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
			if (pressed & KEY_SELECT)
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
					const int phrases = (int)getShown(mGroup).mList.size();
					mPhrase = (mPhrase + vertical + phrases) % phrases;
					playSound(SFX_MOVE);
				}
			}
			else if (mShowsPhrases)
			{
				// In the order they're shown in
				const std::vector<int> choices = mMap->getChoices();
				int& chosen = (mStep == Step::WHO) ? mWho : mPlace;
				if ((sideways != 0 || vertical != 0) && !choices.empty())
				{
					const int number = (int)choices.size();
					const int columns = mMap->getChoiceColumns(number);
					int index = (int)(std::find(choices.begin(), choices.end(), chosen) - choices.begin()) % number;
					if (sideways != 0)
						index = (index + sideways + number) % number;
					else
					{
						const int column = index % columns;
						index += vertical * columns;
						if (index < 0)
							index = (number - 1 - column) / columns * columns + column;
						else if (index >= number)
							index = column;
					}
					chosen = choices[index];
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
				do
					mPlace = (mPlace + sideways + vertical * getMap().mPerDeck + getMap().getNumRooms()) % getMap().getNumRooms();
				while (!getMap().hasRoom(mPlace));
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
				if (mGame.areOthersDone(mMe))
				{
					if (!mIsReady)
						send(Command::READY);
					mIsReady = true;
					playSound(SFX_ACCEPT);
				}
				else
				{
					mNotYet = 2.5f;				// First, everybody gets to say something
					playSound(SFX_WRONG);
				}
			}
		}


		// ----- The pictures -----

		void Show::describe(friends::Note& outNote) const
		{
			const bool isPlaying = (mState == State::ROLE || mState == State::GAME || mState == State::RESULT);
			const Phase phase = mGame.getPhase();
			int map = -1;
			for (int k = 0; k < NUM_MAPS && isPlaying; ++k)
			{
				if (&getMap(k) == &getMap())
					map = k;
			}
			outNote.mPlace = mIsHunt ? friends::Place::HIDE_AND_SEEK : friends::Place::SPYGAME;
			outNote.mAct = friends::packRound(!isPlaying ? friends::Round::LOBBY : (mState == State::RESULT || phase == Phase::OVER) ? friends::Round::OVER :
											  (mState == State::GAME && !mIsHunt && phase != Phase::PLAYING) ? friends::Round::MEETING : friends::Round::PLAYING, map);
		}

		void Show::render(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isOnShip = (mState == State::GAME && !isMeeting() && mGame.getPhase() != Phase::REVEAL);
			if (!isOnShip || alpha < 1.0f)
				drawer.drawRect(Recti(0, 0, 400, 240), Color(0.03f, 0.03f, 0.1f, alpha));		// The ship fills the screen on its own
			switch (mState)
			{
				case State::LOBBY:
				case State::LOADING:
					if (mSelection.isOpen())
						mSelection.render(alpha);
					else if (mWardrobe.isOpen())
						mWardrobe.render(alpha);
					else if (mShowsMixtape)
					{
						mStage.render(mArt, alpha);
						drawer.printText(global::mOxyfontSmall, Recti(200, 200, 0, 10), "Left / Right: other tracks      A: Tomatoes!      B: Back", 5, Color(1.0f, 1.0f, 1.0f, alpha));
						drawer.printText(global::mOxyfontTiny, Recti(200, 214, 0, 8), std::to_string(wawaraps::countTracks(getRecord().mRaps)) + " of " + std::to_string(wawaraps::NUM_TRACKS) + " tracks found", 5, withAlpha(GOLD, alpha));
					}
					else
						renderLobby(alpha);
					break;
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
						const bool isCaught = isCatching() && mGame.getPhase() == Phase::PLAYING;
						if (!isCaught || mCaught < 0.2f || mCaught > CATCH_TIME - 0.25f)
						{
							renderShip(alpha);
							if (mGame.isHunt())
								renderHidingPlaces(alpha);
							else
								renderThings(alpha);
							renderPeople(alpha);
							renderWatch(alpha);
							renderCover(alpha);
							if (mGame.isHunt() && mGame.getPlayer(mMe).mSeeks && mGame.getHidingTicksLeft() > 0)
								renderEyesShut(alpha);
							if (mGame.isHunt())
								renderHuntHud(alpha);
							else if (mGame.getStartTicks() > 0)
								renderStarts(alpha);
							else
								renderHud(alpha);
						}
						if (isCaught)
							renderCatch(alpha);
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
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 36, 0, 10), mWantsToLeave ? "Stay          > LEAVE <" : "> STAY <          Leave", 5, mWantsToLeave ? withAlpha(RED, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
				if (mLink != Link::NONE)
				{
					drawBox(drawer, Recti(80, 148, 240, 20), withAlpha(GOLD, alpha), withAlpha(NAVY, alpha));
					drawer.printText(global::mOxyfontSmall, Recti(200, 153, 0, 10), "The others go on, with a CPU for you", 5, withAlpha(BLUE, alpha));
				}
			}
		}

		void Show::openMixtape()
		{
			mShowsMixtape = true;
			mMap->mMode = Board::Mode::TRACKS;
			mMap->mTitle = "WAWARIO'S MIXTAPE";
			mMap->mLines.clear();
			for (int k = 0; k < wawaraps::NUM_TRACKS; ++k)
				mMap->mLines.push_back((getRecord().mRaps >> k & 1) ? std::string(wawaraps::getTrack(k).mTitle) : std::string());
			mMap->takePick();
			for (int k = 0; k < wawaraps::NUM_TRACKS; ++k)
			{
				if (mMap->mLines[k].empty())
					continue;
				playTrack(k);
				break;
			}
		}

		void Show::playTrack(int track)
		{
			// About whoever's holding the console
			Stage::Victim victim;
			victim.mName = getLookName(mCharacter, mLook);
			const int costume = mArt.getCostume(mLook);
			victim.mIsBadnik = (costume < 0 && isBadnik(mCharacter));
			victim.mFigure = (costume >= 0) ? costume : (mCharacter % MAX_PLAYERS);
			mStage.start(track, victim);
			mMap->mWho = track;
			playMusic(MUSIC_SILENCE);
		}

		void Show::updateMixtape(bool back, float timeElapsed)
		{
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const Board::Pick pick = mMap->takePick();
			if (back || pick.mKind == Board::Pick::BACK)
			{
				playSound(SFX_BACK);
				mShowsMixtape = false;
				mStage.stop();
				playMusic(MUSIC_LOBBY);
				showIntro();
				return;
			}
			if (pick.mKind == Board::Pick::WRONG)
				playSound(SFX_WRONG);
			int track = (pick.mKind == Board::Pick::WHO) ? pick.mIndex : -1;
			const int change = (keys.Right.justPressedOrRepeat() || keys.Down.justPressedOrRepeat()) ? 1 : (keys.Left.justPressedOrRepeat() || keys.Up.justPressedOrRepeat()) ? -1 : 0;
			if (change != 0)
			{
				track = mStage.getTrack();
				do
					track = (track + change + wawaraps::NUM_TRACKS) % wawaraps::NUM_TRACKS;
				while (mMap->mLines[track].empty());
			}
			if (track >= 0)
				playTrack(track);
			if (keys.A.justPressed())
			{
				mStage.throwTomato();
				playSound(SFX_THROWN);
			}
			mStage.update(timeElapsed);
			if (mStage.getTime() > 0.8f)
				mStage.startSong();
			playMusic(mStage.isPlaying() ? (uint8)(MUSIC_RAPS + mStage.getTrack()) : MUSIC_SILENCE);
		}

		void Show::updateStage(float timeElapsed)
		{
			// The song starts for everybody once he has the microphone, and then only listens to its own clock
			if (!mStage.isOpen())
				return;
			if (!mGame.isRapping())
			{
				mStage.stop();
				return;
			}
			mStage.update(timeElapsed);
			const Rap& rap = mGame.getRap();
			if (rap.mTicks >= Rap::GRAB_TICKS)
				mStage.startSong();
			if (mGame.isJudging() || rap.mIsDecided)
			{
				int cheers = 0, boos = 0;
				for (int k = 0; k < mGame.getNumPlayers(); ++k)
				{
					cheers += (rap.mCheers >> k) & 1;
					boos += (rap.mJeers >> k) & 1;
				}
				mStage.judge(cheers, boos, rap.mIsDecided);
			}
		}

		void Show::renderLobby(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			look::drawCurtain(drawer, mClock, alpha);
			mArt.drawLogo(mIsHunt, 264, 1, Color(1.0f, 1.0f, 1.0f, alpha));
			const Record& record = getRecord();
			const int size = getGroupSize();

			// You, on a stage
			{
				const Recti stage(6, 6, 122, 168);
				const int FLOOR = 126;
				const int middle = stage.x + stage.width / 2;
				look::drawStage(drawer, stage, FLOOR, alpha);
				const uint32 whoIsIt = 1 + (uint32)mCharacter + (uint32)mLook.mGuest * 64 + (uint32)mLook.mDye * 16384;
				if (whoIsIt != mStageLook)
				{
					mStageLook = whoIsIt;
					mStageSince = mClock;
				}
				const float since = std::max(mClock - mStageSince, 0.0f);
				const int costume = mArt.getCostume(mLook);
				const bool badnik = (costume < 0 && isBadnik(mCharacter));
				const int figure = (costume >= 0) ? costume : (mCharacter % MAX_PLAYERS);
				mArt.setHat(badnik, figure, getOwnHat());
				// They drop in as a ball, land, and look around. Now and then they stretch their legs
				const float drop = clamp(since / 0.22f, 0.0f, 1.0f);
				const Pose pose = (drop < 1.0f) ? Pose::BALL : (!mLoaded || std::fmod(since, 7.0f) < 3.5f) ? Pose::STAND : Pose::WALK;
				const Rectf bounds = mArt.getBounds(badnik, figure);
				const float scale = std::min(2.0f, std::min(104.0f / bounds.width, 92.0f / bounds.height));
				drawer.pushScissor(Recti(stage.x + 2, stage.y + 2, stage.width - 4, stage.height - 4));
				mArt.drawCharacter(badnik, figure, pose, mClock * 60.0f, (float)middle, (float)FLOOR - (1.0f - drop * drop) * 120.0f, true, Color(1.0f, 1.0f, 1.0f, alpha), scale);
				drawer.popScissor();
				std::string name = getLookName(mCharacter, mLook);
				while (name.length() > 3 && global::mOxyfontRegular.getWidth(name) > stage.width - 6)
					name.pop_back();
				drawer.printText(global::mOxyfontRegular, Recti(middle, 134, 0, 10), name, 5, withAlpha(GOLD, alpha));
				const int hat = getOwnHat() % hats::NUM_HATS;
				drawer.printText(global::mOxyfontTiny, Recti(middle, 147, 0, 8), (hat == 0) ? "Y: Hats" : (std::string("Y: ") + hats::getInfo(hat).mName), 5, withAlpha(BLUE, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(14, 159, 0, 8), "Level " + std::to_string(hats::getLevel(record.mXp)), 4, withAlpha(GOLD, alpha));
				drawLevel(drawer, Recti(56, 160, 64, 6), record.mXp, alpha);
				look::drawStageFrame(drawer, stage, alpha);
			}

			// The whole group in cells, all humans first
			uint64 humans = (1ull << mCharacter);			// Up to forty
			for (const spynet::Person& person : mPeople)
				humans |= (1ull << person.mCharacter);
			const int numCharacters = getNumCharacters();
			uint64 group = 0;
			int members = 0;
			for (int k = 0; k < numCharacters; ++k)
			{
				group |= humans & (1ull << k);
				members += (int)((humans >> k) & 1);
			}
			for (int k = 0; k < numCharacters && members < size; ++k)
			{
				// CPUs fill it up, with every second one a badnik in a mixed group
				const int other = (mCast == CAST_MIXED) ? ((k & 1) * MAX_PLAYERS + (k / 2 + (k & 1) * 5) % MAX_PLAYERS) : k;
				if (group & ((1ull << other) | (1ull << (other % MAX_PLAYERS)) | (1ull << (other % MAX_PLAYERS + MAX_PLAYERS))))
					continue;
				group |= (1ull << other);
				++members;
			}
			{
				int numHumans = 0;
				for (int k = 0; k < numCharacters; ++k)
					numHumans += (int)((humans >> k) & 1);
				const Recti strip(6, 179, 388, 34);
				const int unit = std::min(strip.width * 8 / (size + numHumans), 34 * 8);		// In eighths of a pixel. There's a name below the humans, so they get twice as much
				int along = (strip.width * 8 - unit * (size + numHumans)) / 2;
				for (int pass = 0; pass < 2; ++pass)
				{
					for (int k = 0; k < numCharacters; ++k)
					{
						const bool isHuman = ((humans >> k) & 1) != 0;
						if (((group >> k) & 1) == 0 || isHuman != (pass == 0))
							continue;
						const int wide = isHuman ? (unit * 2) : unit;
						if (along + wide > strip.width * 8)
							break;
						const Recti cell(strip.x + along / 8, strip.y, (along + wide) / 8 - along / 8 - 1, strip.height);
						along += wide;
						const bool isMe = (k == mCharacter);
						guests::Look look = isMe ? mLook : guests::Look();
						int hat = isMe ? getOwnHat() : 0;
						std::string name = isMe ? "You" : "";
						for (const spynet::Person& person : mPeople)
						{
							if (person.mCharacter != k)
								continue;
							name = person.mName;
							if (!isMe)
							{
								look = person.mLook;
								hat = person.mHat % hats::NUM_HATS;
							}
						}
						const int costume = mArt.getCostume(look);
						const bool badnik = (costume < 0 && isBadnik(k));
						const int figure = (costume >= 0) ? costume : (k % MAX_PLAYERS);
						mArt.setHat(badnik, figure, hat);
						drawer.drawRect(cell, isMe ? Color(0.14f, 0.36f, 0.22f, alpha) : isHuman ? Color(0.20f, 0.28f, 0.62f, alpha) : Color(0.10f, 0.14f, 0.36f, alpha));
						const float light = isHuman ? 1.0f : 0.7f;
						drawer.pushScissor(Recti(cell.x + 1, cell.y + 1, cell.width - 2, cell.height - 2));
						mArt.drawFigure(badnik, figure, Recti(cell.x + 2, cell.y + 2, cell.width - 4, cell.height - (isHuman ? 12 : 4)), Color(light, light, light, alpha));
						drawer.popScissor();
						while (name.length() > 2 && global::mOxyfontTiny.getWidth(name) > cell.width - 2)
							name.pop_back();
						if (!name.empty())
							drawer.printText(global::mOxyfontTiny, Recti(cell.x + cell.width / 2, cell.y + cell.height - 10, 0, 8), name, 5, withAlpha(isMe ? GREEN : GOLD, alpha));
						look::drawFrame(drawer, cell, 1, isMe ? withAlpha(GREEN, alpha) : isHuman ? withAlpha(GOLD, alpha) : Color(0.25f, 0.32f, 0.65f, alpha));
					}
				}
			}

			static const char* const ROLES[3] = { "Surprise me!", "One of the crew", "The spy" };
			static const char* const SPIES[3] = { "Could be anybody", "Only among the CPUs", "At least one of us" };
			static const char* const NUMBERS[5] = { "no", "one", "two", "three", "four" };
			static const char* const CASTS[NUM_CASTS] = { "Sonic and friends", "Robotnik's badniks", "Both, all mixed up" };
			static const char* const PLAYS[3] = { "Alone, with CPUs", "Open a ship", "Join a ship" };
			const int friends = (mLink != Link::NONE) ? (int)mPeople.size() : 2;
			const int spies = getNumSpies(friends);
			const std::string allies = (friends == 2) ? std::string("Both of us!") : (friends <= spies) ? std::string("All of us!") : (std::string(NUMBERS[spies]) + " of us");
			const char* const LABELS[NUM_ROWS] = { "Playing", "Where", "Who's on board", "You are", "How many", !isTogether() ? "Your part" : mIsHunt ? (spies == 1 ? "The seeker" : "The seekers") : (spies == 1) ? "The spy" : "The spies", "The game" };
			static const char* const PARTS[3] = { "Surprise me!", "Hiding", "Seeking" };
			const std::string values[NUM_ROWS] = { (mLink != Link::NONE) ? "Together, over wireless" : PLAYS[mPlay], (mMapChoice < OPEN_MAPS) ? std::string(getMap(mMapChoice).mName) : isZoneRound() ? (std::string("Zones: ") + zonehuntshow::getChoiceName(mMapChoice - OPEN_MAPS - 1)) : std::string("Surprise me!"), CASTS[mCast], getLookName(mCharacter, mLook),
											std::to_string(size) + ", with " + NUMBERS[spies] + (mIsHunt ? (spies == 1 ? " seeker" : " seekers") : (spies == 1) ? " spy" : " spies"), !isTogether() ? mIsHunt ? std::string(PARTS[std::min(mRole, 2)]) : ((mWanted != Role::NONE) ? std::string(getRoleName(mWanted)) : std::string(ROLES[std::min(mRole, 2)])) : (mRole == ROLE_FRIENDS) ? allies : std::string(SPIES[mRole]),
											mIsHunt ? "HIDE AND SEEK!" : mSpecials ? "Spies, special roles" : "Spies, all the same" };
			for (int k = 0; k < NUM_ROWS; ++k)
			{
				const Recti row(134, 55 + k * 15, 260, 14);
				const bool selected = (k == mRow);
				look::drawCell(drawer, row, selected, mClock, alpha);
				drawer.printText(global::mOxyfontRegular, Recti(row.x + 6, row.y + 2, 100, 10), LABELS[k], 4, withAlpha(BLUE, alpha));
				drawer.printText(global::mOxyfontRegular, Recti(302, row.y + 2, 0, 10), values[k], 5, selected ? Color(1.0f, 1.0f, 0.5f, alpha) : canChange(k) ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.6f, 0.65f, 0.8f, alpha));
				if (selected && canChange(k))
				{
					const int swing = (std::fmod(mClock, 0.8f) < 0.4f) ? 0 : 1;
					drawArrow(drawer, 222 - swing, row.y + 7, 3, 4, withAlpha(GOLD, alpha));
					drawArrow(drawer, 385 + swing, row.y + 7, 1, 4, withAlpha(GOLD, alpha));
				}
			}
			if (mArt.hasFailed())
				drawer.printText(global::mOxyfontSmall, Recti(200, 217, 0, 10), "The rooms can't be built with this ROM", 5, withAlpha(RED, alpha));
			else if (mLink != Link::NONE && mState == State::LOBBY)
			{
				const bool isOpen = (spynet::getLinkState() == spynet::LinkState::CONNECTED);
				const std::string line = !isOpen ? std::string("Starting local wireless...") : (mLink == Link::GUEST) ? (mIsUnderWay ? std::string("They're still on their way. You're in the next round!") : std::string("The captain decides when it starts")) :
											(mPeople.size() < 2) ? std::string((mIsHunt ? "Waiting for friends:  Hide and Seek > Join a ship" : "Waiting for friends:  Eggspionage > Join a ship")) : std::string("A: All aboard!");
				drawer.printText(global::mOxyfontSmall, Recti(200, 217, 0, 10), line + ((mPeople.size() < 2) ? "      Y: Hats      B: Leave" : "    X: Characters    Y: Hats    B: Leave"), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			else if (!mLinkProblem.empty())
				drawer.printText(global::mOxyfontSmall, Recti(200, 217, 0, 10), mLinkProblem, 5, withAlpha(RED, alpha));
			else if (mState == State::LOADING)
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, 216, 0, 10), mIsHunt ? "Putting barrels everywhere..." : "Everybody on board, please...", 5, withAlpha(GOLD, alpha));
				drawer.drawRect(Recti(100, 230, 200, 4), Color(0.0f, 0.0f, 0.0f, alpha));
				drawer.drawRect(Recti(100, 230, 2 * mArt.getPercent(), 4), withAlpha(GOLD, alpha));
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, 217, 0, 10), (mRow == ROW_CHARACTER) ? "A: Choose a character      Y: Hats      B: Back" : (mPlay == PLAY_OPEN) ? "A: Open for friends nearby    X: Characters    Y: Hats    B: Back" : (mPlay == PLAY_JOIN) ? "A: Look for ships    X: Characters    Y: Hats    B: Back" : "A: All aboard!     X: Characters     Y: Hats     B: Back", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				if (mRow != ROW_MAP && mRow != ROW_SPECIALS && !(mRow == ROW_CHARACTER && mLook.mGuest != 0) && mIsHunt)
				{
					drawer.printText(global::mOxyfontTiny, Recti(264, 164, 0, 8), "The same levels and hats as in Eggspionage", 5, withAlpha(BLUE, alpha));
				}
				else if (mRow == ROW_MAP)
					drawer.printText(global::mOxyfontTiny, Recti(264, 164, 0, 8), (mMapChoice < OPEN_MAPS) ? getMap(mMapChoice).mHint : isZoneRound() ? ((mPlay == PLAY_ALONE) ? "In the game's own zones, with real running and jumping" : "In the game's own zones! Everybody runs around for real") : "Another place each time", 5, withAlpha(GREEN, alpha));
				else if (mRow == ROW_ROLE && !isTogether() && mWanted != Role::NONE)
					drawer.printText(global::mOxyfontTiny, Recti(264, 164, 0, 8), getRoleHint(mWanted), 5, withAlpha(isSpyRole(mWanted) ? RED : isNeutralRole(mWanted) ? PURPLE : GREEN, alpha));
				else if (mRow == ROW_SPECIALS)
					drawer.printText(global::mOxyfontTiny, Recti(264, 164, 0, 8), mIsHunt ? "Behind a barrel, or as a barrel? Whoever gets found seeks, too" : mSpecials ? "Sheriffs, medics, bombers, a jester... and lovers, giants and more" : "Only the crew and the spies among them. Good for the first time", 5, withAlpha(GREEN, alpha));
				else if (mRow == ROW_CHARACTER && mLook.mGuest != 0)
					drawer.printText(global::mOxyfontTiny, Recti(264, 164, 0, 8), "L / R: other colors, and another name", 5, withAlpha(GREEN, alpha));
				else
				{
					drawer.printText(global::mOxyfontTiny, Recti(264, 164, 0, 8), (record.mRaps != 0 && std::fmod(mClock, 7.0f) < 3.5f) ? String(0, "SELECT: Wawario's mixtape (%d of %d)", wawaraps::countTracks(record.mRaps), wawaraps::NUM_TRACKS) : String(0, "Won: %d as crew, %d as spy", record.mCrewWins, record.mSpyWins), 5, withAlpha(BLUE, alpha));
				}
			}
		}

		void Show::renderShips(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			look::drawCurtain(drawer, mClock, alpha);
			mArt.drawLogo(mIsHunt, 200, 1, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.drawRect(Recti(50, 76, 300, 120), Color(0.03f, 0.04f, 0.14f, alpha));
			look::drawStageFrame(drawer, Recti(50, 76, 300, 120), alpha);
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
					look::drawCell(drawer, Recti(56, y, 288, 20), k == mShipCursor, mClock, alpha);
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
			const bool isHunt = mGame.isHunt();
			const bool isRed = (me.mIsSpy || me.mSeeks);
			const uint32 color = isRed ? RED : mGame.isNeutral(mMe) ? PURPLE : BLUE;
			const float open = std::min(mTime * 2.5f, 1.0f);
			drawer.drawRect(Recti(0, 120 - roundToInt(52.0f * open), 400, roundToInt(104.0f * open)), isRed ? Color(0.35f, 0.04f, 0.06f, alpha) : mGame.isNeutral(mMe) ? Color(0.22f, 0.07f, 0.32f, alpha) : Color(0.05f, 0.14f, 0.36f, alpha));
			if (open < 1.0f)
				return;
			drawer.printText(global::mOxyfontTiny, Recti(200, 12, 0, 8), upper(getMap().mName) + ":  " + getMap().mHint, 5, withAlpha(GOLD, alpha));
			const bool isAlone = mGame.isNeutral(mMe);
			drawer.printText(global::mSonicFontB, Recti(200, 30, 0, 10), isHunt ? (me.mSeeks ? "YOU SEEK" : "YOU HIDE") : me.mIsSpy ? "YOU ARE THE SPY" : isAlone ? "YOU ARE ON NOBODYS SIDE" : "YOU ARE ONE OF THE CREW", 5, withAlpha(color, alpha));
			std::string line;
			int spies = 0;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
				spies += mGame.getPlayer(k).mIsSpy ? 1 : 0;
			if (isHunt)
				line = me.mSeeks ? "Shut your eyes for 25 seconds, and then find them all!" : "25 seconds to find a good place. Stay hidden until the end!";
			else if (me.mRole == Role::JESTER)
				line = "All you want is to be thrown out in a vote. That's your joke!";
			else if (me.mRole == Role::GLITCH)
				line = "Neither crew nor spy: be the last one on board!";
			else if (!me.mIsSpy)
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
				if (isHunt ? (mGame.getPlayer(k).mSeeks == me.mSeeks) : (!me.mIsSpy || mGame.getPlayer(k).mIsSpy))
					group.push_back(k);
			}
			for (size_t n = 0; n < group.size(); ++n)
			{
				// Two rows, if there are that many. The one in the back first
				const size_t k = (group.size() <= 10) ? n : (n < group.size() / 2) ? (n * 2 + 1) : ((n - group.size() / 2) * 2);
				const float back = (group.size() > 10 && (k & 1) != 0) ? 14.0f : 0.0f;
				const float x = 200.0f + ((float)k - (float)(group.size() - 1) * 0.5f) * ((group.size() > 4) ? std::min(38.0f, 372.0f / (float)group.size()) : 90.0f);
				mArt.drawCharacter(mIsBadnik[group[k]], mFigure[group[k]], Pose::STAND, mClock * 60.0f, x, 142.0f - back, x < 200.0f, Color(1.0f, 1.0f, 1.0f, alpha), (group[k] == mMe) ? getSize(me.mModifier) : 1.0f);
				if (group.size() <= 4 || group[k] == mMe)
					drawer.printText(global::mOxyfontTiny, Recti(clamp(roundToInt(x), 36, 364), 152, 0, 8), mNames[group[k]], 5, getNameColor(group[k], alpha));
			}
			// Their role, what's special about them on top of it, and what's left to say if there's room
			int y = 174;
			const auto print = [&](Font& font, const std::string& text, uint32 textColor, int height)
			{
				if (y + 8 <= 224)
					drawer.printText(font, Recti(200, y, 0, 10), text, 5, withAlpha(textColor, alpha));
				y += height;
			};
			if (me.mRole != Role::NONE)
			{
				print(global::mOxyfontRegular, std::string("And you're the ") + getRoleName(me.mRole) + "!", isAlone ? PURPLE : GREEN, 12);
				print(global::mOxyfontSmall, getRoleHint(me.mRole), 0xffffff, 13);
			}
			if (me.mModifier == Modifier::LOVER && me.mLover >= 0)
				print(global::mOxyfontSmall, "You're in love with " + mNames[me.mLover] + ". Stay together until the end!", 0xff90c0, 13);
			else if (me.mModifier != Modifier::NONE)
				print(global::mOxyfontSmall, std::string(getModifierName(me.mModifier)) + ": " + getModifierHint(me.mModifier), BLUE, 13);
			if (isHunt)
			{
				print(global::mOxyfontSmall, me.mSeeks ? "X: look behind something. Running ones only have to be touched" : "X: hide behind something      Y: turn into something", GOLD, 13);
				print(global::mOxyfontSmall, me.mSeeks ? "Close to somebody, you can hear their heart beat!" : "Whoever gets found helps the seekers", 0xc8c8d8, 13);
			}
			else if (me.mIsSpy)
			{
				print(global::mOxyfontSmall, "Y: lock up      Sabotage: on the bottom screen", GOLD, 13);
				print(global::mOxyfontSmall, "Do the secret jobs on your map, but don't get seen!", 0xc8c8d8, 13);
			}
			else if (isAlone)
				print(global::mOxyfontSmall, "The jobs on your map are only for show", GOLD, 13);
			else
			{
				print(global::mOxyfontSmall, "Your jobs are on the map. Found a capsule? Report it with X!", GOLD, 13);
				print(global::mOxyfontSmall, "Seen something odd? The red button " + getPlaceText(getMap().mHall, true) + "!", 0xc8c8d8, 13);
			}
		}

		void Show::renderShip(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int shake = (mShake > 0.0f) ? (((int)(mShake * 30.0f) & 1) ? 2 : -2) : 0;
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y) + shake;
			// The whole place goes up and down. In each of those parts it's the same everywhere
			const auto topAt = [&](float x)  { return top + getLift(x); };
			mSlices.clear();
			int highest = -1000;
			int lowest = 1000;
			for (int x = std::max(left, 0); x < std::min(left + 400, getMap().getWidth()); )
			{
				Slice slice { x, 1, getLift((float)x) };		// Never more than one room
				while (x + slice.mWidth < std::min(left + 400, getMap().getWidth()) && getLift((float)(x + slice.mWidth)) == slice.mLift && (x + slice.mWidth) % ROOM_WIDTH != 0)
					++slice.mWidth;
				mSlices.push_back(slice);
				highest = std::max(highest, slice.mLift);
				lowest = std::min(lowest, slice.mLift);
				x += slice.mWidth;
			}

			// The sky is only drawn where it's to be seen: around the rooms, not behind them
			const Recti screen(0, 0, 400, 240);
			const Recti rooms = Recti::getIntersection(screen, Recti(-left, -top - lowest, getMap().getWidth(), getMap().getHeight() - highest + lowest));
			const Recti around[4] = { Recti(0, 0, 400, rooms.y), Recti(0, rooms.y + rooms.height, 400, 240 - rooms.y - rooms.height), Recti(0, rooms.y, rooms.x, rooms.height), Recti(rooms.x + rooms.width, rooms.y, 400 - rooms.x - rooms.width, rooms.height) };
			const bool isCovering = (alpha >= 1.0f);
			for (int k = 0; k < ((isCovering && !rooms.isEmpty()) ? 4 : 1); ++k)
			{
				const Recti& part = (isCovering && !rooms.isEmpty()) ? around[k] : screen;
				if (part.width <= 0 || part.height <= 0)
					continue;
				if (isCovering)
					drawer.drawRect(part, Color(0.03f, 0.03f, 0.1f));
				drawer.pushScissor(part);
				mArt.drawSky((int)(mClock * 26.0f) + left / 4, screen, Color(0.8f, 0.8f, 0.9f, alpha));
				drawer.popScissor();
			}
			const Player& me = mGame.getPlayer(mMe);
			const bool alarm = (mGame.getSabotage() == Sabotage::ENGINE) && std::fmod(mClock, 1.0f) < 0.5f;
			const auto drawSlices = [&](int room, const Color& color)
			{
				const int from = room % getMap().mPerDeck * ROOM_WIDTH;
				for (const Slice& slice : mSlices)
				{
					if (slice.mFrom >= from && slice.mFrom < from + ROOM_WIDTH)
						mArt.drawRoom(room, from - left, room / getMap().mPerDeck * DECK_HEIGHT - top - slice.mLift, color, slice.mFrom - from, slice.mWidth);
				}
			};
			for (int pass = 0; pass < 2; ++pass)
			for (int room = 0; room < getMap().getNumRooms(); ++room)
			{
				const int x = room % getMap().mPerDeck * ROOM_WIDTH - left;
				const int y = room / getMap().mPerDeck * DECK_HEIGHT - topAt((float)(room % getMap().mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2));
				const int above = room / getMap().mPerDeck * DECK_HEIGHT - top - highest;
				const int below = room / getMap().mPerDeck * DECK_HEIGHT - top - lowest + DECK_HEIGHT;
				if (x >= 400 || x + ROOM_WIDTH <= 0 || above >= 240 || below <= 0)
					continue;
				if (getMap().isSky(room))
				{
					// A gap, with nothing but a ride through it. The rooms below have a roof
					if (pass == 0)
					{
						if (!isCovering)
							continue;
						const Recti part = Recti::getIntersection(screen, Recti(x, above, ROOM_WIDTH, below - above));
						drawer.drawRect(part, Color(0.03f, 0.03f, 0.1f));
						drawer.pushScissor(part);
						mArt.drawSky((int)(mClock * 26.0f) + left / 4, screen, Color(0.8f, 0.8f, 0.9f, alpha));
						drawer.popScissor();
						continue;
					}
					if (mArt.hasRide(room))
						drawSlices(room, Color(0.96f, 0.96f, 1.0f, alpha));
					const uint32 roof = getMapArt(mArt.getMapIndex()).mWalls;
					for (const Slice& slice : mSlices)
					{
						if (slice.mFrom / ROOM_WIDTH != room % getMap().mPerDeck)
							continue;
						const Recti line(slice.mFrom - left, (room / getMap().mPerDeck + 1) * DECK_HEIGHT - 6 - top - slice.mLift, slice.mWidth, 6);
						drawer.drawRect(line, withAlpha(roof, alpha));
						drawer.drawRect(Recti(line.x, line.y, line.width, 1), withAlpha(0xffffff, alpha * 0.6f));
					}
					continue;
				}
				if (pass == 0)
					continue;
				const float light = 0.22f + 0.78f * mRoomLight[room];
				drawSlices(room, alarm ? Color(light, light * 0.62f, light * 0.62f, alpha) : Color(light, light, light, alpha));
				if (getLookout().mCamsRoom == room && mGame.getSabotage() != Sabotage::COMMS)
				{
					// Who's walking through the rooms with a camera? Too small to tell who it is, for that one has to sit down there
					const int x = getLookout().mCamsX - left;
					int base = DECK_HEIGHT * getMap().mDecks;
					for (int k = -44; k <= 44; k += 4)
						base = std::min(base, getFloor(room / getMap().mPerDeck, (float)(getLookout().mCamsX + k)));
					base -= topAt((float)getLookout().mCamsX);
					for (int k = 0; k < mGame.getNumPlayers(); ++k)
					{
						const Player& player = mGame.getPlayer(k);
						const int cam = (player.mIsOut || player.mVent >= 0) ? -1 : Game::getCamAt(player.getRoom());
						if (cam < 0 || cam > 3)
							continue;
						const int deck = player.getRoom() / getMap().mPerDeck;
						const int up = std::max(0, std::min((getFloor(deck, player.mX) - (int)player.mY) / 9, 8));
						const int column = ((int)player.mX % ROOM_WIDTH) * 20 / ROOM_WIDTH;
						const Recti dot(x - 40 + (cam % 3) * 29 + column, base - 55 + (cam / 3) * 22 - up, 2, 4);
						drawer.drawRect(dot, Color(light, light, light, alpha));
						drawer.drawRect(Recti(dot.x, dot.y, 2, 1), Color(light, light * 0.8f, light * 0.6f, alpha));
					}
					if (std::fmod(mClock, 1.6f) < 0.8f)
						drawer.drawRect(Recti(x + 11, base - 74, 3, 3), Color(light, light * 0.5f, light * 0.5f, alpha));
				}
				// Now and then the terminals lose their picture for a moment
				for (int k = 0; k < getMap().mStations.mCount; ++k)
				{
					if (getMap().mStations[k].mRoom == room && getMap().mStations[k].mWork == Work::LOAD && std::fmod(mClock + (float)k * 1.7f, 3.1f) < 0.18f)
						mArt.drawPart(Part::STATIC, (int)(mClock * 30.0f) * 7 + k, Recti(getMap().mStations[k].mX - left - 8, getStationY(getMap().mStations[k]) - topAt((float)getMap().mStations[k].mX) - 48, 16, 16), Color(light, light, light, alpha));
				}
			}
			for (int k = 0; k < getMap().mRides.mCount; ++k)
			{
				const Ride& ride = getMap().mRides[k];
				int riders = 0;
				int loading = 0;
				for (int i = 0; i < mGame.getNumPlayers(); ++i)
				{
					const Player& player = mGame.getPlayer(i);
					if (player.mRide != k || player.mIsOut)
						continue;
					++riders;
					if (player.mRideTicks < LOADING_TICKS)
						loading = std::max<int>(loading, player.mRideTicks);
				}
				rides::drawAir(ride, left, topAt((float)ride.mPath[0].mX), mClock, alpha, riders, loading);
			}
			// Who has been here?
			for (const Game::Print& print : mGame.getPrints())
			{
				const int x = print.mX - left;
				const int floor = getFloor(print.mDeck, (float)print.mX) - topAt((float)print.mX);
				if (x < -8 || x > 408 || floor < 0 || floor > 240 || !mGame.canSeePlace(mMe, (float)print.mX, print.mDeck))
					continue;
				const float age = (float)(mGame.getTick() - print.mTick) / (float)Game::PRINT_TICKS;
				if (mArt.getMapIndex() == DEPTHS_MAP)
				{
					// The moss lights up where somebody has stepped on it, and some of its stalks stay bright the longest
					const float glow = alpha * clamp(1.1f - age, 0.0f, 1.0f) * (0.85f + 0.15f * std::sin(mClock * 3.0f + (float)print.mX));
					drawer.drawRect(Recti(x - 9, floor - 11, 18, 13), withAlpha(0x00b478, glow * 0.14f));
					drawer.drawRect(Recti(x - 8, floor - 5, 16, 7), withAlpha(0x00b478, glow * 0.3f));
					drawer.drawRect(Recti(x - 6, floor - 2, 12, 3), withAlpha(0x24fcb4, glow * 0.45f));
					for (int k = 0; k < 4; ++k)
					{
						const int height = 4 + (print.mX * 7 + k * 5) % 6;
						const int at = x - 7 + k * 4 + (print.mX + k) % 2;
						drawer.drawRect(Recti(at, floor - height, 1, height), withAlpha(0x24b490, glow * 0.8f));
						drawer.drawRect(Recti(at - 1, floor - height - 1, 3, 2), withAlpha((k & 1) ? 0xb4fcd8 : 0x48fcc0, glow));
					}
					continue;
				}
				const Color color = withAlpha(0x3858b0, alpha * clamp(1.1f - age, 0.0f, 0.75f));
				// Left and right foot: the sole with a round toe, and the heel
				const int y = floor + (((print.mX / Game::PRINT_STEP) & 1) ? 4 : 9);
				const int forward = print.mToRight ? 1 : -1;
				drawer.drawRect(Recti(print.mToRight ? (x - 1) : (x - 4), y, 6, 4), color);
				drawer.drawRect(Recti((forward > 0) ? (x + 5) : (x - 5), y + 1, 1, 2), color);
				drawer.drawRect(Recti((forward > 0) ? (x - 5) : (x + 3), y + 1, 3, 2), color);
			}
			for (int room = 0; room < getMap().getNumRooms() && mArt.getMapIndex() == DEPTHS_MAP; ++room)
			{
				// Spores drift through the moss. They don't care about anything that's going on
				const int fromX = room % getMap().mPerDeck * ROOM_WIDTH - left;
				if (!getMap().hasRoom(room) || getMap().mRooms[room].mGround != Ground::SNOW || fromX > 400 || fromX < -ROOM_WIDTH)
					continue;
				const float light = (0.3f + 0.7f * mRoomLight[room]) * alpha;
				for (int k = 0; k < 14; ++k)
				{
					const float speed = 3.0f + (float)(k * 5 % 7);
					const int across = (int)(std::fmod((float)(k * 131 + room * 57) + mClock * speed, (float)ROOM_WIDTH));
					const int x = fromX + across;
					const int y = getFloor(room / getMap().mPerDeck, (float)(x + left)) - topAt((float)(x + left)) - 14 - (k * 47 + room * 13) % 76 + roundToInt(std::sin(mClock * 0.8f + (float)k * 2.1f) * 6.0f);
					if (x < 0 || x > 399 || y < 0 || y > 239)
						continue;
					const float shine = light * (0.55f + 0.45f * std::sin(mClock * 1.7f + (float)k * 1.3f));
					drawer.drawRect(Recti(x - 1, y - 1, 4, 4), withAlpha(0x00b478, shine * 0.3f));
					drawer.drawRect(Recti(x, y, (k % 3 == 0) ? 2 : 1, (k % 3 == 0) ? 2 : 1), withAlpha(0x90fcd8, shine));
				}
			}
			if (mGame.getSabotage() != Sabotage::LIGHTS && mGame.getLight(getMap().mDecks - 1) < 0.75f && !me.mIsOut)
			{
				for (const Lever& lever : getMap().mLevers)
				{
					if (mRoomLight[lever.mRoom] >= 0.5f)
						drawArrow(drawer, lever.mX - left, getFloor(lever.mRoom / getMap().mPerDeck, (float)lever.mX) - 25 + roundToInt(std::sin(mClock * 6.0f) * 3.0f) - topAt((float)lever.mX), 0, 5, withAlpha(GOLD, alpha));
				}
			}

			// The hull below
			if (getMap().getHeight() - top - highest < 240)
			{
				const uint32 hull = getMapArt(mArt.getMapIndex()).mWalls;
				for (const Slice& slice : mSlices)
				{
					const int y = getMap().getHeight() - top - slice.mLift;
					drawer.drawRect(Recti(slice.mFrom - left, y, slice.mWidth, 5), withAlpha(hull, alpha));
					drawer.drawRect(Recti(slice.mFrom - left, y + 5, slice.mWidth, 9), withAlpha((hull >> 1) & 0x7f7f7f, alpha));
				}
			}

			if (mGame.areCamsOn())
			{
				// Somebody's watching. Nobody can tell who
				for (const int room : getLookout().mCams)
				{
					const int x = room % getMap().mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2;
					const int y = room / getMap().mPerDeck * DECK_HEIGHT + 21 - topAt((float)x);
					if (x - left < -20 || x - left > 420 || mRoomLight[room] < 0.5f || std::fmod(mClock, 0.8f) > 0.5f)
						continue;
					drawer.drawRect(Recti(x - left + 6, y, 3, 3), withAlpha(0xff3030, alpha));
					drawer.drawRect(Recti(x - left + 3, y - 3, 9, 9), withAlpha(0xff3030, alpha * 0.35f));
				}
			}
			for (int k = 0; k < getMap().mVents.mCount; ++k)
			{
				// A light on top of each vent, and somebody's eyes in the one the player is in
				const int x = getMap().mVents[k].mX - left;
				const int floor = getFloor(getMap().mVents[k].mRoom / getMap().mPerDeck, (float)getMap().mVents[k].mX) - topAt((float)getMap().mVents[k].mX);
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

			// Arrows for the player's jobs, as long as the radio works
			if (!me.mIsSpy && (me.mIsOut || mGame.getSabotage() != Sabotage::COMMS))
			{
				for (const Job& job : me.mJobs)
				{
					const Station& station = getMap().mStations[job.mStation];
					if (job.mDone || mRoomLight[station.mRoom] < 0.5f)
						continue;
					const int bounce = roundToInt(std::fabs(std::sin(mClock * 4.0f)) * 4.0f);
					drawArrow(drawer, station.mX - left, getStationY(station) - machines::getHeight(station) - 8 - bounce - topAt((float)station.mX), 2, 6, withAlpha(GOLD, alpha));
				}
			}
			for (const Capsule& capsule : mGame.getCapsules())
			{
				if (!mGame.canSeePlace(mMe, capsule.mX, capsule.mDeck))
					continue;
				const float melted = capsule.mMelts ? clamp((float)(mGame.getTick() - capsule.mTick) / (float)MELT_TICKS, 0.0f, 1.0f) : 0.0f;
				const float x = capsule.mX - (float)left;
				const float y = (float)(getFloor(capsule.mDeck, capsule.mX) - topAt(capsule.mX));
				const float dust = capsule.mIsOld ? 0.62f : 1.0f;		// It has been there for a while
				mArt.drawCapsule(x, y, Color((1.0f - melted * 0.5f) * dust, dust, (1.0f - melted * 0.6f) * dust, alpha * (1.0f - melted * 0.8f)));
				if (melted > 0.0f)
				{
					// A green puddle, and drops
					const int width = 20 + roundToInt(melted * 44.0f);
					drawer.drawRect(Recti(roundToInt(x) - width / 2, roundToInt(y) - 1, width, 3), withAlpha(0x60e040, alpha * 0.8f));
					for (int k = 0; k < 5; ++k)
					{
						const float way = std::fmod(mClock * 1.3f + (float)k * 0.23f, 1.0f);
						drawer.drawRect(Recti(roundToInt(x) - 16 + k * 8, roundToInt(y - 34.0f + way * 32.0f), 2, 4), withAlpha(0x90ff60, alpha * 0.8f));
					}
				}
			}
		}

		void Show::renderThings(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y);
			const auto topAt = [&](float x)  { return top + getLift(x); };
			for (int deck = 0; deck < getMap().mDecks; ++deck)
			{
				for (int column = 1; column < getMap().mPerDeck; ++column)
				{
					const int x = column * ROOM_WIDTH - left;
					const int floor = getFloor(deck, (float)(column * ROOM_WIDTH)) - topAt((float)(column * ROOM_WIDTH));
					if (!mGame.isShut(deck, column) || x < -20 || x > 420 || floor < 0 || floor > 330)
						continue;
					mArt.drawProp(props::DOOR, (float)x, (float)floor, false, Color(1.0f, 1.0f, 1.0f, alpha));
					const bool isOn = std::fmod(mClock, 0.6f) < 0.3f;
					drawer.drawRect(Recti(x - 3, floor - 100, 6, 6), withAlpha(isOn ? 0xff4030 : 0x601010, alpha));
				}
			}
			for (const Bomb& bomb : mGame.getBombs())
			{
				const bool isLoud = (bomb.mTicks <= BOMB_WARNING);
				if (!(me.mIsSpy || me.mIsOut || (isLoud && mGame.canSeePlace(mMe, bomb.mX, bomb.mDeck))))
					continue;
				const int x = roundToInt(bomb.mX) - left;
				const int floor = getFloor(bomb.mDeck, bomb.mX) - topAt(bomb.mX);
				if (x < -80 || x > 480 || floor < 0 || floor > 260)
					continue;
				const bool blinks = std::fmod((float)bomb.mTicks, isLoud ? 12.0f : 40.0f) < (isLoud ? 6.0f : 8.0f);
				mArt.drawProp(props::BOMB, (float)x, (float)floor, false, Color(1.0f, blinks ? 0.35f : 1.0f, blinks ? 0.3f : 1.0f, alpha));
				drawer.drawRect(Recti(x + 5 + ((bomb.mTicks >> 2) & 1), floor - 25, 2, 3), withAlpha(0xffe060, alpha));
				if (isLoud)
				{
					// Out of there!
					drawer.drawRect(Recti(x - BOMB_REACH, floor - 2, BOMB_REACH * 2, 4), withAlpha(0xff4030, alpha * (blinks ? 0.7f : 0.35f)));
					drawer.printText(global::mOxyfontRegular, Recti(x, floor - 36, 0, 10), std::to_string(bomb.mTicks / TICKS + 1), 5, withAlpha(RED, alpha));
				}
			}
			renderVisitor(alpha);
			if (me.mMarked && !me.mIsOut)
			{
				// Only for whoever has made it
				const int x = roundToInt(me.mMarkX) - left;
				const int floor = getFloor(me.mMarkDeck, me.mMarkX) - topAt(me.mMarkX);
				for (int k = 0; k < 8; ++k)
				{
					const float way = std::fmod(mClock * 0.8f + (float)k * 0.125f, 1.0f);
					drawer.drawRect(Recti(x + roundToInt(std::sin(mClock * 3.0f + (float)k * 0.785f) * 12.0f) - 1, floor - 2 - roundToInt(way * 34.0f), 3, 3), withAlpha(PURPLE, alpha * (1.0f - way)));
				}
				drawer.drawRect(Recti(x - 14, floor - 1, 28, 2), withAlpha(PURPLE, alpha * 0.8f));
			}
		}

		void Show::renderWatch(float alpha)
		{
			const Player& me = mGame.getPlayer(mMe);
			if (me.mWatch == 0)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Color black(0.0f, 0.0f, 0.02f, alpha);
			if (me.mWatch == 1)
			{
				// An old picture tube
				for (int y = 0; y < 240; y += 4)
					drawer.drawRect(Recti(0, y, 400, 1), Color(0.0f, 0.05f, 0.05f, alpha * 0.32f));
				drawer.drawRect(Recti(0, 0, 400, 240), Color(0.2f, 0.9f, 0.7f, alpha * 0.07f));
				const int band = (int)(mClock * 70.0f) % 300 - 40;
				drawer.drawRect(Recti(0, band, 400, 22), Color(1.0f, 1.0f, 1.0f, alpha * 0.05f));
				if (mCamNoise > 0.0f)
				{
					const uint32 seed = (uint32)(mClock * 60.0f);
					for (int k = 0; k < 40; ++k)
					{
						const uint32 value = (seed * 7919u + (uint32)k * 104729u) * 2654435761u;
						const float gray = (float)((value >> 8) & 0xff) / 255.0f;
						drawer.drawRect(Recti(0, k * 6, 400, 6), Color(gray, gray, gray, alpha * std::min(mCamNoise * 4.0f, 0.85f)));
					}
				}
				for (int k = 0; k < 4; ++k)
				{
					// The corners of the picture
					const int x = (k & 1) ? 384 : 14;
					const int y = (k & 2) ? 188 : 50;
					drawer.drawRect(Recti((k & 1) ? (x - 14) : x, y, 16, 2), withAlpha(0xd8fff0, alpha * 0.8f));
					drawer.drawRect(Recti(x, (k & 2) ? (y - 14) : y, 2, 16), withAlpha(0xd8fff0, alpha * 0.8f));
				}
				if (std::fmod(mClock, 1.0f) < 0.6f)
					drawer.drawRect(Recti(24, 57, 7, 7), withAlpha(0xff3030, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(36, 56, 0, 10), "CAM " + std::to_string(me.mCam + 1) + " of " + std::to_string(NUM_CAMS), 1, withAlpha(0xffffff, alpha));
				drawer.printText(global::mSonicFontB, Recti(200, 178, 0, 10), upper(getRoomName(getLookout().mCams[me.mCam])), 5, withAlpha(GOLD, alpha));
				return;
			}
			// Two round holes next to each other, everything else is black
			const float RADIUS = 88.0f;
			const int middle = 112;
			for (int y = 0; y < 240; y += 2)
			{
				const float dy = (float)(y + 1 - middle);
				const int half = (std::fabs(dy) < RADIUS) ? roundToInt(std::sqrt(RADIUS * RADIUS - dy * dy)) : 0;
				if (half == 0)
				{
					drawer.drawRect(Recti(0, y, 400, 2), black);
					continue;
				}
				const int inner = std::max(62 - half, 0);			// Between them
				drawer.drawRect(Recti(0, y, 138 - half, 2), black);
				drawer.drawRect(Recti(262 + half, y, 138 - half, 2), black);
				if (inner > 0)
					drawer.drawRect(Recti(200 - inner, y, inner * 2, 2), black);
			}
			drawer.drawRect(Recti(194, middle, 13, 1), Color(1.0f, 1.0f, 1.0f, alpha * 0.6f));
			drawer.drawRect(Recti(200, middle - 6, 1, 13), Color(1.0f, 1.0f, 1.0f, alpha * 0.6f));
			const int room = clamp((int)me.mLookY / DECK_HEIGHT, 0, getMap().mDecks - 1) * getMap().mPerDeck + clamp((int)me.mLookX / ROOM_WIDTH, 0, getMap().mPerDeck - 1);
			if (getMap().hasRoom(room))
				drawer.printText(global::mOxyfontSmall, Recti(200, 190, 0, 10), getRoomName(room), 5, withAlpha(GOLD, alpha));
		}

		void Show::renderCover(float alpha)
		{
			// A console right in front of their nose: somebody could be standing behind them, and they wouldn't know
			if (mCover <= 0.0f)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isVitals = (mCoverStation < 0);
			const float open = mCover * (2.0f - mCover);
			const int y = 38 + roundToInt((1.0f - open) * 200.0f);
			const Recti box(28, y, 344, 160);
			// Darker around it. What's behind it can't be seen anyway (except for the corners, those are round)
			const Recti behind(box.x + 2, box.y + 2, box.width - 4, std::min(box.height - 4, 240 - box.y - 2));
			const Color shade(0.0f, 0.0f, 0.03f, alpha * 0.72f * open);
			if (alpha >= 1.0f && behind.height > 0)
			{
				drawer.drawRect(Recti(0, 0, 400, behind.y), shade);
				drawer.drawRect(Recti(0, behind.y + behind.height, 400, 240 - behind.y - behind.height), shade);
				drawer.drawRect(Recti(0, behind.y, behind.x, behind.height), shade);
				drawer.drawRect(Recti(behind.x + behind.width, behind.y, 400 - behind.x - behind.width, behind.height), shade);
			}
			else
				drawer.drawRect(Recti(0, 0, 400, 240), shade);
			drawBox(drawer, box, withAlpha(0x98a0c0, alpha), withAlpha(0x39415f, alpha));
			for (int k = 0; k < 4; ++k)
			{
				const int x = (k & 1) ? (box.x + box.width - 12) : (box.x + 6);
				const int screwY = (k & 2) ? (box.y + box.height - 12) : (box.y + 6);
				drawer.drawRect(Recti(x, screwY, 6, 6), withAlpha(0xb8c0d8, alpha));
				drawer.drawRect(Recti(x + 1, screwY + 2, 4, 1), withAlpha(0x404860, alpha));
			}
			drawer.printText(global::mSonicFontB, Recti(200, box.y + 9, 0, 10), isVitals ? std::string("THE VITALS") : upper(mGame.getWorkName(mMe, mCoverStation)), 5, withAlpha(GOLD, alpha));

			// The screen
			const Recti screen(44, box.y + 27, 312, 104);
			drawer.drawRect(Recti(screen.x - 3, screen.y - 3, screen.width + 6, screen.height + 6), withAlpha(0x181c30, alpha));
			drawer.drawRect(screen, withAlpha(0x06180e, alpha));
			for (int k = 1; k < 8; ++k)
				drawer.drawRect(Recti(screen.x, screen.y + k * 13, screen.width, 1), withAlpha(0x0e3820, alpha));
			for (int k = 1; k < 13; ++k)
				drawer.drawRect(Recti(screen.x + k * 24, screen.y, 1, screen.height), withAlpha(0x0e3820, alpha));
			static const int BEAT[24] = { 0, 0, 0, 0, 0, 0, -3, -5, -3, 0, 4, -14, -30, -12, 14, 6, 0, 0, -4, -7, -5, -1, 0, 0 };
			const int middle = screen.y + screen.height / 2;
			int before = middle;
			for (int x = 0; x < screen.width; x += 3)
			{
				const float phase = (float)x * 0.055f + mClock * 7.0f;
				const int height = isVitals ? BEAT[((x + (int)(mClock * 110.0f)) / 4) % 24] : roundToInt(std::sin(phase) * 26.0f * (0.6f + 0.4f * std::sin((float)x * 0.021f - mClock * 1.7f)) + std::sin(phase * 2.7f) * 6.0f);
				const int now = middle + height;
				const int from = (x == 0) ? now : std::min(before, now);
				const int to = (x == 0) ? now : std::max(before, now);
				drawer.drawRect(Recti(screen.x + x, from - 1, 3, to - from + 3), withAlpha(0x50fc70, alpha));
				before = now;
			}
			// And there they stand
			if (!isVitals)
				mArt.drawCharacter(mIsBadnik[mMe], mFigure[mMe], Pose::WORK, mClock * 60.0f, 200.0f, (float)(screen.y + screen.height), true, Color(0.35f, 0.4f, 0.5f, alpha), 1.6f);
			for (int k = 0; k < screen.height; k += 4)
				drawer.drawRect(Recti(screen.x, screen.y + k, screen.width, 1), Color(0.0f, 0.0f, 0.0f, alpha * 0.25f));
			const char* text = isVitals ? "Who's still all right? It's all on the bottom screen" : (std::fmod(mClock, 6.0f) < 3.0f) ? "You only have eyes for your work..." : "Did you hear something behind you?";
			drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 140, 0, 10), text, 5, withAlpha(BLUE, alpha));
		}

		void Show::renderVisitor(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y);
			const auto topAt = [&](float x)  { return top + getLift(x); };
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				const Player& player = mGame.getPlayer(k);
				if (player.mStinkTicks <= 0 || player.mIsOut || player.mVent >= 0)
					continue;
				// Nobody can hide with that
				for (int i = 0; i < 7; ++i)
				{
					const float way = std::fmod(mClock * 0.5f + (float)i * 0.143f, 1.0f);
					const int size = 3 + roundToInt(way * 5.0f);
					const int x = roundToInt(player.mX + std::sin(mClock * 2.0f + (float)i * 2.1f) * 13.0f) - left;
					drawer.drawRect(Recti(x - size / 2, roundToInt(player.mY - 14.0f - way * 38.0f) - topAt(player.mX), size, size - 1), withAlpha((i & 1) ? 0x90b428 : 0x6c9024, alpha * 0.7f * (1.0f - way)));
				}
			}
			if (mLaunchWho >= 0)
			{
				// Up, up, and away: smaller and smaller, then a twinkle
				const float x = mLaunchX - (float)left;
				const float y = mLaunchY - (float)topAt(mLaunchX);
				const float way = std::min(mLaunchTime / 1.6f, 1.0f);
				const float toX = 200.0f + ((mLaunchX - mCamera.x < 200.0f) ? 90.0f : -90.0f);
				if (way < 1.0f)
				{
					const float ease = 1.0f - (1.0f - way) * (1.0f - way);
					mArt.drawCharacter(mIsBadnik[mLaunchWho], mFigure[mLaunchWho], ((int)(mLaunchTime * 14.0f) & 1) ? Pose::HURT : Pose::BALL, mClock * 60.0f, x + (toX - x) * ease, y + (52.0f - y) * ease, mLaunchX > mCamera.x + 200.0f, Color(1.0f, 1.0f, 1.0f, alpha), 1.0f - 0.93f * ease);
				}
				else if (mLaunchTime < 2.2f)
				{
					const float age = (mLaunchTime - 1.6f) / 0.6f;
					const int size = roundToInt(std::sin(age * 3.1416f) * 11.0f);
					const Color color = withAlpha(0xffffff, alpha);
					drawer.drawRect(Recti(roundToInt(toX) - size, 49, size * 2 + 1, 1), color);
					drawer.drawRect(Recti(roundToInt(toX), 49 - size, 1, size * 2 + 1), color);
					drawer.drawRect(Recti(roundToInt(toX) - size / 3, 49 - size / 3, size / 3 * 2 + 1, size / 3 * 2 + 1), withAlpha(0xffffa0, alpha));
				}
			}
			const Visitor& visitor = mGame.getVisitor();
			if (visitor.mStage == Visitor::AWAY || mGame.getPhase() != Phase::PLAYING)
				return;
			props::Prop picture = props::WAWARIO_RUN0;
			float y = visitor.mY - (float)topAt(visitor.mX) + 1.0f;
			const int ticks = visitor.mTicks;
			const bool rests = (visitor.mStage == Visitor::STAYS && visitor.mRest > 0);
			const bool runs = ((visitor.mStage != Visitor::ACTS && !rests) || (visitor.mStage == Visitor::ACTS && visitor.mGag == Gag::CARRY));
			bool isTurned = runs;			// It makes a difference where he's looking
			float back = 0.0f;				// A step back, for more room to swing
			if (visitor.mStage == Visitor::ACTS && visitor.mGag == Gag::CARRY)
			{
				static const props::Prop STEPS[4] = { props::WAWARIO_CARRY0, props::WAWARIO_CARRY1, props::WAWARIO_CARRY2, props::WAWARIO_CARRY1 };
				picture = STEPS[(ticks / 5) & 3];
			}
			else if (rests)
			{
				// There's music in his head all the time
				static const props::Prop MOVES[6][2] = {
					{ props::WAWARIO_DISCO0, props::WAWARIO_DISCO1 }, { props::WAWARIO_EGYPT0, props::WAWARIO_EGYPT1 }, { props::WAWARIO_ROBOT0, props::WAWARIO_ROBOT1 },
					{ props::WAWARIO_LAUGH0, props::WAWARIO_LAUGH1 }, { props::WAWARIO_BUTT0, props::WAWARIO_BUTT1 }, { props::WAWARIO_SWING0, props::WAWARIO_SWING2 } };
				picture = MOVES[(uint32)visitor.mGoal % 6][(ticks / 14) & 1];
			}
			else if (runs)
			{
				static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
				picture = STEPS[(visitor.mTicks / ((visitor.mStage == Visitor::STAYS) ? 9 : 5)) & 3];
			}
			else if (visitor.mGag == Gag::SQUASH && visitor.mTicks < 24)
			{
				picture = props::WAWARIO_STOMP;
				y -= std::sin((float)visitor.mTicks / 24.0f * 3.1416f) * 64.0f;
			}
			else if (visitor.mGag == Gag::SQUASH)
			{
				// He makes himself comfortable, and bounces a bit. There's somebody below him
				picture = ((visitor.mTicks / 9) & 1) ? props::WAWARIO_SIT0 : props::WAWARIO_SIT1;
				y -= 9.0f + std::fabs(std::sin((float)(visitor.mTicks - 24) * 0.17f)) * 4.0f;
			}
			else if (visitor.mGag == Gag::LAUNCH && ticks < LAUNCH_TICKS + 34)
			{
				// Deep down, trembling, and then everything he has. He nearly takes off, too
				picture = (ticks < LAUNCH_TICKS) ? props::WAWARIO_UPPER0 : props::WAWARIO_UPPER1;
				isTurned = true;
				back = 24.0f + ((ticks < LAUNCH_TICKS && ((ticks / 2) & 1)) ? 2.0f : 0.0f);
				if (ticks >= LAUNCH_TICKS)
					y -= std::sin((float)(ticks - LAUNCH_TICKS) / 34.0f * 3.1416f) * 26.0f;
			}
			else if (visitor.mGag == Gag::BONK && ticks < BONK_TICKS + 24)
			{
				picture = (ticks < BONK_TICKS - 2) ? props::WAWARIO_PUNCH0 : props::WAWARIO_PUNCH1;
				isTurned = true;
				back = 48.0f;
			}
			else if (visitor.mGag == Gag::STINK && ticks < BURP_TICKS + 56)
			{
				picture = (ticks < BURP_TICKS) ? props::WAWARIO_BURP0 : props::WAWARIO_BURP1;
				isTurned = true;
				back = 40.0f + ((ticks >= BURP_TICKS && ((ticks / 2) & 1)) ? 2.0f : 0.0f);
			}
			else if (visitor.mGag == Gag::DIZZY)
			{
				// They go round, and so does he. As a hammer thrower does
				static const props::Prop SPIN[4] = { props::WAWARIO_SPIN0, props::WAWARIO_SPIN1, props::WAWARIO_SPIN2, props::WAWARIO_SPIN3 };
				picture = SPIN[(int)((float)ticks * 0.3f / 1.5708f + 0.5f) & 3];
			}
			else if (visitor.mGag == Gag::HELP && ticks < 110)
			{
				picture = ((ticks / 6) & 1) ? props::WAWARIO_GRAB0 : props::WAWARIO_GRAB1;
				isTurned = true;
				back = 30.0f;
			}
			else if (visitor.mGag == Gag::SHOUT && ticks < 80)
			{
				picture = props::WAWARIO_SHOUT1;
				back = 34.0f + (float)((ticks / 2) & 1) * 3.0f;
			}
			else
			{
				// He laughs where he stands
				picture = ((ticks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
				back = (visitor.mGag == Gag::BONK) ? 48.0f : (visitor.mGag == Gag::STINK) ? 40.0f : (visitor.mGag == Gag::LAUNCH) ? 24.0f : (visitor.mGag == Gag::HELP) ? 30.0f : 34.0f;
			}
			back *= std::min((float)ticks / 10.0f, 1.0f);
			const float stands = visitor.mX - (float)left + (visitor.mToRight ? -back : back);
			static props::Smoother gSmoother;
			mArt.drawProp(gSmoother.update(picture), stands, y, !visitor.mToRight && isTurned, Color(1.0f, 1.0f, 1.0f, alpha));

			// He can't keep his mouth shut, either. Everybody sees something else, but that's all he has to say anyway
			static const char* const COMES[4] = { "WAWARIO TIIIME!", "NOBODY INVITED ME! WAHAHA!", "DID SOMEBODY SAY GARLIC?!", "IS THIS THE BUFFET?!" };
			static const char* const LEAVES[4] = { "TEN OUT OF TEN! WAHAHA!", "I'M A GENIUS! WAHAHA!", "SAME TIME TOMORROW!", "WHO'S THE SPY? WHO CARES!" };
			static const char* const GAGS[(int)Gag::_NUM] = { "HAVE A FIST!", "MIND THE BELLY!", "YOU'RE COMING WITH ME!", "PULL MY FINGER!", "MERRY-GO-WAWAAA!", "I CAN DO THAT, TOO!", "WAWAAAAAAAA!!!", "WAWARIOOOOO!!!" };
			const int which = (int)(mGame.getTick() - (uint32_t)visitor.mTicks) & 3;
			static const char* const MOODS[4][4] = {
				{ "YOU BOOED ME! I NEVER FORGET A BOO!", "WHO WAS THAT WITH THE BOO?! YOU!", "YOUR NAME IS ON MY LIST! IT'S A SHORT LIST!", "SAY BOO AGAIN! I DARE YOU!" },
				{ "BOO YOURSELF! WAHAHA!", "THAT'S FOR MY SONG!", "TWO THUMBS DOWN FOR YOU!", "NOW CLAP NEXT TIME!" },
				{ "MY NUMBER ONE FAN! WAWARIO HELPS!", "YOU CLAPPED! NOBODY EVER CLAPPED!", "WHERE'S MY FAN?! DON'T RUN! IT'S GOOD!", "FOR YOU I EVEN WASHED ONE HAND!" },
				{ "NOBODY TOUCHES MY FAN!", "TELL YOUR FRIENDS! IF YOU HAVE ANY!", "THAT'S THE FAN CLUB SERVICE!", "I SIGNED YOUR BACK! WAHAHA!" } };
			static const char* const STAYS[8] = { "NICE PLACE! I'LL TAKE IT!", "WHERE'S THE FRIDGE?", "I LIVE HERE NOW! WAHAHA!", "WHO'S NEXT?", "IT SMELLS CLEAN IN HERE! YUCK!", "NOBODY VOTES FOR ME! RIGHT?!", "LA LA LAAA! WAWAAA!", "IS THAT A BUTTON? CAN I EAT IT?" };
			const char* line = (visitor.mStage == Visitor::STAYS) ? ((rests && ticks < 130) ? STAYS[(uint32)visitor.mGoal / 6 % 8] : nullptr) : (visitor.mMood != Visitor::NORMAL && visitor.mStage != Visitor::ACTS) ? ((visitor.mTicks < ((visitor.mStage == Visitor::COMES) ? 150 : 130)) ? MOODS[(visitor.mMood == Visitor::ANGRY ? 0 : 2) + (visitor.mStage == Visitor::LEAVES ? 1 : 0)][which] : nullptr) : (visitor.mStage == Visitor::COMES) ? ((visitor.mTicks < 150) ? COMES[which] : nullptr) : (visitor.mStage == Visitor::LEAVES) ? ((visitor.mTicks < 130) ? LEAVES[which] : nullptr) : GAGS[(int)visitor.mGag];
			const int x = roundToInt(stands);
			if (nullptr != line && x > -20 && x < 420)
				drawer.printText(global::mOxyfontSmall, Recti(clamp(x, 85, 315) + (((visitor.mTicks / 2) & 1) ? 1 : -1), roundToInt(y) - ((visitor.mGag == Gag::CARRY && visitor.mStage == Visitor::ACTS) ? 134 : (picture == props::WAWARIO_UPPER1) ? 122 : 88), 0, 10), line, 5, withAlpha(0xffe040, alpha));
		}

		void Show::renderClimb(const Climb& climb, bool toRight, int figure, float x, float floor, float size, float alpha)
		{
			// The shutter goes up, they jump into it as a ball that gets smaller (or out of it), and it falls down again
			Drawer& drawer = EngineMain::instance().getDrawer();
			const float time = clamp(climb.mTime / CLIMB_TIME, 0.0f, 1.0f);
			const float way = climb.mIn ? time : (1.0f - time);		// 0 is outside
			const float open = std::min(clamp(way * 6.0f, 0.0f, 1.0f), clamp((1.0f - way) * 5.0f, 0.0f, 1.0f));
			const float inside = clamp((way - 0.12f) / 0.6f, 0.0f, 1.0f);
			const float ventX = climb.mX - (float)roundToInt(mCamera.x);
			const Recti hole(roundToInt(ventX) - 16, roundToInt(floor) - 23, 32, 22);
			drawer.drawRect(hole, Color(0.03f, 0.0f, 0.05f, alpha));
			const float outsideX = climb.mIn ? (climb.mFromX - (float)roundToInt(mCamera.x)) : x;
			const float scale = size * (1.0f - 0.6f * inside);
			const float light = 1.0f - 0.5f * inside;
			if (way < 0.8f)
				mArt.drawCharacter(mIsBadnik[figure], mFigure[figure], (inside > 0.0f) ? Pose::BALL : Pose::STAND, mClock * 60.0f, outsideX + (ventX - outsideX) * inside, floor - 2.0f * inside - 16.0f * std::sin(inside * PI_FLOAT), toRight, Color(light, light, light, alpha), scale);
			const int shutter = roundToInt((1.0f - open) * (float)hole.height);
			for (int y = 0; y < shutter; ++y)
			{
				static const uint32 SLATS[5] = { 0x240024, 0x6c6c90, 0x48486c, 0x48486c, 0x242448 };
				drawer.drawRect(Recti(hole.x, hole.y + y, hole.width, 1), withAlpha(SLATS[(y + hole.height - shutter) % 5], alpha));
			}
		}

		void Show::renderCatch(float alpha)
		{
			// Only on the screen of whoever got caught: who that was, and the capsule that comes down
			Drawer& drawer = EngineMain::instance().getDrawer();
			const float time = mCaught;
			const float closed = std::min(clamp(time / 0.18f, 0.0f, 1.0f), clamp((CATCH_TIME - time) / 0.22f, 0.0f, 1.0f));
			const int bar = roundToInt(120.0f * closed);
			drawer.drawRect(Recti(0, 0, 400, bar), Color(0.0f, 0.0f, 0.0f, alpha));
			drawer.drawRect(Recti(0, 240 - bar, 400, bar), Color(0.0f, 0.0f, 0.0f, alpha));
			const float open = std::min(clamp((time - 0.18f) / 0.15f, 0.0f, 1.0f), clamp((CATCH_TIME - 0.22f - time) / 0.15f, 0.0f, 1.0f));
			if (open <= 0.0f)
				return;

			const int height = roundToInt(140.0f * open);
			const int top = 104 - height / 2;
			const float since = time - CATCH_SLAM;			// The capsule is down
			const float shake = (since >= 0.0f && since < 0.4f) ? (std::sin(since * 70.0f) * 7.0f * (1.0f - since / 0.4f)) : 0.0f;
			drawer.pushScissor(Recti(0, top, 400, height));
			drawer.drawRect(Recti(0, top, 400, height), Color(0.36f, 0.03f, 0.10f, alpha));
			for (int k = 0; k < 16; ++k)
			{
				// Everything rushes past
				const int width = 60 + (k * 53) % 110;
				const int x = 400 - (int)(time * (float)(420 + (k * 97) % 380) + (float)(k * 131)) % (400 + width);
				drawer.drawRect(Recti(x, 36 + (k * 37) % 136, width, 2 + (k & 1)), Color(0.58f, 0.08f, 0.16f, alpha));
			}
			const float floor = 164.0f + shake;
			drawer.drawRect(Recti(0, roundToInt(floor), 400, 60), Color(0.12f, 0.0f, 0.05f, alpha));

			const Color white(1.0f, 1.0f, 1.0f, alpha);
			const float meX = 136.0f;
			const float SIZE = 2.0f;
			if (mCaptor >= 0)
			{
				// They come running, take a swing, and are very happy about it
				const float arrival = clamp((time - 0.25f) / 0.45f, 0.0f, 1.0f);
				const float captorX = 470.0f - 196.0f * arrival * (2.0f - arrival);
				const float windUp = clamp((time - 0.72f) / (CATCH_SLAM - 0.72f), 0.0f, 1.0f);
				const float hop = (since > 0.3f) ? std::fabs(std::sin((since - 0.3f) * 8.0f)) * 16.0f : 0.0f;
				const Vec2f stretch = (since < 0.0f) ? Vec2f(1.0f + 0.2f * windUp, 1.0f - 0.25f * windUp) : (since < 0.2f) ? Vec2f(0.85f, 1.2f) : Vec2f(1.0f, 1.0f);
				mArt.drawCharacter(mIsBadnik[mCaptor], mFigure[mCaptor], (arrival < 1.0f) ? Pose::WALK : Pose::STAND, mClock * 60.0f, captorX, floor - hop, false, white, SIZE, stretch);
			}
			if (since < 0.05f)
			{
				const bool knows = (time > 0.55f);
				mArt.drawCharacter(mIsBadnik[mMe], mFigure[mMe], knows ? Pose::HURT : Pose::STAND, mClock * 60.0f, meX + (knows ? std::sin(time * 60.0f) * 2.0f : 0.0f), floor, true, white, SIZE);
			}
			const float fall = clamp((time - CATCH_SLAM + 0.22f) / 0.22f, 0.0f, 1.0f);
			if (fall > 0.0f)
				mArt.drawCapsule(meX, floor - (1.0f - fall * fall) * 230.0f, white, SIZE);
			if (since >= 0.0f && since < 0.5f)
			{
				for (int k = 0; k < 12; ++k)
				{
					// Dust to both sides
					const float side = (k & 1) ? 1.0f : -1.0f;
					const float speed = 60.0f + (float)((k * 41) % 90);
					const int size = roundToInt((1.0f - since * 2.0f) * (float)(5 + k % 4));
					drawer.drawRect(Recti(roundToInt(meX + side * (36.0f + speed * since)) - size / 2, roundToInt(floor - 4.0f - (float)((k * 23) % 40) * since) - size / 2, size, size), Color(1.0f, 0.85f, 0.75f, alpha));
				}
			}
			if (since > 0.45f)
			{
				// And there goes the Flicky
				const float up = since - 0.45f;
				mArt.drawFlicky(mClock * 60.0f, meX - up * 40.0f, floor - 66.0f - up * 70.0f + std::sin(up * 14.0f) * 4.0f, false, white);
			}
			drawer.popScissor();
			drawer.drawRect(Recti(0, top - 3, 400, 3), withAlpha(RED, alpha));
			drawer.drawRect(Recti(0, top + height, 400, 3), withAlpha(RED, alpha));
			if (since > 0.0f && open >= 1.0f)
			{
				drawer.printText(global::mSonicFontB, Recti(200 + roundToInt(shake), 188, 0, 10), "CAUGHT!", 5, withAlpha(RED, alpha));
				drawer.printText(global::mOxyfontRegular, Recti(200, 212, 0, 10), mCatchText, 5, white);
			}
		}

		void Show::renderPeople(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y);
			const auto topAt = [&](float x)  { return top + getLift(x); };
			std::vector<Recti> names;
			for (int pass = 0; pass < 2; ++pass)
			{
				for (int k = mGame.getNumPlayers() - 1; k >= 0; --k)
				{
					const Player& player = mGame.getPlayer(k);
					const bool seesThrough = (mGame.getPlayer(mMe).mIsSpy || mGame.getPlayer(mMe).mIsOut);
					const bool climbs = (mClimbs[k].mTime >= 0.0f && !player.mIsOut);
					const float shown = (climbs ? (mClimbs[k].mIsVisible ? 1.0f : 0.0f) : mShown[k]) * alpha * ((mGame.isInvisible(k) && (k == mMe || seesThrough)) ? 0.4f : 1.0f);
					const int look = mGame.getLook(mMe, k);			// Everybody else sees who they want to be
					const int costume = (mGame.getPlayer(mMe).mHypnoTicks > 0) ? look : (player.mLooksLike >= 0 && !mGame.getPlayer(mMe).mIsOut) ? player.mLooksLike : k;
					const float size = getSize(mGame.getPlayer(costume).mModifier);
					const Visitor& visitor = mGame.getVisitor();
					const bool isWithHim = (visitor.mStage == Visitor::ACTS && visitor.mTarget == k && !player.mIsOut);
					const bool isWhirled = (isWithHim && visitor.mGag == Gag::DIZZY);
					const float whirl = isWhirled ? (float)visitor.mTicks * 0.3f : 0.0f;
					const float x = isWhirled ? (visitor.mX + std::cos(whirl) * 44.0f - (float)left) : (player.mX - (float)left);		// Round and round
					const float y = player.mY - (float)topAt(isWhirled ? visitor.mX : player.mX) - (isWhirled ? (14.0f + std::sin(whirl) * 7.0f) : 0.0f);
					const bool isThing = (mGame.isHunt() && player.mDisguise != 0);
					const bool isBehind = (mGame.isHunt() && player.mBehind >= 0);
					if (isThing && pass == 1 && k != mMe && mGame.getPlayer(mMe).mSeeks)
						continue;			// Just a thing. Isn't it?
					if (shown <= 0.0f || x < -40.0f || x > 440.0f || y < -10.0f || y > 290.0f || (player.mVent >= 0 && !climbs) || (player.mWasThrown && k != mMe))
						continue;
					const Color color(1.0f, 1.0f, 1.0f, shown);
					if (climbs && pass == 0)
					{
						renderClimb(mClimbs[k], player.mToRight, costume, x, y, size, shown);
						continue;
					}
					const Ride* ride = (player.mRide >= 0 && !player.mIsOut) ? &getMap().mRides[player.mRide] : nullptr;
					if (nullptr != ride && ride->mKind == RideKind::CANNON && player.mRideTicks < LOADING_TICKS)
						continue;				// In the barrel
					if (nullptr != ride && pass == 0)
					{
						if (ride->mKind == RideKind::ZIPLINE && player.mRideTicks > 4 && player.mRideTicks < ride->getTicks() - 4)
							rides::drawHandle(roundToInt(x), roundToInt(y), shown);
						else if (ride->mKind == RideKind::CANNON)
							rides::drawSmoke(ride->mPath[0].mX - left, ride->mPath[0].mY - topAt((float)ride->mPath[0].mX), player.mRideTicks - LOADING_TICKS, shown);
					}
					if (isThing && pass == 0)
					{
						// It sways if it walks. Things don't walk!
						const float sway = (std::fabs(player.mSpeedX) > 0.05f) ? std::fabs(std::sin(mWalked[k] * 0.35f)) * 3.0f : 0.0f;
						mArt.drawThing(player.mDisguise - 1, x + getTremble(hunt::PLAYER + k), y + 1.0f - sway, color);
						continue;
					}
					if (pass == 0)
					{
						// Whoever has been sat on is as flat as a pancake, and pops up again
						Vec2f stretch(1.0f, 1.0f);
						if (visitor.mGag == Gag::SQUASH && visitor.mTarget == k && !player.mIsOut)
						{
							if (visitor.mStage == Visitor::ACTS && visitor.mTicks >= 24)
								stretch = Vec2f(2.3f + 0.12f * std::sin((float)(visitor.mTicks - 24) * 0.34f), 0.24f);
							else if (visitor.mStage == Visitor::LEAVES && visitor.mTicks < 50)
							{
								const float way = (float)visitor.mTicks / 50.0f;
								const float height = 1.0f - 0.76f * std::cos(way * 14.0f) * (1.0f - way);
								stretch = Vec2f(1.0f + (1.0f - height) * 1.5f, height);
							}
						}
						if (player.mIsOut)
						{
							mArt.drawFlicky(mClock * 60.0f + (float)(k * 7), x, y - 8.0f + std::sin(mClock * 5.0f + (float)k) * 2.0f, player.mToRight, Color(1.0f, 1.0f, 1.0f, shown * 0.85f));
							renderEmote(k, x, y - 36.0f, shown);
						}
						else
						{
							Pose pose = Pose::STAND;
							if (isWhirled)
								pose = Pose::HURT;
							else if (nullptr != ride)
								pose = (ride->mKind == RideKind::LIFT && ride->mCount > 2 && (x + (float)left < (float)ride->mPath[1].mX || x + (float)left > (float)ride->mPath[2].mX)) ? Pose::BALL : (ride->mKind == RideKind::LIFT || ride->mKind == RideKind::ZIPLINE || ride->mKind == RideKind::BARS || ride->mKind == RideKind::PARACHUTE) ? Pose::STAND : (ride->mKind == RideKind::SLIDE) ? Pose::HURT : Pose::BALL;
							else if (!player.mOnGround && player.mRolling)
								pose = Pose::BALL;
							else if (std::fabs(player.mSpeedX) > 0.3f || !player.mOnGround)
								pose = Pose::WALK;
							else if (player.mStation >= 0 || player.mRepairs || player.mSearchTicks > 0)
								pose = Pose::WORK;
							if (mGame.isHunt() && player.mStunTicks > 0)
								pose = Pose::HURT;
							mArt.drawCharacter(mIsBadnik[costume], mFigure[costume], pose, mWalked[k], x, y, player.mToRight, (k == mMe && player.mModifier == Modifier::SHY && player.mStillTicks > 2 * TICKS) ? Color(1.0f, 1.0f, 1.0f, shown * 0.45f) : isBehind ? Color(0.75f, 0.85f, 1.0f, shown * 0.6f) : color, size, stretch);
							if (nullptr != ride && ride->mKind == RideKind::LIFT && !rides::drawPlatformOf(*ride, left, topAt(player.mX), roundToInt(x), roundToInt(y), mClock, shown))
								rides::drawLift(roundToInt(x), roundToInt(y), shown);
							if (nullptr != ride && ride->mKind == RideKind::PARACHUTE && player.mRideTicks > 14 && player.mRideTicks < ride->getTicks() - 4)
								rides::drawChute(roundToInt(x), roundToInt(y), shown);
							if (nullptr != ride && ride->mKind == RideKind::TUBE)
								rides::drawGlass(roundToInt(x), roundToInt(y), shown);
						}
						const bool knowsShield = (player.mMedic >= 0 && !player.mIsOut && (player.mMedic == mMe || mGame.getPlayer(mMe).mIsOut));
						const bool isAlert = (player.mRole == Role::VETERAN && player.mActiveTicks > 0 && (k == mMe || mGame.getPlayer(mMe).mIsOut));
						if (knowsShield || isAlert)
						{
							for (int i = 0; i < 14; ++i)
							{
								const float angle = mClock * (isAlert ? -4.0f : 1.5f) + (float)i * 0.4488f;
								drawer.drawRect(Recti(roundToInt(x + std::cos(angle) * 22.0f * size) - 1, roundToInt(y - 20.0f * size + std::sin(angle) * 25.0f * size) - 1, 3, 3), withAlpha(isAlert ? ((i & 1) ? 0xff4030 : 0xffd030) : ((i & 1) ? 0x60a0ff : 0xffffff), shown));
							}
						}
						if (player.mHackTicks > 0 && !player.mIsOut)
						{
							// Nothing but noise
							for (int i = 0; i < 9; ++i)
								drawer.drawRect(Recti(roundToInt(x) - 16 + ((i * 13 + (int)(mClock * 20.0f) * 7) % 30), roundToInt(y) - 4 - ((i * 17 + (int)(mClock * 20.0f) * 5) % 40), 6, 2), withAlpha((i & 1) ? 0x40ff80 : 0xff40c0, shown * 0.8f));
						}
						if (player.mDizzyTicks > 0 && !player.mIsOut)
						{
							for (int i = 0; i < 4; ++i)
							{
								const float angle = mClock * 6.0f + (float)i * 1.5708f;
								drawer.drawRect(Recti(roundToInt(x + std::cos(angle) * 15.0f) - 1, roundToInt(y - 46.0f * size + std::sin(angle) * 4.0f) - 1, 3, 3), withAlpha((i & 1) ? 0xffffff : 0xffe040, shown));
							}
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
					if (isWithHim && (visitor.mGag == Gag::SQUASH || visitor.mGag == Gag::CARRY || isWhirled))
						continue;			// It's down there somewhere
					int nameY = roundToInt(y) - (player.mIsOut ? 24 : (size > 1.0f) ? 70 : (size < 1.0f) ? 42 : 54);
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

					if (isThing || isBehind)
						drawArrow(drawer, roundToInt(x), nameY + 13 + roundToInt(std::sin(mClock * 5.0f + (float)k) * 1.5f), 2, 4, withAlpha((k == mMe) ? GREEN : BLUE, shown));
					if (k != mMe && !player.mIsHuman && !player.mIsOut && !mGame.getPlayer(mMe).mIsOut && !mGame.isHunt())
						drawHeart(drawer, roundToInt(x) - 3, nameY + 9, mGame.getTrust((look == mMe) ? k : look, mMe), shown);
				}
				renderIllusions(pass, names, alpha);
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

		void Show::renderIllusions(int pass, std::vector<Recti>& names, float alpha)
		{
			// They look just like the real ones. Almost: for the blink of an eye, now and then, there's something wrong with them
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			const bool knows = (me.mIsSpy || me.mIsOut);
			for (const Illusion& illusion : mGame.getIllusions())
			{
				const float shown = mTrickShown[illusion.mBy] * alpha;
				const Player& body = illusion.mBody;
				const float x = body.mX - (float)roundToInt(mCamera.x);
				const float y = body.mY - (float)(roundToInt(mCamera.y) + getLift(body.mX));
				if (shown <= 0.0f || illusion.mWaits > 0 || x < -40.0f || x > 440.0f || y < -10.0f || y > 290.0f)
					continue;
				const int as = illusion.mAs;
				const float size = getSize(mGame.getPlayer(as).mModifier);
				if (illusion.mGone > 0)
				{
					if (pass == 1)
						continue;
					const float way = 1.0f - (float)illusion.mGone / 30.0f;
					if (illusion.mClimbs)
					{
						Climb climb;
						climb.mTime = way * CLIMB_TIME;
						climb.mIn = true;
						climb.mX = illusion.mGoalX;
						climb.mFromX = body.mX;
						renderClimb(climb, body.mToRight, as, x, y, size, shown);
						continue;
					}
					// Poof!
					for (int i = 0; i < 18; ++i)
					{
						const float angle = (float)i * 0.349f + (float)(i & 3) * 0.2f;
						const float reach = (10.0f + (float)((i * 7) % 5) * 5.0f) * std::sqrt(way) * size;
						const int dot = (way < 0.5f) ? 4 : 2;
						drawer.drawRect(Recti(roundToInt(x + std::cos(angle) * reach) - dot / 2, roundToInt(y - 20.0f * size + std::sin(angle) * reach * 1.2f - way * 8.0f) - dot / 2, dot, dot), withAlpha((i % 3 == 0) ? 0xffffff : (i % 3 == 1) ? 0xfcb4fc : 0xb46cfc, shown * (1.0f - way)));
					}
					if (way < 0.35f)
						mArt.drawCharacter(mIsBadnik[as], mFigure[as], Pose::STAND, mTrickWalked[illusion.mBy], x, y, body.mToRight, Color(0.8f, 0.5f, 1.0f, shown * (0.35f - way) * 2.0f), size);
					continue;
				}
				const int every = (me.mRole == Role::DETECTIVE) ? (2 * TICKS) : (5 * TICKS);
				const bool flickers = (illusion.mTicks % every) < ((me.mRole == Role::DETECTIVE) ? 9 : 5) && illusion.mTicks > TICKS && (illusion.mTicks & 2) != 0;
				if (pass == 0)
				{
					const Pose pose = (!body.mOnGround && body.mRolling) ? Pose::BALL : (std::fabs(body.mSpeedX) > 0.3f || !body.mOnGround) ? Pose::WALK : (body.mStation >= 0) ? Pose::WORK : Pose::STAND;
					const Color color = knows ? Color(0.85f, 0.55f, 1.0f, shown * 0.6f) : flickers ? Color(0.9f, 0.75f, 1.0f, shown * 0.45f) : Color(1.0f, 1.0f, 1.0f, shown);
					mArt.drawCharacter(mIsBadnik[as], mFigure[as], pose, mTrickWalked[illusion.mBy], x, y, body.mToRight, color, size);
					continue;
				}
				int nameY = roundToInt(y) - ((size > 1.0f) ? 70 : (size < 1.0f) ? 42 : 54);
				const int nameWidth = global::mOxyfontTiny.getWidth(mNames[as]);
				for (bool isFree = false; !isFree && nameY > 30; )
				{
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
				drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), nameY, 0, 8), mNames[as], 5, knows ? withAlpha(PURPLE, shown) : (as == mMe) ? Color(1.0f, 1.0f, 1.0f, shown * 0.9f) : getNameColor(as, shown * 0.9f));
				if (!knows && as != mMe && !mGame.getPlayer(as).mIsHuman)
					drawHeart(drawer, roundToInt(x) - 3, nameY + 9, mGame.getTrust(as, mMe), shown);
			}
		}

		float Show::getTremble(int thing) const
		{
			// Somebody's looking behind it... or somebody's behind it and can't stand quite still. That's rare, and only for good eyes
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (mGame.getPlayer(k).mSearchTicks > 0 && mGame.getPlayer(k).mSearches == thing)
					return (mGame.getPlayer(k).mSearchTicks & 4) ? 1.0f : -1.0f;
			}
			if (thing < hunt::PLAYER && mGame.getSomebodyBehind(thing) < 0)
				return 0.0f;
			const int phase = (int)((mGame.getTick() + (uint32)thing * 197) % 780);
			return (phase < 10 && mGame.getHidingTicksLeft() == 0) ? ((phase & 4) ? 1.0f : -1.0f) : 0.0f;
		}

		void Show::renderHidingPlaces(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int left = roundToInt(mCamera.x);
			const int top = roundToInt(mCamera.y);
			for (size_t k = 0; k < mGame.getThings().size(); ++k)
			{
				const Thing& thing = mGame.getThings()[k];
				const int x = thing.mX - left;
				const int floor = getFloor(thing.mRoom / getMap().mPerDeck, (float)thing.mX) - top - getLift((float)thing.mX);
				if (x < -30 || x > 430 || floor < -4 || floor > 290)
					continue;
				const float light = 0.22f + 0.78f * mRoomLight[thing.mRoom];
				mArt.drawThing(thing.mKind, (float)x + getTremble((int)k), (float)floor + 1.0f, Color(light, light, light, alpha));
			}
			for (const Puff& puff : mPuffs)
			{
				const float size = puff.mTime * 2.0f;
				for (int i = 0; i < 9; ++i)
				{
					const float angle = (float)i * 0.698f;
					const int radius = std::max(roundToInt(5.0f * (1.0f - size)), 1);
					drawer.drawRect(Recti(roundToInt(puff.mX + std::cos(angle) * (8.0f + 22.0f * size)) - left - radius, roundToInt(puff.mY - 18.0f + std::sin(angle) * (8.0f + 18.0f * size)) - top - getLift(puff.mX) - radius, radius * 2, radius * 2), Color(1.0f, 1.0f, 1.0f, alpha * (1.0f - size * 0.7f)));
				}
			}
		}

		void Show::renderEyesShut(float alpha)
		{
			// No peeking!
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.01f, 0.01f, 0.05f, alpha));
			for (int k = 0; k < 46; ++k)
			{
				// What one sees with closed eyes
				const float time = mClock * 0.35f + (float)k * 0.37f;
				const float x = 200.0f + std::cos(time * 1.3f + (float)k) * (50.0f + (float)(k * 23 % 150));
				const float y = 112.0f + std::sin(time + (float)k * 2.0f) * (20.0f + (float)(k * 17 % 80));
				drawer.drawRect(Recti(roundToInt(x), roundToInt(y), 2, 2), withAlpha((k % 3 == 0) ? 0x6048c0 : (k % 3 == 1) ? 0x305090 : 0x803070, alpha * (0.3f + 0.3f * std::sin(time * 3.0f))));
			}
			mArt.drawCharacter(mIsBadnik[mMe], mFigure[mMe], Pose::WORK, mClock * 60.0f, 200.0f, 172.0f, true, Color(0.75f, 0.75f, 1.0f, alpha));
			const int ticks = mGame.getHidingTicksLeft();
			drawer.printText(global::mSonicFontB, Recti(200, 58, 0, 10), "NO PEEKING", 5, withAlpha(GOLD, alpha));
			drawer.printText(global::mSonicFontC, Recti(200, 78, 0, 20), std::to_string((ticks + TICKS - 1) / TICKS), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 186, 0, 10), (ticks > 8 * TICKS) ? "The others are looking for a place to hide" : "Almost! Did you hear something over there?", 5, withAlpha(BLUE, alpha));
		}

		void Show::renderHintBoxes(const std::vector<std::pair<std::string, uint32>>& hints, float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			for (size_t k = 0; k < hints.size(); ++k)
			{
				const int width = std::min(global::mOxyfontRegular.getWidth(hints[k].first) + 16, 398);
				const int y = 200 - (int)(hints.size() - 1 - k) * 21;
				drawBox(drawer, Recti(200 - width / 2, y, width, 19), withAlpha(hints[k].second, alpha), withAlpha(NAVY, alpha * 0.92f));
				drawer.printText(global::mOxyfontRegular, Recti(200, y + 5, 0, 10), hints[k].first, 5, withAlpha(hints[k].second, alpha));
			}
		}

		void Show::renderHuntHud(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			if (mBeatVolume > 0.02f)
			{
				// The heart, at the edges of the screen
				const float beat = mBeatVolume * (0.55f + 0.45f * clamp(1.0f - (0.35f - mBeatTime) * 3.0f, 0.0f, 1.0f)) * alpha;
				for (int k = 0; k < 6; ++k)
				{
					const Color color(0.85f, 0.05f, 0.12f, beat * 0.30f * (float)(6 - k) / 6.0f);
					drawer.drawRect(Recti(k * 5, 0, 5, 240), color);
					drawer.drawRect(Recti(395 - k * 5, 0, 5, 240), color);
				}
			}

			// How long, and how many
			const bool isHiding = (mGame.getHidingTicksLeft() > 0);
			const int ticks = isHiding ? mGame.getHidingTicksLeft() : mGame.getHuntTicksLeft();
			const int seconds = (ticks + TICKS - 1) / TICKS;
			const bool isUrgent = (seconds <= 10 && std::fmod(mClock, 0.5f) < 0.25f);
			drawBox(drawer, Recti(6, 5, 118, 17), isUrgent ? withAlpha(RED, alpha) : Color(0.75f, 0.78f, 0.95f, alpha), Color(0.04f, 0.06f, 0.2f, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(12, 10, 0, 8), isHiding ? "HIDING" : "TIME", 4, withAlpha(BLUE, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(118, 9, 0, 10), String(0, "%d:%02d", seconds / 60, seconds % 60), 6, isUrgent ? withAlpha(RED, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
			drawBox(drawer, Recti(129, 5, 92, 17), Color(0.75f, 0.78f, 0.95f, alpha), Color(0.04f, 0.06f, 0.2f, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(135, 10, 0, 8), me.mSoughtFirst ? "FOUND" : "HIDDEN", 4, withAlpha(BLUE, alpha));
			if (me.mSoughtFirst)
				drawer.printText(global::mOxyfontRegular, Recti(215, 9, 0, 10), String(0, "%d of %d", mGame.countFound(), mGame.getHuntGoal()), 6, withAlpha((mGame.countFound() >= mGame.getHuntGoal()) ? GREEN : GOLD, alpha));
			else
				drawer.printText(global::mOxyfontRegular, Recti(215, 9, 0, 10), String(0, "%d", mGame.countHidden()), 6, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(394, 6, 0, 10), getRoomName(me.getRoom()), 6, Color(1.0f, 1.0f, 1.0f, alpha));
			if (!me.mSeeks && me.mSkillTicks == 0 && !isHiding)
				drawer.printText(global::mOxyfontSmall, Recti(394, 20, 0, 10), "L: tease them!", 6, withAlpha(PURPLE, alpha));
			else if (me.mSeeks && !me.mSoughtFirst)
				drawer.printText(global::mOxyfontSmall, Recti(394, 20, 0, 10), String(0, (me.mFinds >= hunt::SECOND_CHANCE) ? "You found %d: that's a win!" : "Second chance: %d of 2 found", me.mFinds), 6, withAlpha((me.mFinds >= hunt::SECOND_CHANCE) ? GREEN : GOLD, alpha));
			else if (me.mSeeks && me.mFinds > 0)
				drawer.printText(global::mOxyfontSmall, Recti(394, 20, 0, 10), "You found " + std::to_string(me.mFinds), 6, withAlpha(GREEN, alpha));
			if (!mNotice.empty() && mNoticeTime < 2.5f)
			{
				const int width = global::mOxyfontRegular.getWidth(mNotice) + 12;
				const float show = clamp((2.5f - mNoticeTime) * 3.0f, 0.0f, 1.0f);
				drawer.drawRect(Recti(200 - width / 2, 32, width, 14), Color(0.0f, 0.0f, 0.05f, alpha * 0.55f * show));
				drawer.printText(global::mOxyfontRegular, Recti(200, 34, 0, 10), mNotice, 5, withAlpha(GOLD, alpha * show));
			}
			if (mGame.getPhase() != Phase::PLAYING || (me.mSeeks && isHiding) || me.mStunTicks > 0)
				return;

			std::vector<std::pair<std::string, uint32>> hints;
			if (me.mSeeks)
			{
				if (me.mSearchTicks > 0)
					hints.emplace_back("Is somebody there...?", GOLD);
				else
				{
					const int target = mGame.getSearchTarget(mMe);
					if (target >= 0)
					{
						const int kind = (target >= hunt::PLAYER) ? (mGame.getPlayer(target - hunt::PLAYER).mDisguise - 1) : mGame.getThings()[target].mKind;
						hints.emplace_back(std::string("X: Search the ") + THING_NAMES[clamp(kind, 0, hunt::NUM_KINDS - 1)], (me.mCooldown > 0) ? 0x9098b0 : GOLD);
					}
				}
			}
			else if (me.mBehind >= 0)
			{
				const Thing& thing = mGame.getThings()[me.mBehind];
				hints.emplace_back(std::string("Behind the ") + THING_NAMES[thing.mKind % hunt::NUM_KINDS] + "      X: come out", GREEN);
			}
			else if (me.mRide < 0)
			{
				const int thing = mGame.getThingAt(mMe);
				if (thing >= 0)
				{
					const bool isTaken = (mGame.getSomebodyBehind(thing) >= 0);
					hints.emplace_back(isTaken ? std::string("Somebody's already there") : (std::string("X: Hide behind the ") + THING_NAMES[mGame.getThings()[thing].mKind % hunt::NUM_KINDS]), isTaken ? 0x9098b0 : GOLD);
				}
				if (me.mDisguise != 0)
					hints.emplace_back("Y: be yourself again      (you can creep around)", GREEN);
				else if (me.mOnGround)
				{
					const int copy = mGame.getThingAt(mMe, hunt::COPY_REACH);
					hints.emplace_back(std::string("Y: Turn into a ") + THING_NAMES[((copy >= 0) ? mGame.getThings()[copy].mKind : me.mLastKind) % hunt::NUM_KINDS], PURPLE);
				}
			}
			if (me.mRide < 0 && me.mBehind < 0 && me.mSearchTicks == 0 && me.mDisguise == 0)
			{
				bool back = false;
				const int index = mGame.getRide(mMe, back);
				if (index >= 0 && hints.size() < 3)
					hints.emplace_back(rides::getHint(getMap().mRides[index], back), rides::getColor(getMap().mRides[index].mKind));
				if (hints.size() < 2 && me.mOnGround)
				{
					for (const Shaft& shaft : getMap().mShafts)
					{
						if (shaft.mDeck == me.getDeck() && std::fabs(me.mX - (float)shaft.mSpringX) < 18.0f)
							hints.emplace_back("Up: to the next deck", BLUE);
						if (shaft.mDeck == me.getDeck() + 1 && std::fabs(me.mX - (float)shaft.mTrapX) < 20.0f)
							hints.emplace_back("Down: through the trapdoor", BLUE);
					}
				}
			}
			renderHintBoxes(hints, alpha);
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
			if (!me.mIsSpy && !me.mIsOut && mGame.getSabotage() == Sabotage::COMMS)
				drawer.printText(global::mOxyfontSmall, Recti(164, 6, 0, 10), "? / ?", 4, withAlpha(RED, alpha));
			else if (!me.mIsSpy)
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
				else if (sabotage == Sabotage::COMMS)
					text = "NO RADIO! FIX IT " + upper(getPlaceText(getRepairRoom(sabotage), true));
				else
					text = "NO LIGHT! THE SWITCH IS " + upper(getPlaceText(getRepairRoom(sabotage), true));
				drawer.drawRect(Recti(0, 22, 400, 13), blink ? Color(0.75f, 0.1f, 0.1f, alpha * 0.85f) : Color(0.35f, 0.05f, 0.05f, alpha * 0.85f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 24, 0, 10), text, 5, Color(1.0f, 1.0f, 1.0f, alpha));
				if (mGame.getRepairPercent() > 0)
					drawer.drawRect(Recti(0, 35, 4 * mGame.getRepairPercent(), 2), withAlpha(GREEN, alpha));
			}
			if (!mNotice.empty() && mNoticeTime < 2.5f && (sabotage == Sabotage::NONE || mNoticeTime < 1.0f))
			{
				const int y = (sabotage == Sabotage::NONE) ? 26 : 40;
				const int width = global::mOxyfontRegular.getWidth(mNotice) + 12;
				drawer.drawRect(Recti(200 - width / 2, y - 2, width, 14), Color(0.0f, 0.0f, 0.05f, alpha * 0.55f * clamp((2.5f - mNoticeTime) * 3.0f, 0.0f, 1.0f)));
				drawer.printText(global::mOxyfontRegular, Recti(200, y, 0, 10), mNotice, 5, withAlpha(GOLD, alpha * std::min((2.5f - mNoticeTime) * 3.0f, 1.0f)));
			}

			const float VISIT_SECONDS = 4.5f;
			if (mVisitTime < VISIT_SECONDS && mGame.getPhase() == Phase::PLAYING)
			{
				// He comes in from one side, and leaves on the other
				const float in = clamp(mVisitTime * 4.0f, 0.0f, 1.0f);
				const float out = clamp((mVisitTime - VISIT_SECONDS + 0.3f) / 0.3f, 0.0f, 1.0f);
				const int x = roundToInt(-400.0f * (1.0f - in) * (1.0f - in) + 400.0f * out * out);
				const Visitor& visitor = mGame.getVisitor();
				const bool wantsMe = (visitor.mTarget == mMe);
				drawer.pushScissor(Recti(0, 62, 400, 46));
				drawer.drawRect(Recti(x, 62, 400, 46), Color(0.30f, 0.07f, 0.42f, alpha * 0.94f));
				for (int k = 0; k < 14; ++k)
				{
					const int stripe = (k * 32 + (int)(mClock * 40.0f)) % 448 - 32;
					drawer.drawRect(Recti(x + stripe, 62, 16, 4), withAlpha(GOLD, alpha));
					drawer.drawRect(Recti(x + 384 - stripe, 104, 16, 4), withAlpha(GOLD, alpha));
				}
				mArt.drawWawarioPortrait(Recti(x + 14, 66, 46, 38), ((int)(mClock * 8.0f) & 1) != 0, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mSonicFontC, Recti(x + 226, 69, 0, 20), wantsMe ? "WAWARIO WANTS YOU" : "WAWARIO IS HERE", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(x + 226, 91, 0, 10), wantsMe ? "Run! Or don't. He's faster anyway." : "Nobody invited him. Who is he looking for?", 5, withAlpha(GOLD, alpha));
				drawer.popScissor();
			}

			// What the buttons do right now
			if (mGame.getPhase() != Phase::PLAYING)
				return;
			if (mMap->mJob.isActive() || me.mChecks)
			{
				// It's down there. Spies who only pretend to work see who's coming, and nobody else does
				drawBox(drawer, Recti(72, 200, 256, 19), withAlpha(BLUE, alpha), withAlpha(NAVY, alpha * 0.92f));
				drawArrow(drawer, 84, 210, 2, 5, withAlpha(GOLD, alpha));
				drawArrow(drawer, 316, 210, 2, 5, withAlpha(GOLD, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 205, 0, 10), me.mChecks ? "On the bottom screen!      B: close" : "On the bottom screen!      B: stop", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				return;
			}
			if (me.mWatch != 0)
			{
				drawBox(drawer, Recti(72, 200, 256, 19), withAlpha(BLUE, alpha), withAlpha(NAVY, alpha * 0.92f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 205, 0, 10), (me.mWatch == 1) ? "<  Another camera  >      B: stop" : "D-pad: look around      B: stop", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				return;
			}
			std::vector<std::pair<std::string, uint32>> hints;
			switch (mGame.getAction(mMe))
			{
				case Game::Action::REPORT:		hints.emplace_back("X: REPORT THE CAPSULE!", RED);  break;
				case Game::Action::REPAIR:		if (!me.mRepairs) hints.emplace_back("X: Repair it", GREEN);  else hints.emplace_back("Repairing...", GREEN);  break;
				case Game::Action::WORK:		hints.emplace_back(std::string((mGame.getTrick(mMe) >= 0) ? "X: SABOTAGE!  " : me.mIsSpy ? "X: Pretend:  " : "X: ") + mGame.getWorkName(mMe, mGame.getStation(mMe)), (mGame.getTrick(mMe) >= 0) ? RED : GOLD);  break;
				case Game::Action::VENT:
				{
					int vent = 0;
					for (int k = 0; k < getMap().mVents.mCount; ++k)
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
				case Game::Action::VITALS:		hints.emplace_back("X: Check the vitals", GOLD);  break;
				case Game::Action::CAMS:		hints.emplace_back("X: Watch the cameras", GOLD);  break;
				case Game::Action::SCOPE:		hints.emplace_back("X: Look through the binoculars", GOLD);  break;
				case Game::Action::BUTTON:		hints.emplace_back("X: Call a meeting", GOLD);  break;
				default:						break;
			}
			const int victim = mGame.getVictim(mMe);
			if (victim >= 0)
				hints.emplace_back("Y: Lock up " + mNames[victim], RED);
			else if (mGame.getFakeVictim(mMe) >= 0)
				hints.emplace_back("Y: Lock up " + mNames[mGame.getIllusions()[mGame.getFakeVictim(mMe)].mAs], RED);
			if (mGame.canUseSkill(mMe))
			{
				const int fake = (me.mRole == Role::DETECTIVE && mGame.findCapsule(mMe) >= 0) ? -1 : mGame.getIllusionInReach(mMe);
				const int target = (fake >= 0) ? mGame.getIllusions()[fake].mAs : mGame.getSkillTarget(mMe);
				const std::string name = (fake >= 0) ? mNames[target] : (target >= 0) ? mNames[mGame.getLook(mMe, target)] : std::string();
				switch (me.mRole)
				{
					case Role::TRACKER:		hints.emplace_back("Y: Put a tracker on " + name, GREEN);  break;
					case Role::GUARDIAN:	hints.emplace_back("Y: Look after " + name, GREEN);  break;
					case Role::MEDIC:		hints.emplace_back("Y: Shield " + name, GREEN);  break;
					case Role::SHERIFF:		hints.emplace_back("Y: Arrest " + name + "?", RED);  break;
					case Role::HUNTSMAN:	hints.emplace_back(me.mHasProof ? ("Y: Got you, " + name + "!") : ("Y: Keep an eye on " + name), me.mHasProof ? RED : GREEN);  break;
					case Role::DETECTIVE:	hints.emplace_back((fake >= 0) ? ("Y: Something's odd about " + name + "...") : (mGame.findCapsule(mMe) >= 0) ? std::string("Y: Look for clues") : ("Y: Was it " + name + "?"), GREEN);  break;
					case Role::ENGINEER:	hints.emplace_back("Y: Fix it from here!", GREEN);  break;
					case Role::GLITCH:		hints.emplace_back("SELECT: Hack " + name, PURPLE);  break;
					case Role::MORPHLING:	if (me.mSample < 0) hints.emplace_back("SELECT: Take a sample of " + name, PURPLE);  break;
					case Role::HYPNOTIST:	if (target >= 0) hints.emplace_back("SELECT: Hypnotize " + name, PURPLE);  break;
					case Role::JANITOR:		hints.emplace_back("SELECT: Make it disappear", PURPLE);  break;
					case Role::ILLUSIONER:
					{
						const int as = (me.mTrick == Illusion::Kind::FLEEING) ? mGame.getTrickFace(mMe) : target;
						if (me.mTrick == Illusion::Kind::GUARDING)
							hints.emplace_back(me.mMarked ? "SELECT: Be seen at the mark" : "SELECT: Mark a place for your alibi", PURPLE);
						else if (as >= 0)
							hints.emplace_back((me.mTrick == Illusion::Kind::FLEEING) ? ("SELECT: " + mNames[as] + " runs to a vent") : ("SELECT: " + mNames[as] + " chases " + mNames[std::max(mGame.getTrickVictim(mMe, as), 0)]), PURPLE);
						break;
					}
					default:				break;
				}
			}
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
			if (me.mRide < 0 && !me.mIsOut && me.mVent < 0)
			{
				bool back = false;
				const int index = mGame.getRide(mMe, back);
				if (index >= 0 && hints.size() < 3)
				{
					const Ride& ride = getMap().mRides[index];
					hints.emplace_back(rides::getHint(ride, back), rides::getColor(ride.mKind));
				}
			}
			renderHintBoxes(hints, alpha);

			renderStatus(20 + ((sabotage != Sabotage::NONE) ? 18 : 0), alpha);
			if (me.mIsOut)
			{
				// The way to space comes first
				const bool wasLaunched = (mLaunchWho == mMe);
				const float caught = mCaught - (mHasCatch ? CATCH_TIME : 0.0f);
				if (mCaught >= 0.0f && caught >= 0.0f && caught < (wasLaunched ? 7.5f : 5.0f) && (!wasLaunched || mLaunchTime > 2.3f))
				{
					const std::string text = me.mWasThrown ? "That's it for this round. But you can watch how it ends!" : me.mIsSpy ? "But even a Flicky can peck at wires: SABOTAGE is still there!" : "But you go on as a Flicky, and your jobs still count!";
					const int width = std::max(global::mOxyfontSmall.getWidth(text) + 20, 280);
					drawBox(drawer, Recti(200 - width / 2, 60, width, 44), withAlpha(RED, alpha), withAlpha(NAVY, alpha * 0.92f));
					drawer.printText(global::mSonicFontB, Recti(200, 68, 0, 10), wasLaunched ? "GONE WITH A TWINKLE" : (me.mWasThrown && !mHasCatch) ? "THROWN OUT" : "LOCKED UP", 5, withAlpha(RED, alpha));
					drawer.printText(global::mOxyfontSmall, Recti(200, 87, 0, 10), text, 5, Color(1.0f, 1.0f, 1.0f, alpha));
				}
				if (hints.empty())
					drawer.printText(global::mOxyfontSmall, Recti(200, 208, 0, 10), canSpeedUp() ? "SELECT: emoji        Hold R: faster        START: leave" : "SELECT: emoji        START: leave", 5, Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
			}
			else if (hints.empty() && mGame.getPhaseTicks() < 14 * TICKS && mGame.getTick() < 20 * TICKS)
			{
				drawer.drawRect(Recti(0, 193, 400, 31), Color(0.0f, 0.0f, 0.05f, alpha * 0.6f));
				drawer.printText(global::mOxyfontSmall, Recti(200, 196, 0, 10), "Circle Pad or D-Pad: walk      A: jump, also up to the ledges", 5, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, 210, 0, 10), "The map shows who you saw where. The colored hatches are VENTS", 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::renderStarts(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			const int seconds = (mGame.getStartTicks() + TICKS - 1) / TICKS;
			drawBox(drawer, Recti(76, 6, 248, 46), withAlpha(GOLD, alpha), withAlpha(NAVY, alpha));
			if (me.mIsOut || me.mHasStart)
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, 14, 0, 10), me.mIsOut ? "THE OTHERS CHOOSE WHERE TO START" : (upper(getRoomName(me.mStarts[me.mStart])) + "!"), 5, withAlpha(GOLD, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(200, 35, 0, 8), String(0, me.mIsOut ? "%d" : "WAITING FOR THE OTHERS: %d", seconds), 5, Color(1.0f, 1.0f, 1.0f, alpha));
				return;
			}
			drawer.printText(global::mOxyfontTiny, Recti(200, 11, 0, 8), String(0, "WHERE DO YOU WANT TO START? %d", seconds), 5, (seconds <= 3) ? withAlpha(RED, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 23, 0, 10), upper(getRoomName(me.mStarts[me.mStart])), 5, withAlpha(GOLD, alpha));
			const int sway = (std::fmod(mClock, 0.6f) < 0.3f) ? 0 : 2;
			for (int side = -1; side <= 1; side += 2)
			{
				for (int i = 0; i < 6; ++i)
					drawer.drawRect(Recti(200 + side * (108 + sway - i) - (side < 0 ? 1 : 0), 28 - i, 1, 1 + i * 2), withAlpha(GOLD, alpha));
			}
			for (int k = 0; k < 3; ++k)
				drawer.drawRect(Recti(189 + k * 9, 36, 5, 3), withAlpha((k == me.mStart) ? GOLD : BLUE, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(200, 42, 0, 8), "A: START HERE", 5, Color(0.75f, 0.85f, 1.0f, alpha));
		}

		void Show::renderStatus(int y, float alpha)
		{
			// On the right: what the player can do, and when. Not into a notice in the middle
			Drawer& drawer = EngineMain::instance().getDrawer();
			if (!mNotice.empty() && mNoticeTime < 2.3f && (mGame.getSabotage() == Sabotage::NONE || mNoticeTime < 1.0f) && global::mOxyfontRegular.getWidth(mNotice) > 130)
				return;
			const Player& me = mGame.getPlayer(mMe);
			const auto print = [&](const std::string& text, uint32 color)
			{
				drawer.printText(global::mOxyfontSmall, Recti(394, y, 0, 10), text, 6, withAlpha(color, alpha));
				y += 12;
			};
			const auto getSeconds = [](int ticks)  { return std::to_string((ticks + TICKS - 1) / TICKS); };
			const uint32 GRAY = 0xb0b0c8;
			if (me.mWasThrown && !me.mIsSpy)
				return;
			if (me.mHackTicks > 0)
			{
				print("HACKED: " + getSeconds(me.mHackTicks), RED);
				return;
			}
			if (me.mHypnoTicks > 0 && !me.mIsOut)
				print("Who is who? " + getSeconds(me.mHypnoTicks), PURPLE);
			if (mGame.isHunter(mMe) && !me.mIsOut)
				print((me.mCooldown > 0) ? ("Next capsule: " + getSeconds(me.mCooldown)) : std::string("Capsule ready!"), (me.mCooldown > 0) ? GRAY : RED);
			if (me.mIsSpy && mGame.getSabotage() == Sabotage::NONE)
				print((mGame.getSabotagePause() > 0) ? ("Sabotage: " + getSeconds(mGame.getSabotagePause())) : std::string("Sabotage ready!"), (mGame.getSabotagePause() > 0) ? GRAY : RED);

			if (me.mRole != Role::NONE && (!me.mIsOut || me.mRole == Role::GUARDIAN) && !me.mWasThrown)
			{
				const std::string name = getRoleName(me.mRole);
				const char* const key = mGame.isHunter(mMe) ? "SELECT" : "Y";
				const uint32 ready = mGame.isHunter(mMe) ? PURPLE : GREEN;
				if (me.mActiveTicks > 0)
				{
					const std::string left = getSeconds(me.mActiveTicks);
					print((me.mLooksLike >= 0) ? ("You look like " + mNames[me.mLooksLike] + ": " + left) : (me.mRole == Role::PHANTOM || me.mRole == Role::SWOOPER) ? ("Invisible: " + left) : (me.mRole == Role::VETERAN) ? ("ON ALERT: " + left) : ("Too hot in here: " + left), GREEN);
				}
				else if (mGame.isBlocked(mMe) && me.mRole != Role::ENGINEER && me.mRole != Role::NOISEMAKER && me.mRole != Role::SWAPPER && me.mRole != Role::VIGILANTE)
					print(name + ": no radio", GRAY);
				else
				{
					bool isUsed = false;			// For the last time
					std::string what = key;
					switch (me.mRole)
					{
						case Role::NOISEMAKER:
						case Role::SWAPPER:
						case Role::JESTER:
						case Role::VIPER:		what.clear();  break;
						case Role::TRACKER:		if (me.mTracks >= 0) { what = mNames[me.mTracks];  isUsed = true; }  break;
						case Role::MEDIC:		isUsed = (me.mUses <= 0);  what = isUsed ? "shield used" : "Y next to one";  break;
						case Role::ENGINEER:	isUsed = (me.mUses <= 0);  what = isUsed ? "vents only" : "vents, repairs";  break;
						case Role::VETERAN:		isUsed = (me.mUses <= 0);  what = isUsed ? std::string("too tired") : ("Y (" + std::to_string(me.mUses) + "x)");  break;
						case Role::SHERIFF:		what = "Y next to one";  break;
						case Role::VIGILANTE:	isUsed = (me.mUses <= 0);  what = isUsed ? "no more guesses" : "one guess";  break;
						case Role::HUNTSMAN:
							isUsed = (me.mPrey >= 0);
							what = (me.mPrey < 0) ? std::string("Y next to one") : me.mHasProof ? ("ARREST " + mNames[me.mPrey] + "!") : (mNames[me.mPrey] + ", " + getSeconds(me.mPreyTicks));
							break;
						case Role::DETECTIVE:	what = (me.mFindingWho >= 0) ? ((me.mFinding == 2) ? ("it was " + mNames[me.mFindingWho] + "!") : ("not " + mNames[me.mFindingWho])) : (me.mScene >= 0) ? std::string("Y next to one") : std::string("find a capsule");  break;
						case Role::GUARDIAN:	what = me.mIsOut ? "Y next to one" : "later on";  break;
						case Role::GLITCH:		what = "SELECT, hack";  break;
						case Role::MORPHLING:	what = (me.mSample >= 0) ? ("SELECT, " + mNames[me.mSample]) : std::string("get a sample");  break;
						case Role::ESCAPIST:	what = me.mMarked ? "SELECT, back!" : "SELECT, mark";  break;
						case Role::JANITOR:		what = "at a capsule";  break;
						case Role::ILLUSIONER:
							what = mGame.hasIllusion(mMe) ? std::string("at work...") : (std::string("SELECT, ") + getTrickName(me.mTrick));
							isUsed = mGame.hasIllusion(mMe);
							break;
						default:				break;
					}
					if (what.empty())
						print(name, ready);
					else if (me.mSkillTicks > 0 && !isUsed)
						print(name + ": " + getSeconds(me.mSkillTicks), GRAY);
					else
						print(name + ": " + what, isUsed ? BLUE : ready);
				}
				if (me.mRole == Role::ILLUSIONER && !me.mIsOut)
					print(std::string("L: ") + getTrickName(me.mTrick) + ((me.mTrick == Illusion::Kind::GUARDING) ? (me.mMarked ? " (marked)" : " (mark it)") : ""), PURPLE);
				if (me.mRole == Role::GLITCH && !me.mIsOut && me.mActiveTicks == 0)
					print((me.mOtherTicks > 0) ? ("Disguise: " + getSeconds(me.mOtherTicks)) : std::string("L: disguise"), (me.mOtherTicks > 0) ? GRAY : PURPLE);
			}
			if (me.mModifier != Modifier::NONE && !me.mIsOut)
			{
				if (me.mModifier == Modifier::LOVER && me.mLover >= 0)
					print("In love with " + mNames[me.mLover], 0xff90c0);
				else if (me.mModifier == Modifier::BARRY)
					print((me.mCalls > 0) ? "Button Barry: L" : "Button Barry", (me.mCalls > 0 && mGame.canUseOther(mMe)) ? GREEN : GRAY);
				else
					print(getModifierName(me.mModifier), GRAY);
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
				{
					if (capsule.mIsOld && &capsule != mGame.getReported())
						continue;
					locked += (locked.empty() ? "" : ", ") + mNames[capsule.mWho];
				}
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

		std::vector<int> Show::getChat() const
		{
			// If Wawario has been here, he thinks he's part of the meeting. Nobody listens, and nothing he says counts, so it's only made up on the screen:
			//  a negative number is what he has to say after that line. Every console comes to the same nonsense
			std::vector<int> chat;
			const std::vector<Line>& lines = mGame.getLines();
			const bool isAround = mGame.isWawarioAround();
			int last = -1;
			int count = 0;
			for (int k = 0; k < (int)lines.size(); ++k)
			{
				chat.push_back(k);
				if (isAround && lines[k].mSay == Say::OPINION)
				{
					// He only hears every second one. That's still more than usual
					last = k;
					if (std::count_if(lines.begin(), lines.begin() + k, [](const Line& line) { return line.mSay == Say::OPINION; }) % 2 == 0 && mGame.getTick() > lines[k].mTick + 40)
						chat.push_back(-1 - k);
					continue;
				}
				if (isAround && lines[k].mSay == Say::WAWARIO)
				{
					// Oh, he's got an answer to that. To everything!
					last = k;
					if (mGame.getTick() > lines[k].mTick + 40)
						chat.push_back(-1 - k);
					continue;
				}
				if (!isAround || k < 1 || count >= 7 || (last >= 0 && k - last < 3))
					continue;
				const uint32 dice = ((lines[k].mTick + (uint32)k * 77u) * 2654435761u) >> 16;
				if (last >= 0 && dice % 5 > 1)
					continue;
				last = k;
				++count;
				if (mGame.getTick() > lines[k].mTick + 40)
					chat.push_back(-1 - k);
			}
			return chat;
		}

		bool Show::isWawarioTalking() const
		{
			if (mGame.hasRapped() && mGame.isWawarioAround())
				return true;
			const std::vector<int> chat = getChat();
			return std::any_of(chat.begin(), chat.end(), [](int line) { return line < 0; });
		}

		std::string Show::getNonsense(int line) const
		{
			// % is anybody, @ is who has just said something, & is who it was about, and # is the place
			static const char* const HELLOS[] = { "WAHAHA! DID YOU MISS ME?!", "WAWARIO IS HERE! YOU CAN START NOW!", "MOVE OVER! THIS IS MY CHAIR!", "A MEETING?! AND NOBODY ORDERED PIZZA?!",
				"HELLO, LOSERS! WHO DIED? NOBODY? BORING!", "I HEARD TALKING! I LOVE MY OWN TALKING!", "SORRY I'M LATE! I'M NOT SORRY! OR LATE!", "I WASN'T INVITED! SO I CAME TWICE!" };
			static const char* const RETURNS[] = { "I'M BACK! THROWING ME OUT WAS FUN! AGAIN!", "NICE THROW! TWO OUT OF TEN! WAHAHA!", "WHO PUT A WALL IN FRONT OF MY HOLE?!", "I MADE A WINDOW! THAT'S NINE BILLION RINGS!", "DID YOU MISS ME?! I MISSED THE DOOR!", "SPACE WAS CLOSED! SO I CAME HOME!" };
			static const char* const BLAMES[] = {
				"IT WAS %! I SAW NOTHING!", "%! YOU SMELL LIKE A SPY! OR LIKE FISH!", "THROW OUT %! I WANT THAT CHAIR!", "% ATE MY GARLIC! GUILTY!",
				"I SAW % WALKING! WITH FEET!", "% IS TWO BADNIKS IN A TRENCH COAT!", "MY LEFT SHOE SAYS IT'S %!", "% BLINKED! TWICE! WHO DOES THAT?!",
				"HARD EVIDENCE: % IS UGLY! WAHAHA!", "IT'S %! OR %! OR BOTH! OR ME!", "% OWES ME NINE BILLION RINGS!", "I ASKED A CRATE. THE CRATE SAYS: %!",
				"%, WHERE WERE YOU IN 1994?!", "% BREATHES VERY SUSPICIOUSLY!", "I VOTE FOR %! ELEVEN TIMES!", "I SAT ON %. FELT LIKE A ROBOT!",
				"% HAS ELBOWS! SPIES HAVE ELBOWS!", "IF % ISN'T THE SPY, I EAT MY CAP! AGAIN!", "% SAID GOOD MORNING! IT WAS NIGHT!", "I LICKED %! TASTES LIKE BATTERIES!",
				"% IS UPSIDE DOWN! OH, WAIT! THAT'S ME!", "%! CONFESS! WHAT DID I DO?!", "I DREAMED OF %! ARREST MY PILLOW!", "% + % = SPY! THAT'S SCIENCE!",
				"% IS TOO QUIET! % IS TOO LOUD! I'M PERFECT!", "I'VE NEVER SEEN %! WHO'S %?!", "% DIDN'T LAUGH AT MY BUTT! GUILTY!", "%'S MOM CALLED! SHE SAYS IT'S %!" };
			static const char* const NONSENSE[] = {
				"I WAS IN THE FRIDGE! ALL DAY!", "WHO'S THE SPY? IS IT A SANDWICH?", "I DID ALL THE JOBS! WITH MY BUTT!", "OBJECTION! I'M HUNGRY!",
				"CAN WE VOTE FOR LUNCH INSTEAD?", "WAAAAAAAAAAAAAAAA!", "I'M NOT THE SPY! I'M THE BOSS!", "THE VENTS ARE TOO SMALL! I TRIED! TWICE!",
				"I FARTED! DON'T TELL ANYBODY!", "THIS TABLE TASTES TERRIBLE!", "IF I'M THE SPY, WHERE'S MY MONEY?!", "I PRESSED THE BUTTON! WHICH BUTTON? ALL OF THEM!",
				"SHHH! I'M THINKING! ...DONE! NOTHING!", "I CAN COUNT TO WAWA!", "MY CAP IS TOO LOW! WHO TURNED OFF THE LIGHTS?!", "I TRADED THE ENGINE FOR A HAM! GOOD HAM!",
				"FUN FACT! I DON'T KNOW ANY!", "WAWA! WAWAWA! WA? WA!", "I FOUND A CAPSULE! IT WAS A TOILET! NOW IT ISN'T!", "WHO WANTS TO SEE ME EAT A CHAIR?!",
				"I HAVE A PLAN! STEP ONE: WAWA! STEP TWO: ALSO WAWA!", "MY NOSE IS RINGING! HELLO? IT'S FOR YOU!", "I'M ALLERGIC TO MEETINGS! AND TO SHIRTS!",
				"I PUT GARLIC IN THE ENGINE! YOU'RE WELCOME!", "THE FLOOR STARTED IT!", "I WON! WHAT ARE WE PLAYING?!", "I PUNCHED THE MOON ONCE! IT SAID SORRY!",
				"DO THESE PANTS MAKE ME LOOK RICH?!", "MY THUMBS ARE ON THE RIGHT SIDE NOW!", "I'M DOING MY TAXES! WITH MY FEET! BURP!", "QUIET! MY BELLY IS TALKING! IT SAYS WAWA!",
				"I WROTE A SONG! IT'S ALL TUBA! NO SONG!", "BREAKING NEWS! I BROKE THE NEWS!", "WHO PUT WATER IN THE WATER?!", "I'M NOT YELLING! THIS IS MY INDOOR FIST!" };

			// What he answers if somebody talks to him. He gets about one word of it
			static const char* const ANSWERS[NUM_WAWARIO_FIRST][6] = {
				{ "OUT?! I'M ALREADY OUT! OF GARLIC!", "NO, YOU GET OUT! I PAID NOTHING FOR THIS SEAT!", "FINE! I'M LEAVING! ...I'M BACK! DID YOU CRY?!", "MAKE ME! NO, WAIT! MAKE ME A SANDWICH!", "GET OUT OF WHERE? MY SHOES?! NEVER!", "THE DOOR IS TOO SMALL! CUT IT WIDER!" },
				{ "I AM?! ABOUT WHAT?! WHO CARES! WAHAHA!", "RIGHT? NO! LEFT! ALWAYS LEFT!", "FINALLY, A GENIUS! ALMOST LIKE ME!", "OF COURSE! NOW GIVE ME YOUR SHOES!", "@ IS MY BEST FRIEND! WHO'S @?!", "THEN IT'S DECIDED! WE EAT %!" },
				{ "THINK?! NO THANKS, I JUST ATE!", "I THINK, THEREFORE I HAM!", "I THINK IT'S TUESDAY! ARREST TUESDAY!", "MY BRAIN SAYS %! MY BELLY SAYS PASTA!", "I THINK WITH MY FISTS! THEY SAY: OW!", "THINKING... THINKING... I SMELL TOAST!" },
				{ "ASKED? NO, I'M WAWARIO! ASKED IS MY COUSIN!", "I ASKED ME! AND I SAID YES! TWICE!", "NOBODY?! TELL NOBODY I SAID HELLO!", "THEN ASK ME! ...I DON'T KNOW! NEXT!", "GOOD! BECAUSE THE ANSWER IS SOUP!", "NOBODY OWES ME MONEY, TOO!" },
				{ "IN? I CAME THROUGH THE WALL! NICE WALL! IT WAS!", "THE DOOR WAS CLOSED! NOW IT'S FLAT!", "LET?! NOBODY LETS WAWARIO! WAWARIO LETS!", "% DID! FOR HALF A COOKIE!", "I WAS BORN IN THIS CHAIR! JUST NOW!", "I LIVE HERE! IN THE BOTTOM DRAWER!" },
				{ "ME?! I CAN'T EVEN SPY MY OWN FEET!", "WRONG! I'M TWO SPIES! NO, THREE! I'M WIDE!", "SPY? I THOUGHT YOU SAID PIE! WHERE'S THE PIE?!", "I CONFESS! I ATE THE EVIDENCE! NEEDED SALT!", "IF I WAS A SPY, I'D HAVE A TINY MUSTACHE!", "SHHH! NOT SO LOUD! WAWARIO CAN HEAR YOU!" },
				{ "UNDER THE TABLE! DON'T LOOK UNDER THE TABLE!", "WHERE WAS I? WHERE WASN'T I! I'M HUGE!", "IN THE VENT! ONLY MY LEFT HALF!", "WITH MY ALIBI! HIS NAME IS HAM!", "I WAS WEARING PANTS! WHERE? ON MY HEAD!", "IN THE BATHROOM! IT'S A POOL NOW!" },
				{ "STOP? OK! ... ... ... I'M BACK!", "TALKING?! THIS IS SINGING! WAAAWAAAWAAA!", "I CAN'T HEAR YOU! I'M TALKING!", "PLEASE? THAT'S A FUNNY NAME! HI, PLEASE!", "I ONLY TALK WHEN I'M AWAKE! OR ASLEEP!", "STOP IS MY MIDDLE NAME! FULL STOP? NO STOP!" },
				{ "THANKS! I CAN'T SEE ANYTHING!", "CAP? THAT'S MY FOREHEAD! IT'S RIPE!", "IT'S FULL OF SOUP! WANT A SIP?!", "NOT FOR SALE! NINE RINGS! EIGHT! TAKE IT!", "NICE FACE, @! WHERE DID YOU FIND IT?!", "THERE'S A SMALLER CAP UNDER IT! AND IT BITES!" },
				{ "GARLIC?! WHERE?! THE MEETING IS OVER!", "WANT? I ALREADY ATE IT! AND THE PLATE!", "I'M SWEATING GARLIC! TASTE MY ARM!", "SOME?! ALL! ALL OF THE GARLIC!", "NO THANKS, I'M ON A DIET! JUST THE BUCKET!", "@ FOR PRESIDENT! OF GARLIC!" },
				{ "TWO PLUS TWO IS WAWA! NEXT!", "THAT'S A TRICK! THERE'S NO TWO!", "TWENTY-TWO! I'M A MATH TEACHER! IN JAIL!", "PLUS?! I ONLY DO MINUS! GIVE ME YOUR RINGS!", "FISH! IS IT FISH? IT'S FISH!", "ONE... TWO... MANY... WAWA! DONE!" },
				{ "THANK YOU! I'VE BEEN PRACTICING!", "THAT WAS MY PERFUME! IT'S CALLED: FRIDAY!", "IT WAS %! NO! I'M TOO PROUD! IT WAS ME!", "STINKS? THAT'S THE SMELL OF WINNING!", "WAIT UNTIL THE NEXT ONE! IT HAS A NAME!", "WAS THAT ME?! I WAS WONDERING, TOO!" }
			};
			static const char* const MORE_ANSWERS[NUM_WAWARIO_TALKS - NUM_WAWARIO_FIRST][2] = {
				// About the cap
				{ "OFF? THERE'S ANOTHER CAP UNDER IT!", "I CAN'T! IT'S HOLDING MY BRAIN IN!" },
				{ "SEE? I SMELL MY WAY AROUND! @ SMELLS BLUE!", "I HAVEN'T SEEN ANYTHING SINCE 1994!" },
				{ "I LEFT THEM AT HOME! THEY'RE WATCHING TV!", "EYES ARE FOR COWARDS!" },
				{ "A CHAIR! A RUDE CHAIR!", "YOU'RE MY DENTIST! AND I'M NOT PAYING!" },
				{ "SHHH! HE DOESN'T KNOW THAT I KNOW!", "THE CAP SAYS NO! THE CAP SAYS RUN!" },
				// About soup
				{ "NO! IT'S SHOE IN MY SOUP!", "IT'S THE SOUP OF THE DAY! WHICH DAY? YES!" },
				{ "I ATE THE BOWL! IT WAS THE STARTER!", "THE BOWL IS ON HOLIDAY!" },
				{ "THEN WHY IS MY FOOT FULL?!", "TELL THAT TO MY OTHER BOWL! THE LEFT ONE!" },
				{ "FOOT! WITH A HINT OF FOOT!", "TUESDAY! IT'S BEEN TUESDAY SINCE MARCH!" },
				{ "WELCOME TO THE FAMILY! HERE'S YOUR SHOE!", "NO SPOONS! WE DRINK LIKE HORSES!" },
				// About a stolen shoe
				{ "WHICH ONE? I ATE THE LEFT ONE!", "IT'S A HAT NOW! SHOW SOME RESPECT!" },
				{ "I'M WEARING NINE! THAT'S HOW!", "THEN WHY IS IT LAUGHING?!" },
				{ "TWO SO FAR! THE YEAR IS YOUNG!", "LIAR! I COUNTED! ONE! AND THE OTHER ONE!" },
				{ "IT FITS MY NOSE! LOOK! HONK!", "THE SHOE IS RIGHT! MY FOOT IS WRONG!" },
				{ "NO THANKS! SHOES ARE STUPID!", "I DON'T WANT THEM! THEY HAD FEET IN THEM!" },
				// About the real one
				{ "NO! HE'S IN THE BATHROOM! SINCE MAY!", "REAL? I'M EXTRA REAL! WITH CHEESE!" },
				{ "HERE'S MY PASSPORT! IT SAYS: HAM!", "LOOK! A PICTURE OF ME! AS A HAM!" },
				{ "I WAS YOUNG! I NEEDED THE HAM!", "THAT'S MY GOOD SIDE!" },
				{ "THEN WHO HAVE I BEEN EATING?!", "WE TAKE TURNS! TODAY I'M THE LOUD ONE!" },
				{ "HAM FOR PRESIDENT! DOWN WITH ME!", "TRAITOR! THE HAM WAS NICE TO YOU!" },
				// About numbers
				{ "ONE! TWO! MANY! LUNCH!", "OF COURSE! ELEVEN! TWELVE! LUNCH!" },
				{ "IT'S BETWEEN TWELVE AND ONE! LOOK IT UP!", "THEN WHAT COMES BEFORE DINNER, SMARTY?!" },
				{ "DON'T YOU DARE AGREE WITH ME!", "ALMOST IS MY FAVORITE NUMBER!" },
				{ "DINNER! I'M A SCIENTIST!", "A BIGGER BELLY! THAT'S GEOMETRY!" },
				{ "MATH IS OVER! TELL THE CHILDREN!", "WHERE'S MY PRIZE?! IS IT LUNCH?!" },
				// About a chair
				{ "IT SAYS WAWARIO ON IT! IN GRAVY!", "WRONG! IT'S MY BUTT'S CHAIR! ASK IT!" },
				{ "I GAVE IT FREEDOM! FROM LEGS!", "IT WAS TOO TALL! NOW IT'S A FLOOR!" },
				{ "THEN IT CAN HAVE YOURS!", "SNAKES DON'T! AND NOBODY YELLS AT SNAKES!" },
				{ "IT BIT ME! LOOK! NO, LOWER!", "HISSSS! SEE?! THAT WASN'T ME!" },
				{ "GOOD! IT SMELLS FEAR! AND FEET!", "HOLD MY HAND! NOT THAT ONE! THE BIG ONE!" },
				// About a lamp
				{ "MY WIFE! SHE'S VERY BRIGHT!", "SHHH! SHE'S SLEEPING! SOMEBODY SWITCHED HER OFF!" },
				{ "A LAMP?! WE'VE BEEN MARRIED FOR SIX YEARS!", "DON'T LISTEN TO @, DARLING! YOU GLOW!" },
				{ "SHE SAID YES! SHE BLINKED TWICE!", "IT WASN'T MY IDEA! SHE ASKED ME!" },
				{ "HOW DARE YOU! SHE'S IN A GOOD MOOD!", "I TRIED! SHE TURNED ME OFF!" },
				{ "SHE FORGIVES YOU! SHE'S A WARM PERSON!", "TOO LATE! SHE'S LEAVING ME FOR @!" },
				// About his family
				{ "THE FRIDGE! BORN AND RAISED!", "FROM THE FRIDGE! SECOND SHELF!" },
				{ "THEN WHY AM I SO COOL?!", "MY BROTHER WAS! HE'S A YOGURT!" },
				{ "WE'RE VERY CULTURED!", "ONLY MY BROTHER! DAD IS A SAUSAGE!" },
				{ "EXPIRED! BUT HE'S STILL GROWING!", "GREEN! HE'S NEVER LOOKED BETTER!" },
				{ "HE SAYS HI! WITH FUR!", "I CAN'T! I HAD BREAKFAST!" },
				// About rings
				{ "I PAID YOU BACK! TOMORROW!", "YOU'LL GET THEM TOMORROW! LIKE YESTERDAY!" },
				{ "HERE! IT'S AN ONION! SAME THING!", "DEAL! ONE ONION RING! WITHOUT THE RING!" },
				{ "DON'T CRY! OH, THAT'S THE ONION!", "COLLECT A HUNDRED AND YOU STINK FOREVER!" },
				{ "NOW YOU'VE HURT ITS FEELINGS! ALL LAYERS!", "THEN GIVE IT BACK! PLUS TWO! FOR THE RIDE!" },
				{ "WITH INTEREST! THAT'S A WHOLE SALAD!", "NINE BILLION! OR A HUG! NO! ONIONS!" },
				// About yelling
				{ "I'M NOT YELLING! I'M WHISPERING FROM FAR AWAY!", "WHAT?! I CAN'T HEAR YOU! I'M YELLING!" },
				{ "I LEFT IT OUTDOORS!", "THIS IS IT! THE OTHER ONE BREAKS SHIPS!" },
				{ "wawa. ...OW! NEVER AGAIN!", "I AM WHISPERING! IN CAPITAL LETTERS!" },
				{ "BECAUSE IT'S FUN! ADMIT IT!", "WELCOME TO THE LOUD SIDE!" },
				{ "DRINK SOME WATER! LOUD WATER!", "LET IT OUT! ALL OF IT! WAAAAAA!" },
				// About a door
				{ "WE HAD A FIGHT! IT STARTED IT!", "I OPENED IT! ALL OF IT!" },
				{ "IT SAID PUSH! SO I PUNCHED!", "DOORS ARE JUST SHY WALLS!" },
				{ "I DID! WITH MY FACE!", "KNOCK KNOCK! WHO'S THERE? NOT THE DOOR!" },
				{ "SORRY, DOOR! IT'S NOT YOU, IT'S YOUR HINGES!", "IT SHOULD APOLOGIZE TO MY NOSE!" },
				{ "YOU TALK TO DOORS?! WEIRDO!", "DOORS LIE! LOOK AT IT! LYING THERE!" },
				// About a crate
				{ "EASY! IT'S THAT CRATE! LOOK AT ITS FACE!", "FOUND THEM! IT'S THE CRATE! CASE CLOSED!" },
				{ "THAT'S WHAT A CRATE WOULD SAY!", "IT HAS A LID! WHAT IS IT HIDING?!" },
				{ "WHOSE SOCKS?! AHA! SPY SOCKS!", "THEN THE SOCKS DID IT! TOGETHER!" },
				{ "NOW YOU'RE THINKING! DOES IT HURT?!", "TOO QUIET! ALMOST LIKE A CRATE!" },
				{ "NO! SHE HAS A FAMILY! OF SOCKS!", "JUSTICE! NOW WHO WANTS SOCKS?!" },
				// About the sea
				{ "IT'S SALTY! IT'S WET! IT'S GOT FISH! SOUP!", "THEN WHY DOES IT COME WITH FISH IN IT?!" },
				{ "IT WAS! YOU LET IT GET COLD! ALL OF IT!", "TELL THAT TO LAVA REEF! THAT'S CHILI!" },
				{ "THOSE ARE THE NOODLES!", "THEY'RE NOT SWIMMING! THEY'RE SEASONING!" },
				{ "CRACKERS! DUH!", "THE EDGE OF THE PLATE! DON'T EAT THE UMBRELLAS!" },
				{ "YES! AND YOU NEVER PAID! WAITER!", "AND YOU DIDN'T EVEN WASH! YOU'RE THE FLAVOR!" },
				// Confused
				{ "NO IDEA! I ONLY SAY THEM!", "MEAN?! I'M VERY NICE! TAKE THAT BACK!" },
				{ "SENSE? I HAD ONE! I SAT ON IT!", "THANK YOU! I WORKED HARD ON THAT!" },
				{ "WHO? ME? WHEN? WHAT? LUNCH?", "NO! THAT WAS MY BELLY! LET IT FINISH!" },
				{ "I FEEL EVERYTHING! MOSTLY ITCHY!", "I CAN'T FEEL MY MUSTACHE!" },
				{ "I'VE BEEN LOST SINCE BREAKFAST! FOLLOW ME!", "LOST? I WON! AGAINST THE MAP!" },
				{ "YES! KNOCK KNOCK! WAWA! WAHAHAHA!", "NO! THIS IS A SANDWICH! PAY ATTENTION!" },
				{ "WAAAAAAAA... WAAAAAAAAA... FORGOT IT!", "AGAIN?! I DIDN'T LISTEN THE FIRST TIME!" },
				{ "WORK?! WHO SAID WORK?! CALL THE POLICE!", "I'M THE MANAGER! OF THIS CORNER!" },
				// Annoyed
				{ "TOO LATE! TASTES LIKE @!", "BUT IT LICKED ME FIRST!" },
				{ "THAT'S CALLED THINKING! STOP IT!", "GOOD! MINE'S EMPTY! WE CAN SHARE!" },
				{ "MOM?! TELL HER I'M A DOCTOR! WAWA, M.D.!", "NOT MOM! SHE PUNCHES HARDER THAN ME!" },
				{ "DUMBER?! WAIT UNTIL YOU SEE ME TOMORROW!", "I'M NOT EVEN TRYING YET! WATCH! ...DUH!" },
				{ "NICE TO MEAT YOU, TOO! WHERE'S THE MEAT?!", "THEN WHY ISN'T ANYBODY WRESTLING?!" },
				{ "THERE'S ONE IN THE FRIDGE! HE'S COLD!", "ANOTHER ONE?! I'D HAVE TO SHARE THE PANTS!" },
				{ "STOP? OK! ... ... ... DID YOU MISS ME?!", "I CAN'T! I'M DOWNHILL!" },
				{ "LUNCH IS THE FIGHT! THE LASAGNA HAS A KNIFE!", "DEAL! BRING TWO FISTS AND A NAPKIN!" },
				// Desperate
				{ "WHERE?! IS IT A BIG PIE?!", "I KNOW! I'VE HIRED THEM!" },
				{ "WHO'S SPY? DOES SPY HAVE SNACKS?", "FINE! SPY, GO TO YOUR ROOM!" },
				{ "IT WAS ME! GOODBYE! I WAS SO YOUNG!", "GONE? I THOUGHT THIS WAS A BIRTHDAY!" },
				{ "I WIN! WHAT WERE WE PLAYING?!", "NOBODY WINS! EXCEPT ME! WAHAHA!" },
				{ "I WAS A SWAN! LOOK AT US NOW!", "IT GOES AWAY! LIKE HAIR!" },
				{ "A POINT?! WHERE?! GET IT OFF ME!", "NO, IT'S A SPOON! LOOK! SPOON!" },
				{ "GREEN IS SO LOUD TODAY! SHUT UP, GREEN!", "WHAT DOES PURPLE SAY?! IS IT ABOUT ME?!" },
				{ "VOTE? I ATE THE BOX! IT WAS A BOX, RIGHT?!", "I VOTE WE DON'T! ALL FOR ME? ME! DONE!" },
				// And that was it
				{ "WAWA!!!", "WATCH YOUR LANGUAGE, @!" },
				{ "WAWA! BUT WITH A HARD W! WAWA!", "I'VE NEVER HEARD IT SAID SO BEAUTIFULLY!" },
				{ "KNEEL! NO, LOWER! I DROPPED A MEATBALL!", "I MAKE @ THE DUKE OF THE TOILET!" },
				{ "FINALLY WE MEET! WHERE'S YOUR PICKLE?!", "DON'T SAY THAT! I'M STILL HUNGRY!" },
				{ "THEN I'M @! OH NO! I'M UGLY!", "NICE TO MEET ME! I'M A BIG FAN!" },
				{ "WAAAAAAAAAAAAAAAAAAAAAAAAAAA!", "SHHH! YOU'LL WAKE UP THE BADNIKS! WAAAAA!" },
				{ "CHECK YOUR UNDERPANTS! THERE'S A NAME IN IT!", "YOU'RE THE LAMP! IT ALL MAKES SENSE NOW!" },
				{ "I DO! YOU MAY NOW KISS THE LID!", "SHE'S TOO GOOD FOR ME! SHE HAS CORNERS!" }
			};
			// Even if nobody talks to him, he overhears something, and gets it wrong
			static const char* const PLACES[] = { "#?! IS THAT WHERE THE CHEESE IS?!", "#? I WAS THERE! I ATE THE CARPET!", "#? GONE! I SOLD IT!", "DON'T GO TO #! I WAS JUST THERE! PHEW!", "#? SOUNDS EXPENSIVE! I'LL TAKE TWO!", "# IS MINE NOW! I LICKED IT!" };
			static const char* const PEOPLE[] = { "&?! ISN'T THAT A KIND OF NOODLE?!", "LEAVE & ALONE! OR DON'T! PUNCH &!", "&? I THOUGHT THAT WAS A LAMP!", "YES! NO! & IS A SPY AND SO IS THIS SPOON!", "I'M ON &'S SIDE! THE LEFT SIDE! MOVE!", "& AND ME ARE TWINS! I'M THE PRETTY ONE!", "DID @ SAY &? I HEARD: MORE FOOD!" };
			static const char* const QUESTIONS[] = { "PICK ME! PICK ME! WHAT WAS THE QUESTION?!", "YES! NO! C! THE ANSWER IS C!", "I KNOW THIS ONE! IT'S A HORSE!", "GOOD QUESTION, @! BAD FACE, THOUGH!", "ASK MY LAWYER! HE'S A CRATE!", "I'LL ANSWER THAT! FOR MONEY!" };
			static const char* const DENIALS[] = { "WASN'T YOU? WASN'T ME! THEN WE'RE DONE! LUNCH!", "THAT'S WHAT I SAID WHEN I DID IT!", "I BELIEVE @! I ALSO BELIEVE IN CHEESE!", "OK! THEN IT WAS ME! WAIT, WHAT WAS?!", "@ IS LYING! OR SITTING! I CAN'T SEE!" };
			static const char* const JOBS[] = { "WORK?! THAT'S A BAD WORD! WASH YOUR MOUTH!", "I HAD A JOB ONCE! IT GOT AWAY!", "I FIXED A MACHINE! NOW IT'S A SALAD!", "JOBS ARE FOR PEOPLE WITH KNEES!" };
			static const char* const VOTES[] = { "VOTE?! I VOTE FOR ME! AS KING!", "I ALREADY VOTED! I ATE THE PAPER!", "SKIP? I CAN'T SKIP! I'M TOO ROUND!", "I VOTE WAWA! WHO'S WITH ME?! WAWA!", "PROOF? I HAVE PROOF! IT'S IN MY SOCK!" };

			const Line& heard = mGame.getLines()[line];
			uint32 dice = heard.mTick * 40503u + (uint32)line * 2654435761u;
			const auto roll = [&dice](uint32 range)
			{
				dice = dice * 1103515245u + 12345u;
				return (dice >> 16) % range;
			};
			// Around each list in steps, so that he doesn't tell the same one twice in a meeting
			const uint32 start = mGame.getLines()[0].mTick;
			const auto step = [&](uint32 range)  { return (start / 3 + (uint32)line * ((range % 7 != 0) ? 7 : 5)) % range; };
			#define PICK_FROM(list)	list[step((uint32)(sizeof(list) / sizeof(list[0])))]
			std::string text;
			if (heard.mSay == Say::WAWARIO)
			{
				// Not the same twice, as long as there's something else
				const int which = std::max((int)heard.mExtra, 0) % NUM_WAWARIO_TALKS;
				int before = 0;
				for (int k = 0; k < line; ++k)
					before += (mGame.getLines()[k].mSay == Say::WAWARIO && mGame.getLines()[k].mExtra == heard.mExtra) ? 1 : 0;
				const uint32 number = mGame.getLines()[0].mTick / 7 + (uint32)before;
				text = (which < NUM_WAWARIO_FIRST) ? ANSWERS[which][number % 6] : MORE_ANSWERS[which - NUM_WAWARIO_FIRST][(number + (uint32)which) % 2];
			}
			else if (heard.mSay == Say::OPINION)
			{
				static const char* const PROUD[] = { "THANK YOU! THE ALBUM COSTS NINE BILLION RINGS!", "THE TRUTH HURTS! SO DO MY SHOES!", "YOU'RE JUST JEALOUS OF MY FLOW! AND MY NOSE!", "I WROTE THAT IN FOUR SECONDS! ON THE TOILET!",
					"WANT AN AUTOGRAPH? IT'S ALREADY ON YOUR BACK!", "WAIT UNTIL YOU HEAR THE REMIX! IT'S LOUDER!", "MY MOM SAYS I'M PLATINUM!", "THE NEXT ONE'S ABOUT YOU, @!", "MIC DROP! ...OW! MY FOOT!", "THE GARLIC PLAYED THE DRUMS! GIVE IT A HAND!" };
				static const char* const HURT[] = { "YOU BOOED ME?! THAT'S A HIT IN SEVEN COUNTRIES!", "FREE TOMATOES! WHO HAS PASTA?!", "I'M NOT CRYING! MY NOSE IS SWEATING!", "THE BEST PART WAS COMING! IT WAS ALL BURPS!", "NEXT TIME I BRING THE TUBA! ALL NINE!" };
				text = (mGame.getRap().mBooed || roll(2) == 0) ? PICK_FROM(HURT) : PICK_FROM(PROUD);		// Most of it doesn't get through to him
			}
			else if (line == 1)
				text = mGame.getHoles().empty() ? PICK_FROM(HELLOS) : PICK_FROM(RETURNS);
			else if (roll(9) < 4)
			{
				switch (heard.mSay)
				{
					case Say::HABITJOB: case Say::MIDJOB: case Say::WHICHJOB: case Say::MYJOB: case Say::NOJOB: case Say::WORKING: case Say::JOBSFIRST: case Say::ASK_JOB: case Say::REPAIR: case Say::LAZY:
						text = PICK_FROM(JOBS);  break;
					case Say::ASK_VOTE: case Say::ASK_SKIP: case Say::ASK_PROOF: case Say::NOPROOF: case Say::VOTEFOR: case Say::SKIP: case Say::PROOF:
						text = PICK_FROM(VOTES);  break;
					case Say::DENY: case Say::TRUSTME: case Say::NOTSELF: case Say::LOST: case Say::DARK: case Say::COINCIDENCE: case Say::SORRY:
						text = PICK_FROM(DENIALS);  break;
					default:
						if (isQuestion(heard.mSay) || isAskingAll(heard.mSay) || heard.mSay == Say::ASK_ALL)
							text = PICK_FROM(QUESTIONS);
						else if (heard.mPlace >= 0 && (heard.mWho < 0 || roll(2) == 0))
							text = PICK_FROM(PLACES);
						else if (heard.mWho >= 0)
							text = PICK_FROM(PEOPLE);
						break;
				}
			}
			if (text.empty())
				text = (roll(5) < 2) ? PICK_FROM(NONSENSE) : PICK_FROM(BLAMES);
			#undef PICK_FROM

			std::vector<int> names;
			for (int k = 0; k < mGame.getNumPlayers(); ++k)
			{
				if (!mGame.getPlayer(k).mIsOut)
					names.push_back(k);
			}
			std::string result;
			for (const char ch : text)
			{
				if (ch == '%' && !names.empty())
				{
					const size_t which = roll((uint32)names.size());
					result += mNames[names[which]];
					names.erase(names.begin() + which);
				}
				else if (ch == '@')
					result += mNames[heard.mFrom];
				else if (ch == '&' && heard.mWho >= 0)
					result += mNames[heard.mWho];
				else if (ch == '#' && heard.mPlace >= 0)
				{
					for (const char letter : getPlaceText(heard.mPlace, false))
						result += (char)std::toupper((unsigned char)letter);
				}
				else
					result += ch;
			}
			return result;
		}

		void Show::renderChat(const Recti& rect, float alpha)
		{
			// Others on the left, the player on the right, and the newest at the bottom
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawBox(drawer, rect, Color(0.3f, 0.36f, 0.62f, alpha), Color(0.04f, 0.05f, 0.16f, alpha * 0.92f));
			const std::vector<Line>& lines = mGame.getLines();
			const std::vector<int> chat = getChat();
			const int last = (int)chat.size() - mChatBack;
			const int first = std::max(last - CHAT_ROWS, 0);
			const int height = (rect.height - 3) / CHAT_ROWS;
			for (int k = first; k < last; ++k)
			{
				const bool isWawario = (chat[k] < 0);
				Line line = lines[isWawario ? (-1 - chat[k]) : chat[k]];
				const std::string text = isWawario ? getNonsense(-1 - chat[k]) : getLineText(line);
				if (isWawario)
				{
					line.mTick += 40;
					line.mSay = Say::NONE;
					line.mFrom = line.mWho = -1;
					line.mIsDirect = false;
				}
				const std::string name = isWawario ? std::string("WAWARIO") : mNames[line.mFrom];
				const int y = rect.y + 2 + (k - first) * height;
				const bool isMine = (line.mFrom == mMe);
				const bool isAboutMe = (line.mWho == mMe);
				const bool isNew = (k == (int)chat.size() - 1);
				const bool isStrong = (line.mSay == Say::WITNESS || line.mSay == Say::FOUND || line.mSay == Say::PROOF || line.mSay == Say::VENTED || line.mSay == Say::TAMPER || line.mSay == Say::SELFREPORT || line.mSay == Say::ALLWRONG);
				const bool isHardOne = isHard(line.mSay) || line.mSay == Say::ALLWRONG;
				const Color textColor = isStrong ? withAlpha(0xffa098, alpha) : Color(1.0f, 1.0f, 1.0f, alpha);

				const int most = rect.width - 52;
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
				const bool isReporter = !isWawario && (line.mFrom == mGame.getCaller());
				const int nameWidth = global::mOxyfontTiny.getWidth(name) + (isReporter ? (Board::ICON_SIZE + 4) : 0);
				const int width = std::max({ font->getWidth(top), second.empty() ? 0 : font->getWidth(second), nameWidth }) + 10;
				const Recti bubble(isMine ? (rect.x + rect.width - 32 - width) : (rect.x + 32), y, width, height - 1);

				// It pops up
				const float age = isNew ? (float)(mGame.getTick() - line.mTick) / 8.0f : 1.0f;
				const float light = alpha * clamp(age, 0.25f, 1.0f);
				Color fill = isMine ? Color(0.08f, 0.30f, 0.20f, light) : isNew ? Color(0.22f, 0.28f, 0.54f, light) : Color(0.12f, 0.15f, 0.33f, light);
				if (isAboutMe)
					fill = isNew ? Color(0.52f + 0.1f * std::sin(mClock * 7.0f), 0.40f, 0.08f, light) : Color(0.36f, 0.28f, 0.08f, light);
				if (isWawario)
					fill = Color(0.30f, 0.10f, 0.42f, light);
				if (isHardOne)
				{
					// Those hit the table
					fill = (line.mSay == Say::HARDALIBI || line.mSay == Say::HARDJOB) ? Color(0.05f, 0.24f, 0.55f, light) : Color(0.55f, 0.05f, 0.08f, light);
					drawer.drawRect(Recti(bubble.x - 1, bubble.y - 1, bubble.width + 2, bubble.height + 2), withAlpha(GOLD, light * (isNew ? (0.7f + 0.3f * std::sin(mClock * 12.0f)) : 0.6f)));
				}
				drawer.drawRect(Recti(bubble.x + 1, bubble.y, bubble.width - 2, bubble.height), fill);
				drawer.drawRect(Recti(bubble.x, bubble.y + 1, bubble.width, bubble.height - 2), fill);
				for (int i = 0; i < 4; ++i)
					drawer.drawRect(Recti(isMine ? (bubble.x + bubble.width + i) : (bubble.x - 1 - i), bubble.y + 9 + i, 1, 7 - i * 2 + ((i == 3) ? 1 : 0)), fill);
				if (isWawario)
					mArt.drawWawarioPortrait(Recti(rect.x + 3, y, 25, height - 1), isNew && ((int)(mClock * 8.0f) & 1), Color(1.0f, 1.0f, 1.0f, light));
				else
					mArt.drawPortrait(mIsBadnik[line.mFrom], mFigure[line.mFrom], Recti(isMine ? (rect.x + rect.width - 28) : (rect.x + 3), y, 25, height - 1), Color(1.0f, 1.0f, 1.0f, light));

				const int x = bubble.x + 5;
				drawer.printText(global::mOxyfontTiny, Recti(x, y + (second.empty() ? 2 : 0), 0, 8), name, 4, isWawario ? withAlpha(0xffe040, light) : getNameColor(line.mFrom, light));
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
				const int nod = (mGame.isRapping() && !player.mIsOut && ((mStage.getBeats() + k) & 1)) ? 2 : 0;		// They can't help it
				const Recti rect(200 - step * count / 2 + k * step, y, step - 1, 222 - y);
				const bool isTalking = (!lines.empty() && lines.back().mFrom == k && mGame.getTick() - lines.back().mTick < 70);
				const float light = player.mIsOut ? 0.3f : 1.0f;
				drawBox(drawer, rect, (asking == k) ? withAlpha(GOLD, alpha) : isTalking ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.24f, 0.28f, 0.5f, alpha), player.mIsOut ? Color(0.05f, 0.05f, 0.09f, alpha) : (asking == k) ? Color(0.2f, 0.26f, 0.5f, alpha) : Color(0.09f, 0.12f, 0.3f, alpha));
				const int size = std::min(step - 5, 24);
				mArt.drawPortrait(mIsBadnik[k], mFigure[k], Recti(rect.x + (rect.width - size) / 2, y + 2 + nod, size, 22), Color(light, light, light, alpha));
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
				if (mGame.isRapping() && ((mGame.getRap().mCheers | (mGame.getRap().mTicks >= mGame.getRap().mVerdictAt ? mGame.getRap().mJeers : 0)) >> k & 1))
				{
					// What they think of it
					const bool cheers = (mGame.getRap().mCheers >> k & 1);
					drawer.drawRect(Recti(rect.x + rect.width / 2 - 8, y - 12, 16, 12), withAlpha(cheers ? 0x188038 : 0xa82018, alpha));
					drawArrow(drawer, rect.x + rect.width / 2, y - 6, cheers ? 0 : 2, 7, Color(1.0f, 1.0f, 1.0f, alpha));
				}
				if (k == mGame.getCaller())
					renderReporter(rect.x + 1, y + 2, alpha);
				renderEmote(k, (float)(rect.x + rect.width / 2), (float)y + 6.0f, alpha);
			}
		}

		void Show::renderVoters(float alpha)
		{
			// Everybody lines up
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Player& me = mGame.getPlayer(mMe);
			const int count = mGame.getNumPlayers();
			const int places = count + (mGame.isWawarioAround() ? 1 : 0);
			const int perRow = (places > 20) ? 7 : 5;
			const int step = 390 / perRow;
			const int rows = (places + perRow - 1) / perRow;
			const int height = 168 / rows;
			for (int k = 0; k < places; ++k)
			{
				const int inRow = std::min(perRow, places - k / perRow * perRow);
				const Recti rect(200 - inRow * step / 2 + (k % perRow) * step, 20 + k / perRow * height, step - 2, height - 2);
				if (k == count)
				{
					// He's put himself on the ballot. As a candidate
					const bool isChosen = (mCursor > count && !me.mIsOut);
					drawBox(drawer, rect, isChosen ? withAlpha(GOLD, alpha) : withAlpha(PURPLE, alpha), isChosen ? Color(0.34f, 0.28f, 0.10f, alpha) : Color(0.22f, 0.08f, 0.32f, alpha));
					mArt.drawProp(((int)(mClock * 4.0f) & 1) ? props::WAWARIO_LAUGH1 : props::WAWARIO_LAUGH0, (float)(rect.x + rect.width / 2), (float)(rect.y + rect.height - 3), false, Color(1.0f, 1.0f, 1.0f, alpha), clamp((float)(rect.height - 18) / 100.0f, 0.2f, 0.6f));
					drawer.printText(global::mOxyfontTiny, Recti(rect.x, rect.y + 4, rect.width, 8), "WAWARIO", 5, withAlpha(0xffe040, alpha));
					continue;
				}
				const Player& player = mGame.getPlayer(k);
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
					mArt.drawCharacter(mIsBadnik[k], mFigure[k], Pose::STAND, mClock * 60.0f, (float)(rect.x + rect.width / 2), (float)(rect.y + rect.height - 8), (k % perRow) < 2 || ((k % perRow) == 2 && (k & 1)), white);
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
			else if (mCursor > count)
				text = "Kick out Wawario? Good luck with that!";
			else if (mCursor < count)
				text = (mCursor == mMe) ? std::string("That's you!") : ("Throw out " + mNames[mCursor] + "?");
			drawer.printText(global::mOxyfontRegular, Recti(200, 194, 0, 10), text, 5, (me.mIsOut || hasVoted) ? withAlpha(BLUE, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
			if (!me.mIsOut && !hasVoted)
				drawer.printText(global::mOxyfontTiny, Recti(200, 209, 0, 8), (mGame.getGuesser() == mMe) ? ("YOU SAY: " + mNames[mGame.getGuessed()] + " IS " + ((mGame.getGuess() == Game::Guess::SPY) ? "A SPY" : (mGame.getGuess() == Game::Guess::GLITCH) ? "THE GLITCH" : "THE JESTER")) : std::string(mGame.canSwap(mMe) ? "YOU'RE THE SWAPPER: THE SWAP BUTTON IS DOWN THERE" : mGame.canGuess(mMe) ? "YOU'RE THE VIGILANTE: GUESS SOMEBODY'S ROLE DOWN THERE" : "TAP SOMEBODY BELOW, OR D-PAD AND A"), 5, withAlpha(BLUE, alpha));
		}

		void Show::renderMeeting(float alpha)
		{
			// The chat is up here, and everything there is to say on the bottom screen
			Drawer& drawer = EngineMain::instance().getDrawer();
			if (mGame.isRapping() && mStage.isOpen())
			{
				mStage.render(mArt, alpha);
				renderEverybody(186, alpha);
				return;
			}
			const bool isVoting = (mGame.getPhase() == Phase::VOTING);
			const Player& me = mGame.getPlayer(mMe);
			const Recti chatBox(4, 18, 392, 166);
			if (isVoting || alpha < 1.0f)
				mArt.drawRoom(getMap().mHall, -8, 40, Color(0.3f, 0.3f, 0.4f, alpha));
			else
			{
				// Just what can be seen of it around the chat (whose corners are round)
				const Recti around[3] = { Recti(0, 40, chatBox.x + 2, chatBox.y + chatBox.height - 42), Recti(chatBox.x + chatBox.width - 2, 40, 402 - chatBox.x - chatBox.width, chatBox.y + chatBox.height - 42), Recti(0, chatBox.y + chatBox.height - 2, 400, 194 - chatBox.y - chatBox.height) };
				for (const Recti& part : around)
				{
					drawer.pushScissor(part);
					mArt.drawRoom(getMap().mHall, -8, 40, Color(0.3f, 0.3f, 0.4f, alpha));
					drawer.popScissor();
				}
			}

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
			const int cornered = mGame.getCornered();
			const std::string clue = getClueText();
			if (mNotYet > 0.0f)
				drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), "Let everybody talk first!", 5, withAlpha(GOLD, alpha));
			else if (cornered >= 0 && !(nullptr != question && std::fmod(mClock, 4.0f) < 2.0f))
			{
				const std::string text = (cornered == mMe) ? (mGame.isShowdown() ? (std::to_string(getNumAgainst()) + " against you! Answer them, or prove it!") : std::string("They all accuse YOU! Say something!")) : ("They all accuse " + mNames[cornered] + "!");
				drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), text, 5, withAlpha((std::fmod(mClock, 0.5f) < 0.25f) ? RED : GOLD, alpha));
			}
			else if (!clue.empty() && !(nullptr != question && std::fmod(mClock, 4.0f) < 2.0f))
				drawer.printText(global::mOxyfontSmall, Recti(230, 5, 0, 10), clue, 5, withAlpha(GREEN, alpha));
			else if (nullptr != question)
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
			renderChat(chatBox, alpha);
			renderEverybody(186, alpha);
			renderShout(alpha);
		}

		std::string Show::getClueText() const
		{
			// Medics learn something from a capsule they've found themselves: the fresher, the better
			const int clue = mGame.getClue();
			if (clue < 0 || mGame.getCaller() != mMe || mGame.getPlayer(mMe).mRole != Role::MEDIC)
				return std::string();
			if (mGame.getClueAge() < 7 * TICKS)
				return "Your clue: it was " + mNames[clue] + "!";
			int names[3] = { clue, -1, -1 };
			uint32 random = (uint32)mGame.getMeetingTick() * 2654435761u;
			for (int k = 1; k < 3; ++k)
			{
				for (int tries = 0; tries < 60 && names[k] < 0; ++tries)
				{
					random = random * 1103515245u + 12345u;
					const int who = (int)((random >> 16) % (uint32)mGame.getNumPlayers());
					if (who != mMe && who != names[0] && who != names[1] && !mGame.getPlayer(who).mIsOut)
						names[k] = who;
				}
			}
			std::sort(names, names + 3);			// That doesn't tell anything
			std::string text = "Your clue:";
			for (int k = 0, count = 0; k < 3; ++k)
			{
				if (names[k] >= 0)
					text += ((count++ == 0) ? " " : (k == 2) ? " or " : ", ") + mNames[names[k]];
			}
			return text;
		}

		void Show::renderShout(float alpha)
		{
			if (mShout <= 0.0f || mShoutWho < 0)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isAll = (mShoutSay == Say::ALLWRONG);
			const bool isDefense = (mShoutSay == Say::HARDALIBI || mShoutSay == Say::HARDJOB);
			const float time = (isAll ? 1.7f : 1.1f) - mShout;
			const float in = clamp(time * 9.0f, 0.0f, 1.0f);
			const float out = clamp(mShout * 6.0f, 0.0f, 1.0f);
			const float light = alpha * out;
			if (time < 0.09f)
				drawer.drawRect(Recti(0, 0, 400, 240), Color(1.0f, 1.0f, 1.0f, alpha * 0.8f));
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, light * 0.5f));
			const int half = roundToInt((isAll ? 42.0f : 30.0f) * in);
			const uint32 color = isDefense ? 0x1850b8 : 0xb81420;
			for (int k = 0; k < 25; ++k)
			{
				// Across the whole screen, at an angle
				const int y = 112 - k * 2 + 24;
				drawer.drawRect(Recti(k * 16, y - half - 3, 16, 3), withAlpha(GOLD, light));
				drawer.drawRect(Recti(k * 16, y - half, 16, half * 2), withAlpha(color, light * 0.96f));
				drawer.drawRect(Recti(k * 16, y + half, 16, 3), withAlpha(GOLD, light));
			}
			for (int k = 0; k < 18; ++k)
			{
				const float x = 420.0f - std::fmod(mClock * (600.0f + (float)(k * 37 % 200)) + (float)(k * 71), 520.0f);
				const int y = 136 - roundToInt(x * 0.125f) + (k * 29 % (2 * std::max(half, 1))) - half;
				drawer.drawRect(Recti(roundToInt(x), y, 50 + k * 13 % 40, 1), Color(1.0f, 1.0f, 1.0f, light * 0.35f));
			}
			const int shakeX = (time < 0.4f) ? (((int)(time * 60.0f) & 1) ? 3 : -3) : 0;
			const int size = isAll ? 74 : 52;
			mArt.drawPortrait(mIsBadnik[mShoutWho], mFigure[mShoutWho], Recti(14 + shakeX - roundToInt((1.0f - in) * 120.0f), 128 - size / 2, size, size), Color(1.0f, 1.0f, 1.0f, light));
			const int textX = 236 + shakeX + roundToInt((1.0f - in) * 220.0f);
			drawer.printText(global::mOxyfontRegular, Recti(textX, 90, 0, 10), mNames[mShoutWho] + ":", 5, withAlpha(GOLD, light));
			if (isAll)
			{
				drawer.printText(global::mSonicFontB, Recti(textX, 102, 0, 10), "NO! YOU HAVE GOT IT", 5, Color(1.0f, 1.0f, 1.0f, light));
				drawer.printText(global::mSonicFontB, Recti(textX, 122, 0, 10), "ALL WRONG!", 5, withAlpha(GOLD, light));
			}
			else
				drawer.printText(global::mSonicFontB, Recti(textX, 108, 0, 10), isDefense ? "HARD DEFENSE!" : "HARD EVIDENCE!", 5, Color(1.0f, 1.0f, 1.0f, light));
		}

		void Show::renderReveal(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			mArt.drawSky((int)(mClock * 160.0f), Recti(0, 0, 400, 240), Color(0.9f, 0.9f, 1.0f, alpha));
			const int thrown = mGame.getThrown();
			const int count = mGame.getNumPlayers();

			const auto getVoteFor = [&](int target)  { return (target < count) ? target : (target == count) ? Game::SKIP_VOTE : Game::WAWARIO_VOTE; };
			if (mReturnStep == 4)
			{
				renderReturn(mPhaseTime - 1.6f, alpha);
				return;
			}

			// Who has voted for whom
			drawer.drawRect(Recti(0, 0, 400, 62), Color(0.0f, 0.0f, 0.05f, alpha * 0.65f));
			// Closer together if they've all got their own opinion
			int step = 13;
			int least = 46;
			for (; step > 5; --step)
			{
				int needed = 0;
				for (int target = 0; target <= count + 1; ++target)
				{
					int votes = 0;
					for (int k = 0; k < count; ++k)
						votes += (mGame.getVote(k) == getVoteFor(target)) ? 1 : 0;
					needed += (votes == 0) ? 0 : (std::max(votes * step + 6, least) + 6);
				}
				if (needed <= 386)
					break;
				least = std::max(least - 3, 28);
			}
			int x = 10;
			for (int target = 0; target <= count + 1; ++target)
			{
				int votes = 0;
				for (int k = 0; k < count; ++k)
					votes += (mGame.getVote(k) == getVoteFor(target)) ? 1 : 0;
				if (votes == 0)
					continue;
				const int width = std::max(votes * step + 6, least);
				if (x + width > 396)
					break;
				drawer.printText(global::mOxyfontTiny, Recti(x, 5, 0, 8), (target < count) ? mNames[target] : std::string((target == count) ? "skipped" : "WAWARIO"), 4, (target == thrown || (target > count && mGame.isWawarioThrown())) ? withAlpha(GOLD, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
				int slot = 0;
				for (int k = 0; k < count; ++k)
				{
					if (mGame.getVote(k) != getVoteFor(target))
						continue;
					if (mPhaseTime > 0.25f + (float)slot * 0.12f)
						mArt.drawPortrait(mIsBadnik[k], mFigure[k], Recti(x + slot * step, 16, 24, 24), Color(1.0f, 1.0f, 1.0f, alpha));
					++slot;
				}
				drawer.printText(global::mOxyfontTiny, Recti(x, 44, 0, 8), std::to_string(votes), 4, withAlpha(BLUE, alpha));
				x += width + 6;
			}

			if (mGame.getSwap(0) >= 0 && mGame.getSwap(1) >= 0 && mPhaseTime > 0.8f)
				drawer.printText(global::mOxyfontTiny, Recti(200, 53, 0, 8), "A SWAPPER! THE VOTES FOR " + mNames[mGame.getSwap(0)] + " AND " + mNames[mGame.getSwap(1)] + " TRADE PLACES", 5, withAlpha(PURPLE, alpha));

			if (mGame.getGuesser() >= 0 && mPhaseTime > 3.6f)
			{
				// Somebody has said what they are
				const bool isRight = mGame.isGuessRight();
				const int who = mGame.getGuessed();
				const char* const what = (mGame.getGuess() == Game::Guess::SPY) ? "A SPY" : (mGame.getGuess() == Game::Guess::GLITCH) ? "THE GLITCH" : "THE JESTER";
				const std::string text = isRight ? ("A VIGILANTE SAW THROUGH " + ((who == mMe) ? std::string("YOU") : mNames[who]) + ": " + what + "! OUT!") :
												   (((mGame.getGuesser() == mMe) ? std::string("YOU") : mNames[mGame.getGuesser()]) + " GUESSED WRONG: " + mNames[who] + " IS NOT " + what + "!");
				const float shown = std::min((mPhaseTime - 3.6f) * 4.0f, 1.0f) * alpha;
				Font& font = (global::mOxyfontSmall.getWidth(text) > 340) ? global::mOxyfontTiny : global::mOxyfontSmall;
				const int width = std::min(font.getWidth(text), 356);
				const int left = 200 - (width + 34) / 2;
				const int face = isRight ? who : mGame.getGuesser();
				drawBox(drawer, Recti(left, 64, width + 34, 26), withAlpha(isRight ? GREEN : RED, shown), withAlpha(isRight ? 0x082810 : 0x300810, shown * 0.92f));
				mArt.drawPortrait(mIsBadnik[face], mFigure[face], Recti(left + 2, 66, 22, 22), Color(1.0f, 1.0f, 1.0f, shown));
				drawer.printText(font, Recti(left + 28, 73, 0, 10), text, 4, withAlpha(0xffffff, shown));
			}

			const float time = mPhaseTime - 1.6f;
			if (mGame.isWawarioThrown())
			{
				renderReturn(time, alpha);
				return;
			}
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
					const char* const truth = isDoctor ? "IT WAS ROBOTNIK HIMSELF" : (player.mRole == Role::JESTER) ? "AND THAT WAS THE JESTER!" : (player.mRole == Role::GLITCH) ? "AND THAT WAS THE GLITCH!" : !player.mIsSpy ? "AND WAS NOT A SPY" : "AND WAS A SPY";
					drawer.printText(global::mSonicFontB, Recti(200, 196, 0, 10), truth, 5, mGame.isNeutral(thrown) ? withAlpha(PURPLE, alpha) : player.mIsSpy ? withAlpha(GREEN, alpha) : withAlpha(RED, alpha));
					bool isGlitchLeft = false;
					bool isSpyLeft = false;
					for (int k = 0; k < mGame.getNumPlayers(); ++k)
					{
						const Player& other = mGame.getPlayer(k);
						if (!other.mIsOut && k != thrown)
						{
							isGlitchLeft = isGlitchLeft || (other.mRole == Role::GLITCH);
							isSpyLeft = isSpyLeft || other.mIsSpy;
						}
					}
					if (player.mIsSpy && !isSpyLeft && isGlitchLeft && time > 2.4f)
					{
						// It isn't over yet
						const char* const text = "That was the last spy. But something still flickers... The Glitch is out there!";
						const int width = global::mOxyfontSmall.getWidth(text) + 16;
						drawBox(drawer, Recti(200 - width / 2, 213, width, 24), withAlpha(PURPLE, alpha), withAlpha(0x200830, alpha * 0.92f));
						drawer.printText(global::mOxyfontSmall, Recti(200, 221, 0, 10), text, 5, withAlpha(0xf0c8ff, alpha));
					}
					const int misleader = mGame.getMisleader();
					if (!player.mIsSpy && !mGame.isNeutral(thrown) && misleader >= 0 && time > 2.4f)
					{
						// And whose idea was that?
						const std::string text = (misleader == mMe) ? std::string("It was YOUR idea. Nobody trusts you as much anymore...") : ("It was " + mNames[misleader] + "'s idea. That costs a lot of trust!");
						Font& font = (global::mOxyfontSmall.getWidth(text) > 340) ? global::mOxyfontTiny : global::mOxyfontSmall;
						const int width = std::min(font.getWidth(text), 356);
						const int left = 200 - (width + 34) / 2;
						drawBox(drawer, Recti(left, 213, width + 34, 26), withAlpha(RED, alpha), withAlpha(0x300810, alpha * 0.92f));
						mArt.drawPortrait(mIsBadnik[misleader], mFigure[misleader], Recti(left + 2, 215, 22, 22), Color(1.0f, 1.0f, 1.0f, alpha));
						drawer.printText(font, Recti(left + 28, 222, 0, 10), text, 4, withAlpha(0xffb0a8, alpha));
					}
				}
			}
		}

		void Show::renderReturn(float time, float alpha)
		{
			if (time <= 0.0f)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			const bool returns = mGame.hasWawarioReturned();
			const auto getX = [](float at)  { return 420.0f - at * 110.0f; };
			const auto getY = [](float at)  { return 120.0f + 18.0f * std::sin(at * 1.4f) + at * 6.0f; };
			const auto shout = [&](const std::string& text, float x, float y)
			{
				drawer.printText(global::mOxyfontSmall, Recti(clamp(roundToInt(x), 85, 315) + (((int)(time * 30.0f) & 1) ? 1 : -1), roundToInt(y), 0, 10), text, 5, withAlpha(0xffe040, alpha));
			};
			if (!returns || time < RETURN_TIMES[0])
			{
				// Bye bye! It looks the same in both cases
				static const props::Prop SPIN[4] = { props::WAWARIO_SPIN0, props::WAWARIO_SPIN1, props::WAWARIO_SPIN2, props::WAWARIO_SPIN3 };
				const float size = std::max(1.0f - time * 0.13f, 0.25f);
				mArt.drawProp(SPIN[(int)(time * 14.0f) & 3], getX(time), getY(time) + 45.0f * size, false, white, size);
				if (time < 2.0f)
					shout("NOT THE CAAAAP!!!", getX(time), getY(time) - 62.0f);
				drawer.printText(global::mOxyfontRegular, Recti(200, 178, 0, 10), std::string("WAWARIO has to leave the ") + getMap().mPlace + "...", 5, white);
				if (time > 1.5f)
					drawer.printText(global::mSonicFontB, Recti(200, 196, 0, 10), "FINALLY!", 5, withAlpha(GREEN, alpha));
				if (time > 2.9f)
					drawer.printText(global::mOxyfontSmall, Recti(200, 216, 0, 10), "But somebody here is still a spy...", 5, withAlpha(BLUE, alpha));
				return;
			}
			const float x = getX(RETURN_TIMES[0]);
			const float y = getY(RETURN_TIMES[0]) + 26.0f;
			const float size = 1.0f - RETURN_TIMES[0] * 0.13f;
			if (time < RETURN_TIMES[2])
			{
				// Wait a moment...
				const bool isReady = (time >= RETURN_TIMES[1]);
				const float shake = isReady ? (((int)(time * 40.0f) & 1) ? 2.0f : -2.0f) : 0.0f;
				mArt.drawProp(isReady ? props::WAWARIO_UPPER0 : (((int)(time * 8.0f) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1), x + shake, y + (isReady ? 6.0f : 0.0f), false, white, size);
				shout(isReady ? "SUUUPERRR..." : "WAHAHAHA! NOPE!", x, y - 84.0f);
				drawer.printText(global::mOxyfontRegular, Recti(200, 178, 0, 10), isReady ? "Oh no." : "Wait. What is he doing?", 5, white);
				return;
			}
			if (time < RETURN_TIMES[3])
			{
				// Up, and right at the ship. There's nothing below him, but nobody has told him
				const float way = (time - RETURN_TIMES[2]) / (RETURN_TIMES[3] - RETURN_TIMES[2]);
				for (int k = 4; k >= 0; --k)
				{
					const float at = way - (float)k * 0.07f;
					if (at < 0.0f)
						continue;
					const float near = at * at * at;				// Up first, and then right into the picture
					mArt.drawProp(props::WAWARIO_JUMP, x + (200.0f - x) * at, y - 62.0f * std::sin(std::min(at * 1.5f, 1.0f) * 1.571f) + 200.0f * near, false, Color(1.0f, 1.0f, 1.0f, (k == 0) ? alpha : (alpha * 0.10f * (float)(5 - k))), size + near * 2.8f);
				}
				for (int k = 0; k < 9; ++k)
				{
					const float angle = (float)k * 0.698f;
					const float far = way * 130.0f;
					drawer.drawRect(Recti(roundToInt(x + std::cos(angle) * far), roundToInt(y + 4.0f + std::sin(angle) * far * 0.25f), 6, 3), Color(1.0f, 1.0f, 1.0f, alpha * (1.0f - way)));
				}
				drawer.printText(global::mSonicFontB, Recti(200, 186, 0, 10), "SUPER JUMP!!!", 5, withAlpha(((int)(time * 16.0f) & 1) ? GOLD : 0xffffff, alpha));
				return;
			}

			// Right through the wall
			const Game::Hole& hole = mGame.getHoles().back();
			const float since = time - RETURN_TIMES[3];
			const int shakeY = (mShake > 0.0f) ? (((int)(mShake * 30.0f) & 1) ? 3 : -3) : 0;
			const int left = clamp(200 - hole.mX, 400 - ROOM_WIDTH, 0);
			const int top = 40 + shakeY;
			mArt.drawSky((int)(mClock * 26.0f), Recti(0, 0, 400, 240), Color(0.9f, 0.9f, 1.0f, alpha));
			mArt.drawRoom(hole.mRoom, left, top, white);
			drawer.drawRect(Recti(0, 0, 400, 40), withAlpha(NAVY, alpha));
			drawer.drawRect(Recti(0, 40 + DECK_HEIGHT, 400, 240 - 40 - DECK_HEIGHT), withAlpha(NAVY, alpha));
			const float holeX = (float)(left + hole.mX);
			const float floor = (float)(top + FLOOR_Y - getRise(hole.mRoom / getMap().mPerDeck, (float)(hole.mRoom % getMap().mPerDeck * ROOM_WIDTH + hole.mX)));
			const float side = (holeX > 200.0f) ? -1.0f : 1.0f;
			for (int k = 0; k < 26 && since < 1.6f; ++k)
			{
				// A lot of wall
				const float speedX = std::cos((float)k * 2.4f) * (50.0f + (float)(k * 29 % 80));
				const float speedY = -60.0f - (float)(k * 37 % 110);
				const float pieceY = floor - 60.0f + speedY * since + 260.0f * since * since;
				const int piece = 3 + k % 5;
				if (pieceY < floor)
					drawer.drawRect(Recti(roundToInt(holeX + speedX * since), roundToInt(pieceY), piece, piece), withAlpha((k & 1) ? 0x806848 : 0x584838, alpha));
			}
			if (since < 0.45f)
			{
				const float at = since / 0.45f;
				mArt.drawProp(props::WAWARIO_JUMP, holeX + side * 96.0f * at, floor - 5.0f - 40.0f * std::sin(at * 3.14f), false, white, 1.0f + 0.5f * std::sin(at * 3.14f));
			}
			else
			{
				mArt.drawProp(((int)(since * 8.0f) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1, holeX + side * 96.0f, floor, false, white);
				shout((since < 2.2f) ? "WAWARIO IS BAAACK!" : "NICE WALL! IT WAS!", holeX + side * 96.0f, floor - 90.0f);
			}
			drawer.printText(global::mSonicFontB, Recti(200, 14, 0, 10), "HE IS BACK!", 5, withAlpha(GOLD, alpha));
			if (since > 0.9f)
				drawer.printText(global::mOxyfontRegular, Recti(200, 206, 0, 10), "There's a new window " + getPlaceText(hole.mRoom, true) + "...", 5, white);
			if (since < 0.25f)
				drawer.drawRect(Recti(0, 0, 400, 240), Color(1.0f, 1.0f, 1.0f, alpha * (1.0f - since * 4.0f)));
		}

		void Show::renderResult(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			look::drawCurtain(drawer, mClock, alpha, !mWon);
			const Player& me = mGame.getPlayer(mMe);
			const Ending ending = mGame.getEnding();
			drawer.printText(global::mSonicFontB, Recti(200, 22, 0, 10), (ending == Ending::ALL_FOUND) ? "EVERYBODY HAS BEEN FOUND" : (ending == Ending::STILL_HIDDEN) ? (me.mSeeks ? "THE TIME IS UP" : "THEY NEVER FOUND YOU") : (ending == Ending::JESTER) ? "THE JESTER HAS WON" : (ending == Ending::GLITCH) ? "THE GLITCH HAS WON" : (ending == Ending::LOVERS) ? "LOVE HAS WON" : mGame.haveSpiesWon() ? "THE SPIES HAVE WON" : "THE CREW HAS WON", 5, mWon ? withAlpha(GREEN, alpha) : withAlpha(RED, alpha));
			const char* reason = "";
			const std::string found = (ending == Ending::STILL_HIDDEN) ? ((mGame.countHidden() == 1) ? std::string("One of you was too well hidden!") : (std::to_string(mGame.countHidden()) + " of you were too well hidden!")) : std::string();
			switch (mGame.getEnding())
			{
				case Ending::ALL_FOUND:	 reason = "Not one hiding place was good enough.";  break;
				case Ending::STILL_HIDDEN: reason = found.c_str();  break;
				case Ending::WORK_DONE:	 reason = getMap().mArrived;  break;
				case Ending::SPIES_OUT:	 reason = "There's no spy left on board!";  break;
				case Ending::FEW_LEFT:	 reason = "There's nobody left who could stop them.";  break;
				case Ending::TRICKS:	 reason = getMap().mBroken;  break;
				case Ending::JESTER:	 reason = "You've thrown out exactly the wrong one. Hahaha!";  break;
				case Ending::GLITCH:	 reason = "Hardly anybody is left. The Glitch has got them all!";  break;
				case Ending::LOVERS:	 reason = "The two of them made it to the end, together.";  break;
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
				const float hop = mGame.hasWon(k) ? std::fabs(std::sin(mClock * 5.0f + (float)k)) * 12.0f : 0.0f;
				const float light = mGame.hasWon(k) ? 1.0f : 0.55f;
				const bool isDoctor = (k == mGame.getRobotnik());
				if (isDoctor)
					mArt.drawDoctor(mClock * 60.0f, x, 106.0f - hop * 0.5f - back + std::sin(mClock * 3.0f) * 3.0f, Color(light, light, light, alpha));
				else
					mArt.drawCharacter(mIsBadnik[k], mFigure[k], Pose::STAND, mClock * 60.0f, x, 132.0f - hop - back, x < 200.0f, Color(light, light, light, alpha), getSize(player.mModifier));
				if (k < (int)mNicknames.size())
				{
					std::string name = mNicknames[k];
					while (name.length() > 2 && global::mOxyfontTiny.getWidth(name) > 37)
						name.pop_back();
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), (back > 0.0f) ? 145 : 138, 0, 8), name, 5, withAlpha((k == mMe) ? GREEN : BLUE, alpha));
				}
				if (mGame.isHunt())
				{
					if (player.mSoughtFirst || !player.mSeeks)
						drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 72 - roundToInt(back + hop * 0.5f), 0, 8), player.mSeeks ? "SEEKER" : "HIDDEN!", 5, withAlpha(player.mSeeks ? RED : GREEN, alpha));
				}
				else if (player.mIsSpy)
				{
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 72 - roundToInt(back) - (isDoctor ? 8 : 0), 0, 8), isDoctor ? "ROBOTNIK!" : "SPY!", 5, withAlpha(RED, alpha));
					drawArrow(drawer, roundToInt(x), 82 - roundToInt(back) - (isDoctor ? 8 : 0), 2, 4, withAlpha(RED, alpha));
				}
				else if (mGame.isNeutral(k) || (ending == Ending::LOVERS && player.mModifier == Modifier::LOVER))
				{
					const bool isLover = !mGame.isNeutral(k);
					drawer.printText(global::mOxyfontTiny, Recti(roundToInt(x), 72 - roundToInt(back + hop * 0.5f), 0, 8), isLover ? "LOVER" : (player.mRole == Role::JESTER) ? "JESTER" : "GLITCH", 5, withAlpha(isLover ? 0xff90c0 : PURPLE, alpha));
				}
			}
			std::string line;
			if (mGame.isHunt())
			{
				const int seconds = std::max((int)((me.mSeeks ? me.mOutTick : mGame.getTick()) / TICKS) - hunt::HIDE_TICKS / TICKS, 0);
				line = me.mSoughtFirst ? ("You found " + std::to_string(me.mFinds) + " of them") : !me.mSeeks ? std::string("Not a trace of you! Nobody found you") : ("Found after " + std::to_string(seconds) + " seconds, and then you found " + std::to_string(me.mFinds) + (mWon ? ". You made up for it!" : ""));
			}
			else if (me.mRole == Role::JESTER)
				line = mWon ? "They fell for it!" : "Nobody got the joke";
			else if (mGame.isHunter(mMe))
			{
				line = "You locked up " + std::to_string(mGame.getNumCaptures(mMe)) + " of them";
				if (me.mLies > 0)
					line += ", and " + std::to_string(mGame.countBelievedLies(mMe)) + " of " + std::to_string((int)me.mLies) + ((me.mLies == 1) ? " lie worked" : " lies worked");
			}
			else
				line = "You did " + std::to_string(me.getJobsDone()) + " of " + std::to_string(me.mJobs.size()) + " jobs" + (mCorrectVotes > 0 ? ", and unmasked " + std::to_string(mCorrectVotes) + (mCorrectVotes == 1 ? " spy" : " spies") : std::string());
			drawBox(drawer, Recti(50, 151, 300, 56), withAlpha(GOLD, alpha), withAlpha(NAVY, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(200, 156, 0, 10), line, 5, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 169, 0, 10), (mRings > 0) ? String(0, "+%d rings for your Ring Bank!", mRings) : mWon ? String("The first three wins of each day bring rings") : String("No rings this time"), 5, withAlpha((mRings > 0) ? GOLD : BLUE, alpha));
			// The bar fills up
			const Record& record = getRecord();
			const uint32 xp = record.mXp - (uint32)((float)record.mLastXp * (1.0f - clamp(mTime - 0.8f, 0.0f, 1.2f) / 1.2f));
			drawer.printText(global::mOxyfontSmall, Recti(104, 181, 0, 10), "Level " + std::to_string(hats::getLevel(xp)), 6, withAlpha(GOLD, alpha));
			drawLevel(drawer, Recti(112, 183, 176, 7), xp, alpha);
			drawer.printText(global::mOxyfontSmall, Recti(296, 181, 0, 10), "+" + std::to_string(record.mLastXp) + " XP", 4, withAlpha(GREEN, alpha));
			if (mTime > 2.0f && (mHasNewLevel || !mNewHats.empty()))
			{
				const std::string text = mNewHats.empty() ? std::string("LEVEL UP!") : ((mHasNewLevel ? "LEVEL UP! New in the wardrobe: " : "New in the wardrobe: ") + mNewHats);
				drawer.printText((global::mOxyfontSmall.getWidth(text) > 288) ? global::mOxyfontTiny : global::mOxyfontSmall, Recti(200, 194, 0, 10), text, 5, (std::fmod(mClock, 0.6f) < 0.4f) ? withAlpha(GOLD, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
			}
			if (mTime > 1.5f)
				drawer.printText(global::mOxyfontSmall, Recti(200, 212, 0, 10), "A: Back to the harbor", 5, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
