/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of Eggspionage, an idea by celi. Up to ten of them are on an airship and have work to do, but one or two are
*	spies in disguise. No 3DS code and no pictures in here, so whole rounds can be played by the host test.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>
#include <deque>
#include <string>
#include <vector>


namespace n3ds
{
	namespace spygame
	{
		static const int MAX_PLAYERS = 20;
		static const int SABOTAGE_PAUSE = 28 * 60;
		static const int TICKS = 60;				// In a second

		// Rooms on a few decks, all of the same size. How many of them there are, and how many next to each other, depends on the map. The big ones have
		// gaps in between, walls without a doorway, and rides that go somewhere else
		static const int MAX_ROOMS = 32;
		static const int ROOM_WIDTH = 416;
		static const int DECK_HEIGHT = 152;
		static const int FLOOR_Y = 135;				// In a room

		struct Platform { int mRoom, mX, mWidth, mY; bool mIsLedge; };		// In the room. Everyone can jump up through it. Ledges aren't in the pictures of the rooms yet
		struct Shaft { int mDeck, mSpringX, mTrapX; };		// From this deck up to the next, and back down through a trapdoor there
		enum class Work : uint8_t			// A little game for each station
		{
			PUMP = 0,		// A, as fast as possible
			FEED,			// To the one with the open beak
			STEER,			// Around the clouds, to the island
			PHONE,			// As soon as it rings, but not before
			REELS,			// Stop them one after another
			BULBS,			// Change the dark ones
			WATER,			// Hold A, and let go in time
			CUT,			// A when the knife is above the line
			BELLOWS,		// Left, right, left, right
			WIPE,			// The sponge over all the spots
			SORT,			// Each parcel into the chute with its color
			MIX,			// Until the water has the right color
			BOLTS,			// In the order they've been shown in
			OIL,			// A drop when the hole is at the top
			DIAL,			// Turn it to one number after another
			STIR,			// Round and round
			CARD,			// Through the reader, not too fast and not too slow
			WIRES,			// Each one to its color
			SHOOT,			// Balloons with badniks below
			CODE,			// From one to nine
			ANTENNA,		// Until the waves fit
			TUNE,			// Each note as soon as it's on the line
			WEIGH,			// Until both sides are level
			MARBLE,			// Tilt the board
			LOAD,			// Takes its time. And then the same again, at another terminal far away
			// Each of these is on one map only. And some of them don't want to get done at all
			BALANCE,		// Keep the airship level
			FISH,			// They get away. A lot
			DIG,			// Gently, or it breaks
			UPDATE,			// Hangs at 99 percent
			CRANE,			// Drops things
			JEWEL,			// Under which pot?
			PIPES,			// Turn them until the water gets through
			SCAN,			// It won't hold still
			MIRROR,			// Light from one to the next
			_NUM
		};
		struct Station { int mRoom, mX, mY; Work mWork; const char* mName; };		// In the ship, but the height is in the room
		struct Vent { int mRoom, mX, mNext; };
		static const int NUM_WORKS = (int)Work::_NUM;
		static const int TRAP_WIDTH = 32;
		enum class Ground : uint8_t
		{
			PLAIN = 0,
			SNOW,				// Whoever walks through it leaves tracks
			ICE					// It takes a while to stop
		};
		struct Room { const char* mName; const char* mIn; bool mHasArticle; Ground mGround; };		// "in the Vault", "on the Bridge"
		struct Lever { int mRoom, mX; };
		struct Wall { int mDeck, mColumn; };		// To the left of that column
		enum class RideKind : uint8_t
		{
			TUBE = 0,			// Made of glass, and very fast
			LIFT,				// Takes its time, and everybody can watch
			CANNON,				// Up, and never back
			ZIPLINE,
			SLIDE,				// Down, and never back
			DRAFT,				// A fan below, or a geyser
			BARS,				// Hand over hand below the airship
			PARACHUTE,			// Down, and never back
			_NUM
		};
		struct Point { int mX, mY; };				// In the whole place, where the feet are
		static const int MAX_RIDE_POINTS = 6;
		struct Ride
		{
			RideKind mKind;
			bool mBothWays;
			int mCount;
			Point mPath[MAX_RIDE_POINTS];			// The first and the last one are on the floor

			Point getPoint(int index) const;		// With the ground below the ends
			Point getEnd(bool back) const			{ return getPoint(back ? 0 : (mCount - 1)); }
			int getTicks() const;
			void getPosition(int ticks, bool back, float& outX, float& outY) const;
		};
		struct Hill { int mDeck, mX, mRise; };		// How high the ground is there (or how far the ceiling hangs down). It's smooth in between
		static const int LOAD_TICKS = 8 * 60;		// Of data. The others are done sooner
		static const int LOADING_TICKS = 34;		// Into the cannon
		static const int RIDE_REACH = 18;

		template<typename T> struct List
		{
			const T* mFirst;
			int mCount;
			const T* begin() const				{ return mFirst; }
			const T* end() const				{ return mFirst + mCount; }
			const T& operator[](int index) const { return mFirst[index]; }
		};

		struct Map
		{
			const char* mName;
			const char* mHint;					// What's different there
			int mDecks;							// 0 is the one at the top
			int mPerDeck;						// Rooms next to each other
			const Room* mRooms;
			List<Platform> mPlatforms;
			List<Shaft> mShafts;
			List<Station> mStations;			// Always the same games, in the order of the icons
			List<Vent> mVents;					// Three ways through, with three rooms each
			List<Lever> mLevers;				// If there are any, then it gets darker and darker inside until somebody pulls one
			List<Wall> mWalls;
			List<Ride> mRides;
			List<Hill> mHills;					// From left to right on each deck
			List<Hill> mRoofs;					// Only for the eyes
			List<Hill> mLifts;					// The shape of the whole place, all decks together: how much higher it is there. Only for the eyes, too
			uint32_t mInside;					// One bit for each room that has a wall in the back. The others are outside, or have a view
			int mHall;							// Where everyone starts and meets
			int mButtonX;
			int mRepairRoom[3];					// The lights, the engine, and the radio
			int mRepairX[3];
			int mVitalsRoom;					// A screen there shows who's all right
			int mVitalsX;
			float mGravity;						// 1 is what it's like on Earth
			int mBrightDecks;					// How many of them, from the top, have daylight
			// Words
			const char* mPlace;					// "ship"
			const char* mEngine;				// What the spies can overheat
			const char* mArrived;				// The endings
			const char* mBroken;
			const char* mExploded;

			int getWidth() const				{ return mPerDeck * ROOM_WIDTH; }
			int getHeight() const				{ return mDecks * DECK_HEIGHT; }
			int getNumRooms() const				{ return mDecks * mPerDeck; }
			bool hasRoom(int room) const		{ return room >= 0 && room < getNumRooms() && nullptr != mRooms[room].mName; }
			bool isSky(int room) const			{ return !hasRoom(room) && ((mInside >> room) & 1) == 0; }
			bool isWall(int deck, int column) const;		// Nobody gets through between that column and the one to its left
		};
		// Screens for the cameras in four of the rooms, and binoculars for everything. Ideas by heccfluffin
		struct Lookout
		{
			int mCamsRoom, mCamsX;				// In the whole place, like the others
			int mScopeRoom, mScopeX;
			int mCams[4];						// Those rooms have one below the ceiling
		};
		static const int NUM_CAMS = 4;
		static const int SCOPE_X = 150;			// How far one can see around the middle
		static const int SCOPE_Y = 84;
		static const int NUM_MAPS = 9;
		static const int FIRST_BIG_MAP = 4;
		static const int HUGE_MAP = 8;
		static const int NUM_STARTS = 6;
		static const int START_TICKS = 8 * TICKS;		// To choose where
		int getStart(int which);				// On some maps, everybody chooses one of three of these rooms to start in. -1: not on this one
		static const int OPEN_MAPS = 9;			// The ones after that aren't finished yet
		const Map& getMap(int index);
		const Map& getMap();					// Of the round that's being played
		void useMap(int index);
		const Lookout& getLookout();
		int getMapIndex();

		const char* getRoomName(int room);
		float getDistance(float x, int deck, float toX, int toDeck);		// On foot, with all the ways up and down
		inline int getFloor(int deck)				{ return deck * DECK_HEIGHT + FLOOR_Y; }
		int getRise(int deck, float x);				// Of the ground, 0 where it's flat
		int getDrop(int deck, float x);				// Of the ceiling
		int getLift(float x);						// How much higher the whole place is there. Nobody but those who draw it has to know
		int getMostLift();							// The lowest is always 0
		inline int getFloor(int deck, float x)		{ return getFloor(deck) - getRise(deck, x); }
		inline int getStationY(const Station& station)
		{
			const int deck = station.mRoom / getMap().mPerDeck;
			return (station.mY == FLOOR_Y) ? getFloor(deck, (float)station.mX) : (deck * DECK_HEIGHT + station.mY);
		}
		int getRoomAt(float x, float y);			// The nearest one, if there's a gap

		// Something special. Everybody knows their own one, and nobody else's
		enum class Role : uint8_t
		{
			NONE = 0,
			// The crew
			NOISEMAKER,			// If they're locked up, everybody hears where
			ENGINEER,			// Can use the vents for a moment, repairs twice as fast, and once from anywhere
			TRACKER,			// Puts a tracker on somebody
			SCIENTIST,			// Knows at once if somebody's locked up
			GUARDIAN,			// As a Flicky, protects somebody
			// These, and most of those further down, are like in Among Us and its mod Town of Us
			MEDIC,				// Protects somebody for the whole round, and learns something from a capsule
			SHERIFF,			// Arrests somebody. If they're innocent, the sheriff is locked up instead
			VETERAN,			// On alert, nobody should come too close
			SWAPPER,			// Swaps the votes of two of them
			DETECTIVE,			// Inspects a capsule, and then finds out if somebody did it
			HUNTSMAN,			// "Hunter": follows the tracks of somebody for a while. If they do anything a spy would, the hunter may arrest them
			VIGILANTE,			// Once, in a vote: says what somebody really is. If it's wrong, they're the one who has to go
			// On nobody's side
			JESTER,				// Wins if they get thrown out
			GLITCH,				// Wants to be the last one. Locks up everybody, hacks them, and looks like somebody else
			// The spies
			SHAPESHIFTER,		// Looks like somebody else for a while
			PHANTOM,			// Can't be seen for a moment, but can't strike either
			MORPHLING,			// Takes a sample of somebody, and looks like that one later on
			SWOOPER,			// Can't be seen for a very short moment, and may strike
			BOMBER,				// Leaves something behind that locks up everybody around it
			ESCAPIST,			// Marks a place, and is back there in an instant
			HYPNOTIST,			// Those who are hypnotized can't tell anymore who's who
			JANITOR,			// Makes capsules disappear
			VIPER,				// Their capsules melt after a while
			ILLUSIONER,			// Makes the others see somebody who isn't there. An idea by celi, see "N3DSSpyIllusions.cpp"
			_NUM
		};
		static const int NUM_CREW_ROLES = 12;
		static const int NUM_SPY_ROLES = 10;

