/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's Quiz, the questions and rules (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSQuiz.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <initializer_list>


namespace n3ds
{
	namespace quiz
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_quiz.txt";
			const char* const FIRST_LINE = "quiz 1";

			struct Text
			{
				int mDifficulty;
				const char* mText;
				const char* mAnswers[4];		// The right one first
				const char* mNote;
			};
			// Whatever has a number in it was looked up in the game's scripts
			const Text TEXTS[] =
			{
				// Easy
				{ 0, "How many Chaos Emeralds are there?", { "Seven", "Six", "Eight", "Twelve" }, "And I want every single one of them." },
				{ 0, "Where does Sonic 3 begin?", { "Angel Island", "Hydrocity", "Mushroom Hill", "Launch Base" }, "I had it burned down. You're welcome." },
				{ 0, "Who guards the Master Emerald?", { "Knuckles", "Tails", "Mecha Sonic", "Nobody" }, "He believed everything I told him. Hohoho!" },
				{ 0, "Which of these three can fly?", { "Tails", "Sonic", "Knuckles", "None of them" }, "Knuckles only glides. He insists it's better." },
				{ 0, "How does Knuckles cross a wide gap?", { "He glides", "He flies", "He jumps twice", "He takes the bus" }, "And then he climbs up the wall on the other side." },
				{ 0, "What does Sonic ride at the start of IceCap?", { "A snowboard", "A sled", "A penguin", "Skis" }, "He never gave it back, either." },
				{ 0, "How many tails does Tails have?", { "Two", "One", "Three", "Seven" }, "That's how he flies. Science!" },
				{ 0, "What's Tails' real name?", { "Miles Prower", "Max Power", "Milo Fox", "Tails Doll" }, "Say it out loud: miles per hour." },
				{ 0, "What kind of animal is Knuckles?", { "An echidna", "A hedgehog", "An anteater", "A fox" }, "The last one of his kind on that island." },
				{ 0, "What do people call my wonderful robots?", { "Badniks", "Goodniks", "Rustbuckets", "Ringbots" }, "BADniks. The nerve!" },
				{ 0, "What's inside a badnik?", { "A little animal", "A big battery", "A ring", "A tiny Robotnik" }, "Renewable energy! Nobody ever thanks me." },
				{ 0, "Which spheres do you collect in a special stage?", { "Blue ones", "Red ones", "Yellow ones", "Green ones" }, "And they turn red once you have them." },
				{ 0, "Which spheres end a special stage?", { "Red ones", "Blue ones", "White ones", "Yellow ones" }, "One touch, and out you go. My favorite color!" },
				{ 0, "How many rings is the first extra life worth?", { "100", "50", "20", "1,000" }, "There's another one at 200." },
				{ 0, "What's the name of Sonic's plane?", { "Tornado", "Hurricane", "Blue Blur", "Flying Battery" }, "I shot it down once. Good times." },
				{ 0, "What do I travel in?", { "The Egg Mobile", "The Egg Beater", "The Tornado", "A taxi" }, "Leather seats, cup holder, wrecking ball." },
				{ 0, "What's my space station called?", { "Death Egg", "Egg Star", "Moon Egg", "Eggland" }, "It fell down twice. That's not a pattern!" },
				{ 0, "Who can climb walls?", { "Knuckles", "Sonic", "Tails", "All three" }, "It's all in the fists." },
				{ 0, "What color does Sonic get when he turns super?", { "Gold", "Red", "Silver", "Purple" }, "And then he's impossible to talk to." },
				{ 0, "How do you get past THE barrel in Carnival Night?", { "Press Up and Down", "Jump on it a lot", "Spin dash into it", "Ask it nicely" }, "Took some people years. My greatest work!" },
				{ 0, "You get hurt without a shield. What happens to your rings?", { "They scatter", "They double", "They turn blue", "Nothing at all" }, "Finders keepers!" },
				{ 0, "What happens in Angel Island's first act?", { "The jungle burns", "It floods", "It snows", "The lights go out" }, "Fire from above. Worth every ring." },
				{ 0, "Which zone is on board of an airship?", { "Flying Battery", "Sky Sanctuary", "Launch Base", "Death Egg" }, "Please don't break it. Again." },
				{ 0, "Which of these is NOT an elemental shield?", { "Wind", "Flame", "Lightning", "Bubble" }, "Wind? That's just me, laughing." },
				{ 0, "Who takes the emeralds from Sonic at the very start?", { "Knuckles", "Me, Robotnik", "Tails", "An Egg Robo" }, "One uppercut. I was so proud." },
				{ 0, "What does a star post do?", { "It saves your place", "It gives a life", "It opens a shop", "It calls me" }, "I tried to ban them. Too popular." },

				// Not so easy
				{ 1, "How many rings do you need to turn super?", { "50", "100", "20", "7" }, "And all seven Chaos Emeralds." },
				{ 1, "How fast does Super Sonic use up his rings?", { "One each second", "Two each second", "Ten each minute", "Not at all" }, "So I only have to wait. Genius!" },
				{ 1, "What do seven Super Emeralds make of Sonic?", { "Hyper Sonic", "Mecha Sonic", "Ultra Sonic", "Metal Sonic" }, "He flashes in all colors. It hurts my eyes." },
				{ 1, "Which shield attracts rings?", { "Lightning", "Flame", "Bubble", "All of them" }, "Magnetism. I should've patented it." },
				{ 1, "Which shield lets Sonic jump again in mid-air?", { "Lightning", "Flame", "Bubble", "None of them" }, "The flame one dashes, the bubble one bounces." },
				{ 1, "What can Sonic do with the bubble shield?", { "Bounce", "Dash ahead", "Attract rings", "Freeze badniks" }, "And breathe under water, too." },
				{ 1, "What does the flame shield do in mid-air?", { "A fiery dash", "A second jump", "A big bounce", "A firework" }, "Straight ahead. Hopefully into a wall." },
				{ 1, "What happens to a lightning shield under water?", { "A flash, and it's gone", "It glows brighter", "It gets bigger", "It turns to ice" }, "Never mix my inventions with water." },
				{ 1, "What does Sonic do with his second jump, without any shield?", { "The Insta-Shield", "A backflip", "The Homing Attack", "He just falls" }, "Blink, and you'll miss it." },
				{ 1, "How many seconds can you go without air?", { "30", "20", "45", "60" }, "I made a very nice song for the last few." },
				{ 1, "At which number does the drowning countdown start?", { "5", "3", "9", "10" }, "The best countdown there is." },
				{ 1, "How long can an act take before it's Time Over?", { "10 minutes", "5 minutes", "15 minutes", "An hour" }, "9:59, and then it's lights out." },
				{ 1, "How many points give you an extra life?", { "50,000", "10,000", "25,000", "1,000,000" }, "And again with every 50,000 after that." },
				{ 1, "How many rings make stars appear above a star post?", { "20", "50", "10", "100" }, "Jump in there for a bonus stage." },
				{ 1, "Where do the stars above a star post take you?", { "To a bonus stage", "To a special stage", "To the next act", "To my office" }, "There are three of them." },
				{ 1, "What do you get for 50 rings in a special stage?", { "A continue", "An emerald", "A shield", "A handshake" }, "And extra lives at 100 and 200." },
				{ 1, "Where do Chaos Emeralds become Super Emeralds?", { "Hidden Palace", "Sky Sanctuary", "Lava Reef", "Death Egg" }, "Hidden! And still everybody finds it." },
				{ 1, "Where does Sonic have to fight Knuckles?", { "Hidden Palace", "Launch Base", "Angel Island", "Death Egg" }, "While I'm carrying off the big emerald. Hohoho!" },
				{ 1, "What powers my Death Egg in the end?", { "The Master Emerald", "Seven Chaos Emeralds", "Millions of rings", "Solar panels" }, "One emerald to power them all." },
				{ 1, "Where do ghosts come out when it gets dark?", { "Sandopolis", "Carnival Night", "Mushroom Hill", "Lava Reef" }, "In the pyramid. They were there before me!" },
				{ 1, "How do you get rid of Sandopolis' ghosts?", { "Turn on the light", "Jump on them", "Run in circles", "Give them rings" }, "Pull a handle, and they're just little things." },
				{ 1, "Where does summer turn into autumn?", { "Mushroom Hill", "Angel Island", "Marble Garden", "Sky Sanctuary" }, "I had a machine for that." },
				{ 1, "Where does gravity turn upside down?", { "Death Egg", "Flying Battery", "Carnival Night", "IceCap" }, "Good for my back." },
				{ 1, "What do you need to get to The Doomsday?", { "All Chaos Emeralds", "1,000 rings", "No deaths", "A ticket" }, "I hoped nobody would ever have them all." },
				{ 1, "Who's the last boss in Knuckles' own story?", { "Mecha Sonic", "Robotnik", "Big Arms", "Sonic" }, "I built him well. TOO well, maybe." },
				{ 1, "Who comes after Knuckles in his own story?", { "An Egg Robo", "Sonic", "Me, in person", "Metal Sonic" }, "My best student!" },
				{ 1, "Which zone does Knuckles skip in his own story?", { "Death Egg", "Sky Sanctuary", "Flying Battery", "Lava Reef" }, "He fights in the clouds instead." },
				{ 1, "What does A.I.R. stand for?", { "Angel Island Revisited", "Another Island Run", "All In Reverse", "Always Inflate Robotnik" }, "Whoever picked the last one is banned." },
				{ 1, "Who made Sonic 3 A.I.R.?", { "Eukaryot", "SEGA", "Doctor Robotnik", "Sonic Team" }, "Together with many contributors." },
				{ 1, "When did Sonic 3 come out?", { "1994", "1991", "1992", "1996" }, "And Sonic & Knuckles in the same year!" },
				{ 1, "What's on top of the Sonic & Knuckles cartridge?", { "A slot for another game", "A tiny Knuckles", "A battery", "A light" }, "Lock-On Technology!" },
				{ 1, "Sonic & Knuckles plus Sonic 2 makes...?", { "Knuckles in Sonic 2", "Sonic 4", "Nothing at all", "A mess" }, "He got into places nobody had seen." },
				{ 1, "Which of these zones is from Sonic 3?", { "Marble Garden", "Marble Zone", "Mystic Cave", "Star Light" }, "Marble Zone was in the first one." },
				{ 1, "Which of these is NOT from Sonic 3 & Knuckles?", { "Metropolis", "Hydrocity", "Sandopolis", "Lava Reef" }, "That was Sonic 2. I had a lovely factory there." },
				{ 1, "Who flies around Super Tails?", { "Little birds", "Little Egg Robos", "Butterflies", "Rings" }, "Flickies! They peck at my badniks." },
				{ 1, "How many hits do most of my big machines take?", { "8", "3", "12", "100" }, "One day I'll build one that takes 800." },
				{ 1, "How do you beat the stone guardian in Sandopolis?", { "Sink it in quicksand", "Hit it eight times", "Turn off the light", "Wait for the rain" }, "I carved it myself. Glug, glug." },
				{ 1, "What does Hyper Sonic's second jump do?", { "It flashes them all", "It makes rings", "It stops time", "It calls Tails" }, "Every badnik on the screen, gone! So rude." },
				{ 1, "How many zones does Competition mode have?", { "Five", "Three", "Seven", "Ten" }, "Azure Lake to Endless Mine." },
				{ 1, "How many acts does Sky Sanctuary have?", { "One", "Two", "Three", "None" }, "The rest of it fell down." },

				// For experts
				{ 2, "How many hits does Lava Reef's last machine take in the original?", { "14", "8", "10", "20" }, "A.I.R. has a setting for a bit less." },
				{ 2, "How many hits does the first act's boss mostly take?", { "6", "8", "4", "10" }, "They're on a budget." },
				{ 2, "What hurts my machine at the end of Lava Reef?", { "Its own spiky mines", "The lava", "A spin dash", "Loud music" }, "They drift back on the lava. I see it now." },
				{ 2, "How do you hurt the first boss of Death Egg's second act?", { "Flip the gravity", "Wait for daylight", "Steal its battery", "Duck a lot" }, "Then its own bombs fall on it. Who built that?!" },
				{ 2, "Which old machine does Mecha Sonic borrow first in Sky Sanctuary?", { "Green Hill's", "Metropolis'", "Chemical Plant's", "Labyrinth's" }, "With the wrecking ball. A classic!" },
				{ 2, "Which old machine does Mecha Sonic borrow second in Sky Sanctuary?", { "Metropolis'", "Green Hill's", "Emerald Hill's", "Casino Night's" }, "With inflatable copies of himself." },
				{ 2, "Who fights Big Arms when both games are locked on?", { "Knuckles", "Sonic", "Tails", "Nobody" }, "Sonic leaves Launch Base before that." },
				{ 2, "What's the perfect bonus in a special stage worth?", { "50,000 points", "10,000 points", "5,000 points", "100,000 points" }, "That's an extra life on its own!" },
				{ 2, "Where was Flying Battery supposed to come at first?", { "Before IceCap", "Before Hydrocity", "After Death Egg", "After Lava Reef" }, "That's why Sonic falls onto a snowy mountain." },
				{ 2, "Which game makes the big Blue Sphere game with Sonic & Knuckles?", { "Sonic 1", "Sonic 2", "Sonic 3", "Sonic Spinball" }, "Over 100 million stages. I counted them." },
				{ 2, "What does the screen say when a game doesn't lock on?", { "NO WAY!", "GAME OVER", "TRY AGAIN", "WRONG GAME" }, "With all of us standing around." },
				{ 2, "Which of these is NOT a Competition zone?", { "Crystal Lake", "Azure Lake", "Desert Palace", "Chrome Gadget" }, "Balloon Park and Endless Mine are the others." },
				{ 2, "How many birds fly around Super Tails?", { "Four", "Two", "Six", "Seven" }, "Four too many." },
				{ 2, "How many rings are on the snowboard run in IceCap?", { "50", "30", "100", "77" }, "There's an achievement for all of them." },
				{ 2, "How many rings does \"Attracted to shiny things\" want?", { "300", "100", "500", "999" }, "Without losing them. Ha! As if." },
				{ 2, "All fourteen emeralds are found. What does a giant ring give?", { "50 rings", "A special stage", "An extra life", "Nothing" }, "And it's still not enough for some." },
				{ 2, "20 rings at a star post. Which bonus stage is it?", { "Slot machine", "Glowing spheres", "Gumball machine", "It's random" }, "It only depends on your rings." },
				{ 2, "35 rings at a star post. Which bonus stage is it?", { "Glowing spheres", "Slot machine", "Gumball machine", "It's random" }, "With 50 rings, it's the gumball machine." },
				{ 2, "How many hits does the lumberjack in Mushroom Hill take?", { "6", "3", "8", "9" }, "Timber! Mind the logs." },
				{ 2, "Where does Knuckles' own story end?", { "Sky Sanctuary", "Hidden Palace", "Launch Base", "The Doomsday" }, "And then he gets a lift from Sonic." },
				{ 1, "How does Sonic get from Angel Island into Hydrocity?", { "The bridge collapses", "He takes the stairs", "In a submarine", "Tails drops him" }, "Knuckles pushed the button. Good boy!" },
				{ 1, "What do I try to get away with at the end of Death Egg?", { "The Master Emerald", "Your rings", "A Chaos Emerald", "Murder" }, "Finders keepers! It fits nicely in my arms." },
				{ 2, "How many rings do you have at the start of The Doomsday?", { "50", "0", "100", "7" }, "Catch more of them, or it's a long way down." },

				// Some more of all kinds
				{ 0, "What does a monitor with a shoe on it give you?", { "More speed", "A shield", "Ten rings", "Smelly feet" }, "As if he needed any more of that." },
				{ 0, "Which zone is full of water slides?", { "Hydrocity", "Death Egg", "IceCap", "Sandopolis" }, "A water park! And they don't even pay." },
				{ 0, "Which spring is stronger?", { "The red one", "The yellow one", "They're the same", "The one with my face" }, "Coming soon: the one with my face." },
				{ 0, "How many rings are in a ring monitor?", { "10", "5", "20", "50" }, "I always check if it's empty. It's not." },
				{ 0, "What color is the Master Emerald?", { "Green", "Red", "Blue", "White" }, "It goes so well with my coat." },
				{ 0, "What color are Sonic's shoes?", { "Red", "Blue", "Yellow", "Black" }, "With a white stripe. So last century." },
				{ 0, "Where can you bounce on giant mushrooms?", { "Mushroom Hill", "Marble Garden", "Lava Reef", "Launch Base" }, "The name was a hint." },
				{ 0, "What does the monitor with my face do?", { "It hurts you", "It gives a life", "It gives rings", "It tells a joke" }, "The most beautiful monitor of all!" },
				{ 0, "What can Tails do under water?", { "Swim", "Fly faster", "Breathe", "Nothing special" }, "He should have stayed there." },
				{ 0, "What do they call me in Japan?", { "Doctor Eggman", "Doctor Mustache", "Professor Egg", "Mister Robot" }, "I am the... well, you know the song." },
				{ 1, "What's my full name?", { "Dr. Ivo Robotnik", "Dr. Igor Robotnik", "Dr. Ivan Robotnik", "Dr. Robert Nik" }, "Only my mother calls me Ivo." },
				{ 1, "What does an invincibility monitor show?", { "Stars", "A shield", "My face", "A muscle" }, "20 seconds of pure annoyance." },
				{ 1, "What do blue spheres turn into when you touch them?", { "Red spheres", "Rings", "Yellow spheres", "Badniks" }, "Go all around a group, and you get rings." },
				{ 1, "What do spheres with a star on them do in special stages?", { "They bounce you back", "They give a life", "They end the stage", "They shine" }, "Bonk!" },
				{ 1, "Who catches Sonic after the final battle in space?", { "Tails", "Knuckles", "An Egg Robo", "Nobody" }, "With the Tornado. Perfect timing, sadly." },
				{ 1, "What rises back into the sky at the very end?", { "Angel Island", "The Death Egg", "Launch Base", "My mustache" }, "And I had to walk home." },
				{ 1, "How does Sonic get from Hydrocity up to Marble Garden?", { "On a geyser", "In a balloon", "With the Tornado", "On the stairs" }, "Whoosh! Up he goes." },
				{ 1, "Who carries Sonic from Marble Garden to Carnival Night?", { "Tails", "Knuckles", "A Flybot767", "A balloon" }, "That fox is stronger than he looks." },
				{ 1, "How does Sonic leave Carnival Night?", { "Out of a cannon", "On a train", "With a balloon", "Through the gate" }, "He didn't even stop at the gift shop." },
				{ 1, "What can Sonic do with speed shoes that he can't without?", { "Go even faster", "Walk on water", "Jump twice", "Fly" }, "For 20 seconds." },
				{ 1, "What crashes at the end of Launch Base?", { "The Death Egg", "The Tornado", "Flying Battery", "My web browser" }, "Right into a volcano. I'd just cleaned it!" },
				{ 1, "Where does Sonic fight Mecha Sonic?", { "Sky Sanctuary", "Launch Base", "Lava Reef", "Hidden Palace" }, "High above the clouds. Very stylish." },
				{ 1, "What makes Mecha Sonic so strong in Knuckles' last battle?", { "The Master Emerald", "Fresh batteries", "100 rings", "A good breakfast" }, "He just takes it! I'm so proud." },
				{ 1, "Which console was Sonic 3 made for?", { "Mega Drive / Genesis", "Master System", "Saturn", "Game Gear" }, "It does what others don't." },
				{ 1, "What fills up Sandopolis' second act?", { "Sand", "Water", "Lava", "Ghost slime" }, "And it only goes up. Hurry!" },
				{ 1, "Which zone has lava first, and blue crystals later?", { "Lava Reef", "Hidden Palace", "Death Egg", "Marble Garden" }, "I like the first half better." },
				{ 1, "Which zone starts in a cave and goes out into the snow?", { "IceCap", "Lava Reef", "Sandopolis", "Sky Sanctuary" }, "Bring a coat for the second act." },
				{ 1, "How many points is the first badnik in a row worth?", { "100", "10", "500", "1,000" }, "They're worth much more to me!" },
				{ 1, "When did the first Sonic game come out?", { "1991", "1989", "1993", "1995" }, "I was young and full of dreams." },
				{ 1, "In which game did Tails show up first?", { "Sonic 2", "Sonic 1", "Sonic 3", "Sonic CD" }, "One was bad enough." },
				{ 1, "In which game did Knuckles show up first?", { "Sonic 3", "Sonic 2", "Sonic 1", "Sonic CD" }, "He believed everything I said!" },
				{ 1, "Which move was new in Sonic 2?", { "The spin dash", "The Insta-Shield", "The glide", "The jump" }, "My life hasn't been the same since." },
				{ 1, "Which game does the drop dash come from?", { "Sonic Mania", "Sonic 2", "Sonic CD", "Sonic Spinball" }, "A.I.R. borrowed it." },
				{ 1, "Which game does the Super Peel-Out come from?", { "Sonic CD", "Sonic 1", "Sonic 2", "Sonic Mania" }, "Legs like a figure eight." },
				{ 1, "Who flies the Tornado on the way to Angel Island?", { "Tails", "Sonic", "Knuckles", "Autopilot" }, "Sonic just stands on top of it." },
				{ 1, "What does Sonic look like when he arrives on Angel Island?", { "Super Sonic", "Hyper Sonic", "Asleep", "Wet" }, "Not for long! Thank you, Knuckles." },
				{ 1, "What do my airships drop on Angel Island?", { "Bombs", "Badniks", "Rings", "Leaflets" }, "The leaflets were too expensive." },
				{ 1, "Which zone do I dig through with a big drill?", { "Marble Garden", "Lava Reef", "Sandopolis", "IceCap" }, "It makes the whole place shake." },
				{ 1, "Where can you ride on a spinning top?", { "Marble Garden", "Carnival Night", "Launch Base", "Flying Battery" }, "Up the walls, too. I get dizzy." },
				{ 1, "Where do you travel through tubes of light?", { "Death Egg", "Sky Sanctuary", "Launch Base", "Hydrocity" }, "Faster than my elevator." },
				{ 1, "Where do vines and zip lines take you right at the start?", { "Angel Island", "Sandopolis", "IceCap", "Launch Base" }, "Nature. I'll fix that." },
				{ 2, "How long can Tails fly before he gets tired?", { "8 seconds", "5 seconds", "15 seconds", "30 seconds" }, "I counted. Twice." },
				{ 2, "How long are you invincible with a monitor?", { "20 seconds", "10 seconds", "30 seconds", "A minute" }, "I go for a coffee during that." },
				{ 2, "What's inside a monitor with an S on it?", { "Super Sonic, and 50 rings", "Speed shoes", "A shield", "A sandwich" }, "You only find it with Debug Mode." },
				{ 2, "What happens when Hyper Knuckles glides into a wall?", { "A shock wave", "He sticks to it", "He falls over", "It opens" }, "All badniks on the screen are gone. Brute!" },
				{ 2, "How often does Sonic fight Mecha Sonic in Sky Sanctuary?", { "Three times", "Once", "Twice", "Five times" }, "Twice in old machines of mine." },
				{ 2, "In which game did Metal Sonic show up first?", { "Sonic CD", "Sonic 2", "Sonic 3", "Sonic Spinball" }, "He lost a race. We don't talk about it." },
				{ 2, "Which zone does Sonic & Knuckles start with on its own?", { "Mushroom Hill", "Angel Island", "Flying Battery", "Sandopolis" }, "The other half was in the other box." },
				{ 2, "What's the last zone of Sonic 3 on its own?", { "Launch Base", "IceCap", "Carnival Night", "Mushroom Hill" }, "I almost won there!" },
				{ 2, "What do you get for finishing an act at exactly 9:59?", { "100,000 points", "Nothing", "A Time Over", "50 rings" }, "Who plays like that?!" },
				{ 2, "How many points does a very long row of badniks bring for each?", { "10,000", "1,000", "5,000", "50,000" }, "That needs sixteen of them. SIXTEEN!" },
				{ 2, "Where can you ride in a spinning cup?", { "Launch Base", "Carnival Night", "Mushroom Hill", "Flying Battery" }, "It's an elevator. The tea is extra." },
				{ 2, "What do yellow spheres in special stages do?", { "They launch you far", "They give rings", "They slow you down", "They end the stage" }, "Look before you leap." },

				// All around the zones
				{ 0, "Which zone is covered in snow?", { "IceCap", "Sky Sanctuary", "Marble Garden", "Launch Base" }, "Bring a scarf. And a warm robot." },
				{ 0, "Which zone is one big amusement park?", { "Carnival Night", "Launch Base", "Death Egg", "Hydrocity" }, "I own it, so the rides are all dangerous." },
				{ 0, "Which zone has a pyramid in it?", { "Sandopolis", "Marble Garden", "Lava Reef", "Angel Island" }, "Watch out for the residents." },
				{ 0, "In which zone do you find lots of quicksand?", { "Sandopolis", "Lava Reef", "IceCap", "Mushroom Hill" }, "Take your time. It does, too." },
				{ 0, "Where did I build my rocket base?", { "Launch Base", "Hydrocity", "Mushroom Hill", "Sandopolis" }, "The name was my idea." },
				{ 0, "Which zone lies in ruins high above the clouds?", { "Sky Sanctuary", "Marble Garden", "Flying Battery", "IceCap" }, "The view is lovely. Don't look down!" },
				{ 0, "Which zone is out in space?", { "Death Egg", "Sky Sanctuary", "Launch Base", "Lava Reef" }, "No air, no neighbors. Perfect!" },
				{ 0, "Which zone is the hottest one?", { "Lava Reef", "IceCap", "Hydrocity", "Mushroom Hill" }, "I tried to get a sauna built there." },
				{ 1, "Who turns the lights off in Carnival Night?", { "Knuckles", "Me, Robotnik", "A Batbot", "Nobody" }, "He found the big switch. I was so proud." },
				{ 1, "Where can Sonic run on top of the water?", { "Hydrocity", "Launch Base", "Angel Island", "Carnival Night" }, "Physics! That hedgehog should read about it." },
				{ 1, "Where does a huge wall try to squash Sonic?", { "Hydrocity", "Marble Garden", "IceCap", "Sky Sanctuary" }, "So close! So very close!" },
				{ 1, "Where do I stir up a whirlpool to catch Sonic?", { "Hydrocity", "Launch Base", "Carnival Night", "Angel Island" }, "Round and round he goes. Hohoho!" },
				{ 1, "In which zone can a machine freeze you solid?", { "IceCap", "Launch Base", "Flying Battery", "Death Egg" }, "Hedgehog on ice. My favorite dessert." },
				{ 1, "Which zone is full of old ruins, and shaken by earthquakes?", { "Marble Garden", "Sandopolis", "Sky Sanctuary", "Lava Reef" }, "It's my drill. The neighbors complain." },
				{ 1, "How does Sonic get into Flying Battery?", { "He hops on as it flies by", "He buys a ticket", "The Tornado lands on it", "Through a teleporter" }, "No boarding pass! Unbelievable." },
				{ 1, "How does Sonic get from Hidden Palace up to Sky Sanctuary?", { "With a teleporter", "On a geyser", "With the Tornado", "By elevator" }, "They had teleporters all along?!" },
				{ 1, "Who shows Sonic the way out of Hidden Palace?", { "Knuckles", "Tails", "An Egg Robo", "A sign" }, "First he fights, then he guides. Make up your mind!" },
				{ 1, "Who can NOT race in Competition mode?", { "Me, Robotnik", "Sonic", "Tails", "Knuckles" }, "An outrage! I would've won!" },
				{ 1, "Who is allowed into The Doomsday?", { "Super and Hyper Sonic", "Anyone who's fast", "Only Tails", "Knuckles" }, "I had a dress code. He had one, too. Gold!" },
				{ 1, "What fires Sonic out of Carnival Night, over to IceCap?", { "A giant cannon", "A giant spring", "A catapult", "My boot" }, "He lands in the snow, on his feet. Hmph!" },
				{ 2, "What takes off again while Sonic is in Lava Reef?", { "The Death Egg", "Flying Battery", "Angel Island", "The Tornado" }, "Up, up and away!" },
				{ 2, "How many laps is a race in Competition mode?", { "Five", "Three", "Ten", "One" }, "Enough to get dizzy." },
				{ 2, "How many zones of Sonic's trip come before Launch Base?", { "Five", "Four", "Six", "Seven" }, "Island, water, ruins, carnival, snow. That's five!" },
				{ 2, "How many S3&K zones start with an L?", { "Two", "One", "Three", "None" }, "Launch Base and Lava Reef." },
				{ 2, "Which zone comes right after Sandopolis?", { "Lava Reef", "Flying Battery", "Hidden Palace", "Mushroom Hill" }, "From the frying pan into the lava." }
			};
			const int NUM_TEXTS = (int)(sizeof(TEXTS) / sizeof(TEXTS[0]));

