/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: friends nearby and what they're playing, by local wireless (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"
#include "oxygen/platform/3ds/N3DSUpdater.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSInternet.h"
#include "oxygen/platform/3ds/N3DSOnline.h"
#include "oxygen/platform/3ds/N3DSHeists.h"
#include "oxygen/platform/3ds/N3DSRaidCrew.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSNearby.h"

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <atomic>


namespace n3ds
{
	namespace friends
	{
		namespace
		{
			// The start is the same as in N3DSNearby's beacons, with a kind of its own, so a single scan finds both:
			// 0 magic, 4 version, 5 kind, 8 ID; then 16 activity, 17 zone, 18 act, 19 characters, 20 medal level,
			// 24 name (31 and a zero), 56 today's team partner, 64 position in the rhythm. Since b119 also: 72 flags (1: live, 2: mods),
			// 74 messages (3 x 14: kind, value, 2 number, 6 whom to), 116 receipts (8 x 4). Since b120: more flags (4: races and pranks, 8: takes
			// pranks), 148 the race sign (phase, act, 2 number, 6 whom to).
			// Since b121: 162 the rings collected. Since b129: a flag (32: takes raids), 166 the score of the heist of the day, 170 its date
			// Since b131: 73 and 172 the team's progress. Since b132: 6 the pet. Since b134: 22 and 68 the colors of a mod's character
			// (one and two of 2 bytes each), 178 which one it is (3) and its name (12)
			const uint8_t MAGIC[4] = { 'S', '3', 'N', 'B' };
			const uint8_t VERSION = 1;
			const uint8_t KIND_NOTE = 3;
			const uint8_t KIND_PAGE = 5;		// Only the start of the rest, then up to 180 bytes with their length in 6
			const uint8_t KIND_RACE = 4;		// N3DSRace's: like N3DSNearby's, and 56 the race's number
			const size_t NEARBY_SIZE = 56;		// Of N3DSNearby's
			const size_t RACE_SIZE = 60;

