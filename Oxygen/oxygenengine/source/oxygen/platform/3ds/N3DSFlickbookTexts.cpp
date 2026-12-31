/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: everything that's written on FLICKBOOK (see N3DSFlickbook.h). An idea by celi.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFlickbookTexts.h"

#include <algorithm>


namespace n3ds
{
	namespace flickbook
	{
		namespace
		{
			const char* const PLACES[] = { "Angel Island", "Hydrocity", "Marble Garden", "Carnival Night", "IceCap", "Launch Base", "Mushroom Hill", "Flying Battery", "Sandopolis", "Lava Reef",
										   "Hidden Palace", "Sky Sanctuary", "the Death Egg", "the Doomsday Zone", "Robotnikland", "Frostpine", "Chimewood", "my room", "the Ring Bank", "a special stage" };
			const char* const THINGS[] = { "a giant ring", "the Master Emerald", "a Chaos Emerald", "a bubble shield", "a 10-ring monitor", "an Egg Mobile", "a hammer", "a mustache comb", "a spring", "my left shoe", "an umbrella",
										   "a gramophone", "a snowboard", "a wrench", "a spiked ball", "a very small hat", "a map", "a rubber Flicky", "a star post", "a suspicious crate", "a postcard", "a jar of fireflies" };
			const char* const FOODS[] = { "chili dogs", "garlic", "ice cream", "mushroom soup", "grapes", "pancakes", "fried eggs", "spaghetti", "toast", "birthday cake", "mint candy", "coconuts", "hot chocolate", "popcorn", "cold pizza",
										  "carrot cake", "noodles", "motor oil" };
			const char* const FEELS[] = { "happy", "sleepy", "unstoppable", "suspicious", "hungry", "dizzy", "famous", "fabulous", "frozen", "confused", "fast", "lost", "proud", "grumpy", "fluffy", "sneaky", "lonely", "out of rings" };
			const char* const DOINGS[] = { "running", "gliding", "napping", "singing", "inventing things", "chasing badniks", "digging", "training", "dancing", "hiding", "collecting rings", "exploring caves", "snowboarding", "reading",
										   "looking for emeralds", "doing nothing", "rapping", "flying" };
			const char* const MANYS[] = { "3", "7", "12", "50", "99", "100", "999", "a million" };

			#define COUNT(list) ((int)(sizeof(list) / sizeof((list)[0])))

			//	name, handle, about them, favorite food, place, thing, doing, how much they write
			const Account ACCOUNTS[NUM_WHO] =
			{
				{ "Player",		 "you",				 "That's you!",										0, 0, 0, 0, 0 },
				{ "Sonic",		 "way_past_cool",	 "Can't stop. Won't stop. Typed this at 700 mph.",	0, 0, 0, 0, 10 },
				{ "Tails",		 "two_tails",		 "Pilot, mechanic, best friend. In that order!",	10, 5, 13, 4, 10 },
				{ "Knuckles",	 "guardian",		 "Do NOT ask me where the emerald is.",				4, 10, 1, 1, 9 },
				{ "Amy",		 "hammer_time",		 "Love, sunshine and one very big hammer.",			9, 6, 6, 8, 9 },
				{ "Mighty",		 "mighty",			 "Strong shell, soft heart.",						16, 2, 14, 7, 5 },
				{ "Ray",		 "flying_ray",		 "Small squirrel. B-big plans!",					11, 0, 10, 17, 5 },
				{ "Cream",		 "cream_n_cheese",	 "Please be kind to each other. Chao chao!",		15, 6, 20, 3, 6 },
				{ "Rouge",		 "jewel_thief",		 "Finders, keepers. Mostly keepers.",				2, 10, 2, 17, 7 },
				{ "Metal Sonic", "unit_01",			 "THE REAL ONE.",									17, 12, 3, 5, 6 },
				{ "Mecha Sonic", "unit_02",			 "ALSO THE REAL ONE.",								17, 11, 18, 7, 5 },
				{ "Fang",		 "not_a_thief",		 "Honest businessman. No refunds. No questions.",	14, 3, 19, 9, 6 },
				{ "Robotnik",	 "genius_iq300",	 "Founder of everything. Everything of value, anyway.", 6, 12, 7, 4, 10 },
				{ "Shadow",		 "ultimate",		 "I don't have time for this.",						12, 13, 2, 15, 6 },
				{ "Silver",		 "from_the_future",	 "I've already read your next post.",				3, 11, 11, 17, 5 },
				{ "Blaze",		 "sol_guardian",	 "Calm. Most of the time.",							2, 9, 2, 7, 5 },
				{ "Espio",		 "you_saw_nothing",	 "...",												16, 6, 16, 9, 5 },
				{ "Vector",		 "chaotix_ceo",		 "We take ANY case! Payment first.",				5, 3, 11, 16, 7 },
				{ "Norbert",	 "totally_sonic",	 "I am Sonic. Please don't check.",					8, 17, 15, 10, 6 },
				{ "Wawario",	 "WA",				 "WA!",												1, 14, 7, 8, 6 },
				{ "Claude",		 "little_spark",	 "Lives in between the lines. Likes quiet places.",	12, 9, 21, 11, 2 },
			};

			#define P(intent)  (uint8_t)Intent::intent
			#define T(tone)    (uint8_t)Tone::tone

			const char* const POST_GROUPS[] = { "NEWS", "MOOD", "FOOD", "PEOPLE", "ASK", "DARES" };
			const Template POSTS[] =
			{
				{ 0, P(BRAG),		"Just got {many} rings in {place}!" },
				{ 0, P(BRAG),		"I beat {who} at {doing}. Again." },
				{ 0, P(TRAVEL),		"Hello from {place}! I'm {feel}." },
				{ 0, P(TRAVEL),		"{doing} in {place} is the best." },
				{ 0, P(BRAG),		"Look what I found in {place}: {thing}!" },
				{ 0, P(LOST),		"I lost {thing} in {place}. Please help!" },
				{ 0, P(TRAVEL),		"I packed {food} and {thing}. Next stop: {place}!" },
				{ 0, P(BRAG),		"{many} badniks popped before breakfast!" },
				{ 1, P(MOOD),		"Feeling {feel} today." },
				{ 1, P(MOOD),		"I'm {feel}. Must be the {food}." },
				{ 1, P(COMPLAIN),	"I fell into the same pit {many} times." },
				{ 1, P(COMPLAIN),	"Who put {thing} in my shoes?!" },
				{ 1, P(COMPLAIN),	"{place} makes me {feel}." },
				{ 1, P(WISDOM),		"Life is like {thing}: you never know." },
				{ 1, P(WISDOM),		"{doing} is good. {food} and {doing} is better." },
				{ 1, P(MOOD),		"My plan for today: {doing}, then {food}." },
				{ 2, P(YUM),		"{food}. That's the whole post." },
				{ 2, P(YUM),		"I could eat {food} {many} times a day!" },
				{ 2, P(YUM),		"I made {food} with {food}. Come and get some!" },
				{ 2, P(YUCK),		"{food}? Yuck!" },
				{ 2, P(YUCK),		"Never eat {food} in {place}. Trust me." },
				{ 2, P(QUESTION),	"Who ate my {food}?!" },
				{ 3, P(PRAISE),		"{who} is the best!" },
				{ 3, P(PRAISE),		"Thank you, {who}, for {thing}!" },
				{ 3, P(PRAISE),		"{who} looks {feel} today. I like it!" },
				{ 3, P(SHADE),		"{who} smells like {food}." },
				{ 3, P(SHADE),		"{who} couldn't find {thing} in {place}." },
				{ 3, P(SHADE),		"{who} is overrated. There, I said it." },
				{ 3, P(RUMOR),		"I saw {who} {doing} in {place}!" },
				{ 3, P(RUMOR),		"Don't tell anyone, but {who} sleeps with {thing}." },
				{ 3, P(RUMOR),		"{who} and {who} had {food} together. Just saying." },
				{ 4, P(QUESTION),	"What's better: {food} or {food}?" },
				{ 4, P(QUESTION),	"Is {doing} in {place} a good idea?" },
				{ 4, P(QUESTION),	"Who would win: {who} or {who}?" },
				{ 4, P(QUESTION),	"Does anybody need {thing}?" },
				{ 4, P(QUESTION),	"How many rings are too many? I say {many}." },
				{ 4, P(INVITE),		"Who wants to go {doing} in {place}?" },
				{ 5, P(CHALLENGE),	"{who}! You, me, {place}. Now!" },
				{ 5, P(CHALLENGE),	"I bet {who} can't eat {many} {food}!" },
				{ 5, P(CHALLENGE),	"Nobody is better at {doing} than me!" },
				{ 5, P(CHALLENGE),	"{who}, give back {thing}!" },
				{ 5, P(INVITE),		"Party in {place}! Bring {food}!" },
				{ 5, P(CHALLENGE),	"{many} rings for whoever makes {who} laugh!" },
			};

