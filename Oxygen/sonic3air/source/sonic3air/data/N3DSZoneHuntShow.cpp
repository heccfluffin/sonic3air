/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Hide and Seek inside of the zones, see header.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSZoneHuntShow.h"
#include "sonic3air/data/N3DSChaosMode.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSMadeLocalsArt.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPartner.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/Game.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/helper/GameUtils.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSSpyArt.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/platform/3ds/N3DSLook.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"
#include "oxygen/platform/3ds/N3DSZoneHunt.h"
#include "oxygen/platform/3ds/N3DSSpyNet.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace zonehuntshow
	{
		namespace
		{
			using gear::rgb;
			using namespace zonehunt;


			// ----- What there is to turn into, in each act -----

			struct Kind
			{
				uint32 mMapping;		// In the ROM
				uint16 mAttributes;		// Colors and first pattern
				uint8 mFrame;
				const char* mName;
				int mLocal = -1;		// Own art instead: one of those that live in the Act Machine's own zones (madeact::VisitorKind)
			};
			const uint16 L1 = 0x2000, L2 = 0x4000, L3 = 0x6000;		// Colors
			const Kind GENERAL[] = { { 0x01dba2, 0x04c4, 5, "MONITOR" }, { 0x02d348, 0x05ec, 0, "STAR POST" } };
			const Kind ANGEL_ISLAND[] = { { 0x21dcdc, L1 | 0x333, 0, "BIG ROCK" }, { 0x21dcdc, L1 | 0x333, 1, "ROCK" }, { 0x21dcdc, L1 | 0x333, 2, "LITTLE ROCK" }, { 0x22ae30, L2 | 0x3cf, 0, "LOG" } };
			const Kind HYDROCITY[] = { { 0x21d04a, L2 | 0x3d4, 0, "BLOCK" }, { 0x21d04a, L2 | 0x3d4, 1, "BROKEN BLOCK" }, { 0x22f3aa, L1 | 0x40b, 0, "FAN" }, { 0x22f998, L1 | 0x3e4, 6, "HAND" }, { 0x22bd1a, L1 | 0x426, 0, "BUTTON" } };
			const Kind MARBLE_GARDEN[] = { { 0x233572, L1 | 0x35f, 3, "SPIKED BALL" }, { 0x035964, L1 | 0x35f, 0, "SPINNING TOP" }, { 0x2340c0, L1 | 0x35f, 0, "PULLEY" } };
			const Kind CARNIVAL_NIGHT[] = { { 0x230502, 0x351, 0, "BALLOON" }, { 0x2317b0, L2 | 0x38e, 0, "BARREL" }, { 0x230a32, L2 | 0x374, 9, "CANNON" }, { 0x2322ce, L2 | 0x364, 0, "BUMPER" }, { 0x230cdc, L2 | 0x3be, 0, "CUSHION" } };
			const Kind FLYING_BATTERY[] = { { 0x03b25c, L1 | 0x443, 0, "SPIKED BALL" }, { 0x03b4de, L1 | 0x443, 0, "LIFT" }, { 0x03c416, L2 | 0x40d, 0, "CRATE" }, { 0x03b73c, L1 | 0x46b, 0, "MACHINE" } };
			const Kind ICECAP[] = { { 0x08b46c, 0, 0xff, "ICE BLOCK" }, { 0x08a3ee, 0, 0xff, "ICE" }, { 0x08babc, 0, 0xff, "TRAMPOLINE" }, { 0x08b138, 0, 0xff, "SWING" }, { 0x08a3e2, 0, 0xff, "PLATFORM" } };
			const Kind LAUNCH_BASE[] = { { 0x22619a, L2 | 0x40d, 0, "CUP" }, { 0x22544e, L2 | 0x3ac, 0, "FLAMETHROWER" }, { 0x2249a8, L2 | 0x433, 0, "ALARM" }, { 0x22534c, L2 | 0x3c3, 0, "BOOSTER" }, { 0x025338, L2 | 0x3c3, 0, "PLATFORM" } };
			const Kind MUSHROOM_HILL[] = { { 0x03e1fe, L2 | 0x399, 0, "BIG CAP" }, { 0x03f852, L2 | 0x3cd, 0, "MUSHROOM" }, { 0x03f44a, L2 | 0x3cd, 0, "CROOKED ONE" } };
			const Kind SANDOPOLIS[] = { { 0x040776, L2 | 0x455, 0, "ROCK" }, { 0x04182e, L2 | 0x3d9, 0, "BIG ROCK" } };
			const Kind LAVA_REEF_1[] = { { 0x043a8e, L1 | 0x442, 0, "SPIKED BALL" }, { 0x042f06, L3 | 0x3a1, 0, "TRIGGER" }, { 0x042920, L2 | 0x3a1, 0, "SPIKE" }, { 0x043096, L2 | 0x3a1, 0, "LIFT" } };
			const Kind LAVA_REEF_2[] = { { 0x02047a, L3 | 0x40d, 4, "CRYSTAL" }, { 0x02047a, L3 | 0x40d, 6, "GEM" }, { 0x042d9e, L1 | 0x40d, 0, "BUTTON" }, { 0x0449bc, L1 | 0x40d, 0, "LAUNCHER" } };
			const Kind DEATH_EGG[] = { { 0x048bea, L1 | 0x490, 0, "SWITCH" }, { 0x0495d8, L1 | 0x30d, 0, "HOVER PAD" }, { 0x047614, L1 | 0x302, 0, "LIFT" }, { 0x025aca, L1 | 0x33a, 0, "PLATFORM" }, { 0x046f7a, L1 | 0x480, 0, "STAIRS" }, { 0x0472a8, L1 | 0x40d, 0, "LAUNCHER" } };

			struct LocalKind { int mTheme; madeact::VisitorKind mKind; const char* mName; };
			const LocalKind LOCALS[] =
			{
				{ madeact::ROBOTNIKLAND, madeact::VisitorKind::JACK, "BOX" },
				{ madeact::SNOW_ZONE, madeact::VisitorKind::PILE, "SNOW PILE" }, { madeact::SNOW_ZONE, madeact::VisitorKind::SAPLING, "LITTLE TREE" },
				{ madeact::TUNE_ZONE, madeact::VisitorKind::METRONOME, "METRONOME" }, { madeact::TUNE_ZONE, madeact::VisitorKind::DRUMBUG, "DRUM" }, { madeact::TUNE_ZONE, madeact::VisitorKind::CYMBAL, "CYMBAL" },
				{ madeact::CASTLE_ZONE, madeact::VisitorKind::CHEST, "CHEST" }, { madeact::CASTLE_ZONE, madeact::VisitorKind::CUSHION, "CUSHION" }
			};

			struct KindList { const Kind* mKinds; int mCount; };
#define KINDS(LIST) KindList{ LIST, (int)(sizeof(LIST) / sizeof(LIST[0])) }
			KindList getKinds(int zone, int act)
			{
				switch (zone)
				{
					case 0x00:	return KINDS(ANGEL_ISLAND);
					case 0x01:	return KINDS(HYDROCITY);
					case 0x02:	return KINDS(MARBLE_GARDEN);
					case 0x03:	return KINDS(CARNIVAL_NIGHT);
					case 0x04:	return KINDS(FLYING_BATTERY);
					case 0x05:	return KINDS(ICECAP);
					case 0x06:	return KINDS(LAUNCH_BASE);
					case 0x07:	return KINDS(MUSHROOM_HILL);
					case 0x08:	return KINDS(SANDOPOLIS);
					case 0x09:	return (act == 0) ? KINDS(LAVA_REEF_1) : KINDS(LAVA_REEF_2);
					case 0x0b:	return KINDS(DEATH_EGG);
				}
				return KindList{ nullptr, 0 };
			}
#undef KINDS

			// Springs in the places from N3DSZoneHunt: they aren't there yet when the act starts, as the game only makes the objects around the screen
			struct SpringPlace { uint8 mZone; uint8 mAct; int16 mX; int16 mY; bool mIsStrong; };
			const SpringPlace SPRINGS[] =
			{
				{ 0x00, 0, 6472, 920, false }, { 0x00, 0, 6528, 1081, false }, { 0x00, 0, 6976, 860, false }, { 0x00, 0, 9772, 1320, false }, { 0x00, 0, 9792, 888, false }, { 0x01, 0, 4462, 648, true },
				{ 0x02, 0, 5296, 2905, false }, { 0x02, 1, 2992, 984, true }, { 0x03, 0, 6865, 2490, true }, { 0x05, 1, 2632, 2427, false }, { 0x07, 0, 2126, 2554, false }, { 0x07, 0, 4656, 1400, false },
				{ 0x07, 0, 4976, 904, false }, { 0x07, 0, 6448, 1914, false }, { 0x07, 1, 3664, 1208, true }, { 0x07, 1, 3664, 1224, true }, { 0x07, 1, 3888, 1096, false }, { 0x09, 0, 2759, 1408, false },
				{ 0x09, 1, 3792, 568, false }, { 0x09, 1, 4432, 638, true }, { 0x09, 1, 4528, 638, true }, { 0x09, 1, 4944, 2630, false }, { 0x09, 1, 5040, 2654, true }, { 0x09, 1, 5168, 702, true },
				{ 0x09, 1, 5328, 2366, false }, { 0x09, 1, 6064, 2238, true }, { 0x09, 1, 9136, 2110, false }, { 0x09, 1, 9264, 1660, false }, { 0x09, 1, 9392, 830, false }
			};


			// ----- Who plays along -----

			struct Cast
			{
				const char* mName;
				uint8 mCharacter;			// 0 Sonic, 1 Tails, 2 Knuckles
				uint32 mFur;				// 0 for their own colors
				uint32 mSkin;
				uint32 mShoes;
			};
			const Cast CAST[] =
			{
				{ "SONIC", 0, 0, 0, 0 }, { "TAILS", 1, 0, 0, 0 }, { "KNUCKLES", 2, 0, 0, 0 },
				{ "MINT", 0, 0x48d8a0, 0xf8e8d0, 0x208060 }, { "LEMON", 0, 0xf0d030, 0xf8e8c0, 0x3878e0 }, { "COCOA", 0, 0x986038, 0xf0d0a0, 0xe08030 }, { "GRAPE", 0, 0x9050d0, 0xf0d8f0, 0xf0c030 },
				{ "COAL", 0, 0x505060, 0xe0d0c0, 0xe03030 }, { "PEACH", 0, 0xf8a080, 0xfff0e0, 0xd04870 }, { "SNOWY", 0, 0xe0e8f8, 0xffe8d8, 0x4090e0 }, { "MOSS", 0, 0x709038, 0xe8e0b0, 0x705030 },
				{ "RUSTY", 0, 0xc85028, 0xf8d8a8, 0x404858 }, { "BERRY", 0, 0xe04880, 0xffe0e0, 0x6040b0 }, { "PEBBLE", 0, 0x98a0a8, 0xe8e0d8, 0x50a050 }
			};
			const int NUM_CAST = (int)(sizeof(CAST) / sizeof(CAST[0]));

			struct Actor
			{
				int mCast = 0;
				uint32 mFur = 0;			// Of a friend: the lobby's color
				Vec2f mShown;
				Look mLook;
				PaletteBase mPalettes[2];
			};


			// ----- The round -----

			enum class Stage : uint8 { LOBBY = 0, WAITING, PLAYING, FINISHED, RESULTS };

			bool gRunning = false;
			bool gStarting = false;
			uint8 gCharacters = 1;
			int gWantedZone = ANYWHERE;
			int gPlace = 0;
			int gLastPlace = -1;
			Place gSpot;					// Where it is, also in an act from the machine
			int gTheme = -1;				// Of the Act Machine; -1 for the game's own acts
			Stage gStage = Stage::LOBBY;
			Role gRole = Role::ANY;
			int gNumPlayers = 8;

			// With friends. Everybody runs the whole round, with the same seed and the same inputs. Only the places of the real players come from their consoles
			bool gTogether = false;
			bool gIsHost = false;
			int gMe = 0;
			uint8 gRound = 0;
			uint32 gRoundSeed = 0;
			uint32 gAttempt = 0;
			int gFirstChoice = 0;
			spynet::Settings gSettings;
			std::vector<std::string> gNicknames;
			std::vector<int> gSeats;
			spynet::Frame gOwn;				// What the player does, for the next step
			float gStepTime = 0.0f;
			uint64 gLastStep = 0;
			std::string gLinkNews;

			Game gGame;
			hidenav::Map gMap;
			bool gHasMap = false;
			std::vector<Kind> gKinds;
			Actor gActors[MAX_PLAYERS];
			int gKind = 0;					// What the player wants to be
			std::vector<Vec2i> gSafe;		// Where the player stood for a while and nothing happened, the latest one last
			int gStandFrames = 0;
			int gSinceBack = 0;				// Frames since the last way back
			int gElsewhere = 0;
			bool gStartAsked = false;		// From the bottom screen
			bool gActionAsked = false;
			bool gWhistleAsked = false;
			bool gIsHeld = false;			// The character is hidden or stands still, as this wants it
			bool gWasDisguised = false;
			Vec2f gHeldAt;
			int gFrames = 0;				// Of the act
			float gFinishedFrames = 0.0f;
			int gHeartbeat = 0;
			uint16 gFrameNumber = 0;
			bool gHasFrameNumber = false;
			bool gFading = false;

			std::string gMessage;
			int gMessageFrames = 0;
			Color gMessageColor = Color::WHITE;

			float gResultTime = 0.0f;
			uint32 gPaid = 0;
			int gXp = 0;
			bool gHasWon = false;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 gRandom = 0;

			uint32 random(uint32 range)
			{
				uint32& state = gRandom;
				if (state == 0)
					state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx, float volume = 1.0f)
			{
				if (volume <= 0.02f)
					return;
				AudioReference ref;
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND, &ref);
				if (volume < 1.0f)
					ref.setVolume(volume);
			}

			void showMessage(const std::string& text, int frames, const Color& color = Color(1.0f, 0.9f, 0.4f))
			{
				gMessage = text;
				gMessageFrames = frames;
				gMessageColor = color;
			}

			const Player* getMe()
			{
				return ((int)gGame.getPlayers().size() <= gMe) ? nullptr : &gGame.getPlayers()[(size_t)gMe];
			}

			const char* getName(int player)
			{
				if (player == gMe)
					return "YOU";
				return (player < (int)gNicknames.size()) ? gNicknames[(size_t)player].c_str() : CAST[gActors[player].mCast].mName;
			}

			bool chooseMadeAct()
			{
				int theme = gWantedZone - MACHINE - 1;
				while (theme < 0 || (theme == madeact::CASTLE_ZONE && gWantedZone <= MACHINE && spygame::getRecord().mVisits == 0))
					theme = (int)random((uint32)madeact::getNumThemes());
				if (!madezone::install(theme, random(0x7ffffff)))
					return false;
				gTheme = theme;
				gSpot.mZone = (uint8)(madezone::getZoneAct() >> 8);
				gSpot.mAct = (uint8)(madezone::getZoneAct() & 0xff);
				// Somewhere in the middle of it, on even ground
				const int from = madezone::getStartX() + 500;
				const int to = std::max(madezone::getWidth() - 1100, from + 1);
				gSpot.mX = (int16)madezone::getStartX();
				gSpot.mY = (int16)madezone::getGround(madezone::getStartX());
				for (int tries = 0; tries < 600; ++tries)
				{
					const int x = from + (int)random((uint32)(to - from));
					const int y = madezone::getGround(x);
					bool isEven = (y > 200);
					for (int k = -48; k <= 48; k += 8)
						isEven &= (std::abs(madezone::getGround(x + k) - y) <= 3);
					// Enough to walk on in both directions, without big holes
					int good = 0;
					for (int k = -900; k < 900; k += 50)
						good += (madezone::getGround(x + k) > 0 && std::abs(madezone::getGround(x + k) - y) < 300) ? 1 : 0;
					isEven &= (good >= 32 && (tries > 450 || madezone::isCalm(x, y)));
					if (isEven)
					{
						gSpot.mX = (int16)x;
						gSpot.mY = (int16)y;
						break;
					}
				}
				RMX_LOG_INFO("Zone hunt: made act " << theme << " at " << gSpot.mX << ", " << gSpot.mY);
				return true;
			}

			void choosePlace()
			{
				if (gTheme >= 0)
					madezone::remove();
				gTheme = -1;
				if (gTogether)
				{
					// The same on all consoles
					gRandom = ((gRoundSeed + gAttempt * 7919u) * 2654435761u) | 1;
					for (int k = 0; k < 6; ++k)
						random(1);
					const int spot = gSettings.mSpot;
					gWantedZone = (spot > MACHINE) ? spot : ANYWHERE;
					if (spot >= 1 && spot <= getNumPlaces())
					{
						gPlace = (spot - 1 + (int)gAttempt) % getNumPlaces();
						gSpot = getPlace(gPlace);
						return;
					}
				}
				if (gWantedZone >= MACHINE && chooseMadeAct())
					return;
				std::vector<int> places;
				for (int k = 0; k < getNumPlaces(); ++k)
				{
					if (gWantedZone == ANYWHERE || gWantedZone >= MACHINE || getPlace(k).mZone == gWantedZone)
						places.push_back(k);
				}
				if (places.empty())
					return;
				do
				{
					gPlace = places[(size_t)random((uint32)places.size())];
				}
				while (places.size() > 1 && gPlace == gLastPlace);
				gLastPlace = gPlace;
				gSpot = getPlace(gPlace);
			}

			std::string getPlaceName()
			{
				return (gTheme >= 0) ? madezone::getName() : (std::string(challenges::getZoneName(gSpot.mZone)) + " " + std::to_string(gSpot.mAct + 1));
			}

			// ----- The level -----

			hidenav::Solid getSolid(int x, int y)
			{
				// Solid from above or from all sides, and only what's like that in both of the level's layers counts as a wall
				EmulatorInterface& emulatorInterface = emu();
				if (x < 0 || y < 0)
					return hidenav::Solid::NO;
				const int widthInChunks = emulatorInterface.readMemory16(0xffff8000);
				const int heightInChunks = emulatorInterface.readMemory16(0xffff8004);
				if ((x >> 7) >= widthInChunks || (y >> 7) >= std::max(heightInChunks, 1))
					return hidenav::Solid::NO;
				uint16 block = 0;
				uint8 shapes[2] = { 0, 0 };
				if (gTheme >= 0)
				{
					block = madezone::getBlock(x, y, shapes);
				}
				else
				{
					const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((y >> 7) & 0x1f) * 4);
					const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (x >> 7));
					const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
					block = emulatorInterface.readMemory16(chunkData + ((y >> 4) & 7) * 16 + ((x >> 4) & 7) * 2);
					for (int layer = 0; layer < 2 && (block & 0xf000) != 0; ++layer)
						shapes[layer] = emulatorInterface.readMemory8(emulatorInterface.readMemory32(0xfffff7b4 + layer * 4) + (block & 0x03ff) * 2);
				}
				if ((block & 0xf000) == 0)
					return hidenav::Solid::NO;
				const int column = (block & 0x0400) ? (15 - (x & 15)) : (x & 15);
				const int line = y & 15;
				bool isTop = false;
				bool isWall = true;
				for (int layer = 0; layer < 2; ++layer)
				{
					const int kind = (block >> (12 + layer * 2)) & 3;
					bool isSolid = false;
					if (kind != 0)
					{
						const uint8 form = shapes[layer];
						int height = (form == 0) ? 0 : (int8)emulatorInterface.readMemory8(0x096100 + form * 0x10 + column);
						if (block & 0x0800)
							height = -height;
						isSolid = (height > 0) ? (line >= 16 - height) : (height < 0) ? (line < -height) : false;
					}
					isTop |= isSolid;
					isWall &= (isSolid && (kind & 2) != 0);
				}
				return isWall ? hidenav::Solid::ALL : isTop ? hidenav::Solid::FROM_ABOVE : hidenav::Solid::NO;
			}

			bool hasArt(const Kind& kind)
			{
				// Its patterns are there: at least the first piece's
				const uint32 frame = kind.mMapping + emu().readMemory16(kind.mMapping + kind.mFrame * 2);
				const int pieces = emu().readMemory16(frame);
				if (pieces <= 0 || pieces > 40)
					return false;
				const uint16 pattern = (uint16)((emu().readMemory16(frame + 4) + kind.mAttributes) & 0x07ff);
				const uint8* vram = emu().getVRam() + pattern * 0x20;
				for (int k = 0; k < 0x20; ++k)
				{
					if (vram[k] != 0)
						return true;
				}
				return false;
			}

			void addKind(const Kind& kind)
			{
				const bool isThere = hasArt(kind);
				if (!isThere && !gTogether)
					return;
				gKinds.push_back(kind);
				if (!isThere)
					gKinds.back().mName = nullptr;
			}

			void collectKinds(int zone, int act)
			{
				gKinds.clear();
				for (const LocalKind& local : LOCALS)
				{
					if (local.mTheme != gTheme)
						continue;
					Kind kind = { 0, 0, 0, local.mName };
					kind.mLocal = (int)local.mKind;
					gKinds.push_back(kind);
				}
				// The machine's own zones have their own art instead of the act's
				const KindList list = (gTheme > madeact::ROBOTNIKLAND) ? KindList{ nullptr, 0 } : getKinds(zone, act);
				for (int k = 0; k < list.mCount; ++k)
				{
					Kind kind = list.mKinds[k];
					if (kind.mFrame == 0xff)
					{
						// Their setup data in the ROM has all of it
						const uint32 setup = kind.mMapping;
						kind.mMapping = emu().readMemory32(setup);
						kind.mAttributes = emu().readMemory16(setup + 4);
						kind.mFrame = emu().readMemory8(setup + 10);
					}
					addKind(kind);
				}
				for (const Kind& kind : GENERAL)
				{
					if ((int)gKinds.size() < MAX_KINDS)
						addKind(kind);
				}
				// With friends, all consoles need the same number of them. Whatever isn't there on this one looks like something else
				const Kind* good = nullptr;
				for (const Kind& kind : gKinds)
				{
					if (nullptr == good && nullptr != kind.mName)
						good = &kind;
				}
				const Kind instead = (nullptr != good) ? *good : GENERAL[0];
				for (Kind& kind : gKinds)
				{
					if (nullptr == kind.mName)
						kind = instead;
				}
				if (gKinds.empty())
					gKinds.push_back(GENERAL[0]);
				gKind = 0;
			}

			struct Piece { int mX, mY; uint8 mSize; uint16 mPattern; };
			void getPieces(const Kind& kind, std::vector<Piece>& outPieces, int& outBottom)
			{
				EmulatorInterface& emulatorInterface = emu();
				uint32 frame = kind.mMapping + emulatorInterface.readMemory16(kind.mMapping + kind.mFrame * 2);
				const int count = clamp((int)emulatorInterface.readMemory16(frame), 0, 40);
				frame += 2;
				outPieces.clear();
				outBottom = -999;
				for (int k = 0; k < count; ++k)
				{
					Piece piece;
					piece.mY = (int8)emulatorInterface.readMemory8(frame);
					piece.mSize = emulatorInterface.readMemory8(frame + 1);
					piece.mPattern = (uint16)((emulatorInterface.readMemory16(frame + 2) + kind.mAttributes) & 0x7fff);
					piece.mX = (int16)emulatorInterface.readMemory16(frame + 4);
					frame += 6;
					outBottom = std::max(outBottom, piece.mY + ((piece.mSize & 3) + 1) * 8);
					outPieces.push_back(piece);
				}
			}

			// How it looks, without any empty lines at its bottom
			struct Shape
			{
				std::vector<Piece> mPieces;
				int mLeft = 0, mTop = 0, mRight = 0, mBottom = 0;
				uint64 mKey = 0;			// Of its own picture, instead of the pieces
				Bitmap mPicture;			// For the bottom screen
			};
			std::vector<Shape> gShapes;

			void paintShape(const Kind& kind, Shape& shape)
			{
				int bottom = 0;
				const int SIZE = 256;
				std::vector<uint32> pixels((size_t)(SIZE * SIZE), 0);
				if (kind.mLocal >= 0)
				{
					Bitmap bitmap;
					Vec2i origin;
					madelocals::paint((madeact::VisitorKind)kind.mLocal, 0, bitmap, origin);
					shape.mKey = rmx::getMurmur2_64(String(0, "n3ds_zonehunt_%d", kind.mLocal));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(shape.mKey);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					sprite.accessBitmap() = bitmap;
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
					for (int y = 0; y < bitmap.getHeight(); ++y)
					{
						for (int x = 0; x < bitmap.getWidth(); ++x)
						{
							const int px = SIZE / 2 + x - origin.x;
							const int py = SIZE / 2 + y - origin.y;
							const uint32 color = bitmap.getData()[x + y * bitmap.getWidth()];
							if ((color >> 24) >= 0x80 && px >= 0 && py >= 0 && px < SIZE && py < SIZE)
								pixels[(size_t)(px + py * SIZE)] = color | 0xff000000;
						}
					}
				}
				else
				{
					getPieces(kind, shape.mPieces, bottom);
				}
				const PaletteBase& palette = RenderParts::instance().getPaletteManager().getMainPalette(0);
				const uint8* vram = emu().getVRam();
				for (size_t k = shape.mPieces.size(); k-- > 0; )		// The first one is on top
				{
					const Piece& piece = shape.mPieces[k];
					const int columns = ((piece.mSize >> 2) & 3) + 1;
					const int rows = (piece.mSize & 3) + 1;
					for (int py = 0; py < rows * 8; ++py)
					{
						for (int px = 0; px < columns * 8; ++px)
						{
							const int sx = (piece.mPattern & 0x0800) ? (columns * 8 - 1 - px) : px;
							const int sy = (piece.mPattern & 0x1000) ? (rows * 8 - 1 - py) : py;
							const int pattern = ((piece.mPattern & 0x07ff) + (sx >> 3) * rows + (sy >> 3)) & 0x07ff;
							const uint8* data = vram + pattern * 0x20 + (sy & 7) * 4;
							// The memory is a copy of the Mega Drive's, two bytes swapped each
							const uint8 value = data[((sx & 7) >> 1) ^ 1];
							const uint8 color = (sx & 1) ? (value & 0x0f) : (value >> 4);
							const int x = SIZE / 2 + piece.mX + px;
							const int y = SIZE / 2 + piece.mY + py;
							if (color != 0 && x >= 0 && y >= 0 && x < SIZE && y < SIZE)
								pixels[(size_t)(x + y * SIZE)] = palette.getEntry(((piece.mPattern >> 13) & 3) * 16 + color) | 0xff000000;
						}
					}
				}
				shape.mLeft = shape.mTop = SIZE;
				shape.mRight = shape.mBottom = 0;
				for (int y = 0; y < SIZE; ++y)
				{
					for (int x = 0; x < SIZE; ++x)
					{
						if (pixels[(size_t)(x + y * SIZE)] == 0)
							continue;
						shape.mLeft = std::min(shape.mLeft, x);
						shape.mTop = std::min(shape.mTop, y);
						shape.mRight = std::max(shape.mRight, x + 1);
						shape.mBottom = std::max(shape.mBottom, y + 1);
					}
				}
				if (shape.mRight <= shape.mLeft)
				{
					shape.mLeft = shape.mTop = SIZE / 2;
					shape.mRight = shape.mBottom = SIZE / 2 + 1;
				}
				// Made smaller, if it doesn't fit
				const int width = shape.mRight - shape.mLeft;
				const int height = shape.mBottom - shape.mTop;
				const int most = std::max(width, height);
				const int fits = std::min(most, 34);
				shape.mPicture.create(std::max(width * fits / most, 1), std::max(height * fits / most, 1), 0);
				for (int y = 0; y < shape.mPicture.getHeight(); ++y)
				{
					for (int x = 0; x < shape.mPicture.getWidth(); ++x)
						shape.mPicture.getData()[x + y * shape.mPicture.getWidth()] = pixels[(size_t)(shape.mLeft + (2 * x + 1) * most / (2 * fits) + (shape.mTop + (2 * y + 1) * most / (2 * fits)) * SIZE)];
				}
				shape.mLeft -= SIZE / 2;
				shape.mRight -= SIZE / 2;
				shape.mTop -= SIZE / 2;
				shape.mBottom -= SIZE / 2;
			}

			void drawKind(int kind, float x, float y, int wobble, const Color& tint = Color::WHITE)
			{
				if (kind < 0 || kind >= (int)gShapes.size())
					return;
				const Shape& shape = gShapes[(size_t)kind];
				const int shake = (wobble > 0) ? (((wobble >> 1) & 1) ? 1 : -1) : 0;
				const int px = roundToInt(x) - (int)emu().readMemory16(0xffffee80) - (shape.mLeft + shape.mRight) / 2 + shake;
				const int py = roundToInt(y) - (int)(int16)emu().readMemory16(0xffffee84) - shape.mBottom + 1;
				if (px + shape.mRight < -8 || px + shape.mLeft > VideoOut::instance().getScreenWidth() + 8 || py + shape.mBottom < -8 || py + shape.mTop > 240)
					return;
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				if (shape.mKey != 0)
				{
					spriteManager.drawCustomSprite(shape.mKey, Vec2i(px, py), 0, 0, 0x9d00, tint);
					return;
				}
				for (size_t k = shape.mPieces.size(); k-- > 0; )
				{
					const Piece& piece = shape.mPieces[k];
					spriteManager.drawVdpSprite(Vec2i(px + piece.mX, py + piece.mY), piece.mSize, piece.mPattern, 0x9d00, tint, Color::TRANSPARENT);
				}
			}


			// ----- The bottom screen -----

			const int MAP_WIDTH = 214;
			const int MAP_HEIGHT = 124;
			const Recti MAP(4, 26, MAP_WIDTH, MAP_HEIGHT);
			const Recti HEADER(4, 3, 312, 20);
			const Recti SIDE(222, 26, 94, 124);
			const Recti KINDS_AREA(4, 153, 312, 56);
			const Recti BUTTON_ACTION(4, 212, 200, 25);
			const Recti BUTTON_WHISTLE(208, 212, 108, 25);
			const Recti ROLES[3] = { Recti(12, 74, 94, 34), Recti(113, 74, 94, 34), Recti(214, 74, 94, 34) };
			const Recti FEWER(60, 142, 40, 28);
			const Recti MORE(220, 142, 40, 28);
			const Recti START(70, 190, 180, 40);

			std::vector<uint32> gMapPicture;
			uint32 gMapVersion = 0;

			void paintMap()
			{
				gMapPicture.assign((size_t)(MAP_WIDTH * MAP_HEIGHT), rgb(0x10142c));
				const hidenav::Area& area = gMap.getArea();
				const int width = area.mRight - area.mLeft;
				const int height = area.mBottom - area.mTop;
				for (int y = 0; y < MAP_HEIGHT; ++y)
				{
					for (int x = 0; x < MAP_WIDTH; ++x)
					{
						const int px = area.mLeft + (x * 2 + 1) * width / (MAP_WIDTH * 2);
						const int py = area.mTop + (y * 2 + 1) * height / (MAP_HEIGHT * 2);
						hidenav::Solid solid = getSolid(px, py);
						// Many blocks deep in the ground aren't solid, as nobody ever gets there
						if (solid == hidenav::Solid::NO && getSolid(px, py - 16) == hidenav::Solid::ALL && getSolid(px - 16, py) != hidenav::Solid::NO && getSolid(px + 16, py) != hidenav::Solid::NO)
							solid = hidenav::Solid::ALL;
						const bool isEdge = (solid != hidenav::Solid::NO && getSolid(px, py - height / MAP_HEIGHT - 1) == hidenav::Solid::NO && getSolid(px, py - 17) == hidenav::Solid::NO);
						if (solid != hidenav::Solid::NO)
							gMapPicture[(size_t)(x + y * MAP_WIDTH)] = isEdge ? rgb(0x78c8a8) : rgb((((x + y) & 3) == 0) ? 0x34506c : 0x2c4460);
						else if (((x ^ y) & 15) == 0)
							gMapPicture[(size_t)(x + y * MAP_WIDTH)] = rgb(0x141a38);
					}
				}
				++gMapVersion;
			}

			class HuntPage : public bottomscreen::Page
			{
			public:
				virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
				{
					mCanvas.setPixels((uint32*)canvas);
					mCanvas.resetClip();
					mParts.clear();
					if (touch.mDown)
						onTouch(Vec2i(touch.mX, touch.mY));
					++mFrames;

					const Stage stage = (gStage == Stage::RESULTS) ? Stage::FINISHED : gStage;
					if (stage != mLastStage || mLastMap != gMapVersion)
						everything = true;
					mLastStage = stage;
					mLastMap = gMapVersion;
					if (stage == Stage::LOBBY)
					{
						const uint32 key = (uint32)gRole * 100 + (uint32)gNumPlayers + (gHasMap ? 1000 : 0);
						if (everything || key != mLastKey)
						{
							drawLobby();
							everything = true;
						}
						mLastKey = key;
						return finish(everything);
					}
					if (stage == Stage::WAITING)
					{
						if (everything || (mFrames % 15) == 0)
						{
							drawWaiting();
							everything = true;
						}
						return finish(everything);
					}
					const Player* me = getMe();
					if (nullptr == me)
						return finish(everything);

					if (everything)
						mCanvas.fill(Recti(0, 0, 320, 240), rgb(0x141830));
					const uint32 headerKey = (uint32)(gGame.getFramesLeft() / 60) * 100 + (uint32)gGame.countHidden() * 2 + (me->mSeeks ? 1 : 0) + ((uint32)gGame.getPhase() << 24);
					if (everything || headerKey != mLastHeader)
					{
						drawHeader(*me);
						drawSide(*me);
						add(HEADER);
						add(SIDE);
					}
					mLastHeader = headerKey;
					if (everything || (mFrames % 6) == 0)
					{
						drawMap(*me);
						add(MAP);
					}
					const uint32 kindKey = (uint32)gKind * 4 + (me->mSeeks ? 1 : 0) + ((me->mKind >= 0) ? 2 : 0) + ((me->mWhistle > 0) ? 1000 : 0);
					if (everything || kindKey != mLastKey)
					{
						drawKinds(*me);
						drawButtons(*me);
						add(KINDS_AREA);
						add(Recti(0, 210, 320, 30));
					}
					mLastKey = kindKey;
					return finish(everything);
				}

			private:
				void add(const Recti& rect)
				{
					Area area;
					area.mX = rect.x;
					area.mY = rect.y;
					area.mWidth = rect.width;
					area.mHeight = rect.height;
					mParts.push_back(area);
				}

				Area finish(bool everything)
				{
					Area area;
					if (everything)
						mParts.clear();
					if (everything || !mParts.empty())
					{
						area.mWidth = gear::Canvas::WIDTH;
						area.mHeight = gear::Canvas::HEIGHT;
					}
					return area;
				}

				void onTouch(const Vec2i& at)
				{
					if (gStage == Stage::LOBBY && !gTogether)
					{
						for (int k = 0; k < 3; ++k)
						{
							if (ROLES[k].contains(at))
							{
								gRole = (k == 0) ? Role::HIDE : (k == 1) ? Role::ANY : Role::SEEK;
								playSound(0x5b);
							}
						}
						if (FEWER.contains(at) || MORE.contains(at))
						{
							gNumPlayers = clamp(gNumPlayers + (MORE.contains(at) ? 1 : -1), 6, MAX_PLAYERS);
							playSound(0x5b);
						}
						if (START.contains(at))
							gStartAsked = true;
						return;
					}
					const Player* me = getMe();
					if (nullptr == me || gStage != Stage::PLAYING)
						return;
					if (BUTTON_ACTION.contains(at))
						gActionAsked = true;
					else if (BUTTON_WHISTLE.contains(at))
						gWhistleAsked = true;
					else if (KINDS_AREA.contains(at) && !me->mSeeks && me->mKind < 0)
					{
						const int width = KINDS_AREA.width / std::max((int)gKinds.size(), 1);
						const int kind = (at.x - KINDS_AREA.x) / width;
						if (kind >= 0 && kind < (int)gKinds.size())
						{
							if (kind == gKind)
								gActionAsked = true;
							gKind = kind;
							playSound(0x5b, 0.6f);
						}
					}
				}

				void drawBackground()
				{
					mCanvas.fill(Recti(0, 0, 320, 240), rgb(0x141830));
					for (int y = 0; y < 240; y += 16)
						mCanvas.fill(Recti(0, y, 320, 1), rgb(0x1c2244));
					for (int x = 0; x < 320; x += 16)
						mCanvas.fill(Recti(x, 0, 1, 240), rgb(0x1c2244));
				}

				void drawWaiting()
				{
					drawBackground();
					const Recti title(20, 6, 280, 24);
					mCanvas.drawPanel(title, rgb(0x60e0a0), 100);
					mCanvas.drawLabel(title, "HIDE AND SEEK", rgb(0xffffff));
					mCanvas.drawText(global::mOxyfontRegular, Recti(0, 36, 320, 14), getPlaceName(), 5, rgb(0xffe070));
					mCanvas.drawText(global::mOxyfontSmall, Recti(0, 55, 320, 12), "It starts once everybody is here:", 5, rgb(0xb0c0e0));
					std::vector<spynet::Person> people;
					{
						spynet::LockedSession session;
						people = session->getPeople();
					}
					for (size_t k = 0; k < gNicknames.size(); ++k)
					{
						bool isHere = ((int)k == gMe && gHasMap);
						for (const spynet::Person& person : people)
							isHere |= (person.mName == gNicknames[k] && person.mIsLoaded);
						const Recti row(60, 76 + (int)k * 22, 200, 19);
						mCanvas.drawPanel(row, rgb(isHere ? 0x60e060 : 0x8090d0), isHere ? 120 : 30);
						mCanvas.drawText(global::mOxyfontRegular, Recti(row.x + 10, row.y, 120, row.height), gNicknames[k], 4, rgb(0xffffff));
						mCanvas.drawText(global::mOxyfontTiny, Recti(row.x, row.y, row.width - 10, row.height), isHere ? "HERE!" : "on the way", 6, rgb(isHere ? 0xffffff : 0x9098b8));
					}
				}

				void drawLobby()
				{
					if (gTogether)
					{
						drawWaiting();
						return;
					}
					drawBackground();
					const Recti title(20, 6, 280, 24);
					mCanvas.drawPanel(title, rgb(0x60e0a0), 100);
					mCanvas.drawLabel(title, "HIDE AND SEEK", rgb(0xffffff));
					mCanvas.drawText(global::mOxyfontRegular, Recti(0, 36, 320, 14), getPlaceName(), 5, rgb(0xffe070));
					mCanvas.drawText(global::mOxyfontSmall, Recti(0, 55, 320, 12), "Have a look around first! Then:", 5, rgb(0xb0c0e0));
					mCanvas.drawText(global::mOxyfontTiny, Recti(0, 229, 320, 9), "With friends:  Hide and Seek > Open a ship > Where: Any zone", 5, rgb(0x7080b0));
					static const char* const NAMES[3] = { "HIDE", "SURPRISE", "SEEK" };
					static const uint32 COLORS[3] = { 0x58c8ff, 0xffd040, 0xff6050 };
					for (int k = 0; k < 3; ++k)
					{
						const bool isChosen = (gRole == ((k == 0) ? Role::HIDE : (k == 1) ? Role::ANY : Role::SEEK));
						mCanvas.drawPanel(ROLES[k], rgb(COLORS[k]), isChosen ? 200 : 30);
						mCanvas.drawLabel(ROLES[k], NAMES[k], rgb(isChosen ? 0xffffff : 0x9098b8));
					}
					mCanvas.drawText(global::mOxyfontSmall, Recti(0, 120, 320, 12), "Players", 5, rgb(0xb0c0e0));
					mCanvas.drawPanel(FEWER, rgb(0x8090d0), (gNumPlayers > 6) ? 110 : 20);
					mCanvas.drawArrow(FEWER.x + FEWER.width / 2, FEWER.y + FEWER.height / 2, false, rgb(0xffffff));
					mCanvas.drawPanel(MORE, rgb(0x8090d0), (gNumPlayers < MAX_PLAYERS) ? 110 : 20);
					mCanvas.drawArrow(MORE.x + MORE.width / 2, MORE.y + MORE.height / 2, true, rgb(0xffffff));
					mCanvas.drawText(global::mOxyfontRegular, Recti(100, 141, 120, 14), std::to_string(gNumPlayers), 5, rgb(0xffffff));
					mCanvas.drawText(global::mOxyfontTiny, Recti(100, 158, 120, 10), (getNumSeekers(gNumPlayers) == 1) ? std::string("one of them seeks") : (std::to_string(getNumSeekers(gNumPlayers)) + " of them seek"), 5, rgb(0x90a0c8));
					mCanvas.drawPanel(START, rgb(0x60e060), gHasMap ? 200 : 20);
					mCanvas.drawLabel(START, gHasMap ? "START  (L)" : "ONE MOMENT", rgb(0xffffff));
				}

				void drawHeader(const Player& me)
				{
					const uint32 neon = me.mSeeks ? rgb(0xff6050) : rgb(0x58c8ff);
					mCanvas.fill(HEADER, rgb(0x141830));
					mCanvas.drawPanel(HEADER, neon, 90);
					const int seconds = (gGame.getFramesLeft() + 59) / 60;
					const Recti text(HEADER.x + 8, HEADER.y + 4, HEADER.width - 16, 12);
					const char* line = (gGame.getPhase() == Phase::OVER) ? "THAT'S IT!" : (gGame.getPhase() == Phase::HIDE) ? (me.mSeeks ? "YOU SEEK! No peeking..." : "HIDE! They're counting") : me.mSeeks ? "SEEK! Look into things" : "Stay hidden!";
					mCanvas.drawText(global::mOxyfontSmall, text, line, 4, rgb(0xffffff));
					mCanvas.drawText(global::mOxyfontRegular, Recti(text.x, text.y - 1, text.width, 12), *String(0, "%d:%02d", seconds / 60, seconds % 60), 6, rgb(seconds <= 30 ? 0xff9060 : 0xffe070));
				}

				void drawSide(const Player& me)
				{
					// Who's who: heads would be nice, but the names tell more
					mCanvas.fill(SIDE, rgb(0x141830));
					const std::vector<Player>& players = gGame.getPlayers();
					mCanvas.drawText(global::mOxyfontTiny, Recti(SIDE.x, SIDE.y, SIDE.width, 10), std::to_string(gGame.countHidden()) + " STILL HIDDEN", 5, rgb(0xffe070));
					for (size_t k = 0; k < players.size(); ++k)
					{
						const int y = SIDE.y + 11 + (int)k * 9;
						const Player& player = players[k];
						const uint32 color = player.mSeeks ? (player.mSoughtFirst ? 0xff6050 : 0xc08070) : 0x58c8ff;
						mCanvas.drawDisc((float)SIDE.x + 6.0f, (float)y + 5.0f, 2.6f, rgb(color));
						mCanvas.drawText(global::mOxyfontTiny, Recti(SIDE.x + 12, y, 60, 10), getName((int)k), 1, rgb(((int)k == gMe) ? 0xffffff : (k < gNicknames.size()) ? 0xffe070 : 0xc0c8e0));
						if (player.mFinds > 0)
							mCanvas.drawText(global::mOxyfontTiny, Recti(SIDE.x, y, SIDE.width - 2, 10), "+" + std::to_string(player.mFinds), 3, rgb(0xff9080));
					}
				}

				void drawMap(const Player& me)
				{
					if (gMapPicture.size() != (size_t)(MAP_WIDTH * MAP_HEIGHT))
						return;
					for (int y = 0; y < MAP_HEIGHT; ++y)
						memcpy(&mCanvas.access(MAP.x, MAP.y + y), &gMapPicture[(size_t)(y * MAP_WIDTH)], MAP_WIDTH * sizeof(uint32));
					mCanvas.setClip(MAP);
					for (const Call& call : gGame.getCalls())
					{
						const Vec2f at = getMapPosition(call.mX, call.mY - 16.0f);
						const float part = (float)(call.mFrames % 40) / 40.0f;
						const uint32 color = rgb(0xffd840);
						for (int k = 0; k < 20; ++k)
						{
							const float angle = (float)k * 0.31416f;
							mCanvas.drawDisc(at.x + std::cos(angle) * (3.0f + part * 9.0f), at.y + std::sin(angle) * (3.0f + part * 9.0f), 0.8f, color, 255 - (int)(part * 200.0f));
						}
						mCanvas.drawDisc(at.x, at.y, 2.0f, color);
					}
					// Everybody sees their own side
					const std::vector<Player>& players = gGame.getPlayers();
					for (size_t k = players.size(); k-- > 0; )
					{
						const Player& player = players[k];
						if ((int)k != gMe && player.mSeeks != me.mSeeks && gGame.getPhase() != Phase::OVER)
							continue;
						const Vec2f at = getMapPosition(player.mX, player.mY - 16.0f);
						if ((int)k == gMe)
							mCanvas.drawDisc(at.x, at.y, ((mFrames / 12) & 1) ? 4.4f : 3.6f, rgb(0xffffff));
						mCanvas.drawDisc(at.x, at.y, 2.4f, rgb(player.mSeeks ? 0xff6050 : 0x58c8ff));
					}
					mCanvas.resetClip();
				}

				Vec2f getMapPosition(float x, float y) const
				{
					const hidenav::Area& area = gMap.getArea();
					return Vec2f((float)MAP.x + clamp((x - (float)area.mLeft) / (float)(area.mRight - area.mLeft), 0.0f, 1.0f) * (float)MAP_WIDTH, (float)MAP.y + clamp((y - (float)area.mTop) / (float)(area.mBottom - area.mTop), 0.0f, 1.0f) * (float)MAP_HEIGHT);
				}

				void drawKinds(const Player& me)
				{
					mCanvas.fill(KINDS_AREA, rgb(0x141830));
					const int width = KINDS_AREA.width / std::max((int)gKinds.size(), 1);
					for (int k = 0; k < (int)gKinds.size() && k < (int)gShapes.size(); ++k)
					{
						const Recti rect(KINDS_AREA.x + k * width, KINDS_AREA.y, width - 2, KINDS_AREA.height);
						const bool isChosen = (k == gKind && !me.mSeeks);
						mCanvas.drawPanel(rect, isChosen ? rgb(0x60e0a0) : rgb(0x5060a0), isChosen ? 130 : 25, 4);
						const Bitmap& picture = gShapes[(size_t)k].mPicture;
						const int scale = (picture.getWidth() * 2 <= width - 8 && picture.getHeight() * 2 <= 40) ? 2 : 1;
						const int left = rect.x + (rect.width - picture.getWidth() * scale) / 2;
						const int top = rect.y + (44 - picture.getHeight() * scale) / 2;
						for (int y = 0; y < picture.getHeight() * scale; ++y)
						{
							for (int x = 0; x < picture.getWidth() * scale; ++x)
							{
								const uint32 color = picture.getData()[x / scale + (y / scale) * picture.getWidth()];
								if (color != 0 && left + x >= rect.x + 1 && left + x < rect.x + rect.width - 1)
									mCanvas.access(left + x, top + y) = color;
							}
						}
						mCanvas.setClip(rect);
						mCanvas.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + rect.height - 12, rect.width, 10), (width >= 70) ? gKinds[(size_t)k].mName : "", 5, rgb(isChosen ? 0xffffff : 0x90a0c8));
						mCanvas.resetClip();
					}
				}

				void drawButtons(const Player& me)
				{
					mCanvas.fill(Recti(0, 210, 320, 30), rgb(0x141830));
					mCanvas.drawPanel(BUTTON_ACTION, me.mSeeks ? rgb(0xff6050) : rgb(0x60e0a0), 120);
					mCanvas.drawLabel(BUTTON_ACTION, me.mSeeks ? std::string("Y  LOOK INTO IT") : (me.mKind >= 0) ? std::string("Y  BE YOURSELF") : (std::string("Y  BE A ") + gKinds[(size_t)gKind].mName), rgb(0xffffff));
					mCanvas.drawPanel(BUTTON_WHISTLE, rgb(0xffd040), (me.mSeeks || me.mWhistle > 0) ? 15 : 120);
					mCanvas.drawLabel(BUTTON_WHISTLE, "L  TEASE", rgb(me.mSeeks ? 0x807860 : 0xffffff));
				}

			private:
				gear::Canvas mCanvas;
				int mFrames = 0;
				Stage mLastStage = Stage::RESULTS;
				uint32 mLastMap = 0;
				uint32 mLastKey = 0;
				uint32 mLastHeader = 0;
			};
			HuntPage gPage;


			// ----- In the act -----

			void writeStart(int x, int groundY)
			{
				EmulatorInterface& emulatorInterface = emu();
				const Place& place = gSpot;
				const uint16 zoneAndAct = (uint16)((place.mZone << 8) | place.mAct);
				const int halfWidth = VideoOut::instance().getScreenWidth() / 2;
				emulatorInterface.writeMemory8(0xfffffe2a, 1);						// As if there was a star post
				emulatorInterface.writeMemory8(0xfffffe2b, 1);
				emulatorInterface.writeMemory16(0xfffffe2c, zoneAndAct);
				emulatorInterface.writeMemory16(0xffffff9a, zoneAndAct);
				emulatorInterface.writeMemory16(0xfffffe2e, (uint16)x);
				emulatorInterface.writeMemory16(0xfffffe30, (uint16)(groundY - 20));
				emulatorInterface.writeMemory16(0xfffffe32, 1);						// Rings
				emulatorInterface.writeMemory32(0xfffffe34, 0);						// Time
				emulatorInterface.writeMemory16(0xfffffe38, 0x0680);
				emulatorInterface.writeMemory16(0xfffffe3a, 0x0c0d);
				emulatorInterface.writeMemory16(0xfffffe3c, (uint16)std::max<int>(x - halfWidth, 1));
				emulatorInterface.writeMemory16(0xfffffe3e, (uint16)std::max(groundY - 116, 0));
				emulatorInterface.writeMemory16(0xfffffe40, (gTheme >= 0) ? 0x1000 : emulatorInterface.readMemory16(0x006d2c + place.mZone * 4 + place.mAct * 2));		// The act's usual water
				emulatorInterface.writeMemory8(0xfffffe42, 0);
				emulatorInterface.writeMemory8(0xfffffe43, 0);
				emulatorInterface.writeMemory16(0xfffffe44, (uint16)(groundY + 1000));
				emulatorInterface.writeMemory8(0xfffffe46, 0);
				emulatorInterface.writeMemory8(0xfffffe48, 0);
			}

			void prepareMap()
			{
				const Place& place = gSpot;
				const int levelWidth = emu().readMemory16(0xffff8000) * 128;
				const int levelHeight = emu().readMemory16(0xffff8004) * 128;
				std::vector<hidenav::Spring> springs;
				for (const SpringPlace& other : SPRINGS)
				{
					if (other.mZone != place.mZone || other.mAct != place.mAct)
						continue;
					hidenav::Spring spring;
					spring.mX = other.mX;
					spring.mY = other.mY;
					spring.mIsStrong = other.mIsStrong;
					springs.push_back(spring);
				}
				const u64 before = svcGetSystemTick();
				const int nodes = gMap.build(getArea(place.mX, place.mY, levelWidth, levelHeight), place.mX, place.mY, &getSolid, springs);
				collectKinds(place.mZone, place.mAct);
				paintMap();
				gHasMap = (nodes >= 40);
				RMX_LOG_INFO("Zone hunt: place " << gPlace << ", " << nodes << " places to stand, " << (int)gKinds.size() << " kinds, " << (int)((svcGetSystemTick() - before) / 268123) << " ms");
			}

			void chooseCast()
			{
				// Everybody else is somebody else. Friends are the ones from the lobby, in their colors
				std::vector<int> taken;
				for (int seat : gSeats)
				{
					if (spygame::Art::getCrewFur(seat) == 0)
						taken.push_back(spygame::Art::getCrewBody(seat));
				}
				if (!gTogether && gCharacters >= 1 && gCharacters <= 3)
					taken.push_back(gCharacters - 1);
				if (gTogether)
					gRandom = (gRoundSeed ^ 0x3c6ef35f) | 1;
				std::vector<int> stars, others;
				for (int k = 0; k < NUM_CAST; ++k)
				{
					if (std::find(taken.begin(), taken.end(), k) == taken.end())
						((k < 3) ? stars : others).push_back(k);
				}
				for (size_t k = others.size() - 1; k > 0; --k)
					std::swap(others[k], others[(size_t)random((uint32)k + 1)]);
				stars.insert(stars.end(), others.begin(), others.end());
				const int numReal = std::max((int)gSeats.size(), 1);
				for (int k = 0; k < MAX_PLAYERS; ++k)
				{
					Actor& actor = gActors[k];
					actor.mCast = (k >= numReal) ? stars[(size_t)(k - numReal) % stars.size()] : (k < (int)gSeats.size()) ? spygame::Art::getCrewBody(gSeats[(size_t)k]) : 0;
					actor.mFur = (k < (int)gSeats.size()) ? spygame::Art::getCrewFur(gSeats[(size_t)k]) : 0;
					actor.mLook = Look();
					const Cast& cast = CAST[actor.mCast];
					if (cast.mFur != 0)
					{
						actor.mLook.setColor(Look::FUR, rgb(cast.mFur));
						actor.mLook.setColor(Look::SKIN, rgb(cast.mSkin));
						actor.mLook.setColor(Look::SHOES, rgb(cast.mShoes));
						actor.mLook.setName(cast.mName);
					}
				}
			}

			void letGo()
			{
				if (!gIsHeld)
					return;
				gIsHeld = false;
				emu().writeMemory8(0xffffb02e, 0);
				emu().writeMemory8(0xffffb020, 0x05);
			}

			void stop()
			{
				if (!gRunning)
					return;
				if (gStage != Stage::RESULTS)
					letGo();
				if (gTheme >= 0)
					madezone::remove();
				if (gTogether)
					spynet::end();
				gTogether = false;
				gMe = 0;
				gNicknames.clear();
				gSeats.clear();
				gTheme = -1;
				gRunning = false;
				gStage = Stage::LOBBY;
				gHasMap = false;
				gFading = false;
				gGame = Game();
				gMap.clear();
				gShapes.clear();
				gKinds.clear();
				gMapPicture.clear();
				gear::lendScreen(nullptr);
				gpu::clearImageParts();
				RMX_LOG_INFO("Zone hunt: over");
			}

			void startAct()
			{
				choosePlace();
				gStarting = true;
				::Game::instance().startIntoLevel(::Game::Mode::ACT_SELECT, 0, getStartZoneAct(), gCharacters);
				GameApp::instance().getGameView().setFadedIn();
			}

			void beginRound();

			void startRound()
			{
				gMe = gTogether ? gMe : 0;
				if (!gTogether)
				{
					gNicknames.clear();
					gSeats.clear();
				}
				chooseCast();
				gShapes.assign(gKinds.size(), Shape());		// Only now, with the act's colors
				for (size_t k = 0; k < gKinds.size(); ++k)
					paintShape(gKinds[k], gShapes[k]);
				Setup setup;
				setup.mNumPlayers = gNumPlayers;
				setup.mNumSeekers = getNumSeekers(gNumPlayers);
				setup.mNumKinds = (int)gKinds.size();
				setup.mNumReal = std::max((int)gSeats.size(), 1);
				setup.mRole = gRole;
				setup.mSeed = gTogether ? (gRoundSeed + gAttempt) : random(0x7ffffff);
				const Place& place = gSpot;
				setup.mStartX = place.mX;
				setup.mStartY = place.mY;
				if (!gGame.start(setup, gMap))
				{
					RMX_LOG_INFO("Zone hunt: no room for a round here");
					++gAttempt;
					startAct();
					return;
				}
				if (gTogether)
				{
					gStage = Stage::WAITING;
					gOwn = spynet::Frame();
					spynet::LockedSession()->setLoaded();
					return;
				}
				beginRound();
			}

			void beginRound()
			{
				const Place& place = gSpot;
				gStage = Stage::PLAYING;
				gKind = (int)random((uint32)gKinds.size());
				gFinishedFrames = 0.0f;
				gWasDisguised = false;
				// Everybody begins in the same spot
				emu().writeMemory16(0xffffb010, (uint16)place.mX);
				emu().writeMemory16(0xffffb014, (uint16)(place.mY - emu().readMemory8(0xffffb01e)));
				emu().writeMemory16(0xffffb018, 0);
				emu().writeMemory16(0xffffb01a, 0);
				emu().writeMemory16(0xffffb01c, 0);
				const bool seeks = getMe()->mSeeks;
				showMessage(seeks ? (String(0, "YOU SEEK! Find at least %d of them", gGame.getGoal())).toStdString() : std::string("HIDE! Pick a thing below, press Y"), 200, seeks ? Color(1.0f, 0.5f, 0.4f) : Color(0.5f, 0.85f, 1.0f));
				playSound(seeks ? 0xae : 0x63);
				RMX_LOG_INFO("Zone hunt: a round with " << gNumPlayers << ", " << (seeks ? "seeking" : "hiding"));
			}

			bool isNewFrame()
			{
				EmulatorInterface& emulatorInterface = emu();
				if ((int8)emulatorInterface.readMemory8(0xfffff711) == 0)			// The act gets loaded
					chaosmode::skipLevelIntro();
				if (emulatorInterface.readMemory8(0xfffff600) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0)
					return false;
				const uint16 frameNumber = emulatorInterface.readMemory16(0xfffffe04);
				const bool newFrame = !gHasFrameNumber || frameNumber != gFrameNumber;
				gHasFrameNumber = true;
				gFrameNumber = frameNumber;
				return newFrame && emulatorInterface.readMemory8(0xffffb005) >= 0x02;
			}

			// A way back that doesn't lead into the same trap again: a spot where somebody dies right after coming back isn't a safe one
			bool findWayBack(int x, int y, Vec2i& outPosition)
			{
				if (gSinceBack < 300)
				{
					gSafe.erase(std::remove_if(gSafe.begin(), gSafe.end(), [&](const Vec2i& spot) { return std::abs(spot.x - x) < 64 && std::abs(spot.y - y) < 96; }), gSafe.end());
				}
				gSinceBack = 0;
				if (!gSafe.empty())
				{
					outPosition = gSafe.back();
					return true;
				}
				if (!gHasMap)
					return false;
				// None left, so it's somewhere else, and further away each time
				const int distance = 160 * (1 + gElsewhere % 6);
				++gElsewhere;
				int best = 0x7fffffff;
				for (const hidenav::Node& node : gMap.getNodes())
				{
					const int away = std::abs(node.mX - gSpot.mX) + std::abs(node.mY - gSpot.mY);
					if (!node.mIsLevel || away < distance || away >= best)
						continue;
					best = away;
					outPosition = Vec2i(node.mX, node.mY - 20);
				}
				return (best != 0x7fffffff);
			}

			void keepSafe()
			{
				// Nobody gets lost in here, and nobody drowns
				EmulatorInterface& emulatorInterface = emu();
				const hidenav::Area& area = gMap.getArea();
				if (emulatorInterface.readMemory16(0xfffffe20) == 0)
					emulatorInterface.writeMemory16(0xfffffe20, 1);
				else if (emulatorInterface.readMemory16(0xfffffe20) > 19)				// With 20, star posts lead into a bonus stage
					emulatorInterface.writeMemory16(0xfffffe20, 19);
				emulatorInterface.writeMemory32(0xffffff92, 0xffffffff);				// Giant rings lead to special stages, so there are none
				emulatorInterface.writeMemory8(0xffffb02c, 30);
				emulatorInterface.writeMemory8(0xffffb02b, emulatorInterface.readMemory8(0xffffb02b) | 0x02);		// Invincible, so no enemy gets in the way
				emulatorInterface.writeMemory8(0xfffffe1b, emulatorInterface.readMemory8(0xfffffe1b) | 0x07);
				if (!gHasMap)
					return;
				const uint16 left = (uint16)area.mLeft;
				const uint16 right = (uint16)std::max((int)area.mRight - (int)VideoOut::instance().getScreenWidth(), area.mLeft + 8);
				emulatorInterface.writeMemory16(0xffffee0c, left);
				emulatorInterface.writeMemory16(0xffffee0e, right);
				emulatorInterface.writeMemory16(0xffffee14, left);
				emulatorInterface.writeMemory16(0xffffee16, right);
				const uint16 bottom = (uint16)(std::min(area.mBottom + 160, (int)emulatorInterface.readMemory16(0xffff8004) * 128) - 224);
				emulatorInterface.writeMemory16(0xffffee12, bottom);
				emulatorInterface.writeMemory16(0xffffee1a, bottom);

				const int x = emulatorInterface.readMemory16(0xffffb010);
				const int y = emulatorInterface.readMemory16(0xffffb014);
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				if ((flags & 0x0a) == 0 && emulatorInterface.readMemory8(0xffffb005) == 0x02 && getSolid(x, y + emulatorInterface.readMemory8(0xffffb01e) + 4) != hidenav::Solid::NO && y < area.mBottom)
				{
					if (++gStandFrames >= 30 && (gSafe.empty() || std::abs(gSafe.back().x - x) >= 48 || std::abs(gSafe.back().y - y) >= 48))
					{
						if (gSafe.size() >= 12)
							gSafe.erase(gSafe.begin());
						gSafe.push_back(Vec2i(x, y));
					}
				}
				else
				{
					gStandFrames = 0;
				}
				++gSinceBack;
				const bool isLost = (y > area.mBottom + 190 && y < area.mBottom + 0x1000);
				const bool isHurtBadly = (emulatorInterface.readMemory8(0xffffb005) >= 0x06);
				Vec2i back;
				if ((isLost || isHurtBadly) && findWayBack(x, y, back))
				{
					RMX_LOG_INFO("Zone hunt: back from " << x << ", " << y << " to " << back.x << ", " << back.y << ", " << (int)gSafe.size() << " safe spots");
					gStandFrames = 0;
					emulatorInterface.writeMemory8(0xffffb005, 0x02);
					emulatorInterface.writeMemory16(0xffffb010, (uint16)back.x);
					emulatorInterface.writeMemory16(0xffffb014, (uint16)back.y);
					emulatorInterface.writeMemory16(0xffffb018, 0);
					emulatorInterface.writeMemory16(0xffffb01a, 0);
					emulatorInterface.writeMemory16(0xffffb01c, 0);
					emulatorInterface.writeMemory8(0xffffb02a, 0);
					emulatorInterface.writeMemory8(0xffffb02e, 0);
					emulatorInterface.writeMemory8(0xffffb034, 120);
					emulatorInterface.writeMemory8(0xfffff7aa, 0);
					showMessage("Back you go!", 90);
				}
			}

			void sendInput(const Input& input)
			{
				if (!gTogether)
				{
					gGame.setInput(gMe, input);
					return;
				}
				spynet::Place& place = gOwn.mPlace;
				place.mX = (uint16)clamp(roundToInt(input.mX), 1, 0xffff);
				place.mY = (uint16)clamp(roundToInt(input.mY), 1, 0xffff);
				place.mFlags = (input.mIsOnGround ? spynet::Place::ON_GROUND : 0) | (input.mFacesLeft ? spynet::Place::FACES_LEFT : 0) | (input.mAttacks ? spynet::Place::ATTACKS : 0);
				if (!gOwn.mInput.mUse)
					place.mKind = (uint8)clamp(input.mKind, 0, 7);
				place.mSprite = emu().readMemory16(0x801002);
				place.mTurn = emu().readMemory8(0xffffb026);
				gOwn.mInput.mUse |= input.mAction;
				gOwn.mInput.mOther |= input.mWhistle;
				gOwn.mInput.mJump |= input.mLeaves;
			}

			void giveInput()
			{
				EmulatorInterface& emulatorInterface = emu();
				const InputManager::ControllerScheme& controller = InputManager::instance().getController(0);
				const Player& me = *getMe();
				ControlsIn::Gamepad& gamepad = ControlsIn::instance().getGamepad(0);
				const uint16 pressed = gamepad.mCurrentInput;
				static uint16 last = 0;
				const uint16 fresh = (uint16)(pressed & ~last);
				last = pressed;

				Input input;
				input.mAction = gActionAsked || controller.Y.justPressed();
				input.mWhistle = gWhistleAsked || controller.L.justPressed();
				if (controller.R.justPressed() && !me.mSeeks && me.mKind < 0)
				{
					gKind = (gKind + 1) % std::max((int)gKinds.size(), 1);
					playSound(0x5b, 0.6f);
				}
				gActionAsked = gWhistleAsked = false;
				input.mKind = gKind;

				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const uint8 animation = emulatorInterface.readMemory8(0xffffb020);
				const float x = (float)emulatorInterface.readMemory16(0xffffb010);
				const float y = (float)(emulatorInterface.readMemory16(0xffffb014) + emulatorInterface.readMemory8(0xffffb01e));
				input.mX = x;
				input.mY = y;
				input.mIsOnGround = ((flags & 0x02) == 0);
				input.mFacesLeft = ((flags & 0x01) != 0);
				input.mAttacks = (animation == 0x02);

				const bool isDisguised = (me.mKind >= 0);
				const bool isStill = (me.mSeeks && gGame.getPhase() == Phase::HIDE) || me.mSearch > 0 || me.mDizzy > 0 || me.mFoundFrames > 0;
				if (isDisguised || isStill)
				{
					if (!gIsHeld)
					{
						// Only once there's ground below
						if (!input.mIsOnGround && !isDisguised)
						{
							gamepad.mCurrentInput = 0;
							sendInput(input);
							return;
						}
						gIsHeld = true;
						gHeldAt = Vec2f(x, y);
					}
					if (isDisguised)
					{
						// A thing may creep a little while nobody looks
						const float step = (pressed & (uint16)ControlsIn::Button::RIGHT) ? 0.5f : (pressed & (uint16)ControlsIn::Button::LEFT) ? -0.5f : 0.0f;
						if (step != 0.0f)
						{
							const int nx = roundToInt(gHeldAt.x + step * 12.0f);
							const int top = roundToInt(gHeldAt.y) - 8;
							int ground = -1;
							for (int k = 0; k < 18 && ground < 0; ++k)
							{
								if (getSolid(nx, top + k) != hidenav::Solid::NO)
									ground = top + k;
							}
							if (ground > top && getSolid(nx, top - 12) != hidenav::Solid::ALL)
							{
								gHeldAt.x += step;
								int here = -1;
								for (int k = 0; k < 18 && here < 0; ++k)
								{
									if (getSolid(roundToInt(gHeldAt.x), top + k) != hidenav::Solid::NO)
										here = top + k;
								}
								if (here > top)
									gHeldAt.y = (float)here;
							}
						}
						input.mLeaves = ((fresh & 0x70) != 0);
					}
					emulatorInterface.writeMemory8(0xffffb02e, 0x81);
					emulatorInterface.writeMemory16(0xffffb010, (uint16)roundToInt(gHeldAt.x));
					emulatorInterface.writeMemory16(0xffffb014, (uint16)(roundToInt(gHeldAt.y) - emulatorInterface.readMemory8(0xffffb01e)));
					emulatorInterface.writeMemory16(0xffffb018, 0);
					emulatorInterface.writeMemory16(0xffffb01a, 0);
					emulatorInterface.writeMemory16(0xffffb01c, 0);
					emulatorInterface.writeMemory8(0xffffb034, isDisguised ? 2 : 0);
					emulatorInterface.writeMemory8(0xffffb020, isDisguised ? 0x1c : (me.mSearch > 0 || (me.mSeeks && gGame.getPhase() == Phase::HIDE)) ? 0x08 : (me.mDizzy > 0) ? 0x0b : 0x05);
					input.mX = gHeldAt.x;
					input.mY = gHeldAt.y;
					input.mIsOnGround = true;
					input.mAttacks = false;
					gamepad.mCurrentInput = 0;
				}
				else
				{
					letGo();
				}
				sendInput(input);
			}

			void handleEvents()
			{
				const Player& me = *getMe();
				const std::vector<Player>& players = gGame.getPlayers();
				for (const EventInfo& info : gGame.getEvents())
				{
					// How loud it is depends on how far away it is
					float volume = 1.0f;
					if (info.mWho >= 0 && info.mWho != gMe && info.mWho < (int)players.size())
					{
						const Player& other = players[(size_t)info.mWho];
						const float distance = std::sqrt((other.mX - me.mX) * (other.mX - me.mX) + (other.mY - me.mY) * (other.mY - me.mY));
						volume = clamp(1.2f - distance / 420.0f, 0.0f, 1.0f);
					}
					switch (info.mEvent)
					{
						case Event::TICK:
							playSound(0x5b, 0.8f);
							break;
						case Event::SEEK:
							playSound(0x41);
							showMessage(me.mSeeks ? "READY OR NOT, HERE YOU COME!" : "THEY'RE COMING!", 130, Color(1.0f, 0.6f, 0.3f));
							break;
						case Event::DISGUISED:
						case Event::UNDISGUISED:
							playSound(0x3d, (info.mWho == gMe || !me.mSeeks) ? volume * 0.8f : volume * 0.25f);
							break;
						case Event::NO_ROOM:
							if (info.mWho == gMe)
							{
								playSound(0xb2, 0.7f);
								showMessage("Too close to another thing", 90);
							}
							break;
						case Event::SEARCHES:
							playSound(0x4a, volume * 0.7f);
							break;
						case Event::EMPTY:
							if (info.mWho == gMe)
								showMessage("Nobody in there... dizzy!", 80, Color(0.8f, 0.8f, 1.0f));
							playSound(0x7b, volume * 0.7f);
							break;
						case Event::FOUND:
						case Event::LOST:
						{
							const bool isMe = ((info.mEvent == Event::FOUND && info.mWhat == gMe) || (info.mEvent == Event::LOST && info.mWho == gMe));
							if (info.mEvent == Event::LOST)
							{
								if (isMe)
									showMessage("NOBODY ELSE GETS THERE! You seek now", 200, Color(1.0f, 0.5f, 0.4f));
								break;
							}
							playSound(isMe ? 0x35 : 0x6e, isMe ? 1.0f : 0.8f);
							if (isMe)
								showMessage(std::string(getName(info.mWho)) + " FOUND YOU! Find 2 others to win anyway", 240, Color(1.0f, 0.5f, 0.4f));
							else if (info.mWho == gMe)
								showMessage((!me.mSoughtFirst && me.mFinds == SECOND_CHANCE) ? std::string("THAT'S TWO! You've made up for it!") : (std::string("GOT YOU, ") + getName(info.mWhat) + "!"), 120, Color(0.5f, 1.0f, 0.5f));
							else if (info.mWho >= 0)
								showMessage(std::string(getName(info.mWho)) + " found " + getName(info.mWhat), 110, Color(1.0f, 0.9f, 0.7f));
							if (me.mSoughtFirst && gGame.countFound() == gGame.getGoal() && gGame.countHidden() > 1)
								showMessage("HALF OF THEM! That's a win. Now the others!", 180, Color(0.5f, 1.0f, 0.5f));
							break;
						}
						case Event::WHISTLE:
							playSound(0x4e, (info.mWho == gMe) ? 1.0f : std::max(volume, 0.35f));
							if (info.mWho == gMe)
								showMessage("\"You'll never find me!\"", 90, Color(0.6f, 0.9f, 1.0f));
							break;
						case Event::CALL:
							playSound(0xb1, 0.8f);
							if (me.mSeeks)
								showMessage("Somebody sneezed! Look at the map", 130);
							else
								showMessage("Achoo! The map gave you away...", 130);
							break;
						case Event::LAST_ONE:
							showMessage((!me.mSeeks) ? "YOU'RE THE LAST ONE!" : "ONLY ONE LEFT!", 150, Color(1.0f, 0.85f, 0.3f));
							playSound(0x63);
							break;
						case Event::HURRY:
							showMessage("30 SECONDS LEFT!", 130, Color(1.0f, 0.6f, 0.3f));
							playSound(0x63);
							break;
						case Event::TOO_FAR:
							if (info.mWho == gMe)
								showMessage("Nobody else gets there! Go back", 150, Color(1.0f, 0.6f, 0.3f));
							break;
						case Event::ALL_FOUND:
							showMessage("ALL FOUND!", 240, Color(1.0f, 0.6f, 0.4f));
							playSound(0xb9);
							break;
						case Event::STILL_HIDDEN:
							showMessage(std::to_string(gGame.countHidden()) + ((gGame.countHidden() == 1) ? " WAS NEVER FOUND!" : " WERE NEVER FOUND!"), 240, Color(0.5f, 0.9f, 1.0f));
							playSound(0xb9);
							break;
					}
				}

				// A heart beats faster and faster
				if (gGame.getPhase() == Phase::SEEK && me.mFoundFrames == 0)
				{
					const float distance = gGame.getClosest(gMe, !me.mSeeks);
					if (distance < HEARING)
					{
						const int pause = 14 + roundToInt(distance * 0.2f);
						if (++gHeartbeat >= pause)
						{
							gHeartbeat = 0;
							playSound(0x9e, clamp(0.75f - distance / 420.0f, 0.2f, 0.7f));
						}
					}
				}
			}

			void openResults()
			{
				gStage = Stage::RESULTS;
				gResultTime = 0.0f;
				const Player& me = *getMe();
				gHasWon = gGame.hasWon(gMe);
				gXp = getXp(gGame, gMe);
				gPaid = onRound(gGame, gMe);
				if (gPaid > 0 && gXp > 0)
					challenges::addXp((uint32)gXp);
				if (gTogether && gIsHost)
					spynet::LockedSession()->endRound();
				gear::lendScreen(nullptr);
				gpu::clearImageParts();
				emu().writeMemory8(0xffffff91, 0x29);
				emu().writeMemory8(0xffffb02e, 0);
				Application::instance().getSimulation().setSpeed(0.0f);
				RMX_LOG_INFO("Zone hunt: " << (gHasWon ? "won" : "lost") << ", " << gXp << " XP, " << gPaid << " rings");
			}

			void openNextRound();
			uint32 gSteps = 0;

			void countFinished(float frames)
			{
				gFinishedFrames += frames;
				if (gFinishedFrames >= 270.0f && !gFading)
				{
					gFading = true;
					GameApp::instance().getGameView().startFadingOut(0.5f);
				}
			}

			void updateResults()
			{
				gResultTime += std::min(FTX::getTimeDifference(), 0.1f);
				if (gResultTime < 0.8f)
					return;
				const InputManager::ControllerScheme& controller = InputManager::instance().getController(0);
				if (controller.A.justPressed() && gTogether)
				{
					if (gIsHost)
						openNextRound();
					else
						playSound(0xb2, 0.7f);			// That's up to the captain
				}
				else if (controller.A.justPressed())
				{
					gMe = 0;
					startAct();
				}
				else if (controller.B.justPressed())
				{
					stop();
					::Game::instance().returnToMainMenu();
				}
			}

			void drawResults(Drawer& drawer, int width, int height)
			{
				const int centerX = width / 2;
				const Color gold(1.0f, 0.85f, 0.25f);
				for (int y = 0; y < height; y += 8)
				{
					const float part = (float)y / (float)height;
					drawer.drawRect(Recti(0, y, width, 8), Color(0.04f + 0.08f * part, 0.14f + 0.12f * part, 0.16f + 0.10f * part));
				}
				drawer.drawRect(Recti(centerX - 150, 10, 300, height - 20), Color(0.02f, 0.06f, 0.10f, 0.85f));
				drawer.drawRect(Recti(centerX - 150, 10, 300, 2), gold);
				drawer.drawRect(Recti(centerX - 150, height - 12, 300, 2), gold);
				const Player& me = *getMe();
				const char* title = me.mSoughtFirst ? (!gHasWon ? "THEY GOT AWAY" : (gGame.countHidden() == 0) ? "ALL FOUND" : "WELL SOUGHT") : !me.mWasFound ? "NEVER FOUND" : gHasWon ? "MADE UP FOR IT" : "FOUND YOU";
				drawer.printText(global::mSonicFontC, Recti(centerX, 18, 0, 18), title, 5, gHasWon ? gold : Color(1.0f, 0.6f, 0.5f));

				const std::vector<Player>& players = gGame.getPlayers();
				for (size_t k = 0; k < players.size(); ++k)
				{
					if (gResultTime < 0.4f + (float)k * 0.08f)
						break;
					const Player& player = players[k];
					const int column = (int)k % 2;
					const int x = centerX - 138 + column * 142;
					const int y = 46 + (int)(k / 2) * 15;
					drawer.printText(global::mOxyfontSmall, Recti(x, y, 0, 10), getName((int)k), 1, ((int)k == gMe) ? Color(1.0f, 1.0f, 0.6f) : Color::WHITE);
					std::string text;
					Color color(0.6f, 0.9f, 1.0f);
					if (player.mSoughtFirst || (player.mWasFound && player.mFinds > 0))
					{
						text = "found " + std::to_string(player.mFinds);
						color = Color(1.0f, 0.6f, 0.5f);
					}
					else if (player.mWasFound)
					{
						text = "hid " + std::to_string(player.mHidden / 60) + " s";
						color = Color(0.7f, 0.75f, 0.85f);
					}
					else
						text = "never found!";
					drawer.printText(global::mOxyfontSmall, Recti(x + 132, y, 0, 10), text, 3, color);
				}
				if (gResultTime > 1.6f)
				{
					if (gPaid > 0)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 146, 0, 12), String(0, "+%u rings, +%d XP", (unsigned)gPaid, gXp), 5, gold);
					else
						drawer.printText(global::mOxyfontSmall, Recti(centerX, 147, 0, 12), "The first five rounds of a day bring rings", 5, Color(0.75f, 0.85f, 1.0f));
					static const char* const LINES[6] = { "Robotnik: \"I was the third rock from the left. NOBODY noticed!\"", "Robotnik: \"Hohoho! A monitor that sneezes!\"", "Robotnik: \"In MY day, things stayed things!\"",
														  "Robotnik: \"Your feet were showing!\"", "Robotnik: \"I looked into every star post. Twice.\"", "Robotnik: \"That log winked at me!\"" };
					drawer.printText(global::mOxyfontTiny, Recti(centerX, 168, 0, 10), LINES[(gPlace + (int)getRecord().mRounds) % 6], 5, Color(1.0f, 0.75f, 0.5f));
				}
				drawer.printText(global::mOxyfontSmall, Recti(centerX - 70, height - 30, 0, 10), (gTogether && !gIsHost) ? "The captain starts" : "A: Another round", 5, Color::WHITE);
				if (!gLinkNews.empty())
					drawer.printText(global::mOxyfontTiny, Recti(centerX, 158, 0, 10), gLinkNews, 5, Color(1.0f, 0.6f, 0.5f));
				drawer.printText(global::mOxyfontSmall, Recti(centerX + 70, height - 30, 0, 10), "B: Back to the menu", 5, Color::WHITE);
			}


			// ----- Everybody in the act -----

			void printInLevel(const std::string& text, int x, int y, const Color& color, int alignment = 2)
			{
				static const std::string FONT_KEY = "oxyfont_small";
				static const uint64 FONT_KEY_HASH = rmx::getMurmur2_64(FONT_KEY);
				const uint64 hash = rmx::getMurmur2_64(text);
				for (int pass = 0; pass < 2; ++pass)
					RenderParts::instance().getSpriteManager().addText(FONT_KEY, FONT_KEY_HASH, Vec2i(x + 1 - pass, y + 1 - pass), text, hash, (pass == 0) ? Color(0.0f, 0.0f, 0.1f, 0.9f * color.a) : color, alignment, 0, (pass == 0) ? 0x9eff : 0x9f00, SpacesManager::Space::SCREEN, false);
			}

			uint8 getSprite(const Player& player, uint8 character, int& up)
			{
				const gear::Moves& moves = gear::getMoves((gear::Character)character);
				const int frames = player.mPoseFrames;
				up = (character == 1) ? 15 : 19;
				switch (player.mPose)
				{
					case Pose::WALK:	return moves.mWalk[(frames / 6) % 8];
					case Pose::RUN:		return moves.mRun[(frames / 3) % 4];
					case Pose::JUMP:
					case Pose::SPRUNG:	up = 14;	return moves.mRoll[(frames / 3) % 4];
					case Pose::SEARCH:	return ((frames / 6) & 1) ? moves.mDuck : moves.mStand;
					case Pose::DIZZY:	return ((frames / 10) & 1) ? moves.mHurt : moves.mStand;
					case Pose::COVER:	return moves.mDuck;
					case Pose::CHEER:	return moves.mCheer[(frames / 8) % 4];
					default:			return moves.mStand;
				}
			}

			// The colors that the game has for the character right now, with another fur
			void updateFriendPalettes(Actor& actor, int body)
			{
				const int first = 0x40 + body * 0x20;
				uint32 colors[0xa0] = { 0 };
				for (int water = 0; water < 2; ++water)
				{
					const PaletteBase& above = RenderParts::instance().getPaletteManager().getMainPalette(0);
					const PaletteBase& current = RenderParts::instance().getPaletteManager().getMainPalette(water);
					for (int k = first; k < first + 0x20; ++k)
					{
						const uint32 plain = above.getEntry(k);
						const uint32 dyed = spygame::Art::dye(plain, body, actor.mFur);
						const uint32 now = current.getEntry(k);
						colors[k] = now;
						if (dyed == plain)
							continue;
						// Whatever the water does to a color that's as bright
						colors[k] = now & 0xff000000;
						const int lightBefore = std::max<int>((plain & 0xff) + (plain >> 8 & 0xff) + (plain >> 16 & 0xff), 1);
						const int lightNow = (now & 0xff) + (now >> 8 & 0xff) + (now >> 16 & 0xff);
						for (int shift = 0; shift < 24; shift += 8)
							colors[k] |= std::min<uint32>((dyed >> shift & 0xff) * (uint32)((water == 0) ? lightBefore : lightNow) / (uint32)lightBefore, 0xff) << shift;
					}
					PaletteBase& palette = actor.mPalettes[water];
					if (palette.getSize() != 0xa0)
						palette.initPalette(rmx::getMurmur2_64("n3ds_hunt_friend") + water, 0xa0, BitFlagSet<PaletteBase::Properties>(), "n3ds_hunt_friend");
					palette.writeRawColors(colors, 0xa0);
				}
			}

			void drawPlayer(int index, const Player& player)
			{
				const int cameraX = emu().readMemory16(0xffffee80);
				const int cameraY = (int16)emu().readMemory16(0xffffee84);
				Actor& actor = gActors[index];
				if (player.mIsReal)
				{
					// Their places come in steps
					const Vec2f place(player.mX, player.mY);
					actor.mShown = (std::abs(place.x - actor.mShown.x) + std::abs(place.y - actor.mShown.y) > 80.0f) ? place : ((actor.mShown + place) * 0.5f);
				}
				else
					actor.mShown = Vec2f(player.mX, player.mY);
				const int x = roundToInt(actor.mShown.x) - cameraX;
				const int y = roundToInt(actor.mShown.y) - cameraY;
				if (x < -40 || x > VideoOut::instance().getScreenWidth() + 40 || y < -20 || y > 290)
					return;
				const Cast& cast = CAST[actor.mCast];
				int up = 19;
				const uint8 sprite = getSprite(player, cast.mCharacter, up);
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				if (actor.mFur != 0)
				{
					updateFriendPalettes(actor, cast.mCharacter);
					spriteManager.setCustomSpritePaletteOverride(&actor.mPalettes[0], &actor.mPalettes[1]);
				}
				else if (cast.mFur != 0 || cast.mCharacter == 0)
				{
					extrachars::updatePalettes(actor.mPalettes, -1, actor.mLook);
					spriteManager.setCustomSpritePaletteOverride(&actor.mPalettes[0], &actor.mPalettes[1]);
				}
				const bool isFriend = (player.mIsReal && player.mSprite >= 0);
				if (isFriend)
				{
					// Exactly as they are over there
					s3air::drawPlayerSprite(emu(), cast.mCharacter, Vec2i(x, y - ((player.mAttacked && cast.mCharacter != 1) ? 14 : (cast.mCharacter == 1) ? (player.mAttacked ? 14 : 15) : 19)), Vec2i(player.mFacesLeft ? -4 : 4, 0), (uint16)player.mSprite, player.mFacesLeft ? 0x01 : 0x00, player.mTurn, Color::WHITE, &gFrameNumber, Color::TRANSPARENT, 0x9a200000 + (uint64)index);
				}
				else
				s3air::drawPlayerSprite(emu(), cast.mCharacter, Vec2i(x, y - up), Vec2i(player.mFacesLeft ? -4 : 4, 0), sprite, player.mFacesLeft ? 0x01 : 0x00, 0, Color::WHITE, &gFrameNumber, Color::TRANSPARENT, 0x9a200000 + (uint32)index * 0x100);
				spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
				if (gMessageFrames <= 0 || std::abs(y - 50 - 60) > 11)			// Not across the message
					printInLevel(getName(index), x, y - 50, player.mSeeks ? Color(1.0f, 0.55f, 0.45f) : Color(0.6f, 0.9f, 1.0f));
			}

			void drawEverybody()
			{
				const Player& me = *getMe();
				const std::vector<Player>& players = gGame.getPlayers();
				for (const Thing& thing : gGame.getThings())
					drawKind(thing.mKind, thing.mX, thing.mY, thing.mWobble);
				const int cameraX = emu().readMemory16(0xffffee80);
				const int cameraY = (int16)emu().readMemory16(0xffffee84);
				const bool isOver = (gGame.getPhase() == Phase::OVER);
				for (size_t k = 0; k < players.size(); ++k)
				{
					const Player& player = players[k];
					const int x = roundToInt(player.mX) - cameraX;
					const int y = roundToInt(player.mY) - cameraY;
					if (player.mKind >= 0)
					{
						drawKind(player.mKind, player.mX, player.mY, player.mWobble);
						if ((int)k == gMe)
						{
							if ((gFrames / 16) % 2 == 0)
								printInLevel("v", x, y - 12 - (gShapes[(size_t)player.mKind].mBottom - gShapes[(size_t)player.mKind].mTop), Color(0.5f, 1.0f, 0.6f));
						}
						else if (!me.mSeeks || isOver)
							printInLevel(getName((int)k), x, y - 12 - (gShapes[(size_t)player.mKind].mBottom - gShapes[(size_t)player.mKind].mTop), Color(0.6f, 0.9f, 1.0f, 0.8f));
					}
					else if ((int)k != gMe)
						drawPlayer((int)k, player);
					if (player.mShout > 0)
						printInLevel("You'll never find me!", x, y - 64, Color(1.0f, 1.0f, 0.6f));
				}
				// What the player could look into
				if (me.mSeeks && gGame.getPhase() == Phase::SEEK && me.mSearch == 0 && me.mDizzy == 0)
				{
					const int what = gGame.getSearchable(gMe);
					if (what >= 0)
						printInLevel("Y", roundToInt(gGame.getThingX(what)) - cameraX, roundToInt(gGame.getThingY(what)) - cameraY - 62 + ((gFrames / 10) & 1), Color(1.0f, 0.9f, 0.4f));
				}
			}


			// ----- With friends -----

			// What the session says about its round
			void loadRound()
			{
				spynet::LockedSession session;
				gIsHost = session->isHost();
				gRound = session->getRound();
				gRoundSeed = session->getSeed();
				gSettings = session->getRoundSettings();
				gMe = std::max(session->getMyIndex(), 0);
				gAttempt = 0;
				gNicknames.clear();
				gSeats.clear();
				for (const spynet::Person& person : session->getRoundPeople())
				{
					gNicknames.push_back(person.mName);
					gSeats.push_back(person.mCharacter % spygame::MAX_PLAYERS);
				}
				if (gMe < (int)gSeats.size())
					gCharacters = (uint8)(spygame::Art::getCrewBody(gSeats[(size_t)gMe]) + 1);
				gNumPlayers = getGroupSize(gSettings.mSize);
				gRole = (Role)std::min((int)gSettings.mRole, 3);
				gOwn = spynet::Frame();
				gStepTime = 0.0f;
				gLastStep = 0;
				gLinkNews.clear();
				RMX_LOG_INFO("Zone hunt: round " << (int)gRound << " together, " << (int)gSeats.size() << " consoles, number " << gMe << " here, spot " << (int)gSettings.mSpot);
			}

			void openNextRound()
			{
				{
					spynet::LockedSession session;
					spynet::Settings settings = gSettings;
					settings.mSpot = chooseSpot((int)settings.mMap - gFirstChoice);
					session->setSettings(settings);
					session->startRound((uint32)svcGetSystemTick());
				}
				loadRound();
				startAct();
			}

			void goOnAlone(const char* text)
			{
				RMX_LOG_INFO("Zone hunt: alone from now on: " << text);
				spynet::end();
				gTogether = false;
				gLinkNews = text;
				if (gStage == Stage::RESULTS)
					return;
				if (gStage == Stage::PLAYING || gStage == Stage::FINISHED)
				{
					for (int k = 0; k < (int)gSeats.size(); ++k)
					{
						if (k != gMe)
							gGame.leave(k);
					}
				}
				else if (gStage == Stage::WAITING)
				{
					for (int k = 0; k < (int)gSeats.size(); ++k)
					{
						if (k != gMe)
							gGame.leave(k);
					}
					beginRound();
				}
				showMessage(text, 240, Color(1.0f, 0.6f, 0.4f));
				playSound(0x63);
			}

			Input getInput(const spynet::Frame& frame, int index)
			{
				Input input;
				const spynet::Place& place = frame.mPlace;
				if (place == spynet::Place())
				{
					input.mX = gGame.getPlayers()[(size_t)index].mX;			// Not a word yet from over there
					input.mY = gGame.getPlayers()[(size_t)index].mY;
					return input;
				}
				input.mX = (float)place.mX;
				input.mY = (float)place.mY;
				input.mIsOnGround = (place.mFlags & spynet::Place::ON_GROUND) != 0;
				input.mFacesLeft = (place.mFlags & spynet::Place::FACES_LEFT) != 0;
				input.mAttacks = (place.mFlags & spynet::Place::ATTACKS) != 0;
				input.mKind = place.mKind;
				input.mSprite = place.mSprite;
				input.mTurn = place.mTurn;
				input.mAction = frame.mInput.mUse;
				input.mWhistle = frame.mInput.mOther;
				input.mLeaves = frame.mInput.mJump;
				return input;
			}

			spynet::Frame takeOwn()
			{
				const spynet::Frame frame = gOwn;
				gOwn.mInput = spygame::Input();
				return frame;
			}

			void takeStep(const std::vector<spynet::Frame>& frames)
			{
				for (int k = 0; k < (int)frames.size() && k < (int)gGame.getPlayers().size(); ++k)
				{
					if (frames[(size_t)k].mCommand.mKind == spygame::Command::LEAVE)
					{
						gGame.leave(k);
						showMessage(std::string(getName(k)) + " is a CPU from now on", 200, Color(1.0f, 0.6f, 0.4f));
						playSound(0x63);
					}
					if (gGame.getPlayers()[(size_t)k].mIsReal)
						gGame.setInput(k, getInput(frames[(size_t)k], k));
				}
				gGame.update();
				handleEvents();
				++gSteps;
				if (gSteps % spynet::Session::CHECK_EVERY == 0)
					spynet::LockedSession()->addChecksum(gSteps, gGame.getChecksum());
				if (gStage == Stage::PLAYING && gGame.getPhase() == Phase::OVER)
				{
					gStage = Stage::FINISHED;
					letGo();
				}
			}

			// In each frame of the screen, even while the game itself is paused: the others don't wait
			void updateTogether()
			{
				const spynet::LinkState link = spynet::getLinkState();
				if (link != spynet::LinkState::CONNECTED)
				{
					goOnAlone(gIsHost ? "CONNECTION LOST! CPUs take over" : "THE CAPTAIN IS GONE! CPUs take over");
					return;
				}
				const uint64 now = spynet::getTime();
				const float elapsed = (gLastStep == 0) ? 0.0f : std::min((float)(now - gLastStep) / 1000.0f, 0.25f);
				gLastStep = now;
				bool isNext = false;
				bool isDropped = false;
				bool isReady = false;
				int waiting = 0;
				{
					spynet::LockedSession session;
					if (!gIsHost)
					{
						isNext = (session->getRound() != gRound && session->isPlaying() && session->isInRound());
						waiting = session->getNumWaiting();
						isDropped = (!isNext && waiting == 0 && session->getRound() == gRound && !session->isInRound());
					}
					isReady = session->isEverybodyLoaded(now);
				}
				if (isNext)
				{
					loadRound();
					startAct();
					return;
				}
				if (isDropped && gStage != Stage::RESULTS)
				{
					goOnAlone("OUT OF STEP! CPUs take over");
					return;
				}
				if (gStage == Stage::WAITING && isReady)
				{
					gSteps = 0;
					gStepTime = 0.0f;
					beginRound();
				}
				if (gStage != Stage::PLAYING && gStage != Stage::FINISHED)
					return;

				if (!gIsHost)
					spynet::LockedSession()->setInput(takeOwn());
				const float speed = gIsHost ? 1.0f : (1.0f + 0.2f * (float)std::max(waiting - 4, 0));		// A guest is always a tiny bit behind, but not more
				gStepTime = std::min(gStepTime + elapsed * 60.0f * speed, (speed > 1.0f) ? 24.0f : 15.0f);
				while (gStepTime >= 1.0f && gTogether && (gStage == Stage::PLAYING || gStage == Stage::FINISHED))
				{
					std::vector<spynet::Frame> frames;
					if (gIsHost)
						frames = spynet::LockedSession()->addStep(takeOwn(), now);
					else if (!spynet::LockedSession()->takeStep(frames))
					{
						gStepTime = 0.0f;			// Nothing yet
						break;
					}
					gStepTime -= 1.0f;
					takeStep(frames);
				}
				if (gStage == Stage::FINISHED)
					countFinished(elapsed * 60.0f);
			}


			// ----- On the top screen -----

			bool gImageMade = false;
			std::vector<uint32> gPixels;
			const int DIGIT_WIDTH = 20;
			const int TEXT_HEIGHT = 24;

			void makeImage(Drawer& drawer)
			{
				// Painted on black and on white: the difference tells how see-through each pixel is (as in the Ring Rush)
				Bitmap painted[2];
				const int width = 256, height = 64;
				for (int k = 0; k < 2; ++k)
				{
					DrawerTexture texture;
					texture.setupAsRenderTarget(width, height);
					const Recti rect(0, 0, width, height);
					drawer.setRenderTarget(texture, rect);
					drawer.drawRect(rect, (k == 0) ? Color(0.0f, 0.0f, 0.0f) : Color(1.0f, 1.0f, 1.0f));
					for (int d = 0; d < 10; ++d)
						drawer.printText(global::mSonicFontC, Recti(d * DIGIT_WIDTH + DIGIT_WIDTH / 2, 3, 0, 18), std::to_string(d), 5, Color(1.0f, 0.9f, 0.4f));
					drawer.printText(global::mSonicFontC, Recti(4, TEXT_HEIGHT + 3, 0, 18), "COUNTING", 1, Color::WHITE);
					drawer.setWindowRenderTarget(FTX::screenRect());
					drawer.performRendering();
					painted[k] = texture.accessBitmap();
				}
				if (painted[0].getWidth() != width || painted[0].getHeight() != height || painted[1].getPixelCount() != painted[0].getPixelCount())
					return;
				gPixels.assign((size_t)(gpu::IMAGE_WIDTH * gpu::IMAGE_HEIGHT), 0);
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const uint32 onBlack = painted[0].getData()[x + y * width];
						const uint32 onWhite = painted[1].getData()[x + y * width];
						const int through = (int)((onWhite >> 8) & 0xff) - (int)((onBlack >> 8) & 0xff);
						gPixels[(size_t)(x + y * gpu::IMAGE_WIDTH)] = (onBlack & 0xffffff) | ((uint32)(255 - clamp(through, 0, 255)) << 24);
					}
				}
				// The dark, for whoever counts
				for (int y = 0; y < 16; ++y)
				{
					for (int x = 0; x < 16; ++x)
						gPixels[(size_t)(300 + x + y * gpu::IMAGE_WIDTH)] = 0xff180808;
				}
				gpu::setImage((const uint32_t*)gPixels.data(), gpu::IMAGE_WIDTH, gpu::IMAGE_HEIGHT);
			}

			void addPart(int sourceX, int sourceY, int sourceWidth, int sourceHeight, float x, float y, float width, float height, float alpha)
			{
				gpu::ImagePart part;
				part.mSourceX = (float)sourceX;
				part.mSourceY = (float)sourceY;
				part.mSourceWidth = (float)sourceWidth;
				part.mSourceHeight = (float)sourceHeight;
				part.mX = x;
				part.mY = y;
				part.mWidth = width;
				part.mHeight = height;
				part.mAlpha = alpha;
				gpu::addImagePart(part);
			}

			void showOverlay(int width, int height)
			{
				if (gStage != Stage::PLAYING || nullptr == getMe())
					return;
				const Player& me = *getMe();
				if (gGame.getPhase() != Phase::HIDE)
					return;
				const int seconds = (gGame.getFramesLeft() + 59) / 60;
				const float centerX = (float)width * 0.5f;
				if (me.mSeeks)
				{
					const float dark = clamp((float)gGame.getPhaseFrames() / 40.0f, 0.0f, 1.0f) * clamp((float)gGame.getFramesLeft() / 12.0f, 0.0f, 1.0f);
					addPart(304, 4, 8, 8, 0.0f, 0.0f, (float)width, (float)height, dark);
					addPart(0, TEXT_HEIGHT, 150, TEXT_HEIGHT, centerX - 62.0f, 70.0f, 150.0f, (float)TEXT_HEIGHT, dark);
				}
				const std::string digits = std::to_string(seconds);
				const float scale = me.mSeeks ? 2.0f : 1.0f;
				const float y = me.mSeeks ? 104.0f : 34.0f;
				for (size_t k = 0; k < digits.size(); ++k)
					addPart((digits[k] - '0') * DIGIT_WIDTH, 0, DIGIT_WIDTH, TEXT_HEIGHT, centerX + ((float)k - (float)digits.size() * 0.5f) * (float)DIGIT_WIDTH * scale, y, (float)DIGIT_WIDTH * scale, (float)TEXT_HEIGHT * scale, 1.0f);
			}
		}


		// ----- What the lobby needs to know -----

		namespace
		{
			struct Choice { const char* mName; int mZone; };
			const Choice CHOICES[] =
			{
				{ "Any zone", ANYWHERE }, { "Any new act", MACHINE }, { "Angel Island", 0 }, { "Hydrocity", 1 }, { "Marble Garden", 2 }, { "Carnival Night", 3 }, { "Flying Battery", 4 },
				{ "IceCap", 5 }, { "Launch Base", 6 }, { "Mushroom Hill", 7 }, { "Sandopolis", 8 }, { "Lava Reef", 9 }, { "Death Egg", 0x0b },
				{ "Robotnikland", MACHINE + 1 + madeact::ROBOTNIKLAND }, { "Frostpine", MACHINE + 1 + madeact::SNOW_ZONE }, { "Chimewood", MACHINE + 1 + madeact::TUNE_ZONE },
				{ "Wawario's Castle", MACHINE + 1 + madeact::CASTLE_ZONE }
			};
			const int NUM_CHOICES = (int)(sizeof(CHOICES) / sizeof(CHOICES[0]));
			const Choice& getChoice(int choice)  { return CHOICES[clamp(choice, 0, NUM_CHOICES - 1)]; }
		}

		int getNumChoices()						{ return NUM_CHOICES; }
		int getChoiceZone(int choice)			{ return getChoice(choice).mZone; }
		bool isChoiceOpen(int choice)			{ return getChoice(choice).mZone != MACHINE + 1 + madeact::CASTLE_ZONE || spygame::getRecord().mVisits > 0; }
		const char* getChoiceName(int choice)	{ return isChoiceOpen(choice) ? getChoice(choice).mName : "?????"; }

		int findChoice(int zone)
		{
			for (int k = 0; k < NUM_CHOICES; ++k)
			{
				if (CHOICES[k].mZone == zone)
					return k;
			}
			return 0;
		}

		uint8 chooseSpot(int choice)
		{
			const int zone = getChoiceZone(choice);
			if (zone > MACHINE)
				return (uint8)zone;
			if (zone == MACHINE)
			{
				int theme = 0;
				do
				{
					theme = (int)random((uint32)madeact::getNumThemes());
				}
				while (theme == madeact::CASTLE_ZONE && spygame::getRecord().mVisits == 0);
				return (uint8)(MACHINE + 1 + theme);
			}
			std::vector<int> places;
			for (int k = 0; k < getNumPlaces(); ++k)
			{
				if (zone == ANYWHERE || getPlace(k).mZone == zone)
					places.push_back(k);
			}
			int place = 0;
			do
			{
				place = places[(size_t)random((uint32)places.size())];
			}
			while (places.size() > 1 && place == gLastPlace);
			gLastPlace = place;
			return (uint8)(place + 1);
		}

		int getGroupSize(int size)
		{
			static const int SIZES[3] = { 6, 8, 10 };
			return (size < 3) ? SIZES[std::max(size, 0)] : MAX_PLAYERS;
		}

		bool isTogether()  { return gTogether; }

		void prepareTogether(int firstChoice)
		{
			gFirstChoice = firstChoice;
			gTogether = true;
			loadRound();
			choosePlace();
			gStarting = true;
		}

		void prepare(uint8 characters, int zone)
		{
			gTogether = false;
			gMe = 0;
			gNicknames.clear();
			gSeats.clear();
			gCharacters = (characters == 0) ? 1 : (characters == 4) ? 3 : characters;
			gWantedZone = zone;
			choosePlace();
			gStarting = true;
		}

		uint16 getStartZoneAct()
		{
			const Place& place = gSpot;
			return (uint16)((place.mZone << 8) | place.mAct);
		}

		uint8 getCharacters()  { return gCharacters; }

		void onGameStarts()
		{
			if (!gStarting)
			{
				stop();
				return;
			}
			gStarting = false;
			gRunning = true;
			gStage = Stage::LOBBY;
			gHasMap = false;
			gIsHeld = false;
			gFading = false;
			gImageMade = false;
			gFrames = 0;
			gSafe.clear();
			gStandFrames = gElsewhere = 0;
			gSinceBack = 300;
			gMessageFrames = 0;
			gStartAsked = gActionAsked = gWhistleAsked = false;
			gear::lendScreen(&gPage);
		}

		void onReturnToMenu()  { stop(); }

		bool isRunning()  { return gRunning; }

		bool isInMadeAct()
		{
			return (gTheme >= 0);
		}

		void onLoading(uint16 zoneAndAct)
		{
			if (!gRunning && !gStarting)
				return;
			if (zoneAndAct != getStartZoneAct())
				return;
			const Place& place = gSpot;
			if (!gSafe.empty() && gRunning)
				writeStart(gSafe.back().x, gSafe.back().y + 20);
			else
				writeStart(place.mX, place.mY);
		}

		void onControls(bool allowed)
		{
			if (!gRunning || gStage == Stage::RESULTS)
				return;
			if (!allowed)
			{
				stop();
				return;
			}
			// Nobody loses a life here, not even by starting next to an enemy
			if (emu().readMemory8(0xfffff600) == 0x0c && emu().readMemory16(0xfffffe20) == 0)
				emu().writeMemory16(0xfffffe20, 1);
			if (!isNewFrame())
				return;
			++gFrames;
			if (gMessageFrames > 0)
				--gMessageFrames;
			if (gTheme >= 0)
				madezone::update();
			if (!gHasMap && gFrames == 4)
				prepareMap();
			keepSafe();
			if (!gHasMap)
			{
				// Too little to stand on: another place
				if (gFrames == 40)
				{
					++gAttempt;
					startAct();
				}
				return;
			}

			if (gStage == Stage::LOBBY && gTogether)
			{
				if (gFrames >= 24)
					startRound();
				return;
			}
			if (gStage == Stage::WAITING)
			{
				if (gMessageFrames < 20)
					showMessage("Waiting for the others...", 60);
				return;
			}
			if (gStage == Stage::LOBBY)
			{
				if (gFrames == 70)
					showMessage("Look around, then START below", 260);
				if ((gStartAsked || InputManager::instance().getController(0).L.justPressed()) && gFrames > 20)
					startRound();
				gStartAsked = false;
				return;
			}
			if (nullptr == getMe())
				return;
			if (gStage == Stage::PLAYING)
			{
				giveInput();
				if (gTogether)
					return;
				gGame.update();
				handleEvents();
				if (gGame.getPhase() == Phase::OVER)
				{
					gStage = Stage::FINISHED;
					letGo();
				}
			}
			else if (gStage == Stage::FINISHED)
			{
				Input input;
				input.mX = (float)emu().readMemory16(0xffffb010);
				input.mY = (float)(emu().readMemory16(0xffffb014) + emu().readMemory8(0xffffb01e));
				input.mFacesLeft = ((emu().readMemory8(0xffffb02a) & 0x01) != 0);
				if (gTogether)
				{
					input.mIsOnGround = ((emu().readMemory8(0xffffb02a) & 0x02) == 0);
					sendInput(input);
					return;
				}
				gGame.setInput(gMe, input);
				gGame.update();
				countFinished(1.0f);
			}
		}

		void onPostFrame()
		{
			if (gRunning && gTheme >= 0)
				madezone::draw();
			if (!gRunning || gStage == Stage::RESULTS || (emu().readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)
				return;
			const int width = VideoOut::instance().getScreenWidth();
			if (gStage != Stage::LOBBY && gStage != Stage::WAITING && nullptr != getMe() && gHasMap)
			{
				drawEverybody();
				if (gGame.getPhase() == Phase::SEEK)
				{
					const int seconds = (gGame.getFramesLeft() + 59) / 60;
					const Player& me = *getMe();
					String text;
					if (me.mSoughtFirst)
						text.format("found %d of %d   %d:%02d", gGame.countFound(), gGame.getGoal(), seconds / 60, seconds % 60);
					else if (me.mSeeks)
						text.format("second chance: %d of %d   %d:%02d", me.mFinds, (int)SECOND_CHANCE, seconds / 60, seconds % 60);
					else
						text.format("%d hidden   %d:%02d", gGame.countHidden(), seconds / 60, seconds % 60);
					printInLevel(*text, width / 2, 4, (seconds <= 30) ? Color(1.0f, 0.6f, 0.4f) : Color::WHITE);
				}
			}
			if (gMessageFrames > 0)
				printInLevel(gMessage, width / 2, 60, Color(gMessageColor.r, gMessageColor.g, gMessageColor.b, std::min((float)gMessageFrames / 15.0f, 1.0f)));
		}

		bool onActCompleted()
		{
			return gRunning;
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			if (!gRunning)
				return;
			if (gTogether && gStage != Stage::LOBBY)
				updateTogether();
			if (!gRunning)
				return;
			gpu::clearImageParts();
			if (gStage == Stage::RESULTS)
			{
				if (GameApp::instance().getGameView().isFadedOut())
				{
					drawResults(drawer, width, height);
					updateResults();
				}
				return;
			}
			if (!gImageMade)
			{
				gImageMade = true;
				makeImage(drawer);
			}
			if (gFading && GameApp::instance().getGameView().isFadedOut())
			{
				gFading = false;
				openResults();
				return;
			}
			if (playing && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0 && gFrames > 0)
				showOverlay(width, height);
		}
	}
}

#endif