			const Text GAGS[] =
			{
				{ 1, "Who is the greatest genius of all time?", { "Doctor Robotnik", "You, Doctor!", "The host", "The one in the machine" }, "All of them are right! Hohoho!" },
				{ 1, "How would you describe my mustache?", { "Magnificent", "Majestic", "A work of art", "Aerodynamic" }, "Correct! It took me 20 years." },
				{ 1, "What do you think of this quiz?", { "I love it", "Best show ever", "Please never stop", "11 out of 10" }, "The audience agrees!" },
				{ 1, "Which one is my best side?", { "The left one", "The right one", "The front", "All of them" }, "Correct. There's a lot of it, too." },
				{ 1, "Why did all my plans fail?", { "Bad luck", "The hedgehog cheated", "The weather", "They didn't!" }, "Exactly! It was never my fault." },
				{ 1, "What's my IQ?", { "300", "Over 300", "Too high to measure", "Yes" }, "See? It wasn't that hard." },
				{ 1, "What am I going to do tonight?", { "Conquer the world", "Build a new robot", "Polish the Egg Mobile", "Practice my laugh" }, "Correct. It's a long night." },
				{ 1, "Which song of this show is the best one?", { "The one about me", "All of them", "Can I have the CD?", "I'm dancing right now" }, "I hum it in the shower, you know." },
				{ 1, "Why do I ask so many math questions?", { "Because you're a genius", "To make me cry", "Numbers fear you", "It's educational" }, "Five plus five is ME!" },
				{ 1, "What would make this studio even better?", { "A statue of you", "More pie", "A bigger logo", "Nothing. It's perfect" }, "I'm writing all of that down." }
			};
			const int NUM_GAGS = (int)(sizeof(GAGS) / sizeof(GAGS[0]));