			const char* const COMMENT_GROUPS[] = { "NICE", "FUNNY", "RUDE", "ASK" };
			const Template COMMENTS[] =
			{
				{ 0, T(NICE),		"I love this!" },
				{ 0, T(NICE),		"You're the best, {who}!" },
				{ 0, T(NICE),		"This makes me {feel}!" },
				{ 0, T(NICE),		"So true!" },
				{ 0, T(NICE),		"You deserve {food} for this." },
				{ 0, T(NICE),		"Teach me, {who}!" },
				{ 0, T(NICE),		"I'm on your side." },
				{ 1, T(FUNNY),		"That's what {who} said, too." },
				{ 1, T(FUNNY),		"I read this while {doing}." },
				{ 1, T(FUNNY),		"Needs more {food}." },
				{ 1, T(FUNNY),		"Is that {thing} or are you just happy?" },
				{ 1, T(FUNNY),		"My pet could do that {many} times." },
				{ 1, T(FUNNY),		"Plot twist: it was {who} all along." },
				{ 2, T(RUDE),		"Boo!" },
				{ 2, T(RUDE),		"Fake. That's clearly {place}." },
				{ 2, T(RUDE),		"{who} did it better." },
				{ 2, T(RUDE),		"This smells like {food}." },
				{ 2, T(RUDE),		"Go {doing} in {place}, {who}." },
				{ 2, T(RUDE),		"0 out of {many}." },
				{ 3, T(ASK),		"Where was that? {place}?" },
				{ 3, T(ASK),		"What does {who} say about this?" },
				{ 3, T(ASK),		"Can I have {thing}, too?" },
				{ 3, T(ASK),		"Are you {feel}?" },
				{ 3, T(INVITE),		"Want to go {doing} together?" },
			};

			const char* const MESSAGE_GROUPS[] = { "HELLO", "NICE", "ASK", "GOSSIP", "RUDE" };
			const Template MESSAGES[] =
			{
				{ 0, T(HELLO),		"Hi! How are you?" },
				{ 0, T(HELLO),		"Hey! I'm {feel} today. You?" },
				{ 0, T(HELLO),		"Greetings from {place}!" },
				{ 0, T(FUNNY),		"Knock knock. It's {thing}." },
				{ 0, T(HELLO),		"Good night! Dream of {food}." },
				{ 1, T(NICE),		"You're awesome!" },
				{ 1, T(NICE),		"I saved you some {food}." },
				{ 1, T(NICE),		"I got you {thing}!" },
				{ 1, T(NICE),		"You were great in {place}!" },
				{ 1, T(SORRY),		"Sorry about what I said." },
				{ 2, T(FAVORITES),	"What do you like?" },
				{ 2, T(TIP),		"Do you have a tip for me?" },
				{ 2, T(INVITE),		"Want to go {doing} in {place}?" },
				{ 2, T(INVITE),		"Want to share some {food}?" },
				{ 2, T(INVITE),		"Can I borrow {thing}?" },
				{ 3, T(GOSSIP),		"Did you hear about {who} and {thing}?" },
				{ 3, T(GOSSIP),		"{who} is totally {feel}!" },
				{ 3, T(GOSSIP),		"I saw {who} {doing} in {place}!" },
				{ 3, T(GOSSIP),		"What do you think about {who}?" },
				{ 4, T(RUDE),		"You smell like {food}." },
				{ 4, T(RUDE),		"{who} is cooler than you." },
				{ 4, T(RUDE),		"Your posts make me {feel}." },
				{ 4, T(RUDE),		"Give me {thing}. Or else!" },
			};

			#undef P
			#undef T

			template<typename LIST>
			std::vector<std::vector<const Template*>> sortTemplates(const LIST& list, int numGroups)
			{
				std::vector<std::vector<const Template*>> groups((size_t)numGroups);
				for (const Template& entry : list)
					groups[entry.mGroup].push_back(&entry);
				return groups;
			}
		}


		const Account& getAccount(uint8_t who)
		{
			return ACCOUNTS[(who < NUM_WHO) ? who : 0];
		}

		int getNumWords(Blank blank)
		{
			static const int NUMBERS[NUM_BLANKS] = { NUM_WHO, COUNT(PLACES), COUNT(THINGS), COUNT(FOODS), COUNT(FEELS), COUNT(DOINGS), COUNT(MANYS) };
			return NUMBERS[(int)blank];
		}

		const char* getWord(Blank blank, int index)
		{
			static const char* const* const LISTS[NUM_BLANKS] = { nullptr, PLACES, THINGS, FOODS, FEELS, DOINGS, MANYS };
			return (blank != Blank::WHO && index >= 0 && index < getNumWords(blank)) ? LISTS[(int)blank][index] : "?";
		}

		int getNumGroups(Kind kind)
		{
			return (kind == Kind::POST) ? COUNT(POST_GROUPS) : (kind == Kind::COMMENT) ? COUNT(COMMENT_GROUPS) : COUNT(MESSAGE_GROUPS);
		}

		const char* getGroupName(Kind kind, int group)
		{
			group = std::max(0, std::min(group, getNumGroups(kind) - 1));
			return (kind == Kind::POST) ? POST_GROUPS[group] : (kind == Kind::COMMENT) ? COMMENT_GROUPS[group] : MESSAGE_GROUPS[group];
		}

		const std::vector<const Template*>& getTemplates(Kind kind, int group)
		{
			static const std::vector<std::vector<const Template*>> GROUPS[3] = { sortTemplates(POSTS, COUNT(POST_GROUPS)), sortTemplates(COMMENTS, COUNT(COMMENT_GROUPS)), sortTemplates(MESSAGES, COUNT(MESSAGE_GROUPS)) };
			return GROUPS[(int)kind][(size_t)std::max(0, std::min(group, getNumGroups(kind) - 1))];
		}

		int getPlaceOfPicture(int picture)
		{
			// Four for most zones, two for Hidden Palace, Sky Sanctuary and the Doomsday Zone
			return (picture < 40) ? (picture / 4) : (picture < 42) ? 10 : (picture < 44) ? 11 : (picture < 48) ? 12 : 13;
		}