		// On top of it, whatever somebody's role is. From Town of Us, too
		enum class Modifier : uint8_t
		{
			NONE = 0,
			BARRY,				// Can press the button from anywhere, once
			BAIT,				// Whoever locks them up reports it right away
			LOVER,				// Two of them. If one has to go, so has the other, and they win if they're still there at the end
			SHY,				// Hard to see if they stand still
			SIXTH_SENSE,		// Notices if somebody does something to them
			TIEBREAKER,			// Their vote decides a tie
			GIANT,				// Big and slow
			MINI,				// Small and fast
			_NUM
		};
		const char* getModifierName(Modifier modifier);
		bool isSpyRole(Role role);
		bool isNeutralRole(Role role);
		const char* getRoleName(Role role);

		enum class Sabotage : uint8_t { NONE = 0, LIGHTS, ENGINE, COMMS, DOORS, _NUM };		// Without the radio, there's no list of jobs, no map, and no special skills. The doors open by themselves
		int getRepairX(Sabotage sabotage);
		int getRepairRoom(Sabotage sabotage);

		// Everything that can be said, there's no other way to talk
		enum class Say : uint16_t
		{
			NONE = 0,
			FOUND,			// Place
			CALLED,			// Pressed the button
			WHERE,			// "I was in ..." (place)
			SAW,			// Who, and place
			HEADING,		// Who, and the place they went to
			SUSPECT,		// Who
			WITNESS,		// Who: "I SAW it!"
			VOUCH,			// Who
			ASK,			// Who
			LIAR,			// Who: "That's a lie!"
			BACK,			// Who has told the truth: "I saw it, too!"
			DENY,
			// An alibi. All of them can be checked by those who were around
			WITH,			// Who, and place
			ALONE,			// Place
			WORKING,		// Place
			PASSING,		// Place
			NOBODY,			// Place: "There was nobody"
			SAWNOBODY,
			// About somebody else
			NEAR,			// Who: "right next to the capsule!"
			VENTED,			// Who, and place
			SEENWORK,		// Who, and place
			STALKS,			// Who
			QUICK,			// Who has found it suspiciously fast
			AGREE,			// Who
			CHANGED,		// Who has told something else before
			VOTEFOR,		// Who
			// Questions, and answers
			ASK_WHO,		// Who: "Who was with you?"
			ASK_SEEN,		// Who: "Have you seen anyone?"
			ASK_WHY,		// Who: "How do you know?"
			ADMIT,
			FEELING,
			DUNNO,
			SORRY,			// "I mixed that up"
			GRATEFUL,		// Who
			TAMPER,			// Who, and place: "They broke something there!"
			ASK_DOING,		// Who, and place: "What did you do there?"
			LAZY,			// Who has never been seen working
			ALWAYS,			// Who, and the place they've told each time
			ASK_PLACE,		// Place: "Who was there?" Whoever has seen somebody tells it
			ASK_ALL,		// "Where was everybody?"
			TRUSTME,
			BET,			// Who: "If it isn't them, throw me out next!"
			DOUBT,			// Who: "I'm not so sure it's them"
			STAY,			// Who: "Let's stay together!" And they do, after the meeting
			PAIRS,			// "Nobody walks around alone!"
			WATCH,			// Who: "Keep an eye on them!"
			CALM,
			JOKE,
			SKIP,
			MISLED,			// Who has got somebody innocent thrown out
			// What exactly doesn't fit. "That's a lie!" is only for those who really know
			NOTWITHME,		// Who
			SAWYOU,			// Who, and the place where they really were
			WASWITHME,		// Who can't have done it
			NOTTHERE,		// Who, and the place where they really were
			BEFORE,			// Who, and the place they've told before
			METHERE,		// Who hasn't noticed them there (place)
			NOVENT,			// Who, and a place without one
			// More answers
			CAMEFROM,		// Place
			GOINGTO,		// Place
			MYJOB,			// Which one it was (extra: the station)
			NOJOB,
			JUSTBEFORE,		// Who, and place: "just before the alarm!"
			ITRUST,			// Who
			NOIDEA,
			YESYOU,			// Who: "Yes, I trust you"
			NOTYOU,			// Who
			MYROLE,			// Extra: which one
			NOROLE,
			TRACKED,		// Who, and place
			SCAN,			// "My scanner says that somebody's gone!"
			// More questions
			ASK_WAY,		// Who: "Where were you going?"
			ASK_JOB,		// Who: "What did you do?"
			ASK_TRUST,		// Who: "Whom do you trust?"
			ASK_THINK,		// Who: "Who do you think it is?"
			ASK_ME,			// Who: "Do you trust me?"
			ASK_ROLE,		// Who
			// To everybody
			ASK_VOTE,		// "Who are we voting for?"
			ASK_PROOF,
			ASK_SKIP,
			ASK_ROLES,
			NOPROOF,
			PROOF,			// Who: "I have proof!"
			ASK_LAST,		// Who: "Who saw them last?" That's about somebody who's been locked up
			LASTSEEN,		// Who, and place
			NEVERSAW,		// Who
			ASK_YOU,		// Who: "Are you the spy?"
			ASK_SAWME,		// Who: "Did you see me?"
			SAWME,			// Who, and place: "Yes, you were there"
			NOTSEENYOU,		// Who
			ROBOTNIK,		// "He's behind you!"
			HOHO,			// If somebody says that, it might be true
			// Excuses. Some of them can be checked, too
			DARK,			// "It was too dark!"
			REPAIR,			// "I was on my way to fix it!"
			LOST,
			FLED,			// "I ran away from somebody!"
			COINCIDENCE,
			CHECKME,		// "Come along and watch me work!"
			SPARED,			// Who: "If it was me, you'd be in a capsule by now!"
			FRAMED,			// Who: "They want to frame me!"
			// About others
			TOOFAR,			// Who was much too far away
			CONVINCED,		// Who: "That makes sense"
			ODD,			// Who: "That makes no sense"
			QUIET,			// Who hasn't said a word yet
			COVERS,			// Who protects somebody
			HEAROUT,		// Who: "Let them explain it first!"
			LASTCHANCE,		// Who: "The truth, now!"
			// Plans
			MEETAT,			// Place: "Everybody goes there!" And many of them do
			JOBSFIRST,
			// About whoever has reported the capsule
			SELFREPORT,		// Who
			NOTSELF,		// "Why would I report my own capsule?"
			FINDER,			// Who has only found it
			VITALS,			// "The vitals say that somebody's gone!"
			// The showdown: only if many of them accuse the same one
			ALLWRONG,		// "You've got it ALL WRONG!" And then:
			HARDALIBI,		// Who, and place
			HARDJOB,		// Place, and which one it was
			HARDSAW,		// Who. From one of those who accuse them
			HARDVENT,		// Who, and place
			// If somebody says that they're ALWAYS there
			HABITJOB,		// Place: "I've always got something to do there"
			HABITWAY,		// Place: "It's on the way to everything"
			HABITLIKE,		// Place
			HABITYOU,		// Who: "And how would YOU know that?"
			// Comebacks: an answer to an answer
			WHICHJOB,		// Who: "Which one, then?"
			NOBODYSAW,		// Who: "Nobody saw you do it!"
			TOOEASY,		// Who: "That's what a spy would say!"
			EXCUSES,		// Who
			PROVEIT,		// Who
			THENWHY,		// Who can't prove it: "Then why accuse me?!"
			NOVOTE,			// "No proof, no vote!"
			APOLOGIZE,		// Who
			STANDBY,		// Who: "I'm sticking with it!"
			SAYSYOU,		// Who
			SOWHAT,
			FAIRPOINT,		// Who
			TAKEBACK,		// Who: "I take it back"
			WHATEVER,		// Who: "Let's drop it"
			// If it's between two others
			LEAVEALONE,		// Who gets accused
			WHYPROTECT,		// Who: "Why do you protect them?"
			KNOWTHEM,		// Who's been asking that
			ENOUGH,			// "Stop fighting!"
			STAYOUT,
			// Evidence: more and more exact, so there's more that can be checked. Whoever lies has to make it up
			NICETRY,		// Who: "I know what I saw!"
			TURNAROUND,		// Who: "It was YOU!"
			DETAILSAW,		// Who, and place. Extra: how many seconds before the alarm
			DETAILVENT,		// Who, and place. The same
			CALLWITNESS,	// Somebody else, and place: "Ask them, they were there, too!"
			WITHALL,		// Place, and everybody who was there
			MIDJOB,			// Place, extra: the station. "I was in the middle of it when the alarm went off!"
			// Detectives, and those who only say so
			CULPRIT,		// Who: "I examined them, and it WAS them!"
			CLEARED,		// Who: "It wasn't them"
			REALDET,		// Who: "But I'M the detective!"
			NOCLUES,		// Who has examined something, but there wasn't any capsule
			CHECKAGAIN,		// Who: "Your magnifying glass is broken!"
			EXHIBIT,		// Who, and the place where they really were. Extra: the one they've told
			ASK_EVIDENCE,	// Who: "What's your proof?"
			// Mixed something up? That's not the end yet
			CORRECT,		// Place: "I meant that one!"
			EARLIER,		// Place, extra: the one they've told before. "First there, and then here!"
			HONEST,			// Who: "A spy would have a better story!"
			WHICHONE,		// Who: "So which one is it now?"
			// For somebody who's accused. If it was them after all, that isn't forgotten
			WRONGONE,		// Who: "You've got the wrong one!"
			ALLONONE,		// Who: "That's just what the spy wants!"
			VOTEME,			// Who: "If it's them, throw me out next!"
			OLDONE,			// Who's in the capsule: "That was already there last round!"
			// Somebody was right behind them, all the time
			CHASED,			// Who, and place: "They tried to get me!"
			SAMEWAY,		// Who: "I was just going the same way!"
			STICKWITH,		// Who: "I wanted to stay with you!"
			OTHERWAY,		// Who: "No, YOU were chasing ME!"
			DEFENDED,		// Who has defended a spy in an earlier meeting. Extra: that spy
			FOOLEDME,		// Who: "They fooled me, too!"
			// Somebody who WANTS to be thrown out?
			JESTERISH,		// Who: "Are you the Jester?"
			VOTEDARE,		// "Go on, vote for me!"
			JESTERTRAP,		// Who: "Don't, that's just what a Jester wants!"
			// Somebody was by the capsule, and that needs an explanation
			STOODBY,		// Who: "You stood right over it!"
			NOREPORT,		// Who: "Then why didn't you report it?"
			WALKEDOFF,		// Who: "You just walked away from it!"
			WHATDOING,		// Who: "What were you doing there?"
			ONLYYOU,		// Who: "Nobody else was there!"
			INROOM,			// Who: "You were in the room!"
			FRESH,			// Who: "It was still warm, and you were there!"
			// Two and two together
			FASTONE,		// Who: "That was quick, so it's somebody who was close!"
			LASTWITH,		// Who, extra: the one in the capsule. "You were the last one with them!"
			INTHEDARK,		// Who: "The lights go out, and you're right there!"
			NOHELP,			// Who: "Everybody helped with the repairs, except for you!"
			LEFTUS,			// Who: "You left us, and right after that..."
			ONLYLEFT,		// Who: "I know where all the others were!"
			WEREFINE,		// "They were fine when I left!"
			TOOLATE,		// "It was fixed before I got there!"
			ABOUTTO,		// "I was about to report it!"
			DIDNTSEE,		// "I didn't even see it!"
			FORHELP,		// "I was running for help!"
			YOUTOO,			// Who: "YOU were there, too!"
			THROUGHVENT,	// "They must have got away through the vent!"
			// Or was there no spy at all?
			BADSHERIFF,		// Who's in the capsule: "Maybe that was a Sheriff who got it wrong!"
			NOSHERIFF,		// "Nobody ever said they're the Sheriff!"
			// Between two others, to really start something. Extra: the other one
			ONEOFTWO,		// Who: "It's one of you two!"
			BOTHSPIES,		// Who: "You're both spies, and that's just an act!"
			REVENGE,		// Who: "You just want to get back at them!"
			STIRUP,			// "Ooh, this is getting good!"
			// The cameras, and the binoculars
			ONCAMS,			// Who, and place: "I saw you on the cameras!"
			CAMKILL,		// Who, and place: "I saw you do it, on the cameras!"
			WATCHING,		// Place: "I was at the cameras!"
			BLURRY,			// "That picture's awful! It could be anybody!"
			NOTATCAMS,		// Who: "You weren't even near the cameras!"
			ASK_CAMS,		// "Has anybody watched the cameras?"
			// Whatever fits better than anything else
			WASNTME,		// "That wasn't me! I wasn't even there!"
			ISAWIT,			// Who: "I know what I saw!"
			REGRET,			// "If you throw me out, you'll see that I was right!"
			GOODIDEA,		// Who: "Let's do that!"
			BADIDEA,		// Who: "No way!"
			GLADROLE,		// Who: "Good to know! We need you!"
			ROLEDOUBT,		// Who: "You? Really? I don't buy it!"
			THATSME,		// Who: "But that's MY role!"
			NOBODYTHERE,	// Place: "Nobody got locked up there!"
			BOLD,			// "I was just being bold!"
			MIXEDUP,		// Who: "Sorry, I mixed you up with somebody!"
			WASMORPH,		// Who: "I thought it was you, but it could have been a Morphling!"
			NOTREALME,		// "That wasn't me, that was a Morphling!"
			CONVENIENT,		// Who: "A Morphling? How convenient!"
			MAYBEMORPH,		// Who: "Could be! Never trust your eyes!"
			NOTSHUT,		// Who, and place: "The doors there weren't shut!"
			SHOWYOU,		// "Just wait, I'll show you next round!"
			TWICE,			// Who: "There were two of them!"
			ASK_TWICE,		// "Has anybody seen the same one twice?"
			LOCKEDIN,		// Place: "I was locked in there!"
			YES,			// Who has asked. Extra: what it means, that's another one of these
			NO,
			// As they talk in big lobbies
			HARDCLEAR,		// Who: "It can NEVER be them!"
			MARINATE,		// Who: "You only spared me so that I'd trust you!"
			THIRDSPY,		// Who: "You're helping the spies without knowing it!"
			FAKEWORK,		// Who: "You only pretended to work!"
			NERVOUS,		// Who: "Why so nervous?"
			DONTSKIP,		// "If we skip now, they win!"
			ARRESTED,		// Who's in the capsule: "I'm the Sheriff, and I arrested them!" Extra: the role
			CLAIM,			// Extra: the role. "Can anyone disprove this?"
			VENTJUMP,		// Who, and where they came out. Extra: where they were before. "First here, then there? You took the vent!"
			NOTINTHERE,		// Who, and the place they've told. Extra: somebody who was in there, too, or -1. "We didn't see you!"
			HARDROOM,		// The same, with all the evidence on the table
			SHORTCUT,		// "That wasn't a vent, I'm just fast!"
			MAYVENT,		// "I'm the ENGINEER, I'm allowed to do that!" Extra: the role
			CORNER,			// "I was there! You ran right past me!"
			JUSTMISSED,		// Who: "I came in when you'd left!"
			BARMOVED,		// "Look at the work, it moved when I did that!"
			JOBSDONE,		// Extra: how many. "Would a spy do that?"
			DUMBSPY,		// Who: "Nobody's that dumb!"
			LASTSPY,		// Who: "That's what the last one said, too!"
			WHYME,			// Who: "Why always me?"
			CONFESS,		// Who they drag along: "You got me! But they're a spy, too!"
			BIGBRAIN,		// "That's what they WANT us to think!"
			WAWARIO,		// Something for Wawario, who thinks he's part of the meeting. Extra: which one
			OPINION,		// About what he has just rapped. Extra: which one, the first ones are for the victims (see "N3DSWawaRaps.h")
			// Somebody can't have been in both places, so one of them was a Morphling
			TWOPLACES,		// Who, and place. Extra: the other place
			NOTBOTH,		// "I was here, and you saw me there!" Place, and extra: where they've been seen
			TOLDYOU,		// Who was innocent, and gone: "They TOLD us it was a Morphling!"
			// What a detective has found at a capsule
			CLUEAGE,		// Extra: how many seconds before the alarm
			CLUEWAY,		// Place: the tracks lead there
			CLUEVENT,		// "They left through the vent!"
			LOGGED,			// Place, extra: seconds. The machines remember who has really worked there, and that's as good as a witness
			NOLOG,			// Who: "There's NOTHING in the log!"
			ILLUSION,		// Who, and place: that wasn't them, it was nothing but an illusion
			_NUM
		};
		struct Line
		{
			Say mSay = Say::NONE;
			int8_t mFrom = -1;
			int8_t mWho = -1;
			int8_t mPlace = -1;
			int8_t mExtra = -1;			// A station or a role
			bool mIsDirect = false;		// Right to the one it's about, who has just asked: "I saw YOU!"
			uint8_t mVariant = 0;
			int8_t mTo = -1;			// Whom it answers
			static const uint32_t EVERYBODY = 0x80000000u;		// In addition to those
			uint32_t mCompany = 0;		// Several at once, one bit for each
			uint8_t mDepth = 0;			// And how long the two of them have been at it
			bool mIsAnswered = false;	// Against somebody who was cornered, and had an answer to it
			uint32_t mTick = 0;
		};
		static const int NUM_VARIANTS = 8;			// At most
		static const int NUM_WAWARIO_FIRST = 12;	// What one could tell him
		static const int NUM_ARGUMENTS = 13;		// Then they're arguing with him, about something different each time. It doesn't get any better
		static const int ARGUMENT_LENGTH = 5;
		static const int NUM_WAWARIO_REACTIONS = 8;	// And that's what it does to them: from confused to lost, in four steps
		static const int FIRST_REACTION = NUM_WAWARIO_FIRST + NUM_ARGUMENTS * ARGUMENT_LENGTH;
		static const int NUM_WAWARIO_TALKS = FIRST_REACTION + 4 * NUM_WAWARIO_REACTIONS;
		static const int WAWARIO_POINT = FIRST_REACTION + 2 * NUM_WAWARIO_REACTIONS + 5;		// Somebody thinks that he's right
		bool needsWho(Say say);
		bool needsPlace(Say say);
		bool hasExtra(Say say);
		bool isNice(Say say);			// To the one it's about
		bool isAboutLocked(Say say);	// Also makes sense for somebody who isn't here anymore
		bool isAskingAll(Say say);
		bool isHard(Say say);
		bool isQuestion(Say say);
		bool isAccusation(Say say);
		bool isComeback(Say say);
		bool isPressing(Say say);							// About somebody who was by the capsule
		bool isBetweenTwo(Say say);
		bool canBeYesOrNo(const Line& line);	// There's a short answer to that
		Say getMeaning(const Line& question, bool isYes);	// NONE for nothing else than that
		bool isClosing(Say say);					// An explanation, or the last word. Nobody waits for an answer to that
		std::vector<Say> getComebacks(const Line& line);	// What the one it's meant for could answer. After a while, only what ends it
		bool hasVent(int room);
		bool haveTunnel(int room, int other);			// Can one get from one to the other by vent?
		std::string getPlaceText(int room, bool withIn, bool isStart = false);		// "in the Vault" or "the Vault"
		std::string getText(const Line& line, const std::string* names);		// One for each player