			// These have a right answer, but it's not the one that comes to mind first
			const Text TRICKS[] =
			{
				{ 1, "I have ten badniks. All but three get smashed. How many are left?", { "Three", "Seven", "Ten", "None" }, "ALL BUT three! Listen, rodent!" },
				{ 1, "In a race, you pass the one in second place. What place are you in?", { "Second", "First", "Third", "Last" }, "You passed the second one, not the first!" },
				{ 1, "Some months have 31 days. How many have 28?", { "All twelve", "One", "None", "Four" }, "All of them do. Some just go on." },
				{ 1, "What's heavier: a ton of rings or a ton of feathers?", { "They weigh the same", "The rings", "The feathers", "My mustache" }, "A ton is a ton is a ton." },
				{ 2, "Divide 30 by one half, then add 10. What do you get?", { "70", "25", "40", "15" }, "BY one half, not IN half. Hohoho!" },
				{ 1, "How often can you take 10 rings away from 100 rings?", { "Once", "Ten times", "Nine times", "Never" }, "After that it's only 90 rings!" },
				{ 1, "My electric train goes north, the wind blows south. Where does its smoke go?", { "There is no smoke", "South", "North", "Straight up" }, "It's ELECTRIC! Zero emissions, full evil." },
				{ 1, "What comes once in a minute, twice in a moment, but never in an hour?", { "The letter M", "A ring", "My laugh", "A badnik" }, "Not everything is about time!" },
				{ 1, "What's the last word of this question?", { "Question", "Robotnik", "Word", "Pie" }, "It was right in front of you." },
				{ 2, "How many words does this question have?", { "Seven", "Six", "Eight", "Five" }, "How-many-words-does-this-question-have. Seven!" },
				{ 1, "Which one of these is spelled wrong?", { "Robotnick", "Robotnik", "Echidna", "Hedgehog" }, "People get my name wrong ALL the time." },
				{ 1, "Three of these answers are pie. Which one isn't?", { "3.41", "3.14", "Cherry", "Blueberry" }, "Pi, pie, who cares. It flies!" },
				{ 1, "Quick, pick the WRONG one: how much is 2 + 2?", { "5", "4", "2 x 2", "8 / 2" }, "I said the WRONG one. So wrong is right." },
				{ 1, "Which of these is NOT not a zone?", { "Hydrocity", "Hydropolis", "Aqua Town", "Water World" }, "Not not means it IS one. Not not fun!" },
				{ 1, "A plane crashes right between two zones. Where do you bury the survivors?", { "Nowhere, they're alive", "In the first zone", "In the second zone", "Half and half" }, "SURVIVORS! They're a bit upset now." },
				{ 1, "Sonic has 50 rings and drops all of them. He catches 20. How many did he drop?", { "50", "30", "20", "70" }, "I asked how many he DROPPED." },
				{ 2, "It takes 5 robots 5 minutes for 5 badniks. How long do 100 need for 100?", { "5 minutes", "100 minutes", "20 minutes", "500 minutes" }, "Each one needs five minutes for his badnik." },
				{ 2, "The slime doubles each day. Day 30: the lake is full. When was it half full?", { "On day 29", "On day 15", "On day 10", "On day 28" }, "One day earlier. It DOUBLES!" },
				{ 2, "A pie and a plate cost 110 rings. The pie costs 100 more. And the plate?", { "5 rings", "10 rings", "100 rings", "15 rings" }, "105 and 5! Everybody says ten. Hohoho!" },
				{ 2, "What's twice in Knuckles, once in Tails, and never in Robotnik?", { "Nothing at all", "The letter K", "The letter L", "The letter S" }, "K? L? S? Not one of them fits. I made that up!" },
				{ 1, "Which one is the odd one out?", { "Ring", "Badnik", "Egg Robo", "Mecha Sonic" }, "The others are all MINE. For now." },
				{ 1, "How many tails do Sonic, Tails and Knuckles have, all together?", { "Four", "Two", "Three", "Five" }, "Sonic and Knuckles have one, too!" },
				{ 1, "I'm holding three pies. I throw two. How many pies did I have?", { "Three", "One", "Two", "Five" }, "HAD. I'm a grammar villain, too." },
				{ 1, "Which color is the BLUE sphere after you have touched it?", { "Red", "Blue", "Yellow", "Gone" }, "And don't touch it again!" },
				{ 2, "Which word gets shorter when you add two letters to it?", { "Short", "Long", "Ring", "Tiny" }, "Short, and with E and R: shorter!" }
			};
			const int NUM_TRICKS = (int)(sizeof(TRICKS) / sizeof(TRICKS[0]));

