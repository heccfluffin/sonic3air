/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage's bottom screen.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyBoard.h"
#include "sonic3air/menu/N3DSSpyEmotes.h"
#include "sonic3air/menu/N3DSSpyProps.h"
#include "sonic3air/menu/SharedResources.h"

#include <3ds.h>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			using gear::rgb;
			using gear::mix;

			const int MAX_TRAIL = 150;
			const int SELECT_BUTTONS_Y = 201;
			const int VOTE_BUTTONS_Y = 201;
			const int MAP_TOP = 26;						// The rows of the map in which something moves
			const int MAP_BOTTOM = 174;
			const int MAP_PAUSE = 3;					// Frames from one look at the map to the next one
			const uint32 REMEMBERED = 75 * TICKS;		// Longer ago doesn't help anymore

			std::string shorten(Font& font, std::string text, int width)
			{
				while (text.length() > 3 && font.getWidth(text) > width)
					text.erase(text.length() - ((text.compare(text.length() - 2, 2, "..") == 0) ? 3 : 1), 1).append((text.compare(text.length() - 2, 2, "..") == 0) ? "" : "..");
				return text;
			}

			// In two lines if there's no other way. Returns where the second one starts
			size_t findSplit(Font& font, const std::string& text, int width)
			{
				size_t split = text.length();
				while (split != std::string::npos && split > 0 && font.getWidth(text.substr(0, split)) > width)
					split = text.rfind(' ', split - 1);
				return (split == std::string::npos || split >= text.length()) ? std::string::npos : split;
			}
		}

		uint32 Board::getIconPixel(bool capsule, int x, int y)
		{
			static const char* const CAPSULE[ICON_SIZE] = { "...oyo...", "..gwggg..", ".gwggggd.", ".ggggggd.", "yyyyyyyoo", ".bcbbbbn.", ".bcbbbbn.", ".bbbbbbn.", "ooooooooo" };
			static const char* const BUTTON[ICON_SIZE] = { ".........", ".........", "..rrrrr..", ".rprrrrm.", ".rrrrrrm.", "sssssssss", "stttttttt", "stttttttt", "ttttttttt" };
			if (x < 0 || y < 0 || x >= ICON_SIZE || y >= ICON_SIZE)
				return 0;
			switch ((capsule ? CAPSULE : BUTTON)[y][x])
			{
				case 'o':  return 0xc08018;
				case 'y':  return 0xffe060;
				case 'g':  return 0xa8d8f8;
				case 'w':  return 0xffffff;
				case 'd':  return 0x6898d0;
				case 'b':  return 0x3858e0;
				case 'c':  return 0x90a8ff;
				case 'n':  return 0x182c90;
				case 'r':  return 0xf03028;
				case 'p':  return 0xffb0a0;
				case 'm':  return 0xa01010;
				case 's':  return 0xd8dce8;
				case 't':  return 0x7880a0;
				default:   return 0;
			}
		}

		int Board::getNumGuesses() const
		{
			return (nullptr != mGame && mGame->getNumPlayers() >= 7) ? (int)Game::Guess::NUM : 2;		// There's nobody else on a small ship
		}

		void Board::drawMark(int x, int y, int mark)
		{
			// Only liars get to see it: a green tick, a yellow dot, or a red "!"
			static const char* const SHAPES[3][7] =
			{
				{ "..###..", "..###..", "..###..", "...#...", ".......", "..###..", "..###.." },
				{ ".......", "..###..", ".#####.", ".#####.", ".#####.", "..###..", "......." },
				{ "......#", ".....##", "....##.", "#..##..", "####...", ".##....", "......." }
			};
			const uint32 color = (mark <= 0) ? rgb(0xff4838) : (mark == 1) ? rgb(0xffc828) : rgb(0x38d850);
			mCanvas.fill(Recti(x - 1, y - 1, 9, 9), rgb(0x080a1c));
			for (int row = 0; row < 7; ++row)
			{
				for (int column = 0; column < 7; ++column)
				{
					if (SHAPES[std::min(std::max(mark, 0), 2)][row][column] == '#')
						mCanvas.fill(Recti(x + column, y + row, 1, 1), color);
				}
			}
		}

		void Board::drawReporter(int x, int y)
		{
			for (int k = 0; k < ICON_SIZE * ICON_SIZE; ++k)
			{
				const uint32 color = getIconPixel(mGame->isAboutCapsule(), k % ICON_SIZE, k / ICON_SIZE);
				if (color != 0)
					mCanvas.fill(Recti(x + k % ICON_SIZE, y + k / ICON_SIZE, 1, 1), rgb(color));
			}
		}


		bottomscreen::Page::Area Board::updatePage(const Touch& touch, uint32_t* canvas, bool everything)
		{
			++mTicks;
			mControls.mDown |= touch.mDown;
			mControls.mReleased |= touch.mReleased;
			mControls.mHeld = touch.mHeld;
			mControls.mX = (float)touch.mX;
			mControls.mY = (float)touch.mY;
			if (mMode != Mode::MAP || nullptr == mGame || mGame->getNumPlayers() == 0 || mGame->getPlayer(mMe).mChecks)
				mChoosesSabotage = mChoosesDoor = mShowsRole = false;
			if (mMode != Mode::VOTE)
			{
				mGuess = 0;
				mChoosesSwap = false;
				mSwapWho = -1;
			}
			if (touch.mDown && mMode != Mode::JOB)
				choose(touch.mX, touch.mY);
			mParts.clear();
			if (isMoving())
				return updateMap((uint32*)canvas, everything);
			mHasBase = false;
			if (isMap() && nullptr != mGame && mGame->getNumPlayers() > 0)
				collectFaces();

			// Only drawn if something has changed
			const uint64 state = getState();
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

		uint64 Board::getBaseState() const
		{
			// Everything on the map page that isn't drawn by "drawMovingParts"
			uint64 state = 1;
			const auto add = [&](int64 value)  { state = state * 1099511628211ull + (uint64)(value + 77); };
			const Player& player = mGame->getPlayer(mMe);
			add((int64)rmx::getMurmur2_64(mTitle));
			add((int64)rmx::getMurmur2_64(mOtherLabel));
			add(canEmote() ? 1 : 0);
			add(mMe);
			add(player.mIsSpy);
			add(player.mIsOut);
			for (int k = 0; k < mGame->getNumPlayers() && mGame->isHunt(); ++k)
				add(mGame->getPlayer(k).mSeeks);
			for (const Job& job : player.mJobs)
				add(job.mStation * 2 + (job.mDone ? 1 : 0));
			for (const Job& trick : mGame->getTricks())
				add(trick.mStation * 2 + (trick.mDone ? 1 : 0));
			add(!mOtherLabel.empty() && mGame->canUseOther(mMe));
			for (int k = 1; k <= 4; ++k)
				add(canSabotage((Sabotage)k));
			add(mShowsRole ? 1 : 0);
			add(mRole.size());
			add(mChoosesSabotage ? (1 + mGame->getSabotagePause() / TICKS + mGame->getDoorPause() / TICKS * 100) : 0);
			add(mChoosesDoor ? (1 + ((mTicks / 24) & 1)) : 0);
			for (int room = 0; room < getMap().getNumRooms(); ++room)
				add(mGame->getDoorTicks(room) > 0);
			return state;
		}

		bottomscreen::Page::Area Board::updateMap(uint32* canvas, bool everything)
		{
			// Somebody's always walking around, and drawing the whole page takes longer than a frame. So everything that stays the same is kept as a
			// picture, the rest gets drawn over a copy of it, and only the parts that look different then go to the screen
			const int WIDTH = gear::Canvas::WIDTH;
			const int HEIGHT = gear::Canvas::HEIGHT;
			const uint64 base = getBaseState();
			const bool isNew = (everything || !mHasBase || base != mLastBase);
			if (!isNew && --mPause > 0)
				return Area();
			mPause = MAP_PAUSE;
			collectFaces();
			const uint64 state = getState();
			if (!isNew && state == mLastState)
				return Area();
			mLastState = state;
			mLastBase = base;
			mBase.resize((size_t)(WIDTH * HEIGHT));
			mWork.resize((size_t)(WIDTH * HEIGHT));
			if (isNew)
			{
				mHasBase = true;
				mCanvas.setPixels(&mBase[0]);
				drawAll();
				mWork = mBase;
			}
			else
				memcpy(&mWork[MAP_TOP * WIDTH], &mBase[MAP_TOP * WIDTH], (size_t)((MAP_BOTTOM - MAP_TOP) * WIDTH) * sizeof(uint32));
			mCanvas.setPixels(&mWork[0]);
			mCanvas.setClip(Recti(0, MAP_TOP, WIDTH, MAP_BOTTOM - MAP_TOP));
			drawMovingParts();
			mCanvas.resetClip();
			mCanvas.setPixels(canvas);

			Area area;
			area.mWidth = WIDTH;
			area.mHeight = HEIGHT;
			if (everything)
			{
				memcpy(canvas, &mWork[0], (size_t)(WIDTH * HEIGHT) * sizeof(uint32));
				return area;
			}
			const int TILE_WIDTH = 16;
			const int TILE_HEIGHT = 8;
			const int first = isNew ? 0 : (MAP_TOP / TILE_HEIGHT * TILE_HEIGHT);
			const int last = isNew ? HEIGHT : MAP_BOTTOM;
			for (int y = first; y < last; y += TILE_HEIGHT)
			{
				bool isLonger = false;				// The tile to the left has changed as well
				for (int x = 0; x < WIDTH; x += TILE_WIDTH)
				{
					bool differs = false;
					for (int row = y; row < y + TILE_HEIGHT; ++row)
					{
						const uint32* source = &mWork[x + row * WIDTH];
						uint32* target = &canvas[x + row * WIDTH];
						if (!differs && memcmp(source, target, TILE_WIDTH * sizeof(uint32)) == 0)
							continue;
						differs = true;
						memcpy(target, source, TILE_WIDTH * sizeof(uint32));
					}
					if (differs && isLonger)
						mParts.back().mWidth += TILE_WIDTH;
					else if (differs)
					{
						Area part;
						part.mX = x;
						part.mY = y;
						part.mWidth = TILE_WIDTH;
						part.mHeight = TILE_HEIGHT;
						mParts.push_back(part);
					}
					isLonger = differs;
				}
			}
			return mParts.empty() ? Area() : area;
		}

		Board::Pick Board::takePick()
		{
			const Pick pick = mPick;
			mPick = Pick();
			return pick;
		}

		LittleGame::Controls Board::takeControls()
		{
			const LittleGame::Controls controls = mControls;
			mControls.mDown = false;
			mControls.mReleased = false;
			return controls;
		}

		void Board::addToTrail(const Vec2f& position)
		{
			if (!mTrail.empty() && std::fabs(mTrail.back().x - position.x) + std::fabs(mTrail.back().y - position.y) < 28.0f)
				return;
			mTrail.push_back(position);
			if ((int)mTrail.size() > MAX_TRAIL)
				mTrail.erase(mTrail.begin());
		}

		uint64 Board::getState()
		{
			uint64 state = (uint64)mMode;
			const auto add = [&](int64 value)  { state = state * 1099511628211ull + (uint64)(value + 77); };
			const auto addText = [&](const std::string& text)  { add((int64)rmx::getMurmur2_64(text)); };
			addText(mTitle);
			add((canEmote() ? 1 : 0) + (isEmoting() ? 2 : 0));
			if (isEmoting())
				return state;
			if (mMode == Mode::JOB)
				add(mTicks / 2);
			else if (mMode == Mode::SELECT)
			{
				add(mWho);
				add(mMix);
				for (const Cell& cell : mCells)
					add((cell.mHasFigure ? 1 : 0) + (cell.mIsSurprise ? 2 : 0) + (cell.mIsTaken ? 4 : 0));
			}
			else if (mMode == Mode::TEXT || mMode == Mode::TRACKS)
			{
				for (const std::string& line : mLines)
					addText(line);
				add(mWho);
			}
			else if (mMode == Mode::RAP)
			{
				add(mHasBooed);
				add(mTomatoesLeft);
				add(mIsVerdict);
				add(mHasCheered);
				add(mBoos);
				add(mBoosNeeded);
				addText(mSentence);
			}
			else if (mMode == Mode::TALK)
			{
				add(mIsReady);
				add(mCanVote);
				add(mTab);
				add((int)mHotTabs);
				add(mPhrase);
				add(mWho);
				add(mPlace);
				addText(mSentence);
				for (const std::string& text : mTabs)
					addText(text);
				for (const std::string& text : mPhrases)
					addText(text);
				for (const int8 mark : mMarks)
					add(mark);
				for (const int8 mark : mRoomMarks)
					add(mark);
				for (const std::string& text : mQuick)
					addText(text);
			}
			else if (mMode == Mode::VOTE)
			{
				add(mWho);
				add(mHasVoted);
				add(mWawario);
				add(mChoosesSwap);
				add(mGuess);
				add(nullptr != mGame && mGame->canGuess(mMe));
				add(mSwapWho);
				add(nullptr != mGame && mGame->canSwap(mMe));
				for (int k = 0; nullptr != mGame && k < mGame->getNumPlayers(); ++k)
					add(mGame->getVote(k) != Game::NO_VOTE);
			}
			else if (nullptr != mGame && mGame->getNumPlayers() > 0)
			{
				const Player& player = mGame->getPlayer(mMe);
				add((int)player.mX / 8);
				add((int)player.mY / 6);
				add(player.mIsOut);
				add(player.mVent);
				add(mGame->getNoise().mTicks > 0);
				if (mGame->isHunt())
				{
					add(mGame->countHidden());
					add(player.mSeeks);
					add(mGame->getCalls().empty() ? 0 : (int64)(mGame->getTick() / 4));
				}
				add(player.getJobsDone());
				add(mGame->getTricksDone());
				add((int64)mGame->getSabotage());
				add(mShowsRole ? 1 : 0);
				add(mRole.size());
				add(mChoosesSabotage ? (1 + mGame->getSabotagePause() / TICKS + mGame->getDoorPause() / TICKS * 100) : 0);
				add(mChoosesDoor);
				addText(mOtherLabel);
				for (int room = 0; room < getMap().getNumRooms(); ++room)
					add(mGame->getDoorTicks(room) > 0);
				add(player.mWatch + player.mCam * 4 + (int)player.mLookX / 8 * 64 + (int)player.mLookY / 8 * 65536);
				if (player.mChecks || isWithoutRadio())
					add(mTicks / 6);
				add((mTicks / 24) & 1);
				add((int64)mTrail.size());
				add(mWho);
				add(mPlace);
				addText(mSentence);
				add(mCanTalk);
				for (const Face& face : mShownFaces)
				{
					add(face.mWho);
					add(face.mX * 256 + face.mY);
					add(face.mStrength / 24);
					add(face.mIsGuess ? 1 : 0);
				}
			}
			return state;
		}

		Recti Board::getRoomRect(int room) const
		{
			const int height = getDeckHeight();
			const int width = 312 / getMap().mPerDeck;
			const int x = 4 + room % getMap().mPerDeck * width;
			return Recti(x, 31 + getShiftAt(x + width / 2) + room / getMap().mPerDeck * height, width - 1, height - 3);
		}

		int Board::getShiftAt(int x) const
		{
			// The lowest part is as far down as it gets
			const float place = ((float)(x - 4) + 0.5f) * (float)getMap().getWidth() / 312.0f;
			return (getMostLift() > 0) ? (getShift() - getLift(place) * getShift() / getMostLift()) : 0;
		}

		Vec2i Board::getShape(int room, int x) const
		{
			const int deck = room / getMap().mPerDeck;
			const float place = ((float)(x - 4) + 0.5f) * (float)getMap().getWidth() / 312.0f;
			const int top = 31 + getShiftAt(x) + deck * getDeckHeight();
			return Vec2i(top + getDrop(deck, place) * (getDeckHeight() - 3) / DECK_HEIGHT, toMapY(place, (float)getFloor(deck, place)));
		}

		int Board::toMapY(float x, float y) const
		{
			const int height = getDeckHeight();
			const int deck = clamp((int)(y / (float)DECK_HEIGHT), 0, getMap().mDecks - 1);
			return 31 + getShiftAt(toMapX(x)) + deck * height + roundToInt((y - (float)(deck * DECK_HEIGHT)) * (float)(height - 5) / (float)FLOOR_Y);
		}

		void Board::collectFaces()
		{
			// Those in sight are where they are, and the others where they've been seen last
			mShownFaces.clear();
			mNoteOrder.clear();
			const bool isMeeting = (mMode == Mode::NOTES);
			const uint32 now = isMeeting ? mGame->getMeetingTick() : mGame->getTick();
			int count[MAX_ROOMS] = { 0 };
			bool isShown[MAX_PLAYERS] = { false };
			for (int k = 0; k < mGame->getNumPlayers() && !isMeeting; ++k)
			{
				const Player& player = mGame->getPlayer(k);
				const int look = mGame->getLook(mMe, k);		// Or whoever that seems to be
				if (mGame->isHunt() && player.mDisguise != 0 && mGame->getPlayer(mMe).mSeeks)
					continue;						// It's only a thing!
				if (k == mMe || look == mMe || player.mIsOut || isShown[look])
					continue;
				if ((mGame->canSee(mMe, k) && mGame->getStartTicks() <= 0) || mGame->getPlayer(mMe).mTracks == k)
				{
					Face face;
					face.mWho = look;
					isShown[look] = true;
					face.mX = toMapX(player.mX) / 2 * 2 - FACE_SIZE / 2;
					face.mY = std::max(toMapY(player.mX, player.mY) / 2 * 2 - FACE_SIZE, 32);		// Not over the title
					mShownFaces.push_back(face);
				}
			}
			for (const Illusion& illusion : mGame->getIllusions())
			{
				// Seems to be there. But it's the real one that counts, if that one's in sight
				if (isMeeting || illusion.mAs == mMe || isShown[illusion.mAs] || mGame->getPlayer(mMe).mIsSpy || !mGame->canSeeIllusion(mMe, illusion))
					continue;
				Face face;
				face.mWho = illusion.mAs;
				isShown[illusion.mAs] = true;
				face.mX = toMapX(illusion.mBody.mX) / 2 * 2 - FACE_SIZE / 2;
				face.mY = std::max(toMapY(illusion.mBody.mX, illusion.mBody.mY) / 2 * 2 - FACE_SIZE, 32);
				mShownFaces.push_back(face);
			}
			for (int k = 0; k < mGame->getNumPlayers(); ++k)
			{
				if (k == mMe || mGame->getPlayer(k).mIsOut)
					continue;
				mNoteOrder.push_back(k);
				if (isShown[k])
					continue;
				Face face;
				face.mWho = k;
				const std::vector<Note>& notes = mGame->getNotes(mMe, k);
				if (notes.empty())
					continue;
				const Note& note = notes.back();
				const uint32 ago = now - std::min<uint32>(note.mTick, now);
				if (ago > REMEMBERED || note.mRoom < 0)
					continue;
				face.mRoom = note.mRoom;
				if (!isMeeting)
				{
					// While walking around, it's about where they are now: probably in the room they went to. And nobody's here who isn't in sight
					if (note.mHeading >= 0 && note.mHeading != note.mRoom)
					{
						face.mRoom = note.mHeading;
						face.mIsGuess = true;
					}
					if (face.mRoom == mGame->getPlayer(mMe).getRoom() && ago > 60)
						continue;
				}
				face.mX = count[face.mRoom]++;			// Gets a place below, once it's known how many there are
				face.mStrength = 256 - (int)(ago * 150 / REMEMBERED);
				if (isMeeting && note.mHeading >= 0 && note.mHeading != note.mRoom)
					face.mArrow = (note.mHeading / getMap().mPerDeck != note.mRoom / getMap().mPerDeck) ? 2 : (note.mHeading > note.mRoom) ? 1 : -1;
				mShownFaces.push_back(face);
			}
			for (Face& face : mShownFaces)
			{
				if (face.mRoom < 0)
					continue;
				// In rows, and closer together if they'd be over the room's name
				const Recti rect = getRoomRect(face.mRoom);
				const int most = std::max((rect.height - (hasLongRooms() ? 9 : 18)) / 16, 1);
				const int columns = std::max((count[face.mRoom] + most - 1) / most, hasLongRooms() ? 4 : 3);
				const int index = face.mX;
				face.mX = rect.x + 1 + index % columns * (rect.width - 17) / (columns - 1);
				face.mY = rect.y + rect.height - 18 - index / columns * 16;
			}
			if (isMeeting)
			{
				const auto getTick = [&](int who)  { const std::vector<Note>& notes = mGame->getNotes(mMe, who);  return notes.empty() ? 0 : notes.back().mTick; };
				std::stable_sort(mNoteOrder.begin(), mNoteOrder.end(), [&](int a, int b)  { return getTick(a) > getTick(b); });
			}
		}

		bool Board::isWithoutRadio() const
		{
			const Player& player = mGame->getPlayer(mMe);
			return mMode == Mode::MAP && mGame->getSabotage() == Sabotage::COMMS && !player.mIsSpy && !player.mIsOut;
		}

		bool Board::canSabotage(Sabotage sabotage) const
		{
			if (sabotage == Sabotage::DOORS)
				return mGame->getDoorPause() == 0 && mGame->getSabotage() != Sabotage::ENGINE;
			return mGame->getSabotagePause() == 0 && mGame->getSabotage() == Sabotage::NONE;
		}

		void Board::chooseOnMap(int x, int y)
		{
			if (nullptr == mGame || mGame->getNumPlayers() == 0 || mGame->getPlayer(mMe).mChecks)
				return;
			if (y < 30)
			{
				if (hasSabotage() && x >= 228)
				{
					mPick.mKind = Pick::SWITCH;
					mChoosesSabotage = !mChoosesSabotage && !mChoosesDoor;
					mChoosesDoor = false;
				}
				else if (!mOtherLabel.empty() && x >= (hasSabotage() ? 140 : 228))
					mPick.mKind = Pick::OTHER;
				return;
			}
			if (mChoosesDoor)
			{
				for (int room = 0; room < getMap().getNumRooms(); ++room)
				{
					if (!getRoomRect(room).contains(Vec2i(x, y)))
						continue;
					mPick.mKind = Pick::DOOR;
					mPick.mIndex = room;
					mChoosesDoor = false;
				}
				return;
			}
			if (!mChoosesSabotage)
				return;
			for (int k = 0; k < 4; ++k)
			{
				if (!getSabotageRect(k).contains(Vec2i(x, y)))
					continue;
				const Sabotage sabotage = (Sabotage)(k + 1);
				if (!canSabotage(sabotage))
				{
					mPick.mKind = Pick::WRONG;
					return;
				}
				mChoosesSabotage = false;
				if (sabotage == Sabotage::DOORS)
				{
					mPick.mKind = Pick::SWITCH;
					mChoosesDoor = true;
					return;
				}
				mPick.mKind = Pick::SABOTAGE;
				mPick.mIndex = k + 1;
			}
		}

		void Board::choose(int x, int y)
		{
			if (canEmote() && y < 30 && x >= ((hasSabotage() && !mShowsEmotes) ? 140 : 228) && (x < 228 || !hasSabotage() || mShowsEmotes))
			{
				mShowsEmotes = !mShowsEmotes;
				mShowsRole = false;
				mPick.mKind = Pick::SWITCH;
				return;
			}
			if (isEmoting())
			{
				for (int k = 0; k < NUM_EMOTES; ++k)
				{
					if (!getEmoteRect(k).contains(Vec2i(x, y)))
						continue;
					mPick.mKind = Pick::EMOTE;
					mPick.mIndex = k;
				}
				return;
			}
			if (mMode == Mode::RAP)
			{
				mPick.mKind = (y < 60) ? Pick::NONE : (mIsVerdict && x < 160) ? Pick::CHEER : Pick::BOO;
				return;
			}
			if (mMode == Mode::TRACKS)
			{
				for (int k = 0; k < (int)mLines.size(); ++k)
				{
					if (!getTrackRect(k).contains(Vec2i(x, y)))
						continue;
					mPick.mKind = mLines[k].empty() ? Pick::WRONG : Pick::WHO;
					mPick.mIndex = k;
				}
				if (y >= 220)
					mPick.mKind = Pick::BACK;
				return;
			}
			if (mMode == Mode::SELECT)
			{
				if (y >= SELECT_BUTTONS_Y)
				{
					mPick.mKind = (x < 106) ? Pick::BACK : Pick::MIX;
					return;
				}
				for (int k = 0; k < (int)mCells.size(); ++k)
				{
					if (getCellRect(k).contains(Vec2i(x, y)))
					{
						mPick.mKind = Pick::WHO;
						mPick.mIndex = k;
					}
				}
				return;
			}
			if (mMode == Mode::MAP)
			{
				if (mShowsRole || (y < 30 && x < 50 && !mRole.empty()))
				{
					mShowsRole = !mShowsRole;
					mPick.mKind = Pick::SWITCH;
					return;
				}
				chooseOnMap(x, y);
				return;
			}
			if (mMode == Mode::VOTE && nullptr != mGame && mGame->canGuess(mMe))
			{
				// One tap after another: a spy, the Glitch, the Jester, and back again
				if (y < 30)
				{
					if (x >= 238)
					{
						mGuess = (mGuess + 1) % getNumGuesses();
						mPick.mKind = Pick::SWITCH;
					}
					return;
				}
				if (mGuess != 0)
				{
					for (int k = 0; k < mGame->getNumPlayers(); ++k)
					{
						if (!getVoteRect(k).contains(Vec2i(x, y)))
							continue;
						if (mGame->getPlayer(k).mIsOut || k == mMe)
						{
							mPick.mKind = Pick::WRONG;
							continue;
						}
						mPick.mKind = Pick::GUESS;
						mPick.mIndex = k + 100 * mGuess;
						mGuess = 0;
						break;
					}
					return;
				}
			}
			if (mMode == Mode::VOTE && nullptr != mGame && mGame->canSwap(mMe))
			{
				// Whoever can swap two of them may do that before or after their own vote
				if (y < 30)
				{
					if (x >= 238)
					{
						mChoosesSwap = !mChoosesSwap;
						mSwapWho = -1;
						mPick.mKind = Pick::SWITCH;
					}
					return;
				}
				if (mChoosesSwap)
				{
					for (int k = 0; k < mGame->getNumPlayers(); ++k)
					{
						if (!getVoteRect(k).contains(Vec2i(x, y)))
							continue;
						if (mGame->getPlayer(k).mIsOut)
							mPick.mKind = Pick::WRONG;
						else if (mSwapWho == k)
							mSwapWho = -1;
						else if (mSwapWho < 0)
						{
							mSwapWho = k;
							mPick.mKind = Pick::SWITCH;
						}
						else
						{
							mPick.mKind = Pick::SWAP;
							mPick.mIndex = mSwapWho + 100 * k;
							mChoosesSwap = false;
							mSwapWho = -1;
						}
					}
					return;
				}
			}
			if (mMode == Mode::VOTE)
			{
				if (mHasVoted || nullptr == mGame || mGame->getPlayer(mMe).mIsOut)
					return;
				if (y >= VOTE_BUTTONS_Y)
				{
					mPick.mKind = (mWawario == 0) ? ((x < 124) ? Pick::SKIP : Pick::VOTE) : (x < 80) ? Pick::SKIP : (x < 168) ? Pick::WAWARIO : Pick::VOTE;
					return;
				}
				for (int k = 0; k < mGame->getNumPlayers(); ++k)
				{
					if (!getVoteRect(k).contains(Vec2i(x, y)))
						continue;
					mPick.mKind = Pick::WHO;
					mPick.mIndex = k;
				}
				return;
			}
			if (!mCanTalk || (mMode != Mode::NOTES && mMode != Mode::TALK))
				return;
			if (y < 30)
			{
				mPick.mKind = (x > 236) ? Pick::SWITCH : (mMode == Mode::TALK && x > 172) ? Pick::READY : Pick::NONE;
				return;
			}
			if (mMode == Mode::TALK)
			{
				if (x >= 72 && y >= 31 && y < 210 && (mWho >= 0 || mPlace >= 0))
				{
					const std::vector<int> choices = getChoices();
					for (size_t k = 0; k < choices.size(); ++k)
					{
						if (!getChoiceRect((int)k, (int)choices.size()).contains(Vec2i(x, y)))
							continue;
						mPick.mKind = (mWho >= 0) ? Pick::WHO : Pick::PLACE;
						mPick.mIndex = choices[k];
					}
					return;
				}
				if (y >= 211)
				{
					mPick.mIndex = clamp((x - 4) / 78, 0, 3);
					if (mPick.mIndex < (int)mQuick.size())
						mPick.mKind = Pick::QUICK;
				}
				else if (x < 72)
				{
					mPick.mIndex = (y - 32) / getTabHeight();
					if (mPick.mIndex >= 0 && mPick.mIndex < (int)mTabs.size())
						mPick.mKind = Pick::TAB;
				}
				else
				{
					const int row = (y - 32) / 19;
					const int page = mPhrase / 8;
					mPick.mIndex = (getNumPages() == 1) ? row : (row >= 8) ? ((page + 1) % getNumPages() * 8) : (page * 8 + row);
					if (getNumPages() > 1 && row >= 8)
					{
						mPick.mKind = Pick::BACK;			// Turns the page
						return;
					}
					if (mPick.mIndex >= 0 && mPick.mIndex < (int)mPhrases.size())
						mPick.mKind = Pick::PHRASE;
				}
				return;
			}
			if (mWho >= 0)
			{
				// A head on the map, or their line below it
				for (const Face& face : mShownFaces)
				{
					if (Recti(face.mX - 1, face.mY - 1, FACE_SIZE + 2, FACE_SIZE + 2).contains(Vec2i(x, y)))
					{
						mPick.mKind = Pick::WHO;
						mPick.mIndex = face.mWho;
						return;
					}
				}
				for (size_t k = 0; k < mNoteOrder.size(); ++k)
				{
					if (getNoteRect((int)k).contains(Vec2i(x, y)))
					{
						mPick.mKind = Pick::WHO;
						mPick.mIndex = mNoteOrder[k];
						return;
					}
				}
			}
			else if (mPlace >= 0)
			{
				for (int room = 0; room < getMap().getNumRooms(); ++room)
				{
					if (getRoomRect(room).contains(Vec2i(x, y)))
					{
						mPick.mKind = Pick::PLACE;
						mPick.mIndex = room;
						return;
					}
				}
			}
		}

		void Board::drawAll()
		{
			mCanvas.resetClip();
			if (mMode == Mode::JOB)
			{
				mJob.draw(mCanvas);
				return;
			}
			mCanvas.fill(Recti(0, 0, 320, 240), rgb(0x080a1c));
			for (int k = 0; k < 40; ++k)
				mCanvas.fill(Recti((k * 83) % 320, (k * 47) % 240, 1, 1), rgb(0x484878));
			const bool hasButton = mCanTalk && (mMode == Mode::NOTES || mMode == Mode::TALK);
			const bool isPlaying = (mMode == Mode::MAP && nullptr != mGame && mGame->getNumPlayers() > 0 && !mGame->getPlayer(mMe).mChecks);
			const bool hasOther = canEmote() || (isPlaying && !mOtherLabel.empty());
			const bool canSwap = (mMode == Mode::VOTE && nullptr != mGame && mGame->canSwap(mMe));
			const bool canGuess = (mMode == Mode::VOTE && nullptr != mGame && mGame->canGuess(mMe));
			const bool hasRole = isPlaying && !mRole.empty() && !isEmoting();
			const int titleX = hasRole ? 52 : 6;
			const Recti title(titleX, 5, (canSwap || canGuess) ? 228 : (canEmote() && (!isPlaying || isEmoting())) ? 220 : isPlaying ? (308 - (hasSabotage() ? 88 : 0) - (hasOther ? 88 : 0) + 6 - titleX) : !hasButton ? 308 : (mMode == Mode::TALK) ? 164 : 228, 22);
			if (hasRole)
			{
				const Recti role(6, 5, 42, 22);
				mCanvas.drawPanel(role, mShowsRole ? rgb(0x6080ff) : rgb(0xd880ff), 120);
				mCanvas.drawLabel(role, mShowsRole ? "BACK" : "ROLE", rgb(0xffffff));
			}
			mCanvas.drawPanel(title, rgb(0xffcc33), 90);
			const bool isAsking = (hasButton && (mWho >= 0 || mPlace >= 0));
			if (isAsking)
			{
				// The sentence so far
				mCanvas.drawText(global::mOxyfontTiny, Recti(title.x + 5, title.y + 1, title.width - 10, 9), (mWho >= 0) ? "WHO?  TAP A HEAD" : "WHERE?  TAP A ROOM", 5, rgb(0xffcc33));
				mCanvas.drawText(global::mOxyfontTiny, Recti(title.x + 5, title.y + 10, title.width - 10, 9), shorten(global::mOxyfontTiny, mSentence, title.width - 12), 5, rgb(0xffffff));
			}
			else
				mCanvas.drawLabel(title, isEmoting() ? std::string("ONLY FLICKIES CAN SEE IT") : mChoosesDoor ? std::string("TAP A ROOM TO SHUT IT") : mChoosesSwap ? ((mSwapWho >= 0) ? ("SWAP " + mNames[mSwapWho] + " WITH...") : std::string("SWAP WHOSE VOTES?")) :
								  (canGuess && mGuess != 0) ? std::string((mGuess == 1) ? "WHO IS A SPY?  WRONG: YOU GO" : (mGuess == 2) ? "WHO IS THE GLITCH?" : "WHO IS THE JESTER?") : mTitle, rgb(0xffffff));
			if (canGuess)
			{
				const Recti guess(238, 5, 76, 22);
				mCanvas.drawPanel(guess, (mGuess != 0) ? rgb(0xff6050) : rgb(0xd880ff), 120);
				mCanvas.drawLabel(guess, (mGuess == 0) ? "GUESS" : (mGuess + 1 < getNumGuesses()) ? ((mGuess == 1) ? "GLITCH?" : "JESTER?") : "BACK", rgb(0xffffff));
			}
			if (canSwap)
			{
				const Recti swap(238, 5, 76, 22);
				mCanvas.drawPanel(swap, rgb(0xd880ff), 120);
				mCanvas.drawLabel(swap, mChoosesSwap ? "BACK" : "SWAP", rgb(0xffffff));
			}
			if (isPlaying && hasSabotage())
			{
				const Recti sabotage(230, 5, 84, 22);
				const bool isOpen = mChoosesSabotage || mChoosesDoor;
				const bool isReady = canSabotage(Sabotage::LIGHTS) || canSabotage(Sabotage::DOORS);
				mCanvas.drawPanel(sabotage, isOpen ? rgb(0x6080ff) : isReady ? rgb(0xff4038) : rgb(0x604050), isReady ? 150 : 40);
				mCanvas.drawLabel(sabotage, isOpen ? "BACK" : "SABOTAGE", isReady ? rgb(0xffffff) : rgb(0xa08890));
			}
			if (hasOther)
			{
				const Recti other((hasSabotage() && !isEmoting()) ? 142 : 230, 5, 84, 22);
				const bool isReady = canEmote() || mGame->canUseOther(mMe);
				mCanvas.drawPanel(other, isReady ? rgb(0x60ff78) : rgb(0x405048), isReady ? 120 : 30);
				mCanvas.drawLabel(other, isEmoting() ? std::string("BACK") : canEmote() ? std::string("EMOJI") : mOtherLabel, isReady ? rgb(0xffffff) : rgb(0x88a090));
			}
			if (hasButton && mMode == Mode::TALK)
			{
				const Recti ready(173, 5, 62, 22);
				mCanvas.drawPanel(ready, (mIsReady || !mCanVote) ? rgb(0x303858) : rgb(0xff5548), (mIsReady || !mCanVote) ? 0 : 110);
				mCanvas.drawLabel(ready, mIsReady ? "READY" : "VOTE!", mIsReady ? rgb(0x60ff78) : mCanVote ? rgb(0xffffff) : rgb(0x606888));
			}
			if (hasButton)
			{
				mCanvas.drawPanel(Recti(238, 5, 76, 22), rgb(0x60ff78), 120);
				mCanvas.drawLabel(Recti(238, 5, 76, 22), (mMode == Mode::TALK) ? "VIEW MAP" : "TALK", rgb(0xffffff));
			}
			if (isEmoting())
			{
				drawEmotes();
				return;
			}
			if (mMode == Mode::SELECT)
			{
				drawSelection();
				return;
			}
			if (mMode == Mode::RAP)
			{
				if (mIsVerdict)
					drawVerdict();
				else
					drawRap();
				return;
			}
			if (mMode == Mode::TRACKS)
			{
				drawTracks();
				return;
			}
			if (mMode == Mode::TEXT || (mMode != Mode::TALK && (nullptr == mGame || mGame->getNumPlayers() == 0)))
			{
				for (size_t k = 0; k < mLines.size(); ++k)
				{
					// Up to twenty of them
					const int step = std::min(20, 200 / (int)mLines.size());
					mCanvas.drawText((mLines.size() > 14) ? global::mOxyfontTiny : (mLines.size() > 9) ? global::mOxyfontSmall : global::mOxyfontRegular, Recti((mLines.size() > 9) ? 8 : 16, ((step < 20) ? 34 : 42) + (int)k * step, 308, 16), mLines[k], 4, rgb(0xd8e0ff));
				}
				return;
			}
			if (mMode == Mode::TALK)
			{
				drawTalk();
				return;
			}
			if (mMode == Mode::VOTE)
			{
				drawVote();
				return;
			}
			if (mMode == Mode::MAP && mGame->getPlayer(mMe).mChecks)
			{
				drawVitals();
				return;
			}
			if (mShowsRole && mMode == Mode::MAP)
			{
				drawRole();
				return;
			}
			if (isWithoutRadio())
			{
				drawNoSignal();
				return;
			}
			drawMap();
			if (mMode == Mode::NOTES)
				drawNotes();
			else if (mChoosesSabotage)
				drawSabotages();
			else
				drawJobs();
		}

		void Board::drawRole()
		{
			// Who am I, and what can I do?
			int y = 40;
			for (size_t k = 0; k + 1 < mRole.size(); k += 2)
			{
				std::vector<std::string> lines(1);
				std::string word;
				for (const char ch : mRole[k + 1] + " ")
				{
					if (ch != ' ')
					{
						word += ch;
						continue;
					}
					if (!lines.back().empty() && global::mOxyfontRegular.getWidth(lines.back() + " " + word) > 284)
						lines.emplace_back();
					lines.back() += (lines.back().empty() ? "" : " ") + word;
					word.clear();
				}
				const Recti box(6, y, 308, 32 + (int)lines.size() * 14);
				const uint32 color = (k == 0) ? rgb(0xffcc33) : rgb(0x70b8ff);
				mCanvas.drawPanel(box, color, 60);
				mCanvas.drawText(global::mSonicFontB, Recti(box.x, y + 9, box.width, 12), mRole[k], 5, color);
				for (size_t n = 0; n < lines.size(); ++n)
					mCanvas.drawText(global::mOxyfontRegular, Recti(box.x, y + 26 + (int)n * 14, box.width, 12), lines[n], 5, rgb(0xffffff));
				y += box.height + 10;
			}
		}

		void Board::drawMap()
		{
			const bool isMeeting = (mMode == Mode::NOTES);
			const bool blink = ((mTicks / 24) & 1) != 0;
			for (int room = 0; room < getMap().getNumRooms(); ++room)
			{
				if (!getMap().hasRoom(room))
					continue;
				const Recti rect = getRoomRect(room);
				const bool found = isMeeting && (mGame->getMeetingPlace() == room);
				const bool chosen = isMeeting && (mPlace == room);
				// As it really is, with its hills and what hangs from the ceiling
				const uint32 inside = chosen ? rgb(0x907820) : found ? rgb(0x681828) : rgb(0x18204a);
				for (int x = rect.x; x < rect.x + rect.width; )
				{
					const Vec2i shape = getShape(room, x);
					int end = x + 1;
					while (end < rect.x + rect.width && getShape(room, end) == shape && getShiftAt(end) == getShiftAt(x))
						++end;
					mCanvas.fill(Recti(x, shape.x, end - x, shape.y - shape.x), inside);
					mCanvas.fill(Recti(x, shape.y, end - x, 2), rgb(0xb46c24));
					const int bottom = 31 + getShiftAt(x) + room / getMap().mPerDeck * getDeckHeight() + rect.height;
					if (bottom > shape.y + 2)
						mCanvas.fill(Recti(x, shape.y + 2, end - x, bottom - shape.y - 2), rgb(0x5c3818));
					x = end;
				}
				if (chosen)
				{
					mCanvas.fill(Recti(rect.x, rect.y, rect.width, 1), rgb(0xffe880));
					mCanvas.fill(Recti(rect.x, rect.y, 1, rect.height), rgb(0xffe880));
					mCanvas.fill(Recti(rect.x + rect.width - 1, rect.y, 1, rect.height), rgb(0xffe880));
				}
				if (!isMeeting && mGame->getDoorTicks(room) > 0)
				{
					// Nobody gets in or out
					for (int side = 0; side < 2; ++side)
					{
						for (int k = 0; k < rect.height - 2; k += 4)
							mCanvas.fill(Recti((side == 0) ? rect.x : (rect.x + rect.width - 3), rect.y + k, 3, std::min(4, rect.height - 2 - k)), ((k / 4) & 1) ? rgb(0xffcc33) : rgb(0x201810));
					}
				}
				if (mChoosesDoor)
				{
					const uint32 frame = blink ? rgb(0xff5548) : rgb(0x803038);
					mCanvas.fill(Recti(rect.x, rect.y, rect.width, 1), frame);
					mCanvas.fill(Recti(rect.x, rect.y, 1, rect.height), frame);
					mCanvas.fill(Recti(rect.x + rect.width - 1, rect.y, 1, rect.height), frame);
				}
			}

			for (int room = 0; room < getMap().getNumRooms(); ++room)
			{
				if (!getMap().hasRoom(room))
					continue;
				const Recti rect = getRoomRect(room);
				const bool found = isMeeting && (mGame->getMeetingPlace() == room);
				// The name, in two lines if there are two words
				const std::string name = getRoomName(room);
				const size_t space = name.find(' ');
				const uint32 color = found ? rgb(0xff9088) : rgb(0xa8b8f0);
				if (hasLongRooms())
				{
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 1, rect.width, 9), shorten(global::mOxyfontTiny, name, rect.width), 5, color);
					continue;
				}
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 1, rect.width, 9), name.substr(0, space), 5, color);
				if (space != std::string::npos)
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 9, rect.width, 9), name.substr(space + 1), 5, color);
			}
			for (const Platform& platform : getMap().mPlatforms)
			{
				const Recti rect = getRoomRect(platform.mRoom);
				const int x = toMapX((float)(platform.mRoom % getMap().mPerDeck * ROOM_WIDTH + platform.mX));
				mCanvas.fill(Recti(x, toMapY((float)(platform.mRoom % getMap().mPerDeck * ROOM_WIDTH + platform.mX), (float)(platform.mRoom / getMap().mPerDeck * DECK_HEIGHT + platform.mY)), toMapX((float)(platform.mRoom % getMap().mPerDeck * ROOM_WIDTH + platform.mX + platform.mWidth)) - x, 1), rgb(0x7c5428));
				(void)rect;
			}
			for (const Wall& wall : getMap().mWalls)
			{
				const Recti rect = getRoomRect(wall.mDeck * getMap().mPerDeck + wall.mColumn);
				mCanvas.fill(Recti(rect.x - 2, 31 + getShiftAt(rect.x) + wall.mDeck * getDeckHeight() - 1, 3, rect.height + 1), rgb(0xb46c24));
			}
			for (const Ride& ride : getMap().mRides)
			{
				// A line in its own color, with an arrow if there's no way back
				static const uint32 COLORS[(int)RideKind::_NUM] = { 0x50e0ff, 0xd0d0e8, 0xff7050, 0xffa0e0, 0xf0e060, 0xa0ffd0, 0xc8b0ff, 0xffffff };
				const uint32 color = rgb(COLORS[(int)ride.mKind]);
				const auto place = [&](const Point& point)  { return Vec2i(toMapX((float)point.mX), toMapY((float)point.mX, (float)point.mY)); };
				for (int k = 0; k + 1 < ride.mCount; ++k)
				{
					const Vec2i from = place(ride.getPoint(k));
					const Vec2i to = place(ride.getPoint(k + 1));
					const int steps = std::max(std::max(std::abs(to.x - from.x), std::abs(to.y - from.y)), 1);
					for (int i = 0; i <= steps; ++i)
						mCanvas.fill(Recti(from.x + (to.x - from.x) * i / steps, from.y + (to.y - from.y) * i / steps, 2, 2), color);
				}
				for (int back = 0; back < 2; ++back)
				{
					const Vec2i end = place(ride.getEnd(back != 0));
					if (back != 0 && !ride.mBothWays)
						mCanvas.fill(Recti(end.x - 1, end.y - 3, 4, 4), color);
					else
					{
						const bool isDown = !ride.mBothWays;
						for (int k = 0; k < 4; ++k)
							mCanvas.fill(Recti(end.x - k, isDown ? (end.y - k) : (end.y - 4 + k), k * 2 + 2, 1), color);
					}
				}
			}
			for (const Shaft& shaft : getMap().mShafts)
			{
				// Up with the spring, and down through the trapdoor
				const int up = toMapX((float)shaft.mSpringX);
				const int down = toMapX((float)shaft.mTrapX);
				const int upY = 29 + getShiftAt(up) + shaft.mDeck * getDeckHeight();
				const int downY = 29 + getShiftAt(down) + shaft.mDeck * getDeckHeight();
				for (int k = 0; k < 5; ++k)
				{
					mCanvas.fill(Recti(up - k, upY - 2 + k, k * 2 + 1, 1), rgb(0xffcc33));
					mCanvas.fill(Recti(down - k, downY + 2 - k, k * 2 + 1, 1), rgb(0xffcc33));
				}
			}

			if (isMeeting)
				drawMovingParts();
		}

		void Board::drawVents()
		{
			// The same color belongs together. The ways between them are for those who can use them, and for everybody in a meeting
			static const uint32 TUNNELS[8] = { 0xff7058, 0x50d8ff, 0xd880ff, 0x90f050, 0xffb030, 0xff70c0, 0x7890ff, 0x40e8b0 };
			const Player& player = mGame->getPlayer(mMe);
			const bool isMeeting = (mMode == Mode::NOTES);
			const bool showsWays = (isMeeting || player.mIsSpy || player.mRole == Role::ENGINEER);
			const bool blink = ((mTicks / 24) & 1) != 0;
			for (int pass = showsWays ? 0 : 1; pass < 2; ++pass)
			{
				for (int k = 0; k < getMap().mVents.mCount; ++k)
				{
					const Vent& vent = getMap().mVents[k];
					const Recti rect = getRoomRect(vent.mRoom);
					const int x = toMapX((float)vent.mX);
					const int y = rect.y + rect.height - 11;
					const uint32 tunnel = rgb(TUNNELS[k / 3 % 8]);
					if (pass == 1)
					{
						mCanvas.fill(Recti(x - 5, y - 1, 11, 9), rgb(0x080a1c));
						for (int i = 0; i < 3; ++i)
							mCanvas.fill(Recti(x - 4, y + i * 3, 9, 2), (!isMeeting && player.mVent == k && blink) ? rgb(0xffffff) : tunnel);
						continue;
					}
					// To the next one, in dots
					const Vent& next = getMap().mVents[vent.mNext];
					const Recti other = getRoomRect(next.mRoom);
					const float toX = (float)(toMapX((float)next.mX) - x);
					const float toY = (float)(other.y + other.height - 11 - y);
					const int dots = (int)(std::sqrt(toX * toX + toY * toY) / 6.0f);
					for (int i = 2; i < dots - 1; ++i)
						mCanvas.fill(Recti(x + roundToInt(toX * (float)i / (float)dots), y + 3 + roundToInt(toY * (float)i / (float)dots), 2, 2), mix(rgb(0x18204a), tunnel, (!isMeeting && player.mVent >= 0 && player.mVent / 3 == k / 3) ? 256 : 150));
				}
			}
		}

		void Board::drawMovingParts()
		{
			const Player& player = mGame->getPlayer(mMe);
			const bool isMeeting = (mMode == Mode::NOTES);
			const bool blink = ((mTicks / 24) & 1) != 0;

			// The room the player is in, and the one where something has to be repaired. Just what's empty in them gets another color
			const uint32 EMPTY = rgb(0x18204a);
			const int here = isMeeting ? -1 : player.getRoom();
			const int broken = (!isMeeting && mGame->getSabotage() != Sabotage::NONE) ? getRepairRoom(mGame->getSabotage()) : -1;
			for (int room = 0; room < getMap().getNumRooms(); ++room)
			{
				if (!getMap().hasRoom(room))
					continue;
				if (room != here && room != broken)
					continue;
				const Recti rect = getRoomRect(room);
				const uint32 color = (room == broken) ? (blink ? rgb(0xb42424) : rgb(0x601018)) : rgb(0x304888);
				for (int x = rect.x; x < rect.x + rect.width; ++x)
				{
					const Vec2i shape = getShape(room, x);
					for (int y = shape.x; y < shape.y; ++y)
					{
						uint32& pixel = mCanvas.access(x, y);
						if (pixel == EMPTY)
							pixel = color;
					}
				}
			}

			// Where the player has been, darker for longer ago. Only where nothing's to be read, and only inside of the rooms. The latest first, as
			// a place that already has a dot isn't empty anymore
			for (size_t k = mTrail.size(); k-- > 0; )
			{
				const int room = getRoomAt(mTrail[k].x, mTrail[k].y);
				const Recti rect = getRoomRect(room);
				const uint32 empty = (room == broken) ? (blink ? rgb(0xb42424) : rgb(0x601018)) : (room == here) ? rgb(0x304888) : (isMeeting && mPlace == room) ? rgb(0x907820) : (isMeeting && mGame->getMeetingPlace() == room) ? rgb(0x681828) : EMPTY;
				const uint32 color = mix(EMPTY, rgb(0x60ff78), (60 + (int)(k * 180 / mTrail.size())) & ~15);
				const int left = clamp(toMapX(mTrail[k].x) - 1, rect.x, rect.x + rect.width - 2);
				const int top = clamp(toMapY(mTrail[k].x, mTrail[k].y) - 4, rect.y + 1, rect.y + rect.height - 5);
				for (int i = 0; i < 4; ++i)
				{
					uint32& pixel = mCanvas.access(left + (i & 1), top + (i >> 1));
					if (pixel == empty)
						pixel = color;
				}
			}
			if (isMeeting)
				drawVents();
			const Capsule* const reported = (isMeeting && mGame->isAboutCapsule()) ? mGame->getReported() : nullptr;
			int markX = 0, markY = 0;
			if (nullptr != reported)
			{
				// Right there! If heads are in the way, it's a flag over them
				markX = toMapX(reported->mX);
				const int floor = toMapY(reported->mX, (float)getFloor(reported->mDeck, reported->mX));
				markY = floor - 7;
				for (int tries = 0; tries < 3; ++tries)
				{
					for (const Face& face : mShownFaces)
					{
						if (std::abs(face.mX + FACE_SIZE / 2 - markX) < FACE_SIZE / 2 + 11 && markY + 11 > face.mY && markY - 11 < face.mY + FACE_SIZE)
							markY = face.mY - 12;
					}
				}
				markY = std::max(markY, 44);
				mCanvas.fill(Recti(markX - 1, markY, 3, std::max(floor - markY, 1)), rgb(0xff3020));
			}
			for (const Face& face : mShownFaces)
			{
				const bool chosen = isMeeting && (mWho == face.mWho);
				mCanvas.fill(Recti(face.mX - 1, face.mY - 1, FACE_SIZE + 2, FACE_SIZE + 2), chosen ? rgb(0xffcc33) : mix(rgb(0x18204a), rgb(0x9098c8), face.mStrength / 2));
				mCanvas.fill(Recti(face.mX, face.mY, FACE_SIZE, FACE_SIZE), rgb(0x283468));
				mCanvas.drawPicture(mFaces[face.mWho], FACE_SIZE, face.mX, face.mY, face.mStrength);
				if (face.mIsGuess)
					mCanvas.drawText(global::mOxyfontTiny, Recti(face.mX + FACE_SIZE - 6, face.mY - 2, 8, 9), "?", 5, rgb(0xffffff));
				for (int k = 0; k < 4 && face.mArrow != 0; ++k)
				{
					// That's where they went
					if (face.mArrow == 2)
						mCanvas.fill(Recti(face.mX + 8 - k, face.mY - 5 + k, k * 2 + 1, 1), rgb(0xffffff));
					else
						mCanvas.fill(Recti((face.mArrow > 0) ? (face.mX + FACE_SIZE + 3 - k) : (face.mX - 4 + k), face.mY + 8 - k, 1, k * 2 + 1), rgb(0xffffff));
				}
			}
			if (nullptr != reported)
			{
				mCanvas.drawDisc((float)markX, (float)markY, blink ? 12.0f : 10.0f, rgb(0xff3020));
				mCanvas.drawDisc((float)markX, (float)markY, blink ? 10.0f : 8.5f, rgb(0xffffff));
				mCanvas.drawDisc((float)markX, (float)markY, 7.5f, rgb(0x681828));
				drawReporter(markX - ICON_SIZE / 2, markY - ICON_SIZE / 2);
			}
			if (isMeeting)
				return;

			// Where the cameras are, and what the player's looking at
			if (mGame->isHunt())
				drawCalls();
			for (int k = 0; k < NUM_CAMS && !mGame->isHunt(); ++k)
			{
				const Recti rect = getRoomRect(getLookout().mCams[k]);
				const int x = rect.x + rect.width / 2;
				const bool isShown = (player.mWatch == 1 && player.mCam == k);
				if (isShown)
				{
					mCanvas.fill(Recti(rect.x, rect.y, rect.width, 1), rgb(0xffcc33));
					mCanvas.fill(Recti(rect.x, rect.y + rect.height - 1, rect.width, 1), rgb(0xffcc33));
					mCanvas.fill(Recti(rect.x, rect.y, 1, rect.height), rgb(0xffcc33));
					mCanvas.fill(Recti(rect.x + rect.width - 1, rect.y, 1, rect.height), rgb(0xffcc33));
				}
				mCanvas.fill(Recti(x - 4, rect.y + 2, 7, 4), isShown ? rgb(0xffcc33) : rgb(0x8890b8));
				mCanvas.fill(Recti(x + 3, rect.y + 3, 2, 2), isShown ? rgb(0xffffff) : rgb(0x50d8ff));
			}
			if (player.mWatch == 2)
			{
				const int x = toMapX(player.mLookX);
				const int y = toMapY(player.mLookX, player.mLookY);
				for (int k = 0; k < 2; ++k)
				{
					mCanvas.fill(Recti(x - 9, y - 7 + k * 14, 19, 1), rgb(0xffcc33));
					mCanvas.fill(Recti(x - 9 + k * 18, y - 7, 1, 15), rgb(0xffcc33));
				}
			}

			if (!mGame->isHunt())
				drawVents();
			if (mGame->getNoise().mTicks > 0)
			{
				// Somebody's very loud over there
				const Game::Noise& noise = mGame->getNoise();
				const float x = (float)toMapX(noise.mX);
				const float y = (float)(getRoomRect(getRoomAt(noise.mX, (float)getFloor(noise.mDeck))).y + getDeckHeight() - 12);
				mCanvas.drawDisc(x, y, blink ? 9.0f : 6.0f, rgb(0xff3020));
				mCanvas.drawDisc(x, y, 3.0f, rgb(0xffffff));
			}
			if (player.mIsSpy)
			{
				for (const Job& trick : mGame->getTricks())
				{
					if (trick.mDone)
						continue;
					const Station& station = getMap().mStations[trick.mStation];
					const int x = toMapX((float)station.mX);
					const int y = toMapY((float)station.mX, (float)getStationY(station)) - 6;
					mCanvas.drawDisc((float)x, (float)y, 5.0f, rgb(0x080a1c));
					for (int k = -3; k <= 3; ++k)
					{
						mCanvas.fill(Recti(x + k - 1, y + k, 3, 1), blink ? rgb(0xffffff) : rgb(0xff5548));
						mCanvas.fill(Recti(x - k - 1, y + k, 3, 1), blink ? rgb(0xffffff) : rgb(0xff5548));
					}
				}
			}
			for (const Job& job : player.mJobs)
			{
				if (job.mDone)
					continue;
				const Station& station = getMap().mStations[job.mStation];
				const float x = (float)toMapX((float)station.mX);
				const float y = (float)(toMapY((float)station.mX, (float)getStationY(station)) - 6);
				mCanvas.drawDisc(x, y, 4.5f, rgb(0x080a1c));
				mCanvas.drawDisc(x, y, 3.2f, (blink && !player.mIsSpy) ? rgb(0xffffff) : rgb(0xffcc33));
			}
			const float x = (float)toMapX(player.mX);
			const float y = std::max((float)toMapY(player.mX, player.mY) - 7.0f, 38.0f);
			mCanvas.drawDisc(x, y, 6.0f, rgb(0x000000));
			mCanvas.drawDisc(x, y, 4.6f, player.mIsOut ? rgb(0xc8d8ff) : (player.mIsSpy || player.mSeeks) ? rgb(0xff5548) : rgb(0x60ff78));
		}

		void Board::drawSabotages()
		{
			static const char* const PICTURES[4][12] =
			{
				{ ".....##.....", "....##......", "...##.......", "..######....", "....###.....", "...##.......", "..##........", ".#..........", "............", "............", "............", "............" },
				{ ".....#......", "....##......", "....###.....", "...####.#...", "..#####.##..", "..########..", ".###..####..", ".##....###..", ".##....##...", "..##..##....", "...####.....", "............" },
				{ "#....##....#", "#.#..##..#.#", "#.#..##..#.#", "#....##....#", ".....##.....", ".....##.....", "....####....", "....#..#....", "...##..##...", "...#....#...", "..########..", "............" },
				{ "############", "#....##....#", "#....##....#", "#....##....#", "#....##....#", "#...####...#", "#...####...#", "#....##....#", "#....##....#", "#....##....#", "#....##....#", "############" }
			};
			const std::string names[4] = { "LIGHTS OUT", "OVERHEAT", "CUT RADIO", "SHUT DOORS" };
			static const uint32 COLORS[4] = { 0xffcc33, 0xff5030, 0x50b0ff, 0xc0c8e8 };
			for (int k = 0; k < 4; ++k)
			{
				const Recti rect = getSabotageRect(k);
				const bool isReady = canSabotage((Sabotage)(k + 1));
				mCanvas.drawPanel(rect, isReady ? rgb(COLORS[k]) : rgb(0x303858), isReady ? 90 : 0);
				for (int y = 0; y < 12; ++y)
				{
					for (int x = 0; x < 12; ++x)
					{
						if (PICTURES[k][y][x] == '#')
							mCanvas.fill(Recti(rect.x + 26 + x * 2, rect.y + 7 + y * 2, 2, 2), isReady ? rgb(COLORS[k]) : rgb(0x505878));
					}
				}
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 36, rect.width, 9), names[k], 5, isReady ? rgb(0xffffff) : rgb(0x707898));
				const int pause = ((k == 3) ? mGame->getDoorPause() : mGame->getSabotagePause()) / TICKS;
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 47, rect.width, 9), isReady ? ((k == 0) ? std::string("or L") : (k == 1) ? std::string("or R") : (k == 3) ? std::string("one room") : std::string("no map, no jobs")) : (pause > 0) ? (std::to_string(pause) + " s") : std::string("later"), 5, isReady ? rgb(0xffe0a0) : rgb(0x606888));
			}
		}

		void Board::drawVitals()
		{
			// Everybody's heartbeat. It doesn't tell where they are
			static const int BEAT[20] = { 0, 0, 0, 0, 0, -1, 0, 1, -4, -6, 3, 5, 0, 0, -2, -1, 0, 0, 0, 0 };
			const int count = mGame->getNumPlayers();
			const int columns = (count > 10) ? 4 : 3;
			const int rows = (count + columns - 1) / columns;
			const int width = 312 / columns;
			const int height = std::min(206 / rows, 50);
			for (int k = 0; k < count; ++k)
			{
				const Player& player = mGame->getPlayer(k);
				const Recti rect(4 + k % columns * width, 31 + k / columns * height, width - 2, height - 2);
				const bool isGone = (player.mIsOut && !player.mWasThrown);
				const bool isNew = isGone && mGame->getTick() - player.mOutTick < 20 * TICKS;
				mCanvas.drawPanel(rect, player.mWasThrown ? rgb(0x303858) : isGone ? rgb(0xff4038) : rgb(0x40c060), player.mWasThrown ? 0 : (isNew && ((mTicks / 24) & 1)) ? 130 : isGone ? 60 : 30, 4);
				mCanvas.drawPicture(mFaces[k], FACE_SIZE, rect.x + 4, rect.y + 4, player.mIsOut ? 90 : 256);
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 23, rect.y + 2, rect.width - 24, 9), shorten(global::mOxyfontTiny, mNames[k], rect.width - 25), 4, player.mIsOut ? rgb(0x9098b0) : rgb(0xffffff));
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 23, rect.y + 11, rect.width - 24, 9), player.mWasThrown ? "THROWN OUT" : isGone ? "GONE" : "OK", 4, player.mWasThrown ? rgb(0x707898) : isGone ? rgb(0xff8078) : rgb(0x60ff78));
				const int middle = rect.y + 20 + (rect.height - 22) / 2;
				for (int x = 0; x < rect.width - 8; ++x)
				{
					const int phase = (int)(mTicks / 6 * 4 + k * 31 - x) % 40;
					const int beat = (player.mIsOut || phase < 0 || phase >= 20 || rect.height < 34) ? 0 : BEAT[19 - phase];
					mCanvas.fill(Recti(rect.x + 4 + x, middle + beat, 1, 2), player.mWasThrown ? rgb(0x404868) : isGone ? rgb(0xff4038) : rgb(0x50fc70));
				}
			}
		}

		void Board::drawNoSignal()
		{
			// Nothing but noise
			uint32 seed = mTicks / 6 * 2654435761u + 1;
			for (int y = 32; y < 236; y += 6)
			{
				for (int x = 6; x < 314; x += 7)
				{
					seed = seed * 1664525u + 1013904223u;
					const uint32 light = (seed >> 24) / 3;
					mCanvas.fill(Recti(x, y, 7, 6), rgb((light << 16) | (light << 8) | std::min<uint32>(light + 24, 255)));
				}
			}
			const Recti box(50, 96, 220, 66);
			mCanvas.drawPanel(box, ((mTicks / 24) & 1) ? rgb(0xff5548) : rgb(0x903030), 40);
			mCanvas.drawLabel(Recti(50, 102, 220, 22), "NO SIGNAL", rgb(0xffffff));
			mCanvas.drawText(global::mOxyfontSmall, Recti(50, 124, 220, 12), "No map, no jobs, no skills", 5, rgb(0xd8e0ff));
			mCanvas.drawText(global::mOxyfontSmall, Recti(50, 140, 220, 12), "Fix the radio " + getPlaceText(getRepairRoom(Sabotage::COMMS), true) + "!", 5, rgb(0xffcc33));
		}

		void Board::drawHunt()
		{
			// Who's still hidden, and who's after them
			for (int side = 0, y = 172; side < 2; ++side)
			{
				std::vector<int> group;
				for (int k = 0; k < mGame->getNumPlayers(); ++k)
				{
					if (mGame->getPlayer(k).mSeeks == (side == 1))
						group.push_back(k);
				}
				mCanvas.drawText(global::mOxyfontTiny, Recti(6, y, 100, 9), side ? "THEY SEEK" : "STILL HIDDEN", 4, side ? rgb(0xff9088) : rgb(0x60ff78));
				const int width = std::min(308 / std::max((int)group.size(), 1), 30);
				for (size_t k = 0; k < group.size(); ++k)
				{
					const int x = 6 + (int)k * width;
					mCanvas.fill(Recti(x, y + 11, std::min(width - 1, FACE_SIZE + 2), FACE_SIZE + 2), (group[k] == mMe) ? rgb(0xffcc33) : side ? rgb(0x802028) : rgb(0x206838));
					mCanvas.drawPicture(mFaces[group[k]], FACE_SIZE, x + 1, y + 12, 256);
				}
				y += 33;
			}
		}

		void Board::drawCalls()
		{
			// They've made a noise: rings around the place, and only roughly there
			for (const Call& call : mGame->getCalls())
			{
				const int age = (int)(mGame->getTick() - call.mTick);
				const float x = (float)toMapX(call.mX);
				const float y = (float)(getRoomRect(getRoomAt(call.mX, (float)getFloor(call.mDeck, call.mX))).y + getDeckHeight() - 14);
				const uint32 color = (call.mWho == mMe) ? rgb(0x60ff78) : rgb(0xffcc33);
				for (int ring = 0; ring < 2; ++ring)
				{
					const float radius = 3.0f + (float)((age / 4 + ring * 6) % 12);
					for (int k = 0; k < 24; ++k)
						mCanvas.fill(Recti(roundToInt(x + std::cos((float)k * 0.2618f) * radius), roundToInt(y + std::sin((float)k * 0.2618f) * radius * 0.8f), 2, 2), color);
				}
				mCanvas.drawDisc(x, y, 2.6f, rgb(0xffffff));
			}
		}

		void Board::drawJobs()
		{
			if (mGame->isHunt())
			{
				drawHunt();
				return;
			}
			const Player& player = mGame->getPlayer(mMe);
			int row = 0;
			if (player.mIsSpy)
			{
				// The secret ones, for all spies together. The alibis are only on the map
				for (const Job& trick : mGame->getTricks())
				{
					const Station& station = getMap().mStations[trick.mStation];
					const Recti line(14 + (row & 1) * 150, 175 + row / 2 * 19, 146, 18);
					mCanvas.fill(Recti(line.x, line.y + 1, 7, 7), rgb(0xb04848));
					mCanvas.fill(Recti(line.x + 1, line.y + 2, 5, 5), trick.mDone ? rgb(0xff5548) : rgb(0x080a1c));
					mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y, 134, 9), (station.mWork == Work::LOAD) ? "Send a virus" : station.mName, 4, trick.mDone ? rgb(0x906060) : rgb(0xffc0b8));
					mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y + 9, 134, 9), getRoomName(station.mRoom), 4, rgb(0x9098c0));
					++row;
				}
				return;
			}
			const int step = (player.mJobs.size() > 5) ? 11 : 13;
			const bool isLong = (player.mJobs.size() > 6);		// Side by side then
			for (const Job& job : player.mJobs)
			{
				const Station& station = getMap().mStations[job.mStation];
				if (isLong)
				{
					const Recti line(14 + (row & 1) * 150, 174 + row / 2 * 16, 146, 16);
					mCanvas.fill(Recti(line.x, line.y + 1, 7, 7), rgb(0x6070b0));
					mCanvas.fill(Recti(line.x + 1, line.y + 2, 5, 5), job.mDone ? rgb(0x60ff78) : rgb(0x080a1c));
					mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y, 134, 9), job.getName(), 4, job.mDone ? rgb(0x509060) : rgb(0xffffff));
					mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y + 7, 134, 9), getRoomName(station.mRoom), 4, job.mDone ? rgb(0x486858) : rgb(0x9098c0));
					++row;
					continue;
				}
				const std::string text = job.getName() + "  -  " + getRoomName(station.mRoom);
				mCanvas.drawText(global::mOxyfontSmall, Recti(26, 173 + row * step, 280, 12), text, 4, job.mDone ? rgb(0x509060) : rgb(0xd8e0ff));
				mCanvas.fill(Recti(12, 176 + row * step, 7, 7), rgb(0x6070b0));
				mCanvas.fill(Recti(13, 177 + row * step, 5, 5), job.mDone ? rgb(0x60ff78) : rgb(0x080a1c));
				++row;
			}
		}

		void Board::drawNotes()
		{
			const uint32 now = mGame->getMeetingTick();
			for (size_t k = 0; k < mNoteOrder.size(); ++k)
			{
				const int who = mNoteOrder[k];
				const Recti rect = getNoteRect((int)k);
				const bool chosen = (mWho == who);
				mCanvas.fill(rect, chosen ? rgb(0x907820) : rgb(0x141a3c));
				mCanvas.drawPicture(mFaces[who], FACE_SIZE, rect.x, rect.y, 256);
				const std::vector<Note>& notes = mGame->getNotes(mMe, who);
				const Note* note = notes.empty() ? nullptr : &notes.back();
				const uint32 ago = (nullptr == note) ? 0 : (now - std::min<uint32>(note->mTick, now));
				const bool isKnown = (nullptr != note && ago <= REMEMBERED);
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 19, rect.y - 1, 90, 9), mNames[who], 4, chosen ? rgb(0xffffff) : rgb(0xffd860));
				// And what they say themselves: green if it fits, red if not
				const int claim = mGame->getClaim(who);
				const int half = (claim >= 0) ? ((rect.width - 21) / 2) : (rect.width - 21);
				if (claim >= 0)
				{
					const bool isRight = mGame->hasSeenThere(mMe, who, claim);
					const uint32 color = isRight ? rgb(0x60ff78) : (mGame->getContradiction(mMe, who) >= 0) ? rgb(0xff6058) : rgb(0xffffff);
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 21 + half, rect.y + 6, half - 2, 9), shorten(global::mOxyfontTiny, std::string("\"") + getRoomName(claim) + "\"", half - 2), 6, color);
				}
				if (!isKnown)
				{
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 19, rect.y + 6, half, 9), "not seen", 4, rgb(0x7078a0));
					continue;
				}
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 60, rect.y - 1, rect.width - 62, 9), (ago < 2 * TICKS) ? std::string(isPacked() ? "now" : "just now") : (std::to_string(ago / TICKS) + (isPacked() ? " s" : " s ago")), 6, rgb(0x98a8e0));
				std::string text = getRoomName(note->mRoom);
				if (note->mHeading >= 0 && note->mHeading != note->mRoom)
					text += std::string(" > ") + getRoomName(note->mHeading);
				else if (note->mWorked)
					text += ", at work";
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 19, rect.y + 6, half, 9), shorten(global::mOxyfontTiny, text, half), 4, rgb(0xd8e0ff));
			}
		}

		void Board::drawSelection()
		{
			for (int k = 0; k < (int)mCells.size(); ++k)
			{
				const Cell& cell = mCells[k];
				const Recti rect = getCellRect(k);
				const bool isChosen = (mWho == k);
				mCanvas.drawPanel(rect, isChosen ? rgb(0xffcc33) : cell.mIsTaken ? rgb(0xa04040) : rgb(0x6080ff), isChosen ? 170 : cell.mIsTaken ? 0 : 30, 5);
				if (cell.mIsSurprise)
					mCanvas.drawLabel(rect, "?", rgb(0xffcc33));
				else if (cell.mHasFigure)
					mCanvas.drawPicture(cell.mFigure, FIGURE_SIZE, rect.x + 6, rect.y + 1, cell.mIsTaken ? 80 : 256);
			}
			const Recti back(4, SELECT_BUTTONS_Y, 100, 35);
			mCanvas.drawPanel(back, rgb(0x6080ff), 50);
			mCanvas.drawLabel(back, "BACK", rgb(0xffffff));
			const Recti mix(108, SELECT_BUTTONS_Y, 208, 35);
			mCanvas.drawPanel(mix, rgb(0x60ff78), 120);
			mCanvas.drawLabel(mix, mMixText.c_str(), rgb(0xffffff));
		}

		void Board::drawRap()
		{
			// Nobody gets a word in as long as he has the microphone, but there's one thing they can do
			mCanvas.drawText(global::mOxyfontSmall, Recti(0, 32, 320, 12), "He's got the mic! Nobody can talk until he's done.", 5, rgb(0xd8e0ff));
			mCanvas.drawText(global::mOxyfontSmall, Recti(0, 45, 320, 12), mSentence, 5, rgb(0xff9ac8));
			const bool canBoo = (mBoosNeeded > 0);
			const Recti button(50, 66, 220, 118);
			mCanvas.drawPanel(button, !canBoo ? rgb(0x404868) : mHasBooed ? rgb(0xffcc33) : rgb(0xff4038), !canBoo ? 40 : mHasBooed ? 150 : 200, 14);
			// A tomato, three times as big as the ones that fly
			const Vec2i size = props::getSize(props::TOMATO);
			Bitmap tomato;
			tomato.create(size.x, size.y, 0);
			props::paint(tomato, props::getOrigin(props::TOMATO).x, props::getOrigin(props::TOMATO).y, props::TOMATO);
			for (int y = 0; y < size.y; ++y)
			{
				for (int x = 0; x < size.x; ++x)
				{
					if (tomato.getPixel(x, y) != 0)
						mCanvas.fill(Recti(160 - size.x * 3 / 2 + x * 3, 74 + y * 3, 3, 3), tomato.getPixel(x, y));
				}
			}
			mCanvas.drawLabel(Recti(50, 118, 220, 30), mHasBooed ? "BOOOOOO!" : "A: BOOOO!", rgb(0xffffff));
			mCanvas.drawText(global::mOxyfontSmall, Recti(50, 150, 220, 12), (!canBoo || mHasBooed) ? std::string("Tap for tomatoes") : (std::to_string(mTomatoesLeft) + ((mTomatoesLeft == 1) ? " more tomato" : " more tomatoes")), 5, rgb(0xffe8e0));
			mCanvas.drawText(global::mOxyfontSmall, Recti(0, 194, 320, 12), !canBoo ? std::string("The flickies can only throw things") : (mBoosNeeded == 1) ? std::string("Enough tomatoes, and he's off the stage") : ("If all " + std::to_string(mBoosNeeded) + " of you BOO, he's off the stage:  " + std::to_string(mBoos) + " / " + std::to_string(mBoosNeeded)), 5, rgb(0xffcc33));
			mCanvas.drawText(global::mOxyfontTiny, Recti(0, 212, 320, 10), "The clock stands still. You won't miss anything!", 5, rgb(0x8090c8));
		}

		void Board::drawVerdict()
		{
			mCanvas.drawText(global::mOxyfontSmall, Recti(0, 34, 320, 12), mSentence, 5, rgb(0xd8e0ff));
			for (int side = 0; side < 2; ++side)
			{
				const bool isBoo = (side == 1);
				const bool isChosen = isBoo ? mHasBooed : mHasCheered;
				const bool isOther = isBoo ? mHasCheered : mHasBooed;
				const Recti button(6 + side * 156, 56, 152, 132);
				mCanvas.drawPanel(button, isOther ? rgb(0x404868) : isBoo ? rgb(0xff4038) : rgb(0x40d860), isOther ? 30 : isChosen ? 220 : 130, 14);
				// A thumb, up or down
				static const char* const THUMB[14] = { ".....##.......", "....###.......", "....###.......", "...####.......", "..#####.......", ".############.", "##############", "##############", "#############.", "##############", "#############.", "############..", ".##########...", "..............", };
				for (int row = 0; row < 14; ++row)
				{
					for (int col = 0; col < 14; ++col)
					{
						if (THUMB[row][col] == '#')
							mCanvas.fill(Recti(button.x + 48 + col * 4, button.y + (isBoo ? (70 - row * 4) : (14 + row * 4)), 4, 4), isOther ? rgb(0x505878) : isBoo ? rgb(0xffd0c8) : rgb(0xd8ffe0));
					}
				}
				mCanvas.drawLabel(Recti(button.x, button.y + 84, button.width, 30), isBoo ? "A: BOOOO!" : "X: CHEER!", isOther ? rgb(0x606888) : rgb(0xffffff));
			}
			const bool hasVoted = mHasBooed || mHasCheered;
			mCanvas.drawText(global::mOxyfontSmall, Recti(0, 200, 320, 12), !hasVoted ? "Be honest. Or be nice." : mHasCheered ? "Wawario wipes away a tear. Yours or his?" : "Wawario writes down your name...", 5, rgb(0xffcc33));
		}

		void Board::drawTracks()
		{
			for (int k = 0; k < (int)mLines.size(); ++k)
			{
				const Recti rect = getTrackRect(k);
				const bool isHeard = !mLines[k].empty();
				const bool isPlaying = (mWho == k);
				mCanvas.drawPanel(rect, isPlaying ? rgb(0xffcc33) : isHeard ? rgb(0xa040d8) : rgb(0x303858), isPlaying ? 190 : isHeard ? 80 : 0, 4);
				const std::string text = std::to_string(k + 1) + ". " + (isHeard ? mLines[k] : std::string("???"));
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 5, rect.y, rect.width - 8, rect.height), shorten(global::mOxyfontTiny, text, rect.width - 10), 4, isHeard ? rgb(0xffffff) : rgb(0x586090));
			}
			mCanvas.drawText(global::mOxyfontTiny, Recti(0, 222, 320, 12), "B: Back      He has to rap one in a meeting before it's on here", 5, rgb(0x8090c8));
		}

		void Board::drawEmotes()
		{
			static const uint32 COLORS[NUM_EMOTES] = { 0xffcc33, 0x48d8fc, 0xd880ff, 0xff5548, 0xff70a8, 0xffe8a0, 0xb0b8d8, 0x6080ff };
			for (int k = 0; k < NUM_EMOTES; ++k)
			{
				const Recti rect = getEmoteRect(k);
				mCanvas.drawPanel(rect, rgb(COLORS[k]), 60);
				const int left = rect.x + (rect.width - emotes::SIZE * 3) / 2;
				const int top = rect.y + (rect.height - emotes::SIZE * 3) / 2;
				for (int i = 0; i < emotes::SIZE * emotes::SIZE; ++i)
				{
					const uint32 color = emotes::getPixel(k, i % emotes::SIZE, i / emotes::SIZE);
					if (color != (uint32)-1)
						mCanvas.fill(Recti(left + i % emotes::SIZE * 3, top + i / emotes::SIZE * 3, 3, 3), rgb(color));
				}
			}
		}

		void Board::drawVote()
		{
			// Everybody who's still there, big enough for a thumb, and what's known about them
			const uint32 now = mGame->getMeetingTick();
			const bool canVote = !mHasVoted && !mGame->getPlayer(mMe).mIsOut;
			for (int k = 0; k < mGame->getNumPlayers(); ++k)
			{
				const Player& player = mGame->getPlayer(k);
				const Recti rect = getVoteRect(k);
				const bool isOut = player.mIsOut;
				const bool isChosen = (mWho == k);
				const bool isMe = (k == mMe);
				mCanvas.drawPanel(rect, isOut ? rgb(0x303858) : isChosen ? rgb(0xffcc33) : isMe ? rgb(0x4a6058) : rgb(0x6080ff), isOut ? 0 : isChosen ? 190 : (isMe || !canVote) ? 10 : 50, 5);
				const bool isFlat = (rect.height < 30);
				const int up = isPacked() ? 2 : 0;
				if (mChoosesSwap && mSwapWho == k)
					mCanvas.fill(Recti(rect.x + 2, rect.y + 1, rect.width - 4, rect.height - 2), rgb(0x703890));
				mCanvas.drawPicture(mFaces[k], FACE_SIZE, rect.x + 6, rect.y + (isFlat ? 2 : 7) - up, isOut ? 60 : 256);
				mCanvas.drawText(isFlat ? global::mOxyfontTiny : global::mOxyfontSmall, Recti(rect.x + 27, rect.y + (isFlat ? 1 : 4) - up, 100, isFlat ? 9 : 12), mNames[k], 4, isOut ? rgb(0x586080) : rgb(0xffffff));
				if (k == mGame->getCaller())
					drawReporter(rect.x + 31 + (isFlat ? global::mOxyfontTiny : global::mOxyfontSmall).getWidth(mNames[k]), rect.y + (isFlat ? 1 : 5));
				std::string text;
				if (isOut)
					text = "locked up";
				else if (isMe)
					text = "that's you";
				else
				{
					const std::vector<Note>& notes = mGame->getNotes(mMe, k);
					const uint32 ago = notes.empty() ? 0xffffff : (now - std::min<uint32>(notes.back().mTick, now));
					text = (notes.empty() || ago > REMEMBERED) ? std::string("not seen") : (std::string(getRoomName(notes.back().mRoom)) + ", " + std::to_string(ago / TICKS) + " s ago");
				}
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 27, rect.y + (isFlat ? 10 : 17) - up - up / 2, 126, 9), shorten(global::mOxyfontTiny, text, 124), 4, isOut ? rgb(0x804848) : isChosen ? rgb(0xffffff) : rgb(0x98a8e0));
				if (!isOut && mGame->getVote(k) != Game::NO_VOTE)
				{
					// Has voted. For whom, that's only shown at the end
					for (int i = 0; i < 9; ++i)
						mCanvas.fill(Recti(rect.x + rect.width - 17 + i, rect.y + (isFlat ? 4 : 7) + ((i < 3) ? i : (6 - i)) + 2, 1, 3), rgb(0x60ff78));
				}
			}
			const bool hasWawario = (mWawario != 0);
			const bool isWawario = (mWawario == 2);
			const bool isNobody = (mWho < 0 && !isWawario);
			const Recti skip(4, VOTE_BUTTONS_Y, hasWawario ? 74 : 118, 35);
			const Recti vote(hasWawario ? 170 : 126, VOTE_BUTTONS_Y, hasWawario ? 146 : 190, 35);
			if (!canVote)
			{
				mCanvas.drawPanel(Recti(4, VOTE_BUTTONS_Y, 312, 35), rgb(0x6080ff), 20);
				mCanvas.drawText(global::mOxyfontRegular, Recti(4, VOTE_BUTTONS_Y, 312, 35), mGame->getPlayer(mMe).mIsOut ? std::string("Flickies can't vote") : isWawario ? std::string("You're for WAWARIO. Now the others...") : (mWho >= 0) ? ("You're for " + mNames[mWho] + ". Now the others...") : std::string("You'd rather wait. Now the others..."), 5, rgb(0xd8e0ff));
				return;
			}
			mCanvas.drawPanel(skip, isNobody ? rgb(0xffcc33) : rgb(0x6080ff), isNobody ? 190 : 50);
			mCanvas.drawLabel(skip, "NOBODY", rgb(0xffffff));
			if (hasWawario)
			{
				const Recti rect(82, VOTE_BUTTONS_Y, 84, 35);
				mCanvas.drawPanel(rect, isWawario ? rgb(0xffcc33) : rgb(0xa040d8), isWawario ? 190 : 80);
				mCanvas.drawLabel(rect, "WAWARIO", rgb(0xffe040));
			}
			mCanvas.drawPanel(vote, isNobody ? rgb(0x60ff78) : rgb(0xff5548), 130);
			mCanvas.drawLabel(vote, isNobody ? std::string(hasWawario ? "SKIP!" : "SKIP THE VOTE!") : isWawario ? std::string("KICK HIM OUT!") : (hasWawario && mNames[mWho].length() > 5) ? std::string("THROW OUT!") : ("THROW OUT " + mNames[mWho] + "!"), rgb(0xffffff));
		}

		std::vector<int> Board::getChoices() const
		{
			// Whom or which place the sentence is about
			std::vector<int> choices;
			if (nullptr == mGame)
				return choices;
			if (mWho >= 0)
			{
				for (int k = 0; k < mGame->getNumPlayers(); ++k)
				{
					if (k != mMe && !mGame->getPlayer(k).mIsOut)
						choices.push_back(k);
				}
			}
			else
			{
				for (int room = 0; room < getMap().getNumRooms(); ++room)
				{
					if (getMap().hasRoom(room))
						choices.push_back(room);
				}
			}
			return choices;
		}

		int Board::getChoiceColumns(int count) const
		{
			return (mWho >= 0) ? ((count > 12) ? 4 : 3) : 2;
		}

		Recti Board::getChoiceRect(int index, int count) const
		{
			const int columns = getChoiceColumns(count);
			const int rows = std::max((count + columns - 1) / columns, 1);
			const int width = 243 / columns;
			const int height = std::min(178 / rows, (mWho >= 0) ? 44 : 29);
			return Recti(74 + index % columns * width, 32 + index / columns * height, width - 1, height - 1);
		}

		void Board::drawTalk()
		{
			for (size_t k = 0; k < mTabs.size(); ++k)
			{
				const int height = getTabHeight();
				const Recti rect(4, 32 + (int)k * height, 66, height - 1);
				const bool isOpen = ((int)k == mTab);
				const bool isAnswer = (k == 0);
				const uint32 color = isAnswer ? rgb(0xff5548) : (k >= 8) ? rgb(0xc060ff) : rgb(0x6080ff);		// The last one is Wawario's
				mCanvas.drawPanel(rect, mTabs[k].empty() ? rgb(0x303858) : color, isOpen ? 200 : mTabs[k].empty() ? 0 : 50, 5);
				mCanvas.drawText(global::mOxyfontTiny, rect, mTabs[k].empty() ? std::string("ANSWER") : mTabs[k], 5, mTabs[k].empty() ? rgb(0x404868) : rgb(0xffffff));
				if (((mHotTabs >> k) & 1) != 0 && !mTabs[k].empty())
				{
					// There's something in it that fits right now
					static const char* const STAR[9] = { "....#....", "....#....", "...###...", "#########", ".#######.", "..#####..", "..#####..", ".##...##.", ".#.....#." };
					for (int row = -1; row <= 9; ++row)
					{
						for (int column = -1; column <= 9; ++column)
						{
							const auto isSet = [&](int x, int y)  { return x >= 0 && y >= 0 && x < 9 && y < 9 && STAR[y][x] == '#'; };
							const bool isInside = isSet(column, row);
							if (isInside || isSet(column - 1, row) || isSet(column + 1, row) || isSet(column, row - 1) || isSet(column, row + 1))
								mCanvas.fill(Recti(rect.x + rect.width - 8 + column, rect.y - 2 + row, 1, 1), !isInside ? rgb(0x3c2400) : (row < 4) ? rgb(0xffec80) : rgb(0xffbc20));
						}
					}
				}
			}
			const int pages = getNumPages();
			const size_t first = (pages == 1) ? 0 : (size_t)(mPhrase / 8 * 8);
			const bool isChoosing = (mWho >= 0 || mPlace >= 0);
			if (pages > 1 && !isChoosing)
			{
				const Recti rect(74, 32 + 8 * 19, 242, 18);
				mCanvas.fill(rect, rgb(0x4a3c10));
				mCanvas.drawText(global::mOxyfontSmall, rect, "MORE   (" + std::to_string(mPhrase / 8 + 1) + " / " + std::to_string(pages) + ")", 5, rgb(0xffcc33));
			}
			for (size_t k = 0; k < mQuick.size(); ++k)
			{
				// For everybody, always there
				const Recti rect(4 + (int)k * 78, 212, 76, 25);
				mCanvas.drawPanel(rect, rgb(0xffcc33), 60, 5);
				mCanvas.drawText(global::mOxyfontTiny, rect, mQuick[k], 5, rgb(0xffffff));
			}
			if (isChoosing)
			{
				const std::vector<int> choices = getChoices();
				for (size_t k = 0; k < choices.size(); ++k)
				{
					const Recti rect = getChoiceRect((int)k, (int)choices.size());
					const int index = choices[k];
					const bool isChosen = (index == ((mWho >= 0) ? mWho : mPlace));
					mCanvas.drawPanel(rect, isChosen ? rgb(0xffcc33) : rgb(0x6080ff), isChosen ? 190 : 50, 4);
					if (mWho >= 0)
					{
						const bool isFlat = (rect.height < 30);
						mCanvas.drawPicture(mFaces[index], FACE_SIZE, isFlat ? (rect.x + 3) : (rect.x + (rect.width - FACE_SIZE) / 2), rect.y + (isFlat ? (rect.height - FACE_SIZE) / 2 : (rect.height - 26) / 2), 256);
						const std::string name = shorten(global::mOxyfontTiny, mNames[index], isFlat ? (rect.width - 23) : (rect.width - 4));
						mCanvas.drawText(global::mOxyfontTiny, isFlat ? Recti(rect.x + 21, rect.y, rect.width - 22, rect.height - 1) : Recti(rect.x, rect.y + (rect.height - 26) / 2 + 17, rect.width, 9), name, isFlat ? 4 : 5, rgb(0xffffff));
					}
					else
						mCanvas.drawText((rect.height < 20) ? global::mOxyfontTiny : global::mOxyfontSmall, Recti(rect.x, rect.y, rect.width, rect.height - 1), getRoomName(index), 5, rgb(0xffffff));
					if (mWho < 0 && index < (int)mRoomMarks.size() && mRoomMarks[index] >= 0)
						drawMark(rect.x + rect.width - 10, rect.y + 2, mRoomMarks[index]);
				}
				return;
			}
			for (size_t k = first; k < mPhrases.size() && (pages == 1 || k < first + 8); ++k)
			{
				const Recti rect(74, 32 + (int)(k - first) * 19, 242, 18);
				const bool isChosen = ((int)k == mPhrase);
				mCanvas.fill(rect, isChosen ? rgb(0x3c64dc) : rgb(0x1c2654));
				mCanvas.fill(Recti(rect.x, rect.y + 17, rect.width, 1), rgb(0x080a1c));
				if (isChosen)
					mCanvas.fill(Recti(rect.x, rect.y, 3, 17), rgb(0xffcc33));
				Font& font = global::mOxyfontSmall;
				const bool fits = (font.getWidth(mPhrases[k]) <= 232);
				const uint32 color = rgb(0xffffff);
				Font& tiny = global::mOxyfontTiny;
				if (k < mMarks.size() && mMarks[k] >= 0)
					drawMark(rect.x + rect.width - 12, rect.y + 5, mMarks[k]);
				const size_t split = fits ? std::string::npos : findSplit(tiny, mPhrases[k], 232);
				if (split == std::string::npos)
					mCanvas.drawText(fits ? font : tiny, Recti(rect.x + 6, rect.y, 234, 17), mPhrases[k], 4, color);
				else
				{
					mCanvas.drawText(tiny, Recti(rect.x + 6, rect.y + 1, 234, 9), mPhrases[k].substr(0, split), 4, color);
					mCanvas.drawText(tiny, Recti(rect.x + 6, rect.y + 9, 234, 9), shorten(tiny, mPhrases[k].substr(split + 1), 234), 4, color);
				}
			}
		}
	}
}

#endif
