/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of Eggspionage (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if __has_include("oxygen/pch.h")
	#include "oxygen/pch.h"
#endif
#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSFileWriter.h"
	#include "oxygen/platform/3ds/N3DSQuiz.h"
	#include "oxygen/platform/3ds/N3DSRingBank.h"
#endif

#include "N3DSSpyGame.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			constexpr int at(int column, int x)  { return column * ROOM_WIDTH + x; }

			const int TRY_AGAIN = 90;
			const float GRAVITY = 0.21875f;
			const float JUMP_SPEED = 6.0f;
			const float SHORT_JUMP = 3.0f;
			const float SPRING_SPEED = 8.6f;		// Just enough for the next deck
			const float TOP_SPEED = 2.7f;
			const float ACCELERATION = 0.14f;
			const float BRAKING = 0.34f;
			const float BRAKING_ON_ICE = 0.085f;
			const float LIGHTER = 1.2f;				// How much higher everybody jumps with less gravity
			const int LIGHT_TICKS = 38 * TICKS;		// From full light to complete darkness
			const size_t MAX_PRINTS = 260;

			const float CAPTURE_REACH = 34.0f;
			const float USE_REACH = 22.0f;
			const float VISION = 200.0f;
			const float VISION_DARK = 74.0f;
			const float DOORWAY = 76.0f;			// From here, there's something to see of the next room
			const int FIRST_COOLDOWN = 16 * TICKS;
			const int COOLDOWN = 12 * TICKS;
			const int ENGINE_TICKS = 45 * TICKS;
			const int REPAIR_TICKS = 3 * TICKS;
			const int TRICK_TICKS = 6 * TICKS;
			const int TRICKS_PER_SPY = 2;
			const int ALARM_TICKS = 150;
			const int TALKING_TICKS = 40 * TICKS;
			const int VOTING_TICKS = 15 * TICKS;
			const int REVEAL_TICKS = 6 * TICKS;
			const int RETURN_TICKS = 11 * TICKS;			// Somebody comes back
			const int OUT = -1;

			//                              gullible talk  bold  eyes  work
			const Personality PERSONALITIES[NUM_PERSONALITIES] =
			{
				{ 0.45f, 0.70f, 0.75f, 0.80f, 1.25f },		// Sonic can't wait
				{ 0.35f, 0.65f, 0.40f, 1.00f, 1.15f },		// Tails notices everything
				{ 1.00f, 0.60f, 0.90f, 0.70f, 0.95f },		// Knuckles believes everything
				{ 0.55f, 0.95f, 0.30f, 0.85f, 0.70f },		// Norbert has it all written down
				{ 0.50f, 0.45f, 0.50f, 0.75f, 1.00f },
				{ 0.60f, 0.80f, 0.65f, 0.85f, 1.00f },
				{ 0.80f, 0.35f, 0.35f, 0.65f, 0.90f },
				{ 0.25f, 0.55f, 0.80f, 0.90f, 1.05f },
				{ 0.70f, 0.70f, 0.45f, 0.75f, 1.10f },
				{ 0.40f, 0.30f, 0.60f, 0.95f, 0.85f },
				{ 0.65f, 0.60f, 0.40f, 0.70f, 1.05f },
				{ 0.45f, 0.75f, 0.55f, 0.90f, 0.95f },
				{ 0.75f, 0.40f, 0.75f, 0.70f, 1.10f },
				{ 0.35f, 0.50f, 0.35f, 0.95f, 0.90f },
				{ 0.55f, 0.65f, 0.70f, 0.80f, 1.00f },
				{ 0.90f, 0.85f, 0.50f, 0.60f, 0.95f },
				{ 0.30f, 0.45f, 0.65f, 0.85f, 1.10f },
				{ 0.60f, 0.90f, 0.45f, 0.75f, 0.80f },
				{ 0.50f, 0.55f, 0.85f, 0.70f, 1.05f },
				{ 0.70f, 0.35f, 0.55f, 0.90f, 1.00f }
			};

			bool isInside(int room, float x)
			{
				const int column = room % getMap().mPerDeck;
				return x >= (float)(column * ROOM_WIDTH) && x < (float)((column + 1) * ROOM_WIDTH);
			}
			bool areNeighbors(int a, int b)
			{
				return a >= 0 && b >= 0 && a / getMap().mPerDeck == b / getMap().mPerDeck && std::abs(a - b) <= 1;
			}
			float clampTo(float value, float low, float high)  { return std::max(low, std::min(value, high)); }

			float getBraking(int room, bool onGround)	{ return (onGround && getMap().mRooms[room].mGround == Ground::ICE) ? BRAKING_ON_ICE : BRAKING; }
			float getGravity()							{ return GRAVITY * getMap().mGravity; }
			float getJump(float speed)					{ return (getMap().mGravity < 1.0f) ? (speed * std::sqrt(getMap().mGravity) * LIGHTER) : speed; }

			bool isAt(const Player& player, const Station& station)
			{
				return player.getRoom() == station.mRoom && std::fabs(player.mX - (float)station.mX) <= USE_REACH && std::fabs(player.mY - (float)getStationY(station)) <= (player.mIsOut ? 46.0f : 18.0f);
			}

			const Platform* findPlatform(int deck, float x, int height)
			{
				for (const Platform& platform : getMap().mPlatforms)
				{
					const float left = (float)at(platform.mRoom % getMap().mPerDeck, platform.mX);
					if (platform.mRoom / getMap().mPerDeck == deck && platform.mY == height && x >= left && x <= left + (float)platform.mWidth)
						return &platform;
				}
				return nullptr;
			}

			bool isOn(const Platform& platform, const Player& player)
			{
				const float left = (float)at(platform.mRoom % getMap().mPerDeck, platform.mX);
				return (int)player.mY == platform.mRoom / getMap().mPerDeck * DECK_HEIGHT + platform.mY && player.mX >= left - 4.0f && player.mX <= left + (float)platform.mWidth + 4.0f;
			}

			int getHeight(const Player& player)
			{
				// Of the platform they're on, if it can be reached from the floor
				const int height = (int)player.mY - player.getDeck() * DECK_HEIGHT;
				return (player.mOnGround && !player.mIsOut && height >= FLOOR_Y - 76) ? height : FLOOR_Y;
			}

			bool isMild(Say say)	{ return say == Say::SAW || say == Say::HEADING || say == Say::QUICK || say == Say::LAZY || say == Say::ALWAYS || say == Say::QUIET || say == Say::ODD || say == Say::FRAMED; }

			float findSurface(int deckBelow, float x, float from, float to)
			{
				// The first one on the way down, or -1
				for (float y = std::floor(from); y <= to + 1.0f; y += 1.0f)
				{
					if (y < from || y > to)
						continue;
					const int iy = (int)y;
					if (iy % DECK_HEIGHT == FLOOR_Y && iy / DECK_HEIGHT != deckBelow)
						return y;
					for (const Platform& platform : getMap().mPlatforms)
					{
						const int left = at(platform.mRoom % getMap().mPerDeck, platform.mX);
						if (iy == (platform.mRoom / getMap().mPerDeck) * DECK_HEIGHT + platform.mY && x >= (float)(left - 4) && x <= (float)(left + platform.mWidth + 4))
							return y;
					}
				}
				return -1.0f;
			}
		}


		const char* getRoomName(int room)	{ return (room >= 0 && room < NUM_ROOMS) ? getMap().mRooms[room].mName : "vents"; }
		const Personality& getPersonality(int index)  { return PERSONALITIES[(unsigned)index % NUM_PERSONALITIES]; }

		int getRoomAt(float x, float y)
		{
			const int column = std::max(0, std::min((int)x / ROOM_WIDTH, getMap().mPerDeck - 1));
			const int deck = std::max(0, std::min(((int)y - 1) / DECK_HEIGHT, getMap().mDecks - 1));
			return deck * getMap().mPerDeck + column;
		}

		int getRepairRoom(Sabotage sabotage)	{ return getMap().mRepairRoom[(sabotage == Sabotage::LIGHTS) ? 0 : (sabotage == Sabotage::COMMS) ? 2 : 1]; }
		int getRepairX(Sabotage sabotage)		{ return getMap().mRepairX[(sabotage == Sabotage::LIGHTS) ? 0 : (sabotage == Sabotage::COMMS) ? 2 : 1]; }

		float Tension::getWeight(Say say)
		{
			switch (say)
			{
				case Say::WITNESS:
				case Say::VENTED:
				case Say::PROOF:
				case Say::BACK:
				case Say::TAMPER:
				case Say::BET:
					return 1.6f;
				case Say::LIAR:
				case Say::SELFREPORT:
				case Say::SAWYOU:
				case Say::VOTEFOR:
				case Say::LASTCHANCE:
				case Say::HOHO:
					return 1.1f;
				case Say::SUSPECT:
				case Say::AGREE:
				case Say::NEAR:
				case Say::STALKS:
				case Say::CHANGED:
				case Say::BEFORE:
				case Say::NOTWITHME:
				case Say::NOTTHERE:
				case Say::NOVENT:
				case Say::METHERE:
				case Say::ODD:
				case Say::MISLED:
				case Say::ASK_YOU:
					return 0.7f;
				case Say::DENY:
				case Say::NOTSELF:
				case Say::FRAMED:
				case Say::SPARED:
				case Say::FLED:
				case Say::QUICK:
				case Say::QUIET:
				case Say::COVERS:
				case Say::ASK_WHY:
				case Say::NOTYOU:
				case Say::WATCH:
					return 0.4f;
				case Say::CALM:
				case Say::JOKE:
				case Say::GRATEFUL:
				case Say::SORRY:
				case Say::CONVINCED:
				case Say::SKIP:
				case Say::WASWITHME:
					return -0.5f;
				default:
					return 0.0f;
			}
		}

		int Tension::update(const Game& game)
		{
			if (game.getPhase() == Phase::VOTING)
				return 2;
			if (game.getPhase() != Phase::TALKING)
			{
				reset();
				return 0;
			}
			const std::vector<Line>& lines = game.getLines();
			if (lines.size() < mLines)
				mLines = 0;
			for (; mLines < lines.size(); ++mLines)
				mHeat = std::max(0.0f, std::min(mHeat + getWeight(lines[mLines].mSay), 5.0f));
			mHeat = std::max(0.0f, mHeat - 1.0f / (7.0f * TICKS));

			// The last seconds are always exciting
			int level = (mHeat >= 3.2f) ? 2 : (mHeat >= 1.5f) ? 1 : 0;
			const int left = game.getTalkingTicksLeft();
			level = std::max(level, (left < 10 * TICKS) ? 2 : (left < 20 * TICKS) ? 1 : 0);
			if (level > mLevel)
			{
				mLevel = level;
				mHold = 7 * TICKS;			// At least three bars
			}
			else if (level == mLevel)
				mHold = std::max(mHold, 2 * TICKS);
			else if (--mHold <= 0)
			{
				--mLevel;
				mHold = 3 * TICKS;
			}
			return mLevel;
		}

		int Player::getJobsDone() const
		{
			int count = 0;
			for (const Job& job : mJobs)
				count += job.mDone ? 1 : 0;
			return count;
		}

		bool needsWho(Say say)
		{
			switch (say)
			{
				case Say::SAW: case Say::HEADING: case Say::SUSPECT: case Say::WITNESS: case Say::VOUCH: case Say::ASK: case Say::LIAR: case Say::BACK:
				case Say::WITH: case Say::NEAR: case Say::VENTED: case Say::SEENWORK: case Say::STALKS: case Say::QUICK: case Say::AGREE: case Say::CHANGED:
				case Say::VOTEFOR: case Say::ASK_WHO: case Say::ASK_SEEN: case Say::ASK_WHY: case Say::GRATEFUL: case Say::TAMPER: case Say::ASK_DOING: case Say::LAZY: case Say::ALWAYS:
				case Say::BET: case Say::DOUBT: case Say::STAY: case Say::WATCH: case Say::MISLED:
				case Say::NOTWITHME: case Say::SAWYOU: case Say::WASWITHME: case Say::NOTTHERE: case Say::BEFORE: case Say::METHERE: case Say::NOVENT: case Say::JUSTBEFORE:
				case Say::ITRUST: case Say::YESYOU: case Say::NOTYOU: case Say::TRACKED: case Say::ASK_WAY: case Say::ASK_JOB: case Say::ASK_TRUST: case Say::ASK_THINK: case Say::ASK_ME: case Say::ASK_ROLE:
				case Say::SPARED: case Say::FRAMED: case Say::TOOFAR: case Say::CONVINCED: case Say::ODD: case Say::QUIET: case Say::COVERS: case Say::HEAROUT: case Say::LASTCHANCE: case Say::SELFREPORT: case Say::FINDER:
				case Say::PROOF: case Say::ASK_LAST: case Say::LASTSEEN: case Say::NEVERSAW: case Say::ASK_YOU: case Say::ASK_SAWME: case Say::SAWME: case Say::NOTSEENYOU:
				case Say::HARDALIBI: case Say::HARDSAW: case Say::HARDVENT:
					return true;
				default:
					return false;
			}
		}

		bool isAboutLocked(Say say)	{ return say == Say::ASK_LAST || say == Say::LASTSEEN || say == Say::NEVERSAW; }
		bool isQuestion(Say say)		{ return say == Say::ASK || say == Say::ASK_WHO || say == Say::ASK_SEEN || say == Say::ASK_WHY || say == Say::ASK_DOING ||
													 say == Say::ASK_WAY || say == Say::ASK_JOB || say == Say::ASK_TRUST || say == Say::ASK_THINK || say == Say::ASK_ME || say == Say::ASK_ROLE || say == Say::ASK_YOU || say == Say::ASK_SAWME || say == Say::LASTCHANCE; }
		bool isAskingAll(Say say)	{ return say == Say::ASK_VOTE || say == Say::ASK_PROOF || say == Say::ASK_SKIP || say == Say::ASK_ROLES || say == Say::ASK_LAST; }
		bool hasExtra(Say say)		{ return say == Say::MYJOB || say == Say::MYROLE || say == Say::HARDJOB || say == Say::WAWARIO; }
		bool isHard(Say say)		{ return say == Say::HARDALIBI || say == Say::HARDJOB || say == Say::HARDSAW || say == Say::HARDVENT; }

		bool needsPlace(Say say)
		{
			return say == Say::HARDALIBI || say == Say::HARDVENT || say == Say::MEETAT || say == Say::LASTSEEN || say == Say::SAWME || say == Say::SAWYOU || say == Say::NOTTHERE || say == Say::BEFORE || say == Say::METHERE || say == Say::NOVENT || say == Say::CAMEFROM || say == Say::GOINGTO || say == Say::JUSTBEFORE || say == Say::TRACKED ||
				   say == Say::FOUND || say == Say::WHERE || say == Say::SAW || say == Say::HEADING || say == Say::WITH || say == Say::ALONE || say == Say::WORKING ||
				   say == Say::PASSING || say == Say::NOBODY || say == Say::VENTED || say == Say::SEENWORK || say == Say::TAMPER || say == Say::ASK_DOING || say == Say::ALWAYS || say == Say::ASK_PLACE;
		}

		bool hasVent(int room)
		{
			for (const Vent& vent : getMap().mVents)
			{
				if (vent.mRoom == room)
					return true;
			}
			return false;
		}

		std::string getPlaceText(int room, bool withIn, bool isStart)
		{
			if (room < 0)
				return isStart ? "In ..." : withIn ? "in ..." : "...";
			const Room& place = getMap().mRooms[room % NUM_ROOMS];
			std::string text;
			if (withIn)
				text = std::string(place.mIn) + " ";
			text += std::string(place.mHasArticle ? "the " : "") + place.mName;
			if (isStart)
				text[0] = (char)(text[0] - 'a' + 'A');
			return text;
		}

		static const char* getDirectText(const Line& line)
		{
			// "How do you know that it was me?"
			struct Reason { Say mSay; const char* mTexts[3]; };
			static const Reason REASONS[] =
			{
				{ Say::ASK_WHY,	{ "How do you know it was me, @?", "Me? Why me, @?", "And how do you know that, @?" } },
				{ Say::WITNESS,	{ "Because I SAW you do it, @!", "I was there, @! I saw EVERYTHING!", "You did it right in front of me, @!" } },
				{ Say::VENTED,	{ "You came out of a vent %, @!", "Because you use the vents, @! ^!", "I saw you crawl into a vent %, @!" } },
				{ Say::PROOF,	{ "I have PROOF, @! It was you!", "I can prove it, @. Give up!", "Proof? Plenty! It was you, @!" } },
				{ Say::TAMPER,	{ "You broke something %, @!", "What did you do to that machine %, @?", "There were sparks % when you were there, @!" } },
				{ Say::SAW,		{ "Because you were %, @!", "I saw you %, @. That's why.", "You were %, @. Explain that!" } },
				{ Say::HEADING,	{ "You were on your way to #, @!", "I saw you run to #, @!", "Because you went to #, @." } },
				{ Say::JUSTBEFORE, { "You were % just before the alarm, @!", "Right before it, you were %, @!", "A moment before the alarm: you, %, @!" } },
				{ Say::NEAR,	{ "You were right next to it, @!", "Nobody was closer than you, @!", "Because you were right there, @!" } },
				{ Say::CHANGED,	{ "Your story keeps changing, @!", "First you say this and then that, @!", "Because you've told us two different things, @!" } },
				{ Say::LAZY,	{ "I've never seen you work, @!", "You just stand around all day, @!", "Have you done ANY job, @? See!" } },
				{ Say::STALKS,	{ "You follow me around, @!", "You're always right behind me, @. Creepy!", "Because you were after me, @!" } },
				{ Say::QUICK,	{ "You found that capsule very quickly, @!", "Funny that it's you who found it, @.", "How did you find it that fast, @?" } },
				{ Say::SELFREPORT,	{ "Because that was a self report, @!", "You locked them up yourself, @, and then you reported it!", "Self report, @! Nobody else was there!" } },
				{ Say::ALWAYS,	{ "It's always # with you, @!", "You say # each time, @!", "Always the same story with #, @!" } },
				{ Say::SUSPECT,	{ "I just think it's you, @.", "You act so strange, @!", "Look at you, @! So nervous!" } },
				{ Say::BET,		{ "I'd bet all my rings on you, @!", "It can only be you, @!", "I'm sure about you, @!" } },
				{ Say::TRACKED,	{ "I had a tracker on you, @! %!", "My tracker says you were %, @!", "You can't hide from my tracker, @: %!" } }
			};
			for (const Reason& reason : REASONS)
			{
				if (reason.mSay == line.mSay)
					return reason.mTexts[line.mVariant % 3];
			}
			return nullptr;
		}

		std::string getText(const Line& line, const std::string* names)
		{
			// @ is who it's about, # is the place, and with % or ^ it's "in the ..." or "In the ..."
			static const char* const TEXTS[(int)Say::_NUM][NUM_VARIANTS] =
			{
				{ "...", "...", "..." },
				{ "I found a capsule! ^!", "Somebody's locked up! ^!", "There's a capsule %!" },
				{ "We need to talk!", "Everybody, come here!", "I pressed it. It's important!" },
				{ "I was %.", "Me? ^, all the time.", "I was busy %." },
				{ "I saw @ %.", "@ was %.", "I ran into @. ^." },
				{ "I saw @ heading for #!", "@ was on the way to #.", "@ went off to #." },
				{ "@ is acting weird.", "I don't trust @.", "It's got to be @!" },
				{ "I SAW it! It's @!", "It's @! I was THERE!", "@ did it! With my own eyes!" },
				{ "@ was with me.", "@ is fine, trust me.", "It can't be @." },
				{ "@, where were you?", "And where was @?", "What about you, @?" },
				{ "That's a LIE, @!", "Not true, @! I saw you!", "@ is lying!" },
				{ "@ is right! I saw it, too!", "It's true! Listen to @!", "@ isn't lying. I was there!" },
				{ "It wasn't me!", "Me?! Never!", "You've got the wrong one!" },
				{ "I was with @, %.", "@ and I were %.", "Ask @! We were % together.", "Together with @, %.", "@ can tell you: we were %." },
				{ "I was all alone %.", "Nobody was with me. I was %.", "On my own, %.", "^, and nobody else was there." },
				{ "I was doing my job %.", "Working! ^.", "I had work to do %.", "I was busy with a job %." },
				{ "I was only passing through #.", "I just went through # there.", "Only for a moment! On my way through #." },
				{ "There was nobody %.", "I looked around %. Nobody!", "^? Empty!" },
				{ "I didn't see anybody.", "Nobody. Not a soul.", "I was busy, I saw nobody." },
				{ "@ was right next to the capsule!", "@ stood there, right beside it!", "I saw @ close to the capsule." },
				{ "@ came out of a vent %!", "@ was in the VENTS! ^!", "Who climbs through vents? @ does! ^!" },
				{ "I saw @ working %.", "@ was busy %. A real job!", "@ did a job %, I was there." },
				{ "@ was following me.", "@ was after me all the time!", "Why does @ keep following me?" },
				{ "@ found it awfully fast...", "Funny that @ was there first.", "And who found it? @. Again." },
				{ "I think so, too: @!", "Yes, @! I agree.", "@, exactly.", "Same here. It's @." },
				{ "@ said something else before!", "First this, then that. Right, @?", "Make up your mind, @!" },
				{ "Let's vote for @!", "@ has to go.", "Everyone, vote for @!", "I'm voting for @." },
				{ "@, who was with you?", "Anyone with you, @?", "Who can confirm that, @?" },
				{ "@, have you seen anyone?", "What did you see, @?", "@, who was around?" },
				{ "@, how do you know?", "Why do you say that, @?", "Any proof, @?" },
				{ "That's right. So what?", "Yes, that was me. And?", "True. Is that forbidden?" },
				{ "Just a feeling.", "I can't prove it.", "Call it instinct." },
				{ "I don't remember.", "No idea!", "Hmm... I don't know.", "Err... let me think..." },
				{ "Sorry, I mixed that up.", "Wait, no. I was wrong.", "Forget what I said before!" },
				{ "Thank you, @!", "See? @ knows it.", "At least @ believes me." },
				{ "@ broke something %!", "I saw @ at the machines, %! Sparks everywhere!", "That was no work @ did %!", "@ is the one who breaks things! ^, I saw it!" },
				{ "@, what were you doing %?", "What was that %, @?", "@, those sparks % ... what was that?" },
				{ "I've never seen @ work.", "Does @ ever do a job?", "@ just walks around all day." },
				{ "@ is ALWAYS %. Every time!", "%, again, @? Really?", "Funny. @ always says that: %." },
				{ "Who was %?", "Was anybody %?", "Has anyone seen somebody %?" },
				{ "Where was everybody?", "One after another: where were you?", "Everyone, where were you?" },
				{ "Please, you've got to believe me!", "I'm one of you, I swear!", "You can trust me. Really!" },
				{ "If it isn't @, throw me out next!", "I'd bet all my rings that it's @!", "It's @, or I'll eat my shoes!" },
				{ "I'm not so sure that it's @.", "@? I don't think so.", "Wait. What if it isn't @?" },
				{ "@, let's stay together!", "@, stick with me!", "@, we'll go together from here on." },
				{ "Nobody walks around alone!", "Let's all stay in pairs!", "Always two of us together, OK?" },
				{ "Keep an eye on @!", "Somebody should follow @.", "Don't let @ out of your sight!" },
				{ "Let's think about it calmly.", "One at a time, please!", "Don't panic!", "No shouting, please." },
				{ "My rings are on the ghost of Sandopolis.", "Can we eat first?", "I blame the Flickies.", "Is it too late to get off?", "Whoever it was: nice shoes!" },
				{ "Let's skip this one.", "We don't know enough.", "I'd rather wait." },
				{ "Last time, @ got the wrong one thrown out!", "@ was SO sure last time. And wrong!", "Don't listen to @! Remember last time?", "Innocent, and gone! Thanks to @." },
				{ "With me, @? I never saw you!", "@, you were NOT with me!", "Me? With @? Since when?" },
				{ "@? I saw you %!", "Funny, @. I saw you %.", "But you were %, @!", "Then who was that %, @? Your twin?" },
				{ "It can't be @, we were together!", "@ was with me the whole time!", "No way. I had @ next to me all the time." },
				{ "That can't be. @ was %!", "@? But I saw them %!", "No, no. @ was %." },
				{ "@, before that it was %!", "Wait, @. Didn't you say % before?", "First %, and now somewhere else, @?" },
				{ "And what about me, @? I was %!", "I was % too, @. Didn't you see me?", "Nobody? I waved at you %, @!" },
				{ "There's no vent %, @!", "A vent %? There isn't one, @." },
				{ "I came from #.", "I'd just been %.", "From #, why?" },
				{ "I was on the way to #.", "I had to go to #.", "To #. There's still work to do!" },
				{ "I had this to do %: *.", "My job %: *. Done!", "^. *. You're welcome!" },
				{ "I haven't done a single job yet...", "Work? I was just about to start!", "Nothing yet. I got lost." },
				{ "@ was % just before the alarm!", "Right before the alarm, I saw @ %.", "A moment before that, @ was %!" },
				{ "I trust @.", "@ seems fine to me.", "@. If I had to pick one." },
				{ "No idea. You all look so innocent.", "I really don't know yet.", "If I only knew!", "Ask me again next time." },
				{ "Sure, @. You're fine.", "Yes, @. We're good.", "@, I'd lend you my rings." },
				{ "You, @? Not really.", "Trust you, @? Ha!", "@... let me think. No." },
				{ "I'm the *!", "If you must know: *.", "*, that's me." },
				{ "Nothing special, I'm just one of the crew.", "No special role. I do my jobs.", "Just a normal passenger!" },
				{ "I had a tracker on @: %!", "My tracker says that @ was %.", "Tracked @ the whole time. Last stop: #." },
				{ "My scanner says somebody's gone!", "Bad news from my scanner!", "My scanner went off. We've lost someone!" },
				{ "@, where were you going?", "Where did you want to go, @?", "And where to, @?" },
				{ "@, which job did you do?", "What have you done so far, @?", "Any work done, @?" },
				{ "@, whom do you trust?", "Is there anyone you trust, @?" },
				{ "@, who do you think it is?", "Any idea who it is, @?", "What do you think, @?" },
				{ "@, do you trust me?", "Are we good, @?", "Do you believe me, @?" },
				{ "@, what's your role?", "Do you have a special role, @?", "What are you here for, @?" },
				{ "Who are we voting for?", "So, who are we voting out?", "Whom do we vote for?" },
				{ "Does anybody have proof?", "Has anyone really SEEN something?", "Any proof? Anyone?" },
				{ "Should we skip this one?", "Do we skip?", "Skip? Or is somebody sure?" },
				{ "Who has a special role?", "What are your roles?", "Tell us your roles, everyone!" },
				{ "No proof, sorry.", "I haven't seen anything for sure.", "Proof? I wish I had some." },
				{ "I have PROOF: it's @!", "Yes! I can prove it was @!", "Proof? I've got some. It's @!" },
				{ "Who saw @ last?", "Where was @ before that?", "Did anyone see @ before it happened?" },
				{ "I last saw @ %.", "@ was % when I walked by.", "@? A while ago, %." },
				{ "I haven't seen @ at all.", "@? No, not since the last time.", "Sorry, I never met @ this time." },
				{ "Are you the spy, @?", "@, be honest: is it you?", "It's you, @, isn't it?" },
				{ "@, did you see me?", "You saw me, @, didn't you?", "@, can you say where I was?" },
				{ "Yes, @, you were %.", "I saw you %, @. That's true.", "@ was %, I can confirm that." },
				{ "No, I didn't see you, @.", "You, @? Not that I remember.", "Sorry, @. I don't know where you were." },
				{ "It was Robotnik! He's behind you!", "Robotnik! Right behind you!", "I smell eggs. Robotnik is here!", "What if it's Robotnik himself?", "Did anybody else hear that laugh?" },
				{ "Ho ho ho! I mean... how funny!", "That pesky hedgehog! Er, I mean... our dear friend.", "Of course not! I've got an IQ of 300. Um, 30.", "My beautiful ship! I mean... our ship.", "Snooping as usual, I see!" },
				{ "I couldn't see a thing, it was too dark!", "In that darkness? Anybody could've done it!", "It was pitch-black! What should I have seen?" },
				{ "I was on my way to fix it!", "Somebody had to repair it, so I ran there.", "The alarm went off, so I went to help!" },
				{ "I got lost. This place is huge!", "Honestly? I took the wrong spring.", "All these rooms look the same to me!", "I was looking for the bathroom, OK?" },
				{ "I ran away! Somebody was after me!", "Somebody followed me, so I ran.", "I heard something creepy and ran off." },
				{ "That's just a coincidence!", "Wrong place, wrong time. That's all.", "Pure bad luck, I swear!" },
				{ "Come along and watch me work!", "Follow me around if you like. You'll see!", "Stay with me next time, then you'll know." },
				{ "If it was me, @, you'd be in a capsule by now!", "@, we were alone, and you're still here!", "I had every chance to get @. And did I?" },
				{ "@ wants to frame me!", "@ just wants to get rid of me!", "Why does @ want me out so badly?", "Ask yourselves why it's always @ who blames me!" },
				{ "@ was much too far away!", "It can't be @, that's way too far!", "@? On the other side of the place?" },
				{ "OK, @, that makes sense.", "Fine, @. I believe you.", "Good point, @." },
				{ "That makes no sense, @.", "Hm. That sounds odd, @.", "@, that doesn't add up." },
				{ "@ hasn't said a word yet!", "Why is @ so quiet?", "And @? Not a single word!" },
				{ "@ is covering for somebody!", "Why does @ protect them?", "@ and somebody else are in it together!" },
				{ "Let @ explain it first!", "Wait! What does @ say?", "Give @ a chance to talk!" },
				{ "Last chance, @: the truth!", "@, out with it! What did you do?", "Tell us everything, @. Now!" },
				{ "Let's all meet %!", "Everybody goes to # afterwards!", "Meet me %, all of you!", "We're safe if we're all %." },
				{ "Let's finish the jobs! Then we've won.", "Less talking, more working!", "Back to work, and stay in sight!" },
				{ "Self report! It was @!", "@ did it, and then reported it. Self report!", "That's a self report if I've ever seen one, @!", "Nobody else was there. Self report, @!" },
				{ "Why would I report my own capsule?", "If it was me, I'd have run away!", "I report it, and that's the thanks I get?", "A self report? I was just the first one there!" },
				{ "@ only found it. That's helpful!", "A spy would've run away. @ is fine.", "Somebody had to find it, and it was @. So what?" },
				{ "The vitals say that somebody's gone!", "I looked at the vitals. We've lost someone!", "Check the vitals! One of us is missing!" },
				{ "You've got it ALL WRONG!", "HOLD IT! You've got it all WRONG!", "NO! That's not how it was AT ALL!", "STOP! You're making a HUGE mistake!" },
				{ "LISTEN! I was % with @! Ask them!", "@ can PROVE it! We were %!", "My alibi is @! % the WHOLE time!" },
				{ "I was %, doing THIS: *! Go and look!", "% there's a job I've DONE: *!", "Here's what I did %: *. THAT'S my proof!" },
				{ "TAKE THAT! I saw EVERYTHING, @!", "It was YOU, @, and I can PROVE it!", "I was THERE, @! There's NO way out!", "Give it UP, @! I saw you DO it!" },
				{ "THE VENTS, @! You came out of one %!", "EXPLAIN THIS, @: the vent %!", "@ climbed out of a VENT %! I SAW it!" },
				{ "*" }
			};
			static const char* const TO_WAWARIO[NUM_WAWARIO_TALKS] =
			{
				"Get OUT of here, Wawario!", "Wawario is right!", "What do YOU think, Wawario?", "Nobody asked you, Wawario!", "Who let Wawario in?!", "HE's the spy! It's Wawario!",
				"Where were you, Wawario?", "Please stop talking, Wawario!", "Nice cap, Wawario!", "Want some garlic, Wawario?", "What's two plus two, Wawario?", "Was that YOU, Wawario?! It stinks!",
				"Take that cap off, Wawario!", "How can you SEE anything, Wawario?", "You have no EYES, Wawario!", "Then who am I, Wawario?!", "Is the cap wearing YOU, Wawario?",			// About the cap
				"Is that SOUP in your shoe, Wawario?", "Soup goes in a BOWL, Wawario!", "Shoes aren't bowls, Wawario!", "...what flavor, Wawario?", "Give me a spoon, Wawario!",			// About soup
				"Give my shoe back, Wawario!", "That's not how shoes work, Wawario!", "You only have TWO feet, Wawario!", "It doesn't even FIT you, Wawario!", "Keep it! Take BOTH, Wawario!",			// About a stolen shoe
				"Are you even the REAL Wawario?", "Prove you're Wawario, Wawario!", "That's a picture of a ham, Wawario!", "So the HAM is Wawario, Wawario?", "I'm voting for the ham, Wawario!",			// About the real one
				"Can you even COUNT, Wawario?", "LUNCH isn't a number, Wawario!", "...that's ALMOST right, Wawario.", "So, lunch PLUS lunch, Wawario?", "You've SOLVED math, Wawario!",			// About numbers
				"That's MY chair, Wawario!", "You BROKE it, Wawario!", "Chairs need LEGS, Wawario!", "Is my chair a SNAKE now, Wawario?", "I'm scared of my chair, Wawario!",			// About a chair
				"Who are you TALKING to, Wawario?", "That's a LAMP, Wawario!", "You can't MARRY a lamp, Wawario!", "Just turn her off, Wawario!", "I'm sorry, Mrs. Wawario!",			// About a lamp
				"Where are you FROM, Wawario?", "Nobody's born in a fridge, Wawario!", "Your family is YOGURT, Wawario?", "How IS your brother, Wawario?", "Say hi to the yogurt, Wawario!",			// About his family
				"You owe me RINGS, Wawario!", "Just ONE ring, Wawario!", "That's an ONION, Wawario!", "I don't WANT an onion, Wawario!", "Now I owe YOU onions, Wawario?!",			// About rings
				"Why are you YELLING, Wawario?", "Use your INDOOR voice, Wawario!", "whisper, wawario... like this...", "WHY AM I YELLING NOW, WAWARIO?!", "I CAN'T STOP, WAWARIO! HELP!",			// About yelling
				"What happened to the DOOR, Wawario?", "You walked THROUGH it, Wawario!", "You could have KNOCKED, Wawario!", "Apologize to the door, Wawario!", "The door says it's OK, Wawario!",			// About a door
				"Then YOU find the spy, Wawario!", "A crate can't be a spy, Wawario!", "It's full of SOCKS, Wawario!", "It WAS very quiet, Wawario...", "Throw out the CRATE, Wawario!",			// About a crate
				"The sea is NOT a soup, Wawario!", "Soup is HOT, Wawario!", "People SWIM in the sea, Wawario!", "So what's the BEACH, Wawario?", "I've been SWIMMING in soup, Wawario?!",			// About the sea
				"What does that even MEAN, Wawario?", "That makes NO sense, Wawario!", "Did you really just say that, Wawario?", "Are you feeling OK, Wawario?", "I'm lost. Are YOU lost, Wawario?", "Is this a joke, Wawario?", "Say that again, Wawario? Slowly?", "You don't even work here, Wawario!",		// Confused
				"Don't lick that, Wawario!", "My head hurts, Wawario!", "I'm telling your mom, Wawario!", "You're getting DUMBER, Wawario!", "This is a MEETING, Wawario!", "Can we get another Wawario?", "Make it STOP! Wawario, stop!", "Fight me, Wawario! After lunch!",		// Annoyed
				"There's a SPY here, Wawario!", "PLEASE, Wawario! The SPY!", "I forgot who's gone, Wawario...", "I give up. You win, Wawario.", "I was smart before this, Wawario!", "Wait. Wawario has a POINT!", "I can hear COLORS, Wawario!", "Just let us VOTE, Wawario!",		// Desperate
				"WAWA!", "WAWA? WAWAWA!", "ALL HAIL KING WAWARIO!", "Wawario, I AM the sandwich!", "MY name is Wawario now!", "WAAAAAAAAAAAAAAA!", "Who AM I, Wawario?!", "Marry my crate, Wawario!"		// And that was it
			};
			int numVariants = 1;
			while (numVariants < NUM_VARIANTS && nullptr != TEXTS[(int)line.mSay][numVariants])
				++numVariants;
			const char* const direct = line.mIsDirect ? getDirectText(line) : nullptr;
			const std::string source = (nullptr != direct) ? direct : TEXTS[(int)line.mSay][line.mVariant % numVariants];
			std::string text;
			for (const char ch : source)
			{
				if (ch == '@')
					text += (line.mWho >= 0) ? names[line.mWho] : std::string("...");
				else if (ch == '#')
					text += getPlaceText(line.mPlace, false);
				else if (ch == '*')
				{
					if (line.mSay == Say::WAWARIO)
						text += TO_WAWARIO[std::max((int)line.mExtra, 0) % NUM_WAWARIO_TALKS];
					else if (line.mSay == Say::MYROLE)
						text += getRoleName((Role)std::max((int)line.mExtra, 0));
					else
						text += (line.mExtra >= 0) ? getMap().mStations[line.mExtra % NUM_STATIONS].mName : "...";
				}
				else if (ch == '%' || ch == '^')
					text += getPlaceText(line.mPlace, true, (ch == '^'));
				else
					text += ch;
			}
			const size_t dots = text.find("....");
			if (dots != std::string::npos)
				text.erase(dots, 1);
			return text;
		}


		int Game::getWawarioStep() const
		{
			const int count = (int)std::count_if(mLines.begin(), mLines.end(), [](const Line& line) { return line.mSay == Say::WAWARIO; });
			return (count < 2) ? count : std::min(count / 2 + 1, 4);
		}

		int Game::getNextArgument() const
		{
			// -1 if there's nothing left to say about it. As if there had been anything
			if (mArgument < 0)
				return -1;
			const int first = NUM_WAWARIO_FIRST + mArgument * ARGUMENT_LENGTH;
			int next = first;
			for (const Line& line : mLines)
			{
				if (line.mSay == Say::WAWARIO && line.mExtra >= next && line.mExtra < first + ARGUMENT_LENGTH)
					next = line.mExtra + 1;
			}
			return (next < first + ARGUMENT_LENGTH) ? next : -1;
		}

		std::vector<int> Game::getWawarioTalks() const
		{
			std::vector<int> talks;
			const uint32_t start = mLines.empty() ? 0 : (mLines[0].mTick / 7);
			if (mArgument >= 0)
			{
				if (getNextArgument() >= 0)
					talks.push_back(getNextArgument());
			}
			else
			{
				for (uint32_t k = 0; k < NUM_ARGUMENTS && talks.size() < 6; ++k)
				{
					const uint32_t argument = (start + k * 5) % NUM_ARGUMENTS;
					if ((mArguments >> argument & 1) == 0)
						talks.push_back(NUM_WAWARIO_FIRST + (int)argument * ARGUMENT_LENGTH);
				}
			}
			const int step = getWawarioStep();
			for (int k = 0; k < NUM_WAWARIO_REACTIONS && step > 0 && talks.size() < 9; ++k)
				talks.push_back(FIRST_REACTION + (step - 1) * NUM_WAWARIO_REACTIONS + k);
			for (uint32_t k = 0; talks.size() < 12; ++k)
				talks.push_back((int)((start + k * 5) % NUM_WAWARIO_FIRST));
			return talks;
		}

		uint32_t Game::random(uint32_t range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (range == 0) ? 0 : ((mRandom >> 3) % range);
		}

		void Game::addEvent(Event event, int who)
		{
			if (mEvents.size() < 64)
				mEvents.push_back({ event, who });
		}

		bool Game::takeEvent(EventInfo& outEvent)
		{
			if (mEvents.empty())
				return false;
			outEvent = mEvents.front();
			mEvents.erase(mEvents.begin());
			return true;
		}

		void Game::setPhase(Phase phase)
		{
			mPhase = phase;
			mPhaseTicks = 0;
		}

		void Game::start(const Setup& setup)
		{
			*this = Game();
			mSetup = setup;
			useMap(setup.mMap);
			mDarkTick = mBrokenTick = 0;
			mBrokenRoom = -1;
			mLightTicks = LIGHT_TICKS;
			mSetup.mPlayers = std::max(4, std::min(setup.mPlayers, MAX_PLAYERS));
			mSetup.mSpies = std::max(1, std::min(setup.mSpies, (mSetup.mPlayers - 1) / 3));
			mRandom = setup.mSeed * 2654435761u | 1;
			for (int k = 0; k < 8; ++k)
				random(2);
			const int count = mSetup.mPlayers;
			mPlayers.resize((size_t)count);
			mMinds.resize((size_t)count);

			// Who's there: the humans have chosen, the others are mixed
			const int humans = std::max(1, std::min(setup.mHumans, count));
			mSetup.mHumans = humans;
			std::vector<int> chosen(1, setup.mCharacter);
			for (int k = 1; k < humans; ++k)
				chosen.push_back(setup.mOthers[k]);
			std::vector<int> cast;
			for (int k = 0; k < MAX_PLAYERS; ++k)
			{
				if (std::find(chosen.begin(), chosen.end(), k) == chosen.end())
					cast.push_back(k);
			}
			for (size_t k = cast.size() - 1; k > 0; --k)
				std::swap(cast[k], cast[random((uint32_t)k + 1)]);
			for (int k = 0; k < count; ++k)
			{
				mPlayers[k].mCharacter = (uint8_t)((k < humans) ? chosen[k] : cast[k - humans]);
				mPlayers[k].mIsHuman = (k < humans && !setup.mAllBots);
			}

			int spies = mSetup.mSpies;
			const Role wanted = (humans == 1 && setup.mHasRoles) ? setup.mWanted : Role::NONE;
			const int part = (wanted == Role::NONE) ? setup.mRole : isSpyRole(wanted) ? 2 : 1;
			if (part == 2)
			{
				mPlayers[(humans > 1) ? random((uint32_t)humans) : 0].mIsSpy = true;
				--spies;
			}
			else if (setup.mRole == 3)
			{
				// Friends against the rest of the ship
				for (int left = humans; left > 0 && spies > 0; --left)
				{
					int pick = (int)random((uint32_t)left);
					for (int k = 0; k < humans; ++k)
					{
						if (mPlayers[k].mIsSpy || pick-- > 0)
							continue;
						mPlayers[k].mIsSpy = true;
						--spies;
						break;
					}
				}
			}
			while (spies > 0)
			{
				const int index = (int)random((uint32_t)count);
				if (mPlayers[index].mIsSpy || (index < humans && part == 1))
					continue;
				mPlayers[index].mIsSpy = true;
				--spies;
			}

			for (int k = 0; k < count; ++k)
			{
				Player& player = mPlayers[k];
				player.mCooldown = FIRST_COOLDOWN + (player.mIsHuman ? 0 : (int)random(8 * TICKS));
				// Spies have a list, too, for pretending
				std::vector<int> stations;
				for (int i = 0; i < NUM_STATIONS; ++i)
					stations.push_back(i);
				for (int i = 0; i < mSetup.mJobs; ++i)
				{
					const size_t pick = random((uint32_t)stations.size());
					Job job;
					job.mStation = (int8_t)stations[pick];
					stations.erase(stations.begin() + pick);
					player.mJobs.push_back(job);
				}
				for (int i = 0; i < count; ++i)
					mMinds[k].mSuspicion[i] = 0.25f + randomFloat() * 0.1f;
				mMinds[k].mPause = 20 + (int)random(100);
				// In a different mood each time
				Personality& traits = mMinds[k].mTraits;
				traits = PERSONALITIES[player.mCharacter];
				const auto vary = [&](float& value, float range, float highest)  { value = std::max(0.1f, std::min(value + (randomFloat() * 2.0f - 1.0f) * range, highest)); };
				vary(traits.mGullible, 0.20f, 1.0f);
				vary(traits.mTalkative, 0.15f, 1.0f);
				vary(traits.mBold, 0.22f, 1.0f);
				vary(traits.mEyes, 0.10f, 1.0f);
				vary(traits.mWork, 0.10f, 1.4f);
				chooseStyle(k);
			}
			while ((int)mTricks.size() < 1 + mSetup.mSpies * TRICKS_PER_SPY)
			{
				Job trick;
				trick.mStation = (int8_t)random(NUM_STATIONS);
				bool isNew = true;
				for (const Job& other : mTricks)
					isNew = isNew && (getMap().mStations[other.mStation].mRoom != getMap().mStations[trick.mStation].mRoom);
				if (isNew)
					mTricks.push_back(trick);
			}
			mSabotagePause = SABOTAGE_PAUSE;

			// Sometimes, Robotnik doesn't leave it to his badniks. Nobody gets to know, not even the other spies
			{
				std::vector<int> spyList;
				for (int k = 0; k < count; ++k)
				{
					if (mPlayers[k].mIsSpy)
						spyList.push_back(k);
				}
				const int pick = spyList[random((uint32_t)spyList.size())];
				if (random(5) == 0 && !mPlayers[pick].mIsHuman)
					mRobotnik = pick;
			}
			if (mSetup.mHasRoles)
				giveRoles();
			placeEveryone();
			if (mSetup.mWantsVisitor)
				mVisitTicks = 5 * TICKS;
			else if (random(8) == 0)
				mVisitTicks = (15 + (int)random(75)) * TICKS;
			setPhase(Phase::PLAYING);
		}

		int Game::getTricksDone() const
		{
			int done = 0;
			for (const Job& trick : mTricks)
				done += trick.mDone ? 1 : 0;
			return done;
		}

		int Game::getTrick(int index) const
		{
			const Player& player = mPlayers[index];
			if (!player.mIsSpy || player.mIsOut)
				return -1;
			for (const Job& trick : mTricks)
			{
				const Station& station = getMap().mStations[trick.mStation];
				if (!trick.mDone && isAt(player, station))
					return trick.mStation;
			}
			return -1;
		}

		bool Game::isWatched(int spy) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != spy && !mPlayers[k].mIsOut && !isFriend(spy, k) && !isAbsorbed(k) && canSee(spy, k))
					return true;
			}
			return false;
		}

		void Game::finishTrick(int spy)
		{
			for (Job& trick : mTricks)
			{
				if (trick.mStation == mPlayers[spy].mStation)
					trick.mDone = true;
			}
			mPlayers[spy].mStation = -1;
			mPlayers[spy].mTampers = false;
			addEvent(Event::TRICK);

			// Something that was in order isn't anymore
			std::vector<Job*> jobs;
			for (Player& player : mPlayers)
			{
				for (Job& job : player.mJobs)
				{
					if (job.mDone && !player.mIsSpy && !isNeutralRole(player.mRole))
						jobs.push_back(&job);
				}
			}
			if (!jobs.empty())
				jobs[random((uint32_t)jobs.size())]->mDone = false;
			checkEnding();
		}

		void Game::placeEveryone()
		{
			int place = 0;
			int active = 0;
			for (const Player& player : mPlayers)
				active += player.mIsOut ? 0 : 1;
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				Player& player = mPlayers[k];
				player.mSpeedX = 0.0f;
				player.mSpeedY = 0.0f;
				player.mStation = -1;
				player.mRepairs = false;
				player.mTampers = false;
				player.mWorkTicks = 0;
				player.mVent = -1;
				player.mActiveTicks = 0;
				player.mLooksLike = -1;
				player.mTracks = -1;
				player.mShieldTicks = 0;
				player.mSample = -1;
				player.mHypnoTicks = 0;
				player.mHackTicks = 0;
				player.mStunTicks = player.mDizzyTicks = player.mStinkTicks = 0;
				player.mMarked = false;
				player.mChecks = false;
				player.mStillTicks = 0;
				player.mBaitTicks = 0;
				player.mOutTick = 0;			// Everybody knows about that by now
				Mind& mind = mMinds[k];
				mind.mPlan = Plan::IDLE;
				mind.mPlanTicks = 0;
				mind.mPause = 15 + (int)random(80);
				mind.mStuck = 0;
				mind.mLurks = false;
				if (player.mIsOut)
					continue;
				// Around the table
				const int half = active / 2;
				const int chair = (active > 12) ? 22 : 26;
				const int offset = (place < half) ? -(half - place) * chair - 14 : (place - half) * chair + 40;
				player.mX = (float)(getMap().mButtonX - 13 + offset);
				player.mY = (float)getFloor(getMap().mHall / getMap().mPerDeck);
				player.mOnGround = true;
				player.mRolling = false;
				player.mToRight = (offset < 0);
				++place;
			}
		}

		int Game::countActive(bool spies) const
		{
			int count = 0;
			for (const Player& player : mPlayers)
				count += (!player.mIsOut && player.mIsSpy == spies) ? 1 : 0;
			return count;
		}

		int Game::getWorkPercent() const
		{
			int done = 0;
			int total = 0;
			for (const Player& player : mPlayers)
			{
				if (player.mIsSpy || isNeutralRole(player.mRole))
					continue;
				done += player.getJobsDone();
				total += (int)player.mJobs.size();
			}
			return (total == 0) ? 0 : (done * 100 / total);
		}

		int Game::getRepairPercent() const	{ return std::min(mRepair * 100 / REPAIR_TICKS, 100); }

		float Game::getVision(int index) const
		{
			const Player& player = mPlayers[index];
			if (player.mIsOut)
				return 9999.0f;
			return isHunter(index) ? VISION : (mSabotage == Sabotage::LIGHTS) ? VISION_DARK : (VISION_DARK + (VISION - VISION_DARK) * getLight(player.getDeck()));
		}

		float Game::getLight(int deck) const
		{
			if (getMap().mLevers.mCount == 0 || deck < getMap().mBrightDecks)
				return 1.0f;
			return std::min((float)mLightTicks / (float)(LIGHT_TICKS * 2 / 3), 1.0f);		// It stays bright for a while
		}

		bool Game::canSeePlace(int from, float x, int deck) const
		{
			const Player& player = mPlayers[from];
			if (player.mIsOut)
				return true;
			const int room = player.getRoom();
			if (deck != room / getMap().mPerDeck || std::fabs(x - player.mX) > getVision(from))
				return false;
			if (isAbsorbed(from))
				return false;
			if (isInside(room, x))
				return true;
			// Through the doorway
			const int column = room % getMap().mPerDeck + (x > player.mX ? 1 : 0);
			const float wall = (float)(column * ROOM_WIDTH);
			return !isShut(deck, column) && std::fabs(player.mX - wall) < DOORWAY;
		}

		bool Game::canSee(int from, int to) const
		{
			const Player& other = mPlayers[to];
			if (from == to)
				return true;
			if (other.mVent >= 0 || mPlayers[from].mVent >= 0)
				return false;
			if (isInvisible(to) && !mPlayers[from].mIsSpy && !mPlayers[from].mIsOut)
				return false;
			if (other.mIsOut)
				return mPlayers[from].mIsOut && !other.mWasThrown;
			if (other.mModifier == Modifier::SHY && other.mStillTicks > 2 * TICKS && !mPlayers[from].mIsOut && std::fabs(other.mX - mPlayers[from].mX) > 60.0f)
				return false;
			return canSeePlace(from, other.mX, other.getDeck());
		}

		int Game::getVictim(int index) const
		{
			const Player& spy = mPlayers[index];
			if (!isHunter(index) || spy.mIsOut || spy.mCooldown > 0 || spy.mVent >= 0 || spy.mHackTicks > 0 || spy.mChecks || (spy.mRole == Role::PHANTOM && spy.mActiveTicks > 0) || mPhase != Phase::PLAYING)
				return -1;
			int best = -1;
			float bestDistance = CAPTURE_REACH;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == index || other.mIsOut || isFriend(index, k) || other.mVent >= 0 || other.mStunTicks > 0 || std::fabs(other.mY - spy.mY) > 40.0f || other.getDeck() != spy.getDeck())
					continue;
				const float distance = std::fabs(other.mX - spy.mX);
				if (distance <= bestDistance)
				{
					best = k;
					bestDistance = distance;
				}
			}
			return best;
		}

		int Game::getStation(int index) const
		{
			const Player& player = mPlayers[index];
			if (player.mIsOut ? (isHunter(index) || isNeutral(index)) : (isHunter(index) && !player.mIsHuman))
				return -1;
			const int trick = getTrick(index);
			if (trick >= 0)
				return trick;
			for (const Job& job : player.mJobs)
			{
				const Station& station = getMap().mStations[job.mStation];
				if (!job.mDone && isAt(player, station))
					return job.mStation;
			}
			return -1;
		}

		Game::Action Game::getAction(int index) const
		{
			const Player& player = mPlayers[index];
			if (mPhase != Phase::PLAYING)
				return Action::NONE;
			if (player.mVent >= 0)
				return Action::LEAVE_VENT;
			if (player.mHackTicks > 0)
				return Action::NONE;
			const int room = player.getRoom();
			if (!player.mIsOut)
			{
				for (const Capsule& capsule : mCapsules)
				{
					if (capsule.mDeck == room / getMap().mPerDeck && std::fabs(capsule.mX - player.mX) < 60.0f && canSeePlace(index, capsule.mX, capsule.mDeck))
						return Action::REPORT;
				}
				if (mSabotage != Sabotage::NONE && room == getRepairRoom(mSabotage) && std::fabs(player.mX - (float)getRepairX(mSabotage)) <= USE_REACH)
					return Action::REPAIR;
			}
			if (getStation(index) >= 0)
				return Action::WORK;
			if (player.mIsOut)
				return Action::NONE;
			if (room == getMap().mVitalsRoom && mSabotage != Sabotage::COMMS && player.mOnGround && (int)player.mY == getFloor(player.getDeck()) && std::fabs(player.mX - (float)getMap().mVitalsX) <= USE_REACH)
				return Action::VITALS;
			for (const Lever& lever : getMap().mLevers)
			{
				if (lever.mRoom == room && mLightTicks < LIGHT_TICKS - 5 * TICKS && mSabotage != Sabotage::LIGHTS && player.mOnGround && std::fabs(player.mX - (float)lever.mX) <= USE_REACH)
					return Action::LEVER;
			}
			if ((player.mIsSpy || (player.mRole == Role::ENGINEER && player.mSkillTicks == 0 && !isBlocked(index))) && player.mOnGround)
			{
				for (const Vent& vent : getMap().mVents)
				{
					if (vent.mRoom == room && std::fabs(player.mX - (float)vent.mX) <= USE_REACH)
						return Action::VENT;
				}
			}
			if (room == getMap().mHall && player.mCalls > 0 && mSabotage != Sabotage::ENGINE && std::fabs(player.mX - (float)getMap().mButtonX) <= USE_REACH)
				return Action::BUTTON;
			return Action::NONE;
		}

		void Game::finishWork(int index)
		{
			Player& player = mPlayers[index];
			if (player.mStation < 0)
				return;
			if (player.mTampers)
			{
				finishTrick(index);
				return;
			}
			for (Job& job : player.mJobs)
			{
				if (job.mStation != player.mStation || job.mDone)
					continue;
				job.mDone = true;
				addEvent(Event::JOB_DONE, index);
				if (player.mIsSpy || isNeutral(index))
				{
					// All just for show. Most of them fall for it, but the bar hasn't moved at all
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != index && !mPlayers[k].mIsHuman && !mPlayers[k].mIsOut && canSee(k, index))
							suspect(k, index, (randomFloat() < mMinds[k].mTraits.mEyes * 0.25f) ? 0.10f : -0.06f);
					}
					continue;
				}
				// Those who look closely see the bar go up
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != index && !mPlayers[k].mIsHuman && !player.mIsOut && !mPlayers[k].mIsOut && canSee(k, index) && randomFloat() < mMinds[k].mTraits.mEyes * 0.35f)
						suspect(k, index, -0.12f);
				}
			}
			player.mStation = -1;
			checkEnding();
		}

		void Game::cancelWork(int index)
		{
			mPlayers[index].mStation = -1;
			mPlayers[index].mRepairs = false;
			mPlayers[index].mTampers = false;
			mPlayers[index].mChecks = false;
		}


		void Game::update(const Input* inputs)
		{
			useMap(mSetup.mMap);
			++mTick;
			++mPhaseTicks;
			switch (mPhase)
			{
				case Phase::PLAYING:	updatePlaying(inputs);  break;
				case Phase::ALARM:
					if (mPhaseTicks >= ALARM_TICKS)
						startTalking();
					break;
				case Phase::TALKING:	updateTalking();  break;
				case Phase::VOTING:
				{
					bool all = true;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (mPlayers[k].mIsOut)
							continue;
						if (!mPlayers[k].mIsHuman && mVotes[k] == NO_VOTE && mPhaseTicks >= mMinds[k].mVoteAt)
							vote(k, chooseVote(k));
						all = all && (mVotes[k] != NO_VOTE);
					}
					mAllVotedTicks = all ? (mAllVotedTicks + 1) : 0;		// The last one wants to be seen, too
					if (mPhaseTicks >= getVotingTicks() || mAllVotedTicks > 50)
						countVotes();
					break;
				}
				case Phase::REVEAL:
					if (mPhaseTicks >= (hasWawarioReturned() ? RETURN_TICKS : REVEAL_TICKS))
					{
						mCapsules.clear();
						mPrints.clear();
						mLightTicks = LIGHT_TICKS;
						mLines.clear();
			mArgument = -1;
						if (mEnding != Ending::NONE)
						{
							setPhase(Phase::OVER);
							addEvent(Event::OVER);
							break;
						}
						setPhase(Phase::PLAYING);
						checkEnding();
						if (mPhase == Phase::PLAYING)
							placeEveryone();
						if (hasWawarioReturned())
							mVisitTicks = 8 * TICKS + (int)random(25 * TICKS);		// And he's not done yet
						mIsWawarioThrown = false;
					}
					break;
				case Phase::OVER:
					break;
			}
		}

		void Game::updatePlaying(const Input* inputs)
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Player& player = mPlayers[k];
				player.mCooldown = std::max(player.mCooldown - ((player.mIsOut) ? 0 : 1), 0);
				updateSkills(k);
				if (player.mWasThrown && !player.mIsHuman)
				{
					// Out of the game, but not out of ideas: a spy still helps the one who's left
					if (player.mIsSpy && mSabotage == Sabotage::NONE && mSabotagePause == 0 && random(12 * TICKS) == 0)
						startSabotage(k, (random(3) == 0) ? Sabotage::ENGINE : (random(2) == 0) ? Sabotage::LIGHTS : Sabotage::COMMS);
					else if (player.mIsSpy && mDoorPause == 0 && random(9 * TICKS) == 0)
						startSabotage(k, Sabotage::DOORS, (int)random(NUM_ROOMS));
					continue;
				}
				if (!player.mIsOut && ((mTick + (uint32_t)k) % 8) == 0)
				{
					takeNotes(k);
					if (!player.mIsHuman)
						look(k);
				}
				Input input = player.mIsHuman ? inputs[k] : think(k);
				player.mStinkTicks = std::max(player.mStinkTicks - 1, 0);
				if (player.mStunTicks > 0)
				{
					--player.mStunTicks;
					input = Input();
				}
				else if (player.mDizzyTicks > 0)
				{
					--player.mDizzyTicks;
					input.mMove = -input.mMove;
				}
				act(k, input);
				if (mPhase != Phase::PLAYING)
					return;
				move(k, input);
				if (player.mBaitTicks > 0 && --player.mBaitTicks == 0 && !player.mIsOut)
				{
					callMeeting(k, player.getRoom());		// They just had to touch it
					return;
				}
			}
			updateBombs();
			if (mPhase != Phase::PLAYING)
				return;
			updateVisitor();
			if (mPhase != Phase::PLAYING)
				return;

			mNoise.mTicks = std::max(mNoise.mTicks - 1, 0);
			if (mSabotage != Sabotage::LIGHTS)
				mLightTicks = std::max(mLightTicks - 1, 0);
			if (mSabotage == Sabotage::LIGHTS || (getMap().mLevers.mCount != 0 && mLightTicks < LIGHT_TICKS / 3))
				mDarkTick = mTick;
			if (mSabotage != Sabotage::NONE)
			{
				mBrokenTick = mTick;
				mBrokenRoom = getRepairRoom(mSabotage);
			}
			while (!mPrints.empty() && (mTick - mPrints.front().mTick > (uint32_t)PRINT_TICKS || mPrints.size() > MAX_PRINTS))
				mPrints.pop_front();
			if (mSabotagePause > 0 && mSabotage == Sabotage::NONE)
				--mSabotagePause;
			if (mSabotage != Sabotage::NONE)
			{
				int repairs = 0;
				for (const Player& player : mPlayers)
					repairs = std::max(repairs, !player.mRepairs ? 0 : (player.mRole == Role::ENGINEER && mSabotage != Sabotage::COMMS) ? 2 : 1);
				mRepair += repairs;
				if (mRepair >= REPAIR_TICKS)
				{
					mSabotage = Sabotage::NONE;
					mSabotagePause = SABOTAGE_PAUSE;
					for (Player& player : mPlayers)
						player.mRepairs = false;
					addEvent(Event::REPAIRED);
				}
				else if (mSabotage == Sabotage::ENGINE && --mSabotageTicks <= 0)
				{
					mEnding = Ending::ENGINE;
					setPhase(Phase::OVER);
					addEvent(Event::OVER);
				}
			}
		}

		void Game::move(int index, const Input& input)
		{
			Player& player = mPlayers[index];
			if (player.mVent >= 0)
			{
				++player.mVentTicks;
				return;
			}
			const bool busy = isBusy(player);
			const int direction = busy ? 0 : input.mMove;
			const float braking = player.mIsOut ? BRAKING : getBraking(player.getRoom(), player.mOnGround);
			if (direction != 0)
			{
				player.mToRight = (direction > 0);
				const bool turns = (player.mSpeedX != 0.0f && (player.mSpeedX > 0.0f) != (direction > 0));
				player.mSpeedX += (float)direction * (turns ? std::max(braking, ACCELERATION) : ACCELERATION);
			}
			else
			{
				player.mSpeedX = (player.mSpeedX > 0.0f) ? std::max(player.mSpeedX - braking, 0.0f) : std::min(player.mSpeedX + braking, 0.0f);
			}
			const float top = player.mIsOut ? TOP_SPEED * 1.25f : (player.mModifier == Modifier::GIANT) ? TOP_SPEED * 0.8f : (player.mModifier == Modifier::MINI) ? TOP_SPEED * 1.15f : TOP_SPEED;
			player.mSpeedX = clampTo(player.mSpeedX, -top, top);
			const float before = player.mX;
			player.mX = clampTo(player.mX + player.mSpeedX, 14.0f, (float)(getMap().getWidth() - 14));
			player.mStillTicks = (player.mX == before && player.mOnGround) ? (player.mStillTicks + 1) : 0;
			if (!player.mIsOut)
			{
				// Shut doors
				const int column = (int)(before + 0.5f * (float)ROOM_WIDTH) / ROOM_WIDTH;		// The nearest one
				const float wall = (float)(column * ROOM_WIDTH);
				if (column > 0 && column < getMap().mPerDeck && isShut(player.getDeck(), column) && (std::fabs(player.mX - wall) < 12.0f || (player.mX < wall) != (before < wall)))
				{
					player.mX = (before < wall) ? std::min(player.mX, wall - 12.0f) : std::max(player.mX, wall + 12.0f);
					player.mSpeedX = 0.0f;
				}
			}

			if (player.mIsOut)
			{
				// A Flicky goes wherever it wants
				const float wanted = busy ? 0.0f : input.mUp ? -2.4f : input.mDown ? 2.4f : 0.0f;
				player.mSpeedY += clampTo(wanted - player.mSpeedY, -0.2f, 0.2f);
				player.mY = clampTo(player.mY + player.mSpeedY, 30.0f, (float)getFloor(getMap().mDecks - 1));
				player.mOnGround = false;
				return;
			}

			if (player.mOnGround && getMap().mRooms[player.getRoom()].mGround == Ground::SNOW && std::fabs(player.mX - player.mPrintX) >= (float)PRINT_STEP && (int)player.mY == getFloor(player.getDeck()))
			{
				// Even those who can't be seen leave them
				Print print;
				print.mX = (int16_t)player.mX;
				print.mDeck = (int8_t)player.getDeck();
				print.mToRight = (player.mSpeedX > 0.0f);
				print.mTick = mTick;
				if (std::fabs(player.mX - player.mPrintX) < 200.0f)
					mPrints.push_back(print);
				player.mPrintX = player.mX;
			}

			const int deck = player.getDeck();
			if (player.mOnGround)
			{
				if (findSurface(OUT, player.mX, player.mY, player.mY) < 0.0f)
					player.mOnGround = false;			// Over the edge
			}
			if (player.mOnGround && !busy)
			{
				const bool onFloor = ((int)player.mY == getFloor(deck));
				if (onFloor && (input.mUp || input.mJump))
				{
					for (const Shaft& shaft : getMap().mShafts)
					{
						if (shaft.mDeck == deck && std::fabs(player.mX - (float)shaft.mSpringX) < 18.0f)
						{
							player.mSpeedY = -SPRING_SPEED * std::sqrt(getMap().mGravity);
							player.mOnGround = false;
							player.mRolling = true;
							player.mSprung = true;
							addEvent(Event::SPRING, index);
							return;
						}
					}
				}
				if (input.mJump)
				{
					player.mSpeedY = -getJump(JUMP_SPEED);
					player.mOnGround = false;
					player.mRolling = true;
					player.mSprung = false;
					addEvent(Event::JUMP, index);
				}
				else if (input.mDown)
				{
					bool drops = !onFloor;
					for (const Shaft& shaft : getMap().mShafts)
						drops = drops || (onFloor && shaft.mDeck == deck + 1 && std::fabs(player.mX - (float)shaft.mTrapX) < (float)TRAP_WIDTH * 0.5f + 4.0f);
					if (drops)
					{
						player.mY += 2.0f;			// It's behind us now
						player.mSpeedY = 1.0f;
						player.mOnGround = false;
						player.mRolling = false;
					}
				}
			}
			if (!player.mOnGround)
			{
				if (player.mSpeedY < -getJump(SHORT_JUMP) && !input.mJumpHeld && player.mIsHuman && !player.mSprung)
					player.mSpeedY = -getJump(SHORT_JUMP);
				player.mSpeedY = std::min(player.mSpeedY + getGravity(), 7.0f);
				if (player.mSpeedY > 0.0f)
				{
					const float ground = findSurface(OUT, player.mX, player.mY, player.mY + player.mSpeedY);
					if (ground >= 0.0f)
					{
						player.mY = ground;
						player.mSpeedY = 0.0f;
						player.mOnGround = true;
						player.mRolling = false;
						return;
					}
				}
				player.mY += player.mSpeedY;
				const float ceiling = (float)(deck * DECK_HEIGHT + 27);
				if (getMap().mGravity < 1.0f && !player.mSprung && player.mSpeedY < 0.0f && player.mY < ceiling)
				{
					// High enough for a bump on the head
					player.mY = ceiling;
					player.mSpeedY = 0.0f;
				}
				if (player.mY < 30.0f)
				{
					player.mY = 30.0f;
					player.mSpeedY = std::max(player.mSpeedY, 0.0f);
				}
			}
		}

		void Game::act(int index, const Input& input)
		{
			Player& player = mPlayers[index];
			if (input.mSabotage != Sabotage::NONE)
				startSabotage(index, input.mSabotage, input.mRoom);
			if (input.mSpecial)
				useSkill(index);
			if (input.mOther)
				useOther(index);
			if (mPhase != Phase::PLAYING || player.mHackTicks > 0)
				return;

			if (player.mVent >= 0)
			{
				if (player.mVentTicks > 20 && input.mMove != 0)
				{
					const int next = getMap().mVents[player.mVent].mNext;
					player.mVent = (int8_t)((input.mMove > 0) ? next : getMap().mVents[next].mNext);		// There are three of them each
					player.mVentTicks = 0;
					player.mX = (float)getMap().mVents[player.mVent].mX;
					player.mY = (float)getFloor(getMap().mVents[player.mVent].mRoom / getMap().mPerDeck);
				}
				else if (player.mVentTicks > 10 && (input.mUse || input.mJump))
					leaveVent(index);
				return;
			}

			if (input.mCapture)
			{
				const int victim = getVictim(index);
				if (victim >= 0)
				{
					capture(index, victim);
					return;
				}
			}

			if (isBusy(player))
			{
				if (player.mRepairs && (mSabotage == Sabotage::NONE || (player.mIsHuman && (input.mUse || input.mJump))))
					player.mRepairs = false;
				if (player.mChecks)
				{
					if (mSabotage == Sabotage::COMMS || (player.mIsHuman && (input.mUse || input.mJump)))
						player.mChecks = false;
					else if (!player.mIsHuman && --player.mWorkTicks <= 0)
						finishVitals(index);
				}
				if (player.mStation >= 0 && !player.mIsHuman && --player.mWorkTicks <= 0)
				{
					if (player.mTampers)
						finishTrick(index);
					else if (isHunter(index))
						player.mStation = -1;
					else
						finishWork(index);
					if (mPhase != Phase::PLAYING)
						return;
				}
				return;
			}
			if (!input.mUse)
				return;
			switch (getAction(index))
			{
				case Action::REPORT:
				{
					for (const Capsule& capsule : mCapsules)
					{
						if (capsule.mDeck == player.getDeck() && std::fabs(capsule.mX - player.mX) < 60.0f)
						{
							callMeeting(index, getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)));
							return;
						}
					}
					break;
				}
				case Action::REPAIR:
					player.mRepairs = true;
					player.mSpeedX = 0.0f;
					break;
				case Action::WORK:
					player.mStation = (int8_t)getStation(index);
					player.mTampers = (getTrick(index) >= 0);
					player.mSpeedX = 0.0f;
					player.mWorkTicks = (int)((5.0f + randomFloat() * 4.0f) * (float)TICKS / mMinds[index].mTraits.mWork);
					addEvent(Event::BUSY, index);
					break;
				case Action::VENT:
				{
					for (int k = 0; k < NUM_VENTS; ++k)
					{
						if (getMap().mVents[k].mRoom == player.getRoom() && std::fabs(player.mX - (float)getMap().mVents[k].mX) <= USE_REACH)
							enterVent(index, k);
					}
					break;
				}
				case Action::LEVER:
					mLightTicks = LIGHT_TICKS;
					addEvent(Event::LEVER, index);
					break;
				case Action::VITALS:
					player.mChecks = true;
					player.mSpeedX = 0.0f;
					player.mWorkTicks = 80;
					break;
				case Action::BUTTON:
					--player.mCalls;
					callMeeting(index, -1);
					break;
				default:
					break;
			}
		}

		void Game::capture(int spy, int victim)
		{
			Player& other = mPlayers[victim];
			if (meetsVeteran(spy, victim))
				return;
			if (other.mShieldTicks > 0 || (other.mMedic >= 0 && !mPlayers[other.mMedic].mIsOut))
			{
				// There's a Flicky in the way!
				other.mShieldTicks = 0;
				other.mMedic = -1;
				mPlayers[spy].mCooldown = 6 * TICKS;
				addEvent(Event::SHIELDED, victim);
				const int culprit = getLook(victim, spy);
				if (!other.mIsHuman && culprit != victim)
				{
					mMinds[victim].mCertain[culprit] = true;
					mMinds[victim].mSuspicion[culprit] = 1.0f;
					mMinds[victim].mPlan = Plan::IDLE;
					cancelWork(victim);
				}
				return;
			}
			mPlayers[spy].mCooldown = getCooldown();
			++mMinds[spy].mCaptures;
			++mTotalCaptures;
			const uint32_t captureTick = mTick;
			lockUp(victim, spy, true);
			if (mPhase == Phase::PLAYING && !mCapsules.empty() && mCapsules.back().mTick == captureTick)
			{
				witness(spy);
				if (other.mModifier == Modifier::BAIT && !mPlayers[spy].mIsOut)
					mPlayers[spy].mBaitTicks = 50;
			}
		}

		int Game::getCooldown() const
		{
			// The more there are for each spy, the quicker they have to be
			const int each = (getNumPlayers() - mSetup.mSpies) * 10 / mSetup.mSpies;
			const int most = (getNumPlayers() > 15) ? (4 * TICKS) : (getNumPlayers() > 10) ? ((each <= 30) ? (8 * TICKS) : (7 * TICKS)) : COOLDOWN;		// And there's always somebody around on a big ship
			return (each <= 30) ? (22 * TICKS) : (each <= 50) ? most : std::max(most * 30 / each, 5 * TICKS);
		}

		void Game::witness(int spy, int ventRoom)
		{
			if (ventRoom < 0)
			{
				// The other spy takes care of a witness, if it's the only one
				int count = 0;
				const int witness = getWitness(spy, spy, count);
				const int partner = (count == 1 && !mPlayers[witness].mIsHuman) ? getPartner(spy, witness) : -1;
				if (partner >= 0)
					mMinds[partner].mStrikes = true;
			}
			// One against many, or a lot of eyes everywhere: spies would never have a chance if nobody ever missed anything
			const int each = (getNumPlayers() - mSetup.mSpies) * 10 / mSetup.mSpies;
			const float blur = (each > 50) ? 0.74f : (getNumPlayers() > 15) ? 0.78f : (getNumPlayers() > 10 && mSetup.mSpies < 4) ? 0.66f : 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == spy || mPlayers[k].mIsOut || isFriend(k, spy) || mPlayers[k].mVent >= 0 || !canSee(k, spy))
					continue;
				const int culprit = getLook(k, spy);			// Or whoever that seems to be
				if (culprit == k)
					continue;						// "That's ME!"
				if (!isHunter(spy))
				{
					// An engineer? Maybe, but who knows
					if (!mPlayers[k].mIsHuman)
						suspect(k, culprit, 0.18f);
					continue;
				}
				if (!mPlayers[k].mIsHuman && blur > 0.0f && randomFloat() < blur)
				{
					suspect(k, culprit, 0.22f);		// Something was odd, but it all went so fast
					continue;
				}
				mMinds[k].mCertain[culprit] = true;
				mMinds[k].mSeenVent[culprit] = (ventRoom >= 0);
				mMinds[k].mVentRoom[culprit] = (int8_t)ventRoom;
				if (mPlayers[k].mIsHuman)
					continue;					// They know what to do
				mMinds[k].mSuspicion[culprit] = 1.0f;
				mMinds[k].mPlan = Plan::IDLE;
				mMinds[k].mPause = 12 + (int)random(20);			// What was THAT?!
				cancelWork(k);
			}
		}

		void Game::enterVent(int spy, int vent)
		{
			witness(spy, getMap().mVents[vent].mRoom);
			Player& player = mPlayers[spy];
			player.mVent = (int8_t)vent;
			player.mVentTicks = 0;
			player.mSpeedX = 0.0f;
			if (!player.mIsSpy)
				player.mActiveTicks = 10 * TICKS;
			addEvent(Event::VENT, spy);
		}

		void Game::leaveVent(int spy)
		{
			Player& player = mPlayers[spy];
			player.mX = (float)getMap().mVents[player.mVent].mX;
			player.mY = (float)getFloor(getMap().mVents[player.mVent].mRoom / getMap().mPerDeck);
			player.mVent = -1;
			player.mVentTicks = 0;
			player.mOnGround = true;
			player.mRolling = false;
			if (!player.mIsSpy)
			{
				player.mActiveTicks = 0;
				player.mSkillTicks = std::max(player.mSkillTicks, 15 * TICKS);
			}
			addEvent(Event::VENT, spy);
			witness(spy, player.getRoom());
		}

		void Game::startSabotage(int spy, Sabotage sabotage, int room)
		{
			const Player& player = mPlayers[spy];
			if (sabotage == Sabotage::DOORS)
			{
				if (!player.mIsSpy || mDoorPause > 0 || mSabotage == Sabotage::ENGINE)
					return;
				room = (room >= 0 && room < NUM_ROOMS) ? room : player.getRoom();
				mDoorTicks[room] = 9 * TICKS;
				mDoorPause = 26 * TICKS;
				addEvent(Event::DOORS, room);
				return;
			}
			if (!player.mIsSpy || mSabotage != Sabotage::NONE || mSabotagePause > 0)		// Even as a Flicky
				return;
			mSabotage = sabotage;
			mSabotageTicks = ENGINE_TICKS;
			mRepair = 0;
			if (sabotage == Sabotage::LIGHTS)
				mLightTicks = LIGHT_TICKS;			// As soon as it's been repaired
			addEvent(Event::SABOTAGE);
		}

		void Game::callMeeting(int caller, int place)
		{
			mCaller = caller;
			mMeetingPlace = place;
			mMeetingTick = mTick;
			mSabotage = Sabotage::NONE;
			mSabotagePause = SABOTAGE_PAUSE;
			mNoise.mTicks = 0;
			for (Player& player : mPlayers)
			{
				player.mActiveTicks = 0;			// Everybody's themselves again
				player.mLooksLike = -1;
				player.mHypnoTicks = 0;
				player.mBaitTicks = 0;
				player.mChecks = false;
			}
			mBombs.clear();
			for (int& ticks : mDoorTicks)
				ticks = 0;
			mDoorPause = 10 * TICKS;
			mClue = -1;
			for (const Capsule& capsule : mCapsules)
			{
				if (place < 0 || mPlayers[caller].mRole != Role::MEDIC || getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)) != place)
					continue;
				mClueAge = (int)(mTick - capsule.mTick);
				mClue = (mClueAge < 14 * TICKS) ? capsule.mBy : -1;
				if (mClue >= 0 && !mPlayers[caller].mIsHuman)
				{
					// Only a hint, it could be two of them
					suspect(caller, mClue, 0.25f);
					suspect(caller, (int)random((uint32_t)getNumPlayers()), 0.25f);
				}
			}
			setPhase(Phase::ALARM);
			addEvent(Event::ALARM, caller);
		}

		void Game::checkEnding()
		{
			if (mPhase == Phase::OVER)
				return;
			const int spies = countActive(true);
			const int others = countActive(false);
			int glitch = -1;
			int lovers = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				glitch = (mPlayers[k].mRole == Role::GLITCH) ? k : glitch;
				lovers += (mPlayers[k].mModifier == Modifier::LOVER) ? 1 : 0;
			}
			if (getWorkPercent() >= 100)
				mEnding = Ending::WORK_DONE;
			else if (lovers == 2 && spies + others <= 3)
				mEnding = Ending::LOVERS;
			else if (glitch >= 0)
			{
				// It's not over for anybody else as long as this one's around
				if (spies + others <= 2)
				{
					mEnding = Ending::GLITCH;
					mWinner = glitch;
				}
				else if (!mTricks.empty() && getTricksDone() == (int)mTricks.size())
					mEnding = Ending::TRICKS;
				else
					return;
			}
			else if (spies == 0)
				mEnding = Ending::SPIES_OUT;
			else if (!mTricks.empty() && getTricksDone() == (int)mTricks.size())
				mEnding = Ending::TRICKS;
			else if (spies >= others)
				mEnding = Ending::FEW_LEFT;
			else
				return;
			setPhase(Phase::OVER);
			addEvent(Event::OVER);
		}

		// ----- What goes on in the others' heads -----

		void Game::suspect(int bot, int who, float change)
		{
			if (bot == who || who < 0 || (mPlayers[bot].mLover == who && change > 0.0f))
				return;
			Mind& mind = mMinds[bot];
			if (!mind.mCertain[who])
				mind.mSuspicion[who] = clampTo(mind.mSuspicion[who] + change, 0.02f, 0.97f);
		}

		void Game::takeNotes(int index)
		{
			Mind& mind = mMinds[index];
			{
				// Their own way, too
				std::vector<Note>& own = mind.mNotes[index];
				const int room = mPlayers[index].getRoom();
				if (own.empty() || own.back().mRoom != room)
				{
					if (own.size() >= MAX_NOTES)
						own.erase(own.begin());
					Note note;
					note.mRoom = (int8_t)room;
					own.push_back(note);
				}
				own.back().mTick = mTick;
				own.back().mWorked = own.back().mWorked || (mPlayers[index].mStation >= 0);
			}
			const float eyes = mPlayers[index].mIsHuman ? 1.0f : mMinds[index].mTraits.mEyes;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == index || (other.mIsOut && !mind.mInSight[k]))
					continue;
				std::vector<Note>& notes = mind.mNotes[k];
				const int there = other.mIsOut ? -1 : (mPlayers[index].mTracks == k) ? k : findLook(index, k);
				if (there < 0)
				{
					if (mind.mInSight[k] && !notes.empty() && !other.mIsOut && other.mVent < 0 && randomFloat() < eyes)
					{
						// Through the door, or up or down a shaft
						const int room = other.getRoom();
						if (room != notes.back().mRoom)
							notes.back().mHeading = (int8_t)room;
						else if (std::fabs(other.mSpeedX) > 1.0f)
						{
							const int column = room % getMap().mPerDeck + ((other.mSpeedX > 0.0f) ? 1 : -1);
							if (column >= 0 && column < getMap().mPerDeck)
								notes.back().mHeading = (int8_t)(room / getMap().mPerDeck * getMap().mPerDeck + column);
						}
					}
					mind.mInSight[k] = false;
					continue;
				}
				if (!mind.mInSight[k] && randomFloat() > eyes)
					continue;						// Hasn't noticed yet
				mind.mInSight[k] = true;
				const int room = mPlayers[there].getRoom();
				if (notes.empty() || notes.back().mRoom != room || notes.back().mHeading >= 0)
				{
					if (notes.size() >= MAX_NOTES)
						notes.erase(notes.begin());
					Note note;
					note.mRoom = (int8_t)room;
					notes.push_back(note);
				}
				notes.back().mTick = mTick;
				notes.back().mWorked = notes.back().mWorked || (mPlayers[there].mStation >= 0);
			}
		}

		bool Game::hasRecentlySeen(int of, int about, uint32_t within) const
		{
			const Sighting& sighting = mMinds[of].mSeen[about];
			return sighting.mTick != 0 && sighting.mTick + within > mMeetingTick;
		}

		const Note* Game::findNote(int of, int about, int room, uint32_t within) const
		{
			const std::vector<Note>& notes = mMinds[of].mNotes[about];
			for (size_t k = notes.size(); k > 0; --k)
			{
				const Note& note = notes[k - 1];
				if (note.mTick + within < mMeetingTick)
					break;
				if (note.mRoom == room || note.mHeading == room)
					return &note;
			}
			return nullptr;
		}

		void Game::look(int bot)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const float eyes = mMinds[bot].mTraits.mEyes;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				Sighting& sighting = mind.mSeen[k];
				const int there = (k == bot || mPlayers[k].mIsOut) ? -1 : findLook(bot, k);
				if (there < 0 || randomFloat() > eyes)
				{
					sighting.mTogether = std::max(sighting.mTogether - 2, 0);
					continue;
				}
				const Player& other = mPlayers[there];
				if (other.mTampers && !player.mIsSpy)		// (A glitch notices that, too)
				{
					// What are they doing there? The more somebody is trusted, the longer it takes to believe it
					const int before = mind.mTamperTicks[k];
					mind.mTamperTicks[k] += 8;
					const int needed = 24 + (int)((1.0f - mind.mSuspicion[k]) * 40.0f);
					if (before < needed && mind.mTamperTicks[k] >= needed)
					{
						suspect(bot, k, 0.10f + 0.65f * mind.mSuspicion[k]);
						mind.mTamperRoom[k] = (int8_t)other.getRoom();
					}
				}
				else
					mind.mTamperTicks[k] = 0;
				if (other.mStation >= 0 || other.mRepairs)
					mind.mSeenWork[k] = true;
				else
					mind.mIdleTicks[k] += 8;
				sighting.mTick = mTick;
				sighting.mRoom = (int8_t)other.getRoom();
				sighting.mTogether = std::min(sighting.mTogether + 8, 20 * TICKS);
			}
			if (isHunter(bot))
				study(bot);
			if (mind.mPlan == Plan::REPORT || player.mVent >= 0)
				return;
			for (const Capsule& capsule : mCapsules)
			{
				if (!canSeePlace(bot, capsule.mX, capsule.mDeck) || randomFloat() > eyes * 0.6f)
					continue;
				if (isHunter(bot))
				{
					// Not a good idea right after it, but later on it looks innocent
					if (mTick - capsule.mTick < 6 * TICKS || random(30) != 0)
						continue;
				}
				mind.mPlan = Plan::REPORT;
				mind.mGoalX = capsule.mX;
				mind.mGoalDeck = capsule.mDeck;
				mind.mPlanTicks = 15 * TICKS;
				mind.mPause = 10 + (int)random(25);
				cancelWork(bot);
				return;
			}
		}

		void Game::study(int spy)
		{
			Mind& mind = mMinds[spy];
			const Player& player = mPlayers[spy];
			int around = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
				around += (k != spy && !mPlayers[k].mIsOut && !isFriend(spy, k) && mind.mSeen[k].mTick == mTick) ? 1 : 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == spy || mPlayers[k].mIsOut || isFriend(spy, k) || mind.mSeen[k].mTick != mTick)
					continue;
				const Player& other = mPlayers[k];
				mind.mLoner[k] += ((around == 1 ? 1.0f : 0.0f) - mind.mLoner[k]) * 0.01f;
				// On the move, and they come along
				const float way = player.mX - other.mX;
				const bool follows = (std::fabs(way) < 110.0f && other.getDeck() == player.getDeck() && std::fabs(player.mSpeedX) > 0.5f && player.mSpeedX * other.mSpeedX > 0.0f && player.mSpeedX * way > 0.0f);
				// Whoever stays close all the time and doesn't say anything bad seems to like them
				if (mind.mSeen[k].mTogether > 8 * TICKS)
					bond(spy, k, 0.0006f);
				if (follows)
					mind.mTrails[k] = std::min(mind.mTrails[k] + 0.03f, 1.0f);
				else
					mind.mTrails[k] *= 0.998f;
			}
		}

		int Game::getWitness(int spy, int victim, int& outCount) const
		{
			// Whom they've noticed around here just now. Somebody they've missed can still catch them in the act
			int witness = -1;
			outCount = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == spy || k == victim || other.mIsOut || isFriend(spy, k) || (isAbsorbed(k) && !mPlayers[k].mIsHuman))
					continue;
				const uint32_t tick = mMinds[spy].mSeen[k].mTick;
				if ((mPlayers[spy].mIsHuman ? !canSee(spy, k) : (tick == 0 || tick + 45 < mTick)) || (!canSee(k, spy) && !canSee(k, victim) && std::fabs(other.mX - mPlayers[spy].mX) > 260.0f))
					continue;
				witness = k;
				++outCount;
			}
			return witness;
		}

		void Game::chooseStyle(int bot)
		{
			Mind& mind = mMinds[bot];
			mind.mFriend = -1;
			mind.mStyle = (Style)random((mPlayers[bot].mIsSpy && mPlayers[bot].mHackTicks == 0) ? (uint32_t)Style::_NUM : (uint32_t)NUM_CREW_STYLES);
		}

		int Game::chooseFriend(int bot)
		{
			// Somebody they like (or who likes them, if they're a spy). It stays the same one as long as possible
			Mind& mind = mMinds[bot];
			if (mind.mFriend >= 0 && !mPlayers[mind.mFriend].mIsOut && mind.mSuspicion[mind.mFriend] < 0.5f)
				return mind.mFriend;
			mind.mFriend = -1;
			float best = 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || (mPlayers[bot].mIsSpy && mPlayers[k].mIsSpy))
					continue;
				const float value = (mPlayers[bot].mIsSpy ? mind.mBonds[k] : -mind.mSuspicion[k]) + randomFloat() * 0.6f;
				if (mind.mFriend < 0 || value > best)
				{
					mind.mFriend = k;
					best = value;
				}
			}
			return mind.mFriend;
		}

		void Game::bond(int spy, int who, float change)
		{
			if (spy < 0 || who < 0 || spy == who || !mPlayers[spy].mIsSpy)
				return;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				// A friend of one of them is useful for the other one, too
				if (mPlayers[k].mIsSpy)
					mMinds[k].mBonds[who] = clampTo(mMinds[k].mBonds[who] + ((k == spy) ? change : (change * 0.8f)), -1.0f, 1.0f);
			}
		}

		bool Game::isSpared(int spy, int victim) const
		{
			// Only as long as there are others
			int others = 0;
			int bots = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == victim || k == spy || mPlayers[k].mIsOut || isFriend(spy, k))
					continue;
				++others;
				bots += mPlayers[k].mIsHuman ? 0 : 1;
			}
			if (mPlayers[spy].mLover == victim)
				return true;
			if (others - 1 <= countActive(true))
				return false;
			if (mPlayers[victim].mIsHuman && mTotalCaptures == 0 && bots > 0)
				return true;				// It's no fun to be the very first one
			return victim == mMinds[spy].mFriend || mMinds[spy].mBonds[victim] >= 0.35f;
		}

		int Game::getPartner(int spy, int witness) const
		{
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				const Player& other = mPlayers[k];
				if (k == spy || !other.mIsSpy || other.mIsOut || other.mIsHuman || other.mCooldown > 0 || other.mVent >= 0 || !other.mOnGround)
					continue;
				if (other.getDeck() == mPlayers[witness].getDeck() && std::fabs(other.mX - mPlayers[witness].mX) <= CAPTURE_REACH && canSee(k, witness))
					return k;
			}
			return -1;
		}

		Input Game::getWay(int index, int station) const
		{
			bool there = false;
			return walkTo(index, (float)getMap().mStations[station].mX, getMap().mStations[station].mRoom / getMap().mPerDeck, there, getMap().mStations[station].mY);
		}

		void Game::goToStation(int bot, int station)
		{
			mMinds[bot].mGoalStation = station;
			mMinds[bot].mGoalX = (float)getMap().mStations[station].mX;
			mMinds[bot].mGoalDeck = getMap().mStations[station].mRoom / getMap().mPerDeck;
		}

		Input Game::walkTo(int bot, float x, int deck, bool& outThere, int height) const
		{
			const Player& player = mPlayers[bot];
			Input input;
			outThere = false;
			if (player.mIsOut)
			{
				const float dx = x - player.mX;
				const float dy = (float)(deck * DECK_HEIGHT + height - 24) - player.mY;
				input.mMove = (dx > 6.0f) ? 1 : (dx < -6.0f) ? -1 : 0;
				input.mDown = (dy > 6.0f);
				input.mUp = (dy < -6.0f);
				outThere = (std::fabs(dx) < 16.0f && std::fabs(dy) < 20.0f);
				return input;
			}
			if (!player.mOnGround)
			{
				// Straight up and down through a shaft
				input.mJumpHeld = true;
				if (std::fabs(player.mSpeedX) > 0.1f && !player.mRolling)
					input.mMove = 0;
				return input;
			}
			const int here = player.getDeck();
			const bool onFloor = ((int)player.mY == getFloor(here));
			const Platform* platform = (deck == here && height != FLOOR_Y) ? findPlatform(deck, x, height) : nullptr;
			const bool isUp = (nullptr != platform && isOn(*platform, player));
			if (!onFloor && !isUp)
			{
				input.mDown = true;			// Off that platform
				return input;
			}
			float goal = x;
			float reach = 8.0f;
			bool up = false;
			bool down = false;
			if (nullptr != platform && !isUp)
			{
				// Right below it, and then up there
				const float left = (float)at(platform->mRoom % getMap().mPerDeck, platform->mX);
				goal = clampTo(player.mX, left + 16.0f, left + (float)platform->mWidth - 16.0f);
				reach = 12.0f;
			}
			if (deck != here)
			{
				// The shaft with the shortest way
				float best = 0.0f;
				bool found = false;
				for (const Shaft& shaft : getMap().mShafts)
				{
					if (shaft.mDeck != ((deck < here) ? here : (here + 1)))
						continue;
					const float place = (float)((deck < here) ? shaft.mSpringX : shaft.mTrapX);
					const float way = std::fabs(place - player.mX) + std::fabs(x - place);
					if (!found || way < best)
					{
						found = true;
						best = way;
						goal = place;
					}
				}
				up = (deck < here);
				down = !up;
				reach = 12.0f;
			}
			const float distance = goal - player.mX;
			const float brakes = player.mSpeedX * player.mSpeedX / (2.0f * getBraking(player.getRoom(), true));
			if (std::fabs(distance) <= reach)
			{
				if (std::fabs(player.mSpeedX) < 0.6f)
				{
					input.mUp = up;
					input.mDown = down;
					input.mJump = input.mJumpHeld = (nullptr != platform && !isUp);
					outThere = (!up && !down && !input.mJump);
				}
				return input;
			}
			const bool toRight = (distance > 0.0f);
			const bool isMoving = (player.mSpeedX != 0.0f && (player.mSpeedX > 0.0f) == toRight);
			if (!isMoving || std::fabs(distance) > brakes + 2.0f)
				input.mMove = toRight ? 1 : -1;
			return input;
		}

		void Game::choosePlan(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			mind.mPlanTicks = 40 * TICKS;
			mind.mJob = -1;
			const Personality& personality = mMinds[bot].mTraits;
			const bool hasEscorted = (mind.mPlan == Plan::ESCORT);

			if (!player.mIsOut)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// Whoever has seen it goes and tells everyone
					if (mind.mCertain[k] && !mPlayers[k].mIsOut && player.mCalls > 0 && mSabotage != Sabotage::ENGINE)
					{
						mind.mPlan = Plan::BUTTON;
						mind.mGoalX = (float)getMap().mButtonX;
						mind.mGoalDeck = getMap().mHall / getMap().mPerDeck;
						return;
					}
				}
				if (mSabotage != Sabotage::COMMS && random(15) == 0)
				{
					// Is everybody still there?
					mind.mPlan = Plan::VITALS;
					mind.mGoalX = (float)getMap().mVitalsX;
					mind.mGoalDeck = getMap().mVitalsRoom / getMap().mPerDeck;
					return;
				}
				if (mSabotage != Sabotage::NONE)
				{
					// The nearest ones go there, and more of them if it's urgent
					const int room = getRepairRoom(mSabotage);
					const auto getWay = [&](const Player& someone)
					{
						return std::fabs(someone.mX - (float)getRepairX(mSabotage)) + (float)(std::abs(someone.getDeck() - room / getMap().mPerDeck) * 350);
					};
					int nearer = 0;
					for (int k = 0; k < getNumPlayers(); ++k)
						nearer += (k != bot && !mPlayers[k].mIsOut && !mPlayers[k].mIsHuman && getWay(mPlayers[k]) < getWay(player)) ? 1 : 0;
					if (nearer < ((mSabotage == Sabotage::ENGINE) ? 4 : 2))
					{
						mind.mPlan = Plan::REPAIR;
						mind.mGoalX = (float)getRepairX(mSabotage);
						mind.mGoalDeck = room / getMap().mPerDeck;
						return;
					}
				}
			}

			if (!player.mIsOut && mind.mMeetAt >= 0)
			{
				// As agreed
				const int room = mind.mMeetAt;
				mind.mMeetAt = -1;
				mind.mPlan = Plan::WANDER;
				mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
				mind.mGoalDeck = room / getMap().mPerDeck;
				return;
			}
			if (!player.mIsOut && mind.mStyle != Style::PLAIN && mind.mEager == 0 && !hasEscorted && random(3) == 0)
			{
				// Together with a friend, or after somebody who's up to something
				int other = -1;
				if (mind.mStyle == Style::FRIEND)
					other = chooseFriend(bot);
				else
				{
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && !mPlayers[k].mIsOut && mind.mSuspicion[k] > ((other < 0) ? 0.45f : mind.mSuspicion[other]))
							other = k;
					}
				}
				// Not if both would only wait for each other
				if (other >= 0 && !(mMinds[other].mPlan == Plan::ESCORT && !mPlayers[other].mIsHuman) && mind.mSeen[other].mTick != 0 && mTick - mind.mSeen[other].mTick < 6 * TICKS)
				{
					mind.mPlan = Plan::ESCORT;
					mind.mTarget = other;
					mind.mPlanTicks = (7 + (int)random(9)) * TICKS;
					return;
				}
			}

			if (player.mRole == Role::ENGINEER && !player.mIsOut && player.mSkillTicks == 0 && !isBlocked(bot) && random(7) == 0)
			{
				// The quick way
				int best = 0;
				for (int k = 1; k < NUM_VENTS; ++k)
				{
					const auto getWay = [&](const Vent& vent)  { return std::fabs(player.mX - (float)vent.mX) + (float)(std::abs(player.getDeck() - vent.mRoom / getMap().mPerDeck) * 400); };
					if (getWay(getMap().mVents[k]) < getWay(getMap().mVents[best]))
						best = k;
				}
				mind.mPlan = Plan::LURK;
				mind.mTarget = best;
				mind.mGoalX = (float)getMap().mVents[best].mX;
				mind.mGoalDeck = getMap().mVents[best].mRoom / getMap().mPerDeck;
				return;
			}

			// The nearest job, but not always; the others would know where to wait
			int best = -1;
			float bestWay = 0.0f;
			for (size_t k = 0; k < player.mJobs.size(); ++k)
			{
				if (player.mJobs[k].mDone)
					continue;
				const Station& station = getMap().mStations[player.mJobs[k].mStation];
				float way = std::fabs(player.mX - (float)station.mX) + (float)(std::abs(player.getDeck() - station.mRoom / getMap().mPerDeck) * 400) + (float)random(500);
				if (mind.mStyle == Style::FRIEND && mind.mFriend >= 0 && mind.mSeen[mind.mFriend].mRoom == station.mRoom)
					way -= 500.0f;
				if (best < 0 || way < bestWay)
				{
					best = (int)k;
					bestWay = way;
				}
			}
			if (mind.mEager > 0)
				--mind.mEager;
			else if (best >= 0 && !player.mIsOut && randomFloat() >= 0.55f + personality.mWork * 0.12f)
				best = -1;
			if (best >= 0)
			{
				mind.mPlan = Plan::WORK;
				mind.mJob = best;
				goToStation(bot, player.mJobs[best].mStation);
				return;
			}
			mind.mPlan = Plan::WANDER;
			const int room = (int)random(NUM_ROOMS);
			mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
			mind.mGoalDeck = room / getMap().mPerDeck;
		}

		void Game::chooseSpyPlan(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			mind.mPlanTicks = 14 * TICKS;
			mind.mTarget = -1;
			mind.mJob = -1;
			if (mind.mStyle == Style::FRIEND || mind.mStyle == Style::WATCHER)
			{
				// Most of the time they're somebody's shadow, and look like a good friend
				const int other = (player.mCooldown > 4 * TICKS || random(4) == 0) ? chooseFriend(bot) : -1;
				if (other >= 0 && mind.mSeen[other].mTick != 0 && mTick - mind.mSeen[other].mTick < 8 * TICKS)
				{
					mind.mPlan = Plan::ESCORT;
					mind.mTarget = other;
					mind.mPlanTicks = (8 + (int)random(10)) * TICKS;
					return;
				}
			}
			if (mind.mStyle == Style::LURKER && player.mCooldown < 6 * TICKS && random(4) != 0)
			{
				// To the nearest vent, and then wait in there
				int best = 0;
				float bestWay = 0.0f;
				for (int k = 0; k < NUM_VENTS; ++k)
				{
					const float way = std::fabs(player.mX - (float)getMap().mVents[k].mX) + (float)(std::abs(player.getDeck() - getMap().mVents[k].mRoom / getMap().mPerDeck) * 400) + (float)random(600);
					if (k == 0 || way < bestWay)
					{
						best = k;
						bestWay = way;
					}
				}
				mind.mPlan = Plan::LURK;
				mind.mPlanTicks = 20 * TICKS;
				mind.mTarget = best;
				mind.mGoalX = (float)getMap().mVents[best].mX;
				mind.mGoalDeck = getMap().mVents[best].mRoom / getMap().mPerDeck;
				return;
			}
			if (mind.mStyle == Style::SABOTEUR && mSabotage == Sabotage::LIGHTS && random(3) != 0)
			{
				// Everybody who wants to repair it has to come by here
				mind.mPlan = Plan::WANDER;
				mind.mGoalX = (float)(getRepairX(mSabotage) + 60 + (int)random(220));
				mind.mGoalDeck = getRepairRoom(mSabotage) / getMap().mPerDeck;
				return;
			}
			const bool isPatient = (mind.mStyle == Style::PATIENT && mTotalCaptures > 0 && random(3) != 0);
			if (player.mCooldown < 4 * TICKS && mind.mCareful == 0 && !isPatient)
			{
				// Somebody who's alone
				int best = -1;
				float bestWay = 0.0f;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Player& other = mPlayers[k];
					if (k == bot || other.mIsOut || isFriend(bot, k) || (isSpared(bot, k) && random(8) != 0))
						continue;
					int company = 0;
					for (int i = 0; i < getNumPlayers(); ++i)
						company += (i != k && i != bot && !mPlayers[i].mIsOut && !mPlayers[i].mIsSpy && mind.mSeen[i].mTick + 5 * TICKS > mTick && mind.mSeen[i].mTick != 0 && mind.mSeen[i].mRoom == mind.mSeen[k].mRoom) ? 1 : 0;
					if (company == 1)
					{
						// With the other spy around, two of them aren't a problem
						for (int i = 0; i < getNumPlayers(); ++i)
							company -= (i != bot && mPlayers[i].mIsSpy && !mPlayers[i].mIsOut && canSee(bot, i) && mPlayers[i].mCooldown < 3 * TICKS && company > 0) ? 1 : 0;
					}
					// They don't know where everyone is, so only by what they saw lately. Those far away are a guess
					const bool known = canSee(bot, k) || (mind.mSeen[k].mTick != 0 && mTick - mind.mSeen[k].mTick < 8 * TICKS);
					float way = known ? (std::fabs(other.mX - player.mX) + (float)(std::abs(other.getDeck() - player.getDeck()) * 350)) : (700.0f + (float)random(500));
					way += (float)(company * 500) + (float)random(500) - mind.mTrails[k] * 200.0f - mind.mLoner[k] * 150.0f;
					way += mind.mBonds[k] * 1100.0f;			// Those who believe them are worth a lot, and those who don't are a problem
					if (k == mind.mLastTarget)
						way += 500.0f;						// Not always after the same one
					if (best < 0 || way < bestWay)
					{
						best = k;
						bestWay = way;
					}
				}
				if (best >= 0)
				{
					mind.mPlan = Plan::HUNT;
					mind.mTarget = best;
					mind.mLastTarget = best;
					return;
				}
			}
			if (mSabotage != Sabotage::NONE && random(3) != 0)
			{
				choosePlan(bot);				// Everyone goes there, so it would look odd not to
				return;
			}
			if (random(3) != 0 || mind.mStyle == Style::PATIENT)
			{
				// One of the secret jobs, not always the nearest
				int best = -1;
				float bestWay = 0.0f;
				for (const Job& trick : mTricks)
				{
					const Station& station = getMap().mStations[trick.mStation];
					const float way = std::fabs(player.mX - (float)station.mX) + (float)(std::abs(player.getDeck() - station.mRoom / getMap().mPerDeck) * 400) + (float)random(500);
					if (!trick.mDone && (best < 0 || way < bestWay))
					{
						best = trick.mStation;
						bestWay = way;
					}
				}
				if (best >= 0)
				{
					mind.mPlan = Plan::TRICK;
					mind.mPlanTicks = 25 * TICKS;
					goToStation(bot, best);
					return;
				}
			}
			// Pretends to work, anywhere
			mind.mPlan = Plan::WORK;
			mind.mPlanTicks = 25 * TICKS;
			goToStation(bot, (int)random(NUM_STATIONS));
		}

		Input Game::think(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			Input input;

			if (player.mVent >= 0)
			{
				if (mind.mLurks)
				{
					// Until somebody walks by, all alone
					int near = 0;
					int others = 0;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						const Player& other = mPlayers[k];
						if (other.mIsOut || other.mIsSpy || other.getDeck() != player.getDeck() || std::fabs(other.mX - player.mX) > VISION)
							continue;
						++others;
						near += (std::fabs(other.mX - player.mX) < CAPTURE_REACH - 6.0f && std::fabs(other.mY - player.mY) < 20.0f && !isSpared(bot, k)) ? 1 : 0;
					}
					if (near == 1 && others == 1 && player.mCooldown == 0 && player.mVentTicks > 30)
					{
						mind.mLurks = false;
						mind.mAim = 12;						// Out of nowhere
						mind.mPlan = Plan::IDLE;
						input.mUse = true;
					}
					else if (player.mVentTicks > 14 * TICKS)
						mind.mLurks = false;
					return input;
				}
				// On to another one, and out if nobody's there
				if (player.mVentTicks == 40)
					input.mMove = 1;
				else if (player.mVentTicks > 20 && player.mVentTicks < 40 && mind.mStuck < 2 && random(12) == 0)
				{
					input.mMove = (random(2) == 0) ? 1 : -1;
					++mind.mStuck;
				}
				else if (player.mVentTicks > 60 || (mind.mStuck > 0 && player.mVentTicks > 24 && player.mVentTicks < 14 * TICKS))
				{
					input.mUse = true;
					mind.mStuck = 0;
					mind.mPlan = Plan::IDLE;
					mind.mPause = 10;
				}
				return input;
			}

			if (player.mHackTicks > 0 && !player.mIsOut)
				mind.mAim = 0;
			if (isHunter(bot) && !player.mIsOut)
			{
				const int victim = getVictim(bot);
				mind.mCareful = std::max(mind.mCareful - 1, 0);
				if (victim >= 0 && !mind.mStrikes && isSpared(bot, victim))
					mind.mAim = 0;
				else if (victim >= 0 && (mind.mStrikes || ((mTick + (uint32_t)bot) % 6) == 0))
				{
					int witnesses = 0;
					const int witness = getWitness(bot, victim, witnesses);
					const bool last = (countActive(false) - 1 <= countActive(true));		// Then it doesn't matter anymore
					// Two of them against two others: both at the same moment
					const bool isSudden = !mPlayers[victim].mIsHuman && (witness < 0 || !mPlayers[witness].mIsHuman);		// Humans should have a chance
					const int partner = (witnesses == 1 && isSudden) ? getPartner(bot, witness) : -1;
					mind.mStrikes = mind.mStrikes && isSudden;
					bool strikes = mind.mStrikes || partner >= 0 || (witnesses >= 4 && isSudden && random(60) == 0);
					if (!strikes && (last || (witnesses == 0 && mind.mCareful == 0)))
					{
						// A moment to look around. Those who take their time get caught less often, and the others have a chance to run away. Except in the dark
						mind.mAim += (mSabotage == Sabotage::LIGHTS) ? 10 : 6;
						strikes = (mind.mAim >= 40 + (int)(mMinds[bot].mTraits.mEyes * 35.0f));
					}
					else if (!strikes && witnesses > 0 && mind.mAim > 0)
					{
						// Somebody's coming! Nothing to see here...
						mind.mAim = 0;
						mind.mCareful = 3 * TICKS + (int)random(3 * TICKS);
						mind.mPlan = Plan::IDLE;
					}
					if (strikes)
					{
						mind.mStrikes = false;
						mind.mAim = 0;
						if (partner >= 0)
							mMinds[partner].mStrikes = true;
					}
					if (strikes)
					{
						input.mCapture = true;
						mind.mStuck = 0;
						if (mind.mStyle == Style::ACTOR && witnesses == 0 && !last && random(5) < 2 && mHabits[bot].mReports < 2)
						{
							// "Oh no! I've found a capsule!"
							mind.mPlan = Plan::REPORT;
							mind.mPlanTicks = 12 * TICKS;
							mind.mPause = 70 + (int)random(120);
							mind.mGoalX = mPlayers[victim].mX;
							mind.mGoalDeck = mPlayers[victim].getDeck();
							return input;
						}
						mind.mPlan = Plan::FLEE;
						mind.mPlanTicks = 7 * TICKS;
						// The vent, if it's in this room, or just away
						const int room = player.getRoom();
						int next = room;
						while (next == room)
							next = (int)random(NUM_ROOMS);
						mind.mGoalX = (float)at(next % getMap().mPerDeck, 80 + (int)random(ROOM_WIDTH - 160));
						mind.mGoalDeck = next / getMap().mPerDeck;
						mind.mTarget = -1;
						for (int k = 0; k < NUM_VENTS; ++k)
						{
							if (player.mIsSpy && getMap().mVents[k].mRoom == room && random(3) != 0)
							{
								mind.mGoalX = (float)getMap().mVents[k].mX;
								mind.mGoalDeck = room / getMap().mPerDeck;
								mind.mTarget = k;
							}
						}
						return input;
					}
				}
				else if (victim < 0)
				{
					mind.mAim = 0;
					mind.mStrikes = false;
				}
				if (mSabotage == Sabotage::NONE && mSabotagePause == 0 && random((mind.mStyle == Style::SABOTEUR) ? (4 * TICKS) : (10 * TICKS)) == 0)
					input.mSabotage = (random(5) >= ((mind.mStyle == Style::SABOTEUR) ? 4u : 3u)) ? Sabotage::ENGINE : (random(3) != 0) ? Sabotage::LIGHTS : Sabotage::COMMS;
				else if (player.mIsSpy && mDoorPause == 0 && player.mCooldown < TICKS && mSabotage != Sabotage::ENGINE && random(30) == 0)
				{
					// Alone with somebody, and nobody shall come in
					int alone = -1;
					int around = 0;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut || isFriend(bot, k) || !canSee(bot, k) || mPlayers[k].getRoom() != player.getRoom())
							continue;
						alone = k;
						++around;
					}
					if (around == 1 && !isSpared(bot, alone))
						input.mSabotage = Sabotage::DOORS;
				}
			}

			if (player.mModifier == Modifier::BARRY && !player.mIsOut && !isHunter(bot) && canUseOther(bot) && ((mTick + (uint32_t)bot) % 30) == 0)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
					input.mOther = input.mOther || (mind.mCertain[k] && !mPlayers[k].mIsOut);
				if (input.mOther)
					return input;
			}
			if (isBusy(player))
			{
				if (player.mTampers && random(90) == 0 && isWatched(bot))
				{
					cancelWork(bot);				// Quick! And act naturally
					mind.mPlan = Plan::IDLE;
					mind.mPause = 20 + (int)random(60);
					return input;
				}
				// Something's wrong with the ship: the work can wait
				if (player.mStation >= 0 && mSabotage == Sabotage::ENGINE && !player.mIsOut && !isHunter(bot) && random(60) == 0)
					cancelWork(bot);
				return input;
			}
			if (mind.mPause > 0)
			{
				--mind.mPause;
				return input;
			}
			if (getMap().mLevers.mCount != 0 && !player.mIsOut && player.mOnGround && mLightTicks < LIGHT_TICKS / 2 && mSabotage != Sabotage::LIGHTS && player.mStation < 0 && !player.mRepairs)
			{
				if (mind.mPlan == Plan::LEVER && mLightTicks > LIGHT_TICKS * 2 / 5)
					mind.mPlan = Plan::IDLE;			// Somebody else was faster
				if (!player.mIsSpy && mLightTicks < LIGHT_TICKS / 3 && (mind.mPlan == Plan::WORK || mind.mPlan == Plan::WANDER) && random(240) == 0)
				{
					// To the nearest one
					float best = 0.0f;
					for (const Lever& lever : getMap().mLevers)
					{
						const int deck = lever.mRoom / getMap().mPerDeck;
						const float way = std::fabs(player.mX - (float)lever.mX) + (float)(std::abs(player.getDeck() - deck) * 400);
						if (mind.mPlan == Plan::LEVER && way >= best)
							continue;
						mind.mPlan = Plan::LEVER;
						mind.mPlanTicks = 20 * TICKS;
						mind.mGoalX = (float)lever.mX;
						mind.mGoalDeck = deck;
						best = way;
					}
				}
			}
			if (mSabotage != Sabotage::NONE && !player.mIsOut && mind.mPlan != Plan::REPAIR && mind.mPlan != Plan::REPORT && mind.mPlan != Plan::HUNT && mind.mPlan != Plan::FLEE && random(50) == 0)
				mind.mPlan = Plan::IDLE;

			if (mind.mPlan == Plan::IDLE || --mind.mPlanTicks <= 0)
			{
				if (isHunter(bot) && !player.mIsOut)
					chooseSpyPlan(bot);
				else
					choosePlan(bot);
			}

			if (!isHunter(bot) && !player.mIsOut && mind.mPlan != Plan::REPORT && mind.mPlan != Plan::BUTTON && ((mTick + (uint32_t)bot) % 20) == 0)
			{
				// Alone with somebody they don't trust at all? Better go where the others are
				int stranger = -1;
				int around = 0;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k == bot || mPlayers[k].mIsOut || mind.mSeen[k].mTick + 40 < mTick || mind.mSeen[k].mTick == 0)
						continue;
					++around;
					if (mind.mSuspicion[k] > 0.62f && std::fabs(mPlayers[k].mX - player.mX) < 130.0f)
						stranger = k;
				}
				mind.mUneasy = (stranger >= 0 && around == 1) ? (mind.mUneasy + 1) : 0;
				if (mind.mUneasy > 3)
				{
					mind.mUneasy = -30;					// Not again right away
					mind.mPlan = Plan::WANDER;
					mind.mPlanTicks = 12 * TICKS;
					mind.mGoalX = (float)(getMap().mButtonX + 60 - (int)random(120));
					mind.mGoalDeck = getMap().mHall / getMap().mPerDeck;
				}
			}

			bool there = false;
			switch (mind.mPlan)
			{
				case Plan::HUNT:
				{
					const Player& target = mPlayers[mind.mTarget];
					if (target.mIsOut || player.mCooldown > 5 * TICKS)
					{
						mind.mPlan = Plan::IDLE;
						return input;
					}
					if (mind.mCareful > 0 || (mind.mTrails[mind.mTarget] > 0.45f && canSee(bot, mind.mTarget) && random(400) == 0))
					{
						// This one comes along anyway: off to a quiet place
						mind.mPlan = Plan::WANDER;
						mind.mPlanTicks = 8 * TICKS;
						const int room = (int)random(NUM_ROOMS);
						mind.mGoalX = (float)at(room % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
						mind.mGoalDeck = room / getMap().mPerDeck;
						return input;
					}
					Input way;
					const Sighting& sighting = mind.mSeen[mind.mTarget];
					if (sighting.mTick != 0 && sighting.mTick + 40 > mTick)
					{
						way = walkTo(bot, target.mX + ((target.mX > player.mX) ? -20.0f : 20.0f), target.getDeck(), there, getHeight(target));
						if (there)
							mind.mPlanTicks -= 2;				// No good chance here
					}
					else
					{
						// Lost them, so where did they go? Or where might they be?
						const std::vector<Note>& notes = mind.mNotes[mind.mTarget];
						const int room = notes.empty() ? ((mind.mTarget * 5 + (int)(mTick >> 9)) % NUM_ROOMS) : (notes.back().mHeading >= 0) ? notes.back().mHeading : notes.back().mRoom;
						way = walkTo(bot, (float)at(room % getMap().mPerDeck, ROOM_WIDTH / 2), room / getMap().mPerDeck, there);
						if (there)
						{
							// Not here either
							const int other = (int)random(NUM_ROOMS);
							mind.mPlan = Plan::WANDER;
							mind.mPlanTicks = 10 * TICKS;
							mind.mGoalX = (float)at(other % getMap().mPerDeck, 60 + (int)random(ROOM_WIDTH - 120));
							mind.mGoalDeck = other / getMap().mPerDeck;
						}
					}
					way.mSabotage = input.mSabotage;
					return way;
				}
				case Plan::ESCORT:
				{
					const int leader = mind.mTarget;
					const bool isLost = (leader >= 0 && mind.mSeen[leader].mTick + 5 * TICKS < mTick);
					if (leader < 0 || mPlayers[leader].mIsOut || isLost)
					{
						mind.mPlan = Plan::IDLE;
						return input;
					}
					const Player& other = mPlayers[leader];
					if (other.mVent >= 0 || (other.getDeck() == player.getDeck() && std::fabs(other.mX - player.mX) < 46.0f + (float)(bot * 5)))
					{
						// No use in standing around, except next to somebody who's busy
						if (!isBusy(other) && std::fabs(other.mSpeedX) < 0.5f)
							mind.mPlanTicks -= 4;
						return input;
					}
					return walkTo(bot, other.mX + ((other.mX > player.mX) ? -30.0f : 30.0f), other.getDeck(), there);
				}
				default:
					break;
			}

			const bool isWork = (mind.mPlan == Plan::WORK || mind.mPlan == Plan::TRICK);
			Input way = walkTo(bot, mind.mGoalX, mind.mGoalDeck, there, isWork ? getMap().mStations[mind.mGoalStation].mY : FLOOR_Y);
			way.mSabotage = input.mSabotage;
			if (mind.mPlan == Plan::REPORT && getAction(bot) == Action::REPORT)
			{
				way.mUse = true;
				return way;
			}
			if (!there)
				return way;
			switch (mind.mPlan)
			{
				case Plan::TRICK:
				{
					const int trick = getTrick(bot);
					mind.mPlan = Plan::IDLE;
					if (trick < 0)
						break;
					player.mStation = (int8_t)trick;
					player.mTampers = !isWatched(bot);		// With somebody around, it's just for show
					player.mWorkTicks = TRICK_TICKS + (int)random(2 * TICKS);
					break;
				}
				case Plan::VITALS:
					way.mUse = (getAction(bot) == Action::VITALS);
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::WORK:
					if (isHunter(bot))
					{
						// Stands there and looks busy
						player.mStation = (int8_t)mind.mGoalStation;
						player.mWorkTicks = 3 * TICKS + (int)random(3 * TICKS);
						mind.mPlan = Plan::IDLE;
					}
					else if (getAction(bot) == Action::WORK)
					{
						way.mUse = true;
						mind.mPlan = Plan::IDLE;
						mind.mPause = 30 + (int)random(150);
					}
					else
						mind.mPlan = Plan::IDLE;
					break;
				case Plan::REPAIR:
					if (getAction(bot) == Action::REPAIR && !player.mIsSpy)
						way.mUse = true;
					else
						mind.mPause = 30;			// A spy just stands around
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::LEVER:
					if (getAction(bot) == Action::LEVER)
						way.mUse = true;
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::BUTTON:
					way.mUse = (getAction(bot) == Action::BUTTON);
					mind.mPlan = Plan::IDLE;
					mind.mPause = 20;
					break;
				case Plan::FLEE:
					if (mind.mTarget >= 0 && getAction(bot) != Action::REPORT)
						way.mUse = (player.mIsSpy && getAction(bot) == Action::VENT);
					else if (mind.mTarget >= 0)
						enterVent(bot, mind.mTarget);
					mind.mPlan = Plan::IDLE;
					break;
				case Plan::LURK:
					mind.mPlan = Plan::IDLE;
					if (getAction(bot) == Action::VENT && !isWatched(bot))
					{
						enterVent(bot, mind.mTarget);
						mind.mLurks = player.mIsSpy;
					}
					break;
				case Plan::REPORT:
					mind.mPlan = Plan::IDLE;		// It's gone
					break;
				default:
					mind.mPlan = Plan::IDLE;
					mind.mPause = 20 + (int)random(90);
					break;
			}
			return way;
		}

		// ----- The meeting -----

		int Game::getTalkingTicksLeft() const	{ return std::max(getTalkingTicks() + mOvertime - mPhaseTicks, 0); }
		int Game::getVotingTicksLeft() const	{ return std::max(getVotingTicks() - mPhaseTicks, 0); }
		int Game::getVotingTicks() const		{ return hasHumans(true) ? (VOTING_TICKS + 10 * TICKS) : VOTING_TICKS; }

		void Game::startTalking()
		{
			// Everyone thinks about what they've seen before anyone talks
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				Mind& mind = mMinds[bot];
				mind.mSpoken = 0;
				mind.mAskedBy = -1;
				mind.mAsked = Say::NONE;
				mind.mAccusedOf = Say::NONE;
				mind.mConfirms = -1;
				mind.mThanks = -1;
				mind.mNumClaims = 0;
				mind.mBored = -1;
				mind.mHasNewStyle = false;
				mind.mDoubts = -1;
				mind.mPlaceAsked = -1;
				mThinkBudget[bot] = 50 * TICKS;
				mind.mSaidLazy = false;
				mind.mPatience = 0.0f;
				mind.mSorries = 0;
				mind.mWantsVote = false;
				mind.mConvinced = mind.mPuzzled = -1;
				mind.mMeetAt = -1;
				mind.mEager = 0;
				mind.mWonders = -1;
				mind.mAccused = false;
				mind.mDenied = false;
				mind.mLiar = -1;
				mind.mAskedAll = Say::NONE;
				mind.mSaidNoRole = false;
				mind.mSlipped = false;
				mind.mAccuser = -1;
				mind.mAccusedOnes = 0;
				for (int& witnesses : mind.mWitnesses)
					witnesses = 0;
				mind.mClaim = -1;
				mind.mAccuses = -1;
				mind.mTurn = mPlayers[bot].mIsHuman ? 0 : (30 + (int)random(300));
				for (uint32_t& heard : mind.mHeard)
					heard = 0;
				mReady[bot] = false;
				mVotes[bot] = NO_VOTE;
				if (mPlayers[bot].mLover >= 0)
					mind.mSuspicion[mPlayers[bot].mLover] = 0.02f;
				if (mPlayers[bot].mIsOut || mPlayers[bot].mIsSpy || mMeetingPlace < 0)
					continue;
				uint32_t since = mMeetingTick;
				for (const Capsule& capsule : mCapsules)
				{
					if (getRoomAt(capsule.mX, (float)getFloor(capsule.mDeck)) == mMeetingPlace)
						since = capsule.mTick;
				}
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Sighting& sighting = mind.mSeen[k];
					if (k == bot || mPlayers[k].mIsOut || sighting.mTick == 0)
						continue;
					const uint32_t apart = (sighting.mTick > since) ? (sighting.mTick - since) : (since - sighting.mTick);
					if (sighting.mTogether > 9 * TICKS)
					{
						// Was with me for a while. But that could be on purpose, if it happens every time
						suspect(bot, k, -0.16f / (float)(1 + mind.mCompany[k]));
						++mind.mCompany[k];
					}
					else if (apart < 7 * TICKS)
					{
						if (sighting.mRoom == mMeetingPlace)
							suspect(bot, k, 0.24f);
						else if (areNeighbors(sighting.mRoom, mMeetingPlace))
							suspect(bot, k, 0.10f);
						else
							suspect(bot, k, -0.12f);		// Too far away
					}
					const Note* note = findNote(bot, k, mMeetingPlace, 25 * TICKS);
					if (nullptr != note && note->mHeading == mMeetingPlace && k != mCaller && sighting.mTogether <= 9 * TICKS)
						suspect(bot, k, 0.14f);				// Went there, and then that happened
				}
			}
			if (mMeetingPlace >= 0)
			{
				// Finding one is nothing special. Finding all of them is
				const int reports = ++mHabits[mCaller].mReports;
				uint32_t since = 0;
				for (const Capsule& capsule : mCapsules)
					since = std::max(since, capsule.mTick);
				const bool isFresh = (mMeetingTick - std::min(since, mMeetingTick) < 4 * TICKS);
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (bot != mCaller && !mPlayers[bot].mIsOut && mMinds[bot].mSeen[mCaller].mTogether < 6 * TICKS)
						suspect(bot, mCaller, (float)(reports - 1) * 0.06f + (isFresh ? 0.05f : 0.0f));
				}
			}
			dismissVisitor();
			mLines.clear();
			mArgument = -1;
			mSilence = 0;
			mNextLine = 100;
			mAwaited = -1;
			mThinkTicks = 0;
			mGraceTicks = 0;
			mCornered = -1;
			mOvertime = 0;
			mSwap[0] = mSwap[1] = -1;
			setPhase(Phase::TALKING);
			addLine(mCaller, (mMeetingPlace >= 0) ? Say::FOUND : Say::CALLED, -1, mMeetingPlace);
		}

		static bool isClaim(Say say)		{ return say == Say::WHERE || say == Say::WITH || say == Say::HARDALIBI || say == Say::ALONE || say == Say::WORKING || say == Say::PASSING; }
		static bool isExposing(Say say)		{ return say == Say::NOTWITHME || say == Say::SAWYOU || say == Say::BEFORE || say == Say::METHERE || say == Say::NOVENT || say == Say::LIAR; }

		void Game::addLine(int from, Say say, int who, int place)
		{
			Line line;
			if (say == Say::MYJOB || say == Say::HARDJOB)
			{
				// Which one is there? The crew only talks about what's really done
				int station = -1;
				for (int k = 0; k < NUM_STATIONS && station < 0; ++k)
				{
					if (getMap().mStations[k].mRoom != place)
						continue;
					bool fits = isHunter(from) || isNeutral(from);
					for (const Job& job : mPlayers[from].mJobs)
						fits = fits || (job.mStation == k && job.mDone);
					if (fits)
						station = k;
				}
				if (station < 0)
				{
					say = Say::NOJOB;
					place = -1;
				}
				line.mExtra = (int8_t)station;
			}
			else if (say == Say::WAWARIO)
			{
				line.mExtra = (int8_t)(std::max(place, 0) % NUM_WAWARIO_TALKS);
				if (line.mExtra >= NUM_WAWARIO_FIRST && line.mExtra < FIRST_REACTION)
				{
					mArgument = (line.mExtra - NUM_WAWARIO_FIRST) / ARGUMENT_LENGTH;
					mArguments |= 1u << mArgument;
				}
				place = -1;
			}
			else if (say == Say::MYROLE)
			{
				// The place is the role here
				const Role role = (Role)(1 + std::max(place - 1, 0) % NUM_CREW_ROLES);
				line.mExtra = (int8_t)role;
				mMinds[from].mRoleClaim = role;
				place = -1;
			}
			line.mFrom = (int8_t)from;
			line.mSay = say;
			line.mWho = (int8_t)who;
			line.mIsDirect = isDirect(from, who);
			line.mPlace = (int8_t)place;
			line.mVariant = (uint8_t)random(60);
			line.mTick = mTick;
			mLines.push_back(line);
			mSilence = 0;
			mNextLine = getReadingTicks(line);
			addEvent(Event::LINE, from);
			await(line);
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k != from && !mPlayers[k].mIsOut && !mPlayers[k].mIsHuman)
					hear(k, line);
			}
			if (isClaim(say))
			{
				Mind& mind = mMinds[from];
				if (mind.mClaim < 0)
					++mHabits[from].mAlibis[place];
				if (say != Say::PASSING || mind.mClaim < 0)
				{
					if (mind.mClaim != place)
						++mind.mNumClaims;
					mind.mClaim = place;
				}
			}
			else if (say == Say::SORRY)
			{
				mMinds[from].mClaim = -1;
				++mMinds[from].mSorries;
			}
			if ((say == Say::PROOF || say == Say::SUSPECT || say == Say::WITNESS || say == Say::VENTED || say == Say::NEAR || say == Say::BET || say == Say::HARDSAW || say == Say::HARDVENT) && who >= 0)
			{
				if (mMinds[from].mAccusedOnes == 0)
					++mHabits[from].mAccusations;
				mMinds[from].mAccusedOnes |= (1u << who);
			}
			findCornered();
		}

		bool Game::canSay(int index) const
		{
			return mPhase == Phase::TALKING && !mPlayers[index].mIsOut && mMinds[index].mTurn <= 0;
		}

		void Game::apply(int index, const Command& command)
		{
			// They could come from another console, so anything's possible
			if (index < 0 || index >= getNumPlayers() || !mPlayers[index].mIsHuman)
				return;
			const bool hasWho = (command.mWho >= 0 && command.mWho < getNumPlayers());
			switch (command.mKind)
			{
				case Command::SAY:
					if ((needsWho(command.mSay) && (!hasWho || command.mWho == index || (mPlayers[command.mWho].mIsOut && !isAboutLocked(command.mSay)))) || (needsPlace(command.mSay) && (command.mPlace < 0 || command.mPlace >= NUM_ROOMS)))
						break;
					say(index, command.mSay, hasWho ? command.mWho : -1, (command.mPlace >= 0 && command.mPlace < ((command.mSay == Say::WAWARIO) ? NUM_WAWARIO_TALKS : NUM_ROOMS)) ? command.mPlace : -1);  break;
				case Command::SWAP:
					if (canSwap(index) && hasWho && command.mPlace >= 0 && command.mPlace < getNumPlayers() && command.mPlace != command.mWho && !mPlayers[command.mWho].mIsOut && !mPlayers[command.mPlace].mIsOut)
					{
						mSwap[0] = command.mWho;
						mSwap[1] = command.mPlace;
					}
					break;
				case Command::VOTE:		vote(index, hasWho ? command.mWho : (command.mPlace == 1 && isWawarioAround()) ? WAWARIO_VOTE : SKIP_VOTE);  break;
				case Command::READY:	if (mPhase == Phase::TALKING) setReady(index);  break;
				case Command::FINISH:	if (mPhase == Phase::PLAYING) finishWork(index);  break;
				case Command::CANCEL:	cancelWork(index);  break;
				case Command::THINK:	hesitate(index);  break;
				case Command::LEAVE:
				{
					Player& player = mPlayers[index];
					Mind& mind = mMinds[index];
					player.mIsHuman = false;
					player.mRepairs = false;
					player.mWorkTicks = std::max(player.mWorkTicks, 2 * TICKS);
					mind.mPlan = Plan::IDLE;
					mind.mPlanTicks = 0;
					mind.mPause = 60;
					mind.mStuck = 0;
					mind.mTurn = std::max(mind.mTurn, 60);
					mind.mVoteAt = mPhaseTicks + 60 + (int)random(3 * TICKS);
					break;
				}
				default:  break;
			}
		}

		uint32_t Game::getChecksum() const
		{
			uint32_t hash = 2166136261u;
			const auto add = [&](uint32_t value)  { hash = (hash ^ value) * 16777619u; hash ^= hash >> 15; };
			const auto addFloat = [&](float value)  { uint32_t bits = 0; memcpy(&bits, &value, 4); add(bits); };
			add(mRandom);
			add(mTick);
			add((uint32_t)mLightTicks | ((uint32_t)mPrints.size() << 16));
			add((uint32_t)mPhase | ((uint32_t)mPhaseTicks << 4));
			add((uint32_t)mSabotage | ((uint32_t)mSabotageTicks << 4));
			add((uint32_t)mLines.size() | ((uint32_t)mCapsules.size() << 16) | ((uint32_t)mBombs.size() << 24));
			add((uint32_t)mDoorPause | ((uint32_t)(mCornered + 1) << 16) | ((uint32_t)(mSwap[0] + 1) << 21) | ((uint32_t)(mSwap[1] + 1) << 26));
			add((uint32_t)mVisitTicks | ((uint32_t)mVisitor.mStage << 14) | ((uint32_t)mVisitor.mGag << 17) | ((uint32_t)(mVisitor.mTarget + 1) << 21));
			addFloat(mVisitor.mX);
			for (size_t k = 0; k < mPlayers.size(); ++k)
			{
				const Player& player = mPlayers[k];
				add((uint32_t)player.mStunTicks | ((uint32_t)player.mDizzyTicks << 10) | ((uint32_t)player.mStinkTicks << 20));
				addFloat(player.mX);
				addFloat(player.mY);
				addFloat(player.mSpeedX);
				add((player.mIsOut ? 1 : 0) | (player.mIsHuman ? 2 : 0) | ((uint32_t)(player.mStation + 1) << 4) | ((uint32_t)(player.mVent + 1) << 12) | ((uint32_t)player.getJobsDone() << 20));
				add((uint32_t)mVotes[k]);
				if (k < mHoles.size())
					add((uint32_t)(mHoles[k].mRoom * 1000 + mHoles[k].mX));
				add((uint32_t)player.mSkillTicks | ((uint32_t)player.mHackTicks << 14) | (player.mChecks ? 0x40000000u : 0) | (player.mHypnotized ? 0x80000000u : 0));
				add((uint32_t)player.mHypnoTicks | ((uint32_t)(player.mMedic + 1) << 12) | ((uint32_t)(player.mSample + 1) << 17) | ((uint32_t)(player.mScene + 1) << 22));
				for (size_t i = 0; i < mPlayers.size(); ++i)
					addFloat(mMinds[k].mSuspicion[i]);
			}
			return hash;
		}

		bool Game::say(int index, Say say, int who, int place)
		{
			if (!canSay(index) || (say == Say::ALLWRONG && mCornered != index) || (isHard(say) && (!isShowdown() || (mCornered == index) != (say == Say::HARDALIBI || say == Say::HARDJOB))))
				return false;
			mMinds[index].mTurn = 60;
			addLine(index, say, who, place);
			return true;
		}

		float Game::getCredibility(int player) const
		{
			// Those who accuse somebody in each meeting aren't taken seriously anymore, even less if they were wrong
			const Habits& habits = mHabits[player];
			return 1.0f / (1.0f + (float)std::max(habits.mAccusations - 2, 0) * 0.20f + (float)habits.mMistakes * 0.35f);
		}

		void Game::judgeTalking()
		{
			// How somebody has behaved in this meeting, not only what they've said
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				int lines = 0;
				bool hasReason = false;
				for (const Line& line : mLines)
				{
					if (line.mFrom != k || line.mSay == Say::FOUND || line.mSay == Say::CALLED)
						continue;
					++lines;
					hasReason = hasReason || line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::TAMPER || line.mSay == Say::SAW || line.mSay == Say::HEADING ||
								line.mSay == Say::NEAR || line.mSay == Say::SUSPECT || line.mSay == Say::LAZY || line.mSay == Say::ALWAYS || line.mSay == Say::ASK_DOING || line.mSay == Say::BET || line.mSay == Say::WATCH || line.mSay == Say::ASK_PLACE;
				}
				float change = 0.0f;
				if (lines == 0)
					change += 0.05f * (float)std::min(++mHabits[k].mSilences, 3);		// Very quiet over there
				else if (lines > 9)
					change += 0.02f * (float)std::min(lines - 9, 6);					// Talks and talks and talks
				if (k == mCaller && mMeetingPlace < 0 && !hasReason)
					change += 0.14f;													// And why did they press the button?
				if (change == 0.0f)
					continue;
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (bot != k && !mPlayers[bot].mIsHuman && !mPlayers[bot].mIsOut)
						suspect(bot, k, change * (0.6f + randomFloat() * 0.8f));
				}
			}
		}

		bool Game::isDirect(int from, int who) const
		{
			const Line* question = (who >= 0) ? getQuestion(from) : nullptr;
			return (nullptr != question && question->mFrom == who && question->mWho == from);
		}

		const Line* Game::getQuestion(int player) const
		{
			const Line* question = nullptr;
			for (const Line& line : mLines)
			{
				if (line.mFrom == player)
					question = nullptr;
				else if ((isAskingAll(line.mSay) || line.mSay == Say::ASK_ALL) && !mPlayers[line.mFrom].mIsOut)
					question = (nullptr == question || isAskingAll(question->mSay) || question->mSay == Say::ASK_ALL) ? &line : question;		// They'd like to know that from everyone
				else if (line.mWho == player && line.mSay != Say::GRATEFUL && !mPlayers[line.mFrom].mIsOut)
				{
					// A question is more urgent than a remark
					if (nullptr == question || isQuestion(line.mSay) || !isQuestion(question->mSay))
						question = &line;
				}
			}
			return question;
		}

		bool Game::hasHumans(bool onlyActive) const
		{
			for (const Player& player : mPlayers)
			{
				if (player.mIsHuman && !(onlyActive && player.mIsOut))
					return true;
			}
			return false;
		}

		int Game::getReadingTicks(const Line& line) const
		{
			// CPUs are quick, everybody else wants to read it
			if (!hasHumans(false))
				return 85;
			static const std::vector<std::string> NAMES(MAX_PLAYERS, "SOMEBODY");
			return 110 + (int)getText(line, NAMES.data()).length() * 7 / 2;
		}

		void Game::await(const Line& line)
		{
			if (line.mFrom == mAwaited)
				mAwaited = -1;
			if (line.mFrom == mThinking)
				mThinkTicks = 0;
			const int who = line.mWho;
			if (who < 0 || who == line.mFrom || !mPlayers[who].mIsHuman || mPlayers[who].mIsOut || mReady[who] || line.mSay == Say::GRATEFUL)
				return;
			mAwaited = who;
			mAwaitedTicks = (isQuestion(line.mSay) ? 16 : 11) * TICKS;
		}

		int Game::getTalkingTicks() const
		{
			const int more = std::max(getNumPlayers() - 10, 0) * 3 * TICKS;		// A big ship has a lot to talk about
			for (const Player& player : mPlayers)
			{
				if (player.mIsHuman && !player.mIsOut)
					return TALKING_TICKS + 70 * TICKS + more;		// They have to read all that, and find their words
			}
			return TALKING_TICKS + more;
		}

		void Game::setReady(int index)
		{
			mReady[index] = true;
			if (mAwaited == index)
				mAwaited = -1;
			if (mThinking == index)
				mThinkTicks = 0;
		}

		void Game::hesitate(int index)
		{
			if (!canSay(index) || mReady[index] || (mThinkTicks > 0 && mThinking != index))
				return;
			mThinking = index;
			mThinkTicks = 5 * TICKS;
		}

		void Game::updateTalking()
		{
			if (mAwaited >= 0)
			{
				// Their answer may still come, but nobody stands around until then
				if (!mPlayers[mAwaited].mIsHuman || mPlayers[mAwaited].mIsOut || --mAwaitedTicks <= 0)
					mAwaited = -1;
			}
			if (mThinkTicks > 0)
			{
				// Somebody's looking for the right words
				--mThinkBudget[mThinking];
				if (mThinkBudget[mThinking] <= 0 || mPlayers[mThinking].mIsOut || !mPlayers[mThinking].mIsHuman)
					mThinkTicks = 0;
				else
					--mThinkTicks;
			}
			else if (mAwaited < 0)
				++mSilence;
			--mNextLine;
			bool humansReady = true;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				Mind& mind = mMinds[k];
				--mind.mTurn;
				if (mPlayers[k].mIsHuman)
					humansReady = humansReady && mReady[k];
			}
			if (mNextLine <= 0)
			{
				// Those who got asked come first
				const auto getUrgency = [](const Mind& mind)  { return (mind.mAskedBy >= 0) ? 2 : (mind.mAskedAll != Say::NONE) ? 1 : 0; };
				int next = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					const Mind& mind = mMinds[k];
					if (mPlayers[k].mIsOut || mPlayers[k].mIsHuman || (mind.mTurn > 0 && mind.mAskedBy < 0))
						continue;
					// The one who's just been spoken to
					const bool isMeant = (!mLines.empty() && mLines.back().mWho == k && (mind.mAskedBy >= 0 || mind.mTurn <= 60));
					if (isMeant)
					{
						next = k;
						break;
					}
					if (next < 0 || getUrgency(mind) > getUrgency(mMinds[next]) || (getUrgency(mind) == getUrgency(mMinds[next]) && mind.mTurn < mMinds[next].mTurn))
						next = k;
				}
				if (next >= 0)
					speak(next);
			}
			bool anyHuman = false;
			for (const Player& player : mPlayers)
				anyHuman = anyHuman || (player.mIsHuman && !player.mIsOut);
			// Whoever is in the middle of a sentence may finish it
			const bool isInTime = (mPhaseTicks < getTalkingTicks() + mOvertime || (mThinkTicks > 0 && ++mGraceTicks < 7 * TICKS));
			if (!isInTime || (mSilence > (anyHuman ? 16 : 7) * TICKS) || (anyHuman && humansReady && mPhaseTicks > 120))
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// No answer is an answer, too
					const Line* question = getQuestion(k);
					if (!mPlayers[k].mIsHuman || mPlayers[k].mIsOut || nullptr == question || !isQuestion(question->mSay))
						continue;
					for (int bot = 0; bot < getNumPlayers(); ++bot)
					{
						if (bot != k && !mPlayers[bot].mIsHuman)
							suspect(bot, k, (bot == question->mFrom) ? 0.12f : 0.05f);
					}
				}
				judgeTalking();
				setPhase(Phase::VOTING);
				mAllVotedTicks = 0;
				addEvent(Event::VOTE);
				for (int k = 0; k < getNumPlayers(); ++k)
					mMinds[k].mVoteAt = 40 + (int)((1.3f - mMinds[k].mTraits.mBold) * (float)random(8 * TICKS));
			}
		}

		void Game::speak(int bot)
		{
			Player& player = mPlayers[bot];
			Mind& mind = mMinds[bot];
			const Personality& personality = mMinds[bot].mTraits;
			const int asked = mind.mAskedBy;
			mind.mAskedBy = -1;
			mind.mTurn = 260 + (int)((1.4f - personality.mTalkative) * (float)random(700));
			++mind.mSpoken;
			if (asked < 0 && mind.mAskedAll == Say::NONE && talkToWawario(bot))
				return;

			// The place to talk about: spies don't admit having been there
			int place = player.getRoom();
			if (mind.mClaim >= 0)
				place = mind.mClaim;
			else if (isHunter(bot) && (place == mMeetingPlace || random(6) == 0))
			{
				const int neighbor = (place % getMap().mPerDeck == 0) ? (place + 1) : (place % getMap().mPerDeck == getMap().mPerDeck - 1) ? (place - 1) : (place + ((random(2) == 0) ? 1 : -1));
				place = (random(3) == 0) ? (int)random(NUM_ROOMS) : neighbor;
				if (place == mMeetingPlace)
					place = (place + getMap().mPerDeck) % NUM_ROOMS;
			}

			// Whom they'd accuse. A spy goes along with the others, and never accuses their own kind
			int top = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || (player.mIsSpy && mPlayers[k].mIsSpy))
					continue;
				if (top < 0 || mind.mSuspicion[k] > mind.mSuspicion[top])
					top = k;
			}
			if (showdown(bot, place))
				return;
			// An answer first, whatever else is on their mind. That comes right after it
			if (asked >= 0 || mind.mAskedAll != Say::NONE)
			{
				const Say question = (asked >= 0) ? mind.mAsked : mind.mAskedAll;
				((asked >= 0) ? mind.mAsked : mind.mAskedAll) = Say::NONE;
				const bool hasMore = (top >= 0 && mind.mCertain[top] && (mind.mHeard[top] & (1u << bot)) == 0) || mind.mLiar >= 0 || mind.mAccuser >= 0;
				if (hasMore)
					mind.mTurn = std::min(mind.mTurn, 90);
				answer(bot, question, asked, top, place);
				return;
			}
			if (top >= 0 && mind.mCertain[top] && (mind.mHeard[top] & (1u << bot)) == 0)
			{
				mind.mHeard[top] |= (1u << bot);
				mind.mAccuses = top;
				// Has somebody said it already? Then they need some help
				for (const Line& line : mLines)
				{
					if ((line.mSay == Say::WITNESS || line.mSay == Say::VENTED) && line.mWho == top && line.mFrom != bot && !mPlayers[line.mFrom].mIsOut)
					{
						addLine(bot, Say::BACK, line.mFrom, -1);
						return;
					}
				}
				if (random(7) == 0 && !hasBeenSaid(Say::PROOF))
					addLine(bot, Say::PROOF, top, -1);
				else if (mind.mSeenVent[top])
					addLine(bot, Say::VENTED, top, mind.mVentRoom[top]);
				else
					addLine(bot, Say::WITNESS, top, -1);
				return;
			}
			if (isHunter(bot) && mind.mAccuser >= 0)
			{
				// Caught! So it's one word against the other
				const int accuser = mind.mAccuser;
				mind.mAccuser = -1;
				if (random(3) != 0 && !mPlayers[accuser].mIsSpy)
				{
					mind.mAccuses = accuser;
					mind.mAccused = false;
					addLine(bot, (random(2) == 0) ? Say::WITNESS : Say::LIAR, accuser, -1);
					return;
				}
			}
			if (mind.mLiar >= 0)
			{
				const int liar = mind.mLiar;
				mind.mLiar = -1;
				// Once is enough, except for those it's about
				const bool isPersonal = (mind.mLieSay == Say::NOTWITHME || mind.mLieSay == Say::METHERE || mind.mLieSay == Say::LIAR);
				if (!mPlayers[liar].mIsOut && !isExposed(liar, isPersonal ? bot : -1) && (mind.mLieWho < 0 || !mPlayers[mind.mLieWho].mIsOut))
				{
					addLine(bot, mind.mLieSay, (mind.mLieWho >= 0) ? mind.mLieWho : liar, mind.mLiePlace);
					return;
				}
			}
			if (mind.mScanned && asked < 0)
			{
				mind.mScanned = false;
				if (mMeetingPlace < 0 && !hasBeenSaid(Say::SCAN) && !hasBeenSaid(Say::VITALS))
				{
					addLine(bot, (player.mRole == Role::SCIENTIST) ? Say::SCAN : Say::VITALS, -1, -1);			// That's why we're here
					return;
				}
			}
			if (player.mTracks >= 0 && asked < 0 && !mPlayers[player.mTracks].mIsOut && !mind.mNotes[player.mTracks].empty() && !hasBeenSaid(Say::TRACKED, bot) && random(2) == 0)
			{
				mind.mHeard[player.mTracks] |= (1u << bot);
				addLine(bot, Say::TRACKED, player.mTracks, mind.mNotes[player.mTracks].back().mRoom);
				return;
			}
			if (asked < 0 && mPhaseTicks > 5 * TICKS)
			{
				const bool isHere = hasBeenSaid(Say::ROBOTNIK) && !hasBeenSaid(Say::ROBOTNIK, bot);
				if ((bot == mRobotnik) ? (!mind.mSlipped && random(isHere ? 3 : 14) == 0) : (mLines.back().mSay == Say::ROBOTNIK && mLines.back().mFrom != bot && random(9) == 0))
				{
					mind.mSlipped = true;			// He just can't help it. And some think that's funny
					addLine(bot, Say::HOHO, -1, -1);
					return;
				}
				if (!hasBeenSaid(Say::ROBOTNIK) && random(45) == 0)
				{
					addLine(bot, Say::ROBOTNIK, -1, -1);
					return;
				}
			}
			if (mind.mPlaceAsked >= 0 && asked < 0)
			{
				int who = -1;
				const int room = mind.mPlaceAsked;
				mind.mPlaceAsked = -1;
				const Note* note = findSomebody(bot, room, who);
				if (nullptr != note)
				{
					mind.mHeard[who] |= (1u << bot);
					addLine(bot, note->mWorked ? Say::SEENWORK : (note->mRoom != room) ? Say::HEADING : Say::SAW, who, room);
					return;
				}
			}
			if (mind.mDoubts >= 0 && asked < 0)
			{
				const int who = mind.mDoubts;
				mind.mDoubts = -1;
				if (!mPlayers[who].mIsOut && mind.mSuspicion[who] < 0.42f)
				{
					const bool isFar = (mMeetingPlace >= 0 && hasRecentlySeen(bot, who, 9 * TICKS) && !areNeighbors(mind.mSeen[who].mRoom, mMeetingPlace));
					addLine(bot, (who == mCaller && mMeetingPlace >= 0 && random(2) == 0 && !hasBeenSaid(Say::FINDER, bot)) ? Say::FINDER : isFar ? Say::TOOFAR : (random(3) == 0) ? Say::HEAROUT : Say::DOUBT, who, -1);
					return;
				}
			}
			if ((mind.mConvinced >= 0 || mind.mPuzzled >= 0) && asked < 0)
			{
				const bool isFine = (mind.mConvinced >= 0);
				const int who = isFine ? mind.mConvinced : mind.mPuzzled;
				mind.mConvinced = mind.mPuzzled = -1;
				if (!mPlayers[who].mIsOut && random(3) != 0)
				{
					addLine(bot, isFine ? Say::CONVINCED : Say::ODD, who, -1);
					return;
				}
			}
			if (mind.mBored >= 0 && asked < 0)
			{
				const int who = mind.mBored;
				mind.mBored = -1;
				if (!mPlayers[who].mIsOut && mMinds[who].mClaim >= 0)
				{
					addLine(bot, Say::ALWAYS, who, mMinds[who].mClaim);
					return;
				}
			}
			if (asked < 0 && mMeetingPlace < 0 && !isHunter(bot) && mPhaseTicks > 9 * TICKS && mLines.back().mFrom != mCaller && bot != mCaller && !mPlayers[mCaller].mIsOut)
			{
				// So? Why are we here?
				bool isExplained = false;
				for (const Line& line : mLines)
					isExplained = isExplained || (line.mSay != Say::CALLED && line.mFrom == mCaller) || (line.mSay == Say::ASK_WHY && line.mWho == mCaller);
				if (!isExplained)
				{
					addLine(bot, Say::ASK_WHY, mCaller, -1);
					return;
				}
			}
			if (mind.mConfirms >= 0)
			{
				// Somebody's alibi, and it's true. Or both of them are spies
				const int who = mind.mConfirms;
				mind.mConfirms = -1;
				if (!mPlayers[who].mIsOut && (mind.mHeard[who] & (1u << bot)) == 0)
				{
					mind.mHeard[who] |= (1u << bot);
					const std::vector<Note>& notes = mind.mNotes[who];
					if (!notes.empty() && notes.back().mWorked && random(2) == 0)
						addLine(bot, Say::SEENWORK, who, notes.back().mRoom);
					else
						addLine(bot, Say::VOUCH, who, -1);
					return;
				}
			}
			if (asked < 0)
			{
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// Something they've seen with their own eyes. Those they trust get asked about it first
					if (mind.mTamperRoom[k] < 0 || mPlayers[k].mIsOut || (mind.mHeard[k] & (1u << bot)) != 0)
						continue;
					const int room = mind.mTamperRoom[k];
					mind.mTamperRoom[k] = -1;
					if (mind.mSuspicion[k] < 0.52f)
					{
						mind.mWonders = k;
						addLine(bot, Say::ASK_DOING, k, room);
					}
					else
					{
						mind.mHeard[k] |= (1u << bot);
						mind.mAccuses = k;
						// Somebody else has seen it, too, and has already said so
						int first = -1;
						for (const Line& line : mLines)
							first = (first < 0 && line.mSay == Say::TAMPER && line.mWho == k && line.mPlace == room && line.mFrom != bot) ? line.mFrom : first;
						if (first >= 0 && !mPlayers[first].mIsOut)
							addLine(bot, Say::BACK, first, -1);
						else
							addLine(bot, Say::TAMPER, k, room);
					}
					return;
				}
			}
			if (!mCapsules.empty() && !hasBeenSaid(Say::ASK_LAST) && mPhaseTicks > 4 * TICKS && random(12) == 0)
			{
				addLine(bot, Say::ASK_LAST, mCapsules[random((uint32_t)mCapsules.size())].mWho, -1);
				return;
			}
			if (mind.mClaim < 0 && random(2) != 0)
			{
				tellWhere(bot, place);
				return;
			}
			if (mind.mAccused)
			{
				mind.mAccused = false;
				const Say reason = mind.mAccusedOf;
				const int accuser = mind.mAccusedFrom;
				if ((reason == Say::SAW || reason == Say::HEADING || reason == Say::NEAR) && !mind.mDenied && random(3) != 0)
				{
					mind.mDenied = true;
					if (reason != Say::NEAR && random(2) == 0)
						addLine(bot, Say::ADMIT, -1, -1);
					else
						addLine(bot, Say::PASSING, -1, (mMeetingPlace >= 0) ? mMeetingPlace : place);
				}
				else if (reason == Say::CHANGED || reason == Say::BEFORE || (reason == Say::SAWYOU && random(2) == 0) || (reason == Say::LIAR && mind.mSorries == 0 && random(4) == 0))
				{
					addLine(bot, (mind.mSorries == 0) ? Say::SORRY : Say::DENY, -1, -1);
					mind.mDenied = true;
				}
				else if (top >= 0 && mind.mAccuses != top && (mind.mDenied || randomFloat() < personality.mBold * 0.6f))
				{
					mind.mAccuses = top;
					if (!accuse(bot, top))
						addLine(bot, Say::SUSPECT, top, -1);
				}
				else if (accuser >= 0 && !mPlayers[accuser].mIsOut && (reason == Say::SUSPECT || reason == Say::AGREE || reason == Say::VOTEFOR) && random(2) == 0)
					addLine(bot, Say::ASK_WHY, accuser, -1);
				else if (!mind.mDenied)
				{
					mind.mDenied = true;
					if (random(5) < 2 || !excuse(bot, accuser))
						addLine(bot, Say::DENY, -1, -1);
				}
				else if (!hasBeenSaid(Say::TRUSTME, bot) && random(2) == 0)
					addLine(bot, Say::TRUSTME, -1, -1);
				else if (random(3) == 0 || !excuse(bot, accuser))
					mNextLine = 5;					// Speechless
				return;
			}
			if (mind.mThanks >= 0)
			{
				const int who = mind.mThanks;
				mind.mThanks = -1;
				if (!mPlayers[who].mIsOut && random(3) == 0)
				{
					addLine(bot, Say::GRATEFUL, who, -1);
					return;
				}
			}
			const int misleader = getMisleader();
			if (misleader >= 0 && misleader != bot && !(player.mIsSpy && mPlayers[misleader].mIsSpy) && !mind.mCertain[misleader] && random(3) == 0)
			{
				// That hasn't been forgotten
				bool isKnown = false;
				for (const Line& line : mLines)
					isKnown = isKnown || (line.mSay == Say::MISLED);
				if (!isKnown)
				{
					addLine(bot, Say::MISLED, misleader, -1);
					return;
				}
			}
			if (top >= 0 && isHunter(bot) && mMeetingPlace >= 0 && mind.mAccuses < 0 && random(12) == 0)
			{
				mind.mAccuses = top;					// The big lie
				if (random(2) == 0)
					addLine(bot, Say::VENTED, top, (random(3) == 0) ? (int)random(NUM_ROOMS) : getMap().mVents[random(NUM_VENTS)].mRoom);		// Is there really one?
				else
					addLine(bot, Say::WITNESS, top, -1);
				return;
			}
			if (top >= 0 && mind.mAccuses != top && mind.mSuspicion[top] > (isHunter(bot) ? 0.38f : 0.62f) - personality.mBold * 0.15f)
			{
				mind.mAccuses = top;
				if (mMinds[top].mNumClaims >= 2 && random(2) == 0)
					addLine(bot, Say::CHANGED, top, -1);
				else if (accuse(bot, top))
					{}
				else if (mind.mSuspicion[top] > (isHunter(bot) ? 0.55f : 0.72f) && randomFloat() < personality.mBold * 0.4f && !hasBeenSaid(Say::BET, bot))
					addLine(bot, Say::BET, top, -1);
				else if (top == mCaller && mMeetingPlace >= 0 && random(2) == 0)
					addLine(bot, (random(2) == 0) ? Say::SELFREPORT : Say::QUICK, top, -1);
				else
				{
					bool isKnown = false;
					for (const Line& line : mLines)
						isKnown = isKnown || (line.mWho == top && line.mFrom != bot && (line.mSay == Say::SUSPECT || line.mSay == Say::NEAR || line.mSay == Say::SAW));
					addLine(bot, (isKnown && random(3) != 0) ? Say::AGREE : (mind.mSeen[top].mTogether > 4 * TICKS && random(3) == 0) ? Say::STALKS : Say::SUSPECT, top, -1);
				}
				return;
			}
			if (top >= 0 && !mind.mWantsVote && mPhaseTicks > getTalkingTicks() * 6 / 10 && mind.mSuspicion[top] > (isHunter(bot) ? 0.50f : 0.70f))
			{
				mind.mWantsVote = true;
				addLine(bot, Say::VOTEFOR, top, -1);
				return;
			}
			// Somebody who was with them, or somebody who hasn't said anything
			std::vector<int> friends;
			std::vector<int> silent;
			std::vector<int> curious;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut)
					continue;
				if ((mind.mSeen[k].mTogether > 7 * TICKS || (player.mIsSpy && mPlayers[k].mIsSpy && random(5) == 0)) && (mind.mHeard[k] & (1u << bot)) == 0)
					friends.push_back(k);
				// Asking twice is enough
				int questions = 0;
				for (const Line& line : mLines)
					questions += (isQuestion(line.mSay) && line.mWho == k) ? 1 : 0;
				if (mMinds[k].mClaim < 0 && k != mCaller && questions < 2)
					silent.push_back(k);
				else if (questions < 2)
					curious.push_back(k);
			}
			if (random(4) == 0 && suggest(bot, top))
				return;
			if (!friends.empty() && random(3) != 0)
			{
				const int who = friends[random((uint32_t)friends.size())];
				mind.mHeard[who] |= (1u << bot);
				addLine(bot, Say::VOUCH, who, -1);
			}
			else if (!silent.empty() && random(5) != 0)
			{
				askSomething(bot, silent[random((uint32_t)silent.size())]);
			}
			else if (!curious.empty() && random(3) == 0)
				askSomething(bot, curious[random((uint32_t)curious.size())]);
			else if (mind.mSpoken < 5 && random(3) != 0)
			{
				// Somebody who's never been seen with any work
				int idle = -1;
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					if (k != bot && !mPlayers[k].mIsOut && !(player.mIsSpy && mPlayers[k].mIsSpy) && !mind.mSeenWork[k] && mind.mIdleTicks[k] > 9 * TICKS && (idle < 0 || mind.mIdleTicks[k] > mind.mIdleTicks[idle]))
						idle = k;
				}
				if (idle >= 0 && !mind.mSaidLazy)
				{
					mind.mSaidLazy = true;
					suspect(bot, idle, 0.06f);
					addLine(bot, Say::LAZY, idle, -1);
				}
				else
					tellSeen(bot);
			}
			else if (top >= 0 && mind.mAccuses < 0 && !mPlayers[top].mIsOut && mind.mSuspicion[top] > 0.33f && randomFloat() < personality.mBold * 0.45f)
			{
				mind.mAccuses = top;					// Just a hunch, but somebody has to say something
				addLine(bot, Say::SUSPECT, top, -1);
			}
			else if (mind.mSpoken < 5 && random(2) == 0 && (top < 0 || mind.mSuspicion[top] < 0.62f))
				addLine(bot, Say::SKIP, -1, -1);
			else if (random(3) != 0 || !suggest(bot, top))
			{
				mind.mTurn = 900;				// Nothing more to say
				mNextLine = 5;
			}
		}

		bool Game::isExposed(int liar, int by) const
		{
			for (const Line& line : mLines)
			{
				if (line.mWho == liar && isExposing(line.mSay) && (by < 0 || line.mFrom == by))
					return true;
			}
			return false;
		}

		void Game::askSomething(int bot, int who)
		{
			const Mind& mind = mMinds[bot];
			const bool isQuiet = (mMinds[who].mClaim < 0 && who != mCaller);
			switch (random(isQuiet ? 6 : 7))
			{
				case 0:		addLine(bot, isQuiet ? Say::ASK : Say::ASK_WAY, who, -1);  break;
				case 1:		addLine(bot, isQuiet ? Say::ASK : Say::ASK_THINK, who, -1);  break;
				case 2:		addLine(bot, isQuiet ? Say::ASK_WHO : Say::ASK_TRUST, who, -1);  break;
				case 3:		addLine(bot, Say::ASK_SEEN, who, -1);  break;
				case 4:		addLine(bot, Say::ASK_JOB, who, -1);  break;
				case 5:		addLine(bot, (mSetup.mHasRoles && mMinds[who].mRoleClaim == Role::NONE && !mMinds[who].mSaidNoRole) ? Say::ASK_ROLE : Say::ASK_THINK, who, -1);  break;
				default:	addLine(bot, (mind.mSuspicion[who] > 0.45f || random(4) == 0) ? Say::ASK_YOU : (random(3) != 0) ? Say::ASK_ME : Say::ASK_SAWME, who, -1);  break;
			}
		}

		void Game::giveReason(int bot, int who)
		{
			// What there is against somebody, even if it isn't much
			const Mind& mind = mMinds[bot];
			if (accuse(bot, who))
				return;
			std::vector<Say> reasons;
			if (mMinds[who].mNumClaims >= 2)
				reasons.push_back(Say::CHANGED);
			if (!mind.mSeenWork[who] && mind.mIdleTicks[who] > 9 * TICKS)
				reasons.push_back(Say::LAZY);
			if (mind.mSeen[who].mTogether > 4 * TICKS)
				reasons.push_back(Say::STALKS);
			if (who == mCaller && mMeetingPlace >= 0)
				reasons.push_back((random(2) == 0) ? Say::SELFREPORT : Say::QUICK);
			if (reasons.empty() || random(5) == 0)
				addLine(bot, Say::FEELING, -1, -1);
			else
				addLine(bot, reasons[random((uint32_t)reasons.size())], who, -1);
		}

		bool Game::wasRecent(uint32_t tick) const	{ return tick != 0 && tick + 25 * TICKS > mMeetingTick; }

		bool Game::excuse(int bot, int accuser)
		{
			// Whatever sounds good. The honest ones only say what's true, and still don't always get believed
			const Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			if (bot == mCaller && mMeetingPlace >= 0 && (mind.mAccusedOf == Say::SELFREPORT || mind.mAccusedOf == Say::QUICK) && !hasBeenSaid(Say::NOTSELF, bot))
			{
				addLine(bot, Say::NOTSELF, -1, -1);
				return true;
			}
			std::vector<Say> excuses;
			const auto add = [&](Say say)
			{
				if (!hasBeenSaid(say, bot))
					excuses.push_back(say);
			};
			if (wasRecent(mDarkTick) || (isHunter(bot) && random(8) == 0))
				add(Say::DARK);
			if (wasRecent(mBrokenTick) && (isHunter(bot) || nullptr != findNote(bot, bot, mBrokenRoom, 25 * TICKS)))
				add(Say::REPAIR);
			if (random(4) == 0)
				add(Say::LOST);
			if (random(4) == 0)
				add(Say::FLED);
			add(Say::COINCIDENCE);
			if (random(2) == 0)
				add(Say::CHECKME);
			const bool isAccused = (accuser >= 0 && !mPlayers[accuser].mIsOut && !(player.mIsSpy && mPlayers[accuser].mIsSpy));
			if (isAccused && (mind.mSeen[accuser].mTogether > 5 * TICKS || (isHunter(bot) && random(6) == 0)))
				add(Say::SPARED);
			if (isAccused)
				add(Say::FRAMED);
			if (excuses.empty())
				return false;
			const Say say = excuses[random((uint32_t)excuses.size())];
			addLine(bot, say, needsWho(say) ? accuser : -1, -1);
			return true;
		}

		void Game::tellRole(int bot)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			Role role = player.mRole;
			if (isHunter(bot))
			{
				// Sticks to the story, and doesn't take what somebody else has already claimed
				role = mind.mRoleClaim;
				if (role == Role::NONE && !mind.mSaidNoRole && random(3) == 0)
				{
					role = (Role)(1 + random(NUM_CREW_ROLES));
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && mMinds[k].mRoleClaim == role)
							role = Role::NONE;
					}
				}
			}
			mind.mSaidNoRole = (role == Role::NONE);
			if (role == Role::NONE)
				addLine(bot, Say::NOROLE, -1, -1);
			else
				addLine(bot, Say::MYROLE, -1, (int)role);
		}

		void Game::answer(int bot, Say question, int from, int top, int place)
		{
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const auto getJobRoom = [&](int wanted)
			{
				// Where they've really done something
				int room = -1;
				for (const Job& job : player.mJobs)
				{
					if (job.mDone && (wanted < 0 || getMap().mStations[job.mStation].mRoom == wanted))
						room = getMap().mStations[job.mStation].mRoom;
				}
				return room;
			};
			switch (question)
			{
				case Say::ASK_DOING:
				{
					const int room = mind.mAskedPlace;
					if (room < 0)
						tellWhere(bot, place);
					else if (random(6) == 0)
						addLine(bot, (random(2) == 0) ? Say::DUNNO : Say::DENY, -1, -1);
					else if ((isHunter(bot) ? (random(3) == 0) : (getJobRoom(room) >= 0)) && random(3) != 0)
						addLine(bot, Say::MYJOB, -1, room);
					else
						addLine(bot, (random(4) == 0) ? Say::PASSING : Say::WORKING, -1, room);
					break;
				}
				case Say::ASK_SEEN:
					if (top >= 0 && mind.mCertain[top] && accuse(bot, top))
					{
						mind.mHeard[top] |= (1u << bot);
						mind.mAccuses = top;
					}
					else
						tellSeen(bot);
					break;
				case Say::ASK_WHY:
				{
					// Whom had they accused?
					const int who = mind.mAccuses;
					if (who < 0 || mPlayers[who].mIsOut)
						addLine(bot, (from == -1 || random(2) == 0) ? Say::FEELING : Say::NOIDEA, -1, -1);
					else
						giveReason(bot, who);
					break;
				}
				case Say::ASK_WHO:
				{
					int friendly = -1;
					bool isAlone = true;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut)
							continue;
						isAlone = isAlone && !hasRecentlySeen(bot, k, 10 * TICKS);
						if (mind.mSeen[k].mTogether > 5 * TICKS && hasRecentlySeen(bot, k, 8 * TICKS) && (friendly < 0 || mind.mSeen[k].mTogether > mind.mSeen[friendly].mTogether))
							friendly = k;
					}
					if (friendly >= 0 && place == player.getRoom())
						addLine(bot, Say::WITH, friendly, place);
					else if (isAlone || isHunter(bot))
						addLine(bot, (random(3) == 0) ? Say::SAWNOBODY : Say::ALONE, -1, place);
					else
						tellSeen(bot);
					break;
				}
				case Say::ASK_WAY:
				{
					const std::vector<Note>& own = mind.mNotes[bot];
					const int goal = getRoomAt(mind.mGoalX, (float)getFloor(mind.mGoalDeck));
					const int before = (own.size() >= 2) ? own[own.size() - 2].mRoom : -1;
					if (before >= 0 && before != place && !(isHunter(bot) && before == mMeetingPlace) && random(2) == 0)
						addLine(bot, Say::CAMEFROM, -1, before);
					else if (goal != place && goal != mMeetingPlace)
						addLine(bot, Say::GOINGTO, -1, goal);
					else if (getJobRoom(-1) >= 0)
						addLine(bot, Say::MYJOB, -1, getJobRoom(-1));
					else
						addLine(bot, Say::DUNNO, -1, -1);
					break;
				}
				case Say::ASK_JOB:
				{
					int room = getJobRoom(-1);
					if (isHunter(bot))
						room = (random(5) == 0) ? -1 : getMap().mStations[random(NUM_STATIONS)].mRoom;
					addLine(bot, (room >= 0) ? Say::MYJOB : Say::NOJOB, -1, room);
					break;
				}
				case Say::ASK_TRUST:
				{
					int best = -1;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut)
							continue;
						if (best < 0 || mind.mSuspicion[k] < mind.mSuspicion[best])
							best = k;
					}
					if (best >= 0 && mind.mSuspicion[best] < 0.36f)
						addLine(bot, Say::ITRUST, best, -1);
					else
						addLine(bot, Say::NOIDEA, -1, -1);
					break;
				}
				case Say::ASK_ME:
				{
					const bool likes = isHunter(bot) ? (mind.mBonds[from] > -0.3f) : (mind.mSuspicion[from] < 0.34f);
					addLine(bot, likes ? Say::YESYOU : Say::NOTYOU, from, -1);
					break;
				}
				case Say::ASK_ROLE:
				case Say::ASK_ROLES:
					tellRole(bot);
					break;
				case Say::ASK_LAST:
				{
					const int who = mind.mAskedAbout;
					if (who < 0)
						break;
					const std::vector<Note>& notes = mind.mNotes[who];
					const bool knows = (!notes.empty() && notes.back().mTick + 45 * TICKS > mMeetingTick);
					// A spy who's just been with them won't say so
					if (knows && !(isHunter(bot) && notes.back().mRoom == mMeetingPlace))
						addLine(bot, Say::LASTSEEN, who, notes.back().mRoom);
					else
						addLine(bot, Say::NEVERSAW, who, -1);
					break;
				}
				case Say::ASK_SAWME:
				{
					const std::vector<Note>& notes = mind.mNotes[from];
					if (!notes.empty() && notes.back().mTick + 25 * TICKS > mMeetingTick)
						addLine(bot, Say::SAWME, from, notes.back().mRoom);
					else
						addLine(bot, Say::NOTSEENYOU, from, -1);
					break;
				}
				case Say::LASTCHANCE:
					bond(bot, from, -0.15f);
					if (random(3) == 0)
						tellWhere(bot, place);
					else if (!excuse(bot, from))
						addLine(bot, Say::DENY, -1, -1);
					break;
				case Say::ASK_YOU:
					bond(bot, from, -0.15f);
					if (bot == mRobotnik && random(2) == 0)
						addLine(bot, Say::HOHO, -1, -1);
					else if (random(4) == 0 && !hasBeenSaid(Say::ASK_YOU, bot))
						addLine(bot, Say::ASK_YOU, from, -1);				// "Are YOU?"
					else
						addLine(bot, (random(3) == 0) ? Say::TRUSTME : Say::DENY, -1, -1);
					break;
				case Say::ASK_THINK:
				case Say::ASK_PROOF:
				{
					const float needed = isHunter(bot) ? 0.38f : 0.45f;
					if (question == Say::ASK_PROOF && top >= 0 && (mind.mCertain[top] || (isHunter(bot) && random(8) == 0)) && !hasBeenSaid(Say::PROOF, bot) && random(2) == 0)
					{
						mind.mAccuses = top;
						addLine(bot, Say::PROOF, top, -1);
						break;
					}
					if (top >= 0 && mind.mSuspicion[top] > needed && accuse(bot, top))
					{
						mind.mAccuses = top;
						mind.mHeard[top] |= (1u << bot);
					}
					else if (question == Say::ASK_PROOF)
						addLine(bot, Say::NOPROOF, -1, -1);
					else if (top >= 0 && mind.mSuspicion[top] > needed)
					{
						mind.mAccuses = top;
						addLine(bot, (mind.mSuspicion[top] > 0.65f) ? Say::BET : Say::SUSPECT, top, -1);
					}
					else
						addLine(bot, Say::NOIDEA, -1, -1);
					break;
				}
				case Say::ASK_VOTE:
				case Say::ASK_SKIP:
					if (top >= 0 && (mind.mCertain[top] || mind.mSuspicion[top] > (isHunter(bot) ? 0.45f : 0.56f)))
					{
						mind.mWantsVote = true;
						addLine(bot, Say::VOTEFOR, top, -1);
					}
					else
						addLine(bot, (question == Say::ASK_SKIP || random(2) == 0) ? Say::SKIP : Say::NOIDEA, -1, -1);
					break;
				default:
					if (random(12) == 0)
						addLine(bot, Say::DUNNO, -1, -1);
					else if (mind.mClaim >= 0 && random(3) == 0)
						answer(bot, Say::ASK_WAY, from, top, place);		// They've told them already
					else
						tellWhere(bot, place);
					break;
			}
		}

		bool Game::hasBeenSaid(Say say, int from) const
		{
			for (const Line& line : mLines)
			{
				if (line.mSay == say && (from < 0 || line.mFrom == from))
					return true;
			}
			return false;
		}

		const Note* Game::findSomebody(int bot, int place, int& outWho) const
		{
			const Note* best = nullptr;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || (mPlayers[bot].mIsSpy && mPlayers[k].mIsSpy) || (mMinds[bot].mHeard[k] & (1u << bot)) != 0)
					continue;
				const Note* note = findNote(bot, k, place, 30 * TICKS);
				if (nullptr != note && (nullptr == best || note->mTick > best->mTick))
				{
					best = note;
					outWho = k;
				}
			}
			return best;
		}

		bool Game::talkToWawario(int bot)
		{
			int active = 0;
			for (const Player& player : mPlayers)
				active += player.mIsOut ? 0 : 1;
			if (!isWawarioAround() || mLines.size() < 3)
				return false;
			// They'd like to have a word with Wawario, too. Once somebody has started, the next ones can't help it, and he always has the last word
			const auto isToHim = [](const Line& line) { return line.mSay == Say::WAWARIO; };
			const int count = (int)std::count_if(mLines.begin(), mLines.end(), isToHim);
			const int own = (int)std::count_if(mLines.begin(), mLines.end(), [&](const Line& line) { return isToHim(line) && line.mFrom == bot; });
			const bool isArguing = isToHim(mLines.back()) || isToHim(mLines[mLines.size() - 2]);
			if (count < std::min(active, 9) && own < 2 && mLines.back().mFrom != bot && random(100) < (isArguing ? 72u : (count > 0) ? 14u : (getCornered() >= 0) ? 0u : 7u))
			{
				const int step = getWawarioStep();
				int which = 0;
				if (step > 0 && mArgument < 0)
				{
					// Something they haven't had yet in this round
					std::vector<int> fresh;
					for (int k = 0; k < NUM_ARGUMENTS; ++k)
					{
						if ((mArguments >> k & 1) == 0)
							fresh.push_back(k);
					}
					mArgument = fresh.empty() ? (int)random(NUM_ARGUMENTS) : fresh[random((uint32_t)fresh.size())];
				}
				const int next = getNextArgument();
				if (step > 0 && next >= 0 && random(100) < 62)
					which = next;
				else
				{
					for (int tries = 0; tries < 6; ++tries)
					{
						which = (step > 0) ? (FIRST_REACTION + (step - 1) * NUM_WAWARIO_REACTIONS + (int)random(NUM_WAWARIO_REACTIONS)) : (random(5) == 0) ? 1 : (int)random(NUM_WAWARIO_FIRST);
						if (std::none_of(mLines.begin(), mLines.end(), [&](const Line& line) { return isToHim(line) && line.mExtra == which; }))
							break;
					}
				}
				addLine(bot, Say::WAWARIO, -1, which);
				return true;
			}
			return false;
		}

		bool Game::suggest(int bot, int top)
		{
			Mind& mind = mMinds[bot];
			const Personality& personality = mind.mTraits;
			int claims = 0;
			int active = 0;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				active += mPlayers[k].mIsOut ? 0 : 1;
				claims += (!mPlayers[k].mIsOut && mMinds[k].mClaim >= 0) ? 1 : 0;
			}
			const bool isSpy = mPlayers[bot].mIsSpy;
			const bool isLate = (mPhaseTicks > getTalkingTicks() / 2);
			switch (random(21))
			{
				case 13:
				case 20:
				{
					// Who's hiding there?
					int quiet = -1;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k == bot || mPlayers[k].mIsOut || (isSpy && mPlayers[k].mIsSpy) || std::any_of(mLines.begin(), mLines.end(), [k](const Line& line) { return line.mFrom == k; }))
							continue;
						if (quiet < 0 || mind.mSuspicion[k] > mind.mSuspicion[quiet])
							quiet = k;
					}
					if (quiet < 0 || mPhaseTicks < 7 * TICKS || hasBeenSaid(Say::QUIET))
						return false;
					addLine(bot, Say::QUIET, quiet, -1);
					return true;
				}
				case 14:
				{
					if (hasBeenSaid(Say::MEETAT))
						return false;
					// The others think of a safe place. Spies don't
					int place = isSpy ? getMap().mVents[random(NUM_VENTS)].mRoom : (int)random(NUM_ROOMS);
					if (!isSpy && hasVent(place))
						place = getMap().mHall;
					mind.mMeetAt = place;
					addLine(bot, Say::MEETAT, -1, place);
					return true;
				}
				case 15:
				case 16:
					if (hasBeenSaid(Say::JOBSFIRST) || getWorkPercent() < (isSpy ? 20 : 45))
						return false;
					mind.mEager = 1;
					addLine(bot, Say::JOBSFIRST, -1, -1);
					return true;
				case 17:
				case 18:
					if (hasBeenSaid(Say::COVERS))
						return false;
					for (const Line& line : mLines)
					{
						// For somebody who might be one of them?
						if ((line.mSay != Say::VOUCH && line.mSay != Say::ITRUST && line.mSay != Say::DOUBT && line.mSay != Say::WASWITHME && line.mSay != Say::TOOFAR && line.mSay != Say::FINDER) || line.mWho < 0 || line.mWho == bot || line.mFrom == bot)
							continue;
						if (mPlayers[line.mFrom].mIsOut || mPlayers[line.mWho].mIsOut || mind.mSuspicion[line.mWho] < 0.45f || (isSpy && mPlayers[line.mFrom].mIsSpy))
							continue;
						addLine(bot, Say::COVERS, line.mFrom, -1);
						return true;
					}
					return false;
				case 19:
					if (top < 0 || !isLate || mind.mSuspicion[top] < 0.55f || hasBeenSaid(Say::LASTCHANCE))
						return false;
					addLine(bot, Say::LASTCHANCE, top, -1);
					return true;
				case 8:
				case 9:
					if (!isLate || hasBeenSaid(Say::ASK_VOTE))
						return false;
					addLine(bot, Say::ASK_VOTE, -1, -1);
					return true;
				case 10:
					if (hasBeenSaid(Say::ASK_PROOF) || !(hasBeenSaid(Say::SUSPECT) || hasBeenSaid(Say::BET)))
						return false;
					addLine(bot, Say::ASK_PROOF, -1, -1);
					return true;
				case 11:
					if (!isLate || hasBeenSaid(Say::ASK_SKIP) || (top >= 0 && mind.mSuspicion[top] > 0.5f))
						return false;
					addLine(bot, Say::ASK_SKIP, -1, -1);
					return true;
				case 12:
					if (!mSetup.mHasRoles || hasBeenSaid(Say::ASK_ROLES))
						return false;
					addLine(bot, Say::ASK_ROLES, -1, -1);
					return true;
				case 0:
					if (mMeetingPlace < 0 || hasBeenSaid(Say::ASK_PLACE))
						return false;
					addLine(bot, Say::ASK_PLACE, -1, mMeetingPlace);
					return true;
				case 1:
					if (claims * 2 > active || hasBeenSaid(Say::ASK_ALL))
						return false;
					addLine(bot, Say::ASK_ALL, -1, -1);
					return true;
				case 2:
					if (top < 0 || mind.mAccuses >= 0 || mind.mSuspicion[top] < (isSpy ? 0.45f : 0.72f) || randomFloat() > personality.mBold)
						return false;
					mind.mAccuses = top;
					addLine(bot, Say::BET, top, -1);
					return true;
				case 3:
				{
					const int other = chooseFriend(bot);
					if (other < 0 || mind.mSuspicion[other] > 0.38f || hasBeenSaid(Say::STAY, bot))
						return false;
					mind.mStyle = Style::FRIEND;
					mind.mHasNewStyle = true;
					addLine(bot, Say::STAY, other, -1);
					return true;
				}
				case 4:
					if (countActive(false) + countActive(true) < 5 || hasBeenSaid(Say::PAIRS))
						return false;
					addLine(bot, Say::PAIRS, -1, -1);
					return true;
				case 5:
					if (top < 0 || mind.mSuspicion[top] < 0.42f || hasBeenSaid(Say::WATCH, bot))
						return false;
					mind.mStyle = Style::WATCHER;
					mind.mHasNewStyle = true;
					addLine(bot, Say::WATCH, top, -1);
					return true;
				case 6:
					if (mLines.size() < 6 || hasBeenSaid(Say::CALM))
						return false;
					addLine(bot, Say::CALM, -1, -1);
					return true;
				default:
					if (hasBeenSaid(Say::JOKE) || randomFloat() > personality.mTalkative)
						return false;
					addLine(bot, Say::JOKE, -1, -1);
					return true;
			}
		}

		void Game::tellWhere(int bot, int place)
		{
			const Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			// Who was with them?
			int friendly = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut)
					continue;
				if (isHunter(bot) && place != player.getRoom())
				{
					// They cover for each other. Or somebody is said to have been there who doesn't know about it
					if ((mPlayers[k].mIsSpy && random(4) == 0) || random(60) == 0)
						friendly = k;
				}
				else if (mind.mSeen[k].mTogether > 5 * TICKS && hasRecentlySeen(bot, k, 8 * TICKS) && (friendly < 0 || mind.mSeen[k].mTogether > mind.mSeen[friendly].mTogether))
					friendly = k;
			}
			bool worked = false;
			bool alone = (friendly < 0);
			if (isHunter(bot))
			{
				worked = (random(3) == 0);
				alone = alone && (random(4) == 0);
			}
			else
			{
				const Note* own = findNote(bot, bot, place, 15 * TICKS);
				worked = (nullptr != own && own->mWorked);
				for (int k = 0; k < getNumPlayers(); ++k)
					alone = alone && (k == bot || !hasRecentlySeen(bot, k, 10 * TICKS));
			}
			if (friendly >= 0 && random(3) != 0)
				addLine(bot, Say::WITH, friendly, place);
			else if (worked && random(2) == 0)
				addLine(bot, Say::WORKING, -1, place);
			else if (alone && random(2) == 0)
				addLine(bot, Say::ALONE, -1, place);
			else
				addLine(bot, Say::WHERE, -1, place);
		}

		void Game::tellSeen(int bot)
		{
			const Mind& mind = mMinds[bot];
			int best = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || mind.mNotes[k].empty() || mind.mNotes[k].back().mTick + 25 * TICKS < mMeetingTick || (mind.mHeard[k] & (1u << bot)) != 0)
					continue;
				if (best < 0 || mind.mNotes[k].back().mTick > mind.mNotes[best].back().mTick)
					best = k;
			}
			if (best < 0)
			{
				const Note* own = (mMeetingPlace >= 0) ? findNote(bot, bot, mMeetingPlace, 40 * TICKS) : nullptr;
				if (nullptr != own && random(2) == 0)
					addLine(bot, Say::NOBODY, -1, mMeetingPlace);
				else
					addLine(bot, Say::SAWNOBODY, -1, -1);
				return;
			}
			mMinds[bot].mHeard[best] |= (1u << bot);
			const Note& note = mind.mNotes[best].back();
			if (note.mHeading >= 0 && note.mHeading != note.mRoom)
				addLine(bot, Say::HEADING, best, note.mHeading);
			else if (note.mTick + 4 * TICKS > mMeetingTick && random(2) == 0)
				addLine(bot, Say::JUSTBEFORE, best, note.mRoom);
			else
				addLine(bot, note.mWorked ? Say::SEENWORK : Say::SAW, best, note.mRoom);
		}

		bool Game::accuse(int bot, int who)
		{
			// With whatever they really have against that one
			const Mind& mind = mMinds[bot];
			if (mind.mSeenVent[who])
				addLine(bot, Say::VENTED, who, mind.mVentRoom[who]);
			else if (mind.mCertain[who])
				addLine(bot, Say::WITNESS, who, -1);
			else
			{
				const Note* note = (mMeetingPlace >= 0) ? findNote(bot, who, mMeetingPlace, 25 * TICKS) : nullptr;
				if (nullptr == note)
					return false;
				if (note->mHeading == mMeetingPlace)
					addLine(bot, Say::HEADING, who, mMeetingPlace);
				else if (note->mTick + 6 * TICKS > mMeetingTick && who != mCaller && random(2) == 0)
					addLine(bot, Say::NEAR, who, -1);
				else
					addLine(bot, Say::SAW, who, mMeetingPlace);
			}
			return true;
		}

		void Game::hear(int bot, const Line& original)
		{
			// In a showdown, everything counts more. Also what's wrong with it
			Line line = original;
			const bool hard = isHard(original.mSay);
			line.mSay = (original.mSay == Say::HARDALIBI) ? Say::WITH : (original.mSay == Say::HARDJOB) ? Say::MYJOB : (original.mSay == Say::HARDSAW) ? Say::WITNESS : (original.mSay == Say::HARDVENT) ? Say::VENTED : original.mSay;
			Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const Personality& personality = mMinds[bot].mTraits;
			const int from = line.mFrom;
			const int who = line.mWho;
			const float trust = 1.0f - mind.mSuspicion[from];
			const float faith = trust * (0.45f + personality.mGullible * 0.65f) * getCredibility(from) * (hard ? 1.4f : 1.0f);
			const uint32_t bit = (1u << from);
			// Remembers what's wrong with it, to say so
			const auto expose = [&](Say say, int about, int place)
			{
				mind.mLiar = from;
				mind.mLieSay = say;
				mind.mLieWho = about;
				mind.mLiePlace = place;
				mind.mTurn = std::min(mind.mTurn, 60);
			};

			if (line.mSay == Say::WAWARIO)
			{
				// Somebody agrees with HIM?! And whoever throws him out can't be that bad. But only once
				int count = 0;
				for (const Line& other : mLines)
					count += (other.mFrom == from && other.mSay == Say::WAWARIO && other.mExtra == line.mExtra) ? 1 : 0;
				if (count == 1 && (line.mExtra <= 1 || line.mExtra == WAWARIO_POINT))
					suspect(bot, from, (line.mExtra != 0) ? 0.07f : -0.03f);
				return;
			}
			if (isAskingAll(line.mSay))
			{
				// Not all of them at once, and only those who want to
				bool answers = (random(3) != 0);
				if (line.mSay == Say::ASK_LAST)
				{
					// Better those who know something
					const std::vector<Note>& notes = mind.mNotes[who];
					answers = (!notes.empty() && notes.back().mTick + 45 * TICKS > mMeetingTick) ? (random(5) != 0) : (random(6) == 0);
				}
				if (answers)
				{
					mind.mAskedAbout = who;
					mind.mAskedAll = line.mSay;
					mind.mTurn = std::min(mind.mTurn, 40 + (int)random(300));
				}
				return;
			}
			if (who == bot)
			{
				if (isQuestion(line.mSay))
				{
					mind.mAskedBy = from;
					mind.mAsked = line.mSay;
					mind.mAskedPlace = line.mPlace;
				}
				else if (line.mSay == Say::WITH)
				{
					// Well? Was that so?
					const bool isTrue = (mind.mSeen[from].mTogether > 4 * TICKS || hasRecentlySeen(bot, from, 9 * TICKS));
					if (isTrue || (player.mIsSpy && mPlayers[from].mIsSpy))
					{
						mind.mConfirms = from;
						suspect(bot, from, hard ? -0.35f : -0.10f);
					}
					else
					{
						suspect(bot, from, 0.42f);
						if (!isHunter(bot) || random(2) == 0)
							expose(Say::NOTWITHME, -1, -1);
					}
					mind.mTurn = std::min(mind.mTurn, 50);
				}
				else if (line.mSay == Say::SUSPECT || line.mSay == Say::WITNESS || line.mSay == Say::SAW || line.mSay == Say::HEADING || line.mSay == Say::LIAR || line.mSay == Say::NEAR ||
						 line.mSay == Say::VENTED || line.mSay == Say::TAMPER || line.mSay == Say::STALKS || line.mSay == Say::QUICK || line.mSay == Say::SELFREPORT || line.mSay == Say::AGREE || line.mSay == Say::CHANGED || line.mSay == Say::VOTEFOR || line.mSay == Say::LAZY || line.mSay == Say::ALWAYS ||
						 line.mSay == Say::BET || line.mSay == Say::WATCH || line.mSay == Say::PROOF || line.mSay == Say::QUIET || line.mSay == Say::ODD || line.mSay == Say::COVERS || line.mSay == Say::FRAMED || isExposing(line.mSay))
				{
					bond(bot, from, isMild(line.mSay) ? -0.15f : -0.45f);
					mind.mAccused = true;
					mind.mAccusedOf = line.mSay;
					mind.mAccusedFrom = from;
					mind.mTurn = std::min(mind.mTurn, 60);
					const bool isBig = (line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::PROOF);
					if (isBig)
						mind.mAccuser = from;
					if (!isHunter(bot))
						suspect(bot, from, isBig ? 0.55f : (line.mSay == Say::SAW || line.mSay == Say::HEADING || line.mSay == Say::QUICK || line.mSay == Say::BEFORE || line.mSay == Say::METHERE) ? 0.04f : 0.14f);		// I know that it wasn't me
				}
				else if (line.mSay == Say::HEAROUT)
				{
					bond(bot, from, 0.20f);
					mind.mAskedBy = from;
					mind.mAsked = Say::ASK;
				}
				else if (line.mSay == Say::SPARED)
				{
					// Were they really alone, and nothing happened?
					if (mind.mSeen[from].mTogether > 5 * TICKS)
						suspect(bot, from, -0.16f);
					else
						suspect(bot, from, 0.08f);
				}
				else if (line.mSay == Say::STAY)
				{
					// Why not? If it isn't somebody they'd rather keep away from
					bond(bot, from, 0.30f);
					if (mind.mSuspicion[from] < 0.5f)
					{
						mind.mFriend = from;
						mind.mStyle = (isHunter(bot) && random(2) == 0) ? mind.mStyle : Style::FRIEND;
						mind.mHasNewStyle = true;
						suspect(bot, from, -0.05f * personality.mGullible);
						mind.mThanks = from;
						mind.mTurn = std::min(mind.mTurn, 60);
					}
				}
				else if (line.mSay == Say::VOUCH || line.mSay == Say::BACK || line.mSay == Say::SEENWORK || line.mSay == Say::DOUBT || line.mSay == Say::WASWITHME || line.mSay == Say::ITRUST || line.mSay == Say::YESYOU || line.mSay == Say::SAWME || line.mSay == Say::TOOFAR || line.mSay == Say::FINDER || line.mSay == Say::CONVINCED)
				{
					suspect(bot, from, -0.08f);
					bond(bot, from, 0.40f);
					mind.mThanks = from;
				}
				else if (line.mSay == Say::NOTYOU)
					bond(bot, from, -0.30f);
				return;
			}
			if (isHunter(bot) && who >= 0 && mPlayers[who].mIsSpy)
				return;

			const bool isNew = (who < 0) || (mind.mHeard[who] & bit) == 0;

			// Bad liars give themselves away, and the innocent ones who talk nonsense look just the same. They hear what exactly was wrong
			const auto catchLie = [&](float weight, Say say = Say::NONE, int about = -1, int place = -1)
			{
				suspect(bot, from, hard ? (weight * 1.8f) : weight);
				if (!isHunter(bot) && say != Say::NONE)
					expose(say, about, place);
			};
			if (isClaim(line.mSay) && line.mSay != Say::PASSING && mMinds[from].mClaim >= 0 && mMinds[from].mClaim != line.mPlace)
				catchLie(0.24f, Say::BEFORE, -1, mMinds[from].mClaim);			// A moment ago, that was another room
			if ((line.mSay == Say::SAW || line.mSay == Say::HEADING || line.mSay == Say::WITNESS || line.mSay == Say::NEAR || line.mSay == Say::VENTED) && isNew && mind.mSeen[who].mTogether > 9 * TICKS && line.mPlace != player.getRoom())
				catchLie(0.12f, Say::WASWITHME, who);			// But that one was with me!
			if (isClaim(line.mSay) && line.mSay != Say::PASSING && mHabits[from].mAlibis[line.mPlace] >= 2 && mMinds[from].mClaim < 0 && nullptr == findNote(bot, from, line.mPlace, 20 * TICKS))
			{
				// That one again?
				suspect(bot, from, 0.05f * (float)std::min(mHabits[from].mAlibis[line.mPlace], 4));
				if (random(3) == 0)
					mind.mBored = from;
			}
			// What they've seen for themselves of the one it's about
			const bool knowsBetter = (who >= 0 && line.mPlace >= 0 && hasRecentlySeen(bot, who, 6 * TICKS) && nullptr == findNote(bot, who, line.mPlace, 20 * TICKS) && !areNeighbors(mind.mSeen[who].mRoom, line.mPlace));
			const bool wasThere = (line.mPlace >= 0 && nullptr != findNote(bot, bot, line.mPlace, 6 * TICKS));
			if (who >= 0 && !isHunter(bot) && !mind.mCertain[who] && mind.mSuspicion[who] < 0.27f && (line.mSay == Say::SUSPECT || line.mSay == Say::BET || line.mSay == Say::VOTEFOR || line.mSay == Say::AGREE) && random(4) == 0)
			{
				mind.mDoubts = who;
				mind.mTurn = std::min(mind.mTurn, 80);
			}
			if (line.mSay == Say::SUSPECT || line.mSay == Say::WITNESS || line.mSay == Say::VENTED || line.mSay == Say::NEAR || line.mSay == Say::BET || line.mSay == Say::PROOF)
			{
				uint32_t others = mMinds[from].mAccusedOnes & ~(1u << who);
				int count = 0;
				for (; others != 0; others &= others - 1)
					++count;
				if (count >= 2)
					suspect(bot, from, 0.08f * (float)(count - 1));		// One after another
			}
			if (mind.mWonders == from && !isQuestion(line.mSay))
			{
				// So what's the explanation?
				mind.mWonders = -1;
				if (line.mSay == Say::WORKING || line.mSay == Say::WITH || line.mSay == Say::MYJOB)
				{
					suspect(bot, from, -0.16f * personality.mGullible - 0.05f * trust);
					mind.mConvinced = from;
				}
				else
				{
					if (line.mSay != Say::PASSING)
						mind.mPuzzled = from;
					suspect(bot, from, (line.mSay == Say::PASSING) ? 0.03f : 0.14f);
				}
			}
			// A good reputation helps, and a bad one doesn't
			const float standing = (who >= 0) ? (0.72f + mind.mSuspicion[who] * 0.85f) : 1.0f;
			switch (line.mSay)
			{
				case Say::LAZY:
					if (mind.mSeenWork[who])
						suspect(bot, from, 0.05f);			// "I have!"
					else if (isNew)
						suspect(bot, who, 0.06f * faith);
					break;
				case Say::ALWAYS:
					if (mHabits[who].mAlibis[line.mPlace] >= 2)
						suspect(bot, who, 0.08f * faith);
					else
						catchLie(0.08f);
					break;
				case Say::TAMPER:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, 0.32f * faith * standing);
					break;
				case Say::WHERE:
				case Say::ALONE:
				case Say::WORKING:
				case Say::WITH:
				{
					const Note* seen = findNote(bot, from, line.mPlace, 20 * TICKS);
					if (line.mSay == Say::WORKING)
					{
						if (nullptr != seen && seen->mWorked)
							suspect(bot, from, -0.10f);
					}
					else if (line.mSay == Say::ALONE)
						suspect(bot, from, (wasThere && nullptr != seen) ? 0.08f : 0.03f);		// Nobody to confirm it
					else if (line.mSay == Say::WITH)
					{
						if (knowsBetter)
							catchLie(0.18f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);		// That one was somewhere else
						else
							suspect(bot, from, -0.05f * faith);
					}
					if (mind.mCertain[from] && !isHunter(bot) && mind.mLiar < 0 && line.mPlace != mMeetingPlace && mMeetingPlace >= 0)
					{
						// Nobody talks themselves out of it in front of someone who was there
						const int room = mind.mSeen[from].mRoom;
						if (mind.mSeen[from].mTick != 0 && room != line.mPlace)
							expose(Say::SAWYOU, -1, room);
						else
							expose(Say::LIAR, -1, -1);
					}
					// Does that fit with what they've seen?
					const Sighting& sighting = mind.mSeen[from];
					if (sighting.mTick != 0 && mMeetingTick - std::min(sighting.mTick, mMeetingTick) < 9 * TICKS)
					{
						if (nullptr != findNote(bot, from, line.mPlace, 20 * TICKS))
							suspect(bot, from, -0.10f);			// That's in the notes
						else if (!areNeighbors(sighting.mRoom, line.mPlace))
						{
							suspect(bot, from, 0.30f);
							if (!isHunter(bot) && mMeetingTick - std::min(sighting.mTick, mMeetingTick) < 5 * TICKS)
							{
								expose(Say::SAWYOU, -1, sighting.mRoom);
							}
						}
					}
					else if (line.mPlace == player.getRoom() && mMeetingPlace != line.mPlace)
						suspect(bot, from, 0.20f);					// I was there, and nobody else
					if (line.mPlace == mMeetingPlace && from != mCaller)
						suspect(bot, from, 0.10f);
					break;
				}
				case Say::PASSING:
				case Say::ADMIT:
					suspect(bot, from, (line.mSay == Say::ADMIT ? -0.05f : -0.03f) * personality.mGullible);		// At least they don't deny it
					break;
				case Say::NOBODY:
					if (wasThere)
						catchLie(0.14f, Say::METHERE, -1, line.mPlace);			// "And what about me?"
					break;
				case Say::SAWNOBODY:
					if (hasRecentlySeen(bot, from, 5 * TICKS) && mind.mSeen[from].mTogether > 4 * TICKS)
						catchLie(0.10f, Say::METHERE, -1, player.getRoom());			// They were together
					break;
				case Say::DUNNO:
					suspect(bot, from, 0.07f);
					break;
				case Say::FEELING:
					suspect(bot, from, 0.03f);
					break;
				case Say::SORRY:
					suspect(bot, from, (mMinds[from].mSorries == 0) ? (-0.12f * personality.mGullible) : 0.10f);
					break;
				case Say::SEENWORK:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, -0.14f * faith);
					break;
				case Say::NEAR:
					if (knowsBetter)
						catchLie(0.16f);
					else if (isNew)
						suspect(bot, who, 0.20f * faith);
					break;
				case Say::STALKS:
					if (isNew)
						suspect(bot, who, 0.07f * faith);
					break;
				case Say::QUICK:
					if (who != mCaller || mMeetingPlace < 0)
						catchLie(0.10f);			// That was somebody else
					else if (isNew)
						suspect(bot, who, 0.10f * faith);
					break;
				case Say::SELFREPORT:
					if (who != mCaller || mMeetingPlace < 0)
						catchLie(0.10f);
					else if (mind.mSeen[who].mTogether > 6 * TICKS)
						suspect(bot, from, 0.05f);			// Was with them all the time
					else if (isNew)
						suspect(bot, who, 0.13f * faith);
					break;
				case Say::NOTSELF:
					if (from == mCaller && mMeetingPlace >= 0)
						suspect(bot, from, (personality.mGullible > 0.5f) ? -0.07f : -0.02f);
					break;
				case Say::FINDER:
					if (who == mCaller && mMeetingPlace >= 0)
						suspect(bot, who, -0.06f * trust);
					break;
				case Say::AGREE:
					if (isNew)
						suspect(bot, who, 0.04f * faith);
					break;
				case Say::CHANGED:
					if (mMinds[who].mNumClaims >= 2)
						suspect(bot, who, 0.10f * trust);
					else
						catchLie(0.08f);
					break;
				case Say::VOTEFOR:
					suspect(bot, who, ((mind.mSuspicion[who] > 0.45f) ? 0.04f : 0.01f) * faith);
					break;
				case Say::HEADING:
					if (isNew && line.mPlace == mMeetingPlace)
						suspect(bot, who, 0.17f * faith);
					break;
				case Say::SAW:
					if (isNew && line.mPlace == mMeetingPlace)
						suspect(bot, who, 0.20f * faith);
					else if (isNew)
						suspect(bot, who, -0.05f * faith);
					break;
				case Say::SUSPECT:
					if (isNew)
					{
						const bool wasWithMe = (mind.mSeen[who].mTogether > 9 * TICKS);
						suspect(bot, who, wasWithMe ? 0.01f : 0.09f * faith);
						if (wasWithMe)
							suspect(bot, from, 0.10f);
					}
					break;
				case Say::VENTED:
					if (!hasVent(line.mPlace))
					{
						catchLie(0.45f, Say::NOVENT, -1, line.mPlace);			// There's none in that room!
						break;
					}
					// But they can be anywhere in no time with those, so it doesn't matter where else they've been seen
					// fall through
				case Say::WITNESS:
					if (isNew)
					{
						const bool wasWithMe = (mind.mSeen[who].mTogether > 9 * TICKS);
						// Does it fit? And if several have seen it, there's hardly any doubt left
						const Sighting& accuser = mind.mSeen[from];
						const Sighting& accused = mind.mSeen[who];
						const uint32_t recent = 10 * TICKS;
						float weight = 0.52f * standing;
						if (mMeetingPlace >= 0 && accused.mTick != 0 && accused.mTick + recent > mMeetingTick)
							weight *= areNeighbors(accused.mRoom, mMeetingPlace) ? 1.35f : 0.55f;
						if (mMeetingPlace >= 0 && accuser.mTick != 0 && accuser.mTick + recent > mMeetingTick && !areNeighbors(accuser.mRoom, mMeetingPlace))
							weight *= 0.6f;
						if (++mind.mWitnesses[who] >= 2)
							weight += 0.40f;
						suspect(bot, who, wasWithMe ? 0.08f : weight * faith);
						if (wasWithMe)
							suspect(bot, from, 0.35f);
					}
					break;
				case Say::BACK:
					// For the witness, and against the one they've accused
					if (isNew)
					{
						suspect(bot, who, -0.25f * faith);
						for (const Line& earlier : mLines)
						{
							if (earlier.mSay == Say::TAMPER && earlier.mFrom == who && earlier.mWho >= 0 && earlier.mWho != bot && !(player.mIsSpy && mPlayers[earlier.mWho].mIsSpy))
								suspect(bot, earlier.mWho, 0.32f * faith);
							if ((earlier.mSay != Say::WITNESS && earlier.mSay != Say::VENTED) || earlier.mFrom != who || earlier.mWho < 0 || earlier.mWho == bot || (player.mIsSpy && mPlayers[earlier.mWho].mIsSpy))
								continue;
							++mind.mWitnesses[earlier.mWho];
							suspect(bot, earlier.mWho, 0.75f * faith);
						}
					}
					break;
				case Say::LIAR:
				case Say::NOTWITHME:
				case Say::SAWYOU:
				case Say::NOVENT:
					suspect(bot, who, 0.10f * faith);
					break;
				case Say::BEFORE:
				case Say::METHERE:
					suspect(bot, who, 0.05f * faith);
					break;
				case Say::JUSTBEFORE:
				case Say::TRACKED:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, ((line.mPlace == mMeetingPlace) ? 0.24f : -0.05f) * faith);
					break;
				case Say::WASWITHME:
					if (isNew)
						suspect(bot, who, -0.13f * faith);
					break;
				case Say::ITRUST:
					if (isNew)
						suspect(bot, who, -0.05f * faith);
					break;
				case Say::MYJOB:
				{
					const Note* seen = findNote(bot, from, line.mPlace, 90 * TICKS);
					suspect(bot, from, (nullptr != seen && seen->mWorked) ? -0.08f : -0.01f);
					break;
				}
				case Say::NOJOB:
					suspect(bot, from, 0.03f);
					break;
				case Say::SAWME:
					if (knowsBetter)
						catchLie(0.16f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew && line.mPlace != mMeetingPlace)
						suspect(bot, who, -0.10f * faith);
					break;
				case Say::LASTSEEN:
					// Whoever's seen them right there must have been close
					if (line.mPlace == mMeetingPlace && from != mCaller)
						suspect(bot, from, 0.02f);
					break;
				case Say::MYROLE:
				{
					const Role role = (Role)line.mExtra;
					if (!isHunter(bot) && player.mRole == role)
					{
						catchLie(0.60f, Say::LIAR);			// "But that's ME!"
						break;
					}
					bool isTaken = false;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						// Two of them can't be right
						if (k == bot || k == from || mMinds[k].mRoleClaim != role || mPlayers[k].mIsOut || isHunter(bot))
							continue;
						isTaken = true;
						suspect(bot, k, 0.10f);
						suspect(bot, from, 0.18f);
					}
					if (!isTaken)
						suspect(bot, from, -0.05f * personality.mGullible);
					break;
				}
				case Say::HOHO:
					suspect(bot, from, 0.06f);				// ...wait
					break;
				case Say::VOUCH:
					if (isNew)
						suspect(bot, who, -0.13f * faith);
					break;
				case Say::SKIP:
				{
					// Is there really not enough to go on? Then that's sensible, especially for the careful ones
					float highest = 0.0f;
					for (int k = 0; k < getNumPlayers(); ++k)
					{
						if (k != bot && k != from && !mPlayers[k].mIsOut && !(player.mIsSpy && mPlayers[k].mIsSpy))
							highest = std::max(highest, mind.mSuspicion[k]);
					}
					if (highest < 0.58f)
						mind.mPatience = std::min(mind.mPatience + (1.35f - personality.mBold) * 0.14f * trust, 0.30f);
					else if (highest > 0.80f && !isHunter(bot))
						suspect(bot, from, 0.08f);				// "Skip? NOW?"
					break;
				}
				case Say::DENY:
					suspect(bot, from, -0.03f * personality.mGullible);
					break;
				case Say::ASK_PLACE:
				{
					int somebody = -1;
					if (nullptr != findSomebody(bot, line.mPlace, somebody))
					{
						mind.mPlaceAsked = line.mPlace;
						mind.mTurn = std::min(mind.mTurn, 40);
					}
					break;
				}
				case Say::ASK_ALL:
					if (mind.mClaim < 0)
						mind.mTurn = std::min(mind.mTurn, 60 + (int)random(240));
					break;
				case Say::TRUSTME:
				case Say::ROBOTNIK:
				case Say::JOKE:
				{
					// Fine once, and then it gets a bit suspicious
					int count = 0;
					for (const Line& earlier : mLines)
						count += (earlier.mSay == line.mSay && earlier.mFrom == from) ? 1 : 0;
					suspect(bot, from, (count <= 1) ? -0.04f * personality.mGullible : 0.05f);
					break;
				}
				case Say::BET:
					if (isNew)
						suspect(bot, who, 0.17f * faith);
					break;
				case Say::PROOF:
					// Those who have already said what they've seen are believed even more
					suspect(bot, who, (isNew ? 0.30f : 0.16f) * faith * standing);
					break;
				case Say::DOUBT:
					suspect(bot, who, -0.08f * faith);
					break;
				case Say::STAY:
					break;
				case Say::PAIRS:
					if (random(2) == 0 && trust > 0.4f)
					{
						mind.mStyle = Style::FRIEND;
						mind.mHasNewStyle = true;
					}
					break;
				case Say::WATCH:
					if (isNew)
						suspect(bot, who, 0.05f * faith);
					if (random(2) == 0 && mind.mSuspicion[who] > 0.35f)
					{
						mind.mStyle = Style::WATCHER;
						mind.mHasNewStyle = true;
					}
					break;
				case Say::MISLED:
					if (who != mMisleader)
						catchLie(0.10f);			// It wasn't their idea at all
					else if (isNew)
						suspect(bot, who, 0.05f * faith);
					break;
				case Say::DARK:
					if (wasRecent(mDarkTick))
						suspect(bot, from, -0.05f * personality.mGullible);
					else
						catchLie(0.12f);				// In broad daylight?
					break;
				case Say::REPAIR:
				{
					if (!wasRecent(mBrokenTick))
						catchLie(0.16f);				// Nothing was broken!
					else
						suspect(bot, from, (nullptr != findNote(bot, from, mBrokenRoom, 25 * TICKS)) ? -0.12f : -0.04f * personality.mGullible);
					break;
				}
				case Say::LOST:
				case Say::COINCIDENCE:
				case Say::FLED:
					suspect(bot, from, (personality.mGullible > 0.5f) ? -0.03f : 0.03f);
					if (mind.mSuspicion[from] > 0.3f && random(6) == 0)
						mind.mPuzzled = from;
					break;
				case Say::CHECKME:
					suspect(bot, from, -0.05f * personality.mGullible);
					if (random(3) == 0 && !isHunter(bot))
					{
						mind.mFriend = from;
						mind.mStyle = Style::FRIEND;
						mind.mHasNewStyle = true;
					}
					break;
				case Say::SPARED:
					suspect(bot, from, -0.03f * personality.mGullible);
					break;
				case Say::FRAMED:
					if ((mMinds[who].mAccusedOnes & bit) != 0)
					{
						suspect(bot, who, 0.07f * faith);
						suspect(bot, from, -0.04f * personality.mGullible);
					}
					else
						catchLie(0.08f);				// That one hasn't said anything like that
					break;
				case Say::TOOFAR:
					if (mMeetingPlace >= 0 && hasRecentlySeen(bot, who, 6 * TICKS) && areNeighbors(mind.mSeen[who].mRoom, mMeetingPlace))
						catchLie(0.12f, Say::NOTTHERE, who, mind.mSeen[who].mRoom);
					else if (isNew)
						suspect(bot, who, -0.12f * faith);
					break;
				case Say::CONVINCED:
					suspect(bot, who, -0.04f * faith);
					break;
				case Say::ODD:
					suspect(bot, who, 0.04f * faith);
					break;
				case Say::QUIET:
					if (std::any_of(mLines.begin(), mLines.end(), [who](const Line& earlier) { return earlier.mFrom == who; }))
						catchLie(0.06f);				// But they have
					else
						suspect(bot, who, 0.06f * faith);
					break;
				case Say::COVERS:
				{
					bool does = false;
					for (const Line& earlier : mLines)
						does = does || (earlier.mFrom == who && (earlier.mSay == Say::VOUCH || earlier.mSay == Say::ITRUST || earlier.mSay == Say::DOUBT || earlier.mSay == Say::WASWITHME || earlier.mSay == Say::TOOFAR || earlier.mSay == Say::FINDER || earlier.mSay == Say::BACK));
					if (does)
						suspect(bot, who, 0.08f * faith);
					else
						catchLie(0.06f);
					break;
				}
				case Say::HEAROUT:
					mind.mPatience = std::min(mind.mPatience + 0.04f * trust, 0.30f);
					break;
				case Say::MEETAT:
					if (trust > 0.5f && random(2) == 0)
						mind.mMeetAt = line.mPlace;
					break;
				case Say::JOBSFIRST:
					if (trust > 0.5f && !isHunter(bot) && random(2) == 0)
						mind.mEager = std::max(mind.mEager, 1);
					break;
				case Say::CALM:
					mind.mPatience = std::min(mind.mPatience + 0.05f * trust, 0.30f);
					break;
				default:
					break;
			}
			if (who >= 0 && !isQuestion(line.mSay) && line.mSay != Say::LIAR && line.mSay != Say::WITH && line.mSay != Say::GRATEFUL && line.mSay != Say::CHANGED && line.mSay != Say::VOTEFOR && line.mSay != Say::STAY && line.mSay != Say::DOUBT &&
				line.mSay != Say::QUIET && line.mSay != Say::ODD && line.mSay != Say::CONVINCED && line.mSay != Say::HEAROUT && line.mSay != Say::SPARED && line.mSay != Say::FRAMED && line.mSay != Say::COVERS && line.mSay != Say::FINDER &&
				!isExposing(line.mSay) && line.mSay != Say::YESYOU && line.mSay != Say::NOTYOU)
				mind.mHeard[who] |= bit;
		}

		int Game::chooseVote(int bot)
		{
			const Mind& mind = mMinds[bot];
			const Player& player = mPlayers[bot];
			const Personality& personality = mMinds[bot].mTraits;
			int best = -1;
			float bestScore = 0.0f;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (k == bot || mPlayers[k].mIsOut || player.mLover == k)
					continue;
				float score = mind.mSuspicion[k];
				if (isHunter(bot))
				{
					// With the majority, as long as it doesn't hit one of them
					if (isFriend(bot, k))
						continue;
					for (int i = 0; i < getNumPlayers(); ++i)
						score += (mVotes[i] == k) ? 0.15f : 0.0f;
				}
				if (best < 0 || score > bestScore)
				{
					best = k;
					bestScore = score;
				}
			}
			// The fewer are left, the less can they afford to wait
			const int spare = countActive(false) - countActive(true);
			float needed = 0.66f - personality.mBold * 0.12f;
			if (spare <= 2)
				needed -= 0.14f;
			if (isHunter(bot))
				needed = 0.48f;
			needed += mind.mPatience;
			if (best >= 0 && bestScore < needed && bestScore > 0.36f && !isHunter(bot))
			{
				// The bold ones gamble. Might be a spy, might be a friend
				if (randomFloat() < personality.mBold * 0.30f - mind.mPatience * 0.6f)
					return best;
			}
			return chooseOther(bot, (best >= 0 && bestScore >= needed) ? best : SKIP_VOTE, bestScore);
		}

		void Game::vote(int index, int who)
		{
			if (mPhase != Phase::VOTING || mPlayers[index].mIsOut || mVotes[index] != NO_VOTE || (who >= 0 && mPlayers[who].mIsOut))
				return;
			mVotes[index] = who;
			addEvent(Event::VOTED, index);
		}

		void Game::blameForMistake()
		{
			// Somebody innocent is gone. Whose idea was that? The first one who's said so, or else the first one who's said something bad about them
			int first = -1;
			int hint = -1;
			for (const Line& line : mLines)
			{
				if (line.mWho != mThrown || line.mFrom < 0 || line.mFrom == mThrown)
					continue;
				switch (line.mSay)
				{
					case Say::VOTEFOR: case Say::BET: case Say::SUSPECT: case Say::WITNESS: case Say::VENTED:
						first = (first < 0) ? line.mFrom : first;
						break;
					case Say::LIAR: case Say::TAMPER: case Say::NEAR: case Say::CHANGED: case Say::STALKS: case Say::QUICK: case Say::SELFREPORT: case Say::LAZY: case Say::ALWAYS: case Say::WATCH:
						hint = (hint < 0) ? line.mFrom : hint;
						break;
					default:
						break;
				}
			}
			mMisleader = (first >= 0) ? first : hint;
			if (mMisleader < 0)
				return;
			if (((mMinds[mMisleader].mAccusedOnes >> mThrown) & 1) == 0)
				++mHabits[mMisleader].mMistakes;			// The others get counted anyway
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				// Even the spies, or else it would be easy to tell who they are
				suspect(bot, mMisleader, 0.17f);
			}
		}

		void Game::countVotes()
		{
			const int WAWARIO = MAX_PLAYERS + 1;
			int counts[MAX_PLAYERS + 2] = { 0 };		// The last ones are for skipping, and for somebody who isn't even part of the crew
			const auto getSlot = [&](int vote)  { return (vote >= 0) ? vote : (vote == WAWARIO_VOTE) ? WAWARIO : MAX_PLAYERS; };
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mIsOut)
					continue;
				if (mVotes[k] == NO_VOTE)
					mVotes[k] = SKIP_VOTE;
				++counts[getSlot(mVotes[k])];
			}
			int best = MAX_PLAYERS;
			bool tie = false;
			const auto findBest = [&]()
			{
				best = MAX_PLAYERS;
				tie = false;
				for (int n = 0; n <= getNumPlayers(); ++n)
				{
					const int k = (n < getNumPlayers()) ? n : WAWARIO;
					if (counts[k] > counts[best])
					{
						best = k;
						tie = false;
					}
					else if (counts[k] == counts[best] && counts[k] > 0)
						tie = true;
				}
			};
			findBest();
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if (mPlayers[k].mRole != Role::SWAPPER || mPlayers[k].mIsHuman || mPlayers[k].mIsOut || mSwap[0] >= 0 || best >= MAX_PLAYERS || tie)
					continue;
				// They only do it if they're quite sure
				const Mind& mind = mMinds[k];
				int target = -1;
				for (int i = 0; i < getNumPlayers(); ++i)
				{
					if (i != k && i != best && !mPlayers[i].mIsOut && mind.mSuspicion[i] > ((target < 0) ? 0.70f : mind.mSuspicion[target]))
						target = i;
				}
				if (target >= 0 && (best == k || mind.mSuspicion[best] < 0.45f))
				{
					mSwap[0] = best;
					mSwap[1] = target;
				}
			}
			if (mSwap[0] >= 0 && counts[mSwap[0]] != counts[mSwap[1]])
			{
				std::swap(counts[mSwap[0]], counts[mSwap[1]]);
				addEvent(Event::SWAPPED);
				findBest();
			}
			for (int k = 0; k < getNumPlayers() && tie; ++k)
			{
				const int choice = getSlot(mVotes[k]);
				if (mPlayers[k].mModifier != Modifier::TIEBREAKER || mPlayers[k].mIsOut || counts[choice] != counts[best])
					continue;
				best = choice;
				tie = false;
			}
			mThrown = (best >= MAX_PLAYERS || tie) ? -1 : best;
			mIsWawarioThrown = (best == WAWARIO && !tie);
			if (mIsWawarioThrown)
				throwWawario();
			mIsTie = tie;
			mMisleader = -1;
			for (int k = 0; k < getNumPlayers(); ++k)
			{
				// The spies don't forget who has voted for them
				if (mVotes[k] >= 0)
					bond(mVotes[k], k, -0.35f);
				if (!mPlayers[k].mIsOut && !mMinds[k].mHasNewStyle && random(3) == 0)
					chooseStyle(k);					// Now for something else
			}
			setPhase(Phase::REVEAL);
			addEvent(Event::THROWN, mThrown);
			if (mThrown < 0)
				return;
			Player& thrown = mPlayers[mThrown];
			thrown.mIsOut = true;
			thrown.mOutTick = mTick;
			thrown.mWasThrown = isHunter(mThrown) || isNeutral(mThrown);		// The others may go on with their work as a Flicky
			if (thrown.mRole == Role::JESTER)
			{
				mEnding = Ending::JESTER;				// As soon as everybody has seen it
				mWinner = mThrown;
			}
			if (thrown.mLover >= 0 && !mPlayers[thrown.mLover].mIsOut)
			{
				Player& lover = mPlayers[thrown.mLover];
				lover.mIsOut = true;
				lover.mOutTick = mTick;
				lover.mWasThrown = isHunter(thrown.mLover) || isNeutral(thrown.mLover);
				addEvent(Event::HEARTBREAK, thrown.mLover);
			}

			for (int k = 0; k < getNumPlayers(); ++k)
			{
				if ((mMinds[k].mAccusedOnes >> mThrown) & 1)
					mHabits[k].mMistakes += isHunter(mThrown) ? 0 : 1;
				// Whoever has voted for a friend has some explaining to do, and whoever let a spy get away with it, too
				const float change = isHunter(mThrown) ? ((mVotes[k] == mThrown) ? -0.05f : 0.05f) : ((mVotes[k] == mThrown) ? 0.04f : -0.02f);
				for (int bot = 0; bot < getNumPlayers(); ++bot)
				{
					if (bot != k && !mPlayers[k].mIsOut && !mPlayers[bot].mIsSpy)
						suspect(bot, k, change);
				}
			}

			if (!isHunter(mThrown))
				blameForMistake();

			// Now everyone knows who was right
			for (int bot = 0; bot < getNumPlayers(); ++bot)
			{
				for (const Line& line : mLines)
				{
					if (line.mWho != mThrown || line.mFrom == bot || line.mFrom < 0)
						continue;
					const float weight = (line.mSay == Say::WITNESS || line.mSay == Say::VENTED) ? 0.55f : (line.mSay == Say::BET || line.mSay == Say::PROOF) ? 0.40f : (line.mSay == Say::DOUBT) ? -0.10f : (line.mSay == Say::SUSPECT || line.mSay == Say::LIAR || line.mSay == Say::NEAR || line.mSay == Say::TAMPER || line.mSay == Say::VOTEFOR) ? 0.10f : (line.mSay == Say::VOUCH) ? -0.16f : 0.0f;
					suspect(bot, line.mFrom, isHunter(mThrown) ? -weight : weight);
				}
				for (int k = 0; k < getNumPlayers(); ++k)
				{
					// It fades a bit from one meeting to the next
					if (!mMinds[bot].mCertain[k])
						mMinds[bot].mSuspicion[k] += (0.3f - mMinds[bot].mSuspicion[k]) * 0.2f;
				}
			}
		}


		// ----- The record -----

		std::string Record::toText() const
		{
			char text[160];
			snprintf(text, sizeof(text), "eggspionage 1\ntotal=%u %u %u %u %u\npaid=%u %u\nvisits=%u\n", (unsigned)mPlayed, (unsigned)mCrewWins, (unsigned)mSpyWins, (unsigned)mCaptures, (unsigned)mCorrectVotes, (unsigned)mPaidDate, (unsigned)mPaidWins, (unsigned)mVisits);
			return text;
		}

		void Record::fromText(const std::string& text)
		{
			*this = Record();
			unsigned values[7] = { 0 };
			if (sscanf(text.c_str(), "eggspionage 1 total=%u %u %u %u %u paid=%u %u", &values[0], &values[1], &values[2], &values[3], &values[4], &values[5], &values[6]) != 7)
				return;
			mPlayed = values[0];
			mCrewWins = values[1];
			mSpyWins = values[2];
			mCaptures = values[3];
			mCorrectVotes = values[4];
			mPaidDate = values[5];
			mPaidWins = values[6];
			const size_t position = text.find("visits=");		// Not in older ones
			mVisits = (position == std::string::npos) ? 0 : (uint32_t)strtoul(text.c_str() + position + 7, nullptr, 10);
		}

		uint32_t Record::onResult(uint32_t date, bool wasSpy, bool won, uint32_t captures, uint32_t correctVotes)
		{
			++mPlayed;
			mCaptures += captures;
			mCorrectVotes += correctVotes;
			if (!won)
				return 0;
			++(wasSpy ? mSpyWins : mCrewWins);
			if (mPaidDate != date)
			{
				mPaidDate = date;
				mPaidWins = 0;
			}
			if (mPaidWins >= 3)
				return 0;
			++mPaidWins;
			return wasSpy ? 80 : 60;
		}
	}
}

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_eggspionage.txt";
			Record gRecord;
			bool gLoaded = false;

			void saveRecord()
			{
				const std::string text = gRecord.toText();
				filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Eggspionage: could not save " << FILE_PATH);
				});
			}
		}

		void onVisit()
		{
			getRecord();
			++gRecord.mVisits;
			saveRecord();
		}

		const Record& getRecord()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					char buffer[256];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gRecord.fromText(std::string(buffer, size));
				}
			}
			return gRecord;
		}

		uint32_t onResult(bool wasSpy, bool won, uint32_t captures, uint32_t correctVotes, uint32_t extraRings)
		{
			getRecord();
			uint32_t rings = gRecord.onResult(quiz::getToday(), wasSpy, won, captures, correctVotes);
			if (rings > 0)
				rings += extraRings;
			saveRecord();
			if (rings > 0)
				ringbank::payBonus(rings);
			return rings;
		}
	}
}

#endif
