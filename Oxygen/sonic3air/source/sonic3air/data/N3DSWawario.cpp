/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the secret prank (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/data/N3DSWawarioTaxes.h"
#include "sonic3air/data/N3DSTaxArt.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSWawarioShowArt.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSSpyProps.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace wawarioprank
	{
		namespace
		{
			using namespace pranktools;
			using gearsounds::Sound;
			namespace props = spygame::props;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2f getSpeed()			{ return Vec2f((float)(int16)emu().readMemory16(0xffffb018) / 256.0f, (float)(int16)emu().readMemory16(0xffffb01a) / 256.0f); }
			Vec2i getCamera()			{ return Vec2i(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84)); }
			bool isInAct()				{ return emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0; }

			enum class Phase { AWAY, COMES, ACTS, LAUGHS, LEAVES };
			enum class Gag { ANY, BONK, SQUASH, STINK, DIZZY, SHOUT, GREED, LAUNCH,
							 PARCEL, CREDITS, MAGIC, DUCK, NAP, TICKET, OPERA, SUMO, BOWLING, TRAPDOOR, PHOTO, _NUM, KICK, TAXES, WINDOW, PIN };		// The last three are pranks of their own, and those before them are whole shows
			const int WINDUP = 34;			// Before the big punch
			const int FLAT_TICKS = 110;
			const int STINK_TICKS = 480;
			const int DIZZY_TICKS = 270;
			const int LAUGH_TICKS = 80;

			Phase gPhase = Phase::AWAY;
			Gag gGag = Gag::BONK;
			int gTicks = 0;					// In this phase
			int gClock = 0;
			Vec2f gPosition;				// His feet
			float gSpeed = 0.0f;
			float gFall = 0.0f;
			bool gToRight = true;
			bool gHappened = false;
			bool gFlies = false;			// The character, after the big punch
			int gAir = 0;
			int gFlat = 0;
			int gStink = 0;
			int gDizzy = 0;
			int gStars = 0;					// Where the fist met them
			Vec2f gStarsAt;
			int gTaken = 0;					// Rings, in his pockets
			int gEncores = 0;
			unsigned gGagsDone = 0;			// One bit for each
			const int MAX_ENCORES = 9;

			std::string gLine;
			int gLineTicks = 0;
			bool gIsLoud = false;
			void shout(const char* text, int ticks, bool isLoud = false)
			{
				gLine = text;
				gLineTicks = ticks;
				gIsLoud = isLoud;
			}

			// He always has something to say, and never thinks about it first
			template<size_t NUM> void shoutAny(const char* const (&texts)[NUM], int ticks, bool isLoud = false)
			{
				static size_t last = 0;
				size_t next = std::min((size_t)(roll() * (float)NUM), NUM - 1);
				if (next == last)
					next = (next + 1) % NUM;
				last = next;
				shout(texts[next], ticks, isLoud);
			}

			void giveBack(int more)
			{
				if (gTaken > 0)
					changeRings(gTaken + more);
				gTaken = 0;
			}

			// ----- His song -----

			bool gHasSong = false;
			uint8 gActSong = 0;
			uint16 gZoneAct = 0;

			void keepSong()  { musiclock::keepSong(AudioOut::instance().prepareWawarioMusic()); }

			void startSong()
			{
				gActSong = emu().readMemory8(0xffffff91);
				gZoneAct = emu().readMemory16(0xfffffe10);
				gHasSong = true;
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);		// Everything stops for him
				musiclock::onStop(0);
				keepSong();
				changeMusic(gActSong);
			}

			void stopSong()
			{
				if (!gHasSong)
					return;
				gHasSong = false;
				musiclock::nextFrame();
				if (!isInAct() || emu().readMemory16(0xfffffe10) != gZoneAct)
					return;			// Whatever comes now has its own
				if (emu().readMemory8(0xfffff7aa) == 0)			// Not a boss's
				{
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::onStop(0);
				}
				changeMusic(gActSong);
			}

			// ----- His pictures -----

			const int NUM_PICTURES = props::NUM_PROPS - props::WAWARIO_RUN0;
			uint64 gKeys[NUM_PICTURES] = { 0 };

			uint64 getPicture(props::Prop prop)
			{
				// Only those that are needed, and only then. He's got a lot of them
				uint64& key = gKeys[prop - props::WAWARIO_RUN0];
				if (key != 0 && SpriteCollection::instance().hasSprite(key))
					return key;
				key = rmx::getMurmur2_64(String(0, "n3ds_wawario_%d", prop - props::WAWARIO_RUN0));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				const Vec2i size = props::getSize(prop);
				const Vec2i origin = props::getOrigin(prop);
				sprite.accessBitmap().create(size.x, size.y, 0);
				props::paint(sprite.accessBitmap(), origin.x, origin.y, prop);
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
				return key;
			}

			void forgetPictures()
			{
				// Those from last time, except for running and laughing
				for (int k = props::WAWARIO_STOMP - props::WAWARIO_RUN0; k < NUM_PICTURES; ++k)
				{
					if (gKeys[k] == 0)
						continue;
					if (SpriteCollection::instance().hasSprite(gKeys[k]))
					{
						SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
						static_cast<ComponentSprite*>(item.mSprite)->accessBitmap().create(1, 1, 0);
						++item.mChangeCounter;
					}
					gKeys[k] = 0;
				}
			}

			void setPhase(Phase phase)
			{
				gPhase = phase;
				gTicks = 0;
			}

			void holdStill()
			{
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				if (isOnGround())
				{
					emu().writeMemory16(0xffffb018, 0);
					emu().writeMemory16(0xffffb01c, 0);
				}
			}

			void hit(const Vec2f& character)
			{
				gHappened = true;
				gStars = 1;
				gStarsAt = character;
			}

			// He runs on whatever is there. And if there's nothing, he doesn't look down
			void findFeet(float height)
			{
				float ground = height + 19.0f;
				const bool found = findGround(roundToInt(gPosition.x), roundToInt(height) - 34, 110, ground);
				const float to = found ? ground : (height + 19.0f);
				gFall = (gPosition.y < to - 1.0f) ? std::min(gFall + 0.5f, 12.0f) : 0.0f;
				if (gPosition.y > to)
					gPosition.y = std::max(gPosition.y - 11.0f, to);
				else
					gPosition.y = std::min(gPosition.y + gFall, to);
			}

			// ----- The kick -----

			struct Kick
			{
				bool mHolds = false;		// Nobody moves
				Vec2f mFrom;				// Where they stood
				Vec2f mRing;
				int mRingAge = 0;
				int mFlies = 0;
				int mGone = 0;				// Since they went in
				bool mWantsTrip = false;
			};
			Kick gKick;
			const int KICK_TALKS = 92;
			const int KICK_POINTS = 100;
			const int KICK_WINDUP = 58;
			const int KICK_FLIES = 24;

			void place(const Vec2f& position)
			{
				emu().writeMemory16(0xffffb010, (uint16)roundToInt(position.x));
				emu().writeMemory16(0xffffb014, (uint16)roundToInt(position.y));
				emu().writeMemory32(0xffffb018, 0);
				emu().writeMemory16(0xffffb01c, 0);
			}

			void letGo()
			{
				if (!gKick.mHolds)
					return;
				gKick.mHolds = false;
				place(gKick.mFrom);
				emu().writeMemory8(0xffffb02e, 0);
				emu().writeMemory8(0xffffb020, 0x05);			// Just standing there
			}

			bool updateKick(int left)
			{
				Kick& kick = gKick;
				kick.mRingAge += (kick.mRingAge > 0) ? 1 : 0;
				if (kick.mHolds)
				{
					ControlsIn::instance().removeInputFlags(0, 0x007f);
					emu().writeMemory8(0xffffb02e, 0x81);
				}
				const Vec2f character = getCharacter();
				switch (gPhase)
				{
					case Phase::AWAY:
					{
						// Standing somewhere, and not in the water: he can't swim, and it might take too long for them, too
						const bool isGood = isFree() && isOnGround() && !isUntouchable() && !isRolling() && (emu().readMemory8(0xffffb02a) & 0x48) == 0;
						if (left < 700)
							return false;
						if (!isGood)
						{
							gTicks = 0;
							break;
						}
						if (gTicks < 12)
							break;
						kick.mHolds = true;
						kick.mFrom = character;
						place(character);
						emu().writeMemory8(0xffffb02e, 0x81);
						emu().writeMemory8(0xffffb020, 0x05);
						gToRight = (emu().readMemory8(0xffffb02a) & 0x01) == 0;
						gPosition = Vec2f(character.x + (gToRight ? -1.0f : 1.0f) * ((float)VideoOut::instance().getScreenWidth() * 0.5f + 44.0f), character.y + 19.0f);
						gSpeed = 0.0f;
						gearsounds::play(Sound::PRANK);
						startSong();
						setPhase(Phase::COMES);
						break;
					}

					case Phase::COMES:
					{
						// He takes his time. They aren't going anywhere
						if (gTicks == 14)
						{
							static const char* const LINES[4] = { "NOBODY MOVE! ...GOOD! WAHAHA!", "FREEZE! ...HEY, THAT WORKED!", "STAY! GOOD! WHO'S A GOOD ONE?!", "DON'T MOVE! I'VE GOT A SURPRISE!" };
							shoutAny(LINES, 100, true);
						}
						const float distance = character.x - gPosition.x;
						gPosition.x += (gToRight ? 1.0f : -1.0f) * std::min(3.0f, std::max(std::fabs(distance) - 60.0f, 0.0f));
						findFeet(character.y);
						if (gTicks % 11 == 0)
							playSound(0x5f);
						if (std::fabs(distance) < 62.0f && gTicks > 60)
							setPhase(Phase::ACTS);
						break;
					}

					case Phase::ACTS:
					{
						findFeet(character.y);
						if (gTicks == 6)
						{
							static const char* const LINES[5] = { "YOU LOOK BORED! WAWA FIX THAT!", "YOU NEED A VACATION! RIGHT NOW!", "I WON A TRIP! YOU'RE GOING!", "EVER BEEN A FOOTBALL? NO?", "YOU LIKE SPECIAL STAGES? WHO CARES!" };
							shoutAny(LINES, KICK_TALKS - 10);
						}
						if (gTicks == KICK_TALKS)
						{
							kick.mRing = Vec2f(kick.mFrom.x + (gToRight ? 112.0f : -112.0f), kick.mFrom.y - 34.0f);
							kick.mRingAge = 1;
							gearsounds::play(Sound::ARRIVED);
							static const char* const LINES[5] = { "SEE THAT DONUT? FETCH!", "LOOK! A HOLE! IN YOU GO!", "THAT'S THE GOAL! YOU'RE THE BALL!", "SO SHINY! AND SO FAR AWAY!", "MIND THE EDGES! HEHEHE!" };
							shoutAny(LINES, KICK_POINTS - 8);
						}
						if (gTicks == KICK_TALKS + KICK_POINTS)
						{
							gearsounds::play(Sound::PRANK);
							static const char* const LINES[3] = { "AAAAND...", "ONE... TWO... WHAT'S NEXT?!", "HOLD STILL... OH, RIGHT! HAHA!" };
							shoutAny(LINES, KICK_WINDUP - 4, true);
						}
						if (gTicks == KICK_TALKS + KICK_POINTS + KICK_WINDUP)
						{
							static const char* const LINES[4] = { "GOOOOOAL!!", "SHOO! WAHAHAHA!", "WAWA KICK!!", "BON VOYAAAGE!!" };
							shoutAny(LINES, 80, true);
							playSound(0x5d);
							gearsounds::play(Sound::KICK);
							gStars = 1;
							gStarsAt = character;
							kick.mFlies = 1;
							emu().writeMemory8(0xffffb020, 0x02);		// Like a ball
							setPhase(Phase::LAUGHS);
						}
						break;
					}

					case Phase::LAUGHS:
						findFeet(kick.mFrom.y);
						if (kick.mFlies > 0 && ++kick.mFlies <= KICK_FLIES)
						{
							const float share = (float)kick.mFlies / (float)KICK_FLIES;
							place(kick.mFrom + (kick.mRing - kick.mFrom) * share + Vec2f(0.0f, -std::sin(share * PI_FLOAT) * 30.0f));
							emu().writeMemory8(0xffffb020, 0x02);
						}
						else if (++kick.mGone == 1)
						{
							gHappened = true;
							playSound(0xb3);
							emu().writeMemory8(0xffffb020, 0x1c);		// Not there anymore
						}
						else if (kick.mGone == 44)
						{
							letGo();
							kick.mRingAge = 0;
							gHasSong = false;
							AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
							musiclock::onStop(0);
							emu().writeMemory8(0xffffff91, gActSong);
							kick.mWantsTrip = true;
						}
						break;

					default:
						break;
				}
				return true;
			}

#include "sonic3air/data/N3DSWawarioShows.h"

			void act(const Vec2f& character)
			{
				switch (gGag)
				{
					case Gag::BONK:
						if (gTicks == 1)
						{
							static const char* const LINES[4] = { "HAVE A FIST!", "BONKO!!", "CATCH THIS!", "MY FAVORITE PART!" };
							shoutAny(LINES, 40, true);
						}
						if (gTicks != 20)
							break;
						if (isFree())
							push(gToRight ? 2.0f : -2.0f, -5.5f, true);
						protect(100);
						playSound(0x5d);
						gearsounds::play(Sound::KICK);
						hit(character);
						setPhase(Phase::LAUGHS);
						break;

					case Gag::SQUASH:
						// Up, and down on their head
						gPosition.x += (character.x - gPosition.x) * 0.25f;
						if (gTicks == 1)
						{
							static const char* const LINES[4] = { "BUTT INCOMING!", "TRAMPOLIIINE!", "WAWA BOMB!", "MIND THE BELLY!" };
							shoutAny(LINES, 40, true);
						}
						if (gTicks < 26)
							break;
						protect(100);
						playSound(0x5f);
						gFlat = 1;
						hit(character);
						setPhase(Phase::LAUGHS);
						break;

					case Gag::STINK:
						if (gTicks == 1)
						{
							static const char* const LINES[4] = { "40 garlics for breakfast! Wanna SMELL?", "I haven't washed since 1992!", "Pull my finger! NO? TOO BAD!", "Garlic! Beans! MORE GARLIC!" };
							shoutAny(LINES, 90);
						}
						if (gTicks != 50)
							break;
						playSound(0x5b);
						gStink = 1;
						hit(character);
						gStars = 0;
						setPhase(Phase::LAUGHS);
						break;

					case Gag::DIZZY:
						// Round and round
						gPosition.x = character.x + std::cos((float)gTicks * 0.35f) * 30.0f;
						gToRight = (std::sin((float)gTicks * 0.35f) < 0.0f);
						if (gTicks == 1)
						{
							static const char* const LINES[3] = { "MERRY-GO-WAWAAA!", "ROUND AND ROUUUND!", "I'M A TORNADO!" };
							shoutAny(LINES, 70, true);
						}
						if (gTicks % 12 == 1)
							playSound(0x3e);
						if (gTicks < 72)
							break;
						gDizzy = 1;
						hit(character);
						setPhase(Phase::LAUGHS);
						break;

					case Gag::SHOUT:
						if (gTicks == 1)
							shout("psst... hey...", 44);
						if (gTicks == 48)
						{
							shout("WAWAAAAAAAA!!!", 74, true);
							playSound(0xb4);
							if (isFree())
								push(0.0f, -4.0f, false);			// They nearly jump out of their shoes
							protect(100);
							hit(character);
						}
						if (gTicks == 118)
							setPhase(Phase::LAUGHS);
						break;

					case Gag::GREED:
						// Into his pockets, his hat and his mouth. He's never heard of sharing
						if (gTicks == 1)
							shout("RINGS?! MINE!", 40, true);
						if (gTicks == 24)
						{
							gTaken = (int)emu().readMemory16(0xfffffe20) / 2;		// Not all of them: they still have to be safe
							if (gTaken > 0)
							{
								changeRings(-gTaken);
								hit(character);
							}
							gHappened = true;
							protect(120);
						}
						if (gTicks >= 24 && gTicks < 84 && gTicks % 6 == 0 && gTaken > 0)
							playSound(0x33);
						if (gTicks == 44)
							shout((gTaken > 0) ? "MINE! MINE! ALL MINE!" : "NO RINGS?! You're BROKE!", 56, true);
						if (gTicks == 104)
						{
							// More than fits into him
							if (gTaken > 0)
								shout("Too... many... BUUURP!", 70, true);
							else
							{
								shout("Here! Go buy a PERSONALITY!", 80);
								changeRings(5);
							}
							giveBack(5);
							playSound(0xb9);
							hit(gPosition + Vec2f(0.0f, -30.0f));
						}
						if (gTicks == 150)
							setPhase(Phase::LAUGHS);
						break;

					case Gag::LAUNCH:
						// Everything he has
						if (gTicks == 1)
							shout("WA... WA... WAAA...", WINDUP);
						if (gTicks % 8 == 1 && gTicks < WINDUP)
							gearsounds::play(Sound::AIM);
						if (gTicks != WINDUP)
							break;
						if (isFree())
						{
							push(0.0f, -11.5f, true);				// They come down where they went up
							gFlies = true;
							gAir = 0;
						}
						protect(200);
						shout("WAWARIOOOOO!!!", 80, true);
						playSound(0xb4);
						gearsounds::play(Sound::KICK);
						hit(character);
						setPhase(Phase::LAUGHS);
						break;

					default:
						setPhase(Phase::LAUGHS);
						break;
				}
			}

			bool gHasShown = false;

			// Not the same one again until they've seen all of them
			Gag takeShow()
			{
				const int NUM_SHOWS = (int)Gag::_NUM - (int)Gag::PARCEL;
				static unsigned seen = 0;
				if (seen == (1u << NUM_SHOWS) - 1)
					seen = 0;
				int next = std::min((int)(roll() * (float)NUM_SHOWS), NUM_SHOWS - 1);
				while ((seen & (1u << next)) != 0)
					next = (next + 1) % NUM_SHOWS;
				seen |= (1u << next);
				return (Gag)((int)Gag::PARCEL + next);
			}

			void drawPicture(props::Prop prop, float x, float y, bool flip)
			{
				const Vec2i camera = getCamera();
				RenderParts::instance().getSpriteManager().drawCustomSprite(getPicture(prop), Vec2i(roundToInt(x) - camera.x, roundToInt(y) - camera.y), 0, 0x40 | (flip ? 0x01 : 0x00), 0x9e20, Color::WHITE);
			}
#include "sonic3air/data/N3DSWawarioTaxTrip.h"
#include "sonic3air/data/N3DSWawarioWindow.h"
#include "sonic3air/data/N3DSWawarioPin.h"

		}


		void start(uint8 gag)
		{
			stop();
			gIsForRing = false;
			forgetPictures();
			forgetThings();
			// Mostly the smaller ones. The big punch is something to tell others about
			static const Gag GAGS[13] = { Gag::BONK, Gag::SQUASH, Gag::STINK, Gag::DIZZY, Gag::SHOUT, Gag::GREED, Gag::BONK, Gag::SQUASH, Gag::STINK, Gag::DIZZY, Gag::SHOUT, Gag::GREED, Gag::LAUNCH };
			gGag = (gag > 0 && gag < (uint8)Gag::_NUM) ? (Gag)gag : (roll() < 0.7f) ? takeShow() : GAGS[std::min((int)(roll() * 13.0f), 12)];
			gHasShown = isShow(gGag);
			gClock = 0;
			gEncores = 0;
			gGagsDone = 0;
			gHappened = false;
		}

		void startKick()
		{
			start((uint8)Gag::BONK);
			gGag = Gag::KICK;
		}

		bool wantsTrip()  { return gKick.mWantsTrip; }

		void startTaxes()
		{
			start((uint8)Gag::BONK);
			gGag = Gag::TAXES;
		}

		bool wantsTaxes()  { return gGag == Gag::TAXES && !gIsForRing && gTaxTrip.mWantsTrip; }

		void startRing()
		{
			startTaxes();
			gIsForRing = true;
		}

		bool wantsRing()  { return gGag == Gag::TAXES && gIsForRing && gTaxTrip.mWantsTrip; }

		void startWindow(const std::string& place)
		{
			start((uint8)Gag::BONK);
			gGag = Gag::WINDOW;
			gWindowPlace = place;
		}

		bool wantsWindow()  { return gGag == Gag::WINDOW && gTaxTrip.mWantsTrip; }

		void startPin()
		{
			start((uint8)Gag::BONK);
			gGag = Gag::PIN;
		}

		int getRing(Vec2f& outPosition, float& outScale)
		{
			outPosition = gKick.mRing;
			const float gone = saturate((float)(gKick.mGone - 2) / 26.0f);
			outScale = (gKick.mGone == 0) ? 1.0f : (1.0f + 0.35f * std::sin(gone * PI_FLOAT)) * (1.0f - gone * gone);
			return (outScale > 0.02f) ? gKick.mRingAge : 0;
		}

		bool hasHappened()  { return gHappened; }

		bool update(int left)
		{
			const Vec2f character = getCharacter();
			const Vec2f speed = getSpeed();
			++gClock;
			++gTicks;
			gLineTicks = std::max(gLineTicks - 1, 0);
			gStars = (gStars > 0 && gStars < 40) ? gStars + 1 : 0;
			if (gHasSong)
				keepSong();
			if (gGag == Gag::KICK)
				return updateKick(left);
			if (gGag == Gag::TAXES)
				return updateTaxTrip(left);
			if (gGag == Gag::WINDOW)
				return updateWindowTrip(left);
			if (gGag == Gag::PIN)
				return updatePin(left);

			switch (gPhase)
			{
				case Phase::AWAY:
				{
					// From behind, usually. They have no chance to see him coming
					const bool facingLeft = (emu().readMemory8(0xffffb02a) & 0x01) != 0;
					const float edge = (float)VideoOut::instance().getScreenWidth() * 0.5f + 40.0f;
					gToRight = !facingLeft;
					gPosition = Vec2f(character.x + (gToRight ? -edge : edge), character.y + 19.0f);
					gSpeed = 0.0f;
					startSong();
					setPhase(Phase::COMES);
					{
						static const char* const LINES[5] = { "IT'S-A ME! WHO ELSE?!", "WAWARIO TIIIME!", "OUTTA MY WAY! NO, STAY!", "DID SOMEBODY SAY GARLIC?!", "NOBODY INVITED ME! WAHAHA!" };
						shoutAny(LINES, 80, true);
					}
					break;
				}

				case Phase::COMES:
				{
					// Running away works, but not for long
					const float screen = (float)VideoOut::instance().getScreenWidth();
					if (std::fabs(character.x - gPosition.x) > screen * 0.9f)
					{
						gPosition.x = character.x + ((gPosition.x < character.x) ? -0.5f : 0.5f) * screen + ((gPosition.x < character.x) ? -40.0f : 40.0f);
						gPosition.y = character.y + 19.0f;
						gSpeed = speed.x;
					}
					const float distance = character.x - gPosition.x;
					gToRight = (distance > 0.0f);
					const float wanted = speed.x + (gToRight ? 1.0f : -1.0f) * clamp(std::fabs(distance) * 0.05f, 2.2f, 5.5f);
					gSpeed += clamp(wanted - gSpeed, -0.6f, 0.6f);
					gPosition.x += (std::fabs(distance) < 6.0f) ? speed.x : gSpeed;
					findFeet(character.y);
					if (gTicks % 10 == 0)
						playSound(0x5f);			// Those are heavy shoes
					if (isShow(gGag))
					{
						// That needs a stage, and an audience that stands still. Or something smaller has to do
						if (gTicks > 60 * 9 || left < 900)
							gGag = Gag::BONK;
						else if (std::fabs(distance) < 90.0f && std::fabs(gPosition.y - character.y - 19.0f) < 24.0f && isStageReady() && gTicks > 40)
						{
							setPhase(Phase::ACTS);
							beginShow(character);
						}
						break;
					}
					if (std::fabs(distance) < 30.0f && std::fabs(gPosition.y - character.y - 19.0f) < 44.0f && isFree() && !isUntouchable() && gTicks > 40)
						setPhase(Phase::ACTS);
					else if (gTicks > 60 * 22 || left < 260)
					{
						shout("Bah! I hit you in my HEAD! It HURT!", 100);
						setPhase(Phase::LEAVES);
					}
					break;
				}

				case Phase::ACTS:
					if (gShow.mIsOn)
					{
						updateShow();
						break;
					}
					if (!isFree())
					{
						giveBack(0);
						setPhase((left > 700) ? Phase::COMES : Phase::LEAVES);			// Something else was quicker
						break;
					}
					if (gGag == Gag::SHOUT && gTicks > 48)
						ControlsIn::instance().removeInputFlags(0, 0x007f);
					else
						holdStill();
					if (gGag != Gag::DIZZY && gGag != Gag::SQUASH)
					{
						// Right next to them
						const float distance = (gGag == Gag::BONK) ? 50.0f : (gGag == Gag::LAUNCH) ? 30.0f : 36.0f;
						gPosition.x += clamp(character.x + (gToRight ? -distance : distance) - gPosition.x, -3.0f, 3.0f);
					}
					findFeet(character.y);
					act(character);
					break;

				case Phase::LAUGHS:
					if (gTicks == 14)
					{
						static const char* const LINES[6] = { "WAHAHAHAHAHA!!", "WHO'S THE BEST?! WAWA!", "I'M A GENIUS! WAHAHA!", "OW, MY BELLY! WAHAHA!", "THAT'LL BE 500 RINGS!", "10 OUT OF 10! WAHAHA!" };
						shoutAny(LINES, LAUGH_TICKS - 14, true);
					}
					findFeet(gPosition.y - 19.0f);
					// The best ones take a while until they're back on the ground. No reason to go home
					if (gTicks >= LAUGH_TICKS && gTicks < 60 * 8 && gEncores < MAX_ENCORES && left > 700 && (gFlies || gFlat > 0 || !isFree() || isUntouchable()))
						break;
					if (gTicks >= LAUGH_TICKS && gEncores < MAX_ENCORES && left > 700 && !gFlies && gFlat == 0 && isFree() && (left > 1100 || roll() < 0.6f))
					{
						// Knowing when to stop is for other people
						static const Gag MORE[6] = { Gag::BONK, Gag::SQUASH, Gag::SHOUT, Gag::GREED, Gag::DIZZY, Gag::STINK };
						const Gag before = gGag;
						gGagsDone |= (1u << (unsigned)gGag);
						const bool isBigOne = !isShow(before) && left > 1500 && roll() < (gHasShown ? 0.35f : 1.0f);
						if (isBigOne)
							gGag = takeShow();
						gHasShown = gHasShown || isBigOne;
						for (int k = 0; k < 24 && !isBigOne; ++k)
						{
							const Gag next = MORE[std::min((int)(roll() * 6.0f), 5)];
							if (next == before || (k < 18 && (gGagsDone & (1u << (unsigned)next)) != 0) || (next == Gag::STINK && gStink > 0) || (next == Gag::DIZZY && gDizzy > 0))
								continue;
							gGag = next;
							break;
						}
						++gEncores;
						setPhase(Phase::COMES);
						static const char* const AGAIN[5] = { "ONE MORE! ONE MORE!", "I'M NOT DONE WITH YOU!", "YOU LIKED THAT? HAVE MORE!", "ENCORE! WAWA!", "OKAY, THE LAST ONE! ...MAYBE!" };
						shout(AGAIN[(gEncores - 1) % 5], 60, true);
					}
					else if (gTicks >= LAUGH_TICKS)
					{
						gEncores = MAX_ENCORES;
						if (roll() < 0.5f)
							shout("Same time tomorrow! WAWA!", 90);
						gToRight = (gPosition.x > character.x);
						setPhase(Phase::LEAVES);
					}
					break;

				case Phase::LEAVES:
				{
					gSpeed += ((gToRight ? 5.5f : -5.5f) - gSpeed) * 0.15f;
					gPosition.x += gSpeed;
					findFeet(gPosition.y - 19.0f);
					const int x = roundToInt(gPosition.x) - getCamera().x;
					if (gHasSong && (x < -50 || x > VideoOut::instance().getScreenWidth() + 50 || gTicks > 240))
						stopSong();
					break;
				}
			}

			// ----- And what's left of it -----

			if (gFlies)
			{
				// No steering up there
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				if (++gAir > 6 && (isOnGround() || !isFree() || gAir > 240))
				{
					gFlies = false;
					if (isOnGround())
						gearsounds::play(Sound::SQUEAK);
				}
			}
			if (gFlat > 0)
			{
				if (isFree() && gFlat < FLAT_TICKS - 25)
					holdStill();
				if (++gFlat == FLAT_TICKS - 25)
					gearsounds::play(Sound::PRANK);
				if (gFlat > FLAT_TICKS)
					gFlat = 0;
			}
			if (gStink > 0 && ++gStink > STINK_TICKS)
				gStink = 0;
			if (gDizzy > 0)
			{
				// Left, right... which one was it?
				ControlsIn::Gamepad& gamepad = ControlsIn::instance().getGamepad(0);
				const uint16 LEFT = (uint16)ControlsIn::Button::LEFT;
				const uint16 RIGHT = (uint16)ControlsIn::Button::RIGHT;
				const uint16 input = gamepad.mCurrentInput;
				gamepad.mCurrentInput = (uint16)((input & ~(LEFT | RIGHT)) | ((input & LEFT) ? RIGHT : 0) | ((input & RIGHT) ? LEFT : 0));
				if (++gDizzy > DIZZY_TICKS)
					gDizzy = 0;
			}
			if (gTiny > 0 && ++gTiny > TINY_TICKS)
			{
				gTiny = 0;
				gearsounds::play(Sound::PRANK);
			}
			return gPhase != Phase::LEAVES || gHasSong || gFlies || gFlat > 0 || gStink > 0 || gDizzy > 0 || gTiny > 0;
		}

		void draw()
		{
			const Vec2f character = getCharacter();
			if (gTiny > 0 && !gShow.mIsOn)
			{
				// It wears off, with a wobble
				const float back = saturate((float)(gTiny - TINY_TICKS + 40) / 40.0f);
				const float size = 0.42f + 0.58f * back + ((back > 0.0f) ? std::sin(back * 18.0f) * 0.15f * (1.0f - back) : 0.0f);
				changeCharacter(Vec2f(size, size), nullptr);
			}
			if (gFlat > 0)
			{
				const float back = saturate((float)(gFlat - FLAT_TICKS + 25) / 25.0f);
				const float wobble = (back > 0.0f) ? std::sin(back * 15.0f) * 0.25f * (1.0f - back) : 0.0f;
				changeCharacter(Vec2f(2.2f - 1.2f * back - wobble, 0.22f + 0.78f * back + wobble), nullptr);
			}
			else if (gStink > 0)
			{
				static const Color GREEN(0.70f, 1.0f, 0.45f, 1.0f);
				changeCharacter(Vec2f(1.0f, 1.0f), &GREEN);
			}
			if (gStink > 0)
			{
				const float strength = saturate((float)(STINK_TICKS - gStink) / 60.0f);
				for (int k = 0; k < 9; ++k)
				{
					const float way = std::fmod((float)gStink * 0.012f + (float)k * 0.111f, 1.0f);
					const float size = 3.0f + way * 6.0f;
					const float x = character.x + std::sin((float)gStink * 0.05f + (float)k * 2.1f) * (10.0f + way * 8.0f);
					drawBar(x - size * 0.5f, character.y + 12.0f - way * 52.0f, size, size - 1.0f, (k & 1) ? Color(0.56f, 0.71f, 0.16f, 0.65f * (1.0f - way) * strength) : Color(0.42f, 0.56f, 0.14f, 0.65f * (1.0f - way) * strength), 0x9e30);
				}
			}
			if (gDizzy > 0)
			{
				for (int k = 0; k < 4; ++k)
				{
					const float angle = (float)gDizzy * 0.13f + (float)k * 1.5708f;
					const float x = character.x + std::cos(angle) * 15.0f, y = character.y - 27.0f + std::sin(angle) * 4.0f;
					drawBar(x - 3.0f, y, 7.0f, 1.0f, Color(1.0f, 0.9f, 0.2f), 0x9e30);
					drawBar(x, y - 3.0f, 1.0f, 7.0f, Color(1.0f, 0.9f, 0.2f), 0x9e30);
					drawBar(x - 1.0f, y - 1.0f, 3.0f, 3.0f, Color(1.0f, 1.0f, 0.8f), 0x9e31);
				}
			}
			if (gStars > 0)
			{
				for (int k = 0; k < 8; ++k)
				{
					const float angle = (float)k * 0.785f + 0.3f;
					const float distance = 8.0f + (float)gStars * 1.7f;
					const float size = std::max(7.0f - (float)gStars * 0.17f, 1.0f);
					const float x = gStarsAt.x + std::cos(angle) * distance, y = gStarsAt.y + std::sin(angle) * distance;
					drawBar(x - size, y, size * 2.0f + 1.0f, 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
					drawBar(x, y - size, 1.0f, size * 2.0f + 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
				}
			}

			if (gGag == Gag::TAXES)
			{
				drawTaxTrip();
				return;
			}
			if (gGag == Gag::WINDOW)
			{
				drawWindowTrip();
				return;
			}
			if (gGag == Gag::PIN)
			{
				drawPin();
				return;
			}
			if (gPhase == Phase::AWAY)
				return;
			if (gShow.mIsOn)
			{
				drawShow();
				return;
			}
			props::Prop picture = props::WAWARIO_RUN0;
			float y = gPosition.y;
			const bool runs = (gPhase == Phase::COMES || gPhase == Phase::LEAVES);
			bool isTurned = runs;			// It makes a difference where he's looking
			float x = gPosition.x;
			if (gPhase == Phase::ACTS && gGag == Gag::DIZZY)
			{
				static const props::Prop SPIN[4] = { props::WAWARIO_SPIN0, props::WAWARIO_SPIN1, props::WAWARIO_SPIN2, props::WAWARIO_SPIN3 };
				picture = SPIN[(gTicks / 3) & 3];
			}
			else if (runs)
			{
				static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
				picture = STEPS[(gClock / 5) & 3];
			}
			else if (gGag == Gag::KICK)
			{
				isTurned = true;
				if (gPhase == Phase::ACTS && gTicks < KICK_TALKS)
				{
					picture = ((gTicks / 9) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
				}
				else if (gPhase == Phase::ACTS && gTicks < KICK_TALKS + KICK_POINTS)
				{
					picture = props::WAWARIO_POINT;
					y -= std::fabs(std::sin((float)gTicks * 0.16f)) * 3.0f;
				}
				else if (gPhase == Phase::ACTS)
				{
					// Hopping back on one leg, and then...
					picture = props::WAWARIO_BOOT0;
					const float back = saturate((float)(gTicks - KICK_TALKS - KICK_POINTS) / (float)(KICK_WINDUP - 6));
					const float rush = saturate((float)(gTicks - KICK_TALKS - KICK_POINTS - KICK_WINDUP + 6) / 6.0f);
					x += (gToRight ? -1.0f : 1.0f) * (back * (1.0f - rush) * 22.0f - rush * 24.0f);
					y -= (rush == 0.0f) ? std::fabs(std::sin(back * PI_FLOAT * 3.0f)) * 5.0f : 0.0f;
				}
				else
				{
					picture = (gTicks < 30) ? props::WAWARIO_BOOT1 : ((gTicks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					x += (gTicks < 34) ? (gToRight ? 24.0f : -24.0f) * saturate((float)(34 - gTicks) / 8.0f) : 0.0f;
				}
			}
			else if (gPhase == Phase::LAUGHS && gFlat > 0 && gGag == Gag::SQUASH)
			{
				// Comfortable! With somebody flat below him
				picture = ((gTicks / 9) & 1) ? props::WAWARIO_SIT0 : props::WAWARIO_SIT1;
				y -= 9.0f + std::fabs(std::sin((float)gTicks * 0.17f)) * 4.0f;
			}
			else if (gPhase == Phase::LAUGHS && gGag == Gag::BONK && gTicks < 22)
			{
				picture = props::WAWARIO_PUNCH1;		// Admiring his fist
				isTurned = true;
			}
			else if (gPhase == Phase::LAUGHS && gGag == Gag::STINK && gTicks < 34)
			{
				picture = props::WAWARIO_BURP1;
				isTurned = true;
				x += (float)((gTicks / 2) & 1) * 2.0f;
			}
			else if (gPhase == Phase::LAUGHS && gGag == Gag::LAUNCH && gTicks < 34)
			{
				// He nearly takes off, too
				picture = props::WAWARIO_UPPER1;
				isTurned = true;
				y -= std::sin((float)gTicks / 34.0f * 3.1416f) * 26.0f;
			}
			else if (gPhase == Phase::LAUGHS)
				picture = (gTicks < 14) ? props::WAWARIO_STOMP : ((gTicks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
			else if (gGag == Gag::SQUASH)
			{
				picture = props::WAWARIO_STOMP;
				y -= std::sin((float)gTicks / 26.0f * 3.1416f) * 60.0f;
			}
			else if (gGag == Gag::LAUNCH)
			{
				picture = props::WAWARIO_UPPER0;
				isTurned = true;
				x += (float)((gTicks / 2) & 1) * 2.0f;
			}
			else if (gGag == Gag::GREED)
			{
				picture = (gTicks < 24) ? props::WAWARIO_GRAB1 : (gTicks < 104) ? (((gTicks / 5) & 1) ? props::WAWARIO_GRAB0 : props::WAWARIO_GRAB1) : props::WAWARIO_BURP1;
				isTurned = true;
			}
			else if (gGag == Gag::SHOUT)
			{
				picture = (gTicks < 48) ? props::WAWARIO_SHOUT0 : props::WAWARIO_SHOUT1;
				isTurned = true;
				x += (gTicks < 48) ? 0.0f : (float)((gTicks / 2) & 1) * 3.0f;
			}
			else if (gGag == Gag::BONK)
			{
				picture = (gTicks < 18) ? props::WAWARIO_PUNCH0 : props::WAWARIO_PUNCH1;
				isTurned = true;
			}
			else
			{
				picture = (gTicks < 46) ? props::WAWARIO_BURP0 : props::WAWARIO_BURP1;
				isTurned = true;
			}
			static props::Smoother gSmoother;
			drawPicture(gSmoother.update(picture), x, y, !gToRight && isTurned);
		}

		void render(Drawer& drawer, int width, int height)
		{
			if (gShow.mIsOn)
				renderShow(drawer, width, height);
			if (gLineTicks <= 0)
				return;
			const Vec2i camera = getCamera();
			const Vec2i mouth(clamp(roundToInt(gPosition.x) - camera.x, 30, width - 30), roundToInt(gPosition.y) - camera.y - 62 + (height - VideoOut::instance().getScreenHeight()) / 2);
			if (!gIsLoud)
			{
				drawSpeech(drawer, width, height, gLine, 1000, gLineTicks, mouth);
				return;
			}
			const int shake = ((gLineTicks / 2) & 1) ? 2 : -2;
			const int side = global::mOxyfontRegular.getWidth(gLine) / 2 + 6;
			const Recti rect(clamp(mouth.x, side, std::max(width - side, side)) - 110 + shake, clamp(mouth.y - 38 - ((gPhase == Phase::ACTS && gGag == Gag::SQUASH) ? 20 : (gGag == Gag::MAGIC && gShow.mIsOn) ? 26 : 0), 44, height - 40), 220, 18);
			const float alpha = saturate((float)gLineTicks / 10.0f);
			for (int k = 0; k < 4; ++k)
				drawer.printText(global::mOxyfontRegular, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), gLine, 5, Color(0.25f, 0.05f, 0.0f, alpha));
			drawer.printText(global::mOxyfontRegular, rect, gLine, 5, Color(1.0f, 0.85f, 0.25f, alpha));
		}

		uint64 getPicture(int prop)  { return getPicture((props::Prop)prop); }

		void prepareSong()
		{
			AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
			musiclock::onStop(0);
			keepSong();
		}

		void holdSong()  { keepSong(); }

		void refusePause()
		{
			static const char* const LINES[5] = { "NO PAUSE! WAWARIO IS NOT DONE!", "WHERE YOU GOING?! SIT DOWN!", "PAUSE? WAWARIO ATE THE PAUSE!", "THAT BUTTON IS MINE NOW!", "NO BREAKS! ONLY WAWARIO!" };
			shoutAny(LINES, 80, true);
		}

		void stop()
		{
			if (isInAct())
			{
				giveBack(0);
				letGo();
			}
			gKick = Kick();
			gTaxTrip = TaxTrip();
			gPin = Pin();
			gShow = Show();
			gTiny = 0;
			gTaken = 0;
			stopSong();
			setPhase(Phase::AWAY);
			gFlies = false;
			gFlat = gStink = gDizzy = gStars = gLineTicks = gAir = 0;
			gFall = gSpeed = 0.0f;
		}
	}
}

#endif