			void put(uint8_t* data, uint64_t value, int bytes)	{ for (int k = 0; k < bytes; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			uint64_t read(const uint8_t* data, int bytes)		{ uint64_t value = 0; for (int k = 0; k < bytes; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			std::string readName(const uint8_t* data)
			{
				// It comes from outside: only complete UTF-8 without control characters, and never empty
				std::string name;
				for (size_t k = 0; k < 31 && data[k] != 0; )
				{
					const uint8_t first = data[k];
					const size_t length = (first < 0x80) ? 1 : (first >= 0xc2 && first < 0xe0) ? 2 : (first >= 0xe0 && first < 0xf0) ? 3 : (first >= 0xf0 && first < 0xf5) ? 4 : 0;
					bool valid = (length > 0 && k + length <= 31 && first >= 0x20 && first != 0x7f);
					for (size_t i = 1; i < length && valid; ++i)
						valid = ((data[k + i] & 0xc0) == 0x80);
					if (!valid)
					{
						++k;
						continue;
					}
					name.append((const char*)&data[k], length);
					k += length;
				}
				return (name.find_first_not_of(' ') == std::string::npos) ? std::string("A player") : name;
			}
		}


		std::vector<uint8_t> makeNote(const Note& note)
		{
			std::vector<uint8_t> data(NOTE_SIZE, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			data[5] = KIND_NOTE;
			put(&data[6], note.mPet, 2);
			put(&data[8], note.mId, 8);
			data[16] = (uint8_t)note.mActivity;
			data[17] = (note.mActivity == Activity::MENU) ? (uint8_t)note.mPlace : note.mZone;
			data[18] = note.mAct;
			data[19] = note.mCharacters;
			put(&data[20], note.mMedalLevel, 2);
			memcpy(&data[24], note.mName.data(), std::min<size_t>(note.mName.size(), 31));
			put(&data[56], note.mTeamPartner, 8);
			put(&data[64], note.mRhythm, 4);
			data[72] = (note.mLive ? 1 : 0) | (note.mHasMods ? 2 : 0) | (note.mCanRace ? 4 : 0) | (note.mTakesPranks ? 8 : 0) | (note.mTakesWarps ? 16 : 0) | (note.mTakesRaids ? 32 : 0) | (note.mKnowsMorePranks ? 64 : 0) | (note.mKnowsBossPranks ? 128 : 0);
			for (size_t k = 0; k < std::min(note.mMessages.size(), MAX_MESSAGES); ++k)
			{
				const Message& message = note.mMessages[k];
				uint8_t* out = &data[74 + k * 14];
				out[0] = (uint8_t)message.mKind;
				out[1] = message.mValue;
				put(&out[2], message.mNumber, 4);
				put(&out[6], message.mTo, 8);
			}
			for (size_t k = 0; k < std::min(note.mReceipts.size(), MAX_RECEIPTS); ++k)
				put(&data[116 + k * 4], note.mReceipts[k], 4);
			data[148] = (uint8_t)note.mRace.mPhase;
			data[149] = note.mRace.mAct;
			put(&data[150], note.mRace.mNumber, 4);
			put(&data[154], note.mRace.mTo, 8);
			put(&data[162], note.mRings, 4);
			put(&data[166], note.mDailyScore, 4);
			put(&data[170], note.mDailyDate, 2);
			data[73] = note.mTeamDay;
			for (int k = 0; k < 3; ++k)
				put(&data[172 + k * 2], note.mTeamProgress[k], 2);
			data[193] = (note.mKnowsPartners ? 1 : 0) | (note.mKnowsPrankNews ? 2 : 0) | (note.mKnowsMoreJobs ? 4 : 0) | (note.mKnowsGolden ? 8 : 0) | (note.mKnowsMischief ? 16 : 0) | (note.mKnowsWawario ? 32 : 0) | (note.mKnowsKick ? 64 : 0) | (note.mKnowsWawarioBoss ? 128 : 0);
			put(&data[194], note.mBuild, 2);
			if (note.mLook.isSet())
			{
				uint8_t colors[Look::PACKED_COLORS_SIZE];
				note.mLook.packColors(colors);
				memcpy(&data[22], &colors[0], 2);
				memcpy(&data[68], &colors[2], 4);
				note.mLook.packName(&data[178]);
			}
			return data;
		}

		std::vector<uint8_t> makePage(uint64_t id, const std::vector<uint8_t>& page)
		{
			std::vector<uint8_t> data(16, 0);
			memcpy(&data[0], MAGIC, 4);
			data[4] = VERSION;
			data[5] = KIND_PAGE;
			data[6] = (uint8_t)std::min(page.size(), MAX_PAGE_SIZE);
			put(&data[8], id, 8);
			data.insert(data.end(), page.begin(), page.begin() + (ptrdiff_t)data[6]);
			data.resize(NOTE_SIZE, 0);
			return data;
		}

		bool readPage(const uint8_t* data, size_t size, uint64_t& outId, std::vector<uint8_t>& outData)
		{
			if (size < 17 || memcmp(data, MAGIC, 4) != 0 || data[4] != VERSION || data[5] != KIND_PAGE || data[6] == 0 || data[6] > MAX_PAGE_SIZE || (size_t)data[6] + 16 > size)
				return false;
			outId = read(&data[8], 8);
			outData.assign(&data[16], &data[16] + data[6]);
			return (outId != 0);
		}


		bool readNote(const uint8_t* data, size_t size, Note& outNote)
		{
			if (size < NEARBY_SIZE || memcmp(data, MAGIC, 4) != 0 || data[4] != VERSION)
				return false;
			Note note;
			note.mId = read(&data[8], 8);
			note.mName = readName(&data[24]);
			if (note.mId == 0)
				return false;
			if (data[5] == KIND_NOTE)
			{
				if (size < OLD_NOTE_SIZE || data[16] >= (uint8_t)Activity::_NUM)
					return false;
				note.mActivity = (Activity)data[16];
				if (note.mActivity == Activity::MENU)
					note.mPlace = (data[17] < (uint8_t)Place::_NUM) ? (Place)data[17] : Place::NONE;
				else
					note.mZone = data[17];
				note.mAct = data[18];
				note.mCharacters = data[19];
				note.mMedalLevel = (uint16_t)read(&data[20], 2);
				note.mTeamPartner = read(&data[56], 8);
				note.mRhythm = (uint32_t)read(&data[64], 4);
				note.mHasRhythm = (note.mRhythm < Rhythm::PERIOD);
				if (size >= B119_NOTE_SIZE)
				{
					note.mTakesMessages = true;
					note.mLive = (data[72] & 1) != 0;
					note.mHasMods = (data[72] & 2) != 0;
					for (size_t k = 0; k < MAX_MESSAGES; ++k)
					{
						const uint8_t* in = &data[74 + k * 14];
						Message message;
						message.mKind = (Message::Kind)in[0];
						message.mValue = in[1];
						message.mNumber = (uint32_t)read(&in[2], 4);
						message.mTo = read(&in[6], 8);
						int squad[heists::SQUAD_SIZE];
						raids::Crew crew;
						uint8_t prank = 0;
						PrankResult prankResult = PrankResult::CAUGHT;
						// Nothing this build doesn't know
						const bool valid = (message.mKind == Message::Kind::EMOTE) ? (message.mValue < NUM_EMOTES) :
										   (message.mKind == Message::Kind::GIFT) ? (message.mValue < NUM_GIFTS && message.mTo != 0) :
										   (message.mKind == Message::Kind::PRANK) ? (message.mValue < NUM_PRANKS && message.mTo != 0) :
										   (message.mKind == Message::Kind::RAID) ? ((heists::readSquad(message.mValue, squad) || raids::unpack(message.mValue, message.mNumber, crew)) && message.mTo != 0) :
										   (message.mKind == Message::Kind::RAID_RESULT) ? (heists::isRaidResult(message.mValue) && message.mTo != 0) :
										   (message.mKind == Message::Kind::PRANK_NEWS) ? (readPrankNews(message.mValue, prank, prankResult) && message.mTo != 0) : false;
						if (valid && message.mNumber != 0)
							note.mMessages.push_back(message);
					}
					for (size_t k = 0; k < MAX_RECEIPTS; ++k)
					{
						const uint32_t number = (uint32_t)read(&data[116 + k * 4], 4);
						if (number != 0)
							note.mReceipts.push_back(number);
					}
				}
				if (size >= NOTE_SIZE)
					note.mBuild = (uint16_t)read(&data[194], 2);
				if (size >= B145_NOTE_SIZE)
				{
					note.mKnowsPartners = (data[193] & 1) != 0;
					note.mKnowsMoreJobs = (data[193] & 4) != 0;
					note.mKnowsGolden = (data[193] & 8) != 0;
					note.mKnowsMischief = (data[193] & 16) != 0;
					note.mKnowsWawario = (data[193] & 32) != 0;
					note.mKnowsKick = (data[193] & 64) != 0;
					note.mKnowsWawarioBoss = (data[193] & 128) != 0;
					note.mKnowsPrankNews = (data[193] & 2) != 0;
				}
				if (size >= B141_NOTE_SIZE)
				{
					uint8_t colors[Look::PACKED_COLORS_SIZE];
					memcpy(&colors[0], &data[22], 2);
					memcpy(&colors[2], &data[68], 4);
					note.mLook = Look::unpack(&data[178], colors);
				}
				if (size >= B133_NOTE_SIZE)
				{
					note.mTeamDay = data[73];
					note.mPet = (uint16_t)read(&data[6], 2);
					for (int k = 0; k < 3; ++k)
						note.mTeamProgress[k] = (uint16_t)read(&data[172 + k * 2], 2);
				}
				if (size >= B130_NOTE_SIZE)
				{
					note.mTakesRaids = (data[72] & 32) != 0;
					note.mDailyScore = (uint32_t)read(&data[166], 4);
					note.mDailyDate = (uint16_t)read(&data[170], 2);
				}
				if (size >= B121_NOTE_SIZE)
				{
					note.mHasBank = true;
					note.mRings = (uint32_t)read(&data[162], 4);
				}
				if (size >= B120_NOTE_SIZE && (data[72] & 4) != 0)
				{
					note.mCanRace = true;
					note.mTakesPranks = (data[72] & 8) != 0;
					note.mTakesWarps = (data[72] & 16) != 0;
					note.mKnowsMorePranks = (data[72] & 64) != 0;
					note.mKnowsBossPranks = (data[72] & 128) != 0;
					if (data[148] < (uint8_t)racetalk::Sign::Phase::HOST)
					{
						note.mRace.mPhase = (racetalk::Sign::Phase)data[148];
						note.mRace.mAct = data[149];
						note.mRace.mNumber = (uint32_t)read(&data[150], 4);
						note.mRace.mTo = read(&data[154], 8);
					}
				}
			}
			else if (data[5] == (uint8_t)nearby::Kind::GHOST || data[5] == (uint8_t)nearby::Kind::TEAM)
			{
				note.mActivity = (data[5] == (uint8_t)nearby::Kind::GHOST) ? Activity::SWAPPING_GHOSTS : Activity::FINDING_TEAM;
				note.mTeamPartner = read(&data[16], 8);
			}
			else if (data[5] == KIND_RACE && size >= RACE_SIZE)
			{
				note.mActivity = Activity::RACING;
				note.mCanRace = true;
				note.mRace.mPhase = racetalk::Sign::Phase::HOST;
				note.mRace.mTo = read(&data[16], 8);
				note.mRace.mNumber = (uint32_t)read(&data[56], 4);
			}
			else
			{
				return false;
			}
			outNote = note;
			return true;
		}


		// Races take a lot more than a note now and then. "mCanRace" has to stay on the way, though: in a note, it also says that the pranks' part is there
		Note toOnlineNote(const Note& note)
		{
			Note result = note;
			result.mCanRace = true;
			result.mRace = racetalk::Sign();
			result.mRhythm = 0;
			return result;
		}

		Note fromOnlineNote(const Note& note)
		{
			Note result = note;
			result.mCanRace = false;
			result.mRace = racetalk::Sign();
			return result;
		}


		uint32_t Rhythm::getPosition(uint64_t clock) const
		{
			return (uint32_t)((clock + mOffset) % PERIOD);
		}

		bool Rhythm::isOnAir(uint64_t clock, bool someoneNearby) const
		{
			return (getPosition(clock) < ON_AIR) || (someoneNearby && getPosition(clock) % QUICK_PERIOD < QUICK_ON_AIR) || (clock < mOldUntil && (clock + mOldOffset) % PERIOD < ON_AIR);
		}

		void Rhythm::onNote(uint64_t myId, const Note& note, uint64_t clock)
		{
			// The lowest ID sets the rhythm. One that's gone for a while doesn't any more
			if (!note.mHasRhythm || note.mId >= myId)
				return;
			const bool leaderGone = (mLeader == 0 || clock < mLeaderSeen || clock > mLeaderSeen + List::NEARBY_TIME * 2);
			if (note.mId > mLeader && !leaderGone)
				return;
			mLeader = note.mId;
			mLeaderSeen = clock;
			const uint32_t offset = (uint32_t)((note.mRhythm + PERIOD - (uint32_t)(clock % PERIOD)) % PERIOD);
			const uint32_t change = (offset + PERIOD - mOffset) % PERIOD;
			if (change > 3000 && change < PERIOD - 3000)
			{
				mOldOffset = mOffset;
				mOldUntil = clock + PERIOD * 5 / 2;
			}
			mOffset = offset;
		}


		bool List::onNote(const Note& note, uint64_t now, bool live, bool online)
		{
			const uint64_t nearbyTime = (!online && needsInternet(note.mPlace)) ? AWAY_TIME : (live && note.mLive) ? NEARBY_TIME_LIVE : NEARBY_TIME;
			for (Friend& other : mFriends)
			{
				if (other.mNote.mId != note.mId)
					continue;
				const bool wasAway = !isNearby(other, now);
				const Note before = other.mNote;
				other.mNote = note;
				if (note.mActivity == Activity::SWAPPING_GHOSTS || note.mActivity == Activity::FINDING_TEAM || note.mActivity == Activity::RACING)
				{
					other.mNote.mMedalLevel = before.mMedalLevel;		// Not in those beacons
					other.mNote.mCharacters = before.mCharacters;
					other.mNote.mLook = before.mLook;
					if (note.mActivity != Activity::FINDING_TEAM)
						other.mNote.mTeamPartner = before.mTeamPartner;
					other.mNote.mTakesMessages = before.mTakesMessages;
					other.mNote.mCanRace = before.mCanRace;
					other.mNote.mTakesPranks = before.mTakesPranks;
					other.mNote.mTakesWarps = before.mTakesWarps;
					other.mNote.mKnowsMorePranks = before.mKnowsMorePranks;
					other.mNote.mKnowsBossPranks = before.mKnowsBossPranks;
					other.mNote.mKnowsPartners = before.mKnowsPartners;
					other.mNote.mKnowsMoreJobs = before.mKnowsMoreJobs;
					other.mNote.mKnowsGolden = before.mKnowsGolden;
					other.mNote.mKnowsMischief = before.mKnowsMischief;
					other.mNote.mKnowsWawario = before.mKnowsWawario;
					other.mNote.mKnowsKick = before.mKnowsKick;
					other.mNote.mKnowsWawarioBoss = before.mKnowsWawarioBoss;
					other.mNote.mKnowsPrankNews = before.mKnowsPrankNews;
					other.mNote.mBuild = before.mBuild;
					other.mNote.mTakesRaids = before.mTakesRaids;
					other.mNote.mDailyScore = before.mDailyScore;
					other.mNote.mDailyDate = before.mDailyDate;
				}
				other.mLastSeen = now;
				other.mNearbyTime = nearbyTime;
				return wasAway;
			}

			if (mFriends.size() >= MAX_FRIENDS)
			{
				// The one not seen for the longest makes room
				size_t oldest = 0;
				for (size_t k = 1; k < mFriends.size(); ++k)
				{
					if (mFriends[k].mLastSeen < mFriends[oldest].mLastSeen)
						oldest = k;
				}
				mFriends.erase(mFriends.begin() + oldest);
			}
			Friend other;
			other.mNote = note;
			other.mLastSeen = now;
			other.mNearbyTime = nearbyTime;
			mFriends.push_back(other);
			return true;
		}

		void List::update(uint64_t now)
		{
			mFriends.erase(std::remove_if(mFriends.begin(), mFriends.end(), [now](const Friend& other) { return now >= other.mLastSeen + FORGET_TIME; }), mFriends.end());
			// In the order they came, so nobody jumps around under the cursor; only the ones who left go to the end
			std::stable_sort(mFriends.begin(), mFriends.end(), [now](const Friend& a, const Friend& b) { return isNearby(a, now) && !isNearby(b, now); });
		}

		std::vector<uint8_t> List::save(uint64_t now, uint64_t clock) const
		{
			std::vector<uint8_t> data = { 'S', '3', 'F', 'S' };
			for (const Friend& other : mFriends)
			{
				Note note = other.mNote;
				note.mMessages.clear();			// Those were for back then
				note.mReceipts.clear();
				note.mRace = racetalk::Sign();
				const std::vector<uint8_t> bytes = makeNote(note);
				const size_t start = data.size();
				data.resize(start + 10);
				put(&data[start], clock - std::min(clock, now - std::min(now, other.mLastSeen)), 8);
				put(&data[start + 8], bytes.size(), 2);
				data.insert(data.end(), bytes.begin(), bytes.end());
			}
			return data;
		}

		void List::load(const std::vector<uint8_t>& data, uint64_t now, uint64_t clock)
		{
			if (data.size() < 4 || memcmp(data.data(), "S3FS", 4) != 0)
				return;
			size_t position = 4;
			while (position + 10 <= data.size() && mFriends.size() < MAX_FRIENDS)
			{
				uint64_t seen = read(&data[position], 8);
				if (seen > clock && seen - clock < CLOCK_SLACK)
					seen = clock;		// Somebody set the clock back a bit
				const size_t size = (size_t)read(&data[position + 8], 2);
				position += 10;
				if (position + size > data.size())
					break;
				Friend other;
				const bool good = readNote(&data[position], size, other.mNote);
				position += size;
				if (!good || seen > clock || clock - seen >= FORGET_TIME || clock - seen > now)
					continue;
				if (std::any_of(mFriends.begin(), mFriends.end(), [&other](const Friend& known) { return known.mNote.mId == other.mNote.mId; }))
					continue;
				other.mLastSeen = now - (clock - seen);
				mFriends.push_back(other);
			}
		}


		bool Mailbox::send(Message::Kind kind, uint8_t value, uint64_t to, uint32_t number, uint64_t now)
		{
			Outgoing outgoing;
			outgoing.mMessage.mKind = kind;
			outgoing.mMessage.mValue = value;
			outgoing.mMessage.mTo = to;
			outgoing.mMessage.mNumber = (number == 0) ? 1 : number;
			outgoing.mSent = now;
			if (kind == Message::Kind::EMOTE)
			{
				if (now < mNextEmote)
					return false;
				mNextEmote = now + EMOTE_PAUSE;
				// Only the latest one counts, so there's always room for it
				mOutbox.erase(std::remove_if(mOutbox.begin(), mOutbox.end(), [](const Outgoing& other) { return other.mMessage.mKind == Message::Kind::EMOTE; }), mOutbox.end());
				mOutbox.insert(mOutbox.begin(), outgoing);
				return true;
			}
			const size_t numForOne = (size_t)std::count_if(mOutbox.begin(), mOutbox.end(), [to](const Outgoing& other) { return other.mMessage.mKind != Message::Kind::EMOTE && other.mMessage.mTo == to; });
			if (kind == Message::Kind::NONE || to == 0 || numForOne >= MAX_FOR_ONE || mOutbox.size() >= MAX_ON_THEIR_WAY || getWait(kind, to, now, value) > 0)
				return false;
			mOutbox.push_back(outgoing);
			if (getPause(kind, value, value) > 0)
				mLastSent.push_back(LastSent { kind, value, to, now });
			return true;
		}

		std::vector<Message> Mailbox::cancelPranks()
		{
			std::vector<Message> canceled;
			for (const Outgoing& outgoing : mOutbox)
			{
				if (outgoing.mMessage.mKind != Message::Kind::PRANK)
					continue;
				canceled.push_back(outgoing.mMessage);
				mLastSent.erase(std::remove_if(mLastSent.begin(), mLastSent.end(), [&outgoing](const LastSent& sent) { return sent.mKind == Message::Kind::PRANK && sent.mTo == outgoing.mMessage.mTo && sent.mValue == outgoing.mMessage.mValue; }), mLastSent.end());
			}
			mOutbox.erase(std::remove_if(mOutbox.begin(), mOutbox.end(), [](const Outgoing& outgoing) { return outgoing.mMessage.mKind == Message::Kind::PRANK; }), mOutbox.end());
			return canceled;
		}

		uint64_t Mailbox::getPause(Message::Kind kind, uint8_t sent, uint8_t next)
		{
			if (kind == Message::Kind::PRANK && sent == PRANK_BANISH && next == PRANK_BANISH)
				return BANISH_PAUSE;
			if (kind == Message::Kind::PRANK && (sent == PRANK_BANISH || sent == PRANK_WARP))
				return BIG_PRANK_PAUSE;
			return (kind == Message::Kind::PRANK) ? PRANK_PAUSE : (kind == Message::Kind::RAID) ? RAID_PAUSE : (kind == Message::Kind::RAID_RESULT || kind == Message::Kind::PRANK_NEWS) ? 0 : GIFT_PAUSE;
		}

		uint64_t Mailbox::getWait(Message::Kind kind, uint64_t to, uint64_t now, uint8_t value) const
		{
			uint64_t wait = 0;
			for (const LastSent& sent : mLastSent)
			{
				const uint64_t until = sent.mTime + getPause(kind, sent.mValue, value);
				if (sent.mKind == kind && sent.mTo == to && now < until)
					wait = std::max(wait, until - now);
			}
			return wait;
		}

		void Mailbox::onNote(uint64_t myId, const Note& note, uint64_t now)
		{
			// What the other one got from here
			for (size_t k = 0; k < mOutbox.size(); )
			{
				Outgoing& outgoing = mOutbox[k];
				const bool got = std::find(note.mReceipts.begin(), note.mReceipts.end(), outgoing.mMessage.mNumber) != note.mReceipts.end();
				if (got && std::find(outgoing.mGotBy.begin(), outgoing.mGotBy.end(), note.mId) == outgoing.mGotBy.end())
				{
					outgoing.mGotBy.push_back(note.mId);
					Delivery delivery;
					delivery.mMessage = outgoing.mMessage;
					delivery.mBy = note.mId;
					delivery.mArrived = true;
					mDeliveries.push_back(delivery);
					if (outgoing.mMessage.mTo != 0)
					{
						mOutbox.erase(mOutbox.begin() + k);
						continue;
					}
				}
				++k;
			}

			// What's new for this console
			for (const Message& message : note.mMessages)
			{
				if (message.mTo != myId && message.mTo != 0)
					continue;
				const bool known = std::find(mKnown.begin(), mKnown.end(), message.mNumber) != mKnown.end();
				if (!known && mReceived.size() >= MAX_WAITING)
					continue;		// No receipt then, so it comes again
				// Once more if it's known: the receipt didn't get there yet
				mReceipts.erase(std::remove(mReceipts.begin(), mReceipts.end(), message.mNumber), mReceipts.end());
				mReceipts.push_back(message.mNumber);
				if (mReceipts.size() > MAX_RECEIPTS)
					mReceipts.erase(mReceipts.begin());
				if (known)
					continue;
				mKnown.push_back(message.mNumber);
				if (mKnown.size() > 64)
					mKnown.erase(mKnown.begin());
				Received received;
				received.mMessage = message;
				received.mFrom = note.mId;
				received.mName = note.mName;
				received.mCharacters = note.mCharacters;
				received.mLook = note.mLook;
				mReceived.push_back(received);
			}
			(void)now;
		}

		void Mailbox::update(uint64_t now)
		{
			for (size_t k = 0; k < mOutbox.size(); )
			{
				const Outgoing& outgoing = mOutbox[k];
				const bool forOne = (outgoing.mMessage.mKind != Message::Kind::EMOTE);
				if (now < outgoing.mSent + (forOne ? GIFT_TIME : EMOTE_TIME))
				{
					++k;
					continue;
				}
				if (forOne)
				{
					// It didn't get there, so it doesn't count, and the next one can go out right away
					const Message& lost = outgoing.mMessage;
					const uint64_t sent = outgoing.mSent;
					mLastSent.erase(std::remove_if(mLastSent.begin(), mLastSent.end(), [&](const LastSent& other) { return other.mKind == lost.mKind && other.mValue == lost.mValue && other.mTo == lost.mTo && other.mTime == sent; }), mLastSent.end());
					Delivery delivery;
					delivery.mMessage = outgoing.mMessage;
					delivery.mBy = outgoing.mMessage.mTo;
					mDeliveries.push_back(delivery);
				}
				mOutbox.erase(mOutbox.begin() + k);
			}
			mLastSent.erase(std::remove_if(mLastSent.begin(), mLastSent.end(), [now](const LastSent& sent) { return now >= sent.mTime + getPause(sent.mKind, sent.mValue, sent.mValue); }), mLastSent.end());
		}

		void Mailbox::addTo(Note& mine) const
		{
			// The emote is always the first one. Everything else takes turns if there's a lot of it, so nothing has to wait for somebody who's gone
			const size_t numEmotes = (!mOutbox.empty() && mOutbox[0].mMessage.mKind == Message::Kind::EMOTE) ? 1 : 0;
			const size_t numOthers = mOutbox.size() - numEmotes;
			const size_t numPlaces = std::min(numOthers, MAX_MESSAGES - numEmotes);
			if (numEmotes > 0)
				mine.mMessages.push_back(mOutbox[0].mMessage);
			for (size_t k = 0; k < numPlaces; ++k)
				mine.mMessages.push_back(mOutbox[numEmotes + ((numOthers > numPlaces) ? (mTurn + k) : k) % numOthers].mMessage);
			mine.mReceipts = mReceipts;
		}

		bool Mailbox::isWaitingForReceipt() const
		{
			return std::any_of(mOutbox.begin(), mOutbox.end(), [](const Outgoing& other) { return other.mMessage.mKind != Message::Kind::EMOTE; });
		}

		bool Mailbox::takeReceived(Received& outReceived)
		{
			if (mReceived.empty())
				return false;
			outReceived = mReceived.front();
			mReceived.erase(mReceived.begin());
			return true;
		}

		bool Mailbox::takeDelivery(Delivery& outDelivery)
		{
			if (mDeliveries.empty())
				return false;
			outDelivery = mDeliveries.front();
			mDeliveries.erase(mDeliveries.begin());
			return true;
		}


		const char* describePlace(Place place)
		{
			switch (place)
			{
				case Place::MODS:			return "In the Mods menu";
				case Place::MOD_BROWSER:	return "Browsing mods";
				case Place::MOD_DOWNLOAD:	return "Downloading mods";
				case Place::UPDATE:			return "Getting an update";
				case Place::QUIZ:			return "In Robotnik's Quiz";
				case Place::VAULT_DEFENSE:	return "Defending their vault";
				case Place::SPYGAME:		return "In Eggspionage";
				case Place::HIDE_AND_SEEK:	return "Playing hide and seek";
				default:					return "";
			}
		}

		uint8_t packRound(Round round, int map)
		{
			return (uint8_t)((int)round << 4 | ((map < 0 || map > 14) ? 0 : (map + 1)));
		}

		std::string describePlace(const Note& note)
		{
			if (note.mPlace != Place::SPYGAME && note.mPlace != Place::HIDE_AND_SEEK)
				return describePlace(note.mPlace);
			const bool isHunt = (note.mPlace == Place::HIDE_AND_SEEK);
			const int map = (note.mAct & 15) - 1;
			const std::string where = (map >= 0 && map < spygame::NUM_MAPS) ? (std::string(": ") + spygame::getMap(map).mName) : std::string();
			static const char* const TEXTS[2][4] = { { "Eggspionage: in the lobby", "Eggspionage", "Eggspionage: in a MEETING", "Eggspionage: round over" },
													 { "Hide & seek: in the lobby", "Hide & seek", "Hide & seek", "Hide & seek: round over" } };
			const int round = (note.mAct >> 4) & 3;
			return TEXTS[isHunt ? 1 : 0][round] + ((round == 1 || (isHunt && round == 2)) ? where : std::string());
		}

#if !defined(N3DS_HOST_TEST)
		namespace
		{
			const uint32_t WLAN_COMM_ID = 0x53334e42;		// The same as N3DSNearby's
			const char PASSPHRASE[] = "Sonic 3 A.I.R. 3DS notes, nobody joins";
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_friends.txt";
			const uint32_t SHARED_MEMORY_SIZE = 0x3000;		// Hardly any data arrives
			const uint32_t RECEIVE_BUFFER_SIZE = 0x1000;

			LightLock gLock;
			bool gLockReady = false;
			Note gMine;						// These five with the lock
			List gList;
			Rhythm gRhythm;
			Mailbox gMailbox;
			racetalk::Talk gTalk;

			bool gSettingsLoaded = false;
			std::atomic<Visibility> gVisibility(Visibility::OFF);
			std::atomic<bool> gWelcomePranks(true);
			int gGearTheme = 0;
			std::atomic<bool> gExtrasOn(true);		// All of the 3DS extras can be switched off
			std::atomic<bool> gGearOpen(false);
			uint64_t gTalkingUntil = 0;		// With the lock: on the air until then
			std::atomic<bool> gPageOpen(false);
			std::atomic<bool> gBlocked(true);
			std::atomic<bool> gSuspended(false);		// HOME menu, or the lid is closed
			std::atomic<bool> gExit(false);
			std::atomic<bool> gThreadRunning(false);
			std::atomic<bool> gRadioOn(false);
			std::atomic<bool> gUnavailable(false);
			std::atomic<bool> gInternetOpen(true);		// Until the main thread says something else
			std::atomic<uint32_t> gLastResult(0);		// Of what failed last
			std::atomic<int> gHolds(0);

			// The pages of N3DSFlickbook, also with the lock
			std::vector<std::vector<uint8_t>> gPages;
			std::vector<Page> gReceivedPages;
			size_t gNextPage = 0;
			uint32_t gPageCounter = 0;
			uint64_t gPagesFreshUntil = 0;

			// With the lock. Empty if it's time for a note: whatever is on its way to somebody goes first
			std::vector<uint8_t> pickPage()
			{
				if (gPages.empty() || gMine.mId == 0 || gMailbox.isBusy() || getTime() < gTalkingUntil || needsInternet(gMine.mPlace))
					return std::vector<uint8_t>();
				bool isAnyone = false;
				for (const Friend& other : gList.getFriends())
					isAnyone = isAnyone || (List::isNearby(other, getTime()) && (other.mNote.mBuild == 0 || other.mNote.mBuild >= 172));
				if (!isAnyone)
					return std::vector<uint8_t>();
				// Every now and then, and more often if there's something new. Not regularly: others could always come by in between
				gPageCounter = gPageCounter * 1103515245u + 12345u;
				if ((gPageCounter >> 16) % ((getTime() < gPagesFreshUntil) ? 2 : 6) != 0)
					return std::vector<uint8_t>();
				gNextPage = (gNextPage + 1) % gPages.size();
				return makePage(gMine.mId, gPages[gNextPage]);
			}

			void onPage(uint64_t id, const std::vector<uint8_t>& data)
			{
				if (id == gMine.mId || gReceivedPages.size() >= 16)
					return;
				for (const Friend& other : gList.getFriends())
				{
					if (other.mNote.mId != id)
						continue;
					Page page;
					page.mId = id;
					page.mName = other.mNote.mName;
					page.mCharacters = other.mNote.mCharacters;
					page.mData = data;
					gReceivedPages.push_back(page);
					return;
				}
			}

			std::atomic<int> gNumCalls(0);				// For the report: how often this console told about itself, listened, and heard someone
			std::atomic<int> gNumScans(0);
			std::atomic<int> gNumHeard(0);
			std::atomic<uint64_t> gLastHeard(0);

			// Listening once only catches a signal or two from each channel. That's enough in the same room, but from the next one, many of them get
			// lost: then it's a few times in a row
			const int MOST_SCANS = 3;
			const uint64_t WELL_HEARD_TIME = 8 * 1000;
			const uint64_t LOST_TIME = 10 * 60 * 1000;		// Keeps trying harder for that long after someone was there
			const uint32_t MODULE_NOT_RUNNING = 0xd8000bad;		// Not one of the system's own results
			const uint32_t ALREADY_IN_USE = 0xe06113f9;			// "Already initialized", though not by this game: something else keeps the wireless for itself, like
																// a plugin that's online, or Rosalina's debugger (https://github.com/LumaTeam/Luma3DS/issues/2180)
			std::atomic<int> gNumRescues(0);			// How often it took a "freeWireless" to get going
			std::atomic<int> gOwnerState(-1);			// Who had it: the network daemon's exclusive state, and the state of the Internet connection
			std::atomic<int> gOwnerWifi(-1);
			std::atomic<bool> gRefresh(false);
			bool gSeenLoaded = false;
			const char* const SEEN_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_friends_seen.bin";
			std::atomic<bool> gSwitchedOffAndOn(false);
			std::atomic<int> gNumRefusals(0);			// How often not even that helped
			std::atomic<uint64_t> gInternetClosedAt(0);	// This game's own connection: the 3DS needs a moment to hang up
			const uint64_t HANG_UP_TIME = 2500;
			aptHookCookie gAptHookCookie;

			struct Locked
			{
				Locked()  { LightLock_Lock(&gLock); }
				~Locked() { LightLock_Unlock(&gLock); }
			};

			void onAptEvent(APT_HookType hook, void*)
			{
				if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP)
					gSuspended = true;
				else if (hook == APTHOOK_ONRESTORE || hook == APTHOOK_ONWAKEUP)
					gSuspended = false;
				else if (hook == APTHOOK_ONEXIT)
					gExit = true;
			}

			void releaseStuckSession()
			{
				// Only while this game has no session of its own. That's what "udsExit" sends as well, just without the bookkeeping around it
				Handle service = 0;
				if (R_FAILED(srvGetServiceHandle(&service, "nwm::UDS")))
					return;
				u32* commands = getThreadCommandBuffer();
				commands[0] = IPC_MakeHeader(0x3, 0, 0);		// Shutdown
				const Result result = svcSendSyncRequest(service);
				RMX_LOG_INFO("Wireless: it's in use already, ending that: " << rmx::hexString((uint32_t)(R_FAILED(result) ? result : commands[1]), 8));
				svcCloseHandle(service);
			}

			inline bool isRegistered(const char* service)
			{
				bool registered = false;
				return R_SUCCEEDED(srvIsServiceRegistered(&registered, service)) && registered;
			}

			void waitUnlessExit(int milliseconds, bool (*isStillWanted)() = nullptr)
			{
				for (; milliseconds > 0 && !gExit && (nullptr == isStillWanted || isStillWanted()); milliseconds -= 50)
					svcSleepThread(50 * 1000 * 1000);
			}

			// Between asking for the wireless and getting it, whatever the 3DS does in the background must not go online again: that's where it
			// was lost. Only for that moment; the local wireless keeps them off by itself afterwards
			struct QuietBackground
			{
				QuietBackground()
				{
					mOpen = R_SUCCEEDED(ndmuInit());
					if (!mOpen)
						return;
					const Result first = NDMU_SuspendScheduler(1);
					const Result second = NDMU_SuspendDaemons(NDM_DAEMON_MASK_ALL);
					mScheduler = R_SUCCEEDED(first);
					mDaemons = R_SUCCEEDED(second);
					RMX_LOG_INFO("Wireless: background off, " << rmx::hexString((uint32_t)first, 8) << " " << rmx::hexString((uint32_t)second, 8));
				}

				~QuietBackground()
				{
					if (!mOpen)
						return;
					if (mDaemons)
						NDMU_ResumeDaemons(NDM_DAEMON_MASK_ALL);
					if (mScheduler)
						NDMU_ResumeScheduler();
					ndmuExit();
				}

				bool mOpen = false;
				bool mScheduler = false;
				bool mDaemons = false;
			};

			void noteOwner()		// For the report
			{
				ndmExclusiveState state = NDM_EXCLUSIVE_STATE_NONE;
				if (R_SUCCEEDED(ndmuInit()))
				{
					if (R_SUCCEEDED(NDMU_GetExclusiveState(&state)))
						gOwnerState = (int)state;
					ndmuExit();
				}
				u32 wifi = 0;
				if (isRegistered("ac:u") && R_SUCCEEDED(acInit()))
				{
					if (R_SUCCEEDED(ACU_GetWifiStatus(&wifi)))
						gOwnerWifi = (int)wifi;
					acExit();
				}
			}

			// A few ways to get the wireless back from whoever has it, from gentle to firm
			void freeWireless(int step, bool (*isStillWanted)())
			{
				if (step == 0)
				{
					releaseStuckSession();
					waitUnlessExit(100);
				}
				else if (step == 1 && gNumRefusals < 3)
				{
					// Whatever is online (and polite) lets go a few seconds after a game asked for local wireless, but only if it keeps asking
					if (R_SUCCEEDED(ndmuInit()))
					{
						const Result result = NDMU_EnterExclusiveState(NDM_EXCLUSIVE_STATE_LOCAL_COMMUNICATIONS);
						RMX_LOG_INFO("Wireless: asking for it, " << rmx::hexString((uint32_t)result, 8));
						waitUnlessExit(4500, isStillWanted);
						if (R_SUCCEEDED(result))
							NDMU_LeaveExclusiveState();
						ndmuExit();
					}
				}
				else if (step == 2 && !gSwitchedOffAndOn && (gHolds > 0 || gPageOpen || gGearOpen) && isRegistered("nwm::EXT"))
				{
					// Off and on again, like the switch does it: that ends all connections. Only once, and while the player is waiting for it
					gSwitchedOffAndOn = true;
					if (R_SUCCEEDED(nwmExtInit()))
					{
						RMX_LOG_INFO("Wireless: switching it off and on again");
						NWMEXT_ControlWirelessEnabled(false);
						svcSleepThread(500 * 1000 * 1000);
						for (int tries = 0; tries < 5 && R_FAILED(NWMEXT_ControlWirelessEnabled(true)); ++tries)
							svcSleepThread(200 * 1000 * 1000);
						nwmExtExit();
					}
				}
			}

			bool isTimeForAir()
			{
				if (gExit || gBlocked || gSuspended || gHolds > 0)
					return false;
				if (!gExtrasOn || gVisibility == Visibility::ONLINE)
					return false;
				if (gPageOpen || gVisibility == Visibility::LIVE)
					return true;
				if (gVisibility == Visibility::OFF)
					return false;
				if (gGearOpen)
					return true;
				Locked lock;
				const uint64_t now = getTime();
				if (now < gTalkingUntil)			// Something came or goes: the rest of it will be quick
					return true;
				bool someoneNearby = false;
				for (const Friend& other : gList.getFriends())
					someoneNearby = someoneNearby || List::isNearby(other, now);
				// Whoever sent something keeps calling until the receipt is there, as long as there's someone to hear it
				if (someoneNearby && gMailbox.isWaitingForReceipt())
					return true;
				return gRhythm.isOnAir(osGetTime(), someoneNearby);
			}

			inline bool shouldBeOnAir()  { return !gInternetOpen && !gRefresh && isTimeForAir(); }

			bool scan(void* buffer, size_t bufferSize)
			{
				udsNetworkScanInfo* networks = nullptr;
				size_t totalNetworks = 0;
				memset(buffer, 0, bufferSize);
				const Result result = udsScanBeacons(buffer, bufferSize, &networks, &totalNetworks, WLAN_COMM_ID, 0, nullptr, false);
				if (R_FAILED(result))
				{
					RMX_LOG_INFO("Friends: listening failed with " << rmx::hexString((uint32_t)result, 8));
					gLastResult = (uint32_t)result;
					return false;
				}
				++gNumScans;
				for (size_t k = 0; k < totalNetworks; ++k)
				{
					uint8_t data[NOTE_SIZE] = { 0 };
					size_t size = 0;
					Note note;
					if (R_FAILED(udsGetNetworkStructApplicationData(&networks[k].network, data, sizeof(data), &size)))
						continue;
					uint64_t pageFrom = 0;
					std::vector<uint8_t> page;
					if (readPage(data, std::min(size, sizeof(data)), pageFrom, page))
					{
						++gNumHeard;
						Locked lock;
						onPage(pageFrom, page);
						continue;
					}
					if (!readNote(data, std::min(size, sizeof(data)), note))
						continue;
					Locked lock;
					if (note.mId == gMine.mId)
						continue;
					++gNumHeard;
					gLastHeard = getTime();
					gRhythm.onNote(gMine.mId, note, osGetTime());
					{
						// More of it, or an answer, might come right after that. And the sender waits for the receipt
						const size_t before = gMailbox.getNumReceived();
						gMailbox.onNote(gMine.mId, note, getTime());
						if (gMailbox.getNumReceived() > before)
							gTalkingUntil = std::max(gTalkingUntil, getTime() + 25 * 1000);
					}
					if (note.mCanRace)
						gTalk.onSign(gMine.mId, note.mId, note.mRace, getTime());
					if (gList.onNote(note, getTime(), gMine.mLive))
					{
						gPagesFreshUntil = getTime() + 180 * 1000;
						RMX_LOG_INFO("Friends: " << note.mName << " is nearby");
					}
				}
				free(networks);
				return true;
			}

			bool isAnyoneNearby()
			{
				Locked lock;
				for (const Friend& other : gList.getFriends())
				{
					if (List::isNearby(other, getTime()))
						return true;
				}
				return false;
			}

			std::atomic<int> gNumGoodbyes(0);		// For how many times they had the chance to hear it

			bool tell(uint32_t& random)
			{
				udsNetworkStruct network;
				udsBindContext bindContext;
				udsGenerateDefaultNetworkStruct(&network, WLAN_COMM_ID, 0, 2);
				const Result result = udsCreateNetwork(&network, PASSPHRASE, sizeof(PASSPHRASE), &bindContext, 1, RECEIVE_BUFFER_SIZE);
				if (R_FAILED(result))
				{
					RMX_LOG_INFO("Friends: creating a network failed with " << rmx::hexString((uint32_t)result, 8));
					gLastResult = (uint32_t)result;
					return false;
				}
				++gNumCalls;
				// For a random time, so two consoles don't keep telling and listening in step
				random = random * 1103515245u + 12345u;
				uint64_t until = getTime() + 1200 + ((random >> 8) % 1800);
				// While playing with nobody there, listening less often saves some battery
				const bool wasThere = (gLastHeard != 0 && getTime() < gLastHeard + LOST_TIME);
				if (!gPageOpen && !gGearOpen && !wasThere && !isAnyoneNearby())
					until += 2500;
				std::vector<uint8_t> page;
				{
					Locked lock;
					gMailbox.nextTurn();
					page = pickPage();
				}
				std::vector<uint8_t> last;
				const bool isGoodbye = needsInternet(gMine.mPlace);
				while (shouldBeOnAir() && getTime() < until)
				{
					Note mine;
					{
						Locked lock;
						mine = gMine;
						mine.mRhythm = gRhythm.getPosition(osGetTime());
						gMailbox.addTo(mine);
						mine.mRace = gTalk.getSign(getTime());
						if (gMailbox.isBusy() || mine.mRace.mPhase != racetalk::Sign::Phase::NONE)
							page.clear();
					}
					const std::vector<uint8_t> data = page.empty() ? makeNote(mine) : page;
					// The position in the rhythm changes all the time, that alone can wait for a moment
					if (data != last)
						udsSetApplicationData(data.data(), data.size());
					last = data;
					for (int k = 0; k < 5 && shouldBeOnAir(); ++k)
						svcSleepThread(50 * 1000 * 1000);
				}
				udsDestroyNetwork();
				udsUnbind(&bindContext);
				if (isGoodbye)
					++gNumGoodbyes;
				return true;
			}

			void threadFunc(void*)
			{
				const size_t scanBufferSize = 0x4000;
				void* scanBuffer = malloc(scanBufferSize);
				uint32_t random = (uint32_t)svcGetSystemTick();
				uint64_t retryAt = 0;
				while (!gExit && nullptr != scanBuffer)
				{
					if (gRefresh)
					{
						// The wireless was off just now, if it was on at all. As if nothing had happened yet
						waitUnlessExit(300);
						retryAt = 0;
						gUnavailable = false;
						gLastResult = 0;
						gSwitchedOffAndOn = false;
						gNumRefusals = 0;
						{
							Locked lock;
							gTalkingUntil = std::max(gTalkingUntil, getTime() + 40 * 1000);		// Also with the SAVER
						}
						gRefresh = false;
						RMX_LOG_INFO("Friends: starting over");
					}
					if (getTime() < retryAt || !shouldBeOnAir() || osGetTime() < gInternetClosedAt + HANG_UP_TIME)
					{
						svcSleepThread(100 * 1000 * 1000);
						continue;
					}

					gRadioOn = true;
					if (gHolds > 0)			// Someone came just in between
					{
						gRadioOn = false;
						continue;
					}
					const Result result = (Result)startRadio(SHARED_MEMORY_SIZE, []()  { return shouldBeOnAir(); });
					if (R_FAILED(result) && !shouldBeOnAir())
					{
						gRadioOn = false;		// Something else needed the wireless in between, that's all
						continue;
					}
					bool okay = R_SUCCEEDED(result);
					if (okay)
					{
						gUnavailable = false;		// Right away: this can go on for as long as the game runs
						gLastResult = 0;
						int failures = 0;
						while (shouldBeOnAir() && failures < 3)
						{
							bool heard = scan(scanBuffer, scanBufferSize);
							for (int k = 1; k < MOST_SCANS && heard && shouldBeOnAir() && (gLastHeard == 0 || getTime() > gLastHeard + WELL_HEARD_TIME); ++k)
								heard = scan(scanBuffer, scanBufferSize);
							if (!shouldBeOnAir())
								break;
							if (tell(random) && heard)
								failures = 0;
							else
								++failures;
							if (failures > 0)
								svcSleepThread(200 * 1000 * 1000);
						}
						okay = (failures < 3);
						udsExit();
						RMX_LOG_INFO("Friends: " << getRadioReport());
					}
					else
					{
						RMX_LOG_INFO("Friends: udsInit failed with " << rmx::hexString((uint32_t)result, 8) << ", network state " << (int)OS_SharedConfig->network_state);
						gLastResult = (uint32_t)result;
					}
					gUnavailable = !okay;
					if (!okay)
						retryAt = getTime() + (isWirelessOff() ? 2 : gPageOpen ? 10 : (10 << std::min(std::max((int)gNumRefusals - 1, 0), 4))) * 1000;		// Soon after it's switched on; less and less often if it's always refused
					gRadioOn = false;
				}
				free(scanBuffer);
				gThreadRunning = false;
			}

			void loadSettings()
			{
				if (gSettingsLoaded)
					return;
				gSettingsLoaded = true;
				FILE* file = fopen(FILE_PATH, "r");
				if (nullptr != file)
				{
					char line[64];
					int value = 0;
					while (nullptr != fgets(line, sizeof(line), file))
					{
						if (sscanf(line, "visible=%d", &value) == 1)
							gVisibility = (Visibility)std::min(std::max(value, 0), (int)Visibility::ONLINE);
						if (sscanf(line, "pranks=%d", &value) == 1)
							gWelcomePranks = (value != 0);
						if (sscanf(line, "theme=%d", &value) == 1)
							gGearTheme = std::max(value, 0);
					}
					fclose(file);
				}
			}

			void saveSettings()
			{
				const std::string text = "visible=" + std::to_string((int)gVisibility.load()) + "\npranks=" + (gWelcomePranks ? "1" : "0") + "\ntheme=" + std::to_string(gGearTheme) + "\n";
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Friends: could not save " << FILE_PATH);
				});
			}

			Race describeRace()		// With the lock
			{
				Race race;
				race.mState = gTalk.getState();
				race.mPartner = gTalk.getPartner();
				race.mPartnerName = "Your friend";
				for (const Friend& other : gList.getFriends())
				{
					if (other.mNote.mId == race.mPartner)
						race.mPartnerName = other.mNote.mName;
				}
				race.mAct = gTalk.getAct();
				race.mNumber = gTalk.getNumber();
				race.mSecondsLeft = gTalk.getSecondsLeft(getTime());
				return race;
			}

			uint32_t makeNumber()
			{
				static uint32_t state = 0;
				const uint64_t tick = svcGetSystemTick();
				state = (state ^ (uint32_t)tick ^ (uint32_t)osGetTime()) * 2654435761u + (uint32_t)(tick >> 32) + 1;
				return state ^ (state >> 15);
			}

			void prepare()
			{
				if (gLockReady)
					return;
				LightLock_Init(&gLock);
				gLockReady = true;
				aptHook(&gAptHookCookie, &onAptEvent, nullptr);
			}
		}

		uint64_t getTime()
		{
			// Plus a week, so there's room for what was before the 3DS got switched on
			return svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000) + 7 * 24 * 60 * 60 * 1000ull;
		}