		struct Personality
		{
			float mGullible;		// Believes what others say
			float mTalkative;
			float mBold;			// Votes early, and accuses
			float mEyes;			// Of all there is to see
			float mWork;			// Speed
		};
		static const int NUM_PERSONALITIES = MAX_PLAYERS;
		const Personality& getPersonality(int index);

		struct Input
		{
			int mMove = 0;
			bool mUp = false;
			bool mDown = false;
			bool mJump = false;			// Just pressed
			bool mJumpHeld = false;
			bool mUse = false;			// Just pressed, like the others from here on
			bool mCapture = false;
			bool mSpecial = false;		// What their role can do
			bool mOther = false;		// The other thing: a glitch's disguise, or a call from anywhere
			Sabotage mSabotage = Sabotage::NONE;
			int8_t mRoom = -1;			// For the doors
		};

		struct Job
		{
			int8_t mStation = 0;
			bool mDone = false;
			int8_t mNext = -1;			// From there, it has to be brought to that one
			int8_t mData = -1;			// What it is
			bool mIsLoaded = false;		// It's on its way

			std::string getName() const;
		};

		struct Player
		{
			uint8_t mCharacter = 0;		// Within the cast, that's also the personality
			bool mIsHuman = false;
			bool mIsSpy = false;
			bool mIsOut = false;		// Locked in a capsule, or thrown off the ship: goes on as a Flicky
			bool mWasThrown = false;
			int8_t mStarts[3] = { 0, 0, 0 };	// Rooms to choose from at the start
			int8_t mStart = 0;			// Which one of those
			bool mHasStart = true;		// It's decided
			int8_t mStartMove = 0;
			float mX = 0.0f;
			float mY = 0.0f;			// The feet
			float mSpeedX = 0.0f;
			float mSpeedY = 0.0f;
			bool mOnGround = true;
			bool mToRight = true;
			bool mRolling = false;		// Up by a spring, or jumping
			bool mSprung = false;
			int8_t mArrested = -1;			// As the Sheriff, since the last meeting
			int8_t mLockedRoom = -1;		// The last room somebody shut the doors on them in, and when
			uint32_t mLockedTick = 0;
			int8_t mInterrupted = -1;		// The station they were at when the last meeting began
			int8_t mRide = -1;			// On it
			bool mRidesBack = false;
			int mRideTicks = 0;			// Since they got on, or until they can get on the next one
			int8_t mVent = -1;			// Inside
			int mVentTicks = 0;
			int8_t mStation = -1;		// Busy there
			bool mRepairs = false;
			bool mTampers = false;		// Does the opposite of work there
			int mWorkTicks = 0;
			int mCooldown = 0;			// Until the next capture
			Role mRole = Role::NONE;
			int mSkillTicks = 0;		// Until it can be used again
			int mActiveTicks = 0;		// As long as somebody's disguised, invisible, or an engineer in a vent
			int8_t mLooksLike = -1;		// The one they've disguised as
			int8_t mTracks = -1;
			int mShieldTicks = 0;		// Protected by a Flicky
			int mCalls = 1;				// How often the button may still be pressed
			float mPrintX = -1000.0f;	// Of the last one in the snow
			Modifier mModifier = Modifier::NONE;
			int8_t mLover = -1;
			int mUses = 0;				// Of what their role can do
			int mOtherTicks = 0;		// Until the other thing can be used again
			int8_t mSample = -1;		// Whom a morphling can look like
			int8_t mMedic = -1;			// Who protects them
			int8_t mScene = -1;			// What a detective knows: who did it. They only find out by examining that one
			uint8_t mLies = 0;			// Told in meetings by those who've got something to hide, and how many of them somebody has seen through
			uint8_t mLiesCaught = 0;
			uint32_t mCaughtTick = 0;
			int8_t mLogRoom = -1;		// Where they've done some real work last
			uint32_t mLogTick = 0;
			bool mHasTrace = false;		// What there was to see at the capsule
			int8_t mTraceWay = -1;
			bool mTraceVent = false;
			uint32_t mTraceTick = 0;	// When it happened
			int8_t mFinding = 0;		// Of the last one they've examined: 1 innocent, 2 it was them
			int8_t mFindingWho = -1;
			int8_t mPrey = -1;			// Of a hunter
			int mPreyTicks = 0;
			bool mHasProof = false;		// Has seen them do it
			bool mHypnotized = false;
			int mHypnoTicks = 0;		// Can't tell who's who
			int mHackTicks = 0;			// Can't do anything but walk
			bool mMarked = false;
			float mMarkX = 0.0f;
			int8_t mMarkDeck = 0;
			bool mChecks = false;		// Looks at the vitals
			uint8_t mWatch = 0;			// Looks at the cameras (1), or through the binoculars (2)
			uint8_t mCam = 0;
			int mCamPause = 0;
			float mLookX = 0.0f;
			float mLookY = 0.0f;
			int mStillTicks = 0;
			int mBaitTicks = 0;			// Until they have to report it
			uint32_t mOutTick = 0;		// Since when they're gone
			int mStunTicks = 0;			// Wawario was here
			int mDazeTicks = 0;			// Somebody ran into them. Unlike then, they can be locked up
			int mDizzyTicks = 0;
			int mStinkTicks = 0;
			// Of an illusioner
			enum class Trick : uint8_t { CHASING = 0, GUARDING, FLEEING, _NUM };
			Trick mTrick = Trick::CHASING;		// What's next
			int8_t mSampleBefore = -1;
			int8_t mMarkStation = -1;
			int8_t mAlibiRoom = -1;		// Where they were "seen", and until when
			uint32_t mAlibiTick = 0;
			std::vector<Job> mJobs;
			// Hide and seek
			bool mSeeks = false;
			bool mSoughtFirst = false;	// From the start
			int8_t mBehind = -1;		// That thing
			uint8_t mDisguise = 0;		// Looks like one: its kind + 1
			uint8_t mLastKind = 0;
			int8_t mSearches = 0;		// A thing, or a player + hunt::PLAYER
			int mSearchTicks = 0;
			int mFinds = 0;
			int8_t mFoundBy = -1;