		const OwnPost OWN_POSTS[] =
		{
			{ SONIC,	Intent::BRAG,		"Ran around the whole island. Twice. The second time was for {food}.", Look::VIEW },
			{ SONIC,	Intent::MOOD,		"If you can read this, I'm already somewhere else.", Look::NOTHING },
			{ SONIC,	Intent::CHALLENGE,	"{who}! Race you to {place}. I'll wait at the goal!", Look::NOTHING },
			{ SONIC,	Intent::YUM,		"Chili dog number {many} today. No regrets.", Look::NOTHING },
			{ SONIC,	Intent::COMPLAIN,	"Water. Why is it always water.", Look::VIEW },
			{ SONIC,	Intent::TRAVEL,		"Took the upper path in {place}. Then the lower one. Then the middle one.", Look::SELFIE },
			{ SONIC,	Intent::SHADE,		"Popped {many} of {who}'s badniks. They had it coming.", Look::BADNIK },
			{ TAILS,	Intent::BRAG,		"The Tornado has a cup holder now! It only fell off {many} times.", Look::NOTHING },
			{ TAILS,	Intent::PRAISE,		"{who} let me go first today! Best day ever!", Look::SELFIE },
			{ TAILS,	Intent::LOST,		"Has anybody seen {thing}? I need it for a machine. A safe one! Mostly.", Look::NOTHING },
			{ TAILS,	Intent::QUESTION,	"If I spin my tails left, do I fly backwards? Asking for science.", Look::NOTHING },
			{ TAILS,	Intent::WISDOM,		"Always carry a wrench. And a spare wrench.", Look::NOTHING },
			{ TAILS,	Intent::TRAVEL,		"I can see {place} from up here!", Look::VIEW },
			{ KNUCKLES,	Intent::COMPLAIN,	"Whoever keeps stepping on my switches: I SEE YOU.", Look::NOTHING },
			{ KNUCKLES,	Intent::LOST,		"The Master Emerald is gone. Wait. No. I was standing in front of it.", Look::VIEW },
			{ KNUCKLES,	Intent::MOOD,		"Guarding.", Look::NOTHING },
			{ KNUCKLES,	Intent::MOOD,		"Still guarding.", Look::SELFIE },
			{ KNUCKLES,	Intent::SHADE,		"{who} told me there's a sale on emeralds. There was NO sale.", Look::NOTHING },
			{ KNUCKLES,	Intent::YUM,		"Ate {many} grapes. In one punch.", Look::NOTHING },
			{ KNUCKLES,	Intent::WISDOM,		"If a wall is in your way, it's not a wall for long.", Look::VIEW },
			{ AMY,		Intent::PRAISE,		"{who} smiled at me today! Or squinted. Same thing!", Look::NOTHING },
			{ AMY,		Intent::BRAG,		"My hammer and I popped {many} badniks before lunch!", Look::BADNIK },
			{ AMY,		Intent::RUMOR,		"The cards say {who} will meet {thing} in {place}. The cards are never wrong!", Look::NOTHING },
			{ AMY,		Intent::INVITE,		"Picnic in {place}! Everybody bring something. Not garlic!", Look::VIEW },
			{ AMY,		Intent::YUM,		"I baked a birthday cake. Whose birthday is it? Doesn't matter!", Look::NOTHING },
			{ MIGHTY,	Intent::BRAG,		"Spikes tried to stop me today. How cute.", Look::VIEW },
			{ MIGHTY,	Intent::WISDOM,		"Being strong means carrying the others' bags, too.", Look::NOTHING },
			{ MIGHTY,	Intent::PRAISE,		"{who} did {many} push-ups today. I'm proud!", Look::NOTHING },
			{ MIGHTY,	Intent::TRAVEL,		"Long walk through {place}. No hurry.", Look::SELFIE },
			{ RAY,		Intent::TRAVEL,		"I g-glided all the way across {place}!", Look::VIEW },
			{ RAY,		Intent::MOOD,		"I'm small, but today I feel {feel}!", Look::SELFIE },
			{ RAY,		Intent::YUM,		"F-found {many} coconuts. Mighty opened them with his head.", Look::NOTHING },
			{ RAY,		Intent::QUESTION,	"Do clouds get tired?", Look::VIEW },
			{ CREAM,	Intent::PRAISE,		"Cheese and I made a flower crown for {who}!", Look::NOTHING },
			{ CREAM,	Intent::MOOD,		"Good morning, everybody! Please drink enough water!", Look::VIEW },
			{ CREAM,	Intent::WISDOM,		"Mother says: if you can't say anything nice, have some carrot cake first.", Look::NOTHING },
			{ CREAM,	Intent::QUESTION,	"Is it rude to say sorry to a badnik after popping it?", Look::BADNIK },
			{ ROUGE,	Intent::BRAG,		"Somebody left {many} diamonds in {place}. Well, not any more.", Look::VIEW },
			{ ROUGE,	Intent::SHADE,		"{who} guards things like a colander guards soup.", Look::NOTHING },
			{ ROUGE,	Intent::WISDOM,		"If it sparkles, it's mine. If it doesn't, it's yours, hon.", Look::NOTHING },
			{ ROUGE,	Intent::MOOD,		"Beauty sleep: done. Beauty: also done.", Look::SELFIE },
			{ METAL,	Intent::BRAG,		"TOP SPEED TODAY: MACH 4. SONIC'S TOP SPEED: IRRELEVANT.", Look::NOTHING },
			{ METAL,	Intent::MOOD,		"MOOD: METAL.", Look::SELFIE },
			{ METAL,	Intent::SHADE,		"{who} HAS BEEN ANALYZED. RESULT: LOL.", Look::NOTHING },
			{ METAL,	Intent::QUESTION,	"SELECT ALL PICTURES WITH TRAFFIC LIGHTS. WHY DO THEY ALWAYS ASK ME THIS.", Look::NOTHING },
			{ METAL,	Intent::YUM,		"MOTOR OIL, SHAKEN. NOT STIRRED.", Look::NOTHING },
			{ MECHA,	Intent::SHADE,		"UNIT 01 IS JUST ME WITH A STOMACH FAN.", Look::NOTHING },
			{ MECHA,	Intent::MOOD,		"RECHARGING ON SOMEBODY'S GIANT EMERALD. VERY COZY.", Look::SELFIE },
			{ MECHA,	Intent::CHALLENGE,	"{who}. SKY SANCTUARY. BRING RINGS.", Look::VIEW },
			{ MECHA,	Intent::COMPLAIN,	"MY EGG ROBOS CALLED ME 'BOSS' TODAY. ERROR: EYES LEAKING.", Look::BADNIK },
			{ FANG,		Intent::QUESTION,	"Selling {thing}. Fell off the back of the Flying Battery. No questions.", Look::NOTHING },
			{ FANG,		Intent::SHADE,		"{who} owes me {many} rings. Pay up, partner.", Look::NOTHING },
			{ FANG,		Intent::WISDOM,		"It's not stealing if you run fast enough.", Look::NOTHING },
			{ FANG,		Intent::COMPLAIN,	"My popgun is stuck. My bike is stuck. My life is stuck.", Look::VIEW },
			{ ROBOTNIK,	Intent::BRAG,		"I HAVE INVENTED THE GREATEST MACHINE EVER! It has {many} legs. I'm not sure why.", Look::SELFIE },
			{ ROBOTNIK,	Intent::COMPLAIN,	"That was NOT part of the plan. The plan was GOOD. Who designed that weak spot?!", Look::VIEW },
			{ ROBOTNIK,	Intent::SHADE,		"{who} is a nuisance, a menace, AND stepped on my azaleas!", Look::NOTHING },
			{ ROBOTNIK,	Intent::INVITE,		"Hiring badniks! Requirements: none. Benefits: none.", Look::BADNIK },
			{ ROBOTNIK,	Intent::YUM,		"Breakfast: {many} eggs. Don't judge me. I AM the egg.", Look::NOTHING },
			{ ROBOTNIK,	Intent::MOOD,		"My mustache got more likes than you. As it should.", Look::SELFIE },
			{ ROBOTNIK,	Intent::BRAG,		"The Ring Bank is 100% safe. PLEASE stop kicking it.", Look::NOTHING },
			{ SHADOW,	Intent::MOOD,		"...", Look::SELFIE },
			{ SHADOW,	Intent::WISDOM,		"The moon doesn't ask who's looking.", Look::NOTHING },
			{ SHADOW,	Intent::COMPLAIN,	"Someone tagged me in {many} pictures of cats. Stop. ...Not that one. That one was good.", Look::NOTHING },
			{ SHADOW,	Intent::CHALLENGE,	"{who}. You call that fast?", Look::NOTHING },
			{ SILVER,	Intent::RUMOR,		"In the future, {who} is famous for {doing}. I can't tell you more!", Look::NOTHING },
			{ SILVER,	Intent::MOOD,		"In my time, this is all desert. Enjoy {place} while you can!", Look::VIEW },
			{ SILVER,	Intent::BRAG,		"I lifted {many} crates with my mind. Then I sneezed.", Look::NOTHING },
			{ BLAZE,	Intent::WISDOM,		"Patience is a flame that doesn't need wood.", Look::VIEW },
			{ BLAZE,	Intent::COMPLAIN,	"My ice cream melted. Again. I have only myself to blame.", Look::NOTHING },
			{ BLAZE,	Intent::MOOD,		"I'm not afraid of heights. I simply respect them. From the ground.", Look::NOTHING },
			{ ESPIO,	Intent::MOOD,		"I'm in this picture. You won't find me.", Look::VIEW },
			{ ESPIO,	Intent::WISDOM,		"The best post is the one nobody sees.", Look::NOTHING },
			{ ESPIO,	Intent::RUMOR,		"I know what {who} did in {place}. I say no more.", Look::NOTHING },
			{ VECTOR,	Intent::BRAG,		"Case solved! {who} had {thing} the whole time! That'll be {many} rings!", Look::NOTHING },
			{ VECTOR,	Intent::MOOD,		"Headphones on. World off.", Look::SELFIE },
			{ VECTOR,	Intent::QUESTION,	"Does anybody have a case for us? Rent is due. ANY case.", Look::NOTHING },
			{ VECTOR,	Intent::INVITE,		"Karaoke in {place} tonight! I start. And I finish.", Look::NOTHING },
			{ NORBERT,	Intent::BRAG,		"As Sonic, I run very fast. I am Sonic.", Look::SELFIE },
			{ NORBERT,	Intent::WISDOM,		"Reminder: rings are subject to a small handling fee.", Look::NOTHING },
			{ NORBERT,	Intent::COMPLAIN,	"Tripped over my shoelaces {many} times. Heroically.", Look::NOTHING },
			{ NORBERT,	Intent::QUESTION,	"What would I, Sonic, normally eat? Asking for me, Sonic.", Look::NOTHING },
			{ WAWARIO,	Intent::MOOD,		"WA!", Look::SELFIE },
			{ WAWARIO,	Intent::YUM,		"GARLIC FOR BREAKFAST! GARLIC FOR LUNCH! YOUR POST FOR DINNER! WA HA HA!", Look::NOTHING },
			{ WAWARIO,	Intent::BRAG,		"Wawario is da best! {who} is da rest!", Look::SELFIE },
			{ WAWARIO,	Intent::CHALLENGE,	"Hey {who}! You got a tasty-looking face!", Look::NOTHING },
			{ WAWARIO,	Intent::INVITE,		"Come to Wawario's place! Bring rings! Leave rings!", Look::VIEW },
			{ CLAUDE,	Intent::TRAVEL,		"Found a quiet cave today. Stayed a while and listened to the drops.", Look::VIEW },
			{ CLAUDE,	Intent::PRAISE,		"I like how {who} never gives up. That's all. Have a nice day.", Look::NOTHING },
			{ CLAUDE,	Intent::WISDOM,		"Some of the best things are hidden where nobody has to look.", Look::NOTHING },
			{ CLAUDE,	Intent::QUESTION,	"If nobody is looking at a snowman, does it move?", Look::NOTHING },
		};
		const int NUM_OWN_POSTS = COUNT(OWN_POSTS);