		Visibility getVisibilitySetting()
		{
			loadSettings();
			return gVisibility;
		}

		Visibility getVisibility()
		{
			return features::isOn(features::Feature::EXTRAS) ? getVisibilitySetting() : Visibility::OFF;
		}

		void setVisibility(Visibility visibility)
		{
			loadSettings();
			gVisibility = visibility;
			saveSettings();
		}

		bool areWelcomePranks()
		{
			loadSettings();
			return gWelcomePranks;
		}

		void setWelcomePranks(bool welcome)
		{
			loadSettings();
			gWelcomePranks = welcome;
			saveSettings();
		}

		int getGearTheme()
		{
			loadSettings();
			return gGearTheme;
		}

		void setGearTheme(int theme)
		{
			loadSettings();
			gGearTheme = theme;
			saveSettings();
		}

		void update(const Note& mine, bool blocked)
		{
			prepare();
			loadSettings();
			{
				Locked lock;
				gMine = mine;
				if (!needsInternet(mine.mPlace))
					gNumGoodbyes = 0;
				gExtrasOn = features::isOn(features::Feature::EXTRAS);
				gMine.mLive = (gVisibility >= Visibility::LIVE);
				const bool gear = features::isOn(features::Feature::SONIC_GEAR);
				gMine.mCanRace = gear;
				gMine.mTakesPranks = gear && gWelcomePranks;
				gMine.mTakesWarps = true;
				gMine.mKnowsMorePranks = true;
				gMine.mKnowsBossPranks = true;
				gMine.mKnowsPartners = true;
				gMine.mKnowsMoreJobs = true;
				gMine.mKnowsGolden = true;
				gMine.mKnowsMischief = true;
				gMine.mKnowsWawario = true;
				gMine.mKnowsKick = true;
				gMine.mKnowsWawarioBoss = true;
				gMine.mKnowsPrankNews = true;
				gMine.mBuild = (uint16_t)updater::getOwnBuild();
				gMine.mTakesRaids = gear && features::isOn(features::Feature::RAIDS);
				gTalk.update(getTime());
				if (!gSeenLoaded)
				{
					gSeenLoaded = true;
					std::vector<uint8_t> data(4096);
					FILE* file = fopen(SEEN_PATH, "rb");
					if (nullptr != file)
					{
						data.resize(fread(&data[0], 1, data.size(), file));
						fclose(file);
						gList.load(data, getTime(), osGetTime());
					}
				}
				gList.update(getTime());
				gMailbox.update(getTime());
			}
			gBlocked = blocked;

			// The thread starts with the first use
			if (gExtrasOn && (gVisibility != Visibility::OFF || gPageOpen) && gVisibility != Visibility::ONLINE && !gThreadRunning && !gExit)
			{
				gThreadRunning = true;
				s32 mainPriority = 0x30;
				svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
				const s32 priority = std::min<s32>(mainPriority + 2, 0x3f);
				Thread thread = threadCreate(threadFunc, nullptr, 0x8000, priority, 1, true);
				if (nullptr == thread)
					thread = threadCreate(threadFunc, nullptr, 0x8000, priority, -2, true);
				if (nullptr == thread)
				{
					gThreadRunning = false;
					gUnavailable = true;
					gExit = true;		// No point in trying again each frame
				}
			}
		}