			int getRoom() const			{ return getRoomAt(mX, mY); }
			int getDeck() const			{ return getRoom() / getMap().mPerDeck; }
			int getJobsDone() const;
		};

		struct Illusion
		{
			using Kind = Player::Trick;
			Kind mKind = Kind::CHASING;
			int8_t mBy = -1;
			int8_t mAs = -1;			// Whom it looks like
			int8_t mTarget = -1;		// Whom it's after
			int8_t mVent = -1;			// Where it goes
			int8_t mStation = -1;		// Where it pretends to work
			Player mBody;
			int mTicks = 0;
			int mEnds = 0;				// Goes away after that, as soon as nobody sees it
			int mWaits = 0;				// Until nobody's looking
			int mPause = 0;
			bool mIsAway = false;		// From its station, for a moment
			float mSide = 0.0f;
			float mGoalX = 0.0f;
			int mGoalDeck = 0;
			float mLastX = 0.0f;
			int mStuck = 0;
			int mGone = 0;				// Only for the eyes: how it disappears
			bool mClimbs = false;		// ... into a vent, or into thin air

			inline bool isThere() const		{ return mWaits == 0 && mGone == 0; }
		};
		static const int DAZE_TICKS = 3 * TICKS / 2;
		const char* getTrickName(Illusion::Kind kind);

		struct Capsule
		{
			int mWho = 0;
			float mX = 0.0f;
			int mDeck = 0;
			uint32_t mTick = 0;
			int mBy = -1;
			bool mMelts = false;
			bool mIsOld = false;		// Nobody has found it before the last meeting
			int8_t mWay = -1;			// Where whoever did it went, for the detective
			bool mTookVent = false;
		};
		static const int LAUNCH_TICKS = 50;		// Wawario winds up
		static const int BONK_TICKS = 18;		// ... not as long for a normal punch
		static const int BURP_TICKS = 34;		// ... and takes a deep breath
		static const int MELT_TICKS = 8 * TICKS;		// The bigger the ship, the longer it takes until somebody comes by. But they can also get there right away

		struct Bomb { float mX = 0.0f; int mDeck = 0; int mTicks = 0; int mBy = -1; };
		static const int BOMB_TICKS = 6 * TICKS;
		static const int BOMB_REACH = 58;
		static const int BOMB_WARNING = 5 * TICKS / 2;		// From then on, everybody can see and hear it

		// Rarely, somebody comes who hasn't been invited. An idea by heccfluffin
		enum class Gag : uint8_t { BONK = 0, SQUASH, CARRY, STINK, DIZZY, HELP, SHOUT, LAUNCH, _NUM };
		struct Visitor
		{
			enum Stage : uint8_t { AWAY = 0, COMES, ACTS, LEAVES, STAYS };		// He only goes away when he's voted out
			Stage mStage = AWAY;
			Gag mGag = Gag::BONK;
			int mTarget = -1;
			int mTicks = 0;				// In this stage
			float mX = 0.0f;
			float mY = 0.0f;
			float mGoal = 0.0f;
			bool mToRight = false;
			int mDeck = 0;				// While he stays: where he walks around...
			int mRest = 0;				// ...and for how long he stands still now
			bool mWasHere = false;		// He didn't come from outside this time
			enum Mood : uint8_t { NORMAL = 0, ANGRY, GRATEFUL };
			Mood mMood = NORMAL;		// About what they've said about his rapping
		};

		enum class Phase : uint8_t { PLAYING = 0, ALARM, TALKING, VOTING, REVEAL, OVER };
		enum class Event : uint8_t { CAPTURE, SPRING, JUMP, JOB_DONE, VENT, ALARM, SABOTAGE, REPAIRED, TRICK, LINE, VOTE, VOTED, THROWN, OVER, BUSY, NOISE, SCAN, SKILL, SHIELD, SHIELDED, LEVER,
			RIDE, RIDE_ENDS, ARREST, ALERT, HEARTBREAK, DOORS, BOMB, BOOM, TELEPORT, HYPNOTIZED, HYSTERIA, CLEANED, HACKED, SENSE, EXAMINED, SWAPPED, VISIT, VISITED, VISITOR_LEAVES, LAUNCHED,
			SEEK, HIDES, OCCUPIED, DISGUISED, WHISTLE, SEARCHES, EMPTY, FOUND, LAST_ONE, CALLS, RAP, BOOED, VERDICT, RAP_ENDS, JOB_HALF, PREY, GUESSED, STARTED, BUMPED, BURST, TRICK_CHOSEN };
		struct EventInfo { Event mEvent; int mWho; };
		enum class Ending : uint8_t { NONE = 0, WORK_DONE, SPIES_OUT, FEW_LEFT, ENGINE, TRICKS, JESTER, GLITCH, LOVERS, ALL_FOUND, STILL_HIDDEN, _NUM };

		// Hide and seek, on the same maps (see "N3DSSpyHunt.cpp")
		namespace hunt
		{
			enum class Kind : uint8_t { CRATE = 0, BARREL, MONITOR, PLANT, LAMP, VASE, CHEST, STATUE };
			static const int NUM_KINDS = 8;
			static constexpr float COPY_REACH = 80.0f;		// To turn into something
			static const int HIDE_TICKS = 25 * TICKS;		// The seekers count
			static const int CALL_EVERY = 40 * TICKS;		// Everybody who hides makes a noise
			static const int CALL_TICKS = 5 * TICKS;		// For so long the map shows where that was
			static const int PLAYER = 100;					// For what's searched: these are players that look like a thing
			static constexpr float HEARING = 190.0f;
			static const int SECOND_CHANCE = 2;				// Whoever gets found still wins by finding that many of the others
		}
		struct Thing { int mRoom = 0; int mX = 0; uint8_t mKind = 0; };
		struct Call { float mX; int mDeck; uint32_t mTick; int mWho; };

		// One of his tracks. The song starts when he has got the microphone
		struct Rap
		{
			static const int GRAB_TICKS = 80;
			static const int VERDICT_TICKS = 9 * TICKS;		// Everybody says what they think of it, the flickies as well
			static const int END_TICKS = 160;		// And he says what he thinks of that
			int8_t mTrack = -1;
			int8_t mVictim = -1;
			int mTicks = 0;
			int mEnd = 0;
			uint32_t mBoos = 0;						// One bit for each player
			bool mBooed = false;					// ... off the stage, before it was over
			int mVerdictAt = 0;						// When the song is over
			bool mIsDecided = false;
			uint32_t mCheers = 0;					// The verdict, one bit for each player again
			uint32_t mJeers = 0;
		};

		// What the Flickies show each other. Nobody else can see them
		static const int NUM_EMOTES = 8;
		enum class Emote : int8_t { NONE = -1, LAUGH = 0, CRY, SHOCK, ANGRY, LOVE, POPCORN, SKULL, EYES };
		static const int EMOTE_TICKS = 150;