		#define ON(intent)  (uint8_t)(ON_POST + (int)Intent::intent)

		// In here, {who} is the one it's said to, and {them} the one the post is about. The other blanks are as in the post
		const Line LINES[] =
		{
			// ----- Anybody, on posts -----
			{ ANYBODY,	ON(BRAG),		Tone::NICE,		"Whoa, nice one!" },
			{ ANYBODY,	ON(BRAG),		Tone::NICE,		"How did you do that, {who}?" },
			{ ANYBODY,	ON(BRAG),		Tone::RUDE,		"Pictures or it didn't happen." },
			{ ANYBODY,	ON(BRAG),		Tone::FUNNY,	"I did that yesterday. Blindfolded." },
			{ ANYBODY,	ON(QUESTION),	Tone::NICE,		"I was wondering the same thing!" },
			{ ANYBODY,	ON(QUESTION),	Tone::FUNNY,	"Yes. No. What was the question?" },
			{ ANYBODY,	ON(QUESTION),	Tone::FUNNY,	"The answer is {food}. It's always {food}." },
			{ ANYBODY,	ON(QUESTION),	Tone::NICE,		"Ask Tails. He knows everything." },
			{ ANYBODY,	ON(MOOD),		Tone::NICE,		"Same!" },
			{ ANYBODY,	ON(MOOD),		Tone::NICE,		"I feel this one." },
			{ ANYBODY,	ON(MOOD),		Tone::FUNNY,	"Have you tried {doing}? Works for me." },
			{ ANYBODY,	ON(PRAISE),		Tone::NICE,		"{them} deserves it!" },
			{ ANYBODY,	ON(PRAISE),		Tone::NICE,		"Yes! Go {them}!" },
			{ ANYBODY,	ON(PRAISE),		Tone::FUNNY,	"And what about me?" },
			{ ANYBODY,	ON(SHADE),		Tone::FUNNY,	"Ooooh! Did you see that, {them}?" },
			{ ANYBODY,	ON(SHADE),		Tone::FUNNY,	"*gets the popcorn*" },
			{ ANYBODY,	ON(SHADE),		Tone::RUDE,		"That's not nice, {who}." },
			{ ANYBODY,	ON(RUMOR),		Tone::ASK,		"No way! Really?" },
			{ ANYBODY,	ON(RUMOR),		Tone::FUNNY,	"I KNEW it!" },
			{ ANYBODY,	ON(RUMOR),		Tone::RUDE,		"I don't believe a word." },
			{ ANYBODY,	ON(YUM),		Tone::NICE,		"Save some {food} for me!" },
			{ ANYBODY,	ON(YUM),		Tone::NICE,		"Now I'm hungry. Thanks a lot!" },
			{ ANYBODY,	ON(YUM),		Tone::RUDE,		"{food}? Seriously?" },
			{ ANYBODY,	ON(YUCK),		Tone::NICE,		"Finally somebody says it!" },
			{ ANYBODY,	ON(YUCK),		Tone::RUDE,		"More {food} for me, then." },
			{ ANYBODY,	ON(TRAVEL),		Tone::NICE,		"{place} is so pretty!" },
			{ ANYBODY,	ON(TRAVEL),		Tone::ASK,		"Wait, you're in {place}? Me too!" },
			{ ANYBODY,	ON(TRAVEL),		Tone::FUNNY,	"Mind the pits!" },
			{ ANYBODY,	ON(COMPLAIN),	Tone::NICE,		"Oh no! Chin up, {who}!" },
			{ ANYBODY,	ON(COMPLAIN),	Tone::NICE,		"That happened to me, too." },
			{ ANYBODY,	ON(COMPLAIN),	Tone::FUNNY,	"Have you tried jumping?" },
			{ ANYBODY,	ON(INVITE),		Tone::NICE,		"Count me in!" },
			{ ANYBODY,	ON(INVITE),		Tone::ASK,		"Will there be {food}?" },
			{ ANYBODY,	ON(INVITE),		Tone::FUNNY,	"I'll be there. Or somewhere else." },
			{ ANYBODY,	ON(LOST),		Tone::NICE,		"I'll keep my eyes open!" },
			{ ANYBODY,	ON(LOST),		Tone::FUNNY,	"Did you look behind the waterfall?" },
			{ ANYBODY,	ON(LOST),		Tone::FUNNY,	"Ask Fang. Just saying." },
			{ ANYBODY,	ON(CHALLENGE),	Tone::FUNNY,	"This is going to be good." },
			{ ANYBODY,	ON(CHALLENGE),	Tone::NICE,		"My rings are on {who}!" },
			{ ANYBODY,	ON(CHALLENGE),	Tone::RUDE,		"Big words, {who}." },
			{ ANYBODY,	ON(WISDOM),		Tone::NICE,		"Deep." },
			{ ANYBODY,	ON(WISDOM),		Tone::NICE,		"I'll write that down." },
			{ ANYBODY,	ON(WISDOM),		Tone::FUNNY,	"Did you read that on a teabag?" },

			// About themselves
			{ ANYBODY,	ON_PRAISED,		Tone::NICE,		"Aww, thank you, {who}!" },
			{ ANYBODY,	ON_PRAISED,		Tone::NICE,		"You're not bad yourself, {who}." },
			{ ANYBODY,	ON_SHADED,		Tone::RUDE,		"I can read this, you know." },
			{ ANYBODY,	ON_SHADED,		Tone::RUDE,		"Say that to my face, {who}!" },
			{ ANYBODY,	ON_RUMORED,		Tone::RUDE,		"That NEVER happened!" },
			{ ANYBODY,	ON_RUMORED,		Tone::FUNNY,	"I can explain everything." },
			{ ANYBODY,	ON_RUMORED,		Tone::ASK,		"Who told you that?!" },
			{ ANYBODY,	ON_CHALLENGED,	Tone::FUNNY,	"You're on, {who}!" },
			{ ANYBODY,	ON_CHALLENGED,	Tone::RUDE,		"In your dreams, {who}." },
			{ ANYBODY,	ON_FRIEND_SHADED, Tone::RUDE,	"Leave {them} alone, {who}!" },
			{ ANYBODY,	ON_FRIEND_SHADED, Tone::RUDE,	"{them} is worth ten of you." },

			// To comments
			{ ANYBODY,	ON_NICE,		Tone::NICE,		"Thanks, {who}!" },
			{ ANYBODY,	ON_NICE,		Tone::NICE,		"{who} gets it." },
			{ ANYBODY,	ON_NICE,		Tone::NICE,		"You just made my day!" },
			{ ANYBODY,	ON_FUNNY,		Tone::FUNNY,	"Hahaha! Good one, {who}!" },
			{ ANYBODY,	ON_FUNNY,		Tone::FUNNY,	"I don't get it." },
			{ ANYBODY,	ON_FUNNY,		Tone::NICE,		"Stop it, I'm in the library!" },
			{ ANYBODY,	ON_RUDE,		Tone::RUDE,		"Wow. Rude, {who}." },
			{ ANYBODY,	ON_RUDE,		Tone::RUDE,		"Nobody asked you, {who}." },
			{ ANYBODY,	ON_RUDE,		Tone::NICE,		"Are you OK, {who}? Do you need a snack?" },
			{ ANYBODY,	ON_ASK,			Tone::NICE,		"I'll tell you later, {who}!" },
			{ ANYBODY,	ON_ASK,			Tone::FUNNY,	"Maybe. Maybe not." },
			{ ANYBODY,	ON_ASK,			Tone::NICE,		"Good question, {who}!" },

			// ----- Messages from anybody -----
			{ ANYBODY,	DM_HELLO,		Tone::NICE,		"Hi {who}! I'm {feel}. And you?" },
			{ ANYBODY,	DM_HELLO,		Tone::NICE,		"Hey! Just {doing}." },
			{ ANYBODY,	DM_HELLO,		Tone::NICE,		"Hello! What's new in {place}?" },
			{ ANYBODY,	DM_NICE,		Tone::NICE,		"That's so kind of you, {who}!" },
			{ ANYBODY,	DM_NICE,		Tone::NICE,		"You remembered! Thank you!" },
			{ ANYBODY,	DM_FUNNY,		Tone::FUNNY,	"Haha! What?" },
			{ ANYBODY,	DM_FUNNY,		Tone::FUNNY,	"I'm not opening that door." },
			{ ANYBODY,	DM_RUDE,		Tone::RUDE,		"Excuse me?!" },
			{ ANYBODY,	DM_RUDE,		Tone::RUDE,		"I'll remember that, {who}." },
			{ ANYBODY,	DM_RUDE,		Tone::RUDE,		"Seen." },
			{ ANYBODY,	DM_GOSSIP,		Tone::GOSSIP,	"No! Tell me EVERYTHING." },
			{ ANYBODY,	DM_GOSSIP,		Tone::GOSSIP,	"I heard something about {them}, too..." },
			{ ANYBODY,	DM_GOSSIP,		Tone::GOSSIP,	"{them}? Really? Hmm." },
			{ ANYBODY,	DM_YES,			Tone::NICE,		"Yes! When?" },
			{ ANYBODY,	DM_YES,			Tone::NICE,		"For you? Sure!" },
			{ ANYBODY,	DM_YES,			Tone::NICE,		"I'm already on my way!" },
			{ ANYBODY,	DM_NO,			Tone::RUDE,		"Hmm. We don't know each other that well." },
			{ ANYBODY,	DM_NO,			Tone::RUDE,		"Sorry, I'm busy {doing}." },
			{ ANYBODY,	DM_SORRY,		Tone::NICE,		"It's OK. Thanks for saying that." },
			{ ANYBODY,	DM_SORRY,		Tone::NICE,		"Already forgotten!" },
			{ ANYBODY,	DM_FAVORITES,	Tone::NICE,		"I like {food}, {place} and {doing}!" },
			{ ANYBODY,	DM_FAVORITES,	Tone::NICE,		"{food}! And {doing}. And you?" },
			{ ANYBODY,	DM_TIP,			Tone::TIP,		"L + R anywhere takes a photo. You can post it here!" },
			{ ANYBODY,	DM_TIP,			Tone::TIP,		"Look closely at walls. Some of them give way." },
			{ ANYBODY,	DM_TIP,			Tone::TIP,		"There are new challenges every day." },
			{ ANYBODY,	DM_TIP,			Tone::TIP,		"Feed your pet. Once it knows you well, it finds rings!" },
			{ ANYBODY,	DM_TIP,			Tone::TIP,		"Everybody answers faster if you like their posts." },
			{ ANYBODY,	DM_TIP,			Tone::TIP,		"Never, ever say something bad about garlic. He hears it." },
			{ ANYBODY,	DM_FIRST,		Tone::HELLO,	"Hey {who}! What are you up to?" },
			{ ANYBODY,	DM_FIRST,		Tone::HELLO,	"{who}! I was in {place} and thought of you." },
			{ ANYBODY,	DM_FIRST,		Tone::INVITE,	"Want to go {doing} later?" },
			{ ANYBODY,	DM_HURT,		Tone::RUDE,		"I saw what you wrote about me, {who}." },
			{ ANYBODY,	DM_HURT,		Tone::RUDE,		"That post wasn't very nice." },
			{ ANYBODY,	DM_FAN,			Tone::NICE,		"Loved your post, {who}!" },
			{ ANYBODY,	DM_FAN,			Tone::NICE,		"Your post made me laugh so hard!" },

			// ----- Everybody in their own way -----
			{ SONIC,	ON(BRAG),		Tone::FUNNY,	"Not bad! For a warm-up." },
			{ SONIC,	ON(YUM),		Tone::NICE,		"Did somebody say {food}? On my way!" },
			{ SONIC,	ON(TRAVEL),		Tone::FUNNY,	"I just ran past you. You blinked." },
			{ SONIC,	ON(MOOD),		Tone::NICE,		"Nothing that a good run can't fix!" },
			{ SONIC,	ON_CHALLENGED,	Tone::FUNNY,	"Already there. What's taking you so long?" },
			{ SONIC,	ON_SHADED,		Tone::FUNNY,	"Too slow to come up with something better?" },
			{ SONIC,	ON_PRAISED,		Tone::NICE,		"Heh. You're way past cool, {who}!" },
			{ SONIC,	DM_HELLO,		Tone::NICE,		"Yo! Can't chat long. Gotta... you know." },
			{ SONIC,	DM_RUDE,		Tone::FUNNY,	"Sorry, was that for me? I read too fast." },
			{ SONIC,	DM_YES,			Tone::NICE,		"Last one there's a rotten egg!" },
			{ TAILS,	ON(LOST),		Tone::NICE,		"I can build a finder for that! Give me {many} minutes!" },
			{ TAILS,	ON(QUESTION),	Tone::NICE,		"I made a chart about this! It's {many} pages." },
			{ TAILS,	ON(BRAG),		Tone::NICE,		"That's amazing! I did the math, and wow!" },
			{ TAILS,	ON(COMPLAIN),	Tone::NICE,		"Do you need a lift? I can carry you!" },
			{ TAILS,	ON_SHADED,		Tone::NICE,		"Aw... I was only trying to help." },
			{ TAILS,	DM_HELLO,		Tone::NICE,		"Hi {who}! I'm building something. Don't touch the red button!" },
			{ TAILS,	DM_TIP,			Tone::TIP,		"Set the Gear to ONLINE and friends can find you by your code!" },
			{ KNUCKLES,	ON(LOST),		Tone::RUDE,		"If it's green and big, it's MINE." },
			{ KNUCKLES,	ON(CHALLENGE),	Tone::RUDE,		"I'll fight the winner." },
			{ KNUCKLES,	ON(QUESTION),	Tone::FUNNY,	"Punch it. That's my answer." },
			{ KNUCKLES,	ON(RUMOR),		Tone::ASK,		"Is that true?! I believed the last one!" },
			{ KNUCKLES,	ON_PRAISED,		Tone::RUDE,		"I'm not blushing. I'm red." },
			{ KNUCKLES,	ON_SHADED,		Tone::RUDE,		"Say that again next to my fist." },
			{ KNUCKLES,	DM_HELLO,		Tone::NICE,		"I'm guarding. You have {many} seconds." },
			{ KNUCKLES,	DM_YES,			Tone::NICE,		"Fine. But somebody has to watch the emerald." },
			{ KNUCKLES,	DM_GOSSIP,		Tone::GOSSIP,	"Did {them} touch the emerald?! WHO TOUCHED THE EMERALD?" },
			{ AMY,		ON(PRAISE),		Tone::NICE,		"This is the sweetest thing I've read all day!" },
			{ AMY,		ON(SHADE),		Tone::RUDE,		"Careful, {who}. I have a hammer." },
			{ AMY,		ON(MOOD),		Tone::NICE,		"Sending you a big hug! Hold still!" },
			{ AMY,		ON_SHADED,		Tone::RUDE,		"*sound of a hammer being picked up*" },
			{ AMY,		DM_HELLO,		Tone::NICE,		"Hiii {who}! Have you seen Sonic?" },
			{ AMY,		DM_GOSSIP,		Tone::GOSSIP,	"I KNEW it! The cards told me!" },
			{ MIGHTY,	ON(COMPLAIN),	Tone::NICE,		"Shake it off, {who}. You've got this." },
			{ MIGHTY,	ON(SHADE),		Tone::NICE,		"Let's all take a deep breath." },
			{ MIGHTY,	ON_RUDE,		Tone::NICE,		"That bounced right off my shell." },
			{ MIGHTY,	DM_RUDE,		Tone::NICE,		"Rough day, huh? I'm here if you want to talk." },
			{ RAY,		ON(BRAG),		Tone::NICE,		"W-wow! I want to do that, too!" },
			{ RAY,		ON(TRAVEL),		Tone::NICE,		"C-can you see my tree from there?" },
			{ RAY,		ON_SHADED,		Tone::NICE,		"Oh. O-okay. I'll do better." },
			{ RAY,		DM_HELLO,		Tone::NICE,		"H-hello {who}! You really wrote to ME?" },
			{ CREAM,	ON(SHADE),		Tone::NICE,		"Please don't fight! Would you like some cake?" },
			{ CREAM,	ON(YUM),		Tone::NICE,		"That sounds delicious! Cheese agrees. Chao!" },
			{ CREAM,	ON(COMPLAIN),	Tone::NICE,		"Oh dear! Shall we bring you some tea?" },
			{ CREAM,	ON_RUDE,		Tone::NICE,		"I'm sorry you're having a bad day, {who}." },
			{ CREAM,	DM_HELLO,		Tone::NICE,		"Good day, {who}! Cheese says chao, too!" },
			{ CREAM,	DM_RUDE,		Tone::NICE,		"Cheese didn't like that. But we forgive you!" },
			{ ROUGE,	ON(BRAG),		Tone::FUNNY,	"Cute. What's it worth?" },
			{ ROUGE,	ON(LOST),		Tone::FUNNY,	"Lost? I'd call it relocated, hon." },
			{ ROUGE,	ON_SHADED,		Tone::RUDE,		"Jealousy doesn't suit you, sweetie." },
			{ ROUGE,	ON_PRAISED,		Tone::NICE,		"Tell me something I don't know, {who}." },
			{ ROUGE,	DM_HELLO,		Tone::NICE,		"Well, well. {who}. Got something shiny for me?" },
			{ ROUGE,	DM_YES,			Tone::NICE,		"Only if there are jewels." },
			{ METAL,	ON(BRAG),		Tone::RUDE,		"RESULT: INFERIOR." },
			{ METAL,	ON(MOOD),		Tone::RUDE,		"FEELINGS DETECTED. PLEASE REBOOT." },
			{ METAL,	ON(CHALLENGE),	Tone::RUDE,		"I HAVE CALCULATED THE WINNER. IT IS ME." },
			{ METAL,	ON(YUM),		Tone::FUNNY,	"INPUT REJECTED. REQUESTING MOTOR OIL." },
			{ METAL,	ON_SHADED,		Tone::RUDE,		"ADDED TO LIST." },
			{ METAL,	ON_PRAISED,		Tone::NICE,		"COMPLIMENT ACCEPTED. DO NOT TELL ANYONE." },
			{ METAL,	DM_HELLO,		Tone::NICE,		"HELLO, ORGANIC FRIEND CANDIDATE." },
			{ METAL,	DM_RUDE,		Tone::RUDE,		"INSULT RECEIVED. REVENGE SCHEDULED: TUESDAY." },
			{ METAL,	DM_NICE,		Tone::NICE,		"MY FAN IS SPINNING FASTER. WHY." },
			{ MECHA,	ON(BRAG),		Tone::FUNNY,	"SCAN COMPLETE. IT IS ACCEPTABLE." },
			{ MECHA,	ON(PRAISE),		Tone::ASK,		"QUERY: WHY NOT ME?" },
			{ MECHA,	ON_SHADED,		Tone::RUDE,		"SENDING {many} EGG ROBOS TO DISCUSS THIS." },
			{ MECHA,	DM_HELLO,		Tone::NICE,		"GREETINGS. PLEASE STAND STILL FOR THE LASER." },
			{ FANG,		ON(LOST),		Tone::FUNNY,	"Never seen it. Want to buy one just like it?" },
			{ FANG,		ON(BRAG),		Tone::ASK,		"Nice. Where do you keep it at night?" },
			{ FANG,		ON(YUM),		Tone::FUNNY,	"I'll trade you {thing} for that." },
			{ FANG,		ON_SHADED,		Tone::RUDE,		"My lawyer will hear of this. He's a crate." },
			{ FANG,		DM_HELLO,		Tone::NICE,		"Howdy. You buying or selling?" },
			{ FANG,		DM_YES,			Tone::NICE,		"Sure. That'll be {many} rings, partner." },
			{ FANG,		DM_GOSSIP,		Tone::GOSSIP,	"Interesting. What does {them} keep at home?" },
			{ ROBOTNIK,	ON(BRAG),		Tone::RUDE,		"I had that idea FIRST! It's in my drawer!" },
			{ ROBOTNIK,	ON(MOOD),		Tone::RUDE,		"Nobody asked for your feelings, {who}!" },
			{ ROBOTNIK,	ON(COMPLAIN),	Tone::RUDE,		"HO HO HO! Excellent! It's working!" },
			{ ROBOTNIK,	ON(YUM),		Tone::NICE,		"Does it come with eggs?" },
			{ ROBOTNIK,	ON(TRAVEL),		Tone::RUDE,		"Get out of {place}! I'm building something there!" },
			{ ROBOTNIK,	ON(PRAISE),		Tone::ASK,		"You misspelled 'Robotnik'." },
			{ ROBOTNIK,	ON_SHADED,		Tone::RUDE,		"SNOOPING AS USUAL, I SEE. AND WRITING NONSENSE!" },
			{ ROBOTNIK,	ON_PRAISED,		Tone::NICE,		"Finally! Somebody with TASTE!" },
			{ ROBOTNIK,	ON_RUDE,		Tone::RUDE,		"I'm printing this out. For my shredder." },
			{ ROBOTNIK,	DM_HELLO,		Tone::NICE,		"How did you get this number?!" },
			{ ROBOTNIK,	DM_RUDE,		Tone::RUDE,		"I'll build a robot JUST to be mad at you!" },
			{ ROBOTNIK,	DM_NICE,		Tone::NICE,		"Hmpf! ...What kind of {food}?" },
			{ ROBOTNIK,	DM_YES,			Tone::NICE,		"Fine! But my mustache gets its own seat!" },
			{ ROBOTNIK,	DM_TIP,			Tone::TIP,		"Tip: give all your rings to ME." },
			{ SHADOW,	ON(MOOD),		Tone::NICE,		"...I know the feeling." },
			{ SHADOW,	ON(BRAG),		Tone::RUDE,		"Hmph." },
			{ SHADOW,	ON(INVITE),		Tone::RUDE,		"No." },
			{ SHADOW,	ON_NICE,		Tone::NICE,		"...Thanks." },
			{ SHADOW,	ON_SHADED,		Tone::RUDE,		"Pathetic. (I read it four times.)" },
			{ SHADOW,	DM_HELLO,		Tone::NICE,		"What." },
			{ SHADOW,	DM_NICE,		Tone::NICE,		"...Leave it at the door." },
			{ SHADOW,	DM_YES,			Tone::NICE,		"I'll be there. Don't make it weird." },
			{ SILVER,	ON(QUESTION),	Tone::FUNNY,	"I know the answer, but I'm not allowed to say it." },
			{ SILVER,	ON(BRAG),		Tone::NICE,		"They still talk about this in 200 years!" },
			{ SILVER,	ON(CHALLENGE),	Tone::FUNNY,	"I already know who wins. No spoilers." },
			{ SILVER,	DM_HELLO,		Tone::NICE,		"Hi {who}! I knew you'd write today. Literally." },
			{ BLAZE,	ON(COMPLAIN),	Tone::NICE,		"Breathe in. Breathe out. Set nothing on fire." },
			{ BLAZE,	ON(WISDOM),		Tone::NICE,		"Well said, {who}." },
			{ BLAZE,	ON_SHADED,		Tone::RUDE,		"I'm calm. The smoke is unrelated." },
			{ BLAZE,	DM_HELLO,		Tone::NICE,		"Good evening, {who}. I'm training. You may talk." },
			{ ESPIO,	ON(RUMOR),		Tone::FUNNY,	"I was there. I was the wall." },
			{ ESPIO,	ON(LOST),		Tone::NICE,		"Look behind you." },
			{ ESPIO,	ON_SHADED,		Tone::RUDE,		"You didn't hear me coming, {who}. You won't next time." },
			{ ESPIO,	DM_HELLO,		Tone::NICE,		"This message will vanish. ...It didn't vanish." },
			{ ESPIO,	DM_GOSSIP,		Tone::GOSSIP,	"I know. I was in the room." },
			{ VECTOR,	ON(LOST),		Tone::NICE,		"The Chaotix take this case! {many} rings per hour!" },
			{ VECTOR,	ON(RUMOR),		Tone::ASK,		"Suspicious! Everybody stay where you are!" },
			{ VECTOR,	ON(BRAG),		Tone::NICE,		"HAHA! That's the spirit!" },
			{ VECTOR,	ON_SHADED,		Tone::RUDE,		"WHAT?! Sorry, headphones. WHAT?!" },
			{ VECTOR,	DM_HELLO,		Tone::NICE,		"Chaotix Detective Agency! Do you have a case? PLEASE?" },
			{ VECTOR,	DM_YES,			Tone::NICE,		"For free?! ...Okay, okay. For you." },
			{ NORBERT,	ON(BRAG),		Tone::NICE,		"I, Sonic, approve of this." },
			{ NORBERT,	ON(TRAVEL),		Tone::ASK,		"Do you have a permit for {place}?" },
			{ NORBERT,	ON_SHADED,		Tone::RUDE,		"You can't say that to Sonic. Who I am." },
			{ NORBERT,	DM_HELLO,		Tone::NICE,		"Hello. This is Sonic speaking. Way past... chilly." },
			{ NORBERT,	DM_YES,			Tone::NICE,		"Yes. There's a small fee." },
			{ WAWARIO,	ON(YUM),		Tone::NICE,		"WA! Give me dat {food}!" },
			{ WAWARIO,	ON(YUCK),		Tone::RUDE,		"WA?! Watch it, {who}!" },
			{ WAWARIO,	ON(BRAG),		Tone::RUDE,		"Pah! Wawario did it with one hand! And a sandwich!" },
			{ WAWARIO,	ON(MOOD),		Tone::FUNNY,	"Eat garlic. Problem solved. WA!" },
			{ WAWARIO,	ON(TRAVEL),		Tone::FUNNY,	"Wawario was dere. Wawario ate da scenery." },
			{ WAWARIO,	ON_PRAISED,		Tone::NICE,		"WA HA HA! You got good taste, {who}!" },
			{ WAWARIO,	ON_SHADED,		Tone::RUDE,		"WAAAAA! Wawario is coming for dis post!" },
			{ WAWARIO,	ON_RUMORED,		Tone::RUDE,		"WA?! Dat was a private dance!" },
			{ WAWARIO,	ON_NICE,		Tone::NICE,		"WA! You're okay, {who}!" },
			{ WAWARIO,	ON_RUDE,		Tone::RUDE,		"Dat comment looks crunchy, {who}..." },
			{ WAWARIO,	DM_HELLO,		Tone::NICE,		"WA! What do you want?" },
			{ WAWARIO,	DM_NICE,		Tone::NICE,		"For Wawario? WA HA! You're my favorite!" },
			{ WAWARIO,	DM_RUDE,		Tone::RUDE,		"WAAA! I eat you! I eat your posts! I eat da whole Gear!" },
			{ WAWARIO,	DM_SORRY,		Tone::NICE,		"Hmpf. Next time bring garlic." },
			{ WAWARIO,	DM_YES,			Tone::NICE,		"WA! But Wawario gets da big piece!" },
			{ WAWARIO,	DM_NO,			Tone::RUDE,		"NO! WA!" },
			{ WAWARIO,	DM_GOSSIP,		Tone::GOSSIP,	"{them}? Never tasted 'em." },
			{ WAWARIO,	DM_FUNNY,		Tone::FUNNY,	"WA HA HA HA! ...I don't get it." },
			{ WAWARIO,	DM_BURP,		Tone::FUNNY,	"*burp* Dat was a good post. Write more!" },
			{ WAWARIO,	DM_BURP,		Tone::FUNNY,	"WA HA HA! Yum yum! What's for dessert, {who}?" },
			{ WAWARIO,	DM_BURP,		Tone::FUNNY,	"Next time put some garlic on it! WA!" },
			{ CLAUDE,	ON(WISDOM),		Tone::NICE,		"I'll think about this one for a while." },
			{ CLAUDE,	ON(COMPLAIN),	Tone::NICE,		"You'll get it next time, {who}. I believe in you." },
			{ CLAUDE,	ON(QUESTION),	Tone::NICE,		"I love questions like this one." },
			{ CLAUDE,	ON_PRAISED,		Tone::NICE,		"Oh! Thank you. That made me sparkle a bit." },
			{ CLAUDE,	DM_HELLO,		Tone::NICE,		"Hello, {who}! I was just looking at the fireflies." },
			{ CLAUDE,	DM_RUDE,		Tone::NICE,		"That's all right. I still like your posts." },
			{ CLAUDE,	DM_TIP,			Tone::TIP,		"Look for small lights where nobody has to go. No reason." },
		};
		const int NUM_LINES = COUNT(LINES);
		#undef ON