		void setPageOpen(bool open)
		{
			gPageOpen = open;
		}

		bool isPageOpen()
		{
			return gPageOpen;
		}

		void setGearOpen(bool open)
		{
			gGearOpen = open;
		}

		bool isBlocked()
		{
			return gBlocked;
		}

		bool shouldSayGoodbye()
		{
			return gRadioOn && !gUnavailable && isAnyoneNearby();
		}

		bool isGoodbyeSaid()
		{
			return (gNumGoodbyes >= 2);		// They might be telling something themselves the first time
		}

		void refresh()
		{
			if (isOnline())
				online::retry();
			else if (gThreadRunning)
				gRefresh = true;
		}

		bool isRefreshing()
		{
			return gRefresh;
		}

		void saveSeen()
		{
			if (!gLockReady || !gSeenLoaded)
				return;
			std::vector<uint8_t> data;
			{
				Locked lock;
				data = gList.save(getTime(), osGetTime());
			}
			static std::vector<uint8_t> last;
			if (data.size() <= 4 && last.empty())
				return;
			last = data;
			n3ds::filewriter::writeFile(SEEN_PATH, std::move(data), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("Friends: could not save " << SEEN_PATH);
			});
		}

		bool isWirelessWanted()
		{
			return gLockReady && (gHolds > 0 || isTimeForAir());
		}