		struct Setup
		{
			bool mIsHunt = false;		// Spies are the seekers, then
			int mPlayers = 10;
			int mSpies = 2;
			int mJobs = 0;				// For each of them. 0: as many as it takes for that many players
			int mRole = 0;				// Of the first one: 0 random, 1 crew, 2 spy. With several humans: 0 anybody, 1 only CPUs, 2 one of the humans at least, 3 all of the humans, or as many of them as there are spies
			int mCharacter = 0;
			int mHumans = 1;			// The first ones
			int mOthers[MAX_PLAYERS] = { 0 };	// Characters of the humans, from the second one on
			bool mAllBots = false;
			bool mHasRoles = true;
			bool mWantsVisitor = false;	// He comes for sure, and soon
			bool mIsVisitDue = false;	// He comes for sure, but nobody knows when
			int mWantsGag = -1;			// And does this
			bool mWantsRap = false;		// In each meeting he's in
			int mFirstRap = 0;			// The first track he raps, and then the ones after it
			Role mWanted = Role::NONE;	// Of the first one, if there's only one human
			int mMap = 0;
			uint32_t mSeed = 1;
			bool mChoosesStart = false;	// Humans, too, if the map has several places to start from
		};

		// What humans do besides walking around. With several consoles, it has to happen in the same tick on all of them
		struct Command
		{
			enum Kind : uint8_t { NONE = 0, SAY, VOTE, READY, FINISH, CANCEL, LEAVE, THINK, SWAP, BOO, CHEER, EMOTE, GUESS, NUM_KINDS };	// LEAVE: a CPU takes over. THINK: is looking for the right words, so it isn't over yet. SWAP: the votes of these two (who, place). BOO, CHEER: what they think of the rapping, and enough of it if everybody boos. EMOTE: a face for the other Flickies (place). GUESS: what somebody (who) really is (place: a "Guess")
			uint8_t mKind = NONE;
			Say mSay = Say::NONE;
			int8_t mWho = -1;
			int8_t mPlace = -1;
		};

		// How heated a meeting is, for its music: 0 calm, 1 somebody's been accused, 2 it's getting serious. Only listens, so it doesn't change anything
		class Game;
		class Tension
		{
		public:
			void reset()						{ *this = Tension(); }
			int update(const Game& game);		// Once per tick
			static float getWeight(Say say);

		private:
			size_t mLines = 0;
			float mHeat = 0.0f;
			int mLevel = 0;
			int mHold = 0;
		};

		// Everybody writes down whom they see: where, when, and where that one went from there
		struct Note
		{
			uint32_t mTick = 0;			// The last time in there
			uint32_t mSince = 0;		// And the first one
			int8_t mRoom = -1;
			int8_t mHeading = -1;		// Out of sight, and on the way to there. -1 for not known
			bool mWorked = false;		// They were busy with a job
			bool mByCam = false;		// From far away
			bool mIsFake = false;		// It was an illusion. They don't know that
		};
		static const size_t MAX_NOTES = 8;		// About each one, the oldest ones get lost

		class Game
		{
		public:
			void start(const Setup& setup);
			void update(const Input* inputs);			// One for each player, only those of humans matter
			void apply(int player, const Command& command);		// Before the update
			uint32_t getChecksum() const;				// The same on all consoles, or something's wrong

			// Hide and seek
			inline bool isHunt() const					{ return mSetup.mIsHunt; }
			int getHuntTicks() const;
			int getHuntTicksLeft() const;
			inline int getHidingTicksLeft() const		{ return std::max(hunt::HIDE_TICKS - mPhaseTicks, 0); }
			int countHidden() const;
			int getHuntGoal() const;			// So many have to be found: half of them. That's a win for those who sought from the start
			int countFound() const;
			inline const std::vector<Thing>& getThings() const	{ return mThings; }
			inline const std::vector<Call>& getCalls() const	{ return mCalls; }		// Of the last few seconds
			int getThingAt(int player, float reach = 24.0f) const;
			int getSomebodyBehind(int thing) const;
			int getSearchTarget(int player) const;
			float getHeartbeat(int seeker, int& outWho) const;

			inline Phase getPhase() const				{ return mPhase; }
			bool wasFast() const						{ const Capsule* reported = getReported(); return nullptr != reported && !reported->mIsOld && reported->mTick + 15 * TICKS > mMeetingTick; }
			bool wasDark() const						{ return wasRecent(mDarkTick); }		// Shortly before the meeting
			bool wasBroken() const						{ return wasRecent(mBrokenTick); }
			inline int getPhaseTicks() const			{ return mPhaseTicks; }
			inline uint32_t getTick() const				{ return mTick; }
			inline int getNumPlayers() const			{ return (int)mPlayers.size(); }
			inline const Player& getPlayer(int index) const	 { return mPlayers[index]; }
			inline const std::vector<Capsule>& getCapsules() const	{ return mCapsules; }
			inline Sabotage getSabotage() const			{ return mSabotage; }
			inline int getSabotageTicks() const			{ return mSabotageTicks; }		// Left for the engine
			inline int getSabotagePause() const			{ return mSabotagePause; }
			float getLight(int deck) const;				// 0 for the middle of the night. Only changes on maps with levers
			struct Print { int16_t mX = 0; int8_t mDeck = 0; bool mToRight = false; uint32_t mTick = 0; };
			static const int PRINT_STEP = 22;
			static const int PRINT_TICKS = 24 * TICKS;	// Then the snow has covered them again
			inline const std::deque<Print>& getPrints() const	{ return mPrints; }
			int getRepairPercent() const;
			int getWorkPercent() const;
			inline const std::vector<Job>& getTricks() const	{ return mTricks; }		// The spies' secret jobs. If all of them are done, they win
			int getTricksDone() const;
			int getTrick(int player) const;				// The station of one that's right there, or -1
			bool canSee(int from, int to) const;
			bool areCamsOn() const;						// Somebody's watching, and the red lights blink. Nobody can tell who
			static int getCamAt(int room);				// Or -1
			int getCamSight(int of, int about) const	{ return mMinds[of].mOnCams[about]; }		// The room where they've seen that one do it from far away, or -1
			bool hasWatched(int player) const			{ return mMinds[player].mWatched != 0 && mMinds[player].mWatched + 40 * TICKS > mMeetingTick; }
		#ifdef N3DS_HOST_TEST
			Player& editPlayer(int index)				{ return mPlayers[index]; }
		#endif
			int getStartTicks() const	{ return mStartTicks; }
			int rateReply(int of, const Line& line, Say reply) const;		// How well it answers that, from 0 on. What can be proven, and what's got to do with it, comes first
			std::vector<Say> getReplies(int of, const Line& line) const;	// Those comebacks that make sense after what the two of them have said so far
			std::vector<Say> getConclusions(int of, int who) const;		// What fits together
			int getVictimOf() const;					// The one this meeting is about, or whoever's gone last. Or -1
			bool canSeePlace(int from, float x, int deck) const;
			float getVision(int player) const;

			// What there is to do for someone who's there
			enum class Action : uint8_t { NONE = 0, REPORT, REPAIR, WORK, VENT, BUTTON, LEAVE_VENT, LEVER, VITALS, CAMS, SCOPE };
			Action getAction(int player) const;
			// Roles
			struct Noise { float mX = 0.0f; int mDeck = 0; int mTicks = 0; int mWho = -1; };
			inline const Noise& getNoise() const		{ return mNoise; }
			int getLook(int viewer, int player) const;	// Whom they see there: somebody else, if that one's in disguise
			bool isInvisible(int player) const			{ return (mPlayers[player].mRole == Role::PHANTOM || mPlayers[player].mRole == Role::SWOOPER) && mPlayers[player].mActiveTicks > 0; }
			bool isHunter(int player) const				{ return mPlayers[player].mIsSpy || mPlayers[player].mRole == Role::GLITCH; }		// Locks up others
			bool isNeutral(int player) const			{ return isNeutralRole(mPlayers[player].mRole); }
			bool isAbsorbed(int player) const			{ return mPlayers[player].mStation >= 0 && !mPlayers[player].mIsOut && !isHunter(player); }		// Only sees their work
			bool isBlocked(int player) const;			// Can't use what their role can do: hacked, or no radio
			bool isShut(int deck, int column) const;	// The door to the left of that column
			bool wasLockedIn(int player) const		{ return mPlayers[player].mLockedRoom >= 0 && mPlayers[player].mLockedTick + 60 * TICKS > mMeetingTick; }
			bool wasShut(int room) const			{ return room >= 0 && mShutTick[room] != 0 && mShutTick[room] + 60 * TICKS > mMeetingTick; }
			int getDoorTicks(int room) const			{ return mDoorTicks[room]; }
			int getDoorPause() const					{ return mDoorPause; }
			inline const std::vector<Bomb>& getBombs() const  { return mBombs; }
			// Illusions, see "N3DSSpyIllusions.cpp"
			inline const std::vector<Illusion>& getIllusions() const  { return mIllusions; }
			bool canSeeIllusion(int viewer, const Illusion& illusion) const;
			bool hasIllusion(int player) const;
			int getIllusionInReach(int player) const;	// One that somebody would take for the real one, and do something to. Or -1
			int getFakeVictim(int player) const;		// The same, to lock them up
			int getTrickFace(int player) const;			// Who'd be seen running away, or -1
			int getTrickVictim(int player, int as) const;	// Who'd be chased, or -1
			int getFreshAlibi(int player) const			{ return (mPlayers[player].mAlibiRoom >= 0 && mPlayers[player].mAlibiTick + 30 * TICKS > mMeetingTick) ? mPlayers[player].mAlibiRoom : -1; }		// Where an illusion of them has been seen
			bool knowsFake(int of, int about, int& outRoom) const	{ outRoom = mMinds[of].mFakeRoom[about]; return ((mMinds[of].mKnowsFake >> about) & 1) != 0; }
			bool canUseOther(int player) const;
			inline const Visitor& getVisitor() const	{ return mVisitor; }
			inline bool hasVisited() const				{ return mHasVisited; }
			// Throwing him out works sometimes. And sometimes he jumps right back in, through a wall. The holes stay there for the rest of the round
			struct Hole { int mRoom, mX; };				// In the room
			static const int MAX_HOLES = 4;
			static const int HOLE_REACH = 48;			// To both sides
			inline bool isWawarioAround() const			{ return mHasVisited && !mIsWawarioGone; }
			// In the middle of a meeting he may grab the microphone. As long as he has it nobody else can say anything, and the clock stands still
			inline const Rap& getRap() const			{ return mRap; }
			inline bool isRapping() const				{ return mPhase == Phase::TALKING && mRap.mTrack >= 0 && mRap.mTicks < mRap.mEnd; }
			inline bool isJudging() const				{ return isRapping() && !mRap.mBooed && !mRap.mIsDecided && mRap.mTicks >= mRap.mVerdictAt; }
			inline bool hasRapped() const				{ return mRap.mTrack >= 0 && mRap.mTicks >= mRap.mEnd; }		// In this meeting
			int getWawarioStep() const;					// How far he's driven them already, from 0 to 4
			std::vector<int> getWawarioTalks() const;	// What one could tell him now
			inline bool isWawarioThrown() const			{ return mIsWawarioThrown; }		// In this vote
			inline bool hasWawarioReturned() const		{ return mIsWawarioThrown && !mIsWawarioGone; }
			inline const std::vector<Hole>& getHoles() const	{ return mHoles; }
			int findCapsule(int player) const;			// Which one is right there, or -1
			std::vector<Line> getOpenAccusations(int against) const;	// What they haven't had an answer to, the latest ones first
			uint32_t getAgainst() const					{ return mAgainst; }		// Those who accuse the one who's cornered
			int getCornered() const						{ return mCornered; }		// Whom nearly everybody accuses, or -1
			bool isShowdown() const						{ return mCornered >= 0 && hasBeenSaid(Say::ALLWRONG, mCornered); }
			bool canSwap(int player) const				{ return mPhase == Phase::VOTING && mPlayers[player].mRole == Role::SWAPPER && !mPlayers[player].mIsOut && mSwap[0] < 0; }
			int getSwap(int index) const				{ return mSwap[index]; }

