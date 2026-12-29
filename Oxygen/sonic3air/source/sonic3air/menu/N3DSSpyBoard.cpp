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
			const int VOTE_BUTTONS_Y = 201;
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
			if (touch.mDown && mMode != Mode::JOB)
				choose(touch.mX, touch.mY);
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
			if (mMode == Mode::JOB)
				add(mTicks / 2);
			else if (mMode == Mode::TEXT)
			{
				for (const std::string& line : mLines)
					addText(line);
			}
			else if (mMode == Mode::TALK)
			{
				add(mIsReady);
				add(mTab);
				add(mPhrase);
				for (const std::string& text : mTabs)
					addText(text);
				for (const std::string& text : mPhrases)
					addText(text);
				for (const std::string& text : mQuick)
					addText(text);
			}
			else if (mMode == Mode::VOTE)
			{
				add(mWho);
				add(mHasVoted);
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
				add(player.getJobsDone());
				add(mGame->getTricksDone());
				add((int64)mGame->getSabotage());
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
			return Recti(4 + room % getMap().mPerDeck * width, 31 + room / getMap().mPerDeck * height, width - 1, height - 3);
		}

		int Board::toMapY(float y) const
		{
			const int height = getDeckHeight();
			const int deck = clamp((int)(y / (float)DECK_HEIGHT), 0, getMap().mDecks - 1);
			return 31 + deck * height + roundToInt((y - (float)(deck * DECK_HEIGHT)) * (float)(height - 5) / (float)FLOOR_Y);
		}

		void Board::collectFaces()
		{
			// Those in sight are where they are, and the others where they've been seen last
			mShownFaces.clear();
			mNoteOrder.clear();
			const bool isMeeting = (mMode == Mode::NOTES);
			const uint32 now = isMeeting ? mGame->getMeetingTick() : mGame->getTick();
			int count[NUM_ROOMS] = { 0 };
			bool isShown[MAX_PLAYERS] = { false };
			for (int k = 0; k < mGame->getNumPlayers() && !isMeeting; ++k)
			{
				const Player& player = mGame->getPlayer(k);
				const int look = mGame->getLook(mMe, k);		// Or whoever that seems to be
				if (k == mMe || look == mMe || player.mIsOut || isShown[look])
					continue;
				if (mGame->canSee(mMe, k) || mGame->getPlayer(mMe).mTracks == k)
				{
					Face face;
					face.mWho = look;
					isShown[look] = true;
					face.mX = toMapX(player.mX) / 2 * 2 - FACE_SIZE / 2;
					face.mY = std::max(toMapY(player.mY) / 2 * 2 - FACE_SIZE, 32);		// Not over the title
					mShownFaces.push_back(face);
				}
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

		void Board::choose(int x, int y)
		{
			if (mMode == Mode::VOTE)
			{
				if (mHasVoted || nullptr == mGame || mGame->getPlayer(mMe).mIsOut)
					return;
				if (y >= VOTE_BUTTONS_Y)
				{
					mPick.mKind = (x < 160) ? Pick::SKIP : Pick::VOTE;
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
				if (y >= 211)
				{
					mPick.mIndex = clamp((x - 4) / 78, 0, 3);
					if (mPick.mIndex < (int)mQuick.size())
						mPick.mKind = Pick::QUICK;
				}
				else if (x < 72)
				{
					mPick.mIndex = (y - 32) / 22;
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
				for (int room = 0; room < NUM_ROOMS; ++room)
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
			const Recti title(6, 5, !hasButton ? 308 : (mMode == Mode::TALK) ? 164 : 228, 22);
			mCanvas.drawPanel(title, rgb(0xffcc33), 90);
			const bool isAsking = (mMode == Mode::NOTES && mCanTalk && (mWho >= 0 || mPlace >= 0));
			if (isAsking)
			{
				// The sentence so far
				mCanvas.drawText(global::mOxyfontTiny, Recti(title.x + 5, title.y + 1, title.width - 10, 9), (mWho >= 0) ? "WHO?  TAP A HEAD" : "WHERE?  TAP A ROOM", 5, rgb(0xffcc33));
				mCanvas.drawText(global::mOxyfontTiny, Recti(title.x + 5, title.y + 10, title.width - 10, 9), shorten(global::mOxyfontTiny, mSentence, title.width - 12), 5, rgb(0xffffff));
			}
			else
				mCanvas.drawLabel(title, mTitle, rgb(0xffffff));
			if (hasButton && mMode == Mode::TALK)
			{
				const Recti ready(173, 5, 62, 22);
				mCanvas.drawPanel(ready, mIsReady ? rgb(0x303858) : rgb(0xff5548), mIsReady ? 0 : 110);
				mCanvas.drawLabel(ready, mIsReady ? "READY" : "VOTE!", mIsReady ? rgb(0x60ff78) : rgb(0xffffff));
			}
			if (hasButton)
			{
				mCanvas.drawPanel(Recti(238, 5, 76, 22), rgb(0x60ff78), 120);
				mCanvas.drawLabel(Recti(238, 5, 76, 22), (mMode == Mode::TALK) ? "NOTES" : (mWho >= 0 || mPlace >= 0) ? "BACK" : "TALK", rgb(0xffffff));
			}
			if (mMode == Mode::TEXT || (mMode != Mode::TALK && (nullptr == mGame || mGame->getNumPlayers() == 0)))
			{
				for (size_t k = 0; k < mLines.size(); ++k)
					mCanvas.drawText((mLines.size() > 9) ? global::mOxyfontSmall : global::mOxyfontRegular, Recti(16, 42 + (int)k * 20, 294, 16), mLines[k], 4, rgb(0xd8e0ff));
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
			drawMap();
			if (mMode == Mode::NOTES)
				drawNotes();
			else
				drawJobs();
		}

		void Board::drawMap()
		{
			const Player& player = mGame->getPlayer(mMe);
			const bool isMeeting = (mMode == Mode::NOTES);
			const bool blink = ((mTicks / 24) & 1) != 0;
			const int here = player.getRoom();
			for (int room = 0; room < NUM_ROOMS; ++room)
			{
				const Recti rect = getRoomRect(room);
				const bool broken = !isMeeting && (mGame->getSabotage() != Sabotage::NONE && getRepairRoom(mGame->getSabotage()) == room);
				const bool found = isMeeting && (mGame->getMeetingPlace() == room);
				const bool chosen = isMeeting && (mPlace == room);
				mCanvas.fill(rect, chosen ? rgb(0x907820) : broken ? (blink ? rgb(0xb42424) : rgb(0x601018)) : found ? rgb(0x681828) : (room == here && !isMeeting) ? rgb(0x304888) : rgb(0x18204a));
				if (chosen)
				{
					mCanvas.fill(Recti(rect.x, rect.y, rect.width, 1), rgb(0xffe880));
					mCanvas.fill(Recti(rect.x, rect.y, 1, rect.height), rgb(0xffe880));
					mCanvas.fill(Recti(rect.x + rect.width - 1, rect.y, 1, rect.height), rgb(0xffe880));
				}
				mCanvas.fill(Recti(rect.x, rect.y + rect.height - 2, rect.width, 2), rgb(0xb46c24));
			}

			// Where the player has been, darker for longer ago. Under everything that's to be read or tapped, and only inside of the rooms
			for (size_t k = 0; k < mTrail.size(); ++k)
			{
				const Recti rect = getRoomRect(getRoomAt(mTrail[k].x, mTrail[k].y));
				const int strength = 60 + (int)(k * 180 / mTrail.size());
				const int x = clamp(toMapX(mTrail[k].x) - 1, rect.x, rect.x + rect.width - 2);
				const int y = clamp(toMapY(mTrail[k].y) - 4, rect.y + 1, rect.y + rect.height - 5);
				mCanvas.fill(Recti(x, y, 2, 2), mix(rgb(0x18204a), rgb(0x60ff78), strength));
			}
			for (int room = 0; room < NUM_ROOMS; ++room)
			{
				const Recti rect = getRoomRect(room);
				const bool found = isMeeting && (mGame->getMeetingPlace() == room);
				// The name, in two lines if there are two words
				const std::string name = getRoomName(room);
				const size_t space = name.find(' ');
				const uint32 color = found ? rgb(0xff9088) : rgb(0xa8b8f0);
				if (hasLongRooms())
				{
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 1, rect.width, 9), name, 5, color);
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
				mCanvas.fill(Recti(x, toMapY((float)(platform.mRoom / getMap().mPerDeck * DECK_HEIGHT + platform.mY)), toMapX((float)(platform.mRoom % getMap().mPerDeck * ROOM_WIDTH + platform.mX + platform.mWidth)) - x, 1), rgb(0x7c5428));
				(void)rect;
			}
			for (const Shaft& shaft : getMap().mShafts)
			{
				// Up with the spring, and down through the trapdoor
				const int y = getRoomRect(shaft.mDeck * getMap().mPerDeck).y - 2;
				const int up = toMapX((float)shaft.mSpringX);
				const int down = toMapX((float)shaft.mTrapX);
				for (int k = 0; k < 5; ++k)
				{
					mCanvas.fill(Recti(up - k, y - 2 + k, k * 2 + 1, 1), rgb(0xffcc33));
					mCanvas.fill(Recti(down - k, y + 2 - k, k * 2 + 1, 1), rgb(0xffcc33));
				}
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
			if (isMeeting)
				return;

			// The vents. Those who can use them see which ones belong together
			static const uint32 TUNNELS[3] = { 0xff7058, 0x50d8ff, 0xd880ff };
			const bool knowsVents = (player.mIsSpy || player.mRole == Role::ENGINEER);
			for (int k = 0; k < NUM_VENTS; ++k)
			{
				const Vent& vent = getMap().mVents[k];
				const Recti rect = getRoomRect(vent.mRoom);
				const int x = toMapX((float)vent.mX);
				const int y = rect.y + rect.height - 11;
				const bool isInside = (player.mVent == k);
				const uint32 color = !knowsVents ? rgb(0x8088a8) : isInside && blink ? rgb(0xffffff) : rgb(TUNNELS[k / 3]);
				mCanvas.fill(Recti(x - 5, y - 1, 11, 9), rgb(0x080a1c));
				for (int i = 0; i < 3; ++i)
					mCanvas.fill(Recti(x - 4, y + i * 3, 9, 2), color);
				if (!knowsVents)
					continue;
				// To the next one, in dots
				const Vent& next = getMap().mVents[vent.mNext];
				const Recti other = getRoomRect(next.mRoom);
				const float toX = (float)(toMapX((float)next.mX) - x);
				const float toY = (float)(other.y + other.height - 11 - y);
				const int dots = (int)(std::sqrt(toX * toX + toY * toY) / 6.0f);
				for (int i = 2; i < dots - 1; ++i)
					mCanvas.fill(Recti(x + roundToInt(toX * (float)i / (float)dots), y + 3 + roundToInt(toY * (float)i / (float)dots), 2, 2), mix(rgb(0x18204a), rgb(TUNNELS[k / 3]), (player.mVent >= 0 && player.mVent / 3 == k / 3) ? 256 : 150));
			}
			if (mGame->getNoise().mTicks > 0)
			{
				// Somebody's very loud over there
				const Game::Noise& noise = mGame->getNoise();
				const float x = (float)toMapX(noise.mX);
				const float y = (float)(getRoomRect(noise.mDeck * getMap().mPerDeck).y + getDeckHeight() - 12);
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
					const int y = toMapY((float)getStationY(station)) - 6;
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
				const float y = (float)(toMapY((float)getStationY(station)) - 6);
				mCanvas.drawDisc(x, y, 4.5f, rgb(0x080a1c));
				mCanvas.drawDisc(x, y, 3.2f, (blink && !player.mIsSpy) ? rgb(0xffffff) : rgb(0xffcc33));
			}
			const float x = (float)toMapX(player.mX);
			const float y = std::max((float)toMapY(player.mY) - 7.0f, 38.0f);
			mCanvas.drawDisc(x, y, 6.0f, rgb(0x000000));
			mCanvas.drawDisc(x, y, 4.6f, player.mIsOut ? rgb(0xc8d8ff) : player.mIsSpy ? rgb(0xff5548) : rgb(0x60ff78));
		}

		void Board::drawJobs()
		{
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
					mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y, 134, 9), station.mName, 4, trick.mDone ? rgb(0x906060) : rgb(0xffc0b8));
					mCanvas.drawText(global::mOxyfontTiny, Recti(line.x + 12, line.y + 9, 134, 9), getRoomName(station.mRoom), 4, rgb(0x9098c0));
					++row;
				}
				return;
			}
			for (const Job& job : player.mJobs)
			{
				const Station& station = getMap().mStations[job.mStation];
				const std::string text = std::string(station.mName) + "  -  " + getRoomName(station.mRoom);
				mCanvas.drawText(global::mOxyfontSmall, Recti(26, 173 + row * 13, 280, 12), text, 4, job.mDone ? rgb(0x509060) : rgb(0xd8e0ff));
				mCanvas.fill(Recti(12, 176 + row * 13, 7, 7), rgb(0x6070b0));
				mCanvas.fill(Recti(13, 177 + row * 13, 5, 5), job.mDone ? rgb(0x60ff78) : rgb(0x080a1c));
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
				if (!isKnown)
				{
					mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 19, rect.y + 6, 134, 9), "not seen", 4, rgb(0x7078a0));
					continue;
				}
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 60, rect.y - 1, 93, 9), (ago < 2 * TICKS) ? std::string("just now") : (std::to_string(ago / TICKS) + " s ago"), 6, rgb(0x98a8e0));
				std::string text = getRoomName(note->mRoom);
				if (note->mHeading >= 0 && note->mHeading != note->mRoom)
					text += std::string(" > ") + getRoomName(note->mHeading);
				else if (note->mWorked)
					text += ", at work";
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 19, rect.y + 6, 134, 9), shorten(global::mOxyfontTiny, text, 134), 4, rgb(0xd8e0ff));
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
				mCanvas.drawPicture(mFaces[k], FACE_SIZE, rect.x + 6, rect.y + (isFlat ? 2 : 7), isOut ? 60 : 256);
				mCanvas.drawText(isFlat ? global::mOxyfontTiny : global::mOxyfontSmall, Recti(rect.x + 27, rect.y + (isFlat ? 1 : 4), 100, isFlat ? 9 : 12), mNames[k], 4, isOut ? rgb(0x586080) : rgb(0xffffff));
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
				mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x + 27, rect.y + (isFlat ? 10 : 17), 126, 9), shorten(global::mOxyfontTiny, text, 124), 4, isOut ? rgb(0x804848) : isChosen ? rgb(0xffffff) : rgb(0x98a8e0));
				if (!isOut && mGame->getVote(k) != Game::NO_VOTE)
				{
					// Has voted. For whom, that's only shown at the end
					for (int i = 0; i < 9; ++i)
						mCanvas.fill(Recti(rect.x + rect.width - 17 + i, rect.y + (isFlat ? 4 : 7) + ((i < 3) ? i : (6 - i)) + 2, 1, 3), rgb(0x60ff78));
				}
			}
			const Recti skip(4, VOTE_BUTTONS_Y, 118, 35);
			const Recti vote(126, VOTE_BUTTONS_Y, 190, 35);
			if (!canVote)
			{
				mCanvas.drawPanel(Recti(4, VOTE_BUTTONS_Y, 312, 35), rgb(0x6080ff), 20);
				mCanvas.drawText(global::mOxyfontRegular, Recti(4, VOTE_BUTTONS_Y, 312, 35), mGame->getPlayer(mMe).mIsOut ? std::string("Flickies can't vote") : (mWho >= 0) ? ("You're for " + mNames[mWho] + ". Now the others...") : std::string("You'd rather wait. Now the others..."), 5, rgb(0xd8e0ff));
				return;
			}
			mCanvas.drawPanel(skip, (mWho < 0) ? rgb(0xffcc33) : rgb(0x6080ff), (mWho < 0) ? 190 : 50);
			mCanvas.drawLabel(skip, "NOBODY", rgb(0xffffff));
			mCanvas.drawPanel(vote, (mWho < 0) ? rgb(0x60ff78) : rgb(0xff5548), 130);
			mCanvas.drawLabel(vote, (mWho < 0) ? std::string("SKIP THE VOTE!") : ("THROW OUT " + mNames[mWho] + "!"), rgb(0xffffff));
		}

		void Board::drawTalk()
		{
			for (size_t k = 0; k < mTabs.size(); ++k)
			{
				const Recti rect(4, 32 + (int)k * 22, 66, 21);
				const bool isOpen = ((int)k == mTab);
				const bool isAnswer = (k == 0);
				mCanvas.drawPanel(rect, mTabs[k].empty() ? rgb(0x303858) : isAnswer ? rgb(0xff5548) : rgb(0x6080ff), isOpen ? 200 : mTabs[k].empty() ? 0 : 50, 5);
				mCanvas.drawText(global::mOxyfontTiny, rect, mTabs[k].empty() ? std::string("ANSWER") : mTabs[k], 5, mTabs[k].empty() ? rgb(0x404868) : rgb(0xffffff));
			}
			const int pages = getNumPages();
			const size_t first = (pages == 1) ? 0 : (size_t)(mPhrase / 8 * 8);
			if (pages > 1)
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
			for (size_t k = first; k < mPhrases.size() && (pages == 1 || k < first + 8); ++k)
			{
				const Recti rect(74, 32 + (int)(k - first) * 19, 242, 18);
				const bool isChosen = ((int)k == mPhrase);
				mCanvas.fill(rect, isChosen ? rgb(0xe8ecff) : rgb(0x1c2654));
				mCanvas.fill(Recti(rect.x, rect.y + 17, rect.width, 1), rgb(0x080a1c));
				Font& font = isChosen ? global::mOxyfontSmallNoOutline : global::mOxyfontSmall;
				const bool fits = (font.getWidth(mPhrases[k]) <= 232);
				const uint32 color = isChosen ? rgb(0x181848) : rgb(0xffffff);
				Font& tiny = isChosen ? global::mOxyfontTinySimple : global::mOxyfontTiny;
				const size_t split = fits ? std::string::npos : findSplit(tiny, mPhrases[k], 232);
				if (split == std::string::npos)
					mCanvas.drawText(fits ? font : tiny, Recti(rect.x + 6, rect.y, 234, 17), mPhrases[k], 4, color);
				else
				{
					mCanvas.drawText(tiny, Recti(rect.x + 6, rect.y, 234, 9), mPhrases[k].substr(0, split), 4, color);
					mCanvas.drawText(tiny, Recti(rect.x + 6, rect.y + 8, 234, 9), shorten(tiny, mPhrases[k].substr(split + 1), 234), 4, color);
				}
			}
		}
	}
}

#endif