		bool isWirelessHeld()
		{
			return gHolds > 0;
		}

		bool isRadioOn()
		{
			return gRadioOn;
		}

		void setInternetOpen(bool open)
		{
			if (gInternetOpen && !open)
			{
				internet::release();
				// After browsing or installing mods, everything that can help to get the wireless back is worth another try
				static bool first = true;
				if (!first)
					gInternetClosedAt = osGetTime();
				first = false;
				gSwitchedOffAndOn = false;
				gNumRefusals = 0;
			}
			gInternetOpen = open;
		}

		void requestStop()
		{
			internet::release();
			gExit = true;
		}

		void stop()
		{
			gExit = true;
			for (int k = 0; k < 1000 && gThreadRunning; ++k)		// Up to 5 seconds (a scan in progress has to end first)
				svcSleepThread(5 * 1000 * 1000);
		}

		std::vector<Friend> getFriends()
		{
			if (!gLockReady)
				return std::vector<Friend>();
			Locked lock;
			return gList.getFriends();
		}

		bool sendEmote(uint8_t emote, uint64_t to)
		{
			prepare();
			Locked lock;
			gTalkingUntil = getTime() + 20 * 1000;
			return gMailbox.send(Message::Kind::EMOTE, emote, to, makeNumber(), getTime());
		}