			// What a vigilante says. It comes to light with the votes
			enum class Guess : uint8_t { NONE = 0, SPY, GLITCH, JESTER, NUM };
			bool canGuess(int player) const				{ return mPhase == Phase::VOTING && mPlayers[player].mRole == Role::VIGILANTE && !mPlayers[player].mIsOut && mPlayers[player].mUses > 0 && mGuessBy < 0; }
			int getGuesser() const						{ return mGuessBy; }
			int getGuessed() const						{ return mGuessWho; }
			Guess getGuess() const						{ return mGuess; }
			bool isGuessRight() const					{ return mIsGuessRight; }
			bool isGuess(int player, Guess guess) const;
			int getClue() const							{ return mClue; }			// Who did it, if a medic has reported a capsule that isn't old
			int getClueAge() const						{ return mClueAge; }
			bool canUseSkill(int player) const;
			int getSkillTarget(int player) const;		// For those who need somebody next to them, or -1
			// Somebody's been in two places at once
			struct Split
			{
				int mStrength = 0;			// 1: it's only their word against somebody's eyes. 2: there are two who have seen them
				int mPlaces[2] = { -1, -1 };	// The second one is where the other one was
				int mWitness[2] = { -1, -1 };
			};
			enum class Lie : int8_t { NONE = -1, RISKY = 0, FAIR = 1, GOOD = 2 };
			Lie rateLie(int of, const Line& line) const;		// How well that would hold up, from what the liar can know themself. NONE if it's no lie
			int getGoodAlibi(int of, int room) const;		// Somewhere they could say they've been instead, as close to it as possible. Or -1
			int countBelievedLies(int index) const		{ return std::max((int)mPlayers[index].mLies - (int)mPlayers[index].mLiesCaught, 0); }
			bool isCloseToIt(int room) const;								// To the capsule
			bool canHaveWalked(int from, int to, uint32_t ticks) const;		// Everybody moves around
			int getLogged(int index, int& seconds) const;		// Where they've been at work shortly before the alarm, as the machines can tell. Or -1
			Say getTrace(int index, int& place) const;			// What a detective can tell about the capsule: CLUEWAY, CLUEVENT, CLUEAGE or NONE
			Split findSplit(int who, int own = -1) const;		// Own: where they'd say they were, if they haven't yet
			Emote getEmote(int index, int& age) const;			// Or NONE. The age is in ticks
			inline bool hasRoles() const				{ return mSetup.mHasRoles; }
			inline bool isThrownOut(int player) const	{ return player >= 0 && mPlayers[player].mWasThrown; }
			inline int getRobotnik() const				{ return mRobotnik; }			// One of the spies is Robotnik himself. Not to be told before the end!
			int getVictim(int player) const;			// Of a spy; -1 for nobody in reach
			std::string getWorkName(int player, int station) const;		// What it means for them
			int getStation(int player) const;			// With something to do for them
			void finishWork(int player);				// A human has done it, or gave up
			void cancelWork(int player);

			// The meeting
			inline int getCaller() const				{ return mCaller; }
			inline bool isAboutCapsule() const			{ return mMeetingPlace >= 0; }		// Or did they press the button?
			inline int getMeetingPlace() const			{ return mMeetingPlace; }		// -1: somebody has pressed the button
			inline const std::vector<Line>& getLines() const  { return mLines; }
			bool canSay(int player) const;				// False if it's too soon after the last one
			bool say(int player, Say say, int who, int place);
			void setReady(int player);					// To vote
			void hesitate(int player);					// They're busy with a sentence
			inline int getThinking() const				{ return (mThinkTicks > 0) ? mThinking : -1; }
			const Line* getQuestion(int player) const;
			const Line* getRemark(int player) const;	// They've said something to them, and that's it. Nobody has to answer
			bool doesFit(int of, const Line& line, Say reply) const;	// Is it true, and does it make sense?
			int getClaim(int player) const		{ return mMinds[player].mClaim; }		// Where they say they were, -1 if they haven't yet
			int getContradiction(int from, int who) const;		// The room where they've been seen instead, -1 if it all fits
			bool isAnyoneLocked() const;
			int getChaser(int player) const;		// Who was after them, -1 for nobody
			int getDefended(int player) const			{ return mDefended[player]; }		// The spy they've defended before that one got thrown out, or -1
			int getChaseRoom(int player, int who) const	{ return mMinds[player].mChasedRoom[who]; }
			// Have they been in the room somebody else says they were in, and nobody saw that one? And who else was there, or -1
			bool canDeny(int from, int who, int& outOther) const;
			// Do the notes show somebody in two rooms with a vent between them, one right after the other? Nobody who walks is that fast, with outFast
			bool findVentTrip(int from, int who, int& outBefore, int& outAfter, bool& outFast) const;
			int countJobsDone(int player) const;
			int getJobsToTell(int player) const;		// Some of them make it up
			bool knowsTheSpy(int bot) const;			// Is there somebody they've seen doing it, and who's still there?
			const Capsule* getReported() const;		// The one this meeting is about
			bool hasSeenThere(int player, int who, int room) const	{ return nullptr != findNote(player, who, room, 20 * TICKS); }
			bool canCorrect(int player) const	{ return mMinds[player].mClaim >= 0; }
			std::vector<Line> getEvidence(int from, int who) const;		// Against somebody they've accused. Nobody can tell from it who's making it up
			int getSeconds(int from, int who, int place) const;			// Before the alarm. In steps of five
			uint32_t getCompany(int from, int place) const;	// Everybody who was in there with them. Those who aren't honest find some if there's nobody
			bool areOthersDone(int index) const;		// Has everybody had their say? Only matters if it's all CPUs
			const Line* getDispute(int player) const;		// Between two others: they might want to step in
			int getRide(int player, bool& outBack) const;	// The one that begins right there, or -1
			bool isDirect(int from, int who) const;		// Do they answer that one's question?	// What somebody has asked them, or said about them, as long as they haven't answered
			static const int SKIP_VOTE = -1;
			static const int NO_VOTE = -2;
			static const int WAWARIO_VOTE = -3;			// He's on the ballot, too, as soon as he's been here. It costs nobody anything
			void vote(int player, int who);
			inline int getVote(int player) const		{ return mVotes[player]; }
			inline int getThrown() const				{ return mThrown; }				// -1 for nobody
			int getVotingTicksLeft() const;
			int getTalkingTicksLeft() const;
			int getMisleader() const					{ return (mMisleader >= 0 && !mPlayers[mMisleader].mIsOut) ? mMisleader : -1; }		// Whose idea it was to throw out the last one, if that was a mistake
			bool isTie() const							{ return mIsTie; }

			inline Ending getEnding() const				{ return mEnding; }
			bool hasWon(int player) const;
			int getOddness(int who) const;					// How much of what they've said in this meeting only makes sense for the Jester
			inline bool hasCrewWon() const				{ return mEnding == Ending::WORK_DONE || mEnding == Ending::SPIES_OUT; }
			inline bool haveSpiesWon() const			{ return mEnding == Ending::FEW_LEFT || mEnding == Ending::ENGINE || mEnding == Ending::TRICKS; }

			bool takeEvent(EventInfo& outEvent);

			const std::vector<Note>& getNotes(int of, int about) const	{ return mMinds[of].mNotes[about]; }
			inline uint32_t getMeetingTick() const		{ return mMeetingTick; }

			float getPatience(int of) const				{ return mMinds[of].mPatience; }

			// Only for the test and for the end, where everything comes to light
			float getSuspicion(int of, int about) const	{ return mMinds[of].mSuspicion[about]; }
			float getTrust(int of, int in) const		{ return 1.0f - mMinds[of].mSuspicion[in]; }		// Everybody has their own opinion of everybody
			bool hasWitnessed(int of, int who) const	{ return mMinds[of].mCertain[who]; }
			inline int getNumCaptures(int player) const	{ return mMinds[player].mCaptures; }
			inline float getBond(int spy, int who) const  { return mMinds[spy].mBonds[who]; }
			Input getWay(int player, int station) const;	// What it takes to get there