			// As they come in the game
			struct Zone
			{
				const char* mName;
				uint8_t mMusic[2];
				uint8_t mNumber;		// As the game counts them, for the pictures; 0xff for none
			};
			const Zone ZONES[] =
			{
				{ "Angel Island",	{ 0x01, 0x02 }, 0 },
				{ "Hydrocity",		{ 0x03, 0x04 }, 1 },
				{ "Marble Garden",	{ 0x05, 0x06 }, 2 },
				{ "Carnival Night",	{ 0x07, 0x08 }, 3 },
				{ "IceCap",			{ 0x0b, 0x0c }, 5 },
				{ "Launch Base",	{ 0x0d, 0x0e }, 6 },
				{ "Mushroom Hill",	{ 0x0f, 0x10 }, 7 },
				{ "Flying Battery",	{ 0x09, 0x0a }, 4 },
				{ "Sandopolis",		{ 0x11, 0x12 }, 8 },
				{ "Lava Reef",		{ 0x13, 0x14 }, 9 },
				{ "Sky Sanctuary",	{ 0x15, 0x15 }, 10 },
				{ "Death Egg",		{ 0x16, 0x17 }, 11 },
				{ "The Doomsday",	{ 0x1a, 0x1a }, 0xff },
				{ "Azure Lake",		{ 0x20, 0x20 }, 0xff },
				{ "Balloon Park",	{ 0x21, 0x21 }, 0xff },
				{ "Desert Palace",	{ 0x22, 0x22 }, 0xff },
				{ "Chrome Gadget",	{ 0x23, 0x23 }, 0xff },
				{ "Endless Mine",	{ 0x24, 0x24 }, 0xff }
			};
			const int NUM_PLACES = 12;			// With a picture
			const int NUM_ZONES = 18;
			const int NUM_IN_ORDER = 10;		// Up to Lava Reef: what's next after that is a matter of opinion

			struct Sound
			{
				uint8_t mNumber;
				const char* mName;
				const char* mNote;
			};
			const Sound SOUNDS[] =
			{
				{ 0x33, "Collecting a ring", "The sweetest sound in the world. MINE!" },
				{ 0xb9, "Losing all rings", "And this is the second sweetest." },
				{ 0x62, "A jump", "You hear that a thousand times each day." },
				{ 0xab, "Charging a spin dash", "I hear it in my nightmares." },
				{ 0xb1, "A spring", "Boing! Who keeps putting them there?" },
				{ 0x36, "Braking hard", "Those poor shoes." },
				{ 0x39, "A splash", "He hates it. I love it." },
				{ 0x3e, "Getting a flame shield", "Keep away from the curtains." },
				{ 0x3f, "Getting a bubble shield", "A bath would be good for that hedgehog." },
				{ 0x41, "Getting a lightning shield", "My electricity bill!" },
				{ 0x9f, "Turning super", "Oh no. Oh no, no, no." },
				{ 0xa9, "The warning under water", "Better get some air!" },
				{ 0x37, "Landing on spikes", "Ouch. Hohoho!" },
				{ 0x59, "The ground collapsing", "Run! Or don't." },
				{ 0x35, "Losing a life", "Music to my ears." },
				{ 0x38, "Swallowing an air bubble", "Gulp." },
				{ 0x3d, "Smashing a badnik", "That was somebody's favorite badnik. Mine!" },
				{ 0x42, "The Insta-Shield", "A very short one." },
				{ 0x43, "The flame shield's dash", "Whoosh! Mind the wallpaper." },
				{ 0x44, "The bubble shield's bounce", "Like a very wet ball." },
				{ 0x45, "The lightning shield's jump", "Bzzzt!" },
				{ 0x63, "Passing a star post", "Ding! And he comes back again and again." },
				{ 0x65, "Touching a blue sphere", "In your dreams, too? Good." },
				{ 0x6e, "Hitting a big machine", "Do you know what that costs?!" },
				{ 0xb0, "The points at the end", "Ka-ching! That should be MY sound." },
				{ 0xb3, "Jumping into a giant ring", "Off to the emeralds. Hmph!" },
				{ 0xb6, "Letting go of a spin dash", "Out of the way!" },
				{ 0x77, "A balloon in Carnival Night", "Pop! And there goes the decoration." },
				{ 0xaa, "Bouncing off a round bumper", "Ping! Pong! Hohoho!" },
				{ 0x7f, "IceCap's freezing machine", "Chilled hedgehog, coming right up." },
				{ 0x86, "A Flybot's alarm", "He has seen you. I taught him to be loud." },
				{ 0x87, "Bouncing on a big mushroom", "It's not a trampoline! Have some respect." },
				{ 0x79, "A badnik's lightning", "Sparkle does that. And my toaster." },
				{ 0x6a, "Leaving a special stage", "Did you touch a red one? Hohoho!" },
				{ 0xb7, "The slot machine's reels", "Three of my faces, please!" },
				{ 0xb4, "A big explosion", "I didn't do it. This time." },
				{ 0x73, "A teleporter", "Handy! Until your shoes arrive first." },
				{ 0x68, "A perfect special stage", "Every single ring? Show-off." },
				{ 0x83, "A bridge falling apart", "I said it needed repairs." },
				{ 0x8b, "An axe in a tree", "My lumberjack takes no breaks." },
				{ 0x5d, "Something heavy landing", "That was NOT me sitting down." },
				{ 0x81, "Being shot out of a tube", "Please keep your quills inside." },
				{ 0x8f, "A heavy stone door", "Slam! Hope you're on the right side." },
				{ 0x97, "A badnik blowing hard", "Cluckoid. He had onions." }
			};
			const int NUM_SOUNDS = (int)(sizeof(SOUNDS) / sizeof(SOUNDS[0]));