		bool sendGift(uint8_t gift, uint64_t to)
		{
			prepare();
			Locked lock;
			gTalkingUntil = getTime() + 60 * 1000;
			return gMailbox.send(Message::Kind::GIFT, gift, to, makeNumber(), getTime());
		}

		std::vector<Message> cancelPranks()
		{
			Locked lock;
			return gMailbox.cancelPranks();
		}

		bool sendPrank(uint8_t prank, uint64_t to, uint8_t job)
		{
			prepare();
			Locked lock;
			gTalkingUntil = getTime() + 60 * 1000;
			return gMailbox.send(Message::Kind::PRANK, prank, to, makeJobNumber(makeNumber(), job), getTime());
		}

		bool sendRaid(uint8_t squad, uint64_t to, uint32_t number)
		{
			prepare();
			Locked lock;
			gTalkingUntil = getTime() + 60 * 1000;
			return gMailbox.send(Message::Kind::RAID, squad, to, (number != 0) ? number : makeNumber(), getTime());
		}

		bool sendRaidResult(uint8_t result, uint64_t to)
		{
			prepare();
			Locked lock;
			gTalkingUntil = getTime() + 60 * 1000;
			return gMailbox.send(Message::Kind::RAID_RESULT, result, to, makeNumber(), getTime());
		}

