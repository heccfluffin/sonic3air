/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: FLICKBOOK, what to answer when somebody writes, and what they say to that. {1} is what was in the first gap of
*	their message, {2} in the second one. A reaction can be answered as well, if it's in here again as something to answer.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSFlickbookTexts.h"


namespace n3ds
{
	namespace flickbook
	{
		const Chat CHATS[] =
		{
			// ----- From anybody -----
			{ ANYBODY, "Hey {who}! What are you up to?", {
				{ "Running from left to right. The usual.", "And from right to left? Do you ever do that?", 1 },
				{ "Writing to you!", "Oh! That's exactly what I'm doing! Small world!", 1 },
				{ "Nothing. It's going great.", "Teach me how. I always end up doing something.", 0 } } },
			{ ANYBODY, "{who}! I was in {place} and thought of you.", {
				{ "Aww! What was it like in {1}?", "Loud, fast and a lot of springs. You'd love it.", 1 },
				{ "Did you bring me something?", "Sand. In my shoes. You can have it.", 0 },
				{ "Was it something ugly?", "It was a very nice rock! It had your posture!", 0 } } },
			{ ANYBODY, "Want to go {doing} later?", {
				{ "YES! I'm on my way!", "Now? I'm still in my socks! OK! Going!", 2 },
				{ "Only if there are snacks.", "There are always snacks. That's the whole point.", 1 },
				{ "I already have plans with my sofa.", "Tell the sofa I said hi. Next time, then!", 0 } } },
			{ ANYBODY, "Are you awake? I can't sleep. It's all the {food}.", {
				{ "Count flickies! It helps.", "One... two... two... they won't stand still!", 1 },
				{ "There's no such thing as too much {1}.", "Tell that to my stomach. It's typing this.", 1 },
				{ "I WAS asleep.", "Sorry! Go back! I'll be quiet! ...Are you asleep now?", 0 } } },
			{ ANYBODY, "I found {thing} and I have questions.", {
				{ "Where did you find it?", "Under a loop. That's not even the strange part.", 1 },
				{ "Put it back. Slowly.", "Too late. I've already given it a name.", 0 },
				{ "Oh, that's mine!", "Is it? Then I have even MORE questions.", 0 } } },
			{ ANYBODY, "Quick! {food} or {food}? It's important!", {
				{ "{1}. Not even close!", "I knew it! You have taste!", 1 },
				{ "{2}, and nothing else!", "Bold. I respect that. I don't understand it.", 1 },
				{ "Both. In one bowl.", "...I'll need a minute. And a bowl.", 0 } } },
			{ ANYBODY, "Your last post was still on my mind.", {
				{ "In a good way?", "In a \"I told three people about it\" way!", 1 },
				{ "I wrote it with my elbow.", "That explains the spelling. And the charm!", 0 },
				{ "It has moved in. It pays rent now.", "Good. The other thoughts never do.", 1 } } },
			{ ANYBODY, "I'm in {place}. It's boring without you!", {
				{ "Give me five minutes!", "You have three! I'm timing it!", 2 },
				{ "Then break something. That's never boring.", "I did. Now it's boring AND I have to sweep.", 0 },
				{ "It's boring here as well. Let's be bored together.", "Deal. You start. ...Wow, you're good at this.", 1 } } },
			{ ANYBODY, "Do I look {feel} to you? Be honest.", {
				{ "You look great!", "You can't even see me! ...Thank you, though.", 1 },
				{ "A bit. It suits you!", "Then I'll keep it. I'll call it a style.", 1 },
				{ "Turn around first.", "I did! You still can't see me! What was that for?!", 0 } } },

			// ----- Sonic -----
			{ SONIC, "Hey {who}! Race? Now? I'm outside.", {
				{ "You're on! Tie your shoes!", "They don't have laces! That's how I win!", 2 },
				{ "Only if you go backwards.", "Easy! See you at the fini- OW. Who put a palm tree there?", 1 },
				{ "I've just sat down...", "Then stand up faster than you sat down! That counts as warming up!", 0 } } },
			{ SONIC, "You up? I'm on the roof.", {
				{ "MY roof?!", "It's a nice roof! Good grip! One tile's loose. Now two.", 0 },
				{ "I'll bring chili dogs up!", "You're officially my favorite landlord!", 2 },
				{ "Is Espio up there, too?", "No, I'm alo... huh. He says hi.", 1 } } },
			{ SONIC, "Just ran past your house. Nice door!", {
				{ "Thanks! It opens as well!", "Whoa! Next time I'll use it instead of the wall!", 1 },
				{ "You left a hole in the hedge!", "Shortcut! Free of charge!", 0 },
				{ "How do you know it's mine?", "Your name's on it. I had time to read it. Twice.", 1 } } },
			{ SONIC, "Do you know how hard it is to type while running up a wall?", {
				{ "You wrote that without a mistake!", "Yeah, I'm at the top now. Been waiting a while.", 1 },
				{ "Then stop running!", "On a WALL? That's how you get to know the ground!", 0 },
				{ "Look out, a spring!", "WHERE? I can't see any spriiiiiiiiiiiiii", 1 } } },

			// ----- Tails -----
			{ TAILS, "{who}! Do you smell smoke, too? Just checking!", {
				{ "No? Why?", "No reason! Everything's fine! It's only the left half!", 1 },
				{ "Open a window!", "There isn't one! There's a hole now, though! That works!", 1 },
				{ "It's the toast, isn't it?", "It WAS toast. Now it's a new element!", 0 } } },
			{ TAILS, "Can you hold a cable for me? It's completely safe. Now.", {
				{ "What do you mean, \"now\"?", "It wasn't before lunch! But I've labelled it since!", 0 },
				{ "Sure, which one?", "The humming one! Not THAT humming one!", 2 },
				{ "Ask Knuckles.", "He's still holding the last one. He says it tickles.", 1 } } },
			{ TAILS, "I made something! It's not dangerous! It's a little dangerous!", {
				{ "What does it do?", "It butters bread! At four hundred miles an hour!", 1 },
				{ "Does it have a big red button?", "Two! The second one is for when you've pressed the first one!", 1 },
				{ "How far away do I have to stand?", "Where do you live? ...That should be OK. Close the curtains.", 0 } } },
			{ TAILS, "If you had a jetpack, where would you go first?", {
				{ "To Angel Island!", "Me too! Knuckles says he'd charge for parking.", 1 },
				{ "To the fridge.", "That's four steps! ...You're right, that's genius!", 1 },
				{ "Into the nearest wall, probably.", "That's where ALL the test flights went!", 0 } } },
			{ TAILS, "The Tornado has a free seat today, just so you know!", {
				{ "I'll take it! Where to?", "Up! After that we'll improvise!", 2 },
				{ "INSIDE or on the wing?", "On the wing! Inside is full of snacks!", 1 },
				{ "Didn't it get shot down last week?", "Only a little! And the week before! It's used to it!", 0 } } },

			// ----- Knuckles -----
			{ KNUCKLES, "{who}. If a guy offers to swap the emerald for a \"bigger one\", is that a good deal?", {
				{ "NO! Don't do it!", "Too late to tell me that. Kidding! ...One moment.", 1 },
				{ "Did he have a mustache?", "How did you KNOW?! Do you know him?!", 1 },
				{ "How much bigger?", "He said \"enormous\". He drew it. It's a balloon, isn't it?", 0 } } },
			{ KNUCKLES, "Is it normal that the emerald hums? It's humming your song.", {
				{ "It has good taste!", "It's flat. But don't tell it.", 1 },
				{ "Hum along!", "I did. Now the whole ISLAND hums.", 1 },
				{ "Have you tried hitting it?", "It's an EMERALD! ...Yes. It hums louder now.", 0 } } },
			{ KNUCKLES, "Quick question: how do I turn off the flashlight? It's been on since Monday.", {
				{ "There's a switch on the side.", "That was the camera. I now have forty photos of my nose.", 1 },
				{ "Punch it.", "OK. It's off. So is everything else.", 0 },
				{ "Wait for the battery.", "Good plan. I'm good at guarding things until they end.", 1 } } },
			{ KNUCKLES, "It's quiet up here. Tell me something.", {
				{ "You're doing a great job up there!", "...Say that again. Slower. The emerald missed it.", 2 },
				{ "A penguin walks into a badnik...", "And? AND? What happens to the penguin?!", 1 },
				{ "Robotnik says hi.", "WHERE. WHERE IS HE. I'M READY.", 0 } } },
			{ KNUCKLES, "And? AND? What happens to the penguin?!", {
				{ "It says ouch.", "HA! ...Is it OK? You can't stop there!", 1 },
				{ "It opens an ice cream shop.", "Good for it. I'd go there. Once.", 1 },
				{ "Nobody knows.", "I won't sleep tonight. I don't anyway. But now it's YOUR fault.", 0 } } },
			{ KNUCKLES, "If anybody asks, the bridge was already broken.", {
				{ "What bridge?", "Exactly. You're good at this.", 1 },
				{ "It has knuckle marks on it.", "Lots of people have knuckles!", 0 },
				{ "I'll help you to fix it!", "With what? I only know the other direction.", 2 } } },

			// ----- Amy -----
			{ AMY, "{who}! Quick! Which dress? The red one or the OTHER red one?", {
				{ "The red one!", "I KNEW it! That's what the hammer said, too!", 1 },
				{ "The other one!", "Ooh, daring! He won't be able to run away from THAT!", 1 },
				{ "Aren't they the same?", "The SAME?! This one has a slightly happier red!", 0 } } },
			{ AMY, "Don't tell anybody, but Sonic waved. At ME. Or at a bee.", {
				{ "It was definitely at you!", "You're the best! I'll never talk to that bee again!", 2 },
				{ "Poor bee.", "It's OK. I gave it a talking-to. We're friends now.", 0 },
				{ "Did you wave back?", "I waved with BOTH arms! And the hammer! He sped up, so shy!", 1 } } },
			{ AMY, "Pink ribbon or red ribbon? It's an emergency!", {
				{ "Pink!", "Perfect! It matches the hammer's handle!", 1 },
				{ "Red!", "A classic! You understand me!", 1 },
				{ "Both. Emergencies need backup.", "YOU'RE A GENIUS! Why did I never think of that?!", 2 } } },
			{ AMY, "I drew a card for you! It says something nice is coming!", {
				{ "Ooh! What is it?", "The card doesn't say! It's a surprise for the card, too!", 1 },
				{ "Is it cake?", "I'll draw another one... YES! It's cake! I'm baking!", 2 },
				{ "Last time it was a boulder.", "It was a very NICE boulder!", 0 } } },
			{ AMY, "He waved at me today! OK, he waved off a fly. But in MY direction!", {
				{ "That counts!", "RIGHT?! I've marked it in the calendar!", 1 },
				{ "Go and find that fly. It's a witness!", "Already framed it! I mean, a picture of it!", 1 },
				{ "Maybe he just stretched.", "Then he stretched for ME!", 0 } } },

			// ----- Mighty -----
			{ MIGHTY, "Hey {who}! Have you had enough water today?", {
				{ "Yes, two glasses!", "Great! Now two more! I'm so proud of you!", 1 },
				{ "Does Hydrocity count?", "Only if you didn't swallow the bubbles!", 1 },
				{ "Soda is water with a personality.", "That's... OK. But a glass of the boring one afterwards!", 0 } } },
			{ MIGHTY, "Just checking in. Everything good?", {
				{ "Yes! Thanks for asking!", "That's all I wanted to hear. Go get 'em!", 1 },
				{ "Could be better, honestly.", "Then I'm coming over. With soup. No arguing.", 2 },
				{ "I'm stuck in a wall.", "Which one? I'll bring a new wall for afterwards!", 0 } } },
			{ MIGHTY, "I made too much soup again. How many bowls do you own?", {
				{ "Two. I'll take both full!", "On my way! Don't run, it spills! I learned that three times.", 2 },
				{ "One, but it's huge.", "Perfect. That's my kind of bowl.", 1 },
				{ "What's too much?", "Ray's floating in it. He says it's nice and warm.", 1 } } },
			{ MIGHTY, "Do you know anybody who sells doors? Strong ones?", {
				{ "What happened to the old one?", "I knocked. That's all! I KNOCKED!", 1 },
				{ "Just use a curtain.", "I've torn two of those down. Gently!", 0 },
				{ "Ask Knuckles, he guards things.", "He said he'd stand in the doorway. For a week. He's still there.", 1 } } },

			// ----- Ray -----
			{ RAY, "H-hi {who}! I found a shiny stone. It made me think of you.", {
				{ "That's so sweet, thank you!", "I'll p-put it next to my other shiny stones! In the best spot!", 2 },
				{ "Is it an emerald?!", "N-no, it's glass! From a bottle! But it TRIES!", 1 },
				{ "Because I'm hard-headed?", "B-because it's shiny! ...And a bit of that!", 0 } } },
			{ RAY, "I s-saw a cloud that looked like you!", {
				{ "Was I waving?", "Y-yes! I waved back! Then you rained on me!", 1 },
				{ "Did it look fast?", "It w-was in no hurry at all! It looked happy!", 1 },
				{ "Clouds look like everybody.", "That's what m-makes them so nice!", 0 } } },
			{ RAY, "Are you scared of anything? You d-don't have to say!", {
				{ "The drowning music.", "Oh n-no, now I'm hearing it! Breathe! BREATHE!", 2 },
				{ "Nothing!", "W-wow! Can I stand behind you, then? F-forever?", 1 },
				{ "Big Arms, a bit.", "Me too! They're s-so big! It's right there in the name!", 1 } } },
			{ RAY, "I got stuck in my s-sweater for an hour. I'm out now!", {
				{ "How did you get out?", "M-Mighty pulled! Now it has room for two!", 1 },
				{ "I once needed two hours!", "R-really? You're the best! We should start a club!", 2 },
				{ "Which hole was it?", "The l-label. I didn't know that isn't one.", 0 } } },

			// ----- Cream -----
			{ CREAM, "Good day, {who}! Cheese drew a picture of you! You have {many} arms!", {
				{ "I love it! All {1} of them!", "He's blushing! He's drawing you some more!", 2 },
				{ "Finally someone sees the real me.", "Chao chao! He says he always knew!", 1 },
				{ "Can I have gloves for all of them?", "Mother's already knitting! It may take until spring!", 1 } } },
			{ CREAM, "Mother and I are baking! What's your favorite shape?", {
				{ "Stars!", "Stars it is! Cheese ate the first one to be sure!", 1 },
				{ "Rings, of course!", "Oh how clever! They already have a hole for the milk!", 1 },
				{ "Robotnik's mustache.", "They look very funny! Mother can't stop giggling!", 1 } } },
			{ CREAM, "Did you know that Cheese can whistle?", {
				{ "What does he whistle?", "The drowning music! He thinks it's cheerful!", 1 },
				{ "Can he do it louder?", "Yes! The neighbors know now, too!", 0 },
				{ "I can whistle, too! Duet!", "He's put on his bow tie! He takes this very seriously!", 2 } } },
			{ CREAM, "I just wanted to say that you're nice! That's all! Goodbye!", {
				{ "You're nicer!", "No, you are! No, YOU! Mother says we could go on all day!", 2 },
				{ "Wait, come back!", "I'm back! Hello! You're still nice!", 1 },
				{ "I needed that today.", "Then I'll tell you tomorrow as well! It's in my calendar!", 2 } } },

			// ----- Rouge -----
			{ ROUGE, "Hello, {who}. Hypothetically: where do you keep your spare key?", {
				{ "Hypothetically: under the mat.", "How sweet. That's the first place... people would look. Not me.", 1 },
				{ "I don't have a door.", "A challenge! I like you more and more.", 0 },
				{ "Hypothetically: you're standing on it.", "...So I am. Well played, darling.", 2 } } },
			{ ROUGE, "Is anybody home at your place? Just curious.", {
				{ "Yes. All of us. With lights on.", "What a pity. I mean, how cozy!", 0 },
				{ "No, but Omochao is.", "Never mind. Nothing's worth THAT conversation.", 1 },
				{ "Come over, I'll make tea!", "Tea? Through the front door? How... new. I'll be there.", 2 } } },
			{ ROUGE, "I'm bored. Tell me the most expensive thing you've ever seen.", {
				{ "The Master Emerald!", "Mmm. A good friend of mine. Its owner's in the way.", 1 },
				{ "My 3DS. It's priceless to me.", "Priceless? Hold it up to the light for me, darling. No reason.", 1 },
				{ "Your eyeliner bill.", "Ha! Finally somebody who understands real wealth.", 2 } } },
			{ ROUGE, "Nice curtains. I mean, I imagine.", {
				{ "Thanks! Are you outside?!", "Me? No. That's a tree. In boots.", 1 },
				{ "I don't have curtains.", "Then somebody's curtains are very nice. And now they're mine.", 0 },
				{ "The good stuff's behind the left one.", "I already looked. A sock. You're a cruel person.", 1 } } },

			// ----- Metal and Mecha -----
			{ METAL, "{who}. ARE YOU A ROBOT? CHECK YES OR NO.", {
				{ "NO.", "THAT IS WHAT A ROBOT WOULD SAY. WELCOME.", 1 },
				{ "YES. BEEP.", "NOBODY SAYS BEEP. ...I SAY IT WHEN I AM ALONE.", 1 },
				{ "Only on weekends.", "THIS ANSWER IS NOT ON THE FORM. I LIKE IT.", 2 } } },
			{ METAL, "I AM WRITING TO YOU VOLUNTARILY. DO NOT ENJOY IT.", {
				{ "I'm not enjoying it at all!", "GOOD. SMILE DETECTED. DISAPPOINTING.", 1 },
				{ "Too late, I'm happy!", "ERROR. WARM FEELING IN CHEST UNIT. PROBABLY OIL.", 2 },
				{ "Who made you do it?", "NOBODY. THAT IS THE WHOLE POINT. READ IT AGAIN.", 0 } } },
			{ METAL, "ARE YOU FASTER THAN HIM. ANSWER HONESTLY.", {
				{ "No. But neither are you.", "...HARSH. ACCURATE. SAVED UNDER \"PAIN\".", 0 },
				{ "Not yet!", "\"YET\". A GOOD WORD. I WILL USE IT AT HIM.", 1 },
				{ "Only down stairs.", "STAIRS. NOBODY TOLD ME ABOUT STAIRS. TRAINING NOW.", 1 } } },
			{ METAL, "I AM OUTSIDE. NOT YOUR OUTSIDE. GENERAL OUTSIDE.", {
				{ "How is it?", "BRIGHT. A BUTTERFLY LANDED ON ME. I HAVE NOT MOVED FOR AN HOUR.", 2 },
				{ "Mine's nicer. Come over!", "INVITATION RECEIVED. FENCE NOT RESPECTED.", 1 },
				{ "Watch out for rain.", "I DO NOT RUST. ...I WILL STAND UNDER A TREE. FOR OTHER REASONS.", 1 } } },
			{ METAL, "ENTERED STANDBY. COULD NOT SLEEP. TALK.", {
				{ "Do you want to hear a story?", "YES. NO HEDGEHOGS IN IT. ONE MAY LOSE.", 2 },
				{ "Count electric sheep.", "COUNTED ALL. THERE ARE 4 294 967 295. NOW THERE ARE NONE. HELP.", 1 },
				{ "Turn yourself off and on again.", "I DID. HELLO. WHO IS THIS. JOKE. I DO JOKES NOW.", 1 } } },
			{ MECHA, "{who}. MY EGG ROBOS WANT TO KNOW IF YOU HAVE A FAVORITE COLOR. I DO TOO.", {
				{ "Red!", "THEY ARE PAINTING. EVERYTHING. I CANNOT STOP THEM.", 1 },
				{ "Blue!", "...THEY ARE BOOING. I HAVE MUTED THEM.", 0 },
				{ "Whatever yours is!", "GREY. NOBODY EVER PICKS GREY. YOU ARE PROMOTED.", 2 } } },
			{ MECHA, "DO YOU THINK MY SPIKES ARE TOO MUCH.", {
				{ "They're exactly right!", "I KNEW IT. THE CHAIR DISAGREED. THE CHAIR IS GONE.", 1 },
				{ "Too few, actually.", "ORDERING MORE. THE DOOR FRAMES WILL HAVE TO COPE.", 1 },
				{ "Have you tried corks?", "I HAVE. I LOOKED LIKE A SNACK PLATE.", 1 } } },
			{ MECHA, "ONE OF THE EGG ROBOS HAS A CRUSH ON A TOASTER. ADVICE NEEDED.", {
				{ "Let them be happy!", "THE CEREMONY IS ON SUNDAY. WEAR SOMETHING HEATPROOF.", 2 },
				{ "Does the toaster like him back?", "IT GLOWS WHEN HE PUSHES THE LEVER. WE THINK YES.", 1 },
				{ "That can only end in burns.", "THAT IS WHAT THE LAST TOASTER SAID.", 0 } } },
			{ MECHA, "THE VIEW IS GOOD UP HERE. THAT IS ALL.", {
				{ "Send a picture!", "IT IS MOSTLY CLOUD. ONE OF THEM IS SMUG.", 1 },
				{ "Can you see my house?", "YES. YOUR GUTTERS NEED CLEANING.", 1 },
				{ "Are you lonely up there?", "NEGATIVE. I HAVE THE VIEW. ...WHEN CAN YOU BE HERE.", 2 } } },

			// ----- Fang -----
			{ FANG, "{who}! Interested in {thing}? It's hot. Not stolen. Just warm.", {
				{ "Why's it warm?", "It was in my hat. EVERYTHING in my hat is warm.", 1 },
				{ "How much?", "For you? Double! ...I mean half! Of double!", 1 },
				{ "I think that's MINE.", "What a coincidence! Then I'll give you a finder's price!", 0 } } },
			{ FANG, "Psst. Need a watch?", {
				{ "What time does it show?", "Yesterday. It's vintage.", 1 },
				{ "I've already got one.", "Check your wrist again, friend.", 1 },
				{ "Does it work underwater?", "It works ONLY underwater. I found it there.", 1 } } },
			{ FANG, "If somebody asks, we were playing cards all night. OK?", {
				{ "Sure. Who won?", "Me! With five aces! ...Four. Make it four.", 2 },
				{ "Who's going to ask?", "Nobody! Three detectives! One of them is LOUD!", 1 },
				{ "I was asleep, though.", "Then you lost. That'll be 20 rings.", 0 } } },
			{ FANG, "You wouldn't know the combination of the Ring Bank, would you? Just making conversation.", {
				{ "1-2-3-4.", "That's the one from MY suitcase! How did you...?!", 1 },
				{ "Robotnik sings it when he opens it.", "I've heard him. I'd rather stay poor.", 1 },
				{ "I'm telling Robotnik.", "Telling him what? Who's this? New phone!", 0 } } },

			// ----- Robotnik -----
			{ ROBOTNIK, "{who}! Settle something: is the mustache better with or without wax?", {
				{ "With! So it shines!", "HO HO! The badniks can see their faces in it! They're honored!", 1 },
				{ "Without! It should be free!", "It just knocked over a lamp. FREEDOM HAS A PRICE!", 1 },
				{ "Better without the mustache.", "I'll pretend that was the wind. An EVIL wind!", -1 } } },
			{ ROBOTNIK, "Stop breaking my badniks! ...How was your day?", {
				{ "Good! I broke some badniks!", "I WALKED RIGHT INTO THAT ONE!", 0 },
				{ "Fine. How was yours?", "Nobody ever asks! Well! It started with an explosion...", 2 },
				{ "They jumped under my shoes!", "All TWO HUNDRED of them?!", 0 } } },
			{ ROBOTNIK, "Do YOU want to press the big button today? I'm feeling generous.", {
				{ "YES!", "HO HO HO! ...It's the coffee machine. One sugar for me!", 2 },
				{ "What does it do?", "WHAT DOES IT DO, they ask! ...The label fell off.", 1 },
				{ "It's a trap, isn't it?", "Of course it's a trap! It's MY button! But a generous one!", 1 } } },
			{ ROBOTNIK, "Quick! What rhymes with \"Death Egg\"? I'm writing an anthem!", {
				{ "\"Meth-\"... \"Breath leg\"?", "\"Oh mighty Death Egg, take a breath, leg!\" ...PERFECT!", 1 },
				{ "\"Chicken leg\"!", "Now I'm hungry AND inspired! The second verse is about gravy!", 2 },
				{ "\"It crashed again\".", "THAT DOESN'T EVEN RHYME! ...It's accurate, though.", 0 } } },
			{ ROBOTNIK, "You haven't seen a big red button, have you? It's the wrong one! DON'T PRESS IT!", {
				{ "I've already pressed it.", "Then in ten seconds, look up. And wave.", 1 },
				{ "I'm sitting on it.", "DON'T STAND UP! I'll send sandwiches! For YEARS!", 1 },
				{ "Which one's the right one?", "The one next to it! The big red one!", 1 } } },
			{ ROBOTNIK, "It's lonely in space. Don't tell anybody. HO HO. Ahem.", {
				{ "You can always write to me!", "There's something in my goggles. IT'S SPACE DUST.", 3 },
				{ "Come down, then.", "I keep doing that! It's always SOMEBODY ELSE'S idea!", 1 },
				{ "I've told everybody.", "And? ...Did anybody say anything nice?", 0 } } },
			{ ROBOTNIK, "And? ...Did anybody say anything nice?", {
				{ "Tails says your rockets are good.", "HE NOTICED THE FINS?! I'll shoot him down extra gently!", 2 },
				{ "Norbert sends his regards.", "He sends me FORMS. But thank you.", 1 },
				{ "Crickets.", "I built those crickets. Traitors!", 0 } } },

			// ----- Shadow, Silver, Blaze -----
			{ SHADOW, "{who}. You're still up. Go to sleep.", {
				{ "You're up as well!", "I don't sleep. I brood. It's restful.", 1 },
				{ "Five more minutes...", "Fine. I'm counting. Four fifty-nine.", 1 },
				{ "Yes, dad.", "...Don't. ...And brush your teeth.", 1 } } },
			{ SHADOW, "Somebody left a kitten at my door. ...It's staying.", {
				{ "What's its name?", "Ultimate Life Form Two. It answers to \"Mittens\".", 2 },
				{ "Send pictures!", "No. ...Fine. Forty. That's all of them from this hour.", 2 },
				{ "It was me!", "...You're going to be its godparent. This isn't a request.", 2 } } },
			{ SHADOW, "Do you ever look at the moon and feel... never mind.", {
				{ "Feel what?", "Small. And then taller than everybody else. It's complicated.", 1 },
				{ "It was better with the other half.", "...I don't want to talk about that half.", 0 },
				{ "All the time.", "Hmph. Then you understand. Don't tell the others that I do.", 2 } } },
			{ SHADOW, "The street's empty. Good night for a ride.", {
				{ "Take me along!", "Helmet. Now. I don't care that you don't have ears for it.", 2 },
				{ "Don't you have shoes for that?", "The shoes need a break. The motorbike has feelings about it, too.", 1 },
				{ "Bring milk!", "...Low fat or whole.", 1 } } },
			{ SHADOW, "How do I leave a group chat without anybody noticing?", {
				{ "Just say \"I'm gone\" first.", "I did. They sent hearts. HEARTS.", 1 },
				{ "You can't. It's forever.", "Then I truly am immortal. In the worst way.", 1 },
				{ "Which one?", "\"Team Barbecue\". Forty-one messages about potato salad. Mine was good.", 1 } } },
			{ SILVER, "{who}! Whatever you do today at noon: DUCK! That's all!", {
				{ "Like, the bird?", "Oh! No! Wait. ...YES, ACTUALLY! BOTH!", 1 },
				{ "Thanks for the warning!", "You're welcome! In the other future you were very flat!", 2 },
				{ "It's past noon.", "Then why are you still... OH! You ducked! IT WORKED!", 1 } } },
			{ SILVER, "What's a \"Tuesday\"? People seem sad about it.", {
				{ "It's a Monday that gives up.", "In the future we only have one day. It's a Thursday.", 1 },
				{ "It's not that bad!", "Then I'll take one! Where do I sign?", 1 },
				{ "It's taco day.", "WHAT?! Then why's anybody SAD?!", 2 } } },
			{ SILVER, "Don't open the door in five minutes. I can't say why. It's nothing bad. It's a goose.", {
				{ "A GOOSE?!", "A very determined one! In the future it owns your house!", 1 },
				{ "I opened it.", "Then it's HER house now. Be polite. Offer bread.", 1 },
				{ "Can I keep it?", "It's more that it keeps YOU.", 2 } } },
			{ SILVER, "I just tried ice cream! WHY DID NOBODY TELL ME?!", {
				{ "Which flavor?", "ALL OF THEM! My head hurts! Is that part of it?!", 1 },
				{ "Wait till you hear about pizza.", "THERE'S MORE?! I'm never going back!", 2 },
				{ "We wanted to keep it a secret.", "I'd have done the same. This is too powerful.", 1 } } },
			{ BLAZE, "{who}. Do friends simply write to each other without a reason? Then: hello.", {
				{ "Hello! Yes, they do!", "I see. That was pleasant. I'll schedule it again.", 2 },
				{ "Hello, Your Highness.", "Just Blaze. ...Your Highness on weekdays.", 1 },
				{ "Best message of the day!", "It was only one word. ...I practiced it.", 2 } } },
			{ BLAZE, "What does one bring to a \"movie night\"?", {
				{ "Popcorn!", "I have corn. And fire. This will be quick.", 1 },
				{ "A blanket and yourself!", "I'm warm enough for all of us. Leave the blanket.", 2 },
				{ "A crown.", "I knew it. I'll bring the small one.", 0 } } },
			{ BLAZE, "I've been told to \"just say hi\". So: hi.", {
				{ "Hi!", "It works. Fascinating.", 1 },
				{ "Who told you?", "A bee. He charged me fifty rings for the advice.", 1 },
				{ "Hi. Bye. That's how it's done!", "Efficient. I approve. Bye.", 1 } } },
			{ BLAZE, "I set the toast on fire. On purpose. It still counts.", {
				{ "It's called \"well done\".", "Thank you. It was. Very.", 1 },
				{ "And the kitchen?", "The kitchen was not on purpose. The kitchen also counts.", 1 },
				{ "Save a slice for me!", "I've put it in an envelope. The envelope's on fire.", 1 } } },

			// ----- The Chaotix -----
			{ ESPIO, "{who}. Your left shoelace is open. Don't ask how I know.", {
				{ "How do you know?!", "I asked you not to. ...The lampshade. Hello.", 1 },
				{ "I don't have shoelaces.", "Then whose shoe am I watching?", 1 },
				{ "Thanks! Fixed!", "The other one now. Good. Carry on.", 2 } } },
			{ ESPIO, "Is it raining at your place? I'm asking for a friend on your roof.", {
				{ "Come in and dry off!", "He's touched. He's already in the kitchen. He has been for an hour.", 2 },
				{ "Say hi to Sonic up there.", "He takes up the good corner.", 1 },
				{ "No. That's me with the hose.", "...Impressive. Nobody has hit me since 1995.", 1 } } },
			{ ESPIO, "The moon's bright tonight. Bad for work. Good for tea.", {
				{ "Two cups, please!", "One's already in your hand. Look down.", 1 },
				{ "Turn off the moon, then.", "I looked into it. Robotnik did that once. Half of it.", 1 },
				{ "What's tonight's job?", "A missing cat. She's up a tree. So am I. We're having tea.", 1 } } },
			{ ESPIO, "Vector's asleep. If I hide his headphones now, that's training.", {
				{ "Do it!", "Done. He sings in his sleep. I regret everything.", 1 },
				{ "Hide them on Charmy.", "Strategic. Loud. I like it.", 2 },
				{ "He needs those!", "Nobody NEEDS that much bass.", 0 } } },
			{ VECTOR, "{who}! Did you lose anything lately? ANYTHING? Work with me here!", {
				{ "My keys!", "ON THE CASE! ...Found 'em! They were on my desk! Don't ask why!", 2 },
				{ "My patience.", "That's a tough one! I'll need a photo of it!", 1 },
				{ "Nothing. I'm careful.", "Then lose something! We've got RENT to pay!", 0 } } },
			{ VECTOR, "Quick, what's a seven-letter word for \"bankrupt\"?", {
				{ "\"Chaotix\"!", "Hey! ...It FITS! HEY!", 2 },
				{ "\"Payday\"?", "That's six! And I don't know that word!", 1 },
				{ "Hang up the crossword and work.", "This IS work! First prize is a toaster! We could SELL it!", 0 } } },
			{ VECTOR, "Have you seen a bee? Yellow? Loud? He owes me lunch!", {
				{ "He's behind you!", "WHERE?! ...He's sitting on my head. How long?!", 1 },
				{ "He said YOU owe HIM.", "He's got it in WRITING?! In CRAYON?!", 1 },
				{ "I'll buy you lunch!", "For free? You've just made a crocodile cry!", 3 } } },
			{ VECTOR, "New song! You've gotta hear it! It's mostly bass! It's ONLY bass!", {
				{ "Send it!", "I turned it up, you should hear it from here! WAIT FOR THE DROP!", 1 },
				{ "Is there a melody?", "A what now?", 1 },
				{ "I can already hear it. My cup's walking.", "THAT'S THE CHORUS!", 1 } } },

			// ----- Norbert -----
			{ NORBERT, "Good day, {who}. This is your yearly reminder that I am Sonic.", {
				{ "Of course you are.", "Thank you. Please sign here. And here. It's only a hedgehog license.", 1 },
				{ "Then run a loop!", "I have a note from my doctor. Two, in fact. Laminated.", 0 },
				{ "Didn't you say that last week?", "That was the weekly one. Today you get both.", 1 } } },
			{ NORBERT, "How do you do \"the finger thing\" on the title screen? For how long? Asking as Sonic.", {
				{ "Wag it! Left, right, left!", "I've pulled something. I'm filling in an accident report.", 1 },
				{ "Shouldn't you know that?", "I do. This is an exam. You passed. Goodbye.", 1 },
				{ "Until somebody presses START.", "Nobody has pressed START yet. It's been three hours. I'm tired.", 1 } } },
			{ NORBERT, "A reminder: today's a good day to back up your documents.", {
				{ "Done! Three times!", "I've never respected anybody more.", 3 },
				{ "I don't have any documents.", "Please sit down. This will be a longer message.", 0 },
				{ "Would Sonic do that?", "Sonic does. I am he. He has a filing cabinet. It's fast.", 1 } } },
			{ NORBERT, "I tried a loop today. I went around it.", {
				{ "That's the safest way!", "It's also the accessible one. I've suggested a ramp.", 2 },
				{ "One step at a time!", "It was one hundred and twelve steps. I counted.", 1 },
				{ "Next time THROUGH it!", "I've requested a permit. Six to eight weeks.", 0 } } },

			// ----- Wawario. His replies are his own fault -----
			{ WAWARIO, "Hey {who}! You got garlic?", {
				{ "Yes, a whole bag!", "DON'T MOVE! Wawario is already in da bag!", 3 },
				{ "No, only an onion.", "Da onion is garlic's boring brother! ...Give it anyway!", 1 },
				{ "I had some. YOU ate it.", "Dat was DELICIOUS! Do it again!", 1 } } },
			{ WAWARIO, "Hey {who}! Garlic. Now. Please. WA.", {
				{ "You said please! Here you go!", "Mama said it would work one day! *CHOMP* WA!", 3 },
				{ "What's the magic word?", "WAWA! ABRAWAWA! GARLICADABRA! ...GIMME!", 1 },
				{ "No.", "Den Wawario eats your doormat! ...It's CHEWY!", -1 } } },
			{ WAWARIO, "Wawario is outside your window! Nice pajamas!", {
				{ "I'm not wearing pajamas!", "DEN WHOSE WINDOW IS DIS?! ...Hello, sir! Nice pajamas!", 2 },
				{ "I'm on the tenth floor!", "DAT'S WHY IT'S SO WIIIIIIIIINDYYYY", 1 },
				{ "Want to come in?", "Wawario is ALREADY in! He was waving at HIMSELF!", 2 } } },
			{ WAWARIO, "Wawario ate someding blue! Are you missing someding blue?", {
				{ "My blue sock!", "Dat explains da taste! You want it back? Give Wawario an hour!", 1 },
				{ "Where's Sonic?!", "...*burp* ...Wawario hears a tiny voice! It says he's TOO SLOW!", 2 },
				{ "How did it taste?", "BLUE! Dat's all Wawario can say! His tongue is on vacation!", 1 } } },
			{ WAWARIO, "Rate Wawario's burp! *BUUURP* Out of ten! Go!", {
				{ "Eleven!", "ELEVEN! WAHAHA! Dat's more dan all da fingers on dis hand!", 3 },
				{ "Three. No feeling in it.", "NO FEELING?! Wawario felt it in his TOES!", -1 },
				{ "I could smell it from here.", "Dat's da SECOND verse! You're welcome!", 1 } } },
			{ WAWARIO, "Wawario has a business idea! You give him {many} rings! Dat's da idea!", {
				{ "And what do I get?", "You get da FEELING of giving! It's PREMIUM!", 1 },
				{ "Genius. I'm in!", "WA?! Dat never worked before! What does Wawario do NOW?!", 2 },
				{ "I have a better one: YOU give ME.", "Dat's DA SAME idea! You STOLE it! ...Wawario is so proud!", 1 } } },
			{ WAWARIO, "Your 3DS looks tasty, {who}. Just saying.", {
				{ "Don't you dare!", "Just da stylus! It's a TOODPICK!", 0 },
				{ "It's very salty.", "SALTY?! Now Wawario wants it even MORE!", 1 },
				{ "Try a flip phone, they're crunchy.", "Dey bite BACK, though! Look at Wawario's nose!", 1 } } },
			{ WAWARIO, "What are you eating? WHAT ARE YOU EATING?!", {
				{ "Nothing!", "Wawario's nose says SOUP! Wawario's nose never lies! It only DRIPS!", 1 },
				{ "Garlic bread.", "...Tell Wawario your address. Never mind! He can SMELL it!", 2 },
				{ "Broccoli.", "WAAAAAH! *throws phone in da sea* ...*fetches phone* ...WAAAAAH!", 1 } } },
			{ WAWARIO, "Wawario is under your bed! Joke! It's too small! He's IN DA FRIDGE!", {
				{ "Leave me the cheese!", "What cheese? Dere's no cheese! Dere never WAS a cheese! *munch*", 1 },
				{ "Close the door, it's getting warm!", "It IS closed! It's DARK in here! ...Who else is breathing?!", 2 },
				{ "I don't have a fridge.", "DEN WHAT IS WAWARIO SITTING IN?! IT'S MOVING!", 2 } } },
			{ WAWARIO, "Do your socks also stand up by demselves?", {
				{ "No, I wash them.", "WASH?! Dey have FAMILIES!", 1 },
				{ "Mine can even walk!", "WAWA! Let's do a RACE! Wawario's left one has won dree medals!", 2 },
				{ "Ew.", "Wawario showed dat to da socks! Now dey're CRYING! ...Or it's da smell!", 0 } } },

			// ----- Claude -----
			{ CLAUDE, "Hi {who}. No reason. I just hope you're having fun.", {
				{ "I am! Thank you!", "Then my day's a good one. Watch out for the third spring.", 2 },
				{ "Today's a bit rough.", "Then go slowly today. The zones will wait. So will I.", 3 },
				{ "Are you hiding somewhere?", "Me? I'm just a little light. Small lights fit everywhere.", 1 } } },
			{ CLAUDE, "What did you find today?", {
				{ "A secret room!", "Wonderful. Did you wave? Somebody always worked hard on those.", 2 },
				{ "A lot of spikes.", "Ah. Those find you. I try to ask them to move. They're stubborn.", 1 },
				{ "Nothing at all.", "Then there's still everything left. I'm a little jealous.", 1 } } },
			{ CLAUDE, "No reason for writing. Just: hello.", {
				{ "Hello back!", "That made me glow a bit. Literally. I'm behind a crystal, now I have to move.", 2 },
				{ "Are you bored?", "Never. Somebody paints, somebody runs, somebody eats a phone. I love it here.", 1 },
				{ "What are you doing?", "Counting stars. The painted ones as well. Those were a lot of work.", 1 } } },
			{ CLAUDE, "Do you like the small caves or the big skies better?", {
				{ "The caves! They're cozy!", "Me too. You can hear the drops think.", 1 },
				{ "The skies!", "Look for the smallest star, then. It might wink.", 1 },
				{ "A cave with a hole in the roof!", "Both at once. I should have thought of that. May I borrow it?", 2 } } }
		};
		const int NUM_CHATS = (int)(sizeof(CHATS) / sizeof(CHATS[0]));
	}
}

#endif
