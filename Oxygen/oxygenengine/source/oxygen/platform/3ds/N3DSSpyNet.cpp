/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage with several consoles, over local wireless (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/pch.h"
#endif

#if defined(PLATFORM_3DS) || defined(N3DS_HOST_TEST)

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/platform/3ds/N3DSFriends.h"
	#include <3ds.h>
	#include <stdlib.h>
	#include <atomic>
#endif

#include "N3DSSpyNet.h"

#include <algorithm>
#include <cstring>

#ifndef S3AIR_3DS_BUILD_ID
	#define S3AIR_3DS_BUILD_ID "local"
#endif


namespace n3ds
{
	namespace spynet
	{
		using namespace spygame;

		namespace
		{
			// Packets: 0 magic, 4 version, 5 kind, 6 flags, 7 round, 8 sender's ID, 16 the ship's number, 20 hash of everything (with zero here),
			// then what's in "makePacket"
			const uint8_t MAGIC[4] = { 'S', '3', 'N', 'B' };
			const uint8_t VERSION = 4;
			const uint8_t KIND_SHIP = 7;			// See the kinds in N3DSFriends and N3DSRace
			const size_t HEADER_SIZE = 24;
			const uint8_t FLAG_HOST = 0x01;
			const uint8_t FLAG_LEAVING = 0x02;
			const uint8_t FLAG_LOBBY = 0x04;		// Who's there, and so on
			const uint8_t FLAG_ROUND = 0x08;
			const size_t MAX_STEP_BYTES = 900;
			const size_t MAX_NAME = 24;
			const size_t MAX_PRESSES = 12;			// In one packet
			const uint8_t HELD_BITS = 0x1f;
			const uint8_t NOTHING_HELD = 1;

			void put(std::vector<uint8_t>& data, uint64_t value, int bytes)	 { for (int k = 0; k < bytes; ++k) data.push_back((uint8_t)(value >> (k * 8))); }
			uint64_t read(const uint8_t* data, int bytes)	{ uint64_t value = 0; for (int k = 0; k < bytes; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			void putText(std::vector<uint8_t>& data, const std::string& text)
			{
				const size_t length = std::min(text.size(), MAX_NAME);
				data.push_back((uint8_t)length);
				data.insert(data.end(), text.begin(), text.begin() + length);
			}

			void putLook(std::vector<uint8_t>& data, const guests::Look& look)
			{
				put(data, look.mGuest, 4);
				data.push_back(look.mDye);
			}
			void putIds(std::vector<uint8_t>& data, const std::vector<uint32_t>& ids)
			{
				const size_t count = std::min(ids.size(), guests::MAX_GUESTS);
				data.push_back((uint8_t)count);
				for (size_t k = 0; k < count; ++k)
					put(data, ids[k], 4);
			}

			struct Reader
			{
				const uint8_t* mData;
				size_t mLeft;
				bool mFailed = false;

				uint64_t get(int bytes)
				{
					if (mLeft < (size_t)bytes)
					{
						mFailed = true;
						mLeft = 0;
						return 0;
					}
					const uint64_t value = read(mData, bytes);
					mData += bytes;
					mLeft -= bytes;
					return value;
				}
				guests::Look getLook()
				{
					guests::Look look;
					look.mGuest = (uint32_t)get(4);
					look.mDye = (uint8_t)get(1);
					if (look.mDye >= guests::NUM_DYES)
						look = guests::Look();
					return look;
				}
				bool getIds(std::vector<uint32_t>& ids)
				{
					const uint8_t count = (uint8_t)get(1);
					if (count == 0xff)
						return false;
					if (count > guests::MAX_GUESTS)
						mFailed = true;
					for (int k = 0; k < count && !mFailed; ++k)
						ids.push_back((uint32_t)get(4));
					return true;
				}
				std::string getText()
				{
					std::string text;
					const size_t length = (size_t)get(1);
					if (length > MAX_NAME)
						mFailed = true;
					for (size_t k = 0; k < length && !mFailed; ++k)
					{
						const char ch = (char)get(1);
						text += ((uint8_t)ch < 32 || ch == 127) ? '?' : ch;
					}
					return text;
				}
			};

			uint32_t getHash(const uint8_t* data, size_t size)		// FNV-1a, with the hash itself as zero
			{
				uint32_t hash = 2166136261u;
				for (size_t k = 0; k < size; ++k)
					hash = (hash ^ ((k >= 20 && k < 24) ? 0 : data[k])) * 16777619u;
				return hash;
			}

			bool isNewer(uint32_t count, uint32_t than)		{ return (int32_t)(count - than) > 0; }

			uint8_t getHeld(const Input& input)
			{
				return (uint8_t)((input.mMove < 0 ? 0 : input.mMove > 0 ? 2 : 1) | (input.mUp ? 0x04 : 0) | (input.mDown ? 0x08 : 0) | (input.mJumpHeld ? 0x10 : 0));
			}

			// Two bytes, four more with a command, and one for a door
			// ... and up to nine for the place, mostly five of them: only how far it is from the last one
			void putPlace(std::vector<uint8_t>& data, const Place& place, const Place* last)
			{
				const int dx = (nullptr == last) ? 1000 : ((int)place.mX - (int)last->mX);
				const int dy = (nullptr == last) ? 1000 : ((int)place.mY - (int)last->mY);
				const bool isClose = (dx >= -128 && dx < 128 && dy >= -128 && dy < 128);
				data.push_back((uint8_t)((place.mFlags & 7) | (isClose ? 0 : 0x08) | (place.mTurn != 0 ? 0x10 : 0) | (place.mKind << 5)));
				put(data, place.mSprite, 2);
				if (place.mTurn != 0)
					data.push_back(place.mTurn);
				put(data, isClose ? (uint8_t)dx : place.mX, isClose ? 1 : 2);
				put(data, isClose ? (uint8_t)dy : place.mY, isClose ? 1 : 2);
			}

			void putFrame(std::vector<uint8_t>& data, const Frame& frame, const Place* last)
			{
				const bool hasPlace = (nullptr == last) ? (frame.mPlace != Place()) : (frame.mPlace != *last);
				const Input& input = frame.mInput;
				data.push_back(getHeld(input) | (input.mJump ? 0x20 : 0) | (input.mUse ? 0x40 : 0) | (input.mCapture ? 0x80 : 0));
				const bool hasRoom = (input.mSabotage == Sabotage::DOORS && input.mRoom >= 0);
				data.push_back((uint8_t)((uint8_t)input.mSabotage | (input.mSpecial ? 0x08 : 0) | (input.mOther ? 0x10 : 0) | (frame.mCommand.mKind != Command::NONE ? 0x20 : 0) | (hasRoom ? 0x40 : 0) | (hasPlace ? 0x80 : 0)));
				if (hasRoom)
					data.push_back((uint8_t)input.mRoom);
				if (frame.mCommand.mKind != Command::NONE)
				{
					data.push_back(frame.mCommand.mKind);
					data.push_back((uint8_t)((int)frame.mCommand.mSay & 0xff));
					data.push_back((uint8_t)((int)frame.mCommand.mSay >> 8));
					data.push_back((uint8_t)frame.mCommand.mWho);
					data.push_back((uint8_t)frame.mCommand.mPlace);
				}
				if (hasPlace)
					putPlace(data, frame.mPlace, last);
			}

			void setHeld(Input& input, uint8_t held)
			{
				input.mMove = std::min((int)(held & 3), 2) - 1;
				input.mUp = (held & 0x04) != 0;
				input.mDown = (held & 0x08) != 0;
				input.mJumpHeld = (held & 0x10) != 0;
			}

			// It's only known later which place was the last one
			struct PlaceNews
			{
				bool mIsThere = false;
				bool mIsClose = false;
				Place mPlace;

				void apply(Place& place) const
				{
					if (!mIsThere)
						return;
					const Place last = place;
					place = mPlace;
					if (mIsClose)
					{
						place.mX = (uint16_t)((int)last.mX + (int8_t)mPlace.mX);
						place.mY = (uint16_t)((int)last.mY + (int8_t)mPlace.mY);
					}
				}
			};

			PlaceNews getPlace(Reader& reader)
			{
				PlaceNews news;
				const uint8_t first = (uint8_t)reader.get(1);
				news.mIsThere = true;
				news.mIsClose = ((first & 0x08) == 0);
				news.mPlace.mFlags = first & 7;
				news.mPlace.mKind = first >> 5;
				news.mPlace.mSprite = (uint16_t)reader.get(2);
				if (first & 0x10)
					news.mPlace.mTurn = (uint8_t)reader.get(1);
				news.mPlace.mX = (uint16_t)reader.get(news.mIsClose ? 1 : 2);
				news.mPlace.mY = (uint16_t)reader.get(news.mIsClose ? 1 : 2);
				return news;
			}

			Frame getFrame(Reader& reader, PlaceNews& outNews)
			{
				Frame frame;
				outNews = PlaceNews();
				const uint8_t first = (uint8_t)reader.get(1);
				const uint8_t second = (uint8_t)reader.get(1);
				setHeld(frame.mInput, first);
				frame.mInput.mJump = (first & 0x20) != 0;
				frame.mInput.mUse = (first & 0x40) != 0;
				frame.mInput.mCapture = (first & 0x80) != 0;
				frame.mInput.mSabotage = ((second & 7) < (int)Sabotage::_NUM) ? (Sabotage)(second & 7) : Sabotage::NONE;
				frame.mInput.mSpecial = (second & 0x08) != 0;
				frame.mInput.mOther = (second & 0x10) != 0;
				if ((second & 0x40) != 0)
				{
					const uint8_t room = (uint8_t)reader.get(1);
					frame.mInput.mRoom = (room < MAX_ROOMS) ? (int8_t)room : (int8_t)-1;
				}
				if ((second & 0x20) != 0)
				{
					const uint8_t kind = (uint8_t)reader.get(1);
					const int low = (int)(uint8_t)reader.get(1);
					const int say = low + (int)(uint8_t)reader.get(1) * 256;
					frame.mCommand.mWho = (int8_t)reader.get(1);
					frame.mCommand.mPlace = (int8_t)reader.get(1);
					if (kind != Command::NONE && kind < Command::NUM_KINDS && (kind != Command::SAY || (say > (int)Say::CALLED && say < (int)Say::_NUM)))
					{
						frame.mCommand.mKind = kind;
						frame.mCommand.mSay = (Say)((say < (int)Say::_NUM) ? say : 0);
					}
				}
				if ((second & 0x80) != 0)
					outNews = getPlace(reader);
				return frame;
			}
		}


		bool Frame::hasPresses() const
		{
			return mInput.mJump || mInput.mUse || mInput.mCapture || mInput.mSpecial || mInput.mOther || mInput.mSabotage != Sabotage::NONE || mCommand.mKind != Command::NONE;
		}


		// ----- The lobby -----

		Session::Session(bool isHost, uint64_t myId, const std::string& myName, uint32_t number, uint8_t character) :
			mIsHost(isHost), mMyId(myId), mMyName(myName.substr(0, MAX_NAME)), mNumber(number), mCharacter(character)
		{
			for (uint8_t& held : mHeld)
				held = NOTHING_HELD;
			if (mIsHost)
				updatePeople();
		}

		bool Session::isAboard() const
		{
			for (const Person& person : mPeople)
			{
				if (person.mId == mMyId)
					return true;
			}
			return false;
		}

		bool Session::isTaken(uint8_t character) const
		{
			for (const Person& person : mPeople)
			{
				if (person.mId != mMyId && person.mCharacter == character)
					return true;
			}
			return false;
		}

		void Session::setCharacter(uint8_t character)
		{
			if (mIsHost && isTaken(character))
				return;
			mCharacter = character;
			if (mIsHost)
				updatePeople();
		}

		void Session::setKnownGuests(const std::vector<uint32_t>& ids)
		{
			mKnownGuests.assign(ids.begin(), ids.begin() + std::min(ids.size(), guests::MAX_GUESTS));
			if (mIsHost)
				updatePeople();
		}

		void Session::setLook(const guests::Look& look)
		{
			mLook = look;
			if (mIsHost)
				updatePeople();
		}

		void Session::setHat(uint8_t hat, uint8_t level)
		{
			mHat = hat;
			mLevel = level;
			if (mIsHost)
				updatePeople();
		}

		bool Session::isTaken(const guests::Look& look) const
		{
			for (const Person& person : mPeople)
			{
				if (person.mId != mMyId && look.mGuest != 0 && person.mLook == look)
					return true;
			}
			return false;
		}

		void Session::updateCommonGuests()
		{
			mCommonGuests.clear();
			for (const uint32_t id : mKnownGuests)
			{
				bool isKnown = (mSettings.mCast != 1);			// Badniks only
				for (const Guest& guest : mGuests)
					isKnown = isKnown && (std::find(guest.mKnown.begin(), guest.mKnown.end(), id) != guest.mKnown.end());
				if (isKnown)
					mCommonGuests.push_back(id);
			}
		}

		void Session::updatePeople()
		{
			mPeople.clear();
			updateCommonGuests();
			const auto getLook = [&](guests::Look look)
			{
				if (look.mDye >= guests::NUM_DYES || std::find(mCommonGuests.begin(), mCommonGuests.end(), look.mGuest) == mCommonGuests.end())
					return guests::Look();
				// Two of the same get different colors
				const auto isFree = [&]()
				{
					for (const Person& person : mPeople)
					{
						if (person.mLook == look)
							return false;
					}
					return true;
				};
				for (int k = 0; k < guests::NUM_DYES && !isFree(); ++k)
					look.mDye = (uint8_t)((look.mDye + 1) % guests::NUM_DYES);
				return look;
			};
			const uint8_t numCharacters = getNumCharacters();
			mCharacter %= numCharacters;
			Person me;
			me.mId = mMyId;
			me.mName = mMyName;
			me.mCharacter = mCharacter;
			me.mHat = mHat;
			me.mLevel = mLevel;
			me.mLook = getLook(mLook);
			me.mIsLoaded = (mLoadedRound == mRound);
			mPeople.push_back(me);
			for (Guest& guest : mGuests)
			{
				// As they like it, if nobody else was faster
				const auto isFree = [&](uint8_t character)
				{
					for (const Person& person : mPeople)
					{
						if (person.mCharacter == character)
							return false;
					}
					for (const Guest& other : mGuests)
					{
						if (&other != &guest && other.mPerson.mCharacter == character)
							return false;
					}
					return true;
				};
				guest.mPerson.mCharacter %= numCharacters;
				if (isFree(guest.mWish % numCharacters))
					guest.mPerson.mCharacter = guest.mWish % numCharacters;
				for (int k = 0; k < numCharacters && !isFree(guest.mPerson.mCharacter); ++k)
					guest.mPerson.mCharacter = (uint8_t)((guest.mPerson.mCharacter + 1) % numCharacters);
				guest.mPerson.mLook = getLook(guest.mLookWish);
				guest.mPerson.mIsLoaded = (guest.mLoadedRound == mRound);
				mPeople.push_back(guest.mPerson);
			}
		}

		Session::Guest* Session::findGuest(uint64_t id)
		{
			for (Guest& guest : mGuests)
			{
				if (guest.mPerson.mId == id)
					return &guest;
			}
			return nullptr;
		}

		std::vector<std::string> Session::takeNews()
		{
			std::vector<std::string> news;
			news.swap(mNews);
			return news;
		}


		// ----- A round -----

		int Session::findRoundIndex(uint64_t id) const
		{
			for (size_t k = 0; k < mRoundPeople.size(); ++k)
			{
				if (mRoundPeople[k].mId == id)
					return (int)k;
			}
			return -1;
		}

		int Session::getMyIndex() const		{ return findRoundIndex(mMyId); }

		void Session::startRound(uint32_t seed)
		{
			if (!mIsHost)
				return;
			updatePeople();
			mRound = (mRound == 0xff) ? 1 : (mRound + 1);
			mIsPlaying = true;
			mSeed = seed;
			mRoundSettings = mSettings;
			mRoundPeople = mPeople;
			std::vector<guests::Look> looks;
			for (const Person& person : mPeople)
				looks.push_back(person.mLook);
			mRoundLooks = guests::cast(looks, mCommonGuests, seed);
			mGone = mAnnounced = 0;
			mRoundStart = 0;
			mHistory.clear();
			mHistoryStart = 0;
			mChecks.clear();
			for (uint8_t& held : mHeld)
				held = NOTHING_HELD;
			for (Place& place : mPlaces)
				place = Place();
			for (Guest& guest : mGuests)
			{
				guest.mNextTick = 0;
				guest.mHeld = NOTHING_HELD;
				guest.mPlace = Place();
				guest.mNextPress = 0;
				guest.mPresses.clear();
			}
			updatePeople();
		}

		bool Session::isEverybodyLoaded(uint64_t now) const
		{
			if (!mIsHost)
				return mLoadedRound == mRound && !mSteps.empty();
			for (size_t k = 1; k < mRoundPeople.size(); ++k)
			{
				if (mGone & (1 << k))
					continue;
				for (const Guest& guest : mGuests)
				{
					if (guest.mPerson.mId == mRoundPeople[k].mId && guest.mLoadedRound != mRound && now < guest.mLastPacket + LOST_AFTER)
						return false;
				}
			}
			return true;
		}

		bool Session::isInRound() const
		{
			const int index = getMyIndex();
			return index >= 0 && (mGone & (1 << index)) == 0;
		}

		void Session::drop(int roundIndex, const char* reason)
		{
			if (roundIndex <= 0 || (mGone & (1 << roundIndex)) != 0)
				return;
			mGone |= (uint8_t)(1 << roundIndex);
			mNews.push_back(mRoundPeople[roundIndex].mName + ": " + reason);
		}

		std::vector<Frame> Session::addStep(const Frame& own, uint64_t now)
		{
			for (size_t k = 0; k < mGuests.size(); )
			{
				if (now >= mGuests[k].mLastPacket + LOST_AFTER)
				{
					drop(findRoundIndex(mGuests[k].mPerson.mId), "lost the connection");
					mGuests.erase(mGuests.begin() + k);
				}
				else
					++k;
			}

			std::vector<Frame> frames(mRoundPeople.size());
			Step step;
			for (size_t k = 0; k < frames.size(); ++k)
			{
				Frame& frame = frames[k];
				const uint8_t bit = (uint8_t)(1 << k);
				Guest* guest = (k == 0) ? nullptr : findGuest(mRoundPeople[k].mId);
				if (k == 0)
					frame = own;
				else if (mGone & bit)
				{
					if ((mAnnounced & bit) == 0)
						frame.mCommand.mKind = Command::LEAVE;
					mAnnounced |= bit;
				}
				else if (nullptr != guest)
				{
					setHeld(frame.mInput, guest->mHeld);
					frame.mPlace = guest->mPlace;
					if (!guest->mPresses.empty())
					{
						frame = guest->mPresses.front();
						guest->mPresses.pop_front();
						const uint8_t kind = frame.mPlace.mKind;
						frame.mPlace = guest->mPlace;					// That's newer
						frame.mPlace.mKind = kind;
						if (frame.mCommand.mKind == Command::LEAVE)
							frame.mCommand = Command();			// That's up to the host
					}
				}
				const uint8_t held = getHeld(frame.mInput);
				// Thirty places per second are enough, unless there's something to do right there
				if ((mGone & bit) != 0 || (((mHistoryStart + mHistory.size()) & 1) != 0 && !frame.hasPresses()))
					frame.mPlace = mPlaces[k];
				if (held != mHeld[k] || frame.mPlace != mPlaces[k] || frame.hasPresses())
				{
					step.mPresent |= bit;
					putFrame(step.mBytes, frame, &mPlaces[k]);
					mHeld[k] = held;
					mPlaces[k] = frame.mPlace;
				}
			}
			mHistory.push_back(step);

			// Everybody has got the oldest ones
			uint32_t needed = mHistoryStart + (uint32_t)mHistory.size();
			for (const Guest& guest : mGuests)
			{
				const int index = findRoundIndex(guest.mPerson.mId);
				if (index > 0 && (mGone & (1 << index)) == 0)
					needed = std::min(needed, guest.mNextTick);
			}
			while (mHistoryStart < needed && !mHistory.empty())
			{
				mHistory.pop_front();
				++mHistoryStart;
			}
			return frames;
		}

		void Session::setInput(const Frame& own)
		{
			mMyHeld = getHeld(own.mInput);
			mMyPlace = own.mPlace;
			if (own.hasPresses())
				mMyPresses.push_back(own);
		}

		bool Session::takeStep(std::vector<Frame>& outFrames)
		{
			if (mSteps.empty())
				return false;
			outFrames.swap(mSteps.front());
			mSteps.pop_front();
			return true;
		}

		void Session::addChecksum(uint32_t tick, uint32_t checksum)
		{
			Check check;
			check.mTick = tick;
			check.mChecksum = checksum;
			if (!mIsHost)
			{
				mMyCheck = check;
				return;
			}
			mChecks.push_back(check);
			if (mChecks.size() > 40)
				mChecks.pop_front();
		}


		// ----- The connection -----

		bool Session::isLost(uint64_t now) const
		{
			return !mIsHost && (mHostLeft || (mLastPacket != 0 && now >= mLastPacket + LOST_AFTER));
		}

		std::vector<uint8_t> Session::makePacket(uint64_t now)
		{
			if (mIsHost && !mIsPlaying)
			{
				// In the lobby they just disappear
				for (size_t k = 0; k < mGuests.size(); )
				{
					if (now >= mGuests[k].mLastPacket + LOST_AFTER)
					{
						mNews.push_back(mGuests[k].mPerson.mName + ": gone");
						mGuests.erase(mGuests.begin() + k);
					}
					else
						++k;
				}
			}
			++mPacketCount;
			std::vector<uint8_t> data(MAGIC, MAGIC + 4);
			data.push_back(VERSION);
			data.push_back(KIND_SHIP);
			uint8_t flags = (mIsHost ? FLAG_HOST : 0) | (mIsLeaving ? FLAG_LEAVING : 0);
			if (mIsHost && (!mIsPlaying || (mPacketCount % 6) == 0 || (mHistoryStart == 0 && mHistory.size() < 60)))
				flags |= FLAG_LOBBY;
			if (mIsHost && mRound != 0)
				flags |= FLAG_ROUND;
			data.push_back(flags);
			data.push_back(mRound);
			put(data, mMyId, 8);
			put(data, mNumber, 4);
			put(data, 0, 4);
			put(data, mPacketCount, 4);

			if (!mIsHost)
			{
				putText(data, mMyName);
				data.push_back(mCharacter);
				data.push_back(mHat);
				data.push_back(mLevel);
				putLook(data, mLook);
				if (mIsPlaying && mRound != 0 && mLoadedRound == mRound)
					data.push_back(0xff);				// That's for the lobby
				else
					putIds(data, mKnownGuests);
				data.push_back(mLoadedRound);
				put(data, mNextTick, 4);
				data.push_back(mMyHeld);
				putPlace(data, mMyPlace, nullptr);
				put(data, mMyCheck.mTick, 4);
				put(data, mMyCheck.mChecksum, 4);
				put(data, mFirstPress, 4);
				const size_t count = std::min(mMyPresses.size(), MAX_PRESSES);
				data.push_back((uint8_t)count);
				for (size_t k = 0; k < count; ++k)
					putFrame(data, mMyPresses[k], nullptr);
			}
			else
			{
				updatePeople();
				if (flags & FLAG_LOBBY)
				{
					data.push_back(mSettings.mCast);
					data.push_back(mSettings.mSize);
					data.push_back(mSettings.mRole);
					data.push_back(mSettings.mSpecials);
					data.push_back(mSettings.mMap);
					data.push_back(mSettings.mSpot);
					data.push_back(mIsPlaying ? 1 : 0);
					data.push_back((uint8_t)mPeople.size());
					for (const Person& person : mPeople)
					{
						put(data, person.mId, 8);
						putText(data, person.mName);
						data.push_back(person.mCharacter);
						data.push_back(person.mHat);
						data.push_back(person.mLevel);
						data.push_back(person.mIsLoaded ? 1 : 0);
						putLook(data, person.mLook);
					}
					putIds(data, mIsPlaying ? std::vector<uint32_t>() : mCommonGuests);
					if (flags & FLAG_ROUND)
					{
						put(data, mSeed, 4);
						data.push_back(mRoundSettings.mCast);
						data.push_back(mRoundSettings.mSize);
						data.push_back(mRoundSettings.mRole);
						data.push_back(mRoundSettings.mSpecials);
						data.push_back(mRoundSettings.mMap);
						data.push_back(mRoundSettings.mSpot);
						data.push_back((uint8_t)mRoundPeople.size());
						for (const Person& person : mRoundPeople)
						{
							put(data, person.mId, 8);
							putText(data, person.mName);
							data.push_back(person.mCharacter);
							data.push_back(person.mHat);
							data.push_back(person.mLevel);
						}
						data.push_back((uint8_t)mRoundLooks.size());
						for (const guests::Look& look : mRoundLooks)
						{
							// Mostly none
							data.push_back((look.mGuest == 0) ? 0xff : look.mDye);
							if (look.mGuest != 0)
								put(data, look.mGuest, 4);
						}
					}
				}
				if (flags & FLAG_ROUND)
				{
					data.push_back(mGone);
					data.push_back((uint8_t)mGuests.size());
					for (const Guest& guest : mGuests)
					{
						put(data, guest.mPerson.mId, 8);
						put(data, guest.mNextPress, 4);
					}
					put(data, mHistoryStart, 4);
					const size_t countAt = data.size();
					put(data, 0, 2);
					size_t count = 0;
					const size_t limit = data.size() + MAX_STEP_BYTES;
					while (count < mHistory.size() && data.size() + 1 + mHistory[count].mBytes.size() <= limit)
					{
						data.push_back(mHistory[count].mPresent);
						data.insert(data.end(), mHistory[count].mBytes.begin(), mHistory[count].mBytes.end());
						++count;
					}
					data[countAt] = (uint8_t)count;
					data[countAt + 1] = (uint8_t)(count >> 8);
				}
			}
			const uint32_t hash = getHash(data.data(), data.size());
			for (int k = 0; k < 4; ++k)
				data[20 + k] = (uint8_t)(hash >> (k * 8));
			return data;
		}

		void Session::onPacket(const uint8_t* data, size_t size, uint64_t now)
		{
			if (size < HEADER_SIZE + 4 || memcmp(data, MAGIC, 4) != 0 || data[4] != VERSION || data[5] != KIND_SHIP || (uint32_t)read(&data[16], 4) != mNumber || (uint32_t)read(&data[20], 4) != getHash(data, size))
				return;
			const uint8_t flags = data[6];
			const uint64_t sender = read(&data[8], 8);
			if (sender == mMyId || ((flags & FLAG_HOST) != 0) == mIsHost)
				return;							// The other guests' ones are none of our business
			if (mIsHost)
			{
				onGuestPacket(sender, data + HEADER_SIZE, size - HEADER_SIZE, flags, data[7], now);
				return;
			}
			mLastPacket = now;
			onHostPacket(data + HEADER_SIZE, size - HEADER_SIZE, flags, data[7]);
		}

		void Session::onGuestPacket(uint64_t sender, const uint8_t* data, size_t size, uint8_t flags, uint8_t round, uint64_t now)
		{
			Reader reader { data, size };
			const uint32_t count = (uint32_t)reader.get(4);
			const std::string name = reader.getText();
			const uint8_t wish = (uint8_t)reader.get(1);
			const uint8_t hat = (uint8_t)reader.get(1);
			const uint8_t level = (uint8_t)reader.get(1);
			const guests::Look lookWish = reader.getLook();
			std::vector<uint32_t> known;
			const bool hasKnown = reader.getIds(known);
			const uint8_t loadedRound = (uint8_t)reader.get(1);
			const uint32_t nextTick = (uint32_t)reader.get(4);
			const uint8_t held = (uint8_t)reader.get(1) & HELD_BITS;
			const PlaceNews placeNews = getPlace(reader);
			Check check;
			check.mTick = (uint32_t)reader.get(4);
			check.mChecksum = (uint32_t)reader.get(4);
			const uint32_t firstPress = (uint32_t)reader.get(4);
			const uint8_t numPresses = (uint8_t)reader.get(1);
			if (reader.mFailed || wish >= 2 * MAX_PLAYERS)
				return;

			Guest* guest = findGuest(sender);
			if (flags & FLAG_LEAVING)
			{
				if (nullptr != guest)
				{
					if (mIsPlaying)
						drop(findRoundIndex(sender), "left");
					mNews.push_back(guest->mPerson.mName + ": left the ship");
					mGuests.erase(mGuests.begin() + (guest - &mGuests[0]));
				}
				return;
			}
			if (nullptr == guest)
			{
				if ((int)mGuests.size() + 1 >= MAX_HUMANS)
					return;
				Guest newGuest;
				newGuest.mPerson.mId = sender;
				newGuest.mPerson.mCharacter = wish;
				newGuest.mPacketCount = count - 1;
				// Back after a while: the round goes on without them
				if (mIsPlaying)
					drop(findRoundIndex(sender), "was gone for too long");
				mGuests.push_back(newGuest);
				guest = &mGuests.back();
				mNews.push_back(name + ": came aboard");
			}
			guest->mLastPacket = now;
			if (!isNewer(count, guest->mPacketCount))
				return;							// An old one
			guest->mPacketCount = count;
			guest->mPerson.mName = name;
			guest->mPerson.mHat = hat;
			guest->mPerson.mLevel = level;
			guest->mWish = wish;
			guest->mLookWish = lookWish;
			if (hasKnown)
				guest->mKnown.swap(known);
			guest->mLoadedRound = loadedRound;
			if (mRound == 0 || round != mRound)
				return;

			guest->mNextTick = std::max(guest->mNextTick, std::min(nextTick, mHistoryStart + (uint32_t)mHistory.size()));
			guest->mHeld = held;
			placeNews.apply(guest->mPlace);
			PlaceNews news;
			for (uint32_t k = 0; k < numPresses; ++k)
			{
				Frame frame = getFrame(reader, news);
				news.apply(frame.mPlace);
				if (reader.mFailed)
					break;
				if (firstPress + k == guest->mNextPress)
				{
					guest->mPresses.push_back(frame);
					++guest->mNextPress;
				}
			}
			if (check.mTick != 0)
			{
				for (const Check& own : mChecks)
				{
					if (own.mTick == check.mTick && own.mChecksum != check.mChecksum)
						drop(findRoundIndex(sender), "is out of step");
				}
			}
		}

		void Session::onHostPacket(const uint8_t* data, size_t size, uint8_t flags, uint8_t round)
		{
			Reader reader { data, size };
			const uint32_t count = (uint32_t)reader.get(4);
			if (flags & FLAG_LEAVING)
			{
				mHostLeft = true;
				return;
			}
			if (mTheirCount != 0 && !isNewer(count, mTheirCount))
				return;
			if (flags & FLAG_LOBBY)
			{
				const auto readPeople = [&](std::vector<Person>& people, bool withLoaded)
				{
					const uint8_t number = (uint8_t)reader.get(1);
					if (number > MAX_HUMANS)
						reader.mFailed = true;
					for (int k = 0; k < number && !reader.mFailed; ++k)
					{
						Person person;
						person.mId = reader.get(8);
						person.mName = reader.getText();
						person.mCharacter = (uint8_t)std::min((int)reader.get(1), 2 * MAX_PLAYERS - 1);
						person.mHat = (uint8_t)reader.get(1);
						person.mLevel = (uint8_t)reader.get(1);
						person.mIsLoaded = withLoaded && (reader.get(1) != 0);
						if (withLoaded)
							person.mLook = reader.getLook();
						people.push_back(person);
					}
				};
				Settings settings;
				settings.mCast = (uint8_t)reader.get(1);
				settings.mSize = (uint8_t)reader.get(1);
				settings.mRole = (uint8_t)reader.get(1);
				settings.mSpecials = (uint8_t)reader.get(1);
				settings.mMap = (uint8_t)reader.get(1);
				settings.mSpot = (uint8_t)reader.get(1);
				const bool isPlaying = (reader.get(1) != 0);
				std::vector<Person> people;
				readPeople(people, true);
				std::vector<uint32_t> common;
				reader.getIds(common);
				std::vector<guests::Look> roundLooks;
				uint32_t seed = 0;
				Settings roundSettings;
				std::vector<Person> roundPeople;
				if (flags & FLAG_ROUND)
				{
					seed = (uint32_t)reader.get(4);
					roundSettings.mCast = (uint8_t)reader.get(1);
					roundSettings.mSize = (uint8_t)reader.get(1);
					roundSettings.mRole = (uint8_t)reader.get(1);
					roundSettings.mSpecials = (uint8_t)reader.get(1);
					roundSettings.mMap = (uint8_t)reader.get(1);
					roundSettings.mSpot = (uint8_t)reader.get(1);
					readPeople(roundPeople, false);
					roundLooks.resize(std::min((size_t)reader.get(1), (size_t)guests::MAX_SEATS));
					for (guests::Look& look : roundLooks)
					{
						const uint8_t dye = (uint8_t)reader.get(1);
						if (dye == 0xff)
							continue;
						look.mDye = (uint8_t)(dye % guests::NUM_DYES);
						look.mGuest = (uint32_t)reader.get(4);
					}
				}
				if (reader.mFailed)
					return;
				mSettings = settings;
				mIsPlaying = isPlaying;
				mPeople.swap(people);
				if (!isPlaying)
					mCommonGuests.swap(common);
				if (round != mRound)
				{
					mRound = round;
					mSeed = seed;
					mRoundSettings = roundSettings;
					mRoundPeople.swap(roundPeople);
					mRoundLooks.swap(roundLooks);
					mGone = 0;
					mSteps.clear();
					mNextTick = 0;
					for (uint8_t& held : mHeld)
						held = NOTHING_HELD;
					for (Place& place : mPlaces)
						place = Place();
					mMyHeld = NOTHING_HELD;
					mMyPlace = Place();
					mMyPresses.clear();
					mFirstPress = 0;
					mMyCheck = Check();
				}
			}
			mTheirCount = count;
			if ((flags & FLAG_ROUND) == 0 || round != mRound)
				return;

			mGone = (uint8_t)reader.get(1);
			const uint8_t numGuests = (uint8_t)reader.get(1);
			for (int k = 0; k < numGuests && !reader.mFailed; ++k)
			{
				const uint64_t id = reader.get(8);
				const uint32_t arrived = (uint32_t)reader.get(4);
				while (id == mMyId && !mMyPresses.empty() && isNewer(arrived, mFirstPress))
				{
					mMyPresses.pop_front();
					++mFirstPress;
				}
			}
			const uint32_t firstTick = (uint32_t)reader.get(4);
			const uint32_t numSteps = (uint32_t)reader.get(2);
			if (reader.mFailed || !isInRound())
				return;
			for (uint32_t k = 0; k < numSteps; ++k)
			{
				const uint8_t present = (uint8_t)reader.get(1);
				std::vector<Frame> frames(mRoundPeople.size());
				PlaceNews places[8];
				for (int i = 0; i < 8; ++i)
				{
					if ((present & (1 << i)) == 0)
						continue;
					const Frame frame = getFrame(reader, places[i]);
					if (i < (int)frames.size())
						frames[i] = frame;
				}
				if (reader.mFailed)
					return;
				if (firstTick + k != mNextTick)
					continue;					// We've got that one
				for (size_t i = 0; i < frames.size(); ++i)
				{
					if (present & (1 << i))
						mHeld[i] = getHeld(frames[i].mInput);
					else
						setHeld(frames[i].mInput, mHeld[i]);
					places[i].apply(mPlaces[i]);
					frames[i].mPlace = mPlaces[i];
				}
				mSteps.push_back(std::vector<Frame>());
				mSteps.back().swap(frames);
				++mNextTick;
			}
		}


#if !defined(N3DS_HOST_TEST)
		namespace
		{
			const uint32_t WLAN_COMM_ID = 0x53334e42;		// The same as N3DSNearby's and the others'
			const char PASSPHRASE[] = "Sonic 3 A.I.R. 3DS Eggspionage";
			const uint8_t DATA_CHANNEL = 1;
			const uint32_t SHARED_MEMORY_SIZE = 0x10000;
			const uint32_t RECEIVE_BUFFER_SIZE = 0x8000;
			// Beacon: 0 magic, 4 version, 5 kind, 6 people, 7 playing, 8 the build, 12 the ship's number, 16 name
			const size_t BEACON_SIZE = 48;
			const uint64_t JOIN_TIME = 12 * 1000;
			const uint64_t PACKET_EVERY = 25;
			const uint64_t PACKET_EVERY_IN_LOBBY = 100;

			LightLock gLock;
			bool gLockReady = false;
			Session gSession;					// With the lock, like the next ones
			std::string gProblem;
			std::vector<Ship> gShips;
			uint32_t gJoin = 0;
			bool gIsHost = false;
			std::atomic<LinkState> gState(LinkState::OFF);
			std::atomic<bool> gRunning(false);
			std::atomic<bool> gEnding(false);
			uint64_t gMyId = 0;
			std::string gMyName;
			uint8_t gCharacter = 0;

			void prepare()
			{
				if (!gLockReady)
				{
					LightLock_Init(&gLock);
					gLockReady = true;
				}
			}

			struct Locked
			{
				Locked()  { LightLock_Lock(&gLock); }
				~Locked() { LightLock_Unlock(&gLock); }
			};

			void fail(const std::string& problem)
			{
				RMX_LOG_INFO("Eggspionage: " << problem);
				{
					Locked lock;
					gProblem = problem;
				}
				gState = LinkState::FAILED;
			}

			uint32_t getBuildHash()
			{
				// All of them calculate the same things, which needs the very same build
				uint32_t hash = 2166136261u;
				for (const char* ch = S3AIR_3DS_BUILD_ID; *ch != 0; ++ch)
					hash = (hash ^ (uint8_t)*ch) * 16777619u;
				return hash;
			}

			std::vector<uint8_t> makeBeacon(int people, bool isPlaying, uint32_t number)
			{
				std::vector<uint8_t> beacon(MAGIC, MAGIC + 4);
				beacon.push_back(VERSION);
				beacon.push_back(KIND_SHIP);
				beacon.push_back((uint8_t)people);
				beacon.push_back(isPlaying ? 1 : 0);
				put(beacon, getBuildHash(), 4);
				put(beacon, number, 4);
				beacon.resize(BEACON_SIZE, 0);
				memcpy(&beacon[16], gMyName.data(), std::min<size_t>(gMyName.size(), BEACON_SIZE - 17));
				return beacon;
			}

			// Returns true if it's connected to the wanted one
			bool lookAround(udsBindContext& bindContext, uint32_t join, uint32_t& lastResult)
			{
				const size_t scanBufferSize = 0x4000;
				void* scanBuffer = malloc(scanBufferSize);
				if (nullptr == scanBuffer)
					return false;
				memset(scanBuffer, 0, scanBufferSize);
				udsNetworkScanInfo* networks = nullptr;
				size_t totalNetworks = 0;
				bool joined = false;
				Result result = udsScanBeacons(scanBuffer, scanBufferSize, &networks, &totalNetworks, WLAN_COMM_ID, 0, nullptr, false);
				if (R_FAILED(result))
				{
					lastResult = (uint32_t)result;
					free(scanBuffer);
					svcSleepThread(300 * 1000 * 1000);
					return false;
				}
				std::vector<Ship> ships;
				for (size_t k = 0; k < totalNetworks && !joined; ++k)
				{
					uint8_t beacon[BEACON_SIZE] = { 0 };
					size_t size = 0;
					if (R_FAILED(udsGetNetworkStructApplicationData(&networks[k].network, beacon, sizeof(beacon), &size)) || size < BEACON_SIZE || memcmp(beacon, MAGIC, 4) != 0 || beacon[5] != KIND_SHIP)
						continue;
					Ship ship;
					ship.mPeople = beacon[6];
					ship.mIsPlaying = (beacon[7] != 0);
					ship.mOtherBuild = (beacon[4] != VERSION || (uint32_t)read(&beacon[8], 4) != getBuildHash());
					ship.mNumber = (uint32_t)read(&beacon[12], 4);
					beacon[BEACON_SIZE - 1] = 0;
					for (const uint8_t* ch = &beacon[16]; *ch != 0; ++ch)
						ship.mName += (*ch < 32 || *ch == 127) ? '?' : (char)*ch;
					ships.push_back(ship);
					if (join == 0 || ship.mNumber != join || ship.mOtherBuild)
						continue;
					result = udsConnectNetwork(&networks[k].network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, UDS_BROADCAST_NETWORKNODEID, UDSCONTYPE_Client, DATA_CHANNEL, RECEIVE_BUFFER_SIZE);
					joined = R_SUCCEEDED(result);
					if (!joined)
					{
						lastResult = (uint32_t)result;
						RMX_LOG_INFO("Eggspionage: joining failed with " << rmx::hexString((uint32_t)result, 8));
					}
				}
				free(networks);
				free(scanBuffer);
				std::sort(ships.begin(), ships.end(), [](const Ship& a, const Ship& b) { return a.mNumber < b.mNumber; });
				Locked lock;
				gShips.swap(ships);
				return joined;
			}

			void run()
			{
				const friends::WirelessHold hold;		// Only one can use it at a time
				Result result = (Result)friends::startRadio(SHARED_MEMORY_SIZE);
				if (R_FAILED(result))
				{
					fail(friends::describeProblem((uint32_t)result));
					return;
				}

				udsBindContext bindContext;
				uint32_t lastResult = 0;
				bool connected = false;
				uint32_t number = 0;
				if (gIsHost)
				{
					{
						Locked lock;
						number = gSession.getNumber();
					}
					for (int tries = 0; tries < 5 && !connected && !gEnding; ++tries)
					{
						if (tries > 0)
							svcSleepThread(300 * 1000 * 1000);
						udsNetworkStruct network;
						udsGenerateDefaultNetworkStruct(&network, WLAN_COMM_ID, 0, MAX_HUMANS);
						result = udsCreateNetwork(&network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, DATA_CHANNEL, RECEIVE_BUFFER_SIZE);
						connected = R_SUCCEEDED(result);
						if (!connected)
							lastResult = (uint32_t)result;
					}
				}
				else
				{
					gState = LinkState::SEARCHING;
					uint64_t deadline = 0;
					uint32_t join = 0;
					while (!connected && !gEnding)
					{
						{
							Locked lock;
							if (join != gJoin)
							{
								join = gJoin;
								deadline = friends::getTime() + JOIN_TIME;
							}
						}
						connected = lookAround(bindContext, join, lastResult);
						if (!connected && deadline != 0 && friends::getTime() >= deadline)
							break;
						if (!connected)
							svcSleepThread(150 * 1000 * 1000);
					}
				}
				if (!connected)
				{
					udsExit();
					if (gEnding)
						gState = LinkState::OFF;
					else
						fail((lastResult != 0) ? friends::describeProblem(lastResult) : std::string("That ship isn't there anymore."));
					return;
				}
				RMX_LOG_INFO("Eggspionage: " << (gIsHost ? "opened a ship" : "connected to a ship"));
				if (gIsHost)
					gState = LinkState::CONNECTED;

				std::vector<uint8_t> buffer(UDS_DATAFRAME_MAXSIZE);
				std::vector<uint8_t> lastBeacon;
				const uint64_t start = friends::getTime();
				uint64_t nextPacket = 0;
				uint32_t numSent = 0;
				uint32_t numReceived = 0;
				int goodbyes = 0;
				bool lost = false;
				while (goodbyes < 6 && !lost)
				{
					while (true)
					{
						size_t size = 0;
						u16 sender = 0;
						if (R_FAILED(udsPullPacket(&bindContext, buffer.data(), buffer.size(), &size, &sender)) || size == 0)
							break;
						++numReceived;
						Locked lock;
						gSession.onPacket(buffer.data(), size, friends::getTime());
					}

					const uint64_t now = friends::getTime();
					if (now >= nextPacket)
					{
						std::vector<uint8_t> packet;
						std::vector<uint8_t> beacon;
						{
							Locked lock;
							const uint64_t every = (gSession.isPlaying() || gEnding) ? PACKET_EVERY : PACKET_EVERY_IN_LOBBY;
							nextPacket = std::max(nextPacket + every, now + every / 2);
							if (gEnding)
								gSession.leave();
							packet = gSession.makePacket(now);
							lost = gSession.isLost(now) || (!gIsHost && !gSession.isAboard() && now >= start + JOIN_TIME);
							if (gIsHost)
								beacon = makeBeacon((int)gSession.getPeople().size(), gSession.isPlaying(), number);
							else if (gSession.isAboard() && gState != LinkState::CONNECTED)
								gState = LinkState::CONNECTED;
							for (const std::string& news : gSession.takeNews())
								RMX_LOG_INFO("Eggspionage: " << news);
						}
						if (gIsHost && beacon != lastBeacon)
						{
							udsSetApplicationData(beacon.data(), beacon.size());
							lastBeacon.swap(beacon);
						}
						udsSendTo(UDS_BROADCAST_NETWORKNODEID, DATA_CHANNEL, UDS_SENDFLAG_Default, packet.data(), packet.size());
						++numSent;
						if (gEnding)
							++goodbyes;		// A few of them, some could get lost
					}
					svcSleepThread(4 * 1000 * 1000);
				}
				if (gIsHost)
					udsDestroyNetwork();
				else
					udsDisconnectNetwork();
				udsUnbind(&bindContext);
				udsExit();
				RMX_LOG_INFO("Eggspionage: off the air after " << (uint32_t)((friends::getTime() - start) / 1000) << " s, " << numSent << " packets sent, " << numReceived << " received");
				if (gEnding)
					gState = LinkState::OFF;
				else
					fail("The connection was lost.");
			}

			void threadFunc(void*)
			{
				run();
				gRunning = false;
			}

			void startThread()
			{
				gEnding = false;
				gState = LinkState::STARTING;
				gRunning = true;
				s32 mainPriority = 0x30;
				svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
				const s32 priority = std::min<s32>(mainPriority + 1, 0x3f);
				Thread thread = threadCreate(threadFunc, nullptr, 0x8000, priority, 1, true);
				if (nullptr == thread)
					thread = threadCreate(threadFunc, nullptr, 0x8000, priority, -2, true);
				if (nullptr == thread)
				{
					gRunning = false;
					fail("Couldn't start local wireless.");
				}
			}

			void begin(bool isHost, uint64_t myId, const std::string& myName, uint8_t character, uint32_t number)
			{
				prepare();
				stop();
				Locked lock;
				gIsHost = isHost;
				gMyId = myId;
				gMyName = myName;
				gCharacter = character;
				gJoin = 0;
				gShips.clear();
				gProblem.clear();
				gSession = Session(isHost, myId, myName, number, character);
			}
		}

		void open(uint64_t myId, const std::string& myName, uint8_t character)
		{
			begin(true, myId, myName, character, (uint32_t)svcGetSystemTick() | 1);
			startThread();
		}

		void search(uint64_t myId, const std::string& myName, uint8_t character)
		{
			begin(false, myId, myName, character, 0);
			startThread();
		}

		std::vector<Ship> getShips()
		{
			prepare();
			Locked lock;
			return gShips;
		}

		void join(uint32_t number)
		{
			prepare();
			Locked lock;
			Session session(false, gMyId, gMyName, number, gCharacter);
			session.takeGuestsFrom(gSession);		// Who they know, and who they'd like to be. Otherwise nobody from a mod is allowed on board
			gSession = std::move(session);
			gJoin = number;
			if (gState == LinkState::SEARCHING)
				gState = LinkState::JOINING;
		}

		void end()
		{
			gEnding = true;
		}

		void stop()
		{
			gEnding = true;
			for (int k = 0; k < 1000 && gRunning; ++k)		// Up to 5 seconds
				svcSleepThread(5 * 1000 * 1000);
		}

		LinkState getLinkState()		{ return gState; }
		uint64_t getTime()				{ return friends::getTime(); }

		std::string getProblem()
		{
			prepare();
			Locked lock;
			return gProblem;
		}

		LockedSession::LockedSession()
		{
			prepare();
			LightLock_Lock(&gLock);
		}

		LockedSession::~LockedSession()
		{
			LightLock_Unlock(&gLock);
		}

		Session* LockedSession::operator->()
		{
			return &gSession;
		}
#endif
	}
}

#endif