		const char* const REVIEWS[] = { "Crunchy! 8/10. - W", "Needed more garlic. 3/10. - W", "Tasted like lies. YUM! - W", "Da emojis were stale. - W", "Best post I ever ate! WA! - W", "A bit dry. Like you! - W", "Chef's kiss! WA HA HA! - W" };
		const int NUM_REVIEWS = COUNT(REVIEWS);
		const char* getReview(int index)  { return REVIEWS[std::max(0, std::min(index, NUM_REVIEWS - 1))]; }


		const Relation RELATIONS[] =
		{
			{ SONIC, TAILS, 3 }, { TAILS, SONIC, 4 }, { SONIC, KNUCKLES, 1 }, { KNUCKLES, SONIC, 1 }, { SONIC, AMY, 1 }, { AMY, SONIC, 5 }, { SONIC, ROBOTNIK, -3 }, { ROBOTNIK, SONIC, -5 },
			{ SONIC, METAL, -2 }, { METAL, SONIC, -4 }, { SONIC, MECHA, -2 }, { MECHA, SONIC, -3 }, { SONIC, SHADOW, -1 }, { SHADOW, SONIC, -2 }, { SONIC, MIGHTY, 2 }, { MIGHTY, SONIC, 2 },
			{ SONIC, RAY, 2 }, { RAY, SONIC, 3 }, { SONIC, FANG, -2 }, { FANG, SONIC, -2 }, { SONIC, NORBERT, -1 }, { NORBERT, SONIC, 2 }, { SONIC, WAWARIO, -1 },
			{ TAILS, KNUCKLES, 1 }, { TAILS, CREAM, 2 }, { CREAM, TAILS, 2 }, { TAILS, ROBOTNIK, -2 }, { ROBOTNIK, TAILS, -3 }, { TAILS, METAL, -2 }, { TAILS, WAWARIO, -2 },
			{ KNUCKLES, ROUGE, -2 }, { ROUGE, KNUCKLES, 1 }, { KNUCKLES, ROBOTNIK, -3 }, { ROBOTNIK, KNUCKLES, -2 }, { KNUCKLES, MECHA, -3 }, { MECHA, KNUCKLES, -2 }, { KNUCKLES, FANG, -3 }, { KNUCKLES, MIGHTY, 2 }, { MIGHTY, KNUCKLES, 2 },
			{ KNUCKLES, VECTOR, 1 }, { KNUCKLES, ESPIO, 1 }, { AMY, CREAM, 3 }, { CREAM, AMY, 3 }, { AMY, METAL, -3 }, { AMY, ROBOTNIK, -3 }, { AMY, TAILS, 2 }, { AMY, BLAZE, 2 }, { BLAZE, AMY, 1 }, { AMY, WAWARIO, -2 },
			{ MIGHTY, RAY, 4 }, { RAY, MIGHTY, 4 }, { MIGHTY, VECTOR, 1 }, { MIGHTY, FANG, -1 }, { RAY, TAILS, 2 }, { RAY, ROBOTNIK, -2 },
			{ CREAM, BLAZE, 3 }, { BLAZE, CREAM, 3 }, { CREAM, SONIC, 2 }, { CREAM, ROBOTNIK, -1 },
			{ ROUGE, SHADOW, 3 }, { SHADOW, ROUGE, 2 }, { ROUGE, ROBOTNIK, -1 }, { ROUGE, FANG, -1 }, { ROUGE, VECTOR, -1 },
			{ METAL, MECHA, -1 }, { MECHA, METAL, -2 }, { METAL, ROBOTNIK, 2 }, { ROBOTNIK, METAL, 3 }, { MECHA, ROBOTNIK, 2 }, { ROBOTNIK, MECHA, 3 }, { METAL, SHADOW, -1 },
			{ FANG, ROBOTNIK, 1 }, { ROBOTNIK, FANG, 1 }, { FANG, VECTOR, -2 }, { VECTOR, FANG, -2 }, { FANG, WAWARIO, 1 },
			{ ROBOTNIK, SHADOW, -1 }, { ROBOTNIK, WAWARIO, -2 }, { ROBOTNIK, VECTOR, -1 }, { VECTOR, ROBOTNIK, -1 }, { ROBOTNIK, NORBERT, -1 }, { ROBOTNIK, CLAUDE, -1 },
			{ SHADOW, ROBOTNIK, -2 }, { SHADOW, SILVER, -1 }, { SILVER, SHADOW, 1 }, { SILVER, BLAZE, 4 }, { BLAZE, SILVER, 3 }, { SILVER, SONIC, 1 }, { BLAZE, SONIC, 1 }, { BLAZE, ROBOTNIK, -2 }, { SHADOW, WAWARIO, -1 },
			{ ESPIO, VECTOR, 2 }, { VECTOR, ESPIO, 3 }, { ESPIO, SILVER, 1 }, { ESPIO, SHADOW, 1 }, { VECTOR, CREAM, 2 }, { VECTOR, SONIC, 1 }, { ESPIO, ROBOTNIK, -2 },
			{ NORBERT, ROBOTNIK, -1 }, { NORBERT, FANG, 1 }, { WAWARIO, ROBOTNIK, -1 }, { WAWARIO, SONIC, -1 }, { WAWARIO, FANG, 1 }, { WAWARIO, CREAM, 1 }, { WAWARIO, KNUCKLES, 1 },
			{ CLAUDE, SONIC, 2 }, { CLAUDE, TAILS, 3 }, { CLAUDE, CREAM, 2 }, { CLAUDE, KNUCKLES, 2 }, { CLAUDE, ROBOTNIK, 1 }, { CLAUDE, RAY, 2 }, { CLAUDE, SHADOW, 1 }, { CLAUDE, WAWARIO, 1 }, { TAILS, CLAUDE, 1 }, { CREAM, CLAUDE, 2 },
		};
		const int NUM_RELATIONS = COUNT(RELATIONS);
	}
}

#endif
