/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's acts, one after the other (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSJourney.h"
#include "sonic3air/data/N3DSActTransit.h"
#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSMechaBoss.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSWawarioBoss.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace journey
	{
		namespace
		{
			using machine::Journey;
			using machine::Rank;
			using machine::Result;
			using machine::Reward;
			using chaos::Modifier;

			enum class Phase : uint8 { PLAYING, CARD, WAITS, AWAY, NEXT, OVER, PAGE };

			const uint8 SFX_RING = 0x33;
			const uint8 SFX_STAMP = 0x5f;
			const uint8 SFX_CASH = 0xb0;
			const uint8 SFX_BUTTON = 0x5b;
			const uint8 MUSIC_RESULTS = 0x29;
			const uint8 MUSIC_GAME_OVER = 0x27;
			const int CARD_FRAME = 75;			// After the gate
			const int COUNT_FRAME = CARD_FRAME + 30;
			const int STAMP_FRAME = COUNT_FRAME + 80;
			const int REWARD_FRAME = STAMP_FRAME + 36;
			const uint32 DUEL_SEED = 3;				// An arena with nothing above it
			const int BOSS_WAITS = 230;
			const int GOES_ON_FRAMES = 9 * 60;	// By itself, if there's another act
			const int CARRIED_RINGS = 200;		// At most, into the next act
			const size_t MOST_RANKS = 24;

			// In the gauntlet: nothing that can't be survived together with something else
			const Modifier RULES[] =
			{
				Modifier::MOON_GRAVITY, Modifier::TURBO, Modifier::WIND, Modifier::DISCO, Modifier::MIRROR_WORLD, Modifier::LIGHTS_OUT, Modifier::ROBOTNIK, Modifier::BUMPERS,
				Modifier::TOO_CLOSE, Modifier::SEASICK, Modifier::ICE, Modifier::MIRROR_CONTROLS, Modifier::RUBBER_SOLES
			};
			const int NUM_RULES = (int)(sizeof(RULES) / sizeof(RULES[0]));

			struct Trip
			{
				Journey mKind = Journey::SINGLE;
				int mWishedTheme = -1;
				int mTheme = 0;
				int mIndex = 0;						// The act right now, from 0 on
				uint32 mNameSeed = 0;
				chaos::Daily mAct;
				bool mHasArena = false;
				int mLives = machine::GAUNTLET_LIVES;
				int mRings = 0;						// Brought along
				int mBeaten = 0;					// Acts
				transit::Kind mTransit = transit::Kind::RUN;
				int mLastTransit = -1;
				std::vector<Rank> mRanks;
				Reward mTotal;
				bool mIsPaid = false;
			};

			bool gNext = false;						// An act of the journey is about to be loaded
			bool gRunning = false;
			Trip gTrip;
			Phase gPhase = Phase::PLAYING;
			int gFrames = 0;						// In this phase
			bool gToArrive = false;
			bool gToGiveRings = false;
			bool gWasLoading = false;
			bool gWasAlive = false;
			bool gWasHurt = false;
			int gActFrames = 0;
			int gRunFrames = 0;			// Since the character stood at the start or the checkpoint
			int gHeldRings = 0;
			Result gResult;
			Rank gRank = Rank::C;
			Reward gReward;
			bool gBossBegun = false;
			int gBossBeaten = 0;					// Frames since then
			bool gPressedA = true;
			bool gPressedBack = true;
			bool gLeaves = false;
			float gPageTime = 0.0f;
			Reward gPageReward;
			int gCounted = 0;
			std::string gZoneName;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 getRandom()
			{
				static uint32 state = 0;
				state = state * 1664525 + 1013904223 + (uint32)svcGetSystemTick();
				return state ^ (state >> 15);
			}

			void enter(Phase phase)
			{
				gPhase = phase;
				gFrames = 0;
			}

			void playSound(uint8 sound)
			{
				AudioOut::instance().playAudioDirect(sound, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			std::string capitalize(std::string name)		// "MOSSY RIDGE" gets "Mossy Ridge"
			{
				for (size_t k = 1; k < name.length(); ++k)
				{
					if (name[k] >= 'A' && name[k] <= 'Z' && name[k - 1] != ' ')
						name[k] = (char)(name[k] + 32);
				}
				return name;
			}

			void setRings(int rings)
			{
				emu().writeMemory16(0xfffffe20, (uint16)rings);								// ring_counter
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
			}

			// As many as it takes is the game's setting in a challenge, so it only shows them
			// Down there where the game has them, too; it hides its own ones as nothing's ever over in the other challenges
			void drawLives()
			{
				if (gTrip.mKind != Journey::GAUNTLET || gPhase == Phase::PAGE || emu().readMemory8(0xfffff711) == 0)		// global.level_started
					return;
				static const char* const ICONS[] = { "hud_lives_icon_sonic", "hud_lives_icon_tails", "hud_lives_icon_knuckles" };
				const uint8 character = emu().readMemory8(0xffffb038);
				const char* icon = ICONS[(character <= 2) ? character : 0];
				if (character == 1 && (emu().readMemory8(0xffffffd8) & 0x80) == 0)
					icon = "hud_lives_icon_miles";
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				const Vec2i place(15, VideoOut::instance().getScreenHeight() - 24);
				spriteManager.drawCustomSprite(rmx::getMurmur2_64(icon), place, 0, 0x40, 0xf000, Color::WHITE);
				spriteManager.drawCustomSprite(rmx::getMurmur2_64(String(0, "hud_smalldigit_%d", clamp(gTrip.mLives, 0, 9))), place + Vec2i(0x28, 8), 0, 0x40, 0xf001, Color::WHITE);
			}

			void showLives()
			{
				if (gTrip.mKind != Journey::GAUNTLET)
					return;
				const uint8 lives = (uint8)std::max(gTrip.mLives, 1);
				if (emu().readMemory8(0xfffffe12) != lives)
				{
					emu().writeMemory8(0xfffffe12, lives);		// lives_counter
					emu().writeMemory8(0xfffffe1c, 1);			// hud.dirty.lives
				}
			}

			void loseLife()
			{
				++gResult.mLives;
				if (gTrip.mKind != Journey::GAUNTLET)
					return;
				--gTrip.mLives;
				RMX_LOG_INFO("Act Machine: a life lost, " << gTrip.mLives << " left");
			}

			// Plans the act with the number "mIndex"
			void planAct()
			{
				const uint32 random = getRandom();
				Trip& trip = gTrip;
				const int numThemes = madeact::getNumThemes();
				if (trip.mKind == Journey::DUEL)
				{
					// Always in the same place, far above everything
					trip.mTheme = madeact::DEATH_EGG;
					trip.mAct = chaos::makeMadePractice(trip.mTheme, random);
					trip.mNameSeed = trip.mAct.mSeed;		// Changes what he does
					trip.mAct.mSeed = DUEL_SEED;
					trip.mHasArena = true;
					return;
				}
				if (trip.mIndex == 0 && trip.mKind != Journey::SINGLE)
				{
					trip.mTheme = (trip.mWishedTheme >= 0) ? trip.mWishedTheme : (int)((random >> 8) % (uint32)numThemes);
				}
				else if (trip.mKind == Journey::SINGLE)
				{
					trip.mTheme = (trip.mWishedTheme >= 0) ? trip.mWishedTheme : (trip.mIndex == 0) ? (int)((random >> 8) % (uint32)numThemes) : (int)((trip.mTheme + 1 + (random >> 8) % (uint32)(numThemes - 1)) % numThemes);
				}
				else if (trip.mKind == Journey::GAUNTLET)
				{
					trip.mTheme = (int)((trip.mTheme + 1 + (random >> 8) % (uint32)(numThemes - 1)) % numThemes);		// Somewhere else each time
				}
				trip.mAct = chaos::makeMadePractice(trip.mTheme, getRandom());
				if (trip.mIndex == 0 || trip.mKind != Journey::ZONE)
					trip.mNameSeed = trip.mAct.mSeed;
				trip.mHasArena = (trip.mKind != Journey::SINGLE && (trip.mIndex & 1) != 0);

				if (trip.mKind == Journey::GAUNTLET)
				{
					const int wanted = (trip.mIndex >= 4) ? 2 : (trip.mIndex >= 2) ? 1 : 0;
					while (trip.mAct.mNumModifiers < wanted)
					{
						const Modifier modifier = RULES[(getRandom() >> 4) % (uint32)NUM_RULES];
						const bool isMirror = (modifier == Modifier::MIRROR_WORLD || modifier == Modifier::MIRROR_CONTROLS);
						if (trip.mAct.has(modifier) || (isMirror && (trip.mAct.has(Modifier::MIRROR_WORLD) || trip.mAct.has(Modifier::MIRROR_CONTROLS))))
							continue;
						trip.mAct.mModifiers[trip.mAct.mNumModifiers++] = modifier;
					}
				}
			}

			bool hasNextAct()  { return gTrip.mKind != Journey::DUEL && (gTrip.mKind != Journey::ZONE || gTrip.mIndex + 1 < machine::ZONE_ACTS); }

			void pay(const Reward& reward)
			{
				gTrip.mTotal.add(reward);
			}

			void payForGauntlet()
			{
				if (gTrip.mKind != Journey::GAUNTLET || gTrip.mIsPaid)
					return;
				gTrip.mIsPaid = true;
				gPageReward = machine::payGauntlet(gTrip.mBeaten);
				pay(gPageReward);
			}

			// The last page: how it all went
			void openPage()
			{
				enter(Phase::PAGE);
				gPageTime = 0.0f;
				gCounted = 0;
				gPressedA = gPressedBack = true;
				gPageReward = Reward();
				madeboss::clear();
				transit::clear();
				if (gTrip.mKind == Journey::GAUNTLET)
				{
					payForGauntlet();
				}
				else if (gTrip.mKind == Journey::ZONE && gTrip.mRanks.size() >= (size_t)machine::ZONE_ACTS)
				{
					gPageReward = machine::payZone(gTrip.mTheme, machine::getTogether(gTrip.mRanks[0], gTrip.mRanks[1]));
					pay(gPageReward);
				}
				else if (gTrip.mKind == Journey::DUEL)
				{
					gPageReward = machine::payDuel(gResult.mSeconds, gRank);
					pay(gPageReward);
				}
				musiclock::nextFrame();
				emu().writeMemory8(0xffffb02c, 30);			// Not drowning meanwhile
				emu().writeMemory8(0xfffff7aa, 0);
				pranktools::changeMusic((gTrip.mKind == Journey::GAUNTLET && gTrip.mLives <= 0) ? MUSIC_GAME_OVER : MUSIC_RESULTS);
				Application::instance().getSimulation().setSpeed(0.0f);
				RMX_LOG_INFO("Act Machine: over after " << gTrip.mBeaten << " acts");
			}

			void restartTrip()
			{
				const Trip old = gTrip;
				gTrip = Trip();
				gTrip.mKind = old.mKind;
				gTrip.mWishedTheme = old.mWishedTheme;
				gTrip.mTheme = old.mTheme;
				gTrip.mLastTransit = old.mLastTransit;
				planAct();
			}

			void goOn()
			{
				++gTrip.mIndex;
				gTrip.mRings = std::min<int>(emu().readMemory16(0xfffffe20), CARRIED_RINGS);
				planAct();
			}

			// ----- Pictures -----

			Color getColor(Rank rank)
			{
				static const Color COLORS[4] = { Color(0.72f, 0.62f, 0.85f), Color(0.92f, 0.58f, 0.32f), Color(0.80f, 0.88f, 0.98f), Color(1.0f, 0.82f, 0.22f) };
				return COLORS[(int)rank & 3];
			}

			void drawDisc(Drawer& drawer, int x, int y, int radius, const Color& color)
			{
				for (int row = -radius; row <= radius; ++row)
				{
					const int half = (int)std::sqrt((float)(radius * radius - row * row) + 0.5f);
					drawer.drawRect(Recti(x - half, y + row, half * 2 + 1, 1), color);
				}
			}

			// A medal with the letter on it
			void drawMedal(Drawer& drawer, int x, int y, int radius, Rank rank, float alpha = 1.0f)
			{
				const Color color = getColor(rank);
				if (radius >= 14)
				{
					// The ribbon
					for (int row = 0; row < radius; ++row)
					{
						drawer.drawRect(Recti(x - radius / 2 - row / 3 - 2, y + radius / 2 + row, radius / 2, 1), Color(0.85f, 0.2f, 0.25f, alpha));
						drawer.drawRect(Recti(x + 2 + row / 3, y + radius / 2 + row, radius / 2, 1), Color(0.65f, 0.12f, 0.2f, alpha));
					}
				}
				drawDisc(drawer, x, y, radius, Color(color.r * 0.35f, color.g * 0.3f, color.b * 0.3f, alpha));
				drawDisc(drawer, x, y, radius - 1, Color(color.r, color.g, color.b, alpha));
				if (radius >= 10)
				{
					drawDisc(drawer, x, y, radius - 4, Color(color.r * 0.62f, color.g * 0.55f, color.b * 0.55f, alpha));
					drawDisc(drawer, x + 1, y + 1, radius - 5, Color(color.r * 0.84f, color.g * 0.80f, color.b * 0.80f, alpha));
				}
				const char letter[2] = { machine::getLetter(rank), 0 };
				if (radius >= 10)
					drawer.printText(global::mSonicFontC, Recti(x, y - 9, 0, 18), letter, 5, Color(1.0f, 1.0f, 1.0f, alpha));
				else
					drawer.printText(global::mOxyfontTiny, Recti(x + 1, y - 4, 0, 10), letter, 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}

			std::string getTime(int seconds)  { return String(0, "%d:%02d", seconds / 60, seconds % 60).toStdString(); }

			std::string describe(const Reward& reward, int rings)
			{
				std::string text = String(0, "+%d rings", rings).toStdString();
				if (reward.mXp > 0)
					text += String(0, "   +%u XP", (unsigned)reward.mXp).toStdString();
				if (reward.mVouchers > 0)
					text += String(0, (reward.mVouchers == 1) ? "   +1 voucher" : "   +%u vouchers", (unsigned)reward.mVouchers).toStdString();
				if (reward.mBoxes > 0)
					text += "   + a Bonus Box!";
				return text;
			}

			void countUp(int target, int now)
			{
				if (now == gCounted)
					return;
				gCounted = now;
				if ((now * 20 / std::max(target, 1)) % 2 == 0)
					playSound(SFX_RING);
			}

			const char* getButtonText()
			{
				switch (gTrip.mKind)
				{
					case Journey::SINGLE:	return "A: One more act!";
					case Journey::DUEL:		return "A: Go on";
					case Journey::ZONE:		return hasNextAct() ? "A: On to act 2!" : "A: Go on";
					default:				return "A: Next act!";
				}
			}

			// After each act, over the picture
			void drawCard(Drawer& drawer, int width, int pictureTop)
			{
				if (gPhase != Phase::CARD && gPhase != Phase::WAITS)
					return;
				const float in = saturate((float)(gFrames - CARD_FRAME) / 18.0f);
				const float out = (gPhase == Phase::WAITS) ? saturate((float)gFrames / 14.0f) : 0.0f;
				const float way = (gPhase == Phase::WAITS) ? out * out : (1.0f - in) * (1.0f - in);
				if (way >= 1.0f)
					return;
				const int frames = (gPhase == Phase::WAITS) ? 10000 : gFrames;
				const int WIDTH = 284;
				const int HEIGHT = 126;
				const int left = width / 2 - WIDTH / 2;
				const int top = pictureTop + 14 - roundToInt(way * (float)(HEIGHT + pictureTop + 20));
				const Color gold(1.0f, 0.85f, 0.25f);
				const Color soft(0.80f, 0.80f, 0.95f);
				drawer.drawRect(Recti(left, top, WIDTH, HEIGHT), Color(0.05f, 0.03f, 0.13f, 0.84f));
				drawer.drawRect(Recti(left, top, WIDTH, 2), gold);
				drawer.drawRect(Recti(left, top + HEIGHT - 2, WIDTH, 2), gold);
				// The machine's lights, going along the edges
				for (int k = 0; k < 24; ++k)
				{
					const bool on = ((k + gFrames / 8) % 3) == 0;
					drawer.drawRect(Recti(left + 5 + k * 12, top + 4, 2, 2), on ? gold : Color(0.4f, 0.32f, 0.2f));
				}

				Font& titleFont = (global::mSonicFontC.getWidth(gZoneName) <= 196) ? global::mSonicFontC : global::mSonicFontB;
				drawer.printText(titleFont, Recti(left + 12, top + 9, 0, 18), gZoneName, 1, Color(0.6f, 0.95f, 1.0f));
				const int number = gTrip.mIndex + 1;
				drawer.printText(global::mOxyfontTiny, Recti(left + 13, top + 29, 0, 10), (gTrip.mKind == Journey::ZONE) ? String(0, "Act %d of %d beaten", number, machine::ZONE_ACTS) : (gTrip.mKind == Journey::GAUNTLET) ? String(0, "Gauntlet: %d in a row!", number) : (gTrip.mKind == Journey::DUEL) ? String("There can only be one Sonic") : String("You're the first one ever to get through it!"), 1, soft);

				const float counted = saturate((float)(frames - COUNT_FRAME) / 60.0f);
				const int seconds = roundToInt((float)gResult.mSeconds * counted);
				const int rings = roundToInt((float)gResult.mRings * counted);
				if (gPhase == Phase::CARD)
					countUp(std::max(gResult.mRings, 1), rings);
				const int row = top + 44;
				const bool isFast = (gResult.mSeconds <= machine::getGoodSeconds(gResult));
				drawer.printText(global::mOxyfontSmall, Recti(left + 14, row, 0, 10), "TIME", 1, gold);
				drawer.printText(global::mOxyfontSmall, Recti(left + 92, row, 0, 10), getTime(seconds), 1, Color::WHITE);
				drawer.printText(global::mOxyfontSmall, Recti(left + 14, row + 12, 0, 10), "RINGS", 1, gold);
				drawer.printText(global::mOxyfontSmall, Recti(left + 92, row + 12, 0, 10), String(0, "%d", rings), 1, Color::WHITE);
				drawer.printText(global::mOxyfontSmall, Recti(left + 14, row + 24, 0, 10), "OUCHES", 1, gold);
				drawer.printText(global::mOxyfontSmall, Recti(left + 92, row + 24, 0, 10), (gResult.mHits + gResult.mLives == 0) ? String("none!") : (gResult.mLives > 0) ? String(0, "%d, and %d lost %s", gResult.mHits, gResult.mLives, (gResult.mLives == 1) ? "life" : "lives") : String(0, "%d", gResult.mHits), 1, Color::WHITE);
				if (counted >= 1.0f)
				{
					if (isFast)
						drawer.printText(global::mOxyfontTiny, Recti(left + 126, row + 1, 0, 10), "FAST!", 1, Color(0.6f, 1.0f, 0.6f));
					if (gResult.mRings >= 60 && !gResult.mIsDuel)
						drawer.printText(global::mOxyfontTiny, Recti(left + 126, row + 13, 0, 10), "RICH!", 1, Color(0.6f, 1.0f, 0.6f));
				}
				if (frames >= STAMP_FRAME)
				{
					// Bang! Onto the card
					const float fall = saturate((float)(frames - STAMP_FRAME) / 9.0f);
					const int radius = roundToInt(23.0f + 30.0f * (1.0f - fall) * (1.0f - fall));
					drawMedal(drawer, left + WIDTH - 40, top + 48, radius, gRank, 0.3f + 0.7f * fall);
				}
				if (frames >= REWARD_FRAME)
				{
					const float share = saturate((float)(frames - REWARD_FRAME) / 40.0f);
					drawer.printText(global::mOxyfontSmall, Recti(left + 14, top + 84, 0, 10), describe(gReward, roundToInt((float)gReward.mRings * share)), 1, Color(1.0f, 0.95f, 0.6f));
					if (gReward.mIsFirstToday)
						drawer.printText(global::mOxyfontTiny, Recti(left + WIDTH - 12, top + 85, 0, 10), "FIRST TODAY: x2", 3, Color(1.0f, 0.6f, 0.45f));
					// How far it is to the next Bonus Box
					const int done = machine::ACTS_PER_BOX - machine::get().getActsToBox();
					const int full = (gReward.mBoxes > 0) ? machine::ACTS_PER_BOX : done;
					for (int k = 0; k < machine::ACTS_PER_BOX; ++k)
						drawer.drawRect(Recti(left + 15 + k * 9, top + 100, 7, 5), (k < full) ? ((k == full - 1 && ((frames / 10) & 1)) ? Color::WHITE : gold) : Color(0.25f, 0.2f, 0.35f));
					drawer.printText(global::mOxyfontTiny, Recti(left + 112, top + 98, 0, 10), (gReward.mBoxes > 0) ? String("BONUS BOX!") : String(0, "%d more to a Bonus Box", machine::ACTS_PER_BOX - full), 1, soft);
					if (((frames / 24) & 3) != 3)
						drawer.printText(global::mOxyfontSmall, Recti(left + 14, top + 111, 0, 10), getButtonText(), 1, Color::WHITE);
					drawer.printText(global::mOxyfontTiny, Recti(left + WIDTH - 12, top + 112, 0, 10), (gTrip.mKind == Journey::GAUNTLET) ? "SELECT: Cash in" : "SELECT: Back to the menu", 3, soft);
				}
			}

			void drawPage(Drawer& drawer, int width, int height)
			{
				const int centerX = width / 2;
				const Color gold(1.0f, 0.85f, 0.25f);
				const Color soft(0.80f, 0.80f, 0.95f);
				const bool isGauntlet = (gTrip.mKind == Journey::GAUNTLET);
				const bool isDuel = (gTrip.mKind == Journey::DUEL);
				const bool isDefeat = isGauntlet && gTrip.mLives <= 0;
				for (int y = 0; y < height; y += 8)
				{
					const float part = (float)y / (float)height;
					drawer.drawRect(Recti(0, y, width, 8), isDefeat ? Color(0.16f + 0.16f * part, 0.03f, 0.10f + 0.06f * part) : Color(0.03f + 0.06f * part, 0.08f + 0.18f * part, 0.20f + 0.16f * part));
				}
				// Gears turning in the back: it's a machine
				for (int k = 0; k < 3; ++k)
				{
					const int x = (k == 0) ? 34 : (k == 1) ? (width - 40) : (width - 92);
					const int y = (k == 0) ? (height - 46) : (k == 1) ? 44 : 14;
					const int radius = (k == 0) ? 34 : (k == 1) ? 30 : 18;
					const float turn = gPageTime * ((k == 1) ? -0.7f : 0.7f) * 30.0f / (float)radius;
					const Color color(1.0f, 1.0f, 1.0f, 0.07f);
					for (int tooth = 0; tooth < 8; ++tooth)
					{
						const float angle = turn + (float)tooth * 0.7854f;
						drawer.drawRect(Recti(x + roundToInt(std::cos(angle) * (float)radius) - 5, y + roundToInt(std::sin(angle) * (float)radius) - 5, 10, 10), color);
					}
					drawDisc(drawer, x, y, radius - 3, color);
				}
				drawer.drawRect(Recti(centerX - 146, 12, 292, height - 24), Color(0.04f, 0.02f, 0.10f, 0.80f));
				drawer.drawRect(Recti(centerX - 146, 12, 292, 2), gold);
				drawer.drawRect(Recti(centerX - 146, height - 14, 292, 2), gold);

				const float shown = saturate((gPageTime - 0.5f) / 1.4f);
				const int rings = roundToInt((float)gPageReward.mRings * shown);
				if (gPageReward.mRings > 0)
					countUp((int)gPageReward.mRings, rings);
				int y = 150;
				if (isGauntlet)
				{
					drawer.printText(global::mSonicFontC, Recti(centerX, 22, 0, 18), isDefeat ? "THE GAUNTLET WINS" : "GAUNTLET LEFT", 5, isDefeat ? Color(1.0f, 0.45f, 0.35f) : gold);
					drawer.printText(global::mSonicFontC, Recti(centerX, 46, 0, 18), String(0, (gTrip.mBeaten == 1) ? "%d ACT" : "%d ACTS", gTrip.mBeaten), 5, Color::WHITE);
					// A medal for each of them
					const int count = (int)gTrip.mRanks.size();
					for (int k = 0; k < count; ++k)
					{
						const int inRow = std::min(count - (k / 12) * 12, 12);
						drawMedal(drawer, centerX - inRow * 10 + 10 + (k % 12) * 20, 80 + (k / 12) * 20, 8, gTrip.mRanks[(size_t)k]);
					}
					if (count == 0)
						drawer.printText(global::mOxyfontSmall, Recti(centerX, 78, 0, 10), "Not even one. It happens to the best", 5, soft);
					y = (count > 12) ? 122 : 106;
					if (gPageReward.mIsRecord)
					{
						if (((int)(gPageTime * 3.0f) % 4) != 3)
							drawer.printText(global::mOxyfontRegular, Recti(centerX, y, 0, 12), "NEW RECORD!", 5, Color(1.0f, 0.55f, 0.4f));
					}
					else
					{
						drawer.printText(global::mOxyfontSmall, Recti(centerX, y, 0, 12), String(0, "Your record: %u in a row", (unsigned)machine::get().mGauntletBest), 5, soft);
					}
					y += 24;
				}
				else
				{
					const Rank rank = (gTrip.mRanks.size() >= 2) ? machine::getTogether(gTrip.mRanks[0], gTrip.mRanks[1]) : gRank;
					drawer.printText((isDuel || global::mSonicFontC.getWidth(gZoneName) <= 270) ? global::mSonicFontC : global::mSonicFontB, Recti(centerX, 22, 0, 18), isDuel ? std::string("MECHA SONIC") : gZoneName, 5, Color(0.6f, 0.95f, 1.0f));
					drawer.printText(global::mOxyfontRegular, Recti(centerX, 42, 0, 12), isDuel ? "SCRAPPED! FOR NOW" : "ZONE BEATEN!", 5, gold);
					const float fall = saturate((gPageTime - 0.4f) / 0.2f);
					if (fall > 0.0f)
						drawMedal(drawer, centerX, 84, 24 + roundToInt(26.0f * (1.0f - fall)), rank, fall);
					for (size_t k = 0; k < gTrip.mRanks.size() && k < 2 && !isDuel; ++k)
					{
						const int x = centerX + ((k == 0) ? -84 : 84);
						drawer.printText(global::mOxyfontTiny, Recti(x, 64, 0, 10), String(0, "ACT %d", (int)k + 1), 5, soft);
						drawMedal(drawer, x, 86, 11, gTrip.mRanks[k]);
					}
					y = 124;
					if (isDuel)
						drawer.printText(gPageReward.mIsRecord ? global::mOxyfontRegular : global::mOxyfontSmall, Recti(centerX, y, 0, 12), gPageReward.mIsRecord ? String("NEW RECORD: ") + getTime(gResult.mSeconds) : String("Your best time: ") + getTime((int)machine::get().mDuelBest), 5, gPageReward.mIsRecord ? Color(1.0f, 0.55f, 0.4f) : soft);
					else if (gPageReward.mIsNewMedal)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, y, 0, 12), "A NEW MEDAL FOR YOUR COLLECTION!", 5, Color(1.0f, 0.55f, 0.4f));
					else
						drawer.printText(global::mOxyfontSmall, Recti(centerX, y, 0, 12), String(0, "You have %d of %d zone medals", machine::get().getNumMedals(), madeact::getNumThemes()), 5, soft);
					y += 18;
				}
				if (gPageReward.mRings > 0)
				{
					const String reward = describe(gPageReward, rings);
					drawer.printText((global::mOxyfontRegular.getWidth(reward) <= 270) ? global::mOxyfontRegular : global::mOxyfontSmall, Recti(centerX, y, 0, 12), reward, 5, Color(1.0f, 0.95f, 0.6f));
					if (gTrip.mTotal.mRings > gPageReward.mRings && shown >= 1.0f)
						drawer.printText(global::mOxyfontTiny, Recti(centerX, y + 16, 0, 10), String(0, isDuel ? "With the act itself: %u rings and %u XP" : "With all of its acts: %u rings and %u XP", (unsigned)gTrip.mTotal.mRings, (unsigned)gTrip.mTotal.mXp), 5, soft);
				}
				if (gPageTime > 1.9f)
				{
					const char* line = isDefeat ? ((gTrip.mBeaten >= 6) ? "Robotnik: \"Took you long enough to LOSE! My poor machine!\"" : "Robotnik: \"HOHOHO! My machine NEVER gets tired!\"") :
									   isDuel ? "Robotnik: \"Do you know how long I polished those SPIKES?!\"" :
									   isGauntlet ? "Robotnik: \"Leaving already? The good part comes NEXT!\"" : "Robotnik: \"That boss was a PROTOTYPE! It doesn't count!\"";
					drawer.printText(global::mOxyfontTiny, Recti(centerX, height - 48, 0, 10), line, 5, Color(1.0f, 0.75f, 0.5f));
				}
				drawer.printText(global::mOxyfontSmall, Recti(centerX - 70, height - 31, 0, 10), isDuel ? "A: Fight again" : isGauntlet ? "A: Try again" : "A: Another zone", 5, Color::WHITE);
				drawer.printText(global::mOxyfontSmall, Recti(centerX + 70, height - 31, 0, 10), "B: Back to the menu", 5, Color::WHITE);
			}

			struct Buttons { bool mA = false; bool mBack = false; };

			// Just pressed, no matter how often this is asked
			Buttons takeButtons(bool withB)
			{
				const InputManager::ControllerScheme& controller = InputManager::instance().getController(0);
				const bool a = controller.A.isPressed() || controller.Start.isPressed();
				const bool back = controller.Back.isPressed() || (withB && controller.B.isPressed());
				Buttons buttons;
				buttons.mA = a && !gPressedA;
				buttons.mBack = back && !gPressedBack;
				gPressedA = a;
				gPressedBack = back;
				return buttons;
			}

			void updateCard()
			{
				if (gFrames == CARD_FRAME - 5)
					transit::prepare(gTrip.mTransit);		// Now it doesn't matter if it takes a moment
				if (gFrames == STAMP_FRAME + 8)
					playSound(SFX_STAMP);
				if (gFrames == REWARD_FRAME)
					playSound(SFX_CASH);
				const Buttons buttons = takeButtons(false);
				if (gFrames < COUNT_FRAME)
					return;
				if (buttons.mA && gFrames < REWARD_FRAME)
				{
					gFrames = REWARD_FRAME - 1;				// First the whole card
					return;
				}
				if (buttons.mBack && hasNextAct())
				{
					playSound(SFX_BUTTON);
					gLeaves = true;
					enter(Phase::NEXT);
					GameApp::instance().getGameView().startFadingOut();
					return;
				}
				const bool goesOn = (gTrip.mKind != Journey::SINGLE && gFrames >= REWARD_FRAME + GOES_ON_FRAMES);
				if (buttons.mA || buttons.mBack || goesOn)
				{
					playSound(SFX_BUTTON);
					enter(Phase::WAITS);
				}
			}

			bool isCastle()  { return gTrip.mTheme == madeact::CASTLE_ZONE && gTrip.mKind != Journey::DUEL; }

			void updateBoss()
			{
				if (!gTrip.mHasArena)
					return;
				if (!gBossBegun)
				{
					if (!madezone::isInArena() || gRunFrames < BOSS_WAITS)		// First, the act's name has to be gone
						return;
					gBossBegun = true;
					gBossBeaten = 0;
					if (isCastle())
						wawarioboss::start(false);			// It's his home. From here on, the pranks keep him going
					else
						madeboss::begin(madezone::getArenaFrom(), madezone::getArenaTo());
				}
				if (isCastle())
				{
					if (gBossBeaten > 0 || !wawarioboss::isRunning())
						++gBossBeaten;
					if (gBossBeaten == 1)
						madezone::openArena();
					return;
				}
				madeboss::update();
				if (madeboss::isBeaten() && ++gBossBeaten == 190)
					madezone::openArena();
			}
		}


		void prepare(Journey kind, int theme)
		{
			gTrip = Trip();
			gTrip.mKind = kind;
			gTrip.mWishedTheme = theme;
			planAct();
			gNext = true;
		}

		void cancel()  { gNext = false; }

		chaos::Daily getAct()  { return gTrip.mAct; }

		bool install()
		{
			const int number = (gTrip.mKind == Journey::SINGLE || gTrip.mKind == Journey::DUEL) ? -1 : (gTrip.mHasArena ? 1 : 0);
			return madezone::install(gTrip.mAct.mTheme, gTrip.mAct.mSeed, gTrip.mNameSeed, gTrip.mHasArena, number, gTrip.mKind == Journey::DUEL);
		}

		void start()
		{
			gNext = false;
			gRunning = true;
			gLeaves = false;
			gToArrive = (gTrip.mIndex > 0 || gTrip.mKind != Journey::SINGLE);
			gToGiveRings = (gTrip.mIndex > 0 && gTrip.mRings > 0);
			if (gTrip.mIndex == 0)
			{
				gTrip.mTransit = transit::pick(getRandom(), gTrip.mLastTransit);
				gTrip.mLastTransit = (int)gTrip.mTransit;
			}
			gWasLoading = false;
			gWasAlive = gWasHurt = false;
			gActFrames = 0;
			gRunFrames = 0;
			gHeldRings = 0;
			gResult = Result();
			gBossBegun = false;
			gBossBeaten = 0;
			gZoneName = madezone::getName();
			enter(Phase::PLAYING);
			transit::clear();
			if (gToArrive)
				transit::prepare(gTrip.mTransit);
			madezone::setArrivalHeight(gToArrive ? transit::getStartHeight(gTrip.mTransit) : 0);
			if (gTrip.mHasArena)
			{
				// In the gauntlet, he's each third boss
				const bool isMechasTurn = (gTrip.mKind == Journey::GAUNTLET && (gTrip.mIndex / 2) % 3 == 2);
				madeboss::plan((gTrip.mKind == Journey::DUEL) ? gTrip.mNameSeed : gTrip.mAct.mSeed, gTrip.mIndex / 2, (gTrip.mKind == Journey::DUEL) ? madeboss::Who::DUEL : isMechasTurn ? madeboss::Who::MECHA_SONIC : madeboss::Who::ANYONE);
			}
			RMX_LOG_INFO("Act Machine: " << getTitle() << ", act " << (gTrip.mIndex + 1) << ", " << gZoneName << (gTrip.mHasArena ? (", with " + madeboss::getName()) : std::string()));
		}

		void stop()
		{
			if (!gRunning)
				return;
			if (!gNext && gTrip.mBeaten > 0)
				payForGauntlet();			// Whoever leaves in the middle of it still gets what's been earned
			gRunning = false;
			if (gBossBegun)
				wawarioboss::stop();
			madeboss::clear();
			transit::clear();
		}

		bool isRunning()	{ return gRunning; }
		bool isBusy()		{ return gRunning && (gPhase != Phase::PLAYING || transit::isRunning() || gToArrive || gTrip.mKind == Journey::DUEL || (gBossBegun && gBossBeaten == 0 && !isCastle())); }
		bool isDone()		{ return gRunning && gPhase != Phase::PLAYING; }
		bool isArriving()	{ return gRunning && gPhase == Phase::PLAYING && (transit::isRunning() || gToArrive); }

		void onLoading()
		{
			if (!gRunning || gPhase != Phase::PLAYING)
				return;
			if (gBossBegun)
			{
				wawarioboss::stop();
				madeboss::clear();
				gBossBegun = false;
				gBossBeaten = 0;
			}
			if (gWasAlive && !gWasLoading && emu().readMemory8(0xffffff97) == 0)		// Not to a bonus stage (global.in_extra_stage): started again from the pause menu
				loseLife();
			gWasAlive = false;
			gWasLoading = true;
			gRunFrames = 0;
		}

		bool update(uint8 baseState)
		{
			if (!gRunning)
				return false;
			++gFrames;
			showLives();
			if (gToArrive)
			{
				gToArrive = false;
				gWasLoading = false;
				transit::arrive(gTrip.mTransit, madezone::getStartX());
			}
			transit::update();

			switch (gPhase)
			{
				case Phase::PLAYING:
				{
					if (transit::isRunning())
						return true;
					if (gToGiveRings)
					{
						gToGiveRings = false;
						setRings(gTrip.mRings);
						gHeldRings = gTrip.mRings;
					}
					gWasLoading = false;
					if (baseState == 0x02 || baseState == 0x04)
					{
						++gActFrames;
						++gRunFrames;
						const int rings = emu().readMemory16(0xfffffe20);
						gResult.mRings = std::max(gResult.mRings, rings - gHeldRings);
						if (rings < gHeldRings)
							gHeldRings = rings;				// Those from before are gone
						if (baseState == 0x04 && !gWasHurt)
							++gResult.mHits;
						gWasHurt = (baseState == 0x04);
						gWasAlive = true;
					}
					else if (baseState >= 0x06 && gWasAlive)
					{
						gWasAlive = false;
						gHeldRings = 0;
						loseLife();
						if (gTrip.mKind == Journey::GAUNTLET && gTrip.mLives <= 0)
							enter(Phase::OVER);
					}
					updateBoss();
					return false;
				}

				case Phase::CARD:
					updateCard();
					return true;

				case Phase::WAITS:
				{
					// Until the character stands there
					const bool stands = pranktools::isOnGround() && !pranktools::isRolling();
					if (gFrames >= 14 && (stands || gFrames > 150))
					{
						enter(Phase::AWAY);
						transit::leave(gTrip.mTransit);
					}
					return true;
				}

				case Phase::AWAY:
					if (transit::isGone())
					{
						enter(Phase::NEXT);
						GameApp::instance().getGameView().startFadingOut(0.25f);
					}
					return true;

				case Phase::OVER:
					if (gFrames == 50)
						GameApp::instance().getGameView().startFadingOut(0.4f);
					return false;

				default:
					return true;
			}
		}

		void onGate()
		{
			if (!gRunning || gPhase != Phase::PLAYING)
				return;
			gResult.mSeconds = gActFrames / 60;
			gResult.mWidth = madezone::getWidth();
			gResult.mHasBoss = gTrip.mHasArena;
			gResult.mIsDuel = (gTrip.mKind == Journey::DUEL);
			if (gResult.mIsDuel)
				gResult.mSeconds = mechaboss::getSeconds();
			gRank = machine::getRank(gResult);
			gReward = machine::payAct(gResult);
			pay(gReward);
			++gTrip.mBeaten;
			if (gTrip.mRanks.size() < MOST_RANKS)
				gTrip.mRanks.push_back(gRank);
			gTrip.mTransit = transit::pick(getRandom(), gTrip.mLastTransit);
			gTrip.mLastTransit = (int)gTrip.mTransit;
			gPressedA = gPressedBack = true;
			gCounted = 0;
			enter(Phase::CARD);
			RMX_LOG_INFO("Act Machine: " << gResult.mSeconds << " seconds, " << gResult.mRings << " rings, " << gResult.mHits << " hits, " << gResult.mLives << " lives lost, rank " << machine::getLetter(gRank));
		}

		void draw()
		{
			if (!gRunning)
				return;
			if (gBossBegun)
				madeboss::draw();
			transit::draw();
			drawLives();
		}

		Wish render(Drawer& drawer, int width, int height, int pictureTop, bool inLevel)
		{
			if (!gRunning)
				return Wish::NOTHING;
			const bool isDark = GameApp::instance().getGameView().isFadedOut();
			if (gPhase == Phase::PAGE)
			{
				if (!isDark)
					return Wish::NOTHING;
				drawPage(drawer, width, height);
				gPageTime += std::min(FTX::getTimeDifference(), 0.1f);
				const Buttons buttons = takeButtons(true);
				if (gPageTime < 0.5f)
					return Wish::NOTHING;
				if (buttons.mA && gPageTime < 1.9f)
				{
					gPageTime = 1.9f;
				}
				else if (buttons.mA)
				{
					restartTrip();
					gNext = true;
					return Wish::NEXT_ACT;
				}
				else if (buttons.mBack)
				{
					return Wish::LEAVE;
				}
				return Wish::NOTHING;
			}
			if (isDark && (gPhase == Phase::NEXT || gPhase == Phase::OVER))
			{
				if (gPhase == Phase::OVER || (gLeaves && gTrip.mKind == Journey::GAUNTLET) || (!gLeaves && !hasNextAct()))
				{
					openPage();
					return Wish::NOTHING;
				}
				if (gLeaves)
					return Wish::LEAVE;
				goOn();
				gNext = true;
				return Wish::NEXT_ACT;
			}
			if (inLevel)
			{
				if (gBossBegun)
					madeboss::render(drawer, width, height, pictureTop);
				transit::render(drawer, width, height, pictureTop);
				drawCard(drawer, width, pictureTop);
			}
			return Wish::NOTHING;
		}

		const char* getTitle()
		{
			return (gTrip.mKind == Journey::DUEL) ? "Mecha Sonic" : (gTrip.mKind == Journey::GAUNTLET) ? "The Gauntlet" : (gTrip.mKind == Journey::ZONE) ? "Full Zone" : "Act Machine";
		}

		std::string getSubtitle(const char* zoneName)
		{
			const bool isPainted = (gTrip.mTheme == madeact::SNOW_ZONE || gTrip.mTheme == madeact::TUNE_ZONE || gTrip.mTheme == madeact::CASTLE_ZONE);
			if (gTrip.mKind == Journey::SINGLE)
				return isPainted ? std::string("Brand-new, and painted by the machine itself") : String(0, "Brand-new, built from %s", zoneName).toStdString();
			if (gTrip.mKind == Journey::DUEL)
				return "Someone wants to be the only Sonic...";
			if (gTrip.mHasArena)
				return String(0, "Act %d: something waits at the end...", gTrip.mIndex + 1).toStdString();
			if (gTrip.mKind == Journey::GAUNTLET)
				return (gTrip.mIndex == 0) ? std::string("3 lives. How far will you get?") : String(0, (gTrip.mLives == 1) ? "Act %d, and it's your last life!" : "Act %d, with %d lives left", gTrip.mIndex + 1, gTrip.mLives).toStdString();
			if (isPainted)
				return String(0, "Act %d of %d, painted by the machine", gTrip.mIndex + 1, machine::ZONE_ACTS).toStdString();
			return String(0, "Act %d of %d, built from %s", gTrip.mIndex + 1, machine::ZONE_ACTS, zoneName).toStdString();
		}
	}
}

#endif