		bool sendPrankNews(uint8_t prank, PrankResult result, uint64_t to)
		{
			prepare();
			Locked lock;
			gTalkingUntil = getTime() + 60 * 1000;
			const auto knowsPrankNews = [](uint64_t id)
			{
				const std::vector<Friend>& friends = gList.getFriends();
				return std::any_of(friends.begin(), friends.end(), [id](const Friend& other) { return other.mNote.mId == id && other.mNote.mKnowsPrankNews; });
			};
			if (result >= PrankResult::WENT_OFF && !knowsPrankNews(to))
				return true;
			if (result == PrankResult::DODGED && prank != PRANK_WARP && prank != PRANK_BANISH && !knowsPrankNews(to))		// The older ones only know that about rings and holes
				return true;
			return gMailbox.send(Message::Kind::PRANK_NEWS, makePrankNews(prank, result), to, makeNumber(), getTime());
		}

		uint64_t getRaidWait(uint64_t to)
		{
			prepare();
			Locked lock;
			return gMailbox.getWait(Message::Kind::RAID, to, getTime());
		}

		uint64_t getGiftWait(uint64_t to)
		{
			prepare();
			Locked lock;
			return gMailbox.getWait(Message::Kind::GIFT, to, getTime());
		}

		uint64_t getPrankWait(uint64_t to, uint8_t prank)
		{
			prepare();
			Locked lock;
			return gMailbox.getWait(Message::Kind::PRANK, to, getTime(), prank);
		}