			// Music that isn't from a zone
			const Sound SONGS[] =
			{
				{ 0x18, "At the first act's boss", "Short and mean, like my badniks." },
				{ 0x19, "At the second act's boss", "My theme! The best one of all." },
				{ 0x1b, "In the glowing spheres bonus", "Up, up, up! Until it's all gone." },
				{ 0x1c, "In the special stages", "And it only gets faster." },
				{ 0x1d, "In the slot machine bonus", "The house always wins. Usually." },
				{ 0x1e, "In the gumball machine bonus", "Don't chew it." },
				{ 0x1f, "When Knuckles shows up", "My favorite red fool." },
				{ 0x25, "On the title screen", "You've heard that one before!" },
				{ 0x27, "At the Game Over", "I know every note of it by heart." },
				{ 0x28, "On the Continue screen", "Please say no." },
				{ 0x29, "When an act is done", "I turn the volume down for that one." },
				{ 0x2b, "When you get an emerald", "One less for me." },
				{ 0x2c, "While you're invincible", "20 seconds can be so long." },
				{ 0x2d, "In the Competition menu", "Hardly anyone goes there. A pity!" },
				{ 0x2f, "Where you choose a save", "I tried to delete them all." },
				{ 0x30, "While Big Arms attacks", "He gives the best hugs." },
				{ 0x31, "When the air runs out", "5... 4... 3... 2... Hohoho!" },
				{ 0x2a, "When you get an extra life", "As if one hedgehog wasn't enough!" },
				{ 0x26, "In the credits", "They wrote my name way too small." }
			};
			const int NUM_SONGS = (int)(sizeof(SONGS) / sizeof(SONGS[0]));

			Question fromText(const Text& text, Kind kind, int index)
			{
				Question question;
				question.mKind = kind;
				question.mSubject = index;
				question.mDifficulty = text.mDifficulty;
				question.mText = text.mText;
				for (int k = 0; k < Question::NUM_ANSWERS; ++k)
					question.mAnswers[k] = text.mAnswers[k];
				question.mCorrect = (kind == Kind::GAG) ? -1 : 0;		// All of them, or the first one
				question.mNote = text.mNote;
				return question;
			}

			void shuffleAnswers(Question& question, Random& random)
			{
				for (int k = Question::NUM_ANSWERS - 1; k > 0; --k)
				{
					const int other = random.get(k + 1);
					std::swap(question.mAnswers[k], question.mAnswers[other]);
					if (question.mCorrect == k)
						question.mCorrect = other;
					else if (question.mCorrect == other)
						question.mCorrect = k;
				}
			}

			// Three wrong answers that are all different, and different from the right one
			template<typename GET>
			void addWrongAnswers(Question& question, Random& random, int count, const GET& getName)
			{
				for (int k = 1; k < Question::NUM_ANSWERS; )
				{
					const std::string name = getName(random.get(count));
					if (std::find(question.mAnswers, question.mAnswers + k, name) == question.mAnswers + k)
						question.mAnswers[k++] = name;
				}
			}

			int findZone(uint8_t number)
			{
				for (int k = 0; k < NUM_PLACES; ++k)
				{
					if (ZONES[k].mNumber == number)
						return k;
				}
				return 0;
			}

			// The text for what's in the numbers, with the mistakes one can make as wrong answers. The right one is first in there
			void setNumbers(Question& question, Random& random, std::initializer_list<int> values, const char* format = "%d")
			{
				int numbers[Question::NUM_ANSWERS];
				int count = 0;
				for (const int value : values)
				{
					if (count < Question::NUM_ANSWERS && value >= 0 && std::find(numbers, numbers + count, value) == numbers + count)
						numbers[count++] = value;
				}
				static const int OFFSETS[8] = { 10, -10, 1, -1, 2, -2, 20, 5 };
				for (int tries = 0; count < Question::NUM_ANSWERS; ++tries)
				{
					const int value = numbers[0] + ((tries < 20) ? OFFSETS[random.get(8)] : tries);
					if (value >= 0 && std::find(numbers, numbers + count, value) == numbers + count)
						numbers[count++] = value;
				}
				for (int k = 0; k < Question::NUM_ANSWERS; ++k)
				{
					char text[32];
					snprintf(text, sizeof(text), format, numbers[k]);
					question.mAnswers[k] = text;
				}
			}

			void makeMath(Question& question, Random& random, int difficulty)
			{
				char text[128];
				const auto number = [&](int from, int to) { return from + random.get(to - from + 1); };
				const int what = (difficulty == 0) ? random.get(4) : (difficulty == 1) ? 2 + random.get(8) : 6 + random.get(10);
				switch (what)
				{
					case 0:
					{
						const int rings = number(11, 79), monitors = number(2, 6);
						snprintf(text, sizeof(text), "You have %d rings, and break %d ring monitors. How many now?", rings, monitors);
						setNumbers(question, random, { rings + monitors * 10, rings + monitors, rings + monitors * 5, rings + (monitors + 1) * 10 });
						question.mNote = "Ten in each of them. And they're all mine!";
						break;
					}
					case 1:
					{
						const int a = number(14, 69), b = number(13, 59);
						snprintf(text, sizeof(text), "Warming up! How much is %d + %d?", a, b);
						setNumbers(question, random, { a + b, a + b + 10, a + b - 10, a + b + 1 });
						question.mNote = "My calculator says so, too. I am the calculator.";
						break;
					}
					case 2:
					{
						const int a = number(6, 9), b = number(6, 12);
						snprintf(text, sizeof(text), "%d robots with %d screws each. How many screws do I need?", a, b);
						setNumbers(question, random, { a * b, a * b + a, a * b - b, a + b });
						question.mNote = "And then there's always one left over. Scary!";
						break;
					}
					case 3:
					{
						const int a = number(120, 200), b = number(35, 99);
						snprintf(text, sizeof(text), "%d badniks. A hedgehog smashes %d of them. How many are left?", a, b);
						setNumbers(question, random, { a - b, a - b + 10, a - b - 10, a + b });
						question.mNote = "Do you know how long it takes to build ONE?!";
						break;
					}
					case 4:
					{
						// 50 rings at the least, and one of them each second
						const int rings = number(100, 180), seconds = number(65, 95);
						snprintf(text, sizeof(text), "Super with %d rings. How many are left after 1 minute and %d seconds?", rings, seconds - 60);
						setNumbers(question, random, { rings - seconds, rings - (seconds - 60) - 50, rings - seconds + 10, rings - (seconds - 60) });
						question.mNote = "One each second, " + std::to_string(seconds) + " seconds. And then: ouch!";
						break;
					}
					case 5:
					{
						static const int POINTS[6] = { 0, 100, 300, 800, 1800, 2800 };
						const int badniks = number(3, 5);
						snprintf(text, sizeof(text), "You smash %d badniks in one go, without landing. How many points is that?", badniks);
						setNumbers(question, random, { POINTS[badniks], badniks * 100, POINTS[badniks - 1], badniks * 500 });
						question.mNote = (badniks == 3) ? "100, 200 and 500." : (badniks == 4) ? "100, 200, 500 and 1,000." : "100, 200, 500, and then 1,000 each.";
						break;
					}
					case 6:
					{
						// First the multiplication!
						const int a = number(3, 9), b = number(3, 9), c = number(3, 9), d = number(1, 9);
						snprintf(text, sizeof(text), "How much is %d + %d x %d - %d?", a, b, c, d);
						setNumbers(question, random, { a + b * c - d, (a + b) * c - d, a + b * c + d, std::abs(a + b * (c - d)) });
						question.mNote = "First " + std::to_string(b) + " x " + std::to_string(c) + ". Did you go from left to right? Hohoho!";
						break;
					}
					case 7:
					{
						const int percent = number(1, 4) * 5 + 10, total = number(6, 15) * 20;
						snprintf(text, sizeof(text), "%d badniks, and %d%% of them get smashed. How many are left?", total, percent);
						setNumbers(question, random, { total - total * percent / 100, total * percent / 100, total - percent, total - total * percent / 100 + 10 });
						question.mNote = std::to_string(total * percent / 100) + " of them are gone. I knew them all by name.";
						break;
					}
					case 8:
					{
						const int from = number(61, 200), needed = number(61, 340);
						const int until = from + needed;
						snprintf(text, sizeof(text), "Act 1 took you %d:%02d. With act 2 it's %d:%02d. How long was act 2?", from / 60, from % 60, until / 60, until % 60);
						question.mAnswers[0] = std::to_string(needed / 60) + ":" + std::to_string(needed % 60 + 100).substr(1);
						const int others[3] = { needed + 60, needed - 60, needed + 10 };
						for (int k = 0; k < 3; ++k)
							question.mAnswers[k + 1] = std::to_string(others[k] / 60) + ":" + std::to_string(others[k] % 60 + 100).substr(1);
						question.mNote = "A minute has 60 seconds. I tried to change that.";
						break;
					}
					case 9:
					{
						const int start = number(1, 9), step = number(2, 5);
						int row[6] = { start };
						for (int k = 1; k < 6; ++k)
							row[k] = row[k - 1] + step * k;
						snprintf(text, sizeof(text), "What comes next? %d, %d, %d, %d, %d...", row[0], row[1], row[2], row[3], row[4]);
						setNumbers(question, random, { row[5], row[4] + step * 4, row[5] + step, row[4] * 2 });
						question.mNote = "Always " + std::to_string(step) + " more than the step before.";
						break;
					}
					case 10:
					{
						const int a = number(12, 29), b = number(12, 29);
						snprintf(text, sizeof(text), "No paper, no calculator: how much is %d x %d?", a, b);
						setNumbers(question, random, { a * b, a * b + 10, a * b - a, (a / 10) * (b / 10) * 100 + (a % 10) * (b % 10) });
						question.mNote = "I did that one in my sleep. Snoring.";
						break;
					}
					case 11:
					{
						// He needs both kinds
						const int legs = number(3, 9), wheels = number(3, 9);
						snprintf(text, sizeof(text), "%d badniks, %d feet: some have 2, some have 4. How many have 4?", legs + wheels, legs * 2 + wheels * 4);
						setNumbers(question, random, { wheels, legs, wheels + 1, wheels - 1 });
						question.mNote = std::to_string(legs) + " with two, " + std::to_string(wheels) + " with four. Socks cost a fortune!";
						break;
					}
					case 12:
					{
						const int a = number(2, 5), first = number(2, 6);
						int row[6] = { first };
						for (int k = 1; k < 6; ++k)
							row[k] = row[k - 1] * 2 + (k % 2 ? a : -a);
						snprintf(text, sizeof(text), "What comes next? %d, %d, %d, %d, %d...", row[0], row[1], row[2], row[3], row[4]);
						setNumbers(question, random, { row[5], row[4] * 2 - a, row[4] * 2, row[4] + row[3] });
						question.mNote = "Times two, plus " + std::to_string(a) + ". Times two, minus " + std::to_string(a) + ". Obviously.";
						break;
					}
					case 13:
					{
						const int minutes = number(2, 9) * 5, speed = number(3, 9) * 120;
						snprintf(text, sizeof(text), "My airship does %d km an hour. How far does it get in %d minutes?", speed, minutes);
						setNumbers(question, random, { speed * minutes / 60, speed * minutes / 60 + speed / 12, speed / minutes, speed * minutes / 100 }, "%d km");
						question.mNote = "And it's still late. Blame the hedgehog.";
						break;
					}
					case 14:
					{
						const int x = number(4, 15), a = number(3, 9), b = number(11, 39);
						snprintf(text, sizeof(text), "%d times my secret number, plus %d, is %d. What's my number?", a, b, a * x + b);
						setNumbers(question, random, { x, x + 1, x - 1, (a * x + b) / a });
						question.mNote = "Now I need a new secret number. Thanks a lot.";
						break;
					}
					default:
					{
						const int a = number(3, 8), b = number(2, 5);
						const int before = a * b * number(2, 6);
						snprintf(text, sizeof(text), "I give 1/%d of my %d rings away, then 1/%d of the rest. How many do I keep?", a, before * a, b);
						const int rest = before * (a - 1);
						setNumbers(question, random, { rest - rest / b, rest, before * a - before - before * a / b, rest / b });
						question.mNote = "Give rings away? ME? That's the real trick here.";
						break;
					}
				}
				question.mText = text;
				uint32_t hash = 5381;
				for (const char character : question.mText)
					hash = hash * 33 + (uint8_t)character;
				question.mSubject = (int)(hash & 0xffffff);
			}