		private:
			struct Sighting
			{
				uint32_t mTick = 0;				// 0 for never
				int8_t mRoom = -1;
				int mTogether = 0;				// For how long, it wears off slowly
			};
			enum class Plan : uint8_t { IDLE = 0, WORK, WANDER, REPAIR, REPORT, BUTTON, HUNT, FLEE, ESCORT, LURK, TRICK, LEVER, VITALS, WATCH };
			// Everybody has a way of playing, and may change it after a meeting
			enum class Style : uint8_t
			{
				PLAIN = 0,						// Does the work, or looks for somebody who's alone
				FRIEND,							// Always with somebody they like. A spy does that for the alibi, and to be trusted
				WATCHER,						// Keeps an eye on the one they like least. A spy who does that seems to be one of the good ones
				// Only spies
				LURKER,							// Waits in the vents until somebody comes by
				SABOTEUR,						// Turns off the lights and strikes where everybody has to go
				ACTOR,							// Finds their own capsules
				PATIENT,						// Does secret jobs, and strikes rarely
				_NUM
			};
			static const int NUM_CREW_STYLES = 3;
			enum class Tactic : uint8_t
			{
				NONE = 0,
				LOITERER,						// Finds a capsule, tells nobody, and gets seen next to it
				SHADOW,							// Always right behind somebody
				LIAR,							// One story after another
				ACCUSER,						// Blames everybody, without a reason
				DARER,							// "Vote for me, if you dare!"
				_NUM
			};
			// What everyone remembers from one meeting to the next, so the same trick doesn't work each time
			struct Habits
			{
				int mReports = 0;				// Has found a capsule
				int mAccusations = 0;			// Meetings in which they've accused somebody
				int mMistakes = 0;				// Those who had to go because of it, and were innocent
				int mSilences = 0;				// Meetings without a word
				int mAlibis[MAX_ROOMS] = { 0 };
			};
			float getCredibility(int player) const;
			void judgeTalking();
			struct Mind
			{
				Personality mTraits;			// Nobody's the same every day
				int mIdleTicks[MAX_PLAYERS] = { 0 };		// Seen without doing anything
				bool mSeenWork[MAX_PLAYERS] = { false };
				int mCompany[MAX_PLAYERS] = { 0 };			// Meetings in which they've been each other's alibi
				int mBored = -1;				// By whose alibi
				bool mSaidLazy = false;
				int mUneasy = 0;
				float mSuspicion[MAX_PLAYERS] = { 0 };
				bool mCertain[MAX_PLAYERS] = { false };
				Sighting mSeen[MAX_PLAYERS];
				std::vector<Note> mNotes[MAX_PLAYERS];
				bool mInSight[MAX_PLAYERS] = { false };
				Plan mPlan = Plan::IDLE;
				float mGoalX = 0.0f;
				int mGoalDeck = 0;
				int mGoalStation = 0;			// For work
				Style mStyle = Style::PLAIN;
				int mFriend = -1;
				float mBonds[MAX_PLAYERS] = { 0 };		// Of a spy: who's on their side, -1 to 1. Those stay for last, and the others don't
				int mLastTarget = -1;
				bool mLurks = false;
				bool mHasNewStyle = false;		// Because of what somebody has said
				int mDoubts = -1;				// Somebody they don't think it was
				int mPlaceAsked = -1;
				int mPlanTicks = 0;				// Until it's given up
				int mPause = 0;
				float mGap = 40.0f;				// How close they walk behind somebody
				int mLastStation = -1;
				int mHops = 0;					// The most ticks between two hops, everybody has their own way to walk
				int mJob = -1;
				int mTarget = -1;
				int mStuck = 0;
				float mLastX = 0.0f;
				// In a meeting
				int mTurn = 0;					// Until the next line
				int mSpoken = 0;
				int mAskedBy = -1;
				Say mAsked = Say::NONE;
				Say mAccusedOf = Say::NONE;
				int mConfirms = -1;				// Whose alibi they are
				int mThanks = -1;
				float mPatience = 0.0f;			// Would rather wait than throw out the wrong one
				int mNumClaims = 0;				// Different ones
				int mSorries = 0;
				float mJester[MAX_PLAYERS] = { 0.0f };		// How much they think that it's the Jester
				Tactic mTactic = Tactic::NONE;	// Only for the Jester: how to get thrown out
				int mLoiter = 0;				// Next to a capsule, until somebody sees it
				float mLoiterX = 0.0f;
				int mLoiterDeck = 0;
				int mLoitered = 0;				// How many there were already
				uint32_t mTailed = 0;			// Those they've been after already, a bit for each
				uint32_t mNextOdd = 0;			// The next time the Jester does something odd. Not all the time, or everybody would know
				bool mWantsVote = false;		// Has said whom to vote for
				bool mSeenVent[MAX_PLAYERS] = { false };
				int8_t mVentRoom[MAX_PLAYERS] = { 0 };
				int mTamperTicks[MAX_PLAYERS] = { 0 };		// For how long they've watched it
				int8_t mTamperRoom[MAX_PLAYERS] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };	// What they haven't talked about yet
				int mAskedPlace = -1;
				// What a spy has learned about the others: who's often on their own, and who's always close behind
				float mLoner[MAX_PLAYERS] = { 0 };
				float mTrails[MAX_PLAYERS] = { 0 };
				int mAim = 0;					// Not too hasty
				int8_t mBodyRoom = -1;			// Where they've left a capsule this round
				uint32_t mBodyTick = 0;
				int mHunger = 0;				// For how long they could have captured somebody
				int mCareful = 0;				// Somebody came by, so better not now
				bool mStrikes = false;			// Together with the other spy
				int mWonders = -1;				// Has asked them what they were doing
				bool mAccused = false;
				float mMorph = 0.0f;			// How much they think there's a Morphling around
				uint32_t mFooled = 0;			// By an illusion of those ones, a bit for each
				uint32_t mKnowsFake = 0;		// They've found out, since the last meeting
				uint32_t mToldFake = 0;
				int8_t mFakeRoom[MAX_PLAYERS] = { 0 };
				int mRealizes = -1;				// "Wait a moment, that can't have been them!"
				int mTakesBack = -1;			// Isn't so sure about them anymore
				bool mDenied = false;
				int mClaim = -1;				// The room they've said
				uint32_t mPastAccused = 0;		// The same for the meetings before
				uint32_t mAccusedOnes = 0;		// A bit for each one they have accused
				int mAccusedFrom = -1;
				int mAccuser = -1;				// Says they've SEEN it
				int mLiar = -1;					// Somebody who said something that can't be true
				Say mLieSay = Say::NONE;		// What's wrong with it
				int mLieWho = -1;
				int mLiePlace = -1;
				int mSupports = -1;			// Their evidence is right
				int mSupportsAgainst = -1;
				bool mHasComeback = false;		// To this one
				Line mComeback;
				Say mAskedAll = Say::NONE;		// Somebody has asked everyone
				int mAskedAbout = -1;
				Role mRoleClaim = Role::NONE;
				int mAsksProof = -1;			// Who has to show it
				int mToldFinding = -1;
				bool mToldTrace = false;
				int mChased[MAX_PLAYERS] = { 0 };			// For how long that one was right behind them
				int8_t mChasedRoom[MAX_PLAYERS] = { 0 };
				bool mSaidNoRole = false;
				uint32_t mWatched = 0;			// When they've looked at the cameras, or through the binoculars
				int8_t mOnCams[MAX_PLAYERS] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
				int mScopeGoal = -1;			// The room they're looking for
				bool mScanned = false;			// The scanner went off since the last meeting
				int mAccusedPlace = -1;
				int mMeetAt = -1;				// Goes there after the meeting
				int mEager = 0;					// Plans to work first, that often
				int mConvinced = -1;			// By whose explanation, or not
				int mPuzzled = -1;
				bool mSlipped = false;			// Robotnik can't help it
				int mWitnesses[MAX_PLAYERS] = { 0 };		// How many have seen it, as far as they've heard
				uint32_t mHeard[MAX_PLAYERS] = { 0 };		// About whom, a bit for each speaker
				int mAccuses = -1;
				int mVoteAt = 0;
				int mCaptures = 0;
			};

			uint32_t random(uint32_t range);
			float randomFloat()							{ return (float)random(1000) * 0.001f; }
			void setPhase(Phase phase);
			void addEvent(Event event, int who = -1);
			void placeEveryone();
			void offerStarts();
			void placeAtStart(int index);
			void updateStarts(const Input* inputs);

			void updatePlaying(const Input* inputs);
			void startHunt();
			void placeThings();
			bool isFree(int room, int x, int distance, float space = 1.0f) const;
			void updateHunt(const Input* inputs);
			void actInHunt(int index, const Input& input);
			void find(int who, int by);
			bool canSeeInHunt(int from, int to) const;
			bool isSeekerNear(int index, float distance) const;
			Input thinkAsHider(int bot);
			Input thinkAsSeeker(int bot);
			void move(int index, const Input& input);
			void act(int index, const Input& input);
			void useSkill(int index);
			void useOther(int index);
			void useSkillOfBot(int index);
			void disguise(int index, int as, int ticks);
			bool isFriend(int a, int b) const			{ return (mPlayers[a].mIsSpy && mPlayers[b].mIsSpy) || mPlayers[a].mLover == b; }
			const Player* findSeen(int viewer, int as, bool& outFake) const;		// Whoever seems to be that one, real or not
			bool isIllusionWatched(const Illusion& illusion) const;
			int getNearIllusion(int index, float reach) const;
			bool canTrick(int index) const;
			int getEscapeVent(int index, bool& outWatched) const;	// For somebody who isn't there, and wants to be seen
			void startIllusion(int index);
			void updateIllusions();
			bool updateIllusion(Illusion& illusion);		// False if it's over
			Input stepIllusion(Illusion& illusion, float x, int deck, bool stands, bool& outThere);
			void fakeVent(Illusion& illusion);
			void realize(int who, int as, int room);
			void burst(Illusion& illusion);
			bool touchIllusion(int index, int which);
			bool considerIllusion(int bot);
			void planTrick(int bot, int seenBy);
			bool meetsVeteran(int index, int target);	// Then it goes wrong
			void notice(int index, float change);		// Those who see it think about it
			void lockUp(int victim, int by, bool leavesCapsule);
			void updateBombs();
			void updateVisitor();
			void playGag();
			bool mayLaunch(int player) const;
			void dismissVisitor();
			void settleVisitor(float x, int deck);		// He stays there, for now
			void finishVitals(int bot);
			void giveRoles();
			bool showdown(int bot, int place);
			void judgeDefense(Line line);
			void updateEmotes();
			void updateTraces();
			Say chooseReply(int bot, const Line& line, const std::vector<Say>& replies);
			void examine(int index, const Capsule& capsule);
			void show(int index, Emote emote);
			void judgeSplit(int who, bool isPleading);
			bool playJester(int bot, int place);
			bool chooseRolePlan(int bot, bool hasEscorted);
			bool goAfter(int bot, int who, int seconds);
			int getOddness(const Line& line) const;
			bool isTakenForJester(int index) const;		// Somebody has said so in this meeting
			int findOdd(int bot) const;					// Whoever says one suspicious thing after another
			void findCornered();
			void updateSkills(int index);
			int findLook(int viewer, int as) const;		// Who's there and looks like that one, or -1
			bool isBusy(const Player& player) const		{ return player.mStation >= 0 || player.mRepairs || player.mChecks || player.mWatch != 0 || player.mSearchTicks > 0; }
			void capture(int spy, int victim);
			void enterVent(int spy, int vent);
			void leaveVent(int spy);
			void startSabotage(int spy, Sabotage sabotage, int room = -1);
			void callMeeting(int caller, int place);
			void checkEnding();
			int countActive(bool spies) const;

			void look(int bot);
			void takeNotes(int player);
			bool hasChangedStory(int who) const		{ return mMinds[who].mNumClaims >= 3 || (mMinds[who].mNumClaims == 2 && isCloseToIt(mMinds[who].mClaim)); }
			const Note* findNote(int of, int about, int room, uint32_t within) const;		// Before the meeting: they were there, or on the way
			void witness(int spy, int ventRoom = -1);
			int getCooldown() const;
			int chooseCrowd(int bot, int avoid) const;							// A room with others in it, as far as they know, or -1
			Sabotage chooseDistraction(int bot, int room, float& outAway) const;		// The one that has to be repaired as far away from there as possible
			void suspect(int bot, int who, float change);
			Input think(int bot);
			void choosePlan(int bot);
			bool lookAround(int bot);
			int chooseBreak();
			static bool isAnnoying(Work work);		// It fails again and again before it works
			int getNumJobs() const;
			int getHurry() const;
			int getWorkTicks(int index, int station);
			int chooseJob(int bot);
			void stroll(int bot, Input& way);
			bool joinsRepair(int spy) const;
			bool hasChance(int spy) const;
			void chooseSpyPlan(int bot);
			void blendIn(int bot, int room);
			Input walkTo(int bot, float x, int deck, bool& outThere, int height = FLOOR_Y) const;
			int randomRoom();
			void endRide(int player);
			void goToStation(int bot, int station);
			void chooseStyle(int bot);
			int chooseFriend(int bot);
			bool isSpared(int spy, int victim) const;		// They'd rather take somebody else
			void bond(int spy, int who, float change);