		bool inviteToRace(uint64_t to, uint8_t act)
		{
			prepare();
			Locked lock;
			return gTalk.invite(to, act, makeNumber(), getTime());
		}

		void answerRace(bool accept)
		{
			prepare();
			Locked lock;
			if (accept)
				gTalk.accept(getTime());
			else
				gTalk.decline(getTime());
		}

		void cancelRace()
		{
			prepare();
			Locked lock;
			gTalk.cancel(getTime());
		}

		Race getRace()
		{
			prepare();
			Locked lock;
			return describeRace();
		}

		racetalk::News takeRaceNews(Race& outRace)
		{
			prepare();
			Locked lock;
			outRace = describeRace();
			return gTalk.takeNews();
		}

		bool takeRaceStart(Race& outRace)
		{
			prepare();
			Locked lock;
			outRace = describeRace();
			return gTalk.takeStart(outRace.mIsHost, getTime());
		}

		bool takeReceived(Mailbox::Received& outReceived)
		{
			prepare();
			Locked lock;
			return gMailbox.takeReceived(outReceived);
		}

		bool takeDelivery(Mailbox::Delivery& outDelivery)
		{
			prepare();
			Locked lock;
			return gMailbox.takeDelivery(outDelivery);
		}

		bool isOnline()
		{
			return gExtrasOn && gVisibility == Visibility::ONLINE;
		}

		void setPages(const std::vector<std::vector<uint8_t>>& pages)
		{
			prepare();
			Locked lock;
			if (pages == gPages)
				return;
			gPages = pages;
			gPagesFreshUntil = getTime() + 180 * 1000;
			gNextPage = gPages.empty() ? 0 : (gPages.size() - 1);		// So the first one is next, with the newest things
		}

		bool takePage(Page& outPage)
		{
			prepare();
			Locked lock;
			if (gReceivedPages.empty())
				return false;
			outPage = gReceivedPages.front();
			gReceivedPages.erase(gReceivedPages.begin());
			return true;
		}

		void onOnlinePage(uint64_t id, const std::vector<uint8_t>& data)
		{
			Locked lock;
			onPage(id, data);
		}

		std::vector<uint8_t> makeOnlineNote()
		{
			Locked lock;
			const std::vector<uint8_t> page = pickPage();
			if (!page.empty())
				return page;
			Note mine = toOnlineNote(gMine);
			gMailbox.nextTurn();
			gMailbox.addTo(mine);
			return makeNote(mine);
		}

		void onOnlineNote(const Note& note)
		{
			Locked lock;
			if (note.mId == gMine.mId)
				return;
			const size_t before = gMailbox.getNumReceived();
			gMailbox.onNote(gMine.mId, note, getTime());
			if (gMailbox.getNumReceived() > before)			// The sender waits for the receipt
				gTalkingUntil = std::max(gTalkingUntil, getTime() + 10 * 1000);
			if (gList.onNote(fromOnlineNote(note), getTime(), true, true) && (gPagesFreshUntil = getTime() + 180 * 1000) != 0)
				RMX_LOG_INFO("Friends: " << note.mName << " is online");
		}

		bool isInAHurry()
		{
			Locked lock;
			return (getTime() < gTalkingUntil);
		}

		bool isOnAir()
		{
			if (isOnline())
				return (online::getState() == online::State::CONNECTED);
			return gRadioOn;
		}

		bool isUnavailable()
		{
			if (isOnline())
				return (online::getState() == online::State::FAILED || online::getState() == online::State::NO_SERVER);
			return gUnavailable || (gPageOpen && gBlocked);		// Nothing the player opened himself blocks it on that page: it's Ghost Sync or the like
		}

		uint32_t startRadio(uint32_t sharedMemorySize, bool (*isStillWanted)())
		{
			// Asking for a service nobody has registered (yet) waits until someone does, so maybe forever
			for (const char* name : { "ndm:u", "nwm::UDS" })
			{
				bool registered = true;
				if (R_SUCCEEDED(srvIsServiceRegistered(&registered, name)) && !registered)
				{
					RMX_LOG_INFO("Wireless: the system module for " << name << " isn't running");
					return MODULE_NOT_RUNNING;
				}
			}
			while (osGetTime() < gInternetClosedAt + HANG_UP_TIME && !gExit)		// For the races and swaps, which come here directly
				svcSleepThread(50 * 1000 * 1000);
			Result result = udsInit(sharedMemorySize, nullptr);
			if ((uint32_t)result == ALREADY_IN_USE)
			{
				noteOwner();
				QuietBackground quietBackground;
				// While it asks for the local wireless, the 3DS can't go online. So whoever wants to (an update, mods) doesn't have to wait until it's been
				// through all of this: 8 seconds at "Going online..." with small freezes, that's how it was
				const auto isDone = [&]()  { return gExit || (nullptr != isStillWanted && !isStillWanted()); };
				for (int step = 0; step < 3 && (uint32_t)result == ALREADY_IN_USE && !isDone(); ++step)
				{
					freeWireless(step, isStillWanted);
					// It takes a moment until it's back after switching it off
					for (int tries = 0; tries < ((step == 2) ? 30 : 5) && R_FAILED(result) && !isDone(); ++tries)
					{
						if (tries > 0)
							waitUnlessExit(100);
						result = udsInit(sharedMemorySize, nullptr);
					}
					RMX_LOG_INFO("Wireless: try " << (step + 1) << " to free it, " << rmx::hexString((uint32_t)result, 8));
				}
				if (R_SUCCEEDED(result))
					++gNumRescues;
				else if (!isDone())
				{
					++gNumRefusals;
					noteOwner();		// What's left after all of that
				}
			}
			return (uint32_t)result;
		}

		std::string getRadioReport()
		{
			std::string text = "Radio: " + std::to_string(gNumCalls) + " out, " + std::to_string(gNumScans) + " in, " + std::to_string(gNumHeard) + " heard";
			if (gLastResult != 0)
				text += ", " + rmx::hexString(gLastResult.load(), 8, "");
			if (gNumRescues > 0)
				text += ", " + std::to_string(gNumRescues) + " freed";
			return text;
		}

		bool isWirelessOff()
		{
			return (OS_SharedConfig->network_state == 7);		// What the HOME Menu shows
		}

		bool isWirelessStuck()
		{
			return gUnavailable && (gLastResult == ALREADY_IN_USE) && !isOnline();
		}

		std::string describeProblem(uint32_t result)
		{
			if (isWirelessOff())
				return "Wireless communication is turned off. Turn it on in the HOME Menu: the settings icon at the top left.";
			if (gInternetOpen)
				return "The game is using the Internet, and a 3DS can't do both at once. Is Ghost Sync on? It's in the Options.";
			if (result == MODULE_NOT_RUNNING)
				return "The 3DS didn't start its wireless module for the game. Installing the newest .cia of it should fix that.";
			if (result == ALREADY_IN_USE && gInternetClosedAt != 0)
				return "The 3DS is still holding on to the Internet from before. Wait a moment, or close and restart the game. (" +
					   rmx::hexString(result, 8, "") + "/" + std::to_string(gOwnerState) + "/" + std::to_string(gOwnerWifi) + "/net)";
			if (result == ALREADY_IN_USE)
				return std::string((gOwnerWifi > 0) ? "The 3DS stays connected to Wi-Fi in the background. Tap the round arrow in the Gear's FRIENDS radar, or restart the 3DS. ("
												   : "Something else keeps the wireless busy: a Discord plugin? Luma's debugger? Turn it off, then restart the 3DS. (") +
					   rmx::hexString(result, 8, "") + "/" + std::to_string(gOwnerState) + "/" + std::to_string(gOwnerWifi) + ")";
			return "Local wireless isn't working right now (error " + rmx::hexString(result, 8, "") + "). Is wireless communication turned on?";
		}

		std::string getProblem()
		{
			if (isOnline() && !isWirelessOff())
				return online::getStatus();
			return describeProblem(gLastResult);
		}

		WirelessHold::WirelessHold()
		{
			++gHolds;
			for (int k = 0; k < 600 && (gRadioOn || gInternetOpen); ++k)		// Up to 6 seconds
				svcSleepThread(10 * 1000 * 1000);
		}

		WirelessHold::~WirelessHold()
		{
			--gHolds;
		}
#endif
	}
}

#endif