			// One badnik from the zone, and three who aren't. Mecha Sonic and the Egg Robos aren't really at home anywhere
			void setResidents(Question& question, Random& random, int zone, int resident)
			{
				question.mAnswers[0] = badniks::getInfo(resident).mName;
				question.mNote = badniks::getInfo(resident).mNote;
				addWrongAnswers(question, random, badniks::NUM_BADNIKS - 1, [&](int index)
				{
					const badniks::Info& other = badniks::getInfo(index);
					return (other.mZone == zone || other.mZone == 10) ? question.mAnswers[0] : std::string(other.mName);
				});
			}

			int pickResident(Random& random, int zone)			// Any zone if -1
			{
				while (true)
				{
					const int index = random.get(badniks::NUM_BADNIKS - 1);
					const int home = badniks::getInfo(index).mZone;
					if (home != 10 && (zone < 0 || home == zone))
						return index;
				}
			}

			Question makeQuestion(Kind kind, Random& random, int difficulty)
			{
				Question question;
				question.mKind = kind;
				question.mDifficulty = difficulty;
				const auto getZone = [](int index) { return std::string(ZONES[index].mName); };
				switch (kind)
				{
					case Kind::BADNIK:
					case Kind::SHADOW:
					{
						question.mSubject = random.get(badniks::NUM_BADNIKS);
						question.mText = (kind == Kind::SHADOW) ? "Somebody's hiding in the dark. Who is it?" : "One of my beautiful badniks! What's its name?";
						question.mAnswers[0] = badniks::getInfo(question.mSubject).mName;
						question.mNote = badniks::getInfo(question.mSubject).mNote;
						addWrongAnswers(question, random, badniks::NUM_BADNIKS, [](int index) { return std::string(badniks::getInfo(index).mName); });
						break;
					}
					case Kind::HOME:
					{
						do
						{
							question.mSubject = random.get(badniks::NUM_BADNIKS);
						}
						while (badniks::getInfo(question.mSubject).mZone == 10);		// Those aren't really at home in Sky Sanctuary
						const badniks::Info& info = badniks::getInfo(question.mSubject);
						question.mText = std::string("Where did I send ") + info.mName + "?";
						question.mAnswers[0] = ZONES[findZone(info.mZone)].mName;
						question.mNote = info.mNote;
						addWrongAnswers(question, random, NUM_PLACES, getZone);
						break;
					}
					case Kind::MUSIC:
					{
						const int zone = random.get((difficulty == 0) ? 6 : (difficulty == 1) ? 12 : NUM_ZONES);
						const int act = random.get(2);
						question.mSubject = ZONES[zone].mMusic[act];
						question.mText = "Listen! Where does this music play?";
						question.mAnswers[0] = ZONES[zone].mName;
						question.mNote = std::string("It's from ") + ZONES[zone].mName + ((ZONES[zone].mMusic[0] == ZONES[zone].mMusic[1]) ? "." : (act == 0) ? ", act 1." : ", act 2.");
						addWrongAnswers(question, random, NUM_ZONES, getZone);
						break;
					}
					case Kind::SOUND:
					{
						const int index = random.get(NUM_SOUNDS);
						question.mSubject = SOUNDS[index].mNumber;
						question.mText = "Pay attention! What did that sound like?";
						question.mAnswers[0] = SOUNDS[index].mName;
						question.mNote = SOUNDS[index].mNote;
						addWrongAnswers(question, random, NUM_SOUNDS, [](int other) { return std::string(SOUNDS[other].mName); });
						break;
					}
					case Kind::SONG:
					{
						const int index = random.get(NUM_SONGS);
						question.mSubject = SONGS[index].mNumber;
						question.mText = "Listen! When do you hear this?";
						question.mAnswers[0] = SONGS[index].mName;
						question.mNote = SONGS[index].mNote;
						addWrongAnswers(question, random, NUM_SONGS, [](int other) { return std::string(SONGS[other].mName); });
						break;
					}
					case Kind::CLUE:
					{
						question.mSubject = random.get(badniks::NUM_BADNIKS);
						const badniks::Info& info = badniks::getInfo(question.mSubject);
						question.mText = std::string("\"") + info.mNote + "\" Who is it?";
						question.mAnswers[0] = info.mName;
						question.mNote = std::string("That's ") + info.mName + ", from " + ZONES[findZone(info.mZone)].mName + "!";
						addWrongAnswers(question, random, badniks::NUM_BADNIKS, [](int index) { return std::string(badniks::getInfo(index).mName); });
						break;
					}
					case Kind::RESIDENT:
					{
						// One from there, and three who aren't
						do
						{
							question.mSubject = random.get(badniks::NUM_BADNIKS);
						}
						while (badniks::getInfo(question.mSubject).mZone == 10);
						const badniks::Info& info = badniks::getInfo(question.mSubject);
						question.mText = std::string("Which badnik lives in ") + ZONES[findZone(info.mZone)].mName + "?";
						question.mAnswers[0] = info.mName;
						question.mNote = info.mNote;
						addWrongAnswers(question, random, badniks::NUM_BADNIKS - 1, [&](int index)
						{
							const badniks::Info& other = badniks::getInfo(index);
							return (other.mZone == info.mZone || other.mZone == 10) ? question.mAnswers[0] : std::string(other.mName);
						});
						break;
					}
					case Kind::MATH:
						makeMath(question, random, difficulty);
						break;
					case Kind::TRICK:
						question = fromText(TRICKS[random.get(NUM_TRICKS)], kind, 0);
						for (int k = 0; k < NUM_TRICKS; ++k)
						{
							if (question.mText == TRICKS[k].mText)
								question.mSubject = k;
						}
						break;
					case Kind::ACT:
					{
						// The ones with a song for each act
						const int zone = random.get(10);
						const int act = random.get(3);
						int other = zone;
						while (other == zone)
							other = random.get(12);
						const std::string name = ZONES[zone].mName;
						question.mSubject = (act < 2) ? ZONES[zone].mMusic[act] : ZONES[other].mMusic[random.get(2)];
						question.mSubject |= zone << 8;
						question.mText = "Is that " + name + "? And if it is, which act?";
						const std::string answers[4] = { "Act 1", "Act 2", "That's another zone!", "That's no zone at all" };
						question.mAnswers[0] = answers[act];
						for (int k = 0, count = 1; k < 4; ++k)
						{
							if (k != act)
								question.mAnswers[count++] = answers[k];
						}
						question.mNote = (act < 2) ? ("It's " + name + ", act " + std::to_string(act + 1) + ".") : (std::string("That was ") + ZONES[other].mName + "! Hohoho!");
						break;
					}
					case Kind::NEXT_MUSIC:
					case Kind::NEXT_PLACE:
					{
						const int zone = random.get(NUM_IN_ORDER - 1);
						const int act = random.get(2);
						question.mSubject = (kind == Kind::NEXT_MUSIC) ? ZONES[zone].mMusic[act] : (ZONES[zone].mNumber * 0x100 + act);
						question.mText = (kind == Kind::NEXT_MUSIC) ? "Listen! Which zone comes right AFTER this one?" : "I was here on vacation. Which zone comes right AFTER it?";
						question.mAnswers[0] = ZONES[zone + 1].mName;
						question.mAnswers[1] = ZONES[zone].mName;		// Who doesn't listen takes this one
						question.mNote = std::string("That was ") + ZONES[zone].mName + ", and then comes " + ZONES[zone + 1].mName + ".";
						for (int k = 2; k < Question::NUM_ANSWERS; )
						{
							const std::string name = getZone(random.get(NUM_IN_ORDER + 2));
							if (std::find(question.mAnswers, question.mAnswers + k, name) == question.mAnswers + k)
								question.mAnswers[k++] = name;
						}
						break;
					}
					case Kind::HOME_MUSIC:
					case Kind::HOME_PLACE:
					{
						const int resident = pickResident(random, -1);
						const int number = badniks::getInfo(resident).mZone;
						const int zone = findZone((uint8_t)number);
						const int act = random.get(2);
						question.mSubject = (kind == Kind::HOME_MUSIC) ? ZONES[zone].mMusic[act] : (number * 0x100 + act);
						question.mText = (kind == Kind::HOME_MUSIC) ? "Listen! Which of my badniks do you meet there?" : "Which of my badniks do you meet in this place?";
						setResidents(question, random, number, resident);
						question.mNote = std::string(badniks::getInfo(resident).mName) + " lives in " + ZONES[zone].mName + ".";
						break;
					}
					case Kind::SEQUENCE:
					{
						int sounds[Question::NUM_ANSWERS];
						for (int k = 0; k < Question::NUM_ANSWERS; )
						{
							const int sound = random.get(NUM_SOUNDS);
							if (std::find(sounds, sounds + k, sound) == sounds + k)
								sounds[k++] = sound;
						}
						const int asked = random.get(3);
						static const char* const WHICH[3] = { "first", "second", "third" };
						question.mSubject = SOUNDS[sounds[0]].mNumber | (SOUNDS[sounds[1]].mNumber << 8) | (SOUNDS[sounds[2]].mNumber << 16) | (asked << 24);
						question.mText = std::string("Three sounds in a row! What was the ") + WHICH[asked] + " one?";
						question.mAnswers[0] = SOUNDS[sounds[asked]].mName;
						for (int k = 0, count = 1; k < Question::NUM_ANSWERS; ++k)
						{
							if (k != asked)
								question.mAnswers[count++] = SOUNDS[sounds[k]].mName;
						}
						question.mNote = SOUNDS[sounds[asked]].mNote;
						break;
					}
					case Kind::ODD:
					{
						// Three neighbors, and one from somewhere else
						int residents[Question::NUM_ANSWERS] = { 0 };
						int zone = 0;
						while (true)
						{
							zone = badniks::getInfo(pickResident(random, -1)).mZone;
							int count = 1;
							for (int k = 0; k < badniks::NUM_BADNIKS - 1; ++k)
								count += (badniks::getInfo(k).mZone == zone) ? 1 : 0;
							if (count >= Question::NUM_ANSWERS)
								break;
						}
						do
						{
							residents[0] = pickResident(random, -1);
						}
						while (badniks::getInfo(residents[0]).mZone == zone);
						for (int k = 1; k < Question::NUM_ANSWERS; )
						{
							const int resident = pickResident(random, zone);
							if (std::find(residents, residents + k, resident) == residents + k)
								residents[k++] = resident;
						}
						question.mSubject = residents[0] * 0x100 + zone;
						question.mText = "Three of these badniks are neighbors. Who lives somewhere else?";
						for (int k = 0; k < Question::NUM_ANSWERS; ++k)
							question.mAnswers[k] = badniks::getInfo(residents[k]).mName;
						question.mNote = std::string(ZONES[findZone(badniks::getInfo(residents[0]).mZone)].mName) + "! The others are from " + ZONES[findZone((uint8_t)zone)].mName + ".";
						break;
					}
					case Kind::ANAGRAM:
					{
						const int zone = random.get(NUM_ZONES);
						const std::string name = ZONES[zone].mName;
						std::string letters;
						for (const char character : name)
						{
							if (character != ' ')
								letters += (char)((character >= 'a' && character <= 'z') ? (character - 32) : character);
						}
						const std::string original = letters;
						while (letters == original)
						{
							for (int k = (int)letters.size() - 1; k > 0; --k)
								std::swap(letters[k], letters[random.get(k + 1)]);
						}
						question.mSubject = zone;
						question.mText = "I dropped the sign of a zone! It says \"" + letters + "\". Which one is it?";
						question.mAnswers[0] = name;
						question.mNote = "Who needs signs? Everything here is mine anyway.";
						addWrongAnswers(question, random, NUM_ZONES, getZone);
						break;
					}
					case Kind::NUMBER:
					{
						static const char* const NUMBERS[NUM_IN_ORDER] = { "first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth", "ninth", "tenth" };
						const int zone = random.get(NUM_IN_ORDER);
						question.mSubject = zone;
						question.mText = std::string("Which one is the ") + NUMBERS[zone] + " zone of Sonic's trip?";
						question.mAnswers[0] = ZONES[zone].mName;
						question.mNote = (zone > 0) ? (std::string("Right after ") + ZONES[zone - 1].mName + ".") : std::string("That's where he always lands. Literally.");
						addWrongAnswers(question, random, NUM_IN_ORDER + 2, getZone);
						break;
					}
					case Kind::FIRST:
					{
						// Four zones, and the first or the last one of them
						int zones[Question::NUM_ANSWERS];
						uint32_t taken = 0;
						for (int k = 0; k < Question::NUM_ANSWERS; )
						{
							const int zone = random.get(NUM_IN_ORDER);
							if ((taken >> zone) & 1)
								continue;
							taken |= 1u << zone;
							zones[k++] = zone;
						}
						std::sort(zones, zones + Question::NUM_ANSWERS);
						const bool last = (random.get(2) != 0);
						if (last)
							std::reverse(zones, zones + Question::NUM_ANSWERS);
						question.mSubject = (int)taken * 2 + (last ? 1 : 0);
						question.mText = last ? "Sonic comes through all of these zones. Which one is last?" : "Sonic comes through all of these zones. Which one is first?";
						for (int k = 0; k < Question::NUM_ANSWERS; ++k)
							question.mAnswers[k] = ZONES[zones[k]].mName;
						question.mNote = std::string("It's zone number ") + std::to_string(zones[0] + 1) + " of his trip.";
						break;
					}
					case Kind::PLACE:
					{
						const int zone = random.get(NUM_PLACES);
						const int act = (zone == 10) ? 0 : random.get(2);
						question.mSubject = ZONES[zone].mNumber * 0x100 + act;
						question.mText = "A photo from my last vacation. Where was I?";
						question.mAnswers[0] = ZONES[zone].mName;
						question.mNote = "I had a wonderful time. No hedgehogs at all!";
						addWrongAnswers(question, random, NUM_PLACES, getZone);
						break;
					}
					default:
					{
						question.mKind = Kind::ORDER;
						const int zone = random.get(NUM_IN_ORDER - 1);
						const bool before = (random.get(2) != 0);
						question.mSubject = zone * 2 + (before ? 1 : 0);
						question.mText = std::string("Which zone comes right ") + (before ? "before " : "after ") + ZONES[before ? (zone + 1) : zone].mName + "?";
						question.mAnswers[0] = ZONES[before ? zone : (zone + 1)].mName;
						question.mNote = std::string("First ") + ZONES[zone].mName + ", then " + ZONES[zone + 1].mName + ".";
						const std::string itself = ZONES[before ? (zone + 1) : zone].mName;
						addWrongAnswers(question, random, NUM_IN_ORDER + 2, [&](int index) { return (ZONES[index].mName == itself) ? question.mAnswers[0] : getZone(index); });
						break;
					}
				}
				return question;
			}