			void startTalking();
			void startRap();
			void updateRap();
			void updateOpinions();
			void updateTalking();
			int getReadingTicks(const Line& line) const;
			void await(const Line& line);				// If it's about a human, they get the time to say something
			bool hasHumans(bool onlyActive) const;
			bool hasBeenSaid(Say say, int from = -1) const;
			const Note* findSomebody(int bot, int place, int& outWho) const;		// Whom they've seen there
			bool suggest(int bot, int top);				// What to do, and other things that aren't about anybody's alibi
			void speak(int bot);
			void answer(int bot, Say question, int from, int top, int place);
			void tellRole(int bot);
			bool comeBack(int bot);
			int getSlip(int bot);			// Where they were, if they have to correct themselves
			void showEvidence(int bot, int from);
			bool excuse(int bot, int accuser);
			void updateWatch(int index, const Input& input);
			bool deduce(int bot, int who);				// Two and two together
			bool press(int bot, int who);				// They were by the capsule, and that's not enough of an answer
			bool stepIn(int bot);						// Two others are arguing. Why not make it worse?
			bool couldBeSheriff() const;				// Was it a Sheriff who locked themselves up? Nobody can say for sure
			int getRival(int who, int without) const;	// Who has accused them last, or -1
			bool wasRecent(uint32_t tick) const;
			bool isExposed(int liar, int by) const;		// Somebody has already said what's wrong with their story
			void giveReason(int bot, int who);
			void askSomething(int bot, int who);
			void hear(int bot, const Line& original);
			void tellWhere(int bot, int place);
			void tellSeen(int bot);
			bool accuse(int bot, int who);
			bool isWatched(int spy) const;
			int getDanger(int spy, int victim) const;		// How likely it is that somebody walks in, 0 or less for a good place
			void study(int spy);
			int getWitness(int spy, int victim, int& outCount) const;		// Those the spy knows of. There may be others
			int getPartner(int spy, int witness) const;		// The other spy, right next to that one
			void finishTrick(int spy);
			bool hasRecentlySeen(int of, int about, uint32_t within) const;
			int getTalkingTicks() const;
			int getVotingTicks() const;
			void blameForMistake();
			int chooseVote(int bot);
			void addLine(int from, Say say, int who, int place);
			uint8_t chooseVariant(const Line& line);
			void shrug(int bot, bool isAsked);
			void defend(int bot, int who);
			void countVotes();

		private:
			Setup mSetup;
			uint32_t mRandom = 1;
			uint32_t mTick = 0;
			Phase mPhase = Phase::PLAYING;
			int mPhaseTicks = 0;
			std::vector<Player> mPlayers;
			std::vector<Mind> mMinds;
			std::vector<Capsule> mCapsules;
			std::vector<Bomb> mBombs;
			std::vector<Illusion> mIllusions;
			struct HuntMind
			{
				int mGoal = -1;				// A thing, or a player + hunt::PLAYER
				int mRoom = -1;
				bool mCopies = false;
				bool mIsSettled = false;
				bool mFlees = false;
				float mSpot = 0.0f;
				int mStay = 0;
				int mPause = 0;
				int mPatience = 0;
				int mStuck = 0;
				int mLastSeen = -1;
				float mLastX = 0.0f;
				int mLastDeck = 0;
				std::vector<uint32_t> mSearched;
				std::vector<uint32_t> mVisited;
				uint32_t mFakes[MAX_PLAYERS] = { 0 };
			};
			std::vector<HuntMind> mHuntMinds;
			std::vector<Thing> mThings;
			std::vector<Call> mCalls;
			int mNextCall = 0;
			int mDoorTicks[MAX_ROOMS] = { 0 };
			uint32_t mShutTick[MAX_ROOMS] = { 0 };	// The last time they were
			Visitor mVisitor;
			int mVisitTicks = 0;					// Until he comes, 0 if he doesn't
			bool mHasVisited = false;
			bool mIsWawarioThrown = false;
			int mArgument = -1;							// In this meeting
			uint32_t mArguments = 0;					// They've had these ones already
			int getNextArgument() const;
			bool mIsWawarioGone = false;
			std::vector<Hole> mHoles;
			bool findHole(Hole& outHole);
			void throwWawario();
			bool talkToWawario(int bot);
			int chooseOther(int bot, int best, float certainty);
			int mDoorPause = 0;
			int mSwap[2] = { -1, -1 };
			int mGuessBy = -1;
			int mGuessWho = -1;
			Guess mGuess = Guess::NONE;
			bool mIsGuessRight = false;
			void chooseGuess();						// Those of the CPUs
			void resolveGuess();
			void expose(int index);					// Did something that only a spy does
			int mWinner = -1;						// If it's nobody's side
			int mClue = -1;
			int mClueAge = 0;
			int mCornered = -1;
			uint32_t mAgainst = 0;			// Who's against them, a bit for each
			int mNumTalks = 0;				// Which meeting it is
			int8_t mSplit[MAX_PLAYERS] = { 0 };		// How sure it is that somebody was in two places at once, in this meeting
			uint32_t mPleaded = 0;			// Those who say it was a Morphling, a bit for each
			int8_t mFooled = -1;			// Innocent, has said so, and got thrown out all the same
			struct Shown
			{
				Emote mEmote = Emote::NONE;
				uint32_t mTick = 0;
			};
			Shown mEmotes[MAX_PLAYERS];
			float mRelief = 0.0f;			// What they've achieved with their defense. There's a limit
			int mOvertime = 0;						// A showdown takes as long as it takes
			Rap mRap;
			int mRapAt = 0;							// After so many lines he does it, or 0 for not at all
			int mRapsDone = 0;
			uint32_t mFans = 0;						// He remembers who has cheered, and who hasn't
			uint32_t mBooers = 0;
			void remember();
			int mOpinions = 0;						// So many still have to say something about it
			int mOpinionPause = 0;
			std::vector<Job> mTricks;
			Habits mHabits[MAX_PLAYERS];
			int8_t mDefended[MAX_PLAYERS];
			std::vector<EventInfo> mEvents;
			Sabotage mSabotage = Sabotage::NONE;
			int mSabotageTicks = 0;
			int mSabotagePause = 0;
			int mRepair = 0;
			int mAwaited = -1;						// A human who's just been spoken to. The others go on talking, but the meeting isn't over because of a silence
			int mAwaitedTicks = 0;
			int mHoldTicks = 0;						// The CPUs wait for their answer, but not all day
			int mHoldBudget = 0;
			int mGraceTicks = 0;					// Somebody was still looking for words when the time was up
			int mAllVotedTicks = 0;
			int mMisleader = -1;
			bool mIsTie = false;
			int mTotalCaptures = 0;
			Noise mNoise;
			std::deque<Print> mPrints;
			uint32_t mDarkTick = 0;			// The last time it was too dark to see much
			uint32_t mBrokenTick = 0;		// ... and that something was sabotaged
			int mBrokenRoom = -1;
			int mLightTicks = 0;			// Until it's completely dark
			int mRobotnik = -1;
			int mThinking = -1;
			int mThinkTicks = 0;
			int mThinkBudget[MAX_PLAYERS] = { 0 };	// So nobody can think forever
			int mCaller = -1;
			int mMeetingPlace = -1;
			uint32_t mMeetingTick = 0;
			int mStartTicks = 0;			// As long as that, everybody chooses where to start
			uint32_t mWorkTick = 0;			// When everybody went back to work
			std::vector<Line> mLines;
			int mSilence = 0;
			int mNextLine = 0;
			int mVotes[MAX_PLAYERS] = { 0 };
			bool mReady[MAX_PLAYERS] = { false };
			int mThrown = -1;
			int mQuietVotes = 0;				// In a row, with nobody thrown out: they're getting impatient
			Ending mEnding = Ending::NONE;
		};

		// What's kept
		struct Record
		{
			uint32_t mPlayed = 0;
			uint32_t mCrewWins = 0;
			uint32_t mSpyWins = 0;
			uint32_t mCaptures = 0;
			uint32_t mCorrectVotes = 0;
			uint32_t mPaidDate = 0;			// The first three wins of a day bring rings
			uint32_t mPaidWins = 0;
			uint32_t mVisits = 0;			// How often Wawario came
			static const constexpr int32_t VISIT_DUE_AFTER = 8;		// Rounds without him, then he comes for sure
			static const constexpr int32_t VISIT_DUE_AGAIN = 10;	// The same, if that has already happened today
			int32_t mDry = 0;				// Rounds since then
			uint32_t mDueDate = 0;			// When he last came for sure
			uint32_t mOtherWins = 0;		// As neither of the crew nor a spy; older ones are among those of the crew
			uint32_t mXp = 0;				// For the levels, see "N3DSSpyHats.h"
			uint32_t mHat = 0;				// What's worn
			uint32_t mRaps = 0;				// Which of Wawario's tracks have been heard, one bit for each
			uint32_t mLastXp = 0;			// By the last round. Not saved
			bool mIsPaid = false;			// Whether the last round was one of those with rings. The same

			std::string toText() const;
			void fromText(const std::string& text);
			inline bool isVisitDue(uint32_t date) const	{ return mDry >= ((mDueDate == date) ? VISIT_DUE_AGAIN : VISIT_DUE_AFTER); }
			void onVisit(uint32_t date);
			struct Result
			{
				bool mWasSpy = false;
				bool mWasOther = false;		// Neither of the crew nor a spy
				bool mWon = false;
				uint32_t mCaptures = 0;
				uint32_t mCorrectVotes = 0;
				uint32_t mJobs = 0;
				uint32_t mLies = 0;			// That were believed
				bool mIsHunt = false;		// Hide and seek: brings XP and rings as well, but is no win as crew or spy
				uint32_t mHuntXp = 0;
			};
			uint32_t onResult(uint32_t date, const Result& result);		// Returns the rings for it
		};
	#if defined(PLATFORM_3DS)
		const Record& getRecord();
		bool isVisitDue();				// Whether Wawario comes for sure in the next round
		void onVisit();					// He's here! After that, he can also be sent to friends
		int getNextRap(uint32_t dice);	// One that hasn't been heard yet
		void onRap(int track);			// Heard until the end
		void setHat(int hat);
		uint32_t onResult(const Record::Result& result, uint32_t extraRings);
	#endif
	}
}