			// All of a difficulty in a mixed order that's always the same, so it takes as long as possible until one comes again
			int pickText(int difficulty, uint32_t number)
			{
				std::vector<int> indices;
				for (int k = 0; k < NUM_TEXTS; ++k)
				{
					if (TEXTS[k].mDifficulty == difficulty)
						indices.push_back(k);
				}
				Random random(7717 + difficulty);
				for (int k = (int)indices.size() - 1; k > 0; --k)
					std::swap(indices[k], indices[random.get(k + 1)]);
				return indices[number % (uint32_t)indices.size()];
			}

			// Days since some day long ago
			uint32_t getDayNumber(uint32_t date)
			{
				int year = (int)(date / 10000);
				const int month = (int)(date / 100 % 100);
				const int day = (int)(date % 100);
				if (month <= 2)
					--year;
				return (uint32_t)(365 * year + year / 4 - year / 100 + year / 400 + (153 * ((month + 9) % 12) + 2) / 5 + day);
			}

			Record gRecord;
			bool gLoaded = false;

			void save()
			{
				const std::string text = gRecord.toText();
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Quiz: could not save " << FILE_PATH);
				});
			}
		}


		namespace
		{
			// Only after the answers are where they stay
			void addMischief(Question& question, Random& random)
			{
				if (question.mCorrect < 0)
					return;			// Everything's right there, for once he's nice
				question.mMischief = (Mischief)(1 + random.get(3));
				if (question.mMischief == Mischief::RUSH && isSound(question.mKind))
					question.mMischief = Mischief::LIE;
				if (question.mMischief == Mischief::LIE)
					question.mLie = (question.mCorrect + 1 + random.get(3)) % Question::NUM_ANSWERS;
			}

			template<int COUNT> Kind pickKind(Random& random, const Kind (&kinds)[COUNT])  { return kinds[random.get(COUNT)]; }
		}

		void swapAnswers(Question& question)
		{
			std::rotate(question.mAnswers, question.mAnswers + 1, question.mAnswers + Question::NUM_ANSWERS);
			if (question.mCorrect >= 0)
				question.mCorrect = (question.mCorrect + Question::NUM_ANSWERS - 1) % Question::NUM_ANSWERS;
			if (question.mLie >= 0)
				question.mLie = (question.mLie + Question::NUM_ANSWERS - 1) % Question::NUM_ANSWERS;
		}

		int getNumTricks()				{ return NUM_TRICKS; }
		Question getTrick(int index)	{ return fromText(TRICKS[index], Kind::TRICK, index); }
		int getNumTexts()				{ return NUM_TEXTS; }
		Question getText(int index)		{ return fromText(TEXTS[index], Kind::TEXT, index); }
		int getNumGags()				{ return NUM_GAGS; }
		Question getGag(int index)		{ return fromText(GAGS[index], Kind::GAG, index); }

		std::vector<Question> makeDailyShow(uint32_t date)
		{
			const uint32_t day = getDayNumber(date);
			Random random(date);
			std::vector<Question> questions;
			for (int k = 0; k < DAILY_QUESTIONS; ++k)
			{
				Question question;
				switch (k)
				{
					case 0:  question = getText(pickText(0, day));  break;
					case 1:  question = makeQuestion((random.get(2) == 0) ? Kind::BADNIK : Kind::SHADOW, random, 0);  break;
					case 2:  question = getText(pickText(1, day * 2));  break;
					case 3:
					{
						static const Kind KINDS[] = { Kind::MUSIC, Kind::MUSIC, Kind::SONG, Kind::SONG, Kind::ACT, Kind::NEXT_MUSIC, Kind::HOME_MUSIC };
						question = makeQuestion(pickKind(random, KINDS), random, 1);
						break;
					}
					case 4:  question = (random.get(3) == 0) ? makeQuestion(Kind::MATH, random, 1) : getText(pickText(1, day * 2 + 1));  break;
					case 5:
					{
						static const Kind KINDS[] = { Kind::SOUND, Kind::SOUND, Kind::SEQUENCE };
						question = (random.get(5) == 0) ? getGag((int)(day % (uint32_t)NUM_GAGS)) : makeQuestion(pickKind(random, KINDS), random, 1);
						break;
					}
					case 6:
					{
						static const Kind KINDS[] = { Kind::PLACE, Kind::PLACE, Kind::NEXT_PLACE, Kind::HOME_PLACE, Kind::ANAGRAM };
						question = makeQuestion(pickKind(random, KINDS), random, 1);
						break;
					}
					case 7:  question = (random.get(2) == 0) ? makeQuestion(Kind::MATH, random, 2) : getText(pickText(2, day * 2));  break;
					case 8:
					{
						static const Kind KINDS[] = { Kind::HOME, Kind::ORDER, Kind::CLUE, Kind::RESIDENT, Kind::FIRST, Kind::ODD, Kind::NUMBER, Kind::TRICK, Kind::TRICK, Kind::TRICK };
						question = makeQuestion(pickKind(random, KINDS), random, 2);
						break;
					}
					default: question = getText(pickText(2, day * 2 + 1));  break;
				}
				shuffleAnswers(question, random);
				if (k == 7 || (k == 4 && random.get(3) == 0))
					addMischief(question, random);		// Once or twice a day
				questions.push_back(question);
			}
			return questions;
		}

		Question EndlessShow::next()
		{
			const int number = mNumber++;
			const int hardest = std::min(number / 5, 2);
			Question question;
			for (int tries = 0; tries < 50; ++tries)
			{
				const int difficulty = std::max(0, hardest - mRandom.get(2));
				const int what = mRandom.get(100);
				if (what < 32)
					question = getText(pickText(difficulty, mTextsSeen[difficulty]++));		// Not again until all others have been there
				else if (what < 34)
					question = getGag(mRandom.get(NUM_GAGS));
				else
				{
					// What there's to see and to hear comes a bit more often
					static const Kind HEAR[] = { Kind::MUSIC, Kind::MUSIC, Kind::MUSIC, Kind::SONG, Kind::SONG, Kind::SONG, Kind::SOUND, Kind::SOUND, Kind::SOUND, Kind::SEQUENCE, Kind::SEQUENCE, Kind::ACT, Kind::ACT, Kind::NEXT_MUSIC, Kind::HOME_MUSIC };
					static const Kind SEE[] = { Kind::BADNIK, Kind::BADNIK, Kind::SHADOW, Kind::SHADOW, Kind::PLACE, Kind::PLACE, Kind::NEXT_PLACE, Kind::HOME_PLACE, Kind::HOME };
					static const Kind KNOW[] = { Kind::ORDER, Kind::FIRST, Kind::CLUE, Kind::RESIDENT, Kind::ODD, Kind::ANAGRAM, Kind::ANAGRAM, Kind::NUMBER };
					const Kind kind = (what < 57) ? pickKind(mRandom, HEAR) : (what < 73) ? pickKind(mRandom, SEE) : (what < 84) ? pickKind(mRandom, KNOW) : (what < 93) ? Kind::MATH : Kind::TRICK;
					question = makeQuestion(kind, mRandom, difficulty);
				}
				const uint32_t id = ((uint32_t)question.mKind << 26) + (uint32_t)question.mSubject;
				if (std::find(mUsed.begin(), mUsed.end(), id) != mUsed.end())
					continue;
				mUsed.push_back(id);
				if (mUsed.size() > 120)
					mUsed.erase(mUsed.begin());
				break;
			}
			shuffleAnswers(question, mRandom);
			if (number >= 4 && mRandom.get(100) < std::min(12 + number, 35))
				addMischief(question, mRandom);
			return question;
		}

		float getSeconds(bool daily, int number, Kind kind)
		{
			// Some take longer, no matter how clever one is
			const float extra = (kind == Kind::MATH) ? 10.0f : (kind == Kind::SEQUENCE || kind == Kind::TRICK) ? 5.0f : 0.0f;
			return (daily ? 20.0f : std::max(20.0f - (float)(number / 5) * 2.0f, 10.0f)) + extra;
		}

		int getPoints(float secondsLeft, float seconds, int streak)
		{
			const float left = (seconds > 0.0f) ? std::max(0.0f, std::min(secondsLeft / seconds, 1.0f)) : 0.0f;
			return 100 + (int)(left * 10.0f + 0.5f) * 10 + std::min(streak, 5) * 20;
		}

		Reward getReward(int numRight)
		{
			Reward reward;
			reward.mXp = (uint32_t)numRight * 5;
			reward.mRings = (uint32_t)numRight * 10;
			if (numRight >= DAILY_QUESTIONS)
			{
				reward.mXp += 25;
				reward.mVouchers = 1;
			}
			return reward;
		}


		void Record::startDay(uint32_t date)
		{
			if (mDate == date)
				return;
			mDate = date;
			mAnswered = 0;
			mResults = 0;
			mRight = 0;
			mPoints = 0;
			mStreak = 0;
			mJokers = 0;
			mPaid = false;
		}

		void Record::onAnswer(bool right, int points)
		{
			if (mAnswered >= DAILY_QUESTIONS)
				return;
			if (right)
				mResults |= (1u << mAnswered);
			++mAnswered;
			mStreak = right ? (mStreak + 1) : 0;
			if (right)
			{
				++mRight;
				++mTotalRight;
				mPoints += points;
			}
		}

		bool Record::finish(Reward& outReward)
		{
			if (mPaid || mAnswered < DAILY_QUESTIONS)
				return false;
			mPaid = true;
			++mShows;
			if (mRight >= DAILY_QUESTIONS)
				++mPerfect;
			mBestDaily = std::max(mBestDaily, mPoints);
			outReward = getReward(mRight);
			return true;
		}

		void Record::onEndless(int numRight)
		{
			mTotalRight += (uint32_t)numRight;
			mBestEndless = std::max(mBestEndless, numRight);
		}

		std::string Record::toText() const
		{
			char text[256];
			snprintf(text, sizeof(text), "%s\ntoday=%u %d %d %d %d %d %d\ntotal=%u %u %u %d %d\nseen=%u %u %u\n", FIRST_LINE, (unsigned)mDate, mAnswered, (int)mResults, mPoints, mStreak, mJokers, mPaid ? 1 : 0,
					 (unsigned)mShows, (unsigned)mPerfect, (unsigned)mTotalRight, mBestDaily, mBestEndless, (unsigned)mTextsSeen[0], (unsigned)mTextsSeen[1], (unsigned)mTextsSeen[2]);
			return text;
		}

		void Record::fromText(const std::string& text)
		{
			*this = Record();
			if (text.compare(0, strlen(FIRST_LINE), FIRST_LINE) != 0)
				return;
			size_t position = 0;
			while (position < text.size())
			{
				const size_t end = text.find('\n', position);
				if (end == std::string::npos)
					break;			// Cut off
				const std::string line = text.substr(position, end - position);
				position = end + 1;

				unsigned numbers[3] = { 0 };
				int values[6] = { 0 };
				if (sscanf(line.c_str(), "today=%u %d %d %d %d %d %d", &numbers[0], &values[0], &values[1], &values[2], &values[3], &values[4], &values[5]) == 7)
				{
					mDate = numbers[0];
					mAnswered = std::max(0, std::min(values[0], DAILY_QUESTIONS));
					mResults = (uint32_t)values[1] & ((1u << mAnswered) - 1);
					mRight = 0;
					for (int k = 0; k < mAnswered; ++k)
						mRight += (int)((mResults >> k) & 1);
					mPoints = std::max(0, std::min(values[2], DAILY_QUESTIONS * 300));
					mStreak = std::max(0, std::min(values[3], mRight));
					mJokers = values[4] & 3;
					mPaid = (values[5] != 0);
				}
				else if (sscanf(line.c_str(), "total=%u %u %u %d %d", &numbers[0], &numbers[1], &numbers[2], &values[0], &values[1]) == 5)
				{
					mShows = numbers[0];
					mPerfect = numbers[1];
					mTotalRight = numbers[2];
					mBestDaily = std::max(0, std::min(values[0], DAILY_QUESTIONS * 300));
					mBestEndless = std::max(0, std::min(values[1], 99999));
				}
				else if (sscanf(line.c_str(), "seen=%u %u %u", &numbers[0], &numbers[1], &numbers[2]) == 3)
				{
					for (int k = 0; k < 3; ++k)
						mTextsSeen[k] = numbers[k] % 100000;
				}
			}
		}


		uint32_t getToday()
		{
			const profile::LocalTime local = profile::getLocalTime();
			return (uint32_t)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
		}

		const Record& get()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					char buffer[512];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gRecord.fromText(std::string(buffer, size));
				}
			}
			gRecord.startDay(getToday());
			return gRecord;
		}

		void onAnswer(bool right, int points)
		{
			gRecord.onAnswer(right, points);		// Not "get", in case it's midnight in the middle of the show
			save();
		}

		void onJoker(int joker)
		{
			gRecord.mJokers |= (1 << joker);
			save();
		}

		bool finish(Reward& outReward)
		{
			if (!gRecord.finish(outReward))
				return false;
			save();
			if (outReward.mXp > 0)
				challenges::addXp(outReward.mXp);
			if (outReward.mRings > 0)
				ringbank::payBonus(outReward.mRings);
			if (outReward.mVouchers > 0)
				journal::addVouchers(outReward.mVouchers);
			RMX_LOG_INFO("Quiz: " << gRecord.mRight << " of " << DAILY_QUESTIONS << ", " << gRecord.mPoints << " points");
			return true;
		}

		void setTextsSeen(const uint32_t* textsSeen)
		{
			get();
			std::copy(textsSeen, textsSeen + 3, gRecord.mTextsSeen);
			save();
		}

		bool onEndless(int numRight)
		{
			get();
			const bool best = (numRight > gRecord.mBestEndless);
			if (numRight > 0)
			{
				gRecord.onEndless(numRight);
				save();
			}
			return best;
		}
	}
}

#endif
